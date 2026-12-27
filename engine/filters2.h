// The filters of LEVIATHAN, and the small ones BRONTES needs: low, high and band with one or two slopes, Hump, Notches, two combs, what lies under Body, the gate of Body, and Tone. Vowel, Phaser and Ladder are in filters3.h.
//
// At every control point each of them is told where its knobs stand by the end of the stretch, and goes there in a straight line, sample by sample. So no value makes a step, however it jumps: a cutoff may go
// seven octaves up and down three thousand times a second. `set` is for a new voice: it stands where its knobs stand, and is empty.
//
// All structs here are plain numbers, `like()` copies them as they stand. No memory is asked for: the line of a comb is handed in. What isn't a number any more, or can't be heard any more, becomes nothing at the end of a stretch.
// A stretch is 1 to 64 samples (16 at twice 48 kHz); a longer one is cut. One side: r is nothing.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include "deep.h"
#include "drive2.h"

namespace ch::levi {

// ---------------------------------------------------------------- two poles
// The one filter everything but the combs is made of. It solves its circle for every sample instead of using the last one's answer, so it stays in tune up to the top and may be moved as quickly as one likes.
// What comes out of it, m being one more number that moves like the others:
//   TP_LOW   m = 0 the low part, m = 1 the band           TP_HIGH   m = 0 the high part, m = 1 the band           TP_BAND   m = 0 the band, as high at its place as what came in, m = 1 everything but the band
//   TP_HUMP   m times as loud at its place, elsewhere as it came         TP_NOTCH  everything but the band         TP_CUT    what came less m times what isn't the high part
// SOFTENS: the louder it sings, the less it resonates. That is what keeps a high Resonance from screaming; the two that only shape (Hump, and the first of two slopes) don't have it
enum { TP_LOW, TP_HIGH, TP_BAND, TP_NOTCH, TP_HUMP, TP_CUT };
typedef float f2 __attribute__((ext_vector_type(2)));                  // left and right
inline double within(double x, double lo, double hi) { return std::min(hi, std::max(lo, x)); }          // what is no number becomes the lowest there is
// What a filter remembers, when a stretch is over. What can't be a sound doesn't stay, and once all of a side is next to nothing it is nothing. Not one of its numbers by itself, and not at 1e-18: a tail that is cut otherwise would end in other bits
template <class... F> inline void keep(F &...v) { f2 m = (f2)0.f; ((m = __builtin_elementwise_max(m, __builtin_elementwise_abs(v))), ...); ((v = ((m > 1e-36f) & (__builtin_elementwise_abs(v) < 1e6f)) ? v : (f2)0.f), ...); }
struct TwoPole {
  float a[2] = {0, 0}, b[2] = {0, 0}, v[2] = {0, 0};                   // what it remembers; v: its band one sample ago
  float g = 0, k = 1.41421356f, m = 0;                                 // where its three numbers stood at the end of the last stretch
  static float place(double hz, double R) { return (float)std::tan(3.14159265358979324 * within(hz, 0, .45 * R) / R); }          // g. R: samples a second
  static float sing(float reso) { return 2 * std::exp(-3.33220451f * (float)within(reso, 0, 1)); }          // k = 1 / Q, for a Resonance of 0 to 1: Q goes from a half to 14
  void set(float g_, float k_, float m_ = 0) { *this = {}; g = g_; k = k_; m = m_; }
  template <int TAP, bool SOFTENS> __attribute__((noinline)) void run(float *l, float *r, int n, float g1, float k1, float m1 = 0) {
#pragma clang fp reassociate(off)
    float idle[64]; for (; n > 64; n -= 64, l += 64, r = r ? r + 64 : r) run<TAP, SOFTENS>(l, r, 64, g1, k1, m1); if (n < 1) return; if (!r) { std::memset(idle, 0, sizeof idle); r = idle; }
    f2 A = {a[0], a[1]}, B = {b[0], b[1]}, V = {v[0], v[1]}; const float g0 = g, k0 = k, m0 = m, dg = g1 - g0, dk = k1 - k0, dm = m1 - m0, un = 1.f / (float)n;
    for (int i = 0; i < n; i++) {
      const float u = (float)(i + 1) * un, G = g0 + dg * u, K = k0 + dk * u, M = m0 + dm * u, round = 1 + G * (G + K); const f2 x = {l[i], r[i]}; f2 h, kk; (void)M;
      if constexpr (SOFTENS) { const f2 q = V * V, one = 1.f + q; h = one / (one * round + .15f * G * q); kk = K + .15f * q / one; } else { h = (f2)(1 / round); kk = (f2)K; }          // k + .15 v² / (1 + v²), put into the circle so that only one division stands in the way of the next sample
      const f2 v1 = h * (A + G * (x - B)), v2 = B + G * v1, band = kk * v1; A = 2.f * v1 - A; B = 2.f * v2 - B; V = v1; f2 y;
      if constexpr (TAP == TP_LOW) y = v2 + M * (band - v2); else if constexpr (TAP == TP_HIGH) { const f2 high = x - band - v2; y = high + M * (band - high); } else if constexpr (TAP == TP_BAND) { const f2 rest = x - band; y = band + M * (rest - band); }
      else if constexpr (TAP == TP_NOTCH) y = x - band; else if constexpr (TAP == TP_HUMP) y = x + (M - 1) * band; else y = x - M * (band + v2);
      l[i] = y.x; r[i] = y.y; }
    keep(A, B, V); a[0] = A.x; a[1] = A.y; b[0] = B.x; b[1] = B.y; v[0] = V.x; v[1] = V.y; g = g1; k = k1; m = m1; }
};

// ---------------------------------------------------------------- the combs
// What came in is heard again after a while, a little darker, again and again. Its teeth stand at Cutoff and all its multiples; Hollow Comb takes itself off instead, and its teeth stand at Cutoff, three times, five times ...
//
// The hum of it is in tune. The way round takes as long as the line, and a little longer: the pole that darkens is late by its own angle at that pitch. And where the way round loses more the higher it gets, the top of a tooth
// leans down, by up to half a half tone when Damp is far up; that much shorter is the line. Both are reckoned where the tooth stands.
// The tanh in the way round keeps it under 1 whatever comes, so nothing can run away; √(1 - feedback²) keeps the comb as loud as what goes in
struct Comb {
  static constexpr float RING = .98f;                                  // the most that comes back. Until a tone at Cutoff is 60 dB down it takes 6.8 s at 50 Hz, 1.7 at 200, .32 at 1 kHz, and half of that in the hollow one, whose way round is half as long. More was tried, up to .997: no sound got better by it
  struct Way { double long_ = 48; float back = 0, dark = 1; };         // how many samples the line is long; how much comes back, below 0 for the hollow one; how much of the new there is in the pole
  Way now; float z[2] = {0, 0}; uint32_t w = 0;
  static Way way(double hz, float reso, float damp, bool hollow, double R, int size) {          // size: how many samples a side the line has, a power of two. The lowest tooth it can hold is R / size, for the hollow one half that
    Way o; const double back = RING * within(reso, 0, 1), c = 1 - std::exp(-6.283185307179586 * 18000 * std::exp2(-5. * within(damp, 0, 1)) / R), keep = 1 - c, turn = hollow ? .5 : 1; hz = within(hz, turn * R / (size - 4), .45 * R);
    const double x = 6.283185307179586 * hz / R, si = std::sin(x), co = std::cos(x), den = 1 - 2 * keep * co + keep * keep, late = std::atan2(keep * si, 1 - keep * co), a = back * c / std::sqrt(den);          // the angle the pole adds at that pitch, and what is left after one way round
    const double fall = -keep * si / den, T = 6.283185307179586 * turn - late, B = T / x + keep * (co - keep) / den; double e = 0;          // how steeply that falls there, and how quickly the angle grows: the line's part and the pole's
    for (int i = 0; i < 3; i++) { const double q = e * e, s = e * (1 - q * (1 / 6. - q / 120)), k = 1 - q * (.5 - q / 24), b = B + e / x; e -= (s * b - fall * (k - a)) / (k * b + s * (1 / x + fall)); }          // so far from the full turn, in radians, lies the top of the tooth. Three steps of Newton; the two sums are sine and cosine of so small an angle
    o.long_ = std::clamp((T + e) / x, 2., size - 4.); o.back = (float)(hollow ? -back : back); o.dark = (float)c; return o; }
  void set(const Way &o, float *line, int size) { *this = Comb(); now = o; std::memset(line, 0, sizeof(float) * 2 * (size_t)size); }          // the line is emptied: 32 KB, a millionth of a second
  __attribute__((noinline)) void run(float *l, float *r, int n, const Way &to, float *line, int size) {          // line: 2 * size floats, left and right side by side
#pragma clang fp reassociate(off)
    if (n < 1) return; const uint32_t round = (uint32_t)size - 1; const double d0 = now.long_, dd = to.long_ - d0, un = 1. / n; const float f0 = now.back, df = to.back - f0, c = to.dark; f2 Z = {z[0], z[1]}; float loud = std::sqrt(1 - f0 * f0);
    const auto at = [&](uint32_t i) { f2 s; std::memcpy(&s, line + 2 * (size_t)(i & round), sizeof s); return s; };
    for (int i = 0; i < n; i++) {
      const double D = d0 + dd * (i * un); const uint32_t k = (uint32_t)(int)D, p = w - k; const float t = (float)(D - k), fb = f0 + df * (float)(i * un); if (df != 0) loud = std::sqrt(1 - fb * fb);
      const f2 y0 = at(p + 1), y1 = at(p), y2 = at(p - 1), y3 = at(p - 2), c1 = .5f * (y2 - y0), c2 = y0 - 2.5f * y1 + 2.f * y2 - .5f * y3, c3 = .5f * (y3 - y0) + 1.5f * (y1 - y2), read = ((c3 * t + c2) * t + c1) * t + y1; Z += c * (read - Z);
      const four::f4 bent = four::tanh4((four::f4){fb * Z.x, fb * Z.y, 0, 0}); const float xl = std::fabs(l[i]) < 1e6f ? l[i] : 0.f, xr = !r ? 0.f : std::fabs(r[i]) < 1e6f ? r[i] : 0.f; const f2 y = {xl + bent.x, xr + bent.y};
      std::memcpy(line + 2 * (size_t)(w++ & round), &y, sizeof y); l[i] = y.x * loud; if (r) r[i] = y.y * loud; }
    keep(Z); z[0] = Z.x; z[1] = Z.y; now = to; }
};
constexpr int LINE = 4096;                                             // samples a side for one comb up to 98 kHz: its lowest tooth stands at 23.5 Hz then, that of the hollow one at 11.7. Twice as many from there on
inline int lineFor(double R) { return R > 98001 ? 2 * LINE : LINE; }

}
#include "filters3.h"
namespace ch::levi {
// ---------------------------------------------------------------- filter 1 and filter 2 of a voice
struct Knobs { float hz = 1000, reso = .1f, shape = 0, mix = 1; bool operator==(const Knobs &) const = default; };          // Cutoff in Hz with everything that moves it, Keys too: Cutoff · 2^(Keys · half tones above the root / 12); the three others 0 to 1
inline bool isComb(int kind) { return kind == FT_COMB || kind == FT_HOLLOW; }
struct Filter {
  struct Nums { float g = 0, g2 = 0, k = 1, m = 0; Comb::Way comb; Eight eight; };
  TwoPole p[2]; Comb c; Knobs at; Nums now; float z[THREE] = {};       // at: where the knobs stood at the end of the last stretch; now: the same, reckoned; z: what Vowel, Phaser or Ladder remembers
  static Nums reckon(int kind, const Knobs &q, double R, int size) {
    Nums o; if (kind > FT_HOLLOW) { o.eight = kind == FT_VOWEL ? Vowel::reckon(q.hz, q.reso, q.shape, R) : kind == FT_PHASER ? Phaser::reckon(q.hz, q.reso, q.shape, R) : Ladder::reckon(q.hz, q.reso, q.shape, R); return o; } if (isComb(kind)) { o.comb = Comb::way(q.hz, q.reso, q.shape, kind == FT_HOLLOW, R, size); return o; } const float s = (float)within(q.shape, 0, 1); o.k = TwoPole::sing(q.reso); o.m = kind == FT_HUMP ? std::pow(10.f, (38 * s - 12) * .05f) : s;
    if (kind == FT_NOTCHES) { const double wide = std::exp2((double)s); o.g = TwoPole::place(q.hz * wide, R); o.g2 = TwoPole::place(q.hz / wide, R); } else o.g = o.g2 = TwoPole::place(q.hz, R); return o; }
  void set(int kind, const Knobs &q, double R, float *line = nullptr, int size = 0) {          // a new voice. line: only a comb reads it, 2 * lineFor(R) floats that are this filter's alone
    at = q; now = reckon(kind, q, R, size); const bool two = kind == FT_LOW24 || kind == FT_HIGH24; p[0].set(now.g, now.k, now.m); p[1].set(now.g2, two ? 1.8478f : now.k, now.m); if (isComb(kind) && line) c.set(now.comb, line, size); if (kind > FT_HOLLOW) std::memset(z, 0, sizeof z); }
  void run(int kind, float *l, float *r, int n, const Knobs &to, double R, float *line = nullptr, int size = 0) {          // to: where the knobs stand by the end of this stretch
    for (; n > 64; n -= 64, l += 64, r = r ? r + 64 : r) run(kind, l, r, 64, to, R, line, size); if (n < 1 || kind < 0 || kind > FT_LADDER || (isComb(kind) && !line)) return;
    const Nums t = to == at ? now : reckon(kind, to, R, size); const float x0 = (float)within(at.mix, 0, 1), x1 = (float)within(to.mix, 0, 1); float dry[2][64]; const bool mixed = x0 < 1 || x1 < 1; if (mixed) { std::memcpy(dry[0], l, sizeof(float) * (size_t)n); if (r) std::memcpy(dry[1], r, sizeof(float) * (size_t)n); }
    switch (kind) {
      case FT_LOW24: p[1].run<TP_LOW, false>(l, r, n, t.g2, 1.8478f, t.m); [[fallthrough]]; case FT_LOW12: p[0].run<TP_LOW, true>(l, r, n, t.g, t.k, t.m); break;          // 24 dB: a flat one before the one that sings, and Morph turns both into bands
      case FT_HIGH24: p[1].run<TP_HIGH, false>(l, r, n, t.g2, 1.8478f, t.m); [[fallthrough]]; case FT_HIGH12: p[0].run<TP_HIGH, true>(l, r, n, t.g, t.k, t.m); break;
      case FT_BAND24: p[1].run<TP_BAND, true>(l, r, n, t.g2, t.k, t.m); [[fallthrough]]; case FT_BAND: p[0].run<TP_BAND, true>(l, r, n, t.g, t.k, t.m); break;
      case FT_HUMP: p[0].run<TP_HUMP, false>(l, r, n, t.g, t.k, t.m); break;
      case FT_NOTCHES: p[0].run<TP_NOTCH, true>(l, r, n, t.g, t.k); p[1].run<TP_NOTCH, true>(l, r, n, t.g2, t.k); break;
      case FT_VOWEL: Vowel::run(z, l, r, n, now.eight, t.eight); break; case FT_PHASER: Phaser::run(z, l, r, n, now.eight, t.eight); break; case FT_LADDER: Ladder::run(z, l, r, n, now.eight, t.eight); break;
      default: c.run(l, r, n, t.comb, line, size); }
    if (mixed) mixIn(dry, l, r, n, x0, x1); at = to; now = t; }
  __attribute__((noinline)) static void mixIn(const float (&dry)[2][64], float *l, float *r, int n, float x0, float x1) {
#pragma clang fp reassociate(off)
    const float un = 1.f / (float)n, d = x1 - x0; for (int i = 0; i < n; i++) { const float m = x0 + d * ((float)(i + 1) * un); l[i] = dry[0][i] + m * (l[i] - dry[0][i]); } if (r) for (int i = 0; i < n; i++) { const float m = x0 + d * ((float)(i + 1) * un); r[i] = dry[1][i] + m * (r[i] - dry[1][i]); } }
};

// ---------------------------------------------------------------- under the body, and its gate
// Body From: what lies under it goes, before the noise joins. At 20 Hz it is off and a wire; from there to 30 it comes in by and by, so a row may take it all the way
struct Under {
  TwoPole p; float at = 20; static float there(float hz) { return hz > 20 ? std::min(1.f, (hz - 20) * .1f) : 0.f; }
  void set(float hz, double R) { at = hz; p.set(TwoPole::place(hz, R), 1.4142f, there(hz)); }
  void run(float *l, float *r, int n, float hz, double R) { const float m = there(hz); if (m <= 0 && p.m <= 0) { at = hz; return; } if (p.m <= 0) p.set(TwoPole::place(at, R), 1.4142f); p.run<TP_CUT, false>(l, r, n, hz == at ? p.g : TwoPole::place(hz, R), 1.4142f, m); at = hz; }          // coming on it begins empty: then what it takes away begins with nothing
};
// Body: y = x - (1 - open)(x - low), low being what lies under Gate From. Open it is what came in, to the bit; shut, only the low part is left. At 50 Hz Gate From is off, and shut is silence.
// The low part is always kept going, or the first ms after a gate begins to shut would be wrong
struct Gate {
  float a[2] = {0, 0}, b[2] = {0, 0}, g = 0, shut = 0, low = 0, at = 50;
  static float there(float hz) { return hz > 50 ? std::min(1.f, (hz - 50) * .5f) : 0.f; }
  void set(float open, float hz, double R) { *this = {}; at = hz; g = TwoPole::place(hz, R); shut = 1 - (float)within(open, 0, 1); low = there(hz); }
  __attribute__((noinline)) void run(float *l, float *r, int n, float open, float hz, double R) {          // open: Body squared, times its rows
#pragma clang fp reassociate(off)
    float idle[64]; for (; n > 64; n -= 64, l += 64, r = r ? r + 64 : r) run(l, r, 64, open, hz, R); if (n < 1) return; if (!r) { std::memset(idle, 0, sizeof idle); r = idle; }
    const float g1 = hz == at ? g : TwoPole::place(hz, R), s1 = 1 - (float)within(open, 0, 1), w1 = there(hz), un = 1.f / (float)n, dg = g1 - g, ds = s1 - shut, dw = w1 - low; f2 A = {a[0], a[1]}, B = {b[0], b[1]};
    for (int i = 0; i < n; i++) { const float u = (float)(i + 1) * un, G = g + dg * u, S = shut + ds * u, W = low + dw * u, h = 1 / (1 + G * (G + 1.4142f)); const f2 x = {l[i], r[i]}, v1 = h * (A + G * (x - B)), v2 = B + G * v1, y = x - S * (x - W * v2); A = 2.f * v1 - A; B = 2.f * v2 - B; l[i] = y.x; r[i] = y.y; }
    keep(A, B); a[0] = A.x; a[1] = A.y; b[0] = B.x; b[1] = B.y; g = g1; shut = s1; low = w1; at = hz; }
};

// ---------------------------------------------------------------- Tone
// Lows under 200 Hz, a middle at a place of its own, highs over 3 kHz, each up or down by 15 dB: once for the instrument, at the rate of the app. All three at 0 dB: a wire, to the bit. Its switch fades if the three numbers are taken times it
struct Tone {
  struct Band { float a[2] = {0, 0}, b[2] = {0, 0}, c[5] = {0, 1, 1, 0, 0}; };          // c: g, k, and how much there is of what came in, of the band, of the low part
  Band band[3]; float at[5] = {0, 0, 0, 1000, .7f}; bool fresh = true;
  static void reckon(int which, float dB, double hz, double q, double sr, float (&c)[5]) {          // 0 the lows, 1 the middle, 2 the highs
    const double A = std::pow(10., within(dB, -40, 40) / 40), g = std::tan(3.14159265358979324 * within(hz, 0, .45 * sr) / sr);
    if (which == 1) { c[0] = (float)g; c[1] = (float)(1 / (q * A)); c[2] = 1; c[3] = (float)((A * A - 1) / (q * A)); c[4] = 0; }
    else if (which == 0) { c[0] = (float)(g / std::sqrt(A)); c[1] = (float)(1 / q); c[2] = 1; c[3] = (float)((A - 1) / q); c[4] = (float)(A * A - 1); }
    else { c[0] = (float)(g * std::sqrt(A)); c[1] = (float)(1 / q); c[2] = (float)(A * A); c[3] = (float)((1 - A) * A / q); c[4] = (float)(1 - A * A); } }
  __attribute__((noinline)) static void one(Band &s, const float (&c)[5], float *l, float *r, int n) {
#pragma clang fp reassociate(off)
    f2 A = {s.a[0], s.a[1]}, B = {s.b[0], s.b[1]}; float d[5]; for (int j = 0; j < 5; j++) d[j] = c[j] - s.c[j]; const float un = 1.f / (float)n;
    for (int i = 0; i < n; i++) { const float u = (float)(i + 1) * un, G = s.c[0] + d[0] * u, K = s.c[1] + d[1] * u, h = 1 / (1 + G * (G + K)); const f2 x = {l[i], r[i]}, v1 = h * (A + G * (x - B)), v2 = B + G * v1, y = (s.c[2] + d[2] * u) * x + (s.c[3] + d[3] * u) * v1 + (s.c[4] + d[4] * u) * v2; A = 2.f * v1 - A; B = 2.f * v2 - B; l[i] = y.x; r[i] = y.y; }
    keep(A, B); s.a[0] = A.x; s.a[1] = A.y; s.b[0] = B.x; s.b[1] = B.y; std::memcpy(s.c, c, sizeof s.c); }
  void run(float *l, float *r, int n, float low, float mid, float high, float hz, float q, double sr) {          // once every 32 frames: the three in dB, where the middle is and how narrow
    if (n < 1) return; if (!r) r = l; const float to[5] = {low, mid, high, hz, q}; const auto of = [&](int j, const float (&w)[5], float (&c)[5]) { reckon(j, w[j], j == 0 ? 200 : j == 1 ? w[3] : 3000, j == 1 ? w[4] : .7, sr, c); };
    if (fresh) { fresh = false; std::memcpy(at, to, sizeof at); for (int j = 0; j < 3; j++) of(j, at, band[j].c); }
    for (int j = 0; j < 3; j++) { const bool stands = to[j] == at[j] && (j != 1 || (hz == at[3] && q == at[4])); if (to[j] == 0 && at[j] == 0) continue; if (at[j] == 0) { band[j] = Band(); of(j, at, band[j].c); } float c[5]; if (stands) std::memcpy(c, band[j].c, sizeof c); else of(j, to, c); one(band[j], c, l, r, n); }          // at 0 dB it is left out; when it comes on it begins empty, and with nothing of itself in the sound
    std::memcpy(at, to, sizeof at); }
};
}
