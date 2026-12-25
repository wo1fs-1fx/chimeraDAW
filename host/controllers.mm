// Knobs, pads and keys of controllers. What each of them is learned for is kept per controller and not per song (controllers.json in the support folder), and whatever comes from one that is learned goes to a window, which does it the
// way a hand on the mouse would (web/js/learn.js). A pad can get a light back, as a plain note. And here it is said which ports of the system a copy of the app may hear and speak to.
#import "inout.h"
#import "util.h"
#import <CoreMIDI/CoreMIDI.h>
#import <mach/mach_time.h>

namespace ch {
static constexpr int NOTE = 0, CC = 1, BEND = 2;
// A copy that is being tested (it has a home of its own) hears and speaks to nothing but what the test has put there: the owner may be playing. CHIMERA_DAW_MIDI says another part of the name
bool midiAllowed(const std::string &name) { const char *only = getenv("CHIMERA_DAW_MIDI"); if (!only && getenv("CHIMERA_DAW_HOME")) only = "Chimera DAW test"; return !only || (*only && name.find(only) != std::string::npos); }
// No longer than n bytes, and no half a letter at the end
static std::string upTo(std::string s, size_t n) { if (s.size() <= n) return s; while (n && ((uint8_t)s[n] & 0xC0) == 0x80) n--; s.resize(n); return s; }
std::string midiCalled(uint32_t o) { CFStringRef s = nullptr; if (MIDIObjectGetStringProperty(o, kMIDIPropertyDisplayName, &s) || !s) return ""; std::string r = upTo(U((__bridge NSString *)s), 120); CFRelease(s); return r; }

// ---------------------------------------------------------------- one knob or pad: as a number, and as it is written down
static int keyOf(uint32_t w) { const int st = w >> 20 & 15, on = (w >> 16 & 15) << 7, a = w >> 8 & 127; return st == 8 || st == 9 ? NOTE << 11 | on | a : st == 11 ? CC << 11 | on | a : st == 14 ? BEND << 11 | on : -1; }
static int valueOf(uint32_t w) { const int st = w >> 20 & 15, a = w >> 8 & 127, b = w & 127; return st == 8 ? 0 : st == 14 ? b << 7 | a : b; }
static std::string word(int k) { const std::string on = std::to_string((k >> 7 & 15) + 1); return k >> 11 == BEND ? "b" + on : (k >> 11 == CC ? "c" : "n") + on + "." + std::to_string(k & 127); }
static int number(const std::string &s) { int on = 0, a = 0, n = 0; const char t = s.empty() ? 0 : s[0]; if (t == 'b' ? std::sscanf(s.c_str(), "b%2d%n", &on, &n) != 1 : t != 'n' && t != 'c' ? true : std::sscanf(s.c_str() + 1, "%2d.%3d%n", &on, &a, &n) != 2) return -1; if ((size_t)n + (t != 'b') != s.size() || on < 1 || on > 16 || a < 0 || a > 127) return -1; return (t == 'b' ? BEND : t == 'c' ? CC : NOTE) << 11 | (on - 1) << 7 | a; }
// A line as it comes from a window or from the disk. Nothing, if it is none
static bool lineOf(id j, Learned &l) { if (![j isKindOfClass:NSDictionary.class]) return false; const int k = number(U(j[@"k"])); l.to = U(j[@"to"]); if (k < 0 || l.to.empty() || l.to.size() > 160 || l.to.find(':') == std::string::npos) return false; for (char c : l.to) if ((uint8_t)c < 32) return false; l.k = word(k); l.say = upTo(U(j[@"say"]), 120); l.how = clampv(I(j[@"how"]), 0, 3); return true; }
static NSArray *linesJson(const Controller &c) { NSMutableArray *a = [NSMutableArray new]; for (auto &l : c.map) [a addObject:@{@"k": N(l.k), @"to": N(l.to), @"say": N(l.say), @"how": @(l.how)}]; return a; }
static Controller *find(Hands &h, const std::string &name) { for (auto &c : h.list) if (c.name == name) return &c; return nullptr; }

// ---------------------------------------------------------------- what is kept
void Control::handsLoad() {
  Hands &h = inout().hands; if (h.read) return; h.read = true; NSData *d = [NSData dataWithContentsOfFile:N(support + "/controllers.json")]; id j = d ? [NSJSONSerialization JSONObjectWithData:d options:0 error:nil] : nil; if ([j isKindOfClass:NSDictionary.class]) beatsLoad(j[@"clock"]); id all = [j isKindOfClass:NSDictionary.class] ? j[@"list"] : nil; if (![all isKindOfClass:NSArray.class]) return;
  for (id q in all) { if (![q isKindOfClass:NSDictionary.class] || h.list.size() >= 64) continue; Controller c; c.name = upTo(U(q[@"name"]), 120); if (c.name.empty() || find(h, c.name)) continue; c.lights = I(q[@"lights"]); if ([q[@"map"] isKindOfClass:NSArray.class]) for (id l in q[@"map"]) if (Learned x; c.map.size() < 512 && lineOf(l, x)) c.map.push_back(x); h.list.push_back(std::move(c)); } handsKnow();
}
void Control::handsSave() {
  if (support.empty()) return; NSMutableArray *a = [NSMutableArray new]; for (auto &c : inout().hands.list) if (!c.map.empty() || c.lights) [a addObject:@{@"name": N(c.name), @"lights": @(c.lights), @"map": linesJson(c)}];
  if (![[NSJSONSerialization dataWithJSONObject:@{@"list": a, @"clock": beatsJson(false)} options:NSJSONWritingSortedKeys | NSJSONWritingPrettyPrinted error:nil] writeToFile:N(support + "/controllers.json") options:NSDataWritingAtomic error:nil]) toast("The disk is full, so what was just learned is forgotten when the app ends", true);
}
// For the thread that MIDI comes in on: which of them are learned
void Control::handsKnow() { Hands &h = inout().hands; std::set<std::pair<std::string, int>> k; for (auto &c : h.list) for (auto &l : c.map) k.insert({c.name, number(l.k)}); std::lock_guard<std::mutex> g(h.m); h.known.swap(k); }
void Control::handsSay(std::shared_ptr<Client> who) {
  NSMutableArray *a = [NSMutableArray new]; for (auto &c : inout().hands.list) [a addObject:@{@"name": N(c.name), @"here": @(c.here), @"lights": @(c.lights), @"canLight": @(c.out != 0), @"map": linesJson(c)}]; NSDictionary *m = @{@"t": @"ctls", @"list": a, @"clock": beatsJson(true)}; if (who) srv.text(*who, J(m)); else tell(m);
}

// ---------------------------------------------------------------- the ports
// At the start, and whenever something is plugged in or out. A controller is known by the name the system has for it, so it is the same one again tomorrow
void Control::midiPorts(uint32_t client, uint32_t in) {
  handsLoad(); Hands &h = inout().hands; h.port = in; if (!h.out && client) MIDIOutputPortCreate(client, CFSTR("out"), &h.out);
  std::map<uint32_t, std::string> now, was; { std::lock_guard<std::mutex> g(h.m); was = h.from; } for (auto &[s, n] : was) if (s >= DUMMY) now[s] = n; std::map<std::string, uint32_t> way; for (auto &[s, n] : now) way[n] = s;
  for (ItemCount i = 0; i < MIDIGetNumberOfSources(); i++) { const MIDIEndpointRef s = MIDIGetSource(i); const std::string n = s ? midiCalled(s) : ""; if (n.empty() || !midiAllowed(n)) continue; now[s] = n; MIDIEntityRef e = 0; if (!MIDIEndpointGetEntity(s, &e) && e && MIDIEntityGetNumberOfDestinations(e)) way[n] = MIDIEntityGetDestination(e, 0); }
  for (ItemCount i = 0; i < MIDIGetNumberOfDestinations(); i++) { const MIDIEndpointRef d = MIDIGetDestination(i); const std::string n = d ? midiCalled(d) : ""; if (n.empty() || !midiAllowed(n)) continue; for (auto &[s, m] : now) if (m == n) way[n] = d; }
  { std::lock_guard<std::mutex> g(h.m); h.from = now; } for (auto &[s, n] : now) if (!was.count(s) && s < DUMMY) MIDIPortConnectSource(in, s, (void *)(uintptr_t)s);
  bool other = false; for (auto &[s, n] : now) if (!find(h, n) && h.list.size() < 64) { Controller c; c.name = n; h.list.push_back(c); other = true; }
  for (auto &c : h.list) { bool here = false; for (auto &[s, n] : now) here |= n == c.name; const uint32_t out = here && way.count(c.name) ? way[c.name] : 0; const bool back = here && (!c.here || out != c.out); other |= here != c.here || out != c.out; c.here = here; c.out = out; if (back && c.lights) for (auto &[k, on] : c.want) if (on) light(c, k, true); }
  std::erase_if(h.list, [&](const Controller &c) { return !c.here && c.map.empty() && !c.lights; }); const size_t gear = inout().beats.ports.size(); beatsPorts(); if (other || inout().beats.ports.size() != gear) handsSay();          // one that is gone and has learned nothing leaves nothing behind
}
// On the thread that MIDI comes in on. True: it was for a knob or a pad that is learned, or that is being learned right now, and no track plays it. A key that was down before that is still let go of on its track
bool Control::turned(uint32_t from, uint32_t w) {
  const int k = keyOf(w); if (k < 0) return true; if (!io) return false; Hands &h = io->hands; std::lock_guard<std::mutex> g(h.m); const auto i = h.from.find(from); if (i == h.from.end()) return false; const bool mine = h.known.count({i->second, k}) || h.all == 1, up = k >> 11 == NOTE && !valueOf(w); if (!mine && !h.all && !(up && h.eaten.count({from, k}))) return false;
  if (h.q.size() < 4096) h.q.push_back({i->second, k, valueOf(w)}); if (!h.due) { h.due = true; auto ok = alive; dispatch_async(dispatch_get_main_queue(), ^{ if (*ok) handsHeard(); }); }
  if (k >> 11 != NOTE) return true; if (up) return h.eaten.erase({from, k}) > 0; if (mine) h.eaten.insert({from, k}); return mine;
}

// ---------------------------------------------------------------- to a window, and from it
// Which window does it: what belongs to the decks or to the visuals, the one that shows them. Everything else, the one that was used last
std::shared_ptr<Client> Control::handsPage(const std::string &to) {
  Hands &h = inout().hands; std::erase_if(h.pages, [](const Hands::OnShow &p) { auto w = p.who.lock(); return !w || !w->open; }); const std::string own = to.rfind("dj:", 0) == 0 || to.rfind("act:dj", 0) == 0 ? "dj" : to.rfind("act:vis", 0) == 0 ? "visuals" : ""; const Hands::OnShow *best = nullptr; int most = -1;
  for (auto &p : h.pages) { const int fits = !own.empty() && (p.shows == own || (own == "visuals" && p.shows == "pop")) ? 2 : p.shows != "pop"; if (fits > most || (fits == most && p.at > best->at)) { best = &p; most = fits; } } return best ? best->who.lock() : nullptr;
}
void Control::handsHeard() {
  Hands &h = inout().hands; std::vector<Hands::Heard> q; auto ear = h.ear.lock(); int all; { std::lock_guard<std::mutex> g(h.m); q.swap(h.q); h.due = false; if (!ear || !ear->open) h.all = 0; all = h.all; }
  std::vector<std::pair<std::shared_ptr<Client>, NSMutableArray *>> to; auto say = [&](const std::shared_ptr<Client> &w, const Hands::Heard &e, const std::string &k) { auto i = std::find_if(to.begin(), to.end(), [&](auto &p) { return p.first == w; }); if (i == to.end()) { to.push_back({w, [NSMutableArray new]}); i = to.end() - 1; } [i->second addObject:@[N(e.name), N(k), @(e.v)]]; };
  for (auto &e : q) {
    const std::string k = word(e.k); std::shared_ptr<Client> w = all ? ear : nullptr; if (Controller *c = w ? nullptr : find(h, e.name)) for (auto &l : c->map) if (l.k == k) w = handsPage(l.to);
    /* the window that heard it go down hears it come up, too, whichever is used by then, and also when it is learned anew or forgotten meanwhile. Or what it holds would never be let go of */ const auto at = std::make_pair(e.name, e.k); if (!e.v) { if (auto i = h.down.find(at); i != h.down.end()) { if (auto o = i->second.lock(); o && o != w && o->open) say(o, e, k); h.down.erase(i); } } else if (w && all != 1) h.down[at] = w;
    if (w) say(w, e, k); }
  for (auto &[w, l] : to) srv.text(*w, J(@{@"t": @"ctl", @"l": l}));
}
// A light for a pad: the note it sends, sent back. on: as hard as it goes, off: as soft as nothing
void Control::light(Controller &c, const std::string &k, bool on) {
  const int n = number(k); if (n < 0 || n >> 11 != NOTE || !c.out) return; if (c.out >= DUMMY) { tell(@{@"t": @"light", @"name": N(c.name), @"k": N(k), @"on": @(on)}); return; }
  const UInt32 w = 0x20900000u | (UInt32)(n >> 7 & 15) << 16 | (UInt32)(n & 127) << 8 | (on ? 127u : 0u); MIDIEventList l; MIDIEventPacket *p = MIDIEventListInit(&l, kMIDIProtocol_1_0); MIDIEventListAdd(&l, sizeof l, p, 0, 1, &w); MIDISendEventList(inout().hands.out, c.out, &l);
}
void Control::handsEnd() { if (io) for (auto &c : io->hands.list) if (c.lights) for (auto &[k, on] : c.want) if (on) light(c, k, false); beatsEnd(); }
void Control::handsDo(std::shared_ptr<Client> who, NSDictionary *j) {
  handsLoad(); Hands &h = inout().hands; const std::string act = U(j[@"do"]), name = upTo(U(j[@"name"]), 120); Controller *c = find(h, name); auto each = [&](void (^f)(id)) { if ([j[@"l"] isKindOfClass:NSArray.class]) for (id q in j[@"l"]) f(q); };
  if (act == "here") { if (!who) return; for (auto &p : h.pages) if (p.who.lock() == who) { p.shows = U(j[@"v"]); p.at = nowS(); return; } h.pages.push_back({who, U(j[@"v"]), nowS()}); }
  else if (act == "hear") { const int on = clampv(I(j[@"on"]), 0, 2); auto w = h.ear.lock(); if (!on && w && w != who) return; if (on) h.ear = who; else h.ear.reset(); std::lock_guard<std::mutex> g(h.m); h.all = who ? on : 0; }
  else if (act == "learn") {
    if (name.empty() || (!c && h.list.size() >= 64)) return; if (!c) { h.list.emplace_back().name = name; c = &h.list.back(); } __block int n = 0; Controller *z = c;
    each(^(id q) { Learned l; if (!lineOf(q, l)) return; std::erase_if(z->map, [&](const Learned &o) { return o.k == l.k; }); if (z->map.size() >= 512) return; z->map.push_back(l); n++; }); if (!n) return; handsKnow(); handsSave(); handsSay(); }          // one control does one thing: what it did before is gone
  else if (act == "forget") {
    if (!c) return; const std::string k = U(j[@"k"]); std::erase_if(c->map, [&](const Learned &l) { if (!k.empty() && l.k != k) return false; if (auto w = c->want.find(l.k); w != c->want.end()) { if (w->second && c->lights) light(*c, l.k, false); c->want.erase(w); } return true; }); if (!c->here && c->map.empty()) std::erase_if(h.list, [&](const Controller &o) { return o.name == name; }); handsKnow(); handsSave(); handsSay(); }
  else if (act == "lights") { if (!c || c->lights == !!I(j[@"on"])) return; c->lights = I(j[@"on"]); for (auto &[k, on] : c->want) if (on) light(*c, k, c->lights); handsSave(); handsSay(); }
  else if (act == "lit") { Hands *z = &h; each(^(id q) { if (![q isKindOfClass:NSArray.class] || [q count] < 3) return; Controller *o = find(*z, U(q[0])); const std::string k = U(q[1]); const bool on = I(q[2]); if (!o) return; for (auto &l : o->map) if (l.k == k && (!who || handsPage(l.to) == who)) { auto w = o->want.find(k); if ((w != o->want.end() && w->second) == on) return; o->want[k] = on; if (o->lights) light(*o, k, on); return; } }); }
  else if (act == "plug" && getenv("CHIMERA_DAW_HOME")) { { std::lock_guard<std::mutex> g(h.m); uint32_t had = 0; for (auto &[s, n] : h.from) if (n == name && s >= DUMMY) had = s; if (I(j[@"on"], 1) && !had) h.from[DUMMY + (uint32_t)++h.dummies] = name; else if (!I(j[@"on"], 1) && had) h.from.erase(had); } midiPorts(0, h.port); }          // for tests: a controller that isn't there, and what comes from it
  else if (act == "play" && getenv("CHIMERA_DAW_HOME")) { uint32_t s = 0; { std::lock_guard<std::mutex> g(h.m); for (auto &[k, n] : h.from) if (n == name && k >= DUMMY) s = k; } if (s && [j[@"b"] isKindOfClass:NSArray.class]) for (id q in j[@"b"]) if ([q isKindOfClass:NSArray.class] && [q count] >= 3) { const uint32_t w = 0x20000000u | (uint32_t)(I(q[0]) & 255) << 16 | (uint32_t)(I(q[1]) & 127) << 8 | (uint32_t)(I(q[2]) & 127), st = w >> 20 & 15; if (!turned(s, w) && (st == 9 || st == 8)) handle(nullptr, @{@"c": @"play", @"h": @(selected), @"midi": q[1], @"vel": @(st == 9 ? I(q[2]) / 127. : 0), @"keys": @1, @"ht": @(mach_absolute_time())}); } }
  else if (act == "clock") beatsDo(j);          // pulse.mm
  else if (act.empty() && who) handsSay(who);
}
}  // namespace ch
