// Which page is showing: the main window with the tracks, or the board. A window of its own shows one page (the mixer, or the
// editor of one instrument or the devices, as well) and stays there.
export const VIEW = { now: 'tracks', before: 'tracks', only: null }; const at = new URLSearchParams(location.search), q = at.get('view'); export const PAGES = [['board', 'Board'], ['tracks', 'Tracks'], ['visuals', 'Visuals']]; if ([...PAGES, ['mixer'], ['edit'], ['devices']].some(p => p[0] === q)) VIEW.now = q; if (q === 'edit') VIEW.only = +at.get('h');       // edit: one instrument, in a window that stays on it
const doors = []; export const onGo = f => doors.push(f);      // called with the page, and the head it is about if there is one
export const go = (v, slot) => { const to = v === 'open' ? 'board' : v === 'drums' || v === 'sampler' || v === 'edit' ? 'tracks' : v; if (!PAGES.some(p => p[0] === to)) return; if (!go.own) { VIEW.before = VIEW.now; VIEW.now = to; } for (const f of doors) f(v, slot); }; go.own = !!q; go.page = () => VIEW.now; window.__go = go;
// What the main window has open, the way Logic does it: an inspector on the left, samples on the right, and one thing at a time
// along the bottom (the editor, the smart controls or the mixer). Kept with the song.
// iw, lw, hw, paneH, dvH, st, dk: how wide or tall you dragged the inspector, the samples, the track headers, the bottom, the bottom with the devices in it, and the board's two strips. 0: whatever suits the window
export const SHOW = { insp: true, loops: true, pane: 'editor', paneH: 0, big: false, sub: {}, iw: 0, lw: 0, hw: 0, st: 0, dk: 0, dvH: 0, dock: true };
export const SIZES = ['iw', 'lw', 'hw', 'paneH', 'dvH', 'st', 'dk']; export const FOCUS = { now: 'tracks' };
export const pane = k => { SHOW.pane = SHOW.pane === k ? null : k; SHOW.big = false; if (SHOW.pane) FOCUS.now = 'pane'; }; export const openPane = k => { SHOW.pane = k; FOCUS.now = 'pane'; };
