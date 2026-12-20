// Control, continued: Play and Stop, playing by hand and keeping what you play, and tracks as things to copy and put in order.
#import "control.h"
#import "util.h"

namespace ch {
// ================================================================ the transport
// Where the song is for whoever is listening: the engine's beat, less what is still on its way to the speakers
double Control::heard() const { auto &v = e->view; auto R = std::memory_order_relaxed; double since = (mach_absolute_time() - v.host.load(R)) * e->tick2s; return v.beat.load(R) + (v.still.load(R) ? 0 : (std::min(since, .2) - outLatency) * v.bpm.load(R) / 60); }
void Control::run(bool on, double from) {
  if (on) { if (running && from < 0) return; if (from < 0 && P.cyc) from = P.c0; Cmd k = cmd(C_RUN, 0, 1); k.x = from; send(k); }         // in a cycle, Play starts at the left end of it
  else if (running) { takeOff(); send(cmd(C_RUN, 0, 0)); if (!hearing.file.empty()) { hearing = Hearing(); hear(); tell(@{@"t": @"hearing", @"id": @""}); } }
  else { double p = P.cyc ? P.c0 : 0, a = 0; int s = 0; for (size_t i = 0; i + 1 < P.sec.size() && a + P.sec[i].bars * 4. <= p + 1e-9; i++) { a += P.sec[i].bars * 4.; s++; } Cmd k = cmd(C_JUMP, 0, s, 0, 0, Q_BEAT); k.x = p - a; send(k); }       // Stop again: back to the start
  if (running != on) { running = on; tell(@{@"t": @"run", @"on": @(on)}); }
}

// ================================================================ playing by hand
// grid: the beats it waits for, 0 for at once. A pad can also be told to stop
void Control::playKey(int h, int key, int deg, float vel, double grid, bool stop) {
  HeadM &m = P.heads[h]; Cmd k = cmd(C_PLAY, h, clampv(key, 0, 127), stop ? 1 : 0, vel); k.x = clampv(grid, 0., 16.); send(k); if (stop || !taking) return; Head *q = at(h); if (!q || !running || m.type == T_TRACK || m.type == T_NERVE || m.type == T_OMEN || m.type == T_LOOP) return; const double now = heard();
  if (vel <= 0) { for (size_t i = 0; i < held.size(); i++) if (held[i].h == h && held[i].key == key) { Held z = held[i]; held.erase(held.begin() + (long)i); Step s = m.letters[(size_t)z.l].lane[z.lane].s[z.i]; if (s.on && m.type != T_HAMMER) { s.gate = (uint8_t)clampv((int)std::lrint((now - z.at) * 16), 1, 255); putStep(h, z.l, z.lane, z.i, s, z.due); } return; } return; }
  const int l = q->cur; if (l < 0) { if (nowS() - restedAt > 3) { restedAt = nowS(); toast(m.name + " rests in this section, so there is no pattern to record into. Give it one first", true); } return; }
  const double sw = (clampv(P.swing, .5f, .75f) - .5) * 2, pos = (now - q->origin) / STEP_BEATS; long best = 0; double d = 1e9; for (long i = std::max(0L, (long)std::floor(pos) - 1); i <= (long)std::floor(pos) + 1; i++) { double x = std::fabs(i + (i & 1 ? sw : 0) - pos); if (x < d) { d = x; best = i; } }
  Letter &t = m.letters[(size_t)l]; bool kit = hasPads(m.type); int lane = kit ? key & 7 : 0, len = 16; if (!kit) { for (auto &n : t.lane) for (auto &s : n.s) if (s.on) { len = std::max<int>(len, n.len); break; } if (m.type != T_SERPENT && m.type != T_BREATH && m.type != T_BEHEMOTH && m.type != T_BASILISK) for (lane = 0; lane < LANES - 1 && t.lane[lane].s[laneStep(t.lane[lane], (uint32_t)best)].on; lane++) {} }
  Lane &n = t.lane[lane]; if (!kit && n.len != len) { n.len = (uint8_t)len; Cmd c = cmd(C_LANE, h, l, lane); c.u = (uint64_t)n.len | (uint64_t)n.turn << 8 | (uint64_t)n.mute << 16; send(c); tell(@{@"t": @"lane", @"h": @(h), @"l": @(l), @"n": @(lane), @"len": @(n.len), @"turn": @(n.turn), @"mute": @(n.mute)}); }
  if (!takeSnapped) { snap(""); takeSnapped = true; tellUndo(); } Step s; s.on = 1; s.vel = (uint8_t)clampv((int)std::lrint(vel * 100), 5, 100); s.deg = (int8_t)clampv(deg, -28, 63); s.gate = m.type == T_HAMMER ? 2 : 4; const int i = (int)laneStep(n, (uint32_t)best); const double due = q->origin + (best + (best & 1 ? sw : 0)) * STEP_BEATS; putStep(h, l, lane, i, s, due); if (held.size() < 64) held.push_back({h, key, l, lane, i, now, due});
}
// A step that is still to come was just played by hand: the engine gets it once its moment has passed, or you would hear it twice
void Control::putStep(int h, int l, int lane, int i, const Step &s, double due) {
  P.heads[h].letters[(size_t)l].lane[lane].s[i] = s; mark(); tell(@{@"t": @"step", @"h": @(h), @"l": @(l), @"n": @(lane), @"i": @(i), @"s": @[@(s.rat), @(s.vel), @(s.chance), @(s.nudge), @(s.deg), @(s.gate), @(s.flags)]}); Cmd c = cmd(C_STEP, h, l, lane << 8 | i); c.s = s; for (auto &w : late_) if (w.c.a == c.a && w.c.b == c.b && w.c.c == c.c) { w.c.s = s; return; } if (due + .02 > e->view.beat.load()) late_.push_back({due + .02, c}); else send(c);
}
void Control::sendLate(bool all) { double b = e->view.beat.load(); for (size_t i = 0; i < late_.size();) if (all || b > late_[i].beat) { send(late_[i].c); late_.erase(late_.begin() + (long)i); } else i++; }
void Control::takeOff() { sendLate(true); held.clear(); if (taking) { taking = takeSnapped = false; tell(@{@"t": @"take", @"on": @NO}); } }
void Control::tellUndo() { tell(@{@"t": @"undo", @"undo": @(past.size()), @"redo": @(future.size())}); }
// The step of the scale nearest to a key on a keyboard
static int degreeOf(int key, int root, int scale, int oct) { int best = 0, d = 999; for (int g = -28; g <= 63; g++) { int x = std::abs(root + 12 * (oct + 1) + degToSemis(scale, g) - key); if (x < d) { d = x; best = g; } } return best; }

// ================================================================ what else the windows ask for
bool Control::extra(std::shared_ptr<Client> who, NSDictionary *j, const std::string &c, int h, HeadM *m) {
  if (c == "run") { int w = I(j[@"on"], 2); double from = D(j[@"at"], -1); run(w == 2 ? !running : w != 0, from >= 0 ? std::min(from, std::max(0., P.total() - 1. / 64)) : -1); }
  else if (c == "ui") { std::string v = U(j[@"v"]); if (v.size() < 2000) { ui = v; dirty = true; } }                                  // how the main window is laid out, kept with the song
  else if (c == "click") { clicking = I(j[@"on"], !clicking); send(cmd(C_CLICK, 0, clicking)); tell(@{@"t": @"click", @"on": @(clicking)}); }
  else if (c == "take") { bool on = I(j[@"on"], !taking); if (!on) takeOff(); else if (!taking) { taking = true; takeSnapped = false; tell(@{@"t": @"take", @"on": @YES}); if (!running) run(true, D(j[@"at"], -1)); } }
  else if (c == "play" && m && h < USERHEADS) {
    int k = I(j[@"midi"], -1), deg = I(j[@"deg"]); const Section &s = P.sec[(size_t)cur()]; bool notes = m->type != T_HAMMER && m->type != T_OMEN && m->type != T_LOOP && m->type != T_MAW; int o = 4; if (m->type == T_PLUGIN) o = (int)m->par[U_OCT]; else if (const TypeInfo *t = typeInfo(m->type)) for (int i = 0; i < t->np; i++) if (!strcmp(t->spec[i].key, "octave")) o = (int)m->par[(size_t)i];
    if (notes) { if (k < 0) k = s.root + 12 * (o + 1) + degToSemis(s.scale, deg); else deg = degreeOf(k, s.root, s.scale, o); } else { if (k < 0) k = deg; else if (I(j[@"keys"])) k = padForKey(m->type, k); deg = 0; } playKey(h, k, deg, (float)clampv(D(j[@"vel"], .85), 0., 1.), D(j[@"q"], 0), I(j[@"stop"])); }
  else if (c == "dup" && m && h < USERHEADS) {                                // the same instrument and settings on a track of its own, with or without what it plays
    if (m->type == T_NERVE) { toast("There is only one NERVE"); return true; } int s = freeSlot(); if (s < 0) { toast("That's the limit: 32 tracks. Remove one first", true); return true; } bool with = I(j[@"with"], 1); capture(); snap(""); HeadM q = *m; q.own(); q.x = q.y = -1; q.solo = false; q.ord = order(h) + .5f; std::string base = std::regex_replace(q.name, std::regex("\\s+\\d+$"), ""); for (int n = 2; n < 99; n++) { q.name = base.substr(0, 15) + " " + std::to_string(n); bool used = false; for (auto &[k, x] : P.heads) used |= x.name == q.name; if (!used) break; }
    for (auto &d : q.rack) d.id = newTag(); if (!with) q.clips.clear(); for (auto &c2 : q.clips) c2.id = 0; bool own = q.type == T_TRACK || q.type == T_MAW; for (auto &z : P.sec) z.letter[s] = with ? z.letter[h] : own ? 0 : -1; song(); addHead(s, q); if (q.type == T_PLUGIN && !at(s)) { P.heads.erase(s); tellAll(); return true; } for (int x : uniqueClips()) sendClips(x); tidyOrder(); tellAll(); tell(@{@"t": @"added", @"slot": @(s), @"quiet": @1}); }
  else if (c == "order") { std::vector<int> v; for (id x in A(j[@"list"])) { int s = I(x, -1); if (s >= 0 && s < USERHEADS && P.heads.count(s) && std::find(v.begin(), v.end(), s) == v.end()) v.push_back(s); } if (v.empty()) return true; snap(""); float n = 0; for (int s : v) P.heads[s].ord = n++; for (auto &[s, q] : P.heads) if (s < USERHEADS && std::find(v.begin(), v.end(), s) == v.end()) q.ord = n++; mark(); tellAll(); }
  else return false; return true;
}
float Control::order(int s) const { auto i = P.heads.find(s); return i == P.heads.end() ? 999 : i->second.ord >= 0 ? i->second.ord : (float)s; }
void Control::tidyOrder() { std::vector<int> v; for (auto &[s, q] : P.heads) if (s < USERHEADS) v.push_back(s); std::stable_sort(v.begin(), v.end(), [&](int a, int b) { return order(a) < order(b); }); std::vector<float> o; for (size_t i = 0; i < v.size(); i++) o.push_back((float)i); for (size_t i = 0; i < v.size(); i++) P.heads[v[i]].ord = o[i]; }

// ================================================================ sections: the song's arrangement. Says no before anything changes, so there is never an undo step that undoes nothing
void Control::secEdit(NSDictionary *j) {
  const int s = I(j[@"s"], -1), n = (int)P.sec.size(), now = cur(); if (s < 0 || s >= n) return; const std::string w = U(j[@"do"]); const double into = e->view.into.load(); Section &a = P.sec[(size_t)s];
  auto fresh = [&](std::string nm) { std::string base = std::regex_replace(nm, std::regex("\\s+\\d+$"), "").substr(0, 15), q = base; for (int k = 2; k < 99; k++) { bool used = false; for (auto &x : P.sec) used |= q == x.name; if (!used) break; q = base + " " + std::to_string(k); } return q; }; auto call = [](Section &z, const std::string &nm) { std::snprintf(z.name, sizeof z.name, "%s", nm.c_str()); };
  if ((w == "dup" || w == "add" || w == "split") && n >= MAXSEC) { toast("That's the limit: 48 sections", true); return; } int at = (int)std::lrint(D(j[@"at"]) / 4), to = w == "left" ? s - 1 : w == "right" ? s + 1 : I(j[@"to"], -1); bool moved = false;
  if (w == "split" && (at < 1 || at >= a.bars)) { toast("There is no bar line here to cut " + std::string(a.name) + " at. Put the playhead inside it"); return; } if (w == "del" && n < 2) { toast("A song needs at least one section"); return; } if (w == "join" && s + 1 >= n) { toast(std::string(a.name) + " is the last section, so there is nothing after it to join"); return; } if ((w == "left" || w == "right" || w == "move") && (to < 0 || to >= n || to == s)) return;
  static const std::set<std::string> KNOWN = {"dup", "add", "split", "del", "join", "left", "right", "move"}; if (!KNOWN.count(w)) return; const auto pure = asMade(); snap(""); const int uidNow = P.sec[(size_t)now].uid; int c = -1; double slid = 0; auto find = [&] { for (size_t i = 0; i < P.sec.size(); i++) if (P.sec[i].uid == uidNow) return (int)i; return std::min(now, (int)P.sec.size() - 1); };
  auto rehome = [&](int from, int into2, double least, double d) { for (auto &[k, q] : P.heads) for (auto &x : q.clips) if (x.sec == from && x.at >= least - 1e-9) { x.sec = into2; x.at = std::max(0., x.at + d); moved = true; } };
  if (w == "dup" || w == "add") { Section z = a; const int was = z.uid; z.uid = P.newTag(); call(z, fresh(w == "add" ? "NEW" : z.name)); if (w == "add") z.fill = -1; else { copyClips(was, z.uid); moved = true; } P.sec.insert(P.sec.begin() + s + 1, z); }
  else if (w == "split") { Section b = a; b.uid = P.newTag(); float u = (float)at / a.bars; call(b, fresh(a.name)); b.bars = (int16_t)(a.bars - at); a.bars = (int16_t)at; for (int i = 0; i < MACROS; i++) b.mac[i] = a.end[i] = lerpf(a.mac[i], a.end[i], u); a.fill = -1; a.hand = HAND_CUT; b.omen &= 7; a.omen &= 0xF8; const int uid = a.uid; rehome(uid, b.uid, at * 4., -at * 4.); bool second = now == s && into >= at * 4.; P.sec.insert(P.sec.begin() + s + 1, b); if (second) { c = s + 1; slid = at * 4.; } }
  else if (w == "join") { Section b = P.sec[(size_t)s + 1]; const double len = a.bars * 4.; if (a.bars + b.bars > 128) a.bars = 128; else a.bars = (int16_t)(a.bars + b.bars); for (int i = 0; i < MACROS; i++) a.end[i] = b.end[i]; a.fill = b.fill; a.hand = b.hand; a.omen = (uint8_t)((a.omen & 0xF8) | (b.omen & 7)); rehome(b.uid, a.uid, 0, len); P.sec.erase(P.sec.begin() + s + 1); if (now == s + 1) { c = s; slid = -len; } }
  else if (w == "del") { const int uid = a.uid; for (auto &[k, q] : P.heads) { size_t had = q.clips.size(); q.clips.erase(std::remove_if(q.clips.begin(), q.clips.end(), [&](const ClipM &x) { return x.sec == uid; }), q.clips.end()); moved |= q.clips.size() != had; } P.sec.erase(P.sec.begin() + s); }
  else { Section z = a; P.sec.erase(P.sec.begin() + s); P.sec.insert(P.sec.begin() + to, z); }
  stamp(pure); song(c >= 0 ? c : find(), slid); tellSong(); tellUndo(); if (moved) for (auto &[k, q] : P.heads) if (q.type == T_TRACK) tellHead(k);
}
}  // namespace ch
