// What has just been played: the last two minutes of the mix, and of every track by itself. Keep That (keep.mm) cuts a piece out of it.
//
// The engine leaves the last second of everything it makes in its taps (engine/core.h). A thread of the app's takes it out of there a few times
// a second and puts it down here, page by page. A page in which a track is silent takes no room, and where nothing sounds at all there is none:
// so what was played before somebody went for a coffee is still here when they are back. None of it gets onto the disk unless somebody says so.
#pragma once
#include <condition_variable>
#include <deque>
#include <memory>
#include <mutex>
#include <thread>
#include <vector>
#include "../engine/engine.h"

namespace ch {
// A piece of it, from one bar line to another. c0: what the engine's clock said at its beginning. f0, f1: its two ends in frames of the engine, seldom whole ones. even: it had one tempo all the way; if not, bpm is what
// it comes to. lag: so many frames later it comes out of the mix. uid, at, p: the section it began in, how many beats into it, and where on the line that was. bars: how many there are, which can be fewer than was asked for
struct Span { int bars = 0; double beats = 0, c0 = 0, f0 = 0, f1 = 0, bpm = 174, at = 0, p = 0; bool even = true; int lag = 0, uid = 0; };

// A beat line in a still copy of it: at which frame of the copy, the how manieth beat of its section it is, and which section that was
struct Tick { double f = 0; int n = 0, uid = 0; };

struct Memory {
  static constexpr int PAGE = 4096; static constexpr double SECS = 120, SEAM = .012; static constexpr size_t MOST = 128u << 20;          // SECS: how much of the mix there is. SEAM: seconds in which the end of a piece turns into what was there before its beginning. MOST: the room for the tracks. If many of them sound all the time it is less than two minutes of each
  std::atomic<int64_t> *since = nullptr;                                     // from which frame of the engine on somebody has to know where the song was (ears.h)
  void open(Engine *eng); void close(); ~Memory() { close(); }
  void watch(Head *h); void leave(Head *h);                                  // a track has come; it is about to go
  int of(const Head *h);                                                     // its number in here. 0: there is nothing of it. The mix is 0 as well, and has always been there
  int64_t first(int id);                                                     // the first frame of it that is still here, counted as the mix counts them
  int64_t last(int id);                                                      // and where it ends for now
  bool read(int id, int64_t a, int64_t n, float *l, float *r);               // from frame a on. No: that isn't here any more, or hasn't been made yet
  bool hold(int id, const std::vector<Went> &v, double now, int ahead, Sample &s, std::vector<Tick> &t);             // all of it at once, to look at and to choose from while the music goes on: everything until now, one after the other. Where the song stood still there are only the two seconds in which it rang on. No: that is less than half a second. ahead: by how much this track comes by here before it does so in the mix
  void drain();                                                              // everything the engine has made until now. The thread does it by itself
  size_t room();                                                             // how many bytes it takes

  // Plain functions, for the tests as well. v: where the song was, line by line (went.h). now: what is heard at this moment. from: the first frame there is
  static bool span(const std::vector<Went> &v, double sr, double now, double from, int bars, Span &s);           // the last so many bars that were heard to their end. Fewer, if there are no more; no, if there isn't one
  static double soon(const std::vector<Went> &v, double now);                // at which frame the bar that is playing ends, if that is less than a beat away: whoever presses a little early means that one. 0 if not
  static double frameOf(const std::vector<Went> &v, double clock);           // when the clock said so
  static void seam(float *l, float *r, int64_t n, const float *bl, const float *br, int d);                      // n frames that go round without a click: over the last d of them the end turns into bl, br, which is what was heard just before their beginning
 private:
  struct One { int id; float top; std::unique_ptr<int16_t[]> d; }; struct Page { int64_t f; std::unique_ptr<uint8_t[]> mix; std::vector<One> one; };          // top: the loudest in it. The sixteen bits of a track count from there down, so a quiet page is as fine as a loud one
  struct Strand { Head *h; int id = 0; int64_t off = 0, since = 0; bool in = false; };                             // off: how far the frames of its tap are behind those of the mix
  Engine *e = nullptr; std::mutex m, wm; std::condition_variable cv; std::thread th; std::atomic<bool> off{false}; std::deque<Page> past; std::vector<Strand> on; int ids = 0; int64_t at = -1, begin = 0, bare = 0; size_t thin = 0, bytes = 0; std::vector<float> x = std::vector<float>(PAGE * 2);          // at: the next frame to come. begin: the first there is. thin: so many of the oldest pages have only the mix left, and bare is the first frame of which there are tracks as well
  void take(int64_t a); void trim(); int64_t firstOf(int id) const; static float copy(const Tap &t, int64_t from, int n, float *o);
};
}  // namespace ch
