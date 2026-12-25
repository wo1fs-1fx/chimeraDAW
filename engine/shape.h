// The shape of a song: in which order its parts come, how long they are, and how its energy goes over them, bar for bar. That is all another song can take from it (web/js/alike.js, "Shape it like a song"):
// a few hundred numbers from 0 to 1, and nothing of it can be heard
#pragma once
#include "grid.h"

namespace ch {
// How much is going on in every bar. Two things say it: how loud it is next to the loudest of its bars, and whether the low end is there. That goes away in a break, even where everything else stays as loud
inline std::vector<float> energyOf(const Bars &b) {
  std::vector<float> e; if (b.lv.empty()) return e; auto top = [](std::vector<float> q) { std::sort(q.begin(), q.end()); return q[(size_t)std::min<double>(q.size() - 1., q.size() * .9)]; }; const float loud = top(b.lv), deep = top(b.low); e.reserve(b.lv.size());
  for (size_t i = 0; i < b.lv.size(); i++) e.push_back(.62f * clampv(1 + (b.lv[i] - loud) / 20, 0.f, 1.f) + .38f * clampv(1 + (b.low[i] - deep) / 18, 0.f, 1.f)); return e;
}
struct Outline { double bpm = 0; float sure = 0; double start = 0; std::vector<Part> parts; std::vector<float> e; };          // start: where bar 1 is, in seconds
// Of a finished song, all of it in one file. hint: a tempo somebody says it has, and how far that is to be believed (gridOf)
inline Outline outlineOf(const Sample &s, double hint = 0, int trust = 0) {
  Outline o; const Grid g = gridOf(s, hint, trust); if (g.bpm <= 0) return o; const std::vector<const Sample *> all = {&s}; o.bpm = g.bpm; o.sure = g.sure; o.start = startOf(all, g); const Bars b = barsOf(all, g.bpm, o.start); o.parts = partsOf(b); o.e = energyOf(b); return o;
}
}  // namespace ch
