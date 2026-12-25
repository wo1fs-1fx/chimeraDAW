// A remix that is two of them (second.js), or whose singer isn't alone (duet.js), anywhere but on the Remix page: what has to be there before one is made out of sight, for the crate or for Endless (dj.js: work), and what the DJ page shows of a
// record that is two. Nothing in here waits by itself: dj.js asks again with every frame whether everything is there.
import { M } from './net.js'; import * as X from './remix.js'; import { sections, called } from './second.js'; import { ready, summon } from './possess.js'; import { pieces, heardAll, told } from './sift.js'; import { SK } from './kit.js'; import { dye } from './look.js'; import { joined } from './wish.js';

// ---------------------------------------------------------------- before it is made
const now = () => performance.now(), drums = q => q.body.stems.filter(s => X.organOf(s) === 'drums' && !X.oneOf(s) && !s.g);
// What it is laid out by knows the pieces its drums came apart into, if they did: some recipes take a part of them. The app is asked, but nothing comes apart for this
export const apartFrom = q => { q.E.apart = s => pieces(s.id)?.id ?? null; for (const s of drums(q)) pieces(s.id); };
// Who says a singer's lines in turn with him. Every song has a spirit of its own for that, always the same one: so it is one file for a song, however many records are made of it
const SOULS = ['demon', 'ghost', 'robot', 'choir']; export const soulOf = id => { let h = 5; for (let i = 0; i < id.length; i++) h = (h * 31 + id.charCodeAt(i)) >>> 0; return SOULS[h % SOULS.length]; };
// q: a job of the DJ page. st, band: its state as it will be. True when everything is there: the pieces of the drums have been listened to, and whoever speaks in the second recipe, or beside the singer, has learned the words. What doesn't come in time is left out
export const complete = (q, st, band) => {
  const t = now(), late = t - (q.since ??= t), stems = q.body.stems; if (late < 3000 && drums(q).some(s => !told(s.id))) return false; for (const z of [st, st.two]) for (const p in z?.bits) if (!heardAll(z.bits[p][1])) { if (late < 20000) return false; delete z.bits; break; } if (q.ready || (!st.two && !q.duo)) return true;
  if (!q.with) { q.with = new Map(); q.left2 = q.voiced = 0; const ask = (tag, s, who) => { const ch = X.chordsOf(q.body, s.song ?? 0), f = ready(s.id, who, ch); if (f) q.with.set(tag, [who, f]); else if (q.voice !== false) { q.left2++; q.voiced++; summon(s.id, who, ch, file => { q.left2--; if (file) q.with.set(tag, [who, file]); }, q.voice === true); } }, sung = stems.filter(s => X.organOf(s) === 'vox' && !s.no), own = sung.filter(s => !s.g && st.do[s.p] !== 'out'), pair = q.duo && !st.duo && own.length > 0 && own.length < 3;
    // whoever speaks for the singer in the second recipe. Two who share the song share that part of it, too
    const who = st.two && X.recipe(st.two.key).spirit; if (who && !pair) { const [o] = X.take(st.two.key, q.body, { ...st, two: undefined, key: '' }, band, 1, q.E); q.his = (sung.length ? sung : stems.filter(s => X.organOf(s) === 'synth')).filter(s => o.do[s.p] !== 'out' && !st.as[s.p]); for (const s of q.his) ask('his ' + s.p, s, who); }
    // and beside him in the first. With a guest in the song it is the guest who takes turns with him, and nobody has to come (wish.js)
    if (pair) { q.pair = own; const ch = X.chordsOf(q.body, own[0].song ?? 0), soul = q.voice === false ? SOULS.find(v => ready(own[0].id, v, ch)) : soulOf(own[0].id); for (const s of own) if (!st.as[s.p] && soul) ask('duo ' + s.p, s, soul); } }
  if (q.left2 > 0 && late < 90000) return false; const there = tag => { const v = q.with.get(tag); return v && M.lib.has(v[1]) ? v : null; };
  for (const s of q.his ?? []) { const v = there('his ' + s.p); if (v) (st.two.as ??= {})[s.p] = [...v, s.id, 0]; } if (q.pair) { const l = q.pair.map(s => { const v = st.as[s.p] ?? there('duo ' + s.p); return v ? [s, v[0], v[1]] : null; }); if (l.every(Boolean)) joined(st, q.duo, l); } return true; };

// ---------------------------------------------------------------- on the DJ page
// Where the second one plays, in beats. secs: the parts of the record, as the DJ page has them
const NONE = []; export const spansOf = (two, drops, secs) => { const at = two && secs.length ? sections(secs.map(q => ({ name: q.name, kind: q.kind, bars: (q.b - q.a) / 4 })), drops ? 'drops' : 'late') : null, o = []; if (!at) return NONE; secs.forEach((q, i) => { if (at[i]) if (at[i - 1]) o[o.length - 1][1] = q.b; else o.push([q.a, q.b]); }); return o; };
// Which of the two is on at beat b
export const whoAt = (D, b) => { if (D.two) for (const q of D.his) if (b >= q[0] && b < q[1]) return D.two; return D.who; };
// What it is called: both names
const NAMES = new Map(); export const bothOf = (a, b) => { const k = a + '+' + b; let n = NAMES.get(k); if (n === undefined) NAMES.set(k, n = `${called(a)} + ${called(b)}`); return n; };
// A picture of a stretch of it, n beats from beat a on, each part in the colour of the recipe that plays it. make: draws all of it in the colour that is chosen. In the red look there is one colour for everything
export const inInks = (D, a, n, inkOf, make) => { const was = dye(inkOf(D.who)), c = make(); if (D.two && SK.plain && D.his.some(q => q[0] < a + n && q[1] > a)) { dye(inkOf(D.two)); const e = make(), q = c.getContext('2d'), k = c.width / n, h = c.height; for (const [x, y] of D.his) { const x0 = Math.max(0, Math.round((x - a) * k)), w = Math.min(c.width, Math.round((y - a) * k)) - x0; if (w > 0) { q.clearRect(x0, 0, w, h); q.drawImage(e, x0, 0, w, h, x0, 0, w, h); } } } dye(was); return c; };
