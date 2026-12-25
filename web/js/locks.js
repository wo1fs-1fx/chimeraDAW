// Everyday edits of regions as plain functions, like clips.js: a list goes in, a new one comes out, so that tests/locks.mjs can try every one of them. What the hand does with them is in daily.js.
//
// A locked region (lk) stays as it is. No edit has to think of that: whatever is about to be written goes through hold(), which puts back what an edit did to a locked one, and what was laid over it makes room.
import { start, lay1, put, slip, perBeat, dir, order, turn, cutAt, body, EPS } from './clips.js';
// Without its lock, like a copy. The field is gone then and not 0, because that is how the app keeps it
export const freed = c => { if (c.lk === undefined) return c; const { lk, ...q } = c; void lk; return q; };
// As much of a name as the app keeps: so many characters, and so many bytes (host/util.h, cut), but never half of one. A message with half a character in it is thrown away as a whole
export const short = (s, most, bytes = most) => { let o = '', b = 0, n = 0; for (const c of s) { const u = c.codePointAt(0); b += u < 128 ? 1 : u < 2048 ? 2 : u < 65536 ? 3 : 4; if (b > bytes || n++ >= most) break; o += c; } return o; };
const text = ({ lk, ...c }) => JSON.stringify(c), same = (a, b) => a === b || text(a) === text(b), alike = (a, b) => a.length === b.length && a.every(c => b.some(q => q.id === c.id && !q.lk === !c.lk && same(q, c)));

// sets: [track, its regions as an edit wants them], was: the regions a track has now. Gives back what may be written, and the locked regions somebody wanted to change. A track of which nothing is left to
// change isn't in it any more, so that an edit that does nothing is no step. A copy of a locked region is free. And one that would lie wholly under a locked one would be gone, though nobody deleted it: then nothing is moved
export const hold = (sets, was, L, song, newId) => {
  const home = new Map(); for (const [h] of sets) for (const c of was(h)) if (c.lk) home.set(c.id, h); if (!home.size && !sets.some(([, l]) => l.some(c => c.lk))) return { sets, stuck: [] };
  const stuck = [], out = [], left = new Set(), want = new Set(); for (const [h, l] of sets) {
    const old = was(h), had = new Set(old.map(c => c.id)), list = l.filter(c => (home.get(c.id) ?? h) === h).map(c => c.lk && !had.has(c.id) ? freed(c) : c), back = old.filter(c => c.lk && !list.some(q => q.id === c.id && same(q, c)));
    stuck.push(...back); const now = back.length ? lay1(list, back, L, song, newId) : list; for (const c of l) want.add(c.id); for (const c of now) left.add(c.id); if (!back.length || !alike(now, old)) out.push([h, now]); }
  return { sets: stuck.length && sets.some(([h]) => was(h).some(c => want.has(c.id) && !left.has(c.id))) ? [] : out, stuck };
};
// Those of the chosen regions of a track that an edit can have
export const loose = (clips, sel) => new Set(clips.filter(c => sel.has(c.id) && !c.lk).map(c => c.id));

// Everything that begins at a place or after it
export const after = (clips, p, L) => order(clips, L).filter(c => { const a = start(c, L); return a !== null && a >= p - EPS; });
// These regions, moved together so that the first of them begins at p
export const begin = (clips, p, L) => { const a = Math.min(...clips.map(c => start(c, L) ?? 1e9)); return a > 1e8 ? clips : clips.map(c => { const s = start(c, L); return s === null ? c : put(c, p + s - a, L); }); };
// How long a region gets when it goes round as far as `to` on the line, but never over the next one on its track, as in Logic. null: there is no room behind it
export const reach = (c, list, to, L) => {
  const a = start(c, L); if (a === null) return null; const z = a + body(c);
  for (const q of list) { const p = q.id === c.id ? null : start(q, L); if (p !== null && p + q.len > z + EPS) to = Math.min(to, Math.max(p, z)); }
  return to > z + EPS ? to - a : null;
};
// Where a region that goes round begins again, in beats from its start
export const rounds = c => { const o = []; if (c.lp > 0) for (let x = c.lp; x < c.len - 1 / 64 && o.length < 512; x += c.lp) o.push(x); return o; };
// The same stretch of the song with something else of the sound in it, d beats later. Notes go round, a sound has two ends: how far it really went is the second thing this gives back
export const slide = (c, d, song, sec) => { if (c.l >= 0) return [{ ...c, off: c.off - d }, d]; const k = perBeat(c, song) * dir(c), n = slip(c, -d * k, song, sec); return [n, (c.off - n.off) / k]; };
// All of it in another length: a sound plays faster or slower, between a quarter and four times the tempo of the song, and keeps its pitch or goes with it like tape, whichever way it follows (sy). One that didn't follow
// at all does now. left: its end stays where it is. Notes lie on steps, so with them there is no such thing
export const stretch = (c, len, left, L, song) => {
  const a = start(c, L), tempo = 60 / perBeat(c, song), lo = Math.min(1, Math.max(20, song / 4) / tempo) * c.len, hi = Math.max(1, Math.min(999, song * 4) / tempo) * c.len, n = Math.max(lo, 1 / 32, Math.min(hi, left ? a + c.len : 4096, len)), k = n / c.len;
  if (c.l >= 0 || Math.abs(k - 1) < 1e-9) return c; const z = { ...c, len: n, bpm: tempo * k, sy: c.sy === 2 ? 0 : c.sy, lp: turn(c.lp * k), fi: c.fi * k, fo: c.fo * k }; return left ? put(z, a + c.len - n, L) : z;
};
// Part of a track, from a to b along the line (marquee.js): its regions with a cut where one of the two ends runs across them, and which of them are inside. A locked one stays whole, and outside. If there was nothing to
// cut it is the same list. A piece shorter than a 64th of a beat is never made, so by that much one may stick out
export const inside = (clips, a, b, L, song, newId) => {
  const ids = new Set(); let did = false; const out = clips.flatMap(c => { const s = start(c, L); if (c.lk || s === null || s + c.len <= a + EPS || s >= b - EPS) return [c]; const r = cutAt(c, [a - s, b - s].filter(x => x > EPS && x < c.len - EPS), L, song, newId); if (r.length > 1) did = true; for (const q of r) { const p = start(q, L); if (p !== null && p >= a - 1 / 64 - EPS && p + q.len <= b + 1 / 64 + EPS) ids.add(q.id); } return r; });
  return [did ? out : clips, ids];
};
