// What a mix is made of. It listens to a whole song that goes by, faster than it plays, and says afterwards how much there is in every third of an octave over the loud parts, in the middle and at the sides,
// how much lies so deep that few speakers can play it, how much of the bass is off the middle, whether it is harsh, and how the voice stands against everything else where words are understood.
// The report on the mix (host/finish.mm) and the song it is held against (host/hark.mm) are both made of this.
#pragma once
#include "dsp.h"
#include "loud.h"

namespace ch {
struct Balance {
  static constexpr int LG = 15, N = 1 << LG, HOP = N / 2, THIRDS = 31; static double centre(int i) { return 1000 * std::pow(10, (i - 17) / 10.); }          // the thirds from 20 Hz to 20 kHz
  static constexpr double DEEP = 38, BASS = 120, WORDS0 = 1000, WORDS1 = 4000, SONG = 8;          // SONG: what is that much quieter than the loudest places isn't one of the loud parts, and has no say
  // One look at two thirds of a second. They overlap by half
  struct Slice { float mid[THIRDS], side[THIRDS], deep, low, lowSide, ear, voice, rest; };
  // What came of it, in decibels. mid, side: every third, against everything there is. deep: what lies under 38 Hz against the bass above it. wide: the sides of the bass against its middle. harsh: how far 2.5 to 4 kHz stick out of a line
  // drawn from what lies below them to what lies above them. voice: the voice against all the rest from 1 to 4 kHz, wherever both are heard; sung: whether there was one
  struct Sum { float mid[THIRDS], side[THIRDS]; double deep = 0, wide = -80, harsh = 0, voice = 0; bool any = false, sung = false; double at(int i) const { return 10 * std::log10(std::pow(10, mid[i] / 10.) + std::pow(10, side[i] / 10.)); } };
  double sr; RFft f{LG}; std::vector<float> win = std::vector<float>(N), x[4], re = std::vector<float>(N / 2), im = re, w = win; int got = 0; bool parts = false; std::vector<Slice> all; int lo[THIRDS], hi[THIRDS]; double ears[THIRDS];
  explicit Balance(double rate = 48000) : sr(rate) {
    for (auto &q : x) q.assign(N, 0.f); for (int i = 0; i < N; i++) win[(size_t)i] = .5f - .5f * (float)std::cos(2 * M_PI * i / N); const Weigh k(sr); auto on = [](double b0, double b1, double b2, double a1, double a2, double u) { const double c = std::cos(u), s = std::sin(u), c2 = std::cos(2 * u), s2 = std::sin(2 * u), p = b0 + b1 * c + b2 * c2, q = b1 * s + b2 * s2, r = 1 + a1 * c + a2 * c2, t = a1 * s + a2 * s2; return (p * p + q * q) / (r * r + t * t); };
    for (int i = 0; i < THIRDS; i++) { const double c = centre(i), u = 2 * M_PI * c / sr; lo[i] = bin(c * std::pow(10, -.05)); hi[i] = std::max(lo[i] + 1, bin(c * std::pow(10, .05))); ears[i] = c < sr * .49 ? on(k.b0, k.b1, k.b2, k.a1, k.a2, u) * on(1, -2, 1, k.c1, k.c2, u) : 0; }
  }
  int bin(double hz) const { return std::clamp((int)std::ceil(hz * N / sr), 1, N / 2); }
  // voice and rest, if they are known: the voice of the song by itself, and everything else, each on one speaker
  void add(const float *l, const float *r, int n, const float *voice = nullptr, const float *rest = nullptr) {
    parts |= voice != nullptr; for (int a = 0; a < n;) { const int m = std::min(n - a, N - got); for (int i = 0; i < m; i++) { x[0][(size_t)(got + i)] = .5f * (l[a + i] + r[a + i]); x[1][(size_t)(got + i)] = .5f * (l[a + i] - r[a + i]); } if (voice) { std::copy_n(voice + a, m, x[2].begin() + got); std::copy_n(rest + a, m, x[3].begin() + got); } got += m; a += m; if (got == N) look(); }
  }
  Sum sum() const {
    Sum s; std::fill_n(s.mid, THIRDS, -80.f); std::fill_n(s.side, THIRDS, -80.f); if (all.empty()) return s; std::vector<float> e; for (auto &q : all) e.push_back(q.ear); std::sort(e.begin(), e.end()); const float top = e[(size_t)((double)(e.size() - 1) * .95)]; if (top < 1e-9f) return s; const float from = top * (float)std::pow(10, -SONG / 10);
    double m[THIRDS] = {0}, d[THIRDS] = {0}, deep = 0, low = 0, lowS = 0, t = 0; for (auto &q : all) if (q.ear >= from) { for (int i = 0; i < THIRDS; i++) { m[i] += q.mid[i]; d[i] += q.side[i]; t += q.mid[i] + q.side[i]; } deep += q.deep; low += q.low; lowS += q.lowSide; } const auto db = [](double v) { return std::max(-80., 10 * std::log10(v + 1e-30)); };
    s.any = true; for (int i = 0; i < THIRDS; i++) { s.mid[i] = (float)db(m[i] / t); s.side[i] = (float)db(d[i] / t); } s.deep = db(deep / (low + 1e-20)); s.wide = db(lowS / (deep + low + 1e-20)); const auto mean = [&](int a, int z) { double v = 0; for (int i = a; i <= z; i++) v += s.at(i); return v / (z - a + 1); }; const double u = (std::log10(3150) - std::log10(1000)) / (std::log10(8000) - std::log10(1000)); s.harsh = mean(21, 23) - ((1 - u) * mean(16, 18) + u * mean(25, 27));
    if (parts) { float v = 0, r = 0; for (auto &q : all) { v = std::max(v, q.voice); r = std::max(r, q.rest); } std::vector<double> l; if (v > 1e-9f) for (auto &q : all) if (q.voice > v * .01f && q.rest > r * .003f) l.push_back(db(q.voice / q.rest)); if (l.size() > 1) { std::sort(l.begin(), l.end()); s.sung = true; s.voice = l[l.size() / 2]; } }
    return s;
  }
 private:
  void look() {
    Slice q{}; const double g = 1. / ((double)N * N); for (int c = 0; c < (parts ? 4 : 2); c++) {
      vDSP_vmul(x[c].data(), 1, win.data(), 1, w.data(), 1, N); f.fwd(w.data(), re.data(), im.data()); auto from = [&](int a, int z) { double e = 0; for (int i = a; i < std::min(z, N / 2); i++) e += (double)re[(size_t)i] * re[(size_t)i] + (double)im[(size_t)i] * im[(size_t)i]; return e * g; };
      if (c < 2) { for (int i = 0; i < THIRDS; i++) { const double e = from(lo[i], hi[i]); (c ? q.side : q.mid)[i] = (float)e; q.ear += (float)(e * ears[i]); } if (c) q.lowSide = (float)from(bin(12), bin(BASS)); else { q.deep = (float)from(bin(12), bin(DEEP)); q.low = (float)from(bin(DEEP), bin(BASS)); } } else (c == 2 ? q.voice : q.rest) = (float)from(bin(WORDS0), bin(WORDS1));
      std::copy(x[c].begin() + HOP, x[c].end(), x[c].begin()); }
    got = HOP; all.push_back(q);
  }
};
}  // namespace ch
