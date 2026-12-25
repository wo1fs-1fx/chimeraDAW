// LEVIATHAN's sounds and BRONTES' kits, as text.
// All that such a sound has beside its place in a track stands in one line that a person can read and type: "levi1 A='Rake' cutoff=1020 f.on=1 l1>body*.65". The song, Undo, the patches, the clipboard and the tests keep and compare this line and nothing else. Here is the list of its words, the one that reads it, the one that writes it, and what the audio thread is handed instead of text.
// The words are for ever. A later version may bring new ones, but none changes its meaning, its range or its usual place: sounds that people have made would change under them. What this version doesn't understand it keeps and writes back, so a sound comes through an older version unharmed.
// This file knows neither the app nor an instrument. The page has a reader of its own in web/js/levitext.js; it gets its lists out of lists() at the end of this file, so there is one list and not two, and tests/deep.mjs feeds the same lines to both.
#pragma once
#include <climits>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>
#include <xlocale.h>
namespace ch::levi {

// ================================================================ the list
enum Law : uint8_t { LIN, LOG, SQ };                                   // how the way of a knob becomes its value: evenly; in octaves; value = hi * u * u, for things that need their finest steps near nothing
enum Move : uint8_t { VOICE, SHARED, NOTE, TURN, KIND, FIXED };        // may a row of the matrix move it: in every voice at every control point; behind the voices, where the newest voice counts; when a note begins; from one length to the next; not by a row, and another one means the sounding note is struck again; not by a row
struct Value {
  const char *key, *label; char kind; float def, lo, hi; const char *unit; Law law; Move move;          // kind as in Spec: f a number, i a whole one, e a choice, b a switch. unit: of a choice the list "A|B|C", or "length" (the fifteen), or "length+" (those, and With LFO 1)
  char says;                                                           // how the page writes it when the number itself would say nothing. l: a level, 1.6 u * u, in dB. q: u * u, in dB. g: 1.5 u * u seconds. o: as it is, but the lowest place means off
  int m1; float a1; int m2; float a2;                                  // the song's macros that move it, as in Spec
  const char *tip;
};
enum Id : uint8_t {          // 0 to 5 are the six values every track has
  M1 = 6, M2, M3, M4, POSA, WARPA, LEVELA, TUNEA, POSB, WARPB, LEVELB, TUNEB,
  SUB, NOISE, BODY, WIDTH, CUTOFF, RESO, CUTOFF2, RESO2, DRIVE, RATE, WOBBLE, ATTACK,
  DECAY, SUSTAIN, RELEASE, GLIDE, ONE, OCTAVE, PITCH, SQUEEZE, CHORUS, ROOM,          // up to here the 34 knobs
  A_ON, A_COPIES, A_DETUNE, A_BLEND, A_WIDE, A_SPREAD, A_PHASE, A_RANDOM, A_PAN, A_STARTS, A_WARP, A_KEYS,
  B_ON, B_COPIES, B_DETUNE, B_BLEND, B_WIDE, B_SPREAD, B_PHASE, B_RANDOM, B_PAN, B_STARTS, B_WARP, B_KEYS,
  S_WARM, S_OCT, S_WAY, S_STARTS, S_BEND, N_KIND, N_TILT, N_WIDE, N_ONCE, N_KEYS, N_FROM, N_TUNE,
  F_ON, F_KIND, F_SHAPE, F_KEYS, F_MIX, F_A, F_B, F_N, G_ON, G_KIND, G_SHAPE, G_KEYS, G_MIX, G_ONE, G_A, G_B, G_N,
  D_KIND, D_PLACE, D_MIX, E1_DELAY, E1_HOLD, E1_BA, E1_BD, E1_BR, E1_BEATS,
  E2_DELAY, E2_ATTACK, E2_HOLD, E2_DECAY, E2_SUSTAIN, E2_RELEASE, E2_BA, E2_BD, E2_BR, E2_BEATS,
  E3_DELAY, E3_ATTACK, E3_HOLD, E3_DECAY, E3_SUSTAIN, E3_RELEASE, E3_BA, E3_BD, E3_BR, E3_BEATS,
  L1_MODE, L1_START, L1_SMOOTH, L1_RISE, L1_HZ, L2_RATE, L2_REACH, L2_MODE, L2_START, L2_SMOOTH, L2_RISE, L2_HZ,
  L3_RATE, L3_REACH, L3_MODE, L3_START, L3_SMOOTH, L3_RISE, L3_HZ, L4_RATE, L4_REACH, L4_MODE, L4_START, L4_SMOOTH, L4_RISE, L4_HZ,
  V_MOST, V_TOUCH, V_AGAIN, V_BEND, V_SOFT, V_SLIDE, X1_ON, X1_LOW, X1_MID, X1_HIGH, X1_AT, X1_Q,
  X2_ON, X2_KIND, X2_GAIN, X2_TONE, X2_MIX, X3_ON, X3_LOW, X3_HIGH, X3_SPEED, X4_ON, X4_DEPTH, X4_SPEED, X4_FROM,
  X5_ON, X5_SIZE, X5_LENGTH, X5_DULL, X5_SHUT, O_LOW, O_FROM, O_BODY, O_WIDE, O_UNDER, O_GAIN,
  IDS };
inline constexpr int KNOBS = 34, DEEP0 = A_ON, DEEPS = IDS - DEEP0, ROWS = 32, POINTS = 32, MACRO_LETTERS = 16, DRUM_LETTERS = 32;
static_assert(DEEP0 == 6 + KNOBS && IDS < 255);
// the choices, in the order of their lists
enum { WP_BEND, WP_MIRROR, WP_SYNC, WP_FORMANT, WP_STEPS, WP_FM, WP_RING, WP_ITSELF };
enum { FT_LOW12, FT_LOW24, FT_HIGH12, FT_HIGH24, FT_BAND, FT_BAND24, FT_HUMP, FT_NOTCHES, FT_COMB, FT_HOLLOW, FT_VOWEL, FT_PHASER, FT_LADDER, FILTERS };
enum { DR_SOFT, DR_HARD, DR_FOLD, DR_LOPSIDED };
enum { PL_BEFORE1, PL_BETWEEN, PL_AFTER2 };
enum { LM_NOTE, LM_ONCE, LM_RUNS };                                    // an LFO begins with each note, runs once in it, or runs on with the song
inline constexpr Value VALUE[IDS - 6] = {                              // id - 6
  {"m1", "Macro 1", 'f', 0.f, 0.f, 1.f, "%", LIN, FIXED, ' ', 2, 0.2f, 0, 0.1f, "Opens the sound. Its name and what it moves come with the patch"},
  {"m2", "Macro 2", 'f', 0.f, 0.f, 1.f, "%", LIN, FIXED, ' ', 6, 0.25f, 4, 0.1f, "Turns the character of the sound. Its name and what it moves come with the patch"},
  {"m3", "Macro 3", 'f', 0.f, 0.f, 1.f, "%", LIN, FIXED, ' ', 5, 0.25f, -1, 0.f, "Dirt: more drive, as the patch has it"},
  {"m4", "Macro 4", 'f', 0.f, 0.f, 1.f, "%", LIN, FIXED, ' ', 3, 0.2f, -1, 0.f, "Width and room, as the patch has it"},
  {"posa", "Position A", 'f', 1.f, 0.f, 1.f, "%", LIN, VOICE, ' ', -1, 0.f, -1, 0.f, "Where in its table A reads"},
  {"warpa", "Warp A", 'f', 0.f, -1.f, 1.f, "%", LIN, VOICE, ' ', -1, 0.f, -1, 0.f, "How far A's wave is bent, to either side"},
  {"levela", "Level A", 'f', 0.56f, 0.f, 1.f, "dB", LIN, VOICE, 'l', -1, 0.f, -1, 0.f, "How loud A is"},
  {"tunea", "Tune A", 'f', 0.f, -48.f, 48.f, "st", LIN, VOICE, ' ', -1, 0.f, -1, 0.f, "A, up or down"},
  {"posb", "Position B", 'f', 1.f, 0.f, 1.f, "%", LIN, VOICE, ' ', -1, 0.f, -1, 0.f, "Where in its table B reads"},
  {"warpb", "Warp B", 'f', 0.f, -1.f, 1.f, "%", LIN, VOICE, ' ', -1, 0.f, -1, 0.f, "How far B's wave is bent, to either side"},
  {"levelb", "Level B", 'f', 0.56f, 0.f, 1.f, "dB", LIN, VOICE, 'l', -1, 0.f, -1, 0.f, "How loud B is. At nothing it is silent and can still bend A"},
  {"tuneb", "Tune B", 'f', 0.f, -48.f, 48.f, "st", LIN, VOICE, ' ', -1, 0.f, -1, 0.f, "B, up or down"},
  {"sub", "Sub", 'f', 0.56f, 0.f, 1.f, "dB", LIN, VOICE, 'l', 7, 0.25f, -1, 0.f, "A clean sine underneath, always in the middle"},
  {"noise", "Noise", 'f', -66.f, -66.f, -4.f, "dB", LIN, VOICE, 'o', -1, 0.f, -1, 0.f, "Hiss, through the filters like A and B"},
  {"body", "Body", 'f', 1.f, 0.f, 1.f, "dB", LIN, VOICE, 'q', -1, 0.f, -1, 0.f, "How loud everything but the sub is: the place for a gate"},
  {"width", "Width", 'f', 1.f, 0.f, 2.f, "%", LIN, SHARED, ' ', -1, 0.f, -1, 0.f, "Up to 100 %: how much of the width stays. Over it: a wide side made out of the middle, which mono does not hear"},
  {"cutoff", "Cutoff 1", 'f', 20000.f, 16.f, 20000.f, "Hz", LOG, VOICE, ' ', -1, 0.f, -1, 0.f, "Where filter 1 stands"},
  {"reso", "Resonance 1", 'f', 0.1f, 0.f, 1.f, "%", LIN, VOICE, ' ', -1, 0.f, -1, 0.f, "How hard filter 1 sings"},
  {"cutoff2", "Cutoff 2", 'f', 20000.f, 16.f, 20000.f, "Hz", LOG, VOICE, ' ', -1, 0.f, -1, 0.f, "Where filter 2 stands"},
  {"reso2", "Resonance 2", 'f', 0.1f, 0.f, 1.f, "%", LIN, VOICE, ' ', -1, 0.f, -1, 0.f, "How hard filter 2 sings"},
  {"drive", "Drive", 'f', 0.f, 0.f, 42.f, "dB", LIN, VOICE, ' ', -1, 0.f, -1, 0.f, "How hard it is driven. The loudness stays"},
  {"rate", "Rate", 'e', 9.f, 0.f, 14.f, "length", LIN, TURN, ' ', -1, 0.f, -1, 0.f, "How long one turn of LFO 1 is. A note can have a length of its own"},
  {"wobble", "Reach", 'f', 1.f, 0.f, 1.f, "%", LIN, VOICE, ' ', -1, 0.f, -1, 0.f, "How far LFO 1 moves everything it is connected to"},
  {"attack", "Attack", 'f', 0.002f, 0.0005f, 4.f, "s", LOG, NOTE, ' ', -1, 0.f, -1, 0.f, "How it starts"},
  {"decay", "Decay", 'f', 0.3f, 0.005f, 8.f, "s", LOG, NOTE, ' ', -1, 0.f, -1, 0.f, "How long it falls to Sustain"},
  {"sustain", "Sustain", 'f', 1.f, 0.f, 1.f, "dB", LIN, VOICE, 'q', -1, 0.f, -1, 0.f, "How loud it stays while the key is held"},
  {"release", "Release", 'f', 0.02f, 0.003f, 8.f, "s", LOG, NOTE, ' ', -1, 0.f, -1, 0.f, "After the note ends"},
  {"glide", "Glide", 'f', 0.2f, 0.f, 1.f, "s", LIN, NOTE, 'g', -1, 0.f, -1, 0.f, "How long a slide takes"},
  {"one", "One Voice", 'b', 1.f, 0.f, 1.f, "", LIN, FIXED, ' ', -1, 0.f, -1, 0.f, "One note at a time, the last one counts. Off: chords"},
  {"octave", "Octave", 'i', 1.f, 0.f, 5.f, "", LIN, FIXED, ' ', -1, 0.f, -1, 0.f, "Where it plays"},
  {"pitch", "Pitch", 'f', 0.f, -24.f, 24.f, "st", LIN, VOICE, ' ', -1, 0.f, -1, 0.f, "Bends the notes that sound"},
  {"squeeze", "Squeeze", 'f', 0.f, 0.f, 1.f, "%", LIN, SHARED, ' ', -1, 0.f, -1, 0.f, "Quiet things up, loud things down, in three bands"},
  {"chorus", "Chorus", 'f', 0.f, 0.f, 1.f, "%", LIN, SHARED, ' ', -1, 0.f, -1, 0.f, "More voices beside it, slowly turning"},
  {"room", "Room", 'f', 0.f, 0.f, 1.f, "%", LIN, SHARED, ' ', -1, 0.f, -1, 0.f, "A small room round it"},
  {"a.on", "On", 'b', 1.f, 0.f, 1.f, "", LIN, KIND, ' ', -1, 0.f, -1, 0.f, "Is it there"},
  {"a.copies", "Copies", 'i', 1.f, 1.f, 16.f, "", LIN, KIND, ' ', -1, 0.f, -1, 0.f, "How many copies of the wave play side by side"},
  {"a.detune", "Detune", 'f', 12.f, 0.f, 100.f, "cent", SQ, VOICE, ' ', -1, 0.f, -1, 0.f, "How far the outermost copies stand above and below"},
  {"a.blend", "Blend", 'f', 0.75f, 0.f, 1.f, "%", LIN, VOICE, ' ', -1, 0.f, -1, 0.f, "How loud the outer copies are against the one in the middle"},
  {"a.wide", "Wide", 'f', 0.6f, 0.f, 1.f, "%", LIN, VOICE, ' ', -1, 0.f, -1, 0.f, "How far the copies stand apart between the ears"},
  {"a.spread", "Spread", 'f', 0.f, 0.f, 1.f, "%", LIN, VOICE, ' ', -1, 0.f, -1, 0.f, "Copies read at other places of the table"},
  {"a.phase", "Phase", 'f', 0.f, 0.f, 1.f, "%", LIN, NOTE, ' ', -1, 0.f, -1, 0.f, "Where in its wave a note begins"},
  {"a.random", "Random", 'f', 0.f, 0.f, 1.f, "%", LIN, NOTE, ' ', -1, 0.f, -1, 0.f, "How much that differs from copy to copy and from note to note. An export has the same"},
  {"a.pan", "Pan", 'f', 0.f, -1.f, 1.f, "pan", LIN, VOICE, ' ', -1, 0.f, -1, 0.f, "Left or right"},
  {"a.starts", "Starts", 'e', 0.f, 0.f, 5.f, "Each Note|Runs On|Turn of LFO 1|Turn of LFO 2|Turn of LFO 3|Turn of LFO 4", LIN, KIND, ' ', -1, 0.f, -1, 0.f, "When the wave begins anew: with the note, never, or at every turn of an LFO"},
  {"a.warp", "Warp", 'e', 2.f, 0.f, 7.f, "Bend|Mirror|Sync|Formant|Steps|FM|Ring|Itself", LIN, KIND, ' ', -1, 0.f, -1, 0.f, "How the wave is bent"},
  {"a.keys", "Follows the Notes", 'b', 1.f, 0.f, 1.f, "", LIN, KIND, ' ', -1, 0.f, -1, 0.f, "Off: it stays at one pitch whatever you play"},
  {"b.on", "On", 'b', 0.f, 0.f, 1.f, "", LIN, KIND, ' ', -1, 0.f, -1, 0.f, "Is it there"},
  {"b.copies", "Copies", 'i', 1.f, 1.f, 16.f, "", LIN, KIND, ' ', -1, 0.f, -1, 0.f, "How many copies of the wave play side by side"},
  {"b.detune", "Detune", 'f', 12.f, 0.f, 100.f, "cent", SQ, VOICE, ' ', -1, 0.f, -1, 0.f, "How far the outermost copies stand above and below"},
  {"b.blend", "Blend", 'f', 0.75f, 0.f, 1.f, "%", LIN, VOICE, ' ', -1, 0.f, -1, 0.f, "How loud the outer copies are against the one in the middle"},
  {"b.wide", "Wide", 'f', 0.6f, 0.f, 1.f, "%", LIN, VOICE, ' ', -1, 0.f, -1, 0.f, "How far the copies stand apart between the ears"},
  {"b.spread", "Spread", 'f', 0.f, 0.f, 1.f, "%", LIN, VOICE, ' ', -1, 0.f, -1, 0.f, "Copies read at other places of the table"},
  {"b.phase", "Phase", 'f', 0.f, 0.f, 1.f, "%", LIN, NOTE, ' ', -1, 0.f, -1, 0.f, "Where in its wave a note begins"},
  {"b.random", "Random", 'f', 0.f, 0.f, 1.f, "%", LIN, NOTE, ' ', -1, 0.f, -1, 0.f, "How much that differs from copy to copy and from note to note. An export has the same"},
  {"b.pan", "Pan", 'f', 0.f, -1.f, 1.f, "pan", LIN, VOICE, ' ', -1, 0.f, -1, 0.f, "Left or right"},
  {"b.starts", "Starts", 'e', 0.f, 0.f, 5.f, "Each Note|Runs On|Turn of LFO 1|Turn of LFO 2|Turn of LFO 3|Turn of LFO 4", LIN, KIND, ' ', -1, 0.f, -1, 0.f, "When the wave begins anew: with the note, never, or at every turn of an LFO"},
  {"b.warp", "Warp", 'e', 2.f, 0.f, 7.f, "Bend|Mirror|Sync|Formant|Steps|FM|Ring|Itself", LIN, KIND, ' ', -1, 0.f, -1, 0.f, "How the wave is bent"},
  {"b.keys", "Follows the Notes", 'b', 1.f, 0.f, 1.f, "", LIN, KIND, ' ', -1, 0.f, -1, 0.f, "Off: it stays at one pitch whatever you play"},
  {"s.warm", "Warm", 'f', 0.f, 0.f, 1.f, "%", LIN, VOICE, ' ', -1, 0.f, -1, 0.f, "A third partial, so that small speakers hear it"},
  {"s.oct", "Octave", 'i', 0.f, -2.f, 1.f, "", LIN, KIND, ' ', -1, 0.f, -1, 0.f, "An octave down or up"},
  {"s.way", "Way", 'e', 0.f, 0.f, 1.f, "Clean|Drive", LIN, KIND, ' ', -1, 0.f, -1, 0.f, "Clean: past filters, drive, effects and Body. Drive: into the drive with everything else"},
  {"s.starts", "Starts", 'e', 0.f, 0.f, 4.f, "Each Note|Runs On|Turn of LFO 2|Turn of LFO 3|Turn of LFO 4", LIN, KIND, ' ', -1, 0.f, -1, 0.f, "When the sine begins anew: with the note, never, or at every turn of an LFO"},
  {"s.bend", "Bends with Pitch", 'b', 1.f, 0.f, 1.f, "", LIN, FIXED, ' ', -1, 0.f, -1, 0.f, "Off: it stays where it is while the rest is bent"},
  {"n.kind", "Kind", 'e', 0.f, 0.f, 1.f, "Hiss|Sound", LIN, KIND, ' ', -1, 0.f, -1, 0.f, "Hiss, or a sound of yours"},
  {"n.tilt", "Tilt", 'f', -0.5f, -1.f, 1.f, "", LIN, VOICE, ' ', -1, 0.f, -1, 0.f, "From dark to bright"},
  {"n.wide", "Wide", 'f', 0.5f, 0.f, 1.4f, "%", LIN, VOICE, ' ', -1, 0.f, -1, 0.f, "How much of it is another noise on each side"},
  {"n.once", "Once", 'b', 0.f, 0.f, 1.f, "", LIN, KIND, ' ', -1, 0.f, -1, 0.f, "A sound of yours plays once in a note instead of round and round"},
  {"n.keys", "Follows the Notes", 'b', 0.f, 0.f, 1.f, "", LIN, KIND, ' ', -1, 0.f, -1, 0.f, "A sound of yours follows the notes"},
  {"n.from", "Start", 'f', 0.f, 0.f, 1.f, "%", LIN, NOTE, ' ', -1, 0.f, -1, 0.f, "Where in a sound of yours a note begins"},
  {"n.tune", "Tune", 'f', 0.f, -48.f, 48.f, "st", LIN, VOICE, ' ', -1, 0.f, -1, 0.f, "A sound of yours, up or down"},
  {"f.on", "On", 'b', 0.f, 0.f, 1.f, "", LIN, KIND, ' ', -1, 0.f, -1, 0.f, "Is it there"},
  {"f.kind", "Kind", 'e', 0.f, 0.f, 12.f, "Low 12|Low 24|High 12|High 24|Band|Band 24|Hump|Notches|Comb|Hollow Comb|Vowel|Phaser|Ladder", LIN, KIND, ' ', -1, 0.f, -1, 0.f, "What the filter does"},
  {"f.shape", "Shape", 'f', -1.f, 0.f, 1.f, "%", LIN, VOICE, ' ', -1, 0.f, -1, 0.f, "One more thing to turn. What it is called and does depends on the kind"},
  {"f.keys", "Keys", 'f', 0.f, 0.f, 1.f, "%", LIN, FIXED, ' ', -1, 0.f, -1, 0.f, "How far the cutoff goes along with the notes"},
  {"f.mix", "Mix", 'f', 1.f, 0.f, 1.f, "%", LIN, VOICE, ' ', -1, 0.f, -1, 0.f, "Filtered against unfiltered"},
  {"f.a", "from A", 'b', 1.f, 0.f, 1.f, "", LIN, KIND, ' ', -1, 0.f, -1, 0.f, "A goes in here"},
  {"f.b", "from B", 'b', 1.f, 0.f, 1.f, "", LIN, KIND, ' ', -1, 0.f, -1, 0.f, "B goes in here"},
  {"f.n", "from Noise", 'b', 1.f, 0.f, 1.f, "", LIN, KIND, ' ', -1, 0.f, -1, 0.f, "The noise goes in here"},
  {"g.on", "On", 'b', 0.f, 0.f, 1.f, "", LIN, KIND, ' ', -1, 0.f, -1, 0.f, "Is it there"},
  {"g.kind", "Kind", 'e', 0.f, 0.f, 12.f, "Low 12|Low 24|High 12|High 24|Band|Band 24|Hump|Notches|Comb|Hollow Comb|Vowel|Phaser|Ladder", LIN, KIND, ' ', -1, 0.f, -1, 0.f, "What the filter does"},
  {"g.shape", "Shape", 'f', -1.f, 0.f, 1.f, "%", LIN, VOICE, ' ', -1, 0.f, -1, 0.f, "One more thing to turn. What it is called and does depends on the kind"},
  {"g.keys", "Keys", 'f', 0.f, 0.f, 1.f, "%", LIN, FIXED, ' ', -1, 0.f, -1, 0.f, "How far the cutoff goes along with the notes"},
  {"g.mix", "Mix", 'f', 1.f, 0.f, 1.f, "%", LIN, VOICE, ' ', -1, 0.f, -1, 0.f, "Filtered against unfiltered"},
  {"g.one", "from Filter 1", 'b', 1.f, 0.f, 1.f, "", LIN, KIND, ' ', -1, 0.f, -1, 0.f, "What comes out of filter 1 goes in here"},
  {"g.a", "from A", 'b', 0.f, 0.f, 1.f, "", LIN, KIND, ' ', -1, 0.f, -1, 0.f, "A goes in here"},
  {"g.b", "from B", 'b', 0.f, 0.f, 1.f, "", LIN, KIND, ' ', -1, 0.f, -1, 0.f, "B goes in here"},
  {"g.n", "from Noise", 'b', 0.f, 0.f, 1.f, "", LIN, KIND, ' ', -1, 0.f, -1, 0.f, "The noise goes in here"},
  {"d.kind", "Kind", 'e', 0.f, 0.f, 3.f, "Soft|Hard|Fold|Lopsided", LIN, KIND, ' ', -1, 0.f, -1, 0.f, "How it breaks up"},
  {"d.place", "Place", 'e', 1.f, 0.f, 2.f, "Before 1|Between|After 2", LIN, KIND, ' ', -1, 0.f, -1, 0.f, "Before filter 1, between the two, or after filter 2"},
  {"d.mix", "Mix", 'f', 1.f, 0.f, 1.f, "%", LIN, VOICE, ' ', -1, 0.f, -1, 0.f, "Driven against clean"},
  {"e1.delay", "Delay", 'f', 0.f, 0.f, 4.f, "s", SQ, NOTE, ' ', -1, 0.f, -1, 0.f, "How long it waits before it starts"},
  {"e1.hold", "Hold", 'f', 0.f, 0.f, 4.f, "s", SQ, NOTE, ' ', -1, 0.f, -1, 0.f, "How long it stays up"},
  {"e1.ba", "Bend up", 'f', 0.f, -8.f, 8.f, "", LIN, FIXED, ' ', -1, 0.f, -1, 0.f, "How the way up is bent"},
  {"e1.bd", "Bend down", 'f', -3.f, -8.f, 8.f, "", LIN, FIXED, ' ', -1, 0.f, -1, 0.f, "How the way down is bent"},
  {"e1.br", "Bend out", 'f', -3.f, -8.f, 8.f, "", LIN, FIXED, ' ', -1, 0.f, -1, 0.f, "How the end is bent"},
  {"e1.beats", "In Beats", 'b', 0.f, 0.f, 1.f, "", LIN, FIXED, ' ', -1, 0.f, -1, 0.f, "Its times count beats instead of seconds"},
  {"e2.delay", "Delay", 'f', 0.f, 0.f, 4.f, "s", SQ, NOTE, ' ', -1, 0.f, -1, 0.f, "How long it waits before it starts"},
  {"e2.attack", "Attack", 'f', 0.002f, 0.0005f, 4.f, "s", LOG, NOTE, ' ', -1, 0.f, -1, 0.f, "How long it rises"},
  {"e2.hold", "Hold", 'f', 0.f, 0.f, 4.f, "s", SQ, NOTE, ' ', -1, 0.f, -1, 0.f, "How long it stays up"},
  {"e2.decay", "Decay", 'f', 0.3f, 0.005f, 8.f, "s", LOG, NOTE, ' ', -1, 0.f, -1, 0.f, "How long it falls to Sustain"},
  {"e2.sustain", "Sustain", 'f', 0.f, 0.f, 1.f, "%", LIN, VOICE, ' ', -1, 0.f, -1, 0.f, "Where it stays while the key is held"},
  {"e2.release", "Release", 'f', 0.1f, 0.003f, 8.f, "s", LOG, NOTE, ' ', -1, 0.f, -1, 0.f, "How long it falls after the note"},
  {"e2.ba", "Bend up", 'f', 0.f, -8.f, 8.f, "", LIN, FIXED, ' ', -1, 0.f, -1, 0.f, "How the way up is bent"},
  {"e2.bd", "Bend down", 'f', -3.f, -8.f, 8.f, "", LIN, FIXED, ' ', -1, 0.f, -1, 0.f, "How the way down is bent"},
  {"e2.br", "Bend out", 'f', -3.f, -8.f, 8.f, "", LIN, FIXED, ' ', -1, 0.f, -1, 0.f, "How the end is bent"},
  {"e2.beats", "In Beats", 'b', 0.f, 0.f, 1.f, "", LIN, FIXED, ' ', -1, 0.f, -1, 0.f, "Its times count beats instead of seconds"},
  {"e3.delay", "Delay", 'f', 0.f, 0.f, 4.f, "s", SQ, NOTE, ' ', -1, 0.f, -1, 0.f, "How long it waits before it starts"},
  {"e3.attack", "Attack", 'f', 0.002f, 0.0005f, 4.f, "s", LOG, NOTE, ' ', -1, 0.f, -1, 0.f, "How long it rises"},
  {"e3.hold", "Hold", 'f', 0.f, 0.f, 4.f, "s", SQ, NOTE, ' ', -1, 0.f, -1, 0.f, "How long it stays up"},
  {"e3.decay", "Decay", 'f', 0.3f, 0.005f, 8.f, "s", LOG, NOTE, ' ', -1, 0.f, -1, 0.f, "How long it falls to Sustain"},
  {"e3.sustain", "Sustain", 'f', 0.f, 0.f, 1.f, "%", LIN, VOICE, ' ', -1, 0.f, -1, 0.f, "Where it stays while the key is held"},
  {"e3.release", "Release", 'f', 0.1f, 0.003f, 8.f, "s", LOG, NOTE, ' ', -1, 0.f, -1, 0.f, "How long it falls after the note"},
  {"e3.ba", "Bend up", 'f', 0.f, -8.f, 8.f, "", LIN, FIXED, ' ', -1, 0.f, -1, 0.f, "How the way up is bent"},
  {"e3.bd", "Bend down", 'f', -3.f, -8.f, 8.f, "", LIN, FIXED, ' ', -1, 0.f, -1, 0.f, "How the way down is bent"},
  {"e3.br", "Bend out", 'f', -3.f, -8.f, 8.f, "", LIN, FIXED, ' ', -1, 0.f, -1, 0.f, "How the end is bent"},
  {"e3.beats", "In Beats", 'b', 0.f, 0.f, 1.f, "", LIN, FIXED, ' ', -1, 0.f, -1, 0.f, "Its times count beats instead of seconds"},
  {"l1.mode", "Starts", 'e', 0.f, 0.f, 2.f, "Each Note|Once|Runs On", LIN, FIXED, ' ', -1, 0.f, -1, 0.f, "It begins with each note, runs once in a note, or goes on and on with the song"},
  {"l1.start", "Start", 'f', 0.f, 0.f, 1.f, "%", LIN, NOTE, ' ', -1, 0.f, -1, 0.f, "How far into its turn it begins"},
  {"l1.smooth", "Smooth", 'f', 0.f, 0.f, 1.f, "%", LIN, FIXED, ' ', -1, 0.f, -1, 0.f, "Rounds off its jumps"},
  {"l1.rise", "Rise", 'f', 0.f, 0.f, 4.f, "beats", SQ, NOTE, ' ', -1, 0.f, -1, 0.f, "It grows in after the note has begun, for so long"},
  {"l1.hz", "In Hertz", 'f', 0.f, 0.f, 20.f, "Hz", SQ, SHARED, ' ', -1, 0.f, -1, 0.f, "Turns a second. At 0 it keeps to the beat"},
  {"l2.rate", "Rate", 'e', 6.f, 0.f, 15.f, "length+", LIN, TURN, ' ', -1, 0.f, -1, 0.f, "How long one turn is"},
  {"l2.reach", "Reach", 'f', 1.f, 0.f, 1.f, "%", LIN, VOICE, ' ', -1, 0.f, -1, 0.f, "How far it moves everything it is connected to"},
  {"l2.mode", "Starts", 'e', 0.f, 0.f, 2.f, "Each Note|Once|Runs On", LIN, FIXED, ' ', -1, 0.f, -1, 0.f, "It begins with each note, runs once in a note, or goes on and on with the song"},
  {"l2.start", "Start", 'f', 0.f, 0.f, 1.f, "%", LIN, NOTE, ' ', -1, 0.f, -1, 0.f, "How far into its turn it begins"},
  {"l2.smooth", "Smooth", 'f', 0.f, 0.f, 1.f, "%", LIN, FIXED, ' ', -1, 0.f, -1, 0.f, "Rounds off its jumps"},
  {"l2.rise", "Rise", 'f', 0.f, 0.f, 4.f, "beats", SQ, NOTE, ' ', -1, 0.f, -1, 0.f, "It grows in after the note has begun, for so long"},
  {"l2.hz", "In Hertz", 'f', 0.f, 0.f, 20.f, "Hz", SQ, SHARED, ' ', -1, 0.f, -1, 0.f, "Turns a second. At 0 it keeps to the beat"},
  {"l3.rate", "Rate", 'e', 3.f, 0.f, 15.f, "length+", LIN, TURN, ' ', -1, 0.f, -1, 0.f, "How long one turn is"},
  {"l3.reach", "Reach", 'f', 1.f, 0.f, 1.f, "%", LIN, VOICE, ' ', -1, 0.f, -1, 0.f, "How far it moves everything it is connected to"},
  {"l3.mode", "Starts", 'e', 2.f, 0.f, 2.f, "Each Note|Once|Runs On", LIN, FIXED, ' ', -1, 0.f, -1, 0.f, "It begins with each note, runs once in a note, or goes on and on with the song"},
  {"l3.start", "Start", 'f', 0.f, 0.f, 1.f, "%", LIN, NOTE, ' ', -1, 0.f, -1, 0.f, "How far into its turn it begins"},
  {"l3.smooth", "Smooth", 'f', 0.f, 0.f, 1.f, "%", LIN, FIXED, ' ', -1, 0.f, -1, 0.f, "Rounds off its jumps"},
  {"l3.rise", "Rise", 'f', 0.f, 0.f, 4.f, "beats", SQ, NOTE, ' ', -1, 0.f, -1, 0.f, "It grows in after the note has begun, for so long"},
  {"l3.hz", "In Hertz", 'f', 0.f, 0.f, 20.f, "Hz", SQ, SHARED, ' ', -1, 0.f, -1, 0.f, "Turns a second. At 0 it keeps to the beat"},
  {"l4.rate", "Rate", 'e', 12.f, 0.f, 15.f, "length+", LIN, TURN, ' ', -1, 0.f, -1, 0.f, "How long one turn is"},
  {"l4.reach", "Reach", 'f', 1.f, 0.f, 1.f, "%", LIN, VOICE, ' ', -1, 0.f, -1, 0.f, "How far it moves everything it is connected to"},
  {"l4.mode", "Starts", 'e', 0.f, 0.f, 2.f, "Each Note|Once|Runs On", LIN, FIXED, ' ', -1, 0.f, -1, 0.f, "It begins with each note, runs once in a note, or goes on and on with the song"},
  {"l4.start", "Start", 'f', 0.f, 0.f, 1.f, "%", LIN, NOTE, ' ', -1, 0.f, -1, 0.f, "How far into its turn it begins"},
  {"l4.smooth", "Smooth", 'f', 0.f, 0.f, 1.f, "%", LIN, FIXED, ' ', -1, 0.f, -1, 0.f, "Rounds off its jumps"},
  {"l4.rise", "Rise", 'f', 0.f, 0.f, 4.f, "beats", SQ, NOTE, ' ', -1, 0.f, -1, 0.f, "It grows in after the note has begun, for so long"},
  {"l4.hz", "In Hertz", 'f', 0.f, 0.f, 20.f, "Hz", SQ, SHARED, ' ', -1, 0.f, -1, 0.f, "Turns a second. At 0 it keeps to the beat"},
  {"v.most", "Voices", 'i', 6.f, 2.f, 8.f, "", LIN, FIXED, ' ', -1, 0.f, -1, 0.f, "How many notes may sound at once, with One Voice off"},
  {"v.touch", "Glides", 'e', 1.f, 0.f, 1.f, "Always|Only When Notes Touch", LIN, FIXED, ' ', -1, 0.f, -1, 0.f, "Slide between all notes, or only between notes that touch"},
  {"v.again", "Envelopes Start Again", 'b', 1.f, 0.f, 1.f, "", LIN, FIXED, ' ', -1, 0.f, -1, 0.f, "Off: a note that touches the last one goes on in its envelopes"},
  {"v.bend", "Bend Wheel", 'i', 2.f, 0.f, 24.f, "st", LIN, FIXED, ' ', -1, 0.f, -1, 0.f, "How far the pitch wheel bends"},
  {"v.soft", "Velocity", 'f', 0.5f, 0.f, 1.f, "%", LIN, FIXED, ' ', -1, 0.f, -1, 0.f, "How much quieter a soft note is"},
  {"v.slide", "Slides", 'e', 0.f, 0.f, 1.f, "Fast First|Soft Ends", LIN, FIXED, ' ', -1, 0.f, -1, 0.f, "The way from note to note"},
  {"x1.on", "On", 'b', 0.f, 0.f, 1.f, "", LIN, FIXED, ' ', -1, 0.f, -1, 0.f, "Is it there"},
  {"x1.low", "Lows", 'f', 0.f, -15.f, 15.f, "dB", LIN, SHARED, ' ', -1, 0.f, -1, 0.f, "Under 200 Hz"},
  {"x1.mid", "Middle", 'f', 0.f, -15.f, 15.f, "dB", LIN, SHARED, ' ', -1, 0.f, -1, 0.f, "The middle, at the place beside it"},
  {"x1.high", "Highs", 'f', 0.f, -15.f, 15.f, "dB", LIN, SHARED, ' ', -1, 0.f, -1, 0.f, "Over 3 kHz"},
  {"x1.at", "At", 'f', 1000.f, 250.f, 7000.f, "Hz", LOG, SHARED, ' ', -1, 0.f, -1, 0.f, "Where the middle is"},
  {"x1.q", "Narrow", 'f', 0.7f, 0.4f, 5.f, "", LOG, SHARED, ' ', -1, 0.f, -1, 0.f, "How narrow the middle is"},
  {"x2.on", "On", 'b', 0.f, 0.f, 1.f, "", LIN, FIXED, ' ', -1, 0.f, -1, 0.f, "Is it there"},
  {"x2.kind", "Kind", 'e', 1.f, 0.f, 3.f, "Soft|Hard|Fold|Lopsided", LIN, FIXED, ' ', -1, 0.f, -1, 0.f, "How it breaks up"},
  {"x2.gain", "Drive", 'f', 12.f, 0.f, 42.f, "dB", LIN, SHARED, ' ', -1, 0.f, -1, 0.f, "How hard"},
  {"x2.tone", "Tone", 'f', 0.f, -1.f, 1.f, "", LIN, SHARED, ' ', -1, 0.f, -1, 0.f, "Darker or brighter on the way in, and taken back on the way out"},
  {"x2.mix", "Mix", 'f', 1.f, 0.f, 1.f, "%", LIN, SHARED, ' ', -1, 0.f, -1, 0.f, "Driven against clean"},
  {"x3.on", "On", 'b', 1.f, 0.f, 1.f, "", LIN, FIXED, ' ', -1, 0.f, -1, 0.f, "Is it there"},
  {"x3.low", "Lows", 'f', 0.f, -12.f, 12.f, "dB", LIN, SHARED, ' ', -1, 0.f, -1, 0.f, "More or less of the low band"},
  {"x3.high", "Highs", 'f', 0.f, -12.f, 12.f, "dB", LIN, SHARED, ' ', -1, 0.f, -1, 0.f, "More or less of the high band"},
  {"x3.speed", "Speed", 'e', 1.f, 0.f, 2.f, "Fast|Middle|Slow", LIN, FIXED, ' ', -1, 0.f, -1, 0.f, "How fast it follows"},
  {"x4.on", "On", 'b', 1.f, 0.f, 1.f, "", LIN, FIXED, ' ', -1, 0.f, -1, 0.f, "Is it there"},
  {"x4.depth", "Depth", 'f', 0.5f, 0.f, 1.f, "%", LIN, SHARED, ' ', -1, 0.f, -1, 0.f, "How far the voices wander"},
  {"x4.speed", "Turn", 'e', 4.f, 0.f, 14.f, "length", LIN, FIXED, ' ', -1, 0.f, -1, 0.f, "How long one turn takes"},
  {"x4.from", "From", 'f', 250.f, 80.f, 2000.f, "Hz", LOG, SHARED, ' ', -1, 0.f, -1, 0.f, "Nothing under this is doubled"},
  {"x5.on", "On", 'b', 1.f, 0.f, 1.f, "", LIN, FIXED, ' ', -1, 0.f, -1, 0.f, "Is it there"},
  {"x5.size", "Size", 'f', 0.3f, 0.f, 1.f, "%", LIN, SHARED, ' ', -1, 0.f, -1, 0.f, "How big it is"},
  {"x5.length", "Length", 'f', 0.5f, 0.1f, 6.f, "s", LOG, SHARED, ' ', -1, 0.f, -1, 0.f, "How long it rings"},
  {"x5.dull", "Dull", 'f', 0.5f, 0.f, 1.f, "%", LIN, SHARED, ' ', -1, 0.f, -1, 0.f, "How fast its highs die"},
  {"x5.shut", "Shuts with the Note", 'b', 0.f, 0.f, 1.f, "", LIN, FIXED, ' ', -1, 0.f, -1, 0.f, "It is cut off with the note"},
  {"o.low", "Body From", 'f', 20.f, 20.f, 600.f, "Hz", LOG, VOICE, 'o', -1, 0.f, -1, 0.f, "Under this only noise and sub sound"},
  {"o.from", "Gate From", 'f', 50.f, 50.f, 800.f, "Hz", LOG, FIXED, 'o', -1, 0.f, -1, 0.f, "What lies under this goes on when Body shuts"},
  {"o.body", "Body Shuts", 'e', 1.f, 0.f, 1.f, "Before the Effects|After Them", LIN, FIXED, ' ', -1, 0.f, -1, 0.f, "Body shuts before the effects or after them. With several voices always before"},
  {"o.wide", "Wide From", 'f', 160.f, 60.f, 3000.f, "Hz", LOG, SHARED, ' ', -1, 0.f, -1, 0.f, "Under this everything is in the middle"},
  {"o.under", "Less Below", 'f', -10.f, -26.f, 0.f, "dB", LIN, SHARED, ' ', -1, 0.f, -1, 0.f, "How much less of the wide side there is below 900 Hz"},
  {"o.gain", "Evened By", 'f', 0.f, -24.f, 24.f, "dB", LIN, FIXED, ' ', -1, 0.f, -1, 0.f, "Makes all patches equally loud. It is measured, not set by hand"},
};
inline constexpr const Value &val(int id) { return VALUE[id - 6]; }
static_assert(val(IDS - 1).key != nullptr);
inline constexpr float COMMON[5] = {-6, 0, 0, .6f, 20};                // the six values every track has, for a new LEVIATHAN: Level, To Echo, To Space, Duck, Low Cut (Pan is always 0). It dips under the kick from the first note on
inline constexpr const char *LENGTHS = "8 bars|4 bars|2 bars|1 bar|1/2|1/4.|1/4|1/4T|1/8.|1/8|1/8T|1/16.|1/16|1/16T|1/32";
inline constexpr double BEATS[15] = {32, 16, 8, 4, 2, 1.5, 1, 2. / 3, .75, .5, 1. / 3, .375, .25, 1. / 6, .125};
inline constexpr int RATE_OF[4] = {RATE, L2_RATE, L3_RATE, L4_RATE}, REACH_OF[4] = {WOBBLE, L2_REACH, L3_REACH, L4_REACH};          // of the four LFOs. The first has its rate and its reach on knobs
inline constexpr int WITH_LFO1 = 15;                                   // the sixteenth length, of LFO 2 to 4: the one LFO 1 has at this moment, a note's own too

// What this version can't play yet: words of the language like all others. A line may say them, they are kept and written back; the lists one picks from leave them out, and make() plays the sound without them. Whoever builds one takes its bit away here, and nowhere else
inline constexpr uint32_t waits(int id) {
  if (id == A_WARP || id == B_WARP) return 1 << WP_BEND | 1 << WP_MIRROR | 1 << WP_FORMANT | 1 << WP_STEPS | 1 << WP_RING | 1 << WP_ITSELF;
  if (id == F_KIND || id == G_KIND) return 1 << FT_VOWEL | 1 << FT_PHASER | 1 << FT_LADDER;
  if (id == N_KIND) return 1 << 1;                                     // a sound of one's own as noise
  return 0; }
struct Also { uint8_t id; const char *word; uint8_t is; };             // a word that is read as another one
inline constexpr Also ALSO[] = {{S_STARTS, "TurnofLFO1", 0}};          // the sub never counts by LFO 1: that one takes a note's own length, and a sine that begins anew in sixteenth triplets sounds a wrong note. It begins with the note instead

// Every kind of filter: how its Shape is called and where that usually stands, and where Cutoff and Resonance go when somebody chooses the kind by hand and hasn't touched them yet
struct FilterWay { const char *shape; float usual, cutoff, reso; };
inline constexpr FilterWay FILTER[FILTERS] = {{"Morph", 0, 1000, .3f}, {"Morph", 0, 1000, .3f}, {"Morph", 0, 300, .3f}, {"Morph", 0, 300, .3f}, {"Morph", 0, 1000, .4f}, {"Morph", 0, 1000, .4f}, {"Height", .75f, 1000, .35f}, {"Apart", .4f, 1000, .3f}, {"Damp", .2f, 680, .8f}, {"Damp", .2f, 680, .9f}, {"Mouth", .6f, 1000, .6f}, {"Apart", .5f, 1000, .5f}, {"Bass", .5f, 1000, .4f}};

// What moves things: sixteen sources, all from 0 to 1. both: connected by hand they swing to both sides
enum : uint8_t { BY_L1, BY_L2, BY_L3, BY_L4, BY_E1, BY_E2, BY_E3, BY_VEL, BY_KEY, BY_RND, BY_TURN, BY_RATE, BY_M1, BY_M2, BY_M3, BY_M4, BYS };
struct Source { const char *key, *label; bool both; const char *tip; };
inline constexpr Source SOURCE[BYS] = {
  {"l1", "LFO 1", false, "The curve you draw. A note can have a length of its own for it"}, {"l2", "LFO 2", false, "A second curve"}, {"l3", "LFO 3", false, "A third curve. It runs on with the song"}, {"l4", "LFO 4", false, "A fourth curve"},
  {"e1", "Level", false, "The envelope of the loudness"}, {"e2", "Env 2", false, "An envelope to connect"}, {"e3", "Env 3", false, "Another envelope to connect"},
  {"vel", "Vel", false, "How hard the note is struck"}, {"key", "Key", true, "How high the note is. The middle is the root in the octave of the sound, both ends are two octaves away"}, {"rnd", "Rnd", true, "Another number for every note, the same in an export"}, {"turn", "Turn", true, "Another number for every turn of LFO 1"}, {"rate", "Rate", false, "How long a turn of LFO 1 is: 8 bars is nothing, 1/32 is everything"},
  {"m1", "Macro 1", false, "The first macro"}, {"m2", "Macro 2", false, "The second macro"}, {"m3", "Macro 3", false, "The third macro"}, {"m4", "Macro 4", false, "The fourth macro"}};

// The blocks of the page. A block that is off sleeps with everything in it, and so do the rows onto it
struct Area { const char *title; uint8_t from, to, on; };              // its deep values, and its switch if it has one
enum { AR_A, AR_B, AR_SUB, AR_NOISE, AR_F1, AR_F2, AR_DRIVE, AR_E1, AR_E2, AR_E3, AR_L1, AR_L2, AR_L3, AR_L4, AR_VOICES, AR_TONE, AR_BITE, AR_SQUEEZE, AR_CHORUS, AR_ROOM, AR_BODY, AR_MACROS, AREAS };
inline constexpr Area AREA[AREAS] = {
  {"Oscillator A", A_ON, A_KEYS, A_ON}, {"Oscillator B", B_ON, B_KEYS, B_ON}, {"Sub", S_WARM, S_BEND, 0}, {"Noise", N_KIND, N_TUNE, 0}, {"Filter 1", F_ON, F_N, F_ON}, {"Filter 2", G_ON, G_N, G_ON}, {"Drive", D_KIND, D_MIX, 0},
  {"Level", E1_DELAY, E1_BEATS, 0}, {"Envelope 2", E2_DELAY, E2_BEATS, 0}, {"Envelope 3", E3_DELAY, E3_BEATS, 0}, {"LFO 1", L1_MODE, L1_HZ, 0}, {"LFO 2", L2_RATE, L2_HZ, 0}, {"LFO 3", L3_RATE, L3_HZ, 0}, {"LFO 4", L4_RATE, L4_HZ, 0},
  {"Voices", V_MOST, V_SLIDE, 0}, {"Tone", X1_ON, X1_Q, X1_ON}, {"Bite", X2_ON, X2_MIX, X2_ON}, {"Squeeze", X3_ON, X3_SPEED, X3_ON}, {"Chorus", X4_ON, X4_FROM, X4_ON}, {"Room", X5_ON, X5_SHUT, X5_ON}, {"Body", O_LOW, O_GAIN, 0}, {"Macros", 0, 0, 0}};
inline constexpr uint8_t KNOB_AREA[KNOBS] = {AR_MACROS, AR_MACROS, AR_MACROS, AR_MACROS, AR_A, AR_A, AR_A, AR_A, AR_B, AR_B, AR_B, AR_B, AR_SUB, AR_NOISE, AR_BODY, AR_BODY, AR_F1, AR_F1, AR_F2, AR_F2, AR_DRIVE, AR_L1, AR_L1, AR_E1, AR_E1, AR_E1, AR_E1, AR_VOICES, AR_VOICES, AR_VOICES, AR_VOICES, AR_SQUEEZE, AR_CHORUS, AR_ROOM};
inline constexpr int areaOf(int id) { if (id < DEEP0) return KNOB_AREA[id - 6]; int a = 0; while (id > AREA[a].to) a++; return a; }

inline constexpr const char *USUAL_TABLE[3] = {"Sine to Saw", "Sine to Square", ""}, *USUAL_MACRO[4] = {"Open", "Edge", "Dirt", "Wide"};          // the tables of A and B and the sound of the noise; what the macros are called. These aren't written either
inline constexpr bool isLevel(int id) { return id == LEVELA || id == LEVELB || id == SUB || id == NOISE || id == BODY; }       // here rows multiply, everywhere else they add
inline constexpr bool takesRow(int id) { return val(id).move != KIND && val(id).move != FIXED; }

// value <-> way of the knob, 0 to 1. Choices, whole numbers and switches stay what they are
inline float travel(int id, float v) { const Value &x = val(id); if (x.kind != 'f') return v; if (x.law == LOG) return std::log(v / x.lo) / std::log(x.hi / x.lo); if (x.law == SQ) return std::sqrt(std::fmax(0.f, v / x.hi)); return (v - x.lo) / (x.hi - x.lo); }
inline float real(int id, float u) { const Value &x = val(id); if (x.kind != 'f') return u; if (x.law == LOG) return x.lo * std::pow(x.hi / x.lo, u); if (x.law == SQ) return x.hi * u * u; return x.lo + (x.hi - x.lo) * u; }
// A level as what the sound is multiplied by: A, B and Sub 1.6 u * u, Body and Sustain u * u, Noise out of its dB, and at its lowest place nothing
inline float loud(int id, float u) { const Value &x = val(id); return x.says == 'l' ? 1.6f * u * u : x.says == 'q' ? u * u : u > 0 ? std::pow(10.f, real(id, u) * .05f) : 0.f; }

// ================================================================ the matrix and the curves
enum : uint8_t { BOTH = 1, ASLEEP = 2, NOVIA = 255 };
struct Row { uint8_t src = 0, dst = 0, via = NOVIA, how = 0; float amt = 0; };          // one line of the matrix: a source, what it moves, what it goes through, and how far, -1 to 1. BOTH: it swings to both sides. ASLEEP: off for now
struct Moved { float add = 0, times = 1; };                            // what all rows onto one value come to: it stands at min(1, max(0, its own place + add)) of its way, held once and after the sum; a level is its own loudness times `times`
// One row more. s: where the source stands, 0 to 1. part: what the row goes through, times the Reach and the Rise of the LFO if it is one, 0 to 1. The page counts its arcs and its white dots with the same lines
inline void onto(Moved &m, const Row &r, float s, float part) {
  const float a = r.amt * part, x = r.how & BOTH ? 2 * s - 1 : s;
  if (!isLevel(r.dst)) m.add += a * x; else m.times *= std::fmax(0.f, r.how & BOTH || a < 0 ? 1 + a * x : 1 - a + a * x); }          // on a level: *a opens with the source and is a quieter without it; -a shuts
// The length a rate comes to with its rows: the list of lengths is its way, and it always lands on one that has a name
inline int lengthAt(int base, float add, int ofLfo1) { return (int)std::fmin(14.f, std::fmax(0.f, std::floor((float)(base == WITH_LFO1 ? ofLfo1 : base) + 14 * add + .5f))); }
// Which LFO begins this wave anew at each of its turns: 0 to 3; -1 the note does, -2 nobody
inline int turnOf(int id, float v) { const int k = (int)v; return k == 0 ? -1 : k == 1 ? -2 : k - 2 + (id == S_STARTS); }

struct Point { float x = 0, y = 0, bend = 0; uint8_t way = 0; bool operator==(const Point &) const = default; };          // of a curve you draw. way: how it goes on to the next point: 0 a line, bent by bend, 1 soft, 2 hard (it stays, then leaps)
struct Shape { Point p[POINTS]; int n = 0; bool operator==(const Shape &o) const { if (n != o.n) return false; for (int i = 0; i < n; i++) if (!(p[i] == o.p[i])) return false; return true; } };
inline Shape usualShape(int lfo) { Shape s; auto add = [&](float x, float y, uint8_t w) { s.p[s.n++] = {x, y, 0, w}; }; if (!lfo) { add(0, 0, 1); add(.25f, 1, 0); add(.65f, 1, 1); add(.9f, 0, 0); add(1, 0, 0); } else { add(0, 0, 1); add(.5f, 1, 1); add(1, 0, 0); } return s; }          // LFO 1 a soft gate, the others a sine

inline float whole(int id, float v) { const Value &x = val(id); return (float)std::floor((double)std::fmin(x.hi, std::fmax(x.lo, v == v ? v : x.def)) + .5); }          // of a switch, a choice, a number of copies: the next one there is
struct Sound {                                                         // one line, taken apart. Values are real ones (Hz, dB, s), never ways of a knob
  float v[IDS] = {}; bool given[IDS] = {}, odd[IDS] = {};              // given: the line names it. odd: the line names a choice this version has never heard of; the word waits in rest, and the sound plays without it
  Row row[ROWS]; int rows = 0; Shape lfo[4]; std::string name[4], table[3], rest;          // name: of the macros. table: of A and B, and the sound of the noise. Empty: the usual one. rest: what wasn't understood
  Sound() { for (int i = 6; i < IDS; i++) v[i] = val(i).def; for (int i = 0; i < 4; i++) lfo[i] = usualShape(i); }
  float usual(int id) const { if (id != F_SHAPE && id != G_SHAPE) return val(id).def; const int k = id == F_SHAPE ? F_KIND : G_KIND; return odd[k] ? -1 : FILTER[(int)whole(k, v[k])].usual; }          // Shape has another usual place for every kind of filter
  float at(int id) const { return (id == F_SHAPE || id == G_SHAPE) && v[id] < 0 ? usual(id) : v[id]; }
  std::string tableOf(int i) const { return table[i].empty() ? USUAL_TABLE[i] : table[i]; } std::string macro(int i) const { return name[i].empty() ? USUAL_MACRO[i] : name[i]; }
};

// ================================================================ the text. Both readers hold to this, to the letter:
//   Words stand between blanks; every byte up to 32 is one. A name may have blanks in it: it stands behind the first = of its word between ' and ', and ends at the first ' that ends a word. Any other ' in it becomes ’, so a name can't swallow what stands behind it. A name that isn't closed (the line was cut, or the next name begins) ends at its first blank like any other word.
//   A number is a sign, digits and at most one point, and never more than ten million. It is held inside its range; a switch or a whole number goes to the next whole one, halves upward; then it is rounded to the five digits the writer gives, so a sound is exactly what its line says.
//   A choice is its label without the blanks: HollowComb, TurnofLFO1, 1/8.
//   A curve is "l1:" and its points. It runs from 0 to 1 and never back; with fewer than two points it is the usual one; the thirty-third point and all after it are one, the last.
//   A row is its pair of source and target. Said again it is replaced and keeps its place. "-l1>body" takes it away.
//   A later word counts more than an earlier one. An edit is the same language, read on top of what is there.
//   What isn't understood goes to the rest, in its order, and is written at the end. Of two words about the same thing only the later stays, and none if the later one was understood. A row that finds all 32 places taken waits there too, and moves up as soon as there is room. Points without a curve are dropped at the head of the rest: they would run into the curve before them.
inline bool blank(char c) { return (unsigned char)c <= 32; }
inline std::string dig(float v) { if (!(std::fabs(v) >= 1e-4f)) return "0"; char b[32]; snprintf_l(b, sizeof b, nullptr, "%.5g", (double)v * 1.000000000001); std::string s = b; if (s[0] == '0' && s[1] == '.') s.erase(0, 1); else if (s.compare(0, 3, "-0.") == 0) s.erase(1, 1); return s; }          // the hair more than one decides halves upward, as toPrecision(5) of the page does. The text never has a comma, whatever this Mac writes elsewhere
inline bool num(std::string_view t, float &out) {
  static constexpr double TEN[19] = {1, 1e1, 1e2, 1e3, 1e4, 1e5, 1e6, 1e7, 1e8, 1e9, 1e10, 1e11, 1e12, 1e13, 1e14, 1e15, 1e16, 1e17, 1e18}; size_t i = 0; bool neg = false, dot = false, any = false; uint64_t n = 0; int down = 0; if (!t.empty() && (t[0] == '-' || t[0] == '+')) neg = t[i++] == '-';
  for (; i < t.size(); i++) { const char c = t[i]; if (c == '.' && !dot) { dot = true; continue; } if (c < '0' || c > '9') return false; any = true; if (n < 1000000000000000ull && down < 18) { n = n * 10 + (uint64_t)(c - '0'); down += dot; } else if (!dot) return false; }          // all digits as one whole number, then one division: the same number on both sides
  const double v = (double)n / TEN[down]; if (!any || v > 1e7) return false; out = (float)(neg ? -v : v); return true; }
inline float said(float v) { float x = 0; num(dig(v), x); return x; }          // a number as the text can say it
inline float held(int id, float v) { const Value &x = val(id); return x.kind != 'f' ? whole(id, v) : said(std::fmin(x.hi, std::fmax(x.lo, v == v ? v : x.def))); }
inline std::string named(std::string_view x, int most = INT_MAX) {      // a name on its way in, or out: no ' in it, no line break, no blanks round it, at most so many letters
  std::string o; int n = 0; while (!x.empty() && blank(x[0])) x.remove_prefix(1);
  for (char c : x) { if (((unsigned char)c & 0xC0) != 0x80 && n++ == most) break; if (c == '\'') o += "\xE2\x80\x99"; else o += blank(c) ? ' ' : c; }
  while (!o.empty() && o.back() == ' ') o.pop_back(); return o; }
inline std::string bare(std::string_view s) { std::string o; for (char c : s) if (c != ' ') o += c; return o; }
inline std::string_view choice(const char *list, int k) { std::string_view s = list; if (s.substr(0, 6) == "length") { if (k == WITH_LFO1) return "With LFO 1"; s = LENGTHS; } while (k-- > 0) { const size_t p = s.find('|'); if (p == s.npos) return {}; s.remove_prefix(p + 1); } return s.substr(0, s.find('|')); }          // the label of the k-th choice
inline int pick(int id, std::string_view w) { const Value &x = val(id); for (const Also &a : ALSO) if (a.id == id && w == a.word) return a.is; for (int k = 0; k <= (int)x.hi; k++) { size_t j = 0; bool ok = true; for (char c : choice(x.unit, k)) if (c != ' ' && !(ok = j < w.size() && w[j++] == c)) break; if (ok && j == w.size()) return k; } return -1; }
inline int idOf(std::string_view k) { if (!k.empty()) for (int i = 6; i < IDS; i++) if (val(i).key[0] == k[0] && k == val(i).key) return i; return -1; }
inline int sourceOf(std::string_view k) { for (int i = 0; i < BYS; i++) if (k == SOURCE[i].key) return i; return -1; }
inline std::string_view word(std::string_view &t) {                    // the next word, taken off t; empty: there is none
  size_t i = 0; const size_t n = t.size(); while (i < n && blank(t[i])) i++; const size_t a = i;
  bool key = true; while (i < n && !blank(t[i])) { if (t[i++] != '=' || !key) continue; key = false; if (i < n && t[i] == '\'') for (size_t j = i + 1; j < n; j++) if (t[j] == '\'') { if (j + 1 == n || blank(t[j + 1])) { i = j + 1; break; } if (t[j - 1] == '=' && j > i + 1) break; } }
  auto w = t.substr(a, i - a); t.remove_prefix(i); return w; }
inline bool quoted(std::string_view x) { return x.size() >= 2 && x[0] == '\'' && x.back() == '\''; } inline std::string_view inside(std::string_view x) { return x.substr(1, x.size() - 2); }
inline std::string_view about(std::string_view w) {                    // what a word is about: "cutoff=", "l1>body"; nothing for what has no name
  const size_t e = w.find('='), g = w.find('>'); if (e != w.npos && (g == w.npos || e < g)) return w.substr(0, e + 1); if (g == w.npos) return {}; const size_t a = w[0] == '-', z = w.find_first_of("+-*~@#", g); return w.substr(a, (z == w.npos ? w.size() : z) - a); }
inline bool pointOf(std::string_view p, Point &q) { q = {}; size_t a = p.find(','); if (a == p.npos || !num(p.substr(0, a), q.x)) return false; p.remove_prefix(a + 1); a = p.find(','); if (!num(p.substr(0, a), q.y)) return false; if (a == p.npos) return true; p.remove_prefix(a + 1); if (p == "soft") q.way = 1; else if (p == "hard") q.way = 2; else return num(p, q.bend); return true; }
struct Unread {                                                        // the words that weren't understood, and which of them still count
  std::vector<std::pair<std::string_view, int>> w; std::unordered_map<std::string_view, int> last; int n = 0;
  void got(std::string_view x) { n++; if (!w.empty()) if (auto a = about(x); !a.empty()) last[a] = n; }
  void keep(std::string_view x) { w.push_back({x, ++n}); if (auto a = about(x); !a.empty()) last[a] = n; }
  bool counts(size_t i) const { auto a = about(w[i].first); if (a.empty()) return true; auto z = last.find(a); return z == last.end() || z->second == w[i].second; }
  static std::string clean(std::string_view x) { const size_t e = x.find('='); if (e != x.npos && quoted(x.substr(e + 1))) return named(x.substr(0, e)) + "='" + named(inside(x.substr(e + 1))) + "'"; return named(x); }          // a ' that is no pair is none: it would make a pair with another one next time
  std::string text() const { std::string o; Point p; for (size_t i = 0; i < w.size(); i++) if (counts(i) && !(o.empty() && pointOf(w[i].first, p))) { if (!o.empty()) o += ' '; o += clean(w[i].first); } return o; } };

inline void tidy(Shape &c) { float x = 0; for (int i = 0; i < c.n; i++) { Point &p = c.p[i]; const bool end = i + 1 == c.n; p.x = x = end ? 1 : !i ? 0 : std::fmax(x, said(std::fmin(1.f, std::fmax(0.f, p.x)))); p.y = said(std::fmin(1.f, std::fmax(0.f, p.y))); if (end || p.way > 2) p.way = 0; p.bend = end || p.way || !(p.bend == p.bend) ? 0 : said(std::fmin(8.f, std::fmax(-8.f, p.bend))); } }
inline bool rowOf(Sound &s, std::string_view w) {                      // [-]src>dst(+|-|*)amount[~][@via][#]      false: not a row, or no place for it
  const bool gone = w[0] == '-'; if (gone) w.remove_prefix(1); const size_t g = w.find('>'); if (g == w.npos) return false; const int src = sourceOf(w.substr(0, g)); w.remove_prefix(g + 1); const size_t e = w.find_first_of("+-*~@#"); const int dst = idOf(w.substr(0, e)); if (src < 0 || dst < 0 || !takesRow(dst)) return false;
  int at = 0; while (at < s.rows && !(s.row[at].src == src && s.row[at].dst == dst)) at++;
  if (gone) { if (e != w.npos) return false; if (at < s.rows) { for (int i = at; i + 1 < s.rows; i++) s.row[i] = s.row[i + 1]; s.rows--; } return true; }
  if (e == w.npos || (w[e] != '+' && w[e] != '-' && w[e] != '*')) return false; Row r; r.src = (uint8_t)src; r.dst = (uint8_t)dst; const bool down = w[e] == '-'; w.remove_prefix(e + 1); const size_t z = w.find_first_of("~@#"); auto a = w.substr(0, z); if (a.empty() || a[0] == '-' || a[0] == '+' || !num(a, r.amt)) return false;
  w.remove_prefix(z == w.npos ? w.size() : z); if (!w.empty() && w[0] == '~') { r.how |= BOTH; w.remove_prefix(1); } if (!w.empty() && w.back() == '#') { r.how |= ASLEEP; w.remove_suffix(1); } if (!w.empty()) { const int v = w[0] == '@' ? sourceOf(w.substr(1)) : -1; if (v < 0) return false; r.via = (uint8_t)v; }
  r.amt = said(std::fmin(1.f, r.amt)); if (down && r.amt > 0) r.amt = -r.amt; if (at == s.rows) { if (s.rows == ROWS) return false; s.rows++; } s.row[at] = r; return true; }

// Reads a text on top of what s is: a whole line onto a fresh Sound, or an edit onto the one that is there
inline void read(Sound &s, std::string_view t) {
  const std::string old = std::move(s.rest); s.rest.clear(); Unread u;
  auto one = [&](std::string_view w) {
    if (w == "levi1" || rowOf(s, w)) return true; const size_t e = w.find('='); if (e == w.npos) return w[0] == '-' && w.find_first_of("+*~@#") == w.npos && w.find('-', 1) == w.npos && w.find('>') != w.npos;          // "-l9>body": what isn't there is taken away already
    auto k = w.substr(0, e), x = w.substr(e + 1);
    if (const bool table = k == "A" || k == "B" || k == "N"; quoted(x) && (table || (k.size() == 2 && k[0] == 'm' && k[1] >= '1' && k[1] <= '4'))) { if (table) s.table[k[0] == 'N' ? 2 : k[0] - 'A'] = named(inside(x)); else s.name[k[1] - '1'] = named(inside(x), MACRO_LETTERS); return true; }
    const int id = idOf(k); if (id < 0) return false; if (val(id).kind == 'e') { const int c = pick(id, x); s.odd[id] = c < 0; s.v[id] = c < 0 ? val(id).def : (float)c; if (c < 0) return false; } else { float v; if (!num(x, v)) return false; s.v[id] = held(id, v); }
    return s.given[id] = true; };
  for (std::string_view part : {std::string_view(old), t}) while (true) {
    auto w = word(part); if (w.empty()) break;
    if (w.size() == 3 && w[0] == 'l' && w[1] >= '1' && w[1] <= '4' && w[2] == ':') { Shape c; Point q; for (auto next = part;; part = next) { if (!pointOf(word(next), q)) break; if (c.n < POINTS) c.p[c.n++] = q; else c.p[POINTS - 1] = q; } if (c.n < 2) c = usualShape(w[1] - '1'); tidy(c); s.lfo[w[1] - '1'] = c; continue; }
    if (one(w)) u.got(w); else u.keep(w); }
  for (size_t i = 0; i < u.w.size() && s.rows < ROWS;) if (auto w = u.w[i].first; w.find('>') != w.npos && u.counts(i) && rowOf(s, w)) u.w.erase(u.w.begin() + (long)i); else i++;
  s.rest = u.text(); for (int i : {F_SHAPE, G_SHAPE}) if (s.v[i] >= 0 && s.v[i] == s.usual(i)) s.v[i] = -1; }
// Writes only what differs from the usual, always in this order, so two sounds are the same when their lines are. Without the knobs: for a song, where the track has them already
inline std::string write(const Sound &s, bool knobs = true) {
  std::string o = "levi1"; auto put = [&](const std::string &w) { o += ' '; o += w; };
  for (int i = 0; i < 3; i++) if (auto n = named(s.table[i]); !n.empty() && n != USUAL_TABLE[i]) put(std::string(1, "ABN"[i]) + "='" + n + "'");
  for (int i = 0; i < 4; i++) if (auto n = named(s.name[i], MACRO_LETTERS); !n.empty() && n != USUAL_MACRO[i]) put("m" + std::to_string(i + 1) + "='" + n + "'");
  for (int i = knobs ? 6 : DEEP0; i < IDS; i++) { const Value &x = val(i); const float v = s.at(i), n = s.usual(i); if (v == n || (n < 0 && x.lo >= 0 && v < 0)) continue; const float a = held(i, v); if (a == n) continue; put(std::string(x.key) + "=" + (x.kind == 'e' ? bare(choice(x.unit, (int)a)) : dig(a))); }
  for (int i = 0; i < 4; i++) { Shape c = s.lfo[i]; if (c.n < 2) continue; tidy(c); if (c == usualShape(i)) continue; std::string w = "l" + std::to_string(i + 1) + ":"; for (int j = 0; j < c.n; j++) { const Point &p = c.p[j]; w += " " + dig(p.x) + "," + dig(p.y); if (p.way) w += p.way == 1 ? ",soft" : ",hard"; else if (p.bend != 0) w += "," + dig(p.bend); } put(w); }
  for (int i = 0; i < s.rows; i++) { const Row &r = s.row[i]; const std::string a = dig(std::fmin(1.f, std::fabs(r.amt))); put(std::string(SOURCE[r.src].key) + ">" + val(r.dst).key + (r.amt < 0 && a != "0" ? "-" : isLevel(r.dst) ? "*" : "+") + a + (r.how & BOTH ? "~" : "") + (r.via != NOVIA ? std::string("@") + SOURCE[r.via].key : "") + (r.how & ASLEEP ? "#" : "")); }
  if (!s.rest.empty()) put(s.rest); return o; }
inline std::string tidied(std::string_view line) { Sound s; read(s, line); return write(s); }          // a line as the writer would have it

// ================================================================ the drums: eight pads in one line, "kit1 0.kind=Kick 0.name='Hammer Blow' 0.tune=49 ... 3.kind=Hat ...". A lane that isn't named keeps the drum HAMMER has there
struct PadVal { const char *key, *label; float lo, hi; Law law; const char *unit; char says; const char *tip; };          // says: o, the lowest place means off
// A pad's values, the same for every kind of drum. A NEW VALUE NEEDS THREE THINGS, all of them here: its name in this list (before PADN), its row in PADVAL, and its usual place as the last number of each of the nine kinds. After 0.15.0 nothing changes any more, it only grows
enum { PD_TUNE, PD_DIVE, PD_FALL, PD_HOLD, PD_DECAY, PD_DRIVE, PD_KNOCK, PD_SNAP, PD_NOISE, PD_COLOR, PD_TAIL, PD_STAY, PD_SWELL, PD_FLOOR, PD_METAL, PD_NARROW, PD_TOP, PD_WIDTH, PD_RISE, PD_WHEN, PD_CUT, PD_SKIN, PD_SECOND, PD_SOFT, PADN };
inline constexpr PadVal PADVAL[PADN] = {
  {"tune", "Tune", 30.f, 1200.f, LOG, "Hz", ' ', "Where the pitch lands"},
  {"dive", "Dive", 0.f, 3.f, SQ, "oct", ' ', "How far above it the pitch begins"},
  {"fall", "Fall", 5.f, 300.f, LOG, "ms", ' ', "How fast it comes down"},
  {"hold", "Hold", 0.f, 200.f, SQ, "ms", ' ', "How long the body stays up before it falls"},
  {"decay", "Decay", 4.f, 1000.f, LOG, "ms", ' ', "How fast the body falls"},
  {"drive", "Drive", 0.f, 30.f, LIN, "dB", ' ', "How hard all of it is driven"},
  {"knock", "Knock", 0.f, 6.f, LIN, "oct", ' ', "A first, much faster fall on top of the other"},
  {"snap", "Snap", 0.8f, 12.f, LOG, "ms", ' ', "How fast that one is"},
  {"noise", "Noise", -40.f, 12.f, LIN, "dB", 'o', "The wires, the click, or the hat itself"},
  {"color", "Color", 300.f, 13000.f, LOG, "Hz", ' ', "The middle of the noise"},
  {"tail", "Tail", 4.f, 3000.f, LOG, "ms", ' ', "How fast the noise falls"},
  {"stay", "Hold", 0.f, 200.f, SQ, "ms", ' ', "How long the noise stays up before it falls"},
  {"swell", "Swell", -40.f, 4.f, LIN, "dB", 'o', "The noise comes back once more"},
  {"floor", "Floor", 60.f, 6000.f, LOG, "Hz", ' ', "Nothing of the noise under this"},
  {"metal", "Metal", 0.f, 1.f, LIN, "%", ' ', "From noise to six squares"},
  {"narrow", "Narrow", 0.2f, 4.f, LOG, "", ' ', "How narrow the noise is round its middle"},
  {"top", "Top", 3000.f, 20000.f, LOG, "Hz", ' ', "Nothing over this"},
  {"width", "Width", 0.f, 1.3f, LIN, "%", ' ', "How wide the noise is. The body stays in the middle"},
  {"rise", "Rise", 0.f, 10.f, SQ, "ms", ' ', "How softly the body begins"},
  {"when", "Swell After", 10.f, 200.f, LOG, "ms", ' ', "When the noise comes back"},
  {"cut", "Cut", 40.f, 400.f, LOG, "ms", 'o', "The noise ends here"},
  {"skin", "Skin", -40.f, 0.f, LIN, "dB", 'o', "A second tone in the body"},
  {"second", "Second", 1.f, 8.f, LOG, "x", ' ', "How much higher that one is"},
  {"soft", "Soft Hits", 0.f, 1.f, LIN, "%", ' ', "How much duller and shorter a soft stroke is"},
};
static_assert(PADVAL[PADN - 1].key != nullptr);
struct PadKind { const char *label; bool body; uint8_t face; float v[PADN]; };          // body: does it have a pitch at all. face: which twelve values stand on the page. v: the usual place of each value; only what differs from it is written
template <int N> constexpr PadKind kindOf(const char *label, bool body, int face, const float (&v)[N]) { static_assert(N == PADN, "every kind has to say where every value usually stands"); PadKind k{label, body, (uint8_t)face, {}}; for (int i = 0; i < N; i++) k.v[i] = v[i]; return k; }
inline constexpr PadKind PADKIND[] = {
  kindOf("Kick", true, 0, {50.f, 1.8f, 30.f, 75.f, 15.f, 1.f, 4.f, 2.f, -15.f, 2000.f, 40.f, 3.f, -40.f, 400.f, 0.f, 0.5f, 13000.f, 0.4f, 2.f, 100.f, 40.f, -40.f, 1.6f, 0.4f}),
  kindOf("Tom", true, 0, {95.f, 0.9f, 60.f, 40.f, 120.f, 1.f, 1.5f, 2.f, -24.f, 1500.f, 60.f, 3.f, -40.f, 400.f, 0.f, 0.5f, 13000.f, 0.3f, 2.f, 100.f, 40.f, -40.f, 1.6f, 0.4f}),
  kindOf("Snare", true, 1, {195.f, 0.3f, 15.f, 30.f, 15.f, 8.f, 3.f, 2.f, -2.f, 1000.f, 40.f, 5.f, -22.f, 500.f, 0.f, 0.35f, 13000.f, 0.25f, 2.5f, 90.f, 40.f, -40.f, 1.6f, 0.5f}),
  kindOf("Clap", true, 1, {1050.f, 0.5f, 10.f, 6.f, 20.f, 6.f, 0.f, 5.f, 3.f, 1400.f, 55.f, 10.f, -8.f, 200.f, 0.f, 0.35f, 12000.f, 0.45f, 0.4f, 30.f, 40.f, -40.f, 1.6f, 0.5f}),
  kindOf("Rim", true, 1, {420.f, 0.2f, 10.f, 6.f, 12.f, 6.f, 0.f, 5.f, -10.f, 3000.f, 8.f, 0.f, -24.f, 400.f, 0.f, 0.35f, 12000.f, 0.1f, 0.4f, 90.f, 40.f, -40.f, 1.6f, 0.5f}),
  kindOf("Hat", false, 2, {50.f, 0.f, 30.f, 0.f, 6.f, 4.f, 0.f, 2.f, -14.f, 8000.f, 25.f, 4.f, -34.f, 1200.f, 0.06f, 0.8f, 18000.f, 0.15f, 0.4f, 50.f, 40.f, -40.f, 1.6f, 0.4f}),
  kindOf("Open Hat", false, 2, {50.f, 0.f, 30.f, 0.f, 6.f, 4.f, 0.f, 2.f, -12.f, 5000.f, 60.f, 4.f, -34.f, 1200.f, 0.06f, 0.4f, 18000.f, 0.25f, 0.4f, 50.f, 115.f, -40.f, 1.6f, 0.4f}),
  kindOf("Ride", false, 2, {50.f, 0.f, 30.f, 0.f, 6.f, 4.f, 0.f, 2.f, -20.f, 9000.f, 70.f, 4.f, -34.f, 1200.f, 0.27f, 0.6f, 6500.f, 0.15f, 0.4f, 50.f, 40.f, -40.f, 1.6f, 0.4f}),
  kindOf("Shaker", false, 2, {50.f, 0.f, 30.f, 0.f, 6.f, 4.f, 0.f, 2.f, -15.f, 2400.f, 18.f, 2.f, -10.f, 1200.f, 0.03f, 1.6f, 18000.f, 0.15f, 0.4f, 50.f, 40.f, -40.f, 1.6f, 0.4f}),
};
inline constexpr int PADKINDS = sizeof PADKIND / sizeof *PADKIND, PADS = 8;
inline constexpr const char *FACE[3] = {"tune dive fall hold decay drive noise color tail knock snap width", "tune dive knock hold decay drive noise color tail floor swell width", "metal narrow top - - drive noise color tail stay swell width"};          // two rows of six; - is a place left free
inline constexpr PadVal KITVAL[3] = {{"drive", "Drive", 0, 1, LIN, "%", ' ', "How hard the whole kit is driven"}, {"crush", "Crush", 0, 1, LIN, "%", ' ', "Fewer bits, fewer samples"}, {"room", "Room", 0, 1, LIN, "%", ' ', "Snare, clap and toms into the Space"}};          // of the whole kit: HAMMER's last three knobs, by their own names. A kit brings them along as a sound brings its knobs, and a kit that doesn't say has none of any
inline float travelOf(const PadVal &x, float v) { return x.law == LOG ? std::log(v / x.lo) / std::log(x.hi / x.lo) : x.law == SQ ? std::sqrt(std::fmax(0.f, v / x.hi)) : (v - x.lo) / (x.hi - x.lo); }
inline float realOf(const PadVal &x, float u) { return x.law == LOG ? x.lo * std::pow(x.hi / x.lo, u) : x.law == SQ ? x.hi * u * u : x.lo + (x.hi - x.lo) * u; }
inline float heldIn(const PadVal &x, float v) { return said(std::fmin(x.hi, std::fmax(x.lo, v == v ? v : x.lo))); }

struct Drum { int kind = -1; float v[PADN] = {}; std::string name; };  // kind -1: what HAMMER has on this lane
struct Kit { Drum lane[PADS]; float all[3] = {}; bool given[3] = {}; std::string rest; };
inline int padKind(std::string_view w) { for (int i = 0; i < PADKINDS; i++) if (w == bare(PADKIND[i].label)) return i; return -1; }
inline int laneOf(std::string_view w) { return w.size() > 3 && w[0] >= '0' && w[0] < '0' + PADS && w[1] == '.' ? w[0] - '0' : -1; }
// The same rules as for a sound, and one more: kinds are read first, wherever they stand. A kind clears its lane and lays the usual places for everything else that is said about it; Old gives the lane back to HAMMER
inline void readKit(Kit &k, std::string_view t) {
  const std::string old = std::move(k.rest); k.rest.clear(); Unread u; bool anew[PADS] = {}; auto kindIn = [](std::string_view w) { return laneOf(w) >= 0 && w.substr(2, 5) == "kind="; };
  { auto r = t; for (auto w = word(r); !w.empty(); w = word(r)) if (kindIn(w)) { const int j = laneOf(w), i = padKind(w.substr(7)); if (i < 0 && w.substr(7) != "Old") continue; k.lane[j] = Drum(); anew[j] = true; if (i >= 0) { k.lane[j].kind = i; std::memcpy(k.lane[j].v, PADKIND[i].v, sizeof k.lane[j].v); } } }
  auto one = [&](std::string_view w) {
    if (w == "kit1") return true; const int j = laneOf(w); if (kindIn(w)) return padKind(w.substr(7)) >= 0 || w.substr(7) == "Old"; const size_t e = w.find('='); if (e == w.npos) return false; auto a = w.substr(j < 0 ? 0 : 2, j < 0 ? e : e - 2), x = w.substr(e + 1); float v;
    if (j < 0) { for (int i = 0; i < 3; i++) if (a == KITVAL[i].key && num(x, v)) { k.all[i] = heldIn(KITVAL[i], v); return k.given[i] = true; } return false; }
    if (k.lane[j].kind < 0) return false; if (a == "name" && quoted(x)) { k.lane[j].name = named(inside(x), DRUM_LETTERS); return true; }
    for (int i = 0; i < PADN; i++) if (a == PADVAL[i].key && num(x, v)) { k.lane[j].v[i] = heldIn(PADVAL[i], v); return true; } return false; };
  for (int part = 0; part < 2; part++) { std::string_view r = part ? t : std::string_view(old); for (auto w = word(r); !w.empty(); w = word(r)) { if (!part && laneOf(w) >= 0 && anew[laneOf(w)]) continue; if (one(w)) u.got(w); else u.keep(w); } }          // what was left over about a lane that has a new drum was about the old one
  k.rest = u.text(); }
inline std::string writeKit(const Kit &k, bool knobs = true) {
  std::string o = "kit1"; for (int i = 0; i < 3 && knobs; i++) if (const float a = heldIn(KITVAL[i], k.all[i]); a != 0) o += std::string(" ") + KITVAL[i].key + "=" + dig(a);
  for (int j = 0; j < PADS; j++) { const Drum &p = k.lane[j]; if (p.kind < 0) continue; const std::string a = " " + std::to_string(j) + "."; o += a + "kind=" + bare(PADKIND[p.kind].label); if (auto n = named(p.name, DRUM_LETTERS); !n.empty()) o += a + "name='" + n + "'"; for (int i = 0; i < PADN; i++) if (const float v = heldIn(PADVAL[i], p.v[i]); v != PADKIND[p.kind].v[i]) o += a + PADVAL[i].key + "=" + dig(v); }
  if (!k.rest.empty()) o += " " + k.rest; return o; }

// ================================================================ what the audio thread is handed: made on the main thread out of a Sound or a Kit, never changed once it was sent, thrown away on the main thread
struct Table;                                                          // engine/tables.h
struct Deep {
  float v[IDS] = {};                                                   // a number as the way of its knob, 0 to 1; a choice, a whole number, a switch as it is. A kind this version can't play is -1, and there is none: no warp, no drive, no noise. 6 to 39 count only if whole
  bool whole = false;                                                  // a whole patch: its 34 knobs come along and stand at once, everything lands in one buffer
  Row row[ROWS]; int rows = 0; uint8_t to[ROWS] = {}, at[ROWS + 1] = {}; int tos = 0;          // only rows that are awake and have something to move, those of one target side by side: onto to[i] go row[at[i]] up to row[at[i + 1] - 1]. In the order in which they have to be counted: how far the LFOs reach, what they run by, LFO 1 first, everything else
  Shape lfo[4]; const Table *tab[3] = {}; std::shared_ptr<const Table> hold[3];          // tab: what the voices read, of A, of B, and the sound of the noise; hold: why it is still there
  uint32_t kind = 0;                                                   // out of everything that can't glide and is awake. The same as before: numbers glide. Another one: the note is struck again
};
struct Drums { int kind[PADS]; float v[PADS][PADN] = {}, all[3] = {}; bool whole = false; Drums() { for (int &k : kind) k = -1; } };          // the same for eight pads. v as the way of its knob. kind -1: HAMMER's own. all: Drive, Crush, Room, if whole
inline uint32_t mix32(uint32_t x) { x ^= x >> 16; x *= 0x7feb352dU; x ^= x >> 15; x *= 0x846ca68bU; return x ^ x >> 16; }          // the only dice of these two instruments: of the place in the section, the key, the copy, the sample
inline bool lacks(const Sound &s, int id) { return s.odd[id] || (waits(id) >> (int)s.v[id] & 1); }          // a choice this version can't play
inline bool sleeps(const Sound &s, int id) {                           // a row onto it stays in the list, grey, and does nothing
  const int a = areaOf(id), on = AREA[a].on; if (on && s.v[on] < .5f) return true;
  return id == WARPA ? lacks(s, A_WARP) : id == WARPB ? lacks(s, B_WARP) : a == AR_F1 ? lacks(s, F_KIND) : a == AR_F2 ? lacks(s, G_KIND) : a == AR_NOISE ? lacks(s, N_KIND) : a == AR_DRIVE ? lacks(s, D_KIND) : a == AR_BITE && lacks(s, X2_KIND); }
inline void make(Deep &d, const Sound &s, bool whole, const std::shared_ptr<const Table> (&tab)[3], const uint64_t (&mark)[3]) {          // mark: of the tables, 0 for none
  d.whole = whole; for (int i = 6; i < IDS; i++) d.v[i] = travel(i, std::fmax(val(i).lo, s.at(i)));
  for (int i : {A_WARP, B_WARP, N_KIND, D_KIND}) if (lacks(s, i)) d.v[i] = -1; if (lacks(s, F_KIND)) d.v[F_ON] = 0; if (lacks(s, G_KIND)) d.v[G_ON] = 0; if (lacks(s, X2_KIND)) d.v[X2_ON] = 0;
  uint32_t k = 1; for (int i = 6; i < IDS; i++) if (val(i).move == KIND) k = mix32(k * 31 + (uint32_t)i + (sleeps(s, i) ? 977 : (uint32_t)(int)d.v[i] * 64)); for (int i = 0; i < 3; i++) { d.hold[i] = tab[i]; d.tab[i] = tab[i].get(); const bool off = sleeps(s, i == 0 ? A_ON : i == 1 ? B_ON : NOISE); k = mix32(k ^ (off ? 0 : (uint32_t)(mark[i] ^ mark[i] >> 32)) + (uint32_t)i); } d.kind = k;
  const auto turn = [](int id) { for (int r : REACH_OF) if (id == r) return 0; const int a = areaOf(id); return a >= AR_L1 && a <= AR_L4 ? 1 : 2; };
  d.rows = d.tos = 0; for (int go = 0; go < 3; go++) for (int t = 6; t < IDS; t++) { if (turn(t) != go || sleeps(s, t)) continue; const int from = d.rows; for (int j = 0; j < s.rows; j++) if (s.row[j].dst == t && !(s.row[j].how & ASLEEP)) d.row[d.rows++] = s.row[j]; if (d.rows > from) { d.to[d.tos] = (uint8_t)t; d.at[d.tos++] = (uint8_t)from; } } d.at[d.tos] = (uint8_t)d.rows;
  for (int i = 0; i < 4; i++) d.lfo[i] = s.lfo[i]; }
// What all rows onto to[k] come to. by: where the sixteen sources stand, 0 to 1. reach: how far each LFO moves things just now, its Reach times its Rise; for the first targets, the reaches themselves, that is the Reach without rows, so it doesn't matter which of the four is asked first
inline Moved moved(const Deep &d, int k, const float (&by)[BYS], const float (&reach)[4]) { Moved m; for (int j = d.at[k]; j < d.at[k + 1]; j++) { const Row &r = d.row[j]; onto(m, r, by[r.src], (r.via == NOVIA ? 1 : by[r.via]) * (r.src < 4 ? reach[r.src] : 1)); } return m; }
inline void make(Drums &d, const Kit &k, bool whole) { d.whole = whole; for (int i = 0; i < 3; i++) d.all[i] = k.all[i]; for (int j = 0; j < PADS; j++) { d.kind[j] = k.lane[j].kind; for (int i = 0; i < PADN; i++) d.v[j][i] = d.kind[j] < 0 ? 0 : travelOf(PADVAL[i], heldIn(PADVAL[i], k.lane[j].v[i])); } }

// ================================================================ the whole list as JSON: for the page (model() hands it over), for tools/lists.cpp and the tests. What is written nowhere else is not written there either
inline std::string lists() {
  std::string o; const auto raw = [&](const std::string &x) { if (!o.empty() && o.back() != '{' && o.back() != '[' && o.back() != ':') o += ','; o += x; };
  const auto text = [](std::string_view x) { std::string q = "\""; for (char c : x) { if (c == '"' || c == '\\') q += '\\'; q += c; } return q + "\""; }; const auto nr = [](double v) { char b[40]; snprintf_l(b, sizeof b, nullptr, "%.5g", v); return std::string(b); };
  const auto key = [&](const char *k) { raw(text(k) + ":"); }; const auto str = [&](const char *k, std::string_view x) { key(k); raw(text(x)); }; const auto put = [&](const char *k, double v) { key(k); raw(nr(v)); }; const auto yes = [&](const char *k, bool v) { if (v) { key(k); raw("true"); } };          // yes: only what is so is said
  const auto open = [&](const char *k, char c) { if (k) key(k); raw(std::string(1, c)); }; const auto law = [](Law l) { return l == LOG ? "log" : l == SQ ? "sq" : "lin"; };
  const auto says = [&](char c) { if (c != ' ') str("says", c == 'l' ? "level" : c == 'q' ? "square" : c == 'g' ? "glide" : "off"); }; static const char *const MOVES[] = {"voice", "shared", "note", "length", "kind", "never"};
  open(nullptr, '{'); str("sound", "levi1"); str("kit", "kit1"); put("knobs", KNOBS); put("rows", ROWS); put("points", POINTS); put("letters", MACRO_LETTERS); open("common", '['); for (float v : COMMON) raw(nr(v)); o += ']';
  open("lengths", '['); for (int i = 0; i < 15; i++) { open(nullptr, '{'); str("word", bare(choice(LENGTHS, i))); str("label", choice(LENGTHS, i)); char b[40]; snprintf_l(b, sizeof b, nullptr, "%.17g", BEATS[i]); key("beats"); raw(b); o += '}'; } o += ']';
  open("values", '['); for (int i = 6; i < IDS; i++) { const Value &x = val(i); open(nullptr, '{'); put("id", i); str("key", x.key); str("label", x.label); put("area", areaOf(i)); str("kind", std::string_view(&x.kind, 1)); if (x.def < x.lo) str("usual", "by kind"); else put("usual", x.def); put("lo", x.lo); put("hi", x.hi); str("law", law(x.law)); str("moved", MOVES[x.move]); yes("row", takesRow(i)); yes("level", isLevel(i)); says(x.says); if (x.kind != 'e') str("unit", x.unit);
    else { open("choices", '['); for (int k = 0; k <= (int)x.hi; k++) { const auto c = choice(x.unit, k); open(nullptr, '{'); str("word", bare(c)); str("label", c); yes("later", waits(i) >> k & 1); o += '}'; } o += ']'; }
    if (x.m1 >= 0) { open("macros", '['); open(nullptr, '['); raw(nr(x.m1)); raw(nr(x.a1)); o += ']'; if (x.m2 >= 0) { open(nullptr, '['); raw(nr(x.m2)); raw(nr(x.a2)); o += ']'; } o += ']'; } str("tip", x.tip); o += '}'; } o += ']';
  open("areas", '['); for (int a = 0; a < AREAS; a++) { open(nullptr, '{'); str("title", AREA[a].title); if (AREA[a].on) str("on", val(AREA[a].on).key); o += '}'; } o += ']';
  open("sources", '['); for (const Source &x : SOURCE) { open(nullptr, '{'); str("key", x.key); str("label", x.label); yes("both", x.both); str("tip", x.tip); o += '}'; } o += ']';
  open("filters", '['); for (int k = 0; k < FILTERS; k++) { open(nullptr, '{'); str("word", bare(choice(val(F_KIND).unit, k))); str("shape", FILTER[k].shape); put("usual", FILTER[k].usual); put("cutoff", FILTER[k].cutoff); put("reso", FILTER[k].reso); o += '}'; } o += ']';
  open("also", '['); for (const Also &a : ALSO) { open(nullptr, '{'); str("key", val(a.id).key); str("word", a.word); str("is", bare(choice(val(a.id).unit, a.is))); o += '}'; } o += ']';
  open("tables", '['); for (const char *x : USUAL_TABLE) raw(text(x)); o += ']'; open("macros", '['); for (const char *x : USUAL_MACRO) raw(text(x)); o += ']';
  open("curves", '['); for (int i = 0; i < 4; i++) { const Shape c = usualShape(i); open(nullptr, '['); for (int j = 0; j < c.n; j++) { open(nullptr, '['); raw(nr(c.p[j].x)); raw(nr(c.p[j].y)); raw(c.p[j].way == 1 ? "\"soft\"" : c.p[j].way == 2 ? "\"hard\"" : nr(c.p[j].bend)); o += ']'; } o += ']'; } o += ']';
  open("pads", '{'); put("lanes", PADS); put("letters", DRUM_LETTERS); str("old", "Old"); for (int g = 0; g < 2; g++) { open(g ? "whole" : "values", '['); for (int i = 0; i < (g ? 3 : PADN); i++) { const PadVal &x = g ? KITVAL[i] : PADVAL[i]; open(nullptr, '{'); str("key", x.key); str("label", x.label); put("lo", x.lo); put("hi", x.hi); str("law", law(x.law)); str("unit", x.unit); says(x.says); str("tip", x.tip); o += '}'; } o += ']'; }
  open("kinds", '['); for (const PadKind &x : PADKIND) { open(nullptr, '{'); str("word", bare(x.label)); str("label", x.label); yes("body", x.body); open("face", '['); std::string_view f = FACE[x.face]; for (auto w = word(f); !w.empty(); w = word(f)) raw(w == "-" ? "null" : text(w)); o += ']'; open("usual", '['); for (float v : x.v) raw(nr(v)); o += ']'; o += '}'; } o += ']'; o += '}'; o += '}'; return o; }
}  // namespace ch::levi
