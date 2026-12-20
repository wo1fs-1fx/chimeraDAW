// Auto Song, on this side. The window works out a song (web/js/maker.js); this puts it in place while the music plays.
//
// It writes only tracks it made itself, and only while they are still as it left them: move a region or change a step by hand and
// that track is yours. The same goes for the arrangement. Faders, knobs, names, effects, mute and solo were never its business.
#import "control.h"
#import "util.h"
#include <sys/stat.h>

namespace ch {
constexpr int OURS = 900;                    // the name tags maker.js gives its sections start here
// ---------------------------------------------------------------- has anybody touched it?
static void in(uint64_t &h, uint64_t v) { h ^= v; h *= 1099511628211ull; h ^= h >> 29; }
static void in(uint64_t &h, double v, double k) { in(h, (uint64_t)(int64_t)std::llround(v * k)); }
static void in(uint64_t &h, const std::string &s) { for (char c : s) in(h, (uint64_t)(unsigned char)c); in(h, (uint64_t)s.size()); }
// What a track plays, as one number. Not what it is called, how loud it is, or anything else you might turn
uint64_t printOf(const HeadM &m) {
  uint64_t h = 1469598103934665603ull; std::vector<const ClipM *> v; for (auto &c : m.clips) v.push_back(&c); std::sort(v.begin(), v.end(), [](const ClipM *a, const ClipM *b) { return a->sec != b->sec ? a->sec < b->sec : a->at < b->at; });
  for (auto *c : v) { in(h, (uint64_t)c->sec); in(h, c->at, 1e3); in(h, c->len, 1e3); in(h, c->file); in(h, c->off, 1e3); in(h, c->bpm, 100); in(h, c->gain, 10); in(h, c->semis, 100); in(h, c->fin, 1e3); in(h, c->fout, 1e3); in(h, c->loop, 1e3); in(h, (uint64_t)(c->rev | c->mute << 1 | c->sync << 2)); }
  for (size_t l = 0; l < m.letters.size(); l++) for (int n = 0; n < LANES; n++) { const Lane &a = m.letters[l].lane[n]; for (int i = 0; i < STEPS; i++) if (a.s[i].on) { const Step &s = a.s[i]; in(h, (uint64_t)(l << 16 | (size_t)n << 8 | (size_t)i)); in(h, (uint64_t)s.rat | (uint64_t)s.vel << 8 | (uint64_t)s.chance << 16 | (uint64_t)(uint8_t)s.nudge << 24 | (uint64_t)(uint8_t)s.deg << 32 | (uint64_t)s.gate << 40 | (uint64_t)s.flags << 48); in(h, (uint64_t)a.len | (uint64_t)a.turn << 8 | (uint64_t)a.mute << 16); } }
  for (auto &p : m.pads) { in(h, p.file); if (p.file.empty()) continue; in(h, p.a, 1e3); in(h, p.b, 1e3); in(h, p.semis, 100); in(h, (uint64_t)(p.from | p.mode << 2 | p.rev << 4 | p.mute << 5)); } return h | 1;
}
uint64_t formOf(const Project &p) {
  uint64_t h = 1469598103934665603ull; for (auto &s : p.sec) { in(h, (uint64_t)s.uid); in(h, std::string(s.name)); in(h, (uint64_t)s.bars | (uint64_t)s.kind << 16 | (uint64_t)s.hand << 24 | (uint64_t)s.omen << 32 | (uint64_t)s.scale << 40 | (uint64_t)(uint8_t)s.root << 48 | (uint64_t)(uint8_t)s.fill << 56); for (int i = 0; i < MACROS; i++) { in(h, s.mac[i], 1e3); in(h, s.end[i], 1e3); } } return h | 1;
}
// The parts that are yours now
std::vector<std::string> Control::mine() const { std::vector<std::string> v; if (P.maker.empty()) return v; if (P.form && P.form != formOf(P)) v.push_back("form"); for (auto &[s, m] : P.heads) if (!m.part.empty() && m.made != printOf(m)) v.push_back(m.part); return v; }
void Control::tellMaker(bool always) { if (P.maker.empty() && !always) return; auto v = mine(); if (v == mineWas && !always) return; mineWas = v; NSMutableArray *a = [NSMutableArray new]; for (auto &s : v) [a addObject:N(s)]; tell(@{@"t": @"maker", @"v": N(P.maker), @"mine": a}); }
// Changing the arrangement takes regions along, which is no change to the part: the ones that were as they were made still are
std::set<int> Control::asMade() const { std::set<int> v; for (auto &[s, m] : P.heads) if (!m.part.empty() && m.made == printOf(m)) v.insert(s); return v; }
void Control::stamp(const std::set<int> &v) { for (int s : v) if (auto i = P.heads.find(s); i != P.heads.end()) i->second.made = printOf(i->second); }

// ---------------------------------------------------------------- another song is about to take its place. What isn't in a file yet goes into one
std::string Control::keepCopy() {
  if (!dirty || P.sec.empty() || music.empty()) return ""; NSDictionary *o = toFile(); if (![NSJSONSerialization isValidJSONObject:o]) return ""; NSData *d = [NSJSONSerialization dataWithJSONObject:o options:0 error:nil]; NSDateFormatter *f = [NSDateFormatter new]; f.dateFormat = @"yyyy-MM-dd HH.mm"; f.locale = [NSLocale localeWithLocaleIdentifier:@"en_US_POSIX"]; const std::string dir = music + "/Kept songs", base = dir + "/" + safe(P.title) + " " + [f stringFromDate:NSDate.date].UTF8String; [NSFileManager.defaultManager createDirectoryAtPath:N(dir) withIntermediateDirectories:YES attributes:nil error:nil];
  std::string to = base + ".chimeradaw"; struct stat st; for (int k = 2; k < 99 && !stat(to.c_str(), &st); k++) to = base + " " + std::to_string(k) + ".chimeradaw"; return d && [d writeToFile:N(to) options:NSDataWritingAtomic error:nil] ? to : "";
}
void Control::tellKept(const std::string &path, const std::string &title) { if (!path.empty()) tell(@{@"t": @"kept", @"path": N(path), @"name": N(title)}); }

// ---------------------------------------------------------------- putting a song in place
// song: sec (the sections) and tracks (part, type, name, par by name, letters, clips, pads, and the letter for each section).
// fresh: a song of its own. begin: the first one in a song that was there already. keepForm: the arrangement stays as it is. force: parts to write even though they are yours. why: what the undo step is for
bool Control::make(NSDictionary *j) {
  NSDictionary *so = O(j[@"song"]); const bool anew = I(j[@"fresh"]), keepForm = I(j[@"keepForm"]) && !anew && !P.sec.empty(); std::vector<Section> secs; for (id d in A(so[@"sec"])) if ([d isKindOfClass:NSDictionary.class] && secs.size() < MAXSEC) secs.push_back(secFrom(d)); if (secs.empty() && !keepForm) return false;
  std::set<std::string> force, yours; for (id x in A(j[@"force"])) force.insert(U(x)); for (auto &s : mine()) if (!force.count(s)) yours.insert(s); const std::string why = U(j[@"why"]); if (anew || why.empty() || why != lastGesture || nowS() - lastGestureAt > 1.2) capture(); Project n;       // what the plug-ins are set to belongs to the step this starts, not to every moment of a turning dial
  const std::string was = P.title, kept = anew ? keepCopy() : "";
  if (anew) {
    n.title = safe(U(so[@"title"])); n.bpm = clampv(D(so[@"bpm"], 174), 40., 260.); n.swing = (float)clampv(D(so[@"swing"], .5), .5, .75); n.quant = P.quant; n.follow = true; yours.clear(); for (int t : {T_ECHO, T_SPACE, T_GLITCH, T_OUT}) n.heads[fixedSlot(t)] = freshHead(t); param(n.heads[H_ECHO], "feedback", .4f); param(n.heads[H_SPACE], "level", -3);
    if (auto o = P.heads.find(H_OUT); o != P.heads.end()) { const TypeInfo *t = typeInfo(T_OUT); for (int i = 0; i < t->np; i++) if (!strcmp(t->spec[i].key, "volume") && i < (int)o->second.par.size()) n.heads[H_OUT].par[(size_t)i] = o->second.par[(size_t)i]; }                       // how loud your speakers are is not part of the song
  } else { n = P; if (std::string t = U(so[@"title"]); !t.empty() && P.file.empty() && P.title == U(j[@"called"])) n.title = safe(t); if (I(j[@"begin"])) n.cyc = false; }       // the first time, a cycle that was on would keep it to its first bars
  const Project old = n; if (!keepForm) { n.sec = secs; for (auto &s : n.sec) for (auto &l : s.letter) l = -1; n.tag(); }
  std::set<int> wrote, stay; auto free = [&] { for (int i = 0; i < USERHEADS; i++) if (!n.heads.count(i)) return i; return -1; }; float last = -1; for (auto &[s, m] : n.heads) if (s < USERHEADS) last = std::max(last, m.ord >= 0 ? m.ord : (float)s); int ids = 0; for (auto &[s, m] : n.heads) for (auto &c : m.clips) ids = std::max(ids, c.id); bool full = false;
  for (id x in A(so[@"tracks"])) {
    NSDictionary *t = O(x); const std::string part = cut(U(t[@"part"]), 16); const int type = I(t[@"type"]); if (part.empty() || type <= T_NONE || type >= T_ECHO || type == T_PLUGIN || type == T_LOOP || !typeInfo(type)) continue; int slot = -1; for (auto &[s, m] : n.heads) if (m.part == part) slot = s; if (slot >= 0 && yours.count(part)) { stay.insert(slot); continue; }
    /* the devices you put on a part stay on it */ std::vector<DevM> worn; if (slot >= 0 && n.heads[slot].type != type) { worn = n.heads[slot].rack; n.heads.erase(slot); slot = -1; } const bool there = slot >= 0; if (!there && (slot = free()) < 0) { full = true; continue; } HeadM m = there ? n.heads[slot] : freshHead(type); if (!there) { m.rack = worn; m.name = cut(U(t[@"name"]), 40); m.part = part; if (!anew) m.ord = ++last; }
    NSDictionary *pr = O(t[@"par"]); for (NSString *k in pr) if ([k isKindOfClass:NSString.class]) param(m, k.UTF8String, (float)D(pr[k])); if (NSArray *l = A(t[@"letters"]); l.count) for (int i = 0; i < LETTERS && i < (int)l.count; i++) m.letters[(size_t)i] = letterFrom(l[(NSUInteger)i]);
    if (type == T_TRACK) { readClips(m, t[@"clips"]); std::vector<ClipM> v; for (auto &c : m.clips) if (n.startOf(c.sec) >= 0) { c.id = ++ids; v.push_back(c); } m.clips = v; } if (hasPads(type)) { m.pads = {}; if (t[@"pads"]) readPads(m, t[@"pads"]); }
    NSArray *lt = A(t[@"letter"]); for (size_t i = 0; i < n.sec.size(); i++) n.sec[i].letter[slot] = (int8_t)clampv(I(i < lt.count ? lt[i] : nil, -1), -1, LETTERS - 1); m.made = printOf(m); n.heads[slot] = m; wrote.insert(slot); }
  for (auto it = n.heads.begin(); it != n.heads.end();) if (it->first < USERHEADS && !it->second.part.empty() && !wrote.count(it->first) && !stay.count(it->first) && !yours.count(it->second.part)) { for (auto &s : n.sec) s.letter[it->first] = -1; it = n.heads.erase(it); } else ++it;       // a part this song does without
  // Everybody else stays: a region goes where its section goes. One of Auto Song's own sections that is gone may be back at the next turn of a dial, so what is in it
  // waits for it, unheard. One of yours that was replaced won't be: what was in it stays at its bar
  if (!keepForm) for (auto &[s, m] : n.heads) if (s < USERHEADS && !wrote.count(s)) {
    double at = 0; for (auto &z : n.sec) { const Section *w = nullptr; for (auto &q : old.sec) if (q.uid == z.uid) w = &q; if (!w) { double p = 0; for (auto &q : old.sec) { const double len = std::max<int>(1, q.bars) * 4.; if (at >= p - 1e-6 && at < p + len - 1e-6) w = &q; p += len; } } z.letter[s] = w ? w->letter[s] : (int8_t)(m.type == T_TRACK ? 0 : -1); at += std::max<int>(1, z.bars) * 4.; }
    const bool pure = !m.part.empty() && m.made == printOf(m); for (auto &c : m.clips) if (n.startOf(c.sec) < 0 && !(c.sec >= OURS && c.sec < OURS + 32)) { const double p = old.startOf(c.sec); if (p < 0) continue; auto k = n.markOf(p + c.at, false); c.sec = k.uid; c.at = k.off; } if (pure) m.made = printOf(m); }
  if (!anew) {                             // a part that is new here goes where it belongs among the others, unless you have put them in an order of your own
    static const char *ORDER[] = {"drums", "bass", "synth", "atmos", "vox", "tops", "fx", "omen"}; auto rank = [](const std::string &p) { for (int i = 0; i < 8; i++) if (p == ORDER[i]) return i; return 8; }; std::vector<int> v; for (auto &[s, m] : n.heads) if (s < USERHEADS && !m.part.empty()) v.push_back(s); auto place = [&](int s) { const HeadM &m = n.heads[s]; return m.ord >= 0 ? m.ord : (float)s; }; std::stable_sort(v.begin(), v.end(), [&](int a, int b) { return place(a) < place(b); });
    bool tidy = true; int was = -1; for (int s : v) if (P.heads.count(s) && P.heads[s].part == n.heads[s].part) { const int r = rank(n.heads[s].part); tidy &= r > was; was = r; } if (tidy) { std::vector<float> at; for (int s : v) at.push_back(place(s)); std::stable_sort(v.begin(), v.end(), [&](int a, int b) { return rank(n.heads[a].part) < rank(n.heads[b].part); }); for (size_t i = 0; i < v.size(); i++) n.heads[v[i]].ord = at[i]; } }
  n.maker = cut(U(j[@"state"]), 24000); n.form = keepForm ? P.form : formOf(n); if (anew) { snap(""); n.doc = ++docs; n.file.clear(); } else snap(why);
  if (!anew) carry(Seats(P), n); apply(n); dirty = true; if (anew) { built[P.doc] = P; if (changedTitle) changedTitle(); tellKept(kept, was); } else if (P.title != was && changedTitle) changedTitle(); if (full) toast("There is no room for all of it: 32 tracks is the limit. Remove some and roll again", true); tellMaker(true); return true;
}
}  // namespace ch
