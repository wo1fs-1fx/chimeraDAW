// What the figures of the six later devices do when music goes through them. art/beasts2.py made them, web/art/gear2.bin has them, and gear.js, which has the others, asks here.
// c is what gear.js gives every figure: show (what the device says it is doing, see the line `show:` over each one in engine/gear2.h), on, beat, v(knob), ease(name, to, how fast)
import { posed, along } from './gear3d.js'; import { clamp } from './kit.js';
const up = v => clamp((20 * Math.log10(Math.max(v, 1e-5)) + 48) / 48), TAU = Math.PI * 2;
const run = p => { const f = p - Math.floor(p); return (1 - f) ** 3; };          // something that is bright, dies away, and comes again: once for every whole number
const FIGURE = {
  // the tail jerks to one side and to the other with every time it says it, and the piece that burns is which time it is
  spasm: (c, s, e) => {
    const held = c.on && (s[2] > 0 || s[1] > 0), j = Math.round(s[0]), l = c.on ? up(s[3]) : 0, kick = e('k', held ? (j & 1 ? -1 : 1) * (1 - s[1]) ** 1.4 * (j ? 1 : .35) : 0, 34), set = [0], gl = [];
    for (let i = 0; i < 7; i++) { set.push(8 * kick * (.55 + .45 * Math.cos(i * .7)) + 1.5 * l * Math.sin(c.beat * Math.PI / 4 + i * .55)); gl.push(!c.on ? 0 : held ? i === j % 7 ? 1.5 : i < j % 7 ? .5 : .1 : .08 + .3 * l); }
    set.push(14 * kick); gl.push(!c.on ? 0 : held ? .5 + 1.1 * s[2] : .15); const m = posed('spasm', set); for (let i = 2; i < 9; i++) along(m, i - 1, i); return { bones: m, glows: gl, glow: held ? .25 + .6 * (1 - s[1]) : l * .2 };
  },
  // two doors of ribs, open as far as the sound gets out, each side on its own when the steps take turns. The heart beats with what goes through it
  ribcage: (c, s, e) => {
    const o = c.on ? e('o', clamp(s[1]), 28) : 0, a = c.on ? e('a', s[2], 28) : 0, l = c.on ? e('l', clamp(s[3] * 1.7), 18) : 0;
    return { bones: posed('ribcage', [0, .94 + .12 * l, 4 + 52 * o * (1 - Math.max(0, a)), 4 + 52 * o * (1 - Math.max(0, -a))]), glows: [c.on ? .10 + .25 * o + l * 1.25 : 0], glow: l * (.3 + .6 * o) };
  },
  // a tower that grows out of itself as the room fills, and its lights climb from floor to floor
  spire: (c, s, e) => {
    const l = c.on ? e('l', up(s[1]) * (1 - .6 * clamp(s[2])), 7) : 0, inn = c.on ? e('i', up(s[0]), 16) : 0, down = Math.round(c.v('step')) === 3, cl = clamp(c.v('climb') * 1.4), set = [0], gl = [c.on ? .10 + inn * .75 : 0];
    for (let i = 0; i < 4; i++) { set.push(9 * clamp(l * 1.7 - i * .16)); const k = down ? 3 - i : i; gl.push(c.on ? .06 + l * (.30 + .45 * (1 - cl) + 1.1 * cl * run(c.beat / 2 - k * .14)) : 0); }
    const m = posed('spire', set); for (let i = 2; i < 5; i++) along(m, i - 1, i); return { bones: m, glows: gl, glow: l * .55 };
  },
  // ten who sing, a mouth for every band: the low ones stand in front
  choir: (c, s, e) => { const set = [0], gl = []; let most = 0; for (let i = 0; i < 10; i++) { const o = c.on ? e('m' + i, clamp(s[i]), 24) : 0; set.push(-11 + 33 * o); gl.push(c.on ? .05 + 1.3 * o : 0); most = Math.max(most, o); } return { bones: posed('choir', set), glows: gl, glow: most * .6 }; },
  // a window for every band, lit as high as it is loud, and the blade over it comes down as hard as it is pressed. One that you listen to alone leaves the others dark
  triptych: (c, s, e) => {
    const al = Math.round(c.v('alone')), set = [0], gl = new Array(9).fill(0), fall = []; let most = 0;
    for (let j = 0; j < 3; j++) { const live = c.on && (!al || al === j + 1), l = c.on ? e('w' + j, clamp((s[j] + 54) / 50), 20) : 0; set.push(Math.max(.04, l)); fall.push((j === 1 ? 58 : 44) * (c.on ? e('f' + j, clamp(s[3 + j] / 20), 16) : 0)); [.44, .28, .68].forEach((k, i) => { gl[j + 3 * i] = live ? k * (.35 + .75 * l) : c.on ? .05 : 0; }); if (live) most = Math.max(most, l); }
    return { bones: posed('triptych', set.concat(fall)), glows: gl, glow: most * .45 };
  },
  // the doors stand as wide open as the room is loud, and the light runs down the passage
  catacomb: (c, s, e) => { const l = c.on ? e('l', up(s[1]) * (1 - .5 * clamp(s[2])), 9) : 0, w = c.on ? 5 + 72 * l : 0, gl = [c.on ? .16 + l * .75 : 0]; for (let i = 0; i < 4; i++) gl.push(c.on ? l * (.25 + 1.2 * run(c.beat - i * .16)) : 0); return { bones: posed('catacomb', [0, w, w]), glows: gl, glow: l * .7 }; },
};
export const figure = (key, c) => FIGURE[key]?.(c, c.show, c.ease);
