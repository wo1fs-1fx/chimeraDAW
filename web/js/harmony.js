// Where a song by the newer rules goes, harmonically: the step of the scale each of four bars stands on, how a bass line follows it, which four voices sing it, and how a tune is made to fit. Plain functions, all in steps of the scale.
import { REST } from './score.js'; import { PROGS } from './stock.js';
// The semitones of the seven-note scales the engine knows (engine/song.h): minor, phrygian, harmonic minor, locrian, dorian, hungarian. The others have no chords in them, and a song in one of those stays on its root
export const SCALES = [[0, 2, 3, 5, 7, 8, 10], [0, 1, 3, 5, 7, 8, 10], [0, 2, 3, 5, 7, 8, 11], [0, 1, 3, 5, 6, 8, 10], [0, 2, 3, 5, 7, 9, 10], [0, 2, 3, 6, 7, 8, 11]], LIKE = [0, 1, 2, 1, 0, 2];
const mod = d => ((d % 7) + 7) % 7, NOTE = ['C', 'C#', 'D', 'D#', 'E', 'F', 'F#', 'G', 'G#', 'A', 'A#', 'B'];
export const semis = (d, scale) => SCALES[scale][mod(d)] + 12 * Math.floor(d / 7);
export const suits = scale => SCALES[scale] ? PROGS.filter(p => p.in.includes(LIKE[scale])) : [];
// What its chords are called in this key: Fm, C#, G#, D#
export const named = (w, root, scale) => w.map(q => { const a = semis(q, scale), third = semis(q + 2, scale) - a, fifth = semis(q + 4, scale) - a; return NOTE[(((root + a) % 12) + 12) % 12] + (fifth === 6 ? 'dim' : third === 3 ? 'm' : ''); });

// ---------------------------------------------------------------- the bass
// The octave in which a bar's root is a good sub: not under 34 Hz, where most speakers have nothing left, and not far from 47
export const seat = (q, root, scale) => { let b = q, t = -1e9; for (const x of [q, q - 7, q + 7]) { const f = 440 * 2 ** ((root + 24 + semis(x, scale) - 69) / 12), v = (f < 34 ? -4 : 0) - Math.abs(Math.log2(f / 47)); if (v > t + 1e-9) { t = v; b = x; } } return b; };
// A line follows the harmony. Its own long steps down were its harmony until now, so they go; what it plays above the root it plays above the new one; a note that slides out of the bar slides to where the next one begins,
// and none sounds on into another chord
export const follows = (p, w, root, scale) => { const Q = w.map(q => seat(q, root, scale)), say = l => l.map((t, i) => { if (t === REST) return t; const b = i >> 4, d = +/^-?\d+/.exec(t)[0], next = Q[(b + 1) % 4], turns = next !== Q[b], room = 16 - i % 16, v = turns && t.includes('~') && i % 16 >= 12 ? next + Math.sign(Q[b] - next) : (d < 0 ? 0 : d) + Q[b]; return String(Math.max(-4, Math.min(14, v))) + t.replace(/^-?\d+/, '').replace(/\/([\d.]+)/, (m, n) => turns && +n > room ? `/${room}` : m); }); return { a: say(p.a), b: say(p.b) }; };

// ---------------------------------------------------------------- the chords
// Four voices for every bar: the root at the bottom (or a root that stays, under chords that move), and the other three each going to the nearest note of the next chord. colour: what is in it besides the third and the fifth. never: a step of the scale
// that is never a colour: where the scale has the major seventh in it, a pad that holds it rubs against every stab we have, for those are minor chords with the minor one
export const voiced = (w, colour, pedal = false, start = [4, 7, 9], never = -1) => {
  const out = []; let was = null; for (const q of w) { const third = mod(q + 2), fifth = mod(q + 4), more = mod(q + colour) === never ? third : mod(q + colour), notes = []; for (let d = 2; d <= 14; d++) if ([third, fifth, more].includes(mod(d))) notes.push(d); let b = null, t = 1e9; for (let i = 0; i < notes.length; i++) for (let j = i + 1; j < notes.length; j++) for (let k = j + 1; k < notes.length; k++) { const v = [notes[i], notes[j], notes[k]], c = v.map(mod); if (!c.includes(third) || !c.includes(fifth) || (more !== third && more !== fifth && !c.includes(more))) continue; const from = was ?? start, far = v.reduce((a, x, n) => a + Math.abs(x - from[n]), 0) + (v[1] - v[0] < 2 ? .6 : 0) + (v[2] - v[0] > 8 ? 2 : 0) + Math.abs((v[0] + v[1] + v[2]) / 3 - (start[0] + start[1] + start[2]) / 3) * .3; if (far < t) { t = far; b = v; } } was = b; out.push([pedal ? 0 : q > 3 ? q - 7 : q, ...b]); }
  return out;
};
export const chordLanes = (v, vel, bars = 1) => Array.from({ length: 4 }, (_, k) => ({ len: 64, turn: 0, mute: 0, s: v.map((c, b) => [b * 16 * bars, 1, Math.round((k === 3 ? 74 : 80) * vel), 100, 0, c[k], Math.round(62 * bars), 0]) }));

// ---------------------------------------------------------------- tunes and stabs
// A tune fits the chords: what is long, or on the beat, goes to the nearest note of the chord of its bar
export const fitted = (t, w) => t.map((x, i) => { if (x === REST) return x; const q = w[i >> 4], d = +/^-?\d+/.exec(x)[0], long = +(/\/([\d.]+)/.exec(x)?.[1] ?? 1) >= 3 || i % 8 === 0; if (!long || [0, 2, 4].includes(mod(d - q))) return x; const to = [1, -1, 2, -2].find(k => [0, 2, 4].includes(mod(d + k - q))); return String(d + to) + x.replace(/^-?\d+/, ''); });
// A stab is a recording of a minor chord, and goes along whole. Over a major chord it takes the minor one that shares two of its three notes, two steps above or below; where neither is one, it says nothing
export const minors = (w, scale) => { const is = q => semis(q + 2, scale) - semis(q, scale) === 3 && semis(q + 4, scale) - semis(q, scale) === 7; let was = 0; return w.map(q => { const l = (is(q) ? [q, q - 7, q + 7] : [q + 2, q - 2, q - 5, q + 5].filter(is)).filter(x => x >= -4 && x <= 5); if (!l.length) return null; return was = l.reduce((a, x) => Math.abs(x - was) < Math.abs(a - was) ? x : a); }); };
export const along = (t, w) => t.map((x, i) => x === REST || w[i >> 4] === null ? REST : String(+/^-?\d+/.exec(x)[0] + w[i >> 4]) + x.replace(/^-?\d+/, ''));
