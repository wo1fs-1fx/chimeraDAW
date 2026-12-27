#import "control.h"
#import "bounce.h"
#import "util.h"
#include <sys/stat.h>
#include "../engine/till.h"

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
  for (auto &o : out) { o.f = fopen((o.path + ".part").c_str(), "wb"); uint8_t z[WAVHEAD] = {0}; if (!o.f || fwrite(z, 1, WAVHEAD, o.f) != WAVHEAD) { err = "Couldn't write to " + o.path.substr(0, o.path.rfind('/')); return false; } } return true;
}
void Bounce::write(Out &o, const float *l, const float *r, int n) {
  for (int i = 0; i < n; i++) { const float v = std::max(std::fabs(l[i]), std::fabs(r[i])); o.peak = std::max(o.peak, v); if (v > 3e-5f) o.quiet = 0; else o.quiet++; }
  if (o.ear) o.ear->add(l, r, n); put(o, l, r, n);
}
void Bounce::put(Out &o, const float *l, const float *r, int n) {
  o.got += n; for (int i = 0; i < n; i++) o.over += std::max(std::fabs(l[i]), std::fabs(r[i])) > 1;
  bytes.clear(); auto roll = [&] { dice = dice * 196314165u + 907633515u; return (float)(int32_t)dice / 2147483648.f; };
  for (int i = 0; i < n; i++) for (float v : {l[i], r[i]}) {
    if (bits == 32 || o.raw) { uint32_t u; std::memcpy(&u, &v, 4); p4(bytes, u); } else if (bits == 24) { const int32_t q = (int32_t)std::lrint(clampv(v, -1.f, 1.f) * 8388607.f); bytes.push_back((uint8_t)q); bytes.push_back((uint8_t)(q >> 8)); bytes.push_back((uint8_t)(q >> 16)); }
    else { const float d = v == 0 ? 0 : (roll() + roll()) * .5f; p2(bytes, (uint32_t)(uint16_t)(int16_t)clampv((int)std::lrint(clampv(v, -1.f, 1.f) * 32766.f + d), -32767, 32767)); }          // sixteen bits: a little noise, so quiet tails fade instead of crackling
  }
  if (fwrite(bytes.data(), 1, bytes.size(), o.f) != bytes.size()) { err = "The disk is full"; stop = true; }
}
void Bounce::closeAll() {
  for (auto &o : out) if (o.f) { const double beats = o.got / (e->sr * 60 / p.bpm); if (ok && !head(o.f, bits, o.got, e->sr, loop, beats, p.bpm, -1)) { ok = false; if (err.empty()) err = "The disk is full"; } if (fclose(o.f) && ok) { ok = false; err = "The disk is full"; } o.f = nullptr; }
  for (auto &o : out) { const std::string half = o.path + ".part"; if (ok && rename(half.c_str(), o.path.c_str())) { ok = false; err = "Couldn't write " + o.path.substr(o.path.rfind('/') + 1); } if (!ok) unlink(half.c_str()); else if (o.own && o.ear) hearAgain(o); }          // it has its name when it is whole, not before
}
void Bounce::tidy() { for (auto &d : made) rmdir(d.c_str()); }

// ================================================================ the work
constexpr double KEPT = 12;                  // seconds a tail may last
void Bounce::work() {
  if (job) return job(*this); const Flush f; Engine &E = *e; std::vector<float> L(512), R(512), sL(512), sR(512), wL(512), wR(512); const std::vector<float> none(512, 0.f);
  auto step = [&](int n) { E.process(L.data(), R.data(), n, false); Trash t; while (E.out.pop(t)) junk.push_back(t); };
  auto run = [&](bool on, double at) { Cmd k; k.type = C_RUN; k.b = on; k.x = at; E.send(k); };
  E.hushG = E.outV = 1; for (int i = 0; i < settle && !stop; i++) step(512);                // stopped: everyone takes their seat, the knobs settle and the reverb's room comes in
  if (!openAll()) { ok = false; closeAll(); return; }
  const bool wrap = tail == TL_WRAP; const double len = b - a, fpb = E.sr * 60 / p.bpm, full = KEPT * p.bpm / 60, pre = !wrap ? 0 : len > full ? full : len * std::ceil(full / len); const bool paced = p.paced(); const long lead = !paced ? (long)std::floor(pre * fpb + 1e-6) : !wrap ? 0 : len > full ? framesOn(b - pre, b) : (long)std::llround(pre / len) * framesOn(a, b), body = steps ? steps : !paced ? frames(len * times) : times * framesOn(a, b), kept = (long)(E.sr * KEPT); long most = 0;
  auto comes = [&](int s) { const Head *h = E.head[s]; return (s >= USERHEADS && h ? E.lag + (s >= H_A ? 0 : h->rack.lag()) : E.lag - E.back - (h ? E.under(*h) : 0)) + (h ? E.lateOf(s) : 0); };          // how late a strip comes out
  for (auto &o : out) {
    { const Head *h = o.slot < 0 ? nullptr : E.head[o.slot]; for (int s : o.many) o.behind = std::max(o.behind, comes(s)); o.skip = !o.many.empty() ? o.behind : o.slot < 0 ? E.outLate() : comes(o.slot); o.hiss = o.own && h && h->rack.sounds(); }          // how late it comes out: nothing in a file is late
    o.skip += lead + (o.own ? framesOn(a, o.a) : 0); o.need = o.own ? std::max(1L, framesOn(a, o.b) - framesOn(a, o.a)) : body; most = std::max(most, o.skip + o.need);
    if (!o.own) continue; o.keep = std::min(o.need, kept); o.hL.reserve((size_t)o.keep); o.hR.reserve((size_t)o.keep); fseek(o.f, WAVHEAD + o.keep * (bits / 8 * 2), SEEK_SET); 
  }
  // how long it has to be quiet before that was all: an echo comes back after a while, and who knows what a plug-in is up to
  auto patience = [&](const Out &o) { const Head *h = o.slot < 0 ? nullptr : E.head[o.slot]; return (long)(E.sr * (!h || !o.many.empty() || o.slot >= USERHEADS ? 3 : h->wears() || h->type == T_PLUGIN ? 1.5 : .25)); };
  const long ringMost = tail == TL_RING || tail == TL_ON ? kept : 0; long end = lead + (paced || steps ? std::max(1L, body - 1) : std::max(1L, (long)std::floor(len * times * fpb - .5))); const double goal = E.beat + (wrap ? pre : 0) + (steps ? goes : len * times);       // end: it stops a hair before the next beat, or the first sound of what comes next would be in it
  for (auto &o : out) o.ring1 = o.hiss ? std::min(ringMost, frames(1) - 1) : ringMost;
  long at = 0; bool held = false; E.song.over0 = wrap ? -std::max(len, pre) : 0; run(true, wrap && len > full ? b - pre : a);                                                  // a loop goes round until a long reverb is as full as it gets. The round that is written down counts as the first
  while (!stop) {
    if (paced && (tail == TL_RING || tail == TL_CUT) && !held && at && at < end && end - at <= 2 * block) if (const long fit = endOf(E, goal, at, end); fit != end) { for (auto &o : out) if (!o.own) o.need += fit - end; end = fit; }          // engine/till.h: sections with tempos of their own can end a few frames beside where they were reckoned to. The file ends where the song does, or the first hit of its beginning would be in it
    if (tail == TL_RING && !held && at >= end) { held = true; run(false, 0); }
    bool more = false; for (auto &o : out) if (!o.done) { const long past = at - o.skip - o.need; if (past < 0 || (o.ring1 && past < o.ring1 && (past < least || o.quiet < patience(o)))) more = true; else if (o.own) finish(o); } if (!more) break;
    int n = block; if (tail == TL_RING && !held) n = (int)std::min<long>(n, end - at); const double beat = E.beat; step(n); if (each) each(*this, beat, L.data(), R.data(), n);
    for (auto &o : out) if (!o.done) {
      const Head *h = o.slot < 0 ? nullptr : E.head[o.slot]; const float *l = o.slot < 0 ? L.data() : h ? h->L.data() : none.data(), *r = o.slot < 0 ? R.data() : h ? h->R.data() : none.data();
      if (!o.many.empty()) { std::fill(sL.begin(), sL.end(), 0.f); std::fill(sR.begin(), sR.end(), 0.f); for (int s : o.many) if (const Head *q = E.head[s]) { const float *x = q->L.data(), *y = q->R.data(); if (const int early = o.behind - comes(s)) { auto &w = o.wait[s]; if (!w) { w = std::make_shared<Wait>(); w->room(early + 2 * MAXF); w->stand(early); } std::copy(x, x + n, wL.begin()); std::copy(y, y + n, wR.begin()); w->run(wL.data(), wR.data(), n, early, at, (float)E.sr); x = wL.data(); y = wR.data(); }          /* one of them may be earlier than the others, if something that is late comes after it */ const float g = o.loud.count(s) ? o.loud.at(s) : 1.f; for (int i = 0; i < n; i++) { sL[(size_t)i] += x[i] * g; sR[(size_t)i] += y[i] * g; } } l = sL.data(); r = sR.data(); }
      if (o.own && h && !o.room && !irL.empty() && std::any_of(h->A.begin(), h->A.begin() + n, [](float x) { return x != 0; })) { o.room = std::make_shared<Convolver>(); o.room->init((float)E.sr); o.room->next = new ConvKernel(irL, irR); }       // a kit's snare, a roll: they have a room of their own
      if (o.room && h) { const Head &s = *E.head[H_SPACE]; const float g = (h->lastPan[0] + h->lastPan[1]) * .5f * (s.val[P_LEVEL] <= -59.5f ? 0 : db2lin(s.val[P_LEVEL])) * 1.15f, dk = s.val[V_DUCK]; for (int i = 0; i < n; i++) { float x, y; o.room->tick(h->A[(size_t)i], x, y); const float d = g * (1 - dk * E.duckAt(i, n, E.lateOf(o.slot))); sL[(size_t)i] = l[i] + x * d; sR[(size_t)i] = r[i] + y * d; } l = sL.data(); r = sR.data(); }
      const long from = std::max(0L, o.skip - at), to = std::min<long>(n, ringMost ? n : o.skip + o.need - at); if (from >= to) continue; if (o.own) { take(o, h, at + from - o.skip, l + from, r + from, (int)(to - from)); } else write(o, l + from, r + from, (int)(to - from));
    }
    at += n; done = std::min(1.f, (float)at / std::max(1L, most)) * (aimAt ? .8f : 1.f);
  }
  ok = !stop;
  if (ok && ringMost) {                      // the mix and the tracks end together, when the last of them is quiet
    long last = 0, all = 1L << 60; for (auto &o : out) if (!o.own) { last = std::max({last, o.need, o.got - o.quiet + (long)(E.sr * .05)}); all = std::min(all, o.got); } for (auto &o : out) if (!o.own) { o.got = std::min(last, all); fflush(o.f); ftruncate(fileno(o.f), WAVHEAD + o.got * (o.raw ? 8 : bits / 8 * 2)); }
  }
  if (ok) for (auto &o : out) if (o.raw && ok) loudly(o);
  closeAll();
  if (ok && after) after(*this);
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
// need: only these heads (and what moves them: the kicks and the cables' sources). Empty: everybody. wait: for sounds that haven't been read from the disk yet; a song that is playing plays without them just now
std::unique_ptr<Engine> Control::shadow(Project &q, const std::set<int> &need, Bounce &job, bool wait) {
  auto x = std::make_unique<Engine>(); x->init(e->sr, 3, 512 / e->sr, nullptr, true); x->bpm = x->bpmT = q.bpm; x->swing = q.swing; { Cmd k = cmd(C_RUN, 0, 0); x->send(k); }
  for (int s = USERHEADS; s < MAXHEADS; s++) { auto it = q.heads.find(s); Head *h = x->head[s]; if (it == q.heads.end() || !h) continue; for (int i = 0; i < std::min(h->np, (int)it->second.par.size()); i++) { h->set(i, it->second.par[(size_t)i]); h->base[i] = h->want[i]; h->nrm[i] = normOf(h->spec[i], h->base[i]); h->val[i] = h->base[i]; } for (int i = 0; i < MAXCABLE; i++) if (i < (int)it->second.cables.size()) h->cable[i] = {(int8_t)it->second.cables[(size_t)i].src, (int8_t)it->second.cables[(size_t)i].par, (int16_t)it->second.cables[(size_t)i].dev, it->second.cables[(size_t)i].depth}; h->bus[0] = it->second.bus[0]; h->bus[1] = it->second.bus[1]; h->heed.now(it->second.heed); rackOn(*h, it->second, x->sr); plugsOn(s, h, it->second, false); }
  if (!q.nodes.empty()) for (auto &[s, at] : seatsOf(q)) if (const auto i = q.heads.find(s); i != q.heads.end() && i->second.x < 0) { i->second.x = at.first; i->second.y = at.second; }          // where only some of them are built, each still stands where it stands on the board, or the nodes would be on others
  std::set<int> also = behind(q, need); for (auto &[s, m] : q.heads) if (m.type == T_NERVE && m.par.size() > N_FOL && std::any_of(q.heads.begin(), q.heads.end(), [](auto &z) { return std::any_of(z.second.cables.begin(), z.second.cables.end(), [](const CableM &w) { return w.src == 7; }); })) also.insert((int)m.par[N_FOL]);          // the group it plays into, and the tracks its devices listen to
  for (auto it = q.heads.begin(); it != q.heads.end();) { const int s = it->first, ty = it->second.type; if (s < USERHEADS && !need.empty() && !need.count(s) && !also.count(s) && ty != T_HAMMER && ty != T_MAW && ty != T_NERVE) it = q.heads.erase(it); else ++it; }
  std::map<int, const Head *> worn; for (int s = USERHEADS; s < MAXHEADS; s++) worn[s] = x->head[s]; GetSample now = [this, wait](const std::string &f) { return f.empty() ? nullptr : wait ? lib.getNow(f) : lib.get(f); };
  const auto tables = tablesFor(q.heads);
  for (auto &[s, m] : q.heads) if (s < USERHEADS) { if (restShadow(*x, q, s, m, job, now, worn)) continue; Head *h = build(s, m); if (!h) continue; if (m.type == T_PLUGIN) { job.settle = std::max(job.settle, 160); UInt32 off = 1; if (AuInst *a = ((PluginHead *)h)->shown.load()) AudioUnitSetProperty(a->au, kAudioUnitProperty_OfflineRender, kAudioUnitScope_Global, 0, &off, sizeof off); } plugsOn(s, h, m, false); rackOn(*h, m, x->sr); worn[s] = h; pushHead(*x, s, m, h, &q, now); }
  if (const int need = waitsFor(q, worn)) { Cmd k = cmd(C_BEHIND); k.p = (Thing *)new Behind(std::max(8192, need)); x->send(k); job.settle = std::max(job.settle, need / 512 + 16); }          // something on it is late: the desk has to remember that far back before the song begins. No longer than it takes: the noise in a drum or a breath runs on meanwhile, and would be another one
  partsTo(*x, q); q.follow = true; q.way = job.way; pushSong(*x, q, -1, now); { Cmd k = cmd(C_FOLLOW, 0, 1); x->send(k); } nodesTo(*x, q);
  if (auto it = q.heads.find(H_SPACE); it != q.heads.end()) { std::vector<float> l, r; const IrSpec s = roomOf(it->second); reverbIr((float)x->sr, s, l, r); const int pd = (int)(s.predelay * x->sr); l.insert(l.begin(), (size_t)pd, 0.f); r.insert(r.begin(), (size_t)pd, 0.f); delete x->conv.next.exchange(new ConvKernel(l, r)); job.irL.swap(l); job.irR.swap(r); }
  return x;
}
static std::string plainNum(double v) { char s[32]; std::snprintf(s, sizeof s, "%.3f", v); std::string q = s; while (q.back() == '0') q.pop_back(); if (q.back() == '.') q.pop_back(); return q; }
static std::string barsText(double beats) { const double n = beats / 4; return std::fabs(n - std::round(n)) < 1e-6 ? plainNum(std::round(n)) + (std::lround(n) == 1 ? " bar" : " bars") : plainNum(beats) + " beats"; }
static std::string freeName(const std::string &dir, const std::string &name, const std::string &ext) { std::string p = dir + "/" + name + ext; struct stat st; for (int k = 2; !lstat(p.c_str(), &st); k++) p = dir + "/" + name + " " + std::to_string(k) + ext; return p; }
static std::string sameFile(const std::string &p) { return U(N(p).precomposedStringWithCanonicalMapping.lowercaseString); }        // two names this says the same of are one file on a Mac
static const char *roleWord(const HeadM &m) { if (m.type == T_LEVIATHAN) return lowDown(m) ? "bass" : "synth"; switch (m.type) { case T_HAMMER: return "drums"; case T_SERPENT: case T_BEHEMOTH: case T_BASILISK: return "bass"; case T_CLAW: case T_HARPY: return "lead"; case T_HOLLOW: return "pad"; case T_BREATH: return "atmos"; case T_OMEN: return "fx"; case T_MAW: return "chops"; default: return ""; } }

// c: bounce. what: song, cycle, sec (s), range (a, b) or regions (regs). tracks: 0 the mix, 1 every track, 2 both. end: cut, ring, loop. times, bits. lib: keep a copy in the samples. place: put the regions back as audio
// tag: one of several, and it comes back with the answer. They are written one after another, all of them from the song as it was when they were asked for. make: not the song as it is but another version of it, laid out the way the page asks for one with c: make. Nothing of that touches the song that is open
// look: nothing is written. It is told what would be, or why nothing can be (missing.mm)
// name: what the file is called. dir: they go into a folder of their own by this name; set: all with the same number into the same one
void Control::bounceStart(NSDictionary *j, std::shared_ptr<Project> from, const std::function<void(const Bounce *, const std::string &)> &look) {
  const int tag = I(j[@"tag"]); auto no = [&](const std::string &why) { if (look) return look(nullptr, why); if (!why.empty()) toast(why, true); tell(@{@"t": @"bounced", @"ok": @NO, @"tag": @(tag)}); }; if (bouncing && !tag && !look) { if (!freezing.empty()) return no("A track is being frozen. Bounce when that is done"); toast("It is still writing the last one", true); return; } if (P.sec.empty() && !from) return no("");
  if (tag && !from) { capture(); from = std::make_shared<Project>(); bool full = false; if (NSDictionary *mk = O(j[@"make"]); !mk.count) *from = P; else if (!compose(P, mk, *from, full)) return no(""); if (bouncing) { if (bounceNext.size() >= 40) return no("That is a lot at once. Let it write those first"); bounceNext.push_back({j, from}); return; } }
  if (!from && !look) capture(); auto q = std::make_shared<Bounce>(); q->tag = tag; q->p = from ? *from : P; Project &p = q->p; p.alone = Alone(); const std::string what = U(j[@"what"]), end = U(j[@"end"]); const bool regions = what == "regions", place = regions && I(j[@"place"]), keep = I(j[@"lib"]) || place; std::string label;
  q->bits = I(j[@"bits"], 24); if (q->bits != 16 && q->bits != 32) q->bits = 24; q->times = clampv(I(j[@"times"], 1), 1, 16); q->tail = end == "loop" ? TL_WRAP : end == "ring" ? TL_RING : TL_CUT; q->loop = end == "loop"; q->a = 0; q->b = p.total();
  if (what == "cycle") { if (p.c1 - p.c0 < 1. / 16) return no("The cycle is empty"); q->a = p.c0; q->b = p.c1; for (auto &s : p.sec) if (std::fabs(p.startOf(s.uid) - p.c0) < 1e-6 && std::fabs(p.c1 - p.c0 - s.bars * 4.) < 1e-6) label = s.name; } else if (what == "sec") { const int s = I(j[@"s"], -1); if (s < 0 || s >= (int)p.sec.size()) return no(""); double n = 0; q->a = p.startOf(p.sec[(size_t)s].uid, &n); q->b = q->a + n; label = p.sec[(size_t)s].name; } else if (what == "range") { q->a = clampv(D(j[@"a"]), 0., p.total()); q->b = clampv(D(j[@"b"]), q->a, p.total()); if (q->b - q->a < 1. / 16) return no(""); }
  if (what == "way") { q->way = true; q->about = clampv(D(j[@"secs"], 600), 1., WAYMOST); q->tail = end == "cut" ? TL_CUT : TL_RING; q->loop = false; q->times = 1; wayAlone(p); }          // its way through the sections, from the beginning, for about so long: the last section is played to its end
  std::set<int> need;
  if (regions) {                             // each track's chosen regions, with nothing else on it, before its fader
    q->a = 1e12; q->b = -1; q->tail = TL_ON; q->bits = place ? 32 : q->bits;
    for (id x in A(j[@"regs"])) {
      NSDictionary *r = O(x); const int s = I(r[@"h"], -1); auto it = p.heads.find(s); if (it == p.heads.end() || s < 0 || s >= USERHEADS || need.count(s) || it->second.type == T_NERVE) continue; HeadM &m = it->second; Bounce::Out o; for (id v in A(r[@"ids"])) o.ids.insert(I(v)); for (id v in A(r[@"secs"])) o.secs.insert(I(v)); double a = 1e12, b = -1;
      if (laysOut(m)) {               // not one that waits past the end of its section, where nobody hears it; and one that is switched off only when all of them are
        bool loud = false; std::vector<ClipM> only; const std::vector<ClipM> all = m.regs ? m.clips : std::vector<ClipM>(); for (auto &c : m.clips) if (o.ids.count(c.id)) { double n = 0; const double s0 = p.startOf(c.sec, &n); if (s0 < 0 || c.at >= n - 1e-9) continue; o.was.push_back(c); loud |= !c.mute; } o.ids.clear();
        for (auto c : o.was) if (!c.mute || !loud) { const double at = p.startOf(c.sec) + c.at; o.ids.insert(c.id); c.mute = false; c.len = std::min(c.len, p.total() - at); for (auto &x : all) if (const double s0 = p.startOf(x.sec); !x.mute && s0 >= 0 && s0 + x.at > at + 1e-9) c.len = std::min(c.len, s0 + x.at - at);          /* a region of notes ends where the next one begins, though that one isn't there now */ a = std::min(a, at); b = std::max(b, at + c.len); only.push_back(c); } if (std::any_of(m.clips.begin(), m.clips.end(), [](const ClipM &c) { return c.x.any(); })) { for (auto c : m.clips) if (!o.ids.count(c.id)) { c.mute = true; only.push_back(c); } m.clips = only; const std::unique_ptr<ClipSet> now(clipsFor(p, m, getter(), e->sr)); for (auto &k : now->c) { a = std::min(a, k.at); b = std::max(b, k.end); }          /* one that crosses over into another is heard a little before its beginning and after its end. The other one is there to say where, and is not heard */ } m.clips = only; }
      else { const bool first = m.type == T_OMEN && std::all_of(p.heads.begin(), p.heads.end(), [&](auto &q) { return q.first >= s || q.second.type != T_OMEN; }); for (auto &z : p.sec) { double n = 0; const double s0 = p.startOf(z.uid, &n); if (!o.secs.count(z.uid) || z.letter[s] < 0) { z.letter[s] = -1; if (m.type == T_OMEN) z.omen = 0; continue; } if (m.type == T_OMEN && !first) z.omen &= ~(LEAD_RISER | LEAD_ROLL | LEAD_REV); a = std::min(a, s0); b = std::max(b, s0 + n); } }       // the risers before a section come from the first OMEN
      if (b <= a) { m.clips.clear(); continue; } b = std::min(b, p.total()); m.mute = m.solo = false; m.par[P_LEVEL] = 0; m.par[P_PAN] = 0; m.par[P_DUCK] = 0; m.par[P_LOWCUT] = 20; std::erase_if(m.rides, [](const RideM &r) { return !r.dev && (r.par == P_LEVEL || r.par == P_PAN || r.par == P_DUCK || r.par == P_LOWCUT); }); o.slot = s; o.a = a; o.b = b; o.own = true; std::string nm = m.name, w = roleWord(m), in; if (!w.empty() && nm.find(w) == std::string::npos) nm += " " + w; if (m.type != T_TRACK && o.secs.size() == 1) for (auto &z : p.sec) if (o.secs.count(z.uid)) in = std::string(" ") + z.name; o.name = safe(nm + in + " " + barsText(b - a) + " " + plainNum(p.bpm) + " bpm"); q->out.push_back(o); need.insert(s); q->a = std::min(q->a, a); q->b = std::max(q->b, b);
    }
    if (q->out.empty()) return no(A(j[@"regs"]).count ? "There is nothing to hear in what you chose. A region past the end of its section waits there until the section is longer" : "Select the regions to bounce first");
    if (p.sec.size() < MAXSEC) { Section z; z.uid = p.newTag(); z.bars = 64; const Section &y = p.sec.back(); for (int i = 0; i < MACROS; i++) z.mac[i] = z.end[i] = y.end[i]; p.sec.push_back(z); } else q->tail = TL_RING;                         // somewhere to ring out: past its end the song would begin again, and the regions with it
    const std::set<int> back = behind(p, need); for (auto &[s, m] : p.heads) if (s < USERHEADS && !need.count(s)) { m.solo = false; if (!back.count(s)) m.clips.clear(); }
    { const Crewed five = crewed(p); for (auto &[s, m] : p.heads) if (s < USERHEADS && !need.count(s) && five.hushed >> s & 1) m.mute = true; p.part = {}; p.partMute = p.partSolo = 0; }          // regions are taken down before the faders, so before those of the five parts as well: they go through them again where they are laid
  } else {
    const int tracks = I(j[@"tracks"]); const std::string nm = fitted(j[@"name"] ? U(j[@"name"]) : p.title, (label.empty() ? what == "song" || q->way ? "" : " bars " + plainNum(std::floor(q->a / 4) + 1) + " to " + plainNum(std::ceil(q->b / 4)) : " " + label) + (what == "song" ? "" : q->way ? ", " + minutes(q->about) + " of its way" : ", " + barsText((q->b - q->a) * q->times)) + ", " + plainNum(p.bpm) + " bpm");
    if (tracks != 1) { Bounce::Out o; o.name = nm; if (D(j[@"aim"]) < 0) { q->aimAt = clampv(D(j[@"aim"]), -30., -4.); o.raw = true; } q->out.push_back(o); } bool solo = false; const Crewed five = crewed(p); for (auto &[s, m] : p.heads) solo |= s < USERHEADS && (m.solo || five.alone >> s & 1);
    // who is heard: a track in a group goes with the group, and a group with the tracks in it, as in the engine. A group has a file of its own as well, with all of its tracks after its fader and devices; theirs are what goes into it
    auto heard = [&](int s, const HeadM &m) { auto g = m.out >= 0 ? p.heads.find(m.out) : p.heads.end(); const bool in = g != p.heads.end(); const auto its = [&](uint32_t bits, int k) { return k < USERHEADS && bits >> k & 1; }; if (m.mute || m.off || its(five.hushed, s) || (in && (g->second.mute || g->second.off))) return false; const bool has = m.type != T_GROUP || std::any_of(p.heads.begin(), p.heads.end(), [&](auto &q) { return q.second.out == s && !its(five.hushed, q.first); }); return has && (!solo || m.solo || its(five.alone, s) || (in && g->second.solo) || (m.type == T_GROUP && std::any_of(p.heads.begin(), p.heads.end(), [&](auto &q) { return q.second.out == s && (q.second.solo || its(five.alone, q.first)); }))); };
    if (tracks) for (auto &[s, m] : p.heads) if (s != H_GLITCH && s != H_OUT && m.type != T_NERVE && (s >= USERHEADS || heard(s, m))) { Bounce::Out o; o.slot = s; o.name = safe(m.name); q->out.push_back(o); }
    q->title = nm;
  }
  restPlain(p, what, regions);
  if (q->tail == TL_WRAP) { p.cyc = true; p.c0 = q->a; p.c1 = q->b; } else p.cyc = false; if (look) return look(q.get(), "");
  const bool many = !regions && q->out.size() > 1, kept = regions && (place || I(j[@"lib"], 1)); std::string dir = kept ? lib.root + "/Bounces" : music; [NSFileManager.defaultManager createDirectoryAtPath:N(dir) withIntermediateDirectories:YES attributes:nil error:nil]; if (many) { dir = freeName(dir, q->title, ""); [NSFileManager.defaultManager createDirectoryAtPath:N(dir) withIntermediateDirectories:YES attributes:nil error:nil]; q->made = {dir}; } else if (NSString *d = j[@"dir"]; [d isKindOfClass:NSString.class] && d.length && !kept) { if (const double z = D(j[@"set"]); versionsTo.second.empty() || versionsTo.first != z) versionsTo = {z, freeName(music, fitted(U(d)), "")}; dir = versionsTo.second; [NSFileManager.defaultManager createDirectoryAtPath:N(dir) withIntermediateDirectories:YES attributes:nil error:nil]; q->made = {dir}; }
  { std::set<std::string> taken; for (auto &o : q->out) { std::string f = freeName(dir, o.name, ".wav"); for (int k = 2; taken.count(sameFile(f)); k++) f = freeName(dir, o.name + " " + std::to_string(k), ".wav"); taken.insert(sameFile(f)); o.path = f; o.ear = std::make_shared<Loud>(e->sr); } }
  q->e = shadow(p, need, *q); if (q->way) { const Project w = p.along(q->about); q->steps = p.paced() ? w.framesOn(0, w.total(), e->sr) : q->frames(w.total()); q->goes = w.total(); } bouncing = q; tell(@{@"t": @"bounce", @"p": @0, @"tag": @(tag)}); const bool copy = keep && !regions;
  q->then = [this, place, regions, many, dir, copy, kept, tag](Bounce &z) {
    if (!z.ok) { if (!z.err.empty()) toast(z.err, true); tell(@{@"t": @"bounced", @"ok": @NO, @"tag": @(tag)}); z.tidy(); return; }
    int n = 0; long over = 0; std::vector<Bounce::Out> got; for (auto &o : z.out) { if (o.peak < 1e-4f && (z.out.size() > 1 || regions)) { unlink(o.path.c_str()); continue; } n++; if (z.bits != 32) over += o.over; got.push_back(o); }
    bool laid = copy && !many; if (laid) { const std::string to = lib.root + "/Bounces"; [NSFileManager.defaultManager createDirectoryAtPath:N(to) withIntermediateDirectories:YES attributes:nil error:nil]; for (auto &o : got) { const std::string f = o.path.substr(o.path.rfind('/') + 1); laid &= (bool)[NSFileManager.defaultManager copyItemAtPath:N(o.path) toPath:N(freeName(to, f.substr(0, f.size() - 4), ".wav")) error:nil]; } }
    if (copy || kept) lib.scan(); if (!n) { toast(regions ? "Those regions make no sound, so there is nothing to write" : "It was silent, so nothing was kept", true); tell(@{@"t": @"bounced", @"ok": @NO, @"tag": @(tag)}); z.tidy(); return; }
    const bool placed = place && putBack(z, got); const std::string p0 = many ? dir : got[0].path; tell(@{@"t": @"bounced", @"ok": @YES, @"path": N(p0), @"name": [N(p0) lastPathComponent], @"n": @(n), @"lib": @(kept && !placed), @"place": @(placed), @"copy": @(laid), @"over": @(over > 0), @"mute": @(!regions && std::all_of(got.begin(), got.end(), [](const Bounce::Out &o) { return o.peak < 1e-4f; })), @"tag": @(tag), @"lufs": z.says(got)[0][@"lufs"], @"sec": @((double)got[0].got / z.e->sr), @"files": z.says(got), @"aim": z.aimed.rounds ? z.did() : (id)NSNull.null});
  };
  outAs(j, *q);                              // formats.mm: other formats, or a folder for another DAW
  bounceGo();
}
void Control::bounceGo() { auto q = bouncing; auto ok = alive; dispatch_async(dispatch_get_global_queue(QOS_CLASS_USER_INITIATED, 0), ^{ pthread_setname_np("chimera.bounce"); q->work(); q->over = true; dispatch_async(dispatch_get_main_queue(), ^{ if (!*ok) return; auto z = bouncing; bouncing = nullptr; if (!z) return; z->then(*z); z->e.reset(); Bounce::sweep(z->junk); bounceOn(); }); }); }
void Control::bounceOn() { while (!bouncing && !bounceNext.empty()) { auto [j, from] = bounceNext.front(); bounceNext.erase(bounceNext.begin()); bounceStart(j, from); } }          // the next one that waits, if there is one
void Control::bounceStop() { auto l = std::move(bounceNext); bounceNext.clear(); if (bouncing) bouncing->stop = true; for (auto &x : l) tell(@{@"t": @"bounced", @"ok": @NO, @"tag": @(I(x.first[@"tag"]))}); }
// The bounced audio goes on a track of its own under the one it came from, with that track's settings, and what it was made from falls
// silent. The song may have changed while it worked: the audio goes where its section is now, and what was changed meanwhile isn't touched
bool Control::putBack(Bounce &z, const std::vector<Bounce::Out> &got) {
  if (P.doc != z.p.doc) { toast("Another song is open now. The audio is in your samples, under Bounces", true); return false; }
  std::vector<std::pair<const Bounce::Out *, Project::Mark>> todo; for (auto &o : got) { auto it = P.heads.find(o.slot); const Project::Mark k = z.p.markOf(o.a, false); double n = 0; if (it == P.heads.end() || it->second.type != z.p.heads[o.slot].type || P.startOf(k.uid, &n) < 0 || k.off >= n || it->second.regs != z.p.heads[o.slot].regs) continue; if (laysOut(it->second) && !std::any_of(it->second.clips.begin(), it->second.clips.end(), [&](const ClipM &c) { return o.ids.count(c.id) > 0; })) continue; todo.push_back({&o, k}); }
  if (todo.empty()) { toast("What it was made from is gone. The audio is in your samples, under Bounces", true); return false; }
  if (freeSlot() < 0) { toast("That's the limit: 32 tracks. The audio is in your samples, under Bounces", true); return false; }
  snap(""); for (auto &[o, k] : todo) {
    const int s = freeSlot(); if (s < 0) { toast("That's the limit: 32 tracks. The rest of the audio is in your samples, under Bounces", true); break; } HeadM q = newHead(T_TRACK); const HeadM &m = P.heads[o->slot]; for (int i : {P_LEVEL, P_PAN, P_ECHO, P_SPACE, P_DUCK, P_LOWCUT}) q.par[(size_t)i] = m.par[(size_t)i]; q.bus = m.bus; q.out = m.out; q.heed = m.heed; q.ink = m.ink; q.sign = m.sign; for (auto &r : m.rides) if (!r.dev && (r.par < P_OWN || r.par >= P_BUS)) q.rides.push_back(r); auto lined = [&](int i) { return std::any_of(q.rides.begin(), q.rides.end(), [&](const RideM &r) { return r.on && r.par == i; }); }; q.name = cut(m.name, 30) + " audio"; q.ord = order(o->slot) + .5f; q.mute = m.mute; q.solo = m.solo;
    if (o->e > 0) for (auto [i, v] : {std::pair{P_ECHO, o->echo}, std::pair{P_SPACE, o->space}}) if (const float x = (float)std::sqrt(clampv(v / o->e, 0., 1.)); !lined(i) && std::fabs(x - q.par[(size_t)i]) > .003f) q.par[(size_t)i] = x;                      // what it sent while it played, whatever a section's Space knob, a cable or a node made of it: nothing moves the sends of plain audio
    ClipM c; c.id = nextClip(); c.sec = k.uid; c.at = k.off; c.len = o->b - o->a + o->ring; c.file = Library::plain(o->path.substr(lib.root.size() + 1)); c.name = o->name; c.bpm = z.p.bpm; c.sync = SY_PITCH;
    if (z.p.paced()) {          // The file is as slow or as fast already as the section it comes from: going along with the song's tempo it would be that twice. So it is laid like a recording (ears.mm): at the tempo it has, and left alone if that isn't the same all the way through, its tail with it. The tail is as long as it takes where it lies
      double x = 0, at = 0, v = 0; bool even = true; while (x < 2 * o->ring && z.p.secsOn(o->b, o->b + x) < o->ring * 60 / z.p.bpm - 1e-6) x += .25; c.len = o->b - o->a + x;
      for (auto &y : z.p.sec) { const double n = std::max<int>(1, y.bars) * 4.; if (at < o->a + c.len - 1e-6 && at + n > o->a + 1e-6) { if (v == 0) v = y.tempo; even = even && y.tempo == v && y.tempoEnd == v; } at += n; }
      c.bpm = even ? z.p.bpm * v : (o->b - o->a) * 60 / z.p.secsOn(o->a, o->b); if (!even || c.bpm < 20) c.sync = SY_OFF;
    }
    q.clips.push_back(c); const int from = o->slot, type = m.type;
    if (laysOut(P.heads[from])) { for (auto &x : P.heads[from].clips) if (o->ids.count(x.id)) for (auto &y : o->was) if (x == y) x.mute = true; sendClips(from); }
    for (auto &x : P.sec) { x.letter[s] = 0; if (type != T_TRACK && o->secs.count(x.uid)) for (auto &y : z.p.sec) if (y.uid == x.uid && y.letter[from] == x.letter[from]) { x.letter[from] = -1; if (type == T_OMEN) x.omen &= ~(LEAD_RISER | LEAD_ROLL | LEAD_REV); } } song(); addHead(s, q); aside(s); lastAdded = s; heirTo(from, s); }
  tidyOrder(); tellAll(); if (lastAdded >= 0) tell(@{@"t": @"added", @"slot": @(lastAdded), @"quiet": @1}); return true;
}
// Who dips under a track or listens to it with a device hears the audio of it instead, once nothing is left on the track itself
void Control::heirTo(int from, int to) {
  const HeadM &m = P.heads[from]; if (laysOut(m) ? std::any_of(m.clips.begin(), m.clips.end(), [&](const ClipM &c) { return !c.mute && P.startOf(c.sec) >= 0; }) : std::any_of(P.sec.begin(), P.sec.end(), [&](const Section &z) { return z.letter[from] >= 0; })) return;
  for (auto &[k, q] : P.heads) { if (k != to && Heed::slot(q.heed) == from) { q.heed = Heed::code(to, q.heed >= 64); heed(k); } const HeadM was = q; bool any = false; for (auto &d : q.rack) if (ch::hearing(d) && (int)d.par[(size_t)keyKnob(d.type)] == from) { d.par[(size_t)keyKnob(d.type)] = (float)to; any = true; } if (any) rackTo(k, was, q); }
}
void Control::bounceTick() { if (bouncing && nowS() - bouncing->told > .08) { bouncing->told = nowS(); if (film) return filmTick(); if (!freezing.empty()) return freezeSay(); tell(@{@"t": @"bounce", @"p": @(bouncing->done.load()), @"tag": @(bouncing->tag)}); } }
}  // namespace ch
