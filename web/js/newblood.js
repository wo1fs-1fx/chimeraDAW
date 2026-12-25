// New blood: what our band plays in the five remixes that came with 0.13, Jump Up, Liquid, Trap, Breakdown and Techno. Each has a beat, a kit, basses and lines of its own.
// All of it belongs to its remix (`only`): no other remix and no Auto Song ever comes across it, and so nothing that was there before has changed by a hair. The lists it is added to are in
// ours.js, score.js, maker.js, grooves.js and remix.js. How a line is written is said at the top of ours.js.
const _ = '. . . . . . . . . . . . . . . .';
// ---------------------------------------------------------------- the styles: id, name, its two beats. They are not in Auto Song's menu
export const STYLES = [['hop', 'Jump Up', ['Jump up, hopping', 'Jump up, both feet']], ['silk', 'Liquid', ['Soft and fast', 'Soft and fast, rolling']], ['slide', 'Trap', ['Trap, sliding', 'Trap, restless']], ['chug', 'Breakdown', ['Breakdown', 'Breakdown, double kick']], ['rumble', 'Techno', ['Techno', 'Techno, rumbling']]];
// Which of the old moods each takes after where it has nothing of its own; and the ones without a break under their drums
export const AFTER = { hop: 'jump', silk: 'roll', slide: 'half', chug: 'half', rumble: 'jump' }, BARE = ['slide', 'chug', 'rumble'];
// What the sine under the bass does there
export const SUBS = { silk: { glide: .08, release: .10, duck: .7 }, slide: { glide: .15, release: .14, duck: .6 }, rumble: { release: .05, duck: .92 } };

// ---------------------------------------------------------------- the beats. kick, snare, clap, hat, open hat, ride, tom, rim
export const BUSY = { 'Jump up, hopping': .34, 'Jump up, both feet': .6, 'Soft and fast': .38, 'Soft and fast, rolling': .62, 'Trap, sliding': .38, 'Trap, restless': .64, Breakdown: .3, 'Breakdown, double kick': .62, Techno: .34, 'Techno, rumbling': .62 };
export const GROOVES = ['From the newer remixes', [
  ['Jump up, hopping', ['X.........x.....|X..x......x.....', '....X.......X...|....X.......X..g', '....o.......o...', 'x.-.x.-.x.-.x.-.', '..x...x...x...x.', '', '', '.......g..-.....|......-....g..-.']],
  ['Jump up, both feet', ['X..x......x..x..|X..x..x...x.....', '....X.......X...|....X.......X.gg', '....x.......x...', 'x.xxx.xxx.xxx.xx', '..x...x...x...x.', '', '', '..-..-....-..-..']],
  ['Soft and fast', ['X.........x.....|X.........x..o..', '....X..-....X...|....X..-.-..X..g', '', 'o-x-o-x-o-x-o-x-', '................|..............-.', 'o...o...o...o...', '', '..-....-..-....-']],
  ['Soft and fast, rolling', ['X.....o...x.....|X..o......x...o.', '....X..g.-..X..g|....X.g..-..X.-g', '', 'x-ox-ox-x-ox-ox-', '......-.........|..............-.', 'o.-.o.-.o.-.o.-.', '', '...-..-....-..-.']],
  ['Trap, sliding', ['X......x..x.....|X..x..........x.', '........X.......', '........x.......', 'x..x..x.x..x..x.|x..x..x2x..x.3x4', '................|......o.........', '', '', '......g....g..g.|...g..g...g.....']],
  ['Trap, restless', ['X..x......x..x..|X.....x..x....x.', '........X.....g.|....g...X......g', '........x.......|........x.......', 'x..x.2x.x..x.4x.|x.3.x..x.2x..x44', '..............o.|......o.........', '', '', '..g..g.....g..g.|...g......g..g..']],
  ['Breakdown', ['X..X..X...X...X.|X..X..X...X.XX..', '........X.......', '........o.......', '', '', 'X...X...X...X...', '', '']],
  ['Breakdown, double kick', ['X..XX.X...X.X.XX|X..XX.X.X.XXXXXX', '........X.......|........X.....X.', '........x.......', '', '', 'X...X...X...X...', '', '..............g.|..g.........g...']],
  ['Techno', ['X...X...X...X...', '', '....o.......o...', '-.o-.-o--.o-.-o-', '..X...X...X...X.', '', '', '...x..x..x..-...|..x..x..-..x..x.']],
  ['Techno, rumbling', ['X...X...X...X...', '............-...|............-..-', '....x.......x...', 'xo-oxo-oxo-oxo-2', '..X...X...X...X.', 'x.o.x.o.x.o.x.o.', '.-g..-g..-g..-g.', '...x..x..x..x...|x..x..x..x..x..x']],
]];

// ---------------------------------------------------------------- the kits. from: whose sound every lane takes, out of the kits the app has made. hz: the note the kick settles on. g: how much each lane is turned up or down
export const KITS = {
  Boots: { hz: 54, for: ['hop'], only: 1, from: ['Iron Kick', 'Wire Snare', 'Velvet Clap', 'Ice Hat', 'Iron Open Hat', 'Rust Ride', 'Wire Tom', 'Velvet Block'], g: [.5, .5, 1, 1, 1, 0, 0, -1] },
  Satin: { hz: 49, for: ['silk'], only: 1, from: ['Grave Kick', 'Velvet Snare', 'Grave Clap', 'Velvet Hat', 'Velvet Open Hat', 'Grave Ride', 'Grave Tom', 'Grave Block'], g: [0, 0, 0, 1, 0, 1, 0, -3] },
  Alley: { hz: 48, for: ['slide'], only: 1, from: ['Bone Kick', 'Ice Snare', 'Tomb Clap', 'Ice Hat', 'Velvet Open Hat', 'Ice Ride', 'Tomb Tom', 'Iron Rim'], g: [.5, 1, 4, 5.5, 2.5, 0, 0, -1] },
  Slab: { hz: 52, for: ['chug'], only: 1, from: ['Wire Kick', 'Tomb Snare', 'Riot Clap', 'Rust Hat', 'Iron Open Hat', 'Trash Crash', 'Tomb Tom', 'Rust Chain'], g: [1.5, 1.5, 3, 0, 0, 5, 1, 0] },
  Boiler: { hz: 48, for: ['rumble'], only: 1, from: ['Bone Kick', 'Velvet Snare', 'Grave Clap', 'Wire Hat', 'Rust Open Hat', 'Iron Ride', 'Grave Tom', 'Rust Chain'], g: [1.5, 0, 5, 1, 3, 1, -2, 0] },
};

// ---------------------------------------------------------------- the basses. The sub is a track of its own, as everywhere
const tight = ['vise', 'A Little Tighter'], warm = ['hoof', 'Warm Tube'], wide = ['wings', 'Just the Edges'];
export const BASS = [
  { n: 'Tugboat', head: 'behemoth', up: 0, lead: 1, more: .5, bright: .5, for: ['hop'], only: 1, par: { wavea: 0, posa: .55, waveb: 2, posb: .7, blend: .45, swarm: .14, jaw1: 4, cutoff: 290, reso: .46, jaw2: 0, cutoff2: 520, reso2: .3, route: .4, drive: 26, type: 0, wobble: 2.3, wpos: -.35, rate: 7, shape: 0, glide: .07 }, rack: [warm, tight] },
  { n: 'Rubber Boot', head: 'behemoth', up: 0, lead: .9, more: .7, bright: .6, for: ['hop'], only: 1, par: { wavea: 0, posa: .5, waveb: 9, posb: .22, blend: .4, swarm: .1, jaw1: 0, cutoff: 230, reso: .5, jaw2: 5, cutoff2: 520, reso2: .4, route: .4, drive: 24, type: 0, wobble: 3.4, wpos: .2, rate: 10, shape: 3 }, rack: [warm, tight] },
  { n: 'Backchat', head: 'basilisk', up: 0, lead: .3, more: 1, bright: .9, for: ['hop'], only: 1, par: { coil: 0, r2: 1, l2: .55, r3: 3, l3: .3, r4: 1, l4: .2, fb: .05, gaze: .26, wobble: .5, throat: .85, vowel: .15, wvow: .75, rate: 10, shape: 1, cutoff: 1500, reso: .3, wcut: 1.6, swarm: .12, drive: 16, type: 0 }, rack: [warm, tight] },
  { n: 'Deep River', head: 'serpent', up: 0, lead: 1, more: .3, bright: .2, for: ['silk'], only: 1, par: { wave: .02, detune: .18, cutoff: 520, reso: .12, wobble: .9, rate: 3, shape: 0, throat: .04, drive: 7, type: 5, glide: .09, release: .14 }, rack: [wide] },
  { n: 'Hollow Moon', head: 'basilisk', up: 0, lead: .8, more: .8, bright: .3, for: ['silk'], only: 1, par: { coil: 0, r2: 1, l2: .35, r3: 3, l3: .16, r4: 1, l4: .1, fb: 0, gaze: .16, wobble: .05, rate: 3, shape: 0, bite: .5, decay: .35, throat: 0, cutoff: 1500, reso: .08, wcut: .5, swarm: .12, drive: 5, type: 0, glide: .07, release: .12 }, rack: [warm] },
  { n: 'Long Slide', head: 'basilisk', up: 0, lead: 1, more: .5, bright: .4, for: ['slide'], only: 1, par: { coil: 0, r2: 1, l2: .12, r3: 1, l3: 0, r4: 1, l4: 0, fb: 0, gaze: .12, wobble: 0, rate: 4, shape: 0, bite: .7, decay: .06, throat: 0, cutoff: 900, reso: .1, wcut: 0, swarm: 0, drive: 30, type: 5, glide: .16, release: .14 }, rack: [['hoof', 'Bass Fattener'], tight] },
  { n: 'Loose Floor', head: 'serpent', up: 0, lead: .9, more: .6, bright: .5, for: ['slide'], only: 1, par: { wave: .04, detune: .22, cutoff: 420, reso: .15, wobble: 0, rate: 4, shape: 0, throat: 0, drive: 30, type: 0, glide: .16, release: .10 }, rack: [warm, tight] },
  { n: 'Palm Mute', head: 'behemoth', up: 0, lead: 1, more: .5, bright: .7, for: ['chug'], only: 1, par: { wavea: 0, posa: .02, waveb: 0, posb: .08, tuneb: 7, blend: .45, swarm: .22, jaw1: 0, cutoff: 260, reso: .1, jaw2: 1, cutoff2: 2600, reso2: .1, route: .15, drive: 34, type: 2, wobble: 3.4, wpos: 0, rate: 12, shape: 3, wamp: .25, glide: .02, release: .02 }, rack: [['hoof', 'Warm Tube', { tube: .8, cutoff: 5200 }], ['scalpel', null, { af: 380, ag: -5, bf: 1700, bg: 4, highcut: 6500 }], wide, tight] },
  { n: 'Low Tuned', head: 'behemoth', up: 0, lead: .9, more: .6, bright: .8, for: ['chug'], only: 1, par: { wavea: 3, posa: .2, waveb: 0, posb: 0, tuneb: 7, blend: .55, swarm: .26, jaw1: 0, cutoff: 340, reso: .15, jaw2: 2, cutoff2: 1300, reso2: .25, route: .35, drive: 30, type: 1, wobble: 2.8, wpos: 0, rate: 9, shape: 3, wamp: .2, glide: .02, release: .03 }, rack: [['hoof', 'Torn Speaker', { mix: .55, cutoff: 5200 }], wide, tight] },
  { n: 'Pinch', head: 'basilisk', up: 0, lead: .2, more: 1, bright: 1, for: ['chug'], only: 1, par: { coil: 0, r2: 4, l2: .7, r3: 1, l3: .5, r4: 7, l4: .3, fb: .3, gaze: .4, wobble: .25, rate: 12, shape: 1, bite: .5, decay: .1, throat: .2, vowel: .4, cutoff: 5200, reso: .3, wcut: .5, swarm: .25, drive: 26, type: 2, glide: .09, octave: 2 }, rack: [['scalpel', null, { highcut: 7500 }], tight] },
  { n: 'Night Acid', head: 'behemoth', up: 0, lead: 1, more: .8, bright: .6, for: ['rumble'], only: 1, par: { wavea: 0, posa: .5, waveb: 0, posb: 0, blend: .3, swarm: 0, jaw1: 5, cutoff: 230, reso: .78, jaw2: 1, cutoff2: 5000, reso2: 0, route: 0, drive: 14, type: 0, wobble: 3.2, wpos: 0, rate: 12, shape: 3, wamp: .1, glide: .07, release: .02 }, rack: [warm] },
  { n: 'Boiler Hum', head: 'serpent', up: 0, lead: .9, more: .5, bright: .3, for: ['rumble'], only: 1, par: { wave: .12, detune: .08, cutoff: 210, reso: .3, wobble: 1.2, rate: 11, shape: 1, throat: .06, vowel: .7, drive: 28, type: 5, glide: .03, release: .03 }, rack: [warm, tight] },
];

// ---------------------------------------------------------------- the lines: four bars for the one that leads, and four for the one that answers
export const LINES = [
  // jump up: one asks for a bar, the other talks back for a bar
  { n: 'Talking Back', for: ['hop'], only: 1, a: ['0/3!@10 . . 0/2@13 . 0/3@10 . . 0/4@8 . . . 7/2@13 . 5/2~@13 .', _, '0/3!@10 . . 0/2@13 . 0/3@10 . . 0/4@8 . . . 3/2@13 . 1/2~@13 .', _], b: [_, '0/4!@8 . . . 0/4@10 . . . 0/2@13 . 1/2@13 . 0/3@11 . . .', _, '0/2!@13 . 0/2@13 . 3/4@11 . . . 0/6@8 . . . . . . .'] },
  { n: 'Knock Knock', for: ['hop'], only: 1, a: ['0/2!@13 . . 0/2@13 . . . . . . . . . . . .', '0/2!@13 . . 0/2@13 . . . . -2/3@10 . . -1/3@10 . . 0/2~@13 .', '0/2!@13 . . 0/2@13 . . . . . . . . . . . .', '0/2!@13 . . 0/2@13 . . 0/2@13 . . . . . . . . .'], b: ['. . . . . . . . 0/3!@8 . . 0/3@8 . . 7/2~@13 .', _, '. . . . . . . . 0/3!@8 . . 0/3@8 . . 4/2~@13 .', '. . . . . . . . . . 4/2!@13 . 3/2@13 . 1/2~@13 .'] },
  { n: 'Big Steps', for: ['hop'], only: 1, a: ['0/6!@8 . . . . . 0/2@13 . 7/4@8 . . . 5/2@13 . 4/2~@13 .', '0/6!@8 . . . . . 0/2@13 . -2/4@8 . . . -1/4~@10 . . .', '0/6!@8 . . . . . 0/2@13 . 7/4@8 . . . 5/2@13 . 4/2~@13 .', '0/4!@10 . . . 0/2@13 . . . . . . . . . . .'], b: [_, _, _, '. . . . . . . . 0/2!@13 . 0/2@13 . 1/2@13 . 3/2~@13 .'] },
  // liquid: long notes that lean over into the next one
  { n: 'River Bend', for: ['silk'], only: 1, a: ['0/7! . . . . . . 0/2 . . 0/3 . . 4/3~ . .', '0/7! . . . . . . 0/2 . . -2/3 . . -1/3~ . .', '0/7! . . . . . . 0/2 . . 0/3 . . 4/3~ . .', '-2/6! . . . . . -2/2 . -1/7~ . . . . . . .'], b: [_, _, _, _] },
  { n: 'Long Water', for: ['silk'], only: 1, a: ['0/11! . . . . . . . . . . 0/2 . 2/3~ . .', '4/6 . . . . . 2/4~ . . . 0/5~ . . . . .', '0/11! . . . . . . . . . . 0/2 . 2/3~ . .', '-2/8 . . . . . . . -1/8~ . . . . . . .'], b: [_, _, _, _] },
  { n: 'Stepping Stones', for: ['silk'], only: 1, a: ['0/3! . . 0/3 . . 4/2 . 0/5 . . . . . 0/2 .', '0/3! . . 0/3 . . 2/2 . -2/5 . . . . . -1/2~ .', '0/3! . . 0/3 . . 4/2 . 0/5 . . . . . 0/2 .', '0/3! . . 0/3 . . . . . . . . . . . .'], b: [_, _, _, '. . . . . . . . 7/3 . . 4/3 . . 2/2~ .'] },
  // trap: an 808 that slides an octave
  { n: 'Slide Rule', for: ['slide'], only: 1, a: ['0/7! . . . . . . 0/3 . . 0/6 . . . . .', '0/3! . . 7/5~ . . . . . . . . . . 0/2 .', '0/7! . . . . . . 0/3 . . 0/6 . . . . .', '-2/3! . . 5/5~ . . . . . . . . . . -1/2 .'], b: [_, _, _, _] },
  { n: 'Down the Stairwell', for: ['slide'], only: 1, a: ['0/10! . . . . . . . . . 0/6 . . . . .', '7/3! . . 3/3~ . . 0/4~ . . . . . . . 0/2 .', '0/10! . . . . . . . . . 0/6 . . . . .', '-2/6! . . . . . -1/3~ . . 0/5~ . . . . . .'], b: [_, _, _, _] },
  { n: 'Street Light', for: ['slide'], only: 1, a: ['0/6! . . . . . . 0/3 . . 3/4~ . . . . .', '0/3! . . 0/5 . . . . . . . . . . . .', '0/6! . . . . . . 0/3 . . -2/4~ . . . . .', '0/3! . . 0/5 . . . . . . . . . . . .'], b: [_, '. . . . . . . . . . 7/2! . 7/2 . 5/2~ .', _, '. . . . . . . . . . 4/2! . 3/2 . 1/2~ .'] },
  // breakdown: on the kick and nowhere else
  { n: 'Three and Stop', for: ['chug'], only: 1, a: ['0/2! . . 0/2! . . 0/2! . . . 0/2! . . . 0/1 .', '0/2! . . 0/2! . . 0/2! . . . 0/2! . 0/1 0/1 . .', '0/2! . . 0/2! . . 0/2! . . . 0/2! . . . 0/1 .', '0/2! . . 0/2! . . 1/2! . . . 1/6!~ . . . . .'], b: [_, '. . . . . . . . . . . . . . 7/2! .', _, _] },
  { n: 'Half a Step Off', for: ['chug'], only: 1, a: ['0/2! . . 0/2! . . 1/3! . . . 0/2! . . . 0/1 .', '0/2! . . 0/2! . . 5/3! . . . 4/2! . 0/1 0/1 . .', '0/2! . . 0/2! . . 1/3! . . . 0/2! . . . 0/1 .', '-2/2! . . -2/2! . . -1/7! . . . . . . . . .'], b: [_, _, _, '. . . . . . . . . . . . 8/3! . . .'] },
  { n: 'Let It Ring', for: ['chug'], only: 1, a: ['0/2! . . 0/2! . . 0/7!@5 . . . . . . . 0/1 .', '0/2! . . 0/2! . . 1/4!@5 . . . 0/2! . 0/1 0/1 . .', '0/2! . . 0/2! . . 0/7!@5 . . . . . . . 0/1 .', '0/2! . . 0/2! . . 3/4!@5 . . . 1/5!~@5 . . . . .'], b: [_, _, '. . . . . . . . . . . . 7/2! . . .', _] },
  // techno: everywhere but on the kick
  { n: 'Three Behind', for: ['rumble'], only: 1, a: ['. 0/1@13 0/1!@13 0/1@13 . 0/1@13 0/1!@13 0/1@13 . 0/1@13 0/1!@13 0/1@13 . 0/1@13 3/1!@13 1/1~@13', '. 0/1@13 0/1!@13 0/1@13 . 0/1@13 0/1!@13 0/1@13 . 0/1@13 0/1!@13 0/1@13 . 0/1@13 -2/1!@13 -1/1~@13', '. 0/1@13 0/1!@13 0/1@13 . 0/1@13 0/1!@13 0/1@13 . 0/1@13 0/1!@13 0/1@13 . 0/1@13 3/1!@13 1/1~@13', '. 0/1@13 0/1!@13 0/1@13 . 0/1@13 0/1!@13 0/1@13 . 0/1@13 7/1!@13 5/1~@13 . 3/1@13 1/1!@13 0/1~@13'], b: [_, _, _, _] },
  { n: 'Drip', for: ['rumble'], only: 1, a: ['. 0/1@13 0/1!@13 . . 7/1~@13 0/1!@13 . . 0/1@13 0/1!@13 . . 3/1~@13 0/1!@13 0/1@13', '. 0/1@13 0/1!@13 . . 7/1~@13 0/1!@13 . . 0/1@13 -2/1!@13 . . -1/1~@13 0/1!@13 .', '. 0/1@13 0/1!@13 . . 7/1~@13 0/1!@13 . . 0/1@13 0/1!@13 . . 3/1~@13 0/1!@13 0/1@13', '. 0/1@13 0/1!@13 . . 7/1~@13 0/1!@13 . . 4/1~@13 3/1!@13 . . 1/1~@13 0/1!@13 .'], b: [_, _, _, _] },
  { n: 'Off and On', for: ['rumble'], only: 1, a: ['. . 0/2!@13 . . . 0/2!@13 . . . 0/2!@13 . . . 0/2!@13 .', '. . 0/2!@13 . . . 0/2!@13 . . . 0/2!@13 . . 0/1@13 3/2!@13 .', '. . 0/2!@13 . . . 0/2!@13 . . . 0/2!@13 . . . 0/2!@13 .', '. . 0/2!@13 . . . 0/2!@13 . . 1/1@13 1/2!@13 . . 0/1@13 -2/2!@13 .'], b: [_, '. . . . . 0/1@13 . . . 0/1@13 . . . . . .', _, _] },
];
// How loud a synth of theirs stands at 0 dB: measured (tools/ours.mjs), added to UP in ours.js
export const UP = { 'Tugboat': 13.2, 'Rubber Boot': 14.2, 'Backchat': 12.4, 'Deep River': 17.5, 'Hollow Moon': 17.5, 'Long Slide': 14.9, 'Loose Floor': 16.1, 'Palm Mute': 15.1, 'Low Tuned': 17.4, 'Pinch': 3.7, 'Night Acid': 14.6, 'Boiler Hum': 16.3 };

// ---------------------------------------------------------------- how the song's own voice and chords are cut there: written like SAY and PLAY in remix.js, by the recipe
export const SAYS = {
  jumpup: ['a . . a . . b . | . . . . . . . . | a . . a . . b . | c . c . d . . .', 'a . . . b . . . | . . a . . . b . | a . . . b . . . | c*2 c . c*2 c . d .', '. . a . . . a . | b . . . . . . . | . . a . . . a . | c . . d . . D .'],
  liquid: ['a . . . . . . . | . . b . . . . . | a . . . . . . . | . . c . . . d .', 'a . . . . . b . | . . . . . . . . | c . . . . . d . | . . . . . . . .', '. . a . . . . . | b . . . . . . . | . . a . . . . . | c . . . d . . .'],
  trap: ['a . . . a . b . | . . . . . . . . | a . . . a . c . | . . d*2 d*2 . . a_ .', 'a . . . . . a_ . | . . b . . . . . | a . . . . . a_ . | . . c . d . d_ .', 'a . a . . . b . | . . . . . b . . | a . a . . . c . | . d*2 d*2 d . . . .'],
  breakdown: ['a . . . . . . . | b . . . . . . . | a . . . . . . . | c . . . d_ . . .', 'a . . . b . . . | . . . . . . . . | a . . . b . . . | c . . . . . d_ .'],
  techno: ['a . . . . . . . | . . . . . . a . | a . . . . . . . | . . . . b . b .', '. . a . . . . . | . . a . . . . . | . . a . . . . . | . . a . a< . . .', 'a . . . a . . . | . . . . . . . . | a . . . a . . . | . . . . . b . b'] };
export const PLAYS = {
  jumpup: ['. . x . . . x . . . x . . . x .', 'x . . x . . x . . . x . . x . .', '. . x = . . x . . . x = . x . .'],
  liquid: ['x = = = = = = = x = = = x = = =', 'x = = = = = x = = = = = x = = =', '. . x = = = = = x = = = = = x ='],
  breakdown: ['x . . x . . x = . . x . . . x .', 'x . . x . . x = = = . . . . x .', 'x . . x . . o = . . x . x x . .'] };
