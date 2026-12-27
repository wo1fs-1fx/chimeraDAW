// Patches: the instrument of a track with its devices and its mix, kept as a small file of its own, to be put on any track of this song or of another. What is played stays with the song: the notes, the regions, the color, the group a track is in,
// what turns its knobs. A patch of a track without an instrument, one with regions or a group, is its devices and its mix alone, and goes on any track.
//
// Yours lie in Patches, one file each: `head` in it is a track as a song file has it (control.mm, fileOf), without what belongs to the song. Ours are in the page (web/js/patches.js), which sends what is in them. Whatever you have turned on the
// mixer yourself stays as you turned it, and the fader keeps the distance you gave it: a track remembers what its patch came with (Worn, in model.h).
#import "control.h"
#import "util.h"
#include <regex>
#include <sys/stat.h>

namespace ch {
static bool sings(int type) { return type != T_TRACK && type != T_GROUP && type != T_NERVE; }          // has an instrument of its own
static NSDictionary *patchIn(const std::string &file) { NSData *d = [NSData dataWithContentsOfFile:N(file)]; NSDictionary *o = O(d ? [NSJSONSerialization JSONObjectWithData:d options:0 error:nil] : nil); NSDictionary *h = [o[@"chimera"] isEqual:@"patch"] ? O(o[@"head"]) : nil; const int t = I(h[@"type"]); return t > T_NONE && t < T_ECHO && t != T_NERVE ? h : nil; }
static NSDictionary *plugOf(NSDictionary *au) { NSMutableDictionary *d = [NSMutableDictionary new]; for (NSString *k in @[@"type", @"sub", @"man", @"name", @"maker"]) if (au[k]) d[k] = au[k]; return d; }          // which plug-in it is, without what it is set to
static float gives(const HeadM &m, int i) {          // what a knob of the mix stood at before anybody turned it: as its patch gave it, or Auto Song, or as its instrument comes. i: one of the six, then what goes to A and to B
  if (!m.worn.name.empty()) return m.worn.mix[(size_t)i]; if (auto g = m.gavePar.find(i); g != m.gavePar.end()) return g->second; if (i >= P_OWN) return 0; const TypeInfo *t = typeInfo(m.type); return t && i < t->np ? t->spec[i].def : m.par[(size_t)i];
}

// A track as it lies in a patch
NSDictionary *Control::patchOf(const HeadM &of) {
  Project q; HeadM &m = q.heads[0]; m = of; m.name = "patch"; m.letters = freshHead(T_TRACK).letters; m.clips.clear(); m.rides.clear(); m.out = m.heed = m.ink = m.crew = -1; m.mute = m.solo = m.hide = m.off = false; m.ice.reset(); m.worn = {}; NSMutableDictionary *d = [O(A(fileOf(q, false)[@"heads"]).firstObject) mutableCopy];
  [d removeObjectsForKeys:@[@"slot", @"name", @"letters", @"clips", @"mute", @"solo", @"x", @"y", @"ord", @"part", @"made", @"patch", @"dress", @"wear", @"gave", @"fresh"]]; return d;
}
// And back, read by the one who reads songs
bool Control::patchRead(NSDictionary *d, HeadM &m) {
  NSMutableDictionary *h = [O(d) mutableCopy]; if (!h.count) return false; h[@"slot"] = @0; [h removeObjectsForKeys:@[@"letters", @"clips", @"rides", @"out", @"heed", @"part", @"gave"]]; Project q; if (!fromFile(@{@"heads": @[h], @"sec": @[@{@"name": @"Patch", @"bars": @1}]}, q)) return false; auto i = q.heads.find(0); if (i == q.heads.end() || i->second.type == T_NERVE || i->second.strange) return false; m = i->second; return true;
}
// Yours, by name, with what the list shows of each. A file that hasn't changed isn't read again: the state of a plug-in in it can be large
NSArray *Control::patchList() {
  struct Line { double at = -1; NSDictionary *d = nil; }; static std::map<std::string, Line> known; NSMutableArray *l = [NSMutableArray new]; const std::string dir = homeDir("Patches"); for (NSString *f in [[NSFileManager.defaultManager contentsOfDirectoryAtPath:N(dir) error:nil] sortedArrayUsingSelector:@selector(localizedStandardCompare:)]) if ([f.pathExtension isEqual:@"patch"]) {
    const std::string p = dir + "/" + U(f); struct stat st; if (stat(p.c_str(), &st)) continue; const double at = (double)st.st_mtimespec.tv_sec + st.st_mtimespec.tv_nsec * 1e-9 + (double)st.st_size * 1e-3; Line &k = known[p]; if (k.at != at) { NSDictionary *h = patchIn(p); k = {at, h ? @{@"n": f.stringByDeletingPathExtension, @"type": @(I(O(h[@"levi"])[@"type"], I(h[@"type"]))) /* a LEVIATHAN lies in the file as what an older version can read, and says beside it what it is */, @"devs": @(A(h[@"rack"]).count + (h[@"insert"] ? 1 : 0) + A(h[@"plugs"]).count), @"sign": N(cut(U(h[@"sign"]), 16)), @"au": N(cut(U(O(h[@"au"])[@"name"]), 60)), @"plug": plugOf(O(h[@"au"]))} : nil}; } if (k.d) [l addObject:k.d]; } return l;
}
// n on the track h: the instrument, the devices and the mix of n, and everything else as it was
bool Control::patchPut(int h, const HeadM &n, const std::string &name) {
  auto it = P.heads.find(h); if (it == P.heads.end() || h >= USERHEADS || it->second.type == T_NERVE) return false; const std::string said = "“" + name + "”";
  if (sings(n.type) && sings(it->second.type) && n.type == T_PLUGIN) { if (std::none_of(host.entries.begin(), host.entries.end(), [&](auto &x) { return x.type == n.au.type && x.sub == n.au.sub && x.man == n.au.man; })) { toast(said + " plays " + (n.au.name.empty() ? "a plug-in" : n.au.name) + ", and that isn't on this Mac", true); return false; } if (noPlugins) { noPlugins = false; notice.clear(); } }
  capture(); snap(""); Project q = P; HeadM &m = q.heads[h]; const HeadM was = m; const bool whole = sings(n.type) && sings(was.type), alike = was.type == n.type && was.au.sub == n.au.sub && was.au.man == n.au.man; Worn w; w.name = cut(name, 60); w.play = n.play;
  // the mix: what you have turned stays, and the fader as far from this one's as it was from the last one's. A track of Auto Song keeps its low cut: what is under it is played by another track
  auto mix = [&](int i, float v, float &to) { const float g = gives(was, i), off = to - g; const bool turned = std::fabs(off) > 1e-3f * std::max(1.f, std::fabs(g)); w.mix[(size_t)i] = v; if (i == P_LEVEL) to = to <= -59.5f ? to : clampv(v + (turned ? off : 0), -60.f, 6.f); else if (!turned) to = i == P_LOWCUT && was.gavePar.count(i) ? std::max(to, v) : v; };
  std::vector<float> par = whole ? n.par : was.par; for (int i = 0; i < P_OWN && i < (int)par.size() && i < (int)n.par.size() && i < (int)was.par.size(); i++) { par[(size_t)i] = was.par[(size_t)i]; mix(i, n.par[(size_t)i], par[(size_t)i]); } for (int b = 0; b < 2; b++) mix(P_OWN + b, n.bus[(size_t)b], m.bus[(size_t)b]); m.par = par;
  if (was.play == was.worn.play) m.play = n.play; m.rack = n.rack; for (auto &d : m.rack) d.id = 0; plugsTo(m, plugsOf(n)); if (!n.sign.empty()) m.sign = n.sign; size_t gone = 0; std::erase_if(m.cables, [&](CableM &c) { return whole || c.dev; }); for (auto &c : n.cables) if ((whole || c.dev) && m.cables.size() < MAXCABLE) m.cables.push_back(c);
  gone = std::erase_if(m.rides, [&](RideM &r) { return r.dev || (whole && !alike && r.par >= P_OWN && r.par < P_BUS); });
  if (whole) { m.type = n.type; m.au = n.au; m.sample = n.sample; m.sampleBpm = n.sampleBpm; m.sampleSteps = n.sampleSteps; m.overview = n.overview; m.pads = n.pads; m.curve = n.curve; m.deep = n.deep; m.sound = n.sound.empty() ? w.name : n.sound; m.newer = otherSound(m.newer, n.newer); }
  // a track that is called what its instrument or its last patch is called is called after this one. One you gave a name keeps it
  if (whole) { auto root = [](const std::string &s) { return std::regex_replace(s, std::regex(" ([0-9]+|[A-Z])$"), ""); }; const TypeInfo *t = typeInfo(was.type); const std::string r = root(was.name); if (r == root(was.worn.name) || (t && r == t->title) || (was.type == T_PLUGIN && !strcasecmp(r.c_str(), was.au.name.c_str()))) { auto taken = [&](const std::string &s) { return std::any_of(q.heads.begin(), q.heads.end(), [&](auto &x) { return x.first != h && x.second.name == s; }); }; std::string s = cut(name, 40); for (int k = 2; taken(s) && k < 99; k++) s = cut(name, 36) + " " + std::to_string(k); m.name = s; } }
  m.worn = w; apply(std::move(q)); mark(); if (gone) toast((gone == 1 ? "The automation of one knob" : "The automation of " + std::to_string(gone) + " knobs") + " went with the old sound. Undo brings it back"); return true;
}

// {c: 'patch', do: 'list', or 'keep' (h, name), 'put' (h, and name for one of yours, or name and d for one of ours: what is in it), 'name' (name, to), 'bin' (name)}. Answers: {t: 'patches', list}, {t: 'patched', h, n} to whoever has put one on, and {t: 'patchKept', n} to whoever has kept one
bool Control::patchDo(std::shared_ptr<Client> who, NSDictionary *j, const std::string &c) {
  if (c != "patch") return false; const std::string w = U(j[@"do"]), name = safeName(cut(U(j[@"name"]), 60)), dir = homeDir("Patches"), f = dir + "/" + name + ".patch"; const int h = I(j[@"h"], -1); auto lies = [](const std::string &p) { struct stat st; return !stat(p.c_str(), &st); }; auto list = [&] { tell(@{@"t": @"patches", @"list": patchList()}); };
  if (w == "list") { if (who) srv.text(*who, J(@{@"t": @"patches", @"list": patchList()})); }
  else if (w == "keep") {
    auto i = P.heads.find(h); if (name.empty() || i == P.heads.end() || h >= USERHEADS || i->second.type == T_NERVE) return true; capture(); HeadM &m = i->second; NSDictionary *o = @{@"chimera": @"patch", @"head": patchOf(m)}; [NSFileManager.defaultManager createDirectoryAtPath:N(dir) withIntermediateDirectories:YES attributes:nil error:nil];
    NSData *d = [NSJSONSerialization isValidJSONObject:o] ? [NSJSONSerialization dataWithJSONObject:o options:NSJSONWritingSortedKeys error:nil] : nil; if (!d || ![d writeToFile:N(f) options:NSDataWritingAtomic error:nil]) { toast("Couldn't keep it as a patch", true); return true; } if (hasPads(m.type)) nightKeeps(P);
    m.worn.name = name; for (int k = 0; k < P_OWN && k < (int)m.par.size(); k++) m.worn.mix[(size_t)k] = m.par[(size_t)k]; for (size_t b = 0; b < 2; b++) m.worn.mix[P_OWN + b] = m.bus[b]; m.worn.play = m.play; mark(); tellHead(h); list(); if (who) srv.text(*who, J(@{@"t": @"patchKept", @"n": N(name)}));
  } else if (w == "put") {
    HeadM n; if (!patchRead(j[@"d"] ? O(j[@"d"]) : patchIn(f), n)) { toast("That patch can't be read", true); return true; } if (patchPut(h, n, name) && who) srv.text(*who, J(@{@"t": @"patched", @"h": @(h), @"n": N(name)}));
  } else if (w == "name") {
    const std::string to = safeName(cut(U(j[@"to"]), 60)), g = dir + "/" + to + ".patch"; if (name.empty() || to.empty() || !lies(f)) return true; if (lies(g) && strcasecmp(f.c_str(), g.c_str())) toast("There is a patch called “" + to + "” already", true); else if (rename(f.c_str(), g.c_str())) toast("Couldn't rename it", true); list();
  } else if (w == "bin" && !name.empty() && lies(f)) {
    const bool test = getenv("CHIMERA_DAW_HOME"); if (test ? !unlink(f.c_str()) : [NSFileManager.defaultManager trashItemAtURL:[NSURL fileURLWithPath:N(f)] resultingItemURL:nil error:nil]) toast(test ? "“" + name + "” is gone" : "“" + name + "” is in the Trash"); else toast("Couldn't move it to the Trash", true); list();
  } return true;
}
}  // namespace ch
