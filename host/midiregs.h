// Notes that come onto a track that has regions of its own (lays.h), out of a MIDI file or heard in a sound: they become regions there. The sections stay as they are: none of them is asked which pattern it plays, and none has
// to be cut in two because a pattern goes round after eight bars. Nothing here needs the app, only a Project: midi.h asks for it wherever it would put a letter into a section.
#pragma once
#include "lays.h"
#include "regions.h"
#include "../engine/pieces.h"

namespace ch {
// Which pattern such a track has for this: one that says the same, or one that is free, empty and played by none of its regions. -1: all twenty-six have something in them
inline int layRoom(HeadM &m, const Letter &t) {
  for (int l = 0; l < m.patterns(); l++) if (!std::memcmp((const void *)std::as_const(m).pattern(l), (const void *)&t, sizeof(Letter))) return l;
  int l = 0; while (l < m.patterns() && (!noNotes(*std::as_const(m).pattern(l)) || std::any_of(m.clips.begin(), m.clips.end(), [&](const ClipM &c) { return c.letter == l; }))) l++; if (l >= ALL_LETTERS) return -1; m.pat(l) = t; return l;
}
// ids: the new regions, l: what the first of them plays. noLetter: so many bars found no free pattern. shut: so many bars lie under a region that is locked. late: so many are behind the end of the song
struct LaidRegs { Laying q; std::vector<int> ids; int l = -1, noLetter = 0, shut = 0, late = 0; };
// n: the notes, whose beat 0 is the beat `from` of the song, the first of a bar. bars: how many bars of them. whole: nothing comes after those. into: how notes are written down in a section.
// A region holds eight bars at most, and a new one begins where the key changes, because a pattern is written in the key of the section it lies in. The same bars once more make the one before longer: its pattern goes round. What lies
// there gives way, as it does for a take (clipCarve), and one that is locked stays, and they go around it. Where the file is silent, so is the track
inline LaidRegs layRegs(Project &p, int slot, const std::vector<MidiNote> &n, double from, int bars, bool whole, const std::function<Into(const Section &)> &into) {
  LaidRegs r; HeadM &m = p.heads[slot]; const double end = std::min(from + bars * 4., p.total()); r.late = std::max(0, (int)std::lround(from / 4) + bars - (int)std::lround(p.total() / 4)); int id = 1; for (auto &[s, h] : p.heads) for (auto &c : h.clips) id = std::max(id, c.id + 1);
  double free = 0; for (auto [a, b] : openIn(p, m.clips, from, end)) { m.clips = clipCarve(p, m.clips, a, b); free += b - a; } r.shut = (int)std::ceil((end - from - free) / 4 - 1e-6); for (auto &c : m.clips) if (c.id <= 0) c.id = id++;
  for (int k = 0; k < bars;) {
    const double a = from + k * 4.; if (a >= end - 1e-6) break; size_t i = 0; double to = 0; for (; i < p.sec.size(); i++) if (a < (to += std::max<int>(1, p.sec[i].bars) * 4.) - 1e-6) break; const Section &z = p.sec[i]; int len = std::min(8, bars - k);
    for (size_t j = i + 1; j < p.sec.size() && to < a + len * 4. - 1e-6; to += std::max<int>(1, p.sec[j++].bars) * 4.) if (p.sec[j].root != z.root || p.sec[j].scale != z.scale) len = (int)std::lround((to - a) / 4);
    Letter t; const Laying q = pieceOf(n, k * 4., len * 16, into(z), t, !k, whole && k + len >= bars); if (const int round = len > 4 ? 8 : len > 2 ? 4 : len; t.lane[0].len == len * 16) for (auto &l : t.lane) l.len = (uint8_t)(round * 16);          // three bars are four: a pattern that goes round after three would leave the song's own bars
    const int at = k; k += len; if (noNotes(t)) continue; const int l = layRoom(m, t); if (l < 0) { r.noLetter += len; continue; } const double turn = roundOf(t); bool any = false;
    for (auto [x, y] : openIn(p, m.clips, a, std::min(a + len * 4., end))) {
      any = true; const double off = x - from - at * 4.; if (ClipM *c = r.ids.empty() ? nullptr : &m.clips.back(); c && c->letter == l && std::fabs(p.startOf(c->sec) + c->at + c->len - x) < 1e-6) { const double d = c->off + c->len - off; if (std::fabs(d - std::round(d / turn) * turn) < 1e-6) { c->len += y - x; continue; } }
      const auto w = p.markOf(x, false); ClipM c; c.id = id++; c.sec = w.uid; c.at = w.off; c.len = y - x; c.off = off; c.bpm = 60; c.letter = l; m.clips.push_back(c); r.ids.push_back(c.id); if (r.l < 0) r.l = l; }
    if (any) r.q += q; }
  return r;
}
}  // namespace ch
