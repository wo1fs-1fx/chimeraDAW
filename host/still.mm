// Control, continued: Sample That. The last two minutes held still, to look at and to choose from: a stretch of them is listened to, cut out, and lies on the pads of a sampler. What is seen of it is in web/js/sampling.js.
//
// The music goes on meanwhile and the memory with it, so this is a copy. It is there for as long as the window that asked for it says so every
// now and then: a window that is closed says nothing any more, and a few minutes later the copy is let go of.
#import "control.h"
#import "util.h"

namespace ch {
struct Still { std::string id, of, title; double used = 0; int doc = 0; std::shared_ptr<Sample> s; NSData *pic = nil; };
// Its picture and where its hits are, written the way the library does it (library.mm, waves), so that the page needn't know the difference
static NSData *pictured(const Sample &s, int d) { d = clampv(d, 1, 256); const std::vector<int8_t> p = picture(s, d); uint32_t h[4] = {0x4B414550, (uint32_t)d, (uint32_t)(p.size() / 2), (uint32_t)s.on.size()}; NSMutableData *o = [NSMutableData dataWithBytes:h length:16]; [o appendBytes:s.on.data() length:s.on.size() * 4]; [o appendBytes:p.data() length:p.size()]; return o; }
std::shared_ptr<Still> Control::stillOf(const std::string &id) { std::lock_guard<std::mutex> g(stillM); auto i = stills.find(id); if (i == stills.end()) return nullptr; i->second->used = nowS(); return i->second; }
NSData *Control::stillWave(const std::string &id, int d) { auto k = stillOf(id); return !k ? nil : d >= 256 ? k->pic : pictured(*k->s, d); }          // any thread
void Control::stillTick() { std::lock_guard<std::mutex> g(stillM); for (auto i = stills.begin(); i != stills.end();) if (nowS() - i->second->used > 200) i = stills.erase(i); else ++i; }

bool Control::stillDo(NSDictionary *j, const std::string &w) {
  if (w == "hold") stillTake(j); else if (w == "cut") stillCut(j); else if (w == "hear") stillHear(j); else if (w == "need") stillOf(U(j[@"id"])); else if (w == "let") { std::lock_guard<std::mutex> g(stillM); stills.erase(U(j[@"id"])); } else return false; return true;
}
// h: which track, or -1 for the mix. tag: whatever the window calls it, so that it knows its answer among the others
void Control::stillTake(NSDictionary *j) {
  const std::string tag = U(j[@"tag"]); const int h = I(j[@"h"], -1); auto x = std::make_shared<Still>(); x->title = P.title; x->doc = P.doc; Head *q = nullptr; if (h >= 0) { auto i = P.heads.find(h); if (i == P.heads.end() || h >= USERHEADS || i->second.type == T_NERVE) { tell(@{@"t": @"still", @"tag": N(tag), @"id": @"", @"why": @"which"}); return; } x->of = i->second.name; q = at(h); } const int id = q ? memory.of(q) : 0, ahead = q ? q->tap.ahead.load() : 0;
  if (h >= 0 && !id) { tell(@{@"t": @"still", @"tag": N(tag), @"id": @"", @"why": @"none", @"of": N(x->of)}); return; } x->id = "57111" + std::to_string(++stillN);          /* the pictures of sounds are asked for by names of digits only (server.mm). A sample's own has sixteen */
  const double now = ears.songAt(hostS()); std::vector<Went> v; ears.went(v, memory.first(0) - 2 * (int64_t)e->sr); auto live = alive; if (!keepQ) keepQ = dispatch_queue_create("chimera.keep", dispatch_queue_attr_make_with_qos_class(DISPATCH_QUEUE_SERIAL, QOS_CLASS_USER_INITIATED, 0));
  dispatch_async(keepQ, ^{ @autoreleasepool {
    auto s = std::make_shared<Sample>(); std::vector<Tick> t; const bool ok = memory.hold(id, v, now, ahead, *s, t); if (ok) { s->on = findHits(*s).at; x->pic = pictured(*s, 256); } x->s = s; NSMutableArray *a = [NSMutableArray arrayWithCapacity:t.size() * 3]; for (auto &k : t) { [a addObject:@(k.f / s->sr)]; [a addObject:@(k.n)]; [a addObject:@(k.uid)]; }
    dispatch_async(dispatch_get_main_queue(), ^{ if (!*live) return; if (!ok) { tell(@{@"t": @"still", @"tag": N(tag), @"id": @"", @"why": @"none", @"of": N(x->of)}); return; } x->used = nowS(); { std::lock_guard<std::mutex> g(stillM); while (stills.size() >= 4) stills.erase(std::min_element(stills.begin(), stills.end(), [](auto &a, auto &b) { return a.second->used < b.second->used; })); stills[x->id] = x; }          /* two minutes of it are 46 MB: never more than four at a time */ tell(@{@"t": @"still", @"tag": N(tag), @"id": N(x->id), @"h": @(h), @"of": N(x->of), @"sec": @((double)x->s->n() / x->s->sr), @"beats": a}); });
  } });
}
// a, b: from where to where, in seconds of the copy. beats, bpm: what that is in the song. A stretch of whole beats goes round; anything else is a sound by itself, and ends without a click
void Control::stillCut(NSDictionary *j) {
  const std::string tag = U(j[@"tag"]); auto x = stillOf(U(j[@"id"])); auto no = [&](const char *why) { tell(@{@"t": @"keptThat", @"tag": N(tag), @"ok": @NO, @"why": N(why), @"of": N(x ? x->of : "")}); }; if (!x) return no("gone"); const double sr = x->s->sr, len = (double)x->s->n(); const int64_t a = (int64_t)std::floor(clampv(D(j[@"a"]) * sr, 0., len) + 1e-3), n = std::min((int64_t)std::llround(D(j[@"b"]) * sr - D(j[@"a"]) * sr), (int64_t)len - a); if (n < 32) return no("none");
  const std::string dir = lib.root + "/Kept"; [NSFileManager.defaultManager createDirectoryAtPath:N(dir) withIntermediateDirectories:YES attributes:nil error:nil]; if (ears.free(dir) < (double)n * 6 + 50e6) return no("full"); Span s; s.bpm = clampv(D(j[@"bpm"], P.bpm), 20., 999.); s.beats = std::max(0., D(j[@"beats"])); const bool round = s.beats > 1.9 && std::fabs(s.beats - std::round(s.beats)) < .01, bars = round && std::fabs(s.beats / 4 - std::round(s.beats / 4)) < .003; if (round) s.beats = std::round(s.beats); const int whole = (int)std::lround(bars ? s.beats / 4 : s.beats);
  char len2[32]; std::snprintf(len2, sizeof len2, ", %.2f s", (double)n / sr); const std::string tail = !round ? len2 : ", " + std::to_string(whole) + (bars ? whole == 1 ? " bar, " : " bars, " : " beats, ") + few(s.bpm) + " bpm", room = " 999" + tail, full = fitted(x->of.empty() ? x->title : x->of, room), who = full.substr(0, full.size() - room.size()); if (!round) s.beats = 0; auto live = alive;
  dispatch_async(keepQ, ^{ @autoreleasepool {
    const int DD = (int)std::lround(Memory::SEAM * sr); const Sample &z = *x->s; std::vector<float> l(z.l.begin() + a, z.l.begin() + a + n), r(z.r.begin() + a, z.r.begin() + a + n); std::string path, why; float top = 0; for (auto *b : {&l, &r}) for (float q : *b) top = std::max(top, std::fabs(q));
    if (round && a >= DD) Memory::seam(l.data(), r.data(), n, z.l.data() + a - DD, z.r.data() + a - DD, DD); else for (int64_t i = 0, m = std::min<int64_t>(144, n / 4); i < m; i++) { const float k = (float)i / (float)m; l[(size_t)(n - 1 - i)] *= k; r[(size_t)(n - 1 - i)] *= k; }
    float down = 1; if (top > .9999f) { down = .9999f / top; for (auto *b : {&l, &r}) for (float &q : *b) q *= down; } if (top < 1e-4f) why = "silent"; else if (!keepWrite(dir, who, tail, l.data(), r.data(), n, sr, s, path)) why = "full";
    dispatch_async(dispatch_get_main_queue(), ^{ if (!*live) return; if (!why.empty()) { tell(@{@"t": @"keptThat", @"tag": N(tag), @"ok": @NO, @"why": N(why), @"of": N(x->of)}); return; } const std::string in = Library::plain(path.substr(lib.root.size() + 1)), last = path.substr(path.rfind('/') + 1); { std::lock_guard<std::mutex> g(sungM); sungAt[in] = s.bpm; } lib.scan(); tell(@{@"t": @"keptThat", @"tag": N(tag), @"ok": @YES, @"name": N(last.substr(0, last.size() - 4)), @"path": N(path), @"f": N(Library::idOf(in)), @"bpm": @(s.bpm), @"sec": @((double)n / sr), @"up": @(-20 * std::log10(down))}); });
  } });
}
// The stretch goes round until something else is asked for, in time with the song and as loud as any other sample that is tried out. Of a copy (id) or of a sound in the library (f)
void Control::stillHear(NSDictionary *j) {
  hearing = Hearing(); std::shared_ptr<Sample> s; if (auto x = stillOf(U(j[@"id"]))) s = x->s; else if (Snd q; lib.find(U(j[@"f"]), q)) s = lib.get(q.file); Cmd c = cmd(C_HEAR, 0, I(j[@"dim"]), 0, 0, clampv(I(j[@"q"], Q_BEAT), (int)Q_BEAT, (int)Q_BAR)); c.p = nullptr; tell(@{@"t": @"hearing", @"id": @""});
  const double a = clampv(D(j[@"a"]), 0., 36000.), b = std::min(D(j[@"b"]), 36000.); if (s && b - a > .002) {
    const int64_t f0 = std::min<int64_t>((int64_t)(a * s->sr), s->n()), f1 = std::min<int64_t>((int64_t)(b * s->sr), s->n()); double sum = 0; for (int64_t i = f0; i < f1; i += 4) sum += (double)s->l[(size_t)i] * s->l[(size_t)i] + (double)s->r[(size_t)i] * s->r[(size_t)i]; const double db = 10 * std::log10(sum / std::max<double>(1, (double)(f1 - f0) / 4) + 1e-9) - .7;
    const double bpm = D(j[@"bpm"]), len = b - a; auto *n = new ClipSet; Clip k; k.id = 1; k.s = s.get(); k.gain = db2lin(clampv((float)(-15 - db), -16.f, 12.f)); k.semis = (float)clampv(D(j[@"p"]), -36., 36.); k.dir = I(j[@"rv"]) ? -1 : 1; k.off = I(j[@"rv"]) ? 1 - b * s->sr : a * s->sr; k.end = 1e7; if (bpm > 0 && I(j[@"sy"]) != SY_OFF) { k.sync = (uint8_t)clampv(I(j[@"sy"]), 0, (int)SY_OFF); k.spb = s->sr * 60 / bpm; k.loop = std::max(1. / 64, len * bpm / 60); } else { k.sync = SY_OFF; k.loop = std::max(1. / 64, len * P.bpm / 60 / std::exp2((double)k.semis / 12)); } n->c.push_back(k); n->hold.push_back(s); c.p = n;
  } send(c);
}
}  // namespace ch
