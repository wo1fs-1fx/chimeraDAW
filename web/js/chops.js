// Cutting a stretch of sound into pieces for pads, and writing patterns that play them. Plain functions, tried in tests/edit.mjs.
import { body, dir, hitsIn, perBeat } from './clips.js';
// Where the pieces start, in beats into the clip. how: 'hits' (eight or fewer, each starting on a hit), 'even' (eight alike), or a length in beats
export const most = c => Math.min(16, body(c));       // a pattern is four bars at the most, so that is how much gets chopped
export const points = (c, hits, how, song, most = 8) => {
  const n = Math.min(16, body(c)); if (typeof how === 'number') return Array.from({ length: Math.min(most, Math.max(1, Math.ceil(n / how - 1e-6))) }, (_, i) => i * how); const even = Array.from({ length: most }, (_, i) => i * n / most); if (how !== 'hits') return even;
  const h = [0, ...hitsIn({ ...c, lp: 0, len: n }, hits, song).filter(x => x > .06)]; if (h.length < 3) return even; if (h.length <= most) return h; const got = new Set([0]); for (const e of even.slice(1)) { let b = null; for (const x of h) if (!got.has(x) && (b === null || Math.abs(x - e) < Math.abs(b - e))) b = x; if (b !== null) got.add(b); } return [...got].sort((a, b) => a - b);
};
const r6 = v => Math.round(v * 1e6) / 1e6;
export const padsFrom = (c, pts, song) => { const n = most(c), k = perBeat(c, song), nm = c.n.replace(/\b1[67]\d\b/g, '').replace(/\s+/g, ' ').trim(); return Array.from({ length: 8 }, (_, i) => { if (i >= pts.length) return { i, fresh: 1, f: '', n: '', fr: 1 }; const x0 = pts[i], x1 = Math.min(n, pts[i + 1] ?? n), a = c.off + dir(c) * x0 * k, b = c.off + dir(c) * x1 * k; return { i, fresh: 1, f: c.f, n: nm.slice(0, 40) || 'Slice', a: r6(Math.max(0, Math.min(a, b))), b: r6(Math.max(a, b)), bpm: c.bpm, sy: c.sy, rv: c.rv ? 1 : 0, mo: 0, p: c.sy === 2 ? 0 : c.p ?? 0, fr: 1 }; }); };
const step = (i, o = {}) => [i, o.r ?? 1, o.v ?? 100, 100, o.n ?? 0, 0, Math.max(1, Math.min(255, Math.round((o.g ?? 1) * 4))), 0], lanes = (N, put) => { const L = Array.from({ length: 8 }, () => ({ len: N, turn: 0, mute: 0, s: [] })); put((lane, s) => { const l = L[lane & 7]; if (!l.s.some(q => q[0] === s[0])) l.s.push(s); }); for (const l of L) l.s.sort((a, b) => a[0] - b[0]); return L; };
// Eight letters: A plays the pieces where they came from, the rest put them back together differently
export const letters = (c, pts) => {
  const n = most(c), N = n <= 4.01 ? 16 : n <= 8.01 ? 32 : 64, m = pts.length, A = lanes(N, put => pts.forEach((x, i) => { const at = x * 4, k = Math.floor(at + .5); if (k < N) put(i, step(k, { n: Math.max(-50, Math.min(50, Math.round((at - k) * 100))), g: Math.min(63, ((pts[i + 1] ?? n) - x) * 4) })); }));
  const cut = N / 8, O = [[0, 1, 0, 1, 4, 5, 6, 7], [0, 0, 2, 3, 0, 0, 6, 6], [0, 1, 2, 2, 2, 2, 6, 7], [4, 5, 6, 7, 0, 1, 2, 3], [0, -1, -1, 3, 4, -1, -1, 7], [0, 0, 1, 1, 4, 4, 5, 5], [7, 6, 5, 4, 3, 2, 1, 0]]; return [A, ...O.map((o, q) => lanes(N, put => o.forEach((p, j) => { if (p < 0) return; let g = cut; for (let z = j + 1; z < 8 && o[z] < 0; z++) g += cut; put(p % m, step(j * cut, { g, r: q === 2 && j > 3 && j < 6 ? 2 : q === 5 ? 2 : 1 })); })))];
};

// ---------------------------------------------------------------- slices: pads that hold one stretch of one sound, cut into pieces that follow each other
const endOf = (p, sec) => p.b > 0 ? p.b : sec;
// { f, n: how many, a, b: the stretch in seconds, at: where each piece starts, sec: how long the file is }, or null when the pads hold separate sounds
export const sliced = (pads, secOf) => { const z = pads.findIndex(p => !p.f), n = z < 0 ? pads.length : z; if (n < 2 || pads.slice(n).some(p => p.f)) return null; const f = pads[0].f, sec = secOf(f); if (!sec) return null; const at = []; for (let i = 0; i < n; i++) { const p = pads[i]; if (p.f !== f || (i && Math.abs(p.a - endOf(pads[i - 1], sec)) > .004)) return null; at.push(p.a); } return { f, n, a: pads[0].a, b: endOf(pads[n - 1], sec), at, sec }; };
// The same stretch as a clip, which is what gets sliced again: always all of it, however small its pieces are
export const stretch = (sl, pad, song) => { const c = { f: sl.f, n: pad.n, off: sl.a, bpm: pad.bpm, sy: pad.sy, p: 0, lp: 0, rv: false, sec: sl.sec, len: 1 }; return { ...c, len: (sl.b - sl.a) / perBeat(c, song) }; }; export const beatsAt = (sl, pad, song) => { const k = perBeat({ bpm: pad.bpm, sy: pad.sy, p: 0 }, song); return sl.at.map(t => (t - sl.a) / k); };
// Is this pattern still exactly the one we wrote? Then nobody has touched it and it may be written again. A pattern someone changed is theirs
export const untouched = (letter, lanes) => letter.every((a, r) => { const b = lanes[r]; return !a.turn && !a.mute && (a.len === b.len || (!b.s.length && !a.s.some(Boolean))) && a.s.filter(Boolean).length === b.s.length && b.s.every(q => a.s[q[0]] && q.slice(1).every((v, i) => a.s[q[0]][i] === v)); }); export const blank = letter => letter.every(a => !a.s.some(Boolean));
// New places for the cuts: what each pad should hold. Every piece keeps the settings of the one it was cut from
export const recut = (pads, sl, at, b) => Array.from({ length: 8 }, (_, i) => { if (i >= at.length) return { i, fresh: 1, f: '', n: '', fr: 1 }; let j = 0; while (j + 1 < sl.n && sl.at[j + 1] <= at[i] + 1e-4) j++; const { i: _i, fresh: _f, ...p } = pads[j]; return { ...p, i, fresh: 1, f: sl.f, a: r6(at[i]), b: r6(at[i + 1] ?? b) }; });
