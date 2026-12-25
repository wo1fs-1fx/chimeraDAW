// The song as it was at earlier times (versions.h). A version is made when a song is opened, after every ten minutes of work, before a remix takes the place of something you did by hand, when you save, and before you go back to another one.
// What is as the last version was makes none, and neither does what nobody has touched: a record that only plays, or a song that Endless wrote.
//
// As they grow old they are thinned out: of the last day all of them are there, of the last week the last one of every hour, of the last month the last one of every day, and before that the last one of every week. All of them together
// take 200 MB at most. When they would be more, the oldest go, whichever song they are of.
//
// The song itself is never touched by any of this. A version is a copy in the app's own folder, it is only read and never written again, and going back to one is a step of Undo like any other.
#import "control.h"
#import "util.h"
#include <fcntl.h>
#include <sys/stat.h>
#include <sys/mount.h>
#include <dirent.h>

namespace ch {
static const char MARK[] = "CHIMERA-VERSION 1 ";
static int64_t wallMs() { return (int64_t)std::llround(NSDate.date.timeIntervalSince1970 * 1000); }
static bool allOf(const std::string &s, size_t n, const char *set) { return s.size() == n && s.find_first_not_of(set) == std::string::npos; }
bool Attic::isNumber(const std::string &s) { return allOf(s, 12, "0123456789abcdef"); }
std::string Attic::number() { char b[16]; std::snprintf(b, sizeof b, "%012llx", (unsigned long long)(((uint64_t)arc4random() << 32 | arc4random()) & 0xffffffffffffull)); return b; }

// What a file says of itself. nil: it isn't one of ours, or not the one its name says. rest: and the song in it, still packed
NSDictionary *Attic::label(const std::string &song, int64_t at, NSData **rest) const {
  const int f = ::open(file(song, at).c_str(), O_RDONLY | O_NOFOLLOW | O_CLOEXEC); if (f < 0) return nil; struct stat st; NSDictionary *o = nil;
  if (!fstat(f, &st) && S_ISREG(st.st_mode) && st.st_size > 24 && st.st_size < 1L << 30) { NSMutableData *d = nil; const char *b = nullptr, *end = nullptr; for (off_t want : {(off_t)8 << 10, (off_t)128 << 10}) { if (rest) want = st.st_size;          /* the first line is short, and there may be thousands of them */ d = [NSMutableData dataWithLength:(NSUInteger)std::min(want, st.st_size)]; const ssize_t n = pread(f, d.mutableBytes, d.length, 0); b = (const char *)d.bytes; if (n != (ssize_t)d.length || memcmp(b, MARK, sizeof MARK - 1)) break; end = (const char *)memchr(b, '\n', d.length); if (end || want >= st.st_size) break; }
    if (end) { o = O([NSJSONSerialization JSONObjectWithData:[d subdataWithRange:NSMakeRange(sizeof MARK - 1, (NSUInteger)(end - b) - sizeof MARK + 1)] options:0 error:nil]); if (U(o[@"song"]) != song || ![o[@"at"] isKindOfClass:NSNumber.class] || [o[@"at"] longLongValue] != at) o = nil; else if (rest) *rest = [d subdataWithRange:NSMakeRange((NSUInteger)(end - b) + 1, d.length - (NSUInteger)(end - b) - 1)]; } }
  close(f); return o;
}
long Attic::bytes() const { long n = 0; for (auto &[s, v] : all) for (auto &e : v) n += e.bytes; return n; }
// It goes only if it says at this moment that it is the one that is meant. One that can't be read, or that says something else, stays where it is and is no longer counted as ours
bool Attic::drop(const std::string &song, int64_t at) { auto &v = all[song]; std::erase_if(v, [&](const Elder &e) { return e.at == at; }); const bool ok = label(song, at) && !unlink(file(song, at).c_str()); if (v.empty()) { rmdir((dir + "/" + song).c_str()); all.erase(song); } return ok; }
// Which of them have grown too old to be there for every ten minutes. v: from the oldest to the newest. zone: how far the clock on the wall is ahead of the one of the world, in seconds, so that a day ends at midnight
std::vector<int64_t> Attic::surplus(const std::vector<Elder> &v, int64_t now, long zone) {
  std::vector<int64_t> o; constexpr int64_t S = 1000, H = 3600 * S, D = 24 * H; std::pair<int, int64_t> was{-1, 0}; for (size_t i = v.size(); i-- > 0;) { const int64_t old = now - v[i].at, t = v[i].at + zone * S; const std::pair<int, int64_t> in = old < D ? std::pair{0, t} : old < 7 * D ? std::pair{1, t / H} : old < 31 * D ? std::pair{2, t / D} : std::pair{3, (t + 3 * D) / (7 * D)}; if (in.first && in == was) o.push_back(v[i].at); was = in; } return o;
}
void Attic::thin(const std::string &but, int64_t now) {
  const long zone = NSTimeZone.localTimeZone.secondsFromGMT; std::vector<std::pair<std::string, int64_t>> go; for (auto &[s, v] : all) for (int64_t at : surplus(v, now, zone)) go.push_back({s, at}); for (auto &[s, at] : go) drop(s, at);
  for (long n = bytes(); n > most;) { const std::string *who = nullptr; for (auto &[s, v] : all) if (!v.empty() && !(s == but && v.size() == 1) && (!who || v[0].at < all[*who][0].at)) who = &s; if (!who) break; const std::string s = *who; n -= all[s][0].bytes; drop(s, all[s][0].at); }
}

void Attic::open(const std::string &to) {
  dir = to; q = dispatch_queue_create("chimera.versions", dispatch_queue_attr_make_with_qos_class(DISPATCH_QUEUE_SERIAL, QOS_CLASS_UTILITY, 0)); if (const char *s = getenv("CHIMERA_DAW_ATTIC")) most = std::max(1L, atol(s));          /* for the tests */
  dispatch_async(q, ^{ @autoreleasepool { auto each = [](const std::string &in, const std::function<void(const std::string &)> &f) { if (DIR *d = opendir(in.c_str())) { while (const dirent *e = readdir(d)) f(e->d_name); closedir(d); } };
    each(dir, [&](const std::string &s) { if (!isNumber(s)) return; std::vector<Elder> v; each(dir + "/" + s, [&](const std::string &n) { if (n.size() != 21 || n.substr(13) != ".version" || !allOf(n.substr(0, 13), 13, "0123456789")) return; @autoreleasepool { const int64_t at = atoll(n.c_str()); struct stat st; NSDictionary *o = label(s, at); if (!o || stat(file(s, at).c_str(), &st)) return; v.push_back({at, (long)st.st_size, unhex(o[@"print"])}); if (auto &l = lay[s]; at >= l.first) l = {at, U(o[@"path"])}; } }); if (v.empty()) return; std::sort(v.begin(), v.end(), [](const Elder &a, const Elder &b) { return a.at < b.at; }); all[s] = std::move(v); });
    thin("", wallMs()); } });
}
void Attic::wait() { if (q) dispatch_sync(q, ^{}); }
void Attic::put(std::string song, std::string path, uint64_t print, NSDictionary *say, NSDictionary *o, std::function<void(std::string, bool)> then) {
  if (!q) return; dispatch_async(q, ^{ @autoreleasepool {
    std::string s = song; if (s.empty() && !path.empty()) { int64_t at = -1; for (auto &[k, l] : lay) if (l.second == path && l.first > at) { at = l.first; s = k; } } if (s.empty()) s = number();
    auto kept = [&] { auto i = all.find(s); if (i != all.end() && !i->second.empty() && i->second.back().print == print) { lay[s] = {i->second.back().at, path}; return false; }
      NSData *d = [NSJSONSerialization isValidJSONObject:o] ? [NSJSONSerialization dataWithJSONObject:o options:0 error:nil] : nil; d = [d compressedDataUsingAlgorithm:NSDataCompressionAlgorithmZlib error:nil]; if (!d) return false;
      int64_t at = wallMs(); if (i != all.end() && !i->second.empty()) at = std::max(at, i->second.back().at + 1);          /* the clock on the wall can be set back, and the order stays */
      NSMutableDictionary *l = [say mutableCopy]; l[@"song"] = N(s); l[@"at"] = @(at); l[@"path"] = N(path); l[@"print"] = hex(print); NSData *h = [NSJSONSerialization isValidJSONObject:l] ? [NSJSONSerialization dataWithJSONObject:l options:0 error:nil] : nil; if (!h || h.length > 120 << 10) return false; NSMutableData *w = [NSMutableData dataWithBytes:MARK length:sizeof MARK - 1]; [w appendData:h]; [w appendBytes:"\n" length:1]; [w appendData:d];
      if ((long)w.length > most / 4) return false; struct statfs f; if (!statfs(dir.substr(0, dir.rfind('/')).c_str(), &f) && (double)f.f_bavail * f.f_bsize < 5e8) return false;          /* one song never takes the place of everything else, and a full disk is left alone */
      [NSFileManager.defaultManager createDirectoryAtPath:N(dir + "/" + s) withIntermediateDirectories:YES attributes:nil error:nil]; if (![w writeToFile:N(file(s, at)) options:NSDataWritingAtomic error:nil]) return false; all[s].push_back({at, (long)w.length, print}); lay[s] = {at, path}; thin(s, wallMs()); return true; };
    const bool did = kept(); if (then) dispatch_async(dispatch_get_main_queue(), ^{ then(s, did); }); } });
}
void Attic::list(std::string song, std::function<void(NSArray *, long)> then) {
  if (!q) return; dispatch_async(q, ^{ @autoreleasepool { NSMutableArray *a = [NSMutableArray new]; if (auto i = all.find(song); i != all.end()) for (size_t k = i->second.size(); k-- > 0;) if (NSDictionary *o = label(song, i->second[k].at)) { NSMutableDictionary *m = [o mutableCopy]; [m removeObjectsForKeys:@[@"song", @"path"]]; [a addObject:m]; } const long n = bytes(); dispatch_async(dispatch_get_main_queue(), ^{ then(a, n); }); } });
}
void Attic::take(std::string song, int64_t at, std::function<void(NSDictionary *)> then) {
  if (!q) return; dispatch_async(q, ^{ @autoreleasepool { NSData *d = nil; NSDictionary *o = label(song, at, &d); d = o ? [d decompressedDataUsingAlgorithm:NSDataCompressionAlgorithmZlib error:nil] : nil; id j = d ? [NSJSONSerialization JSONObjectWithData:d options:0 error:nil] : nil; dispatch_async(dispatch_get_main_queue(), ^{ then([j isKindOfClass:NSDictionary.class] ? j : nil); }); } });
}

// ---------------------------------------------------------------- when one is made
void Control::versionOpen() { if (const char *s = getenv("CHIMERA_DAW_WORK")) elderEvery = std::max(.2, atof(s)); /* for the tests: so many seconds are ten minutes */ attic.open(support + "/Versions"); }
// why: opened, worked, remix, saved, back or auto. The page puts it into words
void Control::versionKeep(const std::string &why) {
  elderDoc = P.doc; elderAt = changes(); elderT = nowS(); if (support.empty() || P.sec.empty() || std::none_of(P.heads.begin(), P.heads.end(), [](const auto &h) { return h.first < USERHEADS; }) || nightNobodys()) return;
  if (why != "opened") capture(); const uint64_t z = discPrint(P); if (why != "back" && P.laid && z == P.laid) return;          /* a record as it lies in the crate */ if (P.life.id.empty() && P.file.empty()) P.life.id = Attic::number(); nightKeeps(P);
  NSMutableDictionary *o = [fileOf(P, false) mutableCopy]; [o removeObjectsForKeys:@[@"ui", @"takes"]]; const int doc = P.doc; auto ok = alive;          /* how the window is laid out is no part of what the song was, and every remix there has been is kept with the song itself */
  attic.put(P.life.id, P.file, z, @{@"why": N(why), @"title": N(P.title), @"bpm": @(P.bpm), @"tracks": @(std::count_if(P.heads.begin(), P.heads.end(), [](const auto &h) { return h.first < USERHEADS; })), @"pic": sketchOf(P)}, o, [this, ok, doc](std::string id, bool did) { if (!*ok) return; if (P.doc == doc && P.life.id.empty()) P.life.id = id; if (did) tell(@{@"t": @"version"}); });
}
// Ten minutes count from the first thing you did after the last version was made. While something is written into the song, or two are playing at once, it waits
void Control::versionTick() { if (elderDoc != P.doc || changes() == elderAt) { if (elderDoc != P.doc) elderAt = changes(); elderDoc = P.doc; elderT = nowS(); return; } if (nowS() - elderT < elderEvery || handsOn() || next || gs != GS_NONE) return; versionKeep("worked"); }

// ---------------------------------------------------------------- back to one
// In the same place, as one step of Undo: it is put where the next step of Redo would lie, and Redo brings it. What Undo leaves alone stays as it is here, too: the name of the song, its file, what is muted, where things lie on the Board, what it looks like
void Control::versionBack(Project p, const std::string &say) {
  if (!drawn.empty()) rideDone(); backNow(); if (next) undo(false); versionKeep("back"); nameLast(); p.doc = P.doc; p.did = {say, NSDate.date.timeIntervalSince1970}; if (ghost && p.remix != P.remix) ghostAway(false); future.clear(); future.push_back(std::move(p)); undoNow(true); mark(); undoDue = true; tellMaker(true);
}
bool Control::versionDo(std::shared_ptr<Client> who, NSDictionary *j, const std::string &c) {
  if (c != "version") return false; const std::string w = U(j[@"do"]); auto ok = alive; const int doc = P.doc, id = who ? who->id : 0;
  if (w == "list") { attic.list(P.life.id, [this, ok, doc, who](NSArray *a, long n) { if (!*ok) return; const std::string now = P.doc == doc ? U(hex(discPrint(P))) : ""; NSMutableArray *l = [NSMutableArray new]; for (NSMutableDictionary *v in a) { if (U(v[@"print"]) == now) v[@"now"] = @1; [v removeObjectForKey:@"print"]; [l addObject:v]; } NSDictionary *o = @{@"t": @"versions", @"doc": @(doc), @"list": l, @"bytes": @(n), @"most": @(attic.most)}; if (who) srv.text(*who, J(o)); else tell(o); }); return true; }
  if (w != "back" && w != "copy") return true; const int64_t at = [j[@"at"] isKindOfClass:NSNumber.class] ? [j[@"at"] longLongValue] : 0; const std::string say = cut(U(j[@"say"]), 80), title = safe(cut(U(j[@"title"]), 80)), song = P.life.id;
  attic.take(song, at, [this, ok, doc, w, say, title](NSDictionary *f) { if (!*ok) return; Project p; if (!f || !fromFile(f, p)) { toast("That version can’t be read", true); return; } if (P.doc != doc) { toast("Another song is on now, so nothing was changed"); return; }
    if (w == "back") { p.life = P.life; versionBack(std::move(p), say.empty() ? "Back to an earlier version" : say); tell(@{@"t": @"versionBack"}); return; }
    asked(); p.takes = P.takes; p.life = {}; p.file.clear(); p.record.clear(); p.laid = p.thrown = 0; p.truly = 0; if (!title.empty()) p.title = title; p.named = true; if (p.vis.empty()) p.vis = "{}"; said = "Opened “" + p.title + "”"; homeBegin(std::move(p)); said.clear(); /* no message is being handled here, so the step is told what it is called */ dirty = true; });
  return true;
}
}  // namespace ch
