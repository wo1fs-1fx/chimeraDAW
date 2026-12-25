// What can be done with the pins of a region (warp.js says what they are), as plain functions: a region goes in, a new one comes out. The editor of a region draws them and holds them for the hand (pinning.js), and
// tests/cross.mjs tries every one of them. Places are in seconds on the straight sound (u), unless they say beats; hits are in frames of the file, as they come with its picture (waves.js).
import { perBeat, dir, body } from './clips.js';
import { SLOW, MOST, NEAR, r6, at, back, tidy, needed, turns } from './warp.js';
const RATE = 48000, WHOLE = 1e-6;
// The stretch of it that is heard, or one turn of it if it goes round; and between the beats of a region and the places on its sound
export const span = (c, song) => { const n = body(c) * perBeat(c, song); return c.rv ? [c.off - n, c.off] : [c.off, c.off + n]; };
export const beat = (c, u, song) => (u - c.off) * dir(c) / perBeat(c, song), place = (c, x, song) => c.off + dir(c) * x * perBeat(c, song);
// Those that somebody put there. A quiet one that lies well inside of it by now (the region was made longer) can be taken hold of like the others
export const own = c => (c.pins ?? []).filter(p => !p[2]).length;
// Why it can't have any: the takes of a region are several sounds, and notes are none. null: it can
export const cant = c => c.l >= 0 ? 'That is for regions of sound. This one plays notes' : c.tk ? 'takes' : null;
// A region that goes at its own speed follows the song from its first pin on: a beat is a place in the song. Right now it sounds the same
export const follow = (c, song) => c.sy === 2 ? { ...c, sy: 0, bpm: 60 / perBeat(c, song) } : c;

const none = c => { const { pins, ...q } = c; void pins; return q; }, given = (c, l) => { const w = needed(tidy(l)); return w ? { ...none(c), pins: w } : none(c); };
// Its two ends hold still, unless something is pinned there already
const held = (c, song) => { const l = [...(c.pins ?? [])]; for (const u of span(c, song)) if (!l.some(p => Math.abs(p[0] - u) < NEAR)) l.push([r6(u), r6(at(c.pins, u)), 1]); return l.sort((a, b) => a[0] - b[0]); };
// How far a pin can go before what is beside it would be stretched or squeezed too much: between a and b
export const reach = (l, i) => { const p = l[i], q = l[i - 1], r = l[i + 1]; let a = -1e9, b = 1e9; if (q) { const d = p[1] - q[1]; a = Math.max(a, q[0] + d / SLOW); b = Math.min(b, q[0] + d * SLOW); } if (r) { const d = r[1] - p[1]; b = Math.min(b, r[0] - d / SLOW); a = Math.max(a, r[0] - d * SLOW); } return [a, b]; };
// The hit nearest to a place, no further away than so many seconds of the file: where it is in the file. null: there is none
export const nearest = (c, hits, u, most) => { const t = at(c.pins, u); let best = null, d = most; for (const h of hits) { const e = Math.abs(h / RATE - t); if (e <= d) { d = e; best = h / RATE; } } return best; };
// A pin at a place in the file, where that is now: by itself it changes nothing. Gives back the region, and which of its pins it is
export const pin = (c0, t, song) => { const c = follow(c0, song), was = c.pins?.findIndex(p => Math.abs(p[1] - t) < .0015) ?? -1; if (was >= 0) return [c.pins[was][2] ? { ...c, pins: c.pins.map((p, i) => i === was ? [p[0], p[1]] : p) } : c, was]; const l = held(c, song).filter(p => !p[2] || Math.abs(p[1] - t) > NEAR); l.push([r6(back(c.pins, t)), r6(t)]); l.sort((a, b) => a[0] - b[0]); const q = given(c, l); return [q, q.pins.findIndex(p => p[1] === r6(t))]; };
// Pin i goes to a place, as far as it can; what lies beyond the pins on both sides stays where it is
export const move = (c, i, u, song) => { const l = held(c, song), p = c.pins[i], k = l.indexOf(p); if (k < 0) return c; const [a, b] = reach(l, k); if (a > b) return c; l[k] = [r6(Math.max(a, Math.min(b, u))), p[1]]; return given(c, l); };
// Without one of them. When nobody's pin is left, the ends hold nothing any more either
export const drop = (c, i, song) => { const l = c.pins.filter((_, k) => k !== i); return l.some(p => !p[2]) ? given(c, l) : out(c, song); };
// Without any: every hit is back where it was before the first of them was put in. sec: how long the file is, so that it asks for no more than there is
export const out = (c, song, sec = 1e9) => { if (!c.pins) return c; const k = perBeat(c, song), n = body(c) * k, q = none(c); q.off = c.rv ? Math.max(Math.min(n, sec), Math.min(sec, c.off)) : Math.max(0, Math.min(Math.max(0, sec - n), c.off)); return q; };

// Every hit that is heard in it, in seconds of the file and in order. One right at an end is the end
const heard = (c, hits, song) => { const [a, b] = span(c, song), o = []; for (const h of hits) { const t = h / RATE, u = back(c.pins, t); if (u > a + NEAR && u < b - NEAR) o.push(t); } return o; };
// A pin on each of them, where they are. Gives back the region and how many are new
export const every = (c0, hits, song) => { const c = follow(c0, song), l = held(c, song); let n = 0; for (const t of heard(c, hits, song)) if (!l.some(p => Math.abs(p[1] - t) < NEAR && !p[2])) { l.push([r6(back(c.pins, t)), r6(t)]); n++; } if (!n) return [c0, 0]; const w = tidy(l.filter(p => !p[2] || !l.some(q => !q[2] && Math.abs(q[1] - p[1]) < NEAR))); return [{ ...none(c), pins: w }, n]; };
// Every hit, and everything that is pinned already, goes to the nearest line of the grid: all the way, or by a part of it (0 to 1). Where two want the same line the nearer one gets it, and the other goes along between its neighbors. Nothing goes
// further than half a line, nothing is stretched by more than there is sense in, and a hit whose line is the end of the region belongs to what comes next and stays. grid: in beats. from: where on the line of the song the region
// begins. Gives back the region and how many hits were moved
export const straight = (c0, hits, grid, much, from, song) => {
  const c = follow(c0, song), [a, b] = span(c, song), k = perBeat(c, song), lines = new Map(), last = from + body(c), ask = t => { const u = back(c.pins, t); if (u < a - NEAR || u > b + NEAR) return; const x = from + (u - c.off) * dir(c) / k, n = Math.round(x / grid), y = n * grid; if (y > last - 1e-6 || y < from - 1e-6) return; const d = Math.abs(x - y), w = lines.get(n); if (!w || d < w.d) lines.set(n, { t, u, d, to: u + (place(c, y - from, song) - u) * much }); };
  for (const p of c.pins ?? []) if (!p[2]) ask(p[1]); for (const t of heard(c, hits, song)) ask(t); const l = [...lines.values()].sort((p, q) => p.u - q.u), o = []; let n = 0; if (!l.length) return [c0, 0];
  const ends = held(c, song).filter(p => p[0] < a + NEAR || p[0] > b - NEAR), fits = (p, q) => { const du = q[0] - p[0], dt = q[1] - p[1]; return du > 1e-4 && dt > du / SLOW && dt < du * SLOW; };
  for (const h of l) { const p = [r6(h.to), r6(h.t)]; if (o.length && !fits(o[o.length - 1], p)) { if (h.d >= l.find(q => r6(q.t) === o[o.length - 1][1]).d) continue; o.pop(); if (o.length && !fits(o[o.length - 1], p)) continue; } o.push(p); }
  for (const p of o) if (Math.abs(p[0] - back(c.pins, p[1])) > 1e-5) n++; const near = q => o.some(p => (p[0] < q[0] ? !fits(p, q) : !fits(q, p)) || Math.abs(p[0] - q[0]) < NEAR); return [given(c, [...o, ...ends.filter(q => !near(q))]), n];
};

// ---------------------------------------------------------------- for the picture, and for whatever plays a part of the file by itself
// The pieces it is drawn in between two places on the straight sound: [from, to, where in the file, to where], all in seconds. o: a list that is used again
export const pieces = (w, a, b, o = []) => { o.length = 0; let p = a, q = at(w, a); if (w) for (const x of w) { if (x[0] <= a + WHOLE) continue; if (x[0] >= b - WHOLE) break; o.push([p, x[0], q, x[1]]); [p, q] = x; } o.push([p, b, q, at(w, b)]); return o; };
// A stretch of it, from x0 to x1 beats after its beginning, as something that has no pins: where it begins and ends in the file, and at what tempo that is as long as it has to be. Between two hits that are pinned it is the same to the ear; over one it goes at the pace of all of it
export const plain = (c, x0, x1, song) => { const a = at(c.pins, place(c, x0, song)), b = at(c.pins, place(c, x1, song)), s = Math.abs(b - a); return { a: Math.min(a, b), b: Math.max(a, b), bpm: c.pins && c.sy !== 2 && s > 1e-6 ? r6(60 * (x1 - x0) / s) : c.bpm }; };
// Is the sound really stretched somewhere in it, or between two places on it?
export const bends = (c, a = -1e9, b = 1e9) => turns(c.pins).some(u => u > a + NEAR && u < b - NEAR);
