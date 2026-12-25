// The mixing desk behind the strips: how loud the song is, and a bounce that is to be so and so loud. The measuring itself is in engine/loud.h.
#import "control.h"
#import "bounce.h"
#import "util.h"
#include <sys/stat.h>

namespace ch {
static NSNumber *two(double v) { return @(std::round(std::isfinite(v) ? v * 100 : -14000) / 100); }

// ================================================================ how loud the song is
// Everything that comes out of the desk while the song plays is measured here, on the main thread, from the same tap the picture of the sound is made of. It starts over by itself with every other song
void Control::mixTick() {
  const uint64_t w = e->master.w.load(std::memory_order_acquire); if (meter.ear.sr != e->sr) { meter.ear = Loud(e->sr); meter.at = w; } if (meter.doc != P.doc) { meter.doc = P.doc; meter.ear.clear(); meter.at = w; }
  if (e->view.still.load(std::memory_order_relaxed) || w < meter.at || w - meter.at > Tap::N / 2) { meter.at = w; return; }          // it stands still, or nobody has looked for more than half a second
  const float *d = e->master.d.data(); float l[1024], r[1024]; while (meter.at < w) { const int n = (int)std::min<uint64_t>(1024, w - meter.at); for (int i = 0; i < n; i++) { const size_t k = (size_t)((meter.at + (uint64_t)i) & (Tap::N - 1)) * 2; l[i] = d[k]; r[i] = d[k + 1]; } meter.ear.add(l, r, n); meter.at += (uint64_t)n; }
}
void Control::mixFrame(std::vector<uint8_t> &b) {
  const Loud &q = meter.ear; if (const int64_t ten = q.n / 10; ten != meter.said || q.n < 10) { meter.said = ten; meter.whole = (float)q.lufs(); meter.range = (float)q.range(); }          // ten times a second is as often as it changes
  Block(b, "LOUD") << meter.whole << (float)q.top() << meter.range << (float)q.seconds() << (float)q.most30; Block(b, "COST") << (float)(e->view.block.load(std::memory_order_relaxed) / e->sr) << (float)(iceHeld() / 1e6);          // COST: how long one buffer lasts, in seconds: what a track costs (Head::cost) is a share of that. And how many megabytes of memory the frozen sounds take
}
bool Control::mixDo(std::shared_ptr<Client>, NSDictionary *j, const std::string &c, int, HeadM *) {
  if (c == "loud") { meter.ear.clear(); meter.at = e->master.w.load(std::memory_order_acquire); meter.said = -1; return true; }
  return false;
}

// ================================================================ how loud a bounce is to be
// The mix lies there as it came, in full. It is read as often as it takes to find out how to bring it to its loudness, and written once
void Bounce::loudly(Out &o) {
  const std::string half = o.path + ".part", next = o.path + ".loud"; const long all = o.got; FILE *was = o.f, *in = nullptr, *to = nullptr; const uint8_t z[44] = {0}; std::vector<float> x(8192 * 2); bool read = true;
  if (fflush(was) || !(in = fopen(half.c_str(), "rb")) || !(to = fopen(next.c_str(), "wb")) || fwrite(z, 1, sizeof z, to) != sizeof z) { if (in) fclose(in); if (to) fclose(to); unlink(next.c_str()); err = "The disk is full"; ok = false; return; }
  auto take = [&](long at, int n, float *l, float *r) { read &= !fseek(in, 44 + at * 8, SEEK_SET) && fread(x.data(), 8, (size_t)n, in) == (size_t)n; for (int i = 0; i < n; i++) { l[i] = x[(size_t)i * 2]; r[i] = x[(size_t)i * 2 + 1]; } };
  o.raw = false; o.got = o.over = 0; o.f = to; auto put_ = [&](const float *l, const float *r, int n) { put(o, l, r, n); }; aimed = aim(*o.ear, all, aimAt, -1, loop, take, put_, stop, [&](double x) { done = (float)(.8 + .2 * x); });
  if (!o.got) { std::vector<float> l(8192), r(8192); for (long at = 0; at < all && !stop; at += 8192) { const int n = (int)std::min<long>(8192, all - at); take(at, n, l.data(), r.data()); put(o, l.data(), r.data(), n); } }          // there is nothing in it that could be louder
  fclose(in); fclose(was); if (stop) ok = false; else if (!read || fflush(to) || rename(next.c_str(), half.c_str())) { ok = false; if (err.empty()) err = "The disk is full"; } if (!ok) unlink(next.c_str());
}
// What there is to say about every file: how loud it is, how high it goes between its samples, and how far its quiet and its loud parts lie apart
NSArray *Bounce::says(const std::vector<Out> &files) const {
  NSMutableArray *a = [NSMutableArray array]; for (auto &o : files) if (o.ear) { const std::string n = o.path.substr(o.path.rfind('/') + 1); const bool a1 = aimAt && aimed.rounds && o.slot < 0; [a addObject:@{@"n": N(n.substr(0, n.rfind('.'))), @"lufs": two(a1 ? aimed.is : o.ear->lufs()), @"peak": two(a1 ? aimed.top : o.ear->top()), @"range": two(a1 ? aimed.range : o.ear->range()), @"sec": two(o.got / e->sr)}]; } return a;
}
NSDictionary *Bounce::did() const { return @{@"want": two(aimed.want), @"was": two(aimed.was), @"is": two(aimed.is), @"topWas": two(aimed.topWas), @"top": two(aimed.top), @"gain": two(aimed.gain), @"most": two(aimed.most), @"grit": two(aimed.grit), @"met": @(aimed.met)}; }
// The regions are written in pieces, their beginning last, so they are listened to when they are whole
void Bounce::hearAgain(Out &o) const {
  FILE *f = fopen(o.path.c_str(), "rb"); if (!f) return; const int by = bits / 8 * 2; std::vector<uint8_t> x((size_t)(8192 * by)); std::vector<float> l(8192), r(8192); fseek(f, 44, SEEK_SET); o.ear->clear();
  for (long at = 0; at < o.got;) { const int n = (int)fread(x.data(), (size_t)by, (size_t)std::min<long>(8192, o.got - at), f); if (n <= 0) break; for (int i = 0; i < n; i++) for (int c = 0; c < 2; c++) { const uint8_t *q = &x[(size_t)(i * by + c * by / 2)]; float v = 0; if (bits == 32) std::memcpy(&v, q, 4); else if (bits == 24) v = (float)((int32_t)((uint32_t)q[0] << 8 | (uint32_t)q[1] << 16 | (uint32_t)q[2] << 24) >> 8) / 8388607.f; else v = (float)(int16_t)(q[0] | q[1] << 8) / 32766.f; (c ? r : l)[(size_t)i] = v; } o.ear->add(l.data(), r.data(), n); at += n; } fclose(f);
}
}  // namespace ch
