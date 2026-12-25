// Knobs that move by themselves. A lane belongs to one knob, of a head or of a device on it. Its points lie on the song's line, in beats, and say how far the knob is turned, from 0 to 1.
// Where a knob is depends on the place on the line and on nothing else, so a jump, a cycle and a bounce all hear the same.
#pragma once
#include "clips.h"
#include "spec.h"

namespace ch {

struct RidePt { double at = 0; float v = 0, bend = 0; };                      // bend: how the way to the next point curves, -1 to 1, 0 straight. 2: it stays here until the next one
struct RideLane { int dev = 0, par = 0, a = 0, n = 0; };                      // dev 0: the head itself, else the tag of a device. Its points are pt[a] to pt[a + n - 1], n > 0
struct RideSet : Thing {
  std::vector<RideLane> lane; std::vector<RidePt> pt;
  static constexpr double HAIR = 1e-4;       // a point counts as reached a hair before it is: on the beat, where most of them are, a place worked out twice can lie on either side of it (at 120 a beat is a whole number of chunks), and a step that comes a chunk later in the bounce isn't the step that played. The file keeps as many digits
  float at(const RideLane &l, double p) const {
    const RidePt *q = &pt[(size_t)l.a]; int lo = 0, hi = l.n; while (lo < hi) { const int m = (lo + hi) / 2; if (q[m].at <= p + HAIR) lo = m + 1; else hi = m; }
    if (!lo) return q[0].v; const RidePt &a = q[lo - 1]; if (lo == l.n || a.bend > 1.5f) return a.v; const RidePt &b = q[lo]; const float u = std::max(0.f, (float)((p - a.at) / (b.at - a.at))); return a.v + (b.v - a.v) * (a.bend == 0 ? u : std::pow(u, std::exp2(-3 * a.bend)));
  }
};
struct Cable { int8_t src = -1, par = 0; int16_t dev = 0; float depth = 0; };          // dev 0: a knob of the head itself, else of the device with this tag
constexpr int MAXCABLE = 12;
// Everything that turns a knob besides your hand. on: a lane has it. hand: you have hold of it, and the lane waits. gone: it has just been let go of by a lane, and goes back to where you put it
struct Reins { const RideSet *ride = nullptr; const double *pos = nullptr; const Cable *cable = nullptr; const float (*src)[SOURCES] = nullptr; const float *const *key = nullptr; int root = 0, scale = 0; };          // what a rack is told besides the beat
struct Rider {
  uint64_t on = 0, hand = 0, gone = 0; float v[MAXPAR];
  void look(const RideSet *r, int dev, int np, double p) { const uint64_t was = on; on = 0; if (r) for (const RideLane &l : r->lane) if (l.dev == dev && l.par < np && !(hand >> l.par & 1)) { on |= 1ull << l.par; v[l.par] = r->at(l, p); } gone = was & ~on; }
  void base(int i, const Spec &s, float want, float &b, bool edge) const { if (s.kind != 'f' && edge) b = want; if (on >> i & 1) { if (s.kind == 'f' || edge) b = denormOf(s, v[i]); } else if (gone >> i & 1 && s.kind == 'f') b = want; }
};

}  // namespace ch
