// More devices: one that repeats, one that chops, two rooms, one that sings and one that holds three bands. gear.h takes this in before its catalog.
// Whatever moves here counts from the beat, as everywhere. What costs time to make (the walls of CATACOMB) is made in ready(), by the thread that makes the device.
#pragma once

namespace ch {

// The last five seconds of a track. What is read between two samples looks at four of them
struct Reel {
  static constexpr int N = 1 << 18; std::vector<float> h[2]; int64_t w = 0; void init() { for (auto &q : h) q.assign(N, 0.f); } void clear() { for (auto &q : h) std::fill(q.begin(), q.end(), 0.f); }
  inline void put(float l, float r) { w++; h[0][(size_t)(w & (N - 1))] = l; h[1][(size_t)(w & (N - 1))] = r; }
  inline float read(int c, double p) const { p = clampv(p, (double)(w - N + 8), (double)w); const int64_t i = (int64_t)std::floor(p); const float f = (float)(p - i); auto s = [&](int64_t k) { return h[c][(size_t)(std::min(k, w) & (N - 1))]; }; const float b = s(i); if (f < 1e-5f) return b; const float a = s(i - 1), d = s(i + 1), e = s(i + 2); return (((.5f * (e - a) + 1.5f * (b - d)) * f + a - 2.5f * b + 2 * d - .5f * e) * f + .5f * (d - a)) * f + b; }
};

// ================================================================ SPASM: it takes hold of a piece of what it just heard, and says it again
enum { SZ_EVERY, SZ_AT, SZ_LEN, SZ_GRID, SZ_CHANCE, SZ_DROP, SZ_FADE, SZ_DARK, SZ_HEAR, SZ_MIX, SZ_OUT };
inline const Spec DS_SPASM[] = {
  {"every", "Every", 'e', R_1B, R_4B, R_4, "", false, CH_RATES, -1, 0, -1, 0, "How often it looks for something to take hold of"},
  {"at", "Starts At", 'i', 12, 0, 63, "16th", false, nullptr, -1, 0, -1, 0, "How many sixteenths into that time"},
  {"len", "Holds For", 'i', 4, 1, 64, "16th", false, nullptr, -1, 0, -1, 0, "For how many sixteenths it doesn't let go"},
  {"grid", "Piece", 'e', R_16, R_4, R_32, "", false, CH_RATES, -1, 0, -1, 0, "How long the piece is that it says again"},
  {"chance", "Chance", 'f', 1, 0, 1, "%", false, nullptr, -1, 0, -1, 0, "How often it does. The same pass of the song always rolls the same"},
  {"drop", "Drop", 'f', 0, -12, 0, "st", false, nullptr, -1, 0, -1, 0, "Lower every time"},
  {"fade", "Fade", 'f', 0, 0, 1, "%", false, nullptr, -1, 0, -1, 0, "Quieter every time"},
  {"dark", "Dark", 'f', 0, 0, 1, "%", false, nullptr, -1, 0, -1, 0, "Duller every time"},
  {"hear", "You Hear", 'e', 0, 0, 2, "", false, "Both|It, Over the Rest|Only It", -1, 0, -1, 0, "In place of the sound, on top of it, or nothing else"},
  {"mix", "Mix", 'f', 1, 0, 1, "%", false, nullptr, -1, 0, -1, 0, "How much of it you hear"},
  {"out", "Output", 'f', 0, -24, 12, "dB", false, nullptr, -1, 0, -1, 0, "Its level"}};
struct Spasm : Device {                      // show: which time it says it (0: it doesn't), how far through the piece, how far through the hold, level
  void nap() override {}                     // it keeps what it heard, as SHRAPNEL does. A knob you turn is heard from the next piece on
  Ramp rm, ro; Reel t; int64_t from = 0; double next = -1, e = 0; int was = -1; bool dull = false; double rt = 1; float amp = 1, dk = 1, last[2] = {0}, gap[2] = {0}, lp[2] = {0}, lv = 0, gz = 0;
  void init() override { t.init(); } void clear() override { t.clear(); next = -1; was = -1; last[0] = last[1] = gap[0] = gap[1] = 0; }
  // Where a piece begins, the beat says: so it stays in time when the tempo changes, and takes hold anew when a part comes round. Within a piece it counts frames, so that it is the same to the last bit every time
  void run(float *L, float *R, int n, const Moment &m) override {
    const double every = beatsOf((int)val[SZ_EVERY]), off = std::fmod(val[SZ_AT] * .25, every), len = std::min(every, val[SZ_LEN] * .25), spb = 1 / m.bpf, G = beatsOf((int)val[SZ_GRID]); const int hear = (int)val[SZ_HEAR]; const float ch = val[SZ_CHANCE]; rm.aim(val[SZ_MIX], n); ro.aim(lin(val[SZ_OUT]), n); float pk = 0; const float gk = 1.f / (.006f * sr); double u = 0; int j = -1;
    for (int i = 0; i < n; i++) {
      const double b = m.b + i * m.bpf - off; const int64_t k = (int64_t)std::floor(b / every + 1e-9); u = std::max(0., b - k * every); const bool anew = std::fabs(u - next) > 1e-6; next = u + m.bpf; if (anew || was < 1 || t.w - from < Reel::N - 64) t.put(L[i], R[i]); if (anew) from = t.w - (int64_t)std::min(std::floor(u * spb + .501), Reel::N / 2.);          // a piece that is said for longer than the reel lasts must not be written over
      j = !m.still && u < len - 1e-9 && (ch >= 1 || roll(91, (uint32_t)k + m.lap * 8191u, 1) < ch) ? (int)(u / G + 1e-9) : -1; const bool cut = j != was || (anew && j > 0); e = cut ? std::floor((u - j * G) * spb + .501) : e + 1; float y[2] = {L[i], R[i]};
      if (j > 0) { if (cut) { dull = val[SZ_DARK] > .004f; rt = std::exp2(val[SZ_DROP] * j / 12); amp = std::pow(1 - .6f * val[SZ_FADE], (float)j); dk = 1 - std::exp(-TAU * std::max(180.f, 17000 * std::exp2(-1.1f * j * val[SZ_DARK])) / sr); } for (int c = 0; c < 2; c++) { float v = t.read(c, from + e * rt) * amp; lp[c] = cut ? v : lp[c] + (v - lp[c]) * dk; if (dull) v = lp[c]; y[c] = hear == 1 ? y[c] + v : v; } }
      else if (hear == 2 && j < 0) y[0] = y[1] = 0; if (cut) { if (j > 0 || was > 0 || hear == 2) { gz = 1; for (int c = 0; c < 2; c++) gap[c] = last[c] - y[c]; } was = j; }          // what is missing to where the sound just was dies away in six milliseconds. The sound itself, going through, misses nothing
      const float mx = rm(), out = ro(), fi = gz * gz * (3 - 2 * gz); gz = std::max(0.f, gz - gk); float *x[2] = {L, R}; for (int c = 0; c < 2; c++) { y[c] += gap[c] * fi; last[c] = y[c]; x[c][i] = (x[c][i] + (y[c] - x[c][i]) * mx) * out; pk = std::max(pk, std::fabs(x[c][i])); }
    }
    lv = std::max(pk, lv * .985f); tell(0, (float)std::max(0, j)); tell(1, j < 0 ? 0 : (float)(u / G - j)); tell(2, j < 0 ? 0 : (float)(u / len)); tell(3, lv);
  }
};

// ================================================================ RIBCAGE: sixteen ribs, and the sound gets out between them
enum { RB_RATE, RB_WIDTH, RB_ATT, RB_REL, RB_DEPTH, RB_SWING, RB_SIDES, RB_OUT };
inline const Spec DS_RIBCAGE[] = {
  {"rate", "Step", 'e', R_16, R_4, R_32, "", false, CH_RATES, -1, 0, -1, 0, "How long each of the sixteen steps is"},
  {"width", "Width", 'f', .6f, .05f, 1, "%", false, nullptr, -1, 0, -1, 0, "How much of its step it stays open. All of it, and steps next to each other are one"},
  {"attack", "Attack", 'f', .002f, .001f, .08f, "s", true, nullptr, -1, 0, -1, 0, "How fast it opens"},
  {"release", "Release", 'f', .02f, .002f, .8f, "s", true, nullptr, -1, 0, -1, 0, "How slowly it shuts"},
  {"depth", "Depth", 'f', 1, 0, 1, "%", false, nullptr, -1, 0, -1, 0, "How far it shuts"},
  {"swing", "Swing", 'f', .5f, .5f, .75f, "%", false, nullptr, -1, 0, -1, 0, "Every other step comes late"},
  {"sides", "Sides", 'f', 0, 0, 1, "%", false, nullptr, -1, 0, -1, 0, "The steps take turns, left and right"},
  {"out", "Output", 'f', 0, -24, 12, "dB", false, nullptr, -1, 0, -1, 0, "Its level"}};
struct Ribcage : Device {                    // show: which step, how far open, which side, level
  Ramp rd, rs, ro; float v = -1, q = 0, lv = 0;
  void take(const Device &o) override { *this = static_cast<const Ribcage &>(o); } void clear() override { v = -1; }
  void run(float *L, float *R, int n, const Moment &m) override {
    const double two = 2 * beatsOf((int)val[RB_RATE]); const float sw = val[RB_SWING], wd = val[RB_WIDTH], up = 1 - std::exp(-2.2f / (val[RB_ATT] * sr)), dn = 1 - std::exp(-1.f / (val[RB_REL] * sr)), sk = 1.f / (.004f * sr); rd.aim(val[RB_DEPTH], n); rs.aim(val[RB_SIDES], n); ro.aim(lin(val[RB_OUT]), n); float pk = 0; int s = 0;
    for (int i = 0; i < n; i++) {
      const double p = (m.b + i * m.bpf) / two, f = std::floor(p + 1e-9), x = std::max(0., p - f); const bool odd = x >= sw - 1e-9; s = ((int)((int64_t)f & 7) * 2 + odd) & 15; const float u = odd ? (float)((x - sw) / (1 - sw)) : (float)(x / sw), to = wd > .995f || u < wd - 1e-6f ? step(s) / 15.f : 0.f; if (v < 0) { v = to; q = odd ? 1 : -1; } v += (to - v) * (to > v ? up : dn); q += clampv((odd ? 1.f : -1.f) - q, -sk, sk);
      const float g = (1 - rd() * (1 - v)) * ro(), a = rs() * q; L[i] *= g * std::min(1.f, 1 - a); R[i] *= g * std::min(1.f, 1 + a); pk = std::max(pk, std::max(std::fabs(L[i]), std::fabs(R[i])));
    }
    lv = std::max(pk, lv * .985f); tell(0, (float)s); tell(1, v); tell(2, q * val[RB_SIDES]); tell(3, lv);
  }
};

// ================================================================ SPIRE: a room that climbs. What comes back from its walls comes back higher
enum { SI_SIZE, SI_DECAY, SI_CLIMB, SI_STEP, SI_DAMP, SI_LOW, SI_PRE, SI_SWAY, SI_DUCK, SI_WIDTH, SI_MIX, SI_OUT };
inline const Spec DS_SPIRE[] = {
  {"size", "Size", 'f', .6f, 0, 1, "%", false, nullptr, -1, 0, -1, 0, "How far apart the walls are"},
  {"decay", "Decay", 'f', 4, .3f, 20, "s", true, nullptr, -1, 0, -1, 0, "How long it takes to die away"},
  {"climb", "Climb", 'f', .4f, 0, 1, "%", false, nullptr, -1, 0, -1, 0, "How much of what comes back comes back at another height. At 0 it is a reverb"},
  {"step", "Interval", 'e', 0, 0, 3, "", false, "Octave|Fifth|Octave and Fifth|Octave Down", -1, 0, -1, 0, "How far it climbs each time round"},
  {"damp", "Damp", 'f', 6500, 800, 16000, "Hz", true, nullptr, -1, 0, -1, 0, "The walls swallow what is over this"},
  {"low", "Low Cut", 'f', 180, 20, 1200, "Hz", true, nullptr, -1, 0, -1, 0, "What is under this stays out of the room"},
  {"pre", "Pre-Delay", 'f', .02f, 0, .25f, "s", false, nullptr, -1, 0, -1, 0, "How long it waits before it answers"},
  {"sway", "Sway", 'f', .3f, 0, 1, "%", false, nullptr, -1, 0, -1, 0, "The walls move a little, in time, so that nothing rings"},
  {"duck", "Duck", 'f', 0, 0, 1, "%", false, nullptr, -1, 0, -1, 0, "It keeps out of the way while you play"},
  {"width", "Width", 'f', 1, 0, 1, "%", false, nullptr, -1, 0, -1, 0, "From the middle to both sides"},
  {"mix", "Mix", 'f', .3f, 0, 1, "%", false, nullptr, -1, 0, -1, 0, "How much of it you hear"},
  {"out", "Output", 'f', 0, -24, 12, "dB", false, nullptr, -1, 0, -1, 0, "Its level"}};
struct Spire : Device {                      // show: level in, level of the room, how far the ducking holds it down (0 to 1), where the climbing is
  static constexpr int K = 8, N = 1 << 14; std::vector<float> b; DelayLine pre[2]; Biquad hp[2]; Follower env; Ramp rm, ro, rc, ru, rw, rg[K]; int w = 0; double ph[4] = {0, .27, .53, .81}, tempo = 0; float lp[K] = {0}, D[K] = {0}, fl = -1, li = 0, lv = 0, dk = 1, cz = 1, pa = 0, pb = 0, px = 1; int st = -1; bool begun = false;
  void take(const Device &o) override { *this = static_cast<const Spire &>(o); }
  void init() override { b.assign((size_t)(K * N), 0.f); for (auto &q : pre) q.init((int)(.26f * sr)); env.set(.004f, .22f, sr); quiet = 1 << 29; } static constexpr double P0[4] = {0, .27, .53, .81}; void clear() override { std::copy(P0, P0 + 4, ph); std::fill(b.begin(), b.end(), 0.f); for (auto &q : pre) q.clear(); for (auto &q : hp) q.clear(); for (float &q : lp) q = 0; env.v = 0; begun = false; dk = 1; }
  void run(float *L, float *R, int n, const Moment &m) override {
    static const float MS[K] = {29.7f, 37.1f, 41.1f, 43.7f, 53.3f, 59.9f, 67.7f, 73.1f}, WIN[4] = {2399, 2711, 3001, 3307}; static const int WHO[K] = {-1, 0, 1, -1, -1, 2, 3, -1}; const float sz = .45f + 1.55f * val[SI_SIZE], a = 1 - std::exp(-TAU * val[SI_DAMP] / sr), gm = std::pow(10.f, -3 * .0507f * sz / val[SI_DECAY]), nm = .62f * std::pow(1 - gm * gm, .38f); float to[K]; const int next = (int)val[SI_STEP]; if (st < 0 || (st != next && cz <= 0)) st = next;
    double inc[4], aim[4]; float dir[4]; bool far = false; for (int q = 0; q < 4; q++) { const double r = st == 0 ? 2 : st == 1 ? 1.4983 : st == 2 ? (q & 1 ? 1.4983 : 2) : .5; inc[q] = std::fabs(r - 1) / WIN[q]; dir[q] = r > 1 ? 1.f : 0.f; aim[q] = P0[q] + m.b / m.bps * sr * inc[q]; aim[q] -= std::floor(aim[q]); const double d = std::fabs(aim[q] - ph[q]); far |= std::min(d, 1 - d) > 1e-4; }
    far &= !m.still && m.bps == tempo; tempo = m.bps; if ((!begun && !m.still) || (far && cz <= 0)) { std::copy(aim, aim + 4, ph); far = false; }          // where what climbs is read is a matter of the beat like the rest, so the room is the same each time the song comes here. After a start or in a new part it is elsewhere: then it fades for a moment, goes there and comes back. While the tempo moves, or nothing plays, it goes on by itself
    const float cu = st == next && !far ? 1.f : 0.f, ck = 1.f / (.008f * sr), pw = 1 + val[SI_PRE] * sr; if (!begun) { pa = pw; px = 1; }
    for (int k = 0; k < K; k++) { to[k] = (MS[k] * .001f * sz + .00022f * val[SI_SWAY] * (float)std::sin(DTAU * std::fmod(m.b / (6 + 1.37 * k), 1.))) * sr; if (!begun) D[k] = to[k]; rg[k].aim(std::pow(10.f, -3 * MS[k] * .001f * sz / val[SI_DECAY]) * .35355339f, n); } begun = true; if (std::fabs(val[SI_LOW] - fl) > fl * 1e-4f) { fl = val[SI_LOW]; Biquad q; q.set(BQ_HP, fl, sr); coef(hp[0], q); coef(hp[1], q); }
    rm.aim(val[SI_MIX], n); ro.aim(lin(val[SI_OUT]), n); rc.aim(val[SI_CLIMB], n); ru.aim(val[SI_DUCK], n); rw.aim(val[SI_WIDTH], n); float pi = 0, po = 0;
    auto rd = [&](int k, float d) { const int i = (int)d; const float f = d - i, *q = &b[(size_t)(k * N)]; const float x = q[(w - i) & (N - 1)]; return x + (q[(w - i - 1) & (N - 1)] - x) * f; };
    for (int i = 0; i < n; i++) {
      if (px >= 1 && std::fabs(pw - pa) > .5f) { pb = pw; px = 0; } cz = cz < cu ? std::min(cu, cz + ck) : std::max(cu, cz - ck); const float dl = L[i], dr = R[i], cl = rc() * cz, ev = env.tick(std::max(std::fabs(dl), std::fabs(dr))); pre[0].push(dl); pre[1].push(dr); float xl = pre[0].at(pa - 1), xr = pre[1].at(pa - 1), y[K]; if (px < 1) { xl += (pre[0].at(pb - 1) - xl) * px; xr += (pre[1].at(pb - 1) - xr) * px; px += 1.f / (.03f * sr); if (px >= 1) pa = pb; } xl = hp[0].tick(xl); xr = hp[1].tick(xr);
      for (int k = 0; k < K; k++) { D[k] += clampv((to[k] - D[k]) * .0009f, -.35f, .35f); float v = rd(k, D[k]); if (const int q = WHO[k]; q >= 0) { ph[q] += inc[q]; if (ph[q] >= 1) ph[q] -= 1; if (cl > 0) { const float p1 = (float)ph[q], p2 = p1 < .5f ? p1 + .5f : p1 - .5f, z = 1 - std::fabs(2 * p1 - 1), g = z * z * (3 - 2 * z), W = WIN[q]; v += (rd(k, D[k] + W * (dir[q] > 0 ? 1 - p1 : p1)) * g + rd(k, D[k] + W * (dir[q] > 0 ? 1 - p2 : p2)) * (1 - g) - v) * cl; } } lp[k] += (v - lp[k]) * a; y[k] = lp[k]; }
      float wl = y[0] - y[2] + y[4] - y[6], wr = y[1] - y[3] + y[5] - y[7]; for (int k = 0; k < K; k++) y[k] *= rg[k](); for (int h = 1; h < K; h <<= 1) for (int k = 0; k < K; k += 2 * h) for (int q = k; q < k + h; q++) { const float s = y[q], t = y[q + h]; y[q] = s + t; y[q + h] = s - t; }          // every wall answers all of them, and the energy stays what it was
      w = (w + 1) & (N - 1); for (int k = 0; k < K; k++) b[(size_t)(k * N + w)] = y[k] + (k & 1 ? xr : xl) * (k & 2 ? -1.f : 1.f);
      dk += (1 / (1 + 9 * ru() * ev) - dk) * .004f; const float wi = rw(), mi = .5f * (wl + wr), g = nm * dk, mx = rm(), out = ro(); wl = (mi + (wl - mi) * wi) * g; wr = (mi + (wr - mi) * wi) * g; pi = std::max(pi, ev); po = std::max(po, std::max(std::fabs(wl), std::fabs(wr))); L[i] = (dl + (wl - dl) * mx) * out; R[i] = (dr + (wr - dr) * mx) * out;
    }
    li = std::max(pi, li * .985f); lv = std::max(po, lv * .985f); tell(0, li); tell(1, lv); tell(2, 1 - dk); tell(3, (float)ph[0]);
  }
};

// ================================================================ CHOIR: a vocoder. The track says the words, and voices in the key of the song sing them
#define CH_THROATS "Saws|Pulses|Breath|Another Track"
enum { CO_BANDS, CO_FROM, CO_CHORD, CO_NOTE, CO_OCT, CO_FORM, CO_SHARP, CO_ATT, CO_REL, CO_ESS, CO_KEY, CO_MIX, CO_OUT };
inline const Spec DS_CHOIR[] = {
  {"bands", "Bands", 'e', 2, 0, 3, "", false, "8|12|16|20", -1, 0, -1, 0, "Few are a robot, many are a choir"},
  {"from", "Voice", 'e', 0, 0, 3, "", false, CH_THROATS, -1, 0, -1, 0, "What sings: its own voices, or the sound of another track"},
  {"chord", "Chord", 'e', 3, 0, 6, "", false, CH_CHORDS, -1, 0, -1, 0, "How many voices, always in the key of the section"},
  {"note", "Note", 'i', 0, -7, 7, "deg", false, nullptr, -1, 0, -1, 0, "Up or down from the root, in steps of the scale"},
  {"oct", "Octave", 'i', 0, -2, 3, "oct", false, nullptr, -1, 0, -1, 0, "How high it sings"},
  {"form", "Throat", 'f', 0, -12, 12, "st", false, nullptr, -1, 0, -1, 0, "A longer throat or a shorter one: a giant to the left, a child to the right"},
  {"sharp", "Focus", 'f', .4f, 0, 1, "%", false, nullptr, -1, 0, -1, 0, "How narrow its bands are"},
  {"attack", "Attack", 'f', .004f, .001f, .06f, "s", true, nullptr, -1, 0, -1, 0, "How fast it opens its mouths"},
  {"release", "Release", 'f', .035f, .005f, .4f, "s", true, nullptr, -1, 0, -1, 0, "How slowly it shuts them. Long ones hang in the air"},
  {"ess", "Consonants", 'f', .35f, 0, 1, "%", false, nullptr, -1, 0, -1, 0, "How much of the hiss of the words comes through, so that they can be understood"},
  {"key", "Which Track", 'i', -1, -1, USERHEADS - 1, "track", false, nullptr, -1, 0, -1, 0, "The track that sings"},
  {"mix", "Mix", 'f', 1, 0, 1, "%", false, nullptr, -1, 0, -1, 0, "How much of it you hear"},
  {"out", "Output", 'f', 0, -24, 12, "dB", false, nullptr, -1, 0, -1, 0, "Its level"}};
struct Choir : Device {                      // show: ten mouths, how far each is open
  static constexpr int NB = 20; Biquad an[NB], vo[2][NB], es; Follower e[NB]; float ph[4][2] = {{.1f, .6f}, {.3f, .9f}, {.5f, .2f}, {.7f, .4f}}, fr[4] = {0}, am[4] = {0}, x1[2] = {0}, sh = -1, fo = 99, sq = -1, open[10] = {0}; int nb = 0, young = 0; Rng rng{99}; Ramp rm, ro, re; bool rest = false;
  void begin() { static constexpr float P0[8] = {.1f, .6f, .3f, .9f, .5f, .2f, .7f, .4f}; std::copy(P0, P0 + 8, &ph[0][0]); std::fill(fr, fr + 4, 0.f); std::fill(am, am + 4, 0.f); rng = Rng{99}; rest = false; }          // its voices begin where they began when it was new, so that the first word after a rest, and after each start of the song, sounds as it did the first time
  void take(const Device &o) override { *this = static_cast<const Choir &>(o); sq = -1; young = (int)(.036f * sr); for (auto &c : vo) for (auto &q : c) q.clear(); if (want[CO_BANDS] != o.want[CO_BANDS]) { for (auto &q : an) q.clear(); for (auto &q : e) q.v = 0; } }          // other bands begin with nothing in them. It has 40 ms before anybody hears it, and lets go quickly for as long, so that its own beginning isn't taken for a word
  void init() override { es.set(BQ_HP, 5200, sr); quiet = 1 << 29; } void clear() override { for (auto &q : an) q.clear(); for (auto &c : vo) for (auto &q : c) q.clear(); es.clear(); for (auto &q : e) q.v = 0; x1[0] = x1[1] = 0; std::fill(open, open + 10, 0.f); young = 0; begin(); }          // a new one is asleep until the first word (quiet), or its voices would have gone on by themselves for as long as a bounce takes to get ready
  int hears() const override { return want[CO_FROM] > 2.5f ? (int)want[CO_KEY] : -1; }
  void run(float *L, float *R, int n, const Moment &m) override {
    static const int B[4] = {8, 12, 16, 20}; const int bands = B[clampv((int)val[CO_BANDS], 0, 3)], from = (int)val[CO_FROM]; const Heard key = from == 3 ? m.track((int)val[CO_KEY]) : Heard(); if (m.still) rest = true; else if (rest) for (int i = 0; i < n && rest; i++) if (std::fabs(L[i]) >= 1e-6f || std::fabs(R[i]) >= 1e-6f) begin();
    if (bands != nb || std::fabs(val[CO_SHARP] - sq) > .002f || std::fabs(val[CO_FORM] - fo) > .01f) { nb = bands; sq = val[CO_SHARP]; fo = val[CO_FORM]; const double st = std::pow(8600. / 105, 1. / (nb - 1)), q = (.75 + 1.9 * sq) / (std::sqrt(st) - 1 / std::sqrt(st)); Biquad z; for (int j = 0; j < nb; j++) { const double f = 105 * std::pow(st, j); z.set(BQ_BP, f, sr, q); coef(an[j], z); z.set(BQ_BP, f * std::exp2(fo / 12), sr, q); coef(vo[0][j], z); coef(vo[1][j], z); } }
    for (int j = 0; j < nb; j++) e[j].set(val[CO_ATT], young > 0 ? .004f : val[CO_REL], sr); young = std::max(0, young - n); rm.aim(val[CO_MIX], n); ro.aim(lin(val[CO_OUT]), n); re.aim(val[CO_ESS], n); float to[4]; int voices = 0; for (int k = 0; k < 4; k++) { const int d = chordOf((int)val[CO_CHORD], k); to[k] = d < 0 ? 0.f : 1.f; voices += d >= 0; const float f = midiToHz(48.f + m.root + 12 * val[CO_OCT] + degToSemis(m.scale, (int)val[CO_NOTE] + std::max(0, d))) / sr; if (fr[k] <= 0) fr[k] = f; if (d >= 0) fr[k] += (f - fr[k]) * .08f; }
    const float each = from == 2 ? 0 : 2.6f / std::sqrt((float)std::max(1, voices)), Q = std::sqrt((float)nb / 16) * (.8f + .9f * sq); auto saw = [](float p, float d) { const float t = 1 / d; float s = 2 * p - 1; if (p < d) { const float u = p * t; s -= u + u - u * u - 1; } else if (p > 1 - d) { const float u = (p - 1) * t; s -= u * u + u + u + 1; } return s; };
    for (int i = 0; i < n; i++) {
      const float mo = .5f * (L[i] + R[i]); float c[2] = {0, 0}; if (key) { c[0] = key.l[i] * 2.2f; c[1] = key.r[i] * 2.2f; } else if (from == 2) { c[0] = rng.bi() * 1.1f; c[1] = rng.bi() * 1.1f; }
      else if (from < 2) for (int k = 0; k < 4; k++) { am[k] += (to[k] - am[k]) * .002f; if (am[k] < 1e-4f) continue; for (int s = 0; s < 2; s++) { const float d = fr[k] * (s ? 1.0037f : .9971f); float &p = ph[k][s]; p += d; if (p >= 1) p -= 1; float v = saw(p, d); if (from == 1) { const float w = p + .31f; v -= saw(w >= 1 ? w - 1 : w, d); } c[s] += v * am[k] * each; } }
      for (int s = 0; s < 2; s++) { const float v = c[s]; if (!key) c[s] = v - .86f * x1[s]; x1[s] = v; } float o[2] = {0, 0}; for (int j = 0; j < nb; j++) { const float g = std::max(0.f, e[j].tick(std::fabs(an[j].tick(mo))) - 1e-4f); o[0] += vo[0][j].tick(c[0]) * g; o[1] += vo[1][j].tick(c[1]) * g; }
      const float h = es.tick(mo) * re(), mx = rm(), out = ro(); L[i] = (L[i] + (1.5f * soften((o[0] * 9 * Q + h) / 1.5f) - L[i]) * mx) * out; R[i] = (R[i] + (1.5f * soften((o[1] * 9 * Q + h) / 1.5f) - R[i]) * mx) * out;
    }
    for (int j = 0; j < 10; j++) { float v = 0; for (int k = j * nb / 10; k < std::max(j * nb / 10 + 1, (j + 1) * nb / 10); k++) v = std::max(v, e[k].v); open[j] = std::max(v, open[j] * .97f); tell(j, clampv(open[j] * 7, 0.f, 1.f)); }
  }
};

// ================================================================ TRIPTYCH: a compressor in three panels
enum { TP_LO, TP_HI, TP_T1, TP_T2, TP_T3, TP_R1, TP_R2, TP_R3, TP_G1, TP_G2, TP_G3, TP_ATT, TP_REL, TP_ALONE, TP_MIX, TP_OUT, TP_SOURCE, TP_KEY };
inline const Spec DS_TRIPTYCH[] = {
  {"lo", "Low Split", 'f', 140, 40, 900, "Hz", true, nullptr, -1, 0, -1, 0, "Where the left panel ends"},
  {"hi", "High Split", 'f', 3000, 900, 12000, "Hz", true, nullptr, -1, 0, -1, 0, "Where the right panel begins"},
  {"t1", "Low Threshold", 'f', -22, -60, 0, "dB", false, nullptr, -1, 0, -1, 0, "Above this, the low band is pressed"},
  {"t2", "Mid Threshold", 'f', -24, -60, 0, "dB", false, nullptr, -1, 0, -1, 0, "Above this, the middle is pressed"},
  {"t3", "High Threshold", 'f', -28, -60, 0, "dB", false, nullptr, -1, 0, -1, 0, "Above this, the high band is pressed"},
  {"r1", "Low Ratio", 'f', 3, 1, 20, "x", true, nullptr, -1, 0, -1, 0, "How hard the low band is pressed"},
  {"r2", "Mid Ratio", 'f', 2.5f, 1, 20, "x", true, nullptr, -1, 0, -1, 0, "How hard the middle is pressed"},
  {"r3", "High Ratio", 'f', 2.5f, 1, 20, "x", true, nullptr, -1, 0, -1, 0, "How hard the high band is pressed"},
  {"g1", "Low", 'f', 3, -24, 18, "dB", false, nullptr, -1, 0, -1, 0, "The low band's level afterwards"},
  {"g2", "Mid", 'f', 2, -24, 18, "dB", false, nullptr, -1, 0, -1, 0, "The middle's level afterwards"},
  {"g3", "High", 'f', 2, -24, 18, "dB", false, nullptr, -1, 0, -1, 0, "The high band's level afterwards"},
  {"attack", "Attack", 'f', .012f, .0003f, .12f, "s", true, nullptr, -1, 0, -1, 0, "How fast it presses. The high band is twice as fast, the low one half"},
  {"release", "Release", 'f', .11f, .01f, 1.5f, "s", true, nullptr, -1, 0, -1, 0, "How fast it lets go"},
  {"alone", "Alone", 'e', 0, 0, 3, "", false, "All Three|Low|Mid|High", -1, 0, -1, 0, "Only one of the panels, to hear what you do to it"},
  {"mix", "Mix", 'f', 1, 0, 1, "%", false, nullptr, -1, 0, -1, 0, "How much of it you hear"},
  {"out", "Output", 'f', 0, -24, 12, "dB", false, nullptr, -1, 0, -1, 0, "Its level"},
  {"source", "Listens To", 'e', 0, 0, 2, "", false, "This Track|The Kick|A Track", -1, 0, -1, 0, "What presses it: its own sound, the kick of the song, or another track, band by band. With a ratio of 1 a band stays as it is"},
  {"key", "Which Track", 'i', -1, -1, USERHEADS - 1, "track", false, nullptr, -1, 0, -1, 0, "The track that pushes it down"}};
struct Triptych : Device {                   // show: each band's level in dB, how far each is pressed in dB, level out
  Ramp rm, ro, rg[3]; Split a[2], b[2]; Turn t[2]; Comp c[3]; float pk[3] = {0}, lv = 0; Split ka[2], kb[2]; float gk[3] = {0}; int hears() const override { return want[TP_SOURCE] > 1.5f ? (int)want[TP_KEY] : -1; }
  void take(const Device &o) override { *this = static_cast<const Triptych &>(o); } void clear() override { for (int k = 0; k < 2; k++) { a[k].clear(); b[k].clear(); t[k].clear(); ka[k].clear(); kb[k].clear(); } for (auto &q : c) q.g.v = 0; for (float &q : gk) q = 0; }
  void run(float *L, float *R, int n, const Moment &m) override {
    const Heard key = val[TP_SOURCE] > 1.5f ? m.track((int)val[TP_KEY]) : Heard(); const bool kick = val[TP_SOURCE] > .5f && val[TP_SOURCE] < 1.5f && m.duck; float am[3]; for (int j = 0; j < 3; j++) am[j] = kick ? -val[TP_T1 + j] * (1 - 1 / val[TP_R1 + j]) : 0;
    static const float FAST[3] = {2, 1, .5f}; const float s1 = std::min(val[TP_LO], val[TP_HI] * .8f), s2 = val[TP_HI]; const int al = (int)val[TP_ALONE]; for (int k = 0; k < 2; k++) { a[k].set(s1, sr); b[k].set(s2, sr); t[k].set(s2, sr); ka[k].set(s1, sr); kb[k].set(s2, sr); } for (int j = 0; j < 3; j++) { c[j].set(val[TP_T1 + j], val[TP_R1 + j], val[TP_ATT] * FAST[j], val[TP_REL] * (j ? 1.f : 1.5f), 6, 0, sr); rg[j].aim(al && al != j + 1 ? 0 : lin(val[TP_G1 + j]), n); } rm.aim(val[TP_MIX], n); ro.aim(lin(val[TP_OUT]), n); float gr[3] = {0}, p3[3] = {0}, po = 0;
    for (int i = 0; i < n; i++) {
      float l[3], r[3], q; a[0].tick(L[i], l[0], q); l[0] = t[0].tick(l[0]); b[0].tick(q, l[1], l[2]); a[1].tick(R[i], r[0], q); r[0] = t[1].tick(r[0]); b[1].tick(q, r[1], r[2]); float yl = 0, yr = 0; const float dl = l[0] + l[1] + l[2], dr = r[0] + r[1] + r[2];          // the dry sound goes through the same splits, so that the two of them mix without a hole
      float x[3] = {0, 0, 0}; if (key) { float w[3], z[3], u; ka[0].tick(key.l[i], w[0], u); kb[0].tick(u, w[1], w[2]); ka[1].tick(key.r[i], z[0], u); kb[1].tick(u, z[1], z[2]); for (int j = 0; j < 3; j++) x[j] = std::max(std::fabs(w[j]), std::fabs(z[j])); }          // the other track in the same three bands
      for (int j = 0; j < 3; j++) { const float p = std::max(std::fabs(l[j]), std::fabs(r[j])); float g; if (kick) { gk[j] += (am[j] * m.duck[i] - gk[j]) * .02f; c[j].gr = gk[j]; g = lin(-gk[j]) * rg[j](); } else g = c[j].tick(key ? x[j] : p) * rg[j](); gr[j] = std::max(gr[j], c[j].gr); p3[j] = std::max(p3[j], p); yl += l[j] * g; yr += r[j] * g; }
      const float mx = rm(), out = ro(); L[i] = (dl + (yl - dl) * mx) * out; R[i] = (dr + (yr - dr) * mx) * out; po = std::max(po, std::max(std::fabs(L[i]), std::fabs(R[i])));
    }
    for (int j = 0; j < 3; j++) { pk[j] = std::max(p3[j], pk[j] * .985f); tell(j, lin2db(pk[j] + 1e-6f)); tell(3 + j, gr[j]); } lv = std::max(po, lv * .985f); tell(6, lv);
  }
};

// ================================================================ CATACOMB: rooms of our own, by convolution
#define CH_CAVES "Crypt|Well|Tank|Spring|Throat|Backwards|Shut Door|Hall"
// What the walls of each answer to a single click, worked out by arithmetic. big: 0 to 1
inline void caveIr(int kind, float big, float sr, std::vector<float> &l, std::vector<float> &r) {
  Rng g(31 + (uint32_t)kind * 7); std::vector<float> *o[2] = {&l, &r}; auto room = [&](int rm, float dec, float sz, float damp, float lo, float hi) { IrSpec s; s.room = rm; s.decay = dec; s.size = sz; s.damping = damp; s.lowcut = lo; s.highcut = hi; s.predelay = 0; reverbIr(sr, s, l, r); };
  auto ring = [&](double f, double t60, float a, float pan) { const double w = DTAU * f / sr, k = 2 * std::cos(w), d = std::exp(-6.9 / (t60 * sr)); const float gl = a * (1 - std::max(0.f, pan)), gr = a * (1 + std::min(0.f, pan)); double y1 = -std::sin(w) / d, y2 = -std::sin(2 * w) / (d * d); for (size_t i = 0; i < l.size(); i++) { const double y = k * d * y1 - d * d * y2; y2 = y1; y1 = y; l[i] += (float)y * gl; r[i] += (float)y * gr; } };          // one note of a wall
  switch (kind) {
    case 0: room(4, .9f + 2.2f * big, .5f + .5f * big, .8f, 45, 3400); break;
    case 1: room(3, .5f + 1.1f * big, .3f, .6f, 60, 5200); for (int k = 0; k < 14; k++) ring((2 * k + 1) * 86. / (1 + 1.6 * big), (1.9 + big) / (1 + .22 * k), .030f, (k & 1 ? .6f : -.6f)); break;          // a pipe that is shut at one end sings the odd ones
    case 2: room(1, .4f + .6f * big, .4f, .2f, 120, 12000); for (int k = 0; k < 90; k++) ring(110 * std::pow(62., (k + .8 * g.uni()) / 90) / (1 + .7 * big), (.5 + 2.2 * big) * (.35 + .9 * g.uni()), .011f, g.bi()); break;
    case 3: { const size_t n = (size_t)((1.1f + 1.4f * big) * sr); l.assign(n, 0.f); r.assign(n, 0.f); for (int c = 0; c < 2; c++) for (int s = 0; s < 2; s++) { const double gap = (.031 + .017 * big + .0045 * s + .0021 * c) * sr; float a = .8f; for (int k = 0; k < 40; k++, a *= .80f) { const size_t at = (size_t)(gap * (k + .5)); double p = 0; const double len = (.010 + .0062 * k) * sr; for (size_t i = 0; i < (size_t)len && at + i < n; i++) { const double u = i / len; p += (4300 * std::pow(1 - u, 1.7) + 90) / sr; (*o[c])[at + i] += a * (float)(std::sin(DTAU * p) * std::sin(PI * u) / std::sqrt(1 + k * .6)); } } } break; }          // each trip along the coil smears the highs further from the lows
    case 4: room(0, .35f + .5f * big, .3f, .5f, 90, 7000); { const double F[4] = {310, 820, 1480, 2650}; for (int k = 0; k < 4; k++) for (int z = 0; z < 5; z++) ring(F[k] * (1 + .021 * (z - 2)) / (1 + .5 * big), .16 + .3 * big, .030f, .3f * (z - 2)); } break;
    case 5: { room(2, 2.4f, .7f, .35f, 140, 9000); const size_t n = std::min(l.size(), (size_t)((.35f + 1.3f * big) * sr)); for (auto *q : o) { q->resize(n); std::reverse(q->begin(), q->end()); for (size_t i = 0; i < n; i++) (*q)[i] *= std::min(1.f, (n - i) / (.004f * sr)); } break; }
    case 6: { room(1, 3.2f, .8f, .1f, 110, 11000); const size_t n = std::min(l.size(), (size_t)((.09f + .5f * big) * sr)); for (auto *q : o) { q->resize(n); for (size_t i = 0; i < n; i++) (*q)[i] *= std::exp(1.6f * i / n) * std::min(1.f, (n - i) / (.012f * sr)); } break; }
    default: room(2, 1.2f + 2.4f * big, .5f + .5f * big, .45f, 110, 9500);
  }
  const size_t most = (size_t)(3.4f * sr); for (auto *q : o) if (q->size() > most) { q->resize(most); for (size_t i = 0; i < 4800; i++) (*q)[most - 1 - i] *= i / 4800.f; } double e = 0; for (auto *q : o) for (float v : *q) e += v * v; const float k = (float)std::sqrt(.65 / std::max(1e-9, e)); for (auto *q : o) for (float &v : *q) v *= k;          // all of them equally loud
}
enum { CY_ROOM, CY_BIG, CY_LOW, CY_HIGH, CY_DUCK, CY_WIDTH, CY_MIX, CY_OUT };
inline const Spec DS_CATACOMB[] = {
  {"room", "Room", 'e', 0, 0, 7, "", false, CH_CAVES, -1, 0, -1, 0, "Where it sounds. None of these places exist"},
  {"big", "Size", 'i', 5, 1, 10, "", false, nullptr, -1, 0, -1, 0, "How big it is"},
  {"low", "Low Cut", 'f', 90, 20, 1500, "Hz", true, nullptr, -1, 0, -1, 0, "What is under this stays outside"},
  {"high", "High Cut", 'f', 12000, 500, 18000, "Hz", true, nullptr, -1, 0, -1, 0, "What is over this stays outside"},
  {"duck", "Duck", 'f', 0, 0, 1, "%", false, nullptr, -1, 0, -1, 0, "It keeps out of the way while you play"},
  {"width", "Width", 'f', 1, 0, 1, "%", false, nullptr, -1, 0, -1, 0, "From the middle to both sides"},
  {"mix", "Mix", 'f', .3f, 0, 1, "%", false, nullptr, -1, 0, -1, 0, "How much of it you hear"},
  {"out", "Output", 'f', 0, -24, 12, "dB", false, nullptr, -1, 0, -1, 0, "Its level"}};
struct Catacomb : Device {                      // show: level in, level of the room, how far the ducking holds it down (0 to 1)
  Convolver cv; Biquad hp, lp; Follower env; Ramp rm, ro, ru, rw; float fl = -1, fh = -1, dk = 1, li = 0, lv = 0; bool there = false;
  void init() override { cv.init(sr, 3.5f); env.set(.004f, .22f, sr); there = true; } void clear() override { cv.clear(); hp.clear(); lp.clear(); env.v = 0; dk = 1; }
  void ready() override { if (!there) return; std::vector<float> l, r; caveIr((int)want[CY_ROOM], (want[CY_BIG] - 1) / 9, sr, l, r); delete cv.cur; cv.cur = new ConvKernel(l, r); }          // nobody hears it yet, so it can be put in at once
  void take(const Device &o) override { const Catacomb &q = static_cast<const Catacomb &>(o); cv.like(q.cv); hp = q.hp; lp = q.lp; env = q.env; rm = q.rm; ro = q.ro; ru = q.ru; rw = q.rw; fl = q.fl; fh = q.fh; dk = q.dk; li = q.li; lv = q.lv; }          // another room, the same sound still in it
  void run(float *L, float *R, int n, const Moment &) override {
    if (std::fabs(val[CY_LOW] - fl) > fl * 1e-4f) { fl = val[CY_LOW]; Biquad q; q.set(BQ_HP, fl, sr); coef(hp, q); } if (std::fabs(val[CY_HIGH] - fh) > fh * 1e-4f) { fh = val[CY_HIGH]; Biquad q; q.set(BQ_LP, fh, sr); coef(lp, q); } rm.aim(val[CY_MIX], n); ro.aim(lin(val[CY_OUT]), n); ru.aim(val[CY_DUCK], n); rw.aim(val[CY_WIDTH], n); float pi = 0, po = 0;
    for (int i = 0; i < n; i++) { const float ev = env.tick(std::max(std::fabs(L[i]), std::fabs(R[i]))); float a, b; cv.tick(lp.tick(hp.tick(.5f * (L[i] + R[i]))), a, b); dk += (1 / (1 + 9 * ru() * ev) - dk) * .004f; const float mi = .5f * (a + b), w = rw(), mx = rm(), out = ro(); a = (mi + (a - mi) * w) * dk; b = (mi + (b - mi) * w) * dk; pi = std::max(pi, ev); po = std::max(po, std::max(std::fabs(a), std::fabs(b))); L[i] = (L[i] + (a - L[i]) * mx) * out; R[i] = (R[i] + (b - R[i]) * mx) * out; }
    li = std::max(pi, li * .985f); lv = std::max(po, lv * .985f); tell(0, li); tell(1, lv); tell(2, 1 - dk);
  }
};

}  // namespace ch
