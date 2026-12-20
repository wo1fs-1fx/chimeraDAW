# The ChimeraDAW manual

Rest the pointer on anything to see what it does. **?** lists every key. [Back to the front page](../README.md).

## Coming from Logic

The main window has Logic's parts in Logic's places, with Logic's default keys.

| Part | Where | Key |
|---|---|---|
| Transport, display, click, volume | Along the top | Space plays and stops, Return goes to the start, `,` and `.` a bar back or on, **C** cycle, **R** record, **K** click |
| Inspector: the region, the track, its channel strip and the Stereo Out | Left | **I** |
| Tracks, with the arrangement above them | Middle | |
| Editor: Sampler, Step Sequencer, Piano Roll or Audio Editor, whichever the track needs | Bottom | **E** |
| Smart Controls: every knob of the track | Bottom | **B** |
| **Devices**: what the track's sound goes through, in 3D | Bottom | **D** |
| Mixer | Bottom | **X** |
| **Auto Song**: dials that lay out a whole song | Bottom | **G** |
| Samples, where Logic has its Loop Browser | Right | **O** |
| Musical Typing | Floats | Command K |

**Every edge can be dragged**: the inspector, the samples, the track names, the bottom part and the board's two strips. A double-click puts one back

Rest the pointer on anything to see what it does. **?** lists every key. Command 1, 2 and 3 show the tracks, the board and the visuals, and with Option, pages open in windows of their own.

Four things are different:

- **Stop stops the song, not the clock.** The playhead stands still, but pads, keys, previews, echoes and LFOs carry on in time.
- **Instruments play patterns, A to H.** A region shows which one plays in that part of the song. Click another letter and it changes on the next bar.
- **The arrangement is made of sections.** Drag the end of one to make it longer, and everything after it moves along.
- **Record keeps what you play**, from pads, keys or MIDI, in the pattern that is playing. It doesn't record from a microphone or an input.

## Auto Song

Press **G**, then **Make a Song**. It writes a whole song on the app's own instruments and sounds: a sub, two basses that answer each other, drums with a break under them, stabs, bells, pads, rooms, voices, and effects that lead into every drop. Everything lands on the timeline as tracks like any other. Change a note, turn a knob, swap a device. The song you had is kept.

To have it made from your samples instead, choose **Your Samples** under **Sounds**. It picks the ones that belong together and lays them out with one of our drum kits. Switching keeps your arrangement and your tempo, and Undo brings the other one back.

| Do this | And this happens |
|---|---|
| **New Song**, or Shift G | Another one with the same dials, from the next bar. ‹ and › go back and forward through them |
| Turn a dial | The song changes while it plays, and only in what the dial is about |
| **To the Drop** | Plays from the next drop. Roll again there, and you hear the new drop at once |
| **Sounds** and **Groove** | Who plays, our instruments or your samples, and what kind of beat. With your samples, **From** chooses which family of them it builds on |
| The tick, the dice and the lock on a part | Leave it out, roll only that part, or keep it while the rest changes |
| Click a sound, a synth or a line | Others that could play there. **Made Up** is a bass line from the dice. If you had changed that part yourself, it asks first |
| Change a region, a step or a section yourself | That part is yours now, and Auto Song leaves it alone. Click its lock to give it back |
| Turn a knob, a pad or a fader, or add a device | It stays the way you set it, whatever comes next. A synth you have turned keeps your sound and gets new notes. Choose another sound for it in its row to replace it |
| **3 Nodes**, when there are some on the Board | Nodes work on every song that comes after them, too. Click to hear it without them, and again to have them back |
| Right-click a section, **Write This Section Again** | Only that section gets new ideas |
| **Q**, or **Sync My Regions** | Regions you placed yourself go in time, in key, and level with the rest |

What keeps it sounding right: one sound owns the low end at any moment, two basses never talk at once, sounds with a clear note have to agree with each other or are moved until they do, a cut always takes a sound from the same place in the bar, and every part gets its level from how loud it really is.

## The app's own sounds

The first time it starts, the app makes 121 sounds, in a few seconds and in the background. They are calculated, not recorded: there is no sample in the app or in its source, so you can use them in anything. They are in the library with yours. The little menu beside **Samples** shows everything, only yours, or only **Chimera's**.

| Folder | What is in it |
|---|---|
| **Kits** | Six drum kits: Iron, Grave, Rust, Ice, Tomb and Wire |
| **Breaks**, **Tops** | Four-bar breaks, played a little differently every bar, and hats and shakers to put over them |
| **Notes** | Bells, choirs, bowed metal, horns and chord stabs for the sampler. All of them are an F |
| **Rooms** | Rain, an engine, whispers, a wet tunnel: something to happen in |
| **Effects**, **Cymbals**, **Voices** | Climbs, falls, impacts, crashes, and voices that aren't anybody's |

Thrown some away and want them back? The same menu has **Make Chimera's Sounds Again**.

## Your samples

Files and folders you drop on the window, or add with **Add…**, are copied into the app's own samples and listened to once: tempo, kind, loudness, where each hit starts, the key when there is one to hear, and what each bar is made of. Click one to hear it in time with the song, drag it to where it should go, or double-click it to use it on the selected track.

They live in `~/Library/Application Support/Chimera DAW/Samples`.

## Tracks

| Do this | And this happens |
|---|---|
| Drag a sample onto a track, or below them | A region, on the beat. Below the tracks it gets a track of its own |
| Drag a region, or Option-drag | Moves it, or copies it. What it lands on makes room |
| Drag its edges | Trims it. The upper right edge loops it; the upper corners fade it |
| Command T | Splits at the playhead. **T** has the scissors, eraser, glue and mute tools |
| Drag along the top of the ruler | The **cycle**: the song goes round those bars until you press **C** |
| Click the ruler | The song goes there |
| Click a region | Its settings are on the left, and it opens underneath: start, length, loop, gain, pitch, fades, speed and tempo |

At the song's own tempo a region plays exactly as it is in the file. At another tempo it keeps its pitch, and its hits stay on the beat. Hold Command while you drag to ignore the grid.

**The colors of a waveform** say what is in it: violet for lows, ice for the middle, white for what is bright. The part that is sounding is lit.

## Sections

| Do this | And this happens |
|---|---|
| Drag a section's right end | It gets longer or shorter, and everything after it moves along |
| Double-click that end | Type how many bars it has |
| Drag its middle | It moves to another place in the song |
| Double-click its name | Rename it |
| Right-click it | Cycle it, bounce it as a loop, split, join, copy, write it again |

The strip along the top of the board does the same.

## Tempo

Click the tempo in the display and type it, to the thousandth if you like. The arrows move it by one, with Shift by a tenth, with Option by a hundredth. **Tap** (or Shift T) takes it from your hand. Dragging the number works too. Everything follows: samples, echoes, LFOs, Serum.

## Sampler and drums

- **Sampler.** Drop a loop on it and choose **Slice it across the pads**: it is cut at its hits, at equal lengths or at each beat, and pattern A plays it as it was. B to H put it back together differently. Or put a different sound on each pad. Click a pad or a slice to hear it at once.
- **Moving a cut** keeps the patterns. Slicing again, or over pads that hold something else, asks first.
- **Drums.** **Kit** in the header changes what plays the pattern: one of our six kits, or the drums built into HAMMER. Each lane can also be a sample of yours, or both. Drop a whole drum loop on the track and the app finds the kick, the snare and the hats in it, and writes down what they play. If it doesn't sound like drums, it asks.
- **Grooves**, **Fill** and **Humanize** are in the header. Under the steps you can draw velocity, chance, note repeat and start offset.
- **Command K**, then **A to K**, play the pads. So does a MIDI keyboard or pad controller, from C1 up.
- If a track is muted, or another one is soloed, the app says so when you play it.

## Devices

Press **D**. The sound of the selected track goes through its devices from left to right. They stand there as objects, joined by cables that show it passing, and each one does what you hear: the hoof stamps when it crushes, the skull comes apart on every glitch.

![The Devices part: a wobble bass whose sound goes through a talking filter and a glitch box, each a machine of dark chrome](images/devices.jpg)

| Do this | And this happens |
|---|---|
| **Add Device…** | Twelve to choose from, with pictures. They join without a click, so try them while the music plays |
| **Roll the Dice** | Puts a whole chain together that suits the track. Undo brings the old one back |
| Drag a knob up or down | It turns. Shift is fine, double-click resets, right-click types a number or lists the choices |
| The name over a device | Its sounds. ‹ and › try one after the other, each about as loud as the last |
| Drag a device along the chain | It changes its place, and the order is what you hear |
| Option-drag | Turns them round, to look at them. Dragging beside them does too |
| Right-click one | Copy, paste, duplicate, move it to another track, take it off |

Channel strips list them under **Audio FX**, as Logic does: click one to see it, Option-click to switch it off. A module on the board has a small button that leads to them, also Echo, Space and the Stereo Out. Up to eight fit on a track, and a plug-in comes after them. Whatever is on them, the tracks stay exactly in step, and everything is in your bounce.

| Device | What it does | If you remember |
|---|---|---|
| **HOOF** | Two kinds of dirt, a filter and a squash | CamelCrusher |
| **CERBERUS** | Distorts lows, middle and highs apart, with eight kinds of teeth and a howl | Ohmicide |
| **GULLET** | A filter that talks: it goes from one vowel to another, in time | Talk boxes |
| **LUNG** | Moves volume and filter along a curve you draw on its display | LFOTool |
| **SHRAPNEL** | Sixteen steps of stutters, rolls, tape stops and crushes. Click a pad to put one there, right-click to choose which | Glitch |
| **GOAT** | One knob: louder and thicker | Sausage Fattener |
| **VISE** | Squeezes three bands from above and below | OTT |
| **OUROBOROS** | Phaser, flanger and chorus | |
| **ANVIL** | A compressor. It can also listen to the kick | |
| **SCALPEL** | An equalizer. Drag the points on its display, scroll for how wide | |
| **RELIC** | An old record: dust, crackle, warp, hum, and a button that stops it. The needle lifts where the track rests | iZotope Vinyl |
| **WINGS** | How wide it is, with the bass kept in the middle | |

They are our own, in the spirit of what is on the right. None of its code, sounds or pictures is in here.

### Three synths for it

In **New Track**, or under **Add a head** on the board:

- **BEHEMOTH**, for wobble basses: two waves that change shape, two filters, and a wobble you can draw. If you remember Massive, you know where to start.
- **BASILISK**, for growls and talking basses: four sines that twist each other, as in FM8.
- **HARPY**, for stacks of saws, hoovers and trance gates.

**Every note can wobble at its own speed.** Right-click a note in the piano roll, or choose **Wobble** under it and draw. The notes show how fast each one moves.

## The board

The same song as a patch. Every track is a **head**, sound runs along the cables from left to right, and the dots are notes on their way.

| Do this | And this happens |
|---|---|
| Click a letter, A to H | That head changes pattern on the next bar. Click the lit one to let it rest |
| Drag a knob | It glides there. Shift is fine, double-click resets. Rates and shapes wait for the next sixteenth |
| Click a section in the strip | The song jumps there on the next bar |
| **Add a head** | Serum 2, Serum, a Chimera head, another plug-in, or your own audio |
| Drag a jack from NERVE onto a knob | The knob moves in time |
| Hotter, Darker, Longer, Mutate ... | Changes this section. With Shift, the whole song |
| Type in the box | `darker and busier`, `tempo 170`, `key of g minor`, `jump to roar`, `loop bars 5 to 8`, `add serum 2` |
| Hold 1 to 8 | Stutter, roll, tape stop, reverse, half-time, gate, crush, sweep |

### Nodes

Drag one from the tray onto the board. Every module its ring touches goes through it, the nearer the more.

| Node | What it does | Its own knob |
|---|---|---|
| **FROST** | Closes the sound from the top, like a filter | Ring |
| **THIN** | Takes the bottom away | Ring |
| **HEAT** | Drives it until it glows | Color |
| **DUST** | Grinds it down into coarse steps | Grain |
| **STATIC** | Adds noise that follows the sound | Pitch |
| **FOG** | Sends it into the reverb | Drown |
| **RIPPLE** | Sends it into the echo | Drown |
| **STROBE** | Chops it, in time | Rate |
| **WARP** | Sweeps a comb through it | Speed |
| **VOID** | Swallows it | Depth |

- **Drag its ring**, or scroll over it, to reach further.
- **Give it a journey**: orbit, sway, a figure of eight, wandering, once every so many bars. Or hold Option and drag it the way it should go, in time with the music: it repeats that, in time. A journey belongs to the song: at the same place in the song a node is always at the same place on the board, so a bounce sounds the way you heard it.
- **Pulse** makes it breathe with the kick.
- Put one on **OUT** and it works on the whole mix. On **SPACE** or **ECHO** it changes only the reverb or the echo.
- A node stays with the module it is on when tracks are added or deleted. When its own track goes, it is switched off.
- Small orbs beside a track show which nodes are touching it. The tray has one switch for all of them.

### Serum and Serum 2

- **Presets** load straight from disk, with search. A new one loads in a second copy of the plug-in and takes over on the bar line, so the music never breaks.
- **Open** shows Serum's own window. Its knobs and the ones in the app follow each other.
- **The macros** carry the preset's own names. **Add a Knob** puts any other Serum control there: click it, then move that control in Serum.
- Serum hears the song's beat and tempo, so its LFOs, arps and delays are in time too.
- Any other Audio Unit works the same way. **Audio FX** on a channel strip puts SerumFX, OTT, ShaperBox and the rest on a track, after its devices.

## Visuals

Command 3. All of them are drawn from what the engine says it is doing, so they land when the music does.

| | What it shows |
|---|---|
| **Core** | The mark in liquid chrome: drums on top, bass on the left, music on the right |
| **Canyon** | The last bars as a landscape you fly through. The lows are its walls |
| **Gate** | Three walls for drums, bass and music, with every beat a ring |
| **Swarm** | Forty thousand sparks that take another shape in every section |
| **Orrery** | The whole song as a dial, a ring for every track. Click it to go there |
| **Phase** | Left against right |
| **Memory** | Every pitch of the last bars |
| **X-ray** | What every track is made of, and which two fight for the same place down low |

Left and Right or 1 to 8 change them, **F** fills the screen, **A** takes another one for every section. The button beside it opens them in a window of their own, for another screen.

## Bouncing

**Command B** opens the Bounce sheet. It works many times faster than the song plays, and the music goes on meanwhile.

![The Bounce sheet: what to bounce, which files, what happens at the end, how often round, and the format](images/bounce.jpg)

- **What**: the cycle, a section, the whole song, or the regions you chose.
- **At the end**: *It loops* lays what still sounds at the end over the beginning, so the file goes round without a seam. The file also says where it loops, its tempo and its beats, for the programs that read that.
- **Files**: the mix, every track, or both, in 16 or 24 bits or 32-bit float.

**Control B** bounces the chosen regions **in place**: loops and nodes and all, they become one piece of audio on a track of its own with the same fader, pan and sends, and the old ones go silent. The song sounds as it did. On the board the new track stands where no node reaches it, because what the nodes did is in it already. **Bounce to Samples as a Loop**, in a region's menu, puts it in your samples instead.

**Shift Command B** records the output as it plays, with everything you do to it. Files go to `Music/Chimera DAW`.

## Saving

The song saves itself as you work, and Command S keeps it in a file of its own. When a new song takes the place of one you haven't saved, a copy goes to `Music/Chimera DAW/Kept songs`.

## ChimeraMX and Blender

See [blender/README.md](../blender/README.md).

## If something is wrong

- **It opened without plug-ins.** The last time, it closed while a plug-in was loading, so it left them out to be safe. The message has a button to load them.
- **It draws slowly, or is too much to look at.** View, Plain Look draws everything flat, with lines. The music is never affected: it has threads of its own.
- **Auto Song says some of our sounds are missing.** The message has a button that makes them again. It takes a few seconds. A song that needs them gets them back by itself.
- **No sound.** The volume at the top right is the app's own. If a track is muted, or another one is soloed, the app says so when you play it.
