// The play key of the Mac (host/mediakeys.h), with stand-ins for the two that macOS has: nothing in here asks the Mac for its keys, or somebody's music would lose them while this runs.
#include "../host/mediakeys.h"
#include <cstdio>
#include <vector>

@interface Knob : NSObject
@property BOOL enabled; @property (copy) MPRemoteCommandHandlerStatus (^to)(MPRemoteCommandEvent *); @property int many;
@end
@implementation Knob
- (id)addTargetWithHandler:(MPRemoteCommandHandlerStatus (^)(MPRemoteCommandEvent *))h { self.to = h; self.many++; return self; }
@end
@interface Remote : NSObject
@property (strong) Knob *togglePlayPauseCommand, *playCommand, *pauseCommand, *nextTrackCommand, *previousTrackCommand;
@end
@implementation Remote
- (id)init { if ((self = [super init])) { _togglePlayPauseCommand = [Knob new]; _playCommand = [Knob new]; _pauseCommand = [Knob new]; _nextTrackCommand = [Knob new]; _previousTrackCommand = [Knob new]; } return self; }
@end
@interface Board : NSObject
@property (copy) NSDictionary *nowPlayingInfo; @property MPNowPlayingPlaybackState playbackState;
@end
@implementation Board
@end

static int fails = 0; static void check(bool ok, const char *t, const std::string &more = "") { printf("%s  media: %s%s%s%s\n", ok ? "pass" : "FAIL", t, more.empty() ? "" : "  (", more.c_str(), more.empty() ? "" : ")"); fails += !ok; }
int main() { @autoreleasepool {
  std::vector<std::string> said; bool there = true; Remote *r = [Remote new]; { std::string own = "the one that asks is gone long before a key is pressed"; ch::mediaWire((MPRemoteCommandCenter *)(id)r, [&said, &there, own](const std::string &k) { said.push_back(own.substr(own.size() - 8) == " pressed" ? k : "?"); return there; }); }
  Knob *all[] = {r.togglePlayPauseCommand, r.playCommand, r.pauseCommand, r.nextTrackCommand, r.previousTrackCommand}; bool on = true, once = true; for (Knob *k : all) { on &= k.enabled; once &= k.many == 1; } check(on && once, "five keys are switched on, and each goes to one place");
  MPRemoteCommandHandlerStatus st = MPRemoteCommandHandlerStatusSuccess; for (Knob *k : all) st = std::max(st, k.to(nil)); std::string s; for (auto &x : said) s += (s.empty() ? "" : " ") + x; check(s == "toggle play pause next back" && st == MPRemoteCommandHandlerStatusSuccess, "each says which one it was", s);
  there = false; check(r.nextTrackCommand.to(nil) == MPRemoteCommandHandlerStatusNoSuchContent, "and the Mac hears when there was nothing to do"); there = true; said.clear();
  { __block MPRemoteCommandHandlerStatus far = MPRemoteCommandHandlerStatusCommandFailed; __block bool early = false; dispatch_semaphore_t z = dispatch_semaphore_create(0); Knob *k = r.playCommand; dispatch_async(dispatch_get_global_queue(QOS_CLASS_DEFAULT, 0), ^{ far = k.to(nil); early = !said.empty(); dispatch_semaphore_signal(z); }); dispatch_semaphore_wait(z, dispatch_time(DISPATCH_TIME_NOW, 2000000000)); for (int i = 0; i < 100 && said.empty(); i++) CFRunLoopRunInMode(kCFRunLoopDefaultMode, .01, true); check(!early && said.size() == 1 && said[0] == "play" && far == MPRemoteCommandHandlerStatusSuccess, "a key that comes on another thread is done on the one the song lives on"); }
  Board *b = [Board new]; MPNowPlayingInfoCenter *c = (MPNowPlayingInfoCenter *)(id)b; ch::mediaTell(c, "Night Market", true); check([b.nowPlayingInfo[MPMediaItemPropertyTitle] isEqual:@"Night Market"] && [b.nowPlayingInfo[MPNowPlayingInfoPropertyPlaybackRate] doubleValue] == 1 && b.playbackState == MPNowPlayingPlaybackStatePlaying, "the Mac is told the title, and that it plays");
  ch::mediaTell(c, "", false); check([b.nowPlayingInfo[MPMediaItemPropertyTitle] isEqual:@"Chimera DAW"] && [b.nowPlayingInfo[MPNowPlayingInfoPropertyPlaybackRate] doubleValue] == 0 && b.playbackState == MPNowPlayingPlaybackStatePaused, "a pause as well, and a song without a name has the app's"); ch::mediaTell(c, "\xff\xfe", true); check([b.nowPlayingInfo[MPMediaItemPropertyTitle] isEqual:@"Chimera DAW"], "a title that is no text does no harm");
  ch::mediaGone(c); check(!b.nowPlayingInfo && b.playbackState == MPNowPlayingPlaybackStateStopped, "at the end there is nothing left of it");
  printf(fails ? "\n%d FAILED\n" : "\nall passed\n", fails); return fails ? 1 : 0;
} }
