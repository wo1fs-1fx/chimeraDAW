// What a lead plays (stock.js: LEADS) over the later drops and in the break: a tune made up for one song, or its chords note by note. Plain functions: w is the step of the scale each of four bars stands on
// (harmony.js), dice are the song's own, and out come the words of four bars. Seven is the root again, an octave up, and a tune stays around it
import { REST } from './score.js';
const mod = d => ((d % 7) + 7) % 7, pick = (l, u) => l[Math.min(l.length - 1, Math.floor(u * l.length))], calmed = t => +(/\/([\d.]+)/.exec(t)?.[1] ?? 1);

// ---------------------------------------------------------------- a tune
// How it is said: where the notes of the first bar start and how long they are, then what answers it, then the way back to the start. The third bar says the first one again
const SAYS = [[[[0, 6], [6, 2], [8, 8]], [[0, 6], [6, 6]], [[0, 4], [4, 4], [8, 8]]], [[[0, 3], [3, 3], [6, 10]], [[0, 3], [3, 3], [6, 6]], [[0, 3], [3, 3], [6, 2], [8, 8]]], [[[0, 8], [8, 4], [12, 4]], [[0, 12]], [[0, 8], [8, 8]]], [[[2, 2], [4, 4], [8, 6], [14, 2]], [[0, 10]], [[2, 2], [4, 4], [8, 4], [12, 4]]],
  [[[0, 2], [3, 2], [6, 2], [8, 6]], [[0, 2], [3, 2], [6, 8]], [[0, 2], [3, 2], [6, 2], [8, 2], [11, 5]]], [[[4, 4], [8, 8]], [[4, 10]], [[4, 4], [8, 4], [12, 4]]], [[[0, 12], [12, 2], [14, 2]], [[0, 14]], [[0, 6], [6, 6], [12, 4]]], [[[0, 4], [4, 2], [6, 6], [12, 4]], [[0, 4], [4, 8]], [[0, 4], [4, 2], [6, 4], [10, 6]]],
  [[[0, 3], [4, 3], [8, 3], [11, 5]], [[0, 3], [4, 8]], [[0, 3], [4, 3], [8, 8]]], [[[6, 2], [8, 4], [12, 4]], [[0, 8]], [[6, 2], [8, 8]]]], STILL = [[[[0, 14]], [[0, 14]], [[0, 8], [8, 8]]], [[[0, 8], [8, 8]], [[0, 14]], [[0, 16]]], [[[4, 12]], [[4, 12]], [[0, 8], [8, 8]]]];
// Its shape in a bar, in steps from the note the bar hangs on, and where that note goes from bar to bar
const SHAPES = [[0, -1, -2, -1, 0], [0, 1, 2, 1, 0], [0, 1, 0, -1, 0], [0, 4, 3, 2, 1], [0, 0, 1, 0, -1], [0, 2, 1, 0, -1], [0, -1, 0, 2, 1], [0, -2, -1, 0, 1], [0, 3, 2, 0, -1]], PATHS = [[0, -1, -2, -3], [0, 1, 2, 0], [0, 0, 0, 1], [0, 2, 0, -1], [0, -2, 0, 1], [0, 0, -2, -1], [0, 1, 0, -2]];
// The note of the chord on q that is nearest to d. way: and lies above (1) or below (-1) the one before it, was
const has = (d, q) => [0, 2, 4].includes(mod(d - q)), onto = (d, q, was = null, way = 0) => { const l = [0, -1, 1, -2, 2, -3, 3].map(k => d + k).filter(x => has(x, q)); return (way ? l.find(x => (x - was) * way > 0) : null) ?? l[0]; };
// other: the same tune, said another way in the second and the fourth bar. slides: it is played by somebody with one voice, who can slide. still: hardly anything happens
export const sung = (w, dice, o = {}) => {
  const [say, answer, back] = pick(o.still ? STILL : SAYS, dice('says')), shape = pick(SHAPES, dice('shape')), turn = pick(SHAPES.filter(s => s !== shape), dice('turn', o.other ? 2 : 1)), path = pick(PATHS, dice('path')), way = o.other ? path.map((v, b) => b % 2 ? -v + (b === 3 ? 2 : 0) : v) : path, from = pick([7, 9, 9, 11, 11], dice('from')), l = Array(64).fill(REST); let was = null;
  // what is long, or on the beat, is a note of the chord. Where the shape goes up or down, the tune does too, even if the nearest one would be the same again
  for (let b = 0; b < 4; b++) { const r = b === 3 ? o.other ? answer : back : b === 1 ? o.other ? back : answer : say, s = b % 2 ? turn : shape, at = onto(from + way[b], w[b]); let last = null; r.forEach(([i, n], k) => { const m = k % s.length; let d = at + s[m]; if (n >= 3 || i % 8 === 0) d = onto(d, w[b], last, k ? Math.sign(s[m] - s[(k - 1) % s.length]) : 0); if (d > 14) d -= 7; if (d < 2) d += 7; last = d; l[b * 16 + i] = `${d}/${n}${k === 0 ? '!' : ''}${o.slides && was === b * 16 + i && n <= 6 && dice('slide', b % 2, k) < .55 ? '~' : ''}`; was = b * 16 + i + n; }); }
  return near(l);
};
// No step in it wider than a sixth: whoever sings it would not take it
const near = l => { let was = null; return l.map(t => { if (t === REST) return t; let d = +/^-?\d+/.exec(t)[0]; if (was !== null) { if (d - was > 5 && d - 7 >= 2) d -= 7; else if (was - d > 5 && d + 7 <= 14) d += 7; } was = d; return String(d) + t.replace(/^-?\d+/, ''); }); };
// The same tune for the break: one note where there were two, and time to hear it
export const slowly = l => { const o = Array(64).fill(REST); for (let i = 0; i < 64; i += 8) { const k = l.slice(i, i + 8).findIndex(t => t !== REST); if (k < 0) continue; let n = 1; while (i + k + n < 64 && !(l[i + k + n] !== REST && (i + k + n) % 8 < 4 && n >= 4)) n++; o[i + k] = `${/^-?\d+/.exec(l[i + k])[0]}/${Math.min(16, n, Math.max(4, calmed(l[i + k]) * 2))}`; } return o; };
// Somebody who sings along underneath: a third or a sixth lower, on what is long. For whoever has more than one voice
export const below = (l, w) => l.map((t, i) => { if (t === REST || calmed(t) < 3) return REST; const d = +/^-?\d+/.exec(t)[0], x = [2, 3, 4, 5].map(k => d - k).find(x => has(x, w[i >> 4])); return `${x}/${calmed(t)}-`; });

// ---------------------------------------------------------------- the chords, note by note
// On which sixteenths it goes, and in which order it takes four notes of the chord that lie one above the other. A bar begins with the first one again
const GOES = { slow: [0, 3, 6, 9, 12], eighths: [0, 2, 4, 6, 8, 10, 12, 14], threes: [0, 3, 6, 9, 12, 14], broken: [0, 3, 6, 8, 11, 14], gallop: [0, 2, 3, 4, 6, 7, 8, 10, 11, 12, 14, 15], all: Array.from({ length: 16 }, (_, i) => i) }, TURNS = [[0, 1, 2, 3], [3, 2, 1, 0], [0, 1, 2, 3, 2, 1], [0, 2, 1, 3], [0, 3, 1, 3, 2, 3], [0, 1, 3, 1, 2, 1], [3, 1, 2, 0]];
// how: which of GOES. nth: another order of the notes. colour: a fourth note in the chords, a seventh (6) or a ninth (1). from: where the lowest of them is, give or take a step, whichever is nearer to the chord before
export const broken = (w, dice, o = {}) => { const at = GOES[o.how] ?? GOES.eighths, turn = TURNS[(Math.floor(dice('order') * TURNS.length) + (o.nth ?? 0) * 3) % TURNS.length], in4 = [0, 2, 4, ...([1, 6].includes(o.colour) ? [o.colour] : [])], l = Array(64).fill(REST), from = o.from ?? 7; let low = from; w.forEach((q, b) => { const is = d => in4.includes(mod(d - q)); low = [0, -1, 1].map(k => from + k).filter(d => has(d, q)).reduce((x, y) => Math.abs(y - low) < Math.abs(x - low) ? y : x); const v = [low]; for (let d = low + 1; v.length < 4; d++) if (is(d)) v.push(d); at.forEach((i, k) => { l[b * 16 + i] = `${v[turn[k % turn.length]]}/${Math.min((at[k + 1] ?? 16) - i, 3)}${i % 8 === 0 ? '!' : i % 4 && k % 2 ? '-' : ''}`; }); }); return l; };
