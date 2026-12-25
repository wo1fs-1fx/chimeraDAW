// The desk: two songs at once, in step, and a hand that moves from the one to the other.
//
// The song that is open plays in the engine, as always. The one that was open before it goes on in an engine of its own (host/ghost.mm), on a thread that
// works a little ahead of time and leaves what it makes in a ring. Both count the same frames and take their tempo from the same line, so they stay
// together to the frame for as long as you like. Here they meet, just before the last limiter: two channels, each with a fader, three bands, a filter and an echo.
//
// They don't simply cross over. Both engines have their parts apart, so the drums of the new one can come in over the old song, the basses change places on
// a bar line, and there is never a moment in which two voices sing.
#pragma once
#include "clips.h"
#include "gear.h"
#include "rise.h"

namespace ch {
constexpr int64_t NEVER = INT64_MAX / 4;

// The tempo as a line over the count of frames: straight from one point to the next, and level before the first and after the last. Two engines that ask the
// same line can't drift apart, whatever size their buffers have. MOST: one of them works 0.4 s ahead, and somebody who turns the tempo makes a point up to 120 times a second
struct Glide {
  static constexpr int MOST = 96; int n = 0; int64_t f[MOST] = {0}; double v[MOST] = {174};
  void add(int64_t at, double bpm) { if (n && at <= f[n - 1]) { v[n - 1] = bpm; return; } if (n == MOST) { for (int i = 1; i < MOST; i++) { f[i - 1] = f[i]; v[i - 1] = v[i]; } n--; } f[n] = at; v[n++] = bpm; }
  double at(double t) const { if (n < 1 || t <= (double)f[0]) return v[0]; for (int i = 1; i < n; i++) if (t < (double)f[i]) return v[i - 1] + (v[i] - v[i - 1]) * (t - (double)f[i - 1]) / (double)(f[i] - f[i - 1]); return v[n - 1]; }
  double over(int64_t from, double m) const {          // tempo times frames, over the m frames that follow this one (or, if m is less than nothing, that come before it)
    if (m < 0) { const int64_t w = (int64_t)std::floor(m); return -over(from + w, -(double)w) + (m > (double)w ? over(from + w, m - (double)w) : 0); } double sum = 0, a = (double)from; const double b = a + m;
    for (int i = 0; i < n && a < b; i++) if (const double e = std::min(b, (double)f[i]); e > a) { sum += (at(a) + at(e)) * .5 * (e - a); a = e; } return b > a ? sum + v[std::max(0, n - 1)] * (b - a) : sum; }
  Glide times(double x) const { Glide g = *this; for (double &q : g.v) q *= x; return g; }
};
// What an engine is told when two are to play together: its tempo from now on, and in which section it is to be on frame `at`, how many beats in. From frame `until` on it goes by its own tempo again, and at whatever pace its sections have
struct Cue : Thing { Glide glide; int sec = -1; double off = 0; int64_t at = 0, until = NEVER; double own = 0; bool over = false; uint32_t gone = 0; int turns = 0; };          // gone, turns: how far its way through the sections has come there (song.h)

enum Group : uint8_t { GP_DRUMS, GP_BASS, GP_MUSIC, GP_VOICE, GP_FX, NCREW };
enum BlendKind { BL_SLOW, BL_BUILD, BL_DOUBLE, BL_ECHO, BL_BRAKE, BL_CUT, NBLENDS };
// How the one gives way to the other. It begins at `from`, the low end changes hands at `mid`, and at `end` the old one is gone. mid and end are bar lines; it may begin anywhere, because nothing is heard of it at first.
// slow: the drums of the new one come up, then the basses, the voices and the music change places, then the old drums leave. build: the new one comes in with its build, the old one gets thinner and is gone when it drops.
// double: both are there, on the low end of the new one. echo: the old one is thrown into an echo and the new one is there. brake: somebody puts a hand on the old record. cut: from one frame to the next
struct Way {
  int kind = BL_SLOW; int64_t from = NEVER, mid = NEVER, end = NEVER, start = 0; double beat = 24000; bool clash = false, spin = false, parts = false; uint8_t was = 0, now = 0, old[2] = {0, 0}; int64_t then[2] = {0, 0};          /* parts: nobody leaves; every part of the music comes from one of the two. now: a bit for each part (Group) that comes from the new one, was: the same before `from`, and old: before each `then`. The other engine is ahead, so one change can still be on its way to your ears when the next one is asked for. spin: a brake that pulls the record back */          // start: the new one isn't there before that frame, although the old one has been getting thinner since `from`. beat: how many frames one has. clash: they are in keys that don't go together, so their music isn't heard at the same time
  double along(int64_t f) const { if (f <= from) return 0; if (f >= end) return 1; return f < mid ? .5 * (double)(f - from) / (double)std::max<int64_t>(1, mid - from) : .5 + .5 * (double)(f - mid) / (double)std::max<int64_t>(1, end - mid); }
  double lows() const { return std::max(.5, 1 - 12 * beat / (double)std::max<int64_t>(1, end - from)); }          // a build: how far along the low end goes. Three bars before the drop, or half way if there aren't that many
  static float soft(double t) { const float x = (float)clampv(t, 0., 1.); return x * x * (3 - 2 * x); }
  static float up(double t) { return std::sin((float)clampv(t, 0., 1.) * PI * .5f); }
  // How loud a part of one of them is at frame f. in: the new one
  float share(bool in, int g, int64_t f) const {
    if (from >= NEVER) return in ? 0.f : 1.f; if (parts) return (((f < then[0] ? old[0] : f < then[1] ? old[1] : f < from ? was : now) >> g & 1) != 0) == in ? 1.f : 0.f; if (in && f < start - (int64_t)(.03 * beat)) return 0; const double v = along(f), tm = (double)(f - mid) / beat;          // tm: beats since the middle
    if (kind == BL_SLOW) switch (g) {
      case GP_DRUMS: return in ? up(v / .42) : 1 - soft((v - .52) / .48);
      case GP_BASS: return in ? (tm >= -.03 ? 1.f : 0.f) : 1 - soft((tm + .5) / .47);
      case GP_VOICE: return in ? up((tm + .25) / .25) : 1 - soft((tm + 1) / .75);
      case GP_FX: return in ? up((v - .15) / .3) : 1 - soft((v - .5) / .3);
      default: { const double w = clash ? .5 : std::min(6., .2 * (double)(end - from) / beat); return in ? up((tm + w) / (2 * w)) : up((w - tm) / (2 * w)); } }
    if (kind == BL_BUILD) { if (in) return g == GP_VOICE || g == GP_MUSIC ? up((v - .2) / .2) : up(v / .25); return g == GP_BASS ? 1 - soft((v - lows() + .1) / .1) : g == GP_VOICE || g == GP_MUSIC ? 1 - soft((v - .15) / .25) : 1 - .4f * soft((v - .5) * 2); }
    if (kind == BL_DOUBLE) { if (in) return f > from ? 1.f : 0.f; return g == GP_BASS || g == GP_VOICE ? 1 - soft((double)(f - from) / beat + 1) : v < .75 ? .85f : .85f * up((1 - v) * 4); }
    return 1;
  }
};

// What the other engine has made, by the count of frames. Its thread writes ahead, the audio thread reads
struct Guest {
  static constexpr int64_t N = 1 << 17; std::vector<float> l = std::vector<float>((size_t)N, 0.f), r = l; std::atomic<int64_t> to{-NEVER}; std::atomic<int64_t> from{NEVER}; std::atomic<bool> held{false}; std::atomic<uint32_t> hungry{0};         // from, to: where there is something. held: the audio thread has it. hungry: how many times it wasn't ready
  std::atomic<int> late{0};                  // how many frames later than what goes in here its mix comes out
  // Where its song was, chunk by chunk, so that what happens on its deck can be counted from its own beat. b, org: as they are in its Timeline
  struct Mark { int64_t f = NEVER; double b = 0, bpf = 0; }; static constexpr int64_t MK = N / CHUNK - 1; std::vector<Mark> mark = std::vector<Mark>((size_t)(N / CHUNK));
  double beat(int64_t k, double *bpf) const { const Mark *m = &mark[(size_t)(k / CHUNK & MK)]; if (m->f > k || k - m->f >= 2 * CHUNK) m = &mark[(size_t)(k / CHUNK - 1 & MK)]; *bpf = m->bpf; return m->b + (double)(k - m->f) * m->bpf; }
  void put(int64_t f, const float *L, const float *R, int n, const double *b = nullptr, const double *org = nullptr) { if (b) for (int i = 0; i * CHUNK < n; i++) mark[(size_t)(f / CHUNK + i & MK)] = {f + i * CHUNK, b[i] - org[i], (b[i + 1] - b[i]) / CHUNK}; for (int i = 0; i < n; i++) { const size_t k = (size_t)((f + i) & (N - 1)); l[k] = L[i]; r[k] = R[i]; } if (from.load(std::memory_order_relaxed) >= NEVER) from.store(f, std::memory_order_relaxed); to.store(f + n, std::memory_order_release); }
};
struct Order : Thing { enum What { TAKE, GO, HOLD, LEAVE, HAND, DROP, KNOB, TURN, WASH, TRIM, RISE, FADE } what = TAKE; Guest *guest = nullptr; Way plan; int64_t at = 0; int side = 0, knob = 0; float x = 0; };

enum Knob { KN_FADER, KN_LOW, KN_MID, KN_HIGH, KN_SWEEP, KN_SEND, NKNOBS };
// One channel. hand: where its knobs are. What a blend does comes on top of that, and never moves a knob
struct Channel {
  float hand[NKNOBS] = {1, 0, 0, 0, 0, 0}, now[NKNOBS] = {1, 0, 0, 0, 0, 0}; float g = 1, wet = 0, trim = 1, trimTo = 1, trimStep = 1; Biquad lo[2], md[2], hi[2]; MxFilter f[2]; bool flat = true; float cut = -1, was[3] = {0, 0, 0}, pre = 0, post = 0;
  static constexpr float KILL = -40;
  bool idle() const { if (!flat || wet != 0 || g != 1 || trim != 1 || trimTo != 1) return false; for (int i = 0; i < NKNOBS; i++) if (now[i] != (i ? 0.f : 1.f) || hand[i] != (i ? 0.f : 1.f)) return false; return true; }          // it changes nothing
  // gain: where the blend wants its level by the end of these frames, step: how far that may move in one. low, sweep: what it does to the low end, in dB, and to the filter
  void run(float *L, float *R, int n, float gain, float step, float low, float sweep, float sr) {
    const float k = 1 - std::exp(-n / (.012f * sr)), fd0 = now[KN_FADER]; auto go = [&](int i, float to) { now[i] += (to - now[i]) * k; if (std::fabs(to - now[i]) < 1e-3f) now[i] = to; }; go(KN_LOW, std::max(KILL, hand[KN_LOW] + low)); go(KN_MID, hand[KN_MID]); go(KN_HIGH, hand[KN_HIGH]); go(KN_SWEEP, clampv(hand[KN_SWEEP] + sweep, -1.f, 1.f)); go(KN_FADER, hand[KN_FADER]); go(KN_SEND, hand[KN_SEND]);
    float p = 0; for (int i = 0; i < n; i++) p = std::max(p, std::max(std::fabs(L[i]), std::fabs(R[i]))); pre = std::max(p, pre * .97f);
    const bool still = now[KN_LOW] == 0 && now[KN_MID] == 0 && now[KN_HIGH] == 0;          // three bands that do nothing are left out: at 0 dB they pass everything on as it is, so nothing is heard of that
    if (!still || !flat) {
      if (flat) for (Biquad *b : {lo, md, hi}) for (int c = 0; c < 2; c++) b[c].z1 = b[c].z2 = 0; const float to[3] = {now[KN_LOW], now[KN_MID], now[KN_HIGH]};
      const bool goes = flat || was[0] != to[0] || was[1] != to[1] || was[2] != to[2]; Biquad *const band[3] = {lo, md, hi}; const Biquad old[3] = {lo[0], md[0], hi[0]}; Biquad next[3]; if (goes) { set(next[0], BQ_LS, 190, sr, .62, to[0]); set(next[1], BQ_BELL, 850, sr, .55, to[1]); set(next[2], BQ_HS, 3200, sr, .62, to[2]); } for (int i = 0; i < 3; i++) was[i] = to[i]; flat = still;
      for (int i = 0; i < n; i++) { if (goes) for (int j = 0; j < 3; j++) for (int c = 0; c < 2; c++) toward(band[j][c], old[j], next[j], (float)(i + 1) / (float)n);          /* a band that is killed goes there in a straight line, frame by frame: a step would be heard in a bass that has nothing up there to hide it */ L[i] = hi[0].tick(md[0].tick(lo[0].tick(L[i]))); R[i] = hi[1].tick(md[1].tick(lo[1].tick(R[i]))); }
    }
    const float s = now[KN_SWEEP]; if (std::fabs(s) > .02f || wet > 0) {          // the filter: to the left the top goes, to the right the bottom
      if (std::fabs(s) > .02f) { const float fc = s < 0 ? 18000 * std::pow(70.f / 18000, -s) : 24 * std::pow(7000.f / 24, s); if (std::fabs(fc - cut) > cut * .002f) { if (cut < 0) for (auto &x : f) x = MxFilter(); cut = fc; for (auto &x : f) x.set(s < 0 ? F_LP24 : F_HP24, fc, .32f, sr); } }
      const float w1 = std::fabs(s) > .02f ? 1.f : 0.f, dw = 1 / (.008f * sr); for (int i = 0; i < n; i++) { wet += clampv(w1 - wet, -dw, dw); L[i] += (f[0].tick(L[i]) - L[i]) * wet; R[i] += (f[1].tick(R[i]) - R[i]) * wet; }
    } else cut = -1;
    float q = 0; const float fd1 = (now[KN_FADER] - fd0) / (float)n; for (int i = 0; i < n; i++) { const float fd = fd0 + fd1 * (float)(i + 1); g += clampv(gain - g, -step, step); trim += clampv(trimTo - trim, -trimStep, trimStep); const float v = g * fd * trim; L[i] *= v; R[i] *= v; q = std::max(q, std::max(std::fabs(L[i]), std::fabs(R[i]))); } post = std::max(q, post * .97f);
  }
  static void set(Biquad &b, BiKind kind, double f, double sr, double q, double db) { Biquad a; a.set(kind, f, sr, q, db); b.b0 = a.b0; b.b1 = a.b1; b.b2 = a.b2; b.a1 = a.a1; b.a2 = a.a2; }
  static void toward(Biquad &b, const Biquad &a, const Biquad &z, float t) { b.b0 = a.b0 + (z.b0 - a.b0) * t; b.b1 = a.b1 + (z.b1 - a.b1) * t; b.b2 = a.b2 + (z.b2 - a.b2) * t; b.a1 = a.a1 + (z.a1 - a.a1) * t; b.a2 = a.a2 + (z.a2 - a.a2) * t; }
};

// The wash: a room without walls that both decks can be thrown into. Eight delays that all feed each other, each a little duller every time round. It lies after the faders, like the echo, so it goes on when the deck is gone
struct Wash {
  static constexpr int NL = 8, NA = 3; struct Ap { std::vector<float> z; size_t i = 0; void init(float n) { z.assign((size_t)n | 1, 0.f); i = 0; } float tick(float x) { const float y = z[i], v = x + .62f * y; z[i] = v; if (++i == z.size()) i = 0; return y - .62f * v; } } ap[2][NA], d[NL];
  float lp[NL] = {0}, hp[2] = {0}, lv[2] = {0}, tail = 0, hold = 0; bool rings() const { return tail > 0; }
  void init(float sr) { static const float D[NL] = {.0413f, .0479f, .0537f, .0611f, .0673f, .0739f, .0831f, .0977f}, A[NA] = {.0053f, .0097f, .0149f}; for (int i = 0; i < NL; i++) d[i].init(D[i] * sr); for (int c = 0; c < 2; c++) for (int k = 0; k < NA; k++) ap[c][k].init(A[k] * (c ? 1.07f : 1.f) * sr); }
  // in: both channels, left and right, nullptr for one that isn't there. to: how much of each goes in
  void run(const float *const *in, const float *to, float *el, float *er, int m, float sr) {
    const float k = 1 / (.02f * sr); float p = 0; for (int i = 0; i < m; i++) {
      float a = 0, b = 0; for (int s = 0; s < 2; s++) { lv[s] += clampv((in[s * 2] ? to[s] : 0) - lv[s], -k, k); if (in[s * 2]) { a += in[s * 2][i] * lv[s]; b += in[s * 2 + 1][i] * lv[s]; } } hp[0] += (a - hp[0]) * .025f; hp[1] += (b - hp[1]) * .025f; a -= hp[0]; b -= hp[1]; for (auto &x : ap[0]) a = x.tick(a); for (auto &x : ap[1]) b = x.tick(b);
      float sum = 0, l = 0, r = 0; for (int q = 0; q < NL; q++) { lp[q] += (d[q].z[d[q].i] - lp[q]) * .62f; sum += lp[q]; (q & 1 ? r : l) += q & 2 ? -lp[q] : lp[q]; } sum *= 2.f / NL; for (int q = 0; q < NL; q++) { d[q].z[d[q].i] = (lp[q] - sum) * .87f + (q & 1 ? b : a) * .5f; if (++d[q].i == d[q].z.size()) d[q].i = 0; }
      el[i] = l * .6f; er[i] = r * .6f; p = std::max(p, std::max(std::fabs(l), std::fabs(r))); }
    hold = p > 3e-4f || lv[0] + lv[1] > 0 ? .3f * sr : hold - (float)m; tail = hold > 0 ? std::max(p, 1e-5f) : 0; if (tail <= 0) { for (auto &x : d) std::fill(x.z.begin(), x.z.end(), 0.f); std::fill(lp, lp + NL, 0.f); hp[0] = hp[1] = 0; }
  }
};

struct Desk {
  enum Stage { ALONE, TAKING, HELD, BLEND, TAIL, DONE };          // one song. The other engine is taking it over. That one is heard, and the engine is silent and may be given something else. They cross over. What the echo still has. Nothing left: the guest can go
  Channel ch[2]; int in = 0; Guest *guest = nullptr; Stage stage = ALONE;          // in: the channel the engine is on
  Way plan; int64_t take = 0; bool byHand = false, quick = false; float x = 0, u = 0; double slip = 0, behind = -1, before = 0; float over = 1; int64_t full = NEVER, clock = 0; StereoDelay echo; Wash wash; float splash[2] = {0, 0}; Rack rack[2]; std::vector<float> wL, wR;          /* rack: the effects of each deck. splash: how much of it goes into the wash */ float tail = 0, sent = 0, hold = 0; std::vector<float> gL, gR, eL, eR; Rise rise; double rAt = 0, rBy = 0; float sr_ = 48000;          /* rise: it goes up, and drops (rise.h). rAt, rBy: where the song is that its bars are counted from, and how far one frame takes that */
  struct View { std::atomic<int> stage{0}, kind{0}, in{0}, hand{0}, rise{0}; std::atomic<float> u{0}, level[2], pre[2], low[2]; } view;
  void init(float sr) { echo.init(sr); echo.tone(260, 5200); wash.init(sr); rise.init(sr); sr_ = sr; for (auto *v : {&gL, &gR, &eL, &eR, &wL, &wR}) v->assign((size_t)CHUNK, 0.f); }
  bool wet() const { return splash[0] > 0 || splash[1] > 0 || wash.rings(); }
  struct Ebb { int64_t a = NEVER, b = NEVER; float from = 1, to = 1, g = 1; bool fresh = false; } ebb;          // all of it gets quieter from frame a to frame b, until nothing is left, or comes back: the end of a night (host/endless.mm)
  bool on() const { return stage != ALONE || ebb.a < NEVER || tail > 0 || wet() || rise.on() || rack[0].n || rack[1].n || !ch[0].idle() || !ch[1].idle(); }
  // The effects of a deck: a chain like the one on a track, before its knobs. b: how many beats into its section the song on that channel is, at the first of these frames
  void fx(int c, float *l, float *r, int m, double b, double bpf, double bps) {
    if (!rack[c].n) return; static const float none[CHUNK] = {0}; const double at[2] = {b, b + m * bpf}, org[1] = {0}; const bool edge[1] = {std::floor(at[0] * 4 + 1e-9) != std::floor(at[1] * 4 + 1e-9)}; rack[c].run(l, r, m, at, org, edge, none, bps, 0, false);
  }

  void told(const Order &o) {
    switch (o.what) {
      case Order::TAKE: if (guest) break; guest = o.guest; take = o.at; stage = TAKING; plan = Way(); full = NEVER; slip = 0; behind = -1; over = 1; byHand = quick = false; u = x = 0; break;
      case Order::GO: if (guest && stage < TAIL) { plan = o.plan; byHand = quick = false; full = NEVER; if (stage == BLEND) stage = HELD; } break;
      case Order::HOLD: if (guest && (stage == BLEND || stage == HELD)) { stage = HELD; plan = Way(); full = NEVER; byHand = quick = false; u = 0; } break;                    // the one that was coming in makes room for something else
      case Order::HAND: if (guest && stage < TAIL) { byHand = true; quick = false; x = clampv(o.x, 0.f, 1.f); full = NEVER; if (stage == HELD) stage = BLEND; } break;
      case Order::LEAVE: if (guest && stage < TAIL) { if (stage == TAKING) { in = 1 - in; ch[in].g = 0; ch[1 - in].g = 1; } stage = BLEND; byHand = false; quick = true; } break;          // away with it, now
      case Order::DROP: if (guest) guest->held.store(false, std::memory_order_release); guest = nullptr; if (stage != ALONE) { ch[1 - in] = Channel(); splash[1 - in] = 0; for (int i = rack[1 - in].n; i-- > 0;) rack[1 - in].out(i); } stage = ALONE; plan = Way(); slip = 0; quick = byHand = false; break;
      case Order::TURN: if (guest && stage == HELD) { in = 1 - in; ch[1 - in] = ch[in]; ch[in].g = 0; for (int i = rack[1 - in].n; i-- > 0;) rack[1 - in].out(i); splash[1 - in] = 0; } break;          // the engine is given the song that is heard from over there, and is to go on with it: on the channel that song has always been on, with every knob where it is
      case Order::RISE: if (o.x > 0) rise.hold(); else if (o.x < 0) rise.stop(); else rise.letGo(); break;          // 1: somebody holds it, 0: and lets go. -1: away with it, the music stands still
      case Order::WASH: splash[o.side & 1] = clampv(o.x, 0.f, 1.f); break;
      case Order::TRIM: { Channel &q = ch[o.side & 1]; q.trimTo = clampv(o.x, .25f, 2.f); if (o.at > 0) q.trimStep = std::max(1e-9f, std::fabs(q.trimTo - q.trim) / (float)o.at); else q.trim = q.trimTo; break; }          // at: over so many frames, or at once if nothing is heard of that deck
      case Order::KNOB: if (o.knob >= 0 && o.knob < NKNOBS) ch[o.side & 1].hand[o.knob] = o.x; break;
      case Order::FADE: ebb = {o.plan.from, std::max(o.plan.end, o.plan.from + 1), ebb.g, clampv(o.x, 0.f, 1.f), ebb.g, true}; break;
    }
  }

  // Where the two channels are to be: the levels of the old and the new one, their low ends in dB, their filters, and how much of the old one goes to the echo
  struct Where { float go = 1, gi = 0, lo = 0, li = 0, so = 0, si = 0, send = 0; };
  static float swap(float b) { return b >= .999f ? 0.f : std::max(Channel::KILL, 20 * std::log10(b + .008f)); }          // a low end that has come as far as b
  static Where where(const Way &p, int64_t f) {
    Where w; if (p.parts) { w.gi = f < p.start ? 0.f : 1.f; return w; } const double v = p.along(f), tm = (double)(f - p.mid) / p.beat, te = (double)(f - p.end) / p.beat; if (f < p.from) { if (p.kind == BL_ECHO && f >= p.from - (int64_t)p.beat) w.send = 1; return w; } w.gi = f < p.start ? 0.f : 1.f;
    switch (p.kind) {
      case BL_SLOW: { const float c = 1 - .1f * std::sin(PI * (float)v); w.gi = w.go = c; w.li = tm >= -.05 ? 0.f : Channel::KILL; w.lo = swap(1 - Way::soft((tm + .75) / .7)); break; }
      case BL_BUILD: w.lo = swap(1 - Way::soft((v - p.lows()) / .1)); w.li = swap(Way::soft((v - p.lows()) / .1)); w.so = .5f * Way::soft((v - .35) / .65); w.send = te > -1 ? .8f : 0; w.go = 1; break;
      case BL_DOUBLE: w.lo = Channel::KILL; break;
      default: w.go = 0; break;
    }
    if (f >= p.end) { w.go = 0; w.gi = 1; w.li = w.si = 0; } return w;
  }
  static Where hand(float x) { Where w; w.gi = Way::up((x - .02) / .58); w.go = Way::up((.98 - x) / .58); const float c = std::pow(std::max(1.f, w.gi * w.gi + w.go * w.go), -.3f); w.gi *= c; w.go *= c; const float b = Way::soft((x - .42) / .16); w.li = swap(b); w.lo = swap(1 - b); return w; }          // the crossfader, in somebody's hand. In the middle the low end goes from the one to the other

  // late: how many frames later than the count says the engine's own sound is, here
  // b, org: where the engine's song is, chunk by chunk, as they are in its Timeline
  void run(float *L, float *R, int n, int64_t f0, double bps, float sr, int late, const double *b = nullptr, const double *org = nullptr) {
    echo.times((float)(.75 / bps), (float)(.75 / bps)); const float cutStep = 1 / (.006f * sr), takeStep = 1 / (.032f * sr);
    for (int c = 0; c < n; c += CHUNK) {
      const int m = std::min(CHUNK, n - c); const int64_t f = f0 + c; float *l = L + c, *r = R + c; clock = f; const int k = c / CHUNK; const double mf = b ? (b[k + 1] - b[k]) / m : bps / sr, mb = b ? b[k] - org[k] - late * mf : 0;          // mb, mf: how far into its section the engine's song is that comes out here, and how far one frame takes it
      if (stage == TAKING && f >= take + (int64_t)(.034f * sr)) { stage = HELD; in = 1 - in; ch[in].g = 0; ch[1 - in].g = 1; }
      if (stage == HELD && f + m > plan.from - (plan.kind == BL_BRAKE || plan.kind == BL_ECHO ? (int64_t)(3 * plan.beat) : 0)) stage = BLEND;
      if (rise.on()) { rAt = mb; rBy = mf; if (guest && behind >= 0 && (stage == HELD || stage == BLEND)) rAt = guest->beat(f - (int64_t)(behind + slip), &rBy); if (guest && (stage == HELD || stage == BLEND) && !byHand && !plan.parts && plan.end < NEVER && f <= plan.end && f > plan.end - (int64_t)(4 * plan.beat)) { rise.letGo(); rBy = 1 / plan.beat; rAt = 4 - (double)(plan.end - f) * rBy; } }          /* the next record lands: that is where it drops, whoever still holds it. Counted from the plan, because somebody may have a hand on the old record by then */
      if (stage == TAKING) {                 // both play the same song: on one channel it goes from the one to the other
        read(f, m, 1, late); for (int i = 0; i < m; i++) { const float t = clampv((float)(f + i - take) * takeStep, 0.f, 1.f); l[i] += (gL[(size_t)i] - l[i]) * t; r[i] += (gR[(size_t)i] - r[i]) * t; } fx(in, l, r, m, mb, mf, bps); ch[in].run(l, r, m, 1, cutStep, 0, 0, sr); send(l, r, m, ch[in].now[KN_SEND], sr); splashes(l, r, nullptr, nullptr, m, sr); add(l, r, m); u = 0; continue;
      }
      if (stage == HELD || stage == BLEND) {
        Channel &A = ch[1 - in], &B = ch[in]; double pace = 1; Where w; float step = cutStep;
        if (quick) { w.go = 0; w.gi = 1; step = 1 / (.09f * sr); u = std::min(1.f, u + m / (.1f * sr)); }
        else if (byHand) { u += (x - u) * (1 - std::exp(-m / (.02f * sr))); if (x >= 1 && u > .998f) u = 1; if (x <= 0 && u < .002f) u = 0; w = hand(u); }
        else if (stage == BLEND) { u = (float)plan.along(f + m); w = where(plan, f + m); if (plan.kind == BL_BRAKE && f < plan.from) { const double t = 1 - (double)(plan.from - f) / (2 * plan.beat); if (t > 0) { const double v = std::pow(std::max(0., 1 - t), plan.spin ? .8 : 1.3); pace = plan.spin ? -v * std::min(3.4, (1e5 / (2 * plan.beat) - 1) * 1.8) : v; w.go = (float)std::min(1., v * 6); }          /* a spin back goes no further into the past than the ring still has */ } }
        else step = 1 / (.12f * sr);         // held: whatever was coming in goes back to nothing
        read(f, m, pace, late); fx(in, l, r, m, mb, mf, bps); if (rack[1 - in].n) { double gf; const double gb = guest->beat(f - (int64_t)(behind + slip), &gf); fx(1 - in, gL.data(), gR.data(), m, gb, gf, bps); } B.run(l, r, m, w.gi, step, w.li, w.si, sr); A.run(gL.data(), gR.data(), m, w.go, step, w.lo, w.so, sr); send(gL.data(), gR.data(), m, std::max(w.send, A.now[KN_SEND]), sr); splashes(l, r, gL.data(), gR.data(), m, sr);
        for (int i = 0; i < m; i++) { l[i] += gL[(size_t)i]; r[i] += gR[(size_t)i]; } add(l, r, m);
        if (stage == BLEND && u >= 1 && A.g < 1e-4f) { if (full == NEVER) full = f; if (!byHand || f - full > (int64_t)(4 * sr)) stage = TAIL; }          /* in a hand it may come back: it is gone when it has been over there for four seconds */ else full = NEVER; continue;
      }
      // one song, on its channel, and what the echo still has of the other
      Channel &S = ch[in]; fx(in, l, r, m, mb, mf, bps); S.run(l, r, m, 1, cutStep, 0, 0, sr); splashes(l, r, nullptr, nullptr, m, sr); if (stage == ALONE || S.now[KN_SEND] > 0) send(l, r, m, S.now[KN_SEND], sr); else { std::fill(gL.begin(), gL.end(), 0.f); send(gL.data(), gL.data(), m, 0, sr); } add(l, r, m); u = stage == ALONE ? 0 : 1; if (stage == TAIL && (tail <= 0 || S.now[KN_SEND] > 0) && (!wash.rings() || splash[in] > 0)) stage = DONE;          /* if the one that is left sends into the echo itself, that never falls silent: it goes on ringing without the old one */
    }
    if (ebb.fresh) { ebb.a = std::max(ebb.a, std::min(f0, ebb.b - 1)); ebb.fresh = false; }          // told a buffer late it still goes on from where it was, without a step
    if (ebb.a < NEVER) { for (int i = 0; i < n; i++) { const float t = 1 - (float)clampv((double)(f0 + i - ebb.a) / (double)(ebb.b - ebb.a), 0., 1.); ebb.g = ebb.to + (ebb.from - ebb.to) * t * t; L[i] *= ebb.g; R[i] *= ebb.g; } if (ebb.to >= 1 && f0 + n >= ebb.b) ebb = Ebb(); }
    const auto z = std::memory_order_relaxed; view.stage.store(stage, z); view.rise.store(rise.state, z); view.kind.store(plan.kind, z); view.in.store(stage == TAKING ? 1 - in : in, z); view.hand.store(byHand, z); view.u.store(u, z); for (int i = 0; i < 2; i++) { view.level[i].store(ch[i].post, z); view.pre[i].store(ch[i].pre, z); view.low[i].store(ch[i].now[KN_LOW], z); }
  }
 private:
  // The guest's next frames. pace: how fast its record turns. Slower than the others it falls behind, and what it falls behind by is kept.
  // behind: how much later than its own count it is read, to come out together with the engine's own sound. That changes when a device that takes its time comes onto one of the engine's tracks, or goes. A little way it slides there, so slowly that nobody hears it, instead of leaving a tick; a longer one it goes at once, from the one place over to the other
  void read(int64_t f, int m, double pace, int late) {
    const Guest &g = *guest; const int64_t to = g.to.load(std::memory_order_acquire), from = std::max(g.from.load(std::memory_order_relaxed), to - Guest::N + 2048), k0 = f + g.late.load(std::memory_order_relaxed); bool gone = false; if (behind < 0) behind = late; if (over >= 1 && std::fabs(late - behind) > 64) { before = behind; behind = late; over = 0; }
    auto get = [&](int64_t k, float &a, float &b) { if (k < from || k >= to) { a = b = 0; gone = true; return; } const size_t i = (size_t)(k & (Guest::N - 1)); a = g.l[i]; b = g.r[i]; };
    if (slip == 0 && pace >= 1 && behind == late && over >= 1) for (int i = 0; i < m; i++) get(k0 - late + i, gL[(size_t)i], gR[(size_t)i]);
    else for (int i = 0; i < m; i++) {
      if (over >= 1) behind += clampv(late - behind, -.004, .004); float &l = gL[(size_t)i], &r = gR[(size_t)i];
      auto at = [&](double p, float &x, float &y) { const int64_t k = (int64_t)std::floor(p); const float t = (float)(p - (double)k); float a[4], b[4]; for (int q = 0; q < 4; q++) get(k - 1 + q, a[q], b[q]); auto go = [t](const float *v) { return v[1] + .5f * t * (v[2] - v[0] + t * (2 * v[0] - 5 * v[1] + 4 * v[2] - v[3] + t * (3 * (v[1] - v[2]) + v[3] - v[0]))); }; x = go(a); y = go(b); };
      at((double)(k0 + i) - behind - slip, l, r); if (over < 1) { float a, b; at((double)(k0 + i) - before - slip, a, b); const float w = Way::soft(over); l = a + (l - a) * w; r = b + (r - b) * w; over += 1 / 960.f; } slip += 1 - pace; }
    if (gone) guest->hungry.fetch_add(1, std::memory_order_relaxed);
  }
  // What a channel sends goes round and round, three quarters of a beat apart, and gets darker every time
  void send(const float *l, const float *r, int m, float amount, float sr) {
    if (amount <= 0 && sent <= 1e-5f && tail <= 0) { sent = 0; ringing = false; return; } float p = 0; const float k = 1 / (.004f * sr);
    for (int i = 0; i < m; i++) { sent += clampv(amount - sent, -k, k); float a, b; echo.tick(l[i] * sent, r[i] * sent, .6f, .35f, .15f, 0, .1f, a, b); eL[(size_t)i] = a * .85f; eR[(size_t)i] = b * .85f; p = std::max(p, std::max(std::fabs(a), std::fabs(b))); }
    if (p > 3e-4f || sent > 0) hold = 1.2f * sr; else hold -= (float)m; tail = hold > 0 ? std::max(p, 1e-5f) : 0; ringing = tail > 0;          // it is over when nothing has come back for longer than one round takes
  }
  // What the two of them throw into the wash, after their faders. l, r: the engine's channel, a, b: the guest's, if there is one
  void splashes(const float *l, const float *r, const float *a, const float *b, int m, float sr) { if (!wet()) return; const float *p[4]; p[in * 2] = l; p[in * 2 + 1] = r; p[2 - in * 2] = a; p[3 - in * 2] = b; wash.run(p, splash, wL.data(), wR.data(), m, sr); }
  bool ringing = false; void add(float *l, float *r, int m) { if (wash.rings()) for (int i = 0; i < m; i++) { l[i] += wL[(size_t)i]; r[i] += wR[(size_t)i]; } if (ringing) for (int i = 0; i < m; i++) { l[i] += eL[(size_t)i]; r[i] += eR[(size_t)i]; } if (rise.on()) rise.run(l, r, m, rAt, rBy, sr_); }
};

// The pads beside the desk: eight sounds that don't belong to any record. A press waits for its place on the line of the song that is open
struct Booth {
  PadPlayer p; struct Due { int pad = -1; double at = 0; float from = 0, vel = 1; } due[16];
  // at: the beat it starts on. If that is past already, it starts inside itself
  void press(int pad, double at, float vel, float from) { for (auto &d : due) if (d.pad == pad) d.pad = -1; for (auto &d : due) if (d.pad < 0) { d = {pad, at, from, vel}; return; } }
  // b: the beats of the engine under each chunk, late: how many frames later than that its music comes out here
  void run(float *L, float *R, int n, const double *b, double bps, float sr, int late) {
    for (int c = 0, k = 0; c < n; c += CHUNK, k++) {
      const int m = std::min(CHUNK, n - c); const double bpf = (b[k + 1] - b[k]) / m, b0 = b[k] - late * bpf; int done = 0;
      while (true) { Due *x = nullptr; for (auto &d : due) if (d.pad >= 0 && d.at < b0 + m * bpf && (!x || d.at < x->at)) x = &d; if (!x) break; const int o = (int)clampv(std::ceil((x->at - b0) / bpf - 1e-6), (double)done, (double)m); if (o > done) p.run(L + c + done, R + c + done, o - done, bpf, b0 + done * bpf); done = o; Ev e; e.beat = b0 + o * bpf; e.vel = x->vel; e.gate = 1e5f; p.hit(x->pad, e, 0, x->from, 1, false, bps); x->pad = -1; }
      if (done < m) p.run(L + c + done, R + c + done, m - done, bpf, b0 + done * bpf);
    }
  }
};

// The parts of a song: which track belongs to which of them, which of them you have switched off, and how loud a blend wants them
struct Crew {
  uint8_t of[32]; float hand[NCREW], now[NCREW]; Way plan; int side = 0;          // side: 1 for the song that comes in, 2 for the one that leaves, 0 if there is only one
  float own[NCREW]; uint8_t hush = 0, only = 0;          // and the song's own five faders in the mixer: how loud each part is, which are muted, and which are on solo (a bit for each)
  Crew() { for (auto &x : of) x = GP_MUSIC; for (int i = 0; i < NCREW; i++) hand[i] = now[i] = own[i] = 1; }
  void at(int64_t f) { for (int g = 0; g < NCREW; g++) now[g] = hush >> g & 1 ? 0.f : hand[g] * own[g] * (side ? plan.share(side == 1, g, f) : 1.f); }
  void set(int g, float v, int how) { const uint8_t b = (uint8_t)(1 << g); own[g] = clampv(v, 0.f, 2.f); hush = how & 1 ? hush | b : hush & ~b; only = how & 2 ? only | b : only & ~b; }
};
}  // namespace ch
