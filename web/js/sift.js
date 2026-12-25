// The drums in pieces, on the page: a drum stem comes apart into its kick, its snare, its hats and the rest, four files that are the stem again together. The app does it (host/stems.mm: sifted, engine/sift.h), one
// job for a stem however often it is asked for, and every window hears how far it is. The Remix page asks for it here; what a remix does with the pieces is in remix.js (bits).
import { M, send, on } from './net.js'; import { wave } from './waves.js';
// MADE: what a stem came apart into: the four files ('' for a kind there is nothing of) and how many strokes of each were heard. WAY: how far those are that are being done. ASKED: which the app was asked about, without having it do anything. WAIT: who wants to hear of it
const MADE = new Map(), WAY = new Map(), ASKED = new Set(), WAIT = []; export const SIFT = { rev: 0 };          // rev: goes up whenever something about them is different, so that whoever draws them works it out once
const there = m => { let n = 0; for (const f of m.id) if (f) { if (!M.lib.has(f)) return false; n++; } return n > 0; };
export const pieces = id => { const m = MADE.get(id); if (m && there(m)) return m; if (!ASKED.has(id) && M.lib.has(id)) { ASKED.add(id); send({ c: 'stems', do: 'sift', id, look: 1 }); } return null; };          // what is there. The first question for a stem goes to the app, and its answer is there a moment later
const TOLD = new Set(); export const told = id => TOLD.has(id) || MADE.has(id) || !M.lib.has(id);          // has it answered?
export const heardAll = l => l.every(f => { const s = f && M.lib.get(f); return !s || !!s.bad || (s.ok && s.sec > 0 && !!wave(f)); });          // has the app listened to these files, and has the page their pictures?
export const sifting = id => WAY.get(id) ?? -1, stopSift = id => { if (WAY.has(id)) send({ c: 'stems', do: 'sift', id, stop: 1 }); };
// then(pieces, trouble): when they are there, or why they won't be
export const siftOut = (id, then) => { const m = pieces(id); if (m) return then(m, ''); WAIT.push([id, then, 0]); if (!WAY.has(id)) { WAY.set(id, 0); send({ c: 'stems', do: 'sift', id }); } };
const tell = (id, m, bad) => { for (let i = 0; i < WAIT.length; i++) if (WAIT[i][0] === id) WAIT.splice(i--, 1)[0][1](m, bad); };
// The app says that they are made before its library lists them. A song made in between would do without them, so whoever asked hears of it when they can be played
const come = () => { for (const [id, till] of SOON) { const m = MADE.get(id); if (!m || there(m) || performance.now() > till) { SOON.delete(id); WAY.delete(id); tell(id, m && there(m) ? m : null, 'Its pieces were made, but they are not among your samples. Were they moved?'); } } }, SOON = new Map(), anew = () => { SIFT.rev++; come(); }; on('snd', anew); on('lib', anew);
on('sifting', m => WAY.set(m.of, m.at)); on('sifted', m => {
  SIFT.rev++; ASKED.add(m.of); TOLD.add(m.of); if (m.look) { if (m.id.some(Boolean)) MADE.set(m.of, { id: m.id, heard: m.heard }); else if (!WAY.has(m.of)) MADE.delete(m.of); return; } if (m.error) { WAY.delete(m.of); tell(m.of, null, m.error); return; }
  MADE.set(m.of, { id: m.id, heard: m.heard }); if (WAIT.some(w => w[0] === m.of) || WAY.has(m.of)) { WAY.set(m.of, 1); SOON.set(m.of, performance.now() + 5000); setTimeout(come, 5050); come(); } });
