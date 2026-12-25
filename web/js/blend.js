// From one song to the next while the music plays, both of them on one beat: what the app says about it (host/ghost.mm), for every page that shows it.
import { M, on } from './net.js'; import { SHOW } from './views.js';
// s: how far it is. '' nothing is going on; 'sent' we have asked; 'get' the old song is being taken over by an engine of its own; 'take', 'hold', 'land' the new one takes its seat; 'on' both can be heard; 'leave', 'end' the old one goes. An Undo is none of that, though the app needs a moment until the song that never stopped is back in its place.
// next: something else is on its way already. kind: how (engine/desk.h, BlendKind). from, mid, end: beats, as the engine counts them: where it begins, where the low end changes hands, where the old one is gone. rel: how many beats of the old one go by in one of the new one
export const BL = { s: '', next: false, kind: 0, from: 0, mid: 0, end: 0, rel: 1 }, KIND = { SLOW: 0, BUILD: 1, DOUBLE: 2, ECHO: 3, BRAKE: 4, CUT: 5 }, LENGTHS = [0, 2, 4, 8, 16];
on('blend', m => { BL.s = m.back ? '' : m.s; BL.next = !!m.next && !m.back; if (m.s === 'on') { BL.kind = m.kind; BL.from = m.from; BL.mid = m.mid; BL.end = m.end; BL.rel = m.rel; } });
// How many bars it takes. 0: it cuts over on the next bar. And in which way it goes over (KIND), if it isn't cut
export const bars = () => LENGTHS.includes(SHOW.mix) ? SHOW.mix : 8, ways = () => SHOW.way > 0 && SHOW.way < KIND.CUT ? SHOW.way : KIND.SLOW;
// Is there something on its way that can't be heard yet? And how far along are the two of them, from 0 to 1?
export const coming = () => BL.next || (BL.s !== '' && BL.s !== 'on' && BL.s !== 'leave' && BL.s !== 'end') || (BL.s === 'on' && M.beat < BL.from), along = () => BL.s === 'on' ? BL.end > BL.from ? Math.min(1, Math.max(0, (M.beat - BL.from) / (BL.end - BL.from))) : M.beat >= BL.from ? 1 : 0 : BL.s === 'leave' || BL.s === 'end' || BL.s === '' ? 1 : 0;
