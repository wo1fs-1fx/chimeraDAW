// A track from a newer Chimera DAW, of a kind this one doesn't know (host/newer.mm). It keeps its place and says in words what it is. It can be chosen, moved, renamed, copied, given a color, hidden and deleted. It has no knobs, no notes and no meter here, for nobody knows what they would be.
// To the rest of the page it is a group with nothing in it: whoever draws a group asks for `newer` first, and what is drawn then is drawn here.
import { M, send, later } from './net.js'; import { C, U, g, text, box, area, SK, GR, rr, icon, plate, plateAt, width, push, pop } from './kit.js'; import { para, lines } from './words.js'; import { item } from './acts.js'; import { P } from './panels.js'; import { inkOf } from './strip.js'; import { pick, isChosen } from './groups.js';
export const COMES = 'Comes from a newer Chimera DAW', STAYS = 'It is silent here, and stays in the song as it is', TIP = h => `${h.name} comes from a newer Chimera DAW. ${STAYS}`;
export const newerItems = () => [item('dupTrack'), null, item('tint'), item('hideTrack'), null, item('delTrack')];
// Both sentences in the middle of some room, or as much of them as fits in: both, the first, or only the three dots that stand for it
export const words = (x, y, w, h, size = 11) => {
  for (const s of [`${COMES}. ${STAYS}`, COMES, 'Newer']) { const l = lines(s, w, size), lh = Math.round(size * 1.5); if (l.length * lh > h || l.some(q => width(q, size, 500) > w)) continue; para(s, x + w / 2, y + h / 2 - (l.length - 1) * lh / 2, w, size, SK.plain ? GR.pewter : C.ash, MID); return; } icon('more', x + w / 2, y + h / 2, Math.min(14, w, h), C.iron); };
const MID = { a: 'center' };
// In the tracks: under its name, and where its regions would be
export const head = (h, x, y, w, ht) => { if (ht >= 44) text('Silent here', x, y + 36, 10.5, C.iron, { max: w }); };
export const row = (h, x, y, w, ht) => { text(`${COMES}. ${STAYS}`, x + 16, y + ht / 2, 11.5, C.iron, { max: w - 28 }); };
// In the mixer: a strip with its name, and nothing to turn
export const strip = (h, id, x, y, w, ht, quiet) => {
  const sel = isChosen(h.slot) && !quiet, foot = y + ht - 24, a = area(id + 'bg', x, y, w, ht, 'default'); if (!plateAt(x, y, w, ht, 1, 'plate', h.slot)) { box(x, y, w, ht, 11, sel ? '#272c31' : GR.panel); rr(x + .5, y + .5, w - 1, ht - 1, 10.5); g.strokeStyle = sel ? '#69747d' : GR.soft; g.lineWidth = 1; g.stroke(); } else if (sel) box(x + 3, y + 3, w - 6, ht - 6, 2, 'rgba(255,30,18,.10)', 'rgba(255,47,32,.75)');
  words(x + 6, y + 10, w - 12, foot - y - 20, 10.5); box(x + 12, foot + 17, w - 24, 2, 1, inkOf(h) || '#4b5259'); text(h.name, x + w / 2, foot + 8.5, 10.5, sel ? '#fff' : C.ash, { a: 'center', w: 600, st: w < 70 ? 'slim' : '', max: w - (w < 70 ? 4 : 8) });
  const nm = area(id + 'nm', x, foot, w, 24, 'pointer'); if (a.press || nm.press) pick(h.slot); if (a.right || nm.right) P.list(U.x, U.y, newerItems()); if (nm.dbl && !U.meta && !U.shift) P.ask(x - 4, foot - 3, Math.max(120, w + 8), 28, h.name, v => send({ c: 'rename', h: h.slot, name: v })); if (a.hot || nm.hot) U.tip = TIP(h); };
// On the Board, large and small: drawn at the size it has on the screen. It is moved by its name, as every other head is
export const face = (h, x, y, W, H, B) => {
  const s = U.s, id = h.slot, k = push(x, y, 1 / s), w = Math.round(W * s), ht = Math.round(H * s), sel = M.sel === id, a = area('f' + id, 0, 0, w, ht, 'default'), t = area('h' + id, 0, 0, w, 26, B.open === null ? 'grab' : 'default'); if (a.press || t.press) M.sel = id; if (a.right || t.right) { M.sel = id; P.list(U.x, U.y, newerItems()); } if (a.hot || t.hot) U.tip = TIP(h);
  if (t.held && U.moved > 5 && B.open === null) { const p = B.seats.pos.get(id); h.x = Math.max(0, p[0] + U.dx / s); h.y = Math.max(0, p[1] + U.dy / s); later('place' + id, { c: 'place', h: id, x: h.x, y: h.y }); }
  if (SK.plain) { box(0, 0, w, ht, 9, sel ? '#282d32' : '#1f2327'); rr(.5, .5, w - 1, ht - 1, 8.5); g.strokeStyle = sel ? inkOf(h) : '#343a40'; g.lineWidth = sel ? 1.5 : 1; g.stroke(); box(6, 7, 3, 12, 1.5, inkOf(h)); } else plate(0, 0, w, ht, 12, sel ? .22 : 0);
  text(h.name, 15, 14, w < 190 ? 11.5 : 14, C.bone, { w: 620, max: w - 24 }); words(10, 26, w - 20, ht - 34, w < 190 ? 10 : 11.5); pop(k); };
// Where its editor, its knobs or its devices would be
export const panel = (h, x, y, w, ht) => { text(COMES, x + w / 2, y + ht / 2 - 12, 14, C.ash, { a: 'center', w: 560, max: w - 30 }); text(`${STAYS}. The version that made it plays it`, x + w / 2, y + ht / 2 + 11, 11.5, C.iron, { a: 'center', max: w - 30 }); };
