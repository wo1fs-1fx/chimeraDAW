// What moves in a voice: envelopes, LFOs, where a wave begins anew, the slide. No sound is played; everything is numbers. In a tenth of the hour this could take, every number is one the plan asks for.
// Built and run by itself:  clang++ -std=c++20 -O3 -ffast-math -fno-finite-math-only tests/curves.cpp      ./a.out [number of a part]
#include <chrono>
#include <complex>
#include <cstdio>
#include <cstdlib>
#include <random>
#include <vector>
#include "../engine/curves.h"
using namespace ch::levi;

static int fails = 0;
static void check(bool ok, const char *what, double a = 0, double b = 0, const char *unit = "") { printf("%s  curves: %s", ok ? "pass" : "FAIL", what); if (a != 0 || b != 0) printf("  (%.4g%s, asked %.4g)", a, unit, b); puts(""); fails += !ok; }
static std::mt19937 rng(174); static double any(double a, double b) { return a + (b - a) * (rng() / 4294967296.); }
static double sofar() { static const auto t0 = std::chrono::steady_clock::now(); return std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count(); }
constexpr double PI2 = 6.283185307179586;
static double crossing(double x) { x = std::clamp(x, 0., 1.); return x - std::sin(PI2 * x) / PI2; }

// How much of a piece of sound lies over a border: a Hann window over n samples from x on, energy over it against all energy, in dB
static double over(const float *x, int n, double hz, double rate) {
  int N = 1; while (N < 2 * n) N *= 2; std::vector<std::complex<double>> a((size_t)N); for (int i = 0; i < n; i++) a[(size_t)i] = x[i] * (.5 - .5 * std::cos(PI2 * (i + .5) / n));
  for (int i = 1, j = 0; i < N; i++) { int bit = N >> 1; for (; j & bit; bit >>= 1) j ^= bit; j ^= bit; if (i < j) std::swap(a[(size_t)i], a[(size_t)j]); }
  for (int len = 2; len <= N; len *= 2) { const std::complex<double> w = std::polar(1., -PI2 / len); for (int i = 0; i < N; i += len) { std::complex<double> v = 1; for (int j = 0; j < len / 2; j++) { const auto p = a[(size_t)(i + j)], q = a[(size_t)(i + j + len / 2)] * v; a[(size_t)(i + j)] = p + q; a[(size_t)(i + j + len / 2)] = p - q; v *= w; } } }
  double all = 0, up = 0; for (int k = 1; k <= N / 2; k++) { const double e = std::norm(a[(size_t)k]); all += e; if (k * rate / N > hz) up += e; } return 10 * std::log10(up / all + 1e-30); }

// ---- the plain way to say the same things, to hold the quick one against
static double bowed(double x, double k) { return std::fabs(k) < .01 ? x : (std::exp(k * x) - 1) / (std::exp(k) - 1); }
static double heldAt(const Envelope &e, double t) { t -= e.delay; if (t <= 0) return 0; if (t < e.attack) return bowed(t / e.attack, e.ba); t -= e.attack; if (t < e.hold) return 1; t -= e.hold; return t < e.decay ? 1 + (e.sustain - 1) * bowed(t / e.decay, e.bd) : e.sustain; }
static double envAt(const Envelope &e, double t, double off) { return t < off ? heldAt(e, t) : t - off >= e.release ? 0 : heldAt(e, off) * (1 - bowed((t - off) / e.release, e.br)); }
static Envelope someEnvelope() { Envelope e; e.delay = rng() % 3 ? 0 : (float)any(0, .2); e.attack = (float)std::exp(any(std::log(.0005), std::log(4))); e.hold = rng() % 2 ? 0 : (float)any(0, .4); e.decay = (float)std::exp(any(std::log(.005), std::log(8))); e.sustain = (float)any(0, 1); e.release = (float)std::exp(any(std::log(.003), std::log(8))); e.ba = (float)any(-8, 8); e.bd = (float)any(-8, 8); e.br = rng() % 4 ? (float)any(-8, 8) : 0; return e; }
static Shape someCurve(int n) { Shape s; s.n = n; std::vector<float> x; for (int i = 0; i < n; i++) x.push_back((float)any(0, 1)); std::sort(x.begin(), x.end()); for (int i = 0; i < n; i++) { Point &p = s.p[i]; p.x = !i ? 0 : i + 1 == n ? 1 : i > 1 && rng() % 4 == 0 ? s.p[i - 1].x : x[(size_t)i]; p.y = (float)any(0, 1); p.way = i + 1 == n ? 0 : (uint8_t)(rng() % 3); if (!p.way && i + 1 < n) p.bend = (float)any(-8, 8); } return s; }
static Shape square() { Shape s; s.n = 3; s.p[0] = {0, 1, 0, 2}; s.p[1] = {.5f, 0, 0, 2}; s.p[2] = {1, 0, 0, 0}; return s; }
static Shape line(std::initializer_list<Point> p) { Shape s; for (auto &q : p) s.p[s.n++] = q; return s; }

// ---- 1. envelopes
static void envelopes() {
  double w = 0, walk = 0, jump = 0, high = 0; for (int k = 0; k < 60000; k++) { const Envelope e = someEnvelope(); const double off = rng() % 2 ? 1e30 : any(0, 3), t = std::exp(any(std::log(1e-4), std::log(12))); w = std::max(w, std::fabs(e.at({t, 0}, {off, 0}) - envAt(e, t, off))); }
  check(w < 1e-5, "an envelope is the formula of the plan, at any age, held or let go", w, 1e-5);
  for (int k = 0; k < 300; k++) { const Envelope e = someEnvelope(); const double off = any(.001, 1.5); double t = 0; for (int i = 0; i < 9000; i++) { const float v = e.at({t, 0}, {off, 0}); if (i % 7 == 0) walk = std::max(walk, (double)std::fabs(v - e.at({i * 8 / 48000., 0}, {off, 0}))); high = std::max(high, (double)std::max(v - 1, -v)); t += 8 / 48000.; } const float a = e.at({off - 1e-9, 0}, {off, 0}), b = e.at({off, 0}, {off, 0}); jump = std::max(jump, (double)std::fabs(a - b)); }
  check(walk < 1e-4, "read at any age it is what it is when one runs through it", walk, 1e-4); check(jump < 1e-4 && high <= 1e-6, "let go in the middle of anything it falls from where it stands, and it never leaves 0 to 1", jump, 1e-4);
  Envelope e; e.attack = .0005f; e.release = .003f; e.beats = true; const Envelope s = e.least(.0025f, .008f, 2.9); check(std::fabs(s.attack / 2.9 - .0025) < 1e-6 && std::fabs(s.release / 2.9 - .008) < 1e-6 && e.least(.0025f, .008f, 1).attack == .0025f, "the sub's never begins faster than 2.5 ms and never ends faster than 8, also when its times count beats", s.attack / 2.9 * 1000, 2.5, " ms");
  e.decay = 1; e.sustain = 0; const float a = e.at({.3, .5}), b = e.at({.9, .5}); check(a == b && a > 0, "In Beats it hangs on the beat, whatever the tempo", a, b);
  float last = 0; bool up = true; Envelope p = {.01f, .02f, .03f, .1f, .5f, .1f, 2, -3, -2}; for (int i = 0; i < 400; i++) { const float v = p.where({i * .001, 0}, {.25, 0}); up &= v >= last - 1e-6f; last = v; } check(up && last == 4, "where it is on the picture only ever goes on", last, 4);
  float v[IDS]; for (int i = 0; i < IDS; i++) v[i] = i < 6 ? 0 : (float)i; v[SUSTAIN] = .5f; v[E1_BEATS] = v[E2_BEATS] = 0; v[E3_BEATS] = 1; const auto val = [&](int id) { return v[id]; }; const Envelope e1 = envelope(0, 2, val), e2 = envelope(1, 2, val), e3 = envelope(2, 2, val);
  check(e1.sustain == .25f && (int)e1.attack == ATTACK && (int)e1.br == E1_BR && !e1.beats && (int)e2.delay == E2_DELAY && (int)e2.sustain == E2_SUSTAIN && (int)e2.br == E2_BR && !e2.beats && (int)e3.attack == E3_ATTACK && e3.beats, "each of the three finds its own ten values, and the first one's Sustain counts squared", e1.sustain, .25);
  v[RATE] = 3; v[L2_RATE] = WITH_LFO1; v[L3_RATE] = 12; v[L4_RATE] = 14; const int M[4] = {L1_MODE, L2_MODE, L3_MODE, L4_MODE}, L[4] = {3, 3, 12, 14}; bool own = true; for (int i = 0; i < 4; i++) { const Turning t = turning(i, val); own &= t.mode == M[i] && t.start == M[i] + 1 && t.smooth == M[i] + 2 && t.rise == M[i] + 3 && t.hz == M[i] + 4 && t.len == BEATS[L[i]]; } check(own, "each of the four LFOs finds its own six, and one that stands on With LFO 1 has the length of that one");
}

// ---- 2. a new note on a voice that sounds; a rate that is turned; a curve under a hand
static void leaps() {
  double worst = 0; for (int k = 0; k < 400; k++) {                    // what the voice plays with it: the level goes straight from control point to control point, 16 samples of R
    const Envelope e = someEnvelope(); Ease x; x.stand(e.at({any(0, 1), 0})); std::vector<float> y; const Since off = rng() % 2 ? Since{any(.001, .02), 0} : NEVER_YET; float was = x.last;
    x.leap(e.at({0, 0}), .003); y.assign(16, was); for (int i = 1; i < 60; i++) { const float v = x.go(e.at({i * 8 / 48000., 0}, off), 8 / 48000.); for (int j = 0; j < 16; j++) y.push_back(was + (v - was) * (float)(j + 1) / 16); was = v; }
    // the envelope itself may rise as quickly as somebody wants it to: only what the leap adds is looked at
    std::vector<float> z(16, e.at({0, 0})); was = z[0]; for (int i = 1; i < 60; i++) { const float v = e.at({i * 8 / 48000., 0}, off); for (int j = 0; j < 16; j++) z.push_back(was + (v - was) * (float)(j + 1) / 16); was = v; } for (size_t i = 1; i + 1 < y.size(); i++) worst = std::max(worst, std::fabs((y[i] - z[i]) - .5 * ((y[i - 1] - z[i - 1]) + (double)(y[i + 1] - z[i + 1])))); }
  check(20 * std::log10(worst) < -60, "a new note on a voice that sounds: no sample leaves the line of its neighbours by more than -60 dB", 20 * std::log10(worst), -60, " dB");
  Trace c; c.draw(usualShape(0)); worst = 0; double late = 0; for (int k = 0; k < 300; k++) {          // LFO 1 at 1/8, then at another length: the value goes over, and 3 ms later it is where the new length has it
    Turning a, b; a.len = .5; b.len = BEATS[rng() % 15]; const double bps = any(1, 3.4), t0 = any(0, 4), d = 8 / 48000.; Ease x; const auto at = [&](const Turning &l, double t) { return l.at(c, l.turns({t, t * bps}, 0, bps), bps); }; x.stand(at(a, t0)); const float was = x.last; x.leap(at(b, t0), .003); const float v = x.go(at(b, t0 + d), d); worst = std::max(worst, std::fabs((double)v - was) - std::fabs((double)at(b, t0 + d) - at(b, t0))); for (int i = 2; i < 20; i++) x.go(at(b, t0 + i * d), d); late = std::max(late, (double)std::fabs(x.last - at(b, t0 + 19 * d))); }
  check(worst < .01, "an LFO whose length is turned goes over without a step: at most a hundredth of the way by the next control point", worst, .01); check(late == 0, "and 3 ms later it is on the new grid, to the bit");
}

// ---- 3. curves
static void curves() {
  double w = 0, step = 0, out = 0, wrap = 0; for (int k = 0; k < 3000; k++) {
    const int n = 2 + (int)(rng() % 31); const Shape s = someCurve(n); Trace t; t.draw(s); const int mode = (int)(rng() % 3); const double edge = any(.001, .28); float lo = 1, hi = 0; for (int i = 0; i < n; i++) lo = std::min(lo, s.p[i].y), hi = std::max(hi, s.p[i].y);
    for (int i = 0; i < t.leaps; i++) for (double turn : {0., 1., 5.}) { const double x = turn + t.place[i]; const float z = t.at(x - 3e-7, mode, edge), a = t.at(x - 1e-7, mode, edge), b = t.at(x + 1e-7, mode, edge); step = std::max(step, (double)std::fabs(a - b) - std::fabs(a - z)); }
    for (double x : {1., 2., 7.}) wrap = std::max(wrap, (double)std::fabs(t.at(x - 1e-7, mode, edge) - t.at(x + 1e-7, mode, edge)) - std::fabs(t.at(x - 1e-7, mode, edge) - t.at(x - 3e-7, mode, edge)));
    for (int i = 0; i < 40; i++) { const float v = t.at(any(0, 4), mode, edge); out = std::max(out, (double)std::max(v - hi, lo - v)); } }
  check(step < 1e-3 && wrap < 1e-3, "no leap of a curve is one: 3000 thrown curves, up to 32 points, leaps nearer together than they are long, and where a turn ends", std::max(step, wrap), 1e-3); check(out < 1e-5, "and it never goes higher or lower than its points", out, 1e-5);
  for (int k = 0; k < 40000; k++) {                                    // one leap at a time: from what was there, with half a cosine, to what the curve says
    const float a = (float)any(0, 1), b = (float)any(0, 1), x0 = (float)any(.1, .6); Trace t; t.draw(line({{0, a, 0, 2}, {x0, b, 3, 0}, {1, a, 0, 0}})); const double e = any(.001, .3), u = any(x0, 1), v = b + (a - b) * bowed((u - x0) / (1 - x0), 3), q = u - x0 < e ? .5 - .5 * std::cos(PI2 / 2 * (u - x0) / e) : 1; w = std::max(w, std::fabs(t.at(u, LM_NOTE, e) - (a + (v - a) * q))); }
  check(w < 5e-6, "a single leap is half a cosine that begins at its place", w, 5e-6);
  Trace t; t.draw(line({{0, .2f, 0, 2}, {1, .9f, 0, 0}})); check(std::fabs(t.at(.999, LM_ONCE, .01) - .2f) < 1e-6 && std::fabs(t.at(1 - 1e-12, LM_ONCE, .01) - .2f) < 1e-6 && std::fabs(t.at(1.005, LM_ONCE, .01) - .55f) < 1e-4 && t.at(1.02, LM_ONCE, .01) == .9f && t.at(900, LM_ONCE, .01) == .9f, "Once stays where the last point stands, and gets there without a step", t.at(900, LM_ONCE, .01), .9);
  t.draw(line({{0, .9f}, {1, .1f}})); double hair = 0; for (double x : {1e-9, 1e-10, 1e-12, 0., -1e-12, -1e-9}) hair = std::max(hair, (double)std::fabs(t.at(1 - x, LM_ONCE, .01) - .1f)); check(hair < 1e-6, "a hair before the end of Once, and a hair behind it, it stands at its end and never shows its beginning again", hair, 1e-6);
  t.draw(square()); check(t.at(.0001, LM_NOTE, .01) == 1 && t.at(1.0001, LM_NOTE, .01) < .01 && t.at(.0001, LM_RUNS, .01) < .01, "with a note a curve begins where its first point stands; with the song every turn begins like every other, and a hundredth of the way into that leap it has gone", t.at(1.0001, LM_NOTE, .01), .01);
  t.draw(Shape()); const float none = t.at(.3, 0, .01); Shape one; one.n = 1; one.p[0] = {0, .4f}; t.draw(one); check(none == 0 && t.at(.3, 0, .01) == .4f && std::isfinite(t.at(1e12, 0, .01)), "no point, one point, an endless note: a number comes out");
  Turning l; l.smooth = .5f; double go = 0; std::vector<float> d; const double bps = 2.9; bool own = true; for (int i = 0; i < 40; i++) { d.push_back(l.thrown(77, i + .6, bps)); own &= d.back() == dice(77, i); } for (int i = 1; i < 40; i++) go = std::max(go, (double)std::fabs(l.thrown(77, i - 1e-6, bps) - l.thrown(77, i + 1e-6, bps))); std::sort(d.begin(), d.end()); double gap = 0; for (size_t i = 1; i < d.size(); i++) gap = std::max(gap, (double)(d[i] - d[i - 1])); check(own && go < 1e-3 && gap < .2 && l.thrown(77, 3.6, bps) == l.thrown(77, 3.7, bps) && l.thrown(78, 3.6, bps) != l.thrown(77, 3.6, bps), "Turn: another number for every turn, spread over the whole way, and no step between two", go, 1e-3);
  check(dice(1, 0) == .408349037f && dice(77, -1) == .819630265f && dice(77, 3) == .570735157f && dice(0xFFFFFFFFu, 115) == .106405795f, "the dice fall as they always fell: a song sounds by them");
  l.smooth = 1; const double wide = l.edge(bps); l.smooth = .5f; check(std::fabs(wide - .2587) < 1e-6 && std::fabs(l.edge(bps) - .0712) < 1e-6, "a jump takes 1.5 ms, and Smooth, squared, up to a quarter of the turn more", wide, .2587, " of a turn");
  t.draw(line({{0, 0}, {.5, 0}, {.504f, 1}, {1, 1}})); check(t.leaps == 0 && t.at(.5, LM_NOTE, .01) == 0 && std::fabs(t.at(.502, LM_NOTE, .01) - .5f) < 1e-3 && t.at(.505, LM_NOTE, .01) == 1, "a way of a two hundred and fiftieth of a turn is still a way", t.at(.502, LM_NOTE, .01), .5);
}

// ---- 4. the edges of an LFO against the grid, an hour into the song
static void grid() {
  const Shape sq = square(); Trace c; c.draw(sq); double worst = 0; long edges = 0; const double hour = 3600; const char *worstAt = ""; static char text[60];
  for (double bpm : {60., 174., 200.}) for (int len = 5; len < 15; len++) for (int go = 0; go < 6; go++) {          // 1/4 dotted to 1/32; six places from which the song was started
    const double bps = bpm / 60, l = BEATS[len], b0 = go ? any(0, 512) : 0; const int mode = go & 1 ? LM_RUNS : LM_NOTE; double b = b0; const long chunks = (long)(hour * 48000 / 32); for (long i = 0; i < chunks; i++) b += 32 * bps / 48000;          // the beat as the app counts it: 32 frames at a time, for an hour
    const long double at0 = (long double)b0 + (long double)chunks * 32 * bps / 48000; const double org = std::ceil((double)at0 / 4) * 4, noteAt = go & 2 ? org + 3 * l : org;          // the section begins on a bar, the note there or later in it
    Turning lfo; lfo.len = l; lfo.mode = mode; double was = -1, prev = -1; long frame = 0; const double from = mode == LM_RUNS ? org : noteAt; int seen = 0;
    while (seen < 12) { for (int p = 0; p < 4; p++, frame += 8) { const double x = b + p * 8 * bps / 48000; if (x < noteAt) { prev = -1; continue; } const double v = lfo.at(c, lfo.turns({(x - noteAt) / bps, x - noteAt}, x - org, bps), bps); if (prev >= 0 && std::fabs(v - prev) > 1e-9 && std::fabs(prev - was) <= 1e-9) {          // it stood still until the control point before, and moves from there: between two points it goes straight, so the sound moves from the frame after that one
              const long double beat = at0 + (long double)(frame - 8) * bps / 48000, k = roundl((beat - from) / (l / 2)), off = (beat - (from + k * l / 2)) / bps * 48000; if (std::fabs((double)off) > worst) { worst = std::fabs((double)off); snprintf(text, sizeof text, "%g BPM, a turn of %g beats", bpm, l); worstAt = text; } edges++; seen++; } was = prev; prev = v; } b += 32 * bps / 48000; } }
  char say[300]; snprintf(say, sizeof say, "an hour into the song every edge of an LFO begins within 8 samples of the grid: %ld edges at 60, 174 and 200 BPM, straight, dotted, triplets, from any start (the furthest: %s)", edges, worstAt); check(worst <= 8.001 && edges == 3 * 10 * 6 * 12, say, worst, 8, " samples");
}

// ---- 5. where a wave begins anew
struct Wave {                                                          // the shortest voice with a restart in it. It reads any wave of phase 0 to 1; R is 96 kHz, a control point every 16 samples of it
  static constexpr double R = 96000, SR = 48000; double phase = 0, old = 0; Restart re; double cross = .005, phi0 = 0;
  template <class Read, class Hz> void begin(const Since &now, const Starts &s, double bps, Hz &&hz, Read &&) { re.begin(now, s, bps, cross * R); phase = phi0 + turnsBetween(re.last, now, SR, hz); }
  template <class Read, class Hz> void run(const Since &a, const Since &z, const Starts &s, double bps, Hz &&hz, Read &&wave, float *y, int m) {
    const double step = hz(a) / R, bow = (hz(z) - hz(a)) / (R * m); if (re.due(a, z, s, bps, R)) { old = phase; phase = phi0 + re.stands(a, step, bow, SR, hz); }
    if (re.on()) { float w[64]; re.weights(w, m); for (int i = 0; i < m; i++) { const double d = step * i + .5 * bow * i * i; y[i] = w[i] * wave(phase + d) + (1 - w[i]) * wave(old + d); } old += step * m + .5 * bow * m * m; } else for (int i = 0; i < m; i++) y[i] = wave(phase + step * i + .5 * bow * i * i);
    phase += step * m + .5 * bow * m * m; } };
template <class Read, class Hz> std::vector<float> play(double from, double to, double nb, const Starts &s, double bps, double cross, Hz hz, Read wave) {          // from, to: seconds since the note. Points on the grid of the song, as in the app
  Wave v; v.cross = cross; std::vector<float> y; const long f0 = lround(from * 48000), f1 = lround(to * 48000); const auto since = [&](long f) { return Since{f / 48000., (nb + f / 48000. * bps) - nb}; }; v.begin(since(f0), s, bps, hz, wave); for (long f = f0; f < f1; f += 8) { float t[16]; v.run(since(f), since(f + 8), s, bps, hz, wave, t, 16); y.insert(y.end(), t, t + 16); } return y; }
static double sineWave(double p) { return std::sin(PI2 * p); }
struct Saw { std::vector<double> t; explicit Saw(double hz) : t(8193) { for (int i = 0; i <= 8192; i++) for (int h = 1; h * hz < 7000; h++) t[(size_t)i] += std::exp(-(h - 1) * hz / 471) / h * std::sin(PI2 * (h * i % 8192) / 8192.); } double operator()(double p) const { p = (p - std::floor(p)) * 8192; const int i = std::min(8191, (int)p); return t[(size_t)i] + (t[(size_t)i + 1] - t[(size_t)i]) * (p - i); } };          // a saw whose teeth are a little round, so that it has nothing of its own over 3 kHz (-82 dB): what is there was made by the restart
static void restarts() {
  const double bps = 175 / 60.; double hz0 = 43.654; const auto still = [&](const Since &) { return hz0; }; double sub = -200, saw = -200, run = -200, cut = -200;
  const std::array<double, 4> notes{43.654, 32.703, 51.913, 61.735}; const std::vector<Saw> saws(notes.begin(), notes.end());
  for (double nb : {0., 7000.25}) for (double every : {.5, 1 / 3., .75, .25}) for (int k = 0; k < 24; k++) {          // a jump into the middle of a turn, from its first thousandth to its last; then the first start behind it
      const Starts s{0, every, true}; const double turn = every / bps, from = (3 + std::array<double, 6>{.001, .2, .45, .7, .9, .985}[(size_t)k % 6]) * turn; hz0 = notes[(size_t)k / 6]; const auto a = play(from, from + 1.2 * turn + .1, nb, s, bps, .005, still, sineWave), b = play(from, from + 1.2 * turn + .1, nb, s, bps, .002, still, saws[(size_t)k / 6]); const long at = lround((4 * turn - std::round(from * 48000) / 48000) * 96000), half = 1920;
      const long lo = std::max(0L, at - half), hi = at + half; sub = std::max(sub, over(a.data() + lo, (int)(hi - lo), 500, 96000)); saw = std::max(saw, over(b.data() + lo, (int)(hi - lo), 3000, 96000)); }
  hz0 = 43.654; { const Starts s{0, .5, true}; const auto a = play(0, 1.2, 0, s, bps, .005, still, sineWave), b = play(0, 1.2, 0, s, bps, .002, still, saws[0]); for (int k = 1; k < 6; k++) { const long at = lround(k * .5 / bps * 96000); run = std::max(run, over(a.data() + at - 1920, 3840, 500, 96000)); cut = std::max(cut, over(b.data() + at - 1920, 3840, 3000, 96000)); } }
  check(sub < -55, "a sine that begins anew right behind a jump into the middle of a turn: what lies over 500 Hz, in 40 ms round it", sub, -55, " dB"); check(saw < -70, "the same with a saw: what lies over 3 kHz", saw, -70, " dB"); check(run < -55 && cut < -70, "and in a run from the beginning", run, -55, " dB");
  double worst = 0; for (int k = 0; k < 200; k++) { const double nb = any(0, 9000), every = BEATS[4 + rng() % 11], from = any(.02, 3), hz = any(30, 400); const Starts s{rng() % 3 ? 0 : -any(0, 4), every, true}; const auto f = [&](const Since &) { return hz; }; const auto a = play(0, from + .5, nb, s, bps, .002, f, sineWave), b = play(from, from + .5, nb, s, bps, .002, f, sineWave); const long f0 = lround(from * 48000), skew = f0 % 8; if (skew) continue; for (size_t i = 0; i < b.size(); i++) if (i > 192) worst = std::max(worst, (double)std::fabs(a[(size_t)f0 * 2 + i] - b[i])); }
  check(worst < 1e-5, "a jump into a note is the run from its beginning: the same wave to a hundred thousandth, 2 ms later", worst, 1e-5);
  worst = 0; for (int k = 0; k < 24; k++) { const double from = std::round(any(.3, 2.4) * 6000) / 6000; const int kind = k % 3; const auto f = [&](const Since &t) { return kind == 0 ? hz0 * std::exp2(std::sin(PI2 * t.b) * .5) : kind == 1 ? hz0 * std::exp2(1 - slid(t.s / 1.5, 0)) : 2 * hz0 * std::exp2(-t.s); }; const Starts s{0, k & 4 ? 2. : 0., true}; const auto a = play(0, from + .2, 0, s, bps, .002, f, sineWave), b = play(from, from + .2, 0, s, bps, .002, f, sineWave); const size_t o = (size_t)lround(from * 96000); double e = 0, g = 0; for (size_t i = 192; i < b.size(); i++) { e += std::pow(a[o + i] - b[i], 2.); g += std::pow(a[o + i], 2.); } worst = std::max(worst, e / g); }
  check(10 * std::log10(worst) < -60, "also if an LFO, a slide or a fall bends the pitch all the way there: what differs, against the wave", 10 * std::log10(worst), -60, " dB");
  // a start stands exactly where the clock says, also between two samples: the new wave alone, read back to where its phase is 0
  worst = 0; for (int k = 0; k < 2000; k++) { const double every = BEATS[4 + rng() % 11], t = any(1, 60) * every / bps, a = std::floor(t * 6000) / 6000; const Starts s{0, every, true}; Restart r; r.begin({a, a * bps}, s, bps, 192); for (int j = 0; j < 4000; j++) { const Since p{a + j / 6000., (a + j / 6000.) * bps}, q{a + (j + 1) / 6000., (a + (j + 1) / 6000.) * bps}; if (!r.due(p, q, s, bps, 96000)) continue; const double step = 440 / 96000., x = r.stands(p, step, 0, 48000, still), zero = p.s - x / 440, want = std::round(zero * bps / every) * every / bps; worst = std::max(worst, std::fabs(zero - want)); break; } }
  check(worst < 1e-9, "a new wave stands at its starting phase exactly where the clock says, between two samples too", worst * 96000, 1e-4, " samples");
}
// the clocks a wave can begin by, and what may be turned under it
static void clocks() {
  const double bps = 2.9; Turning l; l.len = .5; Starts s = l.starts(1.75, bps); bool ok = s.from == 0 && s.every == .5 && s.beats; l.mode = LM_RUNS; s = l.starts(1.75, bps); ok &= s.from == -1.75 && s.every == .5; l.mode = LM_ONCE; ok &= l.starts(1.75, bps).every == 0; l.mode = LM_NOTE; l.hz = 5; s = l.starts(1.75, bps); ok &= !s.beats && std::fabs(s.every - .2) < 1e-9 && s.from == 0; check(ok, "a turn of an LFO counts from the note; from the section if it runs on; never again if it runs once; by seconds if it runs in hertz");
  Restart r; r.begin({1, 2.9}, {-1.75, .5, true}, bps, 192); const double b = r.last.b; r.begin({.05, .145}, {-1.75, .5, true}, bps, 192); check(std::fabs(b - 2.75) < 1e-9 && r.last.b == 0 && r.last.s == 0, "with the section's clock a note in the middle of a turn still begins its wave itself, and the next turn begins it anew", b, 2.75);
  // the length is turned in the middle: the wave stands where that length would have had it all along, and nothing steps
  double worst = 0, step = 0; for (int k = 0; k < 400; k++) { const double e1 = BEATS[4 + rng() % 11], e2 = BEATS[4 + rng() % 11], t = std::floor(any(.1, 3) * 6000) / 6000; const auto hz = [](const Since &) { return 60.; }; Wave v; v.cross = .002; v.re.begin({t, t * bps}, {0, e1, true}, bps, 192); v.phase = 60 * (t - v.re.last.s); float y[16]; std::vector<float> all; Since p{t, t * bps}; for (int j = 0; j < 40; j++) { const Since q{t + (j + 1) / 6000., (t + (j + 1) / 6000.) * bps}; v.run(p, q, {0, j < 4 ? e1 : e2, true}, bps, hz, sineWave, y, 16); all.insert(all.end(), y, y + 16); p = q; }
    const double b2 = p.b, r2 = std::floor(b2 / e2 + 1e-9) * e2; if (b2 - r2 > .002 * bps * 2 && !v.re.on()) worst = std::max(worst, std::fabs(std::remainder(v.phase - 60 * (b2 - r2) / bps, 1.))); for (size_t i = 1; i + 1 < all.size(); i++) step = std::max(step, std::fabs(all[i] - .5 * ((double)all[i - 1] + all[i + 1]))); }
  check(worst < 1e-6 && step < 1e-3, "a length turned under a held note: the wave stands as if it had always been that one, and no sample leaves the line of its neighbours by more than -60 dB", 20 * std::log10(step), -60, " dB");
  Restart e; e.begin({.75, 2.175}, {0, .5, true}, bps, 192); const Starts twice{0, .25, true}; const auto due = [&](double b) { return e.due({b / bps, b}, {(b + .005) / bps, b + .005}, twice, bps, 96000); }; const bool now = due(2.18), later = due(2.247); check(!now && later && std::fabs(e.last.b - 2.25) < 1e-9, "twice as many starts, and the last one was the same: nothing begins anew before the next", e.last.b, 2.25);
  // a tempo that rides moves a clock of seconds against the beat a hair at every point: no reason to begin anew more often than the LFO turns
  Turning h; h.hz = 7; h.mode = LM_RUNS; Restart q; double beat = 0, sec = 0, nowBps = 2.9; int starts = 0; q.begin({0, 0}, h.starts(3.1, nowBps), nowBps, 192); for (int i = 0; i < 60000; i++) { nowBps = 2.9 + .4 * std::sin(i / 9000.); const Since a{sec, beat}, z{sec + 1 / 6000., beat + nowBps / 6000}; if (q.due(a, z, h.starts(3.1, nowBps), nowBps, 96000)) starts++; if (q.on()) { float w[16]; q.weights(w, 16); } sec = z.s; beat = z.b; } check(std::abs(starts - 70) <= 14, "while the tempo rides, a wave that begins by hertz begins as often as the LFO turns", starts, 70);
  float w[510]; Restart c; c.len = 480; c.t = -20.5; c.weights(w, 200); const bool under = c.on(); c.weights(w + 200, 310); worst = 0; for (int i = 0; i < 510; i++) worst = std::max(worst, std::fabs(w[i] - crossing((i - 20.5) / 480))); check(worst < 1e-6 && under && !c.on(), "the crossing is x - sin(2 pi x) / 2 pi, begins between two samples if it has to, and ends", worst, 1e-6);
}

// ---- 6. the slide
static void slide() {
  bool ok = true; double bend = 0; for (int w = 0; w < 2; w++) { Slide s; s.go(41, 53, w); ok &= s.at(0, .3) == -12 && s.at(.3, .3) == 0 && s.at(9, .3) == 0 && s.at(0, 0) == 0; float last = -12; for (int i = 1; i <= 1000; i++) { const float v = s.at(i * .0003, .3); ok &= v >= last; last = v; } } check(ok, "a slide begins at the note before, only ever goes on, and is over when Glide says");
  for (int i = 0; i <= 100; i++) { const double x = i / 100.; bend = std::max(bend, std::fabs(slid(x, 0) - (1 - std::exp(-4 * x)) / (1 - std::exp(-4.)))); bend = std::max(bend, std::fabs(slid(x, 1) - x * x * (3 - 2 * x))); } check(bend < 1e-6 && slid(.25, 0) > .6 && slid(.25, 1) < .16, "Fast First and Soft Ends are the two ways of the plan", bend, 1e-6);
  double step = 0; for (int k = 0; k < 500; k++) { Slide s; const float a = (float)any(30, 60), b = (float)any(30, 60), c = (float)any(30, 60); const double T = any(.02, 1), t = any(0, T); s.go(a, b, k & 1); const float now = b + s.at(t, T); s.go(now, c, k & 1); step = std::max(step, (double)std::fabs(c + s.at(0, T) - now)); } check(step < 1e-5, "a third note in the middle of a slide: the pitch goes on from where it is", step, 1e-5, " half tones");
}

// ---- 7. however the buffers are cut
static void cuts() {
  bool on = true; for (int at = 0; at < 32; at++) for (int left = 1; left <= 32 - at; left++) { int g = at; while (g < at + left) { const int m = toPoint(g, at + left - g); on &= m >= 1 && m <= EVERY && (g + m == at + left || !((g + m) % EVERY)); g += m; } on &= g == at + left; } check(on, "the control points lie at 0, 8, 16 and 24 of the chunk and at both ends of a run, wherever it begins and however long it is");
  const double bps = 174 / 60.; Trace c; c.draw(usualShape(0)); const auto song = [&](int buffer) {          // a note that begins in frame 1237 of a song at beat 64 * 5 + 1.37; its level, its LFO, its phase, sample by sample
    std::vector<float> y; const double b0 = 321.37; const long begins = 1237, end = 48000; Wave v; v.cross = .002; const Envelope e{0, .004f, 0, .2f, .3f, .05f, 1, -3, -3}; Turning l; l.smooth = .4f; const auto hz = [&](const Since &t) { return 55 * std::exp2(.2 * l.at(c, l.turns(t, 0, bps), bps)); }; const Starts s{0, .5, true}; float was = 0; bool on = false;
    for (long f = 0; f < end; f += buffer) for (long k = 0; k < buffer; k += 32) { long at = 0; while (at < 32) { const long g = f + k + at; const int left = (int)std::min(32 - at, g < begins ? std::min(32 - at, begins - g) : 32 - at); if (g < begins) { y.insert(y.end(), (size_t)left * 2, 0.f); at += left; continue; } const int m = toPoint((int)at, left); const double nb = b0 + begins * bps / 48000; const auto since = [&](long q) { return Since{(q - begins) / 48000., b0 + q * bps / 48000 - nb}; };
            const Since a = since(g), z = since(g + m); if (!on) { v.begin(a, s, bps, hz, sineWave); was = e.at(a); on = true; } float t[16]; v.run(a, z, s, bps, hz, sineWave, t, 2 * m); const float to = e.at(z, {.4, .4 * bps}); for (int i = 0; i < 2 * m; i++) y.push_back(t[i] * (was + (to - was) * (float)(i + 1) / (float)(2 * m))); was = to; at += m; } }
    y.resize(90000); return y; };
  const auto a = song(32); bool same = true; for (int n : {64, 128, 512, 1024}) same &= song(n) == a; double e = 0; for (float v : a) e += v * v; check(same && e > 100, "buffers of 32, 64, 128, 512 and 1024 give the same bits, also of a note that begins between two control points");
}

// ---- 8. what it costs
static void cost() {
  Trace c[4]; for (int i = 0; i < 4; i++) { Shape s = someCurve(12); c[i].draw(s); } Envelope e[3]; for (auto &x : e) x = someEnvelope(); Turning l[4]; for (int i = 0; i < 4; i++) l[i].len = BEATS[6 + i], l[i].smooth = .2f; double best = 1e9; float sum = 0; const double bps = 2.9;
  for (int go = 0; go < 7; go++) { timespec a, b; clock_gettime(CLOCK_THREAD_CPUTIME_ID, &a); for (int p = 0; p < 6000; p++) for (int v = 0; v < 8; v++) { const Since t{p / 6000. + v * .013, (p / 6000. + v * .013) * bps}; for (int i = 0; i < 4; i++) sum += l[i].at(c[i], l[i].turns(t, t.b, bps), bps); for (int i = 0; i < 3; i++) sum += e[i].at(t); } clock_gettime(CLOCK_THREAD_CPUTIME_ID, &b); best = std::min(best, (double)(b.tv_sec - a.tv_sec) + (b.tv_nsec - a.tv_nsec) * 1e-9); }
  check(best < .008 && std::isfinite(sum), "four LFOs of twelve points and three envelopes for eight voices, a second of them: share of one core", best * 100, .8, " %");
  double worst = 0; { timespec a, b; const auto hz = [&](const Since &t) { return 55 * std::exp2(l[0].at(c[0], l[0].turns(t, t.b, bps), bps)); }; double s = 0; clock_gettime(CLOCK_THREAD_CPUTIME_ID, &a); for (int i = 0; i < 100; i++) s += turnsBetween({0, 0}, {40 + i * .001, 116}, 48000, hz); clock_gettime(CLOCK_THREAD_CPUTIME_ID, &b); worst = ((double)(b.tv_sec - a.tv_sec) + (b.tv_nsec - a.tv_nsec) * 1e-9) / 100; check(worst < .0002 && s > 0, "a jump forty seconds into a note whose pitch an LFO bends, once", worst * 1000, .2, " ms"); }
}

int main(int argc, char **argv) {
  sofar(); void (*const part[])() = {envelopes, leaps, curves, grid, restarts, clocks, slide, cuts, cost}; const int only = argc > 1 ? std::atoi(argv[1]) : 0; for (int i = 0; i < 9; i++) if (!only || only == i + 1) part[i]();
  printf("%s  curves: %d wrong, %.1f s\n", fails ? "FAIL" : "pass", fails, sofar()); return fails > 0;
}
