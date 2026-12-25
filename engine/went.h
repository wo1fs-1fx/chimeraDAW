// Where the song was, written down while it plays. Whoever keeps a sound has to know where on the song's line it belongs: what was
// sung into a microphone (host/ears.mm), and the last two minutes of the mix (host/memory.mm).
//
// The audio thread adds a line only when something is no longer as the last line says: the song jumped or went round, stood still, came to
// another section, or its tempo moved. Between two lines everything runs on at the same pace. One thread of the host's takes them out.
#pragma once
#include "heads.h"
#include "song.h"

namespace ch {
// At frame f of the engine the clock said `beat`, and the song was at p on its line (1e12: it stood still), in the section uid, which begins at s0. Both go on by bpf beats a frame.
// lag: how much later than that, in frames, it comes out of the speakers' end of the engine. cut: the song came here by a jump. lap: which time round this is
struct Went { int64_t f = 0; double beat = 0, p = 1e12, bpf = 0, s0 = 0; int uid = 0, lag = 0; uint32_t lap = 0; bool cut = false, still = true; double at(double g) const { return p + (g - (double)f) * bpf; } double clock(double g) const { return beat + (g - (double)f) * bpf; } };

struct Trail {
  Spsc<Went, 2048> q; std::atomic<bool> on{false}; std::atomic<uint32_t> lost{0}; Went last; bool any = false;          // on: somebody wants it. lost: lines there was no room for
  void note(const Timeline &t, const Conductor &s, int64_t f0, int lag) {
    if (!on.load(std::memory_order_relaxed)) { any = false; return; }
    for (int i = 0; i < t.lines; i++) {
      const Line &l = t.line[i]; Went w; w.f = f0 + l.f; w.beat = t.beatAt(l.f); w.still = !(l.p < 1e9); w.p = w.still ? 1e12 : l.p; w.bpf = l.bpf; w.s0 = l.s0; w.lap = l.lap; w.cut = l.cut; w.lag = lag;
      auto near = [&](double a, double b) { return std::fabs(a - b) < .02 * l.bpf; }; const double e = (double)(w.f + l.n);
      if (any && w.still == last.still && w.lag == last.lag && near(last.clock((double)w.f), w.beat) && near(last.clock(e), w.clock(e)) && (w.still || (w.lap == last.lap && w.s0 == last.s0 && near(last.at((double)w.f), w.p) && near(last.at(e), w.at(e))))) continue;
      w.uid = s.sec[s.cur].uid; for (int k = 0; k < s.n; k++) if (s.at0[k] == l.s0) w.uid = s.sec[k].uid;
      if (!q.push(w)) lost.fetch_add(1, std::memory_order_relaxed); last = w; any = true;
    }
  }
};
}  // namespace ch
