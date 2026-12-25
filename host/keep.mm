// Control, continued: Keep That. Something good has gone by, and one key keeps it: the last 8, 16 or 32 bars that were heard, of everything or of one track, as a sample, as a region on a track of its own, or as a file.
//
// What was played is in the memory (memory.h), and where its bar lines are the engine has written down (went.h). The piece is cut out and written
// by a thread in the background, so nothing about the music waits for it, and it is the same to the last bit that went out to the speakers.
#import "control.h"
#import "bounce.h"
#import "regions.h"
#import "util.h"
#include <sys/stat.h>
#include <unistd.h>

namespace ch {
NSDictionary *Control::keepJson() { return @{@"bars": @(keepHow.bars), @"one": @(keepHow.one), @"to": @(keepHow.to)}; }
void Control::keepNo(const std::string &why, const std::string &who) { tell(@{@"t": @"keptThat", @"ok": @NO, @"why": N(why), @"of": N(who)}); }

// how: only how it is to be done from now on. once: this time only, and the key stays as it was
void Control::keepDo(NSDictionary *j) {
  const std::string w = U(j[@"do"]); if (stillDo(j, w)) return; KeepHow n = keepHow; if (j[@"bars"]) n.bars = clampv(I(j[@"bars"]), 1, 256); if (j[@"one"]) n.one = I(j[@"one"]) != 0; if (j[@"to"]) n.to = clampv(I(j[@"to"]), 0, (int)KP_FILE); if (!I(j[@"once"]) && !(n == keepHow)) { keepHow = n; soundKeep(); tell(@{@"t": @"keepHow", @"how": keepJson()}); } if (w == "how") return;
  Keep k; k.how = n; k.doc = P.doc; if (n.one) { k.slot = I(j[@"h"], selected); auto i = P.heads.find(k.slot); if (i == P.heads.end() || k.slot < 0 || k.slot >= USERHEADS || i->second.type == T_NERVE) return keepNo("which"); k.name = i->second.name; k.like = i->second; }
  k.title = P.title; k.now = ears.songAt(hostS()); k.asked = nowS(); std::vector<Went> v; ears.went(v, (int64_t)(k.now - e->sr)); k.until = Memory::soon(v, k.now); keeps.push_back(k); keepTick();
}
// Whoever presses less than a beat early means the bar that is about to end, so it waits for that. If the song stops before, it doesn't
void Control::keepTick() { for (auto i = keeps.begin(); i != keeps.end();) { if (i->until > 0 && running && (double)e->clock() < i->until + 64 && nowS() - i->asked < 4) { ++i; continue; } const Keep k = *i; if (keepCut(k)) i = keeps.erase(i); else ++i; } }

bool Control::keepCut(Keep k) {          // a copy: what a block takes along of a reference is only where it was. No: the end of the piece isn't out of the mix yet, so once more in a moment. It has heads and a limiter to go through, and comes out a few milliseconds after its bar line
  Head *q = k.slot < 0 || P.doc != k.doc ? nullptr : at(k.slot); const int id = q ? memory.of(q) : 0; const auto no = [&](const char *why) { keepNo(why, k.name); return true; }; if (k.slot >= 0 && !id) return no("none"); const double sr = e->sr; const int ahead = q ? q->tap.ahead.load() : 0, D = (int)std::lround(Memory::SEAM * sr);
  std::vector<Went> v; ears.went(v, memory.first(0) - 2 * (int64_t)sr); Span s; const int lag = v.empty() ? 0 : v.back().lag; if (!Memory::span(v, sr, std::max(k.now, k.until + 2), (double)(memory.first(id) + D - lag + ahead), k.how.bars, s)) return no("none");
  const int64_t n = std::llround(s.f1 - s.f0), a = (int64_t)std::floor(s.f0 + 1e-6) + s.lag - ahead;          /* the frame a region that begins on this bar line begins with, so that the first of it is in */ if (a + n > memory.last(id) && nowS() - k.asked < 4) return false; const bool file = k.how.to == KP_FILE; const std::string dir = file ? music : lib.root + "/Kept", root = lib.root; [NSFileManager.defaultManager createDirectoryAtPath:N(dir) withIntermediateDirectories:YES attributes:nil error:nil]; if (ears.free(dir) < (double)n * 6 + 50e6) { keepNo("full"); return true; }
  const std::string tail = ", " + std::to_string(s.bars) + (s.bars == 1 ? " bar, " : " bars, ") + few(s.bpm) + " bpm", room = " 999" + tail, full = fitted(k.slot < 0 ? k.title : k.name, room), who = full.substr(0, full.size() - room.size()); auto live = alive; if (!keepQ) keepQ = dispatch_queue_create("chimera.keep", dispatch_queue_attr_make_with_qos_class(DISPATCH_QUEUE_SERIAL, QOS_CLASS_USER_INITIATED, 0));
  dispatch_async(keepQ, ^{ @autoreleasepool {
    std::vector<float> l((size_t)(n + D)), r(l.size()); std::string why, path; float top = 0, up = 0; if (!memory.read(id, a - D, n + D, l.data(), r.data())) why = "again"; else { for (int64_t i = D; i < n + D; i++) top = std::max(top, std::max(std::fabs(l[(size_t)i]), std::fabs(r[(size_t)i]))); if (top < 1e-4f) why = "silent"; }
    if (why.empty()) { Memory::seam(l.data() + D, r.data() + D, n, l.data(), r.data(), D); if (top > .9999f && id) { const float g = .9999f / top; up = -20 * std::log10(g); for (auto *b : {&l, &r}) for (float &x : *b) x *= g; }          /* by itself a track may be louder than a file can hold. A region of it makes up for that */ if (!keepWrite(dir, who, tail, l.data() + D, r.data() + D, n, sr, s, path)) why = "full"; }
    dispatch_async(dispatch_get_main_queue(), ^{ if (!*live) return; if (why != "again") keepDone(k, s, path, up, why); else if (nowS() - k.asked < 4) keeps.push_back(k);          /* the oldest of it went in the moment between choosing and reading: once more, without that */ else keepNo("none", k.name); });
  } }); return true;
}
// Written under another name first, so that nobody ever finds half of it, and never over anything that is there. The number comes right behind the name, where it is still to be seen in a narrow list: Night Market 2, 8 bars, 174 bpm. It says in it that it goes round, and at which tempo: samplers and other music apps read that. What has no beats doesn't go round
bool Control::keepWrite(const std::string &dir, const std::string &who, const std::string &tail, const float *l, const float *r, int64_t n, double sr, const Span &s, std::string &path) {
  const std::string half = dir + "/" + who + tail + "." + std::to_string(getpid()) + ".part"; FILE *f = fopen(half.c_str(), "wb"); if (!f) return false; uint8_t h[44] = {0}; bool ok = fwrite(h, 1, sizeof h, f) == sizeof h; std::vector<uint8_t> o;
  for (int64_t i = 0; i < n && ok; i += 16384) { const int64_t m = std::min<int64_t>(16384, n - i); o.resize((size_t)m * 6); for (int64_t k = 0; k < m; k++) for (int c = 0; c < 2; c++) { const int32_t v = (int32_t)std::lrint(clampv((double)(c ? r : l)[i + k], -1., 1.) * 8388607.); uint8_t *p = &o[(size_t)(k * 6 + c * 3)]; p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8); p[2] = (uint8_t)(v >> 16); } ok = fwrite(o.data(), 1, o.size(), f) == o.size(); }
  ok = ok && Bounce::head(f, 24, (long)n, sr, s.beats > 0, s.beats, s.bpm, -1) && !fflush(f) && !fsync(fileno(f)); ok &= !fclose(f); std::vector<std::string> all; for (NSString *x in [NSFileManager.defaultManager contentsOfDirectoryAtPath:N(dir) error:nil]) all.push_back(U(x)); for (int k = 1; ok && k < 100000; k++) { const std::string is = who + (k > 1 ? " " + std::to_string(k) : ""); if (std::any_of(all.begin(), all.end(), [&](const std::string &x) { return x.starts_with(is + ", ") && x.ends_with(".wav"); })) continue; path = dir + "/" + is + tail + ".wav"; if (!renamex_np(half.c_str(), path.c_str(), RENAME_EXCL)) return true; if (errno != EEXIST) ok = false; } unlink(half.c_str()); return false;          // it has only just been made here
}
void Control::keepDone(const Keep &k, const Span &s, const std::string &path, double up, const std::string &why) {
  if (!why.empty()) return keepNo(why, k.name); const bool file = k.how.to == KP_FILE; const std::string in = file ? "" : Library::plain(path.substr(lib.root.size() + 1)), last = path.substr(path.rfind('/') + 1), name = last.substr(0, last.size() - 4); int slot = -1; if (!file) { { std::lock_guard<std::mutex> g(sungM); sungAt[in] = s.bpm; } lib.scan(); } if (k.how.to == KP_TRACK) slot = keepLay(k, s, in, name, up);
  tell(@{@"t": @"keptThat", @"ok": @YES, @"bars": @(s.bars), @"asked": @(k.how.bars), @"to": @(k.how.to), @"of": N(k.name), @"name": N(name), @"path": N(path), @"f": N(file ? "" : Library::idOf(in)), @"h": @(slot), @"bpm": @(s.bpm), @"p": @(s.p), @"other": @(P.doc != k.doc)});
}
// On a track of its own, where it was heard. Everything it is made of sounds there as well, so the new track is silent until somebody wants it instead. What a track sent to the echo and the reverb isn't in it: the new one sends as much
int Control::keepLay(const Keep &k, const Span &s, const std::string &file, const std::string &name, double up) {
  if (P.doc != k.doc || P.sec.empty()) return -1; const int t = freeSlot(); if (t < 0) return -1; snap(""); HeadM q = newHead(T_TRACK); const bool one = k.slot >= 0; q.name = one ? cut(k.name, 32) + " kept" : "Kept mix"; { const std::string own = q.name; auto taken = [&] { return std::any_of(P.heads.begin(), P.heads.end(), [&](const auto &x) { return x.second.name == q.name; }); }; for (int n = 2; taken(); n++) q.name = own + " " + std::to_string(n); }
  for (auto &[i, x] : P.heads) if (i < USERHEADS) q.ord = std::max(q.ord, order(i) + 1); q.mute = true; if (one) { const HeadM &m = P.heads.count(k.slot) ? P.heads[k.slot] : k.like; for (int i : {P_ECHO, P_SPACE}) q.par[(size_t)i] = m.par[(size_t)i]; q.bus = m.bus; q.out = m.out; for (auto &r : m.rides) if (!r.dev && (r.par == P_ECHO || r.par == P_SPACE || r.par >= P_BUS)) q.rides.push_back(r); if (P.heads.count(k.slot)) q.ord = order(k.slot) + .5f; }
  ClipM c; c.id = nextClip(); c.file = file; c.name = cut(name, 60); c.bpm = clampv(s.bpm, 20., 999.); c.sync = s.even ? SY_PITCH : SY_OFF; c.gain = (float)std::min(24., up); c.len = std::min(s.beats, P.total()); double n = 0; const double a = P.startOf(s.uid, &n); double x = a >= 0 && s.at < n - 1e-6 ? a + s.at : s.p; x = clampv(x, 0., P.total() - c.len); q.clips = {clipAt(P, c, x)};
  for (auto &z : P.sec) z.letter[t] = 0; song(); addHead(t, q); aside(t); lastAdded = t; tidyOrder(); tellAll(); tell(@{@"t": @"added", @"slot": @(t), @"quiet": @1}); return t;
}
void Control::keepQuit() { keeps.clear(); if (keepQ) dispatch_sync(keepQ, ^{}); memory.close(); }          // what is being written is written to its end
}  // namespace ch
