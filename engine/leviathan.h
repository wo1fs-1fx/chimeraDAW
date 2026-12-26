// LEVIATHAN: a synth of waves that travel. The voice stands in levi.h and knows nothing of the app. Here is the thin head round it: the song's clock, its notes and its 34 knobs go in, sound comes out.
// Everything else that makes one of its sounds (which waves, which filters, what moves what) is one line of text on the main thread and one `Deep` here. It comes by C_DEEP and goes back into the trash when no voice reads it any more
#pragma once
#include "heads.h"
#include "levi.h"
namespace ch {
struct LeviDeep : Thing, levi::Deep { uint32_t die = 0; };      // what the main thread makes and throws away. A Deep by itself has no virtual destructor, so it is always handed back as what it was made. die: whose dice its notes have (host/deep.h: dieOf). 0: those of the number of its track
// The knobs of the track out of the one list: the six every track has, then the 34
inline const std::array<Spec, 6 + levi::KNOBS> &leviSpec() {
  static const auto a = [] { using namespace levi; std::array<Spec, 6 + KNOBS> s; const Spec c[] = {CH_COMMON(COMMON[0], COMMON[1], COMMON[2], COMMON[3], COMMON[4])}; for (int i = 0; i < 6; i++) s[(size_t)i] = c[i];
    for (int i = 6; i < 6 + KNOBS; i++) { const Value &v = levi::val(i); s[(size_t)i] = {v.key, v.label, v.kind, v.def, v.lo, v.hi, v.kind == 'e' ? "" : v.unit, v.law == levi::LOG, v.kind != 'e' ? nullptr : i == RATE ? LENGTHS : v.unit, v.m1, v.a1, v.m2, v.a2, v.tip}; } return s; }();
  return a; }
struct Leviathan : Head {
  levi::Levi v; float knob[MAXPAR] = {0}; uint64_t touched = 0; uint32_t die = 0; bool snap = false; levi::Told told[2]; std::atomic<int> toldAt{0};          // touched: knobs a hand has turned since the sound was sent. told: what the page shows, written into the one nobody reads
  static levi::Clock clock(const Timeline &t, int c, double b0, double b1) { return {b0, b1, t.org[c], t.bps, t.root}; }
  ~Leviathan() override { while (levi::Deep *d = v.leave()) delete static_cast<LeviDeep *>(d); }
  void init() override { v.init(sr); }
  Thing *wear(Thing *n) override { touched = 0; if (n) die = static_cast<LeviDeep *>(n)->die; return static_cast<LeviDeep *>(v.wear(static_cast<LeviDeep *>(n))); }
  Thing *retired() override { return static_cast<LeviDeep *>(v.retired()); }
  bool single() const override { return val[levi::ONE] > .5f; }
  void note(const Ev &e, const Timeline &t) override {
    const int c = std::min(e.frame / CHUNK, t.chunks - 1); const double b = t.beatAt(e.frame); levi::Note n; n.key = (float)key(e, t, (int)val[levi::OCTAVE]); n.vel = e.vel; n.nb = e.beat - e.late; n.late = e.late / t.bps; n.beats = e.gate; n.rate = e.live ? -1 : (e.flags >> 2 & 15) - 1; n.slide = e.flags & SF_SLIDE;
    n.seed = levi::mix32((uint32_t)std::llround((n.nb - t.org[c]) * 960) + 131u * (uint32_t)std::lround(n.key) + 7919u * (die ? die : (uint32_t)slot)); v.note(n, clock(t, c, b, b)); }          // its dice hang on its place in the section, so it is the same note every time round, and in a bounce
  void silence() override { v.silence(); } void halt() override { v.halt(); } void release(int m) override { v.release(m); }
  void run(const Timeline &t) override {     // Head::run() with two things more: what a whole sound brings along stands at once, and the page is told at the end
    if (const levi::Deep *d = v.turn()) { for (int i = 6; i < np; i++) if (!(touched >> i & 1)) base[i] = want[i] = levi::real(i, d->v[i]); snap = true; }
    int e = 0; std::fill(L.begin(), L.begin() + t.frames, 0.f); std::fill(R.begin(), R.begin() + t.frames, 0.f); std::fill(A.begin(), A.begin() + t.frames, 0.f);
    for (int c = 0; c < t.chunks; c++) { int f = c * CHUNK; const int end = std::min(f + CHUNK, t.frames); settle(t, c); if (snap) for (int i = 6; i < np; i++) { nrm[i] = clampv(tgt[i], 0.f, 1.f); val[i] = denormOf(spec[i], nrm[i]); } snap = false; for (int i = 6; i < np; i++) knob[i] = spec[i].kind == 'f' ? nrm[i] : val[i];
      while (f < end) { while (e < nev && ev[e].frame <= f) { take(ev[e], t); e++; } const int to = e < nev && ev[e].frame < end ? ev[e].frame : end; if (v.sounds()) v.run(&L[(size_t)f], &R[(size_t)f], to - f, f % CHUNK, knob, clock(t, c, t.beatAt(f), to < end ? t.beatAt(to) : t.b[c + 1])); f = to; } }
    const int k = 1 - toldAt.load(std::memory_order_relaxed); levi::Told &o = told[k]; v.tell(o); toldAt.store(k, std::memory_order_release);
    aux[0] = o.cut; aux[1] = o.open; aux[2] = o.posa; aux[3] = (float)o.rate; aux[4] = o.turn[0]; aux[5] = o.cut2; aux[6] = o.posb; aux[7] = (float)__builtin_popcount(o.on); }          // the same eight numbers BEHEMOTH has for its picture
  using Head::take;
  void turned(int i) override { if (i >= 0 && i < 64) touched |= 1ull << i; }
  void like(const Head &o) override { v.like(((const Leviathan &)o).v); }
};
}  // namespace ch
