// Control, continued: recording what you play by hand, and keeping what you played while nobody was recording. Where a key goes in a pattern, and how far beside its step, is worked out in
// engine/played.h. In here is what that needs to know: when the key was pressed, which pattern was heard at that moment, and how you want it kept. And the count-in and the click that go with it.
#import "control.h"
#import "util.h"

namespace ch {
// ---------------------------------------------------------------- how it is kept. That is yours and not the song's, so it stays with the app
void Control::takesOpen() { if (NSData *d = [NSData dataWithContentsOfFile:N(support + "/recording.json")]) if (id j = [NSJSONSerialization JSONObjectWithData:d options:0 error:nil]; [j isKindOfClass:NSDictionary.class]) takesRead(j); }
void Control::takesRead(NSDictionary *d) { how.as = clampv(I(d[@"as"], how.as), (int)AS_PLAYED, (int)AS_8T); how.tight = clampv(I(d[@"tight"], how.tight), 0, 100); how.over = I(d[@"over"], how.over) != 0; how.count = clampv(I(d[@"count"], how.count), 0, 2); how.click = I(d[@"click"], how.click) != 0; }
NSDictionary *Control::takesJson() const { return @{@"as": @(how.as), @"tight": @(how.tight), @"over": @(how.over), @"count": @(how.count), @"click": @(how.click)}; }
// The metronome: whenever the song plays, or only while something is being recorded. The count-in has a click of its own (engine.h), so it is heard either way
void Control::clickNow() { send(cmd(C_CLICK, 0, clicking || (taking && how.click))); }

// ---------------------------------------------------------------- when a key was pressed
// The beat that was heard at that moment. The Mac says when it was: `at` in milliseconds since 1970, from a window, `ht` on the Mac's own clock, from a MIDI keyboard. And what was heard then had been made before: the speakers,
// the buffer and the limiter hold it back. What is said to be older than a second is not believed
double Control::keyBeat(NSDictionary *j) const {
  double ago = j[@"ht"] ? ((double)mach_absolute_time() - D(j[@"ht"])) * e->tick2s : j[@"at"] ? NSDate.date.timeIntervalSince1970 - D(j[@"at"]) / 1000 : 0; if (!(ago > 0 && ago < 1)) ago = 0;
  auto &v = e->view; const auto Q = std::memory_order_acquire; uint64_t t0 = 0; double beat = 0; for (int i = 0; i < 4; i++) { t0 = v.host.load(Q); beat = v.beat.load(Q); if (v.host.load(Q) == t0) break; }          // both from the same buffer
  return beat + (std::min((double)(mach_absolute_time() - t0) * e->tick2s, .2) - ago - lateness() - (double)(v.block.load(Q) + v.usual.load(Q)) / e->sr) * v.bpm.load(Q) / 60;
}
// Which pattern a track played at that beat, and where it began. The engine is ahead of what is heard, so on a section's last beat it may already be in the next one: what is played then belongs to what was heard
void Control::patternAt(int h, double beat, int &l, double &org) { l = -1; org = 0; Head *q = at(h); if (!q) return; l = q->cur; org = q->origin; if (auto t = turns.find(h); t != turns.end() && t->second.was && beat < t->second.from - STEP_BEATS / 2) { l = t->second.l0; org = t->second.o0; } if (l >= P.heads[h].patterns()) { l = -1; org = e->view.start.load(); }          /* it follows its sections again, or Undo took that pattern away, and it is only played on until the next bar */ if (l < 0) { if (P.heads[h].regs) layUnder(h, beat, l, org); else l = P.sec[(size_t)cur()].letter[h]; } }
// An empty one, and rather one that no section plays: that one may be empty on purpose
int Control::emptyFor(int h) { if (P.heads[h].regs) return layFree(h); auto &t = P.heads[h].letters; for (const bool any : {false, true}) for (int i = 0; i < LETTERS; i++) if (noNotes(t[(size_t)i]) && (any || std::none_of(P.sec.begin(), P.sec.end(), [&](const Section &s) { return s.letter[h] == i; }))) return i; return -1; }
static bool oneVoice(int t) { return t == T_SERPENT || t == T_BREATH || t == T_BEHEMOTH || t == T_BASILISK; }          // it plays one note at a time, and listens to the first lane alone
static Step stepOf(int type, const PlayedKey &k, int nudge) { Step s; s.on = 1; s.vel = (uint8_t)clampv((int)std::lrint(k.vel * 100), 5, 100); s.deg = (int8_t)clampv(k.deg, -28, 63); s.flags = k.flags; s.nudge = (int8_t)nudge; s.gate = type == T_HAMMER ? 2 : k.to < 0 ? 4 : (uint8_t)clampv((int)std::lrint((k.to - k.at) * 16), 1, 255); return s; }

// ---------------------------------------------------------------- keys
// Another song came, or a record from the decks: that one is not recorded into. If it was still counting, there is nothing left to count for. Asked before every key as well, or one that comes in the same moment would still go into it
void Control::strayed() { if (!taking || takeDoc == P.doc) return; const bool c = counting; held.clear(); takeOff(); if (c) { Cmd k = cmd(C_RUN, 0, 1); k.x = -1; send(k); } }
void Control::keyDown(PlayedKey k, double grid) {
  strayed(); HeadM &m = P.heads[k.h]; if (!at(k.h) || m.type == T_TRACK || m.type == T_NERVE || m.type == T_OMEN || m.type == T_LOOP || m.type == T_GROUP) return; if (grid > 0 && running && !counting) k.at = lineFor(grid);
  if (counting) { early.push_back(k); return; } if (taking) { takeKey(k); return; } if (ringDoc != P.doc) { ring.clear(); ringDoc = P.doc; } patternAt(k.h, k.at, k.l, k.org); k.free = !running; ring.push_back(k); if (ring.size() > 2000) ring.pop_front();
}
void Control::keyUp(int h, int key, double beat, double grid) {
  strayed(); if (grid > 0 && running && !counting) beat = lineFor(grid) + std::min(grid, STEP_BEATS) * .98; auto end = [&](auto &v) { for (auto k = v.rbegin(); k != v.rend(); ++k) if (k->h == h && k->key == key && k->to < 0) { k->to = beat; return; } }; end(early); end(ring);
  for (size_t i = 0; i < held.size(); i++) if (held[i].h == h && held[i].key == key) { const Held z = held[i]; held.erase(held.begin() + (long)i); letGo(z, beat); return; }
}
// The line a key waits for, if it was told to wait (engine.h: C_PLAY)
double Control::lineFor(double g) const { const double s = e->view.start.load(), b = e->view.beat.load() - s; return s + std::ceil(b / g - 1e-6) * g; }
void Control::letGo(const Held &z, double beat) { auto it = P.heads.find(z.h); if (it == P.heads.end() || it->second.type == T_HAMMER || z.l >= it->second.patterns()) return; Letter &t = it->second.pat(z.l); Step s = t.lane[z.lane].s[z.i]; if (!s.on || s.deg != z.s.deg || s.vel != z.s.vel) return;          /* it was taken back meanwhile, and what is there now is another one */ s.gate = (uint8_t)clampv((int)std::lrint((beat - z.at) * 16), 1, std::min(255, spanOf(t) * 4)); putStep(z.h, z.l, z.lane, z.i, s, z.due); }          // held longer than the pattern is, it would run into itself

// ---------------------------------------------------------------- into the pattern that plays
void Control::takeKey(const PlayedKey &k) {
  HeadM &m = P.heads[k.h]; int l; double org; patternAt(k.h, k.at, l, org); if (l < 0 && m.regs) { layNew(k.h, k.at, l, org); if (l < 0) return; }          /* there is no region here, so it gets one, as long as there is room for it */ const int own = l < 0 ? emptyFor(k.h) : -1; if (l < 0 && own < 0) { if (nowS() - restedAt > 3) { restedAt = nowS(); toast(m.name + " rests in this section, and all eight of its patterns have something in them. Clear one, and it can be recorded into", true); } return; }
  if (!takeSnapped || takeSteps != steps) { snap(""); takeSnapped = true; takeSteps = steps; tellUndo(); } if (own >= 0) { l = own; P.sec[(size_t)cur()].letter[k.h] = (int8_t)l; song(); tellSong(); }          // it rests here: it gets a pattern of its own. A whole take is one step of Undo, and what else you did in the meantime is another
  Letter &t = m.pat(l); const Landing z = landsOn((k.at - org) / STEP_BEATS, P.swing, how.as, how.tight * .01f); const int n = spanOf(t); Wipe *w = nullptr;
  if (how.over) { for (Wipe &q : wipes) if (q.h == k.h && q.l == l) w = &q; if (!w) { for (int a = 0; a < LANES; a++) if (const Lane was = t.lane[a]; !noNotes(was)) { unroll(t.lane[a], n); laneTo(k.h, l, a, was, -1); } wipes.push_back({k.h, l, org, z.k}); w = &wipes.back(); } }          // a lane that goes round several times in the pattern is written out first: only what is passed goes, and not its other rounds with it
  const Step s = stepOf(m.type, k, z.nudge); const Letter was = t; const Laid p = layStep(t, z.k, s, n, oneVoice(m.type), hasPads(m.type) ? k.key & 7 : -1); laneTo(k.h, l, p.lane, was.lane[p.lane], p.i);
  if (w) { const size_t at = (size_t)(p.lane * STEPS + p.i); if (Step old = was.lane[p.lane].s[p.i]; old.on && !w->done[at]) { old.on = 0; Cmd c = cmd(C_STEP, k.h, l, p.lane << 8 | p.i); c.s = old; send(c); } w->done.set(at); wipe(*w); }          // what was on this very step is not heard once more before the new one takes its place
  const double due = org + (z.k ? z.at : std::max(0., z.at)) * STEP_BEATS; putStep(k.h, l, p.lane, p.i, s, due); if (held.size() < 64) held.push_back({k.h, k.key, l, p.lane, p.i, k.at, due, s});
}
// A lane that was written out, or made as long as its pattern, before a note came into it: the engine and the windows are told what is different. but: that step is on its way by itself
void Control::laneTo(int h, int l, int a, const Lane &was, int but) {
  const Lane &n = P.heads[h].pat(l).lane[a]; for (int i = 0; i < STEPS; i++) if (i != but && std::memcmp(&n.s[i], &was.s[i], sizeof(Step)) && (n.s[i].on || was.s[i].on)) putNow(h, l, a, i, n.s[i]); if (n.len == was.len && n.turn == was.turn) return;
  Cmd c = cmd(C_LANE, h, l, a); c.u = (uint64_t)n.len | (uint64_t)n.turn << 8 | (uint64_t)n.mute << 16; send(c); tell(@{@"t": @"lane", @"h": @(h), @"l": @(l), @"n": @(a), @"len": @(n.len), @"turn": @(n.turn), @"mute": @(n.mute)});
}
void Control::putNow(int h, int l, int a, int i, const Step &s) { putStep(h, l, a, i, s, -1e30); }
// Replace: what the pattern had goes, step by step, as the song comes to it for the first time since you began to play. What it doesn't get to stays. It looks a little ahead, or a step would be heard once more before it is gone
void Control::wipe(Wipe &w) {
  Head *q = at(w.h); auto it = P.heads.find(w.h); if (!q || it == P.heads.end() || q->cur != w.l || w.l >= it->second.patterns()) return; const double beat = e->view.beat.load(); if (std::fabs(q->origin - w.org) > 1e-6) { w.org = q->origin; w.k = std::max(0L, (long)std::floor((beat - w.org) / STEP_BEATS)); } Letter &t = it->second.pat(w.l);
  for (const long to = (long)std::floor((beat + .2 - w.org) / STEP_BEATS + .75); w.k <= to; w.k++) for (int a = 0; a < LANES; a++) { const int i = (int)laneStep(t.lane[a], (uint32_t)w.k); if (w.done[(size_t)(a * STEPS + i)]) continue; w.done.set((size_t)(a * STEPS + i)); if (Step s = t.lane[a].s[i]; s.on) { s.on = 0; putNow(w.h, w.l, a, i, s); } }
}
// Once a frame of the windows
void Control::takesTick() {
  const bool still = e->view.still.load(); for (auto &[s, m] : P.heads) if (Head *q = s < USERHEADS ? at(s) : nullptr) { Turn &t = turns[s]; if (still) { t = {q->cur, 0, q->origin}; continue; } if (q->cur == t.l && std::fabs(q->origin - t.o) < 1e-6) { t.ran = true; continue; } if (t.ran) { t.was = true; t.l0 = t.l; t.o0 = t.o; t.from = q->since; } t.l = q->cur; t.o = q->origin; t.ran = true; }
  strayed(); if (counting) { if (const double g = e->view.goAt.load(); g < 1e29) goBeat = g; else if (!still && (goBeat < 1e29 || nowS() - countedAt > 2)) { counting = false; const std::vector<PlayedKey> v = std::move(early); early.clear(); for (const PlayedKey &k : v) if (taking && k.at > goBeat - .5) { takeKey(k); if (k.to >= 0) keyUp(k.h, k.key, k.to, 0); } } }          // a hand that comes in with the first beat is often a little early: what was played in the last eighth of the count is that beat
  if (taking) for (Wipe &w : wipes) wipe(w);
}
// A track goes. Another one may get its place, and nobody has played that yet
void Control::forget(int h) { auto of = [&](const auto &x) { return x.h == h; }; std::erase_if(ring, of); std::erase_if(early, of); std::erase_if(held, of); std::erase_if(wipes, of); turns.erase(h); phrases.erase(h); }
void Control::takesFrame(std::vector<uint8_t> &b) { if (!counting || goBeat > 1e29) return; Block(b, "TAKE") << (float)(goBeat - keyBeat(@{})) << (int32_t)how.count; }          // how many beats of the count are still to come, and how many bars it is

// ---------------------------------------------------------------- what was just played by hand becomes a pattern, though nobody was recording it
void Control::keepPlayed() {
  if (taking) { toast("What you play is being recorded already"); return; } if (ringDoc != P.doc) ring.clear(); while (!ring.empty() && !P.heads.count(ring.back().h)) ring.pop_back(); if (ring.empty()) { toast("Nothing has been played by hand yet. Play some notes or pads, and then this makes a pattern of them", true); return; }
  const int h = ring.back().h, c = cur(); HeadM &m = P.heads[h]; Kept &z = phrases[h]; const Letter *had = m.pattern(z.l); const bool is = z.doc == P.doc && had && std::memcmp((void *)had, (void *)&z.was, sizeof(Letter)); std::vector<PlayedKey> v;          // is: what was kept last is still there. If it was undone, and nothing has been played since, it can be kept again
  for (const bool again : {false, true}) if (v.empty() && !(again && is)) for (PlayedKey k : ring) if (k.h == h && (z.doc != P.doc || (again ? k.at >= z.from : k.at > z.at))) { if (k.to < 0) k.to = std::max(k.at + .05, keyBeat(@{})); v.push_back(k); } if (v.empty()) { toast("That is kept already. Play something new first"); return; }
  const PlayedKey &last = v.back(); int now = P.sec[(size_t)c].letter[h]; if (double o = 0; m.regs) layUnder(h, e->view.beat.load(), now, o); const Letter *over = m.pattern(last.l); const bool add = !how.over && !last.free && last.l >= 0 && over && !noNotes(*over); const Phrase p = phraseOf(v, P.swing, how.as, how.tight * .01f, add ? spanOf(*over) : 0);          // add: it was played over a pattern, and that is how it is kept
  int to = now; if (now < 0 || !noNotes(*m.pattern(now))) { to = emptyFor(h); if (to < 0 && add) to = last.l; } if (to < 0) { toast((m.regs ? "All 26 patterns of " : "All eight patterns of ") + m.name + " have something in them. Clear one, and what you played can go there", true); return; }
  snap(""); z = {to, P.doc, v.front().at, last.at, m.pat(to)}; Letter t; if (add) t = m.pat(last.l); else for (Lane &n : t.lane) n.len = (uint8_t)p.steps; for (auto &q : p.hit) { const PlayedKey &k = v[q.i]; Step s = stepOf(m.type, k, q.nudge); s.gate = (uint8_t)std::min<int>(s.gate, std::min(255, p.steps * 4)); layStep(t, q.k, s, p.steps, oneVoice(m.type), hasPads(m.type) ? k.key & 7 : -1); }
  m.pat(to) = t; letters(h); if (m.regs && now != to) layKept(h, to, p, v, add); tellHead(h); if (now != to && !m.regs) { P.sec[(size_t)c].letter[h] = (int8_t)to; song(); tellSong(); } tell(@{@"t": @"phrase", @"h": @(h), @"l": @(to), @"steps": @(p.steps), @"n": @(p.hit.size()), @"add": @(add), @"was": @(now), @"s": @(c)});
}

bool Control::takesDo(NSDictionary *j, const std::string &c) {
  if (c == "click") { clicking = I(j[@"on"], !clicking); clickNow(); tell(@{@"t": @"click", @"on": @(clicking)}); }
  else if (c == "take") { const bool on = I(j[@"on"], !taking); if (!on && counting) run(false); else if (!on) takeOff(); else if (!taking && !soundWait(j) && soundRoll()) { taking = true; takeSnapped = false; takeDoc = P.doc; tell(@{@"t": @"take", @"on": @YES}); clickNow(); if (!running) run(true, D(j[@"at"], -1), how.count); } }          // called off while it is still counting, nothing begins
  else if (c == "taking") { takesRead(j); clickNow(); if (!support.empty()) [[NSJSONSerialization dataWithJSONObject:takesJson() options:0 error:nil] writeToFile:N(support + "/recording.json") atomically:YES]; tell(@{@"t": @"taking", @"v": takesJson()}); }
  else if (c == "phrase") keepPlayed(); else return false; return true;
}
}  // namespace ch
