// Our own patches: an instrument with its devices and its mix, to begin with. What is kept in one, and how it gets onto a track: host/patches.mm. The panel they are chosen in: patches.js.
//
// from: a sound that Auto Song plays (ours.js, stock.js), here with a bottom of its own, as nobody plays one under it. par: what else is turned, rack: other devices than it has there. kit: one of our drum kits. feel: what is done with its notes
// (Play, in engine/seq.h: arp, note value, octaves, how long, chord, strum, late, soft). Those without a head are devices and a mix alone, and go on any track.
// How loud each one is has been measured (tools/patches.mjs writes LEVEL), and its fader stands so that all of a group are alike: AT says how loud, in LUFS. up: what a kit or a chain needs besides, in dB, so that it is as loud as before.
import * as O from './stock.js'; import { SOUNDS, LEVELS } from './sounds.js';

export const GROUPS = ['Drums', 'Bass', 'Leads', 'Keys', 'Pads', 'Effects'], AT = { Bass: -12, Leads: -17, Keys: -18, Pads: -20 };
const MIX = { Drums: { level: -4.5, drive: .22, room: .08, crush: 0, space: .04 }, Bass: { duck: .5 }, Leads: { duck: .3, lowcut: 180, echo: .3, space: .26 }, Keys: { duck: .35, lowcut: 160, echo: .28, space: .24 }, Pads: { duck: .5, lowcut: 150, space: .3 }, Effects: {} }, tight = ['vise', 'A Little Tighter'], warm = ['hoof', 'Warm Tube'];
export const OURS = [
  { n: 'Iron Drums', g: 'Drums', kit: 'Iron', what: 'Hard and dry, for drum and bass', rack: [['anvil', 'Drum Bus']] },
  { n: 'Dusty Drums', g: 'Drums', kit: 'Crate', what: 'From a worn record, for breakbeat and hip-hop', rack: [['relic', 'Sunday Morning', { mix: .6 }], warm], up: 3.5 },
  { n: 'Club Drums', g: 'Drums', kit: 'Stamp', what: 'A round kick for every beat', rack: [['anvil', 'Smack', { mix: .6 }]] },
  { n: 'Trap Drums', g: 'Drums', kit: 'Gold', what: 'A long kick and sharp hats', rack: [tight] },
  { n: 'Broken Drums', g: 'Drums', kit: 'Wire', what: 'Crushed until they rattle', rack: [['hoof', 'Crushed Drums', { mix: .5 }], tight], up: 1.5 },
  { n: 'Sub Bass', g: 'Bass', head: 'serpent', what: 'Only the bottom, warm enough for small speakers', par: { wave: .02, detune: 0, sub: 1, cutoff: 160, reso: 0, wobble: 0, throat: 0, drive: 12, type: 5, glide: .05, release: .06, duck: .75 }, rack: [['hoof', 'Warm Tube', { tube: .65 }]] },
  { n: 'Reese Bass', g: 'Bass', from: 'Long Reese', what: 'Wide and restless: saws that drift apart', rack: [['ouroboros', 'Reese Drift'], ['goat', 'Billy']] },
  { n: 'Neuro Growl', g: 'Bass', from: 'Deep Growl', what: 'Growls and turns over, for neuro and dubstep' },
  { n: 'Slow Wobble', g: 'Bass', from: 'Fat Wobble', what: 'Opens and shuts on the beat' },
  { n: 'Talking Bass', g: 'Bass', from: 'Yoi', what: 'Says yoi, over and over', par: { sub: .7 } },
  { n: '808 Bass', g: 'Bass', from: 'Long 808', what: 'Long and round, a little torn at the edge' },
  { n: 'Acid Bass', g: 'Bass', from: 'Acid Drip', what: 'A filter that squeals', rack: [warm, ['goat', 'Billy']] },
  { n: 'Round Bass', g: 'Bass', from: 'Rubber', what: 'Short and soft, for house and garage' },
  { n: 'Wide Saws', g: 'Leads', from: 'Cold Light', what: 'A stack of saws from left to right', par: { detune: .4, chorus: .5, width: 1 }, rack: [['wings', 'Wide Open']] },
  { n: 'Whistle', g: 'Leads', from: 'Night Whistle', what: 'Thin and sliding, high above everything' },
  { n: 'Torn Lead', g: 'Leads', from: 'Burnt Wire', what: 'One hard voice through a hot tube' },
  { n: 'Plucks', g: 'Leads', from: 'Pins', what: 'Short and bright', par: { attack: .003, decay: .17, sustain: .06, release: .14, drive: 9 }, rack: [['anvil', 'Flat as a Plate', { mix: .5 }], tight] },
  { n: 'Glass Bells', g: 'Keys', from: 'Icicles', what: 'Small and cold, in a room of their own' },
  { n: 'Running Bells', g: 'Keys', from: 'Icicles', what: 'Hold a note and it climbs by itself', feel: [3, 13, 1, 70, 3, 0, 0, 0], par: { decay: .09 } },
  { n: 'Rave Chord', g: 'Keys', head: 'harpy', sound: 'Rave Stab', what: 'A whole chord under one key', feel: [0, 0, 0, 0, 3, 0, 0, 0], par: { sub: 0 }, rack: [['spire', 'Only a Room', { mix: .18 }], tight, ['wings', 'Wide Open', { dimension: .4 }]] },
  { n: 'Small Organ', g: 'Keys', from: 'Cellar Organ', what: 'Hollow and round, for house', par: { octave: 3, sub: 0 } },
  { n: 'Old Keys', g: 'Keys', from: 'Old Cassette', what: 'A tired keyboard on a worn tape' },
  { n: 'Warm Pad', g: 'Pads', from: 'Grey Light', what: 'Slow and soft, behind everything' },
  { n: 'Dark Choir', g: 'Pads', from: 'Choir Loft', what: 'Voices in a large hall' },
  { n: 'Slow Saws', g: 'Pads', from: 'Cold Air', what: 'Far away, and slow to come in', rack: [['wings', 'Wide Open', { dimension: .45 }]] },
  { n: 'Voice, Up Front', g: 'Effects', what: 'Clear, close and even', rack: [['scalpel', null, { lowcut: 95, af: 300, ag: -2.5, aq: 1, bf: 3400, bg: 2.5, bq: .8, hf: 10000, hg: 2 }], ['anvil', 'Gentle Hold']], par: { space: .12 } },
  { n: 'Voice, Far Away', g: 'Effects', what: 'At the other end of a cathedral', rack: [['scalpel', null, { lowcut: 220, highcut: 6500 }], ['anvil', 'Gentle Hold'], ['spire', 'Angels, Far Away', { mix: .6 }]], par: { echo: .2 } },
  { n: 'Old Radio', g: 'Effects', what: 'Small, thin and a little broken', rack: [['scalpel', 'Radio'], ['hoof', 'Warm Tube', { mix: .7 }], ['relic', 'Worn Out', { mix: .5 }]] },
  { n: 'Drum Group', g: 'Effects', what: 'Holds a whole kit together', rack: [['anvil', 'Drum Bus'], ['goat', 'Kid']] },
  { n: 'Wide and Soft', g: 'Effects', what: 'Moves to the sides, for keys and guitars', rack: [['ouroboros', 'Old Chorus'], ['wings', 'Out of Mono']], par: { space: .15 } }];
// Everything Auto Song plays is here as well, under the names it has there: what you liked in a song it wrote can go on a track of yours. LEVIATHAN's sounds and the live drums have places of their own (patches.js)
export const AUTO = [...Object.keys(O.KITS).filter(k => !O.KITS[k].live).map(k => ({ n: `${k} Kit`, g: 'Auto Song', of: 'Drums', kit: k, for: O.KITS[k].for })), ...[['Bass', O.BASS], ['Leads', O.LEADS], ['Pads', O.PADS]].flatMap(([of, l]) => l.filter(b => !b.deep).map(b => ({ n: b.n, g: 'Auto Song', of, from: b.n, for: b.for ?? [] })))];
export const LEVEL = {"Sub Bass":16,"Reese Bass":10.3,"Neuro Growl":4.5,"Slow Wobble":6.7,"Talking Bass":11.6,"808 Bass":13.5,"Acid Bass":8.6,"Round Bass":9.3,"Wide Saws":12.5,"Whistle":10.8,"Torn Lead":8.9,"Plucks":14.8,"Glass Bells":4.7,"Running Bells":4.1,"Rave Chord":9.5,"Small Organ":13.6,"Old Keys":17.4,"Warm Pad":9.7,"Dark Choir":-2.8,"Slow Saws":7.8,"Steel Jaw":3.9,"Deep Growl":4.5,"Long Reese":8.5,"Swarm Reese":13.6,"Wire Bite":11,"Fat Wobble":6.7,"Talker":11.5,"Yoi":11.5,"Coil":8.5,"Robot":12.8,"Acid Worm":13,"Undertow":12.8,"Cellar Organ":13.4,"Skank":12.3,"Dirty 808":11.4,"Blown Woofer":13.7,"Reverse Bass":10.5,"Screech":11.1,"Hearse":13.9,"Tugboat":11.8,"Rubber Boot":11.8,"Backchat":12.3,"Deep River":8.5,"Hollow Moon":15.6,"Long Slide":12.8,"Loose Floor":12.6,"Palm Mute":10.2,"Low Tuned":12.5,"Pinch":3.5,"Night Acid":13.4,"Boiler Hum":11.3,"Warm Front":10.6,"Silver Reese":13.8,"Rubber":9.3,"Low Tide":11.8,"Hollow Log":13,"Dial Tone":11.6,"Rumble":10.4,"Acid Drip":11,"Steam Hammer":11.6,"Iron Lung":11.8,"Rivet":13.1,"Drop Forge":10.1,"Long 808":13.5,"Cracked 808":9.1,"Sliding Glass":8.4,"Monk":12.6,"Amp in the Rain":12.4,"Slow Reese":9.4,"Tear Sheet":5.8,"Big Mouth":11.3,"Cold Light":12.3,"Vacuum":14,"Night Whistle":10.8,"Burnt Wire":8.9,"Hymn":0.6,"Reed":6.9,"Siren Song":2.4,"Paper Flute":7.5,"Pins":12.9,"Black Keys":19.1,"Acid Rain":12.5,"Icicles":4.4,"Saw Dust":17.3,"Old Cassette":18.6,"Telegraph":6,"Cold Air":7.4,"Grey Light":9.7,"Empty Church":2.1,"Glass Floor":11,"Slow Fog":10.9,"Choir Loft":-2.8,"Tin Organ":10.2};

const BY = new Map([...O.BASS, ...O.LEADS, ...O.PADS].map(b => [b.n, b])), sound = (k, n) => SOUNDS[k]?.find(q => q[0] === n);
// What a patch is made of, by name: { head, par, rack: [[device, preset, what else is turned]], curve }
export const parts = p => { const of = p.from ? BY.get(p.from) : p, head = p.kit ? 'hammer' : of.head, q = of.sound ? sound(head, of.sound) : null, g = p.of ?? p.g; return { head, par: { ...q?.[1], ...of.par, ...MIX[g], ...(p.from ? p.par : null) }, rack: p.rack ?? of.rack ?? [], curve: q?.[2] }; };
const fader = p => { const g = p.of ?? p.g; return p.kit || !AT[g] ? (MIX[g].level ?? 0) + (p.up ?? 0) : Math.round(Math.min(6, Math.max(-40, (LEVEL[p.n] ?? 0) + AT[g])) * 2) / 2; };
export const rackOf = (l, devs) => l.flatMap(([k, pre, more]) => { const d = devs.get(k); if (!d) return []; const q = pre ? sound(k, pre) : null, par = { ...q?.[1], ...more }, out = ['out', 'makeup'].find(z => d.spec.some(s => s.key === z)); if (pre && out && LEVELS[k]?.[pre]) par[out] = (par[out] ?? d.spec.find(s => s.key === out).def) + LEVELS[k][pre]; return [{ type: d.type, on: 1, pre: pre ?? '', par: d.spec.map(s => par[s.key] ?? s.def), ...(q?.[2] ? { st: q[2] } : {}) }]; });
// As it lies in a file, and as the host puts it on a track. types, devs: what the app says there is, by name. kit: the eight sounds of one of our kits
export const made = (p, { types, devs, kit }) => { const q = parts(p), t = types.get(q.head ?? 'track'), par = { ...q.par, level: fader(p) }; return { type: t.type, par: t.spec.map(s => par[s.key] ?? s.def), rack: rackOf(q.rack, devs), sound: p.n, ...(q.curve ? { curve: q.curve } : {}), ...(p.feel ? { feel: p.feel } : {}), ...(p.kit ? { pads: kit(p.kit) } : {}) }; };
