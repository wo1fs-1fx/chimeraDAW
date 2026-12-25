// own clean: the piano roll: four bars of long chords with a melody above them, and at the bottom how hard each is played
await ready(); go('tracks'); const RL = window.__RL, h = sel('HOLLOW'); await show({ paneH: 560, pane: 'editor' }); await run(); await wait(300);
const lanes = Array.from({ length: 8 }, () => ({ len: 64, turn: 0, mute: 0, s: [] })), put = (l, p, d, len, v) => lanes[l].s.push([p, 1, v, 100, 0, d, len * 4, 0]);
[[0, [0, 2, 4, 7]], [16, [-2, 0, 2, 5]], [32, [-1, 1, 3, 6]], [48, [1, 3, 5, 8]]].forEach(([p, c]) => c.forEach((d, i) => put(i, p, d, 15, [82, 60, 66, 54][i])));
[[2, 11, 2, 74], [4, 14, 3, 96], [8, 13, 1, 58], [10, 12, 2, 70], [14, 11, 2, 62], [18, 12, 2, 80], [20, 14, 4, 100], [26, 13, 2, 66], [28, 11, 3, 72], [34, 13, 2, 78], [36, 15, 3, 98], [40, 14, 1, 60], [42, 13, 2, 72], [46, 12, 2, 64], [50, 12, 2, 82], [52, 15, 2, 100], [54, 14, 2, 76], [57, 12, 4, 88]].forEach(([p, d, len, v], i) => put(4 + i % 2, p, d, len, v));
M.say({ c: 'letterSet', h: h.slot, l: 0, lanes }); await wait(400); M.sel = h.slot; await jump(0); await wait(700); act('rlFit'); await wait(900);
await until(() => { const b = here() % 16; return b > 9.2 && b < 9.8; }, 9000); bye(); await wait(120); return done(`${RL.own().length} notes`);
