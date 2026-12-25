// Sounds that aren't where a song expects them, and what of a song can't be heard.
//
// A song names its sounds by their place among the samples. When one of them has gone, what plays it stays and is silent. Find It… looks for it: first among the samples themselves, where it may only have moved, then in what somebody chooses and in the folders inside it.
// What it finds is copied to the place where the song expects it. So the song isn't changed by it, and every other song that plays the same sound has it back as well. Nothing is ever written over, and nothing is thrown away.
//
// Before a bounce the page asks what would be silent in it, and why (bounceLook). Only what is certain is said: a plug-in may play without a note, so it always counts as heard, unless it isn't there.
#import "control.h"
#import "forge.h"
#import "util.h"
#include "heard.h"
#include <dirent.h>
#include <sys/clonefile.h>
#include <sys/stat.h>

namespace ch {
// One search. While it looks (over is false) only the thread that looks touches it, but for stop
struct Seeker {
  std::vector<std::string> want, got, twice, bad, mine; std::string one, in, place, base, keep; double rate = 48000; std::atomic<bool> stop{false}, over{true}; bool ours = false, crate = false; size_t seen = 0;
};          // want: what is still missing, by its place among the samples. one: the sound somebody pointed at. twice: there are several of that name, and nobody can tell which. bad: it is there, but can't be read. mine: what lies among the samples. place: the folder among them where one was found. base, keep: where the samples are, and what the library remembers of them

namespace {
constexpr size_t MOST = 2000000;             // so many files are looked at, then it is enough
std::string lastOf(const std::string &f) { return f.substr(f.rfind('/') + 1); }
std::string above(const std::string &f) { const size_t p = f.rfind('/'); return p == std::string::npos ? "" : f.substr(0, p); }
std::string spelled(const std::string &n) { return U(N(n).precomposedStringWithCanonicalMapping.lowercaseString); }          // the disk and the Finder write “é” in two ways, and to a Mac Kick.wav and kick.wav are one file
NSArray *namesOf(const std::vector<std::string> &v) { NSMutableArray *a = [NSMutableArray new]; for (auto &f : v) [a addObject:N(lastOf(f))]; return a; }
// How much of its place it still has: 1 for its name, and one more for every folder above it that is called the same
int alike(std::string want, std::string have) { int n = 0; while (!want.empty() && !have.empty() && spelled(lastOf(want)) == spelled(lastOf(have))) { n++; want = above(want); have = above(have); } return n; }
bool same(const std::string &x, const std::string &y) { struct stat a, b; return !stat(x.c_str(), &a) && !stat(y.c_str(), &b) && ((a.st_dev == b.st_dev && a.st_ino == b.st_ino) || (a.st_size == b.st_size && [NSFileManager.defaultManager contentsEqualAtPath:N(x) andPath:N(y)])); }
// Is it the very sound that was there? The library keeps a picture of everything it has listened to, also of what has gone since
bool proven(const Seeker &k, const std::string &want, const std::string &have) {
  NSData *was = [NSData dataWithContentsOfFile:N(k.keep + "/" + Library::idOf(want) + ".wave")]; uint32_t hd[4] = {0}; if (was.length < 16) return false; std::memcpy(hd, was.bytes, 16); const size_t at = 16 + (size_t)hd[3] * 4; if (hd[0] != 0x4B414550 || hd[1] < 1 || hd[1] > 65536 || was.length <= at) return false;
  auto a = Library::decode(have, k.rate); if (!a) return false; const auto p = picture(*a, (int)hd[1]); return p.size() == was.length - at && !std::memcmp(p.data(), (const char *)was.bytes + at, p.size());
}
// The right one of all that are called the same. Best is one that lies in a folder with the same name, too. If there is nothing but its name, it has to be the only one, or the sound the library remembers. sure: that isn't enough either, it has to be proven.
// Stems are called the same in every song, so of them the name alone says nothing, unless you chose the very folder they lie in (near)
std::string pick(const Seeker &k, const std::string &want, std::vector<std::string> have, const std::set<std::string> &near, bool sure, bool &several) {
  int best = 0; std::vector<std::string> top; std::sort(have.begin(), have.end(), [](const std::string &x, const std::string &y) { return x.size() != y.size() ? x.size() < y.size() : x < y; });
  for (auto &h : have) { const int a = alike(want, h); if (a > best) { best = a; top.clear(); } if (a == best) top.push_back(h); }
  if (top.empty()) return ""; const bool one = std::all_of(top.begin(), top.end(), [&](const std::string &h) { return same(h, top[0]); }); if (best > 1 && one) return top[0];
  for (size_t i = 0; i < have.size() && i < 12; i++) if (proven(k, want, have[i])) return have[i]; if (sure) return "";
  if (one && (want.rfind("Stems/", 0) || near.count(above(top[0])))) return top[0]; several = !one; return "";
}
// It gets its name when it is whole, not before. What lies there already stays
bool put(const std::string &from, const std::string &to) {
  struct stat st; char real[PATH_MAX]; if (!lstat(to.c_str(), &st) || !realpath(from.c_str(), real)) return false; [NSFileManager.defaultManager createDirectoryAtPath:N(above(to)) withIntermediateDirectories:YES attributes:nil error:nil];
  const std::string half = above(to) + "/." + U(NSUUID.UUID.UUIDString) + ".part"; if ((clonefile(real, half.c_str(), 0) && ![NSFileManager.defaultManager copyItemAtPath:@(real) toPath:N(half) error:nil]) || renamex_np(half.c_str(), to.c_str(), RENAME_EXCL)) { unlink(half.c_str()); return false; } return true;
}
// Folders nobody keeps sounds in: programs, and the libraries of other programs, for which macOS would ask you first
bool closed(const std::string &path, const std::string &n) { static const std::string home = std::string(NSHomeDirectory().UTF8String) + "/Library"; static const std::set<std::string> NOT = {"app", "framework", "bundle", "component", "vst", "vst3", "plugin", "photoslibrary", "tvlibrary", "imovielibrary"}; const size_t p = n.rfind('.'); return path == home || (p != std::string::npos && NOT.count(spelled(n.substr(p + 1)))); }
void walk(Seeker &k, const std::string &d, bool deeper, int deep, std::map<std::string, std::vector<std::string>> &have, std::set<std::pair<dev_t, ino_t>> &been) {
  struct stat st; if (k.stop || deep > 24 || stat(d.c_str(), &st) || !been.insert({st.st_dev, st.st_ino}).second) return; DIR *h = opendir(d.c_str()); if (!h) return; std::vector<std::string> in;          /* a folder with a link to itself in it is read once */
  while (dirent *e = readdir(h)) {
    const std::string n = e->d_name; if (n[0] == '.') continue; if (k.stop || ++k.seen > MOST) break; const std::string f = d + "/" + n; int is = e->d_type; if (is != DT_DIR && is != DT_REG) { if (stat(f.c_str(), &st)) continue; is = S_ISDIR(st.st_mode) ? DT_DIR : S_ISREG(st.st_mode) ? DT_REG : DT_UNKNOWN; }
    if (is == DT_DIR) { if (deeper && !closed(f, n)) in.push_back(f); } else if (is == DT_REG && Library::audio(n)) if (auto i = have.find(spelled(n)); i != have.end()) i->second.push_back(f);
  }
  closedir(h); for (auto &f : in) walk(k, f, true, deep + 1, have, been);
}
// The search itself. from: files and folders that were chosen; nothing for the first look, among the samples
void search(Seeker &k, const std::vector<std::string> &from) {
  std::map<std::string, std::vector<std::string>> have; for (auto &w : k.want) have[spelled(lastOf(w))]; std::set<std::pair<dev_t, ino_t>> been; std::set<std::string> near; std::string file; const bool first = from.empty(); k.twice.clear();
  if (first) { for (auto &m : k.mine) if (auto i = have.find(spelled(lastOf(m))); i != have.end()) i->second.push_back(m); }
  else for (std::string f : from) { while (f.size() > 1 && f.back() == '/') f.pop_back(); struct stat st; if (stat(f.c_str(), &st)) continue; if (S_ISDIR(st.st_mode)) { near.insert(f); walk(k, f, true, 0, have, been); } else if (Library::audio(lastOf(f))) { file = f; near.insert(above(f)); if (k.want.size() > 1) walk(k, above(f), false, 0, have, been); } }
  std::vector<std::string> left; std::string by; if (!file.empty()) { for (auto &w : k.want) if (spelled(lastOf(w)) == spelled(lastOf(file)) && (by.empty() || w == k.one)) by = w; if (by.empty()) by = k.want.size() == 1 ? k.want[0] : k.one; }          /* a file that was chosen itself is the sound you were asked for, whatever it is called now */
  for (auto &w : k.want) {
    bool several = false; const std::string to = k.base + "/" + w, f = k.stop ? "" : !file.empty() && w == by ? file : pick(k, w, have[spelled(lastOf(w))], near, first, several); if (several) k.twice.push_back(w); if (f.empty() || !put(f, to)) { left.push_back(w); continue; }
    if (spelled(lastOf(f)) != spelled(lastOf(w)) && !Library::decode(to, k.rate, nullptr, nullptr, 1)) { unlink(to.c_str()); left.push_back(w); continue; }          /* another kind of file under the old name, and it can't be read there: what was just copied goes again */
    if (!w.rfind("Stems/", 0)) put(above(f) + "/.tempo", above(to) + "/.tempo"); k.got.push_back(w); if (first) k.place = above(f).size() > k.base.size() ? above(f).substr(k.base.size() + 1) : "";          /* the tempo of stems is kept beside them (stems.mm) */
  }
  k.want = left;
}
}  // namespace

// The sounds of a song that have gone or can't be read, and the tracks that play them
std::map<std::string, std::set<int>> Control::lostOf(const Project &p) {
  std::map<std::string, std::set<int>> v; std::map<std::string, bool> been; auto gone = [&](const std::string &f) { if (f.empty()) return false; auto i = been.find(f); return i != been.end() ? i->second : (been[f] = lib.missing(f) || lib.failed(f)); };
  for (auto &[s, m] : p.heads) if (s < USERHEADS) { for (auto &c : m.clips) if (p.startOf(c.sec) >= 0) { if (c.tk) { for (auto &t : c.tk->all) if (gone(t.file)) v[t.file].insert(s); } else if (gone(c.file)) v[c.file].insert(s); } if (hasPads(m.type)) for (auto &q : m.pads) if (gone(q.file)) v[q.file].insert(s); } return v;
}
void Control::seek(std::shared_ptr<Seeker> k, std::vector<std::string> from) {
  auto ok = alive; k->over = false; if (from.empty()) { k->mine.clear(); for (auto &s : lib.list()) if (!s.bad) k->mine.push_back(lib.path(s.file)); }
  else dispatch_after(dispatch_time(DISPATCH_TIME_NOW, (int64_t)(.7 * NSEC_PER_SEC)), dispatch_get_main_queue(), ^{ if (*ok && !k->over && !k->stop) tell(@{@"t": @"finding", @"in": N(k->in)}); });
  dispatch_async(dispatch_get_global_queue(QOS_CLASS_USER_INITIATED, 0), ^{ @autoreleasepool { search(*k, from); } dispatch_async(dispatch_get_main_queue(), ^{ k->over = true; if (!*ok) return; for (auto &f : k->got) lib.retry(f); if (!k->got.empty()) lib.scan(); if (from.empty() && !k->want.empty() && !k->stop && askFiles) seekIn(k); else seekSay(k, false); }); });
}
// It isn't among the samples: where else?
void Control::seekIn(std::shared_ptr<Seeker> k) {
  auto ok = alive; const std::string n = lastOf(k->one.empty() ? k->want[0] : k->one); askSay = k->want.size() == 1 ? "Choose “" + n + "”, or a folder to look in. The folders inside it are searched as well" : "Choose a folder to look in for the " + std::to_string(k->want.size()) + " missing sounds, “" + n + "” among them. The folders inside it are searched as well"; askWord = "Look Here";
  askFiles([this, ok, k](std::vector<std::string> v) { if (!*ok) return; std::erase(v, std::string()); if (v.empty()) return seekSay(k, true); struct stat st; k->in = lastOf(!stat(v[0].c_str(), &st) && S_ISDIR(st.st_mode) ? v[0] : above(v[0])); seek(k, v); });
}
void Control::seekSay(std::shared_ptr<Seeker> k, bool no) { tell(@{@"t": @"found", @"got": namesOf(k->got), @"left": namesOf(k->want), @"twice": namesOf(k->twice), @"bad": namesOf(k->bad), @"f": k->want.empty() ? @"" : N(Library::idOf(std::count(k->want.begin(), k->want.end(), k->one) ? k->one : k->want[0])), @"in": N(k->in), @"place": N(k->place), @"ours": @(k->ours), @"crate": @(k->crate), @"stop": @(k->stop.load()), @"no": @(no)}); }

// What would be silent in what is about to be written, and why. The page has the words for it (web/js/missing.js)
NSDictionary *Control::quietIn(const Bounce &z) {
  const Project &p = z.p; const bool own = !z.out.empty() && z.out[0].own, mix = !own && !z.out.empty() && z.out[0].slot < 0; std::map<std::string, bool> been; std::set<std::string> here, bare; std::map<std::string, std::vector<std::string>> lostOn; bool any = false; NSMutableArray *quiet = [NSMutableArray new], *lost = [NSMutableArray new], *solo = [NSMutableArray new];
  const std::function<bool(const std::string &)> gone = [&](const std::string &f) { auto i = been.find(f); if (i == been.end()) i = been.emplace(f, !lib.holds(f) && (lib.missing(f) || lib.failed(f))).first; return i->second; }, none = [](const std::string &) { return false; }; const std::vector<Stretch> all = playedIn(p, z.a, z.b, z.way ? z.about : 0);
  auto crackles = [](const HeadM &m) { return std::any_of(m.rack.begin(), m.rack.end(), [](const DevM &d) { return d.on && d.type == DV_RELIC; }); };                    // an old record is heard without music, too
  for (auto &[s, m] : p.heads) if (s < USERHEADS && m.solo) [solo addObject:N(m.name)];
  static const char *FIVE[NCREW] = {"Drums", "Bass", "Music", "Vocals", "FX"}; const Crewed five = crewed(p); for (int g = 0; g < NCREW; g++) if (p.partSolo >> g & 1 && std::any_of(p.heads.begin(), p.heads.end(), [&](auto &q) { return q.first < USERHEADS && five.alone >> q.first & 1 && crewOf(p, q.first) == g; })) [solo addObject:N(std::string("the part ") + FIVE[g])];          // the five parts of the mixer. One with nothing in it silences nobody
  for (auto &[s, m] : p.heads) {
    if (s >= USERHEADS || m.type == T_NONE || m.type == T_NERVE || m.type == T_GROUP) continue; std::vector<Stretch> at = all; if (own) { auto o = std::find_if(z.out.begin(), z.out.end(), [s = s](const Bounce::Out &q) { return q.slot == s; }); if (o == z.out.end()) continue; at = {{o->a, o->b}}; }
    here.clear(); int has = playsIn(p, s, m, at, m.ice ? none : gone, here); /* frozen: it plays from what it sounded like, whatever has become of its samples since */ if (crackles(m)) has = 1; std::string why, of; auto g = m.out >= 0 ? p.heads.find(m.out) : p.heads.end(); const HeadM *in = g == p.heads.end() ? nullptr : &g->second;
    if (!has) why = "empty"; else if (!own) { const int g5 = crewOf(p, s); if (m.off) why = "power"; else if (in && in->off) why = "groupPower"; else if (m.mute) why = "mute"; else if (in && in->mute) why = "group"; else if (five.hushed >> s & 1) why = "part"; else if (solo.count && !m.solo && !(in && in->solo) && !(five.alone >> s & 1)) why = "solo"; else if (fallen(p, m, at)) why = "down"; else if (in && mix && fallen(p, *in, at)) why = "groupDown"; else if (five.dB[(size_t)s] <= -59.5f) why = "partDown"; if (why.rfind("group", 0) == 0) of = in->name; else if (why.rfind("part", 0) == 0) of = FIVE[g5]; }
    if (why.empty()) { for (auto &f : here) { lostOn[f].push_back(m.name); if (m.type != T_HAMMER) bare.insert(f); } why = has == -1 ? "off" : has == -2 ? "lost" : ""; if (why.empty() && m.type == T_PLUGIN && !plug(s) && !m.ice) { why = "plug"; of = m.au.name; } }          /* its plug-in isn't on this Mac, or none was loaded */  if (why.empty()) any = true; else [quiet addObject:@{@"h": @(s), @"n": N(m.name), @"why": N(why), @"of": N(of)}];
  }
  if (!own) for (auto &[s, m] : p.heads) if (m.strange) [quiet addObject:@{@"h": @(s), @"n": N(m.name), @"why": @"newer", @"of": @""}];
  if (!own) for (auto &[s, m] : p.heads) any |= crackles(m) && (s == H_OUT || (m.type == T_GROUP && !m.mute && !m.off && !fallen(p, m, all)));
  std::string kind; double bpm = 0; for (auto &[f, on] : lostOn) { NSMutableArray *who = [NSMutableArray new]; for (auto &n : on) [who addObject:N(n)]; /* own: only drum machines play it, and they have a drum of their own for that */ [lost addObject:@{@"f": N(Library::idOf(f)), @"n": N(lastOf(f)), @"on": who, @"bad": @(!lib.missing(f)), @"own": @(!bare.count(f)), @"ours": @(Forge::known(f, kind, bpm))}]; }
  return @{@"all": @(!any), @"quiet": quiet, @"lost": lost, @"solo": solo, @"making": forging ? @[@(forged), @(toForge)] : @[], @"plugs": @(!noPlugins)};
}
// c: missing. do: find (f: the sound that was pointed at, or all of them; crate: those of the records that nobody could hear), stop. The answer is `found`, and `finding` while it takes long
// c: bounceLook. Everything as with bounce, and n, which comes back with the answer; daw: it is about the folder for another DAW. Nothing is written
bool Control::missingDo(std::shared_ptr<Client> who, NSDictionary *j, const std::string &c) {
  if (c == "bounceLook") {
    NSMutableDictionary *a = [@{@"t": @"bounceLook", @"n": @(I(j[@"n"])), @"why": @""} mutableCopy]; std::shared_ptr<Project> from; if (I(j[@"daw"])) { from = std::make_shared<Project>(P); from->partSolo = 0; for (auto &[s, m] : from->heads) m.solo = false; }          /* the folder for another DAW: a solo is for listening, and leaves nobody out of it (formats.mm) */ bounceStart(j, from, [&](const Bounce *q, const std::string &why) { if (!q) { a[@"why"] = N(why); return; } [a addEntriesFromDictionary:quietIn(*q)]; if (U(j[@"what"]) != "regions") return; NSMutableArray *l = [a[@"quiet"] mutableCopy]; for (id x in A(j[@"regs"])) { const int s = I(O(x)[@"h"], -1); const auto i = q->p.heads.find(s); if (i != q->p.heads.end() && laysOut(i->second) && A(O(x)[@"ids"]).count && std::none_of(q->out.begin(), q->out.end(), [&](const Bounce::Out &o) { return o.slot == s; })) [l addObject:@{@"h": @(s), @"n": N(i->second.name), @"why": @"waits", @"of": @""}]; }          /* regions past the end of their section: there is no file of them */ a[@"quiet"] = l; }); if (who) srv.text(*who, J(a)); return true;
  }
  if (c != "missing") return false; const std::string w = U(j[@"do"]), id = U(j[@"f"]);
  if (w == "stop") { if (seeker) seeker->stop = true; }
  else if (w == "find") {
    if (seeker && !seeker->over) seeker->stop = true; auto k = std::make_shared<Seeker>(); seeker = k; k->base = lib.root; k->keep = lib.cache; k->rate = lib.rate; std::set<std::string> all; std::string kind; double bpm = 0;
    if ((k->crate = I(j[@"crate"]))) { for (auto &d : crate.list) if (d.bare && !d.own) if (auto p = crateRead(d.id)) for (auto &[f, on] : lostOf(*p)) all.insert(f); } else for (auto &[f, on] : lostOf(P)) all.insert(f);
    for (auto &f : all) { if (Forge::known(f, kind, bpm)) k->ours = true; else if (!lib.missing(f)) k->bad.push_back(f); else { k->want.push_back(f); if (Library::idOf(f) == id) k->one = f; } }
    if (k->ours && !forging && (!getenv("CHIMERA_DAW_HOME") || getenv("CHIMERA_DAW_FORGE"))) forge(true); if (k->want.empty()) seekSay(k, false); else seek(k, {});          /* the app's own sounds are nowhere else: it makes them again */
  }
  return true;
}
}  // namespace ch
