// What a frozen track has to know about the song around it, in the real app without a window or a sound. Three things that sounded wrong once, each beside a track that plays itself: the risers of OMEN where the song doesn't go straight on, a device that listens to a track
// which is muted, and the end of a song whose sections have tempos of their own. What can be asked of the engine alone is in tests/ice.cpp, tests/tapestry.cpp and tests/allatonce.cpp.
//   node tests/frozenapp.mjs [path to the app's binary] [1 risers, 2 who listens to whom, 3 the end of the song; all of them without a number]
import path from 'node:path'; import { rig, read, rms, db, diff, wait, sec, none } from './rig.mjs';
const { check, done, bounce, open, s, head, clip, song } = await rig('frozen', process.argv[2] ?? 'dist/Chimera DAW.app/Contents/MacOS/Chimera DAW'), only = +(process.argv[3] ?? 0), part = async (n, f) => { if (!only || only === n) await f(); };
const now = k => { const m = s.msgs.filter(m => m.t === 'model' || (m.t === 'head' && m.head?.slot === k)).pop(); return m.t === 'head' ? m.head : m.heads.find(h => h.slot === k); }, dev = (title, id, o = {}) => { const d = s.model.devices.find(d => d.title === title); return { type: d.type, id, on: true, st: '0', pre: '', par: d.spec.map(x => o[x.key] ?? x.def) }; };
const freeze = async k => { const n = s.msgs.length; s.send({ c: 'freeze', list: [k] }); await s.until(() => s.msgs.slice(n).find(m => m.t === 'freeze' && !m.list.length && !m.wait.length), 60000); await wait(250); }, thaw = async k => { s.send({ c: 'freeze', list: [k], on: 0 }); await wait(400); };
try {
  await part(1, async () => {
    // OMEN rises to the next section and strikes when that comes. Frozen it has all of this in it, as the line of the song goes; so where the song goes otherwise it has to play itself. How loud its strip is says a window 60 times a second
    let log = null; s.w.addEventListener('message', e => { if (typeof e.data === 'string' || !log) return; const v = new DataView(e.data); let l = 0; for (let i = 0, p = 808, n = v.getInt32(76, true); i < n; i++, p += 280) if (v.getUint8(p) === 0) l = v.getFloat32(p + 24, true); log.push([v.getFloat64(8, true), l]); });
    const RISER = 1, IMPACT = 8, make = (more, a = {}, b = {}) => song('Glass House', [sec('ONE', 1, { 0: 0 }, 2, { omen: RISER | IMPACT, ...a }), sec('TWO', 2, { 0: 0 }, 2, { omen: RISER | IMPACT, ...b })], [head(0, 6, 'OMEN', { level: 0, length: 4 })], { bpm: 240, ...more }), twice = { next: [2, 0, 0, 0, 0, 0] };
    const beats = async n => { s.send({ c: 'run', on: 0 }); await wait(900); log = []; s.send({ c: 'run', on: 1, at: 0 }); await wait((n + 1) / 4 * 1000); const l = log; log = null; const t0 = l.find((x, i) => i && x[0] > l[0][0] + .01)?.[0] ?? 0, o = Array(n).fill(-60); for (const [b, x] of l) { const k = Math.floor(b - t0 + 1e-6); if (k >= 0 && k < n) o[k] = Math.max(o[k], db(x)); } return o; };          // the loudest moment of every beat
    for (const [name, q, n] of [['held in its section', make({ follow: false }), 8], ['on a way that plays every section twice', make({ way: [true, 7] }, twice, twice), 16], ['in a cycle that begins inside a riser', make({ cyc: true, c0: 6, c1: 8 }), 13], ['in a cycle that ends inside one', make({ cyc: true, c0: 0, c1: 6 }, { omen: RISER }), 12]]) {
      await open(s, q); const a = await beats(n); await freeze(0); const b = await beats(n); let off = 0; a.forEach((x, i) => { const near = [a[i - 1] ?? x, x, a[i + 1] ?? x]; if (b[i] > Math.max(...near) + 9 || b[i] < Math.min(...near) - 9) off = Math.max(off, Math.abs(b[i] - x)); });          // a beat of the windows begins now and then a moment early
      check(now(0).ice === 1 && off < 9, `${name}: a frozen OMEN rises and strikes where the one that plays itself does`, `${off.toFixed(0)} dB apart at most${now(0).ice === 1 ? '' : ', and it is not frozen'}`);
    }
  });
  await part(2, async () => {
    // A bass that goes down whenever the kick is struck. Nobody hears a kick that is muted, and nobody goes down for it: a frozen bass has to notice
    const kit = none(); kit[0][0].s = [0, 4, 8, 12].map(i => [i, 1, 100, 100, 0, 0, 4, 0]); const loop = (id, uid) => clip(id, uid, 0, 4, 'test bass 174', { lp: 4 });
    await open(s, song('Paper Moth', [sec('ONE', 1, { 2: 0 }, 1), sec('TWO', 2, { 2: 0 }, 1)], [head(1, 10, 'BASS', { level: -8 }, { clips: [loop(7, 1), loop(8, 2)], rack: [dev('ANVIL', 1, { threshold: -45, ratio: 8, source: 2, key: 2 })] }), head(2, 1, 'KIT', { level: -8 }, { letters: kit, out: 5 }), head(5, 15, 'DRUMS', {})]));
    const bass = async () => read(path.join((await bounce(s, { what: 'song', end: 'cut', bits: 32, tracks: 2 })).path, 'BASS.wav')), plain = await bass();
    for (const [name, c, h, on] of [['muted', 'mute', 2, 1], ['switched off', 'power', 2, 0], ['in a group that is muted', 'mute', 5, 1]]) {
      const turn = async x => { s.send({ c, h, on: x }); await wait(500); }; await turn(on); const a = await bass(); await turn(1 - on); await freeze(1); const was = now(1).ice === 1; await turn(on); const b = await bass(); await turn(1 - on); await thaw(1);
      const d = db(rms(diff(a.L, b.L))) - db(rms(a.L)), more = db(rms(a.L)) - db(rms(plain.L)); check(was && more > 12 && d < -90, `the kick it listens to is ${name}: a frozen bass comes up like the one that plays itself`, `${d.toFixed(0)} dB apart, and ${more.toFixed(0)} dB louder than with the kick`);
    }
  });
  await part(3, async () => {
    // Where the sections have tempos of their own, a song ends a few frames beside where one reckons it to (engine/till.h). A file that goes on over that end has the first kick of the song in its tail, and a frozen track that is stopped before it loses its own
    const kit = none(), lead = none(); kit[0][0].s = [[0, 1, 100, 100, 0, 0, 2, 0]]; lead[0][0].s = [[12, 1, 100, 100, 0, 3, 4, 0]];
    for (const [bpm, ...v] of [[200, 1, .9, .6], [180, 1, .5, 1.111111], [160, 1.25, 1, 1.125]]) {
      await open(s, song('Night Shift', v.map((x, i) => sec(['ONE', 'TWO', 'THREE'][i], i + 1, { 0: 0, 1: 0 }, 1, { tempo: [x, x, 0] })), [head(0, 1, 'KIT', { space: 0, echo: 0 }, { letters: kit }), head(1, 3, 'LEAD', { level: -12, space: 0, echo: 0 }, { letters: lead, rack: [dev('CATACOMB', 1, { mix: 1, size: 1 })] })], { bpm }));
      const end = Math.round(v.reduce((t, x) => t + 240 / (bpm * x), 0) * 48000), alone = async h => { s.send({ c: 'solo', h, on: 1 }); await wait(120); const w = read((await bounce(s, { what: 'song', end: 'ring', bits: 32 })).path); s.send({ c: 'solo', h, on: 0 }); await wait(120); return w; };
      const kick = db(rms((await alone(0)).L, end + 100, end + 2400)), a = await alone(1); await freeze(1); const b = await alone(1), [x, y] = [a, b].map(w => db(rms(w.L, end + 100, end + 9600))), name = `${bpm} times ${v.map(x => +x.toFixed(2)).join(', ')}`;
      check(kick < -50, `${name}: the first kick of the song is not in the tail`, `${kick.toFixed(0)} dB`); check(now(1).ice === 1 && Math.abs(x - y) < 1, `${name}: a frozen track rings out like the one that plays itself`, `${y.toFixed(0)} dB, and ${x.toFixed(0)}`);
    }
  });
} catch (e) { done(e); } done();
