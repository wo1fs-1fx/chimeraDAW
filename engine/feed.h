// What comes in at an input, on its way to a track, so that whoever sings hears themselves with the devices of that track on. The input's own thread writes into a ring (host/ears.h), and this reads
// behind it, as closely as it dares: every frame that lies between the two is one by which they hear themselves later. The input and the speakers go by clocks of their own, so how fast it reads is
// put right all the time, by far less than anybody hears. Nobody waits for anybody here.
//
// When the sound comes out of speakers, a microphone hears them, and what it hears comes out of them again: it howls. So this listens for that as well. When something stands still or swells the way a
// howl does, it goes quiet for a moment, a few times. If what comes in goes quiet with it every time, it was one, and it stays quiet.
#pragma once
#include <atomic>
#include <memory>
#include <time.h>
#include "clips.h"

namespace ch {
// What the two threads tell each other: it outlives the feed itself. In frame `frame` of the engine the frame `place` of the input was read (seq is odd while that is written). dry: how often there was nothing left. howl: it was one.
// loop: how long a sound is on its way from the speakers to the speakers, in seconds, which only the host knows
struct Word { std::atomic<uint32_t> seq{0}, dry{0}; std::atomic<double> place{0}; std::atomic<int64_t> frame{-1}; std::atomic<bool> howl{false}; std::atomic<float> loop{.06f}; };

struct Feed : Thing {
  static constexpr int HALF = Sinc::T / 2 + 1, HIST = 12; std::shared_ptr<void> keep;          // keep: whose ring it is. It stays for as long as this reads from it
  const float *d = nullptr; uint64_t cap = 0; int ch = 1, a = 0, b = 0; double sr = 48000;          // cap frames of ch channels, round and round. a, b: which of them is left and which is right
  const std::atomic<uint64_t> *w = nullptr; const std::atomic<double> *last = nullptr; const std::atomic<int> *step = nullptr;          // how many frames there have been so far, when the last of them came, and how many came with them
  bool same = false, guard = true, sure = false; static double now() { return 1e-9 * (double)clock_gettime_nsec_np(CLOCK_UPTIME_RAW); } double (*clock)() = now;          // same: the input and the speakers are one device, so the two never get out of step. guard: it could howl. sure: somebody has said that they wear headphones, so it is only doubted when it is very loud.
  std::vector<float> L, R; float g = 0; bool bye = false; bool silent() const { return !on || g < 1e-3f; }          // this buffer of it. bye: nobody wants it any more, and it fades away
  // at: the frame that is read next. spare: how many are to be left when a buffer has been read. low: the fewest that were left in the last half second. pace: by how much faster than its clock says it reads
  double at = 0, spare = 48, low = 1e30, pace = 0; bool on = false; double learn = 0, since = 0;
  std::shared_ptr<Word> say = std::make_shared<Word>(); std::atomic<uint32_t> &seq = say->seq, &dry = say->dry; std::atomic<double> &place = say->place; std::atomic<int64_t> &frame = say->frame; std::atomic<bool> &howl = say->howl; std::atomic<float> &loop = say->loop;
  void room(int most) { L.assign((size_t)most, 0.f); R.assign((size_t)most, 0.f); }

  void read(int n, double esr, int64_t f0) {
    std::fill(L.begin(), L.begin() + n, 0.f); std::fill(R.begin(), R.begin() + n, 0.f); const uint64_t W = w->load(std::memory_order_acquire); const double r0 = sr / esr, k = step->load(std::memory_order_relaxed), t = clock() - last->load(std::memory_order_relaxed);
    if (on && ((double)W - at > .5 * sr + 4 * k || (double)W < at - .5 * sr)) on = false;          /* one of the two has slept */ if (!on) { if (k <= 0 || (double)W < n * r0 + 4 * k + 2 * HALF) return; at = std::floor((double)W - n * r0 - 2 * k - HALF); on = true; learn = .2 * esr; low = 1e30; since = pace = 0; g = 0; }
    // It came only just now, and the next time it may come just too late: then it is counted as if it weren't there yet
    const double r = r0 * (1 + pace), left = (double)W - (at + n * r + HALF); low = std::min(low, left - (!same && t < .0015 ? k : 0)); since += n;
    if (learn > 0) { at += n * r; if ((learn -= n) > 0) return; at += std::floor(low - spare); learn = since = 0; low = 1e30; return; }          // the first fifth of a second it only watches how the two come together, and then steps as close as that lets it
    if (since >= esr / 2) { const double e = low - spare; pace = std::fabs(e) < (pace != 0 ? 2 : 12) ? 0 : clampv(e / (2 * sr), -.002, .002); since = 0; low = 1e30; }
    seq.fetch_add(1, std::memory_order_acq_rel); place.store(at, std::memory_order_relaxed); frame.store(f0, std::memory_order_relaxed); seq.fetch_add(1, std::memory_order_acq_rel);
    int m = n; if (left < 0) { m = (int)clampv(std::floor(((double)W - HALF - at) / r), 0., (double)n); if (m < n) { dry.fetch_add(1, std::memory_order_relaxed); spare = std::min(spare * 1.5 + 32, 2048.); } }          // nothing left: it fades out, waits for more, and stays further behind from now on
    auto aim = [&] { return bye || quiet || howl.load(std::memory_order_relaxed) ? 0.f : 1.f; }; float to = aim(); const int bit = (int)(.005 * esr); const float kg = 1 - std::exp(-1.f / (.003f * (float)esr)); const uint64_t M = cap - 1; const auto *tab = Sinc::get().t[Sinc::pick(r)]; const bool whole = r == 1 && at == std::floor(at);
    for (int i = 0; i < m; i++, at += r) {
      float x = 0, y = 0; if (whole) { const float *q = d + ((uint64_t)at & M) * (uint64_t)ch; x = q[a]; y = q[b]; } else { const double fl = std::floor(at); float f = (float)(at - fl) * Sinc::P; const int p = (int)f; f -= (float)p; const float *A = tab[p], *B = tab[p + 1]; const uint64_t z = (uint64_t)fl - (Sinc::T / 2 - 1); for (int j = 0; j < Sinc::T; j++) { const float v = A[j] + (B[j] - A[j]) * f, *q = d + ((z + (uint64_t)j) & M) * (uint64_t)ch; x += q[a] * v; y += q[b] * v; } }
      if (guard) { const double z = x * x + y * y; sum += z; top = std::max(top, z); if (++heard >= bit) { hear(sum / (2 * heard), top / 2); sum = top = heard = 0; to = aim(); } } g += (to - g) * kg; const float v = m < n && m - i < 48 ? g * (float)(m - i) / 48 : g; L[(size_t)i] = x * v; R[(size_t)i] = y * v;
    }
    if (m < n) g = 0;
  }

  // ---- does it howl? lv: how loud it was out there in the last quarter of a second, fifty times a second. When it is quiet here, that gets there after a moment that is always the same one, and it goes quiet there as well:
  // three times in a row after the same moment, and it was a howl. Somebody who plays ends a note now and then, too, but not every time just then. They are left in peace for a while, and then for longer and longer.
  // Only what is loud and nothing but one tone, as a howl is when it has grown up, is looked at again every two seconds
  double sum = 0, top = 0, four = 0, peak = 0, lv[HIST] = {0}, was = 0; int heard = 0, nth = 0, ln = 0, hold = 0, test = 0, fell = 0, first = 0, hits = 0, rest = 0, pause = 100, pure = 0; bool quiet = false; Rng dice{5};          // test: for how many two-hundredths of a second it has been quiet here. fell: since which of them it is quiet out there
  void hear(double p, double most) {
    if (howl.load(std::memory_order_relaxed)) return; four += p; peak = std::max(peak, most);
    if (quiet) {
      test++; if (p >= was * .126) fell = 0; else if (!fell) fell = test; const bool yes = fell && test - fell >= 3; if (!yes && test < 30 + (int)(loop.load(std::memory_order_relaxed) * 260)) return; quiet = false; ln = nth = 0; four = peak = 0;
      if (yes && fell > 1 && (!hits || std::abs(fell - first) <= 2)) { if (!hits++) first = fell; if (hits > 2) howl.store(true, std::memory_order_relaxed); } else { hits = 0; rest = pause; pause = std::min(pause * 2, 6000); } return;
    }
    if (++nth < 4) return; const double now = four / 4, db = 10 * std::log10(std::max(now, 1e-12)); pure = db > -12 && peak < 2.5 * now ? pure + 1 : 0; nth = 0; four = peak = 0; for (int i = 0; i + 1 < HIST; i++) lv[i] = lv[i + 1]; lv[HIST - 1] = db;
    if (rest > 0) { rest = std::min(rest, pure > HIST ? 100 : 6000) - 1; return; } if (++ln > 400) hits = 0; const int k = hits ? 5 : HIST; if (ln < k || db < (sure ? -9 : -36)) { hold = 0; return; }
    double lo = 1e9, hi = -1e9; bool up = true; for (int i = HIST - k; i < HIST; i++) { lo = std::min(lo, lv[i]); hi = std::max(hi, lv[i]); if (i > HIST - k) up &= lv[i] > lv[i - 1] - .7; } if (hi - lo >= 3 && !up) { hold = 0; return; } if (!hold) hold = 1 + (int)(dice.uni() * 8); if (--hold) return; quiet = true; was = now; test = fell = 0;          // a note that is held, or one that swells: not at once, but at some moment soon
  }
};
}  // namespace ch
