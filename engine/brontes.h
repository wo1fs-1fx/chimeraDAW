// The drum voice of BRONTES: eight pads that are calculated, nothing else. There is no sample in it, no memory is asked for, and it knows neither Head nor HAMMER. What goes in and what comes out stands in brontes.seam.h.
//
// Where a drum stands is a formula of the time since it was struck: its pitch, how loud its body and its wires are, its six squares, and its noise too, for the nth sample of that is a number made out of n. Only five small filters and
// one sample of the drive remember anything. So a stroke has the same bits however the buffers are cut, in a bounce, in a frozen track and in every round of the song, and after a jump it can be struck with its age, in the middle of its tail.
//
// It is reckoned in blocks of 16 samples, counted from the stroke. The formulas are always worked out for the whole block, four samples at a time; the filters then run over as much of it as is wanted, and if that isn't all of it the block is worked out
// once more next time. Whatever adds a product to something says so (mad): left to itself the compiler makes one step of it or two as it likes, and not the same way at the end of a cut.
//
// Every stroke has its values with it, as numbers. So nothing ever has to wait for a kit: another one can be put on at any time, what rings goes over to it or sounds to its end as it was, and a twin that has no kit yet goes on sounding.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <type_traits>
#include "brontes.seam.h"
#include "drive2.h"

namespace ch::levi {

struct Hearth {
  typedef four::f4 f4; typedef four::u4 u4; typedef float f2 __attribute__((ext_vector_type(2)));
  static constexpr int BLOCK = 16, STEPS = 65535;                      // STEPS: where a value stands, as the way of its knob in so many steps: a tenth of a cent, a thousandth of a dB
  static constexpr float LOUD[PADKINDS] = {1, .84f, 1, .45f, .5f, .67f, .355f, 1.41f, .79f}, QUIET = 3e4f;          // LOUD: how loud each kind of drum comes out, so that at 0 dB a kit stands together like HAMMER's own: its clap, its rim and its hats are well under its kick. QUIET: a stroke is over when it is so many times below full: 90 dB
  static constexpr float FADE = 3, CHOKE = 5, GLIDE = 10;              // ms

  // ---------------------------------------------------------------- what it remembers
  struct Turn { float body = 0, skin = 0, six = 0; };                  // how far its pitch has to be turned to go on where it was before a value moved, in turns: of the body, of its second tone, of the first square
  struct Voice {                                                       // one stroke
    uint16_t way[PADN] = {}; float under[8] = {}, band[4] = {}, top[4] = {}, x1[2] = {}, last[2] = {};          // where its values stand; the two filters under the wires and their band (middle and side), the one on top and the drive (left and right); the last sample that came out
    Turn turn; float up = 0, vel = 0, high = 1; uint32_t seed = 0; int32_t k = 0, grid = 0;          // half tones; how hard; how loud it was when it began to fade; its dice; how many samples ago it was struck, and from where on its blocks are counted
    int16_t left = 0, in = 0, out = 0, len = 0; int8_t kind = -1;      // blocks until its values are where they are going; samples until it has faded in; until it has faded out, and how long that takes in all. kind -1: silent
  };
  struct Pad { Voice v[2]; Half half; float rest[2] = {}, loud = 0; int16_t restLeft = 0, ring = 0; };          // v[1]: the stroke before, while it fades. rest: what is left of a third one, if three come within 3 ms. ring: frames until the half-band has rung out
  Pad pad[PADS]; float by[PADS][6] = {}, sr = 48000; int over = 2; Drums *cur = nullptr; bool fresh = false;          // by: how far HAMMER's knobs push a value. over: samples for one frame. fresh: cur hasn't been told of yet

  // ---------------------------------------------------------------- what a block is reckoned from
  struct Nums {
    double ms = 0, tune = 0, knock = 0, snap = 1, dive = 0, fall = 1, base = 0;          // how long a sample is. Turns in a ms; how many turns either fall adds in all, and how long it takes. base: turns of the first square in a ms
    f4 knocked[4], dived[4];                                           // how much of either fall is over, n samples into a block
    float hold = 0, decay = 1, rise = 1, skin = 0, skinny = 1, second = 1, mid = 0, side = 0, six = 0, wire = 0, stay = 0, tail = 1, swell = 0, when = 1, cut = 1e9f, high = 0, ring = 0;          // skinny: how fast the second tone falls. mid, side, six: how loud the noise is in the middle and at the sides, and the squares; wire: the noise as its value says; high: how high its highest peaks go, four and a half times what it is in the middle. ring: how long the slowest of the filters takes to fall by e, in ms
    float fg = 0, fa = 0, bg = 0, ba = 0, bk = 1, tg = 0, ta = 0, gain = 1, even = 1, level = 0, bodyEnds = 0, wireEnds = 0;          // the filters: under, band, top; the drive; and when there is nothing left of the body and of the wires
    double over() const { return std::max(bodyEnds, wireEnds); }
  };
  struct Heat { float body[BLOCK], mid[BLOCK], side[BLOCK]; bool wires = false; };          // a block before its filters

  static float dice(uint32_t seed, uint32_t n) { return seed ? (float)(int32_t)mix32(seed + n * 0x9E3779B9u) * 0x1p-31f : 0.f; }          // -1 to 1. With seed 0 a stroke is exactly as its values say
  int samples(float ms) const { return (int)std::lround(ms * .001 * sr * over); }
  static int which(int value) { return value == PD_TUNE ? 0 : value == PD_DECAY ? 1 : value == PD_KNOCK ? 2 : value == PD_NOISE ? 3 : value == PD_COLOR ? 4 : value == PD_TAIL ? 5 : -1; }          // the six values that HAMMER's knobs push
  uint16_t aim(int lane, int i) const { const int w = which(i); return (uint16_t)std::lround(std::clamp(cur->v[lane][i] + (w < 0 ? 0.f : by[lane][w]), 0.f, 1.f) * STEPS); }          // where a value of the kit stands, with the knob on it
  bool reads(int lane, const Voice &v) const { return cur && v.kind >= 0 && cur->kind[lane] == v.kind; }          // does the kit have a drum of the kind this stroke is

  void reckon(Nums &c, const Voice &v, const uint16_t (&way)[PADN]) const {
    const auto real = [&](int i) { return realOf(PADVAL[i], (float)way[i] / STEPS); }; const auto factor = [&](int i) { return way[i] ? std::pow(10.f, real(i) * .05f) : 0.f; }; const double R = (double)sr * over; c = Nums(); c.ms = 1000 / R;
    const float softer = real(PD_SOFT) * (1 - v.vel), pitch = std::exp2((v.up + .1f * dice(v.seed, 3)) / 12), color = real(PD_COLOR), floor = real(PD_FLOOR), q = real(PD_NARROW), metal = real(PD_METAL);
    if (PADKIND[v.kind].body) {
      const auto gone = [&](double tau, f4 (&o)[4]) { for (int i = 0; i < 4; i++) o[i] = 1.f - four::exp4((float)(-c.ms / tau) * ((f4){0, 1, 2, 3} + (float)(4 * i))); }; c.tune = real(PD_TUNE) * pitch * .001;
      c.snap = real(PD_SNAP); c.knock = c.tune * (std::exp2(real(PD_KNOCK)) - 1) * c.snap; gone(c.snap, c.knocked); c.fall = real(PD_FALL); c.dive = c.tune * (std::exp2(real(PD_DIVE)) - 1) * c.fall; gone(c.fall, c.dived);
      c.hold = real(PD_HOLD); c.decay = real(PD_DECAY); c.rise = std::max(.3f, real(PD_RISE)); c.skin = factor(PD_SKIN); c.skinny = .55f * c.decay + 2; c.second = real(PD_SECOND); }
    c.wire = factor(PD_NOISE) * std::pow(10.f, -.4f * softer); c.stay = real(PD_STAY); c.tail = real(PD_TAIL) * (1 - .5f * softer) * (1 + .02f * dice(v.seed, 2)); c.swell = factor(PD_SWELL); c.when = real(PD_WHEN); if (way[PD_CUT]) c.cut = real(PD_CUT);
    c.mid = c.wire * .95f * std::sqrt((float)(R / 2) / color) * (1 - metal); c.side = c.mid * real(PD_WIDTH); c.six = c.wire * .275f * std::sqrt(44100 / color) * metal; c.base = .28 * color * .001;          // a band low down lets less of a white noise through than one high up, and the less the higher the rate is: the root evens that out. The squares don't thin out with the rate
    const auto place = [&](float hz, float k, float &g, float &h) { g = std::tan(3.14159265f * std::min(hz, (float)(.42 * R)) / (float)R); h = 1 / (1 + g * (g + k)); }; place(floor, 1.41421356f, c.fg, c.fa); c.bk = 1 / q; place(color, c.bk, c.bg, c.ba); place(real(PD_TOP), 1.41421356f, c.tg, c.ta);
    c.gain = std::pow(10.f, (real(PD_DRIVE) - 12 * softer) * .05f); c.even = evening(D_SOFT, c.gain, .5f); c.level = LOUD[v.kind] * v.vel * (.55f * v.vel + .45f) * std::pow(10.f, .025f * dice(v.seed, 1)); c.ring = 318.31f * std::max(std::max(q, .5f / q) / color, .7071f / floor); c.high = 3 * c.wire * std::sqrt((1 + real(PD_WIDTH) * real(PD_WIDTH)) / q); ends(c, QUIET); }
  static void ends(Nums &c, float quiet) {                             // when a stroke is so many times below full. The drive lifts what is quiet, so then it takes longer
    const float deep = std::log(quiet * std::max(1e-3f, c.gain * c.even)); c.bodyEnds = c.tune > 0 ? c.hold + c.decay * deep + (c.skin > 0 ? 2 * deep : 0) : 0; c.wireEnds = 0; if (c.wire <= 0) return;
    const float d = deep + std::log(c.high), l = c.swell > 0 ? std::max(0.f, .25f * (d + std::log(c.swell))) : 0; float x = 1 + l; for (int i = 0; i < 3; i++) x = 1 + l + std::log(x);          // there x e^(1-x) has come down to e^-l
    c.wireEnds = std::max(0.f, std::min(std::max(c.stay + c.tail * d, c.swell > 0 ? c.when * x : 0.f), c.cut + 8 * d) + c.ring * deep); }

  // ---------------------------------------------------------------- a block before its filters: nothing but formulas of the time
  static double path(const Nums &c, double t) { return c.tune * t + c.knock * (1 - std::exp(-t / c.snap)) + c.dive * (1 - std::exp(-t / c.fall)); }          // how many turns the body has made
  static double fraction(double x) { return x - std::floor(x); }
  static Turn follow(const Nums &x, const Turn &a, const Nums &z, double t) { const double p = path(x, t), q = path(z, t); return {(float)fraction(a.body + p - q), (float)fraction(a.skin + p * x.second - q * z.second), (float)(a.six + (x.base - z.base) * t)}; }          // with these z goes on, at that time, where x is
  static f4 falling(f4 t, float from, float tau) { return four::exp4(four::between4((t - from) * (-1 / tau), -87.f, 0.f)); }          // 1 until `from`, then e^-(t - from) / tau
  __attribute__((noinline)) static void heat(const Nums &c, uint32_t seed, const Turn &turn, int k, Heat &o) {          // k: how many samples after the stroke the block begins
#pragma clang fp reassociate(off) contract(off)
    using namespace four; static constexpr double SIX[6] = {1, 1.387, 1.721, 2.143, 2.671, 3.317}; const double t0 = k * c.ms;
    const auto n = [](int i) { return (f4){0, 1, 2, 3} + (float)(4 * i); }; const auto time = [&](int i) { return mad(n(i), (f4)(float)c.ms, (f4)(float)t0); }; const auto put = [](float *to, int i, f4 v) { std::memcpy(to + 4 * i, &v, sizeof v); };
    if (t0 < c.bodyEnds) {
      const f4 kn = (f4)(float)(c.knock * std::exp(-t0 / c.snap)), di = (f4)(float)(c.dive * std::exp(-t0 / c.fall)); const double p = path(c, t0); const f4 p0 = (f4)(float)fraction(p + turn.body), q0 = (f4)(float)fraction(p * c.second + turn.skin);
      for (int i = 0; i < 4; i++) { const f4 t = time(i), way = mad(di, c.dived[i], mad(kn, c.knocked[i], n(i) * (float)(c.tune * c.ms))); f4 y = sine4of(p0 + way) * falling(t, c.hold, c.decay); if (c.skin > 0) y = mad(sine4of(mad(way, (f4)c.second, q0)), c.skin * falling(t, 0, c.skinny), y); put(o.body, i, y * __builtin_elementwise_min(t * (1 / c.rise), (f4)1.f)); }
    } else std::memset(o.body, 0, sizeof o.body);
    o.wires = c.wire > 0 && t0 < c.wireEnds; if (!o.wires) { std::memset(o.mid, 0, sizeof o.mid); std::memset(o.side, 0, sizeof o.side); return; }
    f4 six[4] = {(f4)0.f, (f4)0.f, (f4)0.f, (f4)0.f}; if (c.six > 0) for (int j = 0; j < 6; j++) {          // up at 0, down at a half. Within a sample of a jump it is rounded off, which takes away most of what would come back down as a wrong tone: enough for metal at this rate
      const double each = c.base * c.ms * SIX[j]; const f4 z0 = (f4)(float)(2 * fraction((c.base * t0 + turn.six) * SIX[j] + .17 * j)), step = (f4)(float)(2 * each); const float un = (float)(.5 / each);
      for (int i = 0; i < 4; i++) { const f4 z = mad(n(i), step, z0), m = __builtin_elementwise_roundeven(z), d = (z - m) * un, near = __builtin_elementwise_max(1.f - __builtin_elementwise_abs(d), (f4)0.f); six[i] += float4(bits4(mad(-near, near, (f4)1.f)) ^ (bits4(d) & (i4)INT32_MIN) ^ (__builtin_convertvector(m, i4) << 31)); } }
    const uint32_t s = seed * 31 + 5;
    for (int i = 0; i < 4; i++) {
      const f4 t = time(i); const u4 at = (u4){0, 1, 2, 3} + (uint32_t)(k + 4 * i); f4 w = falling(t, c.stay, c.tail); if (c.swell > 0) { const f4 u = t * (1 / c.when), z = u * falling(u, 0, 1) * 2.71828183f, zz = z * z; w = mad(zz * zz, (f4)c.swell, w); }
      w = w * falling(t, c.cut, 8) * __builtin_elementwise_min(t * (1 / .15f), (f4)1.f); put(o.mid, i, w * mad(white4(s, at), (f4)c.mid, six[i] * c.six)); put(o.side, i, w * c.side * white4(s + 1, at)); }
  }
  __attribute__((noinline)) static void between(Heat &a, const Heat &z) { for (int i = 0; i < BLOCK; i++) { const float u = (float)(i + 1) * (1.f / BLOCK); a.body[i] += u * (z.body[i] - a.body[i]); a.mid[i] += u * (z.mid[i] - a.mid[i]); a.side[i] += u * (z.side[i] - a.side[i]); } a.wires |= z.wires; }          // while a value moves: out of the block as it was into the one as it is going to be

  // ---------------------------------------------------------------- the same through its filters and the drive
  static f2 mad2(f2 a, f2 b, f2 c) { return __builtin_elementwise_fma(a, b, c); }
  __attribute__((noinline)) static void wires(Voice &v, const Nums &c, const float *mid, const float *side, float *M, float *S, int n) {          // 24 dB under the floor, then the band: middle and side next to each other
#pragma clang fp reassociate(off) contract(off)
    float *u = v.under, *w = v.band; f2 a = {u[0], u[1]}, b = {u[2], u[3]}, p = {u[4], u[5]}, q = {u[6], u[7]}, s = {w[0], w[1]}, t = {w[2], w[3]}; const f2 g = (f2)c.fg, k = (f2)-1.41421356f, h = (f2)c.bg;
    for (int i = 0; i < n; i++) {
      f2 x = {mid[i], side[i]}, y = c.fa * mad2(g, x - b, a), z = mad2(g, y, b); a = y + y - a; b = z + z - b; x = mad2(k, y, x) - z; y = c.fa * mad2(g, x - q, p); z = mad2(g, y, q); p = y + y - p; q = z + z - q; x = mad2(k, y, x) - z;
      y = c.ba * mad2(h, x - t, s); z = mad2(h, y, t); s = y + y - s; t = z + z - t; y = c.bk * y; M[i] = y.x; S[i] = y.y; }
    u[0] = a.x; u[1] = a.y; u[2] = b.x; u[3] = b.y; u[4] = p.x; u[5] = p.y; u[6] = q.x; u[7] = q.y; w[0] = s.x; w[1] = s.y; w[2] = t.x; w[3] = t.y; }
  __attribute__((noinline)) static void through(Voice &v, const Nums &a, const Nums &z, const Heat &o, const float *fade, int from, int n, float *L, float *R) {          // a, z: how things stand when the block begins and when it ends
#pragma clang fp reassociate(off) contract(off)
    float M[BLOCK] = {}, S[BLOCK] = {}, X[2][BLOCK + 1], y[2][BLOCK], gain[BLOCK], even[BLOCK]; if (o.wires) wires(v, z, o.mid + from, o.side + from, M, S, n); const float dg = z.gain - a.gain, de = z.even - a.even;
    for (int i = 0; i < n; i++) { const float u = (float)(from + i + 1) * (1.f / BLOCK); gain[i] = __builtin_fmaf(u, dg, a.gain); even[i] = __builtin_fmaf(u, de, a.even); }
    X[0][0] = v.x1[0]; X[1][0] = v.x1[1]; for (int i = 0; i < n; i++) { const float m = o.body[from + i] + M[i]; X[0][i + 1] = (m + S[i]) * gain[i]; X[1][i + 1] = (m - S[i]) * gain[i]; } v.x1[0] = X[0][n]; v.x1[1] = X[1][n]; bent(D_SOFT, X[0] + 1, y[0], n); bent(D_SOFT, X[1] + 1, y[1], n);
    f2 s = {v.top[0], v.top[1]}, t = {v.top[2], v.top[3]}, e = (f2)0.f; const f2 g = (f2)z.tg;
    for (int i = 0; i < n; i++) { const f2 x = (f2){y[0][i], y[1][i]} * even[i], p = z.ta * mad2(g, x - t, s), q = mad2(g, p, t); s = p + p - s; t = q + q - t; const f2 sum = mad2(q, (f2)(z.level * fade[i]), (f2){L[i], R[i]}); L[i] = sum.x; R[i] = sum.y; e = q; }
    v.top[0] = s.x; v.top[1] = s.y; v.top[2] = t.x; v.top[3] = t.y; v.last[0] = e.x * (z.level * fade[n - 1]); v.last[1] = e.y * (z.level * fade[n - 1]); }

  // ---------------------------------------------------------------- fading, and values that move
  static float soft(float u) { return u * u * __builtin_fmaf(-2.f, u, 3.f); }          // 0 to 1 without a corner
  float loudness(const Voice &v, int i) const { return (v.in > i ? soft(1 - (float)(v.in - i) / (float)samples(FADE)) : 1.f) * (v.len ? v.out > i ? v.high * soft((float)(v.out - i) / (float)v.len) : 0.f : 1.f); }          // how much of a stroke there is, i samples from now
  void fade(Voice &v, float ms) { const int n = samples(ms); if (v.kind < 0 || (v.len && v.out <= n)) return; v.high = loudness(v, 0); v.in = 0; v.out = v.len = (int16_t)n; }          // out of what there is of it at this moment, and never slower than it was going already
  void next(int lane, const Voice &v, uint16_t (&to)[PADN]) const { for (int i = 0; i < PADN; i++) to[i] = (uint16_t)(v.way[i] + (int)std::lround(((int)aim(lane, i) - (int)v.way[i]) / (double)v.left)); }          // where its values stand a block later
  void stand(int lane, Voice &v) {                                     // its values stay where they are at this moment, in the middle of a block as well, and its blocks are counted from here
    if (v.left > 0 && reads(lane, v)) { const int b = (v.k - v.grid) & (BLOCK - 1); uint16_t to[PADN]; next(lane, v, to); Nums a, z; reckon(a, v, v.way); for (int i = 0; i < PADN; i++) v.way[i] = (uint16_t)(v.way[i] + ((int)to[i] - (int)v.way[i]) * b / BLOCK); reckon(z, v, v.way); v.turn = follow(a, v.turn, z, v.k * a.ms); }
    v.left = 0; v.grid = v.k; }
  void go(int lane, Voice &v) { if (reads(lane, v)) for (int i = 0; i < PADN; i++) if (aim(lane, i) != v.way[i]) { v.left = (int16_t)std::max(1, samples(GLIDE) / BLOCK); v.grid = v.k; return; } }          // off to where the kit wants them. If they are there already nothing happens, not to a single bit

  // ---------------------------------------------------------------- a stroke, and a pad
  int play(int lane, Voice &v, float *L, float *R, int n) {            // n more samples of it, added to what is there. How many of them it sounded for
    Nums a, z; reckon(a, v, v.way); int done = 0;
    while (done < n && v.kind >= 0) {
      const int b = (v.k - v.grid) & (BLOCK - 1), m = std::min(BLOCK - b, n - done), k = v.k - b; const bool moves = v.left > 0 && reads(lane, v); Heat o; heat(a, v.seed, v.turn, k, o); uint16_t to[PADN]; Turn turn;
      if (moves) { next(lane, v, to); reckon(z, v, to); turn = follow(a, v.turn, z, (k + BLOCK / 2) * a.ms); Heat p; heat(z, v.seed, turn, k, p); between(o, p); }
      float f[BLOCK]; const bool fades = v.in > 0 || v.len; for (int i = 0; i < m; i++) f[i] = fades ? loudness(v, i) : 1.f; through(v, a, moves ? z : a, o, f, b, m, L + done, R + done);
      v.k += m; done += m; v.in = (int16_t)std::max(0, v.in - m); v.out = (int16_t)std::max(0, v.out - m); if (b + m < BLOCK) continue;
      if (moves) { std::memcpy(v.way, to, sizeof to); v.turn = turn; v.left--; a = z; } if (v.k * a.ms >= a.over() || (v.len && v.out <= 0)) v.kind = -1; }
    return done; }
  __attribute__((noinline)) bool one(int lane, float *l, float *r, int n) {
#pragma clang fp reassociate(off) contract(off)
    Pad &p = pad[lane]; if (p.v[0].kind < 0 && p.v[1].kind < 0 && p.restLeft <= 0 && p.ring <= 0) return false; float L[64] = {}, R[64] = {}; const int m = n * over, tail = over > 1 ? 256 : 0; int there = 0; for (Voice &v : p.v) if (v.kind >= 0) there = std::max(there, play(lane, v, L, R, m));
    if (p.restLeft > 0) { const float un = 1.f / (float)samples(FADE); const int k = std::min(m, (int)p.restLeft); for (int i = 0; i < k; i++) { const float u = soft((float)(p.restLeft - i) * un); L[i] = __builtin_fmaf(p.rest[0], u, L[i]); R[i] = __builtin_fmaf(p.rest[1], u, R[i]); } p.restLeft = (int16_t)(p.restLeft - k); there = std::max(there, k); }
    const int ring = there ? tail - n + there / over : p.ring - n, live = std::min(n, n + ring); p.ring = (int16_t)std::max(0, ring);          // what the half-band still has in it when the last stroke is over: down to next to nothing after 256 frames, and then it is nothing
    if (over > 1) p.half.down(L, R, l, r, live); else { std::memcpy(l, L, sizeof(float) * (size_t)live); std::memcpy(r, R, sizeof(float) * (size_t)live); } if (ring <= 0) { std::memset(l + live, 0, sizeof(float) * (size_t)(n - live)); std::memset(r + live, 0, sizeof(float) * (size_t)(n - live)); p.half = Half(); }
    float most = 0; for (int i = 0; i < n; i++) most = std::max(most, std::max(std::fabs(l[i]), std::fabs(r[i]))); p.loud = std::max(most, p.loud * std::exp(-(float)n / (.03f * sr))); return true; }

  // ---------------------------------------------------------------- what brontes.seam.h promises
  void init(float rate) { *this = Hearth(); sr = std::max(8000.f, rate); over = sr < 88000 ? 2 : 1; }          // from 88.2 kHz on the rate of the app is enough
  Drums *wear(Drums *n) {
    Drums *old = cur; if (n == old) return nullptr; if (old) for (int l = 0; l < PADS; l++) for (Voice &v : pad[l].v) if (v.left > 0) stand(l, v);          // without an old one they are guests: they came from a twin, and what moved there goes on moving
    cur = n; fresh = n && n->whole; for (int l = 0; l < PADS; l++) for (Voice &v : pad[l].v) if (v.left <= 0) go(l, v); return old; }
  const Drums *turn() { const bool news = fresh; fresh = false; return news ? cur : nullptr; }
  Drums *leave() { Drums *old = cur; cur = nullptr; fresh = false; return old; }
  bool has(int lane) const { return cur && cur->kind[lane & 7] >= 0 && cur->kind[lane & 7] < PADKINDS; }
  double lasts(int lane) const { lane &= 7; if (!has(lane)) return 0; Voice v; v.kind = (int8_t)cur->kind[lane]; v.vel = 1; for (int i = 0; i < PADN; i++) v.way[i] = aim(lane, i); Nums c; reckon(c, v, v.way); ends(c, 1e3f); return std::min(1.5, c.over() * .001); }          // until its peaks are 60 dB under full
  void hit(const Stroke &e) {
    const int lane = e.lane & 7; if (!has(lane)) return; const auto number = [](double x, double lo, double hi) { return x > lo ? std::min(x, hi) : lo; };          // what is no number is lo
    Voice v; v.kind = (int8_t)cur->kind[lane]; v.vel = (float)number(e.vel, 0, 1); v.up = e.up == e.up ? std::clamp(e.up, -60.f, 60.f) : 0; v.seed = e.seed; for (int i = 0; i < PADN; i++) v.way[i] = aim(lane, i);
    if (const int age = (int)std::llround(number(e.late, 0, 60) * sr) * over; age > 0) {          // struck a while ago: what its filters would have heard just before is run through them, unheard, from a little further back than they can remember
      Nums c; reckon(c, v, v.way); if (age * c.ms >= c.over()) return; v.k = std::max(0, age - samples(7 * c.ring + 1)) & ~(BLOCK - 1); while (v.k < age && v.kind >= 0) { float nowhere[2][64] = {}; play(lane, v, nowhere[0], nowhere[1], std::min(64, age - v.k)); } if (v.kind < 0) return; v.in = (int16_t)samples(FADE); }
    Pad &p = pad[lane]; if (const Voice &w = p.v[0]; w.kind >= 0 && w.k > 0 && w.in < samples(FADE)) {          // two strokes at the same moment are one, the last: of the other nobody has heard a sample, so there is nothing to fade
      if (p.v[1].kind >= 0) { const float u = p.restLeft > 0 ? soft((float)p.restLeft / (float)samples(FADE)) : 0; for (int c = 0; c < 2; c++) p.rest[c] = p.rest[c] * u + p.v[1].last[c]; p.restLeft = (int16_t)samples(FADE); }          // three within 3 ms: of the first one only its last sample is left, and that fades
      p.v[1] = p.v[0]; fade(p.v[1], FADE); }
    p.v[0] = v; }
  void choke(int lane) { for (Voice &v : pad[lane & 7].v) fade(v, CHOKE); }
  void lean(int lane, int value, float push) {
    lane &= 7; const int w = which(value); push = push == push ? std::clamp(push, -1.f, 1.f) : 0; if (w < 0 || by[lane][w] == push) return; for (Voice &v : pad[lane].v) if (v.left > 0) stand(lane, v); by[lane][w] = push; for (Voice &v : pad[lane].v) go(lane, v); }
  uint8_t run(Lanes &o, int n) { uint8_t m = 0; for (int l = 0; l < PADS; l++) if (one(l, o.l[l], o.r[l], std::clamp(n, 0, 32))) m = (uint8_t)(m | 1 << l); return m; }
  void tell(float (&age)[PADS], float (&level)[PADS]) const { for (int l = 0; l < PADS; l++) { const Voice &v = pad[l].v[0]; const bool on = v.kind >= 0; age[l] = on ? (float)v.k / (sr * (float)over) : -1; level[l] = on ? pad[l].loud : 0; } }
  void like(const Hearth &o) {                                         // o runs at the same rate. Its strokes and what HAMMER's knobs push are plain numbers; its kit belongs to it
    if (this == &o) return; Drums *mine = cur; const bool news = fresh; const float rate = sr; const int times = over; *this = o; cur = mine; fresh = news; sr = rate; over = times; for (int l = 0; l < PADS; l++) for (Voice &v : pad[l].v) if (v.left <= 0) go(l, v); }
};
static_assert(isHearth<Hearth>() && sizeof(Hearth) < 4096 && std::is_trivially_copyable_v<Hearth>);
}  // namespace ch::levi
