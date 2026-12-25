// What lies beside the songs, and the song that the app opens with, when something has gone wrong with them.
//
// The lists: your settings, what you have marked on the samples, the order of the crate and the places in its records. One that is there and can't be read, because the disk has damaged it or the power went, gets another name before anything is written in its place,
// and that is said. Most of them hold many things that have nothing to do with each other, so whatever stands before the damage and behind it is still good, and goes back to where it was.
//
// The last song: the file as it was the time before stays beside it, so that there is something to go back to when it can't be read. And if a second copy of the app is open, both of them write there. What the one that is closed first has left goes to the kept songs.
#import "control.h"
#import "util.h"
#include <sys/stat.h>
#include <unistd.h>

namespace ch {
static std::string dated() { NSDateFormatter *f = [NSDateFormatter new]; f.dateFormat = @"yyyy-MM-dd HH.mm.ss"; f.locale = [NSLocale localeWithLocaleIdentifier:@"en_US_POSIX"]; return U([f stringFromDate:NSDate.date]); }
// Every thing on such a list is an object of its own. Each is read by itself, from where it opens to where it closes, and one that can't be is left out. has: what every one of them says, and nothing that lies inside one
static NSArray *stillGood(NSData *d, NSString *has) {
  NSMutableArray *a = [NSMutableArray new]; const char *b = (const char *)d.bytes; const size_t n = d.length;
  for (size_t i = 1; i < n; i++) {
    if (b[i] != '{') continue; const size_t end = std::min(n, i + (64 << 10)); size_t k = i; int deep = 0; bool says = false;
    for (; k < end; k++) { const char c = b[k]; if (says) { if (c == '\\') k++; else says = c != '"'; } else if (c == '"') says = true; else if (c == '{') deep++; else if (c == '}' && !--deep) break; }
    if (k >= end) continue; id x = [NSJSONSerialization JSONObjectWithData:[d subdataWithRange:NSMakeRange(i, k + 1 - i)] options:0 error:nil]; if ([x isKindOfClass:NSDictionary.class] && x[has]) { [a addObject:x]; i = k; }
  }
  return a;
}
// Before any of them is read (boot). Returns what there is to say about it: nothing, if all of them are whole. then: what follows if nothing of it can be read. in: what the list in it is called; without it there is only one thing in the file
std::string Control::listsWhole() {
  struct List { std::string file; const char *name, *what, *then; NSString *in, *has; }; std::string said; const char *anew = ", so it begins anew";
  for (const List &l : std::vector<List>{
      {support + "/settings.json", "settings", "Your settings", ", so they begin anew", nil, nil}, {support + "/recording.json", "recording", "What you have set for recording", anew, nil, nil}, {support + "/inputs.json", "inputs", "What you have set for the inputs", anew, nil, nil}, {support + "/inout.json", "artist", "The name of the artist", ", so there is none", nil, nil},
      {support + "/controllers.json", "controllers", "What your controllers have learned", ", so they have to learn it again", @"list", @"map"}, {support + "/recent.json", "last songs", "The list of the songs you had open last", anew, @"songs", @"path"}, {support + "/references.json", "references", "The list of your references", anew, @"list", @"path"}, {layerDir() + "/names.json", "pictures", "The list of your pictures and films", anew, nil, nil},
      {support + "/Library/library.json", "samples", "The list of your samples", ", so they are listened to again", @"list", @"file"}, {crateDir() + "/crate.json", "crate", "The list of the crate", ". Its records are all here, but in another order and without the places you have set in them", @"list", @"id"}, {ownDir() + "/endless.json", "endless", "What Endless remembers", ", so it begins anew and has no folder", nil, nil}, {iceDir() + "/frozen.json", "frozen", "The list of the frozen tracks", anew, @"list", @"f"}}) @autoreleasepool {
    struct stat st; if (stat(l.file.c_str(), &st)) continue; NSData *d = [NSData dataWithContentsOfFile:N(l.file)]; if (d && [[NSJSONSerialization JSONObjectWithData:d options:0 error:nil] isKindOfClass:NSDictionary.class]) continue;
    NSArray *good = l.has ? stillGood(d, l.has) : nil; const std::string as = std::string("unreadable ") + l.name + " " + dated() + ".json"; if (rename(l.file.c_str(), (l.file.substr(0, l.file.rfind('/') + 1) + as).c_str())) good = nil, said += (said.empty() ? "" : " ") + std::string(l.what) + " couldn't be read.";          /* nothing can be written here, so it stays as it is */
    else said += (said.empty() ? "" : " ") + std::string(l.what) + (good.count && [[NSJSONSerialization dataWithJSONObject:@{@"v": @8, l.in: good} options:0 error:nil] writeToFile:N(l.file) atomically:YES] ? " was damaged. What can still be read of it is there again" : std::string(" couldn't be read") + l.then) + ". The file is kept as “" + as + "”.";
  }
  return said;
}

// ---------------------------------------------------------------- the song it opens with
static double written(const std::string &f) { struct stat st; return stat(f.c_str(), &st) ? 0 : (double)st.st_mtimespec.tv_sec + st.st_mtimespec.tv_nsec * 1e-9; }
// This copy of the app has just read or written it. first: it has only been opened, and nobody has done anything in it yet
void Control::songMine(bool first) { songIs = written(support + "/autosave.chimeradaw"); if (first) { songDoc = P.doc; songAt = changes(); } }
// Before it is written (save). false: it isn't, because another copy has written there since, and nothing at all has been done in this one
bool Control::songBefore() {
  const std::string a = support + "/autosave.chimeradaw", b = support + "/autosave before.chimeradaw"; const double at = written(a); if (at <= 0) return true;
  if (at != songIs) {
    if (P.doc == songDoc && changes() == songAt) return false;
    if (alone()) {          // as long as the other one is open it has its song itself, and writes it once more when it is closed
      NSData *d = [NSData dataWithContentsOfFile:N(a)]; NSDictionary *j = O(d ? [NSJSONSerialization JSONObjectWithData:d options:0 error:nil] : nil); Project p; const std::string dir = music + "/Kept songs"; [NSFileManager.defaultManager createDirectoryAtPath:N(dir) withIntermediateDirectories:YES attributes:nil error:nil];
      if (I(j[@"unsaved"]) && fromFile(j, p)) if (const std::string to = dir + "/" + safe(p.title) + " " + dated() + ".chimeradaw"; [d writeToFile:N(to) options:NSDataWritingAtomic error:nil]) { nightKeeps(p); homeSeen(to, p); toast("“" + p.title + "”, which was open in the other copy of Chimera DAW, is in the kept songs"); }
    }
  }
  unlink(b.c_str()); link(a.c_str(), b.c_str()); return true;          // the same file under a second name: what is written now takes only the first one
}
// The app is being left, and another copy of it is open, which writes over the last song sooner or later. It may be an older one, that knows nothing of all this
void Control::songLeft() { if ((P.doc != songDoc || changes() != songAt) && !alone() && !keepFile().empty()) dirty = false; }
}  // namespace ch
