#import "control.h"
#import "bounce.h"
#import "util.h"
#include <sys/stat.h>

namespace ch {
// ================================================================ files
static void p2(std::vector<uint8_t> &o, uint32_t v) { o.push_back((uint8_t)v); o.push_back((uint8_t)(v >> 8)); }
static void p4(std::vector<uint8_t> &o, uint32_t v) { p2(o, v & 0xFFFF); p2(o, v >> 16); }
static void pf(std::vector<uint8_t> &o, float v) { uint32_t u; std::memcpy(&u, &v, 4); p4(o, u); }
static void id4(std::vector<uint8_t> &o, const char *s) { o.insert(o.end(), s, s + 4); }
constexpr int WAVHEAD = 44;
bool Bounce::head(FILE *f, int bits, long frames, double sr, bool loop, double beats, double bpm, int root) {
  const uint32_t by = (uint32_t)bits / 8 * 2, n = (uint32_t)std::min<long>(frames * (long)by, 0xFFFFFF00L); std::vector<uint8_t> z;
  if (n & 1) z.push_back(0);
  if (loop) {                                // where it goes round, for samplers; its tempo and beats, for the DAWs that read ACID loops
    id4(z, "smpl"); p4(z, 60); p4(z, 0); p4(z, 0); p4(z, (uint32_t)std::lround(1e9 / sr)); p4(z, root >= 0 ? 60 + (uint32_t)root : 60); p4(z, 0); p4(z, 0); p4(z, 0); p4(z, 1); p4(z, 0);
    p4(z, 0); p4(z, 0); p4(z, 0); p4(z, (uint32_t)std::max(0L, frames - 1)); p4(z, 0); p4(z, 0);
    if (std::lround(beats) > 0 && std::fabs(beats - std::round(beats)) < 1e-3) { id4(z, "acid"); p4(z, 24); p4(z, 4 | (root >= 0 ? 2 : 0)); p2(z, root >= 0 ? 60 + (uint32_t)root : 60); p2(z, 0x8000); pf(z, 0); p4(z, (uint32_t)std::lround(beats)); p2(z, 4); p2(z, 4); pf(z, (float)bpm); }       // it has room for whole beats only
  }
  if (fseek(f, WAVHEAD + (long)n, SEEK_SET) || (!z.empty() && fwrite(z.data(), 1, z.size(), f) != z.size())) return false;
  std::vector<uint8_t> h; id4(h, "RIFF"); p4(h, (uint32_t)(36 + n + z.size())); id4(h, "WAVE"); id4(h, "fmt "); p4(h, 16); p2(h, bits == 32 ? 3 : 1); p2(h, 2); p4(h, (uint32_t)sr); p4(h, (uint32_t)sr * by); p2(h, by); p2(h, (uint32_t)bits); id4(h, "data"); p4(h, n);
  return !fseek(f, 0, SEEK_SET) && fwrite(h.data(), 1, h.size(), f) == h.size();
}
bool Bounce::openAll() {
  for (auto &o : out) { o.f = fopen(o.path.c_str(), "wb"); uint8_t z[WAVHEAD] = {0}; if (!o.f || fwrite(z, 1, WAVHEAD, o.f) != WAVHEAD) { err = "Couldn't write to " + o.path.substr(0, o.path.rfind('/')); return false; } } return true;
}
void Bounce::write(Out &o, const float *l, const float *r, int n) {
  for (int i = 0; i < n; i++) { const float v = std::max(std::fabs(l[i]), std::fabs(r[i])); o.peak = std::max(o.peak, v); if (v > 3e-5f) o.quiet = 0; else o.quiet++; }
  put(o, l, r, n);
}
void Bounce::put(Out &o, const float *l, const float *r, int n) {
  o.got += n; for (int i = 0; i < n; i++) o.over += std::max(std::fabs(l[i]), std::fabs(r[i])) > 1;
  bytes.clear(); auto roll = [&] { dice = dice * 196314165u + 907633515u; return (float)(int32_t)dice / 2147483648.f; };
  for (int i = 0; i < n; i++) for (float v : {l[i], r[i]}) {
    if (bits == 32) { uint32_t u; std::memcpy(&u, &v, 4); p4(bytes, u); } else if (bits == 24) { const int32_t q = (int32_t)std::lrint(clampv(v, -1.f, 1.f) * 8388607.f); bytes.push_back((uint8_t)q); bytes.push_back((uint8_t)(q >> 8)); bytes.push_back((uint8_t)(q >> 16)); }
    else { const float d = v == 0 ? 0 : (roll() + roll()) * .5f; p2(bytes, (uint32_t)(uint16_t)(int16_t)clampv((int)std::lrint(clampv(v, -1.f, 1.f) * 32766.f + d), -32767, 32767)); }          // sixteen bits: a little noise, so quiet tails fade instead of crackling
  }
  if (fwrite(bytes.data(), 1, bytes.size(), o.f) != bytes.size()) { err = "The disk is full"; stop = true; }
}
void Bounce::closeAll() {
  for (auto &o : out) if (o.f) { const double beats = o.got / (e->sr * 60 / p.bpm); if (ok && !head(o.f, bits, o.got, e->sr, loop, beats, p.bpm, -1)) { ok = false; if (err.empty()) err = "The disk is full"; } fclose(o.f); o.f = nullptr; }
  if (!ok) for (auto &o : out) unlink(o.path.c_str());
}
void Bounce::tidy() { for (auto &d : made) rmdir(d.c_str()); }

// ================================================================ the work
constexpr double KEPT = 12;                  // seconds a tail may last
void Bounce::work() {
  __builtin_arm_wsr64("fpcr", __builtin_arm_rsr64("fpcr") | (1ull << 24)); Engine &E = *e; std::vector<float> L(512), R(512), sL(512), sR(512); const std::vector<float> none(512, 0.f);
  auto step = [&](int n) { E.process(L.data(), R.data(), n, false); Trash t; while (E.out.pop(t)) junk.push_back(t); };
  auto run = [&](bool on, double at) { Cmd k; k.type = C_RUN; k.b = on; k.x = at; E.send(k); };
  E.hushG = E.outV = 1; for (int i = 0; i < settle && !stop; i++) step(512);                // stopped: everyone takes their seat, the knobs settle and the reverb's room comes in
  if (!openAll()) { ok = false; closeAll(); return; }
  const bool wrap = tail == TL_WRAP; const double len = b - a, fpb = E.sr * 60 / p.bpm, full = KEPT * p.bpm / 60, pre = !wrap ? 0 : len > full ? full : len * std::ceil(full / len); const bool paced = p.paced(); const long lead = !paced ? (long)std::floor(pre * fpb + 1e-6) : !wrap ? 0 : len > full ? framesOn(b - pre, b) : (long)std::llround(pre / len) * framesOn(a, b), body = !paced ? frames(len * times) : times * framesOn(a, b), kept = (long)(E.sr * KEPT); long most = 0;
  for (auto &o : out) {
    { const Head *h = o.slot < 0 ? nullptr : E.head[o.slot]; o.skip = o.slot < 0 && o.many.empty() ? Engine::LATE + E.lag + E.head[H_OUT]->rack.lag() : o.slot >= USERHEADS && h ? E.lag + h->rack.lag() : E.lag; o.hiss = o.own && h && h->rack.sounds(); }          // how late it comes out: nothing in a file is late
    o.skip += lead + (o.own ? framesOn(a, o.a) : 0); o.need = o.own ? std::max(1L, framesOn(a, o.b) - framesOn(a, o.a)) : body; most = std::max(most, o.skip + o.need);
    if (!o.own) continue; o.keep = std::min(o.need, kept); o.hL.reserve((size_t)o.keep); o.hR.reserve((size_t)o.keep); fseek(o.f, WAVHEAD + o.keep * (bits / 8 * 2), SEEK_SET); 
  }
  // how long it has to be quiet before that was all: an echo comes back after a while, and who knows what a plug-in is up to
  auto patience = [&](const Out &o) { const Head *h = o.slot < 0 ? nullptr : E.head[o.slot]; return (long)(E.sr * (!h || !o.many.empty() || o.slot >= USERHEADS ? 3 : h->insert || h->type == T_PLUGIN ? 1.5 : .25)); };
  const long ringMost = tail == TL_RING || tail == TL_ON ? kept : 0, end = lead + (paced ? std::max(1L, body - 1) : std::max(1L, (long)std::floor(len * times * fpb - .5)));       // end: it stops a hair before the next beat, or the first sound of what comes next would be in it
  for (auto &o : out) o.ring1 = o.hiss ? std::min(ringMost, frames(1) - 1) : ringMost;
  long at = 0; bool held = false; E.song.over0 = wrap ? -std::max(len, pre) : 0; run(true, wrap && len > full ? b - pre : a);                                                  // a loop goes round until a long reverb is as full as it gets. The round that is written down counts as the first
  while (!stop) {
    if (tail == TL_RING && !held && at >= end) { held = true; run(false, 0); }
    bool more = false; for (auto &o : out) if (!o.done) { const long past = at - o.skip - o.need; if (past < 0 || (o.ring1 && past < o.ring1 && o.quiet < patience(o))) more = true; else if (o.own) finish(o); } if (!more) break;
    int n = block; if (tail == TL_RING && !held) n = (int)std::min<long>(n, end - at); const double beat = E.beat; step(n); if (each) each(*this, beat, L.data(), R.data(), n);
    for (auto &o : out) if (!o.done) {
      const Head *h = o.slot < 0 ? nullptr : E.head[o.slot]; const float *l = o.slot < 0 ? L.data() : h ? h->L.data() : none.data(), *r = o.slot < 0 ? R.data() : h ? h->R.data() : none.data();
      if (!o.many.empty()) { std::fill(sL.begin(), sL.end(), 0.f); std::fill(sR.begin(), sR.end(), 0.f); for (int s : o.many) if (const Head *q = E.head[s]) for (int i = 0; i < n; i++) { sL[(size_t)i] += q->L[(size_t)i]; sR[(size_t)i] += q->R[(size_t)i]; } l = sL.data(); r = sR.data(); }
      if (o.own && h && !o.room && !irL.empty() && std::any_of(h->A.begin(), h->A.begin() + n, [](float x) { return x != 0; })) { o.room = std::make_shared<Convolver>(); o.room->init((float)E.sr); o.room->next = new ConvKernel(irL, irR); }       // a kit's snare, a roll: they have a room of their own
      if (o.room && h) { const Head &s = *E.head[H_SPACE]; const float g = (h->lastPan[0] + h->lastPan[1]) * .5f * (s.val[P_LEVEL] <= -59.5f ? 0 : db2lin(s.val[P_LEVEL])) * 1.15f, dk = s.val[V_DUCK]; for (int i = 0; i < n; i++) { float x, y; o.room->tick(h->A[(size_t)i], x, y); const float d = g * (1 - dk * E.t.duck[i]); sL[(size_t)i] = l[i] + x * d; sR[(size_t)i] = r[i] + y * d; } l = sL.data(); r = sR.data(); }
      const long from = std::max(0L, o.skip - at), to = std::min<long>(n, ringMost ? n : o.skip + o.need - at); if (from >= to) continue; if (o.own) { take(o, h, at + from - o.skip, l + from, r + from, (int)(to - from)); } else write(o, l + from, r + from, (int)(to - from));
    }
    at += n; done = std::min(1.f, (float)at / std::max(1L, most));
  }
  ok = !stop;
  if (ok && ringMost) {                      // the mix and the tracks end together, when the last of them is quiet
    long last = 0, all = 1L << 60; for (auto &o : out) if (!o.own) { last = std::max({last, o.need, o.got - o.quiet + (long)(E.sr * .05)}); all = std::min(all, o.got); } for (auto &o : out) if (!o.own) { o.got = std::min(last, all); fflush(o.f); ftruncate(fileno(o.f), WAVHEAD + o.got * (bits / 8 * 2)); }
  }
  closeAll();
}
// A piece of a region: the beginning and the tail are kept, what lies between is written
void Bounce::take(Out &o, const Head *h, long at, const float *l, const float *r, int n) {
  double e2 = 0; for (int i = 0; i < n; i++) { const float v = std::max(std::fabs(l[i]), std::fabs(r[i])); o.peak = std::max(o.peak, v); if (v > 3e-5f) o.quiet = 0; else o.quiet++; e2 += l[i] * l[i] + r[i] * r[i]; }
  if (at < o.need && h) { const double dry = std::max(.05f, h->nfx->dry); o.e += e2; o.echo += e2 * std::min(1., h->lastSend[0] / dry); o.space += e2 * std::min(1., h->lastSend[1] / dry); }       // a node may have washed the sound itself away after it was sent
  for (int i = 0; i < n;) { const long k = at + i; const int m = (int)std::min<long>(n - i, k < o.keep ? o.keep - k : k < o.need ? o.need - k : n - i); if (k < o.keep) { o.hL.insert(o.hL.end(), l + i, l + i + m); o.hR.insert(o.hR.end(), r + i, r + i + m); } else if (k < o.need) put(o, l + i, r + i, m); else { o.tL.insert(o.tL.end(), l + i, l + i + m); o.tR.insert(o.tR.end(), r + i, r + i + m); } i += m; }
}
// It is all there: the tail goes after it, or over its beginning when it is a loop, and then the beginning goes to its place
void Bounce::finish(Out &o) {
  o.done = true; o.room.reset(); const float low = 1e-3f * std::max(o.peak, .01f); size_t last = o.tL.size(); while (last && std::max(std::fabs(o.tL[last - 1]), std::fabs(o.tR[last - 1])) < low) last--;
  if (loop) { for (size_t i = 0; i < last; i++) if (const size_t k = i % (size_t)o.need; k < o.hL.size()) { const float g = o.hiss ? 1 - (float)i / last : 1.f; o.hL[k] += o.tL[i] * g; o.hR[k] += o.tR[i] * g; } last = 0; }
  else { if (o.hiss) last = std::min(last, (size_t)o.ring1); o.ring = std::ceil((double)last / (e->sr * 60 / p.bpm) * 4 - 1e-6) / 4; for (size_t i = 0, f = o.hiss ? last : std::min<size_t>(480, last); i < f; i++) { const float g = (float)i / f; o.tL[last - 1 - i] *= g; o.tR[last - 1 - i] *= g; } }
  for (auto [l, r, n] : {std::tuple{&o.tL, &o.tR, last}, std::tuple{&o.hL, &o.hR, o.hL.size()}}) { if (l == &o.hL) fseek(o.f, WAVHEAD, SEEK_SET); for (size_t i = 0; i < n && !stop; i += 4096) put(o, &(*l)[i], &(*r)[i], (int)std::min<size_t>(4096, n - i)); std::vector<float>().swap(*l); std::vector<float>().swap(*r); }
}
std::string Bounce::sweep(std::vector<Trash> &junk) { for (auto &t : junk) { if (t.kind == Trash::SONG) delete (SongData *)t.p; else if (t.kind == Trash::THING) delete (Thing *)t.p; else if (t.kind == Trash::LETTERS) free(t.p); else if (t.kind == Trash::INSERT) delete (Insert *)t.p; else if (t.kind == Trash::DEVICE) delete (Device *)t.p; else delete (Head *)t.p; } junk.clear(); return ""; }

// ================================================================ the same song on a second engine
// need: only these heads (and what moves them: the kicks and the cables' sources). Empty: everybody
std::unique_ptr<Engine> Control::shadow(Project &q, const std::set<int> &need, Bounce &job) {
  auto x = std::make_unique<Engine>(); x->init(e->sr, 3, 512 / e->sr, nullptr, true); x->bpm = x->bpmT = q.bpm; x->swing = q.swing; { Cmd k = cmd(C_RUN, 0, 0); x->send(k); }
  for (int s = USERHEADS; s < MAXHEADS; s++) { auto it = q.heads.find(s); Head *h = x->head[s]; if (it == q.heads.end() || !h) continue; for (int i = 0; i < std::min(h->np, (int)it->second.par.size()); i++) { h->set(i, it->second.par[(size_t)i]); h->base[i] = h->want[i]; h->nrm[i] = normOf(h->spec[i], h->base[i]); h->val[i] = h->base[i]; } for (int i = 0; i < MAXCABLE; i++) if (i < (int)it->second.cables.size()) h->cable[i] = {(int8_t)it->second.cables[(size_t)i].src, (int8_t)it->second.cables[(size_t)i].par, it->second.cables[(size_t)i].depth}; rackOn(*h, it->second, x->sr); }
  for (auto it = q.heads.begin(); it != q.heads.end();) { const int s = it->first, ty = it->second.type; if (s < USERHEADS && !need.empty() && !need.count(s) && ty != T_HAMMER && ty != T_MAW && ty != T_NERVE) it = q.heads.erase(it); else ++it; }
  GetSample now = [this](const std::string &f) { return f.empty() ? nullptr : lib.getNow(f); };
  for (auto &[s, m] : q.heads) if (s < USERHEADS) { Head *h = build(s, m); if (!h) continue; if (m.type == T_PLUGIN) { job.settle = std::max(job.settle, 160); UInt32 off = 1; if (AuInst *a = ((PluginHead *)h)->shown.load()) AudioUnitSetProperty(a->au, kAudioUnitProperty_OfflineRender, kAudioUnitScope_Global, 0, &off, sizeof off); } if (m.insert.sub && !noPlugins) h->insert = makeInsert(m.insert); rackOn(*h, m, x->sr); pushHead(*x, s, m, h, &q, now); }
  q.follow = true; pushSong(*x, q, -1, now); { Cmd k = cmd(C_FOLLOW, 0, 1); x->send(k); } nodesTo(*x, P);
  if (auto it = q.heads.find(H_SPACE); it != q.heads.end()) { std::vector<float> l, r; const IrSpec s = roomOf(it->second); reverbIr((float)x->sr, s, l, r); const int pd = (int)(s.predelay * x->sr); l.insert(l.begin(), (size_t)pd, 0.f); r.insert(r.begin(), (size_t)pd, 0.f); delete x->conv.next.exchange(new ConvKernel(l, r)); job.irL.swap(l); job.irR.swap(r); }
  return x;
}
static std::string plainNum(double v) { char s[32]; std::snprintf(s, sizeof s, "%.3f", v); std::string q = s; while (q.back() == '0') q.pop_back(); if (q.back() == '.') q.pop_back(); return q; }
static std::string barsText(double beats) { const double n = beats / 4; return std::fabs(n - std::round(n)) < 1e-6 ? plainNum(std::round(n)) + (std::lround(n) == 1 ? " bar" : " bars") : plainNum(beats) + " beats"; }
static std::string freeName(const std::string &dir, const std::string &name, const std::string &ext) { std::string p = dir + "/" + name + ext; struct stat st; for (int k = 2; !lstat(p.c_str(), &st); k++) p = dir + "/" + name + " " + std::to_string(k) + ext; return p; }
static std::string sameFile(const std::string &p) { return U(N(p).precomposedStringWithCanonicalMapping.lowercaseString); }        // two names this says the same of are one file on a Mac
static const char *roleWord(const HeadM &m) { switch (m.type) { case T_HAMMER: return "drums"; case T_SERPENT: case T_BEHEMOTH: case T_BASILISK: return "bass"; case T_CLAW: case T_HARPY: return "lead"; case T_HOLLOW: return "pad"; case T_BREATH: return "atmos"; case T_OMEN: return "fx"; case T_MAW: return "chops"; default: return ""; } }

// c: bounce. what: song, cycle, sec (s), range (a, b) or regions (regs). tracks: 0 the mix, 1 every track, 2 both. end: cut, ring, loop. times, bits. lib: keep a copy in the samples. place: put the regions back as audio
void Control::bounceStart(NSDictionary *j) {
  if (bouncing) { toast("It is still writing the last one", true); return; } auto no = [&](const std::string &why) { if (!why.empty()) toast(why, true); tell(@{@"t": @"bounced", @"ok": @NO}); }; if (P.sec.empty()) return no(""); capture(); auto q = std::make_shared<Bounce>(); q->p = P; Project &p = q->p; const std::string what = U(j[@"what"]), end = U(j[@"end"]); const bool regions = what == "regions", place = regions && I(j[@"place"]), keep = I(j[@"lib"]) || place; std::string label;
  q->bits = I(j[@"bits"], 24); if (q->bits != 16 && q->bits != 32) q->bits = 24; q->times = clampv(I(j[@"times"], 1), 1, 16); q->tail = end == "loop" ? TL_WRAP : end == "ring" ? TL_RING : TL_CUT; q->loop = end == "loop"; q->a = 0; q->b = p.total();
  if (what == "cycle") { if (p.c1 - p.c0 < 1. / 16) return no("The cycle is empty"); q->a = p.c0; q->b = p.c1; for (auto &s : p.sec) if (std::fabs(p.startOf(s.uid) - p.c0) < 1e-6 && std::fabs(p.c1 - p.c0 - s.bars * 4.) < 1e-6) label = s.name; } else if (what == "sec") { const int s = I(j[@"s"], -1); if (s < 0 || s >= (int)p.sec.size()) return no(""); double n = 0; q->a = p.startOf(p.sec[(size_t)s].uid, &n); q->b = q->a + n; label = p.sec[(size_t)s].name; } else if (what == "range") { q->a = clampv(D(j[@"a"]), 0., p.total()); q->b = clampv(D(j[@"b"]), q->a, p.total()); if (q->b - q->a < 1. / 16) return no(""); }
  std::set<int> need;
  if (regions) {                             // each track's chosen regions, with nothing else on it, before its fader
    q->a = 1e12; q->b = -1; q->tail = TL_ON; q->bits = place ? 32 : q->bits;
    for (id x in A(j[@"regs"])) {
      NSDictionary *r = O(x); const int s = I(r[@"h"], -1); auto it = p.heads.find(s); if (it == p.heads.end() || s < 0 || s >= USERHEADS || need.count(s) || it->second.type == T_NERVE) continue; HeadM &m = it->second; Bounce::Out o; for (id v in A(r[@"ids"])) o.ids.insert(I(v)); for (id v in A(r[@"secs"])) o.secs.insert(I(v)); double a = 1e12, b = -1;
      if (m.type == T_TRACK) {               // not one that waits past the end of its section, where nobody hears it; and one that is switched off only when all of them are
        bool loud = false; std::vector<ClipM> only; for (auto &c : m.clips) if (o.ids.count(c.id)) { double n = 0; const double s0 = p.startOf(c.sec, &n); if (s0 < 0 || c.at >= n - 1e-9) continue; o.was.push_back(c); loud |= !c.mute; } o.ids.clear();
        for (auto c : o.was) if (!c.mute || !loud) { const double at = p.startOf(c.sec) + c.at; o.ids.insert(c.id); c.mute = false; c.len = std::min(c.len, p.total() - at); a = std::min(a, at); b = std::max(b, at + c.len); only.push_back(c); } m.clips = only; }
      else { const bool first = m.type == T_OMEN && std::all_of(p.heads.begin(), p.heads.end(), [&](auto &q) { return q.first >= s || q.second.type != T_OMEN; }); for (auto &z : p.sec) { double n = 0; const double s0 = p.startOf(z.uid, &n); if (!o.secs.count(z.uid) || z.letter[s] < 0) { z.letter[s] = -1; if (m.type == T_OMEN) z.omen = 0; continue; } if (m.type == T_OMEN && !first) z.omen &= ~(LEAD_RISER | LEAD_ROLL | LEAD_REV); a = std::min(a, s0); b = std::max(b, s0 + n); } }       // the risers before a section come from the first OMEN
      if (b <= a) { m.clips.clear(); continue; } b = std::min(b, p.total()); m.mute = m.solo = false; m.par[P_LEVEL] = 0; m.par[P_PAN] = 0; m.par[P_DUCK] = 0; m.par[P_LOWCUT] = 20; o.slot = s; o.a = a; o.b = b; o.own = true; std::string nm = m.name, w = roleWord(m), in; if (!w.empty() && nm.find(w) == std::string::npos) nm += " " + w; if (m.type != T_TRACK && o.secs.size() == 1) for (auto &z : p.sec) if (o.secs.count(z.uid)) in = std::string(" ") + z.name; o.name = safe(nm + in + " " + barsText(b - a) + " " + plainNum(p.bpm) + " bpm"); q->out.push_back(o); need.insert(s); q->a = std::min(q->a, a); q->b = std::max(q->b, b);
    }
    if (q->out.empty()) return no(A(j[@"regs"]).count ? "There is nothing to hear in what you chose. A region past the end of its section waits there until the section is longer" : "Select the regions to bounce first");
    if (p.sec.size() < MAXSEC) { Section z; z.uid = p.newTag(); z.bars = 64; const Section &y = p.sec.back(); for (int i = 0; i < MACROS; i++) z.mac[i] = z.end[i] = y.end[i]; p.sec.push_back(z); } else q->tail = TL_RING;                         // somewhere to ring out: past its end the song would begin again, and the regions with it
    for (auto &[s, m] : p.heads) if (s < USERHEADS && !need.count(s)) { m.solo = false; m.clips.clear(); }
  } else {
    const int tracks = I(j[@"tracks"]); std::string nm = safe(P.title) + (label.empty() ? what == "song" ? "" : " bars " + plainNum(std::floor(q->a / 4) + 1) + " to " + plainNum(std::ceil(q->b / 4)) : " " + label) + (what == "song" ? "" : ", " + barsText((q->b - q->a) * q->times)) + ", " + plainNum(p.bpm) + " bpm"; nm = safe(nm);
    if (tracks != 1) { Bounce::Out o; o.name = nm; q->out.push_back(o); } bool solo = false; for (auto &[s, m] : p.heads) solo |= s < USERHEADS && m.solo;
    if (tracks) for (auto &[s, m] : p.heads) if (s < H_GLITCH && m.type != T_NERVE && (s >= USERHEADS || (!m.mute && (!solo || m.solo)))) { Bounce::Out o; o.slot = s; o.name = safe(m.name); q->out.push_back(o); }
    q->title = nm;
  }
  if (q->tail == TL_WRAP) { p.cyc = true; p.c0 = q->a; p.c1 = q->b; } else p.cyc = false;
  const bool many = !regions && q->out.size() > 1, kept = regions && (place || I(j[@"lib"], 1)); std::string dir = kept ? lib.root + "/Bounces" : music; [NSFileManager.defaultManager createDirectoryAtPath:N(dir) withIntermediateDirectories:YES attributes:nil error:nil]; if (many) { dir = freeName(dir, q->title, ""); [NSFileManager.defaultManager createDirectoryAtPath:N(dir) withIntermediateDirectories:YES attributes:nil error:nil]; q->made = {dir}; }
  { std::set<std::string> taken; for (auto &o : q->out) { std::string f = freeName(dir, o.name, ".wav"); for (int k = 2; taken.count(sameFile(f)); k++) f = freeName(dir, o.name + " " + std::to_string(k), ".wav"); taken.insert(sameFile(f)); o.path = f; } }
  q->e = shadow(p, need, *q); bouncing = q; tell(@{@"t": @"bounce", @"p": @0}); const bool copy = keep && !regions;
  q->then = [this, place, regions, many, dir, copy, kept](Bounce &z) {
    if (!z.ok) { if (!z.err.empty()) toast(z.err, true); tell(@{@"t": @"bounced", @"ok": @NO}); z.tidy(); return; }
    int n = 0; long over = 0; std::vector<Bounce::Out> got; for (auto &o : z.out) { if (o.peak < 1e-4f && (z.out.size() > 1 || regions)) { unlink(o.path.c_str()); continue; } n++; if (z.bits != 32) over += o.over; got.push_back(o); }
    if (copy && !many) { const std::string to = lib.root + "/Bounces"; [NSFileManager.defaultManager createDirectoryAtPath:N(to) withIntermediateDirectories:YES attributes:nil error:nil]; for (auto &o : got) { const std::string f = o.path.substr(o.path.rfind('/') + 1); [NSFileManager.defaultManager copyItemAtPath:N(o.path) toPath:N(freeName(to, f.substr(0, f.size() - 4), ".wav")) error:nil]; } }
    if (copy || kept) lib.scan(); if (!n) { toast(regions ? "Those regions make no sound, so there is nothing to write" : "It was silent, so nothing was kept", true); tell(@{@"t": @"bounced", @"ok": @NO}); z.tidy(); return; }
    const bool placed = place && putBack(z, got); const std::string p0 = many ? dir : got[0].path; tell(@{@"t": @"bounced", @"ok": @YES, @"path": N(p0), @"name": [N(p0) lastPathComponent], @"n": @(n), @"lib": @(kept && !placed), @"place": @(placed), @"copy": @(copy && !many), @"over": @(over > 0)});
  };
  bounceGo();
}
void Control::bounceGo() { auto q = bouncing; auto ok = alive; dispatch_async(dispatch_get_global_queue(QOS_CLASS_USER_INITIATED, 0), ^{ pthread_setname_np("chimera.bounce"); q->work(); q->over = true; dispatch_async(dispatch_get_main_queue(), ^{ if (!*ok) return; auto z = bouncing; bouncing = nullptr; if (!z) return; z->then(*z); z->e.reset(); Bounce::sweep(z->junk); }); }); }
// The bounced audio goes on a track of its own under the one it came from, with that track's settings, and what it was made from falls
// silent. The song may have changed while it worked: the audio goes where its section is now, and what was changed meanwhile isn't touched
bool Control::putBack(Bounce &z, const std::vector<Bounce::Out> &got) {
  if (P.doc != z.p.doc) { toast("Another song is open now. The audio is in your samples, under Bounces", true); return false; }
  std::vector<std::pair<const Bounce::Out *, Project::Mark>> todo; for (auto &o : got) { auto it = P.heads.find(o.slot); const Project::Mark k = z.p.markOf(o.a, false); double n = 0; if (it == P.heads.end() || it->second.type != z.p.heads[o.slot].type || P.startOf(k.uid, &n) < 0 || k.off >= n) continue; if (it->second.type == T_TRACK && !std::any_of(it->second.clips.begin(), it->second.clips.end(), [&](const ClipM &c) { return o.ids.count(c.id) > 0; })) continue; todo.push_back({&o, k}); }
  if (todo.empty()) { toast("What it was made from is gone. The audio is in your samples, under Bounces", true); return false; }
  if (freeSlot() < 0) { toast("That's the limit: 32 tracks. The audio is in your samples, under Bounces", true); return false; }
  snap(""); for (auto &[o, k] : todo) {
    const int s = freeSlot(); if (s < 0) { toast("That's the limit: 32 tracks. The rest of the audio is in your samples, under Bounces", true); break; } HeadM q = newHead(T_TRACK); const HeadM &m = P.heads[o->slot]; for (int i : {P_LEVEL, P_PAN, P_ECHO, P_SPACE, P_DUCK, P_LOWCUT}) q.par[(size_t)i] = m.par[(size_t)i]; q.name = cut(m.name, 30) + " audio"; q.ord = order(o->slot) + .5f; q.mute = m.mute; q.solo = m.solo;
    if (o->e > 0) for (auto [i, v] : {std::pair{P_ECHO, o->echo}, std::pair{P_SPACE, o->space}}) if (const float x = (float)std::sqrt(clampv(v / o->e, 0., 1.)); std::fabs(x - q.par[(size_t)i]) > .003f) q.par[(size_t)i] = x;                      // what it sent while it played, whatever a section's Space knob, a cable or a node made of it: nothing moves the sends of plain audio
    ClipM c; c.id = nextClip(); c.sec = k.uid; c.at = k.off; c.len = o->b - o->a + o->ring; c.file = Library::plain(o->path.substr(lib.root.size() + 1)); c.name = o->name; c.bpm = z.p.bpm; c.sync = SY_PITCH; q.clips.push_back(c); const int from = o->slot, type = m.type;
    if (type == T_TRACK) { for (auto &x : P.heads[from].clips) if (o->ids.count(x.id)) for (auto &y : o->was) if (x == y) x.mute = true; sendClips(from); }
    for (auto &x : P.sec) { x.letter[s] = 0; if (type != T_TRACK && o->secs.count(x.uid)) for (auto &y : z.p.sec) if (y.uid == x.uid && y.letter[from] == x.letter[from]) { x.letter[from] = -1; if (type == T_OMEN) x.omen &= ~(LEAD_RISER | LEAD_ROLL | LEAD_REV); } } song(); addHead(s, q); aside(s); lastAdded = s; }
  tidyOrder(); tellAll(); if (lastAdded >= 0) tell(@{@"t": @"added", @"slot": @(lastAdded), @"quiet": @1}); return true;
}
void Control::bounceTick() { if (bouncing && nowS() - bouncing->told > .08) { bouncing->told = nowS(); tell(@{@"t": @"bounce", @"p": @(bouncing->done.load())}); } }
}  // namespace ch
