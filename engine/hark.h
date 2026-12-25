// What you hear the mix through for a while: one speaker, twenty decibels quieter, only its low end, only its sides, a phone. And a finished song of your own beside it, to hold it against.
// All of this comes after the place where the mix is written down (Engine::master), so nothing that is bounced, filmed or recorded knows of it. When nobody asks for any of it, the sound goes by untouched
#pragma once
#include <atomic>
#include <memory>
#include "heads.h"

namespace ch {

enum Hark : uint8_t { HK_ALL, HK_LOW, HK_SIDES, HK_PHONE, NHARK };
enum HarkDo { HD_ONLY, HD_MONO, HD_DIM, HD_REFER, HD_GAIN, HD_SHIFT, HD_FILE };          // what C_HARK does: a

// A finished song, as it lies on the disk. at: the place of each of its beats in frames, from its first bar line to its last, so they are whole bars. Behind the last one it begins again
struct Refer : Thing { std::shared_ptr<Sample> s; std::vector<double> at; };

struct Harker {
  Refer *ref = nullptr; uint8_t only = HK_ALL; bool mono = false, dim = false, on = false; float gain = 1; double shift = 0;          // what is asked for. on: the other song instead of the mix. shift: how many beats further on in it we are than in ours
  std::atomic<float> place{-1};                                               // how far into its file it is, in seconds. Below nothing while it doesn't play
  ~Harker() { delete ref; }

  void set(const int what, const int b, const float v, const double x) {
    if (what == HD_ONLY) only = (uint8_t)clampv(b, 0, NHARK - 1); else if (what == HD_MONO) mono = b; else if (what == HD_DIM) dim = b; else if (what == HD_REFER) on = b; else if (what == HD_GAIN) gain = clampv(v, 0.f, 8.f); else if (what == HD_SHIFT) { shift = x; anew = true; }
  }
  Thing *take(Refer *r) { Refer *old = ref; ref = r; reads = false; if (!r) on = false; return old; }          // another one, or none. The one before goes back to whoever made it
  bool idle() const { return only == HK_ALL && !mono && !dim && !on && w[HK_ALL] == 1 && !mo && di == 1 && !rf; }

  // L, R: what goes to the speakers, already as loud as their volume g makes it. t: where the song is in this buffer. late: how many frames ago what is heard now was played
  void run(float *L, float *R, const int n, const float g, const Timeline &t, const int late, const int64_t clock, const float sr) {
    if (sr != rate) { rate = sr; tune(); } const float k = 1.f / (.015f * sr), slow = 1 - std::exp(-1.f / (.12f * sr)); if (g0 < 0) g0 = g; const float dg = (g - g0) / (float)n; if (ref) follow(t, late, clock);
    const bool low = only == HK_LOW || w[HK_LOW] > 0, sides = only == HK_SIDES || w[HK_SIDES] > 0, phone = only == HK_PHONE || w[HK_PHONE] > 0; if (!low) for (auto &f : lp) for (auto &b : f) b.clear(); if (!phone) for (auto &b : ph) b.clear();
    if (rf <= 0) gg = gain; const bool here = ref && (on || rf > 0); if (!here) { reads = false; rf = 0; }
    for (int i = 0; i < n; i++) {
      g0 += dg; float l = L[i], r = R[i];
      if (here) { float a = 0, b = 0; next(clock + i, a, b); gg += (gain - gg) * slow; rf = clampv(rf + (on ? k : -k), 0.f, 1.f); l += (a * gg * g0 - l) * rf; r += (b * gg * g0 - r) * rf; }
      for (int q = 0; q < NHARK; q++) w[q] = clampv(w[q] + (only == q ? k : -k), 0.f, 1.f); mo = clampv(mo + (mono ? k : -k), 0.f, 1.f); di += clampv((dim ? .1f : 1.f) - di, -k, k);
      float x = l * w[HK_ALL], y = r * w[HK_ALL]; const float m = (l + r) * .5f;
      if (low) { x += lp[0][1].tick(lp[0][0].tick(l)) * w[HK_LOW]; y += lp[1][1].tick(lp[1][0].tick(r)) * w[HK_LOW]; }
      if (sides) { const float s = (l - r) * .5f * w[HK_SIDES]; x += s; y += s; }          // on both speakers alike: turned against each other they would cancel out in the middle of the room
      if (phone) { float s = m; for (auto &b : ph) s = b.tick(s); s *= .8f * w[HK_PHONE]; x += s; y += s; }
      const float c = (x + y) * .5f; x += (c - x) * mo; y += (c - y) * mo; L[i] = x * di; R[i] = y * di;
    }
    g0 = g; if (!on && rf <= 0) reads = false; place.store(here && reads && pos >= 0 ? (float)((double)pos / sr) : -1.f, std::memory_order_relaxed);
  }

 private:
  struct Turn { int64_t at; double beat; }; static constexpr int FADE = 480; static constexpr double NOWHERE = 1e9;
  float w[NHARK] = {1, 0, 0, 0}, mo = 0, di = 1, rf = 0, gg = 1, g0 = -1, rate = 0; Biquad lp[2][2], ph[5]; bool reads = false, anew = false; int64_t pos = -1, old = -1; int xf = FADE; Turn turn[16]; int nt = 0;
  void tune() {
    for (auto &f : lp) for (auto &b : f) b.set(BQ_LP, 120, rate, .7071);                    // two alike, one behind the other: 24 dB an octave
    ph[0].set(BQ_HP, 380, rate, .5412); ph[1].set(BQ_HP, 380, rate, 1.3066); ph[2].set(BQ_BELL, 1050, rate, 1.2, 4); ph[3].set(BQ_BELL, 3300, rate, 1.4, 5); ph[4].set(BQ_LP, 9500, rate, .7071);          // what is left of music on a phone that lies on the table
  }
  // Where in the other song a beat of ours is
  int64_t spot(double beat) const { const auto &a = ref->at; const double all = (double)a.size() - 1; if (all < 1 || beat > NOWHERE) return -1; double b = beat + shift; b -= std::floor(b / all) * all; const int i = clampv((int)b, 0, (int)all - 1); return (int64_t)std::llround(a[(size_t)i] + (b - i) * (a[(size_t)i + 1] - a[(size_t)i])); }
  void go(int64_t to) { if (reads && to == pos) return; old = reads ? pos : -1; pos = to; xf = reads ? 0 : FADE; reads = true; }
  // Our song jumps, and the other one jumps with it, when the jump is heard. Between two jumps it just goes on at its own speed, frame by frame as it was made
  void follow(const Timeline &t, const int late, const int64_t clock) {
    if (!t.lines) return; const Line &a = t.line[0]; const double now = a.p < NOWHERE ? a.p - late * a.bpf : 2 * NOWHERE;
    if (!reads || anew) { anew = false; if (on) go(spot(now)); nt = 0; for (int i = 0; i < t.lines; i++) if (t.line[i].cut && i) add(clock + t.line[i].f + late, t.line[i].p); return; }
    for (int i = 0; i < t.lines; i++) if (t.line[i].cut) add(clock + t.line[i].f + late, t.line[i].p);
  }
  void add(int64_t at, double beat) { if (nt == 16) { std::copy(turn + 1, turn + 16, turn); nt--; } turn[nt++] = {at, beat}; }
  void read(int64_t p, float &l, float &r) const { const Sample &s = *ref->s; if (p < 0 || p >= (int64_t)s.n()) { l = r = 0; return; } l = s.l[(size_t)p]; r = s.r[(size_t)p]; }
  void next(int64_t frame, float &l, float &r) {
    while (nt && turn[0].at <= frame) { go(spot(turn[0].beat)); std::copy(turn + 1, turn + nt, turn); nt--; }
    if (!reads) { l = r = 0; return; } if (pos >= 0 && !ref->at.empty() && (double)pos >= ref->at.back()) go((int64_t)std::llround(ref->at.front()));
    read(pos, l, r); if (pos >= 0) pos++; if (xf < FADE) { float a, b; read(old, a, b); if (old >= 0) old++; const float u = (float)++xf / FADE; l = a + (l - a) * u; r = b + (r - b) * u; }
  }
};

}  // namespace ch
