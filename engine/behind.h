// A plug-in may need time. One that looks ahead, or that cuts the sound into long pieces, hands it back thousands of frames late, and then everybody else has to wait for it. And not only their sound does:
// what a fader, a line, a kick or the glitch box does belongs to a moment of the song, and has to come as late as the sound of that moment. So the desk remembers what the clock said (Behind), and every
// part of it that works on a sound which has been waiting is told the time that sound was made at (engine/late.h). As long as nothing is late, none of this is there and the desk is the one it always was.
#pragma once
#include <cstdlib>
#include "heads.h"

namespace ch {

// What the desk remembers: what the clock said in every chunk, where the six knobs of every track stood, and the places where sound waits. The host makes it, as large as the song needs it, whenever something in it is late
struct Behind : Thing {
  enum { W_MIX, W_ECHO, W_ROOM, W_A, W_B, W_MIX2, W_ECHO2, W_ROOM2, W_MIX3, W_SPACE2, W_OUT, W_HEAD, W_BARE = W_HEAD + USERHEADS, W_AUX = W_BARE + USERHEADS, W_KEY = W_AUX + USERHEADS, W_SEND = W_KEY + USERHEADS, NW = W_SEND + 4 * USERHEADS };          // W_HEAD: a track with all that is on it. W_BARE: a track before that, if an instrument is late. W_AUX: what its pads send into the space. W_KEY: its bare sound, for whoever listens to it. W_SEND: what the tracks of a group that is late send to Echo, Space, A and B
  struct Was { int64_t at = 0; int m = CHUNK; double b0 = 0, b1 = 0, org = 0, trip = 0, pos = 0, bps = 2.9, click = 1e30, dip = 1e30; float mac[MACROS], src[SOURCES]; int scale = 1, root = 5; uint32_t lap = 0; bool edge = false, still = false, leap = false; };
  struct Com { float v[P_OWN], bus[2]; bool leapt, rode; };
  int N = 0, RN = 0; int64_t from = -1, nw = -1; std::vector<Was> was; std::vector<float> duck; std::vector<Com> com; std::vector<std::array<float, 16>> then[2]; Wait w[NW]; float *room = nullptr; std::vector<float> key[USERHEADS], side[7]; std::vector<int64_t> hit[USERHEADS]; int nh[USERHEADS] = {0};          // from: the first frame it knows of. room: where all of the waiting is done. Nothing touches the parts of it that nobody needs, so those cost nothing. side: what goes to Echo, Space, A and B from one group. hit: when each track's last notes were struck
  // most: how late the desk may get
  explicit Behind(int most) {
    N = 1 << 14; while (N < most + 2 * MAXF) N <<= 1; RN = N / CHUNK * 4; was.resize((size_t)RN); duck.assign((size_t)N, 0.f); com.resize((size_t)(RN * USERHEADS)); for (auto &t : then) t.resize((size_t)RN); for (auto &k : key) k.assign(2 * MAXF, 0.f); for (auto &s : side) s.assign(MAXF, 0.f); for (auto &h : hit) h.assign(HITS, -1);
    room = (float *)std::calloc((size_t)N * 2 * NW, sizeof(float)); for (int i = 0; i < NW; i++) w[i].in(room + (size_t)i * 2 * (size_t)N, room + ((size_t)i * 2 + 1) * (size_t)N, N);
  }
  ~Behind() override { std::free(room); }
  static constexpr int HITS = 64;
  int most() const { return N - 2 * MAXF; }                                                   // the latest it can do
  bool knows(int64_t now, int late) const { return from >= 0 && now - late >= from; }        // far enough back
  Was &rec(int64_t k) { return was[(size_t)(k & (RN - 1))]; } const Was &rec(int64_t k) const { return was[(size_t)(k & (RN - 1))]; }
  int64_t first() const { return std::max<int64_t>(0, nw - RN + 1); }
  int64_t find(int64_t f) const { int64_t lo = first(), hi = nw; while (lo < hi) { const int64_t k = (lo + hi + 1) / 2; if (rec(k).at <= f) lo = k; else hi = k - 1; } return lo; }          // the chunk frame f was in

  // One buffer of the clock, f: its first frame. leap: the song starts with it
  void note(const Timeline &t, int64_t f, const double *click, const double *dip, bool leap) {
    if (from < 0) from = f; for (int c = 0; c < t.chunks; c++) { Was &q = rec(++nw); q.at = f + c * CHUNK; q.m = std::min(CHUNK, t.frames - c * CHUNK); q.b0 = t.b[c]; q.b1 = t.b[c + 1]; q.org = t.org[c]; q.trip = t.trip[c]; q.pos = t.pos[c]; q.bps = t.bps; q.click = click[c]; q.dip = dip[c]; std::copy(t.mac[c], t.mac[c] + MACROS, q.mac); std::copy(t.src[c], t.src[c] + SOURCES, q.src); q.scale = t.scale; q.root = t.root; q.lap = t.lap; q.edge = t.stepEdge[c]; q.still = t.still; q.leap = leap && !c; }
    for (int i = 0; i < t.frames; i++) duck[(size_t)((f + i) & (N - 1))] = t.duck[i];
  }
  // Makes t what it was for the n frames from f0 on. Says whether the song started in them
  bool at(Timeline &t, int64_t f0, int n, double *click, double *dip) const {
    int64_t k = find(f0); const Was *q = &rec(k); bool leap = false; t.frames = n; t.chunks = (n + CHUNK - 1) / CHUNK;
    for (int c = 0; c < t.chunks; c++) {
      const int64_t f = f0 + c * CHUNK; bool edge = !c && q->at > f - CHUNK && q->edge; if (!c) leap = q->at > f - CHUNK && q->leap; while (k < nw && rec(k + 1).at <= f) { q = &rec(++k); edge |= q->edge; leap |= q->leap; }
      const double d = (double)(f - q->at), bpf = (q->b1 - q->b0) / q->m; t.b[c] = d == 0 ? q->b0 : q->b0 + d * bpf; t.org[c] = q->org; t.trip[c] = q->trip; t.pos[c] = d == 0 ? q->pos : q->pos + d * bpf; click[c] = q->click; dip[c] = q->dip; std::copy(q->mac, q->mac + MACROS, t.mac[c]); std::copy(q->src, q->src + SOURCES, t.src[c]); t.stepEdge[c] = edge;
    }
    const int64_t z = f0 + n; while (k < nw && rec(k + 1).at < z) { q = &rec(++k); leap |= q->leap; } t.b[t.chunks] = z == q->at + q->m ? q->b1 : q->b0 + (double)(z - q->at) * (q->b1 - q->b0) / q->m; t.bps = q->bps; t.scale = q->scale; t.root = q->root; t.lap = q->lap; t.still = q->still; for (int i = 0; i < n; i++) t.duck[i] = duck[(size_t)((f0 + i) & (N - 1))]; return leap;
  }
  // The six knobs every track has: written down as they are now, and put back as they were for the sound that begins with frame f0. Only the desk looks at them there; the track itself sets them anew in the next buffer
  void keep(const Head &h, int chunks) { for (int c = 0; c < chunks; c++) { Com &q = com[(size_t)h.slot * (size_t)RN + (size_t)((nw - chunks + 1 + c) & (RN - 1))]; std::copy(h.com[c], h.com[c] + P_OWN, q.v); q.bus[0] = h.rode ? h.busAt[c][0] : h.bus[0]; q.bus[1] = h.rode ? h.busAt[c][1] : h.bus[1]; q.leapt = h.leapt && !c; q.rode = h.rode; } }
  void wear(Head &h, int64_t f0, int n) const {
    int64_t k = find(f0); const int chunks = (n + CHUNK - 1) / CHUNK; h.leapt = h.rode = false; const Com *q = nullptr;
    for (int c = 0; c < chunks; c++) { while (k < nw && rec(k + 1).at <= f0 + c * CHUNK) k++; q = &com[(size_t)h.slot * (size_t)RN + (size_t)(k & (RN - 1))]; std::copy(q->v, q->v + P_OWN, h.com[c]); h.busAt[c][0] = q->bus[0]; h.busAt[c][1] = q->bus[1]; h.leapt |= q->leapt; h.rode |= q->rode; } if (q) std::copy(q->v, q->v + P_OWN, h.val);
  }
  // Echo and Space may have plug-ins of their own, which come before their level: that has to wait for them, too
  void keep(int i, const Fixed &h, int chunks) { for (int c = 0; c < chunks; c++) std::copy(h.rider.on ? h.then[c] : h.val, (h.rider.on ? h.then[c] : h.val) + h.np, then[i][(size_t)((nw - chunks + 1 + c) & (RN - 1))].begin()); }
  void wear(int i, Fixed &h, int64_t f0, int n) const { int64_t k = find(f0); const int chunks = (n + CHUNK - 1) / CHUNK; for (int c = 0; c < chunks; c++) { while (k < nw && rec(k + 1).at <= f0 + c * CHUNK) k++; const auto &q = then[i][(size_t)(k & (RN - 1))]; std::copy(q.begin(), q.begin() + h.np, h.then[c]); if (c == chunks - 1) std::copy(q.begin(), q.begin() + h.np, h.val); } }
  // When a track's notes were struck, for whoever dips under them
  void struck(const Head &h, int64_t f) { for (int i = 0; i < h.nev; i++) if (const Ev &z = h.ev[i]; z.lane < LANE_KEYUP && z.vel > 0 && z.late <= 0 && z.frame >= 0) hit[h.slot][(size_t)(nh[h.slot]++ & (HITS - 1))] = f + z.frame; }
  void strikes(int slot, int64_t f0, int n, float *dip) const { for (const int64_t f : hit[slot]) if (f >= f0 && f < f0 + n) dip[(size_t)(f - f0)] = 1; }
};

}  // namespace ch
