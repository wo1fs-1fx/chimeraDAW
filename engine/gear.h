// Devices: effects of the app's own, in a chain on any track, on the echo, the reverb and the way out. In the spirit of what people had
// in their plug-in folders around 2008, when a bass line went through five of them: a crusher, a three-band distortion, a filter that
// talks, a glitch box. The designs, names and sounds are Chimera's own.
//
// They keep the engine's rule: whatever moves counts from the beat. A device joins, leaves, moves and is switched off in a fade of a
// few milliseconds, so the music never clicks.
#pragma once
#include "dsp.h"
#include "seq.h"
#include "ride.h"
#include "spec.h"

namespace ch {

constexpr int MAXDEV = 8, DPAR = 20, DSHOW = 10;
enum DevType { DV_NONE, DV_HOOF, DV_CERBERUS, DV_GULLET, DV_LUNG, DV_SHRAPNEL, DV_GOAT, DV_VISE, DV_OUROBOROS, DV_ANVIL, DV_SCALPEL, DV_RELIC, DV_WINGS, DV_SPASM, DV_RIBCAGE, DV_SPIRE, DV_CHOIR, DV_TRIPTYCH, DV_CATACOMB, NDEV };

// Where in the music a few frames are. b: beats since the section began, at the first of them. edge: a sixteenth starts here, so choices land
struct Heard { const float *l = nullptr, *r = nullptr; explicit operator bool() const { return l != nullptr; } };          // another track, before its devices and its fader
struct Moment { double b = 0, bpf = 0, bps = 2.9; uint32_t lap = 0; const float *duck = nullptr; bool edge = false, still = false; int root = 0, scale = 0; const float *const *key = nullptr; int f = 0; Heard track(int s) const { return key && s >= 0 && s < USERHEADS && key[s] ? Heard{key[s] + f, key[s] + MAXF + f} : Heard(); } };

// A value on its way to another, sample by sample: what a knob does to a level must not be heard as steps
struct Ramp { float v = 0, d = 0; bool set = false; void aim(float x, int n) { if (!set || !n) { v = x; d = 0; set = true; } else d = (x - v) / n; } inline float operator()() { return v += d; } };
struct Device {
  int type = 0, id = 0, np = 0; const Spec *spec = nullptr; float sr = 48000; float want[DPAR] = {0}, base[DPAR] = {0}, nrm[DPAR] = {0}, val[DPAR] = {0};
  bool on = true, dying = false, moving = false; int place = 0; float mix = 0; int quiet = 0;           // mix: how much of it is in. place: where in the chain it belongs
  uint64_t steps = 0;                        // sixteen values from 0 to 15: a drawn curve, or a row of effects
  std::atomic<float> show[DSHOW];            // a few live numbers for its picture
  float glide = .010f;                       // seconds a knob takes to get where you put it
  Rider ride; float swing[DPAR] = {0}; bool leap = true;        // the lanes and the cables that turn its knobs. leap: as in a head (heads.h), and when it wakes: a lane goes on while there is nothing to hear
  Device *heir = nullptr; float over = 0;    // the same device with other settings, about to take its place, and how far it has
  Device() { for (auto &s : show) s = 0; } virtual ~Device() { delete heir; }
  Device &operator=(const Device &) { return *this; }                         // what it has heard can be handed on; its name, its knobs and its place can't
  virtual void take(const Device &) {}                                        // go on from where that one is
  void setup(int t, const Spec *s, int n, float rate, uint64_t st) { type = t; spec = s; np = n; sr = rate; steps = st; for (int i = 0; i < np; i++) set(i, s[i].def); snap(); init(); }
  void set(int i, float v) { if (i < 0 || i >= np || !std::isfinite(v)) return; want[i] = clampv(v, spec[i].lo, spec[i].hi); if (spec[i].kind == 'f') base[i] = want[i]; }
  void snap() { for (int i = 0; i < np; i++) { base[i] = want[i]; nrm[i] = normOf(spec[i], want[i]); val[i] = denormOf(spec[i], nrm[i]); } ready(); }           // every knob is where it should be, at once. For whoever makes a device, before it is handed over
  bool settle(bool edge) { const bool now = leap && ride.on; leap = false; const float k = now ? 1 : 1 - std::exp(-CHUNK / (glide * sr)); for (int i = 0; i < np; i++) { const Spec &s = spec[i]; ride.base(i, s, want[i], base[i], edge); const float n = clampv(normOf(s, base[i]) + swing[i], 0.f, 1.f); nrm[i] = s.kind == 'f' ? nrm[i] + (n - nrm[i]) * k : n; val[i] = denormOf(s, nrm[i]); } return now; }          // true: it leapt
  int step(int i) const { return (int)(steps >> ((i & 15) * 4) & 15); }
  void tell(int i, float v) { show[i].store(v, std::memory_order_relaxed); }
  virtual void init() {} virtual void ready() {} virtual void clear() {}                              // clear: forget everything it has heard. ready: the knobs are set, and there is time to work something out from them
  virtual void run(float *L, float *R, int n, const Moment &m) = 0;           // at most CHUNK frames, in place
  virtual int hears() const { return -1; }                                    // the track it listens to besides its own
  virtual int lag() const { return 0; }                                       // how many frames late it lets the sound out
  virtual void nap() { clear(); }                                             // there has been nothing to hear for a while: it goes to sleep
  virtual bool sounds() const { return false; }                               // it makes sound of its own, so silence going in isn't silence coming out
};

// ---------------------------------------------------------------- small parts
inline void coef(Biquad &a, const Biquad &b) { a.b0 = b.b0; a.b1 = b.b1; a.b2 = b.b2; a.a1 = b.a1; a.a2 = b.a2; }      // a new setting, the same sound still in it
inline void near(Biquad &a, const Biquad &b, float k) { a.b0 += (b.b0 - a.b0) * k; a.b1 += (b.b1 - a.b1) * k; a.b2 += (b.b2 - a.b2) * k; a.a1 += (b.a1 - a.a1) * k; a.a2 += (b.a2 - a.a2) * k; }          // part of the way there. Halfway between two filters that hold still lies another one that does
struct Split {                               // a crossover. What comes out on both sides adds up to the sound that went in, turned in phase the way Turn does
  Biquad l1, l2, h1, h2; float f = 0;
  void set(float fc, float sr) { if (std::fabs(fc - f) < f * 1e-4f) return; f = fc; Biquad b; b.set(BQ_LP, fc, sr); coef(l1, b); coef(l2, b); b.set(BQ_HP, fc, sr); coef(h1, b); coef(h2, b); }
  inline void tick(float x, float &lo, float &hi) { lo = l2.tick(l1.tick(x)); hi = h2.tick(h1.tick(x)); }
  void clear() { l1.clear(); l2.clear(); h1.clear(); h2.clear(); }
};
struct Turn { Biquad a; float f = 0; void set(float fc, float sr) { if (std::fabs(fc - f) < f * 1e-4f) return; f = fc; const double w = DTAU * std::min(fc, .49f * sr) / sr, cs = std::cos(w), al = std::sin(w) / (2 * .70710678), a0 = 1 + al; a.b0 = (float)((1 - al) / a0); a.b1 = (float)(-2 * cs / a0); a.b2 = 1; a.a1 = a.b1; a.a2 = a.b0; } inline float tick(float x) { return a.tick(x); } void clear() { a.clear(); } };
inline float soften(float x) { const float a = std::fabs(x); return a < .7f ? x : (x < 0 ? -1.f : 1.f) * (.7f + .3f * tanhq((a - .7f) / .3f)); }         // untouched up to 0.7, never past 1
inline float evenOut(float g, float ref = .22f) { return ref / tanhq(ref * g); }                         // how much quieter after a drive, so that an ordinary level stays where it was
inline float lin(float db) { return std::exp(db * .115129255f); }

// ================================================================ HOOF: two kinds of dirt, weight, a filter and a squash
enum { HF_TUBE, HF_MECH, HF_WEIGHT, HF_CUT, HF_RES, HF_SQUEEZE, HF_MIX, HF_OUT };
inline const Spec DS_HOOF[] = {
  {"tube", "Tube", 'f', .35f, 0, 1, "%", false, nullptr, -1, 0, -1, 0, "Warm dirt: rounds the tops off"},
  {"mech", "Mech", 'f', .12f, 0, 1, "%", false, nullptr, -1, 0, -1, 0, "Cold dirt: folds the wave back on itself"},
  {"weight", "Weight", 'f', .35f, 0, 1, "%", false, nullptr, -1, 0, -1, 0, "More at the bottom, less mud above it"},
  {"cutoff", "Cutoff", 'f', 18000, 60, 18000, "Hz", true, nullptr, -1, 0, -1, 0, "A low-pass after the dirt. All the way up, it is out of the way"},
  {"reso", "Resonance", 'f', .2f, 0, 1, "%", false, nullptr, -1, 0, -1, 0, "How hard the filter sings"},
  {"squeeze", "Squeeze", 'f', .35f, 0, 1, "%", false, nullptr, -1, 0, -1, 0, "Pulls everything to one level: thick and loud"},
  {"mix", "Mix", 'f', 1, 0, 1, "%", false, nullptr, -1, 0, -1, 0, "How much of it you hear"},
  {"out", "Output", 'f', 0, -24, 12, "dB", false, nullptr, -1, 0, -1, 0, "Its level"}};
struct Hoof : Device {                       // show: level in, gain of the squeeze in dB, level out, how dirty
  Ramp rm, ro, rd[6];
  void take(const Device &o) override { *this = static_cast<const Hoof &>(o); }
  int lag() const override { return Over2::LAT; }
  Biquad w[2][2]; Over2 o[2]; DcBlock dc[2]; MxFilter f[2]; Follower env; Delay23 p[2]; float lastW = -1, cut = 0, g = 1;
  void init() override { for (auto &d : dc) d.init(sr); env.set(.003f, .10f, sr); }
  void clear() override { for (int c = 0; c < 2; c++) { w[c][0].clear(); w[c][1].clear(); o[c] = Over2(); dc[c] = DcBlock(); dc[c].init(sr); f[c] = MxFilter(); p[c] = Delay23(); } env.v = 0; g = 1; }
  void run(float *L, float *R, int n, const Moment &) override {
    const float tb = val[HF_TUBE], mc = val[HF_MECH], we = val[HF_WEIGHT], sq = val[HF_SQUEEZE]; rm.aim(val[HF_MIX], n); ro.aim(lin(val[HF_OUT]), n);
    if (std::fabs(we - lastW) > .002f) { lastW = we; Biquad b; b.set(BQ_BELL, 88, sr, .9, 8.5 * we); coef(w[0][0], b); coef(w[1][0], b); b.set(BQ_BELL, 330, sr, .8, -4.0 * we); coef(w[0][1], b); coef(w[1][1], b); }
    { const float q = 1 + 4 * tb + 30 * tb * tb; rd[0].aim(q, n); rd[1].aim(evenOut(q, .30f), n); rd[2].aim(std::min(1.f, tb * 4), n); rd[3].aim(.10f * tb, n); rd[4].aim(1 + 3 * mc + 16 * mc * mc, n); rd[5].aim(std::min(1.f, mc * 3), n); } float g1 = 1, k1 = 1, m1 = 0, bi = 0, g2 = 1, m2 = 0;
    auto dirt = [&](float x) { if (m1 > 0) x += ((tanhq(x * g1 + bi) - tanhq(bi)) * k1 - x) * m1; if (m2 > 0) { const float v = x * g2; x += ((std::sin(.5f * PI * v) * .72f + .28f * clampv(v, -1.f, 1.f)) * .40f - x) * m2; } return x; };
    float *x[2] = {L, R}, in = 0, ou = 0, di = 0, gd = 0; const float to = val[HF_CUT] < 17200 ? 1.f : 0.f, ck = 1.f / (.004f * sr); if (to > 0 || cut > 0) for (auto &q : f) q.set(F_LP24, val[HF_CUT], val[HF_RES], sr);
    for (int i = 0; i < n; i++) {
      float y[2], d[2]; cut = cut < to ? std::min(to, cut + ck) : std::max(to, cut - ck); const float mx = rm(), out = ro(); g1 = rd[0](); k1 = rd[1](); m1 = rd[2](); bi = rd[3](); g2 = rd[4](); m2 = rd[5]();
      for (int c = 0; c < 2; c++) { d[c] = p[c].tick(x[c][i]); const float a = w[c][1].tick(w[c][0].tick(x[c][i])); y[c] = dc[c].tick(o[c].tick(a, dirt)); if (cut > 0) y[c] += (f[c].tick(y[c]) - y[c]) * cut; }
      const float lv = env.tick(std::max(std::fabs(y[0]), std::fabs(y[1]))), dB = lin2db(lv + 1e-6f), floor = clampv((dB + 74) / 18, 0.f, 1.f); gd = sq * clampv((-8 - dB) * .74f, -20.f, 15.f * floor); g += (lin(gd) - g) * .01f;
      for (int c = 0; c < 2; c++) { float z = y[c] * g; if (sq > 0) z += (soften(z) - z) * std::min(1.f, sq * 6); in = std::max(in, std::fabs(d[c])); di += std::fabs(z - d[c]); x[c][i] = (d[c] + (z - d[c]) * mx) * out; ou = std::max(ou, std::fabs(x[c][i])); }
    }
    tell(0, in); tell(1, gd); tell(2, ou); tell(3, di / (2 * n));
  }
};

// ================================================================ CERBERUS: three heads, each with a band of its own between its teeth
#define CH_BITES "Tube|Clip|Fuzz|Fold|Rectify|Tape|Crush|Shred"
enum { CB_LO, CB_HI, CB_D1, CB_D2, CB_D3, CB_T1, CB_T2, CB_T3, CB_L1, CB_L2, CB_L3, CB_FEED, CB_GATE, CB_MIX, CB_OUT };
inline const Spec DS_CERBERUS[] = {
  {"lo", "Low Split", 'f', 150, 50, 900, "Hz", true, nullptr, -1, 0, -1, 0, "Where the left head stops and the middle one begins"},
  {"hi", "High Split", 'f', 2200, 900, 9000, "Hz", true, nullptr, -1, 0, -1, 0, "Where the middle head stops and the right one begins"},
  {"d1", "Low Bite", 'f', .22f, 0, 1, "%", false, nullptr, -1, 0, -1, 0, "How hard the left head bites"},
  {"d2", "Mid Bite", 'f', .45f, 0, 1, "%", false, nullptr, -1, 0, -1, 0, "How hard the middle head bites"},
  {"d3", "High Bite", 'f', .35f, 0, 1, "%", false, nullptr, -1, 0, -1, 0, "How hard the right head bites"},
  {"t1", "Low Teeth", 'e', 0, 0, 7, "", false, CH_BITES, -1, 0, -1, 0, "The kind of distortion on the low band"},
  {"t2", "Mid Teeth", 'e', 3, 0, 7, "", false, CH_BITES, -1, 0, -1, 0, "The kind of distortion on the middle band"},
  {"t3", "High Teeth", 'e', 1, 0, 7, "", false, CH_BITES, -1, 0, -1, 0, "The kind of distortion on the high band"},
  {"l1", "Low", 'f', 0, -24, 12, "dB", false, nullptr, -1, 0, -1, 0, "The low band's level"},
  {"l2", "Mid", 'f', 0, -24, 12, "dB", false, nullptr, -1, 0, -1, 0, "The middle band's level"},
  {"l3", "High", 'f', -2, -24, 12, "dB", false, nullptr, -1, 0, -1, 0, "The high band's level"},
  {"feed", "Howl", 'f', 0, 0, 1, "%", false, nullptr, -1, 0, -1, 0, "Feeds the sound back into the middle head, tuned to the low split"},
  {"gate", "Gate", 'f', -80, -80, -12, "dB", false, nullptr, -1, 0, -1, 0, "Shuts between the notes, so that all this drive doesn't bring up the hiss. All the way down, it is off"},
  {"mix", "Mix", 'f', 1, 0, 1, "%", false, nullptr, -1, 0, -1, 0, "How much of it you hear"},
  {"out", "Output", 'f', 0, -24, 12, "dB", false, nullptr, -1, 0, -1, 0, "Its level"}};
struct Cerberus : Device {                   // show: how hot each head is, how loud each head is, how open the gate is
  Ramp rm, ro, rf, rb[3][4];
  void take(const Device &o) override { *this = static_cast<const Cerberus &>(o); }
  int lag() const override { return Over2::LAT; }
  Split a[2], b[2]; Turn t[2]; Over2 o[2][3]; DcBlock dc[2]; Delay23 p[2]; DelayLine fb[2]; float hold[2][3] = {{0}}, hg[3] = {0}, lv[3] = {0}, gate = 1; int cnt[2][3] = {{0}}; Follower env;
  void init() override { for (auto &d : dc) d.init(sr); for (auto &d : fb) d.init((int)(.03f * sr)); env.set(.0015f, .05f, sr); }
  void clear() override { for (int c = 0; c < 2; c++) { a[c].clear(); b[c].clear(); t[c].clear(); for (auto &q : o[c]) q = Over2(); dc[c] = DcBlock(); dc[c].init(sr); p[c] = Delay23(); fb[c].clear(); for (float &h : hold[c]) h = 0; } env.v = 0; gate = 1; }
  static inline float bite(int k, float x, float g, float q) {
    switch (k) {
      case 0: return tanhq(x * g + .08f) - tanhq(.08f);
      case 1: return clampv(x * g, -1.f, 1.f);
      case 2: { const float v = x * g, e = std::fabs(v); return (v < 0 ? -1.f : 1.f) * (1 - std::exp(-2 * e * e)); }
      case 3: return std::sin(.5f * PI * x * g);
      case 4: { const float v = tanhq(x * g); return std::fabs(v) * 1.5f - .55f * std::fabs(tanhq(g * .2f)); }
      case 5: return (2 / PI) * std::atan(x * g * 1.5f);
      case 6: return std::round(clampv(x * std::min(g, 4.f), -1.f, 1.f) * q) / q;
      default: { const float v = x * g; return clampv(v, -1.f, 1.f) * (std::sin(v * 6.1f) > -.35f ? 1.f : -.4f); }
    }
  }
  void run(float *L, float *R, int n, const Moment &) override {
    const float s1 = std::min(val[CB_LO], val[CB_HI] * .8f), s2 = val[CB_HI], thr = val[CB_GATE] <= -79.5f ? 0 : lin(val[CB_GATE]); float g[3], k[3], m[3], l[3], q[3]; int ty[3], ds[3]; rm.aim(val[CB_MIX], n); ro.aim(lin(val[CB_OUT]), n); rf.aim(val[CB_FEED] * .92f, n);
    for (int j = 0; j < 3; j++) { const float d = val[CB_D1 + j]; ty[j] = (int)val[CB_T1 + j]; g[j] = lin(42 * d); m[j] = std::min(1.f, d * 8); k[j] = ty[j] == 3 ? .24f : ty[j] == 6 ? 1 / std::min(g[j], 4.f) : evenOut(g[j], j ? .10f : .20f); l[j] = lin(val[CB_L1 + j]); q[j] = std::exp2(7 - 5.4f * d); ds[j] = 1 + (int)(d * d * 14); rb[j][0].aim(g[j], n); rb[j][1].aim(k[j], n); rb[j][2].aim(m[j], n); rb[j][3].aim(l[j], n); }
    for (int c = 0; c < 2; c++) { a[c].set(s1, sr); b[c].set(s2, sr); t[c].set(s2, sr); } float *x[2] = {L, R}, hot[3] = {0}, loud[3] = {0}; const float dl = clampv(sr / s1 - Over2::LAT, 4.f, .029f * sr);
    for (int i = 0; i < n; i++) {
      const float e = env.tick(std::max(std::fabs(L[i]), std::fabs(R[i]))), to = thr <= 0 || e > thr * (gate > .5f ? .6f : 1.f) ? 1.f : 0.f; gate += (to - gate) * (to > gate ? .02f : .0012f); const float mx = rm(), out = ro(), feed = rf(); for (int j = 0; j < 3; j++) { g[j] = rb[j][0](); k[j] = rb[j][1](); m[j] = rb[j][2](); l[j] = rb[j][3](); }
      for (int c = 0; c < 2; c++) {
        const float dry = p[c].tick(x[c][i]); float b3[3], r; a[c].tick(x[c][i], b3[0], r); b3[0] = t[c].tick(b3[0]); b[c].tick(r, b3[1], b3[2]); if (feed > .002f) b3[1] += tanhq(fb[c].at(dl) * 1.6f) * feed * .5f;
        float y = 0; for (int j = 0; j < 3; j++) { float v = b3[j]; if (ty[j] == 6) { if (--cnt[c][j] <= 0) { cnt[c][j] = ds[j]; hold[c][j] = v; } v += (hold[c][j] - v) * m[j]; } const float z = o[c][j].tick(v, [&](float u) { return u + (bite(ty[j], u, g[j], q[j]) * k[j] - u) * m[j]; }); hot[j] = std::max(hot[j], std::fabs(z)); if (j == 1) fb[c].push(z); const float w = z * l[j]; loud[j] = std::max(loud[j], std::fabs(w)); y += w; }
        y = dc[c].tick(y) * gate; x[c][i] = (dry + (y - dry) * mx) * out;
      }
    }
    for (int j = 0; j < 3; j++) { const float h = std::min(1.f, hot[j] * (1 + 3 * val[CB_D1 + j])) * std::sqrt(val[CB_D1 + j]) * gate; hg[j] = std::max(h, hg[j] * .985f); lv[j] = std::max(loud[j], lv[j] * .985f); tell(j, hg[j]); tell(3 + j, lv[j]); } tell(6, gate);
  }
};

// ================================================================ GULLET: a filter shaped like a mouth. It says what the two vowels and the clock tell it
enum { GU_FROM, GU_TO, GU_RATE, GU_SHAPE, GU_SIZE, GU_TEETH, GU_GROWL, GU_FOLLOW, GU_MIX, GU_OUT };
inline const Spec DS_GULLET[] = {
  {"from", "From", 'f', 1, 0, 1, "vowel", false, nullptr, -1, 0, -1, 0, "The vowel it starts on: A, E, I, O, U"},
  {"to", "To", 'f', 0, 0, 1, "vowel", false, nullptr, -1, 0, -1, 0, "The vowel it goes to and comes back from"},
  {"rate", "Rate", 'e', R_4, 0, NRATES - 1, "", false, CH_RATES, -1, 0, -1, 0, "How fast it talks, counted from the bar"},
  {"shape", "Shape", 'e', S_SINE, 0, 5, "", false, CH_SHAPES, -1, 0, -1, 0, "How it moves from one vowel to the other"},
  {"size", "Throat", 'f', 0, -12, 12, "st", false, nullptr, -1, 0, -1, 0, "A bigger throat or a smaller one"},
  {"teeth", "Teeth", 'f', .5f, 0, 1, "%", false, nullptr, -1, 0, -1, 0, "How sharply it speaks"},
  {"growl", "Growl", 'f', .4f, 0, 1, "%", false, nullptr, -1, 0, -1, 0, "Drive going in, so that there is something to say"},
  {"follow", "Follow", 'f', 0, 0, 1, "%", false, nullptr, -1, 0, -1, 0, "The louder the sound, the further it opens. All the way up, the clock has no say"},
  {"mix", "Mix", 'f', .85f, 0, 1, "%", false, nullptr, -1, 0, -1, 0, "How much of it you hear. The sub always passes"},
  {"out", "Output", 'f', 0, -24, 12, "dB", false, nullptr, -1, 0, -1, 0, "Its level"}};
// where the mouth rings for A, E, I, O, U, and how loud each of those is
inline const float VOICE[5][4] = {{730, 1090, 2440, 3400}, {530, 1840, 2480, 3500}, {270, 2290, 3010, 3600}, {570, 840, 2410, 3300}, {300, 870, 2240, 3200}}, LOUD[5][4] = {{1, .72f, .34f, .16f}, {1, .58f, .42f, .20f}, {1, .46f, .42f, .24f}, {1, .66f, .20f, .10f}, {1, .52f, .13f, .08f}};
struct Gullet : Device {                     // show: which vowel (0 to 1), how far the jaw is open, level
  Ramp rm, ro, rd[3], ra[4];
  void take(const Device &o) override { *this = static_cast<const Gullet &>(o); }
  int lag() const override { return Over2::LAT; }
  Svf f[2][4], sub[2]; Over2 o[2]; DcBlock dc[2]; Delay23 p[2]; Follower env; float at = 0, lv = 0;
  void init() override { for (auto &d : dc) d.init(sr); env.set(.004f, .14f, sr); at = val[GU_FROM]; }
  void clear() override { for (int c = 0; c < 2; c++) { for (auto &q : f[c]) q.clear(); sub[c].clear(); o[c] = Over2(); dc[c] = DcBlock(); dc[c].init(sr); p[c] = Delay23(); } env.v = 0; }
  void run(float *L, float *R, int n, const Moment &m) override {
    const float fol = val[GU_FOLLOW], te = val[GU_TEETH], gr = val[GU_GROWL], sz = std::exp2(val[GU_SIZE] / 12), l = .5f + .5f * lfo(m.b / (double)beatsOf((int)val[GU_RATE]) - (val[GU_SHAPE] < .5f ? .25 : 0), (int)val[GU_SHAPE], 11), e = clampv((lin2db(env.v + 1e-6f) + 42) / 36, 0.f, 1.f);
    const float to = lerpf(val[GU_FROM], val[GU_TO], lerpf(l, e, fol)); at += (to - at) * (1 - std::exp(-n / (.0035f * sr))); const float v = clampv(at, 0.f, 1.f) * 4; const int i0 = std::min((int)v, 3); const float u = v - i0, Q = 3.2f + 13 * te * te;
    float amp[4]; for (int k = 0; k < 4; k++) { const float fc = VOICE[i0][k] * std::pow(VOICE[i0 + 1][k] / VOICE[i0][k], u) * sz; amp[k] = lerpf(LOUD[i0][k], LOUD[i0 + 1][k], u) / (Q * (1 + .12f * k)); f[0][k].set(fc, Q * (1 + .12f * k), sr); f[1][k].set(fc * 1.012f, Q * (1 + .12f * k), sr); }
    for (auto &s : sub) s.set(115, .7071f, sr); { const float q = 1 + 3 * gr + 26 * gr * gr; rd[0].aim(q, n); rd[1].aim(evenOut(q, .2f), n); rd[2].aim(3.0f + 3.6f * te, n); } rm.aim(val[GU_MIX], n); ro.aim(lin(val[GU_OUT]), n); for (int j = 0; j < 4; j++) ra[j].aim(amp[j], n); float *x[2] = {L, R}, pk = 0;
    for (int i = 0; i < n; i++) {
      env.tick(std::max(std::fabs(L[i]), std::fabs(R[i]))); const float g = rd[0](), k = rd[1](), up = rd[2](), mx = rm(), out = ro(); for (int j = 0; j < 4; j++) amp[j] = ra[j]();
      for (int c = 0; c < 2; c++) { float lo, bp, hi, y = 0; const float s = o[c].tick(x[c][i], [&](float z) { return (tanhq(z * g + .06f * gr) - tanhq(.06f * gr)) * k; }), dry = p[c].tick(x[c][i]); for (int j = 0; j < 4; j++) { f[c][j].tick(s, lo, bp, hi); y += bp * amp[j]; } sub[c].tick(dry, lo, bp, hi); const float w = soften(dc[c].tick(y) * up) + lo; x[c][i] = (dry + (w - dry) * mx) * out; pk = std::max(pk, std::fabs(x[c][i])); }
    }
    lv = std::max(pk, lv * .985f); const float f1 = VOICE[i0][0] * std::pow(VOICE[i0 + 1][0] / VOICE[i0][0], u); tell(0, v / 4); tell(1, clampv((f1 - 270) / 460, 0.f, 1.f) * std::min(1.f, lv * 6)); tell(2, lv);
  }
};

// ================================================================ LUNG: it breathes in time, along a curve you draw
enum { LU_RATE, LU_SMOOTH, LU_VOLUME, LU_FILTER, LU_CUT, LU_RES, LU_MODE, LU_PAN, LU_MIX, LU_OUT };
inline const Spec DS_LUNG[] = {
  {"rate", "Rate", 'e', R_4, 0, NRATES - 1, "", false, CH_RATES, -1, 0, -1, 0, "How long one breath is, counted from the bar"},
  {"smooth", "Smooth", 'f', .45f, 0, 1, "%", false, nullptr, -1, 0, -1, 0, "From hard steps to one soft line"},
  {"volume", "Volume", 'f', .8f, 0, 1, "%", false, nullptr, -1, 0, -1, 0, "How far the curve pulls the level down"},
  {"filter", "Filter", 'f', 0, 0, 7, "oct", false, nullptr, -1, 0, -1, 0, "How far the curve opens the filter, up from the cutoff. At 0 there is no filter"},
  {"cutoff", "Cutoff", 'f', 220, 40, 8000, "Hz", true, nullptr, -1, 0, -1, 0, "Where the filter stands when the curve is at the bottom"},
  {"reso", "Resonance", 'f', .35f, 0, 1, "%", false, nullptr, -1, 0, -1, 0, "How hard the filter sings"},
  {"mode", "Filter Type", 'e', 0, 0, 2, "", false, "Lowpass|Bandpass|Highpass", -1, 0, -1, 0, "What the filter lets through"},
  {"pan", "Pan", 'f', 0, -1, 1, "%", false, nullptr, -1, 0, -1, 0, "The curve moves it from side to side"},
  {"mix", "Mix", 'f', 1, 0, 1, "%", false, nullptr, -1, 0, -1, 0, "How much of it you hear"},
  {"out", "Output", 'f', 0, -24, 12, "dB", false, nullptr, -1, 0, -1, 0, "Its level"}};
inline float drawn(uint64_t st, double ph, float smooth) {                  // the curve at a place in its cycle: each point glides in over `smooth` of a step
  const double p = (ph - std::floor(ph)) * 16; const int i = (int)p & 15; const float f = (float)(p - std::floor(p)), a = (st >> (((i + 15) & 15) * 4) & 15) / 15.f, b = (st >> (i * 4) & 15) / 15.f; if (smooth < .004f || f >= smooth) return b; float u = f / smooth; u = u * u * (3 - 2 * u); return a + (b - a) * u;
}
struct Lung : Device {                       // show: where the curve is, how far through the breath, the filter, level
  Ramp rv, rp, rm, ro;
  void take(const Device &o) override { *this = static_cast<const Lung &>(o); }
  MxFilter f[2]; float v = -1, wet = 0, lv = 0; void clear() override { f[0] = f[1] = MxFilter(); v = -1; }          // v below zero: it starts where the beat is
  void run(float *L, float *R, int n, const Moment &m) override {
    const double len = beatsOf((int)val[LU_RATE]); rv.aim(val[LU_VOLUME], n); rp.aim(val[LU_PAN], n); rm.aim(val[LU_MIX], n); ro.aim(lin(val[LU_OUT]), n); const float fi = val[LU_FILTER], sm = val[LU_SMOOTH], k = 1 - std::exp(-1.f / ((.0006f + .0022f * sm) * sr)), to = fi > .02f ? 1.f : 0.f, wk = 1.f / (.006f * sr); if (v < 0) { v = drawn(steps, m.b / len, sm); wet = to; } const int mo = val[LU_MODE] < .5f ? F_LP24 : val[LU_MODE] < 1.5f ? F_BP : F_HP24; float pk = 0, fc = 0;
    for (int i = 0; i < n; i++) {
      v += (drawn(steps, (m.b + i * m.bpf) / len, sm) - v) * k; wet = wet < to ? std::min(to, wet + wk) : std::max(to, wet - wk); float l = L[i], r = R[i];
      if (wet > 0) { if ((i & 7) == 0) { fc = std::min(19000.f, val[LU_CUT] * std::exp2(fi * v)); f[0].set(mo, fc, val[LU_RES], sr); f[1].set(mo, fc, val[LU_RES], sr); } const float g = mo == F_BP ? 1.5f : 1.f; l += (f[0].tick(l) * g - l) * wet; r += (f[1].tick(r) * g - r) * wet; }
      const float vo = rv(), pa = rp(), mx = rm(), out = ro(), g = 1 - vo * (1 - v), q = pa * (2 * v - 1), gl = g * std::min(1.f, 1 - q), gr = g * std::min(1.f, 1 + q); L[i] = (L[i] + (l * gl - L[i]) * mx) * out; R[i] = (R[i] + (r * gr - R[i]) * mx) * out; pk = std::max(pk, std::max(std::fabs(L[i]), std::fabs(R[i])));
    }
    lv = std::max(pk, lv * .985f); const double ph = m.b / len; tell(0, v); tell(1, (float)(ph - std::floor(ph))); tell(2, fc); tell(3, lv);
  }
};

// ================================================================ SHRAPNEL: sixteen steps, and something can happen to each
#define CH_SHARDS "Clean|Stutter|Roll|Reverse|Tape Stop|Half Speed|Crush|Chop|Rise|Fall|Close|Ring|Metal|Freeze|Earlier|Silence"
enum Shard { SH_CLEAN, SH_STUT, SH_ROLL, SH_REV, SH_STOP, SH_HALF, SH_CRUSH, SH_CHOP, SH_RISE, SH_FALL, SH_CLOSE, SH_RING, SH_METAL, SH_FREEZE, SH_EARLY, SH_MUTE };
enum { SR_RATE, SR_CHANCE, SR_SEV, SR_SMOOTH, SR_MIX, SR_OUT };
inline const Spec DS_SHRAPNEL[] = {
  {"rate", "Step", 'e', R_16, R_1B, R_32, "", false, CH_RATES, -1, 0, -1, 0, "How long each of the sixteen steps is"},
  {"chance", "Chance", 'f', 1, 0, 1, "%", false, nullptr, -1, 0, -1, 0, "How often a step does what it says. The same pass of the song always rolls the same"},
  {"severity", "Severity", 'f', .5f, 0, 1, "%", false, nullptr, -1, 0, -1, 0, "Finer cuts, deeper pitches, fewer bits"},
  {"smooth", "Smooth", 'f', .2f, 0, 1, "%", false, nullptr, -1, 0, -1, 0, "How softly one step gives way to the next"},
  {"mix", "Mix", 'f', 1, 0, 1, "%", false, nullptr, -1, 0, -1, 0, "How much of it you hear"},
  {"out", "Output", 'f', 0, -24, 12, "dB", false, nullptr, -1, 0, -1, 0, "Its level"}};
struct Shrapnel : Device {                   // show: which step, what it is doing, how much is flying, level
  bool tidy = false;                        // on a deck: where nothing happens at the seam of two steps, nothing is softened there either. In a track's chain it stays as it always was, so that a song goes on sounding the way it was saved
  void nap() override {}                    // it keeps what it heard: some steps play it again
  Ramp rm, ro;
  static constexpr int N = 1 << 18; std::vector<float> h[2]; int64_t w = 0;                               // the last five seconds
  struct Run { int type = 0; double from = 0, len = 1; int k = 0; float hold[2] = {0, 0}; int cnt = 0; MxFilter f[2]; } cur, was; float xf = 1, burst = 0, lv = 0, last[2] = {0}, gap[2] = {0}; int64_t at = INT64_MIN;                // from: the frame it began on, len: in frames
  void init() override { for (auto &q : h) q.assign(N, 0.f); } void clear() override { for (auto &q : h) std::fill(q.begin(), q.end(), 0.f); cur = was = Run(); at = INT64_MIN; xf = 1; }
  inline float read(int c, double p) const {                                 // between two samples it looks at four, so a hat played at half speed doesn't go dull. Steps that keep the speed only ever read whole samples
    p = clampv(p, (double)(w - N + 8), (double)w); const int64_t i = (int64_t)std::floor(p); const float f = (float)(p - i); auto s = [&](int64_t k) { return h[c][(size_t)(std::min(k, w) & (N - 1))]; }; const float b = s(i); if (f < 1e-5f) return b; const float a = s(i - 1), d = s(i + 1), e = s(i + 2); return (((.5f * (e - a) + 1.5f * (b - d)) * f + a - 2.5f * b + 2 * d - .5f * e) * f + .5f * (d - a)) * f + b;
  }
  bool does(int64_t k, uint32_t lap) const { const float c = val[SR_CHANCE]; return step((int)(k & 15)) && (c >= 1 || roll(77, (uint32_t)k + lap * 8191u, 1) < c); }
  void voice(Run &q, double now, float l, float r, float &ol, float &orr, double spb) {                                           // what this run makes of the sound at frame `now`
    const double e = std::max(0., now - q.from), L = q.len; const float s = val[SR_SEV], u = (float)clampv(e / L, 0., 1.); double p = -1; float g = 1; ol = l; orr = r;
    auto loop = [&](double n) { const double j = std::floor(e / n), z = e - j * n; p = now - std::round(j * n); const double ed = std::min(96., n * .2); g = (float)std::min(1., std::min(e < n ? 1. : z / ed, (n - z) / ed)); };
    const double one = (double)beatsOf((int)val[SR_RATE]) * spb; static const double CUT[5] = {1, .5, 1. / 3, .25, .125};
    switch (q.type) {
      case SH_STUT: loop(std::max(48., one * CUT[clampv((int)(s * 4.99f), 0, 4)])); break;
      case SH_ROLL: { const double n = L / 2 / std::exp2(std::floor(u * (2 + 2 * s))); loop(std::max(48., std::min(n, one))); break; }
      case SH_REV: p = std::round(2 * q.from) - now; break;
      case SH_STOP: { const double v = std::pow(1 - u, 1.6 + s); p = q.from + L * (1 - std::pow(1 - u, 2.6 + s)) / (2.6 + s); g = (float)std::min(1., v * 8); break; }
      case SH_HALF: p = q.from + e * .5; break;
      case SH_CRUSH: { if (--q.cnt <= 0) { q.cnt = 2 + (int)(s * s * 60); const float z = std::exp2(8 - 5.5f * s); q.hold[0] = std::round(l * z) / z; q.hold[1] = std::round(r * z) / z; } ol = q.hold[0]; orr = q.hold[1]; return; }
      case SH_CHOP: { const double n = one / (2 + 2 * std::floor(s * 3.99)), z = std::fmod(e, n) / n, ed = std::min(.2, 60 / n); const float k = (float)clampv(std::min(z / ed, (.5 - z) / ed), 0., 1.); ol = l * k; orr = r * k; return; }
      case SH_RISE: { const double rt = 1 + .25 + 1.25 * s; p = q.from - (rt - 1) * L + e * rt; break; }
      case SH_FALL: p = q.from + e * (1 - .2 - .55 * s); break;
      case SH_CLOSE: { if (((int64_t)now & 15) == 0 || q.cnt == 0) { q.cnt = 1; const float fc = 15000 * std::pow((120 + 500 * (1 - s)) / 15000, std::pow(u, .6f)); for (auto &z : q.f) z.set(F_LP24, fc, .35f + .4f * s, sr); } ol = q.f[0].tick(l); orr = q.f[1].tick(r); return; }
      case SH_RING: { const float k = std::sin((float)(DTAU * std::fmod(e * (60 * std::pow(30.f, s)) / sr, 1.))); ol = l * k * 1.3f; orr = r * k * 1.3f; return; }
      case SH_METAL: { const double d = sr / (90 * std::pow(9.f, s)); float a = l, b = r, k = .82f; for (int j = 1; j < 9; j++, k *= .82f) { a += read(0, now - d * j) * k; b += read(1, now - d * j) * k; } ol = a * .32f; orr = b * .32f; return; }
      case SH_FREEZE: { const double n = (.055 - .042 * s) * sr, j = std::floor(e / n), x = now - std::round(j * n), y = now - std::round((j + 1) * n); const float a = (float)(e / n - j); ol = read(0, y) * a + read(0, x) * (1 - a); orr = read(1, y) * a + read(1, x) * (1 - a); return; }
      case SH_EARLY: p = now - std::round(one * (1 + (int)(roll(3, (uint32_t)q.k, 9) * (2 + 5 * s)))); break;
      case SH_MUTE: ol = orr = 0; return;
      default: return;
    }
    ol = read(0, p) * g; orr = read(1, p) * g;
  }
  void run(float *L, float *R, int n, const Moment &m) override {
    const double len = beatsOf((int)val[SR_RATE]), spb = 1 / m.bpf; rm.aim(val[SR_MIX], n); ro.aim(lin(val[SR_OUT]), n); const float xk = 1.f / ((.0012f + .022f * val[SR_SMOOTH] * val[SR_SMOOTH]) * sr); float pk = 0; int k16 = 0;
    for (int i = 0; i < n; i++) {
      const double b = m.b + i * m.bpf; const int64_t k = (int64_t)std::floor(b / len + 1e-9); w++; h[0][(size_t)(w & (N - 1))] = L[i]; h[1][(size_t)(w & (N - 1))] = R[i]; k16 = (int)(k & 15);
      bool cut = false; if (k != at) {                // a new step: the same thing as before goes on as one, anything else begins here
        const int t = does(k, m.lap) ? step(k16) : 0; const bool on = at != INT64_MIN && k == at + 1 && t == cur.type && t != SH_CRUSH; at = k;
        if (!on || k16 == 0) { int c = 1; while (t && c < 16 && ((k16 + c) & 15) && does(k + c, m.lap) && step(k16 + c) == t) c++; was = cur; cur = Run(); cur.type = t; cur.k = (int)k; cur.len = c * len * spb; cur.from = (double)w - (b - k * len) * spb; xf = 0; cut = true; if (t) burst = 1; }
      }
      float l, r; voice(cur, (double)w, L[i], R[i], l, r, spb); if (xf < 1) { float a, c; voice(was, (double)w, L[i], R[i], a, c, spb); xf = std::min(1.f, xf + xk); l = a + (l - a) * xf; r = c + (r - c) * xf; } if (cut && (!tidy || cur.type || was.type)) { gap[0] = last[0] - l; gap[1] = last[1] - r; } l += gap[0]; r += gap[1]; gap[0] *= .988f; gap[1] *= .988f; last[0] = l; last[1] = r;          // what is missing to where the sound just was dies away in a few milliseconds
      const float mx = rm(), out = ro(); L[i] = (L[i] + (l - L[i]) * mx) * out; R[i] = (R[i] + (r - R[i]) * mx) * out; pk = std::max(pk, std::max(std::fabs(L[i]), std::fabs(R[i])));
    }
    burst *= std::exp(-n / (.11f * sr)); lv = std::max(pk, lv * .985f); tell(0, (float)k16); tell(1, (float)cur.type); tell(2, cur.type ? std::max(burst, .18f) : burst); tell(3, lv);
  }
};

// ================================================================ GOAT: one knob
enum { GO_FAT, GO_COLOR, GO_OUT };
inline const Spec DS_GOAT[] = {
  {"fat", "Fat", 'f', .35f, 0, 1, "%", false, nullptr, -1, 0, -1, 0, "Everything, louder and thicker. The goat's eyes say how far you have gone"},
  {"color", "Color", 'f', 0, -1, 1, "%", false, nullptr, -1, 0, -1, 0, "Darker to the left, brighter to the right"},
  {"out", "Output", 'f', -2, -24, 12, "dB", false, nullptr, -1, 0, -1, 0, "Its level"}};
struct Goat : Device {                       // show: how far it is driven, level, gain in dB
  Ramp rm, ro, rd;
  void take(const Device &o) override { *this = static_cast<const Goat &>(o); }
  int lag() const override { return Over2::LAT; }
  Over2 o[2]; DcBlock dc[2]; Delay23 p[2]; Biquad lo[2], hi[2], un[2], to[3]; int go = 0; Follower env; float last = 9, g = 1, lv = 0;
  void init() override { for (auto &d : dc) d.init(sr); env.set(.002f, .18f, sr); } void clear() override { for (int c = 0; c < 2; c++) { o[c] = Over2(); dc[c] = DcBlock(); dc[c].init(sr); p[c] = Delay23(); lo[c].clear(); hi[c].clear(); un[c].clear(); } env.v = 0; g = 1; }
  void run(float *L, float *R, int n, const Moment &) override {
    const float a = val[GO_FAT], co = val[GO_COLOR]; rm.aim(std::min(1.f, a * 12), n); ro.aim(lin(val[GO_OUT] * std::min(1.f, a * 12)), n); rd.aim(1 + 5 * a + 14 * a * a, n); if (std::fabs(co - last) > .0005f) { const bool first = last > 8 || !n; last = co; to[0].set(BQ_LS, 190, sr, .7, -5 * co); to[1].set(BQ_HS, 2600, sr, .7, 7 * co); to[2].set(BQ_HS, 2600, sr, .7, -3 * co); go = n; if (first) for (int c = 0; c < 2; c++) { coef(lo[c], to[0]); coef(hi[c], to[1]); coef(un[c], to[2]); } }
    float *x[2] = {L, R}, pk = 0, cl = 0, gd = 0;
    for (int i = 0; i < n; i++) {
      const float dB = lin2db(env.tick(std::max(std::fabs(L[i]), std::fabs(R[i]))) + 1e-6f), floor = clampv((dB + 76) / 20, 0.f, 1.f); gd = a * clampv((-9 - dB) * .62f, -8.f, 15.f * floor); g += (lin(gd) - g) * .006f; const float mx = rm(), out = ro(), dr = rd(); if (go > 0) { const float k = 1.f / go--; for (int c = 0; c < 2; c++) { near(lo[c], to[0], k); near(hi[c], to[1], k); near(un[c], to[2], k); } }        // lifts what is quiet, then rounds off what is loud
      for (int c = 0; c < 2; c++) { const float d = p[c].tick(x[c][i]), y = hi[c].tick(lo[c].tick(x[c][i])) * g; float z = un[c].tick(dc[c].tick(o[c].tick(y, [&](float u) { const float v = u * dr; return (tanhq(v * .85f + .05f) - tanhq(.05f)) * .62f + .38f * clampv(v * .55f, -1.f, 1.f); }))) * (.80f + .12f * a); cl = std::max(cl, std::fabs(y * dr)); x[c][i] = (d + (z - d) * mx) * out; pk = std::max(pk, std::fabs(x[c][i])); }
    }
    lv = std::max(pk, lv * .985f); tell(0, clampv(a * (.25f + .75f * std::min(1.f, cl * .45f)), 0.f, 1.f)); tell(1, lv); tell(2, gd);
  }
};

// ================================================================ VISE: three bands, each squeezed from above and from below
enum { VI_DEPTH, VI_TIME, VI_UP, VI_DOWN, VI_LOW, VI_MID, VI_HIGH, VI_OUT };
inline const Spec DS_VISE[] = {
  {"depth", "Depth", 'f', .45f, 0, 1, "%", false, nullptr, -1, 0, -1, 0, "How tight. A little goes a long way"},
  {"time", "Time", 'f', 1, .1f, 8, "x", true, nullptr, -1, 0, -1, 0, "Faster and dirtier, or slower and smoother"},
  {"up", "Upward", 'f', 1, 0, 1, "%", false, nullptr, -1, 0, -1, 0, "Lifts what is quiet"},
  {"down", "Downward", 'f', 1, 0, 1, "%", false, nullptr, -1, 0, -1, 0, "Presses what is loud"},
  {"low", "Low", 'f', 0, -18, 12, "dB", false, nullptr, -1, 0, -1, 0, "Under 100 Hz, after the squeeze"},
  {"mid", "Mid", 'f', 0, -18, 12, "dB", false, nullptr, -1, 0, -1, 0, "The middle, after the squeeze"},
  {"high", "High", 'f', -2, -18, 12, "dB", false, nullptr, -1, 0, -1, 0, "Over 2.5 kHz, after the squeeze"},
  {"out", "Output", 'f', 0, -24, 12, "dB", false, nullptr, -1, 0, -1, 0, "Its level"}};
struct Vise : Device {                       // show: each band's level in dB; what is pressed, in dB; what is lifted, in dB
  Ramp rm, ro;
  void take(const Device &o) override { *this = static_cast<const Vise &>(o); }
  Split a[2], b[2]; Turn t[2]; Follower e[3]; float g[3] = {1, 1, 1}, sd[3] = {0}, su[3] = {0};
  void clear() override { for (int c = 0; c < 2; c++) { a[c].clear(); b[c].clear(); t[c].clear(); } for (int j = 0; j < 3; j++) { e[j].v = 0; g[j] = 1; } }
  void run(float *L, float *R, int n, const Moment &) override {
    static const float AT[3] = {.045f, .020f, .011f}, RE[3] = {.26f, .24f, .12f}, HI[3] = {-28, -30, -33}, LO[3] = {-37, -40, -41}, MK[3] = {14.5f, 13, 14}; const float ti = val[VI_TIME], up = val[VI_UP], dn = val[VI_DOWN]; rm.aim(val[VI_DEPTH], n); ro.aim(lin(val[VI_OUT]), n); float mk[3], pd[3] = {0}, pu[3] = {0}; for (int j = 0; j < 3; j++) { e[j].set(AT[j] * ti, RE[j] * ti, sr); mk[j] = lin(MK[j] + val[VI_LOW + j]); }
    for (int c = 0; c < 2; c++) { a[c].set(100, sr); b[c].set(2500, sr); t[c].set(2500, sr); }
    for (int i = 0; i < n; i++) {
      float l3[3], r3[3], q; a[0].tick(L[i], l3[0], q); l3[0] = t[0].tick(l3[0]); b[0].tick(q, l3[1], l3[2]); a[1].tick(R[i], r3[0], q); r3[0] = t[1].tick(r3[0]); b[1].tick(q, r3[1], r3[2]); const float dl = l3[0] + l3[1] + l3[2], dr = r3[0] + r3[1] + r3[2]; float yl = 0, yr = 0;
      for (int j = 0; j < 3; j++) { const float dB = lin2db(e[j].tick(std::max(std::fabs(l3[j]), std::fabs(r3[j]))) + 1e-7f), d = dB > HI[j] ? (dB - HI[j]) * .94f * dn : 0, u = dB < LO[j] ? std::min((LO[j] - dB) * .72f, 24.f) * up * clampv((dB + 92) / 26, 0.f, 1.f) : 0; pd[j] = std::max(pd[j], d); pu[j] = std::max(pu[j], u); g[j] += (lin(u - d) * mk[j] - g[j]) * .02f; yl += l3[j] * g[j]; yr += r3[j] * g[j]; }
      const float de = rm(), out = ro(); L[i] = 1.2f * soften((dl + (yl - dl) * de) * out / 1.2f); R[i] = 1.2f * soften((dr + (yr - dr) * de) * out / 1.2f);
    }
    for (int j = 0; j < 3; j++) { sd[j] += (pd[j] - sd[j]) * .2f; su[j] += (pu[j] - su[j]) * .2f; tell(j, lin2db(e[j].v + 1e-6f)); tell(3 + j, sd[j] * rm.v); tell(6 + j, su[j] * rm.v); }
  }
};

// ================================================================ OUROBOROS: the sound swallows its own tail. Phaser, flanger, chorus
enum { OU_MODE, OU_RATE, OU_DEPTH, OU_CENTER, OU_BITE, OU_SPREAD, OU_MIX, OU_OUT };
inline const Spec DS_OUROBOROS[] = {
  {"mode", "Mode", 'e', 1, 0, 5, "", false, "Phaser 4|Phaser 8|Phaser 12|Flanger|Chorus|Ensemble", -1, 0, -1, 0, "What goes round"},
  {"rate", "Rate", 'e', R_2B, 0, NRATES - 1, "", false, CH_RATES, -1, 0, -1, 0, "How long one turn is, counted from the bar"},
  {"depth", "Depth", 'f', .7f, 0, 1, "%", false, nullptr, -1, 0, -1, 0, "How far it travels"},
  {"center", "Center", 'f', 620, 80, 6000, "Hz", true, nullptr, -1, 0, -1, 0, "The middle of its journey"},
  {"bite", "Bite", 'f', .5f, -.95f, .95f, "%", false, nullptr, -1, 0, -1, 0, "How much it feeds back into itself. To the left, upside down"},
  {"spread", "Spread", 'f', .3f, 0, 1, "%", false, nullptr, -1, 0, -1, 0, "Left and right, apart in time"},
  {"mix", "Mix", 'f', .5f, 0, 1, "%", false, nullptr, -1, 0, -1, 0, "Half and half is the deepest"},
  {"out", "Output", 'f', 0, -24, 12, "dB", false, nullptr, -1, 0, -1, 0, "Its level"}};
struct Ouroboros : Device {                  // show: how many turns it has made, where it is, level
  Ramp rb, rm, ro;
  void take(const Device &o) override { *this = static_cast<const Ouroboros &>(o); }
  float z[2][12] = {{0}}, fb[2] = {0}, lo[2] = {0}, co[2] = {-9, -9}, lv = 0; DelayLine d[2]; float dl[2] = {-1, -1};          // where the notches are and how far back it reaches: out of range when it has just begun, and then it starts where the beat is
  void init() override { for (auto &q : d) q.init((int)(.05f * sr)); } void clear() override { for (auto &c : z) for (float &q : c) q = 0; fb[0] = fb[1] = lo[0] = lo[1] = 0; co[0] = co[1] = -9; dl[0] = dl[1] = -1; en[0][0] = en[1][0] = -1; for (auto &q : d) q.clear(); }
  // Three voices on each side, a third of a turn apart, that lean slowly and tremble a little: the string machines of the seventies. On a way of its own, so the other modes sound to the last bit as they did
  float en[2][3] = {{-1, -1, -1}, {-1, -1, -1}}; void strings(float *L, float *R, int n, const Moment &m) {
    const double ph = m.b / beatsOf((int)val[OU_RATE]); const float de = val[OU_DEPTH], k = 1 - std::exp(-1.f / (.008f * sr)), a = 1 - std::exp(-TAU * std::min(18000.f, val[OU_CENTER] * 9) / sr); rb.aim(val[OU_BITE], n); rm.aim(val[OU_MIX], n); ro.aim(lin(val[OU_OUT]) * (1 + .25f * (1 - std::fabs(2 * val[OU_MIX] - 1))), n); float *x[2] = {L, R}, pk = 0, to[2][3];
    for (int c = 0; c < 2; c++) for (int j = 0; j < 3; j++) { const float s = std::sin((float)(DTAU * std::fmod(ph + j / 3. + c * .5 * val[OU_SPREAD], 1.))), z = std::sin((float)(DTAU * std::fmod(ph * 9 + j / 3. + c * .25, 1.))); if (!c && !j) tell(1, .5f + .5f * s); to[c][j] = (.0085f + .0016f * j + .0042f * de * (1 + s) + .00034f * de * z) * sr; if (en[c][0] < 0 && j == 2) for (int q = 0; q < 3; q++) en[c][q] = to[c][q]; }
    for (int i = 0; i < n; i++) { const float bi = rb(), mx = rm(), up = ro(); for (int c = 0; c < 2; c++) { const float in = x[c][i]; float y = 0; for (int j = 0; j < 3; j++) { en[c][j] += (to[c][j] - en[c][j]) * k; y += d[c].at(en[c][j]); } fb[c] += (y * .62f - fb[c]) * a; y = fb[c]; d[c].push(in + tanhq(y * bi * .3f)); x[c][i] = (in + (y - in) * mx) * up; pk = std::max(pk, std::fabs(x[c][i])); } }
    lv = std::max(pk, lv * .985f); tell(0, (float)std::fmod(ph, 4096.)); tell(2, lv);
  }
  void run(float *L, float *R, int n, const Moment &m) override {
    if (val[OU_MODE] > 4.5f) { strings(L, R, n, m); return; }
    const int mo = (int)val[OU_MODE], st = mo == 0 ? 4 : mo == 1 ? 8 : 12; const double ph = m.b / beatsOf((int)val[OU_RATE]); const float de = val[OU_DEPTH], k = 1 - std::exp(-1.f / (.006f * sr)); rb.aim(val[OU_BITE], n); rm.aim(val[OU_MIX], n); ro.aim(lin(val[OU_OUT]) * (1 + .32f * (1 - std::fabs(2 * val[OU_MIX] - 1))), n); float *x[2] = {L, R}, pk = 0, to[2];
    for (int c = 0; c < 2; c++) { const float s = .5f - .5f * std::cos((float)(DTAU * (ph - std::floor(ph) + c * .5 * val[OU_SPREAD]))); if (mo <= 2) { const float fc = clampv(val[OU_CENTER] * std::exp2((s * 2 - 1) * 2.4f * de), 45.f, .45f * sr), t = std::tan(PI * fc / sr); to[c] = (t - 1) / (t + 1); } else if (mo == 3) to[c] = (.00025f + .0065f * de * s * std::sqrt(620 / val[OU_CENTER])) * sr; else to[c] = (.009f + .011f * de * s + c * .0021f) * sr; if (c == 0) tell(1, s); if (mo <= 2 ? co[c] < -2 : dl[c] < 0) (mo <= 2 ? co : dl)[c] = to[c]; }
    for (int i = 0; i < n; i++) { const float bi = rb(), mx = rm(), up = ro(); for (int c = 0; c < 2; c++) {
      const float in = x[c][i]; float y; if (mo <= 2) { co[c] += (to[c] - co[c]) * k; const float a = co[c]; lo[c] += (fb[c] - lo[c]) * .012f; y = in + tanhq((fb[c] - lo[c]) * bi); for (int j = 0; j < st; j++) { const float w = y - a * z[c][j], o = a * w + z[c][j]; z[c][j] = w; y = o; } fb[c] = y; }
      else { dl[c] += (to[c] - dl[c]) * k * .75f; y = d[c].at(std::max(1.f, dl[c])); d[c].push(in + tanhq(y * (mo == 3 ? bi * .96f : bi * .35f))); if (mo == 4) y = (y + d[c].at(std::max(1.f, dl[c] * 1.37f + 40))) * .72f; }
      x[c][i] = (in + (y - in) * mx) * up; pk = std::max(pk, std::fabs(x[c][i]));
    } }
    lv = std::max(pk, lv * .985f); tell(0, (float)std::fmod(ph, 4096.)); tell(2, lv);
  }
};

// ================================================================ ANVIL: a compressor, with a hammer that comes down when it does
enum { AN_THRESH, AN_RATIO, AN_ATT, AN_REL, AN_KNEE, AN_MAKE, AN_SOURCE, AN_MIX, AN_KEY };
inline const Spec DS_ANVIL[] = {
  {"threshold", "Threshold", 'f', -20, -60, 0, "dB", false, nullptr, -1, 0, -1, 0, "Above this, it presses"},
  {"ratio", "Ratio", 'f', 4, 1, 30, "x", true, nullptr, -1, 0, -1, 0, "How hard it presses: 4 lets one in four decibels through"},
  {"attack", "Attack", 'f', .008f, .0002f, .12f, "s", true, nullptr, -1, 0, -1, 0, "How fast the hammer falls. Slower lets the hit through first"},
  {"release", "Release", 'f', .12f, .01f, 1.5f, "s", true, nullptr, -1, 0, -1, 0, "How fast it lets go"},
  {"knee", "Knee", 'f', 6, 0, 24, "dB", false, nullptr, -1, 0, -1, 0, "How gradually it begins"},
  {"makeup", "Makeup", 'f', 7, 0, 24, "dB", false, nullptr, -1, 0, -1, 0, "Louder afterwards"},
  {"source", "Listens To", 'e', 0, 0, 2, "", false, "This Track|The Kick|A Track", -1, 0, -1, 0, "Itself, or the kick drum: then the kick pushes it down, by as much as threshold and ratio say"},
  {"mix", "Mix", 'f', 1, 0, 1, "%", false, nullptr, -1, 0, -1, 0, "Less than all of it leaves the hits alive"},
  {"key", "Which Track", 'i', -1, -1, USERHEADS - 1, "track", false, nullptr, -1, 0, -1, 0, "The track that pushes it down"}};
struct Anvil : Device {                      // show: how far it presses in dB, level in, level out, the hammer
  Ramp rm, ro;
  void take(const Device &o) override { *this = static_cast<const Anvil &>(o); }
  Comp c; float hm = 0, li = 0, lo = 0, gk = 0; void clear() override { c.g.v = 0; }
  int hears() const override { return want[AN_SOURCE] > 1.5f ? (int)want[AN_KEY] : -1; }
  void run(float *L, float *R, int n, const Moment &m) override {
    const Heard key = val[AN_SOURCE] > 1.5f ? m.track((int)val[AN_KEY]) : Heard(); c.set(val[AN_THRESH], val[AN_RATIO], val[AN_ATT], val[AN_REL], val[AN_KNEE], 0, sr); const bool kick = val[AN_SOURCE] > .5f && val[AN_SOURCE] < 1.5f && m.duck; rm.aim(val[AN_MIX], n); ro.aim(lin(val[AN_MAKE]), n); const float am = -val[AN_THRESH] * (1 - 1 / val[AN_RATIO]), was = c.gr; float gr = 0, pi = 0, po = 0;
    for (int i = 0; i < n; i++) { const float p = std::max(std::fabs(L[i]), std::fabs(R[i])); float g; if (kick) { gk += (am * m.duck[i] - gk) * .02f; c.gr = gk; g = lin(-gk); } else g = c.tick(key ? std::max(std::fabs(key.l[i]), std::fabs(key.r[i])) : p); gr = std::max(gr, c.gr); g = 1 + (g * ro() - 1) * rm(); L[i] *= g; R[i] *= g; pi = std::max(pi, p); po = std::max(po, std::max(std::fabs(L[i]), std::fabs(R[i]))); }
    hm = std::max(hm * std::exp(-n / (.10f * sr)), clampv((gr - was) * .9f, 0.f, 1.f)); li = std::max(pi, li * .985f); lo = std::max(po, lo * .985f); tell(0, gr); tell(1, li); tell(2, lo); tell(3, hm);
  }
};

// ================================================================ SCALPEL: an equalizer
enum { SC_LC, SC_LF, SC_LG, SC_AF, SC_AG, SC_AQ, SC_BF, SC_BG, SC_BQ, SC_HF, SC_HG, SC_HC, SC_OUT, SC_CF, SC_CG, SC_CQ, SC_DF, SC_DG, SC_DQ };
inline const Spec DS_SCALPEL[] = {
  {"lowcut", "Low Cut", 'f', 20, 20, 1200, "Hz", true, nullptr, -1, 0, -1, 0, "Takes away everything under it. All the way down, it is off"},
  {"lf", "Low", 'f', 110, 30, 600, "Hz", true, nullptr, -1, 0, -1, 0, "Where the low shelf ends"},
  {"lg", "Low Gain", 'f', 0, -18, 18, "dB", false, nullptr, -1, 0, -1, 0, "Lifts or lowers everything under it"},
  {"af", "Mid 1", 'f', 420, 60, 6000, "Hz", true, nullptr, -1, 0, -1, 0, "Where the first blade cuts"},
  {"ag", "Mid 1 Gain", 'f', 0, -24, 18, "dB", false, nullptr, -1, 0, -1, 0, "Up or down"},
  {"aq", "Mid 1 Width", 'f', 1.2f, .3f, 12, "x", true, nullptr, -1, 0, -1, 0, "Higher is narrower"},
  {"bf", "Mid 2", 'f', 2600, 200, 15000, "Hz", true, nullptr, -1, 0, -1, 0, "Where the second blade cuts"},
  {"bg", "Mid 2 Gain", 'f', 0, -24, 18, "dB", false, nullptr, -1, 0, -1, 0, "Up or down"},
  {"bq", "Mid 2 Width", 'f', 1.2f, .3f, 12, "x", true, nullptr, -1, 0, -1, 0, "Higher is narrower"},
  {"hf", "High", 'f', 8000, 1500, 16000, "Hz", true, nullptr, -1, 0, -1, 0, "Where the high shelf begins"},
  {"hg", "High Gain", 'f', 0, -18, 18, "dB", false, nullptr, -1, 0, -1, 0, "Lifts or lowers everything over it"},
  {"highcut", "High Cut", 'f', 20000, 800, 20000, "Hz", true, nullptr, -1, 0, -1, 0, "Takes away everything over it. All the way up, it is off"},
  {"out", "Output", 'f', 0, -24, 12, "dB", false, nullptr, -1, 0, -1, 0, "Its level"},
  {"cf", "Mid 3", 'f', 1100, 60, 12000, "Hz", true, nullptr, -1, 0, -1, 0, "Where the third blade cuts"},
  {"cg", "Mid 3 Gain", 'f', 0, -24, 18, "dB", false, nullptr, -1, 0, -1, 0, "Up or down"},
  {"cq", "Mid 3 Width", 'f', 1.2f, .3f, 12, "x", true, nullptr, -1, 0, -1, 0, "Higher is narrower"},
  {"df", "Mid 4", 'f', 5200, 200, 16000, "Hz", true, nullptr, -1, 0, -1, 0, "Where the fourth blade cuts"},
  {"dg", "Mid 4 Gain", 'f', 0, -24, 18, "dB", false, nullptr, -1, 0, -1, 0, "Up or down"},
  {"dq", "Mid 4 Width", 'f', 1.2f, .3f, 12, "x", true, nullptr, -1, 0, -1, 0, "Higher is narrower"}};
struct Scalpel : Device {                    // show: level in, level out
  Ramp ro;
  void take(const Device &o) override { *this = static_cast<const Scalpel &>(o); }
  Biquad q[2][8], to[8], xq[2][2], xt[2]; int go = 0, xg = 0; bool more = false; float xw[6] = {-1, -1, -1, -1, -1, -1}; float was[13], li = 0, lo = 0, lc = 0, hc = 0; Scalpel() { for (float &w : was) w = -1e9f; glide = .02f; } void clear() override { for (auto &c : q) for (auto &b : c) b.clear(); for (auto &c : xq) for (auto &b : c) b.clear(); }
  void run(float *L, float *R, int n, const Moment &) override {
    // The third and the fourth blade cut first. As long as neither has been moved up or down they aren't there, so what was made before there were four sounds as it did
    bool turned = false; for (int i = 0; i < 6; i++) if (std::fabs(val[SC_CF + i] - xw[i]) > std::fabs(xw[i]) * 1e-4f + 1e-4f) { xw[i] = val[SC_CF + i]; turned = true; } if (turned) { const bool was = more; more |= std::fabs(val[SC_CG]) > .001f || std::fabs(val[SC_DG]) > .001f; xg = n; for (int j = 0; j < 2; j++) { const float *v = &val[SC_CF + 3 * j]; xt[j].set(BQ_BELL, v[0], sr, v[2], v[1]); if (!n) for (auto &c : xq) coef(c[j], xt[j]); else if (!was) { Biquad z; z.set(BQ_BELL, v[0], sr, v[2], 0); for (auto &c : xq) coef(c[j], z); } } }
    if (more) for (int i = 0; i < n; i++) { if (xg > 0) { const float k = 1.f / xg--; for (auto &c : xq) for (int j = 0; j < 2; j++) near(c[j], xt[j], k); } L[i] = xq[0][1].tick(xq[0][0].tick(L[i])); R[i] = xq[1][1].tick(xq[1][0].tick(R[i])); }
    const bool first = was[0] < 0 || !n; bool ch = false; for (int i = 0; i < SC_OUT; i++) if (std::fabs(val[i] - was[i]) > std::fabs(was[i]) * 1e-4f + 1e-4f) { was[i] = val[i]; ch = true; }
    if (ch) { go = n; const float lcF = std::max(10.f, val[SC_LC]), hcF = std::min(val[SC_HC], .46f * sr); const struct { BiKind k; float f, q, g; } S[8] = {{BQ_HP, lcF, .5412f, 0}, {BQ_HP, lcF, 1.3066f, 0}, {BQ_LS, val[SC_LF], .7071f, val[SC_LG]}, {BQ_BELL, val[SC_AF], val[SC_AQ], val[SC_AG]}, {BQ_BELL, val[SC_BF], val[SC_BQ], val[SC_BG]}, {BQ_HS, val[SC_HF], .7071f, val[SC_HG]}, {BQ_LP, hcF, .5412f, 0}, {BQ_LP, hcF, 1.3066f, 0}}; for (int j = 0; j < 8; j++) { to[j].set(S[j].k, S[j].f, sr, S[j].q, S[j].g); if (first) { coef(q[0][j], to[j]); coef(q[1][j], to[j]); } } }
    ro.aim(lin(val[SC_OUT]), n); const float ck = 1.f / (.006f * sr), tl = val[SC_LC] > 21 ? 1.f : 0.f, th = val[SC_HC] < 19500 ? 1.f : 0.f; float *x[2] = {L, R}, pi = 0, po = 0;
    for (int i = 0; i < n; i++) { lc = lc < tl ? std::min(tl, lc + ck) : std::max(tl, lc - ck); hc = hc < th ? std::min(th, hc + ck) : std::max(th, hc - ck); const float out = ro(); if (go > 0) { const float k = 1.f / go--; for (int j = 0; j < 8; j++) { near(q[0][j], to[j], k); near(q[1][j], to[j], k); } } for (int c = 0; c < 2; c++) { float y = x[c][i]; pi = std::max(pi, std::fabs(y)); const float a = q[c][1].tick(q[c][0].tick(y)); y += (a - y) * lc; for (int j = 2; j < 6; j++) y = q[c][j].tick(y); const float b = q[c][7].tick(q[c][6].tick(y)); y += (b - y) * hc; x[c][i] = y * out; po = std::max(po, std::fabs(x[c][i])); } }
    li = std::max(pi, li * .985f); lo = std::max(po, lo * .985f); tell(0, li); tell(1, lo);
  }
};

// ================================================================ RELIC: the sound, off an old record. One turn a bar, so the scratch comes round in time
#define CH_YEARS "1932|1958|1977|1994"
enum { RE_YEAR, RE_DUST, RE_CRACK, RE_WEAR, RE_WARP, RE_HUM, RE_STOP, RE_MIX, RE_OUT };
inline const Spec DS_RELIC[] = {
  {"year", "Year", 'e', 2, 0, 3, "", false, CH_YEARS, -1, 0, -1, 0, "When it was pressed: shellac, mono, club vinyl, or a dubplate"},
  {"dust", "Dust", 'f', .3f, 0, 1, "%", false, nullptr, -1, 0, -1, 0, "Fine noise all the way through"},
  {"crackle", "Crackle", 'f', .35f, 0, 1, "%", false, nullptr, -1, 0, -1, 0, "Scratches. They are in the record, so they come round again"},
  {"wear", "Wear", 'f', .3f, 0, 1, "%", false, nullptr, -1, 0, -1, 0, "Played too often: duller, and it breaks up when loud"},
  {"warp", "Warp", 'f', .25f, 0, 1, "%", false, nullptr, -1, 0, -1, 0, "It isn't flat any more. The pitch leans once a turn"},
  {"hum", "Hum", 'f', .12f, 0, 1, "%", false, nullptr, -1, 0, -1, 0, "The motor and the mains"},
  {"stop", "Stop", 'b', 0, 0, 1, "", false, nullptr, -1, 0, -1, 0, "A hand on the platter. Let go and it spins up again"},
  {"mix", "Mix", 'f', 1, 0, 1, "%", false, nullptr, -1, 0, -1, 0, "How much of it you hear"},
  {"out", "Output", 'f', 0, -24, 12, "dB", false, nullptr, -1, 0, -1, 0, "Its level"}};
struct Relic : Device {                      // show: turns made, speed, a scratch just passed, level
  Ramp rm, ro, rd[3]; Biquad to[3]; int go = 0;
  void take(const Device &o) override { *this = static_cast<const Relic &>(o); }
  DelayLine d[2]; Biquad hp[2], lp[2][2]; Svf ns[2], pf[2]; Rng r1{71}, r2{73}; int64_t idle = 0; float bend = -1, yr = -1, wr = -1, mono = 0, run_ = 0, pop = 0, popv = 0, flash = 0, lv = 0, spd = 1, back = 0, live = 1, hm = 0; int64_t slot = -1; double hp0 = 0;
  bool sounds() const override { return true; }
  void init() override { for (auto &q : d) q.init((int)(1.4f * sr)); } void clear() override { for (int c = 0; c < 2; c++) { d[c].clear(); hp[c].clear(); lp[c][0].clear(); lp[c][1].clear(); ns[c].clear(); pf[c].clear(); } run_ = pop = back = 0; spd = live = 1; }
  void run(float *L, float *R, int n, const Moment &m) override {
    static const float LO[4] = {330, 130, 38, 24}, HI[4] = {3600, 6800, 12500, 16500}, MO[4] = {1, 1, .25f, 0}; const int y = (int)val[RE_YEAR]; const float we = val[RE_WEAR], wa = val[RE_WARP]; rm.aim(val[RE_MIX], n); ro.aim(lin(val[RE_OUT]), n); rd[0].aim(1 + 5 * we * we, n); rd[1].aim(evenOut(1 + 5 * we * we, .3f), n); rd[2].aim(.1f * we, n);
    if (y != yr || std::fabs(we - wr) > .0005f) { const bool first = yr < 0 || !n; yr = (float)y; wr = we; const float f = HI[y] * std::pow(.32f, we); to[0].set(BQ_HP, LO[y], sr, .8); to[1].set(BQ_LP, f, sr, .62); to[2].set(BQ_LP, f * 1.15, sr, .9); go = n; if (first) for (int c = 0; c < 2; c++) { coef(hp[c], to[0]); coef(lp[c][0], to[1]); coef(lp[c][1], to[2]); } }
    const float du = val[RE_DUST] * val[RE_DUST] * .045f, cr = val[RE_CRACK], hu = val[RE_HUM] * val[RE_HUM] * .05f, age = 1.45f - .25f * y, hk = 1 - std::exp(-1.f / (.05f * sr)), bk = 1 - std::exp(-1.f / (.010f * sr)); const bool stop = val[RE_STOP] > .5f; if (!n) { spd = live = stop ? 0.f : 1.f; back = 0; } const float brake = 1.f / (float)(.85 / m.bps * sr), push = 1.f / (float)(.6 / m.bps * sr); for (auto &q : ns) q.set(2600, .5f, sr); for (auto &q : pf) q.set(2100, 1.1f, sr); float pk = 0, heard = 0; for (int i = 0; i < n; i++) heard = std::max(heard, std::max(std::fabs(L[i]), std::fabs(R[i]))); idle = heard > 1e-4f ? 0 : idle + n; const bool awake = !m.still && idle * m.bpf < 8;          // when nothing has played for two bars the needle is lifted: no crackle where the track rests
    for (int i = 0; i < n; i++) {
      const double tn = (m.b + i * m.bpf) / 4; const float an = (float)(DTAU * (tn - std::floor(tn))), away = wa * wa * .0062f * sr * (std::sin(an) + .28f * std::sin(2 * an + 1)) * .5f + wa * wa * .0062f * sr; if (bend < 0) bend = away; bend += (away - bend) * bk; mono += (MO[y] - mono) * hk; run_ += ((awake ? 1.f : 0.f) - run_) * hk * .4f;
      d[0].push(L[i]); d[1].push(R[i]); if (stop) { spd = std::max(0.f, spd - brake); live = 0; } else if (live < 1) { if (spd <= 0 && back > 0) back = 0; spd = std::min(1.f, spd + push); if (spd >= 1) live = std::min(1.f, live + 1.f / (.02f * sr)); } if (live < 1) back = std::min(back + 1 - spd, 1.3f * sr); else back = 0;
      float s[2]; for (int c = 0; c < 2; c++) { const float a = d[c].at(bend + 1), b = live < 1 ? d[c].at(std::min(bend + 1 + back, 1.35f * sr)) * std::min(1.f, spd * 5) : a; s[c] = b + (a - b) * live; } const float mi = .5f * (s[0] + s[1]); s[0] += (mi - s[0]) * mono; s[1] += (mi - s[1]) * mono;
      const int64_t sl = (int64_t)std::floor(tn * 96); if (sl != slot) { slot = sl; const uint32_t q = (uint32_t)(sl % 96 + 96) % 96; const float deep = roll(9, q, (uint32_t)y), now = roll(10, (uint32_t)sl, 5); if (cr > 0 && awake && spd > .3f && (deep < .012f + .075f * cr * cr || now < .02f + .20f * cr * cr)) { pop = (deep < .012f + .075f * cr * cr ? .35f + .65f * roll(11, q, 3) : .06f + .22f * now) * cr * age; popv = roll(12, (uint32_t)sl, 4); flash = std::max(flash, std::min(1.f, pop * 1.6f)); } }           // some scratches are in the record, others are only dust
      const float n1 = r1.bi(), n2 = r2.bi(); float lo, bp, hi, e = pop; pop *= .9945f; if (pop < 1e-5f) pop = 0; hp0 += 50. / sr; if (hp0 >= 1) hp0 -= 1; hm += (n1 - hm) * .004f; const float hum = (std::sin(TAU * (float)hp0) * .7f + .3f * std::sin(TAU * 3 * (float)hp0) + hm * 4) * hu * run_, mx = rm(), out = ro(), g = rd[0](), k = rd[1](), ws = rd[2](); float *x[2] = {L, R}; if (go > 0) { const float q = 1.f / go--; for (int c = 0; c < 2; c++) { near(hp[c], to[0], q); near(lp[c][0], to[1], q); near(lp[c][1], to[2], q); } }
      for (int c = 0; c < 2; c++) { float q = hp[c].tick(s[c]); q = tanhq(q * g + ws) * k - tanhq(ws) * k; ns[c].tick(c ? n2 : n1, lo, bp, hi); float no = (bp + .4f * hi) * du * run_ * age * (.8f + .2f * std::sin(an + c)); pf[c].tick(e * (c ? n2 : n1) * (c ? popv * .6f + .4f : 1 - popv * .6f), lo, bp, hi); no += (bp + .3f * e * (n1 > 0 ? 1 : -1) * .3f) * .9f; q = lp[c][1].tick(lp[c][0].tick(q + no)) + hum; const float dry = x[c][i]; x[c][i] = (dry + (q - dry) * mx) * out; pk = std::max(pk, std::fabs(x[c][i])); }
    }
    flash *= std::exp(-n / (.08f * sr)); lv = std::max(pk, lv * .985f); tell(0, (float)std::fmod(m.b / 4, 4096.)); tell(1, spd); tell(2, flash); tell(3, lv);
  }
};

// ================================================================ WINGS: how wide it is
enum { WI_WIDTH, WI_DIM, WI_SIZE, WI_MONO, WI_SWAY, WI_RATE, WI_OUT };
inline const Spec DS_WINGS[] = {
  {"width", "Width", 'f', 1.35f, 0, 2.5f, "%", false, nullptr, -1, 0, -1, 0, "Mono, as it was at 100%, or wider"},
  {"dimension", "Dimension", 'f', .3f, 0, 1, "%", false, nullptr, -1, 0, -1, 0, "Makes sides out of the middle. In mono it disappears without a trace"},
  {"size", "Size", 'f', .45f, 0, 1, "%", false, nullptr, -1, 0, -1, 0, "How far away those sides are"},
  {"mono", "Mono Bass", 'f', 130, 20, 500, "Hz", true, nullptr, -1, 0, -1, 0, "Everything under this stays in the middle"},
  {"sway", "Sway", 'f', 0, 0, 1, "%", false, nullptr, -1, 0, -1, 0, "It leans from one wing to the other"},
  {"rate", "Sway Rate", 'e', R_1B, 0, NRATES - 1, "", false, CH_RATES, -1, 0, -1, 0, "How fast it leans, counted from the bar"},
  {"out", "Output", 'f', 0, -24, 12, "dB", false, nullptr, -1, 0, -1, 0, "Its level"}};
struct Wings : Device {                      // show: how wide it sounds, how far it leans, level
  Ramp rw, rd, ro;
  void take(const Device &o) override { *this = static_cast<const Wings &>(o); }
  DelayLine d; Biquad h1, h2, dh; float mF = -1, t1 = -1, t2 = -1, em = 0, es = 0, sw = -9, lv = 0; void init() override { d.init((int)(.06f * sr)); dh.set(BQ_HP, 260, sr); } void clear() override { sw = -9; d.clear(); h1.clear(); h2.clear(); dh.clear(); em = es = 0; }
  void run(float *L, float *R, int n, const Moment &m) override {
    if (std::fabs(val[WI_MONO] - mF) > .5f) { mF = val[WI_MONO]; Biquad b; b.set(BQ_HP, mF, sr, .5412); coef(h1, b); b.set(BQ_HP, mF, sr, 1.3066); coef(h2, b); } rw.aim(val[WI_WIDTH], n); rd.aim(val[WI_DIM] * .85f, n); ro.aim(lin(val[WI_OUT]), n); const float a1 = (.004f + .014f * val[WI_SIZE]) * sr, a2 = (.0067f + .0243f * val[WI_SIZE]) * sr, q = val[WI_SWAY] * std::sin((float)(DTAU * std::fmod(m.b / beatsOf((int)val[WI_RATE]), 1.))); float pk = 0; if (t1 < 0) { t1 = a1; t2 = a2; } if (sw < -2) sw = q;
    for (int i = 0; i < n; i++) { const float mi = .5f * (L[i] + R[i]); float s = .5f * (L[i] - R[i]); t1 += (a1 - t1) * .0004f; t2 += (a2 - t2) * .0004f; sw += (q - sw) * .003f; const float wd = rw(), di = rd(), out = ro(), e = di > 0 ? dh.tick(d.at(t1) - d.at(t2)) * di * .7f : 0; d.push(mi); s = h2.tick(h1.tick(s * wd + e)); const float gl = std::min(1.f, 1 - sw), gr = std::min(1.f, 1 + sw); L[i] = (mi + s) * gl * out; R[i] = (mi - s) * gr * out; em += (mi * mi - em) * .0006f; es += (s * s - es) * .0006f; pk = std::max(pk, std::max(std::fabs(L[i]), std::fabs(R[i]))); }
    lv = std::max(pk, lv * .985f); tell(0, clampv(std::sqrt(es / (em + es + 1e-9f)) * 1.35f, 0.f, 1.f)); tell(1, sw); tell(2, lv);
  }
};

}  // namespace ch
#include "gear2.h"
namespace ch {

// ================================================================ the catalog
struct DevInfo { int type; const char *name, *title, *what; const Spec *spec; int np; uint64_t steps; };
inline constexpr uint64_t rowOf(const char *s) { uint64_t v = 0; for (int i = 0; i < 16 && s[i]; i++) { const char c = s[i]; v |= (uint64_t)(c <= '9' ? c - '0' : c - 'a' + 10) << (i * 4); } return v; }          // sixteen hex digits, the first step first
inline const DevInfo *devInfo(int t) {
#define CH_D(id, nm, ti, wh, sp, st) {id, nm, ti, wh, sp, (int)(sizeof(sp) / sizeof(Spec)), st}
  static const DevInfo D[] = {
      CH_D(DV_HOOF, "hoof", "HOOF", "Crusher: two kinds of dirt, a filter and a squash", DS_HOOF, 0), CH_D(DV_CERBERUS, "cerberus", "CERBERUS", "Three-band distortion", DS_CERBERUS, 0), CH_D(DV_GULLET, "gullet", "GULLET", "Talking filter", DS_GULLET, 0),
      CH_D(DV_LUNG, "lung", "LUNG", "Volume and filter along a curve you draw", DS_LUNG, rowOf("0369cfffffedb975")), CH_D(DV_SHRAPNEL, "shrapnel", "SHRAPNEL", "Step glitcher", DS_SHRAPNEL, rowOf("0000001100003322")), CH_D(DV_GOAT, "goat", "GOAT", "One knob: louder and thicker", DS_GOAT, 0),
      CH_D(DV_VISE, "vise", "VISE", "Three-band squeeze, up and down", DS_VISE, 0), CH_D(DV_OUROBOROS, "ouroboros", "OUROBOROS", "Phaser, flanger, chorus", DS_OUROBOROS, 0), CH_D(DV_ANVIL, "anvil", "ANVIL", "Compressor", DS_ANVIL, 0),
      CH_D(DV_SCALPEL, "scalpel", "SCALPEL", "Equalizer", DS_SCALPEL, 0), CH_D(DV_RELIC, "relic", "RELIC", "Old record", DS_RELIC, 0), CH_D(DV_WINGS, "wings", "WINGS", "Stereo width", DS_WINGS, 0),
      CH_D(DV_SPASM, "spasm", "SPASM", "Beat repeat", DS_SPASM, 0), CH_D(DV_RIBCAGE, "ribcage", "RIBCAGE", "Trance gate, sixteen steps", DS_RIBCAGE, rowOf("f0f0ff0ff0f0ff0f")), CH_D(DV_SPIRE, "spire", "SPIRE", "Reverb that climbs", DS_SPIRE, 0),
      CH_D(DV_CHOIR, "choir", "CHOIR", "Vocoder in the key of the song", DS_CHOIR, 0), CH_D(DV_TRIPTYCH, "triptych", "TRIPTYCH", "Three-band compressor", DS_TRIPTYCH, 0), CH_D(DV_CATACOMB, "catacomb", "CATACOMB", "Reverb in places that don't exist", DS_CATACOMB, 0)};
#undef CH_D
  for (auto &i : D) if (i.type == t) return &i; return nullptr;
}
inline Device *makeDevice(int type, int id, float sr) {
  const DevInfo *i = devInfo(type); if (!i) return nullptr; Device *d = nullptr;
  switch (type) { case DV_HOOF: d = new Hoof; break; case DV_CERBERUS: d = new Cerberus; break; case DV_GULLET: d = new Gullet; break; case DV_LUNG: d = new Lung; break; case DV_SHRAPNEL: d = new Shrapnel; break; case DV_GOAT: d = new Goat; break; case DV_VISE: d = new Vise; break; case DV_OUROBOROS: d = new Ouroboros; break; case DV_ANVIL: d = new Anvil; break; case DV_SCALPEL: d = new Scalpel; break; case DV_RELIC: d = new Relic; break; case DV_SPASM: d = new Spasm; break; case DV_RIBCAGE: d = new Ribcage; break; case DV_SPIRE: d = new Spire; break; case DV_CHOIR: d = new Choir; break; case DV_TRIPTYCH: d = new Triptych; break; case DV_CATACOMB: d = new Catacomb; break; default: d = new Wings; }
  d->id = id; d->setup(type, i->spec, i->np, sr, i->steps); return d;
}

// Makes a track as late as the latest one, so that two of them with the same sound in it stay one sound. A change of place is a short crossfade
struct Align {
  static constexpr int N = 512; float l[N] = {0}, r[N] = {0}; int w = 0, cur = 0, to = 0; float x = 1;
  void run(float *L, float *R, int n, int want, float sr) {
    want = clampv(want, 0, N - 1); const float k = 1.f / (.012f * sr);
    for (int i = 0; i < n; i++) { w = (w + 1) & (N - 1); l[w] = L[i]; r[w] = R[i]; if (x >= 1 && want != cur) { to = want; x = 0; } const int a = (w - cur) & (N - 1); if (x >= 1) { L[i] = l[a]; R[i] = r[a]; continue; } const int b = (w - to) & (N - 1); x = std::min(1.f, x + k); L[i] = l[a] + (l[b] - l[a]) * x; R[i] = r[a] + (r[b] - r[a]) * x; if (x >= 1) cur = to; }
  }
};

// ================================================================ a chain of them
struct Rack {
  static constexpr int ROOM = 4 * MAXDEV, ASLEEP = 1 << 30; Device *d[ROOM] = {nullptr}, *left[ROOM] = {nullptr}; int n = 0, nl = 0;                     // more room than a chain may have: one that is fading out still lies here while the next comes in. left: out of the chain, to be taken away by whoever made them
  ~Rack() { for (int i = 0; i < n; i++) delete d[i]; for (int i = 0; i < nl; i++) delete left[i]; }
  Device *find(int id) { for (int i = 0; i < n; i++) if (d[i]->id == id && !d[i]->dying) return d[i]; return nullptr; }
  static Device *newest(Device *x) { while (x && x->heir) x = x->heir; return x; }                  // the one whose knobs you are turning
  // Another sound for a device: a second one like it goes on from where this one is, with the new settings. It listens for 40 ms, until what its
  // echoes still hold of the old settings has died away, and then one fades into the other in 25
  bool swap(Device *x) {
    Device *a = find(x->id), *top = a; if (!a || a->type != x->type) return false; if (nl >= ROOM) return false;
    for (; a->heir; a = a->heir) if (a->over <= 0) { left[nl++] = a->heir; a->heir = nullptr; break; }          // one that nobody has heard yet makes way
    x->take(*a); x->mix = top->mix; a->heir = x; a->over = -1.6f; return true;
  }
  bool pass(int i) { Device *o = d[i], *y = o->heir; if (nl >= ROOM) return false; y->on = o->on; y->dying = o->dying; y->moving = o->moving; y->place = o->place; y->mix = o->mix; y->quiet = o->quiet; o->heir = nullptr; left[nl++] = o; d[i] = y; return true; }
  static void play(Device &x, float *l, float *r, int m, const Moment &mo) {
    if (!x.heir) { x.run(l, r, m, mo); return; } float a[CHUNK], b[CHUNK]; std::copy(l, l + m, a); std::copy(r, r + m, b); x.run(l, r, m, mo); x.heir->settle(mo.edge); play(*x.heir, a, b, m, mo); const float k = 1.f / (.025f * x.sr);
    for (int i = 0; i < m; i++) { x.over = std::min(1.f, x.over + k); const float o = std::max(0.f, x.over), g = o * o * (3 - 2 * o); l[i] += (a[i] - l[i]) * g; r[i] += (b[i] - r[i]) * g; }
  }
  static void hush(Device &x) { for (Device *q = &x; q; q = q->heir) q->clear(); }
  bool put(Device *x) { return find(x->id) ? swap(x) : add(x); }
  bool add(Device *x) { int here = 0; for (int i = 0; i < n; i++) here += !d[i]->dying; if (here >= MAXDEV || n >= ROOM) return false; int at = 0; for (int i = 0; i < n; i++) if (d[i]->dying || d[i]->place < x->place) at = i + 1; for (int i = n; i > at; i--) d[i] = d[i - 1]; d[at] = x; n++; return true; }
  bool out(int i) { if (nl >= ROOM) return false; left[nl++] = d[i]; for (int k = i; k < n - 1; k++) d[k] = d[k + 1]; d[--n] = nullptr; return true; }
  Device *retired() { return nl ? left[--nl] : nullptr; }
  int lag() const { int s = 0; for (int i = 0; i < n; i++) if (d[i]->on && !d[i]->dying) s += d[i]->lag(); return s; }
  bool sounds() const { for (int i = 0; i < n; i++) if (d[i]->on && !d[i]->dying && d[i]->sounds()) return true; return false; }
  void run(float *L, float *R, int frames, const double *b, const double *org, const bool *edge, const float *duck, double bps, uint32_t lap, bool still, const Reins &z = {}) {
    float l0[CHUNK], r0[CHUNK]; const int chunks = (frames + CHUNK - 1) / CHUNK;
    for (int c = 0; c < chunks; c++) {
      const int f = c * CHUNK, m = std::min(CHUNK, frames - f); Moment mo; mo.b = b[c] - org[c]; mo.bpf = (b[c + 1] - b[c]) / m; mo.bps = bps; mo.lap = lap; mo.duck = duck + f; mo.edge = edge[c]; mo.still = still; mo.root = z.root; mo.scale = z.scale; mo.key = z.key; mo.f = f; float *l = L + f, *r = R + f; for (int k = 0; k < m; k++) { if (!(std::fabs(l[k]) < 1e6f)) l[k] = 0; if (!(std::fabs(r[k]) < 1e6f)) r[k] = 0; }          // a number that isn't one, or one from an instrument that has blown up: what follows a level would hold on to it for minutes
      for (int i = 0; i < n; i++) {
        while (d[i]->heir && (d[i]->over >= 1 || d[i]->mix <= 0)) if (!pass(i)) break; Device &x = *d[i]; const float to = x.on && !x.dying && !x.moving ? 1.f : 0.f; if (x.mix <= 0 && to <= 0) continue; float in = 0; for (int k = 0; k < m; k++) in = std::max(in, std::max(std::fabs(l[k]), std::fabs(r[k]))); x.leap |= x.quiet >= ASLEEP;
        if (!x.sounds() && in < 1e-6f && x.quiet > (int)(.7f * x.sr)) { if (x.quiet < ASLEEP || to <= 0) { x.quiet = ASLEEP; for (Device *q = &x; q; q = q->heir) q->nap(); }      /* what it was still doing to the last sound must not meet the next */ x.mix = to; if (x.heir) x.over = 1; continue; }                // nothing in it and nothing coming: it sleeps
        const bool half = x.mix < 1 || to < 1; for (Device *q = &x; q; q = q->heir) { q->ride.look(z.ride, x.id, x.np, z.pos ? z.pos[c] : 0); for (int i = 0; i < x.np; i++) q->swing[i] = 0; if (z.cable) for (int i = 0; i < MAXCABLE; i++) if (const Cable &w = z.cable[i]; w.src >= 0 && w.dev == x.id && w.par < x.np) q->swing[w.par] += w.depth * (z.src[c][w.src] - .5f); } if (x.settle(mo.edge || x.mix <= 0)) x.run(l, r, 0, mo); /* a run of no frames at all: what glides inside it is there too */ std::copy(l, l + m, l0); std::copy(r, r + m, r0); play(x, l, r, m, mo); float ou = 0; bool ok = true; for (int k = 0; k < m; k++) { const float p = std::max(std::fabs(l[k]), std::fabs(r[k])); ok &= p < 1e6f && std::fabs(r[k]) < 1e6f; /* p alone never tells that only the right one is none: the greater of a number and none is the number */ ou = std::max(ou, p); } if (ou > 8) for (int k = 0; k < m; k++) { l[k] = clampv(l[k], -8.f, 8.f); r[k] = clampv(r[k], -8.f, 8.f); }            // 18 dB over the top is as far as it goes
        if (!ok) { hush(x); std::copy(l0, l0 + m, l); std::copy(r0, r0 + m, r); continue; }                                            // a number that isn't one: forget it, and let the sound through
        if (half) { const float k1 = 1.f / (.012f * x.sr); for (int k = 0; k < m; k++) { x.mix = x.mix < to ? std::min(to, x.mix + k1) : std::max(to, x.mix - k1); l[k] = l0[k] + (l[k] - l0[k]) * x.mix; r[k] = r0[k] + (r[k] - r0[k]) * x.mix; } if (x.mix <= 0) hush(x); }
        x.quiet = in < 1e-6f && ou < 1e-6f ? x.quiet + m : 0;
      }
    }
    for (int i = 0; i < n; i++) if (d[i]->mix <= 0 && d[i]->dying) { if (!out(i)) break; i--; }
    Device *s[ROOM]; for (int i = 0; i < n; i++) { Device *x = d[i]; int j = i; while (j > 0 && s[j - 1]->place > x->place) { s[j] = s[j - 1]; j--; } s[j] = x; } bool same = true, ready = true; for (int i = 0; i < n; i++) if (s[i] != d[i]) { same = false; d[i]->moving = true; ready &= d[i]->mix <= 0; }
    if (same || ready) for (int i = 0; i < n; i++) { d[i] = s[i]; d[i]->moving = false; }
  }
};

}  // namespace ch
