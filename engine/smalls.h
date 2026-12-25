// The four small effects behind LEVIATHAN's voices: Bite, Squeeze, Chorus and Room, always in this order. There is one of each for the whole instrument, at the rate of the app; the sub goes past all of them.
//
// They are told where their knobs stand at the end of a run (`Small`), and go there from where they stood at the end of the last one. A run is 1 to 32 frames inside a chunk of 32, and `at` says where in it: the level Squeeze goes by and the tap of Chorus have their points at every eighth frame of
// a chunk, like everything else in the instrument. So it makes no difference how a buffer is cut.
//
// What is off or at 0 is a wire, to the bit, and costs nothing. When one of them comes on while something sounds, it first listens for a moment, for its filters begin empty, and then comes in over 5 ms; it leaves the same way. In the first run after `Smalls()` nothing has sounded yet, and everything
// stands at once where it should.
//
// All structs here are plain numbers. The lines of Chorus and Room are handed in with every run and belong to whoever calls: needs() says how many floats. A twin copies the struct and calls `like`.
#pragma once
#include <type_traits>
#include "curves.h"
#include "filters2.h"
#include "levi.seam.h"

namespace ch::levi {

// Where all their knobs stand, as what the sound is made with. `mix`, `squeeze`, `chorus` and `room` say how much there is of each: at 0 it is off
struct Small {
  float mix = 0, gain = 12, tone = 0, most = 42; int kind = D_HARD;             // Bite: how much of it, how hard in dB, whether the highs (up to 1) or the lows (down to -1) are driven, and what `gain` may be at most: mostDrive(kind, bright)
  float squeeze = 0, low = 0, high = 0, evened = 0; int speed = 1;              // Squeeze: how much, its lows and highs in dB, what Evened By adds behind it, in dB; 0 fast, 1 middle, 2 slow
  float chorus = 0, depth = .5f, from = 250; double beats = 2;                  // Chorus: how much, how far it wanders, what lies above so many Hz, and how many beats one turn takes
  float room = 0, size = .3f, length = .5f, dull = .5f, stays = 1;              // Room: how much, 0 to 1 how large, so many seconds long, 0 to 1 how dark. stays: 1, or envelope 1 of the newest note if it shuts with the note
  // out of the shared values of the voice, each the way of its knob. most: see above; envelope: how high envelope 1 of the newest note stands
  static Small of(const float *is, float most, float envelope) {
    const auto v = [&](int id) { return real(id, is[id]); }; const auto on = [&](int sw) { return (float)within(is[sw], 0, 1); }; Small s; s.kind = std::clamp((int)is[X2_KIND], 0, 3); s.mix = v(X2_MIX) * on(X2_ON); s.gain = v(X2_GAIN); s.tone = v(X2_TONE); s.most = most;
    s.squeeze = v(SQUEEZE) * on(X3_ON); s.low = v(X3_LOW); s.high = v(X3_HIGH); s.evened = v(O_GAIN); s.speed = std::clamp((int)is[X3_SPEED], 0, 2); s.chorus = v(CHORUS) * on(X4_ON); s.depth = v(X4_DEPTH); s.from = v(X4_FROM); s.beats = BEATS[std::clamp((int)is[X4_SPEED], 0, 14)];
    s.room = v(ROOM) * on(X5_ON); s.size = v(X5_SIZE); s.length = v(X5_LENGTH); s.dull = v(X5_DULL); s.stays = 1 - on(X5_SHUT) * (1 - (float)within(envelope, 0, 1)); return s; }
};
static_assert(int(D_SOFT) == 0 && int(D_HARD) == 1 && int(D_FOLD) == 2 && int(D_LOPSIDED) == 3);

// A number on its way to another one, by no more than `most`. What is no number changes nothing
inline float nearer(float at, float to, float most) { const float d = to - at; return std::fabs(d) <= most ? to : !(std::fabs(d) < 1e30f) ? at : d > 0 ? at + most : at - most; }

// The door between the straight way and the one through an effect that turns phases: Bite has a half-band, Squeeze splits the sound. First so many frames go by unheard, then it opens in 5 ms. Until it is shut again the effect goes on
struct Door {
  bool awake = false; int wait = 0; float open = 0;
  void begin(bool first, int frames) { awake = true; wait = first ? 0 : frames; open = first ? 1.f : 0.f; }
  // x: what came in and what goes out; y: what the effect has made of it
  void mix(bool wanted, float *l, float *r, const float *yl, const float *yr, int n, double sr) {
#pragma clang fp reassociate(off)
    const float o = open; if (wait > 0) { wait -= n; if (!wanted) awake = false; return; } open = nearer(o, wanted ? 1.f : 0.f, (float)(n / (.005 * sr))); const float d = open - o, un = 1.f / (float)n; if (o == 1 && d == 0) { std::memcpy(l, yl, sizeof(float) * (size_t)n); std::memcpy(r, yr, sizeof(float) * (size_t)n); return; }
    for (int i = 0; i < n; i++) { const float u = o + d * ((float)(i + 1) * un); l[i] += u * (yl[i] - l[i]); r[i] += u * (yr[i] - r[i]); } if (open <= 0) awake = false; }
};

// ---------------------------------------------------------------- Bite
// A drive with a tilt round 700 Hz before it that is taken back behind it. So Tone changes what is driven and not what is heard: to the right the highs bite and the lows stay clean, to the left the other way round. It runs at twice the rate, between two half-bands; from 88.2 kHz on the rate is high enough
struct Bite {
  // What lies over 700 Hz G times as loud, what lies under it 1 / G times. One with G and one with 1 / G behind it are a wire. At G = 1 it is left out
  struct Tilt { float z[2] = {0, 0}, g = 0, G = 1;
    void set(float g0, float to) { *this = {}; g = g0 * to; G = to; }
    __attribute__((noinline)) void run(float *l, float *r, int n, float g0, float to) {
#pragma clang fp reassociate(off)
      const float g1 = g0 * to; if (G == 1 && to == 1) { g = g1; z[0] = z[1] = 0; return; } f2 Z = {z[0], z[1]}; const float un = 1.f / (float)n, dg = g1 - g, dG = to - G, w = 1 / G - G, dw = 1 / to - to - w;
      for (int i = 0; i < n; i++) { const float u = (float)(i + 1) * un, k = g + dg * u; const f2 x = {l[i], r[i]}, v = (x - Z) * (k / (1 + k)), low = v + Z, y = (G + dG * u) * x + (w + dw * u) * low; Z = low + v; l[i] = y.x; r[i] = y.y; }
      keep(Z); z[0] = Z.x; z[1] = Z.y; g = g1; G = to; } };
  Half up, down; Drive drive; Tilt before, behind; Door door; int kind = -1;
  static float tilt(float tone) { return std::pow(10.f, .6f * (float)within(tone, -1, 1)); }          // 12 dB at either end
  __attribute__((noinline)) void run(float *l, float *r, int n, const Small &k, bool first, double sr) {
    const bool wanted = k.mix > 0 && k.gain > 0; const double R = sr < 88000 ? 2 * sr : sr; const float dB = std::min(k.gain, k.most), G = tilt(k.tone), g0 = (float)std::tan(3.14159265358979324 * 700 / R);
    if (!door.awake) { if (!wanted) return; *this = Bite(); kind = k.kind; drive.set(kind, dB, k.mix); before.set(g0, G); behind.set(g0, 1 / G); door.begin(first, (int)(.003 * sr)); }
    float x[2][64], y[2][32]; const int M = R > sr ? 2 * n : n; if (R > sr) up.up(l, r, x[0], x[1], n); else { std::memcpy(x[0], l, sizeof(float) * (size_t)n); std::memcpy(x[1], r, sizeof(float) * (size_t)n); }
    before.run(x[0], x[1], M, g0, G); drive.run(kind, x[0], x[1], M, dB, k.mix, R); behind.run(x[0], x[1], M, g0, 1 / G); if (R > sr) down.down(x[0], x[1], y[0], y[1], n);
    door.mix(wanted && kind == k.kind, l, r, R > sr ? y[0] : x[0], R > sr ? y[1] : x[1], n, sr); }          // another kind: this one goes, and the next one comes in as if it were new
};

// ---------------------------------------------------------------- Squeeze
// Quiet things up, loud things down, each of three bands by itself. They are split at 160 Hz and at 2.2 kHz by slopes of 24 dB, and the low one also goes through the all-pass the other two have at 2.2 kHz: added up again they are as loud as before at every pitch.
// Every eighth frame each band is looked at: L is the loudest sample since the last look, on either side, in dB, with Evened By counted in. Over -18 dB an eighth is left of every further dB, under -30 dB two in seven; what lies under -60 is lifted less and less, and nothing at all under -75, or the
// gaps between the notes would fill with hiss. `squeeze` says how much of that is done. It is never mixed with the sound that came in: the split turns phases, and the two would comb
struct Squeeze {
  static constexpr float ROOT2 = 1.41421356f, LOW = 160, HIGH = 2200; typedef four::f4 f4;
  float z[8][4] = {}, dB[3] = {0, 0, 0}, f0[3] = {1, 1, 1}, f1[3] = {1, 1, 1}, peak[3] = {0, 0, 0}, last = 0, evened = 0, down = 0, up = 0; int speed = -1; Door door;          // z: of the four filters. dB: how much each band is lifted now; f0, f1: the same as a factor, before and behind these eight frames; peak: the loudest sample so far
  static float wants(float L) { return L > -18 ? (L + 18) * (1.f / 8 - 1) : L < -30 ? std::min(24.f, (-30 - L) * (1 - 1 / 3.5f)) * (float)within((L + 75) * (1.f / 15), 0, 1) : 0.f; }          // L in dB, and by how many dB that is lifted
  __attribute__((noinline)) void split(const float *l, const float *r, float *yl, float *yr, int n, int at, const Small &k, double sr) {
#pragma clang fp reassociate(off)
    f4 s[8]; for (int i = 0; i < 8; i++) s[i] = four::load4(z[i]); const float ga = (float)std::tan(3.14159265358979324 * LOW / sr), gb = (float)std::tan(3.14159265358979324 * HIGH / sr), ha = 1 / (1 + ga * (ga + ROOT2)), hb = 1 / (1 + gb * (gb + ROOT2)), un = 1.f / (float)n;
    const auto two = [](f4 x, f4 &A, f4 &B, float g, float h, f4 &v1) __attribute__((always_inline)) { v1 = h * (A + g * (x - B)); const f4 v2 = B + g * v1; A = 2.f * v1 - A; B = 2.f * v2 - B; return v2; };          // the one filter all of it is made of: v2 is the low part, x - ROOT2 v1 - v2 the high one, and x - 2 ROOT2 v1 all of it with its phase turned
    f4 most = {peak[0], peak[0], 0, 0}, more = {peak[1], peak[1], peak[2], peak[2]};
    for (int i = 0; i < n; i++) {
      f4 v; const f4 x = {l[i], r[i], 0, 0}, a = two(x, s[0], s[1], ga, ha, v), b = x - ROOT2 * v - a, ab = __builtin_shufflevector(a, b, 0, 1, 4, 5), c = two(ab, s[2], s[3], ga, ha, v), d = ab - ROOT2 * v - c, cd = __builtin_shufflevector(c, d, 0, 1, 6, 7);          // under and over 160 Hz
      const f4 e = two(cd, s[4], s[5], gb, hb, v), all = cd - 2 * ROOT2 * v, f = cd - ROOT2 * v - e, ef = __builtin_shufflevector(e, f, 2, 3, 6, 7), g = two(ef, s[6], s[7], gb, hb, v), t = ef - ROOT2 * v - g, mt = __builtin_shufflevector(g, t, 0, 1, 6, 7);          // `all`: the lows; mt: the middle and the highs
      const int j = (at + i) & 7; const float u = (float)(j + 1) * .125f; float w[3]; for (int q = 0; q < 3; q++) w[q] = f0[q] + (f1[q] - f0[q]) * u;
      yl[i] = all.x * w[0] + mt.x * w[1] + mt.z * w[2]; yr[i] = all.y * w[0] + mt.y * w[1] + mt.w * w[2]; most = __builtin_elementwise_max(most, __builtin_elementwise_abs(all)); more = __builtin_elementwise_max(more, __builtin_elementwise_abs(mt));
      if (j == 7) { const float w = (float)(i + 1) * un, much = last + (k.squeeze - last) * w, by = evened + (k.evened - evened) * w, loud[3] = {std::max(most.x, most.y), std::max(more.x, more.y), std::max(more.z, more.w)}, own[3] = {k.low, 0, k.high}; most = more = (f4)0.f;
        for (int q = 0; q < 3; q++) { const float to = much * (wants(6.02059991f * std::log2(std::max(loud[q], 1e-9f)) + by) + own[q]); dB[q] += (to < dB[q] ? down : up) * (to - dB[q]); f0[q] = f1[q]; f1[q] = std::exp2(dB[q] * .166096405f); } } }
    peak[0] = std::max(most.x, most.y); peak[1] = std::max(more.x, more.y); peak[2] = std::max(more.z, more.w); f4 m = (f4)0.f; for (const f4 &v : s) m = __builtin_elementwise_max(m, __builtin_elementwise_abs(v)); for (int i = 0; i < 8; i++) { const f4 v = ((m > 1e-36f) & (__builtin_elementwise_abs(s[i]) < 1e18f)) ? s[i] : (f4)0.f; std::memcpy(z[i], &v, sizeof v); } }
  void run(float *l, float *r, int n, int at, const Small &k, bool first, double sr) {
    const bool wanted = k.squeeze > 0; if (!door.awake) { if (!wanted) return; *this = Squeeze(); last = k.squeeze; evened = k.evened; door.begin(first, (int)(.015 * sr)); }
    if (k.speed != speed) { speed = k.speed; const auto in = [&](double ms) { return (float)(1 - std::exp(-8000 / (sr * ms))); }; down = in(speed == 0 ? 2 : speed == 1 ? 6 : 10); up = in(speed == 0 ? 30 : speed == 1 ? 60 : 120); }          // how quickly a loud thing is taken back, and how slowly it is let go again
    float yl[32], yr[32]; split(l, r, yl, yr, n, at, k, sr); last = k.squeeze; evened = k.evened; door.mix(wanted, l, r, yl, yr, n, sr); }
};

// What goes into a line while it is being filled for the first time: from nothing to all of it in 5 ms
inline void feed(float *l, float *r, int n, float &fed, double sr) { if (fed >= 1) return; const float f = fed, d = nearer(f, 1, (float)(n / (.005 * sr))) - f, un = 1.f / (float)n; for (int i = 0; i < n; i++) { const float u = f + d * ((float)(i + 1) * un); l[i] *= u; r[i] *= u; } fed = f + d; }

// ---------------------------------------------------------------- Chorus
// One tap a side, 9.5 ms late and wandering by up to 4 ms, the right one a quarter of a turn ahead. Where it stands is a formula of the beat. In a new section, or after a jump, it may belong somewhere else, up to 8 ms away: it goes there in 10 ms
struct Chorus {
  TwoPole high; Ease late[2]; double turn = 0; float wet = 0, fed = 1; uint32_t w = 0; int still = 0; bool awake = false;          // fed: when it comes on while something sounds, the sound comes into the line by and by, or it would come out of it with a click. still: for so many frames there has been none of it
  static int size(double sr) { int n = 1024; while (n < .0135 * sr + 8) n *= 2; return n; }          // frames of its line
  __attribute__((noinline)) void run(float *l, float *r, int n, int at, const Small &k, const Clock &t, bool first, float *line, double sr) {
#pragma clang fp reassociate(off)
    const int size = Chorus::size(sr); const float g = TwoPole::place(k.from, sr); const auto turnAt = [&](double b) { const double x = (b - t.org) / k.beats; return x - std::floor(x); }; const auto lateAt = [&](double x, int side) { return (float)(sr * (.0095 + .004 * within(k.depth, 0, 1) * std::sin(6.283185307179586 * (x + .25 * side)))); };
    if (!awake) { if (k.chorus <= 0) return; *this = Chorus(); awake = true; std::memset(line, 0, sizeof(float) * 2 * (size_t)size); high.set(g, 1.41421356f); turn = turnAt(t.b0); for (int s = 0; s < 2; s++) late[s].stand(lateAt(turn, s)); fed = first; wet = first ? k.chorus : 0; }
    const double x0 = turnAt(t.b0), off = x0 - turn; if (std::fabs(off - std::round(off)) > 1e-5) for (int s = 0; s < 2; s++) late[s].leap(lateAt(x0, s), .010);          // the beat goes on, but not from where it was
    float x[2][32]; std::memcpy(x[0], l, sizeof(float) * (size_t)n); std::memcpy(x[1], r, sizeof(float) * (size_t)n); feed(x[0], x[1], n, fed, sr); high.run<TP_HIGH, false>(x[0], x[1], n, g, 1.41421356f); const float w0 = wet, dw = k.chorus - wet, un = 1.f / (float)n; const bool heard = w0 != 0 || dw != 0; const uint32_t round = (uint32_t)size - 1;
    for (int i = 0, m; i < n; i += m) { m = toPoint(at + i, n - i); const double xe = turnAt(t.b0 + (t.b1 - t.b0) * (i + m) / n); const float um = 1.f / (float)m; float *out[2] = {l + i, r + i};
      for (int c = 0; c < 2; c++) { const float d0 = late[c].last, dd = late[c].go(lateAt(xe, c), m / sr) - d0; const float *in = x[c] + i; float *y = out[c], *ln = line + c;
        for (int j = 0; j < m; j++) { const uint32_t now = w + (uint32_t)j; ln[2 * (now & round)] = in[j]; const float D = d0 + dd * ((float)(j + 1) * um); const uint32_t q = (uint32_t)D, p = now - q; const float f = D - (float)q, a = ln[2 * ((p + 1) & round)], b = ln[2 * (p & round)], c = ln[2 * ((p - 1) & round)], d = ln[2 * ((p - 2) & round)];
          const float c1 = .5f * (c - a), c2 = a - 2.5f * b + 2.f * c - .5f * d, c3 = .5f * (d - a) + 1.5f * (b - c); if (heard) y[j] += (w0 + dw * ((float)(i + j + 1) * un)) * (((c3 * f + c2) * f + c1) * f + b); } }
      w += (uint32_t)m; }
    turn = turnAt(t.b1); wet = k.chorus; still = wet > 0 ? 0 : still + n; if (still > .1 * sr) awake = false; }
};

// ---------------------------------------------------------------- Room
// Four lines that feed each other, 10 to 60 ms long: whatever comes out of one goes back into all four, darker by Dull and weaker by as much as Length says. The left goes into the first and the third and comes out there, the right into the second and the fourth. Nothing under 200 Hz gets in.
// However long it rings and however dull it is, a sound that stands in it is as loud: at 100 % about as much comes back as went in. When Size moves, each line changes over to its new length within 20 ms, so nothing is bent
struct Room {
  typedef four::f4 f4; TwoPole high; float z[4] = {}, back[4] = {}, dark = 0, even = 0, wet = 0, cross = 0, fed = 1; int len[4] = {}, to[4] = {}; uint32_t w = 0; int still = 0; bool awake = false;          // len: how long the lines are; to: where they are on their way to, and `cross` how far they have come
  static int size(double sr) { int n = 1024; while (n < .061 * sr) n *= 2; return n; }          // frames of its lines
  static void lengths(float size, double sr, int (&d)[4]) { static constexpr double RATIO[4] = {1, 1.27, 1.61, 1.93}; const double shortest = .010 * std::exp2(1.637 * within(size, 0, 1)) * sr; for (int i = 0; i < 4; i++) d[i] = (int)std::lround(shortest * RATIO[i]) | 1; }          // the longest is 60 ms at most
  __attribute__((noinline)) void run(float *l, float *r, int n, const Small &k, bool first, float *line, double sr) {
#pragma clang fp reassociate(off)
    const int size = Room::size(sr); int want[4]; lengths(k.size, sr, want); const double seconds = within(k.length, .05, 20); const auto weaker = [&](float (&g)[4], float u) { for (int i = 0; i < 4; i++) g[i] = (float)std::exp2(-9.965784284662087 * (len[i] + (to[i] - len[i]) * u) / (seconds * sr)); };
    const float dull = (float)within(k.dull, .01, 1), c = (float)(1 - std::exp(-6.283185307179586 * 800 * std::pow(dull, -2.25f) / sr)), g200 = TwoPole::place(200, sr);          // Dull 0: nothing gets darker; 50 %: 3 dB at 3.8 kHz every time round, 100 %: at 800 Hz
    const auto evened = [&](const float (&g)[4]) { const double q = .25 * (g[0] * g[0] + g[1] * g[1] + g[2] * g[2] + g[3] * g[3]), keep = 1 - c; double all = 0; for (double hz : {400., 1600., 6400.}) all += 1 / (1 - q * c * c / (1 - 2 * keep * std::cos(6.283185307179586 * hz / sr) + keep * keep)); return (float)std::sqrt(1.5 / all); };          // how much of a sound is in the net at three pitches, two octaves apart
    const float goal = k.room * k.stays; if (!awake) { if (k.room <= 0) return; *this = Room(); awake = true; std::memset(line, 0, sizeof(float) * 4 * (size_t)size); high.set(g200, 1.41421356f); std::memcpy(len, want, sizeof len); std::memcpy(to, want, sizeof to); weaker(back, 0); even = evened(back); dark = c; fed = first; wet = first ? goal : 0; }
    if (cross == 0 && std::memcmp(len, want, sizeof len)) { std::memcpy(to, want, sizeof to); cross = 1e-9f; } const float x0 = cross, x1 = cross > 0 ? (float)std::min(1., cross + n / (.020 * sr)) : 0.f; float g1[4]; weaker(g1, x1); const float e1 = evened(g1);
    float in[2][32]; std::memcpy(in[0], l, sizeof(float) * (size_t)n); std::memcpy(in[1], r, sizeof(float) * (size_t)n); feed(in[0], in[1], n, fed, sr); high.run<TP_HIGH, false>(in[0], in[1], n, g200, 1.41421356f); const float w0 = wet, w1 = goal; wet = w1; const bool heard = w0 != 0 || w1 != 0;
    const uint32_t round = (uint32_t)size - 1; const float un = 1.f / (float)n; f4 Z = four::load4(z); const f4 G0 = four::load4(back), dG = (four::load4(g1) - G0) * un; const float dc = (c - dark) * un, de = (w1 * e1 - w0 * even) * un, dx = (x1 - x0) * un;
    const auto tap = [&](const int (&d)[4], uint32_t p) __attribute__((always_inline)) { return (f4){line[4 * ((p - (uint32_t)d[0]) & round)], line[4 * ((p - (uint32_t)d[1]) & round) + 1], line[4 * ((p - (uint32_t)d[2]) & round) + 2], line[4 * ((p - (uint32_t)d[3]) & round) + 3]}; };
    for (int i = 0; i < n; i++) { const float u = (float)(i + 1); const uint32_t p = w + (uint32_t)i; f4 o = tap(len, p); if (x1 > 0) o += (x0 + dx * u) * (tap(to, p) - o); Z += (dark + dc * u) * (o - Z); const f4 b = .5f * (G0 + dG * u) * Z, a = b.xxzz + b.yyww * (f4){1, -1, 1, -1}, h = a.xyxy + a.zwzw * (f4){1, 1, -1, -1};
      const f4 y = h + (f4){in[0][i], in[1][i], in[0][i], in[1][i]}; std::memcpy(line + 4 * (size_t)(p & round), &y, sizeof y); if (heard) { const float e = w0 * even + de * u; l[i] += e * (o.x + o.z); r[i] += e * (o.y + o.w); } }
    const f4 m = __builtin_elementwise_abs(Z); Z = std::max({m.x, m.y, m.z, m.w}) > 1e-30f ? Z : (f4)0.f; std::memcpy(z, &Z, sizeof z); std::memcpy(back, g1, sizeof back); dark = c; even = e1; w += (uint32_t)n; if (x1 >= 1) { std::memcpy(len, to, sizeof len); cross = 0; } else cross = x1;
    still = k.room > 0 ? 0 : still + n; if (still > .1 * sr) awake = false; }
};

// ---------------------------------------------------------------- all four
struct Smalls {
  Bite bite; Squeeze squeeze; Chorus chorus; Room room; Small at; bool fresh = true;      // at: where the knobs stand. fresh: nothing has sounded yet
  static int needs(double sr) { return 2 * Chorus::size(sr) + 4 * Room::size(sr); }          // how many floats the lines take, 72 KB at 48 kHz
  bool awake() const { return bite.door.awake || squeeze.door.awake || chorus.awake || room.awake; }
  // The knobs go where they should. What leaps takes 5 ms from one end to the other, or a little longer: this is the only place that keeps clicks away. The knobs of an effect that sleeps stand at once, all but how much there is of it
  void follow(const Small &k, int n, double sr) {
    static constexpr struct { float Small::*of; float most; int who; bool octaves; } KNOB[] = {{&Small::mix, 1, -1, false}, {&Small::gain, 42, 0, false}, {&Small::tone, .5f, 0, false}, {&Small::squeeze, 1, -1, false}, {&Small::low, 24, 1, false}, {&Small::high, 24, 1, false}, {&Small::evened, 24, 1, false},
      {&Small::chorus, 1, -1, false}, {&Small::depth, .1f, 2, false}, {&Small::from, 1, 2, true}, {&Small::room, 1, -1, false}, {&Small::size, 1, 3, false}, {&Small::length, 1, 3, true}, {&Small::dull, .5f, 3, false}, {&Small::stays, 1, -1, false}};          // most: how far in 5 ms; octaves: by so many octaves
    static constexpr Small USUAL; const bool on[4] = {bite.door.awake, squeeze.door.awake, chorus.awake, room.awake}; const float part = (float)(n / (.005 * sr));
    for (const auto &q : KNOB) { float &x = at.*q.of; const float to = std::isfinite(k.*q.of) ? k.*q.of : fresh ? USUAL.*q.of : x; if (fresh || (q.who >= 0 && !on[q.who])) x = to; else if (q.octaves && x > 0 && to > 0) { const float f = std::exp2(q.most * part); x = std::clamp(to, x / f, x * f); } else x = nearer(x, to, q.most * part); }
    for (float *x : {&at.mix, &at.squeeze, &at.chorus, &at.room, &at.stays}) *x = std::clamp(*x, 0.f, 1.f); at.kind = std::clamp(k.kind, 0, 3); at.speed = std::clamp(k.speed, 0, 2); at.beats = k.beats > .01 ? k.beats : USUAL.beats; at.most = k.most; }
  // n: 1 to 32 frames that lie in one chunk, `from` frames behind its beginning. k: where the knobs stand by the end of them. t: the beat at both ends. lines: needs(sr) floats that are this instrument's alone; what is in them at the beginning doesn't matter
  void run(float *l, float *r, int n, int from, const Small &k, const Clock &t, float *lines, double sr) {
    if (n < 1) return; if (n > 32) { const int m = 16; Clock a = t, b = t; a.b1 = b.b0 = t.b0 + (t.b1 - t.b0) * m / n; run(l, r, m, from, k, a, lines, sr); run(l + m, r + m, n - m, from + m, k, b, lines, sr); return; }
    if (!awake() && !(k.mix > 0 && k.gain > 0) && !(k.squeeze > 0) && !(k.chorus > 0) && !(k.room > 0)) { at.mix = at.squeeze = at.chorus = at.room = 0; fresh = false; return; } follow(k, n, sr);          // nothing to do: a wire
    for (int i = 0; i < n; i++) { l[i] = std::fabs(l[i]) < 1e6f ? l[i] : 0; r[i] = std::fabs(r[i]) < 1e6f ? r[i] : 0; }          // what is no number, or can't be a sound, is nothing
    bite.run(l, r, n, at, fresh, sr); squeeze.run(l, r, n, from, at, fresh, sr); chorus.run(l, r, n, from, at, t, fresh, lines, sr); room.run(l, r, n, at, fresh, lines + 2 * Chorus::size(sr), sr); fresh = false; }
  // A twin, behind the copy of the struct itself: the lines of whoever is awake
  void like(float *mine, const float *its, double sr) const { const size_t c = 2 * (size_t)Chorus::size(sr), r = 4 * (size_t)Room::size(sr); if (chorus.awake) std::memcpy(mine, its, sizeof(float) * c); if (room.awake) std::memcpy(mine + c, its + c, sizeof(float) * r); }
};
static_assert(std::is_trivially_copyable_v<Smalls>);
}  // namespace ch::levi
