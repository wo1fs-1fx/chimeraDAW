// What can be done with one of the two decks while it plays: loops, jumps, places to come back to, another key, effects; which of the two a part of the music comes from; the pads between them; and the list of what has been played.
//
// A deck is two things. It is a channel of the desk (engine/desk.h), and that is always in the engine you hear. And it is a song: the one that is open is in that engine, too, the one on its way out is in the other one (ghost.mm). What is done to the sound goes to the channel,
// what moves a song goes to its engine. The other engine works 0.4 s ahead, so on the outgoing deck that is heard so much later.
#import "control.h"
#import "util.h"

namespace ch {
static double startOf(const Project &p, int s) { double a = 0; for (int i = 0; i < s && i < (int)p.sec.size(); i++) a += std::max<int>(1, p.sec[(size_t)i].bars) * 4.; return a; }
static Cmd deskCmd(Order::What w, int side, float x, int knob = 0, int64_t at = 0) { auto *o = new Order; o->what = w; o->side = side; o->x = x; o->knob = knob; o->at = at; Cmd c = cmd(C_DESK); c.p = (Thing *)o; return c; }

// too: it is still learning to take this one over, so it has to hear of it as well
Control::OnDeck Control::onDeck(int side) { if (side == deck) return {e, &P, ghost && gs <= GS_TAKING ? ghost.get() : nullptr}; if (ghost && gs > GS_TAKING && gs < GS_LEAVING) return {ghost->e.get(), &ghost->p, ghost.get()}; return {}; }
double Control::placeOf(const OnDeck &d) const { const Spot s = d.e->spot(); return startOf(*d.p, s.cur) + s.into; }
bool Control::twoPlay() const { return ghost && gs >= GS_LANDING && gs < GS_LEAVING; }

// n beats from the bar it is in, round and round until you let go; 0: on with the song. If something goes round already, that begins where it did, and is only as long as this. It is the song's own cycle, so whatever counts from the beat goes along
void Control::deckLoop(int side, double n) {
  const OnDeck d = onDeck(side); if (!d.e) { decks[side].loop = n; deckDue = true; return; }          // the one that waits comes in with it
  const bool waits = side == deck && ghostPlace() >= 0; const double all = d.p->total(), at = waits ? blend_.q : placeOf(d), was = d.p->cyc ? d.p->c1 - d.p->c0 : 0, a = was > 0 ? d.p->c0 : std::min(std::floor(at / 4 + 1e-6) * 4, std::max(0., all - 4)), b = std::min(a + n, all); loopTo(d, n > 0, a, b); if (waits) { ghostCue(n > 0 && blend_.q > b - 1e-6 ? a + std::fmod(blend_.q - a, b - a) : blend_.q); return; }
  double x = n <= 0 || n >= 4 ? deckOff(side) : 0; if (x > 0 || (n > 0 && at > b - .1)) { Cmd c = cmd(C_JUMP, 0, 0, 3, 0, Q_BEAT); c.x = std::max(0., x); d.e->send(c); }          // it is further on than what goes round is long, now: on the next beat it is where it would have got to by then
}
// What went round wasn't a whole number of bars, and that has moved it against the other one. How many beats on it has to be, for the bars of the two to lie on each other again: 0 to 4, or -1 if nobody else is playing
double Control::deckOff(int side) {
  if (gs != GS_BLEND || !blend_.set) return -1; const OnDeck d = onDeck(side); const Blending &b = blend_; const Spot s = d.e->spot(); if (side == deck && s.frame < b.begins()) return -1;
  const double would = side == deck ? b.mineAt(s.frame, e->sr) : b.beats(s.frame, e->sr), off = would - (startOf(*d.p, s.cur) + s.into), n = std::round(off * 32) / 32; if (std::fabs(off - n) > .012) return -1; const double x = n - std::floor(n / 4 + 1e-9) * 4; return x < 1e-9 ? 0 : x;
}
void Control::loopTo(const OnDeck &d, bool on, double a, double b) {
  if (d.p == &P) handle(nullptr, on ? @{@"c": @"cycle", @"on": @1, @"a": @(a), @"b": @(b)} : @{@"c": @"cycle", @"on": @0}); if (!d.too) return; Project &p = d.too->p; p.cyc = on; if (on) { p.c0 = a; p.c1 = b; } pushSong(*d.too->e, p, -1, getter());
}
// So many beats on, or back. An engine that is only getting ready to take this one over notices by itself that it has lost its place, and looks again (ghostTick). While two are playing only whole bars, so that their bars go on lying on each other
void Control::deckJump(int side, double n) {
  const OnDeck d = onDeck(side); if (twoPlay()) n = std::trunc(n / 4) * 4; if (!d.e || !n) return; if (side == deck && ghostPlace() >= 0) { ghostCue(clampv(blend_.q + n, 0., std::max(0., P.total() - 4))); return; }          // it hasn't started yet: it comes in further on
  if (d.p->cyc) { const double len = d.p->c1 - d.p->c0, a = clampv(d.p->c0 + n, 0., std::max(0., std::floor((d.p->total() - len) / 4) * 4)); n = a - d.p->c0; loopTo(d, true, a, a + len); }          /* what goes round goes along */ Cmd c = cmd(C_JUMP, 0, 1, 2, 0, Q_BEAT); c.x = n; d.e->send(c);          /* 1: from its first bars nobody wants to be thrown to its last ones */
}
// To one of the eight places of a song (cues.mm). If there is nothing there yet, that is where it is now
void Control::deckHot(int side, int i) {
  const OnDeck d = onDeck(side); Disc *q = discOn(side); if (!q || i < 0 || i >= Disc::HOT) return; double at = q->hot[(size_t)i]; if (at < 0) { if (d.e) hotTo(*q, i, side == deck && !backing() ? std::max(0., placeOf(d) - lateness() * e->view.bpm / 60) : atOther >= 0 ? atOther : placeOf(d)); return; }          // where it is heard: the one that goes out has been worked out further than that already
  if (!d.e) { q->in = std::floor(at / 4) * 4; crateTell(); return; } if (const double all = d.p->total(); at >= all) at = std::max(0., all - 4); /* the song has just been made shorter */ const bool two = twoPlay(); if (two) at = std::floor(at / 4) * 4; int s = 0; while (s + 1 < (int)d.p->sec.size() && startOf(*d.p, s + 1) <= at + 1e-9) s++; const double off = at - startOf(*d.p, s); if (side == deck && ghostJump(s, off, true)) return;
  if (d.p->cyc) { loopTo(d, false, 0, 4); if (const double x = two ? deckOff(side) : 0; x > 0) { const double k = std::ceil(placeOf(d) + .05), w = std::fmod(k + x, 4.); Cmd c = cmd(C_JUMP, 0, 0, 2, 0, Q_BEAT); c.x = at + w - k; d.e->send(c); return; } }          /* it isn't on the bars of the other one: to the same beat of the bar that it has over there, then */ Cmd c = cmd(C_JUMP, 0, s, 0, 0, two ? Q_BAR : Q_BEAT); c.x = off; d.e->send(c);
}
// So many semitones, and nothing about its tempo. On a deck that waits that goes before what Key Match would do, 0 as well (keyed). off: it is up to that again
void Control::deckKey(int side, int n, bool off) { n = off ? 0 : clampv(n, -12, 12); const OnDeck d = onDeck(side); if (!d.e) { decks[side].key = n; decks[side].keyed = !off; deckDue = true; return; } if (d.p == &P) { P.shift = n; song(); } if (d.too) { d.too->p.shift = n; pushSong(*d.too->e, d.too->p, -1, getter()); } }

// ---------------------------------------------------------------- effects: devices of ours on the channel
// The glitcher has to have heard something before it can play it again, so it stays, and its sixteen steps say what it does. They are sent a moment after it was put there
void Control::deckFx(int side, int what, double x) {
  Deck &q = decks[side]; const bool on = x > 0; const int bit = 1 << what; if (what == FX_WASH) { send(deskCmd(Order::WASH, side, (float)x)); q.fx = on ? q.fx | bit : q.fx & ~bit; deckDue = true; return; }
  auto put = [&](int type, const std::function<void(Device &)> &set) { Device *d = makeDevice(type, 9000 + side * 100 + type, (float)e->sr); set(*d); d->snap(); Cmd c = cmd(C_DEV, -2 - side, DD_PUT, d->id); c.p = d; send(c); }; auto off = [&](int type) { send(cmd(C_DEV, -2 - side, DD_REMOVE, 9000 + side * 100 + type)); };
  if (what == FX_GATE) { if (on) put(DV_LUNG, [](Device &d) { d.set(LU_RATE, R_1B); d.set(LU_VOLUME, 1); d.set(LU_SMOOTH, .1f); d.steps = rowOf("f0f0f0f0f0f0f0f0"); }); else off(DV_LUNG); }
  else if (what == FX_FLANGE) { if (on) put(DV_OUROBOROS, [](Device &d) { d.set(OU_MODE, 3); }); else off(DV_OUROBOROS); }
  else {
    // x of a roll: how many beats go round, 4 to 1/16. A step is as long as that, down to a sixteenth, so it begins and ends as soon as it can
    static const struct { double len; int rate; float cut; } R[] = {{4, R_1B, 0}, {2, R_2, 0}, {1, R_4, 0}, {.5, R_8, 0}, {.25, R_16, 0}, {.125, R_16, .25f}, {.0625, R_16, .65f}}; int rate = what == FX_CRUSH ? R_16 : R_4; float cut = .3f; if (on && what == FX_ROLL) for (auto &r : R) if (r.len >= x - 1e-6) rate = r.rate, cut = r.cut;
    if (!q.shrapnel) { put(DV_SHRAPNEL, [&](Device &d) { static_cast<Shrapnel &>(d).tidy = true; d.set(SR_RATE, (float)rate); d.set(SR_SEV, cut); d.set(SR_SMOOTH, .1f); d.steps = 0; }); q.shrapnel = true; } else { send(cmd(C_DPAR, -2 - side, 9000 + side * 100 + DV_SHRAPNEL, SR_SEV, cut)); send(cmd(C_DPAR, -2 - side, 9000 + side * 100 + DV_SHRAPNEL, SR_RATE, (float)rate)); }
    q.steps = 0; if (on && what == FX_ROLL) q.steps = 0x1111111111111111ull; if (on && what == FX_CRUSH) q.steps = 0x6666666666666666ull; if (on && what == FX_STOP) { const OnDeck d = onDeck(side); double b = 0; if (d.e) { const Spot s = d.e->spot(); b = s.into + (double)(e->clock() - s.frame) * s.bpm / 60 / e->sr; } const int now = (int)std::floor(b), next = (int)std::floor(b + .2) + 1; for (int k = 0; k < 16; k++) q.steps |= (uint64_t)(now + k < next ? SH_CLEAN : now + k == next ? SH_STOP : SH_MUTE) << ((now + k & 15) * 4); q.thenAt = nowS() + (next - b + 1.5) * 60 / e->view.bpm; }          /* it slows down over the next beat it can still be told of, and after that there is nothing for as long as you hold it */ else q.thenAt = 0; q.stepsAt = nowS() + .02; q.fx &= ~(1 << FX_ROLL | 1 << FX_CRUSH | 1 << FX_STOP); q.roll = on && what == FX_ROLL ? x : 0;
  }
  q.fx = on ? q.fx | bit : q.fx & ~bit; deckDue = true;
}
// Another song: whatever was on it goes with it. gone: the desk has already thrown the devices out with the record
void Control::fxClear(int side, bool gone) { Deck &q = decks[side]; if (!gone) { for (int t : {DV_LUNG, DV_SHRAPNEL, DV_OUROBOROS}) send(cmd(C_DEV, -2 - side, DD_REMOVE, 9000 + side * 100 + t)); send(deskCmd(Order::WASH, side, 0)); } q = Deck(); deckDue = true; }

// ---------------------------------------------------------------- the pads between them
void Control::shots(NSArray *ids) { shotNow = freshHead(T_MAW); int i = 0; for (id x in ids) { Snd s; if (i < LANES && lib.find(U(x), s)) { PadM &p = shotNow.pads[(size_t)i]; p = PadM(); p.file = s.file; p.name = s.name; p.from = PF_SAMPLE; p.sync = SY_OFF; p.mode = PD_ONCE; p.gain = s.lufs > -60 ? (float)clampv((-12. - s.lufs) * .7, 0., 6.) : 0; /* short blows and shouts are nearly all peak: as they are, nobody hears them over a drop. -70: nobody has listened to it yet */ } i++; } shotDue = true; }
// q: 0 at once, else Q_BEAT.. as in engine/song.h, plus one. up: it is one that leads somewhere, and is to be over on that line
void Control::shot(int i, int q, bool up) { if (i < 0 || i >= LANES) return; if (gs == GS_HOLDING || gs == GS_LANDING) { shotLate.push_back({i, q, up}); return; } Cmd c = cmd(C_SHOT, i, up, 0, 1, q ? q - 1 : 9); Snd s; if (up && lib.findFile(shotNow.pads[(size_t)i].file, s)) c.x = s.sec * e->view.bpm / 60; send(c); }

// ---------------------------------------------------------------- what has been played
void Control::playedNow(int64_t at, int kind) { if (const size_t n = played.size(); rec.on && at == recFrom && n > 1 && played[n - 1].at > at) { Played x = played[n - 2]; x.at = at; x.kind = -1; played.insert(played.end() - 1, x); tellPlayed(); return; }          /* a recording begins, and the next one is only about to come in: it is still the one before that is heard */ const Disc *d = disc(P.record); played.push_back({P.title, d ? d->of : "", d ? d->key : "", P.bpm, d ? d->pitch : -1, at, kind}); played.back().doc = P.doc; if (played.size() > 2000) played.erase(played.begin()); tellPlayed(); if (night.on) nightHeard(kind); }
// Beside the recording: one to read, and one that a player or a burner finds the songs with. from: the frame the recording began on
void Control::playedWrite(const std::string &wav) {
  const std::string base = U([N(wav) stringByDeletingPathExtension]), file = U([N(wav) lastPathComponent]); std::string txt, cue = "FILE \"" + file + "\" WAVE\n"; int n = 0; size_t first = 0; for (size_t i = 0; i < played.size(); i++) if (played[i].at <= recFrom) first = i; auto clean = [](std::string s) { for (char &c : s) if (c == '"' || c == '\n') c = '\''; return s; };
  for (size_t i = first; i < played.size(); i++) { const Played &x = played[i]; if (x.at >= e->clock()) break; /* it would have come in after the end of it */ const double t = std::max(0., (double)(x.at - recFrom) / e->sr); const long f = (long)std::floor(t * 75); char b[64]; std::snprintf(b, sizeof b, "%ld:%02ld:%02ld  ", f / 75 / 3600, f / 75 / 60 % 60, f / 75 % 60); txt += b + x.title + (x.of.empty() || x.title.find(x.of) != std::string::npos ? "" : " (" + x.of + ")"); std::snprintf(b, sizeof b, "  %.0f BPM\n", x.bpm); txt += b; if (++n > 99) continue; std::snprintf(b, sizeof b, "  TRACK %02d AUDIO\n", n); cue += b; cue += "    TITLE \"" + clean(x.title) + "\"\n"; std::snprintf(b, sizeof b, "    INDEX 01 %02ld:%02ld:%02ld\n", f / 75 / 60, f / 75 % 60, f % 75); cue += b; }
  [N(txt) writeToFile:N(base + ".txt") atomically:YES encoding:NSUTF8StringEncoding error:nil]; [N(cue) writeToFile:N(base + ".cue") atomically:YES encoding:NSUTF8StringEncoding error:nil]; playedFile = U([N(base + ".txt") lastPathComponent]); tellPlayed();
}

// ---------------------------------------------------------------- sixty times a second, and what the page asks for
void Control::deckTick() {
  auto told = [&](int s, const Project &p) { Deck &q = decks[s]; const double l = p.cyc ? p.c1 - p.c0 : 0, a = p.cyc ? p.c0 : 0; if (q.key != p.shift || q.loop != l || q.from != a) { q.key = p.shift; q.loop = l; q.from = a; deckDue = true; } }; if (gs != GS_HOLDING) told(deck, P); if (twoPlay()) told(1 - deck, ghost->p); if (!disc(P.record)) looseNow(); if (hotTold != P.record) { hotTold = P.record; deckDue = true; } cueTick();          // key and loop are asked of the songs, so they are right after an Undo, too. The deck that waits keeps what you wish for
  const double t = nowS(); for (int s = 0; s < 2; s++) if (Deck &q = decks[s]; q.stepsAt > 0 && t >= q.stepsAt) { q.stepsAt = 0; Cmd c = cmd(C_DEV, -2 - s, DD_STEPS, 9000 + s * 100 + DV_SHRAPNEL); c.u = q.steps; send(c); }
  for (int s = 0; s < 2; s++) if (Deck &q = decks[s]; q.thenAt > 0 && t >= q.thenAt) { q.thenAt = 0; Cmd c = cmd(C_DEV, -2 - s, DD_STEPS, 9000 + s * 100 + DV_SHRAPNEL); c.u = ~0ull; send(c); }          // sixteen times silence
  if (shotDue) { bool all = true; for (auto &p : shotNow.pads) if (!p.file.empty() && !lib.get(p.file) && !lib.failed(p.file) && !lib.missing(p.file)) all = false; if (all) { shotDue = false; Cmd c = cmd(C_SHOT, -1); c.p = (Thing *)padsFor(shotNow, getter(), e->sr); send(c); } } if (!shotLate.empty() && gs != GS_HOLDING && gs != GS_LANDING) { auto v = std::move(shotLate); shotLate.clear(); for (auto &x : v) shot(x.i, x.q, x.up); }
}
bool Control::deckDo(NSDictionary *j, const std::string &w, const std::string &id, int side) {
  if (w == "loop") deckLoop(side, clampv(D(j[@"n"]), 0., 64.)); else if (w == "jump") deckJump(side, clampv(D(j[@"n"]), -64., 64.)); else if (w == "hot") { if (!j[@"at"]) deckHot(side, I(j[@"i"], -1)); else if (Disc *d = id.empty() ? discOn(side) : disc(id)) hotTo(*d, I(j[@"i"], -1), D(j[@"at"])); } else if (w == "key") deckKey(side, I(j[@"n"]), I(j[@"off"])); else if (w == "fx") deckFx(side, clampv(I(j[@"i"]), 0, (int)FX_WASH), D(j[@"x"]));
  else if (w == "shots") shots(A(j[@"list"])); else if (w == "shot") { const int i = I(j[@"i"], -1); if (I(j[@"off"])) { if (i >= 0 && i < LANES) send(cmd(C_SHOT, i, 2)); } else shot(i, clampv(I(j[@"q"], 1), 0, 3), I(j[@"up"])); } else return false; return true;
}
}  // namespace ch
