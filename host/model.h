// The project as the interface and the save file see it. The main thread owns this copy; every edit is made here and sent
// to the engine's queue, so the audio thread never reads anything that is being changed.
#pragma once
#include <functional>
#include <map>
#include "../engine/engine.h"

namespace ch {

struct CableM { int src = 0, par = 0; float depth = .5f; };
struct PluginInfo { uint32_t type = 0, sub = 0, man = 0; std::string name, maker, preset, presetName; std::string state; std::vector<uint32_t> ids; };
// A clip holds on to the section it was put in, so it moves with it. `at` and `len` are beats; `off` is seconds into the file,
// where the clip starts in the direction it plays (a reversed clip starts at the far end and comes back).
struct ClipM { int id = 0, sec = 0; double at = 0, len = 4; std::string file, name; double off = 0, bpm = 174; float gain = 0, semis = 0; double fin = 0, fout = 0, loop = 0; bool rev = false, mute = false; int sync = SY_PITCH; };
// A device on a track (engine/gear.h). steps: its sixteen values. preset: what its sound was called when you chose it
struct DevM { int id = 0, type = 0; bool on = true; std::vector<float> par; uint64_t steps = 0; std::string preset; };
inline DevM freshDev(int type) { DevM d; d.type = type; if (const DevInfo *i = devInfo(type)) { for (int k = 0; k < i->np; k++) d.par.push_back(i->spec[k].def); d.steps = i->steps; } return d; }
struct PadM { std::string file, name; double a = 0, b = 0, bpm = 174; float gain = 0, pan = 0, semis = 0, att = 0, dec = 20, tone = 0; int mode = PD_ONCE, choke = 0, from = PF_OWN, sync = SY_OFF, key = -1; bool rev = false, mute = false, push = false; };       // a, b: seconds; b = 0 is the end of the file. key: the sound is this note, and follows the key of the song; -1 plays it as it is
inline bool operator==(const ClipM &x, const ClipM &y) { return x.id == y.id && x.sec == y.sec && x.at == y.at && x.len == y.len && x.file == y.file && x.name == y.name && x.off == y.off && x.bpm == y.bpm && x.gain == y.gain && x.semis == y.semis && x.fin == y.fin && x.fout == y.fout && x.loop == y.loop && x.rev == y.rev && x.mute == y.mute && x.sync == y.sync; }
inline bool operator==(const PadM &x, const PadM &y) { return x.file == y.file && x.name == y.name && x.a == y.a && x.b == y.b && x.bpm == y.bpm && x.gain == y.gain && x.pan == y.pan && x.semis == y.semis && x.att == y.att && x.dec == y.dec && x.tone == y.tone && x.mode == y.mode && x.choke == y.choke && x.from == y.from && x.sync == y.sync && x.key == y.key && x.rev == y.rev && x.mute == y.mute && x.push == y.push; }
struct HeadM {
  int type = T_NONE; std::string name; std::vector<float> par; bool mute = false, solo = false; std::array<Letter, LETTERS> letters{}; std::vector<CableM> cables; float x = -1, y = -1;
  PluginInfo au, insert; std::string sample; float sampleBpm = 0; int sampleSteps = 0; std::vector<float> overview;
  std::vector<ClipM> clips; std::array<PadM, LANES> pads; float ord = -1;       // ord: its place in the track list; -1 is the order they were added in
  bool fresh = false;                        // an audio track whose bars may be played with (engine/clips.h, Fresh): the stems of a song that was brought in
  std::string sound;                         // what its own sound was called when you chose it
  std::vector<DevM> rack; uint64_t curve = rowOf("0248bdfffec96421");            // the devices on it, in order; and the wobble you drew, for the instruments that have one
  static constexpr size_t PARTLEN = 48; std::string part; uint64_t made = 0;       // if Auto Song made it: which part it is, and what it played when it was made
  std::string patch; uint64_t dress = 0, wear = 0;                               // and for an instrument of ours: which sound it was given, what its own knobs and devices looked like then, and its devices alone
  // What Auto Song gave it: its knobs, the knobs of its pads, and which pattern plays in which section (by name tag). Whatever is different now is yours, and stays
  std::map<int, float> gavePar; std::vector<std::array<float, 8>> gavePads; std::map<int, int> gaveSec;
  void own() { part.clear(); patch.clear(); made = dress = wear = 0; gavePar.clear(); gavePads.clear(); gaveSec.clear(); }          // a track like any other from now on
};
struct NodeM { int id = 0, kind = 0, move = 0; bool on = true; float x = 0, y = 0, r = 260, amt = .8f, tone = .5f, size = 160, ang = 0, beats = 16, pulse = 0; std::vector<std::pair<float, float>> path; };        // a node on the board (engine/nodes.h)
inline bool hasPads(int type) { return type == T_HAMMER || type == T_MAW; }
inline int fixedSlot(int type) { return H_ECHO + type - T_ECHO; }            // echo, space, glitch and out have seats of their own
struct Project {
  std::string title = "Untitled"; bool named = false;          /* named: you typed its title, so nothing else changes it */ double bpm = 174; float swing = .5f; std::map<int, HeadM> heads; std::vector<Section> sec; bool follow = true; int quant = Q_BAR;
  int doc = 0; std::string file;             // which song this is, and the file it lives in, so that undo knows when it crosses from one song to another
  bool cyc = false; double c0 = 0, c1 = 16; int uids = 0;                     // the cycle range, in beats along the song; and the last section name tag given out
  int newTag() { if (++uids >= 900 && uids < 932) uids = 932; return uids; }          // 900 to 931 are the sections Auto Song makes
  std::vector<NodeM> nodes; bool nodesOn = true;
  Fresh fresh; double stemBpm = 0; std::string stemDir;            // how much the bars of the stems are played with; and the tempo the stems were made at, if this song was brought in as stems
  std::string maker; uint64_t form = 0;       // Auto Song's dials and dice, and the arrangement as it made it
  std::string body, remix;                   // a song that was brought in: what it came apart into, as it lay there at first (stems.mm writes it: bodyOf); and what the Remix page has made of it since (web/js/remix.js). Both are JSON
  std::map<std::string, HeadM> resting;       // parts this song does without at the moment, as you had them: when a dial brings one back, so are your knobs. Not in the file
  void tag() { std::vector<int> seen; for (auto &s : sec) uids = std::max(uids, s.uid); for (auto &[k, h] : heads) for (auto &c : h.clips) uids = std::max(uids, c.sec); for (auto &s : sec) { if (s.uid <= 0 || std::find(seen.begin(), seen.end(), s.uid) != seen.end()) s.uid = newTag(); seen.push_back(s.uid); } }
  double startOf(int uid, double *len = nullptr) const { double p = 0; for (auto &s : sec) { double n = std::max<int>(1, s.bars) * 4.; if (s.uid == uid) { if (len) *len = n; return p; } p += n; } return -1; }
  // A place on the line, held by the section it is in, so it moves along when the sections do. end: the far end of that section
  struct Mark { int uid = 0; double off = 0; bool end = false; };
  Mark markOf(double p, bool right) const { double a = 0; for (size_t i = 0; i < sec.size(); i++) { double n = std::max<int>(1, sec[i].bars) * 4.; if (p < a + n - 1e-9 || (right && p <= a + n + 1e-9) || i + 1 == sec.size()) return {sec[i].uid, std::min(p - a, n), right && std::fabs(p - a - n) < 1e-6}; a += n; } return {}; }
  double placeOf(const Mark &m) const { double n = 0, a = startOf(m.uid, &n); return a < 0 ? -1 : m.end ? a + n : a + std::min(m.off, n); }
  double total() const { double p = 0; for (auto &s : sec) p += std::max<int>(1, s.bars) * 4.; return p; }
  // Sections can have a pace of their own (engine/song.h). paced: does any? secsOn: how long a stretch of the line takes then, in seconds: the sum of every little piece at the pace it has
  bool paced() const { for (auto &s : sec) if (s.tempo != 1 || s.tempoEnd != 1) return true; return false; }
  double secsOn(double from, double to) const { double t = 0, at = 0; const double bps = bpm / 60; for (auto &s : sec) { const double n = std::max<int>(1, s.bars) * 4., x0 = std::max(from, at), x1 = std::min(to, at + n), hold = s.ramp > 0 ? std::max(0., n - 4. * s.ramp) : 0; auto pace = [&](double x) { const double d = x - at, u = d <= hold ? 0 : (d - hold) / std::max(1e-9, n - hold); return clampv((double)s.tempo + (s.tempoEnd - s.tempo) * u, .25, 2.); };
      if (x1 > x0) for (auto [q0, q1] : {std::pair{x0, std::min(x1, at + hold)}, std::pair{std::max(x0, at + hold), x1}}) if (q1 > q0) { const double a = pace(q0), b = pace(q1); t += std::fabs(b - a) < 1e-9 ? (q1 - q0) / (bps * a) : (q1 - q0) / bps * std::log(b / a) / (b - a); } at += n; } if (to > at) t += (to - std::max(from, at)) / bps; return t; }
  // And in frames, the way the engine counts them (engine.h): it sets its pace once for every CHUNK frames, from where it is then, and goes on at that for all of them. A bounce is exactly as long as this
  long framesOn(double from, double to, double sr) const { if (to <= from) return 0; std::vector<double> at; double a = 0; for (auto &s : sec) { at.push_back(a); a += std::max<int>(1, s.bars) * 4.; } size_t k = 0; double beat = from; long f = 0;
    for (;;) { while (k + 1 < sec.size() && beat >= at[k + 1]) k++; double pc = 1; if (k < sec.size() && beat < a) { const Section &s = sec[k]; const double n = std::max<int>(1, s.bars) * 4., d = clampv(beat - at[k], 0., n), hold = s.ramp > 0 ? std::max(0., n - 4. * s.ramp) : 0, u = d <= hold ? 0 : (d - hold) / std::max(1e-9, n - hold); pc = clampv((double)s.tempo + (s.tempoEnd - s.tempo) * u, .25, 2.); }
      const double step = CHUNK * (bpm * pc / 60) / sr; if (beat + step >= to) return f + std::max(0L, std::lround((to - beat) / step * CHUNK)); beat += step; f += CHUNK; } }
};

// ---------------------------------------------------------------- clips and pads the way the engine wants them, with their audio
// Is an audio track the drums? Its name says: a kick heard in it is a kick for whatever on the board breathes with the kick
inline bool drumName(const std::string &n) { auto is = [](const std::string &w) { for (const char *k : {"drums", "drum", "kick", "kicks", "beat", "beats", "break", "breaks", "kit"}) if (w == k) return true; return false; }; std::string w; for (size_t i = 0; i <= n.size(); i++) { const unsigned char c = i < n.size() ? (unsigned char)n[i] : ' '; if (isalnum(c)) w += (char)tolower(c); else { if (is(w)) return true; w.clear(); } } return false; }
using GetSample = std::function<std::shared_ptr<Sample>(const std::string &)>;
// A region that runs past the end of its section stops where the next region of the track begins, if that one starts in a later section: a part made shorter does not play on
// over the part that follows. (web/js/clips.js, heard, says the same to the window.) With nothing after it on its track, it plays on as long as it is
inline ClipSet *clipsFor(const Project &p, const HeadM &m, const GetSample &get, double sr) {
  auto *q = new ClipSet; std::vector<std::pair<Clip, double>> v; for (auto &c : m.clips) {
    double len = 0, s0 = p.startOf(c.sec, &len); if (c.mute || s0 < 0 || c.at >= len - 1e-9 || c.len <= 0) continue; auto s = get ? get(c.file) : nullptr; if (!s) continue;       // a clip past the end of its section waits there, unheard
    Clip k; k.id = c.id; k.at = s0 + c.at; k.end = k.at + c.len; k.s = s.get(); k.dir = c.rev ? -1 : 1; double f = c.off * sr; if (std::fabs(f - std::round(f)) < .02) f = std::round(f); k.off = c.rev ? 1 - f : f; k.spb = sr * 60 / clampv(c.bpm, 20., 999.); k.loop = c.loop > 0 ? std::max(c.loop, 1. / 32) : 0; k.gain = c.gain <= -59.5f ? 0 : db2lin(c.gain); k.semis = c.semis; k.fin = std::min(c.fin, c.len); k.fout = std::min(c.fout, c.len); k.sync = (uint8_t)c.sync; v.push_back({k, s0 + len}); q->hold.push_back(s); }
  std::stable_sort(v.begin(), v.end(), [](const auto &a, const auto &b) { return a.first.at < b.first.at; });
  for (size_t i = 0; i < v.size(); i++) { Clip &k = v[i].first; const double edge = v[i].second; if (k.end > edge + 1e-9) for (size_t j = i + 1; j < v.size(); j++) if (v[j].first.at >= edge - 1e-9) { if (v[j].first.at < k.end) { k.end = v[j].first.at; k.fout = std::min(k.fout, k.end - k.at); } break; } q->c.push_back(k); }
  return q;
}
inline PadSet *padsFor(const HeadM &m, const GetSample &get, double sr) {
  auto *q = new PadSet; for (int i = 0; i < LANES; i++) { const PadM &a = m.pads[(size_t)i]; Pad &b = q->p[i]; auto s = a.file.empty() || !get ? nullptr : get(a.file); if (s) { b.s = s.get(); q->hold.push_back(s); double n = s->n(); b.a = clampv(std::round(a.a * sr), 0., std::max(0., n - 16)); b.b = a.b > 0 ? clampv(std::round(a.b * sr), b.a + 16, n) : n; }
    b.spb = sr * 60 / clampv(a.bpm, 20., 999.); b.gain = a.gain <= -59.5f ? 0 : db2lin(a.gain); b.pan = a.pan; b.semis = a.semis; b.att = a.att; b.dec = a.dec; b.tone = a.tone; b.mode = (uint8_t)a.mode; b.rev = a.rev; b.choke = (uint8_t)a.choke; b.from = (uint8_t)(m.type == T_MAW ? PF_SAMPLE : a.from); b.mute = a.mute; b.sync = (uint8_t)a.sync; b.push = a.push; b.key = (int8_t)a.key; }
  return q;
}

// ---------------------------------------------------------------- a small notation for writing patterns
// Drums, one character a sixteenth: X accent, x full, o medium, - soft, g ghost, ? maybe, 2 3 4 ratchets, . rest
inline void drums(Lane &l, const char *s) {
  int n = 0; for (; *s && n < STEPS; s++) { if (*s == ' ' || *s == '|') continue; Step st; st.on = *s != '.'; st.gate = 2;
    switch (*s) { case 'X': st.vel = 100; st.flags = SF_ACCENT; break; case 'x': st.vel = 88; break; case 'o': st.vel = 68; break; case '-': st.vel = 46; break; case 'g': st.vel = 32; break; case '?': st.vel = 55; st.chance = 45; break; case '2': case '3': case '4': st.vel = 74; st.rat = (uint8_t)(*s - '0'); break; default: break; } l.s[n++] = st; }
  l.len = (uint8_t)std::max(1, n);
}
// Notes, one word a sixteenth: a scale degree, then /length in sixteenths, ~ slide, ! accent, - soft, ? maybe, *n ratchet, @n a wobble rate of its own (1 is 8 bars, 7 a quarter, 10 an eighth, 13 a sixteenth: see CH_RATES)
inline void notes(Lane &l, const char *s) {
  int n = 0; while (*s && n < STEPS) {
    while (*s == ' ' || *s == '|') s++; if (!*s) break; Step st; if (*s == '.') { s++; l.s[n++] = Step(); continue; }
    char *e; st.on = 1; st.deg = (int8_t)std::strtol(s, &e, 10); st.vel = 80; st.gate = 4; s = e;
    for (; *s && *s != ' ' && *s != '|'; ) { if (*s == '/') { st.gate = (uint8_t)clampv((int)(std::strtod(s + 1, &e) * 4), 1, 255); s = e; } else if (*s == '~') { st.flags |= SF_SLIDE; s++; } else if (*s == '!') { st.flags |= SF_ACCENT; st.vel = 92; s++; } else if (*s == '-') { st.vel = 50; s++; } else if (*s == '?') { st.chance = 45; s++; } else if (*s == '*') { st.rat = (uint8_t)(s[1] - '0'); s += 2; } else if (*s == '@') { st.flags |= (uint8_t)(clampv((int)std::strtol(s + 1, &e, 10), 0, NRATES) << 2); s = e; } else s++; }
    l.s[n++] = st; }
  l.len = (uint8_t)std::max(1, n);
}
inline void param(HeadM &h, const char *key, float v) { const TypeInfo *t = typeInfo(h.type); if (!t) return; for (int i = 0; i < t->np; i++) if (!std::strcmp(t->spec[i].key, key)) { h.par[i] = clampv(v, t->spec[i].lo, t->spec[i].hi); return; } std::fprintf(stderr, "no parameter %s\n", key); }
inline HeadM freshHead(int type) { HeadM h; h.type = type; const TypeInfo *t = typeInfo(type); if (t) { h.name = t->title; for (int i = 0; i < t->np; i++) h.par.push_back(t->spec[i].def); } for (auto &l : h.letters) for (auto &n : l.lane) n.len = 16; return h; }

}  // namespace ch
