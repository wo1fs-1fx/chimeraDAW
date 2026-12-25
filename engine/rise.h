// Hold to build, let go to drop. Held, the low end goes at once and a filter climbs after it, a noise comes up, and from the second bar on one beat of the music, one the snare falls on, is played again and again, in halves that get shorter.
// Let go, and on the next bar all of that is gone from one moment to the next, and something heavy lands there.
//
// How far it is depends on nothing but the beats it has been held for, so it rises the same way at any tempo. It lies over both decks, after everything else on the desk (desk.h), so it makes no difference which of them is playing, or whether both are.
#pragma once
#include "dsp.h"

namespace ch {
struct Rise {
  enum State { OFF, HELD, LEAVING, HIT };          // nothing. Somebody holds it. It has been let go of, and waits for the bar. What landed there rings out
  static constexpr double FULL = 16, LONG = 1.6;          // FULL: after so many beats it is as far up as it gets quickly; from there on it only creeps. LONG: seconds of music it can keep, one beat at 40 BPM
  State state = OFF; double t = 0, left = 0, grab = -1, base = 0, per = 0; int got = 0; float wet = 0, live = 1; MxFilter hp[2], nz[2], th, air[2]; Rng rng; std::vector<float> kl, kr; double ht = 0, ph = 0;          // t: beats since it began, counted from the beat before. left: what t was when it was let go of. grab: where in t the beat it keeps begins, base: the bar that beat is in. ht: seconds since it landed
  void init(float sr) { kl.assign((size_t)(LONG * sr), 0.f); kr = kl; }
  bool on() const { return state != OFF; }
  void hold() { if (state == HELD) return; if (state != LEAVING) { t = -1; grab = -1; got = 0; wet = 0; live = 1; for (auto &f : hp) f = MxFilter(); for (auto &f : nz) f = MxFilter(); rng = Rng(11); } state = HELD; }          // taken hold of again before it has landed: it goes on from there
  void letGo() { if (state == HELD) { state = LEAVING; left = t; } }
  void stop() { if (state == HELD || state == LEAVING) state = HIT, ht = 1e3; }          // at once, and nothing lands
  static float soft(double x) { const float v = (float)clampv(x, 0., 1.); return v * v * (3 - 2 * v); }
  // How far up it is after so many beats, 0 to 1, and a little beyond for as long as it goes on. How long a piece of the beat goes round: x beats since the bar it was taken from began
  static double high(double b) { return b < FULL ? std::pow(std::max(0., b) / FULL, .85) : 1 + .25 * (1 - std::exp(-(b - FULL) / 16)); } static double piece(double x) { return x < 4 ? 1 : x < 8 ? .5 : x < 12 ? .25 : .125; }

  // pos: how many beats into its section the song is at the first of these frames. bpf: how many beats one frame lasts
  void run(float *l, float *r, int m, double pos, double bpf, float sr) {
    if (!(bpf > 1e-9)) { stop(); bpf = 2. / sr; }          // the music stands still
    if (t < 0) t = std::max(0., pos - std::floor(pos + 1e-9)); int end = m; bool lands = false; if (state == LEAVING) { double b = 4 - std::fmod(std::max(0., pos), 4.); if (b > 4 - 1e-7) b = 0; const double most = std::ceil(left + 4 - 1e-6) - t; b = std::min(b, std::max(0., most)); const int o = (int)std::ceil(b / bpf - 1e-6); if (o < m) { end = o; lands = true; } }          // most: something shorter than a bar goes round, so the bar never comes. Then it is four beats later
    if (state == HELD || state == LEAVING) up(l, r, end, pos, bpf, sr);
    if (lands) { state = HIT; ht = 0; ph = 0; for (auto &f : air) f = MxFilter(); th = MxFilter(); th.set(F_LP12, 700, .1f, sr); for (auto &f : air) f.set(F_HP12, 5200, .1f, sr); }
    if (state == HIT) { const int a = lands ? end : 0; const float out = 1 / (.001f * sr); if (wet > 0) { float w = wet; up(l + a, r + a, m - a, pos + a * bpf, bpf, sr, out); wet = std::min(wet, w); } if (ht < 100) hit(l + a, r + a, m - a, sr); if (wet <= 0 && ht > 2.4) state = OFF; }
  }

 private:
  // out: how much of it goes with every frame, once it has landed
  void up(float *l, float *r, int m, double pos, double bpf, float sr, float out = 0) {
    if (m <= 0) return; const double q = high(t); const float fc = (float)(150 * std::pow(8., q)), nc = (float)(700 * std::pow(11., q)), na = (float)(.008 + .125 * std::pow(q, 1.7)), more = (float)(1 + .35 * q), in = 1 / (.010f * sr), cut = 1 / (.001f * sr); for (auto &f : hp) f.set(F_HP24, fc, .30f, sr); for (auto &f : nz) f.set(F_BP, nc, .34f, sr); const double k0 = std::round(pos - t);
    if (grab < 0 && !out) { const double n = std::ceil(t - 1e-9); if (n >= 4 && n < t + m * bpf && (long)std::llround(n + k0) % 2 != 0) { grab = n; base = n - (double)(((long)std::llround(n + k0) % 4 + 4) % 4); per = bpf; got = 0; } }          // the second or the fourth beat of a bar
    for (int i = 0; i < m; i++) {
      const double x = t + i * bpf; float a = l[i], b = r[i]; double pc = 1;
      if (grab >= 0 && x >= grab - 1e-9) { const double y = x - grab; if (y < 1 - 1e-9) { if (got < (int)kl.size()) { kl[(size_t)got] = a; kr[(size_t)got] = b; got++; } } else { pc = piece(x - base); live = std::max(0.f, live - cut); const double z = std::fmod(y + 1e-9, pc), n = pc / per; const double at = z / per; const int k = (int)at; const float w = (float)std::min({1., at / (.001 * sr), std::max(0., (n - at) / (.002 * sr))}); const float u = k < got ? kl[(size_t)k] : 0.f, v = k < got ? kr[(size_t)k] : 0.f; a = a * live + u * w; b = b * live + v * w; } }
      const double z = x / (grab >= 0 && x - grab >= 1 ? pc : 1.), s = z - std::floor(z); const float duck = .45f + .55f * soft(s * 1.7), n0 = rng.bi(), n1 = rng.bi(), na2 = na * duck; a = hp[0].tick(a) * more + nz[0].tick(n0 + .4f * n1) * na2; b = hp[1].tick(b) * more + nz[1].tick(n1 + .4f * n0) * na2;          // the noise gives way on every beat, and comes up behind it
      wet = clampv(wet + (out > 0 ? -out : in), 0.f, 1.f); l[i] += (a - l[i]) * wet; r[i] += (b - r[i]) * wet; }
    t += m * bpf;
  }
  // What lands there: a low tone that falls, a thud, and some air after it
  void hit(float *l, float *r, int m, float sr) {
    for (int i = 0; i < m; i++, ht += 1 / sr) { const float e = (float)ht; ph += (44 + 130 * std::exp(-e / .030f)) / sr; const float sub = .40f * std::sin(2 * PI * (float)(ph - std::floor(ph))) * std::exp(-e / .30f) * std::min(1.f, e / .0008f), n0 = rng.bi(), n1 = rng.bi(), thud = .30f * th.tick(n0) * std::exp(-e / .06f), w = .055f * std::exp(-e / .42f); l[i] += sub + thud + w * air[0].tick(n0); r[i] += sub + thud + w * air[1].tick(n1); }
  }
};
}  // namespace ch
