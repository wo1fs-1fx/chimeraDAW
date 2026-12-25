// A frozen track plays from what it sounded like, while its instrument, its devices and its plug-ins rest. A track that is switched off rests as well, and plays nothing. What rests costs nothing (engine/rest.h).
// The sound was taken down before the fader (host/freeze.mm). So the level, the pan, the sends, the low cut, the ducking, the mute and the lanes on all of these work on a frozen track as on any other; only what was frozen in can't be turned.
// Like all audio here it has no playhead of its own: where in it we are is worked out from where the song is, so it is in time wherever the song goes, and at whatever tempo.
#pragma once
#include <memory>
#include "clips.h"
#include "wait.h"

namespace ch {

// What one track sounds like for the whole length of the song. Nothing changes it once it is made, so any thread may read it
struct Cold {
  std::shared_ptr<Sample> all, room, bare;   // with everything that is on it; what the pads of a kit send into the space by a way of their own; and bare, for those who listen to it. The last two are only there if there is something in them that somebody wants
  struct Hit { int at = 0, b = 0; float v = 0; }; std::vector<Hit> hit;          // the drums somebody heard in an audio track (HitEar, heads.h), in order: where, which band and how hard. What breathes with its kick goes on breathing with it, at the same moments
  std::vector<double> at;                    // the frame at which every quarter of a beat of the song lies in it. A song whose sections have a pace of their own isn't as even as a ruler
  double beats() const { return at.size() < 2 ? 0 : (double)(at.size() - 1) * .25; }
  double place(double p, double &spb) const { const size_t n = at.size() - 1; const double x = clampv(p * 4, 0., (double)n); const size_t i = std::min((size_t)x, n - 1); spb = (at[i + 1] - at[i]) * 4; return at[i] + (x - (double)i) * (at[i + 1] - at[i]); }
  double bend(double p) const { const size_t n = at.size() - 1, i = std::min((size_t)clampv(p * 4, 0., (double)n), n - 1); double m = 0; for (size_t k = std::max<size_t>(1, i); k <= i + 1 && k < n; k++) m = std::max(m, std::fabs(at[k + 1] - 2 * at[k] + at[k - 1])); return m / 4; }          // where the tempo climbs, the way from one of those quarters to the next is no straight line. So many frames at most lies what place says beside it
};

// Somebody takes down what a track sounds like (chill.h): bare, what its pads send into the space, and with everything that is on it
struct Spy { std::vector<float> L = std::vector<float>(MAXF), R = L, A = L, kL = L, kR = L; std::vector<Cold::Hit> hit; };

struct Ice : Thing {
  static constexpr int TAIL = 192, NV = 4, NS = 3; static constexpr double LOOSE = 32;          // at the tempo it was frozen at, what is read is in its place by itself, to the frame. Only when it lies further off than this many frames, and further than the table can be wrong (bend), the song goes at another one
  std::shared_ptr<const Cold> c; std::vector<float> L, R, A, no, kL, kR; Wait late, lateK; float g = 0, g0 = 0, sr = 48000, kd = .979f; Cold::Hit got[48]; int ng = 0; double end = -1e30, step = 0; long from = 0; int fresh = 0; bool begun = false;          // got: the drums in this buffer. g: how much of it is heard. late: it takes the place of what comes out behind the devices, so it is as late as that. from: which frame of it this buffer would begin with, if it has only just come
  struct V { Voice v[NS]; int tail = 0; bool on = false, ring = false, loose = false; } v[NV];                // ring: the song has come to its end, and what still sounds then sounds on. loose: the song goes at another tempo, because the next one is being mixed in, say. Then it is stretched like any loop, and arrives at every hit on time
  Ice(std::shared_ptr<const Cold> x, float rate, int most) : c(std::move(x)), sr(rate) { for (auto *b : {&L, &R, &A, &no, &kL, &kR}) b->assign(MAXF, 0.f); kd = std::exp(-1.f / (.001f * sr)); late.room(most + 2 * MAXF); lateK.room(most + 2 * MAXF); }
  V &spare() { V *b = nullptr; for (V &x : v) { if (!x.on) return x; if (!b || (x.tail && (!b->tail || x.tail < b->tail))) b = &x; } return *b; }

  // What it sounds like in this buffer: line says which stretches of the song that is made of
  void run(const Line *line, int lines, int n) {
    for (auto *b : {&L, &R, &A, &no, &kL, &kR}) std::fill_n(b->begin(), n, 0.f); ng = 0; const double all = c->beats(); const Sample *s[NS] = {c->all.get(), c->room.get(), c->bare.get()}; float *to[NS][2] = {{L.data(), R.data()}, {A.data(), no.data()}, {kL.data(), kR.data()}};
    for (int q = 0; q < lines; q++) {
      const Line &a = line[q]; const bool here = a.p < all - 1e-9; V *x = nullptr; for (V &z : v) if (z.on && !z.tail && !z.ring) x = &z;
      if (x && (a.cut || !here)) { if (std::fabs(end - all) < 3 * step) x->ring = true; else x->tail = TAIL; x = nullptr; }          // somewhere else: over in 4 ms, like any region. But past the end of the song it rings out
      if (here) {
        double spb; const double at = c->place(a.p, spb);
        if (!x) { x = &spare(); *x = V(); x->on = true; for (int k = 0; k < NS; k++) if (s[k]) { x->v[k].begin(s[k], at, 1, 1, 1); if (x->v[k].r.u <= 0 || !begun) x->v[k].dl = x->v[k].dr = 0; } if (!begun) { from = (long)x->v[0].r.u - a.f; fresh = 3; } }          // before its first frame there is nothing that could have been cut, and one that has just come is faded in anyway
        else if (x->loose = x->loose || std::fabs(x->v[0].r.u - at) > LOOSE + c->bend(a.p); x->loose) { x->v[0].r.steer(at, spb * a.bpf, 1); for (int k = 1; k < NS; k++) if (s[k]) { Reader r = x->v[0].r; r.s = s[k]; x->v[k].r = r; } }
        end = a.p + a.n * a.bpf; step = a.bpf; if (!c->hit.empty()) { const int u = (int)x->v[0].r.u; for (auto i = std::lower_bound(c->hit.begin(), c->hit.end(), u, [](const Cold::Hit &h, int v) { return h.at < v; }); i != c->hit.end() && i->at < u + a.n && ng < 48; ++i) got[ng++] = {a.f + i->at - u, i->b, i->v}; }
      }
      for (V &z : v) if (z.on) { const int m = z.tail ? std::min(z.tail, a.n) : a.n; bool over = true; for (int k = 0; k < NS; k++) if (s[k]) { Voice &o = z.v[k]; o.sound(to[k][0] + a.f, to[k][1] + a.f, m, 1, z.tail ? -o.g / z.tail : 0, kd); over &= o.spent && std::fabs(o.dl) + std::fabs(o.dr) < 1e-6f; } if (z.tail && (z.tail -= m) <= 0) z.on = false; if (over) z.on = false; }
    }
    begun = true;
  }
  // As late as what it stands in for. One that has just come knows what came before, so there is no hole while it catches up. f: the song's frame this buffer begins with
  void wait(Wait &w, float *l, float *r, const Sample *s, int bit, int n, int by, int64_t f) {
    if (w.end < 0) { w.stand(by); if (by > 0 && fresh & bit && s) { float a[256], b[256]; for (int i = by; i > 0;) { const int m = std::min(i, 256); for (int k = 0; k < m; k++) { const long p = from - i + k; const bool in = p >= 0 && p < s->n(); a[k] = in ? s->l[(size_t)p] : 0; b[k] = in ? s->r[(size_t)p] : 0; } w.put(a, b, m, f - i); i -= m; } } } fresh &= ~bit;
    if (by || w.cur || w.x < 1) w.run(l, r, n, by, f, sr); else w.end = std::max<int64_t>(0, w.end);
  }
  void away() { begun = false; for (V &z : v) z.on = false; late.end = lateK.end = -1; }          // nobody hears it: when it is wanted again it begins like one that has just come
  void waitAll(int n, int by, int64_t f) { wait(late, L.data(), R.data(), c->all.get(), 1, n, by, f); }
  void waitKey(int n, int by, int64_t f) { if (!c->bare) { std::copy_n(L.begin(), n, kL.begin()); std::copy_n(R.begin(), n, kR.begin()); } wait(lateK, kL.data(), kR.data(), (c->bare ? c->bare : c->all).get(), 2, n, by, f); }          // nobody listened to it when it was frozen: then what it sounds like with everything on it has to do
};
}  // namespace ch
