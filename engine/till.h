// How many frames it still is until the engine's clock says `goal`, counted the way the engine counts: it sets its pace once for every CHUNK frames, from where it is then, and goes on at that for all of them.
// How long a song is whose sections have tempos of their own is worked out before it is played (host/model.h, framesOn). But where a section ends exactly with a chunk, which it always does at 120, 160, 180 or 200, rounding decides whether the next chunk has the old tempo or the new one, and nobody can say that
// beforehand. So whoever has to stop at a place asks here once more when it is near. No section may end before `goal`.
#pragma once
#include "engine.h"

namespace ch {
inline long framesTill(const Engine &E, double goal) { double b = E.beat; for (long f = 0;; f += CHUNK) { const double s = E.bpm * E.song.pace(b) / 60 / E.sr; if (b + s * CHUNK >= goal || f > 1 << 20) return f + std::max(0L, std::lround((goal - b) / s)); b += s * CHUNK; } }
// The frame to stop at, asked at frame `at`: it was reckoned to be `end`, a hair before the song is. Within a frame of that it stays what it was
inline long endOf(const Engine &E, double goal, long at, long end) { const long fit = at + std::max(1L, framesTill(E, goal) - 1); return std::labs(fit - end) > 1 ? fit : end; }
}  // namespace ch
