// Everything that listens to a sample, on thousands of sounds of awkward lengths: silence, clicks on the very last frame, noise, a single frame, a note cut off in the middle.
// Built with the memory checker, so reading one number too far stops it.      ./listen [seed] [files to listen to as well are in tests/run.sh]
#include "../engine/listen.h"
#include "../engine/seq.h"
#include <cstdio>
#include <thread>
#include <atomic>
using namespace ch;
int main(int argc, char **argv) {
  const int T = 8, EACH = 260; std::atomic<int> done{0}, wrong{0}, hits{0}, ears{0}, looks{0}, notes{0}, off{0}; std::vector<std::thread> t; const uint32_t seed = argc > 1 ? (uint32_t)std::atoi(argv[1]) : 1;
  for (int w = 0; w < T; w++) t.emplace_back([&, w] {
    Rng g(seed * 1000 + (uint32_t)w); for (int k = 0; k < EACH; k++) {
      static const int ODD[] = {1, 2, 31, 32, 33, 255, 256, 257, 1023, 1024, 1025, 1279, 1280, 1281, 2047, 2048, 8191, 8192, 8193}; int n = k < 19 ? ODD[k] : k % 3 == 0 ? 1 + (int)(g.uni() * 5000) : k % 3 == 1 ? 1024 + 256 * (int)(g.uni() * 60) + (int)(g.uni() * 3) - 1 : 4000 + (int)(g.uni() * 90000);
      Sample s; s.sr = k % 5 ? 48000 : 44100; s.l = std::vector<float>((size_t)n); s.r = std::vector<float>((size_t)n); const int kind = (int)(g.uni() * 7), every = 1500 + (int)(g.uni() * 9000); const double w = .01 + g.uni() * .2, tau = 300 + g.uni() * 4000;       // the length exactly, so there is nothing after it to land on
      for (int i = 0; i < n; i++) { float v = kind == 0 ? 0 : kind == 1 ? .4f * std::sin(i * .031f) : kind == 2 ? g.bi() * .5f : kind == 3 ? g.bi() * .7f * std::exp(-(i % 6000) / 900.f) : kind == 6 ? (float)(.4 * std::sin(i * w) * std::exp(-(i % every) / tau)) : 0; s.l[(size_t)i] = v; s.r[(size_t)i] = v * .8f; }
      if (kind == 4 || kind == 5) for (int c = 0; c < 6; c++) { int a = c == 0 ? n - 1 - (int)(g.uni() * std::min(n, 1400)) : c == 1 ? n - 1 : (int)(g.uni() * n); for (int i = std::max(0, a); i < n; i++) { float v = g.bi() * std::exp(-(i - a) / 160.f); s.l[(size_t)i] += v; s.r[(size_t)i] += v; } }
      Hits h = findHits(s); for (size_t i = 0; i < h.at.size(); i++) if (h.at[i] < 0 || h.at[i] >= n || (i && (h.at[i] <= h.at[i - 1] || h.at[i] > n - s.sr * .019))) wrong++; hits += (int)h.at.size(); double b = tempoFromHits(h, s.sr); if (!std::isfinite(b)) wrong++; Key q = findKey(s); if (q.root < -1 || q.root > 11 || !std::isfinite(q.sure)) wrong++; if (!std::isfinite(loudness(s))) wrong++;
      for (int d : {1, 7, 64, 1024}) { auto p = picture(s, d); auto r = picture(s, d, n / 3, n / 2 + 5); if (p.empty() || r.size() > p.size() + 4) wrong++; } Kit c = kitFrom(s, h); for (int z : c.best) if (z >= (int)h.at.size()) wrong++; drumness(s);
      static const double TEMPO[] = {0, 174, 20, 999, 87.3, 60}; for (int z = 0; z < (n < 9000 ? 6 : 1); z++) { const Ear e = earOf(s, h, TEMPO[(k + z) % 6]); bool ok = e.ok == (n >= 64); if (e.ok) { const size_t B = e.all.size(); int counted = 0; ok &= B >= 1 && B <= 128 && e.low.size() == B && e.high.size() == B && e.hits.size() == B && std::isfinite(e.level) && e.level < 12 && e.note >= -1 && e.note < 1200 && e.sits >= 0 && e.sits <= 1 && e.wide >= 0 && e.wide <= 1 && e.first >= 0 && e.first * s.sr <= n; for (float v : e.band) ok &= v >= -90 && v < .01f;
          for (const std::string *q : {&e.all, &e.low, &e.high, &e.hits}) for (char c : *q) ok &= (c >= '0' && c <= '9') || (c >= 'a' && c <= 'z'); for (char c : e.hits) counted += c <= '9' ? c - '0' : c - 'a' + 10; ok &= counted <= (int)h.at.size(); } if (!ok) ears++; looks++; }
      kindOf(k % 2 ? "some loop 174" : "x", s, h); done++; }
    for (int k = 0; k < 12; k++) { const double f = 32 * std::pow(2., g.uni() * 1.85), sr = k % 4 ? 48000 : 44100, cents = std::fmod(1200 * std::log2(f / 440) + 6900 + 12000, 1200); const int n = (int)(sr * (.4 + g.uni() * 2)); Sample s; s.sr = (int)sr; s.l.resize((size_t)n); s.r.resize((size_t)n); for (int i = 0; i < n; i++) { const double p = TAU * f * i / sr; s.l[(size_t)i] = s.r[(size_t)i] = (float)(.5 * std::sin(p) + (k % 3 ? .2 * std::sin(2 * p + 1) + .1 * std::sin(3 * p) : 0) + (k % 3 == 2 ? .03 * g.bi() : 0)); }
      const Ear e = earOf(s, findHits(s), 174); double d = std::fabs(e.note - cents); d = std::min(d, 1200 - d); if (!e.ok || d > 15 || e.sits < .5f) { off++; printf("      %.2f Hz (%.0f cents) was heard as %.0f, %.0f%% of the time\n", f, cents, e.note, e.sits * 100); } notes++; } });
  for (auto &x : t) x.join(); printf("%s  listening to %d awkward sounds: every hit is inside its sound, in order, and none is the file ending  (%d hits)\n", wrong ? "FAIL" : "pass", done.load(), hits.load());
  printf("%s  the closer look at them makes sense at every tempo  (%d looks, %d wrong)\n%s  and a bass note is heard as the note it is, to 15 cents  (%d of %d)\n", ears ? "FAIL" : "pass", looks.load(), ears.load(), off ? "FAIL" : "pass", notes.load() - off.load(), notes.load()); return wrong + ears + off > 0;
}
