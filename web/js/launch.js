// Launch on the phrase: when what you ask for by hand comes in, be it another section, a pattern, a remix, a stem pad, a mute or a visual. With the next beat or bar, or where the next 4, 8 or 16 bars
// begin. It is set in one place, the display, and kept with the song. Where those lines are only the engine knows (engine/song.h: quantize), and it says so sixty times a second (host/launch.mm).
// What waits blinks amber with the bars that are left, and a second click takes it back. Set to a beat or a bar, a mute and a visual come at once, as they always did
import { M, send, block } from './net.js'; import { V, clamp } from './kit.js'; import { P } from './panels.js'; import { def } from './acts.js'; import { BL } from './blend.js';
export const BEAT = 0, BAR = 1, FOUR = 2, END = 3, EIGHT = 4, SIXTEEN = 5; const ORDER = [BEAT, BAR, FOUR, EIGHT, SIXTEEN, END], MUTE = 1, PAD = 2;          /* the numbers are those of the song's file (engine/song.h). ORDER: from the shortest wait to the longest */
const LIST = ['On the Next Beat', 'On the Next Bar', 'Every 4 Bars', 'When the Section Ends', 'Every 8 Bars', 'Every 16 Bars'], FACE = ['Beat', 'Bar', '4', 'End', '8', '16'], LABEL = ['Next beat ▾', 'Next bar ▾', 'Every 4 bars ▾', 'At its end ▾', 'Every 8 bars ▾', 'Every 16 bars ▾'], SOON = ['on the next beat', 'on the next bar', 'when the next 4 bars begin', 'when this section ends', 'when the next 8 bars begin', 'when the next 16 bars begin'];
export const when = (q = M.quant) => M.run ? SOON[q] ?? SOON[BAR] : 'at once', called = () => LABEL[M.quant] ?? LABEL[BAR];
const TIPS = SOON.map((s, q) => `What you start by hand comes in ${s}: a section, a pattern, a remix or a stem pad${q > BAR ? ', and a mute or a visual, too. With Shift a mute comes at once' : ''}. Click to choose, or drag`);

// What waits, as the engine has it: which track, what (a mute, a part on a stem), and until which beat. line: the next one, for what only this page knows of. rel: how many beats of what is heard go by in one of ours; it is another song's while a remix waits. vis: a visual that waits: { id, name, at, sec, doc } (visuals.js)
const MOST = 96; export const LN = { at: -1, line: 1e30, rel: 1, n: 0, slot: new Int16Array(MOST), kind: new Int16Array(MOST), due: new Float64Array(MOST), vis: null, x: 0, y: 0 };
block('LNCH', (v, p, len, f) => { LN.at = f.at; LN.line = v.getFloat64(p, true); LN.rel = v.getFloat64(p + 8, true) || 1; LN.n = Math.min(MOST, v.getInt32(p + 16, true)); for (let i = 0; i < LN.n; i++) { const q = p + 20 + i * 16; LN.slot[i] = v.getInt16(q, true); LN.kind[i] = v.getInt16(q + 2, true); LN.due[i] = v.getFloat64(q + 8, true); } });
const live = () => M.f !== null && LN.at === M.f.at, due = (slot, kind) => { if (live()) for (let i = 0; i < LN.n; i++) if (LN.slot[i] === slot && LN.kind[i] === kind) return LN.due[i]; return 0; };
// Does a mute wait, or a visual? Only while the music plays. And when: 0 is not at all
export const waits = () => M.quant > BAR && M.run, line = () => waits() && live() && LN.line < 1e29 ? LN.line : 0;

// ---------------------------------------------------------------- how it is shown
const N = [], INB = []; export const left = at => Math.max(1, Math.ceil((at - M.beat) * (live() ? LN.rel : 1) / 4 - 1e-3)), count = at => { if (!M.run) return '…'; const n = left(at); return N[n] ??= String(n); }, inBars = at => { if (!M.run) return 'when you play'; const n = left(at); return INB[n] ??= n === 1 ? 'in 1 bar' : `in ${n} bars`; };          /* the last bar is 1. Kept, so that nothing is written anew every frame. While the music stands still no bar goes by, and what waits is there with Play */
export const glow = () => M.calm ? .85 : .4 + .6 * (.5 + .5 * Math.cos((live() && LN.line < 1e29 ? (M.beat - LN.line) * LN.rel : M.beat) * Math.PI * 2));          // brightest on the beat that is heard. With No Flashing it stands still

// ---------------------------------------------------------------- a mute
export const shutAt = h => due(h.slot, MUTE), padAt = h => due(h.slot, PAD), face = (h, name = 'M') => { const t = shutAt(h); return t ? count(t) : name; };          // what stands on its key: how many bars it still takes, or its name
export const muteTip = (h, else_) => { const t = shutAt(h); return t ? `${h.name} is ${h.mute ? 'heard again' : 'muted'} ${inBars(t)}. Click to take it back` : else_; };
export const mute = (h, now = false) => { if (shutAt(h)) { send({ c: 'mute', h: h.slot, on: +h.mute, wait: -1 }); return; } if (waits() && !now) { send({ c: 'mute', h: h.slot, on: +!h.mute, wait: 1 }); return; } h.mute = !h.mute; send({ c: 'mute', h: h.slot, on: +h.mute }); };
// Several of them, the way one key does it. all: until when all of them wait, so that the key as a whole does. Then it takes them back, and otherwise the rest of them joins in
export const all = l => { let t = 0; const loud = l.filter(h => !h.mute); for (const h of loud.length ? loud : l) { const d = shutAt(h); if (d) t = d; else if (loud.length) return 0; } return t; };
export const mutes = (l, on, now = false) => { const w = all(l) > 0; for (const h of l) { const d = shutAt(h) > 0; if (w ? d : !d && !!h.mute !== on) mute(h, now); } return w; };

// ---------------------------------------------------------------- a pattern
export const turnAt = q => q.hand && q.pend !== -2 && q.pend !== q.cur && q.sw < 1e20 ? q.sw : 0;
// It goes on with the one that is playing, and there was no step to undo
export const stay = (h, q) => { const s = M.sec[M.f.cur]; if (s) s.letter[h.slot] = q.cur; send({ c: 'letter', h: h.slot, l: q.cur, back: 1 }); };

// ---------------------------------------------------------------- the place where it is set. The two displays draw it (console.js, bar.js): what is written there, or how long it is until the first thing comes
export const first = () => { const f = M.f; let b = f.jump >= 0 ? f.jumpAt : 1e30; if (live()) for (let i = 0; i < LN.n; i++) if (LN.slot[i] >= 0) b = Math.min(b, LN.due[i]); for (let i = 0; i < f.slots.length; i++) { const t = turnAt(f.heads[f.slots[i]]); if (t) b = Math.min(b, t); } if (BL.s === 'on' && M.beat < BL.from) b = Math.min(b, BL.from); if (LN.vis) b = Math.min(b, LN.vis.at); return b < 1e29 ? b : 0; };
export const said = t => !t ? FACE[M.quant] ?? FACE[BAR] : M.run ? count(t) : 'With', under = (t, tight) => !t ? 'LAUNCH' : !M.run ? 'PLAY' : left(t) === 1 ? tight ? 'BAR' : 'BAR LEFT' : tight ? 'BARS' : 'BARS LEFT', hint = () => TIPS[M.quant] ?? TIPS[BAR];
const set = q => { M.quant = q; send({ c: 'quant', q }); }; export const turn = far => { if (Math.abs(far) < 14) return false; set(ORDER[clamp(ORDER.indexOf(M.quant) + Math.sign(far), 0, ORDER.length - 1)]); return true; };
// Everything that waits, each with a line that takes it back
const L8 = 'ABCDEFGH', every = () => { const f = M.f, l = [], add = (n, t, go) => l.push([`Take Back: ${n}, ${inBars(t)}`, go]); if (f.jump >= 0) add(M.sec[f.jump]?.name ?? 'Another Section', f.jumpAt, () => send({ c: 'jump', s: -1 })); if (BL.s === 'on' && M.beat < BL.from) add(M.title, BL.from, () => send({ c: 'make', back: 1 })); if (LN.vis) add(LN.vis.name, LN.vis.at, () => { LN.vis = null; });
  for (const h of M.heads.values()) { const t = shutAt(h), p = padAt(h), q = f.heads[h.slot], w = q ? turnAt(q) : 0; if (t) add(`${h.name} ${h.mute ? 'Heard Again' : 'Muted'}`, t, () => { if (shutAt(h)) mute(h); }); if (p) add(`${h.name} on the Pads`, p, () => send({ c: 'lend', h: h.slot, s: -2, q: M.quant })); if (w) add(`${h.name}, ${q.pend < 0 ? 'Rest' : `Pattern ${L8[q.pend]}`}`, w, () => stay(h, M.f.heads[h.slot])); } return l; };
export const open = (x = LN.x, y = LN.y) => { const l = every(); P.list(x || Math.max(8, V.w / 2 - 100), y || 100, [...(l.length > 1 ? [['Take All of It Back', () => l.forEach(q => q[1]())]] : []), ...l, ...(l.length ? [null] : []), ...ORDER.map(q => [LIST[q], () => set(q), M.quant === q])]); };
def('launch', 'Launch on the Phrase…', ['Shift+L'], () => open(), { tip: 'When what you start by hand comes in: with the next beat or bar, or where the next 4, 8 or 16 bars begin' });
