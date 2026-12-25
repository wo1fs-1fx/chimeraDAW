// The looks of a track: its color, its icon, and whether it is out of sight. The page knows what they are called and how they are drawn (web/js/swatch.js); the song only keeps them. None of it is heard, and none of it counts as a change to
// what Auto Song or a remix has made. Each is one step of Undo, and trying one after the other is one step as well.
#import "control.h"
#import "util.h"

namespace ch {
// {c: 'tint', list: [the tracks] or h: one, and any of: ink (-1: the one that goes with it), sign ('': likewise), hide (0, 1)}
bool Control::tintDo(NSDictionary *j, const std::string &c) {
  if (c != "tint") return false; std::set<int> l; for (id x in A(j[@"list"])) l.insert(I(x, -1)); if (l.empty()) l.insert(I(j[@"h"], -1)); std::erase_if(l, [&](int s) { return s < 0 || s >= USERHEADS || !P.heads.count(s); }); if (l.empty() || (!j[@"ink"] && !j[@"sign"] && !j[@"hide"])) return true;
  std::string of; for (int s : l) of += " " + std::to_string(s); snap((j[@"ink"] ? "ink" : j[@"sign"] ? "sign" : "hide") + of); for (int s : l) { HeadM &m = P.heads[s]; if (j[@"ink"]) m.ink = clampv(I(j[@"ink"], -1), -1, 63); if (j[@"sign"]) m.sign = cut(U(j[@"sign"]), 16); if (j[@"hide"]) m.hide = I(j[@"hide"]); tellHead(s); } mark(); return true;
}
}  // namespace ch
