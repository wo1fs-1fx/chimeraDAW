// A song that Auto Song writes may go up for its last drop. Whatever comes in after that goes with the key it is in by then, and what comes in before it with the one most of it is in.
//   node tests/liftapp.mjs [path to the app's binary]
import { decks } from './decks.mjs';
const B = await decks('lift', process.argv[2] ?? 'dist/Chimera DAW.app/Contents/MacOS/Chimera DAW'), { s, D, C, crate, deck, set, put, check, done } = B;
try {
  const [one] = await B.records([[120, 'Glass House']]), own = async (title, root, last) => { const n = C().list.length, w = B.words(120, 9, title, q => { for (const z of q.song.sec) z.root = root; q.song.sec.at(-1).root = last; }); crate('make', { id: '', ...w, remix: 0, fresh: 1, state: '{"song":1}' }); await s.until(() => C().list.length > n, 8000); return C().list.at(-1); }; const up = await own('Paper Moth', 9, 1), flat = await own('Iron Orchard', 9, 9), all = up.beats, end = up.bits.at(-1)[1] * 4;
  check(up.pitch === 9 && flat.pitch === 9 && one.pitch === 9, 'a record is in the key that most of it is in', [one, up, flat].map(d => d.pitch).join(', ')); set({ kind: 5, hold: 0, keys: 1 });
  const from = async (id, at) => { await put(id, at); const was = deck().key[D.deck]; await B.mixed(one.id); return deck().key[D.deck] - was; };          // how far it is moved against the one before it
  { const a = await from(up.id, 4.02), b = await from(up.id, all - end + 4.02), c = await from(flat.id, all - end + 4.02); check(a === 0, 'left at its beginning, the next one stays in its own key', a); check(b === -1, 'left after it went up, the next one is moved until the two go together', b); check(c === 0, 'after one that stays where it is, it goes in the same key', c); }
  await done();
} catch (e) { await done(e); }
