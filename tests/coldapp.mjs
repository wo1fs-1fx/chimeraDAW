// A record that opens cold, on the two decks: a few bars of its drop, then its intro, and only then the drop it builds up to. “1 drop” means that one, wherever drops are counted: when the next record comes in, where this one comes in itself, along a way of its own, and in the places that set themselves.
//   node tests/coldapp.mjs [path to the app's binary]
import { wait } from './rig.mjs'; import { decks } from './decks.mjs';
const B = await decks('cold', process.argv[2] ?? 'dist/Chimera DAW.app/Contents/MacOS/Chimera DAW'), { s, C, D, check, done, set, crate } = B;
// The song with a click on every beat, with other parts: [name, bars, kind]
const parts = L => w => { w.song.sec = L.map(([name, bars, kind], i) => ({ ...w.song.sec[i % w.song.sec.length], id: 900 + i, name, bars, kind })); const len = new Map(w.song.sec.map(q => [q.id, q.bars * 4])); for (const t of w.song.tracks) { if (t.letter) t.letter = L.map((_, i) => t.letter[i % t.letter.length]); if (t.clips) { const c = t.clips.find(c => c.at === 0) ?? t.clips[0]; t.clips = c ? w.song.sec.map((q, i) => ({ ...c, id: 5000 + i, s: q.id, at: 0, len: len.get(q.id) })) : []; } } };
const COLD = [['COLD OPEN', 2, 2], ['INTRO', 1, 0], ['DROP', 2, 2], ['BREAK', 1, 3], ['DROP 2', 2, 2], ['OUTRO', 2, 0]], ONLY = [['COLD OPEN', 2, 2], ['INTRO', 2, 0], ['OUTRO', 4, 0]], PLAIN = [['INTRO', 2, 0], ['DROP', 4, 2], ['OUTRO', 2, 0]];
// Bars from the top of a record until the next one comes in by itself
const until = async id => { set({ auto: 0 }); await B.put(id); await wait(300); const k = s.msgs.length; await B.play(0); const t0 = s.f.start; set({ auto: 1 }); const m = await B.on(k, 30000); set({ auto: 0 }); await B.over(k); return m ? (m.from - t0) / 4 : -1; };
try {
  await B.records([[122, 'Glass House', parts(COLD)], [124, 'Iron Orchard', parts(ONLY)], [126, 'Paper Moth', parts(PLAIN)]]); const [, cold, only, plain] = C().list.map(d => d.id), of = id => C().list.find(d => d.id === id); check(of(cold).bits.map(b => b[0]).join() === COLD.map(l => l[0]).join(), 'a record that opens cold', of(cold).bits.map(b => b[0]).join(', ')); set({ kind: 5, bars: 2, hold: 0, keys: 0, spin: 0 });
  set({ after: 1 }); { const at = await until(cold); check(Math.abs(at - 5) < .05, '1 drop: it is on until the drop it builds up to is over, and not only for the taste of it', `the next one comes after ${at.toFixed(2)} bars. The cold open is over after 2, DROP after 5`); } set({ after: 2 }); { const at = await until(cold); check(Math.abs(at - 8) < .05, '2 drops: until the second one after that is over', `${at.toFixed(2)} bars, 8`); } set({ after: 1 }); { const at = await until(only); check(Math.abs(at - 2) < .05, 'where there is no other drop, the cold open is the one', `${at.toFixed(2)} bars, 2`); }
  // it comes in with its drop, like any other
  { await B.put(plain, 0); const k = s.msgs.length; crate('mix', { id: cold }); await B.over(k); const at = s.model.sec[s.f.cur]?.name, in_ = s.f.beat - s.f.start; check(at === 'DROP' && in_ < 2, 'cut in, it comes in with that drop, and doesn’t open cold in the middle of a set', `${at}, ${in_.toFixed(1)} beats in`); }
  // the places that set themselves. Eight for a song: 1 its top, 4 its drop, 5 where that is over, 7 the second one
  { await B.pressed(3); await wait(600); const h = of(cold).hot; check(h && h[3] === 12 && h[4] === 20 && h[6] === 24, 'and its pads know which drop is meant', JSON.stringify(h)); }
  // a way of its own: its intro plays twice
  { set({ auto: 0 }); await B.put(cold); await wait(300); s.send({ c: 'then', s: 1, v: [2, 0, 0, 0, 0, 0] }); await wait(300); crate('add'); await wait(300); await B.put(plain); const at = await until(cold); check(Math.abs(at - 6) < .05, 'on a way of its own it is counted the same', `${at.toFixed(2)} bars, 6`); }
  await done();
} catch (e) { await done(e); }
