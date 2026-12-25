// More that Find Anything finds (palette.js): the markers of the song, and the controllers the app knows.
import { M, line } from './net.js'; import { act } from './acts.js'; import { FIND } from './palette.js'; import { placed } from './marks.js'; import { goMark } from './markpage.js'; import { go } from './views.js'; import { LR } from './learn.js';

FIND.push(() => placed(M.markers ?? [], line()).map(([p, m]) => ({ id: 'g:' + m.id, name: m.name, kind: 'Marker', icon: 'start', w: 4, hint: `Go there, bar ${1 + Math.floor(p / 4 + 1e-6)}`, f: () => { if (!go.own) go('tracks'); goMark(p); } })));
FIND.push(() => LR.list.map(c => ({ id: 'y:' + c.name, name: c.name, kind: 'Controller', more: 'midi keyboard', icon: 'smart', w: 2, hint: `${c.here ? '' : 'Not connected now. '}${c.map.length ? `${c.map.length} of its controls ${c.map.length === 1 ? 'does' : 'do'} something here` : 'Nothing is learned on it yet'}`, f: () => act('controllers') })));
