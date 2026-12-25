// The creatures of the instruments, in their boxes in the rack. In Red Chrome one is a sculpture of bone, iron and chrome (web/art/gear3.bin; poses3.js says how it moves, gear3d.js draws it), in the clean look a line drawing (figs.js). Both go by the same numbers, so one state for each box is enough.
// Which creature an instrument has, and where its box has room for it: gear.js (keyOfHead, LAYOUT).
import { M, spec } from './net.js'; import { V, g, SK } from './kit.js'; import { norm } from './net.js'; import * as figs from './figs.js'; import * as MOVE from './poses3.js'; import { poseInto } from './gear3d.js'; import { faceOf } from './levimod.js'; import { T } from './viz.js';

const KNOBS = { harpy: ['detune', 'swarm'], basilisk: ['', 'l2', 'l3', 'l4'], claw: ['bite'], brontes: ['drive'] }, NONE = [], AT = new Map(), at = (h, k) => { const id = h.type + k; let i = AT.get(id); if (i === undefined) AT.set(id, i = spec(h).findIndex(s => s.key === k)); return i; };
// m: what the box remembers from picture to picture. It gives back what the drawing needs, and makes nothing anew after the first time
export const beastOf = (h, key, m, on) => {
  const q = on ? M.f.heads[h.slot] : null, n = m.fig ??= figs.kept(g); figs.hear(key, n, q, on ? M.hist.get(h.slot)?.env ?? 0 : 0, M.beat, V.dt, M.calm); if (h.type === T.LEVIATHAN) { const f = faceOf(h); n.notes = f.note; n.loud = f.light; } const K = KNOBS[key] ?? NONE; for (let i = 0; i < K.length; i++) { const p = K[i] ? at(h, K[i]) : -1; if (p >= 0) n.knob[i] = norm(spec(h)[p], h.par[p]); }
  const o = m.beast ??= { fig: n, bones: null, glows: null, glow: 0 }; if (SK.plain) return o; const s = m.body?.key === key ? m.body : m.body = MOVE.kept(key); MOVE.play(s, n); o.bones = poseInto(s.bones, key, s.set); o.glows = s.glows; o.glow = s.glow; return o; };
// The line drawing in the room the box has for it
export const inked = (o, a, on) => { const n = o.fig; n.a = on ? 1 : .4; figs.draw(a.mesh, a.x - a.rx, a.y - a.ry, a.rx * 2, a.ry * 2, n); };
