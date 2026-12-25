// At home in it: the settings, the songs you had open last, and the ways to begin a new one. What the page shows of it: start.js, settings.js.
//
// Everything here belongs to the app and to the one who sits at it, never to a song. A file that can't be read is left where it is, and the app goes on as if there were none.
#import "control.h"
#import "util.h"
#import "speakers.h"
#include <sys/stat.h>

namespace ch {
static NSDictionary *readJson(const std::string &from) { NSData *d = [NSData dataWithContentsOfFile:N(from)]; id j = d ? [NSJSONSerialization JSONObjectWithData:d options:NSJSONReadingMutableContainers error:nil] : nil; return O(j); }
static bool writeJson(const std::string &to, id j) { if (![NSJSONSerialization isValidJSONObject:j]) return false; NSData *d = [NSJSONSerialization dataWithJSONObject:j options:NSJSONWritingSortedKeys error:nil]; return d && [d writeToFile:N(to) options:NSDataWritingAtomic error:nil]; }
static bool lies(const std::string &f) { struct stat st; return !stat(f.c_str(), &st); }

// ---------------------------------------------------------------- the settings
double Control::opt(NSString *k, double d) const { id v = home.set[k]; return [v isKindOfClass:NSNumber.class] ? [v doubleValue] : d; }
std::string Control::optSay(NSString *k, const std::string &d) const { id v = home.set[k]; return [v isKindOfClass:NSString.class] ? U(v) : d; }
void Control::homeOpen() {
  home.set = [readJson(support + "/settings.json") mutableCopy] ?: [NSMutableDictionary new]; home.seen.clear();
  for (id x in A(readJson(support + "/recent.json")[@"songs"])) { NSDictionary *d = O(x); Home::Seen s; s.path = U(d[@"path"]); s.title = cut(U(d[@"title"]), 200); s.at = D(d[@"at"]); s.bpm = clampv(D(d[@"bpm"], 174), 20., 400.); s.pic = O(d[@"pic"]); if (!s.path.empty() && home.seen.size() < Home::MOST) home.seen.push_back(s); }
}
void Control::homeSave() {
  NSMutableArray *l = [NSMutableArray new]; for (auto &s : home.seen) [l addObject:@{@"path": N(s.path), @"title": N(s.title), @"at": @(s.at), @"bpm": @(s.bpm), @"pic": s.pic ?: @{}}]; writeJson(support + "/recent.json", @{@"songs": l});
}
// What the pages are told of it, when they come in and whenever something changes
NSDictionary *Control::homeJson() {
  NSMutableArray *l = [NSMutableArray new], *t = [NSMutableArray new]; for (auto &s : home.seen) if (lies(s.path)) [l addObject:@{@"path": N(s.path), @"title": N(s.title), @"at": @(s.at), @"bpm": @(s.bpm), @"pic": s.pic ?: @{}, @"now": @(s.path == P.file), @"kept": @(s.path.find("/Kept songs/") != std::string::npos)}];
  for (NSString *f in [[NSFileManager.defaultManager contentsOfDirectoryAtPath:N(homeDir("Templates")) error:nil] sortedArrayUsingSelector:@selector(localizedStandardCompare:)]) if ([f.pathExtension isEqual:@"chimeradaw"]) { NSDictionary *q = readJson(homeDir("Templates") + "/" + U(f.stringByDeletingPathExtension) + ".pic"); [t addObject:@{@"name": f.stringByDeletingPathExtension, @"bpm": q[@"bpm"] ?: @0, @"pic": O(q[@"pic"])}]; if (t.count >= 60) break; }
  return @{@"t": @"home", @"set": [home.set copy], @"songs": l, @"mine": t, @"first": @(home.first), @"asks": @(home.asks)};
}
void Control::homeTell() { home.now = P.file; tell(homeJson()); }
std::string Control::homeDir(const char *what) const { return support + "/" + what; }

// ---------------------------------------------------------------- a song as a small picture
// Its sections, and for every track where along the song it plays: [type, place, color, name, from, to, from, to, …] in beats. start.js draws it
NSDictionary *Control::sketchOf(const Project &p) {
  NSMutableArray *sec = [NSMutableArray new], *rows = [NSMutableArray new]; for (auto &s : p.sec) [sec addObject:@[@(std::max<int>(1, s.bars)), @(s.kind)]]; std::vector<std::pair<float, int>> by; for (auto &[s, m] : p.heads) if (s < USERHEADS && m.type != T_NERVE && m.type != T_GROUP) by.push_back({m.ord >= 0 ? m.ord : (float)s, s}); std::sort(by.begin(), by.end());
  for (auto &[o, s] : by) { const HeadM &m = p.heads.at(s); std::vector<std::pair<double, double>> v; if (m.type == T_TRACK) { for (auto &c : m.clips) if (const double a = p.startOf(c.sec); a >= 0 && !c.mute) v.push_back({a + c.at, a + c.at + c.len}); } else { double a = 0; for (auto &z : p.sec) { const double n = std::max<int>(1, z.bars) * 4.; const int l = z.letter[s]; bool any = false; if (l >= 0 && l < LETTERS) for (auto &w : m.letters[(size_t)l].lane) for (auto &q : w.s) any |= q.on; if (any) v.push_back({a, a + n}); a += n; } }
    std::sort(v.begin(), v.end()); NSMutableArray *r = [@[@(m.type), @(s), @(m.ink), N(cut(m.name, 24))] mutableCopy]; double a = -1, b = -1; auto put = [&] { if (b > a) { [r addObject:@((int)std::lround(a))]; [r addObject:@((int)std::max(std::lround(a) + 1, std::lround(b)))]; } }; for (auto &[x, y] : v) { if (b >= 0 && x <= b + std::max(.3, p.total() / 150)) b = std::max(b, y); else { put(); a = x; b = y; } } put(); [rows addObject:r]; if (rows.count >= 14) break; }
  return @{@"sec": sec, @"rows": rows};
}

// ---------------------------------------------------------------- the songs you had open last
void Control::homeSeen(const std::string &path, const Project &p) {
  if (path.empty()) return; auto &l = home.seen; l.erase(std::remove_if(l.begin(), l.end(), [&](const Home::Seen &s) { return s.path == path; }), l.end()); l.insert(l.begin(), {path, p.title, NSDate.date.timeIntervalSince1970, p.bpm, sketchOf(p)}); if (l.size() > Home::MOST) l.resize(Home::MOST); homeSave(); homeTell();
}

// ---------------------------------------------------------------- beginning
// Nothing in it but one long section, which goes round until there is more. The knobs of the section stand in the middle, so nothing you put in it is bent before you ask for it
// A track with nothing written in it, for a part of your own: all eight patterns are there, and empty. It says whether this is a kind of track that has any. A pattern to play into is two bars long, one of steps shows one bar
bool Control::unwritten(HeadM &m) { if (m.type == T_TRACK || m.type == T_NERVE || m.type == T_OMEN || m.type == T_LOOP || m.type == T_GROUP) return false; for (Letter &l : m.letters) { l = Letter(); if (!hasPads(m.type)) for (Lane &n : l.lane) n.len = 32; } return true; }
Project Control::emptySong() {
  Project p; p.bpm = 120; p.bare = true; waysOut(p); Section s; std::snprintf(s.name, sizeof s.name, "PART 1"); s.bars = 16; s.kind = K_CALM; p.sec.push_back(s); p.tag(); return p;
}
// A new song takes the place of the one that is open, which is kept if it lies in no file yet
void Control::homeBegin(Project p) {
  writeOff(); const std::string was = P.title, kept = keepCopy(); capture(); snap(""); p.doc = ++docs; p.file.clear(); p.record.clear(); apply(p); built[P.doc] = P; dirty = false; tellKept(kept, was); if (changedTitle) changedTitle();
}
// Who begins a track wants to stay with it: whatever puts the next song on by itself is switched off, and that is said
void Control::homeStays() { const bool n = night.on, a = crate.automatic; if (n) nightGo(false); if (a) { crate.automatic = false; crateTell(); } if (n || a) toast(std::string(n ? "Endless" : "Auto-mix") + " is off now, so nothing takes the place of your new song"); }
// as: empty, or a template of yours by its name. Without it: the song the app comes with
void Control::homeNew(NSDictionary *j) {
  const std::string as = U(j[@"as"]), title = safe(cut(U(j[@"title"]), 80)); Project p; if (as.empty()) return fresh();
  if (as == "empty") p = emptySong(); else { const std::string f = homeDir("Templates") + "/" + safeName(U(j[@"name"])) + ".chimeradaw"; NSDictionary *q = readJson(f); if (!fromFile(q, p)) { toast("That template can't be read", true); return; } if (p.vis.empty()) p.vis = visOf(q, true); p.takes = nullptr; p.life = {}; } if (!title.empty()) p.title = title; p.named = false; homeStays(); homeBegin(p);
}
// The song as it is now, as a template: it is opened as a new song without a file, so the template itself stays what it is
void Control::homeTemplate(const std::string &name) {
  const std::string n = safeName(cut(name, 60)), dir = homeDir("Templates"), f = dir + "/" + n + ".chimeradaw"; if (n.empty()) return; [NSFileManager.defaultManager createDirectoryAtPath:N(dir) withIntermediateDirectories:YES attributes:nil error:nil]; NSMutableDictionary *o = [toFile() mutableCopy]; [o removeObjectsForKeys:@[@"takes", @"life"]];          /* what was once made of it, and what it was before, belong to that song alone */
  if (!writeJson(f, o)) { toast("Couldn't keep it as a template", true); return; } nightKeeps(P); writeJson(dir + "/" + n + ".pic", @{@"bpm": @(P.bpm), @"pic": sketchOf(P)}); toast("“" + n + "” is a template now. You find it under New Song"); homeTell();
}

bool Control::homeDo(std::shared_ptr<Client> who, NSDictionary *j, const std::string &c) {
  if (c != "home") return false; const std::string w = U(j[@"do"]);
  if (w == "shown") home.first = home.asks = false;
  else if (w == "folder") {          // one of the app's own folders, shown in the Finder: from a short list, never a path that a page names
    const std::string k = U(j[@"what"]), f = k == "samples" ? lib.root : k == "crate" ? crateDir() : k == "music" ? music : k == "app" ? support : k == "patches" ? homeDir("Patches") : ""; if (f.empty()) return true; [NSFileManager.defaultManager createDirectoryAtPath:N(f) withIntermediateDirectories:YES attributes:nil error:nil]; if (!getenv("CHIMERA_DAW_HOME")) [NSWorkspace.sharedWorkspace openURL:[NSURL fileURLWithPath:N(f)]]; else tell(@{@"t": @"folder", @"what": N(k), @"path": N(f)});
  } else if (w == "caps") { if (who) srv.text(*who, J(@{@"t": @"caps", @"of": keycaps()}));          // what is printed on the keys (keycaps.mm)
  } else if (w == "outs") {          // which outputs there are at this moment, which one is used, and how far behind the sound comes out of it
    NSMutableArray *l = [NSMutableArray new]; for (auto &s : speakerList()) [l addObject:@{@"uid": N(s.uid), @"name": N(s.name)}]; NSDictionary *o = @{@"t": @"outs", @"list": l, @"mac": N(speakerMac().name), @"now": N(home.plays), @"frames": @(home.frames), @"late": @(outLatency)}; if (who) srv.text(*who, J(o)); else tell(o);
  }
  else if (w == "set") { NSString *k = j[@"k"]; if (![k isKindOfClass:NSString.class] || k.length > 60) return true; id v = j[@"v"]; if ([v isKindOfClass:NSNumber.class] || ([v isKindOfClass:NSString.class] && [v length] < 2000)) home.set[k] = v; else [home.set removeObjectForKey:k]; writeJson(support + "/settings.json", home.set); homeTell(); }
  else if (w == "open") { const std::string f = U(j[@"path"]); for (auto &s : home.seen) if (s.path == f) { if (!lies(f)) toast("“" + s.title + "” isn't where it was. Open… finds it", true); else open(f); break; } }          /* only what is on the list: a page never says by itself which file of yours is to be read */
  else if (w == "forget") { const std::string f = U(j[@"path"]); auto &l = home.seen; l.erase(std::remove_if(l.begin(), l.end(), [&](const Home::Seen &s) { return f.empty() || s.path == f; }), l.end()); homeSave(); homeTell(); }
  else if (w == "template") homeTemplate(U(j[@"name"]));
  else if (w == "templateOff") { const std::string n = safeName(U(j[@"name"])), f = homeDir("Templates") + "/" + n; const bool test = getenv("CHIMERA_DAW_HOME"); if (!n.empty() && lies(f + ".chimeradaw")) { if (test ? !unlink((f + ".chimeradaw").c_str()) : [NSFileManager.defaultManager trashItemAtURL:[NSURL fileURLWithPath:N(f + ".chimeradaw")] resultingItemURL:nil error:nil]) { unlink((f + ".pic").c_str()); toast(test ? "“" + n + "” is gone" : "“" + n + "” is in the Trash"); } else toast("Couldn't move it to the Trash", true); } homeTell(); }
  return true;
}
}  // namespace ch
