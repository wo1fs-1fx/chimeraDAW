// The clock for other gear: drum machines, synths, effects. Twenty-four ticks a beat, start and stop, each with the moment on the Mac's clock it belongs to. It only looks at the engine, so the song
// neither knows nor cares who follows it. After every buffer the engine says where it is. When that is heard follows from how many frames there have been, for those go by evenly, while the calls that
// ask for them come a little late now and then. No port and no thread in here: host/pulse.mm has those, and tests/pulse.cpp asks it by itself.
#pragma once
#include "engine.h"
#include <deque>

namespace ch {
// Where the song is at the end of a buffer: which frame and which beat that is, how fast it goes and how far into its section. at: when the buffer was begun, in seconds. n: how long it is
struct SongAt { int64_t frame = 0; double at = 0, beat = 0, bpm = 174, into = 0; int n = 512; bool still = false; };
inline SongAt songAt(const Engine &e) { const auto R = std::memory_order_relaxed; const Engine::View &v = e.view; SongAt p; for (int i = 0; i < 64; i++) { const uint32_t a = e.rounds.load(std::memory_order_acquire); if (!(a & 1)) { p = {(int64_t)v.frames.load(R), v.host.load(R) * e.tick2s, v.beat.load(R), v.bpm.load(R), v.into.load(R), v.block.load(R), v.still.load(R) != 0}; std::atomic_thread_fence(std::memory_order_acquire); if (e.rounds.load(R) == a) return p; } usleep(100); } return SongAt{-1}; }

// The moment of a frame. Every buffer says one, and none of them says it exactly. What is much too late is not believed, unless it stays so: then there was a gap, and everything after it is later
struct EvenTime { double sr = 48000, d = 0; int seen = 0, odd = 0; double of(double frame) const { return d + frame / sr; }
  void hear(const SongAt &p) { const double x = p.at - (double)(p.frame - p.n) / sr, e = x - d; if (!seen || std::fabs(e) > .05) { d = x; seen = 1; odd = 0; return; } if (std::fabs(e) > .003 && seen > 8) { if (++odd > 5) { d = x; seen = 1; odd = 0; } return; } odd = 0; d += e * std::max(1. / ++seen, std::min(.2, p.n / sr / .7)); } };

struct Ticks {
  static constexpr int BEAT = 24, BAR = 4 * BEAT, FOUR = 4 * BAR; static constexpr uint8_t TICK = 0xF8, START = 0xFA, STOP = 0xFC;
  struct Event { double at; uint8_t what; };
  EvenTime even; bool on = false;          // on: the gear plays
  explicit Ticks(double rate = 48000) { even.sr = rate; }

  // As often as somebody looks. If buffers went by in between, they are one piece
  void hear(const SongAt &p) {
    if (p.frame < 0 || p.frame == was.frame) return; if (was.frame < 0 || p.frame < was.frame || p.beat <= was.beat) { list.clear(); begun = false; was = p; was.frame -= p.n; was.beat -= p.n / even.sr * p.bpm / 60; was.into = p.into - (p.beat - was.beat); b = -1; }
    even.hear(p); if (++heard < SURE) list.clear(); const double turn = p.beat - p.into; Piece q = {was.beat, p.beat, turn, p.bpm, (double)was.frame, (double)p.frame, p.still};
    if (turn > was.beat + 1e-9 && turn < p.beat && !p.still) { Piece o = q; const double all = q.f1 - q.f0, f = q.f0 + clampv((turn - q.b0) * 60 / (was.still == p.still ? was.bpm : p.bpm) * even.sr, 0., all); o.b1 = turn; o.f1 = f; o.still = was.still; o.top = was.beat - was.into; list.push_back(o); q.b0 = turn; q.f0 = f; }          // it turned into this section in the middle of the buffer
    list.push_back(q); was = p; while (list.size() > 512) list.pop_front();
  }

  // Everything that is due until a little after now, in its order. late: how many seconds after a frame was asked for it is heard, and whatever somebody wants the gear to come earlier or later
  void take(double now, double late, std::vector<Event> &out) {
    if (was.frame < 0 || heard < SURE) return; if (now - even.of((double)was.frame) > .3) { if (on) put(out, now, STOP); on = begun = false; list.clear(); b = -1; return; }          // nobody makes any sound: the app rests, or the speakers are gone
    for (int guard = 0; guard < 4000; guard++) {
      const bool ahead = list.empty(); if (ahead && b < 0) return; const Piece &p = ahead ? now_ : list.front(); auto when = [&](double x) { return x >= p.b0 - 1 && x <= p.b1 && p.b1 > p.b0 ? even.of(p.f0 + (x - p.b0) / (p.b1 - p.b0) * (p.f1 - p.f0)) + late : even.of(p.f1) + (x - p.b1) * 60 / p.bpm + late; };
      if (!ahead && !begun) {          // a new piece: does the song go on in it as it did, does it stand still, or is it somewhere else now?
        const double t = when(p.b0); if (t > now + KNOWN) return; begun = true; const bool first = b < 0; if (first) { b = p.b0; if (now - t > .02) b += (now - t) * p.bpm / 60; if (!p.still) b = p.top + std::ceil((b - p.top) * BEAT - 1e-3) / BEAT; }          // the first of all: nothing is made up for
        if (p.still) { if (on) put(out, t, STOP, now); on = false; wait = 0; }
        else if (first) wait = 0;
        else if (now_.still || std::fabs(p.top - now_.top) > 1e-6) { const double c = p.top + std::ceil((p.b0 - p.top) * BEAT - 1e-3) / BEAT, k = std::round((c - p.top) * BEAT), sent = std::round((b - c) * BEAT); b = sent > 0 && !((int64_t)k % FOUR == 0 && (!on || count % FOUR != (int64_t)sent % FOUR)) ? c + sent / BEAT : c; }          // the ticks lie on the beats of this section. What has gone out ahead of time counts, unless the gear has to begin just there
        now_ = p;
      }
      if (!ahead && b >= p.b1 - 1e-9) { list.pop_front(); begun = false; continue; }
      const double t = when(b), bars = (b - p.top) / 4; if (t > now + (!ahead ? KNOWN : late > 0 && !p.still && std::fabs(bars - std::round(bars)) < .004 ? 0 : AHEAD)) return; const double gone = now - t; if (gone > .25) { if (on) put(out, now, STOP); on = false; b += std::ceil(gone * p.bpm / 60 * BEAT) / BEAT; continue; }          // the Mac was asleep
      if (!p.still) { const int64_t k = std::llround((b - p.top) * BEAT);
        // It begins where four bars of the section begin, and nowhere else, so whatever it plays fits: patterns of one, two or four bars. A section that begins out of step with it takes it along. If the song has been moved by less than a bar, the next bar takes it along, and in a cycle that never gets to where four bars begin, any bar will do
        const bool line = k >= 0 && k % FOUR == 0; if (line ? !on || count % FOUR != 0 : k % BAR == 0 && (on ? count % BAR != 0 : wait > FOUR)) { if (on) put(out, t - .004, STOP, now); put(out, t - .002, START, now); on = true; count = 0; } wait = on ? 0 : wait + 1; }
      put(out, t, TICK, now); if (on) count++; b += 1. / BEAT;
    }
  }
private:
  // b0 to b1: from which beat to which, f0 to f1: the same in frames, top: the beat its section began at
  struct Piece { double b0 = 0, b1 = 0, top = 0, bpm = 174, f0 = 0, f1 = 0; bool still = true; };
  static constexpr double KNOWN = .06, AHEAD = .012; static constexpr int SURE = 12; std::deque<Piece> list; Piece now_; SongAt was{-1}; double b = -1, last = -1e9; int64_t count = 0; int wait = 0, heard = 0; bool begun = false;          // KNOWN: how long ahead of its time something is sent that is in a buffer already. AHEAD: and something that isn't yet, where the song is taken to go on as it does; three times as long as host/pulse.mm sleeps. Only at a bar, where another section may begin, it waits for the news as long as it can. SURE, heard: how many buffers it takes until it is known well enough when they come. now_: the piece that is being played. b: the next tick. count: how many the gear has had since it began. begun: the piece at the front has been looked at
  void put(std::vector<Event> &out, double at, uint8_t what, double now = -1e9) { last = std::max({at, now, last + .0005}); out.push_back({last, what}); }          // one after the other, as they go down the wire
};
}  // namespace ch
