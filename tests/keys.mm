// A MIDI keyboard that isn't there: appears as a source, plays the notes it is told to, and goes.   keys NOTE NOTE ...
#import <CoreMIDI/CoreMIDI.h>
#import <Foundation/Foundation.h>
int main(int c, char **v) { @autoreleasepool { MIDIClientRef m; MIDIEndpointRef s; if (MIDIClientCreate(CFSTR("Chimera DAW test"), nullptr, nullptr, &m) || MIDISourceCreateWithProtocol(m, CFSTR("Chimera DAW test keys"), kMIDIProtocol_1_0, &s)) return 1; [NSThread sleepForTimeInterval:1.2];
  for (int i = 1; i < c; i++) for (int on = 1; on >= 0; on--) { MIDIEventList l; MIDIEventPacket *p = MIDIEventListInit(&l, kMIDIProtocol_1_0); UInt32 w = 0x20000000u | (UInt32)(on ? 0x90 : 0x80) << 16 | (UInt32)atoi(v[i]) << 8 | (on ? 110 : 0); MIDIEventListAdd(&l, sizeof l, p, 0, 1, &w); MIDIReceivedEventList(s, &l); [NSThread sleepForTimeInterval:on ? .45 : .25]; } MIDIEndpointDispose(s); MIDIClientDispose(m); } return 0; }
