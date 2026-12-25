// Endless and the decks that are played by hand, together in the real app, without a window or a sound. In two places nothing but this notices when one of them has forgotten the other:
// a mix by parts has to go on by itself while Endless is on (host/booth.mm, boothTick), and a place that is set on one of Endless' own records keeps that record (host/cues.mm, hotTo)
//   node tests/togetherapp.mjs [path to the app's binary]
import fs from 'node:fs'; import path from 'node:path'; import { wait } from './rig.mjs'; import { decks } from './decks.mjs';
const B = await decks('together', process.argv[2] ?? 'dist/Chimera DAW.app/Contents/MacOS/Chimera DAW'), { s, C, D, crate, put, check, done, home, at, p, shut, again } = B, night = () => s.msgs.findLast(m => m.t === 'endless');
try {
  await B.records([[170, 'Glass House'], [172, 'Iron Orchard']], 168); await B.pressed(3); const [one, two] = C().list; await put(one.id, 16); crate('endless', { on: 1 }); await s.until(() => night()?.on, 3000);
  if (!night()?.on) console.log('Endless isn’t in this app, so there is nothing to check'); else {
    // ---- this voice over that music, and then nobody touches anything any more
    { crate('cue', { id: two.id }); await s.until(() => C().cue === two.id, 5000); crate('whose', { set: 23, side: 1 - D.deck }); const both = await s.until(() => D.gs === 5, 15000), t = Date.now(), per = 240 / D.bpm[D.deck]; await s.until(() => D.gs === 0, 45000); const n = (Date.now() - t) / 1000 / per; check(both && D.gs === 0 && n > 15 && n < 19, 'two share the parts: after sixteen bars it goes on by itself', D.gs ? `after ${n.toFixed(0)} bars they still do` : `${n.toFixed(1)} bars`); check(C().now === two.id, 'with the one that came in'); }
    // ---- a place on one of its own: that record is yours from now on. If the crate can't take it, that is said, and the music plays on
    { crate('endless', { on: 0 }); await wait(1500); const id = C().list.find(d => d.id !== C().now && d.id !== C().cue).id, own = path.join(home, 'Endless'); await shut(p); fs.mkdirSync(own, { recursive: true }); for (const f of fs.readdirSync(at)) if (f.startsWith(id)) fs.renameSync(path.join(at, f), path.join(own, f));
      const z = await again(), d = () => z.C()?.list.find(q => q.id === id), hot = i => z.t.send({ c: 'crate', do: 'hot', id, i, at: 4 * i }); let end = null; z.q.on('exit', (c, how) => end = how ?? c); await z.t.until(d, 10000); const was = d()?.own; fs.chmodSync(at, 0o555);
      try { hot(6); await z.t.until(() => end !== null || d().hot[6] === 24, 4000); await wait(500); } finally { fs.chmodSync(at, 0o755); } check(was && end === null && d().hot[6] === 24, 'one of its own that the crate can’t take gets its place, and the app goes on', end === null ? '' : `it is gone: ${end}`);
      if (end === null) { check(z.t.msgs.some(m => m.t === 'toast' && /into your crate/.test(m.text)), 'and says why'); hot(7); await z.t.until(() => d().hot[7] === 28 && !d().own, 4000); check(!d().own && d().hot[6] === 24 && fs.existsSync(path.join(at, id + '.chimeradaw')) && !fs.existsSync(path.join(own, id + '.chimeradaw')), 'as soon as it can, the record is in your crate, with its places'); await shut(z.q); } }
  }
} catch (e) { await done(e); }
await done();
