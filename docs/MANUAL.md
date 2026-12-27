# The ChimeraDAW manual

For version 0.18.0. [Back to the front page](../README.md).

Open the app for the first time and it plays. The song is called "Low Ceiling" and is there to be taken apart. Over it lies a sheet that asks what you would like to do. Nothing can go wrong here: Space stops the music and starts it again, Command Z takes back what you did last, and when you rest the pointer on something, a note says what it does.

![The sheet a song begins with: four ways to go, under Make a Track three whole songs, four small ones and an empty one, and below them the songs that were open last](images/start.webp)

**You want music that goes on all evening.** Click **Just Play**. The app writes songs while you listen and mixes each into the next as a DJ would. Songs of yours are welcome, too. [Endless](#endless) says how to steer it, and [DJ](#dj) how to do the mixing yourself.

**You want to remix a song.** Click **Remix a Song** and choose a file, or drop one on the window. It comes apart into its drums, its bass, its vocals and its music, on this Mac, in a few seconds. The first time it may have to fetch [the net](#one-file-into-stems) for that, and it asks before it does. Then press **2**, **3**, **4** and so on: every key is another song made out of yours. [Remix](#remix) has all twenty-one of them.

**You want to make a track of your own.** Under **Make a Track** are three whole songs to take apart, four small ones to begin with, and an empty one. [Beginning](#beginning) leads you from nothing to your first note.

**You come from Logic.** You want tracks, a mixer and a piano roll. They are where you expect them and have the keys you know. [Coming from Logic](#coming-from-logic) says what is different and shows you round in ten minutes.

![The Tracks page: at the top the transport and the display, on the left the inspector, in the middle the tracks in colored regions, below them the piano roll, on the right the samples](images/tracks.webp)

**What is where.** [Beginning](#beginning) · [Coming from Logic](#coming-from-logic) · [The window](#the-window) · [The two looks](#the-two-looks) · [Endless](#endless) · [Auto Song](#auto-song) · [Remix](#remix) · [DJ](#dj) · [Stage View](#stage-view) · [Stems](#stems) · [Sounds and samples](#sounds-and-samples) · [A voice from words](#a-voice-from-words) · [MIDI files](#midi-files) · [Tracks](#tracks) · [What happens next](#what-happens-next) · [Piano roll](#piano-roll) · [Sampler and drums](#sampler-and-drums) · [Recording](#recording) · [Controllers](#controllers) · [Automation](#automation) · [The mixer](#the-mixer) · [Groups and sends](#groups-and-sends) · [Note play](#note-play) · [Devices](#devices) · [Synths and plug-ins](#synths-and-plug-ins) · [The Board](#the-board) · [Visuals](#visuals) · [Bounce](#bounce) · [Film](#film) · [Saving](#saving) · [Sleep](#sleep) · [ChimeraMX and Blender](#chimeramx-and-blender) · [If something is wrong](#if-something-is-wrong) · [All keys](#all-keys)

## Beginning

**New Song…** in the menu **File** (Command N) asks what you would like to do. The song that is open goes on playing underneath, and **Not Now**, Escape or a click beside the sheet changes nothing. The very first time you open the app the sheet comes by itself. After that the app opens with your last song, as you left it, or with [a starting song](#settings) you have chosen.

| | |
|---|---|
| **Just Play** | Switches [Endless](#endless) on: music without an end, made as it plays |
| **Remix a Song** | Takes you to the [Remix](#remix) page and asks for a song |
| **DJ** | Takes you to the [two decks](#dj) |
| **Make a Track** | A whole song to take apart, a small one to begin with, or nothing at all |

The first row of **Make a Track** has three whole songs, written by hand: **Low Ceiling**, heavy half-time at 175 BPM, **Concrete Frog**, riddim at 145, and **Iron Weather**, dubstep at 140. Look into them to see how something is done. Or keep the drums, throw out the rest and write a song of your own over them.

The row below has four small ones, each with a beat, a bass, a soft part and an arrangement: **Drum and Bass** at 174 BPM, **Dubstep** at 140, **Hip-Hop** at 90 and **Techno** at 134. All of them are the same every time, and every note in them is yours from the start: Auto Song doesn't write over them. **Empty** has one section of sixteen bars and no tracks, and asks for the first one at once.

- **The very first time,** the app is still making its own sounds. A small song you choose there begins by itself as soon as they are ready, which takes about a quarter of a minute. The whole ones need none of them.
- **Your own templates.** **Save as Template…** in the menu **File** keeps the open song under a name, and it joins the row under **Make a Track**. What you begin with it is a new song, and the template stays as it was. The small cross on a template removes it.
- **A starting song of your own.** Save a song as a template and choose it in the [settings](#settings) under **Starting song**. It stands first in this sheet and on the [shelf of the DJ page](#ready-made-songs), and if you like, the app opens with it every time.
- **Recent songs** are what you had open last, each with a small picture of its arrangement: every line is a track, and the lighter stretches are the drops. "Kept" means that you never saved it, and that the app kept a copy when another song took its place. **Open Recent** in the menu **File** has the same list.
- **Every new song has a name of its own,** so two bounces are never called the same. Double-click it at the top to change it. Once you save the song, it is called what its file is called.

### From nothing to your first note

1. Press Command N and click **Empty**. A sheet with all the instruments comes by itself. At its top stands how the new track begins, and here it is **Empty**, too.
2. Click **Bass**. The piano roll opens below, two bars long, and the song goes round over it. If something else is open there, click **Open the Editor** in the message.
3. Click in it. That is your first note, and you hear it every time the playhead passes. Drag it up or down for another pitch, and drag its right end to make it longer.
4. Or play it. Command K makes a keyboard of the letters of your Mac, and a MIDI keyboard works as well. **R** begins to record, and **R** again ends it. One Undo takes back all of it.
5. Press Option Command N for another track and click **Drums**. Every row is a drum and every box a sixteenth. Click the boxes you want to hear.

An empty track is in the section you are in, and rests in the others. Double-click where it rests to bring it in there.

In a song that wasn't empty, a new track begins **With a Groove**: it has eight patterns that fit the song, and plays from the next bar. Choose **Empty** instead, and the sheet remembers it for this song. And if a track came with a groove and you want a part of your own after all, **Clear All Patterns** in the menu **Track** takes every note out of it at once.

## Coming from Logic

The parts are in Logic's places and have Logic's default keys.

| Part | Where | Key |
|---|---|---|
| Transport, display, metronome and volume | Along the top | Space plays and stops, Return goes to the beginning, `,` and `.` a bar back or on, **C** is the cycle, **R** records, **K** is the metronome |
| Inspector: the region, the track, its channel strip and the Stereo Out | Left | **I** |
| The tracks, with the arrangement above them | Middle | |
| Automation, a line over every track | On the tracks | **A** |
| Editors: piano roll, step sequencer, sampler or audio editor, whichever the track needs | Below | **E** |
| Smart Controls, every knob of the track | Below | **B** |
| Mixer | Below | **X** |
| The instrument itself, where a click in Logic takes you into Serum | Click **Type** in the inspector, or the slot at the top of a channel strip | **Option E** |
| Patches, where Logic has its Library | Beside the track | **Y** |
| Samples, where Logic has its Loop Browser | Right | **O** |
| Musical Typing | Floats | Command K |

Three more parts below the tracks are not in Logic: [Devices](#devices) (**D**), [Auto Song](#auto-song) (**G**) and [Stems](#stems) (**Shift S**).

Most of the rest is as you know it, too: [recording a voice](#recording-sound) and [swiping its takes together](#takes), [locking and slipping regions](#every-day), [crossfades](#fades-and-crossfades), [pulling a hit onto the beat](#hits-on-the-beat), [markers](#markers), [groups](#groups-and-sends), [freezing a track](#tracks-that-rest), [learning a controller](#controllers), [bouncing in place](#bounce), [MIDI files](#midi-files) in and out.

This is different:

- **Stop stops the song, not the clock.** The playhead stands still, but pads, keys, echoes and LFOs carry on in time.
- **Instruments play patterns, A to H.** Every track has eight, and a region says which one plays there. The letters are over the editor. Click another, and the region changes to it on the next bar.
- **Or they have regions, like in Logic.** Right-click an instrument and choose **Use Regions Here**. Its regions can lie anywhere then, and be as long as you like. [How that works](#regions-of-notes).
- **The arrangement is made of sections.** Drag the end of one to make it longer, and everything after it moves along. A song doesn't even have to play them in their order: [What happens next](#what-happens-next).
- **A bar has four beats.** There is no other time signature.

### The first ten minutes

A walk round "Low Ceiling", the song that is there the first time you open the app. Choose **Not Now** on the sheet and it is yours. Later it is the first one under **Make a Track**.

1. The song is playing. Click in the ruler to go somewhere else in it.
2. Click a region of YAWN, one of its basses. Its notes are below. Click where nothing is to write one, double-click one to be rid of it.
3. Click another letter over the notes. From the next bar the bass has another line there. Command Z brings the old one back.
4. Press **E**, and its whole synth is on one page. Click through the sounds on the left while the song plays: each of them plays the same notes. Escape leads back.
5. Press **D**, then **Roll the Dice**: YAWN gets a chain of effects that suits a bass. Roll again until you like it.
6. Press Option Command S and choose **Wobble Bass**. It comes in on the next bar, in key, with patterns of its own for most of the sections.
7. Press **D** again to put the devices away, and drag a sample from the list on the right to the free place below the last track. It gets a track of its own, lands on the beat and goes along with the tempo. If the list is still empty, the app is making its own sounds. It does that once, and it takes a few seconds, or longer on a slower Mac.
8. Press **X** for the mixer, and **A** for a line over every track. Click on a line to draw what its volume does.
9. Command S keeps the song in a file, Command B makes a sound file of it.

And if you are looking for something and don't know where it is, press Shift Command P and type its name. That is [Find anything](#find-anything).

## The window

**Five pages.** Command 1 to 5, or the tabs at the top: **Tracks**, **Board**, **Visuals**, **Remix** and **DJ**. They all show the same song, and the music doesn't care which one you look at. Beside them is a small screen: that is [Stage View](#stage-view), which can be read from the other side of the room. Option-click any of them, and it gets a window of its own. So do the mixer and the devices, in the menu **Window**. Those can be closed at any time. Closing the main window quits the app, and the music with it.

**The top.** It is on every page:

| Part | What it does |
|---|---|
| The name of the song | Double-click it to rename the song |
| **Endless**, **Red Chrome** | Two switches: [music that doesn't stop](#endless), and [the other look](#the-two-looks) |
| The seven buttons on the left, on the Tracks page | Open and close the inspector and the parts below the tracks |
| The transport | As in Logic. The pencil is [Write Automation](#written-by-hand), and right of it is [Keep That](#keep-that) |
| **To the drop** | The next section that is a drop comes in on the next bar. Meanwhile the button counts down in amber. Press it again to call it off |
| **Bar**, **Beat**, **Div** | Where the song is. Drag a number to wind by hand, double-click to type a bar |
| **BPM**, **Key**, **Swing** | Drag the tempo or the swing, or click it and type. Click the key to choose another, and the instruments follow from the next bar |
| **Launch** | When what you start by hand comes in: [Launch on the phrase](#launch-on-the-phrase) |
| The section | What plays, and what comes next in how many bars. Click it for all sections, or for **Hold this section**, which goes round until you let go |
| The strip under the numbers | The whole song, section by section. Click one to go there |
| Undo, redo, the metronome and **Bounce** | Four small buttons, right of the display or, in a smaller window, in the line above it |
| Volume | How loud the app is. A bounce ignores it |
| The last button, on the Tracks page | Opens and closes the list of samples |
| **?** | Every key there is |

Four things are only there when they have something to say: an amber **Solo** when a track is soloed (a click lets everybody be heard again), the name of a [listening check](#hearing-the-mix-another-way) while one is on (a click brings the mix back), how far a bounce or a film is, and a red clock while the output is being recorded.

**The foot.** On the left stands what the pointer is on. The line beside it is the section, from its first bar to its last. Click it to go to another bar. On the right are **Dropouts** (how often the sound came too late, which should be 0), the loudness, and how busy the processor is. A click on that says [what costs how much](#tracks-that-rest).

**The colors.** Blue is on. Amber is on its way, or soloed, and the cycle and **Write Automation** are amber while they are on. Every track has a color of its own and keeps it on every page. A track that can't be heard is gray.

**The edges.** Drag them between any two parts. A double-click puts one back.

### Find anything

Shift Command P opens a field that finds everything by its name: every command with its key, the pages, the tracks, sections and markers of the song, new tracks, devices and their sounds, visuals, patches, the records in your crate, samples, settings, controllers, and the songs you had open last. A few letters are enough: `new tr` or just `nt` for a new track, `reverb` for every device that is one. The arrows choose, Return does it, Escape closes. What you used last stands on top the next time.

![Find anything: the word drop is typed, and below it stand the sections, the sounds and the commands that have it in their names, each with what it is or with its key](images/find.webp)

| What you choose | What happens |
|---|---|
| A command | It is done. What you can do right here stands on top, and a command of another page takes you there first |
| A device, a sound of one, or a patch | It goes on the chosen track, already set |
| A section, or a marker | The song goes there |
| A record | It lies down on the other deck |
| A sample | It is played, and shown in the list on the right |
| A setting, or a controller | Its sheet opens |
| The last line | It says what you typed to the song, in plain words, as [on the Board](#sections-on-the-board): `more space on the bass` |

What can't be used right now is faint, and the line at the bottom says why. If a key or a line of the menu bar is for another page, the app says for which one, with a button that takes you there.

### Undo

Command Z takes back the last thing you did, and there is a lot of it: sixty steps, also from one song into the next. Where a message says that something is gone, it has a button that brings it back.

**Undo History…** in the menu **Edit** (Option Z) lists the steps by name: "Moved a region of VOCALS", "Tempo 172", "Took HOOF off BASS". The newest is on top. A click on a line goes to just after that step, however far away it is. What came after it is dimmed and not lost: a click brings it back, until you change something else. **Before all of this** at the bottom is the way back to the beginning. The list stays open while the music plays.

Some things stay as you have them now, whichever step you go to: which tracks are muted or on solo, where the cycle is, and what the visuals show. How the whole song was yesterday is in the [earlier versions](#earlier-versions).

### Settings

**Settings…** in the menu **Chimera DAW** (`Command ,`) has what belongs to the app and to you, and to no song. It has four parts: **General**, **Sound**, **Songs and Files**, and **Keys and Controllers**.

| | |
|---|---|
| **Look** | **Clean**, **Red on the Drop** or **Red Chrome**: [The two looks](#the-two-looks) |
| **When the app opens** | **Last Song**: it is there as you left it. **Starting Song**: always the same one, and what was open last is kept first, if you never saved it. **Ask Me**: the sheet of [New Song](#beginning) comes first |
| **Starting song** | **Low Ceiling**, which comes with the app, or any song you have saved [as a template](#beginning) |
| **Play as soon as it opens** | Off: the song waits for the space bar |
| **No Flashing** | The same switch as [on the Visuals page](#effects) |
| **Names of the notes** | C D E, C D E with the German H, or Do Re Mi: on the keys, on the notes and in the key of the song |
| **Output** | It follows the Mac, or stays on the one you choose. If that one isn't connected, the sound comes out where the Mac plays |
| **Buffer** | How much is made ahead: 128, 256, 512 or 1024 frames, which is 3 to 21 milliseconds. Fewer answer your keys sooner, more leave room for many tracks |
| **Count-In** | How many bars of clicks come before a recording: **None**, **One Bar** or **Two Bars** |
| **Recorded notes** | They stay **As Played**, or go to the nearest line of a grid: [Playing it in](#playing-it-in) |
| **Keep That** | How much of what you have just heard it [keeps](#keep-that): 8, 16 or 32 bars |
| **Recording Offset** | For an interface that is wrong about its own delay: [Recording sound](#recording-sound) |
| **Saved by itself** | Nothing to set: what you do is written down every twenty seconds, also before a song has a name |
| **Earlier versions** | The song as it was yesterday, or an hour ago: [the list](#earlier-versions) |
| **Your name** | Written as the artist into the files you [bounce](#bounce) |
| **Samples folder**, **Crate folder**, **Endless watches**, **Bounces and recordings** | Where these files are, and the folder [Endless](#endless) takes songs from |
| **Controllers**, **MIDI Clock** | Lead to [their own sheets](#controllers) |
| **Keys and gestures**, **ChimeraMX and Blender** | Lead to [every key there is](#all-keys), and to [the add-on](#chimeramx-and-blender) |

A new output or buffer is used from the next time you open the app.

**Tips**, on the first page of it, are lines with a small light bulb that come up at the bottom now and then. Each is about something in front of you that you haven't used yet, "Try other sounds on SERPENT" for example, with the key beside it. A click does it, the cross puts it away. There is never more than one, at most one a minute, and each comes only once. None comes while you record or while Endless plays.

### The play key of your Mac

The play key of the keyboard, the one on headphones and the player in the Control Center belong to the app that played last, and that is Chimera as soon as your song has run. Play and pause are the space bar. Next goes to the next section on the next bar. While Endless is on it brings the next record in, also in the middle of a mix and while the music stands still. Back goes to the start of the section you are in, and once more to the one before.

### This manual, in the app

**Chimera DAW Manual** in the menu **Help** (Command ?) opens this manual in a window of its own, at the chapter that belongs to what you are doing: at Remix on the Remix page, at Devices when the devices are open. Put it beside the song and leave it open. The next time you ask, the same window turns to the new chapter. The field at its top searches all of it: Return goes to the first place and from one to the next, Escape brings the chapters back. It lies in the app and needs no network.

## The two looks

The app comes in graphite, with one light in ice blue. That is the clean look, and the pictures in this manual show it. The other look is **Red Chrome**: rusted black steel, thorns, red light and a skull with horns. The switch is at the top right, in the menu **View**, and on Control Command R. In Red Chrome a small lit skull is in its place, and a click on it leads back.

![The same page in Red Chrome: a console of worn black steel with VU meters and a red display, a horned chrome skull on the left, a speaker on the right, and red tracks](images/red.webp)

Everything has the same key and sounds the same, and nearly everything is in the same place. The look belongs to the app and not to the song, so it stays until you switch it again. The icon in the Dock goes along: <img src="images/icon-red.png" width="28" alt="the icon of Red Chrome, three stones of black chrome in a ring of thorns">

This manual uses the names of the clean look. In Red Chrome some things have a body instead. The place for a song on the Remix page is a mouth that chews. The four stems are jars with a heart, guts, a tongue and a brain in them. Every remix has a head of its own, and its record in the crate has the same one. The round button between the decks is an orb in a skeleton's hand, the crossfader a coffin on a spine, **Hold to build** a heart and **Add songs** an eye.

It also has a few machines the clean look does without. Each of them shows one thing, and most of them do one, too:

| Part | What it shows | What it does |
|---|---|---|
| The skull | Its needle is the loudness in LUFS, its eyes are the kick and the snare, its jaw is the bass | |
| The speaker | The low end of the mix, pushed by the kick | |
| The VU meters | Left and right. 0 is -9 dB, where loud mixes rest | |
| The mark at the top left | Drums, bass and music, a triangle for each | Click one to mute all of them, and again to bring them back |
| Valves, one for each track | A dark one is silent, a bright one sounds right now | Click to mute, Option-click to solo |
| The reel | One turn is one bar | Drag it round to wind |
| The lever | Amber: a drop is on its way | Pull it for the drop, push it back to call that off |
| The thermometer | How much the limiter takes off | Drag it: how hard the mix goes into the limiter |
| The scope | Left against right: upright is mono, a ball is wide | Drag it sideways: how wide the mix is |
| The key wheel | The notes of the key, and which of them sound | Click one to change the key, the middle for another scale |

The last six stand beside the Board when the window is at least 1400 points wide. In a tall window the reel, the lever and the thermometer are under the samples, too. **Loudness and Gauges** in the menu **View** puts all of them away but the mark. In the clean look the same line hides the loudness at the top left.

### Red on the drop

The switch has a third position. Right-click it and choose **Red on the Drop**, or press Control Shift Command R. The app is clean then while the song builds, turns into Red Chrome on the very first beat of a drop, and is clean again when the drop is over. That goes for every page and every window, and the light of the [visuals](#visuals) goes along: ice while it builds, red on the drop.

- **It goes by the sections.** It is red where a [section is a drop](#sections), whichever song or record plays. A song without a drop stays clean.
- **At most once in four bars.** Between two drops with less than four bars between them it stays red, and after a drop of a bar or two it is red until the four are full.
- **It takes nothing out of your hand.** While you hold a knob, have a menu open or type a name, it waits, and comes with a later bar.
- **When the music stands still,** it stays as it is in a drop, and is clean everywhere else.
- **Not with No Flashing.** With [that switch](#effects) on it doesn't turn at all.
- **A click on the switch,** while it is red, brings the clean look back, for good.
- **In a film,** the light turns in the picture in which the drop begins, by the same rules.

## Endless

One switch, and the music doesn't run out. It plays the songs in your crate, the songs in a folder, or nothing but what it writes while you listen, and you can steer it as it goes.

**To begin with.** Switch it on at the top right, or press Shift E on any page. If a song of yours is open, that one plays on, and the next comes in after a drop or two. Only the very first time the app has to make its own sounds before it can write anything. That takes a few seconds, or longer on a slower Mac, and "Low Ceiling" plays on until the first of its own songs can come in.

**The evening.** Its panel opens with a click on the small arrow beside the switch. Red Chrome has no arrow: right-click the switch there.

![The panel of Endless: a curve of the night with a dot for every record, below it what is on, what comes next and why, and on the right the list of the night](images/endless.webp)

| Do this | And this happens |
|---|---|
| **Darker**, **Softer**, **Harder** | From the next record on. The line under the word is how much of it is left: it wears off within half an hour. Press again for more |
| **Slower**, **Faster** | Everything goes two per cent slower or faster, what is on as well, for as long as Endless is on |
| **Again** | Another one like this comes next |
| **Never This** | It goes now, and won't be heard again. The message has a button that takes it back |
| **Keep** | It goes into your [crate](#the-crate) and stays there |
| **Skip** | The next one comes in now |
| **Shape** | **As It Lies**: in the order of your crate. **Warm Up**: from nothing much to a groove, and no further. **Peak**: up quickly, and there it stays. **Waves**: up for an hour and a half, a breath, and up again. **Cool Down**: from a full floor to the last one at the bar |
| **End** | **No End**, or after half an hour, an hour or two. Then the last record fades out at the end of a phrase and Endless is off. The shape fits itself into the time there is |
| **Folder** | A folder of finished songs. They come apart on this Mac, one after the other, go into your crate and are remixed from then on. A song that nobody has heard yet comes next as soon as it is ready, and every second record at the most is a new one. What you put in later is found by itself. If there are more than two dozen, [they take turns](#a-large-folder) |
| A line of **The night** | Plays that record again. If it has gone in the meantime, it is written once more, just as it was |
| The tick beside it | Keeps it |
| **Copy as Text** | The whole night as a list with times, to send to somebody |

- **Who comes next.** Whoever fits the curve best, goes at that tempo and in that key, and hasn't been on for the longest time. The panel says so: *harder, in the same key*. No song comes twice in a row, and no record twice within an hour and a half, as long as there is another one. The same song can be back sooner, in another remix.
- **How it comes in.** That is worked out, too, and the [DJ page](#dj) shows it. Choose another way there, or put another record on the deck, and it goes by that.
- **Two tempos.** It stays around 134 or around 174 for a while, and then crosses over: down out of an echo, up after a brake.
- **What it writes.** Songs like those of [Auto Song](#auto-song), in all of its styles, and remixes of the songs in your crate that came apart. Now and then one of them is two remixes in one, a Roller that comes back as Neuro, or the singer isn't alone in it: a demon, a ghost, a robot or a choir takes every other line. The records have a small ring in the corner and lie in a folder of their own, not among your files. There are never more than sixty: the ones heard longest ago go by themselves. The buttons under the list throw them all out, or let back what you never wanted to hear again.
- **What is yours.** One of them is yours as soon as you press **Keep** or its tick, set a cue or a place to come in at, or change anything on it while it plays. Then it is a file in your crate like any other. Endless never deletes anything of yours.
- **Now and then one of its songs goes the way one of yours goes.** With finished songs of yours in the crate, one in four of the songs it writes has the parts of one of them: as many bars, in the same order, and as much going on as there. Its sounds, its lines and its tempo are its own. The panel says whose shape it has, and so does **The night**: *Phonk, 130 BPM, like "Night Market"*. By hand that is [Shape it like a song](#shape-it-like-a-song).
- **When it waits.** While the song is stopped, goes round in its cycle or is held in a section, and while you record. **Just Play** on the sheet of [New Song](#beginning) lets go of the cycle and of the section, so that the next one can come. It works on behind other windows.
- **When it goes off by itself.** When you begin a song of your own, or take one apart yourself: the next record would soon take its place. The same goes for **Auto-mix** on the [DJ page](#the-crate), and the app says so. Endless is also off whenever the app starts.
- **Room on the disk.** With less than 10 GB free, one song of the folder goes for every one that comes. With less than 1 GB free nothing new is made: it plays what is there. The panel says so. What you had taken apart yourself stays among your samples, in a folder named after it under **Stems**, until you throw that away in the Finder. Some of its remixes are sung by [another voice](#somebody-else-says-it), which is a file of its own. That goes when its record goes, unless you have kept the record, saved a song with the voice in it, or asked for the same voice yourself.

### A large folder

A song takes about 40 MB of the disk for every minute it is long once it has come apart, so two dozen of the folder are apart at a time. Beside its name stands how many of how many. When the next one comes, the one that was on the longest ago makes room for it: its record leaves your crate, what it came apart into leaves the disk, and the remixes Endless made of it for itself go, too. When all of them have been in, the first one comes again. If you don't want to wait for that, click its line in **The night**.

- **Your files stay as they are.** The songs in the folder are only read. And a song stays in your crate for good, with everything it came apart into, as soon as you have laid a hand on it: you pressed **Keep** or its tick, gave it a cue or a place to come in at, changed something on it while it played, gave one of its stems a star, made a remix of it for your crate, or have a stem of it in a song. The ones that may still go have a small ring in the corner, like the records Endless wrote itself.
- **When in doubt nothing goes:** not while a second copy of the app is open, not while one of the songs among your music can't be read, and not if the song isn't in the folder any more. Point at the name of the folder, and it says so.
- **A song that is in your crate already,** under another name for example, isn't taken apart a second time.

## Auto Song

On the Tracks page, press **G**, then **Make a Song**. It writes a whole song on the app's own instruments and sounds: a sub, two basses that answer each other, drums with a break under them, stabs, bells, pads, rooms, voices, sometimes a lead, and effects that lead into every drop. It plays all our synths, [LEVIATHAN](#leviathan) as well, and some songs have a [live kit](#drums-that-are-calculated) for their drums. All of it lies on the Tracks page as tracks like any other. Change a note, turn a knob, swap a device.

![Auto Song under the tracks of a song it made: eight dials, and a row each for the arrangement, drums, bass, synth, atmos, vocals, tops and FX, with a die and a lock](images/auto.webp)

If a song is open, it asks where the new one should go. **A New Song** keeps yours as it is. **Into This Song** puts new sections into it and new tracks under the ones you have.

| Do this | And this happens |
|---|---|
| **New Song**, or Shift G | Another one with the same dials, from the next bar. ‹ and › go back and forward through them |
| Turn a dial | The song changes while it plays, and only in what the dial is about |
| **To the Drop** | It plays from the next drop. Press **New Song** there, and you hear the new drop at once |
| **Style** | [What kind of music it is](#styles), and how fast |
| **Sounds** | **Chimera's Own**, or **Your Samples**: it picks those of yours that go together and lays them out with one of our drum kits, at the tempo most of them have |
| The name in the row **Arrangement** | [How the song goes](#how-a-song-goes) |
| The tick, the die and the lock in a row | Leave the part out, throw the dice for it alone, or keep it while the rest changes |
| Click the name of a sound or a line | Others that could play there. **Made Up** is a bass line from the dice |
| Change a region, a step or a section yourself | That part is yours now, and Auto Song leaves it alone. Click its lock to give it back |
| Turn a knob or a fader, or add a device | It stays the way you set it, whatever comes next. A synth you have turned keeps your sound and gets new notes |
| Right-click a section, **Write This Section Again** | Only that section gets new ideas |
| **Sync My Regions**, or **Q** | Regions you placed yourself go in time, in key, and level with the rest |

What keeps it sounding right: one sound owns the low end at any moment, and two basses never talk at once. Sounds with a clear note have to agree with each other, or are moved until they do. Every part gets its level from how loud it really is. [Nodes](#nodes) on the Board work on every song that comes after them, too. A button says so, and a click on it lets you hear the song without them.

### Styles

Twenty-two, each with a tempo, drum kits, beats, basses and lines of its own.

| | |
|---|---|
| **Drum and bass** | Rollers, Neuro, Jump up, Breaks, Liquid, Deep and Half-time at 174, a rolling half-time at 170 |
| **Harder** | Hardcore at 180, Breakcore at 200, Hard techno at 145, Industrial at 120 |
| **Slower** | Garage at 132, Four to the floor and Breakbeat at 134, Phonk at 130, Dubstep and Trap at 140, Drill at 142, Riddim at 145, Ambient at 80, and a Funeral march at 132, with two steps in a bar |

It begins with **Drum and bass, any mood**, which is one of five moods for every song. **Another with every song** throws the dice for the style as well, and never takes the same one twice in a row. A new song brings the tempo of its style along, unless you have set one yourself or it goes into a song of yours. The breaks, climbs and crashes were made at 174. At another tempo they run faster or slower, like a tape.

### How a song goes

| | |
|---|---|
| **Straight** | Up, a drop, a break, up, a drop |
| **Cold open** | It begins in the middle of a drop, falls back, and only then builds up to it. [Auto-mix](#the-crate) and [Endless](#endless) don't count that as a drop |
| **Double drop** | A few bars of nothing after the first drop, and the second one lands on top of it with the other basses |
| **Long break** | Sixteen bars of break or more, and sixteen on the way up again |
| **Rewind** | Eight bars into the drop somebody pulls the record back, and it starts again from the top |

The dice choose one for every song. What you choose yourself holds for this song, and for the next ones if you lock the row. **Drums alone at both ends, for DJs** begins every song with sixteen bars of drums and puts at least sixteen more behind its last drop, so that another record can be mixed with it. It stays on until you turn it off.

- **A drop moves on.** Its second half has other drums and another break than the first. Every eighth bar is marked by a fill, a cut or an effect, and the synths change all the way through. That last one is the macro **Morph**: turn it, or draw over it.
- **It has chords.** In more than half of all songs the bass goes from chord to chord, and the pad, the stabs and the lead go along. Click the chords in the row **Atmos** for others, or for **One root**.
- **It can end higher.** In some songs the last drop comes back three or five semitones up. The panel says so: *F minor, then G# minor*.

What it writes is darker since 0.17: the basses are dirtier, there is less hiss over everything, and what sounded like an old video game isn't dealt any more. The songs you have don't change. One from before 0.13 stays as it is until you press **New Song**. In one from 0.13 to 0.16 you can also throw the dice for a single part: only that part comes back with today's sounds, and all the others stay as they are.

### Shape it like a song

You know a song that goes just right: a long way in, a short first drop, a long break, and then all of it. **Shape It Like a Song…** in the menu **Track** (Option G) lets the song that is open go like that.

Choose a finished song from your disk, drop one on the sheet, or take a record of your crate. The app listens to it once, which takes a few seconds, counts its bars, finds where its parts begin, and measures how much is going on in every bar. Then both songs are drawn over one another, bar for bar: the other one is the mountain, yours is the line over it, and below them are the parts of both. You see what is going to happen before it does.

![Shape It Like a Song: the energy of another song as a mountain with the line of the open one over it, bar for bar, below them the parts of both, and the button that does it](images/shape.webp)

| | |
|---|---|
| **Its tempo, too** | Yours goes as fast as that one as well. It is off until you say so |
| **Counted at** | A song at 87 is the same as one at 174, only that every bar counts for two. The app takes what is nearer to yours, and here you can say it is the other way |
| **Shape It** | A song of Auto Song's keeps its sounds and its lines. Its parts are laid out like those of the other one |
| **Shape the Remix** | A remix keeps its sounds and its band, and its best bars are laid out like that |
| **New Song Like It** | A song you made yourself is left alone. Auto Song writes a new one that goes like that |

- **Nothing of its sound is taken.** What your song keeps of the other one is its name, its tempo, and for each of its parts how long it is and how the energy goes in it. The other one isn't copied and doesn't go to your samples.
- **It stays until you choose another form.** Another take, another style, other dice for the bass: the parts stay as they are. The row **Arrangement** in the panel of Auto Song says whose shape it is, and its list has **Like Another Song…**, too. On the Remix page it is the button beside **For the Floor**.
- **The energy goes where it went there.** The macro **Energy** climbs where it climbed there and falls where it fell, and a part in which little happened gets no drums. A quiet part in the middle is a break, and a loud one at the beginning gives another record something to be mixed with.
- **On the DJ page,** right-click a record and choose **Shape the Open Song Like This…**
- **What it can't hear.** A song without a steady beat has no bars to count, and it says so. It hears where something changes, and not what the band would call it, so what you think of as one drop may be two of them here.

## Remix

Press Command 4 and drag a finished song onto the window: a file from the Finder, in any format the Mac can play. A few seconds later it has come apart into four stems: drums, bass, vocals and music. Now there are twenty-one keys, and each makes another song out of them. Press one after the other while it plays: the new one [takes over slowly](#from-one-remix-to-the-next), in time with the old one. Your file is never touched.

![The Remix page: on the left the place for a song, in the middle a card for each of the four stems, on the right our band, below them the twenty-one keys and the map](images/remix.webp)

On the other pages a field comes up from below as soon as you drag a file over the window. What you drop on it is taken apart. What you drop beside it goes to your samples. On the start window a song goes to **Remix a Song**, which lights up while you hold it there. Over **DJ** it goes into the crate. Several files, or a folder, are taken as the stems of one song. If no name says what a file is, the message tells you that they were taken so.

| Do this | And this happens |
|---|---|
| Drop a song on **Song**, or click there | It is taken apart and laid out at its own tempo, on the beat. Another click stops that. **Fast**, **6 stems** and **Best** are [the splitters](#one-file-into-stems) |
| Press the same [key](#the-twenty-one-keys) again, or **Another take** | Another one of the same kind |
| Drag the line on a stem up or down | How loud it is. **M** mutes it, **S** leaves only that one |
| **As It Is** under a stem | What happens to it: **As It Is**, **Chopped**, **Looped**, **Half Speed**, **Backwards**, or **Out** |
| The microphone beside it | [Somebody else says it](#somebody-else-says-it) |
| **Keep the Hats** under the drums | [Our kick and snare under the song's own hats](#the-drums-in-pieces) |
| The lock beside the microphone | Keeps the stem as it is, cut for cut, whatever the dice and the other keys do |
| Drop another song on a stem | Only that part of it is taken: its vocals over your drums, moved into this key and tempo |
| The slider under the stems | Between **The song** and **Our band** |
| The names under **Our band** | Who of us plays. The die gives them something else to play. Our bass and the song's are never there together, and our drums take over its kick and snare |
| Drag **For drop 1** or **For drop 2** in the map | Which bars that drop is made of. A double-click lets the app find them by ear again |
| Click a section in the row **Remix** | The song goes there on the next bar |
| **Tempo**, **Key**, **Chop**, **Mutation** | How fast, how high, how finely it is cut, and how much its bars are played with |
| **Its Own Form**, **For the Floor** | The parts of the song in their own order, or a song to dance to, made of its best bars |
| **½**, **1**, **2** | How many of our bars one of its bars takes |
| **2nd drop** on another key | [Another remix from the second drop on](#two-recipes-in-one-song) |
| **T** | [The singer and the Demon take turns](#two-throats) |
| **Bounce It…**, **To the Crate** | A sound file of it, or a record for the [DJ page](#dj) |

### The twenty-one keys

| Key | | What it makes |
|---|---|---|
| 1 | **Original** | The song the way it came in |
| 2 | **Roller** | Rolling drum and bass at 174, under its best bars |
| 3 | **Neuro** | Hard drum and bass. Its vocals and its chords are cut to pieces |
| 4 | **Jungle** | Its own snare and hats cut up over ours at 165, and a bass from far below |
| 5 | **Dubstep** | 140: half the drums, twice the bass |
| 6 | **Warehouse** | Four to the floor at 134, in the dark |
| 7 | **Flip** | Two bars of it, looped under a slow, heavy beat, with its vocals cut on top |
| 8 | **Possessed** | Its music turned round, its vocals a ghost at half speed, something else in the room |
| 9, 0 | **Slowed**, **Sped up** | The whole song on a slower or a faster tape, pitch and all |
| Shift 1 | **Garage** | Two steps and a shuffle at 132, an organ, and its vocals thrown up an octave |
| Shift 2 | **Phonk** | A cowbell has the tune, the bass is torn, and a demon says the words |
| Shift 3 | **Half-time** | Drum and bass at 170 that feels like half. All that room is for the bass |
| Shift 4 | **Hardcore** | A kick through a broken speaker on every beat, at 180, and everybody shouts |
| Shift 5 | **Breakcore** | Its own snare, its hats and our drums in shreds, at 200, faster than is good for anybody |
| Shift 6 | **Funeral** | Its music at half speed, a choir for a voice, a bell, and a drum that walks behind |
| Shift 7 | **Jump up** | 174 again, but it hops. One bass asks for a bar, and another one talks back |
| Shift 8 | **Liquid** | The whole song, from its first word to its last, over soft, fast drums and a round bass |
| Shift 9 | **Trap** | Hi-hats that stumble, one snare a bar, and a bass that slides from note to note |
| Shift 0 | **Breakdown** | Half-time. The kick, a bass like a wall of guitars and the song's own music, all on the same three steps |
| Option 1 | **Techno** | Two bars of it go round and round, a robot says one word of it now and then, and a line never stops |

- **What it goes by.** Our bass plays the notes the song's own bass played, and our chords go where its chords go: the app hears the chord under every half bar. Vocals are only cut where a word begins. A drop is made of the bars where most goes on, but not of those the last three remixes of the song were made of.
- **When nobody sings,** the bass is the tune. So at about the song's own pace its bass stays, and only our drums go under it. Press the same key again and our bass takes over; once more, and it is back.
- **LEVIATHAN** plays in about half of all bands, and a [live kit](#drums-that-are-calculated) in every fourth. Trap, Garage, Phonk and Hardcore stay with the basses and drums that make them what they are. A remix from before 0.16 keeps the band it has until you press a key.
- **It is a song like any other.** Every part is a track you can change on the Tracks page. What you changed there is yours: whatever would replace it asks first, also if it is only one piece of the drums, or the second voice.
- **A mix of two.** Hold a key and move the mouse up or down, and it is mixed into the remix that plays: tempo, drums, cuts and levels go over from one to the other. A slider for it stays in the row below. **Original**, **Slowed** and **Sped up** have no band and can't be mixed with.

### The drums in pieces

**Keep the Hats** under the drums, or **H**, leaves the song its own hats and puts our kick and our snare under them. The groove stays the song's, and the weight is ours. Press it again, and the drums are as they were. (Where there is little room the button says Keep Hats, or just Hats.)

For that the drums come apart into four: the kick, the snare, the hats, and the rest, which is toms, percussion and the room. It takes a few seconds, once for each song, and all of it happens on this Mac. Together the four are the drums they came from, to the sample.

| Do this | And this happens |
|---|---|
| **Keep the Hats**, or **H** | Its own hats over our kick and our snare. Without a remix it is simply the song with other drums under it. A click while the drums come apart stops that |
| **Kick**, **Snare**, **Hats**, **Rest** on the card of the drums | Lit: it is the song's own. Not lit: ours plays instead, or nothing does if we have no drums in it. In a low window they are only in the menu |
| Right-click the drums | The same four, **Take the Drums Apart** without changing anything, and **Put the Drums Back in One Piece** |
| **Take Apart** on the [pads](#stem-pads) | A column of pads for each piece: the hats of the second drop over the kick of the first. **In One Piece** puts them back. Where there is no room for the button, right-click the name of the drums there |

- **Three remixes use it by themselves.** Jungle and Breakcore cut up the song's snare and hats and leave its kick out, because two kicks at once are mud. Liquid keeps the song's own hats. The first time they wait a few seconds for the pieces.
- **On the Tracks page,** each piece is a track with a fader of its own. All four are cut, rolled and turned round in the same places.
- **A song that came in as single files,** with a kick, a snare and hats of its own, is in pieces already.
- **What it can't do.** Where a kick and a hat fall together, some of the one stays in the other. You hear it when a piece plays alone, and hardly at all under our drums. A low tom may end up in the kick, and a cowbell among the hats.

### Two recipes in one song

Make a remix, and move the mouse over the key of another one: a small switch appears on it, **2nd drop**. Click it, and from the second drop on the song is that one. A Roller that comes back as Neuro, a Garage that ends in Techno. The tempo and the key stay, and so does everything you hear before the seam, which is on a bar line.

| Do this | And this happens |
|---|---|
| **2nd drop** on another key | It takes over at the second drop, to the end of the song |
| Hold the key of one remix on the keyboard and press the key of another | The same: the first one begins, the second one takes over |
| Right-click the other key | **From the Second Drop On**, or **In Every Drop**: then the first one has what lies between the drops |
| **Another Take of It** there | Other dice for the second one only. **Another take** throws the dice of both |
| Right-click the lit key | A list of all that could take over, and below it the way back to one recipe |
| The flag in the map | Where the second one begins. A click has the same menu |

- **Both keys are lit,** the one that plays right now brighter than the other. **Our band** shows who plays.
- **Its tracks are called after it:** NEURO DRUMS, NEURO BASS. What an instrument plays needs a track of its own for each of the two. The stems, the loops and the effects share theirs.
- **What holds for both:** **Tempo**, **Key**, **Chop** and **Mutation**, and what you did to a stem yourself.
- **Only one drop?** Then it changes over in the middle of that one. A remix that opens cold, in the middle of a drop, goes over at the second one after that.
- **Original**, **Slowed** and **Sped up** have no band that could take over.

### Two throats

A singer, and what has possessed it, in one song. Press **T**, and the voice and the Demon take turns, line by line: they change over where the singer takes a breath, never in the middle of a word. Or right-click the voice and choose how the two share it.

| Do this | And this happens |
|---|---|
| **T**, or **Line by Line** | They take turns. Every other line, to begin with |
| **Both at Once** | Both say all of it together, the second one 3 dB softer, to begin with |
| **Part by Part** | The singer has the verses, the second one the drops |
| The slider under the voice | How much the second one has: how loud, how many of the lines, how many of the parts. In a low window it is only in the menu of the voice |
| Right-click the slider, or **How Much of It…** | The same as a list: every third line, half of it, 6 dB softer |
| **One Voice Again**, or **T** once more | One throat, as before |

- **Nobody has possessed the voice yet?** Then the Demon comes. Choose [somebody else](#somebody-else-says-it) with the microphone: all of them can be the second throat.
- **With a guest:** somebody [from another song](#somebody-from-the-crate) takes turns with the song's own singer, in the key and the tempo of the remix, and the guest can be possessed as well. If one of them has nothing to say in a part, the other one has the floor.
- **In a voice that is cut up,** they change over on the bar lines.
- **On the Tracks page,** the second one has a track of its own, with a fader, a pan and devices: Demon (Vocals) beside Vocals.
- **T is for the voice.** A bass or a lead can have two throats as well: right-click it.

### From one remix to the next

A remix doesn't push the one before it away. It begins on the same beat and at the same place in the song, and then the two change places. First its drums come up, then the basses are swapped on a bar line, then the vocals and the music, and at last the old drums leave. There are never two basses at once, and never two people singing. If one of them is at 140 and the other at 174, the tempo gets there on the way.

- **How, and how long.** The button over the numbers has the [six ways of the DJ page](#how-the-next-one-comes-in), from **Slow** to **Cut**. The numbers are bars. When it begins is said by [Launch](#launch-on-the-phrase).
- **Changed your mind?** Press another key at any time. Early on, the newcomer makes room for it. Later, the old one leaves sooner.
- **Undo** takes a remix back. While the old one can still be heard it simply goes on, because it never stopped.
- **By Itself** lets another remix come in every 32, 64 or 128 bars. It never takes one of the last six again, leaves a remix alone that you have changed by hand, and waits while the song is stopped. One **Undo** takes you back to the last one you chose yourself.

### Every remix you made

Below the keys stands every remix you made of this song, in order, and the one that plays is alight. Click another one and the song goes back to it, slowly and in time. Right-click it to **Put It into the Crate** or to **Forget It**. The row holds the last 48 and is saved with the song.

**Main Version**, under the dials, has the other versions of the remix that plays, made with the same dice:

| | |
|---|---|
| **Extended** | With sixteen bars of drums to mix it in and out, or with longer parts, if it is made for the floor |
| **Radio Edit** | A short way in, a short way out, and no detours between the drops |
| **Instrumental**, **A Cappella** | Without the vocals, or nothing but the vocals |
| **All of Them into the Crate** | A record of every one of them |
| **Export All Versions** | A sound file of every one of them, in a folder beside your other bounces, and how loud each is |

What isn't possible is gray and says why.

### Somebody else says it

The microphone under a stem lets something speak that isn't its owner. What is said stays, word for word, and so does its place in the song. But it is sung on the song's own chords.

| | |
|---|---|
| **Demon** | A throat far too large says it, from below |
| **Robot** | Every word of it on one clean chord |
| **Choir** | Twenty-four voices sing it in a crypt |
| **Ghost** | It is whispered, and its echo comes before the word |
| **Swarm** | Insects say it, each a little beside the note |
| **Radio** | It comes out of a small speaker, somewhere in a wall |

It takes a few seconds for a whole song, and it works on drums, bass and music, too. Whoever you choose stays through every other key, until you give the stem **Its Own Voice** back or press **Original**.

On the Tracks page it works on any region: **Functions**, **Let Something Else Say It…**. The new sound is a file of its own beside the stem, or in **Voices** among your samples.

### Somebody from the crate

A song in the [crate](#the-crate) can lend you its vocals, its bass, its drums or its music. Right-click a stem, or click the button under it. **From the Crate, in Its Place…** puts the other song's stem where this one's was. **From the Crate, as a Guest…** gives it a card of its own, and the stem of the same kind makes room for it.

The list says how each song goes with this one. **fits** means it hardly has to change. Otherwise it says how far, as in "3 up, 6% faster", in amber if whoever sings won't sound like themselves any more. The guest stays through every other key, until you **Send the Guest Home**. The remix is called after both songs: *Glass House × Night Market (Roller Remix)*.

### Stem pads

**Pads**, or **P**, turns the page round. The stems stand side by side, the parts of the song go down, and every stem has a pad in every part. While everything else plays on, press one: that stem plays that part, round and round, until you press the pad again.

![The stem pads: four columns for drums, bass, vocals and music, and a row for every part of the song. Three pads are lit](images/stempads.webp)

| Do this | And this happens |
|---|---|
| Click a pad | The stem goes to that part. The pad blinks until it does |
| Click the name of a part, on the left | All stems go there |
| Click the name of a stem, at the top | It is muted, here and in the song |
| **Next bar** | When a pad comes in. It is the setting of [Launch on the phrase](#launch-on-the-phrase), the same one everywhere |
| **Record**, or **R** | What you play from now on is written into the song when you press it again, as cuts of its stems. One Undo takes all of it back |
| **Let Go of All**, or Escape | Everybody is back in the song. Escape again closes the pads |

Drums in [pieces](#the-drums-in-pieces) and a [second throat](#two-throats) have columns of their own: **Hats**, **Rest**, and one for the Demon.

Everything is let go of when you stop, go to another page, or let another remix in. A bounce has what is written in the song, not what you hold.

## DJ

Press Command 5. Here whole songs are mixed with each other: two decks, a crossfader, and a crate full of records. A record is a remix or any song of yours, just as it is. It keeps its tracks, its knobs and its devices, so on a deck you have hold of its drums, its bass, its music, its vocals and its effects, each by itself.

![The DJ page in the middle of a mix: at the top the waves of both records, below them two decks with eight pads each, between them the ways of mixing, and at the bottom the crate](images/dj.webp)

**To begin with.** Press **Ready-made songs** and click a few of them: they are in the crate at once. Switch on **Auto-mix** and listen. Or click a record, wait for a good moment, and press **Mix**. Songs of your own come in through the [Remix page](#remix): take one apart there, come here and press **Five remixes of it**.

### The crate

| Do this | And this happens |
|---|---|
| **Put this song in** (Shift Command K, from any page) | The song that is open becomes a record |
| **Ready-made songs** | [Thirty-three songs](#ready-made-songs) that are always the same. You take the ones you want |
| **Five remixes of it** | Five other remixes of the song that is open |
| Drop finished songs on the page, or click **Add songs** | Each comes apart on this Mac and goes into the crate as a remix. **New ones** says as which one. Songs you saved here go in as they are |
| Click a record | It lies ready on the other deck, in time with the one that plays |
| Double-click it | It is mixed in now |
| Drag it | Onto the free deck, or to another place in the crate. **Sort it** puts tempos and keys next to each other that go together |
| **+** and **×** on a record | Another remix of the same song, and out of the crate. Its file goes to the Trash |

A record with [two recipes](#two-recipes-in-one-song) in it has both names, *Roller + Neuro*, and a small flag in its wave stands where the second one takes over. From there on the wave has the color of the second one.

### Ready-made songs

Whole songs that come with the app. Each has a name, and its style, tempo and key stand under it. Nothing about them is left to chance: *Pothole* is the same song today, tomorrow and on another Mac.

![The shelf of ready-made songs over the DJ page: three that were written by hand, and three rows of ten each, every card with a name, a style, a tempo and a key. The ones in the crate have a tick](images/ready.webp)

| | |
|---|---|
| **Yours** | Your own [templates](#beginning), as soon as there is one, and your starting song before the others |
| **Written by hand** | **Low Ceiling**, **Concrete Frog** and **Iron Weather**. They are under **New Song…**, too |
| **Drum and bass** | Ten: rollers, neurofunk, half-time, jump up, breaks, and a deep one |
| **Dubstep and riddim** | Five of each |
| **Slower and stranger** | Industrial, trap, drill, phonk, techno, a funeral march, hardcore, garage, and one that has no hurry at all |

Click a card, and the song is in the crate. The shelf stays open for the next one. A tick says that it is there already: another click puts it on the other deck, and the small cross takes it out again. **All ten** puts in a whole row. When the pointer rests on a card, a line says what the song is like.

A song from here is a record like any other. It lies on tracks, so you can open it, take out what you like and change everything. The next time you put it in from the shelf it is as it was.

If you want to be surprised instead, press **Five at random**: five songs the app writes on the spot, each in another style. Nobody has heard them before.

### Mixing

| Do this | And this happens |
|---|---|
| **Mix** | What lies ready comes in, or the next record of the crate if nothing does |
| Drag the crossfader | You go over yourself, as slowly as you like, and back again |
| Click the wave of the one that plays | It goes there on the next bar. On the one that lies ready, a click says where it comes in; a double-click leaves that to the app. Scroll to see more of them, or less |
| **Low**, **Mid**, **High**, **Echo**, **Filter** | What they are on any mixer. All the way out on the left, **Low** is gone. The echo carries on when the record has left |
| **Remix it** on a deck | Another remix of what is on it, for the crate. You choose which |
| **Auto-mix** | It goes through the whole crate by itself. **1 drop**, **2**, **All**: how much of every record you hear. A cold open is a taste of the drop to come and counts for none |
| **Record the set** | Writes what you hear into a file, with everything you do to it |

#### How the next one comes in

| | |
|---|---|
| **Slow** | Both play for a while. The basses change places in the middle, and you hardly notice |
| **Build** | The old one is taken away bit by bit, and the drop of the new one falls when it is gone |
| **Double** | Both drops at once: the drums of one over the bass of the other, then the new one alone |
| **Echo** | The old one goes out in an echo, and the new one stands in its place |
| **Brake** | A finger stops the old record, and the new one comes in on the one. **Spin back** pulls it back by hand instead |
| **Cut** | On the next bar, all at once |
| **Another way each time** | It chooses. Where there is less room, the button is called **Surprise me** |

The numbers under them are the bars it takes, 2 to 32. A brake, an echo and a cut take no time.

- **They can't drift apart.** Both decks count the same beats. With **Each its own tempo**, a mix goes from the tempo of the one to that of the other. **One tempo for all** plays everything at the tempo that is going.
- **Where it comes in.** That is worked out from its parts, so that a drop lands where a drop belongs. The line in the middle of the waves is now, and amber is the coming mix.
- **When the keys rub.** The display between the decks says **In key** or **Clash**. If they clash, only one of the two plays its notes at a time. Or switch on **Key match**: it moves the coming record by a semitone or two and leaves its tempo alone. To do that by hand, put the pointer on the key of a deck and press **−** or **+**. What you set stays, and a click on the key leaves it to the app again.
- **Same loudness.** The switch **Loudness** makes two records as loud as each other while they meet. It is on unless you switch it off.
- **The open song is the record that plays,** and all the other pages show it. What you change on it goes back into the crate with it when it makes room. If it lies in a file of its own as well, that file stays as you saved it, and the app says so. A song that wasn't in the crate becomes a record first, so nothing is lost.
- **Undo** while two records play calls off that mix and nothing else. When only one plays, one step takes back all the mixes since you last changed something.
- **The visuals are mixed, too.** A record brings the look it was put into the crate with, and it comes in as far as the mix has come.
- **Where they are.** Records are files in `Music/Chimera DAW/Crate`, up to 400 of them. They use the stems in your samples: delete those, and the record is silent there.

### The pads of a deck

Under the tempo of each deck are four pages of pads. The keys **1** to **8** are the pads of the deck that plays, with Shift those of the other one. Tab goes to the next page.

| Page | What its pads do |
|---|---|
| **Parts** | Drums, bass, music, vocals and FX of that record. A click takes one away or brings it back, Shift-click leaves only that one |
| **Cues** | Eight places in the song. Press one to go there on the next beat, or on the next bar while two records play |
| **Loop** | One, two, four or eight bars go round until you press the same pad again. **Half** and **Double** change how long it is, **Back** and **Ahead** jump four beats, with Shift sixteen |
| **Effects** | Three rolls, a gate, a crusher, a flanger, a stop and a wash. Hold a pad, or click it once to leave it on |

- **Cues set themselves,** as soon as the app has looked at a record: its beginning, where somebody begins to sing, the builds, the drops, the break and the end. Shift-click clears one. An empty pad keeps the place where the song is now. What you set or cleared yourself stays like that.
- **On the deck that waits,** a cue says where the record comes in, and a loop you switch on there is on when it comes in.
- **Nothing gets stuck.** What you hold lets go when you do, and when the next record has landed, everything that was done to the last one is off.

### Playing with two records

- **Hold to build**, or **B**. The low end goes, everything climbs, and one beat rolls faster and faster, for as long as you hold it. Let go, and on the next bar all of it is back, with something heavy.
- **Whose part it is.** Five switches over the crossfader say which record the **Drums**, the **Bass**, the **Music**, the **Vocals** and the **FX** come from. Click one, and only that part changes over, on the beat. **Keep vocals** changes all but the vocals: the voice of one song over the music of the other. As long as you play like this nobody leaves by itself. **Finish**, on the round button, leaves the new one alone.
- **Sounds over the mix.** **Pads**, beside **Crate**, has eight: a siren, a horn, a riser, an impact, a fall, a pass, a crash and a shout, on Option 1 to Option 8. Each falls on the next beat, with Shift at once. The riser starts so that it is over just when the next four bars begin. The corner of a pad takes another sound of the same kind.
- **Played** lists every record with the time it came in. Record the set, and the list is written beside the recording, as text and as a `.cue` file, with which a player finds every record by itself.

## Stage View

A page that can be read from the other side of the room: what plays, what comes, and how long it is until then. It is for a screen beside you while you play, for a projector, or for guests who like to know when the drop is coming. Click the small screen beside the pages, or press Command 6. The same key goes back to where you were.

![Stage View: a large dial with the number of bars until the drop, on the left what plays now, on the right what comes next, below them the waves and the whole song as a row of parts](images/stage.webp)

| | |
|---|---|
| The dial | The whole song, wound round it once, with its drops bright. What you hear is always at the top. The number says in how many bars the drop comes, and in the last bar before it, it counts the beats. While a drop is on, it says how much of it is left. Between two records it may be the next record that is counted, or the next part, and the word above the number says so |
| **Now** | The part that plays, with a piece for every bar of it. What is still lit is what is left. Under it are the drums, the bass, the music, the vocals and the effects |
| **Next** | What comes, like the board in a station: the next five, and in how many bars. The next record is amber, with its name |
| The waves | The next bars as you are going to hear them: a part that is held as often as it comes round, and after a jump the place you are going to. While two records are on, each has one half, and you see where the next one comes in and where the old one is gone |
| The row below | The song from its first part to its last, and where you are in it |

The clock is at the top right, and under it how much of the song is left. A part that is held, a cycle and a song that goes its own way have no end, so nothing stands there. In Red Chrome the head of the record is under **Now**, and it moves with the song.

- **It only shows.** A click that goes astray changes nothing. Move the pointer, and a few buttons are there for a moment: play and stop, **Fill the Screen**, **Own Window**, the switch between the looks, and **Leave**. A right-click has the same.
- **F**, or a double-click, fills the screen. Escape gives it back. While it is that large and the music plays, the screen stays on.
- **In a window of its own,** it goes on while you work in the other one. Hold Option when you click the small screen, or choose **Stage View in Its Own Window** in the menu **Window**. If there is a second screen, it opens there and takes all of it.
- **It belongs to whatever plays:** a song of yours, records on the DJ page, an evening with [Endless](#endless), a song that goes [its own way](#what-happens-next).
- **On the first beat of a drop,** a ring of light runs out from the dial. With [No Flashing](#effects) there is none.

## Stems

This is the place to finish a song that was made somewhere else. Bring in its stems from Logic or Ableton, or the finished file, and it is laid out as tracks: cut into sections where the song changes, on the grid, at the tempo it was made at.

Press **Shift S** on the Tracks page, or choose **Bring In a Song or Its Stems…** in the menu **File**.

![The Stems part under the four stems of a song: on the left what to bring in, in the middle the parts of the song and their pace, on the right three dials and what every bar will do](images/stems.webp)

| Do this | And this happens |
|---|---|
| **A Song or Its Stems…** | Choose the stems, the folder they are in, or one finished file. They are copied into your samples, under Stems. The song you had is kept |
| Name the files for what they are | `My Song_Drums.wav`, `Bass - My Song.wav`, `vox`, `kick`, `fx`: the word says which track it becomes. A whole mix that lies beside its own stems is left out |
| The number after **made at** | The tempo the app heard. If it is wrong, click it and type the right one, or press **÷2** or **×2**. The song is laid out again, and its tracks keep their devices and their mix |
| **◂** and **▸** beside **bar 1** | Move every stem by a beat, when the app took another beat for the first one |
| Bring in a song you exported again | A stem that changed comes in beside the old one, as `Bass 2`. The others are not copied again |

The app finds tempo and bars by listening. It expects a steady tempo, which is what a song from Logic or Ableton has, and it says so if the tempo moves. If it finds no beat at all it brings nothing in: click **Type Its Tempo…** in the message, and the song is laid out by that. It hears every song between 96 and 192 BPM, so one at 87 comes in at 174 with twice as many bars. That is what **÷2** is for. A song longer than twenty minutes comes in up to there.

### One file into stems

A single finished file is split into drums, bass, vocals and the rest first. The app does that itself, on the Mac's graphics chip, with the nets of Demucs. A song of four minutes takes about eight seconds on an M4 Pro, and nothing is sent anywhere.

- **Fast** makes four stems. **6 stems** adds guitar and piano, but it sometimes takes a synth for one of them. **Best** takes four times as long and leaves less of one stem in another.
- **The net.** If it isn't in your copy of the app, the app asks once and fetches it from Meta's server: 84 MB, 55 MB for **6 stems**, 337 MB for **Best**. They are kept in `~/Library/Application Support/Chimera DAW/Models`. If you have ChimeraMX, **Take the Nets from ChimeraMX…** copies its files instead.
- **Where there is nothing, there is no stem.** A song nobody sings in comes in without vocals. The little that would have been in that stem goes in with the others, so together they are still the whole song.
- **On the disk.** The stems are FLAC files, without loss: laid over each other they are the song again, to the last bit. Four minutes take about 160 MB. A stem that is louder than full scale is a WAV.
- **Songs ChimeraMX has been through** are listed in the panel, too, and come in with the stems and the bar lines it found.

### Keep it fresh

Three dials play with the bars of the stems, so that a song, or a section you hold for a long time, doesn't come round the same way twice. **Fills** plays with the end of a phrase, **Swaps** gives a bar's place to the one before or after it, and **Chops** plays a piece of a bar twice.

The grid has a row for every stem and a place for every bar of the section that plays. Amber is what is on its way. Point at a place and the foot of the window says what will happen there. Click a stem's name to leave it alone.

- **New Dice** keeps the amounts and puts them in other places. **Another way each time** throws the dice again every time the song comes round.
- A bounce has the same bars as you heard, and a gap you cut into a stem stays a gap.

### The pace of a part

Every section can go at a pace of its own. Click it in the strip under **This song**, and the buttons below are about that one.

| | |
|---|---|
| **Half speed** | All of it at half the tempo |
| **Slows into the next**, **Slows for two bars** | Its last bar or two slow down to half, and the next one comes in at full speed |
| **Speeds up**, **Winds down** | It gets faster or slower all the way through |
| **Starts at**, **Ends at**, **gets there** | Any pace from a quarter to double, reached all through or in its last one, two or four bars |

Instruments, echoes and LFOs follow, and the display says **Pace** instead of **BPM** while it plays. Right-click a stem's name in the grid for **Keeps Its Pitch When the Pace Changes**, or **Slows and Speeds Up like a Tape**.

### Notes from a sound

The bass of a song you split can be played by a synth of ours, and its beat by the drum machine. Right-click a region of sound, the track it is on, or a stem on the Remix page, and choose **Make Notes of It…**. The menu **Edit** has it, too.

The app listens and shows what it heard as a small piano roll, before anything is made of it. Below that it asks:

| | |
|---|---|
| **It is** | **Bass**, **Voice or Lead**, or **Drums**. The app goes by the stem, or by the name of the track or of its file. If it is wrong, say what it is, and it listens again |
| **Timing** | **On the Grid**: every note begins on a sixteenth. **As Played**: a little early or late, as it was |
| **Notes** | **As Heard**, or only what is in the key of the song. A note beside the key is yellow in the picture, and then the one next to it is taken instead |
| **Played by** | For a bass our **Bass**, **Wobble Bass** or **Growl Bass**. For a voice **Lead**, **Saws and Hoovers** or **Pads and Chords** |
| **The audio** | **Keeps Playing**, so that you hear both together, or **Is Muted**, so that you hear only the new track |

**Make Notes** puts them on a new track, in the sections where the sound is. If they are longer than a pattern can be, the new track gets [regions of its own](#regions-of-notes), and your sections stay as they are.

It follows one note at a time: a bass, a voice, a melody. Not a whole song, and no chords. In songs of our own that the app had split itself it heard nearly nine bass notes out of ten, nineteen out of twenty of a sub, and two out of three of a growl, whose tone never stands still. Of the drums it heard nearly every kick and snare, and nine hats out of ten. A note that is struck again while the old one still sounds becomes one long note. If the app isn't sure, it says so. Let both play together, and correct the rest in the piano roll.

## Sounds and samples

The list on the right (**O**) has the sounds you can place on a track. Click one to hear it in time with the song. Drag it to where it should go, or double-click it to use it on the chosen track. The menu beside **Samples** shows everything, only yours, or only Chimera's.

**Its own sounds.** The first time it starts, the app makes 242 sounds, in the background and within seconds, or a little longer on a slower Mac. They are calculated, not recorded: there is no sample in the app or in its source, so you can use them in anything.

| Folder | What is in it |
|---|---|
| **Kits** | Fifteen drum kits: Iron, Grave, Rust, Ice, Tomb, Wire, Velvet, Bone, Riot, Silk, Chalk, Stamp, Foundry, Gold and Crate |
| **Breaks**, **Tops** | Four-bar breaks, played a little differently every bar, and hats and shakers to put over them |
| **Notes** | Bells, choirs, bowed metal, horns and chord stabs for the sampler. All of them are an F |
| **Rooms** | Rain, an engine, whispers, a wet tunnel, an amplifier somebody has left on: something to happen in |
| **Effects**, **Cymbals**, **Voices** | Climbs, falls, impacts, sirens, crashes, and voices that aren't anybody's. Sixteen of them say something |

Thrown some away and want them back? The same menu has **Make Chimera's Sounds Again**.

**Your samples.** Drop files or folders on the window, or click **Add…**. They are copied into the app's own samples, in `~/Library/Application Support/Chimera DAW/Samples`, and listened to once: tempo, kind, loudness, where each hit starts, and the key when there is one to hear. If it heard a tempo or a kind wrong, right-click the sample and tell it.

### A sound that is missing

A song file has no sounds in it, only which sounds are played, where and how. The sounds themselves lie among your samples. **To take a song to another Mac,** copy the song file and the folder behind **Show Samples in Finder** in the menu **File**, open the song there, click **Find Them…** and choose the folder you copied. Plug-ins have to be installed there as well.

When a sound can't be found, a message says so, its track shows a warning sign in place of its icon, and its regions say that the file is missing. What plays it is silent, everything else goes on. **Find It…** is in that message, in the menus of the region, the pad and the track, and in the menu **File** as **Find Missing Sounds…**. A click on the sign does the same:

1. It looks among your own samples first. A sound you have only moved to another folder there comes back without a question.
2. If it isn't there, it asks where to look. Choose a folder, and it goes through that one and all the folders inside it, for every other sound the song is missing as well. It says what it found, and has **Look Elsewhere…** for the rest.
3. You can also choose the sound itself. Then it is taken whatever it is called now.

What it finds is copied into your samples, to the place where the song expects it. The one in the other folder stays where it is, and nothing is ever written over. It goes by the name of the file, so it can't know a sound that was renamed: choose that one itself. If there are different sounds of the same name, it takes none of them and asks you for the right one. The app's own sounds don't have to be found: they are made again.

## A voice from words

Type something, choose who says it, and it is in the song. **Shift V** opens it, or **Voice From Words…** in the menu **Track**, in **New Track**, or above the sounds when the browser shows **Vox**.

![The sheet Voice From Words: at the top the words that are typed, below them the sound with every word under its place, two rows of eight creatures from Ghost to Talking Bass, seven dials, and the buttons Listen, Another Take, Keep as a Sound and Put It in the Song](images/voice.webp)

The app calculates the voice. There is no recording in it and nobody's voice is copied, so you can use what it says in anything, and nothing you type leaves your Mac. It reads English.

1. Type up to 200 characters. A few words are there to begin with, and the dice brings others.
2. Choose one of the sixteen creatures. What it sounds like is drawn at once, with every word under the place where it is said.
3. **Listen**, or the Return key: it goes round and round, in time with the song. Change the words, the creature or a dial while it does, and it goes on with that.
4. **Put It in the Song**. Holding Command while you press the Return key does the same.

It lies at the playhead from then on, as a region like any other. It goes on the audio track you have chosen if there is room, or else on one called VOICE, which is made if there is none. The line at the bottom says where, and you can choose another track there. It never covers anything: where something lies already on VOICE, it comes behind that.

| | |
|---|---|
| **Ghost**, **Ghosts** | One that whispers from the next room, and many of them in a hall |
| **Whisper** | Right at your ear, with no room around it. The easiest of the ghosts to understand |
| **Giant**, **Demon** | Very big and very slow, and low and torn with an octave under it |
| **Witch**, **Possessed** | Thin and old, and two in one body |
| **Swarm**, **Drowned** | A cloud of small ones, and one under water |
| **Backwards** | Every word swells in from behind. The words themselves stay the right way round |
| **Robot**, **Radio**, **Old Record** | One note without feelings, a broken set, and a record with dust in it |
| **Announcer** | The clearest of them all |
| **Choir**, **Talking Bass** | They sing it, on the key note of the section it goes into |

**The dials.** They begin where each creature has them, and each keeps its own. **Pitch** is in semitones, **Speed** is how fast it speaks, **Size** how big its throat is. **Dirt** tears it, **Breath** has more air and less voice, **Room** takes it further away, and **Crowd** is how many of them say it at once. Drag one up or down, with Shift for small steps, and double-click it to put it back.

**Timing.** **Free** is how it would be spoken. With **½ Beat**, **Beat**, **2 Beats** or **Bar** every word begins on the grid, like a vocal that somebody has chopped, and the region goes with the tempo of the song. A long word takes as many steps as it needs, and a comma or a full stop waits for one more.

**Sings.** With **No** it speaks. **The Key Note** and **A Note** hold it on one note, as robots and choirs do.

**Another Take** says the same words a little differently. With Option it goes back to the one before.

**Keep as a Sound** puts it among your samples, in **Voices**, without laying it on a track.

### When a word comes out wrong

Spell it the way it sounds. Or click the word under its picture: the sounds it is made of appear in the text, in square brackets, and you can change them there. `[N AY1 T]` is night. The 1 stands behind the vowel that is stressed.

Numbers, times and a few common abbreviations are read out. What nobody here can say, like Japanese characters, is left out, and the line under the picture says so. The clearest are the Announcer and the Robot. If something has to be understood in a full drop, take one of those, or give the words a beat each.

### Other words, later

The file carries its words and its dials. Right-click its region and choose **Change the Words…**, or click it in the audio editor: everything is as it was when you made it. **Change It** puts the new sound in the same place. How loud it is, its fades and its name, if you gave it one, stay. If the same words lie somewhere else in the song as well, a tick changes those along with it. One Undo brings the old ones back.

It works in any song and on any Mac that has the app. An older version of it, or another program, plays the file like any other WAV.

A right-click on such a sound in the browser has **Say Something Else in This Voice…**. It opens with everything as that one has it.

## MIDI files

**Drop a .mid on the window,** or choose one with Option Command I. Where you let go of it says where it goes:

- **On a track that plays notes:** it becomes the next empty pattern of that track, in the section under the pointer. The other sections stay as they are.
- **On a track that has [regions of its own](#regions-of-notes):** it becomes regions there, from the bar under the pointer on, and goes on over the end of a section. What lay there makes room, but a locked region stays.
- **Below the tracks:** every instrument in the file gets a track of its own. Drums go to the drum machine, where the notes of General MIDI find their drum. A bass goes to **Bass**, chords go to **Pads and Chords**, and everything else goes to **Lead**. If another instrument is to play it, add its track first and drop the file there.
- **Several files at once,** or a folder of them, are one track each, called what the files are called.

Eight bars or less are laid down at once, and Undo takes them back. A region that another program exports from the middle of a song has all the silence before it in its file: the silence is left out, and the message says so. You are asked only when it matters: which instrument, if a file has several and you dropped it on one track, and what to do with a file that is longer. **Open It as a New Song** takes over its tempo, its key and its markers, which become sections. Laid along this song, it is cut into patterns of eight bars at most, with new sections where the song ends too early.

A MIDI file has notes, and no sound. If something of it finds no place, the message says how much and why: a track has eight patterns, or 26 if it has regions of its own, a song has 48 sections, a bass plays one note at a time.

**Out again:**

- **Export Song as MIDI File** in the menu **File**: every note that is heard, with the tempo and the key. The sections are in it as markers, and so are [your own](#markers). Muted tracks are left out, and audio has no notes.
- **Export Selection as MIDI File** (Option Command E) writes the patterns and the regions of notes that are chosen on the tracks, and the whole song if none is. A chosen region that is muted is left out, unless all of them are. The menus of a track and of a pattern write that track or that pattern.
- **Drag a pattern or a region of notes out of the window,** onto the desktop or into another program. It goes on as a file.

What is in the file is exactly what plays: chords and arpeggios of [Note play](#note-play) as single notes, rolls as strokes, swing, and only those notes that chance lets through. The files are in `Music/Chimera DAW`. With the sound beside them they are [for another DAW](#for-logic-ableton-live-and-others).

## Tracks

| Do this | And this happens |
|---|---|
| Drag a sample onto an audio track, or below the last track | A region, on the beat. Below the tracks it gets a track of its own. A drum track or a sampler asks what to do with it, and a synth doesn't take it |
| Drag a region, or Option-drag it | Moves it, or copies it. What it lands on makes room |
| Drag its edges | Trims it. The upper right edge loops it, and the upper corners [fade it](#fades-and-crossfades) |
| Command T | Splits at the playhead. **T** has the scissors, the eraser, the glue and the mute tool |
| Click in the ruler | The song goes there, on the next beat |
| Drag along the top of the ruler | The **Cycle**: the song goes round those bars until you press **C** |
| Click a region | Its settings are on the left, and it opens underneath: start, length, loop, gain, pitch, fades, speed and tempo |
| Command-click or Shift-click the names of tracks | Chooses several, to mute, [group](#groups-and-sends) or delete them together |
| Take the pencil (**T**) and drag where nothing is | An empty region on a track that plays notes, as long as you drag. A click makes one of a bar. Over a region the pencil works like the pointer |
| Double-click a region of notes | It opens in the piano roll. Drums and the sampler open in the step sequencer |
| Right-click anything | What can be done with it |

A sample that has the tempo of the song plays exactly as it is in the file. At another tempo it keeps its pitch, and its hits stay on the beat. **Snap** says what things stick to, and Command lets go of it while you drag.

### Regions of notes

A track that plays notes has a pattern for every section, A to H. That is quick, and it is how the Board and Auto Song write. When you want it laid out freely, right-click the track and choose **Use Regions Here**: what its sections play becomes regions, and it sounds exactly as before. From then on they are like the regions of an audio track. Put them on any beat, trim, move, copy, repeat, split, join and mute them, and make them as long as you like.

![A track with regions of its own: they begin and end where they like, across the lines of the sections, and each has the letter of its pattern at the upper left](images/regions.webp)

- **The letter,** at the upper left, is the pattern a region plays. Click it to choose another. Two regions with the same letter change together, and the others are outlined when you choose one of them.
- **Make It Its Own** in the same menu gives a region a copy that only it plays. A track with regions of its own has room for 26 patterns, from A to Z.
- **Trimming:** the left edge leaves the notes where they are. A note that hangs over the end of a region ends there.
- **Two over each other:** the later one goes on, and the part that isn't heard is dark. Point at it, and it says why.
- **To another instrument:** a region that you drag there, or copy and paste, brings its pattern along.
- **On the left:** its pattern, how hard its notes are struck, and by how many semitones they are moved.
- **Follow the Sections Again** goes back. Where several patterns play in one section, the one that plays longest stays, and the message says how much sounds different now.

Draw with the pencil where a track rests, or paste there, and it gets regions of its own by itself. On the Board such a track says **Regions of its own** instead of its letters. **Strip**, **Mutate** and **Break** leave it as it is and say so, and Auto Song never touches it.

### Every day

What Logic has in its menus Edit and Tools works here for regions of sound and of notes alike.

| Do this | And this happens |
|---|---|
| Right-click a region and choose **Lock** | It stays as it is. Nothing moves it, cuts it or takes it away, and what you lay over it goes around it. A padlock at its lower right says so. A copy of it is free |
| Take **Gain** from the tools (**T**) and drag a region up or down | It gets louder or softer, and so do the others you have chosen. With Shift it goes in small steps, and a double-click sets it back. For notes it is how hard they are struck |
| Take **Slip** and drag sideways | What is in the region moves, and the region stays where it is |
| Drag an edge with Option | All of the sound gets that length and plays faster or slower, from a quarter of the speed to four times. Its pitch stays, unless the region is set to **Varispeed**. Notes are trimmed, as without Option |
| Take **Marquee** and draw over part of the tracks | What you do next is done to that part alone: drag it, Option-drag a copy of it, delete, copy, mute, reverse, repeat or nudge it. Command T cuts it out, and **U** makes the cycle of it. Nothing is cut before you do something with it |
| Click **Snap** and choose **Regions Keep Their Distance From the Grid** | A region that lies a little ahead of the beat still does after you have moved it. Without that it sticks to the grid |
| Press **L** | The region goes round to the end of its section, and if it fills the section already, to the end of the song. It stops where another region begins. **L** again takes the loop off |
| Right-click it and choose **Loop to the Next Region or the End** | It goes round as far as there is room, whatever the sections are, as in Logic |
| Right-click a loop and choose **Turn Loops Into Regions** | Every time it goes round is a region of its own, and you can change one without the others |

### Fades and crossfades

Every region of sound can fade in and out, and two that touch can cross over from one to the other.

| Do this | And this happens |
|---|---|
| Drag an upper corner of a region | It fades in or out, for as long as you drag |
| Drag the middle of a fade up or down | It is bent: the sound is there sooner, or later. A double-click there sets it back |
| Right-click a fade | Its shapes: **Round**, **Straight Line**, **S**, **Slow** and **Fast**. **Type How Far It Is Bent…** takes a number from -100 to 100 |
| Choose two regions that touch and press Shift X | **Crossfade**: they cross over, a sixteenth long. Once more, and they don't |
| Drag the upper corner of a region over its edge, into the next one | The same by hand, for as long as you drag. Hold Command for any length |
| Drag an end of the crossfade | It gets longer or shorter there, and with Option at both ends |
| Drag the middle of it up or down | The next region comes sooner, or later |
| Drag the small sign over it sideways | It gets longer or shorter at both ends |
| Right-click it | How long it is and how it goes, or **No Crossfade**. A double-click takes it away, too |
| Click **Snap** and choose **Overlaps Cross Over** | A region that you put down over the end of another one doesn't cut it off. They cross over for as long as they lie over each other |

What you hear in a crossfade is what the two files have beyond the edges: what comes before the beginning of the one, and after the end of the other. If there isn't enough of it, the crossfade is as long as there is, and the app says so. Two different sounds cross at the same power, so it gets neither louder nor softer on the way. Two halves of one recording cross so that nobody hears the cut.

A crossfade stays when you move the two regions together, and goes when you pull them apart. How long every fade is and what shape it has stands on the left, too, and in the editor under the tracks.

### Hits on the beat

A loop that drags, a break with a swing of its own, a snare that comes too early: pin its hits to the beats they belong to. The sound between two pins is stretched and keeps its pitch. Logic calls that Flex Time. Click the region first, so that it opens under the tracks.

| Do this | And this happens |
|---|---|
| Double-click a hit in the editor | A pin holds it where it is. Where there is no hit, the pin goes to that place |
| Drag the pin | The hit goes to another beat. It sticks to the lines that **Snap** says, or with Command to none. What lies beyond the next pin on either side stays where it is |
| Double-click the pin | It is gone, and its hit is back between its neighbors |
| **Pin Every Hit** | Every hit gets a pin, and it still sounds the same |
| **Straighten to the Grid** | Every hit goes to the nearest line. The slider beside it says how far: at 100 all the way, at 50 half of it, so that it still swings a little. You can also turn it afterwards, and listen |
| **Take the Pins Out** | Every hit is back where it was |

The last three are in the menu **Functions**, too, and there they work on all the regions you have chosen.

- **It keeps its pins,** when you cut, trim, join, copy, loop or reverse the region, and at another tempo. The hits stay on their beats.
- **What it can't do.** Nothing is stretched to more than four times its length or squeezed to less than a quarter: there the pin stops. A region with [takes](#takes) can't have pins until you flatten them. One that goes at a speed of its own follows the song from its first pin on.

### Sections

The strip above the tracks is the arrangement. Every section has a name, a length and the patterns that play in it.

| Do this | And this happens |
|---|---|
| Drag its right end, or double-click there | It gets longer or shorter, or as long as you type. Everything after it moves along |
| Drag its middle | It moves to another place in the song |
| Double-click its name | Rename it |
| Right-click it | Cycle it, bounce it as a loop, split, join, duplicate or delete it |
| **+** beside **Arrangement** | A new section after the one the playhead is in |

Whether a section is calm, a build, a drop or a break is set in its right-click menu (**Make It a Drop**), or [on the Board](#sections-on-the-board). **To the drop** goes by that. How often it plays and what follows it are in the same menu: [What happens next](#what-happens-next).

### Markers

A marker is a place with a name. Option ' puts one where the playhead stands, and while the song plays on the nearest bar, so you can mark the places you like as they go by. They have a row of their own under the arrangement, which is only there while the song has some.

| Do this | And this happens |
|---|---|
| Click a marker | You go there. While it plays, on the next bar, as with a section. A second click takes that back |
| Drag it | It moves, along the grid |
| Double-click it | You give it a name |
| Click **Markers** at the left of the row | The list of all of them. Click one to go there |
| Right-click it, or the ruler | Everything else: a new one here, the cycle from this one to the next, delete |

A marker belongs to the section it lies in and goes along when you move that. When Auto Song or a remix lays other sections there, it stays in its bar. If the new song is shorter than that, it is gone, and Undo brings it back.

### Tempo

Click **BPM** and type it, to the thousandth if you like. The arrows move it by one, with Shift by a tenth, with Option by a hundredth. **Tap** (or Shift T) takes it from your hand. Everything follows: samples, echoes, LFOs, Serum.

### Colors, icons and tracks out of sight

**Color and Icon…** in the menu **Track** (Option C, or the round one beside the name of the track in the inspector) has thirteen colors and twenty-one icons. The color is on everything of the track: its head, its regions, its notes and its strip. Red Chrome has them, too, only darker, like lamps behind dirty glass.

You don't have to choose any. Every track has a color by itself, by what it is: drums are copper, basses blue, voices orchid, and so on. If there are several of a kind, each gets one of its own, so you can tell them apart. That goes for the stems of a song and for the band of a remix as well. **By Its Kind** goes back to it. With several tracks chosen a color is for all of them, and a group can hand its own to its tracks.

**Hide Track** (Control H) takes a track out of sight, in the tracks and in the mixer. It plays on, and it is in every bounce. Above the tracks it then says how many are hidden: a click has their names, and a name brings that one back. **Show All Hidden Tracks** is Control Shift H. A hidden group takes its tracks along.

## What happens next

A song doesn't have to go from its first section to its last, and never has to go the same way twice. Every section can say how often it plays, and what follows it. Four sections are an evening then.

Right-click a section and choose **What Happens Next…**, or press Shift W for the one that plays.

![What happens next: over the tracks runs a ribbon with the sections in the order in which they will come, and a small panel says how often the Break plays and what follows it](images/next.webp)

| | |
|---|---|
| **Plays** | **Once**, **Twice**, up to 16 times, or **Until You Go On** |
| **Then** | **The Next One**, as it always was. **Itself Again**, **The First One**, **Any of Them**, **Any Other One**, or a section you choose |
| **Or** | Something else, some of the time. The slider says how often that is, in a hundred times |
| **As It Was** | Once, and then the next one |
| **Let the Song Wander** | For the whole song: after every section, half the time, another part of the same kind comes than the one that is next. So a build still ends in a drop, but not always in the same one |

The section has a small sign then: how often it plays, and an arrow, a die or a circle for what follows. The inspector has the same settings under **Section**, and the Board has a button for them at the head of the section.

As soon as one section says anything of its own, a ribbon runs over the tracks and over the Board. On its left edge is now, and the parts that are coming move towards it, in the order in which they will come. Point at one and the foot of the window says in how many minutes. Click it and the song goes there, and a second click takes it back.

- **The way has a number.** It stands at the left of the ribbon. The same number goes the same way, every time you play it from the beginning, on any Mac. The die beside it throws another one, or you type one you liked.
- **Go On**, or Shift N, is for a section that plays until you say so, and for any other that has more rounds to go. It plays to its end, and then the way goes on. Press it again to take that back.
- **Straight on.** The arrow at the right end of the ribbon lets the song go along its line, whatever its sections say. They keep what they were told.
- **Hold this section** and the **Cycle** come first. The way waits meanwhile and goes on where it was.
- **When you go somewhere by hand,** the section begins anew there: it plays as often as it says, and then the way goes on.
- **Automation** plays its lines again every time their section comes round. What you record into such a section goes into its patterns, whichever time it was.
- **Bounce** and **Film** can follow it: choose **Its way**, and for about how long. The file ends with the end of a section, so it is a little longer than you asked for. A section that waits for you plays once there, because in a file nobody can say so. **The whole song** is still every section once.
- **In Endless and on the DJ page,** a song that goes its own way has no end, so the next record comes when it has dropped as often as is set there, or when it has been on for as long as its line is. In Endless it goes another way every time it is on.

A song in which no section says anything sounds and looks as it always did.

### Launch on the phrase

What you start by hand comes in on the next bar. Music is mostly built in fours and eights, though, so you can let it wait for the next line: 4, 8 or 16 bars. Then you can press a key whenever you like, and it still comes in where it belongs.

It is set in one place, **Launch** in the display, between **Swing** and the name of the section. Click it for the list, or drag it up and down. Shift L opens the list wherever you are, and the Board and the [stem pads](#stem-pads) have a button that shows the same list.

| | |
|---|---|
| **On the Next Beat**, **On the Next Bar** | As it always was. A mute and a visual come at once |
| **Every 4 Bars**, **Every 8 Bars**, **Every 16 Bars** | Where the next four, eight or sixteen bars begin, counted from where the section began |
| **When the Section Ends** | Not before the next section |

This holds for another section, a pattern, a remix, a stem pad, a mute and a visual.

- **What waits blinks amber,** with the number of bars that are left: the section over the tracks, the key of the mute, the letter of the pattern, the key of the remix, the pad, the visual in the list. The display counts, too.
- **A second click takes it back,** as if it had never been pressed. The list in the display has everything that waits, and if that is more than one thing, **Take All of It Back**.
- **Where another section begins is always a line.** What waits comes there at the latest. A section that goes round and is shorter than the line counts its rounds: with eight bars, a section of two waits for its fourth time.
- **A remix that comes in slowly:** it begins as many bars before the line as it takes, so that it is all there on it.
- **At once after all:** Shift-click a mute, and it doesn't wait, whatever is set.
- **While the music stands still,** no bar goes by. What still waits when you press Stop comes in with Play.
- **In words,** on the Board: `launch every 8 bars`, `launch on the beat`.
- It is kept with the song. While records come and go, on the DJ page and in Endless, it stays the way you set it.

## Piano roll

Choose a track that plays notes, and the pattern it plays is underneath, beside a keyboard. The harder a note is played, the brighter it is. The rows of the scale are a little lighter than the others.

![The piano roll: four bars of long chords with a melody above them, and at the bottom how hard each note is played](images/roll.webp)

| Do this | And this happens |
|---|---|
| Click an empty place | A note, as long as the last one |
| Drag across | Chooses every note you touch, with Shift more of them |
| Drag a note | Moves it, and all that are chosen with it. With Option you get a copy, with Shift it stays in its row or on its beat, with Command it goes between the lines |
| Drag one of its ends | Longer or shorter |
| Double-click it | It's gone |
| Click a key on the left | You hear it. Shift-click it to choose every note on it |
| Draw in the lane at the bottom | How hard each note is played. **Velocity** has the other lanes: **Chance**, **Note Repeat**, **Start Offset**, and **Wobble** on a bass that does |
| Pinch | Fewer bars, or more |

- **Grid** is what notes stick to, from a bar down to 1/32, and triplets.
- **Quantize** pulls the chosen notes onto the grid, or all of them if none is chosen. Its menu says which grid and how much of the way. Half the way keeps half of the feel.
- **Snap to Scale** keeps every note in the scale of the section. Switch it off for the notes between. They have an amber edge, and **Put Into the Scale** takes them to the nearest one that belongs.
- **Chord: Off** makes a whole chord out of one click once you choose one: an octave, a power chord, a triad, a seventh and more, always in key. The basses and BREATH play one note at a time, and it says **One at a Time** there.
- **How long.** On the right you choose 1, 2, 3, 4 or 8 bars. What lies behind a shorter end is still there when you make the pattern longer again.
- **Make Its Own** gives the region you chose a pattern that nothing else plays. The button **…** beside the letters copies, clears or changes a pattern.

**Edit**, **Functions** and **View** list everything, with [its key](#in-the-editors). Some of **Functions**:

| | |
|---|---|
| **Force Legato** | Every note lasts until the next one begins |
| **Humanize** | A little off the grid, and not all equally hard |
| **Strum Up**, **Strum Down** | The notes of a chord one after the other. Once more, and they are further apart |
| **Half Speed**, **Double Speed** | Everything takes twice the time, and the pattern gets longer for it. Or half the time, and it goes round twice |
| **Reverse**, **Invert** | Back to front, and upside down |
| **Slide** | On a bass or a plug-in: it glides into the note from the one before |

## Sampler and drums

**The step sequencer.** It opens for a drum track, with a row for every drum and a place for every sixteenth. A click writes a hit or takes it out, and dragging goes on with that. Hold Command and drag across to choose hits, and then move, copy or quantize them as in the [piano roll](#piano-roll).

![The step sequencer: eight drums with a row of steps each, below them how hard each hit of the kick is played, and at the bottom the sound of the kick](images/drums.webp)

| Do this | And this happens |
|---|---|
| **Kit** | Another kit plays the same pattern: one of ours, or one that is [calculated as it plays](#drums-that-are-calculated) |
| **Grooves**, **Fill**, **Humanize** | A whole beat to start from, a fill for the end, or a looser hand |
| Click the name of a drum | You hear it, and the lane at the bottom is about it: **Velocity**, **Chance**, **Note Repeat**, **Start Offset**, and for a drum with a sample of its own also **Note** and **Gate** |
| **−** and **+** over that lane | So many hits of this drum, spread evenly over its row |
| Drag the end of a row | It goes round in its own time. A row of 12 against 16 is where it gets interesting |
| 16, 32, 64 or 128 | How many steps the pattern has. 128 are eight bars |
| Right-click a hit | How often it sounds within its step, and how likely it plays |
| Below the steps, or under the tab **Drum** | What the chosen drum is made of: **Drum**, the sound that is built in, a **Sample** of yours, or **Both** |
| Drop a drum loop on the track | It asks: the loop takes the place of one drum, or the app finds the kick, the snare and the hats in it and writes down what they play |

### Drums that are calculated

![The page of a calculated drum: on the left its name and a one-eyed skull with lightning between its teeth, in the middle twenty-four knobs, on the right a picture of the stroke, and below it the eight drums of the kit](images/thunder.webp)

There is no recording in these. Every stroke is worked out while it plays, so you can turn anything about a drum in the middle of a beat, and a soft stroke is really a softer one. Choose **Live Drums** under **New Track…** to begin with one, or change a drum track you have with **Kit**.

| Do this | And this happens |
|---|---|
| **Kit**, under **Calculated Live** | **First Thunder** is tight and dry, for two-step. **Far Thunder** has a long kick and a wide, thin snare, for half-time. **Dry Thunder** is for rollers, **Second Thunder** for broken beats, **Grave Thunder** short and heavy, for half-time. **Low Thunder** has a deep kick and a big snare, for dubstep and riddim. Your pattern stays |
| The name of the drum, or **‹** and **›** beside it | Another drum in this place, out of fifty-four |
| **Tune**, **Dive** and **Fall** | How low the stroke ends, how far it falls on the way there, and how fast |
| **Knock** and **Snap** | How hard it begins |
| **Noise**, **Color** and **Tail** | The hiss in it: how much, how bright, how long |
| **And the rest** | Twelve more knobs. In a low window they are behind **More…** |
| **Drive**, **Crush** and **Room** | These three are for the whole kit |

The picture shows the stroke as it is: the line is the pitch as it falls, the pale shape the body, the colored one the noise.

### The sampler

It has eight pads. Drop a loop on it and choose **Slice it across the pads**: it is cut at its hits, at equal lengths or at each beat, and pattern A plays it as it was. B to H put it back together differently. Or put a different sound on each pad. A pad can play once, for as long as the note, or round and round. It can keep its pitch when the tempo changes, go backwards, cut off the pads of its group, and duck the other tracks. Move a cut or slice it again, and the patterns you changed stay as you left them. If the other pads have sounds of their own, it asks first. **Sample What You Just Heard…** in the menu of a pad [cuts a sound out of the last two minutes](#sample-that) and puts it there.

## Recording

Press **R**, or the red button at the top, and play or sing. What it records goes by the track you have chosen:

- **A track that plays notes:** what you play on a MIDI keyboard, on the letters with [Musical Typing](#musical-typing), or on the pads.
- **An audio track:** [sound](#recording-sound), from a microphone or an instrument on a cable. Its own **R** has to be red for that.

**R** again ends it. One take is one step of Undo, also while it still runs.

### Playing it in

What you play goes into the pattern that plays, and it stays as you played it. The app knows how long the sound takes to your ears and puts every note where you heard it. If the track rests in this section, it gets an empty pattern for it. On a track with [regions of its own](#regions-of-notes) it is kept where you played it.

Right-click the red button at the top for how it is recorded:

| | |
|---|---|
| **As Played** | Exactly as you played it |
| **Quantize to 1/16**, **1/8**, **1/8 Triplet** | Drawn to that grid while you play. **Strength** is how much of the way |
| **Overdub: Add to What Is There** | What you play is added, every time round |
| **Replace What Is There** | From your first key on, what was there goes when the song comes to it |
| **Count-In** | One or two bars of clicks before the song starts, when it stood still. It counts for sound as well |
| **Click While Recording** | The metronome is only there while you record. The clicks are never in a bounce |

### Keep What I Just Played

You tried something, it was good, and nothing was recording. Press Control Option Command R. What you played last becomes a pattern of one, two, four or eight bars, and the song plays it. If you played over a pattern, that comes along, unless **Replace What Is There** is set. A pause of more than two bars is where it begins.

### Recording sound

An audio track records what comes in through a microphone or an interface. Press the red **R** of the track, or Control R, and its input is open: the meter beside it shows how loud it is. The first time, macOS asks whether Chimera DAW may use the microphone. Then press **R** on the keyboard or the red button at the top, and sing. Press it again to stop. What you sang lies on the track as a region.

- **It lies where you sang it.** What the input, the speakers and the devices on the way are late by is taken out. Should your interface say something wrong about itself, **Recording Offset** in the menu of the input puts that right: 5 lays what you record from then on 5 milliseconds later, -5 that much earlier.
- **Which input.** Right-click the **R**, or click **Input** in the mixer or in the inspector: the device, and for an interface with several channels which one, or which two for stereo. Each track remembers its own.
- **How loud.** The meter turns red at its end when it was too loud, and stays like that until you click it. Turn the input down on the interface, not here: what is clipped can't be repaired.
- **Counting in.** The same as for notes. What you sang just before the first beat isn't lost, it is in the sound before the region begins. Pull its left edge out.
- **Several at once.** Every track with a red **R** records, each from its own input.
- **Over something.** What was there makes room, and Undo brings it back. A [locked](#every-day) region stays, and what you sing lies round it. If there is no room at all, it is only in your samples, in the folder Recordings.
- **Changed your mind?** Undo while you record stops it and takes back what you have just sung, and nothing else.
- **Where the files are.** In your samples, under Recordings and the name of the song, as WAV with 24 bits.
- **While the tempo moves,** what you sing can't be brought to one tempo. Such a region stays the way you sang it and doesn't follow the song when you change its tempo later: in the inspector its **Flex & Follow** is **Off**.
- **If the input goes away,** because somebody pulls the plug or sets the Mac to another one, the **R** says so. What came before that is on the track. One press on the **R** opens the input again.
- **Nothing gets lost.** It is written to the disk while you sing. If the plug is pulled, the disk is full or the app breaks down, what you had until then is kept. After a breakdown it is back on its track when you open the song again.
- **How long.** An hour at the most. Then it ends by itself and the app says so.

An input is open only while its **R** is red. As long as it is, the Mac doesn't go to sleep.

### Takes

Set the cycle to the part you want to sing and record. It goes round and round, and every time round is a take of its own. Press **R** when you have enough: the takes open below, the newest on top. In the row above them you see what is heard, and at first that is the last one you sang to its end.

![Five takes of one part, one under the other: the lit pieces are the chosen ones, and the row above them shows the voice that comes of them](images/takes.webp)

- **Swiping.** Drag across the part you like in a take, and it is heard there. A click takes the piece under the pointer, a double-click all of the take. Where one gives way to the next they cross over for a fiftieth of a second, so nothing clicks. Escape calls a swipe off while your hand is still on it.
- **Borders.** Drag the one between two pieces to move it.
- **One take alone.** The **S** beside it plays it by itself, from its beginning to its end. Click it again, or choose something, and you hear your choice again.
- **Names.** Right-click a take to give it one, to use all of it or to delete it. What was recorded stays in your samples.
- **A closer look.** Pinch, or hold Command and scroll. **Show All** goes back.
- **Flatten**, or Control U, makes one sound of what is heard, as a file of its own. Undo brings the takes back.

On its track the region says how many takes it has, and a click on that opens them again. Move, cut, loop, fade and reverse it as you like, the takes come along. Record over the same place once more, and what you sing becomes one more take. A region has room for 400 of them. Two things need one sound to work with: **Let Something Else Say It…** and **Slice to a New Sampler Track**. Flatten the takes first.

### Hearing yourself

You don't hear yourself through the app until you say so: the **I** beside the red **R**, or Control I. Then what comes in goes through the track, its devices and its fader, so you sing into the echo you will have in the song. It is only what you hear. The recording is made before the devices, and a bounce never has any of it.

- **It is late.** Point at the **I** and it says by how much: "You hear yourself 28 ms late". From about 20 milliseconds on that can put you off. Many interfaces can play you back to yourself directly, which is quicker: then leave the **I** off.
- **Put headphones on.** Out of speakers the microphone hears itself, and that can begin to howl. If the sound comes out of speakers, the app warns you first. If the headphones are pulled out, it goes silent at once and says so.
- **If it does howl,** the app notices within a second or two, switches it off for that track and says why. To find out, it holds the sound of that track back for a moment when a note stands still for long. With headphones it never does.
- **Singing over something.** What lies on the track is silent while you record over it, and is heard again when you stop.

A synth or a guitar on a cable can't howl. Say **Switch It On**, and it won't ask again for that input.

### Keep That

The app always remembers the last two minutes of what it played. When something good has gone by, press Shift Command R, or the button right of the pencil: the last 8 bars you heard are in your samples, in the folder Kept. You need not have recorded anything, and the music goes on.

- **On the bar lines.** That is where it is cut. It goes round without a click, at the tempo of the song. If you press just before a bar line, that bar still counts.
- **More, or less.** Right-click the button: **Keep the Last 16 Bars** and **Keep the Last 32 Bars** do it at once, and from then on the key does it that way.
- **One track only.** The same menu has a line with the name of the track you have chosen, and the menu of any track has one, too. That is the track with its devices, without the echo and the reverb, which belong to the song.
- **Onto a New Track** lays it where you heard it. That track is silent at first, because everything it is made of is still there: mute the others, or move it to where it should go. **Into a File** puts it where the bounces are.
- **It is what you heard,** knobs, glitches and all. A bounce plays the song anew, this keeps the moment.

When the music stands, the memory waits.

### Sample That

Something good has gone by, and you want to play with it. **Sample That…** is in the menu **Record** and at the end of the menu of **Keep That**. A pane opens at the bottom with all you have heard in the last two minutes. It is held still, and the music goes on. The last four bars are chosen already.

- **Choosing.** Drag across the picture, or drag the two ends. They stick to the beats, or to the bars when you see a lot of it at once. Hold Command and they go where your hand goes. A click puts the choice somewhere else, as long as it was, and **Beat**, **Bar**, **2 Bars** and **4 Bars** change how long it is.
- **A closer look.** Pinch, or hold Command and scroll. The small picture at the bottom is all of it: drag there to look further back.
- **Listen** lets your choice go round in time with the song. Change it, and you hear the new one.
- **Slice Across Pads** cuts it at the flags 1 to 8 and puts a piece on every pad of a new sampler track, with patterns that play them: A plays it as it was, B to H put it back together differently. **Cut at** says where it is cut: at the hits, into equal pieces, or at each beat.
- **One Pad** puts all of it on the next free pad. The pane stays open, so you can go on collecting: a hit, a word, a chord.
- **Onto** is the sampler it goes to, a new one or one you have.
- **Something else than everything.** The menu at the top has every track, and the region you have chosen. **Newest** takes the last two minutes again, because what is held doesn't change by itself.

It works from the other side, too. Right-click a track: **Sample This Track…**. Right-click a region: **Sample a Part of It…**. Right-click a pad: **Sample What You Just Heard…**, and then it goes onto that sampler.

What you cut out is in your samples, in the folder Kept. On its pad, two beats or more follow the tempo of the song, and anything shorter keeps its own speed.

## Controllers

Any knob and any button in the app can be turned and pressed with a controller: a box of knobs, a grid of pads, a keyboard with faders. Right-click it, choose **Learn from a Controller**, and turn or press what is to do it from now on. With the pointer resting on something, Command L does the same, also where a right-click does something else.

- **Nothing jumps.** A knob of a controller rarely stands where the one on the screen does. It does nothing until it comes past that value, and from there on it has it. A sign at the bottom shows where both of them are, and which way to turn. Knobs that go round without an end go on from the value right away. The app finds out by itself which kind yours are.
- **Which track.** What stands in the mixer belongs to the place of a track: the first fader is the first track, in every song. A knob of an instrument or of a device belongs to the track you have chosen, so the same eight knobs turn all of them, one after the other. In the list you can choose another track for each.
- **Pads press buttons.** A glitch, an effect of the visuals or a pad of a deck is there for as long as you hold it. On a knob, a pad turns it all the way up while you hold it, and one that has places goes on to the next.
- **What is learned plays no track any more.** All other keys and pads still do.

It is the same as turning it with the mouse: it can be undone, and with **Write Automation** on it writes. What is learned is kept for the controller and not for the song, so it is there in every song, and again tomorrow when you plug it in.

**Controllers…**, in the menu **Chimera DAW** or with Option Shift K, is the list of all that is learned. Turn something, and its line lights up. The cross beside a line forgets it. Below the list are ready ones:

| | |
|---|---|
| **Eight knobs at once** | Turn the first one and the one next to it, and all eight are learned. **Track Levels** are tracks 1 to 8, **Macros** those of the section that plays, **Both Decks** low, mid, high and filter of the left deck and then of the right one |
| **Sixteen pads at once** | Hit the one at the bottom left. **Deck Pads**: the upper eight are the pads of the left deck, the lower eight those of the right one. **Mute and Solo**: the lower eight mute tracks 1 to 8, the upper eight solo them. **Sections**: 1 to 16 |
| **Any command** | What has no button of its own, like *Tap the Tempo* |

With **Light its pads** a pad gets its own note back while what it does is on: a muted track, a part of a record that plays, the section you hear. Most pads light up from that. Leave it off for a keyboard that has sounds of its own.

### A clock for other gear

Drum machines, synths and effects that understand MIDI clock can follow the song: its tempo, its start and its stop. Choose **MIDI Clock…** in the menu **Chimera DAW**, or right-click the tempo, and switch on the machine. Until you do, none of them gets anything. What you switch on stays on, for every song.

- **It comes in where four bars begin,** counted from the beginning of the section, so patterns of one, two or four bars lie right. When you press Play at the beginning of a section, it is there with the first beat.
- **It goes along:** with every tempo, also with a section that slows down. After a jump that brings the bars out of step it begins again with the next one.
- **It stops with the song.** The ticks go on, so an arpeggio or an echo that takes its tempo from them keeps it.
- **Timing**: the clock is sent for the moment you hear the beat, whatever your speakers take. If the machine still sounds early or late, move it with **−** and **+**, in thousandths of a second.

For another program on this Mac, switch on the IAC driver in *Audio MIDI Setup*, and choose its bus here.

## Automation

Press **A** on the Tracks page. Every track shows a line over its regions: how loud it is as the song goes by. The button in the track's header says which knob the line turns. Click it for another one: pan, the sends, any knob of the instrument, or any knob of a device on the track.

![The Tracks page with automation: a line over every track, some of them bent, and under the bass a second lane for a knob of a device](images/automation.webp)

| Do this | And this happens |
|---|---|
| Click where nothing is | A point. The first one brings a second at the start of the song, where the knob stood until now |
| Drag a point | It goes along the grid. Shift moves it only up and down, or only sideways. Command lets go of the grid |
| Drag the line between two points | Both ends go up or down with it. With Option, it bends |
| Double-click a point | It is gone |
| Drag across points | They are chosen, on as many tracks as you touch. Drag one and all of them come along. Copy and paste work, too, also onto the line of another knob |
| Right-click a point | Type its value, or let it hold until the next one |
| The arrow beside the name | More lanes under the track, for its other knobs |
| Right-click any knob in the app | **Show Its Automation**, or **Remove Its Automation** |

- **You see it.** A knob that moves by itself moves on the screen, too, in every window, and has a small amber mark.
- **A point belongs to its section.** Move, copy, split or delete the section, and its lines go with it as you heard them. In the same way a device you drag to another track takes its lines along.
- **The effects have lanes, too.** Click the name of a lane, then **Echo, Space and the Way Out**.

### Written by hand

The pencil beside the red button is **Write Automation** (Shift A, on every page). While the song plays, any knob you turn writes its line for as long as you hold it. Let go, and it follows the line that was there. What you write appears in amber as it comes, and is tidied to the few points it needs. All you do until nothing is held any more is one step to undo.

## The mixer

Press **X** on the Tracks page. Every track has a strip, then come the strips all tracks can send to, and at the right end is the way out: the Stereo Out, and beside it the **Master**, which shows how loud the song is and helps you to finish it.

![The mixer: a strip for every track with its sends, its pan, a fader and a meter, at the right end the Stereo Out, and beside it the Master with the loudness and the faders of the five parts](images/mixer.webp)

Every value on a strip works the same way: the fader, the pan, what goes to **Echo**, **Space**, **A** and **B**, **Duck**, the **Glue**, **Push** and **Ceiling** of the Stereo Out, the five parts, and the small fader and the small pan beside the names of the tracks.

| Do this | And this happens |
|---|---|
| Drag it | It moves. With Shift it moves six times finer |
| Double-click it, or its number | Type it: `-4.5`, `L 20`, `55%` |
| Option-click it | It goes back to how it came |
| Right-click it | Its automation |
| Hold **M** or **S** on a strip and draw across its neighbors | They all become what the first one became. On the Tracks page it works downwards |

- **Several strips at once.** Command-click the strips you want, or Shift-click for all of them up to that one. What you do to one of them is done to all: faders, pans and sends, mute and solo, a device you put on, freezing, and where they play to. If you drag, the distances between them stay. A number that you type is for all of them. It is one step of Undo, however many they are.
- **Narrow and wide.** The two small buttons beside **Master**. Narrow, half as many again fit side by side; wide, every number is written out. Another click brings back the usual width.
- **A picture of the sound:** it is on the chosen strip, under its devices: the bass on the left, the highs on the right. Point at it to read where it is loudest. A click opens its equalizer, SCALPEL, and puts one on if it has none.

### How loud it is

Beside the Stereo Out stand three numbers about the whole song, as the broadcasters measure them (EBU R 128): its **Loudness** in LUFS, its **True peak** (how high the sound goes between the samples, where a phone or a car radio finds it) and its **Range** (how far its quiet and its loud parts lie apart). They are measured for as long as the song plays. **Start Over** forgets what was heard so far; another song does that by itself. The button **Master** over the mixer puts all of it away and brings it back. How loud a file is to be is said [in the Bounce sheet](#how-loud-the-file-is).

### The five parts

Five small faders on the page **Parts** of the **Master**: drums, bass, music, vocals and FX. Each turns all of its tracks together, after their own faders and with everything they send, so the balance between them stays as it is. Under each are a mute and a solo.

| Do this | And this happens |
|---|---|
| Drag a fader | That part gets louder or quieter. A double-click types, an Option-click puts it back to 0 dB |
| Point at a part | Its strips light up, and the line at the bottom names them. A click on its name chooses them |
| Right-click a part, **All Five Back to 0 dB** | All of them are where they were |
| Right-click a track or its strip, **Part of the Song** | It belongs to another part from then on. **Let the App Decide** in the same menu goes by what is on the track and what it is called |

With the drums muted here nothing dips under the kick any more, as when the drum track itself is muted. A part on solo and a track on solo are both heard. A track that is silent because of its part says so on its own **M**. Where the faders stand and which parts are muted is kept with the song, and it is in every bounce and film. A solo is for the moment. The five switches of a deck on the [DJ page](#the-pads-of-a-deck) are others, and work on top of these.

### Hearing the mix another way

The page **Listen** of the **Master**. Only you hear any of this. No bounce, film or recording has it, it doesn't belong to the song, and the app always starts without it. While something is on, a lamp at the top of the window says what, and a click on it brings the mix back.

| | |
|---|---|
| **Mono** | Both speakers play the same, so only the middle is left. What gets thin was only in the sides |
| **Dim** | 20 dB quieter |
| **Bass** | Only what is below 120 Hz |
| **Sides** | Only what is different between left and right. Neither the kick nor the bass should be in it |
| **Phone** | One small speaker without bass. What you still hear of the bass line is what most people will hear of it |

### A reference

A finished song you like the sound of, to hold yours against. Click **Choose a Song…** on the page **Listen**, or drop its file there. It plays beside yours, in time with it: the app finds its beat, its bars and its drops, and lets its first drop come where yours does. **V** goes from the one to the other and back.

- It is made as loud as your mix, because the louder of two always sounds better. The line under it says by how much. **As Loud as My Mix** in its menu switches that off.
- It is not slowed down or sped up. At another tempo it runs on at its own, and is on the beat again each time you go over to it.
- Click into its picture to have that place of it now. The bright parts are its drops. **Its Drop on My Drop** lays it as at the beginning.
- The menu behind its name keeps the last twelve. The files stay where they are and are never copied.
- The five checks above work on it too, so its bass can be held against yours.

### Finishing a song

The page **Finish** of the **Master** has six ways to finish a song, and one **Amount** for how much of it. A click puts one on the Stereo Out, another click takes it off.

| | |
|---|---|
| **Clean** | No rumble, less mud, a little more air |
| **Loud** | Louder: by about 3 dB with all of it |
| **Warm** | Rounder at the top and fuller at the bottom, like tape |
| **Hard** | More under the hits, less mud around them, more edge |
| **Wide** | The sides open up, and the bass stays in the middle |
| **Rough** | Edges and grain |

Only **Loud** makes the song louder. The other five are as loud as it was, whatever the amount, so that you hear what they do and not that it is louder. Each is made of the app's own devices. They stand on the Stereo Out like any others, and you can open and turn them. What you turned by hand stays turned when you change the amount.

**Check the Mix…** plays the whole song once, as fast as this Mac can and for nobody to hear, while what you hear goes on. Then it says line by line what could be better, and each line has a button that does something about it:

| | What it looks at | What the button does |
|---|---|---|
| **Below 40 Hz** | What lies so deep that hardly any speaker plays it | Cuts it off, at 40 Hz at the most |
| **Bass at the sides** | How much of all below 120 Hz is off the middle | Turns up **Mono Bass** on the Stereo Out |
| **Around 3 kHz** | What sticks out where ears are most sensitive | Takes that much out |
| **Vocals** | The vocals against everything else. Only if the song has some | Turns up their fader among the five parts |
| **Loudness** | Against the [reference](#a-reference). Without one it only says the number | Louder, or quieter |
| **True peak** | How high it goes, between the samples as well | Turns down the **Ceiling** |

With a reference its curve is drawn beside yours. After each button it listens again by itself and shows how it was before and how it is now. A song with plug-ins of other makers waits for **Listen Again**, because all of them have to be opened once more for it. What it says is measured and not a matter of taste: a song can be right with every line lit.

### Tracks that rest

**Freeze** (Control F, or the snowflake) takes down once what a track sounds like, for the whole song. From then on it plays from that, while its instrument, its devices and its plug-ins sleep. It sounds the same, bit for bit, and costs next to nothing. The snowflake is on the name of the track when the pointer is over it, and beside the pan in the mixer. It is lit as long as the track is frozen.

| | |
|---|---|
| Freeze or unfreeze | Click the snowflake, or press Control F for all chosen tracks. A group stands for the tracks in it |
| What still works | Fader, pan, the sends, the low cut, **Duck**, mute, solo, and automation of all of these |
| What wakes it | Anything that changes its sound: a step, a knob, another tempo, and if one of its devices listens to another track, that one being muted or switched off. The track plays itself again at once and the app says so, with **Freeze Again** beside it. Undo brings the frozen sound back |
| What can't be frozen | NERVE, which makes no sound, and the strips all tracks go through |

Whatever is left to chance in a track stays the way it fell. Nobody can play on a frozen track: the app says so and offers to wake it. A saved song remembers which tracks are frozen. The sound itself lies in the app's own folder and not in the song file. If it isn't there, on another Mac for example, the track simply plays itself. Frozen sounds that no saved song uses are cleared away by themselves, and so are those of songs nobody has opened for sixty days. Frozen tracks take 23 MB of memory for each minute, and all together a quarter of this Mac's memory at most.

OMEN goes by where the song is going, as long as its **Follow song** is on. So it plays itself, though it is frozen, while you hold a section, while the song goes [its own way](#what-happens-next), and in a cycle that begins or ends inside a section. It rests again when the song goes straight on.

**The power button,** beside the snowflake, switches a track off: it plays nothing and costs nothing, until it is switched on again. Mute only makes a track silent, it still works along so that it comes back in time. A group that is off takes its tracks along. Bounces and films leave out what is off. Like Mute it is no step of Undo.

**What Costs How Much…** in the menu **Mix**, or a click on the number of the processor at the bottom right, lists every track with its share of one processor core, the dearest first, and beside each what helps: **Freeze**, or **Switch Off** for one that is muted.

## Groups and sends

A group is one track that others play into, with a fader, a pan, sends and devices of its own. It stands over its tracks, which move in a little.

**To make one,** click **Group** over the tracks, **+ Group** under the last of them or in the mixer, or press Option Command G. A sheet lists all of your tracks: tick the ones that belong together. **Drums**, **Basses** and the other kinds at its top tick all of that kind at once. Give the group a name if you like, and click **Make the Group**.

**A Group for Every Kind** does the whole song in one go: your drums, your basses, your music, your voices and your effects each get a group. Tracks that are in one already stay there, and one Undo takes all of it back.

Or Command-click the names of a few tracks and press Shift Command D, as in Logic.

![A group in the mixer: BASSES stands before its three tracks, with devices of its own, and every strip has its sends, a fader and a meter](images/groups.webp)

| Do this | And this happens |
|---|---|
| Drag the name of a track onto the group | It goes in. Drag it out again and it plays straight into the mix. **Plays Into** on the left does the same |
| Double-click the group's row, or its arrow | Its tracks are put away, and play on |
| Mute it, or solo it | It counts for all of its tracks |
| Hide it, freeze it, or give it a color | So does that: [out of sight](#colors-icons-and-tracks-out-of-sight), [frozen](#tracks-that-rest) |
| Shift Command U | Takes the group apart. The tracks stay |

A song has room for 32 tracks, groups included. The group's fader takes along what its tracks send, so the room gets quieter with them. A group can't be in another group. One without devices whose fader is at 0 changes nothing about the sound: then it is only a folder.

**Echo** and **Space** are the two effects every strip can send to. There are two more ways, **A** and **B**, each with devices of its own. You only see them once something goes there: **Send to A** and **Send to B** are over the mixer and in the menu **Mix**. The first thing you send to A puts SPIRE on it, a reverb that climbs, and the first thing you send to B a CATACOMB. Take them off, or put anything else there: a compressor under the drums, a distortion under the bass.

## Note play

Over the editor of every instrument is a strip that plays with its notes. The pattern itself stays as you wrote it.

| Part | What it does |
|---|---|
| **Arpeggio** | The notes of a chord one after the other: up, down, both, as played, or at random. Beside it: how fast, over how many octaves, and how long each note is |
| **Chord** | Makes a chord out of every note, always in the key of the section |
| **Strum** | The notes of a chord are struck one after the other, from the lowest or from the highest |
| **Humanize** | Every note a little late, and some of them softer |

What is left to chance here is the same each time the song comes round, and in the bounce. If you record what you play, the pattern gets the keys you pressed, not what the arpeggio made of them. The basses and BREATH sing one note at a time. With the arpeggio on they play the notes of a chord one after the other. Without it, **Chord** and **Strum** are gray.

### Who listens to whom

- **Duck** on a strip dips a track under the kick. Right-click it, or see **Duck Listens To** on the left, and it dips under any other track instead: **At Each Hit**, which suits drums, or **For as Long as It Sounds**, which suits a voice.
- ANVIL and TRIPTYCH have a knob **Listens To**: themselves, the kick, or a track. Then it is that track that presses them. CHOIR can take another track for its voice.

What they hear is the track itself, before its fader and its devices. Turn it all the way down and it still pushes. Mute it, and nobody hears it.

## Devices

Press **D**. The sound of the chosen track goes through its devices from left to right. Each has a small drawing that does what you hear. In Red Chrome they are 3D objects joined by cables, and you can turn them round.

![The Devices part: the chain of a bass, first its own synth, then VISE and GULLET, each with its knobs and a drawing that moves with the sound](images/devices.webp)

| Do this | And this happens |
|---|---|
| **Add Device…** | Eighteen to choose from, with pictures. They join without a click, so try them while the music plays |
| **Roll the Dice** | A whole chain that suits the track |
| Drag a knob up or down | It turns, and with Shift it turns finely. A double-click sets it back. A right-click types a number, lists the choices, or lets [NERVE](#modules) move it |
| The name over a device | Its sounds. ‹ and › try one after the other, each about as loud as the last |
| Drag a device along the chain | It changes its place, and the order is what you hear |
| Right-click one | Copy, paste, duplicate, move it to another track, take it off |

Channel strips list them under **Audio FX**: click one to see it, Option-click to switch it off. Up to eight fit on a track, and up to four [plug-ins](#plug-in-effects) come after them. Whatever is on them, the tracks stay exactly in step.

![The sheet with all eighteen devices, each with a drawing, its name and what it does](images/devices-all.webp)

| Device | What it does | If you remember |
|---|---|---|
| **HOOF** | Two kinds of dirt, a filter and a squash | CamelCrusher |
| **CERBERUS** | Distorts lows, middle and highs apart, with eight kinds of teeth and a howl | Ohmicide |
| **GULLET** | A filter that talks: it goes from one vowel to another, in time | Talk boxes |
| **LUNG** | Moves volume and filter along a curve you draw on its display | LFOTool |
| **SHRAPNEL** | Sixteen steps of stutters, rolls, tape stops and crushes. Click a step to put one there, right-click to choose which | Glitch |
| **SPASM** | Takes hold of a piece of the beat and says it again, lower, softer and darker if you like | Beat repeats |
| **RIBCAGE** | A trance gate of sixteen steps. Drag them on its display | |
| **GOAT** | One knob: louder and thicker | Sausage Fattener |
| **VISE** | Squeezes three bands from above and below | OTT |
| **ANVIL** | A compressor. It can also [listen to the kick](#who-listens-to-whom) | |
| **TRIPTYCH** | A compressor for lows, middle and highs apart | |
| **SCALPEL** | An equalizer. Drag the points on its display, scroll for how wide | |
| **WINGS** | How wide it is, with the bass kept in the middle | |
| **OUROBOROS** | Phaser, flanger and chorus | |
| **CHOIR** | A vocoder: a choir sings chords in the key of the song with the words of whatever goes through it | Robot voices |
| **SPIRE** | A reverb that climbs: what comes back comes back an octave higher, or a fifth, or an octave lower | Shimmer reverbs |
| **CATACOMB** | Reverb in eight places that don't exist, among them a well, a throat and a door that slams | |
| **RELIC** | An old record: dust, crackle, warp, hum, and a button that stops it | iZotope Vinyl |

They are our own, in the spirit of what is on the right. None of its code, sounds or pictures is in here. On SPIRE and CATACOMB, the sound **All of It, for a Bus** is for [A and B](#groups-and-sends): nothing but the room.

## Synths and plug-ins

**New Track…** in the menu **Track** has them all, and so has **New Track** on the Board.

### Into the instrument

Click **Type** in the inspector, and what the track plays with opens: the whole synth, the sampler with its samples, the drums, or the window of a plug-in. The slot at the top of a channel strip does the same, as in Logic, and so do two clicks on the picture in front of a track’s name, and **Option E**. When the pointer rests on one of them, a line says where it leads.

A right-click there has the ways around it, too: the notes, another sound, Smart Controls, the devices, or a window of its own.

### The synths

Four are ours, three of them in the spirit of those years:

- **LEVIATHAN**, the largest: waves that change their shape while a note sounds, and nearly every knob can be moved by something else. [More about it below](#leviathan).

- **BEHEMOTH**, for wobble basses: two waves that change shape, two filters, and a wobble you can draw. If you remember Massive, you know where to start.
- **BASILISK**, for growls and talking basses: four sines that twist each other, as in FM8.
- **HARPY**, for stacks of saws, hoovers and trance gates.

**Every note can wobble at its own speed.** Right-click a note in the piano roll, or choose **Wobble** under it and draw.

### LEVIATHAN

![The page of LEVIATHAN: on the left all of its sounds with a field to search them, on the right two waves, the sub, two filters, four macros, the envelopes and LFOs with their curves, a list of what moves what, and at the bottom the effects](images/leviathan.webp)

Its whole sound is on one page. A new LEVIATHAN opens it at once. Later a click on its type [in the inspector](#into-the-instrument) does, a double-click on its track, on one of its regions or on its module on the Board, and **E**. Escape leads back to where you were.

**The sounds.** They are on the left, sorted by what they are. A click puts one on while the song plays, and the arrow keys go from one to the next. The line at the bottom says what it is.

| Do this | And this happens |
|---|---|
| Click **Growl**, **Stab** or another kind | Only those are left. The row below is for the music: **DnB**, **Dubstep**, **Riddim**, **Halftime**. **All** brings back the others |
| Press **Command F** and type | It looks through the names, the kinds and what is said about each sound. Return puts on the first. This works on the tracks, too, when a LEVIATHAN is chosen |
| Click the heart beside a name | It is under **Hearts** from now on, in every song |
| **Save** | Your sound is under **Yours**, and among [your patches](#patches) |

**The instrument.** It reads from top to bottom:

- **What sounds:** the waves **A** and **B**, the sub, the noise, two filters and the drive between them. A wave is read from a table: sixteen waves, one behind the other. The bright line is the one you hear, and **Position** moves through them.
- **The four macros:** they change the sound in the ways that matter most: **Open**, **Dirt**, **Wide**, and one that is different for each sound.
- **What moves it:** three envelopes and four LFOs with their curves, and beside them a list of what moves what.
- **The effects:** Tone, Bite, Squeeze, Chorus and Room, and what goes out. The [devices](#devices) of the track come after them.

**Choosing from pictures.** Click the name of a wave, the kind of a filter, the drive or the length of an LFO, and everything there is opens as pictures. A click tries one, the arrow keys go through them, and the song plays on. A click outside puts them away. However many you have tried, one Undo brings back the first.

![Choosing a wave: all tables as small pictures, in groups like Teeth, Throats and Metal, over the page of LEVIATHAN](images/leviathan-waves.webp)

**Waves of your own.** At the end of these pictures stands **Load a Wave Table…**. It takes WAV files as Serum writes and reads them, with 2048 samples for each wave, and copies them into the folder **Waves** beside your samples. **Show the Folder of Your Waves** opens it: put in as many as you like, and a folder in it is a group of its own. A song knows them by their names. On a Mac that doesn’t have such a file the page says so, and one of ours plays instead.

**Moving a knob.** Whatever has six small dots can be dragged onto a knob: the LFOs, the envelopes, the macros, and **Vel**, **Key**, **Rnd**, **Turn** and **Rate**, which belong to the note. From then on it moves that knob, and the dot at the edge of the knob says how far. The list on the right has every connection. Drag its number for more or less, click its light to switch it off for a while, and the cross takes it away.

**Drawing a curve.** Click to set a point, drag it, double-click to take it away. The small dot between two points bends the way. Double-click the name over a curve, and the curve is as wide as the page. The strip under **LFO 1** is the bar that plays, note by note: drag a note up, and it moves faster, drag on sideways, and the next ones do the same.

| Do this | And this happens |
|---|---|
| Drag the point in a filter | Sideways the cutoff, up and down the resonance |
| Click the name of a block, **Sub** or **Tone** for example | All of it goes back to its usual places, or it stays as it is while you go through the sounds |
| **A** and **B** beside **Save** | Two versions of the sound, to compare |
| The dice | A little different, by chance |
| **Notes** | The [piano roll](#piano-roll) of the track. **P** goes there and back. On the tracks **P** opens the same notes in the lower part |
| The two arrows at the top right | The synth goes into the lower part of the window, under the tracks, and stays there from now on. **Whole Synth** brings back the page |
| The button beside them | A window of its own |

In a small window the sounds are behind the button **Sounds**, and one envelope and one LFO show at a time. Click the small name of another to see it. The strip of notes is there when **LFO 1** is large.

**Serum, Serum 2, and any other Audio Unit.** What is on this Mac works in here as well:

- **Presets** load straight from disk, with search. A new one loads in a second copy of the plug-in and takes over on the bar line, so the music never breaks.
- The plug-in's own window opens with a click on its name in the inspector, on the slot at the top of its channel strip, or from its head on the Board. Its knobs and the ones in the app follow each other. **Add a knob** puts any other control there: click it, then move that control in the plug-in.
- They hear the song's beat and tempo, so their LFOs, arps and delays are in time, too.

### Plug-in effects

Every strip of [the mixer](#the-mixer) takes up to four Audio Unit effects: the tracks, the groups, A, B, Echo, Space and the Stereo Out. They come after the strip's own devices and before its fader, in the order they stand in.

| Do this | And this happens |
|---|---|
| Click **+** under the devices of a strip and choose **A Plug-in Effect…**, or right-click a track and choose **Add an Audio Effect…** | It is there. A click on its name opens its window |
| Option-click it | It is switched off, and on again |
| Right-click it | Move it, put another one in its place, take it off |

- **Late plug-ins.** Some have to look ahead, a mastering limiter for example, and hand the sound back a little later than they got it. Everything else in the song waits for them, so a song sounds the same with such a plug-in as without, only a moment later. The note at a plug-in says how late it is. If you play live and that moment is too long, switch the plug-in off while you play.
- **One that isn't on this Mac:** it keeps its place, is shown in another color, and the song plays without it. When it is there again, it knows everything it knew.

### Patches

A patch is an instrument with everything that makes its sound: its knobs, its devices, what NERVE turns on it, its arpeggio, its fader, pan and sends. **Patches…** in the menu **Track** (**Y**) opens them beside the chosen track. There are more than sixty of ours in **Drums**, **Bass**, **Leads**, **Keys**, **Pads** and **Effects**, everything Auto Song plays, and yours. A click puts one on the track and the song plays on, so the next click tries the next one. The arrow keys do the same. When the song stands still, you hear one note of it.

- **What the track plays stays:** its notes, its regions, its color, its group and the automation of its fader, pan and sends. The automation of a knob the new instrument doesn't have goes, and the app says so.
- **The ones under Effects:** they have no instrument, only devices and a mix. Put them on a track with recordings, on a group, or on any other track.
- **Yours.** **Save as a Patch…** keeps the sound of the chosen track under a name, for this song and every other. It is under **Yours**, where **Rename** and **Delete** stand at the right of its line.
- **From another Mac.** **Show in the Finder** leads to the files, and a file from another Mac goes there. A patch of a kit or a sampler has the names of its samples in it, not the samples, and one of a plug-in needs the plug-in.
- **A new track with one:** **New Track With a Patch…** in the menu **Track**, or the card **A Patch…** in the sheet of a new track.

On a track with a plug-in for an instrument, **Y** opens the presets of that plug-in. On a LEVIATHAN track the sounds are on its own page, with a search and hearts. The patches you have saved are there, too, under **Yours**.

## The Board

Command 2 shows the same song as a patch. Every track is a module, the sound runs along the cables from left to right, and the dots are notes on their way. This is the page to perform on: the letters of the keyboard [always play here](#on-the-board).

![The Board: the strip of sections, below it the modules of the song joined by cables with two nodes over them, then the tray of effects, and at the bottom who plays when, the feel of the section, and the words that change it](images/board.webp)

| Do this | And this happens |
|---|---|
| Click a letter, A to H | That track changes pattern on the next bar. Click the lit one to let it rest |
| Drag a knob | It glides there, and with Shift it moves finely. A double-click sets it back |
| Double-click a module, or press **E** | It opens: all of its knobs, its presets, and a small piano roll. A click writes a note there, another click takes it out. A LEVIATHAN opens [its own page](#leviathan), and Escape leads back here |
| Click a section in the strip | The song jumps there on the next bar. The button **Next bar** changes when |
| **New Track** | Serum, **Chimera** (one of our modules), **More plug-ins**, or **Your audio** |
| Click a place in **Who plays when** | Another pattern there. An audio track shows where its regions are, and a click takes you to them |

### Modules

Ours are HAMMER (drums), SERPENT (bass), CLAW (leads and arps), HOLLOW (pads and chords), BREATH (air and noise), OMEN (risers and impacts), MAW (the sampler), LOOP (cuts up a loop), our [four synths](#synths-and-plug-ins), and **NERVE**, which makes no sound. It moves the knobs of the others. Drag one of its jacks onto a knob: three LFOs, a climb, random steps, a slow drift, the kick, or a follower of what sounds. For a knob of a device, right-click the knob and choose **Moved by NERVE…**.

ECHO, SPACE, GLITCH and OUT stand on the right in every song: the two effects all tracks can send to, the fills at the end of a section, and the way out.

### Sections on the Board

The panel in the middle is about the section that plays, or the one you click. At its head you say what kind it is (**Calm**, **Build**, **Drop** or **Break**), how it gives way to the next one (**Cut**, **Dip** or **Glide**), and what happens at its end. Below are eight lines for how it feels: energy, density, brightness and the rest. Drag either end of one for how it starts and ends, or the middle for both.

The words on the right change the section at once: **Hotter**, **Darker**, **Busier**, **Longer**, **Mutate**. Hold Shift, and it is the whole song. **As built** puts it back. Or type what you want: `darker and busier`, `tempo 170`, `key of g minor`, `jump to roar`, `loop bars 5 to 8`, `add serum 2`. While [Endless](#endless) is on, words like `darker` and `skip` are about what comes next, and `darker here` is still about the section.

Below them are the ten effects to hold (**Stutter** to **Rewind**) and eight **Hits**: a riser, a snare roll, a crash backwards, an impact, a sub drop, a fall, a laser and a horn. A hit waits for its place in the bar.

### Nodes

The tray **Effects** has sixteen nodes. Drag one onto the board. Every module its ring touches goes through it, the nearer the more.

| Node | What it does | Its own knob |
|---|---|---|
| **Frost**, **Thin** | Takes the top away, or the bottom | Ring |
| **Heat** | Drives it until it glows | Color |
| **Dust** | Grinds it down into coarse steps | Grain |
| **Static** | Noise that follows the sound | Pitch |
| **Tape** | A worn cassette: the speed wanders, the top is gone, it hisses | Wear |
| **Fog**, **Ripple** | Sends it into the reverb, or into the echo | Drown |
| **Strobe** | Chops it, in time | Rate |
| **Pump** | Ducks on every beat and comes back | Length |
| **Void** | Swallows it | Depth |
| **Warp** | Sweeps a comb through it | Speed |
| **Spin** | Goes round between the speakers | Speed |
| **Screw** | Lower and heavier, as if slowed down, but still in time | Depth |
| **Half** | Half speed: every stretch plays its first half, twice as slowly | Span |
| **Roll** | The last two beats before the bar line repeat, faster and faster | Every |

- **Drag its ring,** or scroll over it, to reach further.
- **Give it a journey.** Orbit, sway, a figure of eight or wandering, once every so many bars. Or hold Option and drag it the way it should go: it repeats that, in time. At the same place in the song a node is always at the same place on the Board, so a bounce sounds the way you heard it.
- **Pulse** makes it breathe with the kick.
- Put one on OUT and it works on the whole mix. On SPACE or ECHO it changes only the reverb or the echo.
- **Screw** and **Tape** smear the timing a little: keep them off what has to hit exactly.
- The switch in the tray turns all of them off, and **Clear** takes them away.

## Visuals

Command 3. All of them are drawn from what the engine says it is doing, so they land when the music does.

![The Visuals page: on the left a list of small pictures, in the middle the visual Ossuary, a dark corridor with a giant chrome hornet, on the right the panel with three effects](images/visuals.webp)

| | Key | What it shows |
|---|---|---|
| **Altar** | 1 | The horned skull between two speakers. Its eyes are the kick and the snare, its jaw is the bass, its needle how loud the mix is. In Red Chrome a valve for every track stands in the fire, alight as it sounds: click one to mute it, Option-click to hear it alone |
| **Deck** | 0 | The song as a [record](#the-deck) you can take hold of |
| **Legion** | L | All the heads of the Remix page in a ring that is one bar long, and in the middle the one that rules the song. Each opens its mouth as wide as its moment of the bar is loud. In a song that came apart, click one, and the song slowly turns into its remix |
| **Core** | 2 | The mark of the app in liquid metal: drums on top, bass on the left, music on the right |
| **Canyon** | 3 | The last bars as a landscape you fly through. The lows are its walls |
| **Gate** | 4 | Three walls for drums, bass and music, with every beat a ring |
| **Swarm** | 5 | Forty thousand sparks that take another shape in every section |
| **Broadcast** | - | The skull on an old tube, in dots. The bass moves its jaw, and the snare tears the picture |
| **Throat** | = | You are being swallowed. Every beat is a ring of teeth that closes behind you |
| **Stack** | S | A sound system. The lows run outward through it, and dust falls on the kick |
| **Gauges** | U | A wall of gauges, one for every pitch, round one for all of them |
| **Tubes** | T | What every pitch did climbs up its tube, the lows in the middle |
| **Tape** | W | The last bars behind scratched glass: the lows, the middle and the highs |
| **Ossuary** | O | A corridor with a head in every niche. A beat takes you one further |
| **Threads** | H | Threads between two rods. What is heard runs along them, from the lows in the middle outward |
| **Prism** | P | Cut glass in a ring of thin lamps, one for every pitch. In every section it is cut another way |
| **Forest** | D | Thin lamps on a wet floor, one for every pitch, as far as the fog lets you look |
| **Orrery** | 6 | The whole song as a dial, a ring for every track. Click it to go there |
| **Phase** | 7 | Left against right |
| **Memory** | 8 | Every pitch of the last bars |
| **X-ray** | 9 | What every track is made of, and which two fight for the same place down low |

Click one in the list, press its key, or go through them with ← and →. **F** fills the screen, and brings the page back.

The panel on the right has six pages, and what you set there is kept with the song and goes along into its remixes. The Altar and the Deck are made of real parts, and Orrery, Phase, Memory and X-ray are there to be read. Those six go without effects, glasses and a second visual: what you have set waits for the next one. Words and a picture of your own lie on all of them.

### Effects

**Add an Effect** puts one of fourteen into the row, up to six: trails, a kaleidoscope, a glitch, a datamosh, halftone, a tunnel and more. The slider is how much of it. The word on the right of a card is what drives it: always, or only the kick, the snare, the bass, a build, a drop. Drag the cards into another order. Each takes what the one before it made, so trails of a kaleidoscope are not a kaleidoscope of trails.

Six more are there for as long as you hold them: the keys **Z**, **X**, **C**, **V**, **B** and **M**, or the buttons below the row.

**No Flashing** keeps the strobe off, and lets a hit swell instead of jump. Switch it on when you don't know who will be looking. It belongs to the app, not to the song, and stays on until you switch it off. Without it the picture is held to about three flashes a second. We counted that with a program of our own, not with a certified test, so be careful if flashing light can harm you or somebody who is watching.

### The other pages

- **Mix.** A second visual, mixed into the first. Option-click one in the list does the same.
- **Words.** One after the other, each on its beat: the title of the song, or what you type.
- **Image.** Drop a picture, a logo or a film of your own on the page. It lies over the visual, or the visual shows only inside it. Drag it about, and scroll to make it larger. A film follows the song: it stops and jumps with it, and can last exactly so many bars. It has no sound. The app keeps a copy, so you can delete yours.
- **Color.** The color of everything that is alight, on this page and, in Red Chrome, in the [devices](#devices). **Each Section** brings another one with every section.
- **Feed.** Who is the drums, the bass, the music and the air to the pictures. Give any of the four a track of its own, or a part of the mix. **Reaction** is how strongly they answer. Audio tracks count as well: the app listens for their kicks, snares and hats.

### Who changes them

**A**, or **Auto**, takes another visual for every section. The arrow beside it knows more:

- **Director: Visuals** cuts by what the song does: slow in the breaks, every four bars in the drops, and dark for a beat before a drop falls. **Director: Visuals and Effects** brings effects as well. Yours come back when it is off.
- **Another Cut** (**N**) if you don't like this one. A cut looks the same each time you play the song.
- **Keep This One in This Window**, on a second screen for example, while the others change.

**Glass** is what the picture is seen through: an old screen, a mirror, melting wax, dots, ghosts, or glass that breaks with the snare. ↑ and ↓ go through them.

**Pop Out** (Option Command P, from any page) puts the visual in a small window that stays on top of the others, to watch while you work. Drag it by its picture. Its lock lets it go under other windows, and a double-click fills the screen. Up to three can be open, each with a visual of its own. With Option, the button opens a whole window instead, for a projector.

### The Deck

One turn of the record is one bar. The blade under it has a tooth for every sixteenth, and the arm stands where the song is.

| Do this | And this happens |
|---|---|
| Take hold of the record and move it | The whole mix goes back and forth under the needle, as fast as your hand. Let go, and it is back in time on the next beat |
| Click the groove, or set the arm down | The song goes there. Beside the record, the arm stops it |
| The button at the top left, or **Shift R** anywhere | **Rewind**: the mix is pulled back like a record, and on a bar line the drop starts again |
| Hold one of the ten keys | The [effects to hold](#sections-on-the-board) of the Board |
| The slot beside the arm | The tempo, eight per cent up or down. A double-click puts it back |

What you do by hand isn't written into the song. Only a [recording of the output](#bounce) has it.

## Bounce

**Command B** opens the Bounce sheet. It works many times faster than the song plays, and the music goes on meanwhile.

![The Bounce sheet: what to bounce, which files, what happens at the end, the loudness, the format with its quality, tags and cover, and where it goes](images/bounce.webp)

- **What**: the cycle, a section, the whole song, [its way](#what-happens-next), or the chosen regions.
- **Files**: the mix, every track, both, or a folder [for another DAW](#for-logic-ableton-live-and-others).
- **At the end**: **It rings out** waits until the echoes are gone, and **It stops** cuts on the bar. **It loops** lays what still sounds at the end over the beginning, so the file goes round without a seam. It also says where it loops, its tempo and its beats, for programs that read that.
- **Loudness**: as it is, or as loud [as you say](#how-loud-the-file-is).
- **Format**: **WAV** for whatever is worked on further. **FLAC** and **Apple Lossless** are the same sound to the last bit in less space. **M4A** is small, for phones and for sending around. macOS has no encoder for MP3, so there is none here either: M4A plays nearly everywhere an MP3 does.
- **Quality**: 24 or 16 bits, or 32-bit float in a WAV, which never cuts anything off. 44.1, 48 or 96 kHz: the sound is made at 48, and the other two are worked out from it. An M4A has 256 or 320 kbit/s instead of bits.
- **Tags**: the title, the artist, the tempo and the key go into the file, where players and DJ programs look for them. You type the artist once, and it stays for every song. A WAV has no tags unless you ask for them, the others do.
- **Cover**: **From the Visuals** is a picture of the visual that is on, as it looks where the playhead stands. **A Picture…** is one of your own. It goes into the file and lies nowhere else. For one to upload by itself, make a [cover](#film).
- **Goes to**: `Music/Chimera DAW`, and into your samples as well if you tick that. For regions you choose one of the two.

**Control B** bounces the chosen regions in place: loops, devices and nodes and all, they become one piece of audio on a track of its own, and the old ones go silent and stay, so you can go back to them. It sounds as it did before, also in a section with [a tempo of its own](#the-pace-of-a-part). If the tempo changes along the way, the new region keeps the speed it was bounced at: its **Flex & Follow** is **Off**. **Bounce to Samples as a Loop**, in a region's menu, puts it in your samples instead.

**Shift Command B** records the output as it plays, with everything you do to it. A click on the red clock at the top ends the recording. **Record Every Track to Its Own File**, in the menu of the red button, does the same track by track. What you didn't think of recording is still there for two minutes: [Keep That](#keep-that).

### How loud the file is

| | |
|---|---|
| **As it is** | What you hear. Nothing is changed |
| **Streaming** | -14 LUFS, what the streaming services play everything at. A mix that is louder is turned down and is otherwise the same |
| **Club** | -8 LUFS, as loud as the records a DJ plays |
| **Loud** | -6 LUFS, as loud as the loudest drum and bass. The drums lose some of their punch for it |

A mix that has to become louder is turned up, and a limiter that looks ahead takes off what would go over -1 dB, also between the samples. If a mix can't get that loud without breaking up, it goes as far as it can. When the file is written the app says what it did, and **Numbers** in the same message shows the loudness, the true peak and the range of every file. **How Loud the Last Bounce Is…** in the menu **File** brings them back later. Tracks that are bounced on their own always stay as they are, because they have to add up to the mix.

### For Logic, Ableton Live and others

**Export for Another DAW** in the menu **File**, or **For another DAW** in the Bounce sheet, makes a folder with everything it takes to go on somewhere else:

- **Every track as a WAV file,** 24-bit, from bar 1 on and all equally long. Lay them all at bar 1 and they play together. They are numbered in the order of your tracks, and behind them comes what the echo, the reverb and the busses give back.
- **A MIDI file,** with the tempo, the key, the sections and your [markers](#markers), and the notes under the same names as the files.
- **How to Open It:** a page that says it step by step, for Logic and for others, with a list of the sections, the markers and the files.
- **Extras:** the mix as it sounds here, to compare with, and a file for every group with its effects.

If a track goes over 0 dB, all of them are written a little quieter by the same amount, so nothing is cut off and the balance stays. The page says by how much. What is muted or switched off is left out, and the page says which tracks those are. A solo leaves nobody out, neither of a track nor of [one of the five parts](#the-five-parts): it is only for listening.

With **Every track** alone, a group is a file of its own, with everything in it that its tracks play. So bring in either the group or its tracks somewhere else: with both you hear them twice. The same goes for a folder of such files on the [Stems](#stems) page.

### What it says before it writes

**Bounce…** and **Film…** look through the song before they write anything, and their sheet says what in it would be silent. What is written without a sheet, like **Export for Another DAW**, **Bounce in Place** and **Write the Song** for Blender, opens one only if something is wrong:

- Sounds that are missing or can't be read, with the tracks that play them, and **Find It…** beside it. The button is called **Bounce Anyway** then. A drum that has lost its sound plays the one that is built in, and the line says that, too.
- Nothing to hear at all, and why: every track muted, a group muted, a solo that was forgotten, a fader all the way down, or nothing to play in that part of the song.
- The app's own sounds, while they are still being made.
- A track whose plug-in isn't on this Mac, or all of them if the app was opened without plug-ins. **Load Them** does that then.
- Chosen regions that lie past the end of their section. Nobody hears them until the section is longer, so there is no file of them.
- If only some tracks are muted, not on solo or turned down, that may be just what you want. One calm line in the sheet of **Bounce…** or **Film…** says which.

What it says changes while the sheet is open: unmute a track, or find the sound, and the line is gone. For **Its way** it looks through every section on the way.

## Film

**Option Command F**, or **Film…** on the Visuals page, makes a video of the visuals with the song under it. The app draws every picture once more behind the scenes, so nothing stutters, however busy the Mac is. The music goes on meanwhile.

![The Film sheet: four kinds to begin with, then the visual, the shape, the length, the size, the sound and the format](images/film.webp)

| | What you get |
|---|---|
| **Clip** | Tall, for a phone: eight bars from where the playhead is, with their sound |
| **Canvas** | Tall and silent, for the moving picture that some players show behind a song: as many bars as go into eight seconds, round and round without a seam |
| **Cover** | One square picture, 3000 by 3000, of the moment where the playhead is. **Stop Here** stops the music for it |
| **Whole Song** | Wide, from the first bar until the last echo is gone |

Choose one, and change what you like about it: the visual, the shape, the length, the size (up to 4K, with 30 or 60 pictures a second) and the format. H.264 plays everywhere. HEVC is a third smaller, but not every old device plays it. **Director's Cut** takes another shot for every phrase. What you have set on the Visuals page is in it, **No Flashing** too.

**Hide** the sheet and go on working. The number at the top of the window shows how far it is, and a click on it brings the sheet back. **Stop** ends it, and nothing is left of it. What you change on the song meanwhile isn't in it.

- **How long it takes.** Most visuals need half the time they play, or less, at 1080p. The Altar, the Deck and the others with metal take two or three times as long as those, and 4K four times as long as 1080p.
- **Where it goes.** Films go to `Music/Chimera DAW`, named after what is in them. Nothing is ever written over.
- **One at a time.** One film or bounce is made at once, and 5 GB of the disk always stay free.
- **If something in it would be silent,** the sheet [says so before it begins](#what-it-says-before-it-writes).

## Saving

The song saves itself every twenty seconds while you work, and Command S keeps it in a file of its own. A song is called what its file is called. If you type another name at the top, it keeps that one, until you give the file a new name. When a new song takes the place of one you haven't saved, a copy goes to `Music/Chimera DAW/Kept songs`.

If the last song can't be read when the app starts, it opens as it was the time before, and the damaged file is kept.

A song file holds everything but the sounds themselves: it knows which of your samples it plays, and those stay in the app's own folder on this Mac. Opened where one of them is missing, the song says so and [looks for it](#a-sound-that-is-missing). So bounce what you want to give to somebody.

How a song looks is in its file. A picture or a film of your own isn't: the song only knows which one it was, and the copy stays on this Mac.

- **From a newer version:** the song opens here, too. What this version doesn't know stays in it, and is there again when you go back to the newer one. A track of a new kind has its row and is silent. You can move, rename, copy and delete it.
- **To an older version:** 0.15 opens a song of this version and plays it as it is. 0.14 plays it with **BEHEMOTH** in the place of **LEVIATHAN**, and the drums that are built in instead of the live ones. When the song comes back here, both are as they were. 0.13 opens it, too. But once it is saved there, its markers, takes, regions of notes, patches, colors and frozen tracks are gone, and all plug-ins behind the first. So save it there under another name.

### Earlier versions

The app keeps the song as it was, without being asked: each time you open it, after every ten minutes of work, before a remix or an Auto Song takes the place of something you did by hand, and when you save. **Earlier Versions…** in the menu **File** shows them, each with the time and a small picture of the arrangement.

- **Open as a Copy** opens one as a song of its own, with the day in its name. The song you have open is kept as it is.
- **Go Back to This** makes the open song what it was then. How it is now becomes a version first, and one Undo brings it back.

As versions grow old they are thinned out: all of the last day stay, then one an hour for a week, one a day for a month, and one a week before that. All songs together never take more than 200 MB. When they would, the oldest go first. Your own song files are never touched. Versions belong to this Mac: a song file you give to somebody doesn't carry them along.

## Sleep

While the music plays, or something is being made, the Mac doesn't go to sleep by itself. While a visual fills the screen, the screen stays on, too.

Ten minutes after the music has stopped and you last touched the app, it lets go of the speakers, and the Mac may sleep. Headphones that switch between devices are free then as well. Press Play or a key, and the sound is back at once.

## ChimeraMX and Blender

**Blender…** on the Visuals page, or **ChimeraMX and Blender…** in the menu **File**, lets the song move pictures in ChimeraMX, or in any Blender scene. How it works is in [blender/README.md](../blender/README.md).

## If something is wrong

- **No sound.** The volume at the top right is the app's own. If a track is muted, or another one is soloed, the app says so when you play it.
- **Nothing is recorded, and macOS has said no.** The app says so and has a button that opens the right page of the System Settings: Privacy & Security, Microphone. Switch Chimera DAW on there and press the red **R** again.
- **A track is silent and says nothing.** Look at its **M**: the group it is in, or [its part of the song](#the-five-parts), may be muted. If it is dim, it is switched off: click its power button in the mixer.
- **A sound is missing.** See [A sound that is missing](#a-sound-that-is-missing).
- **Everything sounds thin, or like a telephone.** A [listening check](#hearing-the-mix-another-way) is on. Its name is at the top of the window, and a click on it brings the mix back.
- **Endless doesn't go on.** Its panel says why, beside the word **Endless**: the song is stopped or held, a cycle is on, something records, the app is still making its sounds, the disk is full, or a folder it watches is gone.
- **It opened without plug-ins.** The last time, it closed while a plug-in was loading, so it left them out to be safe. The message has a button to load them.
- **It draws slowly.** Switch **Red Chrome** off: the clean look is easier on the Mac. The music is never affected, it has threads of its own.
- **I pressed a remix, and it takes a while to come.** Right after the very first start the app is still making its own sounds, and our band plays on those. The remix comes by itself as soon as they are there. That takes a few seconds, or longer on a slower Mac, and only once.
- **It says some of its own sounds are missing.** The message has a button that makes them again.
- **It says that a list was damaged.** One of the app's own files couldn't be read, after a power cut or a full disk for example. What can still be read of it is taken over, the file itself is kept beside it as *unreadable*, and the message says which one it is. Your songs and sounds are never touched by that.
- **It says that another copy is open.** Both use the same samples, settings and crate, and each writes over what the other has set there. Close one of them. A song that isn't saved in it goes to the kept songs.
- **A song I brought in is not on the beat, or has twice as many bars as it should.** Correct the tempo or the first bar [in the Stems part](#stems). A remix is made again from there.
- **Some of a remix's stems are missing.** They are files in your samples, under Stems. If you deleted them there, drop the song on the Remix page again.
- **It says that a record has lost its sounds.** The stems it was made of are no longer among your samples, so nobody would hear it, and the crate passes over it when it mixes by itself. Put the files back under Stems, and the record plays again. If no other record can be heard, it says that, too.
- **It says the net isn't on this Mac yet.** See [One file into stems](#one-file-into-stems).
- **The notes it made of a sound are wrong.** Say what it is yourself, under **It is**. A chord, a whole song or a noise has no single note it could follow.
- **A knob of my controller does nothing.** Press Option Shift K and turn it. The line at the bottom says whether it is learned, and above the list stands whether the controller is connected. If the sign says where to turn it, it waits until it meets the value.
- **I went too far.** Undo goes back sixty steps, [Undo History](#undo) goes to any of them, and yesterday is in the [earlier versions](#earlier-versions).
- **The effects or the glasses don't show.** Six of [the visuals](#visuals) go without them.
- **My picture is gone from a song.** The copy was deleted from the app's own folder. Drop the file on the Visuals page again.
- **There is no film.** The sheet says why: too little room on the disk, a folder that can't be written to, or a picture that couldn't be drawn. For the last, try it without effects, or in 1080p.
- **The Mac says that memory runs short.** The app lets go of every sound that isn't playing as soon as macOS asks for it, and reads it from the disk again when it is needed. More of a help is to close what you don't use: every open song in another program, every tab.
- **The window goes blank for a moment.** The system stopped the page, perhaps because memory was short. It starts again by itself within a second, and the music doesn't notice.

## All keys

**?** at the top right shows them in the app, too, a page for each thing you do. It opens at the one you are on, and the arrows turn the pages. [Find anything](#find-anything) has the key beside every command. What every Mac app has, like Command Q, isn't in here.

### Everywhere

| Key | What it does |
|---|---|
| Space | Play or stop |
| Return | To the beginning |
| Enter, 0, * on a number pad | Play, stop, record |
| `,`, `.` | A bar back, a bar on |
| C | The cycle, on or off |
| R | Record what you play, or sing into a track with a red **R** |
| Control Option Command R | Keep what you just played |
| Shift Command R | Keep That: the last bars you heard, as sound |
| K | The metronome |
| Shift K | The count-in before a recording, on or off |
| Shift T | Tap the tempo |
| Shift D, Shift R | To the drop, the drop again from its beginning |
| Shift W, Shift N | What happens next, go on |
| Shift L | Launch on the phrase |
| Option G | Shape it like a song |
| Shift A | Write automation |
| Shift E | Endless |
| Shift V | [A voice from words](#a-voice-from-words) |
| V | To the reference, and back to your mix |
| Y | Patches, or the presets of a plug-in |
| Option ' | A new marker at the playhead |
| `Option Command ,`, `Option Command .` | To the marker before, to the next one |
| Command Z, Shift Command Z, Option Z | Undo, redo, the list of all steps |
| Shift Command P | Find anything |
| Command 1 to 5 | Tracks, Board, Visuals, Remix, DJ |
| Command 6 | Stage View, and back |
| Option Command 1 to 8 | Tracks, Board, mixer, Visuals, devices, Remix, DJ, the stage in a window of its own |
| Option Command P | The visual in a small window |
| Command K | Musical Typing |
| Command L, Option Shift K | Learn what is under the pointer from a controller, the list of all that is learned |
| Control Command R, Control Shift Command R, Control Command F | Red Chrome, red on the drop, the whole screen |
| ?, Option K, Command / | The list of keys |
| Command ? | This manual |
| `Command ,` | Settings |
| Command N, Command O, Command S, Shift Command S | A new song, open, save, save as |
| Command I | Add samples |
| Option Command I, Option Command E | A MIDI file in, the chosen patterns out as one |
| Shift Command I | Bring in a song or its stems |
| Shift Command O | Take a song apart for a remix |
| Shift Command K | Put the song into the crate |
| Command B, Control B | Bounce, bounce the chosen regions in place |
| Shift Command B | Record the output |
| Option Command F | Film |
| Control F | Freeze the chosen tracks, or wake them |
| Option C | A color and an icon for the track |
| Control H, Control Shift H | Hide the track, show all hidden ones |
| Option Command G | [A new group](#groups-and-sends): choose its tracks from a list |
| Shift Command D, Shift Command U | Group the chosen tracks, take the group apart |

A few of them do something else where a page needs the key itself. On the Board the row that begins with **A** plays notes, with Shift too, so **K**, **Shift A**, **Shift D** and **Shift L** do nothing else there; the same is so on every page while [Musical Typing](#musical-typing) is on. On the Visuals page **C** and **V** are effects. On the DJ page the Return key mixes in the next record, and while the stem pads are open, **R** records what they play. The menu bar has all of them on every page.

### On the Tracks page

| Key | What it does |
|---|---|
| I, B, X, D, G, Shift S | Inspector, Smart Controls, mixer, devices, Auto Song, Stems |
| E, P, W | The editors |
| O, F | The samples |
| Option E | [The instrument](#into-the-instrument) of the chosen track |
| A | Automation |
| Shift G | Another song from Auto Song |
| ←, →, ↑, ↓ | The region or the track beside it |
| M, S | Mute the track, solo it |
| Control R, Control I | Open the input of the track, hear it through the track |
| Control U | Flatten its takes into one sound |
| Option Command N, Option Command A, Option Command S | A new track, a new audio track, a new instrument |
| Command D, Command Delete, Shift Return | Duplicate, delete, rename the track |
| Command X, Command C, Command V, Command A | Cut, copy, paste, choose everything |
| Shift F, Control Shift F | Chooses everything from the first chosen region on, or from the playhead if nothing is chosen. The same on this track only |
| Delete | Takes away what is chosen |
| Command T, H | Split at the playhead, at every hit |
| Command J, J | Join |
| Shift X | Two regions cross over where they touch, or no longer |
| Command R | Repeat |
| L, Control L | Loop on or off |
| Control M, Control Shift R | Mute the region, turn it round |
| Shift Command L | Locks what is chosen, or unlocks it |
| Option N | A name for the region |
| Q | Regions go in time, in key and level with the rest |
| U, Command U | The cycle goes round what is chosen |
| Option Command ' | A marker at the start of every chosen region, with its name |
| Command [, Command ] | The region begins or ends at the playhead |
| `;` | Moves what is chosen to the playhead. While it plays, onto the grid |
| Option ←, Option →, Control Option ←, Control Option → | Move by the grid |
| Option Command ←, Option Command → | Move by a tenth of the grid |
| Control Shift ←, Control Shift → | Move by a thousandth of a second |
| Option Shift ←, Option Shift → | Shorter, longer |
| Option ↑, Option ↓ | A semitone up or down |
| Option Shift ↑, Option Shift ↓ | An octave up or down |
| Command ←, Command → | More of the song, or less |
| Command ↑, Command ↓ | Flatter tracks, taller tracks |
| Z | Shows what is chosen, or everything |
| `` ` `` | The view follows the playhead, or not |
| Command G | The grid, on or off |
| T | The tools |
| Escape | Lets go |
| Command F | A sound for the chosen LEVIATHAN |

### In the editors

Once you have clicked in the piano roll, the step sequencer or the sampler, the keys are about what is in there. What isn't in this table does the same as on the tracks.

| Key | What it does |
|---|---|
| Command X, Command C, Command V, Command A, Command R, Delete | The same as on the tracks, with notes or hits |
| Shift I | Chooses what wasn't chosen |
| Q | Quantize |
| `Shift \` | Every note lasts until the next one |
| Control Shift R | Back to front |
| Option ↑, Option ↓ | A step of the scale up or down. A hit goes to the drum beside it |
| Option Shift ↑, Option Shift ↓ | An octave up or down |
| Option ←, Option → | Move by the grid |
| Control Shift ←, Control Shift → | Move by a hair |
| Option Shift ←, Option Shift → | Shorter, longer |
| ←, →, Shift ←, Shift → | The note before, the next one. With Shift they are chosen as well |
| ↑, ↓ | The drum or the pad beside it, and so do ← and → |
| Command ←, Command →, Command ↑, Command ↓, Z, `` ` ``, T, Escape | Zoom, follow, tools and letting go, as on the tracks |

### On the Board

| Key | What it does |
|---|---|
| A, S, D, F, G, H, J, K, L, `;`, `'` | Notes of the chosen track, always in key. On drums and samplers, A to K are the eight pads. With Shift, harder |
| Z, X | An octave down, an octave up |
| 1 to 9, 0 | The ten effects, for as long as you hold them |
| Shift 1 to 8 | The eight hits |
| Tab, Shift Tab | The next track, the one before |
| E | Opens the module, or closes it |
| [, ] | The preset before, the next one, of a plug-in |
| / | Into the box for words |
| Delete | Takes the chosen node away |
| Escape | Lets go |

### On the page of LEVIATHAN

| Key | What it does |
|---|---|
| Command F | Into the field over the sounds |
| ↓, ↑, ], [ | The next sound, the one before |
| M, S | Mute the track, solo it |
| P | Its notes, and back to its sound |
| E, W | Back to the tracks, or to the Board if you came from there |
| Escape | Closes what lies on top, then back |

### Musical Typing

Command K makes the letters play on every other page, too, as they do on the Board. They go by the place of a key and not by its letter: from the key beside Caps Lock to the one before Return, on every keyboard. What stands on the keys in the panel is what is printed on yours. **C** and **V** play softer and harder then, and **Sounds** in the small panel holds each key back until the next beat of a grid. The other letters of the upper row do nothing then.

### On the Remix page

| Key | What it does |
|---|---|
| Numbers | [The twenty-one remixes](#the-twenty-one-keys) |
| D | Another take |
| P | The [stem pads](#stem-pads) |
| ←, →, ↑, ↓, Return | From pad to pad, and press it |
| H | Keep the song's own hats, with our kick and snare under them |
| T | Two throats: the voice and what has possessed it take turns |
| R | Record what the pads play |
| Escape | Lets go of every pad |

Hold the key of one remix and press the key of another, and the second one [takes over at the second drop](#two-recipes-in-one-song).

### On the DJ page

| Key | What it does |
|---|---|
| Return | Mix in the next record |
| A | Auto-mix |
| ←, → | The record before, the next one |
| 1 to 8, Shift 1 to 8 | The pads of the deck that plays, those of the other one |
| Tab, Shift Tab | Their next page |
| L | A loop of four beats |
| [, ] | Half the loop, double the loop |
| Option ←, Option → | Four beats back, four beats on |
| B | Hold to build |
| Option 1 to 8, Option Shift 1 to 8 | The eight sounds over the mix, on the next beat or at once |
| Escape | Closes the shelf |

### On the Visuals page

| Key | What it does |
|---|---|
| Numbers and letters | [The visuals](#visuals) |
| ←, → | The visual before, the next one |
| ↑, ↓ | The next glass, the one before |
| A, N | Another visual for every section, another cut |
| E | The effects |
| Z, X, C, V, B, M | [Six effects](#effects), for as long as you hold them |
| F, Escape | The whole screen, and back |

### On the stage

| Key | What it does |
|---|---|
| F | Fills the screen |
| Escape | Out of the full screen, and back to where you were |
