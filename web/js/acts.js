// Everything the app can be told to do, in one table: what it is called, its key, and what it does. The keys, the menus in the
// window and the Mac's menu bar all read it, so they can't disagree. Where Logic Pro X has a key for the job, it is that key
// (from the default key command tables in Apple's Logic Pro User Guide, 10.5 and 10.7).
const A = new Map(), K = new Map();
// when: only then is the key ours (another command may have the same key elsewhere). off: greyed out. on: ticked. first, last: who is asked first when several want the same key
export const def = (id, name, keys, f, o = {}) => { const a = { id, name, keys: [].concat(keys ?? []), f, ...o }; A.set(id, a); for (const k of a.keys) K.set(k, [...(K.get(k) ?? []), a]); };
export const act = id => { const a = A.get(id); if (!a || a.off?.()) return false; a.f(); return true; }; export const all = () => [...A.values()];
const SIGN = { Cmd: '⌘', Shift: '⇧', Alt: '⌥', Ctrl: '⌃', Left: '←', Right: '→', Up: '↑', Down: '↓', Enter: '↩', Del: '⌫', Space: 'Space', Esc: 'esc' }; export const show = k => !k ? '' : k === '+' ? '+' : k.split('+').map(p => SIGN[p] ?? p).join('');
export const keyFor = id => show(A.get(id)?.keys[0]); const name = a => typeof a.name === 'function' ? a.name() : a.name;
export const away = id => { const a = A.get(id); return a?.when && !a.when() && !a.any ? name(a) : ''; };       // the name of a command that belongs to a page that isn't showing
export const item = (id, as) => { const a = A.get(id); return [as ?? name(a), () => act(id), a.on?.(), a.off?.(), show(a.keys[0])]; };         // a line for P.list
export const tip = id => { const a = A.get(id), k = show(a.keys[0]); return `${name(a)}${k ? `  ${k}` : ''}${a.tip ? `. ${a.tip}` : ''}`; };
const NAMED = { ' ': 'Space', ArrowLeft: 'Left', ArrowRight: 'Right', ArrowUp: 'Up', ArrowDown: 'Down', Backspace: 'Del', Delete: 'Del', Escape: 'Esc' }, PAD = { NumpadEnter: 'NumEnter', Numpad0: 'Num0', NumpadMultiply: 'Num*', NumpadDecimal: 'Num.' };
export const keyOf = e => { let k = PAD[e.code] ?? NAMED[e.key] ?? e.key; if ((e.altKey || e.ctrlKey) && /^Key[A-Z]$/.test(e.code ?? '')) k = e.code[3]; else if (e.altKey && /^Digit\d$/.test(e.code ?? '')) k = e.code[5]; if (k.length === 1) k = k.toUpperCase(); return `${e.ctrlKey ? 'Ctrl+' : ''}${e.altKey ? 'Alt+' : ''}${e.shiftKey && (k.length > 1 || /[A-Z0-9]/.test(k)) ? 'Shift+' : ''}${e.metaKey ? 'Cmd+' : ''}${k}`; };
export const press = e => { for (const a of [...(K.get(keyOf(e)) ?? [])].sort((a, b) => (!!a.last - !!b.last) || (!!b.first - !!a.first))) if (!a.when || a.when()) { if (!a.off?.() && !(e.repeat && a.once)) a.f(e); return true; } return false; };
// What still waits for the next bar is taken back before anything that has happened is: Undo asks these first. Each says whether it had something to take back; asked with true it only says, and leaves it
export const WAITS = [], waiting = () => WAITS.some(asked), takeBack = () => WAITS.some(took); const asked = f => f(true), took = f => f(false);
window.__act = act;
