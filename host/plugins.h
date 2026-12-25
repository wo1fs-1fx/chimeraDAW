// Audio Units as heads: Serum, Serum 2 and any other instrument on this Mac, played by the same clock as everything else.
//
// The plug-in is told the beat, the tempo and the bar on every buffer, so its own LFOs, arps and delays lock to the song,
// and it gets its notes on the exact frame. A preset is loaded into a second copy of the plug-in while the first keeps
// playing; they change places on the next bar line, so browsing sounds never makes a hole in the music.
#pragma once
#import <AppKit/AppKit.h>
#import <AudioToolbox/AudioToolbox.h>
#include <deque>
#include <functional>
#include "model.h"

namespace ch {

constexpr uint32_t fourcc(const char (&s)[5]) { return (uint32_t)(uint8_t)s[0] << 24 | (uint32_t)(uint8_t)s[1] << 16 | (uint32_t)(uint8_t)s[2] << 8 | (uint8_t)s[3]; }
constexpr int MAXAU = MAXPAR - P_OWN - 2;
constexpr uint32_t XFER = fourcc("XFER"), SERUM1 = fourcc("XfsX"), SERUM2 = fourcc("Xf2X");

struct AuParam { uint32_t id = 0; float lo = 0, hi = 1, def = 0; std::string name; };
struct AuInst {                              // one live copy of a plug-in
  AudioUnit au = nullptr; AuParam par[MAXAU]; float start[MAXAU] = {0}, sent[MAXAU] = {0}; std::atomic<int> n{0}; double latency = 0; std::atomic<int> lag{0}; std::atomic<bool> stirred{false}; bool effect = false; AUParameterListenerRef listener = nullptr; std::vector<uint32_t> heard; std::map<uint32_t, float> known;   // known: where each knob stood when it was last heard
  std::string presetName;
  // audio thread only
  struct Off { double beat; int key; bool live; } off[96]; int noff = 0; double sample = 0, beat = 0, bps = 2.9, down = 0; bool playing = true; const float *inL = nullptr, *inR = nullptr;
  ~AuInst(); int readLag(double sr);          // lag: how many frames later than it was given the sound it hands it back. stirred: it says that has changed
};

enum { U_OCT = P_OWN, U_HOLD, U_PAR };       // after these come the plug-in's own knobs
inline const Spec SP_PLUGIN[] = {CH_COMMON(-9, .02f, .05f, .5f, 20), {"octave", "Octave", 'i', 2, 0, 7, "", false, nullptr, -1, 0, -1, 0, "Where it plays"}, {"hold", "Note Length", 'f', 1, .1f, 2, "x", false, nullptr, -1, 0, -1, 0, "Shorter or longer notes"}};
struct PluginHead : Head {
  std::vector<Spec> specs; std::deque<std::string> text; std::atomic<AuInst *> next{nullptr}, used{nullptr}, shown{nullptr}; AuInst *now = nullptr, *tail = nullptr; int tailLeft = 0; std::vector<float> tL = std::vector<float>(MAXF), tR = std::vector<float>(MAXF);
  PluginHead(AuInst *inst, float rate, int octave);
  ~PluginHead() override;
  void describe(const AuInst &a, int octave);
  Spec face(const AuParam &p); void rename(const AuInst &a);
  void run(const Timeline &t) override; int slow() const override { return now ? now->lag.load(std::memory_order_relaxed) : 0; }
  void adopt(int i, float v) override { set(i, v); if (i >= 0 && i < np) { nrm[i] = normOf(spec[i], v); val[i] = v; if (now && i >= U_PAR && i - U_PAR < now->n) now->sent[i - U_PAR] = v; } }
  void grow(int n) override { if (n <= MAXPAR && n > np) { for (int i = np; i < n; i++) { float v = now->start[i - U_PAR]; base[i] = want[i] = nrm[i] = val[i] = v; now->sent[i - U_PAR] = v; } np = n; now->n = n - U_PAR; } }
 private:
  struct M { int frame, order; uint8_t st, key, vel; } midi[512]; int nm = 0;
  void push(int frame, int order, int st, int key, int vel) { if (nm < 512) midi[nm++] = {frame, order, (uint8_t)st, (uint8_t)key, (uint8_t)vel}; }
  void play(AuInst &a, const Timeline &t, double from, double to, float *l, float *r, bool notes);
};
struct AuInsert : Insert {                   // an Audio Unit effect on a head (SerumFX, OTT, ShaperBox ...)
  AuInst *a; PluginInfo info; std::vector<float> oL = std::vector<float>(MAXF), oR = std::vector<float>(MAXF); explicit AuInsert(AuInst *x) : a(x) {} ~AuInsert() override { delete a; }
  void process(float *L, float *R, int n, const Timeline &t) override;
};

struct PluginHost {
  struct Entry { std::string name, maker; uint32_t type, sub, man; bool effect; };
  std::vector<Entry> entries; double sr = 48000; std::vector<std::string> only;          // only: for tests. If there is anything in it, no other plug-in than Apple's own with these names is ever opened or even listed
  bool allowed(uint32_t man, const std::string &name) const;
  std::function<void(AuInst *, uint32_t id, float value)> touched;                                   // a knob moved in the plug-in's own window
  void scan();
  AuInst *make(const PluginInfo &i, std::string &err);                                                // loads the plug-in and its sound (main thread)
  static std::string state(AuInst *a);                                                                // everything the plug-in knows, for the save file
  static bool restore(AuInst *a, const std::string &state);
  static bool loadPreset(AuInst *a, const std::string &path, std::string &name, std::string &err);    // .fxp, .SerumPreset, .aupreset
  static void hear(AuInst *a, bool all);                                                              // listen to the knobs on the face, or to every one it has
  static bool knob(AudioUnit au, uint32_t id, AuParam &p, float &at);                                 // what a plug-in says about one of its knobs
  static std::vector<uint32_t> favourites(AudioUnit au, uint32_t sub, const std::vector<uint32_t> &want);
  struct Preset { std::string name, cat, path; };
  const std::vector<Preset> &presets(const PluginInfo &i);
  static NSView *editor(AuInst *a);
 private:
  std::map<uint32_t, std::vector<Preset>> cache;
};

}  // namespace ch
