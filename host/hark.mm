// Hearing the mix another way for a while (engine/hark.h): on one speaker, quieter, only its bass, only its sides, on a phone. And a finished song of your own to hold it against, made as loud as yours, that
// runs along with it, so that one key goes from the one to the other. What is known of such a song, and where its file lies, is written down on this Mac (references.json). The file stays where it is: it is
// never copied, and never in a bounce, a film or a recording. Nothing of all this belongs to the song that is open, and the app always starts without any of it.
#import "control.h"
#import "util.h"
#include "../engine/grid.h"
#include <sys/stat.h>

namespace ch {
static constexpr int KNOWN = 2; static constexpr size_t REFS = 12;          // KNOWN: what is found out about a song. One that was heard by an earlier version of the app is heard again
static std::string nameOf(const std::string &path) { std::string n = path.substr(path.rfind('/') + 1); if (const size_t p = n.rfind('.'); p != std::string::npos && p) n = n.substr(0, p); return cut(n.empty() ? "A song" : n, 80); }
static NSNumber *tidy(double v, double k = 100) { return @(std::isfinite(v) ? std::round(v * k) / k : 0); }

// How loud it is, how fast, where its bars and its parts are, and what it looks like
static void listensTo(const Sample &s, RefM &r) {
  Loud l(s.sr); l.add(s.l.data(), s.r.data(), s.n()); r.sec = s.n() / s.sr; r.lufs = l.lufs(); r.most = l.most30; r.top = l.top(); r.range = l.range(); r.bpm = r.first = 0; r.knots.clear(); r.parts.clear();
  bool said = false; const double t = tempoInName(r.name, &said); Grid g = gridOf(s, t, said ? 1 : 0); if (g.bpm > 0) { if (!g.steady) { follow(g, nullptr, s); straighten(g); } r.bpm = g.bpm; r.first = startOf({&s}, g); r.knots = g.ruler(r.first).knots; for (auto &p : partsOf(barsOf({&s}, g.bpm, r.first))) r.parts.push_back({p.bars, (int)p.kind}); }
  { Balance b(s.sr); for (int i = 0; i < s.n(); i += 8192) b.add(s.l.data() + i, s.r.data() + i, std::min(8192, s.n() - i)); const auto q = b.sum(); r.mid.assign(q.mid, q.mid + Balance::THIRDS); r.side.assign(q.side, q.side + Balance::THIRDS); r.deep = q.deep; r.wide = q.wide; r.harsh = q.harsh; }          // what the report on the mix holds yours against (finish.h)
  constexpr int W = 160; std::vector<double> v(W); double top = 1e-9; for (int i = 0; i < W; i++) { const long a = (long)s.n() * i / W, b = std::max(a + 1, (long)s.n() * (i + 1) / W); double e = 0; for (long k = a; k < b; k += 3) e += s.l[(size_t)k] * s.l[(size_t)k] + s.r[(size_t)k] * s.r[(size_t)k]; v[(size_t)i] = std::sqrt(e / (double)((b - a + 2) / 3)); top = std::max(top, v[(size_t)i]); }
  r.pic.clear(); for (double x : v) r.pic.push_back((int)std::lround(99 * std::pow(x / top, .8))); r.v = KNOWN;
}
static Ruler rulerOf(const RefM &r, double ours) { Ruler q; q.bpm = r.bpm > 0 ? r.bpm : ours; q.first = r.bpm > 0 ? r.first : 0; q.knots = r.knots; return q; }          // one whose beat I can't tell runs along second by second, as if it had ours

// ================================================================ what is written down
void Control::harkOpen() {
  NSData *d = [NSData dataWithContentsOfFile:N(support + "/references.json")]; NSDictionary *f = O(d ? [NSJSONSerialization JSONObjectWithData:d options:0 error:nil] : nil); hark.alike = I(f[@"alike"], 1);
  for (id x in A(f[@"list"])) { NSDictionary *o = O(x); RefM r; r.path = U(o[@"path"]); r.name = cut(U(o[@"n"]), 80); if (r.path.empty() || r.path[0] != '/' || hark.list.size() >= REFS) continue; if (r.name.empty()) r.name = nameOf(r.path); r.v = I(o[@"v"]); r.sec = clampv(D(o[@"sec"]), 0., 1200.); r.lufs = D(o[@"lufs"]); r.most = D(o[@"most"]); r.top = D(o[@"top"]); r.range = D(o[@"range"]); r.bpm = D(o[@"bpm"]); r.first = D(o[@"first"]); if (r.bpm < 20 || r.bpm > 400) r.bpm = 0;
    for (id k in A(o[@"knots"])) if (NSArray *q = A(k); q.count == 2) r.knots.push_back({D(q[0]), D(q[1])}); for (id k in A(o[@"parts"])) if (NSArray *q = A(k); q.count == 2) r.parts.push_back({clampv(I(q[0]), 1, 400), I(q[1])}); for (id k in A(o[@"pic"])) if (r.pic.size() < 400) r.pic.push_back(clampv(I(k), 0, 99)); for (id k in A(o[@"mid"])) if (r.mid.size() < Balance::THIRDS) r.mid.push_back((float)D(k, -80)); for (id k in A(o[@"side"])) if (r.side.size() < Balance::THIRDS) r.side.push_back((float)D(k, -80)); r.deep = D(o[@"deep"], -80); r.wide = D(o[@"wide"], -80); r.harsh = D(o[@"harsh"]); if (r.mid.size() != r.side.size()) r.mid.clear(); if (std::fabs(r.first) > 1200) r.v = 0; for (size_t i = 1; i < r.knots.size(); i++) if (!(r.knots[i].first > r.knots[i - 1].first && r.knots[i].second > r.knots[i - 1].second)) r.v = 0;          /* that is no beat: it is listened to once more */ hark.list.push_back(std::move(r)); }
  hark.at = hark.list.empty() ? -1 : clampv(I(f[@"at"]), 0, (int)hark.list.size() - 1);
}
void Control::harkSave() const {
  NSMutableArray *a = [NSMutableArray new]; for (auto &r : hark.list) { NSMutableArray *k = [NSMutableArray new], *p = [NSMutableArray new], *w = [NSMutableArray new], *mi = [NSMutableArray new], *si = [NSMutableArray new]; for (float x : r.mid) [mi addObject:tidy(x, 10)]; for (float x : r.side) [si addObject:tidy(x, 10)]; for (auto &[x, y] : r.knots) [k addObject:@[@(x), @(y)]]; for (auto &[x, y] : r.parts) [p addObject:@[@(x), @(y)]]; for (int x : r.pic) [w addObject:@(x)];
    [a addObject:@{@"path": N(r.path), @"n": N(r.name), @"v": @(r.v), @"sec": tidy(r.sec, 1000), @"lufs": tidy(r.lufs), @"most": tidy(r.most), @"top": tidy(r.top), @"range": tidy(r.range), @"bpm": tidy(r.bpm, 1e6), @"first": tidy(r.first, 1e6), @"knots": k, @"parts": p, @"pic": w, @"mid": mi, @"side": si, @"deep": tidy(r.deep), @"wide": tidy(r.wide), @"harsh": tidy(r.harsh)}]; }
  [[NSJSONSerialization dataWithJSONObject:@{@"list": a, @"at": @(hark.at), @"alike": @(hark.alike)} options:0 error:nil] writeToFile:N(support + "/references.json") atomically:YES];
}
// For the windows: names, and never where a file lies
NSDictionary *Control::harkJson(bool say) const {
  NSMutableArray *a = [NSMutableArray new]; for (auto &r : hark.list) [a addObject:N(r.name)]; NSMutableDictionary *d = [@{@"only": @(hark.only), @"mono": @(hark.mono), @"dim": @(hark.dim), @"on": @(hark.on), @"busy": @(hark.busy), @"alike": @(hark.alike), @"list": a, @"at": @(hark.at)} mutableCopy]; if (say) d[@"t"] = @"hark";
  if (hark.at >= 0) if (const RefM &r = hark.list[(size_t)hark.at]; r.v) { NSMutableArray *p = [NSMutableArray new], *w = [NSMutableArray new]; for (auto &[x, y] : r.parts) [p addObject:@[@(x), @(y)]]; for (int x : r.pic) [w addObject:@(x)]; d[@"r"] = @{@"sec": tidy(r.sec), @"lufs": tidy(r.lufs), @"most": tidy(r.most), @"top": tidy(r.top), @"range": tidy(r.range), @"bpm": tidy(r.bpm), @"first": tidy(r.first, 1000), @"bent": @(!r.knots.empty()), @"parts": p, @"pic": w}; }
  return d;
}
void Control::harkTell() { tell(harkJson(true)); }

// ================================================================ the other song
double Control::harkBeat() const { const Spot s = e->spot(); double b = s.into; for (int i = 0; i < s.cur && i < (int)P.sec.size(); i++) b += std::max<int>(1, P.sec[(size_t)i].bars) * 4.; return b; }          // where on the line of our song it is
// Where it runs beside ours: its first drop comes where our first drop does, if both of them have one. Otherwise they begin together
void Control::referLay() {
  hark.shift = 0; if (hark.at < 0 || !hark.s) return; double ours = 0, theirs = -hark.bar0; bool a = false, b = false; for (auto &s : P.sec) { if ((a = s.kind == K_DROP)) break; ours += std::max<int>(1, s.bars) * 4.; } for (auto &[bars, kind] : hark.list[(size_t)hark.at].parts) { if ((b = kind == K_DROP)) break; theirs += bars * 4.; }
  if (a && b) hark.shift = theirs - ours; Cmd c = cmd(C_HARK, HD_SHIFT); c.x = hark.shift; send(c);
}
void Control::referOut() { hark.gen++; hark.busy = hark.want = false; hark.beats.clear(); if (hark.s) { hark.s.reset(); Cmd c = cmd(C_HARK, HD_FILE); c.p = nullptr; send(c); } hark.on = false; }
void Control::referTo(bool on) { hark.on = on && hark.s; send(cmd(C_HARK, HD_REFER, hark.on)); }
bool Control::referThere(int i) { const RefM &r = hark.list[(size_t)i]; struct stat st; if (!stat(r.path.c_str(), &st)) return true; toast("“" + r.name + "” isn't where it was. Choose it again", true); return false; }
// Reads it, on a thread of its own. go: it is to be heard as soon as it is there
void Control::referLoad(bool go) {
  if (hark.at < 0) return; hark.want = go; if (hark.s) { referTo(go); harkTell(); return; } if (hark.busy) { harkTell(); return; } auto r = std::make_shared<RefM>(hark.list[(size_t)hark.at]); if (!referThere(hark.at)) { hark.want = false; harkTell(); return; }
  hark.busy = true; const int gen = ++hark.gen; const double sr = e->sr; auto ok = alive; harkTell();
  dispatch_async(dispatch_get_global_queue(QOS_CLASS_USER_INITIATED, 0), ^{ @autoreleasepool { std::string err; auto s = Library::decode(r->path, sr, &err); if (s && s->n() >= sr * 8 && r->v != KNOWN) listensTo(*s, *r); dispatch_async(dispatch_get_main_queue(), ^{
    if (!*ok || gen != hark.gen || hark.at < 0) return; hark.busy = false; const bool go2 = hark.want; hark.want = false; if (!s || s->n() < sr * 8) { toast(s ? "“" + r->name + "” is too short to hold a song against. Choose a whole one" : "“" + r->name + "” " + (err.empty() ? "couldn't be read" : err), true); if (!r->v) { hark.list.erase(hark.list.begin() + hark.at); hark.at = hark.list.empty() ? -1 : 0; harkSave(); } harkTell(); return; }
    hark.list[(size_t)hark.at] = *r; harkSave(); hark.s = s; const Ruler q = rulerOf(*r, P.bpm); int b = 0; while (q.at(b) < -.0005 && b < 40000) b += 4; hark.bar0 = b; hark.beats.clear(); for (const double end = s->n() / sr + .02;; b++) { const double t = q.at(b); if (t > end || hark.beats.size() > 40000) break; hark.beats.push_back(std::max(0., t) * sr); } while (hark.beats.size() > 1 && (hark.beats.size() - 1) % 4) hark.beats.pop_back();          /* whole bars, so that it can begin again behind the last one */
    auto *x = new Refer; x->s = s; x->at = hark.beats; Cmd c = cmd(C_HARK, HD_FILE); c.p = (Thing *)x; send(c); hark.doc = P.doc; referLay(); hark.gain = 1e9; harkGain(); if (go2) referTo(true); harkTell(); }); } });
}
// As loud as ours: the loudest three seconds there have been in ours, against the loudest three seconds of the other one. It is made quieter as much as needs be, and louder only as far as it stays under full scale
void Control::harkGain() {
  if (hark.at < 0 || !hark.s) return; const RefM &r = hark.list[(size_t)hark.at]; double g = 0; if (hark.alike) { if (meter.ear.seconds() < 3 || meter.ear.most30 < -50) { if (hark.gain < 1e8) return; g = std::min(0., -14 - r.most); } else g = meter.ear.most30 - r.most; g = std::min(clampv(g, -40., 18.), std::max(0., -r.top)); } if (std::fabs(g - hark.gain) < .05) return; hark.gain = g; send(cmd(C_HARK, HD_GAIN, 0, 0, db2lin((float)g)));
}
void Control::harkTick() {
  if (hearing.file != hark.heard) { hark.heard = hearing.file; if (hark.on && !hark.heard.empty()) { referTo(false); harkTell(); } }          // a sound you try out is played in the mix, so the mix is what you want to hear
  if (hark.doc != P.doc) { hark.doc = P.doc; if (hark.on) { referTo(false); harkTell(); } referLay(); } if (hark.s && nowS() - hark.gainAt > .4) { hark.gainAt = nowS(); harkGain(); }
}
void Control::harkFrame(std::vector<uint8_t> &b) {
  double at = e->hark.place.load(std::memory_order_relaxed); if (at < 0 && hark.beats.size() > 1) { const double all = (double)hark.beats.size() - 1; double q = harkBeat() + hark.shift; q -= std::floor(q / all) * all; const size_t i = (size_t)clampv((int)q, 0, (int)all - 1); at = (hark.beats[i] + (q - (double)i) * (hark.beats[i + 1] - hark.beats[i])) / e->sr; } Block(b, "HARK") << (float)at << (float)(hark.gain < 1e8 ? hark.gain : 0);          // where in the other song we are, or would be
}

// ================================================================ what the page asks for
// c: hark. only: 0 everything, 1 the bass, 2 the sides, 3 a phone; mono, dim; on: the other song instead of ours; off: back to the mix as it is
// c: refer. do: pick (a file), landed (one that was dropped on the window), use (i: one from before), away (i: it is taken off the list; its file is left alone), at (u: this place of it now), drop (its drop on our drop), alike (v: as loud as ours)
bool Control::harkDo(NSDictionary *j, const std::string &c) {
  if (c == "hark") {
    if (I(j[@"off"])) { hark.only = 0; hark.mono = hark.dim = false; hark.want = false; send(cmd(C_HARK, HD_ONLY, 0)); send(cmd(C_HARK, HD_MONO, 0)); send(cmd(C_HARK, HD_DIM, 0)); referTo(false); }
    if (id x = j[@"only"]) send(cmd(C_HARK, HD_ONLY, hark.only = clampv(I(x), 0, NHARK - 1))); if (id x = j[@"mono"]) send(cmd(C_HARK, HD_MONO, hark.mono = I(x))); if (id x = j[@"dim"]) send(cmd(C_HARK, HD_DIM, hark.dim = I(x))); if (id x = j[@"on"]) { if (I(x)) { referLoad(true); return true; } hark.want = false; referTo(false); }
    harkTell(); return true;
  }
  if (c != "refer") return false; const std::string w = U(j[@"do"]); const int i = I(j[@"i"], hark.at);
  auto take = [this](const std::string &p) { if (p.empty()) return; if (!Library::audio(p.substr(p.rfind('/') + 1))) { toast("That isn't a kind of sound file I can read. Choose a WAV, an AIFF, an MP3, an M4A or a FLAC", true); return; } referOut(); int at = -1; for (size_t k = 0; k < hark.list.size(); k++) if (hark.list[k].path == p) at = (int)k; if (at < 0) { if (hark.list.size() >= REFS) hark.list.pop_back(); RefM r; r.path = p; r.name = nameOf(p); hark.list.insert(hark.list.begin(), std::move(r)); at = 0; } else hark.list[(size_t)at].v = 0; hark.at = at; referLoad(true); };          // chosen anew, it may be another file by the same name: it is heard again
  if (w == "pick") { if (askFiles) { askSay = "Choose a finished song to hold yours against. It stays where it is, on this Mac, and is never in a bounce"; auto ok = alive; askFiles([take, ok](std::vector<std::string> v) { if (*ok && !v.empty()) take(v[0]); }); } }
  else if (w == "landed") { std::vector<std::string> v; if (nowS() - landedAt < 60) v = landed; landed.clear(); if (v.empty()) toast("That can't be read from here. Use the button instead", true); else take(v[0]); }
  else if (w == "use" && i >= 0 && i < (int)hark.list.size()) { const bool go = hark.on; if (i != hark.at) { if (!referThere(i)) return true; referOut(); hark.at = i; harkSave(); } referLoad(go); }
  else if (w == "away" && i >= 0 && i < (int)hark.list.size()) { const bool now = i == hark.at; if (now) referOut(); hark.list.erase(hark.list.begin() + i); if (now) hark.at = hark.list.empty() ? -1 : 0; else if (i < hark.at) hark.at--; harkSave(); harkTell(); }
  else if (w == "at" && hark.s && hark.beats.size() > 1) { const double f = clampv(D(j[@"u"]), 0., 1.) * hark.s->n(); size_t k = 0; while (k + 2 < hark.beats.size() && hark.beats[k + 1] <= f) k++; hark.shift = std::floor(k / 4.) * 4 - std::floor(harkBeat() / 4 + 1e-6) * 4; Cmd q = cmd(C_HARK, HD_SHIFT); q.x = hark.shift; send(q); }          // the bar you point at is the one that is on now, and it goes on from there
  else if (w == "drop") referLay(); else if (w == "alike") { hark.alike = I(j[@"v"]); hark.gain = 1e9; harkGain(); harkSave(); harkTell(); } return true;
}
}  // namespace ch
