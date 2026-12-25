// Launch on the phrase. What is asked for by hand, a section, a pattern, a remix, a stem pad, a mute or a visual, can wait for the next line of 4, 8 or 16 bars. Where those lines are is known by one only, the song's
// conductor (engine/song.h: quantize), and everything that waits asks it: the engine for whatever it plays, and this file for what gives way to another song and for the page. In here, too: a mute that waits, and what the page has to know to show it.
// Set to a beat or a bar, everything is as it always was, and a mute and a visual come at once.
#import "control.h"
#import "util.h"

namespace ch {
// The conductor of a song, put where the song is. Beat 0 is now
static void stand(Conductor &c, const Project &p, const Spot &s) {
  c.n = clampv((int)p.sec.size(), 1, MAXSEC); for (int i = 0; i < c.n; i++) c.sec[i] = p.sec[(size_t)i]; c.lay(); c.follow = p.follow; c.cyc = p.cyc; c.c0 = p.c0; c.c1 = p.c1; c.way = p.way; c.dice = p.dice;
  c.gone = s.path.gone; c.turns = s.path.turns; c.going = s.path.on; c.laps = s.laps; c.cur = clampv(s.cur, 0, c.n - 1); c.start = -s.into; c.end = c.start + c.len(c.cur); c.plan();
}
// How many beats there are to the next line, counted from so many beats after that moment
double lineIn(const Project &p, const Spot &s, double beats, int q) {
  if (s.still || p.sec.empty()) return 0; const auto c = std::make_unique<Conductor>(); stand(*c, p, s); for (int i = 0; i < 4096 && c->turnAt() <= beats + 1e-6; i++) c->turn(c->turnAt()); return std::max(0., c->quantize(beats, q) - beats);
}
// Does it wait at all? Only while the song plays, and only if what is open is what is heard: a song that hasn't come in yet can be changed at once
bool Control::lined() const { return (phrased(P.quant) || P.quant == Q_END) && running && !e->view.still && ghostPlace() < 0; }

// A track is muted, or heard again, on the next line. Asked for once more it stays as it is
bool Control::shutLater(int h, bool on, int wait) {
  if (wait < 0) { shutting.erase(h); send(cmd(C_SHUT, h, -1)); return true; } if (h >= USERHEADS || !lined() || !at(h) || P.heads[h].mute == on) { shutting.erase(h); return false; }
  Cmd c = cmd(C_SHUT, h, on, 0, 0, P.quant); c.u = ++shutNo; send(c); shutting[h] = {shutNo, on}; return true;
}
// Another song is on its way in: what waited was meant for the one before
void Control::shutsOff() { for (auto &[h, w] : shutting) send(cmd(C_SHUT, h, -1)); shutting.clear(); }
// The engine has done it, on the beat. Now the song says so, too
void Control::launchTick() {
  for (auto i = shutting.begin(); i != shutting.end();) { const auto [h, w] = *i; Head *q = at(h); if (!q || !P.heads.count(h)) { i = shutting.erase(i); continue; } if (q->shutDone.load(std::memory_order_acquire) != w.first) { ++i; continue; } i = shutting.erase(i); HeadM &m = P.heads[h]; if (m.mute == w.second) continue; m.mute = w.second; mark(); tell(@{@"t": @"mix", @"h": @(h), @"mute": @(m.mute), @"solo": @(m.solo)}); }
}
// Another pattern, asked for by hand. All that is pressed for a track until one of them comes is one step of Undo. Pressed once more, it is taken back, and then there was no step at all
void Control::letterStep(int h, int s, bool back) {
  const Head *q = at(h); const bool waits = q && (q->later != -2 || (q->handSet && q->pend != -2 && q->pend != q->cur)); if (!waits) letterNo++; const std::string g = "=letter" + std::to_string(h) + "." + std::to_string(s) + "." + std::to_string(letterNo);
  if (back && waits && g == lastGesture && !past.empty()) { past.pop_back(); lastGesture.clear(); undoDue = true; return; } snap(g);
}
// A song came in, and this is the step of Undo it was. The oldest ones fall off at the other end (cuts), so it moves
void Control::cameIn() { cameAt = past.size() - (past.empty() || (left && setAt == steps) ? 0 : 1); cameCuts = cuts; }
size_t Control::cameNow() const { const size_t off = (size_t)(cuts - cameCuts); return cameAt > off ? cameAt - off : 0; }
// What still waits for its line is taken back, and with it whatever was turned on it since. That is what Undo does, as often as it takes: the one that is heard has never stopped
void Control::songOff() {
  if (next && !next->back) { if (next->over) offSoon = true; /* it takes the place of another that nobody has heard: as soon as it has done that, both go */ else undo(false); return; } if (gs != GS_LANDING && ghostPlace() < 0) return;          // it is heard already: that is what Undo is there for
  if (left && setAt == steps) { undo(false); return; } const size_t to = cameNow(); for (int i = 0; i < 60 && past.size() > to && !(next && next->back); i++) undo(false);
}
// In words: launch every 8 bars, launch on the beat. A number counts first: the bar of “on the 16 bar line” is no word about a bar
bool Control::launchSay(const std::string &t) {
  std::smatch m; if (!std::regex_search(t, m, std::regex("\\blaunch\\b.*\\b(4|four|8|eight|16|sixteen)\\b")) && !std::regex_search(t, m, std::regex("\\blaunch\\b.*\\b(beat|bar|end|section)\\b"))) return false; const std::string w = m[1]; handle(nullptr, @{@"c": @"quant", @"q": @(w[0] == '4' || w == "four" ? Q_4BAR : w[0] == '8' || w == "eight" ? Q_8BAR : w[0] == '1' || w == "sixteen" ? Q_16BAR : w == "beat" ? Q_BEAT : w == "bar" ? Q_BAR : Q_END)}); return true;
}

// ================================================================ sixty times a second
// Where the next line is, on the clock of the page, and what waits for one: which track, what (1 a mute, 2 a part on a stem), which, and until when. Patterns and sections say so where they always did
void Control::launchFrame(std::vector<uint8_t> &b) {
  constexpr auto R = std::memory_order_relaxed; const bool on = (phrased(P.quant) || P.quant == Q_END) && !e->view.still && !P.sec.empty(); int n = 0; auto lent = [](Head *h) -> Track * { return h && h->type == T_TRACK && ((Track *)h)->dueAt < 1e29 && ((Track *)h)->dueAt > 0 ? (Track *)h : nullptr; }; for (int i = 0; i < USERHEADS; i++) if (Head *h = e->head[i]) n += (h->shut >= 0) + (lent(h) != nullptr);
  if (!on && !n) return; double line = 1e30, rel = 1; if (on) { if (ghost && ghostPlace() >= 0) { const Spot s = ghost->e->glance(); rel = gs == GS_BLEND && blend_.plan.kind <= BL_DOUBLE ? blend_.rel : s.bpm / std::max(1., (double)P.bpm); line = e->view.beat.load(R) + ((double)(s.frame - e->clock()) * s.bpm / 60 / e->sr + lineIn(ghost->p, s, 0, P.quant)) / rel; } else { const Spot s = e->glance(); line = s.beat + lineIn(P, s, 0, P.quant); } }          // while another song waits to come in, the lines are those of the one that is heard, and rel says how many of its beats go by in one of the page's
  Block q(b, "LNCH"); q << line << rel << (int32_t)n; for (int i = 0; i < USERHEADS && n > 0; i++) if (Head *h = e->head[i]) { if (h->shut >= 0) { q << (int16_t)i << (int16_t)1 << (int32_t)h->shut << h->shutAt; n--; } if (Track *t = lent(h); t && n > 0) { q << (int16_t)i << (int16_t)2 << (int32_t)(t->due.on ? 1 : 0) << t->dueAt; n--; } } while (n-- > 0) q << (int16_t)-1 << (int16_t)0 << (int32_t)0 << 1e30;
}
}  // namespace ch
