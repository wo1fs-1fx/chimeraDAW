// Two signals a sound system is known by: the siren with its echo, and the horn that is blown when something is worth hearing twice.
#pragma once
#include "tones.h"
namespace ch::smith {
// A siren out of a little box: one square wave that another one pulls up again and again, a hand that turns it higher meanwhile, and a tape that repeats all of it, each time duller and further away
inline Wave dubSiren(uint64_t seed) {
  const double on = 1.12, tape = .2586, back = .60; const size_t n = len(on + .05); Vec x(n); Moving a; Dice d(seed); double p = d.u(), q = 0, held = 0; const double duty = .44;
  for (size_t i = 0; i < n; i++) {
    const double t = i / SR, up = q < .78 ? q / .78 : 1 - (q - .78) / .22, hand = smooth(t / on), f = 392 * std::pow(2., .20 * hand + 1.18 * held), dt = f / SR; held += (up - held) * (1 - std::exp(-1 / (.006 * SR))); q += (4.3 + 1.1 * hand) / SR; if (q >= 1) q -= 1;
    p += dt; if (p >= 1) p -= 1; double z = p + duty; if (z >= 1) z -= 1; const double v = .5 * (sawd(p, dt) - sawd(z, dt)), e = smooth(t / .005) * (1 - smooth((t - on + .02) / .05)); x[i] = a.tick(v, 4600 + 2200 * hand, .9, 0) * e; }
  drive(x, 2.0, .06); tone(x, Curve().low(700, -5).bell(2400, 4, 2), .004); level(x, .8); Wave w(x); Vec again = x; for (int k = 1; k <= 7; k++) { tone(again, Curve().hp(330, 1.5).lp(4400 - 330 * k, 1.5), .004); gain(again, back); const double at = tape * k; mix(w, Wave(again), 1, at, k & 1 ? .42 : -.42); }
  mix(w, room(w, {1.5, .5, .018, .012, 320, 7000, seed + 5}), .22); tone(w, Curve().hp(260, 2).bell(2100, 2, 1.6).lp(12000, 1)); squeeze(w, -14, 2, .006, .16, 1); clip(w, 2, .78); trim(w, -54, .2); return w;
}
// A horn on a can of gas: a reed that is blown much too hard, with a trumpet in front of it. Three short ones and a long one
inline Wave airHorn(uint64_t seed) {
  static const double AT[4] = {.004, .1764, .3488, .5212}, LONG[4] = {.108, .108, .108, .82}, F[4] = {466.2, 468.4, 463.9, 554.4}, G[4] = {1, .8, .8, .62}, PAN[4] = {0, -.6, .6, .1}; const size_t n = len(1.42); Wave w(n);
  for (int v = 0; v < 4; v++) {
    Dice d(seed * 7 + (uint64_t)v); double p = d.u(); Moving r[3]; Vec o(n), h = hiss(n, seed + 20 + (uint64_t)v); const Drift wob(9, 1.42, seed + 40 + (uint64_t)v);
    for (size_t i = 0; i < n; i++) {
      const double t = i / SR; int b = 0; while (b < 3 && t >= AT[b + 1]) b++; const double s = t - AT[b], past = s - LONG[b], e = s < 0 ? 0 : smooth(s / .0045) * (past > 0 ? std::exp(-past / .013) : 1), bend = -3.2 * std::exp(-std::max(0., s) / .010) - 2.4 * smooth(past / .05) + .16 * (wob.at(t) - .5), dt = F[v] * std::pow(2., bend / 12) / SR;          // the reed starts too low, and sags when the gas is gone
      p += dt; if (p >= 1) p -= 1; double z = p + .29; if (z >= 1) z -= 1; const double y = .5 * (sawd(p, dt) - sawd(z, dt)) + h[i] * (.10 + .55 * std::exp(-std::max(0., s) / .014)); o[i] = (.20 * y + .85 * r[0].tick(y, 1180, 2.6, 1) + .95 * r[1].tick(y, 2350, 3.2, 1) + .60 * r[2].tick(y, 3700, 4, 1)) * e; }
    mix(w, Wave(o), G[v] * .5, 0, PAN[v]); }
  level(w); drive(w, 2.6, .10); Wave slap = w; tone(slap, Curve().hp(420, 1.5).lp(3200, 1.5), .01); mix(w, slap, .20, .118, -.35); mix(w, slap, .11, .209, .4); mix(w, room(w, {1.1, .55, .014, .008, 340, 8000, seed + 5}), .24); tone(w, Curve().hp(330, 2.5).low(620, -4).bell(2700, 3, 1.6).lp(13500, 1)); squeeze(w, -12, 2.5, .004, .12, 1); clip(w, 2, .78, .80); trim(w, -54, .15); return w;
}
}  // namespace ch::smith
