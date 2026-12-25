// Control, continued: regions of notes. An instrument plays the letter each section has for it, or what lies on its track, like an audio track does (engine/lays.h). In here is what
// changes it from one to the other, and how something that is played by hand gets a region of its own.
#import "control.h"
#import "util.h"

namespace ch {
// Its patterns from I on, all of them
void Control::moreLetters(int slot) { auto i = P.heads.find(slot); if (i == P.heads.end() || slot < 0 || slot >= USERHEADS) return; Cmd c = cmd(C_MORE, slot); c.p = (Thing *)moreFor(i->second); send(c); }

bool Control::laysDo(std::shared_ptr<Client> who, NSDictionary *j, const std::string &c) {
  if (c != "regs") return false;
  // sets: h, on: 1 its own regions (list, as c: clips has them), 0 the letters of the sections again (sec: which section plays which)
  NSArray *sets = j[@"sets"] ? A(j[@"sets"]) : @[j]; std::vector<std::pair<int, NSDictionary *>> v; for (id x in sets) { const int h = I(O(x)[@"h"], -1); auto i = P.heads.find(h); if (h >= 0 && h < USERHEADS && i != P.heads.end() && canLay(i->second.type) && i->second.regs != (I(O(x)[@"on"]) != 0)) v.push_back({h, O(x)}); } if (v.empty()) return true;
  snap(U(j[@"why"])); for (auto &[h, d] : v) { HeadM &m = P.heads[h]; if (I(d[@"on"])) { m.regs = true; readClips(m, d[@"list"]); continue; }
    m.regs = false; m.clips.clear(); m.more.clear(); moreLetters(h); for (id x in A(d[@"sec"])) if (A(x).count == 2) for (auto &z : P.sec) if (z.uid == I(x[0], -1)) z.letter[h] = (int8_t)clampv(I(x[1], -1), -1, LETTERS - 1); }
  for (int s : uniqueClips()) if (std::none_of(v.begin(), v.end(), [&](auto &x) { return x.first == s; })) tellHead(s); song(); tellSong(); for (auto &[h, d] : v) tellHead(h); tellUndo(); return true;
}

// Whether a loop goes round just when its pattern does is asked of the pattern (host/lays.h, laysOf). An edit of its notes can change that: then the engine is told its regions again
void Control::layWatch() {
  for (auto &[s, m] : P.heads) { if (!m.regs) continue; uint64_t k = 0; uint32_t had = 0; for (auto &c : m.clips) if (c.loop > 0 && c.letter >= 0 && c.letter < ALL_LETTERS && !(had >> c.letter & 1)) { had |= 1u << c.letter; if (const Letter *t = m.pattern(c.letter)) k += (uint64_t)std::llround(roundOf(*t) * 4 + 1) * (0x9E3779B97F4A7C15ull * (uint64_t)(c.letter + 1)); } uint64_t &was = layRound[s]; if (was != k) { was = k; sendClips(s); } }
}
// Strip, Mutate and Break change which letter a section has. A track with regions of its own doesn't ask the sections
void Control::laysStay() { std::string one; int n = 0; for (auto &[s, m] : P.heads) if (m.regs && s < USERHEADS) { one = m.name; n++; } if (n) toast(n == 1 ? one + " has regions of its own, so it stays as it is" : std::to_string(n) + " tracks have regions of their own, so they stay as they are"); }

// ---------------------------------------------------------------- played by hand
// As the song has it on this side: a region that has only just been made isn't playing yet
void Control::layUnder(int h, double beat, int &l, double &org) const {
  l = -1; auto i = P.heads.find(h); if (i == P.heads.end() || !i->second.regs || P.sec.empty()) return; const double start = e->view.start.load(), line = P.startOf(P.sec[(size_t)clampv(e->view.cur.load(), 0, (int)P.sec.size() - 1)].uid), p = line + beat - start; org = start;          /* where nothing lies: bars as the ruler has them */
  for (auto &y : laysOf(P, i->second)) if (p >= y.at - 1e-6 && p < y.end - 1e-6) { l = y.letter; org = start + (y.org - line); }
}
int Control::layFree(int h) const {
  auto i = P.heads.find(h); if (i == P.heads.end()) return -1; const HeadM &m = i->second; for (int l = 0; l < m.patterns(); l++) if (noNotes(*m.pattern(l)) && std::none_of(m.clips.begin(), m.clips.end(), [&](const ClipM &c) { return c.letter == l; })) return l; return m.patterns() < ALL_LETTERS ? m.patterns() : -1;
}
// Nothing lies where somebody plays while it is recorded: a region of up to four bars, from the start of that bar, or from where the last one ends. A key half a beat before a bar line means that bar
void Control::layNew(int h, double beat, int &l, double &org) {
  l = -1; HeadM &m = P.heads[h]; const double start = e->view.start.load(), line = P.startOf(P.sec[(size_t)cur()].uid), p = clampv(line + beat - start, 0., std::max(0., P.total() - 1. / 16)); double bar = std::min(std::floor((p + .5) / 4) * 4, P.total() - 4)          /* or the last one: behind it there is none */, to = std::min(bar + 16, P.total()), from = bar;
  for (auto &y : laysOf(P, m)) { if (y.end <= p + 1e-6 && y.end > from) from = y.end; if (y.at > p - 1e-6 && y.at < to) to = y.at; } auto no = [&](const std::string &why) { if (nowS() - restedAt > 3) { restedAt = nowS(); toast(why, true); } }; if (to - from < 1. / 8) return no("There is no room for a region here");
  const int free = layFree(h); if (free < 0) return no("All 26 patterns of " + m.name + " have something in them. Clear one, and it can be recorded into");
  if (!takeSnapped || takeSteps != steps) { snap(""); takeSnapped = true; takeSteps = steps; tellUndo(); } l = free; Letter t; for (Lane &n : t.lane) n.len = (uint8_t)clampv((int)std::lrint(std::ceil((to - bar) / 4 - 1e-6) * 16), 16, STEPS); m.pat(l) = t;
  const auto k = P.markOf(from, false); ClipM c; c.id = nextClip(); c.sec = k.uid; c.at = k.off; c.len = to - from; c.off = from - bar; c.bpm = 60; c.letter = l; m.clips.push_back(c); letters(h); sendClips(h); tellHead(h); org = start + (bar - line);
}
// What was just played becomes a region where it was played, as long as its pattern, and it wins over what lies there: from the bar line if all of it lies in it then, else from the beat or the step of its first note, so
// what came ahead of a bar comes ahead of it here as well. A note counts from the step it was meant for (played.h): a hair before the bar is on it. If it was played over a region, that one plays the pattern with the
// new notes in it from now on (add). While the song stands still it begins with the bar of the playhead
void Control::layKept(int h, int l, const Phrase &p, const std::vector<PlayedKey> &keys, bool add) {
  HeadM &m = P.heads[h]; const PlayedKey &last = keys.back(); const double round = p.steps * STEP_BEATS, beat = e->view.beat.load(), here = P.startOf(P.sec[(size_t)cur()].uid) + beat - e->view.start.load(), org = last.free ? -1e9 : here - beat + last.org; double lo = here, hi = here;
  if (!last.free) { lo = 1e18; hi = -1e18; for (auto &q : p.hit) { const double k = q.k + p.steps * std::round(((keys[q.i].at - last.org) / STEP_BEATS - q.k) / p.steps); lo = std::min(lo, org + k * STEP_BEATS); hi = std::max(hi, org + k * STEP_BEATS); } }
  if (add) for (auto &c : m.clips) { double n = 0; const double s0 = P.startOf(c.sec, &n); if (c.letter == last.l && s0 >= 0 && !c.mute && !c.lock && lo >= s0 + c.at - 1e-6 && lo < s0 + c.at + c.len - 1e-6) { c.letter = l; sendClips(h); return; } }
  double a = 0; for (const double g : {4., 1., STEP_BEATS}) { a = std::floor(lo / g + 1e-6) * g; if (hi < a + round - 1e-6) break; } a = clampv(a, 0., std::max(0., P.total() - 4)); const double b = std::min(a + round, P.total()); std::vector<ClipM> v; auto put = [&](ClipM c, double from, double to, double off, double loop, bool fresh) { if (to - from < 1e-5) return; const auto k = P.markOf(from, false); if (fresh) c.id = 0; c.sec = k.uid; c.at = k.off; c.len = to - from; c.off = off; c.loop = to - from > loop + 1e-5 ? loop : 0; v.push_back(c); };
  const auto room = openIn(P, m.clips, a, b);          // a locked region stays as it is, and what was played goes around it
  if (room.empty()) return toast("A locked region lies there. What you played is in pattern " + std::string(1, char('A' + l)) + ", for any other region of " + m.name, true);
  for (auto &c : m.clips) { const double s0 = P.startOf(c.sec), x = s0 + c.at, y = x + c.len; if (c.lock || s0 < 0 || y <= a + 1e-6 || x >= b - 1e-6) { v.push_back(c); continue; } const bool left = x < a - 1e-6; if (left) put(c, x, a, c.off, c.loop, false); if (y <= b + 1e-6) continue;
    if (c.loop <= 0) { put(c, b, y, c.off + b - x, 0, left); continue; } const double into = std::fmod(b - x, c.loop), rest = into < 1e-5 ? 0 : std::min(c.loop - into, y - b); put(c, b, b + rest, c.off + into, 0, left); put(c, b + rest, y, c.off, c.loop, true); }          // one that goes round: the rest of the round it is cut in, and then the others
  ClipM c; c.bpm = 60; c.letter = l; double off = org < -1e8 ? 0 : std::fmod(a - org, round); if (off < -1e-6) off += round; for (auto [p, q] : room) put(c, p, q, std::fmod(std::max(0., off) + p - a, round), 0, true); m.clips = v; for (int s : uniqueClips()) if (s != h) tellHead(s); sendClips(h);
}
}  // namespace ch
