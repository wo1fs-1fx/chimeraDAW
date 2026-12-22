// Possessed: a voice, or anything else that has one, is said again by something that isn't its owner. What it says stays: how loud each of 32 bands is, from moment
// to moment, is taken off it and put onto another sound, one that sings the chords the song has at that place. So whatever comes out is in key. It is as long as
// what went in, to the sample, and can take its place anywhere. Worked out ahead, off the engine's thread: a whole song takes a second or two.
#pragma once
#include <functional>
#include "listen.h"

namespace ch {
enum { PV_DEMON, PV_ROBOT, PV_CHOIR, PV_GHOST, PV_SWARM, PV_RADIO, NPV };
inline const char *possessorName(int k) { static const char *N[NPV] = {"Demon", "Robot", "Choir", "Ghost", "Swarm", "Radio"}; return k >= 0 && k < NPV ? N[k] : ""; }
struct Sung { double at = 0; int root = 0, third = 3; };       // from this second on: the chord's root, 0 to 11, and its third in semitones, or 0 where it has none

// Thirty-two band-passes side by side, each of them twice in a row. The compiler does four at a time
struct Bank32 {
  static constexpr int B = 32; float g[B], a1[B], a2[B], z[4][B] = {};
  static float hz(int b) { return 100.f * std::pow(110.f, (float)b / (B - 1)); }              // 100 Hz to 11 kHz
  void set(float sr) { for (int b = 0; b < B; b++) { const float w = TAU * std::min(hz(b), sr * .46f) / sr, al = std::sin(w) / (2 * 4.24f), d = 1 / (1 + al); g[b] = al * d; a1[b] = -2 * std::cos(w) * d; a2[b] = (1 - al) * d; } }
  inline void tick(float x, float *o) { for (int b = 0; b < B; b++) { const float u = g[b] * x + z[0][b]; z[0][b] = z[1][b] - a1[b] * u; z[1][b] = -g[b] * x - a2[b] * u; const float y = g[b] * u + z[2][b]; z[2][b] = z[3][b] - a1[b] * y; z[3][b] = -g[b] * u - a2[b] * y; o[b] = y; } }
};

// The room some of them stand in: eight delays that feed each other
struct Crypt {
  std::vector<float> d[8]; int at[8] = {}; float lp[8] = {}, fb[8] = {}, soft = .6f;
  void set(double sr, float t60, float dark) { static const float MS[8] = {29.7f, 37.1f, 41.3f, 47.9f, 53.3f, 61.7f, 71.9f, 83.3f}; soft = 1 - dark; for (int i = 0; i < 8; i++) { d[i].assign((size_t)(MS[i] * .001 * sr) + 1, 0); at[i] = 0; lp[i] = 0; fb[i] = std::pow(10.f, -3 * MS[i] * .001f / t60); } }
  inline void tick(float l, float r, float &ol, float &orr) {
    float v[8]; for (int i = 0; i < 8; i++) { lp[i] += (d[i][(size_t)at[i]] - lp[i]) * soft; v[i] = lp[i] * fb[i]; } ol = (v[0] + v[2] - v[4] + v[6]) * .5f; orr = (v[1] - v[3] + v[5] + v[7]) * .5f;
    for (int s = 1; s < 8; s *= 2) for (int i = 0; i < 8; i++) if (!(i & s)) { const float a = v[i], b = v[i | s]; v[i] = (a + b) * .70710678f; v[i | s] = (a - b) * .70710678f; }
    for (int i = 0; i < 8; i++) { d[i][(size_t)at[i]] = v[i] + ((i & 1) ? r : l) * .5f; if (++at[i] >= (int)d[i].size()) at[i] = 0; } }
};

// What sings: up to 24 saws, each at a place in the chord. deg: 0 the root, 1 its third, 2 its fifth, 3 a semitone above the root, 4 the tritone
struct Throat {
  static constexpr int K = 24; struct V { int deg, oct; float cents, pan, amp; };
  int n = 0, deg[K] = {}, oct[K] = {}; float ph[K] = {}, inc[K] = {}, gl[K] = {}, gr[K] = {}, note[K] = {}, goal[K] = {}, cents[K] = {}, vp[K] = {}, vr[K] = {}, hold[K] = {}, base = 48, had = 0, depth = 0, glide = 1, sr = 44100; bool jitter = false; Rng rnd{77};
  void set(float rate, const std::vector<V> &v, float lowest, float vib, float glideS, bool jit) { sr = rate; n = std::min(K, (int)v.size()); base = lowest; had = 0; depth = vib; jitter = jit; glide = 1 - std::exp(-(float)CHUNK / (glideS * rate));
    for (int i = 0; i < n; i++) { const V &q = v[(size_t)i]; deg[i] = q.deg; oct[i] = q.oct; cents[i] = q.cents; const float p = (q.pan + 1) * PI / 4; gl[i] = std::cos(p) * q.amp; gr[i] = std::sin(p) * q.amp; ph[i] = std::fmod((float)i * .381966f, 1.f); vp[i] = std::fmod((float)i * .27f, 1.f); vr[i] = jit ? 9 + 8 * std::fmod((float)i * .618f, 1.f) : 4.4f + 1.8f * std::fmod((float)i * .618f, 1.f); } }
  void chord(const Sung &c, bool now) {               // the root goes to the nearest place that has its name, and stays within an octave and a bit
    float r = base + (float)(((c.root - (int)base) % 12 + 12) % 12); if (!now) { if (r - had > 6 && r - 12 >= base - 3) r -= 12; else if (had - r > 6 && r + 12 <= base + 14) r += 12; } had = r; const int s[5] = {0, c.third ? c.third : 7, 7, 1, 6};
    for (int i = 0; i < n; i++) { goal[i] = r + (float)(s[deg[i]] + 12 * oct[i]); if (now) note[i] = goal[i]; } }
  void control() { for (int i = 0; i < n; i++) { note[i] += (goal[i] - note[i]) * glide; vp[i] += vr[i] * CHUNK / sr; if (vp[i] >= 1) { vp[i] -= 1; hold[i] = rnd.bi(); } const float v = jitter ? hold[i] : std::sin(vp[i] * TAU); inc[i] = std::min(.45f, midiToHz(note[i] + (cents[i] + depth * v) * .01f) / sr); } }
  inline void tick(float &l, float &r) { float a = 0, b = 0; for (int i = 0; i < n; i++) { float p = ph[i] + inc[i]; p -= p >= 1 ? 1.f : 0.f; ph[i] = p; const float d = inc[i], u = p / d, w = (p - 1) / d, e = p < d ? u + u - u * u - 1 : p > 1 - d ? w * w + w + w + 1 : 0.f, s = 2 * p - 1 - e; a += s * gl[i]; b += s * gr[i]; } l = a; r = b; }
};

// How loud something is where it is anything at all: the mean of its loud pieces. all: how loud every one of them is
inline float loudOf(const float *l, const float *r, int n, int piece, std::vector<float> *all = nullptr) { std::vector<float> e; for (int i = 0; i < n; i += piece) { const int m = std::min(piece, n - i); double s = 0; for (int k = i; k < i + m; k++) s += (double)l[k] * l[k] + (double)r[k] * r[k]; e.push_back((float)(s / (2 * m))); } float top = 0; for (float v : e) top = std::max(top, v); double s = 0; int c = 0; for (float v : e) if (v > top * 1e-3f) { s += v; c++; } if (all) *all = e; return c ? (float)std::sqrt(s / c) : 0; }

struct Possessor {                                    // what each of them is made of
  std::vector<Throat::V> v; float base = 48, vib = 0, glide = .03f, move = 0, rel = .016f, air = 0, dry = 0, down = 12, wet = 0, t60 = 2.4f, growl = 0, rasp = 25, drive = 0; bool jit = false, back = false;          // move: bands its mouth is larger by (a larger one sounds lower). air: how much of it is breath. dry: the voice itself, taken down by so many semitones. growl, rasp: how rough, how often a second. back: its room comes before the word
};
inline Possessor possessor(int kind) {
  Possessor p; switch (kind) {
    case PV_DEMON: p.v = {{0, 0, -9, -.35f, 1}, {0, 0, 11, .35f, 1}, {0, -1, 4, 0, 1}, {2, 0, -13, .6f, .5f}, {4, 1, 7, -.6f, .26f}, {1, 1, 15, .2f, .30f}}; p.base = 36; p.glide = .06f; p.move = 2.2f; p.rel = .022f; p.air = .10f; p.dry = .55f; p.down = 9; p.growl = .55f; p.rasp = 27; p.drive = 1.6f; p.wet = .10f; p.t60 = 1.6f; break;
    case PV_ROBOT: p.v = {{0, 0, -3, -.5f, 1}, {0, 0, 3, .5f, 1}, {2, 0, 0, 0, .55f}, {0, 1, 2, .3f, .5f}, {1, 1, -2, -.3f, .42f}}; p.base = 45; p.glide = .012f; p.rel = .010f; break;
    case PV_CHOIR: { static const int D[6] = {0, 2, 0, 1, 2, 0}, O[6] = {-1, -1, 0, 0, 0, 1}; static const float A[6] = {.7f, .6f, 1, .9f, .8f, .55f}; for (int q = 0; q < 6; q++) for (int k = 0; k < 4; k++) p.v.push_back({D[q], O[q], ((float)k - 1.5f) * 9 + (float)q * 1.3f, std::sin((float)q * 2.1f + (float)k * 1.7f) * .9f, A[q]}); p.base = 52; p.vib = 11; p.glide = .09f; p.rel = .085f; p.air = .06f; p.wet = .34f; p.t60 = 3.2f; break; }
    case PV_GHOST: p.v = {{0, 2, 0, -.4f, 1}, {2, 2, 6, .4f, .8f}, {1, 3, -5, 0, .45f}}; p.base = 48; p.vib = 26; p.glide = .12f; p.move = -.8f; p.rel = .05f; p.air = .72f; p.wet = .55f; p.t60 = 3.6f; p.back = true; break;
    case PV_SWARM: { static const int D[7] = {0, 3, 4, 0, 2, 3, 0}; for (int q = 0; q < 14; q++) p.v.push_back({D[q % 7], q % 3 == 2 ? 1 : 0, ((float)q - 6.5f) * 6, std::sin((float)q * 2.4f), .6f + .4f * std::cos((float)q * 1.3f)}); p.base = 50; p.vib = 70; p.glide = .02f; p.move = -1.4f; p.rel = .012f; p.air = .16f; p.growl = .35f; p.rasp = 19; p.jit = true; break; }
    default: break; } return p; }

// l, r: in and out. chords: in order; none at all is a C with a small third. going: asked now and then, with how far it is; saying no stops it, and then l and r are as they were
inline bool possess(std::vector<float> &l, std::vector<float> &r, double rate, int kind, std::vector<Sung> chords, const std::function<bool(double)> &going = nullptr) {
  constexpr int B = Bank32::B, hop = CHUNK; const int n = (int)std::min(l.size(), r.size()); const float sr = (float)rate; if (n < 1 || kind < 0 || kind >= NPV) return true; if (chords.empty()) chords.push_back({});
  // What lies under 110 Hz is felt, not said. Where that is a good part of it (a bass, drums, a whole song), it stays the way it was, and only what is above it is possessed
  // (the filter goes over it forwards and then backwards, so nothing of it is late, and what is under and what is above are the whole again)
  auto under = [&](const std::vector<float> &x) { std::vector<float> o((size_t)n); Biquad q; q.set(BQ_LP, 110, rate); for (int i = 0; i < n; i++) o[(size_t)i] = q.tick(x[(size_t)i]); q.clear(); for (int i = n - 1; i >= 0; i--) o[(size_t)i] = q.tick(o[(size_t)i]); return o; }; const std::vector<float> lowL = under(l), lowR = under(r);
  double all = 0, deep = 0; for (size_t i = 0; i < (size_t)n; i++) { deep += (double)lowL[i] * lowL[i] + (double)lowR[i] * lowR[i]; all += (double)l[i] * l[i] + (double)r[i] * r[i]; } const bool heavy = deep > all * .12; auto above = [&](std::vector<float> &x) { const std::vector<float> u = under(x); for (size_t i = 0; i < (size_t)n; i++) x[i] -= u[i]; };
  auto heard = [&](std::vector<float> &x, std::vector<float> &y) { Sample s; s.sr = rate; s.l.swap(x); s.r.swap(y); const float v = loudness(s); x.swap(s.l); y.swap(s.r); return v; };          // how loud it is to an ear
  float was, lufs; { std::vector<float> x(l.begin(), l.begin() + n), y(r.begin(), r.begin() + n); if (heavy) { above(x); above(y); } was = loudOf(x.data(), y.data(), n, (int)(rate * .05)); lufs = heard(x, y); } if (was < 1e-6f) return true;
  const int H = n / hop + 2; std::vector<float> gate((size_t)H), mono((size_t)n), ol((size_t)n), orr((size_t)n); for (int i = 0; i < n; i++) mono[(size_t)i] = .5f * (l[(size_t)i] + r[(size_t)i]);
  { double m = 0, a = 0, b = 0; for (size_t i = 0; i < (size_t)n; i++) { m += (double)mono[i] * mono[i]; a += (double)l[i] * l[i]; b += (double)r[i] * r[i]; } if (m < .03 * std::max(a, b)) mono = a >= b ? std::vector<float>(l.begin(), l.begin() + n) : std::vector<float>(r.begin(), r.begin() + n); }          // a voice whose sides are each other's opposite is nothing at all when they are added: then one of them is listened to
  { // which moments are anything: what is left over between the words is not to be sung
    std::vector<float> e; const int bl = (int)(rate * .01); loudOf(l.data(), r.data(), n, bl, &e); std::vector<float> o = e; const size_t k = std::min(o.size() - 1, o.size() * 95 / 100); std::nth_element(o.begin(), o.begin() + (long)k, o.end()); const float loud = std::max(o[k], was * was * .25f); float g = 0;
    for (int h = 0; h < H; h++) { const size_t b = std::min(e.size() - 1, (size_t)((long long)h * hop / bl)), a = std::min(e.size() - 1, b + 2); const float d = 10 * std::log10(std::max({e[b], e[a], 1e-12f}) / loud), want = clampv((d + 46) / 9, 0.f, 1.f); g += (want - g) * (want > g ? .35f : .012f); gate[(size_t)h] = g < 1e-4f ? 0 : g; } }
  auto chordAt = [&](int i) { const double t = i / rate; size_t c = 0, a = 0, b = chords.size(); while (a < b) { const size_t m = (a + b) / 2; if (chords[m].at <= t + 1e-9) { c = m; a = m + 1; } else b = m; } return c; };
  const Possessor p = possessor(kind);
  if (kind == PV_RADIO) {                             // nobody sings: a small speaker in a wall, somewhere far away
    Biquad hp1, hp2, mid, lp1, lp2; hp1.set(BQ_HP, 420, rate, .8); hp2.set(BQ_HP, 420, rate, .7); mid.set(BQ_BELL, 1700, rate, 1.1, 9); lp1.set(BQ_LP, 2700, rate, .8); lp2.set(BQ_LP, 2900, rate, .7); Rng no{41}; float ph = 0, hum = 0, sag = 1, drop = 1; const float push = .25f / was; const int D = (int)(rate * .003); int until = 0;
    auto x = [&](int k) { return k >= 0 && k < n ? mono[(size_t)k] : 0.f; };
    for (int i = 0; i < n; i++) {
      if (!(i & 16383) && going && !going((double)i / n)) return false; if (i >= until) { until = i + (int)(rate * (.12 + .5 * no.uni())); drop = no.uni() > .86f ? .22f : 1; } sag += (drop - sag) * .002f; ph += .7f / sr; ph -= ph >= 1 ? 1.f : 0.f; hum += 100.f / sr; hum -= hum >= 1 ? 1.f : 0.f;
      const float w = (float)D * (.5f + .5f * std::sin(ph * TAU)); const int k = (int)w; const float u = w - (float)k, m = (x(i - k) + (x(i - k - 1) - x(i - k)) * u) * push; float y = tanhq(m * 5 + .15f) - tanhq(.15f); y = hp2.tick(hp1.tick(y * sag + no.bi() * .03f + .02f * std::sin(hum * TAU))); y = lp2.tick(lp1.tick(tanhq(mid.tick(y) * 1.6f))); ol[(size_t)i] = orr[(size_t)i] = y * gate[(size_t)(i / hop)]; } }
  else {
    Bank32 in, cl, cr, nl, nr; for (Bank32 *q : {&in, &cl, &cr, &nl, &nr}) q->set(sr); Throat th; th.set(sr, p.v, p.base, p.vib, p.glide, p.jit); size_t ch = chordAt(0); th.chord(chords[ch], true); th.control(); Rng ra{12345}, rb{54321}, rc{999};
    alignas(16) float e[B] = {}, up[B], dn[B], y[B], a[B], b[B], c[B], d[B], ls[B] = {}, ln[B] = {}, gs[B] = {}, gn[B] = {}, ts[B] = {}, tn[B] = {}, sign[B]; bool high[B]; for (int k = 0; k < B; k++) { const float f = Bank32::hz(k); up[k] = 1 - std::exp(-1 / (clampv(.6f / f, .0012f, .006f) * sr)); dn[k] = 1 - std::exp(-1 / (std::max(p.rel, 1.6f / f) * sr)); sign[k] = k & 1 ? -1.f : 1.f; high[k] = f > 2200; }
    // the voice itself, taken down: two readers a little way behind it, each going slower than it was said, one of them silent whenever it jumps
    const float slow = 1 - std::exp(-1 / (.14f * sr)), ease = 1 - std::exp(-1 / (.0016f * sr)), W = std::floor(sr * .052f), fall = 1 - std::exp2(-p.down / 12); float un = 0, gp = 0, gq = 1, wander = 0, d0 = 0;
    for (int i = -(int)(rate * .4) / hop * hop; i < n; i++) {          // a little earlier, so that it is already singing when the first word comes
      const float g = i >= 0 ? gate[(size_t)(i / hop)] : 0; if (!(i & (hop - 1))) { if (i >= 0) { if (!(i & 16383) && going && !going((double)i / n)) return false; if (const size_t q = chordAt(i); q != ch) { ch = q; th.chord(chords[q], false); } } th.control(); wander += (rc.bi() - wander) * .02f; }
      const float x = i >= 0 ? mono[(size_t)i] : 0; in.tick(x, y); for (int k = 0; k < B; k++) { const float q = std::fabs(y[k]); e[k] += (q - e[k]) * (q > e[k] ? up[k] : dn[k]); }
      if (!(i & (hop - 1))) {                         // thirty-two times less often: how far up each band is to go. A hiss is said with breath, a vowel is sung
        float hi = 0, lo = 1e-7f, m1 = 0, m2 = 0; for (int k = 0; k < B; k++) { (Bank32::hz(k) > 3300 ? hi : lo) += e[k]; m1 += ls[k]; m2 += ln[k]; } m1 = .22f * m1 / B + 1e-6f; m2 = .22f * m2 / B + 1e-6f; const float u = clampv((hi / (hi + lo) - .30f) / .28f, 0.f, 1.f); un += (u * u * (3 - 2 * u) - un) * .30f;
        for (int k = 0; k < B; k++) { const float f = (float)k + p.move, w = clampv(f, 0.f, (float)(B - 1)); const int j = std::min(B - 2, (int)w); const float own = (e[j] + (e[j + 1] - e[j]) * (w - (float)j)) * (f > B - 1 ? std::max(0.f, 1 - (f - (B - 1)) * .5f) : 1) * g * sign[k], share = std::min(1.f, p.air + (high[k] ? un * .9f : 0)); ts[k] = own * (1 - share) / std::max(ls[k], m1); tn[k] = own * share / std::max(ln[k], m2); } }
      float sL, sR; th.tick(sL, sR); if (p.growl > 0) { gp += p.rasp * (1 + 2.5f * wander) / sr; gp -= gp >= 1 ? 1.f : 0.f; gq = 1 - p.growl * (gp < .5f ? gp * 2 : 2 - gp * 2); sL *= gq; sR *= gq; } cl.tick(sL * .16f, a); cr.tick(sR * .16f, b); nl.tick(ra.bi() * .4f, c); nr.tick(rb.bi() * .4f, d);
      float L = 0, R = 0; for (int k = 0; k < B; k++) { ls[k] += ((std::fabs(a[k]) + std::fabs(b[k])) * .5f - ls[k]) * slow; ln[k] += ((std::fabs(c[k]) + std::fabs(d[k])) * .5f - ln[k]) * slow; gs[k] += (ts[k] - gs[k]) * ease; gn[k] += (tn[k] - gn[k]) * ease; L += a[k] * gs[k] + c[k] * gn[k]; R += b[k] * gs[k] + d[k] * gn[k]; } if (i < 0) continue;
      if (p.dry > 0) { d0 += fall; if (d0 >= W) d0 -= W; float s = 0; for (int q = 0; q < 2; q++) { float z = d0 + (float)q * W * .5f; z -= z >= W ? W : 0; const float win = std::sin(PI * z / W); const int k = (int)z; const float t = z - (float)k; if (i - k - 1 >= 0) s += (mono[(size_t)(i - k)] + (mono[(size_t)(i - k - 1)] - mono[(size_t)(i - k)]) * t) * win * win; } s *= p.dry * g * (.55f + .45f * gq); L += s; R += s; }
      if (p.drive > 0) { const float q = p.drive / was * .35f; L = tanhq(L * q) / q; R = tanhq(R * q) / q; } ol[(size_t)i] = L; orr[(size_t)i] = R; } }
  if (p.wet > 0) {                                    // its room; for a ghost, the room comes first and the word after it
    Crypt q; q.set(rate, p.t60, .30f); std::vector<float> wl((size_t)n), wr((size_t)n); Biquad h1, h2; h1.set(BQ_HP, 180, rate); h2.set(BQ_HP, 180, rate); for (int i = 0; i < n; i++) { const size_t j = (size_t)(p.back ? n - 1 - i : i); float a, b; q.tick(h1.tick(ol[j]), h2.tick(orr[j]), a, b); wl[j] = a; wr[j] = b; } const float a = loudOf(ol.data(), orr.data(), n, (int)(rate * .05)), b = loudOf(wl.data(), wr.data(), n, (int)(rate * .05)), k = p.wet * a / std::max(b, 1e-6f); for (int i = 0; i < n; i++) { ol[(size_t)i] += wl[(size_t)i] * k; orr[(size_t)i] += wr[(size_t)i] * k; } }
  // as loud as it was, and never louder than a file may be
  if (heavy) { above(ol); above(orr); } DcBlock da, db; da.init(sr); db.init(sr); for (int i = 0; i < n; i++) { ol[(size_t)i] = da.tick(ol[(size_t)i]); orr[(size_t)i] = db.tick(orr[(size_t)i]); } const float now = heard(ol, orr), k = clampv(lufs > -69 && now > -69 ? std::pow(10.f, (lufs - now) / 20) : was / std::max(loudOf(ol.data(), orr.data(), n, (int)(rate * .05)), 1e-6f), .02f, 50.f); Limiter lim; lim.init(sr); const int late = lim.W - 1;
  for (int i = 0; i < n + late; i++) { float a = i < n ? ol[(size_t)i] * k + (heavy ? lowL[(size_t)i] : 0) : 0, b = i < n ? orr[(size_t)i] * k + (heavy ? lowR[(size_t)i] : 0) : 0; lim.tick(a, b); if (i >= late) { ol[(size_t)(i - late)] = a; orr[(size_t)(i - late)] = b; } }
  l.swap(ol); r.swap(orr); return true; }
}  // namespace ch
