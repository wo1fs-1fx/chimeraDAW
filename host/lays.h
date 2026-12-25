// Regions of notes, as the engine wants them (engine/lays.h), and what any other part of the app asks about them.
#pragma once
#include "model.h"

namespace ch {
// Which instruments can have regions of their own: all that play patterns
inline bool canLay(int type) { return typeInfo(type) && type < T_ECHO && type != T_NONE && type != T_TRACK && type != T_NERVE && type != T_OMEN && type != T_GROUP; }
// The song is laid out again at another tempo (stems.mm): a place that was on a sixteenth goes to the one that is nearest now, or its notes would lie beside the beat
inline double onStep(double was, double now) { const double k = was / STEP_BEATS; return std::fabs(k - std::round(k)) < 1e-6 ? std::round(now / STEP_BEATS) * STEP_BEATS : now; }
// Is this one a track whose regions lie in `clips`, of sound or of notes?
inline bool laysOut(const HeadM &m) { return m.type == T_TRACK || m.regs; }
// After how many beats a pattern is back where it began, all of its lanes; one without a note doesn't count. 0: never, as far as anybody could hear
inline double roundOf(const Letter &t) { int64_t n = 0; for (auto &l : t.lane) { bool any = false; for (int i = 0; i < l.len && !any; i++) any = l.s[i].on; if (!any || !l.len) continue; int64_t a = n ? n : l.len, b = l.len; while (b) { const int64_t r = a % b; a = b; b = r; } n = n ? n / a * l.len : l.len; if (n > 100000) return 0; } return (n ? n : (int)t.lane[0].len) * STEP_BEATS; }
// What is on the track of an instrument, in order and none over another. Of two regions that overlap the one that begins later goes on. A region that goes round is as many of them as there are rounds. But one
// that goes round just when its pattern does is one long region, and two that only a cut has made two are one, so that a cut can't be heard: a note that hangs over it sounds on. Two that were put next to each
// other are two, as two sections are (web/js/lays.js, heard, says the same to the window)
inline std::vector<Lay> laysOf(const Project &p, const HeadM &m) {
  struct LayRound { Lay l; double loop; }; std::vector<LayRound> v; std::vector<Lay> q; if (!m.regs) return q;
  for (auto &c : m.clips) { double len = 0; const double s0 = p.startOf(c.sec, &len); if (c.mute || c.letter < 0 || s0 < 0 || c.at >= len - 1e-9 || c.len <= 0) continue;          // one past the end of its section waits there, unheard
    Lay l; l.at = s0 + c.at; l.end = l.at + c.len; l.org = l.at - c.off; l.letter = c.letter; l.vel = clampv(1 + c.gain / 100, 0.f, 2.f); l.up = (int8_t)clampv((int)std::lround(c.semis), -36, 36); const Letter *t = c.loop > 0 ? m.pattern(c.letter) : nullptr; const double n = t ? roundOf(*t) : 0; const bool goes = n > 0 && c.loop > n / 2 && std::fabs(c.loop - std::round(c.loop / n) * n) < 1e-6; v.push_back({l, c.loop > 0 && !goes ? std::max(c.loop, 1. / 32) : 0}); }
  std::stable_sort(v.begin(), v.end(), [](const LayRound &a, const LayRound &b) { return a.l.at < b.l.at; });
  for (size_t i = 0; i < v.size(); i++) { Lay l = v[i].l; const double loop = v[i].loop; if (i + 1 < v.size()) l.end = std::min(l.end, v[i + 1].l.at); const double end = l.end, off = l.at - l.org; for (int k = 0; k < 20000; k++) { if (loop > 0) { l.end = std::min(end, l.at + loop); l.org = l.at - off; } if (l.end - l.at < 1e-5) break;
      if (!q.empty() && std::fabs(q.back().end - l.at) < 1e-6 && std::fabs(q.back().org - l.org) < 1e-6 && q.back().letter == l.letter && q.back().vel == l.vel && q.back().up == l.up) q.back().end = l.end; else q.push_back(l); if (loop <= 0 || l.end >= end - 1e-5) break; l.at = l.end; } }
  return q;
}
inline LaySet *laysFor(const Project &p, const HeadM &m) { if (!m.regs) return nullptr; auto *q = new LaySet; q->l = laysOf(p, m); return q; }
inline More *moreFor(const HeadM &m) { if (!m.regs || !m.more.size()) return nullptr; auto *q = new More; q->l = *m.more.p; return q; }
// Where from a to b along the line something may be laid down without lying over a region that is locked, piece by piece. For whatever the app itself puts on a track: what was played by hand, a take, a bounce
inline std::vector<std::pair<double, double>> openIn(const Project &p, const std::vector<ClipM> &l, double a, double b) {
  std::vector<std::pair<double, double>> room{{a, b}}, r; for (auto &c : l) { double n = 0; const double s0 = p.startOf(c.sec, &n), x = s0 + c.at, y = x + c.len; if (!c.lock || s0 < 0 || c.at >= n) continue; r.clear(); for (auto [i, j] : room) { if (y <= i + 1e-6 || x >= j - 1e-6) { r.push_back({i, j}); continue; } if (x > i + 1e-6) r.push_back({i, x}); if (y < j - 1e-6) r.push_back({y, j}); } room = r; } return room;
}
// Which pattern a track plays from where to where along the line, and where its first step lies, whichever way it does it: by its own regions or by the letters of its sections. For whoever writes a song down as notes
inline std::vector<Lay> playedOn(const Project &p, int slot, const HeadM &m) {
  if (m.regs) return laysOf(p, m); std::vector<Lay> q; double a = 0; for (auto &s : p.sec) { const double n = std::max<int>(1, s.bars) * 4.; if (slot >= 0 && slot < USERHEADS && s.letter[slot] >= 0) { Lay l; l.at = l.org = a; l.end = a + n; l.letter = s.letter[slot]; q.push_back(l); } a += n; } return q;
}
}  // namespace ch
