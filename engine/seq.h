// Patterns. Every head has eight letters (A-H); a letter is up to eight lanes of up to 128 sixteenths, each lane with its
// own length, so lanes can drift against each other and line up again.
//
// The step model (velocity, chance, ratchet, nudge, swing, per-lane length and turn), the Euclidean spread and the chance
// roll are ported from the Pattern station in Sentinel's public workspace:
//   https://github.com/ood-labs/sentinel-workspace-public  projects/interaction_lab/modules/Pattern/pt.hlsli
//   MIT License, Copyright (c) 2026 OOD Labs (Spencer Sterling). Full text in licenses/SENTINEL-WORKSPACE-MIT.txt
// Chimera adds scale degrees, note lengths, slides and letters, and works out hits for any stretch of beats on demand.
#pragma once
#include "core.h"

namespace ch {

enum StepFlag : uint8_t { SF_SLIDE = 1, SF_ACCENT = 2, SF_SHARP = 64, SF_FLAT = 128 };                // bits 2 to 5: a wobble rate of the note's own, 1 to 15, for the instruments that wobble. 0: the knob's. Sharp, flat: a semitone beside its step of the scale
inline int beside(uint8_t flags) { return (flags >> 6 & 1) - (flags >> 7 & 1); }
struct Step {                                // 8 bytes, so one edit fits in one command
  uint8_t on = 0, rat = 1, vel = 100, chance = 100;                          // ratchet 1-4, velocity and chance 0-100
  int8_t nudge = 0, deg = 0;                 // nudge -75..75 % of a step; scale degree (0 = root, 7 = an octave up)
  uint8_t gate = 4, flags = 0;               // length in quarter steps
};
static_assert(sizeof(Step) == 8, "a step is one command word");
struct Lane { uint8_t len = 16, turn = 0, mute = 0, hits = 0; Step s[STEPS]; };
struct Letter { Lane lane[LANES]; };

struct Ev {                                  // one note (or drum hit), placed on an exact frame
  int frame; uint8_t lane, flags; int8_t deg; uint8_t live;
  float vel, gate;                           // gate in beats
  double beat; int midi;                     // midi >= 0: an exact key (played live), not a degree
  float late;                                // the song jumped into the middle of it: beats it should already have sounded
  int8_t up = 0;                             // semitones its region is moved by (lays.h)
};

// k hits spread evenly over n steps (a rotation of Bjorklund's Euclidean rhythm)
inline bool euclid(uint32_t i, uint32_t k, uint32_t n) { return n > 0 && ((i * k) % n) < k; }
inline uint32_t laneStep(const Lane &l, uint32_t k) { uint32_t n = clampv<uint32_t>(l.len, 1, STEPS); return (k % n + n - l.turn % n) % n; }
// an integer hash for the chance roll: the same step of the same pass always rolls the same
inline float roll(uint32_t lane, uint32_t k, uint32_t r) {
  uint32_t h = k * 747796405u + lane * 2891336453u + r * 277803737u + 0x9E3779B9u;
  h = ((h >> ((h >> 28u) + 4u)) ^ h) * 277803737u;
  h = (h >> 22u) ^ h;
  return (float)(h & 0xFFFFFFu) / 16777216.f;
}

struct SeqCtx { double origin; float swing; float density; uint32_t seed; uint8_t twice = 0, plain = 0; double last = 1e18; uint32_t who = 0; int64_t first = 0; };      // twice: lanes that may double up. plain: lanes the density leaves alone. last: where the section ends, in beats after origin. who: the track, so that two that play loosely are not late together. first: the step a region begins with: what began before it isn't played

// Every hit whose time falls in [b0, b1). Asking for the same beats twice gives the same hits, whoever asks: the audio
// thread a moment ahead, or the board drawing the notes on their way.
template <class F> inline void hitsBetween(const Letter &L, double b0, double b1, const SeqCtx &c, F emit) {
  double r0 = (b0 - c.origin) / STEP_BEATS, r1 = (b1 - c.origin) / STEP_BEATS;
  int64_t k0 = std::max<int64_t>(c.first, (int64_t)std::floor(r0) - 2), k1 = (int64_t)std::floor(r1) + 1;
  float sw = (clampv(c.swing, 0.5f, 0.75f) - 0.5f) * 2.f;
  for (int l = 0; l < LANES; l++) {
    const Lane &ln = L.lane[l];
    if (ln.mute) continue;
    for (int64_t k = k0; k <= k1; k++) {
      const Step &s = ln.s[laneStep(ln, (uint32_t)k)];
      if (!s.on || (double)k * STEP_BEATS >= c.last - 1e-6) continue;
      float chance = s.chance * 0.01f; int rc = clampv<int>(s.rat, 1, 4);
      // DENSITY: below half, the quiet and off-beat steps drop out first, though never all of them; above half, chances rise (never
      // to certain) and the built-in hats double up. A sample you put there yourself plays just what you wrote
      const float density = c.plain >> l & 1 ? .5f : c.density; if (density < 0.499f) {
        float weight = s.vel * 0.01f * ((k & 3) == 0 ? 1.f : (k & 1) ? 0.72f : 0.86f);
        if (weight < (0.5f - density) * 1.5f) continue;
      } else if (density > 0.501f) {
        float more = (density - 0.5f) * 2.f;
        chance = std::pow(chance, 1 - .6f * more);
        if ((c.twice >> l & 1) && rc < 3 && roll(l + 40, (uint32_t)k + c.seed, 3) < more * 0.35f) rc++;
      }
      if (chance < 1 && roll(l, (uint32_t)k + c.seed * 8191u, 0) >= chance) continue;
      float base = ((k & 1) ? sw : 0.f) + (k == c.first && s.nudge < 0 ? 0.f : s.nudge * 0.01f);
      const double room = std::min(1., std::max(.25, 1. - base));                                        // a late step rolls faster, so that all of it fits
      for (int r = 0; r < rc; r++) {
        double t = c.origin + ((double)k + base + (double)r / rc * room) * STEP_BEATS;
        if (t < b0 || t >= b1) continue;
        Ev e{}; e.lane = (uint8_t)l; e.flags = s.flags; e.deg = s.deg; e.beat = t; e.midi = -1;
        e.vel = std::min(1.f, s.vel * (s.flags & SF_ACCENT ? r ? .00984f : .012f : r ? .0082f : .01f));          // .01, .82 for what follows in a roll, 1.2 for an accent, as one factor: with several of them the compiler takes whichever first, not always the same, and then a song of an older version isn't what it was to the last bit
        e.gate = rc > 1 ? (float)(STEP_BEATS / rc * 0.8) : (float)(s.gate * STEP_BEATS * 0.25);
        emit(e);
      }
    }
  }
}

// ---------------------------------------------------------------- before the instrument: what is done with the notes of a pattern
// Eight bytes, so one command carries it. All zero plays what you wrote. It keeps nothing: every note it gives is worked out from the pattern and the beat, for whoever asks
struct Play { uint8_t arp = 0, rate = 0, oct = 0, gate = 0, chord = 0, strum = 0, late = 0, soft = 0; bool operator==(const Play &) const = default; bool idle() const { return !(arp | chord | strum | late | soft); }          // arp: 1 up, 2 down, 3 up and down, 4 as played, 5 dice. rate: a note value (beatsOf). oct: octaves more. gate: % of a step, 0 is 80. strum: how far apart the notes of a chord are struck, 1 to 100 from the lowest up, 101 to 200 from the highest down. late, soft: how loosely it is played, in %
  double share() const { return (gate ? gate : 80) * .01; } double gap() const { return (strum > 100 ? strum - 100 : strum) * .00125; } };          // gap: beats from one string to the next
#define CH_CHORDS "One Note|Octave|Fifth|Triad|Seventh|Sus|Wide"
inline int chordOf(int c, int k) { static const int8_t C[7][4] = {{0, -1, -1, -1}, {0, 7, -1, -1}, {0, 4, 7, -1}, {0, 2, 4, -1}, {0, 2, 4, 6}, {0, 3, 4, -1}, {0, 4, 9, 13}}; return k < 4 ? C[clampv(c, 0, 6)][k] : -1; }          // in steps of the scale, so it is always in key
// As many steps of the scale up from a key of a keyboard, which need not be one of the scale itself
inline int stepsUp(int scale, int root, int key, int d) { if (!d) return key; const int s = key - root; int g = 7 * (int)std::floor(s / 12.) + 7; while (degToSemis(scale, g) > s) g--; return clampv(key + degToSemis(scale, g + d) - degToSemis(scale, g), 0, 127); }
// Which of `all` notes the step s of an arpeggio plays. k: which step of the song it is, for the dice
inline int arpStep(int arp, int s, int all, uint32_t k, uint32_t seed) { const int i = arp == 5 ? (int)(roll(60, k, seed) * all) : arp == 2 ? all - 1 - s % all : arp == 3 && all > 1 ? s % (2 * all - 2) : s % all; return clampv(i >= all ? 2 * all - 2 - i : i, 0, all - 1); }
template <class F> inline void playedBetween(const Letter &L, double b0, double b1, const SeqCtx &c, const Play &p, F emit) {
  if (p.idle()) { hitsBetween(L, b0, b1, c, emit); return; }
  // How late and how soft a note comes, and what an arpeggio at random picks, is the same in every round of the song, unlike the chance of a step: what you hear is what a bounce has
  const uint32_t own = c.who * 97u; const double loose = p.late * .01 * .12 * 1.; auto out = [&](Ev e, uint32_t k, uint32_t z) { e.beat += loose * roll(z + 70, k, own + 5); if (p.soft) e.vel *= 1 - p.soft * .006f * roll(z + 90, k, own + 6); if (e.beat >= b0 && e.beat < b1) emit(e); };
  auto nth = [&](double b) { return (uint32_t)(int64_t)std::floor((b - c.origin) * 16 + .5); };
  // each note of a chord waits for those that are struck before it, whether you wrote them or the chord brought them
  const double gap = p.gap(); auto turn = [&](const Ev &e, int i) { int before = 0; const int me = e.deg + chordOf(p.chord, i), id = e.lane * 4 + i; hitsBetween(L, e.beat - .02, e.beat + .02, c, [&](const Ev &o) { for (int j = 0, d; (d = chordOf(p.chord, j)) >= 0; j++) { const int x = o.deg + d, k = o.lane * 4 + j; before += x == me ? k < id : p.strum > 100 ? x > me : x < me; } }); return std::min(before, 11); };
  if (!p.arp) { hitsBetween(L, b0 - loose - 11 * gap, b1, c, [&](Ev e) { const uint32_t k = nth(e.beat); for (int i = 0, d; (d = chordOf(p.chord, i)) >= 0; i++) { Ev f = e; f.deg = (int8_t)(e.deg + d); if (gap > 0) f.beat += turn(e, i) * gap; out(f, k, (uint32_t)(e.lane * 4 + i)); } }); return; }
  const double rate = beatsOf(p.rate), len = rate * p.share(); for (int64_t k = std::max<int64_t>(0, (int64_t)std::ceil((b0 - loose - c.origin) / rate - 1e-9)); ; k++) {
    const double at = c.origin + k * rate; if (at >= b1 || at - c.origin >= c.last - 1e-6) break; struct Held { int8_t deg; float vel; double from; uint8_t fl; } h[32]; int n = 0;          // what is held down at this step of the arpeggio
    hitsBetween(L, std::max(c.origin, at - 16.5), at + 1e-6, c, [&](const Ev &e) { if (e.beat + e.gate <= at + 1e-6) return; for (int i = 0, d; (d = chordOf(p.chord, i)) >= 0; i++) { bool have = false; const uint8_t fl = e.flags & (SF_SHARP | SF_FLAT); for (int j = 0; j < n; j++) have |= h[j].deg == e.deg + d && h[j].fl == fl; if (!have && n < 32) h[n++] = {(int8_t)(e.deg + d), e.vel, e.beat, fl}; } });
    if (!n) continue; for (int i = 1; i < n; i++) { Held x = h[i]; int j = i - 1; while (j >= 0 && (p.arp == 4 ? h[j].from > x.from + 1e-6 : h[j].deg * 2 + beside(h[j].fl) > x.deg * 2 + beside(x.fl))) { h[j + 1] = h[j]; j--; } h[j + 1] = x; }
    double from = 1e30; for (int i = 0; i < n; i++) from = std::min(from, h[i].from); const int s = (int)std::llround((at - c.origin - (std::ceil((from - c.origin) / rate - 1e-6) * rate)) / rate), i = arpStep(p.arp, s, n * (p.oct + 1), (uint32_t)k, own);          // it begins again with every chord
    Ev e{}; e.lane = 0; e.midi = -1; e.flags = h[i % n].fl; e.deg = (int8_t)(h[i % n].deg + 7 * (i / n)); e.vel = h[i % n].vel; e.gate = (float)len; e.beat = at; out(e, (uint32_t)k, 0);
  }
}

}  // namespace ch
