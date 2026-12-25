// The song runs itself. It is a ring of sections; the conductor walks round it for ever and nothing on this list can
// stop the clock: jumps, holds, longer or shorter sections and new letters all land on a beat or a bar of the same count.
#pragma once
#include "core.h"

namespace ch {

enum Kind { K_CALM, K_BUILD, K_DROP, K_BREAK };
enum Hand { HAND_CUT, HAND_DIP, HAND_GLIDE };          // how a section gives way to the next (the hand-offs of Sentinel's Score station, MIT)
enum Lead { LEAD_RISER = 1, LEAD_ROLL = 2, LEAD_REV = 4, OPEN_IMPACT = 8, OPEN_SUB = 16, OPEN_DOWN = 32, OPEN_LASER = 64, OPEN_HORN = 128 };
enum Quant { Q_BEAT, Q_BAR, Q_4BAR, Q_END, Q_8BAR, Q_16BAR, NQUANT };          // where something that was asked for by hand may land: on the next beat, on the next bar, on the next line of 4, 8 or 16 bars, or where this section ends
constexpr bool phrased(int q) { return q == Q_4BAR || q == Q_8BAR || q == Q_16BAR; }
enum Then : uint8_t { TH_NEXT, TH_SELF, TH_FIRST, TH_ANY, TH_OTHER, TH_ONE, NTHENS };          // what follows a section: the next one, itself, the first, any of them, any other, or one that was chosen
constexpr int MAXSEC = 48;

struct Section {
  char name[20] = ""; int16_t bars = 8; uint8_t kind = K_CALM, hand = HAND_CUT, omen = 0, scale = 1; int8_t root = 5, fill = -1;
  int8_t letter[MAXHEADS]; float mac[MACROS], end[MACROS];                   // macros at its start and at its end
  int uid = 0;                               // its name tag: clips hold on to it when sections move
  float tempo = 1, tempoEnd = 1; uint8_t ramp = 0;                            // its own pace, as a share of the song's tempo: at its start and at its end. ramp: it gets there in its last so many bars; 0: all the way through
  uint8_t times = 1, then = TH_NEXT, odds = 0, other = TH_NEXT; int to = 0, otherTo = 0;          // how often it plays (0: until somebody says that it may go on), and what follows then. In odds of a hundred cases it is the other one. to, otherTo: the name tag of a section that was chosen
  bool plain() const { return times == 1 && then == TH_NEXT && (!odds || other == TH_NEXT); }          // once, and then the next one, as it always was
  bool operator==(const Section &) const = default;
  Section() { for (auto &l : letter) l = -1; for (int i = 0; i < MACROS; i++) mac[i] = end[i] = .5f; }
};

// ---------------------------------------------------------------- what happens next
// The way through the sections. It is worked out from a number, the dice, and from how many sections have gone by, and from nothing else: nobody draws lots and nobody has to remember any. The same number
// makes the same way, here, on the ghost and in a bounce, and what comes in an hour can be said now.
// gone: how many sections have gone by. turns: how often this one has gone round by now. on: it may go on when this time is over, whatever it says
struct Path { int cur = 0, turns = 0; uint32_t gone = 0; bool on = false; bool operator==(const Path &) const = default; };
inline double lot(uint32_t dice, uint32_t gone, uint32_t k) { uint64_t x = ((uint64_t)dice << 32 | gone) + 0x9E3779B97F4A7C15ull * (k + 1); x = (x ^ x >> 30) * 0xBF58476D1CE4E5B9ull; x = (x ^ x >> 27) * 0x94D049BB133111EBull; return (double)((x ^ x >> 31) >> 11) * 0x1p-53; }          // 0 to 1, always the same for the same three
inline int follows(const Section *sec, int n, uint32_t dice, uint32_t gone, int i) {
  const Section &s = sec[i]; const bool b = s.odds > 0 && lot(dice, gone, 0) * 100 < s.odds; const int to = b ? s.otherTo : s.to, next = (i + 1) % n; const double u = lot(dice, gone, 1);
  switch (b ? s.other : s.then) { case TH_SELF: return i; case TH_FIRST: return 0; case TH_ANY: return std::min(n - 1, (int)(u * n)); case TH_OTHER: if (n > 1) { const int k = std::min(n - 2, (int)(u * (n - 1))); return k + (k >= i); } break; case TH_ONE: for (int k = 0; k < n; k++) if (sec[k].uid == to) return k; /* it is gone */ break; default: break; } return next;
}
inline bool rounds(const Section &s, const Path &p) { return !p.on && (!s.times || p.turns + 1 < s.times); }          // it plays at least once more
inline Path onward(const Section *sec, int n, uint32_t dice, Path p) { if (rounds(sec[p.cur], p)) p.turns++; else p = {follows(sec, n, dice, p.gone, p.cur), 0, p.gone + 1, false}; return p; }          // one step along it

// The song is also a line, like a tape laid out on a table: every section has its place on it, and clips are placed along it.
// The playhead is a beat count plus where the line was when we came in, so jumping into the middle of a section, or going
// round a cycle range, only moves that one number. Patterns, LFOs and clips all count from it and follow by themselves.
struct Conductor {
  bool stopped = false;                      // the playhead stands still while the clock runs on: whatever is asked for lands at once
  double at0[MAXSEC + 1] = {0, 32}; bool cyc = false; double c0 = 0, c1 = 16, jumpOff = 0, now = 0; bool pulled = false;       // at0: where each section starts on the line. c0, c1: the cycle range on it
  Section sec[MAXSEC]; int n = 1; int cur = 0, next = 0; bool follow = true; double start = 0, end = 32; uint32_t lap = 0;
  double over = 0, over0 = 0;                // beats a cycle has gone round by now: what travels along with the song travels on, and starts where the song is. over0: what that is after the next jump
  int jump = -1; double jumpAt = 1e30; float mac[MACROS] = {.5f, .5f, .5f, .5f, .5f, .5f, .5f, .5f}, from[MACROS] = {0}; double fromAt = -1e30; float fromLen = 0;
  // The way: on, or straight along the line. gone, turns, going: how far it has come (Path). A cycle, or a section that is held, comes first, and then it waits. stayed: this time round it is the same section again, which nobody came into
  bool way = true, going = false, stayed = false; uint32_t dice = 1, gone = 0, goneTo = 0; int turns = 0, turnsTo = 0, doc = 0; enum Leap : uint8_t { GO, ANEW, SAME } leap = GO;          // leap: what the next jump is. A new start puts the way where goneTo and turnsTo say, at its beginning mostly. SAME: only the playhead is moved
  // A phrase begins with a section, and its lines are counted from there. A section that goes round is one long phrase: in a loop of four bars, sixteen bars are four times round. laps: how often it has gone round by now. waits: what is asked for lands on a line
  int laps = 0; bool waits = false;
  void anew(uint32_t g = 0, int k = 0) { leap = ANEW; goneTo = g; turnsTo = k; }

  double len(int i) const { return std::max<int>(1, sec[i].bars) * 4.0; }
  int after(int i) const { return !follow ? i : way ? onward(sec, std::max(1, n), dice, {i, turns, gone, going}).cur : (i + 1) % std::max(1, n); }
  // How fast this moment goes, as a share of the song's tempo. Worked out from the place in the section, like everything else, so a bounce swings the way you heard it
  double pace(double beat) const { const Section &s = sec[cur]; if (s.tempo == 1 && s.tempoEnd == 1) return 1; const double n = len(cur), d = clampv(beat - start, 0., n), from = s.ramp > 0 ? std::max(0., n - 4. * s.ramp) : 0, u = d <= from ? 0 : (d - from) / std::max(1e-9, n - from); return clampv((double)s.tempo + (s.tempoEnd - s.tempo) * u, .25, 2.); }
  // paced: does any section have a pace of its own? spent: how long a stretch of the line takes then, in beats at the song's own tempo: the sum of every little piece at the pace it has (host/model.h, secsOn, says it in seconds). own: those beats a frame. With it, it is the way the engine counts: it sets its pace once for every CHUNK frames, from where it is then
  bool paced() const { for (int i = 0; i < n; i++) if (sec[i].tempo != 1 || sec[i].tempoEnd != 1) return true; return false; }
  double spent(double from, double to, double own = 0) const {
    double t = std::max(0., to - std::max(from, at0[n])); for (int i = 0; i < n; i++) { const Section &s = sec[i]; const double m = len(i), hold = s.ramp > 0 ? std::max(0., m - 4. * s.ramp) : 0, x0 = std::max(from - at0[i], 0.), x1 = std::min(to - at0[i], m);
      auto at = [&](double d) { return clampv((double)s.tempo + (s.tempoEnd - s.tempo) * (d <= hold ? 0 : (d - hold) / std::max(1e-9, m - hold)), .25, 2.); };
      for (int k = 0; k < 2; k++) if (const double p = k ? std::max(x0, hold) : x0, q = k ? x1 : std::min(x1, hold); q > p) { const double a = at(p), b = at(q); t += std::fabs(b - a) < 1e-9 ? (q - p) / a : std::log(b / a) * ((q - p) / (b - a) + CHUNK / 2. * own); } } return t; }
  void lay() { double p = 0; for (int i = 0; i < n; i++) { at0[i] = p; p += len(i); } at0[n] = p; }
  double pos(double beat) const { double d = beat - start; return d < len(cur) - 1e-9 ? at0[cur] + d : 1e12; }                   // beats along the line. A section cut shorter than where we are: off the line until it turns
  int find(double p) const { int i = 0; while (i + 1 < n && at0[i + 1] <= p + 1e-9) i++; return i; }
  bool wraps() const { if (!cyc) return false; double q = c1 - at0[cur]; return q > 1e-9 && q <= len(cur) + 1e-9 && start + q > now - 1e-9; }          // the range ends in this section, and we haven't passed it
  double turnAt() const { return wraps() ? std::min(end, start + c1 - at0[cur]) : end; }                  // where this section gives way, if nobody jumps
  void slide(double d) { start += d; end += d; fromAt += d; if (jumpAt < 1e29) jumpAt += d; }            // stopped: the song waits, so its place on the clock moves along
  double quantize(double beat, int q) const {                                // the next place a change may land
    if (stopped) return beat;
    double b = beat - start, e = turnAt(); if (q == Q_END) return e;
    double g = q == Q_BEAT ? 1 : q == Q_BAR ? 4 : q == Q_8BAR ? 32 : q == Q_16BAR ? 64 : 16, at = start + std::ceil((b - 1e-6) / g) * g; return phrased(q) && onto() == cur && (at > e - 1e-6 || (laps && once() < g - 1e-6)) ? e + more(g) : std::min(at, e);
  }
  int onto() const { return wraps() ? find(c0) : cyc ? (cur + 1) % std::max(1, n) : after(cur); }          // where we are after this section if nobody jumps
  double once() const { return wraps() ? c1 - c0 : len(cur); }                                              // how long one time round is
  // How much longer it goes round after this time, until a line of g beats falls where it ends, or until the way leads out of it: that is known now, and whoever waits is told the right number of bars from the start
  double more(double g) const { const double r = once(); if (r > g - 1e-6) return 0; const int k = (int)std::ceil(g / r - 1e-6), m = (k - (laps + 1) % k) % k; if (way && follow && !cyc) { Path p{cur, turns, gone, going}; for (int i = 0; i < m; i++) { p = onward(sec, std::max(1, n), dice, p); if (p.cur != cur) return i * r; } } return m * r; }
  bool later() const { return waits && jump >= 0 && jumpAt > turnAt() + 1e-9; }                             // there is a jump, but not yet: this section goes round at least once more before that
  double opens() const { return jump >= 0 && jumpAt <= turnAt() + 1e-9 ? jumpAt : onto() != cur ? turnAt() : 1e30; }          // when the next phrase begins, if that is known. Whatever waits for a line waits no longer than that
  void plan() { const int o = onto(); if (later() && o != cur) jumpAt = turnAt(); next = jump >= 0 && !later() ? jump : o; }
  // keep: whatever beat of the bar it lands on is the beat it goes on from, in the bar that was asked for. The groove doesn't trip
  void ask(int to, int q, double beat, double off = 0, bool keep = false) { if (to < 0 || to >= n) return; pulled = false; leap = GO; jump = to; jumpAt = quantize(beat, q); waits = phrased(q); if (keep) off = std::floor(off / 4 + 1e-6) * 4 + std::fmod(std::max(0., jumpAt - start), 4.); jumpOff = clampv(off, 0., len(to) - 1. / 64); plan(); }
  void cycle(bool on, double a, double b, int q, double beat) {              // a range to go round. Outside it, we go to its start
    if (pulled && jump >= 0) { jump = -1; jumpAt = 1e30; } pulled = false;                                 // a jump into the last range you marked, not made yet: forget it
    cyc = on && b > a + 1. / 64; c0 = clampv(a, 0., std::max(0., at0[n] - 1. / 32)); c1 = clampv(b, c0 + 1. / 32, at0[n]); now = beat; plan(); if (!cyc || stopped) return; double p = pos(beat); if (p < c0 - 1e-6 || p >= c1 - 1e-6) { int s = find(c0); if (s == cur && jump < 0 && p < c0) return; ask(s, q, beat, c0 - at0[s]); pulled = true; }
  }
  double boundary() const { return jump >= 0 ? std::min(jumpAt, turnAt()) : turnAt(); }
  bool again() const { return way && (jump < 0 || later()) && follow && !cyc && next == cur && !sec[cur].plain(); }        // the way stays in this section
  bool leads() const { return (follow || cyc || (jump >= 0 && !later())) && !again() && std::fabs(boundary() - end) < 1e-6; }        // we are about to reach this section's real end
  // Where the song will be at a beat to come: which section (s), and how far into it. At the end of this one, or where a jump lands, it is somewhere else by then
  double into(double at, int &s) const { const double e = turnAt(); if (jump >= 0 && jumpAt <= at + 1e-9 && jumpAt <= e + 1e-9) { s = jump; return jumpOff + at - jumpAt; } if (at < e - 1e-6) { s = cur; return at - start; } s = next; double x = at - e; if (s == cur && x > once() - 1e-6) x = std::fmod(x + 1e-6, once()); /* a line beyond more than one time round */ return (wraps() ? c0 - at0[next] : 0) + x; }
  uint64_t shape() const { uint64_t h = (uint64_t)n; for (int i = 0; i < n; i++) h = h * 1099511628211ull + (uint64_t)(uint32_t)sec[i].uid * 4096 + (uint64_t)(uint16_t)sec[i].bars; return h; }          // which parts it has and how long they are, as one number
  // How far the way has come once the jump has landed: at the beginning of a new stay, or where it was, if only the playhead is moved
  Path landed() const { return leap == ANEW ? Path{jump, turnsTo, goneTo, false} : jump != cur || (leap == GO && !cyc && jumpOff < 1e-6) ? Path{jump, 0, gone + !cyc, false} : Path{cur, turns, gone, going}; }
  // Step into the next section at exactly `at`. Returns true when it is a different one (a held section just goes round).
  bool turn(double at) {
    int was = cur; bool jumped = jump >= 0 && at >= jumpAt - 1e-9, round = !jumped && wraps() && at >= start + c1 - at0[cur] - 1e-9; const Path land = jumped ? landed() : Path(); double off = 0; int to = jumped ? jump : round ? find(c0) : cyc ? (cur + 1) % std::max(1, n) : after(cur); if (jumped) off = jumpOff; else if (round) off = c0 - at0[to]; laps = !jumped && to == was ? laps + 1 : 0; if (jumped) { jump = -1; jumpAt = 1e30; waits = false; over = over0; over0 = 0; } else if (round) over += c1 - c0; else if (to == was) over += len(was); else if (!cyc) over = 0;
    const bool walks = !jumped && follow && !cyc, chosen = way && !sec[was].plain(); if (jumped) { gone = land.gone; turns = land.turns; going = land.on; for (int i = 0; leap == ANEW && way && i < n; i++) if (!sec[i].plain()) { lap = 0; break; } /* the same number, the same way, and the same chances on it */ } else if (walks) { const Path p = way ? onward(sec, std::max(1, n), dice, {was, turns, gone, going}) : Path{to, 0, gone + 1, false}; gone = p.gone; turns = p.turns; going = p.on; } else if (to != was) { turns = 0; going = false; }
    stayed = walks && chosen && to == was; if (jumped) { leap = GO; goneTo = 0; turnsTo = 0; }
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
