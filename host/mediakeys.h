// The play key of the Mac, the one on headphones, and the player in the Control Center. macOS gives them to one app at a time: to the one that says it is playing something, and what. If nobody has said so, the key starts the Mac's own Music app over the song.
// In here is how the Mac is told and asked, and nothing that knows the app: tests/media.mm runs it with stand-ins, because a copy of the app that is only being tried must never take the key away from what somebody is listening to.
#pragma once
#import <MediaPlayer/MediaPlayer.h>
#include <functional>
#include <string>

namespace ch {
using MediaDo = std::function<bool(const std::string &)>;
// Every key that means something here goes to one function, which says whether there was anything to do
inline void mediaWire(MPRemoteCommandCenter *c, MediaDo to) {
  auto key = [&to](MPRemoteCommand *k, std::string what) { MediaDo f = to; k.enabled = YES; [k addTargetWithHandler:^MPRemoteCommandHandlerStatus(MPRemoteCommandEvent *) { if (NSThread.isMainThread) return f(what) ? MPRemoteCommandHandlerStatusSuccess : MPRemoteCommandHandlerStatusNoSuchContent; dispatch_async(dispatch_get_main_queue(), ^{ f(what); }); return MPRemoteCommandHandlerStatusSuccess; }]; };          // f and what are copies: the block outlives this function
  key(c.togglePlayPauseCommand, "toggle"); key(c.playCommand, "play"); key(c.pauseCommand, "pause"); key(c.nextTrackCommand, "next"); key(c.previousTrackCommand, "back");
}
inline void mediaTell(MPNowPlayingInfoCenter *c, const std::string &title, bool playing) {
  NSString *t = [NSString stringWithUTF8String:title.c_str()]; c.nowPlayingInfo = @{MPMediaItemPropertyTitle: t.length ? t : @"Chimera DAW", MPNowPlayingInfoPropertyMediaType: @(MPNowPlayingInfoMediaTypeAudio), MPNowPlayingInfoPropertyPlaybackRate: @(playing ? 1. : 0.)}; c.playbackState = playing ? MPNowPlayingPlaybackStatePlaying : MPNowPlayingPlaybackStatePaused;
}
inline void mediaGone(MPNowPlayingInfoCenter *c) { c.nowPlayingInfo = nil; c.playbackState = MPNowPlayingPlaybackStateStopped; }
}  // namespace ch
