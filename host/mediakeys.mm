// Control, continued: what the play key of the Mac does here, and when the Mac hears of the song (mediakeys.h says how)
#import "control.h"
#import "mediakeys.h"
#import "util.h"

namespace ch {
// Play and pause are Space. Next is the next section, or the next record while Endless is on. Back is the start of this section, and of the one before if that has only just begun
bool Control::mediaKey(const std::string &k) {
  asked();          /* the key of the Mac is somebody, too: the speakers are fetched back at once, also where nothing below goes through handle() */ const int n = (int)P.sec.size(); auto to = [&](int s, int q) { handle(nullptr, @{@"c": @"jump", @"s": @(s), @"q": @(running ? q : 0), @"keep": @(running)}); };          // while it plays it stays where it is in the bar, so nothing stumbles
  if (k == "toggle") handle(nullptr, @{@"c": @"run"});
  else if (k == "play" || k == "pause") { const bool on = k == "play"; if (running != on) handle(nullptr, @{@"c": @"run", @"on": @(on)}); }
  else if (k == "next") { if (night.on) nightSkip(); else if (n > 1) to((cur() + 1) % n, std::min(P.quant, (int)Q_BAR)); else return false; }
  else if (k == "back") { const double in = e->view.beat.load() - e->view.start.load(); to(in < 4 && n > 1 ? (cur() + n - 1) % n : cur(), 0); }
  else return false;
  return true;
}
// real: this is the app itself, with its window and its speakers. A copy with a home of its own is one that is being tried, whatever else it was started with, and says nothing to the Mac
void Control::mediaBegin(bool real) { media.may = real && !getenv("CHIMERA_DAW_HOME") && !getenv("CHIMERA_DAW_UITEST"); }
// Every time around (control.mm: tick). Nothing is asked of the Mac before the song has played for the first time: until then the key belongs to whoever had it
void Control::mediaTick() {
  if (!media.may || (!media.mine && !running) || (media.mine && media.on == running && media.title == P.title)) return; media.on = running; media.title = P.title;
  if (!media.mine) { media.mine = true; mediaWire(MPRemoteCommandCenter.sharedCommandCenter, [this](const std::string &k) { return mediaKey(k); }); } mediaTell(MPNowPlayingInfoCenter.defaultCenter, media.title, media.on);
}
void Control::mediaEnd() { media.may = false; if (std::exchange(media.mine, false)) mediaGone(MPNowPlayingInfoCenter.defaultCenter); }
// {c:'media', key}: as if that key had been pressed. It answers what happened, and whether this copy has asked the Mac for its keys
bool Control::mediaDo(std::shared_ptr<Client> who, NSDictionary *j, const std::string &c) { if (c != "media") return false; const bool did = !j[@"key"] || mediaKey(U(j[@"key"])); if (who) srv.text(*who, J(@{@"t": @"media", @"did": @(did), @"may": @(media.may), @"mine": @(media.mine)})); return true; }
}  // namespace ch
