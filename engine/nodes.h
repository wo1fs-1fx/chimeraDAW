// Nodes: fields on the board. A node is a place with a ring round it, and every module the ring touches goes through what the node
// does: the nearer, the more. It can stand still or travel, and where it is at any moment is worked out from the beat, like everything
// else here, so its journey is always in time, and the same each time round. The beat it goes by is the song's: at the same place in the
// song a node is always at the same place on the board, whenever you pressed Play, and so a bounce has it there too. While a cycle goes
// round it travels on. The interface works out the same places to draw them.
#pragma once
#include <cstdlib>
#include "clips.h"
#include "seq.h"

namespace ch {
enum NodeKind { ND_FROST, ND_THIN, ND_HEAT, ND_DUST, ND_STATIC, ND_FOG, ND_RIPPLE, ND_STROBE, ND_WARP, ND_VOID, ND_SCREW, ND_TAPE, ND_PUMP, ND_HALF, ND_ROLL, ND_SPIN, NKINDS };       // closes from the top; from the bottom; drives; grinds down; noise that follows the sound; reverb; echo; chops in time; a sweeping comb; swallows;
// and six old tricks: lower and heavier, as if slowed down; a worn cassette; ducks on every beat; half speed; rolls the end of a phrase; goes round between the speakers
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
  float now[NKINDS] = {0}, tone[NKINDS]; std::atomic<float> shown[NKINDS]; float dry = 1, dryTo = 1;               // dry: how much of the sound itself is left
  bool awake = false;
  MxFilter lp[2], hp[2]; Svf nz[2]; float th[2] = {0}, hl[2] = {0}, hold[2] = {0}, env[2] = {0}, gate = 1; double cr = 0; uint32_t dice = 1234567; static constexpr int WN = 1024; float w[2][WN] = {{0}}; int wi = 0;
  // What the six old tricks remember. past: the last five seconds and more as they came in, for half speed and for the roll. It is asked for in one piece and not touched until the song has
  // one of those two nodes switched on, so a head in a song without them costs nothing; from then on it is written all the time, whether the node is near or not, so that there is something
  // to read the moment it arrives. filled: how much of it is real. sc, tp: the last moments, for the pitch and for the tape. live: the parts that have something of the sound in them
  static constexpr int SN = 4096, TN = 1024; int PN = 1 << 18; float *past[2] = {nullptr, nullptr}; int pw = 0, filled = 0; double hs = 0, hu = -1, rd = 0, rin = 1e9;          /* hs, hu: frames since half speed's last seam, and where in its stretch it was a frame ago. rd, rin: how far back the roll reads in this piece, and where in the piece it was */
   bool live[NKINDS] = {false}; float sc[2][SN] = {{0}}, tp[2][TN] = {{0}}, tlp[2] = {0, 0}, tsat[2] = {0, 0}, hiss = 0; int sw = 0, tw = 0; double sph = 0; float pumpG = 1, spinL = 1, spinR = 1;
  NodeFx() { for (auto &s : shown) s = 0; for (auto &t : tone) t = .5f; for (auto &q : past) q = (float *)std::calloc((size_t)PN, sizeof(float)); }
  ~NodeFx() { for (auto *q : past) std::free(q); } NodeFx(const NodeFx &) = delete; NodeFx &operator=(const NodeFx &) = delete;
  void room(float sr) { int want = 1 << 18; while (want < sr * 5.4f) want <<= 1; if (want == PN && past[0] && past[1]) return; for (auto &q : past) { std::free(q); q = (float *)std::calloc((size_t)want, sizeof(float)); } PN = want; pw = filled = 0; }          // before the head is heard: as long at 96 kHz as at 48
  inline float back(int c, int at, double d) const { const int di = (int)d; const float f = (float)(d - di), a = past[c][(at - di) & (PN - 1)], b = past[c][(at - di - 1) & (PN - 1)]; return a + (b - a) * f; }          // what came in d frames before the one written at `at`
  void remember(const float *L, const float *R, int n) { if (!past[0] || !past[1]) return; for (int i = 0; i < n; i++) { past[0][pw] = L[i]; past[1][pw] = R[i]; pw = (pw + 1) & (PN - 1); } filled = std::min(PN, filled + n); }
  void clear(int k) { for (int c = 0; c < 2; c++) switch (k) { case ND_SCREW: std::fill(sc[c], sc[c] + SN, 0.f); sph = 0; break; case ND_TAPE: std::fill(tp[c], tp[c] + TN, 0.f); tlp[c] = tsat[c] = 0; hiss = 0; break; case ND_WARP: std::fill(w[c], w[c] + WN, 0.f); break; case ND_FROST: lp[c] = MxFilter(); break; case ND_THIN: hp[c] = MxFilter(); break; case ND_STATIC: nz[c] = Svf(); env[c] = 0; break; case ND_HEAT: th[c] = hl[c] = 0; break; case ND_DUST: hold[c] = 0; break; case ND_STROBE: gate = 1; break; default: break; } }          // a part that has gone quiet forgets what it held, so that it does not play it when it comes back
  static inline float lcosh(float x) { const float a = std::fabs(x); return a + std::log1p(std::exp(-2 * a)) - .69314718f; }
  static inline float soft(float x, float &was) { const float d = x - was, y = std::fabs(d) > 1e-3f ? (lcosh(x) - lcosh(was)) / d : std::tanh(.5f * (x + was)); was = x; return y; }       // tanh, averaged between the samples: no aliasing to speak of and no delay
  void run(float *L, float *R, int n, double b0, double bpf, const float *want, const float *tn, float sr, bool keep = false) {
    const float k = 1 - std::exp(-n / (.018f * sr)); bool any = false; for (int i = 0; i < NKINDS; i++) { now[i] += (want[i] - now[i]) * k; if (now[i] < 2e-4f && want[i] <= 0) now[i] = 0; if (want[i] > 0) tone[i] += (tn[i] - tone[i]) * (now[i] < .01f ? 1 : k); any |= now[i] > 0; if (now[i] > 0) live[i] = true; else if (live[i]) { live[i] = false; clear(i); } }
    const bool rec = (keep || now[ND_HALF] > 0 || now[ND_ROLL] > 0) && past[0] && past[1]; const int p0 = pw, f0 = filled; if (rec) remember(L, R, n); else filled = 0;          /* as it came in, before anything here touches it */
    dryTo = 1; if (!any) { if (awake) { for (int c = 0; c < 2; c++) { lp[c] = hp[c] = MxFilter(); nz[c] = Svf(); th[c] = hl[c] = hold[c] = env[c] = tlp[c] = tsat[c] = 0; std::fill(w[c], w[c] + WN, 0.f); std::fill(sc[c], sc[c] + SN, 0.f); std::fill(tp[c], tp[c] + TN, 0.f); } gate = pumpG = spinL = spinR = 1; hiss = 0; sph = 0; awake = false; } return; }
    awake = true; float *x[2] = {L, R};
    // Half speed and the roll read back through what came in. Half speed: every stretch of so many beats plays its own first half, twice as slowly and an octave down. The roll: the last
    // two beats of every so many bars are the half beat before them over and over, twice as fast in the second. Where one piece ends and the next begins, a millisecond and a half of nothing
    if (const float ah = now[ND_HALF], ar = now[ND_ROLL]; (ah > 0 || ar > 0) && rec) {
      static const double HP[4] = {.5, 1, 2, 4}, RB[4] = {4, 8, 16, 32}; double per = HP[clampv((int)std::lround(tone[ND_HALF] * 3), 0, 3)]; while (per > .5 && per * .5 / bpf > PN * .9) per *= .5; const double cyc = RB[clampv((int)std::lround(tone[ND_ROLL] * 3), 0, 3)], fl = .0015 * sr * bpf; const float mh = std::min(1.f, ah * 1.5f), mr = std::min(1.f, ar * 1.5f);          /* half speed never reads further back than half its stretch: four beats fit down to 25 BPM */
      for (int i = 0; i < n; i++) { const double b = b0 + i * bpf; const int at = p0 + i, have = std::min(PN - 8, f0 + i);          // have: how far back there is something to read. Before that, the sound as it is: it turns into the slowed one at the next seam, where both are silent for a moment
        // Both are counted in frames from the seam on, not worked out from the beat at every sample: while the tempo is on its way somewhere the beat is a little longer or shorter in every piece of the buffer, and what is read would jump each time
        if (mh > 0) { const double u = b - std::floor(b / per) * per; if (hu < 0 || u < hu || u > hu + 8 * bpf) hs = u / bpf; else hs += 1; hu = u; const double d = hs * .5; const float e = (float)clampv(std::min(u, per - u) / fl, 0., 1.); for (int c = 0; c < 2; c++) { const float y = d <= have ? back(c, at, d) : x[c][i]; x[c][i] += (y * e - x[c][i]) * mh; } } else hu = -1;
        if (mr > 0) { const double v = b - std::floor(b / cyc) * cyc - (cyc - 2); if (v >= 0) { const double sl = v < 1 ? .5 : .25, in = v - std::floor(v / sl) * sl; if (in < rin || in > rin + 8 * bpf) rd = (v + .5 - in) / bpf; rin = in; if (rd <= have) { const float e = (float)clampv(std::min(in, sl - in) / fl, 0., 1.); for (int c = 0; c < 2; c++) x[c][i] += (back(c, at, rd) * e - x[c][i]) * mr; } } else rin = 1e9; } else rin = 1e9; }
    }
    // Lower, with its time kept: two readers fall behind through the last 43 ms, each fading in as it starts over and out before it has to jump
    if (const float a = now[ND_SCREW]; a > 0) { static const float ST[6] = {2, 3, 4, 5, 7, 12}; const double st = (1 - std::exp2(-ST[clampv((int)std::lround(tone[ND_SCREW] * 5), 0, 5)] / 12.)) / (SN / 2); const float m = std::min(1.f, a * 1.4f);
      for (int i = 0; i < n; i++) { sph += st; if (sph >= 1) sph -= 1; const double p2 = sph + .5 - std::floor(sph + .5), d1 = sph * (SN / 2), d2 = p2 * (SN / 2); const float w1 = .5f - .5f * std::cos((float)(DTAU * sph)), w2 = 1 - w1; const int i1 = (int)d1, i2 = (int)d2; const float f1 = (float)(d1 - i1), f2 = (float)(d2 - i2);
        for (int c = 0; c < 2; c++) { sc[c][sw] = x[c][i]; const float a1 = sc[c][(sw - i1) & (SN - 1)], b1 = sc[c][(sw - i1 - 1) & (SN - 1)], a2 = sc[c][(sw - i2) & (SN - 1)], b2 = sc[c][(sw - i2 - 1) & (SN - 1)], y = (a1 + (b1 - a1) * f1) * w1 + (a2 + (b2 - a2) * f2) * w2; x[c][i] += (y - x[c][i]) * m; } sw = (sw + 1) & (SN - 1); } }
    // A worn cassette: the speed wanders once every four beats and flutters three times a beat, the top wears off, the tape packs the loud parts down, and it hisses while there is something on it
    if (const float a = now[ND_TAPE]; a > 0) { const float wear = .3f + .7f * tone[ND_TAPE], m = std::min(1.f, a * 4), wow = .0020f * sr * a * wear, flt = .00005f * sr * a * wear, base = .006f * sr, lk = 1 - std::exp(-TAU * (16000 * std::pow(3200.f / 16000, a * wear)) / sr), dr = 1 + 1.6f * a * wear, up = 1 - std::exp(-1.f / (.01f * sr)), dn = 1 - std::exp(-1.f / (1.5f * sr));
      for (int i = 0; i < n; i++) { const double b = b0 + i * bpf; const float d = base + wow * std::sin((float)(DTAU * (b / 4 - std::floor(b / 4)))) + flt * std::sin((float)(DTAU * (b * 3 - std::floor(b * 3))) + 1.3f); const int di = (int)d; const float f = d - di, lv = std::max(std::fabs(L[i]), std::fabs(R[i])); hiss += (lv - hiss) * (lv > hiss ? up : dn);
        for (int c = 0; c < 2; c++) { tp[c][tw] = x[c][i]; const float p = tp[c][(tw - di) & (TN - 1)], z = tp[c][(tw - di - 1) & (TN - 1)]; float y = p + (z - p) * f; y = soft(y * dr, tsat[c]) / dr * (1 + .18f * (dr - 1)); tlp[c] += (y - tlp[c]) * lk; dice = dice * 196314165u + 907633515u; y = tlp[c] + (float)(int32_t)dice / 2147483648.f * .0035f * a * wear * std::min(1.f, hiss * 8); x[c][i] += (y - x[c][i]) * m; } tw = (tw + 1) & (TN - 1); } }
    if (const float a = now[ND_HEAT]; a > 0) { const float dr = 1 + 3 * a + 15 * a * a, mk = 1 / std::sqrt(dr), m = std::min(1.f, a * 2.5f), lk = 1 - std::exp(-TAU * 2200 * std::pow(8.f, tone[ND_HEAT]) / sr); for (int c = 0; c < 2; c++) for (int i = 0; i < n; i++) { const float y = soft(x[c][i] * dr, th[c]) * mk * 1.25f; hl[c] += (y - hl[c]) * lk; x[c][i] += (hl[c] - x[c][i]) * m; } }
    if (const float a = now[ND_DUST]; a > 0) { const float q = std::exp2(12 - 9.5f * a * (1.2f - .7f * tone[ND_DUST])), m = std::min(1.f, a * 4); const double st = 1 / (1 + 34. * a * a * (.15 + tone[ND_DUST])); for (int i = 0; i < n; i++) { if ((cr += st) >= 1) { cr -= 1; for (int c = 0; c < 2; c++) hold[c] = std::round(x[c][i] * q) / q; } for (int c = 0; c < 2; c++) x[c][i] += (hold[c] - x[c][i]) * m; } }
    if (const float a = now[ND_WARP]; a > 0) { static const float PER[5] = {16, 8, 4, 2, 1}; const double per = PER[clampv((int)std::lround(tone[ND_WARP] * 4), 0, 4)]; const float fb = .25f + .55f * a, m = .85f * a; for (int i = 0; i < n; i++) { const float s = .5f - .5f * std::cos((float)(DTAU * std::fmod((b0 + i * bpf) / per + 64, 1.))), d = (.22f + 5.2f * s * s) * .001f * sr; const int di = (int)d; const float f = d - di; for (int c = 0; c < 2; c++) { const float p = w[c][(wi - di) & (WN - 1)], z = w[c][(wi - di - 1) & (WN - 1)], y = p + (z - p) * f; w[c][wi] = x[c][i] + std::tanh(y * fb * 1.1f); x[c][i] = (x[c][i] + y * m) / (1 + .55f * m); } wi = (wi + 1) & (WN - 1); } }
    if (const float a = now[ND_FROST]; a > 0) { const float fc = 18000 * std::pow(110.f / 18000, std::pow(a, .85f)), re = .08f + .62f * tone[ND_FROST] * std::min(1.f, a * 3), m = std::min(1.f, a * 12); for (int c = 0; c < 2; c++) { lp[c].set(F_LP24, fc, re, sr); for (int i = 0; i < n; i++) { const float y = lp[c].tick(x[c][i]); x[c][i] += (y - x[c][i]) * m; } } }
    if (const float a = now[ND_THIN]; a > 0) { const float fc = 22 * std::pow(3600.f / 22, std::pow(a, .9f)), re = .05f + .5f * tone[ND_THIN] * std::min(1.f, a * 3), m = std::min(1.f, a * 12); for (int c = 0; c < 2; c++) { hp[c].set(F_HP24, fc, re, sr); for (int i = 0; i < n; i++) { const float y = hp[c].tick(x[c][i]); x[c][i] += (y - x[c][i]) * m; } } }
    if (const float a = now[ND_STATIC]; a > 0) { const float up = 1 - std::exp(-1.f / (.0015f * sr)), dn = 1 - std::exp(-1.f / (.07f * sr)), g = 2.6f * a; for (int c = 0; c < 2; c++) { nz[c].set(350 * std::pow(26.f, tone[ND_STATIC]), .8f, sr); for (int i = 0; i < n; i++) { const float v = std::fabs(x[c][i]); env[c] += (v - env[c]) * (v > env[c] ? up : dn); dice = dice * 196314165u + 907633515u; float l, b, h; nz[c].tick((float)(int32_t)dice / 2147483648.f, l, b, h); x[c][i] += b * env[c] * g; } } }
    if (const float a = now[ND_STROBE]; a > 0) { static const double ST[7] = {1, 2. / 3, .5, 1. / 3, .25, 1. / 6, .125}; const double st = ST[clampv((int)std::lround(tone[ND_STROBE] * 6), 0, 6)]; const float up = 1 - std::exp(-1.f / (.0008f * sr)), dn = 1 - std::exp(-1.f / (.0035f * sr)); for (int i = 0; i < n; i++) { const double u = (b0 + i * bpf) / st, f = u - std::floor(u); const float to = f < .52 ? 1.f : 0.f; gate += (to - gate) * (to > gate ? up : dn); const float g = 1 - a * (1 - gate); L[i] *= g; R[i] *= g; } }
    // Ducks on every beat and comes back, the way a kick pushes everything else down. How long it takes to come back is its own knob
    if (const float a = now[ND_PUMP]; a > 0) { const double len = .25 + .7 * tone[ND_PUMP], atk = .004 * sr * bpf; for (int i = 0; i < n; i++) { const double b = b0 + i * bpf, u = b - std::floor(b); float d = 0; if (u < len) { const float s = 1 - (float)(u / len); d = s * s * (3 - 2 * s) * (float)std::min(1., u / atk); } const float g = 1 - a * d; L[i] *= g; R[i] *= g; } }
    // Goes round between the speakers, in time
    if (const float a = now[ND_SPIN]; a > 0) { static const double SP[5] = {8, 4, 2, 1, .5}; const double per = SP[clampv((int)std::lround(tone[ND_SPIN] * 4), 0, 4)]; for (int i = 0; i < n; i++) { const double b = (b0 + i * bpf) / per; const float an = (1 + a * std::sin((float)(DTAU * (b - std::floor(b))))) * .25f * PI; L[i] *= std::cos(an) * 1.41421356f; R[i] *= std::sin(an) * 1.41421356f; } }
    if (const float a = now[ND_VOID]; a > 0) { const float g = std::pow(1 - std::min(a, 1.f), 1 + 2.5f * tone[ND_VOID]); for (int i = 0; i < n; i++) { L[i] *= g; R[i] *= g; } }
    for (int i : {ND_FOG, ND_RIPPLE}) if (now[i] > 0) dryTo *= 1 - .95f * now[i] * tone[i] * tone[i];                    // it can also wash away what it wets
  }
};
}  // namespace ch
