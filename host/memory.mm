// The last two minutes of what was played (memory.h). Nothing in here knows of the app: it is given an engine, and tests/memory.cpp gives it one of its own.
#include "memory.h"
#include <pthread.h>
#include <unistd.h>

namespace ch {
void Memory::open(Engine *eng) {
  close(); e = eng; off = false; at = -1; th = std::thread([this] { pthread_setname_np("chimera.memory"); pthread_set_qos_class_self_np(QOS_CLASS_USER_INITIATED, 0); while (!off) { drain(); std::unique_lock<std::mutex> g(wm); cv.wait_for(g, std::chrono::milliseconds(200), [this] { return off.load(); }); } });
}
void Memory::close() { { std::lock_guard<std::mutex> g(wm); off = true; } cv.notify_all(); if (th.joinable()) th.join(); std::lock_guard<std::mutex> g(m); past.clear(); bytes = 0; thin = 0; at = -1; e = nullptr; if (since) *since = INT64_MAX; }
void Memory::watch(Head *h) { std::lock_guard<std::mutex> g(m); for (auto &s : on) if (s.h == h) return; Strand s; s.h = h; on.push_back(s); }
void Memory::leave(Head *h) { std::lock_guard<std::mutex> g(m); on.erase(std::remove_if(on.begin(), on.end(), [&](const Strand &s) { return s.h == h; }), on.end()); }          // what is already here of it goes with its pages
int Memory::of(const Head *h) { std::lock_guard<std::mutex> g(m); for (auto &s : on) if (s.h == h && s.in) return s.id; return 0; }
int64_t Memory::firstOf(int id) const { if (!id) return begin; for (auto &s : on) if (s.id == id) return std::max({begin, bare, s.since}); return INT64_MAX; }
int64_t Memory::first(int id) { std::lock_guard<std::mutex> g(m); return firstOf(id); }
int64_t Memory::last(int id) { drain(); std::lock_guard<std::mutex> g(m); if (!e || at < 0) return 0; if (!id) return (int64_t)e->master.w.load(std::memory_order_acquire); for (auto &s : on) if (s.id == id) return (int64_t)s.h->tap.w.load(std::memory_order_acquire) + s.off; return 0; }
size_t Memory::room() { std::lock_guard<std::mutex> g(m); size_t n = bytes; for (auto &p : past) if (p.mix) n += PAGE * 6; return n; }

// n frames out of a tap, and how loud the loudest of them is. What was before its first one is silence
float Memory::copy(const Tap &t, int64_t from, int n, float *o) {
  float top = 0; for (int i = 0; i < n; i++) { const int64_t f = from + i; if (f < 0) { o[i * 2] = o[i * 2 + 1] = 0; continue; } const size_t k = (size_t)((uint64_t)f & (Tap::N - 1)) * 2; for (int c = 0; c < 2; c++) { const float v = t.d[k + (size_t)c]; o[i * 2 + c] = v; top = std::max(top, std::fabs(v)); } } return top;
}
void Memory::drain() {
  std::lock_guard<std::mutex> g(m); if (!e) return; uint64_t mw = 0; std::vector<uint64_t> w(on.size()); bool calm = false;
  for (int k = 0; k < 200 && !calm; k++) { const uint32_t r = e->rounds.load(std::memory_order_acquire); if (r & 1) { usleep(50); continue; } mw = e->master.w.load(std::memory_order_acquire); for (size_t i = 0; i < on.size(); i++) w[i] = on[i].h->tap.w.load(std::memory_order_acquire); calm = e->rounds.load(std::memory_order_acquire) == r; }          // between two buffers, so that all of them are at the same place
  if (!calm) return; const int64_t now = (int64_t)mw; if (at < 0) at = begin = bare = now;
  if (now - at > (int64_t)Tap::N - 3 * MAXF) { past.clear(); bytes = 0; thin = 0; at = begin = bare = now - 2 * PAGE; }          // it came too late, and the engine has written over what wasn't fetched. What was before that no longer joins on to what comes, so it begins anew
  for (size_t i = 0; i < on.size(); i++) if (Strand &s = on[i]; w[i] > 0) if (const int64_t o = now - (int64_t)w[i]; !s.in || o != s.off) { s.in = true; s.off = o; s.id = ++ids; s.since = std::max(o, at); }
  while (now - at >= PAGE) { take(at); at += PAGE; } trim(); if (since) *since = begin - (int64_t)e->sr;
}
void Memory::take(int64_t a) {
  Page p; p.f = a; if (copy(e->master, a, PAGE, x.data()) > .5f / 8388607) { p.mix.reset(new uint8_t[PAGE * 6]); for (int i = 0; i < PAGE * 2; i++) { const int32_t v = (int32_t)std::lrint(clampv(x[(size_t)i], -1.f, 1.f) * 8388607.f); uint8_t *o = p.mix.get() + i * 3; o[0] = (uint8_t)v; o[1] = (uint8_t)(v >> 8); o[2] = (uint8_t)(v >> 16); } }
  for (auto &s : on) if (s.in) if (const float top = copy(s.h->tap, a - s.off, PAGE, x.data()); top > 1e-6f) { One o; o.id = s.id; o.top = top; o.d.reset(new int16_t[PAGE * 2]); const float k = 32767 / top; for (int i = 0; i < PAGE * 2; i++) o.d[(size_t)i] = (int16_t)std::lrint(x[(size_t)i] * k); bytes += PAGE * 4; p.one.push_back(std::move(o)); }
  if (p.mix || !p.one.empty()) past.push_back(std::move(p));          // what is quieter than the last bit is nothing
}
void Memory::trim() {
  const size_t most = (size_t)(SECS * e->sr / PAGE) + 2; while (past.size() > most) { bytes -= past.front().one.size() * PAGE * 4; begin = past.front().f + PAGE; past.pop_front(); if (thin) thin--; }
  while (bytes > MOST && thin < past.size()) { Page &p = past[thin++]; bytes -= p.one.size() * PAGE * 4; bare = p.f + PAGE; p.one.clear(); p.one.shrink_to_fit(); }
}
bool Memory::read(int id, int64_t a, int64_t n, float *l, float *r) {
  drain(); std::lock_guard<std::mutex> g(m); if (!e || at < 0 || n <= 0 || a < firstOf(id)) return false; std::fill(l, l + n, 0.f); std::fill(r, r + n, 0.f); const int64_t b = a + n;
  auto i = std::lower_bound(past.begin(), past.end(), a - PAGE + 1, [](const Page &p, int64_t f) { return p.f < f; }); for (; i != past.end() && i->f < b; ++i) {
    const int64_t s = std::max(a, i->f), z = std::min(b, i->f + PAGE); if (!id) { if (const uint8_t *d = i->mix.get()) for (int64_t f = s; f < z; f++) for (int c = 0; c < 2; c++) { const uint8_t *o = d + ((f - i->f) * 2 + c) * 3; (c ? r : l)[f - a] = (float)((int32_t)((uint32_t)o[0] << 8 | (uint32_t)o[1] << 16 | (uint32_t)o[2] << 24) >> 8) / 8388607.f; } continue; }
    for (auto &o : i->one) if (o.id == id) { const float k = o.top / 32767; const int16_t *d = o.d.get(); for (int64_t f = s; f < z; f++) { l[f - a] = (float)d[(f - i->f) * 2] * k; r[f - a] = (float)d[(f - i->f) * 2 + 1] * k; } }
  }
  if (b <= at) return true; const Tap *t = &e->master; int64_t o = 0; if (id) for (auto &s : on) if (s.id == id) { t = &s.h->tap; o = s.off; } if (b > (int64_t)t->w.load(std::memory_order_acquire) + o) return false;          // the last bit hasn't filled a page yet and is still where the engine left it
  const int64_t s = std::max(a, at); std::vector<float> y((size_t)(b - s) * 2); copy(*t, s - o, (int)(b - s), y.data()); for (int64_t f = s; f < b; f++) { l[f - a] = y[(size_t)(f - s) * 2]; r[f - a] = y[(size_t)(f - s) * 2 + 1]; } return true;
}

bool Memory::hold(int id, const std::vector<Went> &v, double now, int ahead, Sample &s, std::vector<Tick> &t) {
  if (!e || v.empty()) return false; const double sr = e->sr; const int64_t most = (int64_t)(SECS * sr); struct Run { size_t k0, k1; int64_t a, b; }; auto place = [&](double f, const Went &w) { return f + w.lag - ahead; }; s.sr = sr;
  for (int again = 0; again < 2; again++) {          // the memory goes on while this is read. If the oldest of it has just gone, once more without its first half second
    s.l.clear(); s.r.clear(); t.clear(); const int64_t old = first(id) + (again ? (int64_t)(sr / 2) : 0), made = last(id); std::vector<Run> run;          // made: on a Mac that is very busy the clock says that something is heard which the engine hasn't got ready yet
    for (size_t k = 0; k < v.size() && (double)v[k].f < now; k++) { if (v[k].still) continue; Run q; q.k0 = k; while (k + 1 < v.size() && !v[k + 1].still && (double)v[k + 1].f < now) k++; q.k1 = k; double end = now; if (k + 1 < v.size()) end = std::min(end, (double)v[k + 1].f + 2 * sr); for (size_t z = k + 1; z < v.size(); z++) if (!v[z].still) { end = std::min(end, (double)v[z].f); break; } q.a = std::max(old, (int64_t)std::floor(place((double)v[q.k0].f, v[q.k0]))); q.b = std::min(made, (int64_t)std::floor(place(end, v[q.k1]))); if (q.b > q.a) run.push_back(q); }
    int64_t n = 0, o = 0; size_t from = run.size(); while (from > 0 && n < most) { Run &q = run[--from]; q.a = std::max(q.a, q.b - (most - n)); n += q.b - q.a; } if (n < (int64_t)(sr / 2)) return false; /* less than half a second is nothing to choose from: a track that has just been added has a sliver of silence */ s.l.resize((size_t)n); s.r.resize((size_t)n); bool ok = true;
    for (size_t i = from; i < run.size() && ok; i++) {
      const Run &q = run[i]; ok = read(id, q.a, q.b - q.a, s.l.data() + o, s.r.data() + o);
      for (size_t k = q.k0; k <= q.k1; k++) { const Went &w = v[k]; if (!(w.bpf > 0)) continue; const double end = std::min(now, k + 1 < v.size() ? (double)v[k + 1].f : now); for (int64_t b = (int64_t)std::ceil(w.p - w.s0 - 1e-3);; b++) { const double f = (double)w.f + (w.s0 + (double)b - w.p) / w.bpf; if (f >= end - 1e-6) break; Tick x; x.f = place(f, w) - (double)q.a + (double)o; x.n = (int)b; x.uid = w.uid; if (x.f < (double)o - .5) continue; x.f = std::max(0., x.f); if (!t.empty() && t.back().uid == x.uid && t.back().n == x.n && x.f - t.back().f < CHUNK * 2) t.back() = x; else t.push_back(x); } }          // the line that comes right after a jump knows the place better than the first
      o += q.b - q.a;
    }
    if (ok) return true;
  }
  return false;
}

// ---------------------------------------------------------------- where to cut
double Memory::frameOf(const std::vector<Went> &v, double c) { const Went *w = nullptr; for (auto &q : v) if (!w || q.beat <= c + 1e-6) w = &q; return w && w->bpf > 0 ? (double)w->f + (c - w->beat) / w->bpf : 0; }
double Memory::soon(const std::vector<Went> &v, double now) { const Went *w = nullptr; for (auto &q : v) if ((double)q.f <= now) w = &q; if (!w || w->still || !(w->bpf > 0)) return 0; const double in = (w->at(now) - w->s0) / 4, left = (std::ceil(in - 1e-9) - in) * 4; return left > 1e-6 && left <= 1 ? now + left / w->bpf : 0; }
// The clock runs on evenly through every jump and every time round, so eight bars are thirty-two beats of the clock back from the last bar line. Bar lines are where the sections have them. Only if the song stood still is that where it begins
bool Memory::span(const std::vector<Went> &v, double sr, double now, double from, int bars, Span &s) {
  constexpr double T = 1.5; int z = (int)v.size() - 1; while (z >= 0 && (double)v[(size_t)z].f > now) z--;          // T: frames by which two places may differ that are the same
  for (;;) {
    while (z >= 0 && v[(size_t)z].still) z--; if (z < 0) return false; int a = z; while (a > 0 && !v[(size_t)a - 1].still) a--; const double end = (size_t)z + 1 < v.size() ? std::min(now, (double)v[(size_t)z + 1].f) : now, start = std::max(from, (double)v[(size_t)a].f); if (end <= from) return false;
    double c1 = 0; bool got = false; for (int k = z; k >= a && !got; k--) {          // the last bar line in it
      const Went &w = v[(size_t)k]; if (!(w.bpf > 0)) continue; const double to = k < z ? (double)v[(size_t)k + 1].f : end, line = w.s0 + std::floor((w.at(to) - w.s0 + T * w.bpf) / 4) * 4, f = (double)w.f + (line - w.p) / w.bpf; const bool same = k > a && v[(size_t)k - 1].s0 == w.s0 && v[(size_t)k - 1].uid == w.uid;          // after a jump the first 32 frames are played from a whole one, and it is the line after them that knows the exact place
      if (f >= start - T && f >= (double)w.f - (same ? CHUNK + 2 : T)) { c1 = w.clock(f); got = true; }
    }
    const auto at = [&](double f) { int k = a; while (k < z && (double)v[(size_t)k + 1].f <= f + T) k++; return k; }; if (!got) { const Went &w = v[(size_t)z]; c1 = std::floor(w.clock(end) - w.clock((double)w.f) + 1e-6) + w.clock((double)w.f); }          // round and round a part of a bar, in which no bar line ever comes: then from beat to beat
    const Went &w0 = v[(size_t)at(start)]; const double c = w0.clock(start); int n = std::min(bars, (int)std::floor((c1 - c + T * w0.bpf) / 4)); if (n < 1) { z = a - 1; continue; }
    s.bars = n; s.beats = n * 4.; s.c0 = c1 - s.beats; s.f0 = frameOf(v, s.c0); s.f1 = frameOf(v, c1); const int k0 = at(s.f0), k1 = at(s.f1 - 2 * T); const Went &w = v[(size_t)k0]; s.even = true; for (int k = k0; k <= k1; k++) s.even &= std::fabs(v[(size_t)k].bpf - w.bpf) < 1e-7 * w.bpf; s.bpm = s.even ? w.bpf * sr * 60 : s.beats * 60 * sr / (s.f1 - s.f0); s.bpm = std::round(s.bpm * 1e6) / 1e6;
    s.lag = v[(size_t)k1].lag; s.uid = w.uid; s.p = w.at(s.f0); s.at = s.p - w.s0; for (double *q : {&s.at, &s.p}) if (std::fabs(*q - std::round(*q)) < .01) *q = std::round(*q); s.at = std::max(0., s.at); return true;
  }
}
// How alike the two are decides how much of each: two times the same add up to one of them, two different ones to the same loudness
void Memory::seam(float *l, float *r, int64_t n, const float *bl, const float *br, int d) {
  d = (int)std::min<int64_t>(d, n / 2); if (d < 2) return; float *a[2] = {l + n - d, r + n - d}; const float *b[2] = {bl, br}; double xx = 1e-20, yy = 1e-20, xy = 0; for (int c = 0; c < 2; c++) for (int i = 0; i < d; i++) { xx += (double)a[c][i] * a[c][i]; yy += (double)b[c][i] * b[c][i]; xy += (double)a[c][i] * b[c][i]; } const double q = clampv(xy / std::sqrt(xx * yy), 0., 1.);
  for (int i = 0; i < d; i++) { const double t = (i + 1.) / d, s = t * t * (3 - 2 * t), k = 1 / std::sqrt((1 - s) * (1 - s) + s * s + 2 * q * s * (1 - s)); for (int c = 0; c < 2; c++) a[c][i] = (float)(k * ((1 - s) * a[c][i] + s * b[c][i])); }
}
}  // namespace ch
