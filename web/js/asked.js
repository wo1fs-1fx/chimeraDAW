// Endless has its songs written to order (wish.js): in a key that goes with whatever is on, and at the pace of their style. Their dice know nothing of that. So when Auto Song writes something in such a song again, a dial, a section or its
// shape, it has to be told: the song stays in the key it is in, and its tempo counts as given, until somebody throws the dice for another one. All of it can be read off the song itself, so it holds for the ones 0.13 wrote as well.
import * as Q from './maker.js'; import * as Z from './score.js';
const orders = new Map();          // by the number of a song: what its dice have to be given along, or null

// maker: what the song that is there was made from, as the app keeps it. sec: its sections, and hand: somebody has changed them, so they say nothing of how it was written. song: the number of the one that is to be written now
export const asked = (env, maker, sec, bpm, hand, song) => {
  let x = null; if (!hand) try { x = Q.tidy(JSON.parse(maker || 'null')); } catch { }
  if (x?.from === 'own' && !orders.has(x.song)) { const was = Z.compose(env, x, bpm).sec, a = was[0], b = sec[0]; if (was.length === sec.length && was.every((q, i) => q.id === sec[i].id)) orders.set(x.song, was.every((q, i) => q.root === sec[i].root && q.scale === sec[i].scale) ? null : { ...(a.root === b.root ? {} : { key: { root: b.root, minor: true } }), ...(a.scale === b.scale ? {} : { scale: b.scale }) }); }
  return orders.get(song) ?? null;
};
// x: such a song as it was just opened, going at bpm. If that is the pace of its style, Auto Song gave it, and another style may bring its own
export const given = (x, bpm) => { if (!x.gave && x.from === 'own' && Q.newer(x) && Math.abs(bpm - Q.paceOf(x)) < .05) x.gave = { bpm: Q.paceOf(x), swing: Q.SWING[x.style] ?? .5 }; return x; };
