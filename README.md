# chimeraDAW

<p align="center">
  <img src="docs/images/icon.png" width="160" alt="ChimeraDAW icon: three stones of black chrome with red edges in a ring of thorned chrome, on a tile of worn black steel">
</p>

<p align="center"><strong>A music studio whose clock never stops.</strong></p>

ChimeraDAW is part of the Chimera family of apps,
[Chimera](https://chimera.engineering).

![The app during a drop, a machine of rusted black steel in red light. On the left a horned chrome skull holds the loudness gauge, at the top the needles of two VU meters swing, on the right a speaker moves with the kick under a reel that turns with the bar, a lever and a thermometer, and along the bottom a fuse burns towards the end of the section. Below the tracks stands a synth with the skull of a horned boar, joined by a cable to the next device](docs/images/devices.webp)

<sub>Two bars of a drop, from the app's own window. It wrote the song itself, on its own sounds.</sub>

Whatever you add, turn or swap lands in time and in key, while the song plays on. It writes whole songs on its own
instruments or from your samples, takes a finished song apart and makes another one of it, hosts **Serum**, **Serum 2** and your other Audio Units, and can drive a 3D scene in
[ChimeraMX](https://github.com/wo1fs-1fx/chimeraMX) or Blender with the exact beat.

> **Mac only** (Apple silicon, macOS 13 or newer; tested on macOS 26).
>
> **Open source** ([GPL-3.0](LICENSE)).

## Contents

- [What's in it](#whats-in-it) · [Screenshots](#screenshots)
- [Get it](#get-it) · [First steps](#first-steps) · [Handy keys](#handy-keys)
- [ChimeraMX and Blender](#chimeramx-and-blender)
- [How it stays together](#how-it-stays-together) · [Building and project layout](#building-and-project-layout)
- [License](#license) · [Credits](#credits)

## What's in it

- **Tracks**, laid out like Logic Pro X, with its keys: regions you drag, cut, loop and fade, a sampler, drums with a
  step sequencer, a piano roll, a mixer.
- **Remix**: drag a finished song in. It comes apart into its drums, its bass, its voice and its music, on this Mac, in
  seconds, and they float in jars: a heart, guts, a tongue and a brain. Then ten keys make ten other songs out of them, from a
  roller at 174 to the whole thing on a slower tape, with our band playing along in its key. Drag the bars the drops are made of,
  cut its voice to pieces, take the voice of another song, or let a **demon** say it: every word stays, sung on the song's own chords.
- **One big machine** of black steel and rust, made in Blender. A horned skull holds the loudness gauge: its eyes are the
  kick and the snare, its jaw is the bass. There are VU meters, a speaker the kick pushes, and lamps that light the metal
  round them. Every part shows something no other part does, and most can be taken hold of: a **valve** for every track that
  you click to mute, a **reel** to wind the song by hand, a **lever** that brings the drop, a **scope** to pull the mix wider,
  a **wheel** of twelve lamps to change the key, and a **fuse** that burns down with the section.
- **Devices**: twelve effects and three synths in the spirit of the dubstep years, as steel boxes you can turn round. A
  crusher that stamps, a filter that talks, a glitch box that comes apart on the beat. Each comes with sounds to choose from,
  and a dice puts whole chains together.
- **A record**: the whole mix turns on a deck whose arm is a spine. Take hold of it and scratch, or pull the drop back and
  let it come again. Everybody lands on the beat.
- **The Board**: the same song as a patch of modules and cables on a wall of riveted steel. Drag **nodes** onto it, sixteen of them, from FROST,
  HEAT and VOID to old tricks such as SCREW, TAPE, PUMP and HALF, and whatever their ring touches goes through them. They can travel, in time.
- **Stems**: bring in a finished song, or its stems from Logic or Ableton, and it is laid out on tracks at its own tempo, cut where it changes.
  Then keep it from repeating itself: dials that play with its bars another way each time round, and parts that slow down or speed up.
  A single file is taken apart into stems first.
- **Auto Song**: writes a whole song on the app's own synths, drums and sounds, or lays one out from your samples, with
  dials to change it while it plays. Every note, knob and device in it is yours to change.
- **Its own sounds**: 121 of them, from drum kits and breaks to choirs and rooms. The app calculates them the first time
  it starts. There isn't a single recording in it.
- **Visuals**: twelve ways to see the music, from a horned skull whose jaw is the bass to an X-ray of who is in whose way, and
  six glasses to see them through, broken ones too. Each track drives its own part of the picture, and any of them pops out into a
  small window that stays on top while you work.
- **Bounce** the cycle as a loop without a seam, a section, the song, or every track, many times faster than it plays. Or
  turn regions into audio in place.
- **Serum and Serum 2**, or any Audio Unit. A new preset takes over on the bar line, without a gap.
- **Blender**: a live link and an add-on, so a scene follows the kick, the bass and the drop.

## Screenshots

**Remix.** A song that was dragged in, and a remix of it playing. What it is made of floats in the jars, as full as it is loud; below,
the song and the remix, and sinews between them that show where every bit of the one comes from in the other. The voice in this one belongs to a demon.

![The Remix page: on the left a mouth with three rings of fangs, in the middle a heart, guts, a tongue and a brain in glass jars under a pipe of chrome, a row of ten keys from ORIGINAL to SPED UP, and a long red display with the waveforms of the four stems, joined to the sections of the remix by red strands](docs/images/remix.webp)

**The Board, during a drop.** Every track as a module, with cables that carry its sound. HEAT makes the wall round it
smolder, VOID bends it. On the left a valve burns for every track that sounds; on the right the reel turns with the bar,
beside the lever for the drop, the thermometer of the limiter, the scope and the wheel of the key. Under it eight glass rods hold how
the section feels, over the keys that change it.

![The Board: steel modules on a wall of riveted plates, joined by cables that show their sound, with four nodes between them. Left of it the skull and two rows of glowing valves on a rusty cream plate; right of it a red reel, a lever with a red knob, a thermometer, a round scope, a wheel of twelve lamps and the speaker](docs/images/board.webp)

**BEHEMOTH**, one of the three synths, with a wobble you can draw.

![BEHEMOTH filling the window: a box of scratched black steel with the skull of a horned boar in the middle, red displays behind glass, and rows of chrome knobs in rings of light](docs/images/behemoth.jpg)

**All twelve devices**, in the sheet you choose them from.

![The sheet called Devices: a picture of each of the twelve, from HOOF, a hoof in a press, to WINGS, two wings made of blades](docs/images/picker.jpg)

**Tracks, with Auto Song underneath.** A whole song on our own instruments: the rows below say what plays each part.

![The Tracks page: the arrangement with its regions, the inspector on the left, samples on the right, and the dials of Auto Song at the bottom](docs/images/tracks.jpg)

**A node and its panel.** What it does, how far it reaches, and the way it travels.

![The Board with the panel of the HEAT node open: strength, color, reach and pulse, six kinds of journey, and how many bars one takes](docs/images/node.jpg)

**The Altar**, the first of the visuals. The horned skull between two speakers: its eyes are the kick and the snare, its jaw is the
bass, its needle how loud the mix is, and every flame in front of it is a pitch. The valves in the fire are the tracks: each burns as its
track sounds, and a click mutes it.

![The Altar: a horned chrome skull in front of a big red gauge, between two speakers in frames of thorned chrome, and below them a wall of fire with two rows of glass valves in it, some of them glowing](docs/images/altar.webp)

**The Deck.** The song as a record: one turn is one bar, on a saw blade with a tooth for every sixteenth, and the groove is cut as you hear it.

![The Deck: a record on a saw blade in a body of black steel, with an arm made of a spine whose beak stands on a glowing groove, two round buttons, a slot for the tempo, and ten keys from STUTTER to REWIND on both sides](docs/images/deck.webp)

**Stems.** A song brought in, its bars played with, and one of its parts slowing down.

![The Tracks page with the Stems part open: four stems cut into parts where the song changes, the pace of the song as an amber line that falls at the end of a break, three dials, and a grid that says what every bar of every stem will do](docs/images/stems.jpg)

**Eight more of the twelve visuals.** Two-bar loops, from the app's own window.

<table>
  <tr>
    <td align="center"><img src="docs/images/core.webp" width="260" alt="Core: the Chimera mark as three stones of liquid chrome, swelling with the drums, the bass and the music"><br>Core</td>
    <td align="center"><img src="docs/images/canyon.webp" width="260" alt="Canyon: flying through a red landscape made of the last bars, towards a striped sun"><br>Canyon</td>
    <td align="center"><img src="docs/images/gate.webp" width="260" alt="Gate: a three-sided tunnel with a ring for every beat"><br>Gate</td>
  </tr>
  <tr>
    <td align="center"><img src="docs/images/swarm.webp" width="260" alt="Swarm: forty thousand sparks holding a shape"><br>Swarm</td>
    <td align="center"><img src="docs/images/orrery.webp" width="260" alt="Orrery: the whole song as a dial, a ring for every track and a needle of light where it is"><br>Orrery</td>
    <td align="center"><img src="docs/images/phase.webp" width="260" alt="Phase: the left channel against the right, as glowing lines"><br>Phase</td>
  </tr>
  <tr>
    <td align="center"><img src="docs/images/broadcast.webp" width="260" alt="Broadcast: the horned skull in red dots on an old tube, its jaw open, the picture torn by a snare"><br>Broadcast</td>
    <td align="center"><img src="docs/images/throat.webp" width="260" alt="Throat: falling through rings of chrome fangs, one for every beat"><br>Throat</td>
    <td align="center"><img src="docs/images/shatter.webp" width="260" alt="Broadcast seen through broken glass"><br>through Shatter, a glass</td>
  </tr>
</table>

**The mixer.**

![The Tracks page with the mixer open: a strip of black steel for every track with lit meters, and the Stereo Out on rusted cream](docs/images/mixer.jpg)

## Get it

Build it on a Mac with Apple silicon. It takes a few seconds and needs no Xcode project. In Terminal:

```sh
xcode-select --install        # Apple's command line tools, if you don't have them
git clone https://github.com/wo1fs-1fx/chimeraDAW.git
cd chimeraDAW
./build.sh
open "dist/Chimera DAW.app"
```

Without git, use **Code › Download ZIP** at the top of this page, unzip it, and run `./build.sh` in its folder.

To take songs apart, the app needs a trained net, which is not in this repository. The first time you feed it a song it asks, and fetches one from
Meta's server: 84 MB, once. From then on it works without a network. Your songs never leave the Mac. Or put the nets into the app when you build it:
`./tools/models.sh` before `./build.sh` fetches that one, `./tools/models.sh all` the other five as well (476 MB).

It isn't signed by Apple. A copy you built yourself opens like any other app; one that came from somewhere else has to be
allowed once in **System Settings › Privacy & Security › Open Anyway**.

## First steps

1. **Open it.** A song is already playing. Space stops and starts it.
2. **Press G, then Make a Song.** It writes one on our own instruments. Turn the dials while it plays, or press **New Song**
   for another.
3. **Drop your samples on the window**, files or whole folders. Each one is listened to once: its tempo, its kind, its key.
   Auto Song can use those instead.
4. **Press D**, then **Roll the Dice**, and hear the selected track go through machines. Undo brings it back.
5. **Press Command 2 for the Board**, and drag HEAT from the tray onto the drums.
6. **Click the tempo and type one.** Everything follows.
7. **Press Command 4** and drop a finished song into the mouth. When it has come apart, press **2** for a roller of it, **D** for another, and the star
   beside its voice for a demon.
8. **Press Shift S** for the bars of its stems. Turn **Fills** up, and hold a part for a while.
9. **Press Command B** to bounce it.

The [manual](docs/MANUAL.md) has the rest. In the app, rest the pointer on anything to see what it does.

## Handy keys

| Key | What it does |
|---|---|
| Space, Return | Play and stop, go to the start |
| `,` and `.` | A bar back, a bar on |
| C, R, K | Cycle, record what you play, metronome |
| Command 1, 2, 3, 4 | Tracks, Board, Visuals, Remix |
| Shift Command O | Feed it a song. On the Remix page **1** to **0** are the ten remixes, **D** rolls again |
| Shift R | Pull the drop back like a record |
| G, Shift G | Auto Song, another one |
| Shift S, Shift Command I | Stems, bring a song in |
| Option Command P | Pop the visual out |
| D | Devices |
| E, B, X, I, O | Editor, smart controls, mixer, inspector, samples |
| Command T, Command J, L | Split, join, loop |
| Command B, Control B | Bounce, bounce regions in place |
| Shift T | Tap the tempo |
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

Nothing keeps its own time. A step, an LFO, a node on its way round the board and a riser are all worked out from one beat
count, so something added now is already in phase. Edits reach the audio thread through a lock-free queue, and it never
waits for the interface, a plug-in loading or a file. A bounce runs on an engine of its own, so it can't disturb the one you
hear.

The interface is drawn in layers. The metal that stands still is drawn once, and everything that moves goes on top of it sixty
times a second. The devices, the board's wall and the visuals are WebGL, and so is the light: every lamp that is lit shines on
the dents and thorns of the metal near it. The steel, the skull, the knobs and the machines were modelled in Blender, from the
scripts in [art/](art), and the typefaces on them are its own.

## Building and project layout

| Folder | What is in it |
|---|---|
| `engine/` | The clock, the instruments, the devices, clips and pads, nodes, the song. C++, no dependencies. `forge/` has the recipes of the app's own sounds |
| `host/` | The Mac app: speakers, Audio Units, samples, saving, bouncing, the live link, `split.mm`, which takes a song apart on the graphics chip, and `stems.mm`, which lays it out from its stems |
| `web/` | The interface. `js/acts.js` is the table of commands and keys, `js/score.js` composes the Auto Songs on our own instruments and `js/maker.js` the ones from your samples, `js/remix.js` composes the remixes and `js/lab.js` draws their page, `js/visuals.js` and `js/weird.js` draw the visuals and `js/deck.js` the record, `js/rack.js` and `js/gear3d.js` the devices. `js/chassis.js` puts up the metal, `js/light.js` lights it, `js/dials.js` has the skull, the gauge and the speaker, `js/works.js` the valves, the reel, the lever, the scope, the key wheel and the thermometer |
| `art/` | The Blender scripts that make the interface's parts (`iron.py` and `works.py`, out of `rust.py` and `gothic.py`), the mouth, the jars and what is in them (`flesh.py`), the record player (`deck.py`), the keys (`bank.py`), the sculptures of the devices and the typefaces. `./art/make.sh` makes them again |
| `blender/` | The add-on for ChimeraMX and Blender |
| `tests/` | `./tests/run.sh` checks everything that needs no window, `./tests/window.sh` uses the real one, at every size, and lets a random user loose on it. `./tests/memory.sh` weighs the page's memory over three and a half minutes on the Board, counts what a frame leaves behind for the next, and checks that WebKit still clears away what it kept when the app asks it to. None of them makes a sound. They need Node 22 or newer |
| `tools/` | `models.sh` fetches the nets that take songs apart. `auto.mjs` writes Auto Songs to files, to measure many of them with `tests/song.mm`. `levels.mjs` evens out how loud the sounds of the devices are, `ours.mjs` measures the app's own sounds and synths so that Auto Song can balance them |

## License

ChimeraDAW's code is free software under the [GNU General Public License, version 3 or later](LICENSE): use it, change it
and share it, and keep what you share under the same license. The Chimera logo is not covered by it. Bundled third-party pieces
keep their own licenses: see [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).

## Credits

- **[ChimeraMX](https://github.com/wo1fs-1fx/chimeraMX)** (formerly Mixxer): the effects, LFO shapes, reverb spaces, risers and
  impacts, spectrum and loudness come from its audio core.
- **[Demucs](https://github.com/adefossez/demucs)**, by Alexandre Défossez, Simon Rouard and Francisco Massa at Meta (MIT): the nets that take a
  song apart. What runs them here was written again for Apple's graphics chips, without Python.
- **[Spencer Sterling](https://x.com/cerspense)**'s Sentinel 2 was the inspiration for the Board. Sentinel itself is closed
  and nothing here comes from it; the step rules, the patch bay's depth rule and the rules behind the knobs and meters are
  ported from OOD Labs' public workspace (MIT).
- **Logic Pro X**: where things are, and the keys, from the tables in Apple's user guide. No code or artwork of Apple's is in
  here.
- **The plug-ins of around 2008** are what the devices and the three synths look back to. They are our own work: no code,
  sounds or pictures of those are in here.
- Modelled and rendered with [Blender](https://www.blender.org). The typefaces on the machines are its own;
  the rest is [Archivo](https://github.com/Omnibus-Type/Archivo), as in the rest of the Chimera family, and [IBM Plex Mono](https://github.com/IBM/plex) (both SIL Open Font License).

Serum is a trademark of Xfer Records, Logic Pro of Apple Inc., Blender of the Blender Foundation. ChimeraDAW is not affiliated
with or endorsed by any of them.
