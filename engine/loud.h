// How loud a song is, measured the way everybody measures it who plays it afterwards (ITU-R BS.1770, EBU R 128): over the whole of it, how far its quiet and its loud parts lie apart, and how high it
// really goes, between its samples too. Everything here listens while the sound goes by, and keeps no more of a whole night than of a minute. And the last step of a bounce that is to be so and so loud
#pragma once
#include <Accelerate/Accelerate.h>
#include <atomic>
#include <cstdint>
#include <cstring>
#include <vector>
#include "dsp.h"

namespace ch {
// What lies between the samples. A loudspeaker is asked for a smooth line through all of them, and between two of them that can go higher than either. The line is read in seven places on the way from each to the next
struct Between {
  static constexpr int UP = 8, TAPS = 48, HALF = TAPS / 2, OLD = TAPS - 1; float h[UP - 1][TAPS], most = 1;          // most: how many times as high as the highest sample around it the line can possibly be
  Between() {
    auto bessel = [](double x) { double s = 1, t = 1; for (int k = 1; k < 40; k++) { t *= x / (2 * k) * (x / (2 * k)); s += t; } return s; };
    for (int k = 0; k < UP - 1; k++) { double c[TAPS], sum = 0, all = 0; for (int p = 0; p < TAPS; p++) { const double x = HALF - 1 + (k + 1.) / UP - p, u = x / HALF; c[p] = std::sin(M_PI * x) / (M_PI * x) * bessel(5.6 * std::sqrt(std::max(0., 1 - u * u))) / bessel(5.6); sum += c[p]; } for (int p = 0; p < TAPS; p++) { h[k][p] = (float)(c[p] / sum); all += std::fabs(c[p] / sum); } most = std::max(most, (float)all); }
  }
  static const Between &get() { static const Between b; return b; }
};
inline double inDb(double x) { return x > 1e-7 ? 20 * std::log10(x) : -140; }

// The highest point there has been: raw among the samples, top with what lies between them
struct Tops {
  std::vector<float> x[2] = {std::vector<float>(Between::OLD), std::vector<float>(Between::OLD)}, y; float raw = 0, top = 0;
  void add(const float *l, const float *r, int n) {
    const Between &b = Between::get(); constexpr int OLD = Between::OLD; for (int c = 0; c < 2; c++) { auto &v = x[c]; v.resize((size_t)(OLD + n)); std::memcpy(v.data() + OLD, c ? r : l, (size_t)n * sizeof(float)); float all = 0, now = 0, q = 0; vDSP_maxmgv(v.data() + OLD, 1, &now, (vDSP_Length)n); vDSP_maxmgv(v.data(), 1, &all, (vDSP_Length)(OLD + n)); raw = std::max(raw, now); top = std::max(top, raw);
      if (all * b.most > top) { y.resize((size_t)n); for (auto &h : b.h) { vDSP_conv(v.data(), 1, h, 1, y.data(), 1, (vDSP_Length)n, Between::TAPS); vDSP_maxmgv(y.data(), 1, &q, (vDSP_Length)n); top = std::max(top, q); } }          // where the samples are far too low for it, nothing between them can be higher than what there has been
      std::memmove(v.data(), v.data() + n, OLD * sizeof(float)); }
  }
};

// The ear of the standard: the highs count a little more, and from 60 Hz down the lows less and less
struct Weigh {
  double b0, b1, b2, a1, a2, c1, c2, z[2][4] = {{0}};
  explicit Weigh(double sr) { const double G = 3.999843853973347, Q = .7071752369554196, K = std::tan(M_PI * 1681.974450955533 / sr), Vh = std::pow(10, G / 20), Vb = std::pow(Vh, .4996667741545416), a0 = 1 + K / Q + K * K, q = .5003270373238773, g = std::tan(M_PI * 38.13547087602444 / sr), d = 1 + g / q + g * g; b0 = (Vh + Vb * K / Q + K * K) / a0; b1 = 2 * (K * K - Vh) / a0; b2 = (Vh - Vb * K / Q + K * K) / a0; a1 = 2 * (K * K - 1) / a0; a2 = (1 - K / Q + K * K) / a0; c1 = 2 * (g * g - 1) / d; c2 = (1 - g / q + g * g) / d; }
  inline double tick(int c, double x) { double *s = z[c]; const double y = b0 * x + s[0]; s[0] = b1 * x - a1 * y + s[1]; s[1] = b2 * x - a2 * y; const double o = y + s[2]; s[2] = -2 * y - c1 * o + s[3]; s[3] = y - c2 * o; return o; }
  void clear() { std::memset(z, 0, sizeof z); }
};

struct Loud {
  static constexpr int BINS = 9000; static constexpr double LOW = -70, FINE = .01;          // what is quieter than -70 is silence and doesn't count. From there up everything is counted into drawers a hundredth of a LU wide
  static double lu(double e) { return e > 1e-12 ? -.691 + 10 * std::log10(e) : -120; }
  struct Heap {
    std::vector<double> e = std::vector<double>(BINS), n = std::vector<double>(BINS);
    void add(double x) { const double l = lu(x); if (l <= LOW) return; const size_t i = (size_t)std::min(BINS - 1, (int)((l - LOW) / FINE)); e[i] += x; n[i]++; }
    double mean(int from) const { double s = 0, c = 0; for (size_t i = (size_t)from; i < BINS; i++) { s += e[i]; c += n[i]; } return c > 0 ? s / c : 0; }
    int gate(double under) const { const double m = mean(0); return m > 0 ? clampv((int)((lu(m) - under - LOW) / FINE), 0, BINS - 1) : 0; }          // what lies further than that below the middle of it all is a pause
    double at(int from, double share) const { double all = 0; for (size_t i = (size_t)from; i < BINS; i++) all += n[i]; double k = std::round((all - 1) * share); for (size_t i = (size_t)from; i < BINS; i++) if ((k -= n[i]) < 0) return LOW + (i + .5) * FINE; return LOW; }
  };
  double sr, acc = 0, ten[300] = {0}, most4 = -120, most30 = -120; int S, m = 0; int64_t n = 0; Weigh w; Tops tops; Heap four, thirty;          // ten: the last three seconds in hundredths of one. most4 and most30: the loudest 0.4 and the loudest 3 seconds
  explicit Loud(double rate = 48000) : sr(rate), S((int)std::lround(rate / 100)), w(rate) {}
  void clear() { *this = Loud(sr); }
  void add(const float *l, const float *r, int k) { for (int a = 0; a < k; a += 4096) some(l + a, r + a, std::min(4096, k - a)); }
  double last(int k) const { double s = 0; for (int i = 0; i < k; i++) s += ten[(n - 1 - i) % 300]; return s / k; }
  double lufs() const { if (n < 40) { double s = 0; for (int i = 0; i < n; i++) s += ten[i]; return std::max(LOW, lu(n ? s / n : m ? acc / m : 0)); } const double x = four.mean(four.gate(10)); return x > 0 ? lu(x) : LOW; }          // shorter than one block of 0.4 s: all there is of it
  double range() const { const int g = thirty.gate(20); return thirty.mean(g) > 0 ? thirty.at(g, .95) - thirty.at(g, .1) : 0; }          // from what a tenth of it is quieter than to what a twentieth is louder than
  double top() const { return inDb(tops.top); } double seconds() const { return n * .01; }
 private:
  void some(const float *l, const float *r, int k) {
    tops.add(l, r, k); for (int i = 0; i < k; i++) { const double a = w.tick(0, l[i]), b = w.tick(1, r[i]); acc += a * a + b * b; if (++m < S) continue;
      if (!(acc < 1e12)) { acc = 0; w.clear(); } ten[n++ % 300] = acc / S; acc = 0; m = 0; const bool whole = n % 10 == 0; if (n >= 40) { const double x = last(40); most4 = std::max(most4, lu(x)); if (whole) four.add(x); } if (n >= 300) { const double x = last(300); most30 = std::max(most30, lu(x)); if (whole) thirty.add(x); } }
  }
};

// A bounce that is to be louder than its peaks allow goes through two things. The first rounds off the tops of the waves, at twice the rate: a kick or a snare is only a few waves long, and nobody misses their tips,
// while a limiter would pull everything down with them. What it takes away is worked out by itself and taken off, so that everything it leaves alone stays what it was to the last bit
struct Shave {
  static constexpr int M = 24, LATE = Between::OLD - M / 2; float top, low; std::vector<float> x[2], half[2], mid, sum; float h[M]; double cut = 0, all = 0; float high = 0;          // top: where it ends, low: from where on it rounds. cut and all: how much it took away, and of how much
  explicit Shave(double topDb) : top((float)std::pow(10, topDb / 20)), low(top * .75f) { double s = 0; for (int i = 0; i < M; i++) { const double k = 2 * i - M + 1; h[i] = (float)(std::sin(M_PI * k / 2) / (M_PI * k / 2) * (.5 + .5 * std::cos(M_PI * k / (M + 1)))); s += h[i]; } for (float &v : h) v *= (float)(.5 / s); for (int c = 0; c < 2; c++) { x[c].assign(Between::OLD, 0.f); half[c].assign(M - 1, 0.f); } }
  inline float over(float v) const { const float a = std::fabs(v); if (a <= low) return 0; const float b = a - low, w = top - low, o = b >= 2 * w ? a - top : b * b / (4 * w); return v < 0 ? -o : o; }          // how much of it is too much: nothing up to low, all of what is above the top from a little over it, and gently from the one to the other
  void run(float *l, float *r, int n) {
    const Between &b = Between::get(); constexpr int OLD = Between::OLD; mid.resize((size_t)n); sum.resize((size_t)n);
    for (int c = 0; c < 2; c++) { float *io = c ? r : l; auto &v = x[c]; auto &e = half[c]; v.resize((size_t)(OLD + n)); std::memcpy(v.data() + OLD, io, (size_t)n * sizeof(float)); e.resize((size_t)(M - 1 + n)); vDSP_conv(v.data(), 1, b.h[Between::UP / 2 - 1], 1, mid.data(), 1, (vDSP_Length)n, Between::TAPS); for (int i = 0; i < n; i++) { high = std::max(high, std::fabs(mid[(size_t)i])); e[(size_t)(M - 1 + i)] = over(mid[(size_t)i]); }
      vDSP_conv(e.data(), 1, h, 1, sum.data(), 1, (vDSP_Length)n, M); for (int i = 0; i < n; i++) { const float a = v[(size_t)(i + M / 2)], o = .5f * over(a) + sum[(size_t)i]; high = std::max(high, std::fabs(a)); cut += o * o; all += a * a; io[i] = a - o; }
      std::memmove(v.data(), v.data() + n, OLD * sizeof(float)); std::memmove(e.data(), e.data() + n, (M - 1) * sizeof(float)); }
  }
  double much() const { return cut > 0 && all > 0 ? 10 * std::log10(cut / all) : -140; } double most() const { return std::max(0., inDb(high) - inDb(top)); }
};

// The second is the limiter. It has the whole file before it, so it sees every peak coming: it goes down over 4 ms and is there when the peak is. It comes back in two ways at once, quickly from a single peak
// and slowly from a bass that keeps pushing, or it would follow every single wave of that bass, which is what makes a limiter grind
struct Roof {
  int W, B; float ceil; double kf, ka, kr, f = 1, s = 1, b1, b2, mean = 0; std::vector<float> x[2], y, seg, dl[2], q1, q2; float prev = 0, least = 1; std::vector<std::pair<int64_t, float>> dq; size_t qh = 0, qn = 0; int64_t t = 0;
  Roof(double sr, double ceilDb) : W(((int)(.004 * sr) + 1) & ~1), B(W / 2 + 1), ceil((float)std::pow(10, ceilDb / 20)), kf(1 - std::exp(-1 / (.045 * sr))), ka(1 - std::exp(-1 / (.09 * sr))), kr(1 - std::exp(-1 / (.7 * sr))), b1(B), b2(B), q1((size_t)B, 1.f), q2((size_t)B, 1.f), dq((size_t)W + 2) { for (int c = 0; c < 2; c++) { x[c].assign(Between::OLD, 0.f); dl[c].assign((size_t)W + 1, 0.f); } }
  int late() const { return Between::HALF + W; }
  void run(float *l, float *r, int n) {
    const Between &b = Between::get(); constexpr int OLD = Between::OLD; seg.assign((size_t)n, 0.f); y.resize((size_t)n);
    for (int c = 0; c < 2; c++) { auto &v = x[c]; v.resize((size_t)(OLD + n)); std::memcpy(v.data() + OLD, c ? r : l, (size_t)n * sizeof(float)); for (auto &h : b.h) { vDSP_conv(v.data(), 1, h, 1, y.data(), 1, (vDSP_Length)n, Between::TAPS); vDSP_vmaxmg(y.data(), 1, seg.data(), 1, seg.data(), 1, (vDSP_Length)n); } }
    for (int i = 0; i < n; i++, t++) {
      const float a = x[0][(size_t)(i + Between::HALF - 1)], z = x[1][(size_t)(i + Between::HALF - 1)], pk = std::max({std::fabs(a), std::fabs(z), prev, seg[(size_t)i]}), need = pk > ceil ? ceil / pk : 1.f; prev = seg[(size_t)i];
      while (qn && dq[(qh + qn - 1) % dq.size()].second >= need) qn--; dq[(qh + qn++) % dq.size()] = {t, need}; if (dq[qh].first < t - W) { qh = (qh + 1) % dq.size(); qn--; } const double m = dq[qh].second;
      f = m < f ? m : f + (m - f) * kf; s += (m - s) * (m < s ? ka : kr); const float hold = (float)std::min(f, s); const size_t p = (size_t)(t % B); b1 += hold - q1[p]; q1[p] = hold; const float half = (float)(b1 / B); b2 += half - q2[p]; q2[p] = half; const float g = std::min(1.f, (float)(b2 / B));
      const size_t d = (size_t)(t % (W + 1)); dl[0][d] = a; dl[1][d] = z; const size_t o = (size_t)((t + 1) % (W + 1)); least = std::min(least, g); mean += g; l[i] = clampv(dl[0][o] * g, -ceil, ceil); r[i] = clampv(dl[1][o] * g, -ceil, ceil);
    }
    for (auto &v : x) std::memmove(v.data(), v.data() + n, OLD * sizeof(float));
  }
  double much() const { return t ? -inDb(mean / (double)t) : 0; } double most() const { return -inDb(least); }          // how far it was down in the middle of it all, and at the most
};

// A finished mix is brought to a loudness: one gain for all of it, and only if a peak would go over the ceiling, those two. What they take away in loudness is made good by going round again until it is as loud as it was
// to be, or until there is nothing left to take that wouldn't be missed
struct Aimed { double want = 0, was = Loud::LOW, is = Loud::LOW, topWas = -140, top = -140, range = 0, gain = 0, most = 0, grit = -140; bool met = false; int rounds = 0; };          // in dB. gain: by how much it was turned up. most: how much was taken off the highest peak. grit: how much of the sound was rounded away. met: it is as loud as it was to be, or so close that nobody hears the rest
// read(at, n, l, r): so many frames of it, from there. write(l, r, n): the next of what it has become. round: it is a loop, and what is heard before its beginning is its end. told(x): how far it is
template <class Read, class Write, class Told> Aimed aim(const Loud &was, long frames, double want, double ceil, bool round, const Read &read, const Write &write, const std::atomic<bool> &stop, const Told &told) {
  constexpr int N = 8192; Aimed z; z.want = want; z.was = z.is = was.lufs(); z.topWas = z.top = was.top(); z.range = was.range(); if (frames <= 0 || z.was <= Loud::LOW + .5) return z;
  std::vector<float> l(N), r(N); int turn = 0; double down = 0;
  auto pass = [&](double gain, bool roof, double top, bool keep, Loud &ear) {
    const double more = std::max(0., z.topWas + gain - top), share = .75 * clampv((more - 1) / 3, 0., 1.); Shave cut(top + more * (1 - share)); Roof lim(was.sr, top); const bool rounds = roof && share > 0; const float up = (float)std::pow(10, gain / 20); const long late = roof ? lim.late() + (rounds ? Shave::LATE : 0) : 0, pre = roof && round ? (long)(3 * was.sr) : 0; long out = 0;          // the first dB is the limiter's alone. From there on, more and more of it is rounded off
    for (long at = -pre; out < frames && !stop;) {
      long place = at; if (round) { place %= frames; if (place < 0) place += frames; } const int n = place < frames ? (int)std::min<long>(N, frames - place) : (int)std::min<long>(N, late); if (place < frames) read(place, n, l.data(), r.data()); else { std::fill(l.begin(), l.begin() + n, 0.f); std::fill(r.begin(), r.begin() + n, 0.f); }
      for (int i = 0; i < n; i++) { l[(size_t)i] *= up; r[(size_t)i] *= up; } if (rounds) cut.run(l.data(), r.data(), n); if (roof) lim.run(l.data(), r.data(), n);
      const int from = (int)std::clamp<long>(late - at, 0, n), k = (int)std::min<long>(n - from, frames - out); if (k > 0) { ear.add(l.data() + from, r.data() + from, k); if (keep) write(l.data() + from, r.data() + from, k); out += k; } at += n; told(1 - std::pow(.7, turn + (double)out / frames));
    }
    turn++; z.gain = gain; z.most = roof ? lim.most() + (rounds ? cut.most() : 0) : 0; z.grit = rounds ? cut.much() : -140; down = roof ? lim.much() : 0;
  };
  double g = std::min(want - z.was, 40.), top = ceil - .08; const bool roof = z.topWas + g > ceil; Loud ear(was.sr);
  if (roof) {                                // step by step, never more than 2 dB at once. By how much the last step made it louder says how far the next one has to go
    double lo = std::max(ceil - z.topWas, -40.), at = z.was + lo, hi = 0, over = 0, slope = .9; bool past = false;
    for (int k = 0; k < 24 && !stop; k++) {
      g = past ? lo + (hi - lo) * clampv((want - at) / std::max(1e-6, over - at), .02, .98) : lo + std::min(2., (want - at) / slope); ear.clear(); pass(g, true, top, false, ear); const double is = ear.lufs(), high = ear.top() - ceil; if (high > 0) { top -= high + .02; continue; }
      if (std::fabs(want - is) <= .03 || (past && hi - lo < .01)) break; if (is > want) { past = true; hi = g; over = is; continue; }
      if (z.grit > -19 || down > 6 || (z.grit > -140 && is - at < .1 * (g - lo))) { if (is < at) g = lo; break; } slope = clampv((is - at) / (g - lo), .1, 1.); lo = g; at = is;          // a tenth of the sound rounded away, or everything held down by 6 dB: that is as loud as this mix gets. As long as only the limiter is at it, a steady sound gets no louder at all, and that is not the end yet
    }
  }
  ear.clear(); pass(g, roof, top, true, ear); z.is = ear.lufs(); z.top = ear.top(); z.range = ear.range(); z.met = !stop && std::fabs(z.is - want) <= .25; z.rounds = turn; return z;
}
}  // namespace ch
