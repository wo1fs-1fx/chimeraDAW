// LEVIATHAN's tables. A table is a way through up to 256 single waves, its places, from one sound to another: a knob goes along it, and
// between two places it is a straight line. A place is kept as what it is made of, the partials 1 to 1023 with how strong each is and where it
// starts, and out of those ten copies are woven, each with half as many partials as the one before. A note reads the richest copy whose partials
// all stay under half the rate, so nothing folds back, however high it goes.
//
// Between the samples of a copy a curve through four of them is read (a cubic B-spline). It is soft and takes a little off the top, always the
// same little, so the copies are woven that much brighter and what comes out is flat.
//
// Off the audio thread: `ours` has the 36 tables that come with the app, all of them formulas; `build` makes a table out of any partials, `ofWaves` out of waves somebody brings along. Whoever
// holds the pointer holds the table, and two who ask for the same one get the same one. On the audio thread: `copyFor`, `reading`, `value`,
// `valueSlope`, `sum4`. They wait for nobody, take no memory, and no pitch, place or phase makes them read outside of a table.
#pragma once
#include <Accelerate/Accelerate.h>
#include <algorithm>
#include <arm_neon.h>
#include <array>
#include <cmath>
#include <cstdint>
#include <memory>
#include <mutex>
#include <string>
#include <vector>

namespace ch::levi {

constexpr int COPIES = 10, LONG = 4096, PARTIALS = 1023, FRAME = 13096;         // copy l: partials 1 .. 1023 >> l; one sample more before, three behind; FRAME floats for one place
constexpr int MOST_PLACES = 256;
constexpr int copySize(int l) { return std::clamp(2 * LONG >> l, 256, LONG); }    // how many samples a copy has: eight and more for each wave of its highest partial, or that one comes back as a wrong note. Only the first has four, for notes under 47 Hz
constexpr int copyParts(int l) { return PARTIALS >> l; }                          // and how many partials
inline constexpr std::array<int, COPIES + 1> COPY_AT = [] { std::array<int, COPIES + 1> at{}; at[0] = 1; for (int l = 0; l < COPIES; l++) at[l + 1] = at[l] + copySize(l) + 4; return at; }();          // where the sample 0 of a copy lies among the FRAME floats of its place
static_assert(COPY_AT[COPIES] == FRAME + 1);
// A lean table: the richest copy of every place, and the small ones from the fifth on. It is for a wave that stays so low, whatever is played, that it never reads another one (a growl that was taken from a sound, 256 places long): with it such a table takes 6 MB instead of 13. Who asks it for one of the three it hasn't gets the fifth, which is duller but never wrong
constexpr int LEAN = FRAME - copySize(1) - copySize(2) - copySize(3) - 12;

struct Table { uint64_t mark = 0; std::string name; int places = 1, hop = FRAME; std::vector<float> data;          // hop: from one place to the next
           // mark: out of the partials, never 0. Two tables with the same mark are the same to the last bit
  std::vector<float> speed;                                                     // of every place: the steepest slope of its copy 6, the one with 15 partials (`fastest`)
  bool lean() const { return hop != FRAME; } int fit(int l) const { return lean() && l > 0 && l < 4 ? 4 : l; }          // fit: the copy that is there for the one that is asked for
  static int at(int l, bool lean) { return COPY_AT[(size_t)l] - (lean && l > 0 ? l < 4 ? COPY_AT[(size_t)l] - COPY_AT[0] : FRAME - LEAN : 0); }          // where it begins in its place. A lean one gives the first for one it hasn't: nobody ever reads outside of a table
  const float *copy(int place, int l) const { return data.data() + (size_t)place * (size_t)hop + at(l, lean()); } };          // [-1 .. samples + 2] may be read

// What one place is made of: partial h is a[h] * cos(2 pi h * phase + ph[h]). A quarter turn back, ph = -pi/2, is a sine that starts upward. [0] unused
struct Partials { float a[PARTIALS + 1], ph[PARTIALS + 1]; };

// ---------------------------------------------------------------- partials in 32 bits
// Every table goes through this form on its way, so one that comes back out of its file is the same to the last bit as the one that went in. Upper half: how
// strong, in steps of .003 dB down to -168 dB, 0 for nothing at all. Lower half: where it starts, in 65536ths of a turn.
inline uint32_t packed(double a, double ph) {
  if (!(a > 0x1p-28) || !std::isfinite(a) || !std::isfinite(ph)) return 0; const long s = std::lround(2048 * (std::log2(a) + 28)); if (s < 1) return 0;
  ph /= 2 * M_PI; return (uint32_t)std::min(s, 65535l) << 16 | ((uint32_t)std::lround((ph - std::floor(ph)) * 65536) & 65535u); }
inline void unpacked(uint32_t w, float &a, float &ph) { a = w >> 16 ? (float)std::exp2((w >> 16) / 2048. - 28) : 0.f; ph = (float)((w & 65535u) * (2 * M_PI / 65536)); }

// All places of a table, each as loud as a sine of 1. What lies more than 80 dB under the loudest is silence: the last breath of a sound is no roar. A place that is that loud already is left as it is, or a table would change a little each time it is saved. A line of a song names a table by the mark of these words, so neither may ever change.
// even = false: a table that was taken from a sound. Its loudest place is as loud as a sine of 1, and all others stay as much quieter as they were: how a growl swells and dies is part of it
inline std::vector<uint32_t> packed(const std::vector<Partials> &places, bool even = true) {
  std::vector<uint32_t> w; w.reserve(places.size() * PARTIALS); const auto strength = [](const Partials &q) { double e = 0; for (int h = 1; h <= PARTIALS; h++) if (std::isfinite(q.a[h]) && std::isfinite(q.ph[h])) e += (double)q.a[h] * q.a[h]; return e; }; double most = 0; for (const Partials &q : places) most = std::max(most, strength(q));
  for (const Partials &q : places) {
    const double e = even ? strength(q) : most, g = std::fabs(e - 1) < 4e-4 ? 1 : e > 1e-8 * most ? 1 / std::sqrt(e) : 0; for (int h = 1; h <= PARTIALS; h++) w.push_back(packed(std::fabs((double)q.a[h]) * g, q.a[h] < 0 ? q.ph[h] + M_PI : q.ph[h])); }
  return w; }
inline std::vector<Partials> unpacked(const std::vector<uint32_t> &w) { std::vector<Partials> all(w.size() / PARTIALS); for (size_t p = 0; p < all.size(); p++) for (int h = 1; h <= PARTIALS; h++) unpacked(w[p * PARTIALS + (size_t)h - 1], all[p].a[h], all[p].ph[h]); return all; }
inline uint64_t markOf(const std::vector<uint32_t> &w) { uint64_t m = 0x9E3779B97F4A7C15ull ^ w.size(); for (uint32_t x : w) { m = (m ^ x) * 0xD6E8FEB86659FD93ull; m ^= m >> 32; } return m ? m : 1; }

// ---------------------------------------------------------------- weaving
namespace tab {                                                                 // what only this file needs, so that none of its names is in anybody's way
// Where waves are made of partials and taken apart again: only while a table is made, never on the audio thread
struct alignas(64) Loom {
  double re[8192], im[8192], x[16384], sine[16384], lift[COPIES][PARTIALS + 1]; FFTSetupD wheel = vDSP_create_fftsetupD(14, kFFTRadix2);          // sine: one cycle of it, for the shapes that are made of sines; lift: what the curve of a copy takes off every partial
  Loom() { const int n = 16384; for (int i = 0; i < n; i++) x[i] = 2 * M_PI * i / n; vvsin(sine, x, &n); for (int l = 0; l < COPIES; l++) for (int h = 1; h <= copyParts(l); h++) { const double z = M_PI * h / copySize(l), s = std::sin(z) / z; lift[l][h] = 1 / (s * s * s * s); } } ~Loom() { vDSP_destroy_fftsetupD(wheel); } Loom(const Loom &) = delete; Loom &operator=(const Loom &) = delete;
  __attribute__((noinline)) void weave(int bits) { DSPDoubleSplitComplex z{re, im}; vDSP_fft_zripD(wheel, &z, 1, (vDSP_Length)bits, kFFTDirection_Inverse); vDSP_ztocD(&z, 1, (DSPDoubleComplex *)x, 2, (vDSP_Length)1 << (bits - 1)); }          // re, im hold half of every partial from 0 to samples/2 - 1: the wave comes out in x
  __attribute__((noinline)) void unpick(int bits, Partials &q) {                // and back: x holds one cycle of 2^bits samples, q gets its partials
    DSPDoubleSplitComplex z{re, im}; vDSP_ctozD((const DSPDoubleComplex *)x, 2, &z, 1, (vDSP_Length)1 << (bits - 1)); vDSP_fft_zripD(wheel, &z, 1, (vDSP_Length)bits, kFFTDirection_Forward);
    const double n = 1 << bits; for (int h = 1; h <= PARTIALS; h++) { q.a[h] = (float)(std::hypot(re[h], im[h]) / n); q.ph[h] = (float)std::atan2(im[h], re[h]); } } };
}

// ---------------------------------------------------------------- reading
struct Reading { const float *a, *b; float mix; int l; };                            // two places and how far between them, one copy

// The richest copy for a pitch: all its partials stay under half of the rate R. hz: the highest that reads it; speed: how many times faster than the note the reading point goes at its fastest, 1 without a warp
inline int copyFor(float hz, float speed, float R) { const double top = std::fabs((double)hz * speed); int l = 0; while (l < COPIES - 1 && !(copyParts(l) * top <= .5 * R)) l++; return l; }
// How many times faster than the note a reading point may go at most: the last copy is a bare sine, and past this a sine folds back as well. For Sync that is the highest ratio; for FM see `fastest`
inline float mostSpeed(float hz, float R) { return std::max(1.f, .3f * R / std::max(std::fabs(hz), 1.f)); }

// travel: 0 is the first place of the table, 1 the last; beyond them it stays there
inline Reading reading(const Table &t, float travel, int l) {
  const float x = (travel > 0 ? std::min(travel, 1.f) : 0.f) * (float)(t.places - 1); const int k = std::max(std::min((int)x, t.places - 2), 0); l = t.fit(std::clamp(l, 0, COPIES - 1)); return {t.copy(k, l), t.copy(std::min(k + 1, t.places - 1), l), x - (float)k, l}; }

// FM reads one table and moves the reading point of another by it: how steep the one that moves can get here, per cycle, in its copy 6. With k = fastest * (its pitch / the pitch) it goes no deeper than (mostSpeed - 1) / k; the one that is moved is read from copyFor(hz, 1 + depth * k, R), the one that moves from
// the poorer of copy 6 and copyFor(its pitch, 3, R). All of that is known before anything sounds, and up to C7 what folds back stays 60 dB under a saw, and 50 under a table that is all top
inline float fastest(const Table &t, float travel) { const float x = (travel > 0 ? std::min(travel, 1.f) : 0.f) * (float)(t.places - 1); const int k = std::max(std::min((int)x, t.places - 2), 0); const float a = t.speed[(size_t)k]; return a + (t.speed[(size_t)std::min(k + 1, t.places - 1)] - a) * (x - (float)k); }

namespace tab {
// The four samples round a phase, both places mixed. f: how far behind the second of the four
inline float32x4_t around(const Reading &s, double phase, float &f) {
  phase -= std::floor(phase); const double x = (phase >= 0 && phase <= 1 ? phase : 0) * copySize(s.l); const int i = (int)x; f = (float)(x - i); const float32x4_t a = vld1q_f32(s.a + i - 1); return vfmaq_n_f32(a, vsubq_f32(vld1q_f32(s.b + i - 1), a), s.mix); }

inline float curve1(float32x4_t x, float f) { return vaddvq_f32(vmulq_f32(x, vfmaq_n_f32(float32x4_t{1, 4, 1, 0}, vfmaq_n_f32(float32x4_t{-3, 0, 3, 0}, vfmaq_n_f32(float32x4_t{3, -6, 3, 0}, float32x4_t{-1, 3, -3, 1}, f), f), f))) * (1.f / 6); }
}
// The wave at a phase in cycles, and how steep it is there (per cycle)
inline float value(const Reading &s, double phase) { float f; const float32x4_t x = tab::around(s, phase, f); return tab::curve1(x, f); }
inline void valueSlope(const Reading &s, double phase, float &v, float &slope) {
  float f; const float32x4_t x = tab::around(s, phase, f); v = tab::curve1(x, f); slope = vaddvq_f32(vmulq_f32(x, vfmaq_n_f32(float32x4_t{-3, 0, 3, 0}, vfmaq_n_f32(float32x4_t{6, -12, 6, 0}, float32x4_t{-3, 9, -9, 3}, f), f))) * (float)copySize(s.l) * (1.f / 6); }

// ---------------------------------------------------------------- building
// Off the audio thread. Null for no places, or for more than 256
inline std::shared_ptr<const Table> build(const std::string &name, const std::vector<Partials> &places, bool even = true, bool lean = false) {
  if (places.empty() || places.size() > (size_t)MOST_PLACES) return nullptr; const std::vector<uint32_t> words = packed(places, even); auto t = std::make_shared<Table>(); auto w = std::make_unique<tab::Loom>(); const size_t n = places.size();
  t->name = name; t->places = (int)n; t->mark = markOf(words); t->hop = lean ? LEAN : FRAME; t->data.assign(n * (size_t)t->hop, 0.f); t->speed.assign(n, 0.f); double re[PARTIALS + 1], im[PARTIALS + 1];
  for (size_t p = 0; p < n; p++) {
    for (int h = 1; h <= PARTIALS; h++) { float a, ph; unpacked(words[p * PARTIALS + (size_t)h - 1], a, ph); re[h] = .5 * a * std::cos((double)ph); im[h] = .5 * a * std::sin((double)ph); }
    for (int l = 0; l < COPIES; l++) { if (t->fit(l) != l) continue;
      const int N = copySize(l), top = copyParts(l); std::fill(w->re, w->re + N / 2, 0.); std::fill(w->im, w->im + N / 2, 0.); for (int h = 1; h <= top; h++) { w->re[h] = re[h] * w->lift[l][h]; w->im[h] = im[h] * w->lift[l][h]; }
      w->weave(31 - __builtin_clz((unsigned)N)); float *o = t->data.data() + p * (size_t)t->hop + Table::at(l, lean); for (int i = 0; i < N; i++) o[i] = (float)w->x[i]; o[-1] = o[N - 1]; for (int i = 0; i < 3; i++) o[N + i] = o[i]; }
    const Reading here{t->copy((int)p, 6), t->copy((int)p, 6), 0, 6}; float v, s; for (int i = 0; i < 512; i++) { valueSlope(here, i / 512., v, s); t->speed[p] = std::max(t->speed[p], std::fabs(s) * 1.005f); } }
  return t; }

// Out of waves somebody brings along: `size` samples for each place, one place behind the other. Serum and nearly everybody else writes 2048 of them; a single wave may have any number. They keep how loud they are against each other
constexpr int WAVE = 2048, LONGEST_WAVE = 1 << 14; static_assert(PARTIALS == WAVE / 2 - 1);
inline std::shared_ptr<const Table> ofWaves(const std::string &name, const float *x, int places, bool lean = false, int size = WAVE) {
  if (places < 1 || places > MOST_PLACES || size < 8 || size > LONGEST_WAVE) return nullptr; auto w = std::make_unique<tab::Loom>(); std::vector<Partials> all((size_t)places); const int top = std::min(PARTIALS, (size - 1) / 2); const bool two = !(size & (size - 1));
  for (int p = 0; p < places; p++) { Partials &q = all[(size_t)p]; for (int i = 0; i < size; i++) { const float v = x[(size_t)p * (size_t)size + (size_t)i]; w->x[i] = std::isfinite(v) ? v : 0; } if (two) w->unpick(31 - __builtin_clz((unsigned)size), q);
    else for (int h = 1; h <= top; h++) { double re = 0, im = 0, c = 1, z = 0; const double cs = std::cos(2 * M_PI * h / size), sn = std::sin(2 * M_PI * h / size); for (int i = 0; i < size; i++) { re += w->x[i] * c; im -= w->x[i] * z; const double k = c * cs - z * sn; z = c * sn + z * cs; c = k; } q.a[h] = (float)(2 * std::hypot(re, im) / size); q.ph[h] = (float)std::atan2(im, re); }
    for (int h = top + 1; h <= PARTIALS; h++) q.a[h] = q.ph[h] = 0; } return build(name, all, false, lean); }

// ---------------------------------------------------------------- ours
namespace tab {
inline double hump(double h, double middle, double width) { const double z = std::log2(h / middle) / width; return std::exp(-.5 * z * z); }          // a bell over the octaves

// All partials at once: how strong each is, and they start together as sines; or both
template <class A> inline void sines(Partials &q, A &&a) { for (int h = 1; h <= PARTIALS; h++) { q.a[h] = (float)a((double)h); q.ph[h] = (float)(-M_PI / 2); } }
template <class A, class B> inline void turned(Partials &q, A &&a, B &&ph) { for (int h = 1; h <= PARTIALS; h++) { q.a[h] = (float)a((double)h); q.ph[h] = (float)std::remainder(ph((double)h), 2 * M_PI); } }
// A shape made point by point (p: 0 .. 1), then taken apart; and one that is the sine of something, i counting 8192 points
template <class F> inline void points(Loom &w, Partials &q, int bits, F &&f) { const int n = 1 << bits; for (int i = 0; i < n; i++) w.x[i] = f(i / (double)n + .5 / 16384); w.unpick(bits, q); }
template <class F> inline void folded(Loom &w, Partials &q, F &&f) { const int n = 8192; for (int i = 0; i < n; i++) w.x[i] = f(i); vvsin(w.x, w.x, &n); w.unpick(13, q); }

// A mouth: six vowels on the way from oo to ee, three humps each. size: of the throat; note: where partial 1 is, in Hz; sharp: how narrow the humps are
inline void vowels(Partials &q, double p, double size, double note, double sharp) {
  static constexpr double V[6][3] = {{300, 870, 2240}, {570, 840, 2410}, {640, 1190, 2390}, {730, 1090, 2440}, {530, 1840, 2480}, {270, 2290, 3010}}, LOUD[3] = {1, .7, .35}, Q[3] = {5, 9, 12}; const double u = p * 5; const int k = std::min(4, (int)u); double at[3]; for (int i = 0; i < 3; i++) at[i] = V[k][i] * std::pow(V[k + 1][i] / V[k][i], u - k) * size;
  sines(q, [&](double h) { double a = .02; for (int i = 0; i < 3; i++) { const double x = h * note / at[i], z = Q[i] * sharp * (x - 1 / x); a += LOUD[i] / std::sqrt(1 + z * z); } return a * std::pow(h, -.35); }); }

// BEHEMOTH's shapes as they are in engine/beasts.h, with all 1023 partials
inline double fallingSaw(double x) { return 1 - 2 * (x - std::floor(x)); }
inline double between(double a, double b, double u) { return a + (b - a) * u; }
inline double tooth(uint32_t lane, uint32_t k, uint32_t r) { uint32_t h = k * 747796405u + lane * 2891336453u + r * 277803737u + 0x9E3779B9u; h = ((h >> ((h >> 28u) + 4u)) ^ h) * 277803737u; h = (h >> 22u) ^ h; return (h & 0xFFFFFF) / 16777216.; }
inline double soft(double x) { x = std::clamp(x, -4.97, 4.97); const double y = x * x; return x * (135135 + y * (17325 + y * (378 + y))) / (135135 + y * (62370 + y * (3150 + y * 28))); }

// The tables that come with the app, in the order in which they are shown. turned: every partial starts h/2 ln h later, at all places the same. Then the wave has no single high peak, and a drive behind it has something to choose from.
// The way is a straight line between places, so a long way has more of them: next to each other no two are so different that more than .9 dB is lost halfway (Chain alone: 1.3)
struct OurTable { const char *group, *name; int places; bool turned; void (*at)(double p, Loom &w, Partials &q); };          // p: 0 at the first place, 1 at the last; h: a partial
inline constexpr OurTable OURS[] = {
  {"Plain", "Sine to Saw", 33, false, [](double p, Loom &, Partials &q) { const double top = 1.5 * std::exp2(9.5 * p); sines(q, [&](double h) { return std::exp(-(h - 1) / top) / h; }); }},
  {"Plain", "Sine to Square", 33, false, [](double p, Loom &, Partials &q) { const double top = 1.5 * std::exp2(9.5 * p); sines(q, [&](double h) { return (int)h & 1 ? std::exp(-(h - 1) / top) / h : 0; }); }},
  {"Plain", "Saw to Square", 33, false, [](double p, Loom &, Partials &q) { sines(q, [&](double h) { return ((int)h & 1 ? 1 : 1 - p) / h; }); }},
  {"Plain", "Pulse, Wide to Thin", 65, false, [](double p, Loom &, Partials &q) { const double w = .5 - .47 * p; turned(q, [&](double h) { return std::sin(M_PI * h * w) / h; }, [&](double h) { return -M_PI * h * w; }); }},          // a saw less the same saw a little later
  {"Plain", "Two Saws", 33, false, [](double p, Loom &, Partials &q) { turned(q, [&](double h) { return std::cos(M_PI / 2 * h * p) / h; }, [&](double h) { return -M_PI / 2 * (1 + h * p); }); }},          // and that one added
  {"Teeth", "Nine Teeth", 33, true, [](double p, Loom &, Partials &q) { const double e = 2 * std::pow(30, p); sines(q, [&](double h) { return std::pow(h, -.7) * (.05 + std::pow(std::fabs(std::cos(M_PI * h / 9)), e)); }); }},          // from all partials to every ninth
  {"Teeth", "Rake", 65, true, [](double p, Loom &, Partials &q) { const double m = 2 + 10 * p; sines(q, [&](double h) { return std::pow(h, -.75) * (.16 + std::pow(std::cos(M_PI * h / m), 12)); }); }},          // groups m apart
  {"Teeth", "Wolf Jaw", 65, true, [](double p, Loom &, Partials &q) { const auto row = [](double x) { const double c = std::cos(x) * std::cos(x); return .12 + c * c; }; sines(q, [&](double h) { return std::pow(h, -.7) * row(M_PI * h / (3 + 2 * p)) * row(M_PI * h / (7 - 2 * p)); }); }},          // two rows that pass each other
  {"Teeth", "Tin Comb", 65, true, [](double p, Loom &, Partials &q) { const double w = .06 + .19 * p; sines(q, [&](double h) { return (int)h & 1 ? std::pow(h, -.6) * std::sin(M_PI * h * w) : 0; }); }},
  {"Teeth", "Bristles", 33, true, [](double p, Loom &, Partials &q) { const double m = std::exp2(2 + 5 * p); sines(q, [&](double h) { return (h == 1) + .5 * std::pow(h, -.1) * hump(h, m, .8); }); }},          // the note, and a brush that goes up
  {"Throats", "Old Man", 33, true, [](double p, Loom &, Partials &q) { const double m = std::exp2(1 + 5 * p); sines(q, [&](double h) { return (1 + 9 * hump(h, m, .35)) / h; }); }},
  {"Throats", "Deep Vowels", 33, false, [](double p, Loom &, Partials &q) { vowels(q, p, .7, 55, 1); }},
  {"Throats", "Wide Vowels", 33, false, [](double p, Loom &, Partials &q) { vowels(q, p, 1.5, 55, 1.8); }},
  {"Throats", "Bullfrog", 33, false, [](double p, Loom &, Partials &q) { const double lo = std::exp2(1 + 2 * p), hi = std::exp2(6 - 2.5 * p); sines(q, [&](double h) { return std::pow(h, -.9) * (.4 + 6 * hump(h, lo, .3) + 9 * hump(h, hi, .25)); }); }},          // two humps that meet
  {"Folds", "Fold of a Sine", 65, false, [](double p, Loom &w, Partials &q) { const double g = .6 * std::pow(30, p); folded(w, q, [&](int i) { return g * w.sine[2 * i]; }); }},
  {"Folds", "Fold of Two", 65, false, [](double p, Loom &w, Partials &q) { const double g = .6 * std::pow(20, p); folded(w, q, [&](int i) { return g * (w.sine[2 * i] + .6 * w.sine[4 * i & 16383]); }); }},
  {"Folds", "Tight Knot", 33, false, [](double p, Loom &w, Partials &q) { folded(w, q, [&](int i) { return 2 * M_PI * i / 8192 + 6 * p * p * w.sine[6 * i & 16383]; }); }},          // every third partial is missing
  {"Folds", "Torn Paper", 65, false, [](double p, Loom &w, Partials &q) { const double r = std::exp2(3 * p); const int n = 8192; for (int i = 0; i < n; i++) w.x[i] = 2 * M_PI * r * i / n; vvsin(w.x, w.x, &n); for (int i = 0; i < n; i++) w.x[i] *= .5 + .5 * w.sine[(i + 4096) & 16383]; w.unpick(13, q); }},          // a sine that is torn off and begins again
  {"Metal", "Cracked Bell", 33, false, [](double p, Loom &, Partials &q) { sines(q, [](double h) { return h == 1 ? .15 : 0; }); for (int h : {5, 10, 12, 15, 20, 25, 27, 30, 42, 54}) q.a[h] = (float)std::pow(10. / h, 1.6 - 1.4 * p); }},
  {"Metal", "Train Rail", 33, true, [](double p, Loom &, Partials &q) { sines(q, [&](double h) { return .5 * (h == 1) + std::pow(h, -.5) * (((int)h % 7 == 0) * (1 - p) + ((int)h % 11 == 0) * p); }); }},
  {"Air", "Organ Pipes", 33, false, [](double p, Loom &, Partials &q) {                                                                             // the drawbars in four pulls: flute, warm, church, everything
    static constexpr struct { int h; double pull[4]; } BARS[] = {{1, {1, 1, 1, .9}}, {2, {.12, .5, .7, .9}}, {3, {.3, .1, .6, .8}}, {4, {0, .35, .5, .8}}, {6, {0, 0, .3, .6}}, {8, {0, .1, .25, .7}}, {10, {0, 0, .1, .4}}, {12, {0, 0, .1, .45}}, {16, {0, 0, .05, .5}}};
    const double u = p * 3; const int k = std::min(2, (int)u); sines(q, [](double) { return 0; }); for (const auto &b : BARS) q.a[b.h] = (float)between(b.pull[k], b.pull[k + 1], u - k); }},
  {"Air", "Breath of Partials", 33, true, [](double p, Loom &, Partials &q) { sines(q, [&](double h) { const double c = .5 + .5 * std::cos(2 * M_PI * ((1 + (int)h % 2) * p + .6180339887 * h)); return std::pow(h, -.8) * c * c + .25 * (h == 1); }); }},          // each partial comes and goes by itself
  {"Wrecks", "Ship Engine", 33, false, [](double p, Loom &, Partials &q) { const double top = 3 * std::exp2(5 * p); sines(q, [&](double h) { return (h == 2 ? 1.9 : 1) * std::pow(h, -.8) * std::exp(-(h - 1) / top); }); }},
  {"Wrecks", "Gravel", 33, false, [](double p, Loom &, Partials &q) { const auto r = [](double h) { const double x = .6180339887 * h * h; return h == 1 ? 0 : 2 * (x - std::floor(x)) - 1; }; turned(q, [&](double h) { return std::pow(h, -.7) * std::pow(10, -.6 * p * std::fabs(r(h))); }, [&](double h) { return M_PI * (p * r(h) - .5); }); }},          // the same notes in other places: another shape for the drive
  {"Behemoth", "Fangs", 16, false, [](double p, Loom &w, Partials &q) { const double thin = .5 - .44 * std::clamp(p * 2 - 1, 0., 1.); points(w, q, 14, [&](double x) { return p < .5 ? between(fallingSaw(x), x < .5 ? .8 : -.8, p * 2) : ((x < thin) - thin) * (1.6 + 1.8 * (p * 2 - 1)); }); }},          // saw, square, thin pulse
  {"Behemoth", "Chain", 61, false, [](double p, Loom &w, Partials &q) { const double r = 1 + 7 * p * p + p; points(w, q, 14, [&](double x) { const double c = x * x * x; return fallingSaw(x * r) * (1 - c * c); }); }},          // a saw pulled back to the start before it has finished
  {"Behemoth", "Maw", 16, false, [](double p, Loom &, Partials &q) {
    static constexpr double V[5][4] = {{730, 1090, 2440, 3400}, {530, 1840, 2480, 3500}, {270, 2290, 3010, 3600}, {570, 840, 2410, 3300}, {300, 870, 2240, 3200}}, LOUD[5][4] = {{1, .72, .34, .16}, {1, .58, .42, .20}, {1, .46, .42, .24}, {1, .66, .20, .10}, {1, .52, .13, .08}};
    const double v = p * 3.999; const int i = (int)v; sines(q, [&](double h) { double a = 0; for (int k = 0; k < 4; k++) { const double c = V[i][k] * std::pow(V[i + 1][k] / V[i][k], v - i), z = (h * 55 - c) / (60 + .075 * c); a += between(LOUD[i][k], LOUD[i + 1][k], v - i) * std::exp(-.5 * z * z); } return std::pow(h, -.85) * .12 + a * std::pow(h, -.25); }); }},
  {"Behemoth", "Grinder", 16, false, [](double p, Loom &w, Partials &q) { points(w, q, 12, [&](double x) { return std::sin(2 * M_PI * x + 7.5 * p * std::sin(6 * M_PI * x) + 1.1 * p * std::sin(16 * M_PI * x)); }); }},
  {"Behemoth", "Rust", 16, false, [](double p, Loom &w, Partials &q) { points(w, q, 12, [&](double x) { return std::sin(M_PI / 2 * ((1 + 8.5 * p) * std::sin(2 * M_PI * x) + .35 * p)); }); }},          // folded over and over
  {"Behemoth", "Siren", 16, false, [](double p, Loom &, Partials &q) { const double c = 1 + 46 * p * p; sines(q, [&](double h) { const double z = (h - c) / (.9 + .1 * c); return std::pow(h, -1.05) + 1.3 * std::exp(-.5 * z * z) * std::pow(c, -.35); }); }},
  {"Behemoth", "Bones", 16, false, [](double p, Loom &, Partials &q) { sines(q, [&](double h) { return std::pow(h, -.85) * std::fabs(std::cos(M_PI * h * (.018 + .27 * p))) * ((int)h & 1 ? 1 : .55); }); }},
  {"Behemoth", "Static", 16, false, [](double p, Loom &w, Partials &q) { const double steps = 64 - 56 * p, bits = 8 - 6.4 * p; points(w, q, 14, [&](double x) { x = std::floor(x * steps) / steps; return std::round((.6 * fallingSaw(x) + .4 * std::sin(4 * M_PI * x)) * bits) / bits; }); }},          // too few steps, too few bits
  {"Behemoth", "Choir", 16, false, [](double p, Loom &, Partials &q) { static constexpr int ON[8] = {1, 2, 3, 4, 6, 8, 12, 16}; sines(q, [](double) { return 0; }); for (int k = 0; k < 8; k++) q.a[ON[k]] = (float)(.5 + .5 * std::cos(3 * M_PI * (k / 8. - p)) + .4 * !k); }},
  {"Behemoth", "Talons", 61, false, [](double p, Loom &w, Partials &q) { const int n = 16384; for (int i = 0; i < n; i++) w.x[i] = 2 * M_PI * (1 + 15 * p) * (i + .5) / n; vvcos(w.x, w.x, &n); for (int i = 0; i < n; i++) w.x[i] = (1 - (i + .5) / n) * w.x[i] * 1.5 - .35; w.unpick(14, q); }},          // a resonance that isn't a filter
  {"Behemoth", "Abyss", 16, false, [](double p, Loom &w, Partials &q) { points(w, q, 14, [&](double x) { const double s = std::sin(2 * M_PI * x), tri = x < .25 ? 4 * x : x < .75 ? 2 - 4 * x : 4 * x - 4; return p < .5 ? between(s, tri, p * 2) : between(tri, .75 * soft(2.2 * tri + .5 * s), p * 2 - 1); }); }},
  {"Behemoth", "Scrap", 16, false, [](double p, Loom &, Partials &q) { const double u = p * 5; const uint32_t i = (uint32_t)u; turned(q, [&](double h) { const double a = between(tooth(5, (uint32_t)h, i), tooth(5, (uint32_t)h, i + 1), u - i); return h > 90 ? 0 : std::pow(h, -.62) * a * a; }, [](double h) { return 2 * M_PI * tooth(6, (uint32_t)h, 1); }); }}};
}
using tab::OURS; constexpr int NOURS = (int)std::size(OURS); static_assert(NOURS == 36);

// The partials of one of ours at all its places, before anything is evened out
inline std::vector<Partials> ourPartials(int which) {
  const tab::OurTable &o = OURS[which]; auto w = std::make_unique<tab::Loom>(); std::vector<Partials> all((size_t)o.places); for (int i = 0; i < o.places; i++) { Partials &q = all[(size_t)i]; o.at(i / (double)(o.places - 1), *w, q); if (o.turned) for (int h = 2; h <= PARTIALS; h++) q.ph[h] = (float)std::remainder(q.ph[h] - .5 * h * std::log((double)h), 2 * M_PI); } return all; }

inline bool isOurs(const std::string &name) { for (const auto &o : OURS) if (name == o.name) return true; return false; }
// One of ours by its name; null if there is none of that name. It is made when it is first asked for, stays as long as somebody holds it, and who asks while it is being made waits for it instead of making a second one
inline std::shared_ptr<const Table> ours(const std::string &name) {
  struct Shelf { std::mutex busy; std::weak_ptr<const Table> table; }; static Shelf *const shelf = new Shelf[NOURS];          // it is never taken down: somebody may still ask while the app ends
  for (int i = 0; i < NOURS; i++) if (name == OURS[i].name) { std::lock_guard<std::mutex> one(shelf[i].busy); std::shared_ptr<const Table> t = shelf[i].table.lock(); if (!t) shelf[i].table = t = build(name, ourPartials(i)); return t; } return nullptr; }

// ---------------------------------------------------------------- four copies at once
// The phase of a copy at sample i of a run is phase + step*i + bow*i*i/2, in cycles; after n samples it goes on from phase + step*n + bow*n*n/2 with the step step + bow*n.
// A copy that goes faster than .45 of the rate becomes quieter, and at half the rate it is silent: even its lowest partial would come back as another note
inline float hush(double step) { const double x = 10 - 20 * std::fabs(step); return x > 0 ? (float)std::min(x, 1.) : 0.f; }

// One sample after the other: slow and easy to read. It stays, and tests/tables.cpp holds the quick one against it
inline void plain4(const Reading *s, const double *phase, const double *step, const double *bow, const float *left, const float *right, float *L, float *R, int n) {
  for (int k = 0; k < 4; k++) for (int i = 0; i < n; i++) { const float v = value(s[k], phase[k] + step[k] * i + .5 * bow[k] * i * i) * hush(step[k]); L[i] += v * left[k]; R[i] += v * right[k]; } }

namespace tab {
// Where four copies stand and how fast they go, in 2^-32 of a table sample, so that nothing is lost however long a note lasts. f: the part behind the point of four samples side by side, df and ddf: what it grows by from four to four
struct Strands {
  uint64_t at[4], step[4], bow[4]; uint32x4_t f[4], df[4], ddf[4];
  template <int k> void starts(uint32x4_t p, uint32x4_t d, uint32x4_t b, uint32x4_t d4, uint32x4_t b4) { static constexpr uint32_t ONE[4] = {0, 1, 2, 3}, TWO[4] = {0, 0, 1, 3}; f[k] = vmlaq_laneq_u32(vmlaq_laneq_u32(vdupq_laneq_u32(p, k), vld1q_u32(ONE), d, k), vld1q_u32(TWO), b, k); df[k] = vmlaq_laneq_u32(vdupq_laneq_u32(d4, k), vld1q_u32(ONE), b4, k); ddf[k] = vdupq_laneq_u32(vshlq_n_u32(b4, 2), k); }
  Strands(const double *phase, const double *grow, const double *bend, float64x2_t size0, float64x2_t size1) {
    const auto whole = [](float64x2_t x) { return vreinterpretq_u64_s64(vcvtq_s64_f64(x)); }; const auto low = [](uint64x2_t a, uint64x2_t b) { return vuzp1q_u32(vreinterpretq_u32_u64(a), vreinterpretq_u32_u64(b)); };
    const float64x2_t p0 = vld1q_f64(phase), p1 = vld1q_f64(phase + 2), b0 = vld1q_f64(bend), b1 = vld1q_f64(bend + 2), half = vdupq_n_f64(.5);
    const uint64x2_t P0 = whole(vmulq_f64(vsubq_f64(p0, vrndmq_f64(p0)), size0)), P1 = whole(vmulq_f64(vsubq_f64(p1, vrndmq_f64(p1)), size1)), D0 = whole(vmulq_f64(vfmaq_f64(vld1q_f64(grow), b0, half), size0)), D1 = whole(vmulq_f64(vfmaq_f64(vld1q_f64(grow + 2), b1, half), size1)), B0 = whole(vmulq_f64(b0, size0)), B1 = whole(vmulq_f64(b1, size1));
    vst1q_u64(at, P0); vst1q_u64(at + 2, P1); vst1q_u64(step, D0); vst1q_u64(step + 2, D1); vst1q_u64(bow, B0); vst1q_u64(bow + 2, B1);
    const uint32x4_t p = low(P0, P1), d = low(D0, D1), b = low(B0, B1), b4 = vshlq_n_u32(b, 2), d4 = vaddq_u32(vshlq_n_u32(d, 2), vaddq_u32(b4, vaddq_u32(b, b))); starts<0>(p, d, b, d4, b4); starts<1>(p, d, b, d4, b4); starts<2>(p, d, b, d4, b4); starts<3>(p, d, b, d4, b4); } };
inline double sizeOf(int l) { return (double)((uint64_t)copySize(l) << 32); }
inline float32x4_t hush4(const double *step) { const float32x4_t v = vabsq_f32(vcvt_high_f32_f64(vcvt_f32_f64(vld1q_f64(step)), vld1q_f64(step + 2))); return vminnmq_f32(vmaxnmq_f32(vfmsq_n_f32(vdupq_n_f32(10), v, 20), vdupq_n_f32(0)), vdupq_n_f32(1)); }

// Four samples of one copy, six times too loud. x0 .. x3: the four table samples round each of them; turned on their side they go through the curve together
inline float32x4_t curve4(float32x4_t x0, float32x4_t x1, float32x4_t x2, float32x4_t x3, float32x4_t f, float32x4_t K) {
  const float32x4_t t0 = vzip1q_f32(x0, x2), t1 = vzip2q_f32(x0, x2), t2 = vzip1q_f32(x1, x3), t3 = vzip2q_f32(x1, x3), a = vzip1q_f32(t0, t2), b = vzip2q_f32(t0, t2), c = vzip1q_f32(t1, t3), d = vzip2q_f32(t1, t3);
  const float32x4_t sum = vaddq_f32(a, c), rise = vsubq_f32(c, a), bend = vfmsq_laneq_f32(sum, b, K, 3), twist = vfmaq_laneq_f32(vsubq_f32(b, c), vsubq_f32(d, a), K, 2); return vfmaq_f32(vfmaq_laneq_f32(sum, b, K, 0), vmulq_laneq_f32(f, K, 1), vfmaq_f32(rise, f, vfmaq_f32(bend, f, twist))); }
inline constexpr float CURVE[4] = {4, 3, 1.f / 3, 2};
inline float32x4_t samples4(const char *from, uint64_t bytes) { return vld1q_f32((const float *)(from + bytes)); }
inline void soon(const char *a, const char *b) { for (int i = 0; i < 192; i += 64) { __builtin_prefetch(a + i); __builtin_prefetch(b + i); } }          // what the next copy will read, fetched while this one is still at it: at most two samples of the table go by for one of sound
}

// Four copies at once, each with a table, a place and a copy of its own, added onto L and R. `bow`: how much the step grows each sample
__attribute__((noinline)) inline void sum4(const Reading *s, const double *phase, const double *step, const double *bow, const float *left, const float *right, float *L, float *R, int n) {
  const double size[4] = {tab::sizeOf(s[0].l), tab::sizeOf(s[1].l), tab::sizeOf(s[2].l), tab::sizeOf(s[3].l)}; const tab::Strands go(phase, step, bow, vld1q_f64(size), vld1q_f64(size + 2)); const float32x4_t K = vld1q_f32(tab::CURVE), g = vmulq_n_f32(tab::hush4(step), 1.f / 6); float gl[4], gr[4]; vst1q_f32(gl, vmulq_f32(vld1q_f32(left), g)); vst1q_f32(gr, vmulq_f32(vld1q_f32(right), g));
  for (int k = 0; k < 4; k++) {
    if (k < 3) { const uint64_t j = (go.at[k + 1] >> 30) & ((uint64_t)(copySize(s[k + 1].l) - 1) << 2); tab::soon((const char *)(s[k + 1].a - 1) + j, (const char *)(s[k + 1].b - 1) + j); }
    const char *a = (const char *)(s[k].a - 1), *b = (const char *)(s[k].b - 1); const uint64_t round = (uint64_t)(copySize(s[k].l) - 1) << 2, grow = go.bow[k]; const float32x4_t mix = vdupq_n_f32(s[k].mix), G = vdupq_n_f32(gl[k]), H = vdupq_n_f32(gr[k]); const uint32x4_t ddf = go.ddf[k]; uint64_t p = go.at[k], d = go.step[k]; uint32x4_t f = go.f[k], df = go.df[k];
    const auto next = [&]() __attribute__((always_inline)) { const uint64_t j = (p >> 30) & round; p += d; d += grow; return j; };
    int i = 0; for (; i + 4 <= n; i += 4) {
      const uint64_t j0 = next(), j1 = next(), j2 = next(), j3 = next(); float32x4_t x0 = tab::samples4(a, j0), x1 = tab::samples4(a, j1), x2 = tab::samples4(a, j2), x3 = tab::samples4(a, j3); const float32x4_t t = vcvtq_n_f32_u32(f, 32); f = vaddq_u32(f, df); df = vaddq_u32(df, ddf);
      x0 = vfmaq_f32(x0, vsubq_f32(tab::samples4(b, j0), x0), mix); x1 = vfmaq_f32(x1, vsubq_f32(tab::samples4(b, j1), x1), mix); x2 = vfmaq_f32(x2, vsubq_f32(tab::samples4(b, j2), x2), mix); x3 = vfmaq_f32(x3, vsubq_f32(tab::samples4(b, j3), x3), mix); const float32x4_t y = tab::curve4(x0, x1, x2, x3, t, K);
      vst1q_f32(L + i, vfmaq_f32(vld1q_f32(L + i), y, G)); vst1q_f32(R + i, vfmaq_f32(vld1q_f32(R + i), y, H)); }
    for (; i < n; i++) { const float t = (float)(uint32_t)p * 0x1p-32f; const uint64_t j = next(); const float32x4_t x = tab::samples4(a, j); const float y = 6 * tab::curve1(vfmaq_f32(x, vsubq_f32(tab::samples4(b, j), x), mix), t); L[i] += y * gl[k]; R[i] += y * gr[k]; } } }

// The same for four copies of one oscillator whose place in the table and whose levels move: from `from`, `left`, `right` at the first sample to `to`, `left2`, `right2` at the first of the next run, in a straight line. With the one above, a hand on
// Position would move in stairs, one for every run, and a quick one would be heard as a buzz of its own
struct Four { double phase[4], step[4], bow[4]; float from[4], to[4], left[4], right[4], left2[4], right2[4]; };
inline void plain4(const Table &t, int l, const Four &c, float *L, float *R, int n) {
  for (int k = 0; k < 4; k++) for (int i = 0; i < n; i++) { const float u = (float)i / (float)n, v = value(reading(t, c.from[k] + (c.to[k] - c.from[k]) * u, l), c.phase[k] + c.step[k] * i + .5 * c.bow[k] * i * i) * hush(c.step[k]); L[i] += v * (c.left[k] + (c.left2[k] - c.left[k]) * u); R[i] += v * (c.right[k] + (c.right2[k] - c.right[k]) * u); } }
__attribute__((noinline)) inline void sum4(const Table &t, int l, const Four &c, float *L, float *R, int n) {
  if (n < 1) return; l = t.fit(std::clamp(l, 0, COPIES - 1)); const uint64_t hop = (uint64_t)t.hop * 4; const float64x2_t size = vdupq_n_f64(tab::sizeOf(l)); const tab::Strands go(c.phase, c.step, c.bow, size, size); const float32x4_t K = vld1q_f32(tab::CURVE), g = vmulq_n_f32(tab::hush4(c.step), 1.f / 6), ONE{0, 1, 2, 3}; const float part = 1.f / (float)n;
  const float32x4_t top = vdupq_n_f32((float)(t.places - 1) * 0x1p23f), l1 = vmulq_f32(vld1q_f32(c.left), g), r1 = vmulq_f32(vld1q_f32(c.right), g), l2 = vmulq_n_f32(vsubq_f32(vmulq_f32(vld1q_f32(c.left2), g), l1), part), r2 = vmulq_n_f32(vsubq_f32(vmulq_f32(vld1q_f32(c.right2), g), r1), part);
  const uint32x4_t last = vdupq_n_u32(t.places > 1 ? ((uint32_t)(t.places - 1) << 23) - 1 : 0), below = vdupq_n_u32(0x7FFFFF), from = vminq_u32(vcvtq_u32_f32(vmulq_f32(vld1q_f32(c.from), top)), last), to = vminq_u32(vcvtq_u32_f32(vmulq_f32(vld1q_f32(c.to), top)), last);          // where in the table, in 2^-23 of a place, and never the last place itself: there is none behind it
  const int32x4_t by = vcvtq_s32_f32(vmulq_n_f32(vcvtq_f32_s32(vreinterpretq_s32_u32(vsubq_u32(to, from))), part * .9999995f)); uint32_t q0[4]; int32_t dq[4]; float gl[4], gr[4], dl[4], dr[4]; vst1q_u32(q0, from); vst1q_s32(dq, by); vst1q_f32(gl, l1); vst1q_f32(gr, r1); vst1q_f32(dl, l2); vst1q_f32(dr, r2);          // a hair less than the whole way, so that rounding never carries it past the end
  const char *a = (const char *)(t.copy(0, l) - 1), *b = a + (t.places > 1 ? hop : 0); const uint64_t round = (uint64_t)(copySize(l) - 1) << 2;
  for (int k = 0; k < 4; k++) {
    if (k < 3) { const char *z = a + ((go.at[k + 1] >> 30) & round) + (q0[k + 1] >> 23) * hop; tab::soon(z, z + (b - a)); }
    uint64_t p = go.at[k], d = go.step[k]; const uint64_t grow = go.bow[k]; uint32_t q = q0[k]; const uint32_t dq1 = (uint32_t)dq[k]; uint32x4_t f = go.f[k], df = go.df[k], Q = vmlaq_n_u32(vdupq_n_u32(q), uint32x4_t{0, 1, 2, 3}, dq1); const uint32x4_t ddf = go.ddf[k], DQ = vdupq_n_u32(4 * dq1);
    float32x4_t G = vfmaq_n_f32(vdupq_n_f32(gl[k]), ONE, dl[k]), H = vfmaq_n_f32(vdupq_n_f32(gr[k]), ONE, dr[k]); const float32x4_t dG = vdupq_n_f32(4 * dl[k]), dH = vdupq_n_f32(4 * dr[k]);
    int i = 0; const auto fours = [&](const char *a, const char *b, auto &&next) __attribute__((always_inline)) { for (; i + 4 <= n; i += 4) {
      const uint64_t j0 = next(), j1 = next(), j2 = next(), j3 = next(); const float32x4_t t4 = vcvtq_n_f32_u32(f, 32), mix = vcvtq_n_f32_u32(vandq_u32(Q, below), 23); f = vaddq_u32(f, df); df = vaddq_u32(df, ddf); Q = vaddq_u32(Q, DQ); float32x4_t x0 = tab::samples4(a, j0), x1 = tab::samples4(a, j1), x2 = tab::samples4(a, j2), x3 = tab::samples4(a, j3);
      x0 = vfmaq_laneq_f32(x0, vsubq_f32(tab::samples4(b, j0), x0), mix, 0); x1 = vfmaq_laneq_f32(x1, vsubq_f32(tab::samples4(b, j1), x1), mix, 1); x2 = vfmaq_laneq_f32(x2, vsubq_f32(tab::samples4(b, j2), x2), mix, 2); x3 = vfmaq_laneq_f32(x3, vsubq_f32(tab::samples4(b, j3), x3), mix, 3); const float32x4_t y = tab::curve4(x0, x1, x2, x3, t4, K);
      vst1q_f32(L + i, vfmaq_f32(vld1q_f32(L + i), y, G)); vst1q_f32(R + i, vfmaq_f32(vld1q_f32(R + i), y, H)); G = vaddq_f32(G, dG); H = vaddq_f32(H, dH); } };
    const auto across = [&]() __attribute__((always_inline)) { const uint64_t j = ((p >> 30) & round) + (q >> 23) * hop; p += d; d += grow; q += dq1; return j; }; const size_t here = (q >> 23) * hop;
    if (q >> 23 == (q + dq1 * (uint32_t)(n - 1)) >> 23) { fours(a + here, b + here, [&]() __attribute__((always_inline)) { const uint64_t j = (p >> 30) & round; p += d; d += grow; return j; }); q += dq1 * (uint32_t)i; } else fours(a, b, across);          // nearly always a copy stays between the same two places for a whole run
    for (; i < n; i++) { const float t1 = (float)(uint32_t)p * 0x1p-32f, m = (float)(q & 0x7FFFFF) * 0x1p-23f; const uint64_t j = across(); const float32x4_t x = tab::samples4(a, j); const float y = 6 * tab::curve1(vfmaq_n_f32(x, vsubq_f32(tab::samples4(b, j), x), m), t1); L[i] += y * (gl[k] + dl[k] * (float)i); R[i] += y * (gr[k] + dr[k] * (float)i); } } }

// And for a note that glides: was, now: the copy that fitted at the control point before, and the one that fits at this one. Where they differ both are read for this one run, the old one going, the new one coming. What the richer of the two has above
// a quarter of the rate would otherwise end from one sample to the next, and that is heard as a click
inline void sum4(const Table &t, int was, int now, const Four &c, float *L, float *R, int n) {
  if (t.fit(was) == t.fit(now)) return sum4(t, now, c, L, R, n); Four old = c, young = c; for (int k = 0; k < 4; k++) old.left2[k] = old.right2[k] = young.left[k] = young.right[k] = 0; sum4(t, was, old, L, R, n); sum4(t, now, young, L, R, n); }

}  // namespace ch::levi
