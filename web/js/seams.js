// Two regions of sound that cross over, and the shapes of fades, as the hand has them on the tracks: the X over the two waves, what can be taken hold of there, and the commands. The rules are in cross.js, so that they
// can be tried without a window. Two regions that cross still lie side by side; it is the later one that knows about it (c.xf), and what is heard there is what lies hidden of the two sounds beyond the place where they meet.
import { M } from './net.js'; import * as K from './clips.js'; import * as X from './cross.js'; import { g, C, U, V, clamp, area, box, line } from './kit.js'; import { P } from './panels.js'; import { VIEW } from './views.js'; import { def, show } from './acts.js';
import { TR, PAGE, commit, edit, choose, sounds, lined, beatsText, kit } from './tracks.js'; import { stuck } from './laypage.js'; import { unlocked } from './daily.js';
const STEP = 1 / 8, secs = c => kit.secs(c), chosen = c => TR.sel.has(c.id), lie = () => PAGE.L ?? PAGE.fresh();          // STEP: a sixteenth is an eighth of a beat on either side. lie: how the sections lie on the line of the song

// Whatever is written goes through here (commit, in tracks.js): a crossing goes when its regions are pulled apart
export const keep = sets => X.settle(sets, lined().map(h => [h.slot, h.clips]), PAGE.fresh());
// While overlaps cross over (the menu behind Snap), regions that are put down over the ends of others don't cut them off there: they cross as far as they lie over one another
export const laps = (was, now, ids) => TR.lap && was ? X.overlaps(was, now, ids, PAGE.fresh(), M.bpm, secs) : now, lapping = () => ['Overlaps Cross Over', () => { TR.lap = !TR.lap; }, !!TR.lap];

// ---------------------------------------------------------------- what crosses on a track
// Worked out once for as long as neither its regions nor the song change (era: how often the sections have changed; the line itself is laid out anew in every picture). p: the region that goes, c: the one that comes, at: where they meet, on the line, a, b: how many beats before that and after it both are heard, into, out: the two shapes,
// head, tail: what lies hidden of the two, as regions of their own, for the picture
const SEEN = new WeakMap(), NONE = { l: [], first: new Set(), last: new Set() }, LAID = []; let eras = 0; const era = () => { const l = M.sec; let same = LAID.length === l.length * 2; for (let i = 0; same && i < l.length; i++) same = LAID[i * 2] === l[i].id && LAID[i * 2 + 1] === l[i].bars; if (!same) { LAID.length = 0; for (const s of l) LAID.push(s.id, s.bars); eras++; } return eras; };
const entry = (p, c, x) => {
  const q = x ? { ...c, xf: x } : c, w = X.width(p, q, M.bpm, secs); if (!w) return null; const [a, b] = w, k = K.perBeat(c, M.bpm), j = K.perBeat(p, M.bpm), [into, out] = X.shapes(p, q, M.bpm), flat = { lp: 0, fi: 0, fo: 0 };
  return { p, c: q, at: K.start(c, lie()), a, b, into, out, head: a > 0 ? { ...c, ...flat, off: c.off + K.dir(c) * ((c.lp > 0 ? c.lp : 0) - a) * k, len: a } : null, tail: b > 0 ? { ...p, ...flat, off: p.off + K.dir(p) * (p.lp > 0 ? p.len % p.lp : p.len) * j, len: b } : null };
};
const of = h => {
  if (!h?.clips) return NONE; let k = SEEN.get(h.clips); if (k && k.era === era() && k.bpm === M.bpm && k.n === M.lib.size) return k; k = { era: era(), bpm: M.bpm, n: M.lib.size, l: [], first: new Set(), last: new Set() };
  for (const c of h.clips) if (c.xf) { const p = X.before(h.clips, c, lie()), e = p && entry(p, c); if (e) { k.l.push(e); k.first.add(c.id); k.last.add(p.id); } } SEEN.set(h.clips, k); return k;
};
// Does this region cross over at its beginning ('fin') or at its end ('fout')? Then there is no fade to take hold of there
export const meets = (h, c, end) => (end === 'fin' ? of(h).first : of(h).last).has(c.id);

// ---------------------------------------------------------------- fades
// The line of a fade, from silence up (or down to it). b: its shape, and without one it is a quarter of a sine wave, as it always was
export const curve = (x, y, w, h, up, b) => { const n = b ? 18 : 10; g.beginPath(); g.moveTo(x, up ? y + h : y); for (let i = 0; i <= n; i++) { const u = i / n; g.lineTo(x + u * w, y + h * (1 - X.bow(up ? u : 1 - u, b))); } };
const BENDS = { ci: 'bin', co: 'bout' }, FIELD = { bin: 'ci', bout: 'co' };
// Its middle can be taken hold of, and pulled up or down. x0, w: the region, y, h: its picture
export const bends = (t, c, x0, w, y, h) => {
  if (h < 16 || c.lk) return; for (const end in BENDS) { const f = (end === 'ci' ? c.fi : c.fo) * TR.ppb; if (f < 20) continue; const q = end === 'ci' ? x0 + f / 2 : x0 + w - f / 2, r = y + h * (1 - X.middle(c[end])), a = area(BENDS[end] + c.id, q - 7, r - 7, 14, 14, 'ns-resize'); g.beginPath(); g.arc(q, r, a.hot ? 4 : 3, 0, 7); g.fillStyle = a.hot ? '#fff' : '#110c0b'; g.fill(); g.strokeStyle = chosen(c) ? '#fff' : C.ash; g.lineWidth = 1; g.stroke();
    if (a.press) { TR.act = { k: BENDS[end], h: t.slot, c, p: 0, x: U.x, py: U.y, y, tall: h }; if (!chosen(c)) TR.sel = new Set([c.id]); choose(t.slot); } if (a.dbl) { TR.act = null; put(t, c.id, q => X.shaped(q, end, q[end]?.[0] ?? 0, 0)); } if (a.right) { if (!chosen(c)) TR.sel = new Set([c.id]); choose(t.slot); P.list(U.x, U.y, shapes(c, end)); } if (a.hot) U.tip = 'Drag up or down: the fade is bent. Double-click: as it was. Right-click for its shapes'; }
};
const put = (t, id, f) => commit([[t.slot, t.clips.map(c => c.id === id ? f(c) : c)]]);
// The menu of its shapes. end: 'ci' at the beginning, 'co' at the end. It is for every region that is chosen; c is the one that is asked
export const shapes = (c, end) => { const now = X.nameOf(c[end]), x = U.x, y = U.y, all = (k, by) => edit(q => q.l >= 0 ? q : X.shaped(q, end, k ?? q[end]?.[0] ?? 0, by)); return [...X.SHAPES.map(([n, k, by]) => [n, () => all(k, by), n === now]), null, ['Type How Far It Is Bent…', () => P.ask(clamp(x - 30, 8, V.w - 80), clamp(y - 13, 8, V.h - 40), 64, 26, String(Math.round((c[end]?.[1] ?? 0) * 100)), v => { const n = parseFloat(v); if (Number.isFinite(n)) all(null, clamp(n / 100, -1, 1)); })]]; };
// What the region is that is held by the middle of a fade (shaped, in tracks.js), and what stands beside the hand
export const bent = A => { const end = FIELD[A.k], c = A.c, k = c[end]?.[0] ?? 0; return X.shaped(c, end, k, Math.abs(U.y - A.py) < 2 ? c[end]?.[1] ?? 0 : X.bent(k, X.middle(c[end]) - (U.y - A.py) / A.tall)); }, saysBent = (A, c) => X.nameOf(c[FIELD[A.k]]);
// The handle of a fade dragged over the edge, onto the region beside it: the two cross over, a sixteenth to begin with, and longer the further it goes. v: how many beats over. false: nothing lies there
export const pull = (A, v) => {
  const l = M.heads.get(A.h)?.clips ?? [], at = l.find(c => c.id === A.c.id), c = A.k === 'fin' ? at : at && X.after(l, at, lie()); A.cross = null; if (!c || c.l >= 0 || c.lk || at.lk) return false; const n = U.meta ? v : (1 + Math.max(0, Math.round((v - 10 / TR.ppb) / STEP))) * STEP          /* the first ten points over the edge are the sixteenth, however far away the tracks are looked at from */, r = X.cross(l, c.id, n, n, lie(), M.bpm, secs); if (r.why === 'apart') return false; A.cross = { ...r, id: c.id }; return true;
};
export const saysPull = A => A.cross.why ? EMPTY : `Crossfade, ${beatsText(A.cross.a + A.cross.b)}`;
export const pulled = A => { const r = A.cross; if (r.why) return tell([r]); commit([[A.h, r.list]]); tell([r]); };

// For the numbers in the inspector and in the editor of a region: how long it crosses over at one of its ends, in beats (0: it doesn't), and a new length for that
export const long = (h, c, end) => { const e = of(h).l.find(e => (end === 'fin' ? e.c.id : e.p.id) === c.id); return e ? e.a + e.b : 0; };
// The same in the editor of a region: its fades, and where it crosses over, over its wave. at: from beats after its beginning to a point
export const inside = (h, c, at, y, tall) => { if (c.fi > 0 && !meets(h, c, 'fin')) shade(at(0), at(c.fi), y, tall, c.ci); if (c.fo > 0 && !meets(h, c, 'fout')) shade(at(c.len), at(c.len - c.fo), y, tall, c.co); for (const e of of(h).l) { if (e.c.id === c.id) shade(at(-e.a), at(e.b), y, tall, e.into); if (e.p.id === c.id) shade(at(c.len + e.b), at(c.len - e.a), y, tall, e.out); } };
const shade = (x0, x1, y, h, b) => { const up = x1 > x0, x = Math.min(x0, x1), w = Math.abs(x1 - x0); curve(x, y, w, h, up, b ?? [0, 0]); g.strokeStyle = C.ash; g.lineWidth = 1; g.stroke(); g.lineTo(up ? x : x + w, y); g.closePath(); g.fillStyle = 'rgba(11,8,8,.42)'; g.fill(); };
export const widen = (h, c, end, v, as) => { const e = of(h).l.find(e => (end === 'fin' ? e.c.id : e.p.id) === c.id); if (!e || e.p.lk || e.c.lk) return; const r = X.cross(h.clips, e.c.id, v / 2, v / 2, lie(), M.bpm, secs); if (r.list) kit.commitSoon([[h.slot, r.list]], as); };

// ---------------------------------------------------------------- the X
// Over a row, after its regions are drawn
const sides = (id, act) => act?.k === 'xf' && act.id === id ? act.side : '';
export const over = (t, y, h) => {
  const k = of(t), A = TR.act, mine = A?.h === t.slot, pull = mine && A.cross?.list ? A.cross : null; if (pull) { const c = pull.list.find(c => c.id === pull.id), p = c && X.before(pull.list, c, lie()), e = p && entry(p, c); if (e) draw(t, e, y, h, true); }
  for (const e of k.l) {
    const { p, c } = e; if (pull?.id === c.id || (A?.k === 'move' && !U.alt && (chosen(p) || chosen(c))) || (mine && (A.k === 'left' || A.k === 'right' || A.k === 'loop') && (A.c.id === p.id || A.c.id === c.id))) continue; const held = mine && sides(c.id, A), now = held && A.now ? A.now : e; draw(t, now, y, h, !!held); if (!held && !A && TR.tool === 'point') hands(t, e, y, h);
  }
};
const draw = (t, e, y, h, lit) => {
  const { X: at, gx, gw } = PAGE, { p, c } = e, x0 = at(e.at - e.a), xm = at(e.at), x1 = at(e.at + e.b), hd = h >= 34 ? 14 : 0, wy = y + hd + 3, wh = h - hd - 6, sel = chosen(p) || chosen(c), w = x1 - x0; if (x1 < gx || x0 > gx + gw || wh < 5) return; const ink = lit || sel ? '#fff' : C.ash;
  if (w >= 3) {
    g.fillStyle = 'rgba(11,8,8,.42)'; g.fillRect(x0, wy - 2, w, wh + 4); if (wh > 8) { g.globalAlpha = .6; if (e.head) PAGE.wave(e.head, x0, xm - x0, wy, wh, c.mu || t.mute ? '#3a2824' : chosen(c) ? '#ffe3d4' : '#e33023'); if (e.tail) PAGE.wave(e.tail, xm, x1 - xm, wy, wh, p.mu || t.mute ? '#3a2824' : chosen(p) ? '#ffe3d4' : '#e33023'); g.globalAlpha = 1; }
    g.strokeStyle = ink; g.lineWidth = lit ? 1.5 : 1; path(x0, wy, w, wh, true, e.into); g.stroke(); path(x0, wy, w, wh, false, e.out); g.stroke(); line(x0, wy - 2, x0, wy + wh + 2, ink, .75); line(x1, wy - 2, x1, wy + wh + 2, ink, .75);
  } if (hd && x1 > gx + 5) sign(xm, y + hd / 2 + 2, ink);
};
const path = (x, y, w, h, up, b) => { const n = clamp(Math.ceil(w / 5), 4, 26); g.beginPath(); for (let i = 0; i <= n; i++) { const u = i / n, v = y + h * (1 - X.bow(up ? u : 1 - u, b)); if (i) g.lineTo(x + u * w, v); else g.moveTo(x, v); } };
const sign = (x, y, ink) => { box(x - 5, y - 5, 10, 10, 2, '#110c0b', ink); line(x - 2.5, y - 2.5, x + 2.5, y + 2.5, ink, 1); line(x - 2.5, y + 2.5, x + 2.5, y - 2.5, ink, 1); };
// Is the hand on one of them, and what does it do there? side: which one it is, tip: what is said about it
const got = (a, t, e, side, wy, wh, tip) => { const { p, c } = e; if (a.press) { TR.act = { k: 'xf', h: t.slot, id: c.id, side, e, x: U.x, py: U.y, p: PAGE.B(U.x), wy, wh }; choose(t.slot); if (!chosen(p) && !chosen(c)) { TR.sel = new Set([c.id]); TR.pat.clear(); } } if (a.dbl) { TR.act = null; off(t, c.id); } if (a.right) { choose(t.slot); P.list(U.x, U.y, menu(t, e)); } if (a.hot) U.tip = tip; return a.hot; };
// What of it the hand can take: either end, the middle (up and down), and the little sign where the two meet, for both ends at once
const hands = (t, e, y, h) => {
  const { X: at, gx, gw } = PAGE, { p, c } = e, id = c.id; if (p.lk || c.lk) return; const x0 = at(e.at - e.a), xm = at(e.at), x1 = at(e.at + e.b), hd = h >= 34 ? 14 : 0, wy = y + hd + 3, wh = h - hd - 6, wide = x1 - x0; if (x1 < gx || x0 > gx + gw || wh < 5) return; let on = false;
  if (wide >= 26 && wh >= 14) on = got(area('xm' + id, x0 + 6, wy, wide - 12, h > 40 ? wh * .55 : wh * .4, 'ns-resize'), t, e, 'm', wy, wh, 'They cross over here. Drag up or down: the next one comes sooner or later. Double-click: no crossfade. Right-click for the rest');
  if (wide >= 18) { on = got(area('xl' + id, x0 - 5, wy, 9, wh, 'ew-resize'), t, e, 'l', wy, wh, 'Drag to begin the crossfade sooner or later. With Option, both ends') || on; on = got(area('xr' + id, x1 - 4, wy, 9, wh, 'ew-resize'), t, e, 'r', wy, wh, 'Drag to make the crossfade longer or shorter. With Option, both ends') || on; }
  if (hd) on = got(area('xb' + id, xm - 7, y + 1, 14, hd + 2, 'ew-resize'), t, e, 'b', wy, wh, 'A crossfade. Drag right to make it longer, left to make it shorter. Double-click: none. Right-click for the rest') || on; if (on) draw(t, e, y, h, true);
};
// While it is held: what it would become if you let go now. Every frame, before the rows are drawn
export const goes = () => {
  const A = TR.act; if (A?.k !== 'xf') return; const t = M.heads.get(A.h), l = t?.clips, c = l?.find(q => q.id === A.id), p = c && X.before(l, c, lie()); if (!p) { TR.act = { k: 'none' }; return; } const { e } = A, g0 = PAGE.grid(), grid = U.meta ? 0 : g0 > 0 ? Math.min(g0, STEP) : g0, d = PAGE.B(U.x) - A.p, near = v => grid > 0 ? Math.round(v / grid) * grid : v, [ma, mb] = X.most(p, { ...c, xf: undefined }, l, lie(), M.bpm, secs); let a = e.a, b = e.b, by = c.xf[3] ?? 0;
  if (U.moved > 2) { if (A.side === 'm') by = X.bent(e.into[0], X.middle(e.into) - (U.y - A.py) / A.wh); else { const both = U.alt || A.side === 'b'; if (A.side === 'l' || both) a = near(e.a + (A.side === 'l' ? -d : d)); if (A.side === 'r' || both) b = near(e.b + (A.side === 'l' ? -d : d)); } a = clamp(a, 0, ma); b = clamp(b, 0, mb); if (a + b < 1 / 64) { if (A.side === 'l') a = Math.min(ma, 1 / 64); else b = Math.min(mb, 1 / 64); } }
  A.to = [a, b, by]; A.now = entry(p, c, [a, b, c.xf[2], by]) ?? e;
};
export const label = y => { const A = TR.act; if (A?.k !== 'xf' || !A.to || U.moved < 3) return; PAGE.label(U.x, y, A.side === 'm' ? `The next one comes ${Math.abs(A.to[2]) < .005 ? 'evenly' : `${Math.round(Math.abs(A.to[2]) * 100)} % ${A.to[2] > 0 ? 'sooner' : 'later'}`}` : beatsText(A.to[0] + A.to[1])); };
export const done = A => { if (!A.to || U.moved < 3) return; const t = M.heads.get(A.h), c = t?.clips.find(q => q.id === A.id); if (!c) return; const r = X.cross(t.clips, A.id, A.to[0], A.to[1], lie(), M.bpm, secs, { exact: true, kind: c.xf?.[2], by: A.to[2] }); if (r.list) commit([[A.h, r.list]]); };
const off = (t, id) => commit([[t.slot, X.apart(t.clips, id)]]);
const menu = (t, e) => {
  const { c } = e, set = (a, b, kind = c.xf[2], by = c.xf[3] ?? 0) => { const r = X.cross(t.clips, c.id, a, b, lie(), M.bpm, secs, { kind, by }); if (r.list) commit([[t.slot, r.list]]); tell([r]); }, is = n => Math.abs(e.a + e.b - n) < 1e-3, how = (n, kind, by) => [n, () => set(e.a, e.b, kind, by), (c.xf[2] || 0) === kind && Math.abs((c.xf[3] ?? 0) - by) < .005];
  return [...[['A Sixteenth', .25], ['An Eighth', .5], ['A Beat', 1], ['A Bar', 4]].map(([n, v]) => [`${n} Long`, () => set(v / 2, v / 2), is(v)]), null, how('Evenly', 0, 0), how('In an S', 2, 0), how('The Next One Comes Sooner', 0, .4), how('The Next One Comes Later', 0, -.4), null, ['No Crossfade', () => off(t, c.id), false, false, show('Shift+X')]];
};

// ---------------------------------------------------------------- the command
const EMPTY = 'Nothing is left of the two sounds beyond the place where they meet, so they can\'t cross over';
// l: what came of each pair (cross.js). It says so when a crossing got shorter than it was meant to be, or couldn't be
const tell = l => { const got = l.filter(r => !r.why), none = l.length - got.length, less = got.filter(r => r.less); if (!got.length) return P.toast(EMPTY); if (none) return P.toast(`${got.length} of ${l.length} cross over. The others have nothing left of their sounds there`); if (less.length) P.toast(less.length === 1 ? `That is all there is left of the two sounds there: ${beatsText(less[0].a + less[0].b)}` : `${less.length} of them are shorter: there is no more of the sounds there`); };
// Where the chosen regions touch one another. Of one that is chosen alone on its track: where it touches those beside it. [track, the region that comes, the one that goes]
export const pairs = () => { const o = []; for (const h of new Set(sounds().map(([h]) => h))) { const n = h.clips.filter(chosen).length; for (const c of h.clips) { if (c.l >= 0) continue; const p = X.before(h.clips, c, lie()); if (p && (n > 1 ? chosen(p) && chosen(c) : chosen(p) || chosen(c))) o.push([h, c, p]); } } return o; };
const crossed = () => { const l = pairs(); return l.length > 0 && l.every(([h, c]) => of(h).first.has(c.id)); };
export const crossfade = () => {
  PAGE.fresh(); if (!sounds().length) return stuck(true); const all = pairs(); if (!all.length) return P.toast('Choose two regions of sound that touch: where the one ends and the other begins they can cross over'); const l = all.filter(([, c, p]) => !c.lk && !p.lk); if (!l.length) return unlocked(all.flatMap(([, c, p]) => [c, p]).filter(c => c.lk)); const took = crossed(), by = new Map(), got = [];
  for (const [h, c] of l) { const now = by.get(h) ?? h.clips; if (took) { by.set(h, X.apart(now, c.id)); continue; } if (of(h).first.has(c.id)) continue; const r = X.cross(now, c.id, STEP, STEP, lie(), M.bpm, secs); got.push(r); if (r.list) by.set(h, r.list); } if (by.size) commit([...by].map(([h, list]) => [h.slot, list])); if (!took) tell(got);
};
def('crossfade', () => VIEW.now === 'tracks' && TR.sel.size && crossed() ? 'No Crossfade' : 'Crossfade', ['Shift+X'], crossfade, { when: () => VIEW.now === 'tracks', off: () => !TR.sel.size, why: () => stuck(true), tip: 'Where two chosen regions of sound touch, they cross over, a sixteenth long. Again, and they don\'t' });
