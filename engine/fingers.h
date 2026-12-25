// Keys held down by hand on a track whose notes are played in chords, one after the other or loosely (seq.h, Play). What a key plays is
// remembered until it comes up, so letting go ends exactly that, whatever was changed meanwhile. The arpeggio of what is held runs on the
// clock of the song like everything else: a function of the beat and of when the keys went down.
#pragma once
#include "seq.h"

namespace ch {
struct Fingers {
  struct F { int slot = -1, key = 0, n = 0; uint8_t of[4] = {0}; float vel = 0; double at = 0, up = 1e30, from = 0; uint32_t no = 0; } f[24]; uint32_t count = 0;          // of, n: the notes it has struck, none while it feeds an arpeggio. from: when the first of those held with it went down
  void gone(int slot) { for (F &x : f) if (x.slot == slot) x.slot = -1; }
  bool shared(const F &me, int note) const { for (const F &x : f) if (&x != &me && x.slot == me.slot) for (int i = 0; i < x.n; i++) if (x.of[i] == note) return true; return false; }
  // strike(note, how hard, when, down or up)
  template <class S> void let(F &x, double at, const Play &p, S strike) { for (int i = 0; i < x.n; i++) if (!shared(x, x.of[i])) strike(x.of[i], 0.f, at + (p.strum > 100 ? x.n - 1 - i : i) * p.gap(), false); x.n = 0; }
  template <class S> void press(F &x, double at, const Play &p, int scale, int root, S strike) {
    x.n = 0; if (p.arp) return; int k = 0; for (int i = 0, d; (d = chordOf(p.chord, i)) >= 0; i++) { const int m = stepsUp(scale, root, x.key, d); if (!k || x.of[k - 1] != m) x.of[k++] = (uint8_t)m; }
    for (int i = 0; i < k; i++) { const double t = at + (p.strum > 100 ? k - 1 - i : i) * p.gap(); if (shared(x, x.of[i])) strike(x.of[i], 0.f, t, false); strike(x.of[i], x.vel, t, true); } x.n = k;          // a note another key is holding already is struck again, not twice at once
  }
  template <class S> void down(int slot, int key, float vel, double at, const Play &p, int scale, int root, S strike) {
    F *x = nullptr; double from = at; for (F &y : f) if (y.slot == slot && y.key == key && y.up > 1e29) { let(y, at, p, strike); y.slot = -1; } for (F &y : f) { if (y.slot < 0) { if (!x) x = &y; } else if (y.slot == slot && !y.n && y.up > at) from = std::min(from, y.from); } if (!x) return;
    *x = F(); x->slot = slot; x->key = key; x->at = at; x->from = from; x->no = count++; x->vel = p.soft ? vel * (1 - p.soft * .006f * roll(90, x->no, 7)) : vel; press(*x, at, p, scale, root, strike);
  }
  template <class S> bool up(int slot, int key, double at, const Play &p, S strike) { for (F &x : f) if (x.slot == slot && x.key == key && x.up > 1e29) { if (x.n) { let(x, at, p, strike); x.slot = -1; } else if (p.arp) x.up = at; else x.slot = -1; return true; } return false; }
  // The way it is played was changed while keys are held: they go on in the new way
  template <class S> void again(int slot, double at, const Play &was, const Play &now, int scale, int root, S strike) {
    if (!was.arp == !now.arp && was.chord == now.chord) return; double from = 1e30; for (F &x : f) if (x.slot == slot && x.up > 1e29) { if (x.n) { let(x, at, was, strike); x.at = x.from = at; } from = std::min(from, x.from); }
    for (F &x : f) if (x.slot == slot && x.up > 1e29) { x.from = from; if (!now.arp) press(x, at, now, scale, root, strike); }
  }
  // The arpeggio of what is held, from b0 to b1. grid: where the steps are counted from while the song runs. Stopped, they begin with the first key
  template <class E> void run(int slot, const Play &p, int scale, int root, double b0, double b1, double grid, bool still, E emit) {
    F *h[24]; int n = 0; double from = 1e30; for (F &x : f) if (x.slot == slot && !x.n) { int j = n++; while (j > 0 && h[j - 1]->no > x.no) { h[j] = h[j - 1]; j--; } h[j] = &x; from = std::min(from, x.from); } if (!n) return;
    if (p.arp) { const double R = beatsOf(p.rate), len = R * p.share(), org = still ? from : grid, loose = p.late * .01 * .12; const uint32_t own = (uint32_t)slot * 97u; const int64_t k0 = (int64_t)std::ceil((from - org) / R - .25 - 1e-9);          // a key that comes a little late is still in time for its step
      for (int64_t k = std::max(k0, (int64_t)std::ceil((b0 - loose - org) / R - .25 - 1e-9)); ; k++) { const double on = org + (double)k * R, t0 = std::max(on, from); if (t0 >= b1) break; const double t = t0 + loose * roll(70, (uint32_t)k, own + 5); if (t < b0 || t >= b1) continue;
        struct { int m; float v; } q[96]; int m = 0; for (int i = 0; i < n; i++) if (h[i]->at <= t0 + 1e-9 && h[i]->up > t0) for (int c = 0, d; (d = chordOf(p.chord, c)) >= 0; c++) { const int z = stepsUp(scale, root, h[i]->key, d); bool have = false; for (int j = 0; j < m; j++) have |= q[j].m == z; if (!have) q[m++] = {z, h[i]->vel}; } if (!m) continue;
        if (p.arp != 4) for (int i = 1; i < m; i++) { const auto x = q[i]; int j = i - 1; while (j >= 0 && q[j].m > x.m) { q[j + 1] = q[j]; j--; } q[j + 1] = x; }
        const int i = arpStep(p.arp, (int)(k - k0), m * (p.oct + 1), (uint32_t)k, own + 11); Ev e{}; e.midi = std::min(127, q[i % m].m + 12 * (i / m)); e.vel = q[i % m].v * (1 - p.soft * .006f * roll(90, (uint32_t)k, own + 6)); e.gate = (float)std::max(.02, on + len - t0); e.beat = t; emit(e); } }
    for (int i = 0; i < n; i++) if (h[i]->up <= b1 || (!p.arp && h[i]->up < 1e29)) h[i]->slot = -1;
  }
};
}  // namespace ch
