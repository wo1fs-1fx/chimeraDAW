#import "forge.h"
#import <Foundation/Foundation.h>
#include <atomic>
#include <cstdio>
#include <map>
#include <sys/stat.h>
#include <thread>
#include "../engine/forge/pack.h"

namespace ch {
static std::string mark(const std::string &samples) { return samples + "/" + Forge::PLACE + "/.made"; }
static int made(const std::string &samples) { return [NSString stringWithContentsOfFile:@(mark(samples).c_str()) encoding:NSUTF8StringEncoding error:nil].intValue; }          // by which version they were made, 0: not yet
bool Forge::wanted(const std::string &samples) { return made(samples) < VERSION; }          // what you threw away stays away: only the mark counts
void Forge::forget(const std::string &samples) { unlink(mark(samples).c_str()); }
bool Forge::known(const std::string &file, std::string &kind, double &bpm) {
  static const std::map<std::string, std::pair<std::string, double>> all = [] { std::map<std::string, std::pair<std::string, double>> m; for (auto &s : smith::pack()) m[std::string(PLACE) + "/" + s.dir + "/" + s.name + ".wav"] = {s.kind, s.name.size() > 4 && s.name.compare(s.name.size() - 4, 4, " 174") == 0 ? 174. : 0.}; return m; }();
  auto i = all.find(file); if (i == all.end()) return false; kind = i->second.first; bpm = i->second.second; return true;
}
// Sixteen bits, with the little noise that lets a tail fade instead of crackle
static bool write(const std::string &to, const smith::Wave &w) {
  const size_t n = w.n(); std::vector<uint8_t> b(44 + n * 4); auto p2 = [&](size_t at, uint32_t v) { b[at] = (uint8_t)v; b[at + 1] = (uint8_t)(v >> 8); }; auto p4 = [&](size_t at, uint32_t v) { p2(at, v & 0xFFFF); p2(at + 2, v >> 16); }; std::memcpy(&b[0], "RIFF", 4); p4(4, (uint32_t)(36 + n * 4)); std::memcpy(&b[8], "WAVEfmt ", 8); p4(16, 16); p2(20, 1); p2(22, 2); p4(24, 48000); p4(28, 192000); p2(32, 4); p2(34, 16); std::memcpy(&b[36], "data", 4); p4(40, (uint32_t)(n * 4));
  smith::Dice d(n); for (size_t i = 0; i < n; i++) for (int c = 0; c < 2; c++) { const double v = std::clamp(c ? w.r[i] : w.l[i], -1., 1.); p2(44 + i * 4 + (size_t)c * 2, (uint32_t)(uint16_t)(int16_t)std::clamp(std::lrint(v * 32766 + (v == 0 ? 0 : (d.bi() + d.bi()) * .5)), -32767L, 32767L)); }
  const std::string t = to + ".part"; FILE *f = fopen(t.c_str(), "wb"); if (!f) return false; const bool ok = fwrite(b.data(), 1, b.size(), f) == b.size(); if (fclose(f) || !ok) { unlink(t.c_str()); return false; } return !rename(t.c_str(), to.c_str());
}
void Forge::start(const std::string &samples, std::function<void(int, int)> told) {
  struct Job { std::vector<smith::Sound> list; std::string root; std::function<void(int, int)> told; std::atomic<size_t> next{0}; std::atomic<int> count{0}, left{0}, bad{0}; }; auto j = std::make_shared<Job>(); j->list = smith::pack(); const int have = made(samples); std::erase_if(j->list, [have](const smith::Sound &s) { return s.since <= have; }); j->root = samples + "/" + PLACE; j->told = std::move(told); smith::plans();
  for (auto &s : j->list) [NSFileManager.defaultManager createDirectoryAtPath:@((j->root + "/" + s.dir).c_str()) withIntermediateDirectories:YES attributes:nil error:nil];
  const int hands = std::clamp((int)std::thread::hardware_concurrency() - 3, 1, 8); j->left = hands; const int all = (int)j->list.size(); const std::string done = mark(samples);
  for (int h = 0; h < hands; h++) dispatch_async(dispatch_get_global_queue(QOS_CLASS_UTILITY, 0), ^{ for (size_t i; (i = j->next++) < j->list.size();) { @autoreleasepool { const smith::Sound &s = j->list[i]; if (!write(j->root + "/" + s.dir + "/" + s.name + ".wav", s.make())) j->bad++; const int n = ++j->count; if (n < all) dispatch_async(dispatch_get_main_queue(), ^{ j->told(n, all); }); } }
    if (--j->left == 0) { if (!j->bad) [[NSString stringWithFormat:@"%d\n", VERSION] writeToFile:@(done.c_str()) atomically:YES encoding:NSUTF8StringEncoding error:nil]; dispatch_async(dispatch_get_main_queue(), ^{ j->told(all, all); }); } });          // if the disk was full, it tries again the next time it starts
}
}  // namespace ch
