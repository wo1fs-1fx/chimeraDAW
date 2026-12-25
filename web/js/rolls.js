// The notes of a pattern as a list, and everything that can be done with them: move, copy, lengthen, transpose, quantize and the rest. Nothing in here knows
// the window or the song, so it runs without either (tests/rolls.mjs). The piano roll (roll.js) and the drum grid (hits.js) both work with it.
//
// A pattern is eight lanes with room for one note on every step. In which lane a note lies says nothing about it, it only has to lie somewhere. So an edit takes
// the notes out as a list, changes the list, and lays it into lanes again. A note there is no room for is never dropped quietly: write says how many there are,
// and then the edit is not made at all.
//
// A note: { a, p, s }. a: its lane. p: the step of the pattern it plays on. s: what a step holds everywhere on the page,
// [note repeat, velocity, chance, start offset in % of a step, step of the scale, length in quarter steps, flags]
export const STEPS = 128, LANES = 8, FAR = 75, SLIDE = 1, SHARP = 64, FLAT = 128, OUT = SHARP | FLAT; const clamp = (v, a, b) => v < a ? a : v > b ? b : v, whole = v => Math.round(v) + 0;
// How many semitones a note lies beside its step of the scale: one up, one down, or none
export const beside = f => (f >> 6 & 1) - (f >> 7 & 1);
// When a note begins and ends, in steps. sw: how late the song's swing makes every second sixteenth, in steps
export const start = (n, sw = 0) => n.p + (n.p & 1 ? sw : 0) + n.s[3] / 100, end = (n, sw = 0) => start(n, sw) + n.s[5] / 4;
// A moment in the pattern as a step and how far beside it the note lies: the nearest step, and halfway between two the earlier one
export const at = (t, sw = 0) => { let p = 0, d = 1e9; for (let i = Math.floor(t) - 1; i <= Math.floor(t) + 2; i++) { const x = t - i - (i & 1 ? sw : 0); if (Math.abs(x) < Math.abs(d) - 1e-6) { d = x; p = i; } } return [p, clamp(whole(d * 100), -FAR, FAR)]; };
// The grids there are, and how far apart their lines are, in steps
export const GRIDS = [['Bar', 16], ['1/2', 8], ['1/4', 4], ['1/8', 2], ['1/16', 1], ['1/32', .5], ['1/8 Triplet', 4 / 3], ['1/16 Triplet', 2 / 3]];
// The line of a grid that is nearest to a moment. With swing, every second sixteenth is where it is played
export const near = (t, every, sw = 0) => { if (!sw || every > 1 || (every !== 1 && every !== .5)) return whole(t / every) * every; let b = 0, d = 1e9; for (let i = Math.floor(t) - 2; i <= Math.floor(t) + 2; i++) for (let k = 0; k < 1; k += every) { const w = q => q + (q & 1 ? sw : 0), x = w(i) + (w(i + 1) - w(i)) * k; if (Math.abs(t - x) < d - 1e-9) { d = Math.abs(t - x); b = x; } } return b; };
// The line a moment comes after: where a note begins that is written by a click there
export const cell = (t, every, sw = 0) => { const b = near(t, every, sw); if (b <= t + 1e-6) return b; if (every !== 1 && every !== .5) return b - every; let x = -1e9; for (let i = Math.floor(t) - 2; i <= Math.floor(t) + 1; i++) for (let k = 0; k < 1; k += every) { const w = q => q + (q & 1 ? sw : 0), y = w(i) + (w(i + 1) - w(i)) * k; if (y <= t + 1e-6 && y > x) x = y; } return x; };
const set = (n, i, v) => { const s = [...n.s]; s[i] = v; return { ...n, s }; }, here = (n, p, off) => { const s = [...n.s]; s[3] = off; return { ...n, p, s }; }, order = (x, y) => start(x) - start(y);

// ---------------------------------------------------------------- a pattern as a list, and back
// How long the pattern is: as long as its longest lane that plays anything
export const span = L => { let n = L[0].len; for (const l of L) if (l.len > n) for (let i = 0; i < l.len; i++) if (l.s[i]) { n = l.len; break; } return clamp(n, 1, STEPS); };
// A lane that is shorter than the pattern plays round and round. If it goes into the pattern evenly, its notes are there as often as they play, and each is a note of its own. If it doesn't,
// it drifts against the others: that is kept, and what only comes round again is marked (again)
export const read = L => { const N = span(L), notes = []; L.forEach((l, a) => { const odd = N % l.len > 0; for (let i = 0; i < l.len; i++) if (l.s[i]) for (let p = (i + l.turn) % l.len, k = 0; p < N; p += l.len, k++) notes.push({ a, p, s: l.s[i], again: odd && k > 0 }); }); return { N, notes: notes.sort(order), lanes: L }; };
// was: what read gave. kept: the notes that stay as they are. put: the ones that were changed or are new. Each goes back into its own lane if there is room, or else into the first that has some.
// N: how long the pattern is to be. one: for an instrument that plays one note at a time, which listens to the first lane. bare: it gets longer because notes are put behind it, so what may
// still lie there from before stays away.
// Gives { lanes, lost, at }: the lanes, how many of put found no room, and where each of them lies now, as [lane, step]
export const write = (was, kept, put, N = was.N, one = false, bare = false) => {
  const T = was.lanes.map(l => { const odd = was.N % l.len > 0 && l.len < N; return { l, odd, len: odd ? l.len : N, s: new Map() }; }), pos = (t, p) => t.odd ? ((p - t.l.turn) % t.len + t.len) % t.len : p, at = put.map(() => null);
  for (const n of kept) if (!n.again) { const t = T[n.a]; if (!t.odd || n.p < t.len) t.s.set(pos(t, n.p), n.s); }
  const fits = (a, p) => { const t = T[a]; return !t.l.mute && p >= 0 && p < t.len && !t.s.has(pos(t, p)); }, lay = (i, a, p, s) => { T[a].s.set(pos(T[a], p), s); at[i] = [a, p]; }, home = (n, p) => { if (n.a >= 0 && fits(n.a, p)) return n.a; for (let a = 0; a < (one ? 1 : LANES); a++) if (fits(a, p)) return a; return -1; };
  put.forEach((n, i) => { const a = home(n, n.p); if (a >= 0) lay(i, a, n.p, n.s); });
  // a step that is full: a note that lies well beside it can as well be written on the next one
  put.forEach((n, i) => { if (!at[i]) for (const d of n.s[3] < 0 ? [-1, 1] : [1, -1]) { const o = n.s[3] - d * 100, a = Math.abs(o) <= FAR ? home(n, n.p + d) : -1; if (a >= 0) return lay(i, a, n.p + d, here(n, 0, o).s); } });
  const lanes = T.map(({ l, odd, len, s }, a) => {
    const had = new Map(); for (let i = 0; i < l.len; i++) if (l.s[i]) { if (odd) had.set(i, l.s[i]); else for (let p = (i + l.turn) % l.len; p < was.N; p += l.len) had.set(p, l.s[i]); }
    let same = had.size === s.size && (l.len === len || (!s.size && a > 0 && (l.len !== was.N || !l.s.some(Boolean))));          /* a lane that is empty stays as it is, unless something waits behind its end */ if (same) for (const [i, q] of s) if (had.get(i) !== q) { same = false; break; }
    if (same) return { len: l.len, turn: l.turn, mute: l.mute, s: l.s.map((q, i) => q && [i, ...q]).filter(Boolean) };
    if (odd || l.len === was.N) for (let i = bare && !odd ? Math.max(l.len, N) : l.len; i < STEPS; i++) if (l.s[i] && !s.has(i)) s.set(i, l.s[i]);          /* what lies behind the end of a lane that was made shorter is still there when it gets longer again */
    return { len, turn: odd ? l.turn : 0, mute: l.mute, s: [...s].sort((x, y) => x[0] - y[0]).map(([i, q]) => [i, ...q]) }; });
  return { lanes, lost: at.filter(q => !q).length, at }; };
// The same for drums and pads, where the lane is which drum it is: every lane keeps its length, and two hits of one drum on one step are one hit, the new one.
// gone: the hits that are taken away first. over: how many others had to go
export const strike = (L, gone, put) => { const T = L.map(l => [...l.s]), at = []; let lost = 0, over = 0; for (const n of gone) T[n.a][n.p] = null; for (const n of put) { if (n.a < 0 || n.a >= LANES || n.p < 0 || n.p >= L[n.a].len) { lost++; at.push(null); continue; } if (T[n.a][n.p]) over++; T[n.a][n.p] = n.s; at.push([n.a, n.p]); } return { lanes: L.map((l, a) => ({ len: l.len, turn: l.turn, mute: l.mute, s: T[a].map((q, i) => q && [i, ...q]).filter(Boolean) })), lost, over, at }; };
export const hitsOf = L => { const o = []; L.forEach((l, a) => { for (let i = 0; i < l.len; i++) if (l.s[i]) o.push({ a, p: i, s: l.s[i] }); }); return o; };
// Lanes as they are sent, the way the page keeps them
export const dense = lanes => lanes.map(n => { const s = new Array(STEPS).fill(null); for (const q of n.s) if (q[0] < STEPS) s[q[0]] = q.slice(1); return { len: n.len, turn: n.turn, mute: n.mute, s }; });

// ---------------------------------------------------------------- pitch. st: the seven steps of the scale, in semitones above the root
export const semis = (st, deg) => { const o = Math.floor(deg / 7); return o * 12 + st[deg - o * 7]; }, keyOf = (st, s) => semis(st, s[4]) + beside(s[6]); export const LOW = -28, HIGH = 63; const MINOR = [0, 2, 3, 5, 7, 8, 10];
// The step of the scale that is exactly this many semitones above the root, or null. A short scale has some notes twice: then the one that is a third or a fifth in other scales as well
export const exact = (st, key) => { const o = Math.floor(key / 12), r = key - o * 12; let d = -1; for (let i = 0; i < 7; i++) if (st[i] === r && (d < 0 || MINOR[i] === r)) d = i; return d < 0 ? null : d + o * 7; };
// The step nearest to a key, whether that is in the scale or not. Between two it is the lower one
export const nearest = (st, key) => { for (let k = 0; k < 12; k++) { const d = exact(st, key - k) ?? exact(st, key + k); if (d !== null) return clamp(d, LOW, HIGH); } return 0; };
// What a note holds when it is to sound on this key: a step of the scale, or one with a sharp or a flat. null: it can't be written down (in the scale of one note most can't)
export const tuned = (st, s, key) => { if (keyOf(st, s) === key) return s; let d = exact(st, key), f = 0; if (d === null) { d = exact(st, key - 1); f = SHARP; if (d === null) { d = exact(st, key + 1); f = FLAT; } } if (d === null || d < LOW || d > HIGH) return null; const q = [...s]; q[4] = d; q[6] = s[6] & ~OUT | f; return q; };
const all = (list, f) => { const o = []; for (const n of list) { const s = f(n.s, n); if (!s) return null; o.push(s === n.s ? n : { ...n, s }); } return o; };          // null as soon as one of them can't
// Up or down the scale. A note beside the scale goes to the next one that is in it, and on from there. A whole octave leaves it beside
const climb = (s, d) => { const f = beside(s[6]), far = d % 7 === 0; let k = s[4]; if (!far && f) { k += d > 0 ? (f > 0 ? 1 : 0) : (f > 0 ? 0 : -1); d -= Math.sign(d); } k += d; if (k < LOW || k > HIGH) return null; const q = [...s]; q[4] = k; if (!far) q[6] &= ~OUT; return q; };
export const steps = (list, d) => d ? all(list, s => climb(s, d)) : list;
export const transpose = (list, st, d) => d ? all(list, s => d % 12 ? tuned(st, s, keyOf(st, s) + d) : climb(s, d / 12 * 7)) : list;          // d in semitones
export const intoScale = (list, st) => all(list, s => { if (!(s[6] & OUT)) return s; const q = [...s]; q[4] = nearest(st, keyOf(st, s)); q[6] &= ~OUT; return q; });
// Upside down between the lowest and the highest of them. inKey: counted in steps of the scale, or else in semitones
export const invert = (list, st, inKey = true) => { if (!list.length) return list; const v = list.map(n => inKey ? n.s[4] + beside(n.s[6]) / 2 : keyOf(st, n.s)), sum = Math.min(...v) + Math.max(...v); return all(list, s => { if (!inKey) return tuned(st, s, sum - keyOf(st, s)); const x = sum - s[4] - beside(s[6]) / 2, d = Math.floor(x), q = [...s]; if (d < LOW || d >= HIGH) return null; q[4] = d; q[6] = s[6] & ~OUT | (x > d && semis(st, d + 1) - semis(st, d) > 1 ? SHARP : 0); return q; }); };
// The chords one click gives, in steps of the scale, so they are always in key: the ones an instrument can have in front of it (engine/seq.h: chordOf)
export const CHORDS = [['One Note', [0]], ['Octave', [0, 7]], ['Power Chord', [0, 4, 7]], ['Triad', [0, 2, 4]], ['Seventh', [0, 2, 4, 6]], ['Sus', [0, 3, 4]], ['Wide', [0, 4, 9, 13]]];
export const chord = (n, kind) => (CHORDS[kind] ?? CHORDS[0])[1].filter(d => n.s[4] + d <= HIGH).map(d => { if (!d) return n; const q = set(n, 4, n.s[4] + d); q.a = -1; return q; });

// ---------------------------------------------------------------- time
// d in steps. By whole steps every note keeps how it lies on the grid; by anything else it goes to the step it is then nearest to
export const shift = (list, d, sw = 0) => list.map(n => Number.isInteger(d) ? { ...n, p: n.p + d } : here(n, ...at(start(n, sw) + d, sw)));
export const lengthen = (list, d) => list.map(n => set(n, 5, clamp(whole(n.s[5] + d), 1, 255)));          // d in quarter steps
export const lengths = (list, f) => list.map(n => set(n, 5, clamp(whole(n.s[5] * f), 1, 255)));
// Where the beat begins that the first of them is on, and how many steps it is from there to where the same can come again: one beat, two, a bar, two or four
export const block = (list, sw = 0) => { let a = 1e9, b = -1e9; for (const n of list) { a = Math.min(a, start(n, sw)); b = Math.max(b, end(n, sw)); } const from = Math.max(0, Math.floor((a + .5) / 4) * 4); let len = 4; while (len < b - from - .26 && len < STEPS) len *= 2; return { from, len }; };
// Twice as slow or twice as fast, from that beat on: where the notes are and how long they last
export const stretch = (list, f, sw = 0, from = block(list, sw).from) => list.map(n => set(here(n, ...at(from + (start(n, sw) - from) * f, sw)), 5, clamp(whole(n.s[5] * f), 1, 255)));
// Backwards. A slide goes from one note into the next, so it changes sides
export const reverse = list => { if (list.length < 2) return list; const when = [...new Set(list.map(n => n.p))].sort((a, b) => a - b), sum = when[0] + when[when.length - 1], into = when.map(p => list.some(n => n.p === p && n.s[6] & SLIDE)); return list.map(n => { const q = here(n, sum - n.p, -n.s[3] + 0); q.s[6] = n.s[6] & ~SLIDE | (into[(when.indexOf(n.p) + 1) % when.length] ? SLIDE : 0); return q; }); };
// Every note as long as it takes to the next one, the last to the end of the pattern. Notes that begin (nearly) together are a chord
export const legato = (list, N, sw = 0) => { const t = list.map(n => start(n, sw)).sort((a, b) => a - b); return list.map(n => { const a = start(n, sw); return set(n, 5, clamp(whole(((t.find(b => b > a + .45) ?? N) - a) * 4), 1, 255)); }); };
// Onto the grid. every: how far its lines are apart, in steps. k: how much of the way, from 0 to 1
export const quantize = (list, every, k = 1, sw = 0) => list.map(n => { const t = start(n, sw); return here(n, ...at(t + (near(t, every, sw) - t) * k, sw)); });
// Chords one note after the other, like a hand across strings: up from the lowest, or down. by: how much later each one is, in % of a step. Asked again, they go further apart. Where they end stays
export const strum = (list, up, by = 12, sw = 0) => { const out = new Map(), L = [...list].sort((x, y) => start(x, sw) - start(y, sw)), high = n => n.s[4] + beside(n.s[6]) / 2; for (let i = 0; i < L.length;) { const t0 = start(L[i], sw), c = []; while (i < L.length && start(L[i], sw) <= t0 + .75) c.push(L[i++]); c.sort((x, y) => (high(x) - high(y)) * (up ? 1 : -1)); const t = c.map(n => start(n, sw)), m = c.length - 1, had = t.every((v, k) => !k || v > t[k - 1]) ? (t[m] - t[0]) / (m || 1) : 0, d = m ? Math.min(.7 / m, had + by / 100) : 0;
    c.forEach((n, k) => out.set(n, m ? set(here(n, ...at(t0 + k * d, sw)), 5, clamp(whole((end(n, sw) - t0 - k * d) * 4), 1, 255)) : n)); } return list.map(n => out.get(n)); };
// A little off the grid and not all equally hard, like hands. What is on the very first step never comes early: there is nothing before it
export const humanize = (list, rnd = Math.random) => list.map(n => { const s = [...n.s]; s[1] = clamp(whole(s[1] + (rnd() - .5) * 18), 5, 100); s[3] = clamp(whole(s[3] + (rnd() - .5) * 14), n.p ? -FAR : 0, FAR); return { ...n, s }; });

// ---------------------------------------------------------------- values
export const louder = (list, d) => list.map(n => set(n, 1, clamp(whole(n.s[1] + d), 5, 100)));
export const slide = list => { const on = !list.every(n => n.s[6] & SLIDE); return list.map(n => set(n, 6, on ? n.s[6] | SLIDE : n.s[6] & ~SLIDE)); };
// Notes that are to join others. One that is already there, on the same key at the same moment, isn't there twice: the new one takes its place
export const without = (list, put, st) => list.filter(n => n.again || !put.some(q => Math.abs(start(q) - start(n)) < .2 && keyOf(st, q.s) === keyOf(st, n.s)));
