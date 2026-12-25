// Finishing a song: six chains for the Stereo Out, made of the app's own devices, each with one knob for how much of it. And what the report on the mix says about what was measured (engine/balance.h).
// Plain C++, so that the tests can listen to them without the app (tests/finish.cpp)
#pragma once
#include <string>
#include <vector>
#include "../engine/balance.h"
#include "model.h"

namespace ch {
// Bit: one knob of a device of a chain, where it stands with nothing of it and where with all of it. What is counted in Hz, in seconds or as a ratio goes there evenly by ear
struct Finish { struct Bit { const char *key; float from, to; }; struct Link { int type; std::vector<Bit> bits; }; const char *name; std::vector<Link> links; float even[4]; };          // even: by how many dB its last device is turned up or down with a quarter, a half, three quarters and all of it, so that nobody mistakes louder for better. Only Loud gets louder. Measured on five drops (tests/finish.cpp)
inline const std::vector<Finish> &finishes() {
  static const std::vector<Finish> all = {
    // Tidier: no rumble, a little less mud, a little more air, and a slow hand that holds it together
    {"Clean", {{DV_SCALPEL, {{"lowcut", 20, 30}, {"af", 290, 290}, {"aq", .9f, .9f}, {"ag", 0, -2.2f}, {"hf", 9500, 9500}, {"hg", 0, 2.4f}}}, {DV_ANVIL, {{"threshold", -4, -8}, {"ratio", 1, 1.8f}, {"attack", .03f, .03f}, {"release", .22f, .22f}, {"knee", 14, 14}, {"makeup", 0, 0}}}}, {1.05f, 1.5f, 1.95f, 2.5f}},
    // Louder: three bands, each pressed a little, and then the tips of the loudest hits are rounded off, so that the limiter gets more and has hardly more to do
    {"Loud", {{DV_TRIPTYCH, {{"lo", 120, 120}, {"hi", 2800, 2800}, {"t1", -6, -6}, {"t2", -10, -10}, {"t3", -16, -16}, {"r1", 1, 1.8f}, {"r2", 1, 1.8f}, {"r3", 1, 1.8f}, {"g1", 0, 1.8f}, {"g2", 0, 2.6f}, {"g3", 0, 2.4f}, {"attack", .012f, .012f}, {"release", .11f, .11f}}}, {DV_VISE, {{"depth", 0, .12f}, {"time", .8f, .8f}, {"high", 0, -1}, {"out", 0, 0}}}}, {.3f, 1.85f, 3.55f, 5.4f}},
    // Rounder at the top, fuller at the bottom, like tape
    {"Warm", {{DV_HOOF, {{"tube", 0, .26f}, {"mech", 0, 0}, {"weight", 0, .24f}, {"squeeze", 0, .06f}, {"mix", .7f, .7f}, {"out", 0, 0}}}, {DV_SCALPEL, {{"bf", 3100, 3100}, {"bq", .7f, .7f}, {"bg", 0, -1.8f}, {"hf", 8000, 8000}, {"hg", 0, -4.2f}, {"out", 0, 0}}}}, {-.5f, -.8f, -.55f, .1f}},
    // The hits in front: more under them, less mud around them, more edge on them, and what is loud between them held down slowly. Over five drops they stand out by 0.9 dB more with all of it, 0.5 with half
    {"Hard", {{DV_SCALPEL, {{"lf", 75, 75}, {"lg", 0, 1.6f}, {"af", 350, 350}, {"aq", .8f, .8f}, {"ag", 0, -2.2f}, {"bf", 4200, 4200}, {"bq", .8f, .8f}, {"bg", 0, 1.7f}}}, {DV_VISE, {{"depth", 0, .34f}, {"time", 4, 4}, {"up", 0, 0}, {"low", 0, 1}, {"high", -2, 0}, {"out", 0, 0}}}}, {-.5f, -.15f, .15f, .5f}},
    // The sides open up, and the bass stays in the middle
    {"Wide", {{DV_WINGS, {{"width", 1, 1.55f}, {"dimension", 0, .34f}, {"size", .4f, .4f}, {"mono", 120, 150}, {"sway", 0, 0}, {"out", 0, 0}}}, {DV_SCALPEL, {{"hf", 8500, 8500}, {"hg", 0, 1.2f}, {"out", 0, 0}}}}, {-.1f, -.4f, -.7f, -1}},
    // Edges and grain
    {"Rough", {{DV_VISE, {{"depth", 0, .16f}, {"time", .5f, .5f}, {"high", 0, -2}, {"out", 0, 0}}}, {DV_HOOF, {{"tube", 0, .5f}, {"mech", 0, .4f}, {"weight", 0, .15f}, {"squeeze", 0, .2f}, {"mix", 0, .55f}, {"out", 0, 0}}}}, {-1.4f, -1.3f, -1.6f, -1.5f}}};
  return all;
}
inline constexpr const char *FINISHING = "Finish: ";          // what the devices of a chain are called: "Finish: Warm, 50%". That is all the song has to remember
inline std::vector<DevM> finishOf(int k, float amount) {
  std::vector<DevM> v; if (k < 0 || k >= (int)finishes().size()) return v; const Finish &f = finishes()[(size_t)k]; const int pc = clampv((int)std::lround(amount * 100), 0, 100); const float a = (float)pc / 100;
  for (auto &l : f.links) { DevM d = freshDev(l.type); const DevInfo *i = devInfo(l.type); for (auto &b : l.bits) for (int p = 0; i && p < i->np; p++) if (!std::strcmp(i->spec[p].key, b.key)) d.par[(size_t)p] = clampv(i->spec[p].log && b.from > 0 && b.to > 0 ? b.from * std::pow(b.to / b.from, a) : b.from + (b.to - b.from) * a, i->spec[p].lo, i->spec[p].hi); d.on = pc > 0; d.preset = std::string(FINISHING) + f.name + ", " + std::to_string(pc) + "%"; v.push_back(d); }
  if (const DevInfo *i = devInfo(v.back().type)) for (int p = 0; p < i->np; p++) if (!std::strcmp(i->spec[p].key, "out") || !std::strcmp(i->spec[p].key, "makeup")) { const int q = std::min(3, (int)(a * 4)); const float u = a * 4 - (float)q, x = q ? f.even[q - 1] : 0, y = f.even[q]; v.back().par[(size_t)p] = clampv(v.back().par[(size_t)p] + x + (y - x) * u, i->spec[p].lo, i->spec[p].hi); }
  return v;
}
// Which chain a device belongs to, and with how much. -1: to none
inline int finishIn(const DevM &d, float *amount = nullptr) {
  const std::string &s = d.preset, head = FINISHING; if (s.rfind(head, 0)) return -1; const size_t c = s.find(", ", head.size()); if (c == std::string::npos) return -1; const std::string n = s.substr(head.size(), c - head.size()); if (amount) *amount = clampv((float)std::atoi(s.c_str() + c + 2) / 100.f, 0.f, 1.f); for (size_t k = 0; k < finishes().size(); k++) if (n == finishes()[k].name) return (int)k; return -1;
}

// ================================================================ the report on the mix
enum Flaw { WD_DEEP, WD_WIDE, WD_HARSH, WD_VOICE, WD_LOUD, WD_PEAK, NWORD };
struct Weighed { Balance::Sum s; double lufs = -70, top = -120, range = 0, sec = 0; };          // a whole song, listened to
// state: 0 nothing is wrong with it, 1 it is worth a look, 2 it is wrong. is: what was measured, most: what would still be all right, fix: what its button does about it, 0: nothing
struct Finding { int what = 0, state = 0; double is = 0, most = 0, fix = 0; };
inline constexpr double LOWEST = 40;          // further up it cuts nothing away at the bottom
inline constexpr double DULLEST = 9;          // and more than this it doesn't take out around 3 kHz
inline constexpr const char *REPORT = "From the Report";          // the equalizer the report works with is called this, and it always uses the same one
// What the low end would be against the bass above it if everything under hz were cut away, and not under the hz it is cut at now
inline double deepAt(const Balance::Sum &s, double hz, double now) {
  auto cut = [](double f, double c) { return c > 21 ? 1 / (1 + std::pow(c / f, 8)) : 1.; }; double d[2] = {0}, l[2] = {0}; for (int i = 0; i < 9; i++) { const double f = Balance::centre(i), e = std::pow(10, s.at(i) / 10), k = i < 3 ? 1 : i == 3 ? .27 : 0, z = i == 8 ? .3 : 1, w = cut(f, hz) / cut(f, now); d[0] += e * k; l[0] += e * (1 - k) * z; d[1] += e * k * w; l[1] += e * (1 - k) * z * w; }
  return s.deep + 10 * std::log10((d[1] + 1e-9) / (l[1] + 1e-9)) - 10 * std::log10((d[0] + 1e-9) / (l[0] + 1e-9));
}
// a: the mix. ref: the song it is held against, if there is one. low: where the low end is cut off now. mono: below what everything is in the middle now. ceiling: what the limiter lets through now. cut: how much is taken out around 3 kHz already
inline std::vector<Finding> report(const Weighed &a, const Weighed *ref, double low = 20, double mono = 130, double ceiling = -.6, double cut = 0) {
  std::vector<Finding> v; if (!a.s.any) return v; const bool r = ref && ref->s.any; auto put = [&](int what, double is, double most, double wrong, double fix) { const double over = is - most; Finding l{what, over > wrong ? 2 : over > 0 ? 1 : 0, is, most, 0}; if (l.state) l.fix = fix; v.push_back(l); };
  { const double most = r ? clampv(ref->s.deep + 3, -12., -5.) : -8; double hz = std::max(26., low > 21 ? low + 2 : 0); while (hz < LOWEST && deepAt(a.s, hz, low) > most - 1) hz += 2; put(WD_DEEP, a.s.deep, most, 4, low >= LOWEST ? 0 : std::min(hz, LOWEST)); }          // what is still there when everything under 40 Hz is cut away is the bass itself: nothing is done about that
  put(WD_WIDE, a.s.wide, r ? clampv(ref->s.wide + 4, -20., -12.) : -15, 6, mono < 130 ? 130 : mono >= 300 ? 0 : std::min(300., mono + 50));
  { const double most = r ? clampv(ref->s.harsh + 2, 2., 5.) : 3.5; put(WD_HARSH, a.s.harsh, most, 2.5, std::min(0., std::max(cut - DULLEST, -clampv(std::ceil((a.s.harsh - most + .5) * 2.5) / 2, 1., 5.)))); }
  if (a.s.sung) { put(WD_VOICE, -a.s.voice, 4, 5, clampv(std::round((-a.s.voice - 2) * 2) / 2, 1., 6.)); v.back().is = a.s.voice; v.back().most = -4; }
  if (ref) { const double d = a.lufs - ref->lufs; put(WD_LOUD, std::fabs(d), 1, 2, -std::round(d * 10) / 10); v.back().is = d; } else v.push_back({WD_LOUD, 0, a.lufs, 0, 0});
  put(WD_PEAK, a.top, -1, 1, std::floor((-1.1 - std::max(.4, a.top - ceiling)) * 10 + 1e-6) / 10); return v;          // between its samples the sound goes over the ceiling by as much as it does now, or by a little, if it hasn't come near it yet
}
}  // namespace ch
