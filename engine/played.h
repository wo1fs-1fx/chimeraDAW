// Playing in: where a key that was pressed belongs in a pattern, and how far beside its step. A beat goes in and a step comes out. Nothing in here keeps anything or knows the app,
// so that a test can ask it everything (tests/played.cpp). host/takes.mm records with it.
#pragma once
#include "seq.h"
#include <vector>

namespace ch {
enum { AS_PLAYED, AS_16, AS_8, AS_8T };          // what it is drawn to while it is recorded

// k: which step, counted from where the pattern began to play. nudge: how far beside it, in % of a step. at: where it will be heard, in steps, with the swing of the song in it
struct Landing { long k = 0; int nudge = 0; double at = 0; };
inline double swung(long k, float swing) { return (double)k + (k & 1 ? (clampv(swing, .5f, .75f) - .5) * 2 : 0.); }          // as hitsBetween plays them: every second step comes a little late
inline long stepNear(double pos, float swing, long least = 0) { long best = least; double d = 1e18; for (long i = std::max(least, (long)std::floor(pos) - 1); i <= std::max(least, (long)std::floor(pos) + 1); i++) if (const double x = std::fabs(swung(i, swing) - pos); x < d) { d = x; best = i; } return best; }
// pos: where it was played, in steps. tight: how far it is drawn to the line, 0 to 1. The 1/16 are the ones of the song, swing and all. The others lie on steps that no swing moves, or between them
inline Landing landsOn(double pos, float swing, int grid, float tight, long least = 0) {
  double want = pos; if (grid != AS_PLAYED) { const double g = grid == AS_8T ? 4. / 3 : 2, line = grid == AS_16 ? swung(stepNear(pos, swing, least), swing) : std::max((double)least, std::round(pos / g) * g); want += (line - pos) * clampv(tight, 0.f, 1.f); }
  Landing q; q.k = stepNear(want, swing, least); q.nudge = clampv((int)std::lrint((want - swung(q.k, swing)) * 100), -75, 75); q.at = swung(q.k, swing) + q.nudge * .01; return q;
}

// The step of the scale a key is, counted from the root of the octave it plays in, and whether it lies a semitone beside it (nearest and exact in web/js/rolls.js)
struct Pitch { int deg = 0; uint8_t flags = 0; };
inline bool degreeAt(int scale, int key, int &deg) { static const int MINOR[7] = {0, 2, 3, 5, 7, 8, 10}; const int o = (int)std::floor(key / 12.), r = key - o * 12; int d = -1; for (int i = 0; i < 7; i++) if (degToSemis(scale, i) == r && (d < 0 || MINOR[i] == r)) d = i; if (d < 0) return false; deg = d + o * 7; return true; }          // a short scale has some notes twice: then the one that is a third or a fifth in other scales as well
inline Pitch pitchOf(int scale, int key) { for (int k = 0; k < 12; k++) { int d = 0; const bool low = degreeAt(scale, key - k, d); if (!low && !degreeAt(scale, key + k, d)) continue; const int c = clampv(d, -28, 63); return {c, (uint8_t)(c != d || k != 1 ? 0 : low ? SF_SHARP : SF_FLAT)}; } return {}; }

// ---------------------------------------------------------------- putting it into a pattern
// As long as its longest lane that plays anything (span in web/js/rolls.js)
inline bool noNotes(const Lane &l) { for (int i = 0; i < l.len; i++) if (l.s[i].on) return false; return true; }
inline bool noNotes(const Letter &t) { for (auto &l : t.lane) if (!noNotes(l)) return false; return true; }
inline int spanOf(const Letter &t) { int n = t.lane[0].len; for (auto &l : t.lane) if (l.len > n && !noNotes(l)) n = l.len; return clampv<int>(n, 1, STEPS); }
// A lane that is shorter than the pattern plays round and round. Before something is added to one of its rounds it is written out as often as it plays, or it would come in every one of them. What lies behind the end of the pattern stays there
inline void unroll(Lane &l, int n) { if (noNotes(l)) { for (int i = l.len; i < n; i++) l.s[i].on = 0; l.len = (uint8_t)n; l.turn = 0; return; } if (l.len >= n || n % l.len) return; const Lane o = l; for (int k = 0; k < n; k++) l.s[k] = o.s[laneStep(o, (uint32_t)k)]; l.len = (uint8_t)n; l.turn = 0; }
// Which lane a note goes into: where the same note is on that step already, or else the first that has room there
inline int laneFor(const Letter &t, int n, long k, const Step &s) {
  const uint8_t by = SF_SHARP | SF_FLAT; int even = -1, odd = -1, free = -1; for (int a = LANES - 1; a >= 0; a--) { const Lane &l = t.lane[a]; if (l.mute) continue; const Step &q = l.s[laneStep(l, (uint32_t)k)]; const bool none = noNotes(l); if (!none && q.on) { if (q.deg == s.deg && (q.flags & by) == (s.flags & by)) return a; continue; } if (none || l.len == n) free = a; else if (n % l.len == 0) even = a; else odd = a; }
  return free >= 0 ? free : even >= 0 ? even : odd >= 0 ? odd : LANES - 1;
}
// one: an instrument that plays one note at a time, and only listens to the first lane. lane: for drums and pads, which one it is. Says where it lies now
struct Laid { int lane = 0, i = 0; };
inline Laid layStep(Letter &t, long k, const Step &s, int n, bool one, int lane = -1) { const uint32_t at = (uint32_t)((k % n + n) % n); const int a = lane >= 0 ? lane : one ? 0 : laneFor(t, n, at, s); unroll(t.lane[a], n); const int i = (int)laneStep(t.lane[a], at); t.lane[a].s[i] = s; return {a, i}; }

// ---------------------------------------------------------------- what was played while nobody was recording
// at, to: the beats it was pressed and let go, on the clock that never stops. to: -1 while it is held. org: where the pattern of that track began. l: which one that was. free: the song stood still, so there was no bar to play to
struct PlayedKey { int h = 0, key = 0, deg = 0; uint8_t flags = 0; float vel = 0; double at = 0, to = -1, org = 0; int l = -1; bool free = false; };
struct Phrase { int steps = 0; struct Hit { size_t i; long k; int nudge; }; std::vector<Hit> hit; };          // i: which of the keys. k: its step in the pattern
// The last thing that was played: from the last key back to a pause of more than two bars. It gets the bars it needs, 1, 2, 4 or as many as a pattern can have, and every note lies on the beat it was heard
// on: what began in the middle of a bar goes round there as well. What was played while the song stood still begins with its first note. If it is longer than a pattern can be, it is the end of it. v: the keys of one track, in order. least: how long the pattern is it goes into
inline Phrase phraseOf(const std::vector<PlayedKey> &v, float swing, int grid, float tight, int least = 0, int most = STEPS) {
  Phrase p; if (v.empty()) return p; size_t a = v.size() - 1; const bool free = v[a].free; while (a > 0 && v[a - 1].free == free && v[a].at - std::max(v[a - 1].at, v[a - 1].to) <= 8) a--;
  const double org = free ? v[a].at : v.back().org; constexpr long FAR = -(1L << 40); for (size_t i = a; i < v.size(); i++) { const Landing q = landsOn((v[i].at - org) / STEP_BEATS, swing, grid, tight, free ? 0 : FAR); p.hit.push_back({i, q.k, q.nudge}); }
  long lo = p.hit[0].k, hi = lo; for (auto &q : p.hit) { lo = std::min(lo, q.k); hi = std::max(hi, q.k); } long need = hi - lo + 1; for (long n = 16; n <= most; n *= 2) if (hi - lo == n) need = n;          // it ends on the beat it began on, a round later: that is where it begins again, and no bar more
  long n = 16; while (n < need && n * 2 <= most) n *= 2; n = std::max<long>(n, std::min(least, most)); p.steps = (int)n;
  if (need > n) std::erase_if(p.hit, [&](const Phrase::Hit &q) { return q.k <= hi - n; }); const bool closes = hi - lo == n; std::vector<bool> has((size_t)n); for (auto &q : p.hit) if (!closes || q.k != hi) has[(size_t)(((q.k % n) + n) % n)] = true;
  if (closes) std::erase_if(p.hit, [&](const Phrase::Hit &q) { return q.k == hi && has[(size_t)(((q.k % n) + n) % n)]; }); for (auto &q : p.hit) q.k = ((q.k % n) + n) % n; return p;
}
}  // namespace ch
