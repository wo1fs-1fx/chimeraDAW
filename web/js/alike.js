// A song that goes the way another one goes. What is taken of the other one is its shape: in which order its parts come, how long they are, and how its energy goes over them. They are a few numbers, and nothing of its
// sound is among them: what plays in the parts is written here, like in every other song. The numbers come from a finished song that was heard once (host/shape.mm) or from a record's label and its picture.
// like, as a song keeps it: { n: what the other one is called, b: how fast it goes, t: 1 if this one goes as fast, p: its parts, [kind, bars, energy at its start, energy at its end] }. Energy is a number from 0 to 1
import { idOf, about } from './maker.js';
const clamp = (v, a = 0, b = 1) => v < a ? a : v > b ? b : v, lerp = (a, b, t) => a + (b - a) * t, CALM = 0, BUILD = 1, DROP = 2, BREAK = 3, PIECE = 16, MOST = 44, r2 = v => Math.round(v * 100) / 100;

// ---------------------------------------------------------------- its energy, bar for bar
// From a record's picture (host/crate.mm, Press): how far the lows, the mids and the highs go, for every 24th of a beat, as square roots. The same two things say it as in engine/shape.h: how loud a bar is next to the loudest ones, and whether the low end is there
export const energyIn = (pic, bars) => {
  const per = 4 * pic.grid, d = pic.d, lv = [], low = []; for (let b = 0; b < bars; b++) { let a = 0, c = 0, n = 0; for (let i = b * per, e = Math.min(pic.n, i + per); i < e; i++) { const l = (d[i * 8] / 255) ** 4, m = (d[i * 8 + 1] / 255) ** 4, h = (d[i * 8 + 2] / 255) ** 4; a += l + m + h; c += l; n++; } lv.push(10 * Math.log10(a / Math.max(1, n) + 1e-9)); low.push(10 * Math.log10(c / Math.max(1, n) + 1e-9)); }
  const top = q => [...q].sort((a, b) => a - b)[Math.min(q.length - 1, Math.floor(q.length * .9))], loud = top(lv), deep = top(low); return lv.map((v, i) => .62 * clamp(1 + (v - loud) / 20) + .38 * clamp(1 + (low[i] - deep) / 18));
};
// Without a picture: what a part of that kind mostly has
const USUAL = [[.3, .38], [.45, .75], [.95, .95], [.32, .4]]; export const guessed = bits => bits.flatMap(([, bars, kind]) => { const [a, z] = USUAL[kind] ?? USUAL[0]; return Array.from({ length: bars }, (_, i) => lerp(a, z, (i + .5) / bars)); });
// How the energy goes from bar a on, n bars long, as a straight line: where that begins and where it ends. A single bar that falls silent before a drop doesn't bend it
const line = (e, a, n) => { const m = Math.min(n, e.length - a); if (m < 1) return [.5, .5]; let v = e.slice(a, a + m); if (m >= 4) { const s = [...v].sort((x, y) => x - y), mid = s[m >> 1]; v = v.map((x, i) => (i === m - 1 && x < mid - .25 ? v[i - 1] : x)); } if (m < 2) return [v[0], v[0]]; const mx = (m - 1) / 2, my = v.reduce((x, y) => x + y, 0) / m; let k = 0, q = 0; v.forEach((y, x) => { k += (x - mx) * (y - my); q += (x - mx) ** 2; }); k /= q; return [r2(clamp(my - k * m / 2)), r2(clamp(my + k * m / 2))]; };

// ---------------------------------------------------------------- the shape
// Counted twice as fast (2), or half as fast (.5): every bar becomes two of them, or two become one. The lines between the parts stay where they are, to the next whole bar
export const counted = ({ bits, e }, f) => { if (f === 1) return { bits, e }; const out = []; let at = 0, was = 0; for (const [n, bars, kind] of bits) { at += bars * f; const to = Math.max(was + 1, Math.round(at)); out.push([n, to - was, kind]); was = to; } return { bits: out, e: Array.from({ length: was }, (_, i) => f > 1 ? e[Math.min(e.length - 1, Math.floor(i / f))] ?? 0 : ((e[Math.min(e.length - 1, i * 2)] ?? 0) + (e[Math.min(e.length - 1, i * 2 + 1)] ?? 0)) / 2) }; };
// How a song that goes at `bpm` is best counted next to one that goes at `ours`: as it is, twice as fast or half as fast
export const count = (bpm, ours) => [1, 2, .5].map(f => [f, Math.abs(Math.log2(bpm * f / ours))]).sort((a, b) => a[1] - b[1])[0][0];
// bits: its parts, [name, bars, kind], one after the other. e: its energy, bar for bar. A part of a single bar goes with the one before it, and long ones are cut into pieces, so that the energy can bend in them
export const shapeOf = (bits, e) => {
  const l = []; for (const [, bars, kind] of bits) { const was = l.at(-1); if (bars < 2 && was) was[1] += bars; else l.push([kind, Math.max(1, bars)]); } let at = 0; const p = []; for (const [kind, bars] of l) for (const n of kind !== DROP && bars <= PIECE * 1.5 ? [bars] : pieces(bars, PIECE)) { const [a, z] = line(e, at, n); p.push([kind, n, a, z]); at += n; }
  for (let size = PIECE * 2; p.length > 64; size *= 2) { p.length = at = 0; for (const [kind, bars] of l) for (const n of pieces(bars, size)) { const [a, z] = line(e, at, n); p.push([kind, n, a, z]); at += n; } if (size > 256) break; } return p.slice(0, 64);
};
// Sixteen, sixteen and the rest. Never a rest of a bar or two, and never an odd number of bars to be halved
const pieces = (n, size) => { const l = []; while (n >= size + 4) { l.push(size); n -= size; } if (n > size) l.push(size / 2, n - size / 2); else if (n > 0) l.push(n); return l; };
// Whatever comes out of a file: a shape, or nothing
export const sane = x => { if (!x || typeof x !== 'object' || !Array.isArray(x.p)) return null; const p = x.p.filter(q => Array.isArray(q) && q.length === 4 && q.every(Number.isFinite)).slice(0, 64).map(([k, n, a, z]) => [clamp(Math.round(k), 0, 3), clamp(Math.round(n), 1, 128), clamp(a), clamp(z)]); return p.length < 2 ? null : { n: String(x.n ?? '').slice(0, 80), b: Number.isFinite(x.b) ? clamp(x.b, 40, 260) : 174, ...(x.t ? { t: 1 } : {}), p }; };
export const barsIn = like => like.p.reduce((a, q) => a + q[1], 0);
// Its parts the way one thinks of them: what follows each other and is of one kind is one part. [kind, bars, from which bar on]
const runs = p => { const l = []; for (const q of p) if (l.at(-1)?.[0][0] === q[0]) l.at(-1).push(q); else l.push([q]); return l; }, long = g => g.reduce((a, q) => a + q[1], 0), full = g => g.reduce((a, q) => a + (q[2] + q[3]) / 2 * q[1], 0) / long(g); export const groups = p => { let at = 0; return runs(p).map(g => { const was = at; at += long(g); return [g[0][0], at - was, was]; }); };

// ---------------------------------------------------------------- the sections it becomes
const joined = (g, size) => g.reduce((l, q) => { const w = l.at(-1); if (w && w[1] + q[1] <= size && w[4] === q[4]) { w[1] += q[1]; w[3] = q[3]; } else l.push([...q]); return l; }, []), called = (name, group, i) => `${name}${group > 1 ? ` ${group}` : ''}${i ? (group > 1 ? '' : ' ') + String.fromCharCode(65 + i % 26) : ''}`;
// What the parts of the other song are here: that goes by their kind, by what has been before them, and by how much is going on. A calm part in which little happens has no drums, and one in which more does has some. Drops of sixteen bars change in the
// middle (writer.js: split), as they do in every song. If all of that would be more parts than a song can have, neighbours that are one part of the other song are one here, too
export const laid = like => {
  let drops = 0; const p = like.p.map((q, i) => { drops += q[0] === DROP; return q[0] === CALM && drops && i < like.p.length - 1 && (q[2] + q[3]) / 2 < .42 && like.p.slice(i + 1).some(w => w[0] !== CALM) ? [BREAK, ...q.slice(1), 1] : q; });          /* a quiet part in the middle is a break, whatever it was called */ let l = runs(p), halves = true; const twice = q => halves && q[0] === DROP && q[1] >= PIECE && q[1] % 2 === 0, many = () => l.flat().reduce((a, q) => a + (twice(q) ? 2 : 1), 0); if (many() > MOST) halves = false; for (let size = PIECE * 2; many() > MOST && size <= 128; size *= 2) l = runs(p).map(g => joined(g, size)); while (l.flat().length > MOST) l.pop();
  const out = [], used = new Map(), n = [0, 0, 0, 0]; drops = 0; const add = (key, [kind, bars, a, z], tag) => { const k = used.get(key) ?? 0, me = key + '\''.repeat(k); used.set(key, k + 1); out.push({ ...about(me), id: idOf(key, k), name: tag[0], tag, bars, kind, e: [a, z] }); };
  l.forEach((g, i) => {
    const kind = g[0][0], first = !i, last = i === l.length - 1 && !first, much = full(g); let part = 0; n[kind] += kind !== CALM || !(first || last); if (kind === DROP) drops++; const N = n[kind], later = Math.min(3, drops + 1);
    g.forEach((q, j) => { const e = (q[2] + q[3]) / 2;
      if (kind === DROP) add(`drop${Math.min(3, drops)}${j & 1 ? 'b' : ''}`, q, twice(q) ? [called('DROP', N, part++), called('DROP', N, part++)] : [called('DROP', N, part++)]);
      else if (kind === BUILD) add(long(g) <= 4 && l[i - 1]?.[0][0] === DROP && l[i + 1]?.[0][0] === DROP ? 'switch' : later > 1 ? `build${later}` : 'build', q, [called('BUILD', N, part++)]);
      else if (kind === BREAK) add(drops > 1 || drops && much > .55 ? 'break2' : 'break', q, [called('BREAK', N, part++)]);
      else add(last ? e > .5 && q[1] >= PIECE ? 'mixout' : 'outro' : first && e > .5 && q[1] >= PIECE ? 'mixin' : e < .42 ? 'intro' : 'tease', q, [first ? called('INTRO', 1, part++) : last ? called('OUTRO', 1, part++) : called('VERSE', N, part++)]); });
  }); return out;
};
// Where the energy of the other song is, the macros go: energy goes all the way with it, and what else makes a part fuller or thinner a little. m: what a part of this kind has anyway (forms.js: MOOD)
const WITH = [1, .3, .45, -.3, .1, .4, 0, .15]; export const swayed = (m, e) => { const by = lerp(.16, .9, e) - m[0]; return m.map((v, i) => i === 6 ? v : Math.round(clamp(v + by * WITH[i], .02, .98) * 1000) / 1000); };
