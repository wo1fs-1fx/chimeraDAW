// BRONTES: HAMMER with a kit of calculated drums on it. engine/brontes.h is the drum voice, eight pads by themselves; here they stand beside HAMMER's own drums and the samples on its pads, and each lane plays the one it has.
// Without a kit not a line of HAMMER is another one: every call goes straight to it, and an old song keeps its bits
#pragma once
#include "heads.h"
#include "brontes.h"
namespace ch {
struct LeviDrums : Thing, levi::Drums { uint32_t die = 0; };          // die: as in a LeviDeep
struct Brontes : Hammer {
  levi::Hearth hearth; uint32_t die = 0; bool kit = false, rings = false; float ql[LANES], qr[LANES], crushL = 0, crushR = 0; int crushI = 0; levi::Drive tube;          // rings: something of a kit still sounds, though it may be off again. ql, qr: how loud each lane is on both sides
  Brontes() { for (int i = 0; i < LANES; i++) ql[i] = qr[i] = 1; }
  ~Brontes() override { delete static_cast<LeviDrums *>(hearth.leave()); }
  void init() override { Hammer::init(); hearth.init(sr); }
  Thing *wear(Thing *n) override { kit = n; if (n) die = static_cast<LeviDrums *>(n)->die; return static_cast<LeviDrums *>(hearth.wear(static_cast<LeviDrums *>(n))); }
  bool ours(int l) const { return kit && hearth.has(l); }
  double lasts(const Ev &e) const override { const double b = Hammer::lasts(e); return ours(e.lane & 7) ? std::max(b, hearth.lasts(e.lane & 7) * bps) : b; }
  void halt() override { Hammer::halt(); for (int l = 0; l < LANES; l++) hearth.choke(l); }
  void kill(int m) override { Hammer::kill(m); hearth.choke(m & 7); }
  void note(const Ev &e, const Timeline &t) override {
    const int l = e.lane & 7; if (!kit) return Hammer::note(e, t);
    if (!pads.muted(l) && e.late <= 0) { if (l == 3) hearth.choke(4); if (const int g = group(l)) for (int j = 0; j < LANES; j++) if (j != l && group(j) == g) hearth.choke(j); }          // the closed hat shuts the open one, and pads of a group cut each other off
    if (!hearth.has(l)) return Hammer::note(e, t);
    if (pads.muted(l)) return; pads.hit(l, e, (float)(degToSemis(t.scale, e.deg) + e.up), 0, 1, false, t.bps, e.late, e.live ? 0.f : std::max(0.f, .8f - e.vel) * .45f); if (!pads.own(l)) return;          // a sample on this pad plays instead of the drum, or with it, as on HAMMER
    const int c = std::min(e.frame / CHUNK, t.chunks - 1); levi::Stroke s; s.lane = l; s.vel = e.vel; s.up = (float)(degToSemis(t.scale, e.deg) + e.up); s.late = e.late / t.bps; s.seed = levi::mix32((uint32_t)std::llround((e.beat - t.org[c]) * 960) + 131u * (uint32_t)l + 7919u * (die ? die : (uint32_t)slot)); hearth.hit(s); rings = true;
  }
  float off(int i) const { return nrm[i] - normOf(spec[i], spec[i].def); }          // how far a knob stands from its usual place
  void render(float *l, float *r, float *a, int n, const Timeline &t, int c) override {
    Hammer::render(l, r, a, n, t, c); if (!kit && !rings) return; mix(l, r, a, n);
  }
  __attribute__((noinline)) void mix(float *l, float *r, float *a, int n) {
    using namespace levi; const float kt = off(D_KTUNE), kp = off(D_KPUNCH), kd = off(D_KDECAY), st = off(D_STUNE), sn = off(D_SSNAP), sd = off(D_SDECAY), ht = off(D_HTONE), hd = off(D_HDECAY);
    hearth.lean(0, PD_TUNE, kt); hearth.lean(0, PD_KNOCK, kp); hearth.lean(0, PD_DECAY, kd); hearth.lean(1, PD_TUNE, st); hearth.lean(1, PD_NOISE, sn); hearth.lean(1, PD_TAIL, sd); for (int j = 3; j < 6; j++) { hearth.lean(j, PD_COLOR, ht); hearth.lean(j, PD_TAIL, hd); }          // HAMMER's nine knobs go on working: they push the values of the kit
    levi::Lanes o; const uint8_t s = hearth.run(o, n); rings = s != 0; const float hats = db2lin(val[D_HLEVEL] - spec[D_HLEVEL].def), room = val[D_ROOM], gk = 1 - std::exp(-1.f / (.004f * sr)); float x[CHUNK] = {0}, y[CHUNK] = {0};
    static const float SEND[LANES] = {0, .4f, .7f, 0, 0, 0, .35f, .3f};
    for (int j = 0; j < LANES; j++) { const float p = pads.pan(j), z = pads.muted(j) ? 0 : pads.gain(j) * (j >= 3 && j < 6 ? hats : 1.f); float tl = z, tr = z; if (p != 0) { const float an = (p + 1) * .25f * PI; tl = z * std::cos(an) * 1.41421356f; tr = z * std::sin(an) * 1.41421356f; }
      if (!(s >> j & 1)) { ql[j] = tl; qr[j] = tr; continue; } const float to = SEND[j] * room * (j == 1 ? 1.f : .5f);
      for (int i = 0; i < n; i++) { ql[j] += (tl - ql[j]) * gk; qr[j] += (tr - qr[j]) * gk; const float u = o.l[j][i] * ql[j], w = o.r[j][i] * qr[j]; x[i] += u; y[i] += w; a[i] += (u + w) * to; } }
    const float d = val[D_DRIVE], cr = val[D_CRUSH]; tube.run(D_SOFT, x, y, n, 20 * std::log10(1 + 1.2f * d + 5 * d * d), 1, sr);          // a wire at 0, where HAMMER's own tube already bends
    if (cr > .002f) { const int hold = 1 + (int)(cr * cr * 22); const float q = std::exp2(14.f - 11.f * cr), m = std::min(1.f, cr * 2); for (int i = 0; i < n; i++) { if (--crushI <= 0) { crushI = hold; crushL = std::round(x[i] * q) / q; crushR = std::round(y[i] * q) / q; } x[i] += (crushL - x[i]) * m; y[i] += (crushR - y[i]) * m; } }
    for (int i = 0; i < n; i++) { l[i] += x[i]; r[i] += y[i]; }
    float age[PADS], level[PADS]; hearth.tell(age, level); for (int j = 0; j < LANES; j++) if (s >> j & 1 && age[j] >= 0) aux[j] = std::max(aux[j], level[j]);
  }
  void like(const Head &q) override { Hammer::like(q); const Brontes &o = (const Brontes &)q; hearth.like(o.hearth); rings = o.rings; std::memcpy(ql, o.ql, sizeof ql); std::memcpy(qr, o.qr, sizeof qr); crushL = o.crushL; crushR = o.crushR; crushI = o.crushI; tube = o.tube; }
};
}  // namespace ch
