// A file that is let go over the start window. That window asks what you would like to do, and a song in your hand is an answer: over the two decks it becomes a record, anywhere else on it it comes apart, and the way it will go lights up while you hold it.
// It must not fall through to what lies behind, where nobody can see it: a pad, a track, a menu about samplers. Beside the window it is for what you see there, and the window goes, as it does with a click there
import { send } from './net.js'; import { U } from './kit.js'; import { P, dropped } from './panels.js'; import { VIEW, go } from './views.js'; import { shown } from './start.js';

const SOUND = /\.(wav|wave|aiff?|aifc|mp3|m4a|aac|flac|caf)$/i, SONG = /\.chimeradaw$/i, inside = (e, x, y) => { const r = e.getBoundingClientRect(); return x >= r.left && x < r.right && y >= r.top && y < r.bottom; };
// Which of the ways it is: 1 comes apart, 2 the decks, -1 it isn't over that window
const way = (x, y) => { const d = shown() ? document.querySelector('.sheet.begin') : null; if (!d) return -1; const l = [...d.querySelectorAll('.ways .way')], i = !inside(d, x, y) ? -1 : inside(l[2], x, y) ? 2 : 1; l.forEach((b, k) => b.classList.toggle('over', k === i)); return i; };
addEventListener('dragover', e => { if (U.filesOver) way(e.clientX, e.clientY); }); addEventListener('dragleave', () => { if (!U.filesOver) way(-1, -1); });
dropped.over = (x, y, many, plain = []) => {
  const i = way(x, y); way(-1, -1); if (i < 0 && shown()) P.close();
  // a song that was saved is no sound. The decks take it as it is, everywhere else it is opened
  if (plain.length === 1 && SONG.test(plain[0].name) && i !== 2 && VIEW.now !== 'dj') { P.toast(`“${plain[0].name.replace(SONG, '')}” is a saved song. Command O opens it`, true, ['Open…', () => send({ c: 'open' })]); return true; }
  if (i < 0 || !(many || plain.some(f => SOUND.test(f.name) || (i === 2 && SONG.test(f.name))))) return false;
  P.close(); go(i === 2 ? 'dj' : 'remix'); return dropped.first?.(-1e4, -1e4, many, plain) ?? false;          /* as if it had been let go on that page, beside everything that lies on it */
};
