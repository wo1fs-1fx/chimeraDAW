// Heads: the instruments. (In Chimera a shared tool is a Head; here every instrument on the board is one.)
// A head gets its notes already placed on exact frames, and its settings already moved by the macros and the cables.
#pragma once
#include "clips.h"
#include "feed.h"
#include "gear.h"
#include "nodes.h"
#include "wait.h"
#include "ice.h"
#include "lays.h"

namespace ch {

// ---------------------------------------------------------------- parameters (spec.h says what one is)
enum { P_LEVEL, P_PAN, P_ECHO, P_SPACE, P_DUCK, P_LOWCUT, P_OWN };
constexpr int P_BUS = 60;                     // what a head sends to A and to B is turned like a knob, but is none of its knobs: a lane for it has this number, or the next
#define CH_COMMON(lev, echo, space, duck, lowcut) \
  {"level", "Level", 'f', lev, -60, 6, "dB", false, nullptr, -1, 0, -1, 0, "How loud this track is"}, \
  {"pan", "Pan", 'f', 0, -1, 1, "pan", false, nullptr, -1, 0, -1, 0, "Left or right"}, \
  {"echo", "To Echo", 'f', echo, 0, 1, "%", false, nullptr, M_SPACE, .22f, -1, 0, "How much goes to the Echo"}, \
  {"space", "To Space", 'f', space, 0, 1, "%", false, nullptr, M_SPACE, .28f, -1, 0, "How much goes to the Space reverb"}, \
  {"duck", "Duck", 'f', duck, 0, 1, "%", false, nullptr, -1, 0, -1, 0, "How far it dips under each kick, or under a track it listens to"}, \
  {"lowcut", "Low Cut", 'f', lowcut, 20, 2000, "Hz", true, nullptr, -1, 0, -1, 0, "Makes room underneath for the bass and the kick"}

// the same six for audio you placed yourself: no macro moves them, so a clip sounds the way the file does until you say otherwise
#define CH_PLAIN(lev, echo, space, duck, lowcut) \
  {"level", "Level", 'f', lev, -60, 6, "dB", false, nullptr, -1, 0, -1, 0, "How loud this track is"}, \
  {"pan", "Pan", 'f', 0, -1, 1, "pan", false, nullptr, -1, 0, -1, 0, "Left or right"}, \
  {"echo", "To Echo", 'f', echo, 0, 1, "%", false, nullptr, -1, 0, -1, 0, "How much goes to the Echo"}, \
  {"space", "To Space", 'f', space, 0, 1, "%", false, nullptr, -1, 0, -1, 0, "How much goes to the Space reverb"}, \
  {"duck", "Duck", 'f', duck, 0, 1, "%", false, nullptr, -1, 0, -1, 0, "How far it dips under each kick, or under a track it listens to"}, \
  {"lowcut", "Low Cut", 'f', lowcut, 20, 2000, "Hz", true, nullptr, -1, 0, -1, 0, "Makes room underneath for the bass and the kick"}

enum HeadType { T_NONE, T_HAMMER, T_SERPENT, T_CLAW, T_HOLLOW, T_BREATH, T_OMEN, T_LOOP, T_PLUGIN, T_NERVE, T_TRACK, T_MAW, T_BEHEMOTH, T_BASILISK, T_HARPY, T_GROUP, T_LEVIATHAN, T_ECHO = 20, T_SPACE, T_GLITCH, T_OUT, T_A, T_B };

// ---------------------------------------------------------------- what the clock hands every head for one buffer
struct Timeline {
  int frames = 0, chunks = 0; double sr = 48000; double b[MAXCH + 1], org[MAXCH], trip[MAXCH], pos[MAXCH]; double bps = 2.9; double secStart = 0, secEnd = 0;   // org: where the current section began; trip: where the song began, for what travels along with it
  float mac[MAXCH][MACROS]; float src[MAXCH][SOURCES]; float duck[MAXF]; int scale = 1, root = 5; float swing = .5f;
  bool stepEdge[MAXCH];                      // a sixteenth starts in this chunk: choices (rates, shapes, modes) land here
  uint32_t lap = 0; bool still = false;      // how often the song has come round, and whether it stands still
  Fresh fresh;                               // how much the bars of the audio tracks are played with
  Line line[MAXCH * 2]; int lines = 0;       // where in the song this buffer is, cut wherever the song jumps
  double beatAt(int frame) const { int c = std::min(frame / CHUNK, chunks - 1); int f0 = c * CHUNK, n = std::min(CHUNK, frames - f0); return b[c] + (b[c + 1] - b[c]) * (double)(frame - f0) / n; }
};
constexpr uint8_t LANE_OFF = 255, LANE_KEYUP = 254;

// An effect that sits on a head, after its sound and before its level (hosted plug-in effects)
struct Insert { virtual ~Insert() {} virtual void process(float *L, float *R, int n, const Timeline &t) = 0;
  // lag: how many frames later it hands the sound back, set by the host before it comes and by C_SLOW. behind: how much of that has come together before it on its track, so that it is told where the song is for the sound it gets. in: it belongs to the chain, and everybody waits for it. Until the desk has what it needs for that, it only warms up. on: switched on.
  // mix: how far it is in. left: it is on its way out, and place: before which of the others it was. apart: two are changing places, and for that neither is heard for a moment. dry: the sound without it, as late as it is with it, so that switching it off moves nothing. rest: for how many frames it is still asked, though nobody hears it, until its echoes have died away
  int lag = 0, behind = 0, hold = 0, rest = 0, place = 0; bool on = true, in = true, left = false, apart = false; float mix = 1; Wait dry; std::vector<float> wL = std::vector<float>(MAXF), wR = std::vector<float>(MAXF);
  void late(int n) { lag = n; if (n) dry.room(n + 2 * MAXF); } void run(float *L, float *R, int n, const Timeline &t, int64_t f, float sr);
};
constexpr int MAXINS = 4;          // so many of them on one head

// ---------------------------------------------------------------- the base
// Whom a track dips under: -1 the kick, or another track by its slot, 64 more if it is at each of its hits instead of for as long as it sounds
struct Heed {
  int of = -1, to = -1, left = 0; float g = 1, e = 0, top = .012f, tau = 99, w = 0, d = 0, f = 0, pk = 0; bool due = false;          // of: whom now, to: whom from here on. g: how far that is heard while it changes over. e, left: how loud it is, and how long that stays; f: how loud it is this moment; top: how loud it has been lately. tau, w, pk, d: beats since its last hit, how hard that was, how loud it got, and the dip. due: a note has begun that isn't heard yet
  static int slot(int k) { return k < 0 ? -1 : k & 63; } static int code(int slot, bool hits) { return slot < 0 ? -1 : slot | (hits ? 64 : 0); } void now(int k) { *this = Heed(); of = to = k; }
};
struct Head {
  int type = 0, slot = 0, np = 0; const Spec *spec = nullptr; float sr = 48000;
  float base[MAXPAR] = {0}, want[MAXPAR] = {0}, nrm[MAXPAR] = {0}, val[MAXPAR] = {0};
  Cable cable[MAXCABLE]; bool mute = false, solo = false; std::atomic<int> dying{0};
  std::array<Letter, LETTERS> letters{};
  int cur = -1, pend = -1; double switchBeat = -1e30, origin = 0, pendOrigin = 0, since = 0; bool handSet = false; uint32_t seed = 0;
  int later = -2; double laterAt = 0; int shut = -1; double shutAt = 0; uint32_t shutBy = 0; std::atomic<uint32_t> shutDone{0};          // later: a pattern that waits while its section goes round once more, and until when (-2: none). shut: from the beat shutAt on it is muted (1) or not (0), -1: nobody asked. shutBy: the number of whoever asked last, shutDone: of whoever has got it
  bool quiet(double b) const { return shut >= 0 && shutAt < b + 1e-6 ? shut == 1 : mute; }          // is it muted on that beat
  Ev ev[256]; int nev = 0;
  float gate = 0;                            // fades the head in when it joins and out when it leaves
  std::vector<float> L = std::vector<float>(MAXF), R = std::vector<float>(MAXF), A = std::vector<float>(MAXF);   // A: extra reverb send
  Tap tap; float lastPan[2] = {0, 0}, lastSend[2] = {0, 0}, lcF = 20, lcIn = -1; Biquad lcL, lcR; std::atomic<float> peak{0}, lit[LANES], force[LANES]; std::atomic<uint32_t> hits{0}, struck[LANES]; std::atomic<int> lastNote{-1}; std::atomic<double> into{0}; bool chase = false;     // into: beats since its pattern began. chase: take up the notes that should be sounding by now
  std::atomic<float> cost{0};
  Rack rack; Align even;                      // the devices on it, after its sound and before a plug-in effect; and what makes it as late as the others
  uint64_t curve = rowOf("0248bdfffec96421"); // sixteen points of a wobble you draw, from 0 to 15
  Insert *ins[MAXINS] = {nullptr}, *gone[MAXINS * 2] = {nullptr}; int order = -1; std::unique_ptr<NodeFx> nfx = std::make_unique<NodeFx>();       // ins: the plug-in effects on it, in order. gone: those that were on it. One that was late leaves its wait behind for as long as the music plays, or the song would stumble when it goes. order: they are changing places, and who comes where (engine.h, PG_ORDER). nfx: what the nodes on the board do to it
  float aux[8] = {0};                        // a few live numbers for the head's picture (filter cutoff, countdown ...)

  float com[MAXCH][P_OWN] = {};              // the six every head has, in every chunk of this buffer
  Play play;                                 // what is done with its notes before it hears them
  bool tunes() const { return type == T_SERPENT || type == T_CLAW || type == T_HOLLOW || type == T_BREATH || type == T_PLUGIN || type == T_BEHEMOTH || type == T_BASILISK || type == T_HARPY || type == T_LEVIATHAN; }          // it plays notes, so chords and arpeggios mean something to it
  bool alone() const { return type == T_SERPENT || type == T_BREATH || type == T_BEHEMOTH || type == T_BASILISK || (type == T_LEVIATHAN && single()); }          // and it has one voice
  Play way() const { Play p = play; if (!p.arp && alone()) p.chord = p.strum = 0; return p; }          // how its notes are played: of a chord struck at one go an instrument with one voice would be left with the highest note, so it keeps the one you wrote. One after the other it plays them all
  RideSet *ride = nullptr; Rider rider; bool leap = true, leapt = false;       // the lanes that turn its knobs and those of its devices. leap: the song starts, or this is new, so whatever has a lane is where the lane says at once, and the first hit isn't heard through a fader that is still on its way. leapt: that is so in this buffer
  float bus[2] = {0, 0}, lastBus[2] = {0, 0}; int out = -1, to = -1; float loud = 0; uint64_t took = 0; std::vector<float> K = std::vector<float>(2 * MAXF);          // how much goes to A and to B. out: the group it plays into, -1 the mix; to: where it is about to go. K: its bare sound, if a device on another track listens to it
  float room = 1;                            // how much of what its pads send into the space on their own gets there: less when the group it plays into is turned down
  Heed heed; float keyG = 1;                 // what it dips under (engine.h, dips), and how much of this one's bare sound the others hear: nothing while it is muted
  float busAt[MAXCH][2] = {}, busNow[2] = {0, 0}; bool rode = false;          // and in every chunk of this buffer, if a lane turns it (rode)
  // Frozen, or switched off (rest.h). ice: what it plays from instead, melt: what it played from until just now. dark: switched off. cold: any of this is going on, or has just ended. own: how much of the track itself is heard. warm: for how many frames it plays along unheard before that. hushed: it has let go of its notes, doze: for how much longer it may take to fall quiet, and lull: for how long nothing has come from it. asleep: nothing on it is asked for anything
  Ice *ice = nullptr, *melt = nullptr; bool dark = false, cold = false, hushed = false; std::atomic<bool> asleep{false}; float own = 1, own0 = 1; int warm = 0, doze = 0, lull = 0; std::vector<float> oL = std::vector<float>(MAXF), oR = std::vector<float>(MAXF); Spy *spy = nullptr; float wants() const { return dark || ice || warm > 0 ? 0.f : 1.f; } float icy(const Ice *x) const { return dark ? 0.f : x == ice || (!ice && warm > 0) ? 1.f : 0.f; }
  LayPlayer laid; const Letter &pattern() const { if (cur < LETTERS) return letters[cur & 7]; return laid.more && (size_t)(cur - LETTERS) < laid.more->l.size() ? laid.more->l[(size_t)(cur - LETTERS)] : NO_NOTES; }          // its regions, if it has any of its own, and the pattern that is playing
  Letter *letter(int k) { return k >= 0 && k < LETTERS ? &letters[(size_t)k] : k >= LETTERS && laid.more && (size_t)(k - LETTERS) < laid.more->l.size() ? &laid.more->l[(size_t)(k - LETTERS)] : nullptr; }
  // The next thing that changes in its regions goes where a letter of the sections goes when it changes. What comes back is the beat of the one after that. A region that runs on over the start of a section, or whose end was moved, goes on as if nothing had happened
  double deal(double to) { if (!laid.set || laid.k >= laid.n) return to; const LayPlayer::Edge &e = laid.q[laid.k++]; pend = e.on ? e.lay.letter : -1; switchBeat = e.beat; handSet = false; const bool goes = cur == pend && std::fabs(e.org - origin) < LayPlayer::HAIR && (!e.on || (laid.now.vel == e.lay.vel && laid.now.up == e.lay.up)); pendOrigin = goes ? origin : e.org; if (!goes) chase = true; laid.then = e.lay; if (laid.k < laid.n) return std::min(to, laid.q[laid.k].beat); laid.n = laid.k = 0; return to; }
  Head() { for (auto &l : lit) l = 0; for (auto &f : force) f = 0; for (auto &s : struck) s = 0; }
  virtual ~Head() { for (Insert *x : ins) delete x; for (Insert *x : gone) delete x; delete ride; delete ice; delete melt; }
  virtual int slow() const { return 0; } bool mum = false;                                             // slow: how many frames late it sings, by itself (a plug-in that takes its time). mum: it is new, and says nothing until what is on it is in
  bool wears() const { for (const Insert *x : ins) if (x) return true; for (const Insert *x : gone) if (x) return true; return false; } int slows(bool all = false) const { int s = 0; for (const Insert *x : ins) if (x && (all || x->in)) s += x->lag; for (const Insert *x : gone) if (x && x->in) s += x->lag; return s; }          // whether there is a plug-in effect on it, and how late those make it
  virtual void setup(int t, const Spec *s, int n, float rate) { type = t; spec = s; np = n; sr = rate; nfx->room(rate); for (int i = 0; i < np; i++) { base[i] = want[i] = s[i].def; nrm[i] = normOf(s[i], s[i].def); val[i] = s[i].def; } init(); }
  virtual void init() {}
  virtual void note(const Ev &e, const Timeline &t) {}
  virtual void render(float *l, float *r, float *a, int n, const Timeline &t, int c) {}
  virtual void silence() {}                  // let go of every note, except the ones you are holding yourself
  virtual void halt() { silence(); }         // Stop was pressed
  virtual void release(int midi) {}          // let go of one key (live playing)
  virtual void kill(int midi) { release(midi); }                             // stop it, whatever it is in the middle of
  virtual Thing *take(Thing *n, double p, double bpf, double moved) { return n; }                       // new clips or pads, p beats into the song. Hands back what it can't use
  virtual Thing *wear(Thing *n) { return n; } virtual bool single() const { return false; } virtual void turned(int) {}          // wear: a deep sound, or a kit of calculated drums. Hands back what nobody reads any more. single: it is switched to one voice. turned: a hand has moved this knob
  virtual Thing *retired() { return nullptr; }                                                          // clips or pads nothing is reading any more
  virtual int group(int lane) const { return 0; }                                                       // pads that cut each other off share one
  virtual uint8_t twice() const { return 0; } virtual uint8_t plain() const { return 0; }              // lanes that may double up when the song gets denser; lanes that play exactly what you wrote
  virtual double lasts(const Ev &e) const { return e.gate; }                                            // how long a note goes on, in beats, so that a jump into its middle still plays the rest
  int key(const Ev &e, const Timeline &t, int octave) const { return e.midi >= 0 ? e.midi : clampv(t.root + 12 * (octave + 1) + degToSemis(t.scale, e.deg) + beside(e.flags) + e.up, 0, 127); }

  virtual void like(const Head &) {}         // stand exactly where another head of the same kind stands: every oscillator, every envelope, every voice. All that its notes, clips and knobs don't say (engine.h: Look)
  void same(const Head &o, void *a, const void *b) { std::memcpy(a, (const char *)&o + ((char *)a - (char *)this), (size_t)((const char *)b - (char *)a)); }          // its members from a up to b. Plain numbers only
  virtual void adopt(int i, float v) { set(i, v); }                          // the plug-in's own window moved this knob
  virtual void grow(int n) {}                                                // a plug-in knob was added to the face
  void set(int i, float v) { if (i < 0 || i >= np) return; v = clampv(v, spec[i].lo, spec[i].hi); want[i] = v; if (spec[i].kind == 'f') base[i] = v; }
  void settle(const Timeline &t, int c) { settle(t, c, np); }
  void settle(const Timeline &t, int c, int np) {          // where every knob is for this chunk, or (np) only the first of them
    float k = 1 - std::exp(-CHUNK / (0.010f * sr));
    rider.look(ride, 0, np, t.pos[c]);
    if (!c) { rode = false; leapt = leap; leap = false; } if (ride) for (const RideLane &l : ride->lane) if (!l.dev && l.par >= P_BUS && l.par < P_BUS + 2) { if (!rode) { rode = true; for (int k = 0; k < t.chunks; k++) for (int b = 0; b < 2; b++) busAt[k][b] = bus[b]; } const int b = l.par - P_BUS; busNow[b] = busAt[c][b] = rider.hand >> l.par & 1 ? bus[b] : clampv(ride->at(l, t.pos[c]), 0.f, 1.f); }
    for (int i = 0; i < np; i++) {
      const Spec &s = spec[i]; rider.base(i, s, want[i], base[i], t.stepEdge[c]);
      float n = normOf(s, base[i]);
      if (s.m1 >= 0) n += s.a1 * (t.mac[c][s.m1] - 0.5f) * 2.f;
      if (s.m2 >= 0) n += s.a2 * (t.mac[c][s.m2] - 0.5f) * 2.f;
      tgt[i] = n;
    }
    // Cables: a source swings its knob around where the knob stands, so depth 1 sweeps half the travel each way and a
    // negative depth turns the source upside down (the patch-bay rule from Sentinel's workspace, MIT, see licenses/).
    for (const Cable &w : cable) if (w.src >= 0 && !w.dev && w.par < np) tgt[w.par] += w.depth * (2.f * t.src[c][w.src] - 1.f) * 0.5f;
    for (int i = 0; i < np; i++) {
      const Spec &s = spec[i]; float n = clampv(tgt[i], 0.f, 1.f);
      nrm[i] = s.kind == 'f' && !(leapt && !c && rider.on >> i & 1) ? nrm[i] + (n - nrm[i]) * k : n; val[i] = denormOf(s, nrm[i]);
    }
    for (int i = 0; i < P_OWN && i < np; i++) com[c][i] = val[i];
  }
  virtual void run(const Timeline &t) {
    int e = 0; std::fill(L.begin(), L.begin() + t.frames, 0.f); std::fill(R.begin(), R.begin() + t.frames, 0.f); std::fill(A.begin(), A.begin() + t.frames, 0.f);
    for (int c = 0; c < t.chunks; c++) {
      int f = c * CHUNK, end = std::min(f + CHUNK, t.frames); settle(t, c);
      while (f < end) {
        while (e < nev && ev[e].frame <= f) { take(ev[e], t); e++; }
        int to = e < nev && ev[e].frame < end ? ev[e].frame : end;
        render(&L[f], &R[f], &A[f], to - f, t, c); f = to;
      }
    }
  }
  void take(const Ev &e, const Timeline &t) { if (e.lane == LANE_OFF) { offAt = e.beat; if (e.flags & 1) halt(); else silence(); } else if (e.lane == LANE_KEYUP) { if (e.flags & 128) kill(e.midi); else release(e.midi); } else { light(e); note(e, t); } }
  // What a window shows belongs to the moment it is heard. While something in the song is late (engine/late.h) a stroke waits here until it is its turn: veil is the frame this buffer begins with, -1 if nobody has to wait. early: how many frames this strip is ahead of the whole mix
  struct Flash { int64_t at = 0; int lane = 0; float v = 0; } flash[128]; uint8_t fa = 0, fb = 0; int64_t veil = -1; std::atomic<int> early{0};
  float metered(int by, int n) const { float m = 0; const uint64_t w = tap.w.load(std::memory_order_relaxed) - (uint64_t)std::min<int>(by, Tap::N - 2 * MAXF); for (int i = 1; i <= n; i++) { const float *d = &tap.d[((w - (uint64_t)i) & (Tap::N - 1)) * 2]; m = std::max(m, std::max(std::fabs(d[0]), std::fabs(d[1]))); } return m; }          // how loud it was in the n frames that are heard now
  void show(int64_t till) { while (fa != fb && flash[fa & 127].at < till) { const Flash &q = flash[fa++ & 127]; lit[q.lane & 7].store(q.v, std::memory_order_relaxed); if (q.lane < 8) hits.fetch_add(1, std::memory_order_relaxed); } }
  void glow(int l, float v, int f) { struck[l].fetch_add(1, std::memory_order_relaxed); if (veil >= 0 && (uint8_t)(fb - fa) < 127) { flash[fb++ & 127] = {veil + f, l | 8, v}; return; } lit[l].store(std::max(lit[l].load(std::memory_order_relaxed), v), std::memory_order_relaxed); }          // the same for a drum that was heard in an audio track
  void light(const Ev &e) { if (veil >= 0 && (uint8_t)(fb - fa) < 127) { flash[fb++ & 127] = {veil + std::max(0, e.frame), e.lane & 7, e.vel}; force[e.lane & 7].store(e.vel, std::memory_order_relaxed); struck[e.lane & 7].fetch_add(1, std::memory_order_relaxed); return; } lit[e.lane & 7].store(e.vel, std::memory_order_relaxed); force[e.lane & 7].store(e.vel, std::memory_order_relaxed); struck[e.lane & 7].fetch_add(1, std::memory_order_relaxed);        // which pad was struck, how hard and how often, for whoever is listening
    hits.fetch_add(1, std::memory_order_relaxed); }

 protected:
  float tgt[MAXPAR] = {0}; double offAt = 0;            // offAt: the beat at which everything was let go
};

// ---------------------------------------------------------------- small parts
struct Dec { float v = 0, k = 0; void hit(float a, float tau, float sr) { v = a; k = std::exp(-1.f / std::max(tau * sr, 1.f)); } inline float tick() { float y = v; v *= k; return y; } };
inline float blep(float t, float dt) { if (t < dt) { t /= dt; return t + t - t * t - 1.f; } if (t > 1.f - dt) { t = (t - 1.f) / dt; return t * t + t + t + 1.f; } return 0.f; }
struct Osc {
  float p = 0;
  inline void adv(float dt) { p += dt; if (p >= 1.f) p -= 1.f; }
  inline float saw(float dt) const { return 2.f * p - 1.f - blep(p, dt); }
  inline float pulse(float dt, float w) const { float q = p + w; if (q >= 1.f) q -= 1.f; return saw(dt) - (2.f * q - 1.f - blep(q, dt)); }
};
struct Adsr {
  float v = 0, a = 0, d = 0, s = 1, r = 0; int st = 0;                       // 0 idle, 1 attack, 2 decay, 3 release
  void set(float at, float de, float su, float re, float sr) { a = 1 - std::exp(-1.f / std::max(at * sr * 0.35f, 1.f)); d = 1 - std::exp(-1.f / std::max(de * sr, 1.f)); s = su; r = 1 - std::exp(-1.f / std::max(re * sr, 1.f)); }
  void on() { st = 1; } void off() { if (st) st = 3; }
  inline float tick() {
    if (st == 1) { v += (1.15f - v) * a; if (v >= 1.f) { v = 1; st = 2; } }
    else if (st == 2) v += (s - v) * d;
    else if (st == 3) { v -= v * r; if (v < 1e-4f) { v = 0; st = 0; } }
    return v;
  }
};
struct Vowel {                               // three formants, gliding A - E - I - O - U
  Svf f[3]; float g[3] = {1, .6f, .35f};
  void set(float x, float sr) {
    static const float F[5][3] = {{730, 1090, 2440}, {530, 1840, 2480}, {270, 2290, 3010}, {570, 840, 2410}, {300, 870, 2240}};
    x = clampv(x, 0.f, 1.f) * 4; int i = std::min((int)x, 3); float t = x - i; for (int k = 0; k < 3; k++) f[k].set(F[i][k] * std::pow(F[i + 1][k] / F[i][k], t), 7.f, sr);
  }
  inline float tick(float x) { float y = 0, lp, bp, hp; for (int k = 0; k < 3; k++) { f[k].tick(x, lp, bp, hp); y += bp * g[k]; } return y * 1.6f; }
};

struct Color {                               // a filter and a drive for audio. Wide open and clean it touches nothing, not even the last bit
  MxFilter fl, fr; Over2 ol, orr; float wet = 0, cut = 0, hL = 0, hR = 0; int hold = 0;
  void run(float *l, float *r, int n, float fc, float reso, float db, float crush, float sr) {
    if (crush > .002f) { int ds = 1 + (int)(crush * crush * 26); float q = std::exp2(15.f - 12.f * crush); for (int i = 0; i < n; i++) { if (--hold <= 0) { hold = ds; hL = std::round(l[i] * q) / q; hR = std::round(r[i] * q) / q; } l[i] = hL; r[i] = hR; } }
    float to = fc < 17400 ? 1.f : 0.f, k = 1.f / (.004f * sr); if (to > 0 || cut > 0) { fl.set(F_LP24, fc, reso, sr); fr.set(F_LP24, fc, reso, sr); for (int i = 0; i < n; i++) { cut = cut < to ? std::min(to, cut + k) : std::max(to, cut - k); float a = fl.tick(l[i]), b = fr.tick(r[i]); l[i] += (a - l[i]) * cut; r[i] += (b - r[i]) * cut; } }
    to = db > .05f ? 1.f : 0.f; if (to > 0 || wet > 0) { float g = db2lin(db), og = .15f / tanhq(.15f * g); for (int i = 0; i < n; i++) { wet = wet < to ? std::min(to, wet + k) : std::max(to, wet - k); float a = ol.tick(l[i], [&](float x) { return tanhq(x * g); }) * og, b = orr.tick(r[i], [&](float x) { return tanhq(x * g); }) * og; l[i] += (a - l[i]) * wet; r[i] += (b - r[i]) * wet; } }
  }
};

// ================================================================ HAMMER: the drums
enum { D_KTUNE = P_OWN, D_KPUNCH, D_KDECAY, D_STUNE, D_SSNAP, D_SDECAY, D_HTONE, D_HDECAY, D_HLEVEL, D_DRIVE, D_CRUSH, D_ROOM };
inline const Spec SP_HAMMER[] = {CH_COMMON(-3, 0, .02f, 0, 20),
  {"ktune", "Kick Tune", 'f', 49, 34, 90, "Hz", true, nullptr, -1, 0, -1, 0, "The note the kick settles on"},
  {"kpunch", "Kick Punch", 'f', .62f, 0, 1, "%", false, nullptr, M_DRIVE, .12f, -1, 0, "How hard the beater hits"},
  {"kdecay", "Kick Decay", 'f', .15f, .04f, .7f, "s", true, nullptr, M_WEIGHT, .2f, -1, 0, "How long the kick rings"},
  {"stune", "Snare Tune", 'f', 196, 110, 340, "Hz", true, nullptr, -1, 0, -1, 0, "The snare's body"},
  {"ssnap", "Snare Snap", 'f', .6f, 0, 1, "%", false, nullptr, M_BRIGHT, .15f, -1, 0, "Wires against body"},
  {"sdecay", "Snare Decay", 'f', .13f, .03f, .6f, "s", true, nullptr, M_SPACE, .1f, -1, 0, "How long the snare rings"},
  {"htone", "Hat Tone", 'f', .55f, 0, 1, "%", false, nullptr, M_BRIGHT, .22f, -1, 0, "Dark or bright metal"},
  {"hdecay", "Hat Decay", 'f', .04f, .008f, .3f, "s", true, nullptr, M_TENSION, .08f, -1, 0, "How long the hats ring"},
  {"hlevel", "Hat Level", 'f', -10, -24, 6, "dB", false, nullptr, M_ENERGY, .14f, -1, 0, "Hats, rides and rims"},
  {"drive", "Drive", 'f', .34f, 0, 1, "%", false, nullptr, M_DRIVE, .35f, -1, 0, "Tube drive on the whole kit"},
  {"crush", "Crush", 'f', 0, 0, 1, "%", false, nullptr, -1, 0, -1, 0, "Fewer bits, fewer samples"},
  {"room", "Room", 'f', .22f, 0, 1, "%", false, nullptr, M_SPACE, .25f, -1, 0, "Snare, clap and toms into the Space"}};
struct Hammer : Head {
  PadPlayer pads; float gl[LANES], gr[LANES]; double bps = 2.9;       // a sample on any lane, with or instead of its drum; and each lane's level on both sides
  Hammer() { for (int i = 0; i < LANES; i++) gl[i] = gr[i] = 1; }
  Thing *take(Thing *n, double, double, double) override { return pads.take((PadSet *)n); } Thing *retired() override { return pads.retired(); } double lasts(const Ev &e) const override { return pads.beats(e.lane, e); } int group(int l) const override { return pads.cur ? pads.cur->p[l & 7].choke : 0; }
  uint8_t twice() const override { return (pads.own(3) ? 8 : 0) | (pads.own(5) ? 32 : 0); } uint8_t plain() const override { int m = 0; for (int l = 0; l < LANES; l++) if (!pads.own(l)) m |= 1 << l; return (uint8_t)m; }
  void halt() override { pads.cutAll(bps, true); } void silence() override { pads.cutAll(bps); } void release(int m) override { pads.letGo(m & 7); } void kill(int m) override { pads.kill(m & 7); }
  Rng rng{3}, rng2{5}; float out[LANES] = {0}, res[LANES] = {0}, rk = 0; Over2 ovL, ovR; DcBlock dcL, dcR; Biquad topL, topR;
  float kp = 0; Dec kA, kP1, kP2, kC; float kAtt = 0, kcp = 0;
  float s1 = 0, s2 = 0; Dec sA1, sA2, sN, sP, sC; Svf sH[2], sB[2];
  int ct = 1 << 30; float cv = 0; Svf cB, cH; Dec cT;
  float hp6[6] = {0}; Dec hA, oA, rA, rP; Biquad hH[2], rH[2]; float rp[6] = {0}, rpp = 0; float hv = 0;
  float tp = 0, tf = 1; Dec tA, tP; Dec mA, mB; float mp = 0, mq = 0; float crL = 0, crR = 0; int crI = 0; float up[LANES] = {1, 1, 1, 1, 1, 1, 1, 1};
  void like(const Head &q) override { pads.like(((const Hammer &)q).pads); same(q, &rng, up + LANES); }
  void init() override { pads.init(sr); dcL.init(sr); dcR.init(sr); rk = std::exp(-1.f / (0.0014f * sr)); hH[0].set(BQ_HP, 7200, sr, .9); hH[1].set(BQ_HP, 7200, sr, .9); rH[0].set(BQ_HP, 4600, sr, .8); rH[1].set(BQ_HP, 4600, sr, .8); cB.set(1250, 1.3f, sr); cH.set(700, .7f, sr); topL.set(BQ_LP, 11000, sr, .6); topR.set(BQ_LP, 11000, sr, .6); }
  void note(const Ev &e, const Timeline &t) override {
    int l = e.lane & 7; if (pads.muted(l)) return; pads.hit(l, e, (float)(degToSemis(t.scale, e.deg) + e.up), 0, 1, false, t.bps, e.late, e.live ? 0.f : std::max(0.f, .8f - e.vel) * .45f); if (!pads.own(l) || e.late > 0) return; float v = e.vel * e.vel * 0.55f + e.vel * 0.45f; res[l] += out[l];   // the old ring fades in 1.4 ms: no click
    up[l == 4 ? 3 : l] = e.up ? std::exp2(e.up / 12.f) : 1.f;          // how high it is tuned by its region. The two hats are one piece of metal; a clap has no pitch
    switch (l) {
      case 0: { float d = val[D_KDECAY]; kp = 0; kAtt = 0; kA.hit(v, d, sr); kP1.hit(3.6f * val[D_KPUNCH], .0085f, sr); kP2.hit(1.15f * (.35f + val[D_KPUNCH]), .038f, sr); kC.hit(v * val[D_KPUNCH] * .6f, .0019f, sr); kcp = 0; break; }
      case 1: { float d = val[D_SDECAY], sn = val[D_SSNAP]; s1 = s2 = 0; sA1.hit(v * (1.05f - .35f * sn), .045f + .25f * d, sr); sA2.hit(v * .5f, .03f + .1f * d, sr); sN.hit(v * (.3f + .75f * sn), d, sr); sP.hit(.5f, .011f, sr); sC.hit(v * (.5f + sn), .0035f, sr); for (int c = 0; c < 2; c++) { sH[c].set(1500 + 900 * sn, .8f, sr); sB[c].set(3300 + 1800 * sn, .8f, sr); } break; }
      case 2: ct = 0; cv = v; cT.hit(v, .075f, sr); break;
      case 3: hA.hit(v, val[D_HDECAY], sr); oA.k = std::min(oA.k, std::exp(-1.f / (.006f * sr))); hv = rng.bi() * .15f; break;
      case 4: oA.hit(v * .85f, val[D_HDECAY] * 4 + .1f, sr); break;
      case 5: rA.hit(v * .6f, .34f + val[D_HDECAY] * 3, sr); rP.hit(v * .3f, .06f, sr); break;
      case 6: tp = 0; tf = std::exp2((degToSemis(t.scale, e.deg) + e.up) / 12.f); tA.hit(v, .13f + .3f * val[D_KDECAY], sr); tP.hit(.9f, .03f, sr); break;
      case 7: mp = mq = 0; mA.hit(v * .8f, .0085f, sr); mB.hit(v * .6f, .016f, sr); break;
    }
  }
  void render(float *l, float *r, float *a, int n, const Timeline &t, int c) override {
    static const float RT[6] = {2.f, 2.965f, 3.6f, 5.091f, 5.26f, 7.793f}, RR[6] = {3.1f, 4.21f, 5.37f, 6.79f, 8.13f, 9.71f};
    float kt = val[D_KTUNE] / sr, st = val[D_STUNE] / sr, hb = (330.f + 330.f * val[D_HTONE]) / sr, hg = db2lin(val[D_HLEVEL]), dr = val[D_DRIVE], g = 1.f + 5.f * dr * dr + 1.2f * dr, og = .9f / (1.f + .55f * dr), cr = val[D_CRUSH], room = val[D_ROOM], dt = 1.f / sr; kt *= up[0]; st *= up[1]; hb *= up[3]; const float rt = dt * up[5], mt = dt * up[7];
    float hc = 6200 + 2600 * val[D_HTONE]; hH[0].set(BQ_HP, hc, sr, .9); hH[1] = {hH[0].b0, hH[0].b1, hH[0].b2, hH[0].a1, hH[0].a2, hH[1].z1, hH[1].z2};
    int hold = 1 + (int)(cr * cr * 22); float q = std::exp2(14.f - 11.f * cr); bps = t.bps;
    float pl[CHUNK] = {0}, pr[CHUNK] = {0}, tl[LANES], tr[LANES]; int f = (int)(l - L.data()), m0 = std::min(CHUNK, t.frames - c * CHUNK); double bpf = (t.b[c + 1] - t.b[c]) / m0; pads.run(pl, pr, n, bpf, t.b[c] + (f - c * CHUNK) * bpf);
    for (int j = 0; j < LANES; j++) { float p = pads.pan(j), z = pads.muted(j) ? 0 : pads.gain(j); if (p == 0) tl[j] = tr[j] = z; else { float an = (p + 1) * .25f * PI; tl[j] = z * std::cos(an) * 1.41421356f; tr[j] = z * std::sin(an) * 1.41421356f; } } const float gk = 1 - std::exp(-1.f / (.004f * sr));
    for (int i = 0; i < n; i++) {
      float n1 = rng.bi(), n2 = rng2.bi(), lp, bp, hp;
      // kick
      float f = kt * (1 + kP1.tick() + kP2.tick()); kp += f; if (kp >= 1) kp -= 1; kAtt += (1 - kAtt) * .035f; kcp += 1750 * dt;
      float ka = kA.tick(), k = tanhq(std::sin(TAU * kp) * ka * kAtt * 1.9f) * .8f + (n1 * .55f + std::sin(TAU * kcp)) * kC.tick();
      // snare
      float sp = 1 + sP.tick(); s1 += st * sp; s2 += st * 1.71f * (1 + (sp - 1) * .6f); if (s1 >= 1) s1 -= 1; if (s2 >= 1) s2 -= 1;
      float body = std::sin(TAU * s1) * sA1.tick() + std::sin(TAU * s2) * sA2.tick(), na = sN.tick(), sc = sC.tick(), sw[2];
      for (int ch2 = 0; ch2 < 2; ch2++) { float nz = ch2 ? n1 * .45f + n2 * .75f : n1 * .75f + n2 * .45f; sH[ch2].tick(nz, lp, bp, hp); float w = hp * .55f; sB[ch2].tick(nz, lp, bp, hp); sw[ch2] = (w + bp * .75f) * na + nz * sc * .5f; }
      float snL = tanhq((body + sw[0]) * 1.45f) * .74f, snR = tanhq((body + sw[1]) * 1.45f) * .74f;
      // clap: three quick bursts, then the room
      float cl = 0; if (ct < (int)(.5f * sr)) { float ts = ct * dt, en = 0; for (int b = 0; b < 3; b++) { float u = ts - b * .0105f; if (u >= 0) en += std::exp(-u / .0032f); } if (ts > .024f) en += cT.tick() * .9f / std::max(cv, .05f); cB.tick(n2, lp, bp, hp); float x = bp; cH.tick(x, lp, bp, hp); cl = hp * en * cv * .62f; ct++; }
      // metal
      float m = 0; for (int j = 0; j < 6; j++) { hp6[j] += hb * RT[j]; if (hp6[j] >= 1) hp6[j] -= (int)hp6[j]; m += hp6[j] < .5f ? 1.f : -1.f; } m *= .11f;
      float ha = hA.tick(), oa = oA.tick(), h1 = hH[0].tick((m + n1 * .33f)), h2 = hH[1].tick((m + n2 * .33f)), hL = h1 * ha, hR = h2 * ha * (1 + hv), oL = h2 * oa, oR = h1 * oa;
      float rr = 0, ra = rA.tick(); if (ra > 1e-4f) { for (int j = 0; j < 6; j++) { rp[j] += 1000.f * RR[j] * rt; if (rp[j] >= 1) rp[j] -= 1; rr += std::sin(TAU * rp[j]); } rpp += 1930 * rt; rr = rH[0].tick(rr * .11f + n2 * .16f) * ra + std::sin(TAU * rpp) * rP.tick() * .35f; }
      // tom and rim
      float ta = tA.tick(), tm = 0; if (ta > 1e-4f) { tp += 92 * tf * (1 + tP.tick()) * dt; if (tp >= 1) tp -= 1; tm = tanhq((std::sin(TAU * tp) + n1 * .05f) * ta * 1.6f) * .62f; }
      float a1 = mA.tick(), a2 = mB.tick(), rm = 0; if (a2 > 1e-4f) { mp += 1720 * mt; mq += 512 * mt; rm = (std::sin(TAU * mp) * a1 + std::sin(TAU * mq) * a2 + n1 * a1 * .4f) * .55f; }
      float o[LANES] = {k, (snL + snR) * .5f, cl, (hL + hR) * .5f, (oL + oR) * .5f, rr, tm, rm};
      float rs = 0; for (int j = 0; j < LANES; j++) { gl[j] += (tl[j] - gl[j]) * gk; gr[j] += (tr[j] - gr[j]) * gk; out[j] = o[j]; rs += res[j] * gl[j]; res[j] *= rk; }
      float yl = k * gl[0] + snL * gl[1] + cl * 1.05f * gl[2] + (hL * 1.5f * gl[3] + oL * 1.2f * gl[4] + rr * .9f * gl[5] + rm * .8f * gl[7]) * hg + tm * .9f * gl[6] + rs, yr = k * gr[0] + snR * gr[1] + cl * .95f * gr[2] + (hR * 1.5f * gr[3] + oR * 1.2f * gr[4] + rr * 1.1f * gr[5] + rm * .7f * gr[7]) * hg + tm * 1.05f * gr[6] + rs; yl = topL.tick(yl) + pl[i]; yr = topR.tick(yr) + pr[i];          // the built-in drums are soft on top; a sample stays as bright as it is
      if (cr > .002f) { if (--crI <= 0) { crI = hold; crL = std::round(yl * q) / q; crR = std::round(yr * q) / q; } yl += (crL - yl) * std::min(1.f, cr * 2); yr += (crR - yr) * std::min(1.f, cr * 2); }
      yl = dcL.tick(ovL.tick(yl, [&](float x) { return shape(W_TUBE, x, g, .04f); })) * og; yr = dcR.tick(ovR.tick(yr, [&](float x) { return shape(W_TUBE, x, g, .04f); })) * og;
      l[i] = yl; r[i] = yr; a[i] = ((snL * gl[1] + snR * gr[1]) * .4f + cl * .7f * gl[2] + tm * .35f * gl[6] + rm * .3f * gl[7]) * room;
    }
    for (int j = 0; j < LANES; j++) aux[j] = pads.at[j];
  }
};

// ================================================================ SERPENT: the bass
enum { B_WAVE = P_OWN, B_DETUNE, B_SUB, B_CUT, B_RES, B_WOB, B_RATE, B_SHAPE, B_THROAT, B_VOWEL, B_DRIVE, B_TYPE, B_GLIDE, B_REL, B_OCT };
inline const Spec SP_SERPENT[] = {CH_COMMON(-6, 0, 0, .7f, 20),
  {"wave", "Wave", 'f', .16f, 0, 1, "%", false, nullptr, M_MORPH, .3f, -1, 0, "Saw, then pulse, then FM growl"},
  {"detune", "Detune", 'f', .34f, 0, 1, "%", false, nullptr, M_TENSION, .12f, -1, 0, "The reese: saws beating against each other"},
  {"sub", "Sub", 'f', .62f, 0, 1, "%", false, nullptr, M_WEIGHT, .3f, -1, 0, "A clean sine under it"},
  {"cutoff", "Cutoff", 'f', 1900, 60, 14000, "Hz", true, nullptr, M_BRIGHT, .26f, M_ENERGY, .1f, "The filter"},
  {"reso", "Resonance", 'f', .3f, 0, 1, "%", false, nullptr, M_TENSION, .14f, -1, 0, "How hard the filter sings"},
  {"wobble", "Wobble", 'f', 1.6f, 0, 6, "oct", false, nullptr, M_MORPH, .12f, -1, 0, "How far the LFO moves the filter"},
  {"rate", "Wobble Rate", 'e', R_4, 0, NRATES - 1, "", false, CH_RATES, -1, 0, -1, 0, "Always counted from the bar"},
  {"shape", "Wobble Shape", 'e', S_SINE, 0, 5, "", false, CH_SHAPES, -1, 0, -1, 0, "The LFO's shape"},
  {"throat", "Throat", 'f', .3f, 0, 1, "%", false, nullptr, M_MORPH, .35f, -1, 0, "Vowel formants"},
  {"vowel", "Vowel", 'f', .2f, 0, 1, "%", false, nullptr, M_MORPH, .25f, -1, 0, "A, E, I, O, U"},
  {"drive", "Drive", 'f', 21, 0, 42, "dB", false, nullptr, M_DRIVE, .3f, -1, 0, "Into the waveshaper"},
  {"type", "Shaper", 'e', W_TUBE, 0, 5, "", false, CH_SHAPERS, -1, 0, -1, 0, "Mixxer's six distortions"},
  {"glide", "Glide", 'f', .035f, 0, .5f, "s", false, nullptr, -1, 0, -1, 0, "How slides travel"},
  {"release", "Release", 'f', .05f, .01f, 1, "s", true, nullptr, -1, 0, -1, 0, "After the note ends"},
  {"octave", "Octave", 'i', 1, 0, 4, "", false, nullptr, -1, 0, -1, 0, "Where it plays"}};
struct Serpent : Head {
  Osc o[6]; float fm = 0, sp = 0, lf = 0, lft = 0, lfoV = 0; Adsr amp; float vel = .8f; int left = 0; bool slid = false; MxFilter fL, fR; Vowel vL, vR; Over2 ovL, ovR; DcBlock dL, dR; Biquad hL, hR, pL, pR, tL, tR; bool any = false; void like(const Head &q) override { same(q, o, &any + 1); }
  void init() override { dL.init(sr); dR.init(sr); hL.set(BQ_HP, 78, sr); hR.set(BQ_HP, 78, sr); for (Biquad *q : {&pL, &pR}) q->set(BQ_BELL, 1700, sr, .45, 7); for (Biquad *q : {&tL, &tR}) q->set(BQ_LP, 9500, sr, .6); for (int i = 0; i < 6; i++) o[i].p = i * .173f; lf = lft = std::log2(44.f); }
  void note(const Ev &e, const Timeline &t) override {
    int m = key(e, t, (int)val[B_OCT]); lastNote = m; lft = std::log2(midiToHz((float)m)); bool leg = (e.flags & SF_SLIDE) && amp.st && amp.st != 3;
    if (!leg) { if (!any || val[B_GLIDE] < .002f || !(e.flags & SF_SLIDE)) lf = lft; amp.on(); if (amp.v < .02f) { sp = 0; } } any = true; vel = .12f + .88f * e.vel; left = std::max(64, (int)(e.gate / t.bps * sr));
  }
  void silence() override { if (left < 1000000000) { left = 0; amp.off(); } }                          // longer than that: a key you are holding
  void release(int m) override { if (lastNote == m) { left = 0; amp.off(); } }
  void render(float *l, float *r, float *a, int n, const Timeline &t, int c) override {
    amp.set(.003f, .5f, .92f, val[B_REL], sr);
    double b = t.b[c] - t.org[c]; float lv = lfo(b / beatsOf((int)val[B_RATE]), (int)val[B_SHAPE], 3), wob = val[B_WOB];
    float w = val[B_WAVE], det = val[B_DETUNE] * .42f, r1 = std::exp2(det / 12), r2 = std::exp2(det * 1.31f / 12), gk = 1 - std::exp(-1.f / std::max(val[B_GLIDE] * .4f * sr, 1.f)), drv = db2lin(val[B_DRIVE]), thr = val[B_THROAT]; int ty = (int)val[B_TYPE];
    float og = ty == W_FOLD ? .42f : ty == W_FUZZ || ty == W_HARD ? .36f : .46f, sub = val[B_SUB] * .62f; float lk = 1 - std::exp(-1.f / (.0016f * sr));
    for (int i = 0; i < n; i++) {
      if (left > 0 && --left == 0) amp.off();
      float env = amp.tick(); if (env <= 0 && !amp.st) { lfoV += (lv - lfoV) * lk; continue; }
      lf += (lft - lf) * gk; lfoV += (lv - lfoV) * lk;
      float f = std::exp2(lf), dt = f / sr;
      if ((i & 7) == 0) {
        float fc = val[B_CUT] * std::exp2(wob * .5f * lfoV) * (.75f + .35f * vel); aux[0] = fc; aux[1] = lfoV; fL.set(F_LP24, fc, val[B_RES], sr); fR.set(F_LP24, fc * 1.03f, val[B_RES], sr);
        if (thr > .003f) { float vw = val[B_VOWEL] + .18f * lfoV * std::min(1.f, wob); vL.set(vw, sr); vR.set(vw + .02f, sr); }
      }
      float d0 = dt, d1 = dt * r1, d2 = dt / r1, d3 = dt * r2, d4 = dt / r2; o[0].adv(d0); o[1].adv(d1); o[2].adv(d2); o[3].adv(d3); o[4].adv(d4); o[5].adv(dt * .5f);
      float wS = clampv(1 - w * 2.2f, 0.f, 1.f), wF = clampv(w * 2 - 1, 0.f, 1.f), wP = 1 - wS - wF, pw = .5f - .18f * lfoV * std::min(1.f, wob * .5f), xl = 0, xr = 0;
      if (wS > 0) { float m = o[0].saw(d0) * .5f; xl += wS * (m + o[1].saw(d1) * .8f + o[4].saw(d4) * .55f); xr += wS * (m + o[2].saw(d2) * .8f + o[3].saw(d3) * .55f); }
      if (wP > 0) { float m = o[0].pulse(d0, pw) * .6f; xl += wP * (m + o[1].pulse(d1, pw) * .5f); xr += wP * (m + o[2].pulse(d2, pw) * .5f); }
      if (wF > 0) { float ix = (1.2f + 3.4f * (0.5f + .5f * lfoV)) * (.5f + wF); float md = std::sin(TAU * o[5].p), q = std::sin(TAU * (o[0].p + ix * .16f * md) + ix * .7f * std::sin(TAU * o[0].p)); xl += wF * 1.2f * (q + .35f * o[1].saw(d1)); xr += wF * 1.2f * (q + .35f * o[2].saw(d2)); }
      xl = fL.tick(xl * .5f); xr = fR.tick(xr * .5f);
      if (thr > .003f) { xl += (vL.tick(xl) * 2.1f - xl) * thr; xr += (vR.tick(xr) * 2.1f - xr) * thr; }
      float ev = env * (.5f + .5f * vel); xl = dL.tick(ovL.tick(xl * ev, [&](float x) { return shape(ty, x, drv, .06f); })); xr = dR.tick(ovR.tick(xr * ev, [&](float x) { return shape(ty, x, drv, .06f); }));
      float gt = std::min(1.f, env * 6) * (.2f + .8f * vel); xl = tL.tick(pL.tick(hL.tick(xl * og * gt))); xr = tR.tick(pR.tick(hR.tick(xr * og * gt)));
      float sf = f; while (sf > 78) sf *= .5f; sp += sf / sr; if (sp >= 1) sp -= 1; float s = tanhq(std::sin(TAU * sp) * 1.25f) * sub * env * (.25f + .75f * vel);
      l[i] = xl + s; r[i] = xr + s;
    }
  }
};

// ================================================================ CLAW: the lead and the arps
enum { C_SHAPE = P_OWN, C_DETUNE, C_CUT, C_RES, C_ENV, C_DECAY, C_SUS, C_REL, C_ATT, C_NOISE, C_DRIVE, C_WIDTH, C_OCT };
inline const Spec SP_CLAW[] = {CH_COMMON(-12, .28f, .2f, .35f, 160),
  {"shape", "Wave", 'f', .3f, 0, 1, "%", false, nullptr, M_MORPH, .3f, -1, 0, "Saw to a thin pulse"},
  {"detune", "Detune", 'f', .25f, 0, 1, "%", false, nullptr, M_TENSION, .15f, -1, 0, "Three voices, pulled apart"},
  {"cutoff", "Cutoff", 'f', 900, 80, 16000, "Hz", true, nullptr, M_BRIGHT, .28f, M_ENERGY, .08f, "The filter at rest"},
  {"reso", "Resonance", 'f', .35f, 0, 1, "%", false, nullptr, M_TENSION, .15f, -1, 0, "How hard it sings"},
  {"env", "Bite", 'f', 2.6f, 0, 7, "oct", false, nullptr, M_ENERGY, .08f, -1, 0, "How far each note opens the filter"},
  {"decay", "Decay", 'f', .16f, .02f, 2, "s", true, nullptr, M_SPACE, .08f, -1, 0, "How fast the bite closes"},
  {"sustain", "Sustain", 'f', .15f, 0, 1, "%", false, nullptr, -1, 0, -1, 0, "What is left while the note holds"},
  {"release", "Release", 'f', .12f, .01f, 3, "s", true, nullptr, M_SPACE, .1f, -1, 0, "After the note ends"},
  {"attack", "Attack", 'f', .002f, .001f, .5f, "s", true, nullptr, -1, 0, -1, 0, "How it starts"},
  {"noise", "Breath", 'f', .04f, 0, 1, "%", false, nullptr, -1, 0, -1, 0, "Noise in the tone"},
  {"drive", "Drive", 'f', 6, 0, 36, "dB", false, nullptr, M_DRIVE, .25f, -1, 0, "Tube drive"},
  {"width", "Width", 'f', .6f, 0, 1, "%", false, nullptr, -1, 0, -1, 0, "How far the voices spread"},
  {"octave", "Octave", 'i', 4, 1, 6, "", false, nullptr, -1, 0, -1, 0, "Where it plays"}};
struct Claw : Head {
  struct V { Osc o[4]; MxFilter fl, fr; Adsr amp, flt; float f = 440, vel = 0, pan = 0; int left = 0, age = 0, midi = 0; } v[10]; int tick_ = 0; Rng rng{11}; Over2 ovL, ovR; DcBlock dL, dR; void like(const Head &q) override { same(q, v, &dR + 1); }
  void init() override { dL.init(sr); dR.init(sr); for (auto &x : v) for (auto &q : x.o) q.p = rng.uni(); }
  void note(const Ev &e, const Timeline &t) override {
    int m = key(e, t, (int)val[C_OCT]); lastNote = m; V *b = &v[0]; for (auto &x : v) { if (!x.amp.st) { b = &x; break; } if (x.age < b->age) b = &x; }
    b->f = midiToHz((float)m); b->midi = m; b->vel = e.vel; b->left = std::max(64, (int)(e.gate / t.bps * sr)); b->age = ++tick_; b->pan = ((tick_ & 1) ? 1.f : -1.f) * (.35f + .4f * rng.uni()); b->amp.v *= .2f; b->flt.v = 0; b->amp.on(); b->flt.on();
  }
  void silence() override { for (auto &x : v) if (x.left < 1000000000) { x.left = 0; x.amp.off(); } }
  void release(int m) override { for (auto &x : v) if (x.midi == m) { x.left = 0; x.amp.off(); x.flt.off(); } }
  void render(float *l, float *r, float *a, int n, const Timeline &t, int c) override {
    float det = val[C_DETUNE] * .3f, r1 = std::exp2(det / 12), w = val[C_SHAPE], pw = .5f - .42f * w, drv = db2lin(val[C_DRIVE]), og = .5f / std::pow(drv, .55f), wd = val[C_WIDTH], nz = val[C_NOISE];
    for (auto &x : v) {
      if (!x.amp.st) continue;
      x.amp.set(val[C_ATT], val[C_DECAY] * 1.6f, val[C_SUS], val[C_REL], sr); x.flt.set(.001f, val[C_DECAY], val[C_SUS] * .5f, val[C_REL], sr);
      float dt = x.f / sr, pl = 1 - std::max(0.f, x.pan) * wd, pr = 1 - std::max(0.f, -x.pan) * wd, kt = std::exp2((std::log2(x.f) - 9.f) * .35f);
      for (int i = 0; i < n; i++) {
        if (x.left > 0 && --x.left == 0) { x.amp.off(); x.flt.off(); }
        float e = x.amp.tick(), fe = x.flt.tick(); if (!x.amp.st) break;
        if ((i & 7) == 0) { float fc = val[C_CUT] * kt * std::exp2(val[C_ENV] * fe * (.4f + .6f * x.vel)); x.fl.set(F_LP24, fc, val[C_RES], sr); x.fr.set(F_LP24, fc, val[C_RES], sr); aux[0] = fc; }
        x.o[0].adv(dt); x.o[1].adv(dt * r1); x.o[2].adv(dt / r1);
        float m = x.o[0].saw(dt) * (1 - w) + x.o[0].pulse(dt, pw) * w * .8f, p = x.o[1].saw(dt * r1) * (1 - w) + x.o[1].pulse(dt * r1, pw) * w * .8f, q = x.o[2].saw(dt / r1) * (1 - w) + x.o[2].pulse(dt / r1, pw) * w * .8f, nn = rng.bi() * nz;
        float g = e * x.vel * .34f; l[i] += x.fl.tick(m * .7f + p + nn) * g * pl; r[i] += x.fr.tick(m * .7f + q + nn) * g * pr;
      }
    }
    for (int i = 0; i < n; i++) { l[i] = dL.tick(ovL.tick(l[i], [&](float x) { return tanhq(x * drv); })) * og * 1.6f; r[i] = dR.tick(ovR.tick(r[i], [&](float x) { return tanhq(x * drv); })) * og * 1.6f; }
  }
};

// ================================================================ HOLLOW: pads and chords
enum { H_SHAPE = P_OWN, H_DETUNE, H_CUT, H_RES, H_MOTION, H_RATE, H_ATT, H_REL, H_CHOIR, H_CHORUS, H_GATE, H_PAT, H_OCT };
inline const Spec SP_HOLLOW[] = {CH_COMMON(-15, .08f, .42f, .6f, 130),
  {"shape", "Wave", 'f', .25f, 0, 1, "%", false, nullptr, M_MORPH, .25f, -1, 0, "Saw to hollow pulse"},
  {"detune", "Detune", 'f', .4f, 0, 1, "%", false, nullptr, M_TENSION, .25f, -1, 0, "How sour the swarm is"},
  {"cutoff", "Cutoff", 'f', 1100, 80, 16000, "Hz", true, nullptr, M_BRIGHT, .3f, M_ENERGY, .08f, "The filter"},
  {"reso", "Resonance", 'f', .15f, 0, 1, "%", false, nullptr, M_TENSION, .12f, -1, 0, "How hard it sings"},
  {"motion", "Motion", 'f', 1.2f, 0, 5, "oct", false, nullptr, -1, 0, -1, 0, "How far the filter breathes"},
  {"rate", "Motion Rate", 'e', R_4B, 0, NRATES - 1, "", false, CH_RATES, -1, 0, -1, 0, "Counted from the bar"},
  {"attack", "Attack", 'f', .35f, .004f, 4, "s", true, nullptr, -1, 0, -1, 0, "How slowly it swells"},
  {"release", "Release", 'f', .9f, .02f, 6, "s", true, nullptr, M_SPACE, .08f, -1, 0, "How slowly it leaves"},
  {"choir", "Choir", 'f', .3f, 0, 1, "%", false, nullptr, M_MORPH, .3f, -1, 0, "Sung vowels"},
  {"chorus", "Chorus", 'f', .5f, 0, 1, "%", false, nullptr, -1, 0, -1, 0, "Mixxer's chorus"},
  {"gate", "Gate", 'f', 0, 0, 1, "%", false, nullptr, -1, 0, -1, 0, "Chops it in a pattern on the grid"},
  {"pattern", "Gate Pattern", 'e', 0, 0, 6, "", false, CH_GATES, -1, 0, -1, 0, "Mixxer's Trance Gate patterns"},
  {"octave", "Octave", 'i', 3, 1, 5, "", false, nullptr, -1, 0, -1, 0, "Where it plays"}};
struct Hollow : Head {
  struct V { Osc o[5]; Adsr amp; float f = 220, vel = 0; int left = 0, age = 0, midi = 0; MxFilter fl, fr; } v[12]; int tick_ = 0; Rng rng{17}; Vowel vl, vr; DelayLine cl, cr; double cp = 0; float gv = 1, lv = 0; void like(const Head &q) override { auto &h = (const Hollow &)q; same(q, v, &cl); cl = h.cl; cr = h.cr; same(q, &cp, &lv + 1); }
  void init() override { cl.init((int)(.06f * sr)); cr.init((int)(.06f * sr)); for (auto &x : v) for (auto &q : x.o) q.p = rng.uni(); }
  void note(const Ev &e, const Timeline &t) override { int m = key(e, t, (int)val[H_OCT]); lastNote = m; V *b = &v[0]; for (auto &x : v) { if (!x.amp.st) { b = &x; break; } if (x.age < b->age) b = &x; } b->f = midiToHz((float)m); b->midi = m; b->vel = e.vel; b->left = std::max(64, (int)(e.gate / t.bps * sr)); b->age = ++tick_; b->amp.on(); }
  void silence() override { for (auto &x : v) if (x.left < 1000000000) { x.left = 0; x.amp.off(); } }
  void release(int m) override { for (auto &x : v) if (x.midi == m) { x.left = 0; x.amp.off(); } }
  void render(float *l, float *r, float *a, int n, const Timeline &t, int c) override {
    double b = t.b[c] - t.org[c]; float L1 = lfo(b / beatsOf((int)val[H_RATE]), S_SINE, 5); lv += (L1 - lv) * .2f; float fc = val[H_CUT] * std::exp2(val[H_MOTION] * .5f * lv), w = val[H_SHAPE], det = val[H_DETUNE] * .36f, chm = val[H_CHORUS] * .5f, choir = val[H_CHOIR]; aux[0] = fc;
    float rt[5] = {1, std::exp2(det / 12), std::exp2(-det / 12), std::exp2(det * .53f / 12), std::exp2(-det * .61f / 12)};
    if (choir > .003f) { float vw = .5f + .42f * lfo(b / 32.0 + .2, S_SINE, 1); vl.set(vw, sr); vr.set(vw + .05f, sr); }
    float any = 0;
    for (auto &x : v) {
      if (!x.amp.st) continue; any = 1; x.amp.set(val[H_ATT], 1.5f, .85f, val[H_REL], sr); x.fl.set(F_LP12, fc, val[H_RES], sr); x.fr.set(F_LP12, fc * 1.06f, val[H_RES], sr); float dt = x.f / sr, pw = .5f - .3f * w;
      for (int i = 0; i < n; i++) {
        if (x.left > 0 && --x.left == 0) x.amp.off(); float e = x.amp.tick(); if (!x.amp.st) break; float s[5]; for (int k = 0; k < 5; k++) { float d = dt * rt[k]; x.o[k].adv(d); s[k] = x.o[k].saw(d) * (1 - w) + x.o[k].pulse(d, pw) * w * .7f; }
        float g = e * (.3f + .7f * x.vel) * .12f; l[i] += x.fl.tick(s[0] + s[1] * 1.1f + s[3] * .8f) * g; r[i] += x.fr.tick(s[0] + s[2] * 1.1f + s[4] * .8f) * g;
      }
    }
    int pat = gatePattern((int)val[H_PAT]); int step = (int)std::floor(b / STEP_BEATS) & 15; float tg = 1 - val[H_GATE] * (((pat >> step) & 1) ? 0.f : 1.f), ka = 1 - std::exp(-1.f / (.002f * sr)), kr = 1 - std::exp(-1.f / (.018f * sr));
    for (int i = 0; i < n; i++) {
      float xl = l[i], xr = r[i]; if (choir > .003f) { xl += (vl.tick(xl) * 2.4f - xl) * choir; xr += (vr.tick(xr) * 2.4f - xr) * choir; }
      cl.push(xl); cr.push(xr);
      if (chm > .003f) { cp += .6 / sr; if (cp >= 1) cp -= 1; float m1 = .5f + .5f * std::sin(TAU * (float)cp), m2 = .5f + .5f * std::sin(TAU * (float)cp + 1.57f); float yl = cl.at((.013f + .004f * m1) * sr), yr = cr.at((.015f + .004f * m2) * sr); xl = xl * (1 - chm * .5f) + yl * chm * 1.2f; xr = xr * (1 - chm * .5f) + yr * chm * 1.2f; }
      gv += (tg - gv) * (tg > gv ? ka : kr); l[i] = xl * gv; r[i] = xr * gv;
    }
    (void)any;
  }
};

// ================================================================ BREATH: the air in the room
enum { A_WIND = P_OWN, A_TONE, A_COLOR, A_RES, A_DRIFT, A_CRACKLE, A_RUMBLE, A_PULSE, A_RATE, A_OCT };
inline const Spec SP_BREATH[] = {CH_COMMON(-20, .05f, .5f, .5f, 20),
  {"wind", "Wind", 'f', .5f, 0, 1, "%", false, nullptr, M_TENSION, .2f, -1, 0, "Moving noise"},
  {"tone", "Tone", 'f', .45f, 0, 1, "%", false, nullptr, M_MORPH, .15f, -1, 0, "The wind finds the key"},
  {"color", "Color", 'f', 1400, 150, 12000, "Hz", true, nullptr, M_BRIGHT, .28f, -1, 0, "Dark air or bright air"},
  {"reso", "Focus", 'f', .6f, 0, 1, "%", false, nullptr, M_TENSION, .15f, -1, 0, "How narrow each gust is"},
  {"drift", "Drift Rate", 'e', R_2B, 0, NRATES - 1, "", false, CH_RATES, -1, 0, -1, 0, "How often it moves, counted from the bar"},
  {"crackle", "Crackle", 'f', .25f, 0, 1, "%", false, nullptr, -1, 0, -1, 0, "Mixxer's Lo-Fi crackle"},
  {"rumble", "Rumble", 'f', .25f, 0, 1, "%", false, nullptr, M_WEIGHT, .2f, -1, 0, "Something large, far away"},
  {"pulse", "Pulse", 'f', .2f, 0, 1, "%", false, nullptr, -1, 0, -1, 0, "It breathes in time"},
  {"rate", "Pulse Rate", 'e', R_1B, 0, NRATES - 1, "", false, CH_RATES, -1, 0, -1, 0, "How fast it breathes"},
  {"octave", "Octave", 'i', 4, 2, 6, "", false, nullptr, -1, 0, -1, 0, "Where the tone sits"}};
struct Breath : Head {
  Rng r1{23}, r2{29}; Svf w1, w2, n1[3], n2[3]; float f1 = 800, f2 = 1200, br = 0, br2 = 0, env = 0, tgtE = 0; Dec ck; float ckp = 1; Svf ckf; Svf rmb; int left = 0; float vel = .8f; void like(const Head &q) override { same(q, &r1, &vel + 1); root = ((const Breath &)q).root; bent = ((const Breath &)q).bent; }
  void note(const Ev &e, const Timeline &t) override { tgtE = e.vel; left = std::max(64, (int)(e.gate / t.bps * sr)); lastNote = key(e, t, (int)val[A_OCT]); root = e.midi >= 0 ? 0 : e.deg; bent = e.midi >= 0 ? 0 : beside(e.flags) + e.up; }
  int root = 0, bent = 0; void silence() override { left = 0; tgtE = 0; }
  void render(float *l, float *r, float *a, int n, const Timeline &t, int c) override {
    double b = t.b[c] - t.org[c], ph = b / beatsOf((int)val[A_DRIFT]); auto drift = [&](double p, uint32_t s) { double fl = std::floor(p); float u = (float)(p - fl); u = u * u * (3 - 2 * u); return lerpf(lfo(fl + .5, S_RANDOM, s), lfo(fl + 1.5, S_RANDOM, s), u); };
    float q = .7f + 9 * val[A_RES] * val[A_RES], c1 = val[A_COLOR] * std::exp2(1.3f * drift(ph, 9)), c2 = val[A_COLOR] * std::exp2(1.3f * drift(ph + .5, 21)); f1 += (c1 - f1) * .02f; f2 += (c2 - f2) * .02f; w1.set(f1, q, sr); w2.set(f2, q, sr); aux[0] = f1; aux[1] = f2;
    static const int DG[3] = {0, 4, 9}; for (int k = 0; k < 3; k++) { float f = midiToHz((float)(t.root + 12 * ((int)val[A_OCT] + 1) + degToSemis(t.scale, root + DG[k]) + bent)); n1[k].set(f, 60, sr); n2[k].set(f * 1.004f, 60, sr); }
    rmb.set(58, 2.2f, sr); ckf.set(3600, 1.2f, sr); float pu = 1 - val[A_PULSE] * (1 - lfo01(0, b / beatsOf((int)val[A_RATE]) + .5, .2f)), wi = val[A_WIND], to = val[A_TONE], cr = val[A_CRACKLE], ru = val[A_RUMBLE], ke = 1 - std::exp(-1.f / (.6f * sr)), pr = (3 + 40 * cr) / sr; float ks = 1.f / std::sqrt(q);
    for (int i = 0; i < n; i++) {
      if (left > 0 && --left == 0) tgtE = 0; env += (tgtE - env) * ke; float x = r1.bi(), y = r2.bi(), lp, bp, hp, yl, yr; br += (x - br) * .02f; br2 += (y - br2) * .02f;
      w1.tick(x * .5f + br * 2.5f, lp, bp, hp); yl = bp * ks * wi * 1.1f; w2.tick(y * .5f + br2 * 2.5f, lp, bp, hp); yr = bp * ks * wi * 1.1f;
      if (to > .003f) { float sl = 0, s2 = 0; for (int k = 0; k < 3; k++) { n1[k].tick(x, lp, bp, hp); sl += bp; n2[k].tick(y, lp, bp, hp); s2 += bp; } yl += sl * to * .16f; yr += s2 * to * .16f; }
      if (cr > .003f) { if (r1.uni() < pr * cr) { ck.hit(.1f + .5f * r1.uni(), .0012f, sr); ckp = r2.uni(); } ckf.tick(ck.tick() * x, lp, bp, hp); yl += bp * cr * 1.6f * ckp; yr += bp * cr * 1.6f * (1 - ckp); }
      rmb.tick(br, lp, bp, hp); float rb = tanhq(bp * 9) * ru * .5f; l[i] = (yl * pu + rb) * env; r[i] = (yr * pu + rb) * env;
    }
  }
};

// ================================================================ OMEN: Mixxer's SFX, placed on the song by themselves
#define CH_SFX "Riser|Snare roll|Reverse crash|Impact|Sub drop|Downlifter|Laser|Air horn"
enum Sfx { X_RISER, X_ROLL, X_REVCRASH, X_IMPACT, X_SUBDROP, X_DOWN, X_LASER, X_HORN, NSFX };
enum { O_LENGTH = P_OWN, O_TONE, O_PITCH, O_WEIGHT, O_BRIGHT, O_AUTO };
inline const Spec SP_OMEN[] = {CH_COMMON(-9, .12f, .3f, 0, 20),
  {"length", "Lead-in", 'f', 8, 2, 32, "beats", true, nullptr, -1, 0, -1, 0, "How long risers and rolls take"},
  {"tone", "Tone", 'f', .35f, 0, 1, "%", false, nullptr, M_MORPH, .2f, -1, 0, "Noise, or a rising synth"},
  {"pitch", "Pitch Rise", 'f', 24, 0, 48, "st", false, nullptr, -1, 0, -1, 0, "How far it climbs"},
  {"weight", "Weight", 'f', .7f, 0, 1, "%", false, nullptr, M_WEIGHT, .25f, -1, 0, "How heavy impacts land"},
  {"bright", "Brightness", 'f', .7f, 0, 1, "%", false, nullptr, M_BRIGHT, .25f, -1, 0, "The top of the noise"},
  {"auto", "Follow song", 'b', 1, 0, 1, "", false, nullptr, -1, 0, -1, 0, "Places itself on section changes"}};
struct Omen : Head {
  struct Fx { int type = -1; double b0 = 0, b1 = 1; bool toEnd = false; float vel = 1; float p[4] = {0}, e = 0, e2 = 0; Svf f1, f2, f3; float t = 0; Dec d1, d2; float ph = 0, g = 1; bool out = false; } x[10];
  Rng r1{31}, r2{37}; void like(const Head &q) override { same(q, x, &r2 + 1); }
  void fire(int type, double b0, double b1, bool toEnd, float vel = 1) { Fx *f = &x[0]; for (auto &q : x) if (q.type < 0) { f = &q; break; } *f = Fx(); f->type = type; f->b0 = b0; f->b1 = std::max(b1, b0 + .05); f->toEnd = toEnd; f->vel = vel; hits.fetch_add(1); lit[type & 7] = 1; }
  void note(const Ev &e, const Timeline &t) override { int ty = e.lane; double len = ty <= X_REVCRASH ? val[O_LENGTH] : ty == X_IMPACT || ty == X_DOWN ? 4 : ty == X_LASER ? .5 : 2; fire(ty, e.beat, e.beat + len, false, e.vel); }
  void silence() override { for (auto &f : x) if (f.b0 < offAt - 1e-6) f.out = true; }               // gone in 12 ms, but not what a new section opens with: that begins at this very beat
  void halt() override { for (auto &f : x) f.out = true; }          // Stop: what is still to come goes as well. It would begin in the silence, and as a section that stands never ends, neither would a riser on its way to that end
  void render(float *l, float *r, float *a, int n, const Timeline &t, int c) override {
    double bc = t.b[c], db = (t.b[c + 1] - t.b[c]) / std::max(1, std::min(CHUNK, t.frames - c * CHUNK)); float br = .4f + .85f * val[O_BRIGHT], tone = val[O_TONE], wt = val[O_WEIGHT], pr = val[O_PITCH]; float near = 1e9f; int nt = -1;
    for (auto &f : x) {
      if (f.type < 0) continue; if (f.toEnd) f.b1 = std::max(t.secEnd, f.b0 + .25);      // the section got longer or shorter: still lands on its end
      if (bc >= f.b1 + (f.type == X_IMPACT ? 4 : f.type >= X_SUBDROP ? .5 : 0)) { f.type = -1; continue; }
      if (f.out && (f.g <= 0 || bc < f.b0)) { f.type = -1; continue; } if (bc < f.b0 - 1e-9) continue; double T = f.b1 - f.b0; float dt = 1.f / sr; if (f.type <= X_REVCRASH && f.b1 - bc < near) { near = (float)(f.b1 - bc); nt = f.type; }
      float u0 = clampv((float)((bc - f.b0) / T), 0.f, 1.f), lp, bp, hp; double b = bc;
      switch (f.type) {                      // filters move once a chunk; the levels move every frame
        case X_RISER: f.f1.set(250 * std::pow(9500 * br / 250, u0), 1.6f, sr); f.f2.set(300 * std::pow(40.f, u0), .9f, sr); f.f3 = f.f3; break;
        case X_DOWN: f.f1.set(9000 * br * std::pow(200 / (9000 * br), u0), 1.4f, sr); f.f2.set(9000 * std::pow(.0333f, u0), .9f, sr); break;
        case X_REVCRASH: f.f1.set(3600, .8f, sr); f.f2.set(8800 * br, .9f, sr); break;
        case X_IMPACT: f.f1.set(2600, .7f, sr); f.f2.set(7200 * br, .8f, sr); break;
        case X_HORN: f.f1.set(1300, .6f, sr); break;
        case X_ROLL: f.f1.set(2600, .8f, sr); break;
        default: break;
      }
      for (int i = 0; i < n; i++, b += db) {
        float u = clampv((float)((b - f.b0) / T), 0.f, 1.f), nl = r1.bi(), nr = r2.bi(), yl = 0, yr = 0; f.t += dt;
        switch (f.type) {
          case X_RISER: case X_DOWN: {
            bool up = f.type == X_RISER; float fr = up ? 110 * std::exp2(pr * u / 12) : 880 * std::exp2(-2 * u), s = 0; static const float D[3] = {1, .9931f, 1.007f}; for (int k = 0; k < 3; k++) { float d = fr * D[k] * dt; f.p[k] += d; if (f.p[k] >= 1) f.p[k] -= 1; s += 2 * f.p[k] - 1 - blep(f.p[k], d); }
            f.f1.tick(nl, lp, bp, hp); float z = bp * f.f1.k * 2.2f; f.f2.tick(s / 3, lp, bp, hp); float tn = bp * f.f2.k * 1.6f, e = up ? u * u * std::pow(u, .2f) : std::pow(1 - u, 1.8f), m = ((1 - tone) * z + tone * tn) * e; if (up) m *= std::min(1.f, (1 - u) * (float)T / .02f); yl = m; f.ph += (m - f.ph) * .35f; yr = .85f * (2 * f.ph - m) + .15f * m; break; }
          case X_REVCRASH: { float e = std::exp(-(1 - u) * (float)(T / t.bps) / 1.1f) * std::min(1.f, (1 - u) * 60); f.f1.tick(nl, lp, bp, hp); yl = hp * .42f * e; f.f2.tick(nr, lp, bp, hp); yr = (bp + hp * .5f) * .42f * e; break; }
          case X_IMPACT: { float fr = 38 + 80 * std::exp(-f.t / .09f); f.p[0] += fr * dt; if (f.p[0] >= 1) f.p[0] -= 1; float bm = tanhq(std::sin(TAU * f.p[0]) * std::exp(-f.t / (.35f + .6f * wt)) * (1.5f + 2 * wt)) * .9f * (.6f + .6f * wt), ce = std::exp(-f.t / .9f) * .42f; f.f1.tick(nl, lp, bp, hp); float c1 = hp * ce; f.f2.tick(nr, lp, bp, hp); float c2 = (bp + hp) * ce, ck = f.t < .004f ? (1 - f.t / .004f) * .6f : 0, fo = clampv((float)(T + 4 - (b - f.b0)) * .5f, 0.f, 1.f); yl = (bm + c1 + ck) * fo; yr = (bm + c2 + ck) * fo; a[i] += (bm * .25f + c1) * .5f * f.vel; break; }
          case X_SUBDROP: { float fr = 60 * std::exp2(-1.2f * u); f.p[0] += fr * dt; if (f.p[0] >= 1) f.p[0] -= 1; yl = yr = tanhq(std::sin(TAU * f.p[0]) * std::exp(-u * 1.5f) * 1.8f) * .9f * std::min(1.f, (1 - u) * 12) * std::min(1.f, f.t * 400); break; }
          case X_LASER: { float fr = 2400 * std::pow(60.f / 2400, u); f.p[0] += fr * dt; if (f.p[0] >= 1) f.p[0] -= (int)f.p[0]; yl = yr = tanhq(2 * std::sin(TAU * f.p[0]) * std::exp(-u * 2.5f)) * .6f * std::min(1.f, (1 - u) * 20); a[i] += yl * .4f; break; }
          case X_HORN: { static const float ON[4] = {0, 1.5f, 3, 4.5f}; float st = (float)((b - f.b0) / STEP_BEATS), e = 0; for (int k = 0; k < 4; k++) { float len = k == 3 ? std::max(1.f, (float)(T / STEP_BEATS) - 4.5f) : .9f, q = st - ON[k]; if (q >= 0 && q < len) e = std::min(1.f, std::min(q * 12, (len - q) * 4)); } static const float D[4] = {415, 413.1f, 417.4f, 622.5f}; float s = 0; for (int k = 0; k < 4; k++) { float d = D[k] * dt; f.p[k] += d; if (f.p[k] >= 1) f.p[k] -= 1; s += 2 * f.p[k] - 1 - blep(f.p[k], d); } f.f1.tick(tanhq(s * .9f), lp, bp, hp); yl = yr = bp * f.f1.k * 1.1f * e; break; }
          case X_ROLL: {                     // quarters, eighths, sixteenths, then 32nds, always on the grid
            static const double SG[4] = {1, .5, .25, .125}; double g = SG[std::min(3, (int)(u * 4))], k = std::floor((b - t.org[c]) / g); if (b - k * g - t.org[c] < db && u < .995f) { float v = .35f + .65f * u; f.p[0] = f.p[1] = 0; f.d1.hit(v * .75f, .055f, sr); f.d2.hit(v * .55f, .034f, sr); f.e = 190 * std::exp2(pr * .3f * u / 12); }
            f.p[0] += f.e * dt; if (f.p[0] >= 1) f.p[0] -= 1; f.f1.tick(nl, lp, bp, hp); float nz = (bp * .9f + hp * .4f) * f.d1.tick(); yl = yr = tanhq((nz + std::sin(TAU * f.p[0]) * f.d2.tick()) * 1.3f) * .7f; a[i] += yl * .25f; break; }
        }
        if (f.out) f.g = std::max(0.f, f.g - dt / .012f); l[i] += yl * f.vel * f.g; r[i] += yr * f.vel * f.g;
      }
    }
    aux[0] = nt >= 0 ? near : -1; aux[1] = (float)nt;
  }
};

// ================================================================ LOOP: your own audio, cut on the grid
enum { L_PITCH = P_OWN, L_SNAP, L_DECAY, L_CUT, L_RES, L_DRIVE, L_REV, L_START, L_FIT };
inline const Spec SP_LOOP[] = {CH_COMMON(-6, .05f, .08f, .35f, 20),
  {"pitch", "Pitch", 'f', 0, -24, 24, "st", false, nullptr, -1, 0, -1, 0, "Every slice, up or down"},
  {"snap", "Snap", 'f', .1f, 0, 1, "%", false, nullptr, -1, 0, -1, 0, "Sharper starts"},
  {"decay", "Hold", 'f', 1, .05f, 1, "%", false, nullptr, -1, 0, -1, 0, "How much of each slice plays"},
  {"cutoff", "Cutoff", 'f', 16000, 80, 18000, "Hz", true, nullptr, M_BRIGHT, .2f, -1, 0, "The filter"},
  {"reso", "Resonance", 'f', .15f, 0, 1, "%", false, nullptr, M_TENSION, .15f, -1, 0, "How hard it sings"},
  {"drive", "Drive", 'f', 0, 0, 36, "dB", false, nullptr, M_DRIVE, .2f, -1, 0, "Tube drive"},
  {"reverse", "Reverse", 'f', 0, 0, 1, "%", false, nullptr, -1, 0, -1, 0, "The chance a slice plays backwards"},
  {"start", "Shift", 'i', 0, 0, 63, "steps", false, nullptr, -1, 0, -1, 0, "Start the loop later"},
  {"fit", "Tempo", 'e', 0, 0, 1, "", false, "Slice|Speed", -1, 0, -1, 0, "Slice keeps the pitch and cuts on the grid. Speed plays it faster or slower"}};
struct Loop : Head {
  std::atomic<Sample *> next{nullptr}, trash{nullptr}; Sample *s = nullptr; struct V { double pos = 0, inc = 0; float g = 0, tg = 0; int left = 0; float vel = 1; bool on = false; } v[4]; int vi = 0; MxFilter fl, fr; Over2 ol, orr; Rng rng{41}; void like(const Head &q) override { same(q, v, &rng + 1); }
  ~Loop() override { delete s; delete next.load(); delete trash.load(); }
  void note(const Ev &e, const Timeline &t) override {
    if (!s || s->l.empty()) return; V &o = v[vi]; o.tg = 0; vi = (vi + 1) & 3; V &n = v[vi]; int st = (((e.midi >= 0 ? e.midi : (int)e.deg) + (int)val[L_START]) % s->steps + s->steps) % s->steps; double sl = (double)s->l.size() / s->steps, rate = s->sr / sr * std::exp2((val[L_PITCH] + e.up) / 12) * (val[L_FIT] > .5f ? t.bps * 60 / s->bpm : 1); bool rev = rng.uni() < val[L_REV];
    double len = std::max(32.0, e.gate / t.bps * sr * val[L_DECAY]); n.pos = rev ? (st + 1) * sl - 1 : st * sl; n.inc = rev ? -rate : rate; n.g = 0; n.tg = 1; n.left = (int)len; n.vel = e.vel; n.on = true; aux[0] = (float)st; aux[1] = (float)s->steps; lastNote = st;
  }
  void silence() override { for (auto &x : v) x.tg = 0; }
  void release(int) override { silence(); }
  void render(float *l, float *r, float *a, int n, const Timeline &t, int c) override {
    if (c == 0) { if (!trash.load(std::memory_order_acquire)) { Sample *q = next.exchange(nullptr, std::memory_order_acq_rel); if (q) { for (auto &x : v) x.on = false; trash.store(s, std::memory_order_release); s = q; } } }
    if (!s) return; float k = 1.f / (.0018f * sr * (1.2f - val[L_SNAP])), drv = db2lin(val[L_DRIVE]), og = .15f / tanhq(.15f * drv); int N = (int)s->l.size();
    for (auto &x : v) {
      if (!x.on) continue;
      for (int i = 0; i < n; i++) {
        if (x.left > 0 && --x.left == 0) x.tg = 0; x.g = x.tg > x.g ? std::min(x.g + k, x.tg) : std::max(x.g - k, x.tg); if (x.tg == 0 && x.g <= 0) { x.on = false; break; }
        int p = (int)x.pos; float f = (float)(x.pos - p); if (p < 0 || p >= N) { p = ((p % N) + N) % N; } int p1 = p + 1 < N ? p + 1 : 0; l[i] += (s->l[p] + (s->l[p1] - s->l[p]) * f) * x.g * x.vel; r[i] += (s->r[p] + (s->r[p1] - s->r[p]) * f) * x.g * x.vel; x.pos += x.inc;
      }
    }
    fl.set(F_LP24, val[L_CUT], val[L_RES], sr); fr.set(F_LP24, val[L_CUT], val[L_RES], sr); bool cut = val[L_CUT] < 15500;
    for (int i = 0; i < n; i++) { if (cut) { l[i] = fl.tick(l[i]); r[i] = fr.tick(r[i]); } if (drv > 1.01f) { l[i] = ol.tick(l[i], [&](float x) { return tanhq(x * drv); }) * og; r[i] = orr.tick(r[i], [&](float x) { return tanhq(x * drv); }) * og; } }
  }
};

// ================================================================ AUDIO: clips placed on the song, like a track in Logic
enum { K_CUT = P_OWN, K_RES, K_DRIVE, K_CRUSH, K_WIDTH };
inline const Spec SP_TRACK[] = {CH_PLAIN(0, 0, 0, 0, 20),
  {"cutoff", "Cutoff", 'f', 18000, 80, 18000, "Hz", true, nullptr, -1, 0, -1, 0, "A low-pass. All the way up, it is out of the way"},
  {"reso", "Resonance", 'f', .1f, 0, 1, "%", false, nullptr, -1, 0, -1, 0, "How hard the filter sings"},
  {"drive", "Drive", 'f', 0, 0, 36, "dB", false, nullptr, -1, 0, -1, 0, "Tube drive. At 0 the clips are untouched"},
  {"crush", "Crush", 'f', 0, 0, 1, "%", false, nullptr, -1, 0, -1, 0, "Fewer bits, fewer samples"},
  {"width", "Width", 'f', 1, 0, 2, "%", false, nullptr, -1, 0, -1, 0, "Mono to extra wide"}};
// What an audio track is doing, heard as it plays: its kicks, its snares and its hats. With it a drum stem, or a whole song, lights whatever moves with the music the way a
// drum machine does. Four bands are listened to: the sub, the punch (a kick's knock and a snare's body), the crack and the air. A hit is a band that is suddenly much louder than it
// was a moment ago; which kind of hit, is what the hit added to the four in its first 14 ms. Low and dark is a kick, bright with a body is a snare, bright without one is a hat.
// So what it says comes 14 ms after the hit. Measured on drums that are known, and on a real drum stem (tests/nodes.cpp, "the drum ear")
struct HitEar {
  static constexpr int NB = 4; float sub[4] = {0, 0, 0, 0}, ph[2] = {0, 0}, pl[2] = {0, 0}, ch[2] = {0, 0}, cl[2] = {0, 0}, ah[2] = {0, 0}, s[NB] = {0, 0, 0, 0}, lag[NB] = {1e-9f, 1e-9f, 1e-9f, 1e-9f}, acc[NB] = {0, 0, 0, 0}, was[NB] = {0, 0, 0, 0}, most[3] = {0, 0, 0}, last[3] = {0, 0, 0};
  float kSub = 0, kPh = 0, kPl = 0, kCh = 0, kCl = 0, kAh = 0, ks[NB] = {0, 0, 0, 0}, kg[NB] = {0, 0, 0, 0}, fade = 1; int wait[NB] = {0, 0, 0, 0}, hold[3] = {0, 0, 0}, left = 0, span = 1; bool cand[NB] = {false, false, false, false};
  void init(float sr) { auto k = [&](float f) { return 1 - std::exp(-TAU * f / sr); }; kSub = k(90); kPh = k(110); kPl = k(420); kCh = k(900); kCl = k(5000); kAh = k(7000); const float ts[NB] = {.012f, .005f, .002f, .0015f}, tg[NB] = {.030f, .024f, .016f, .012f}; for (int b = 0; b < NB; b++) { ks[b] = 1 - std::exp(-1 / (ts[b] * sr)); kg[b] = 1 - std::exp(-1 / (tg[b] * sr)); } fade = std::exp(-1 / (6.f * sr)); }
  void run(const float *L, const float *R, int n, float sr, float *out) {            // out: how hard a kick, a snare and a hat started in these frames, 0 for not at all
    static const float LEAST[NB] = {3e-5f, 3e-5f, 1e-5f, 3e-6f}, W[NB] = {.060f, .060f, .050f, .040f}, HOLD[3] = {.080f, .080f, .040f}; out[0] = out[1] = out[2] = 0;
    for (int i = 0; i < n; i++) { const float x = .5f * (L[i] + R[i]); sub[0] += (x - sub[0]) * kSub; sub[1] += (sub[0] - sub[1]) * kSub; sub[2] += (sub[1] - sub[2]) * kSub; sub[3] += (sub[2] - sub[3]) * kSub;
      ph[0] += (x - ph[0]) * kPh; const float p1 = x - ph[0]; ph[1] += (p1 - ph[1]) * kPh; const float p2 = p1 - ph[1]; pl[0] += (p2 - pl[0]) * kPl; pl[1] += (pl[0] - pl[1]) * kPl;
      ch[0] += (x - ch[0]) * kCh; const float c1 = x - ch[0]; ch[1] += (c1 - ch[1]) * kCh; const float c2 = c1 - ch[1]; cl[0] += (c2 - cl[0]) * kCl; cl[1] += (cl[0] - cl[1]) * kCl;
      ah[0] += (x - ah[0]) * kAh; const float a1 = x - ah[0]; ah[1] += (a1 - ah[1]) * kAh; const float a2 = a1 - ah[1];
      const float e[NB] = {sub[3] * sub[3], pl[1] * pl[1], cl[1] * cl[1], a2 * a2}; for (int b = 0; b < NB; b++) { s[b] += (e[b] - s[b]) * ks[b]; lag[b] += (s[b] - lag[b]) * kg[b]; if (left > 0) acc[b] += e[b]; } }
    const float f = std::pow(fade, (float)n); for (int k = 0; k < 3; k++) { most[k] *= f; if (hold[k] > 0) hold[k] -= n; }
    for (int b = 0; b < NB; b++) { if (wait[b] > 0) wait[b] -= n; if (wait[b] <= 0 && s[b] > LEAST[b] && s[b] > lag[b] * 5) { cand[b] = true; wait[b] = (int)(W[b] * sr); if (left <= 0) { left = span = (int)(.014f * sr); for (int q = 0; q < NB; q++) { acc[q] = 0; was[q] = lag[q]; } } } }
    if (left > 0 && (left -= n) <= 0) { left = 0; for (int q = 0; q < NB; q++) acc[q] = std::max(0.f, acc[q] - was[q] * span);          /* what the hit added: what was still ringing from the one before is not part of it */
      const float S = cand[0] ? acc[0] : 0, P = acc[1], C = acc[2], A = acc[3], low = P + S, bright = C + 4 * A; int k; float E; if (bright < .5f * low) { k = 0; E = low; } else if (P > .18f * (C + A)) { k = 1; E = P + C + A; } else { k = 2; E = C + A; }
      for (auto &c : cand) c = false; const bool again = hold[k] > 0; if (E <= 0 || E < .03f * most[k] || (again && E < 4 * last[k])) return;          /* far too quiet to be one of those; or the same hit, still ringing */
      most[k] = std::max(most[k], E); last[k] = E; hold[k] = (int)(HOLD[k] * sr); out[k] = clampv(1 + .11f * std::log2(E / most[k]), .35f, 1.f); }
  }
};
struct Track : Head {
  ClipPlayer clips; Color col; HitEar ear; void init() override { clips.init(sr); ear.init(sr); } void like(const Head &q) override { auto &h = (const Track &)q; clips.like(h.clips); col = h.col; wEnd = h.wEnd; wg = h.wg; loan = h.loan; due = h.due; dueAt = h.dueAt; }
  bool fresh = false, drum = false; double wEnd = -1e30; float wg = 1; std::atomic<uint8_t> dealt{0}; std::atomic<float> kicked{0};     // fresh: its bars may be played with. drum: it is the drums (its name says so). wEnd: where the last piece it read ended. dealt: what is being done to the bar that is playing, for the picture. kicked: a kick was heard in it, for whatever breathes with the kick (engine.h)
  void beat(int b, float v, int f) { static const int LN[3] = {0, 1, 3}; if (v <= 0) return; if (!b) kicked.store(v, std::memory_order_relaxed); glow(LN[b], v, f); if (spy) spy->hit.push_back({f, b, v}); }          // a drum was heard in it, at frame f
  // One stretch of the song, with the bar it is in played the way the dice said: in pieces, each from where it is read instead, the gaps between them closed by the voices themselves
  void played(const Line &a, const Timeline &t) {
    const double bars = std::floor(a.sl / 4 + 1e-6); int f = a.f, left = a.n; double p = a.p; bool first = true; const float kg = 1 - std::exp(-1.f / (.002f * sr));
    while (left > 0) { const double rel = p - a.s0, bar = std::floor(rel / 4 + 1e-9), q = rel - bar * 4; Dealt d; if (rel >= -1e-9 && bar < bars) d = dealFor(t.fresh, freshKey(t.fresh, clips.cur && clips.cur->dice >= 0 ? clips.cur->dice : slot, a.s0, a.lap), (int)bar, (int)bars);
      if (d.kind != DL_NONE) { bool own = false; const double b0 = a.s0 + bar * 4, other = b0 + 4. * d.arg; if (!clips.covers(b0, b0 + 4, &own) || (d.kind == DL_HALF && own) || (d.kind == DL_SWAP && !clips.covers(other, other + 4))) d = Dealt(); }          /* only a bar the stem is in from its first beat to its last is played with, and only another such bar is played in its place: a gap stays a gap. And what goes at its own speed is not slowed (web/js/stems.js says the same) */
      dealt.store(d.kind, std::memory_order_relaxed);
      const Warp w = warpAt(d, std::max(0., q)); int m = (int)clampv(std::ceil((w.end - q) / a.bpf - 1e-6), 1., (double)left); const double src = a.s0 + bar * 4 + w.src, bpf = a.bpf * w.rate; Line l{f, m, d.kind == DL_NONE ? p : src, bpf, (first && a.cut) || std::fabs((d.kind == DL_NONE ? p : src) - wEnd) > 2.5 * a.bpf, a.s0, a.sl, a.lap, a.song, a.own};
      clips.run(&L[f], &R[f], l); wEnd = l.p + m * bpf; if (w.gain < 1 || wg < .9999f) for (int i = f; i < f + m; i++) { wg += (w.gain - wg) * kg; L[i] *= wg; R[i] *= wg; } else wg = 1; f += m; left -= m; p += m * a.bpf; first = false; }
  }
  // A part of the song somebody laid a hand on: it plays here instead of what stands on the line, round and round, until it is let go. The clock says where in it we are, so it is in time whenever it comes. due: what is to come, from the beat dueAt on
  // ask: 1 from the beat `at` on, and `in` beats into that part by then; 0 it is let go there; 2 what is on its way stays away; 3 everything is let go now, for the parts of the song are not where they were, or it stands still. told: for the picture, which part it is (where it begins on the line, plus one), which is coming (-1: its own again), and how far into it we are
  struct Loan { bool on = false; double src = 0, len = 4, at = 0; } loan, due; double dueAt = 1e30; bool lined = false; /* lined: it waits for a line, or for a new phrase before that */ void sooner(double at) { if (lined && dueAt < 1e29 && dueAt > at) dueAt = due.at = at; } void ask(int on, double src, double len, double at, double in = 0) { lined = false; if (on == 3) { due = Loan(); dueAt = loan.on ? -1e30 : 1e30; } else if (on == 2 || (!on && !loan.on)) dueAt = 1e30; else { due = {on != 0, src, std::max(1., len), at - in}; dueAt = at; } told(); }
  void told(double b = -1) { const bool gone = dueAt < -1e29; aux[2] = loan.on && !gone ? (float)loan.src + 1 : 0; aux[3] = gone || dueAt > 1e29 ? 0 : due.on ? (float)due.src + 1 : -1; if (b >= 0) aux[4] = loan.on && !gone ? (float)std::fmod(std::max(0., b - loan.at) + 1e-9, loan.len) : 0; }
  template <class F> void lent(const Line &a, const Timeline &t, const F &go) {          // go: whoever plays it
    int f = a.f, left = a.n; double b = t.beatAt(a.f), p = a.p; while (left > 0) { if (b >= dueAt - 1e-9) { loan = due; dueAt = 1e30; } const double x = loan.on ? std::fmod(std::max(0., b - loan.at) + 1e-9, loan.len) : 0, end = std::min(dueAt, loan.on ? b + loan.len - x : 1e30), src = loan.on ? loan.src + x : p; const int m = (int)clampv(std::ceil((end - b) / a.bpf - 1e-6), 1., (double)left);
      go(Line{f, m, src, a.bpf, std::fabs(src - wEnd) > 2.5 * a.bpf, a.s0, 0, a.lap, a.song, a.own}); wEnd = src + m * a.bpf; f += m; left -= m; b += m * a.bpf; p += m * a.bpf; }
  }
  Thing *take(Thing *n, double p, double bpf, double moved) override { return clips.take((ClipSet *)n, p, bpf, moved); } Thing *retired() override { return clips.retired(); }
  const Feed *in = nullptr; bool taped = false; float tapeG = 1;          // in: what somebody sings at this moment and wants to hear on this track. taped: it is being recorded, and what lies on the track is silent meanwhile
  void run(const Timeline &t) override {
    std::fill(L.begin(), L.begin() + t.frames, 0.f); std::fill(R.begin(), R.begin() + t.frames, 0.f); std::fill(A.begin(), A.begin() + t.frames, 0.f); int q = 0;
    for (int c = 0; c < t.chunks; c++) { int f = c * CHUNK, n = std::min(CHUNK, t.frames - f); settle(t, c); while (q < t.lines && t.line[q].f < f + n) { const Line &a = t.line[q++]; if (a.p < 1e9 && a.bpf > 0 && (loan.on || dueAt < t.beatAt(a.f) + a.n * a.bpf)) { lent(a, t, [&](const Line &l) { clips.run(&L[l.f], &R[l.f], l); }); dealt.store(0, std::memory_order_relaxed); wg = 1; } else if (fresh && t.fresh.any() && a.p < 1e9 && a.sl > 0) played(a, t); else { clips.run(&L[a.f], &R[a.f], a); wEnd = a.p + a.n * a.bpf; dealt.store(0, std::memory_order_relaxed); if (wg < .9999f) { const float kg = 1 - std::exp(-1.f / (.03f * sr)); for (int i = a.f; i < a.f + a.n; i++) { wg += (1 - wg) * kg; L[i] *= wg; R[i] *= wg; } } else wg = 1; } }          /* left in the middle of a rest: what was held down comes back gently, not at once */ if (taped || tapeG < .9999f) { const float kg = 1 - std::exp(-1.f / (.004f * sr)); for (int i = f; i < f + n; i++) { tapeG += ((taped ? 0.f : 1.f) - tapeG) * kg; L[i] *= tapeG; R[i] *= tapeG; } } else tapeG = 1; if (in) for (int i = f; i < f + n; i++) { L[i] += in->L[(size_t)i]; R[i] += in->R[(size_t)i]; } { float o[3]; ear.run(&L[f], &R[f], n, sr, o); for (int b = 0; b < 3; b++) beat(b, o[b], f); } col.run(&L[f], &R[f], n, val[K_CUT], val[K_RES], val[K_DRIVE], val[K_CRUSH], sr); float w = val[K_WIDTH]; if (std::fabs(w - 1) > .001f) for (int i = f; i < f + n; i++) { float m = .5f * (L[i] + R[i]), s = .5f * (L[i] - R[i]) * w; L[i] = m + s; R[i] = m - s; } }
    aux[0] = (float)clips.under; aux[1] = (float)dealt.load(std::memory_order_relaxed); told(t.b[t.chunks]);
  }
};

// ================================================================ MAW: the sampler. Eight pads, each a piece of a file
enum { W_PITCH = P_OWN, W_START, W_HOLD, W_CUT, W_RES, W_DRIVE, W_CRUSH, W_REV };
inline const Spec SP_MAW[] = {CH_COMMON(-4, 0, 0, 0, 20),
  {"pitch", "Pitch", 'f', 0, -24, 24, "st", false, nullptr, -1, 0, -1, 0, "Every pad, up or down"},
  {"start", "Start", 'f', 0, 0, .95f, "%", false, nullptr, -1, 0, -1, 0, "How far into its piece each hit begins. Put a cable on it"},
  {"hold", "Hold", 'f', 1, .02f, 1, "%", false, nullptr, -1, 0, -1, 0, "How much of its piece each hit plays"},
  {"cutoff", "Cutoff", 'f', 18000, 80, 18000, "Hz", true, nullptr, M_BRIGHT, .1f, -1, 0, "The filter"},
  {"reso", "Resonance", 'f', .15f, 0, 1, "%", false, nullptr, M_TENSION, .12f, -1, 0, "How hard it sings"},
  {"drive", "Drive", 'f', 0, 0, 36, "dB", false, nullptr, M_DRIVE, .1f, -1, 0, "Tube drive"},
  {"crush", "Crush", 'f', 0, 0, 1, "%", false, nullptr, -1, 0, -1, 0, "Fewer bits, fewer samples"},
  {"reverse", "Reverse", 'f', 0, 0, 1, "%", false, nullptr, -1, 0, -1, 0, "The chance a hit plays backwards"}};
struct Maw : Head {
  PadPlayer pads; Color col; Rng rng{43}; double bps = 2.9; void init() override { pads.init(sr); } void like(const Head &q) override { auto &h = (const Maw &)q; pads.like(h.pads); col = h.col; rng = h.rng; }
  Thing *take(Thing *n, double, double, double) override { return pads.take((PadSet *)n); } Thing *retired() override { return pads.retired(); } int group(int l) const override { return pads.cur ? pads.cur->p[l & 7].choke : 0; } uint8_t plain() const override { return 255; } void halt() override { pads.cutAll(bps, true); }
  double lasts(const Ev &e) const override { const double b = pads.beats(e.lane, e); if (!pads.cur) return b; const Pad &p = pads.cur->p[e.lane & 7]; if (!p.s || p.mode == PD_ROUND || b <= 0) return b; const double n = pads.span(p, val[W_START]) * val[W_HOLD]; return std::min(b, p.sync == SY_OFF ? n / sr * bps : n / p.spb); }
  // a pad that knows which note it is follows the key of the song, by the shortest way
  int tune(int l, int root) const { const int k = pads.cur ? pads.cur->p[l].key : -1; return k < 0 ? 0 : ((root - k) % 12 + 18) % 12 - 6; }
  void note(const Ev &e, const Timeline &t) override { int l = e.lane & 7; pads.hit(l, e, val[W_PITCH] + (float)(degToSemis(t.scale, e.deg) + tune(l, t.root) + e.up), val[W_START], val[W_HOLD], val[W_REV] > .001f && rng.uni() < val[W_REV], t.bps, e.late); lastNote = l; }
  void silence() override { pads.cutAll(bps); } void release(int m) override { pads.letGo(m & 7); } void kill(int m) override { pads.kill(m & 7); }
  void render(float *l, float *r, float *a, int n, const Timeline &t, int c) override {
    int f = (int)(l - L.data()), m = std::min(CHUNK, t.frames - c * CHUNK); double bpf = (t.b[c + 1] - t.b[c]) / m; bps = t.bps; pads.run(l, r, n, bpf, t.b[c] + (f - c * CHUNK) * bpf); col.run(l, r, n, val[W_CUT], val[W_RES], val[W_DRIVE], val[W_CRUSH], sr); for (int j = 0; j < LANES; j++) aux[j] = pads.at[j];
  }
};

// ================================================================ NERVE: the things that move other things
#define CH_SOURCES "LFO 1|LFO 2|Climb|Sample & hold|Drift|Kick|LFO 3|Follower"
enum { N_R1 = P_OWN, N_S1, N_R2, N_S2, N_RH, N_RD, N_KREL, N_R3, N_S3, N_FOL, N_FREL };
inline const Spec SP_NERVE[] = {CH_COMMON(-60, 0, 0, 0, 20),
  {"r1", "LFO 1 Rate", 'e', R_2B, 0, NRATES - 1, "", false, CH_RATES, -1, 0, -1, 0, "Counted from the bar"},
  {"s1", "LFO 1 Shape", 'e', S_SINE, 0, 5, "", false, CH_SHAPES, -1, 0, -1, 0, ""},
  {"r2", "LFO 2 Rate", 'e', R_8D, 0, NRATES - 1, "", false, CH_RATES, -1, 0, -1, 0, "Counted from the bar"},
  {"s2", "LFO 2 Shape", 'e', S_TRI, 0, 5, "", false, CH_SHAPES, -1, 0, -1, 0, ""},
  {"rh", "Hold Rate", 'e', R_8, 0, NRATES - 1, "", false, CH_RATES, -1, 0, -1, 0, "How often it picks a new value"},
  {"rd", "Drift Rate", 'e', R_4B, 0, NRATES - 1, "", false, CH_RATES, -1, 0, -1, 0, "How slowly it wanders"},
  {"krel", "Kick Release", 'f', .6f, .1f, 2, "beats", true, nullptr, -1, 0, -1, 0, "How long the kick's push lasts"},
  {"r3", "LFO 3 Rate", 'e', R_4B, 0, NRATES - 1, "", false, CH_RATES, -1, 0, -1, 0, "Counted from the bar"},
  {"s3", "LFO 3 Shape", 'e', S_SINE, 0, 5, "", false, CH_SHAPES, -1, 0, -1, 0, ""},
  {"follow", "Follows", 'i', 0, 0, USERHEADS - 1, "track", false, nullptr, -1, 0, -1, 0, "The track whose loudness the follower follows"},
  {"frel", "Follower Release", 'f', .15f, .01f, 2, "s", true, nullptr, -1, 0, -1, 0, "How slowly it comes down again"}};
struct Nerve : Head { void run(const Timeline &t) override { for (int c = 0; c < t.chunks; c++) settle(t, c); } };

}  // namespace ch
#include "beasts.h"
#include "leviathan.h"
#include "brontes_head.h"
namespace ch {

// ================================================================ the fixed heads: echo, space, glitch, out
enum { E_LEFT = 1, E_RIGHT, E_FEED, E_CROSS, E_LOW, E_HIGH, E_WOW, E_FLUT, E_SAT, E_DUCK, E_SPACE };
inline const Spec SP_ECHO[] = {
  {"level", "Level", 'f', 0, -60, 6, "dB", false, nullptr, -1, 0, -1, 0, "How loud the echoes are"},
  {"left", "Left", 'e', R_8D, R_2, NRATES - 1, "", false, CH_RATES, -1, 0, -1, 0, "In notes, so it follows the tempo"},
  {"right", "Right", 'e', R_4, R_2, NRATES - 1, "", false, CH_RATES, -1, 0, -1, 0, "In notes, so it follows the tempo"},
  {"feedback", "Feedback", 'f', .46f, 0, .95f, "%", false, nullptr, M_SPACE, .15f, M_TENSION, .08f, "How many times it repeats"},
  {"cross", "Ping-pong", 'f', .7f, 0, 1, "%", false, nullptr, -1, 0, -1, 0, "Feeds each side into the other"},
  {"low", "Low Cut", 'f', 220, 20, 2000, "Hz", true, nullptr, -1, 0, -1, 0, "Keeps the low end clear"},
  {"high", "High Cut", 'f', 4800, 600, 18000, "Hz", true, nullptr, M_BRIGHT, .15f, -1, 0, "Echoes get darker"},
  {"wow", "Wow", 'f', .25f, 0, 1, "%", false, nullptr, M_TENSION, .2f, -1, 0, "Slow tape wobble"},
  {"flutter", "Flutter", 'f', .15f, 0, 1, "%", false, nullptr, -1, 0, -1, 0, "Fast tape wobble"},
  {"sat", "Saturation", 'f', .3f, 0, 1, "%", false, nullptr, M_DRIVE, .2f, -1, 0, "Warm tape"},
  {"duck", "Duck", 'f', .45f, 0, 1, "%", false, nullptr, -1, 0, -1, 0, "How far it dips under each kick, or under a track it listens to"},
  {"space", "To Space", 'f', .25f, 0, 1, "%", false, nullptr, M_SPACE, .15f, -1, 0, "Echoes into the reverb"}};
enum { V_ROOM = 1, V_DECAY, V_SIZE, V_DAMP, V_PRE, V_LOW, V_HIGH, V_WIDTH, V_DUCK };
inline const Spec SP_SPACE[] = {
  {"level", "Level", 'f', -1, -60, 6, "dB", false, nullptr, -1, 0, -1, 0, "How loud the space is"},
  {"room", "Space", 'e', 2, 0, 5, "", false, CH_ROOMS, -1, 0, -1, 0, "Mixxer's six spaces"},
  {"decay", "Decay", 'f', 2.6f, .2f, 9, "s", true, nullptr, -1, 0, -1, 0, "How long it rings"},
  {"size", "Size", 'f', .7f, 0, 1, "%", false, nullptr, -1, 0, -1, 0, "How far the walls are"},
  {"damp", "Damping", 'f', .5f, 0, 1, "%", false, nullptr, -1, 0, -1, 0, "How much faster the highs die"},
  {"pre", "Pre-delay", 'f', 22, 0, 200, "ms", false, nullptr, -1, 0, -1, 0, "The gap before the room answers"},
  {"low", "Low Cut", 'f', 170, 20, 1000, "Hz", true, nullptr, -1, 0, -1, 0, "Keeps the low end clear"},
  {"high", "High Cut", 'f', 7600, 1000, 18000, "Hz", true, nullptr, -1, 0, -1, 0, "How bright the room is"},
  {"width", "Width", 'f', 1.1f, 0, 1.5f, "%", false, nullptr, -1, 0, -1, 0, "Narrow or wide"},
  {"duck", "Duck", 'f', .5f, 0, 1, "%", false, nullptr, -1, 0, -1, 0, "How far it dips under each kick, or under a track it listens to"}};
#define CH_GLITCH "Stutter|Roll|Tape stop|Reverse|Half-time|Gate|Crush|Sweep|Scratch|Rewind"
enum Glx { G_STUT, G_ROLL, G_STOP, G_REV, G_HALF, G_GATE, G_CRUSH, G_SWEEP, G_SCRATCH, G_REWIND, NGLX };
enum { G_SLICE = 1, G_RISE, G_STOPLEN, G_PATTERN, G_BITS, G_CUT, G_AUTO };
inline const Spec SP_GLITCH[] = {
  {"level", "Level", 'f', 0, -60, 6, "dB", false, nullptr, -1, 0, -1, 0, ""},
  {"slice", "Slice", 'e', R_16, R_4, NRATES - 1, "", false, CH_RATES, -1, 0, -1, 0, "How long a stutter or the first roll slice is"},
  {"rise", "Pitch Rise", 'f', 0, -12, 24, "st", false, nullptr, -1, 0, -1, 0, "Rolls climb as they speed up"},
  {"stop", "Stop Length", 'f', 1, .25f, 8, "beats", true, nullptr, -1, 0, -1, 0, "How long the record takes to stop"},
  {"pattern", "Gate Pattern", 'e', 0, 0, 6, "", false, CH_GATES, -1, 0, -1, 0, "Mixxer's Trance Gate patterns"},
  {"bits", "Bits", 'f', 6, 2, 14, "bit", false, nullptr, -1, 0, -1, 0, "For Crush"},
  {"cut", "Sweep", 'f', 420, 60, 8000, "Hz", true, nullptr, -1, 0, -1, 0, "Where the low-pass closes to"},
  {"auto", "Fills by itself", 'b', 1, 0, 1, "", false, nullptr, -1, 0, -1, 0, "Plays the hand-off at the end of a section"}};
enum { M_PUSH = 1, M_GLUE, M_LOW, M_HIGH, M_WIDTH, M_MONO, M_SAT, M_CEIL, M_VOL };
inline const Spec SP_OUT[] = {
  {"level", "Level", 'f', 0, -24, 6, "dB", false, nullptr, -1, 0, -1, 0, "The mix before the limiter"},
  {"push", "Push", 'f', 2.6f, 0, 18, "dB", false, nullptr, M_ENERGY, .13f, -1, 0, "How hard it hits the limiter"},
  {"glue", "Glue", 'f', .4f, 0, 1, "%", false, nullptr, -1, 0, -1, 0, "A slow compressor across everything"},
  {"low", "Low Shelf", 'f', 0, -9, 9, "dB", false, nullptr, M_WEIGHT, .16f, -1, 0, "Under 90 Hz"},
  {"high", "High Shelf", 'f', -3, -9, 9, "dB", false, nullptr, M_BRIGHT, .16f, -1, 0, "Over 7 kHz"},
  {"width", "Width", 'f', 1.08f, 0, 2, "%", false, nullptr, -1, 0, -1, 0, "Mono to extra wide"},
  {"mono", "Mono Bass", 'f', 130, 0, 400, "Hz", false, nullptr, -1, 0, -1, 0, "Everything below this is centered"},
  {"sat", "Warmth", 'f', .25f, 0, 1, "%", false, nullptr, M_DRIVE, .15f, -1, 0, "Tape on the way out"},
  {"ceiling", "Ceiling", 'f', -.6f, -12, 0, "dB", false, nullptr, -1, 0, -1, 0, "Nothing passes this"},
  {"volume", "Volume", 'f', -4, -60, 0, "dB", false, nullptr, -1, 0, -1, 0, "Your speakers only. Recordings ignore it"}};
inline const Spec SP_GROUP[] = {CH_PLAIN(0, 0, 0, 0, 20)};                       // tracks that play into one fader
inline const Spec SP_BUS[] = {CH_PLAIN(0, 0, 0, 0, 20)};                         // what is sent to A or to B, through the devices on it
struct Fixed : Head { float then[MAXCH][16]; void run(const Timeline &t) override { for (int c = 0; c < t.chunks; c++) { settle(t, c); if (rider.on) std::copy(val, val + np, then[c]); } } };          // then: its knobs in every chunk of this buffer, if a lane turns one
static_assert(sizeof SP_ECHO <= 16 * sizeof(Spec) && sizeof SP_SPACE <= 16 * sizeof(Spec) && sizeof SP_GLITCH <= 16 * sizeof(Spec) && sizeof SP_OUT <= 16 * sizeof(Spec) && sizeof SP_BUS <= 16 * sizeof(Spec) && sizeof SP_GROUP <= 16 * sizeof(Spec));

struct TypeInfo { int type; const char *name, *title, *what; const Spec *spec; int np; int group; };   // group: 0 drums, 1 bass, 2 music, 3 other
inline const TypeInfo *typeInfo(int t) {
#define CH_T(id, nm, ti, wh, sp, gr) {id, nm, ti, wh, sp, (int)(sizeof(sp) / sizeof(Spec)), gr}
  static const TypeInfo T[] = {
      CH_T(T_HAMMER, "hammer", "HAMMER", "Drums", SP_HAMMER, 0), {T_LEVIATHAN, "leviathan", "LEVIATHAN", "Wavetable synth", leviSpec().data(), (int)leviSpec().size(), 1}, CH_T(T_SERPENT, "serpent", "SERPENT", "Bass", SP_SERPENT, 1), CH_T(T_CLAW, "claw", "CLAW", "Lead and arps", SP_CLAW, 2),
      CH_T(T_HOLLOW, "hollow", "HOLLOW", "Pads and chords", SP_HOLLOW, 2), CH_T(T_BREATH, "breath", "BREATH", "Air and noise", SP_BREATH, 3), CH_T(T_OMEN, "omen", "OMEN", "Risers and impacts", SP_OMEN, 3),
      CH_T(T_LOOP, "loop", "LOOP", "One loop, cut by steps", SP_LOOP, 2), CH_T(T_TRACK, "track", "AUDIO", "Clips on the timeline", SP_TRACK, 2), CH_T(T_MAW, "maw", "MAW", "Sampler, eight pads", SP_MAW, 2), CH_T(T_NERVE, "nerve", "NERVE", "Moves other knobs", SP_NERVE, 3),
      CH_T(T_BEHEMOTH, "behemoth", "BEHEMOTH", "Wavetable wobble bass", SP_BEHEMOTH, 1), CH_T(T_BASILISK, "basilisk", "BASILISK", "FM growls and talking basses", SP_BASILISK, 1), CH_T(T_HARPY, "harpy", "HARPY", "Supersaws and hoovers", SP_HARPY, 2), CH_T(T_ECHO, "echo", "ECHO", "Tape and stereo delay", SP_ECHO, 3),
      CH_T(T_SPACE, "space", "SPACE", "Convolution reverb", SP_SPACE, 3), CH_T(T_GLITCH, "glitch", "GLITCH", "Plays the whole mix", SP_GLITCH, 3), CH_T(T_OUT, "out", "OUT", "Glue, limiter, speakers", SP_OUT, 3), CH_T(T_GROUP, "group", "GROUP", "Tracks under one fader", SP_GROUP, 3), CH_T(T_A, "a", "A", "A bus with devices of its own", SP_BUS, 3), CH_T(T_B, "b", "B", "A bus with devices of its own", SP_BUS, 3)};
#undef CH_T
  for (auto &i : T) if (i.type == t) return &i;
  return nullptr;
}
inline Head *makeHead(int type, float sr) {
  const TypeInfo *i = typeInfo(type); if (!i) return nullptr; Head *h = nullptr;
  switch (type) { case T_HAMMER: h = new Brontes; break; case T_LEVIATHAN: h = new Leviathan; break; case T_SERPENT: h = new Serpent; break; case T_CLAW: h = new Claw; break; case T_HOLLOW: h = new Hollow; break; case T_BREATH: h = new Breath; break; case T_OMEN: h = new Omen; break; case T_LOOP: h = new Loop; break; case T_TRACK: h = new Track; break; case T_MAW: h = new Maw; break; case T_NERVE: h = new Nerve; break; case T_BEHEMOTH: h = new Behemoth; break; case T_BASILISK: h = new Basilisk; break; case T_HARPY: h = new Harpy; break; default: h = new Fixed; }
  h->setup(type, i->spec, i->np, sr); return h;
}

}  // namespace ch
