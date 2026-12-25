// MIDI files on the page: one that is let go over the window, the question how it is to lie in the song (only when that matters), and a pattern that is dragged out of the window and goes on as a
// file. host/midi.mm reads them, lays them and writes them.
import './lab.js'; import { M, send, on, MAW, TRACK } from './net.js'; import { U, V } from './kit.js'; import { P, dropped } from './panels.js'; import { VIEW, SHOW } from './views.js'; import { def } from './acts.js'; import { TR, L26, pats, picked, choose, spotAt } from './tracks.js'; import { pin } from './open.js'; import { BN, ALL, hand } from './bounce.js'; import { before as askFirst } from './missing.js'; import * as bar from './bar.js'; import * as pane from './pane.js';
const FILE = /\.(midi?|smf|kar|rmi)$/i, DRUMS = 1, SILENT = new Set([6, 7, 9, TRACK, 15]), app = !/^(0|)$/.test(new URLSearchParams(location.search).get('app') ?? '');
export const plays = h => !!h && h.slot < 32 && !SILENT.has(h.type); const bars = n => `${n} bar${n === 1 ? '' : 's'}`, now = () => Math.max(0, M.f?.cur ?? 0), ask = o => send({ c: 'midi', do: 'lay', part: -1, h: -1, ...o });

// ================================================================ in
// Which track and which part of the song it was let go over. In the lower part of the window it is for the track that is being edited
const where = (x, y) => {
  if (VIEW.now === 'edit') return { h: VIEW.only ?? M.sel, s: now() }; if (VIEW.now !== 'tracks') return { s: now(), ...(VIEW.now === 'board' ? {} : { ask: 1 }) }; const top = bar.H, low = V.h - bar.FOOT, H = low - top;
  if (SHOW.pane && y >= low - pane.height(H)) return { s: now(), ...(SHOW.pane === 'editor' && plays(M.heads.get(M.sel)) ? { h: M.sel } : {}) }; const p = spotAt(x, y); return !p ? { s: now() } : { s: p.s < 0 ? now() : p.s, ...(plays(p.h) ? { h: p.h.slot } : {}), ...(p.end ? { end: 1 } : {}), ...(p.h?.regs && p.s >= 0 ? { p: p.p } : {}) };
};
const before = dropped.first; dropped.first = (x, y, many, plain) => {          // before anybody else is asked, except whoever lays pictures over the visuals
  const l = plain?.filter(f => FILE.test(f.name)) ?? [], rest = l.length < (plain?.length ?? 0); if (!l.length || VIEW.pop || (rest && (VIEW.now === 'dj' || VIEW.now === 'remix'))) return before?.(x, y, many, plain) ?? false;
  send({ c: 'midi', do: 'read', dropped: 1, x: Math.round(x), y: Math.round(y), ...where(x, y) }); return !rest || (before?.(x, y, many, plain) ?? false); };
// Eight bars or less go where they were let go, and nobody is asked. A long file can be several things: a song of its own, or something that goes along with this one
on('midi', m => {
  const s = M.sec[m.s] ? m.s : now(), t = m.h >= 0 && plays(M.heads.get(m.h)) ? M.heads.get(m.h) : null, spot = t?.regs && m.p >= 0 ? `Bar ${m.p / 4 + 1}` : '', at = spot || (M.sec[s]?.name ?? ''),          /* on a track that has regions of its own it can begin with any bar */ x = m.x ?? Math.round(V.w / 2 - 150), y = m.y ?? 140, long = m.bars > 8, go = o => ask({ id: m.id, s, ...(spot ? { p: m.p } : {}), ...o }), kit = t && (t.type === DRUMS || t.type === MAW);
  const said = p => [`“${p ? p.n : m.n}”: ${[...(p ? [`${p.k} note${p.k === 1 ? '' : 's'}`] : m.parts.length > 1 ? [`${m.parts.length} instruments`] : []), bars(m.bars), ...(p || !m.bpm ? [] : [`${m.bpm} BPM`]), ...(p?.drums || (!p && m.parts.every(q => q.drums)) ? [] : [m.key])].join(', ')}`, () => { }, false, 'why'];
  const song = ['Open It as a New Song', () => go({ how: 'song' })], first = (o, own) => [`Only Its First 8 Bars, ${spot ? 'at' : 'in'} ${at}`, () => go({ how: 'here', ...o })];
  const how = (part = -1, p = null) => {     // which instrument it is, is known
    const o = { part, ...(t ? { h: t.slot } : {}) }; if (!long && !m.ask) return go({ how: m.end ? 'end' : 'here', ...o }); if (!long) return P.list(x, y, [said(p), song, null, [`Lay It in ${at}`, () => go({ how: 'here', ...o })], ['Add It at the End', () => go({ how: 'end', ...o })]]);
    P.list(x, y, [said(p), ...(t ? [] : [song, null]), ...(m.end ? [] : [[t ? `Lay It Along ${t.name}, from ${at} On` : `Lay It Along This Song, from ${at} On`, () => go({ how: 'along', ...o })]]), [t ? `Lay It on ${t.name}, After the Last Section` : 'Add It at the End', () => go({ how: 'end', ...o })], first(o), ...(t ? [null, ['On a Track of Its Own Instead', () => go({ how: m.end ? 'end' : 'along', part })], song] : [])]); };
  if (!t) return how(); const fit = m.parts.map((p, i) => [p, i]).filter(([p]) => p.drums === kit), one = m.parts.length === 1 ? 0 : fit.length === 1 ? fit[0][1] : -1; if (one >= 0) return how(one, m.parts[one]);          // the drums of a file go on the drums, and its only melody on what plays melodies
  P.list(x, y, [[`Which of these is for ${t.name}?`, () => { }, false, 'why'], ...m.parts.slice(0, 99).map((p, i) => [`${p.n}, ${p.k} note${p.k === 1 ? '' : 's'}`, () => how(i, p)]), ...(m.parts.length > 99 ? [[`And ${m.parts.length - 99} more`, () => { }, false, 'why']] : []), null, ['All of Them, on Tracks of Their Own', () => go({ how: long ? 'along' : m.end ? 'end' : 'here' })], ...(long ? [song] : [])]);
});
on('midied', m => {
  if (m.dropped) { U.down = false; U.active = U.drag = null; return; }          /* the Mac had the pointer until now, and the page never hears that the button has come up */ if (m.drag) return;
  if (m.full) return P.toast(m.text, true, ['New Track', () => ask({ id: m.id, part: m.part, how: m.how, s: m.s })], 12000);
  if (m.path) return P.toast(`“${m.name}” is in Music/Chimera DAW. ${m.text}`, false, ['Show It', () => send({ c: 'reveal', path: m.path })]); if (!m.laid) return;
  const h = M.heads.get(m.h), z = M.sec[m.s]; if (h) { choose(m.h); TR.show = m.h; TR.sel.clear(); TR.pat.clear(); if (m.ids?.length) { TR.sel = new Set(m.ids); pin(h, m.l); } else if (m.l >= 0 && z) { TR.pat.add(`${m.h}:${z.id}`); pin(h, m.l, z, `${m.h}:${z.id}`); } } P.toast(m.text, false, m.song ? undefined : ['Undo', () => send({ c: 'undo' })], m.text.length > 90 ? 14000 : undefined); });

// ================================================================ out
const write = o => send({ c: 'midi', do: 'write', ...o }), lays = l => l.filter(([, c]) => c.l >= 0).map(([t, c]) => [t.slot, -1, c.id]);          /* regions of notes, on a track that has some of its own */
def('midiIn', 'Import MIDI File…', ['Alt+Cmd+I'], () => send({ c: 'midi', do: 'open', ask: 1, s: now() }), { tip: 'It becomes patterns, or a song of its own. Dropping it on the window does the same' });
def('midiOut', 'Export Selection as MIDI File', ['Alt+Cmd+E'], () => { const l = [...pats().filter(p => p.l >= 0 && plays(p.h)).map(p => [p.h.slot, p.i]), ...lays(picked())]; write(l.length ? { what: 'regions', list: l } : { what: 'song' }); }, { tip: 'The patterns that are selected on the tracks, note for note as they play. With nothing selected it is the whole song' });
def('midiSong', 'Export Song as MIDI File', null, () => write({ what: 'song' }), { tip: 'Every note that is played, with the tempo, the key and the sections as markers' });
// Everything another DAW needs to go on with this song, in a folder (host/formats.mm)
def('forDaw', 'Export for Another DAW', null, () => BN.p !== null ? hand() : askFirst(ALL, 'Export for Another DAW', 'Export Anyway', hand), { tip: 'For Logic, Ableton Live and others: a folder with every track from bar 1, a MIDI file with the tempo, the key and the sections, and a page that says how to open them' });
on('handed', m => P.toast(`“${m.name}” is in Music/Chimera DAW: ${m.n === 1 ? 'the track' : `${m.n} tracks`} from bar 1, a MIDI file, and a page that says how to open them`, false, ['Show It', () => send({ c: 'reveal', path: m.path })], 9000));
// A pattern, or regions of notes, dragged over the edge of the window go on as a file: into another program, or onto the desktop (host/main.mm, Out)
export const tick = () => { const A = TR.act, own = A?.k === 'lays' && A.list.every(([, c]) => c.l >= 0); if (!(A?.k === 'pat' || own) || !U.down || !app || (U.x > -8 && U.y > -8 && U.x < V.w + 8 && U.y < V.h + 8)) return; TR.act = null; send({ c: 'midi', do: 'drag', ...(own ? { what: 'regions', list: lays(A.list) } : { what: 'pattern', h: A.h, l: A.l, s: A.from }) }); };
