// The smith's tools: sound worked on as a whole piece, not as it streams by. Everything the app calls its own sounds is made with these,
// from sines, noise and arithmetic. Nothing is sampled.
#pragma once
#include <Accelerate/Accelerate.h>
#include <algorithm>
#include <cmath>
#include <complex>
#include <cstdint>
#include <functional>
#include <map>
#include <memory>
#include <string>
#include <vector>

namespace ch::smith {
using Vec = std::vector<double>; using Cx = std::complex<double>; constexpr double SR = 48000, TWO = 6.283185307179586;
struct Wave { Vec l, r; size_t n() const { return l.size(); } Wave() {} Wave(size_t k) : l(k, 0.), r(k, 0.) {} Wave(const Vec &m) : l(m), r(m) {} Wave(const Vec &a, const Vec &b) : l(a), r(b) {} };
inline size_t len(double sec) { return (size_t)std::llround(sec * SR); } inline double dB(double v) { return std::pow(10., v / 20); }
struct Dice { uint64_t s; explicit Dice(uint64_t k = 1) : s(k * 0x9E3779B97F4A7C15ull + 0x1234567ull) { for (int i = 0; i < 4; i++) next(); } uint64_t next() { s ^= s >> 12; s ^= s << 25; s ^= s >> 27; return s * 2685821657736338717ull; } double u() { return (double)(next() >> 11) * 0x1p-53; } double bi() { return u() * 2 - 1; } double in(double a, double b) { return a + (b - a) * u(); } double g() { return std::sqrt(-2 * std::log(std::max(1e-12, u()))) * std::cos(TWO * u()); } double lg(double a, double b) { return a * std::pow(b / a, u()); } };

// ---------------------------------------------------------------- the transform
inline FFTSetupD plans() { static const FFTSetupD p = vDSP_create_fftsetupD(21, kFFTRadix2); return p; }
inline int size2(size_t n) { int k = 16; while ((size_t)k < n) k <<= 1; return k; }
inline void fft(std::vector<Cx> &x, bool inv = false) {
  const size_t n = x.size(); int lg = 0; while (((size_t)1 << lg) < n) lg++; thread_local std::vector<double> a, b; if (a.size() < n) { a.resize(n); b.resize(n); } DSPDoubleSplitComplex z = {a.data(), b.data()}; vDSP_ctozD((const DSPDoubleComplex *)x.data(), 2, &z, 1, n); vDSP_fft_zipD(plans(), &z, 1, (vDSP_Length)lg, inv ? kFFTDirection_Inverse : kFFTDirection_Forward); if (inv) { const double g = 1. / (double)n; vDSP_vsmulD(a.data(), 1, &g, a.data(), 1, n); vDSP_vsmulD(b.data(), 1, &g, b.data(), 1, n); } vDSP_ztocD(&z, 1, (DSPDoubleComplex *)x.data(), 2, n);
}
// ---------------------------------------------------------------- tone: a curve over frequency, put on without smearing a hit forwards in time
struct Curve {
  std::vector<std::function<double(double)>> f; double at(double hz) const { double v = 0; for (auto &q : f) v += q(hz); return v; }                 // in dB
  Curve &hp(double fc, double order = 2) { f.push_back([=](double x) { return -10 * std::log10(1 + std::pow(fc / std::max(x, 1.), 2 * order)); }); return *this; }
  Curve &lp(double fc, double order = 2) { f.push_back([=](double x) { return -10 * std::log10(1 + std::pow(x / fc, 2 * order)); }); return *this; }
  Curve &bell(double fc, double g, double oct = 1) { f.push_back([=](double x) { const double z = std::log2(std::max(x, 1.) / fc) / (oct * .5); return g * std::exp(-.5 * z * z); }); return *this; }
  Curve &low(double fc, double g) { f.push_back([=](double x) { return g / (1 + std::pow(std::max(x, 1.) / fc, 2)); }); return *this; }
  Curve &high(double fc, double g) { f.push_back([=](double x) { return g / (1 + std::pow(fc / std::max(x, 1.), 2)); }); return *this; }
  Curve &tilt(double perOct, double about = 1000) { f.push_back([=](double x) { return perOct * std::log2(std::max(x, 20.) / about); }); return *this; }
};
// Both sides go through at once, as the two halves of one complex signal: the filter is real, so they never meet
inline void toneOn(Vec &l, Vec *r, const Curve &c, double tail) {
  const size_t k = l.size(), keep = k + len(tail); constexpr int K = 16384; std::vector<Cx> m(K); for (int i = 0; i <= K / 2; i++) { const double v = std::max(-140., c.at(i * SR / K)) * .11512925464970229; m[(size_t)i] = v; if (i && i < K / 2) m[(size_t)(K - i)] = v; }
  fft(m, true); for (int i = 1; i < K / 2; i++) m[(size_t)i] *= 2.; for (int i = K / 2 + 1; i < K; i++) m[(size_t)i] = 0; fft(m); for (Cx &v : m) v = std::exp(v); fft(m, true);          // from how loud each pitch is to the filter that does it soonest
  const int taps = 8192, n = size2(k + taps); std::vector<Cx> h((size_t)n), y((size_t)n); for (int i = 0; i < taps; i++) h[(size_t)i] = m[(size_t)i].real() * (i < taps - 2048 ? 1 : .5 + .5 * std::cos(TWO * .5 * (i - taps + 2048) / 2048)); for (size_t i = 0; i < k; i++) y[i] = {l[i], r ? (*r)[i] : 0.};
  fft(h); fft(y); for (int i = 0; i < n; i++) y[(size_t)i] *= h[(size_t)i]; fft(y, true); l.resize(keep); if (r) r->resize(keep); for (size_t i = 0; i < keep; i++) { const Cx v = i < (size_t)n ? y[i] : Cx(); l[i] = v.real(); if (r) (*r)[i] = v.imag(); }
}
inline void tone(Vec &x, const Curve &c, double tail = .05) { toneOn(x, nullptr, c, tail); } inline void tone(Wave &w, const Curve &c, double tail = .05) { toneOn(w.l, &w.r, c, tail); }
inline Vec mulSpec(const Vec &a, const Vec &b) { const int n = size2(a.size() + b.size()); std::vector<Cx> x((size_t)n), y((size_t)n); for (size_t i = 0; i < a.size(); i++) x[i] = a[i]; for (size_t i = 0; i < b.size(); i++) y[i] = b[i]; fft(x); fft(y); for (int i = 0; i < n; i++) x[(size_t)i] *= y[(size_t)i]; fft(x, true); Vec o(a.size() + b.size()); for (size_t i = 0; i < o.size(); i++) o[i] = x[i].real(); return o; }

// ---------------------------------------------------------------- heat: a curve over loudness, at four times the rate so that nothing you could hear folds back
// A long sound goes through in pieces that overlap, so it never takes more than a moment or a few megabytes
template <class F> inline void bendOn(Vec &l, Vec *r, F f, int over) {
  const size_t k = l.size(), M = 1024; const bool all = k <= 61440; const int n = all ? size2(k + 256) : 65536, N = n * over; const size_t step = all ? k : (size_t)n - 2 * M; const double o = over; Vec ol(k), orr(r ? k : 0); std::vector<Cx> a((size_t)n), b((size_t)N);
  for (size_t at = 0; at < k; at += step) {
    std::fill(a.begin(), a.end(), Cx()); std::fill(b.begin(), b.end(), Cx()); const long from = all ? 0 : (long)at - (long)M; const size_t take = all ? k : (size_t)n; for (size_t i = 0; i < take; i++) { const long j = from + (long)i; if (j < 0 || j >= (long)k) continue; const double g = all ? 1 : i < M / 2 ? .5 - .5 * std::cos(TWO * .5 * i / (M / 2)) : i >= take - M / 2 ? .5 - .5 * std::cos(TWO * .5 * (take - i) / (M / 2)) : 1; a[i] = {l[(size_t)j] * g, r ? (*r)[(size_t)j] * g : 0.}; }
    fft(a); for (int i = 0; i < n / 2; i++) { b[(size_t)i] = a[(size_t)i] * o; if (i) b[(size_t)(N - i)] = a[(size_t)(n - i)] * o; } fft(b, true); for (Cx &c : b) c = {f(c.real()), r ? f(c.imag()) : 0.}; fft(b); for (int i = 0; i < n / 2; i++) { a[(size_t)i] = b[(size_t)i] / o; if (i) a[(size_t)(n - i)] = b[(size_t)(N - i)] / o; } a[(size_t)(n / 2)] = 0; fft(a, true);
    const size_t off = all ? 0 : M; for (size_t i = 0; i < step && at + i < k; i++) { ol[at + i] = a[i + off].real(); if (r) orr[at + i] = a[i + off].imag(); }
  }
  l.swap(ol); if (r) r->swap(orr);
}
template <class F> inline void bend(Vec &x, F f, int over = 4) { bendOn(x, nullptr, f, over); } template <class F> inline void bend(Wave &w, F f, int over = 4) { bendOn(w.l, &w.r, f, over); }
inline double soft(double x, double knee = .7) { const double a = std::fabs(x); if (a <= knee) return x; const double w = 1 - knee; return std::copysign(knee + w * std::tanh((a - knee) / w), x); }          // straight up to the knee, then rounded off, never past 1
inline void drive(Vec &x, double g, double bias = 0, double mix = 1) { const double o = std::tanh(bias); if (mix >= 1) bend(x, [=](double v) { return std::tanh(v * g + bias) - o; }); else { const Vec d = x; bend(x, [=](double v) { return std::tanh(v * g + bias) - o; }); for (size_t i = 0; i < x.size(); i++) x[i] = d[i] * (1 - mix) + x[i] * mix; } }
inline void drive(Wave &w, double g, double bias = 0, double wet = 1) { const double o = std::tanh(bias); const Wave d = wet < 1 ? w : Wave(); bend(w, [=](double v) { return std::tanh(v * g + bias) - o; }); if (wet < 1) for (size_t i = 0; i < w.n(); i++) { w.l[i] = d.l[i] * (1 - wet) + w.l[i] * wet; w.r[i] = d.r[i] * (1 - wet) + w.r[i] * wet; } }
inline double peak(const Wave &w) { double p = 0; for (size_t i = 0; i < w.n(); i++) p = std::max({p, std::fabs(w.l[i]), std::fabs(w.r[i])}); return p; } inline double peak(const Vec &x) { double p = 0; for (double v : x) p = std::max(p, std::fabs(v)); return p; }
inline void gain(Vec &x, double g) { for (double &v : x) v *= g; } inline void gain(Wave &w, double g) { gain(w.l, g); gain(w.r, g); }
inline void level(Vec &x, double to = 1) { gain(x, to / std::max(1e-9, peak(x))); } inline void level(Wave &w, double to = 1) { gain(w, to / std::max(1e-9, peak(w))); }
inline void clip(Wave &w, double over, double knee = .8, double top = .966) { level(w, dB(over)); bend(w, [=](double v) { return soft(v, knee); }); level(w, top); }          // so many dB over the top, rounded off
inline void mix(Vec &a, const Vec &b, double g = 1, double at = 0) { const size_t o = len(at); if (a.size() < b.size() + o) a.resize(b.size() + o); for (size_t i = 0; i < b.size(); i++) a[i + o] += b[i] * g; }
inline void mix(Wave &a, const Wave &b, double g = 1, double at = 0, double pan = 0) { const double q = (pan + 1) * TWO / 8, gl = std::cos(q) * 1.4142135623730951, gr = std::sin(q) * 1.4142135623730951; mix(a.l, b.l, g * gl, at); mix(a.r, b.r, g * gr, at); }
// ---------------------------------------------------------------- squeeze: att and rel in seconds. Both sides together
inline void squeeze(Wave &w, double thr, double ratio, double att, double rel, double make = 0, double knee = 6, double wet = 1) {
  const double ka = 1 - std::exp(-1 / std::max(1., att * SR)), kr = 1 - std::exp(-1 / std::max(1., rel * SR)), m = dB(make); double e = 0; for (size_t i = 0; i < w.n(); i++) { const double x = std::max(std::fabs(w.l[i]), std::fabs(w.r[i])), L = 20 * std::log10(x + 1e-9), o = L - thr, s = o <= -knee / 2 ? 0 : o >= knee / 2 ? o : (o + knee / 2) * (o + knee / 2) / (2 * knee), g = s * (1 / ratio - 1); e += (g - e) * (g < e ? ka : kr); const double q = std::pow(10., e / 20) * m * wet + (1 - wet); w.l[i] *= q; w.r[i] *= q; }
}
// the start of a hit, or what follows it, louder or softer: att and sus in dB
inline void shapeHit(Wave &w, double att, double sus, double fast = .0012, double slow = .022) { double a = 0, b = 0; const double ka = 1 - std::exp(-1 / (fast * SR)), kb = 1 - std::exp(-1 / (slow * SR)), kr = 1 - std::exp(-1 / (.05 * SR)); for (size_t i = 0; i < w.n(); i++) { const double x = std::max(std::fabs(w.l[i]), std::fabs(w.r[i])); a += (x - a) * (x > a ? ka : kr); b += (x - b) * (x > b ? kb : kr); const double d = std::clamp(std::log2((a + 1e-6) / (b + 1e-6)) * .5, 0., 1.), g = std::pow(10., (att * d + sus * (1 - d)) / 20); w.l[i] *= g; w.r[i] *= g; } }
inline void fade(Vec &x, double in, double out) { const size_t a = len(in), b = len(out), n = x.size(); for (size_t i = 0; i < a && i < n; i++) x[i] *= .5 - .5 * std::cos(TWO * .5 * i / a); for (size_t i = 0; i < b && i < n; i++) x[n - 1 - i] *= .5 - .5 * std::cos(TWO * .5 * i / b); }
inline void fade(Wave &w, double in, double out) { fade(w.l, in, out); fade(w.r, in, out); }
inline void cut(Wave &w, double sec, double out = .01) { const size_t n = std::min(w.n(), len(sec)); w.l.resize(n); w.r.resize(n); fade(w, 0, out); }
// Gone below so many dB: what follows is not worth keeping
inline void trim(Wave &w, double under = -66, double out = .012) { const double t = peak(w) * dB(under); size_t e = w.n(); while (e > 64 && std::fabs(w.l[e - 1]) < t && std::fabs(w.r[e - 1]) < t) e--; w.l.resize(std::min(w.n(), e + len(out))); w.r.resize(w.l.size()); fade(w, 0, out); }

// ---------------------------------------------------------------- where it stands: a room, made of noise that dies away, the treble first
struct Room { double t60 = .4, bright = .5, pre = .004, build = .004, hp = 200, lp = 9000; uint64_t seed = 1; };
inline Wave room(const Wave &x, const Room &q) {
  const size_t nr = len(q.t60 * 1.15 + .02), b = len(q.pre); const int n = size2(x.n() + nr + b); std::vector<Cx> in[2], ir[2]; for (int c = 0; c < 2; c++) { Dice d(q.seed * 2 + (uint64_t)c + 77); Vec h(nr + b, 0.); double z = 0; const double kb = 1 / std::max(1., q.build * SR), da = std::exp(-6.908 / (q.t60 * SR)), dk = std::exp(-1 / (q.t60 * (.08 + .5 * q.bright) * SR)), dq = std::exp(-kb); double a = 1, k = 1, bu = 1; for (size_t i = 0; i < nr; i++) { z += (d.bi() * 1.73 - z) * (.06 + .94 * k); h[i + b] = z * a * (1 - bu); a *= da; k *= dk; bu *= dq; } for (int e = 0; e < 7; e++) { const size_t at = b + len(d.in(.001, .028)); if (at < h.size()) h[at] += d.bi() * 9 * std::exp(-(double)(at - b) / SR / .02); } double s = 0; for (double v : h) s += v * v; s = 1 / std::sqrt(s + 1e-12);
    ir[c].assign((size_t)n, Cx()); in[c].assign((size_t)n, Cx()); for (size_t i = 0; i < h.size(); i++) ir[c][i] = h[i] * s; const Vec &v = c ? x.r : x.l; for (size_t i = 0; i < v.size(); i++) in[c][i] = v[i]; fft(ir[c]); fft(in[c]); }
  for (int i = 0; i < n; i++) in[0][(size_t)i] = in[0][(size_t)i] * ir[0][(size_t)i] + Cx(0, 1) * in[1][(size_t)i] * ir[1][(size_t)i]; fft(in[0], true); Wave o(x.n() + nr + b); for (size_t i = 0; i < o.n(); i++) { o.l[i] = in[0][i].real(); o.r[i] = in[0][i].imag(); } tone(o, Curve().hp(q.hp, 2).lp(q.lp, 1.5), .01); return o;
}

// ---------------------------------------------------------------- things that ring
// A struck thing: modes, each with its own pitch, strength and time to die. drop: how much higher it starts, dt: how fast it settles
struct Mode { double hz, amp, tau, ph = 0; };
inline void ring(Vec &o, const std::vector<Mode> &m, double drop = 0, double dt = .008, double att = .0001) { for (const Mode &q : m) { double ph = q.ph; const size_t n = std::min(o.size(), len(q.tau * 9.5)); const double ka = 1 / std::max(1e-9, att * SR); double e = q.amp; const double k = std::exp(-1 / (q.tau * SR)), kd = std::exp(-1 / (dt * SR)); double d = drop; for (size_t i = 0; i < n; i++) { const double f = q.hz * (1 + d); if (f < SR * .48) o[i] += std::sin(TWO * ph) * e * std::min(1., (i + 1) * ka); ph += f / SR; ph -= std::floor(ph); e *= k; d *= kd; } } }
inline Vec hiss(size_t n, uint64_t seed) { Dice d(seed); Vec x(n); for (double &v : x) v = d.g() * .33; return x; }
// Metal: hundreds of modes that have nothing to do with each other, closer together the higher they are
struct Metal { double lo = 3000, hi = 17000, tau = .02, spread = .5, fall = .6, wide = .6, about = 6000; int n = 260; double tilt = 0, quiet = 0; uint64_t seed = 1; };         // quiet: below this the modes get softer, or the lowest few would sing like a bell
inline Wave metal(double sec, const Metal &q) { Wave w(len(sec)); Dice d(q.seed); for (int i = 0; i < q.n; i++) { const double u = (i + d.u()) / q.n, f = std::pow(std::pow(q.lo, 1.5) + u * (std::pow(q.hi, 1.5) - std::pow(q.lo, 1.5)), 1 / 1.5), tau = q.tau * std::min(1.7, std::pow(q.about / f, q.fall)) * std::pow(2., d.bi() * q.spread), a = (.25 + .75 * d.u()) * std::pow(f / q.about, q.tilt) * (f < q.quiet ? std::pow(f / q.quiet, 1.3) : 1) * std::sqrt(2. / q.n), p = d.bi() * q.wide, ph = d.u(), ph2 = ph + d.bi() * .5 * q.wide, gl = std::sqrt(.5 * (1 - p)), gr = std::sqrt(.5 * (1 + p)); const size_t n = std::min(w.n(), len(tau * 8.5)); const double k = std::exp(-1 / (tau * SR)); Cx z1 = std::polar(a * gl, TWO * ph), z2 = std::polar(a * gr, TWO * ph2); const Cx s = std::polar(k, TWO * f / SR); for (size_t j = 0; j < n; j++) { w.l[j] += z1.imag(); w.r[j] += z2.imag(); z1 *= s; z2 *= s; } } return w; }
}  // namespace ch::smith
