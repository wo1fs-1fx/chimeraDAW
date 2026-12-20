# chimeraDAW

<p align="center">
  <img src="docs/images/icon.png" width="160" alt="ChimeraDAW icon: three stones of black chrome with lit edges, on a dark tile">
</p>

<p align="center"><strong>A music studio whose clock never stops.</strong></p>

ChimeraDAW is part of the Chimera family of apps,
[Chimera](https://chimera.engineering).

![The app during a drop, all in dark chrome. Below the tracks stand two machines joined by a cable: a synth with the skull of a horned boar that opens its jaw with every wobble, and a filter that is an iron jaw and talks](docs/images/devices.webp)

<sub>Two bars of a wobble bass on its way into a talking filter. The song is made from test sounds.</sub>

Whatever you add, turn or swap lands in time and in key, while the song plays on. It writes whole songs on its own
instruments or from your samples, hosts **Serum**, **Serum 2** and your other Audio Units, and can drive a 3D scene in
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
- **Devices**: twelve effects and three synths in the spirit of the dubstep years, as machines of dark chrome you can turn
  round. A crusher that stamps, a filter that talks, a glitch box that comes apart on the beat. Each comes with sounds to
  choose from, and a dice puts whole chains together.
- **The Board**: the same song as a patch of modules and cables. Drag **nodes** onto it, such as FROST, HEAT, STROBE or
  VOID, and whatever their ring touches goes through them. They can travel, in time.
- **Auto Song**: writes a whole song on the app's own synths, drums and sounds, or lays one out from your samples, with
  dials to change it while it plays. Every note, knob and device in it is yours to change.
- **Its own sounds**: 121 of them, from drum kits and breaks to choirs and rooms. The app calculates them the first time
  it starts. There isn't a single recording in it.
- **Visuals**: eight ways to see the music, from liquid chrome to an X-ray of who is in whose way.
- **Bounce** the cycle as a loop without a seam, a section, the song, or every track, many times faster than it plays. Or
  turn regions into audio in place.
- **Serum and Serum 2**, or any Audio Unit. A new preset takes over on the bar line, without a gap.
- **Blender**: a live link and an add-on, so a scene follows the kick, the bass and the drop.

## Screenshots

**The Board, during a drop.** Every track as a module, with cables that carry its sound. HEAT makes the floor round it
smolder, VOID bends it.

![The Board: modules of chrome on a dark floor of triangles, joined by cables that show their sound, with four nodes between them](docs/images/board.webp)

**BEHEMOTH**, one of the three synths, with a wobble you can draw.

![BEHEMOTH filling the window: a box of brushed black steel with the skull of a horned boar in the middle, displays behind glass, and rows of chrome knobs in rings of light](docs/images/behemoth.jpg)

**All twelve devices**, in the sheet you choose them from.

![The sheet called Devices: a picture of each of the twelve, from HOOF, a hoof in a press, to WINGS, two wings made of blades](docs/images/picker.jpg)

**Tracks, with Auto Song underneath.** A whole song on our own instruments: the rows below say what plays each part.

![The Tracks page: the arrangement with its regions, the inspector on the left, samples on the right, and the dials of Auto Song at the bottom](docs/images/tracks.jpg)

**A node and its panel.** What it does, how far it reaches, and the way it travels.

![The Board with the panel of the HEAT node open: strength, color, reach and pulse, six kinds of journey, and how many bars one takes](docs/images/node.jpg)

**Visuals.** Two-bar loops, from the app's own window.

<table>
  <tr>
    <td align="center"><img src="docs/images/core.webp" width="260" alt="Core: the Chimera mark as three stones of liquid chrome, swelling with the drums, the bass and the music"><br>Core</td>
    <td align="center"><img src="docs/images/canyon.webp" width="260" alt="Canyon: flying through a landscape made of the last bars, towards a striped sun"><br>Canyon</td>
    <td align="center"><img src="docs/images/gate.webp" width="260" alt="Gate: a three-sided tunnel with a ring for every beat"><br>Gate</td>
  </tr>
  <tr>
    <td align="center"><img src="docs/images/swarm.webp" width="260" alt="Swarm: forty thousand sparks holding a shape"><br>Swarm</td>
    <td align="center"><img src="docs/images/orrery.webp" width="260" alt="Orrery: the whole song as a dial, a ring for every track and a needle of light where it is"><br>Orrery</td>
    <td align="center"><img src="docs/images/phase.webp" width="260" alt="Phase: the left channel against the right, as glowing lines"><br>Phase</td>
  </tr>
</table>

**The mixer.**

![The Tracks page with the mixer open: chrome fader caps and lit meters](docs/images/mixer.jpg)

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
7. **Press Command B** to bounce it.

The [manual](docs/MANUAL.md) has the rest. In the app, rest the pointer on anything to see what it does.

## Handy keys

| Key | What it does |
|---|---|
| Space, Return | Play and stop, go to the start |
| `,` and `.` | A bar back, a bar on |
| C, R, K | Cycle, record what you play, metronome |
| Command 1, 2, 3 | Tracks, Board, Visuals |
| G, Shift G | Auto Song, another one |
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

The interface is drawn on one canvas, with the devices, the board's floor and the visuals in WebGL behind it. Its metal, its
orbs and the machines were modelled in Blender, from the scripts in [art/](art), and the typefaces on them are its own.

## Building and project layout

| Folder | What is in it |
|---|---|
| `engine/` | The clock, the instruments, the devices, clips and pads, nodes, the song. C++, no dependencies. `forge/` has the recipes of the app's own sounds |
| `host/` | The Mac app: speakers, Audio Units, samples, saving, bouncing, the live link |
| `web/` | The interface. `js/acts.js` is the table of commands and keys, `js/score.js` composes the Auto Songs on our own instruments and `js/maker.js` the ones from your samples, `js/visuals.js` draws the visuals, `js/rack.js` and `js/gear3d.js` the devices |
| `art/` | The Blender scripts that make the interface's parts, the sculptures of the devices and the typefaces. `./art/make.sh` makes them again |
| `blender/` | The add-on for ChimeraMX and Blender |
| `tests/` | `./tests/run.sh` checks everything that needs no window, `./tests/window.sh` uses the real one, at every size, and lets a random user loose on it. Neither makes a sound. They need Node 22 or newer |
| `tools/` | `auto.mjs` writes Auto Songs to files, to measure many of them with `tests/song.mm`. `levels.mjs` evens out how loud the sounds of the devices are, `ours.mjs` measures the app's own sounds and synths so that Auto Song can balance them |

## License

ChimeraDAW's code is free software under the [GNU General Public License, version 3 or later](LICENSE): use it, change it
and share it, and keep what you share under the same license. The Chimera logo is not covered by it, and bundled
third-party pieces keep their own licenses: see [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).

## Credits

- **[ChimeraMX](https://github.com/wo1fs-1fx/chimeraMX)** (formerly Mixxer): the effects, LFO shapes, reverb spaces, risers and
  impacts, spectrum and loudness come from its audio core.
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
