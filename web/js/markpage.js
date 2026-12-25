// Markers on the Tracks page: a row under the arrangement that is only there when the song has one, the list to go to one from, and the commands. What is done with them is in marks.js.
import { M, send, line as layout } from './net.js'; import * as K from './clips.js'; import * as Q from './marks.js'; import { short } from './locks.js';
import { g, C, U, V, SK, clamp, text, rr, box, area, line, chip, pic, clipTo, hull, rgba } from './kit.js'; import { P } from './panels.js'; import { VIEW } from './views.js'; import { brief } from './words.js'; import { def, item, tip, show } from './acts.js'; import { BAR, jump, here, place as place4 } from './bar.js';
import { TR, PAGE, cycle, picked, pats } from './tracks.js';
const MH = 20, KEPT = { list: null, rev: -1, doc: -1, v: [] }; export const markH = () => M.markers.length ? MH : 0;          // how high the row is
const onLine = () => { if (KEPT.list !== M.markers || KEPT.rev !== M.rev || KEPT.doc !== M.doc) Object.assign(KEPT, { list: M.markers, rev: M.rev, doc: M.doc, v: Q.placed(M.markers, layout()) }); return KEPT.v; };          // in order, worked out once for as long as nothing of the song changes
const set = list => { if (list === M.markers) return; M.markers = list; M.rev++; send({ c: 'markers', list }); };

// ---------------------------------------------------------------- going to one
// While it plays it goes there the way it goes to a section, on the next bar or whenever that is set to, so the music doesn't trip. A second click takes that back
const waits = p => M.run && M.f.jump >= 0 && !!BAR.goal && Math.abs(BAR.goal.p - p) < 1e-4,          /* no goal: another window has sent it somewhere */ off = () => { send({ c: 'jump', s: -1 }); BAR.goal = null; };
export const goMark = p => { if (!M.run) return jump(p, true); if (waits(p)) return off(); const r = K.sectionAt(p, layout()); send({ c: 'jump', s: r.i, off: p - r.a }); BAR.goal = { p, t: V.t }; };
const NONE = () => P.toast(`This song has no markers yet. ${show("Alt+'")} puts one at the playhead`, false, ['New Marker', () => fresh()]);
const hop = d => { if (!onLine().length) return NONE(); const wait = M.run && M.f.jump >= 0 && !!BAR.goal, p = wait ? BAR.goal.p : here(), q = d > 0 ? Q.next(M.markers, layout(), p) : Q.last(M.markers, layout(), p, M.run && !wait ? 2 : 0); if (q) goMark(q[0]); else if (d < 0) goMark(0); else P.toast('There is no marker after this place'); };
// The list: every marker with its place, and a word about those that can't be seen
const list = (x, y) => { const v = onLine(), p = here(), now = Q.under(M.markers, layout(), p)?.[1].id, lost = M.markers.length - v.length; if (!v.length && !lost) return NONE(); P.list(x, y, [...v.map(([b, m]) => [m.name, () => goMark(b), m.id === now, false, place4(b)]), ...(lost ? [null, [`${lost} more, in a section that is too short for now or left out`, () => { }, false, 'why']] : [])]); };

// ---------------------------------------------------------------- making and changing them
const nameIt = m => { const p = K.start(M.markers.find(q => q.id === m.id) ?? m, layout()); if (p === null) return; const { X, gx, gw, top } = PAGE; P.ask(clamp(X(p) + 2, gx, gx + gw - 170), top - MH - 3, 170, 25, m.name, v => set(Q.rename(M.markers, m.id, short(v, 60, 160)))); };
// Where the mouse is: with the name ready to be typed
const newHere = p => { const r = Q.add(M.markers, clamp(PAGE.snap(p), 0, layout().total - 1 / 16), layout()); set(r.list); requestAnimationFrame(() => nameIt(r.m)); };
// At the playhead, and while it plays on the nearest bar: nobody hits a key to the thousandth
const fresh = () => { const L = layout(), p = M.run ? clamp(Math.round(here() / 4) * 4, 0, L.total - 4) : here(), r = Q.add(M.markers, p, L); if (r.had) return P.toast(`${r.m.name} is there already`); set(r.list); if (VIEW.now !== 'tracks') P.toast(`${r.m.name} at ${place4(p)}`); };
const forThem = () => { const L = layout(), at = [...picked().map(([t, c]) => [K.start(c, L), c.n || t.name]), ...pats().map(p => [L[p.i].a, p.s.name])].filter(q => q[0] !== null).sort((a, b) => a[0] - b[0]); if (!at.length) return P.toast('Select a region first'); let l = M.markers, n = 0; for (const [p, name] of at) { const r = Q.add(l, p, L, short(name, 60, 160)); if (!r.had) n++; l = r.list; } set(l); if (!n) P.toast('There is a marker at each of them already'); };
const menu = (b, q) => { const L = layout(), v = onLine(), to = q && (Q.next(M.markers, L, q[0])?.[0] ?? L.total); return [...(q ? [['Go There', () => goMark(q[0])], ['Rename…', () => nameIt(q[1])], ['Move to the Playhead', () => set(Q.move(M.markers, q[1].id, M.run ? clamp(Math.round(here() / 4) * 4, 0, L.total - 4) : here(), L))], [to === L.total ? 'Cycle From Here to the End' : 'Cycle From Here to the Next Marker', () => cycle(true, q[0], to)], null] : []), ['New Marker Here', () => newHere(b)], ...(q ? [null, ['Delete', () => set(Q.drop(M.markers, q[1].id))]] : []), ...(v.length > 1 || !q && v.length ? [['Delete All Markers', () => set([])]] : [])]; };
// A right-click on the ruler, where nothing else would say that there are markers
export const rulerMenu = b => [['New Marker Here', () => newHere(b)], item('marker'), item('markList'), null, item('markPrev'), item('markNext'), null, item('cycle')];

// ---------------------------------------------------------------- the row
export const markLane = (x, y) => {
  const { L, X, B, gx, gw, snap } = PAGE, hw = gx - x, A = TR.act?.k === 'mark' ? TR.act : null; if (!M.markers.length) { if (A) TR.act = null; return; }
  hull(x, y, hw, MH, .25, { bottom: .3 }); line(x, y + MH - .5, gx, y + MH - .5, '#000'); line(gx - .5, y, gx - .5, y + MH, '#000'); if (chip('mklist', gx - 93, y + 1, 64, MH - 3, 'Markers ▾', { size: 10.5, bare: true, tip: tip('markList') }).click) list(gx - 93, y + MH); if (pic('mknew', gx - 28, y + 1, 20, MH - 3, 'plus', { s: 12, tip: tip('marker') }).click) fresh();
  g.fillStyle = '#0c0807'; g.fillRect(gx, y, gw, MH); const un = clipTo(gx, y, gw, MH), bg = area('mkbg', gx, y, gw, MH, 'default'); if (bg.right) P.list(U.x, U.y, menu(B(U.x))); if (bg.dbl) newHere(B(U.x)); if (bg.hot) U.tip = 'Double-click for a marker here';
  if (A && U.moved > 8) { A.now = clamp(snap(A.at + B(U.x) - A.p), 0, L.total - 1 / 16); A.list = Q.move(M.markers, A.id, A.now, L); U.cursor = 'grabbing'; } const v = A?.list ? Q.placed(A.list, L) : onLine(), px = here();
  for (let i = 0; i < v.length; i++) {
    const [p, m] = v[i], x0 = X(p), x1 = X(v[i + 1]?.[0] ?? L.total); if (x0 > gx + gw || x1 < gx) continue; const l = Math.max(x0, gx), w = Math.min(x1, gx + gw) - l, a = area('mk' + m.id, l, y, w, MH, 'pointer'), now = px >= p - 1e-6 && px < (v[i + 1]?.[0] ?? 1e9) - 1e-6, wait = waits(p), held = A?.list && A.id === m.id;
    box(x0 + 1, y + 2, x1 - x0 - 2, MH - 5, SK.plain ? 4 : 2, held ? '#5a4a42' : now ? SK.plain ? '#3a2f2b' : '#3b0f0a' : a.hot ? SK.plain ? '#2c2320' : '#2a0a07' : SK.plain ? '#1f1816' : '#190605'); g.fillStyle = wait ? C.amber : now || held ? C.bone : '#8f847e'; rr(x0 + 1, y + 2, 2.5, MH - 5, 1); g.fill();
    const room = w - 14; if (room > 12) text(brief(m.name, room, 10.5), l + 9, y + MH / 2 - .5, 10.5, wait ? C.amber : now || held ? '#f3e8e0' : '#b9ada6', { w: 600 });
    if (a.press) TR.act = { k: 'mark', id: m.id, at: p, p: B(U.x) }; if (a.click && A?.id === m.id) goMark(p); if (a.dbl) { TR.act = null; if (M.run) off(); nameIt(m); } if (a.right) P.list(U.x, U.y, menu(B(U.x), v[i])); if (a.hot && !A) U.tip = `${m.name}, at ${place4(p)}. Click to go there, drag to move it, double-click to rename it, right-click for the rest`;
  } un(); line(gx, y + MH - .5, gx + gw, y + MH - .5, '#0b0807');
  if (A?.list) { const q = X(A.now); if (q >= gx && q <= gx + gw) line(q, y + MH, q, V.h, rgba(C.bone, .4), 1); PAGE.label(U.x, y - 12, place4(A.now)); } if (A && (U.up || !U.down)) { if (A.list) set(A.list); TR.act = null; }
};

// The keys are Logic's
def('marker', 'New Marker at the Playhead', ["Alt+'"], fresh, { once: true, tip: 'While it plays, on the nearest bar. Double-click it to give it a name' }); def('markRegions', 'Markers for the Selected Regions', ["Alt+Cmd+'"], forThem, { when: () => VIEW.now === 'tracks', once: true, tip: 'One at the start of each, with its name' });
def('markPrev', 'Go to the Marker Before', ['Alt+Cmd+,'], () => hop(-1)); def('markNext', 'Go to the Next Marker', ['Alt+Cmd+.'], () => hop(1)); def('markList', 'Go to a Marker…', [], () => { const on = VIEW.now === 'tracks' && M.markers.length; list(on ? PAGE.gx - 93 : V.w / 2 - 90, on ? PAGE.top : 90); }, { tip: 'All of them, with their places' });
