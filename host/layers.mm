// Control, continued: what a song looks like on the Visuals page (web/js/vset.js), and the pictures, logos and films you lay over a visual (web/js/layer.js).
//
// Of each picture and film the app keeps a copy of its own, in the folder Layers beside the song it opens with. Its name there is made of what is in it, so the same one is never kept twice, and a song shows it again
// when the original has been moved or thrown away. The server (server.mm, /layer/) answers for names of that kind and for no others.
#import <AppKit/AppKit.h>
#import <CommonCrypto/CommonDigest.h>
#import "control.h"
#import "util.h"
#include <copyfile.h>
#include <sys/stat.h>
#include <unistd.h>

namespace ch {
constexpr size_t WORDS = 12000;             // so long the settings of one song may be, as text. They are a few hundred
constexpr double SIDE = 2048;                // and so many pixels a picture has on its longer side at the most: as wide as a cinema's screen
static std::string endOf(const std::string &p) { const size_t d = p.rfind('.'); std::string e = d == std::string::npos ? "" : p.substr(d + 1); for (char &c : e) c = (char)tolower(c); return e; }
static bool isFilm(const std::string &end) { return end == "mp4" || end == "mov" || end == "m4v"; }
static bool isLayer(const std::string &s) { if (s.size() < 20 || s[16] != '.') return false; for (size_t i = 0; i < 16; i++) if (!isxdigit((unsigned char)s[i])) return false; const std::string e = s.substr(17); return e == "png" || isFilm(e); }
static std::string nameFor(NSData *a, NSData *b, const std::string &end) { CC_SHA1_CTX c; CC_SHA1_Init(&c); for (NSData *d in @[a, b]) CC_SHA1_Update(&c, d.bytes, (CC_LONG)d.length); uint8_t h[20]; CC_SHA1_Final(h, &c); char s[17]; for (int i = 0; i < 8; i++) std::snprintf(s + i * 2, 3, "%02x", h[i]); return std::string(s) + "." + end; }

// ---------------------------------------------------------------- what a song looks like
// Only written when there is something to say, so a song that leaves the visuals as they come is the same file, and the same record in the crate, as before
NSDictionary *Control::visTo(NSDictionary *f, const Project &p) { if (!p.markers.empty()) { NSMutableDictionary *d = [f mutableCopy]; d[@"markers"] = marksJson(p); f = d; } /* the same goes for its markers */ if (p.vis.empty() || p.vis == "{}") return f; NSMutableDictionary *d = [f mutableCopy]; d[@"vis"] = N(p.vis); return d; }
// ui: a song from before 0.13 has it among the things of its window (which visual, its glass, how strongly it reacts, what feeds it). Then those are its own from now on, and one that never touched them starts plain
std::string Control::visOf(NSDictionary *f, bool ui) {
  if (!ui) { const std::string v = U(f[@"vis"]); return v.size() <= WORDS ? jsonIn(v) : ""; }
  NSDictionary *u = O([NSJSONSerialization JSONObjectWithData:[N(U(f[@"ui"])) dataUsingEncoding:NSUTF8StringEncoding] ?: [NSData data] options:0 error:nil]); NSMutableDictionary *o = [NSMutableDictionary new]; auto say = [&](NSString *k, NSString *as, NSString *usual) { const std::string v = U(u[k]); if (!v.empty() && v != U(usual)) o[as] = N(cut(v, 400)); };
  say(@"vis", @"now", @"altar"); say(@"glass", @"glass", @""); say(@"fx", @"fx", @""); say(@"cut", @"cut", @""); say(@"feed", @"feed", @"auto,auto,auto,auto"); if (o[@"feed"]) say(@"feedn", @"feedn", @""); if (const double g = D(u[@"vg"], 1); g >= .3 && g <= 2.5 && std::fabs(g - 1) > .005) o[@"gain"] = @(g); const std::string v = J(o); return v.size() <= WORDS ? v : "{}";
}
// Nothing may flash: read once, and kept in a file of its own like the look
bool Control::calm() { if (still < 0) still = !support.empty() && [[NSString stringWithContentsOfFile:N(support + "/still.txt") encoding:NSUTF8StringEncoding error:nil] hasPrefix:@"1"]; return still > 0; }

// ---------------------------------------------------------------- the pictures and the films
std::string Control::layerDir() const { return support + "/Layers"; }
NSData *Control::layerOf(const std::string &name) const { return isLayer(name) ? [NSData dataWithContentsOfFile:N(layerDir() + "/" + name) options:NSDataReadingMappedIfSafe error:nil] : nil; }          // mapped: of a long film only what is asked for is ever read
static NSDictionary *namesIn(const std::string &dir) { NSData *d = [NSData dataWithContentsOfFile:N(dir + "/names.json")]; return d ? O([NSJSONSerialization JSONObjectWithData:d options:0 error:nil]) : @{}; }          // what each was called when it came, and when that was
NSArray *Control::layerList() const { NSMutableArray *a = [NSMutableArray new]; NSDictionary *n = namesIn(layerDir()); struct stat st; for (NSString *k in n) { const std::string f = U(k); if (isLayer(f) && !stat((layerDir() + "/" + f).c_str(), &st)) [a addObject:@{@"f": k, @"n": N(U(A(n[k]).firstObject)), @"at": @(D(A(n[k]).lastObject)), @"film": @(isFilm(f.substr(17)))}]; } [a sortUsingComparator:^NSComparisonResult(NSDictionary *x, NSDictionary *y) { return [y[@"at"] compare:x[@"at"]]; }]; return a.count > 24 ? [a subarrayWithRange:NSMakeRange(0, 24)] : a; }
// A picture as the page wants it: upright, in the colours of a screen, no larger than SIDE, and what was see-through still is. A drawing (PDF, SVG) is made that large
static NSData *pngOf(NSImage *i) {
  if (!i.valid || i.size.width < 1 || i.size.height < 1) return nil; double pw = 0, ph = 0; for (NSImageRep *r in i.representations) if (r.pixelsWide > pw) { pw = (double)r.pixelsWide; ph = (double)r.pixelsHigh; } if (pw < 1 || ph < 1) { pw = i.size.width * 1000; ph = i.size.height * 1000; }
  const double k = std::min(1., SIDE / std::max(pw, ph)); const NSInteger w = std::max(1L, std::lround(pw * k)), h = std::max(1L, std::lround(ph * k)); NSBitmapImageRep *b = [[NSBitmapImageRep alloc] initWithBitmapDataPlanes:nullptr pixelsWide:w pixelsHigh:h bitsPerSample:8 samplesPerPixel:4 hasAlpha:YES isPlanar:NO colorSpaceName:NSDeviceRGBColorSpace bytesPerRow:0 bitsPerPixel:0]; b = [b bitmapImageRepByRetaggingWithColorSpace:NSColorSpace.sRGBColorSpace] ?: b; NSGraphicsContext *c = [NSGraphicsContext graphicsContextWithBitmapImageRep:b]; if (!c) return nil;
  [NSGraphicsContext saveGraphicsState]; NSGraphicsContext.currentContext = c; c.imageInterpolation = NSImageInterpolationHigh; [i drawInRect:NSMakeRect(0, 0, w, h) fromRect:NSZeroRect operation:NSCompositingOperationCopy fraction:1 respectFlipped:NO hints:nil]; [NSGraphicsContext restoreGraphicsState]; return [b representationUsingType:NSBitmapImageFileTypePNG properties:@{}];
}
// One comes in: from the disk (path), or through the page (d). Reading a large photograph takes a moment, and a film from another disk takes a few, so that is done beside
void Control::layerTake(std::shared_ptr<Client> who, const std::string &from, NSData *d, const std::string &called) {
  const std::string path = from /* its own: a block keeps only the address of what was handed in by reference */, full = called.empty() ? path.substr(path.rfind('/') + 1) : called, name = cut(full, 120), end = endOf(full) /* a long name is cut, and its end goes with it */, dir = layerDir(); auto here = alive; dispatch_async(dispatch_get_global_queue(QOS_CLASS_USER_INITIATED, 0), ^{ @autoreleasepool {
    std::string file, why; [NSFileManager.defaultManager createDirectoryAtPath:N(dir) withIntermediateDirectories:YES attributes:nil error:nil]; struct stat st;
    if (isFilm(end)) { NSData *a = d, *b = [NSData data]; if (!path.empty()) @try { NSFileHandle *f = [NSFileHandle fileHandleForReadingAtPath:N(path)]; const unsigned long long n = [f seekToEndOfFile], part = 1 << 20; [f seekToFileOffset:0]; a = [f readDataOfLength:part]; [f seekToFileOffset:n > part ? n - part : 0]; b = [[f readDataOfLength:part] mutableCopy]; [(NSMutableData *)b appendBytes:&n length:sizeof n]; [f closeFile]; } @catch (NSException *) { a = nil; }          /* a film that is still in the cloud, or on a disk that was pulled out: these calls don't say no, they throw */ if (!a.length) why = "Couldn't read " + name; else { file = nameFor(a, b, end); const std::string to = dir + "/" + file, half = to + ".part"; if (stat(to.c_str(), &st)) { unlink(half.c_str()); const bool ok = path.empty() ? [d writeToFile:N(half) atomically:NO] : !copyfile(path.c_str(), half.c_str(), nullptr, COPYFILE_DATA | COPYFILE_CLONE); if (!ok || rename(half.c_str(), to.c_str())) { unlink(half.c_str()); why = "Couldn't copy " + name + ". Is there room on this Mac?"; } } } }
    else { NSData *p = pngOf(path.empty() ? [[NSImage alloc] initWithData:d] : [[NSImage alloc] initWithContentsOfFile:N(path)]); if (!p.length) why = name + " is neither a picture nor a film that can be shown here"; else { file = nameFor(p, [NSData data], "png"); const std::string to = dir + "/" + file; if (stat(to.c_str(), &st) && ![p writeToFile:N(to) atomically:YES]) why = "Couldn't keep " + name + ". Is there room on this Mac?"; } }
    dispatch_async(dispatch_get_main_queue(), ^{ if (*here) layerIn(who, file, name, why); }); } });
}
void Control::layerIn(std::shared_ptr<Client> who, const std::string &file, const std::string &name, const std::string &why) {
  if (!why.empty()) { NSDictionary *o = @{@"t": @"layer", @"why": N(why)}; if (who) srv.text(*who, J(o)); else tell(o); return; } NSMutableDictionary *n = [namesIn(layerDir()) mutableCopy]; n[N(file)] = @[N(name), @(std::floor(nowS()))]; [[NSJSONSerialization dataWithJSONObject:n options:0 error:nil] writeToFile:N(layerDir() + "/names.json") atomically:YES];
  NSDictionary *o = @{@"t": @"layer", @"f": N(file), @"n": N(name), @"film": @(isFilm(file.substr(17)))}; if (who) srv.text(*who, J(o)); else tell(o);
}

// c: vis (v: the settings as text), calm (on), layer (do: pick, dropped, list)
bool Control::visDo(std::shared_ptr<Client> who, NSDictionary *j, const std::string &c) {
  const int me = who ? who->id : -1;
  if (c == "vis") { const std::string v = jsonIn(U(j[@"v"])); if (v.empty() || v.size() > WORDS || v == P.vis) return true; P.vis = v; mark(); tell(@{@"t": @"vis", @"v": N(v)}, me); return true; }
  if (c == "calm") { still = I(j[@"on"], !calm()) ? 1 : 0; if (!support.empty()) [(still ? @"1" : @"0") writeToFile:N(support + "/still.txt") atomically:YES encoding:NSUTF8StringEncoding error:nil]; tell(@{@"t": @"calm", @"on": @(still > 0)}); return true; }
  if (c != "layer") return false; const std::string w = U(j[@"do"]);
  if (w == "pick") { if (askFiles) { askSay = "Choose a picture, a logo or a film to lay over the visual"; askFiles([this, who](std::vector<std::string> v) { if (!v.empty()) layerTake(who, v[0], nil, ""); }); } }
  else if (w == "dropped") { const std::vector<std::string> v = nowS() - landedAt < 60 ? landed : std::vector<std::string>(); landed.clear(); if (v.empty()) srv.text(*who, J(@{@"t": @"layer", @"send": @YES})); else layerTake(who, v[0], nil, ""); }          // the page may only see what is in a file, not where it lies: that was taken down as it was let go. If it wasn't, the page sends all of it
  else if (w == "list") srv.text(*who, J(@{@"t": @"layers", @"list": layerList()}));
  return true;
}
}  // namespace ch
