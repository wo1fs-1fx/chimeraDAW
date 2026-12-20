// Nodes: fields on the board. A node is a place with a ring round it, and every module the ring touches goes through what the node
// does: the nearer, the more. It can stand still or travel, and where it is at any moment is worked out from the beat, like everything
// else here, so its journey is always in time, and the same each time round. The beat it goes by is the song's: at the same place in the
// song a node is always at the same place on the board, whenever you pressed Play, and so a bounce has it there too. While a cycle goes
// round it travels on. The interface works out the same places to draw them.
#pragma once
#include "clips.h"
#include "seq.h"

namespace ch {
enum NodeKind { ND_FROST, ND_THIN, ND_HEAT, ND_DUST, ND_STATIC, ND_FOG, ND_RIPPLE, ND_STROBE, ND_WARP, ND_VOID, NKINDS };       // closes from the top; from the bottom; drives; grinds down; noise that follows the sound; reverb; echo; chops in time; a sweeping comb; swallows
enum NodeMove { MV_STILL, MV_ORBIT, MV_SWAY, MV_EIGHT, MV_WANDER, MV_PATH, NMOVES };
constexpr int MAXNODES = 12, NPATH = 64; constexpr float SEAT_W = 300, SEAT_H = 186;                  // how big a module is on the board

// amt: how much at the middle. tone: what else there is to say about it (resonance, color, rate). size, ang, beats: how far, which way and
// how long its journey is. pulse: how much it breathes with the kick. path: a journey you drew, as steps away from x, y
struct Node { int id = 0; uint8_t kind = 0, move = 0; bool on = true; float x = 0, y = 0, r = 260, amt = .8f, tone = .5f, size = 160, ang = 0, beats = 16, pulse = 0; int np = 0; float path[NPATH][2] = {{0}}; };
struct NodeSet : Thing { Node n[MAXNODES]; int count = 0; bool on = true; float seat[MAXHEADS][2] = {{0}}; bool has[MAXHEADS] = {false}; };     // seat: the upper left corner of every module

inline void nodeAt(const Node &n, double beat, float &x, float &y) {
  x = n.x; y = n.y; if (n.move == MV_STILL) return; const double per = std::max(.25, (double)n.beats), u = beat / per - std::floor(beat / per); const float a = (float)(DTAU * u), c = std::cos(n.ang), s = std::sin(n.ang);
  switch (n.move) {
    case MV_ORBIT: x += n.size * std::cos(a + n.ang); y += n.size * std::sin(a + n.ang); break;
    case MV_SWAY: { const float q = n.size * std::sin(a); x += c * q; y += s * q; break; }
    case MV_EIGHT: { const float p = n.size * std::sin(a), q = n.size * .5f * std::sin(2 * a); x += c * p - s * q; y += s * p + c * q; break; }
    case MV_WANDER: {                        // from one place to the next, four to a journey; the dice are its own
      const double v = beat / per * 4, k = std::floor(v); float f = (float)(v - k); f = f * f * (3 - 2 * f); const uint32_t i = (uint32_t)(int64_t)k, z = (uint32_t)n.id * 2; auto at = [&](uint32_t q, uint32_t ax) { return 2 * roll(z + ax, q, 5) - 1; };
      x += n.size * lerpf(at(i, 0), at(i + 1, 0), f); y += n.size * .7f * lerpf(at(i, 1), at(i + 1, 1), f); break; }
    case MV_PATH: if (n.np > 1) { const double v = u * n.np; const int i = std::min((int)v, n.np - 1), j = (i + 1) % n.np; const float f = (float)(v - i); x += lerpf(n.path[i][0], n.path[j][0], f); y += lerpf(n.path[i][1], n.path[j][1], f); } break;
    default: break;
  }
}
inline float nodeReach(const Node &n, float nx, float ny, const float *seat) {                        // 0 where the ring only just touches a module, 1 when the node is on it
  const float dx = std::max(std::max(seat[0] - nx, nx - seat[0] - SEAT_W), 0.f), dy = std::max(std::max(seat[1] - ny, ny - seat[1] - SEAT_H), 0.f), u = 1 - std::sqrt(dx * dx + dy * dy) / std::max(n.r, 1.f); return u <= 0 ? 0 : u * u * (3 - 2 * u);
}

// What the nodes do to one module. Every part is skipped while nothing asks for it, and glides in and out when something does
struct NodeFx {
  float now[NKINDS] = {0}, tone[NKINDS] = {.5f, .5f, .5f, .5f, .5f, .5f, .5f, .5f, .5f, .5f}; std::atomic<float> shown[NKINDS]; float dry = 1, dryTo = 1;               // dry: how much of the sound itself is left
  bool awake = false;
  MxFilter lp[2], hp[2]; Svf nz[2]; float th[2] = {0}, hl[2] = {0}, hold[2] = {0}, env[2] = {0}, gate = 1; double cr = 0; uint32_t dice = 1234567; static constexpr int WN = 1024; float w[2][WN] = {{0}}; int wi = 0;
  NodeFx() { for (auto &s : shown) s = 0; }
  static inline float lcosh(float x) { const float a = std::fabs(x); return a + std::log1p(std::exp(-2 * a)) - .69314718f; }
  static inline float soft(float x, float &was) { const float d = x - was, y = std::fabs(d) > 1e-3f ? (lcosh(x) - lcosh(was)) / d : std::tanh(.5f * (x + was)); was = x; return y; }       // tanh, averaged between the samples: no aliasing to speak of and no delay
  void run(float *L, float *R, int n, double b0, double bpf, const float *want, const float *tn, float sr) {
    const float k = 1 - std::exp(-n / (.018f * sr)); bool any = false; for (int i = 0; i < NKINDS; i++) { now[i] += (want[i] - now[i]) * k; if (now[i] < 2e-4f && want[i] <= 0) now[i] = 0; if (want[i] > 0) tone[i] += (tn[i] - tone[i]) * (now[i] < .01f ? 1 : k); any |= now[i] > 0; }
    dryTo = 1; if (!any) { if (awake) { for (int c = 0; c < 2; c++) { lp[c] = hp[c] = MxFilter(); nz[c] = Svf(); th[c] = hl[c] = hold[c] = env[c] = 0; std::fill(w[c], w[c] + WN, 0.f); } gate = 1; awake = false; } return; }
    awake = true; float *x[2] = {L, R};
    if (const float a = now[ND_HEAT]; a > 0) { const float dr = 1 + 3 * a + 15 * a * a, mk = 1 / std::sqrt(dr), m = std::min(1.f, a * 2.5f), lk = 1 - std::exp(-TAU * 2200 * std::pow(8.f, tone[ND_HEAT]) / sr); for (int c = 0; c < 2; c++) for (int i = 0; i < n; i++) { const float y = soft(x[c][i] * dr, th[c]) * mk * 1.25f; hl[c] += (y - hl[c]) * lk; x[c][i] += (hl[c] - x[c][i]) * m; } }
    if (const float a = now[ND_DUST]; a > 0) { const float q = std::exp2(12 - 9.5f * a * (1.2f - .7f * tone[ND_DUST])), m = std::min(1.f, a * 4); const double st = 1 / (1 + 34. * a * a * (.15 + tone[ND_DUST])); for (int i = 0; i < n; i++) { if ((cr += st) >= 1) { cr -= 1; for (int c = 0; c < 2; c++) hold[c] = std::round(x[c][i] * q) / q; } for (int c = 0; c < 2; c++) x[c][i] += (hold[c] - x[c][i]) * m; } }
    if (const float a = now[ND_WARP]; a > 0) { static const float PER[5] = {16, 8, 4, 2, 1}; const double per = PER[clampv((int)std::lround(tone[ND_WARP] * 4), 0, 4)]; const float fb = .25f + .55f * a, m = .85f * a; for (int i = 0; i < n; i++) { const float s = .5f - .5f * std::cos((float)(DTAU * std::fmod((b0 + i * bpf) / per + 64, 1.))), d = (.22f + 5.2f * s * s) * .001f * sr; const int di = (int)d; const float f = d - di; for (int c = 0; c < 2; c++) { const float p = w[c][(wi - di) & (WN - 1)], z = w[c][(wi - di - 1) & (WN - 1)], y = p + (z - p) * f; w[c][wi] = x[c][i] + std::tanh(y * fb * 1.1f); x[c][i] = (x[c][i] + y * m) / (1 + .55f * m); } wi = (wi + 1) & (WN - 1); } }
    if (const float a = now[ND_FROST]; a > 0) { const float fc = 18000 * std::pow(110.f / 18000, std::pow(a, .85f)), re = .08f + .62f * tone[ND_FROST] * std::min(1.f, a * 3), m = std::min(1.f, a * 12); for (int c = 0; c < 2; c++) { lp[c].set(F_LP24, fc, re, sr); for (int i = 0; i < n; i++) { const float y = lp[c].tick(x[c][i]); x[c][i] += (y - x[c][i]) * m; } } }
    if (const float a = now[ND_THIN]; a > 0) { const float fc = 22 * std::pow(3600.f / 22, std::pow(a, .9f)), re = .05f + .5f * tone[ND_THIN] * std::min(1.f, a * 3), m = std::min(1.f, a * 12); for (int c = 0; c < 2; c++) { hp[c].set(F_HP24, fc, re, sr); for (int i = 0; i < n; i++) { const float y = hp[c].tick(x[c][i]); x[c][i] += (y - x[c][i]) * m; } } }
    if (const float a = now[ND_STATIC]; a > 0) { const float up = 1 - std::exp(-1.f / (.0015f * sr)), dn = 1 - std::exp(-1.f / (.07f * sr)), g = 2.6f * a; for (int c = 0; c < 2; c++) { nz[c].set(350 * std::pow(26.f, tone[ND_STATIC]), .8f, sr); for (int i = 0; i < n; i++) { const float v = std::fabs(x[c][i]); env[c] += (v - env[c]) * (v > env[c] ? up : dn); dice = dice * 196314165u + 907633515u; float l, b, h; nz[c].tick((float)(int32_t)dice / 2147483648.f, l, b, h); x[c][i] += b * env[c] * g; } } }
    if (const float a = now[ND_STROBE]; a > 0) { static const double ST[7] = {1, 2. / 3, .5, 1. / 3, .25, 1. / 6, .125}; const double st = ST[clampv((int)std::lround(tone[ND_STROBE] * 6), 0, 6)]; const float up = 1 - std::exp(-1.f / (.0008f * sr)), dn = 1 - std::exp(-1.f / (.0035f * sr)); for (int i = 0; i < n; i++) { const double u = (b0 + i * bpf) / st, f = u - std::floor(u); const float to = f < .52 ? 1.f : 0.f; gate += (to - gate) * (to > gate ? up : dn); const float g = 1 - a * (1 - gate); L[i] *= g; R[i] *= g; } }
    if (const float a = now[ND_VOID]; a > 0) { const float g = std::pow(1 - std::min(a, 1.f), 1 + 2.5f * tone[ND_VOID]); for (int i = 0; i < n; i++) { L[i] *= g; R[i] *= g; } }
    for (int i : {ND_FOG, ND_RIPPLE}) if (now[i] > 0) dryTo *= 1 - .95f * now[i] * tone[i] * tone[i];                    // it can also wash away what it wets
  }
};
}  // namespace ch
