// A place where sound waits. How long may change at any moment: then it goes over from the one place in it to the other within 12 ms, as Align does (gear.h), only that here it may be seconds.
#pragma once
#include <algorithm>
#include <cstdint>
#include <cstdlib>
#include <cstring>

namespace ch {

struct Wait {
  float *l = nullptr, *r = nullptr, *own = nullptr; int mask = -1, w = 0, cur = 0, to = 0; float x = 1; int64_t end = -1;          // end: the frame after the last one that came in. A place nobody used for a while has forgotten what was there. own: the room, if it has one of its own
  Wait() = default; Wait(const Wait &) = delete; Wait &operator=(const Wait &) = delete; ~Wait() { std::free(own); }
  void in(float *L, float *R, int n) { l = L; r = R; mask = n - 1; }                          // n: a power of two
  void room(int n) { int k = 256; while (k < n) k <<= 1; std::free(own); own = (float *)std::calloc((size_t)k * 2, sizeof(float)); in(own, own + k, k); w = cur = to = 0; x = 1; end = -1; }
  void trade(Wait &o) { std::swap(l, o.l); std::swap(r, o.r); std::swap(own, o.own); std::swap(mask, o.mask); std::swap(w, o.w); std::swap(cur, o.cur); std::swap(to, o.to); std::swap(x, o.x); std::swap(end, o.end); }
  void forget() { std::memset(l, 0, (size_t)(mask + 1) * 4); if (r) std::memset(r, 0, (size_t)(mask + 1) * 4); if (x < 1) { cur = to; x = 1; } }
  // the next n frames, which are the song's frames from f on. R may be nullptr: then it is one channel
  void put(const float *L, const float *R, int n, int64_t f) {
    if (f != end && end >= 0) forget(); end = f + n; for (int i = 0; i < n;) { const int a = (w + 1) & mask, m = std::min(n - i, mask + 1 - a); std::memcpy(l + a, L + i, (size_t)m * 4); if (R) std::memcpy(r + a, R + i, (size_t)m * 4); w = (a + m - 1) & mask; i += m; }
  }
  void stand(int n) { cur = to = n; x = 1; } bool stands(int n) const { return cur == n && x >= 1; } void like(const Wait &o) { cur = o.cur; to = o.to; x = o.x; }          // so late, without going over to it
  // the last n frames that came in, as they were `late` frames before
  void peek(float *L, float *R, int n, int late) const { for (int i = 0, a = (w - n + 1 - late) & mask; i < n;) { const int m = std::min(n - i, mask + 1 - a); std::memcpy(L + i, l + a, (size_t)m * 4); if (R) std::memcpy(R + i, r + a, (size_t)m * 4); a = (a + m) & mask; i += m; } }
  void take(float *L, float *R, int n, int want, float sr) {
    want = std::clamp(want, 0, std::max(0, mask + 1 - n)); if (x >= 1 && want == cur) { peek(L, R, n, cur); return; }
    const float k = 1.f / (.012f * sr); const int z = w - n + 1; for (int i = 0; i < n; i++) { if (x >= 1 && want != cur) { to = want; x = 0; } const int a = (z + i - cur) & mask; if (x >= 1) { L[i] = l[a]; if (R) R[i] = r[a]; continue; } const int b = (z + i - to) & mask; x = std::min(1.f, x + k); L[i] = l[a] + (l[b] - l[a]) * x; if (R) R[i] = r[a] + (r[b] - r[a]) * x; if (x >= 1) cur = to; }
  }
  void run(float *L, float *R, int n, int want, int64_t f, float sr) { put(L, R, n, f); if (want || cur || x < 1) take(L, R, n, want, sr); }
};

}  // namespace ch
