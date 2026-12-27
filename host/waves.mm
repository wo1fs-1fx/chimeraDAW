#import "waves.h"
#import "util.h"
#include <map>
#include <mutex>
#include <sys/stat.h>

namespace ch::waves {
static std::mutex busy; static std::string at;
struct Shelf { std::mutex making; std::weak_ptr<const levi::Table> of[2]; struct timespec when = {0, 0}; long long size = -1; }; static std::map<std::string, std::shared_ptr<Shelf>> shelves;          // by the path of the file. of: the whole one, the lean one
void home(const std::string &d) { std::lock_guard<std::mutex> g(busy); at = d; reader = find; } std::string dir() { std::lock_guard<std::mutex> g(busy); return at; }
static bool isWav(NSString *f) { return [f.pathExtension.lowercaseString isEqual:@"wav"] && ![f hasPrefix:@"."]; }
static std::vector<std::string> folders(const std::string &top) {          // the folder itself, and what lies in it one step down
  std::vector<std::string> v{top}; if (top.empty()) return v; for (NSString *f in [[NSFileManager.defaultManager contentsOfDirectoryAtPath:N(top) error:nil] sortedArrayUsingSelector:@selector(localizedStandardCompare:)]) { BOOL is = NO; NSString *p = [N(top) stringByAppendingPathComponent:f]; if (![f hasPrefix:@"."] && [NSFileManager.defaultManager fileExistsAtPath:p isDirectory:&is] && is) v.push_back(U(p)); if (v.size() > 200) break; } return v; }
static std::string pathOf(const std::string &name) {
  if (name.empty() || name.size() > 200 || name[0] == '.' || name.find('/') != std::string::npos || name.find('\0') != std::string::npos) return ""; const std::string top = dir(); if (top.empty()) return "";          // a song can say anything: only what lies in there is ever opened
  struct stat st; for (const std::string &d : folders(top)) for (const char *e : {".wav", ".WAV"}) if (const std::string f = d + "/" + name + e; !stat(f.c_str(), &st) && S_ISREG(st.st_mode)) return f; return ""; }
std::vector<Group> list() {
  std::vector<Group> all; const std::string top = dir(); if (top.empty()) return all; size_t n = 0; for (const std::string &d : folders(top)) @autoreleasepool { Group g; if (d != top) g.name = d.substr(d.rfind('/') + 1); for (NSString *f in [[NSFileManager.defaultManager contentsOfDirectoryAtPath:N(d) error:nil] sortedArrayUsingSelector:@selector(localizedStandardCompare:)]) if (isWav(f) && n < 2000) { g.of.push_back(U(f.stringByDeletingPathExtension)); n++; } if (!g.of.empty()) all.push_back(std::move(g)); } return all; }

// ---------------------------------------------------------------- the file
static uint32_t four(const uint8_t *p) { return p[0] | p[1] << 8 | p[2] << 16 | (uint32_t)p[3] << 24; }
bool read(const std::string &file, std::vector<float> &x, int &size, std::string *why, int channel) {
  const auto no = [&](const char *w) { if (why) *why = w; return false; }; struct stat st; if (stat(file.c_str(), &st) || !S_ISREG(st.st_mode)) return no("it isn't there"); if (st.st_size > (128 << 20)) return no("it is too long for a wave table"); NSData *d = [NSData dataWithContentsOfFile:N(file)]; const uint8_t *b = (const uint8_t *)d.bytes; const size_t n = d.length;
  if (n < 44 || memcmp(b, "RIFF", 4) || memcmp(b + 8, "WAVE", 4)) return no("it is no WAV file"); int kind = 0, ch = 0, bits = 0; const uint8_t *data = nullptr; size_t len = 0; size = 0;
  for (size_t p = 12; p + 8 <= n;) { const size_t z = four(b + p + 4), q = p + 8, m = std::min(z, n - q);
    if (!memcmp(b + p, "fmt ", 4) && m >= 16) { kind = b[q] | b[q + 1] << 8; ch = b[q + 2] | b[q + 3] << 8; bits = b[q + 14] | b[q + 15] << 8; if (kind == 0xFFFE && m >= 26) kind = b[q + 24] | b[q + 25] << 8; }
    else if (!memcmp(b + p, "clm ", 4) && m > 3 && !memcmp(b + q, "<!>", 3)) { size = 0; for (size_t i = 3; i < m && i < 9 && b[q + i] >= '0' && b[q + i] <= '9'; i++) size = size * 10 + b[q + i] - '0'; }          // how many samples a place has, as Serum says it
    else if (!memcmp(b + p, "data", 4) && !data) { data = b + q; len = m; } if (z > n) break; p = q + z + (z & 1); }
  const int w = bits / 8; if (!data || ch < 1 || ch > 32 || !((kind == 1 && (w == 2 || w == 3 || w == 4)) || (kind == 3 && w == 4))) return no("it holds its samples in a way this app can't read"); const size_t k = len / (size_t)(w * ch); if (k < 8) return no("there is nothing in it");
  if (size < 8 || size > levi::LONGEST_WAVE || (size_t)size > k) size = k <= levi::LONGEST_WAVE && k % levi::WAVE ? (int)k : levi::WAVE; if (k < (size_t)size) return no("it is shorter than one wave");          // without that mark: places of 2048 samples, or all of it is one single wave
  const size_t most = std::min(k / (size_t)size, (size_t)levi::MOST_PLACES) * (size_t)size; x.resize(most); const uint8_t *p = data + (size_t)(std::clamp(channel, 0, ch - 1) * w); for (size_t i = 0; i < most; i++, p += w * ch) { float v; if (kind == 3) memcpy(&v, p, 4); else v = w == 2 ? (float)(int16_t)(p[0] | p[1] << 8) * 0x1p-15f : w == 3 ? (float)((int32_t)((uint32_t)(p[0] << 8 | p[1] << 16) | (uint32_t)p[2] << 24) >> 8) * 0x1p-23f : (float)(int32_t)four(p) * 0x1p-31f; x[i] = std::isfinite(v) ? v : 0; } return true; }

// ---------------------------------------------------------------- the table
std::shared_ptr<const levi::Table> find(const std::string &name, bool lean) {
  const std::string f = pathOf(name); struct stat st; if (f.empty() || stat(f.c_str(), &st)) return nullptr; std::shared_ptr<Shelf> s; { std::lock_guard<std::mutex> g(busy); auto &q = shelves[f]; if (!q) q = std::make_shared<Shelf>(); s = q; } std::lock_guard<std::mutex> one(s->making);          // who asks while it is being made waits for it
  if (s->size != st.st_size || s->when.tv_sec != st.st_mtimespec.tv_sec || s->when.tv_nsec != st.st_mtimespec.tv_nsec) { s->of[0].reset(); s->of[1].reset(); s->size = st.st_size; s->when = st.st_mtimespec; }          // another file by now
  if (auto t = s->of[0].lock()) return t; if (lean) if (auto t = s->of[1].lock()) return t; std::vector<float> x; int size = 0; if (!read(f, x, size)) return nullptr; auto t = levi::ofWaves(name, x.data(), (int)(x.size() / (size_t)size), lean, size); s->of[lean] = t; return t; }
std::vector<std::shared_ptr<const levi::Table>> tables(const std::vector<std::pair<std::string, bool>> &all) { std::vector<std::shared_ptr<const levi::Table>> v(all.size()); auto *to = v.data(); const auto *from = all.data(); if (!all.empty()) dispatch_apply(all.size(), DISPATCH_APPLY_AUTO, ^(size_t i) { to[i] = find(from[i].first, from[i].second); }); return v; }
std::vector<int8_t> picture(const std::string &name) {
  const std::string f = pathOf(name); std::vector<float> x, y; int size = 0; if (f.empty() || !read(f, x, size)) return {}; const int n = (int)(x.size() / (size_t)size); y.resize((size_t)size * 16); for (int k = 0; k < 16; k++) { const int p = (int)std::lround(k / 15. * (n - 1)); std::copy_n(x.data() + (size_t)p * (size_t)size, size, y.data() + (size_t)k * (size_t)size); }
  const auto t = levi::ofWaves(name, y.data(), 16, true, size); if (!t) return {}; float v[16][128], top = 1e-6f; for (int k = 0; k < 16; k++) { const levi::Reading r = levi::reading(*t, (float)k / 15, 4); for (int i = 0; i < 128; i++) top = std::max(top, std::fabs(v[k][i] = levi::value(r, i / 128.))); }
  std::vector<int8_t> o; o.reserve(2048); for (auto &w : v) { float pk = top * .25f; for (float q : w) pk = std::max(pk, std::fabs(q)); for (float q : w) o.push_back((int8_t)std::lround(127 * q / pk)); } return o; }          // a quiet place is drawn smaller, but still so that one sees what it is
}  // namespace ch::waves
