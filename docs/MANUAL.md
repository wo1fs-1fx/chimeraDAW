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
| **Stems**: a finished song brought in, and kept from repeating itself | Bottom | **Shift S** |
| Samples, where Logic has its Loop Browser | Right | **O** |
| Musical Typing | Floats | Command K |

**Every edge can be dragged**: the console at the top, the inspector, the samples, the track names, the bottom part and the board's two strips. A double-click puts one back.

Command 1, 2 and 3 show the tracks, the board and the visuals, and with Option, pages open in windows of their own.

Four things are different:

- **Stop stops the song, not the clock.** The playhead stands still, but pads, keys, previews, echoes and LFOs carry on in time.
- **Instruments play patterns, A to H.** A region shows which one plays in that part of the song. Click another letter and it changes on the next bar.
- **The arrangement is made of sections.** Drag the end of one to make it longer, and everything after it moves along.
- **Record keeps what you play**, from pads, keys or MIDI, in the pattern that is playing. It doesn't record from a microphone or an input.

## The machine

Red light means that something is on or sounding, and white that it is sounding right now or is too loud. Amber is solo, the cycle, and whatever is still on its way. Bone is what you have set.

| Part | What it shows |
|---|---|
| **The display**, in the middle of the console | Bar, beat and sixteenth, tempo, key, swing, and the section with the one that comes next. Click the tempo, the key or the swing to change it, double-click the bar to type where to go |
| **The map**, along its lower edge | The whole song, section by section, with a line where you are. Click a section to go there |
| **VU meters** | Left and right, as slow as such needles are. 0 is -9 dB, where loud mixes rest. They are there when the window is wide enough, and shrink before anything else does |
| **Volume** | How loud the app is. A bounce ignores it. The two lamps follow the peaks, left and right |
| **The skull** | The needle is the loudness in LUFS, as streaming services measure it. The eyes are the kick and the snare, the jaw is the bass |
| **The speaker** | The low end of the mix. Its cone is pushed by the kick |
| **The mark**, beside the name | Its three triangles light with the drums, the bass and the music. Each is a switch as well: click one to silence all the heads of that kind, and again to bring back the ones it silenced |
| **The fuse**, the tube along the bottom | How far the section has burnt down, from its first beat on the left to its last on the right. It is as bright as the mix is loud, and amber runs ahead of the fire to where a jump will leave. Click it to go to another bar of the section. What you point at is explained on its left, and the numbers on its right are late buffers, loudness and how busy the processor is. In a low window the numbers are at the top instead |

Every one of these shows something the others don't. On the board there are six more, [the works](#the-works).

**View, Gauges and Speaker** puts the skull, the speaker, the meters and the works away, which makes room for the inspector, the samples and the board. The skull also makes room by itself when a region's settings need it.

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

## Stems

Chimera DAW is also a place to finish a song that was made somewhere else. Bring in its stems from Logic or Ableton, or the finished file, and it is laid out as a song of ours: a track for every stem, cut into parts where the song changes, on the grid, at the tempo it was made at. From there it is a song like any other. Its parts can be moved, held and jumped to, every stem has its devices and the nodes of the board, and the visuals follow each stem by itself.

Press **Shift S** for the Stems part, or choose **File, Bring In a Song or Its Stems…** (Shift Command I).

| Do this | And this happens |
|---|---|
| **A Song or Its Stems…** | Choose the stems, the folder they are in, or one finished file. They are copied into your samples, under Stems. The song you had is kept in `Music/Chimera DAW/Kept songs`, and Undo brings it back. A song that can't be laid out leaves nothing behind |
| Name the files for what they are | `My Song_Drums.wav`, `Bass - My Song.wav`, `vox`, `kick`, `fx`: the word says which track it becomes. What the names have in common is the song's name, whether it comes first or last. If the whole mix lies beside its own stems it is left out, and the app says so |
| The number after **made at** | The tempo the app heard, to the hundredth. If it is wrong, click it and type the right one, or press **÷2** or **×2**. The song is listened to again and its parts are laid out anew at that tempo. The tracks keep their devices, their nodes and their mix; changes you made to the parts are lost, and Undo brings them back |
| **◂** and **▸** beside **bar 1** | Moves every stem by a beat, when the app took another beat for the one. The two undo each other exactly |
| The app finds no beat in it | It says so and brings nothing in. **Type its tempo** (under the button, or beside **Bring In…** when the panel is narrow), and the song is laid out by that |
| Bring in a song you exported again | A stem that changed comes in beside the old one, as `Bass 2`. Stems that didn't change are not copied again. The old ones stay for the songs that use them: delete them in Finder, under your samples in Stems, when nothing needs them |
| Click a stem's name in the grid | Its bars are left alone. The button at the top right of the panel brings it back, or any other audio track |

**The tempo and the bars** are found by listening: every hit of the song is folded onto one beat, and at the right tempo they all land in the same place. Bar 1 is the beat the low end keeps coming in on. It expects a steady tempo, which is what a song from Logic or Ableton has. If the tempo moves, the app says so when the song comes in.

- A song is heard between 96 and 192 BPM. One at 87 comes in at 174 with twice as many bars: press **÷2**.
- A number in a file's name counts as its tempo only if the song goes at it, or at exactly half or twice. `Wolf 174` and `Wolf 87` do; `96k`, `take 88` and `100%` don't. `174bpm` always does.
- A song longer than twenty minutes comes in up to there, and the app says so.
- A part that you make shorter stops there: its regions end where the next part's regions begin, and what is no longer heard is drawn dark.
- When the panel is narrow, what doesn't fit in a row becomes a button with a list, and the splitter moves into the menu beside **Bring In…**.

### One file into stems

A single finished file can be split into drums, bass, vocals and the rest first. The app doesn't have a splitter of its own: it uses the one **ChimeraMX** has (Demucs), and ChimeraMX's beat tracker to find bar 1. Both run on this Mac, in a few seconds a song, and nothing is sent anywhere or downloaded.

- If ChimeraMX is on this Mac with its splitter installed, the Stems part says so and there is nothing to do.
- If it isn't, **Get It from ChimeraMX…** takes the splitter out of a ChimeraMX or Mixxer app, or out of a zip that holds one, and keeps a copy of its own: 1.2 GB, in `~/Library/Application Support/Chimera DAW/Splitter`. Nothing in the one you chose is changed.
- It needs Python 3.13, which ChimeraMX and Blender 5 both carry.
- **Fast** makes four stems, **6 stems** adds guitar and piano, **Best** takes four times as long.
- **Stop** stops the splitter while it works. It also stops when you quit, and what it was working on is cleared away.
- Splitting the same file again with another model brings in that model's stems, beside the first ones.
- **Songs ChimeraMX has been through** are listed underneath. One of those comes in with the stems, the tempo, the bar lines and the parts that ChimeraMX found.

These models don't work in real time. They split the song once, and from then on every stem is a track, so its level is known at every moment.

### Keep it fresh

Three dials play with the bars of the stems, so that a song, or a part you hold for a long time, doesn't come round the same way twice.

| Dial | What it does |
|---|---|
| **Fills** | The end of a phrase is played with: the last bar of every part first, then every fourth bar |
| **Swaps** | A bar gives way to the one before it, or the one after |
| **Chops** | A piece of a bar is played twice |

| In the grid | That bar |
|---|---|
| **S** | Its last beat stutters |
| **R** | Its last two beats roll into the bar line, faster and faster |
| **–** | Its last beat rests |
| **½** | Plays its first half at half speed |
| **↔** | Is another bar of the same part |
| **C** | Has a piece of itself twice |

- **The grid** has a row for every stem and a place for every bar of the part that is playing. Amber is what is on its way, red is what is being done now. Point at a place and it says what will happen there.
- **New Dice** keeps the amounts and puts them in other places.
- **Another way each time** throws the dice again every time the song comes round. Switched off, it is the same every time.
- Every stem has dice of its own, so the drums can stutter while the bass plays on.
- It is worked out from the place in the song, so a bounce has the same bars as you heard. The pieces are joined without a click.
- A bar is only played with where the stem is there from its first beat to its last, and only another such bar is played in its place. A gap you cut into a stem stays a gap.
- A stem set to go at its own speed, whatever the song does, is never slowed, and the grid doesn't say it is.
- A long part is shown a stretch at a time: the one that is playing.

### The pace of a part

Every part can go at a pace of its own, as a share of the song's tempo, and can get there as it goes.

| Do this | And this happens |
|---|---|
| Click a part in the strip | The buttons and the two dials under it are about that part |
| **Half speed** | All of it at half the tempo |
| **Slows into the next** | Its last bar slows down to half, and the next part comes in at full speed |
| **Speeds up**, **Winds down** | It gets faster or slower all the way through |
| **Starts at**, **Ends at**, **gets there** | Any pace from a quarter to double, reached all through or in its last one, two or four bars |
| Right-click a stem's name in the grid | **Keeps Its Pitch**, or **Slows and Speeds Up like a Tape**, where the pitch falls and rises with the pace |

The amber line in the strip is the pace of the whole song. While a part with a pace of its own plays, the display at the top says **PACE** and shows the tempo of the moment. Instruments, echoes and LFOs follow, and a bounce takes as long as the song does.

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

**The colors of a waveform** say what is in it: blood red for lows, orange for the middle, white for what is bright. The part that is sounding is lit.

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

![The Devices part: the sound of a wobble bass goes through a talking filter and then a glitch box, each a box of worn black steel](images/devices.jpg)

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

### The works

When the window is 1400 points wide or more, six parts stand beside the board that each show one thing and do one thing, with the skull on the left and, where there is room for it as well, the speaker on the right. They follow what you play by hand too, while the song is stopped.

| Part | What it shows | Take hold of it |
|---|---|---|
| **Valves**, one for every head | Dark: the head rests, is muted, or is silent because another one is soloed; point at it and it says which. A faint heater: it is playing. Bright: it sounds right now. Amber: solo. With many heads the tape under each carries its number in the track list instead of its name | Click to mute, Option-click to hear it alone, Shift-click to select it |
| **The reel** | The bar, turning once. Its mark points at the beat | Drag it round to wind through the song by hand: a quarter turn is a beat. Stopped, the playhead follows your hand exactly. While the song plays it moves in whole beats and lands on the next beat, so the pulse never trips |
| **The lever** | Amber lamp: a drop is on its way | Pull it, and the next drop comes in where jumps on the board land: on the next bar, unless you changed that there. Push it back up to call that off |
| **The thermometer** | How many dB the limiter is taking off the peaks, with a line at the most of late | Drag up to push the mix into the limiter harder. The small pointer shows Push on the same marks, in dB |
| **The scope** | Every moment of the sound as a point, left against right. Upright is mono, a ball is wide, and what lies flat would vanish on one speaker. The bar under it runs from cancelling to one and the same | Drag sideways to make the mix wider or narrower |
| **The key wheel** | Twelve lamps. The notes of the key carry a little light, the key note a white one, and whatever sounds burns | Click a lamp to move the song to that key, or the middle for another scale |

A double-click on the thermometer or the scope puts Push or Width back to its usual value, 2.6 dB or 108%.

The reel, the lever and the thermometer are in the main window too, above the speaker, when it is tall enough to leave the samples their room. While a head is opened up on a board narrower than 1052 points, the works step aside for it. Plain Look leaves them out; the fuse and the switches of the mark stay.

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
| **SCREW** | Lower and heavier, as if slowed down, but still in time | Depth: 2 to 12 semitones |
| **TAPE** | A worn cassette: the speed wanders, the top is gone, it hisses | Wear |
| **PUMP** | Ducks on every beat and comes back, the way a kick pushes a mix down | Length |
| **HALF** | Half speed: every stretch plays its first half, twice as slowly | Span |
| **ROLL** | Rolls into the bar line: the last two beats repeat, faster and faster | Every: 1 to 8 bars |
| **SPIN** | Goes round between the speakers | Speed |

The last six are old tricks: slowed tapes, worn cassettes, the pumping of a sidechain, half speed, the roll before the drop, and the sound going round. Four of them show what they do: the heart of PUMP swells on the beat, the light of SPIN is where the sound is, the wheel of ROLL races while it rolls, and HALF turns half as fast as the rest.

- **Drag its ring**, or scroll over it, to reach further.
- **Give it a journey**: orbit, sway, a figure of eight, wandering, once every so many bars. Or hold Option and drag it the way it should go, in time with the music: it repeats that, in time. A journey belongs to the song: at the same place in the song a node is always at the same place on the board, so a bounce sounds the way you heard it.
- **Pulse** makes it breathe with the kick: the drum machine's, or the kick the app hears in a track called Drums, Kick, Beat or Break. A song with neither goes by whatever thumps in its audio tracks. Only Pulse and the Kick cable follow a kick that is heard; **Duck** on a channel dips under the drum machine's kick alone, so bringing in a stem never changes a mix.
- **HALF** and **ROLL** play back what just went by, so every track keeps its last five seconds while one of them is switched on. That is why they can arrive in the middle of a bar and have something to play. A HALF that is switched on in the middle of its stretch starts at the next one.
- **SCREW** and **TAPE** smear the timing a little: SCREW holds a hit back by 2 to 41 ms, a different amount each time, TAPE by about 7 ms. That is how the sound is made; keep them off what has to hit exactly.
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
| **Altar** | A head of your own, going round once every two bars, in time. The kick makes it flare, the bass lights it from the floor, the snare tears it, and the music is the embers in its rust. Every flame is a pitch. In the fire stands a valve for every head, alight as it sounds: click one to mute it, Option-click to hear it alone |
| **Core** | The mark in liquid chrome: drums on top, bass on the left, music on the right |
| **Canyon** | The last bars as a landscape you fly through. The lows are its walls |
| **Gate** | Three walls for drums, bass and music, with every beat a ring |
| **Swarm** | Forty thousand sparks that take another shape in every section |
| **Orrery** | The whole song as a dial, a ring for every track. Click it to go there |
| **Phase** | Left against right |
| **Memory** | Every pitch of the last bars |
| **X-ray** | What every track is made of, and which two fight for the same place down low |

Left and Right or 1 to 9 change them, **F** fills the screen, **A** takes another one for every section.

- **Pop Out** (Option Command P, from any page) puts the visual in a small window of its own with nothing else in it, which stays on top of the others, to watch while you work on the song. Drag it by its picture, make it any size, and choose another visual in its small bar. The lock lets it go under other windows, and a double-click fills the screen. Up to three can be open, each with a visual of its own; the app says so if you ask for a fourth. With Option, the button opens a whole window instead, for another screen or a projector.
- **Feed** shows what the pictures are made from: who is the drums, the bass, the music and the air, how loud each is right now, and three lamps for the kick, the snare and the hats. Click a name to give that place one track of its own, or the lows, the middle or the highs of the mix. The lamps go by who the Drums are: one track, then only that track; **Nothing**, then no lamps. A choice belongs to the track it was made for, and goes back to the usual in another song.
- **Audio tracks count too.** The engine listens to every audio track as it plays, so the drum stem of a song you brought in moves the pictures the way the drum machine does. It tells kick, snare and hat apart by how low and how bright a hit is, and says so 14 ms after the hit. A hat that falls on a kick or a snare is not counted by itself, and other kits may be read less cleanly than a plain two-step: the Feed's lamps show what it hears.
- **Turn**, on the Altar, sets how long the head takes to go round: one, two, four or eight bars.

**The head is yours.** It is an animation on three sheets in `web/art`, made by `art/head.py` from a gif or a folder of pictures on black: `python3 art/head.py my.gif web/art`. Its colors are left behind, and the app paints it as dark steel from how bright every spot was. Where it had color, it rusts.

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
- **It draws slowly, or is too much to look at.** View, Plain Look draws everything flat, with lines, and leaves the works beside the board out. View, Gauges and Speaker only puts the skull, the speaker, the meters and the works away. The music is never affected: it has threads of its own.
- **Auto Song says some of our sounds are missing.** The message has a button that makes them again. It takes a few seconds. A song that needs them gets them back by itself.
- **A song I brought in is not on the beat.** In the Stems part, the number after **made at** is the tempo the app heard: type the right one, and the song is laid out again. **◂** and **▸** move bar 1 by a beat, and undo each other.
- **A song comes in with twice as many bars as it has, or half.** The app hears every song between 96 and 192 BPM. Press **÷2** or **×2**.
- **I exported a stem again and still hear the old one.** Bring the song in again: the stem that changed comes in as a new file beside the old one.
- **The app's memory creeps up while it is open.** It shouldn't any more. Up to 0.10.0 the page that draws the window gained about 15 MB a minute on the Board for as long as it was open: it made every picture out of new parts, sixty times a second, and WebKit, which draws the page, kept a good share of the old ones. Since 0.10.1 a picture that looks like the one before is made out of the same parts, which left about 1 MB a minute. Since 0.10.2 the app asks WebKit once a minute to clear away what it kept, and the page stays where it started: over half an hour on the Board it held 82 to 86 MB, where without the clearing it went from 87 to 118. Each clearing holds the picture up for about 7 thousandths of a second, less than half a frame, and the music has threads of its own. The app asks through a call that WebKit made for its own tests; if a later macOS takes it away, the app carries on as 0.10.1 did. (What changing numbers used to add on top, about 130 MB in two minutes, went in 0.10.0.) If the system ever stops that page it starts again by itself within a second, and the music does not notice. Quitting and opening the app gives all of it back.
- **The Stems part says the splitter isn't on this Mac.** It is ChimeraMX's. **Get It from ChimeraMX…** copies it from the app, or from a zip that holds it.
- **No sound.** The volume at the top right is the app's own. If a track is muted, or another one is soloed, the app says so when you play it.
