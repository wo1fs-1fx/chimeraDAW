// The song runs itself. It is a ring of sections; the conductor walks round it for ever and nothing on this list can
// stop the clock: jumps, holds, longer or shorter sections and new letters all land on a beat or a bar of the same count.
#pragma once
#include "core.h"

namespace ch {

enum Kind { K_CALM, K_BUILD, K_DROP, K_BREAK };
enum Hand { HAND_CUT, HAND_DIP, HAND_GLIDE };          // how a section gives way to the next (the hand-offs of Sentinel's Score station, MIT)
enum Lead { LEAD_RISER = 1, LEAD_ROLL = 2, LEAD_REV = 4, OPEN_IMPACT = 8, OPEN_SUB = 16, OPEN_DOWN = 32, OPEN_LASER = 64, OPEN_HORN = 128 };
enum Quant { Q_BEAT, Q_BAR, Q_4BAR, Q_END };
constexpr int MAXSEC = 48;

struct Section {
  char name[20] = ""; int16_t bars = 8; uint8_t kind = K_CALM, hand = HAND_CUT, omen = 0, scale = 1; int8_t root = 5, fill = -1;
  int8_t letter[MAXHEADS]; float mac[MACROS], end[MACROS];                   // macros at its start and at its end
  int uid = 0;                               // its name tag: clips hold on to it when sections move
  float tempo = 1, tempoEnd = 1; uint8_t ramp = 0;                            // its own pace, as a share of the song's tempo: at its start and at its end. ramp: it gets there in its last so many bars; 0: all the way through
  Section() { for (auto &l : letter) l = -1; for (int i = 0; i < MACROS; i++) mac[i] = end[i] = .5f; }
};

// The song is also a line, like a tape laid out on a table: every section has its place on it, and clips are placed along it.
// The playhead is a beat count plus where the line was when we came in, so jumping into the middle of a section, or going
// round a cycle range, only moves that one number. Patterns, LFOs and clips all count from it and follow by themselves.
struct Conductor {
  bool stopped = false;                      // the playhead stands still while the clock runs on: whatever is asked for lands at once
  double at0[MAXSEC + 1] = {0, 32}; bool cyc = false; double c0 = 0, c1 = 16, jumpOff = 0, now = 0; bool pulled = false;       // at0: where each section starts on the line. c0, c1: the cycle range on it
  Section sec[MAXSEC]; int n = 1; int cur = 0, next = 0; bool follow = true; double start = 0, end = 32; uint32_t lap = 0;
  double over = 0, over0 = 0;                // beats a cycle has gone round by now: what travels along with the song travels on, and starts where the song is. over0: what that is after the next jump
  int jump = -1; double jumpAt = 1e30; float mac[MACROS] = {.5f, .5f, .5f, .5f, .5f, .5f, .5f, .5f}, from[MACROS]; double fromAt = -1e30; float fromLen = 0;

  double len(int i) const { return std::max<int>(1, sec[i].bars) * 4.0; }
  int after(int i) const { return follow ? (i + 1) % std::max(1, n) : i; }
  // How fast this moment goes, as a share of the song's tempo. Worked out from the place in the section, like everything else, so a bounce swings the way you heard it
  double pace(double beat) const { const Section &s = sec[cur]; if (s.tempo == 1 && s.tempoEnd == 1) return 1; const double n = len(cur), d = clampv(beat - start, 0., n), from = s.ramp > 0 ? std::max(0., n - 4. * s.ramp) : 0, u = d <= from ? 0 : (d - from) / std::max(1e-9, n - from); return clampv((double)s.tempo + (s.tempoEnd - s.tempo) * u, .25, 2.); }
  void lay() { double p = 0; for (int i = 0; i < n; i++) { at0[i] = p; p += len(i); } at0[n] = p; }
  double pos(double beat) const { double d = beat - start; return d < len(cur) - 1e-9 ? at0[cur] + d : 1e12; }                   // beats along the line. A section cut shorter than where we are: off the line until it turns
  int find(double p) const { int i = 0; while (i + 1 < n && at0[i + 1] <= p + 1e-9) i++; return i; }
  bool wraps() const { if (!cyc) return false; double q = c1 - at0[cur]; return q > 1e-9 && q <= len(cur) + 1e-9 && start + q > now - 1e-9; }          // the range ends in this section, and we haven't passed it
  double turnAt() const { return wraps() ? std::min(end, start + c1 - at0[cur]) : end; }                  // where this section gives way, if nobody jumps
  void slide(double d) { start += d; end += d; fromAt += d; if (jumpAt < 1e29) jumpAt += d; }            // stopped: the song waits, so its place on the clock moves along
  double quantize(double beat, int q) const {                                // the next place a change may land
    if (stopped) return beat;
    double b = beat - start, e = turnAt(); if (q == Q_END) return e;
    double g = q == Q_BEAT ? 1 : q == Q_BAR ? 4 : 16, at = start + std::ceil((b - 1e-6) / g) * g; return std::min(at, e);
  }
  void plan() { next = jump >= 0 ? jump : wraps() ? find(c0) : cyc ? (cur + 1) % std::max(1, n) : after(cur); }
  // keep: whatever beat of the bar it lands on is the beat it goes on from, in the bar that was asked for. The groove doesn't trip
  void ask(int to, int q, double beat, double off = 0, bool keep = false) { if (to < 0 || to >= n) return; pulled = false; jump = to; jumpAt = quantize(beat, q); if (keep) off = std::floor(off / 4 + 1e-6) * 4 + std::fmod(std::max(0., jumpAt - start), 4.); jumpOff = clampv(off, 0., len(to) - 1. / 64); plan(); }
  void cycle(bool on, double a, double b, int q, double beat) {              // a range to go round. Outside it, we go to its start
    if (pulled && jump >= 0) { jump = -1; jumpAt = 1e30; } pulled = false;                                 // a jump into the last range you marked, not made yet: forget it
    cyc = on && b > a + 1. / 64; c0 = clampv(a, 0., std::max(0., at0[n] - 1. / 32)); c1 = clampv(b, c0 + 1. / 32, at0[n]); now = beat; plan(); if (!cyc || stopped) return; double p = pos(beat); if (p < c0 - 1e-6 || p >= c1 - 1e-6) { int s = find(c0); if (s == cur && jump < 0 && p < c0) return; ask(s, q, beat, c0 - at0[s]); pulled = true; }
  }
  double boundary() const { return jump >= 0 ? std::min(jumpAt, turnAt()) : turnAt(); }
  bool leads() const { return (follow || cyc || jump >= 0) && std::fabs(boundary() - end) < 1e-6; }        // we are about to reach this section's real end
  // Step into the next section at exactly `at`. Returns true when it is a different one (a held section just goes round).
  bool turn(double at) {
    int was = cur; bool jumped = jump >= 0 && at >= jumpAt - 1e-9, round = !jumped && wraps() && at >= start + c1 - at0[cur] - 1e-9; double off = 0; int to = jumped ? jump : round ? find(c0) : cyc ? (cur + 1) % std::max(1, n) : after(cur); if (jumped) off = jumpOff; else if (round) off = c0 - at0[to]; if (jumped) { jump = -1; jumpAt = 1e30; over = over0; over0 = 0; } else if (round) over += c1 - c0; else if (to == was) over += len(was); else if (!cyc) over = 0;
    for (int i = 0; i < MACROS; i++) from[i] = mac[i]; fromAt = at; fromLen = sec[was].hand == HAND_GLIDE && !jumped ? 8.f : 0.06f;
    if (!jumped && (round || to <= was)) lap++;                              // every pass rolls its own dice, also round a cycle or in a section you hold
    cur = to; start = at - off; end = start + len(cur); now = at; plan(); return cur != was || jumped;
  }
  void macros(double beat) {
    const Section &s = sec[cur]; float u = clampv((float)((beat - start) / (end - start)), 0.f, 1.f), g = clampv((float)((beat - fromAt) / std::max(fromLen, 1e-3f)), 0.f, 1.f); g = g * g * (3 - 2 * g);
    for (int i = 0; i < MACROS; i++) { float v = lerpf(s.mac[i], s.end[i], u); mac[i] = lerpf(from[i], v, g); }
  }
};

}  // namespace ch
