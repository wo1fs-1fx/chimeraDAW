// What a newer Chimera DAW wrote into a song. This one can't know what it means, so it leaves it as it stood there, as text, and puts it back in its place each time it writes the song. So a song that has been through here has lost nothing
// when it gets back to the app it came from. None of it is played or shown, but for a track of a kind nobody knows: that has a row of its own, an empty group that says so (HeadM::strange), and can be moved, renamed and deleted.
//
// Known are the keys in KNOWN below, and all that this version writes for the same thing, whether they are in the list or not (Learning). So a key somebody forgets to add there does no harm.
// Keys that begin with the letter 1 (U+0001) are our own. They hold entries of a list that can't be read, with their places: \1rack, devices nobody knows, and \1rides and \1cables, what turns their knobs; \1nodes; \1sec and \1heads, sections and tracks there is no room for.
#import "control.h"
#import "deep.h"
#import "util.h"

namespace ch {
constexpr size_t PIECE = 4u << 20;          // so much one thing may have, in letters of JSON. All of a song: Reading::left
constexpr int DEEP = 48;                    // and so deep may lists lie in one another
static Reading *there = nullptr; int Reading::lastLost = 0; Reading::Reading() : over(there) { there = this; } Reading::~Reading() { there = over; lastLost = lost; } Reading *Reading::now() { return there; }
static bool learning = false; Learning::Learning() { learning = true; } Learning::~Learning() { learning = false; }

static NSSet<NSString *> *known(Whose w) {
  static NSArray<NSSet *> *all; static dispatch_once_t once; dispatch_once(&once, ^{
    NSArray *KNOWN = @[
      @"chimera title named bpm swing quant follow cyc c0 c1 nodes nodesOn heads sec ui fresh maker body remix takes form path unsaved record laid thrown truly bare life markers vis parts way as",          // the song
      @"id name bars kind hand omen scale root fill letter mac end tempo next",          // a section
      @"slot type name par letters cables mute solo x y ord rack sound curve deep levi crew part made patch dress wear gave au spec learn lost clips fresh in pads regs insert insertOff fx plugs off ice sample rides bus out heed ink sign hide worn feel",          // a track
      @"id s at len f n off bpm g p fi fo lp rv mu sy l lk ci co xf pins file tk ~",          // a region. ~: its ticket, which is only for a window
      @"i f n a b bpm g pan p at de to mo ch fr sy rv mu pu k file fresh ~",          // a pad
      @"id type on par st pre", @"id kind move on x y r amt tone size ang beats pulse path", @"id s at name ~",          // a device, a node, a marker
      @"len turn mute s", @"fill swap chop seed laps bpm dir", @"v m", @"name file bpm steps ov", @"sec all comp"];          // one line of a pattern; how the bars of stems are played with; the five faders; what a LOOP plays; the takes of a region
    NSMutableArray *a = [NSMutableArray new]; for (NSString *s in KNOWN) [a addObject:[NSSet setWithArray:[s componentsSeparatedByString:@" "]]]; all = a; });
  return all[w];
}
static bool flat(id x, int n) { if (n > DEEP) return false; if ([x isKindOfClass:NSDictionary.class]) { for (id k in x) if (!flat(x[k], n + 1)) return false; } else if ([x isKindOfClass:NSArray.class]) for (id y in x) if (!flat(y, n + 1)) return false; return true; }
static NSDictionary *saysOf(const Newer &n) { return n.any() ? O([NSJSONSerialization JSONObjectWithData:[NSData dataWithBytesNoCopy:(void *)n.t->s.data() length:n.t->s.size() freeWhenDone:NO] options:0 error:nil]) : @{}; }
// A window gets a number for it, and sends that back with whatever has it: a region may be cut in two there, or copied to another track
static std::map<uint64_t, std::weak_ptr<const Newer::Text>> &tickets() { static auto *t = new std::map<uint64_t, std::weak_ptr<const Newer::Text>>; return *t; }
NSString *ticketOf(const Newer &n) { return n.any() ? hex(n.t->no) : @""; }
static Newer made(NSData *d) { auto x = std::make_shared<Newer::Text>(); x->s.assign((const char *)d.bytes, d.length); uint64_t h = 1469598103934665603ull; for (unsigned char c : x->s) h = (h ^ c) * 1099511628211ull; x->no = h | 1; auto &t = tickets(); if (t.size() > 4000) std::erase_if(t, [](auto &q) { return q.second.expired(); }); if (auto i = t.find(x->no); i != t.end()) if (auto had = i->second.lock(); had && had->s == x->s) return {had}; t[x->no] = x; return {x}; }
static NSData *json(id o) { return [NSJSONSerialization isValidJSONObject:o] ? [NSJSONSerialization dataWithJSONObject:o options:NSJSONWritingSortedKeys error:nil] : nil; }
// Kept is what can be written again, isn't nested too deeply and isn't too much. One key after the other: a large one doesn't take the others along
static Newer keep(NSDictionary *o, Reading &r) {
  if (!o.count) return {}; if (NSData *d = json(o); d && d.length <= std::min(PIECE, r.left) && flat(o, 0)) { r.left -= d.length; r.any = true; return made(d); }
  NSMutableDictionary *q = [NSMutableDictionary new]; size_t n = 2; for (NSString *k in [o.allKeys sortedArrayUsingSelector:@selector(compare:)]) { NSData *d = flat(o[k], 1) ? json(@{k: o[k]}) : nil; if (!d || n + d.length > std::min(PIECE, r.left)) { r.lost++; continue; } n += d.length; q[k] = o[k]; } NSData *d = q.count ? json(q) : nil; if (!d) return {}; r.left -= std::min(r.left, (size_t)d.length); r.any = true; return made(d);
}

// ---------------------------------------------------------------- what isn't known of one thing
static int knobsOf(NSDictionary *d, Whose w) { if (w == W_DEV) { const DevInfo *i = devInfo(I(d[@"type"])); return i ? i->np : 1 << 20; } const TypeInfo *t = typeInfo(I(d[@"type"])); return t ? t->np : 1 << 20; }          // a plug-in has as many as it likes
static const Spec *specOf(NSDictionary *d, Whose w) { if (w == W_DEV) { const DevInfo *i = devInfo(I(d[@"type"])); return i ? i->spec : nullptr; } const TypeInfo *t = typeInfo(I(d[@"type"])); return t ? t->spec : nullptr; }
static NSDictionary *leftOver(NSDictionary *d, Whose w);
// Under a key that is known there can be more than is known: knobs that came later stand behind the others, and a line of a pattern has keys of its own
static id inside(NSDictionary *d, NSString *k, Whose w) {
  id v = d[k]; if ([k isEqual:@"par"] && (w == W_TRACK || w == W_DEV)) { NSArray *a = A(v); const int n = knobsOf(d, w); return (int)a.count > n ? [a subarrayWithRange:NSMakeRange((NSUInteger)n, a.count - (NSUInteger)n)] : nil; }
  if (w == W_TRACK && [k isEqual:@"letters"]) { NSMutableDictionary *o = nil; int l = 0; for (id x in A(v)) { int n = 0; for (id y in A(x)) { if (l < ALL_LETTERS && n < LANES) if (NSDictionary *z = leftOver(O(y), W_LANE)) { if (!o) o = [NSMutableDictionary new]; o[[NSString stringWithFormat:@"%d %d", l, n]] = z; } n++; } l++; } return o; }
  const Whose in = w == W_SONG && [k isEqual:@"fresh"] ? W_FRESH : w == W_SONG && [k isEqual:@"parts"] ? W_PARTS : w == W_TRACK && [k isEqual:@"sample"] ? W_SAMPLE : w == W_CLIP && [k isEqual:@"tk"] ? W_TAKES : NWHOSE; return in == NWHOSE || ![v isKindOfClass:NSDictionary.class] ? nil : leftOver(v, in);
}
// Only LEVIATHAN and HAMMER have a line for the deep part of their sound. On another track it is from a version where that one has got one, too
static bool knows(NSSet *is, id k, NSDictionary *d, Whose w) { return [is containsObject:k] && (w != W_TRACK || ![k isEqual:@"deep"] || hasDeep(I(d[@"type"]))); }
static bool ours(NSString *k) { return k.length && [k characterAtIndex:0] == 1; }
static NSDictionary *leftOver(NSDictionary *d, Whose w) { NSMutableDictionary *o = nil; NSSet *is = known(w); for (id k in d) { id v = d[k]; if (knows(is, k, d, w) ? !(v = inside(d, k, w)) : w != W_TRACK && ours(k)) continue; if (!o) o = [NSMutableDictionary new]; o[k] = v; } return o; }          // a file that has one of our own keys has it from somebody who means no good. In a track they are taken out before (cleared)
Newer newerOf(NSDictionary *d, Whose w) {
  if (Reading *r = there) return keep(leftOver(d, w), *r); if (NSString *n = d[@"~"]; [n isKindOfClass:NSString.class]) if (auto i = tickets().find(unhex(n)); i != tickets().end()) if (auto t = i->second.lock()) return {t}; return {};
}
// And back again. What we write ourselves counts: only what isn't there is put there
static NSArray *longer(NSDictionary *q, NSArray *more, Whose w) { NSArray *a = A(q[@"par"]); const int n = knobsOf(q, w); if (n > MAXPAR || (int)a.count > n) return a; NSMutableArray *o = [a mutableCopy]; for (int i = (int)a.count; i < n; i++) [o addObject:@(specOf(q, w)[i].def)]; [o addObjectsFromArray:more]; return o; }
static NSDictionary *merged(NSDictionary *o, NSDictionary *more, Whose w) {
  NSMutableDictionary *q = [o mutableCopy]; NSSet *is = known(w); for (NSString *k in more) { id v = more[k]; if (ours(k)) continue; if (!knows(is, k, o, w)) { if (!q[k]) q[k] = v; }
    else if ([k isEqual:@"par"]) q[k] = longer(q, A(v), w); else if (w == W_TRACK && [k isEqual:@"letters"]) { NSMutableArray *l = [A(q[k]) mutableCopy]; for (NSString *at in O(v)) { NSArray *p = [at componentsSeparatedByString:@" "]; if (p.count != 2) continue; const NSUInteger i = (NSUInteger)std::max(0, [p[0] intValue]), n = (NSUInteger)std::max(0, [p[1] intValue]); if (i >= l.count || n >= A(l[i]).count) continue; NSMutableArray *y = [A(l[i]) mutableCopy]; y[n] = merged(O(y[n]), O(v[at]), W_LANE); l[i] = y; } q[k] = l; }
    else if ([q[k] isKindOfClass:NSDictionary.class] && [v isKindOfClass:NSDictionary.class]) { NSMutableDictionary *y = [q[k] mutableCopy]; for (id z in v) if (!y[z]) y[z] = v[z]; q[k] = y; } else if (w == W_SONG && !q[k]) q[k] = v;          /* at its defaults it isn't written, but for this */ } return q;
}
static void forget(const Newer &n, NSDictionary *ours, Whose w) {
  NSMutableDictionary *q = [saysOf(n) mutableCopy]; NSSet *is = known(w); bool any = false; const auto less = [&](NSDictionary *d, NSDictionary *by) { NSMutableDictionary *o = [d mutableCopy]; for (id k in by) if (o[k]) { [o removeObjectForKey:k]; any = true; } return o; };
  for (id k in ours) { id v = q[k]; if (!v) continue; if (!knows(is, k, ours, w)) { [q removeObjectForKey:k]; any = true; continue; } if (![v isKindOfClass:NSDictionary.class]) continue; NSMutableDictionary *o = [v mutableCopy];          /* and what lies in what is known */
    if (w == W_TRACK && [k isEqual:@"letters"]) for (NSString *at in v) { NSArray *p = [at componentsSeparatedByString:@" "], *l = A(ours[k]); const NSUInteger i = (NSUInteger)std::max(0, [p[0] intValue]), j = (NSUInteger)std::max(0, [p.lastObject intValue]); if (i >= l.count || j >= A(l[i]).count) continue; NSDictionary *z = less(O(v[at]), O(l[i][j])); o[at] = z.count ? z : nil; } else o = less(v, O(ours[k])); q[k] = o.count ? o : nil; }
  if (any) const_cast<Newer &>(n) = q.count ? made(json(q)) : Newer();
}
NSDictionary *withNewer(NSDictionary *d, Whose w, const Newer &n) { if (!n.any()) return d; if (learning) { forget(n, d, w); return d; } return merged(d, saysOf(n), w); }

// ---------------------------------------------------------------- a track
// The tracks of a file the way this version can read them: a device nobody knows is taken out, or the lines and cables of the ones behind it would turn the wrong knobs. A device is known there by its place, 1 for the first
static NSDictionary *cleared(NSDictionary *d) {
  for (NSString *k in d) if (ours(k)) { NSMutableDictionary *q = [d mutableCopy]; for (NSString *x in d) if (ours(x)) [q removeObjectForKey:x]; d = q; break; } NSArray *r = A(d[@"rack"]); const int ty = I(d[@"type"]); if (!r.count || (ty != T_PLUGIN && !typeInfo(ty)) || ty == T_NERVE || ty == T_GLITCH) return d; auto can = [](id x, NSUInteger n) { return [x isKindOfClass:NSDictionary.class] && devInfo(I(x[@"type"])) && n < MAXDEV; }; { NSUInteger n = 0; bool all = true; for (id x in r) if ([x isKindOfClass:NSDictionary.class]) { if (can(x, n)) n++; else all = false; } if (all) return d; }
  NSMutableArray *mine = [NSMutableArray new], *odd = [NSMutableArray new]; std::vector<int> to{0}; int at = 0; for (id x in r) { if (![x isKindOfClass:NSDictionary.class]) continue; if (can(x, mine.count)) { [mine addObject:x]; to.push_back((int)mine.count); } else { [odd addObject:@[@(at), x]]; to.push_back(-(int)odd.count); } at++; }          // to: where each of them is now, below zero for one of the others
  NSMutableDictionary *q = [d mutableCopy]; q[@"rack"] = mine; q[@"\001rack"] = odd; auto sift = [&](NSString *key, NSUInteger where) { NSArray *l = A(d[key]); if (!l.count) return; NSMutableArray *a = [NSMutableArray new], *b = [NSMutableArray new]; for (id x in l) { const int p = A(x).count > where ? I(x[where]) : 0; if (p <= 0 || p >= (int)to.size()) { [a addObject:x]; continue; } const int now = to[(size_t)p]; NSMutableArray *y = [x mutableCopy]; if (now > 0) { y[where] = @(now); [a addObject:y]; } else [b addObject:@[@(-now - 1), y]]; } q[key] = a; if (b.count) q[[@"\001" stringByAppendingString:key]] = b; };
  sift(@"rides", 0); sift(@"cables", 3); return q;
}
id readable(id heads) { if (![heads isKindOfClass:NSArray.class]) return heads; NSMutableArray *l = nil; NSUInteger i = 0; for (id d in (NSArray *)heads) { id q = [d isKindOfClass:NSDictionary.class] ? cleared(d) : d; if (q != d) { if (!l) l = [heads mutableCopy]; l[i] = q; } i++; } return l ?: heads; }
static void withDevices(NSMutableDictionary *q, NSDictionary *s) {
  std::vector<std::pair<int, NSDictionary *>> odd; for (id x in A(s[@"\001rack"])) if (A(x).count == 2 && [x[1] isKindOfClass:NSDictionary.class]) odd.push_back({std::max(0, I(x[0])), x[1]}); if (odd.empty()) return; NSMutableArray *l = [NSMutableArray new]; std::vector<int> mine{0}, theirs(odd.size()); size_t k = 0; auto put = [&](size_t i) { [l addObject:odd[i].second]; theirs[i] = (int)l.count; };
  for (id x in A(q[@"rack"])) { while (k < odd.size() && odd[k].first <= (int)l.count) put(k++); [l addObject:x]; mine.push_back((int)l.count); } while (k < odd.size()) put(k++); q[@"rack"] = l;
  auto back = [&](NSString *key, NSUInteger where) { NSMutableArray *a = [NSMutableArray new]; for (id x in A(q[key])) { const int p = A(x).count > where ? I(x[where]) : 0; if (p <= 0 || p >= (int)mine.size()) { [a addObject:x]; continue; } NSMutableArray *y = [x mutableCopy]; y[where] = @(mine[(size_t)p]); [a addObject:y]; } for (id x in A(s[[@"\001" stringByAppendingString:key]])) if (A(x).count == 2 && A(x[1]).count > where) if (const int i = I(x[0], -1); i >= 0 && i < (int)theirs.size()) { NSMutableArray *y = [x[1] mutableCopy]; y[where] = @(theirs[(size_t)i]); [a addObject:y]; } if (a.count) q[key] = a; };
  back(@"rides", 0); back(@"cables", 3);
}

// It gets another sound: what was written about the old one goes with it, and what the new one brings along comes. What belongs to its notes stays
Newer otherSound(const Newer &was, const Newer &now) { NSDictionary *l = O(saysOf(was)[@"letters"]); if (!l.count) return now; NSMutableDictionary *q = [saysOf(now) mutableCopy]; q[@"letters"] = l; NSData *d = json(q); return d ? made(d) : now; }

// ---------------------------------------------------------------- a track of a kind nobody knows
static bool odd(id d) { return [d isKindOfClass:NSDictionary.class] && ([d[@"type"] isKindOfClass:NSString.class] ? U(d[@"type"]).size() > 0 : I(d[@"type"]) > T_NONE && I(d[@"type"]) != T_PLUGIN && !typeInfo(I(d[@"type"]))); }
static HeadM stranger(NSDictionary *d) { HeadM m = freshHead(T_GROUP); m.strange = true; m.name = cut(U(d[@"name"]), 40); if (m.name.empty()) m.name = "Unknown"; m.mute = I(d[@"mute"]); m.x = at2(d[@"x"]); m.y = at2(d[@"y"]); m.ord = (float)clampv(D(d[@"ord"], -1), -1., 1e4); m.ink = clampv(I(d[@"ink"], -1), -1, 63); m.sign = cut(U(d[@"sign"]), 16); m.hide = I(d[@"hide"]); return m; }
// Each gets the row it had. One whose seat isn't there, or belongs to somebody, has none, and is kept with the song
void strangersIn(NSDictionary *file, Project &p) {
  Reading *r = there; if (!r) return; NSMutableArray *more = [NSMutableArray new]; for (id d in A(file[@"heads"])) { if (![d isKindOfClass:NSDictionary.class]) continue; const int ty = I(d[@"type"]), s = I(d[@"slot"], -1); if (!odd(d)) { if (ty > T_NONE && ty < T_ECHO && (s < 0 || s >= USERHEADS)) [more addObject:d]; continue; }
    if (s < 0 || s >= USERHEADS || s == ty || p.heads.count(s)) { [more addObject:d]; continue; } HeadM m = stranger(d); m.newer = keep(d, *r); if (m.newer.any()) p.heads[s] = m; }
  if (more.count) p.newer = keep(@{@"\001heads": more}, *r);
}
static NSDictionary *strangerJson(int slot, const HeadM &m, const Project &p) {
  NSMutableDictionary *d = [saysOf(m.newer) mutableCopy]; const HeadM was = stranger(d); if (I(d[@"slot"], -1) != slot) d[@"slot"] = @(slot); if (m.name != was.name) d[@"name"] = N(m.name); if (m.mute != was.mute) d[@"mute"] = @(m.mute); if (m.ord != was.ord) d[@"ord"] = @(m.ord); if (m.x != was.x || m.y != was.y) { d[@"x"] = @(m.x); d[@"y"] = @(m.y); }
  if (m.ink != was.ink) d[@"ink"] = m.ink < 0 ? nil : @(m.ink); if (m.sign != was.sign) d[@"sign"] = m.sign.empty() ? nil : N(m.sign); if (m.hide != was.hide) d[@"hide"] = m.hide ? @1 : nil; if (const int g = I(d[@"out"], -1); g >= 0 && g < USERHEADS) if (auto q = p.heads.find(g); q == p.heads.end() || q->second.type != T_GROUP) [d removeObjectForKey:@"out"];          /* the group it played into is gone */ return d;
}
NSDictionary *trackWith(NSDictionary *d, int slot, const HeadM &m, const Project &p) {
  if (m.strange) return strangerJson(slot, m, p); if (std::any_of(m.rack.begin(), m.rack.end(), [](const DevM &x) { return x.newer.any(); })) { NSMutableArray *a = [NSMutableArray new]; size_t i = 0; for (NSDictionary *x in A(d[@"rack"])) { [a addObject:i < m.rack.size() ? withNewer(x, W_DEV, m.rack[i].newer) : x]; i++; } NSMutableDictionary *q = [d mutableCopy]; q[@"rack"] = a; d = q; }
  if (!m.newer.any()) return d; d = withNewer(d, W_TRACK, m.newer); if (learning) return d; NSMutableDictionary *q = [d mutableCopy]; withDevices(q, saysOf(m.newer)); return q;
}

// ---------------------------------------------------------------- the song
bool nodeKnown(NSDictionary *d) { return !there || I(d[@"kind"]) < NKINDS; }          // from a window it is always one of ours
void songNewer(NSDictionary *j, Project &p) {
  Reading *r = there; if (!r) return; NSMutableDictionary *o = [leftOver(j, W_SONG) ?: @{} mutableCopy]; if (p.newer.any()) { [o addEntriesFromDictionary:saysOf(p.newer)]; r->left += p.newer.t->s.size(); } NSMutableArray *more = [NSMutableArray new], *nodes = [NSMutableArray new]; size_t i = 0; int at = 0;
  for (id x in A(j[@"sec"])) if ([x isKindOfClass:NSDictionary.class]) { if (i >= p.sec.size()) { [more addObject:x]; p.uids = std::max(p.uids, I(x[@"id"])); continue; } if (const Newer n = newerOf(x, W_SEC); n.any()) p.secNewer[p.sec[i].uid] = n; i++; } if (more.count) o[@"\001sec"] = more;
  for (id x in A(j[@"nodes"])) { if ([x isKindOfClass:NSDictionary.class] && !nodeKnown(x)) [nodes addObject:@[@(at), x]]; at++; } if (nodes.count) o[@"\001nodes"] = nodes; p.newer = keep(o, *r);
}
NSDictionary *songWith(NSDictionary *o, const Project &p) {
  const bool secs = std::any_of(p.sec.begin(), p.sec.end(), [&](const Section &s) { auto i = p.secNewer.find(s.uid); return i != p.secNewer.end() && i->second.any(); }), nodes = std::any_of(p.nodes.begin(), p.nodes.end(), [](const NodeM &n) { return n.newer.any(); }), marks = std::any_of(p.markers.begin(), p.markers.end(), [](const MarkerM &m) { return m.newer.any(); }); if (!p.newer.any() && !secs && !nodes && !marks) return o;
  NSMutableDictionary *q = [withNewer(o, W_SONG, p.newer) mutableCopy]; auto each = [&](NSString *key, const std::function<NSDictionary *(NSDictionary *, size_t)> &f) { NSMutableArray *a = [NSMutableArray new]; size_t i = 0; for (NSDictionary *x in A(q[key])) [a addObject:f(x, i++)]; q[key] = a; };
  if (secs) each(@"sec", [&](NSDictionary *x, size_t i) { auto s = i < p.sec.size() ? p.secNewer.find(p.sec[i].uid) : p.secNewer.end(); return s == p.secNewer.end() ? x : withNewer(x, W_SEC, s->second); }); if (nodes) each(@"nodes", [&](NSDictionary *x, size_t i) { return i < p.nodes.size() ? withNewer(x, W_NODE, p.nodes[i].newer) : x; });
  if (marks) each(@"markers", [&](NSDictionary *x, size_t i) { if (i >= p.markers.size() || !p.markers[i].newer.any()) return x; NSMutableDictionary *y = [x mutableCopy]; [y removeObjectForKey:@"~"]; return withNewer(y, W_MARK, p.markers[i].newer); }); if (learning || !p.newer.any()) return q;
  NSDictionary *s = saysOf(p.newer); for (NSString *key in @[@"heads", @"sec"]) if (NSArray *l = A(s[[@"\001" stringByAppendingString:key]]); l.count) { NSMutableArray *a = [A(q[key]) mutableCopy]; for (NSDictionary *x in l) [a addObject:[x mutableCopy]]; q[key] = a; }          /* whoever gets the tracks may take something out of them (recordOf) */
  if (NSArray *l = A(s[@"\001nodes"]); l.count) { NSMutableArray *a = [A(q[@"nodes"]) mutableCopy]; for (id x in l) if (A(x).count == 2) [a insertObject:x[1] atIndex:std::min(a.count, (NSUInteger)std::max(0, I(x[0])))]; q[@"nodes"] = a; } return q;
}

// What can be done with a track of a kind nobody knows: chosen, moved, renamed, copied, given a color, hidden and deleted. Everything else would be about something that isn't there: a knob, a note, a device. Nothing plays into it either
bool Control::newerDo(NSDictionary *j, const std::string &c, const HeadM *m) {
  static const std::set<std::string> MAY = {"select", "rename", "remove", "place", "dup", "tint", "order"}; const HeadM *k = m && m->strange && !MAY.count(c) ? m : nullptr; if (NSString *to = c == "out" || c == "group" ? @"to" : c == "dev" ? @"h2" : nil; to && !k) if (auto i = P.heads.find(I(j[to], -1)); i != P.heads.end() && i->second.strange) k = &i->second;
  if (!k) return false; if (c == "play" || c == "hold") return true; toast("“" + k->name + "” comes from a newer Chimera DAW. Here it can only be moved, renamed and deleted"); for (auto &[s, x] : P.heads) if (&x == k || &x == m) tellHead(s);          /* a window may have turned something already */ return true;
}

// Said once, when you open such a song. Nothing to say: ""
std::string newerWords(const Project &p, int lost) {
  std::string one; int n = 0; bool some = p.newer.any(); for (auto &[id, x] : p.secNewer) some |= x.any(); for (auto &[s, m] : p.heads) { if (m.strange) { if (!n++) one = m.name; } some |= m.newer.any(); for (auto &c : m.clips) some |= c.newer.any(); for (auto &d : m.pads) some |= d.newer.any(); for (auto &d : m.rack) some |= d.newer.any(); } for (auto &x : p.nodes) some |= x.newer.any(); for (auto &x : p.markers) some |= x.newer.any();
  if (lost) return "A newer Chimera DAW wrote more into this song than can be kept here. Save it under another name, so that nothing is lost"; if (n) return (n == 1 ? "“" + one + "” comes" : std::to_string(n) + " tracks come") + " from a newer Chimera DAW. " + (n == 1 ? "It is silent here, and stays" : "They are silent here, and stay") + " in the song as " + (n == 1 ? "it is" : "they are"); return some ? "This song comes from a newer Chimera DAW. What this one doesn’t know stays in it as it is" : "";
}
}  // namespace ch
