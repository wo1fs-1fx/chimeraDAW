// The rest of what two hands do on the DJ page, beside the decks themselves (decks.mm): who plays what while two records play, a build that is held and let go of, which sounds lie on the pads between the decks, and the list of what has been played.
#import "control.h"
#import "util.h"

namespace ch {
// ---------------------------------------------------------------- who plays what
// Every part of the music comes from one of the two. m: a bit for each part (Group) that comes from the one that came in last, or is about to. If nobody is mixing yet, the one that waits comes in with these parts and nothing else.
// While one is giving way to the other by itself, saying this means that nobody leaves any more until you say so. With the crossfader in your hand it only takes parts away, on either side. which: the parts this is about; there, the others stay as they are
void Control::whoseTo(uint8_t m, uint8_t which) {
  m &= (1 << NCREW) - 1; auto with = [&](Next &x) { if (x.hand) { lend(m, which); return; } x.parts = m; x.kind = BL_SLOW; x.bars = std::min(x.bars, 4.); x.grid = 1; for (auto &g : x.go) for (auto &q : g) q.lands = false; };
  if (gs == GS_BLEND) { if (byHand) lend(m, which); else if (blend_.plan.parts) ghostParts(m); else ghostKeep(m); } else if (gs == GS_LANDING && going.disc && !going.back) with(going); else if (next && next->disc && !next->back) with(*next); else if (!ghost && !next && m && canBlend()) { partsNext = m; crateMix(false); partsNext = -1; }
}
// Which parts come from the new one right now
uint8_t Control::whose() const {
  if (gs == GS_BLEND && blend_.plan.parts) return blend_.plan.now; if (gs == GS_LANDING && going.parts >= 0) return (uint8_t)going.parts; if (next && next->parts >= 0) return (uint8_t)next->parts; if (gs != GS_BLEND) return 0; uint8_t m = 0; const int64_t f = e->clock();
  for (int g = 0; g < NCREW; g++) { const float a = byHand ? parts[deck][g] * (.05f + over()) : blend_.plan.share(true, g, f), b = byHand ? parts[1 - deck][g] * (1.05f - over()) : blend_.plan.share(false, g, f); if (a > b) m |= 1 << g; } return m;
}
// The crossfader stays in your hand, and each part is only there on one of the two. lent: those that the new one had to give up. It gets them back as soon as the other one is gone
void Control::lend(uint8_t m, uint8_t which) {
  const int fresh = gs >= GS_LANDING ? deck : 1 - deck; for (int g = 0; g < NCREW; g++) if (which >> g & 1) { const bool in = m >> g & 1; if (!in && parts[fresh][g] > .5f) lent |= 1 << g; if (in) lent &= ~(1 << g); if (parts[fresh][g] != (in ? 1.f : 0.f)) deckPart(fresh, g, in); if (parts[1 - fresh][g] != (in ? 0.f : 1.f)) deckPart(1 - fresh, g, !in); } deckDue = true;
}
// It was on its way by itself, and somebody has said who plays what. The desk goes on with the plan it has, so that nobody falls silent for a moment; only the shares change, on the next beat
void Control::ghostKeep(uint8_t m) {
  Blending &b = blend_; if (!ghost || gs != GS_BLEND || b.plan.kind > BL_DOUBLE || e->desk.view.stage > Desk::BLEND) return; const int64_t now = e->clock(); b.plan.now = whose(); b.plan.parts = true; b.turn = 0; b.until = NEVER;          // an echo, a brake or a cut is over before anybody could change their mind
  ghostCue(now < b.begins() - 2048 ? b.q : -1); { auto o = std::make_unique<Order>(); o->what = Order::GO; o->plan = b.plan; Cmd c = cmd(C_DESK); c.p = (Thing *)o.release(); e->send(c); } ghostParts(m, true);
}
// Said by the page: a part and the deck it is to come from, or all that come from that deck, the rest from the other one
void Control::whoseDo(NSDictionary *j, int side) {
  const bool in = side == (gs >= GS_LANDING ? deck : 1 - deck); uint8_t m = whose(), which = 31; if (j[@"set"]) { m = (uint8_t)I(j[@"set"]); if (!in) m = ~m; } else { which = (uint8_t)(1 << clampv(I(j[@"g"]), 0, (int)NCREW - 1)); m = in ? m | which : m & ~which; } m &= (1 << NCREW) - 1;
  for (int g = 0; g < NCREW; g++) if (const int s = (m >> g & 1) == in ? side : 1 - side; parts[s][g] < .5f && !(byHand || grabbed)) deckPart(s, g, 1);          /* it had been taken away over there, and now it is to come from there */ whoseTo(m, which); whoseAt = nowS();
}

// ---------------------------------------------------------------- hold to build, let go to drop (engine/rise.h)
// The page says every second that somebody still holds it. If the page is gone, so is the hand
void Control::rise(int on) {
  if (on > 1) { if (riseAt > 0) riseAt = nowS(); return; } if (on == 1 && (!running || e->hush || P.sec.empty())) return; riseAt = on == 1 ? nowS() : 0; riseUp = false; auto *o = new Order; o->what = Order::RISE; o->x = (float)on; Cmd c = cmd(C_DESK); c.p = (Thing *)o; send(c);
}

// ---------------------------------------------------------------- what has been played
// Before the first record came in, the song that was open had been heard, too
void Control::playedOpen() { if (!running || P.sec.empty() || (!played.empty() && played.back().doc == P.doc)) return; const Disc *d = disc(P.record); played.push_back({P.title, d ? d->of : "", d ? d->key : "", P.bpm, d ? d->pitch : -1, openedAt, -1, P.doc}); }
void Control::tellPlayed() {
  NSMutableArray *l = [NSMutableArray new]; for (auto &x : played) [l addObject:@[N(x.title), N(x.of), N(x.key), @(x.bpm), @(x.pitch), @((double)(x.at - recFrom) / e->sr), @(x.kind)]]; tell(@{@"t": @"played", @"list": l, @"rec": @(rec.on.load()), @"file": N(playedFile)});          // file: the list that was written beside the last recording
}

// ---------------------------------------------------------------- which sounds lie on the pads between the decks. Kept with the crate, and only if somebody has chosen
NSDictionary *Control::withShots(NSDictionary *o) const { if (crate.shots.empty()) return o; NSMutableDictionary *a = [o mutableCopy], *s = [O(o[@"set"]) mutableCopy]; NSMutableArray *l = [NSMutableArray new]; for (auto &x : crate.shots) [l addObject:N(x)]; s[@"shots"] = l; a[@"set"] = s; return a; }
void Control::readShots(id l) { crate.shots.clear(); for (id x in A(l)) if (crate.shots.size() < 8) crate.shots.push_back(cut(U(x), 48)); }

// ---------------------------------------------------------------- sixty times a second
void Control::boothTick() {
  const double t = nowS(); if (docSeen != P.doc || runSeen != running) { docSeen = P.doc; runSeen = running; openedAt = e->clock(); }
  if (riseAt > 0) { if (e->desk.view.rise == Rise::HELD) riseUp = true; if (!running) riseAt = 0; else if (riseUp && e->desk.view.rise > Rise::HELD) riseAt = 0;          /* a record has landed, and it has dropped with that. Right after it was taken hold of, that can still be the last one, which is dying away */ else if (t - riseAt > 2.5) rise(0); } if (const int r = e->desk.view.rise; r != riseTold) { riseTold = r; deckDue = true; }
  if (lent && (gs == GS_NONE || gs >= GS_LEAVING || (gs == GS_BLEND && e->desk.view.stage >= Desk::TAIL))) { for (int g = 0; g < NCREW; g++) if (lent >> g & 1) deckPart(deck, g, 1); lent = 0; deckDue = true; }          // the other one is gone: the new one has everything back
  if ((crate.automatic || night.on) && gs == GS_BLEND && blend_.plan.parts && blend_.plan.now != (1 << NCREW) - 1 && t - whoseAt > 64 * 60 / std::max(40., (double)e->view.bpm)) { whoseAt = t; whoseTo(31); }          // the mix goes on by itself, so after sixteen bars in which nobody has said anything this one does, too
}
bool Control::boothDo(NSDictionary *j, const std::string &w, int side) {
  if (w == "whose") whoseDo(j, side); else if (w == "build") rise(clampv(I(j[@"on"]), -1, 2)); else if (w == "list") { tellPlayed(); return false; } else if (w == "set") { if (j[@"shots"]) { readShots(j[@"shots"]); crateDue = true; } return false; }
  else if (w == "mix" && U(j[@"id"]).empty() && !cued && gs == GS_BLEND && blend_.plan.parts) { whoseTo((1 << NCREW) - 1); return true; }          /* two are playing, each its share. This one says it is time: everything comes from the new one */ else return false; return true;
}
}  // namespace ch
