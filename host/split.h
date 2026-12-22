// The stem splitter (split.mm): a finished song taken apart into its drums, its bass, its voice and the rest, on this Mac's own graphics chip.
#pragma once
#include <functional>
#include <string>
#include <vector>
namespace split {
constexpr int RATE = 44100, SEG = 343980;                       // what the nets were taught with: 44.1 kHz, 7.8 seconds at a time
struct File { const char *name; long long bytes; const char *sha; };          // a file of weights, as Meta gives it away: how long it is, and its SHA-256
struct Kind { const char *id, *name, *what; std::vector<File> files; long long bytes() const { long long n = 0; for (auto &f : files) n += f.bytes; return n; } };          // files: one net, or four that each do one stem
const std::vector<Kind> &kinds();                              // fast, six, best
// L, R: the whole song at RATE. out: pieces of every stem as they are done, in order, stem by stem. go: how far along it is, 0 to 1; says false to stop. Returns what went wrong, "" for nothing, "stopped"
struct Job { const float *L, *R; long long n; const Kind *kind; std::vector<std::string> paths; std::function<void(int stem, const float *l, const float *r, int n)> out; std::function<bool(double)> go; };
std::vector<std::string> stemsOf(const Kind &k);
std::string run(const Job &j);
bool able();                                                    // is there a graphics chip that can do it
std::string look(const std::string &path, std::vector<std::string> &names);          // what a file of weights splits into, without splitting anything. Returns what is wrong with it
}
