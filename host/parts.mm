// The five parts of a song as five faders: its drums, its bass, its music, its voice and its effects. Each turns all of its tracks together, after their own faders and with all they send, so whatever is
// between them stays as it is; and each has a mute and a solo. They belong to the song. Which part a track is the app knows from what is on it (link.mm: roleFor), and you can say otherwise. The five
// switches of a deck on the DJ page are others: those belong to the evening.
#import "control.h"
#import "util.h"

namespace ch {
static float gainOf(float dB) { return dB <= -59.5f ? 0.f : db2lin(dB); }
static int howOf(const Project &p, int g) { return (p.partMute >> g & 1) | (p.partSolo >> g & 1) << 1; }
// What the five faders do to every track. A part on solo that has no track in it silences nobody
Crewed Control::crewed(const Project &p) {
  Crewed c; if (!p.desked()) return c; for (auto &[s, m] : p.heads) if (s < USERHEADS && m.type != T_GROUP) { const int g = crewOf(p, s); c.dB[(size_t)s] = p.part[(size_t)g]; if (p.partMute >> g & 1) c.hushed |= 1u << s; if (p.partSolo >> g & 1) c.alone |= 1u << s; } return c;
}
// An engine that was made for this song hears of them before it plays. Where all five stand at 0 dB nobody says anything
void Control::partsTo(Engine &to, const Project &p) { if (!p.desked()) return; for (auto &[s, m] : p.heads) if (s < USERHEADS) to.send(cmd(C_CREW, s, crewOf(p, s))); for (int g = 0; g < NCREW; g++) to.send(cmd(C_CREW, -2, g, howOf(p, g), gainOf(p.part[(size_t)g]))); }
// What the engine that plays was told last, and what is so now: after a hand on one of them, Undo, another song. And the page hears when a track has gone over to another part
void Control::partsLook() {
  if (P.desked()) crewLook(); for (int g = 0; g < NCREW; g++) { const float v = gainOf(P.part[(size_t)g]); const int how = howOf(P, g); auto &was = partSent[g]; if (was.first == v && was.second == how) continue; was = {v, how}; const Cmd c = cmd(C_CREW, -2, g, how, v); e->send(c); if (ghost && (gs <= GS_TAKING || backing())) ghost->e->send(c); }
  if (const auto now = partsOf(); now != partTold) { partTold = now; tell(partsJson(true)); }
}
std::array<int8_t, USERHEADS> Control::partsOf() const { std::array<int8_t, USERHEADS> a; a.fill(-1); for (auto &[s, m] : P.heads) if (s < USERHEADS && m.type != T_GROUP && m.type != T_NERVE) a[(size_t)s] = (int8_t)crewNow.of[s]; return a; }
NSDictionary *Control::partsJson(bool say) const { NSMutableArray *v = [NSMutableArray new], *of = [NSMutableArray new]; for (float x : P.part) [v addObject:@(x)]; for (int x : partsOf()) [of addObject:@(x)]; NSMutableDictionary *d = [@{@"v": v, @"m": @(P.partMute), @"s": @(P.partSolo), @"of": of} mutableCopy]; if (say) d[@"t"] = @"parts"; return d; }
// In the file only if one of them stands somewhere else. A solo is for the moment, as on the tracks: a song that was put away with one on opens whole
NSDictionary *Control::partsFile(NSDictionary *f, const Project &p) { if (!p.partMute && std::all_of(p.part.begin(), p.part.end(), [](float v) { return v == 0; })) return f; NSMutableDictionary *d = [f mutableCopy]; NSMutableArray *v = [NSMutableArray new]; for (float x : p.part) [v addObject:@(x)]; d[@"parts"] = @{@"v": v, @"m": @(p.partMute)}; return d; }
void Control::partsRead(NSDictionary *f, Project &p) { NSDictionary *d = O(f[@"parts"]); NSArray *v = A(d[@"v"]); for (size_t g = 0; g < NCREW && g < v.count; g++) p.part[g] = (float)clampv(D(v[g]), -60., 6.); p.partMute = (uint8_t)(I(d[@"m"]) & ((1 << NCREW) - 1)); }

// c: part. g: which of the five; v: its fader in dB, mute, solo. flat: all five go back to 0 dB, in one step of Undo. Or list and to: these tracks belong to that part from now on, and with to: -1 to the one the app takes them for
bool Control::partDo(std::shared_ptr<Client> who, NSDictionary *j, const std::string &c) {
  if (c != "part") return false; const int from = who ? who->id : -1;
  if (NSArray *l = A(j[@"list"]); l.count) { const int to = clampv(I(j[@"to"], -1), -1, NCREW - 1); std::vector<int> now; for (id x in l) { auto i = P.heads.find(I(x, -1)); if (i == P.heads.end() || i->first >= USERHEADS || i->second.type == T_GROUP || i->second.type == T_NERVE || i->second.crew == to) continue; if (now.empty()) snap(""); now.push_back(i->first); i->second.crew = to; } if (now.empty()) return true; mark(); crewLook(); partsLook(); for (int s : now) tellHead(s); return true; }
  if (I(j[@"flat"])) { if (std::any_of(P.part.begin(), P.part.end(), [](float v) { return v != 0; })) { snap(""); P.part.fill(0); mark(); partsLook(); tell(partsJson(true), from); } return true; }
  const int g = I(j[@"g"], -1); if (g < 0 || g >= NCREW) return true; const uint8_t b = (uint8_t)(1 << g);
  if (id x = j[@"v"]) { const float v = (float)clampv(D(x), -60., 6.); if (v == P.part[(size_t)g]) return true; snap("part" + std::to_string(g)); P.part[(size_t)g] = v; }
  if (id x = j[@"mute"]) P.partMute = I(x) ? P.partMute | b : P.partMute & ~b; if (id x = j[@"solo"]) P.partSolo = I(x) ? P.partSolo | b : P.partSolo & ~b;
  mark(); partsLook(); tell(partsJson(true), from); return true;
}
}  // namespace ch
