// What a knob is: the same record for the instruments and for the devices you put on them.
#pragma once
#include "core.h"

namespace ch {

// the same record as Mixxer's fxdefs: F / I / E / B
struct Spec {
  const char *key, *label; char kind;        // 'f' float, 'i' whole number, 'e' choice, 'b' switch
  float def, lo, hi; const char *unit; bool log; const char *items;
  int m1; float a1; int m2; float a2;        // macros that move it, and how far (share of the knob's travel at full macro)
  const char *tip;
};
inline float normOf(const Spec &s, float v) {
  v = clampv(v, s.lo, s.hi);
  if (s.log && s.lo > 0) return std::log(v / s.lo) / std::log(s.hi / s.lo);
  return s.hi > s.lo ? (v - s.lo) / (s.hi - s.lo) : 0;
}
inline float denormOf(const Spec &s, float t) {
  t = clampv(t, 0.f, 1.f);
  float v = s.log && s.lo > 0 ? s.lo * std::pow(s.hi / s.lo, t) : s.lo + (s.hi - s.lo) * t;
  return s.kind == 'f' ? v : std::round(v);
}

}  // namespace ch
