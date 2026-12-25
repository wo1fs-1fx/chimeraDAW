// The clock for other gear: which of it gets one, and the thread that sends it. What is sent, and when each of it is due, is worked out in engine/pulse.h. Everything goes out a little ahead of time with the moment it
// belongs to, and the system sends it at that moment, so it is exact though this thread is only an ordinary one. Off unless somebody chooses a machine.
#import "inout.h"
#import "util.h"
#import "../engine/pulse.h"
#import <CoreMIDI/CoreMIDI.h>
#import <mach/mach_time.h>
#include <pthread/qos.h>

namespace ch {
static void sendAt(uint32_t out, uint32_t port, uint8_t what, MIDITimeStamp at) { if (port >= DUMMY) return; MIDIEventList l; MIDIEventPacket *p = MIDIEventListInit(&l, kMIDIProtocol_1_0); const UInt32 w = 0x10000000u | (UInt32)what << 16; MIDIEventListAdd(&l, sizeof l, p, at, 1, &w); MIDISendEventList(out, port, &l); }
// Every machine has a pulse of its own: one that is chosen while the song plays comes in by itself, where it fits
struct Ticker {
  struct Gear { std::string name; uint32_t port; Ticks pulse; }; const Engine *e; uint32_t out; std::mutex m; std::vector<Gear> gear; std::atomic<double> late{.02}; std::atomic<bool> over{false}; std::function<void(NSArray *)> made; std::thread t;          // made: what went to machines a test has made up
  Ticker(const Engine *e_, uint32_t o) : e(e_), out(o) {}
  ~Ticker() { over = true; if (t.joinable()) t.join(); }
  void halt(Gear &g) { if (g.port < DUMMY) MIDIFlushOutput(g.port); if (g.pulse.on) { sendAt(out, g.port, Ticks::STOP, 0); if (g.port >= DUMMY && made) @autoreleasepool { made(@[@[N(g.name), @((double)mach_absolute_time() * e->tick2s), @((int)Ticks::STOP)]]); } } g.pulse.on = false; }
  void go() { t = std::thread([this] { pthread_setname_np("chimera.pulse"); pthread_set_qos_class_self_np(QOS_CLASS_USER_INTERACTIVE, 0); std::vector<Ticks::Event> l;
    while (!over) { @autoreleasepool { const SongAt p = songAt(*e); const double now = (double)mach_absolute_time() * e->tick2s; NSMutableArray *a = nil; { std::lock_guard<std::mutex> k(m); for (auto &g : gear) { l.clear(); g.pulse.hear(p); g.pulse.take(now, late, l); for (auto &x : l) { sendAt(out, g.port, x.what, (MIDITimeStamp)(x.at / e->tick2s)); if (g.port >= DUMMY) [a = a ?: [NSMutableArray new] addObject:@[N(g.name), @(x.at), @((int)x.what)]]; } } } if (a && made) made(a); } usleep(3500); } }); }
};

// What there is to send to, whatever is plugged in now
void Control::beatsPorts() {
  Beats &b = inout().beats; b.ports.clear(); for (ItemCount i = 0; i < MIDIGetNumberOfDestinations(); i++) { const MIDIEndpointRef d = MIDIGetDestination(i); const std::string n = d ? midiCalled(d) : ""; if (!n.empty() && midiAllowed(n)) b.ports.emplace(n, d); }
  { Hands &h = inout().hands; std::lock_guard<std::mutex> g(h.m); for (auto &[s, n] : h.from) if (s >= DUMMY) b.ports.emplace(n, s); } beatsGo();
}
void Control::beatsGo() {
  Beats &b = inout().beats; std::vector<std::pair<std::string, uint32_t>> want; for (auto &n : b.to) if (auto p = b.ports.find(n); p != b.ports.end()) want.push_back(*p);
  if (want.empty()) { beatsEnd(); return; } const bool anew = !b.run; if (anew) { b.run = std::make_shared<Ticker>(e, inout().hands.out); auto ok = alive; Control *me = this; b.run->made = [me, ok](NSArray *l) { dispatch_async(dispatch_get_main_queue(), ^{ if (*ok) me->tell(@{@"t": @"pulse", @"now": @((double)mach_absolute_time() * me->e->tick2s), @"l": l}); }); }; } beatsTick();
  { std::lock_guard<std::mutex> k(b.run->m); auto &g = b.run->gear; std::erase_if(g, [&](Ticker::Gear &x) { for (auto &w : want) if (w.first == x.name && w.second == x.port) return false; b.run->halt(x); return true; }); for (auto &w : want) if (std::none_of(g.begin(), g.end(), [&](auto &x) { return x.name == w.first; })) g.push_back({w.first, w.second, Ticks(e->sr)}); }
  if (anew) b.run->go();
}
void Control::beatsEnd() { if (!io || !io->beats.run) return; auto r = std::move(io->beats.run); io->beats.run = nullptr; r->over = true; if (r->t.joinable()) r->t.join(); for (auto &g : r->gear) r->halt(g); }
// Sixty times a second. As long as a machine gets its clock the app doesn't rest, also when the song stands: an arpeggio of that machine may be living on it
void Control::beatsTick() { scribeTick(); if (!io || !io->beats.run) return; io->beats.run->late = lateness() + e->view.usual.load(std::memory_order_relaxed) / e->sr + io->beats.late * .001; touchedAt = nowS(); }
void Control::beatsDo(NSDictionary *j) {
  Beats &b = inout().beats; if (j[@"late"]) b.late = clampv(D(j[@"late"]), -100., 100.); const std::string n = U(j[@"name"]); if (!n.empty() && n.size() <= 120) { std::erase(b.to, n); if (I(j[@"on"]) && b.to.size() < 32) b.to.push_back(n); } beatsGo(); handsSave(); handsSay();
}
NSDictionary *Control::beatsJson(bool all) {
  Beats &b = inout().beats; NSMutableArray *a = [NSMutableArray new]; for (auto &n : b.to) [a addObject:all ? (id)@{@"name": N(n), @"here": @(b.ports.count(n) != 0), @"on": @YES} : (id)N(n)]; if (all) for (auto &[n, p] : b.ports) if (std::find(b.to.begin(), b.to.end(), n) == b.to.end()) [a addObject:@{@"name": N(n), @"here": @YES, @"on": @NO}]; return @{@"to": a, @"late": @(b.late)};
}
void Control::beatsLoad(id j) { if (![j isKindOfClass:NSDictionary.class]) return; Beats &b = inout().beats; b.late = clampv(D(j[@"late"]), -100., 100.); if ([j[@"to"] isKindOfClass:NSArray.class]) for (id q in j[@"to"]) if (const std::string n = U(q); !n.empty() && n.size() <= 120 && b.to.size() < 32 && std::find(b.to.begin(), b.to.end(), n) == b.to.end()) b.to.push_back(n); }
}  // namespace ch
