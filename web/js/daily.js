// What is done with regions every day besides moving and trimming them: lock one, turn it up, move what is in it, take everything that follows, bring it to the playhead, give it a name. The edits
// themselves are in locks.js, so that they can be tried without a window. It works the same for regions of sound and of notes.
import { M, line as layout } from './net.js'; import * as K from './clips.js'; import * as Q from './locks.js';
import { g, C, U, V, clamp, rr, icon } from './kit.js'; import { T } from './viz.js'; import { P } from './panels.js'; import { VIEW, FOCUS } from './views.js'; import { pin } from './open.js'; import { def, item, show } from './acts.js'; import { here } from './bar.js';
import { TR, PAGE, commit, edit, choose, picked, pats, newId, beatsText, kit } from './tracks.js'; import { nameOf, stuck } from './laypage.js'; import * as MARQ from './marquee.js';
const chosen = () => picked().map(([, c]) => c), free = c => !c.lk, called = c => { for (const h of M.heads.values()) if (h.clips?.some(q => q.id === c.id)) return c.l >= 0 ? nameOf(h, c) : c.n; return c.n; };

// ---------------------------------------------------------------- locked regions
// An edit of what is chosen (edit, in tracks.js) takes only those that aren't locked. And whatever is written goes through commit, which asks here: a locked region stays as it is, and what was laid over it makes room
const TOLD = { text: '', el: null }, shutText = l => l.length === 1 ? `${called(l[0])} is locked, so it stays as it is` : `${l.length} regions are locked, so they stay as they are`;
export const tell = l => { const s = shutText(l), ids = new Set(l.map(c => c.id)); if (TOLD.text === s && TOLD.el?.isConnected) return;          /* it still says so: a drag and a key that is held ask many times a second */ P.toast(s, false, ['Unlock', () => lock(ids, false)]); TOLD.text = s; TOLD.el = document.querySelector('#toasts > :last-child'); };
export const guard = sets => { const r = Q.hold(sets, h => M.heads.get(h)?.clips ?? [], layout(), M.bpm, newId); if (r.stuck.length) tell(r.stuck); return r.sets; };
// on: locked, or not. It is an edit like any other, so Undo takes it back
export const lock = (ids, on) => { const sets = []; for (const h of M.heads.values()) if (h.clips?.some(c => ids.has(c.id) && !!c.lk !== on)) sets.push([h.slot, h.clips.map(c => { if (!ids.has(c.id)) return c; return on ? { ...c, lk: 1 } : Q.freed(c); })]); if (sets.length) commit(sets); };
// What a drag takes along: the locked ones only when it copies them
export const taken = (list, copy) => copy ? list : list.filter(q => free(q[1])); export const SHUT = 'Locked. With Option you drag a copy of it';
export const openIds = h => Q.loose(h.clips, TR.sel), locked = () => { const l = chosen().filter(c => c.lk); if (l.length) tell(l); };
// The chosen regions something can be done with; if every one of them is locked it says so
export const unlocked = l => { const f = l.filter(free); if (l.length && !f.length) tell(l); return f; };
// The padlock on it, and what the hand is told. d: where the region lies (drawClip)
export const seal = (c, d, y, h) => {
  if (!c.lk) return; if (U.hot === 'c' + c.id && !TR.act) { if (TR.tool === 'point') U.cursor = 'default'; U.tip = `${called(c)} is locked: it stays as it is. Option-drag it for a copy, ${show('Shift+Cmd+L')} unlocks it`; }
  const [x0, w, hd] = d, l = Math.max(x0, PAGE.gx), r = Math.min(x0 + w, PAGE.gx + PAGE.gw), s = 15; if (r - l < s + 6 || h - hd < s + 2) return; const x = r - s - 4, q = y + h - s - 3; rr(x, q, s, s, 4); g.fillStyle = 'rgba(8,5,5,.72)'; g.fill(); icon('lock', x + s / 2, q + s / 2, 11, C.bone);
};
// In the inspector: a tick for it, and the other rows can be read and not turned
export const shut = (id, c, o) => !c?.lk || id === 'lk' || id === 'luse' ? o : { ...(o.tick === undefined ? { show: o.show } : { tick: o.tick, note: o.note, set: () => tell(chosen().filter(q => q.lk)) }), off: true, tip: 'It is locked, so it stays as it is' };
export const lockRow = (R, c) => R('lk', 'Locked', { tick: !!c.lk, tip: `It stays as it is: nothing moves it, cuts it, changes it or takes it away  ${show('Shift+Cmd+L')}`, set: v => lock(TR.sel, v) });

// ---------------------------------------------------------------- where a dragged region sticks
// To the lines of the grid. Or it keeps the distance it has from them: one that was pulled a little ahead of the beat is as far ahead of the beat it goes to
export const stick = (from, d) => Math.max(0, TR.rel ? from + PAGE.snap(d) : PAGE.snap(from + d)); export const relative = () => ['Regions Keep Their Distance From the Grid', () => { TR.rel = !TR.rel; }, !!TR.rel];

// ---------------------------------------------------------------- two tools: Gain, and Slip
// A press takes the region, and everything that is chosen with it; the drag is one step, however long it takes. was: how each of them was, so that they all go up or along by the same
let turn = 0; export const hand = (t, c, body) => {
  const k = TR.tool; if (k === 'mq') return true;          /* the marquee lies over everything (marquee.js) */ if (k !== 'gain' && k !== 'slip') return false; const up = k === 'gain'; if (body.press) { choose(t.slot); FOCUS.now = 'tracks'; if (!TR.sel.has(c.id)) { if (!U.shift) { TR.sel.clear(); TR.pat.clear(); } TR.sel.add(c.id); } if (c.l >= 0) pin(t, c.l); TR.look = true; TR.act = { k, id: c.id, v: 0, d: 0, went: 0, as: `=${k}${++turn}`, was: new Map(picked().map(([, q]) => [q.id, q])) }; }
  if (body.dbl && up) { TR.act = null; edit(z => ({ ...z, g: 0 })); } if (body.hot && !TR.act) { U.cursor = up ? 'ns-resize' : 'ew-resize'; U.tip = up ? `${called(c)}: ${level(c)}. Drag up or down, with Shift in small steps. Double-click: as it was made` : `Drag sideways: what is in ${called(c)} moves, and the region stays where it is`; } return true;
};
const level = c => c.l >= 0 ? `${c.g > 0 ? '+' : ''}${Math.round(c.g)} % velocity` : `${c.g > 0 ? '+' : ''}${c.g.toFixed(1)} dB`, louder = (c, px, fine) => c.l >= 0 ? clamp(c.g + Math.round(px * .5), -99, 100) : clamp(Math.round((c.g + (fine ? Math.round(px * 1.2) / 10 : Math.round(px * .24) / 2)) * 10) / 10, -36, 18);
export const goes = () => {
  const A = TR.act; if (A?.k !== 'gain' && A?.k !== 'slip') return; const up = A.k === 'gain', fine = U.shift; U.cursor = up ? 'ns-resize' : 'ew-resize'; if (!U.down) return; A.v += (up ? -U.dy : U.dx) * (fine ? .1 : 1); if (U.moved < 3) return; const d = up ? A.v + (fine ? 1e6 : 0) : PAGE.snap(A.v / TR.ppb);
  if (d !== A.d) { A.d = d; edit(z => { const w = A.was.get(z.id); if (!w) return z; if (up) return { ...z, g: louder(w, A.v, fine) }; const [n, went] = Q.slide(w, d, M.bpm, kit.secs(w)); if (z.id === A.id) A.went = went; return { ...n, id: z.id }; }, A.as, true); }
  const c = picked().find(([, c]) => c.id === A.id)?.[1]; if (!c) return; if (c.lk) return PAGE.label(U.x, U.y - 18, 'Locked'); const w = A.went; PAGE.label(U.x, U.y - 18, up ? level(c) : Math.abs(w) > 1e-6 ? `${beatsText(Math.abs(w))} ${w > 0 ? 'later' : 'earlier'}` : A.d ? 'There is no more of the sound on that side' : 'Drag sideways');
};
export const TOOLS2 = [['gain', 'Gain', 'vel', 'Drag a region up or down: louder or softer'], ['slip', 'Slip', 'slip', 'Drag sideways: what is in a region moves, the region stays'], MARQ.TOOL];

// ---------------------------------------------------------------- the commands
const some = () => TR.sel.size > 0, D = (id, name, keys, f, o = {}) => { [f, o] = MARQ.takes(id, f, o); def(id, name, keys, () => { PAGE.fresh(); f(); }, { when: () => VIEW.now === 'tracks', ...o }); }, needs = { off: () => !some(), why: () => stuck() };
const step = () => { const q = K.GRIDS[TR.grid][1]; return q < 0 ? K.smart(TR.ppb) : q || 1 / 16; }; for (const [k, s] of [['Left', -1], ['Right', 1]]) D('fine' + k, `Nudge ${k} by a Tenth of the Grid`, ['Alt+Cmd+' + k], () => PAGE.nudge(s * step() / 10), needs);
// Everything from the first chosen region on, or from the playhead on when nothing is chosen. one: only on the tracks that have something chosen
const begins = () => { const L = PAGE.L; return Math.min(1e9, ...chosen().map(c => K.start(c, L) ?? 1e9), ...pats().map(p => L[p.i].a)); };
const follow = one => {
  const L = PAGE.L, a = begins(), p = a < 1e8 ? a : here(), lies = h => h.type === 10 || h.regs, on = new Set([...picked().map(([h]) => h), ...pats().map(p => p.h)]); if (!on.size && M.heads.has(M.sel)) on.add(M.heads.get(M.sel)); const hs = one ? [...on] : [...M.heads.values()];
  const sel = hs.flatMap(h => lies(h) ? Q.after(h.clips, p, L).map(c => c.id) : []), pat = hs.filter(h => !lies(h) && h.type !== T.OMEN && h.type !== T.NERVE).flatMap(h => M.sec.filter((s, i) => s.letter[h.slot] >= 0 && L[i].a >= p - 1e-6).map(s => PAGE.key(h.slot, s.id))); if (!sel.length && !pat.length) return P.toast('No region begins after this place'); TR.sel = new Set(sel); TR.pat = new Set(pat);
};
D('after', 'Select All Following', ['Shift+F'], () => follow(false), { tip: 'Every region from the first chosen one on, or from the playhead on' }); D('afterOne', 'Select All Following on the Same Track', ['Ctrl+Shift+F'], () => follow(true));
// While it plays the playhead is never quite where you meant it, so then it is the nearest line of the grid
D('toHere', 'Move to the Playhead', [';'], () => { const L = PAGE.L, l = unlocked(chosen()); if (!l.length) return; const p = M.run ? K.snap(here(), step()) : here(), to = new Map(Q.begin(l, p, L).map(c => [c.id, c])); edit(c => to.get(c.id) ?? c); }, needs);
D('loopFar', 'Loop to the Next Region or the End', [], () => PAGE.loopFar(), { ...needs, tip: 'It goes round until another region begins on its track, or until the song is over' });
const looped = () => chosen().some(c => c.lp > 0); D('turns', 'Turn Loops Into Regions', [], () => edit(c => c.lp > 0 ? K.cutAt(c, Q.rounds(c), PAGE.L, M.bpm, newId) : c), { off: () => !looped(), tip: 'Every time it goes round is a region of its own then' });
D('lockRegion', () => some() && chosen().every(c => c.lk) ? 'Unlock' : 'Lock', ['Shift+Cmd+L'], () => { const l = chosen(), on = !l.every(c => c.lk); lock(new Set(l.map(c => c.id)), on); }, { ...needs, tip: 'A locked region stays as it is, until you unlock it' });
// A name for it. Without one a sound is called like its file, and notes like their track
D('nameRegion', 'Rename Region…', ['Alt+N'], () => { const [h, c] = picked().find(([h]) => h.slot === M.sel) ?? picked()[0], ids = new Set(unlocked(chosen()).map(c => c.id)), { X, gx, gw, top, rows, L } = PAGE; if (!ids.size) return; const r = rows.find(r => r.h === h), a = K.start(c, L); P.ask(clamp(a === null ? gx : X(a), gx, gx + gw - 190), clamp(r ? top - TR.y + r.y : top, top, V.h - 60), 190, 25, called(c), v => edit(q => ids.has(q.id) ? { ...q, n: Q.short(v, 80) } : q)); }, needs);
// What the menu of a region has besides, put in before the last thing in it, which takes the region away. That menu is long already, so the rest is only in the Edit menu
export const more = l => [...l.slice(0, -1), ...(looped() ? [item('turns')] : []), item('nameRegion'), item('lockRegion'), null, l[l.length - 1]];

// ---------------------------------------------------------------- an edge pulled with Option
// The whole region gets that length, and what is in it plays as much faster or slower. The label says how fast: 100 % is as it is in its file
export const pulled = A => { const c = A.c, a = K.start(c, PAGE.L), left = A.k === 'left', p = PAGE.snap(PAGE.B(U.x) - A.p + (left ? a : a + c.len)); return Q.stretch(c, left ? a + c.len - p : p - a, left, PAGE.L, M.bpm); };
export const pace = c => `${beatsText(c.len)}, speed ${Math.round(K.perBeat(c, M.bpm) * M.bpm / .6)} %`;
