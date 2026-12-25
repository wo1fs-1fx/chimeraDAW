// What bends a sound, and what keeps it clean: the four drives of LEVIATHAN and BRONTES, the small filter between twice the rate and the rate of the app, and the two corrections for a jump and a corner.
//
// A bend makes partials without end, and those above half the rate come back down as tones that have nothing to do with the note. So nothing here takes the bend of a single sample. It takes the mean height of the bend
// on the way from the last sample to this one (the difference of its integral, divided by the way), and it does so at twice the rate: that is cleaner than eight times the rate without it. The price is half a sample:
// what is bent comes that much late, and loses 2 dB at 20 kHz. Don't put it into a loop that feeds back without counting that.
//
// All structs here are plain numbers: `like()` copies them as they stand. No memory is asked for, and however a buffer is cut, the bits are the same (of what is over 1e-30: a little under that a sound becomes nothing, at the end of a buffer).
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>

namespace ch::levi {

enum : int { D_SOFT, D_HARD, D_FOLD, D_LOPSIDED };                     // in the order in which deep.h names them

// ---------------------------------------------------------------- four at a time
// Short sums in place of exp, ln, tanh and sin, good to the last bit or two of a float. The order of every sum in this file is the one that is written down (reassociate off), and what is one step says so (mad).
// The compiler still fuses a product and a sum where it likes, but there is only one piece of code for whole blocks and for the end of a cut, so it does it the same way in both. tests/drive2.cpp looks at that
namespace four {
typedef float f4 __attribute__((ext_vector_type(4)));
typedef int32_t i4 __attribute__((ext_vector_type(4)));
typedef uint32_t u4 __attribute__((ext_vector_type(4)));
inline f4 mad(f4 a, f4 b, f4 c) { return __builtin_elementwise_fma(a, b, c); }                                          // a b + c
inline f4 load4(const float *p) { f4 v; std::memcpy(&v, p, sizeof v); return v; }
inline i4 bits4(f4 x) { i4 b; std::memcpy(&b, &x, sizeof b); return b; }
inline f4 float4(i4 b) { f4 x; std::memcpy(&x, &b, sizeof x); return x; }
inline f4 between4(f4 x, float a, float b) { return __builtin_elementwise_max(__builtin_elementwise_min(x, (f4)b), (f4)a); }          // what is no number comes out as b
template <int N> inline f4 sum4of(f4 x, const float (&c)[N]) { f4 y = (f4)c[N - 1]; for (int i = N - 2; i >= 0; i--) y = mad(y, x, (f4)c[i]); return y; }
inline f4 exp4(f4 x) {                                                 // e^x, for x from -87 to 0
#pragma clang fp reassociate(off) contract(off)
  static constexpr float C[] = {1.f, 1.00000004f, .499999921f, .166664202f, .0416682256f, .0083748158f, .00138368459f};
  const f4 k = __builtin_elementwise_roundeven(x * 1.44269504f), r = mad(k, (f4)-1.42860682e-6f, mad(k, (f4)-.693145752f, x)); return float4(bits4(sum4of(r, C)) + (__builtin_convertvector(k, i4) << 23));
}
inline f4 ln1p4(f4 e) {                                                // ln(1 + e), for e from 0 to 1
#pragma clang fp reassociate(off) contract(off)
  static constexpr float C[] = {.999999996f, -.499999142f, .333302758f, -.249573485f, .196924621f, -.15353299f, .106845736f, -.0577595084f, .0202779663f, -.00333877477f}; return e * sum4of(e, C);
}
inline f4 tanh4(f4 x) {
#pragma clang fp reassociate(off) contract(off)
  static constexpr float P[] = {.999999992f, .134321109f, .00355667185f, 2.16370263e-5f, 1.48401884e-8f}, Q[] = {1.f, .467654367f, .026108244f, .000338641702f, 8.37045848e-7f};
  x = between4(x, -8.2f, 8.2f); const f4 q = x * x; return x * sum4of(q, P) / sum4of(q, Q);
}
inline f4 sin4(f4 x) {
#pragma clang fp reassociate(off) contract(off)
  static constexpr float C[] = {1.f, -.166666666f, .00833333098f, -.000198408617f, 2.75252918e-6f, -2.38895515e-8f};
  const f4 k = __builtin_elementwise_roundeven(x * .318309886f), r = mad(k, (f4)8.74227766e-8f, mad(k, (f4)-3.14159274f, x)); return float4(bits4(r * sum4of(r * r, C)) ^ (__builtin_convertvector(k, i4) << 31));
}
inline f4 sine4of(f4 turns) {                                          // the sine of so many turns
#pragma clang fp reassociate(off) contract(off)
  return sin4((turns - __builtin_elementwise_roundeven(turns)) * 6.28318531f);
}
inline f4 white4(uint32_t seed, u4 i) { u4 x = i * 0x9E3779B9u + seed; x ^= x >> 16; x *= 0x7feb352du; x ^= x >> 15; x *= 0x846ca68bu; x ^= x >> 16; return __builtin_convertvector((i4)x, f4) * 0x1p-31f; }          // the ith sample of a noise, -1 to 1: mix32 for four places at once, so a jump finds the same noise
}

// ---------------------------------------------------------------- the bends
// y[i] = the mean height of the bend between X[i - 1] and X[i]. X is times its gain already, and X[-1] has to be there: the last sample of the stretch before. y may not be X.
//   Soft      tanh                      its integral is |x| + ln(1 + e^-2|x|) - ln 2, and the two halves are taken from each other apart: in one sum 32 bits would hiss at a high gain.
//                                       A way of under 1/4 is the same thing said another way, artanh(tanh m · tanh h) / h (m the middle, h half the way), or the hiss would come from dividing by next to nothing
//   Hard      straight, then flat       c + (c - c₁)(x₁ - (c + c₁)/2) / d, c the clipped sample: no two large numbers are taken from each other
//   Fold      sin                       sin m · sin h / h
//   Lopsided  tanh(x + 1/2) - tanh 1/2
// Whatever comes in, a number comes out, also for what is no number
template <int KIND> __attribute__((noinline)) void bentAs(const float *X, float *y, int n) {
#pragma clang fp reassociate(off) contract(off)
  using namespace four;
  constexpr float LOP = KIND == D_LOPSIDED ? .5f : 0.f; constexpr bool SOFT = KIND == D_SOFT || KIND == D_LOPSIDED;
  const auto in = [](f4 v) { return between4(v, -1e6f, 1e6f) + LOP; }; const auto rest = [](f4 a) { return ln1p4(exp4(-2.f * __builtin_elementwise_min(a, (f4)40.f))); };
  f4 was = in((f4)X[-1]), Lwas = SOFT ? rest(__builtin_elementwise_abs(was)) : (f4)0.f;
  for (int i = 0; i < n; i += 4) {
    const int k = std::min(4, n - i); f4 x; if (k == 4) x = load4(X + i); else { float t[4] = {0, 0, 0, 0}; for (int j = 0; j < k; j++) t[j] = X[i + j]; x = load4(t); }
    x = in(x); const f4 x1 = __builtin_shufflevector(was, x, 3, 4, 5, 6), d = x - x1; f4 o; was = x;
    if constexpr (SOFT) {
      const f4 a = __builtin_elementwise_abs(x), a1 = __builtin_elementwise_abs(x1), L = rest(a), L1 = __builtin_shufflevector(Lwas, L, 3, 4, 5, 6), wide = ((a - a1) + (L - L1)) / d; Lwas = L;
      const f4 T = tanh4(.5f * (x + x1)), h = .25f * d * d, t = mad(h, mad(h, mad(h, (f4)-.053968254f, (f4).133333333f), (f4)-.333333333f), (f4)1.f), q = T * T * h * t * t, close = T * t * mad(q, mad(q, mad(q, (f4).142857143f, (f4).2f), (f4).333333333f), (f4)1.f);
      o = __builtin_elementwise_abs(d) > .25f ? wide : close; if constexpr (KIND == D_LOPSIDED) o = ((x == LOP) & (x1 == LOP)) ? (f4)0.f : o - .46211716f;
    } else if constexpr (KIND == D_HARD) { const f4 c = between4(x, -1.f, 1.f), c1 = between4(x1, -1.f, 1.f); o = d == 0.f ? c : mad((c - c1) / d, x1 - .5f * (c + c1), c); }
    else { const f4 h = .5f * d; o = sin4(.5f * (x + x1)) * (__builtin_elementwise_abs(h) < 1e-3f ? 1.f - h * h * .166666667f : sin4(h) / h); }
    if (k == 4) std::memcpy(y + i, &o, sizeof o); else for (int j = 0; j < k; j++) y[i + j] = o[j];
  }
}
inline void bent(int kind, const float *X, float *y, int n) { kind == D_HARD ? bentAs<D_HARD>(X, y, n) : kind == D_FOLD ? bentAs<D_FOLD>(X, y, n) : kind == D_LOPSIDED ? bentAs<D_LOPSIDED>(X, y, n) : bentAs<D_SOFT>(X, y, n); }

// A drive changes the color and not the loudness. What a bend has to be multiplied by, `gain` as a factor. Soft: a tone as high as `at` stays as high as it was. The three others: a saw as loud as `at` stays as loud as it was
inline float evening(int kind, float gain, float at = .3f) {
  const double g = std::max(1e-3f, gain), a = g * at * 1.7320508075688772;                                             // a: how far that saw goes to either side
  if (kind == D_HARD) return (float)(a <= 1 ? 1 / g : at / std::sqrt(1 - 2 / (3 * a)));
  if (kind == D_FOLD) return (float)(a < .05 ? 1 / g : at / std::sqrt(.5 - std::sin(2 * a) / (4 * a)));
  if (kind == D_LOPSIDED) { if (a < .05) return (float)(1 / (.7864477329659274 * g)); const auto G = [](double x) { x = std::fabs(x); return x + std::log1p(std::exp(-2 * x)); }; const double p = a + .5, q = a - .5, m = (G(p) - G(q)) / (2 * a), s = 1 - (std::tanh(p) + std::tanh(q)) / (2 * a); return (float)(at / std::sqrt(s - m * m)); }
  return (float)(at / std::tanh(at * g));
}
inline float mostDrive(int kind, bool bright) { return kind == D_FOLD && bright ? 18.f : 42.f; }                        // Fold turns a wave over again and again: from a table with more than 32 strong partials too much comes back down behind 18 dB

// ---------------------------------------------------------------- Drive
// One place in a sound where it is driven, one side or two. At every control point it is told where its two knobs stand by the end of the stretch, and goes there without a step.
//   0 dB is a wire, to the bit; up to 1.5 dB the bend comes in by and by. Mix is dry against driven, the dry one half a sample late as well, or the two would comb.
//   Behind the bend a high-pass at 10 Hz: a lopsided bend, or one that is fed with something lopsided, leaves something standing that would thump with every gate
struct Drive {
  float x1[2] = {0, 0}, X1[2] = {0, 0}, dc[2] = {0, 0}, db = 0, mix = 1, gain = 1, even = 1;                            // the last sample as it came, and as it went into the bend; what stands still in it; where the knobs were at the end of the last stretch
  static float most(float dB) { return dB > 0 ? std::min(dB, 60.f) : 0.f; }
  static float part(float m) { return m < 1 ? m > 0 ? m : 0.f : 1.f; }
  void set(int kind, float dB, float m) { *this = {}; db = most(dB); mix = part(m); gain = std::pow(10.f, db * .05f); even = evening(kind, gain); }                                                                                 // for a new voice: it begins where its knobs stand
  __attribute__((noinline)) void run(int kind, float *l, float *r, int n, float dB, float m, double R) {                // R: the rate this runs at. r may be nothing
#pragma clang fp reassociate(off) contract(off)
    if (n <= 0) return; dB = most(dB); m = part(m);
    while (n > 1 && std::fabs(dB - db) > 12) { const int h = n / 2; const float u = (float)h / (float)n; run(kind, l, r, h, db + (dB - db) * u, mix + (m - mix) * u, R); l += h; if (r) r += h; n -= h; }          // a leap goes there in smaller ones: from about 24 dB on, the curve below would first run the wrong way, and through 0
    float *side[2] = {l, r}; const int sides = r ? 2 : 1;
    if (db <= 0 && dB <= 0) { for (int c = 0; c < sides; c++) { const float v = side[c][n - 1]; x1[c] = X1[c] = std::fabs(v) < 1e6f ? v : 0; dc[c] = 0; } mix = m; return; }
    struct Way { float a, b, c; float at(float u) const { return __builtin_fmaf(__builtin_fmaf(u, c, b), u, a); } }; const bool still = dB == db && m == mix;                                                                          // through three heights: on a straight line a leap of 6 dB would be 1 dB too loud in the middle. A knob that stands is a constant and says so: the compiler fuses what it likes, and next to nothing is not nothing
    const auto way = [&](float from, float mid, float to) { return still ? Way{from, 0, 0} : Way{from, 4 * (mid - from) - (to - from), 2 * (to - from) - 4 * (mid - from)}; };
    float g1 = gain, e1 = even, gm = gain, em = even; if (dB != db) { g1 = std::pow(10.f, dB * .05f); e1 = evening(kind, g1); gm = std::sqrt(gain * g1); em = evening(kind, gm); }
    const auto in = [](float d) { return std::min(1.f, d * (1 / 1.5f)); }; const float mm = .5f * (mix + m), b0 = in(db), bm = in(.5f * (db + dB)), b1 = in(dB), s10 = (float)(62.83185307179586 / R), un = 1.f / (float)n;
    const Way G = way(gain, gm, g1), wire = way(1 - b0, 1 - bm, 1 - b1), dry = way(.5f * b0 * (1 - mix), .5f * bm * (1 - mm), .5f * b1 * (1 - m)), wet = way(b0 * mix * even, bm * mm * em, b1 * m * e1);
    for (int c = 0; c < sides; c++) { float X[65], y[64], last = x1[c], z = dc[c]; X[0] = X1[c];
      for (int o = 0; o < n; o += 64) { float *q = side[c] + o; const int k = std::min(64, n - o);
        for (int i = 0; i < k; i++) { q[i] = std::fabs(q[i]) < 1e6f ? q[i] : 0; X[i + 1] = q[i] * G.at((float)(o + i + 1) * un); }                         // what is no number, or can't be a sound, is nothing
        bent(kind, X + 1, y, k); X[0] = X[k];
        for (int i = 0; i < k; i++) { z = __builtin_fmaf(s10, y[i] - z, z); y[i] -= z; }
        for (int i = 0; i < k; i++) { const float u = (float)(o + i + 1) * un, v = q[i]; q[i] = __builtin_fmaf(wet.at(u), y[i], __builtin_fmaf(dry.at(u), v + last, wire.at(u) * v)); last = v; } }
      x1[c] = last; X1[c] = X[0]; dc[c] = std::fabs(z) < 1e-36f ? 0 : z; }
    db = dB; mix = m; gain = g1; even = e1;
  }
};

// ---------------------------------------------------------------- the half-band
// Between twice the rate and the rate of the app: two chains of four small all-passes, flat to 22 kHz, 99 dB down from 26 (of 96). For two samples in, the earlier one goes through chain B, the later one through A, and half their sum comes out.
// The other way round every sample goes through both, and the two answers come one after the other. The two sides run in step: left and right through A, left and right through B
struct Half {
  float z[5][4] = {};                                                  // what went into the first stage last time, then what came out of each
  typedef four::f4 f4;
  static f4 through(f4 v, f4 (&s)[5]) {
    static constexpr float A[4] = {.04063346f, .30075706f, .60952431f, .84922381f}, B[4] = {.15050513f, .46077450f, .73850384f, .94974278f};
    for (int i = 0; i < 4; i++) { const f4 y = four::mad((f4){A[i], A[i], B[i], B[i]}, v - s[i + 1], s[i]); s[i] = v; v = y; } s[4] = v; return v;
  }
  void open(f4 (&s)[5]) const { for (int i = 0; i < 5; i++) s[i] = four::load4(z[i]); }
  void shut(const f4 (&s)[5]) {                                        // what is no number doesn't stay; and once all of a chain is next to nothing it is nothing. Not one of its numbers by itself, and not at 1e-18: at the end of a sound that would leave other bits with every other cut
    f4 m = (f4)0.f; for (int i = 0; i < 5; i++) m = __builtin_elementwise_max(m, __builtin_elementwise_abs(s[i])); for (int i = 0; i < 5; i++) { const f4 v = ((m > 1e-36f) & (__builtin_elementwise_abs(s[i]) < 1e18f)) ? s[i] : (f4)0.f; std::memcpy(z[i], &v, sizeof v); } }
  __attribute__((noinline)) void down(const float *l, const float *r, float *L, float *Rr, int n) {                     // n samples come out, 2 n go in. The same place may be both. One side: r is l, Rr is L
#pragma clang fp reassociate(off) contract(off)
    f4 s[5]; open(s); for (int i = 0; i < n; i++) { const f4 v = through((f4){l[2 * i + 1], r[2 * i + 1], l[2 * i], r[2 * i]}, s); L[i] = .5f * (v.x + v.z); Rr[i] = .5f * (v.y + v.w); } shut(s);
  }
  __attribute__((noinline)) void up(const float *l, const float *r, float *L, float *Rr, int n) {                       // n samples go in, 2 n come out, in another place
#pragma clang fp reassociate(off) contract(off)
    f4 s[5]; open(s); for (int i = 0; i < n; i++) { const f4 v = through((f4){l[i], r[i], l[i], r[i]}, s); L[2 * i] = v.x; Rr[2 * i] = v.y; L[2 * i + 1] = v.z; Rr[2 * i + 1] = v.w; } shut(s);
  }
};

// ---------------------------------------------------------------- jumps and corners
// A wave that jumps, or whose slope jumps, folds as badly as a bend. Four samples round the place are put right: y += J · step(t) + C · corner(t)
//   t: how many samples ago it happened (below 0: it is still to come), at the rate this runs at; J: height after less height before; C: slope after less slope before, per sample
inline float step(float t) {
  if (t < 0) { if (t <= -2) return 0; if (t < -1) { t += 2; t *= t; return t * t * (1.f / 24); } return .5f + t * (2.f / 3 + t * t * (-1.f / 3 - t * .125f)); }
  if (t >= 2) return 0; if (t >= 1) { t = 2 - t; t *= t; return t * t * (-1.f / 24); } return -.5f + t * (2.f / 3 + t * t * (-1.f / 3 + t * .125f));
}
inline float corner(float t) { t = std::fabs(t); if (t >= 2) return 0; if (t >= 1) { t = 2 - t; const float q = t * t; return q * q * t * (1.f / 120); } return 7.f / 30 + t * (-.5f + t * (1.f / 3 + t * t * (-1.f / 12 + t * .025f))); }
// how many samples it is from the nearest start of a turn: p the place in the turn, 0 to 1, `speed` in turns a sample. So nobody has to look ahead: the place says what is still to come
inline float sinceTurn(float p, float speed) { return (p < .5f ? p : p - 1) / speed; }
inline float square(float p, float speed) { const float h = p < .5f ? p + .5f : p - .5f; return (p < .5f ? 1.f : -1.f) + 2 * (step(sinceTurn(p, speed)) - step(sinceTurn(h, speed))); }                                          // up at 0, down at a half; to a quarter of the rate
}
