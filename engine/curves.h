// What moves in a voice of LEVIATHAN: its envelopes, its LFOs, the places where a wave begins anew, and the slide from one note to the next.
//
// Nothing here counts along. Where something stands is a formula of the clock: of the beat what hangs on the beat, of the seconds since the note what hangs on seconds. So it is right after a jump into the middle of a note,
// the same in every round of a section, in a bounce, in a frozen track and in every buffer. Three small things do remember, and each says so: `Ease`, what is left of a leap for a few ms; `Restart`, which start its wave
// is on; and `Slide`, where the pitch came from.
//
// All of it is asked at the control points only, one every eight frames of the app; between two of them the voice goes in a straight line. That is why cos, exp and floor may stand here.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include "deep.h"

namespace ch::levi {

// ---------------------------------------------------------------- the clocks of a note
constexpr int EVERY = 8;                                               // frames of the app from one control point to the next
inline int toPoint(int at, int left) { return std::min(EVERY - at % EVERY, left); }          // how many frames there are to the next control point. at: how far into its chunk of 32 this is; left: how many are still wanted. A note that begins between two points has a short stretch first
struct Since { double s = 0, b = 0; };                                 // how long ago, in seconds and in beats, both counted from where the note began. The tempo may change under a note, so neither can stand for the other
constexpr Since NEVER_YET{1e30, 1e30};

// ---------------------------------------------------------------- envelopes
inline float curved(float x, float k) { return std::fabs(k) < .01f ? x : (std::exp(k * x) - 1) / (std::exp(k) - 1); }          // the way from 0 to 1. k above 0 begins slowly, below 0 quickly
struct Envelope {
  float delay = 0, attack = .002f, hold = 0, decay = .3f, sustain = 1, release = .06f, ba = 0, bd = 0, br = 0; bool beats = false;          // beats: the four times and the delay count beats instead of seconds
  double clock(const Since &t) const { return beats ? t.b : t.s; }
  float down(double t) const {                                         // while the key is held
    t -= delay; if (t <= 0) return 0; if (t < attack) return curved((float)(t / attack), ba); t -= attack; if (t < hold) return 1; t -= hold;
    return t < decay ? 1 + (sustain - 1) * curved((float)(t / decay), bd) : sustain; }
  float at(const Since &now, const Since &off = NEVER_YET) const {     // off: when it was let go, counted like now. It falls from where it stood then, also out of the middle of its attack
    const double t = clock(now), o = clock(off); if (t < o) return down(t); const double r = (t - o) / release; return r >= 1 ? 0 : down(o) * (1 - curved((float)r, br)); }
  bool over(const Since &now, const Since &off) const { return clock(now) >= clock(off) + release; }          // it has come to nothing and stays there
  float where(const Since &now, const Since &off = NEVER_YET) const {  // for the picture: 0 to 1 attack, to 2 hold, to 3 decay, 3 stays, to 4 release
    double t = clock(now), o = clock(off); if (t >= o) return (float)std::min(4., 3 + (t - o) / release); t -= delay; if (t <= 0) return 0; if (t < attack) return (float)(t / attack); t -= attack; if (t < hold) return (float)(1 + t / hold); t -= hold; return t < decay ? (float)(2 + t / decay) : 3; }
  Envelope least(float a, float r, double bps) const { Envelope e = *this; const float one = beats ? (float)bps : 1.f; e.attack = std::max(attack, a * one); e.release = std::max(release, r * one); return e; }          // never shorter than so many seconds. The sub wants .0025 and .008: a low sine that begins or ends faster than that clicks
};
// The first, second or third envelope of a sound. value(id): the real value of that name, in seconds and not as the way of its knob, with everything on it that moves it. The first one's Sustain counts squared, as every level does.
// Five of the ten are powers, so ask only when one of them has moved, not at every point
template <class V> Envelope envelope(int which, double bps, V &&value) {
  const int d = which == 0 ? E1_DELAY : which == 1 ? E2_DELAY : E3_DELAY; const auto of = [&](int own, int k) { return (float)value(which == 0 ? own : d + k); }; Envelope e;
  e.delay = of(E1_DELAY, 0); e.attack = of(ATTACK, 1); e.hold = of(E1_HOLD, 2); e.decay = of(DECAY, 3); e.sustain = of(SUSTAIN, 4); e.release = of(RELEASE, 5); e.ba = of(E1_BA, 6); e.bd = of(E1_BD, 7); e.br = of(E1_BR, 8); e.beats = of(E1_BEATS, 9) > .5f;
  if (which == 0) e.sustain *= e.sustain; return e.least(.0005f, .003f, bps); }
static_assert(E2_BEATS == E2_DELAY + 9 && E3_BEATS == E3_DELAY + 9 && E2_ATTACK == E2_DELAY + 1 && E2_BR == E2_DELAY + 8 && E3_ATTACK == E3_DELAY + 1 && E3_BR == E3_DELAY + 8);

// ---------------------------------------------------------------- what is left of a leap
// A value sometimes has to come from somewhere else at once: another length for an LFO, another curve, a new note on a voice that sounds, a new section. It does, and what lay between the two is let go with half a cosine
struct Ease {
  float last = 0, by = 0; double t = 1, over = 0;                      // last: what it said at the last control point
  void stand(float v) { last = v; by = 0; t = 1; over = 0; }           // a new voice
  void leap(float now, double seconds) { by = last - now; t = 0; over = seconds; }          // now: what the new way says for the moment of `last`. 3 ms for a note, a rate, a section; 10 ms for a curve or a number under a hand
  float go(float now, double seconds) {                                // the next control point, so many seconds later: what the way says there, and what comes out
    if (t < over) { t += seconds; if (t < over) return last = now + by * (.5f + .5f * std::cos((float)(3.14159265358979 * t / over))); } return last = now; }
};

// ---------------------------------------------------------------- a curve somebody drew
// As the audio thread reads it: everything that can be reckoned before is. Made whenever a sound is put on (`draw`, a few dozen exp for a whole curve, no memory), then only read.
//
// A leap in it (a hard way, two points in one place, or its end against its beginning) would click. It becomes half a cosine that begins at its place and takes `edge` of a turn. When leaps stand nearer together than that,
// each lets go of what was before it by the same rule: what comes out has no step, never leaves the space between the heights it goes through, and still hangs on nothing but the place
struct Trace {
  float x[POINTS] = {}, y[POINTS] = {}, up[POINTS] = {}, per[POINTS] = {}, k[POINTS] = {}, by[POINTS] = {}; uint8_t way[POINTS] = {}; int n = 0;          // from each point to the next: how high it goes, 1 over how long it takes, its bend, 1 over e^bend - 1; way as in Point, 3 a bent line
  float place[POINTS] = {}, was[POINTS] = {}; int leaps = 0;           // where it leaps inside a turn, and how high it stood right before
  float first = 0, begin = 0, end = 0, last = 0;                       // the first point; what a turn begins with (another height if two points stand at 0); what it ends with; the last point (another height if it leaps right there), where Once stays
  static constexpr float SMALL = 1e-6f;                                // less than this is no leap
  void draw(const Shape &s) {
    *this = Trace(); n = std::clamp(s.n, 0, POINTS); if (n < 1) return;
    for (int i = 0; i < n; i++) { x[i] = i && s.p[i].x - x[i - 1] < 1e-5f ? x[i - 1] : s.p[i].x; y[i] = s.p[i].y; }
    for (int i = 0; i + 1 < n; i++) { const Point &p = s.p[i]; const float w = x[i + 1] - x[i]; per[i] = w > 0 ? 1 / w : 0; way[i] = p.way; up[i] = p.way == 2 ? 0 : y[i + 1] - y[i]; if (!p.way && std::fabs(p.bend) >= .01f) { way[i] = 3; k[i] = p.bend; by[i] = 1 / (std::exp(p.bend) - 1); } }
    first = y[0]; last = y[n - 1]; begin = y[0]; end = last;
    for (int i = 0; i < n;) { int j = i; while (j + 1 < n && x[j + 1] == x[i]) j++; const float before = i ? way[i - 1] == 2 ? y[i - 1] : y[i] : y[0], after = y[j];          // all points that stand in one place: the height before the first of them, and after the last
      if (x[i] <= 0) begin = after; else if (x[i] >= 1) end = before; else if (std::fabs(after - before) > SMALL) { place[leaps] = x[i]; was[leaps++] = before; } i = j + 1; }
  }
  float plain(double u) const {                                        // its height at a place, 0 to 1, leaps and all
    if (n < 1) return 0; if (n < 2 || u < x[0]) return y[0]; if (u >= x[n - 1]) return y[n - 1]; int i = 0; while (u >= x[i + 1]) i++; const float r = (float)((u - x[i]) * per[i]);
    return y[i] + up[i] * (way[i] == 3 ? (std::exp(k[i] * r) - 1) * by[i] : way[i] == 1 ? r * r * (3 - 2 * r) : r); }
  __attribute__((noinline)) float at(double turns, int mode, double edge) const {          // turns: since where this LFO counts from, its Start added. edge: how much of a turn a leap takes, a third at most
    const bool once = mode == LM_ONCE, over = once && turns >= 1 - 1e-9; const double whole = once ? 0 : std::floor(turns + 1e-9); const double u = over ? turns : std::clamp(turns - whole, 0., 1 - 1e-12), e = std::min(edge, .33);
    float v = over ? last : plain(u), hold = 0, w = 1; bool any = false;
    const auto leap = [&](double ago, float before) { if (ago >= e) return false; const float q = .5f - .5f * std::cos((float)(3.14159265358979 * ago / e)); v = any ? v + hold * (q - w) : v * q; hold = before; w = q; return any = true; };          // from the last leap back to the first that isn't over yet
    const auto inside = [&](double t) { for (int i = leaps - 1; i >= 0; i--) if (place[i] <= t && !leap(t - place[i], was[i])) return false; return true; };
    bool on = !over || std::fabs(end - last) <= SMALL || leap(u - 1, end); on = on && inside(u);
    if (on && (whole >= 1 || mode == LM_RUNS)) { if (std::fabs(end - begin) <= SMALL || leap(u, end)) inside(u + 1); } else if (on && std::fabs(first - begin) > SMALL) leap(u, first);          // a turn before this one. What runs on with the song has always had one: so its first turn in a section sounds like that of every later round
    return any ? v + hold * (1 - w) : v; }
};

// ---------------------------------------------------------------- where a wave begins anew
struct Starts { double from = 0, every = 0; bool beats = true; };      // every so many beats (or seconds) from there on, counted from the note like Since. every 0: only the note itself begins it

// ---------------------------------------------------------------- an LFO
inline float dice(uint32_t seed, int k) { return (float)(mix32(seed + 0x9E3779B9u * (uint32_t)k) >> 8) * 0x1p-24f; }          // 0 to 1, another number for every k
struct Turning {                                                       // as its values stand. song: how many beats ago the section began
  int mode = LM_NOTE; double len = .5; float hz = 0, start = 0, smooth = 0, rise = 0;          // len: beats of one turn. hz above 0: so many turns a second instead
  double seconds(double bps) const { return hz > 0 ? 1 / (double)hz : len / bps; }          // of one turn
  double turns(const Since &now, double song, double bps) const { return (mode == LM_RUNS ? hz > 0 ? hz * song / bps : song / len : hz > 0 ? hz * now.s : now.b / len) + start; }
  double edge(double bps) const { return .0015 / seconds(bps) + .25 * smooth * smooth; }          // how much of a turn a leap takes: 1.5 ms, and Smooth up to a quarter of the turn more
  float at(const Trace &c, double turns, double bps) const { return c.at(turns, mode, edge(bps)); }          // how high it stands, 0 to 1
  float risen(const Since &now) const { return now.b < rise ? (float)std::max(0., now.b / rise) : 1.f; }          // how much of it counts yet
  float thrown(uint32_t seed, double turns, double bps) const {        // the source Turn: another number for every turn, and it goes over like a leap in a curve
    const int k = mode == LM_ONCE ? 0 : (int)std::floor(turns + 1e-9); const double u = turns - k, e = std::min(edge(bps), .33); const float now = dice(seed, k); if (u >= e || (k < 1 && mode != LM_RUNS) || mode == LM_ONCE) return now; const float was = dice(seed, k - 1); return was + (now - was) * (.5f - .5f * std::cos((float)(3.14159265358979 * std::max(0., u) / e))); }
  Starts starts(double noteInSong, double bps) const {                 // what "Turn of LFO" means for a wave: at every turn, counted without the LFO's Start. noteInSong: how many beats into its section the note began
    if (mode == LM_ONCE) return {}; const double from = mode == LM_RUNS ? -noteInSong : 0; return hz > 0 ? Starts{from / bps, 1 / (double)hz, false} : Starts{from, len, true}; }
};

// LFO 1 to 4 out of the list, as envelope() makes an envelope. value(id): the real value of that name with everything on it that moves it; of a rate its place in the list of lengths (lengthAt)
template <class V> Turning turning(int which, V &&value) {
  const int m = L1_MODE + 7 * which, r = (int)value(RATE_OF[which]); const auto of = [&](int k) { return (float)value(m + k); }; return {(int)value(m), BEATS[r == WITH_LFO1 ? (int)value(RATE) : r], of(4), of(1), of(2), of(3)}; }
static_assert(L1_HZ == L1_MODE + 4 && L2_MODE == L1_MODE + 7 && L3_MODE == L1_MODE + 14 && L4_MODE == L1_MODE + 21 && L4_HZ == L4_MODE + 4 && L4_START == L4_MODE + 1 && L4_SMOOTH == L4_MODE + 2 && L4_RISE == L4_MODE + 3);

// How many turns a wave makes from one place of a note to another, hz(Since) being how high it is there: for a jump into the middle of a note. A step every 64 frames, 1024 at most. If nothing bends the pitch, f times the seconds is the same
template <class Hz> double turnsBetween(const Since &from, const Since &to, double sr, Hz &&hz) {
  const double s = to.s - from.s, b = to.b - from.b; if (!(s > 0)) return 0; int k = (int)std::clamp(std::ceil(s * sr / 64), 2., 1024.); k += k & 1; double sum = hz(from) + hz(to);
  for (int i = 1; i < k; i++) { const double u = (double)i / k; sum += (i & 1 ? 4 : 2) * hz(Since{from.s + s * u, from.b + b * u}); } return sum * s / (3 * k); }

// The clock by which one wave (A, B or the sub, all its copies together) begins anew. At every control point it is asked whether a start lies ahead before the next one. Then the wave that sounds goes on as it was,
// the new one stands at its starting phase exactly where the start is, between two samples if need be, and the two cross: 2 ms, 5 for the sub, for a sine that is cut off is heard far above itself.
// The way from one to the other is x - sin(2 pi x) / 2 pi. Half a cosine as long leaves 4 dB more behind over 500 Hz, and at an unlucky phase that is too much
struct Restart {
  Since last; double t = 1e30, len = 0, from = 0, every = 0; long long n = 0;          // last: when the wave that counts now began. t: how many samples ago the crossing began, below 0 if it is still ahead; len: how many it takes
  static long long count(double x, const Starts &s, double hair) { return s.every > 0 ? (long long)std::floor((x - s.from) / s.every + hair) : 0; }
  void remember(const Since &now, const Starts &s, double bps, long long k) {
    n = k; from = s.from; every = s.every; const double at = s.every > 0 ? s.from + (double)k * s.every : 0, ago = (s.beats ? now.b : now.s) - at; last = at > 0 ? Since{now.s - (s.beats ? ago / bps : ago), now.b - (s.beats ? ago : ago * bps)} : Since{}; }          // no start lies before the note's own
  void begin(const Since &now, const Starts &s, double bps, double samples) { remember(now, s, bps, count(s.beats ? now.b : now.s, s, 1e-9)); t = 1e30; len = samples; }          // a note begins, or a jump lands in the middle of one. samples: how long a crossing takes, R times .002, for the sub .005
  // From now to next: one stretch. R: samples a second. True: keep the phase you have as the old one, take phase = where it starts + stands(…), and read both as long as on() says so.
  // While one crossing is under way no other begins: it would have to drop a wave that is still heard. It comes right behind it, at the phase the clock says
  bool due(const Since &now, const Since &next, const Starts &s, double bps, double R) {
    const long long k = count(s.beats ? next.b : next.s, s, -1e-9); const double much = 1e-3 * s.every; const bool same = std::fabs(s.from - from) <= much && std::fabs(s.every - every) <= much; if (same) { from = s.from; every = s.every; }          // a tempo that rides moves a clock of seconds a hair at every point, also during a crossing: no reason to begin anew
    if (on() || (same && k == n)) return false;
    const Since was = last; remember(now, s, bps, k); const double ahead = (last.s - now.s) * R; if (std::fabs(last.s - was.s) * R < .01) return false; t = -std::max(0., ahead); return true; }
  bool on() const { return t < len; }
  // Where the new wave stands at the first sample of the stretch, in turns from its starting phase. step: turns a sample; bow: what the step grows by each sample; hz(Since): as in turnsBetween, asked only if the start lies back, because a rate was changed
  template <class Hz> double stands(const Since &now, double step, double bow, double sr, Hz &&hz) const { return t < 0 ? t * step - .5 * bow * t * t : turnsBetween(last, now, sr, hz); }
  __attribute__((noinline)) void weights(float *w, int m) {            // how much of the new wave there is in each of the next m samples; the old one has what is missing to 1. Then it stands behind them
    const float by = (float)(2 / len), a = (float)(2 * t / len) - 1; for (int i = 0; i < m; i++) { const float z = std::min(1.f, std::max(-1.f, a + by * (float)i)), q = z * z; w[i] = .5f + z * (.999999762f + q * (-.822461009f + q * (.405823499f + q * (-.0952128246f + q * (.012801256f - q * .00095067895f))))); } t += m; }          // that way as a short sum, for there is no sine a sample here
};

// ---------------------------------------------------------------- the slide from one note to the next
// How far it has come, 0 to 1. ways: 0 Fast First, 1 Soft Ends, as v.slide has them
inline float slid(double x, int ways) { return x >= 1 ? 1.f : x <= 0 ? 0.f : ways ? (float)(x * x * (3 - 2 * x)) : (float)((1 - std::exp(-4 * x)) * 1.0186573603637741); }
struct Slide {
  float off = 0; int ways = 0;                                         // how many half tones above this note the pitch stood when it began
  void go(float from, float to, int w) { off = from - to; ways = w; }  // from: where the pitch stands now, key and what is still left of an earlier slide
  float at(double t, double seconds) const { return off == 0 || !(t < seconds) ? 0.f : off * (1 - slid(t / seconds, ways)); }          // half tones to add, t seconds after this note began. seconds: what Glide says, 1.5 u * u
};
}
