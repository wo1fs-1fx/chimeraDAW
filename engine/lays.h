// Regions of notes: an instrument that has regions of its own plays what lies on its track, like an audio track does, and not the letter each section has for it.
//
// A region is a stretch of the line, the pattern it plays, and the place on the line where the first step of that pattern would lie. Nothing here keeps time: where on its line the song is,
// the conductor says whenever a section turns, and from there to the next turn every edge follows from the beat. So a jump into the middle of a region, a cycle and a bounce all come out right by themselves.
#pragma once
#include <vector>
#include "clips.h"
#include "seq.h"

namespace ch {

constexpr int ALL_LETTERS = 26;              // A to Z. The first eight are every track's; the others only a track with regions of its own can have, because a section knows only eight
// at, end: beats along the line. org: where on the line the first step of its pattern lies, which is before `at` if the region was trimmed on the left. vel: how much harder its notes are struck, as a factor; up: how many semitones they are moved
struct Lay { double at = 0, end = 0, org = 0; int letter = 0; float vel = 1; int8_t up = 0;
  int64_t first() const { return std::max<int64_t>(0, (int64_t)std::ceil((at - org) / STEP_BEATS - 1e-6)); } double last() const { return end - org; } };          // first: which step is the first that begins in it. last: how many beats of the pattern there are until it ends
struct LaySet : Thing { std::vector<Lay> l; };                              // in the order they lie in, none over another (host/lays.h, laysFor)
struct More : Thing { std::vector<Letter> l; };                             // the patterns from I on
inline constexpr Letter NO_NOTES{};                                         // what plays where a pattern isn't there

struct LayPlayer {
  static constexpr double HAIR = 1e-6;       // a millionth of a beat. Two places nearer to each other than that are the same one
  struct Edge { double beat = 0, org = 0; Lay lay; bool on = false; };       // from this beat on this region plays, or none. org: the beat the first step of its pattern falls on
  LaySet *set = nullptr; More *more = nullptr; Lay now, then;                // now: the region that is playing, then: the one that comes next
  double top = 0, line = 0, len = 0, seen = 0, due = 1e30; bool look = true; Edge q[8]; int n = 0, k = 0;          // top: the beat this section began at, line: where on the line that is, len: how long it is. seen: how far the edges have been looked for, due: where the next one is. look: something has changed, so it is asked anew what lies there
  LayPlayer() = default; LayPlayer(const LayPlayer &) = delete; LayPlayer &operator=(const LayPlayer &) = delete; ~LayPlayer() { delete set; delete more; }

  void ask(double beat) {                    // what lies there from this beat on, and until when
    const double p = line + (beat - top); const Lay *x = nullptr; due = 1e30; Edge e; e.beat = beat; e.org = top;
    if (beat - top < len - HAIR) { due = top + len; for (const Lay &y : set->l) if (p < y.end - HAIR) { if (p >= y.at - HAIR) x = &y; due = std::min(due, top + ((x ? y.end : y.at) - line)); break; } }          // past the end of a section that was cut shorter than where we are there is nothing, until it turns
    if (x) { e.on = true; e.lay = *x; e.org = top + (x->org - line); } if (n == 8) n--; q[n++] = e;
  }
  void walk(double b) { if (look) { look = false; ask(seen); } while (due < b) { seen = due; ask(seen); } seen = std::max(seen, b); }          // every edge up to the beat b
  void turn(double at, double start, double from, double long_) { if (set && at - HAIR > seen) walk(at - HAIR); top = start; line = from; len = long_; seen = at; look = true; due = 1e30; }          // the song goes on from another place on its line. What came before that is finished first
  void slide(double d) { top += d; seen += d; if (due < 1e29) due += d; }    // the song stands still, and the clock doesn't
  void begin(double at) { n = k = 0; seen = at; now = Lay(); }               // it has regions from this beat on, and had none before
  LaySet *take(LaySet *x) { std::swap(set, x); look = true; return x; }              // other regions. Hands back the ones that were there
};

}  // namespace ch
