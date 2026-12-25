// Questions that hold for every song, whatever has been done to it. Undo everything, and the song is the one it was, in its file, to the last number; redo everything, and it is the one it became; save it and open it, and nothing has changed; and a
// second window, which has only heard what the app told it on the way, shows what the song is. For tests/workday.mjs
import fs from 'node:fs'; import path from 'node:path'; import { wait } from './rig.mjs';
// Two songs next to each other: every place where they differ, as [where, here, there]. Lists of things that have a number (tracks, sections, regions) are compared by it, and their order by itself. skip: what doesn't count
const KEY = v => Array.isArray(v) && v.length && v.every(x => x && typeof x === 'object' && !Array.isArray(x) && ('slot' in x || 'id' in x)) ? 'slot' in v[0] ? 'slot' : 'id' : '';
export const odd = (a, b, skip = () => false, at = '', out = []) => {
  if (out.length > 200 || skip(at) || a === b) return out; const A = a && typeof a === 'object', B = b && typeof b === 'object'; if (!A || !B || Array.isArray(a) !== Array.isArray(b)) { if (!(typeof a === 'number' && typeof b === 'number' && (Object.is(a, b) || Math.fround(a) === Math.fround(b)))) out.push([at, a, b]); return out; }          /* the app keeps some numbers with half as many digits as it says them */
  if (Array.isArray(a)) { const k = KEY(a) || KEY(b); if (k && (KEY(a) || !a.length) && (KEY(b) || !b.length)) { const p = new Map(a.map(x => [x[k], x])), q = new Map(b.map(x => [x[k], x])); if (p.size === a.length && q.size === b.length) { if (k !== 'slot' && a.map(x => x[k]).join() !== b.map(x => x[k]).join()) out.push([at + ' order', a.map(x => x[k]).join(), b.map(x => x[k]).join()]); for (const i of new Set([...p.keys(), ...q.keys()])) odd(p.get(i), q.get(i), skip, `${at}[${i}]`, out); return out; } }
    if (a.length !== b.length) out.push([at + ' length', a.length, b.length]); for (let i = 0; i < Math.max(a.length, b.length); i++) odd(a[i], b[i], skip, `${at}[${i}]`, out); return out; }
  for (const k of new Set([...Object.keys(a), ...Object.keys(b)])) odd(a[k], b[k], skip, at ? `${at}.${k}` : k, out); return out;
};
export const say = (l, n = 4) => l.slice(0, n).map(([w, a, b]) => `${w}: ${short(a)} / ${short(b)}`).join('  |  ') + (l.length > n ? `  (${l.length} places)` : ''), short = v => v === undefined ? 'nothing' : (JSON.stringify(v) ?? String(v)).slice(0, 90);
// What is no step of Undo, and stays as it is now: the name of the song and what goes with its file, what is muted, soloed and switched off, where things lie on the Board, the cycle, how Launch waits, how the window is laid out, the remixes there have been
export const STAYS = /^(title|as|named|quant|follow|cyc|c0|c1|ui|vis|takes|life|path|unsaved|record|laid|thrown|truly|parts\.m)$|^heads\[\d+\]\.(mute|solo|off|x|y)$/;

// A second window: the page's own copy of the song (web/js/net.js), kept up to date by nothing but what the app says on the way. Another one is made from the whole song at the end, and the two have to be the same
const page = async (port, n) => {
  const nothing = () => {}; globalThis.window ??= { addEventListener: nothing }; globalThis.document ??= { addEventListener: nothing, getElementById: () => ({}), hidden: true }; globalThis.location = { host: `127.0.0.1:${port}`, search: '?k=t' };
  const Plain = globalThis.WebSocket; let w = null; if (port) globalThis.WebSocket = class extends Plain { constructor(u) { super(u, { headers: { origin: `http://${globalThis.location.host}` } }); w = this; } }; const N = await import(`../web/js/net.js?window=${n}`); if (port) N.connect(); globalThis.WebSocket = Plain; return { M: N.M, apply: N.apply, on: N.on, get w() { return w; } };
};
export const window2 = async port => {
  const a = await page(port, 1), b = await page(0, 2); let asked = 0; a.on('history', () => { asked++; }); for (const p of [a, b]) p.on('parts', m => { p.M.parts = m; }); for (let i = 0; i < 500 && !a.M.ready; i++) await wait(10);
  const sync = async () => { const n = asked; a.w.send(JSON.stringify({ c: 'history' })); for (let i = 0; i < 20000 && asked === n; i++) await wait(1); if (asked === n) throw new Error('the second window hears nothing'); };
  const seen = M => ({ ...Object.fromEntries(['title', 'bpm', 'swing', 'quant', 'follow', 'cyc', 'c0', 'c1', 'nodes', 'nodesOn', 'fresh', 'maker', 'vis', 'bare', 'way', 'dice', 'body', 'remix', 'sec', 'undo', 'redo', 'markers', 'run', 'click', 'take', 'write', 'hush'].map(k => [k, M[k]])), parts: M.parts?.v, heads: [...M.heads.values()].map(h => ({ ...h, rides: h.rides ?? [], bus: h.bus ?? [0, 0] })).sort((p, q) => p.slot - q.slot) });
  // What it shows and what the song is, given as the app says it when it is asked for all of it
  return { M: a.M, sync, wrong: whole => { b.apply({ ...structuredClone(whole), t: 'model' }); return odd(JSON.parse(JSON.stringify(seen(a.M))), JSON.parse(JSON.stringify(seen(b.M)))); } };
};

// Every device gets a new number when a song is opened. So they are counted from the first one on their track, and whatever turns them along with them
export const numbered = f => { const o = structuredClone(f); for (const h of o.heads) { const at = new Map((h.rack ?? []).map((d, i) => [d.id, i + 1])), to = v => v ? at.get(v) ?? `nobody ${v}` : v; for (const d of h.rack ?? []) d.id = at.get(d.id); for (const k of h.cables ?? []) if (k.length > 3) k[3] = to(k[3]); for (const r of h.rides ?? []) r[0] = to(r[0]); } return o; };

export const day = async (R, s) => {
  const { home } = R, D = {};
  // Everything that was asked for before this has been done, and everybody has been told
  D.sync = async (q = s) => { const n = q.msgs.length; q.send({ c: 'history' }); const t = Date.now(); while (Date.now() - t < 20000) { for (let i = n; i < q.msgs.length; i++) if (q.msgs[i].t === 'history') return q.msgs[i]; await wait(1); } throw new Error('no answer within twenty seconds'); };
  D.whole = async () => { const n = s.models; s.send({ c: 'whole' }); if (!await s.until(() => s.models > n, 20000)) throw new Error('no song within twenty seconds'); return s.model; };
  // The song as its file has it. It is written where it lies
  D.file = async () => { const n = s.msgs.length; s.send({ c: 'save' }); const m = await s.until(() => s.msgs.slice(n).find(m => m.t === 'saved' || (m.t === 'toast' && /save/i.test(m.text) && !/^Saved/.test(m.text))), 20000); if (m?.t !== 'saved') throw new Error(`it doesn't save: ${m?.text}`); return JSON.parse(fs.readFileSync(D.path, 'utf8')); };
  D.open = async (song, name = song.title) => { D.path = path.join(home, `${name}.chimeradaw`); fs.writeFileSync(D.path, JSON.stringify(song)); fs.writeFileSync(R.says, D.path); const n = s.models, d = s.model.doc; s.send({ c: 'open' }); if (!await s.until(() => s.models > n && s.model.doc !== d, 20000)) throw new Error('it doesn\'t open'); await D.sync(); };
  return D;
};

// What in a song points to something that isn't there: a region of a section that has gone, a track that plays into nothing, a line for a device nobody has, and two things with one number
export const loose = m => {
  const o = [], S = new Set(m.sec.map(z => z.id)), H = new Map(m.heads.map(h => [h.slot, h])), D = new Map(m.devices.map(d => [d.type, d])), T = new Map(m.types.map(t => [t.type, t])), clips = new Set(), devs = new Set(), twice = (set, id, what) => { if (set.has(id)) o.push(`${what} ${id} is there twice`); set.add(id); }; if (S.size !== m.sec.length) o.push('two sections with one number');
  for (const h of m.heads) { const of = `${h.slot} ${h.name}`; for (const c of h.clips ?? []) { twice(clips, c.id, 'region'); if (!S.has(c.s)) o.push(`region ${c.id} of ${of} lies in section ${c.s}, which isn't there`); if (!(c.len > 0) || !Number.isFinite(c.at + c.off + c.g + c.p) || c.at < 0) o.push(`region ${c.id} of ${of}: ${JSON.stringify(c).slice(0, 90)}`); if (c.l >= 0 && c.l >= h.letters.length) o.push(`region ${c.id} of ${of} plays pattern ${c.l} of ${h.letters.length}`); if (h.type === 10 !== !(c.l >= 0)) o.push(`region ${c.id} of ${of} is of the wrong kind`); }
    for (const d of h.rack ?? []) { twice(devs, d.id, 'device'); D.get(d.type)?.spec.forEach((q, i) => { if (q.unit === 'track' && d.par[i] > -.5 && !H.has(Math.round(d.par[i]))) o.push(`device ${d.id} of ${of} listens to track ${d.par[i]}`); }); } const has = new Set((h.rack ?? []).map(d => d.id)), n = (h.spec ?? T.get(h.type)?.spec ?? []).length;
    for (const k of h.cables) if (k[3] ? !has.has(k[3]) : k[1] >= n) o.push(`a cable of ${of} to ${k[3] ? `device ${k[3]}` : `knob ${k[1]}`}`); for (const r of h.rides ?? []) { if (r[0] && !has.has(r[0])) o.push(`a line of ${of} for device ${r[0]}`); /* a point in a section that is gone waits there unseen: its number is never given again (host/model.h, tag) */ } if (h.out >= 0 && H.get(h.out)?.type !== 15) o.push(`${of} plays into ${h.out}`); if (h.heed && h.heed[0] >= 0 && !H.has(h.heed[0])) o.push(`${of} dips under ${h.heed[0]}`); }
  for (const z of m.sec) { z.letter.forEach((l, i) => { if (l >= 0 && !H.has(i)) o.push(`section ${z.name} has pattern ${l} for track ${i}, which isn't there`); }); if (z.next && (z.next[1] === 5 && !S.has(z.next[2]) || z.next[4] === 5 && !S.has(z.next[5]))) o.push(`section ${z.name} goes on to ${z.next}`); } return o;          /* a marker of a section that has gone waits, too */
};
