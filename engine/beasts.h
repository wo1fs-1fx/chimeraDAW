// Three instruments in the spirit of the synths people reached for around 2008: BEHEMOTH, a wavetable bass that wobbles; BASILISK, four
// sines that twist each other until they growl; HARPY, a swarm of saws that can dive like a hoover. Included by heads.h. The waves, the
// designs and the names are Chimera's own.
//
// A wobble always counts from the clock: from the start of the note, or from the bar. A note can have a rate of its own (bits 2 to 5 of
// its flags, 0 for the knob's), which is how one bar can go slow, slow, quick quick quick.
#pragma once

namespace ch {

#define CH_WAVES "Fangs|Chain|Maw|Grinder|Rust|Siren|Bones|Static|Choir|Talons|Abyss|Scrap"
#define CH_JAWS "Lowpass 24|Lowpass 12|Bandpass|Highpass|Howl|Acid|Comb|Throat"
#define CH_WOBBLES "Sine|Triangle|Ramp up|Ramp down|Square|Random|Drawn"

// ---------------------------------------------------------------- the waves: twelve tables of sixteen shapes, each kept nine times over with fewer and fewer harmonics
struct WaveBank {
  static constexpr int TABLES = 12, FRAMES = 16, LEVELS = 9, TOP = 512; int off[LEVELS], size[LEVELS], all = 0; std::vector<float> d;
  static const WaveBank &get() { static const WaveBank b; return b; }
  const float *frame(int t, int f, int l) const { return &d[(size_t)((t * FRAMES + f) * all + off[l])]; }
  static float shape(int t, double p, float u) {                              // one cycle of the tables that are made point by point
    auto saw = [](double x) { x -= std::floor(x); return (float)(1 - 2 * x); };
    switch (t) {
      case 0: { const float s = saw(p), q = p < .5 ? 1.f : -1.f, w = .5f - .44f * clampv(u * 2 - 1, 0.f, 1.f), n = (p < w ? 1.f : 0.f) - w; return u < .5f ? lerpf(s, q * .8f, u * 2) : n * (1.6f + 1.8f * (u * 2 - 1)); }       // saw, square, thin pulse
      case 1: { const double r = 1 + 7. * u * u + u, x = p * r; return saw(x) * (float)(1 - std::pow(p, 6.)); }                           // a saw pulled back to the start before it has finished
      case 3: return (float)std::sin(DTAU * p + 7.5 * u * std::sin(DTAU * 3 * p) + 1.1 * u * std::sin(DTAU * 8 * p));
      case 4: return std::sin(.5f * PI * ((1 + 8.5f * u) * (float)std::sin(DTAU * p) + .35f * u));                                       // folded over and over
      case 7: { const double st = 64 - 56 * u, x = std::floor(p * st) / st; const float q = 8 - 6.4f * u; return std::round((.6f * saw(x) + .4f * (float)std::sin(DTAU * 2 * x)) * q) / q; }         // too few steps, too few bits
      case 9: { const double r = 1 + 15. * u; return (float)((1 - p) * std::cos(DTAU * p * r) * 1.5 - .35); }                             // a resonance that isn't a filter
      case 10: { const float s = (float)std::sin(DTAU * p), tr = (float)(p < .25 ? 4 * p : p < .75 ? 2 - 4 * p : 4 * p - 4); return u < .5f ? lerpf(s, tr, u * 2) : lerpf(tr, .75f * tanhq(2.2f * tr + .5f * s), u * 2 - 1); }
      default: return 0;
    }
  }
  static bool part(int t, int h, float u, float &a, float &ph) {              // and of the ones made harmonic by harmonic
    const float f = h * 55.f, r = std::pow((float)h, -.85f); ph = .5f * PI;
    switch (t) {
      case 2: { const float v = u * 3.999f; const int i = (int)v; a = 0; for (int k = 0; k < 4; k++) { const float c = VOICE[i][k] * std::pow(VOICE[i + 1][k] / VOICE[i][k], v - i), w = 60 + .075f * c, l = lerpf(LOUD[i][k], LOUD[i + 1][k], v - i), z = (f - c) / w; a += l * std::exp(-.5f * z * z); } a = r * .12f + a * std::pow((float)h, -.25f); return true; }
      case 5: { const float c = 1 + 46 * u * u, z = (h - c) / (.9f + .10f * c); a = std::pow((float)h, -1.05f) + 1.3f * std::exp(-.5f * z * z) * std::pow(c, -.35f); return true; }
      case 6: { a = r * std::fabs(std::cos(PI * h * (.018f + .27f * u))) * (h & 1 ? 1.f : .55f); return true; }
      case 8: { static const uint8_t ON[8] = {1, 2, 3, 4, 6, 8, 12, 16}; a = 0; for (int k = 0; k < 8; k++) if (h == ON[k]) a = .5f + .5f * std::cos(TAU * (k / 8.f - u) * 1.5f); if (h == 1) a += .4f; return true; }
      case 11: { const float s1 = roll(5, (uint32_t)h, (uint32_t)(u * 5)), s2 = roll(5, (uint32_t)h, (uint32_t)(u * 5) + 1), k = u * 5 - std::floor(u * 5), q = lerpf(s1, s2, k); a = std::pow((float)h, -.62f) * q * q * (h > 90 ? 0.f : 1.f) * 1.7f; ph = TAU * roll(6, (uint32_t)h, 1); return true; }
      default: return false;
    }
  }
  WaveBank() {
    for (int l = 0; l < LEVELS; l++) { size[l] = std::max(64, 4096 >> l); off[l] = all; all += size[l] + 1; } d.assign((size_t)(TABLES * FRAMES * all), 0.f); constexpr int LG = 14, N = 1 << LG; RFft big(LG); std::vector<std::unique_ptr<RFft>> ff; for (int l = 0; l < LEVELS; l++) ff.push_back(std::make_unique<RFft>((int)std::lround(std::log2(size[l])))); std::vector<float> x(N), re(N / 2), im(N / 2), a(TOP + 1), b(TOP + 1), r2(4096), i2(4096);
    for (int t = 0; t < TABLES; t++) for (int f = 0; f < FRAMES; f++) {
      const float u = f / (float)(FRAMES - 1); float am, ph; std::fill(a.begin(), a.end(), 0.f); std::fill(b.begin(), b.end(), 0.f);
      if (part(t, 1, u, am, ph)) { for (int h = 1; h <= TOP; h++) { part(t, h, u, am, ph); a[h] = am * std::cos(ph); b[h] = am * std::sin(ph); } }
      else { for (int i = 0; i < N; i++) x[i] = shape(t, (i + .5) / N, u); big.fwd(x.data(), re.data(), im.data()); for (int h = 1; h <= TOP; h++) { a[h] = re[h] / N; b[h] = im[h] / N; } }
      double e = 0; for (int h = 1; h <= TOP; h++) e += a[h] * a[h] + b[h] * b[h]; const float g = .42f / (float)std::sqrt(std::max(e * .5, 1e-9));
      for (int l = 0; l < LEVELS; l++) { const int m = size[l], H = std::min(TOP >> l, m / 2 - 1); std::fill(r2.begin(), r2.end(), 0.f); std::fill(i2.begin(), i2.end(), 0.f); for (int h = 1; h <= H; h++) { const float w = H < 8 ? 1.f : h > H * .75f ? 1 - (h - H * .75f) / (H * .25f + 1) : 1.f; r2[h] = a[h] * g * w * m; i2[h] = b[h] * g * w * m; } float *o = const_cast<float *>(frame(t, f, l)); ff[(size_t)l]->inv(r2.data(), i2.data(), o); o[m] = o[0]; }
    }
  }
  // how many harmonics fit under the top of what can be heard at this pitch
  static int level(float hz, float sr) { const float h = .44f * sr / std::max(hz, 1.f); int l = 0; while (l < LEVELS - 1 && (TOP >> l) > h) l++; return l; }
};
struct Cycle {                               // a place in a table: which shapes, how far between them
  const float *a = nullptr, *b = nullptr; float u = 0; int n = 64;
  void set(const WaveBank &w, int t, float pos, int l) { const float f = clampv(pos, 0.f, 1.f) * (WaveBank::FRAMES - 1); const int i = std::min((int)f, WaveBank::FRAMES - 2); a = w.frame(t, i, l); b = w.frame(t, i + 1, l); u = f - i; n = w.size[l]; }
  inline float at(float p) const { const float x = p * n; int i = (int)x; if (i >= n) i = n - 1; const float f = x - i, y = a[i] + (a[i + 1] - a[i]) * f, z = b[i] + (b[i + 1] - b[i]) * f; return y + (z - y) * u; }
};
inline float wobbleAt(int shape, double ph, uint64_t curve) {                // 0 closed, 1 open. Every shape begins closed, but for the ramp down, which begins open
  const double fl = std::floor(ph); const float f = (float)(ph - fl);
  switch (shape) { case 0: return .5f - .5f * std::cos(TAU * f); case 1: return 1 - std::fabs(2 * f - 1); case 2: return f; case 3: return 1 - f; case 4: return f < .5f ? 1.f : 0.f; case 5: return .5f + .5f * lfo(ph, S_RANDOM, 6); default: return drawn(curve, ph, .5f); }
}

// ---------------------------------------------------------------- BEHEMOTH's filters, for one side
struct Jaw {
  MxFilter f; Svf a, b, v[3]; DelayLine c; float z = 0, q = 0, dl = 100, lp = 0, lk = 0, dr = 1, g[3] = {0}; int mode = 0;
  void init(float sr) { c.init((int)(.04f * sr)); } void clear() { f = MxFilter(); a.clear(); b.clear(); for (auto &x : v) x.clear(); c.clear(); z = lp = 0; }
  void set(int m, float fc, float r, float sr) {
    if (m != mode) { mode = m; clear(); } fc = clampv(fc, 25.f, .45f * sr); const float r15 = r * std::sqrt(r); q = r;
    switch (m) {
      case 0: f.set(F_LP24, fc, r, sr); break; case 1: f.set(F_LP12, fc, r, sr); break; case 2: f.set(F_BP, fc, .25f + .75f * r, sr); break; case 3: f.set(F_HP24, fc, r, sr); break;
      case 4: a.set(fc, .7f + 15 * r15, sr); b.set(fc * 1.02f, .62f, sr); dr = 1.2f + 3.2f * r; break;
      case 5: a.set(fc, .7f + 19 * r15, sr); lk = 1 - std::exp(-TAU * fc * 1.5f / sr); dr = 1.1f + 1.6f * r; break;
      case 6: dl = std::min(sr / fc, .039f * sr); q = .25f + .71f * r; break;
      default: { const float u = clampv(std::log(fc / 80) / std::log(100.f), 0.f, 1.f) * 4; const int i = std::min((int)u, 3); const float Q = 3 + 11 * r; for (int k = 0; k < 3; k++) { v[k].set(VOICE[i][k] * std::pow(VOICE[i + 1][k] / VOICE[i][k], u - i), Q, sr); g[k] = lerpf(LOUD[i][k], LOUD[i + 1][k], u - i) / Q; } }
    }
  }
  inline float tick(float x) {
    float l, p, h; switch (mode) {
      case 0: case 1: case 3: return f.tick(x); case 2: return f.tick(x) * 1.5f;
      case 4: { a.tick(tanhq((x - z * q * .55f) * dr), l, p, h); z = tanhq(l * 1.1f); b.tick(z, l, p, h); return l * 1.15f; }
      case 5: { a.tick(tanhq(x * dr), l, p, h); lp += (l + .16f * p - lp) * lk; return tanhq(lp * 1.05f); }
      case 6: { const float y = c.at(std::max(1.f, dl)); const float o = x + tanhq(y * q * 1.02f); c.push(o); return o * .62f; }
      default: { float y = 0; for (int k = 0; k < 3; k++) { v[k].tick(x, l, p, h); y += p * g[k]; } return y * 2.6f; }
    }
  }
};

// ================================================================ BEHEMOTH: wavetables, two filters, and a wobble
enum { Y_WA = P_OWN, Y_PA, Y_WB, Y_PB, Y_TB, Y_BLEND, Y_BEND, Y_PM, Y_SWARM, Y_SUB, Y_NOISE, Y_F1, Y_C1, Y_R1, Y_F2, Y_C2, Y_R2, Y_ROUTE, Y_DRIVE, Y_TYPE, Y_FEED, Y_RATE, Y_SHAPE, Y_WOB, Y_WPOS, Y_WAMP, Y_RETRIG, Y_ATT, Y_GLIDE, Y_REL, Y_OCT };
inline const Spec SP_BEHEMOTH[] = {CH_COMMON(-6, 0, 0, .6f, 20),
  {"wavea", "Wave A", 'e', 0, 0, WaveBank::TABLES - 1, "", false, CH_WAVES, -1, 0, -1, 0, "The first table of waves"},
  {"posa", "Position A", 'f', .42f, 0, 1, "%", false, nullptr, M_MORPH, .25f, -1, 0, "Where in the table it stands"},
  {"waveb", "Wave B", 'e', 1, 0, WaveBank::TABLES - 1, "", false, CH_WAVES, -1, 0, -1, 0, "The second table of waves"},
  {"posb", "Position B", 'f', .3f, 0, 1, "%", false, nullptr, M_MORPH, .25f, -1, 0, "Where in the table it stands"},
  {"tuneb", "Tune B", 'i', 0, -24, 24, "st", false, nullptr, -1, 0, -1, 0, "The second wave, up or down"},
  {"blend", "Blend", 'f', .4f, 0, 1, "%", false, nullptr, -1, 0, -1, 0, "From wave A to wave B"},
  {"bend", "Bend", 'f', 0, -1, 1, "%", false, nullptr, M_MORPH, .10f, -1, 0, "Squeezes both waves to one side of their cycle"},
  {"twist", "Twist", 'f', 0, 0, 1, "%", false, nullptr, M_TENSION, .10f, -1, 0, "A sine an octave down pushes both waves about: growl"},
  {"swarm", "Swarm", 'f', .18f, 0, 1, "%", false, nullptr, -1, 0, -1, 0, "More and more copies, further and further out of tune"},
  {"sub", "Sub", 'f', .62f, 0, 1, "%", false, nullptr, M_WEIGHT, .25f, -1, 0, "A clean sine under everything, past the filters and the drive"},
  {"noise", "Noise", 'f', 0, 0, 1, "%", false, nullptr, -1, 0, -1, 0, "Hiss into the filters"},
  {"jaw1", "Filter 1", 'e', 0, 0, 7, "", false, CH_JAWS, -1, 0, -1, 0, "The first filter's kind"},
  {"cutoff", "Cutoff 1", 'f', 150, 40, 14000, "Hz", true, nullptr, M_BRIGHT, .20f, M_ENERGY, .07f, "Where the first filter stands when the wobble is shut"},
  {"reso", "Resonance 1", 'f', .38f, 0, 1, "%", false, nullptr, M_TENSION, .12f, -1, 0, "How hard it sings"},
  {"jaw2", "Filter 2", 'e', 4, 0, 7, "", false, CH_JAWS, -1, 0, -1, 0, "The second filter's kind"},
  {"cutoff2", "Cutoff 2", 'f', 900, 40, 14000, "Hz", true, nullptr, M_BRIGHT, .16f, -1, 0, "Where the second filter stands. The wobble moves it too, by half as far"},
  {"reso2", "Resonance 2", 'f', .3f, 0, 1, "%", false, nullptr, M_TENSION, .10f, -1, 0, "How hard it sings"},
  {"route", "Side by Side", 'f', .45f, 0, 1, "%", false, nullptr, -1, 0, -1, 0, "From one filter after the other to both next to each other"},
  {"drive", "Drive", 'f', 20, 0, 42, "dB", false, nullptr, M_DRIVE, .25f, -1, 0, "Into the waveshaper"},
  {"type", "Shaper", 'e', W_TUBE, 0, 5, "", false, CH_SHAPERS, -1, 0, -1, 0, "The kind of distortion"},
  {"feed", "Feedback", 'f', 0, 0, 1, "%", false, nullptr, -1, 0, -1, 0, "What comes out goes back in. Rough, then wild"},
  {"rate", "Wobble Rate", 'e', R_4, 0, NRATES - 1, "", false, CH_RATES, -1, 0, -1, 0, "How long one wobble is. Notes can have a rate of their own: see Wobble under the piano roll"},
  {"shape", "Wobble Shape", 'e', 0, 0, 6, "", false, CH_WOBBLES, -1, 0, -1, 0, "Drawn is the curve on its screen"},
  {"wobble", "Wobble", 'f', 5, 0, 8, "oct", false, nullptr, M_MORPH, .08f, -1, 0, "How far it opens the filters"},
  {"wpos", "Wobble Waves", 'f', .2f, -1, 1, "%", false, nullptr, -1, 0, -1, 0, "How far it moves the waves through their tables"},
  {"wamp", "Wobble Volume", 'f', .15f, 0, 1, "%", false, nullptr, -1, 0, -1, 0, "How far it closes the sound"},
  {"retrig", "From the Note", 'b', 1, 0, 1, "", false, nullptr, -1, 0, -1, 0, "The wobble starts with every note. Off, it counts from the bar"},
  {"attack", "Attack", 'f', .003f, .001f, 1, "s", true, nullptr, -1, 0, -1, 0, "How it starts"},
  {"glide", "Glide", 'f', .06f, 0, .6f, "s", false, nullptr, -1, 0, -1, 0, "How slides travel"},
  {"release", "Release", 'f', .05f, .01f, 2, "s", true, nullptr, -1, 0, -1, 0, "After the note ends"},
  {"octave", "Octave", 'i', 1, 0, 4, "", false, nullptr, -1, 0, -1, 0, "Where it plays"}};
struct Behemoth : Head {                     // aux: the first filter, how open the wobble is, where wave A stands, the rate in use, how far through a wobble, the second filter, where wave B stands
  static constexpr int UN = 7; float pa[UN] = {0}, pb[UN] = {0}, px = 0, sp = 0, lf = 0, lft = 0, v = 0, fbk[2] = {0, 0}, vel = .8f; Adsr amp; Jaw j1[2], j2[2]; Over2 o[2]; DcBlock dc[2]; Biquad hp[2], mp[2], tp[2]; Rng r1{61}, r2{67}; int left = 0, own = 0; double nb = 0; bool any = false; void like(const Head &q) override { auto &h = (const Behemoth &)q; same(q, pa, j1); for (int c = 0; c < 2; c++) { j1[c] = h.j1[c]; j2[c] = h.j2[c]; } same(q, o, &any + 1); }
  void init() override { WaveBank::get(); for (int c = 0; c < 2; c++) { j1[c].init(sr); j2[c].init(sr); dc[c].init(sr); hp[c].set(BQ_HP, 82, sr); mp[c].set(BQ_BELL, 1500, sr, .45, 4.5); tp[c].set(BQ_LP, 11500, sr, .6); } for (int i = 0; i < UN; i++) { pa[i] = i * .137f; pb[i] = i * .211f + .1f; } for (float &q : pa) q -= (int)q; for (float &q : pb) q -= (int)q; lf = lft = std::log2(44.f); }
  void note(const Ev &e, const Timeline &t) override {
    const int m = key(e, t, (int)val[Y_OCT]); lastNote = m; lft = std::log2(midiToHz((float)m)); const bool leg = (e.flags & SF_SLIDE) && amp.st && amp.st != 3; own = e.live ? 0 : e.flags >> 2 & 15; nb = e.beat - e.late;
    if (!leg) { if (!any || val[Y_GLIDE] < .002f || !(e.flags & SF_SLIDE)) lf = lft; amp.on(); if (amp.v < .02f) sp = 0; } any = true; vel = .15f + .85f * e.vel; left = std::max(64, (int)(e.gate / t.bps * sr));
  }
  void silence() override { if (left < 1000000000) { left = 0; amp.off(); } }
  void release(int m) override { if (lastNote == m) { left = 0; amp.off(); } }
  void render(float *l, float *r, float *, int n, const Timeline &t, int c) override {
    const WaveBank &wb = WaveBank::get(); amp.set(val[Y_ATT], .6f, .93f, val[Y_REL], sr); const int rt = own ? own - 1 : (int)val[Y_RATE], sh = (int)val[Y_SHAPE]; const double ph = (t.b[c] - (val[Y_RETRIG] > .5f ? nb : t.org[c])) / beatsOf(rt); const float to = wobbleAt(sh, ph + 1e-9, curve), lk = 1 - std::exp(-1.f / (.0015f * sr)), gk = 1 - std::exp(-1.f / std::max(val[Y_GLIDE] * .4f * sr, 1.f));
    const float sw = val[Y_SWARM], bl = val[Y_BLEND], ga = std::cos(bl * .5f * PI), gb = std::sin(bl * .5f * PI), bend = val[Y_BEND], tw = val[Y_PM] * val[Y_PM] * .9f, nz = val[Y_NOISE] * val[Y_NOISE] * .5f, rou = val[Y_ROUTE], g = lin(val[Y_DRIVE]), feed = val[Y_FEED] * .85f, wamp = val[Y_WAMP], sub = val[Y_SUB] * .60f, tb = std::exp2(val[Y_TB] / 12); const int ty = (int)val[Y_TYPE]; const float og = evenOut(g, ty == W_FOLD ? .5f : .34f) * (ty == W_FOLD ? 1.4f : 2.3f);
    const int un = sw < .004f ? 1 : sw < .35f ? 3 : sw < .7f ? 5 : UN; float dt[UN], pl[UN], pr[UN]; for (int k = 0; k < un; k++) { const float q = un == 1 ? 0 : (k - (un - 1) * .5f) / ((un - 1) * .5f), e = q * (.04f + .40f * sw * sw + .06f * sw); dt[k] = std::exp2(e / 12); const float w = (k == un / 2 ? 1.f : .35f + .65f * std::min(1.f, sw * 2.5f)) / std::sqrt(1 + (un - 1) * .6f); pl[k] = w * (1 - std::max(0.f, q) * .75f); pr[k] = w * (1 + std::min(0.f, q) * .75f); }
    Cycle ra, rb; const float B = std::fabs(bend) > .004f ? std::exp2(bend * 2.2f) : 0; float xa = 0, xb = 0;
    for (int i = 0; i < n; i++) {
      if (left > 0 && --left == 0) amp.off(); const float env = amp.tick(); v += (to - v) * lk; if (env <= 0 && !amp.st) continue; lf += (lft - lf) * gk; const float f = std::exp2(lf), d0 = f / sr;
      if ((i & 7) == 0) { const float wp = val[Y_WPOS] * v; const int la = WaveBank::level(f * (1 + std::fabs(bend)), sr), lb = WaveBank::level(f * tb * (1 + std::fabs(bend)), sr); ra.set(wb, (int)val[Y_WA], xa = val[Y_PA] + wp, la); rb.set(wb, (int)val[Y_WB], xb = val[Y_PB] + wp, lb); const float c1 = val[Y_C1] * std::exp2(val[Y_WOB] * v) * (.8f + .28f * vel), c2 = val[Y_C2] * std::exp2(val[Y_WOB] * .5f * v); aux[0] = c1; aux[5] = c2; for (int s = 0; s < 2; s++) { j1[s].set((int)val[Y_F1], c1 * (1 + .02f * s), val[Y_R1], sr); j2[s].set((int)val[Y_F2], c2 * (1 + .025f * s), val[Y_R2], sr); } }
      px += d0 * .5f; if (px >= 1) px -= 1; const float pm = tw > 0 ? tw * std::sin(TAU * px) : 0; float y[2] = {0, 0};
      for (int k = 0; k < un; k++) {
        pa[k] += d0 * dt[k]; if (pa[k] >= 1) pa[k] -= 1; pb[k] += d0 * dt[k] * tb; if (pb[k] >= 1) pb[k] -= (int)pb[k]; float a = pa[k] + pm, b = pb[k] + pm; a -= std::floor(a); b -= std::floor(b); if (B > 0) { a = std::pow(a, B); b = std::pow(b, B); }
        const float s = ra.at(a) * ga + rb.at(b) * gb; y[0] += s * pl[k]; y[1] += s * pr[k];
      }
      const float n1 = nz > 0 ? r1.bi() * nz : 0, n2 = nz > 0 ? r2.bi() * nz : 0, am = env * (1 - wamp * (1 - v)), gt = std::min(1.f, env * 6) * (.2f + .8f * vel); y[0] += n1; y[1] += n2;
      for (int s = 0; s < 2; s++) { const float x = y[s] * .55f + tanhq(fbk[s]) * feed, a = j1[s].tick(x), b = j2[s].tick(a + (x - a) * rou), m = b + ((a + b) * .72f - b) * rou; fbk[s] = dc[s].tick(o[s].tick(m * (.6f + .4f * am), [&](float q) { return shape(ty, q, g, .05f); })) * og; y[s] = tp[s].tick(mp[s].tick(hp[s].tick(fbk[s] * am * gt))); }
      float sf = f; while (sf > 78) sf *= .5f; sp += sf / sr; if (sp >= 1) sp -= 1; const float u = tanhq(std::sin(TAU * sp) * 1.25f) * sub * env * (1 - wamp * .5f * (1 - v)) * (.25f + .75f * vel); l[i] = y[0] + u; r[i] = y[1] + u;
    }
    aux[1] = v; aux[2] = clampv(xa, 0.f, 1.f); aux[3] = (float)rt; aux[4] = (float)(ph - std::floor(ph)); aux[6] = clampv(xb, 0.f, 1.f);
  }
};

// ================================================================ BASILISK: four sines, each twisting the next
#define CH_COILS "Stack|Two Heads|Fork|Root|Coil|Choir"
#define CH_RATIOS "1/2|1|3/2|2|3|4|5|6|7|8|9|11|13|16"
inline float ratioOf(int i) { static const float R[14] = {.5f, 1, 1.5f, 2, 3, 4, 5, 6, 7, 8, 9, 11, 13, 16}; return R[clampv(i, 0, 13)]; }
enum { BK_COIL = P_OWN, BK_R2, BK_L2, BK_R3, BK_L3, BK_R4, BK_L4, BK_FB, BK_GAZE, BK_BITE, BK_DECAY, BK_RATE, BK_SHAPE, BK_WOB, BK_CUT, BK_RES, BK_WCUT, BK_THROAT, BK_VOWEL, BK_WVOW, BK_SWARM, BK_SUB, BK_DRIVE, BK_TYPE, BK_RETRIG, BK_GLIDE, BK_REL, BK_OCT };
inline const Spec SP_BASILISK[] = {CH_COMMON(-7, 0, .02f, .6f, 20),
  {"coil", "Coil", 'e', 0, 0, 5, "", false, CH_COILS, -1, 0, -1, 0, "Who twists whom"},
  {"r2", "Ratio 2", 'e', 1, 0, 13, "", false, CH_RATIOS, -1, 0, -1, 0, "The second sine's pitch, as a multiple of the first's"},
  {"l2", "Level 2", 'f', .55f, 0, 1, "%", false, nullptr, -1, 0, -1, 0, "How hard the second sine twists"},
  {"r3", "Ratio 3", 'e', 4, 0, 13, "", false, CH_RATIOS, -1, 0, -1, 0, "The third sine's pitch"},
  {"l3", "Level 3", 'f', .4f, 0, 1, "%", false, nullptr, -1, 0, -1, 0, "How hard the third sine twists"},
  {"r4", "Ratio 4", 'e', 3, 0, 13, "", false, CH_RATIOS, -1, 0, -1, 0, "The fourth sine's pitch"},
  {"l4", "Level 4", 'f', .3f, 0, 1, "%", false, nullptr, -1, 0, -1, 0, "How hard the fourth sine twists"},
  {"fb", "Feedback", 'f', .25f, 0, 1, "%", false, nullptr, M_TENSION, .12f, -1, 0, "The fourth sine twists itself, up to noise"},
  {"gaze", "Gaze", 'f', .42f, 0, 1, "%", false, nullptr, M_ENERGY, .10f, M_MORPH, .12f, "All the twisting at once. The pupil shows how much"},
  {"bite", "Bite", 'f', .3f, 0, 1, "%", false, nullptr, -1, 0, -1, 0, "How much more each note begins with"},
  {"decay", "Decay", 'f', .22f, .02f, 2, "s", true, nullptr, -1, 0, -1, 0, "How fast the bite is gone"},
  {"rate", "Wobble Rate", 'e', R_8, 0, NRATES - 1, "", false, CH_RATES, -1, 0, -1, 0, "How long one wobble is. Notes can have a rate of their own"},
  {"shape", "Wobble Shape", 'e', 1, 0, 6, "", false, CH_WOBBLES, -1, 0, -1, 0, "Drawn is the curve on its screen"},
  {"wobble", "Wobble Gaze", 'f', .4f, -1, 1, "%", false, nullptr, M_MORPH, .10f, -1, 0, "How far the wobble turns the gaze"},
  {"cutoff", "Cutoff", 'f', 2000, 60, 16000, "Hz", true, nullptr, M_BRIGHT, .22f, -1, 0, "A low-pass after the sines"},
  {"reso", "Resonance", 'f', .25f, 0, 1, "%", false, nullptr, M_TENSION, .10f, -1, 0, "How hard it sings"},
  {"wcut", "Wobble Cutoff", 'f', 2, 0, 7, "oct", false, nullptr, -1, 0, -1, 0, "How far the wobble opens it"},
  {"throat", "Throat", 'f', .35f, 0, 1, "%", false, nullptr, M_MORPH, .15f, -1, 0, "Vowels over it"},
  {"vowel", "Vowel", 'f', .1f, 0, 1, "vowel", false, nullptr, -1, 0, -1, 0, "A, E, I, O, U"},
  {"wvow", "Wobble Vowel", 'f', .5f, -1, 1, "%", false, nullptr, -1, 0, -1, 0, "The wobble makes it talk"},
  {"swarm", "Swarm", 'f', .25f, 0, 1, "%", false, nullptr, -1, 0, -1, 0, "Three of them, pulled apart"},
  {"sub", "Sub", 'f', .5f, 0, 1, "%", false, nullptr, M_WEIGHT, .25f, -1, 0, "A clean sine underneath"},
  {"drive", "Drive", 'f', 15, 0, 42, "dB", false, nullptr, M_DRIVE, .25f, -1, 0, "Into the waveshaper"},
  {"type", "Shaper", 'e', W_TAPE, 0, 5, "", false, CH_SHAPERS, -1, 0, -1, 0, "The kind of distortion"},
  {"retrig", "From the Note", 'b', 1, 0, 1, "", false, nullptr, -1, 0, -1, 0, "The wobble starts with every note. Off, it counts from the bar"},
  {"glide", "Glide", 'f', .05f, 0, .6f, "s", false, nullptr, -1, 0, -1, 0, "How slides travel"},
  {"release", "Release", 'f', .05f, .01f, 2, "s", true, nullptr, -1, 0, -1, 0, "After the note ends"},
  {"octave", "Octave", 'i', 1, 0, 5, "", false, nullptr, -1, 0, -1, 0, "Where it plays"}};
struct Basilisk : Head {                     // aux: cutoff, how open the wobble is, how strong the gaze is, the rate in use, how far through a wobble, the vowel
  struct Op { float p[4] = {0}, w[2] = {0}; } x[3]; float sp = 0, lf = 0, lft = 0, v = 0, vel = .8f, gz = 0; Adsr amp; Dec bite; MxFilter f[2]; Vowel vo[2]; Over2 o[2]; DcBlock dc[2]; Biquad hp[2], tp[2]; int left = 0, own = 0; double nb = 0; bool any = false; void like(const Head &q) override { same(q, x, &any + 1); }
  void init() override { for (int c = 0; c < 2; c++) { dc[c].init(sr); hp[c].set(BQ_HP, 82, sr); tp[c].set(BQ_LP, 12500, sr, .6); } for (int i = 0; i < 3; i++) for (int k = 0; k < 4; k++) x[i].p[k] = i * .29f; lf = lft = std::log2(44.f); }
  void note(const Ev &e, const Timeline &t) override {
    const int m = key(e, t, (int)val[BK_OCT]); lastNote = m; lft = std::log2(midiToHz((float)m)); const bool leg = (e.flags & SF_SLIDE) && amp.st && amp.st != 3; own = e.live ? 0 : e.flags >> 2 & 15; nb = e.beat - e.late;
    if (!leg) { if (!any || val[BK_GLIDE] < .002f || !(e.flags & SF_SLIDE)) lf = lft; if (amp.v < .02f) { sp = 0; for (auto &q : x) for (float &p : q.p) p = 0; } amp.on(); bite.hit(1, val[BK_DECAY], sr); } any = true; vel = .15f + .85f * e.vel; left = std::max(64, (int)(e.gate / t.bps * sr));
  }
  void silence() override { if (left < 1000000000) { left = 0; amp.off(); } }
  void release(int m) override { if (lastNote == m) { left = 0; amp.off(); } }
  void render(float *l, float *r, float *, int n, const Timeline &t, int c) override {
    amp.set(.003f, .6f, .92f, val[BK_REL], sr); const int rt = own ? own - 1 : (int)val[BK_RATE], co = (int)val[BK_COIL], ty = (int)val[BK_TYPE]; const double ph = (t.b[c] - (val[BK_RETRIG] > .5f ? nb : t.org[c])) / beatsOf(rt); const float to = wobbleAt((int)val[BK_SHAPE], ph + 1e-9, curve), lk = 1 - std::exp(-1.f / (.0015f * sr)), gk = 1 - std::exp(-1.f / std::max(val[BK_GLIDE] * .4f * sr, 1.f));
    const float R2 = ratioOf((int)val[BK_R2]), R3 = ratioOf((int)val[BK_R3]), R4 = ratioOf((int)val[BK_R4]), l2 = val[BK_L2] * val[BK_L2], l3 = val[BK_L3] * val[BK_L3], l4 = val[BK_L4] * val[BK_L4], fb = val[BK_FB] * val[BK_FB] * .30f, sw = val[BK_SWARM], g = lin(val[BK_DRIVE]), thr = val[BK_THROAT], sub = val[BK_SUB] * .60f, og = evenOut(g, ty == W_FOLD ? .5f : .34f) * (ty == W_FOLD ? 1.15f : 1.9f); const int un = sw < .004f ? 1 : 3; const float dt[3] = {1, std::exp2(sw * .22f / 12), std::exp2(-sw * .27f / 12)}, pl[3] = {un == 1 ? 1.f : .62f, .62f, .16f}, pr[3] = {un == 1 ? 1.f : .62f, .16f, .62f};
    auto S = [](float p) { return std::sin(TAU * p); };
    for (int i = 0; i < n; i++) {
      if (left > 0 && --left == 0) amp.off(); const float env = amp.tick(), be = bite.tick(); v += (to - v) * lk; if (env <= 0 && !amp.st) continue; lf += (lft - lf) * gk; const float fr = std::exp2(lf), d0 = fr / sr; gz = clampv(val[BK_GAZE] + val[BK_WOB] * v + val[BK_BITE] * be * .8f, 0.f, 1.5f); const float I = gz * gz * 2.6f + gz * .5f;       // in cycles: how far a full twist goes
      if ((i & 7) == 0) { const float fc = val[BK_CUT] * std::exp2(val[BK_WCUT] * v); aux[0] = fc; f[0].set(F_LP24, fc, val[BK_RES], sr); f[1].set(F_LP24, fc * 1.03f, val[BK_RES], sr); if (thr > .003f) { const float w = val[BK_VOWEL] + val[BK_WVOW] * v; vo[0].set(w, sr); vo[1].set(w + .02f, sr); aux[5] = clampv(w, 0.f, 1.f); } }
      float y[2] = {0, 0}; for (int k = 0; k < un; k++) {
        Op &q = x[k]; const float d = d0 * dt[k]; static const int Z = 4; const float rr[Z] = {1, R2, R3, R4}; for (int j = 0; j < Z; j++) { q.p[j] += d * rr[j]; q.p[j] -= (int)q.p[j]; } const float D = S(q.p[3] + fb * (q.w[0] + q.w[1])); q.w[1] = q.w[0]; q.w[0] = D; float a;
        switch (co) {
          case 0: a = S(q.p[0] + I * l2 * S(q.p[1] + I * l3 * S(q.p[2] + I * l4 * D))); break;
          case 1: a = .62f * S(q.p[0] + I * l2 * S(q.p[1])) + .62f * (.4f + .6f * val[BK_L3]) * S(q.p[2] + I * l4 * D); break;
          case 2: a = S(q.p[0] + I * (l2 * S(q.p[1]) + l3 * S(q.p[2]) + l4 * D)); break;
          case 3: a = .6f * S(q.p[0] + I * l4 * D) + .5f * val[BK_L2] * S(q.p[1] + I * l4 * D) + .5f * val[BK_L3] * S(q.p[2] + I * l4 * D); break;
          case 4: { const float C = S(q.p[2] + I * l4 * D); a = S(q.p[0] + I * l2 * S(q.p[1] + I * .5f * l3 * C) + I * l3 * C); break; }
          default: a = .55f * S(q.p[0]) + .5f * val[BK_L2] * S(q.p[1]) + .45f * val[BK_L3] * S(q.p[2]) + .45f * val[BK_L4] * D * (.4f + gz); break;
        } y[0] += a * pl[k]; y[1] += a * pr[k];
      }
      const float gt = std::min(1.f, env * 6) * (.2f + .8f * vel); for (int s = 0; s < 2; s++) { float q = f[s].tick(y[s] * .5f); if (thr > .003f) q += (vo[s].tick(q) * 2.1f - q) * thr; q = dc[s].tick(o[s].tick(q * (.6f + .4f * env), [&](float z) { return shape(ty, z, g, .04f); })) * og; y[s] = tp[s].tick(hp[s].tick(q * env * gt)); }
      float sf = fr; while (sf > 78) sf *= .5f; sp += sf / sr; if (sp >= 1) sp -= 1; const float u = tanhq(S(sp) * 1.25f) * sub * env * (.25f + .75f * vel); l[i] = y[0] + u; r[i] = y[1] + u;
    }
    aux[1] = v; aux[2] = amp.st ? gz : 0; aux[3] = (float)rt; aux[4] = (float)(ph - std::floor(ph));
  }
};

// ================================================================ HARPY: a swarm of saws, or a hoover
enum { HY_SHAPE = P_OWN, HY_DETUNE, HY_SWARM, HY_SUBO, HY_DIVE, HY_DTIME, HY_CUT, HY_RES, HY_ENV, HY_ATT, HY_DEC, HY_SUS, HY_REL, HY_RATE, HY_WOB, HY_GATE, HY_PAT, HY_CHORUS, HY_DRIVE, HY_WIDTH, HY_OCT };
inline const Spec SP_HARPY[] = {CH_COMMON(-13, .12f, .25f, .4f, 140),
  {"shape", "Hoover", 'f', .25f, 0, 1, "%", false, nullptr, M_MORPH, .2f, -1, 0, "From saws to the chopped, sucking sound of a vacuum cleaner"},
  {"detune", "Detune", 'f', .35f, 0, 1, "%", false, nullptr, M_TENSION, .12f, -1, 0, "How far the swarm is out of tune"},
  {"swarm", "Swarm", 'f', .7f, 0, 1, "%", false, nullptr, -1, 0, -1, 0, "How many of the seven you hear"},
  {"sub", "Octave Under", 'f', .25f, 0, 1, "%", false, nullptr, M_WEIGHT, .15f, -1, 0, "A square wave an octave down"},
  {"dive", "Dive", 'f', 0, -24, 24, "st", false, nullptr, -1, 0, -1, 0, "Where each note comes from, before it arrives at its pitch"},
  {"dtime", "Dive Time", 'f', .09f, .01f, 1.2f, "s", true, nullptr, -1, 0, -1, 0, "How long that takes"},
  {"cutoff", "Cutoff", 'f', 2200, 80, 16000, "Hz", true, nullptr, M_BRIGHT, .28f, M_ENERGY, .08f, "The filter at rest"},
  {"reso", "Resonance", 'f', .2f, 0, 1, "%", false, nullptr, M_TENSION, .12f, -1, 0, "How hard it sings"},
  {"env", "Bite", 'f', 1.5f, 0, 7, "oct", false, nullptr, -1, 0, -1, 0, "How far each note opens the filter"},
  {"attack", "Attack", 'f', .003f, .001f, 2, "s", true, nullptr, -1, 0, -1, 0, "How it starts"},
  {"decay", "Decay", 'f', .3f, .02f, 3, "s", true, nullptr, M_SPACE, .06f, -1, 0, "How fast the bite closes"},
  {"sustain", "Sustain", 'f', .6f, 0, 1, "%", false, nullptr, -1, 0, -1, 0, "What is left while the note holds"},
  {"release", "Release", 'f', .18f, .01f, 4, "s", true, nullptr, M_SPACE, .08f, -1, 0, "After the note ends"},
  {"rate", "Wobble Rate", 'e', R_8, 0, NRATES - 1, "", false, CH_RATES, -1, 0, -1, 0, "Counted from the bar"},
  {"wobble", "Wobble", 'f', 0, 0, 6, "oct", false, nullptr, -1, 0, -1, 0, "How far the clock moves the filter"},
  {"gate", "Gate", 'f', 0, 0, 1, "%", false, nullptr, -1, 0, -1, 0, "Chops it in a pattern on the grid"},
  {"pattern", "Gate Pattern", 'e', 6, 0, 6, "", false, CH_GATES, -1, 0, -1, 0, "Which pattern"},
  {"chorus", "Chorus", 'f', .35f, 0, 1, "%", false, nullptr, -1, 0, -1, 0, "Wide and wet"},
  {"drive", "Drive", 'f', 6, 0, 36, "dB", false, nullptr, M_DRIVE, .2f, -1, 0, "Tube drive"},
  {"width", "Width", 'f', .8f, 0, 1, "%", false, nullptr, -1, 0, -1, 0, "How far the swarm spreads"},
  {"octave", "Octave", 'i', 3, 1, 6, "", false, nullptr, -1, 0, -1, 0, "Where it plays"}};
struct Harpy : Head {                        // aux: cutoff, how open the wobble is, how many notes are held, the gate
  struct V { Osc o[7], s; MxFilter fl, fr; Adsr amp, flt; float f = 220, vel = 0, dv = 0; int left = 0, age = 0, midi = 0; } v[8]; int tick_ = 0; Rng rng{83}; Over2 ol, orr; DcBlock dl, dr; DelayLine cl, cr; double cp = 0, pw = 0; float gv = 1, lv = 0; void like(const Head &q) override { auto &h = (const Harpy &)q; same(q, v, &cl); cl = h.cl; cr = h.cr; same(q, &cp, &lv + 1); }
  void init() override { dl.init(sr); dr.init(sr); cl.init((int)(.06f * sr)); cr.init((int)(.06f * sr)); for (auto &q : v) for (auto &o : q.o) o.p = rng.uni(); }
  void note(const Ev &e, const Timeline &t) override {
    const int m = key(e, t, (int)val[HY_OCT]); lastNote = m; V *b = &v[0]; for (auto &x : v) { if (!x.amp.st) { b = &x; break; } if (x.age < b->age) b = &x; }
    b->f = midiToHz((float)m); b->midi = m; b->vel = e.vel; b->left = std::max(64, (int)(e.gate / t.bps * sr)); b->age = ++tick_; b->amp.v *= .2f; b->flt.v = 0; b->dv = e.late > 0 ? 0 : val[HY_DIVE]; b->amp.on(); b->flt.on();
  }
  void silence() override { for (auto &x : v) if (x.left < 1000000000) { x.left = 0; x.amp.off(); x.flt.off(); } }
  void release(int m) override { for (auto &x : v) if (x.midi == m) { x.left = 0; x.amp.off(); x.flt.off(); } }
  void render(float *l, float *r, float *, int n, const Timeline &t, int c) override {
    static const float D[7] = {0, -.62f, .58f, -.28f, .31f, -1, 1}; const double b = t.b[c] - t.org[c]; const float hv = val[HY_SHAPE], sw = val[HY_SWARM], de = val[HY_DETUNE] * val[HY_DETUNE] * .55f + val[HY_DETUNE] * .06f, wd = val[HY_WIDTH], sb = val[HY_SUBO] * .55f, lw = .5f - .5f * std::cos((float)(DTAU * std::fmod(b / beatsOf((int)val[HY_RATE]), 1.))), dk = std::exp(-1.f / (val[HY_DTIME] * .45f * sr)), g = lin(val[HY_DRIVE]), og = evenOut(g, .22f), ch = val[HY_CHORUS] * .5f; lv += (lw - lv) * .35f; float w[7], rt[7], pl[7], pr[7]; for (int k = 0; k < 7; k++) { w[k] = k == 0 ? 1.f : clampv(sw * 3.4f - (k - 1) / 2 * 1.f, 0.f, 1.f) * .78f; rt[k] = std::exp2(D[k] * de / 12); pl[k] = w[k] * (1 - std::max(0.f, D[k]) * wd * .8f); pr[k] = w[k] * (1 + std::min(0.f, D[k]) * wd * .8f); } int held = 0;
    pw += n * 1.3 / sr; pw -= std::floor(pw); const float duty = .5f + .42f * std::sin(TAU * (float)pw), nm = .30f / std::sqrt(1 + 6 * sw * sw);
    for (auto &x : v) {
      if (!x.amp.st) continue; held++; x.amp.set(val[HY_ATT], val[HY_DEC] * 1.8f, val[HY_SUS], val[HY_REL], sr); x.flt.set(.001f, val[HY_DEC], val[HY_SUS] * .4f, val[HY_REL], sr); const float kt = std::exp2((std::log2(x.f) - 8.f) * .3f);
      for (int i = 0; i < n; i++) {
        if (x.left > 0 && --x.left == 0) { x.amp.off(); x.flt.off(); } const float e = x.amp.tick(), fe = x.flt.tick(); if (!x.amp.st) break; x.dv *= dk; const float f = std::fabs(x.dv) > .002f ? x.f * std::exp2(x.dv / 12) : x.f, d0 = f / sr;
        if ((i & 7) == 0) { const float fc = val[HY_CUT] * kt * std::exp2(val[HY_ENV] * fe * (.4f + .6f * x.vel) + val[HY_WOB] * lv); x.fl.set(F_LP24, fc, val[HY_RES], sr); x.fr.set(F_LP24, fc * 1.02f, val[HY_RES], sr); aux[0] = fc; }
        float yl = 0, yr = 0; for (int k = 0; k < 7; k++) { if (w[k] <= 0) continue; const float d = std::min(.45f, d0 * rt[k]); x.o[k].adv(d); float s = x.o[k].saw(d); if (hv > .003f) s += (x.o[k].pulse(d, clampv(duty * .5f + .25f, .08f, .92f)) * 1.1f * (.55f + .45f * s) - s) * hv; yl += s * pl[k]; yr += s * pr[k]; }
        x.s.adv(d0 * .5f); const float s = x.s.pulse(d0 * .5f, .5f) * sb; const float a = e * x.vel * nm; l[i] += x.fl.tick(yl + s) * a; r[i] += x.fr.tick(yr + s) * a;
      }
    }
    const int pt = gatePattern((int)val[HY_PAT]), st = (int)std::floor(b / STEP_BEATS) & 15; const float tg = 1 - val[HY_GATE] * ((pt >> st & 1) ? 0.f : 1.f), ka = 1 - std::exp(-1.f / (.0015f * sr)), kr = 1 - std::exp(-1.f / (.012f * sr));
    for (int i = 0; i < n; i++) {
      float a = dl.tick(ol.tick(l[i], [&](float q) { return tanhq(q * g); })) * og, z = dr.tick(orr.tick(r[i], [&](float q) { return tanhq(q * g); })) * og; cl.push(a); cr.push(z); if (ch > .003f) { cp += .47 / sr; if (cp >= 1) cp -= 1; const float m1 = .5f + .5f * std::sin(TAU * (float)cp), m2 = .5f + .5f * std::sin(TAU * (float)cp + 1.9f), p = cl.at((.010f + .0045f * m1) * sr), q = cr.at((.012f + .0045f * m2) * sr); a = a * (1 - ch * .4f) + (p * .75f + q * .25f) * ch * 1.2f; z = z * (1 - ch * .4f) + (q * .75f + p * .25f) * ch * 1.2f; }
      gv += (tg - gv) * (tg > gv ? ka : kr); l[i] = a * gv * 1.8f; r[i] = z * gv * 1.8f;
    }
    aux[1] = lv; aux[2] = (float)held; aux[3] = gv;
  }
};

}  // namespace ch
