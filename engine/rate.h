// From one sample rate to another, for files. Nobody waits for it in the audio thread, so it is made the long way: every new sample is worked out from 192 old ones around it. Up to 20 kHz nothing changes,
// and what the new rate has no room for is gone (120 dB down) instead of coming back as something else.
#pragma once
#include <algorithm>
#include <cmath>
#include <vector>
#ifdef __APPLE__
#include <Accelerate/Accelerate.h>
#endif

namespace ch {
struct Rates {
  static constexpr int T = 192, P = 4096; const float *x; long n, need; double step; bool round; std::vector<float> tab;          // T: how many old samples go into a new one. P: how finely the places between two old ones are told apart. round: it is a loop, so behind its end comes its beginning
  // stereo, one after the other. A loop stays as long as it was to the last fraction, or its seam would click: so its pitch gives way instead, by less than anybody can measure
  Rates(const float *s, long frames, double from, double to, bool loop) : x(s), n(frames), need(std::max(1L, std::lround((double)frames * to / from))), step(loop ? (double)frames / need : from / to), round(loop), tab((size_t)(P + 1) * T) {
    const double A = 120, beta = .1102 * (A - 8.7), wide = (A - 8) / (2.285 * 2 * M_PI * T), fc = to < from ? .5 * to / from - wide / 2 : .5; auto i0 = [](double v) { double a = 1, t = 1; for (int k = 1; k < 60; k++) { t *= v / (2 * k) * (v / (2 * k)); a += t; if (t < a * 1e-16) break; } return a; }; const double top = i0(beta);
    std::vector<double> h(T); for (int p = 0; p <= P; p++) { double sum = 0; for (int k = 0; k < T; k++) { const double d = k - (T / 2 - 1) - (double)p / P, r = d / (T / 2.), y = 2 * M_PI * fc * d; h[(size_t)k] = std::fabs(r) >= 1 ? 0 : (std::fabs(d) < 1e-12 ? 2 * fc : std::sin(y) / (M_PI * d)) * i0(beta * std::sqrt(1 - r * r)) / top; if (std::fabs(h[(size_t)k]) < 1e-13) h[(size_t)k] = 0; sum += h[(size_t)k]; } for (int k = 0; k < T; k++) tab[(size_t)p * T + (size_t)k] = (float)(h[(size_t)k] / sum); }
  }
  // Any piece of it, also several at once: nothing is written down but what it gives back
  void get(long at, long count, float *to) const {
    if (count < 1) return; const long from = (long)std::floor(at * step) - (T / 2 - 1), w = (long)std::floor((at + count - 1) * step) + T / 2 + 2 - from; std::vector<float> L((size_t)w), R((size_t)w); for (long k = 0; k < w; k++) { long q = from + k; if (round) q = (q % n + n) % n; const bool in = q >= 0 && q < n; L[(size_t)k] = in ? x[q * 2] : 0; R[(size_t)k] = in ? x[q * 2 + 1] : 0; }
    for (long m = 0; m < count; m++) {
      const double u = (at + m) * step, fl = std::floor(u), f = (u - fl) * P; const long i = (long)fl - (T / 2 - 1) - from; const int p = std::min(P - 1, (int)f); const float y = (float)(f - p), *a = &tab[(size_t)p * T], *b = a + T, *l = &L[(size_t)i], *r = &R[(size_t)i]; float la, lb, ra, rb;
#ifdef __APPLE__
      vDSP_dotpr(l, 1, a, 1, &la, T); vDSP_dotpr(r, 1, a, 1, &ra, T); if (y > 0) { vDSP_dotpr(l, 1, b, 1, &lb, T); vDSP_dotpr(r, 1, b, 1, &rb, T); } else lb = la, rb = ra;
#else
      la = lb = ra = rb = 0; for (int k = 0; k < T; k++) { la += l[k] * a[k]; lb += l[k] * b[k]; ra += r[k] * a[k]; rb += r[k] * b[k]; }
#endif
      to[m * 2] = la + (lb - la) * y; to[m * 2 + 1] = ra + (rb - ra) * y; }
  }
};
}  // namespace ch
