// Tips for somebody who is new here. One at a time, in the line at the bottom of the window, so that nothing is ever covered. A tip is about something that is there at this moment and that you haven't done yet. It stands for as long as it takes to read it,
// goes at once when you do what it says, a click on it does it for you, and each comes only once. None comes while you record, while a list or a sheet is open, while the line has something to say itself, or while nobody is at the Mac.
import { M, on } from './net.js'; import { SK, U, V, g, GR, area, text, width, clamp, icon } from './kit.js'; import { dots, dotsW } from './metal.js'; import { VIEW, SHOW, SAYS, go, openPane } from './views.js'; import { USED, act, keyFor } from './acts.js'; import { P } from './panels.js'; import { T } from './viz.js'; import { parts, capW, said } from './words.js'; import { opt, setOpt } from './start.js'; import { row, onOff } from './settings.js'; import { KB } from './typing.js'; import { EV } from './endless.js';

const tracks = () => [...M.heads.values()].filter(h => h.slot < 32 && h.type !== T.NERVE), PLAIN = new Set([T.TRACK, T.GROUP, T.NERVE, T.OMEN, T.LOOP]), tune = h => h && h.slot < 32 && !PLAIN.has(h.type) && !h.au, kit = h => h.type === T.HAMMER || h.type === T.MAW, key = id => keyFor(id) ? `  ${keyFor(id)}` : '', at = p => VIEW.now === p;
// id. first: only for somebody who began with this version, everybody else knows it. after: minutes of use before it can come. by: whoever has used one of these commands has no need of it. did: or has done it with the mouse. when: it is about something that is there. say: what it says, "What you can do  Key. And a little more". f: what a click on it does
const did = { many: 0 }, TIPS = [
  { id: 'play', first: 1, after: .4, by: ['play', 'stop'], did: () => !M.run, when: () => M.run, say: () => `Stop the song and start it again${key('play')}`, f: () => act('play') },
  { id: 'notes', first: 1, after: 1, when: h => at('tracks') && SHOW.pane === 'editor' && tune(h) && !kit(h), say: () => 'Write a note with a click. A double-click on it takes it away' },
  { id: 'patches', after: 1.5, by: ['patches', 'newPatch'], did: () => tracks().some(h => h.worn), when: h => at('tracks') && tune(h), say: h => `Try other sounds on ${h.name}${key('patches')}. The song plays on`, f: () => act('patches') },
  { id: 'add', first: 1, after: 3, by: ['newTrack', 'instTrack', 'audioTrack', 'newPatch'], when: () => at('tracks') && tracks().length < 14, say: () => `Add a track${key('instTrack')}. It comes in on the next bar`, f: () => act('instTrack') },
  { id: 'find', after: 4, by: ['palette'], say: () => `Find anything by its name${key('palette')}. Commands, sounds, devices and tracks`, f: () => act('palette') },
  { id: 'history', after: 5, by: ['history'], when: () => did.many >= 4, say: () => `Everything you did, step by step${key('history')}. A click goes back to any of it`, f: () => act('history') },
  { id: 'samples', first: 1, after: 6, did: () => tracks().some(h => h.clips?.length), when: () => at('tracks') && SHOW.loops && M.lib.size > 0, say: () => 'Drag a sound from the right into the tracks. It lands on the beat' },
  { id: 'alone', first: 1, after: 8, by: ['solo', 'mute'], did: () => tracks().some(h => h.solo || h.mute), when: () => at('tracks'), say: () => `Hear the chosen track alone${key('solo')}. ${keyFor('mute')} mutes it` },
  { id: 'cycle', first: 1, after: 10, by: ['cycle'], did: () => M.cyc, when: () => at('tracks'), say: () => `Play a few bars over and over${key('cycle')}. Drag along the top of the ruler to say which`, f: () => act('cycle') },
  { id: 'devices', after: 12, by: ['rack', 'rackAdd', 'rackRoll'], did: () => SHOW.pane === 'rack', when: h => at('tracks') && tune(h), say: h => `Put effects on ${h.name}${key('rack')}`, f: () => openPane('rack') },
  { id: 'typing', after: 14, by: ['typing'], did: () => KB.on, when: h => at('tracks') && tune(h), say: () => `Play on the keys of this Mac${key('typing')}`, f: () => act('typing') },
  { id: 'mixer', first: 1, after: 16, by: ['mixer'], did: () => SHOW.pane === 'mixer', when: () => at('tracks'), say: () => `All faders beside each other${key('mixer')}`, f: () => act('mixer') },
  { id: 'color', after: 18, by: ['tint'], did: () => tracks().some(h => h.ink >= 0 || h.sign), when: h => at('tracks') && tracks().length > 7 && h?.slot < 32, say: h => `Give ${h.name} a color and an icon${key('tint')}`, f: () => act('tint') },
  { id: 'bounce', after: 22, by: ['bounce'], when: () => did.many >= 10, say: () => `Write the song to a file that plays anywhere${key('bounce')}`, f: () => act('bounce') },
  { id: 'versions', after: 26, by: ['versions'], when: () => did.many >= 10, say: () => 'The song as it was is kept by itself. A click shows its earlier versions', f: () => act('versions') },
  { id: 'manual', after: 30, by: ['manual'], say: () => `Read about what is in front of you${key('manual')}`, f: () => act('manual') },
  { id: 'jump', after: .5, when: () => at('board'), did: () => M.f?.jump >= 0, say: () => 'Click a section in the strip. The song jumps there on the next bar' },
  { id: 'full', after: .5, by: ['visFull'], when: () => at('visuals'), say: () => `The picture alone${key('visFull')}`, f: () => act('visFull') }];

// ---------------------------------------------------------------- which one, and when. age: how long somebody has used the app since it was opened, without the times when nobody was there
const LONG = 14, REST = 75, S = { now: null, left: 0, seen: 0, next: 0, age: 0, touched: 0, was: 0, own: '', ownAt: 0, x: 0 }; export const TIP = S;
const had = () => String(opt('tipsHad', '')).split(',').filter(Boolean), over = () => { const t = S.now; S.now = null; S.next = S.age + REST; if (t && !had().includes(t.id)) setOpt('tipsHad', [...had(), t.id].join()); }, needless = t => t.by?.some(c => USED.has(c)) || !!t.did?.();
for (const e of ['pointermove', 'pointerdown', 'keydown', 'wheel']) addEventListener(e, () => S.touched = performance.now(), { capture: true, passive: true }); on('undo', () => did.many++);
on('home', m => { if (m.first && !opt('tipsNew')) setOpt('tipsNew', 1); });
const calm = () => !P.open() && !M.take && !EV.on && !go.own && !VIEW.pop && !document.querySelector('#toasts > *') && opt('tips', 1);
export const tick = t => {
  if (t - S.was < 500) return; const d = Math.min(1000, t - S.was); S.was = t; const quiet = performance.now() - S.touched; if (quiet < 60000) S.age += d / 1000; if (S.now) { if (needless(S.now) || S.left <= 0) over(); else if (!opt('tips', 1) || S.now.when && !S.now.when(M.heads.get(M.sel))) S.now = null; /* what it was about is gone: another time */ return; }
  if (S.age < S.next || quiet > 20000 || quiet < 900 || U.hot && U.down || !calm()) return; const h = M.heads.get(M.sel), l = had(), n = TIPS.find(q => S.age >= q.after * 60 && !l.includes(q.id) && (!q.first || opt('tipsNew')) && !needless(q) && (!q.when || q.when(h))); if (n) { S.now = n; S.left = LONG; S.seen = 0; }
};
// ---------------------------------------------------------------- the line itself. own: what the page has to say there. It goes first, and a tip waits until it has said the same for a while
SAYS.tip = (x, y, room, ht) => {
  const own = VIEW.now === 'visuals' ? '' : SAYS[VIEW.now]?.() ?? ''; if (own !== S.own) { S.own = own; S.ownAt = V.t; } const n = S.now; if (!n || !calm() || own && V.t - S.ownAt < 6000) return false; const s = n.say(M.heads.get(M.sel)), cy = y + ht / 2 + .5; let p = parts(s), full = s;
  const long = q => SK.plain ? width(q.head, 10.5, 480) + (q.key ? capW(q.key) + 14 : 0) + (q.tail ? width(q.tail, 10.5, 480) + 7 : 0) : dotsW(q === p ? full : s, 8); let w = long(p); if (w > room - 46 && p.tail) { full = p.key ? `${p.head}  ${p.key}` : p.head; p = parts(full); w = long(p); } if (w > room - 46) return false;          /* half of a tip is none */
  const z = area('tip', x - 6, y + 2, w + 28, ht - 4, 'pointer'), c = area('tipx', x + w + 24, y + 2, 20, ht - 4, 'pointer'); S.seen += V.dt; if (!z.hot && !c.hot) S.left -= V.dt; g.save(); g.globalAlpha *= clamp(Math.min(S.seen / .5, S.left / .6)); icon('bulb', x + 6, cy, 13, SK.plain ? GR.ice : '#ffb27a'); if (SK.plain) said(full, x + 18, cy, room, z.hot ? '#ffffff' : '#e6ecf0'); else dots(full, x + 18, cy, 8, z.hot ? '#ffe2d4' : '#ffb09a', {}); icon('x', x + w + 34, cy, 10, c.hot ? (SK.plain ? '#fff' : '#ffe2d4') : SK.plain ? GR.lead : '#a5574a'); g.restore();
  if (z.click) { const f = n.f; over(); f?.(); } else if (c.click) over(); return true;
};
row({ id: 'tips', group: 'General', name: 'Tips', say: 'Now and then one line at the bottom of the window, about something you haven’t tried yet. Each comes once. Switched on again, they begin anew', make: () => onOff('Tips', () => !!opt('tips', 1), v => { setOpt('tips', v ? null : 0); if (v) setOpt('tipsHad', null); }) });
export { TIPS };
