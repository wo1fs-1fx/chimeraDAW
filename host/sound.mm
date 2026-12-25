// Control, continued: recording sound. Which tracks are armed, how their inputs are doing, and where what was recorded is laid down. The inputs themselves, and how it gets onto the disk, are in ears.mm.
//
// Which input a track records belongs to the song. That it is armed does not: it is never saved, and no song, no step of Undo and no start of
// the app opens a microphone. Only a hand on a red button does.
#import "control.h"
#import "forge.h"
#import "regions.h"
#import "util.h"

namespace ch {
// ---------------------------------------------------------------- which input
// Written as [the device's own name tag, its first channel, one or two of them], and only if it isn't the first channel of the input the Mac is set to
void inTo(NSMutableDictionary *d, const HeadM &m) { if (!(m.in == InM())) d[@"in"] = @[N(m.in.uid), @(m.in.a), @(m.in.n)]; }
void inFrom(HeadM &m, id a) { NSArray *q = A(a); m.in = InM(); if (q.count < 3) return; m.in.uid = cut(U(q[0]), 200); m.in.a = clampv(I(q[1]), 0, Mic::MOST - 1); m.in.n = clampv(I(q[2], 1), 1, 2); }
// What devices are called is kept on this Mac, not in the song: they are often called after a person. So a song can still say which one it misses
static NSString *shelf(const std::string &support) { return N(support + "/inputs.json"); }
void Control::soundOpen() {
  if (NSDictionary *j = O([NSJSONSerialization JSONObjectWithData:[NSData dataWithContentsOfFile:shelf(support)] ?: NSData.data options:0 error:nil]); j.count) { for (NSString *k in O(j[@"names"])) earNames[U(k)] = cut(U(j[@"names"][k]), 80); shift = clampv(D(j[@"shift"]), -200., 200.); if (NSDictionary *k = O(j[@"keep"]); k.count) keepHow = {clampv(I(k[@"bars"], 8), 1, 256), clampv(I(k[@"to"]), 0, (int)KP_FILE), I(k[@"one"]) != 0}; }
  ears.news = [this] { inputsDue = true; }; ears.took = [this] { soundTook(); }; ears.open(e, lib.root, support); auto was = lib.known; lib.known = [this, was](const std::string &f, std::string &k, double &b) { if (was && was(f, k, b)) return true; std::lock_guard<std::mutex> g(sungM); auto i = sungAt.find(f); if (i == sungAt.end()) return false; k.clear(); b = i->second; return true; };          // the tempo of what was recorded here needn't be guessed
  memory.since = &ears.since; memory.open(e);
}
void Control::soundKeep() { if (support.empty()) return; NSMutableDictionary *n = [NSMutableDictionary new]; for (auto &[u, s] : earNames) n[N(u)] = N(s); [[NSJSONSerialization dataWithJSONObject:@{@"names": n, @"shift": @(shift), @"keep": keepJson()} options:0 error:nil] writeToFile:shelf(support) atomically:YES]; }
NSArray *Control::armsJson() { NSMutableArray *a = [NSMutableArray new]; for (auto &[s, x] : arms) { auto k = x.st == AR_OPEN ? ears.get(x.uid) : nullptr; [a addObject:@{@"h": @(s), @"st": @(x.st), @"why": N(x.why), @"name": N(k ? k->name : earNames[x.uid]), @"ch": @(k ? k->ch : 0), @"sr": @(k ? k->sr : 0), @"late": @(k ? k->late : 0), @"air": @(k && k->air), @"mon": @(x.mon)}]; } return a; }
NSDictionary *Control::soundJson() { NSMutableDictionary *n = [NSMutableDictionary new]; for (auto &[u, s] : earNames) n[N(u)] = N(s); return @{@"arms": armsJson(), @"names": n, @"shift": @(shift), @"rolling": @(rolled), @"alone": @[@(P.alone.clip), @(P.alone.take)], @"keep": keepJson(), @"look": @(chosenClip)}; }
void Control::tellArms() { tell(@{@"t": @"arms", @"list": armsJson()}); }
// What there is to choose from. Asked for when somebody opens the list, and told again when something is plugged in or pulled out while anybody has asked
void Control::tellInputs() {
  NSMutableArray *a = [NSMutableArray new]; bool anew = false; for (auto &i : ears.list()) { anew |= earNames[i.uid] != i.name; earNames[i.uid] = i.name; if (i.main) { anew |= earNames[""] != i.name; earNames[""] = i.name; } [a addObject:@{@"uid": N(i.uid), @"name": N(i.name), @"ch": @(i.ch), @"sr": @(i.sr), @"main": @(i.main), @"air": @(i.air)}]; } if (anew) soundKeep(); tell(@{@"t": @"inputs", @"list": a});
}

// ---------------------------------------------------------------- the red button
void Control::armTo(int h, bool on) {
  auto i = P.heads.find(h); if (!on || i == P.heads.end() || i->second.type != T_TRACK) { arms.erase(h); if (pend.on && arms.empty()) pend = Pend(); soundMics(); tellArms(); return; }
  if (auto a = arms.find(h); a != arms.end() && a->second.st == AR_GONE) ears.leave(a->second.uid);          /* what doesn't answer any more is closed first, and opened anew */ if (restSays(h, "arm")) return tellArms();          // it plays from its frozen sound, or not at all: nothing could be sung into it
  Arm &x = arms[h]; const bool heard = x.mon || (mons.count(h) && armDoc == P.doc && ears.speaks().phones > 0); x = Arm(); x.mon = heard; x.uid = i->second.in.uid; armDoc = P.doc; const int ok = ears.allowed(); auto live = alive; if (ok > 0) { earFor(x.uid); tellArms(); return; }
  if (ok < 0) { arms.erase(h); pend = Pend(); tellArms(); tell(@{@"t": @"mic", @"no": @1, @"own": @(ownAsks)}); return; }          // macOS has said no, or somebody once did: the window says where that can be changed
  x.st = AR_ASKING; pend = Pend(); tellArms(); ears.ask([this, live](bool yes) { if (!*live) return; std::set<std::string> v; bool any = false; for (auto a = arms.begin(); a != arms.end();) { if (a->second.st != AR_ASKING) { ++a; continue; } any = true; if (yes) { a->second.st = AR_OPENING; v.insert(a->second.uid); ++a; } else a = arms.erase(a); } for (auto &u : v) earFor(u); tellArms(); if (any && !yes) tell(@{@"t": @"mic", @"no": @1, @"own": @(ownAsks)}); });
}
void Control::earFor(const std::string &uid) { auto live = alive; ears.want(uid, [this, live, uid](std::shared_ptr<Mic> k, std::string err) { if (!*live) return; if (k && earNames[uid] != k->name) { earNames[uid] = k->name; soundKeep(); } for (auto &[s, x] : arms) if (x.uid == uid && x.st != AR_ASKING) { x.st = k ? AR_OPEN : AR_GONE; x.why = err; } if (!k) toast(err, true); soundMics(); tellArms(); }); }
// An input nobody needs any more is closed at once, and the little light of macOS goes out
void Control::soundMics() { for (auto &u : ears.opened()) if (std::none_of(arms.begin(), arms.end(), [&](const auto &x) { return x.second.uid == u; })) ears.leave(u); }

bool Control::soundDo(NSDictionary *j, const std::string &c, int h, HeadM *m) {
  if (c == "arm" || c == "monitor") ownAsks = I(j[@"own"]);
  if (c == "arm") { if (I(j[@"clear"])) { if (auto a = arms.find(h); a != arms.end()) a->second.over = false; } else if (h < 0) { arms.clear(); pend = Pend(); soundMics(); tellArms(); } else if (m && m->type == T_TRACK && h < USERHEADS) { const int on = I(j[@"on"], !arms.count(h)); const auto a = arms.find(h); if (on > 1 && a != arms.end() && !ears.here(a->second.uid)) toast("That input isn't plugged in, so the red button of " + m->name + " is out again", true), armTo(h, false); else armTo(h, on); } }          // on: 2 is a hand on the button of one that hears nothing any more: once more if it is there again, and otherwise not at all
  else if (c == "input" && m && m->type == T_TRACK) { InM n = m->in; if (j[@"uid"]) n.uid = cut(U(j[@"uid"]), 200); n.a = clampv(I(j[@"a"], n.a), 0, Mic::MOST - 1); n.n = clampv(I(j[@"n"], n.n), 1, 2); if (n == m->in) return true; snap(""); const bool other = n.uid != m->in.uid; m->in = n; mark(); tellHead(h); if (other && arms.count(h)) armTo(h, true); }
  else if (c == "monitor") { if (m && m->type == T_TRACK && h < USERHEADS) monDo(h, I(j[@"on"], 1), I(j[@"sure"])); }
  else if (c == "inputs") { inputsAsked = true; tellInputs(); } else if (c == "micSettings") Ears::settings();
  else if (c == "shift") { shift = clampv(D(j[@"v"]), -200., 200.); soundKeep(); tell(@{@"t": @"shift", @"v": @(shift)}); } else if (c == "keep") keepDo(j);
  else return false; return true;
}

// ---------------------------------------------------------------- recording
// The record button was pressed. With nothing armed, the chosen audio track is. True: it has to wait, for the input is not open yet, and starts by itself as soon as it is
bool Control::soundWait(NSDictionary *j) {
  const int it = I(j[@"h"], selected);          // the one that is chosen in the window it was pressed in
  if (auto i = P.heads.find(it); arms.empty() && i != P.heads.end() && i->second.type == T_TRACK && it < USERHEADS) { armTo(it, true); if (arms.empty()) return true; }
  bool wait = false, asks = false; for (auto &[s, x] : arms) { wait |= x.st == AR_OPENING; asks |= x.st == AR_ASKING; } if (asks) return true; if (!wait) return false; pend = {true, D(j[@"at"], -1), nowS()}; return true;
}
bool Control::soundRoll() {
  std::vector<std::shared_ptr<Spool>> v; std::string dead; const double now = hostS(), from = running ? ears.songAt(now) : (double)e->clock(); NSMutableArray *secs = [NSMutableArray new]; for (auto &s : P.sec) [secs addObject:@(s.uid)];
  for (auto &[s, x] : arms) { auto k = x.st == AR_OPEN ? ears.get(x.uid) : nullptr; auto i = P.heads.find(s); if (i == P.heads.end()) continue; if (!k) { if (dead.empty()) dead = i->second.name + " can't be recorded. " + (x.why.empty() ? "Its input isn't open yet" : x.why); continue; } auto q = std::make_shared<Spool>(); q->slot = s; q->doc = P.doc; q->mic = k; q->a = i->second.in.a; q->n = i->second.in.n; q->title = P.title; q->name = i->second.name; q->sung = from; q->said = @{@"path": N(P.file), @"title": N(P.title), @"track": N(i->second.name), @"secs": secs}; v.push_back(q); }
  if (!dead.empty()) toast(dead, true); if (v.empty()) { auto i = P.heads.find(selected); return dead.empty() || i == P.heads.end() || i->second.type != T_TRACK; } if (ears.free(lib.root) < 200e6) { toast("There is hardly any room left on the disk. Make some, and then it can be recorded", true); return false; }
  std::string err; if (!ears.start(v, err)) { toast(err, true); return false; } if (!rolled) rollers.clear(); rolled = true; for (auto &q : v) rollers.insert(q->slot); save(support + "/autosave.chimeradaw"); return true;          // the song is put away as it is now: should the app end in the middle of this, what was recorded finds its track again
}
void Control::soundOff() { pend = Pend(); if (ears.rolling()) ears.end(hostS()); }          // what counts is what was heard until now. What is still on its way from the input comes in
// Another song is about to take the place of this one: what has been recorded until now is laid onto its tracks before it goes, so that it is in the copy that is kept of it, and Undo finds it there
void Control::soundCut() { if (!ears.rolling()) return; ears.end(hostS()); ears.finish(3); for (auto &t : ears.pull()) tooks.push_back(t); while (!tooks.empty()) soundLay(); rolled = false; }
static int firstRoll(const std::vector<Caught> &v) { int r = INT_MAX; for (auto &t : v) r = std::min(r, t.roll); return r; }
void Control::soundTook() { for (auto &t : ears.pull()) tooks.push_back(t); bool early = false; while (!tooks.empty()) { const int r = firstRoll(tooks); if (ears.rolling(r)) return; for (auto &t : tooks) early |= t.roll == r && !t.why.empty(); soundLay(); } if (auto i = P.heads.find(selected); early && taking && !counting && !ears.rolling() && i != P.heads.end() && i->second.type == T_TRACK) takeOff(); }          // what was sung on several tracks at once is laid down at once, in one step of Undo. What was sung before that, and wasn't ready when the red button was pressed again, has a step of its own, and doesn't wait for the next one to end. If it ended by itself (the plug, the disk) and there is nothing left to record, the red button goes out

// Where it belongs: the section it began in, as far into it as it was; or, if that is gone, the same place on the line. hasPlace: no, if the song ends before that by now. At its last moment nobody would see it, and hear a click. later: Recording Offset, in seconds
static bool hasPlace(const Project &p, const Pass &x) { double n = 0; return (p.startOf(x.uid, &n) >= 0 && x.at < n - 1e-6) || x.p < p.total() - 1. / 32; }
static ClipM clipOf(const Project &p, const Caught &t, const Pass &x, double later) {
  ClipM c; c.file = t.file; c.name = t.name; c.sec = x.uid; c.at = x.at; c.len = x.len; c.bpm = clampv(x.bpm, 20., 999.); c.off = x.off - later; c.sync = x.even ? SY_PITCH : SY_OFF; double n = 0; const double a = p.startOf(c.sec, &n); if (a < 0 || c.at >= n - 1e-6) c = clipAt(p, c, x.p); if (c.off < 0) { const double d = -c.off * c.bpm / 60; if (d < c.len - 1. / 32) { c = clipAt(p, c, std::max(0., clipStart(p, c)) + d); c.len -= d; } c.off = 0; } if (x.soft) c.fin = c.fout = std::min(c.len / 4, .004 * c.bpm / 60); return c;
}
// What has been recorded, in the pieces of it that lie over no region that is locked
static std::vector<ClipM> roundLocks(const Project &p, const std::vector<ClipM> &l, const ClipM &c) {
  const double a = clipStart(p, c), b = a + c.len; std::vector<ClipM> o; for (auto [i, j] : openIn(p, l, a, b)) { if (j - i < 1. / 32) continue; ClipM q = c; if (j < b - 1e-6) q = clipSplit(p, q, j - a).front(); if (i > a + 1e-6) q = clipSplit(p, q, i - a).back(); q.id = o.empty() ? c.id : 0; o.push_back(q); } return o;
}
int Control::soundLay() {          // how many of them have no track any more
  std::vector<Caught> v, rest; const int roll = firstRoll(tooks); for (auto &t : tooks) (t.roll == roll ? v : rest).push_back(t); tooks.swap(rest); rolled = !tooks.empty() || ears.rolling(); const std::set<int> out = strays; if (!rolled) strays.clear(); if (v.empty()) return 0; std::stable_sort(v.begin(), v.end(), [&](const Caught &a, const Caught &b) { return std::make_pair(order(a.slot), a.slot) < std::make_pair(order(b.slot), b.slot); }); /* as the tracks lie on the screen, and not whichever file was ready first: the first of them is the one that is named, and whose takes open */ { std::lock_guard<std::mutex> g(sungM); for (auto &t : v) if (!t.file.empty() && !t.pass.empty() && t.pass[0].even) sungAt[t.file] = t.pass[0].bpm; } lib.scan(); bool any = false, saved = false; int homeless = 0; std::set<int> did; NSMutableArray *said = [NSMutableArray new];
  for (auto &t : v) {
    saved |= t.saved; auto i = P.heads.find(t.slot); bool mine = i != P.heads.end() && i->second.type == T_TRACK && (t.saved ? U(t.said[@"title"]) == P.title && U(t.said[@"path"]) == P.file && U(t.said[@"track"]) == i->second.name : t.doc == P.doc && !out.count(t.slot)), there = false;
    if (t.file.empty() && t.why.empty()) t.why = "lost"; if (!t.file.empty() && t.pass.empty() && !t.saved && !t.deaf) { if (t.sec < 30) unlink((lib.root + "/" + t.file).c_str()); /* it was called off while it counted: the song never ran, and there are a few seconds of nothing */ continue; }
    if (mine) for (auto &c : i->second.clips) if (c.file == t.file || (c.tk && c.tk->has(t.file))) mine = false, there = any = true;          /* it is there already: the app ended after it was laid down */ NSMutableArray *ids = [NSMutableArray new]; int takes = 0, left = 0; bool round = false;
    if (mine && !t.file.empty() && !t.pass.empty()) { std::vector<ClipM> now; const std::vector<ClipM> then = i->second.clips; for (auto &x : t.pass) if (hasPlace(P, x)) now.push_back(clipOf(P, t, x, shift / 1000)); else if (t.why.empty()) t.why = "part"; if (!now.empty()) { HeadM &m = i->second; std::vector<ClipM> put; double all = 0, laid = 0; for (auto &whole : layTakes(P, m.clips, now, &left)) { all += whole.len; for (auto &c : roundLocks(P, m.clips, whole)) laid += c.len, put.push_back(c); } round = laid < all - 1. / 32; if (put.empty()) { t.why = "locked"; left = 0; round = false; } /* nothing is changed then, so there is nothing to undo. The file stays in the samples */ else if (did.empty()) snap(""); int id = nextClip(); for (auto &c : put) { const double a = clipStart(P, c); m.clips = clipCarve(P, m.clips, a, a + c.len); if (c.id <= 0) c.id = id++; m.clips.push_back(c); [ids addObject:@(c.id)]; if (c.tk) takes = std::max(takes, (int)c.tk->all.size()); } if (!put.empty()) { for (auto &c : m.clips) if (c.id <= 0) c.id = id++; crossSettle(P, then, m.clips); did.insert(t.slot); any = true; } } } else if (!mine && !there && !t.file.empty()) homeless++;
    [said addObject:@{@"h": @(t.slot), @"ids": ids, @"n": N(t.name), @"f": N(t.file.empty() ? "" : Library::idOf(t.file)), @"why": N(t.why.empty() && t.deaf ? "place" : t.why), @"over": @(t.clipped), @"gaps": @(t.gaps), @"sec": @(t.sec), @"saved": @(t.saved), @"takes": @(takes), @"left": @(left), @"round": @(round)}];
  }
  for (int s : did) { sendClips(s); tellHead(s); } if (!did.empty()) past.back().did.what = "Recorded " + (did.size() == 1 ? P.heads[*did.begin()].name : std::to_string(did.size()) + " tracks"); if (!did.empty()) mark(); if (!(any || homeless) || save(support + "/autosave.chimeradaw")) Ears::safeNow(v); else owed.insert(owed.end(), v.begin(), v.end());          /* if the song couldn't be written, what was put down about them stays until it is (save) */ tell(@{@"t": @"took", @"list": said, @"homeless": @(homeless), @"more": @(rolled)}); return homeless;
}
// The app ended in the middle of a recording the last time. It is brought back as soon as the song it belongs to is open again
void Control::soundBack() {
  for (auto &t : ears.found()) tooks.push_back(t); if (tooks.empty()) return; const std::vector<Caught> v = tooks; const size_t was = past.size(); const int out = soundLay(); const std::string who = v.size() == 1 ? "“" + v[0].name + "”" : std::to_string(v.size()) + " recordings"; if (!notice.empty()) notice += " ";
  notice += "The app ended while something was being recorded. It is all there: " + who + (past.size() > was ? (v.size() == 1 ? " lies on its track again" : " lie on their tracks again") : (v.size() == 1 ? " is in your samples, in the folder Recordings" : " are in your samples, in the folder Recordings")) + (past.size() > was && out ? ", or are in your samples, in the folder Recordings, if their track isn't there any more" : "") + ".";
}
void Control::soundQuit() { ears.end(hostS()); ears.finish(6); for (auto &t : ears.pull()) tooks.push_back(t); while (!tooks.empty()) soundLay(); arms.clear(); keepQuit(); ears.close(); }          // what is not finished by then is found the next time

// Sixty times a second
void Control::soundTick() {
  compTick(); if (!keeps.empty()) keepTick();
  if (armDoc != P.doc) { mons.clear(); if (!arms.empty()) { arms.clear(); pend = Pend(); soundMics(); tellArms(); } armDoc = P.doc; }          // another song: nothing in it is armed
  bool gone = false; for (auto a = arms.begin(); a != arms.end();) { auto i = P.heads.find(a->first); if (i == P.heads.end() || i->second.type != T_TRACK) { a = arms.erase(a); gone = true; } else if (i->second.in.uid != a->second.uid && a->second.st != AR_ASKING) { const int h = a->first; ++a; armTo(h, true); gone = true; } else ++a; } if (gone) { soundMics(); tellArms(); }
  if (const double t = nowS(); t - earsAt > .25) { earsAt = t; stillTick(); soundMics();          /* one whose track was put out in the middle of a recording: it had to stay open until that was over */ std::map<std::string, std::string> bad; for (auto &[s, x] : arms) if (x.st == AR_OPEN) if (const std::string w = ears.gone(x.uid); !w.empty()) { x.st = AR_GONE; x.why = w; bad[x.uid] = w; } for (auto &[u, w] : bad) toast(w, true); if (!bad.empty()) { tellArms(); inputsDue = true; } if (inputsDue && inputsAsked) tellInputs(); inputsDue = false; }
  if (pend.on) { bool wait = false, open = false; for (auto &[s, x] : arms) { wait |= x.st == AR_OPENING || x.st == AR_ASKING; open |= x.st == AR_OPEN; } if (!wait || nowS() - pend.since > 8) { const Pend q = pend; pend = Pend(); if (open && !taking) handle(nullptr, @{@"c": @"take", @"on": @1, @"at": @(q.at)}); else if (wait) toast("The input still isn't open, so nothing is being recorded. Is another app keeping it to itself?", true); } }
  monTick();
}
// ---------------------------------------------------------------- hearing yourself
// Whoever sings hears themselves on the track that is armed for it, through its devices. It is off until somebody switches it on, and if it isn't headphones that they hear it with, only after they were told what happens then:
// the microphone hears the speakers, and what it hears comes out of them again. sure: 1 they have said it is headphones, 2 they want it anyway
static std::string pairOf(const Speak &o, const InM &in) { return o.uid + "|" + in.uid + "|" + std::to_string(in.a); }
bool Control::monMay(int h, const Speak &o) { auto i = monSaid.find(pairOf(o, P.heads[h].in)); if (o.phones > 0 || (i != monSaid.end() && (i->second == 2 || o.phones < 0))) return true; tell(@{@"t": @"phones", @"h": @(h), @"phones": @(o.phones), @"name": N(o.name), @"own": @(ownAsks)}); return false; }          // no: the window tells them, and asks
void Control::monDo(int h, bool on, int sure) {
  if (!on) { mons.erase(h); if (auto a = arms.find(h); a != arms.end()) a->second.mon = false; tellArms(); return; }
  const Speak o = ears.speaks(); if (sure > 0) monSaid[pairOf(o, P.heads[h].in)] = sure; if (!monMay(h, o)) return; if (!arms.count(h)) armTo(h, true); if (auto a = arms.find(h); a != arms.end()) { mons.insert(h); a->second.mon = true; } tellArms();
}
void Control::monOff(const std::string &why) { bool any = false; for (auto &[s, x] : arms) { any |= x.mon; x.mon = false; } if (!any) return; mons.clear(); toast(why, true); tellArms(); }
// What should be heard is held against what the engine has, sixty times a second. So it makes no difference why something is no longer as it was
void Control::monTick() {
  auto put = [&](int s, Feed *f) { Cmd c = cmd(C_FEED, s, 0); c.p = (Thing *)f; return e->send(c); };
  for (auto i = hears.begin(); i != hears.end();) { auto a = arms.find(i->first); auto h = P.heads.find(i->first); Hear &q = i->second; const bool on = a != arms.end() && h != P.heads.end() && a->second.mon && a->second.st == AR_OPEN && q.mic == ears.get(a->second.uid) && q.a == h->second.in.a && q.n == h->second.in.n; if (on || !put(i->first, nullptr)) ++i; else i = hears.erase(i); }
  for (auto &[s, x] : arms) if (x.mon && x.st == AR_OPEN && !hears.count(s) && P.heads.count(s)) {
    auto k = ears.get(x.uid); if (!k || k->ch < 1) continue; if (hears.empty()) monOut = ears.speaks(); if (!monMay(s, monOut)) { x.mon = false; mons.erase(s); tellArms(); break; } const InM &in = P.heads[s].in; auto said = monSaid.find(pairOf(monOut, in)); auto *f = new Feed; f->keep = k; f->d = k->d.data(); f->cap = k->cap; f->ch = k->ch; f->a = std::min(in.a, k->ch - 1); f->b = std::min(f->a + (in.n > 1), k->ch - 1); f->sr = k->sr; f->w = &k->w; f->last = &k->last; f->step = &k->step; f->same = k->twin; f->guard = monOut.phones < 1; f->sure = said != monSaid.end() && said->second == 1; f->room(MAXF);
    Hear q{k, in.a, in.n, f->say, 0}; if (put(s, f)) hears[s] = q; else delete f;
  }
  uint32_t want = 0; if (rolled) { std::set<int> on; for (auto &q : ears.now()) if (!q->over && q->until > 1e29) on.insert(q->slot); for (int s : rollers) if (on.empty() || on.count(s)) want |= 1u << s; } for (int s = 0; s < USERHEADS && want != taped; s++) if ((want ^ taped) >> s & 1) { Cmd c = cmd(C_FEED, s, 1); c.c = (int16_t)(want >> s & 1); if (!e->send(c)) break; taped ^= 1u << s; }          // what lies on a track is silent while it is recorded, and until the new recording has its place
  if (const double t = nowS(); !hears.empty() && t - monAt > .1) {
    monAt = t; const Speak o = ears.speaks(); if (o.phones < 1 && (o.uid != monOut.uid || o.phones != monOut.phones)) { monOff(monOut.phones > 0 ? "The headphones are gone, so you don't hear yourself any more: the microphone would hear the speakers" : "The sound comes out somewhere else now, so you don't hear yourself any more. Switch it on again if you have headphones on"); return; } if (o.phones > 0) monOut = o;
    const int lag = ears.lagNow(); for (auto &[s, q] : hears) {
      if (q.say->howl) { const std::string who = P.heads.count(s) ? P.heads[s].name : "The track"; mons.erase(s); monSaid.erase(pairOf(monOut, P.heads[s].in)); if (auto a = arms.find(s); a != arms.end()) a->second.mon = false; toast(who + " began to howl, so you don't hear yourself on it any more: the microphone hears the speakers", true); tellArms(); break; }
      const uint32_t a = q.say->seq; const double at = q.say->place; const int64_t f = q.say->frame; if (!a || (a & 1) || q.say->seq != a || f < 0) continue; const double in = q.mic->when(at), d = in > 0 ? ears.heard.when((double)(f + lag), e->sr) - in : -1; if (d <= 0 || d > 3) continue; q.late = q.late > 0 && std::fabs(d - q.late) < .1 ? q.late + (d - q.late) * .15 : d; q.say->loop = (float)(q.late + .005); }
  }
}

// For every armed track: is its input open, is it being recorded, is it too loud, is it heard; how loud it is, on one or two sides; and how many milliseconds late whoever sings hears themselves
void Control::soundFrame(std::vector<uint8_t> &b) {
  if (arms.empty()) return; std::map<Mic *, std::pair<std::array<float, Mic::MOST>, std::array<float, Mic::MOST>>> now; std::set<int> on; for (auto &q : ears.now()) if (!q->over && !strays.count(q->slot)) on.insert(q->slot); Block k(b, "EARS"); for (auto &[s, x] : arms) {
    auto m = x.st == AR_OPEN ? ears.get(x.uid) : nullptr; auto i = P.heads.find(s); float p[2] = {0, 0}; if (m && i != P.heads.end()) { auto w = now.find(m.get()); if (w == now.end()) { w = now.emplace(m.get(), std::pair<std::array<float, Mic::MOST>, std::array<float, Mic::MOST>>()).first; for (size_t c = 0; c < (size_t)m->ch; c++) { w->second.first[c] = m->peak[c].exchange(0); w->second.second[c] = m->over[c].exchange(0); } } const int a = std::min(i->second.in.a, m->ch - 1); for (int c = 0; c < 2; c++) { const size_t n = (size_t)std::min(a + (i->second.in.n > 1 ? c : 0), m->ch - 1); p[c] = w->second.first[n]; x.over |= w->second.second[n] > 0; } }
    k << (uint8_t)s << (uint8_t)((x.st == AR_OPEN) | (on.count(s) ? 2 : 0) | (x.over ? 4 : 0) | (i != P.heads.end() && i->second.in.n > 1 && m && m->ch > 1 ? 8 : 0) | (x.st == AR_GONE ? 16 : 0) | (hears.count(s) ? 32 : 0)) << p[0] << p[1] << (float)(hears.count(s) ? hears[s].late * 1000 : 0); }
}
}  // namespace ch
