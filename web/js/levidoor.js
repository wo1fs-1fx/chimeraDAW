// What LEVIATHAN's page needs to know from the rest of the app: the list of all its values, the shapes of its tables, its patches, and what the engine tells about it while it plays. The page itself is levi.js, its parts are levimod.js; both only ask here (DOOR).
import { M, block, send, today, onDeep, on, setStep } from './net.js'; import * as X from './levitext.js'; import { DOOR, faceOf, hear } from './levimod.js'; import { T, VIZ, strip, letterOf, ownRate } from './viz.js'; import { g, rgba, SK } from './kit.js'; import { inkOf } from './strip.js'; import { edited } from './open.js'; import { P } from './panels.js'; import { SHOW } from './views.js'; import { BOOK } from './levibook.js';

const NONE = Object.freeze([]), AT = new Map(); let shapes = null, asked = false, groups = NONE;
// Once, with the first song: the list, and the shapes of the tables, sixteen places of 128 points for each
export const learn = d => { if (!d?.lists || X.L.ready) return; X.learn(d.lists); groups = d.tables; let n = 0; for (const [, l] of groups) for (const t of l) AT.set(t, n++); };
onDeep(learn); const ask = () => { if (asked) return; asked = true; const key = new URLSearchParams(location.search).get('k') ?? ''; fetch(`/waves?k=${encodeURIComponent(key)}`).then(r => r.ok ? r.arrayBuffer() : null).then(b => { if (b) shapes = Array.from({ length: b.byteLength / 2048 }, (_, i) => new Int8Array(b, i * 2048, 2048)); }).catch(() => { }); };
// And those of your own (host/waves.h): their names come with the song and whenever something has changed in the folder, the picture of each only when somebody looks at it. Of one that nobody has here there is none
let own = NONE, all = NONE; const pics = new Map(), HEX = n => Array.from(new TextEncoder().encode(n), b => b.toString(16).padStart(2, '0')).join(''), known = new Set();
on('waves', m => { own = m.of; all = NONE; pics.clear(); known.clear(); for (const [, l] of own) for (const n of l) known.add(n); });
const picture = n => { const had = pics.get(n); if (had !== undefined) return had; pics.set(n, null); if (!known.has(n)) return null; const key = new URLSearchParams(location.search).get('k') ?? ''; fetch(`/waves/${HEX(n)}?k=${encodeURIComponent(key)}`).then(r => r.ok ? r.arrayBuffer() : null).then(b => { if (b?.byteLength === 2048 && known.has(n)) pics.set(n, new Int8Array(b)); }).catch(() => { }); return null; };
DOOR.table = n => { if (!AT.has(n)) return picture(n); ask(); return shapes?.[AT.get(n)] ?? null; }; DOOR.tables = () => own.length ? all === NONE && groups !== NONE ? all = [...own, ...groups] : all === NONE ? own : all : groups;
DOOR.yours = n => known.has(n); DOOR.missing = n => !AT.has(n) && !known.has(n);

// Its patches: ours (levibook.js) by group, one after the other with the arrows. Which one a track has, it says by its name
const named = new Map(BOOK.map(b => [b.n, b])), whole = b => b.full ??= X.write(X.from(b.l)); export const wear = (h, b) => { h = today(h); send({ c: 'patch', do: 'put', h: h.slot, name: b.n, d: made(b, faceOf(h)) }); };
// Keep This While Browsing: the blocks whose bit is set in keep stay in s as they are in was, with their tables, their curves and every row that goes onto them
export const stays = (s, was, keep) => { const kept = id => (keep >>> X.L.values[id].area & 1) === 1; for (let i = X.L.first; i < X.L.ids; i++) if (X.L.values[i] && kept(i)) s.v[i] = was.v[i]; for (let o = 0; o < 2; o++) if (keep >>> o & 1) s.table[o] = was.table[o]; for (let i = 0; i < 4; i++) if (keep >>> 10 + i & 1) s.lfo[i] = X.copyCurve(was.lfo[i]); s.rows = [...s.rows.filter(r => !kept(r.dst)), ...was.rows.filter(r => kept(r.dst)).map(r => ({ ...r }))].slice(0, X.L.rows); return s; };
export const made = (b, f = null) => { const s = f !== null && f.keep ? stays(X.from(b.l), f.s, f.keep) : X.from(b.l), t = M.types.get(T.LEVIATHAN); return { type: T.LEVIATHAN, par: t.spec.map((q, i) => i >= X.L.first && i < X.L.deep ? s.v[i] : q.key === 'level' ? b.up ?? -6 : q.def), deep: X.write(s, false), rack: [], sound: b.n }; };
DOOR.patch = h => { const b = named.get(h.sound); return b ? (b.is ??= { n: b.n, group: b.g, line: whole(b) }) : null; };
DOOR.step = (h, by) => { const l = BOOK, i = l.findIndex(b => b.n === h.sound); wear(h, l[(i + by + l.length + (i < 0 && by < 0 ? 1 : 0)) % l.length]); };
DOOR.book = (h, x, y) => { const g = new Map(); for (const b of BOOK) (g.get(b.g) ?? g.set(b.g, []).get(b.g)).push([b.n, () => wear(h, b), b.n === h.sound]); P.groups(x, y, [...g]); };
DOOR.save = () => window.__act('savePatch'); DOOR.show = (h, tab) => { SHOW.sub[T.LEVIATHAN] = tab; }; DOOR.rack = h => h.rack ?? NONE; DOOR.addDevice = () => window.__act('rackAdd');

// On its box, and wherever else a track shows what it does: the table of its first wave, one place behind the other, and in front of them the one that is heard right now, brighter the louder it is
const DEEP = 8, trace = (t, p, x, y, w, amp, fine) => { const k = p * 15, j = Math.min(14, k | 0) * 128, f = k - j / 128; g.beginPath(); for (let i = 0; i <= 128; i += fine) { const n = i & 127, v = (t[j + n] * (1 - f) + t[j + 128 + n] * f) / 127; g[i ? 'lineTo' : 'moveTo'](x + w * i / 128, y - v * amp); } };
VIZ[T.LEVIATHAN] = (h, q, x, y, w, ht, big) => {
  const f = X.L.ready ? faceOf(h) : null, b = f && f.s.v[X.id('a.on')] < .5 && f.s.v[X.id('b.on')] > .5 ? 1 : 0, t = f ? DOOR.table(X.tableOf(f.s, b)) : null; if (!t) return strip(h, q, x, y, w, ht, big);
  const S = !SK.plain, ink = S ? '#ff3a28' : inkOf(h), dx = w * .15, W = w - 28 - dx, amp = ht * .19, X0 = x + 14, y0 = y + ht - amp - 11, dy = ht - 2 * amp - 22, now = Math.min(1, Math.max(0, q.aux[b ? 6 : 2])); let loud = 0; for (let i = 0; i < 8; i++) loud = Math.max(loud, f.light[i]); const a = 6 + Math.min(10, loud * 10 | 0); g.lineJoin = 'round';
  if (ht < 70) { trace(t, now, x + 10, y + ht / 2, w - 20, ht * .36, 1); g.strokeStyle = rgba(ink, a / 16); g.lineWidth = 1.6; g.stroke(); return; }          // too low for a row of them
  for (let j = DEEP - 1; j >= 0; j--) { const p = j / (DEEP - 1), xx = X0 + dx * p, yy = y0 - dy * p; trace(t, p, xx, yy, W, amp, 2); g.strokeStyle = rgba(ink, p < .34 ? .34 : p < .67 ? .25 : .17); g.lineWidth = 1; g.stroke(); g.lineTo(xx + W, yy + amp); g.lineTo(xx, yy + amp); g.closePath(); g.fillStyle = S ? 'rgba(9,2,2,.4)' : 'rgba(20,23,26,.45)'; g.fill(); }
  const xx = X0 + dx * now, yy = y0 - dy * now; trace(t, now, xx, yy, W, amp, 1); if (S) { g.strokeStyle = rgba(ink, .25); g.lineWidth = 6; g.stroke(); } g.strokeStyle = rgba(S ? '#ffb09a' : ink, a / 16); g.lineWidth = 2; g.stroke(); };

// The notes of the bar that plays (or of the pattern that is open, while none does), and how fast the first LFO goes in each of them: for the lane on the page Motion. One object, filled anew whenever it is asked
const LANE = { n: 0, at: new Float64Array(17), len: new Float64Array(17), rate: new Int8Array(17), step: new Uint16Array(17), beats: 4, now: -1, l: 0 };
DOOR.notes = h => {
  const q = M.f?.heads[h.slot], on = q && M.run ? letterOf(h, q) : null, l = on ? h.letters.indexOf(on) : edited(h), n = (on ?? h.letters[l])?.[0]; if (!n || l < 0) return null; const bars = Math.max(1, Math.ceil(n.len / 16)), b = on ? (M.beat - q.origin) / 4 : 0, first = ((Math.floor(b) % bars + bars) % bars) * 16; LANE.l = l; LANE.n = 0; LANE.now = on ? (b - Math.floor(b)) * 4 : -1;
  for (let i = first - 1; i >= 0; i--) { const s = n.s[i]; if (!s) continue; const left = Math.min(4, (i - first) / 4 + s[5] / 16); if (left > .1) { LANE.n = 1; LANE.at[0] = 0; LANE.len[0] = left; LANE.rate[0] = ownRate(s); LANE.step[0] = i; } break; }          // one that began in a bar before and is still held
  for (let i = first; i < first + 16 && i < n.len; i++) { const s = n.s[i]; if (!s) continue; const k = LANE.n++; LANE.at[k] = (i - first) / 4; LANE.len[k] = Math.min(4 - LANE.at[k], Math.max(.12, s[5] / 16)); LANE.rate[k] = ownRate(s); LANE.step[k] = i; if (k) LANE.len[k - 1] = Math.min(LANE.len[k - 1], LANE.at[k] - LANE.at[k - 1]); } return LANE; };
// at: a note of the lane to come back to (DOOR.note). The bar goes on while somebody chooses, and the lane shows other notes then
DOOR.note = k => ({ l: LANE.l, i: LANE.step[k] }); DOOR.noteRate = (h, at) => { const s = today(h).letters?.[at.l]?.[0].s[at.i]; return s ? ownRate(s) : -1; };
DOOR.rate = (h, k, r, name, at = null) => { h = today(h); const i = at ? at.i : LANE.step[k], l = at ? at.l : LANE.l, s = h.letters[l]?.[0].s[i]; if (!s) return; if (r > 14) return P.toast(`A note can’t bring ${X.L.length[r].label} along. The knob can`); const to = [...s]; to[6] = to[6] & ~60 | r + 1 << 2; setStep(h, l, 0, i, to, +name.split('.')[1] + 9e5); };

// 88 bytes for each of them that is on the song (host/deep.mm)
block('LEVI', (v, p, len) => { for (let o = 0; o + 88 <= len; o += 88) { const h = M.heads.get(v.getUint8(p + o)); if (h?.type === T.LEVIATHAN && X.L.ready) hear(faceOf(h), v, p + o, M.sec[M.f?.cur ?? 0]?.root ?? 5); } });
