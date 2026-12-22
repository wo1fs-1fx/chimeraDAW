// Possessed: a stem, or any region, is said again by something that isn't its owner. The app makes the sound (host/stems.mm asks, engine/possess.h sings): a file that is as long as the one it
// was made of, to the sample, sung on the chords the song has there. Then that file takes its place. The Remix page and Tracks both ask for it here; neither has to know how it is done.
import { M, send, on } from './net.js'; import * as X from './remix.js';
export { SPIRITS } from './remix.js'; const WAIT = new Map(), MADE = new Map(), FROM = new Map(), keyOf = (id, kind, chords) => `${id} ${kind} ${JSON.stringify(chords)}`; let tag = 1 + Math.floor(Math.random() * 1e9);          /* another window may be asking too */
// What was made of it before, if it is still there: the same voice on the same chords is the same file
export const ready = (id, kind, chords) => { const f = MADE.get(keyOf(id, kind, chords)); return f && M.lib.has(f) ? f : ''; };
// then(id, trouble): the library's name for the file that was made, or none and why
export const summon = (id, kind, chords, then) => { const f = ready(id, kind, chords); if (f) return then(f, ''); WAIT.set(++tag, [then, keyOf(id, kind, chords)]); send({ c: 'stems', do: 'possess', tag, id, kind, chords }); };
on('possessed', m => { const w = WAIT.get(m.tag); if (!w) return; WAIT.delete(m.tag); if (m.id) { MADE.set(w[1], m.id); FROM.set(m.id, m.of); } w[0](m.id, m.error); }); export const summoning = () => WAIT.size > 0;
// Whose voice it was before: what it was made of, if that was just now. Otherwise its name says so, and what is as long as it is comes first, then what lies beside it
const MARK = new RegExp(` \\((${X.SPIRITS.map(s => s[1]).join('|')})\\)( \\d+)?$`); export const bare = name => (name ?? '').replace(MARK, ''), spiritIn = name => { const m = MARK.exec(name ?? ''); return m ? X.SPIRITS.find(s => s[1] === m[1]) : null; };
export const ownVoice = id => { const s = M.lib.get(id); if (!s || !spiritIn(s.n)) return null; const was = M.lib.get(FROM.get(id)); if (was) return was; const n = bare(s.n); let best = null, top = -1; for (const q of M.lib.values()) { if (q.n !== n || spiritIn(q.n)) continue; const p = (s.sec > 0 && Math.abs(q.sec - s.sec) < .001 ? 2 : 0) + (q.dir === s.dir ? 1 : 0); if (p > top) { top = p; best = q; } } return best; };
// What it is to sing: if it is a stem of the song that was brought in, that song's own chords; anything else sings the chord of the key it stands in
let text = null, body = null; export const chordsFor = (id, root) => { if (text !== M.body) { text = M.body; try { body = JSON.parse(M.body || 'null'); } catch { body = null; } } const s = body?.stems?.find?.(q => q.id === id); return s ? X.chordsOf(body, s.song ?? 0) : [[0, root ?? M.sec[0]?.root ?? 0, 3]]; };
