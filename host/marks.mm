// Control, continued: markers, the places along a song that have a name. One is held by the section it lies in, as a region is: it goes along when that is moved, and is gone with it.
#import "control.h"
#import "util.h"

namespace ch {
NSArray *marksJson(const Project &p) { NSMutableArray *a = [NSMutableArray new]; for (auto &m : p.markers) { NSDictionary *d = @{@"id": @(m.id), @"s": @(m.sec), @"at": @(m.at), @"name": N(m.name)}; if (m.newer.any()) { NSMutableDictionary *q = [d mutableCopy]; q[@"~"] = ticketOf(m.newer); d = q; } [a addObject:d]; } return a; }
std::vector<MarkerM> marksFrom(id list) {
  std::vector<MarkerM> v; int most = 0; for (id x in A(list)) { NSDictionary *d = O(x); MarkerM m; m.id = I(d[@"id"]); m.sec = I(d[@"s"]); m.at = clampv(D(d[@"at"]), 0., 1024.); m.name = cut(U(d[@"name"]), 160); for (char &c : m.name) if ((unsigned char)c < 32) c = ' '; if (m.sec <= 0 || m.name.empty()) continue; m.newer = newerOf(d, W_MARK); most = std::max(most, m.id); v.push_back(m); if (v.size() >= 500) break; }
  std::set<int> seen; for (auto &m : v) if (m.id <= 0 || !seen.insert(m.id).second) seen.insert(m.id = ++most); return v;          // each has a number of its own, whoever wrote them down
}
// Other sections lie there now. A marker whose own is gone stays in its bar, if the song still has that one. by: how many beats there are now where there was one
void marksOver(Project &n, const Project &old, double by) {
  std::vector<MarkerM> v; const double all = n.total(); for (auto m : n.markers) { if (n.startOf(m.sec) < 0) { const double a = old.startOf(m.sec), p = onStep(a + m.at, (a + m.at) * by); if (a < 0 || p > all - 1e-6) continue; const auto k = n.markOf(p, false); m.sec = k.uid; m.at = k.off; } v.push_back(m); } n.markers = v;
}
// All of them at once, as the window has them now. One step of Undo
bool Control::marksDo(NSDictionary *j, const std::string &c) {
  if (c != "markers") return false; const std::vector<MarkerM> v = marksFrom(j[@"list"]); if (v == P.markers) { if (A(j[@"list"]).count != v.size()) tellSong(); /* some of them can't be kept, and the window has to know */ return true; }
  snap(U(j[@"why"])); P.markers = v; mark(); tellSong(); tellUndo(); return true;
}
}  // namespace ch
