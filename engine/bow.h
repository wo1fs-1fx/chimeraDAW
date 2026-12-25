// The shape of a fade: how loud it is, u of the way from silence to all of it. Every fade has always been a quarter of a sine wave, and still is if nobody has touched it.
// It can be a straight line instead, or an S, and each of them can be bent: down, so that it takes its time, or up, so that it is there soon. (web/js/cross.js draws the same shapes; tests/cross.mjs compares the two.)
#pragma once
#include "dsp.h"

namespace ch {
enum BowKind : uint8_t { BW_ROUND, BW_LINE, BW_S, BW_SROUND, NBOW };          // a quarter of a sine; a line; an S; and an S for two different sounds that cross over: together they are as loud as each is alone
struct Bow { uint8_t kind = BW_ROUND; float by = 0; bool plain() const { return kind == BW_ROUND && by == 0; } bool operator==(const Bow &) const = default; Bow back() const { return {kind, -by}; } };          // by: from -1 (bent all the way down) to 1. back: the same shape for the one that goes while the other comes
constexpr float BOW_MOST = 8;                // bent all the way it is 2 % or 98 % in the middle. It never begins with a leap, however far it is bent
inline float bow(float u, const Bow &b) {
  if (b.plain()) return std::sin(u * PI * .5f); if (b.by != 0) { const float k = -BOW_MOST * b.by; u = std::expm1(k * u) / std::expm1(k); } if (b.kind == BW_LINE) return u; if (b.kind != BW_ROUND) u = u * u * (3 - 2 * u); return b.kind == BW_S ? u : std::sin(u * PI * .5f);
}
}  // namespace ch
