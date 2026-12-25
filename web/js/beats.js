// The drums of a song written by the newer rules (maker.js: RULES). A track has eight patterns of four bars each, and they keep their places: 0 far away, 1 gathering,
// 4 at half the speed, and 2, 3, 5, 6 and 7 for the drops. What makes them move on:
//   the third bar is never quite the first again, and the fourth turns round, in every pattern in another way;
//   what is small (a rim, an open hat) goes round in three bars under the four of the beat, so that bars five to eight of a section are never bars one to four;
//   two halves of a drop next to each other never play the same pattern (WAY, below).
// Dice as everywhere: every choice has its own, thrown by its name, and a dial only moves where the line is.
import { roll, STYLES, BUSY, FAST, MIDDLE, SLOW, groove, rest, row, longer, put, wipe, hit, backed } from './maker.js';
const clamp = (v, a = 0, b = 1) => v < a ? a : v > b ? b : v, luck = u => -Math.log(-Math.log(clamp(u, 1e-9, 1 - 1e-9))), at = (n, i) => n.s.find(q => q[0] === i), away = (n, i) => { n.s = n.s.filter(q => q[0] !== i); };
// Which pattern each half of a drop plays: in the first drop, the second and the third, four halves each
export const DROPS = [2, 3, 5, 6, 7], WAY = [[2, 3, 7, 5], [5, 6, 3, 7], [6, 7, 5, 3]];
// More for the styles from before: they had these two or three, and a song by the older rules still has
export const MORE = { roll: ['Liquid, rolling'], neuro: ['Neuro, broken'], jump: ['Jump up, skipping'], half: ['Dubstep, stepping'], step: ['Dubstep, stepping'], march: ['Procession'] };
// Beats that stand still where others would move a kick, and those where hardly anybody moves at all
export const FIRM = new Set(['four', 'core', 'techno']), SOLEMN = new Set(['march', 'ambient']);
// Hats that are half of the beat stay as they are written: nobody plays straight sixteenths over them, and no ride
const HATS = new Set(['garage', 'deep', 'trap', 'drill', 'ambient']);

// ---------------------------------------------------------------- one bar, said a little differently
// Where a kick may go and where a ghost of the snare may be. The first beat and the backbeat stay where they are, and so does a kick on every beat
const KICKS = [3, 6, 7, 9, 10, 11, 14, 2], GHOSTS = [3, 7, 9, 11, 14, 15, 6, 10];
const stir = (l, b, n, dice, firm) => {
  const B = b * 16, on = (lane, i) => at(l[lane], B + i), hard = i => [0, 1].some(k => (on(k, i)?.[2] ?? 0) > 80), four = firm || [0, 4, 8, 12].every(i => on(0, i)), any = (list, ...k) => list[Math.floor(dice(...k) * list.length)];
  for (let k = 0; k < n; k++) {
    const z = dice('op', k), kicks = l[0].s.filter(q => q[0] > B && q[0] < B + 16).map(q => q[0] - B); let done = false;
    if (!four && z < .30 && kicks.length) { const a = any(kicks, 'a', k), to = [a - 1, a + 1, a - 2, a + 2].filter(i => KICKS.includes(i) && !on(0, i) && !hard(i)); if (to.length) { away(l[0], B + a); put(l[0], B + any(to, 'to', k), hit(84)); done = true; } }          // a kick comes a little sooner or later
    else if (!four && z < .58) { const to = KICKS.filter(i => !hard(i) && ![i - 1, i, i + 1].some(q => on(0, q))); if (to.length) { put(l[0], B + any(to, 'to', k), hit(76)); done = true; } }                                                                     // there is one more
    if (!done && z < .84) { const to = GHOSTS.filter(i => !on(1, i) && !on(0, i)), had = l[1].s.filter(q => q[0] >= B && q[0] < B + 16 && q[2] < 50); if (had.length > 2) away(l[1], any(had, 'g', k)[0]); else if (to.length) put(l[1], B + any(to, 'to', k), hit(33)); done = true; }        // a ghost of the snare comes or goes
    if (!done) { const h = l[3].s.length ? l[3] : l[5], to = h.s.filter(q => q[0] >= B && q[0] < B + 16 && q[0] % 4); if (to.length) { const q = any(to, 'h', k); put(h, q[0], [2 + (dice('r', k) < .3), Math.max(44, q[2] - 12), 100, 0, 0, 2, 0]); } }                                               // the hat trips over itself
  }
};
// How the fourth bar turns round. The further down, the more drums it takes
const TURNS = [
  l => { put(l[1], 61, hit(38)); put(l[1], 63, hit(52)); },
  l => { for (const n of l) wipe(n, 62, 64); wipe(l[0], 60, 64); },                                                                                                                   // a hole before the one
  l => { wipe(l[0], 58, 64); put(l[0], 58, hit(88)); put(l[1], 62, hit(60)); put(l[1], 63, hit(74, 2)); },
  l => { wipe(l[0], 57, 64); for (const [i, v] of [[58, 62], [59, 70], [61, 76], [62, 84], [63, 92]]) put(l[6], i, hit(v)); },                                                         // down the toms
  l => { wipe(l[0], 56, 64); put(l[1], 60, hit(100, 1, 1)); put(l[1], 62, hit(74)); put(l[1], 63, hit(66, 2)); },
  l => { wipe(l[0], 56, 64); for (const [i, v] of [[56, 92], [58, 84], [59, 84], [61, 88], [62, 92], [63, 96]]) put(l[0], i, hit(v)); wipe(l[1], 61, 64); },                           // both feet
  l => { wipe(l[0], 56, 64); for (const i of [56, 58, 59, 61, 62]) put(l[1], i, hit(i === 56 ? 84 : 58 + (i - 56) * 5)); put(l[1], 63, hit(88, 3)); },
  l => { wipe(l[3], 56, 64); wipe(l[0], 58, 64); put(l[4], 58, hit(70)); for (const [i, r] of [[60, 3], [62, 3]]) put(l[1], i, hit(78 + (i - 60) * 6, r)); }];                          // in triplets
const FEET = [l => { wipe(l[0], 56, 64); put(l[1], 62, hit(58)); put(l[1], 63, hit(70, 2)); }, l => { wipe(l[0], 60, 64); wipe(l[4], 56, 64); }, l => { for (const i of [58, 59, 62, 63]) put(l[0], i, hit(84)); }, l => { for (const n of l) wipe(n, 60, 64); put(l[1], 60, hit(96, 1, 1)); }];          // where the kick is on every beat: it stops for a moment, or it runs
// What goes round in three bars: the rim (or whatever eighth sound a kit has), and an open hat
const RIMS = ['...g..g....g..g.|..g...g..g....g.|...g..g.g.....gg', '.......g..-.....|...-......g..g..|......g......-..', '..g....g..g.....|.....g....g...g.|..g....-......g.', '......-.........|..........-..g..|...g..-.......-.'], OPENS = ['..............-.|................|......-.........', '......-.........|..............-.|..........-.....', '................|..........-.....|..............-.'];
// What a groove has there itself goes round in three bars as well: a bar that is one before it again has its last hit somewhere else
const apart = (n, x) => { const had = [], s = []; for (let k = 0; k < 3; k++) { let b = n.s.filter(q => q[0] >= k * 16 && q[0] < k * 16 + 16).map(q => [q[0] - k * 16, ...q.slice(1)]); const say = () => b.map(q => q[0]).join(); for (const by of [x, 3 - x, 4]) if (had.includes(say()) && !b.some(q => q[0] === (b.at(-1)[0] ^ by))) b = b.length ? [...b.slice(0, -1), [b.at(-1)[0] ^ by, ...b.at(-1).slice(1)]] : [[by * 4 + 2, ...hit(40)]]; had.push(say()); s.push(...b.sort((p, q) => p[0] - q[0]).map(q => [q[0] + k * 16, ...q.slice(1)])); } return { ...n, len: 48, s }; };
const thirds = (l, dice, few) => { const pick = (L, k) => row(L[Math.floor(dice(k) * L.length)]); if (few || l[7].s.length) { if (!l[4].s.length) l[4] = pick(OPENS, 'open'); else if (!l[7].s.length) l[7] = pick(RIMS.slice(-1), 'rim'); else l[7] = apart(l[7], dice('x') < .5 ? 1 : 2); } else { l[7] = pick(RIMS, 'rim'); if (!l[4].s.length && dice('both') < .5) l[4] = pick(OPENS, 'open'); } };

// ---------------------------------------------------------------- all eight
export const letters = (st, song, names, style = STYLES.find(s => s[0] === st.style)?.[2]) => {
  const want = st.dials.drums, u = (...k) => roll('drums', st.salt.drums, ...k), pool = style ? [...style, ...(MORE[st.style] ?? [])] : (song >= 155 ? FAST : song >= 134 ? MIDDLE : SLOW), firm = FIRM.has(st.style), solemn = SOLEMN.has(st.style), slow = pool === SLOW || pool === MIDDLE;
  const pick = (tag, not, more = 0) => pool.filter(n => n !== not || pool.length === 1).map(n => [n, -Math.abs(BUSY[n] - clamp(want + more)) * 2.6 + luck(u(tag, n)) * .34]).reduce((a, b) => b[1] > a[1] ? b : a)[0], one = names?.[0] ?? pick('one'), two = names?.[1] ?? pick('two', one, .12), L = Array.from({ length: 8 }, rest);
  const over = (tag, line, soft = .3) => want > line + (u(tag) - .5) * soft, tops = l => { if (HATS.has(st.style)) return l; if (over('ride', .58) && !l[5].s.length) l[5] = longer([row('x.o.x.o.x.o.x.o.')])[0]; if (over('hats', .75) && l[3].s.length) l[3] = longer([row('-o-o-o-o-o-o-o-2')])[0]; return l; }, bare = !over('bare', .16, .16), base = n => backed(longer(groove(n)));
  const list = firm ? FEET : TURNS, order = list.map((_, i) => i).sort((a, b) => a + (u('turn', a) * 6) - b - (u('turn', b) * 6)), most = Math.min(list.length, 3 + Math.floor(want * 5.4)), turns = order.filter(i => i < most), turn = (l, k) => { if (!solemn) list[turns[k % turns.length]](l); return l; };          // no two patterns turn round in the same way, as long as there are enough ways
  const many = 1 + (want > .45 ? 1 : 0), move = (l, k, ...bars) => { if (!solemn) for (const [b, n] of bars) stir(l, b, n, (...q) => u('stir', k, b, ...q), firm); return l; }, round = (l, k) => { if (!solemn) thirds(l, (...q) => u('three', k, ...q), bare); return l; };
  L[0][3] = row(over('far', .5, .6) ? '..o-..o-..o-.?o-' : '..o...o-..o...o.'); L[0][7] = row('...o......-.....|...o......?...-.|......-.....o...'); L[0][5] = row(over('far2', .62, .6) ? 'o...............|........-.......' : ''); if (!L[0][5].s.length) L[0][5].len = 16;          // far away
  L[1][3] = row('..x...x...x...x.'); L[1][7] = row('...g..g...g..g..|...g..g..g...gg.|.g..g..g..g.g.gg'); if (u('soft') < .35 || slow) { L[1][0] = row('x...............'); L[1][0].s.forEach(q => { q[2] = 30; }); } L[1][2] = row('....-.......-...');          // gathering. The kick, the snare and everything low wait for the drop
  L[2] = round(turn(move(base(one), 2, [2, 1]), 0), 2);
  L[3] = round(turn(move(tops(base(one)), 3, [1, 1], [2, many]), 1), 3);
  { const a = base(one), b = tops(base(two)); L[7] = round(turn(move([a[0], a[1], a[2], b[3].s.length ? b[3] : a[3], b[4], b[5], a[6].s.length ? a[6] : b[6], a[7].s.length ? a[7] : b[7]], 7, [0, 1], [2, many]), 2), 7); }          // the kick and the snare of the one, everything above them from the other
  L[5] = round(turn(move(tops(base(two)), 5, [2, many]), 3), 5);
  L[6] = tops(base(two)); if (!L[6][5].s.length && !HATS.has(st.style)) L[6][5] = longer([row('x...x...x...x...')])[0]; L[6] = round(turn(move(L[6], 6, [1, 1], [2, many]), 4), 6);
  L[4] = base('Half-time'); L[4][0].s = L[4][0].s.filter(q => q[0] % 32 === 0); L[4][1].s = L[4][1].s.filter(q => q[0] % 16 === 8); if (!solemn) thirds(L[4], (...q) => u('three', 4, ...q), true);
  if (st.style === 'garage') { L[4] = base('Garage'); L[4][0].s = L[4][0].s.filter(q => q[0] % 16 === 0); }          // where the others go at half the speed, garage only leaves out a kick
  if (st.style === 'ambient') { L[0] = rest(); L[1] = rest(); L[1][0] = row('o...............'); L[4] = base('Heartbeat'); L[4][7] = rest()[7]; }          // a heart, and nothing that could be danced to
  if (st.style === 'march') { L[0] = rest(); L[0][6] = row('........o.......'); L[1] = rest(); L[1][6] = row('o.......o.......'); L[1][1] = row('........g...g.gg'); L[4] = base('Funeral march'); }          // nobody hurries at a funeral, and nobody brings a hi-hat
  return { letters: L, names: [one, two] };
};
