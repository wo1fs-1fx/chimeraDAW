// The takes of a region. The same place was sung several times, and each time is a take. They lie over one another on a line of their own, which is counted in seconds from where the
// earliest of them begins. To everything else this line is a file like any other: the region's `off` is a place on it, and so a region with takes is moved, trimmed, cut, looped and turned
// around like every other region. What is heard of the takes is a list of places, each with the one that is heard from there on; where one gives way to another they cross over.
// The window has the same rules (web/js/comp.js), and tests/regions.mjs gives both the same takes.
#pragma once
#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

namespace ch {
// file, off: where in which file it begins. at, len: from where to where on the line. k: how many seconds of the file a second of the line takes. It isn't 1 if the song was faster or slower that time
struct TakeM { int id = 0; std::string file, name; double at = 0, len = 0, off = 0, k = 1; float gain = 0; bool operator==(const TakeM &) const = default; };
struct CompM { double at = 0; int take = 0; bool operator==(const CompM &) const = default; };
struct TakesM { static constexpr size_t MOST = 400; double sec = 0; std::vector<TakeM> all; std::vector<CompM> comp; bool operator==(const TakesM &) const = default; const TakeM *by(int id) const { for (auto &t : all) if (t.id == id) return &t; return nullptr; } bool has(const std::string &f) const { for (auto &t : all) if (t.file == f) return true; return false; } };          // sec: how long the line is. MOST: a region has room for so many
// One take that is heard alone for a while, so that it can be judged. It is a way of listening, not a part of the song: no step of Undo, not in the file, not in a bounce
struct Alone { int clip = 0, take = 0; bool operator==(const Alone &) const { return true; } };

constexpr double TAKE_CROSS = .02, TAKE_LEAST = .004;                         // how long it takes to cross over from one to the next, and the shortest piece there is, in seconds
// What is heard of them between two places on the line, as pieces of files. i: which take. from, to: in seconds from where the region begins, the way it is played. in, out: how long it crosses over at its ends;
// pre, post: how much of that lies outside, because the region begins or ends in the middle of it. off: where in its file it begins, and from there it goes on in the direction it is played.
// Where they cross over is a matter of the takes and not of the region: so a region that is cut there, or anywhere else, still sounds the same
struct TakeCut { int i = 0; double from = 0, to = 0, in = 0, out = 0, off = 0, pre = 0, post = 0; };
inline std::vector<TakeCut> takeCuts(const TakesM &q, double off, double span, bool rev, int alone = 0) {
  struct S { int i; double p, r; }; std::vector<S> v; const double a = rev ? off - span : off, b = a + span; if (!q.by(alone)) alone = 0;
  auto add = [&](int id, double p, double r) { for (size_t i = 0; i < q.all.size(); i++) if (const TakeM &t = q.all[i]; t.id == id) { p = std::max(p, t.at); r = std::min(r, t.at + t.len); if (r - p > 1e-5) v.push_back({(int)i, p, r}); return; } };
  if (alone) add(alone, 0, q.sec); else for (size_t n = 0; n < q.comp.size(); n++) add(q.comp[n].take, n ? q.comp[n].at : 0, n + 1 < q.comp.size() ? q.comp[n + 1].at : q.sec);
  auto meet = [&](size_t l) { const S &x = v[l], &y = v[l + 1]; return std::fabs(y.p - x.r) > 1e-5 ? 0. : std::min({TAKE_CROSS / 2, (x.r - x.p) / 2, (y.r - y.p) / 2}); }; std::vector<TakeCut> o;
  for (size_t n = 0; n < v.size(); n++) { const TakeM &t = q.all[(size_t)v[n].i]; const double h0 = n ? meet(n - 1) : 0, h1 = n + 1 < v.size() ? meet(n) : 0, p0 = v[n].p - h0, r0 = v[n].r + h1, p = std::max(p0, a), r = std::min(r0, b); if (r - p <= 1e-5) continue;
    const double in = p - p0 < 2 * h0 ? 2 * h0 : 0, out = r0 - r < 2 * h1 ? 2 * h1 : 0, pre = in > 0 ? p - p0 : 0, post = out > 0 ? r0 - r : 0; o.push_back(rev ? TakeCut{v[n].i, b - r, b - p, out, in, t.off + (r - t.at) * t.k, post, pre} : TakeCut{v[n].i, p - a, r - a, in, out, t.off + (p - t.at) * t.k, pre, post}); }
  if (rev) std::reverse(o.begin(), o.end()); return o;
}
// From a to b this one is heard from now on. Only where there is something of it
inline void takePaint(TakesM &q, int id, double a, double b) {
  const TakeM *t = q.by(id); if (!t) return; a = std::max({a, t->at, 0.}); b = std::min({b, t->at + t->len, q.sec}); if (b - a < TAKE_LEAST) return; std::vector<CompM> o; int after = q.comp.empty() ? id : q.comp[0].take;
  for (size_t i = 0; i < q.comp.size(); i++) { const double s = i ? q.comp[i].at : 0, e = i + 1 < q.comp.size() ? q.comp[i + 1].at : q.sec; if (a > s && a - s < TAKE_LEAST) a = s; if (b < e && e - b < TAKE_LEAST) b = e; }          /* no slivers */
  for (auto &c : q.comp) { if (c.at <= b + 1e-9) after = c.take; if (c.at < a - 1e-9) o.push_back(c); } o.push_back({a, id}); if (b < q.sec - 1e-9) { o.push_back({b, after}); for (auto &c : q.comp) if (c.at > b + 1e-9) o.push_back(c); }
  q.comp.clear(); for (auto &c : o) if (q.comp.empty() || q.comp.back().take != c.take) q.comp.push_back(c); q.comp[0].at = 0;
}
}  // namespace ch
