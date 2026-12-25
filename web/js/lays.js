// Regions of notes, as plain functions: what lies on the track of an instrument that has regions of its own, and what becomes of it when you work on it. Moving, trimming, cutting and repeating
// them is the same as for regions of sound (clips.js). In here is what only notes have: a pattern that goes round, letters, and the way there from the sections and back. Nothing here draws or
// sends, so tests/lays.mjs can try all of it.
//
// A region of notes is a clip with a letter: l (which pattern of its track, 0 is A) and no file. off is where in the pattern it begins, in beats; g is how much harder its notes are struck, in
// per cent; p is how many semitones they are moved. bpm is 60, so that a second of the pattern is a beat, and it has no fades.
import { start, end, order, put, sectionAt, inStep, EPS } from './clips.js';

export const NAMES = 'ABCDEFGHIJKLMNOPQRSTUVWXYZ', EIGHT = 8, MOST = NAMES.length, STEPS = 128;          // EIGHT: as many patterns as a section can choose from. MOST: as many as a track with regions of its own can have
export const isLay = c => c.l >= 0;
export const fresh = (l, s, at, len, id, off = 0) => ({ id, s, at, len, l, n: '', off, bpm: 60, g: 0, p: 0, fi: 0, fo: 0, lp: 0, rv: false, mu: false, sy: 0 });
const some = n => { for (let i = 0; i < n.len; i++) if (n.s[i]) return true; return false; },          /* what lies behind the end of a lane isn't heard, and is there again when it is made longer */ gcd = (a, b) => b ? gcd(b, a % b) : a, lcm = (a, b) => a / gcd(a, b) * b, step = (n, k) => ((k - n.turn) % n.len + n.len) % n.len;
export const blank = letter => !letter || !letter.some(n => n.s.some(Boolean));

// ---------------------------------------------------------------- one pattern
// How many beats go by until a pattern is back where it began, every lane of it. A lane without a note doesn't count
export const round = letter => { let n = 0; for (const a of letter ?? []) if (some(a)) n = n ? lcm(n, a.len) : a.len; n ||= letter?.[0]?.len ?? 16; return n > 1e5 ? 0 : n / 4; };
// The longest of its lanes, in beats: that is what one looks at as one round of it
export const span = letter => { let n = 0; for (const a of letter ?? []) if (some(a)) n = Math.max(n, a.len); return Math.max(n || letter?.[0]?.len || 16, 1) / 4; };
// Pulled out to the left a region shows the rounds of its pattern that come before. Where it begins in it is said from the first round on
export const settle = (c, letter) => { if (!isLay(c)) return c; const n = round(letter); let off = c.off; if (off < -EPS && n > 0) { off = off % n + n; if (n - off < EPS) off = 0; } if (off < EPS) off = 0; return off === c.off ? c : { ...c, off }; };
export const same = (a, b) => !!a && !!b && a.every((n, i) => { const m = b[i]; return n.len === m.len && n.turn % n.len === m.turn % m.len && !n.mute === !m.mute && n.s.every((s, k) => k >= n.len || String(s ?? '') === String(m.s[k] ?? '')); });
export const lanesOf = letter => letter.map(n => ({ len: n.len, turn: n.turn, mute: n.mute ? 1 : 0, s: n.s.map((s, i) => s && [i, ...s]).filter(Boolean) }));          // as a message wants it
export const empty = beats => { const len = Math.min(STEPS, Math.max(16, Math.ceil(beats / 4 - EPS) * 16)); return Array.from({ length: 8 }, () => ({ len, turn: 0, mute: 0, s: [] })); };          // the pattern of a region that has just been drawn: as many bars as the region touches, up to eight

// ---------------------------------------------------------------- one track
// What is heard along the line, in order: { a, b, org, l, g, p, id }. org: where the first step of its pattern lies. Of two regions that overlap the one that begins later goes on, one that goes
// round is as many of them as there are rounds, but for one that goes round just when its pattern does: that is one long region. And two that only a cut has made two are one, so that a cut can't be
// heard: a note that hangs over it sounds on. Two that were put next to each other are two, as two sections are (host/lays.h, laysOf, says the same to the engine). letters: the track's patterns
export const heard = (clips, L, letters) => { const v = [], q = []; for (const c of clips) { const a = start(c, L); if (a !== null && !c.mu && isLay(c) && c.len > 0) v.push([a, c]); } v.sort((x, y) => x[0] - y[0]); v.forEach(([a, c], i) => { const e = Math.min(a + c.len, v[i + 1]?.[0] ?? 1e9), turn = c.lp > 0 && !(letters && inStep(c.lp, round(letters[c.l]))) ? Math.max(1 / 32, c.lp) : 0; let x = a; for (let k = 0; k < 20000; k++) { const b = turn ? Math.min(e, x + turn) : e; if (b - x < 1e-5) break; const z = q[q.length - 1], org = x - c.off; if (z && Math.abs(z.b - x) < EPS && Math.abs(z.org - org) < EPS && z.l === c.l && z.g === c.g && z.p === c.p) z.b = b; else q.push({ a: x, b, org, l: c.l, g: c.g, p: c.p, id: c.id }); if (!turn || b >= e - 1e-5) break; x = b; } }); return q; };
export const at = (H, p) => H.find(k => p >= k.a - EPS && p < k.b - EPS) ?? null;          // which of those lies there
// Which regions of a track carry on in the next one without a seam: the same pattern, in step, struck and moved the same
export const carriesOn = (a, b, L, letter) => { const e = end(a, L), s = start(b, L); if (e === null || s === null || Math.abs(e - s) > 1e-4 || a.l !== b.l || a.g !== b.g || a.p !== b.p || a.lp > 0 || b.lp > 0 || !a.mu !== !b.mu) return false; const n = round(letter), d = a.off + a.len - b.off, r = n > 0 ? Math.abs(d - Math.round(d / n) * n) : Math.abs(d); return r < 2e-4; };

// ---------------------------------------------------------------- from the sections to regions, and back
// A region for every section the track plays something in, just as long: that sounds the same to the last sample
export const fromSections = (sec, slot, newId) => sec.filter(s => s.letter[slot] >= 0).map(s => fresh(s.letter[slot], s.id, 0, Math.max(1, s.bars) * 4, newId()));
// Back again every section gets the pattern that plays the longest in it. What a section can't say is lost: where a region begins and ends, a second one, how it was moved. The patterns from I on
// have to go where there is room among the first eight. sec: [section, letter], copy: [from, to], lost: in how many sections it will sound different, gone: letters nobody will find again
export const toSections = (h, L) => {
  const H = heard(h.clips, L, h.letters), won = new Map(), sec = []; let lost = 0; for (const r of L) { const by = new Map(); let whole = null; for (const k of H) { const n = Math.min(k.b, r.b) - Math.max(k.a, r.a); if (n > EPS) { by.set(k.l, (by.get(k.l) ?? 0) + n); if (Math.abs(n - r.len) < EPS) { const m = round(h.letters[k.l]), d = r.a - k.org; if (!k.g && !k.p && (m > 0 ? Math.abs(d - Math.round(d / m) * m) : Math.abs(d)) < EPS) whole = k; } } } let best = -1; for (const [l, n] of by) if (best < 0 || n > by.get(best) + EPS) best = l; if (best >= 0 && !whole) lost++; sec.push([r.id, best]); if (best >= 0) won.set(best, (won.get(best) ?? 0) + r.len); }
  const copy = [], to = new Map(), taken = l => won.has(l) || [...to.values()].includes(l), used = new Set(h.clips.map(c => c.l)); for (const l of [...won.keys()].filter(l => l >= EIGHT).sort((a, b) => won.get(b) - won.get(a))) { const eight = [0, 1, 2, 3, 4, 5, 6, 7], z = eight.find(k => !taken(k) && blank(h.letters[k])) ?? eight.find(k => !taken(k) && !used.has(k)) ?? eight.find(k => !taken(k)); if (z === undefined) { to.set(l, -1); lost++; continue; } to.set(l, z); copy.push([l, z]); }
  for (const s of sec) if (to.has(s[1])) s[1] = to.get(s[1]); const kept = new Set(copy.map(c => c[0])), over = new Set(copy.map(c => c[1])), gone = []; h.letters.forEach((q, l) => { if (!blank(q) && (l >= EIGHT ? !kept.has(l) : over.has(l))) gone.push(l); }); return { sec, copy, lost, gone };
};
// A pattern that is free for something new: an empty one that no region plays, or the next letter. -1: all of them have something in them
export const free = (letters, clips) => { for (let l = 0; l < letters.length; l++) if (blank(letters[l]) && !clips.some(c => c.l === l)) return l; return letters.length < MOST ? letters.length : -1; };

// ---------------------------------------------------------------- several regions become one
// The notes of a region as it is heard, counted in sixteenths from the beat `from`: [step, lane, note]. A note that lies beside a step takes what is left over as its offset; one that hangs over
// the end of its region is as long as the region lets it be. sw: how far the swing of the song moves every second step
const written = (k, letter, from, sw) => { const o = []; letter.forEach((n, r) => { if (n.mute || !some(n)) return; for (let i = Math.max(0, Math.ceil((k.a - k.org) * 4 - EPS)); k.org + i / 4 < k.b - EPS; i++) { const s = n.s[step(n, i)]; if (!s) continue; const x = (k.org + i / 4 - from) * 4; let p = Math.round(x), d = Math.round((x - p) * 100 + ((i & 1) - (p & 1)) * sw * 100 + s[3]); if (d > 75) { p++; d -= 100; } else if (d < -75) { p--; d += 100; } if (p < 0) { d += p * 100; p = 0; } const q = [...s]; q[1] = Math.max(1, Math.min(100, Math.round(s[1] * (1 + k.g / 100)))); q[3] = Math.max(-75, Math.min(75, d)); q[5] = Math.max(1, Math.min(s[5], Math.round((k.b - k.org - i / 4) * 16))); o.push([p, r, q]); } }); return o; };
// Which regions of one track become one: list is the track afterwards. Those that follow each other without a seam need nothing else. Otherwise set is a new pattern with what all of them play, for
// the letter `to`, and a region that plays it. kit: every lane is a drum of its own. one: it plays one note at a time. why: what is in the way
export const join = (list, ids, L, letters, o = {}) => {
  const sel = order(list.filter(c => ids.has(c.id) && isLay(c) && start(c, L) !== null), L); if (sel.length < 2) return { list, n: 0 }; let cur = sel[0]; const gone = new Set(); let plain = true; for (const c of sel.slice(1)) { if (!carriesOn(cur, c, L, letters[cur.l])) { plain = false; break; } cur = { ...cur, len: cur.len + c.len }; gone.add(c.id); }
  if (plain) return { list: list.filter(c => !gone.has(c.id)).map(c => c.id === cur.id ? cur : c), n: gone.size }; const loud = sel.filter(c => !c.mu); if (!loud.length) return { list, n: 0, why: 'They are muted, so there is nothing to join' }; if (loud.some(c => c.p !== loud[0].p)) return { list, n: 0, why: 'They are transposed differently. Set them to the same pitch, and they can be joined' };
  const a = start(sel[0], L), b = Math.max(...sel.map(c => end(c, L))), n = Math.ceil((b - a) * 4 - 1e-4); if (n > STEPS) return { list, n: 0, why: 'Together they are longer than eight bars, and a pattern can\'t be longer than that' }; if (!(o.to >= 0)) return { list, n: 0, why: 'All 26 patterns of this track have something in them. Clear one, and they can be joined' };
  const H = heard(loud, L, letters), at = new Map(); let lost = 0; for (const k of H) for (const [p, r, s] of written(k, letters[k.l], a, o.sw ?? 0)) { if (p >= STEPS) continue; let row = at.get(p); if (!row) at.set(p, row = new Array(8).fill(null)); const i = o.kit ? r : o.one ? 0 : row.indexOf(null); if (i < 0) lost++; else row[i] = s; } if (lost) return { list, n: 0, why: 'There are more than eight notes on one step, and a pattern can\'t hold them' };
  const len = Math.min(STEPS, Math.ceil(n / 16) * 16), lanes = Array.from({ length: 8 }, (_, r) => ({ len, turn: 0, mute: 0, s: [...at].filter(([, row]) => row[r]).sort((x, y) => x[0] - y[0]).map(([p, row]) => [p, ...row[r]]) })), all = new Set(sel.map(c => c.id)); return { list: order([...list.filter(c => !all.has(c.id)), { ...put(fresh(o.to, 0, 0, b - a, sel[0].id), a, L), p: loud[0].p }], L), n: sel.length - 1, set: { l: o.to, lanes } };
};

// ---------------------------------------------------------------- drawing one
// Where it may be drawn: the hand came down at p, and it is to go from a to b, but it can't lie on another. null: there is no room
export const gap = (clips, p, a, b, L, least = 1 / 16) => { a = Math.max(0, a); b = Math.min(L.total, b); for (const c of clips) { const s = start(c, L); if (s === null) continue; const e = s + c.len; if (s <= p + EPS && e > p + EPS) return null; if (e <= p + EPS && e > a) a = e; if (s >= p - EPS && s < b) b = s; } return b - a > least - EPS ? [a, b] : null; };
export const drawn = (clips, p, a, b, l, L, id) => { const z = gap(clips, p, a, b, L); return z && put(fresh(l, 0, 0, z[1] - z[0], id), z[0], L); };          // its pattern begins where it does: the first step in the editor is the first one you hear
export { sectionAt };
