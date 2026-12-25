// Whether a track has anything to say in a part of the song, worked out from the song alone, before a sound is made: its steps where the engine strikes them (engine/seq.h, and Engine::notes for one that is held when it begins), its regions the way one goes on over the other, the risers and hits
// between the sections. What hangs on chance counts as heard, so what is called silent here is silent. host/missing.mm says it before anything is written; tests/silent.mjs holds it against what is written then.
#pragma once
#include <memory>
#include <unistd.h>
#include "lays.h"

namespace ch {
using Stretch = std::pair<double, double>;          // from one beat of the line to another
// What is played of the line: one stretch, or, if the song goes its own way for so many seconds, every section it comes to
inline std::vector<Stretch> playedIn(const Project &p, double a, double b, double way) {
  if (way <= 0) return {{a, b}}; std::set<int> been; std::vector<Stretch> v; for (auto &s : p.along(way).sec) if (been.insert(s.uid).second) { double n = 0; const double at = p.startOf(s.uid, &n); v.push_back({at, at + n}); } return v;
}
// Is its fader all the way down there, and nothing moves it? A lane is asked where it runs, not where the fader stands
inline bool fallen(const Project &p, const HeadM &m, const std::vector<Stretch> &in) {
  const TypeInfo *t = typeInfo(m.type); if (m.par.empty() || std::any_of(m.cables.begin(), m.cables.end(), [](const CableM &c) { return c.src >= 0 && !c.dev && c.par == P_LEVEL; })) return false; RideSet q;
  for (auto &r : m.rides) if (r.on && !r.dev && r.par == P_LEVEL && q.pt.empty()) q.pt = lineOf(p, r); if (q.pt.empty()) return m.par[P_LEVEL] <= -59.5f; const RideLane l{0, P_LEVEL, 0, (int)q.pt.size()}; auto up = [&](float v) { return t ? denormOf(t->spec[P_LEVEL], v) > -59.5f : v > .0076f; };          // a plug-in has the same fader as everybody else
  return std::none_of(in.begin(), in.end(), [&](const Stretch &x) { return up(q.at(l, x.first)) || up(q.at(l, x.second - .001)) || std::any_of(q.pt.begin(), q.pt.end(), [&](const RidePt &y) { return y.at > x.first && y.at < x.second - .001 && up(y.v); }); });
}
// Which lanes of a pattern are struck between two beats, a bit for each. l: where it lies (lays.h). all: those that are muted as well
inline uint8_t struckIn(const HeadM &m, const Letter &was, const Lay &l, double a, double b, float swing, bool all) {
  const double x = std::max(a, l.at), y = std::min(b, l.end); uint8_t on = 0; if (y <= x + 1e-9) return 0; const bool kit = hasPads(m.type), tunes = !kit && m.type != T_LOOP && m.type != T_OMEN; Letter t = was; for (Lane &w : t.lane) { if (all) w.mute = 0; for (Step &s : w.s) { if (!s.chance || !s.vel) s.on = 0; s.chance = 100; } }
  SeqCtx c{l.org, swing, .5f, 0, 0, 0, l.last(), 0, l.first()}; auto ask = [&](double from, double to, auto say) { if (tunes && !m.play.idle()) playedBetween(t, from, to, c, m.play, say); else hitsBetween(t, from, to, c, say); };
  ask(x, y, [&](const Ev &e) { on |= (uint8_t)(1 << (e.lane & 7)); }); if (x <= l.org + 1e-6 || m.type == T_LOOP || m.type == T_OMEN) return on;
  // It begins in the middle: what was struck before and is still held sounds for the rest of its length. A pad counts if it lasts as long as its note, or goes with the tempo
  auto lasts = [&](const Ev &e) { if (!kit) return (double)e.gate; const PadM &q = m.pads[(size_t)(e.lane & 7)]; if (q.file.empty() || (m.type != T_MAW && q.from == PF_OWN) || (q.sync == SY_OFF && q.mode == PD_ONCE)) return 0.; return q.mode != PD_ONCE ? (double)e.gate : q.b > q.a ? (q.b - q.a) * q.bpm / 60 : 1e9; }; bool held[LANES] = {false}; double last[LANES]; std::fill_n(last, LANES, -1e30);
  c.last = 1e18; ask(std::max(l.org, x - (kit ? 128 : m.play.arp && tunes ? beatsOf(m.play.rate) * 2.6 + .2 : 16.5)), x - 1e-6, [&](const Ev &e) { const int k = e.lane & 7; const bool more = lasts(e) - (x - e.beat) >= .06; if (!kit) held[k] |= more; else if (e.beat >= last[k]) { last[k] = e.beat; held[k] = more; } }); for (int k = 0; k < LANES; k++) if (held[k]) on |= (uint8_t)(1 << k); return on;
}
// 1: it plays something there, or may. 0: it has nothing to play. -1: what it has is muted. -2: the sounds of it are gone. gone: is this one? here: those of them it would have played there
inline int playsIn(const Project &p, int slot, const HeadM &m, const std::vector<Stretch> &in, const std::function<bool(const std::string &)> &gone, std::set<std::string> &here) {
  bool on = false, off = false, lost = false; auto meets = [&](double a, double b) { return std::any_of(in.begin(), in.end(), [&](const Stretch &x) { return a < x.second - 1e-9 && b > x.first + 1e-9; }); }; auto begins = [&](double a) { return std::any_of(in.begin(), in.end(), [&](const Stretch &x) { return a >= x.first - 1e-9 && a < x.second - 1e-9; }); };
  if (laysOut(m)) for (auto &c : m.clips) { double n = 0; const double s0 = p.startOf(c.sec, &n); off |= (c.mute || c.gain <= (m.regs ? -100 : -59.5f)) && s0 >= 0 && c.at < n - 1e-9 && meets(s0 + c.at, s0 + c.at + c.len); }
  if (m.type == T_TRACK) {                   // the regions as the engine gets them (clipsFor), but with an empty sound for every file. One whose file is gone isn't there at all, and the one before it goes on
    std::map<const Sample *, std::string> of; std::map<std::string, std::shared_ptr<Sample>> all; bool bare = false; const GetSample get = [&](const std::string &f) -> std::shared_ptr<Sample> { if (bare && gone(f)) return nullptr; auto &s = all[f]; if (!s) { s = std::make_shared<Sample>(); of[s.get()] = f; } return s; };
    for (;; bare = true) { const std::unique_ptr<ClipSet> q(clipsFor(p, m, get, 48000)); for (auto &c : q->c) if (c.gain > 0 && meets(c.at, c.end)) { const std::string &f = of[c.s]; if (gone(f)) { lost = true; here.insert(f); } else on = true; } if (bare || !lost) break; }
    return on ? 1 : lost ? -2 : off ? -1 : 0; }
  if (m.type == T_OMEN && m.par.size() > O_AUTO && m.par[O_AUTO] > .5f) { const bool first = std::none_of(p.heads.begin(), p.heads.end(), [&](auto &q) { return q.first < slot && q.second.type == T_OMEN; });          // the risers before a section come from the first OMEN
    for (auto &z : p.sec) { double n = 0; const double s0 = p.startOf(z.uid, &n); if ((z.omen & ~(LEAD_RISER | LEAD_ROLL | LEAD_REV) && z.letter[slot] >= 0 && begins(s0)) || (first && z.omen & (LEAD_RISER | LEAD_ROLL | LEAD_REV) && begins(s0 + n - std::min<double>(m.par[O_LENGTH], n)))) return 1; } }
  if (m.type == T_LOOP && (m.sample.empty() || access(m.sample.c_str(), R_OK))) return m.sample.empty() ? 0 : -2;
  for (const Lay &l : playedOn(p, slot, m)) if (const Letter *t = m.pattern(l.letter); t && l.vel > 0) for (auto [a, b] : in) {
    if (l.at >= b - 1e-9 || l.end <= a + 1e-9) continue; if (m.type == T_PLUGIN) return 1;          /* it may play without a note */ const uint8_t now = struckIn(m, *t, l, a, b, p.swing, false), ever = std::any_of(t->lane, t->lane + LANES, [](const Lane &w) { return w.mute; }) ? struckIn(m, *t, l, a, b, p.swing, true) : now;
    for (int i = 0; i < LANES; i++) if (ever >> i & 1) { const PadM *q = hasPads(m.type) ? &m.pads[(size_t)i] : nullptr; const bool maw = m.type == T_MAW; if (!(now >> i & 1) || (q && (q->mute || q->gain <= -59.5f))) off = true; else if (q && maw && q->file.empty()) continue; else if (q && !q->file.empty() && (maw || q->from != PF_OWN) && gone(q->file)) { here.insert(q->file); (maw ? lost : on) = true; /* a drum whose sound is gone is the one that is built in */ } else on = true; } }
  return on ? 1 : lost ? -2 : off ? -1 : 0;
}
}  // namespace ch
