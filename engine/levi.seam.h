// The seam between LEVIATHAN's sound and whoever plays it. engine/levi.h is the sound: a class that knows neither Head nor the app, so it can be built, measured and heard by itself. engine/leviathan.h is the thin `struct Leviathan : Head` round it, and host/deep.mm plays a second one in silence when a sound is evened out.
// Here stand the plain structs both sides use, and what the class can do; no bodies. levi.h includes this file, takes the structs from it, and one line of its test holds it to the list: static_assert(ch::levi::isVoice<ch::levi::Levi>()).
// Behind every argument stands where the app has it from: t is its Timeline, e its Ev (engine/heads.h, engine/seq.h), c the chunk: e.frame / CHUNK, or the c of render().
#pragma once
#include <concepts>
#include "deep.h"
namespace ch::levi {

// Where the song is, over one run of at most 32 frames in which nothing begins or ends
struct Clock {
  double b0 = 0, b1 = 0;                     // the beat at its first frame, and right behind its last one. This beat never leaps and never stops, also while the song stands still        run(): t.beatAt() of both ends; a note: both t.beatAt(e.frame)
  double org = 0;                            // the beat at which the section began. This one leaps when the song does. What runs on counts from here: LFOs, Width, Chorus          t.org[c]
  double bps = 2.9;                          // beats in a second                                                   t.bps
  int root = 5;                              // the root of the song's key, C 0 to B 11: the middle of the source Key and of what Keys does to a filter is this root, in the octave of the sound      t.root
};
// One note as it begins, or as a jump lands in the middle of it
struct Note {
  float key = 60;                            // how high, as a MIDI number; between two of them if somebody tunes it      key(e, t, (int)val[OCTAVE]): a key by hand as it is, a written one in the octave of the sound
  float vel = .8f;                           // how hard, 0 to 1                                                    e.vel
  double nb = 0;                             // the beat it began at. After a jump that lies before now             e.beat - e.late
  double late = 0;                           // how much of it is over already, in seconds. 0: it begins now        e.late / t.bps
  double beats = 1;                          // how much longer it goes on, in beats, but never less than 64 frames. A key by hand has 1e5 and waits for release()      e.gate
  uint32_t seed = 0;                         // its dice: phases, noise, Rnd. They hang on its place in the section and never on b, so the same place sounds the same in every round, after a jump and in a bounce      mix32((uint32_t)llround((nb - org) * 960) + 131 * (uint32_t)lround(key) + 7919 * (uint32_t)slot)
  int rate = -1;                             // the length it brings along for LFO 1, 0 to 14 as in LENGTHS; -1: the knob's      e.live ? -1 : (e.flags >> 2 & 15) - 1
  bool slide = false;                        // it touches the note before: with one voice that one glides there and sounds on      e.flags & SF_SLIDE
};
// What the page is told, once a buffer; the numbers are those of the newest voice. Out of it the app fills aux: cut, open, posa, rate, turn[0], cut2, posb, how many bits of `on` are set; and the block LEVI of the page (plan 3.10)
struct Told {
  uint8_t on = 0, newest = 0; bool leaving = false, capped = false;          // on: a bit for each of the first eight voices that sound. leaving: another sound is still fading. capped: a note got fewer copies than it asked for
  float note[8] = {}, level[8] = {};         // of those eight: how high, as a MIDI number with everything that bends it, and how loud, 1 is full
  float turn[4] = {}, high[4] = {};          // the LFOs: how far through their turn, and how high they stand, both 0 to 1
  float env[3] = {}, way[3] = {};            // the envelopes: how high, and where on the picture: 0 to 1 attack, to 2 hold, to 3 decay, 3 stays, to 4 release
  uint8_t to[ROWS] = {}; float now[ROWS] = {}; int tos = 0;          // every value a waking row moves, as in Deep::to, and where it stands at this moment, as the way of its knob: the white dots. The page's block has room for sixteen; if there are more, whoever packs it lets them take turns
  float cut = 1000, cut2 = 1000, open = 1, posa = 0, posb = 0; int rate = 9;          // both cutoffs in Hz, how open Body stands, where A and B are in their tables, and the length LFO 1 has right now
  float sub = 0, body = 0;                   // how loud the sub is, and everything else: the peak of this buffer
};

struct LeviSeam {                            // only to be read: the real one is called Levi and stands in engine/levi.h
  // ---- on the main thread, before the audio thread knows of it
  void init(float sr);                       // asks for all the memory it will ever need (the lines of the combs, the chorus, the room), all of it silent. The only call that does      Head::init(): sr
  // ---- on the audio thread, or on any one thread that plays it by itself. Nothing here asks for memory, waits, or opens anything
  Deep *wear(Deep *n);                       // another sound, between two buffers. Hands back one that nobody reads any more, or nullptr; whoever gave it throws it away, as what it was made: a Deep has no virtual destructor, so the app casts back to its LeviDeep first. The same kind: numbers, rows and curves go over within 10 ms and the notes sound on. Another kind: every sounding note is struck again out of the new one, in its middle, and crosses over in 5 ms. If the one before last is still sounding, n waits, and of several that wait only the last counts. nullptr: off with it, silence within 3 ms          Leviathan::wear(Thing *), behind C_DEEP
  const Deep *turn();                        // at the very start of every buffer, before the knobs settle: what had to wait moves up if there is room by now. Hands back a sound if that one has just come on and brings its 34 knobs along (Deep::whole), and only this once: the head then sets those nobody has touched since it was sent, and lets them stand there at once instead of gliding
  Deep *retired();                           // at the end of every buffer, until it says nullptr: sounds no voice reads any more          Head::retired()
  Deep *leave();                             // when the track goes, on the main thread, after its last run: everything it still holds, one after another, until it says nullptr. It can't throw them away itself, for it doesn't know what they were made as          ~Leviathan()
  void note(const Note &e, const Clock &t);  // a note begins at the first frame of the next run
  void release(int key);                     // a hand lets go of this key: its release begins                      LANE_KEYUP: e.midi
  void silence();                            // everything is let go, but for what a hand holds (its beats are 1e5)       LANE_OFF: another letter, another section
  void halt();                               // Stop was pressed: the same, and what still rings in chorus, combs and room fades within 50 ms      LANE_OFF with flag 1
  void run(float *l, float *r, int n, int at, const float *knob, const Clock &t);          // its sound for n frames, 1 to 32, added onto l and r: everything but level, pan, low cut, sends and duck, which every track has from its Head.  at: how far into its chunk of 32 frames this begins, for every eighth frame of a chunk is a control point          (l - L.data()) % CHUNK.  knob: 40 numbers by their Id, read from M1 to ROOM: the way of a knob, 0 to 1, and of switches, choices and whole numbers the value itself, as in Deep::v. The same for a whole chunk; on the way there from the chunk before it goes in a straight line          spec[i].kind == 'f' ? nrm[i] : val[i]; the wheel is in M1 already, m1 + wheel (1 - m1), and the bend in PITCH
  bool sounds() const;                       // does anything still sound, a tail too? If not, run() would add nothing and may be left out
  void tell(Told &o) const;                  // behind the last run of a buffer, if a window is looking
  // ---- twins: freezing a track in the background goes on exactly where the song is
  void like(const LeviSeam &o);              // stands where o stands: every voice, every filter, every line, but never o's Deep: that one belongs to o. Without a sound of its own yet it keeps all of it and sounds as soon as wear() has brought one. So it goes through a head that only carries it: playing, between, twin          Head::like()
};
// Does a class do all of this?
template <class L> constexpr bool isVoice() {
  return requires(L v, const L &o, Deep *d, const Note &e, const Clock &t, float *b, const float *k, Told &p) {
    v.init(48000.f); { v.wear(d) } -> std::same_as<Deep *>; { v.turn() } -> std::same_as<const Deep *>; { v.retired() } -> std::same_as<Deep *>; { v.leave() } -> std::same_as<Deep *>; v.note(e, t); v.release(60); v.silence(); v.halt(); v.run(b, b, 32, 0, k, t); { o.sounds() } -> std::same_as<bool>; o.tell(p); v.like(o); }; }
static_assert(isVoice<LeviSeam>());
}  // namespace ch::levi
