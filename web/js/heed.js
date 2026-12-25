// Who listens to whom. Duck dips a track under the kick, or under any other track: at each of its hits, or for as long as it sounds. ANVIL and TRIPTYCH can be pressed by another track, and CHOIR can have
// one for its voice. It is always that track's own sound, before its devices and its fader: turned all the way down it still pushes, muted it doesn't.
import { M, send, spec, inOrder, FX } from './net.js'; import { T } from './viz.js';
const nameOf = s => M.heads.get(s)?.name ?? '', drumsOf = h => h.type === T.HAMMER || h.type === T.MAW || (h.type === T.TRACK && /drum|break|kick|snare|hat|perc|beat/i.test(h.name));
// Everybody who can be listened to. A group can't: it has no sound until all of its tracks are done. NERVE has none at all
export const others = h => inOrder().filter(o => o !== h && o.slot < FX && o.type !== T.GROUP && o.type !== T.NERVE);
const listOf = (h, now, f, more = []) => { const l = others(h); return [...more, null, [l.length ? 'Or a track:' : 'There is no other track', () => { }, false, l.length ? true : 'why'], ...l.map(o => [o.name, () => f(o), o.slot === now])]; };

// ---------------------------------------------------------------- Duck
const say = (h, slot, hits) => { h.heed = slot < 0 ? undefined : [slot, +hits]; M.rev++; send({ c: 'heed', h: h.slot, to: slot, hits: +hits }); };
export const dipText = h => h.heed === undefined ? 'The Kick' : nameOf(h.heed[0]);
export const duckTip = (h, v) => `Duck: ${v}. ${h.heed === undefined ? 'It dips under each kick' : h.heed[1] ? `It dips at each hit of ${nameOf(h.heed[0])}` : `It dips while ${nameOf(h.heed[0])} sounds`}. Right-click to choose what it listens to`;
export const dipItems = h => { const [now, hits] = h.heed ?? [-1, 0]; return [...listOf(h, now, o => say(h, o.slot, drumsOf(o)), [['The Kick', () => { if (now >= 0) say(h, -1, 0); }, now < 0]]), null, ['At Each Hit', () => say(h, now, 1), now >= 0 && hits === 1, now < 0], ['For as Long as It Sounds', () => say(h, now, 0), now >= 0 && !hits, now < 0]]; };
const duckAt = h => spec(h).findIndex(s => s.key === 'duck');
// Its Duck, if it has one: what it is at, for whoever shows it
export const duckOf = h => { const i = duckAt(h); return i < 0 ? null : h.par[i]; };
// What the menu of a knob begins with, if it is Duck
export const duckItem = (h, dev, p, open) => dev || p !== duckAt(h) ? [] : [['Listens To…', () => open(dipItems(h)), false, false, dipText(h)], null];

// ---------------------------------------------------------------- the devices that can: which of their choices means another track
const EARS = { anvil: ['source', 2], triptych: ['source', 2], choir: ['from', 3] };
const earOf = d => { const t = d && M.devices.get(d.type), e = t && EARS[t.name]; if (!e) return null; return { t, p: t.spec.findIndex(s => s.key === e[0]), at: e[1], key: t.spec.findIndex(s => s.key === 'key') }; };
// Is this the knob that says it? Then its choices are itself, the kick, and every track by its name
export const isEar = (d, p) => { const t = M.devices.get(d.type), e = t && EARS[t.name]; return e !== undefined && t.spec[p].key === e[0]; };
// It and the track it means are chosen: no line and no cable turns them
export const aboutWhom = (d, p) => { const t = M.devices.get(d.type); return t !== undefined && t.name in EARS && (t.spec[p]?.key === EARS[t.name][0] || t.spec[p]?.key === 'key'); };
export const earText = d => { const e = earOf(d), v = Math.round(d.par[e.p]); return v === e.at ? nameOf(Math.round(d.par[e.key])) || 'Nobody' : e.t.spec[e.p].items[v]; };
const put = (h, d, v, key) => { d = M.heads.get(h.slot)?.rack.find(o => o.id === d.id) ?? d; /* as it is now: the list may have been open for a while */ const e = earOf(d); d.par[e.p] = v; d.par[e.key] = key; M.rev++; send({ c: 'dev', do: 'set', h: h.slot, id: d.id, par: Object.fromEntries(e.t.spec.map((s, i) => [s.key, d.par[i]])), st: d.st, pre: d.pre }); };
export const earItems = (h, d) => { const e = earOf(d), v = Math.round(d.par[e.p]); return listOf(h, v === e.at ? Math.round(d.par[e.key]) : -1, o => put(h, d, e.at, o.slot), e.t.spec[e.p].items.slice(0, e.at).map((t, i) => [t, () => put(h, d, i, -1), i === v])); };
// Turned like any other knob it goes through its choices, and stops before the tracks: those are in its list
export const earTop = d => { const e = earOf(d); return Math.round(d.par[e.p]) === e.at ? e.at : e.at - 1; };
// Another sound from its list leaves it listening to the track it listens to, unless that sound is made to listen to something itself
export const keepEar = (d, sound, par) => { const e = earOf(d); if (e && Math.round(d.par[e.p]) === e.at && d.par[e.key] >= 0 && !(e.t.spec[e.p].key in sound)) { par[e.t.spec[e.p].key] = e.at; par.key = d.par[e.key]; } return par; };
window.__H = { dipItems, dipText, earItems, earText };
