// A whole song, heard once: how fast it is, to the hundredth of a beat a minute, where its bars begin, and what its parts are (the quiet beginning,
// the climb, the drop, the break). This is what lays a finished song, or its stems, out as a song of ours: tracks cut where the parts change, on our grid.
//
// The tempo is taken as steady, which is what a song made in Logic or Ableton is. The pulse is found by folding the song's hits onto one beat: at the
// right tempo they all land in the same place, at any other they smear. Bar 1 is the beat the low end keeps coming in on.
#pragma once
#include "listen.h"
#include "song.h"

namespace ch {

struct Grid { double bpm = 0, first = 0; float sure = 0, bar = 0; bool steady = true, took = true; double heard = 0; };          // first: seconds into the file of its first bar line. sure: how clear the pulse is, 0 to 1. bar: how much clearer that bar line is than the next best choice, 0 to 1. steady: the hits stay on the grid from its start to its end. heard: the tempo I hear when nobody tells me. took: the tempo I was told is the one used

// hint: a tempo somebody already knows. trust says who: 2 typed it (it is used, whatever I hear), 1 the name of the file says "174bpm" (used, unless the song plainly goes at another),
// 0 there is a number in the name (used only when it is the tempo I hear, or half or twice that: "96k", "v3 100%" and "99 Problems" are numbers too)
inline Grid gridOf(const Sample &s, double hint = 0, int trust = 2) {
  Grid g; const Hits h = findHits(s); const auto &o = h.curve; const int F = (int)o.size(), n = s.n(); const double fps = s.sr / h.hop; if (F < fps * 8 || h.at.size() < 8) return g;
  constexpr int B = 48; double total = 0; for (float v : o) total += v; if (total <= 0) return g;
  auto fold = [&](double bpm) { const double T = fps * 60 / bpm; double bin[B] = {0}; for (int i = 0; i < F; i++) { const double u = i / T; bin[(int)((u - std::floor(u)) * B) % B] += o[(size_t)i]; } double best = 0; for (int k = 0; k < B; k++) best = std::max(best, bin[k] + .6 * (bin[(k + 1) % B] + bin[(k + B - 1) % B])); return best / total; };
  // Every hit, weighed by how much sound it starts: a kick counts for more than a hat. w: how loud the twentieth of a second after it is
  std::vector<double> w(h.at.size()); for (size_t i = 0; i < h.at.size(); i++) { double a = 0; const long e = std::min((long)n, (long)h.at[i] + (long)(.05 * s.sr)); for (long k = h.at[i]; k < e; k++) { const float x = s.l[(size_t)k] + s.r[(size_t)k]; a += x * x; } w[i] = std::sqrt(a / std::max(1L, e - h.at[i])); }
  // At the right tempo the hits agree on where the sixteenths are, and the further off, the less. This has no steps in it, so its top can be found as finely as one likes. from, to: only the hits in that stretch of the file
  auto agree = [&](double v, int fine, double *ph, long from = 0, long to = -1, double *weight = nullptr) { const double q = s.sr * 60 / v / fine; double cx = 0, cy = 0, all = 1e-12; for (size_t i = 0; i < h.at.size(); i++) { if (h.at[i] < from || (to >= 0 && h.at[i] >= to)) continue; const double a = DTAU * (h.at[i] / q); cx += w[i] * std::cos(a); cy += w[i] * std::sin(a); all += w[i]; } if (ph) { *ph = std::atan2(cy, cx) / DTAU; if (*ph < 0) *ph += 1; } if (weight) *weight = all; return std::hypot(cx, cy) / all; };
  // From a rough tempo to the thousandth: 3 % either way by folding, then the top of the agreement, then the whole number or the half that people set
  struct Fit { double bpm = 0, q = 0, fold = 0; }; auto solve = [&](double rough) { Fit f; if (rough <= 0) return f; double best = 0, bpm = rough; for (double v = rough * .97; v <= rough * 1.03; v += .02) { const double q = fold(v); if (q > best) { best = q; bpm = v; } } f.fold = best;
    double top = 0, at = bpm; for (double v = bpm - .25; v <= bpm + .25; v += .002) { const double q = agree(v, 4, nullptr); if (q > top) { top = q; at = v; } } bpm = at; for (double step : {1., .5}) { const double r = std::round(bpm / step) * step; if (std::fabs(bpm - r) < .04 && agree(r, 4, nullptr) > top * .97) { bpm = r; break; } } f.bpm = std::round(bpm * 1000) / 1000; f.q = agree(f.bpm, 4, nullptr); return f; };
  double mine = tempoFromHits(h, s.sr); if (mine > 0) { while (mine < 96) mine *= 2; while (mine >= 192) mine /= 2; } const Fit me = solve(mine); g.heard = me.bpm; Fit f = me;
  if (hint > 0) { Fit told; bool use = trust >= 1 || me.bpm <= 0; if (!use) for (double k : {.5, 1., 2.}) use |= std::fabs(hint / (me.bpm * k) - 1) < (k == 1 ? .03 : .006); if (use) told = solve(hint);          /* half or twice what I hear only when it is that to the beat: "take 88" is not the tempo of a song at 174, "Song 87" is */
    if (use && trust == 1 && me.bpm > 0 && told.q < .3 && me.q > told.q * 1.7) use = false;          // the name says one thing and every hit says another
    if (use) f = told; else g.took = false; if (trust >= 2 && told.bpm <= 0) f.bpm = hint; }
  if (f.bpm <= 0) return g; const double bpm = f.bpm; g.bpm = bpm; g.sure = (float)clampv((f.fold * B / 2.2 - 1) / 6, 0., 1.);
  // Where the beats are: the sixteenths are known to the frame; the beat is the one in four of them that carries the most
  const double beat = s.sr * 60 / bpm; double p16 = 0; agree(bpm, 4, &p16); double ph = 0; { double most = -1; for (int k = 0; k < 4; k++) { const double c = (p16 + k) / 4; double q = 0; for (size_t i = 0; i < h.at.size(); i++) { double d = h.at[i] / beat - c; d -= std::round(d); if (std::fabs(d) < .06) q += w[i]; } if (q > most) { most = q; ph = c; } } }
  // Does it hold? Each quarter of the file by itself: its hits should sit where all of them together do. A song whose tempo moves, or is two tempos, has quarters that are somewhere else, or nowhere
  { double qs[4], ps[4], ws[4], wsum = 0, qtop = 0; for (int k = 0; k < 4; k++) { qs[k] = agree(bpm, 4, &ps[k], (long)n * k / 4, (long)n * (k + 1) / 4, &ws[k]); wsum += ws[k]; } for (int k = 0; k < 4; k++) if (ws[k] > wsum * .1) qtop = std::max(qtop, qs[k]);
    for (int k = 0; k < 4; k++) { if (ws[k] < wsum * .1) continue; double d = ps[k] - p16; d -= std::round(d); const double late = std::fabs(d) * 15 / bpm; if ((qs[k] > .3 && late > .014) || qs[k] < qtop * .45) g.steady = false; } }
  // which beat is the one: the low end comes in on it more than on the others
  float l1 = 0, l2 = 0; const float kl = (float)(1 - std::exp(-DTAU * 150 / s.sr)); std::vector<float> low((size_t)(n / 64 + 2), 0.f); { double a = 0; for (int i = 0; i < n; i++) { const float x = .5f * (s.l[(size_t)i] + s.r[(size_t)i]); l1 += (x - l1) * kl; l2 += (l1 - l2) * kl; a += l2 * l2; if ((i & 63) == 63) { low[(size_t)(i >> 6)] = (float)a; a = 0; } } }
  auto lows = [&](double a, double b) { long i0 = std::max(0L, (long)(a / 64)), i1 = std::min((long)low.size(), (long)(b / 64)); double q = 0; for (long i = i0; i < i1; i++) q += low[(size_t)i]; return i1 > i0 ? q / (i1 - i0) : 0.; };
  double sum[4] = {0, 0, 0, 0}; const double ms = s.sr / 1000; for (long k = 0;; k++) { const double t = (k + ph) * beat; if (t >= n) break; const double rise = std::sqrt(lows(t - 8 * ms, t + 70 * ms)) - std::sqrt(lows(t - 90 * ms, t - 10 * ms)); if (rise > 0) sum[k & 3] += rise; }
  int one = 0; for (int k = 1; k < 4; k++) if (sum[k] > sum[one]) one = k; double next = 0; for (int k = 0; k < 4; k++) if (k != one) next = std::max(next, sum[k]); g.bar = sum[one] > 0 ? (float)clampv(1 - next / sum[one], 0., 1.) : 0;
  double first = (one + ph) * beat; while (first >= 4 * beat - 1) first -= 4 * beat; if (first < -.5 * ms) first += 4 * beat; g.first = std::max(0., first) / s.sr; return g;
}

// ---------------------------------------------------------------- its parts
// lv: how loud every bar is, in dB. low: its low end. The song is cut where one of the two changes, on a bar line, and never into less than four bars
struct Part { int bars = 8; uint8_t kind = K_CALM; std::string name; };
struct Bars { std::vector<float> lv, low; };
// The bars of some sounds together, from `first` seconds in (it may be before the file begins: a song can start in the middle of a bar)
inline Bars barsOf(const std::vector<const Sample *> &all, double bpm, double first) {
  Bars b; if (all.empty() || bpm <= 0) return b; int n = 0; for (auto *s : all) n = std::max(n, s->n()); const double sr = all[0]->sr, bar = sr * 240 / bpm; const int nb = std::max(1, (int)std::ceil((n - first * sr) / bar - .35)); b.lv.assign((size_t)nb, -90.f); b.low = b.lv;
  float l1 = 0, l2 = 0; const float kl = (float)(1 - std::exp(-DTAU * 150 / sr)); double a = 0, c = 0; long at = 0, cnt = 0; int k = 0; long end = (long)std::llround(first * sr + bar);
  for (long i = (long)std::floor(first * sr); k < nb; i++) { float x = 0; if (i >= 0 && i < n) for (auto *s : all) if (i < s->n()) x += .5f * (s->l[(size_t)i] + s->r[(size_t)i]); l1 += (x - l1) * kl; l2 += (l1 - l2) * kl; a += x * x; c += l2 * l2; cnt++; (void)at;
    if (i + 1 >= end) { b.lv[(size_t)k] = (float)(10 * std::log10(a / std::max(1L, cnt) + 1e-9)); b.low[(size_t)k] = (float)(10 * std::log10(c / std::max(1L, cnt) + 1e-9)); a = c = 0; cnt = 0; k++; end = (long)std::llround(first * sr + (k + 1) * bar); } }
  return b;
}
// Where bar 1 of the song is in a file, in seconds. A file rarely starts on a bar line: if something sounds before the first one, that is the end of bar 1, and bar 1 begins before the file does
inline double startOf(const std::vector<const Sample *> &all, const Grid &g) {
  if (all.empty() || g.bpm <= 0 || g.first < .05) return g.first; const double sr = all[0]->sr; const long n = (long)((g.first - .02) * sr);          /* the bar line is found to within a millisecond, not to the frame: the hit on it starts a hair before, and that is not the end of a bar */ double a = 0, top = 0; for (auto *s : all) { double q = 0; for (long i = 0; i < n && i < s->n(); i++) q += s->l[(size_t)i] * s->l[(size_t)i] + s->r[(size_t)i] * s->r[(size_t)i]; a += q; double z = 0; const long m = std::min<long>(s->n(), n + (long)(sr * 20)); for (long i = n; i < m; i++) z += s->l[(size_t)i] * s->l[(size_t)i] + s->r[(size_t)i] * s->r[(size_t)i]; top += z / std::max(1L, m - n); }
  return a / std::max(1L, n) > top * 3e-4 ? g.first - 240 / g.bpm : g.first;          // 35 dB under what follows is nothing
}
inline std::vector<Part> partsOf(const Bars &b, int most = MAXSEC) {
  std::vector<Part> v; const int nb = (int)b.lv.size(); if (nb < 1) return v; auto top = [](std::vector<float> q) { std::sort(q.begin(), q.end()); return q[(size_t)std::min<double>(q.size() - 1., q.size() * .9)]; }; const float loud = top(b.lv), deep = top(b.low);
  // how different a bar is from the one before, and the cuts: the largest changes first, as long as both sides keep four bars
  std::vector<float> nov((size_t)nb, 0.f); for (int i = 1; i < nb; i++) nov[(size_t)i] = std::fabs(b.lv[(size_t)i] - b.lv[(size_t)i - 1]) + .6f * std::fabs(std::max(b.low[(size_t)i], deep - 30) - std::max(b.low[(size_t)i - 1], deep - 30));
  auto need = [](int i) { return i % 8 == 0 ? 3.f : i % 4 == 0 ? 3.6f : 6.5f; }; auto worth = [&](int i) { return nov[(size_t)i] * (i % 8 == 0 ? 1.5f : i % 4 == 0 ? 1.2f : 1.f); };       // songs change every four or eight bars: a change that is not on such a line has to be a large one
  std::vector<int> cut = {0, nb}, order; for (int i = 1; i < nb; i++) if (nov[(size_t)i] >= need(i)) order.push_back(i); std::sort(order.begin(), order.end(), [&](int x, int y) { return worth(x) > worth(y); });
  for (int i : order) { bool room = true; for (int c : cut) room &= std::abs(c - i) >= 4 || (c == nb && nb - i >= 2); if (room && (int)cut.size() < most) { cut.push_back(i); std::sort(cut.begin(), cut.end()); } }
  // a stretch that goes on for long is cut every sixteen bars, so that every part can be jumped to and played with by itself
  /* a long song: every 32, 64 or 120 bars then, so that all of it fits in the parts a song can have, and none of them is longer than a part can be */
  { int step = 16; for (int t : {32, 64, 120}) if (nb / step + (int)cut.size() > most) step = t; std::vector<int> c2; for (size_t i = 0; i + 1 < cut.size(); i++) { c2.push_back(cut[i]); int len = cut[i + 1] - cut[i]; for (int at = step; len - at >= 8 && (int)(c2.size() + cut.size() - i) < most; at += step) c2.push_back(cut[i] + at); } c2.push_back(nb); cut = c2; }
  // what each of them is: as loud and as deep as the song gets is a drop; quiet is the beginning, the end or a break; and what climbs into a drop is a build
  struct Q { float lv, low, rise; }; std::vector<Q> q; for (size_t i = 0; i + 1 < cut.size(); i++) { double a = 0, c = 0; const int x0 = cut[i], x1 = cut[i + 1]; float top = -90; for (int k = x0; k < x1; k++) top = std::max(top, b.lv[(size_t)k]); int m = 0, last = x0; for (int k = x0; k < x1; k++) if (b.lv[(size_t)k] > top - 25) { a += b.lv[(size_t)k]; c += b.low[(size_t)k]; m++; last = k; } m = std::max(1, m); q.push_back({(float)(a / m), (float)(c / m), b.lv[(size_t)last] - b.lv[(size_t)x0]}); }          /* a bar of nothing in it (the tail after the last hit) says nothing about how loud the part is */
  int drops = 0, builds = 0, breaks = 0, calms = 0; for (size_t i = 0; i < q.size(); i++) { Part p; p.bars = cut[i + 1] - cut[i]; const bool full = q[i].lv >= loud - 3.5f && q[i].low >= deep - 7, quiet = q[i].lv < loud - 9 || q[i].low < deep - 18, nextFull = i + 1 < q.size() && q[i + 1].lv >= loud - 3.5f && q[i + 1].low >= deep - 7;
    if (full) { p.kind = K_DROP; p.name = drops++ ? "Drop " + std::to_string(drops) : "Drop"; } else if (nextFull && q[i].rise > 1.5f && i > 0) { p.kind = K_BUILD; p.name = builds++ ? "Build " + std::to_string(builds) : "Build"; }
    else if (i == 0) { p.kind = quiet || nextFull ? K_CALM : K_CALM; p.name = "Intro"; } else if (i + 1 == q.size() && !full) { p.kind = K_CALM; p.name = "Outro"; } else if (quiet) { p.kind = K_BREAK; p.name = breaks++ ? "Break " + std::to_string(breaks) : "Break"; } else { p.kind = K_CALM; p.name = calms++ ? "Verse " + std::to_string(calms) : "Verse"; }
    v.push_back(p); }
  return v;
}

}  // namespace ch
