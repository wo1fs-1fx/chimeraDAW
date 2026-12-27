// The door into the sound of a track. In Logic the slot with the name of the instrument leads into it, and so it does here: the type in the inspector, the slot at the top of a channel strip, the picture in front of a track's name (two clicks), Option E, and a line in the menu of the track.
// Every kind of track has one place where all of it can be turned, and this is the only list of them:
//   LEVIATHAN    its page, or the lower part of the window if somebody has made it small
//   BEHEMOTH, BASILISK, HARPY    the machine itself, the first among the devices, with every knob it has
//   SERPENT, CLAW, HOLLOW, BREATH    the smart controls, which have every knob of these
//   HAMMER, the sampler    their pads
//   a plug-in    the window its maker gave it. The rest: the editor, which is about nothing else
//
// place(h): what that place is called · into(h): there · doors(h, x, y): it, and what else there is about this track, as a menu · shows(h): it is what is open now
import { M, send, isFx } from './net.js'; import { T } from './viz.js'; import { P } from './panels.js'; import { SHOW, VIEW, FOCUS, ROOM, go, openPane } from './views.js'; import { STRIP } from './strip.js'; import { openRack } from './rack.js'; import { def, act, item, keyFor } from './acts.js'; import { inputMenu } from './mics.js'; import { isGroup } from './groups.js';

const small = () => ROOM.small?.() ?? false;          /* asked by way of views.js: the page of LEVIATHAN brings half of the app with it, and this file is among the first that are read */
const OWN = 1, MACHINE = 2, KNOBS = 3, PADS = 4, EDITOR = 5, WINDOW = 6;
const how = h => h.type === T.PLUGIN ? WINDOW : isFx(h.slot) ? KNOBS : h.type === T.LEVIATHAN ? OWN : [T.BEHEMOTH, T.BASILISK, T.HARPY].includes(h.type) ? MACHINE : [T.SERPENT, T.CLAW, T.HOLLOW, T.BREATH].includes(h.type) ? KNOBS : [T.HAMMER, T.MAW].includes(h.type) ? PADS : EDITOR;
const named = h => (M.types.get(h.type)?.name ?? '').toUpperCase();
export const place = h => h.type === T.PLUGIN ? h.au.name : h.type === T.MAW ? 'the Sampler' : h.type === T.TRACK ? 'the Audio Editor' : h.type === T.LOOP ? 'Its Slices' : isGroup(h) ? 'the Group' : h.type === T.OUT ? 'Stereo Out' : isFx(h.slot) ? h.name : named(h);
// What the button says when the pointer is on it
export const says = h => `Open ${place(h)}: ${{ [OWN]: small() ? 'all of the synth, below the tracks' : 'the whole synth on one page', [MACHINE]: 'the whole synth, with every knob it has', [KNOBS]: isFx(h.slot) ? 'every knob it has' : 'the whole synth, with every knob it has', [PADS]: h.type === T.MAW ? 'its pads and their samples' : 'its drums and their sound', [WINDOW]: 'the plug-in’s own window' }[how(h)] ?? (h.type === T.TRACK ? 'its waveform, cuts and fades' : h.type === T.LOOP ? 'the loop and where it is cut' : isGroup(h) ? 'its fader and the tracks in it' : 'everything it has')}`;

// From a window of its own (the mixer beside the tracks) it opens in another one, for there is no room for it where you are
const away = () => go.own && VIEW.now !== 'tracks', below = what => { if (VIEW.now !== 'tracks') go('tracks'); openPane(what); };
export const into = h => {
  if (!h || h.newer) return; const way = how(h); if (isFx(h.slot)) STRIP.fx = h.slot; else { STRIP.fx = null; M.sel = h.slot; }
  if (way === WINDOW) return send({ c: 'editor', h: h.slot });
  if (way === MACHINE) { SHOW.big = false; return openRack(h, 'h' + h.slot); }
  if (away()) return send({ c: 'view', v: way === KNOBS && !isFx(h.slot) ? 'devices' : 'edit', h: h.slot });
  if (way === OWN) { SHOW.sub[h.type] = 'sound'; if (!ROOM.takes?.('editor')) below('editor'); return; }
  if (way === PADS) SHOW.sub[h.type] = 'sound'; below(way === KNOBS || isGroup(h) ? 'smart' : 'editor');
};
export const shows = h => { if (VIEW.now === 'edit') return h.type === T.LEVIATHAN && SHOW.sub[h.type] !== 'notes'; if (VIEW.now !== 'tracks' || STRIP.fx !== null) return false; const way = how(h), p = SHOW.pane; return way === MACHINE ? p === 'rack' : way === KNOBS || isGroup(h) ? p === 'smart' : way === PADS || way === OWN ? p === 'editor' && SHOW.sub[h.type] === 'sound' : way === EDITOR && p === 'editor'; };

// The same place, and the others about this track. The first line lies under the pointer
const plays = h => ![T.TRACK, T.NERVE, T.OMEN, T.GROUP].includes(h.type) && !isFx(h.slot), to = (h, f) => () => { if (isFx(h.slot)) STRIP.fx = h.slot; else { STRIP.fx = null; M.sel = h.slot; } f(); };
const notes = h => to(h, () => { if (h.type === T.LEVIATHAN) SHOW.sub[h.type] = 'notes'; else if ([T.HAMMER, T.MAW].includes(h.type)) SHOW.sub[h.type] = 'steps'; if (h.type === T.LEVIATHAN && !small()) { if (VIEW.now !== 'tracks') go('tracks'); SHOW.pane = 'editor'; FOCUS.now = 'pane'; } else below('editor'); });
export const doors = (h, x, y) => { if (h.newer) return; const way = how(h), fx = isFx(h.slot), own = go.own && VIEW.now !== 'tracks'; P.list(x, y, [
  [`Open ${place(h)}`, () => into(h), false, false, fx ? '' : keyFor('sound')], ...(plays(h) && !own ? [[[T.HAMMER, T.MAW].includes(h.type) ? 'Its Steps' : 'Its Notes', notes(h)]] : []), null,
  ...(h.type === T.PLUGIN ? [['Presets…', () => P.presets(h.slot)]] : fx || h.type === T.NERVE || own ? [] : [['Another Sound…', to(h, () => act('patches')), false, false, keyFor('patches')]]),
  ...(h.type === T.TRACK ? [item('arm'), item('monitor'), ['Input…', () => inputMenu(h, x, y)]] : []), ...(way === KNOBS || own ? [] : [['Smart Controls', to(h, () => below('smart')), false, false, keyFor('smart')]]), ...(fx || own || way === MACHINE ? [] : [['Devices', to(h, () => openRack(h)), false, false, keyFor('rack')]]),
  ...(fx || h.type === T.TRACK || own ? [] : [['In Its Own Window', to(h, () => send({ c: 'view', v: way === MACHINE ? 'devices' : 'edit', h: h.slot }))]]), ['Show on the Board', () => go('open', h.slot)]]); };

const me = () => M.heads.get(VIEW.only ?? M.sel); def('sound', () => { const h = me(); return h && !h.newer ? `Open ${place(h)}` : 'Open the Instrument'; }, ['Alt+E'], () => into(me()), { when: () => VIEW.now === 'tracks', any: true, off: () => !me() || !!me().newer, why: 'Choose a track first', tip: 'The synth, the sampler, the drums or the plug-in of the chosen track. A click on its type in the inspector does the same' });
