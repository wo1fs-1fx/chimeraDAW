// A finished song, or the stems of one, laid out as a song of ours: a track for every stem, cut into sections where the song changes, on our grid,
// at the tempo it was made at. From there on it is a song like any other: sections can be moved, held and jumped to, every stem has its devices and the
// nodes of the board, and its bars can be played with so that it never comes round the same way twice (engine/clips.h, Fresh).
//
// One file can be split into stems first, by the splitter that ChimeraMX has (Demucs) with the beat tracker it has (Beat This!): tools/split.py runs
// them with ChimeraMX's own packages and weights, wherever those are on this Mac, or from a copy the app keeps. A song ChimeraMX has already been
// through is taken with what it found: its stems, its tempo, its bar lines, its parts.
#import "control.h"
#import "util.h"
#include "../engine/grid.h"
#include <atomic>
#include <dirent.h>
#include <signal.h>
#include <sys/clonefile.h>
#include <sys/stat.h>

namespace ch {
namespace {
struct In { std::string path, base, track, kind; int rank = 13; std::string file; std::shared_ptr<Sample> s; int slot = -1, sync = SY_PITCH; };       // file: where it lives among the samples. slot, sync: the track it is on already and how that takes a change of pace, when a song is laid out again
struct Plan { bool ok = false, again = false, beatless = false; std::string error, title, how, dir; std::vector<std::string> notes; double bpm = 0, start = 0; std::vector<In> in; std::vector<Part> parts; int root = -1; bool minor = true; float sure = 0, bar = 0; };
// words: what says for sure what a stem is. weak: words that say it only when nothing else in the name does ("Vocal Top" is a vocal, "Drums Full" is the drums, "Tops" by itself is the hats)
struct Role { const char *track, *kind; int rank; const char *words, *weak; };
const Role ROLES[] = {{"Kick", "drums", 0, " kick kicks bd ", " "}, {"Snare", "drums", 1, " snare snares clap claps sd ", " "}, {"Hats", "drums", 2, " hat hats hihat hihats hh cymbal cymbals ride ", " tops top "}, {"Percussion", "drums", 3, " perc percs percussion tom toms shaker shakers ", " "}, {"Drums", "drums", 4, " drums drum break breaks kit ", " beat beats "},
  {"Sub", "bass", 5, " sub subs 808 808s ", " "}, {"Bass", "bass", 6, " bass basses reese ", " "}, {"Vocals", "vox", 7, " vocals vocal vox voice voices acapella acap adlib adlibs bvs ", " "}, {"Guitar", "synth", 8, " guitar guitars gtr ", " "}, {"Piano", "synth", 9, " piano rhodes organ ", " keys "},
  {"Lead", "synth", 10, " lead leads melody arp arps pluck plucks ", " "}, {"Pad", "synth", 11, " pad pads strings chords chord ", " "}, {"Synth", "synth", 12, " synth synths saw saws stab stabs ", " "}, {"Music", "synth", 13, " instrumental instruments melodic harmony ", " other music inst rest "},
  {"Effects", "fx", 14, " fx sfx effects riser risers impact impacts sweep sweeps ", " noise "}, {"Atmosphere", "atmos", 15, " atmos atmosphere ambience ambient amb texture textures foley ", " "}, {"Song", "mix", 20, " mix master mastered premaster ", " full song stereo bounce "}};
std::string lower(std::string s) { for (char &c : s) c = (char)tolower((unsigned char)c); return s; }
std::vector<std::string> wordsOf(const std::string &s) { std::vector<std::string> v; std::string w; for (unsigned char c : lower(s)) { if (isalnum(c) || c >= 128) w += (char)c; else if (!w.empty()) { v.push_back(w); w.clear(); } } if (!w.empty()) v.push_back(w); return v; }
const Role *roleOf(const std::string &word, bool weak) { const std::string w = " " + word + " "; for (auto &q : ROLES) if (strstr(weak ? q.weak : q.words, w.c_str())) return &q; return nullptr; }
const Role *roleIn(const std::string &text) { const auto w = wordsOf(text); for (int weak = 0; weak < 2; weak++) for (auto it = w.rbegin(); it != w.rend(); ++it) if (const Role *r = roleOf(*it, weak)) return r; return nullptr; }          // the last word that says it; a weak one only when no other does
bool isDir(const std::string &p) { struct stat st; return !stat(p.c_str(), &st) && S_ISDIR(st.st_mode); } bool isFile(const std::string &p) { struct stat st; return !stat(p.c_str(), &st) && S_ISREG(st.st_mode); }
std::string baseOf(const std::string &p) { const size_t a = p.rfind('/'), b = p.rfind('.'); return p.substr(a == std::string::npos ? 0 : a + 1, b == std::string::npos || (a != std::string::npos && b < a) ? std::string::npos : b - (a == std::string::npos ? 0 : a + 1)); }
std::string dirOf(const std::string &p) { const size_t a = p.rfind('/'); return a == std::string::npos || a == 0 ? "/" : p.substr(0, a); }
std::vector<std::string> audioIn(const std::string &dir) { std::vector<std::string> v; if (DIR *h = opendir(dir.c_str())) { while (dirent *e = readdir(h)) if (e->d_name[0] != '.' && Library::audio(e->d_name) && isFile(dir + "/" + e->d_name)) v.push_back(dir + "/" + e->d_name); closedir(h); } std::sort(v.begin(), v.end()); return v; }
std::string trim(std::string s) { const char *junk = " -_.,()[]"; while (!s.empty() && strchr(junk, s.back())) s.pop_back(); size_t a = 0; while (a < s.size() && strchr(junk, s[a])) a++; s = s.substr(a); for (const char *pr : {"()", "[]"}) if (std::count(s.begin(), s.end(), pr[0]) > std::count(s.begin(), s.end(), pr[1])) s += pr[1]; return s; }          // a bracket that was opened is closed again
std::string cap(std::string s) { if (!s.empty()) s[0] = (char)toupper((unsigned char)s[0]); return s; }
std::string tempoText(double bpm) { char b[40]; std::snprintf(b, sizeof b, std::fabs(bpm - std::round(bpm)) < 5e-4 ? "%.0f" : "%.2f", bpm); return b; }
bool under(const std::string &file, const std::string &dir) { return !dir.empty() && file.size() > dir.size() + 1 && !file.compare(0, dir.size(), dir) && file[dir.size()] == '/'; }
// The folder of a song that ChimeraMX has been through: it holds analysis.json, and its stems under stems/. Given that folder or anything in it
std::string mxFolder(std::string p) { if (!isDir(p)) p = dirOf(p); for (int up = 0; up < 3 && p.size() > 1; up++, p = dirOf(p)) if (isFile(p + "/analysis.json")) return p; return ""; }

// Who is who: the word that says what a stem is, and what the names have in common is the song's, whether it comes first ("Wolf_Drums") or last ("Drums - Wolf Song").
// note: what was left out, if anything: the whole song beside its own stems would play everything twice
void name(std::vector<In> &v, std::string &title, const std::string &folder, std::string &note) {
  auto same = [](char a, char b) { return tolower((unsigned char)a) == tolower((unsigned char)b); }; auto wordy = [](char c) { return isalnum((unsigned char)c) || (unsigned char)c >= 128; };
  for (auto &x : v) x.base = Library::plain(baseOf(x.path)); std::string pre = v.empty() ? "" : v[0].base, suf = pre; for (auto &x : v) { size_t k = 0; while (k < pre.size() && k < x.base.size() && same(pre[k], x.base[k])) k++; pre = pre.substr(0, k); k = 0; while (k < suf.size() && k < x.base.size() && same(suf[suf.size() - 1 - k], x.base[x.base.size() - 1 - k])) k++; suf = suf.substr(suf.size() - k); }
  if (v.size() > 1) { auto cutsWord = [&](bool front) { for (auto &x : v) { if (front ? x.base.size() > pre.size() && !pre.empty() && wordy(pre.back()) && wordy(x.base[pre.size()]) : x.base.size() > suf.size() && !suf.empty() && wordy(suf.front()) && wordy(x.base[x.base.size() - suf.size() - 1])) return true; } return false; };
    if (cutsWord(true)) while (!pre.empty() && wordy(pre.back())) pre.pop_back(); if (cutsWord(false)) while (!suf.empty() && wordy(suf.front())) suf.erase(0, 1); } else suf.clear();       // never half a word: "Wolf" is what "Wolf_Drums" and "Wolf" have in common, "Wolf D" is not what "Wolf Drums" and "Wolf Dub" have
  for (auto &x : v) if (pre.size() + suf.size() > x.base.size()) suf.clear();
  for (auto &x : v) { const std::string rest = v.size() > 1 ? x.base.substr(pre.size(), x.base.size() - pre.size() - suf.size()) : x.base; const Role *r = roleIn(rest);
    if (v.size() == 1 && r) { auto w = wordsOf(rest); while (!w.empty() && (isdigit((unsigned char)w.back()[0]) || w.back() == "bpm")) w.pop_back(); if (w.empty() || roleOf(w.back(), false) != r) r = nullptr; }          /* one file by itself: "Wolf Bass" is a bass, "Bass Cannon" is a song */
    if (r) { x.track = r->track; x.kind = r->kind; x.rank = r->rank; } else if (v.size() > 1 && trim(rest).empty()) { x.track = "Song"; x.kind = "mix"; x.rank = 20; }          // named for the song and nothing else: that is the song
    else { x.track = v.size() > 1 ? cut(trim(rest), 24) : ""; x.kind = v.size() > 1 ? "synth" : "mix"; x.rank = v.size() > 1 ? 13 : 20; if (x.track.empty()) x.track = v.size() > 1 ? "Stem" : "Song"; } }
  if (v.size() >= 3) { const long mixes = std::count_if(v.begin(), v.end(), [](const In &x) { return x.rank == 20; }); if (mixes > 0 && (long)v.size() - mixes >= 2) { v.erase(std::remove_if(v.begin(), v.end(), [](const In &x) { return x.rank == 20; }), v.end()); note = mixes == 1 ? "the whole mix that was with them is left out" : "the whole mixes that were with them are left out"; } }
  title = trim(v.size() > 1 ? pre : v.empty() ? "" : v[0].base); if (v.size() > 1 && title.size() < 2) title = trim(suf); if (title.size() < 2) title = trim(Library::plain(baseOf(folder))); if (title.size() < 2) title = "Stems";
  std::stable_sort(v.begin(), v.end(), [](const In &a, const In &b) { return a.rank < b.rank; }); std::map<std::string, int> seen; for (auto &x : v) if (int k = ++seen[x.track]; k > 1) x.track += " " + std::to_string(k);
}
bool writeWav(const std::string &path, const Sample &s) {                    // 32-bit floats, for the splitter
  FILE *f = fopen(path.c_str(), "wb"); if (!f) return false; const uint32_t n = (uint32_t)s.n(), by = n * 8, sr = (uint32_t)s.sr; auto u32 = [&](uint32_t v) { fwrite(&v, 4, 1, f); }; auto u16 = [&](uint16_t v) { fwrite(&v, 2, 1, f); };
  fwrite("RIFF", 4, 1, f); u32(36 + by); fwrite("WAVEfmt ", 8, 1, f); u32(16); u16(3); u16(2); u32(sr); u32(sr * 8); u16(8); u16(32); fwrite("data", 4, 1, f); u32(by); std::vector<float> b(16384); for (uint32_t i = 0; i < n;) { const uint32_t m = std::min<uint32_t>(8192, n - i); for (uint32_t k = 0; k < m; k++) { b[k * 2] = s.l[i + k]; b[k * 2 + 1] = s.r[i + k]; } fwrite(b.data(), 8, m, f); i += m; }
  const bool ok = !ferror(f); fclose(f); return ok;
}
// A copy among the samples, in a folder of the song's own. On the same disk it takes no room. A file that is there already under that name is used only if it is the same sound,
// byte for byte: stems exported again have the same names and the same length, and they are not the same stems. Those get a number
bool sameBytes(const std::string &a, const std::string &b) {
  FILE *x = fopen(a.c_str(), "rb"), *y = fopen(b.c_str(), "rb"); bool same = x && y; std::vector<char> p(1 << 20), q(1 << 20); while (same) { const size_t n = fread(p.data(), 1, p.size(), x), m = fread(q.data(), 1, q.size(), y); if (n != m || memcmp(p.data(), q.data(), n)) same = false; if (n < p.size()) break; }
  if (x) fclose(x); if (y) fclose(y); return same;
}
std::string intoLibrary(const std::string &from, const std::string &root, const std::string &dir, const std::string &as) {
  NSFileManager *fm = NSFileManager.defaultManager; [fm createDirectoryAtPath:N(root + "/" + dir) withIntermediateDirectories:YES attributes:nil error:nil]; struct stat a, b; if (stat(from.c_str(), &a)) return ""; const size_t dot = as.rfind('.'); const std::string stem = as.substr(0, dot), ext = dot == std::string::npos ? "" : as.substr(dot);
  for (int k = 1; k < 200; k++) { const std::string rel = dir + "/" + (k == 1 ? as : stem + " " + std::to_string(k) + ext), to = root + "/" + rel; if (stat(to.c_str(), &b)) { if (clonefile(from.c_str(), to.c_str(), 0) && ![fm copyItemAtPath:N(from) toPath:N(to) error:nil]) return ""; return rel; } if (a.st_size == b.st_size && sameBytes(from, to)) return rel; } return "";
}
// The tempo the stems in a folder were made at, kept beside them: the list of samples reads it (Library::listen), so a stem dragged into another song goes at its own tempo
void writeTempo(const std::string &folder, double bpm) { char b[32]; std::snprintf(b, sizeof b, "%.3f\n", bpm); [N(b) writeToFile:N(folder + "/.tempo") atomically:YES encoding:NSUTF8StringEncoding error:nil]; }

// ---------------------------------------------------------------- ChimeraMX's splitter, wherever it is on this Mac
struct Splitter { std::string python, runtime, from; bool beats = false; std::vector<std::string> models; bool ok() const { return !python.empty() && !runtime.empty() && !models.empty(); } };
std::string firstMatch(NSString *glob) { NSString *dir = glob.stringByDeletingLastPathComponent.stringByDeletingLastPathComponent.stringByDeletingLastPathComponent.stringByDeletingLastPathComponent; NSArray *vs = [NSFileManager.defaultManager contentsOfDirectoryAtPath:dir error:nil]; for (NSString *v in [vs sortedArrayUsingSelector:@selector(compare:)].reverseObjectEnumerator) { const std::string p = U(dir) + "/" + U(v) + "/python/bin/python3.13"; if (!access(p.c_str(), X_OK)) return p; } return ""; }
bool runtimeAt(const std::string &r, Splitter &s) {
  if (!isDir(r + "/site/torch") || !isDir(r + "/site/demucs")) return false; const std::string ck = r + "/torch_home/hub/checkpoints"; s.models.clear(); auto has = [&](std::initializer_list<const char *> f) { for (auto *x : f) if (!isFile(ck + "/" + x)) return false; return true; };
  if (has({"955717e8-8726e21a.th"})) s.models.push_back("htdemucs"); if (has({"5c90dfd2-34c22ccb.th"})) s.models.push_back("htdemucs_6s"); if (has({"f7e0c4bc-ba3fe64a.th", "d12395a8-e57c48e6.th", "92cfc3b6-ef3bcb9c.th", "04573f0d-f3cf25b2.th"})) s.models.push_back("htdemucs_ft");
  if (s.models.empty()) return false; s.runtime = r; s.beats = isDir(r + "/site_beats/beat_this") && isFile(ck + "/beat_this-final0.ckpt"); return true;
}
Splitter findSplitter(const std::string &support) {
  Splitter s; const std::string home = U(NSHomeDirectory()); std::vector<std::pair<std::string, std::string>> rt;        // a runtime folder, and what to call where it was found
  // CHIMERA_DAW_SPLITTER names a runtime folder. Set to nothing, only the app's own folder is looked in, whatever else this Mac has (the tests want that)
  const char *e = getenv("CHIMERA_DAW_SPLITTER"); if (!e && getenv("CHIMERA_DAW_HOME")) e = "";          /* a test has a home of its own: it does not go looking through this Mac */
  if (e && *e) rt.push_back({e, "a folder you named"}); else {
    rt.push_back({support + "/Splitter", "Chimera DAW's own copy"}); std::vector<std::string> apps; NSString *kept = [NSString stringWithContentsOfFile:N(support + "/splitter.txt") encoding:NSUTF8StringEncoding error:nil]; if (kept.length) apps.push_back(U([kept stringByTrimmingCharactersInSet:NSCharacterSet.whitespaceAndNewlineCharacterSet]));
    if (!e) { rt.push_back({home + "/Library/Application Support/Mixxer", "ChimeraMX"}); for (const char *a : {"/Applications/ChimeraMX.app", "/Applications/Mixxer.app"}) apps.push_back(a); for (const char *a : {"/Applications/ChimeraMX.app", "/Desktop/ChimeraMX/ChimeraMX.app", "/Desktop/Mixxer/ChimeraMX.app", "/Desktop/Mixxer/Mixxer.app", "/Desktop/chimeraMX/ChimeraMX.app"}) apps.push_back(home + a); }
    for (auto &a : apps) rt.push_back({a + "/Contents/Resources/mixxer_runtime", a.substr(a.rfind('/') + 1)}); }
  for (auto &[r, what] : rt) if (runtimeAt(r, s)) { s.from = what; break; } if (s.runtime.empty()) return s;
  // Python 3.13: the one beside the runtime, ChimeraMX's own, or Blender's (ChimeraMX is a Blender, and its packages were built for that Python)
  std::vector<std::string> py; if (const char *e = getenv("CHIMERA_DAW_PYTHON")) py.push_back(e); py.push_back(s.runtime + "/python/bin/python3.13"); py.push_back(firstMatch(N(dirOf(s.runtime) + "/5.2/python/bin/python3.13"))); for (const char *a : {"/Applications/ChimeraMX.app", "/Applications/Blender.app"}) py.push_back(firstMatch(N(std::string(a) + "/Contents/Resources/5.2/python/bin/python3.13"))); py.push_back(firstMatch(N(home + "/Applications/Blender.app/Contents/Resources/5.2/python/bin/python3.13")));
  for (auto &p : py) if (!p.empty() && !access(p.c_str(), X_OK)) { s.python = p; break; } return s;
}
// Runs the splitter and waits. say: what it is doing, as it goes. Returns what it printed last. The splitter is given our end of a pipe to watch (tools/split.py, with_parent):
// if this app goes away, whatever the reason, the splitter goes too. splitPid: the one that is running, so that it can be stopped
std::atomic<pid_t> splitPid{0}; std::atomic<bool> splitStop{false};
NSDictionary *runSplit(const Splitter &sp, const std::string &script, const std::string &wavIn, const std::string &out, const std::string &model, bool split, const std::function<void(const std::string &)> &say) {
  NSTask *t = [NSTask new]; t.executableURL = [NSURL fileURLWithPath:N(sp.python)]; NSMutableArray *a = [@[@"-s", @"-B", N(script), @"--with-parent", @"--site", N(sp.runtime + "/site"), @"--torch-home", N(sp.runtime + "/torch_home"), @"--model", N(model), @"--out", N(out)] mutableCopy]; if (sp.beats) [a addObjectsFromArray:@[@"--beats-site", N(sp.runtime + "/site_beats"), @"--beats"]]; if (!split) [a addObject:@"--no-split"]; [a addObject:N(wavIn)]; t.arguments = a;
  NSMutableDictionary *env = [NSProcessInfo.processInfo.environment mutableCopy]; env[@"PYTHONDONTWRITEBYTECODE"] = @"1"; env[@"PYTHONNOUSERSITE"] = @"1"; [env removeObjectForKey:@"PYTHONPATH"]; t.environment = env; NSPipe *p = [NSPipe pipe], *ours = [NSPipe pipe]; t.standardOutput = p; t.standardInput = ours; t.standardError = [NSFileHandle fileHandleForWritingAtPath:@"/dev/null"];
  NSError *er = nil; splitStop = false; if (![t launchAndReturnError:&er]) return @{@"error": [NSString stringWithFormat:@"The splitter would not start: %@", er.localizedDescription]}; splitPid = t.processIdentifier;
  NSMutableData *all = [NSMutableData new]; NSDictionary *last = nil; size_t at = 0; NSFileHandle *h = p.fileHandleForReading; for (;;) { NSData *d = h.availableData; if (!d.length) break; [all appendData:d]; const char *b = (const char *)all.bytes; for (size_t i = at; i < all.length; i++) if (b[i] == '\n') { NSDictionary *j = [NSJSONSerialization JSONObjectWithData:[NSData dataWithBytes:b + at length:i - at] options:0 error:nil]; at = i + 1; if ([j isKindOfClass:NSDictionary.class]) { last = j; if (std::string m = U(j[@"message"]); !m.empty()) say(m); } } }
  [t waitUntilExit]; splitPid = 0; [ours.fileHandleForWriting closeFile]; if (splitStop.exchange(false)) return @{@"error": @"stopped", @"stopped": @YES}; if (!last || !I(last[@"done"])) return @{@"error": @"The splitter stopped without saying why"}; return last;
}
}  // namespace

// ---------------------------------------------------------------- what the window is told
NSDictionary *Control::stemsInfo() {
  const Splitter sp = findSplitter(support); NSMutableArray *md = [NSMutableArray new]; for (auto &m : sp.models) [md addObject:N(m)];
  // Songs ChimeraMX has been through, from its folder in Music. A test has a home of its own and looks there only if it is told where (CHIMERA_DAW_MX): it has no business in the user's music. Read at most every twenty seconds
  static NSArray *mx = @[]; static double mxAt = -1e9; const char *told = getenv("CHIMERA_DAW_MX"); if (nowS() - mxAt > 20) { mxAt = nowS(); NSMutableArray *found = [NSMutableArray new];
    if (told ? *told != 0 : (!getenv("CHIMERA_DAW_UITEST") && !getenv("CHIMERA_DAW_HOME"))) { const std::string lib = told ? told : U(NSHomeDirectory()) + "/Music/Mixxer"; if (DIR *h = opendir(lib.c_str())) { while (dirent *e = readdir(h)) { const std::string d = lib + "/" + e->d_name; if (e->d_name[0] == '.' || !isFile(d + "/analysis.json") || !isDir(d + "/stems")) continue; NSDictionary *j = [NSJSONSerialization JSONObjectWithData:[NSData dataWithContentsOfFile:N(d + "/analysis.json")] ?: [NSData data] options:0 error:nil]; if (![j isKindOfClass:NSDictionary.class]) continue;
          int n = 0; for (NSDictionary *q in A(j[@"sources"])) n += [q isKindOfClass:NSDictionary.class] && U(q[@"role"]) != "MIX" && isFile(U(q[@"path"])); if (n) [found addObject:@{@"name": N(cut(U(j[@"name"]), 80)), @"path": N(d), @"bpm": @(D(O(j[@"beats"])[@"bpm"])), @"stems": @(n), @"sec": @(D(j[@"duration"]))}]; } closedir(h); } } mx = found; }
  return @{@"t": @"stems", @"splitter": @(sp.ok()), @"from": N(sp.from), @"python": @(!sp.python.empty()), @"runtime": @(!sp.runtime.empty()), @"beats": @(sp.beats), @"models": md, @"mx": mx, @"busy": @(stemBusy), @"splitting": @(splitPid.load() != 0), @"retry": @(!stemRetry.empty()), @"bpm": @(P.stemBpm)};
}
void Control::stemsSay(const std::string &text, bool done, bool bad) { tell(@{@"t": @"stemsay", @"text": N(text), @"done": @(done), @"bad": @(bad)}); }
// The splitter can take minutes: it is stopped when asked, and when the app is left (what it was working on goes with it)
void Control::stemsStop(bool leaving) { if (const pid_t p = splitPid.load()) { splitStop = true; kill(p, SIGTERM); } if (leaving) [NSFileManager.defaultManager removeItemAtPath:N(support + "/Stems Work") error:nil]; }
std::string Control::stemFolder() const { if (!P.stemDir.empty()) return P.stemDir; for (auto &[s, m] : P.heads) if (m.type == T_TRACK) for (auto &c : m.clips) if (!c.file.compare(0, 6, "Stems/")) return dirOf(c.file); return ""; }

// ---------------------------------------------------------------- the work, off the main thread: read, split if asked, listen, copy in
// given: the stems of the song that is open, when it is laid out again at another tempo. Nothing is copied or named then. keep: where a bar line of that song was in its files, in seconds
static Plan prepare(std::vector<std::string> paths, std::vector<In> given, const std::string title0, bool split, std::string model, const Splitter sp, const std::string root, const std::string support, const std::string script, double rate, double hint, double keep, const std::function<void(const std::string &)> &say) {
  Plan p; std::vector<In> v; std::string folder, mx, note; NSDictionary *an = nil; p.again = !given.empty(); struct Tidy { std::string d; ~Tidy() { if (!d.empty()) [NSFileManager.defaultManager removeItemAtPath:N(d) error:nil]; } } tidy;          // what the splitter was given and what it wrote goes when this is over, however it ends
  if (p.again) { v = given; p.title = title0; for (auto &x : v) { x.path = root + "/" + x.file; x.base = baseOf(x.path); } }
  else {
    for (auto &q : paths) { while (q.size() > 1 && q.back() == '/') q.pop_back(); if (mx.empty()) mx = mxFolder(q); if (isDir(q)) { folder = q; for (auto &f : audioIn(q)) v.push_back({f}); if (v.empty() && isDir(q + "/stems")) { if (DIR *h = opendir((q + "/stems").c_str())) { while (dirent *e = readdir(h)) if (e->d_name[0] != '.' && isDir(q + "/stems/" + e->d_name)) for (auto &f : audioIn(q + "/stems/" + e->d_name)) v.push_back({f}); closedir(h); } } } else if (Library::audio(q) && isFile(q)) { v.push_back({q}); if (folder.empty()) folder = dirOf(q); } }
    // a song ChimeraMX has been through: its own list of stems, and what it found
    if (!mx.empty()) { an = [NSJSONSerialization JSONObjectWithData:[NSData dataWithContentsOfFile:N(mx + "/analysis.json")] ?: [NSData data] options:0 error:nil]; if (![an isKindOfClass:NSDictionary.class]) an = nil; if (an && (paths.size() == 1 && isDir(paths[0]))) { std::vector<In> w; for (NSDictionary *s in A(an[@"sources"])) if ([s isKindOfClass:NSDictionary.class] && U(s[@"role"]) != "MIX" && isFile(U(s[@"path"]))) w.push_back({U(s[@"path"])}); if (!w.empty()) v = w; } }
    if (v.empty()) { p.error = "There is no audio in there that I can read"; return p; } if (v.size() > 24) { p.error = "That is " + std::to_string(v.size()) + " files. A song comes in as up to 24 stems: choose the ones it is made of"; return p; }
    name(v, p.title, folder, note); if (!note.empty()) p.notes.push_back(note); if (an) if (std::string t = trim(cut(U(an[@"name"]), 80)); t.size() > 1) p.title = t; }
  say("Reading " + (v.size() == 1 ? v[0].base : std::to_string(v.size()) + " stems")); bool longer = false; for (auto &x : v) { std::string er; x.s = Library::decode(x.path, rate, &er, nullptr, 1200); if (!x.s) { p.error = x.base + " " + (er.empty() ? "couldn't be read" : er); return p; } longer |= x.s->n() >= (int)(rate * 1200) - 64; }
  if (longer) p.notes.push_back("it is longer than twenty minutes, and what comes after that is left out");
  NSDictionary *got = nil; const std::string work = support + "/Stems Work";
  if (!p.again && v.size() == 1 && (split || (sp.ok() && sp.beats && !an))) {              // one file: split it, or at least ask the beat tracker where its bars are
    if (!sp.ok()) { if (split) { p.error = "ChimeraMX's splitter is not on this Mac"; return p; } } else { [NSFileManager.defaultManager removeItemAtPath:N(work) error:nil]; [NSFileManager.defaultManager createDirectoryAtPath:N(work) withIntermediateDirectories:YES attributes:nil error:nil]; tidy.d = work; const std::string wav = work + "/in.wav";
      if (!writeWav(wav, *v[0].s)) { p.error = "There is no room to write the song down for the splitter"; return p; } got = runSplit(sp, script, wav, work + "/out", model, split, say); unlink(wav.c_str()); if (I(got[@"stopped"])) { p.error = "Stopped"; return p; }
      if (std::string e = U(got[@"error"]); !e.empty()) { if (split) { p.error = "The splitter gave up: " + e; return p; } got = nil; }
      if (split && got) { const In whole = v[0]; std::vector<In> w; for (NSString *k in O(got[@"stems"])) { In x; x.path = U(O(got[@"stems"])[k]); const std::string role = lower(U(k)); x.base = whole.base + " " + role; if (const Role *r = roleOf(role, false) ?: roleOf(role, true)) { x.track = r->track; x.kind = r->kind; x.rank = r->rank; } else { x.track = cap(role); x.kind = "synth"; } std::string er; x.s = Library::decode(x.path, rate, &er, nullptr, 1200); if (x.s) w.push_back(x); }
        if (w.size() < 2) { p.error = "The splitter wrote nothing I can read"; return p; } std::stable_sort(w.begin(), w.end(), [](const In &a, const In &b) { return a.rank < b.rank; }); v = w; p.how = "split by ChimeraMX's " + model; } } }
  // the grid: what ChimeraMX found, else what the drums say (or all of it together, if there are no drums by themselves)
  say("Finding its tempo and its bars"); std::vector<const Sample *> all; for (auto &x : v) all.push_back(x.s.get()); const In *dr = nullptr; for (auto &x : v) if (x.kind == "drums" && (!dr || x.rank == 4)) dr = &x; Sample mixed; const Sample *ref = dr ? dr->s.get() : all[0];
  if (!dr && v.size() > 1) { int n = 0; for (auto *s : all) n = std::max(n, s->n()); mixed.sr = rate; mixed.l.assign((size_t)n, 0.f); mixed.r.assign((size_t)n, 0.f); for (auto *s : all) for (int i = 0; i < s->n(); i++) { mixed.l[(size_t)i] += s->l[(size_t)i]; mixed.r[(size_t)i] += s->r[(size_t)i]; } ref = &mixed; }
  Grid g; NSDictionary *bt = O(an[@"beats"]); if (an && hint <= 0 && D(bt[@"bpm"]) >= 40 && A(an[@"bars"]).count > 2) { g.bpm = D(bt[@"bpm"]); const double bar = 240 / g.bpm; double f = D(A(an[@"bars"])[1]); f -= std::floor(f / bar + 1e-6) * bar; g.first = f; g.sure = g.bar = 1; p.how = "tempo and bar lines from ChimeraMX"; }
  else { double h = hint; int trust = 2; if (h <= 0 && !p.again) { std::vector<std::string> names; for (auto &x : v) names.push_back(x.base); names.push_back(baseOf(folder)); trust = 0; for (int want = 1; want >= 0 && h <= 0; want--) for (auto &nm : names) { bool said = false; const double t = tempoInName(nm, &said); if (t > 0 && (int)said == want) { h = t; trust = want; break; } } }          // a name that says "174bpm" before one that only has a number in it
    g = gridOf(*ref, h, trust); if (g.bpm <= 0 && hint > 0) { g = Grid(); g.bpm = hint; }          // typed, and nothing in it to hear: laid out by that, from the top of the file
    if (g.bpm <= 0) { p.beatless = true; p.error = "I can't find a steady beat in it. Type its tempo, and I lay it out by that"; return p; }
    if (h > 0 && trust == 1 && !g.took) p.notes.push_back("its name says " + tempoText(h) + " BPM, but it plays at " + tempoText(g.bpm) + ", so that is what I went by");
    NSArray *down = A(got[@"downbeats"]); if (down.count >= 4) {             // the beat tracker says which beat is the one: the bar line most of its downbeats agree on
      const double beat = 60 / g.bpm; int votes[4] = {0, 0, 0, 0}; for (id d in down) { const double k = (D(d) - g.first) / beat, r = std::round(k); if (std::fabs(k - r) < .2) votes[(((long)r % 4) + 4) % 4]++; } int best = 0; for (int k = 1; k < 4; k++) if (votes[k] > votes[best]) best = k; if (votes[best] * 2 > (int)down.count) { if (best) { g.first += best * beat; while (g.first >= 4 * beat - 1e-6) g.first -= 4 * beat; } g.bar = 1; p.how += std::string(p.how.empty() ? "" : ", ") + "bar lines from ChimeraMX's beat tracker"; } } }
  // Laid out again at half or twice the tempo, the bar lines it had are bar lines still. When I can not tell which beat is the one now, it stays where it was (you may have moved it there)
  if (p.again && std::isfinite(keep) && g.bar < .25f) { const double bar = 240 / g.bpm; g.first = keep - std::floor(keep / bar + .004) * bar; g.bar = 1; }          /* a hair before a bar line is that bar line, not the end of the bar before it */
  if (!g.steady) p.notes.push_back("its tempo seems to move, so its later bars may not sit on the lines");
  p.bpm = g.bpm; p.sure = g.sure; p.bar = g.bar; p.start = startOf(all, g); const Bars bars = barsOf(all, g.bpm, p.start); p.parts = partsOf(bars);
  // ChimeraMX's own parts, where it has more to say than "all of it": cut at its lines, called what it calls them
  if (an && A(an[@"sections"]).count >= 2) { const double bar = 240 / g.bpm; const int nb = (int)bars.lv.size(); std::vector<Part> w; int at = 0; std::map<std::string, int> seen; for (NSDictionary *s in A(an[@"sections"])) { if (![s isKindOfClass:NSDictionary.class]) continue; const int to = (int)clampv(std::lround((D(s[@"end"]) - p.start) / bar), 0L, (long)nb); if (to - at < 1) continue; std::string lab = cut(U(s[@"label"]), 12); const std::string lw = lower(lab); const uint8_t kind = lw.find("drop") != std::string::npos ? K_DROP : lw.find("build") != std::string::npos ? K_BUILD : lw.find("break") != std::string::npos ? K_BREAK : K_CALM; if (lab.empty()) lab = "Part";
      for (int len = to - at; len > 0;) { const int n = len > 24 ? 16 : len; Part q; q.bars = n; q.kind = kind; const int k = ++seen[lab]; q.name = k > 1 ? lab + " " + std::to_string(k) : lab; w.push_back(q); len -= n; } at = to; } if (at < nb && !w.empty()) w.back().bars += nb - at; if (w.size() >= 2 && (int)w.size() <= MAXSEC) p.parts = w; }
  if (p.parts.empty()) { p.error = "It is too short to lay out"; return p; }
  if (NSDictionary *k = O(an[@"key"]); k[@"tonic"]) { p.root = clampv(I(k[@"tonic"]), 0, 11); p.minor = U(k[@"mode"]) != "major"; } else { const Sample *tonal = ref; for (auto &x : v) if (x.kind == "synth" || x.kind == "mix") { tonal = x.s.get(); break; } const Key key = findKey(*tonal); if (key.root >= 0 && key.sure > .3f) { p.root = key.root; p.minor = key.minor; } }
  // into the samples, in a folder of the song's own. Last, so that a song that can't be laid out leaves nothing behind
  if (p.again) { const std::string d = dirOf(v[0].file); p.dir = d == "/" ? "" : d; } else { say("Putting it among your samples"); p.dir = "Stems/" + safe(p.title); for (auto &x : v) { const size_t dot = x.path.rfind('.'); x.file = intoLibrary(x.path, root, p.dir, safeFile(x.track + (dot == std::string::npos ? ".wav" : lower(x.path.substr(dot))))); if (x.file.empty()) { p.error = "Couldn't copy " + x.base + " into your samples. Is the disk full?"; return p; } } }
  if (!p.dir.compare(0, 6, "Stems/")) writeTempo(root + "/" + p.dir, p.bpm);
  p.in = v; for (auto &x : p.in) x.s.reset(); p.ok = true; return p;
}

// ---------------------------------------------------------------- and the song itself, on the main thread
void Control::stemsLay(const void *plan) {
  const Plan &p = *(const Plan *)plan; const double bpm = clampv(p.bpm, 40., 260.); int lost = 0; std::string say;
  auto parts = [&](Project &n) { n.sec.clear(); for (auto &q : p.parts) { if (n.sec.size() >= MAXSEC) { const int add = std::min(128 - (int)n.sec.back().bars, q.bars); n.sec.back().bars = (int16_t)(n.sec.back().bars + add); lost += q.bars - add; continue; } Section s; std::snprintf(s.name, sizeof s.name, "%s", cut(q.name, sizeof s.name - 1).c_str()); s.bars = (int16_t)clampv(q.bars, 1, 128); lost += q.bars - s.bars; s.kind = q.kind; if (p.root >= 0) { s.root = (int8_t)(p.minor ? p.root : (p.root + 9) % 12); s.scale = 0; } n.sec.push_back(s); } n.tag(); };          /* our scales are all dark ones: a major key is written as the minor that has the same notes */
  // every stem, cut where the sections are: a piece in each, reading on from where the one before it stopped. A file that starts before its first bar line starts in the middle of bar 1
  auto regions = [&](Project &n, HeadM &m, const In &x, int slot, int &id) { m.clips.clear(); double at = 0; for (auto &s : n.sec) { const double len = s.bars * 4., off = p.start + at * 60 / p.bpm; ClipM c; c.id = ++id; c.sec = s.uid; c.file = x.file; c.name = m.name; c.bpm = p.bpm; c.sync = x.sync; if (off < 0) { const double late = std::min(len, -off * p.bpm / 60); c.at = late; c.len = len - late; c.off = 0; } else { c.at = 0; c.len = len; c.off = off; } if (c.len > 1e-6) m.clips.push_back(c); at += len; s.letter[slot] = 0; } };
  if (p.again) {             // the song that is open, at another tempo: its parts and the pieces of its stems are made anew, and everything else about it stays
    snap(""); const Project old = P; Project n = P; n.bpm = bpm; n.stemBpm = p.bpm; n.stemDir = p.dir; n.cyc = false; parts(n); int id = 0; for (auto &[s, m] : n.heads) for (auto &c : m.clips) id = std::max(id, c.id); std::set<int> mine; for (auto &x : p.in) mine.insert(x.slot);
    const double k = bpm / std::max(1., old.bpm); for (auto &[slot, m] : n.heads) { if (mine.count(slot)) continue; std::vector<ClipM> w; for (auto c : m.clips) { const double a = old.startOf(c.sec); if (a < 0) continue; const double pos = (a + c.at) * k; double at = 0; for (size_t i = 0; i < n.sec.size(); i++) { const double sl = n.sec[i].bars * 4.; if (pos < at + sl - 1e-9 || i + 1 == n.sec.size()) { c.sec = n.sec[i].uid; c.at = clampv(pos - at, 0., sl - 1. / 64); break; } at += sl; } c.len = std::max(1. / 64, c.len * k); w.push_back(c); } m.clips = w; }          /* what else is on the timeline keeps its place in time */
    for (auto &x : p.in) if (auto it = n.heads.find(x.slot); it != n.heads.end()) regions(n, it->second, x, x.slot, id);
    apply(n); dirty = true; stemsSync();
    say = P.title + ": laid out again at " + tempoText(p.bpm) + " BPM, " + std::to_string(P.sec.size()) + (P.sec.size() == 1 ? " part" : " parts");
  } else {
    capture(); const std::string was = P.title, kept = keepCopy(); Project n; n.title = safe(p.title); n.bpm = bpm; n.swing = .5f; n.quant = P.quant; n.follow = true;
    for (int t : {T_ECHO, T_SPACE, T_GLITCH, T_OUT}) n.heads[fixedSlot(t)] = freshHead(t); for (auto &[k, v] : std::map<const char *, float>{{"push", 0}, {"glue", 0}, {"high", 0}, {"low", 0}, {"sat", 0}, {"width", 1}, {"mono", 0}, {"ceiling", 0}}) param(n.heads[H_OUT], k, v);          // it has been mixed already: the way out adds nothing until you turn it
    if (auto o = P.heads.find(H_OUT); o != P.heads.end()) { const TypeInfo *t = typeInfo(T_OUT); for (int i = 0; i < t->np; i++) if (!strcmp(t->spec[i].key, "volume") && i < (int)o->second.par.size()) n.heads[H_OUT].par[(size_t)i] = o->second.par[(size_t)i]; }
    parts(n); int slot = 0, id = 0; for (auto &x : p.in) { if (slot >= USERHEADS - 2) break; HeadM m = freshHead(T_TRACK); m.name = cut(x.track, 40); m.fresh = true; m.ord = (float)slot; regions(n, m, x, slot, id); n.heads[slot++] = m; }
    n.fresh = Fresh(); n.fresh.seed = 1 + (uint32_t)(nowS() * 1000) % 9973; n.stemBpm = p.bpm; n.stemDir = p.dir; snap(""); n.doc = ++docs; n.file.clear(); apply(n); dirty = true; built[P.doc] = P; if (changedTitle) changedTitle(); tellKept(kept, was);
    say = P.title + ": " + std::to_string(p.in.size()) + (p.in.size() == 1 ? " track, " : " stems, ") + std::to_string(P.sec.size()) + (P.sec.size() == 1 ? " part, " : " parts, ") + tempoText(p.bpm) + " BPM"; if (!p.how.empty()) say += " (" + p.how + ")";
  }
  for (auto &nt : p.notes) say += ". " + cap(nt); if (lost > 0) say += ". Its last " + std::to_string(lost) + " bars did not fit and are left out"; if (p.bar < .25f) say += ". I am not sure which beat is the one: the arrows by bar 1 move it";
  stemRetry.clear(); stemsSay(say, true, false); tell(stemsInfo());
}
void Control::stemsRun(std::vector<std::string> paths, const void *given, bool split, const std::string &model, double hint, double keep) {
  if (stemBusy) { toast("One song at a time: the last one is still coming in"); return; } const std::vector<In> gv = given ? *(const std::vector<In> *)given : std::vector<In>(); if (paths.empty() && gv.empty()) return; stemBusy = true; tell(stemsInfo()); stemsSay(gv.empty() ? "Reading" : "Listening to it again"); auto live = alive;
  const Splitter sp = findSplitter(support); const std::string root = lib.root, sup = support, title = P.title, script = U([NSBundle.mainBundle.resourcePath stringByAppendingPathComponent:@"split.py"]), md = model.empty() || std::find(sp.models.begin(), sp.models.end(), model) == sp.models.end() ? (sp.models.empty() ? "htdemucs" : sp.models[0]) : model; const double rate = lib.rate;
  dispatch_async(dispatch_get_global_queue(QOS_CLASS_USER_INITIATED, 0), ^{ @autoreleasepool {
    auto plan = std::make_shared<Plan>(prepare(paths, gv, title, split, md, sp, root, sup, getenv("CHIMERA_DAW_SPLIT_PY") ? getenv("CHIMERA_DAW_SPLIT_PY") : script, rate, hint, keep, [live, this](const std::string &m) { const std::string text = m; dispatch_async(dispatch_get_main_queue(), ^{ if (*live) stemsSay(text); }); }));          /* a copy: a block keeps a reference as a reference, and what m names is gone by the time the main thread reads it */
    dispatch_async(dispatch_get_main_queue(), ^{ if (!*live) return; stemBusy = false; if (!plan->ok) { if (plan->beatless && !plan->again) { stemRetry = paths; stemRetrySplit = split; stemRetryModel = md; } else if (!plan->again) stemRetry.clear(); stemsSay(plan->error, true, plan->error != "Stopped"); tell(stemsInfo()); return; } if (!plan->again) lib.scan(); stemsLay(plan.get()); }); } });
}
void Control::stemsGo(std::vector<std::string> paths, bool split, const std::string &model, double hint) { stemsRun(paths, nullptr, split, model, hint, NAN); }
// The list of samples says of a stem what the song's own pieces of it say: the tempo it was made at. Kept so after the tempo is put right, and after that is undone
void Control::stemsSync() {
  if (P.stemBpm <= 0) return; const std::string dir = stemFolder(); if (dir.empty()) return; std::map<std::string, double> at; for (auto &[s, m] : P.heads) if (m.type == T_TRACK) for (auto &c : m.clips) if (under(c.file, dir)) at[c.file] = c.bpm;
  for (auto &[file, bpm] : at) { Snd q; const double v = bpm; if (lib.findFile(file, q) && (std::fabs(q.bpm - v) > 1e-6 || q.guess)) lib.set(q.id, [v](Snd &x) { x.bpm = v; x.guess = false; }); } if (!at.empty() && !dir.compare(0, 6, "Stems/")) writeTempo(lib.root + "/" + dir, P.stemBpm);
}
// The tempo the stems were made at, when I had it wrong: the song is listened to again with that tempo, and its parts and the pieces of its stems are laid out anew
void Control::stemsAgain(double bpm) {
  if (P.stemBpm <= 0) return; const std::string dir = stemFolder(); std::vector<In> gv; std::vector<std::pair<float, int>> order; for (auto &[slot, m] : P.heads) if (m.type == T_TRACK) order.push_back({m.ord, slot}); std::sort(order.begin(), order.end());
  for (auto &[o, slot] : order) { const HeadM &m = P.heads[slot]; for (auto &c : m.clips) if (under(c.file, dir)) { In x; x.file = c.file; x.track = m.name; x.slot = slot; x.sync = c.sync; if (const Role *r = roleIn(m.name)) { x.kind = r->kind; x.rank = r->rank; } else x.kind = "synth"; gv.push_back(x); break; } }
  if (gv.empty()) { toast("The stems this song came in as are not on its tracks any more", true); return; }
  double keep = NAN, first = 1e18; for (auto &c : P.heads[gv[0].slot].clips) { const double a = P.startOf(c.sec); if (a < 0 || c.rev || !under(c.file, dir) || a + c.at >= first) continue; first = a + c.at; keep = c.off - first * 60 / P.stemBpm; }          /* where the song's first bar line is in its files */
  if (std::isfinite(keep)) { const double bar = 240 / P.stemBpm, r = bpm / P.stemBpm; keep -= std::floor(keep / bar + .004) * bar; if (std::fabs(r - .5) > .01 && std::fabs(r - 2) > .04) keep = NAN; }          /* at any other tempo the bars are other bars, and are found anew */
  stemsRun({}, &gv, false, "", clampv(bpm, 20., 400.), keep);
}
// Bar 1 is a beat off: every piece of every stem reads a beat further on, or back. A piece that would read from before its file begins starts later instead, and comes back when the stems are moved the other way: left and right undo each other exactly
void Control::stemsShift(double beats) {
  if (P.stemBpm <= 0 || beats == 0) return; const std::string dir = stemFolder(); if (dir.empty()) return; snap("stemshift"); const double spb = 60 / P.stemBpm;
  for (auto &[s, m] : P.heads) if (m.type == T_TRACK) for (auto &c : m.clips) { if (!under(c.file, dir)) continue; double v = c.off + beats * spb; if (c.off <= 1e-9 && c.at > 1e-9 && !c.rev) { v -= c.at * spb; c.len += c.at; c.at = 0; }          /* it began with its file, part-way into its section: where its section begins, it reads from before the file */
      if (v < -1e-9 && !c.rev) { const double late = std::min(c.len - 1. / 64, -v / spb); c.at += late; c.len -= late; c.off = 0; } else c.off = std::max(0., v); }
  song(); tellAll(); tell(stemsInfo());
}
// Getting the splitter from a ChimeraMX (or Mixxer) app, or from a zip that holds one: its packages and its weights are copied into the app's own folder, 1.2 GB of them
void Control::stemsFetch(const std::string &from) {
  if (stemBusy) return; stemBusy = true; tell(stemsInfo()); stemsSay("Looking for the splitter in " + from.substr(from.rfind('/') + 1)); auto live = alive; const std::string sup = support, src = from;          /* src: a copy of our own, for the work that outlives this call */
  dispatch_async(dispatch_get_global_queue(QOS_CLASS_USER_INITIATED, 0), ^{ @autoreleasepool {
    NSFileManager *fm = NSFileManager.defaultManager; std::string err; const std::string to = sup + "/Splitter", tmp = sup + "/Splitter.coming"; [fm removeItemAtPath:N(tmp) error:nil]; auto run = [](NSString *tool, NSArray *args, NSString **out) { NSTask *t = [NSTask new]; t.executableURL = [NSURL fileURLWithPath:tool]; t.arguments = args; NSPipe *p = [NSPipe pipe]; t.standardOutput = p; t.standardError = [NSFileHandle fileHandleForWritingAtPath:@"/dev/null"]; if (![t launchAndReturnError:nil]) return -1; NSData *d = [p.fileHandleForReading readDataToEndOfFile]; [t waitUntilExit]; if (out) *out = [[NSString alloc] initWithData:d encoding:NSUTF8StringEncoding] ?: @""; return (int)t.terminationStatus; };
    if (lower(src).size() > 4 && lower(src).compare(src.size() - 4, 4, ".zip") == 0) {
      NSString *list = nil; run(@"/usr/bin/unzip", @[@"-Z1", N(src)], &list); std::string pre; for (NSString *l in [list componentsSeparatedByString:@"\n"]) { NSRange r = [l rangeOfString:@"mixxer_runtime/site/torch/"]; if (r.location != NSNotFound) { pre = U([l substringToIndex:r.location]) + "mixxer_runtime/"; break; } }
      if (pre.empty()) err = "There is no ChimeraMX in that zip"; else { dispatch_async(dispatch_get_main_queue(), ^{ if (*live) stemsSay("Unpacking the splitter: about a minute"); }); [fm createDirectoryAtPath:N(tmp) withIntermediateDirectories:YES attributes:nil error:nil]; const int rc = run(@"/usr/bin/unzip", @[@"-q", @"-o", N(src), N(pre + "site/*"), N(pre + "site_beats/*"), N(pre + "torch_home/*"), @"-d", N(tmp)], nil); if (rc != 0 && rc != 11 && rc != 1) err = "The zip would not unpack. Is the disk full?"; else { [fm removeItemAtPath:N(to) error:nil]; if (![fm moveItemAtPath:N(tmp + "/" + pre) toPath:N(to) error:nil]) err = "Couldn't put the splitter in place"; } [fm removeItemAtPath:N(tmp) error:nil]; }
    } else { std::string app = src; while (app.size() > 1 && app.back() == '/') app.pop_back(); const std::string rt = isDir(app + "/Contents/Resources/mixxer_runtime") ? app + "/Contents/Resources/mixxer_runtime" : isDir(app + "/site/torch") ? app : ""; Splitter s; if (rt.empty() || !runtimeAt(rt, s)) err = "There is no splitter in there. In ChimeraMX, install its stem splitter first"; else if (rt != app) [N(app) writeToFile:N(sup + "/splitter.txt") atomically:YES encoding:NSUTF8StringEncoding error:nil]; else { dispatch_async(dispatch_get_main_queue(), ^{ if (*live) stemsSay("Copying the splitter: about a minute"); }); [fm removeItemAtPath:N(to) error:nil]; if (![fm copyItemAtPath:N(rt) toPath:N(to) error:nil]) err = "Couldn't copy it. Is the disk full?"; } }
    dispatch_async(dispatch_get_main_queue(), ^{ if (!*live) return; stemBusy = false; const Splitter s = findSplitter(sup); if (!err.empty()) stemsSay(err, true, true); else if (!s.ok()) stemsSay(s.runtime.empty() ? "It is there, but its weights are missing" : "The splitter is there, but it needs Python 3.13: install Blender 5, or ChimeraMX", true, true); else stemsSay("The splitter is ready: " + std::to_string(s.models.size()) + (s.models.size() == 1 ? " model" : " models") + (s.beats ? ", and the beat tracker" : ""), true, false); tell(stemsInfo()); }); } });
}
void Control::stems(std::shared_ptr<Client> who, NSDictionary *j) {
  const std::string w = U(j[@"do"]); if (w == "info") { NSDictionary *d = stemsInfo(); if (who) srv.text(*who, J(d)); else tell(d); return; }
  if (w == "pick") { if (!askFiles) return; const bool split = I(j[@"split"]); const std::string model = cut(U(j[@"model"]), 24); const double hint = clampv(D(j[@"bpm"]), 0., 400.); askSay = "Choose a finished song, its stems, or the folder they are in. They are copied into your samples and laid out as a song"; askFiles([this, split, model, hint](std::vector<std::string> v) { if (!v.empty()) stemsGo(v, split, model, hint); }); return; }
  if (w == "import") { std::vector<std::string> v; for (id x in A(j[@"paths"])) if (std::string s = U(x); !s.empty() && s[0] == '/') v.push_back(s); stemsGo(v, I(j[@"split"]), cut(U(j[@"model"]), 24), clampv(D(j[@"bpm"]), 0., 400.)); return; }
  if (w == "retry") { const double v = D(j[@"bpm"]); if (v >= 20 && v <= 400 && !stemRetry.empty()) stemsRun(stemRetry, nullptr, stemRetrySplit, stemRetryModel, v, NAN); return; }          // the song that had no beat I could find, with the tempo typed
  if (w == "stop") { stemsStop(); return; }
  if (w == "shift") { stemsShift(clampv(D(j[@"beats"]), -64., 64.)); return; } if (w == "tempo") { const double v = D(j[@"v"]); if (v >= 20 && v <= 400) stemsAgain(v); return; }
  if (w == "tape") { const int h = I(j[@"h"], -1); auto it = P.heads.find(h); if (it == P.heads.end() || it->second.type != T_TRACK) return; snap(""); for (auto &c : it->second.clips) c.sync = I(j[@"on"]) ? SY_TAPE : SY_PITCH; song(); tellHead(h); return; }          // when the pace changes, this stem slows and speeds up like a tape, pitch and all; or keeps its pitch
  if (w == "fetch") { if (!askPath) return; askSay = "Choose ChimeraMX (or Mixxer), or a zip that holds it. Its stem splitter is copied into Chimera DAW's own folder: 1.2 GB"; askPath(false, [this](std::string p) { if (!p.empty()) stemsFetch(p); }); return; }
}
}  // namespace ch
