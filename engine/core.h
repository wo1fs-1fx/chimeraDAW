// Chimera DAW engine: basics shared by everything. One clock, musical rates, scales, randomness.
//
// The rule the whole engine follows: nothing keeps its own time. A step, an LFO, a gate, a stutter or a riser is a pure
// function of the clock's beat count, so a head added now, a knob turned now and a pattern swapped now are all already
// in phase with what is playing. There is no "start" to line up with.
#pragma once
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <memory>
#include <string>
#include <vector>

namespace ch {

constexpr float PI = 3.14159265358979f, TAU = 6.28318530717959f;
constexpr double DTAU = 6.283185307179586;
// Numbers too small to hear are nothing, for as long as this lives: they take many times as long. A thread is given back as it was found: the next one to use it may want them
struct Flush { uint64_t was = __builtin_arm_rsr64("fpcr"); Flush() { __builtin_arm_wsr64("fpcr", was | (1ull << 24)); } ~Flush() { __builtin_arm_wsr64("fpcr", was); } Flush(const Flush &) = delete; Flush &operator=(const Flush &) = delete; };
constexpr int CHUNK = 32;                    // control rate: LFOs, macros and smoothing move every 32 frames (0.67 ms)
constexpr int MAXF = 4096;                   // largest device buffer
constexpr int MAXCH = MAXF / CHUNK + 2;
constexpr int MAXHEADS = 38;                 // 0..31 heads you add, 32..35 the fixed ones (echo, space, glitch, out)
constexpr int USERHEADS = 32;
constexpr int H_ECHO = 32, H_SPACE = 33, H_GLITCH = 34, H_OUT = 35, H_A = 36, H_B = 37;
constexpr int LETTERS = 8, LANES = 8, STEPS = 128;
constexpr int MACROS = 8;
constexpr int SOURCES = 8;
constexpr int MAXPAR = 40;
constexpr double STEP_BEATS = 0.25;          // a step is a sixteenth

enum Macro { M_ENERGY, M_DENSITY, M_BRIGHT, M_SPACE, M_TENSION, M_DRIVE, M_MORPH, M_WEIGHT };

template <class T> inline T clampv(T v, T a, T b) { return v < a ? a : (v > b ? b : v); }
inline float lerpf(float a, float b, float t) { return a + (b - a) * t; }
inline float db2lin(float d) { return std::pow(10.f, d * 0.05f); }
inline float lin2db(float x) { return 20.f * std::log10(std::max(x, 1e-9f)); }
// This number, rounded here and now. The compiler may take the steps of a sum in an order of its own, or two of them as one, and does it another way as soon as the code around it changes. That is a hair, but what feeds back makes another sound of it, and a song that was made with an older version is to stay what it was to the last bit
inline float pinned(float x) { asm("" : "+w"(x)); return x; }
// tanh, close enough to be inaudible and cheap enough to oversample (error < 0.0005 up to |x| = 4.97, then 1)
inline float tanhq(float x) {
  x = clampv(x, -4.97f, 4.97f);
  float x2 = x * x;
  return x * (135135.f + x2 * (17325.f + x2 * (378.f + x2))) / (135135.f + x2 * (62370.f + x2 * (3150.f + x2 * 28.f)));
}

struct Rng {                                 // xorshift32: noise
  uint32_t s = 0x9E3779B9u;
  explicit Rng(uint32_t seed = 1) : s(seed * 2654435761u | 1u) {}
  inline uint32_t u() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
  inline float bi() { return (float)(int32_t)u() * 4.6566129e-10f; }       // -1..1
  inline float uni() { return (float)(u() >> 8) * 5.9604645e-8f; }         // 0..1
};

// ---------------------------------------------------------------- musical rates (Mixxer fxdefs.RATES, in its order)
constexpr int NRATES = 15;
inline float beatsOf(int rate) {             // length of one cycle in beats (4/4)
  static const float B[NRATES] = {32, 16, 8, 4, 2, 1.5f, 1, 2.f / 3, .75f, .5f, 1.f / 3, .375f, .25f, 1.f / 6, .125f};
  return B[clampv(rate, 0, NRATES - 1)];
}
#define CH_RATES "8 bars|4 bars|2 bars|1 bar|1/2|1/4.|1/4|1/4T|1/8.|1/8|1/8T|1/16.|1/16|1/16T|1/32"
enum RateId { R_8B, R_4B, R_2B, R_1B, R_2, R_4D, R_4, R_4T, R_8D, R_8, R_8T, R_16D, R_16, R_16T, R_32 };

// ---------------------------------------------------------------- LFO shapes (Mixxer fxdsp.lfo, same shapes and hash)
#define CH_SHAPES "Sine|Triangle|Ramp up|Ramp down|Square|Random"
enum ShapeId { S_SINE, S_TRI, S_SAWUP, S_SAWDN, S_SQUARE, S_RANDOM };
inline float lfo(double phase, int shape, uint32_t seed = 1) {              // phase in cycles -> -1..1
  double fl = std::floor(phase);
  float fr = (float)(phase - fl);
  switch (shape) {
    case S_SINE: return std::sin(TAU * fr);
    case S_TRI: return 1.f - 4.f * std::fabs(fr - 0.5f);
    case S_SAWUP: return 2.f * fr - 1.f;
    case S_SAWDN: return 1.f - 2.f * fr;
    case S_SQUARE: return fr < 0.5f ? 1.f : -1.f;
    case S_RANDOM: {
      uint32_t h = (uint32_t)((uint64_t)((int64_t)fl * 2654435761LL + (int64_t)seed * 40503LL) & 0xFFFFFFFFull);
      return (float)(h / 4294967295.0 * 2.0 - 1.0);
    }
  }
  return 0;
}

// ---------------------------------------------------------------- keys and scales: every head writes in scale degrees
struct Scale { const char *name; int n; int8_t st[12]; };
inline const Scale &scaleOf(int i) {
  static const Scale S[] = {
      {"MINOR", 7, {0, 2, 3, 5, 7, 8, 10}},      {"PHRYGIAN", 7, {0, 1, 3, 5, 7, 8, 10}},
      {"HARMONIC", 7, {0, 2, 3, 5, 7, 8, 11}},   {"LOCRIAN", 7, {0, 1, 3, 5, 6, 8, 10}},
      {"DORIAN", 7, {0, 2, 3, 5, 7, 9, 10}},     {"HUNGARIAN", 7, {0, 2, 3, 6, 7, 8, 11}},
      {"PENTA", 5, {0, 3, 5, 7, 10}},            {"ONE NOTE", 1, {0}},
      {"MAJOR", 7, {0, 2, 4, 5, 7, 9, 11}},
  };
  return S[clampv(i, 0, 8)];
}
constexpr int NSCALES = 9;
inline int degToSemis(int scale, int deg) {  // degree (any sign) -> semitones above the root
  // Patterns are written in seven-note degrees. Shorter scales fold them, so a pattern still fits when the scale changes.
  const Scale &s = scaleOf(scale);
  int oct = (int)std::floor(deg / 7.0), d = deg - oct * 7;
  if (s.n == 7) return oct * 12 + s.st[d];
  if (s.n == 1) return oct * 12;
  static const int8_t FOLD5[7] = {0, 1, 1, 2, 3, 3, 4};
  return oct * 12 + s.st[FOLD5[d]];
}
inline float midiToHz(float m) { return 440.f * std::exp2((m - 69.f) / 12.f); }

// ---------------------------------------------------------------- lock-free single-producer single-consumer queue
template <class T, int N> struct Spsc {      // N a power of two
  std::array<T, N> a;
  std::atomic<uint32_t> w{0}, r{0};
  bool push(const T &v) {
    uint32_t i = w.load(std::memory_order_relaxed);
    if (i - r.load(std::memory_order_acquire) >= (uint32_t)N) return false;
    a[i & (N - 1)] = v;
    w.store(i + 1, std::memory_order_release);
    return true;
  }
  bool pop(T &v) {
    uint32_t i = r.load(std::memory_order_relaxed);
    if (i == w.load(std::memory_order_acquire)) return false;
    v = a[i & (N - 1)];
    r.store(i + 1, std::memory_order_release);
    return true;
  }
};

// A stereo tap: the last 1.4 s of what a head sounds like. The audio thread writes; the meters, the cables on the
// board and the recorder read. Readers only touch frames already published by `w`.
struct Tap {
  static constexpr uint32_t N = 1u << 16;
  std::vector<float> d = std::vector<float>(N * 2, 0.f);
  std::atomic<uint64_t> w{0}; std::atomic<int> ahead{0};          // ahead: by so many frames a sound comes by here before it does so in the mix, which has a limiter and devices behind it. Written down only while somebody wants to know where the song was (engine.h: went)
  void push(const float *L, const float *R, int n) {
    uint64_t p = w.load(std::memory_order_relaxed);
    for (int i = 0; i < n; i++) { uint32_t k = (uint32_t)((p + i) & (N - 1)) * 2; d[k] = L[i]; d[k + 1] = R[i]; }
    w.store(p + n, std::memory_order_release);
  }
};

}  // namespace ch
