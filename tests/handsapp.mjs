// While somebody records what they play, or writes a line with a knob in their hand, nothing that comes by itself takes the song away from under them: not the DJ page's mix, and not Endless. Once they are done, it does.
//   node tests/handsapp.mjs [path to the app's binary]
import { wait } from './rig.mjs'; process.env.CHIMERA_DAW_SPARE ??= '0'; const { decks } = await import('./decks.mjs');
const B = await decks('hands', process.argv[2] ?? 'dist/Chimera DAW.app/Contents/MacOS/Chimera DAW'), { s, C, crate, set, put, check, done } = B, E = () => s.msgs.findLast(m => m.t === 'endless'), take = () => s.msgs.findLast(m => m.t === 'take')?.on === true, disc = id => C().list.find(d => d.id === id);
// What is recorded here are notes: these songs have only tracks of sound, and R on one of those waits for an input
const keys = async () => { const at = () => s.model.heads.find(h => h.type === 3 && h.slot < 32)?.slot; if (at() === undefined) { s.send({ c: 'add', type: 3 }); await s.until(() => at() !== undefined, 3000); } s.send({ c: 'select', h: at() }); await wait(80); };
// Six beats before the song that is open is over it begins to play. f: what a hand does meanwhile. Says which record is on when it has gone round and is some beats into its beginning again, or as soon as another one has come
const round = async f => { const id = C().now, n = disc(id).beats; s.send({ c: 'run', on: 1, at: n - 7 }); await s.until(() => s.f.cur === s.model.sec.length - 1, 3000); await f(); const t = Date.now(); await s.until(() => C().now !== id || (s.f.cur === 0 && s.f.beat - s.f.start > 4), 15000); await wait(150); return [C().now === id, ((Date.now() - t) / 1000).toFixed(1) + ' s', id]; };
try {
  const [one] = await B.records([[128, 'Glass House']], 128); set({ kind: 5, after: 0, auto: 1 }); await s.until(() => C().set.auto, 3000); await put(one.id); await s.until(() => C().cue, 4000);
  { await keys(); const [stays, t] = await round(async () => { s.send({ c: 'take', on: 1 }); await s.until(take, 2000); }); check(stays && take(), 'while you record, the song goes round, and no other one is mixed in', t); s.send({ c: 'take', on: 0 }); await s.until(() => !take(), 2000); }
  { const [stays, t, was] = await round(async () => { }); check(!stays && C().now !== was, 'once you are done, the next one comes', t); await s.until(() => C().cue, 6000); }
  // a line that is being written: the knob is held, and lets go
  { const h = s.model.heads.find(q => q.slot < 20 && B.level(q.slot) >= 0), p = B.level(h.slot), hold = on => s.send({ c: 'hold', h: h.slot, dev: 0, p, on }); s.send({ c: 'write', on: 1 }); let moving = true; const turn = (async () => { while (moving) { s.send({ c: 'param', h: h.slot, p, v: -6 + Math.sin(Date.now() / 300) }); await wait(30); } })();
    const [stays, t] = await round(async () => { hold(1); }); check(stays, 'nor while a knob in your hand writes its line', t); hold(0); moving = false; await turn; const [on, u] = await round(async () => { }); check(!on, 'and let go of, though Write is still on, the next one comes', u); s.send({ c: 'write', on: 0 }); }
  // Endless says why it waits
  set({ auto: 0 }); await wait(200); crate('endless', { on: 1 }); await s.until(() => E()?.on, 4000); if (!s.model.run) s.send({ c: 'run', on: 1, at: 0 }); await wait(700); await keys(); const before = E().say; s.send({ c: 'take', on: 1 }); const said = await s.until(() => /You are recording/.test(E().say) && E().say, 7000); check(!/recording/.test(before) && said, 'Endless says that it waits for you', said || E().say); s.send({ c: 'take', on: 0 }); check(await s.until(() => !/You are recording/.test(E().say), 7000), 'and no longer when you are done', E().say); crate('endless', { on: 0 });
  await done();
} catch (e) { await done(e); }
