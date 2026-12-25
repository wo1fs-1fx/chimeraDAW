// What can be done to clips, as plain functions: a list goes in, a new list comes out. Nothing here draws or sends, so
// tests/edit.mjs can try every one of them.
//
// A clip: id, s (the section it belongs to), at (beats into it), len (beats), f (the sound), n (its name), off (seconds into
// the file where it starts; a reversed clip starts at the far end and comes back), bpm (the file's tempo), g gain dB, p pitch,
// fi and fo fades in beats, lp (it goes round every so many beats; 0 = once), rv reversed, mu muted, sy 0 keep pitch 1 tape 2 as it is.
// Only where somebody asked for them: ci and co, the shapes of its fades, and xf, how it crosses over from the region before it (cross.js); pins, hits that are pinned to beats (warp.js, pins.js).
import { same } from './comp.js'; import * as W from './warp.js';
export const EPS = 1e-6;

// ---------------------------------------------------------------- the song as a line
export const lay = sec => { let p = 0; const o = sec.map((s, i) => { const r = { id: s.id, i, a: p, len: Math.max(1, s.bars) * 4 }; p += r.len; r.b = p; return r; }); o.total = p; o.by = new Map(o.map(r => [r.id, r])); return o; };
export const start = (c, L) => { const r = L.by.get(c.s); return r && c.at < r.len - EPS ? r.a + c.at : null; };       // null: past the end of its section, waiting there unheard
export const end = (c, L) => { const a = start(c, L); return a === null ? null : a + c.len; };
// Where each clip of a track is heard. A region that runs past the end of its section stops where the next region of the track begins, if that one starts in a later section: a part
// made shorter does not play on over the part that follows (host/model.h, clipsFor, is the same rule). A map from id to { a, b } on the line, in order; clips that wait unheard, or are
// muted, are not in it
export const heard = (clips, L) => { const v = []; for (const c of clips) { const a = start(c, L); if (a === null || c.mu || !(c.len > 0)) continue; v.push({ id: c.id, a, b: a + c.len, edge: L.by.get(c.s).b, own: c.sy === 2 }); } v.sort((p, q) => p.a - q.a); const m = new Map(); v.forEach((k, i) => { if (k.b > k.edge + 1e-9) for (let j = i + 1; j < v.length; j++) if (v[j].a >= k.edge - 1e-9) { if (v[j].a < k.b) k.b = v[j].a; break; } m.set(k.id, k); }); return m; };
// Is there a clip under every moment of a stretch of the line? (engine/clips.h, ClipPlayer::covers.) null if not; else { own: one of them goes at its own speed }
export const covers = (H, x0, x1) => { let p = x0, own = false; for (const k of H.values()) { if (p >= x1 - 1e-6) break; if (k.b <= p + 1e-6) continue; if (k.a > p + 1e-6) return null; if (k.own) own = true; p = k.b; } return p >= x1 - 1e-6 ? { own } : null; };
export const sectionAt = (p, L) => L.find(r => p < r.b - EPS) ?? L[L.length - 1];
export const put = (c, p, L) => { p = Math.max(0, Math.min(p, L.total - 1 / 64)); const r = sectionAt(p, L); return { ...c, s: r.id, at: Math.abs(p - r.a) < EPS ? 0 : p - r.a }; };

// ---------------------------------------------------------------- inside one clip
export const perBeat = (c, song) => c.sy === 2 ? 60 / song * 2 ** (c.p / 12) : 60 / c.bpm;                            // how much of the file a beat takes, in seconds
export const dir = c => c.rv ? -1 : 1; export const body = c => c.lp > 0 ? Math.min(c.lp, c.len) : c.len;             // the part that is heard once
export const turn = lp => lp > 0 ? Math.max(1 / 32, lp) : 0;          // a loop is never shorter than the app will play (host/clips.mm)
const fades = c => { const m = c.len; let { fi, fo } = c; if (fi + fo > m) { const k = m / (fi + fo); fi *= k; fo *= k; } return { ...c, fi, fo, lp: turn(c.lp) }; };
// How far each edge can still go before the file runs out, in beats
export const room = (c, sec, song) => { if (c.l >= 0) return { left: 1e6, right: 1e6 };          /* a pattern goes round for ever, both ways (lays.js) */ const k = perBeat(c, song), n = body(c) * k, lo = c.pins ? W.back(c.pins, 0) : 0, hi = c.pins ? W.back(c.pins, sec) : sec; return c.rv ? { left: (hi - c.off) / k, right: (c.off - n - lo) / k } : { left: (c.off - lo) / k, right: (hi - c.off - n) / k }; };

export const trimLeft = (c, d, L, song, sec) => {       // d beats: more than 0 cuts into it, less than 0 brings back what was cut
  const p = start(c, L); if (p === null) return c; const whole = c.lp > 0 ? c.lp : c.len, r = room(c, sec, song); d = Math.max(-r.left, -p, Math.min(d, whole - 1 / 32)); return fades({ ...put(c, p + d, L), len: c.len - d, lp: c.lp > 0 ? c.lp - d : 0, off: c.off + dir(c) * d * perBeat(c, song) });
};
export const trimRight = (c, d, song, sec) => { const most = c.lp > 0 ? 1e9 : c.len + room(c, sec, song).right; return fades({ ...c, len: Math.max(1 / 32, Math.min(c.len + d, most)) }); };
export const slip = (c, d, song, sec) => { const k = perBeat(c, song), n = body(c) * k, a = c.pins ? W.back(c.pins, 0) : 0, z = c.pins ? W.back(c.pins, sec) : sec, lo = c.rv ? Math.min(a + n, z) : a, hi = c.rv ? z : Math.max(a, z - n); return { ...c, off: Math.max(lo, Math.min(hi, c.off + d)) }; };     // the clip stays where it is; the audio moves under it, d seconds
// A region of notes that goes round exactly when its pattern does is the same as one that is simply longer, and that is what it is once it is cut: then the notes that hang over a cut are still where they
// were. How long the pattern of a region is only the window knows (tracks.js), so it teaches it here
let round = () => 0; export const teach = f => { round = f; }; export const inStep = (lp, n) => lp > 0 && n > 0 && Math.abs(lp - Math.round(lp / n) * n) < EPS && lp > n / 2; const flat = c => c.l >= 0 && inStep(c.lp, round(c)) ? { ...c, lp: 0 } : c;
export const loopTo = (c, len) => { const b = c.lp > 0 ? c.lp : c.len; return len <= b + EPS ? fades({ ...c, lp: 0, len: Math.max(1 / 32, len) }) : fades({ ...c, lp: b, len }); };

// Cut it `x` beats in. One that goes round and is cut part of the way through a turn gives three: the last bit of that turn stands by itself
export const split = (c, x, L, song, newId, least = 1 / 64) => {
  if (c.lp > 0) { const turn = Math.round(x / c.lp) * c.lp; if (Math.abs(turn - x) < 1 / 64 && turn > least && turn < c.len - least) x = turn; }                       // a hair off the turn is the turn: no slivers
  if (x <= least || x >= c.len - least) return [c]; const p = start(c, L), k = dir(c) * perBeat(c, song); if (p === null) return [c]; c = flat(c); const part = q => { if (q.pins && q.pins.length > 100) q.pins = W.near(q.pins, Math.min(q.off, q.off + k * body(q)), Math.max(q.off, q.off + k * body(q))); return q; }, left = part(fades({ ...c, len: x, fo: 0, fi: Math.min(c.fi, x) })), bare = left.ci || left.co || left.xf ? (({ ci, co, xf, ...q }) => q)(c) : c, piece = (from, len, lp, inside) => part(fades({ ...put(bare, p + from, L), id: newId(), len, lp, off: c.off + k * inside, fi: 0, fo: 0 })); delete left.co;          /* a crossing stays where it began, and the shape of a fade with the fade */
  if (!(c.lp > 0)) { const r = piece(x, c.len - x, 0, x); r.fo = Math.min(c.fo, r.len); if (c.co) r.co = c.co; return [left, r]; }
  const turn = Math.floor(x / c.lp + EPS), into = x - turn * c.lp, rest = into < 1e-5 ? 0 : Math.min(c.lp - into, c.len - x), out = [left]; if (left.len <= c.lp + EPS) left.lp = 0; if (rest > 1e-5) out.push(piece(x, rest, 0, into)); const more = c.len - x - rest; if (more > 1e-5) out.push(piece(x + rest, more, more > c.lp + EPS ? c.lp : 0, 0)); const last = out[out.length - 1]; last.fo = Math.min(c.fo, last.len); if (c.co) last.co = c.co; return out;
};
export const reverse = (c, song) => { const n = body(c) * perBeat(c, song), q = { ...c, rv: !c.rv, off: c.rv ? c.off - n : c.off + n, fi: c.fo, fo: c.fi }; if (c.ci || c.co) { delete q.ci; delete q.co; if (c.co) q.ci = c.co; if (c.ci) q.co = c.ci; } return q; };                     // the same stretch of the file, the other way round
export const cutAt = (c, points, L, song, newId) => { const out = [c]; let i = 0, base = 0; for (const x of [...points].sort((a, b) => a - b)) { while (i < out.length - 1 && x > base + out[i].len - EPS) base += out[i++].len; const r = split(out[i], x - base, L, song, newId); if (r.length > 1) out.splice(i, 1, ...r); } return out; };          // a loop gives three pieces at a cut, and the next cut may fall into the one in the middle
// Beats into the clip where the file's hits fall
export const hitsIn = (c, hits, song, rate = 48000) => { const k = perBeat(c, song), n = body(c), o = []; for (const h of hits) { const x = ((c.pins ? W.back(c.pins, h / rate) : h / rate) - c.off) * dir(c) / k; if (x > 1 / 64 && x < n - 1 / 64) for (let t = 0; t < (c.lp > 0 ? Math.ceil(c.len / c.lp) : 1); t++) if (t * n + x < c.len - 1 / 64) o.push(t * n + x); } return o.sort((a, b) => a - b); };
export const carriesOn = (a, b, L, song) => { const e = end(a, L), s = start(b, L); return e !== null && s !== null && Math.abs(e - s) < 1e-4 && (a.tk || b.tk ? same(a.tk, b.tk) : a.f === b.f) && a.l === b.l && !a.rv === !b.rv && a.sy === b.sy && a.p === b.p && Math.abs(a.bpm - b.bpm) < EPS && !(a.lp > 0) && !(b.lp > 0) && Math.abs(W.at(a.pins, a.off + dir(a) * a.len * perBeat(a, song)) - W.at(b.pins, b.off)) < 2e-4; };
// Two pieces that follow each other as one again. If both have pins the one has those of both, and where they meet is held as it was
const grown = (a, b, song) => {
  const { co, ...q } = { ...a, len: a.len + b.len, fo: b.fo }; if (b.co) q.co = b.co; if ((!a.pins && !b.pins) || (W.same(a.pins, b.pins) && Math.abs(a.off + dir(a) * a.len * perBeat(a, song) - b.off) < 1e-5)) return q;
  const u = a.off + dir(a) * a.len * perBeat(a, song), d = u - b.off, there = (b.pins ?? []).map(p => [W.r6(p[0] + d), p[1], ...p.slice(2)]), here = a.pins ?? [], [lo, hi] = a.rv ? [there, here] : [here, there], l = W.needed(W.tidy([...lo.filter(p => p[0] < u - .001), [W.r6(u), W.r6(W.at(a.pins, u)), 1], ...hi.filter(p => p[0] > u + .001)])); delete q.pins; if (l) q.pins = l; return q;
};

// ---------------------------------------------------------------- a track: a list of clips
export const order = (list, L) => [...list].sort((a, b) => (start(a, L) ?? 1e9) - (start(b, L) ?? 1e9));
const upTo = (c, len) => c.len > len ? fades({ ...c, len, lp: c.lp > 0 && c.lp < len - 1e-5 ? c.lp : 0 }) : c;
// Clear a stretch of the track: what is under it is cut back, cut in two, or gone
export const carve = (list, a, b, L, song, newId, keep = new Set()) => {
  const out = []; for (const c of list) {
    const s = start(c, L), e = end(c, L); if (keep.has(c.id) || s === null || e <= a + EPS || s >= b - EPS) { out.push(c); continue; }
    const left = a > s + 1 / 64 ? upTo(split(c, a - s, L, song, newId, EPS)[0], a - s) : null, right = e > b + 1 / 64 ? split(c, b - s, L, song, newId, EPS).slice(1) : []; if (left) out.push(left); else if (right.length) right[0] = { ...right[0], id: c.id }; out.push(...right); } return out;
};
export const lay1 = (list, clips, L, song, newId) => { let out = list; const ids = new Set(clips.map(c => c.id)); out = out.filter(c => !ids.has(c.id)); for (const c of clips) { const a = start(c, L); if (a !== null) out = carve(out, a, a + c.len, L, song, newId, ids); } return order([...out, ...clips], L); };          // put these down; they win over what they land on
export const join = (list, ids, L, song) => { const sel = order(list.filter(c => ids.has(c.id)), L); let cur = sel[0], n = 0; const gone = new Set(), now = new Map(); for (const c of sel.slice(1)) { if (carriesOn(cur, c, L, song)) { cur = grown(cur, c, song); gone.add(c.id); now.set(cur.id, cur); n++; } else cur = c; } return { list: list.filter(c => !gone.has(c.id)).map(c => now.get(c.id) ?? c), n }; };
export const span = (clips, L) => { let a = 1e9, b = -1e9; for (const c of clips) { const s = start(c, L); if (s === null) continue; a = Math.min(a, s); b = Math.max(b, s + c.len); } return b > a ? [a, b] : null; };
export const shift = (clips, d, L) => clips.map(c => { const s = start(c, L); return s === null ? c : put(c, s + d, L); });

// ---------------------------------------------------------------- tempo: a 75 BPM loop in a 174 BPM song is nearer as 150
export const fit = (bpm, song) => { if (!(bpm > 0)) return 0; let b = bpm; while (song / b > Math.SQRT2) b *= 2; while (song / b < Math.SQRT1_2) b /= 2; return b; };
export const fresh = (snd, p, L, song, id) => { const bpm = fit(snd.bpm, song), beats = snd.sec * (bpm || song) / 60, whole = Math.round(beats * 4) / 4, len = bpm && Math.abs(beats - whole) < .02 ? whole : beats, long = snd.sec > .9 || bpm; return put({ id, s: 0, at: 0, len: Math.max(1 / 32, len), f: snd.id, n: snd.n, off: 0, bpm: bpm || song, g: 0, p: 0, fi: 0, fo: 0, lp: 0, rv: false, mu: false, sy: bpm && long ? 0 : 2 }, p, L); };

// Put a region in time with the song: it follows the tempo, and the bars inside the sound fall on the song's bars. It moves by half a beat at the most, or
// by a whole one when that puts it on a bar line
export const inTime = (c, snd, L, song) => {
  if (c.pins) return c;          /* its hits are pinned to beats: it is in time */
  const bpm = fit(snd.bpm, song); let q = bpm && snd.sec > .9 ? { ...c, sy: 0, bpm } : c; const p = start(q, L); if (p === null) return q; const k = perBeat(q, song), from = q.sy === 2 ? p : p - (q.rv ? snd.sec - q.off : q.off) / k, to = g => Math.round(from / g) * g - from; let d = Math.abs(to(4)) <= 1 ? to(4) : to(1); if (p + d < 0) d += 1; return Math.abs(d) < 1e-4 ? q : put(q, p + d, L);
};

// ---------------------------------------------------------------- the grid
export const GRIDS = [['Smart', -1], ['Bar', 4], ['Beat', 1], ['1/8', .5], ['1/16', .25], ['1/32', .125], ['1/64', .0625], ['1/8 T', 1 / 3], ['1/16 T', 1 / 6], ['Off', 0]];
export const smart = ppb => [.0625, .125, .25, .5, 1, 4, 16].find(g => g * ppb >= 11) ?? 32;                           // the lines you can see are the lines it sticks to
export const snap = (p, g) => g > 0 ? Math.round(p / g) * g : p;

// ---------------------------------------------------------------- what was played by hand on the stem pads (stempads.js), written down
// What is heard of a track between two places on the line, as regions that begin and end there
export const between = (clips, a, b, L, song, newId) => { const H = heard(clips, L), l = []; for (const c of clips) { const h = H.get(c.id); if (h && h.b > a + EPS && h.a < b - EPS) l.push(h.b - h.a < c.len - EPS ? upTo(split(c, h.b - h.a, L, song, newId, EPS)[0], h.b - h.a) : c); } return carve(carve(l, -1e9, a, L, song, newId), b, 1e9, L, song, newId); };
// takes: one after the other, [which part of the song was laid on the track (its place in the list), from, to, and where on the line its first beat would have been]. It is written where it was heard, as often as it went round, always out of the track as it was before; what stood there makes room. Where a part has nothing, there is nothing afterwards
export const written = (clips, takes, L, song, newId) => { let l = clips; for (const [i, a, b, from] of takes) { const z = L[i], put1 = []; if (!z || b < a + EPS) continue; for (let x = from + Math.max(0, Math.floor((a - from) / z.len + EPS)) * z.len; x < b - EPS; x += z.len) { const p = Math.max(a, x), q = Math.min(b, x + z.len); if (q > p + EPS) for (const c of shift(between(clips, z.a + p - x, z.a + q - x, L, song, newId), x - z.a, L)) put1.push({ ...c, id: newId() }); } l = order([...carve(l, a, b, L, song, newId), ...put1], L); } return l; };
