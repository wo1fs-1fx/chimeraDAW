// Where the sound comes out, and in pieces of what size. As long as nothing is chosen in Settings, the app follows the Mac: whatever is set as its output, also when that changes while it plays.
// A choice counts from the next start on: the threads of the engine are tied to the output they were started with (main.mm).
#pragma once
#import <CoreAudio/CoreAudio.h>
#import <Foundation/Foundation.h>
#include <string>
#include <vector>

namespace ch {
struct Speaker { std::string uid, name; AudioDeviceID id = 0; };
std::vector<Speaker> speakerList();                    // everything that is there to play through right now
Speaker speakerMac();                                  // the one the Mac itself uses
AudioDeviceID speakerId(const std::string &uid);       // 0: it isn't connected
constexpr int BLOCKS[] = {128, 256, 512, 1024};        // frames at a time, at 48000 in a second: 2.7, 5.3, 10.7 and 21 milliseconds
struct Sound { std::string uid, name; int frames = 512; };
Sound soundWish();                                     // what Settings asks for, read before anything else is there: at the start the speakers come first
}  // namespace ch
