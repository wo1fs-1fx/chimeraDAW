// The song and its folders, and the pages in windows of their own. The Mac's menu bar did these by itself, so nobody found Save in Find Anything and its key was on no sheet. As commands like all others they are in both.
import { send } from './net.js'; import { def } from './acts.js'; import { go } from './views.js';

const any = { any: true, once: true }, folder = what => () => send({ c: 'home', do: 'folder', what });
def('open', 'Open…', ['Cmd+O'], () => send({ c: 'open' }), { ...any, tip: 'A song you have saved' });
def('save', 'Save', ['Cmd+S'], () => send({ c: 'save' }), { ...any, tip: 'It is kept by itself as well, all the time. This gives it a place of your own' });
def('saveAs', 'Save As…', ['Shift+Cmd+S'], () => send({ c: 'save', as: 1 }), any);
def('addSamples', 'Add Samples…', ['Cmd+I'], () => send({ c: 'lib', do: 'add' }), { ...any, tip: 'Files or a whole folder. They are copied to your samples' });
def('samplesFolder', 'Show Samples in Finder', [], folder('samples'), any); def('bouncesFolder', 'Show Bounces in Finder', [], folder('music'), any);
// Which page goes where is on the Mac's Window menu, with the same words and the same keys (host/main.mm). The Stage View has its command in stage.js
[['Tracks', 1], ['Board', 2], ['Mixer', 3], ['Visuals', 4], ['Devices', 5], ['Remix', 6], ['DJ', 7]].forEach(([n, k]) => def('own' + n, `${n} in Its Own Window`, [`Alt+Cmd+${k}`], () => send({ c: 'view', v: n.toLowerCase() }), { ...any, tip: 'On another screen, or beside this one. All of them show the same song' }));
