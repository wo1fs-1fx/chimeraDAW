// Freezing: an engine that nobody hears plays the song once, from its first beat to its last, and what some of its tracks sound like is taken down: before the fader, as early as if nothing on them were late, and on until the last of it has died away.
#pragma once
#include "till.h"
#include "listen.h"

namespace ch {
struct Chill {
  struct Take { int slot = 0; bool key = false; std::shared_ptr<Cold> cold; Spy spy; long skip = 0, skipK = 0, quiet = 0; bool hiss = false; };          // key: somebody listens to its bare sound. skip: how late it comes out. hiss: there is an old record on it, which never falls silent by itself
  std::vector<std::unique_ptr<Take>> take; std::vector<Trash> junk; std::atomic<float> far{0}, *done = &far; std::atomic<bool> never{false}, *stop = &never; static constexpr double KEPT = 12;          // done, stop: how far it is, and whether it is to stop. KEPT: how many seconds a tail may last
  static void add(Long &to, const std::vector<float> &from, long at, long skip, int n) { const long a = std::max(0L, skip - at); if (a < n) to.insert(to.end(), from.begin() + a, from.begin() + n); }
  static void later(Long &to, const std::vector<float> &from, long at, long skip, int n) { if (to.empty()) { if (std::all_of(from.begin(), from.begin() + n, [](float x) { return x == 0; })) return; to.assign((size_t)std::max(0L, at - skip), 0.f); } add(to, from, at, skip, n); }          // most tracks send nothing there by a way of their own, so there is no room for it until there is something

  // Where its hits are. While another song is mixed in, this one goes at a tempo that isn't its own, and then every hit has to be on its beat all the same (Ice::run). It takes a tenth of a second for five minutes
  static void hits(Cold &c) { if (c.all) c.all->on = findHits(*c.all).at; }

  // frames: how long the song is. settle: how many buffers everybody has to take their seat, as before a bounce. True: it is all there
  bool work(Engine &E, double beats, long frames, int settle) {
    std::vector<float> L(512), R(512); auto step = [&](int n) { E.process(L.data(), R.data(), n, false); Trash t; while (E.out.pop(t)) junk.push_back(t); }; auto run = [&](bool on) { Cmd k; k.type = C_RUN; k.b = on; k.x = 0; E.send(k); }; E.hushG = E.outV = 1; for (int i = 0; i < settle && !*stop; i++) step(512);
    const size_t N = (size_t)std::lround(beats * 4); std::vector<double> at; at.reserve(N + 1); long most = 0; double last = 1;
    for (auto &x : take) { Head *h = E.head[x->slot]; if (!h) return false; x->spy.hit.reserve(64); h->spy = &x->spy; x->cold = std::make_shared<Cold>(); for (auto *s : {&x->cold->all, &x->cold->room, &x->cold->bare}) { *s = std::make_shared<Sample>(); (*s)->sr = E.sr; } x->skipK = h->slow(); x->skip = (E.bareFrom >= 0 && E.plan.bare ? E.plan.bare : h->slow()) + h->rack.lag() + h->slows(); x->hiss = h->rack.sounds(); most = std::max(most, x->skip); for (auto *v : {&x->cold->all->l, &x->cold->all->r}) v->reserve((size_t)frames + (size_t)E.sr); }
    long end = std::max(1L, frames - 1); const long beat = (long)(E.sr * 60 / E.bpm); const double goal = E.beat + beats; long t = 0; bool held = false; run(true);          // end: it stops a hair before the song would begin again, or the first sound of that would be in it (as a bounce does)
    while (!*stop) {
      if (!held && t && t < end && end - t <= 1024 && E.song.paced()) end = endOf(E, goal, t, end);
      if (!held && t >= end) { held = true; run(false); } const long past = t - frames - most; if (past > 0) { bool all = true; for (auto &x : take) { const Head &h = *E.head[x->slot]; all &= (x->hiss ? past > beat : x->quiet > (long)(E.sr * (h.wears() || h.type == T_PLUGIN ? 1.5 : .25))) || past > (long)(E.sr * KEPT); } if (all) break; }
      const int n = held ? 512 : (int)std::min<long>(512, end - t); step(n);
      if (!held) for (int i = 0; i < E.t.lines; i++) { const Line &a = E.t.line[i]; if (a.p > 1e9 || a.bpf <= 0) continue; last = .25 / a.bpf; while (at.size() < N && (double)at.size() * .25 < a.p + a.n * a.bpf - 1e-12) at.push_back((double)(t + a.f) + ((double)at.size() * .25 - a.p) / a.bpf); }          // where every quarter of a beat lies, from the engine that counted them
      for (auto &x : take) { Cold &c = *x->cold; Spy &s = x->spy; add(c.all->l, s.L, t, x->skip, n); add(c.all->r, s.R, t, x->skip, n); later(c.room->l, s.A, t, x->skipK, n); if (x->key) { add(c.bare->l, s.kL, t, x->skipK, n); add(c.bare->r, s.kR, t, x->skipK, n); } for (const Cold::Hit &h : s.hit) c.hit.push_back({(int)t + h.at, h.b, h.v}); s.hit.clear(); float p = 0; for (int i = 0; i < n; i++) p = std::max({p, std::fabs(s.L[(size_t)i]), std::fabs(s.R[(size_t)i]), std::fabs(s.A[(size_t)i])}); x->quiet = p > 1e-7f ? 0 : x->quiet + n; }
      t += n; *done = std::min(1.f, (float)t / (float)(frames + most));
    }
    for (auto &x : take) E.head[x->slot]->spy = nullptr; if (*stop) return false; while (at.size() < N) at.push_back(at.empty() ? 0 : at.back() + last); at.push_back(at.empty() ? 0 : at.back() + last);
    for (auto &x : take) {
      Cold &c = *x->cold; c.at = at; const auto silent = [frames](const Long &v, float under) { size_t n = v.size(); while (n && std::fabs(v[n - 1]) <= (n > (size_t)frames ? under : 0)) n--; return n; };          /* the tail may be cut where nobody hears it any more. The song itself is kept to the last bit */ const auto cut = [](Sample &s, size_t n) { s.l.resize(n + 1); s.r.resize(n + 1); s.l[n] = s.r[n] = 0; s.l.shrink_to_fit(); s.r.shrink_to_fit(); };          /* it ends on a silent frame: whoever reads it lets the last one fade away */
      size_t n = std::max(silent(c.all->l, 1e-8f), silent(c.all->r, 1e-8f)); if (n > (size_t)frames && (x->hiss || n > (size_t)(frames + (long)(E.sr * (KEPT - .1))))) { const size_t k = n - (size_t)frames; for (size_t i = 0; i < k; i++) { const float g = 1 - (float)(i + 1) / (float)k; c.all->l[(size_t)frames + i] *= g; c.all->r[(size_t)frames + i] *= g; } } cut(*c.all, n);
      if (const size_t m = silent(c.room->l, 1e-8f)) { c.room->r = c.room->l; cut(*c.room, m); } else c.room.reset(); if (x->key && c.bare->l.size() && !(c.bare->l == c.all->l && c.bare->r == c.all->r)) cut(*c.bare, std::max(silent(c.bare->l, 1e-8f), silent(c.bare->r, 1e-8f))); else c.bare.reset(); hits(c);
    } return true;
  }
};
}  // namespace ch
