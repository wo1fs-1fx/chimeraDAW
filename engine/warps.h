// The two warps of LEVIATHAN's oscillators: Sync, where the wave is torn off and begins again with every turn of the note, and FM, where the other oscillator pushes the reading point to and fro.
//
// p is how far the note is in its turn, q the place of the table that is read:
//   Sync   q = p * r, new with every turn. r goes from 1 to 16 with the knob. To the left the same, but the end of a turn goes softly to nothing
//   FM     q = p + depth * B, up to four turns. To the left B is turned over
// At 0 both are a wire: sum4 of tables.h does the reading, to the last bit as without a warp.
//
// What keeps them clean. The faster the reading point runs, the poorer the copy that is read, and how fast it runs is seen anew at every sample: a saw that moves A runs away for a sixteenth of a turn and creeps for the rest, and one copy for all of it would have to be the poorest. It is always two
// neighbouring copies that fade into each other, or the sound would lose an octave of its top from one sample to the next. At the turn of Sync both the jump and the corner are put right (step and corner in drive2.h). B moves A with fifteen partials at most and with nothing over 4 kHz.
//
// What keeps them as loud. A wave that is read faster stands higher, an ear makes more of that and nothing of what goes over 20 kHz; and where B stands still against A, or a turn is cut off in the middle of a wave, a part of it becomes 0 Hz. All of that is told from the table beforehand:
// `even` puts the loudness right and `still` takes out the 0 Hz. So nothing here remembers anything of the sound, and a jump into the middle of a note is the note.
//
// The order of the calls. One `Bent` for every oscillator that is warped. At every control point `sync` or `fm`, with everything as it stands there: that gives a `Warp`. Then the stretch up to it, from the Warp before to this one: `pushes` (FM only), then `sumWarp`.
#pragma once
#include "drive2.h"
#include "tables.h"

namespace ch::levi {

enum : int { WARP_SYNC = 2, WARP_FM = 5 };                                      // their places in the list of a.warp and b.warp
constexpr int STRETCH = 64;                                                     // the longest way from one control point to the next, in samples. It is 16 at twice 48 kHz
constexpr int LOOK = 6, PUSHES = STRETCH + 2 * LOOK + 4;                          // so many samples before and behind the stretch B is read as well, to see where it runs; and the room `pushes` needs
constexpr float WARP_TOP = .4f;                                                 // where the highest partial that is read may be at any moment, as a part of the rate R

// A warp at one control point
struct Warp {
  float by = 0;                                                                 // Sync reads the table 1 + by times in a turn; FM moves the reading point by that many turns for every 1 of B
  float soft = 0, even = 1, still = 0;                                          // soft: how softly a turn of Sync ends. even: what keeps it as loud. still: what of it is 0 Hz and is taken out
  float mover = 6, calm = 0;                                                    // mover: the copy B is read from while it moves A, 6.5 is half of 6 and half of 7. calm: the copies of A are never chosen richer than for this speed, squared, in turns a sample
  int copy = 0, kind = 0;                                                       // copy: the one that is read without a warp
  bool awake() const { return by != 0; } };

// ---------------------------------------------------------------- reading at places somebody else has worked out
namespace tab {
inline float32x4_t log2of(float32x4_t x) { const uint32x4_t b = vreinterpretq_u32_f32(x); const float32x4_t e = vcvtq_f32_s32(vsubq_s32(vreinterpretq_s32_u32(vshrq_n_u32(b, 23)), vdupq_n_s32(127))), m = vreinterpretq_f32_u32(vorrq_u32(vandq_u32(b, vdupq_n_u32(0x7FFFFF)), vdupq_n_u32(0x3F800000))); float32x4_t y = vfmaq_f32(vdupq_n_f32(.44717955f), vdupq_n_f32(-.056570851f), m); y = vfmaq_f32(vdupq_n_f32(-1.4699568f), y, m); y = vfmaq_f32(vdupq_n_f32(2.8212026f), y, m); return vaddq_f32(e, vfmaq_f32(vdupq_n_f32(-1.7417939f), y, m)); }          // of numbers over 0, to 1/5000 of an octave
inline uint32_t turn32(double turns) { return (uint32_t)(uint64_t)vcvtd_s64_f64((turns - std::floor(turns)) * 0x1p32); }          // a place in a turn in 2^-32 of it, and a step likewise: what goes over the end begins again by itself
inline uint32_t placeOf(const Table &t, float travel) { return std::min(vcvts_u32_f32(travel * ((float)(t.places - 1) * 0x1p23f)), t.places > 1 ? ((uint32_t)(t.places - 1) << 23) - 1 : 0); }          // in 2^-23 of a place, and never the last one itself: there is none behind it

// The two copies for a reading point that runs so fast, in turns a sample: copy l, and `more` of the next poorer one in its stead. The highest partial of a copy is all there an octave under WARP_TOP and gone when it reaches it; copy 9 has one partial only and has an octave more to go before nothing is left
struct Level { int l; float more; };
inline Level levelOf(float speed) { float v = std::fabs(speed) * (1024 / WARP_TOP); v = v > 256 ? std::clamp(v * .5f, 256.f, 511.9f) : v > .5f ? v : .5f; const uint32_t b = std::bit_cast<uint32_t>(v); return {(int)(b >> 23) - 126, (float)(b & 0x7FFFFF) * 0x1p-23f}; }
// The same for every sample of a stretch, ready for the reader: where the copy lies among the floats of a place, in bytes, how many bits of a turn count its samples, and how much of it there is
struct Levels { alignas(16) uint32_t at1[STRETCH], at2[STRETCH]; alignas(16) int32_t lg1[STRETCH], lg2[STRETCH]; alignas(16) float w1[STRETCH], w2[STRETCH];
  void put(int i, Level v) { const int l = v.l, m = std::min(l + 1, COPIES - 1); at1[i] = (uint32_t)(COPY_AT[(size_t)l] - 1) * 4; at2[i] = (uint32_t)(COPY_AT[(size_t)m] - 1) * 4; lg1[i] = std::clamp(13 - l, 8, 12); lg2[i] = std::clamp(13 - m, 8, 12); w1[i] = (1 - v.more) * (1.f / 6); w2[i] = l < COPIES - 1 ? v.more * (1.f / 6) : 0; }
  void all(Level v) { put(0, v); for (int i = 1; i < STRETCH; i++) { at1[i] = at1[0]; at2[i] = at2[0]; lg1[i] = lg1[0]; lg2[i] = lg2[0]; w1[i] = w1[0]; w2[i] = w2[0]; } } };
static_assert(copySize(0) == 1 << 12 && copySize(1) == 1 << 12 && copySize(2) == 1 << 11 && copySize(4) == 1 << 9 && copySize(5) == 1 << 8 && copySize(9) == 1 << 8);

// The wave at the places q. at, by: where in the table, in 2^-23 of a place, and how much further with every sample. Always whole fours: y, q and the levels have room for them
__attribute__((noinline)) inline void lookUp(const Table &t, const Levels &v, const uint32_t *q, uint32_t at, uint32_t by, float *y, int n) {
  const char *a = (const char *)t.data.data(), *b = a + (t.places > 1 ? FRAME * 4 : 0); const float32x4_t K = vld1q_f32(CURVE); const uint32x4_t last = vdupq_n_u32(t.places > 1 ? ((uint32_t)(t.places - 1) << 23) - 1 : 0), below = vdupq_n_u32(0x7FFFFF), whole = vdupq_n_u32(~3u), four = vdupq_n_u32(4 * by); uint32x4_t Q = vmlaq_n_u32(vdupq_n_u32(at), uint32x4_t{0, 1, 2, 3}, by);
  for (int i = 0; i < n; i += 4) {
    const uint32x4_t x = vld1q_u32(q + i), z = vminq_u32(Q, last), frame = vmulq_n_u32(vshrq_n_u32(z, 23), FRAME * 4); const float32x4_t mix = vcvtq_n_f32_u32(vandq_u32(z, below), 23);
    const auto one = [&](const uint32_t *from, const int32_t *lg) __attribute__((always_inline)) {
      const int32x4_t g = vld1q_s32(lg); const uint32x4_t o = vaddq_u32(vaddq_u32(frame, vld1q_u32(from)), vandq_u32(vshlq_u32(x, vsubq_s32(g, vdupq_n_s32(30))), whole)); const uint64x2_t lo = vmovl_u32(vget_low_u32(o)), hi = vmovl_high_u32(o); const uint64_t j0 = vgetq_lane_u64(lo, 0), j1 = vgetq_lane_u64(lo, 1), j2 = vgetq_lane_u64(hi, 0), j3 = vgetq_lane_u64(hi, 1);
      float32x4_t x0 = samples4(a, j0), x1 = samples4(a, j1), x2 = samples4(a, j2), x3 = samples4(a, j3); x0 = vfmaq_laneq_f32(x0, vsubq_f32(samples4(b, j0), x0), mix, 0); x1 = vfmaq_laneq_f32(x1, vsubq_f32(samples4(b, j1), x1), mix, 1); x2 = vfmaq_laneq_f32(x2, vsubq_f32(samples4(b, j2), x2), mix, 2); x3 = vfmaq_laneq_f32(x3, vsubq_f32(samples4(b, j3), x3), mix, 3);
      return curve4(x0, x1, x2, x3, vcvtq_n_f32_u32(vshlq_u32(x, g), 32), K); };
    vst1q_f32(y + i, vfmaq_f32(vmulq_f32(one(v.at1 + i, v.lg1 + i), vld1q_f32(v.w1 + i)), one(v.at2 + i, v.lg2 + i), vld1q_f32(v.w2 + i))); Q = vaddq_u32(Q, four); } }
}

// ---------------------------------------------------------------- how loud
// The lowest fifteen partials of a table at a place, by themselves: 256 samples of a turn, with one before and three behind. That is what moves another wave, and what is looked at to see how much of a wave has become 0 Hz
struct Lows {
  alignas(16) float y[260];
  Lows(const Table &t, float place, float copy = 6) {                           // copy: as Warp::mover
    static_assert(copySize(6) == 256 && copySize(9) == 256); const Reading a = reading(t, place, std::clamp((int)copy, 6, 9)), b = reading(t, place, std::min(a.l + 1, 9)); const float more = std::clamp(copy - (float)a.l, 0.f, 1.f); const float32x4_t w = {(1 - more) * (1 - a.mix), (1 - more) * a.mix, more * (1 - b.mix), more * b.mix};
    for (int i = 0; i < 260; i += 4) vst1q_f32(y + i, vfmaq_laneq_f32(vfmaq_laneq_f32(vfmaq_laneq_f32(vmulq_laneq_f32(vld1q_f32(a.a - 1 + i), w, 0), vld1q_f32(a.b - 1 + i), w, 1), vld1q_f32(b.a - 1 + i), w, 2), vld1q_f32(b.b - 1 + i), w, 3)); }
  float knot(int i) const { return (y[i] + 4 * y[i + 1] + y[i + 2]) * (1.f / 6); }          // the wave at i / 256 of a turn
  // at the places q, in 2^-32 of a turn. Whole fours
  void look(const uint32_t *q, float *v, int n) const {
    const float32x4_t K = vld1q_f32(tab::CURVE), sixth = vdupq_n_f32(1.f / 6); const char *a = (const char *)y; for (int i = 0; i < n; i += 4) { const uint32x4_t x = vld1q_u32(q + i), o = vshlq_n_u32(vshrq_n_u32(x, 24), 2); vst1q_f32(v + i, vmulq_f32(sixth, tab::curve4(tab::samples4(a, vgetq_lane_u32(o, 0)), tab::samples4(a, vgetq_lane_u32(o, 1)), tab::samples4(a, vgetq_lane_u32(o, 2)), tab::samples4(a, vgetq_lane_u32(o, 3)), vcvtq_n_f32_u32(vshlq_n_u32(x, 8), 32), K))); } }
};
// The lowest sixty-three, for one who has to know where a wave has its edges: 512 samples of a turn
struct Edges {
  alignas(16) float y[516];
  Edges(const Table &t, float place) { static_assert(copySize(4) == 512); const Reading r = reading(t, place, 4); const float32x4_t w = {1 - r.mix, r.mix, 0, 0}; for (int i = 0; i < 516; i += 4) vst1q_f32(y + i, vfmaq_laneq_f32(vmulq_laneq_f32(vld1q_f32(r.a - 1 + i), w, 0), vld1q_f32(r.b - 1 + i), w, 1)); }
  void look(const uint32_t *q, float *v, int n) const {
    const float32x4_t K = vld1q_f32(tab::CURVE), sixth = vdupq_n_f32(1.f / 6); const char *a = (const char *)y; for (int i = 0; i < n; i += 4) { const uint32x4_t x = vld1q_u32(q + i), o = vshlq_n_u32(vshrq_n_u32(x, 23), 2); vst1q_f32(v + i, vmulq_f32(sixth, tab::curve4(tab::samples4(a, vgetq_lane_u32(o, 0)), tab::samples4(a, vgetq_lane_u32(o, 1)), tab::samples4(a, vgetq_lane_u32(o, 2)), tab::samples4(a, vgetq_lane_u32(o, 3)), vcvtq_n_f32_u32(vshlq_n_u32(x, 9), 32), K))); } }
};
// How strong a table is at a place, octave by octave: octave k has the partials 2^k to 2^(k + 1) - 1. Two places next to each other are three numbers an octave (each by itself, and what they have in common), and anything between them follows. The numbers of a pair are counted once and kept
struct Strong {
  uint64_t mark = 0; int at = -1; alignas(16) float own[12] = {}, next[12] = {}, both[12] = {};          // at: the first place of the pair
  __attribute__((noinline)) void count(const Table &t, int k) {
#pragma clang fp reassociate(off)
    mark = t.mark; at = k; const float32x4_t W{1.f / 6, 4.f / 6, 1.f / 6, 0}; float less[3] = {0, 0, 0};
    for (int l = COPIES - 1; l >= 0; l--) {                                     // copy l has all octaves up to 9 - l: what it has more than the one before is the last of them
      const int n = std::max(4, std::min(256, LONG / 2 >> l)), hop = copySize(l) / n; const float *a = t.copy(k, l) - 1, *b = t.copy(std::min(k + 1, t.places - 1), l) - 1; float32x4_t A = vdupq_n_f32(0), B = A, C = A;          // twice as many looks as partials are enough for a square; over 128 partials a few less do, to a tenth of a dB
      for (int i = 0; i < n; i += 4) { const auto four = [&](const float *x) __attribute__((always_inline)) { return vpaddq_f32(vpaddq_f32(vmulq_f32(vld1q_f32(x), W), vmulq_f32(vld1q_f32(x + hop), W)), vpaddq_f32(vmulq_f32(vld1q_f32(x + 2 * hop), W), vmulq_f32(vld1q_f32(x + 3 * hop), W))); }; const float32x4_t x = four(a + i * hop), y = four(b + i * hop); A = vfmaq_f32(A, x, x); B = vfmaq_f32(B, y, y); C = vfmaq_f32(C, x, y); }
      const float now[3] = {vaddvq_f32(A) / (float)n, vaddvq_f32(B) / (float)n, vaddvq_f32(C) / (float)n}; const int o = COPIES - 1 - l; own[o] = now[0] - less[0]; next[o] = now[1] - less[1]; both[o] = now[2] - less[2]; std::memcpy(less, now, sizeof less); } }
  void of(const Table &t, float travel, float (&e)[12]) {
    const float x = (travel > 0 ? std::min(travel, 1.f) : 0.f) * (float)(t.places - 1); const int k = std::max(std::min((int)x, t.places - 2), 0); if (at != k || mark != t.mark) count(t, k); const float u = x - (float)k, v = 1 - u;
    for (int i = 0; i < 12; i++) e[i] = std::max(0.f, v * v * own[i] + u * u * next[i] + 2 * u * v * both[i]); }
};
// What a meter and what an ear make of an octave of partials that begins at 2^(o - 8 + quarter / 4) Hz, as powers: [what][quarter][o]. The ear is the weighting loudness is measured with (LUFS), without the gate.
// What: 0 the meter, 1 the ear, 2 the ear for the first octave of a sound, which is one partial at its very beginning. Of what lies over 20 kHz or under 10 Hz neither has anything
struct Ears { alignas(16) float at[3][5][48]; };
inline constexpr Ears EARS = [] {
  Ears e{}; const auto sq = [](double a, double b) { return a * a + b * b; }; const auto ear = [&](double f) { const double w1 = 1681.97, w2 = 38.135, q2 = .5003, x = f * f; return sq(w1 * w1 - 1.584864701 * x, 1.25872093 * w1 / .7072 * f) / sq(w1 * w1 - x, w1 / .7072 * f) * x * x / sq(w2 * w2 - x, w2 / q2 * f); }; const auto part = [](double v) { return v < 0 ? 0. : v > 1 ? 1. : v; };
  double f = 1. / 256; for (int i = 0; i < 4 * 48; i++, f *= 1.189207115002721) { const double low = i * .25 - 8, there = part(14.287712 - low) * part(low - 3.321928); const float v[3] = {(float)there, (float)(there * ear(1.35 * f)), (float)(there * ear(f))}; for (int w = 0; w < 3; w++) { e.at[w][i & 3][i >> 2] = v[w]; if (!(i & 3) && i) e.at[w][4][(i >> 2) - 1] = v[w]; } } return e; }();
// The first sixteen partials of one turn that was looked at 128, 64 or 32 times, as powers, and what an ear makes of them. (Where B stands still against A its partials meet, and it is the lowest ones that lose what becomes 0 Hz.)
struct Round { alignas(16) float c[65][16], s[65][16]; };
inline constexpr Round ROUND = [] { double c[128]{}; for (int i = 0; i < 128; i++) { const double x = (i > 64 ? i - 128 : i) * .04908738521234052; double term = 1, sum = 1; for (int k = 1; k < 16; k++) { term *= -x * x / ((2 * k - 1) * (2 * k)); sum += term; } c[i] = sum; } Round r{}; for (int j = 0; j < 65; j++) for (int k = 0; k < 16; k++) { const int m = j * (k + 1); r.c[j][k] = (float)c[m & 127]; r.s[j][k] = (float)c[(m + 96) & 127]; } return r; }();
inline float earOfTurn(const float *y, int looks, float hz, float left, float high) {         // y: `looks` values of a turn. left: how strong all of it is without its 0 Hz. What lies over the sixteenth partial counts as if all of it stood at the one called `high`
  const int half = looks / 2, by = 128 / looks; float32x4_t C[4], S[4]; for (int k = 0; k < 4; k++) C[k] = vmulq_n_f32(vld1q_f32(ROUND.c[0] + 4 * k), y[0]), S[k] = vdupq_n_f32(0);
  for (int j = 1; j <= half; j++) { const float e = j < half ? y[j] + y[looks - j] : y[j], o = j < half ? y[j] - y[looks - j] : 0; const float *c = ROUND.c[j * by], *s = ROUND.s[j * by]; for (int k = 0; k < 4; k++) { C[k] = vfmaq_n_f32(C[k], vld1q_f32(c + 4 * k), e); S[k] = vfmaq_n_f32(S[k], vld1q_f32(s + 4 * k), o); } }
  const float u = 2.f / (float)(looks * looks); float32x4_t heard = vdupq_n_f32(0), all = heard, K{1, 2, 3, 4}; const auto ear = [](float32x4_t f) { const float32x4_t x = vmulq_f32(f, f), one = vdupq_n_f32(1), a = vfmsq_n_f32(vdupq_n_f32(2.8290231e6f), x, 1.5848647f), b = vsubq_f32(vdupq_n_f32(2.8290231e6f), x), c = vsubq_f32(vdupq_n_f32(1454.2782f), x);          // the same weighting as in EARS
    return vmulq_f32(vdivq_f32(vmulq_f32(vfmaq_n_f32(vmulq_f32(a, a), x, 8.9621184e6f), vmulq_f32(x, x)), vmulq_f32(vfmaq_n_f32(vmulq_f32(b, b), x, 5.6565414e6f), vfmaq_n_f32(vmulq_f32(c, c), x, 5810.1387f))), vmaxq_f32(vminq_f32(vmulq_n_f32(vsubq_f32(vdupq_n_f32(20000), f), 1 / 2000.f), one), vdupq_n_f32(0))); };
  for (int k = 0; k < 4; k++) { const float32x4_t p = vmulq_n_f32(vfmaq_f32(vmulq_f32(C[k], C[k]), S[k], S[k]), u); heard = vfmaq_f32(heard, p, ear(vmulq_n_f32(K, hz))); all = vaddq_f32(all, p); K = vaddq_f32(K, vdupq_n_f32(4)); }
  return vaddvq_f32(heard) + std::max(0.f, left - vaddvq_f32(all)) * vgetq_lane_f32(ear(vdupq_n_f32(std::min(high * hz, 8000.f))), 0); }
#ifndef DEEP1
#define DEEP1 2.f
#define DEEP2 3.5f
#endif
constexpr float MOST_EVEN = 8;                                                  // as a factor, 18 dB: more is not given back

inline float wayOf(float w) { return std::fabs(w) <= 1 ? w : w > 1 ? 1.f : w < -1 ? -1.f : 0.f; }          // what is no number is the middle

// What one oscillator keeps from one control point to the next. All of it could be counted anew, so a jump into a note needs nothing from before
struct Bent {
  static constexpr int LOOKS = 64;                                              // so many looks at one turn: enough for fifteen partials
  Strong strong; float last[8] = {}; uint64_t of[2] = {}; Warp kept; bool any = false; alignas(16) float e[12] = {};          // e[k]: how strong octave k is; the last two are nothing
  uint64_t ofB = 0; float lastB[3] = {}, slope[LOOKS / 4] = {}, steep = 0, rough = 0;          // of B, as it moves A: how steep it is at sixteen places of its turn, at its steepest, and as a mean square

  struct Weight { double plain = 0, ear = 0, low = 0, lowEar = 0; };          // low, lowEar: the part of both that the first fifteen partials have, or with `edges` the first sixty-three
  bool same(uint64_t ta, uint64_t tb, const float (&now)[8]) { const bool as = any && of[0] == ta && of[1] == tb && std::memcmp(now, last, sizeof last) == 0; of[0] = ta; of[1] = tb; std::memcpy(last, now, sizeof last); any = true; return as; }          // nothing has moved since: nothing to count
  // The ten octaves, moved up to where they stand. octave: log2 of the pitch in Hz the first of them has now
  void weigh(float octave, float much, Weight &w, bool edges = false) const {
#pragma clang fp reassociate(off)
    const float x = octave > -8 ? std::min((octave + 8) * 4, 140.f) : 0.f; const int i = (int)x, q = i & 3, o = i >> 2; const float f = x - (float)i; float32x4_t P = vdupq_n_f32(0), E = P; float low = 0, lowEar = 0; const auto at = [&](int what, int k) __attribute__((always_inline)) { const float32x4_t a = vld1q_f32(EARS.at[what][q] + o + k); return vfmaq_n_f32(a, vsubq_f32(vld1q_f32(EARS.at[what][q + 1] + o + k), a), f); };
    for (int k = 0; k < 12; k += 4) { const float32x4_t s = vld1q_f32(e + k), p = vmulq_f32(s, at(0, k)), h = vmulq_f32(s, at(1, k)); P = vaddq_f32(P, p); E = vaddq_f32(E, h); if (!k) low = vaddvq_f32(p), lowEar = vaddvq_f32(h); else if (k == 4 && edges) low += vaddv_f32(vget_low_f32(p)), lowEar += vaddv_f32(vget_low_f32(h)); } const auto first = [&](int what) { const float *a = EARS.at[what][q] + o, *b = EARS.at[what][q + 1] + o; return *a + f * (*b - *a); };
    const float more = e[0] * (first(2) - first(1)); w.plain += much * vaddvq_f32(P); w.low += much * low; w.ear += much * (vaddvq_f32(E) + more); w.lowEar += much * (lowEar + more); }
  // A meter and an ear don't agree here: what stands higher is louder to the ear alone. The ear is right, but for a little that is left to the meter: half of what they differ by, and never more than half a dB
  static float evened(const Weight &was, const Weight &now) { const auto than = [](double a, double b) { return std::log2((float)(std::max(a, 1e-12) / std::max(b, 1e-12))); }; const float e = than(now.ear, was.ear), p = than(now.plain, was.plain); return std::min(std::exp2(.5f * (std::clamp(.5f * (e - p), -.166f, .166f) - e)), MOST_EVEN); }          // in half octaves of a factor, 3.01 dB each
  // What a look at the lowest fifteen partials has shown puts both weights right: they are `left` strong and not as strong as it was told. sure: how much of that counts
  static void mend(float left, float sure, Weight &w) { const double much = std::max(.05, 1 + sure * (left - w.low) / std::max(w.plain, 1e-9)); w.plain *= much; w.ear *= much; }

  // way: the knob, -1 to 1. place: where in its table. hz: of the highest copy that is read
  __attribute__((noinline)) Warp sync(const Table &t, float place, float way, float hz, float R) {
    way = wayOf(way); hz = std::fabs(hz) > 1 ? std::fabs(hz) : 1.f; if (same(t.mark, 0, {(float)WARP_SYNC, place, way, hz, R, 0, 0, 0})) return kept; Warp w; w.kind = WARP_SYNC; w.copy = copyFor(hz, 1, R); const float r = std::min(std::exp2(4 * std::fabs(way)), mostSpeed(hz, R)); w.by = r - 1; if (!w.awake()) return kept = w;
    w.soft = way < 0 ? std::min(1.f, -10 * way) : 0; const float octave = std::log2(hz); strong.of(t, place, e); const float lows = e[0] + e[1] + e[2] + e[3]; Weight was, now; weigh(octave, 1, was); weigh(octave + std::log2(r), 1, now);
    // The whole waves of a turn have no 0 Hz; the piece that is left at its end has. And softened, the last of the turn is weaker
    const float wide = softEnd(hz / R), stay = w.soft > 0 ? r * (1 - wide) : r, piece = stay - std::floor(stay); float mean, square; const Lows own(t, place); looks(own, 0, piece, 0, mean, square); float left = std::floor(stay) * lows + piece * square, still = piece * mean;
    if (w.soft > 0) { looks(own, stay, r * wide, w.soft, mean, square); left += r * wide * square; still += r * wide * mean; }
    w.still = still / r; mend(left / r - w.still * w.still, 1, now); w.even = evened(was, now); return kept = w; }
  static float softEnd(double step) { return (float)std::clamp(std::fabs(step) * 8, .1, .5); }          // how much of a turn goes to nothing: a tenth, but never less than eight samples

  // b, placeB, hzB: the one that moves, and its highest copy. many: how strong all of its copies are together (`together`), 1 for one alone.
  // lag: where in its turn B stands whenever a turn of A begins, phaseB - round(hzB / hz) * phaseA, if both have one copy; NAN if not
  __attribute__((noinline)) Warp fm(const Table &t, float place, float way, float hz, const Table &b, float placeB, float hzB, float many, double lag, float R) {
    way = wayOf(way); hz = std::fabs(hz) > 1 ? std::fabs(hz) : 1.f; const float ratio = std::fabs(hzB) < 1e6f ? std::fabs(hzB) / hz : 1.f, whole = std::round(ratio), drift = std::fabs(ratio - whole) * hz; const bool locked = whole >= 1 && whole <= 8 && drift < 12; const float l = locked && std::isfinite(lag) ? (float)((lag - std::floor(lag)) * .99999994) : -1.f;
    if (same(t.mark, b.mark, {place, way, hz, R, placeB, ratio, many, l})) return kept; Warp w; w.kind = WARP_FM; w.copy = copyFor(hz, 1, R); w.mover = 6 + std::clamp(std::log2(std::max(ratio * hz, 1.f) * (16 / 4000.f)), 0.f, 3.f); const float step = hz / R; w.calm = .25f * step * step; const float deep0 = 4 * way * way; if (!(deep0 > 0)) return kept = w;
    around(b, placeB, w.mover); const float k = std::max(steep * ratio * std::fabs(many), 1e-6f), deep = std::min(deep0, (mostSpeed(hz, R) - 1) / k); w.by = way < 0 ? -deep : deep; if (!w.awake()) return kept = w; const float run = w.by * ratio * many; w.calm *= 1 + run * run * rough;
    const float octave = std::log2(hz); strong.of(t, place, e); Weight was, now; weigh(octave, 1, was); for (int i = 0; i < LOOKS / 4; i += 4) { float32x4_t x = vmaxq_f32(vabsq_f32(vfmaq_n_f32(vdupq_n_f32(1), vld1q_f32(slope + i), run)), vdupq_n_f32(.01f)); x = tab::log2of(x); for (int j = 0; j < 4; j++) weigh(octave + x[j], 4.f / LOOKS, now, true); }
    if (locked && deep < DEEP2) { const float sure = std::min(1.f, (12 - drift) * .125f) * std::min({1.f, (DEEP2 - deep) * (1 / (DEEP2 - DEEP1)), deep * 10}); const Edges own(t, place); const Lows move(b, placeB, w.mover); constexpr int MANY = 2 * LOOKS; uint32_t at[MANY]; alignas(16) float m[MANY], y[MANY]; float left = 0, heard = 0; const int ways = l < 0 ? 2 : 1, looks = MANY / ways;          // several copies stand somewhere against each other: the middle of two places a quarter of a turn apart
      const float all = e[0] + e[1] + e[2] + e[3] + e[4] + e[5], there = std::min(1.f, (float)now.low / std::max(all, 1e-12f)), high = std::max(24.f, 8 * std::sqrt(1 + run * run * rough));          // there: how much of it is under 20 kHz
      for (int i = 0; i < ways; i++) { const uint32_t begin = (l < 0 ? 0 : tab::turn32(l)) + ((uint32_t)i << 30), each = 0x80000000u / (uint32_t)looks * 2; for (int j = 0; j < looks; j++) at[j] = begin + (uint32_t)whole * each * (uint32_t)j; move.look(at, m, looks); for (int j = 0; j < looks; j += 4) { const float32x4_t f = vmulq_n_f32(vld1q_f32(m + j), w.by); vst1q_u32(at + j, vaddq_u32(vmulq_n_u32(vaddq_u32(vdupq_n_u32((uint32_t)j), uint32x4_t{0, 1, 2, 3}), each), vreinterpretq_u32_s32(vcvtq_n_s32_f32(vsubq_f32(f, vrndnq_f32(f)), 32)))); } own.look(at, y, looks);
        float s = 0, z = 0; for (int j = 0; j < looks; j++) { s += y[j]; z += y[j] * y[j]; } s /= (float)looks; const float one = (z / (float)looks - s * s) * there; left += one; heard += earOfTurn(y, looks, hz, one, high); if (l >= 0) w.still = s * std::min(1.f, (12 - drift) * .125f); }
      now.ear = std::max(.05 * now.ear, now.ear + sure * (heard / (float)ways - now.lowEar)); now.plain = std::max(.05 * now.plain, now.plain + sure * (left / (float)ways - now.low)); }
    w.even = evened(was, now); return kept = w; }
  void around(const Table &b, float place, float mover) {
    if (ofB == b.mark && lastB[0] == place && lastB[1] == mover) return; ofB = b.mark; lastB[0] = place; lastB[1] = mover; const Lows w(b, place, mover); steep = rough = 0; float m = w.knot(0); for (int j = 0; j < LOOKS; j++) { const float next = w.knot((j + 1) * (256 / LOOKS) & 255), s = (next - m) * LOOKS; m = next; steep = std::max(steep, std::fabs(s)); rough += s * s; if ((j & 3) == 2) slope[j >> 2] = s; } steep *= 1.1f; rough /= LOOKS; }
  // The middle and the mean square of a piece of a wave, not longer than about one turn: from `from` on, `far` turns of the table long. soft: it goes to nothing on the way
  __attribute__((noinline)) static void looks(const Lows &w, float from, float far, float soft, float &mean, float &square) {
    constexpr int N = LOOKS / 2; uint32_t at[N]; alignas(16) float y[N]; const uint32_t each = tab::turn32((double)far / N), begin = tab::turn32(from + .5 * far / N); for (int i = 0; i < N; i++) at[i] = begin + each * (uint32_t)i; w.look(at, y, N); float s = 0, z = 0; for (int i = 0; i < N; i++) { const float u = ((float)i + .5f) / N, v = y[i] * (1 - soft * u * u * (3 - 2 * u)); s += v; z += v * v; } mean = s / N; square = z / N; }
};
// How strong all copies of the one that moves are together
inline float together(const Four *c, int copies) { float s = 0; for (int k = 0; k < copies; k++) { const float m = .5f * (c[k >> 2].left2[k & 3] + c[k >> 2].right2[k & 3]); s += m * m; } return std::sqrt(s); }

// ---------------------------------------------------------------- what they sound like
// c: the copies of the oscillator, four and four, as for sum4. copies: how many there are. n: 1 to 64, from one control point to the next, and everything goes there in a straight line. was, now: the warp at both ends

// FM only: how far B moves the reading point, in turns, for every sample of the stretch and for six before it and seven behind (push has room for PUSHES). c: the copies of B, as loud as they are among each other, without the level of B: how loud B itself sounds has nothing to do with how much it moves.
// What moves is the middle between the ears
__attribute__((noinline)) inline void pushes(const Table &b, const Warp &was, const Warp &now, const Four *c, int copies, float *push, int n) {
  n = std::clamp(n, 1, STRETCH); const int m = n + 2 * LOOK + 1; float waste[PUSHES]; std::fill(push, push + PUSHES, 0.f); std::fill(waste, waste + PUSHES, 0.f); const bool one = now.kind == WARP_FM, two = was.kind == WARP_FM; const float by1 = two ? was.by : one ? now.by * (was.awake() ? 1.f : 0.f) : 0.f, by2 = one ? now.by : was.by * (now.awake() ? 1.f : 0.f); if (by1 == 0 && by2 == 0) return;
  const float m1 = two ? was.mover : now.mover, m2 = one ? now.mover : was.mover, f = 1 / (float)n; const int low = (int)std::min(m1, m2), high = std::min((int)std::ceil(std::max(m1, m2)), COPIES - 1);
  for (int l = low; l <= high; l++) { const auto much = [&](float mover) { return std::max(0.f, 1 - std::fabs(mover - (float)l)); }; const float g1 = by1 * much(m1), g2 = by2 * much(m2); if (g1 == 0 && g2 == 0) continue;
    for (int g = 0; 4 * g < copies; g++) { Four z = c[g]; for (int k = 0; k < 4; k++) { const double s = z.step[k], w = z.bow[k]; z.phase[k] += -LOOK * s + .5 * LOOK * LOOK * w; z.step[k] = s - LOOK * w; const auto on = [&](float x, float y, float i) { return x + (y - x) * f * i; }; const float from = z.from[k], to = z.to[k]; z.from[k] = on(from, to, -LOOK); z.to[k] = on(from, to, (float)(m - LOOK)); const float x = .5f * (z.left[k] + z.right[k]) * g1, y = .5f * (z.left2[k] + z.right2[k]) * g2; z.left[k] = on(x, y, -LOOK); z.left2[k] = on(x, y, (float)(m - LOOK)); z.right[k] = z.right2[k] = 0; } sum4(b, l, z, push, waste, m); } } }

namespace tab {
// How fast the reading point runs at every sample, in turns a sample: the mean square of thirteen steps round it under a soft window, and the calm of the whole turn. step: of the fastest copy
inline constexpr std::array<float, 2 * LOOK + 1> SOFT = [] { std::array<float, 2 * LOOK + 1> s{}; constexpr double C[LOOK + 1] = {1, .9009688679, .6234898019, .2225209340, -.2225209340, -.6234898019, -.9009688679}; for (int j = -LOOK; j <= LOOK; j++) s[(size_t)(j + LOOK)] = (float)((1 + C[j < 0 ? -j : j]) / (2 * LOOK + 2)); return s; }();
inline void speedsOf(const Warp &was, const Warp &now, const float *push, float step, float *speed, int n) {
  float d[PUSHES]; for (int j = 0; j < n + 2 * LOOK; j++) { const float x = step + push[j + 1] - push[j]; d[j] = x * x; } const float c0 = was.kind == WARP_FM ? was.calm : now.calm, c1 = ((now.kind == WARP_FM ? now.calm : was.calm) - c0) / (float)n;
  for (int i = 0; i < n; i++) { float s = 0; for (int j = 0; j <= 2 * LOOK; j++) s += SOFT[(size_t)j] * d[i + j]; speed[i] = std::sqrt(s + c0 + c1 * (float)i); } }

// Where a turn of Sync ends and begins: the jump and the corner, over the four samples round it. p, s, b: phase, step and bow of the copy; step: of the fastest one, by which the copies of the table are chosen
inline void torn(const Table &t, const Warp &was, const Warp &now, double p, double s, double b, float step_, float from, float to, float *y, int n) {
#pragma clang fp reassociate(off)
  if (!(s > 1e-7)) return; p -= std::floor(p); const float un = 1.f / (float)n, faster = (now.by - was.by) * un;
  for (int m = p < 2 * s ? 0 : 1, i = 0; i < 2 * STRETCH; m++, i++) {
    double at = (m - p) / s; at -= (p + at * (s + .5 * b * at) - m) / (s + b * at); if (!(at < n + 1)) return; if (at <= -2) continue;          // when it happens, in samples from the first one of the stretch, with the glide counted in
    const float a = (float)at, u = a * un, r = std::max(1.f, 1 + was.by + faster * a), sp = (float)(s + b * at), left = 1 - std::clamp(was.soft + (now.soft - was.soft) * u, 0.f, 1.f), place = from + (to - from) * u; const Level v = levelOf(step_ * r); float J = 0, C = 0;
    for (int k = 0; k < 2; k++) { const float much = k ? v.more : 1 - v.more; if (much == 0 || v.l + k >= COPIES) continue; const Reading z = reading(t, place, v.l + k); float v0, s0, v1, s1; valueSlope(z, 0, v0, s0); valueSlope(z, r, v1, s1); J += much * (v0 - left * v1); C += much * (s0 * r * sp - left * s1 * (r * sp + faster)); }
    for (int j = std::max(0, (int)std::floor(a - 2) + 1); j < n && (float)j < a + 2; j++) { const float ago = (float)j - a; y[j] += J * step(ago) + C * corner(ago); } } }
}

__attribute__((noinline)) inline void sumWarp(const Table &t, const Warp &was, const Warp &now, const Four *c, int copies, const float *push, float *L, float *R, int n) {
#pragma clang fp reassociate(off)
  if (n < 1 || copies < 1) return; if (!was.awake() && !now.awake()) { for (int g = 0; 4 * g < copies; g++) sum4(t, was.copy, now.copy, c[g], L, R, n); return; }          // nothing to do: a wire
  if (was.awake() && now.awake() && was.kind != now.kind) {                     // another kind of warp: the old one goes and the new one comes
    for (int g = 0; 4 * g < copies; g++) { Four old = c[g], young = c[g]; for (int k = 0; k < 4; k++) old.left2[k] = old.right2[k] = young.left[k] = young.right[k] = 0; const int some = std::min(4, copies - 4 * g); sumWarp(t, was, was, &old, some, push, L, R, n); sumWarp(t, now, now, &young, some, push, L, R, n); } return; }
  n = std::min(n, STRETCH); const bool sync = (was.awake() ? was : now).kind == WARP_SYNC, soft = sync && (was.soft > 0 || now.soft > 0); const float un = 1.f / (float)n; float fast = 0; for (int k = 0; k < copies; k++) { const Four &z = c[k >> 2]; fast = std::max(fast, (float)std::max(std::fabs(z.step[k & 3]), std::fabs(z.step[k & 3] + n * z.bow[k & 3]))); }
  alignas(16) uint32_t q[STRETCH], shove[STRETCH], turn[STRETCH]; alignas(16) float y[STRETCH], speed[STRETCH]; const int whole = (n + 3) & ~3;
  if (sync) for (int i = 0; i < n; i++) speed[i] = fast * std::max(1.f, 1 + was.by + (now.by - was.by) * un * (float)i); else { tab::speedsOf(was, now, push, fast, speed, n); for (int i = 0; i < whole; i += 4) { const float32x4_t x = vld1q_f32(push + LOOK + i); vst1q_u32(shove + i, vreinterpretq_u32_s32(vcvtq_n_s32_f32(vsubq_f32(x, vrndnq_f32(x)), 32))); } }
  tab::Levels level; for (int i = 0; i < whole; i++) level.put(i, tab::levelOf(speed[std::min(i, n - 1)])); const double R27 = 0x1p27; const uint32_t r0 = (uint32_t)((1 + (double)was.by) * R27), dr = (uint32_t)(int32_t)(((double)now.by - was.by) * un * R27);
  for (int k = 0; k < copies; k++) { const Four &z = c[k >> 2]; const int j = k & 3; const float g = hush(z.step[j]); if (g == 0) continue;
    const uint32_t p0 = tab::turn32(z.phase[j]), b1 = tab::turn32(z.bow[j]), d1 = tab::turn32(z.step[j] + .5 * z.bow[j]); const uint32x4_t ONE{0, 1, 2, 3}, TWO{0, 0, 1, 3}; uint32x4_t P = vmlaq_n_u32(vmlaq_n_u32(vdupq_n_u32(p0), ONE, d1), TWO, b1), D = vmlaq_n_u32(vdupq_n_u32(4 * d1 + 6 * b1), ONE, 4 * b1); const uint32x4_t B = vdupq_n_u32(16 * b1);
    if (sync) { uint32x4_t r = vmlaq_n_u32(vdupq_n_u32(r0), ONE, dr); const uint32x4_t rr = vdupq_n_u32(4 * dr); for (int i = 0; i < n; i += 4) { vst1q_u32(turn + i, P); vst1q_u32(q + i, vshrn_high_n_u64(vshrn_n_u64(vmull_u32(vget_low_u32(P), vget_low_u32(r)), 27), vmull_high_u32(P, r), 27)); P = vaddq_u32(P, D); D = vaddq_u32(D, B); r = vaddq_u32(r, rr); } }
    else for (int i = 0; i < n; i += 4) { vst1q_u32(q + i, vaddq_u32(P, vld1q_u32(shove + i))); P = vaddq_u32(P, D); D = vaddq_u32(D, B); }
    const uint32_t at = tab::placeOf(t, z.from[j]), by = (uint32_t)vcvts_s32_f32((float)(int32_t)(tab::placeOf(t, z.to[j]) - at) * un * .9999995f); tab::lookUp(t, level, q, at, by, y, n);
    if (soft) { const float wide = Bent::softEnd(z.step[j]), slope = 1 / wide, ds = (now.soft - was.soft) * un; for (int i = 0; i < n; i++) { const float u = std::max(0.f, 1 - (1 - (float)turn[i] * 0x1p-32f) * slope); y[i] *= 1 - (was.soft + ds * (float)i) * u * u * (3 - 2 * u); } }
    if (sync) tab::torn(t, was, now, z.phase[j], z.step[j], z.bow[j], fast, z.from[j], z.to[j], y, n);
    const float l0 = z.left[j] * was.even * g, r1 = z.right[j] * was.even * g, dl = (z.left2[j] * now.even * g - l0) * un, d2 = (z.right2[j] * now.even * g - r1) * un, ds = (now.still - was.still) * un; for (int i = 0; i < n; i++) { const float v = y[i] - was.still - ds * (float)i; L[i] += v * (l0 + dl * (float)i); R[i] += v * (r1 + d2 * (float)i); } } }

// The same one sample after the other: slow and easy to read. It stays, and tests/warps.cpp holds the quick one against it
inline void plainWarp(const Table &t, const Warp &was, const Warp &now, const Four *c, int copies, const float *push, float *L, float *R, int n) {
  const bool sync = (was.awake() ? was : now).kind == WARP_SYNC; double fast = 0; for (int k = 0; k < copies; k++) fast = std::max({fast, std::fabs(c[k >> 2].step[k & 3]), std::fabs(c[k >> 2].step[k & 3] + n * c[k >> 2].bow[k & 3])});
  for (int k = 0; k < copies; k++) { const Four &z = c[k >> 2]; const int j = k & 3; for (int i = 0; i < n; i++) {
    double p = z.phase[j] + z.step[j] * i + .5 * z.bow[j] * i * i; const double s = z.step[j] + z.bow[j] * i; p -= std::floor(p); const auto mix = [&](double a, double b, double at) { return a + (b - a) * at / n; };
    double runs = fast * std::max(1., 1 + mix(was.by, now.by, i)); if (!sync) { double sum = 0; for (int m = 0; m <= 2 * LOOK; m++) { const double d = fast + push[i + m + 1] - push[i + m]; sum += tab::SOFT[(size_t)m] * d * d; } runs = std::sqrt(sum + mix(was.calm, now.calm, i)); }
    const auto look = [&](double at, double speed, double q, double &v, double &slope) { v = slope = 0; const tab::Level l = tab::levelOf((float)speed); for (int m = 0; m < 2 && l.l + m < COPIES; m++) { float a, b; valueSlope(reading(t, (float)mix(z.from[j], z.to[j], at), l.l + m), q, a, b); const double much = m ? l.more : 1 - l.more; v += much * a; slope += much * b; } };
    double y, slope; look(i, runs, sync ? p * (1 + mix(was.by, now.by, i)) : p + push[i + LOOK], y, slope);
    if (sync) {
      const double wide = Bent::softEnd(z.step[j]); if (p > 1 - wide) { const double e = (p - 1 + wide) / wide; y *= 1 - mix(was.soft, now.soft, i) * e * e * (3 - 2 * e); }
      const double ago = (p < .5 ? p : p - 1) / s; if (std::fabs(ago) < 2) { const double then = i - ago, r = std::max(1., 1 + mix(was.by, now.by, then)), left = 1 - std::clamp(mix(was.soft, now.soft, then), 0., 1.); double v0, s0, v1, s1; look(then, fast * r, 0, v0, s0); look(then, fast * r, r, v1, s1); y += (v0 - left * v1) * step((float)ago) + (s0 * r * s - left * s1 * (r * s + ((double)now.by - was.by) / n)) * corner((float)ago); } }
    y = (y - mix(was.still, now.still, i)) * hush(z.step[j]); L[i] += (float)(y * mix(z.left[j] * was.even, z.left2[j] * now.even, i)); R[i] += (float)(y * mix(z.right[j] * was.even, z.right2[j] * now.even, i)); } } }
}  // namespace ch::levi
