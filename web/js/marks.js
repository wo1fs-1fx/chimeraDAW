// Markers: the places along a song that have a name, {id, s, at, name}. One is held by the section it lies in, as a region is (clips.js): it goes along when that is moved, and waits unseen
// while the section is too short for it. In here is what is done with them, without a window (tests/marks.mjs). markpage.js draws them, host/marks.mm keeps them.
import { start, put, EPS } from './clips.js';
// Those that are on the line now, in order: [beat, marker]
export const placed = (list, L) => list.map(m => [start(m, L), m]).filter(q => q[0] !== null).sort((a, b) => a[0] - b[0] || a[1].id - b[1].id);
// "Marker 3", the first number nobody has
export const named = list => { const had = new Set(list.map(m => m.name)); let n = 1; while (had.has(`Marker ${n}`)) n++; return `Marker ${n}`; };
// A new one at beat p. Where one is already, that one stays as it is: a place has one name
export const add = (list, p, L, name) => { const o = put({ id: list.reduce((n, m) => Math.max(n, m.id), 0) + 1, name: name || named(list) }, p, L), at = start(o, L), had = placed(list, L).find(q => Math.abs(q[0] - at) < EPS)?.[1]; return had ? { list, m: had, had: true } : { list: [...list, o], m: o, had: false }; };
// Moved to beat p. On top of another it takes that one's place, or the two could never be told apart
export const move = (list, id, p, L) => { const o = list.find(m => m.id === id); if (!o) return list; const n = put(o, p, L), at = start(n, L); return list.filter(m => m.id === id || start(m, L) === null || Math.abs(start(m, L) - at) >= EPS).map(m => m.id === id ? n : m); };
export const rename = (list, id, name) => list.map(m => m.id === id ? { ...m, name } : m); export const drop = (list, id) => list.filter(m => m.id !== id);
// The one after beat p, or the one before it. Going back from just behind one leads to the one before that, so pressing it again and again goes on; `near` is how far just behind is. null: there is none
export const next = (list, L, p) => placed(list, L).find(q => q[0] > p + EPS) ?? null; export const last = (list, L, p, near = EPS) => placed(list, L).findLast(q => q[0] < p - Math.max(near, EPS)) ?? null;
// The one a beat lies in: it reaches up to the next
export const under = (list, L, p) => placed(list, L).findLast(q => q[0] <= p + EPS) ?? null;
