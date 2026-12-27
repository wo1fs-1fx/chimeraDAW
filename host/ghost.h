// The song that was here before, on an engine of its own, for as long as it takes to get out of it. engine/desk.h says how the two meet; ghost.mm how they come together and part again.
#pragma once
#include <functional>
#include <mutex>
#include <thread>
#include "bounce.h"

namespace ch {
struct Ghost {
  static constexpr double AHEAD = .4; std::unique_ptr<Engine> e; Project p; Guest ring; int settle = 60; std::atomic<bool> stop{false}, ready{false}, astray{false}; std::vector<Trash> junk; std::thread th;          // AHEAD: how many seconds it works ahead of what is heard. ready: it is that far. astray: somebody jumped, so it has to look again where the song is
  std::atomic<int64_t> began{0}; std::atomic<double> from{0}; bool goesOn = true; Path path;                  // where on its line the song was, and on which frame, when it last looked. goesOn: it goes from section to section. If not, it stays in the one it is in. path: how far its way through the sections had come there
  void start(Engine &M) { th = std::thread([this, &M] { work(M); }); } void work(Engine &M);
  ~Ghost() { stop = true; if (th.joinable()) th.join(); Bounce::sweep(junk); }          // on the main thread: plug-ins want to be let go where they were made
};
// Where the new song goes on: which of its sections, and how many beats in. lands: that is where it is when the blend is over, not when it begins
struct Place { int sec = -1; double off = 0; bool lands = false; };
// What is to come in as soon as the other engine has taken over, and how. go: a place for every bar of the old song's line; if that line is longer, the last one holds for the rest. Twice, because whoever asks can't know which song will be the
// old one: the one that is open when they ask, or the one a blend that is going on comes from. of: which of the two it became
struct Next {
  Project n; std::string why, kept, was; bool join = false, over = false /* it takes the place of one that nobody has heard */, full = false, anew = false, blend = false, clash = false; int kind = BL_SLOW, of = 0; double bars = 8, grid = 1; std::vector<Place> go[2]; bool disc = false, hand = false, spin = false; int back = 0, parts = -1, line = -1; /* line: it was asked for by hand and lands on that line (engine/song.h: Quant) */          // disc: it is a record out of the crate (crate.mm), a song of its own. hand: nobody but the crossfader says how far it is in. back: it isn't new at all. 1: Undo, 2: Redo, and it is the one that is playing over there. 3: and it is open again already, it only has to be put in its place
  std::function<bool(const Project &, Project &, bool &)> again; uint64_t at = 0;          // again: the same once more, out of the song as it is by then. at: how many changes there had been in that song when it was asked for
};
enum GhostStage { GS_NONE, GS_GETTING, GS_TAKING, GS_HOLDING, GS_LANDING, GS_BLEND, GS_LEAVING, GS_ENDING };          // getting ready; taking over; what was coming in makes room; the new song settles in, unheard; they play together; out, quickly; all over, as soon as the audio thread has let go of it
// The numbers of a blend. at, place: on that frame the old song was there on its line. line: the tempo of the old one. rel: how many of its beats one of the new one lasts. uf, um, ue: where it begins, where the low end changes hands and where it is over, in beats of the old one, counted on past the end of the song. us: where the new one starts to play, if that is later than uf
// mine: the tempo of the new one. until: from that frame on it goes by its own. pace: and at what pace of its own that is, then. q: where on its line it starts. keep: it takes over the tempo that is going, and gets to its own afterwards
struct Blending { int64_t at = 0; double place = 0; Glide line, mine; double rel = 1, uf = 0, um = 0, ue = 0, us = 0, pace = 1, q = 0; Way plan; int64_t levelled = 0, until = NEVER; double v0 = 174; bool set = false, keep = false; int64_t turn = 0, since = 0; double done = 0; Path path, to;          /* turn: when the parts last changed places, in a blend in which nobody leaves. since, done: from which frame on the line is still known, and how many beats there had been by then. path: how far the way of the old one through its sections had come at `at`. to: and that of the new one where it starts, if it has been playing before */
  double beats(int64_t f, double sr) const { return done + line.over(since, (double)(f - since)) / 60 / sr; }                 // how far the old one is at a frame
  int64_t frameOf(double u, double sr) const { const int64_t far = (int64_t)(600 * sr); int64_t lo = at - (int64_t)(4 * sr), hi = since + far; for (int i = 0; i < 99 && beats(hi, sr) < u; i++) hi += far; while (hi - lo > 1) { const int64_t c = lo + (hi - lo) / 2; (beats(c, sr) < u - 1e-9 ? lo : hi) = c; } return hi; }          // and when it is there
  int64_t begins() const { return std::max(plan.from, plan.start); }                 // when the new one starts to play
  double mineAt(int64_t f, double sr) const { return q + (plan.kind > BL_DOUBLE ? mine.over(begins(), (double)(f - begins())) / 60 / sr : (beats(f, sr) - std::max(uf, us)) / rel); }                 // and how far it is on frame f, counted on past its end
  // From frame g on the tempo goes to v, within so many beats. old: what lies before that both engines have behind them. It is only counted from now on, so the line never fills up, however long somebody turns the tempo
  void bend(int64_t g, double v, double within, int64_t old, double sr) {
    const double v0 = line.at((double)g); if (std::fabs(v - v0) <= 1e-9) return; int k = 0; while (k + 1 < line.n && line.f[k + 1] <= old) k++; if (k) { done = beats(line.f[k], sr); since = line.f[k]; }
    Glide l; for (int i = k; i < line.n; i++) if (line.f[i] < g) l.add(line.f[i], line.v[i]); l.add(g, v0); l.add(g + (int64_t)std::llround(within * 60 * sr / ((v0 + v) / 2)), v); line = l; }
};
}  // namespace ch
