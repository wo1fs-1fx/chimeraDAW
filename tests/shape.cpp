// The shape of a finished song (engine/shape.h): is a song whose parts are known cut where they change, are they called what they are, and does its energy go up and down where it should? Offline, no audio device.
//   ./shape                a made-up song            ./shape FILE.wav       says what it finds in a file of yours
#include "../engine/shape.h"
using namespace ch;
static int fails = 0; static void check(bool ok, const char *what, double a = 0, double b = 0, const char *unit = "") { printf("%s  shape: %s", ok ? "pass" : "FAIL", what); if (a || b) printf("  (%.5g%s, expected %.5g)", a, unit, b); puts(""); fails += !ok; }
static const int SR = 24000;          // what the app reads such a file at (host/shape.mm): the beats and the low end are all there, and it is half the work
// a: a part of a made-up song. beat, bass, pad: how loud each of them is at its start and at its end
struct Bit { uint8_t kind; int bars; float beat[2], bass[2], pad[2]; };
static Sample song(const std::vector<Bit> &v, double bpm, double first) {
  int bars = 0; for (auto &q : v) bars += q.bars; const double beat = SR * 60 / bpm; const int n = (int)(first * SR + bars * 4 * beat) + SR / 2; Sample s; s.sr = SR; s.l.assign((size_t)n, 0.f); Rng g(11); int at = 0;
  for (auto &q : v) { for (int b = 0; b < q.bars; b++) { const float t = (b + .5f) / q.bars, D = q.beat[0] + (q.beat[1] - q.beat[0]) * t, B = q.bass[0] + (q.bass[1] - q.bass[0]) * t, A = q.pad[0] + (q.pad[1] - q.pad[0]) * t; const double a = first * SR + (at + b) * 4 * beat; auto put = [&](double from, int len, auto f) { for (int i = 0; i < len; i++) { const long j = (long)from + i; if (j >= 0 && j < n) s.l[(size_t)j] += f(i / (double)SR); } };
      for (double k : {0., 2.5}) put(a + k * beat, 5000, [&](double x) { return D * .8f * (float)(std::sin(DTAU * (48 * x + 70 * (1 - std::exp(-x * 38)) / 38)) * std::exp(-x * 9)); }); for (double k : {1., 3.}) { float lp = 0; put(a + k * beat, 3500, [&](double x) { const float w = g.bi(); lp += (w - lp) * .5f; return D * (float)((.6 * (w - lp) + .5 * std::sin(DTAU * 190 * x)) * std::exp(-x * 22)); }); } for (int k = 0; k < 8; k++) { float was = 0; put(a + k * .5 * beat, 700, [&](double x) { const float w = g.bi(), o = (w - was) * .2f * std::max(D, A * .5f) * (float)std::exp(-x * 160); was = w; return o; }); }
      const int bar = (int)(4 * beat); put(a, bar, [&](double x) { return B * .4f * (float)std::sin(DTAU * 43.65 * x); }); put(a, bar, [&](double x) { return A * .12f * (float)(std::sin(DTAU * 220 * x) + std::sin(DTAU * 261.6 * x) + std::sin(DTAU * 329.6 * x)); }); } at += q.bars; }
  s.r = s.l; return s;
}
static bool wav(const char *path, Sample &s) {          // 16-bit or floats, which is what this app writes
  FILE *f = fopen(path, "rb"); if (!f) return false; std::vector<uint8_t> d; { uint8_t b[65536]; size_t k; while ((k = fread(b, 1, sizeof b, f)) > 0) d.insert(d.end(), b, b + k); } fclose(f); if (d.size() < 44 || memcmp(d.data(), "RIFF", 4)) return false; size_t p = 12; int ch = 2, bits = 16; double sr = 48000;
  while (p + 8 <= d.size()) { uint32_t z; memcpy(&z, &d[p + 4], 4); if (!memcmp(&d[p], "fmt ", 4)) { uint16_t c, b2; uint32_t r; memcpy(&c, &d[p + 10], 2); memcpy(&r, &d[p + 12], 4); memcpy(&b2, &d[p + 22], 2); ch = c; sr = r; bits = b2; } else if (!memcmp(&d[p], "data", 4)) { const size_t by = (size_t)bits / 8, n = std::min<size_t>(z, d.size() - p - 8) / (by * (size_t)ch); s.sr = sr; s.l.resize(n); s.r.resize(n); for (size_t i = 0; i < n; i++) for (int c = 0; c < 2; c++) { const uint8_t *q = &d[p + 8 + (i * (size_t)ch + (size_t)std::min(c, ch - 1)) * by]; float v = 0; if (bits == 32) memcpy(&v, q, 4); else if (bits == 24) { int32_t x = q[0] | q[1] << 8 | (int8_t)q[2] << 16; v = x / 8388608.f; } else { int16_t x; memcpy(&x, q, 2); v = x / 32768.f; } (c ? s.r : s.l)[i] = v; } return n > 0; } p += 8 + z + (z & 1); } return false;
}
static float mean(const std::vector<float> &e, int from, int n) { float a = 0; for (int i = from; i < from + n && i < (int)e.size(); i++) a += e[(size_t)i]; return a / std::max(1, n); }

int main(int argc, char **argv) {
  if (argc > 1) { Sample s; if (!wav(argv[1], s)) { printf("FAIL  shape: could not read %s\n", argv[1]); return 1; } const Outline o = outlineOf(s); printf("%s\n  %.3f BPM (%.2f), bar 1 at %.3f s\n", argv[1], o.bpm, o.sure, o.start); int at = 0; for (auto &p : o.parts) { printf("  %-10s %3d bars  kind %d  energy %.2f to %.2f\n", p.name.c_str(), p.bars, p.kind, mean(o.e, at, std::min(2, p.bars)), mean(o.e, at + p.bars - std::min(2, p.bars), std::min(2, p.bars))); at += p.bars; } return 0; }
  // a song as they go: its parts, in order
  const std::vector<Bit> A = {{K_CALM, 16, {0, 0}, {0, 0}, {.5, .6}}, {K_BUILD, 8, {.25, .6}, {0, 0}, {.6, 1}}, {K_DROP, 32, {1, 1}, {1, 1}, {.6, .6}}, {K_BREAK, 16, {0, 0}, {0, 0}, {.7, .6}}, {K_BUILD, 8, {.25, .6}, {0, 0}, {.6, 1}}, {K_DROP, 32, {1, 1}, {1, 1}, {.8, .8}}, {K_CALM, 8, {.2, .15}, {0, 0}, {.4, .2}}};
  struct T { double bpm, first; const char *what; }; for (const T &t : {T{174, .12, "174 BPM"}, T{128, .0, "128 BPM, from its first frame on"}, T{140, 1.3, "140 BPM, late"}}) {
    const Outline o = outlineOf(song(A, t.bpm, t.first)); char w[200]; auto say = [&](const char *x) { snprintf(w, sizeof w, "%s: %s", t.what, x); return w; }; check(std::fabs(o.bpm - t.bpm) < .02, say("its tempo"), o.bpm, t.bpm, " BPM"); int all = 0; for (auto &p : o.parts) all += p.bars; check(std::abs(all - 120) <= 1 && (int)o.e.size() == all, say("as many bars as it has, and a number for each"), all, 120);
    // where the parts begin: every change of the song is one of the found ones, on the bar, and what lies between is of the same kind
    int at = 0, bad = 0, wrong = 0; for (auto &q : A) { int a = 0; bool cut = !at; for (auto &p : o.parts) { cut |= a == at; if (a < at + q.bars && a + p.bars > at) wrong += p.kind != q.kind; a += p.bars; } bad += !cut; at += q.bars; } check(!bad, say("it is cut where its parts change, on the bar"), bad, 0, " missed"); check(!wrong, say("and each of them is what it is: intro, build, drop, break, outro"), wrong, 0, " wrong");
    check(mean(o.e, 24, 32) > .9 && mean(o.e, 80, 32) > .9, say("in the drops the most is going on"), mean(o.e, 24, 32), 1); check(mean(o.e, 56, 16) < .5 && mean(o.e, 0, 16) < .5, say("in the break and in the intro far less"), mean(o.e, 56, 16), .4); check(o.e[23] - o.e[16] > .1 && o.e[79] - o.e[72] > .1, say("and in the builds it climbs"), o.e[23] - o.e[16], .2);
  }
  // a break that is as loud as the drop, and has no low end: it is one all the same
  { std::vector<Bit> B = A; B[3] = {K_BREAK, 16, {0, 0}, {0, 0}, {2.6f, 2.6f}}; const Outline o = outlineOf(song(B, 174, .12)); check(o.e.size() > 100 && mean(o.e, 57, 14) < mean(o.e, 24, 32) - .15, "a break that is as loud as the drop but has no low end: less is going on in it", o.e.size() > 100 ? mean(o.e, 57, 14) : 0, .75); }
  // one loop for three minutes: nothing changes, so there is nothing to find, and it is cut every sixteen bars
  { const Outline o = outlineOf(song({{K_DROP, 96, {1, 1}, {1, 1}, {.6, .6}}}, 174, .12)); bool same = !o.parts.empty(); for (auto &p : o.parts) same &= p.kind == K_DROP; float lo = 1, hi = 0; for (size_t i = 0; i + 1 < o.e.size(); i++) lo = std::min(lo, o.e[i]), hi = std::max(hi, o.e[i]); check(same && hi - lo < .1, "a loop that goes round for three minutes is one long drop with a flat line", hi - lo, 0); }
  // nothing in it with a beat
  { Sample s; s.sr = SR; s.l.assign(SR * 20, 0.f); s.r = s.l; check(outlineOf(s).parts.empty(), "silence has no shape"); Rng g(3); float lp = 0; for (float &v : s.l) { lp += (g.bi() - lp) * .01f; v = lp; } s.r = s.l; const Outline o = outlineOf(s); check(o.sure < .2f || o.parts.empty(), "and of a hiss I am not sure", o.sure, 0); }
  // the same song twice is the same shape
  { const Sample s = song(A, 174, .12); const Outline a = outlineOf(s), b = outlineOf(s); check(a.e == b.e && a.parts.size() == b.parts.size(), "heard twice, it says the same twice"); }
  printf(fails ? "\nshape: %d failed\n" : "\nshape: all passed\n", fails); return fails != 0;
}
