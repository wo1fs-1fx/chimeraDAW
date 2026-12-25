// The crate: songs that are done, each of them a record, and two decks to play them on. crate.mm says what can be done with them; ghost.mm and engine/desk.h how two of them play at once.
#pragma once
#include "ghost.h"

namespace ch {
// One record. It lies in the folder Crate as a song like any other, with a picture of its sound beside it. This is what stands on its label
struct Disc {
  struct Bit { std::string name; int bars = 8, kind = 0; };
  std::string id, title, of, key, salt, src; double bpm = 174, beats = 0, pitch = -1, in = -1; std::vector<Bit> bits; static constexpr int HOT = 8; std::array<double, HOT> hot{-1, -1, -1, -1, -1, -1, -1, -1}; uint8_t yours = 0; bool seen = false;          /* hot: places you want to come back to, in beats from its top, or -1. yours: a bit for each of them that you have set or thrown away yourself; the others set themselves (cues.mm). seen: they have been looked for, since its last picture */          // of: the song it was made of. src: the file that one was split from, as one number, if it was split here (stems.mm: bytesOf). key, salt: which recipe of the Remix page, and which dice. beats: how long it is. pitch: the note it is in, 0 to 12, or -1 if nobody could tell. in: where you want it to come in, in beats from its top, or -1: where I would. bits: its sections
  float loud = -70; bool pic = false, due = false, gone = false, bare = false;   // pic: there is a picture of it. due: a new one has to be taken. gone: its file isn't there. bare: there is nothing to hear in it
  bool own = false; std::string style; double heat = -1, root = -1, song = 0, last = 0; int heard = 0; bool roams = false;          /* roams: it goes a way of its own (way.mm), so nobody can say what comes after the part it begins with */          // for Endless (evening.h). own: it made this one, and nobody has kept it yet, so it lies in a folder of its own and may go again. style: what Auto Song wrote it as, if it never came apart. heat: how hard it is, 0 to 1, or -1 if nobody can say. root, song: the note and the tempo the song was in that it was made of. last: when it was heard last, in seconds since 1970. heard: how often tonight
  std::string two, duo; bool every = false;          // two: the recipe of the second remix in it, if there is one. It plays from the second drop on, or in every drop (every). duo: how its singer shares the song with somebody
  // The song has become shorter: a place beyond its end is none
  void within() { for (size_t i = 0; i < hot.size(); i++) if (hot[i] >= beats) { hot[i] = -1; yours &= (uint8_t)~(1 << i); } }
  // Its drops: where each begins and ends. Sections of one that follow each other are one drop. A cold open is a taste of the one to come and counts for none, unless the song has no other: whoever plays one drop of a record means the one it builds up to
  static bool taste(const char *name) { return !strcmp(name, "COLD OPEN"); }
  std::vector<std::pair<double, double>> drops() const { const bool more = std::any_of(bits.begin(), bits.end(), [](const Bit &b) { return b.kind == K_DROP && !taste(b.name.c_str()); }); std::vector<std::pair<double, double>> v; double a = 0; bool on = false; for (auto &b : bits) { const double n = std::max(1, b.bars) * 4.; const bool in = b.kind == K_DROP && !(more && taste(b.name.c_str())); if (in) { if (on) v.back().second = a + n; else v.push_back({a, a + n}); } on = in; a += n; } return v; }
};
// Is b still the remix that a is, or another one? Turn a dial of it, and it is still the same
struct Project; bool sameRemix(const Project &a, const Project &b);
// automatic: one after the other, by itself. after: how many drops of one are heard before the next comes in, 0 for all of it. kind: how (engine/desk.h, BlendKind), or -1 for another way each time. bars: how long they play together. hold: everything at the tempo that is playing
struct Crate { std::vector<Disc> list; bool automatic = false, hold = false, keys = false, level = true, spin = false; int after = 1, kind = BL_BUILD; double bars = 8; std::vector<std::string> shots; struct { double at = -1, since = 0; int doc = 0; } start; };          // shots: the sounds on the pads between the decks, if you have chosen others. start: a record that is put on while nothing plays, and begins as soon as all of it is there: from where, since when it waits, and which song it is

// The picture of a song. An engine of its own plays it through once, forty times as fast as you could listen. For every 24th of a beat it keeps how far its lows, its mids and its highs go, and how loud its drums, its bass, its music and its voice are
struct Press {
  static constexpr int GRID = 24, N = 8; std::string id; Project p; std::unique_ptr<Engine> e; uint8_t of[USERHEADS] = {0}; int settle = 60; double from = 0, to = 0, since = 0; std::vector<uint8_t> pic; float loud = -70; std::vector<Trash> junk; bool stale = false; std::atomic<bool> stop{false}, over{false};          // from, to: the first drop, which is where its loudness is measured. stale: the record isn't what it was when this began, so nobody wants to see it
  void work(); ~Press() { Bounce::sweep(junk); }          // on the main thread
};
}  // namespace ch
