// The project as the interface and the save file see it. The main thread owns this copy; every edit is made here and sent
// to the engine's queue, so the audio thread never reads anything that is being changed.
#pragma once
#include <cstring>
#include <functional>
#include <map>
#include <set>
#include "../engine/engine.h"
#include "comp.h"
#include "newer.h"
#include "cross.h"

namespace ch {

struct CableM { int src = 0, par = 0; float depth = .5f; int dev = 0; bool operator==(const CableM &) const = default; };
// A knob that moves by itself: dev 0 is a knob of the head, else of the device with that tag. Its points hold on to the section they were put in, like clips
struct RidePtM { int sec = 0; double at = 0; float v = 0, bend = 0; bool operator==(const RidePtM &) const = default; }; struct RideM { int dev = 0, par = 0; bool on = true; std::vector<RidePtM> pt; bool operator==(const RideM &) const = default; };
struct PluginInfo { uint32_t type = 0, sub = 0, man = 0; std::string name, maker, preset, presetName; std::string state; std::vector<uint32_t> ids; int tag = 0; bool operator==(const PluginInfo &) const = default; };          // tag: which of the plug-ins on its track it is, as long as the song is open
struct PlugM { PluginInfo au; bool off = false; bool operator==(const PlugM &) const = default; };          // a plug-in effect in a list of them. off: it is switched off
// A clip holds on to the section it was put in, so it moves with it. `at` and `len` are beats; `off` is seconds into the file,
// where the clip starts in the direction it plays (a reversed clip starts at the far end and comes back).
struct ClipM { int id = 0, sec = 0; double at = 0, len = 4; std::string file, name; double off = 0, bpm = 174; float gain = 0, semis = 0; double fin = 0, fout = 0, loop = 0; bool rev = false, mute = false; int sync = SY_PITCH; std::shared_ptr<const TakesM> tk;
  int letter = -1; bool lock = false; Newer newer; Bow bi, bo; CrossM x; std::shared_ptr<const PinsM> pins; };          // bi, bo: the shapes of its fades (engine/bow.h). x: it crosses over from the region before it. pins: hits that are pinned to a beat; its `off` is a place on the straight sound then (both cross.h). tk: it was sung several times (comp.h). `off` is a place on their line then, and `file` the one that is heard first     // lock: no edit in the window changes it (web/js/locks.js). letter: a region of notes (host/lays.h): the pattern it plays. It has no file and 60 beats a minute, so its `off` is in beats, and whatever is done to regions of sound can be done to it
// A device on a track (engine/gear.h). steps: its sixteen values. preset: what its sound was called when you chose it
struct DevM { int id = 0, type = 0; bool on = true; std::vector<float> par; uint64_t steps = 0; std::string preset; Newer newer; bool operator==(const DevM &) const = default; };
inline DevM freshDev(int type) { DevM d; d.type = type; if (const DevInfo *i = devInfo(type)) { for (int k = 0; k < i->np; k++) d.par.push_back(i->spec[k].def); d.steps = i->steps; } return d; }
struct PadM { std::string file, name; double a = 0, b = 0, bpm = 174; float gain = 0, pan = 0, semis = 0, att = 0, dec = 20, tone = 0; int mode = PD_ONCE, choke = 0, from = PF_OWN, sync = SY_OFF, key = -1; bool rev = false, mute = false, push = false; Newer newer; };       // a, b: seconds; b = 0 is the end of the file. key: the sound is this note, and follows the key of the song; -1 plays it as it is
inline bool operator==(const ClipM &x, const ClipM &y) { return x.id == y.id && x.sec == y.sec && x.at == y.at && x.len == y.len && x.file == y.file && x.name == y.name && x.off == y.off && x.bpm == y.bpm && x.gain == y.gain && x.semis == y.semis && x.fin == y.fin && x.fout == y.fout && x.loop == y.loop && x.rev == y.rev && x.mute == y.mute && x.sync == y.sync && (x.tk == y.tk || (x.tk && y.tk && *x.tk == *y.tk)) && x.letter == y.letter && x.lock == y.lock && x.newer == y.newer && x.bi == y.bi && x.bo == y.bo && x.x == y.x && (x.pins == y.pins || (x.pins && y.pins && *x.pins == *y.pins)); }
inline bool operator==(const PadM &x, const PadM &y) { return x.file == y.file && x.name == y.name && x.a == y.a && x.b == y.b && x.bpm == y.bpm && x.gain == y.gain && x.pan == y.pan && x.semis == y.semis && x.att == y.att && x.dec == y.dec && x.tone == y.tone && x.mode == y.mode && x.choke == y.choke && x.from == y.from && x.sync == y.sync && x.key == y.key && x.rev == y.rev && x.mute == y.mute && x.push == y.push && x.newer == y.newer; }
// The eight patterns of a track. They are most of what it weighs, so they lie beside it, not in it. A copy has patterns of its own, like any other copy. Only the history of Undo lets two of its songs
// have the same ones (share): of sixty songs that differ in a knob or a hit it keeps the others once. Whoever writes into shared ones gets their own first
struct Letters {
  using All = std::array<Letter, LETTERS>; Letters() : p(std::make_shared<All>()) {} Letters(const Letters &o) : p(std::make_shared<All>(*o.p)) {} Letters &operator=(const Letters &o) { if (p != o.p) all() = *o.p; return *this; }
  All &all() { if (p.use_count() > 1) p = std::make_shared<All>(*p); return *p; } const All &all() const { return *p; } operator const All &() const { return *p; } static constexpr size_t size() { return LETTERS; }
  Letter &operator[](size_t i) { return all()[i]; } const Letter &operator[](size_t i) const { return (*p)[i]; } Letter *begin() { return all().data(); } Letter *end() { return all().data() + LETTERS; } const Letter *begin() const { return p->data(); } const Letter *end() const { return p->data() + LETTERS; }
  bool operator==(const Letters &o) const { return p == o.p || !std::memcmp((const void *)p.get(), (const void *)o.p.get(), sizeof(All)); } void share(const Letters &o) { if (*this == o) p = o.p; }
  Letters *operator&() = delete; const Letters *operator&() const = delete;          // the bytes are all()'s, not here
 private: std::shared_ptr<All> p;
};
// Which input an audio track records (host/ears.h): the device by its own name tag, nothing being the one the Mac is set to; its first channel, counted from 0; and one or two of them
struct InM { std::string uid; int a = 0, n = 1; bool operator==(const InM &) const = default; };
// What a frozen track plays from (freeze.mm): the file its sound lies in. key: its bare sound is in there as well, for those who listen to it. from: everything that sound hangs on, as it was then
struct Project; struct IceM { std::string file; bool key = false; mutable std::shared_ptr<const Project> from; };
// The patterns from I on. Only a track with regions of its own can have any, for a section knows no more than eight. Copies share them, until somebody writes into one
struct MoreM {
  std::shared_ptr<std::vector<Letter>> p; size_t size() const { return p ? p->size() : 0; } const Letter &operator[](size_t i) const { return (*p)[i]; } bool operator==(const MoreM &o) const { return p == o.p || (size() == o.size() && (!size() || !std::memcmp((const void *)p->data(), (const void *)o.p->data(), size() * sizeof(Letter)))); }
  Letter &own(size_t i) { if (!p) p = std::make_shared<std::vector<Letter>>(); else if (p.use_count() > 1) p = std::make_shared<std::vector<Letter>>(*p); if (i >= p->size()) p->resize(i + 1); return (*p)[i]; } void clear() { p.reset(); }          // to write into. One that isn't there yet begins empty
};
// The patch a track wears (host/patches.mm): what it is called, and what it set the mix and the way its notes are played to. mix: the six knobs of every track, then what goes to A and to B. Whatever stands elsewhere by now has been turned by hand
struct Worn { std::string name; std::array<float, 8> mix{}; Play play; bool operator==(const Worn &) const = default; };
struct HeadM {
  int type = T_NONE; std::string name; std::vector<float> par; bool mute = false, solo = false; Letters letters; std::vector<CableM> cables; float x = -1, y = -1;
  PluginInfo au, insert; std::string sample; float sampleBpm = 0; int sampleSteps = 0; std::vector<float> overview;
  std::vector<ClipM> clips; std::array<PadM, LANES> pads; float ord = -1;       // ord: its place in the track list; -1 is the order they were added in
  bool fresh = false;                        // an audio track whose bars may be played with (engine/clips.h, Fresh): the stems of a song that was brought in
  int heed = -1;                             // what it dips under: -1 the kick, or a track (heads.h, Heed)
  std::vector<RideM> rides; std::array<float, 2> bus{}; int out = -1; Play play;          // its lanes of automation, what it sends to A and B, the group it plays into, and what is done with its notes
  std::string sound;                         // what its own sound was called when you chose it
  int ink = -1; std::string sign; bool hide = false;          // the color and the picture you gave it (HUES in web/js/look.js, I in kit.js; -1 and nothing: what goes with its kind), and whether it is out of sight in the tracks and in the mixer. Nothing of this is heard
  Worn worn;
  std::vector<DevM> rack; uint64_t curve = rowOf("0248bdfffec96421");            // the devices on it, in order; and the wobble you drew, for the instruments that have one
  std::string deep;                          // everything of a LEVIATHAN that has no knob here, or the kit of calculated drums on a HAMMER: one line of text (deep.h). Nothing: it is as it comes
  static constexpr size_t PARTLEN = 48; std::string part; uint64_t made = 0;       // if Auto Song made it: which part it is, and what it played when it was made
  std::string patch; uint64_t dress = 0, wear = 0;                               // and for an instrument of ours: which sound it was given, what its own knobs and devices looked like then, and its devices alone
  // What Auto Song gave it: its knobs, the knobs of its pads, and which pattern plays in which section (by name tag). Whatever is different now is yours, and stays
  std::map<int, float> gavePar; std::vector<std::array<float, 8>> gavePads; std::map<int, int> gaveSec; uint64_t gaveDeep = 0;          // the last one is for the drums: the line of the live kit it was dealt, as a number. 0: it was none
  InM in;                                    // which input it records, if it is an audio track
  bool insertOff = false; std::vector<PlugM> plugs;                                // its plug-in effects (effects.mm): `insert` is the first of them, as it always was, and these come after it, three at most. insertOff: the first is switched off
  bool off = false; std::shared_ptr<const IceM> ice;                               // off: the whole track is switched off, and costs nothing. ice: it is frozen, and to what
  int crew = -1;                                                                  // which part of the song it belongs to (desk.h, Group), if you have said so. -1: the app goes by what is on it
  // An instrument with regions of its own, as an audio track has them: it plays what lies on its track (clips), and not what its sections say. Those keep their letters, for the day it follows them again, and for an older version of the app, which plays them
  bool regs = false; MoreM more; const Letter *pattern(int l) const { return l < 0 ? nullptr : l < LETTERS ? &letters.begin()[l] : (size_t)(l - LETTERS) < more.size() ? &more[(size_t)(l - LETTERS)] : nullptr; } int patterns() const { return LETTERS + (regs ? (int)more.size() : 0); } Letter &pat(int l) { return l < LETTERS ? letters[(size_t)l] : more.own((size_t)(l - LETTERS)); }
  Newer newer; bool strange = false;                                              // what a newer version of the app wrote about it that this one doesn't know (newer.h). strange: all of it, for nobody here knows what kind of track it is. It stands there as a group with nothing in it
  bool operator==(const HeadM &) const = default;
  void own() { part.clear(); patch.clear(); made = dress = wear = 0; gavePar.clear(); gavePads.clear(); gaveSec.clear(); gaveDeep = 0; }          // a track like any other from now on
};
// All the plug-in effects of a track in one list, and back again
inline std::vector<PlugM> plugsOf(const HeadM &m) { std::vector<PlugM> v; if (m.insert.sub) { v.push_back({m.insert, m.insertOff}); v.insert(v.end(), m.plugs.begin(), m.plugs.end()); } return v; }
inline void plugsTo(HeadM &m, std::vector<PlugM> v) { m.insert = v.empty() ? PluginInfo() : v[0].au; m.insertOff = !v.empty() && v[0].off; if (!v.empty()) v.erase(v.begin()); m.plugs = std::move(v); }
struct NodeM { int id = 0, kind = 0, move = 0; bool on = true; float x = 0, y = 0, r = 260, amt = .8f, tone = .5f, size = 160, ang = 0, beats = 16, pulse = 0; std::vector<std::pair<float, float>> path; Newer newer; bool operator==(const NodeM &) const = default; };        // a node on the board (engine/nodes.h)
struct MarkerM { int id = 0, sec = 0; double at = 0; std::string name; Newer newer; bool operator==(const MarkerM &) const = default; };          // a marker: a place with a name, in beats from the start of the section it lies in (marks.mm)
// What was done to a song next (history.mm), in the songs Undo keeps. Two songs are the same whatever was done to them
struct Said { std::string what; double at = 0; bool operator==(const Said &) const { return true; } };
// The number under which its earlier versions are kept (versions.h). It goes with the song wherever its file goes, and it says nothing about what the song is
struct Life { std::string id; bool operator==(const Life &) const { return true; } };
inline bool hasPads(int type) { return type == T_HAMMER || type == T_MAW; }
inline int fixedSlot(int type) { return H_ECHO + type - T_ECHO; }            // echo, space, glitch and out have seats of their own
struct Crewed { std::array<float, USERHEADS> dB{}; uint32_t hushed = 0, alone = 0; };          // what the faders of the five parts do to every track (parts.mm): by how much they turn it, and a bit for each one whose part is muted, or on solo
struct Project {
  bool operator==(const Project &) const = default;          // the same, to the last of what is in them? Then Undo would do nothing, and goes on to the step before
  std::string title = "Untitled"; bool named = false;          /* named: you typed its title, so nothing else changes it */ double bpm = 174; float swing = .5f; std::map<int, HeadM> heads; std::vector<Section> sec; bool follow = true; int quant = Q_BAR;
  int doc = 0; std::string file;             // which song this is, and the file it lives in, so that undo knows when it crosses from one song to another
  std::string record; uint32_t dealt = 0; /* the number its way has there, while Endless goes another one (way.mm) */ double truly = 0; uint64_t laid = 0, thrown = 0;      // and which record of the crate, if it is one (crate.mm). truly: the tempo it has there, while it is held at another. laid: all that is on that record, as one number, so that it can be told whether anything has been changed since. thrown: the same of a record you have taken out of the crate while it was playing
  int shift = 0;                             // semitones the whole song is moved by on the DJ page: its drums stay where they are. Not in the file
  bool bent = false;                         // two songs are playing at once (ghost.mm): regions that go at a speed of their own follow the tempo like all the others, until there is one again. Not in the file
  bool cyc = false; double c0 = 0, c1 = 16; int uids = 0;                     // the cycle range, in beats along the song; and the last section name tag given out
  bool way = true; uint32_t dice = 1;          // the way through the sections (engine/song.h, Path): on, or straight along the line; and its number
  int newTag() { if (++uids >= 900 && uids < 932) uids = 932; return uids; }          // 900 to 931 are the sections Auto Song makes
  std::vector<NodeM> nodes; bool nodesOn = true;
  Fresh fresh; double stemBpm = 0; std::string stemDir;            // how much the bars of the stems are played with; and the tempo the stems were made at, if this song was brought in as stems
  std::string maker; uint64_t form = 0;       // Auto Song's dials and dice, and the arrangement as it made it
  std::shared_ptr<const std::string> takes;          // every remix that was made of it, as the page wrote them down: no step of Undo, and all of those share it
  bool bare = false;                         // it was begun with nothing, so a new track comes without notes, too
  Said did;                                  // only in the songs Undo keeps: what was done to this one
  Life life;                                 // in the file only once there is a version of it
  std::string body, remix;                   // a song that was brought in: what it came apart into, as it lay there at first (stems.mm writes it: bodyOf); and what the Remix page has made of it since (web/js/remix.js). Both are JSON
  std::string vis;                            // what it looks like on the Visuals page: effects, words, colour and so on, as the page wrote it down (web/js/vset.js). Nothing: it has no wish of its own. No step of Undo
  Alone alone;                                // one take that is listened to by itself (comp.h)
  std::array<float, NCREW> part{}; uint8_t partMute = 0, partSolo = 0; bool desked() const { return partMute || partSolo || std::any_of(part.begin(), part.end(), [](float v) { return v != 0; }); }          // the faders of its five parts, in dB, and which of them are muted or on solo: a bit for each
  std::vector<MarkerM> markers;              // the places along it that have a name. One whose section is too short for it, or gone, waits unseen
  Newer newer; std::map<int, Newer> secNewer;          // what a newer version of the app wrote about the song, and about each of its sections, by their name tags (newer.h)
  std::map<std::string, HeadM> resting;       // parts this song does without at the moment, as you had them: when a dial brings one back, so are your knobs. Not in the file
  void tag() { std::vector<int> seen; for (auto &s : sec) uids = std::max(uids, s.uid); for (auto &m : markers) uids = std::max(uids, m.sec); for (auto &[k, h] : heads) { for (auto &c : h.clips) uids = std::max(uids, c.sec); for (auto &r : h.rides) for (auto &x : r.pt) uids = std::max(uids, x.sec); } for (auto &s : sec) { if (s.uid <= 0 || std::find(seen.begin(), seen.end(), s.uid) != seen.end()) s.uid = newTag(); seen.push_back(s.uid); } }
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
  // Is there anything about the way through the sections that is not simply the next one? And that way from its beginning, laid out as a line of its own: section by section until so many seconds are over, and the last of them to its end.
  // Its total, secsOn and framesOn are then those of the way. from: not from the beginning, but from there on. which: the section and the round at every step of it
  bool roams() const { return way && std::any_of(sec.begin(), sec.end(), [](const Section &s) { return !s.plain(); }); }
  Path step(Path p) const { const int n = (int)sec.size(); if (n < 1) return p; if (way) return onward(sec.data(), n, dice, p); return {(p.cur + 1) % n, 0, p.gone + 1, false}; }
  Project along(double secs, Path from = {}, std::vector<Path> *which = nullptr) const {
    Project q; q.bpm = bpm; const size_t n = sec.size(); if (!n) return q; std::vector<double> each(n, -1); double t = 0; Path p = from; p.cur = clampv(p.cur, 0, (int)n - 1);
    while (q.sec.size() < 50000 && (q.sec.empty() || t < secs - 1e-6)) { const size_t c = (size_t)p.cur; if (each[c] < 0) { Project one; one.bpm = bpm; one.sec = {sec[c]}; each[c] = one.secsOn(0, one.total()); } t += each[c]; q.sec.push_back(sec[c]); if (which) which->push_back(p); p = step(p); } return q; }
};

// ---------------------------------------------------------------- clips and pads the way the engine wants them, with their audio
// Is an audio track the drums? Its name says: a kick heard in it is a kick for whatever on the board breathes with the kick
inline bool drumName(const std::string &n) { auto is = [](const std::string &w) { for (const char *k : {"drums", "drum", "kick", "kicks", "beat", "beats", "break", "breaks", "kit"}) if (w == k) return true; return false; }; std::string w; for (size_t i = 0; i <= n.size(); i++) { const unsigned char c = i < n.size() ? (unsigned char)n[i] : ' '; if (isalnum(c)) w += (char)tolower(c); else { if (is(w)) return true; w.clear(); } } return false; }
using GetSample = std::function<std::shared_ptr<Sample>(const std::string &)>;
// A track that is a piece of a stem (engine/sift.h), or goes along with one: its part is the stem's, a slash and a capital: st:drums/K, st:drums/H, st:vocals/D. No name of a track comes out like that, for what is made of a name is small letters. Where the slash is, or npos
inline size_t limbAt(const std::string &part) { const size_t n = part.size(); return n > 5 && !part.rfind("st:", 0) && part[n - 2] == '/' && part[n - 1] >= 'A' && part[n - 1] <= 'Z' ? n - 2 : std::string::npos; }
// All of them are still one drummer, or one voice: when their bars are played with, they go by the same dice: those of the stem itself if it is there, else those of the first of them. (web/js/stems.js, diceOf, says the same to the window.)
inline int diceOf(const Project &p, const HeadM &m) { const size_t k = limbAt(m.part); int d = -1; if (k != std::string::npos) for (auto &[s, h] : p.heads) if (h.type == T_TRACK && !h.part.compare(0, k, m.part, 0, k) && (h.part.size() == k || limbAt(h.part) == k)) { if (h.part.size() == k) return s; if (d < 0) d = s; } return d; }
// A region that runs past the end of its section stops where the next region of the track begins, if that one starts in a later section: a part made shorter does not play on
// over the part that follows. (web/js/clips.js, heard, says the same to the window.) With nothing after it on its track, it plays on as long as it is
// A region with takes, as k says it: a clip for every piece that is heard, each crossing over into the next. One that goes at a speed of its own through a part whose tempo moves has its cuts where they are in time
inline void takesFor(const Project &p, const ClipM &c, const Clip &k, const GetSample &get, double sr, ClipSet &q) {
  const double spb = k.sync == SY_OFF ? 60 / p.bpm * std::exp2((double)k.semis / 12) : k.spb / sr, turn = k.loop > 0 ? std::min(k.loop, c.len) : c.len; const auto v = takeCuts(*c.tk, c.off, turn * spb, c.rev, p.alone.clip == c.id ? p.alone.take : 0); std::vector<std::shared_ptr<Sample>> s; for (auto &t : c.tk->all) s.push_back(get && std::any_of(v.begin(), v.end(), [&](const TakeCut &x) { return &c.tk->all[(size_t)x.i] == &t; }) ? get(t.file) : nullptr);
  const bool bent = k.sync == SY_OFF && p.paced(); auto beat = [&](double at, double sec) { if (!bent || sec <= 0) return at + sec / spb; double lo = at, hi = at + sec / spb * 4 + 1; for (int i = 0; i < 48; i++) { const double m = (lo + hi) / 2; (p.secsOn(at, m) < sec ? lo : hi) = m; } return hi; };
  for (int n = 0; n < 4096; n++) { const double at = k.at + n * turn; if (at >= k.end - 1e-6 || q.c.size() > 20000) break;
    for (auto &x : v) { const TakeM &t = c.tk->all[(size_t)x.i]; if (!s[(size_t)x.i]) continue; Clip z = k; z.loop = 0; if (!(k.oe > k.oa)) { z.oa = k.at; z.oe = k.end; z.oin = k.fin; z.oout = k.fout; z.obi = k.bi; z.obo = k.bo; } z.bi = z.bo = Bow(); const double x0 = std::round(x.from * sr) / sr; /* whole frames from where the region begins: so all of its pieces are rounded alike, and it sounds like one file */ z.at = beat(at, x0); const double to = beat(at, x.to); z.end = std::min(k.end, to); if (z.end <= z.at) continue; z.fin = x.in / spb; z.fout = x.out / spb; z.pre = x.pre / spb; z.post = x.post / spb + to - z.end; z.s = s[(size_t)x.i].get(); z.spb = k.spb * t.k; z.gain *= t.gain == 0 ? 1.f : db2lin(t.gain); const double D = (t.off - t.at * t.k) * sr; double f = (x.off + (c.rev ? x.from - x0 : x0 - x.from) * t.k) * sr + (t.k == 1 ? std::round(D) - D : 0); /* and every take lies whole frames from the others */ if (std::fabs(f - std::round(f)) < .02) f = std::round(f); z.off = c.rev ? 1 - f : f; if (k.loop > 0 && v.size() == 1 && !(x.in > 0) && !(x.out > 0) && x.from <= 1e-9 && x.to >= turn * spb - 1e-9) { z.loop = k.loop; z.end = k.end; } q.c.push_back(z); }
    if (!(k.loop > 0) || (v.size() == 1 && !q.c.empty() && q.c.back().loop > 0)) break; }
  for (auto &x : s) if (x) q.hold.push_back(x);
}
inline ClipSet *clipsFor(const Project &p, const HeadM &m, const GetSample &get, double sr) {
  auto *q = new ClipSet; q->dice = diceOf(p, m); std::vector<std::pair<Clip, double>> v; std::vector<const ClipM *> tk; const bool crossed = std::any_of(m.clips.begin(), m.clips.end(), [](const ClipM &c) { return c.x.any() || c.pins; }); auto hush = [&](int id) { return crossed && std::any_of(m.clips.begin(), m.clips.end(), [&](const ClipM &c) { return c.id == id && c.mute; }); }; for (auto &c : m.clips) {
    double len = 0, s0 = p.startOf(c.sec, &len); if ((c.mute && (!crossed || c.letter >= 0)) || s0 < 0 || c.at >= len - 1e-9 || c.len <= 0) continue; auto s = get && !c.tk && !c.mute ? get(c.file) : nullptr; if (!s && !c.tk && !c.mute) continue;       // a clip past the end of its section waits there, unheard
    Clip k; k.id = c.id; k.at = s0 + c.at; k.end = k.at + c.len; k.s = s.get(); k.dir = c.rev ? -1 : 1; double f = c.off * sr; if (std::fabs(f - std::round(f)) < .02) f = std::round(f); k.off = c.rev ? 1 - f : f; k.spb = sr * 60 / clampv(p.bent && c.sync == SY_OFF ? p.bpm : c.bpm, 20., 999.); k.loop = c.loop > 0 ? std::max(c.loop, 1. / 32) : 0; k.gain = c.gain <= -59.5f ? 0 : db2lin(c.gain); k.semis = c.semis + (drumName(m.name) ? 0 : p.shift); k.fin = std::min(c.fin, c.len); k.fout = std::min(c.fout, c.len); k.sync = p.bent && c.sync == SY_OFF ? SY_PITCH : (uint8_t)c.sync; k.bi = c.bi; k.bo = c.bo; v.push_back({k, s0 + len}); if (c.tk) tk.push_back(&c); else if (s) q->hold.push_back(s); }
  std::stable_sort(v.begin(), v.end(), [](const auto &a, const auto &b) { return a.first.at < b.first.at; });
  for (size_t i = 0; i < v.size(); i++) { Clip &k = v[i].first; const double edge = v[i].second; if (k.end > edge + 1e-9) for (size_t j = i + 1; j < v.size(); j++) if (v[j].first.at >= edge - 1e-9 && !hush(v[j].first.id)) { if (v[j].first.at < k.end) { k.end = v[j].first.at; k.fout = std::min(k.fout, k.end - k.at); } break; } if (crossed) continue; if (auto t = std::find_if(tk.begin(), tk.end(), [&](const ClipM *c) { return !k.s && c->id == k.id; }); t != tk.end()) takesFor(p, **t, k, get, sr, *q); else q->c.push_back(k); } if (crossed) crossLay(p, m.clips, v, sr, *q, [&](const ClipM &c, const Clip &k) { takesFor(p, c, k, get, sr, *q); }); if (!tk.empty() || crossed) std::stable_sort(q->c.begin(), q->c.end(), [](const Clip &a, const Clip &b) { return a.at < b.at; });
  q->sum(); return q;
}
// The points of one lane as they lie along the song. Where two parts meet, the end of the one comes before the beginning of the other
inline std::vector<RidePt> lineOf(const Project &p, const RideM &r) {
  std::vector<std::pair<double, RidePt>> v; for (auto &a : r.pt) { double len = 0; const double s0 = p.startOf(a.sec, &len); if (s0 >= 0 && a.at <= len + 1e-9) v.push_back({s0, {s0 + a.at, a.v, a.bend}}); }
  std::stable_sort(v.begin(), v.end(), [](const auto &a, const auto &b) { return a.second.at != b.second.at ? a.second.at < b.second.at : a.first < b.first; }); std::vector<RidePt> q; for (auto &x : v) q.push_back(x.second); return q;
}
inline RideSet *ridesFor(const Project &p, const HeadM &m) {                  // none: nothing moves by itself
  RideSet *q = nullptr; for (auto &r : m.rides) { if (!r.on || r.pt.empty()) continue; const std::vector<RidePt> v = lineOf(p, r); if (v.empty()) continue; if (!q) q = new RideSet; q->lane.push_back({r.dev, r.par, (int)q->pt.size(), (int)v.size()}); q->pt.insert(q->pt.end(), v.begin(), v.end()); }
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
// The ways out that a song has whether it uses them or not
inline void waysOut(Project &p) { for (int s = USERHEADS; s < MAXHEADS; s++) if (!p.heads.count(s)) p.heads[s] = freshHead(T_ECHO + s - H_ECHO); }
// A bus nobody has touched isn't written into the file. So a song from before there were any is still the same file, and the same record in the crate
inline bool asItComes(const HeadM &m) { return (m.type == T_A || m.type == T_B) && !m.newer.any() && m.rack.empty() && m.cables.empty() && m.rides.empty() && !m.mute && !m.insert.sub && m.x < 0 && m.bus[0] <= 0 && m.bus[1] <= 0 && m.heed < 0 && m.par == freshHead(m.type).par; }
// Nothing on A (0) or B (1), and nothing goes there: then it is drawn nowhere (web/js/buses.js asks the same)
inline bool busIdle(const Project &p, int b) { if (auto q = p.heads.find(H_A + b); q != p.heads.end() && !asItComes(q->second)) return false; for (auto &[s, m] : p.heads) if (m.bus[(size_t)b] > 0 || std::any_of(m.rides.begin(), m.rides.end(), [&](const RideM &r) { return !r.dev && r.par == P_BUS + b; })) return false; return true; }
// The knob of a device that says which track it listens to, -1 if it has none, and whether it is listening right now
inline int keyKnob(int type) { return type == DV_ANVIL ? AN_KEY : type == DV_CHOIR ? CO_KEY : type == DV_TRIPTYCH ? TP_KEY : -1; }
inline bool aboutWhom(int type, int p) { const int k = keyKnob(type); return k >= 0 && (p == k || p == (type == DV_ANVIL ? (int)AN_SOURCE : type == DV_CHOIR ? (int)CO_FROM : (int)TP_SOURCE)); }          // the two that say whom it listens to: those are chosen, no line and no cable turns them
// The knobs no line turns: the volume of your speakers is yours, and the walls of a room, those of Space and of CATACOMB, are worked out from the knobs as they were set, before anybody hears them (web/js/lanes.js says the same)
inline bool byHand(int type, int p) { return type == T_OUT ? p == M_VOL : type == T_SPACE && p >= V_ROOM && p <= V_WIDTH; } inline bool devByHand(int type, int p) { return aboutWhom(type, p) || (type == DV_CATACOMB && (p == CY_ROOM || p == CY_BIG)); }
inline bool hearing(const DevM &d) { const int k = keyKnob(d.type); return k >= 0 && d.par.size() > (size_t)k && (d.type == DV_ANVIL ? d.par[AN_SOURCE] > 1.5f : d.type == DV_CHOIR ? d.par[CO_FROM] > 2.5f : d.par[TP_SOURCE] > 1.5f); }
// The track it listened to is gone: then it listens to itself again, or sings with a voice of its own
inline bool deafen(DevM &d, const std::function<bool(int)> &gone) { const int k = keyKnob(d.type); if (k < 0 || d.par.size() <= (size_t)k || d.par[(size_t)k] < 0 || !gone((int)d.par[(size_t)k])) return false; if (hearing(d)) d.par[d.type == DV_ANVIL ? (size_t)AN_SOURCE : d.type == DV_CHOIR ? (size_t)CO_FROM : (size_t)TP_SOURCE] = 0; d.par[(size_t)k] = -1; return true; }
// Can a track be listened to? A group can't: it has no sound of its own until all of its tracks are done
inline bool canBeHeard(const Project &p, int s) { auto h = p.heads.find(s); return s >= 0 && s < USERHEADS && h != p.heads.end() && h->second.type != T_GROUP && h->second.type != T_NERVE; }
// Whom these tracks need besides themselves: the groups they play into, and all that is listened to, with the group that can mute it. The echo, the space, A, B and what is left of the mix listen as well
inline std::set<int> behind(const Project &p, const std::set<int> &need) {
  std::set<int> a, l; for (auto &[s, m] : p.heads) if (need.count(s) || s >= USERHEADS) { if (m.out >= 0) a.insert(m.out); if (m.heed >= 0) l.insert(Heed::slot(m.heed)); for (auto &d : m.rack) if (hearing(d)) l.insert((int)d.par[(size_t)keyKnob(d.type)]); }
  for (int k : std::set<int>(a)) if (auto g = p.heads.find(k); g != p.heads.end()) { if (g->second.heed >= 0) l.insert(Heed::slot(g->second.heed)); for (auto &d : g->second.rack) if (hearing(d)) l.insert((int)d.par[(size_t)keyKnob(d.type)]); }
  for (int k : l) { a.insert(k); if (auto h = p.heads.find(k); h != p.heads.end() && h->second.out >= 0) a.insert(h->second.out); } return a;
}
// A track plays into a group that is there, or into the mix. A group plays into the mix. And who listens to a track that is gone listens to nobody, or to the kick again
inline void tidyOuts(Project &p) {
  for (auto &[s, m] : p.heads) { if (const int k = Heed::slot(m.heed); k >= 0 && (k == s || !canBeHeard(p, k))) m.heed = -1; for (auto &d : m.rack) deafen(d, [&](int k) { return !canBeHeard(p, k); }); }
  for (auto &[s, m] : p.heads) if (m.out >= 0) { auto g = p.heads.find(m.out); if (s >= USERHEADS || m.type == T_GROUP || g == p.heads.end() || g->second.type != T_GROUP) m.out = -1; }
}

}  // namespace ch
