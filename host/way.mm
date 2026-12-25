// What happens next: how often a section plays and what follows it, as the page asks for it, as it is written down, and the way that is coming, which the page shows. How the way itself goes is in engine/song.h
#import "control.h"
#import "util.h"

namespace ch {
// ================================================================ written down
// Only what isn't as it always was: a song without a way of its own has the file it always had
NSDictionary *wayTo(NSDictionary *d, const Section &s) { if (s.plain()) return d; NSMutableDictionary *o = [d mutableCopy]; o[@"next"] = @[@(s.times), @(s.then), @(s.to), @(s.odds), @(s.other), @(s.otherTo)]; return o; }
void wayFrom(Section &s, id v) {
  NSArray *a = A(v); if (a.count != 6) return; auto kind = [&](NSUInteger i) { return (uint8_t)clampv(I(a[i]), 0, (int)NTHENS - 1); }; s.times = (uint8_t)clampv(I(a[0], 1), 0, 16); s.then = kind(1); s.odds = (uint8_t)clampv(I(a[3]), 0, 100); s.other = kind(4); s.to = s.then == TH_ONE ? std::max(0, I(a[2])) : 0; s.otherTo = s.other == TH_ONE ? std::max(0, I(a[5])) : 0;
}
NSDictionary *wayTo(NSDictionary *d, const Project &p) { if (p.way && p.dice == 1 && !p.dealt) return d; NSMutableDictionary *o = [d mutableCopy]; o[@"way"] = p.dealt ? @[@(p.way), @(p.dice), @(p.dealt)] : @[@(p.way), @(p.dice)]; return o; }
void wayFrom(Project &p, id v) { NSArray *a = A(v); if (a.count != 2 && a.count != 3) return; p.way = I(a[0], 1) != 0; p.dice = (uint32_t)clampv(I(a[1], 1), 1, 999999); p.dealt = a.count > 2 ? (uint32_t)clampv(I(a[2]), 0, 999999) : 0; }

// ================================================================ when the sections change
// The same section in an arrangement that was made anew goes on as it was told to
void waysOver(const std::vector<Section> &was, std::vector<Section> &now) { for (auto &s : now) for (auto &o : was) if (o.uid == s.uid && o.kind == s.kind && s.plain() && !std::strcmp(o.name, s.name)) { s.times = o.times; s.then = o.then; s.to = o.to; s.odds = o.odds; s.other = o.other; s.otherTo = o.otherTo; } }
// One section is gone. Who was sent there goes to another one instead (into), or simply on
void wayGone(std::vector<Section> &v, int uid, int into) { for (auto &s : v) { if (s.then == TH_ONE && s.to == uid) { s.to = into; if (!into) s.then = TH_NEXT; } if (s.other == TH_ONE && s.otherTo == uid) { s.otherTo = into; if (!into) { s.other = TH_NEXT; s.odds = 0; } } } }
void waySimple(Section &s) { const Section d; s.times = d.times; s.then = d.then; s.to = d.to; s.odds = d.odds; s.other = d.other; s.otherTo = d.otherTo; }

// In a file nobody can say that it may go on, so a section that waits for a word plays once there
void wayAlone(Project &p) { for (auto &s : p.sec) if (!s.times) s.times = 1; }

// ================================================================ what the page asks for
// For the name of a file: 45 sec, 7.5 min, 20 min
std::string minutes(double secs) { char t[32]; secs < 59.5 ? std::snprintf(t, sizeof t, "%.0f sec", secs) : std::snprintf(t, sizeof t, "%g min", std::round(secs / 6) / 10); return t; }
// A way that makes sense, for the whole song at once: what follows stays of the kind it was, so a build still ends in a drop, but every other time it is another drop
int wander(std::vector<Section> &l, uint32_t dice) {
  const int n = (int)l.size(); int did = 0; auto like = [](int k) { return k == K_BREAK ? (int)K_CALM : k; };
  for (int i = 0; i < n; i++) { std::vector<int> v; const int next = (i + 1) % n; for (int k = 0; k < n; k++) if (k != i && k != next && like(l[(size_t)k].kind) == like(l[(size_t)next].kind)) v.push_back(l[(size_t)k].uid); if (v.empty()) continue; Section &s = l[(size_t)i]; s.then = TH_NEXT; s.to = 0; s.odds = 50; s.other = TH_ONE; s.otherTo = v[std::min(v.size() - 1, (size_t)(lot(dice, (uint32_t)i, 7) * (double)v.size()))]; did++; }
  return did;
}
void Control::tellWay() { tell(@{@"t": @"way", @"on": @(P.way), @"dice": @(P.dice)}); }
bool Control::wayDo(std::shared_ptr<Client> who, NSDictionary *j, const std::string &c) {
  if (c == "then") {                         // how often a section plays, and what follows. s: which, or all: every one of them. v: as in the file. g: a drag, which is one step however long it takes
    const int s = I(j[@"s"], -1); const bool all = I(j[@"all"]); if (!all && (s < 0 || s >= (int)P.sec.size())) return true; Section z; wayFrom(z, j[@"v"]); snap(j[@"g"] ? "=" + U(j[@"g"]) : ""); for (size_t i = 0; i < P.sec.size(); i++) if (all || (int)i == s) { Section &q = P.sec[i]; q.times = z.times; q.then = z.then; q.to = z.to; q.odds = z.odds; q.other = z.other; q.otherTo = z.otherTo; } song(); mark(); tellSong();
  } else if (c == "way") {                   // on, or straight along the line, whatever the sections say
    const bool on = I(j[@"on"]); if (on == P.way) return true; snap(""); P.way = on; song(); mark(); tellWay();
  } else if (c == "dice") {                  // another number, and with that another way from here on
    const uint32_t v = (uint32_t)clampv(I(j[@"v"], 1), 1, 999999); if (v == P.dice && !P.dealt) return true; snap(""); P.dice = v; P.dealt = 0; song(); mark(); tellWay();
  } else if (c == "wander") {
    std::vector<Section> v = P.sec; const int did = ch::wander(v, P.dice); if (!did) { toast("It has only one part of every kind, so there is nowhere else to go. Duplicate a drop or a build first"); return true; } if (P.way && v == P.sec) { toast("It wanders already. Throw another number for another way"); return true; } snap(""); P.sec = v; P.way = true; song(); mark(); tellSong(); tellWay(); toast("Every other time another part of the same kind comes next. The number says which");
  } else if (c == "onward") {                // the section plays to its end, and then the way goes on
    const bool on = I(j[@"on"], 1); if (on && P.cyc) { toast("The cycle goes round until you switch it off"); return true; } if (on && !P.follow) handle(nullptr, @{@"c": @"follow", @"on": @1}); send(cmd(C_ONWARD, 0, on));
  } else if (c == "along") {                 // how long exactly a bounce or a film of the way would be that is to last about so long
    const double secs = clampv(D(j[@"secs"]), 1., WAYMOST); Project q = P; wayAlone(q); const Project w = q.along(secs); if (who) srv.text(*who, J(@{@"t": @"along", @"secs": @(secs), @"is": @(w.secsOn(0, w.total())), @"n": @(w.sec.size())}));
  } else return false;
  return true;
}

// ================================================================ in the crate, and in an evening
// A drop, as the crate counts them (Disc::drops): a cold open is a taste of one, and none itself unless there is no other
static bool dropAt(const Project &p, int i) { const Section &s = p.sec[(size_t)i]; return s.kind == K_DROP && (!Disc::taste(s.name) || std::none_of(p.sec.begin(), p.sec.end(), [](const Section &q) { return q.kind == K_DROP && !Disc::taste(q.name); })); }
// A song that goes its own way has no end, so it is counted what has been heard of it since it came in. Whoever jumps by hand has heard as much of that section as there was until then
void Control::wayTick() {
  // Another song has only just been opened, and what the engine says may still be of the one before. And one that comes in in a mix is set going before anybody can hear it, often at another place than where it will: that is no part of it, or it would give way sooner by a whole section
  if (docSeen != P.doc || gs == GS_LANDING || e->clock() < std::max(openedAt, gs == GS_BLEND ? blend_.begins() : (int64_t)0) + 3 * (int64_t)e->view.block.load()) { wayOn = WayOn(); return; }
  const Spot s = e->glance(); const int n = (int)P.sec.size(); auto len = [&](int i) { return std::max<int>(1, P.sec[(size_t)i].bars) * 4.; }; if (s.cur < 0 || s.cur >= n) return; if (wayOn.from != openedAt || wayOn.at.cur >= n || (s.path.gone < wayOn.at.gone && !running)) { wayOn = WayOn(); wayOn.from = openedAt; wayOn.at = s.path; wayOn.into = s.into; return; }
  if (!(s.path == wayOn.at) && (s.path.cur != wayOn.at.cur || s.path.gone != wayOn.at.gone || s.path.turns != wayOn.at.turns)) { const Path q = P.step(wayOn.at); wayOn.done += q.cur == s.path.cur && q.turns == s.path.turns ? len(wayOn.at.cur) : wayOn.into; if (dropAt(P, wayOn.at.cur) && !dropAt(P, s.path.cur)) wayOn.drops++; }
  wayOn.at = s.path; wayOn.into = s.into;
}
// When it gives way by itself: in so many beats, and where on its line that is. After as many drops as was set, counted from where it came in: drops that follow one another are one. Or, if it is to play to its end, when it has been on for as long as its line is.
// Never longer than twice that, or one that waits in a section until somebody lets it go on would be on for the rest of the night
std::pair<double, double> Control::wayOut() const {
  const Spot s = e->glance(); Path p = s.path; const int n = (int)P.sec.size(); if (p.cur < 0 || p.cur >= n) return {0, 0}; auto len = [&](int i) { return std::max<int>(1, P.sec[(size_t)i].bars) * 4.; }; auto drop = [&](int i) { return dropAt(P, i); }; auto top = [&](int i) { double v = 0; for (int k = 0; k < i; k++) v += len(k); return v; }; const int how = kindNow(), after = afterNow(); const bool slow = how == BL_SLOW || how == BL_BUILD; const double most = P.total() * (after ? 2 : 1), before = slow ? barsNow() * 4 : 1. / 16; int over = wayOn.drops; double x = std::max(0., len(p.cur) - s.into);
  for (int i = 0; i < 4096; i++) {
    const Path q = P.step(p); const double at = top(p.cur) + len(p.cur); if (after && how != BL_DOUBLE && drop(p.cur) && !drop(q.cur) && ++over >= after) return {x, at}; if (after && how == BL_DOUBLE) { if (drop(p.cur) && !drop(q.cur)) over++; if (!drop(p.cur) && drop(q.cur) && over >= after) return {x, top(q.cur)}; }          /* to drop two at once, the next one comes when another drop begins */
    if (wayOn.done + s.into + x >= most - 1e-3) return x > before ? std::pair{x - before, at - before} : std::pair{x, at}; x += len(q.cur); p = q; } return {x, top(p.cur)};
}
// How long the sections are that are coming, the one that plays first, for at least so many beats
std::vector<double> Control::wayAhead(double beats) const { std::vector<double> v; Path p = e->glance().path; const int n = (int)P.sec.size(); if (p.cur < 0 || p.cur >= n) return {4}; for (double x = 0; x < beats + 256; p = P.step(p)) { v.push_back(std::max<int>(1, P.sec[(size_t)p.cur].bars) * 4.); x += v.back(); } return v; }
// In an evening a record with a way of its own goes another one every time it is on. Its own number stays on the record
void Control::wayDeal(Project &n) const { if (!night.on || !n.roams()) return; const uint32_t was = n.dealt ? n.dealt : n.dice; uint32_t v = was; while (v == was) v = 1 + arc4random_uniform(9999); n.dealt = was; n.dice = v; }

// ================================================================ what is coming, sixty times a second
// How far the way has come, and who plays next, one stay after the other: which section, and how many times in a row (0: until somebody lets it go on). The first is the one that plays now. The page has nothing to work out
void Control::wayFrame(std::vector<uint8_t> &b) {
  if (P.sec.empty() || !P.roams()) return; const int n = (int)P.sec.size(); const Spot s = e->glance(); Path p = s.path; if (p.cur < 0 || p.cur >= n) return; const int to = e->view.jump.load(std::memory_order_relaxed);
  Block q(b, "WAYS"); q << (uint32_t)p.gone << (int32_t)p.turns << (int32_t)((p.on ? 1 : 0) | (P.cyc || !P.follow ? 2 : 0)) << (int32_t)WAYSEEN;
  for (int i = 0; i < WAYSEEN; i++) { const Section &c = P.sec[(size_t)p.cur]; const bool leaves = !i && to >= 0 && to < n; const double more = leaves ? e->view.jumpAt.load(std::memory_order_relaxed) - e->view.end.load(std::memory_order_relaxed) : 0; q << (int16_t)p.cur << (int16_t)(leaves || (!i && p.on) ? p.turns + 1 + (more > .01 && more < 1e9 ? (int)std::lround(more / (std::max<int>(1, c.bars) * 4.)) : 0) : p.on ? 1 : i && c.times ? std::max(1, c.times - p.turns) : c.times); constexpr auto R = std::memory_order_relaxed; p = leaves ? Path{to, e->view.turnsTo.load(R), e->view.goneTo.load(R), e->view.goingTo.load(R) != 0} : Path{follows(P.sec.data(), n, P.dice, p.gone, p.cur), 0, p.gone + 1, false}; }
}
}  // namespace ch
