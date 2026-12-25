// The Mixxer audio core, running live. Mixxer's fxdsp.py works on a whole song at once (FFTs over the file); these are
// the same effects as streaming code: the same filters, waveshapers, delay network, reverb spaces, dynamics curves and
// tempo-locked effects, with the same parameters and ranges. tests/parity.py runs both side by side and compares them.
#pragma once
#include <Accelerate/Accelerate.h>
#include <atomic>
#include "core.h"

namespace ch {

// ---------------------------------------------------------------- filters
enum BiKind { BQ_LP, BQ_HP, BQ_BP, BQ_NOTCH, BQ_BELL, BQ_LS, BQ_HS };
struct Biquad {                              // RBJ cookbook, as Mixxer's biquad()
  float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
  void set(BiKind kind, double f0, double sr, double q = 0.70710678, double gainDb = 0) {
    f0 = std::min(std::max(f0, 1.0), 0.49 * sr);
    double A = std::pow(10.0, gainDb / 40.0), w0 = DTAU * f0 / sr, cs = std::cos(w0), sn = std::sin(w0);
    q = std::max(q, 1e-3);
    double al = sn / (2 * q), B0, B1, B2, A0, A1, A2, sA = 2 * std::sqrt(A) * al;
    switch (kind) {
      default:
      case BQ_LP: B0 = (1 - cs) / 2; B1 = 1 - cs; B2 = B0; A0 = 1 + al; A1 = -2 * cs; A2 = 1 - al; break;
      case BQ_HP: B0 = (1 + cs) / 2; B1 = -(1 + cs); B2 = B0; A0 = 1 + al; A1 = -2 * cs; A2 = 1 - al; break;
      case BQ_BP: B0 = al; B1 = 0; B2 = -al; A0 = 1 + al; A1 = -2 * cs; A2 = 1 - al; break;
      case BQ_NOTCH: B0 = 1; B1 = -2 * cs; B2 = 1; A0 = 1 + al; A1 = -2 * cs; A2 = 1 - al; break;
      case BQ_BELL: B0 = 1 + al * A; B1 = -2 * cs; B2 = 1 - al * A; A0 = 1 + al / A; A1 = -2 * cs; A2 = 1 - al / A; break;
      case BQ_LS:
        B0 = A * ((A + 1) - (A - 1) * cs + sA); B1 = 2 * A * ((A - 1) - (A + 1) * cs); B2 = A * ((A + 1) - (A - 1) * cs - sA);
        A0 = (A + 1) + (A - 1) * cs + sA; A1 = -2 * ((A - 1) + (A + 1) * cs); A2 = (A + 1) + (A - 1) * cs - sA; break;
      case BQ_HS:
        B0 = A * ((A + 1) + (A - 1) * cs + sA); B1 = -2 * A * ((A - 1) + (A + 1) * cs); B2 = A * ((A + 1) + (A - 1) * cs - sA);
        A0 = (A + 1) - (A - 1) * cs + sA; A1 = 2 * ((A - 1) - (A + 1) * cs); A2 = (A + 1) - (A - 1) * cs - sA; break;
    }
    b0 = (float)(B0 / A0); b1 = (float)(B1 / A0); b2 = (float)(B2 / A0); a1 = (float)(A1 / A0); a2 = (float)(A2 / A0);
  }
  inline float tick(float x) { float y = b0 * x + z1; z1 = b1 * x - a1 * y + z2; z2 = b2 * x - a2 * y; return y; }
  void clear() { z1 = z2 = 0; }
};

struct Svf {                                 // trapezoidal state-variable filter: safe to sweep every sample
  float ic1 = 0, ic2 = 0, a1 = 0, a2 = 0, a3 = 0, k = 1;
  inline void set(float fc, float q, float sr) {
    float g = std::tan(PI * std::min(std::max(fc, 10.f), 0.47f * sr) / sr);
    k = 1.f / q; a1 = 1.f / (1.f + g * (g + k)); a2 = g * a1; a3 = g * a2;
  }
  inline void tick(float x, float &lp, float &bp, float &hp) {
    float v3 = x - ic2, v1 = a1 * ic1 + a2 * v3, v2 = ic2 + a2 * ic1 + a3 * v3;
    ic1 = 2 * v1 - ic1; ic2 = 2 * v2 - ic2; lp = v2; bp = v1; hp = x - k * v1 - v2;
  }
  void clear() { ic1 = ic2 = 0; }
};

// Mixxer's AutoFilter: the same modes and the same resonance law (filter_resp).
#define CH_FMODES "Lowpass 24|Lowpass 12|Highpass 24|Highpass 12|Bandpass|Notch"
enum FMode { F_LP24, F_LP12, F_HP24, F_HP12, F_BP, F_NOTCH };
struct MxFilter {
  Svf a, b; int mode = F_LP24;
  void set(int m, float fc, float reso, float sr) {
    mode = m; float r = clampv(reso, 0.f, 1.f), r15 = r * std::sqrt(r);
    if (m == F_LP24 || m == F_HP24) { a.set(fc, 0.5412f, sr); b.set(fc, 1.3066f + 11.f * r15, sr); }
    else if (m == F_LP12 || m == F_HP12) a.set(fc, 0.7071f + 11.f * r15, sr);
    else a.set(fc, 0.6f + 8.f * r, sr);
  }
  inline float tick(float x) {
    float lp, bp, hp; a.tick(x, lp, bp, hp);
    switch (mode) {
      case F_LP24: b.tick(lp, lp, bp, hp); return lp;
      case F_HP24: b.tick(hp, lp, bp, hp); return hp;
      case F_LP12: return lp;
      case F_HP12: return hp;
      case F_BP: return bp * a.k;
      default: return lp + hp;
    }
  }
};

struct DcBlock { float x1 = 0, y1 = 0, r = 0.9976f; void init(float sr) { r = std::exp(-TAU * 18.f / sr); } inline float tick(float x) { float y = x - x1 + r * y1; x1 = x; y1 = y; return y; } };

// ---------------------------------------------------------------- waveshapers (Mixxer shaper(), 2x oversampled)
#define CH_SHAPERS "Tube|Hard clip|Fuzz|Wavefold|Rectify|Tape"
enum ShaperId { W_TUBE, W_HARD, W_FUZZ, W_FOLD, W_RECT, W_TAPE };
inline float shape(int kind, float u, float g, float bias) {
  float v = u * g + bias;
  switch (kind) {
    case W_TUBE: return tanhq(v) - tanhq(bias);
    case W_HARD: return clampv(v, -1.f, 1.f) - clampv(bias, -1.f, 1.f);
    case W_FUZZ: { float a = std::fabs(v), y = (1.f - std::exp(-2.f * a)); return (v < 0 ? -y : v > 0 ? y : 0.f) + 0.25f * ((v == 0 ? 0.f : y) - 0.5f); }
    case W_FOLD: return std::sin(0.5f * PI * v);
    case W_RECT: return std::fabs(tanhq(v)) * 2.f - 1.f;
    case W_TAPE: return (2.f / PI) * std::atan(v * 1.3f) - (2.f / PI) * std::atan(bias * 1.3f);
  }
  return tanhq(v);
}
struct HalfTaps {                            // Mixxer _halfband(): 47-tap windowed sinc
  float h[47];
  HalfTaps() {
    double s = 0, t[47];
    for (int i = 0; i < 47; i++) {
      double k = i - 23, x = 0.5 * k, sinc = k == 0 ? 1.0 : std::sin(M_PI * x) / (M_PI * x);
      double w = 0.42 - 0.5 * std::cos(DTAU * i / 46) + 0.08 * std::cos(2 * DTAU * i / 46);
      t[i] = 0.5 * sinc * w; s += t[i];
    }
    for (int i = 0; i < 47; i++) h[i] = (float)(t[i] / s);
  }
  static const float *get() { static const HalfTaps t; return t.h; }
};
struct Over2 {                               // run a shaper at twice the rate; the result is LAT samples late
  static constexpr int LAT = 23;
  float u[94] = {0}, d[94] = {0}; int iu = 0, id = 0;
  static inline float fir(const float *x) { const float *h = HalfTaps::get(); float s = 0; for (int i = 0; i < 47; i++) s += x[i] * h[i]; return s; }
  inline void put(float *b, int &i, float v) { b[i] = b[i + 47] = v; if (++i == 47) i = 0; }
  template <class F> inline float tick(float x, F f) {
    put(u, iu, x * 2.f); float a = f(fir(u + iu));
    put(u, iu, 0.f); float b = f(fir(u + iu));
    put(d, id, a); float y = fir(d + id);
    put(d, id, b);
    return y;
  }
};
struct Delay23 { float b[32] = {0}; int i = 0; inline float tick(float x) { float y = b[(i + 32 - Over2::LAT) & 31]; b[i] = x; i = (i + 1) & 31; return y; } };

// ---------------------------------------------------------------- delay lines
struct DelayLine {
  std::vector<float> b; int mask = 0, w = 0;
  void init(int maxSamples) { int n = 1; while (n < maxSamples + 8) n <<= 1; b.assign(n, 0.f); mask = n - 1; w = 0; }
  inline void push(float x) { b[w] = x; w = (w + 1) & mask; }
  inline float at(float d) const {           // d samples ago (linear interpolation)
    int i = (int)d; float f = d - i; float a = b[(w - 1 - i) & mask], c = b[(w - 2 - i) & mask]; return a + (c - a) * f;
  }
  void clear() { std::fill(b.begin(), b.end(), 0.f); }
};

// Mixxer delay_network(): two tempo-synced delays, feedback with crossfeed, a band limit on every repeat.
// A new time fades in over 40 ms instead of sliding, so changing it never bends the pitch or clicks.
struct StereoDelay {
  DelayLine l, r; Biquad hpL, hpR, lpL, lpR; float sr = 48000, tl = 0, tr = 0, ntl = 0, ntr = 0, xf = 1; double wow = 0, fl = 0; Rng rng{7}; float fn = 0, fnT = 0; int fc = 0;
  float lo = -1, hi = -1;
  void init(float s) { sr = s; l.init((int)(s * 8.2f)); r.init((int)(s * 8.2f)); }
  void times(float secL, float secR) {
    float a = clampv(secL * sr, 8.f, sr * 8.f), b = clampv(secR * sr, 8.f, sr * 8.f);
    if (tl == 0) { tl = ntl = a; tr = ntr = b; return; }
    if (xf >= 1 && (std::fabs(a - ntl) > 0.5f || std::fabs(b - ntr) > 0.5f)) { tl = ntl; tr = ntr; ntl = a; ntr = b; xf = 0; }
  }
  void tone(float low, float high) { if (low != lo || high != hi) { lo = low; hi = high; hpL.set(BQ_HP, low, sr); hpR.set(BQ_HP, low, sr); lpL.set(BQ_LP, high, sr); lpR.set(BQ_LP, high, sr); } }
  // wow/flutter/sat: Mixxer's Tape Delay on top of the same network
  inline void tick(float xl, float xr, float fb, float cross, float wowAmt, float flutAmt, float sat, float &yl, float &yr) {
    float m = 0;
    if (wowAmt > 0.001f || flutAmt > 0.001f) {
      wow += 0.55 / sr; fl += 6.3 / sr; if (wow > 1) wow -= 1; if (fl > 1) fl -= 1;
      if (--fc <= 0) { fc = (int)(sr * 0.05f); fnT = rng.bi(); } fn += (fnT - fn) * (20.f / sr);
      m = (wowAmt * 0.0025f * (1.f + std::sin(TAU * (float)wow)) + flutAmt * 0.00035f * (1.5f + std::sin(TAU * (float)fl) + 0.5f * fn)) * sr;
    }
    float a = l.at(tl + m - 1), b = r.at(tr + m - 1);
    if (xf < 1) { float na = l.at(ntl + m - 1), nb = r.at(ntr + m - 1); a += (na - a) * xf; b += (nb - b) * xf; xf += 1.f / (0.04f * sr); if (xf >= 1) { tl = ntl; tr = ntr; } }
    yl = lpL.tick(hpL.tick(a)); yr = lpR.tick(hpR.tick(b));
    if (sat > 0.001f) { float g = 1 + 4 * sat, o = (1 + 0.5f * sat) / g; yl = tanhq(yl * g) * o; yr = tanhq(yr * g) * o; }
    l.push(xl + fb * ((1 - cross) * yl + cross * yr));
    r.push(xr + fb * ((1 - cross) * yr + cross * yl));
  }
};

// ---------------------------------------------------------------- Space Reverb: Mixxer reverb_ir() + partitioned convolution
#define CH_ROOMS "Room|Plate|Hall|Chamber|Cathedral|Ambience"
struct RoomShape { float build, span, erLevel, damp, decay; };
inline const RoomShape &roomShape(int i) {
  static const RoomShape R[6] = {{.004f, .035f, .9f, .05f, 1}, {.001f, 0, 0, -.25f, 1}, {.03f, .08f, .6f, 0, 1}, {.012f, .05f, .75f, .05f, 1}, {.08f, .14f, .5f, .2f, 1}, {.002f, .025f, 1, .1f, .6f}};
  return R[clampv(i, 0, 5)];
}
struct IrSpec { int room = 2; float decay = 2.2f, size = .6f, damping = .5f, lowcut = 120, highcut = 9000, width = 1, predelay = .02f; uint32_t seed = 12;
  bool operator==(const IrSpec &o) const { return room == o.room && decay == o.decay && size == o.size && damping == o.damping && lowcut == o.lowcut && highcut == o.highcut && width == o.width && predelay == o.predelay; } };

struct RFft {                                // real FFT, vDSP packed format
  int log2n, n; FFTSetup s; std::vector<float> re, im;
  explicit RFft(int lg) : log2n(lg), n(1 << lg), s(vDSP_create_fftsetup(lg, kFFTRadix2)), re(n / 2), im(n / 2) {}
  ~RFft() { vDSP_destroy_fftsetup(s); }
  RFft(const RFft &) = delete; RFft &operator=(const RFft &) = delete;
  // vDSP rounds in another way when its numbers don't lie on a line of 64 bytes, and where they lie is another matter in every run. So it works in a place of its own that does: the same song is the same file, whoever bounces it
  struct Free { void operator()(float *p) const { free(p); } }; std::unique_ptr<float, Free> own{(float *)aligned_alloc(64, std::max<size_t>(64, (size_t)n * 4))};
  void fwd(const float *x, float *r, float *i) { float *w = own.get(); const size_t h = (size_t)n / 2; DSPSplitComplex z{w, w + h}; vDSP_ctoz((const DSPComplex *)x, 2, &z, 1, h); vDSP_fft_zrip(s, &z, 1, log2n, kFFTDirection_Forward); std::copy(w, w + h, r); std::copy(w + h, w + 2 * h, i); }
  void inv(float *r, float *i, float *x) { float *w = own.get(); const size_t h = (size_t)n / 2; std::copy(r, r + h, w); std::copy(i, i + h, w + h); DSPSplitComplex z{w, w + h}; vDSP_fft_zrip(s, &z, 1, log2n, kFFTDirection_Inverse); vDSP_ztoc(&z, 1, (DSPComplex *)x, 2, n / 2); float g = 0.5f / n; vDSP_vsmul(x, 1, &g, x, 1, n); }
};

// The impulse response: noise whose every frequency dies away at its own rate (highs faster with damping), a build-up,
// and early reflections that depend on the space and its size.
inline void reverbIr(float sr, const IrSpec &p, std::vector<float> &outL, std::vector<float> &outR) {
  const RoomShape &rs = roomShape(p.room);
  float T = std::max(0.05f, p.decay * rs.decay); if (p.room == 5) T = std::min(T, 1.5f);
  int L = (int)(std::min(12.f, T * 1.35f + 0.08f) * sr);
  float damp = clampv(p.damping + rs.damp, 0.f, 1.f);
  const int NF = 1024, HOP = 256; RFft fft(10);
  std::vector<float> win(NF), g(NF / 2 + 1), t60(NF / 2 + 1);
  for (int i = 0; i < NF; i++) win[i] = std::sqrt(0.5f - 0.5f * std::cos(TAU * i / NF));
  for (int k = 0; k <= NF / 2; k++) { float f = k * sr / NF; float t = T / (1 + 4 * damp * std::pow(std::max(f, 1.f) / 6000.f, 1.3f)); if (f < 250) t *= 1 + 0.15f * (1 - f / 250); t60[k] = t; }
  std::vector<float> ir[2];
  Rng rng(p.seed * 7919 + p.room);
  for (int c = 0; c < 2; c++) {
    std::vector<float> x(L + 2 * NF, 0.f), y(L + 2 * NF, 0.f), nrm(L + 2 * NF, 0.f), fr(NF), re(NF / 2), im(NF / 2);
    for (int i = 0; i < L; i++) { float s = 0; for (int k = 0; k < 3; k++) s += rng.bi(); x[i + NF / 2] = s; }   // near-gaussian, unit variance
    for (int s = 0; s + NF <= (int)x.size(); s += HOP) {
      float t = (float)s / sr;
      for (int i = 0; i < NF; i++) fr[i] = x[s + i] * win[i];
      fft.fwd(fr.data(), re.data(), im.data());
      for (int k = 1; k < NF / 2; k++) { float a = std::pow(10.f, -3.f * t / t60[k]); re[k] *= a; im[k] *= a; }
      re[0] *= std::pow(10.f, -3.f * t / t60[0]); im[0] *= std::pow(10.f, -3.f * t / t60[NF / 2]);
      fft.inv(re.data(), im.data(), fr.data());
      for (int i = 0; i < NF; i++) { y[s + i] += fr[i] * win[i]; nrm[s + i] += win[i] * win[i]; }
    }
    ir[c].resize(L); for (int i = 0; i < L; i++) ir[c][i] = y[i + NF / 2] / std::max(nrm[i + NF / 2], 1e-6f);
    if (rs.build > 0) for (int i = 0; i < L; i++) ir[c][i] *= 1 - std::exp(-(i / sr) / (rs.build * (0.5f + p.size)));
    if (rs.erLevel > 0 && rs.span > 0) {
      float span = rs.span * (0.3f + 0.7f * p.size); int k = 10 + (int)(10 * p.size), m = std::min(L, (int)(0.3f * sr));
      double e = 0; for (int i = 0; i < m; i++) e += ir[c][i] * ir[c][i]; float ref = (float)std::sqrt(e / std::max(1, m)) + 1e-9f;
      for (int i = 0; i < k; i++) { float t = 0.002f + (span - 0.002f) * rng.uni(); int at = (int)(t * sr); if (at < L) ir[c][at] += rs.erLevel * std::exp(-t / std::max(span, 1e-3f)) * (rng.bi() > 0 ? 1.f : -1.f) * ref * 8.f; }
    }
    Biquad hp, lp; hp.set(BQ_HP, p.lowcut, sr); lp.set(BQ_LP, p.highcut, sr); for (float &v : ir[c]) v = lp.tick(hp.tick(v));
  }
  if (std::fabs(p.width - 1) > 1e-3f) for (int i = 0; i < L; i++) { float m = 0.5f * (ir[0][i] + ir[1][i]), s = 0.5f * (ir[0][i] - ir[1][i]) * p.width; ir[0][i] = m + s; ir[1][i] = m - s; }
  double e = 0; for (int c = 0; c < 2; c++) for (float v : ir[c]) e += v * v; float n = 0.55f / std::max((float)std::sqrt(e / 2), 1e-9f);
  for (int c = 0; c < 2; c++) for (float &v : ir[c]) v *= n;
  outL.swap(ir[0]); outR.swap(ir[1]);
}

struct ConvKernel {                          // an impulse response cut into blocks, ready to multiply
  static constexpr int B = 512; int parts = 0; std::vector<float> re[2], im[2];
  ConvKernel(const std::vector<float> &l, const std::vector<float> &r) {
    parts = ((int)l.size() + B - 1) / B; RFft f(10); std::vector<float> x(2 * B);
    for (int c = 0; c < 2; c++) {
      const auto &h = c ? r : l; re[c].assign(parts * B, 0); im[c].assign(parts * B, 0);
      for (int p = 0; p < parts; p++) { std::fill(x.begin(), x.end(), 0.f); for (int i = 0; i < B && p * B + i < (int)h.size(); i++) x[i] = h[p * B + i]; f.fwd(x.data(), &re[c][p * B], &im[c][p * B]); }
    }
  }
};
struct Convolver {                           // mono in, stereo out, uniform partitions; B samples of latency (taken off the pre-delay)
  static constexpr int B = ConvKernel::B; RFft fft{10};
  std::vector<float> xr, xi, in = std::vector<float>(2 * B, 0.f), ar = std::vector<float>(B), ai = std::vector<float>(B), tmp = std::vector<float>(2 * B), oL = std::vector<float>(B, 0.f), oR = std::vector<float>(B, 0.f);
  int maxParts = 0, head = 0, fill = 0; std::atomic<ConvKernel *> next{nullptr}; ConvKernel *cur = nullptr; std::atomic<ConvKernel *> trash{nullptr}; std::vector<float> fL = std::vector<float>(B), fR = std::vector<float>(B);
  void clear() { for (auto *v : {&xr, &xi, &in, &oL, &oR}) std::fill(v->begin(), v->end(), 0.f); }
  void like(const Convolver &o) { if (o.maxParts != maxParts) return; xr = o.xr; xi = o.xi; in = o.in; oL = o.oL; oR = o.oR; head = o.head; fill = o.fill; }          // go on with what that one has heard, against other walls
  void init(float sr, float secs = 12.5f) { maxParts = (int)(secs * sr) / B + 2; xr.assign(maxParts * B, 0); xi.assign(maxParts * B, 0); }
  ~Convolver() { delete cur; delete next.load(); delete trash.load(); }
  void run(const ConvKernel *k, std::vector<float> &L, std::vector<float> &R) {
    for (int c = 0; c < 2; c++) {
      std::fill(ar.begin(), ar.end(), 0.f); std::fill(ai.begin(), ai.end(), 0.f); float dc = 0, ny = 0;
      int np = std::min(k->parts, maxParts);
      for (int p = 0; p < np; p++) {
        int s = head - p; if (s < 0) s += maxParts;
        DSPSplitComplex a{&xr[s * B], &xi[s * B]}, h{const_cast<float *>(&k->re[c][p * B]), const_cast<float *>(&k->im[c][p * B])}, o{ar.data(), ai.data()};
        dc += a.realp[0] * h.realp[0]; ny += a.imagp[0] * h.imagp[0];
        vDSP_zvma(&a, 1, &h, 1, &o, 1, &o, 1, B);
      }
      ar[0] = dc; ai[0] = ny;
      for (int i = 0; i < B; i++) { ar[i] *= 0.5f; ai[i] *= 0.5f; }
      fft.inv(ar.data(), ai.data(), tmp.data());
      std::copy(tmp.begin() + B, tmp.end(), (c ? R : L).begin());
    }
  }
  inline void tick(float x, float &l, float &r) {
    l = oL[fill]; r = oR[fill]; in[B + fill] = std::fabs(x) < 64.f ? x : 0;
    if (++fill == B) {
      fill = 0; head = (head + 1) % maxParts; fft.fwd(in.data(), &xr[head * B], &xi[head * B]);
      std::copy(in.begin() + B, in.end(), in.begin());
      ConvKernel *nk = trash.load(std::memory_order_acquire) == nullptr ? next.exchange(nullptr, std::memory_order_acq_rel) : nullptr;
      if (cur) run(cur, oL, oR); else { std::fill(oL.begin(), oL.end(), 0.f); std::fill(oR.begin(), oR.end(), 0.f); }
      if (nk) {                              // a new space fades in over one block while the old one fades out
        run(nk, fL, fR); for (int i = 0; i < B; i++) { float t = (float)i / B; oL[i] += (fL[i] - oL[i]) * t; oR[i] += (fR[i] - oR[i]) * t; }
        trash.store(cur, std::memory_order_release); cur = nk;
      }
    }
  }
};

// ---------------------------------------------------------------- dynamics (Mixxer gain_computer, limiter, enveloper, OTT)
inline float gainComputer(float L, float T, float R, float W) {              // dB over -> dB of reduction
  float over = L - T, k = 1.f - 1.f / std::max(R, 1.f);
  if (W <= 1e-6f) return std::max(0.f, over) * k;
  if (over <= -W / 2) return 0;
  if (over >= W / 2) return over * k;
  float a = over + W / 2; return k * a * a / (2 * W);
}
struct Follower { float v = 0, up = 1, dn = 1; void set(float att, float rel, float rate) { up = att > 0 ? 1 - std::exp(-1.f / std::max(att * rate, 1e-6f)) : 1; dn = rel > 0 ? 1 - std::exp(-1.f / std::max(rel * rate, 1e-6f)) : 1; } inline float tick(float x) { v += (x - v) * (x > v ? up : dn); return v; } };
struct Comp {
  Follower g; float T = -18, R = 4, W = 6, mk = 0, gr = 0;
  void set(float thr, float ratio, float att, float rel, float knee, float makeup, float sr) { T = thr; R = ratio; W = knee; mk = makeup; g.set(att, rel, sr); }
  inline float tick(float level) { gr = g.tick(gainComputer(lin2db(level), T, R, W)); return db2lin(mk - gr); }
};
struct Limiter {                             // look-ahead brickwall: the gain is the smallest needed over the next few ms
  std::vector<float> dl, dr, need; int W = 144, i = 0; float ceil = 0.96f; Follower rel; std::vector<int> dq; int qh = 0, qt = 0; int64_t n = 0; std::vector<int64_t> at; float gr = 1, box = 1, bsum = 0; std::vector<float> bx;
  void init(float sr) { W = (int)(0.003f * sr); dl.assign(2 * W, 0); dr.assign(2 * W, 0); need.assign(2 * W + 2, 1); at.assign(2 * W + 2, 0); bx.assign(W, 1.f); bsum = (float)W; rel.set(0.f, 0.f, sr); setRelease(0.08f, sr); }
  void setRelease(float s, float sr) { relK = 1 - std::exp(-1.f / (s * sr)); }
  float relK = 0.001f, hold = 1;
  inline void tick(float &l, float &r) {
    float pk = std::max(std::fabs(l), std::fabs(r)), nd = pk > ceil ? ceil / pk : 1.f; int cap = (int)need.size();
    while (qt != qh) { int b = (qt + cap - 1) % cap; if (need[b] >= nd) qt = b; else break; }
    need[qt] = nd; at[qt] = n; qt = (qt + 1) % cap; while (at[qh] <= n - W) qh = (qh + 1) % cap;
    float m = need[qh];                      // the minimum over the last W samples = the next W of the delayed signal
    hold = m < hold ? m : hold + (m - hold) * relK;
    int bi = (int)(n % W); bsum += hold - bx[bi]; bx[bi] = hold; box = bsum / W; if (bi == 0) { bsum = 0; for (float v : bx) bsum += v; }   // average so the gain arrives smoothly
    int rd = i - W + 1; if (rd < 0) rd += 2 * W; dl[i] = l; dr[i] = r; l = dl[rd]; r = dr[rd]; if (++i == 2 * W) i = 0; n++;
    gr = std::min(box, 1.f); l = clampv(l * gr, -ceil, ceil); r = clampv(r * gr, -ceil, ceil);
  }
};

// ---------------------------------------------------------------- envelopes the Multi FX share
inline float pumpShape(float u, float curve) { return std::pow(1.f - clampv(u, 0.f, 1.f), std::max(curve, 0.05f)); }   // Mixxer sidechain
inline float lfo01(int shapeId, double ph, float smooth) {                  // Mixxer tremolo's _lfo01
  float fr = (float)(ph - std::floor(ph));
  switch (shapeId) {
    case 0: return 0.5f + 0.5f * std::sin(TAU * fr - 0.5f * PI);
    case 1: return 1.f - 2.f * std::fabs(fr - 0.5f);
    case 2: { float k = 1 + 40 * (1 - smooth) * (1 - smooth); return 0.5f + 0.5f * std::tanh(k * std::sin(TAU * fr)) / std::tanh(k); }
    default: return 1.f - fr;
  }
}
#define CH_GATES "Gate 1|Offbeats|Sixteenths|Eighths|Stutter|Half bar|Syncopated"
inline int gatePattern(int i) { static const int P[7] = {0b1011101110111011, 0b0100010001000100, 0xFFFF, 0b0101010101010101, 0b1110111011101101, 0x00FF, 0b1001001010010010}; return P[clampv(i, 0, 6)]; }

}  // namespace ch
