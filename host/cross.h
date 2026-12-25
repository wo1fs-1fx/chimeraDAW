// Two things a region of sound can have besides its length and its fades.
//
// A crossing. A region may begin by crossing over from the one that ends where it begins: a beats before the cut it is there already, and b beats after it the other one still is. What
// is heard of them there is the hidden part of their sounds: what lies in the file before a region's beginning and after its end. The regions themselves stay side by side, so everything that is done to regions is done to
// these as well; and where nothing ends at its beginning any more, nothing crosses. Two different sounds cross at the same power, two halves of one recording at the same gain, which makes
// one of them again: there one voice plays on, and what crosses is only how loud they are.
//
// Pins. A hit is pinned to a beat, and what lies between two pins is stretched. For everything else there is a sound that is straight already: a region's `off`, its tempo and its loop are places on that, in seconds,
// and only here, where the engine is told what to read, they become places in the file. So a region with pins is moved, trimmed, cut, looped, turned around and played at another tempo like every other.
// The window has the same rules (web/js/cross.js, web/js/pins.js), and tests/cross.mjs gives both the same regions.
#pragma once
#include <algorithm>
#include <cmath>
#include <map>
#include <memory>
#include <vector>
#include "../engine/clips.h"

namespace ch {
// u: where on the straight sound, t: where in the file, in seconds. quiet: nobody put it there: it holds the end of the region, so that a hit that is moved moves nothing outside of it
struct PinM { double u = 0, t = 0; bool quiet = false; bool operator==(const PinM &) const = default; };
struct PinsM {
  static constexpr size_t MOST = 4000; static constexpr double SLOW = 4;     // MOST: a region has room for so many. SLOW: nothing is stretched or squeezed by more than this
  std::vector<PinM> v; bool operator==(const PinsM &) const = default;
  double go(double x, bool back) const { if (v.empty()) return x; auto a = [&](const PinM &p) { return back ? p.t : p.u; }; auto b = [&](const PinM &p) { return back ? p.u : p.t; }; if (x <= a(v.front())) return x + (b(v.front()) - a(v.front())); if (x >= a(v.back())) return x + (b(v.back()) - a(v.back()));
    const auto i = std::upper_bound(v.begin(), v.end(), x, [&](double q, const PinM &p) { return q < a(p); }); const PinM &p = *(i - 1), &q = *i; return b(p) + (x - a(p)) * (b(q) - b(p)) / (a(q) - a(p)); }
  double at(double u) const { return go(u, false); } double back(double t) const { return go(t, true); }          // from the straight sound into the file, and the other way about
  // Where the pace changes. A pin that was only put there, and neither moved nor has a neighbor that was, changes nothing, and is none of these
  std::vector<double> turns() const { std::vector<double> o; const size_t n = v.size(); auto k = [&](size_t i) { return i == 0 || i >= n ? 1. : (v[i].t - v[i - 1].t) / (v[i].u - v[i - 1].u); }; for (size_t i = 0; i < n; i++) if (std::fabs(k(i) - k(i + 1)) > 1e-7) o.push_back(v[i].u); return o; }
  double pace(double u) const { const auto i = std::upper_bound(v.begin(), v.end(), u, [](double q, const PinM &p) { return q < p.u; }); if (i == v.begin() || i == v.end()) return 1; return (i->t - (i - 1)->t) / (i->u - (i - 1)->u); }          // how fast it is read there: 1 is as it is in the file
  // What somebody sent: in order, none twice, and nothing squeezed or stretched beyond all measure
  void tidy() { std::stable_sort(v.begin(), v.end(), [](const PinM &a, const PinM &b) { return a.u < b.u; }); std::vector<PinM> o; for (auto &p : v) { if (!o.empty()) { const double du = p.u - o.back().u, dt = p.t - o.back().t; if (du < 1e-4 || dt < du / SLOW * .999 || dt > du * SLOW * 1.001) continue; } o.push_back(p); if (o.size() >= MOST) break; } v = std::move(o); }
};
struct CrossM { double a = 0, b = 0; int kind = 0; float by = 0; bool any() const { return a + b > 1e-6; } bool operator==(const CrossM &) const = default; };          // kind: 0, or BW_S. by: bent (engine/bow.h)

// One stretch of a region with pins, from x0 to x1 beats after its beginning (or that of a turn), laid where the song is at beat b: a piece from each pin to the next. The reader is at every pin on time, as it is at every hit
inline void pinned(const PinsM &w, const std::vector<double> &turns, const Clip &k, double x0, double x1, double b, double sr, std::vector<Clip> &o) {
  auto beat = [&](double u) { return ((k.dir > 0 ? u * sr : 1 - u * sr) - k.off) / k.spb; }; auto line = [&](double x) { const double f = k.off + x * k.spb; return (k.dir > 0 ? f : 1 - f) / sr; }; auto lies = [&](double u) { const double t = w.at(u) * sr; return k.dir > 0 ? t : 1 - t; };
  std::vector<double> at = turns; if (k.dir < 0) std::reverse(at.begin(), at.end()); size_t i = 0; while (i < at.size() && beat(at[i]) <= x0 + 1e-7) i++; double a = x0;
  for (;; i++) { const bool more = i < at.size(); const double x = more ? beat(at[i]) : 1e18, z1 = std::min(x, x1); const bool last = !more || x >= x1 - 1e-7; Clip z = k; z.loop = 0; z.at = b + (a - x0); z.end = b + ((last ? x1 : z1) - x0); z.off = lies(line(a)); z.on = true; z.pin = more ? lies(at[i]) : 1e18; if (const double q = w.pace((line(a) + line(last ? x1 : z1)) / 2); std::fabs(q - 1) > 1e-9) z.spb = k.spb * q; else if (const double r = std::round(z.off); std::fabs(z.off - r) < .02) z.off = r; o.push_back(z); if (last) break; a = z1; }
}

// The regions of a track, some of which cross over or have pins, as the engine is to play them. v: all of them as they lie on the line, each with the end of its section; also those that are muted, for where one ends the next one begins, heard or not.
// takes: lays one that was sung several times (model.h)
template <class Song, class Region, class Lay> void crossLay(const Song &p, const std::vector<Region> &all, std::vector<std::pair<Clip, double>> &v, double sr, ClipSet &q, const Lay &takes) {
  std::map<int, const Region *> of; for (auto &c : all) of[c.id] = &c; struct End { double a = 0, b = 0; bool one = false; Bow w; float g = 1; }; const size_t n = v.size(); std::vector<End> in(n), out(n);
  auto frames = [&](const Clip &k, double a, double b) { return k.sync == SY_OFF ? p.secsOn(a, b) * sr * std::exp2((double)k.semis / 12) : (b - a) * k.spb; };          // how much of its sound passes from beat a to beat b
  auto pins = [&](const Region &c) { return c.sync == SY_OFF || c.tk ? nullptr : c.pins.get(); }; auto file = [&](const Region &c, double u) { const PinsM *w = pins(c); return w ? w->at(u) : u; }; auto straight = [&](const Region &c, double t) { const PinsM *w = pins(c); return w ? w->back(t) : t; };
  auto sec = [&](const Clip &k, double f) { return (k.dir > 0 ? f : 1 - f) / sr; }; auto length = [&](const Region &c, const Clip &k) { return c.tk ? c.tk->sec : k.s ? k.s->n() / sr : 1e9; };
  // How many beats of its sound lie hidden before its beginning, and after its end. One that goes round has more of itself there
  auto before = [&](const Region &c, const Clip &k) { if (k.loop > 0) return k.loop; const double u = sec(k, k.off), z = k.dir > 0 ? u - straight(c, 0) : straight(c, length(c, k)) - u; return std::max(0., z) * sr / std::max(1e-9, frames(k, k.at, k.at + 1)); };
  auto after = [&](const Region &c, const Clip &k) { if (k.loop > 0) return 1e9; const double u = sec(k, k.off + frames(k, k.at, k.end)), z = k.dir > 0 ? straight(c, length(c, k)) - u : u - straight(c, 0); return std::max(0., z) * sr / std::max(1e-9, frames(k, k.end, k.end + 1)); };
  for (size_t j = 0; j < n; j++) {
    const Region &c = *of[v[j].first.id]; if (!c.x.any()) continue; const Clip &k = v[j].first; size_t i = j; while (i-- > 0) if (std::fabs(v[i].first.end - k.at) < 1e-4) break; if (i >= n) continue; const Clip &l = v[i].first; const Region &o = *of[l.id]; End e; e.a = std::min({c.x.a, before(c, k), l.end - l.at}); e.b = std::min({c.x.b, after(o, l), k.end - k.at}); if (e.a + e.b < 1e-6) continue;
    const double all = l.end - l.at, turn = l.loop > 0 ? all - std::floor(all / l.loop + 1e-6) * l.loop : all; auto on = [&](double x) { return std::fabs(file(o, sec(l, l.off + frames(l, l.end - x, l.end))) - file(c, sec(k, k.off))) * sr < 1.5; }; const bool same = (c.tk || o.tk ? c.tk && o.tk && *c.tk == *o.tk : c.file == o.file) && l.dir == k.dir && l.sync == k.sync && l.semis == k.semis && (on(turn) || (l.loop > 0 && turn < 1e-6 && on(l.loop)));
    e.w = {(uint8_t)(c.x.kind == BW_S ? same ? BW_S : BW_SROUND : same ? BW_LINE : BW_ROUND), c.x.by}; e.one = same && !c.mute && !o.mute; in[j] = out[i] = e; in[j].g = l.gain; out[i].g = k.gain; }
  for (size_t j = 0; j < n; j++) {
    const Region &c = *of[v[j].first.id]; if (c.mute) continue; Clip k = v[j].first; const End &a = in[j], &b = out[j]; const double a0 = k.at, b0 = k.end; double pre = 0, post = 0;
    if (a.a + a.b > 0) { k.fin = 0; k.bi = Bow(); if (a.one) { k.on = true; if (std::fabs(a.g - k.gain) > 1e-6f) k.gl = {a0 - a.a, a0 + a.b, a.g, a.w}; } else { pre = a.a; k.fin = a.a + a.b; k.bi = a.w; } }
    if (b.a + b.b > 0) { k.fout = 0; k.bo = Bow(); if (b.one) { if (std::fabs(b.g - k.gain) > 1e-6f) k.gr = {b0 - b.a, b0 + b.b, b.g, b.w}; } else { post = b.b; k.fout = b.a + b.b; k.bo = b.w.back(); } }
    const PinsM *w = pins(c); std::vector<double> turns; if (w) { turns = w->turns(); if (!turns.empty()) k.off = k.dir > 0 ? c.off * sr : 1 - c.off * sr; /* not rounded to whole frames: it is the pins that say where it is read */ } const double turn = k.loop > 0 ? k.loop : k.end - k.at, x0 = k.loop > 0 ? 0 : -pre, x1 = k.loop > 0 ? k.loop : turn + post; bool bent = false;
    if (w) { const double u0 = sec(k, k.off + x0 * k.spb), u1 = sec(k, k.off + x1 * k.spb), lo = std::min(u0, u1), hi = std::max(u0, u1); for (double u : turns) bent |= u > lo + 1e-7 && u < hi - 1e-7; if (!bent && !turns.empty()) { double next = 1e18; for (double u : turns) if (k.dir > 0 ? u > hi - 1e-7 : u < lo + 1e-7) next = std::min(next, k.dir > 0 ? w->at(u) * sr : 1 - w->at(u) * sr); k.pin = next; k.on = true; }          /* the pins that lie behind its end are still in its way */ if (!bent) { const double f0 = w->at(u0), pace = (w->at(u1) - f0) / (u1 - u0); if (std::fabs(pace - 1) > 1e-6) { k.off = (k.dir > 0 ? f0 * sr : 1 - f0 * sr) - x0 * k.spb * pace; k.spb *= pace; } else if (std::fabs(f0 - u0) > 1e-9) { const double f = k.off + (f0 - u0) * sr * k.dir; k.off = std::fabs(f - std::round(f)) < .02 ? std::round(f) : f; } } }
    if (pre == 0 && post == 0 && !bent) { if (c.tk) takes(c, k); else q.c.push_back(k); continue; }
    const double head = pre > 0 ? frames(k, a0 - pre, a0) : 0; if (!bent && !(k.loop > 0 && pre > 0)) { k.at -= pre; k.end += post; k.off -= head; if (!c.tk) { q.c.push_back(k); continue; } Region z = c; z.len = k.end - k.at; z.off -= k.dir * head / sr; takes(z, k); continue; }
    // In pieces: what its fades are is a matter of all of them together
    k.oa = a0 - pre; k.oe = b0 + post; k.oin = k.fin; k.oout = k.fout; k.obi = k.bi; k.obo = k.bo; k.fin = k.fout = 0; k.bi = k.bo = Bow(); k.end = b0 + post;
    if (!(k.loop > 0)) { pinned(*w, turns, k, -pre, turn + post, a0 - pre, sr, q.c); continue; }
    if (pre > 0) { Clip z = k; z.loop = 0; z.at = a0 - pre; z.end = a0; z.off = k.off + frames(k, a0, a0 + k.loop) - head; if (c.tk) { Region y = c; y.loop = 0; y.len = pre; y.off = c.off + k.dir * (frames(k, a0, a0 + k.loop) - head) / sr; takes(y, z); } else if (bent) pinned(*w, turns, k, k.loop - pre, k.loop, a0 - pre, sr, q.c); else q.c.push_back(z); }          /* before a loop begins comes the end of the turn before */
    if (!bent) { if (c.tk) { Region y = c; y.len = k.end - k.at; takes(y, k); } else q.c.push_back(k); continue; }
    for (double at = a0; at < k.end - 1e-6; at += k.loop) { if (q.c.size() > 20000) { Clip z = k; z.at = at; q.c.push_back(z); break; } pinned(*w, turns, k, 0, std::min(k.loop, k.end - at), at, sr, q.c); }          /* more pieces than anybody can want: what is left goes round as it is in the file */
  }
}
}  // namespace ch
