// The nodes on the board, as the interface asks for them and as the engine wants them: each one's settings and journey, and where every
// module stands.
#import "control.h"
#import "util.h"

namespace ch {
static const float TONES[NKINDS] = {.35f, .3f, .5f, .5f, .5f, .2f, .2f, .667f, .5f, .4f, .6f, .5f, .5f, .667f, .667f, .5f};
static double round3(double v) { return std::round(v * 1000) / 1000; }
NSArray *nodesJson(const Project &p) {
  NSMutableArray *a = [NSMutableArray new]; for (auto &n : p.nodes) { NSMutableDictionary *d = [@{@"id": @(n.id), @"kind": @(n.kind), @"move": @(n.move), @"on": @(n.on), @"x": @(round3(n.x)), @"y": @(round3(n.y)), @"r": @(round3(n.r)), @"amt": @(round3(n.amt)), @"tone": @(round3(n.tone)), @"size": @(round3(n.size)), @"ang": @(round3(n.ang)), @"beats": @(round3(n.beats)), @"pulse": @(round3(n.pulse))} mutableCopy]; if (!n.path.empty()) { NSMutableArray *q = [NSMutableArray new]; for (auto &[x, y] : n.path) [q addObject:@[@(std::round(x * 10) / 10), @(std::round(y * 10) / 10)]]; d[@"path"] = q; } [a addObject:d]; } return a;
}
// What is said is taken over, the rest stays as it was
static void readNode(NodeM &n, NSDictionary *d) {
  auto num = [&](NSString *k, float was, double lo, double hi) { return (float)clampv(D(d[k], was), lo, hi); }; n.kind = clampv(I(d[@"kind"], n.kind), 0, NKINDS - 1); n.move = clampv(I(d[@"move"], n.move), 0, NMOVES - 1); n.on = I(d[@"on"], n.on); n.x = num(@"x", n.x, -2e4, 2e4); n.y = num(@"y", n.y, -2e4, 2e4); n.r = num(@"r", n.r, 30, 1600); n.amt = num(@"amt", n.amt, 0, 1); n.tone = num(@"tone", n.tone, 0, 1); n.size = num(@"size", n.size, 0, 2000); n.ang = num(@"ang", n.ang, -100, 100); n.beats = num(@"beats", n.beats, .25, 256); n.pulse = num(@"pulse", n.pulse, 0, 1);
  if ([d[@"path"] isKindOfClass:NSArray.class]) { n.path.clear(); for (id q in d[@"path"]) if ([q isKindOfClass:NSArray.class] && [q count] == 2 && n.path.size() < NPATH) n.path.push_back({(float)clampv(D(q[0]), -2e4, 2e4), (float)clampv(D(q[1]), -2e4, 2e4)}); } if (n.move == MV_PATH && n.path.size() < 2) n.move = MV_STILL;
}
void readNodes(NSArray *a, Project &p) { p.nodes.clear(); std::set<int> ids; int most = 0; for (id x in A(a)) if ([x isKindOfClass:NSDictionary.class] && p.nodes.size() < MAXNODES && nodeKnown(x)) { NodeM n; readNode(n, x); n.newer = newerOf(x, W_NODE); n.id = clampv(I(x[@"id"]), 0, 1 << 20); p.nodes.push_back(n); most = std::max(most, n.id); } for (auto &n : p.nodes) if (n.id <= 0 || !ids.insert(n.id).second) { n.id = ++most; ids.insert(n.id); } }

// Where every module stands: where you put it, or in rows from the left. The same sums as seats() in web/js/board.js
std::map<int, std::pair<float, float>> seatsOf(const Project &p) {
  constexpr float GX = 58, GY = 44; std::vector<int> u; for (auto &[s, m] : p.heads) if (s < USERHEADS) u.push_back(s); std::sort(u.begin(), u.end()); const int rows = u.size() > 24 ? 5 : u.size() > 12 ? 4 : 3; std::map<int, std::pair<float, float>> o;
  for (size_t i = 0; i < u.size(); i++) { const HeadM &m = p.heads.at(u[i]); o[u[i]] = m.x >= 0 ? std::make_pair(m.x, m.y) : std::make_pair((float)((int)i / rows) * (SEAT_W + GX), (float)((int)i % rows) * (SEAT_H + GY)); }
  const float fx = std::max(1, (int)((u.size() + (size_t)rows - 1) / (size_t)rows)) * (SEAT_W + GX) + 22; o[H_ECHO] = {fx, 0}; o[H_SPACE] = {fx, SEAT_H + GY}; o[H_GLITCH] = {fx + SEAT_W + GX, 0}; o[H_OUT] = {fx + SEAT_W + GX, SEAT_H + GY}; o[H_A] = {fx + 2 * (SEAT_W + GX), 0}; o[H_B] = {fx + 2 * (SEAT_W + GX), SEAT_H + GY}; for (auto &[s, m] : p.heads) if (s >= USERHEADS && m.x >= 0) o[s] = {m.x, m.y}; return o;
}
static Node nodeOf(const NodeM &m) { Node n; n.id = m.id; n.kind = (uint8_t)m.kind; n.move = (uint8_t)m.move; n.on = m.on; n.x = m.x; n.y = m.y; n.r = m.r; n.amt = m.amt; n.tone = m.tone; n.size = m.size; n.ang = m.ang; n.beats = m.beats; n.pulse = m.pulse; n.np = std::min<int>(NPATH, (int)m.path.size()); for (int i = 0; i < n.np; i++) { n.path[i][0] = m.path[(size_t)i].first; n.path[i][1] = m.path[(size_t)i].second; } return n; }
// How much a node is on a module, all along its journey
static float touch(const Node &n, std::pair<float, float> at) { const float seat[2] = {at.first, at.second}; const int k = n.move == MV_STILL ? 1 : n.move == MV_WANDER ? 256 : 64; float v = 0; for (int i = 0; i < k; i++) { float x, y; nodeAt(n, (double)i / 64 * n.beats, x, y); v += nodeReach(n, x, y, seat); } return v / k; }
void Control::nodesTo(Engine &to, const Project &p) {
  NodeSet *q = nullptr; if (!p.nodes.empty()) {
    q = new NodeSet; q->on = p.nodesOn; for (auto &[s, at] : seatsOf(p)) { q->seat[s][0] = at.first; q->seat[s][1] = at.second; q->has[s] = true; }
    for (auto &m : p.nodes) if (q->count < MAXNODES) q->n[q->count++] = nodeOf(m); }
  Cmd c = cmd(C_NODES); c.p = (Thing *)q; to.send(c);
}
// When a track comes or goes, the modules move up. A node goes along with the one it is on. When that one is gone, with the next it
// touched; and when there is none left it is switched off, or it would be on whichever module comes to stand there
void Control::carry(const Seats &was, Project &now) {
  if (now.nodes.empty() || was.at.empty()) return; const auto at = seatsOf(now); bool any = false;
  for (auto &n : now.nodes) {
    std::vector<std::pair<float, int>> on; const Node q = nodeOf(n); for (auto &[s, a] : was.at) if (const float v = touch(q, a); v > 0) on.push_back({v, s}); std::sort(on.rbegin(), on.rend()); bool home = on.empty();
    for (auto &[v, s] : on) {
      int to = -1; const std::string &part = was.part.count(s) ? was.part.at(s) : std::string(); if (auto it = now.heads.find(s); s >= USERHEADS || (it != now.heads.end() && it->second.part == part)) to = s; else if (!part.empty()) for (auto &[k, m] : now.heads) if (m.part == part) to = k;
      if (to < 0 || !at.count(to)) continue; const float dx = at.at(to).first - was.at.at(s).first, dy = at.at(to).second - was.at.at(s).second; if (dx || dy) { n.x += dx; n.y += dy; any = true; } home = true; break; }
    if (!home && n.on) { n.on = false; any = true; } }
  if (any) nodesDue = true; if (any && &now == &P) tellNodes();
}
// Audio that has the nodes in it already stands where none of them reaches: going through them twice is not what was heard
void Control::aside(int slot) {
  if (P.nodes.empty() || !P.nodesOn) return; const auto all = seatsOf(P); auto free = [&](std::pair<float, float> a) { for (auto &n : P.nodes) if (n.on && touch(nodeOf(n), a) > 0) return false; return true; }; const auto here = all.at(slot); if (free(here)) return; float best = 1e12f; std::pair<float, float> to;
  for (int r = 0; r < 16; r++) for (int c = 0; c < 16; c++) { const std::pair<float, float> a{(float)c * (SEAT_W + 58), (float)r * (SEAT_H + 44)}; const float d = std::hypot(a.first - here.first, a.second - here.second); if (d >= best || std::any_of(all.begin(), all.end(), [&](auto &o) { return o.first != slot && std::fabs(o.second.first - a.first) < SEAT_W + 20 && std::fabs(o.second.second - a.second) < SEAT_H + 20; }) || !free(a)) continue; best = d; to = a; }
  if (best < 1e12f) { P.heads[slot].x = to.first; P.heads[slot].y = to.second; nodesDue = true; }
}
void Control::nodeTick() { if (!nodesDue) return; nodesDue = false; if (P.nodes.empty() && !nodesThere) return; nodesThere = !P.nodes.empty(); nodesTo(*e, P); }
// c: node. do: add (kind, x, y), set (id, and whatever changes), copy, del, clear, on
void Control::nodeDo(std::shared_ptr<Client> who, NSDictionary *j) {
  const std::string w = U(j[@"do"]); const int id = I(j[@"id"]); auto it = std::find_if(P.nodes.begin(), P.nodes.end(), [&](const NodeM &n) { return n.id == id; }); int next = 0; for (auto &n : P.nodes) next = std::max(next, n.id); next++; int except = -1, born = 0;
  if (w == "add" || w == "copy") { if (P.nodes.size() >= MAXNODES) { toast("That's the limit: " + std::to_string(MAXNODES) + " nodes", true); return; } if (w == "copy" && it == P.nodes.end()) return; NodeM n; if (w == "copy") { n = *it; n.x += 60; n.y += 60; } else { n.kind = clampv(I(j[@"kind"]), 0, NKINDS - 1); n.tone = TONES[n.kind]; } readNode(n, j); n.id = born = next; snap(""); P.nodes.push_back(n); }
  else if (w == "set") { if (it == P.nodes.end()) return; snap("node" + std::to_string(id)); const int was = it->kind; readNode(*it, j); if (it->kind != was && !j[@"tone"]) it->tone = TONES[it->kind]; except = who ? who->id : -1; }
  else if (w == "del") { if (it == P.nodes.end()) return; snap(""); P.nodes.erase(it); } else if (w == "clear") { if (P.nodes.empty()) return; snap(""); P.nodes.clear(); } else if (w == "on") { snap(""); P.nodesOn = I(j[@"on"], !P.nodesOn); } else return;
  nodesDue = true; mark(); tellNodes(except, born);
}
void Control::tellNodes(int except, int born) { tell(@{@"t": @"nodes", @"list": nodesJson(P), @"on": @(P.nodesOn), @"born": @(born)}, except); tellUndo(); }
}  // namespace ch
