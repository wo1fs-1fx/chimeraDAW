// What the creatures of the instruments do when they are played. art/beasts3.py made them out of bone, rusted iron and chrome (web/art/gear3.bin), gear3d.js draws them, and here stands what moves by what. figs.js does the same for the line drawings of the clean look, and both read the same numbers, so that one state is enough for both.
//   const s = kept(key);                        one for every place a creature stands in, made once and kept: its bones, its lights, and what eases from picture to picture
//   play(s, n);                                 every frame: s.set says what each bone is doing, s.glows how bright each light is, s.glow how much of it falls on the plate around
//   poseInto(s.bones, key, s.set);              (gear3d.js) the same as the shader wants it. Nothing here is made anew: no list, no function, no text
//   still(s, loud);                             how it stands on a card, 0 when it is quiet, 1 when it is loud
// n: the numbers, by the names they have in figs.js, whose state can be handed over as it is:
//   t the beat; dt seconds since the last picture; level how loud, 0 to 1; still: "reduce motion": the body stands as it does when it is quiet, and light comes and goes slowly; snap: at once instead of easing
//   aux[0 to 7], lit[0 to 7] from 0 to 1, hits (how many notes there have been), note: as the instrument tells them; notes, loud: the voices of LEVIATHAN, as MIDI note and 0 to 1
//   knob[0 to 3], from 0 to 1: BASILISK 1, l2, l3, l4 (a point of the crown for each sine); HARPY detune, swarm; CLAW bite; BRONTES drive; OMEN how many beats it counts, if it is not to find that out by itself. All 1 to begin with
// BONES and GLOWS are the agreement with art/third/<key>.py: the same names in the same order, or the wrong thing moves. tests and the bench compare them with the file
const TAU = Math.PI * 2, clamp = (v, a = 0, b = 1) => v > a ? v < b ? v : b : a, mix = (a, b, k) => a + (b - a) * k; /* what isn't a number becomes the lower end */

// ---------------------------------------------------------------- the agreement: name, kind (turn: degrees, move: points, scale: times), from, to, and the bone it hangs on. Bone 0 stands still and isn't written down
const eight = (n, ...r) => Array.from({ length: 8 }, (_, i) => [`${n} ${i + 1}`, ...r]), some = (n, k, ...r) => Array.from({ length: k }, (_, i) => [`${n} ${i + 1}`, ...r]);
const PRONG = [6, 9, 9, 7];          // how far the tongues of the bolt swing, from the top down
export const BONES = {
  leviathan: [['head', 'turn', -4, 4], ['jaw', 'turn', 0, 24, 'head'], ...some('coil', 6, 'move', -27, 0), ...eight('voice', 'move', -180, 180)],
  brontes: [['skull', 'move', -7, 0], ['jaw', 'turn', 0, 8], ['pupil', 'scale', .45, 1, 'skull'], ...eight('prong', 'turn').map((b, i) => [...b, -PRONG[i >> 1], PRONG[i >> 1]])],
  hammer: [...eight('drum', 'move', 0, 6), ['left mallet', 'turn', -180, 180], ['right mallet', 'turn', -180, 180], ['jaw', 'turn', 0, 10]],
  serpent: [...some('fold', 6, 'scale', .80, 1.08), ['head', 'turn', -10, 10], ['tongue', 'scale', .2, 1, 'head']],
  harpy: [['left arm', 'turn', 0, 13], ['right arm', 'turn', 0, 13], ['left wing', 'turn', 0, 70, 'left arm'], ['right wing', 'turn', 0, 70, 'right arm'], ...['left', 'right'].flatMap(n => some(n + ' feather', 7, 'turn').map((b, i) => [...b, ...(i < 3 ? [-5, 36, n + ' arm'] : [-64, 8, n + ' wing'])])), ['jaw', 'turn', 0, 24]],
  basilisk: [['upper lid', 'turn', 12, 38], ['lower lid', 'turn', 12, 38], ['eyeball', 'turn', -11, 11], ['pupil', 'scale', .2, 1, 'eyeball'], ...some('point', 4, 'scale', .72, 1.12), ['tail', 'turn', -4, 4], ['lower beak', 'turn', 0, 20]],
  omen: [['sway', 'turn', -5, 5], ['bird', 'turn', -8, 190, 'sway'], ['head', 'turn', -13, 13, 'bird'], ['beak', 'turn', 0, 24, 'head'], ['left wing', 'turn', -3, 47, 'bird'], ['right wing', 'turn', -3, 47, 'bird'], ['talons', 'turn', 0, 36, 'bird'], ['left pupil', 'scale', .5, 1.6, 'head'], ['right pupil', 'scale', .5, 1.6, 'head'], ...['left', 'right'].flatMap(s => some(`${s} feather`, 6, 'turn', -2, 0, `${s} wing`).map((b, i) => [b[0], b[1], b[2], +(14.2 * (i + 1) + 3).toFixed(1), b[4]])), ...['left inner', 'left outer', 'right inner', 'right outer'].map((s, i) => [`${s} toe`, 'turn', -2, i & 1 ? 28 : 16, 'talons'])],
  maw: [...eight('tooth', 'move', 0, 16), ['left eye', 'turn', -18, 18], ['right eye', 'turn', -18, 18]],
  behemoth: [['jaw', 'turn', 0, 20]],
  breath: [['left belly', 'scale', .86, 1.08], ['right belly', 'scale', .86, 1.08], ['jaw', 'move', -2, 10], ...some('ribbon', 4, 'move', -9, 9)],
  hollow: [['mask', 'turn', -7, 7], ['tail', 'turn', -8, 8], ['tip', 'turn', -8, 8, 'tail']],
  claw: [['skull', 'turn', -3, 3], ['lower beak', 'turn', 0, 16, 'skull'], ['foot', 'turn', 0, 5], ...some('claw', 4, 'turn', 0, 30, 'foot')],
};
export const GLOWS = {
  leviathan: ['eye', 'throat', 'nostrils', ...eight('voice').flat(), ...some('back', 5).flat()], brontes: ['eye', 'mouth', ...eight('prong').flat()], hammer: ['eyes', ...eight('drum').flat()], serpent: ['eyes', ...some('wound', 5).flat()], harpy: ['eyes', 'heart'], basilisk: ['eye', ...some('point', 4).flat()],
  omen: ['eyes', 'beak', ...some('plate', 14).flat()], maw: ['pupils', 'throat', ...eight('root').flat()], behemoth: ['eyes', 'mouth'], breath: ['eyes', 'mouth', 'left gust', 'right gust', 'round the eyes', 'throat', 'left edge', 'right edge'], hollow: ['eyes', 'mouth', ...some('ring', 3).flat()], claw: ['eye', ...some('claw', 4).flat()],
};
// How large each stands in its box, times the size it was made in (art.k in gear.js), and where: x and y of its middle, and half of the room it has. The seven plain instruments and BRONTES share one box, 540 by 320
const PLAIN = [120, 160, 98, 118]; export const SIZE = { leviathan: 1, brontes: .76, hammer: .96, serpent: .97, harpy: .95, basilisk: .93, omen: 1, maw: .89, behemoth: 1, breath: .95, hollow: .97, claw: 1 };
export const PLACE = { leviathan: [220, 126, 200, 70], brontes: PLAIN, hammer: PLAIN, serpent: PLAIN, harpy: [370, 118, 106, 78], basilisk: [356, 122, 88, 84], omen: PLAIN, maw: PLAIN, behemoth: [500, 100, 118, 66], breath: PLAIN, hollow: PLAIN, claw: PLAIN };

// ---------------------------------------------------------------- what is being posed: the numbers, the bones, the lights, what is kept from one picture to the next (E: every figure has 96 places of its own); how much time has gone by, whether it stands still or takes its pose at once; the beat, how loud it is, and a slow breath, once in 16 beats
let N = null, A = null, G = null, E = null, DT = 0, still_ = false, snap = false, T = 0, L = 0, B = 0, SHINE = 0;
// Light comes and goes; a limb goes there faster than it falls back; a heavy thing swings a little past where it belongs (w: how quick, z: how soon it is quiet: .4 swings, 1 doesn't). Each takes one place in E, swing() two
const lit = (i, to, up = 60, down = 8) => snap ? E[i] = to : E[i] += (to - E[i]) * (1 - Math.exp(-DT * (to > E[i] ? still_ ? 4 : up : still_ ? 2.5 : down)));
const go = (i, to, up, down) => snap ? E[i] = to : E[i] += (to - E[i]) * (1 - Math.exp(-DT * (to > E[i] ? up : down)));
const swing = (i, to, w, z) => { if (snap) { E[i + 1] = 0; return E[i] = to; } let v = E[i], q = E[i + 1]; const n = Math.ceil(DT * 120), h = n ? DT / n : 0; for (let k = 0; k < n; k++) { q += (w * w * (to - v) - 2 * z * w * q) * h; v += q * h; } E[i + 1] = q; return E[i] = v; };
// A pad that is struck arrives as the strength of its note, 1 at most and rarely more than .8, and a fifth less in every picture after that. Half strength is a good hit already
const pad = i => clamp(N.lit[i] * 1.45);
// How far a filter is open: it is told in Hz
const open = hz => clamp(Math.log2(Math.max(60, hz) / 60) / 7.4);
// How far the wobble is open, and what it was some way back in its round: a round is kept in 48 places from i on, and what the instrument tells is written where its phase (aux[4]) stands
const round = (i, v, phase) => { const p = clamp(phase, 0, .9999) * 48 | 0, was = E[i + 48] | 0; if (snap || E[i + 49] === 0) { E.fill(v, i, i + 48); E[i + 49] = 1; } for (let k = was, n = 0; k !== p && n < 48; k = (k + 1) % 48, n++) E[i + k] = v; E[i + p] = v; E[i + 48] = p; }, before = (i, back) => { const p = (E[i + 48] - back * 48 + 96) % 48, k = p | 0, f = p - k; return mix(E[i + k], E[i + (k + 1) % 48], f); };

const POSE = {
  // ================================================================ LEVIATHAN: the jaw is the sound, and the wobble runs down her back
  leviathan() {
    const w = clamp(N.aux[1]), j = go(0, L * (.35 + .65 * w), 34, 20), up = go(1, clamp(L * 1.6), 12, 3), n = snap ? N.note : E[2] === 0 ? N.note : E[2]; E[2] = n + (N.note - n) * (1 - Math.exp(-DT * 7)); round(16, w, N.aux[4]);
    A[1] = clamp((N.note - E[2]) / 7, -1, 1) * 4 * up + .5 * B; A[2] = 1.2 + 22.8 * j;
    for (let i = 0; i < 6; i++) { const k = before(16, (i + 1) * .125), swell = Math.sin(T * Math.PI / 8 - i * .8); A[3 + i] = mix(-13 - i * 1.5 + 2.6 * swell, -27 + 27 * k, up); if (i < 5) G[11 + i] = mix(.16 + .06 * swell, .10 + .34 * k, up); }          // her back: the fire between the plates goes with the wave
    G[0] = .20 + lit(3, L * (.25 + 1.25 * w), 40, 14); G[1] = .10 + lit(4, L * open(N.aux[0]) * 1.5, 40, 12); G[2] = .06 + lit(5, L * open(N.aux[5]) * 1.1, 40, 12);
    let any = 0; for (let i = 0; i < 8; i++) any = Math.max(any, N.loud[i]); for (let i = 0; i < 8; i++) { const q = any > .004 ? N.notes[i] : N.note, e = any > .004 ? N.loud[i] : i ? 0 : L * .9; if (e > .004 || snap) E[70 + i] = clamp((q - 24) / 72); A[9 + i] = 200 * (-.86 + 1.70 * E[70 + i]); G[3 + i] = lit(78 + i, e * 1.2, 50, 7); }
    SHINE = .10 + .55 * j;
  },
  // ================================================================ BRONTES: eight drums, eight prongs of the bolt
  brontes() {
    const kick = go(0, pad(0), 60, 9), crack = lit(1, pad(1), 90, 10); A[1] = -7 * kick; A[2] = clamp(8 * swing(2, clamp(kick * 1.3), 26, .5) + 1.2 * L, 0, 8); A[3] = mix(.45, 1, clamp(kick + .18 * L));
    for (let i = 0; i < 8; i++) { const e = lit(10 + i, pad(i), 90, 8), d = swing(20 + i * 2, clamp(e * 1.8), 36, .4), out = (i & 1 ? 1 : -1) * (i < 4 ? 1 : -1); A[4 + i] = PRONG[i >> 1] * clamp(out * d, -1, 1); G[2 + i] = .05 + 1.45 * e; }
    G[0] = .22 + .7 * lit(4, L, 40, 8) + .9 * crack; G[1] = .05 + lit(5, L * clamp(N.knob[0]), 30, 6) * 1.1; SHINE = .12 + .5 * L + .3 * kick;
  },
  // ================================================================ HAMMER: the drum that is struck burns and leaps out of its claws, and one of his two hammers has turned to it
  hammer() {
    let bright = 0; for (let i = 0; i < 8; i++) { const v = pad(i), m = i > 0 && i < 5 ? 1 : 0, e = lit(10 + i, v, 90, 8), d = swing(20 + i * 2, clamp(e * 1.8), 40, .4); A[1 + i] = clamp(6 * d, 0, 6); G[1 + i] = .035 + 1.425 * e; bright = Math.max(bright, e);
      // the left hammer has lane 0 and the three on its side (5, 6, 7), the right one the others. It turns the shorter way round; on a card it is there already, at the loudest of its four
      if (snap) { if (v > E[48 + m]) { E[48 + m] = v; E[58 + m] = i / 8; E[50 + m] = 1; } } else if (v > .15 && v > E[40 + i] + .06) { let q = i / 8 - E[56 + m]; q -= Math.round(q); E[58 + m] = E[56 + m] + q; E[50 + m] = 1; } E[40 + i] = v; }
    for (let m = 0; m < 2; m++) { const rest = (m ? .19 : -.19) * (1 + .03 * B), hold = E[50 + m] = Math.max(0, E[50 + m] - DT * 1.4), to = hold > .02 ? E[58 + m] : rest; let q = to - E[56 + m]; q -= Math.round(q); E[56 + m] += snap ? q : clamp(q * (1 - Math.exp(-DT * (hold > .02 ? 40 : 6))), -DT * 4.5, DT * 4.5); E[56 + m] -= Math.round(E[56 + m]); A[9 + m] = -360 * E[56 + m]; }
    A[11] = clamp(10 * swing(36, L, 26, .5), 0, 10); G[0] = .18 + .8 * lit(38, L, 40, 8) + .7 * lit(39, Math.max(pad(2), pad(5)), 90, 9); SHINE = .10 + .35 * L + .35 * bright;
  },
  // ================================================================ SERPENT: the wobble goes down its body, fold by fold
  serpent() {
    const v = clamp(N.aux[1], -1, 1), n = snap || E[2] === 0 ? N.note : E[2]; E[2] = n + (N.note - n) * (1 - Math.exp(-DT * 7)); round(16, v * .5 + .5, N.aux[4]); if (N.hits !== E[3]) { E[3] = N.hits; if (!snap) E[4] = 1; } E[4] = snap ? L : Math.max(0, E[4] - DT * 3.2);
    let was = L * v; for (let i = 0; i < 6; i++) { was = go(5 + i, was, 30 - i * 2, 30 - i * 2); A[1 + i] = .95 + .13 * was + .012 * Math.sin(T * Math.PI / 8 - i * .7); }
    A[7] = clamp((N.note - E[2]) / 7, -1, 1) * 10 + 3 * L * v + 1.2 * B; A[8] = mix(.2, 1, Math.sin(clamp(E[4]) * Math.PI * (snap ? .5 : 1)) * (snap ? L : 1));
    G[0] = .20 + lit(11, L * (.35 + open(N.aux[0])), 40, 8); for (let i = 0; i < 5; i++) { const f = T - i * .25, u = f - Math.floor(f); G[1 + i] = .10 + 1.3 * L * (snap ? .9 - i * .12 : (1 - u) ** 2); } SHINE = .10 + .5 * L;
  },
  // ================================================================ HARPY: seven saws, seven feathers a side; each beats as fast as its saw does against the middle one. The feathers hang: when an arm swings out they stay behind, then they swing after it
  harpy() {
    const gate = N.aux[3] > 0 || L < .02 ? clamp(N.aux[3] || 1) : 0, o = clamp(swing(0, clamp(L * 1.25), 22, .62), 0, 1), d = clamp(N.knob[0]), cents = .55 * d * d + .06 * d, hz = 440 * 2 ** ((clamp(N.note, 24, 96) - 69) / 12), shut = go(2, 1 - gate, 60, 24), calm_ = 1 - clamp(o * 3); A[1] = A[2] = 13 * o + .5 * (1 + B) * calm_; A[3] = A[4] = 70 * o + 1.2 * (1 + B) * calm_;
    for (let i = 0; i < 7; i++) { const beat = Math.min(8, Math.abs(hz * (2 ** (SAW[i] * cents / 12) - 1))), p = E[10 + i] += snap ? 0 : DT * beat, there = clamp(clamp(N.knob[1]) * 3.4 - (i + 1 >> 1) + 1), hang = swing(30 + i * 2, o, 15 - i * .5, .5), lean = FAN[i] * hang * (1 - .55 * shut) - (1 - there) * 8 * o;
      const v = lean - (i < 3 ? -A[1] : A[3] - A[1]) + Math.sin((p + i * .13) * TAU) * 5 * L * there * (1 - shut); E[10 + i] = p > 1e4 ? p - 1e4 : p; A[5 + i] = A[12 + i] = v; }
    A[19] = 24 * go(6, clamp(L * 1.2) * (1 - .5 * shut), 30, 10); G[0] = .18 + 1.0 * lit(4, L, 40, 8); G[1] = .06 + 1.4 * lit(5, L * open(N.aux[0]) * (1 - .6 * shut), 40, 10); SHINE = .08 + .5 * L;
  },
  // ================================================================ BASILISK: GAZE opens the lids, and each of the four sines has a point of the crown
  basilisk() {
    const g = go(0, clamp(N.aux[2]), 20, 12), o = L > .02 ? .35 + .65 * g : .12, w = clamp(N.aux[1]), l = go(1, o, 18, 8); if (N.hits !== E[2]) { E[2] = N.hits; if (!snap) E[3] = 1; } E[3] = snap ? L : Math.max(0, E[3] - DT * 3); A[1] = A[2] = 12 + 26 * l; A[3] = 11 * Math.sin(T * Math.PI / 8); A[4] = .42 + .58 * clamp(1 - g * .95);
    for (let i = 0; i < 4; i++) { const e = i ? L * clamp(N.knob[i]) * (.35 + .65 * E[3]) : L, v = lit(4 + i, e, 50, 9); A[5 + i] = mix(.72, 1.12, clamp(go(8 + i, e, 40, 9))); G[1 + i] = .05 + 1.0 * v; }
    A[9] = 4 * go(12, clamp(L * (w * 2 - 1), -1, 1), 24, 24) + 1.2 * B; A[10] = clamp(20 * swing(13, L, 24, .55), 0, 20); G[0] = .14 + .58 * lit(15, Math.max(g, L * .5), 40, 9) + .16 * w * L; SHINE = .10 + .55 * g * L;
  },
  // ================================================================ OMEN: it counts the beats to the hit on the plates round its eyes, and when the hit lands it turns over
  omen() {
    const a = N.aux[0], hit = pad(3), was = E[0], all = N.knob[0] > 1 ? N.knob[0] : Math.max(E[1], a, 1); E[1] = a < 0 ? 0 : a > was + .5 || was < 0 ? Math.max(a, 1) : all; if (!snap && (hit > .3 && hit > E[2] + .05 || was >= 0 && was < .30 && a < 0)) E[3] = T; E[0] = a; E[2] = hit;
    const up = snap ? L > .9 ? 1 : 0 : E[3] > 0 && T >= E[3] && T - E[3] < 2 ? 1 : 0, f = swing(4, up, up ? 12 : 8.5, .72), near = a >= 0 ? clamp(1 - a / all) : 0, ey = lit(8, up ? 1 : near, up ? 90 : 10, 5), held = a >= 0 && a < 1 ? a : 1, side = Math.floor(T) & 1 ? 1 : -1;
    // the pendulum of a clock: it swings once in four beats, wider the nearer the hit is, its head ticks with every beat, and in the last one it holds its breath
    A[1] = clamp(go(13, up ? 0 : a >= 0 ? (1.6 + 3.4 * near) * held : 1.5, 3, 6) * Math.cos(T * Math.PI / 2), -5, 5); A[2] = clamp(180 * f, -8, 190); A[3] = clamp(swing(14, up ? T - E[3] > 1 ? 9 : 0 : a >= 0 ? side * (3 + 6 * near) * held : 5 * Math.sin(T * Math.PI / 16) - A[1], 19, .5), -13, 13); A[4] = clamp(24 * go(9, Math.max(L * .55, up * .85), 30, 9), 0, 24);
    // the arms open first, the feathers after them; the claws let go and spread; the pupil is wide while it waits and a pinhole when it comes
    const wide = swing(6, up ? .97 + .05 * L : .05 * near + .02 * B, 15, .62), fan = swing(11, up ? .97 + .05 * L : .07 * near + .015 * B, 11, .52), toe = go(18, up, 30, 5); A[5] = A[6] = clamp(43 * wide, -3, 47); A[7] = 34 * go(16, up, 40, 5); A[8] = A[9] = clamp(go(17, up ? .5 : a >= 0 ? 1.5 - .6 * near : 1.3 + .1 * B, 14, 4), .5, 1.6); for (let i = 1; i < 7; i++) A[9 + i] = A[15 + i] = clamp(14.2 * i * fan, -2, 14.2 * i + 3); A[22] = A[24] = 14 * toe; A[23] = A[25] = 26 * toe;
    G[0] = up ? 1 + .5 * ey : near > 0 ? -1.15 - .85 * near : .16 + .3 * L; G[1] = .05 + 1.1 * lit(10, up ? 1 : L * .6, 40, 8); const n = up ? 14 : near * 14; for (let i = 0; i < 14; i++) G[2 + i] = lit(20 + i, clamp(n - i) * (up ? 1.35 : .85) + .04, 60, 6); SHINE = .08 + .3 * near + .5 * ey * up;
  },
  // ================================================================ MAW: the tooth of the pad drops out of the gum, and its root burns as long as the sample runs
  maw() {
    for (let i = 0; i < 8; i++) { const v = pad(i), a = N.aux[i], on = a >= 0 && a < 1, e = lit(10 + i, v, 90, 8), d = swing(20 + i * 2, clamp(v * 1.4 + (on ? .55 * (1 - a) : 0)), 34, .5); A[1 + i] = clamp(16 * d, 0, 16); G[2 + i] = .05 + lit(40 + i, on ? 1.35 - 1.0 * a : 0, 60, 9) + .5 * e; if (v > .15 && v > E[50 + i] + .06) E[0] = (i - 3.5) / 3.5; E[50 + i] = v; }
    if (L < .01 && !snap) E[0] *= Math.exp(-DT * .7); A[9] = A[10] = 18 * go(1, E[0], 26, 26); G[0] = .15 + 1.08 * lit(2, L, 40, 8); G[1] = .006 + 1.044 * lit(3, L, 40, 7); SHINE = .12 + .55 * L;
  },
  // ================================================================ BEHEMOTH stands in gear.bin and moves as it always has
  behemoth() { const l = clamp(L * 1.1), j = go(0, l * clamp(N.aux[1]), 24, 24); A[1] = 20 * j; G[0] = .10 + l * 1.3; G[1] = l * clamp(N.aux[1]) * 1.6; SHINE = l * .7; },
  // ================================================================ BREATH: two gusts, two halves of the bag
  breath() {
    for (let m = 0; m < 2; m++) A[1 + m] = clamp(.89 + .19 * swing(m * 2, L * (.35 + .65 * open(N.aux[m])), 9, .55) + (m ? -.008 : .008) * B, .86, 1.08);
    A[3] = -1.6 + .4 * B + 11.2 * go(4, L, 16, 5); for (let i = 0; i < 4; i++) A[4 + i] = 9 * Math.sin(T * Math.PI / (i & 1 ? 4 : 2.5) + i * 1.9) * (.25 + .75 * L);
    const f = snap ? .5 : h(Math.floor(T * 8)); G[0] = .16 + lit(5, L * (.55 + .5 * f), 50, 12); G[1] = .03 + 1.25 * lit(6, L, 30, 6); for (let m = 0; m < 2; m++) G[2 + m] = .04 + 1.25 * lit(12 + m, L * (.25 + .75 * open(N.aux[m])), 24, 7); for (let m = 0; m < 4; m++) G[4 + m] = .02 + .34 * G[m]; SHINE = .08 + .5 * L;
  },
  // ================================================================ HOLLOW: a face seen from the inside, and light that runs out of the hole through the bark
  hollow() {
    const slow = go(0, open(N.aux[0]) * 2 - 1, 3, 3); A[1] = clamp(7 * (.72 * Math.sin(T * Math.PI / 8) + .5 * slow * L), -7, 7); A[2] = 8 * Math.sin(T * Math.PI / 4) * (.4 + .6 * L); A[3] = 8 * Math.sin(T * Math.PI / 4 - .9) * (.4 + .6 * L);
    const l = lit(1, L, 14, 4), ember = .5 + .5 * Math.sin(T * Math.PI / 4 - 1); G[0] = .15 + .05 * ember + 1.3 * l; G[1] = .05 + .03 * ember + 1.15 * l;          // quiet, there are embers in it, and they breathe
    for (let i = 0; i < 3; i++) { const f = T / 2 - i * .19, u = f - Math.floor(f); G[2 + i] = .004 + .020 * ember + (i ? 1.15 : .78) * l * (snap ? 1 - i * .25 : .12 + .88 * (1 - u) ** 2); } SHINE = .05 + .5 * l;
  },
  // ================================================================ CLAW: every note strikes with the next of its four claws
  claw() {
    const n = snap || E[2] === 0 ? N.note : E[2]; E[2] = n + (N.note - n) * (1 - Math.exp(-DT * 9)); if (N.hits !== E[1]) { E[1] = N.hits; if (!snap) { E[4 + (N.hits & 3)] = 1; } } let any = 0; const bite = .35 + .65 * clamp(N.knob[0]);
    for (let i = 0; i < 4; i++) { const v = E[4 + i] = snap ? i === (N.hits & 3) ? L : 0 : Math.max(0, E[4 + i] - DT * 3.4), d = swing(10 + i * 2, v > .45 ? 1 : 0, 34, .5); any = Math.max(any, clamp(d)); A[4 + i] = clamp(30 * bite * (snap ? v : d), 0, 30); G[1 + i] = .04 + 1.45 * lit(20 + i, v, 90, 9); }
    A[1] = clamp((N.note - 60) / 24, -1, 1) * 3 * clamp(L * 2) + .6 * B; A[2] = clamp(16 * swing(24, .08 + .92 * L, 24, .55), 0, 16); A[3] = clamp(5 * any, 0, 5); G[0] = .22 + lit(26, L * (.3 + .9 * open(N.aux[0])), 40, 8); SHINE = .08 + .35 * L + .2 * any;
  },
};
const SAW = [0, -.62, .58, -.28, .31, -1, 1], FAN = [0, 3, 8, 12, 13, 13, 12.5], h = i => { const x = Math.sin(i * 127.1 + 11.7) * 43758.5453; return x - Math.floor(x); };

// ---------------------------------------------------------------- the ways in
export const has = key => POSE[key] !== undefined, keys = () => Object.keys(POSE);
export const kept = key => { const b = BONES[key] ?? [], s = { key, set: new Float32Array(32), bones: new Float32Array(384), glows: new Float32Array(16), glow: 0, own: new Float64Array(96), lo: new Float32Array(32), hi: new Float32Array(32) }; for (let i = 0; i < b.length; i++) { s.lo[i + 1] = b[i][2]; s.hi[i + 1] = b[i][3]; if (b[i][1] === 'scale') s.set[i + 1] = 1; } return s; };
// How each stands while it is quiet: that is also how it stands for good with "reduce motion". Reckoned once, the first time somebody asks
const QUIET = {}, calm = key => { let q = QUIET[key]; if (q === undefined) { const s = kept(key); still(s, 0); q = QUIET[key] = s.set; } return q; };
export const play = (s, n) => {
  const f = POSE[s.key]; if (f === undefined) return s; const quiet = n.still ? calm(s.key) : null;          /* asked for first: that poses one itself */ N = n; A = s.set; G = s.glows; E = s.own; DT = clamp(n.dt, 0, .1); still_ = !!n.still; snap = !!n.snap; T = +n.t || 0; L = clamp(n.level); B = Math.sin(T * Math.PI / 8); SHINE = 0;
  f(); s.glow = SHINE; if (quiet !== null) A.set(quiet); else for (let i = 1, lo = s.lo, hi = s.hi; i < 32; i++) { const v = A[i]; A[i] = v > lo[i] ? v < hi[i] ? v : hi[i] : lo[i]; } return s;          /* no bone goes further than was agreed, whatever is written above */
};
// The numbers of a figure on a card: what it would hear if it were as loud as that (0 to 1)
const CARD = { t: 0, dt: 0, level: 0, still: false, snap: true, aux: new Float32Array(8), lit: new Float32Array(8), hits: 0, note: 48, notes: new Float32Array(8), loud: new Float32Array(8), knob: new Float32Array(4) };
const HEARS = {
  leviathan: v => { CARD.aux[0] = 1400; CARD.aux[1] = v; CARD.aux[5] = 900; CARD.notes[0] = 31; CARD.notes[1] = 55; CARD.notes[2] = 67; CARD.loud[0] = .25 + .7 * v; CARD.loud[1] = CARD.loud[2] = .75 * v; }, brontes: v => { CARD.lit[0] = v; CARD.lit[3] = v * .8; }, hammer: v => { CARD.lit[0] = v; CARD.lit[3] = v * .7; },
  serpent: v => { CARD.aux[0] = 300 + 1500 * v; CARD.aux[1] = v; }, harpy: v => { CARD.aux[0] = 400 + 2600 * v; CARD.aux[3] = 1; CARD.t = .7; }, basilisk: v => { CARD.aux[1] = v; CARD.aux[2] = v; CARD.knob[1] = .9; CARD.knob[2] = .7; CARD.knob[3] = .5; CARD.t = 1; }, omen: v => { CARD.aux[0] = v > .9 ? -1 : v > 0 ? 8 * (1 - v) : -1; CARD.knob[0] = 8; },
  maw: v => { CARD.aux.fill(-1); if (v > 0) { CARD.aux[1] = .10; CARD.aux[5] = .35; CARD.lit[1] = v; CARD.lit[5] = v * .55; } }, behemoth: v => { CARD.aux[1] = v; }, breath: v => { CARD.aux[0] = 300 + 5000 * v; CARD.aux[1] = 200 + 1500 * v; CARD.t = 1.3; }, hollow: v => { CARD.aux[0] = 300 + 1200 * v; CARD.t = 2; }, claw: v => { CARD.aux[0] = 500 + 3000 * v; CARD.hits = 1; CARD.note = 60 + 12 * v; },
};
export const still = (s, loud) => { CARD.t = 0; CARD.level = loud; CARD.aux.fill(0); CARD.lit.fill(0); CARD.notes.fill(0); CARD.loud.fill(0); CARD.knob.fill(1); CARD.hits = 0; CARD.note = 48; HEARS[s.key]?.(loud); s.own.fill(0); return play(s, CARD); };
