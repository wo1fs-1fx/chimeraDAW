// Three more filters for LEVIATHAN: Vowel, Phaser and Ladder. filters2.h reads this file in its middle, where f2, within, keep and place are known, and its Filter plays them like all the others.
//
// The law is the same as over there: at every control point eight numbers say where the knobs stand by the end of the stretch, and every one of them goes there in a straight line, sample by sample. Whatever goes round in a
// circle is solved for the very sample and not taken from the last one, so nothing goes out of tune and nothing runs away, however quickly a knob is thrown about. Only how much a loud sound bends is read off the last sample.
// None of them sings by itself, not even with Resonance full: what does so has a phase that nobody can know who begins to listen in the middle of a note, and here a note is the same wherever one comes into it.
#pragma once

namespace ch::levi {

struct Eight { float n[8] = {0, 0, 0, 0, 0, 0, 0, 0}; };              // what the knobs of one of these filters mean: four pitches first, then what else there is
constexpr int THREE = 24;                                              // so many numbers one of them remembers

// The eight on their way through a stretch, four and four
struct Eightway {
  four::f4 a, b, da, db; Eightway(const Eight &from, const Eight &to) : a(four::load4(from.n)), b(four::load4(from.n + 4)), da(four::load4(to.n) - a), db(four::load4(to.n + 4) - b) {}
};

// ---------------------------------------------------------------- Vowel
// A mouth: three bands side by side where the three loudest pitches of a voice lie, and a fourth that stands still at 3.5 kHz, like the one that is the same in all vowels. Mouth goes from oo through aw, uh, ah and eh to ee,
// a sixth of the way each, in octaves; Cutoff moves all four, and at 1 kHz they are a man's. At 600 Hz and under it is a throat no man has.
// Between two bands of the same sign lies a hole, 12 to 40 dB deep, and it goes with the vowel. That is why they are all added and none is turned round: turned round the holes fill up, and the words are half as clear.
// The narrower the bands, the less of a sound goes through them. Measured with rich waves of low notes it is 6.6 dB less with Resonance at 0 and 15.5 with it full, the same for all six vowels to 1 dB; so much is given back
struct Vowel {
  static constexpr double MOUTH[6][3] = {{300, 870, 2240}, {570, 840, 2410}, {640, 1190, 2390}, {730, 1090, 2440}, {530, 1840, 2480}, {270, 2290, 3010}}, HIGH = 3500;          // oo aw uh ah eh ee
  static double at(double mouth, int band) { if (band > 2) return HIGH; const double u = 5 * within(mouth, 0, 1); const int i = std::min(4, (int)u); return MOUTH[i][band] * std::pow(MOUTH[i + 1][band] / MOUTH[i][band], u - i); }          // in Hz, for a Cutoff of 1 kHz
  static double wide(double reso) { return .5 * std::exp(-1.94591015 * within(reso, 0, 1)); }          // 1 / Q: Q goes from 2 to 14
  static Eight reckon(double hz, double reso, double mouth, double R) { Eight o; for (int i = 0; i < 4; i++) o.n[i] = TwoPole::place(at(mouth, i) * hz * .001, R); o.n[4] = (float)wide(reso); o.n[5] = (float)std::pow(10., (6.6 + 8.9 * within(reso, 0, 1)) / 20); return o; }
  __attribute__((noinline)) static void run(float *z, float *l, float *r, int n, const Eight &from, const Eight &to) {          // z: of the left and of the right what the four bands remember, and where they were one sample ago
#pragma clang fp reassociate(off)
    using namespace four; const Eightway w(from, to); const float un = 1.f / (float)n; constexpr f4 loud = {1, .8f, .5f, .3f}; f4 m[6]; std::memcpy(m, z, sizeof m);
    const auto side = [&](f4 *s, f4 G, f4 K, float x) { const f4 q = s[2] * s[2], one = 1.f + q, h = one / (one * (1.f + G * (G + K)) + .15f * G * q), v1 = h * (s[0] + G * (x - s[1])), v2 = s[1] + G * v1, y = loud * (K + .15f * q / one) * v1; s[0] = 2.f * v1 - s[0]; s[1] = 2.f * v2 - s[1]; s[2] = v1; return (y[0] + y[1]) + (y[2] + y[3]); };          // the band of TwoPole, four times, softened as over there
    for (int i = 0; i < n; i++) { const float u = (float)(i + 1) * un; const f4 G = w.a + w.da * u, B = w.b + w.db * u, K = (f4)B[0]; l[i] = side(m, G, K, l[i]) * B[1]; if (r) r[i] = side(m + 3, G, K, r[i]) * B[1]; }
    for (int i = 0; i < 6; i += 3) { const f4 most = __builtin_elementwise_max(__builtin_elementwise_max(__builtin_elementwise_abs(m[i]), __builtin_elementwise_abs(m[i + 1])), __builtin_elementwise_abs(m[i + 2])); for (int j = 0; j < 3; j++) m[i + j] = ((most > 1e-36f) & (__builtin_elementwise_abs(m[i + j]) < 1e6f)) ? m[i + j] : (f4)0.f; } std::memcpy(z, m, sizeof m); }          // keep(), band by band
};

// ---------------------------------------------------------------- Phaser
// Eight stages, each of which turns a tone the more the higher it is and leaves it as loud as it was. Half of what comes out of them and half of what goes in: where the turn is a half, there is nothing left, at four places. In
// between, what comes round again (Resonance, up to .9 of it) makes three peaks. The stages go in pairs, and Apart pulls the pairs from one place, Cutoff, to three octaves.
// Far under the lowest hole and far over the highest a tone comes round as it was. Left alone, the lows of a bass would be 20 dB louder with Resonance full, and so would the hiss: so what goes round loses what lies three
// octaves outside the stages. The louder it sings, the less comes round, as in the filters of two poles
struct Phaser {
  static constexpr double BACK = .9; static double pair(double hz, double apart, int j) { return hz * std::exp2(3 * within(apart, 0, 1) * (j / 3. - .5)); }
  static Eight reckon(double hz, double reso, double apart, double R) {          // n: how much of a tone goes straight through a stage, for the four pairs; how much comes round; the two that keep the lows and the highs out of it; how loud all of it is
    Eight o; for (int j = 0; j < 4; j++) { const double g = TwoPole::place(pair(hz, apart, j), R); o.n[j] = (float)((g - 1) / (g + 1)); } const double lo = TwoPole::place(pair(hz, apart, 0) / 8, R), hi = TwoPole::place(pair(hz, apart, 3) * 8, R); reso = within(reso, 0, 1);
    o.n[4] = (float)(BACK * reso); o.n[5] = (float)(lo / (1 + lo)); o.n[6] = (float)(hi / (1 + hi)); o.n[7] = (float)std::sqrt(.5 * (1 - .78 * reso)); return o; }          // by itself, over all pitches, it would be 1 / √(1 - .9 · Resonance) louder; with a bass going through it is a little less
  __attribute__((noinline)) static void run(float *z, float *l, float *r, int n, const Eight &from, const Eight &to) {          // z: what the eight stages remember, left and right side by side, the two in the way round, and what came round last
#pragma clang fp reassociate(off)
    using namespace four; const Eightway w(from, to); const float un = 1.f / (float)n; f2 s[11]; std::memcpy(s, z, sizeof s);
    for (int i = 0; i < n; i++) {
      const float u = (float)(i + 1) * un; const f4 C = w.a + w.da * u, B = w.b + w.db * u, D = C * C; const f2 x = {l[i], r ? r[i] : 0.f}; f2 e[4], far[5], put[4]; float times[5]; times[0] = 1; far[0] = (f2)0.f;
      for (int j = 0; j < 4; j++) { const float rest = 1 - C[j]; e[j] = rest * s[2 * j]; put[j] = C[j] * e[j] + rest * s[2 * j + 1]; }          // a stage: y = c x + (1 - c) s, and s becomes x + y - s
      for (int j = 0; j < 4; j++) { times[j + 1] = D[j] * times[j]; far[j + 1] = D[j] * far[j] + put[j]; }          // so whatever goes in, behind the pairs there is times · in + far
      const f2 q = s[10] * s[10], back = B[0] * (1.f - (.15f / .9f) * q / (1.f + q)); const float low = 1 - B[1], p = B[2] * low; const f2 left = (1 - B[2]) * s[9] - B[2] * low * s[8], in = (x + back * (left + p * far[4])) / (1.f - back * (p * times[4]));          // and the way round is solved at once
      for (int j = 0; j < 4; j++) { const f2 a = times[j] * in + far[j], b = C[j] * a + e[j], c = times[j + 1] * in + far[j + 1]; s[2 * j] = a + b - s[2 * j]; s[2 * j + 1] = b + c - s[2 * j + 1]; }
      const f2 out = times[4] * in + far[4], v = (out - s[8]) * B[1], high = out - s[8] - v, t = (high - s[9]) * B[2], round = s[9] + t; s[8] += 2.f * v; s[9] += 2.f * t; s[10] = round; const f2 y = (in + out) * B[3]; l[i] = y.x; if (r) r[i] = y.y; }
    keep(s[0], s[1], s[2], s[3], s[4], s[5], s[6], s[7], s[8], s[9], s[10]); std::memcpy(z, s, sizeof s); }
};

// ---------------------------------------------------------------- Ladder
// Four stages of one pole, one behind the other, and what comes out goes back into the first, turned round. In front of every stage the sound is bent a little, so the louder it is, the rounder and the grittier, and the less it
// rings. It falls 24 dB an octave. What goes round takes the bass away; Bass says how much of that is given back: nothing at 0, half of it at a half, where all of it stays as loud as it was whatever Resonance says, and
// all of it at 1. Resonance has as high a peak as that of a Low 12, up to .8; the last fifth goes on to where it almost sings
struct Ladder {
  static constexpr double MOST = 3.9; static double round(double reso) { return MOST * within(reso, 0, 1); }          // how much goes round. From 4 on it would sing by itself
  static Eight reckon(double hz, double reso, double bass, double R) { Eight o; o.n[0] = TwoPole::place(hz, R); o.n[1] = (float)round(reso); o.n[2] = (float)(1 + round(reso) * within(bass, 0, 1)); return o; }
  static void bend(four::f4 v, four::f4 &over, four::f4 &under) {      // tanh v / v as a fraction, as in drive2.h: 1 for a quiet sound, 1 / v for a loud one
#pragma clang fp reassociate(off) contract(off)
    using namespace four; static constexpr float P[] = {.999999992f, .134321109f, .00355667185f, 2.16370263e-5f, 1.48401884e-8f}, Q[] = {1.f, .467654367f, .026108244f, .000338641702f, 8.37045848e-7f};
    const f4 x = between4(v, -8.2f, 8.2f), q = x * x; const f4 z = q * q; const auto sum = [&](const float (&c)[5]) { return mad(mad((f4)c[4], z, mad((f4)c[3], q, (f4)c[2])), z, mad((f4)c[1], q, (f4)c[0])); }; over = sum(P); under = sum(Q) * __builtin_elementwise_max((f4)1.f, __builtin_elementwise_abs(v) * (1 / 8.2f)); }          // in pairs: the next sample waits for it
  __attribute__((noinline)) static void run(float *z, float *l, float *r, int n, const Eight &from, const Eight &to) {          // z: what the four stages remember, and where all five places between them stood one sample ago, left and right side by side
#pragma clang fp reassociate(off)
    using namespace four; const Eightway w(from, to); const float un = 1.f / (float)n; f2 s[4], y[5]; std::memcpy(s, z, sizeof s); std::memcpy(y, z + 8, sizeof y);
    for (int i = 0; i < n; i++) {
      const f4 A = w.a + w.da * ((float)(i + 1) * un); const float G = A[0], K = A[1]; const f2 in = (f2){l[i], r ? r[i] : 0.f} * A[2];
      f4 o0, u0, o2, u2, o4, u4; bend((f4){y[0].x, y[0].y, y[1].x, y[1].y}, o0, u0); bend((f4){y[2].x, y[2].y, y[3].x, y[3].y}, o2, u2); bend((f4){y[4].x, y[4].y, 0, 0}, o4, u4); const f4 t0 = o0 / u0, t2 = o2 / u2, d1 = __builtin_shufflevector(u0, u2, 2, 3, 4, 5), d3 = __builtin_shufflevector(u2, u4, 2, 3, 4, 5), h1 = d1 / (d1 + G * __builtin_shufflevector(o0, o2, 2, 3, 4, 5)), h3 = d3 / (d3 + G * __builtin_shufflevector(o2, o4, 2, 3, 4, 5));          // 1 / (1 + G t) with one division instead of two behind each other
      const f2 a1 = h1.lo, a2 = h1.hi, a3 = h3.lo, a4 = h3.hi, b1 = a1 * (G * t0.lo), b2 = a2 * (G * t0.hi), b3 = a3 * (G * t2.lo), b4 = a4 * (G * t2.hi), c1 = a1 * s[0], c2 = a2 * s[1], c3 = a3 * s[2], c4 = a4 * s[3];
      const f2 b12 = b1 * b2, b34 = b3 * b4, S2 = c2 + b2 * c1, S3 = c3 + b3 * S2, S4 = (c4 + b4 * c3) + b34 * S2, all = b12 * b34, out = (all * in + S4) / (1.f + K * all); y[0] = in - K * out; y[1] = c1 + b1 * y[0]; y[2] = S2 + b12 * y[0]; y[3] = S3 + (b12 * b3) * y[0]; y[4] = out;          // stage by stage it would be y[2] = c2 + b2 * y[1] and so on: this way they come side by side
      for (int j = 0; j < 4; j++) s[j] = 2.f * y[j + 1] - s[j]; l[i] = y[4].x; if (r) r[i] = y[4].y; }
    keep(s[0], s[1], s[2], s[3], y[0], y[1], y[2], y[3], y[4]); std::memcpy(z, s, sizeof s); std::memcpy(z + 8, y, sizeof y); }
};

// ---------------------------------------------------------------- how long they ring
// Until a hundredth is left, in seconds: how early a voice has to begin that is taken up in the middle of a note (Levi::rings)
inline double ringOf(int kind, double hz, double reso, double shape) {
  if (kind == FT_VOWEL) return 1.466 / (Vowel::at(shape, 0) * hz * .001 * Vowel::wide(reso)); if (kind == FT_LADDER) return .733 / (hz * (1 - std::sqrt(std::sqrt(Ladder::round(reso) / 4)))); return 4.6 / -std::log(Phaser::BACK * within(reso, .01, 1)) * (1.5 + .45 * within(shape, 0, 1)) / hz; }          // the last by measuring, to a third
}
