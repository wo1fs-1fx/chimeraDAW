// The plug-in effects on a track: up to four of them, on every strip of the desk, whatever they are called and however late they hand the sound back (engine/late.h). The song knows them by their place
// in the list; this thread keeps its own record of which of them are really there (plugged), because the engine's list belongs to the engine.
#import "control.h"
#import "util.h"
#include <algorithm>

namespace ch {
static const char *const FULL = "Four plug-ins fit on one track. Take one off first";
static int up(int n) { return (n + CHUNK - 1) / CHUNK * CHUNK; }
static bool strip(int h, const HeadM &m) { return h != H_GLITCH && m.type != T_NERVE; }          // does it have a sound of its own that something can be done to?

// ---------------------------------------------------------------- as the page and the file see them
// fx: for the page, all of them in order. late: how many frames later the sound comes out of it. lost: it couldn't be opened, or the app runs without plug-ins
void Control::plugsJson(NSMutableDictionary *d, int slot, const HeadM &m) {
  if (!m.insert.sub) return; NSMutableArray *a = [NSMutableArray new]; const auto here = plugged.find(slot); const auto all = plugsOf(m); for (size_t i = 0; i < all.size() && i < MAXINS; i++) { AuInsert *x = here == plugged.end() ? nullptr : here->second[i]; NSMutableDictionary *q = [auJson(all[i].au, false) mutableCopy]; q[@"on"] = @(!all[i].off); q[@"late"] = @(x ? (int)x->a->lag : 0); q[@"lost"] = @(x == nullptr); [a addObject:q]; } d[@"fx"] = a;
}
// In the file the first one is where the only one used to be. The others, and that one of them is switched off, are only written if there is something to write
void Control::plugsFile(NSMutableDictionary *d, const HeadM &m) {
  [d removeObjectForKey:@"fx"]; if (!m.insert.sub) return; d[@"insert"] = auJson(m.insert, true); if (m.insertOff) d[@"insertOff"] = @1; if (m.plugs.empty()) return;
  NSMutableArray *a = [NSMutableArray new]; for (auto &x : m.plugs) { NSMutableDictionary *q = [auJson(x.au, true) mutableCopy]; if (x.off) q[@"off"] = @1; [a addObject:q]; } d[@"plugs"] = a;
}
void Control::readPlugs(HeadM &m, NSDictionary *d) {
  m.insertOff = m.insert.sub && I(d[@"insertOff"]); m.plugs.clear(); if (m.insert.sub) for (id x in A(d[@"plugs"])) if (m.plugs.size() < MAXINS - 1) if (PluginInfo i = auFrom(O(x)); i.sub) m.plugs.push_back({std::move(i), (bool)I(O(x)[@"off"])}); int n = 0; m.insert.tag = m.insert.sub ? ++n : 0; for (auto &x : m.plugs) x.au.tag = ++n;
}

// ---------------------------------------------------------------- putting them there
AuInsert *Control::makeInsert(const PluginInfo &i) { AuInst *a = load(i); if (!a) return nullptr; auto *x = new AuInsert(a); x->info = i; x->late(a->lag); return x; }
// Everything the song says is on a track, before anybody hears that track. One that won't open leaves its place empty, and is still there in the song: on another Mac it may open. mine: it is a track of the song you hear, so the windows will ask for it
void Control::plugsOn(int slot, Head *h, HeadM &m, bool mine) {
  std::array<AuInsert *, MAXINS> here{}; if (!noPlugins && m.insert.sub) { const auto all = plugsOf(m); for (size_t i = 0; i < all.size() && i < MAXINS; i++) if (AuInsert *x = makeInsert(all[i].au)) { x->on = !all[i].off; x->mix = x->on; if (slot >= USERHEADS) x->in = !x->lag; delete h->ins[i]; h->ins[i] = here[i] = x; } } if (mine) plugged[slot] = here;
}
// To the engine, or to a track that is still waiting for its seat: that one is ours, and nobody hears it yet
void Control::plugSend(int slot, const Cmd &c) {
  const auto w = waiting.find(slot); if (w == waiting.end()) { send(c); return; } Head &h = *w->second; Insert **p = h.ins; const int b = c.b;
  if (c.type == C_INSERT) { if (c.c == 1) { delete p[MAXINS - 1]; std::move_backward(p + b, p + MAXINS - 1, p + MAXINS); } else delete p[b]; p[b] = (Insert *)c.p; }
  else if (c.c == PG_ON) { if (p[b]) { p[b]->on = c.v > .5f; p[b]->mix = p[b]->on; } }
  else if (c.c == PG_LATE) { delete (Thing *)c.p; if (p[b]) p[b]->late((int)c.v); }
  else if (c.c == PG_OUT) { delete p[b]; std::move(p + b + 1, p + MAXINS, p + b); p[MAXINS - 1] = nullptr; }
  else if (c.c == PG_ORDER) { Insert *was[MAXINS]; std::copy(p, p + MAXINS, was); for (int i = 0; i < MAXINS; i++) p[i] = was[(int)c.v >> 2 * i & 3]; }
}
static Cmd fx(int slot, int i, int what, float v = 0) { Cmd c = cmd(C_PLUG, slot, i, what, v); c.p = nullptr; return c; }

// From what was on a track to what is to be on it (an edit, Undo, another song): what is on both keeps playing, and at the most changes its place
void Control::plugsFit(int s, const HeadM &was, const HeadM &now) {
  if (was.insert == now.insert && was.insertOff == now.insertOff && was.plugs == now.plugs) return; const auto a = plugsOf(was), b = plugsOf(now); if (noPlugins) return; auto &live = plugged[s]; const size_t n = std::min<size_t>(b.size(), MAXINS), was_ = std::min<size_t>(a.size(), MAXINS);
  std::vector<int> from(n, -1); std::vector<bool> used(was_, false); for (int round = 0; round < 2; round++) for (size_t i = 0; i < n; i++) for (size_t k = 0; k < was_ && from[i] < 0; k++) { const PluginInfo &x = a[k].au, &y = b[i].au; if (!used[k] && (round || x.tag == y.tag) && x.sub == y.sub && x.man == y.man && x.preset == y.preset && x.state == y.state) { from[i] = (int)k; used[k] = true; } }
  std::vector<bool> off; for (int k = (int)was_; k-- > 0;) if (!used[(size_t)k]) { plugSend(s, fx(s, k, PG_OUT)); std::move(live.begin() + k + 1, live.end(), live.begin() + k); live.back() = nullptr; for (int &f : from) if (f > k) f--; }
  std::vector<int> stay; for (size_t i = 0; i < n; i++) if (from[i] >= 0) stay.push_back(from[i]); std::vector<bool> sleeps((size_t)MAXINS, false); { size_t q = 0; for (size_t k = 0; k < was_; k++) if (used[k]) sleeps[q++] = a[k].off; }
  if (!std::is_sorted(stay.begin(), stay.end())) { int code = 0; const auto old = live; const auto slept = sleeps; for (int i = 0; i < MAXINS; i++) { const int k = i < (int)stay.size() ? stay[(size_t)i] : i; code |= k << 2 * i; live[(size_t)i] = old[(size_t)k]; sleeps[(size_t)i] = slept[(size_t)k]; } plugSend(s, fx(s, 0, PG_ORDER, (float)code)); }
  for (size_t i = 0; i < n; i++) if (from[i] < 0) { AuInsert *x = makeInsert(b[i].au); if (x) { x->on = !b[i].off; } std::move_backward(live.begin() + (long)i, live.end() - 1, live.end()); live[i] = x; sleeps.insert(sleeps.begin() + (long)i, b[i].off); makeRoom(); Cmd c = cmd(C_INSERT, s, (int)i, 1); c.p = (Insert *)x; plugSend(s, c); } else if (sleeps[i] != b[i].off) plugSend(s, fx(s, (int)i, PG_ON, !b[i].off));
  makeRoom(); rewindow(s);
}

// ---------------------------------------------------------------- everybody waits for the late ones
// How late the mix is with everything that is on now, by the same sum as the engine's own (Engine::reckon). of: how late the plug-ins on a strip make it, bare: how late an instrument is
static int sum(const Project &p, const std::function<int(int)> &of, const std::function<int(int)> &bare) {
  int b = 0, most = 0; for (auto &[s, m] : p.heads) if (s < USERHEADS) { if (m.type == T_PLUGIN) b = std::max(b, up(bare(s))); most = std::max(most, up(of(s)) + (m.out >= 0 ? up(of(m.out)) : 0)); } return b + most + std::max(up(of(H_A)), up(of(H_B))) + up(of(H_ECHO)) + up(of(H_SPACE)) + up(of(H_OUT));
}
int Control::plugNeed() { return sum(P, [this](int s) { int n = 0; if (auto i = plugged.find(s); i != plugged.end()) for (const AuInsert *x : i->second) if (x) n += x->a->lag; return n; }, [this](int s) { PluginHead *h = plug(s); AuInst *a = h ? h->shown.load() : nullptr; return a ? (int)a->lag : 0; }); }
int Control::waitsFor(const Project &p, const std::map<int, const Head *> &on) { return sum(p, [&](int s) { const auto i = on.find(s); return i != on.end() && i->second ? i->second->slows(true) : 0; }, [&](int s) { const auto i = on.find(s); return i != on.end() && i->second ? i->second->slow() : 0; }); }          // the same for a song that is being got ready on an engine of its own
// The desk remembers as far back as it is late. That costs memory, so it only does if something is
void Control::makeRoom() {
  const int need = plugNeed(); if (!need) { if (waitRoom) { waitRoom = 0; Cmd c = cmd(C_BEHIND); c.p = nullptr; send(c); } return; } if (need <= waitRoom) return; auto *b = new Behind(std::max(8192, need * 3 / 2)); waitRoom = b->most(); Cmd c = cmd(C_BEHIND); c.p = (Thing *)b; send(c);
}
// Sixty times a second: has one of them become slower, or quicker? Some do when a knob of theirs is turned
void Control::plugTick() {
  for (auto &[s, l] : plugged) for (int i = 0; i < MAXINS; i++) if (AuInsert *x = l[(size_t)i]; x && x->a->stirred.exchange(false)) { const int was = x->a->lag; if (x->a->readLag(e->sr) == was) continue; makeRoom(); Cmd c = fx(s, i, PG_LATE, (float)(int)x->a->lag); if (x->a->lag) { auto *r = new Room; r->w.room(x->a->lag + 2 * MAXF); c.p = (Thing *)r; } plugSend(s, c); tellHead(s); }
  for (auto &[s, m] : P.heads) if (m.type == T_PLUGIN) if (PluginHead *h = plug(s)) if (AuInst *a = h->shown.load(); a && a->stirred.exchange(false)) { a->readLag(e->sr); makeRoom(); }
}
// How long after it was made a sound is heard: the way to the speakers, and what the whole song waits for a plug-in
double Control::lateness() const { return outLatency + e->view.waits.load(std::memory_order_relaxed) / e->sr; }

// ---------------------------------------------------------------- what somebody does with them
// c: insert. i: which of them; as many as there are: one more. au: it comes there (null: away with the one that is there). on: it is switched on or off. to: it goes to that place
bool Control::plugDo(NSDictionary *j, int h, HeadM &m) {
  if (!strip(h, m)) return false; const int n = std::min(MAXINS, (int)plugsOf(m).size()), i = clampv(I(j[@"i"]), 0, n); const bool comes = [j[@"au"] isKindOfClass:NSDictionary.class]; if (comes && noPlugins) { toast("The app is running without plug-ins", true); return false; } if (comes && i >= MAXINS) { toast(FULL, true); return false; } if (!comes && i >= n) return false;
  capture(); auto l = plugsOf(m); if (j[@"to"]) { const int to = clampv(I(j[@"to"]), 0, n - 1); if (to == i) return false; PlugM x = l[(size_t)i]; l.erase(l.begin() + i); l.insert(l.begin() + to, x); } else if (j[@"on"]) { const bool off = !I(j[@"on"]); if (l[(size_t)i].off == off) return false; l[(size_t)i].off = off; } else if (!comes) l.erase(l.begin() + i);
  else {                                       // it is opened before anything else is touched: if it won't, everything stays as it was
    PluginInfo a = auFrom(j[@"au"]); a.tag = ++plugTags; AuInsert *x = makeInsert(a); if (!x) return false; if (a.presetName.empty()) a.presetName = x->a->presetName; snap(""); auto &live = plugged[h]; const bool there = i < n; x->info = a; live[(size_t)i] = x; makeRoom(); Cmd c = cmd(C_INSERT, h, i, 0); c.p = (Insert *)x; plugSend(h, c); if (there) l[(size_t)i] = {a, false}; else l.push_back({a, false}); plugsTo(m, l); makeRoom(); rewindow(h); mark(); return true;
  }
  snap(""); HeadM was; was.insert = m.insert; was.insertOff = m.insertOff; was.plugs = m.plugs; plugsTo(m, l); plugsFit(h, was, m); mark(); return true;
}
// The windows of a track's plug-ins go by their place on it. After that has changed, each is found again by what it shows; one that shows something that isn't there any more closes
void Control::rewindow(int slot) {
  std::vector<std::pair<NSWindow *, AuInst *>> open; for (int i = 1; i <= MAXINS; i++) if (auto w = windows.find(slot + 100 * i); w != windows.end()) { open.push_back({w->second, windowFor[w->first]}); windowFor.erase(w->first); windows.erase(w); }
  const auto here = plugged.find(slot); for (auto &[w, a] : open) { int at = -1; if (here != plugged.end()) for (int i = 0; i < MAXINS; i++) if (here->second[(size_t)i] && here->second[(size_t)i]->a == a) at = i; if (at < 0) { [w close]; continue; } windows[slot + 100 * (at + 1)] = w; windowFor[slot + 100 * (at + 1)] = a; }
}
}  // namespace ch
