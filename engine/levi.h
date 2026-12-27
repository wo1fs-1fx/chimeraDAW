// LEVIATHAN's voice and everything behind it: two tables of waves with up to sixteen copies each, a sub, a hiss, two filters, a drive, a gate, Tone, Width, and 32 rows by which anything moves anything else.
// It knows neither the app nor the thin head round it (engine/leviathan.h). It is handed a sound (Deep, engine/deep.h), where the knobs stand, notes with their age and their dice, and the beat, and gives back sound. What it can do for others, and where the app has every argument from, stands in engine/levi.seam.h.
//
//   A, B: table, copies ── Body From ─┬─ FILTER 1 ── DRIVE ── FILTER 2 ── (Body) ── level ── sum of the notes ── half-band ── Tone ── Bite, Squeeze, Chorus, Room ── (Body) ── Width ─┬─ Evened By ── the track
//   hiss ─────────────────────────────┘                                                                                                                                                │
//   sub ── straight out, or into the drive ────────────────────────────────────────────────────────────────────────────────────────────────────────────────────────────────────────────┘
//
// Nothing in here counts along. At every eighth frame each voice asks where everything stands (`where`): a formula of the beat and of the age of the note. Then it goes there in a straight line (`step`). So a note sounds the same after a jump into its middle, in every round of a section, in a bounce, in a frozen track and in any buffer.
// Some things do remember: filters and combs, the last sample before a drive, the half-band, what Width has heard, and phases, which are the sum of a pitch that moves. A note that is taken up in its middle plays its last 20 ms in silence first (`start`), and has them.
// And when something leaps (a slide to another note, another length for an LFO, a new section, a sound that is changed while it plays), what lay between the old place and the new one is let go with half a cosine. There is one such rest for a whole voice (`Rest`), and nothing else smooths what a voice asks for.
#pragma once
#include <cstdlib>
#include <type_traits>
#include "curves.h"
#include "filters2.h"
#include "levi.seam.h"
#include "smalls.h"
#include "tables.h"
#include "warps2.h"

namespace ch::levi {

// ================================================================ what stands. All that like() carries over to a twin: plain numbers, not a pointer among them
struct LeviStands {
  static constexpr int PLACES = 16, FAN = 16, SPAN = 32, MOST = 2 * EVERY;          // notes that may sound, ring and cross at once; copies of one oscillator; the frames of a chunk; the samples of a voice from one control point to the next
  enum : int { AMP, LOW };                                             // the first six ids are the track's own values and never get in here. Two of those places hold what isn't in the list: how loud a voice is by its envelope and its velocity, and the same for its sub

  // Where everything in one voice stands at one control point
  struct At {
    float is[IDS], by[BYS], far[4], len[4];                            // every value with all that moves it, as the way of its knob, but a level as what the sound is multiplied by. The sixteen sources. How far each LFO moves things just now: its Reach times its Rise. How many beats its turn takes, -1 if it runs in hertz, 0 if nobody asks
    Starts starts[3]; double high[3], hz[3], up; Knobs knobs[2]; float key, level, low, hiss, drive, from, gate;          // when A, B and the sub begin anew; how high they are, as MIDI numbers and in Hz; how many octaves the note is over the root; the two filters. How high the note is with all that bends it; how loud the voice, its sub and its hiss; Drive in dB; Body From and Gate From in Hz
  };
  // What is left of a leap, for all values of a voice at once
  struct Rest {
    float by[IDS] = {}; double t = 1, over = 0;
    void leap(const float *was, const float *now, double seconds);      // from where they stood (with what was left of an earlier leap) to where they belong
    void onto(float *is, double seconds) { if (t >= over) return; t += seconds; if (t >= over) return; const float w = .5f + .5f * std::cos((float)(3.14159265358979 * t / over)); for (int i = 0; i < IDS; i++) is[i] += by[i] * w; }          // the next control point, so many seconds later
  };
  struct Goes : Ease { float to = 0; void stand(float v) { Ease::stand(to = v); } float go(float v, double seconds) { if (v != to) { leap(v, .010); to = v; } return Ease::go(v, seconds); } };          // one number that nobody moves but a hand: when it is another one, it goes over in 10 ms
  // How the copies of a wave stand beside each other: how much faster than the note each one goes, how loud it is on either side, and for which Detune, Blend, Wide and Pan that was reckoned
  struct Fan { double tune[FAN]; float left[FAN], right[FAN], of[4]; };
  struct Wave { int n = 0, copy = 0; double phase[FAN] = {}, old[FAN] = {}; Fan fan = {}; Restart again; };          // A, B, or the sub, which needs only the first phase. old: where the wave is that is just leaving, for as long as `again` is on
  // A note, and what a voice that takes it over has to know of it
  struct Played {
    float key = 60, vel = 1; double nb = 0, end = 0; uint32_t seed = 0, born = 0; int rate = -1; bool hand = false;          // nb: the beat it began at; end: the one at which it is let go. born: the how manieth it was. hand: a key somebody holds
    Since now, more, off = NEVER_YET; Slide slide;                      // how old it is; how much older its envelopes are, if they went on through a slide; when it was let go, by the clock of the envelopes; where its pitch came from
  };
  struct Voice : Played {
    bool on = false, waits = false, capped = false; uint8_t combs = 0; int set = 0, move = -1; float goal = 1, leap = 0;          // waits: a jump landed in its middle, and its turn to begin hasn't come yet. capped: it got fewer copies than the sound asks for. combs: which of its filters are some. set: the sound it reads. move: in so many frames it goes over to the other one. goal: 1, or 0 if it is on its way out. leap: in the next stretch things may stand elsewhere, and go there in so many seconds
    float still[IDS] = {}, glide = 0; Envelope env[3], low; Rest rest; Ease fade; At at = {};          // still: what a note takes along when it begins, as ways of knobs; out of it come the seconds of its slide, its envelopes, and the one of its sub
    Wave wave[3]; Bent bent[2]; Warp warp[2]; Later later[2]; Filter filter[2]; Drive drive[3]; Under under[2]; Gate gate; float dark[2] = {0, 0}, last[3] = {0, 0, 0}; int64_t tick = 0;          // dark: the low part of the hiss. last: the last sample it gave, left, right and sub. tick: how many samples of its hiss are over
  };

  Voice voice[PLACES]; int newest = 0; uint32_t born = 0;              // newest: the note that counts for everything there is only once
  Note queue[32]; int queued = 0;                                      // notes that begin with the next run: only then is it known where the knobs stand
  uint32_t kind[2] = {0, 0}; int cur = 0; bool bare = true;            // two sounds can be on at once: what kind they are, and which of them a new note gets. bare: none is
  float from[DEEP0] = {}, to[DEEP0] = {}, stood[DEEP0] = {}, kept[DEEP0] = {}; bool fresh = false, snap = false;          // the knobs: where they stood when this chunk began, where they go in it, where they are now; and where they stood for the sound that is leaving. fresh: another sound of the same kind has come. snap: it brought its knobs along, and they stand at once
  Clock time; bool awake = false, ran = false; int quiet = 0;           // the clock of the last run. awake: something sounds. ran: in this chunk a voice has already played in advance. quiet: for so many frames nothing could be heard
  float sh[IDS] = {}, by[BYS] = {}, far[4] = {}, leap = 0; Rest rest;   // the values there is only one of, as in a voice, and where the sources of the newest note stand for them
  Goes even, behind; Ease open, ring; float gain = 1, ringing = 1;      // Evened By, as the way of its value; how much of Body shuts behind the effects and not in the voices; how open it is there; after Stop all of it fades. gain, ringing: where the first and the last stood, as what the sound is multiplied by
  Half half; Tone tone; Smalls small; Gate gate; float res[3] = {0, 0, 0}, out[2] = {0, 0}, tail[2] = {0, 0}, peak[2] = {0, 0};          // res: the last sample of a voice that had to make room at once, fading by itself; tail: the same of everything, out being the last there was. peak: the loudest sample of this buffer, of the sub and of everything else
  struct Sides { TwoPole high; Ease late; float dark = 0, keep = 1, made = 0, under = 0; uint32_t w = 0; bool fresh = true; } sides;          // Width: how late its tap is, in frames; the low part of what it hears; how much stays of the width that is there, how much is made, and how much of that lies under 900 Hz
};
static_assert(std::is_trivially_copyable_v<LeviStands>);

namespace way {                                                        // small lists only this file needs
constexpr int part(int id) { for (int r : REACH_OF) if (id == r) return 0; const int a = areaOf(id); return a >= AR_L1 && a <= AR_L4 ? 1 : id == SUSTAIN || id == E2_SUSTAIN || id == E3_SUSTAIN ? 2 : 3; }
inline constexpr std::array<uint8_t, IDS> PART = [] { std::array<uint8_t, IDS> p{}; for (int i = 6; i < IDS; i++) p[(size_t)i] = (uint8_t)part(i); return p; }();          // the order in which rows have to be counted: how far the LFOs reach, what they run by, where the envelopes stay, everything else
constexpr bool high(int id) { return id == PITCH || id == TUNEA || id == TUNEB; } constexpr bool noted(int id) { return id >= 6 && val(id).move == NOTE; } constexpr int NOTEDS = [] { int n = 0; for (int i = 6; i < IDS; i++) n += noted(i); return n; }();
inline constexpr std::array<uint8_t, NOTEDS> NOTED = [] { std::array<uint8_t, NOTEDS> a{}; int n = 0; for (int i = 6; i < IDS; i++) if (noted(i)) a[(size_t)n++] = (uint8_t)i; return a; }();          // what a note takes along when it begins
inline constexpr std::array<float, IDS> GLIDES = [] { std::array<float, IDS> g{}; g[LeviStands::AMP] = g[LeviStands::LOW] = 1; for (int i = 6; i < IDS; i++) { const int a = areaOf(i); g[(size_t)i] = i == S_BEND || i == X1_ON || i == X2_ON || i == X3_ON || i == X4_ON || i == X5_ON || (val(i).kind == 'f' && PART[(size_t)i] == 3 && !noted(i) && a != AR_MACROS && !(a >= AR_E1 && a <= AR_E3)); } return g; }();          // 1: when it leaps it goes over. Numbers, and switches that are only a number too. A choice can't; and what moves an envelope or an LFO needs no rest of its own, for all that they move has one
inline constexpr int LEVELS[5] = {LEVELA, LEVELB, SUB, NOISE, BODY}, STAY[3] = {SUSTAIN, E2_SUSTAIN, E3_SUSTAIN};
constexpr int B = B_ON - A_ON, KB = POSB - POSA; static_assert(B_KEYS - A_KEYS == B && TUNEB - TUNEA == KB && LEVELB - LEVELA == KB && WARPB - WARPA == KB);          // from a value of A to the same one of B: in the list, and among the knobs
static_assert(RESO == CUTOFF + 1 && RESO2 == CUTOFF2 + 1 && F_MIX == F_SHAPE + 2 && G_MIX == G_SHAPE + 2);
}
inline void LeviStands::Rest::leap(const float *was, const float *now, double seconds) { for (int i = 0; i < IDS; i++) by[i] = way::GLIDES[(size_t)i] * (was[i] - now[i]); t = 0; over = seconds; }

// ================================================================ the instrument
struct Levi : LeviStands {
  // A sound as the voices read it
  struct Worn {
    Deep *d = nullptr; Trace curve[4]; uint32_t asks = 0, bends = 0; uint8_t order[ROWS] = {}, goes[3] = {}; float most = 42, most2 = 42;          // asks: a bit for every source somebody listens to. bends: for those the pitch hangs on; none, and there is nothing to add up after a jump. order: of Deep::to, as PART says. goes: where A, B and the hiss go, 1 into filter 1, 2 into filter 2, 4 past both. most: how far Drive may go; most2: the same of Bite
    static bool bright(const Table &t) { for (int q = 0; q < 5; q++) { const float *c = t.copy((t.places - 1) * q / 4, 5); float e = 0; for (int i = 0; i < copySize(5); i++) e += c[i] * c[i]; if (e < .495f * (float)copySize(5)) return true; } return false; }          // somewhere on its way more than a hundredth of its strength lies over partial 31: too much for a Fold behind 18 dB
    void wear(Deep *n) {
      d = n; const float *v = d->v; for (int i = 0; i < 4; i++) curve[i].draw(d->lfo[i]); const auto by = [&](int k) { return 1u << d->row[k].src | (d->row[k].via == NOVIA ? 0 : 1u << d->row[k].via) | (d->row[k].src == BY_TURN || d->row[k].via == BY_TURN); }; asks = 1u << BY_E1; for (int k = 0; k < d->rows; k++) asks |= by(k); for (int id : {A_STARTS, B_STARTS, S_STARTS}) if (const int n = turnOf(id, v[id]); n >= 0) asks |= 1u << n;
      int n_ = 0; for (int p = 0; p < 4; p++) for (int k = 0; k < d->tos; k++) if (way::PART[d->to[k]] == p) order[n_++] = (uint8_t)k; bends = 0; for (int k = 0; k < d->tos; k++) if (way::high(d->to[k])) for (int j = d->at[k]; j < d->at[k + 1]; j++) bends |= by(j); if (bends && d->tos && way::PART[d->to[order[0]]] < 3) bends = asks;
      const auto into = [&](int f, int g) { const int m = (v[f] > .5f) | (v[g] > .5f) << 1; return (uint8_t)(m ? m : 4); }; goes[0] = into(F_A, G_A); goes[1] = into(F_B, G_B); goes[2] = into(F_N, G_N); if (v[B_ON] < .5f) goes[1] = goes[0]; else if (v[A_ON] < .5f) goes[0] = goes[1];          // what is off goes along with the other one
      const bool top = ((int)v[D_KIND] == DR_FOLD || (int)v[X2_KIND] == DR_FOLD) && ((v[A_ON] > .5f && d->tab[0] && bright(*d->tab[0])) || (v[B_ON] > .5f && d->tab[1] && bright(*d->tab[1]))); most = mostDrive((int)v[D_KIND], top); most2 = mostDrive((int)v[X2_KIND], top); }
  };
  Worn worn[2]; Deep *next = nullptr, *gone[8] = {}; int goners = 0; const Deep *come = nullptr; bool carries = false;          // next: a sound for which there is no room yet. gone: what retired() hands back. come: a whole patch turn() has yet to tell of. carries: all of this is another one's, and only on its way to a third: not a sound
  double sr = 48000, R = 96000; int over = 2, line = LINE, tap = 1024; std::unique_ptr<float[], decltype(&std::free)> lines{nullptr, &std::free};          // R: the rate a voice runs at, twice that of the app or the same. lines: of both combs of every place, and behind them what Width has heard

  // ---------------------------------------------------------------- on the main thread
  void init(float rate) {
    sr = rate; over = sr < 88000 ? 2 : 1; R = sr * over; line = lineFor(R); tap = 1024; while (tap < .0115 * sr + 40) tap *= 2; (LeviStands &)*this = LeviStands();
    lines.reset((float *)std::calloc((size_t)(4 * line * PLACES + tap + Smalls::needs(sr)), sizeof(float))); }          // the system gives it out empty, and only where somebody writes: a sound without a comb costs none of it
  float *comb(int place, int which) const { return lines.get() + (size_t)(2 * line) * (size_t)(2 * place + which); }
  float *heard() const { return lines.get() + (size_t)(4 * line) * PLACES; }
  float *echoes() const { return heard() + tap; }          // of Chorus and Room

  // ---------------------------------------------------------------- a sound that changes while it plays
  bool read(int set) const { for (const Voice &v : voice) if (v.on && !v.waits && v.set == set) return true; return false; }
  bool room(const Deep *n) const { return (!bare && n->kind == kind[cur]) || !read(1 - cur); }
  static Deep *onto(const Deep *old, Deep *n) { if (old && old->whole && !n->whole) { std::memcpy(n->v + M1, old->v + M1, sizeof(float) * KNOBS); n->whole = true; } return n; }          // a change that comes before the patch under it was told of takes the patch's knobs along
  Deep *put(Deep *n) {                                                 // it comes on. Hands back the one whose place it took
    const bool same = !bare && n->kind == kind[cur]; carries = false;
    if (same) { onto(come, n); fresh |= worn[cur].d != nullptr; }      // a twin that had no sound of its own yet just goes on with this one
    else {                                                             // another kind: every note is struck again, in its middle. Of a chord two at a time, or eight notes would play in advance and cross at once
      std::memcpy(kept, stood, sizeof kept); for (int k = 0; k < PLACES; k++) { Voice *x = nullptr; for (Voice &v : voice) if (v.on && !v.waits && v.goal > 0 && v.move < 0 && (!x || v.born > x->born)) x = &v; if (!x) break; x->move = (int)(k / 2 * .025 * sr); }
      cur = 1 - cur; bare = fresh = false; kind[cur] = n->kind; }
    if (!same || worn[cur].d) leap = .010f; Deep *old = worn[cur].d; worn[cur].wear(n); snap |= n->whole; come = n->whole ? n : nullptr; return old; }
  Deep *wear(Deep *n) {
    if (!n) { for (Voice &v : voice) if (v.on) cut(v, .003); queued = 0; bare = true; come = nullptr; return std::exchange(next, nullptr); }
    if (next || !room(n)) return std::exchange(next, onto(next, n)); return put(n); }
  const Deep *turn() { peak[0] = peak[1] = 0; if (next && room(next) && goners < 4) if (Deep *o = put(std::exchange(next, nullptr))) gone[goners++] = o; return std::exchange(come, nullptr); }
  Deep *retired() { if (goners) return gone[--goners]; for (int k = 0; k < 2; k++) if (worn[k].d && (k != cur || bare) && !read(k)) return std::exchange(worn[k].d, nullptr); return nullptr; }
  Deep *leave() { for (Deep **d : {&next, &worn[0].d, &worn[1].d}) if (*d) return std::exchange(*d, nullptr); return goners ? gone[--goners] : nullptr; }

  // ---------------------------------------------------------------- notes
  static bool byHand(double beats) { return beats > 5e4; }
  void note(const Note &e, const Clock &) { if (queued == (int)std::size(queue)) { std::memmove(queue, queue + 1, sizeof queue - sizeof *queue); queued--; } queue[queued++] = e; }
  static void let(Voice &v) { v.hand = false; if (v.off.s > 1e29) v.off = {v.now.s + v.more.s, v.now.b + v.more.b}; }          // where it stands now is where the next run begins
  void release(int key) { for (Voice &v : voice) if (v.on && v.hand && std::lround(v.key) == key) let(v); for (int i = 0; i < queued; i++) if (byHand(queue[i].beats) && std::lround(queue[i].key) == key) queue[i].beats = 0; }
  void silence() { for (Voice &v : voice) if (v.on && !v.hand) let(v); for (int i = 0; i < queued; i++) if (!byHand(queue[i].beats)) queue[i].beats = 0; }
  void halt() { silence(); bool held = queued > 0; for (Voice &v : voice) if (v.on) { if (v.hand) held = true; else cut(v, .05); } if (!held && awake && ringing >= 1) { ringing = .999999f; ring.stand(1); ring.leap(0, .05); } }
  static void cut(Voice &v, double seconds) {                          // out with it, without a click. What hasn't been heard yet just goes
    if (v.waits || (v.goal > 0 && v.at.level == 0 && v.at.low == 0)) { v.on = false; return; } if (v.goal > 0 || v.fade.over - v.fade.t > seconds) { v.goal = 0; v.move = -1; v.fade.leap(0, seconds); } }
  static bool before(const Voice &a, const Voice &b) {                 // who has to make room first: what is on its way out, then what was let go, the quietest of them first, then the oldest
    const auto rank = [](const Voice &v) { return v.goal <= 0 ? 0 : v.off.s < 1e29 ? 1 : 2; }; const int x = rank(a), y = rank(b), p = (int)(a.at.level * 999), q = (int)(b.at.level * 999); return x != y ? x < y : x < 2 && p != q ? p < q : a.born < b.born; }          // as loud as another one is what is that to a thousandth: the notes of a chord fade alike, and the last bit must not say which of them goes
  void drop(Voice &v) { if (!v.waits) for (int c = 0; c < 3; c++) res[c] += v.last[c]; v.on = false; }          // gone this very moment. Its last sample fades by itself
  int place() { int b = 0; for (int i = 0; i < PLACES; i++) { if (!voice[i].on) return i; if (before(voice[i], voice[b])) b = i; } drop(voice[b]); return b; }          // a free one

  // How many copies a note gets. The whole instrument reads no more than 256 of them, and 128 if more than four notes may sound at once; one whose wave is bent counts six times. Every note gets its even part of that, whether the others are there or not. So it is the same alone and in a chord, in every round, after a jump and in an export
  static bool bent(const Worn &w, const float *is, int i) { const int id = WARPA + i * way::KB; if (!(is[A_WARP + i * way::B] >= 0)) return false; for (int k = 0; k < w.d->tos; k++) if (w.d->to[k] == id) return true; return is[id] != .5f; }
  void copies(Voice &v, const float *is) const {
    const Worn &w = worn[cur]; const int notes = is[ONE] > .5f ? 1 : std::max(2, (int)is[V_MOST]), part = (notes > 4 ? 128 : 256) / notes; int want[2], all = 0; for (int i = 0; i < 2; i++) { want[i] = is[A_ON + i * way::B] > .5f && w.d->tab[i] ? std::clamp((int)is[A_COPIES + i * way::B], 1, FAN) : 0; all += want[i] * (bent(w, is, i) ? 6 : 1); }
    v.capped = all > part; for (int i = 0; i < 2; i++) v.wave[i].n = v.capped && want[i] ? std::max(1, want[i] * part / all) : want[i]; }

  void strike(const Note &e, int at, const float *base, const Clock &t) {
    const bool one = base[ONE] > .5f, sounds = voice[newest].on && voice[newest].goal > 0, first = !born; double s = e.late; if (const double x = (t.b0 - e.nb) / t.bps; std::fabs(x - s) * sr < 2) s = x;          // the head knows its age to a frame, the beat to a hair. The hair is needed: after a jump the waves would stand elsewhere
    Played p; p.key = e.key; p.vel = e.vel; p.nb = e.nb; p.seed = e.seed; p.rate = e.rate; p.born = ++born; p.hand = byHand(e.beats); p.now = {s, std::max(0., t.b0 - e.nb)}; p.end = p.hand ? 1e300 : std::max(e.nb + e.late * t.bps + e.beats, t.b0 + 64 * t.bps / sr);
    Voice &h = voice[newest]; const float stands = h.key + h.slide.at(h.now.s, h.glide);
    if (one) for (Voice &v : voice) if (v.on && !(&v == &h && e.slide && sounds && !h.waits)) cut(v, .003);
    if (one && e.slide && sounds && !h.waits) {                        // it touches the note before: the same voice goes on. Its waves run on; its envelopes start again if they should, or if it had been let go for more than a moment
      const bool again = base[V_AGAIN] > .5f || h.off.s < h.now.s + h.more.s - .01; const Since older{h.now.s - p.now.s, h.now.b - p.now.b}; p.slide.go(stands, e.key, (int)base[V_SLIDE]); if (!again) p.more = {h.more.s + older.s, h.more.b + older.b};
      for (int i = 0; i < 3; i++) { Restart &a = h.wave[i].again; a.last.s -= older.s; a.last.b -= older.b; if (a.every > 0) a.from -= h.at.starts[i].beats ? older.b : older.s; }          // the clock of the restarts counts from the note, and that is another one now
      (Played &)h = p; h.tick = ticks(h); h.leap = .003f; takes(h, base, t, again); return; }
    if (!one) for (const int most = std::max(2, (int)base[V_MOST]);;) { int k = 0; Voice *b = nullptr; for (Voice &v : voice) if (v.on && v.goal > 0) { k++; if (!b || before(v, *b)) b = &v; } if (k < most) break; cut(*b, .003); }
    if (!first && e.late <= 0 && (e.slide || base[V_TOUCH] < .5f)) p.slide.go(stands, e.key, (int)base[V_SLIDE]);
    if (ringing < 1) { for (Voice &v : voice) v.on = false; wipe(); tail[0] = out[0]; tail[1] = out[1]; }          // Stop, and right away it plays again: what was still fading makes room
    const int i = newest = place(); Voice &v = voice[i]; v = Voice(); (Played &)v = p; v.on = true; v.set = cur; v.waits = e.late > 0 || bare; if (!v.waits) start(i, at, base, t, 0); }

  // Another kind of sound is on, and it is this note's turn: struck again out of it, as old as it is, and the two cross
  void renew(int j, int at, const float *base, const Clock &t) { const Played p = voice[j]; const bool was = newest == j; cut(voice[j], .005); const int i = place(); Voice &v = voice[i]; v = Voice(); (Played &)v = p; v.on = true; if (was) newest = i; start(i, at, base, t, .005); }

  // What a note takes along when it begins, with the rows onto it as they stood in that moment
  void takes(Voice &v, const float *base, const Clock &t, bool envelopes) {
    At z; where(z, v, base, {0, 0}, t, BEGINS); std::memcpy(v.still, z.is, sizeof v.still); const auto now = [&](int id) { return real(id, v.still[id]); }; const float g = now(GLIDE); v.glide = 1.5f * g * g;
    if (envelopes) { for (int i = 0; i < 3; i++) v.env[i] = envelope(i, t.bps, now); v.low = v.env[0].least(.0025f, .008f, t.bps); } }
  int64_t ticks(const Voice &v) const { return (int64_t)std::floor(v.now.s * R + .3137); }          // the hiss has another number for every sample, so it has to know which one this is. No tempo puts a note right on this border

  // How long its filters ring until a hundredth is left, in seconds. at: where they stand
  static double rings(const float *d, const At &at) {
    double t = 0; for (int i = 0; i < 2; i++) if (d[i ? G_ON : F_ON] > .5f) { const Knobs &q = at.knobs[i]; const int k = (int)d[i ? G_KIND : F_KIND]; if (k > FT_HOLLOW) { t = std::max(t, ringOf(k, q.hz, q.reso, q.shape)); continue; } t = std::max(t, isComb(k) ? 4.6 / (-std::log(Comb::RING * within(q.reso, .01, 1)) * q.hz) : 1.466 / (q.hz * TwoPole::sing(q.reso))); } return t; }

  // A voice begins. Or it takes up its note in the middle: then it plays its last 20 ms in silence first, or up to 50 if it is the only one and its filters ring for longer, and comes in within so many seconds
  __attribute__((noinline)) void start(int place, int at, const float *base, const Clock &t, double fades) {
    Voice &v = voice[place]; v.set = cur; v.waits = false; copies(v, base);
    const float *d = worn[cur].d->v; const Since here = v.now; At &a = v.at; const int age = (int)std::min(1e9, std::ceil(here.s * sr - 1e-6)); int far = (int)std::ceil(.02 * sr); takes(v, base, t, true); v.fade.stand(1);
    if (age > far && base[ONE] > .5f) { where(a, v, base, here, t, SOUNDS); reckon(a, nullptr, v, here, t.root); far = (int)std::ceil(within(rings(d, a), .02, .05) * sr); } int left = age <= 1 ? 0 : age <= far ? age : far + ((at - far) & (EVERY - 1));          // as many whole frames as it is old; or so many, and what is missing to a control point
    v.now = {here.s - left / sr, std::max(0., here.b - left * t.bps / sr)}; where(a, v, base, v.now, t, SOUNDS); reckon(a, nullptr, v, v.now, t.root);
    double ran[3]; int which = 0; const auto began = [&](int i) -> const Since & { return v.wave[i].again.last; }; for (int i = 0; i < 3; i++) { v.wave[i].again.begin(v.now, a.starts[i], t.bps, (i < 2 ? .002 : .005) * R); which |= (i == 2 || v.wave[i].n > 0) << i; }
    while (which) { int first = 0, too = 0; while (!(which >> first & 1)) first++; for (int i = first; i < 3; i++) if (which >> i & 1 && began(i).s == began(first).s) too |= 1 << i; double by[3]; turns(v, too, began(first), v.now, base, t, by); for (int i = 0; i < 3; i++) if (too >> i & 1) ran[i] = by[i]; which &= ~too; }          // those that began together go together
    for (int i = 0; i < 3; i++) {
      Wave &o = v.wave[i]; if (i < 2 && !o.n) continue; double by = ran[i]; if (d[i < 2 ? A_STARTS + i * way::B : (int)S_STARTS] == 1) { At z; where(z, v, base, {0, 0}, t, PITCHES); by += hertz(height(z.is, v, {0, 0}, i)) * (v.nb - t.org) / t.bps; }          // Runs On: it stands where it would if it had gone on at this pitch since the section began
      if (i == 2) { o.phase[0] = by; continue; } spread(o.fan, o.n, a.is + i * way::B); for (int k = 0; k < o.n; k++) o.phase[k] = begins(v, i, k) + by * o.fan.tune[k]; o.copy = copyFor((float)(a.hz[i] * o.fan.tune[std::max(0, o.n - 1)]), 1, (float)R); }
    for (int i = 0; i < 2; i++) if (d[i ? G_ON : F_ON] > .5f) { const int k = (int)d[i ? G_KIND : F_KIND]; v.combs |= (uint8_t)(isComb(k) << i); v.filter[i].set(k, a.knobs[i], R, comb(place, i), line); } for (Drive &x : v.drive) x.set(std::max(0, (int)d[D_KIND]), a.drive, a.is[D_MIX]); for (int i = 0; i < 2; i++) if (v.wave[i].n) v.warp[i] = warpAt(v, i, a, v.wave[i].fan); for (Under &x : v.under) x.set(a.from, R); v.gate.set(inside(a.is[BODY], behind.last), a.gate, R); v.tick = ticks(v);
    if (left) {
      if (sides.fresh) { leap = 0; share(base, 0); } Past past; const bool heard = fades <= 0 && sh[WIDTH] > 0;          // nothing has come through what stands behind the voices yet, so its values are asked for here
      float idle[3][MOST]; Span q; q.base[0] = q.base[1] = base; q.org = t.org; q.bps = t.bps; q.root = t.root; q.behind = behind.last; q.gain = a.is[O_GAIN];
      for (; left > 0 && v.on; left -= q.m) { q.m = toPoint((at - left) & (SPAN - 1), left); q.b0 = t.b0 - left * t.bps / sr; q.b1 = t.b0 - (left - q.m) * t.bps / sr; std::memset(idle, 0, sizeof idle); step(place, q, idle[0], idle[1], idle[2]); if (heard) recall(past, idle[0], idle[1], q.m, left, 1 - (1 - a.is[BODY]) * q.behind, t); }
      v.now = here; v.fade.stand(0); v.fade.leap(1, fades > 0 ? fades : .003); a.level = a.low = 0; for (float &x : v.last) x = 0; }
    if (place == newest) { leap = std::max(leap, .003f); open.leap(a.is[BODY], .003); } }

  // Width makes its sides out of what was there 9 ms ago. After a jump that is the past of a note nobody has heard, so it is put there: n frames of it, the first of them `ago` frames back, through the half-band, Tone and Body. It comes in as the note does, within 3 ms
  struct Past { Half half; Tone tone; Gate gate; bool on = false; };
  void recall(Past &p, float *x, float *y, int n, int ago, float opens, const Clock &t) {
    const double D = sides.fresh ? late(t.b0, t.org) : sides.late.last; const float on = sh[X1_ON], hz = shared(O_FROM); if (!p.on) { p.on = true; p.gate.set(opens, hz, sr); } if (over > 1) p.half.down(x, y, x, y, n); if (on > 0) p.tone.run(x, y, n, shared(X1_LOW) * on, shared(X1_MID) * on, shared(X1_HIGH) * on, shared(X1_AT), shared(X1_Q), sr); if (opens < 1 || p.gate.shut > 0) p.gate.run(x, y, n, opens, hz, sr);
    for (int i = 0; i < n; i++) if (const double in = (D - (ago - i)) / (.003 * sr); in > 0) heard()[(sides.w - (uint32_t)(ago - i)) & (uint32_t)(tap - 1)] += .5f * (x[i] + y[i]) * (in < 1 ? .5f - .5f * std::cos((float)(3.14159265358979 * in)) : 1.f); }

  // ---------------------------------------------------------------- where everything stands
  enum { SOUNDS, PITCHES, BEGINS };                                    // what is asked for: all that a sounding note needs; only what its pitch hangs on; only what a note takes along when it begins
  __attribute__((noinline)) void where(At &o, const Voice &v, const float *base, const Since &t, const Clock &c, int what) const {          // base: where the knobs stand, and what the sound says beside them. t: how old the note is then
    const Worn &w = worn[v.set]; const Deep &d = *w.d; const uint32_t asks = what == PITCHES ? w.bends : w.asks; float *is = o.is, *by = o.by; std::memcpy(is, base, sizeof o.is); if (what != BEGINS) for (int id : way::NOTED) is[id] = v.still[id]; if (v.rate >= 0) is[RATE] = (float)v.rate;
    const Since e{t.s + v.more.s, t.b + v.more.b}; const double song = v.nb + t.b - c.org, bps = c.bps; Turning l[4]; float grown[4] = {1, 1, 1, 1}; const auto now = [&](int id) { return real(id, is[id]); };
    std::memset(by, 0, sizeof o.by); by[BY_VEL] = v.vel; by[BY_KEY] = std::clamp(.5f + (v.key - (12 * (is[OCTAVE] + 1) + (float)c.root)) / 48, 0.f, 1.f); by[BY_RND] = dice(v.seed, -1); for (int i = 0; i < 4; i++) { by[BY_M1 + i] = is[M1 + i]; o.len[i] = 0; }
    const auto swing = [&] { for (int i = 0; i < 4; i++) if (asks >> i & 1) { l[i] = turning(i, now); const double u = l[i].turns(t, song, bps); by[i] = l[i].at(w.curve[i], u, bps); grown[i] = l[i].risen(t); o.len[i] = l[i].hz > 0 ? -1.f : (float)l[i].len; if (!i && asks >> BY_TURN & 1) by[BY_TURN] = l[0].thrown(v.seed, u, bps); } by[BY_RATE] = is[RATE] / 14; };
    const auto pulse = [&] { if (what != BEGINS) for (int i = 0; i < 3; i++) if (asks >> (BY_E1 + i) & 1) { Envelope q = v.env[i]; const float s = is[way::STAY[i]]; q.sustain = i ? s : s * s; by[BY_E1 + i] = q.at(e, v.off); } }; const auto far = [&] { for (int i = 0; i < 4; i++) o.far[i] = is[REACH_OF[i]] * grown[i]; };
    swing(); pulse(); far(); int part = 0; bool any = false; const auto on = [&](int p) { if (any && part == 1) swing(); if (any && part < 2) far(); if (any && part == 2) pulse(); any = false; part = p; };          // what rows have just moved moves others in its turn
    for (int j = 0; j < d.tos; j++) {
      const int k = w.order[j], id = d.to[k], p = way::PART[(size_t)id]; const Move m = val(id).move; if (p != part) on(p); if (m == NOTE ? what != BEGINS : p == 3 && (m == SHARED || what == BEGINS || (what == PITCHES && !way::high(id)))) continue;
      const Moved x = moved(d, k, o.by, o.far); any = true; is[id] = isLevel(id) ? is[id] * x.times : m == TURN ? (float)lengthAt((int)is[id], x.add, (int)is[RATE]) : std::min(1.f, std::max(0.f, is[id] + x.add)); }
    if (part < 3) on(3); if (what != SOUNDS) return;
    const float hard = 1 - is[V_SOFT] * (1 - v.vel); Envelope q = v.low; q.sustain = is[SUSTAIN] * is[SUSTAIN]; is[AMP] = by[BY_E1] * hard; is[LOW] = q.at(e, v.off) * hard; is[BODY] = std::min(1.f, is[BODY]);
    for (int i = 0; i < 3; i++) { const int id = i < 2 ? A_STARTS + i * way::B : (int)S_STARTS, n = turnOf(id, is[id]); o.starts[i] = n < 0 ? Starts{} : l[n].starts(v.nb - c.org, bps); } }

  static double height(const float *is, const Voice &v, const Since &t, int i) {          // of A, B or the sub, as a MIDI number
    const double key = v.key + v.slide.at(t.s, v.glide), bend = real(PITCH, is[PITCH]); return i == 2 ? key + is[S_BEND] * bend + 12 * is[S_OCT] : (is[A_KEYS + i * way::B] > .5f ? key + bend : 60) + real(TUNEA, is[TUNEA + i * way::KB]); }
  static double hertz(double high) { return 440 * std::exp2((high - 69) / 12); }
  void reckon(At &o, const At *was, const Voice &v, const Since &t, int root) const {          // what the sound is made with, out of the ways of the knobs. was: the control point before. What stands as it stood then isn't reckoned again: all of it is powers
    const float *is = o.is; const auto as = [&](int id) { return was && is[id] == was->is[id]; }; const double key = v.key + v.slide.at(t.s, v.glide); o.key = (float)key + real(PITCH, is[PITCH]); o.up = (key - (12 * (is[OCTAVE] + 1) + root)) / 12;
    for (int i = 0; i < 3; i++) { o.high[i] = height(is, v, t, i); o.hz[i] = was && o.high[i] == was->high[i] ? was->hz[i] : hertz(o.high[i]); }
    for (int i = 0; i < 2; i++) { const int c = i ? CUTOFF2 : CUTOFF, s = i ? G_SHAPE : F_SHAPE; o.knobs[i] = {as(c) && as(s + 1) && o.up == was->up ? was->knobs[i].hz : real(c, is[c]) * (is[s + 1] > 0 ? (float)std::exp2(is[s + 1] * o.up) : 1.f), is[c + 1], is[s], is[s + 2]}; }
    o.from = as(O_LOW) ? was->from : real(O_LOW, is[O_LOW]); o.gate = as(O_FROM) ? was->gate : real(O_FROM, is[O_FROM]); o.drive = std::min(worn[v.set].most, real(DRIVE, is[DRIVE])); o.hiss = is[N_KIND] >= 0 ? is[NOISE] * std::sqrt((float)R / 88200) : 0.f; o.level = is[AMP]; o.low = is[LOW]; }          // a hiss is only as loud at another rate if it is so much stronger

  // How many turns A, B and the sub make from one moment of a note to another. which: a bit for each that is asked for. If nothing bends the pitch there is nothing to add up; else a step every 64 frames, but no more than 1024 of them, and 384 where chords are played, for after a jump eight notes do this within 6 ms. By Simpson's rule
  void turns(const Voice &v, int which, const Since &a, const Since &b, const float *base, const Clock &t, double (&o)[3]) const {
    const auto hz = [&](const Since &x, double by) { At q; where(q, v, base, x, t, PITCHES); for (int i = 0; i < 3; i++) if (which >> i & 1) o[i] += by * hertz(height(q.is, v, x, i)); }; for (double &x : o) x = 0; const double s = b.s - a.s; if (!worn[v.set].bends && v.slide.off == 0) { hz(b, s); return; } if (!(s > 0)) return;
    int k = (int)std::clamp(std::ceil(s * sr / 64), 2., base[ONE] > .5f ? 1024. : 384.); k += k & 1; const double each = s / (3 * k); for (int i = 0; i <= k; i++) { const double u = (double)i / k; hz({a.s + s * u, a.b + (b.b - a.b) * u}, each * (i % k ? i & 1 ? 4 : 2 : 1)); } }
  static double begins(const Voice &v, int i, int k) { const double x = v.still[A_PHASE + i * way::B] + .381966 * k + v.still[A_RANDOM + i * way::B] * dice(v.seed, 100 * (i + 1) + k); return x - std::floor(x); }          // where in its wave copy k begins
  static double beside(int k, int n) { return n > 1 ? 2. * k / (n - 1) - 1 : 0; }          // where it stands among the others, -1 to 1
  static void spread(Fan &f, int n, const float *is) {                 // is: the values of A, or as many further on those of B. The two powers here are for all copies
    f.of[0] = is[A_DETUNE]; f.of[1] = is[A_BLEND]; f.of[2] = is[A_WIDE]; f.of[3] = is[A_PAN]; if (n < 1) return; const double cents = real(A_DETUNE, is[A_DETUNE]), each = n > 1 ? std::exp2(cents / 600 / (n - 1)) : 1; const float pan = real(A_PAN, is[A_PAN]); float all = 0, g[FAN]; double x = n > 1 ? std::exp2(-cents / 1200) : 1;
    for (int k = 0; k < n; k++, x *= each) { f.tune[k] = x; g[k] = std::abs(2 * k - n + 1) <= 1 ? 1 : is[A_BLEND]; all += g[k] * g[k]; } const float even = std::sqrt(2 / all);          // the one or two in the middle are as loud as they are, the others as Blend says, and together they are as loud as one
    for (int k = 0; k < n; k += 4) { four::f4 s = {0, 0, 0, 0}, h = s; for (int j = 0; j < 4 && k + j < n; j++) { const int i = k + j; s[j] = std::clamp((std::abs(2 * i - n + 1) / 2 & 1 ? -1.f : 1.f) * is[A_WIDE] * (float)beside(i, n) + pan, -1.f, 1.f); h[j] = g[i] * even; } const four::f4 l = h * four::sine4of((1 - s) * .125f), r = h * four::sine4of((1 + s) * .125f); for (int j = 0; j < 4 && k + j < n; j++) { f.left[k + j] = l[j]; f.right[k + j] = r[j]; } } }          // every other pair changes sides, so that both have high and low ones

  // ---------------------------------------------------------------- one stretch of a voice, from one control point to the next
  struct Span { int m = 0, root = 5; double b0 = 0, b1 = 0, org = 0, bps = 2.9; const float *base[2] = {nullptr, nullptr}; float behind = 1, gain = 0; Clock clock() const { return {b0, b1, org, bps, root}; } };          // so many frames; the beat at both ends; where the knobs stand at its end, for either sound; how much of Body shuts behind the effects; Evened By at its end
  static float inside(float open, float behind) { return 1 - (1 - std::clamp(open, 0.f, 1.f)) * (1 - behind); }
  // Does a wave begin anew in this stretch? Then the one that sounds goes on as `old`, and `phase` is where the new one stands
  void anew(Voice &v, int i, const At &z, const Since &then, const Span &q, int M) {
    Wave &o = v.wave[i]; if (!o.again.due(v.now, then, z.starts[i], q.bps, R)) return; const double hz = v.at.hz[i], by = o.again.t < 0 ? o.again.stands(v.now, hz / R, (z.hz[i] - hz) / (R * M), sr, [&](const Since &) { return hz; }) : [&] { double x[3]; turns(v, 1 << i, o.again.last, v.now, q.base[v.set], q.clock(), x); return x[i]; }();
    std::memcpy(o.old, o.phase, sizeof o.old); if (i < 2) { Echo (&e)[2] = v.later[i].echo; e[1] = e[0]; e[0] = {}; } if (i == 2) o.phase[0] = by; else for (int k = 0; k < o.n; k++) o.phase[k] = begins(v, i, k) + by * o.fan.tune[k]; }

  // How A or B is bent at the end of a stretch, i 0 or 1. Nothing if it has no warp, or if FM or Ring has nobody to move it
  int warpOf(const Voice &v, const At &z, int i) const { const int k = (int)z.is[A_WARP + i * way::B]; return k < 0 || k == WARP_STEPS || ((k == WARP_FM || k == WARP_RING) && v.wave[1 - i].n < 1) ? -1 : k; }
  // The copies of a wave as sum4 wants them, four from the kth on. l0, l1: how loud it is at both ends
  static Four fourOf(const Wave &o, const At &a, const At &z, const Fan &g, int i, const double *phase, int k, float l0, float l1, double R, int M) {
    Four c{}; const Fan &f = o.fan; const int b = i * way::B, kb = i * way::KB; const double s0 = a.hz[i] / R, s1 = z.hz[i] / R; const float p0 = a.is[POSA + kb], p1 = z.is[POSA + kb], w0 = .5f * a.is[A_SPREAD + b], w1 = .5f * z.is[A_SPREAD + b];
    for (int j = 0; j < 4 && k + j < o.n; j++) { const int h = k + j; const float s = (float)beside(h, o.n); const double from = s0 * f.tune[h], to = s1 * g.tune[h]; c.phase[j] = phase[h]; c.step[j] = from; c.bow[j] = (to - from) / M; c.from[j] = p0 + w0 * s; c.to[j] = p1 + w1 * s; c.left[j] = l0 * f.left[h]; c.right[j] = l0 * f.right[h]; c.left2[j] = l1 * g.left[h]; c.right2[j] = l1 * g.right[h]; } return c; }
  // How A or B is bent at the end of this stretch. Asked for once a stretch, before either of them moves on
  Warp warpAt(Voice &v, int i, const At &z, const Fan &g) const {
    const int kind = warpOf(v, z, i); if (kind < 0) return {}; const Wave &o = v.wave[i], &m = v.wave[1 - i]; const Table &t = *worn[v.set].d->tab[i]; const float way = real(WARPA, z.is[WARPA + i * way::KB]), hz = (float)(z.hz[i] * g.tune[o.n - 1]), place = z.is[POSA + i * way::KB]; if (kind == WARP_SYNC) return v.bent[i].sync(t, place, way, hz, (float)R); if (kind == WARP_ITSELF) return selfWarp(v.bent[i], v.later[i].parts, t, place, way, hz, (float)R); if (kind != WARP_FM && kind != WARP_RING) return lineWarp(v.bent[i], v.later[i].parts, kind, t, place, way, hz, (float)R);
    Four c[FAN / 4]; for (int k = 0; k < m.n; k += 4) c[k / 4] = fourOf(m, v.at, z, m.fan, 1 - i, m.phase, k, 1, 1, R, 1); if (kind == WARP_RING) return ringWarp(v.bent[i], t, place, way, hz, v.later[i].other, *worn[v.set].d->tab[1 - i], z.is[POSA + (1 - i) * way::KB], (float)(z.hz[1 - i] * m.fan.tune[m.n - 1]), together(c, m.n), o.n == 1 && m.n == 1, o.phase[0], m.phase[0], (float)R); const double lag = o.n == 1 && m.n == 1 ? m.phase[0] - std::round(z.hz[1 - i] / z.hz[i]) * o.phase[0] : NAN;
    return v.bent[i].fm(t, place, way, hz, *worn[v.set].d->tab[1 - i], z.is[POSA + (1 - i) * way::KB], (float)(z.hz[1 - i] * m.fan.tune[m.n - 1]), together(c, m.n), lag, (float)R); }
  // How far the other one moves it, sample by sample, or how much it lets through of it if that is Ring. If that one begins anew in this stretch, its two waves cross; one that begins anew itself is moved by the old wave as long as it is the old one
  void shove(Voice &v, int i, const At &z, const Warp &to, bool old, float *push, int M) {
    Wave &m = v.wave[1 - i]; const Table &t = *worn[v.set].d->tab[1 - i]; const bool ring = to.kind == WARP_RING; Restart too = v.later[1 - i].cross, &his = ring ? too : m.again; const Restart &mine = ring ? v.later[i].cross : v.wave[i].again; const auto by = [&](const double *phase, float *p) { Four c[FAN / 4]; for (int k = 0; k < m.n; k += 4) c[k / 4] = fourOf(m, v.at, z, m.fan, 1 - i, phase, k, 1, 1, R, M); if (ring) gains(t, v.warp[i], to, c, m.n, p, M); else pushes(t, v.warp[i], to, c, m.n, p, M); };
    if (!his.on()) return by(m.phase, push); if (mine.on()) return by(old ? m.old : m.phase, push); float was[PUSHES], w[MOST]; by(m.old, was); by(m.phase, push); his.weights(w, M); const int before = ring ? 0 : LOOK; for (int j = 0; j < (ring ? M : M + 2 * LOOK + 1); j++) push[j] = was[j] + w[std::clamp(j - before, 0, M - 1)] * (push[j] - was[j]); }

  // A or B with all its copies, M samples, added onto x and y
  __attribute__((noinline)) void waves(Voice &v, int i, const At &z, const Fan &g, const Warp &to, float *x, float *y, int M) {          // to: how it is bent at the end of the stretch
    Wave &o = v.wave[i]; const At &a = v.at; const int kb = i * way::KB, was = o.copy; const float l0 = a.is[LEVELA + kb], l1 = z.is[LEVELA + kb]; o.copy = copyFor((float)(z.hz[i] * g.tune[o.n - 1]), 1, (float)R); const bool loud = l0 > 0 || l1 > 0, bends = (v.warp[i].awake() || to.awake()) && !worn[v.set].d->tab[i]->lean();          // a lean table is only for a wave nobody bends. If a hand does it now, the host brings the whole one, and until then it stays as it is
    Later &h = v.later[i]; if (loud && bends && to.kind == WARP_ITSELF) { if (!h.hears) for (int old = 0; old < 2; old++) { h.echo[old] = {}; if (!v.warp[i].awake() || (old && !o.again.on())) continue; Four c[FAN / 4]; for (int k = 0; k < o.n; k += 4) c[k / 4] = fourOf(o, a, z, g, i, old ? o.old : o.phase, k, 0, 0, R, M); settle(*worn[v.set].d->tab[i], v.warp[i], c, o.n, old ? 2 : (v.now.s - o.again.last.s) * a.hz[i], h.echo[old]); } h.hears = true; } else h.hears = false;          // nobody has asked it until now: it hears what it would have heard
    const auto say = [&](const double *phase, float *x, float *y) { const Table &t = *worn[v.set].d->tab[i]; Four c[FAN / 4]; for (int k = 0; k < o.n; k += 4) c[k / 4] = fourOf(o, a, z, g, i, phase, k, l0, l1, R, M); if (!bends) { for (int k = 0; k < o.n; k += 4) sum4(t, was, o.copy, c[k / 4], x, y, M); return; }
      float push[PUSHES]; if (v.warp[i].kind == WARP_FM || to.kind == WARP_FM || to.kind == WARP_RING) shove(v, i, z, to, phase == o.old, push, M); if (isLater(to.kind)) sumLater(t, v.warp[i], to, c, o.n, push, h.echo + (phase == o.old), x, y, M); else sumWarp(t, v.warp[i], to, c, o.n, push, x, y, M); };
    if (!o.again.on()) { if (loud) say(o.phase, x, y); return; }
    float w[MOST], s[2][MOST] = {}, u[2][MOST] = {}; o.again.weights(w, M); if (!loud) return; say(o.old, s[0], s[1]); say(o.phase, u[0], u[1]); for (int j = 0; j < M; j++) { x[j] += s[0][j] + w[j] * (u[0][j] - s[0][j]); y[j] += s[1][j] + w[j] * (u[1][j] - s[1][j]); } }

  // Hiss, M samples, added onto x and y: white, with its low part put before it or taken from it, and a second one of the same color that is another one on either side
  __attribute__((noinline)) void hiss(Voice &v, const At &z, float *x, float *y, int M) const {
    float a[2][MOST]; for (int j = 0; j < M; j += 4) { const four::u4 i = (uint32_t)v.tick + (uint32_t)j + (four::u4){0, 1, 2, 3}; const four::f4 p = four::white4(v.seed, i), q = four::white4(v.seed ^ 0x5bd1e995u, i); std::memcpy(a[0] + j, &p, sizeof p); std::memcpy(a[1] + j, &q, sizeof q); }
    const float c = (float)(1 - std::exp(-6.283185307179586 * 900 / R)), un = 1.f / (float)M, t0 = real(N_TILT, v.at.is[N_TILT]), t1 = real(N_TILT, z.is[N_TILT]), w0 = real(N_WIDE, v.at.is[N_WIDE]), w1 = real(N_WIDE, z.is[N_WIDE]); f2 low = {v.dark[0], v.dark[1]};
    for (int j = 0; j < M; j++) { const float u = (float)(j + 1) * un, t = t0 + (t1 - t0) * u, g = 1.7f * (v.at.hiss + (z.hiss - v.at.hiss) * u); const f2 n = {a[0][j], a[1][j]}; low += c * (n - low); const f2 h = (t < 0 ? n - t * (5.f * low - n) : n - t * low) * g; const float side = h.y * (w0 + (w1 - w0) * u); x[j] += h.x + side; y[j] += h.x - side; }
    v.dark[0] = low.x; v.dark[1] = low.y; }

  // A sine with some of its third partial, n samples from this place in its turn on
  __attribute__((noinline)) static void sines(double from, double step, double bow, float warm0, float warm1, float *y, int n) {
    using four::f4; const float p0 = (float)(from - std::floor(from)), s = (float)step, b = (float)(.5 * bow), un = 1.f / (float)n; for (int i = 0; i < n; i += 4) { const f4 k = (float)i + (f4){0, 1, 2, 3}, p = p0 + k * (s + b * k), v = four::sine4of(p) + (warm0 + (warm1 - warm0) * un * k) * (1.f / 3) * four::sine4of(3.f * p); std::memcpy(y + i, &v, sizeof v); } }
  // The sub, n samples: at the rate of the app if it goes straight out, at that of the voice if it goes into the drive. Without its envelope
  void deep(Voice &v, const At &z, float *y, int n, int M) const {
    Wave &o = v.wave[2]; const At &a = v.at; const int each = M / n; const double r = R / each, s0 = a.hz[2] / r, bow = (z.hz[2] - a.hz[2]) / (r * n); const float l0 = a.is[SUB], l1 = z.is[SUB], un = 1.f / (float)n; float w[MOST], b[MOST]; const bool on = o.again.on(); if (on) o.again.weights(w, M);
    if (!(l0 > 0 || l1 > 0)) { std::memset(y, 0, sizeof(float) * (size_t)n); return; } sines(o.phase[0], s0, bow, a.is[S_WARM], z.is[S_WARM], y, n); if (on) { sines(o.old[0], s0, bow, a.is[S_WARM], z.is[S_WARM], b, n); for (int j = 0; j < n; j++) y[j] = b[j] + w[j * each] * (y[j] - b[j]); } for (int j = 0; j < n; j++) y[j] *= l0 + (l1 - l0) * ((float)(j + 1) * un); }

  // Everything of one voice for q.m frames: added onto l and r at the rate of the voice, and its sub onto s at the rate of the app
  __attribute__((noinline)) void step(int place, const Span &q, float *l, float *r, float *s) {
    Voice &v = voice[place]; const Worn &w = worn[v.set]; const float *d = w.d->v; const At &a = v.at; const int m = q.m, M = over * m; const double dt = m / sr; const Since then{v.now.s + dt, std::max(0., q.b1 - v.nb)};
    if (v.off.s > 1e29 && q.b1 > v.end) { const double b = std::max(q.b0, v.end); v.off = {v.now.s + (b - q.b0) / q.bps + v.more.s, b - v.nb + v.more.b}; }          // let go, to the hair
    At z; where(z, v, q.base[v.set], then, q.clock(), SOUNDS); for (int i = 0; i < 4; i++) if (z.len[i] != a.len[i]) v.leap = std::max(v.leap, .003f); if (z.is[OCTAVE] != a.is[OCTAVE]) v.leap = std::max(v.leap, .003f);          // a turn of another length: the LFO counts anew from the beat, so it lands on the grid
    // Both ends of a leap are taken at one and the same moment, or an attack would be in it too. Only a length that turns somewhere within this stretch isn't there yet at its beginning
    if (v.leap > 0) { At o; where(o, v, q.base[v.set], v.now, q.clock(), SOUNDS); v.rest.leap(a.is, std::equal(o.len, o.len + 4, z.len) ? o.is : z.is, v.leap); if (place == newest) leap = std::max(leap, v.leap); v.leap = 0; } v.rest.onto(z.is, dt); reckon(z, &a, v, then, q.root);
    const float g = v.fade.go(v.goal, dt) * (z.is[O_GAIN] == q.gain ? 1 : std::exp2((z.is[O_GAIN] - q.gain) * 7.9726274f)); z.level *= g; z.low *= g;          // while a sound with another Evened By is on, this one stays as loud as its own says: 48 dB from one end to the other
    Fan more[2]; const Fan *to[2]; for (int i = 0; i < 3; i++) anew(v, i, z, then, q, M); for (int i = 0; i < 2; i++) { v.later[i].cross = v.wave[i].again; const Fan &f = v.wave[i].fan; const float *is = z.is + i * way::B; to[i] = &f; if (v.wave[i].n && !(is[A_DETUNE] == f.of[0] && is[A_BLEND] == f.of[1] && is[A_WIDE] == f.of[2] && is[A_PAN] == f.of[3])) { spread(more[i], v.wave[i].n, is); to[i] = &more[i]; } }
    float bus[3][2][MOST], x[MOST], y[MOST], u[MOST]; bool full[3] = {false, false, false}; const auto clear = [&] { std::memset(x, 0, sizeof x); std::memset(y, 0, sizeof y); };          // what goes into filter 1; what goes into filter 2; what goes past both, or has come out of them
    const auto pour = [&](int b, const float *x, const float *y) { if (full[b]) for (int j = 0; j < M; j++) { bus[b][0][j] += x[j]; bus[b][1][j] += y[j]; } else { std::memcpy(bus[b][0], x, sizeof(float) * (size_t)M); std::memcpy(bus[b][1], y, sizeof(float) * (size_t)M); full[b] = true; } }; const auto into = [&](int ways) { for (int b = 0; b < 3; b++) if (ways >> b & 1) pour(b, x, y); };
    const bool apart = w.goes[0] != w.goes[1]; bool hissed = !(a.hiss > 0 || z.hiss > 0); clear();
    Warp bend[2]; for (int i = 0; i < 2; i++) if (v.wave[i].n) bend[i] = warpAt(v, i, z, *to[i]);
    for (int i = 0; i < 2; i++) { if (v.wave[i].n) waves(v, i, z, *to[i], bend[i], x, y, M); if (!i && !apart) continue; v.under[i && apart].run(x, y, M, z.from, R); if (!hissed && w.goes[2] == w.goes[i]) { hiss(v, z, x, y, M); hissed = true; } into(w.goes[i]); if (!i) clear(); } if (!hissed) { clear(); hiss(v, z, x, y, M); into(w.goes[2]); } v.tick += M;
    const int kind = (int)d[D_KIND], where = (int)d[D_PLACE]; const bool in = d[S_WAY] > .5f; deep(v, z, u, in ? M : m, M); const auto join = [&](int b) { if (in) pour(b, u, u); }; const auto drive = [&](int k, int b) { if (kind >= 0) v.drive[k].run(kind, bus[b][0], bus[b][1], M, z.drive, z.is[D_MIX], R); };
    if (where == PL_BEFORE1) { join(full[0] ? 0 : full[1] ? 1 : 2); for (int b = 0; b < 3; b++) if (full[b]) drive(b, b); }
    if (full[0] && d[F_ON] > .5f) v.filter[0].run((int)d[F_KIND], bus[0][0], bus[0][1], M, z.knobs[0], R, comb(place, 0), line); if (where == PL_BETWEEN) { join(0); if (full[0]) drive(0, 0); } if (full[0]) pour(d[G_ONE] > .5f ? 1 : 2, bus[0][0], bus[0][1]);
    if (full[1] && d[G_ON] > .5f) v.filter[1].run((int)d[G_KIND], bus[1][0], bus[1][1], M, z.knobs[1], R, comb(place, 1), line); if (full[1]) pour(2, bus[1][0], bus[1][1]); if (where == PL_AFTER2) { join(2); drive(0, 2); }
    float *X = bus[2][0], *Y = bus[2][1]; if (q.behind < 1 || v.gate.shut > 0) v.gate.run(X, Y, M, inside(z.is[BODY], q.behind), z.gate, R); const float un = 1.f / (float)M, by = z.level - a.level; for (int j = 0; j < M; j++) { const float g = a.level + by * ((float)(j + 1) * un); X[j] *= g; Y[j] *= g; l[j] += X[j]; r[j] += Y[j]; } v.last[0] = X[M - 1]; v.last[1] = Y[M - 1];
    if (!in) { const float un = 1.f / (float)m, by = z.low - a.low; for (int j = 0; j < m; j++) { u[j] *= a.low + by * ((float)(j + 1) * un); s[j] += u[j]; } v.last[2] = u[m - 1]; }
    for (int i = 0; i < 3; i++) { Wave &o = v.wave[i]; const double half = .5 * M / R; for (int k = 0; k < (i == 2 ? 1 : o.n); k++) { const double by = half * (i == 2 ? a.hz[2] + z.hz[2] : a.hz[i] * o.fan.tune[k] + z.hz[i] * to[i]->tune[k]); o.phase[k] += by; o.old[k] += by; } if (i < 2 && to[i] == &more[i]) o.fan = more[i]; }
    for (int i = 0; i < 2; i++) v.warp[i] = bend[i]; v.at = z; v.now = then; const Since e{then.s + v.more.s, then.b + v.more.b}; if ((v.goal <= 0 && v.fade.last <= 0) || (v.off.s < 1e29 && v.env[0].over(e, v.off) && v.low.over(e, v.off) && v.rest.t >= v.rest.over)) v.on = false; }

  // ---------------------------------------------------------------- what there is only once, at the rate of the app
  float shared(int id) const { return real(id, sh[id]); }
  void share(const float *base, int n) {                               // where its values stand at the end of this run. The newest note counts, and when it has ended things stay where it left them
    const Voice &v = voice[newest]; if (v.on && !v.waits) { std::memcpy(by, v.at.by, sizeof by); std::memcpy(far, v.at.far, sizeof far); } float now[IDS]; std::memcpy(now, base, sizeof now);
    const Deep &d = *worn[cur].d; for (int k = 0; k < d.tos; k++) if (const int id = d.to[k]; val(id).move == SHARED && way::PART[(size_t)id] == 3) now[id] = std::min(1.f, std::max(0.f, now[id] + moved(d, k, by, far).add)); if (leap > 0) { rest.leap(sh, now, leap); leap = 0; } rest.onto(now, n / sr); std::memcpy(sh, now, sizeof sh); }

  float late(double b, double org) const { const double x = (b - org) / 4; return (float)(.009 * sr * (1 + .25 * std::sin(6.283185307179586 * (x - std::floor(x))))); }          // of the tap of Width, in frames
  // Bite, Squeeze, Chorus and Room
  void smalls(float *l, float *r, int n, int at, const Clock &t) { small.run(l, r, n, at, Small::of(sh, worn[cur].most2, by[BY_E1]), t, echoes(), sr); }

  // Width. Under 100 % the difference of the two sides becomes smaller; over it a side is made out of the middle, 9 ms late and wandering a little, once in four beats. In mono both are gone. Nothing under Wide From is ever wide
  __attribute__((noinline)) void width(float *l, float *r, int n, const Clock &t) {
#pragma clang fp reassociate(off)
    Sides &z = sides; const float w = shared(WIDTH), keep = std::min(1.f, w), made = w > 1 ? 1.6f * (w - 1) * (w - 1) : 0.f, under = std::pow(10.f, shared(O_UNDER) * .05f), g = TwoPole::place(shared(O_WIDE), sr), c = (float)(1 - std::exp(-6.283185307179586 * 900 / sr)); float *ear = heard(), side[SPAN];
    if (z.fresh) { z = Sides(); z.fresh = false; z.late.stand(late(t.b0, t.org)); z.high.set(g, 1.4142f); z.keep = keep; z.made = made; z.under = under; } else if (t.org != time.org) z.late.leap(late(t.b0, t.org), .010);          // in a new section the tap may have to be elsewhere, and goes there
    const float d0 = z.late.last, by = z.late.go(late(t.b1, t.org), n / sr) - d0, un = 1.f / (float)n, k1 = keep - z.keep, m1 = made - z.made, u1 = under - z.under; const uint32_t round = (uint32_t)tap - 1;
    for (int i = 0; i < n; i++) { const float u = (float)(i + 1) * un, mid = .5f * (l[i] + r[i]), own = .5f * (l[i] - r[i]), D = d0 + by * u; ear[z.w & round] = mid; const uint32_t k = (uint32_t)D; const float f = D - (float)k, x = ear[(z.w - k) & round] * (1 - f) + ear[(z.w - k - 1) & round] * f; z.w++; z.dark += c * (x - z.dark); side[i] = own * (z.keep + k1 * u) + (z.made + m1 * u) * (x - z.dark + (z.under + u1 * u) * z.dark); l[i] = mid; }
    z.high.run<TP_HIGH, false>(side, nullptr, n, g, 1.4142f); for (int i = 0; i < n; i++) { const float mid = l[i]; l[i] = mid + side[i]; r[i] = mid - side[i]; } z.keep = keep; z.made = made; z.under = under; if (std::fabs(z.dark) < 1e-18f) z.dark = 0; }

  void wipe() { half = Half(); tone = Tone(); small = Smalls(); gate = Gate(); sides = Sides(); rest = Rest(); for (float &x : res) x = 0; ringing = 1; quiet = 0; if (lines) std::memset(heard(), 0, sizeof(float) * (size_t)tap); }          // everything behind the voices is as if nothing had ever been there

  // ---------------------------------------------------------------- sound
  void hands(float *b, int x) const { const float u = (float)x / SPAN; for (int i = M1; i < DEEP0; i++) b[i] = from[i] + (to[i] - from[i]) * u; for (int i : {RATE, ONE, OCTAVE}) b[i] = to[i]; }          // where the knobs stand x frames into this chunk
  void stand(float *b, int set, int x) const {                         // and all that the sound says beside them, the five levels as what the sound is multiplied by
    std::memcpy(b, worn[set].d->v, sizeof(float) * IDS); if (set == cur) hands(b, x); else std::memcpy(b + M1, kept + M1, sizeof(float) * KNOBS); for (int i : way::LEVELS) b[i] = loud(i, b[i]); }

  __attribute__((noinline)) void run(float *l, float *r, int n, int at, const float *knob, const Clock &t) {
    if (n < 1 || !sounds()) return; const bool begins = !awake; if (begins) { wipe(); awake = true; } if (begins || at == 0) { std::memcpy(from, stood, sizeof from); ran = false; } std::memcpy(to + M1, knob + M1, sizeof(float) * KNOBS); if (begins || snap) std::memcpy(from, to, sizeof from); snap = false;
    float base[2][IDS]; Span q; q.base[0] = base[0]; q.base[1] = base[1]; q.org = t.org; q.bps = t.bps; q.root = t.root; bare |= !worn[cur].d; const bool here = worn[cur].d != nullptr; if (worn[1 - cur].d) stand(base[1 - cur], 1 - cur, 0);
    if (here) stand(base[cur], cur, at); else { std::memset(base[cur], 0, sizeof base[cur]); base[cur][ONE] = to[ONE]; base[cur][V_MOST] = 8; base[cur][V_AGAIN] = base[cur][V_TOUCH] = 1; }          // no sound is on: notes grow older in silence, and wait for one
    for (Voice &v : voice) if (v.on && !v.waits && !worn[v.set].d) { if (v.goal > 0) { v.waits = true; v.move = -1; } else drop(v); }
    if (begins) { even.stand(base[cur][O_GAIN]); gain = loudness(even.last); behind.stand(base[cur][ONE] * base[cur][O_BODY]); open.stand(1); }
    if (fresh) for (Voice &v : voice) if (v.on && !v.waits && v.set == cur) { takes(v, base[cur], t, true); v.leap = .010f; } fresh = false; if (!begins && (t.org != time.org || t.root != time.root)) for (Voice &v : voice) v.leap = std::max(v.leap, .003f);          // another sound of the same kind; another section, and what runs on with the song counts from there
    for (int i = 0; i < queued; i++) strike(queue[i], at, base[cur], t); queued = 0;
    if (!bare && !ran) { int j = -1; for (int i = 0; i < PLACES; i++) if (const Voice &v = voice[i]; v.on && (v.waits || v.move == 0) && (j < 0 || v.born < voice[j].born)) j = i; if (j >= 0) { ran = true; if (voice[j].waits) start(j, at, base[cur], t, 0); else renew(j, at, base[cur], t); } }          // one a chunk plays in advance. All at once would take a fifth of a buffer
    if (begins) { leap = 0; open.stand(voice[newest].waits ? 1 : voice[newest].at.is[BODY]); gate.set(1 - (1 - open.last) * behind.last, real(O_FROM, base[cur][O_FROM]), sr); }

    float bus[2][2 * SPAN] = {}, low[SPAN] = {}, opens[8], gains[8]; int cuts[8], parts = 0;
    for (int i = 0, m; i < n; i += m) {
      m = q.m = toPoint(at + i, n - i); q.b0 = t.b0 + (t.b1 - t.b0) * i / n; q.b1 = t.b0 + (t.b1 - t.b0) * (i + m) / n; if (here) stand(base[cur], cur, at + i + m);
      const float was = even.last; q.gain = even.go(base[cur][O_GAIN], m / sr); q.behind = behind.go(base[cur][ONE] * base[cur][O_BODY], m / sr); gains[parts] = q.gain == was ? parts ? gains[parts - 1] : gain : loudness(q.gain);
      for (int p = 0; p < PLACES; p++) if (voice[p].on && !voice[p].waits) step(p, q, bus[0] + over * i, bus[1] + over * i, low + i);
      const Voice &v = voice[newest]; opens[parts] = 1 - (1 - (v.waits ? open.last : open.go(v.at.is[BODY], m / sr))) * q.behind; cuts[parts++] = m; }

    float *L = bus[0], *Y = bus[1]; const float sinks = (float)std::exp(-1 / (.00035 * R)); if (res[0] != 0 || res[1] != 0) for (int j = 0; j < over * n; j++) { L[j] += res[0] *= sinks; Y[j] += res[1] *= sinks; }
    if (over > 1) half.down(L, Y, L, Y, n); if (here) share(base[cur], n);
    if (const float on = sh[X1_ON]; on > 0 || !tone.fresh) tone.run(L, Y, n, shared(X1_LOW) * on, shared(X1_MID) * on, shared(X1_HIGH) * on, shared(X1_AT), shared(X1_Q), sr); smalls(L, Y, n, at, t);
    if (q.behind > 0 || gate.shut > 0) { const float hz = shared(O_FROM); for (int k = 0, i = 0; k < parts; i += cuts[k++]) gate.run(L + i, Y + i, cuts[k], opens[k], hz, sr); } width(L, Y, n, t);

    const float ends = sinks * sinks, rung = ringing, rings = ringing < 1 ? ring.go(0, n / sr) : 1; float loudest = 0; for (int k = 0, i = 0; k < parts; k++) { const float g0 = gain, dg = gains[k] - g0, un = 1.f / (float)cuts[k];
      for (int j = 0; j < cuts[k]; j++, i++) { const float g = g0 + dg * ((float)(j + 1) * un), f = rung + (rings - rung) * ((float)(i + 1) / (float)n), s = (low[i] + (res[2] *= ends)) * g * f, a = L[i] * g * f, b = Y[i] * g * f; peak[0] = std::max(peak[0], std::fabs(s)); peak[1] = std::max({peak[1], std::fabs(a), std::fabs(b)}); out[0] = a + s + (tail[0] *= ends); out[1] = b + s + (tail[1] *= ends); loudest = std::max({loudest, std::fabs(out[0]), std::fabs(out[1])}); if (!carries) { l[i] += under12(out[0]); r[i] += under12(out[1]); } } gain = gains[k]; }
    ringing = rings; hands(stood, at + n); time = t; bool any = false;
    for (Voice &v : voice) if (v.on) { if (v.waits) { v.now.s += n / sr; v.now.b = std::max(0., t.b1 - v.nb); if (v.off.s < 1e29 || t.b1 >= v.end) { v.on = false; continue; } } else if (v.move > 0) v.move = std::max(0, v.move - n); any = true; }
    quiet = any || loudest > 1e-6f ? 0 : quiet + n; if (ringing <= 0 || quiet > .1 * sr) { for (Voice &v : voice) v.on = false; awake = false; } }
  static float under12(float x) { const float a = std::fabs(x); return a <= 3 ? x : std::copysign(3.98f - .9604f / (a - 2.02f), x); }          // two Humps on top of each other make a thousand times of a tone. What is over +9.5 dBFS bends, and nothing leaves over +12
  static float loudness(float evened) { return std::exp2((evened - .5f) * 7.9726274f); }

  bool sounds() const { return awake || queued > 0; }

  // ---------------------------------------------------------------- for the page, and for twins
  void tell(Told &o) const {
    o = Told(); o.sub = peak[0]; o.body = peak[1]; o.rate = (int)to[RATE]; int k = 0; for (int i = 0; i < PLACES; i++) { const Voice &v = voice[i]; if (!v.on || v.waits) continue; o.leaving |= v.set != cur; if (v.goal <= 0 || k == 8) continue; if (i == newest) o.newest = (uint8_t)k; o.on |= (uint8_t)(1 << k); o.note[k] = v.at.key; o.level[k++] = std::max(v.at.level, v.at.low); }
    const Voice &v = voice[newest]; const At &a = v.at; const Deep *d = worn[v.set].d; if (!v.on || v.waits || !d) return; o.capped = v.capped; o.cut = a.knobs[0].hz; o.cut2 = a.knobs[1].hz; o.open = a.is[BODY]; o.posa = a.is[POSA]; o.posb = a.is[POSB]; o.rate = (int)a.is[RATE];
    for (int i = 0; i < 4; i++) { const Turning l = turning(i, [&](int id) { return real(id, a.is[id]); }); const double u = l.turns(v.now, time.b1 - time.org, time.bps); o.turn[i] = (float)(l.mode == LM_ONCE ? std::clamp(u, 0., 1.) : u - std::floor(u)); o.high[i] = l.at(worn[v.set].curve[i], u, time.bps); }
    const Since e{v.now.s + v.more.s, v.now.b + v.more.b}; for (int i = 0; i < 3; i++) { Envelope q = v.env[i]; const float s = a.is[way::STAY[i]]; q.sustain = i ? s : s * s; o.env[i] = q.at(e, v.off); o.way[i] = q.where(e, v.off); }
    o.tos = d->tos; for (int j = 0; j < d->tos; j++) { const int id = o.to[j] = d->to[j]; const Value &x = val(id); const float s = x.move == NOTE ? v.still[id] : x.move == SHARED && way::PART[(size_t)id] == 3 ? sh[id] : a.is[id]; o.now[j] = x.move == TURN ? s / 14 : x.says == 'l' ? std::sqrt(s / 1.6f) : x.says == 'q' && id != SUSTAIN ? std::sqrt(s) : id == NOISE ? s > 0 ? std::clamp(travel(id, 20 * std::log10(s)), 0.f, 1.f) : 0.f : s; } }

  void like(const Levi &o) {                                           // stands where o stands. My own sound stays mine; without one all of this waits for it
    Deep *mine = next ? next : bare ? nullptr : worn[cur].d; for (Deep *d : {next, worn[0].d, worn[1].d}) if (d && d != mine) gone[goners++] = d; if (come != mine) come = nullptr; next = worn[0].d = worn[1].d = nullptr; (LeviStands &)*this = o;
    for (int i = 0; i < PLACES; i++) for (int f = 0; f < 2; f++) if (voice[i].on && voice[i].combs >> f & 1) std::memcpy(comb(i, f), o.comb(i, f), sizeof(float) * (size_t)(2 * std::min(line, o.line))); std::memcpy(heard(), o.heard(), sizeof(float) * (size_t)std::min(tap, o.tap)); if (sr == o.sr) small.like(echoes(), o.echoes(), sr);
    carries = !mine; if (!mine) return; if (bare || mine->kind != kind[cur]) { for (Voice &v : voice) if (v.on && v.goal > 0) { v.waits = true; v.move = -1; } bare = fresh = false; kind[cur] = mine->kind; } worn[cur].wear(mine); }
};
static_assert(isVoice<Levi>());
}  // namespace ch::levi
