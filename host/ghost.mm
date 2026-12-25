// From one song to the next while the music plays, and both of them on one beat.
//
// The song that is playing is built once more on an engine of its own, a ghost. That catches up with what is heard, unheard, until it plays exactly the same; then it takes over, and
// nobody notices. Now the engine you hear everything through is free: it gets the new song, is put on the bar the old one is in, and comes in. As long as there are two,
// both take their tempo from the same line, counted in frames, so they cannot drift.
#import "control.h"
#import "util.h"

namespace ch {
// ================================================================ on the ghost's own thread
static double at0Of(const Project &p, int s) { double a = 0; for (int i = 0; i < s && i < (int)p.sec.size(); i++) a += std::max<int>(1, p.sec[(size_t)i].bars) * 4.; return a; }
void Ghost::work(Engine &M) {
  const Flush f; pthread_setname_np("chimera.ghost"); pthread_set_qos_class_self_np(QOS_CLASS_USER_INTERACTIVE, 0); Engine &E = *e; constexpr int B = 512; std::vector<float> L(B), R(B); const int64_t ahead = (int64_t)(AHEAD * E.sr);
  auto step = [&](int n = B) { E.process(L.data(), R.data(), n, false); Trash t; while (E.out.pop(t)) junk.push_back(t); }; auto run = [&](bool on, double at) { Cmd k; k.type = C_RUN; k.b = on; k.x = at; E.apply(k); }; auto follow = [&](bool on) { Cmd k; k.type = C_FOLLOW; k.b = on; E.apply(k); };
  E.hushG = E.outV = 1; for (int i = 0; i < settle && !stop; i++) step(); bool lost = true;          // everyone takes their seat, the knobs settle and the reverb's room comes in
  Look look; for (int i = 0; i < USERHEADS; i++) if (E.head[i] && E.head[i]->type != T_PLUGIN) look.h[i].reset(makeHead(E.head[i]->type, (float)E.sr));
  auto ask = [&] { look.there = false; M.look.store(&look, std::memory_order_release); for (int i = 0; !look.there.load(std::memory_order_acquire); i++) { if ((stop || i > 2000) && M.look.exchange(nullptr)) return false; usleep(500); } return true; };          // what is sounding over there, at this moment
  while (!stop) {
    if (lost || astray.exchange(false)) {
      ready = false; if (!lost) { run(false, 0); step(); } ring.from = NEVER; ring.to = -NEVER; lost = !ask() || !look.steady; if (lost) { usleep(8000); continue; } E.bpm = E.bpmT = look.bpm; const Spot s = look.spot; const double bps = s.bpm / 60, at = at0Of(p, s.cur) + s.into, pull = s.cur < (int)p.sec.size() && p.sec[(size_t)s.cur].fill == G_REWIND ? 4.5 - Engine::rewound(4, 4, 99) - (std::max<int>(1, p.sec[(size_t)s.cur].bars) * 4. - s.into) : 0, pre = std::min(std::max(12., pull), at);          /* pull: at the end of a section a record can be pulled back over what was played fourteen beats before that (engine.h, rewound). It has to have been played here, too, or there is only silence to pull */ const bool paced = p.paced(); const int64_t n = paced ? p.framesOn(at - pre, at, E.sr) : (int64_t)std::floor(pre / bps * E.sr);
      E.view.frames = (uint64_t)(s.frame - n); E.song.lap = s.lap; E.song.way = false; follow(true);          /* it may begin in the section before the one it is held in, or before the one its way has come to */ run(true, paced ? at - pre : at - n * bps / E.sr); began = s.frame; from = at; path = s.path;          // from a few bars before where the song was at that moment: what is still ringing from then belongs to it
      while (!stop && E.clock() < s.frame) step((int)std::min<int64_t>(B, s.frame - E.clock())); E.song.way = p.way; E.song.gone = path.gone; E.song.turns = path.turns; E.song.going = path.on; E.song.laps = look.spot.laps; follow(goesOn); for (int i = 0; i < USERHEADS; i++) if (look.h[i] && E.head[i] && E.head[i]->type == look.h[i]->type) E.head[i]->like(*look.h[i]);          // and there everybody takes over the place of the one they are standing in for
    }
    const int64_t now = M.clock(), c = E.clock(); if (c >= now + ahead) { ready = true; usleep(2000); continue; }
    step(); ring.late = E.mixLate(); if (c + B > now - 8192) ring.put(c, L.data(), R.data(), B, E.t.b, E.t.org);
  }
}

// ================================================================ on the main thread
// Where on its line a song is, some beats further on: round its cycle, round the section it is held in, along its way through the sections, or from its end back to its top. way: how far that has come, and then how far it has come there
static double walk(const Project &p, double at, double beats, Path &way) {
  if (p.follow && !p.cyc && p.roams() && way.cur >= 0 && way.cur < (int)p.sec.size()) { auto len = [&] { return std::max<int>(1, p.sec[(size_t)way.cur].bars) * 4.; }; double x = std::max(0., at - at0Of(p, way.cur)) + beats; for (int i = 0; i < 100000 && x >= len() - 1e-9; i++) { x -= len(); way = p.step(way); } return at0Of(p, way.cur) + std::max(0., x); }
  const double all = std::max(4., p.total()), x = at + beats; if (p.cyc && at < p.c1 - 1e-6) return x < p.c1 - 1e-9 ? x : p.c0 + std::fmod(x - p.c1, std::max(1. / 32, p.c1 - p.c0));
  if (!p.follow && !p.cyc) { double a = 0; for (auto &s : p.sec) { const double n = std::max<int>(1, s.bars) * 4.; if (at < a + n - 1e-9) return a + std::fmod(x - a, n); a += n; } } return x < all - 1e-9 ? x : std::fmod(x, all);
}
// How many beats there are from a place to the next line of so many bars, counted from the start of the section it is in. The end of the section is one, too
static double toLine(const Project &p, double at, double bars) { double a = 0; for (auto &s : p.sec) { const double n = std::max<int>(1, s.bars) * 4.; if (at < a + n - 1e-6) return std::max(0., std::min(a + std::ceil((at - a) / (bars * 4) - 1e-6) * bars * 4, a + n) - at); a += n; } return 0; }
// At what pace of its own a song goes at a place on its line. The engine says the same (engine/song.h, pace)
static double paceOf(const Project &p, double at) { double a = 0; for (size_t i = 0; i < p.sec.size(); i++) { const Section &s = p.sec[i]; const double n = std::max<int>(1, s.bars) * 4.; if (at < a + n - 1e-6 || i + 1 == p.sec.size()) { const double d = clampv(at - a, 0., n), hold = s.ramp > 0 ? std::max(0., n - 4. * s.ramp) : 0, u = d <= hold ? 0 : (d - hold) / std::max(1e-9, n - hold); return clampv((double)s.tempo + (s.tempoEnd - s.tempo) * u, .25, 2.); } a += n; } return 1; }
static std::unique_ptr<Order> orderOf(Order::What w) { auto o = std::make_unique<Order>(); o->what = w; return o; }
static Cmd handed(CmdType t, Thing *x, int b = 0) { Cmd c = cmd(t, 0, b); c.p = x; return c; }

Next Control::nextFrom(NSDictionary *j) const {
  Next x; NSDictionary *b = O(j[@"blend"]); if (!b.count) return x; x.blend = true; x.kind = clampv(I(b[@"kind"]), 0, (int)NBLENDS - 1); x.bars = clampv(D(b[@"bars"], 8), 1., 64.); x.grid = clampv(D(b[@"grid"], 1), 1., 32.); x.clash = I(b[@"clash"]); if (const int q = b[@"q"] ? I(b[@"q"], -1) : -1; phrased(q) || q == Q_END) x.line = q;
  for (int i = 0; i < 2; i++) for (id q in A(b[i ? @"go0" : @"go"])) { NSArray *a = A(q); x.go[i].push_back(a.count >= 2 ? Place{I(a[0], -1), D(a[1]), a.count > 2 && I(a[2])} : Place()); if (x.go[i].size() > 6000) break; } return x;
}
bool Control::canBlend() const { return running && !e->hush && !P.sec.empty() && !e->view.still && (e->clock() != ghostSaw || nowS() - ghostSawAt < .5); }          // ghostSaw: is anybody asking the engine for sound? Its clock stood at that when it last moved, which was then
void Control::ghostStart() {
  if (drift.on) { drift.on = false; Cmd c = cmd(C_TEMPO, 0, 1); c.x = e->view.bpm; e->send(c); }          // it was on its way to a tempo of its own: it stays at the one it has got to
  auto g = std::make_unique<Ghost>(); capture(); g->p = P; g->p.bent = true; for (auto &[s, m] : g->p.heads) for (auto &c : m.clips) if (c.sync == SY_OFF) { c.sync = SY_PITCH; c.bpm = P.bpm; }          // what goes at a speed of its own goes on at the one it has now, and follows from there
  Bounce job; job.p = g->p; Project q = g->p; g->goesOn = P.follow; job.way = P.way; g->e = shadow(q, {}, job, false); g->settle = job.settle; g->e->bare = true; crewTo(*g->e, deck); ghost = std::move(g); ghost->start(*e); gs = GS_GETTING; gsAt = nowS(); blend_ = Blending();
}
// Which part of the song each track is
Group Control::crewOf(const Project &p, int slot) { static const Group G[] = {GP_MUSIC, GP_DRUMS, GP_BASS, GP_VOICE, GP_MUSIC, GP_FX, GP_FX}; return G[clampv(roleFor(p, slot), 0, 6)]; }
// A track that is new, or has become something else, is told where it belongs
void Control::crewLook() { if (gs != GS_NONE && gs < GS_BLEND) return; for (auto &[s, m] : P.heads) if (s < USERHEADS) { const uint8_t g = (uint8_t)crewOf(P, s); if (g != crewNow[s]) { crewNow[s] = g; e->send(cmd(C_CREW, s, g)); } } }
void Control::crewTo(Engine &to, int side) { const bool mine = &to == e; for (auto &[s, m] : P.heads) if (s < USERHEADS) { const Group g = crewOf(P, s); if (mine) crewNow[s] = (uint8_t)g; to.send(cmd(C_CREW, s, g)); } for (int g = 0; g < NCREW; g++) to.send(cmd(C_CREW, -1, g, 0, parts[side][g])); }          // side: on which deck it is, because each of them has switches for the parts of its song
void Control::blendTo(Next x) {
  sweep.on = false; const bool had = next != nullptr; x.over = had ? next->over : gs == GS_LANDING && !backing(); auto put = [&] { next = std::make_unique<Next>(std::move(x)); }; if (!ghost) { put(); ghostStart(); tellBlend(); return; }
  if (gs == GS_BLEND) {                      // two are playing already. If the one that was coming in is hardly there yet, it makes room; or else the old one goes, and the one that came in is the old one now
    const int64_t left = blend_.plan.mid - (int64_t)(1.5 * blend_.plan.beat) - e->clock(); const bool waits = !byHand && ghostPlace() >= 0 && blend_.begins() - e->clock() > (int64_t)((Ghost::AHEAD + .1) * e->sr) /* nobody has heard anything of it yet, whichever way it was to come */, early = e->desk.view.stage <= Desk::BLEND && (byHand ? e->desk.view.u < .3f : waits || (blend_.plan.kind <= BL_BUILD && (left > (int64_t)((Ghost::AHEAD + .1) * e->sr) || e->clock() < blend_.plan.start - 2048))); x.of = early && !blend_.keep; x.over = waits && early && !blend_.keep; put(); if (early) { if (waits) ghost->e->send(handed(C_SIDE, nullptr, 0)); e->send(handed(C_DESK, orderOf(Order::HOLD).release())); fxClear(deck, false); gs = GS_HOLDING; gsAt = nowS(); } else ghostLeave(); tellBlend(); return;
  }
  x.of = had || (gs < GS_BLEND && !backing()); put(); if (gs == GS_LANDING) { gs = GS_HOLDING; gsAt = nowS() - 1; } tellBlend();
}
void Control::ghostLeave() { sweep.on = false; e->send(handed(C_SIDE, nullptr, 0)); e->send(handed(C_DESK, orderOf(Order::LEAVE).release())); gs = GS_LEAVING; gsAt = nowS(); byHand = false; }
// One of them has to go, now: Stop, Undo, another song is opened. land: what was on its way comes in without any ado
void Control::ghostAway(bool land) {
  if (!ghost) return; auto x = std::move(next); if (gs == GS_GETTING) { ghost.reset(); gs = GS_NONE; homeward(); } else if (gs != GS_LEAVING && gs != GS_ENDING) ghostLeave(); if (x && land) this->land(*x); tellBlend();
}
// One song, and it may not be at its own tempo yet: it was kept at that of another one, by hand, or it was cut short on the way. It gets there over the next eight bars, or with whatever comes in next
void Control::homeward() {
  const Spot s = e->spot(); const double v = s.bpm / (P.paced() ? paceOf(P, at0Of(P, s.cur) + s.into) : 1); const bool off = std::fabs(v / P.bpm - 1) > .002; Cmd c = cmd(C_TEMPO, 0, 1); c.x = off ? v : P.bpm; e->send(c); drift.on = false; if (off) drift = {true, nowS(), 32 * 60 / P.bpm, v, P.bpm};
}
// Nobody hears it, or it is another song that starts from its top: there is nothing to be smooth about
void Control::ownTempo() { drift.on = false; e->send(handed(C_CUE, nullptr)); Cmd c = cmd(C_TEMPO, 0, 1); c.x = P.bpm; e->send(c); }
void Control::ghostEnd() {                   // the old one is gone: one song, with a tempo of its own
  sweep.on = false; left.reset(); e->send(handed(C_DESK, orderOf(Order::DROP).release())); e->send(handed(C_CUE, nullptr)); e->send(handed(C_SIDE, nullptr, 0)); homeward(); { auto o = orderOf(Order::TRIM); o->side = deck; o->x = 1; o->at = (int64_t)(32 * 60 / P.bpm * e->sr); e->send(handed(C_DESK, o.release())); }          /* it goes back to the loudness it was made with, as slowly as to its tempo */ gs = GS_ENDING; byHand = grabbed = false; deckClear(1 - deck); fxClear(1 - deck, true);
  if (P.bent) { P.bent = false; bool own = false; for (auto &[s, m] : P.heads) for (auto &c : m.clips) own |= c.sync == SY_OFF; if (own) pushSong(*e, P, -1, getter()); }
}
// Is everybody of the new song there, and every sound it plays?
bool Control::landed_() { if (!waiting.empty()) return false; for (auto &[s, m] : P.heads) if (s < USERHEADS && !e->head[s] && placed.count(s)) return false; return there(lib, P); }
bool Control::there(Library &l, const Project &p) { bool all = true; auto ask = [&](const std::string &f) { if (!f.empty() && !l.get(f) && !l.failed(f) && !l.missing(f)) all = false; }; for (auto &[s, m] : p.heads) { for (auto &c : m.clips) if (p.startOf(c.sec) >= 0) { if (c.tk) for (auto &x : c.tk->comp) ask(c.tk->by(x.take)->file); else ask(c.file); } if (hasPads(m.type)) for (auto &q : m.pads) ask(q.file); } return all; }          // asks for all of them, so that they come at the same time
void Control::ghostGo(const Next &x) {
  Ghost &G = *ghost; Blending &b = blend_; const double sr = e->sr; const Spot s = G.e->spot(); const int64_t now = e->clock(), soon = now + std::max<int64_t>(2048, 3 * (int64_t)e->view.block.load()); b.at = b.since = s.frame; b.place = b.done = at0Of(G.p, s.cur) + s.into; b.path = s.path; if (!b.set) { b.line = Glide(); b.line.add(s.frame, b.v0); } b.set = true;
  const double v0 = b.line.at((double)G.e->clock()); const bool two = x.kind <= BL_DOUBLE || x.hand; b.keep = x.back != 0;
  auto U = [&](int64_t f) { return b.beats(f, sr); }; auto at = [&](double u) { b.to = b.path; return walk(G.p, b.place, u - b.place, b.to); }; const double beatNow = v0 / 60;          // U: beats of the old song at a frame. at: where on its line that is
  double u0 = U(G.p.paced() ? std::max(soon, b.levelled + 1024) : soon); if (x.kind >= BL_DOUBLE) { u0 += x.kind == BL_DOUBLE ? (Ghost::AHEAD + .15) * beatNow : x.kind == BL_BRAKE ? 2 + (x.spin ? 1.6 * beatNow : 0) : x.kind == BL_ECHO ? 1 : 0; u0 += x.line >= 0 ? lineIn(G.p, s, u0 - b.place, x.line) : toLine(G.p, at(u0), x.grid); }
  const Place only = x.disc && x.go[0].size() == 1 ? x.go[0][0] : Place(); if (x.disc && !x.hand && !only.lands && x.kind < BL_DOUBLE) u0 += toLine(G.p, at(u0), x.grid);          /* a record begins on a line, if it doesn't have to be somewhere at the end */
  // all the rest of it, if one beat of the new one lasts r of the old one. What comes back is the pace the new one goes at when it is over
  const double all = std::max(4., P.total()), first = u0; int kind = x.kind; double q = 0; auto lay = [&](double r) {
  u0 = first; kind = x.kind; b.rel = r; b.uf = b.us = u0; if (x.hand) b.um = b.ue = u0 + 8 * beatNow * 60; else if (!two) b.um = b.ue = u0; else if (x.kind == BL_DOUBLE) { b.ue = u0 + x.bars * 4; b.um = u0 + x.bars * 2; } else { const double u = u0 + std::max(x.bars * 4 - 2, 5.); b.ue = u + (x.line >= 0 ? lineIn(G.p, s, u - b.place, x.line) : toLine(G.p, at(u), x.grid)); if (x.line >= 0) if (const double w = b.ue - u0 - x.bars * 4; w > 0) b.uf = b.us = u0 += w; /* it is as long as was chosen, and waits until it has to begin: whole bars before the line it ends on */ b.um = x.kind == BL_BUILD ? (u0 + b.ue) / 2 : std::max(u0 + 1, b.ue - x.bars * 2); }
  // the new one's place at that moment
  if (x.disc && only.lands && !x.hand && only.sec >= 0 && only.sec < (int)P.sec.size()) if (const double need = (at0Of(P, only.sec) + only.off) * b.rel; b.ue - u0 > need) { if (need < 8) b.us = b.ue - need; else { b.uf = b.us = u0 = b.ue - need; b.um = std::max(b.um, (b.uf + b.ue) / 2); } }          /* there isn't that much of it before the place it is to be at: it begins later. And if there is hardly anything, the old one makes way for it all the same */
  const double o = at(u0); const size_t bar = (size_t)std::max(0., std::floor(o / 4 + 1e-9)); const auto &go = x.go[x.of ? 1 : 0]; const Place g = go.empty() ? Place() : go[std::min(bar, go.size() - 1)]; const bool there = g.sec >= 0 && g.sec < (int)P.sec.size(); if (there && g.lands && kind == BL_SLOW && !x.hand) { kind = BL_BUILD; b.um = (b.uf + b.ue) / 2; }
  auto held = [&] { const double to = (at0Of(P, g.sec) + g.off) * r, u = u0 + std::max(x.bars * 4 - 2, 5.); double l = u + toLine(G.p, at(u), x.grid) - u0; while (l > to) l -= x.grid * 4; return l > 0 ? -l : std::max(-to, -x.bars * 4) + o - bar * 4.; };          // in a hand, too, its drop falls on a line of the old one, if there is that much of it before that
  q = !there ? std::fmod(o / b.rel, all) : at0Of(P, g.sec) + g.off + (x.hand ? g.lands ? held() : o - bar * 4. : g.lands ? -(b.ue - b.us) : go.size() > 1 ? o - bar * 4. : 0.) / b.rel; q = clampv(q, 0., std::max(0., P.total() - 1. / 16)); return P.paced() ? paceOf(P, std::fmod(q + (x.hand || !two ? 0 : (b.ue - b.us) / r), all)) : 1.; };
  double rel = 1; if (two) { double best = 1e9; for (double r : {1., .5, 2.}) if (const double d = std::fabs(std::log2(P.bpm * lay(r) * r / v0)); d < best - .02) { best = d; rel = r; } } b.pace = lay(rel); b.q = q;
  b.plan = Way(); b.turn = 0; b.plan.kind = x.hand ? BL_SLOW : kind; b.plan.clash = x.clash; b.plan.spin = x.spin; if (x.parts >= 0 && two && !x.hand) { b.plan.parts = true; b.plan.now = (uint8_t)x.parts; } byHand = x.hand; ghostLine(byHand ? v0 : P.bpm * b.rel * b.pace, true, q);
}
// The tempo from here on: it gets to v1 by the end of the blend. first: the new one is put in its place, too. Turn the tempo while two are playing, and this is asked again
void Control::ghostLine(double v1, bool first, double place) {
  Ghost &G = *ghost; Blending &b = blend_; const double sr = e->sr; const bool two = b.plan.kind <= BL_DOUBLE; auto U = [&](int64_t f) { return b.beats(f, sr); }; auto frameOf = [&](double u) { return b.frameOf(u, sr); };
  const int64_t from = first ? frameOf(b.uf) : b.plan.from, g0 = std::max(G.e->clock() + 1024, from); Glide mine; auto when = [&](double u, int64_t was) { return !first && was < g0 ? was : frameOf(u); };          // when: what lies before the first frame that can still be changed stays where it was
  if (two) { b.bend(g0, v1, std::max(first ? 1. : .5, b.ue - U(g0)), e->clock() - 4096, sr); mine = b.line.times(1 / b.rel); }
  else mine.add(from, b.keep ? b.line.at((double)from) : P.bpm);
  b.plan.from = from; b.plan.mid = when(b.um, b.plan.mid); b.plan.end = two ? std::max(b.plan.mid + 64, when(b.ue, b.plan.end)) : from + 1; b.plan.start = b.us > b.uf ? when(b.us, b.plan.start) : 0; b.mine = mine; b.until = byHand || b.keep || b.plan.parts ? NEVER : two ? std::max(b.plan.end, b.line.f[std::max(0, b.line.n - 1)]) : from; if (first || from >= g0) b.plan.beat = 60 * sr / b.line.at((double)from); for (int side : {1, 2}) { auto o = orderOf(Order::GO); o->plan = b.plan; (side == 1 ? *e : *G.e).send(byHand ? handed(C_SIDE, nullptr, 0) : handed(C_SIDE, o.release(), side)); }
  if (two) { auto c = std::make_unique<Cue>(); c->glide = b.line; G.e->send(handed(C_CUE, c.release())); } ghostCue(first ? place : e->clock() < b.begins() - 2048 ? b.q : -1);
  { auto o = orderOf(Order::GO); o->plan = b.plan; e->send(handed(C_DESK, o.release())); } if (byHand) { auto o = orderOf(Order::HAND); o->x = first ? 0 : e->desk.view.u.load(); e->send(handed(C_DESK, o.release())); handAt = -1; }
}
// The new one is told its tempo, and at what place it is to start
void Control::ghostCue(double place) { Blending &b = blend_; auto c = std::make_unique<Cue>(); c->glide = b.mine; c->until = b.until; c->own = P.bpm; if (place >= 0) { b.q = place; int s = 0; while (s + 1 < (int)P.sec.size() && at0Of(P, s + 1) <= place + 1e-9) s++; c->sec = s; c->off = place - at0Of(P, s); c->at = b.begins(); if (b.keep && s == b.to.cur) { c->gone = b.to.gone; c->turns = b.to.turns; } } e->send(handed(C_CUE, c.release())); }
// It hasn't started yet, and somebody has clicked on another place in it: that is where it comes in
bool Control::ghostJump(int sec, double off, bool bar) { if (!ghost || gs != GS_BLEND || sec < 0 || sec >= (int)P.sec.size() || e->clock() >= blend_.begins() - 2048) return false; ghostCue(clampv(at0Of(P, sec) + (bar ? std::floor(off / 4 + 1e-6) * 4 : off), 0., std::max(0., P.total() - 1. / 16))); return true; }
// How far the new one is from its start: where on its line it would be now, if it had been playing all the time. At its top it waits
double Control::ghostPlace() const { const Blending &b = blend_; const int64_t now = e->clock(), at = b.begins(); return gs != GS_BLEND || now >= at ? -1 : std::max(0., b.q - b.mine.over(now, (double)(at - now)) / 60 / e->sr); }
// Undo, while the song it goes back to is still playing over there: that simply goes on. What came in goes out again, and once nobody can hear it any more, the old one is put back into its place, on the bar it is in
bool Control::ghostBack(const Project &p, int how) {
  if (!ghost || next || !canBlend() || p.doc != ghost->p.doc || (p.doc == P.doc && p.remix != ghost->p.remix) || !(gs == GS_LANDING || (gs == GS_BLEND && e->desk.view.stage <= Desk::BLEND))) return false;
  const Way &w = blend_.plan; const int64_t c = ghost->e->clock(); float least = 1; if (gs == GS_BLEND && !byHand) { if (!w.parts && w.from < NEVER && w.end - e->clock() < (int64_t)((Ghost::AHEAD + .15) * e->sr) && e->clock() > w.from - (int64_t)e->sr) return false; for (int g = 0; g < NCREW; g++) least = std::min(least, w.share(false, g, c)); }
  auto x = std::make_unique<Next>(); x->n = p; x->back = how; x->blend = true; x->kind = BL_CUT; next = std::move(x); if (!played.empty() && p.doc != P.doc) played.pop_back(); if (p.doc != P.doc) nightBack();          /* it hasn't been played after all */ sweep.on = grabbed = byHand = false; ghost->e->send(handed(C_SIDE, nullptr, 0)); gs = GS_HOLDING; gsAt = nowS(); holdAt = gsAt + (least < .8f ? Ghost::AHEAD : 0); tellBlend(); return true;          // what it has made ahead of time is without the parts that had left already: it waits until those are back
}
void Control::backNow() { if (!next || !next->back || next->back == 3) return; const int how = next->back; next->back = 3; landing = true; undoNow(how == 2, how == 4 ? &next->n : nullptr); landing = false; next->n = P; }          // something else is asked for before that is done: then it is the song that is open from now on, and only what is heard follows a moment later
// The crossfader. How far over it is towards the deck of the song that is open
float Control::over() const { return deck ? fader : 1 - fader; }
void Control::ghostHand() {                  // as long as there are two and it is in your hand, it goes where you put it
  if (!ghost || gs != GS_BLEND || !byHand || e->clock() < blend_.plan.from) return; const float x = over(); if (x == handAt) return; handAt = x; auto o = orderOf(Order::HAND); o->x = x; e->send(handed(C_DESK, o.release()));
}
void Control::ghostGrab() {
  if (!ghost || gs != GS_BLEND || byHand) return; Blending &b = blend_; const double sr = e->sr; const int64_t now = e->clock(), soon = now + std::max<int64_t>(4096, 3 * (int64_t)e->view.block.load()); const bool waits = now < b.begins() - 2048; byHand = true; if (b.plan.parts) lend(b.plan.now); b.plan.parts = false; handAt = -1; b.until = NEVER;
  if (waits) { b.us -= 4 * std::max(0., std::floor((b.us - b.beats(soon, sr)) / 4)); b.uf = b.us; b.plan.from = b.frameOf(b.us, sr); b.plan.start = 0; } ghostCue(waits ? b.q : -1);          /* it was going to come in later. Now somebody has the fader in their hand, and it is there on the next bar */ e->send(handed(C_SIDE, nullptr, 0)); ghost->e->send(handed(C_SIDE, nullptr, 0)); tellBlend(); }          // it was on its way by itself, and you took hold of the fader
void Control::ghostTick() {
  const int64_t clock = e->clock(); if (clock != ghostSaw) { ghostSaw = clock; ghostSawAt = nowS(); } if (!limbo.empty()) std::erase_if(limbo, [](const auto &x) { return !x->ring.held; }); if (!ghost) return; Ghost &G = *ghost; const int st = e->desk.view.stage; const double t = nowS() - gsAt; const int was = gs;
  switch (gs) {
    case GS_GETTING: {
      if (!next || t > 8) { ghostAway(true); break; } if (!G.ready) break; const Spot s = e->spot(); Path along = G.path; const double here = at0Of(P, s.cur) + s.into, there = walk(P, G.from, (double)(s.frame - G.began) * s.bpm / 60 / e->sr, along), off = std::fabs(here - there), all = std::max(4., P.total());          // has anybody jumped, or turned the tempo, since it looked?
      if (std::min(off, std::fabs(off - all)) > (P.paced() ? .3 : .01)) { G.ready = false; G.astray = true; break; } auto o = orderOf(Order::TAKE); o->guest = &G.ring; o->at = s.frame + std::max<int64_t>(1536, 3 * (int64_t)e->view.block.load()); G.ring.held = true; e->send(handed(C_DESK, o.release())); gs = GS_TAKING; break; }
    case GS_TAKING: if (st != Desk::HELD) break; [[fallthrough]];
    case GS_HOLDING: {
      if (gs == GS_HOLDING && holdAt > 0) { if (nowS() < holdAt) break; holdAt = 0; if (st > Desk::BLEND) { auto x = std::move(next); ghostAway(false); if (x && x->back && x->back != 3) undoNow(x->back == 2, x->back == 4 ? &x->n : nullptr); break; } e->send(handed(C_DESK, orderOf(Order::HOLD).release())); gsAt = nowS(); return; }
      if (gs == GS_HOLDING && t < .16) break; if (!next) { ghostAway(true); break; } going = *next; next.reset(); going.n.bent = true; if (!blend_.set) { blend_.v0 = G.e->view.bpm; blend_.levelled = G.e->clock(); auto c = std::make_unique<Cue>(); c->glide.add(blend_.levelled, blend_.v0); G.e->send(handed(C_CUE, c.release())); }          // the old one keeps the tempo it has now, whatever its sections say
      landing = true; land(going); landing = false; letGo(); /* what a hand has laid on a track was a part of the one that goes */ if (!going.disc) tell(crateJson()); /* the page wants to know the name of the one that goes, too, and a record has said it already */ if (e->desk.view.in != deck) { deck = e->desk.view.in; deckTell(); } gs = GS_LANDING;
      if (going.back) { e->send(handed(C_DESK, orderOf(Order::TURN).release())); std::copy_n(knobs[1 - deck], NKNOBS, knobs[deck]); std::copy_n(parts[1 - deck], NCREW, parts[deck]); deck = 1 - deck; deckTell(); } else if (going.disc) { auto o = orderOf(Order::TRIM); o->side = deck; o->x = trimNext; e->send(handed(C_DESK, o.release())); }          /* it never left its deck, and nobody has touched its knobs */ break; }
    case GS_LANDING: if ((!landed_() && t < 4) || G.e->clock() < blend_.levelled + 1024) break; crewTo(*e, deck); ghostGo(going); if (going.disc) playedNow(blend_.begins(), going.kind); going = Next(); gs = GS_BLEND; break;
    case GS_BLEND: case GS_LEAVING: if (gs == GS_BLEND && blend_.plan.parts && blend_.plan.now == (1 << NCREW) - 1 && clock > std::max(blend_.plan.from, blend_.turn) + (int64_t)(.1 * e->sr)) { ghostLeave(); break; }          /* everything comes from the new one by now */ if (st == Desk::DONE || (t > 900 && !byHand && !(gs == GS_BLEND && blend_.plan.parts))) ghostEnd(); break;          // while each plays its share, nobody leaves by themselves
    case GS_ENDING: { if (G.ring.held && t < 2) break; if (G.ring.held) limbo.push_back(std::move(ghost)); ghost.reset(); gs = GS_NONE; tell(crateJson());          /* that song is on no deck any more */ if (next) ghostStart(); break; }
    default: break;
  }
  if (gs == GS_BLEND && offSoon) { offSoon = false; songOff(); } if (gs != was) { gsAt = nowS(); tellBlend(); } else if (gs == GS_BLEND && std::fabs(blendBeat(blend_.plan.end, std::max(blend_.um, blend_.ue)) - saidEnd) > .5) tellBlend();          /* you jumped in the middle of it: it takes as long as it was going to, and that is at other beats now */
}
// Who plays what, from the next beat on that both of them can still be told of. Bits: the parts that come from the new one. No GO to the desk: that would have it wait
void Control::ghostParts(uint8_t m, bool again) {
  Blending &b = blend_; if (!ghost || gs != GS_BLEND || !b.plan.parts || (m == b.plan.now && !again)) return; const double sr = e->sr; const int64_t can = ghost->e->clock() + 1024, last = std::max(b.plan.from, b.turn); const double u = b.beats(std::max(can, b.plan.from), sr); Way &p = b.plan;
  if (e->clock() >= last) p.was = p.now; else if (last < can) { p.old[0] = p.old[1]; p.then[0] = p.then[1]; p.old[1] = p.was; p.then[1] = last; p.was = p.now; }          /* that one is made already over there, and hasn't been heard yet: it can't be taken back, so it stays, and this one comes after it. Without that a part would be missing in between, or be there twice */ p.now = m; Way w = p; w.from = b.turn = b.frameOf(std::ceil(u - 1e-6), sr);          // the plan itself goes on saying when the new one began. Every part of a song begins on a beat, so a whole number of them is one, whatever goes round over there
  for (int side : {1, 2}) { auto o = orderOf(Order::GO); o->plan = w; (side == 1 ? *e : *ghost->e).send(handed(C_SIDE, o.release(), side)); } tellBlend();
}
// At which beat of the song that is open a frame of the plan falls
double Control::blendBeat(int64_t f, double u) const { const Blending &b = blend_; const Spot s = e->spot(); return s.beat + (b.plan.kind <= BL_DOUBLE ? (u - b.beats(s.frame, e->sr)) / b.rel : (double)(f - s.frame) * P.bpm / 60 / e->sr); }
void Control::tellBlend() {
  static const char *S[] = {"", "get", "take", "hold", "land", "on", "leave", "end"}; NSMutableDictionary *d = [@{@"t": @"blend", @"s": @(S[gs]), @"next": @(next != nullptr)} mutableCopy]; if (backing() || (next && next->back)) d[@"back"] = @YES; if (gs == GS_BLEND) { const Blending &b = blend_;
    d[@"kind"] = @(b.plan.kind); d[@"from"] = @(blendBeat(b.plan.from, b.uf)); d[@"mid"] = @(blendBeat(b.plan.mid, b.um)); d[@"end"] = @(saidEnd = blendBeat(b.plan.end, std::max(b.um, b.ue))); d[@"rel"] = @(b.rel); d[@"hand"] = @(byHand); if (b.plan.parts) d[@"parts"] = @(b.plan.now); } tell(d);
}
}  // namespace ch
