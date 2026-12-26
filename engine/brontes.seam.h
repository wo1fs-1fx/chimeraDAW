// The seam between BRONTES' drums and whoever plays them. engine/brontes.h is the drum voice: eight pads that are calculated, nothing else. It knows neither Head nor HAMMER. engine/brontes_head.h is `struct Brontes : Hammer`, which has one of it as a plain member (it is small, needs no memory, and a twin is a copy) and mixes its lanes with HAMMER's own and with samples.
// Here stand the plain structs both sides use, and what the class can do; no bodies. brontes.h includes this file and is held to it: static_assert(ch::levi::isHearth<ch::levi::Hearth>()).
// Behind every argument stands where the app has it from: t is its Timeline, e its Ev, val and nrm the knobs of HAMMER.
#pragma once
#include <concepts>
#include "deep.h"
namespace ch::levi {

struct Stroke {                              // one hit
  int lane = 0;                              // which pad, 0 to 7                                                   e.lane & 7
  float vel = .8f;                           // how hard, 0 to 1. The voice makes .55 v v + .45 v of it, as HAMMER does, and Soft Hits what it says there      e.vel
  float up = 0;                              // half tones above the drum's own pitch                               degToSemis(t.scale, e.deg)
  double late = 0;                           // after a jump: how long ago it was struck, in seconds. 0: now        e.late / t.bps
  uint32_t seed = 0;                         // its dice: the noise, and how this hit differs a little from the last one. A hit keeps its own beat after a jump, so nothing is taken off it here      mix32((uint32_t)llround((e.beat - t.org[c]) * 960) + 131 * lane + 7919 * (die or slot))
};
struct Lanes { float l[PADS][32], r[PADS][32]; };          // the eight pads apart from one another, over at most 32 frames: level, pan, mute and a way out of its own belong to the pad and come after it

struct HearthSeam {                          // only to be read: the real one is called Hearth and stands in engine/brontes.h. Under 4 KB, plain numbers but for the pointers to its kits
  void init(float sr);                       // on the main thread, before the audio thread knows of it. Asks for nothing      Head::init(): sr
  // ---- everything else on the audio thread, or on any one thread that plays it by itself
  Drums *wear(Drums *n);                     // another kit, between two runs, whatever rings. The one before comes back at once, to be thrown away as what it was made: every stroke has its values with it, so nobody reads that one any more. nullptr: there was none, or n is on already. What rings goes over to the new numbers within 10 ms where the lane has a drum of the same kind, and otherwise sounds to its end as it was. n nullptr: no kit any more          Brontes::wear(Thing *), behind C_DEEP
  const Drums *turn();                       // at the start of a buffer: the kit, once after it was put on, if it brings Drive, Crush and Room along (Drums::whole and all), for the head to set
  Drums *leave();                            // when the track goes, on the main thread, after its last run: the kit it still has, once          ~Brontes()
  bool has(int lane) const;                  // is there a drum of the kit on this lane? If not, HAMMER's own plays there and hit() is not called
  double lasts(int lane) const;              // how long a stroke on this lane is heard, in seconds, until it is 60 dB under full, 1.5 at most: so long ago it may have been struck when a jump lands behind it          Head::lasts(e): this times bps, never less than what the pads say
  void hit(const Stroke &e);                 // struck at the first frame of the next run. The same pad's stroke before it fades in 3 ms; of two at the same frame only the last is there. Its values are those the kit and HAMMER's knobs have at this moment
  void choke(int lane);                      // it is cut off, in 5 ms: another pad of its group was struck (Head::group), or 3 was struck, which shuts 4 as in HAMMER; Stop; a pad that is played only as long as it is held
  void lean(int lane, int value, float by);  // HAMMER's nine old knobs go on working: how far one of them pushes a value (PD_TUNE ...) of a lane, as a share of the way of its own knob. It goes there in 10 ms and stays          once a chunk, out of what the knob stands off its usual place: Kick Tune, Punch, Decay: PD_TUNE, PD_KNOCK, PD_DECAY of 0.  Snare Tune, Snap, Decay: PD_TUNE, PD_NOISE, PD_TAIL of 1.  Hat Tone, Decay: PD_COLOR, PD_TAIL of 3 to 5.  Hat Level is a level, the head's own
  uint8_t run(Lanes &o, int n);              // n frames, 1 to 32, of every pad that sounds, written and not added; a bit for each of them comes back. The others aren't touched
  void tell(float (&age)[PADS], float (&level)[PADS]) const;          // for the page: how long ago each pad was struck, in seconds, -1 if it is silent, and how loud it is      Head::aux
  void like(const HearthSeam &o);            // stands where o stands, to the bit, but o's kit stays o's. With a kit of its own it goes on out of that; without one it lets ring what was struck and strikes nothing new, until wear() brings one: that is how strokes travel through the go-between of the DJ, which has none          Head::like()
};
// What the head does with the lanes: a kit's lanes don't go through HAMMER's tube, for that one bends at Drive 0 too. They get the drive of engine/drive2.h, a wire at 0, with as many dB as HAMMER's Drive has there, 20 log10(1 + 1.2 d + 5 d d); then Crush, the same for all; into the Space go .4 of the snare's two sides, .7 of the clap, .35 of the tom and .3 of the rim, times Room, as in HAMMER
template <class H> constexpr bool isHearth() {
  return requires(H v, const H &o, Drums *d, const Stroke &e, Lanes &l, float (&a)[PADS]) {
    v.init(48000.f); { v.wear(d) } -> std::same_as<Drums *>; { v.turn() } -> std::same_as<const Drums *>; { v.leave() } -> std::same_as<Drums *>; { o.has(0) } -> std::same_as<bool>; { o.lasts(0) } -> std::convertible_to<double>; v.hit(e); v.choke(0); v.lean(0, PD_TUNE, 0.f); { v.run(l, 32) } -> std::same_as<uint8_t>; o.tell(a, a); v.like(o); }; }
static_assert(isHearth<HearthSeam>());
}  // namespace ch::levi
