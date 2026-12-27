// The ready-made songs: what lies on the shelf of the DJ page (djshelf.js). Every one of them is the same song each time, on every Mac, so it has a name, and its key can stand on its card.
//
// Three were written by hand, note by note (songs.js). The others the app's composer wrote (score.js): of a few hundred of its songs these are the ones whose parts sit best beside each other, by measure. A song is told by its style, its dice (salt), how hard it goes and its key, and by the
// rules it was written by (BY). When the composer learns something new it goes by newer rules, and these stay as they are. No window in here, so tests/readymade.mjs can write them all down in a second.
import { WRITTEN } from './songs.js'; import { paceOf } from './maker.js';
export const BY = 4, SCALE = ['minor', 'phrygian', 'harmonic minor'];
// n: its name. what: one line on what one hears. root: its key, 0 is C. energy: how hard it goes, 0 to 1
const S = (n, style, salt, energy, root, scale, what) => ({ n, style, salt, energy, root, scale, bpm: paceOf({ style }), what }), H = (w, what) => ({ n: w.n, style: w.style, root: w.root, scale: w.scale, bpm: w.bpm, what, W: w });
export const READY = [
  { id: 'djra0', name: 'WRITTEN BY HAND', all: 'ALL THREE', tip: 'All three of them into the crate', hand: true, l: WRITTEN.map(w => H(w, w.what)) },
  { id: 'djra1', name: 'DRUM AND BASS', all: 'ALL TEN', tip: 'All ten of them into the crate', l: [
    S('Wet Basement', 'roll', 102, .69, 3, 0, 'A roller: a reese that never dries, and a hymn behind it'),
    S('Last Bus Home', 'roll', 120, .55, 2, 1, 'A patient roller: one bass talks, the other breathes'),
    S('Wrong Voltage', 'neuro', 116, .67, 7, 0, 'Neurofunk that snaps shut, tears open and falls into a hole'),
    S('Bad Wiring', 'neuro', 106, .57, 5, 1, 'Neurofunk: hard chops out of a long, dark reese'),
    S('Elephant Stairs', 'half', 119, .58, 2, 1, 'Half-time: a deep wobble, and somebody talks with a full mouth'),
    S('Angry Landlord', 'half', 130, .65, 6, 1, 'Half-time that digs and knocks, and a siren far behind it'),
    S('Loose Gravel', 'step', 114, .73, 7, 1, 'Rolling half-time: steps go down, and a throat is full of stones'),
    S('Rope Burn', 'jump', 103, .66, 6, 1, 'Jump up: stabs that climb, over a gritty reese'),
    S('Loose Teeth', 'break', 107, .94, 6, 1, 'Chopped breaks at full force, and a reese that is torn open'),
    S('Sunken Road', 'deep', 105, .6, 3, 2, 'Deep and sparse, with a drowned piano and a slow yawn')] },
  { id: 'djra2', name: 'DUBSTEP AND RIDDIM', all: 'ALL TEN', tip: 'All ten of them into the crate', l: [
    S('Rusted Swing', 'riddim', 109, .88, 6, 1, 'Riddim: chains dragged in step, six dull blows and a rusty saw'),
    S('Escalator Down', 'riddim', 110, .85, 2, 1, 'Riddim that digs, and goes down floor by floor'),
    S('Swamp Machine', 'riddim', 115, .7, 6, 1, 'Riddim with a big jaw, and something breathes under the mud'),
    S('Forehead', 'riddim', 125, .8, 5, 1, 'Riddim: six dull blows in a bar, and a church bell'),
    S('Pothole', 'riddim', 128, .71, 3, 0, 'Riddim: a flat tire, and an iron duck that quacks back'),
    S('Diesel Lullaby', 'dubstep', 101, .72, 3, 1, 'Dubstep with a fat wobble, and a mouth that answers it'),
    S('Night Dentist', 'dubstep', 117, .64, 3, 1, 'Dubstep that is nothing but mouths, and a bell behind them'),
    S('Cold Start', 'dubstep', 118, .61, 6, 1, 'Dubstep: the plain old wobble, and an engine that coughs'),
    S('Slow Avalanche', 'dubstep', 126, .77, 5, 1, 'Dubstep that falls: a shout, a gurgle and a heavy dive'),
    S('Garage Door', 'dubstep', 127, .74, 4, 0, 'Dubstep made of chains, iron and a brass stab')] },
  { id: 'djra3', name: 'SLOWER AND STRANGER', all: 'ALL TEN', tip: 'All ten of them into the crate', l: [
    S('Conveyor Belt', 'industrial', 108, .91, 2, 1, 'Industrial at full force: rivets, and an engine that coughs'),
    S('Night Foundry', 'industrial', 113, .76, 5, 0, 'Industrial: a forge, an iron lung and an elevator that falls'),
    S('Black Ice', 'trap', 121, .92, 5, 2, 'Trap with cracked 808s, a rusty bell and a hymn'),
    S('Nobody Knocked', 'drill', 112, .79, 4, 1, 'Drill with a drowned piano and a bass that slides'),
    S('Trunk Rattle', 'phonk', 104, .63, 5, 1, 'Phonk with a dirty bell and a blown woofer'),
    S('Strobe Cellar', 'techno', 129, .68, 4, 0, 'Warehouse techno: a long rumble, hard chops and a hoover'),
    S('Pallbearers', 'march', 122, .89, 2, 2, 'A funeral march under a church bell'),
    S('Jackhammer', 'core', 132, .59, 5, 1, 'Hardcore at 180: a hoover over a bass that kicks back'),
    S('Side Street', 'garage', 123, .86, 7, 0, 'Garage with a cellar organ, and a lot of sub'),
    S('Power Cut', 'ambient', 124, .83, 3, 1, 'No hurry at all: bowed iron, a drowned piano and pebbles')] },
];
