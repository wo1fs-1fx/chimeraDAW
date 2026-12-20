// The sounds the app makes itself, the first time it starts. engine/forge has the recipes; this has them made and put in the library.
#pragma once
#include <functional>
#include <string>

namespace ch {
struct Forge {
  static constexpr int VERSION = 1;          // the next number when the recipes change: then all of them are made again
  static constexpr const char *PLACE = "Chimera";                              // their folder among the samples
  static bool wanted(const std::string &samples);                              // not made yet, or by an older version
  static void start(const std::string &samples, std::function<void(int made, int all)> told);          // on a few quiet threads. told: on the main thread, after each one
  static bool known(const std::string &file, std::string &kind, double &bpm);  // any thread: what one of them is, from its place in the library. Nothing to guess here
  static void forget(const std::string &samples);                              // so that they are made again
};
}  // namespace ch
