// The app lays regions down by itself: what was sung goes over what was there, and that is cut back, cut in two, or gone. The window has the same rules for the hand.
// Both get the same tracks here, thousands of them, and have to come to the same end.     node tests/regions.mjs PROGRAM      (the program is tests/regions.cpp)
import { execFileSync } from 'node:child_process';
import * as K from '../web/js/clips.js';
import * as T from '../web/js/comp.js';
let fails = 0; const check = (ok, what, a) => { console.log(`${ok ? 'pass' : 'FAIL'}  regions: ${what}${a === undefined ? '' : `  (${a})`}`); if (!ok) fails++; };
let seed = 4711; const rnd = () => (seed = (seed * 1103515245 + 12345) & 0x7fffffff) / 0x7fffffff, pick = a => a[Math.floor(rnd() * a.length)], near = (g, n) => Math.round(rnd() * n / g) * g;
const asks = [], want = []; let ids = 0; const none = () => 0, row = c => [c.id, c.s, c.at, c.len, c.off, c.bpm, c.fi, c.fo, c.lp, +c.rv, c.sy];
const clip = L => { const lp = rnd() < .35 ? pick([.5, 1, 2, 4, 1.5]) : 0, len = lp ? lp * (rnd() < .4 ? 1 + Math.floor(rnd() * 5) : 1 + rnd() * 5) : rnd() < .5 ? 1 + near(.25, 16) : .05 + rnd() * 20, sy = pick([0, 0, 1, 2]), c = { id: ++ids, s: 0, at: 0, len, f: 'x', n: 'x', off: rnd() * 30, bpm: pick([174, 87, 150, 200]), g: 0, p: sy === 2 ? pick([0, 5, -3]) : 0, fi: rnd() < .3 ? rnd() * len : 0, fo: rnd() < .3 ? rnd() * len : 0, lp, rv: rnd() < .4, mu: false, sy }; return { ...K.put(c, rnd() < .5 ? near(.5, L.total) : rnd() * L.total, L), ...rnd() < .05 ? { at: 500 } : {} }; };
const says = (o, l) => o.push(...l.map(c => `C ${[c.id, c.s, c.at, c.len, c.off, c.bpm, c.p, c.fi, c.fo, c.lp, +c.rv, c.sy].join(' ')}`));
for (let i = 0; i < 6000; i++) {
  const bpm = pick([174, 140, 90.5]), sec = Array.from({ length: 1 + Math.floor(rnd() * 5) }, (_, k) => ({ id: k * 3 + 1, bars: 1 + Math.floor(rnd() * 16) })), L = K.lay(sec), how = i % 3; asks.push(`P ${bpm} ${sec.length} ${sec.map(s => `${s.id} ${s.bars}`).join(' ')}`);
  if (how === 0) { const c = clip(L), x = rnd() < .3 && c.lp ? c.lp * Math.round(rnd() * 5) + (rnd() - .5) / 100 : rnd() < .3 ? near(.25, c.len) : rnd() * c.len; says(asks, [c]); asks.push(`S ${x} ${K.EPS}`); want.push(['cut', K.split(c, x, L, bpm, none, K.EPS)]); }
  if (how === 1) { const l = Array.from({ length: 1 + Math.floor(rnd() * 7) }, () => clip(L)), a = rnd() < .4 ? near(1, L.total) : rnd() * L.total, b = a + (rnd() < .4 ? 1 + near(1, 16) : .01 + rnd() * 20); says(asks, l); asks.push(`V ${a} ${b}`); want.push(['clear', K.carve(l, a, b, L, bpm, none)]); }
  if (how === 2) { const c = clip(L), x = rnd() < .5 ? near(4, L.total) : rnd() * L.total * 1.1; says(asks, [c]); asks.push(`A ${x}`); want.push(['put', [K.put(c, x, L)]]); }
}
// The takes of a region: what is heard of them, and what becomes of them when one is swiped over
for (let i = 0; i < 5000; i++) {
  const sec = 1 + rnd() * 30, n = 1 + Math.floor(rnd() * 6); let q = { sec, all: Array.from({ length: n }, (_, k) => { const at = k && rnd() < .4 ? rnd() * sec * .8 : 0; return { id: k * 2 + 1, at, len: rnd() < .5 ? sec - at : (sec - at) * (.05 + .95 * rnd()), off: rnd() * 60, k: rnd() < .8 ? 1 : .8 + rnd() * .5 }; }), comp: [] }; q.comp = [[0, pick(q.all).id]];
  for (let k = Math.floor(rnd() * 8); k > 0; k--) { const a = rnd() < .2 && q.comp.length > 1 ? pick(q.comp)[0] + (rnd() - .5) * .006 : rnd() * sec, b = a + (rnd() < .3 ? rnd() * .03 : rnd() * sec * .6); q = T.paint(q, pick(q.all).id, a, b); }
  asks.push(`T ${sec} ${q.all.length} ${q.comp.length} ${q.all.map(t => [t.id, t.at, t.len, t.off, t.k].join(' ')).join(' ')} ${q.comp.map(c => c.join(' ')).join(' ')}`);
  if (i % 2) { const rv = rnd() < .4, edge = rnd() < .3 && q.comp.length > 1 ? pick(q.comp)[0] + (rnd() - .5) * .03 : rnd() * sec, span = rnd() * sec, off = rv ? edge + span : edge, alone = rnd() < .2 ? pick(q.all).id : 0; asks.push(`K ${off} ${span} ${+rv} ${alone}`); want.push(['heard', T.cuts(q, off, span, rv, alone).map(x => [x.t.id, x.from, x.to, x.in, x.out, x.off, x.pre, x.post])]); }
  else { const id = pick(q.all).id, a = rnd() < .3 && q.comp.length > 1 ? pick(q.comp)[0] + (rnd() - .5) * .01 : (rnd() * 1.2 - .1) * sec, b = a + (rnd() < .3 ? rnd() * .02 : rnd() * sec); asks.push(`B ${id} ${a} ${b}`); want.push(['swiped', T.paint(q, id, a, b).comp]); }
}
const got = execFileSync(process.argv[2], { input: asks.join('\n') + '\n', maxBuffer: 64e6 }).toString().trim().split('\n').map(s => JSON.parse(s)); check(got.length === want.length, 'every question is answered', `${got.length} of ${want.length}`);
for (const [k, what] of [['cut', 'a region that is cut in two (or three, if it goes round) comes out alike in the app and in the window'], ['clear', 'and so does a track on which a stretch is cleared for something new'], ['put', 'and a region that is set down somewhere on the line'], ['heard', 'of several takes, the app plays the pieces that the window draws'], ['swiped', 'and swiping over one of them does the same in both']]) {
  let bad = 0, n = 0, worst = 0, first = ''; want.forEach(([w, l], i) => { if (w !== k) return; n++; const a = w === 'heard' || w === 'swiped' ? l : l.map(row), b = got[i] ?? []; const off = a.length !== b.length ? Infinity : Math.max(0, ...a.flatMap((r, j) => r.map((v, m) => Math.abs(v - b[j][m])))); if (off > 1e-6) { bad++; first ||= JSON.stringify([a, b]).slice(0, 400); } else worst = Math.max(worst, off); });
  check(!bad && n > 1000, what, bad ? `${bad} of ${n} differ, the first: ${first}` : `${n} tried, at most ${worst.toExponential(1)} apart`);
}
console.log(fails ? `\n${fails} FAILED` : '\nall passed'); process.exit(fails ? 1 : 0);
