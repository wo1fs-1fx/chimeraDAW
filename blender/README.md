# Chimera DAW Link

The song playing in Chimera DAW moves things in Blender and in [ChimeraMX](https://github.com/wo1fs-1fx/chimeraMX): its
exact beat, every drum hit, the bass, the drop. Live while it plays, and frame by frame in a render.

![Three stones of dark chrome with lit edges, hanging inside a ring of blue spectrum bars over a polished black floor](starter.png)

<sub>The starter scene. The drums drive the top stone, the bass the left one, the music the right one.</sub>

It needs a Mac, Blender 5.2 or newer, and Chimera DAW on the same Mac.

## Install

In Chimera DAW choose **File › ChimeraMX and Blender…**

**Blender:** press **Put the Add-on into Blender**, then start Blender again if it was open. Or press **Show the Add-on**
and drag `chimera_daw.zip` onto Blender's window. Both last.

**ChimeraMX:** press **Put the Add-on into ChimeraMX**. Use the button here: an add-on you drag into ChimeraMX yourself is
gone when you close it, because ChimeraMX starts with a fresh list of add-ons every time. The button takes care of that. The
same by hand, from the folder the zip is in:

```
/Applications/ChimeraMX.app/Contents/MacOS/Mixxer --background --python chimera_daw/install.py -- chimera_daw.zip
```

## Blender, live

1. Press **N** in the 3D view and open the **Chimera DAW** tab.
2. Press **Connect**. If the DAW isn't open yet, the add-on waits for it, and finds it again whenever you restart it.
3. Press **Starter Scene** to see something move at once. It is made in a new scene; yours stays as it is, in the scene menu
   at the top right. The starter hides the overlays in that view. The overlays button brings them back.

Connecting makes an empty called **Chimera DAW**. Its custom properties are the channels: kick, bass, beat and so on. Anything
that can have a driver can follow them.

## Make something react

Select an object and open **React**:

| What moves | What you get |
| --- | --- |
| Scale | It grows. 0.5 is half its size more on a full hit |
| Height | It jumps, in metres |
| Spin | It turns: a step with every kick, or steadily with the beat |
| Glow | The emission of its material. An object without a material gets one |
| Light Power | 2 is twice its power more |
| Node Input | Any number, switch or vector on a Geometry Nodes modifier |

Pick a **Channel** and an **Amount**, press **React**. Scale, height and spin sit on top of the object's own transform, so you
can still move, turn and scale it by hand. The list below the button shows what the object follows; the X takes one away and
puts the old value back.

**Any other value:** right-click it and choose **Follow Chimera DAW**. The amount is in the box at the bottom left of the view.
The button next to **React** copies the channel and amount you set there; **Paste Reaction** is in the same right-click menu.

All of these are ordinary drivers that Blender works out without Python, so a file with them works anywhere, also with scripts
switched off.

## Render a song

1. In the DAW, **File › ChimeraMX and Blender…**, press **Write the Song**. It writes the mix, the stems and every channel
   from beginning to end.
2. Press **Open in Blender**: the song is on the timeline of a starter scene. Or open your own scene and use **Load Song…**
   in the Chimera DAW tab; the arrow next to it lists what the DAW wrote last.

The stems, laid over each other, are the mix. Tracks in a group are as loud in them as in the song. The effects of the group are
on them, too, if all that is heard of it belongs to one stem: two basses, say.

You get the mix in the sequencer, a marker for every section, the right frame range, and every channel as keys on the same
empty. What reacts live reacts in the render. The song is fitted to the frame rate of your scene, and no hit is lost between
two frames. If you change the frame rate later, the tab says so and has a button that fits it again.

You can go live over a loaded song. Its keys keep quiet until you press **Back to the Loaded Song**. A render always uses the
loaded song, and so does a file saved while live.

## ChimeraMX

**Live:** in the music tab open **Chimera DAW** and press **Follow Chimera DAW Live**. It is also the first entry of **Live
Audio from This Mac**. ChimeraMX then has the DAW's beat, hits and drops as they are, where it otherwise listens and works
them out. A visualizer set to Drums, Bass, Vocals or Other draws that stem itself. No permission to record is needed. Press
**Play** in ChimeraMX if nothing moves.

**A whole song:** **Load Song…** gives ChimeraMX the stems, the tempo, bar 1 and the sections. It has nothing to split and
nothing to guess.

None of ChimeraMX's files are changed. If a later version of it works differently, the panel says that it can't follow the DAW,
and the rest goes on working.

## The channels

| | |
| --- | --- |
| Hits, 1 and then falling | `kick` `snare` `clap` `hats` `open` `ride` `toms` `rim` |
| How loud, 0 to 1 | `drums` `bass` `vocals` `synth` `other` `fx` `mix`. The sound of the FX part also has the echo and the reverb in it, so that the parts add up to the mix; the channel is only the risers and hits |
| The beat | `beat` counts beats and never goes back, `beat_pulse` and `bar_pulse` are up on each beat and bar, `bar` is the place in the song |
| The section | `drop` `calm` (0 or 1), `build` (rises from 0 to 1), `section` (its number) |
| The DAW's knobs | `energy` `bright` `tension`, and `duck`: how far the kick pushes the rest down |
| For turning by steps | `kick_acc` goes up with every kick and never down |
| Spectrum, lows to highs | `band_00` to `band_15` |

## When nothing moves

- **"Chimera DAW isn't open":** open it. The add-on connects by itself.
- **It is connected and still:** press Play in the DAW.
- **The bars in the tab move, the object doesn't:** it may be animated in the same place, or hidden in this view. React lists
  what it follows.
- **Blender is slow:** live runs as fast as the view can be drawn. Use Solid or Material Preview while you build.
- **It moves in the view but not in the render:** load the song first. A render can't hear the DAW.
- **The add-on only listens to this Mac.** It speaks to 127.0.0.1 and to nothing else, whatever Blender's online setting says.

## Building and testing

```
./build.sh FOLDER            makes chimera_daw-1.0.0.zip there
./tests/run.sh [DAW BINARY]  every check, about a minute, without a window or a sound
./tests/install.sh [APP]     whether it goes in, stays on, and changes none of your settings. APP: ChimeraMX, of which it opens a copy for a moment
```

`chimera_daw/link.py` is the line to the DAW, without Blender in it: `python3 link.py` prints what it hears. The protocol is at
the top of [host/link.mm](../host/link.mm). GPL-3.0-or-later, like the rest.
