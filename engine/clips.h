// Your own audio on the song's clock: the reader, the clips on an audio track, and the pads of the sampler and the drums.
//
// A clip has no playhead. Its place in the file is worked out from where the song is, every time, so a clip that is dropped
// in, cut, looped or jumped into while the music runs is already in time. When the file's tempo is the song's tempo the
// samples come out exactly as they went in. When it isn't, the reader keeps the pitch and keeps its appointments.
#pragma once
#include <sys/mman.h>
#include <new>
#include "bow.h"
#include "dsp.h"
#include "seq.h"
#include "song.h"

namespace ch {

// Room for a whole song. What malloc gets back of such blocks it keeps for later, and seldom finds a use for it, because the next song is longer or shorter: sixty songs one after the other left 1.6 GB behind that nobody used (macOS 26). So they are asked of the system itself, and go back to it
template <class T> struct Roomy {
  using value_type = T; static constexpr size_t LARGE = 1 << 20; Roomy() = default; template <class U> Roomy(const Roomy<U> &) {} template <class U> bool operator==(const Roomy<U> &) const { return true; }
  T *allocate(size_t n) { const size_t z = n * sizeof(T); if (z < LARGE) return (T *)::operator new(z); void *p = mmap(nullptr, z, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANON, -1, 0); if (p == MAP_FAILED) throw std::bad_alloc(); return (T *)p; }
  void deallocate(T *p, size_t n) { const size_t z = n * sizeof(T); if (z < LARGE) ::operator delete(p); else munmap(p, z); }
};
using Long = std::vector<float, Roomy<float>>;

// A sound in memory. Nothing changes it once it is made, so any thread may read it.
struct Sample {
  Long l, r; double sr = 48000, bpm = 174; int steps = 64; std::string name, path; std::vector<float> ov;
  std::vector<int32_t> on;                   // where its hits start, in frames, in order
  int n() const { return (int)l.size(); }
};
struct Thing { virtual ~Thing() {} };        // something the audio thread is handed, and hands back when it is done with it

// ---------------------------------------------------------------- reading between the samples: sixteen-point sinc, four cutoffs for playing faster
struct Sinc {
  static constexpr int T = 16, P = 256; float t[4][P + 1][T];
  Sinc() {
    auto bess = [](double x) { double s = 1, q = 1; for (int k = 1; k < 24; k++) { q *= x / 2 / k * (x / 2 / k); s += q; } return s; }; static const double FC[4] = {.965, .70, .49, .33}; const double B = 8.2, I0 = bess(B);
    for (int c = 0; c < 4; c++) for (int p = 0; p <= P; p++) { double sum = 0, w[T]; for (int i = 0; i < T; i++) { double x = i - (T / 2 - 1) - (double)p / P, u = x / (T / 2), a = x * FC[c] * M_PI; w[i] = u * u >= 1 ? 0 : (std::fabs(a) < 1e-9 ? 1 : std::sin(a) / a) * bess(B * std::sqrt(1 - u * u)) / I0; sum += w[i]; } for (int i = 0; i < T; i++) t[c][p][i] = (float)(w[i] / sum); }
  }
  static const Sinc &get() { static const Sinc s; return s; }                // built on the main thread, before any sound
  static int pick(double rate) { return rate <= 1.03 ? 0 : rate <= 1.42 ? 1 : rate <= 2.03 ? 2 : 3; }
};

// ---------------------------------------------------------------- the reader
// The clock says which place in the sample should be sounding now. Reading at the sample's own speed drifts away from that
// place when the tempos differ. So the reader steps back or ahead now and then, to a spot where the wave looks the same, and
// crosses over there; and it arrives at every hit exactly on time, so stretched drums stay tight.
// Places are counted along the direction of play: a reversed sample counts down its file, and up here.
struct Reader {
  static constexpr int LOCK = 144, CROSS = 400, NEAR = 400, FAR = 1960, LOOK = 512; static constexpr double DRIFT = 900;
  const Sample *s = nullptr; int dir = 1; double u = 0, v = 0; int xn = 0, xi = 0; float rho = 1; int hit = 0, done = -1; double met = -1e18;
  float amp = 1, was = 1;                    // a tail that is stretched out of itself steps back to where it was louder: amp keeps it fading

  void start(const Sample *q, double place, int d) {
    s = q; dir = d; u = std::floor(place + .5); xn = xi = 0; done = -1; hit = 0; amp = was = 1; const int m = (int)s->on.size(); while (hit < m && due(hit) <= std::ceil(place)) hit++; if (hit > 0 && due(hit - 1) >= place - 1) done = hit - 1;
  }
  double due(int i) const { return dir > 0 ? s->on[(size_t)i] : -(double)s->on[s->on.size() - 1 - (size_t)i]; }                    // its hits in the order they come, along the direction of play
  double rest() const { return dir > 0 ? s->n() - u : 1 - u; }               // how much of the file is left
  int until(double rate) const { double e = rest(); return e <= 0 ? 0 : (int)std::min(1e8, std::ceil(e / rate - 1e-9)); }
  float mono(long p) const { if (dir < 0) p = -p; return p >= 0 && p < s->n() ? s->l[(size_t)p] + s->r[(size_t)p] : 0.f; }
  void cross(double to, int len, float alike, float level = 1) { v = u; u = to; xn = std::max(8, len); xi = 0; rho = clampv(alike, 0.f, 1.f); was = amp; amp = level; }

  // Carry on from somewhere between NEAR and `limit` frames behind us (or ahead), where the wave goes on the way it was going. It takes `len` frames to cross over
  void seek(double drift, int limit, int len) {
    int far = std::min(FAR, limit), sg = drift > 0 ? -1 : 1; if (far < NEAR) { if (limit >= 48) cross(u + sg * std::min<double>(std::fabs(drift), limit), std::min(len, std::max(64, limit / 2)), 0); return; }
    constexpr int D = 4, K = LOOK / D, NX = (FAR + LOOK) / D + 4; float x[NX]; far = far / D * D; long at = (long)u, base = at + (sg < 0 ? -far : 0); int nx = std::min(NX, (far + LOOK) / D); for (int i = 0; i < nx; i++) { float a = 0; for (int j = 0; j < D; j++) a += mono(base + i * D + j); x[i] = a; }
    const float *A = x + (sg < 0 ? far / D : 0); float ea = 1e-9f; for (int i = 0; i < K; i++) ea += A[i] * A[i]; if (ea < 1e-4f) { cross(u + sg * std::min<double>(std::fabs(drift), far), std::min(len, CROSS / 2), 0); return; }     // quiet here: just go where we belong
    float best = -1e9f, like = 0; int bj = far; for (int j = NEAR / D; j <= far / D; j++) { const float *b = A + sg * j; float c = 0, e = 1e-9f; for (int i = 0; i < K; i++) { c += A[i] * b[i]; e += b[i] * b[i]; } float r = c / std::sqrt(ea * e), sc = r - .12f * (float)(std::fabs(drift + sg * j * D) / 1000); if (sc > best) { best = sc; bj = j * D; like = r; } }
    float fb = -1e9f, up = 1; int fj = bj; for (int j = std::max(NEAR - D, bj - D); j <= bj + D; j++) { float c = 0, e = 1e-9f, a2 = 1e-9f; for (int i = 0; i < LOOK; i += 2) { float a = mono(at + i), b = mono(at + sg * j + i); c += a * b; e += b * b; a2 += a * a; } float r = c / std::sqrt(a2 * e); if (r > fb) { fb = r; fj = j; up = std::sqrt(a2 / e); } }
    cross(u + sg * fj, len, std::max(like, fb), clampv(amp * up, .02f, 1.f));
  }
  // Once a chunk. place: where the clock says we belong. sp: how fast that moves. rate: how fast we read. pin: a place that is due at its moment like a hit, though nothing need begin there (host/cross.h)
  void steer(double place, double sp, double rate, double pin = 1e18) {
    const int lock = dir > 0 ? LOCK : 1200; if (xi < xn) return; double drift = u - place; if (std::fabs(rate - sp) < 1e-7 && std::fabs(drift) < 2) return; int len = CROSS, most = FAR;
    {
      const int m = (int)s->on.size(); while (hit < m && due(hit) <= place) hit++; const double from = hit > 0 ? due(hit - 1) + (dir > 0 ? 560 : 8) : -1e9;      // the body of the last hit is never played twice
      if (drift > 0) most = (int)std::min<double>(most, std::max(0., u - from));
      const bool pinned = pin < 1e17 && pin > place && (hit >= m || pin < due(hit) - 1); if (hit < m || pinned) {
        double o = pinned ? pin : due(hit), left = (o - place) / std::max(sp, 1e-6); if (left <= lock) { if ((pinned ? met != pin : done != hit) && std::fabs(u + rate * left - o) > 3) cross(o - rate * left, std::min((int)left, dir > 0 ? LOCK : CROSS), .25f); if (pinned) met = pin; else done = hit; return; }       // a hit is due: be there when it is
        if (drift > 48 && o - u < rate * (CROSS + 80 + (dir > 0 ? 0 : lock))) { seek(std::max(drift, (double)NEAR), (int)std::min<double>(FAR, std::max(0., u - (hit > 0 ? due(hit - 1) + (dir > 0 ? 200 : 8) : dir > 0 ? 0. : -1e9))), clampv((int)std::min((o - u) / rate - 40, left - lock - CHUNK), 24, CROSS)); return; }     // it would sound the next hit early: stay in the tail of this one
        len = std::min(len, (int)left - lock - CHUNK); if (len < 96) return;     // no time to cross over before the next hit, which will put us right anyway
        if (drift < 0) most = (int)clampv(-drift + (o - place) * (1 - rate / sp) - 120, 0., (double)most);           // nor skip past it
      }
    }
    if (std::fabs(drift) > 24000) cross(place, CROSS / 2, 0); else if (std::fabs(drift) > DRIFT) seek(drift, most, len);
  }
  inline void read(double at, const float (*tab)[Sinc::T], float &a, float &b) const {
    double q = dir > 0 ? at : -at, fl = std::floor(q); long i = (long)fl - (Sinc::T / 2 - 1); float f = (float)(q - fl) * Sinc::P; int p = (int)f; f -= p; const float *A = tab[p], *B = tab[p + 1]; a = b = 0; int N = s->n(); if (i >= N || i + Sinc::T <= 0) return;
    if (i >= 0 && i + Sinc::T <= N) { const float *l = &s->l[(size_t)i], *r = &s->r[(size_t)i]; for (int k = 0; k < Sinc::T; k++) { float w = A[k] + (B[k] - A[k]) * f; a += l[k] * w; b += r[k] * w; } } else for (int k = 0; k < Sinc::T; k++) { long j = i + k; if (j < 0 || j >= N) continue; float w = A[k] + (B[k] - A[k]) * f; a += s->l[(size_t)j] * w; b += s->r[(size_t)j] * w; }
  }
  inline void whole(double at, float &a, float &b) const { long i = (long)(dir > 0 ? at : -at); if (i >= 0 && i < s->n()) { a = s->l[(size_t)i]; b = s->r[(size_t)i]; } else a = b = 0; }
  // n frames, added to L and R, the level starting at g and moving by gs a frame
  void run(float *L, float *R, int n, double rate, float g, float gs) {
    const auto *tab = Sinc::get().t[Sinc::pick(rate)]; bool w1 = rate == 1 && u == std::floor(u), w2 = rate == 1 && v == std::floor(v);
    for (int i = 0; i < n; i++) {
      float a, b; if (w1) whole(u, a, b); else read(u, tab, a, b); u += rate; a *= amp; b *= amp; if (amp < 1) amp = std::min(1.f, amp + (1.0001f - amp) * 1.25e-4f);
      if (xi < xn) { float c, d; if (w2) whole(v, c, d); else read(v, tab, c, d); v += rate; c *= was; d *= was; float t = (xi + .5f) / xn, q = t * t * (3 - 2 * t), p = 1 - q, k = 1 / std::sqrt(q * q + p * p + 2 * rho * q * p); a = (a * q + c * p) * k; b = (b * q + d * p) * k; xi++; }
      L[i] += a * g; R[i] += b * g; g += gs;
    }
  }
  void peek(double rate, float &a, float &b) const { if (rate == 1 && u == std::floor(u)) whole(u, a, b); else read(u, Sinc::get().t[Sinc::pick(rate)], a, b); }
};

// What every voice shares. A cut lands wherever you made it, rarely where the wave crosses zero. Instead of fading the start
// (and dulling a kick), the jump itself is taken out: an offset that begins exactly opposite and is gone in a few milliseconds.
struct Voice {
  Reader r; float g = 0, dl = 0, dr = 0, ll = 0, lr = 0; bool on = false, spent = false;
  void begin(const Sample *s, double place, int dir, double rate, float level) { r.start(s, place, dir); on = true; spent = r.until(rate) <= 0; g = level; float a, b; r.peek(rate, a, b); dl = -a * g; dr = -b * g; ll = lr = 0; }
  void again(double place, double rate) { Reader q = r; q.start(r.s, place, r.dir); float a, b; q.peek(rate, a, b); dl += ll - a * g; dr += lr - b * g; r = q; spent = r.until(rate) <= 0; }       // round once more
  void settle(float *L, float *R, int n, float kd) { if (std::fabs(dl) + std::fabs(dr) < 1e-6f) { dl = dr = 0; return; } for (int i = 0; i < n; i++) { L[i] += dl; R[i] += dr; dl *= kd; dr *= kd; } }
  // n frames, whatever the voice is doing. The file may run out on the way; then its last sample settles instead of stopping dead
  void sound(float *L, float *R, int n, double rate, float gs, float kd) {
    int m = spent ? 0 : std::min(n, r.until(rate)); if (m > 0) { float bl = L[m - 1], br = R[m - 1]; r.run(L, R, m, rate, g, gs); ll = L[m - 1] - bl; lr = R[m - 1] - br; }
    if (m < n && !spent) { settle(L, R, m, kd); spent = true; dl += ll; dr += lr; settle(L + m, R + m, n - m, kd); } else settle(L, R, n, kd); g += gs * n;
  }
};

// ---------------------------------------------------------------- clips
enum Sync : uint8_t { SY_PITCH, SY_TAPE, SY_OFF };   // keep the pitch; speed and pitch together, like tape; leave it alone
struct Clip {                                // in beats along the song, except `off`
  int id = 0; double at = 0, end = 0; const Sample *s = nullptr; double off = 0, spb = 16551.7; double loop = 0; float gain = 1, semis = 0; double fin = 0, fout = 0; int8_t dir = 1; uint8_t sync = SY_PITCH; double oa = 0, oe = 0, oin = 0, oout = 0, pre = 0, post = 0;          // if it is only a piece of a region (host/comp.h): oa, oe, oin, oout: where that begins and ends, and the fades it has as a whole. pre, post: how much of the fades of the piece itself lies outside of it
  Bow bi, bo, obi, obo; struct Glide { double a = 0, z = 0; float g = 1; Bow b; bool on(double p, double q) const { return z > a && q > a && p < z; } } gl, gr; bool on = false; double pin = 1e18;          // the shapes of those four fades. gl, gr: it is one recording with the region before it, or after it, and they cross over: then nothing has to cross but their levels, from beat a to z; g is that of the other one. on: whoever ends where it begins, in the same place of the file, just plays on. pin: where in the file the next pin is, whether this piece reaches it or not (host/cross.h)
  // off: the place in the file where it starts, in frames along the direction of play. spb: how much of the file a beat takes. loop: it goes round every so many beats
  bool same(const Clip &o) const { return s == o.s && dir == o.dir && sync == o.sync && semis == o.semis && std::fabs(spb - o.spb) < 1e-6 && loop == o.loop; }
  bool goesOn(const Clip &o) const { return s == o.s && dir == o.dir && sync == o.sync && semis == o.semis && std::fabs(spb / o.spb - 1) < .08 && loop == o.loop; }          // the same sound, read on at much the same pace: where a song that was played by people gets a little faster, it is cut, and nobody is to hear the cut
};
struct ClipSet : Thing { std::vector<Clip> c; std::vector<std::shared_ptr<Sample>> hold; int dice = -1; std::vector<double> far; void sum() { far.clear(); if (c.size() < 24) return; double m = -1e18; for (auto &x : c) far.push_back(m = std::max(m, x.end)); } size_t from(double p) const { return far.size() != c.size() ? 0 : (size_t)(std::upper_bound(far.begin(), far.end(), p) - far.begin()); } };              // in order. hold keeps the audio alive for as long as anyone may read it. dice: the track whose dice its bars go by, or -1 for its own: the pieces of one stem are played with together. far: how far everything up to each of them reaches, so that nobody has to look through thousands of pieces for the ones that sound now: from(p) is the first that isn't over at p
struct Line { int f, n; double p, bpf; bool cut; double s0 = 0; float sl = 0; uint32_t lap = 0; const Conductor *song = nullptr; double own = 0; };  // a stretch of this buffer that is one unbroken piece of the song: p beats along it at frame f, bpf beats a frame. cut: the song jumped here. s0, sl: where on the line its section starts, and how long that is. lap: which time round this is. song, own: its sections, and how many beats a frame is at the song's own tempo, for what has to know how long a stretch of the line takes

// ---------------------------------------------------------------- keeping it fresh: a bar of a stem played another way
// Which way is worked out from the place in the song, which time round this is, and the dice. So it is the same whoever asks (the audio thread, a bounce, the window that
// draws it), and another the next time round, if that is wanted. fill: how often the end of a phrase is played with; swap: how often a bar gives way to another; chop: how often one is cut up
struct Fresh { float fill = 0, swap = 0, chop = 0; uint32_t seed = 1; bool laps = true; bool operator==(const Fresh &) const = default; bool any() const { return fill > 0 || swap > 0 || chop > 0; } };
enum Deal : uint8_t { DL_NONE, DL_STUTTER, DL_ROLL, DL_REST, DL_HALF, DL_SWAP, DL_CHOP };        // the end stutters; the end rolls; the end rests; half speed; another bar instead; a piece of it twice
struct Dealt { uint8_t kind = DL_NONE; int8_t arg = 0; };                    // arg: a small one (only the last half beat); or how many bars away the other bar is; or which chop
inline float roll(uint32_t lane, uint32_t k, uint32_t r);
inline uint32_t freshKey(const Fresh &f, int slot, double s0, uint32_t lap) { return f.seed * 2654435761u + (uint32_t)slot * 40503u + (uint32_t)std::lround(s0 / 4) * 9176u + (f.laps ? lap : 0u) * 6113u; }
inline Dealt dealFor(const Fresh &f, uint32_t key, int bar, int bars) {
  Dealt d; if (bars < 2 || bar < 0 || bar >= bars) return d; auto r = [&](uint32_t n) { return roll(key, (uint32_t)bar, n); }; const bool last = bar == bars - 1;
  if (last) { if (r(11) < f.fill) { const float q = r(12); d.kind = q < .34f ? DL_STUTTER : q < .62f ? DL_ROLL : q < .84f ? DL_REST : DL_HALF; } return d; }             // the last bar of a section: whatever happens there leads into the next
  if (bar % 4 == 3 && r(13) < f.fill * .5f) { d.kind = r(14) < .6f ? DL_STUTTER : DL_REST; d.arg = 1; return d; }
  if (bar > 0 && r(15) < f.swap) { const float q = r(16); int by = q < .4f ? -1 : q < .7f ? -2 : 1; if (bar + by < 0 || bar + by >= bars - 1) by = -1; d.kind = DL_SWAP; d.arg = (int8_t)by; return d; }
  if (r(17) < f.chop) { d.kind = DL_CHOP; d.arg = (int8_t)std::min(2, (int)(r(18) * 3)); } return d;
}
// Where in its bar a moment is read from instead, q beats into the bar: the place (in beats from the start of the bar; it may lie in another bar), how fast it moves, how loud. end: where this piece of the bar stops
struct Warp { double src, rate, end; float gain; };
inline Warp warpAt(const Dealt &d, double q) {
  Warp w{q, 1, 4, 1}; switch (d.kind) {
    case DL_STUTTER: { const double a = d.arg ? 3.5 : 3; if (q < a) w.end = a; else { const double k = std::floor((q - a) / .25 + 1e-9); w.src = a + (q - a - k * .25); w.end = std::min(4., a + (k + 1) * .25); } break; }
    case DL_ROLL: { if (q < 2) { w.end = 2; break; } const double a = q < 3 ? 2 : q < 3.5 ? 3 : 3.5, sl = q < 3 ? .5 : q < 3.5 ? .25 : .125, k = std::floor((q - a) / sl + 1e-9); w.src = 3 + (q - a - k * sl); w.end = std::min(4., a + (k + 1) * sl); break; }      // the hit on the last beat, again and again, faster and faster
    case DL_REST: { const double a = d.arg ? 3.5 : 3; if (q < a) w.end = a; else w.gain = 0; break; }
    case DL_HALF: w.src = q * .5; w.rate = .5; break;
    case DL_SWAP: w.src = q + 4. * d.arg; break;
    case DL_CHOP: { static const double A[3][3] = {{2, 3, 0}, {3, 4, 2}, {1.5, 2, 1}}; const double *c = A[clampv((int)d.arg, 0, 2)], sl = (c[1] - c[0]) * .5; if (q < c[0]) w.end = c[0]; else if (q < c[1]) { const double k = std::floor((q - c[0]) / sl + 1e-9); w.src = c[2] + (q - c[0] - k * sl); w.end = std::min(c[1], c[0] + (k + 1) * sl); } break; }
    default: break;
  } return w;
}

struct ClipPlayer {
  static constexpr int TAIL = 192, SPENT = 512, NV = 24, OLD = 8; struct V : Voice { const Clip *c = nullptr; const ClipSet *set = nullptr; long k = 0; int tail = 0; bool seen = false; float gn = 1; } v[NV];
  ClipSet *cur = nullptr, *old[OLD] = {nullptr}; float sr = 48000, kd = .979f, kg = .12f; int under = 0;
  ~ClipPlayer() { delete cur; for (auto *o : old) delete o; }
  void init(float rate) { sr = rate; kd = std::exp(-1.f / (.001f * sr)); kg = 1 - std::exp(-CHUNK / (.005f * sr)); }
  // Is there a clip under every moment of a stretch of the song? own: one of them goes at its own speed, whatever the song does
  bool covers(double x0, double x1, bool *own = nullptr) const { if (own) *own = false; if (!cur) return false; double p = x0; for (const Clip &c : cur->c) { if (p >= x1 - 1e-6) break; if (c.end <= p + 1e-6) continue; if (c.at > p + 1e-6) return false; if (own && c.sync == SY_OFF) *own = true; p = c.end; } return p >= x1 - 1e-6; }
  static double rate(const Clip &c, double bpf) { double q = c.semis == 0 ? 1. : std::exp2((double)c.semis / 12); return c.sync == SY_TAPE ? c.spb * bpf * q : q; }
  static double place(const Clip &c, double p, double bpf) { double x = p - c.at; if (c.loop > 0) x -= std::floor(x / c.loop + 1e-9) * c.loop; return c.off + x * (c.sync == SY_OFF ? rate(c, bpf) / bpf : c.spb); }
  // Where a voice begins. In the middle of a region that goes at a speed of its own, in a song whose sections have paces of theirs, it is as far into the file as if it had been played from the beginning of the region, t0
  static double entry(const Clip &c, double p, double t0, const Line &a) { return c.sync == SY_OFF && a.song && p > t0 + 1.5 * a.bpf && a.song->paced() ? c.off + a.song->spent(t0, p, a.own) * (rate(c, a.own) / a.own) : place(c, p, a.bpf); }
  static float shape(const Clip &c, double p) { float g = 1; if (c.fin > 1e-6 && p < c.at + c.fin - c.pre) g *= bow(clampv((float)((p - c.at + c.pre) / c.fin), 0.f, 1.f), c.bi); if (c.fout > 1e-6 && p > c.end - c.fout + c.post) g *= bow(clampv((float)((c.end - p + c.post) / c.fout), 0.f, 1.f), c.bo); if (c.oin > 1e-6 && p < c.oa + c.oin) g *= bow(clampv((float)((p - c.oa) / c.oin), 0.f, 1.f), c.obi); if (c.oout > 1e-6 && p > c.oe - c.oout) g *= bow(clampv((float)((c.oe - p) / c.oout), 0.f, 1.f), c.obo); return g; }
  // What it is turned up to at p. It moves only where two halves of one recording cross over
  static float level(const Clip &c, double p) { auto to = [&](const Clip::Glide &q, float a, float b) { return a + (b - a) * bow(clampv((float)((p - q.a) / (q.z - q.a)), 0.f, 1.f), q.b); }; if (c.gl.on(p, p + 1e-9)) return to(c.gl, c.gl.g, c.gain); return c.gr.on(p, p + 1e-9) ? to(c.gr, c.gain, c.gr.g) : c.gain; }

  // A new set of clips, p beats into the song. What sounds the same in both plays on as if nothing happened; the rest crosses over. moved: how far the song's line slid under the playhead
  ClipSet *take(ClipSet *n, double p, double bpf, double moved = 0) {
    for (auto &x : v) if (x.on && !x.tail) { const Clip *q = nullptr; long k = 0; if (n) for (size_t i = n->from(p); i < n->c.size() && n->c[i].at <= p + 1e-9; i++) if (auto &c = n->c[i]; c.s && p + 1e-9 >= c.at && p < c.end && c.same(*x.c) && std::fabs(place(c, p, bpf) - place(*x.c, p - moved, bpf)) < 1.5 && (!q || c.id == x.c->id)) { q = &c; k = c.loop > 0 ? std::max(0L, (long)std::floor((p - c.at) / c.loop + 1e-9)) : 0; } if (q) { x.c = q; x.k = k; x.set = n; } else x.tail = x.spent ? SPENT : TAIL; }
    ClipSet *out = nullptr; if (cur) { int s = 0; while (s < OLD && old[s]) s++; if (s == OLD) { for (auto &x : v) if (x.set == old[0]) x.on = false; out = old[0]; s = 0; } old[s] = cur; } cur = n; return out;
  }
  Thing *retired() { for (auto *&o : old) if (o) { bool used = false; for (auto &x : v) used |= x.on && x.set == o; if (!used) { ClipSet *q = o; o = nullptr; return q; } } return nullptr; }
  void leave(V &x) { if (!x.spent && x.r.rest() <= 0) { x.spent = true; x.dl += x.ll; x.dr += x.lr; } x.tail = x.spent ? SPENT : TAIL; }           // read on and fade for 4 ms; or, if the file is over, let its last sample settle
  void fade(V &x, float *L, float *R, int n, double bpf) { int m = std::min(n, x.tail); x.sound(L, R, m, rate(*x.c, bpf), x.spent ? 0 : -x.g / x.tail, kd); x.tail -= m; if (x.tail <= 0) x.on = false; }
  V &spare() { V *b = nullptr; for (auto &x : v) { if (!x.on) return x; if (x.tail && (!b || x.tail < b->tail)) b = &x; } return b ? *b : v[0]; }

  void run(float *L, float *R, const Line &a) {                              // one unbroken stretch, at most a chunk long
    under = 0; if (a.cut) for (auto &x : v) if (x.on && !x.tail) leave(x); for (auto &x : v) x.seen = false; const double bpf = a.bpf, fin = a.p + a.n * bpf; auto fr = [&](double b) { return (int)clampv(std::floor((b - a.p) / bpf + .5), 0., (double)a.n); };
    if (cur && a.p < 1e9) for (size_t i = cur->from(a.p - bpf); i < cur->c.size(); i++) { const Clip &c = cur->c[i];
      if (c.at >= fin + bpf) break; if (c.end <= a.p - bpf || !c.s) continue; long k = c.loop > 0 ? std::max(0L, (long)std::floor((a.p - c.at) / c.loop + 1e-9)) : 0; int f1 = fr(c.end);
      for (int guard = 0; guard < 64; guard++, k++) {
        double t0 = c.at + (c.loop > 0 ? k * c.loop : 0), t1 = c.loop > 0 ? std::min(c.end, t0 + c.loop) : c.end; if (t0 >= c.end - 1e-9) break; int fa = fr(t0), fb = std::min(f1, fr(t1)); if (fa >= a.n) break; if (fb <= fa) { if (c.loop > 0) continue; break; }
        V *x = nullptr; for (auto &q : v) if (q.on && !q.tail && q.c == &c && q.k == k) { x = &q; break; } double p0 = a.p + fa * bpf, rt = rate(c, bpf);
        if (!x) { x = &spare(); *x = V(); x->c = &c; x->set = cur; x->k = k; x->gn = level(c, p0); x->begin(c.s, entry(c, std::max(p0, t0 + 1e-8), t0, a), c.dir, rt, x->gn * shape(c, p0)); }
        x->seen = true; under = c.id; int m = fb - fa; if (const double p1 = p0 + m * bpf; c.gl.on(p0, p1) || c.gr.on(p0, p1)) x->gn = level(c, p1); else if (fa == 0) x->gn += (c.gain - x->gn) * kg; if (c.sync != SY_OFF && !x->spent && fa == 0) x->r.steer(place(c, std::max(p0, t0 + 1e-8), bpf), c.spb * bpf, rt, c.pin);
        x->sound(L + fa, R + fa, m, rt, (x->gn * shape(c, p0 + m * bpf) - x->g) / m, kd);
        if (fb < a.n || std::fabs(t1 - fin) <= bpf * .5) {                   // it ends in here: hand over to a clip that carries straight on (a cut you made and left alone), or leave
          const Clip *q = nullptr; for (size_t j = cur->from(c.end); j < cur->c.size() && cur->c[j].at <= c.end + 1e-6; j++) if (auto &o = cur->c[j]; &o != &c && std::fabs(o.at - c.end) < 1e-6 && ((c.loop == 0 && o.goesOn(c)) || (o.on && t1 >= c.end - 1e-9 && o.s == c.s && o.dir == c.dir && o.sync == c.sync && o.semis == c.semis)) && std::fabs(o.off - (c.sync == SY_OFF ? x->r.u : c.off + (c.end - t0) * c.spb)) < 1.5) { q = &o; break; }
          if (q) { x->c = q; x->k = 0; } else { leave(*x); if (fb < a.n) fade(*x, L + fb, R + fb, a.n - fb, bpf); }
        }
        if (c.loop <= 0 || fb >= a.n) break;
      }
    }
    for (auto &x : v) if (x.on && !x.seen) { if (!x.tail) leave(x); fade(x, L, R, a.n, bpf); }
  }
  bool busy() const { for (auto &x : v) if (x.on) return true; return false; }
  // Stand where another player stands, voice by voice. One without clips of its own only writes down which ones they were; one that has the same clips finds them there
  int nid[NV]; double nat[NV] = {0}; ClipPlayer() { for (int &i : nid) i = -1; }
  void like(const ClipPlayer &o) {
    for (int i = 0; i < NV; i++) { V x = o.v[i]; if (o.cur) { const bool on = x.on && !x.tail && x.c; nid[i] = on ? x.c->id : -1; nat[i] = on ? x.c->at : 0; } else { nid[i] = o.nid[i]; nat[i] = o.nat[i]; }
      x.on = nid[i] >= 0; if (x.on && cur) { const Clip *q = nullptr; for (auto &c : cur->c) if (c.id == nid[i] && std::fabs(c.at - nat[i]) < 1e-6) { q = &c; break; } if (q && q->s) { x.c = q; x.set = cur; x.r.s = q->s; } else x.on = false; } v[i] = x; }
  }
};

// ---------------------------------------------------------------- pads: a piece of a file on each lane
enum PadMode : uint8_t { PD_ONCE, PD_HELD, PD_ROUND };   // plays to its end; as long as the note; round and round as long as the note
enum PadFrom : uint8_t { PF_OWN, PF_SAMPLE, PF_BOTH };   // a drum lane can play its built-in drum, a sample, or both
struct Pad { const Sample *s = nullptr; double a = 0, b = 0, spb = 16551.7; float gain = 1, pan = 0, semis = 0, att = 0, dec = 20, tone = 0; uint8_t mode = PD_ONCE, rev = 0, choke = 0, from = PF_OWN, mute = 0, sync = SY_OFF, push = 0; int8_t key = -1; };   // push: the rest of the music ducks under it. a, b: the piece, in frames. tone: below 0 a low-pass closes, above 0 a high-pass opens
struct PadSet : Thing { Pad p[LANES]; std::vector<std::shared_ptr<Sample>> hold; };

struct PadPlayer {
  static constexpr int NV = 24, OLD = 8; struct V : Voice { const Pad *p = nullptr; const PadSet *set = nullptr; int lane = 0, left = 0; double b0 = 0, len = 0, gate = 0, from = 0, n = 0, owe = 0; float vel = 1, env = 0, dk = 1, rel = 1, relK = 1, semis = 0, pl = 1, pr = 1, tn = 0, pn = 0, ql = 1, qr = 1, soft = 0; int8_t tm = 0; bool ending = false; Svf fl, fr; } v[NV];
  PadSet *cur = nullptr, *old[OLD] = {nullptr}; float sr = 48000, kd = .979f; float at[LANES];            // at: how far through its piece each pad is, for the picture
  PadPlayer() { for (auto &x : at) x = -1; } ~PadPlayer() { delete cur; for (auto *o : old) delete o; }
  void init(float rate) { sr = rate; kd = std::exp(-1.f / (.001f * sr)); }
  static bool alike(const Pad &a, const Pad &b) { return a.s == b.s && a.a == b.a && a.b == b.b && a.rev == b.rev && a.sync == b.sync && a.spb == b.spb && a.mode == b.mode; }
  PadSet *take(PadSet *n) {
    for (auto &x : v) if (x.on) { const Pad *q = n ? &n->p[x.lane] : nullptr; if (q && !q->mute && q->from != PF_OWN && alike(*q, *x.p)) { x.p = q; x.set = n; } else end(x, .006f); }
    PadSet *out = nullptr; if (cur) { int s = 0; while (s < OLD && old[s]) s++; if (s == OLD) { for (auto &x : v) if (x.set == old[0]) x.on = false; out = old[0]; s = 0; } old[s] = cur; } cur = n; return out;
  }
  Thing *retired() { for (auto *&o : old) if (o) { bool used = false; for (auto &x : v) used |= x.on && x.set == o; if (!used) { PadSet *q = o; o = nullptr; return q; } } return nullptr; }
  void end(V &x, float sec) { float k = std::exp(-1.f / std::max(1.f, sec * sr * .2f)); x.relK = x.ending ? std::min(x.relK, k) : k; x.ending = true; }
  bool own(int l) const { return !cur || cur->p[l].from != PF_SAMPLE || !cur->p[l].s; } bool muted(int l) const { return cur && cur->p[l].mute; } float gain(int l) const { return cur ? cur->p[l].gain : 1; } float pan(int l) const { return cur ? cur->p[l].pan : 0; }
  double span(const Pad &p, float from) const { return std::max(16., (p.b - p.a) * (1 - from)); }
  V &spare() { V *b = &v[0]; for (auto &x : v) { if (!x.on) return x; if (x.rel * x.env < b->rel * b->env) b = &x; } return *b; }
  // One hit. shift: semitones from the step and the head. from: how far into the piece it starts. hold: how much of it plays. late: beats it should already have played
  // soft: how much darker it is than the sample, because it was hit gently
  void hit(int l, const Ev &e, float shift, float from, float hold, bool back, double bps, double late = 0, float soft = 0) {
    if (!cur) return; const Pad &p = cur->p[l]; if (!p.s || p.from == PF_OWN || p.mute) return; for (auto &x : v) if (x.on && (x.lane == l || (p.choke && x.p->choke == p.choke))) end(x, .005f);
    V &x = spare(); x = V(); x.p = &p; x.set = cur; x.lane = l; x.semis = shift; x.from = clampv(from, 0.f, .98f); int dir = (p.rev != 0) != back ? -1 : 1; double n = span(p, (float)x.from) * clampv(hold, .02f, 1.f), s0 = dir > 0 ? p.a + (p.b - p.a) * x.from : -(p.b - 1 - (p.b - p.a) * x.from), bpf = bps / sr; float st = p.semis + shift;
    double rt = p.sync == SY_TAPE ? p.spb * bpf * std::exp2(st / 12.) : st == 0 ? 1. : std::exp2(st / 12.); x.b0 = e.beat; x.n = n; x.len = p.sync == SY_OFF ? n / rt * bpf : n / p.spb; x.gate = e.gate; x.vel = e.vel * e.vel * .55f + e.vel * .45f; x.left = p.sync == SY_OFF ? (int)std::min(1e9, n / rt) : 0; x.env = p.att > .0005f ? 0.f : 1.f;
    if (p.mode == PD_ROUND && late > 0 && x.len > 0) { double z = std::floor(late / x.len + 1e-9) * x.len; x.b0 += z; x.gate -= z; late -= z; } double skip = late * p.spb; if (p.sync == SY_OFF && late > 0) { double f = late / bpf; skip = f * rt; x.left = (int)std::max(1., x.left - f); }
    x.begin(p.s, s0 + skip, dir, rt, p.gain * x.vel * x.env); x.soft = p.tone > .01f ? 0 : soft; x.tn = p.tone - x.soft; x.pn = p.pan; x.tm = std::fabs(x.tn) > .01f ? (x.tn < 0 ? -1 : 1) : 0; at[l] = 0; set(x, bpf); x.ql = x.pl; x.qr = x.pr;
  }
  // all: Stop was pressed, so a long piece you set off by hand ends as well
  void cutAll(double bps, bool all = false) { for (auto &x : v) if (x.on && (x.gate < 5e4 || (all && x.p->mode == PD_ONCE))) { double more = x.p->mode == PD_ONCE ? (x.p->sync == SY_OFF ? x.left / sr * bps : x.len) : x.gate; if (more > 1) end(x, .05f); } }        // the pattern changed: long pieces make room, short ones ring out
  void letGo(int l) { for (auto &x : v) if (x.on && x.lane == l && x.p->mode != PD_ONCE) end(x, .04f); }
  void kill(int l) { for (auto &x : v) if (x.on && x.lane == l) end(x, .04f); }              // even one that plays to its end
  double beats(int l, const Ev &e) const { if (!cur) return 0; const Pad &p = cur->p[l & 7]; if (!p.s || p.from == PF_OWN || (p.sync == SY_OFF && p.mode == PD_ONCE)) return 0; return p.mode == PD_ONCE ? (p.b - p.a) / p.spb : e.gate; }     // how long a hit goes on, if it keeps time
  void set(V &x, double bpf) { float an = (clampv(x.pn, -1.f, 1.f) + 1) * .25f * PI; x.pl = std::cos(an) * 1.41421356f; x.pr = std::sin(an) * 1.41421356f; float t = x.tn; if (std::fabs(t) > .01f) { float f = t < 0 ? 18000 * std::pow(160.f / 18000, -t) : 22 * std::pow(5200.f / 22, t); x.fl.set(f, .9f, sr); x.fr.set(f, .9f, sr); } (void)bpf; }
  void like(const PadPlayer &o) { for (int i = 0; i < NV; i++) { V &x = v[i] = o.v[i]; if (x.on && cur) { x.p = &cur->p[x.lane]; x.set = cur; x.r.s = x.p->s; if (!x.p->s) x.on = false; } } for (int l = 0; l < LANES; l++) at[l] = o.at[l]; }          // where every voice stands, taken from another player that has the same pads
  void run(float *L, float *R, int n, double bpf, double beat) {            // at most a chunk
    float a[CHUNK], b[CHUNK];
    for (auto &x : v) {
      if (!x.on) continue; const Pad &p = *x.p; std::fill(a, a + n, 0.f); std::fill(b, b + n, 0.f); double s0 = x.r.dir > 0 ? p.a + (p.b - p.a) * x.from : -(p.b - 1 - (p.b - p.a) * x.from); float st = p.semis + x.semis; double rt = p.sync == SY_TAPE ? p.spb * bpf * std::exp2(st / 12.) : st == 0 ? 1. : std::exp2(st / 12.);
      if (p.att > .0005f && x.env < 1 && x.dk == 1) x.env = std::min(1.f, x.env + n / (p.att * sr)); else if (p.dec < 19.5f) { x.dk = std::exp(-6.9f * n / (p.dec * sr)); x.env *= x.dk; } if (p.mode != PD_ONCE && beat >= x.b0 + x.gate) end(x, .04f); for (int i = 0; i < n && x.ending; i++) x.rel *= x.relK;
      int done = 0; for (int guard = 0; guard < 8 && done < n; guard++) {
        double rest = p.sync == SY_OFF ? x.left : (x.b0 + x.len - (beat + done * bpf)) / bpf; int m = (int)clampv(std::ceil(rest - 1e-6), 0., (double)(n - done)); float tg = p.gain * x.vel * x.env * x.rel;
        if (m > 0) { if (p.sync != SY_OFF && !x.spent) x.r.steer(s0 + (beat + done * bpf - x.b0) * p.spb, p.spb * bpf, rt); x.sound(a + done, b + done, m, rt, (tg - x.g) / (n - done), kd); x.left -= m; done += m; if (done >= n && rest > m) break; }
        if (p.mode == PD_ROUND && !x.ending && x.gate - x.len > .01) { x.b0 += x.len; x.gate -= x.len; if (p.sync == SY_OFF) { double q = std::min(1e9, x.n / rt) + x.owe; x.left = (int)q; x.owe = q - x.left; x.len = x.n / rt * bpf; } x.again(s0, rt); } else { if (!x.spent) { x.spent = true; x.dl += x.ll; x.dr += x.lr; } end(x, .004f); if (p.sync == SY_OFF) x.left = 1 << 30; else x.len = 1e9; }     // round again, or read on for a moment and fade
      }
      x.tn += (p.tone - x.soft - x.tn) * .2f; x.pn += (p.pan - x.pn) * .12f; set(x, bpf); { int8_t md = std::fabs(x.tn) > .01f ? (x.tn < 0 ? -1 : 1) : 0; if (md != x.tm) { x.fl.clear(); x.fr.clear(); if (md < 0) { x.fl.ic2 = a[0]; x.fr.ic2 = b[0]; } x.tm = md; } } if (std::fabs(x.tn) > .01f) for (int i = 0; i < n; i++) { float lp, bp, hp; x.fl.tick(a[i], lp, bp, hp); a[i] = x.tn < 0 ? lp : hp; x.fr.tick(b[i], lp, bp, hp); b[i] = x.tn < 0 ? lp : hp; }
      { float dl = (x.pl - x.ql) / n, dr = (x.pr - x.qr) / n; for (int i = 0; i < n; i++) { x.ql += dl; x.qr += dr; L[i] += a[i] * x.ql; R[i] += b[i] * x.qr; } x.ql = x.pl; x.qr = x.pr; } at[x.lane] = (float)clampv((x.r.u - s0) / std::max(1., p.b - p.a), 0., 1.); if ((x.ending && x.rel < 2e-4f) || (x.env < 2e-4f && x.dk < 1) || (x.spent && (p.mode != PD_ROUND || x.ending) && std::fabs(x.dl) + std::fabs(x.dr) < 1e-5f)) { x.on = false; at[x.lane] = -1; }
    }
  }
};

}  // namespace ch
