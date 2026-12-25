// What a song plays, written down: every note of every track as the engine's own clock lays it out, buffer after buffer, only that no sound is made of it. So what is in a MIDI file is what you
// hear: the chances have been rolled the way they will be, an arpeggio is its notes, a roll its strokes, and what the density leaves out isn't there. tests/midifile.cpp plays the same song aloud
// and compares the two.
#pragma once
#include <atomic>
#include <map>
#include <vector>
#include "engine.h"

namespace ch {
struct Struck { double at = 0, len = 0; int key = 0, vel = 100; uint8_t lane = 0, flags = 0; };          // at: beats along the line, len: until it is let go of. key: for drums the pad
// How a track says which key a note is. oct, hold: which of its knobs is the octave and which the length of the notes, -1 for none. plug: a plug-in, which is given its notes a little shorter
struct Reads { int oct = -1, hold = -1; bool plug = false; };

// E: an engine with the song on it that nobody else uses (Control::reader). From beat a to beat b of the line. what: the tracks that are read
inline std::map<int, std::vector<Struck>> scoreOf(Engine &E, double a, double b, const std::map<int, Reads> &what, const std::atomic<bool> *stop = nullptr) {
  constexpr int N = 512; std::map<int, std::vector<Struck>> out; std::map<int, std::vector<size_t>> on; auto told = [&] { Cmd c; while (E.in.pop(c)) E.apply(c); }; for (int i = 0; i < 4; i++) { told(); E.layout(N); }          // stopped: everybody takes up the pattern he is to play
  { Cmd k; k.type = C_RUN; k.b = 1; k.x = a; E.send(k); told(); } const double from = E.beat; auto place = [&](double beat) { return a + (beat - from); };
  std::map<int, bool> turns; for (auto &[s, r] : what) if (const Head *h = E.head[s]) { bool t = false; if (h->ride) for (auto &l : h->ride->lane) t |= !l.dev && (l.par == r.oct || l.par == r.hold) && l.par >= 0; for (const Cable &w : h->cable) t |= w.src >= 0 && !w.dev && (w.par == r.oct || w.par == r.hold) && w.par >= 0; if (r.oct >= 0 && (h->spec[r.oct].m1 >= 0 || h->spec[r.oct].m2 >= 0)) t = true; turns[s] = t; }          // a line or a cable turns its octave: then it is asked in every chunk
  while (place(E.beat) < b - 1e-9 && !(stop && *stop)) {
    E.layout(N); for (auto &[s, r] : what) if (Head *h = E.head[s]) {
      std::vector<Struck> &v = out[s]; std::vector<size_t> &o = on[s]; const bool tunes = h->tunes(), alone = h->alone(), moves = turns[s]; int c = moves ? -1 : 1 << 30;
      for (int i = 0; i < h->nev || (moves && c < E.t.chunks - 1); i++) {
        if (i >= h->nev) { h->settle(E.t, ++c); i--; continue; } const Ev &e = h->ev[i]; while (moves && c < std::min(e.frame / CHUNK, E.t.chunks - 1)) h->settle(E.t, ++c);
        const double x = place(e.beat); if (e.lane == LANE_KEYUP || e.live) continue; if (e.lane == LANE_OFF) { for (size_t k : o) v[k].len = std::min(v[k].len, std::max(0., x - v[k].at)); o.clear(); continue; } if (x < a - 1e-9 || x >= b - 1e-9) continue;
        Struck q; q.at = x; q.lane = e.lane; q.flags = e.flags; q.vel = clampv(r.plug ? (int)(e.vel * 127) : (int)std::lround(e.vel * 127), 1, 127); q.key = tunes ? h->key(e, E.t, r.oct >= 0 ? (int)h->val[r.oct] : 4) : e.lane; q.len = r.plug ? std::max(.02, (double)e.gate * (r.hold >= 0 ? h->val[r.hold] : 1) * .985) : (double)e.gate;
        const bool slides = tunes && (e.flags & SF_SLIDE); for (size_t k : o) { Struck &p = v[k]; const double end = p.at + p.len; if (alone) p.len = slides && end > x - 1e-6 ? x + .03 - p.at : std::min(p.len, x - p.at); else if (p.key == q.key) p.len = std::min(p.len, x - p.at); else if (slides && r.plug && std::fabs(end - x) < .03) p.len = x + .03 - p.at; }          // it slides: the one before is still held when it is struck, and that is how every synth is told
        if (alone) o.clear(); else std::erase_if(o, [&](size_t k) { return v[k].key == q.key || v[k].at + v[k].len < x - .1; }); o.push_back(v.size()); v.push_back(q); } } }
  for (auto &[s, v] : out) { for (Struck &q : v) q.len = std::max(1. / 256, std::min(q.len, b - q.at)); std::erase_if(v, [](const Struck &q) { return q.vel <= 0; }); std::stable_sort(v.begin(), v.end(), [](const Struck &x, const Struck &y) { return x.at < y.at; }); }
  return out;
}
}  // namespace ch
