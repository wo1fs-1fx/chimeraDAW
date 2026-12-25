// The words of the Undo History (history.mm) for what came with 0.14: takes, locks and names of regions, regions of notes, markers, the way through the sections, and in a remix a second recipe, two throats and the drums in pieces.
// Each of these is given what it was before and what it is now, and gives nothing back if it was something else that changed. tests/words.mjs does every edit there is and reads its line.
#pragma once
#import "control.h"
#import "util.h"

namespace ch {
// What a plug-in is set to is asked of it now and then (capture), and it needn't put it in the same words twice. It is looked at only if nothing else is different, or moving a fader would be called the sound of two tracks. True: some say it in other words now, and q has them
static bool sameWords(const Project &a, const Project &b, Project *q) {
  bool any = false; for (auto &[s, y] : b.heads) { const auto i = a.heads.find(s); if (i == a.heads.end()) continue; const HeadM &x = i->second; auto one = [&](const PluginInfo &p, const PluginInfo &n, auto at) { if (p.sub != n.sub || p.man != n.man || p.state == n.state) return; any = true; if (q) at(q->heads[s]).state = n.state; };
    one(x.au, y.au, [](HeadM &m) -> PluginInfo & { return m.au; }); one(x.insert, y.insert, [](HeadM &m) -> PluginInfo & { return m.insert; }); for (size_t k = 0; k < x.plugs.size() && k < y.plugs.size(); k++) one(x.plugs[k].au, y.plugs[k].au, [k](HeadM &m) -> PluginInfo & { return m.plugs[k].au; }); }
  return any;
}
using WasNow = std::pair<ClipM, ClipM>;
// Which take is heard, or that there is one more or less of them. of: " of VOICE". A flattened region has another file and another level as well, so this is asked first
static std::string takeWords(const std::vector<WasNow> &v, const std::string &of) {
  for (auto &[x, y] : v) { if (x.tk == y.tk || (x.tk && y.tk && *x.tk == *y.tk)) continue; if (!y.tk) return "Flattened the takes" + of; if (!x.tk) return "Laid takes over a region" + of; const size_t m = x.tk->all.size(), n = y.tk->all.size(); if (n > m) return "Added a take" + of; if (n < m) return (m - n > 1 ? "Deleted takes" : "Deleted a take") + of; if (!(x.tk->comp == y.tk->comp)) return "Chose takes" + of; for (size_t i = 0; i < n; i++) if (x.tk->all[i].name != y.tk->all[i].name) return "Renamed a take" + of; for (size_t i = 0; i < n; i++) if (x.tk->all[i].gain != y.tk->all[i].gain) return "Level of a take" + of; return "Changed the takes" + of; }
  return "";
}
// Regions that lie where they lay, are as long and as loud as they were: their lock, their name, the pattern they play, the sound in them, how they follow the tempo
static std::string regionRest(const std::vector<WasNow> &v, const std::string &of) {
  size_t shut = 0, open = 0, named = 0, pat = 0, file = 0, flex = 0, pace = 0; const ClipM *one = nullptr; for (auto &[x, y] : v) { one = &y; if (x.lock != y.lock) (y.lock ? shut : open)++; else if (x.letter != y.letter) pat++; else if (x.file != y.file) file++; else if (x.name != y.name) named++; else if (x.sync != y.sync) flex++; else if (x.bpm != y.bpm) pace++; }
  auto n = [&](size_t k) { return (k == 1 ? std::string("a region") : std::to_string(k) + " regions") + of; }; if (!one) return ""; if (shut) return "Locked " + n(shut); if (open) return "Unlocked " + n(open); if (pat) return pat == 1 ? "A region" + of + " plays pattern " + (char)('A' + one->letter) : "Other patterns in " + n(pat); if (file) return "Another sound in " + n(file); if (named) return named == 1 && !one->name.empty() ? "Renamed a region" + of + " to " + cut(one->name, 32) : "Renamed " + n(named); if (flex) return "Flex & Follow of " + n(flex); return pace ? "File tempo of " + n(pace) : "";
}
// Two made one: what is gone lay right behind one that is longer now, and that one ends where it ended. a, b: the songs
static bool joined(const Project &a, const Project &b, const HeadM &x, const HeadM &y) {
  auto at = [](const Project &p, const ClipM &c) { const double s = p.startOf(c.sec); return s < 0 ? -1e9 : s + c.at; }; bool any = false;
  for (auto &c : x.clips) { if (std::any_of(y.clips.begin(), y.clips.end(), [&](const ClipM &q) { return q.id == c.id; })) continue; const double p = at(a, c), e = p + c.len; if (std::none_of(y.clips.begin(), y.clips.end(), [&](const ClipM &q) { const double s = at(b, q); const auto w = std::find_if(x.clips.begin(), x.clips.end(), [&](const ClipM &o) { return o.id == q.id; }); return s <= p + 1e-6 && s + q.len >= e - 1e-6 && (w == x.clips.end() || w->len < q.len - 1e-6); })) return false; any = true; }
  return any;
}
static std::string markerWords(const std::vector<MarkerM> &a, const std::vector<MarkerM> &b) {
  auto in = [](const std::vector<MarkerM> &l, int id) -> const MarkerM * { for (auto &m : l) if (m.id == id) return &m; return nullptr; }; const MarkerM *more = nullptr, *less = nullptr, *was = nullptr, *now = nullptr; size_t m = 0, n = 0, moved = 0, named = 0;
  for (auto &q : b) if (const MarkerM *w = in(a, q.id); !w) { more = &q; m++; } else if (!(*w == q)) { was = w; now = &q; (w->name != q.name ? named : moved)++; } for (auto &q : a) if (!in(b, q.id)) { less = &q; n++; } auto one = [](const MarkerM *q) { return q->name.empty() ? std::string("a marker") : "the marker " + q->name; };
  if (n && !m) return b.empty() && n > 1 ? "Deleted all markers" : n > 1 ? "Deleted " + std::to_string(n) + " markers" : "Deleted " + one(less); if (m && !n) return m > 1 ? "Added " + std::to_string(m) + " markers" : "Added " + one(more); if (m || n) return "Changed the markers"; if (named) return named == 1 && !moved ? "Renamed " + one(was) + " to " + now->name : "Changed the markers"; return moved > 1 ? "Moved " + std::to_string(moved) + " markers" : moved ? "Moved " + one(now) : "";
}
// How often a section plays and what follows it. n: in how many of them that is different, and nothing else is
static std::string wayWords(const std::vector<Section> &a, const std::vector<Section> &b) {
  if (a.size() != b.size()) return ""; int n = 0; bool only = true; const Section *y = nullptr; for (size_t i = 0; i < b.size(); i++) { if (a[i] == b[i]) continue; Section q = a[i]; const Section &t = b[i]; const bool times = q.times != t.times; q.times = t.times; only &= times && q == t; q.then = t.then; q.to = t.to; q.odds = t.odds; q.other = t.other; q.otherTo = t.otherTo; if (!(q == t)) return ""; y = &t; n++; }
  if (!n) return ""; const std::string who = n == 1 ? std::string(y->name) : n == (int)b.size() ? "each section" : std::to_string(n) + " sections"; if (!only) return "What comes after " + who; return n > 1 ? "How often sections play" : who + (y->times == 0 ? " plays until you go on" : y->times == 1 ? " plays once" : y->times == 2 ? " plays twice" : " plays " + std::to_string(y->times) + " times");
}
// Only how they feel, all of them: the eight dials of the Board
static bool onlyFeel(const std::vector<Section> &a, const std::vector<Section> &b) { for (size_t i = 0; i < a.size() && i < b.size(); i++) { Section q = a[i]; std::memcpy(q.mac, b[i].mac, sizeof q.mac); std::memcpy(q.end, b[i].end, sizeof q.end); if (!(q == b[i])) return false; } return a.size() == b.size(); }

// The track that has another place among the others: without it they are all in the same order as before. -1: none has, -2: more than one. ord: -1 is the order they were added in. When two neighbours change places it is one or the other, and nobody can tell
static int whoMoved(const std::map<int, HeadM> &a, const std::map<int, HeadM> &b) {
  auto row = [](const std::map<int, HeadM> &l, const std::map<int, HeadM> &o) { std::vector<std::pair<float, int>> v; for (auto &[s, m] : l) if (s < USERHEADS && o.count(s)) v.push_back({m.ord >= 0 ? m.ord : (float)s, s}); std::sort(v.begin(), v.end()); std::vector<int> r; for (auto &q : v) r.push_back(q.second); return r; };
  const auto x = row(a, b), y = row(b, a); if (x == y) return -1; for (int s : y) { auto p = x, q = y; std::erase(p, s); std::erase(q, s); if (p == q) return s; } return -2;
}

// A remix with the same recipe, the same version and the same dice. x, y: what the page wrote down of it (web/js/remix.js), body: the stems of the song, for their names. In curly brackets again what the page knows better (web/js/history.js)
static std::string remixWords(NSDictionary *x, NSDictionary *y, NSDictionary *body) {
  auto same = [&](NSString *k) { id p = x[k], q = y[k]; return p == q || [p isEqual:q] || (!p && [q respondsToSelector:@selector(count)] && ![q count]) || (!q && [p respondsToSelector:@selector(count)] && ![p count]); }; auto stem = [&](NSString *p) { for (id s in A(body[@"stems"])) if ([U(O(s)[@"p"]).c_str() ? N(U(O(s)[@"p"])) : @"" isEqual:p] && !U(O(s)[@"n"]).empty()) return cut(U(O(s)[@"n"]), 24); return std::string("A stem"); };
  auto odd = [&](NSString *k) { NSMutableArray *l = [NSMutableArray new]; NSDictionary *p = O(x[k]), *q = O(y[k]); for (NSString *s in q) if (![p[s] isEqual:q[s]]) [l addObject:s]; for (NSString *s in p) if (!q[s]) [l addObject:s]; return l; }; const std::string key = cut(U(y[@"key"]), 24);
  if (!same(@"two")) { NSDictionary *p = O(x[@"two"]), *q = O(y[@"two"]); const std::string k = cut(U(q[@"key"]), 24); if (k.empty()) return "Only {rx:" + key + "} again"; return k == U(p[@"key"]) && U(p[@"how"]) == U(q[@"how"]) ? "Another take of {rx:" + k + "}" : "{rx:" + key + "}, and {rx:" + k + "} {how:" + cut(U(q[@"how"]), 12) + "}"; }
  if (!same(@"duo")) { NSArray *l = odd(@"duo"); id s = l.firstObject, p = O(x[@"duo"])[s], q = O(y[@"duo"])[s]; if (!q) return "One throat again"; return A(p).count && A(q).count && [A(p)[0] isEqual:A(q)[0]] ? "Two Throats: how much of each" : "Two Throats: {duo:" + cut(U(A(q).firstObject), 12) + "}"; }
  if (!same(@"bits")) { id q = O(y[@"bits"])[[odd(@"bits") firstObject]]; return q ? "Drums in pieces: {bits:" + cut(U(A(q).firstObject), 8) + "}" : "The drums in one piece again"; }
  if (!same(@"as")) { NSArray *l = odd(@"as"); if (l.count > 1) return "Who says " + std::to_string(l.count) + " stems"; id q = O(y[@"as"])[l.firstObject]; return stem(l.firstObject) + (q ? ": {as:" + cut(U(A(q).firstObject), 16) + "}" : ": its own voice again"); }
  if (!same(@"do")) { NSArray *l = odd(@"do"); return l.count > 1 ? "What " + std::to_string(l.count) + " stems do" : stem(l.firstObject) + ": {do:" + cut(U(O(y[@"do"])[l.firstObject]), 12) + "}"; }
  if (!same(@"hold")) { auto held = [](NSDictionary *d) { int n = 0; for (id v in O(d[@"hold"]).allValues) n += A(v).count > 1 && I(A(v)[1]); return n; }; const int m = held(x), n = held(y); return n > m ? "Held a part of the remix" : n < m ? "Let go of a part of the remix" : ""; }
  if (!same(@"side")) return D(y[@"side"]) == 0 ? "The song and our band, both as loud as they were made" : D(y[@"side"]) < D(x[@"side"]) ? "More of the song" : "More of our band"; if (!same(@"semis")) { const int n = I(y[@"semis"]); return std::string("Key of the remix: ") + (n > 0 ? "+" : "") + std::to_string(n); } if (!same(@"bpm") || !same(@"tape") || !same(@"feel")) return "Tempo of the remix"; if (!same(@"cut")) return "Chop of the remix"; if (!same(@"mut")) return "Mutation of the remix"; if (!same(@"hook")) return "Where its drops are taken from"; if (!same(@"form") || !same(@"like")) return "How the remix is laid out"; if (!same(@"mix")) return U(A(y[@"mix"]).firstObject).empty() ? "" : "On the way to {rx:" + cut(U(A(y[@"mix"]).firstObject), 24) + "}"; return "";
}
}  // namespace ch
