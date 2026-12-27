// Voices without a word in them, for pack.h: the mouth of air.h that made the first ghosts and giants, breathing, asleep, turned round, and more of them than there is room for.
#pragma once
#include "says.h"
namespace ch::smith {
// One breath. in: it is drawn, gets louder and stops as if somebody had heard something. Otherwise it is let go and runs out. pitch: how deep it growls while it runs out, 0: not at all
struct Breath { double sec = 1.4, pitch = 0, size = 1, rough = 0, wet = .5, t60 = 1.8, shut = 1; bool in = false; int voices = 3; double lag = .05, spread = .7; uint64_t seed = 1; };
inline Wave breath(const Breath &b) {
  Wave w(len(b.sec + b.lag + .3)); for (int v = 0; v < b.voices; v++) { Dice e(b.seed * 17 + (uint64_t)v * 5); std::vector<Say> k; const double S = b.sec, air = 1, bz = b.pitch > 0 ? .8 : 0, a = e.in(.9, 1.1), c = e.in(.92, 1.08); k.push_back({0, 480 * a, 1300 * c, 2450, 0, 0, 0, 0});
    if (b.in) { k.push_back({S * .10, 420 * a, 1250 * c, 2400, air * .5, 0, .10, .02}); k.push_back({S * .45, 560 * a, 1500 * c, 2550, air, 0, .34, .05}); k.push_back({S * .80, 700 * a, 1750 * c, 2700, air, 0, .80, .09}); k.push_back({S * .93, 760 * a, 1850 * c, 2800, air, 0, 1, .10}); k.push_back({S * .97, 500 * a, 1500 * c, 2500, .2, 0, .05, 0}); }          // the wind over a throat that opens
    else { k.push_back({S * .05, 700 * a, 1250 * c, 2500, air, bz * .4, .55, .10}); k.push_back({S * .16, 760 * a, 1200 * c, 2500, air, bz, 1, .03}); for (int j = 0; j < 5; j++) { const double u = .28 + j * .13; k.push_back({S * u, (700 - 45 * j) * a * e.in(.82, 1.2), (1180 - 60 * j) * c * e.in(.85, 1.18), 2450 * e.in(.92, 1.08), air, bz * (1 - .12 * j), (.85 - .15 * j) * e.in(.75, 1.15), .02}); } k.push_back({S * .97, 430 * a, 850 * c, 2350, .4, 0, .03, 0}); }
    k.push_back({S, 430, 900, 2350, 0, 0, 0, 0}); k.push_back({S + .1, 430, 900, 2350, 0, 0, 0, 0}); Vec x = speak(k, S + .05, std::max(30., b.pitch * std::pow(2., (v - (b.voices - 1) * .5) * .16 / 12)), 3, .02 + b.rough * .14, b.seed * 7 + (uint64_t)v, b.size * (1 + .05 * (v - (b.voices - 1) * .5))); if (b.rough > 0) drive(x, 1 + 5 * b.rough, .15); mix(w, Wave(x), 1, e.u() * b.lag, b.voices > 1 ? (v / (b.voices - 1.) * 2 - 1) * b.spread : 0); }
  ch::say::airy(w, b.pitch > 0 ? .8 : 1.1, b.seed * 5, b.in ? 2900 : b.pitch > 0 ? 1100 : 1900);          // a breath is wider than the mouth it goes through
  tone(w, Curve().hp(b.pitch > 0 ? 40 : 200, 2).bell(2600, 2, 1.8).lp(b.pitch > 0 ? 7500 : 11500, 1)); return w;
}
// The last of the way, the same as for the ghosts: evened out, into the room, and no louder than they are
inline Wave aired(Wave w, double wet, double t60, uint64_t seed, double even = 4) { level(w); if (even > 1) squeeze(w, -24, even, .006, .12, 5, 8); Wave r = room(w, {t60, .45, .03, .015, 220, 6500, seed + 77}); mix(w, r, wet); trim(w, -54, .2); fade(w, .002, .02); clip(w, 1.5, .76); return w; }
inline Wave breathing(const Breath &b) { return aired(breath(b), b.wet, b.t60, b.seed, b.in ? 1.6 : 3); }
// Breath after breath, in and out: somebody big is asleep. n times
inline Wave asleep(Breath b, int n, double wet, double t60) { Wave w; double at = 0; Dice d(b.seed * 3 + 1); for (int i = 0; i < n; i++) { Breath in = b; in.in = true; in.pitch = 0; in.sec = b.sec * d.in(.80, .92); in.seed = b.seed + (uint64_t)i * 31; Wave x = breath(in); level(x, .55); mix(w, x, d.in(.8, 1), at); at += in.sec + d.in(.10, .2); Breath out = b; out.sec = b.sec * d.in(1.05, 1.25); out.seed = b.seed + (uint64_t)i * 31 + 9; Wave y = breath(out); level(y, 1); mix(w, y, d.in(.85, 1), at); at += out.sec + d.in(.05, .15); } return aired(w, wet, t60, b.seed); }
// Played from its end to its beginning. What was the room behind it comes first, out of nothing
inline Wave turned(Wave w, double out = .012) { std::reverse(w.l.begin(), w.l.end()); std::reverse(w.r.begin(), w.r.end()); size_t a = 0; double top = peak(w); while (a < w.n() && std::fabs(w.l[a]) + std::fabs(w.r[a]) < top * .002) a++; w.l.erase(w.l.begin(), w.l.begin() + (long)a); w.r.erase(w.r.begin(), w.r.begin() + (long)a); fade(w, .02, out); return w; }
}  // namespace ch::smith
