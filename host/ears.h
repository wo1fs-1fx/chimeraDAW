// What comes in from outside: the microphones and interfaces of this Mac, how loud it is there, and how it gets onto the disk.
//
// The device's own thread only copies what it heard into a ring and says when that was. A thread of the app's writes it to the disk while it
// is recorded, at the device's own rate, into a file that can be opened at any moment. Where on the song's line it belongs is worked out from
// two things that are written down as well: at which moment every frame of the engine was heard, and where the song was in that frame.
//
// A real input is opened only if `real` is set, which main.mm does for a person's own start, and for nothing else: not for a test, and not
// without a window. In a test there is a false one instead: CHIMERA_DAW_INPUT is a WAV that comes in as if from an interface, or a list of such (ears.mm: False).
#pragma once
#include <CoreAudio/CoreAudio.h>
#include <atomic>
#include <climits>
#include <condition_variable>
#include <cstdio>
#include <deque>
#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <set>
#include <string>
#include <thread>
#include <vector>
#include "../engine/engine.h"

namespace ch {
inline double hostS() { return 1e-9 * (double)clock_gettime_nsec_np(CLOCK_UPTIME_RAW); }          // in seconds, the clock the stamps of the audio devices are in

// At which moment the frames of the engine are heard. Whoever hands out the sound writes down the first of every buffer (main.mm: speakers); any thread may ask
struct Moments {
  static constexpr uint32_t N = 4096; struct M { std::atomic<int64_t> f{0}; std::atomic<double> t{0}; }; std::array<M, N> a; std::atomic<uint64_t> w{0};
  void note(int64_t f, double t) { auto R = std::memory_order_relaxed; const uint64_t i = w.load(R); a[i % N].f.store(f, R); a[i % N].t.store(t, R); w.store(i + 1, std::memory_order_release); }
  bool frame(double t, double sr, double &f) const;                          // which one is heard at this moment. No: nothing has sounded, or it is too long ago
  double when(double f, double sr) const;                                    // and when this one is, counted from the last that were written down
};

// The app's own sound stood still for a moment: a buffer came too late, or it comes out of another device now. From frame f of the engine on everything is heard s seconds later than what was before it lets expect. One odd stamp
// is no such thing, and neither is a clock that runs a little fast: only what stays is
struct Halt { int64_t f; double s; };
struct Halts { std::deque<Halt> v; void read(const Moments &m, double sr); private: uint64_t at = 0; double off = 0; std::array<double, 8> x{}; int64_t f0 = 0; int n = -1; };          // read: what has been written down since the last time

// An input as the lists show it. Its name may have a person's name in it, so it is told to the window and kept on this Mac, but not written into a song
struct EarInfo { std::string uid, name; int ch = 1; double sr = 48000; bool main = false, air = false; };          // main: the one the Mac is set to. air: Bluetooth

// Where the app's sound comes out. phones: 1 of headphones, 0 of speakers, -1 it doesn't say
struct Speak { int phones = -1; std::string uid, name; bool air = false; };

// An input that is open
struct Mic {
  static constexpr int MOST = 64; std::string uid, name, dev; int ch = 1; double sr = 48000, late = 0; bool main = false, air = false;          // late: so much later than it was heard does the device say that it was, in seconds. dev: the device's own tag, also if it was asked for as the one the Mac is set to (uid is empty then)
  struct Stamp { uint64_t at; int n; double s, t; };                         // frames at.. at + n of the ring; s: the device's own count of them; t: when the first of them was heard, as the device says
  std::vector<float> d; uint64_t cap = 0; std::atomic<uint64_t> w{0}, r{0}; Spsc<Stamp, 4096> q; std::array<std::atomic<float>, MOST> peak, over; std::atomic<double> last{0}; std::atomic<bool> shut{false}, odd{false}; std::atomic<uint32_t> lost{0}; std::atomic<int> step{0}; std::atomic<uint32_t> sq{0}; std::atomic<uint64_t> sa{0}; std::atomic<double> st{0}; bool twin = false;          // over: the loudest of what was too loud. last: when something came in last. odd: it began to speak another format. step: how many frames came with the last block, sa and st: which was the first of them, and what its stamp said (sq is odd while that is written). twin: the app's sound comes out of the same device
  std::function<void()> stop; double since = 0; uint32_t out = 0;            // stop: how it is closed again. out: where the app's sound came out when it was opened
  Mic() { for (auto &x : peak) x = 0; for (auto &x : over) x = 0; } void room(); void take(const AudioBufferList *b, const AudioTimeStamp *t); double when(double f) const;          // take: on the device's own thread. when: at which moment frame f of the ring was out there, 0 if nothing has come yet
};

// One track that is being recorded
struct Pin { double n, f; };                                                 // frame n of the file was sung to what was heard in frame f of the engine
struct Spool {
  int id = 0, roll = 0, slot = 0, a = 0, n = 1, doc = 0; std::shared_ptr<Mic> mic; std::string title, name, dir, raw; double sr = 48000; FILE *f = nullptr; std::vector<Pin> pin; double sung = 0, made = 0;          // roll: which recording it belongs to, several tracks to one, and a later one has a higher number. raw: the file it is written to. sung: the frame of the engine it counts from: what was there before is kept, but not shown. made: when it was started
  std::atomic<uint64_t> got{0}; std::atomic<double> until{1e30}; std::atomic<bool> over{false}; double next = -1; bool begun = false; float peak = 0; bool clipped = false; double gaps = 0; std::string why; uint64_t most = UINT64_MAX; double hour = 3600; NSDictionary *said = nil;          // until: the moment it ends. gaps: seconds of it in which nothing came. most: for the tests, a disk that is full after so many bytes. hour: after so many seconds it ends by itself. The library reads no more of a file than that, a WAV can't hold much more, and somebody who has fallen asleep finds an hour of it and not a full disk
};
// A stretch of it that the song ran through without a jump, as it lies in the finished file. uid, at: the section it began in, and how many beats into it. len: beats. off: seconds into the file. bpm: the tempo there. even: it had that tempo all the way. p: where on the line, for telling apart what was sung to the same place
struct Pass { int uid = 0; double at = 0, len = 0, off = 0, bpm = 174, p = 0; bool even = true, soft = false; };          // soft: it is cut in the middle of a sound at one of its ends
struct Caught { int id = 0, roll = 0, slot = 0, doc = 0; std::string title, name, file, why; double sec = 0; bool clipped = false; double gaps = 0; std::vector<Pass> pass; bool saved = false, deaf = false; NSDictionary *said = nil; std::string note; };          // file: its place in the library. deaf: the app had no sound all the while, so there is no telling where on the line it belongs. saved: it was found again after the app had ended in the middle of it. said: what Control wanted to be told again. note: where it is written down until the song that has it is safe

struct Ears {
  bool real = false; std::string root, notes; Moments heard; Engine *e = nullptr;          // root: the library's folder. notes: where it is written down what is being recorded, so it can be found again
  std::function<void()> news, took;                                          // on the main thread: an input came, went, opened or closed; something is finished
  std::function<uint32_t()> playsOn; uint32_t output() const;                // playsOn: the device the app plays on, if it has one of its own (0: it follows the Mac). output: the one it comes out of. Both on the main thread
  void open(Engine *eng, const std::string &library, const std::string &support); void close(); ~Ears() { close(); }
  std::vector<EarInfo> list(); bool here(const std::string &uid); int allowed(); void ask(std::function<void(bool)> then); static void settings(); Speak speaks(); int lagNow();                                                  // speaks: opens nothing, it only asks. lagNow: how many frames later than it is made what the engine makes comes out of it. allowed: 1 yes, 0 not asked yet, -1 no. settings: where the person can say yes after all
  std::shared_ptr<Mic> get(const std::string &uid);                          // the open one, or null
  void want(std::string uid, std::function<void(std::shared_ptr<Mic>, std::string)> then); void leave(const std::string &uid); bool busy() const { return !mics.empty() || opening > 0; } std::string gone(const std::string &uid);          // gone: why it can't go on, or nothing
  bool start(std::vector<std::shared_ptr<Spool>> v, std::string &err); void end(double t); bool rolling(int to = INT_MAX); double songAt(double t); std::vector<std::string> opened(); static void safeNow(const std::vector<Caught> &v); std::vector<Caught> pull(); void finish(double most); std::vector<Caught> found();          // end: at this moment. rolling: something is being recorded, or finished; to: of this recording, or of one before it. songAt: which frame of the song is heard at a moment. opened: the inputs that are open and that nothing is recorded from. safeNow: the song that has them is on the disk, so what was written down about them can go. finish: waits for what is still being written. found: what was cut short the last time
  std::vector<std::shared_ptr<Spool>> now(); void went(std::vector<Went> &o, int64_t from); std::deque<Halt> stood(); std::atomic<int64_t> since{INT64_MAX}; static std::vector<Pass> passes(const std::vector<Went> &v, double a, double frames, double sr, double from, double to, double lo = -1e30, double hi = 1e30);          // since: from this frame of the engine on somebody has to know it, however long ago that is (memory.h). passes: a file at the engine's rate, whose first frame is what came in while frame a of the engine was heard. from, to: which frames of the song count. lo, hi: between which frames of the engine that a is right
  static bool line(const std::vector<Pin> &p, double sr, double esr, double &a, double &r); static bool master(const std::string &from, const std::string &to, double first, double step, double sr, std::string &err);          // line: frame n of the file is frame a + r n of the engine. master: the same sound at the engine's rate, from frame `first` of the old one on; step: how many of the old one go into one of the new one
  static bool write(const std::string &to, const float *l, const float *r, int64_t n, double sr, double place, const std::string &what, std::string &err);          // a WAV of 24 bits. r: null for one channel. place: where on the song's line it begins, in seconds; other apps read that, too
  static bool fit(std::vector<Pin> p, const std::deque<Halt> &halts, double sr, double esr, double &a, double &r, std::vector<Halt> &cut); static std::vector<Pass> parts(const std::vector<Went> &v, const std::vector<Halt> &cut, double a, double frames, double sr, double from, double to);          // the same two, if the app's sound stood still in between (cut: when, and for how many whole frames): a and r are the line as if it hadn't, and a stretch ends where it did and goes on behind it
  double halt(int64_t f); void cable(const float *l, const float *r, int n, int64_t f, double t, double late);          // for the tests: what the app plays, for a false input that has a cable to it. t: when it was handed out, late: how long it takes to be heard. halt: for so many seconds the app's sound shall stand still now, before frame f
  double free(const std::string &dir);
  struct False; std::shared_ptr<False> fake;
 private:
  std::mutex m; std::condition_variable cv; std::thread th; std::atomic<bool> off{false}; std::map<std::string, std::shared_ptr<Mic>> mics; std::atomic<int> opening{0}; std::vector<std::shared_ptr<Spool>> spools; std::vector<Caught> done; std::multiset<int> closing; std::deque<Went> path; Halts halts; std::mutex pm; dispatch_queue_t dq = nil, mq = nil; int ids = 0; double notedAt = 0; std::shared_ptr<bool> alive = std::make_shared<bool>(true);
  void work(); void drink(Mic &k, const std::vector<std::shared_ptr<Spool>> &on); void put(Spool &q, const std::vector<float> &x, int n); bool head(Spool &q); void note(Spool &q); void wrap(std::shared_ptr<Spool> q); std::string noteOf(int id) const; std::string openReal(std::shared_ptr<Mic> k); std::string openFalse(std::shared_ptr<Mic> k); void drainPath();
};
}  // namespace ch
