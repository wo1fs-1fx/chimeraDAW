# chimeraDAW

<p align="center">
  <img src="docs/images/icon.png" width="160" alt="ChimeraDAW icon: a waveform of silver bars on a graphite tile. Its loud parts are the three stones of the Chimera mark, and through the middle runs a playhead in ice blue. The bars it has passed are bright, the ones to come are gray">
</p>

<p align="center"><strong>A music studio whose clock never stops.</strong></p>

ChimeraDAW is part of the Chimera family of apps,
[Chimera](https://chimera.engineering).

![The Tracks page during a drop, first in graphite and ice blue: tracks in soft colors, the loudness on the left, samples on the right, and below them a wobble bass with its wave as a moving line. A pointer presses the switch Red Chrome at the top right, and the same song goes on in a machine of worn black steel and red light. A horned skull holds the loudness gauge, two VU meters swing, a speaker moves with the kick, and the same bass is now a steel box with the skull of a horned boar](docs/images/hero.webp)

<sub>Six bars of a drop, from the app's own window. Halfway somebody presses the switch at the top right. The app wrote the song itself, on its own sounds.</sub>

ChimeraDAW is a music studio for the Mac in which the song plays on while you work on it, and whatever you add, turn or swap
lands in time. Press one switch, and it writes songs, remixes the ones you give it and mixes them into each other like a DJ, for as
long as you let it. Take hold of it, and it is a DAW in which you record, write, arrange, mix and finish a song, laid out the way
Logic Pro does it.

It comes in graphite, with one light in ice blue, like the rest of the family. The switch **Red Chrome** at the top right, or
Control Command R, turns it into a machine of rusted black steel, thorns and red light. The song, the pages and the keys stay
what they are, only now a horned skull holds the loudness gauge. Even the icon in the Dock goes along:
<img src="docs/images/icon-red.png" width="28" align="top" alt="The icon of Red Chrome: three stones of black chrome with glowing red edges in a ring of spiked chrome, on a tile of worn black steel">
Or choose **Red on the Drop**. Then the app is calm while the song builds, and turns on the first beat of the drop.

> **Mac only** (Apple silicon, macOS 13 or newer). Tested on one Mac so far, an M4 Pro with macOS 26: if something is off on yours, please open an issue.
>
> **Open source** ([GPL-3.0](LICENSE)).

## Contents

- [What's in it](#whats-in-it) · [Screenshots](#screenshots)
- [Get it](#get-it) · [First steps](#first-steps) · [Handy keys](#handy-keys)
- [ChimeraMX and Blender](#chimeramx-and-blender)
- [How it stays together](#how-it-stays-together) · [Building and project layout](#building-and-project-layout)
- [License](#license) · [Credits](#credits)

## What's in it

**Music that goes on by itself**

- **Endless**: one switch, and the music doesn't run out. It plays the records in your crate, the songs in a folder, however
  many there are, or only what it writes while you listen, and mixes each into the next. **Harder**, **Darker**, **Keep** and
  **Never This** say where the night goes.
- **Auto Song**: a whole song on the app's own synths, drums and sounds, in twenty-two styles from Liquid to a funeral march,
  or one laid out from your samples. Turn its dials while it plays. Every track, note and knob of it is yours to change. Or show
  it a song that goes just right: **Shape It Like a Song** takes over its parts and its energy, bar for bar, and nothing of its
  sound.
- **Remix**: drop a finished song in. In seconds, and on this Mac, it comes apart into drums, bass, vocals and music.
  Twenty-one keys each make another song of them, from a roller at 174 to a funeral at half speed, and our band plays along in
  its key. One turns into the next slowly, on the beat, or takes over at the second drop. The drums come apart once more, so our
  kick can play under the song's own hats. The vocals can be cut to pieces, come from another song, or take turns with a
  **Demon**, line by line.
- **What happens next**: every section of a song can say how often it plays and what follows it, by chance if you like. Four
  sections are an evening then, and never the same one twice.
- **DJ**: two decks, a crossfader and a crate of records. A record in here is still a song with all its tracks, so the drums
  of one can run under the bass of the other. There are cues, loops and effects, sounds to throw over the mix, and a build that
  lasts for as long as you hold it. Or **Auto-mix** goes through the crate by itself. Thirty-three **ready-made songs** come
  with the app, by name and always the same: a click, and the one you want is in the crate. The templates you have saved stand
  above them.
- **Stage View**: a page to read from the other side of the room. What plays, what comes, and how many bars it is until the
  drop.

**A DAW you can take hold of**

- **Tracks**, laid out like Logic Pro, with its keys: regions of sound and of notes that you drag, cut, loop, lock and slip.
  Bend their fades, let one cross over into the next, or pin the hits of a recording to the beat. There are markers, a piano
  roll, a step sequencer, a sampler, and automation for any knob. It writes down what you play on a MIDI keyboard or on the
  letters of your Mac, even if you forgot to press record. A click on the type of a track opens its synth, its sampler or its
  plug-in, as the instrument slot in Logic does.
- **Recording**: a voice or an instrument, on as many tracks at once as you have inputs, laid where you heard it. Let the cycle
  go round, and every time round is a take: swipe across what you like in each. And if nothing was recording when it was good,
  **Keep That** has the last bars you heard, and **Sample That** cuts a sound out of them.
- **Groups**: tick the tracks that belong together, or let one button make a group for every kind there is. Every track has a
  color of its own, in both looks, and so do the stems of a song.
- **The mixer**: sends, and Audio Unit effects on every strip. At its end is a desk to finish a song on: its loudness
  the way broadcasters measure it, a fader each for drums, bass, music, vocals and FX, a finished song that plays beside
  yours to compare with, and six ways to round it off. **Check the Mix…** says what could be better and has a button for it. A
  frozen track costs next to nothing.
- **LEVIATHAN**, a wavetable synth, all of it on one page: its sounds on the left, by kind, by music or by name, and beside them
  everything there is to turn. Two waves that change their shape while a note sounds, two filters, five effects, and curves you
  draw that can move almost any knob. Waves, filters and warps are chosen from pictures while the song plays, and it reads wave
  tables of your own, as Serum writes them. It comes with sixty-nine sounds, most of them basses for drum and bass, dubstep and
  riddim.
- **Live Drums**: six kits without a recording in them. Every stroke is worked out as it plays, so anything about a drum can be
  turned in the middle of a beat.
- **Devices**: eighteen effects and three more synths in the spirit of the dubstep years. A filter that talks, a glitch box, a
  reverb that climbs. Each comes with sounds to choose from, and a dice puts whole chains together. **Patches** are whole
  instruments with their devices, more than sixty of ours and as many of yours as you like.
- **Serum, Serum 2** and your other Audio Units. A new preset takes over on the bar line, without a gap.
- **The Board**: the same song as modules and cables, to perform on. Lay one of sixteen **nodes** on it, from Frost and Heat to
  Tape and Screw, and whatever its ring touches goes through it. They can travel, in time.
- **Stems**: bring in the stems of a song from Logic or Ableton, or the finished file, and it lies on tracks at its own tempo,
  cut where it changes. Three dials keep it from coming round the same way twice. The app can write down what a bass, a voice or
  the drums play in it, so that one of our synths plays it instead.
- **A voice from words**: type something, and one of sixteen creatures says it, from a ghost in the next room to a talking bass.
  It is calculated, too, and nobody's voice. It speaks freely or a word on every beat, and you can change the words later.
- **Sounds**: 242 of its own, from drum kits and breaks to choirs and rooms. The app calculates them the first time it starts.
  There isn't a single recording in it. Drop yours on the window, files or whole folders, and it listens to each one once: its
  tempo, its kind, its key.
- **MIDI**: files go in, and out again exactly as you hear them. Any knob can be learned from a controller, and nothing jumps
  when you take hold of it. Drum machines and synths can follow the song's clock.
- **Bounce**: the cycle as a loop without a seam, a section, the song or every track, many times faster than it plays. As WAV,
  FLAC, Apple Lossless or M4A, and as loud as a streaming service or a club wants it. Or as a folder for another DAW, with every
  track from bar 1 on, a MIDI file, and a page that says how to open it there.
- **Finding your way**: a sheet asks what you would like to do today. **Find anything** knows every command, section, sound and
  record by its name. **Undo History…** goes back to any step, and **Earlier Versions…** has the song as it was yesterday.

**Something to look at**

- **Visuals**: twenty-one of them, from a skull whose jaw is the bass to a corridor with a head in every niche. Fourteen
  effects go over them, a second visual into them, and words, pictures or a film of yours on top.
- **Film**: writes any of them to a video with the song under it. A tall clip, a silent canvas, a cover, or the whole song.
- **Blender**: a live link and an add-on, so that a scene follows the kick, the bass and the drop.

**What it doesn't do.** A bar has four beats, always. It doesn't open the songs of other programs, only their sound and their
MIDI files. And it writes no MP3, because macOS has no encoder for one.

**What nobody has tried yet.** The tests make no sound and never open a microphone, so some of what came with 0.14 has only met
stand-ins: a real singer at a real microphone, a controller you can hold, a drum machine that follows the clock, Stage View on a
second screen, and Audio Unit effects other than Apple's. If one of them doesn't do what it should, please open an issue.

## Screenshots

**Tracks.** A song the app wrote, in its first drop. The lines over the regions are automation: how loud the drums are, how much
of the break goes to the echo, how far the filter of the bass is open. Below are four bars of the sub, and how hard each note is
played.

![The Tracks page: on the left the loudness, the inspector and two channel strips, in the middle six tracks from DRUMS to ANSWER with colored regions and lines with points over them, below them the piano roll of the sub with a keyboard, notes and a bar for every note's force, on the right a list of samples with a small waveform each](docs/images/arrange.webp)

**Takes.** The same four bars, sung five times while the cycle went round. They lie under each other, and you swipe across what
you like in each. On top is what is heard, with every join already faded. The singer is calculated, like every sound in these
pictures.

![The Tracks page with a track called SINGER and a cycle of four bars. Below it are its takes: five waveforms, one under the other, each of them lit in one place only, and above them the five lit places as one voice](docs/images/takes.webp)

**The mixer.** What is at its right end is for the whole song: how loud it is and how high it really goes, and a small fader each
for its drums, its bass, its music, its vocals and its effects. **Listen** plays the mix as a phone would, or beside a song you
know well, and **Finish** rounds it off.

![The mixer below the tracks: a strip for every track with its devices, its sends, a fader and a meter, beside them the Stereo Out, and at the right end the loudness in large numbers over five small faders from Drums to FX](docs/images/mixer.webp)

**Endless.** A good hour into a night, over one of the visuals. The curve is how hard the music gets, with a dot for every
record that was on. What comes next is ready, and the panel says why it was chosen. On the right is the night so far: a tick
keeps a record for good.

![The panel of Endless over the Visuals page, where tubes of blue light stand on a wet floor: a curve in waves with dots on it, what is on and what comes next, buttons from Darker to Faster, Again and Never This, a row each for the shape, the end and the folder, and beside them The night, a list of records with a time and a tick for each](docs/images/endless.webp)

**Remix.** A neuro remix of a song that was dropped in. Its own drums and bass are left out and ours play instead, its vocals and
its music are chopped. The drums have come apart into kick, snare, hats and the rest, so any of them can come back. The strands
at the bottom show which bars of the song went into which part of the remix.

![The Remix page: on the left a square to drop a song on, in the middle a card for each of the four stems, two of them left out and two with their waveforms, on the right our band from Drums to FX, below them twenty-one keys from Original to Techno with Neuro lit, then a map with the song in waveforms at the top and the sections of the remix at the bottom, joined by blue strands, and four dials](docs/images/remix.webp)

**DJ**, in Red Chrome. Five bars before a mix is over: Dubstep is on, Neuro is on its way out, and the dagger between their waves
is now. The orb in the hand brings in the next record, the coffin on the spine is the crossfader, and the eye wants more songs.

![The DJ page in Red Chrome: two records in rings of thorned chrome, a machine skull with one large eye on the left and a horned demon with a mane of spikes on the right, above them their waves with a dagger where they are now, between them a skeleton hand with a red orb, a barbed heart, a rib cage and a spine with a small coffin on it, and at the bottom a crate of nine records, each with a chrome head](docs/images/dj-red.webp)

**Stage View**, for a second screen or a room full of people. Six bars until the drop, and what comes after it. The dial is the
whole song, wound round once, and what you hear is always at the top.

![Stage View: in the middle a dial with a large 6 and the words Drop in and bars. On the left the name of the song, the part that plays and how loud drums, bass, music, vocals and effects are, on the right the next five parts and in how many bars each comes, below them the waves and the whole song as a row of parts](docs/images/stage.webp)

**Visuals.** This one is Ossuary, a corridor with a head in every niche, and every beat takes you one further. The panel on the
right has its effects, each driven by a part of the music. The app holds flashes down to about three a second. With
**No Flashing** the strobe stays off, and a hit swells instead of jumping. We counted that with a program of our own, not with a
certified test, so be careful if flashing light can harm you or somebody who is watching.

![The Visuals page: on the left a list of small pictures, one for every visual, in the middle a corridor of steel frames and blue light with a giant chrome hornet coming out of the wall, on the right the effects Split, Halftone and Heat Haze with a slider each and the words The snare, Through a build and The bass, and below them six effects to hold with the keys Z X C V B M](docs/images/visuals.webp)

**Nine of the twenty-one.** Two-bar loops, from the app's own window. They take the light of the look that is on, or a color
you choose.

<table>
  <tr>
    <td align="center"><img src="docs/images/altar.webp" width="260" alt="Altar: a horned chrome skull in front of a red gauge, between two speakers, with fire and glowing valves below it"><br>Altar</td>
    <td align="center"><img src="docs/images/core.webp" width="260" alt="Core: the Chimera mark as three stones of liquid chrome, swelling with the drums, the bass and the music"><br>Core</td>
    <td align="center"><img src="docs/images/broadcast.webp" width="260" alt="Broadcast: the horned skull in dots on an old tube, its jaw moved by the bass"><br>Broadcast</td>
  </tr>
  <tr>
    <td align="center"><img src="docs/images/ossuary.webp" width="260" alt="Ossuary: flying down a corridor with a chrome head in every niche"><br>Ossuary</td>
    <td align="center"><img src="docs/images/throat.webp" width="260" alt="Throat: falling through rings of chrome fangs, one for every beat"><br>Throat</td>
    <td align="center"><img src="docs/images/prism.webp" width="260" alt="Prism: a piece of cut glass turning in a ring of thin lamps, one for every pitch"><br>Prism</td>
  </tr>
  <tr>
    <td align="center"><img src="docs/images/canyon.webp" width="260" alt="Canyon: flying through a landscape made of the last bars"><br>Canyon</td>
    <td align="center"><img src="docs/images/gauges.webp" width="260" alt="Gauges: a wall of small gauges, one for every pitch, round a large one for all of them"><br>Gauges</td>
    <td align="center"><img src="docs/images/deck.webp" width="260" alt="Deck: the song as a record on a saw blade, with an arm made of a spine"><br>Deck</td>
  </tr>
</table>

**LEVIATHAN**, the largest of the four synths. The jaws of its sea dragon open with the wobble, and every note is a light in the
water. Each of the eleven instruments has a creature like it that hears what is played. In Red Chrome they are sculptures on boxes
of steel, and you can turn them round. In the clean look they are drawn in lines, and the knobs are the same.

![LEVIATHAN in Red Chrome: a box of scratched black steel with the skeleton of a sea dragon rising out of a tank of black water, beside it a red display with the wave that is heard, and ten chrome knobs in rings of light](docs/images/leviathan-red.webp)

**BEHEMOTH**, another of them, with a wobble you can draw.

![BEHEMOTH in Red Chrome, turned a little to the side: a box of scratched black steel with the skull of a horned boar in the middle, red displays with its two waves, its filters and the curve of its wobble, and rows of chrome knobs in rings of light](docs/images/behemoth.webp)

**All eighteen effects**, in the sheet you choose them from.

![The sheet called Devices in Red Chrome: three rows of six steel boxes, from HOOF to CATACOMB, each with its name and what it does, in a frame of thorns](docs/images/eighteen.webp)

**Film.** What the Visuals page shows, as a file, with the song under it. The app draws every picture once more behind the scenes,
so nothing stutters, however busy the Mac is.

![The Film sheet: four kinds to begin with, Clip, Canvas, Cover and Whole Song, then a row each for the visual, the shape, the length, the size, the sound and the format, and at the bottom how long the film will be and how many megabytes](docs/images/film.webp)

**The Board**, in Red Chrome, during a drop. Every track is a module, with cables that carry its sound, and four nodes lie between
them. On the left a valve burns for every track that sounds, on the right a reel turns with the bar. Along the top lies the
song, section by section, and at the foot a fuse burns towards the end of the one that plays. In between stand who plays when, how
the section feels, and words that change it.

![The Board in Red Chrome: steel modules on a black wall, joined by cables, with rings of orange, white and red light round four nodes. Left of it a horned skull with a gauge and eight glass valves on a cream plate, right of it a reel, a lever, a thermometer, a round scope, a wheel of lamps and a speaker, below it a tray of sixteen nodes, a table of letters, eight glass rods and rows of keys](docs/images/board-red.webp)

**Legion**, one more of the visuals. Every remix has a head of its own. Here they stand in a ring that is one bar long, and you
see the beat go round: each opens its mouth as wide as its moment is loud. In the middle is the one that rules the song. If the
song came apart, click another head, and it slowly turns into that one's remix.

![Legion: twenty-one heads of black chrome in a wide ring of red light, among them skulls, a wolf, a lion, a ram, a cobra, a raven, a gas mask and a kraken, and in the middle a large bat with glowing eyes](docs/images/legion.webp)

## Get it

Build it on a Mac with Apple silicon. It takes less than a minute and needs no Xcode project. In Terminal:

```sh
xcode-select --install        # Apple's command line tools, if you don't have them
git clone https://github.com/wo1fs-1fx/chimeraDAW.git
cd chimeraDAW
./build.sh
open "dist/Chimera DAW.app"
```

Without git, use **Code › Download ZIP** at the top of this page, unzip it, and run `./build.sh` in its folder.

To take songs apart, the app needs a trained net, which is not in this repository. The first time you feed it a song it asks,
and fetches one from Meta's server: 84 MB, once. From then on it works without a network. Your songs never leave the Mac. Or put
the nets into the app when you build it: `./tools/models.sh` before `./build.sh` fetches that one, `./tools/models.sh all` all six
of them (476 MB).

It isn't signed by Apple. A copy you built yourself opens like any other app; one that came from somewhere else has to be
allowed once in **System Settings › Privacy & Security › Open Anyway**.

## First steps

Open it, and a song is already playing. Space stops it, Space starts it again. Over it lies a sheet that asks what you would like
to do, and Command N brings it back at any time. There are three ways to go on.

**Let it play.**

1. Click **Just Play**. It is the same as the switch **Endless** at the top right. The first time, the app makes its own sounds,
   which takes a few seconds. Then it writes a song, mixes it into the one that plays, and has the next one ready before it is
   needed.
2. Click the small arrow beside the switch, or in Red Chrome right-click the switch itself. **Harder**, **Darker** and the rest
   are about what comes next, **Skip** brings it in now, and **Keep** puts what is on into your crate.
3. Press Command 3 for something to look at, and **F** for nothing but that.

**Drop a song in.**

1. Click **Remix a Song** and choose a finished one, or drop it on the window. The first time, the app asks whether it may fetch
   [the net](#get-it) for this. A few seconds later the song is taken apart, and plays.
2. Press **2** for a roller of it, then **5** for dubstep, and hear one turn into the other. **D** makes another of the same kind.
   What plays along are the app's own sounds, so right after the first start give it the few seconds it needs to make them.
3. Press **To the Crate**, then Command 5, then **Five remixes of it**. Switch on **Auto-mix**, and lean back.

**Begin a track of your own.**

1. Under **Make a Track** are three whole songs to take apart, and four small ones to begin with. For a song with nothing in it, choose **Empty**. A list of
   instruments comes by itself. Click **Drums**, and each box you click is a hit.
2. Press **+** over the tracks and choose **Wobble Bass**. Click into the piano roll for a note. Or press Command K, then **R**,
   and play it on the letters of your keyboard. **R** ends the recording, and Command K gives the letters back.
3. Press **A** for a line over every track. Click on the one of the bass, drag the point, and that is how loud it is there.
   Command B, then **Bounce**, makes a sound file of all of it.

The [manual](docs/MANUAL.md) has the rest, and the app has it, too, under **Help**. Rest the pointer on anything to see what it
does, and if you don't know where something is, press Shift Command P and type its name.

## Handy keys

| Key | What it does |
|---|---|
| Space, Return | Play and stop, go to the beginning |
| Command N, Shift Command P | A new song, find anything by its name |
| `,` and `.` | A bar back, a bar on |
| C, K, Shift T | Cycle, metronome, tap the tempo |
| R, Control R | Record what you play, or sing into a track with a red **R**: Control R makes it red |
| Control Option Command R, Shift Command R | Keep what you just played, though nothing was recording. Keep the last bars you heard, as sound |
| Command 1 to 6 | Tracks, Board, Visuals, Remix, DJ, Stage View |
| Shift E | Endless |
| Shift W, Shift L | What happens next, and whether what you start waits for the phrase |
| Control Command R | Red Chrome |
| G, Shift G, Option G | Auto Song, another song, shape it like a song you know |
| Shift D, Shift R | To the drop, pull the drop back like a record |
| E, D, X, B, I, O, Y | Editor, devices, mixer, Smart Controls, inspector, samples, patches |
| A, Shift A | Automation, write it with the knobs while the song plays |
| Option Command N, Command K | A new track, play it on the letters |
| Command T, Command J, Shift X, L | Split, join, cross over, loop |
| V, Control F | Your reference song instead of the mix, freeze a track |
| Shift Command O | Take a song apart. On the Remix page **1** to **0**, **Shift 1** to **Shift 0** and **Option 1** are the twenty-one remixes, **D** is another take, **P** has the stems on pads |
| Shift Command K | Put this song into the crate. On the DJ page **Return** mixes the next record in, **A** goes on by itself, **B** builds for as long as you hold it |
| Shift S, Shift Command I | Stems, bring in a song or its stems |
| Command B, Control B | Bounce, bounce regions in place |
| Option Command F, Option Command P | Film, the visual in a small window of its own |
| Command Z, Option Z | Undo. There is a lot of it, and Option Z has it as a list |
| ? | Every key |

## ChimeraMX and Blender

An add-on moves things in [ChimeraMX](https://github.com/wo1fs-1fx/chimeraMX) and plain Blender 5.2 with the song. The app
tells it sixty times a second what the music is doing: the beat, every drum hit, how loud the bass, the drums and the voices
are, the section, the drop. That works **live**, or as a **whole song** with its stems and every movement as curves, ready to
render. Nothing of it leaves your Mac.

![Blender with the starter scene following a song live: three stones of dark chrome inside a ring of spectrum bars. The Chimera DAW tab on the right shows the song, its tempo, the section, and the channels as bars](docs/images/blender.jpg)

**File › ChimeraMX and Blender…** has the buttons: one puts the add-on into ChimeraMX, one into Blender, and one writes the
whole song. Then press **Connect** in Blender, or **Follow Chimera DAW Live** in ChimeraMX, and anything can follow any part of
the music. [blender/README.md](blender/README.md) has the details.

## How it stays together

Nothing keeps its own time. A step, an LFO, a line of automation, a node on its way round the board and a riser are all worked
out from one beat count, so something added now is already in phase. When two songs are mixed, each plays on an engine of its own,
and both read their tempo from the same line, frame by frame: they can't drift apart. If a plug-in needs time, all the others wait
for it, to the sample. Edits reach the audio thread through a lock-free queue, and it never waits for the interface, a plug-in
loading or a file. A bounce runs on an engine of its own, so it can't disturb the one you hear.

The interface is drawn in layers. What stands still is drawn once, and everything that moves goes on top of it sixty times a
second. The visuals are WebGL, and in Red Chrome so are the devices, the board's wall and the light: every lamp that is lit shines
on the dents and thorns of the metal near it. The steel, the skull, the heads and the machines were modelled in Blender, from
the scripts in [art/](art).

And it is tested a lot. `./tests/run.sh` builds more than forty small programs, starts the app many times without a window, and
makes more than five thousand checks. Records with a click on every beat are mixed into each other, and if two of them drift
apart by a few thousandths of a second, one click becomes two, and the test hears it. Endless goes through two hundred made-up
nights of eight hours, with files that vanish and somebody who presses every button, and must not run dry in any of them.
`./tests/window.sh` then uses the real window the way a hand would, in about thirty parts, and lets a random user loose on it.
None of it makes a sound, and none of it opens a microphone.

## Building and project layout

| Folder | What is in it |
|---|---|
| `engine/` | The clock and everything that sounds. C++, no dependencies: the instruments (`heads.h`, `beasts.h`), the wavetable synth (`leviathan.h` and what it is made of: `levi.h`, `tables.h`, `warps.h`, `warps2.h`, `filters2.h`, `filters3.h`, `drive2.h`, `curves.h`, `smalls.h`), the calculated drums (`brontes.h`), the line of text both are kept in (`deep.h`), the devices (`gear.h`, `gear2.h`), clips, pads and nodes, the song (`seq.h`, `song.h`), regions of notes (`lays.h`), knobs that move by themselves (`ride.h`), keys you play (`played.h`, `fingers.h`), the desk where two songs meet (`desk.h`) and the build you hold (`rise.h`). `bow.h` has the shapes of fades. `late.h` is the mixer for plug-ins that need time, `rest.h` has the tracks that sleep, `ice.h` and `chill.h` the frozen ones, `loud.h` and `balance.h` measure a mix. `sift.h` takes drums apart, `scribe.h` hears the notes in a sound, `smf.h` reads and writes MIDI files. `forge/` has the recipes of the app's own sounds, `shots.h` in it the siren and the horn |
| `host/` | The Mac app: speakers, Audio Units, samples, saving and the live link. `split.mm` takes a song apart on the graphics chip and `stems.mm` lays it out, `waves.mm` reads wave tables of your own, `ride.mm` keeps automation, groups and sends, `takes.mm` what you play, `layers.mm` what a song looks like. `ears.mm` records sound, `comp.mm` puts takes together, `memory.mm` remembers the last two minutes. `cross.h` has regions that cross over and hits that are pinned to the beat. `ghost.mm` goes from one song to the next while both play, `crate.mm`, `decks.mm`, `cues.mm` and `booth.mm` are the crate and what two hands do with it, `endless.mm` and `evening.h` decide who comes next, and `way.mm` what follows a section. `bounce.mm`, `formats.mm` and `film.mm` write files, `midi.mm`, `controllers.mm` and `pulse.mm` are for MIDI files, controllers and the clock. `home.mm` keeps the settings, `history.mm` and `versions.mm` the way back, and `newer.mm` what a later version wrote into a song. `icon.icns` and `red.icns` are the two icons |
| `web/` | The interface, one page: `index.html`. `film.html` is a second one that nobody sees. It draws the films. The table below is about `web/js/` |
| `art/` | The Blender scripts that make the parts of Red Chrome (`iron.py`, `works.py` and `irons.py`, out of `rust.py` and `gothic.py`), the mouth, the jars and what is in them (`flesh.py`), the record player (`deck.py`), the keys (`bank.py`), the sculptures of the devices and the instruments (`beasts.py`, `beasts2.py`, `beasts3.py`) and the typefaces. `heads/` has the twenty-one heads and the chrome of the DJ page. `icon.py` makes the clean icon. `./art/make.sh` makes the parts again, `./art/stills.sh` the small pictures of the visuals |
| `blender/` | The add-on for ChimeraMX and Blender |
| `tests/` | `./tests/run.sh` checks everything that needs no window, `./tests/window.sh` uses the real one, at every size and in both looks. `./tests/memory.sh` weighs the page's memory over three and a half minutes on the Board. `node tests/manual.mjs` looks up in the source every key and every button that the manual names. They need Node 22 or newer |
| `tools/` | `models.sh` fetches the nets that take songs apart. `auto.mjs` writes Auto Songs to files, to measure many of them with `tests/song.mm`. `levels.mjs` evens out how loud the sounds of the devices are, `ours.mjs` measures the app's own sounds and synths so that Auto Song can balance them, `levibook.mjs` does it for LEVIATHAN's sounds. `pictures.sh` takes every picture of the manual and of this page anew, from made-up songs |
| `docs/` | The [manual](docs/MANUAL.md), and the pictures |

| `web/js/` | What is in it |
|---|---|
| Every page | `main.js` draws a frame, `acts.js` is the table of commands and keys, `net.js` the line to the engine. `menubar.js` names the lines of the Mac's menu bar, and `whys.js` says why something can't be done just now. `look.js` holds the two looks, `turn.js` and `wear.js` go from one to the other on the drop |
| Finding your way | `start.js` is the sheet a song begins with, `songs.js` has the three that were written by hand, `palette.js` and `finds.js` find anything, `leaves.js` has the sheet of keys, `history.js` the steps and the earlier versions, `manual.js` and `book.js` show the manual. `opens.js` leads from a track into its instrument. `settings.js` and `tips.js` are what they are called |
| The clean look | `console.js` is its header, `plain.js` has what stands in for flesh and iron, `emblem.js` the figures of the devices, `small.js` the Board's modules, `words.js` texts that have to fit |
| Red Chrome | `chassis.js` puts up the metal, `light.js` lights it, `irons.js` has the hardware of the newer pages. `dials.js` has the skull, the gauge and the speaker, `works.js` the valves, the reel, the lever, the scope, the key wheel and the thermometer |
| Tracks | `tracks.js`, with `lanes.js` for automation, `groups.js`, `bunches.js` and `buses.js` for groups and sends, `swatch.js` for colors and icons, `roll.js` and `rolls.js` for the piano roll, `hits.js` for the step grid, `play.js` for arpeggios and chords, `heed.js` for who listens to whom, `takes.js` for what you play, `laypage.js` for regions of notes, `markpage.js` for markers, `cross.js` and `seams.js` for fades and regions that cross over, `warp.js`, `pins.js` and `pinning.js` for hits on the beat, and `locks.js` and `daily.js` for what is done to regions every day |
| Voices | `voice.js` is the sheet for what is typed. The voice itself is in `engine/forge/`: `words.h` turns text into sounds, `mouth.h` says them, and `says.h` has the creatures |
| Recording | `mics.js` has the inputs, `takepane.js`, `comping.js` and `comp.js` the takes, `keep.js` and `sampling.js` what was heard a moment ago |
| The mixer | `strip.js` is a strip, `desk.js` the hand on it, `plugs.js` its plug-ins. At the end stand `master.js`, `loud.js`, `parts.js`, `hark.js` and `finish.js`. `rest.js` puts tracks to sleep, `patches.js` and `patchbook.js` have the patches |
| MIDI | `midi.js` for files, `learn.js` and `pickup.js` for controllers, `clock.js` for the clock, `scribe.js` for the notes in a sound |
| What comes next | `ways.js` says what follows a section, `comes.js` works out what is ahead, `launch.js` waits for the phrase, `stage.js` is Stage View |
| Auto Song | `writer.js` writes a song on our own instruments, out of `forms.js`, `harmony.js`, `beats.js`, `tunes.js`, `stock.js` and `names.js`. `score.js` still has the songs from before 0.13, and `maker.js` lays one out from your samples. `alike.js` and `shape.js` make a song go like another one |
| Endless | `endless.js` is the switch and the panel, `wish.js` writes down what comes next |
| Remix | `remix.js` composes the remixes, `newblood.js` has the band of the five newest, `remixer.js` knows all that the page can do and `lab.js` draws it, `jars.js` and `stempads.js` what else a stem can do, `sift.js`, `second.js` and `duet.js` the drums in pieces, two recipes in one song and two throats, `places.js` remembers which bars were used, `blend.js` shows how far one song has turned into the next |
| DJ | `dj.js`, with `djpads.js`, `djmid.js`, `djmarks.js` and `djshots.js`. `djshelf.js` is the shelf of ready-made songs, and `readymade.js` says which there are. `faces.js` has the heads as pictures, `busts.js` alive |
| Visuals and Film | `visuals.js`, `weird.js`, `five.js`, `lines.js`, `legion.js` and `deck.js` draw them. `vpage.js` is the page round them, `show.js`, `vfx.js`, `vhold.js` and `layer.js` have what goes over them, `vset.js` keeps it with the song, `tint.js` has the colors, `stills.js` the small pictures, and `even.js` holds back what flashes too often. `filming.js`, `film.js` and `cold.js` make a film |
| Devices | `rack.js` and `gear3d.js`, with `figures.js` for the six newest devices. `poses3.js` moves the creatures of the instruments, `figs.js` draws them in lines, and `beasts.js` tells both what is played |
| LEVIATHAN and the live drums | `levione.js` is the page and says where everything stands, `leviroom.js` the ways into it and out of it, `levilist.js` the sounds at its left with `levitags.js` for the kinds and styles, `levipick.js` the choosers with pictures. `levi.js` has the blocks and the low pane, `levimod.js` the knobs and what moves them, `levicurve.js` the curves, `levitext.js` reads and writes the line of text a sound is kept in, `levidoor.js` joins it to the rest, `levibook.js` has the sounds. `brontes.js` is the page of a drum, `levikits.js` the drums and the kits |

## License

ChimeraDAW's code is free software under the [GNU General Public License, version 3 or later](LICENSE): use it, change it
and share it, and keep what you share under the same license. The Chimera logo is not covered by it, and neither is the
animation that was on the Altar in 0.10 (`web/art/head.webp`, `head_a.webp` and `head_s.webp`, in the history of this repository):
both stay their owner's. Bundled third-party pieces keep their own licenses: see [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).

## Credits

- **[ChimeraMX](https://github.com/wo1fs-1fx/chimeraMX)** (formerly Mixxer): the effects, LFO shapes, reverb spaces, risers and
  impacts, spectrum and loudness come from its audio core.
- **[Demucs](https://github.com/adefossez/demucs)**, by Alexandre Défossez, Simon Rouard and Francisco Massa at Meta (MIT): the
  nets that take a song apart. What runs them here was written again for Apple's graphics chips, without Python.
- **[Spencer Sterling](https://x.com/cerspense)**'s Sentinel 2 was the inspiration for the Board. Sentinel itself is closed
  and nothing here comes from it; the step rules, the patch bay's depth rule and the rules behind the knobs and meters are
  ported from OOD Labs' public workspace (MIT).
- **Logic Pro**: where things are, and the keys, from the tables in Apple's user guide. No code or artwork of Apple's is in
  here.
- **The plug-ins of around 2008** are what the devices and three of the synths look back to. They are our own work: no code,
  sounds or pictures of those are in here.
- Modelled and rendered with [Blender](https://www.blender.org). The typefaces on the machines are the app's own; the rest is
  [Archivo](https://github.com/Omnibus-Type/Archivo), as in the rest of the Chimera family, and
  [IBM Plex Mono](https://github.com/IBM/plex) (both SIL Open Font License).

Serum is a trademark of Xfer Records, Logic Pro of Apple Inc., Blender of the Blender Foundation. ChimeraDAW is not affiliated
with or endorsed by any of them.
