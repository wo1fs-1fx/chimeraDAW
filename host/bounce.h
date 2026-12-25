// Bouncing: the song, the cycle, a section or chosen regions written to files faster than they play. An engine of its own does it, on
// a thread of its own, from a copy of the song. So what you hear doesn't change while it works, and what you do meanwhile isn't in it.
#pragma once
#include <cstdio>
#include <functional>
#include <memory>
#include <set>
#include <string>
#include <vector>
#include "model.h"
#include "../engine/listen.h"
#include "../engine/loud.h"

namespace ch {
enum Tail { TL_CUT, TL_RING, TL_WRAP, TL_ON };       // at the end: stop dead; stop and let it ring out; go round, so it loops without a seam; let the song go on (into nothing) and keep what still sounds

struct Bounce {
  struct Out {                               // one file. slot -1 is the mix; otherwise what that head sounds like
    int slot = -1; std::vector<int> many; std::map<int, float> loud; std::string name, path;          // many: these heads, added up. loud: how loud some of them go into it
    long skip = 0, need = 0, got = 0; FILE *f = nullptr; float peak = 0; long quiet = 0, over = 0, ring1 = 0; bool done = false, hiss = false;          // hiss: an old record is on it, which never falls silent by itself. ring1: how long a tail it may have
    // Chosen regions of one track: from a to b on the line, in beats. Their first seconds and their tail are kept, because the tail of a loop is laid over its beginning; the rest goes straight to the file
    bool own = false; double a = 0, b = 0, ring = 0; long keep = 0; std::vector<float> hL, hR, tL, tR; std::set<int> ids, secs; std::vector<ClipM> was;           // ring: how much longer than its place it sounds, in beats. was: the regions as they were
    std::shared_ptr<Loud> ear; std::map<int, std::shared_ptr<Wait>> wait; int behind = 0; bool raw = false;             // it is listened to while it is written, so that it can be said how loud the file is. raw: it is written in full for now, because it is to be brought to a loudness afterwards
    std::shared_ptr<Convolver> room; double e = 0, echo = 0, space = 0;       // an instrument's own room, which is part of its sound; how much it sent to the echo and the reverb while it sounded
  };
  std::unique_ptr<Engine> e; Project p; std::vector<Out> out; double a = 0, b = 16; Tail tail = TL_CUT; int times = 1, bits = 24, settle = 60, block = 512, tag = 0 /* which of several this is */; bool loop = false; long least = 0; bool way = false; double about = 0; long steps = 0;          // least: so many frames it goes on for when the song is over, however quiet that is (a film goes dark in them). way: it goes the way through the sections, and not straight along the line. about: for so many seconds, and then to the end of the section it is in. steps: how many frames that is (Project::along)
  std::function<void(Bounce &, double beat, const float *, const float *, int)> each;                                                  // sees every buffer as it goes by (the visuals for Blender are worked out here)
  std::function<void(Bounce &)> after;       // on its own thread, when every file is whole: whatever else is to become of them (formats.mm)
  std::function<void(Bounce &)> then;        // on the main thread, when it is done or was stopped
  std::function<void(Bounce &)> job;         // something else is made of the second engine than files (freeze.mm)
  std::atomic<float> done{0}; std::atomic<bool> stop{false}, over{false}; bool ok = false; std::string err, title; std::vector<Trash> junk; double told = 0; std::vector<std::string> made; std::vector<float> irL, irR;              // made: folders made for it, the inner ones first. ir: the song's reverb

  long frames(double beats) const { return std::lround(beats * e->sr * 60 / p.bpm); }
  long framesOn(double from, double to) const { return p.paced() ? p.framesOn(from, to, e->sr) : frames(to - from); }          // from one place on the line to another: a song whose sections have a pace of their own takes as long as they make it
  void work();                               // on its own thread
  double aimAt = 0; Aimed aimed;          // mix.mm. aimAt: how loud the mix is to be, 0: as it is. aimed: what became of that
  double goes = 0;                           // the same as steps, in beats
#ifdef __OBJC__
  NSArray *says(const std::vector<Out> &files) const; NSDictionary *did() const;          // the tests read this file without Apple's words
#endif
  static bool head(FILE *f, int bits, long frames, double sr, bool loop, double beats, double bpm, int root);                              // the start and the end of a WAV, once its length is known. A loop says so inside: where it goes round, its tempo and its beats
  static std::string sweep(std::vector<Trash> &junk);                                // main thread
  void tidy();                               // takes its folders away again, if they are empty
 private: void loudly(Out &o); void hearAgain(Out &o) const; void write(Out &o, const float *l, const float *r, int n); void put(Out &o, const float *l, const float *r, int n); void take(Out &o, const Head *h, long at, const float *l, const float *r, int n); void finish(Out &o); bool openAll(); void closeAll(); std::vector<uint8_t> bytes; uint32_t dice = 22222;
};
}  // namespace ch
