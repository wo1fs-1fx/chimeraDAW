// The deep part of a sound: everything about a LEVIATHAN that has no knob on its track, and the kits of calculated drums on a HAMMER. In the song it is one line of text on the track (HeadM::deep, engine/deep.h), always as the writer would have it, so copying, comparing and Undo are right by themselves. Here the line becomes what the engine plays from
#pragma once
#include "model.h"
#include "waves.h"
namespace ch {
inline bool hasDeep(int type) { return type == T_LEVIATHAN || type == T_HAMMER; }
// A line as the writer would have it; without the knobs, which are in par. Nothing if it says nothing
inline std::string deepTidy(int type, const std::string &line) {
  if (line.empty() || line.size() > 200000) return ""; if (type == T_LEVIATHAN) { levi::Sound s; levi::read(s, line); const std::string o = levi::write(s, false); return o == "levi1" ? "" : o; }
  if (type == T_HAMMER) { levi::Kit k; levi::readKit(k, line); const std::string o = levi::writeKit(k, false); return o == "kit1" ? "" : o; } return ""; }
// The sound of a track, knobs and all. A track that has only just been made has no line yet: it sounds as the list says
inline levi::Sound deepSound(const HeadM &m) { levi::Sound s; levi::read(s, m.deep); for (int i = 6; i < 6 + levi::KNOBS && i < (int)m.par.size(); i++) { s.v[i] = m.par[(size_t)i]; s.given[i] = true; } return s; }
inline levi::Kit deepKit(const HeadM &m) { levi::Kit k; levi::readKit(k, m.deep); for (int i = 0; i < 3 && D_DRIVE + i < (int)m.par.size(); i++) k.all[i] = m.par[(size_t)(D_DRIVE + i)]; return k; }
// A table by its name: one of ours, or one of your own (waves.h). One nobody has here is the usual one, so there is something to hear; its name stays in the line
inline std::shared_ptr<const levi::Table> tableOf(const std::string &name, int which, bool lean = false) { if (name.empty()) return nullptr; if (auto t = levi::ours(name)) return t; if (auto t = waves::table(name, lean)) return t; return which < 2 ? levi::ours(levi::USUAL_TABLE[which]) : nullptr; }
// Does A (i = 0) or B stay so low, whatever is played and whatever moves it, that it never reads anything but the richest copy of its table, and nobody bends it? Then a lean one does, of not half the size (engine/tables.h). That is so for a growl that keeps its own pitch
inline bool lowWave(const HeadM &m, const levi::Sound &s, int i) {
  using namespace levi; const int kb = i * (POSB - POSA), tune = TUNEA + kb; const auto knob = [&](int id) { return id == tune || id == WARPA || id == WARPB; }; if (s.v[A_KEYS + i * (B_ON - A_ON)] > .5f || s.v[tune] > -36 || s.v[WARPA] != 0 || s.v[WARPB] != 0) return false;
  for (int k = 0; k < s.rows; k++) if (knob(s.row[k].dst)) return false; for (auto &r : m.rides) if (!r.dev && knob(r.par)) return false; for (auto &c : m.cables) if (!c.dev && knob(c.par)) return false; return true; }
// The tables of your own that a song asks for, all made at once, side by side: whoever makes its tracks holds them until that is done
std::vector<std::shared_ptr<const levi::Table>> tablesFor(const std::map<int, HeadM> &heads);
// Whose dice its notes and strokes have. A part that was written for the song (Auto Song, a remix) has those of its name: its track gets another number whenever the song is laid out anew, and it is to be the same song. A track of your own has those of its number
inline uint32_t dieOf(const HeadM &m) { if (m.part.empty()) return 0; uint32_t h = 2166136261u; for (const unsigned char c : m.part) h = (h ^ c) * 16777619u; return h | 1u << 31; }
// What the engine is handed. whole: its knobs come along and everything stands at once, in one buffer. Nothing for a HAMMER without a kit, and for everybody else
inline Thing *deepFor(const HeadM &m, bool whole) {
  if (m.type == T_LEVIATHAN) { const levi::Sound s = deepSound(m); std::shared_ptr<const levi::Table> t[3]; uint64_t mark[3] = {0, 0, 0}; for (int i = 0; i < 3; i++) if ((t[i] = tableOf(s.tableOf(i), i, i < 2 && lowWave(m, s, i)))) mark[i] = t[i]->mark; auto *d = new LeviDeep; levi::make(*d, s, whole, t, mark); d->die = dieOf(m); return d; }
  if (m.type == T_HAMMER && !m.deep.empty()) { auto *d = new LeviDrums; levi::make(*d, deepKit(m), whole); d->die = dieOf(m); return d; } return nullptr; }
// Does it play one note at a time, and listens to the first lane alone? LEVIATHAN as its knob One Voice says; a bass as low as a bass stands is a bass
inline bool oneVoice(const HeadM &m) { return m.type == T_SERPENT || m.type == T_BREATH || m.type == T_BEHEMOTH || m.type == T_BASILISK || (m.type == T_LEVIATHAN && (int)m.par.size() > levi::ONE && m.par[(size_t)levi::ONE] > .5f); }
inline bool lowDown(const HeadM &m) { return m.type == T_SERPENT || m.type == T_BEHEMOTH || m.type == T_BASILISK || (m.type == T_LEVIATHAN && (int)m.par.size() > levi::OCTAVE && m.par[(size_t)levi::OCTAVE] < 2.5f); }
}  // namespace ch
