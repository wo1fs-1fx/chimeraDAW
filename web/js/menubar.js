// The menu bar of the Mac has its lines from host/main.mm, and each of them is a command of the table in acts.js. What a command is called can change (Lock, Unlock; Mute Track, Mute These Tracks), and some are on or off: each time a menu opens, it asks here for its lines, [what it is called, whether it is ticked].
import { all } from './acts.js';
window.__bar = ids => { const by = new Map(all().map(a => [a.id, a])); return ids.map(id => { const a = by.get(id); if (!a) return null; try { return [typeof a.name === 'function' ? a.name() : a.name, !!a.on?.()]; } catch { return null; } }); };
