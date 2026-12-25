// From notes to patterns: what came out of a MIDI file (smf.h), or was heard in a recording (scribe.h), laid on the steps of a pattern so that it sounds where it was. And a long piece cut
// into the parts a song here is made of: eight bars at most in a pattern, eight patterns to a track, forty-eight sections. Nothing in here knows the app (tests/midifile.cpp asks it everything).
#pragma once
#include <functional>
#include <set>
#include "played.h"
#include "smf.h"

namespace ch {
// The drums of General MIDI, and the eight a kit has here. What we write ourselves comes back to the same drum (Control::padForKey knows all the others as well)
inline int gmKey(int lane) { static const int K[LANES] = {36, 38, 39, 42, 46, 51, 45, 37}; return K[lane & 7]; }

// Where notes are to go: the key the section is in, the octave the instrument plays in, the swing of the song. one: it has one voice. lane: for drums and pads, which of them a key is; nothing: it plays notes
struct Into { int scale = 1, root = 5, oct = 4; float swing = .5f; bool one = false; std::function<int(int)> lane; };
// What became of them. put: they are in. lost: there was no room. moved: a hair beside where they were, because a drum has one place a step. beside: a key that can't be written in this scale
struct Laying { int put = 0, lost = 0, moved = 0, beside = 0; void operator+=(const Laying &o) { put += o.put; lost += o.lost; moved += o.moved; beside += o.beside; } };
constexpr double EARLY = .3, HOLDS = 64;     // a note that comes less than so much of a step before the bar was meant for it. HOLDS: how many steps one can say it is held, four bars

// The shortest round that says the same: four times the same bar is one bar, which goes round
inline void shorten(Letter &t, int steps) {
  auto same = [&](int n) { for (auto &l : t.lane) for (int i = 0; i + n < steps; i++) if (std::memcmp(&l.s[i], &l.s[i + n], sizeof(Step))) return false; return true; };
  for (int n = 16; n < steps; n *= 2) if (steps % n == 0 && same(n)) { for (auto &l : t.lane) { for (int i = n; i < steps; i++) l.s[i] = Step(); l.len = (uint8_t)n; } return; }
}
// The last stroke of a fast roll before a bar line is no early first note of the bar after it. Is the note at i one of those? Two of the same key lie before it, as far apart as it is from them. The notes are in the order they are played in
inline bool rolled(const std::vector<MidiNote> &n, size_t i) { double a = n[i].at, d = 0; if (n[i].len > STEP_BEATS) return false; for (size_t j = i; j-- > 0 && i - j < 64 && n[j].at > n[i].at - .2;) if (n[j].key == n[i].key) { const double x = a - n[j].at; if (d) return std::fabs(x - d) < .01; a = n[j].at; d = x; } return false; }
// The notes of so many steps from the beat `from` on, as a pattern. first, last: nothing comes before it, or after it, so what lies a hair beside its ends belongs here all the same
inline Laying pieceOf(const std::vector<MidiNote> &all, double from, int steps, const Into &w, Letter &t, bool first = true, bool last = true) {
  Laying q; t = Letter(); steps = clampv(steps, 1, STEPS); for (auto &l : t.lane) l.len = (uint8_t)steps;
  struct P { double pos, len; int key, vel, lane, rat; bool gone; }; std::vector<P> v; const double lo = first ? -1e9 : -EARLY, hi = last ? steps - 1e-6 : steps - EARLY;
  for (size_t i = 0; i < all.size(); i++) { const MidiNote &n = all[i]; double pos = (n.at - from) / STEP_BEATS, len = n.len / STEP_BEATS; if (pos >= hi && (last || pos >= steps || !rolled(all, i))) continue; if (!first && pos < 0 && pos >= lo && rolled(all, i)) continue;
    if (pos < lo) { const double over = pos + len; if (over < 4 || w.lane) continue; if (over > hi) len = steps; else len = over; pos = 0; }          // held over the line where one pattern gives way to the next: it is struck again there, or it would end
    if (first && pos < 0) pos = 0; if (last) pos = std::min(pos, swung(steps - 1, w.swing) + .75); if (!w.lane) for (; len > HOLDS + EARLY && pos + HOLDS < hi; pos += HOLDS, len -= HOLDS) v.push_back({pos, HOLDS, n.key, n.vel, 0, 1, false});          /* and also where four bars are over */ v.push_back({pos, len, n.key, n.vel, w.lane ? w.lane(n.key) : 0, 1, false}); }
  std::stable_sort(v.begin(), v.end(), [](const P &a, const P &b) { return std::fabs(a.pos - b.pos) > 1e-9 ? a.pos < b.pos : a.key < b.key; });
  { double line = -1e9; int many = 0; for (auto &x : v) { if (x.pos - line > .5) { line = x.pos; many = 0; } if (++many > 64) { x.gone = true; q.lost++; } } }          // thousands in half a step are no music, and there is room for a few of them only
  auto drop = [&] { std::erase_if(v, [](const P &x) { return x.gone; }); }; drop(); const bool kit = (bool)w.lane; auto mates = [&](const P &a, const P &b) { return kit ? a.lane == b.lane : a.key == b.key; };
  // Rolls: two, three or four of the same within one step, evenly, are one step that rolls. The strokes after the first are a little softer then (hitsBetween). So where there is room to write them one by one, as loud as
  // each of them is, a roll it is only if they sound like one of ours; a drum has one place a step, and there it is a roll or it is gone
  const bool narrow = kit || w.one; const double near0 = narrow ? .06 : .012; for (size_t i = 0; i < v.size(); i++) if (!v[i].gone) {
    const Landing at = landsOn(v[i].pos, w.swing, AS_PLAYED, 1); const double base = v[i].pos - at.k, room = std::min(1., std::max(.25, 1 - base)); const bool far = base < -.3 || base > .3 + (at.k & 1 ? .5 : 0);          // so far beside its step it is only a roll if it sounds like one of ours and can't be written another way
    for (int r = 4; r > 1; r--) { std::vector<size_t> got{i}; bool ours = true; for (int k = 1; k < r; k++) { const double want = v[i].pos + room * k / r; for (size_t j = got.back() + 1; j < v.size() && v[j].pos < want + near0; j++) if (!v[j].gone && mates(v[i], v[j]) && v[j].pos > want - near0) { got.push_back(j); const double soft = v[j].vel / std::max(1., (double)v[i].vel); ours &= narrow ? soft > .72 && soft < .93 : soft > .79 && soft < .85 && std::fabs(v[j].len - .8 * room / r) < .1; break; } if ((int)got.size() <= k) break; } if ((int)got.size() < r) continue;
      bool more = false, next = false; for (size_t j = i + 1; j < v.size() && v[j].pos < v[i].pos + room + .5; j++) if (!v[j].gone && mates(v[i], v[j]) && std::find(got.begin(), got.end(), j) == got.end()) (j < got.back() ? more : next) = true; const bool must = r > 2 || next || at.k + 1 >= steps; if (more || !(far ? ours && must : ours || (narrow && must))) continue; for (int k = 1; k < r; k++) v[got[(size_t)k]].gone = true; v[i].rat = r; q.put += r - 1; break; } }
  drop();
  if (w.one) for (size_t i = 0; i < v.size(); i++) for (size_t j = i + 1; j < v.size() && v[j].pos - v[i].pos < .2; j++) if (!v[i].gone && !v[j].gone && (v[i].key != v[j].key ? v[j].pos < v[i].pos + std::max(v[i].len - .02, .05) : v[j].pos - v[i].pos < .05)) { P &up = v[j].key < v[i].key ? v[i] : v[j]; up.gone = true; q.lost += up.rat; q.put -= up.rat - 1; }          // of a chord, one voice keeps the lowest note. The strokes of a roll are none, nor is a note that is over when the next is struck
  drop(); struct Put { double pos; int lane, k; double len; }; std::vector<Put> in;
  static constexpr double WITHIN[] = {.04, .2, .755, .755, .925};          // who lies on a step gets it, then whoever is nearest to one. The rest take what is left beside theirs, and at last also where that is up to a sixth of a step off
  for (int round = 0; round < 5; round++) for (auto &x : v) if (!x.gone) {
    const int64_t near = stepNear(x.pos, w.swing, 0), side = round > 2; int bk = -1, bl = -1; double best = WITHIN[round];
    for (int64_t k = std::max<int64_t>(0, near - side); k <= near + side && k < steps; k++) { const double off = std::fabs(x.pos - swung((long)k, w.swing)); if (x.rat > 1 && k != near) continue; for (int l = kit ? x.lane & 7 : 0, e = kit ? l + 1 : w.one ? 1 : LANES; l < e; l++) if (!t.lane[l].s[k].on) { if (off < best - 1e-9) { best = off; bk = (int)k; bl = l; } break; } }
    if (bk < 0 && round < 4) continue; x.gone = true; q.moved += bk >= 0 && best > .755; Step s; s.on = 1; s.rat = (uint8_t)x.rat; s.vel = (uint8_t)clampv((int)std::lround(x.vel / 1.27), 1, 100); s.gate = (uint8_t)clampv((int)std::lround(x.len * 4), 1, 255);
    if (!kit) { const int rel = x.key - w.root - 12 * (w.oct + 1); const Pitch p = pitchOf(w.scale, rel); s.deg = (int8_t)p.deg; s.flags = p.flags; if (degToSemis(w.scale, s.deg) + beside(s.flags) != rel) q.beside++; }
    if (bk < 0) {                            // its place is taken: two of them share the step, evenly, if that is less than fourteen thousandths of a second beside at 174
      const int l = kit ? x.lane & 7 : 0; const int k = (int)std::min<int64_t>(near, steps - 1); Step &o = t.lane[l].s[k]; double was = 1e9; size_t which = 0; for (size_t i = 0; i < in.size(); i++) if (in[i].lane == l && in[i].k == k) { was = in[i].pos; which = i; }
      if ((kit || w.one) && o.on && o.rat == 1 && was < 1e8 && (kit || o.deg == s.deg)) { const double p1 = std::min(was, x.pos), p2 = std::max(was, x.pos), mid = (p1 + p2) / 2 - swung(k, w.swing); double b = mid - .25; const double room = std::min(1., std::max(.25, 1 - b)); b = mid - .25 * room; if (!k && b < 0 && p2 - p1 > .33) b = 0; if (std::fabs((p2 - p1) - .5 * room) / 2 < .17 && b > -.75 && b < .75 && (k || b >= 0)) { o.rat = 2; o.nudge = (int8_t)std::lrint(b * 100); o.vel = std::max(o.vel, s.vel); in[which].pos = p1; q.put++; q.moved++; continue; } }
      q.lost += x.rat; q.put -= x.rat - 1; continue; }
    s.nudge = (int8_t)clampv((int)std::lrint((x.pos - swung(bk, w.swing)) * 100), -75, 75); t.lane[bl].s[bk] = s; in.push_back({x.pos, bl, bk, x.len}); q.put++;
  }
  if (w.one) {                               // one voice: where a note goes on into the next, it slides there
    std::sort(in.begin(), in.end(), [](const Put &a, const Put &b) { return a.pos < b.pos; }); for (size_t i = 0; i + 1 < in.size(); i++) { const double gap = in[i + 1].pos - in[i].pos; Step &a = t.lane[0].s[in[i].k], &b = t.lane[0].s[in[i + 1].k]; if (in[i].len > gap + .06) { b.flags |= SF_SLIDE; a.gate = (uint8_t)clampv((int)std::lround(gap * 4) + 1, 1, 255); } }
  }
  shorten(t, steps); return q;
}

// ---------------------------------------------------------------- the key it is in
// Which root and scale most of the sounding notes lie in: twelve roots, the scales that songs here are in most. A file that says its key is believed, unless it says C major: programs write that when nobody has told them any
inline void keyOf(const MidiSong &s, int &root, int &scale) {
  double h[12] = {0}, sum = 0, low = 1e9; int first = -1; for (auto &p : s.part) if (!p.drums()) for (auto &n : p.n) { const double w = std::min(std::max(n.len, .1), 4.); h[n.key % 12] += w; sum += w; } for (auto &p : s.part) if (!p.drums()) for (auto &n : p.n) if (n.at < low - 1e-6) { low = n.at; first = n.key % 12; } if (sum <= 0) return;
  if (s.keyed && (s.root || s.minor)) { root = s.root; scale = s.minor ? 0 : 8; if (s.minor) { double best = -1; for (int k : {0, 1, 2, 4}) { double in = 0; for (int i = 0; i < 7; i++) in += h[(root + scaleOf(k).st[i]) % 12]; if (in > best + sum * .01) { best = in; scale = k; } } } return; }
  double best = -1; for (int r = 0; r < 12; r++) for (int k : {0, 1, 2, 4, 8}) { double in = 0; for (int i = 0; i < 7; i++) in += h[(r + scaleOf(k).st[i]) % 12]; in += h[r] * .35 + h[(r + 7) % 12] * .15 + (r == first ? sum * .03 : 0) + (k == 0 ? sum * .012 : k == 8 ? -sum * .012 : 0); if (in > best) { best = in; root = r; scale = k; } }
}
// The octave of the instrument's knob in which most of its notes lie between the root and the one above it
inline int octaveFor(const std::vector<MidiNote> &n, int root, int lo, int hi) { if (n.empty()) return clampv(4, lo, hi); std::vector<int> k; for (auto &x : n) k.push_back(x.key); std::nth_element(k.begin(), k.begin() + (long)(k.size() / 2), k.end()); return clampv((int)std::floor((k[k.size() / 2] - root) / 12.) - 1, lo, hi); }
// How many of them sound at once at the most, not counting a note that runs a little into the next
inline int voicesOf(const std::vector<MidiNote> &n) { std::vector<std::pair<double, int>> e; for (auto &x : n) { e.push_back({x.at + .02, 1}); e.push_back({std::max(x.at + .03, x.at + x.len - .06), -1}); } std::sort(e.begin(), e.end(), [](auto &a, auto &b) { return a.first != b.first ? a.first < b.first : a.second < b.second; }); int k = 0, most = 0; for (auto &x : e) most = std::max(most, k += x.second); return most; }

// ---------------------------------------------------------------- a long one, in parts
inline double tempoAt(const MidiSong &s, double beat) { const auto i = std::upper_bound(s.tempo.begin(), s.tempo.end(), beat + 1e-6, [](double b, const MidiTempo &t) { return b < t.at; }); return i == s.tempo.begin() ? s.bpm() : std::prev(i)->bpm; }
// How many bars it has. A program says where the last region ends: that counts, also when it is silent at its end, and further on if a marker says that a part begins there. A note that rings a little over the last bar line makes no new bar, nor does one that is struck a hair before it, if the file ends there
inline int barsOf(const MidiSong &s) { double e = 0, at = 0; int b = 1; for (auto &p : s.part) for (size_t i = 0; i < p.n.size(); i++) { const MidiNote &n = p.n[i]; e = std::max(e, n.at + n.len); at = std::max(at, n.at); if (n.at / 4 + EARLY / 16 >= b && !(n.at / 4 < b && rolled(p.n, i))) b = (int)std::floor(n.at / 4 + EARLY / 16) + 1; } b = std::max(b, (int)std::ceil((e - 2) / 4)); const double say = s.len / 4, line = s.mark.empty() ? 0 : s.mark.back().at / 4; if (std::fabs(say - std::round(say)) < 1e-3 && say <= (line >= b ? line + 64 : b + 8.) && (say > b || (say > b - 1.5 && at < s.len - 1e-6))) b = (int)std::round(say); return std::max(1, b); }
// A region that is exported by itself lies in the file where it lay in its song: Logic writes all the silence before it as well. If what plays is no longer than a pattern can be, it begins with itself then. Whole fours of bars go, so that it lies in its bars as it did
inline void fromItself(MidiSong &s) {
  double a = 1e9; for (auto &p : s.part) for (auto &n : p.n) a = std::min(a, n.at); const int bars = barsOf(s), cut = a > 1e8 ? 0 : (int)std::floor((a + EARLY * STEP_BEATS) / 16) * 4; if (bars <= 8 || bars - cut > 8) return; const double b = cut * 4., v = tempoAt(s, b); const bool any = !s.tempo.empty();
  for (auto &p : s.part) for (auto &n : p.n) n.at -= b; for (auto &m : s.mark) m.at -= b; for (auto &t : s.tempo) t.at -= b; std::erase_if(s.mark, [](const MidiMark &m) { return m.at < -1e-6; }); std::erase_if(s.tempo, [](const MidiTempo &t) { return t.at < 1e-6; }); if (any) s.tempo.insert(s.tempo.begin(), {0, v}); s.len = std::max(0., s.len - b); s.late = cut;
}
struct Cut { int bar = 0, bars = 8; std::string name; double bpm = 174, end = 174; bool own = false; };          // bpm, end: how fast at its start and at its end. own: a marker or another tempo stands here, so it is a part of its own
// Parts of eight bars at most: a new one at every marker, and wherever the tempo changes. A tempo that is another one in every bar, as a drummer plays it, is left out (steady)
inline std::vector<Cut> cutsOf(const MidiSong &s, int bars, bool *steady = nullptr) {
  std::map<int, std::string> line; for (const bool on : {true, false}) for (auto &m : s.mark) { const int b = (int)std::lround(m.at / 4); if (const double off = std::fabs(m.at - b * 4.); b >= 0 && b < bars && off < 1 && on == (off < 1e-3)) line.insert({b, m.name}); }          /* the ones on a bar line first: one a little before it isn't the name of what begins there */
  std::vector<double> a((size_t)bars), z = a; for (int b = 0; b < bars; b++) { a[(size_t)b] = tempoAt(s, b * 4.); z[(size_t)b] = tempoAt(s, b * 4. + 3.999); }
  std::set<int> turn; auto near = [](double x, double y) { return std::fabs(x - y) < .06; }; for (int b = 1; b < bars; b++) { const double d0 = z[(size_t)b - 1] - a[(size_t)b - 1], d1 = z[(size_t)b] - a[(size_t)b]; const bool moving = !near(d0, 0), move1 = !near(d1, 0); if (moving != move1 || (moving && std::fabs(d1 - d0) > std::fabs(d0) * .35 + .06) || (!moving && !near(z[(size_t)b - 1], a[(size_t)b])) || (moving && std::fabs(a[(size_t)b] - z[(size_t)b - 1]) > std::fabs(d0) * .5 + .06)) turn.insert(b); }
  const bool wild = turn.size() > 16 && turn.size() * 4 > (size_t)bars; if (steady) *steady = !wild; if (wild) turn.clear(); std::set<int> at(turn); for (auto &[b, n] : line) at.insert(b); at.insert(0); at.insert(bars); std::vector<Cut> v; int part = 0; std::string name;
  for (auto i = at.begin(); std::next(i) != at.end(); ++i) { const int b0 = *i, b1 = *std::next(i); if (line.count(b0)) name = line[b0]; for (int b = b0; b < b1; b += 8) { Cut c; c.bar = b; c.bars = std::min(8, b1 - b); c.own = b == b0; c.name = name.empty() ? "Part " + std::to_string(++part) : name; if (wild) c.bpm = c.end = s.bpm(); else { c.bpm = a[(size_t)b]; const double e = z[(size_t)(b + c.bars - 1)], next = b + c.bars < bars ? a[(size_t)(b + c.bars)] : e; c.end = near(e, c.bpm) ? c.bpm : std::fabs(next - e) < std::fabs(e - c.bpm) * .2 + .06 ? next : e; } v.push_back(c); } }
  return v;
}
}  // namespace ch
