// Your samples. A folder on disk is the library: what you drop in is copied there, listened to once, and remembered.
#pragma once
#import <Foundation/Foundation.h>
#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <set>
#include <string>
#include "../engine/listen.h"

namespace ch {
struct Snd { std::string id, file, name, dir, ext, kind; double sec = 0, bpm = 0; int sr = 0, ch = 0, root = -1; bool minor = true, guess = false, star = false, ok = false, bad = false; float sure = 0, lufs = -70; int hits = 0; Ear ear; std::vector<int> kit; long long size = 0; double stamp = 0; double beats() const { return bpm > 0 ? sec * bpm / 60 : 0; } };
// guess: the tempo came from listening, not from the name or the length. ear: what it is made of, bar by bar. kit: for a drum loop, where its kick, snare, clap, hat, open hat, ride, tom and rim start and end, in ms, and how loud they are, in dB; -1 for the ones it hasn't got

NSDictionary *earJson(const Ear &e); NSArray *kitJson(const std::vector<int> &k);
struct Library {
  std::string root, cache; double rate = 48000; std::atomic<double> songBpm{174};        // everything is converted to the engine's rate as it is loaded
  std::function<void(const std::vector<std::string> &)> news; std::function<void(const std::string &)> loaded; std::function<void()> busyChanged; std::function<void(const std::string &)> trouble; std::function<bool(const std::string &, std::string &, double &)> known;     // known: any thread, what a sound the app made itself is, so it needn't guess. The others on the main thread: these ids are new or changed; this file can now be played

  void open(const std::string &folder, const std::string &keep);             // reads what it remembers, then looks for changes
  void scan(); bool import(const std::vector<std::string> &paths, std::string &err); std::string adopt(const std::string &name, const std::string &dir, NSData *d);    // adopt: a file that arrived as bytes. Returns its place in the library
  std::shared_ptr<Sample> get(const std::string &file);                      // main thread. Null the first time: it is on its way, and `loaded` says when
  std::shared_ptr<Sample> getNow(const std::string &file);                   // waits for it
  NSData *tints(const std::string &id);                                      // any thread: its lows, mids and highs along its length, for coloring that picture
  NSData *waves(const std::string &id, int d);                               // any thread: its picture and its hits, for drawing
  std::vector<Snd> list(); bool find(const std::string &id, Snd &s); bool findFile(const std::string &file, Snd &s); void set(const std::string &id, const std::function<void(Snd &)> &f); int left() const { return todo; } int total() const { return jobs; } void waitUntilDone();
  static std::string plain(const std::string &file); static std::string idOf(const std::string &file);           // plain: the same letters written one way. “é” can be one character or two, and the disk and the Finder don't agree which
  static bool audio(const std::string &name); static std::shared_ptr<Sample> decode(const std::string &path, double rate, std::string *err = nullptr, Snd *about = nullptr, double most = 0, const std::atomic<bool> *stop = nullptr);          // most: how many seconds of it are read. 0: twenty minutes, and an hour of what was recorded here (Spool::hour in ears.h)
  static double secondsOf(const std::string &path);          // secondsOf: how long a file is, without reading it through
  bool missing(const std::string &file); bool failed(const std::string &file) const { return dead.count(file) > 0; } bool holds(const std::string &file) const { return held.count(file) > 0; } void retry(const std::string &file) { dead.erase(file); } std::string path(const std::string &file) const { return file.empty() || file[0] == '/' ? file : root + "/" + file; }
 private:
  std::mutex m; std::map<std::string, Snd> all; std::map<std::string, std::shared_ptr<Sample>> held; std::map<std::string, double> used; std::set<std::string> coming, dead; std::atomic<int> todo{0}, jobs{0}; NSOperationQueue *q = nil, *lq = nil; bool scanning = false, again = false; void listen(Snd s); void relisten(const Snd &s); void save(); double savedAt = 0; void trim(size_t most = 0); void spare(bool all);
  std::map<std::string, Snd> away;          // those in a folder that can't be looked into just now: its disk is off, or nobody may. They aren't in the list, and what is known of them is kept until they are there again
};
}  // namespace ch
