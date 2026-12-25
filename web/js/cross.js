// The shapes of fades, and regions that cross over, as plain functions: nothing here draws or sends. What the hand does with them is in seams.js. engine/bow.h and host/cross.h have the same rules for the ear, and
// tests/cross.mjs compares the two.
//
// c.ci, c.co: the shape of the fade at its beginning and at its end, [kind, bent], and only if somebody wanted another one than the one there has always been.
// c.xf: this region begins by crossing over from the one that ends where it begins: [beats before that place, beats after it, kind, bent]. What is heard there is the hidden part of the two sounds: what lies in the file before
// the one begins and after the other ends. The regions stay side by side, so every other edit does to them what it does to any region; and where nothing ends at its beginning any more, nothing crosses
import { start, order, perBeat, dir, body, EPS } from './clips.js'; import { same as sameTakes } from './comp.js'; import * as W from './warp.js';
export const ROUND = 0, LINE = 1, S = 2, BOTH = 3, BOW = 8;          // a quarter of a sine wave, as every fade was; a straight line; an S; and an S for two different sounds that cross over: together they are as loud as each is alone. BOW: how far it can be bent
export const bow = (u, b) => { const k0 = b?.[0] ?? ROUND, by = b?.[1] ?? 0; if (by) { const k = -BOW * by; u = Math.expm1(k * u) / Math.expm1(k); } if (k0 === LINE) return u; if (k0 !== ROUND) u = u * u * (3 - 2 * u); return k0 === S ? u : Math.sin(u * Math.PI / 2); };
// What they are called. The first two bent halfway are the slow one and the fast one
export const SHAPES = [['Round', ROUND, 0], ['Straight Line', LINE, 0], ['S', S, 0], ['Slow', LINE, -.5], ['Fast', LINE, .5]];
export const nameOf = b => { const k = b?.[0] ?? ROUND, by = b?.[1] ?? 0, is = SHAPES.find(s => s[1] === k && Math.abs(s[2] - by) < .005); if (is) return is[0]; const n = Math.round(by * 100); return `${['Round', 'Line', 'S'][k]}, ${n > 0 ? '+' : ''}${n}`; };
// Its middle is as high as the hand wants it: how far it has to be bent for that. A little way from straight it stays straight
export const middle = b => bow(.5, b), bent = (kind, m) => { m = Math.max(.001, Math.min(.999, m)); const u = kind === LINE ? m : kind === S ? inverse(m) : kind === BOTH ? inverse(Math.asin(m) * 2 / Math.PI) : Math.asin(m) * 2 / Math.PI, by = Math.max(-1, Math.min(1, Math.log(u / (1 - u)) * 2 / BOW)); return Math.abs(by) < .03 ? 0 : Math.round(by * 100) / 100; };
const inverse = m => { let a = 0, b = 1; for (let i = 0; i < 40; i++) { const u = (a + b) / 2; if (u * u * (3 - 2 * u) < m) a = u; else b = u; } return (a + b) / 2; };
// A region with another shape at one of its ends (ci or co). The one there has always been is no field at all
export const shaped = (c, end, kind, by = 0) => { const { [end]: was, ...q } = c; void was; if (kind || by) q[end] = [kind, by]; return q; };

// ---------------------------------------------------------------- two regions side by side
// The region that ends where this one begins, on the same track. null: there is none
export const before = (clips, c, L) => { const a = start(c, L); if (a === null) return null; let got = null, late = -1; for (const q of clips) { if (q === c || q.id === c.id) continue; const s = start(q, L); if (s !== null && s >= late && s < a && Math.abs(s + q.len - a) < 1e-4) { got = q; late = s; } } return got; };
export const after = (clips, c, L) => { const a = start(c, L); if (a === null) return null; for (const q of clips) { if (q === c || q.id === c.id) continue; const s = start(q, L); if (s !== null && Math.abs(a + c.len - s) < 1e-4) return q; } return null; };
// How many beats of its sound lie hidden before its beginning, and after its end. One that goes round has more of itself there. sec: how long its file is
export const headroom = (c, sec, song) => c.lp > 0 ? c.lp : Math.max(0, (c.rv ? W.back(c.pins, sec) - c.off : c.off - W.back(c.pins, 0)) / perBeat(c, song));
export const tailroom = (c, sec, song) => { if (c.lp > 0) return 1e9; const k = perBeat(c, song), e = c.off + dir(c) * c.len * k; return Math.max(0, (c.rv ? e - W.back(c.pins, 0) : W.back(c.pins, sec) - e) / k); };
// Is what comes the same recording read on? Then the two are one sound that was cut, and they cross at the same gain; two different ones at the same power
export const oneSound = (p, c, song) => {
  if (c.l >= 0 || (p.tk || c.tk ? !sameTakes(p.tk, c.tk) : p.f !== c.f) || !p.rv !== !c.rv || p.sy !== c.sy || p.p !== c.p) return false; const k = perBeat(p, song), turn = p.lp > 0 ? p.len - Math.floor(p.len / p.lp + 1e-6) * p.lp : p.len, here = W.at(c.pins, c.off), on = x => Math.abs(W.at(p.pins, p.off + dir(p) * x * k) - here) * 48000 < 1.5; return on(turn) || (p.lp > 0 && turn < 1e-6 && on(p.lp));
};
// What is really heard of a crossing: as much as was asked for, and no more than there is. p: the one that goes, c: the one that comes. secOf: how long the file of a region is
export const width = (p, c, song, secOf) => { const x = c.xf; if (!x || !p) return null; const a = Math.min(x[0], headroom(c, secOf(c), song), p.len), b = Math.min(x[1], tailroom(p, secOf(p), song), c.len); return a + b < 1e-6 ? null : [a, b]; };
// The two shapes of it, the one that comes and the one that goes. For the picture: [[kind, bent], [kind, bent]]
export const shapes = (p, c, song) => { const one = oneSound(p, c, song), k = c.xf[2] === S ? one ? S : BOTH : one ? LINE : ROUND, by = c.xf[3] ?? 0; return [[k, by], [k, -by]]; };

// ---------------------------------------------------------------- making one
const FRESH = new WeakSet(), made = x => { const v = x.map(W.r6); FRESH.add(v); return v; };          // one that has just been made. The next look at what still crosses (settle) knows by that that it is meant
const bare = (c, fade, shape) => { const { [shape]: was, ...q } = c; void was; q[fade] = 0; return q; };
// How far a crossing may reach on both sides of the place where the two meet: as far as there is sound, and not into their other fades and crossings
export const most = (p, c, clips, L, song, secOf) => { const n = after(clips, c, L), nx = n?.xf ? n.xf[0] : 0, q = p.xf && before(clips, p, L) ? p.xf[1] : p.fi; return [Math.max(0, Math.min(headroom(c, secOf(c), song), p.len - q)), Math.max(0, Math.min(tailroom(p, secOf(p), song), c.len - Math.max(c.fo, nx)))]; };
// The region id crosses over from the one before it, a beats before the place where they meet and b after it. Where one of the sounds has not so much there, the other one takes more, unless both are meant to be just so (exact).
// Gives back { list, a, b, less: it got shorter than it was meant to be }, or { why }: 'apart' (nothing ends there), 'empty' (neither has anything there)
export const cross = (clips, id, a, b, L, song, secOf, { exact = false, kind, by } = {}) => {
  const c = clips.find(q => q.id === id), p = c && before(clips, c, L); if (!p || c.l >= 0) return { why: 'apart' }; const [ma, mb] = most(p, c, clips, L, song, secOf), n = a + b; let x = Math.min(a, ma), y = Math.min(b, mb); if (!exact) { if (x < a) y = Math.min(mb, n - x); if (y < b) x = Math.min(ma, n - y); } if (x + y < 1 / 256) return { why: 'empty', p, c };
  const xf = made([x, y, kind ?? c.xf?.[2] ?? 0, by ?? c.xf?.[3] ?? 0]); return { list: clips.map(q => q === p ? bare(q, 'fo', 'co') : q === c ? { ...bare(q, 'fi', 'ci'), xf } : q), a: x, b: y, less: x + y < n - 1e-3, p, c };
};
export const apart = (clips, id) => clips.map(c => { if (c.id !== id || !c.xf) return c; const { xf, ...q } = c; void xf; return q; });

// Whatever is about to be written goes through here, after every edit: a crossing goes where the two regions of it were pulled apart, and stays where they only were cut, joined, moved together or copied together. sets: [track, its regions as an
// edit wants them]. was: the regions that are there now, track by track, as [track, regions]
export const settle = (sets, was, L) => {
  if (!sets.some(([, l]) => l.some(c => c.xf)) && !was.some(([, l]) => l.some(c => c.xf))) return sets; const old = new Map(); for (const [, l] of was) for (const c of l) old.set(c.id, [c, l]);
  return sets.map(([h, l]) => { let any = false; const now = l.map(c => {
    const o = old.get(c.id), had = o?.[0].xf; if (!c.xf && !had) return c; const n = before(l, c, L); if (c.xf && FRESH.has(c.xf) && n) return c; const m = o ? before(o[1], o[0], L) : null;
    const fade = n && ((c.fi > 0) || n.fo > 0);          /* somebody asked for a fade there instead */ if (c.xf) { if (n && !fade && (o ? m && (n.id === m.id || n.f === m.f) : !old.has(n.id))) return c; any = true; const { xf, ...q } = c; void xf; return q; }
    if (n && m && !(n.fo > 0) && n.id === m.id && Math.abs(start(c, L) - start(o[0], L)) > EPS) { any = true; return { ...bare(c, 'fi', 'ci'), xf: had }; } return c;          /* the edge between the two was moved: what was laid over it has been cut anew, and they still meet */
  }); for (const c of l) if (c.xf) FRESH.delete(c.xf); return [h, any ? now : l]; });
};
// Regions were put down over the ends of others, which are cut back: they cross over where they lay over one another. was: the track before, now: after, moved: which were put down
export const overlaps = (was, now, moved, L, song, secOf) => {
  let out = now; const old = new Map(was.map(c => [c.id, c])); for (const c of order(now, L)) { const p = before(now, c, L); if (!p || c.l >= 0 || p.l >= 0 || c.xf || moved.has(c.id) === moved.has(p.id)) continue; const a = start(c, L);
    if (moved.has(c.id)) { const q = old.get(p.id), e = q ? start(q, L) + q.len : 0; if (e > a + 1 / 64) { const r = cross(out, c.id, 0, Math.min(e - a, c.len), L, song, secOf, { exact: true }); if (r.list) out = r.list; } }
    else { const q = old.get(c.id), s = q ? start(q, L) : 1e9; if (s < a - 1 / 64) { const r = cross(out, c.id, Math.min(a - s, p.len), 0, L, song, secOf, { exact: true }); if (r.list) out = r.list; } } } return out;
};
