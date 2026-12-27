// The drums of BRONTES: fifty-four single ones and six kits of eight, as the lines that levitext.js and engine/deep.h read. No canvas in here and nothing that has to be learned first, so node runs it as well; tests/levikits.mjs holds every line to both readers and to the voice.
// The first three kits and the first twenty-eight drums were kept by ear. They all say soft=0, for they were heard without Soft Hits: with them a ghost note goes duller and shorter, and would be another sound than the one that was chosen. The rest of a line is what that drum needs beside the usual places of its kind.
// A line says how a drum sounds and not how loud it stands beside the others, for a kick that is turned down inside its line is another kick. So a level goes along, in dB. It belongs to the pad, as with the kits of samples (kitPads in score.js). In a kit it is what makes every lane stand to the others, and the kits to each other, as they did when they were kept, and all of it
// is as loud as it can be without a single stroke that reaches 0 dBFS.
//
//   KITS, DRUMS                    the data. n name, k kind, g level in dB, t the words behind the kind; a kit: what it is for, on its eight drums, g and ch as the pads want them, up what the track's fader needs besides to be as loud as HAMMER's own drums on the same beat (as in patchbook.js)
//   drumOf(name) ofKind(kind)      one drum, and those of a kind for a list          HOME: the lane a kind belongs on
//   kitLine(kit) kitPads(kit)      a kit goes on in one step of Undo: {c: 'many', list: [{c: 'deep', h, all: kitLine(k)}, {c: 'pads', h, echo: 1, list: kitPads(k)}]}. Its line names no Drive, Crush or Room, and that means none of them
//   drumWords(name, lane)          one drum on one lane, as an edit: {c: 'deep', h, t}, and beside it {c: 'pads', h, echo: 1, list: [{i: lane, fr: 0, g: levelFor(name, lane, pad.g, was)}]}
//   levelFor(name, lane, g, was)   the level its pad gets. g: where the pad stands, was: the name of the drum that is on it now; what a hand has turned up or down since that one came stays. If a sample lies there, that level was the sample's: levelFor(name, lane) alone, and fresh: 1, f: '' beside it, or the sample would still lie under the drum
//   kitOf(line)                    which of our kits a line is, or '': for the tick in the list
const drum = (n, k, g, t) => Object.freeze({ n, k, g, t }), kit = (n, what, on, g, ch, up) => Object.freeze({ n, what, on, g, ch, up });
export const HOME = Object.freeze({ Kick: 0, Snare: 1, Clap: 2, Hat: 3, OpenHat: 4, Shaker: 4, Ride: 5, Tom: 6, Rim: 7 }); const STAND = [0, 0, -5, -13, -13, -15, -4, -9];          // how far under the kick each lane peaks, stroke for stroke

export const DRUMS = Object.freeze([          // the twenty-eight that were kept
  drum('Hammer Blow', 'Kick', -.7, 'tune=49 dive=2.02 fall=27 hold=60 decay=8.8 drive=0 knock=5.6 snap=1.5 noise=-22 color=840 tail=95 width=.8 soft=0'),
  drum('Far Gate', 'Kick', .4, 'tune=44 dive=1.71 fall=91 hold=81 decay=98 drive=2 knock=5.3 snap=3.9 noise=-26 color=1200 tail=390 width=.41 soft=0'),
  drum('Struck Anvil', 'Kick', -2.1, 'tune=77 dive=1.56 fall=20 hold=70 decay=30 drive=2 knock=5.3 snap=2.3 noise=-3 color=3500 tail=27 width=.56 soft=0'),
  drum('Low Door', 'Kick', .4, 'tune=53 dive=1.61 fall=25 hold=72 decay=9.8 knock=.5 snap=1.6 noise=-34 color=10000 tail=61 width=.36 soft=0'),
  drum('Cellar Step', 'Kick', .1, 'tune=58 dive=1.55 fall=26 hold=100 decay=9.7 drive=2 knock=1.8 snap=1.1 noise=-19 color=760 tail=100 width=.58 soft=0'),
  drum('Chain Drop', 'Kick', -3.6, 'tune=59 dive=1.73 fall=57 hold=150 decay=8.3 knock=4.5 snap=2.4 noise=3 color=5500 tail=36 width=.21 soft=0'),
  drum('Iron Boot', 'Kick', -3.2, 'tune=53 dive=1.95 fall=42 hold=92 decay=23 drive=0 knock=5.9 snap=1.8 noise=-2 color=3400 tail=20 width=.3 soft=0'),
  drum('Split Oak', 'Snare', 2, 'tune=216 dive=.04 hold=6 decay=35 drive=12 knock=0 snap=5 noise=-7 color=1300 tail=7 stay=74 swell=-21 floor=520 top=12000 width=.02 rise=.4 soft=0'),
  drum('Thin Ice', 'Snare', -.9, 'tune=199 dive=.05 fall=5.6 hold=6 decay=14 drive=1 knock=0 snap=5 noise=-15 color=1400 tail=96 stay=12 swell=-33 floor=60 top=12000 width=1.21 rise=.4 soft=0'),
  drum('Wet Stone', 'Snare', -2.5, 'tune=155 dive=1.84 fall=9.5 hold=6 decay=51 drive=2 knock=0 snap=5 noise=-1 color=1400 tail=57 stay=10 swell=-29 floor=170 top=12000 width=.63 rise=.4 soft=0'),
  drum('Bolt', 'Snare', .3, 'tune=221 dive=.06 fall=8.7 hold=6 decay=22 drive=6 knock=0 snap=5 noise=1 color=820 tail=9.6 stay=3.7 swell=-18 floor=62 top=12000 width=.2 rise=.4 soft=0'),
  drum('Coal Hatch', 'Snare', -.9, 'tune=186 dive=.07 fall=22 hold=6 decay=40 drive=3 knock=0 snap=5 noise=-6 color=1100 tail=43 stay=87 swell=-38 floor=380 top=12000 width=.23 rise=.4 soft=0'),
  drum('Tin Roof', 'Snare', 1.8, 'tune=178 dive=1.13 fall=6.7 hold=6 decay=20 drive=15 knock=0 snap=5 noise=2 color=1100 tail=8.3 stay=2.5 swell=-20 floor=110 top=12000 width=.35 rise=.4 soft=0'),
  drum('Dry Twig', 'Snare', .9, 'tune=226 dive=.26 fall=8.8 hold=6 decay=18 drive=6 knock=0 snap=5 noise=-7 color=1700 tail=10 stay=2.9 swell=-16 floor=300 top=12000 width=.46 rise=.4 soft=0'),
  drum('Rain Gutter', 'Snare', -2, 'tune=198 dive=.03 fall=6.3 hold=6 decay=23 drive=0 knock=0 snap=5 noise=-9 color=1600 tail=100 stay=3.7 swell=-33 floor=60 top=12000 width=.23 rise=.4 soft=0'),
  drum('Broken Slate', 'Clap', -3.2, 'tune=944 dive=.05 fall=12 decay=17 drive=0 noise=7 color=1000 tail=36 stay=7.8 swell=-20 floor=590 width=.58 soft=0'),
  drum('Loose Rivet', 'Hat', -.9, 'drive=5 noise=-11 color=7900 tail=24 stay=13 swell=-32 narrow=3.7 top=19000 width=.05 soft=0'),
  drum('Sand Tray', 'Hat', -1.5, 'drive=0 noise=-19 color=3400 tail=42 stay=1.1 swell=-36 metal=.09 narrow=.32 top=12000 width=.7 soft=0'),
  drum('Spark', 'Hat', -1.5, 'drive=0 noise=-18.5 color=3400 tail=8.2 stay=4.3 swell=-39 metal=.13 narrow=.41 top=16000 width=.64 soft=0'),
  drum('Kettle Lid', 'OpenHat', -1.9, 'drive=2 color=2800 stay=1.3 swell=-36 metal=.02 narrow=.38 top=20000 width=.27 soft=0'),
  drum('Pebble Box', 'Shaker', -.6, 'drive=3 stay=1.4 metal=.04 narrow=1.7 top=20000 soft=0'),
  drum('Copper Dish', 'Ride', 0, 'drive=5 color=10000 tail=71 stay=8.6 swell=-32 narrow=.58 width=.16 soft=0'),
  drum('Keg Roll', 'Tom', -2.7, 'tune=98 decay=110 soft=0'),
  drum('Empty Cask', 'Tom', -2.7, 'tune=70 fall=90 hold=60 decay=240 noise=-28 tail=150 width=.5 soft=0'),
  drum('Fence Post', 'Tom', -3.1, 'tune=120 fall=35 hold=25 decay=60 knock=3 noise=-18 soft=0'),
  drum('Gate Pin', 'Rim', -1.4, 'tune=440 soft=0'),
  drum('Cold Nail', 'Rim', -2.2, 'tune=350 decay=18 color=2200 tail=30 width=.5 soft=0'),
  drum('Thimble', 'Rim', -.6, 'tune=520 decay=8 drive=10 color=4200 tail=5 soft=0'),
  // fourteen that came later and are other sounds: none is nearer than .16 to any other drum in here, by a measure that puts two handfuls of strokes of one and the same drum .02 apart. They do have Soft Hits
  drum('Oak Beam', 'Kick', .5, 'tune=61 fall=20 hold=45 decay=40 drive=2 knock=3.1 snap=2.6 noise=-27 narrow=.31'),
  drum('Boat Hull', 'Kick', .1, 'tune=57 dive=1.7 fall=25 hold=85 decay=25 knock=3.4 snap=.8 noise=-29 narrow=.2 width=.6 rise=3'),
  drum('Grain Sack', 'Kick', .1, 'tune=63 dive=1.4 fall=21 hold=90 decay=5.7 drive=0 knock=.41 noise=-37 rise=.3'),
  drum('Mill Stone', 'Kick', -.3, 'tune=47 fall=82 hold=190 drive=3 knock=5 snap=3.6 noise=-2 color=4100 tail=69 narrow=1.1 top=9800 width=.15 rise=10'),
  drum('Oil Drum', 'Kick', -.5, 'tune=76 dive=1.5 fall=20 decay=64 drive=2 knock=6 noise=3 color=13000 narrow=.69 top=6100 width=.21 rise=1.3'),
  drum('Trap Door', 'Snare', 1.3, 'tune=145 dive=.55 fall=50 hold=60 decay=5 snap=3 noise=4 tail=14 swell=-6 floor=800 narrow=.85 rise=6 when=65'),
  drum('Axe Handle', 'Snare', .6, 'tune=220 dive=.04 knock=4 color=800 tail=12 swell=-11 floor=80 narrow=.25 width=.18 when=50 cut=105'),
  drum('Picket Fence', 'Snare', .1, 'tune=215 dive=.5 decay=10 drive=4 knock=1.2 color=1400 tail=17 swell=-10 floor=350 narrow=.95 width=.55'),
  drum('Barrel Stave', 'Snare', .7, 'tune=215 dive=.06 hold=40 knock=5 noise=-4 color=1300 tail=15 stay=55 width=.04 cut=115'),
  drum('Key Ring', 'Hat', .6, 'drive=11 noise=-12 color=7000 tail=28 stay=7.6 swell=-15 floor=6000 metal=.24 narrow=2.3 width=.058 when=19'),
  drum('Tent Peg', 'Hat', 3.1, 'noise=-12 color=10000 tail=5.2 stay=16 floor=890 narrow=4 width=.13'),
  drum('Tin Cup', 'OpenHat', .8, 'drive=12 color=7500 tail=37 swell=-17 floor=800 metal=.19 when=63 cut=140'),
  drum('Nail Jar', 'Shaker', -1.4, 'noise=-12 floor=2100 metal=.32 width=.08'),
  drum('Brass Plate', 'Ride', .8, 'noise=-24 color=5400 tail=46 stay=6.9 swell=-15 floor=2800 metal=.31 narrow=.4 top=12000 width=.067 when=130'),
  // twelve for slow and heavy songs: shorter, darker and rougher, the kick and the snare after half-time drums that were measured
  drum('Coffin Lid', 'Kick', 0, 'tune=53 dive=1.6 fall=31 hold=84 decay=13 drive=3 knock=1.8 snap=4.6 noise=-7 color=5000 tail=18 stay=1.5 floor=1300 narrow=.4 top=11000 width=.2 rise=1.6'),
  drum('Sinkhole', 'Kick', .3, 'tune=46 dive=1.7 fall=44 hold=120 decay=62 drive=3 knock=3.4 snap=2.6 noise=-9 color=3400 tail=14 stay=1 floor=900 narrow=.45 top=9000 width=.15 rise=1.2'),
  drum('Slab', 'Snare', -.6, 'tune=199 dive=.09 fall=7 hold=29 decay=7 drive=2 knock=1.7 snap=.9 noise=-11 color=1400 tail=46 stay=22 swell=-19 floor=260 narrow=.33 top=11000 width=.45 rise=2 when=135 skin=-4 second=1.39'),
  drum('Quarry', 'Snare', -1.8, 'tune=172 dive=.35 fall=18 hold=46 decay=30 drive=5 knock=2 snap=1.4 noise=-5 color=1150 tail=120 stay=46 swell=-13 floor=240 narrow=.26 top=9500 width=.75 rise=1.6 when=95 skin=-9 second=1.52'),
  drum('Breeze Block', 'Snare', 1.8, 'tune=228 dive=.2 fall=9 hold=18 decay=9 drive=9 knock=1.2 snap=1.2 noise=-4 color=1900 tail=24 stay=34 swell=-9 floor=420 narrow=.3 top=10500 width=.6 rise=.8 when=48 cut=150 skin=-8 second=1.7'),
  drum('Gravel Slap', 'Clap', .8, 'tune=620 drive=4 noise=4 color=1250 tail=44 stay=12 swell=-9 floor=320 narrow=.3 top=9000 width=.7 when=26'),
  drum('Dry Bone', 'Hat', -3.6, 'drive=8 noise=-12 color=5800 tail=20 stay=6 swell=-24 floor=2400 metal=.2 narrow=.9 top=12500 width=.2'),
  drum('Sandpaper', 'Hat', -4.2, 'drive=2 noise=-13 color=4600 tail=34 stay=3 swell=-20 floor=1800 metal=.03 narrow=.55 top=11000 width=.45 when=38'),
  drum('Rusty Hinge', 'OpenHat', .6, 'drive=9 color=4800 tail=92 stay=8 swell=-26 floor=1500 metal=.34 narrow=.7 top=11500 width=.35 cut=260'),
  drum('Drain Cover', 'Ride', -7, 'drive=6 color=3900 tail=85 stay=5 swell=-24 floor=1700 metal=.46 top=11000 width=.2'),
  drum('Spade', 'Tom', -1.4, 'tune=84 dive=.8 fall=48 hold=46 decay=95 drive=4 knock=2 noise=-20 color=1200 tail=40 width=.4'),
  drum('Padlock', 'Rim', -.4, 'tune=310 dive=.1 decay=26 drive=9 noise=-13 color=2600 tail=16 width=.2 skin=-6 second=2.76'),
]);
export const KITS = Object.freeze([
  kit('First Thunder', 'Tight and dry, for two-step', ['Hammer Blow', 'Split Oak', 'Broken Slate', 'Loose Rivet', 'Kettle Lid', 'Copper Dish', 'Keg Roll', 'Gate Pin'], [-.9, 1.8, -3.4, -1, -2.1, -.2, -2.8, -1.6], [0, 0, 0, 1, 1, 0, 0, 0], -.3),
  kit('Far Thunder', 'A long kick and a wide, thin snare, for half-time', ['Far Gate', 'Thin Ice', 'Wet Stone', 'Sand Tray', 'Kettle Lid', 'Copper Dish', 'Empty Cask', 'Cold Nail'], [0, -1.3, -9.3, -1.9, -2.3, -.6, -3.1, -2.7], [0, 0, 0, 1, 1, 0, 0, 0], .4),
  kit('Dry Thunder', 'A hard tick, a dark snare and a shaker, for rollers', ['Struck Anvil', 'Bolt', 'Broken Slate', 'Spark', 'Pebble Box', 'Copper Dish', 'Fence Post', 'Thimble'], [-1.8, .6, -2.9, -1.1, -.3, .5, -2.8, -.3], [0, 0, 0, 0, 0, 0, 0, 0], 1.6),
  kit('Second Thunder', 'A low snare that strikes twice, for broken beats', ['Oak Beam', 'Trap Door', 'Axe Handle', 'Key Ring', 'Tin Cup', 'Brass Plate', 'Oil Drum', 'Tent Peg'], [-.7, .2, -5.6, -.6, -.3, -.3, -5.6, 7.1], [0, 0, 0, 1, 1, 0, 0, 0], .1),
  kit('Grave Thunder', 'Short, dry and heavy, for half-time', ['Coffin Lid', 'Slab', 'Gravel Slap', 'Dry Bone', 'Rusty Hinge', 'Drain Cover', 'Spade', 'Padlock'], [-.1, -.7, .7, -3.7, .5, -7.1, -1.5, -.5], [0, 0, 0, 1, 1, 0, 0, 0], 1.4),
  kit('Low Thunder', 'A deep kick and a big, wide snare, for dubstep and riddim', ['Sinkhole', 'Quarry', 'Breeze Block', 'Sandpaper', 'Rusty Hinge', 'Drain Cover', 'Spade', 'Padlock'], [.2, -1.9, -3.3, -4.3, .5, -7.1, -1.5, -.5], [0, 0, 0, 1, 1, 0, 0, 0], -1.8),
]);

const BY = new Map(DRUMS.map(d => [d.n, d])), tenth = v => Math.round(v * 10) / 10; export const drumOf = n => BY.get(n) ?? null, ofKind = k => DRUMS.filter(d => d.k === k);
export const drumWords = (n, lane) => { const d = BY.get(n); return d ? [`kind=${d.k}`, `name='${d.n}'`, ...d.t.split(' ')].map(w => `${lane}.${w}`).join(' ') : ''; };
export const kitLine = k => `kit1 ${k.on.map(drumWords).join(' ')}`;
// fresh, f, fr: a sample that lay on the pad goes, as with HAMMER's own drums in the list of kits. HAMMER's drums go through its tube, and so their sum never gets over 0 dBFS; a kit's lanes don't, and theirs does: by up to 4 dB on a beat, by 9.5 with all eight pads at once. Nothing on the track may cut that off. The patch book leaves room for it (its drums stand at -4.5 dB, and up is on top of that)
export const kitPads = k => k.on.map((_, i) => ({ i, fresh: 1, f: '', fr: 0, g: k.g[i], ch: k.ch[i] }));
const own = (n, lane) => { const d = BY.get(n); return d ? d.g + STAND[lane] - STAND[HOME[d.k]] : 0; };          // a snare that doubles the clap stands where a clap would. HAMMER's own drums, and those with a name nobody here knows, stand at 0
export const levelFor = (n, lane, g = 0, was = '') => tenth(g + own(n, lane) - own(was, lane));
const untuned = l => l.replace(/ 0\.tune=\S+/, ''); export const kitOf = line => { const l = untuned(line.replace(/^kit1(?: (?:drive|crush|room)=\S+)+/, 'kit1')); return KITS.find(k => untuned(kitLine(k)) === l)?.n ?? ''; };          // Drive, Crush and Room of the whole kit stand in front, and turning them makes no other kit of it. Nor does a kick on another note: a song tunes it to its key (kitWords in score.js)
