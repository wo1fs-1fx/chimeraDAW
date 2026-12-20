// Patterns. Every head has eight letters (A-H); a letter is up to eight lanes of up to 64 sixteenths, each lane with its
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

enum StepFlag : uint8_t { SF_SLIDE = 1, SF_ACCENT = 2 };                // bits 2 to 5: a wobble rate of the note's own, 1 to 15, for the instruments that wobble. 0: the knob's
struct Step {                                // 8 bytes, so one edit fits in one command
  uint8_t on = 0, rat = 1, vel = 100, chance = 100;                          // ratchet 1-4, velocity and chance 0-100
  int8_t nudge = 0, deg = 0;                 // nudge -50..50 % of a step; scale degree (0 = root, 7 = an octave up)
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

struct SeqCtx { double origin; float swing; float density; uint32_t seed; uint8_t twice = 0, plain = 0; double last = 1e18; };      // twice: lanes that may double up. plain: lanes the density leaves alone. last: where the section ends, in beats after origin

// Every hit whose time falls in [b0, b1). Asking for the same beats twice gives the same hits, whoever asks: the audio
// thread a moment ahead, or the board drawing the notes on their way.
template <class F> inline void hitsBetween(const Letter &L, double b0, double b1, const SeqCtx &c, F emit) {
  double r0 = (b0 - c.origin) / STEP_BEATS, r1 = (b1 - c.origin) / STEP_BEATS;
  int64_t k0 = std::max<int64_t>(0, (int64_t)std::floor(r0) - 2), k1 = (int64_t)std::floor(r1) + 1;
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
      float base = ((k & 1) ? sw : 0.f) + (k == 0 && s.nudge < 0 ? 0.f : s.nudge * 0.01f);
      const double room = std::min(1., std::max(.25, 1. - base));                                        // a late step rolls faster, so that all of it fits
      for (int r = 0; r < rc; r++) {
        double t = c.origin + ((double)k + base + (double)r / rc * room) * STEP_BEATS;
        if (t < b0 || t >= b1) continue;
        Ev e{}; e.lane = (uint8_t)l; e.flags = s.flags; e.deg = s.deg; e.beat = t; e.midi = -1;
        e.vel = s.vel * 0.01f * (r ? 0.82f : 1.f); if (s.flags & SF_ACCENT) e.vel = std::min(1.f, e.vel * 1.2f);
        e.gate = rc > 1 ? (float)(STEP_BEATS / rc * 0.8) : (float)(s.gate * STEP_BEATS * 0.25);
        emit(e);
      }
    }
  }
}

}  // namespace ch
