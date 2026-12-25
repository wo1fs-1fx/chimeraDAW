// The devices in every track's chain, as the interface asks for them, as the song file keeps them and as the engine wants them.
#import "control.h"
#import "util.h"

namespace ch {
// The waves of BEHEMOTH as its display draws them: every shape of every table, 64 points each, from -127 to 127
NSData *tablesData() { static NSData *d = nil; if (d) return d; const WaveBank &w = WaveBank::get(); NSMutableData *m = [NSMutableData new]; for (int t = 0; t < WaveBank::TABLES; t++) for (int f = 0; f < WaveBank::FRAMES; f++) { const float *x = w.frame(t, f, 4); const int n = w.size[4]; float pk = .01f; for (int i = 0; i < n; i++) pk = std::max(pk, std::fabs(x[i])); for (int i = 0; i < 64; i++) { const int8_t v = (int8_t)std::lrint(x[i * n / 64] / pk * 127); [m appendBytes:&v length:1]; } } return d = m; }
static double three(double v) { return std::fabs(v) < 100 ? std::round(v * 1e5) / 1e5 : std::round(v * 100) / 100; }
NSArray *Control::rackJson(const HeadM &m) {
  NSMutableArray *a = [NSMutableArray new]; for (auto &x : m.rack) { NSMutableArray *p = [NSMutableArray new]; for (float v : x.par) [p addObject:@(three(v))]; [a addObject:@{@"id": @(x.id), @"type": @(x.type), @"on": @(x.on), @"par": p, @"st": hex(x.steps), @"pre": N(x.preset)}]; } return a;
}
NSArray *Control::devicesJson() { NSMutableArray *a = [NSMutableArray new]; for (int t = 1; t < NDEV; t++) { const DevInfo *i = devInfo(t); [a addObject:@{@"type": @(t), @"name": @(i->name), @"title": @(i->title), @"what": @(i->what), @"spec": specJson(i->spec, i->np), @"st": hex(i->steps)}]; } return a; }
// par is a list in the order of its knobs, or what some of them are set to, by name; the rest is as it comes
DevM Control::devFrom(NSDictionary *d) {
  DevM x; const DevInfo *i = devInfo(I(d[@"type"])); if (!i) return x; x = freshDev(i->type); x.on = I(d[@"on"], 1); if (d[@"st"]) x.steps = unhex(d[@"st"]); x.preset = cut(U(d[@"pre"]), 40); id p = d[@"par"]; for (int k = 0; k < i->np; k++) { const Spec &s = i->spec[k]; id v = [p isKindOfClass:NSArray.class] ? (k < (int)[p count] ? p[(NSUInteger)k] : nil) : [p isKindOfClass:NSDictionary.class] ? p[@(s.key)] : nil; if (v) x.par[(size_t)k] = clampv((float)D(v, s.def), s.lo, s.hi); } return x;
}
void Control::readRack(HeadM &m, id list) { m.rack.clear(); if (m.type == T_NERVE || m.type == T_GLITCH) return; for (id d in A(list)) if ([d isKindOfClass:NSDictionary.class] && m.rack.size() < MAXDEV) { DevM x = devFrom(d); x.newer = newerOf(d, W_DEV); if (x.type) m.rack.push_back(x); } }          // without a name tag: nameDevs gives them one
// Every device has a name tag nobody else has or had, so that a change never reaches the wrong one, also when you undo
void Control::nameDevs(Project &p) {
  // What turns a device's knobs knows it by its tag, or, just out of a file, by its place: -1 for the first. While the tags are given out it is the place that counts
  for (auto &[s, m] : p.heads) { auto place = [&](int &d) { if (d <= 0) return; for (size_t i = 0; i < m.rack.size(); i++) if (m.rack[i].id == d) { d = -(int)i - 1; return; } d = -1000; }; for (auto &r : m.rides) place(r.dev); for (auto &r : m.cables) place(r.dev); }
  for (auto &[s, m] : p.heads) for (auto &x : m.rack) devNext = std::max(devNext, x.id); if (devNext > 30000) { devNext = 0; for (auto &[id, g] : gear) devNext = std::max(devNext, id); if (devNext > 30000) devNext = 0; for (auto &[s, m] : p.heads) for (auto &x : m.rack) x.id = 0; } std::set<int> seen; for (auto &[s, m] : p.heads) for (auto &x : m.rack) if (x.id <= 0 || !seen.insert(x.id).second) { x.id = ++devNext; seen.insert(x.id); }
  for (auto &[s, m] : p.heads) { auto tag = [&](int &d) { if (d < 0) d = -d <= (int)m.rack.size() ? m.rack[(size_t)(-d - 1)].id : -1; return d < 0; }; std::erase_if(m.rides, [&](RideM &r) { return tag(r.dev); }); std::erase_if(m.cables, [&](CableM &r) { return tag(r.dev); }); }
}
// The next name tag. They have to fit sixteen bits, so after thirty thousand they start again, at one that isn't worn
int Control::newTag() { for (int k = 0; k < 40000; k++) { devNext = devNext >= 30000 ? 1 : devNext + 1; bool worn = gear.count(devNext) > 0; for (auto &[s, m] : P.heads) for (auto &x : m.rack) worn |= x.id == devNext; if (!worn) break; } return devNext; }
void Control::wear(Head *h) { for (int i = 0; i < h->rack.n; i++) gear[h->rack.d[i]->id] = h->rack.d[i]; }
void Control::shed(Head *h) { auto off = [&](Device *x) { if (auto g = gear.find(x->id); g != gear.end() && g->second == x) gear.erase(g); }; for (int i = 0; i < h->rack.n; i++) for (Device *q = h->rack.d[i]; q; q = q->heir) off(q); for (int i = 0; i < h->rack.nl; i++) off(h->rack.left[i]); }

// From one chain to another, while it plays: only what differs is said. A head that is still waiting for its place gets its chain with it
void Control::rackTo(int s, const HeadM &was, const HeadM &now) {
  if (waiting.count(s) || (s < USERHEADS && !placed.count(s))) return; if (was.curve != now.curve) { Cmd k = cmd(C_CURVE, s); k.u = now.curve; send(k); } if (was.deep != now.deep) sendDeep(s, true);
  auto find = [](const std::vector<DevM> &v, const DevM &x) -> const DevM * { for (auto &y : v) if (y.id == x.id && y.type == x.type) return &y; return nullptr; };
  for (auto &x : was.rack) if (!find(now.rack, x)) { send(cmd(C_DEV, s, DD_REMOVE, x.id)); gear.erase(x.id); }
  for (size_t i = 0; i < now.rack.size(); i++) if (const DevM *w = find(was.rack, now.rack[i]); w && (size_t)(w - was.rack.data()) != i) send(cmd(C_DEV, s, DD_MOVE, now.rack[i].id, (float)i));
  for (size_t i = 0; i < now.rack.size(); i++) {
    const DevM &x = now.rack[i]; const DevM *w = find(was.rack, x);
    auto come = [&] { Device *d = makeDevice(x.type, x.id, (float)e->sr); if (!d) return; d->place = (int)i; for (int k = 0; k < d->np && k < (int)x.par.size(); k++) d->set(k, x.par[(size_t)k]); d->snap(); d->steps = x.steps; d->on = x.on; gear[x.id] = d; Cmd k = cmd(C_DEV, s, DD_PUT); k.p = d; send(k); };
    if (!w) { come(); continue; } if (w->on != x.on) send(cmd(C_DEV, s, DD_ON, x.id, x.on));
    // One knob glides to where it goes. A choice, or a whole new sound, would jump: so the device is doubled, and one fades into the other. SHRAPNEL fades between its steps as it is
    { const DevInfo *info = devInfo(x.type); int turned = 0; bool jump = false; for (int k = 0; info && k < info->np && k < (int)x.par.size(); k++) if (k >= (int)w->par.size() || w->par[(size_t)k] != x.par[(size_t)k]) { turned++; jump |= info->spec[k].kind == 'e' || info->spec[k].kind == 'i'; } if (x.type != DV_SHRAPNEL && x.type != DV_SPASM && (jump || turned > 1)) { come(); continue; } } if (w->steps != x.steps) { Cmd k = cmd(C_DEV, s, DD_STEPS, x.id); k.u = x.steps; send(k); }
    for (size_t k = 0; k < x.par.size(); k++) if (k >= w->par.size() || w->par[k] != x.par[k]) send(cmd(C_DPAR, s, x.id, (int)k, x.par[k])); }
}
// The engine handed one back that this thread still counts on: there was no room for it just then. Try again
bool Control::refused(Device *x) { auto g = gear.find(x->id); if (g == gear.end() || g->second != x) return false; for (auto &[s, m] : P.heads) for (size_t i = 0; i < m.rack.size(); i++) if (m.rack[i].id == x->id && placed.count(s) && !waiting.count(s)) { const DevM &z = m.rack[i]; x->place = (int)i; x->mix = 0; for (int k = 0; k < x->np && k < (int)z.par.size(); k++) x->set(k, z.par[(size_t)k]); x->snap(); x->steps = z.steps; x->on = z.on; Cmd k = cmd(C_DEV, s, DD_PUT); k.p = x; send(k); return true; } gear.erase(g); return false; }
void Control::tellRack(int s, int except) { tell(@{@"t": @"rack", @"h": @(s), @"list": rackJson(P.heads[s]), @"curve": hex(P.heads[s].curve)}, except); tellUndo(); }

// c: dev, h: the track. do: add (type, at, par, st), del, move (to, and h2 for another track), on, par (p, v, and g for a group), sound (v), set (par by name, st, pre), st, curve, clear, chain (list)
void Control::devDo(std::shared_ptr<Client> who, NSDictionary *j, int h, HeadM *m) {
  if (!m) return; if (m->type == T_NERVE || m->type == T_GLITCH) { toast(m->type == T_NERVE ? "NERVE makes no sound, so there is nothing to put a device on" : "Devices go on the tracks, on Echo, on Space and on the Stereo Out"); return; }
  const std::string w = U(j[@"do"]); const int dev = I(j[@"id"]), me = who ? who->id : -1; auto it = std::find_if(m->rack.begin(), m->rack.end(), [&](const DevM &x) { return x.id == dev; }); const bool there = it != m->rack.end(); const HeadM was = *m; const std::string tag = std::to_string(dev); auto full = [&](const HeadM &q) { if (q.rack.size() < MAXDEV) return false; toast("Eight devices on " + q.name + " is the limit. Take one off first", true); return true; };
  if (w == "sound") { m->sound = cut(U(j[@"v"]), 40); mark(); tell(@{@"t": @"sound", @"h": @(h), @"v": N(m->sound)}, me); return; }          // the name of the sound an instrument of ours was given: its knobs come by themselves
  if (w == "par" && there) { const DevInfo *i = devInfo(it->type); const int p = I(j[@"p"], -1); if (!i || p < 0 || p >= i->np) return; { const std::string g = U(j[@"g"]); snap("dev" + tag + "." + (g.empty() ? std::to_string(p) : g)); }          /* g: several knobs that one hand is moving, as on the display of SCALPEL */ const float v = clampv((float)D(j[@"v"], i->spec[p].def), i->spec[p].lo, i->spec[p].hi); it->par[(size_t)p] = v; if (writing && running && i->spec[p].kind == 'f') rideTake(h, dev, p, v); if (i->spec[p].kind == 'f' || i->spec[p].kind == 'b') send(cmd(C_DPAR, h, dev, p, v)); else rackTo(h, was, *m); mark(); tell(@{@"t": @"dp", @"h": @(h), @"id": @(dev), @"p": @(p), @"v": @(v)}, me); return; }
  if (w == "add") { if (full(*m)) return; DevM x = devFrom(j); if (!x.type) return; snap(""); x.id = newTag(); const int at = clampv(I(j[@"at"], (int)m->rack.size()), 0, (int)m->rack.size()); m->rack.insert(m->rack.begin() + at, x); rackTo(h, was, *m); mark(); tellRack(h); tell(@{@"t": @"deviced", @"h": @(h), @"id": @(x.id)}); return; }
  if (w == "chain") { snap(""); m->rack.clear(); for (id d in A(j[@"list"])) if ([d isKindOfClass:NSDictionary.class] && m->rack.size() < MAXDEV) { DevM x = devFrom(d); if (!x.type) continue; x.id = newTag(); m->rack.push_back(x); } }
  else if (w == "clear") { if (m->rack.empty()) return; snap(""); m->rack.clear(); } else if (w == "curve") { snap("curve" + std::to_string(h)); m->curve = unhex(j[@"v"]); rackTo(h, was, *m); mark(); tellRack(h, me); return; } else if (!there) return;
  else if (w == "del") { snap(""); m->rack.erase(it); } else if (w == "on") { snap(""); it->on = I(j[@"on"], !it->on); } else if (w == "st") { snap("st" + tag); it->steps = unhex(j[@"v"]); rackTo(h, was, *m); mark(); tellRack(h, me); return; }
  else if (w == "set") { snap(""); NSMutableDictionary *d = [j mutableCopy]; d[@"type"] = @(it->type); d[@"on"] = @(it->on); if (!d[@"st"]) d[@"st"] = hex(it->steps); DevM x = devFrom(d); x.id = dev; x.newer = it->newer; *it = x; }
  else if (w == "move") {
    const int h2 = I(j[@"h2"], h); DevM x = *it; if (h2 == h) { const int to = clampv(I(j[@"to"]), 0, (int)m->rack.size() - 1); if (to == (int)(it - m->rack.begin())) return; snap(""); m->rack.erase(it); m->rack.insert(m->rack.begin() + to, x); }
    else { auto o = P.heads.find(h2); if (o == P.heads.end() || o->second.type == T_NERVE || o->second.type == T_GLITCH || full(o->second)) return; snap(""); const HeadM w2 = o->second; if (!I(j[@"copy"])) m->rack.erase(it); x.id = newTag(); const int to = clampv(I(j[@"to"], (int)o->second.rack.size()), 0, (int)o->second.rack.size()); o->second.rack.insert(o->second.rack.begin() + to, x); rackTo(h2, w2, o->second); tellRack(h2);
      if (!I(j[@"copy"])) { size_t n = 0; for (auto &r : was.rides) if (r.dev == dev && o->second.rides.size() < 64) { o->second.rides.push_back(r); o->second.rides.back().dev = x.id; n++; } for (auto &k : was.cables) if (k.dev == dev && (int)o->second.cables.size() < MAXCABLE) { o->second.cables.push_back(k); o->second.cables.back().dev = x.id; n++; } if (n) { rides(h2); cables(h2); tellHead(h2); } }          // moved, it takes along what turns its knobs. A copy is only a copy of the device
      tell(@{@"t": @"deviced", @"h": @(h2), @"id": @(x.id)}); } }
  else return;
  auto worn = [&](int id) { return !id || std::any_of(m->rack.begin(), m->rack.end(), [&](const DevM &x) { return x.id == id; }); }; const size_t r0 = m->rides.size(), c0 = m->cables.size(); m->rides.erase(std::remove_if(m->rides.begin(), m->rides.end(), [&](const RideM &r) { return !worn(r.dev); }), m->rides.end()); m->cables.erase(std::remove_if(m->cables.begin(), m->cables.end(), [&](const CableM &r) { return !worn(r.dev); }), m->cables.end()); const bool bare = r0 != m->rides.size() || c0 != m->cables.size(); if (r0 != m->rides.size()) rides(h); if (c0 != m->cables.size()) cables(h);          // what turned the knobs of a device that is gone goes with it
  rackTo(h, was, *m); mark(); tellRack(h); if (bare) tellHead(h);
}
}  // namespace ch
