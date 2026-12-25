// A machine that listens to a clock, for tests/pulse.mjs: a virtual way in of its own, open for a few seconds, that writes down what comes and when. It makes no sound, sends nothing, and is gone with this program.
//   ticks SECONDS     says "ready", and at the end one line for everything that came: when it came, when it was due (both in seconds on the Mac's clock), and what it was
#import <CoreMIDI/CoreMIDI.h>
#import <Foundation/Foundation.h>
#import <mach/mach_time.h>
#include <mutex>
#include <vector>
int main(int argc, char **argv) { @autoreleasepool {
  mach_timebase_info_data_t tb; mach_timebase_info(&tb); const double s = 1e-9 * tb.numer / tb.denom; struct Came { uint64_t at, due; uint32_t w; }; static std::vector<Came> l; static std::mutex m; l.reserve(20000); MIDIClientRef c = 0; MIDIEndpointRef in = 0;
  if (MIDIClientCreate(CFSTR("Chimera DAW test"), nullptr, nullptr, &c) || MIDIDestinationCreateWithProtocol(c, CFSTR("Chimera DAW test clock"), kMIDIProtocol_1_0, &in, ^(const MIDIEventList *e, void *) { const uint64_t now = mach_absolute_time(); std::lock_guard<std::mutex> g(m); const MIDIEventPacket *p = &e->packet[0]; for (UInt32 i = 0; i < e->numPackets; i++) { for (UInt32 k = 0; k < p->wordCount; k++) if (p->words[k] >> 28 == 1) l.push_back({now, p->timeStamp ? p->timeStamp : now, p->words[k] >> 16 & 255}); p = MIDIEventPacketNext(p); } })) { puts("no port"); return 1; }
  puts("ready"); fflush(stdout); [NSRunLoop.currentRunLoop runUntilDate:[NSDate dateWithTimeIntervalSinceNow:argc > 1 ? atof(argv[1]) : 5]]; MIDIEndpointDispose(in); MIDIClientDispose(c); std::lock_guard<std::mutex> g(m); for (auto &q : l) printf("%.7f %.7f %u\n", q.at * s, q.due * s, q.w);
} return 0; }
