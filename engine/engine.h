// The engine: one clock, up to twenty heads, two sends, the glitch box and the way out.
//
// It never stops. Everything the interface asks for arrives on a lock-free queue and is worked into the running music:
// heads join on a bar line, letters and choices land on the grid, knobs glide, and heads that leave fade out first.
// The audio thread allocates nothing, frees nothing and waits for nobody.
#pragma once
#include <mach/mach_time.h>
#include "heads.h"
#include "pool.h"
#include "song.h"

namespace ch {

enum CmdType : uint8_t { C_PARAM, C_STEP, C_LANE, C_LETTERS, C_LETTER, C_MUTE, C_SOLO, C_CABLE, C_ADD, C_REMOVE, C_SONG, C_JUMP, C_FOLLOW, C_TEMPO, C_SWING, C_GLITCH, C_SFX, C_HUSH, C_PLAY, C_MACRO, C_INSERT, C_GROW, C_THING, C_HEAR, C_RUN, C_CLICK, C_NODES, C_DEV, C_DPAR, C_CURVE, C_FRESH, C_HAND, C_REWIND };
enum DevDo { DD_PUT, DD_REMOVE, DD_MOVE, DD_ON, DD_STEPS };                  // what C_DEV does: a is the head, c the device, v or u the rest. DD_PUT: p is a new one, or one that is there already with another sound
struct Cmd { uint8_t type = 0; int8_t q = Q_BAR; int16_t a = 0, b = 0, c = 0; float v = 0; union { uint64_t u; void *p; Step s; double x; }; Cmd() : u(0) {} };
// Sections, the cycle range and every track's clips travel together, so the line and what is on it never disagree.
// cur: where the playing section moved to when the list changed. A track without a new set keeps the one it has.
struct SongData { int n = 1; int cur = -1; double slid = 0;                 // slid: how far the start of the playing section moved (it was cut in two, or joined)
  Section sec[MAXSEC]; bool cyc = false; double c0 = 0, c1 = 16; int q = Q_BAR; ClipSet *clips[MAXHEADS] = {nullptr}; };
struct Trash { enum Kind { HEAD, SONG, LETTERS, INSERT, THING, DEVICE } kind; void *p; };

struct Engine {
  static constexpr int LATE = 143 + Over2::LAT; int lag = 0;          // the limiter looks ahead and the tape stage runs at twice the rate: the mix comes out this many frames late. lag: and how late every track is, because of the devices on one of them
  double sr = 48000; Timeline t; Conductor song; Head *head[MAXHEADS] = {nullptr}; Pool pool;
  double beat = 0, bpm = 174, bpmT = 174, pace = 1; Fresh fresh; float swing = .5f;         /* pace: how fast this moment goes, as a share of bpm (a section can have its own). fresh: how much the bars of the audio tracks are played with */ std::atomic<bool> hush{false}; float hushG = 0, outV = 0;
  Spsc<Cmd, 16384> in; Spsc<Trash, 1024> out;
  StereoDelay dly; Convolver conv; Tap master, device;
  std::vector<float> mL, mR, eL, eR, sM, gL, gR; int gW = 0; static constexpr int GN = 1 << 19, GM = 64; std::vector<double> gB;          /* gB: which beat it was at every GM-th frame of what is remembered */
  float kickTau = 1e9f, kickAmt = 0, earTau = 1e9f; double jumpFlag = 0;          /* earTau: beats since a kick was heard in an audio track. It moves what breathes with the kick, and nothing else */
  struct Live { int slot = -1, midi = 0; float vel = 0; double at = 0; bool on = false, cut = false; uint32_t n = 0; } live[64]; uint32_t liveN = 0;
  // Stop holds the playhead where it is. The clock never stops: what you play by hand, samples you try, echoes and LFOs all go on
  bool still = false, stopNow = false, click = false; double stillOrg = 0, trip = 0;       // trip: the beat the song's beginning was at, for what travels along with it. Stopped, it stays, so that travels on
  struct Gl { bool on = false, want = false, autoOn = false; double from = 0, at = 1e30, until = 1e30, len = 4, most = 0; float x = 0; } glx[NGLX]; float gateG = 1, sweepF = 18000, crH[2] = {0, 0}; int crC = 0; MxFilter swL, swR; float dipG = 1;
  // A hand on the record. P: the beat of the mix that is under the needle, v: how fast it goes by, 1 as it was. on: held, live: heard. It falls back into time at `until`
  struct Hand { bool on = false, live = false; double P = 0, v = 1, from = 0, to = 0, until = 1e30; int seen = 0; } hand; int gMode = -1; double gD = 0, xD = 0; float gRate = 1, gTurn = 0, gEnv = 1, cutG = 1, xV = 1, xT = 0, xE = 1, xf = 0;          /* gD: how many beats back the needle is, gRate: how fast it goes, gTurn: how much faster with every frame, and x..: what these were before something else took over, for as long as that is heard */ static constexpr bool reads(int k) { return k <= G_HALF || k >= G_SCRATCH; }          // reads: plays from what has been. Only one of those at a time
  Biquad lsL, lsR, hsL, hsR, mo1, mo2; float lsV = 99, hsV = 99, moV = -1; Comp glue; Limiter lim; Over2 satL, satR; DcBlock dcL, dcR; float chg = 1;
  double ledFor = -1;                        // the section start whose lead-ins have been launched
  double lineAt = 0;                         // where on the song's line the next frame should be, if nothing jumps
  struct Ear { ClipPlayer p; double from = 0, len = 1; float g = 1, want = 1; std::vector<float> L, R; } ear;     // listening to a sample before it is placed: in time, and over the song

  // the nodes on the board: where each one is in every chunk of this buffer, and how strong
  NodeSet *nodes = nullptr; float ndx[MAXCH][MAXNODES], ndy[MAXCH][MAXNODES], nda[MAXCH][MAXNODES];

  // what the interface reads
  struct View { std::atomic<double> beat{0}, start{0}, end{32}, bpm{174}, jumpAt{1e30}; std::atomic<double> into{0}; std::atomic<int> cur{0}, next{1}, jump{-1}, follow{1}, still{0}; std::atomic<uint32_t> lap{0}, late{0}; std::atomic<float> load{0}, gr{1}, peakL{0}, peakR{0}, mac[MACROS], src[SOURCES], duck{0}, glue{0}, ear{-1}; std::atomic<float> glx[NGLX], back{0}, rate{1}; std::atomic<uint64_t> frames{0}, host{0}; std::atomic<int> nodeN{0}; std::atomic<double> trip{0}; std::atomic<float> ndx[MAXNODES], ndy[MAXNODES], nda[MAXNODES]; } view;

  void init(double rate, int helpers, double period, os_workgroup_t wg = nullptr, bool calm = false) {
    sr = rate; t.sr = sr; for (auto *v : {&mL, &mR, &eL, &eR, &sM, &ear.L, &ear.R}) v->assign(MAXF, 0.f); Sinc::get(); HalfTaps::get(); ear.p.init((float)sr); song.lay(); gL.assign(GN, 0.f); gR.assign(GN, 0.f); gB.assign(GN / GM, -1e30);
    dly.init((float)sr); conv.init((float)sr); lim.init((float)sr); dcL.init((float)sr); dcR.init((float)sr); glue.set(-17, 2.2f, .018f, .16f, 8, 0, (float)sr);
    mach_timebase_info_data_t tb; mach_timebase_info(&tb); tick2s = 1e-9 * tb.numer / tb.denom;
    for (int i : {H_ECHO, H_SPACE, H_GLITCH, H_OUT}) { head[i] = makeHead(T_ECHO + i - H_ECHO, (float)sr); head[i]->slot = i; head[i]->gate = 1; }
    pool.start(helpers, period, wg, calm);
  }
  ~Engine() { delete nodes; for (Head *h : head) delete h; Cmd c; while (in.pop(c)) {} }

  bool send(const Cmd &c) { return in.push(c); }

  // ---------------------------------------------------------------- commands
  void schedule(Head &h, int letter, double at, double origin, bool hand) { h.pend = letter; h.switchBeat = at; h.pendOrigin = origin; h.handSet = hand; }
  void apply(const Cmd &c) {
    Head *h = c.a >= 0 && c.a < MAXHEADS ? head[c.a] : nullptr;
    switch (c.type) {
      case C_PARAM: if (h) { if (c.c) h->adopt(c.b, c.v); else h->set(c.b, c.v); } break;
      case C_GROW: if (h) h->grow(c.b); break;
      case C_STEP: if (h && c.b >= 0 && c.b < LETTERS && (c.c >> 8) < LANES && (c.c & 255) < STEPS) h->letters[c.b].lane[c.c >> 8].s[c.c & 255] = c.s; break;
      case C_LANE: if (h && c.b >= 0 && c.b < LETTERS && c.c >= 0 && c.c < LANES) { Lane &l = h->letters[c.b].lane[c.c]; l.len = (uint8_t)(c.u & 255); l.turn = (uint8_t)(c.u >> 8 & 255); l.mute = (uint8_t)(c.u >> 16 & 1); } break;
      case C_LETTERS: if (h) { if (c.b < 0) h->letters = *(std::array<Letter, LETTERS> *)c.p; else h->letters[c.b & 7] = *(Letter *)c.p; } out.push({Trash::LETTERS, c.p}); break;
      case C_LETTER: if (h) schedule(*h, c.b, song.quantize(beat, c.q), h->origin, true); break;
      case C_MUTE: if (h) h->mute = c.b; break;
      case C_SOLO: if (h) h->solo = c.b; break;
      case C_CABLE: if (h && c.b >= 0 && c.b < MAXCABLE) { h->cable[c.b].src = (int8_t)(c.c >> 8); h->cable[c.b].par = (int8_t)(c.c & 255); h->cable[c.b].depth = c.v; } break;
      case C_ADD: if (c.a >= 0 && c.a < USERHEADS && !head[c.a]) { Head *q = (Head *)c.p; q->slot = c.a; q->gate = 0; head[c.a] = q; double at = song.quantize(beat, Q_BAR); q->origin = song.start; schedule(*q, song.sec[song.cur].letter[c.a], at, song.start, false); } else out.push({Trash::HEAD, c.p}); break;
      case C_REMOVE: if (h && c.a < USERHEADS) h->dying = 1; break;
      case C_SONG: { SongData *d = (SongData *)c.p; double was = song.pos(beat); const int goal = song.jump >= 0 && song.jump < song.n ? song.sec[song.jump].uid : 0; std::memcpy((void *)song.sec, (void *)d->sec, sizeof song.sec); song.n = clampv(d->n, 1, MAXSEC); if (d->cur >= 0) song.cur = clampv(d->cur, 0, song.n - 1); song.start += d->slid; if (song.cur >= song.n) song.cur = song.n - 1; if (song.jump >= 0 && goal > 0) { int k = -1; for (int i = 0; i < song.n; i++) if (song.sec[i].uid == goal) k = i; song.jump = k; } else if (song.jump >= song.n) song.jump = -1; if (song.jump < 0) song.jumpAt = 1e30;      // on the way to a section that has moved, or gone
        double e = song.start + song.len(song.cur); while (e <= beat + .05) e += 4; song.end = e; song.lay(); song.now = beat; double is = song.pos(beat), moved = was < 1e9 && is < 1e9 ? is - was : 0; lineAt += moved; if (d->cyc != song.cyc || (d->cyc && (std::fabs(d->c0 - song.c0) > 1e-9 || std::fabs(d->c1 - song.c1) > 1e-9))) song.cycle(d->cyc, d->c0, d->c1, d->q, beat); song.plan(); if (still && beat - song.start > song.len(song.cur) - 1. / 64) song.ask(song.cur, Q_BEAT, beat, std::max(0., song.len(song.cur) - 4));      // the section was cut shorter than where we stand
        for (int i = 0; i < USERHEADS; i++) if (d->clips[i]) { if (Head *q = head[i]; q && q->type == T_TRACK) { if (Thing *x = q->take(d->clips[i], is, bpm / 60 / sr, moved)) out.push({Trash::THING, x}); } else out.push({Trash::THING, d->clips[i]}); } out.push({Trash::SONG, d});
        // whatever was edited, every head plays what the current section now says, from the next bar
        for (int i = 0; i < USERHEADS; i++) if (Head *q = head[i]) { int want = song.sec[song.cur].letter[i], has = q->pend != NONE ? q->pend : q->cur; if (want != has) schedule(*q, want, song.quantize(beat, Q_BAR), q->origin, true); } break; }
      case C_JUMP: if (c.b < 0) { song.jump = -1; song.plan(); } else song.ask(c.b, c.q, beat, c.x, c.c); break;
      case C_THING: if (Thing *x = h && h->slot == c.a && (!c.b || h->type == c.b) ? h->take((Thing *)c.p, song.pos(beat), bpm / 60 / sr, 0) : (Thing *)c.p) out.push({Trash::THING, x}); break;       // pads
      case C_HEAR: { ClipSet *n = (ClipSet *)c.p; double g = c.q == Q_BAR ? 4 : c.q == Q_BEAT ? 1 : .25, b = beat - song.start; ear.from = still ? beat : song.start + std::ceil((b - 1e-6) / g) * g; ear.want = n && c.b ? .25f : 1.f; ear.len = n && !n->c.empty() ? (n->c[0].loop > 0 ? n->c[0].loop : n->c[0].end - n->c[0].at) : 1; if (ClipSet *x = ear.p.take(n, -1, bpm / 60 / sr)) out.push({Trash::THING, x}); break; }
      case C_FOLLOW: song.follow = c.b; song.plan(); break;
      case C_TEMPO: bpmT = clampv(c.x > 1 ? c.x : (double)c.v, 40.0, 260.0); break;           // x: as exact as it was typed
      case C_SWING: swing = clampv(c.v, .5f, .75f); break;
      case C_GLITCH: if (c.b >= 0 && c.b < NGLX) { Gl &g = glx[c.b]; g.want = c.c; g.len = 4; g.at = still ? beat : std::ceil((beat - song.start) / STEP_BEATS - 1e-6) * STEP_BEATS + song.start; } break;
      case C_HAND: hand.seen = 0; if (still) { hand.on = false; break; } if (c.b == 1) { if (!hand.live) { hand.P = beat; hand.v = 1; } hand.live = hand.on = true; hand.from = hand.to = hand.P; hand.until = 1e30; } else if (hand.on && c.b == 2) { hand.to = hand.from + clampv(c.x, -64., 64.); if (hand.to > beat) { hand.from -= hand.to - beat; hand.to = beat; } } else if (hand.on) letGo(); break;          // b: 1 takes hold, 2 moves it, 0 lets go. x: how far it has been moved, in beats. Nobody can push it past now: what comes hasn't been played yet
      case C_REWIND: if (c.b >= 0 && c.b < song.n && !still) {          // the whole mix is pulled back, and from the next bar the section b starts from its top
        Gl &g = glx[G_REWIND]; if (g.autoOn && song.jump >= 0) { song.jump = c.b; song.jumpOff = 0; song.plan(); break; }          // it is on its way already: only somewhere else
        const double at = std::ceil((beat - song.start) / STEP_BEATS - 1e-6) * STEP_BEATS + song.start, to = std::min(song.start + std::ceil((at + 3 - song.start) / 4 - 1e-6) * 4, song.turnAt()); song.pulled = false; song.jump = c.b; song.jumpAt = to; song.jumpOff = 0; song.plan(); if (to > at + .05) { g.autoOn = true; g.want = g.on = false; g.at = at; g.until = to; g.len = to - at; } } break;
      case C_SFX: for (Head *o : head) if (o && o->type == T_OMEN) { sfx((Omen &)*o, c.b); break; } break;
      case C_HUSH: hush = c.b; break;
      case C_FRESH: if (c.a < 0) { if (c.b == 0) fresh.fill = clampv(c.v, 0.f, 1.f); else if (c.b == 1) fresh.swap = clampv(c.v, 0.f, 1.f); else if (c.b == 2) fresh.chop = clampv(c.v, 0.f, 1.f); else if (c.b == 3) fresh.seed = (uint32_t)c.u; else if (c.b == 4) fresh.laps = c.c != 0; } else if (h && h->type == T_TRACK) { if (c.c == 0) ((Track *)h)->fresh = c.b != 0; else ((Track *)h)->drum = c.c == 2; } break;          // a: -1 for the dials (b says which), or the track whose bars may be played with
      case C_MACRO: if (c.b >= 0 && c.b < MACROS) { Section &s = song.sec[song.cur]; float d = c.v - s.mac[c.b]; s.mac[c.b] = c.v; s.end[c.b] = clampv(s.end[c.b] + d, 0.f, 1.f); } break;
      case C_INSERT: if (h) { if (h->insert) out.push({Trash::INSERT, h->insert}); h->insert = (Insert *)c.p; } else if (c.p) out.push({Trash::INSERT, c.p}); break;
      case C_PLAY: { if (!h) break; double g = still ? 0 : c.x, at = g > 0 ? std::ceil((beat - song.start) / g - 1e-6) * g + song.start + (c.v > 0 ? 0 : std::min(g, STEP_BEATS) * .98) : beat; if (c.v > 0) for (Live &l : live) if (l.slot == c.a && l.midi == c.b && !l.on) l.at = std::min(l.at, at);       // the same key again: the old note ends before the new one starts, not in the middle of it
        for (Live &l : live) if (l.slot < 0) { l = {c.a, c.b, c.v, at, c.v > 0, c.c != 0, liveN++}; break; } break; }      // x: the grid it waits for, 0 for at once. c: stop that pad
      case C_DEV: if (c.b == DD_PUT) { Device *d = (Device *)c.p; if (d && (!h || !h->rack.put(d))) out.push({Trash::DEVICE, d}); break; } if (Device *d = h ? h->rack.find(c.c) : nullptr) { if (c.b == DD_REMOVE) d->dying = true; else if (c.b == DD_MOVE) d->place = (int)c.v; else if (c.b == DD_ON) d->on = c.v > .5f; else if (c.b == DD_STEPS) Rack::newest(d)->steps = c.u; } break;
      case C_DPAR: if (Device *d = h ? h->rack.find(c.b) : nullptr) Rack::newest(d)->set(c.c, c.v); break; case C_CURVE: if (h) h->curve = c.u; break;
      case C_CLICK: click = c.b; break;
      case C_NODES: if (nodes) out.push({Trash::THING, nodes}); nodes = (NodeSet *)(Thing *)c.p; break;
      case C_RUN: if (!c.b) { if (still) break; still = song.stopped = stopNow = true; stillOrg = song.start; song.jump = -1; song.jumpAt = 1e30; song.plan(); for (Gl &g : glx) if (g.autoOn) { g.autoOn = false; g.until = 1e30; g.on = g.want; } hand.on = hand.live = false; break; }
        { if (!still && c.x < 0) break; double p = clampv(c.x >= 0 ? c.x : song.at0[song.cur] + beat - song.start, 0., song.at0[song.n] - 1. / 64); int s = song.find(p); if (still) for (Head *q : head) if (q) q->chase = true; still = song.stopped = false; song.jump = s; song.jumpAt = beat; song.jumpOff = p - song.at0[s]; song.plan(); break; }      // from exactly there, now
      default: break;
    }
  }
  void sfx(Omen &o, int x) {                 // a pad: each effect waits for the place in the bar it belongs to
    double s = song.start, n8 = s + std::ceil((beat - s) / 8 - 1e-6) * 8; if (n8 - beat < 3.5) n8 += 8; double b1 = s + std::ceil((beat - s) - 1e-6), st = s + std::ceil((beat - s) / STEP_BEATS - 1e-6) * STEP_BEATS;
    switch (x) { case X_RISER: case X_ROLL: case X_REVCRASH: o.fire(x, std::max(st, n8 - (x == X_REVCRASH ? 4.0 : (double)o.val[O_LENGTH])), n8, false); break; case X_IMPACT: case X_DOWN: o.fire(x, b1, b1 + 4, false); break; case X_SUBDROP: case X_HORN: o.fire(x, b1, b1 + 2, false); break; default: o.fire(x, st, st + .5, false); }
  }

  // ---------------------------------------------------------------- one section gives way to the next, exactly on `at`
  void turned(double at) {
    const Section &s = song.sec[song.cur];
    for (int i = 0; i < USERHEADS; i++) if (Head *h = head[i]) {
      if (h->type == T_TRACK) continue;                                      // clips follow the line by themselves
      schedule(*h, s.letter[i], at, song.start, false); bool top = at - song.start < 1e-9;            // top: from its first beat, not somewhere in the middle
      if (h->type == T_OMEN && !still) { Omen &o = (Omen &)*h; for (auto &f : o.x) if (f.type >= 0 && f.toEnd) { f.toEnd = false; f.b1 = at; }
        if (o.val[O_AUTO] > .5f && (song.follow || song.cyc) && top && s.letter[i] >= 0) { if (s.omen & OPEN_IMPACT) o.fire(X_IMPACT, at, at + 4, false); if (s.omen & OPEN_SUB) o.fire(X_SUBDROP, at, at + 2, false); if (s.omen & OPEN_DOWN) o.fire(X_DOWN, at, at + 8, false); if (s.omen & OPEN_LASER) o.fire(X_LASER, at, at + .5, false); if (s.omen & OPEN_HORN) o.fire(X_HORN, at, at + 2, false); } }
    }
    for (Gl &g : glx) if (g.autoOn) g.until = std::min(g.until, at);          // the fill ends exactly there, not with the buffer it falls into
    t.scale = s.scale; t.root = s.root; ledFor = -1;
  }
  static constexpr int NONE = -2;

  // ---------------------------------------------------------------- every note that sounds in this chunk, on its frame
  void notes(Head &h, double b0, double b1, int f0, int n) {
    int first = h.nev; double fpb = n / (b1 - b0); auto at = [&](double b) { return clampv(f0 + (int)((b - b0) * fpb), f0, f0 + n - 1); };
    auto put = [&](const Ev &e) { if (h.nev < 255) h.ev[h.nev++] = e; };
    auto span = [&](double a, double b) { if (still || h.cur < 0 || b <= a) return; SeqCtx c{h.origin, swing, t.mac[f0 / CHUNK][M_DENSITY], song.lap, h.twice(), h.plain(), h.origin == song.start ? song.end - song.start : h.pend != NONE && h.pendOrigin == h.switchBeat ? h.pendOrigin - h.origin : 1e18}; hitsBetween(h.letters[h.cur & 7], a, b, c, [&](Ev e) { e.frame = at(e.beat); put(e); }); };
    if (stopNow) { Ev off{}; off.lane = LANE_OFF; off.flags = 1; off.frame = f0; put(off); }
    if (h.pend != NONE && h.switchBeat < b1) {
      double sw = std::max(h.switchBeat, b0); span(b0, sw); bool change = h.cur != h.pend || h.origin != h.pendOrigin || h.chase; h.chase = false; Ev off{}; off.lane = LANE_OFF; off.frame = at(sw); off.beat = sw; if (change) put(off);
      h.cur = h.pend; h.origin = h.pendOrigin; h.pend = NONE; h.switchBeat = 1e30; h.handSet = false;
      // we came in part of the way through: a note that should be sounding by now joins in for the rest of its length
      if (change && !still && h.cur >= 0 && sw > h.origin + 1e-6 && h.type != T_LOOP && h.type != T_OMEN) { SeqCtx c{h.origin, swing, t.mac[f0 / CHUNK][M_DENSITY], song.lap, h.twice(), h.plain()}; bool kit = h.type == T_HAMMER || h.type == T_MAW; Ev last[LANES]; bool is[LANES] = {false}; double when[LANES]; for (double &w : when) w = -1e30; hitsBetween(h.letters[h.cur & 7], std::max(h.origin, sw - (kit ? 128 : 16.5)), sw - 1e-6, c, [&](Ev e) { double gone = sw - e.beat, more = h.lasts(e) - gone; if (kit) { is[e.lane] = false; when[e.lane] = e.beat; } if (more < .06) return; e.frame = at(sw); e.late = (float)gone; e.flags &= ~SF_SLIDE; if (kit) { last[e.lane] = e; is[e.lane] = true; } else { e.beat = sw; e.gate = (float)more; put(e); } }); for (int l = 0; l < LANES; l++) if (is[l]) { bool cut = false; for (int m = 0; m < LANES; m++) cut |= m != l && h.group(l) && h.group(m) == h.group(l) && when[m] > when[l]; if (!cut) put(last[l]); } }        // not one that another pad has cut off since
      span(sw, b1);
    } else span(b0, b1);
    Live *due[64]; int nd = 0; for (Live &l : live) if (l.slot == h.slot && l.at < b1) { int j = nd++; while (j > 0 && (due[j - 1]->at > l.at || (due[j - 1]->at == l.at && due[j - 1]->n > l.n))) { due[j] = due[j - 1]; j--; } due[j] = &l; }        // in the order you pressed them
    for (int z = 0; z < nd; z++) { Live &l = *due[z]; Ev e{}; e.frame = at(std::max(l.at, b0)); e.midi = l.midi; e.beat = l.at; e.vel = l.vel; e.gate = 1e5f; e.live = 1; e.lane = l.on ? 0 : LANE_KEYUP; if (h.type == T_HAMMER || h.type == T_OMEN || h.type == T_MAW) e.lane = l.on ? (uint8_t)(l.midi & 7) : LANE_KEYUP; if (l.cut) e.flags = 128; put(e); l.slot = -1; }
    for (int i = first + 1; i < h.nev; i++) { Ev e = h.ev[i]; int j = i - 1; while (j >= first && h.ev[j].frame > e.frame) { h.ev[j + 1] = h.ev[j]; j--; } h.ev[j + 1] = e; }
  }

  // ---------------------------------------------------------------- the clock: lay out this buffer before any sound is made
  void layout(int n) {
    t.frames = n; t.chunks = (n + CHUNK - 1) / CHUNK; t.swing = swing; t.still = still; const Nerve *nv = nullptr; for (Head *h : head) if (h) { h->nev = 0; if (h->type == T_NERVE) nv = (Nerve *)h; }
    static const float DEF[8] = {0, 0, 0, 0, 0, 0, 0, 0}; (void)DEF; auto rate = [&](int i, int d) { return beatsOf(nv ? (int)nv->val[i] : d); };
    float kb = std::exp(-CHUNK / (float)(.09 * sr)); t.lines = 0;
    for (int c = 0; c < t.chunks; c++) {
      int f0 = c * CHUNK, m = std::min(CHUNK, n - f0); bpm += (bpmT - bpm) * (1 - kb); if (std::fabs(bpm - bpmT) < 1e-4) bpm = bpmT; pace = song.pace(beat); t.bps = bpm * pace / 60; double b0 = beat, b1 = beat + m * t.bps / sr; t.b[c] = b0;
      const double bpf = (b1 - b0) / m; int lf = f0; double lp = still ? 1e12 : song.pos(b0); song.now = b0; auto lay = [&](int to) { if (to <= lf) return; Line &l = t.line[std::min(t.lines, MAXCH * 2 - 1)]; l = {lf, to - lf, lp, bpf, std::fabs(lp - lineAt) > 2.5 * bpf, song.at0[song.cur], (float)song.len(song.cur), song.lap}; t.lines = std::min(t.lines + 1, MAXCH * 2); lineAt = lp + (to - lf) * bpf; lf = to; };
      if (still) { if (song.jump >= 0) { song.turn(b0); turned(b0); } } else while (song.boundary() < b1) { double at = std::max(song.boundary(), b0); lay(clampv(f0 + (int)((at - b0) / bpf), f0, f0 + m)); song.turn(at); turned(at); lp = song.pos(at); }
      lay(f0 + m); const double org = still ? stillOrg : song.start; t.org[c] = org; if (!still) trip = song.start - song.at0[song.cur] - song.over; t.trip[c] = trip; song.macros(b1); for (int i = 0; i < MACROS; i++) t.mac[c][i] = song.mac[i]; if (c == 0) for (int i = 0; i < MACROS; i++) t.mac[0][i] = song.mac[i];
      double p = b0 - org, g0 = std::floor(p / STEP_BEATS + 1e-9), g1 = std::floor((b1 - org) / STEP_BEATS + 1e-9); t.stepEdge[c] = g1 != g0 || p < 1e-6 || still;
      if (std::floor(p / 4 + 1e-9) != std::floor((b1 - org) / 4 + 1e-9) || p < 1e-6 || still) { t.scale = song.sec[song.cur].scale; t.root = song.sec[song.cur].root; }     // a new key lands on the bar
      // the heads that live on the board
      float kA = 0; int kF = -1;
      /* A kick heard in an audio track (heads.h, HitEar), one buffer and 14 ms after it fell: in the drums if the song has any, else in whatever there is. It opens the nodes that breathe with the kick. It does
         not duck anything: what dips under the kick dips under the drum machine's, which is known to the frame, and a mix must not change because a stem was listened to */
      if (c == 0) { bool drums = false; for (int i = 0; i < USERHEADS; i++) if (Head *h = head[i]; h && !h->mute) drums |= h->type == T_HAMMER || h->type == T_MAW || (h->type == T_TRACK && ((Track *)h)->drum);
        for (int i = 0; i < USERHEADS; i++) if (Head *h = head[i]; h && h->type == T_TRACK) { Track *tr = (Track *)h; const float k = tr->kicked.exchange(0, std::memory_order_relaxed); if (k > 0 && !h->mute && h->val[P_LEVEL] > -50 && (tr->drum || !drums)) earTau = 0; } }
      for (int i = 0; i < USERHEADS; i++) if (Head *h = head[i]) { int was = h->nev; notes(*h, b0, b1, f0, m); if ((h->type == T_HAMMER || h->type == T_MAW) && !h->mute && h->val[P_LEVEL] > -50) { const PadPlayer &pd = h->type == T_HAMMER ? ((Hammer *)h)->pads : ((Maw *)h)->pads; for (int e = was; e < h->nev; e++) { int l = h->ev[e].lane; if (l >= LANES || h->ev[e].vel <= .3f || h->ev[e].late > 0 || pd.muted(l)) continue; float a = h->type == T_HAMMER ? (l == 0 ? 1.f : l == 1 ? .55f : 0.f) : pd.cur && pd.cur->p[l].push ? 1.f : 0.f; if (a > 0) { kA = a; kF = h->ev[e].frame - f0; } } } }
      stopNow = false;
      float dB = (float)(t.bps / sr);        // the pump: Mixxer's sidechain curve, set off by the kick itself
      earTau += dB * m;
      for (int i = 0; i < m; i++) { if (i == kF) { kickTau = 0; kickAmt = kA; } float u = kickTau / .55f, d = u < 1 ? pumpShape(u, 1.7f) * std::min(1.f, kickTau / (dB * .0015f * (float)sr)) : 0; t.duck[f0 + i] = d * kickAmt; kickTau += dB; }
      // what the cables carry
      double q = b0 - org; float kr = nv ? nv->val[N_KREL] : .6f; auto hash = [](double x) { x = x * .1031; x -= std::floor(x); x *= x + 33.33; x *= x + x; return (float)(x - std::floor(x)); };
      float *s = t.src[c]; s[0] = .5f + .5f * lfo(q / rate(N_R1, R_2B), nv ? (int)nv->val[N_S1] : 0, 2); s[1] = .5f + .5f * lfo(q / rate(N_R2, R_8D), nv ? (int)nv->val[N_S2] : 1, 4);
      s[2] = clampv((float)((b0 - song.start) / (song.end - song.start)), 0.f, 1.f); s[3] = hash(std::floor((b0 + 4096) / rate(N_RH, R_8)) * 7.13 + .37); double dp = q / rate(N_RD, R_4B) + song.lap * 17, df = std::floor(dp); float du = (float)(dp - df); du = du * du * (3 - 2 * du); s[4] = lerpf(hash(df * 3.71 + 1.9), hash((df + 1) * 3.71 + 1.9), du); s[5] = std::max(kickTau < kr ? pumpShape(kickTau / kr, 1.4f) : 0.f, earTau < kr ? pumpShape(earTau / kr, 1.4f) : 0.f);
      if (still) { const double d = b1 - b0; song.slide(d); ledFor += d; for (Head *h : head) if (h) { h->origin += d; h->pendOrigin += d; if (h->switchBeat < 1e29) h->switchBeat += d; } } else leads(b0, b1);
      beat = b1;
    }
    t.lap = song.lap; t.fresh = fresh; t.b[t.chunks] = beat; t.secStart = song.start; t.secEnd = song.boundary();
  }
  void leads(double b0, double b1) {         // what announces the next section: risers, rolls and the hand-off fill
    if (!song.leads()) return; const Section &s = song.sec[song.cur], &nx = song.sec[song.next]; double end = song.boundary();
    for (int i = 0; i < USERHEADS; i++) if (head[i] && head[i]->type == T_OMEN) { Omen &o = (Omen &)*head[i]; if (o.val[O_AUTO] < .5f || ledFor == song.start) break; double len = std::min<double>(o.val[O_LENGTH], end - song.start), at = end - len; if (at >= b0 && at < b1) { ledFor = song.start; if (s.omen & LEAD_RISER) o.fire(X_RISER, at, end, true); if (s.omen & LEAD_ROLL) o.fire(X_ROLL, at, end, true); if (s.omen & LEAD_REV) o.fire(X_REVCRASH, std::max(at, end - 4), end, true); } break; }
    if (head[H_GLITCH]->val[G_AUTO] > .5f && s.fill >= 0 && s.fill < NGLX && song.jump < 0) { double len = s.fill == G_SWEEP || s.fill == G_GATE ? 8 : s.fill == G_STOP ? head[H_GLITCH]->val[G_STOPLEN] : s.fill == G_ROLL || s.fill == G_HALF || s.fill >= G_SCRATCH ? 4 : 1, at = end - len; if (at >= b0 && at < b1) { Gl &g = glx[s.fill]; if (!g.on) { g.autoOn = true; g.at = at; g.until = s.fill >= G_SCRATCH ? end : 1e30; g.len = len; } } }
    (void)nx;
  }

  // ---------------------------------------------------------------- the record: what a needle hears that doesn't run the way it was made
  void letGo() { hand.on = false; hand.until = song.start + std::ceil(beat - song.start + .5 - 1e-6); }          // it runs on from there, and on the next beat that is at least half a beat off it is where everybody else is
  // The mix as it was `back` frames ago, going by at s times its speed. A fast one takes in several frames at once, or it would whistle. As from a real one, what comes out goes with the speed: nothing when it stands still, and upside down when it runs backwards, so that nothing breaks where it turns
  void needle(double back, double s, float &l, float &r) const {
    const double q = std::fabs(s); const int N = clampv((int)std::ceil(q - .05), 1, 12); float x = 0, y = 0;
    for (int k = 0; k < N; k++) { const double p = clampv(back + (k - (N - 1) * .5) * q / N, 0., (double)GN - 8); const int i = (int)p; const float f = (float)(p - i); const int a = (gW - i) & (GN - 1), z = (a - 1) & (GN - 1); x += gL[a] + (gL[z] - gL[a]) * f; y += gR[a] + (gR[z] - gR[a]) * f; }
    const double t = clampv(s * 2.6, -1., 1.); const float g = (float)(t * (1.5 - .5 * t * t)) / N; l = x * g; r = y * g;
  }
  // How many frames ago beat x was, and which beat it was k frames ago. b: the beat it is now, db: how much of one a frame is. The tempo may have moved since, so this is looked up: worked out from the tempo
  // of now, a needle that lies a bar behind would leap with every change of it, and every leap is a click
  double mark(int j) const { return gB[(size_t)(((gW / GM) - j) & (GN / GM - 1))]; }
  double ago(double x, double b, double db) const {
    const double k = (b - x) / db, all = GN - 8; const int h = gW & (GM - 1); if (k <= 0) return k; int lo = 0, hi = GN / GM - 2; if (mark(hi) > x) return all; while (lo < hi) { const int j = (lo + hi) / 2; if (mark(j) <= x) hi = j; else lo = j + 1; }
    const double a = mark(lo), z = lo ? mark(lo - 1) : b, from = h + lo * (double)GM, to = lo ? from - GM : 0; return a < -1e29 || z <= a ? std::min(k, all) : std::min(all, from - (x - a) / (z - a) * (from - to));
  }
  double then(double k, double b, double db) const { const int h = gW & (GM - 1); if (k <= h) return b - k * db; /* that near, it is the tempo of now */ const int j = std::min((int)((k - h) / GM), GN / GM - 3); const double a = mark(j), z = mark(j + 1); return z < -1e29 ? b - k * db : a + (z - a) * ((k - h) / GM - j); }
  // Where the record is after e beats, from where it was taken hold of. scratched: four beats of it, over the last A beats that were heard, always back at the beat; cut: and when nothing is let through. rewound: pulled back over L beats, by no more than `most`
  static double scratched(double e, double A, bool &cut) {
    auto there = [](double x) { x = clampv(x, 0., 1.); return .5 - .5 * std::cos(M_PI * x); }; auto stroke = [](double x) { return .5 - .5 * std::cos(2 * M_PI * x); }; const int beat = (int)std::floor(e) & 3; const double u = e - std::floor(e); double h = 0; cut = false;
    switch (beat) { case 0: h = stroke(u * 2); break; case 1: h = u < .25 ? there(u * 4) : 1 - there((u - .25) / .75); cut = u >= .25 && ((0b01011011 >> (int)(u * 8)) & 1) == 0; break; case 2: h = u < .5 ? stroke(u * 4) : stroke((u - .5) * 2); break; default: { const double w = (u - .25) * 4; h = u < .25 ? there(u * 4) : 1 - (std::floor(w) + there(w - std::floor(w))) / 3; } }
    return -A * h;
  }
  static double rewound(double e, double L, double most) { const double h = std::min(.25, L * .15); if (e < h) return e - e * e / (2 * h); const double w = clampv((e - h) / (L - h), 0., 1.), T = clampv((L - h) * 3.8, 0., most); return h * .5 - T * .5 * (1 - std::cos(M_PI * std::pow(w, 1.15))); }

  // ---------------------------------------------------------------- the glitch box (Mixxer's Multi FX): reads back through the last eleven seconds
  void glitch(float *L, float *R, int n) {
    Head &h = *head[H_GLITCH]; float lev = db2lin(h.val[P_LEVEL]); double db = t.bps / sr;
    for (int i = 0; i < n; i++) {
      const int c = std::min(i / CHUNK, t.chunks - 1); if (i == c * CHUNK) db = (t.b[c + 1] - t.b[c]) / std::min(CHUNK, n - i);          /* every chunk has a tempo of its own */ const double b = t.b[c] + (i - c * CHUNK) * db; float l = L[i], r = R[i]; gL[gW] = l; gR[gW] = r; if (!(gW & (GM - 1))) gB[(size_t)(gW / GM)] = b;
      for (int k = 0; k < NGLX; k++) { Gl &g = glx[k]; if (b >= g.at) { g.at = 1e30; if ((g.want || g.autoOn) && !g.on) { g.from = b; g.most = (GN - 9000) * db; } g.on = g.want || g.autoOn; if ((g.want || (g.on && k == G_REWIND)) && reads(k)) for (int j = 0; j < NGLX; j++) if (j != k && reads(j)) glx[j].on = glx[j].want = glx[j].autoOn = false; } if (b >= g.until) { g.until = 1e30; g.autoOn = false; g.on = g.want; } }
      int act = -1; for (int k = 0; k < NGLX; k++) if (glx[k].on && reads(k)) act = k; if (hand.live) { if (b >= hand.until) { hand.live = false; hand.until = 1e30; } else act = NGLX; }
      double was = gD, rate = 1; float env = 1; gD = 0;
      if (act >= G_SCRATCH) {
        double e, v;
        if (act == NGLX) {          // by hand: it follows as quickly as a hand can move, and let go it is up to speed again in no time
          const double w = 2 * M_PI * 14 / sr; if (hand.on) hand.v += w * w * (hand.to - hand.P) / db - 2 * w * hand.v; else hand.v += (1 - hand.v) / (.05 * sr); hand.P += hand.v * db; const double low = then(GN - 9000, b, db); if (hand.P > b) { hand.P = b; hand.v = std::min(hand.v, 1.); } else if (hand.P < low) { hand.P = low; hand.v = std::max(hand.v, 1.); } gD = b - hand.P; v = hand.v;
        } else {
          e = std::max(0., b - glx[act].from); bool cut = false; glx[act].x += (1 - glx[act].x) * .02f; const double L = glx[act].len; auto P = [&](double x) { return act == G_REWIND ? rewound(x, L, glx[act].most - L) : scratched(x, 2 * beatsOf((int)h.val[G_SLICE]), cut); };
          const double p = P(e); gD = (act == G_REWIND ? e : std::fmod(e, 4.)) - p; v = (P(e + db) - p) / db; P(e); if (act == G_REWIND) env = clampv((float)((1 - e / L) / .04), 0.f, 1.f) * .9f; cutG += ((cut ? 0.f : 1.f) - cutG) * .012f; env *= cutG;
        }
        needle(ago(b - gD, b, db), v, l, r); l *= env; r *= env; rate = v;
      } else if (act >= 0) {
        double e = b - glx[act].from, d = 0, w = 1, s = 1; float fl = (float)(.0016 * t.bps);       // d: how many beats back to read; w: where in the slice; s: slice length
        float s0 = beatsOf((int)h.val[G_SLICE]), rise = h.val[G_RISE];
        switch (act) {
          case G_STUT: s = s0; w = std::fmod(e, s); d = e - w; break;
          case G_ROLL: { int q = std::min(3, (int)(std::fmod(e, 4.0))); s = s0 * 2 / (1 << q); double loc = std::fmod(e, 4.0) - q; w = std::fmod(loc, s); double rt = std::exp2(rise * std::min(e, 4.0) / 4 / 12); d = e - std::fmod(w * rt, s); break; }
          case G_STOP: { double len = h.val[G_STOPLEN], u = std::min(1.0, e / len); d = e - (1 - std::pow(1 - u, 2.5)) / 2.5 * len; env = clampv((float)((1 - u) / .12), 0.f, 1.f); w = 1; s = 2; break; }
          case G_REV: s = 2; w = std::fmod(e, s); d = 2 * w; break;
          case G_HALF: s = 4; w = std::fmod(e, s); d = w * .5; break;
        }
        env *= clampv((float)std::min(w / fl + (e < s && act != G_REV ? 1 : 0), (s - w) / fl), 0.f, 1.f); const double back = std::max(0., ago(b - d, b, db)); int bi = (int)back; float bf = (float)(back - bi); int a = (gW - bi) & (GN - 1), z = (a - 1) & (GN - 1);
        glx[act].x += (1 - glx[act].x) * .02f; l = (gL[a] + (gL[z] - gL[a]) * bf) * env; r = (gR[a] + (gR[z] - gR[a]) * bf) * env; gD = d; rate = std::fabs(d - was) < 9 * db ? 1 - (d - was) / db : 1;
      }
      if (act != gMode) { if (std::max(act, gMode) >= G_SCRATCH) { xD = was; xV = gRate; xT = gTurn; xE = gEnv; xf = 1; } gMode = act; gTurn = 0; } else gTurn = (float)rate - gRate; gRate = (float)rate; gEnv = env;
      if (xf > 0) { float p, q; xV += xT; xT *= .985f; xD += (1 - xV) * db;          /* it goes on the way it was going: stopped dead where the record turns, there would be a corner in the sound */ needle(ago(b - xD, b, db), xV, p, q); const float w = xf * xf * (3 - 2 * xf); l += (p * xE - l) * w; r += (q * xE - r) * w; xf -= 1 / (.005f * (float)sr); }          // where the record is taken, and where it is let go, one gives way to the other
      for (int k = 0; k < NGLX; k++) if (!glx[k].on) glx[k].x *= .9996f; else if (!reads(k)) glx[k].x += (1 - glx[k].x) * .004f;
      if (glx[G_GATE].on) { int st = (int)std::floor((b - t.org[c]) / STEP_BEATS) & 15; float tg = (gatePattern((int)h.val[G_PATTERN]) >> st) & 1 ? 1.f : 0.f; gateG += (tg - gateG) * (tg > gateG ? .012f : .0016f); } else gateG += (1 - gateG) * .01f;
      l *= gateG; r *= gateG;
      if (glx[G_CRUSH].on) { float bits = h.val[G_BITS], q = std::exp2(bits - 1); int ds = std::max(1, (int)((14 - bits) * 1.3f)); if (--crC <= 0) { crC = ds; crH[0] = std::round(clampv(l, -1.f, 1.f) * q) / q; crH[1] = std::round(clampv(r, -1.f, 1.f) * q) / q; } l = crH[0]; r = crH[1]; }
      float sw = glx[G_SWEEP].on ? h.val[G_CUT] * std::pow(18000.f / h.val[G_CUT], std::pow(1 - clampv((float)((b - glx[G_SWEEP].from) / 6), 0.f, 1.f), 1.6f)) : 18000.f; if ((i & 15) == 0) { sweepF += (sw - sweepF) * (glx[G_SWEEP].on ? .05f : .02f); if (sweepF < 17000) { swL.set(F_LP24, sweepF, .28f, (float)sr); swR.set(F_LP24, sweepF, .28f, (float)sr); } }
      if (sweepF < 17000) { l = swL.tick(l); r = swR.tick(r); }
      // a DIP hand-off: the last beat falls away so the next one lands
      const Section &s = song.sec[song.cur]; float dg = 1; if (!still && s.hand == HAND_DIP && song.jump < 0 && song.leads()) { float u = (float)(b - (song.end - 1)); if (u > 0 && u < 1) dg = 1 - .88f * std::min(1.f, u * 2.2f); } dipG += (dg - dipG) * (dg > dipG ? .05f : .004f); l *= dipG; r *= dipG;
      gW = (gW + 1) & (GN - 1); L[i] = l * lev; R[i] = r * lev;
    }
    if (hand.on && (hand.seen += n) > 1.5 * sr) letGo();          /* nobody has said for a while that they still hold it */ view.back.store((float)gD, std::memory_order_relaxed); view.rate.store(gRate, std::memory_order_relaxed);
    for (int k = 0; k < NGLX; k++) view.glx[k].store(glx[k].on ? std::max(glx[k].x, .05f) : 0.f, std::memory_order_relaxed);
  }

  // ---------------------------------------------------------------- the way out
  void finish(float *L, float *R, int n) {
    Head &h = *head[H_OUT]; float S = (float)sr; if (std::fabs(h.val[M_LOW] - lsV) > .01f) { lsV = h.val[M_LOW]; Biquad b; b.set(BQ_LS, 90, sr, .71, lsV); cpy(lsL, b); cpy(lsR, b); } if (std::fabs(h.val[M_HIGH] - hsV) > .01f) { hsV = h.val[M_HIGH]; Biquad b; b.set(BQ_HS, 7000, sr, .71, hsV); cpy(hsL, b); cpy(hsR, b); } if (std::fabs(h.val[M_MONO] - moV) > .5f) { moV = h.val[M_MONO]; Biquad b; b.set(BQ_HP, std::max(10.f, moV), sr, .5412); cpy(mo1, b); b.set(BQ_HP, std::max(10.f, moV), sr, 1.3066); cpy(mo2, b); }
    float lev = db2lin(h.val[P_LEVEL]), push = db2lin(h.val[M_PUSH]), gl = h.val[M_GLUE], wd = h.val[M_WIDTH], sat = h.val[M_SAT]; lim.ceil = db2lin(h.val[M_CEIL]); (void)S;
    for (int i = 0; i < n; i++) {
      float l = hsL.tick(lsL.tick(L[i] * lev)), r = hsR.tick(lsR.tick(R[i] * lev)), m = .5f * (l + r), s = mo2.tick(mo1.tick(.5f * (l - r))) * wd; l = m + s; r = m - s;
      float g = glue.tick(std::max(std::fabs(l), std::fabs(r))); g = 1 + (g * 1.18f - 1) * gl; l *= g * push; r *= g * push;
      float dl = l, dr = r; l = dcL.tick(satL.tick(l, [](float x) { return shape(W_TAPE, x, .9f, 0); })); r = dcR.tick(satR.tick(r, [](float x) { return shape(W_TAPE, x, .9f, 0); })); l = d1.tick(dl) * (1 - sat) + l * sat * 1.22f; r = d2.tick(dr) * (1 - sat) + r * sat * 1.22f;
      lim.tick(l, r); L[i] = l; R[i] = r; chg = std::min(chg, lim.gr);
    }
    view.glue.store(glue.gr, std::memory_order_relaxed);
  }
  Delay23 d1, d2; static void cpy(Biquad &a, const Biquad &b) { a.b0 = b.b0; a.b1 = b.b1; a.b2 = b.b2; a.a1 = b.a1; a.a2 = b.a2; }

  // ---------------------------------------------------------------- one device buffer
  void process(float *oL, float *oR, int n, bool deviceVolume = true) {
    uint64_t t0 = mach_absolute_time(); rounds.fetch_add(1, std::memory_order_acq_rel); Cmd c; while (in.pop(c)) apply(c); n = std::min(n, MAXF); layout(n); nodeLay();
    Head *list[USERHEADS], *inSlot[USERHEADS]; int nh = 0; lag = 0; for (int i = 0; i < USERHEADS; i++) if (head[i]) { inSlot[nh] = head[i]; list[nh++] = head[i]; lag = std::max(lag, head[i]->rack.lag()); }
    for (int i = 1; i < nh; i++) { Head *x = list[i]; int j = i - 1; while (j >= 0 && list[j]->cost < x->cost) { list[j + 1] = list[j]; j--; } list[j + 1] = x; }    // heaviest first
    jobs = list; pool.run([](void *e, int i) { Engine *E = (Engine *)e; uint64_t a = mach_absolute_time(); Head &q = *E->jobs[i]; q.run(E->t); E->gear(q, q.L.data(), q.R.data()); if (q.insert) q.insert->process(q.L.data(), q.R.data(), E->t.frames, E->t); for (float *x : {q.L.data(), q.R.data()}) for (int f = 0; f < E->t.frames; f++) if (!(std::fabs(x[f]) < 64.f)) x[f] = 0;      /* a plug-in's broken sample must not get into a filter, where it would stay */ q.even.run(q.L.data(), q.R.data(), E->t.frames, E->lag - q.rack.lag(), (float)E->sr); E->field(q, q.L.data(), q.R.data()); double s = (mach_absolute_time() - a) * E->tick2s; Head &h = *E->jobs[i]; h.cost = h.cost + ((float)s - h.cost) * .1f; }, this, nh);
    for (int i = 0; i < nh; i++) while (Thing *x = inSlot[i]->retired()) if (!out.push({Trash::THING, x})) break;
    for (Head *h : head) if (h) while (Device *x = h->rack.retired()) if (!out.push({Trash::DEVICE, x})) { h->rack.left[h->rack.nl++] = x; break; }
    std::fill(mL.begin(), mL.begin() + n, 0.f); std::fill(mR.begin(), mR.begin() + n, 0.f); std::fill(eL.begin(), eL.begin() + n, 0.f); std::fill(eR.begin(), eR.begin() + n, 0.f); std::fill(sM.begin(), sM.begin() + n, 0.f);
    bool solo = false; for (int i = 0; i < nh; i++) solo |= list[i]->solo && !list[i]->dying;
    for (int i = 0; i < nh; i++) mix(*inSlot[i], solo, n);                      // always in slot order, so every run adds up the same
    for (int i : {H_ECHO, H_SPACE, H_GLITCH, H_OUT}) head[i]->run(t); returns(n); listen(n); glitch(mL.data(), mR.data(), n); for (int i : {H_GLITCH, H_OUT}) field(*head[i], mL.data(), mR.data()); gear(*head[H_OUT], mL.data(), mR.data()); finish(mL.data(), mR.data(), n);
    master.push(mL.data(), mR.data(), n); float pl = 0, pr = 0; float vt = deviceVolume ? db2lin(head[H_OUT]->val[M_VOL]) : 1.f, hk = 1 - std::exp(-1.f / (.03f * (float)sr)); if (!deviceVolume) outV = 1;
    for (int i = 0; i < n; i++) { hushG += ((hush ? 0.f : 1.f) - hushG) * hk; outV += (vt - outV) * hk; pl = std::max(pl, std::fabs(mL[i])); pr = std::max(pr, std::fabs(mR[i])); oL[i] = mL[i] * hushG * outV; oR[i] = mR[i] * hushG * outV; }
    if (click && !still) for (int i = 0; i < n; i++) { int c = std::min(i / CHUNK, t.chunks - 1), m = std::min(CHUNK, n - c * CHUNK); double b = t.b[c] + (t.b[c + 1] - t.b[c]) * (i - c * CHUNK) / m - t.org[c] - (LATE + lag) * t.bps / sr, f = std::floor(b + 1e-9); float s = (float)((b - f) / t.bps); if (s < .05f) { float y = std::sin(TAU * (((int64_t)f & 3) ? 1250.f : 1870.f) * s) * std::exp(-s / .009f) * .32f * outV; oL[i] += y; oR[i] += y; } }       // the metronome: worked out from the beat like everything else, as late as the rest of the mix, and never recorded
    publish(n, pl, pr, t0); rounds.fetch_add(1, std::memory_order_acq_rel);
  }
  Head **jobs = nullptr; double tick2s = 0; std::atomic<uint32_t> rounds{0};                          // odd while a buffer is being made, so a reader can tell when every tap is at the same place
  bool ndKeep = false;                       // the song has a node, switched on, that plays the past back: every head keeps what came in
  void nodeLay() {
    const int N = nodes && nodes->on ? nodes->count : 0; ndKeep = false; for (int i = 0; i < N; i++) ndKeep |= nodes->n[i].on && (nodes->n[i].kind == ND_HALF || nodes->n[i].kind == ND_ROLL); for (int c = 0; c < t.chunks; c++) for (int i = 0; i < N; i++) { const Node &q = nodes->n[i]; nodeAt(q, t.b[c] - t.trip[c], ndx[c][i], ndy[c][i]); nda[c][i] = !q.on ? 0 : q.amt * (1 - q.pulse + q.pulse * std::min(1.f, t.src[c][5] * 1.15f)); }
    auto R = std::memory_order_relaxed; const int l = t.chunks - 1; view.nodeN.store(N, R); view.trip.store(trip, R); for (int i = 0; i < N; i++) { view.ndx[i].store(ndx[l][i], R); view.ndy[i].store(ndy[l][i], R); view.nda[i].store(nda[l][i], R); }
  }
  void gear(Head &h, float *L, float *R) { if (h.rack.n) h.rack.run(L, R, t.frames, t.b, t.org, t.stepEdge, t.duck, t.bps, t.lap, t.still); }       // the devices on it
  void field(Head &h, float *L, float *R) {  // everything in reach of this module, on its sound
    NodeFx &x = *h.nfx; const int N = nodes && nodes->on && nodes->has[h.slot] ? nodes->count : 0; bool near = x.awake; for (int i = 0; i < N && !near; i++) near = nodeReach(nodes->n[i], ndx[0][i], ndy[0][i], nodes->seat[h.slot]) > 0 || nodeReach(nodes->n[i], ndx[t.chunks - 1][i], ndy[t.chunks - 1][i], nodes->seat[h.slot]) > 0; if (!near) { if (ndKeep) x.remember(L, R, t.frames); else x.filled = 0; return; }
    for (int c = 0; c < t.chunks; c++) {
      const int f = c * CHUNK, m = std::min(CHUNK, t.frames - f); float want[NKINDS] = {0}, tn[NKINDS] = {0}, w[NKINDS] = {0};
      for (int i = 0; i < N; i++) { const Node &q = nodes->n[i]; const float a = nda[c][i] * nodeReach(q, ndx[c][i], ndy[c][i], nodes->seat[h.slot]); if (a <= 0) continue; want[q.kind] = 1 - (1 - want[q.kind]) * (1 - std::min(a, 1.f)); tn[q.kind] += q.tone * a; w[q.kind] += a; }
      for (int k = 0; k < NKINDS; k++) if (w[k] > 0) tn[k] /= w[k]; x.run(L + f, R + f, m, t.b[c] - t.trip[c], (t.b[c + 1] - t.b[c]) / m, want, tn, (float)sr, ndKeep);
    }
    for (int k = 0; k < NKINDS; k++) x.shown[k].store(x.now[k], std::memory_order_relaxed);
  }
  void mix(Head &h, bool solo, int n) {
    bool aud = !h.mute && (!solo || h.solo) && !h.dying && h.type != T_NERVE; float lv = h.val[P_LEVEL] <= -59.5f ? 0 : db2lin(h.val[P_LEVEL]), tg = aud ? lv : 0, an = (h.val[P_PAN] + 1) * .25f * PI, pl = std::cos(an) * 1.41421356f * tg, pr = std::sin(an) * 1.41421356f * tg, se = h.val[P_ECHO], ss = h.val[P_SPACE], dk = h.val[P_DUCK]; se *= se; ss *= ss; NodeFx &fx = *h.nfx; if (fx.awake) { se = std::min(1.2f, se + fx.now[ND_RIPPLE] * fx.now[ND_RIPPLE] * .9f); ss = std::min(1.2f, ss + fx.now[ND_FOG] * fx.now[ND_FOG] * .9f); } float dry = fx.dry; const float dt = fx.awake ? fx.dryTo : 1;
    float k = 1 - std::exp(-1.f / (.006f * (float)sr)), g0 = h.lastPan[0], g1 = h.lastPan[1], s0 = h.lastSend[0], s1 = h.lastSend[1], pk = 0; float *L = h.L.data(), *R = h.R.data(), *A = h.A.data(); float lc = h.val[P_LOWCUT]; if (std::fabs(lc - h.lcF) > h.lcF * .002f) { h.lcF = lc; Biquad b; b.set(BQ_HP, lc, sr, .7071); cpy(h.lcL, b); cpy(h.lcR, b); } bool cut = lc > 21;
    if (std::fabs(pl - g0) + std::fabs(pr - g1) < 3e-5f) { g0 = pl; g1 = pr; } for (int i = 0; i < n; i++) { g0 += (pl - g0) * k; g1 += (pr - g1) * k; s0 += (se - s0) * k; s1 += (ss - s1) * k; float d = 1 - dk * t.duck[i], xl = L[i], xr = R[i]; if (cut) { xl = h.lcL.tick(xl); xr = h.lcR.tick(xr); } float l = xl * g0 * d, r = xr * g1 * d; if (!(std::fabs(l) < 16.f)) l = 0; if (!(std::fabs(r) < 16.f)) r = 0; dry += (dt - dry) * k; const float l1 = l * dry, r1 = r * dry; L[i] = l1; R[i] = r1; mL[i] += l1; mR[i] += r1; eL[i] += l * s0; eR[i] += r * s0; sM[i] += (l + r) * .5f * s1 + A[i] * (g0 + g1) * .5f; pk = std::max(pk, std::max(std::fabs(l1), std::fabs(r1))); }
    fx.dry = std::fabs(dt - dry) < 1e-5f ? dt : dry; h.lastPan[0] = g0; h.lastPan[1] = g1; h.lastSend[0] = s0; h.lastSend[1] = s1; h.tap.push(L, R, n); h.peak.store(std::max(pk, h.peak.load(std::memory_order_relaxed)), std::memory_order_relaxed);
    if (h.dying && g0 < 1e-4f && g1 < 1e-4f) { for (int i = 0; i < USERHEADS; i++) if (head[i] == &h) { head[i] = nullptr; out.push({Trash::HEAD, &h}); } }
  }
  void listen(int n) {                       // the sample you are trying out, on the same clock, with the song turned down if you asked
    if (ear.p.cur || ear.p.busy() || ear.g < .999f || ear.want < 1) {
      std::fill(ear.L.begin(), ear.L.begin() + n, 0.f); std::fill(ear.R.begin(), ear.R.begin() + n, 0.f); for (int c = 0; c < t.chunks; c++) { int f = c * CHUNK, m = std::min(CHUNK, n - f); Line a = {f, m, t.b[c] - ear.from, (t.b[c + 1] - t.b[c]) / m, false}; ear.p.run(&ear.L[f], &ear.R[f], a); }
      float k = 1 - std::exp(-1.f / (.04f * (float)sr)); for (int i = 0; i < n; i++) { ear.g += (ear.want - ear.g) * k; mL[i] = mL[i] * ear.g + ear.L[i]; mR[i] = mR[i] * ear.g + ear.R[i]; } if (ear.want == 1 && ear.g > .9995f) ear.g = 1;
    }
    while (Thing *x = ear.p.retired()) if (!out.push({Trash::THING, x})) break; double p = t.b[t.chunks] - ear.from; view.ear.store(!ear.p.cur ? -1.f : p < 0 ? -2.f : (float)(p / ear.len - std::floor(p / ear.len)), std::memory_order_relaxed);
  }
  Ramp echoLv, spaceLv;
  void returns(int n) {
    Head &e = *head[H_ECHO], &s = *head[H_SPACE]; float el = e.val[P_LEVEL] <= -59.5f ? 0 : db2lin(e.val[P_LEVEL]), sl = s.val[P_LEVEL] <= -59.5f ? 0 : db2lin(s.val[P_LEVEL]); dly.times((float)(beatsOf((int)e.val[E_LEFT]) / t.bps), (float)(beatsOf((int)e.val[E_RIGHT]) / t.bps)); dly.tone(e.val[E_LOW], e.val[E_HIGH]);
    float fb = e.val[E_FEED], cr = e.val[E_CROSS], wo = e.val[E_WOW], fl = e.val[E_FLUT], sa = e.val[E_SAT], ed = e.val[E_DUCK], es = e.val[E_SPACE] * e.val[E_SPACE], sd = s.val[V_DUCK], pk = 0, pk2 = 0;
    for (int i = 0; i < n; i++) dly.tick(eL[i], eR[i], fb, cr, wo, fl, sa, e.L[i], e.R[i]); gear(e, e.L.data(), e.R.data()); echoLv.aim(el, n); for (int i = 0; i < n; i++) { const float d = echoLv() * (1 - ed * t.duck[i]); e.L[i] *= d; e.R[i] *= d; } field(e, e.L.data(), e.R.data()); if (e.nfx->awake) es = std::min(1.2f, es + e.nfx->now[ND_FOG] * e.nfx->now[ND_FOG] * .9f);
    for (int i = 0; i < n; i++) { const float yl = e.L[i], yr = e.R[i]; mL[i] += yl; mR[i] += yr; float rl, rr; conv.tick(sM[i] + (yl + yr) * .5f * es, rl, rr); s.L[i] = rl * 1.15f; s.R[i] = rr * 1.15f; pk = std::max(pk, std::max(std::fabs(yl), std::fabs(yr))); } gear(s, s.L.data(), s.R.data()); spaceLv.aim(sl, n); for (int i = 0; i < n; i++) { const float d = spaceLv() * (1 - sd * t.duck[i]); s.L[i] *= d; s.R[i] *= d; } field(s, s.L.data(), s.R.data());
    for (int i = 0; i < n; i++) { mL[i] += s.L[i]; mR[i] += s.R[i]; pk2 = std::max(pk2, std::max(std::fabs(s.L[i]), std::fabs(s.R[i]))); }
    e.tap.push(e.L.data(), e.R.data(), n); s.tap.push(s.L.data(), s.R.data(), n); e.peak = std::max(pk, e.peak.load()); s.peak = std::max(pk2, s.peak.load());
  }
  void publish(int n, float pl, float pr, uint64_t t0) {
    auto R = std::memory_order_relaxed; view.start.store(song.start, R); view.end.store(song.end, R); view.cur.store(song.cur, R); view.next.store(song.next, R); view.jump.store(song.jump, R); view.jumpAt.store(song.jumpAt, R); view.follow.store(song.follow, R); view.lap.store(song.lap, R); view.bpm.store(bpm * pace, R); view.into.store(beat - song.start, R); view.still.store(still, R); for (Head *h : head) if (h) h->into.store(beat - h->origin, R); view.beat.store(beat, R);
    int c = t.chunks - 1; for (int i = 0; i < MACROS; i++) view.mac[i].store(t.mac[c][i], R); for (int i = 0; i < SOURCES; i++) view.src[i].store(t.src[c][i], R); view.duck.store(t.duck[n - 1], R); view.gr.store(chg, R); chg = chg + (1 - chg) * .2f; view.peakL.store(std::max(pl, view.peakL.load(R) * .9f), R); view.peakR.store(std::max(pr, view.peakR.load(R) * .9f), R); view.frames.store(view.frames.load(R) + n, R); view.host.store(t0, R);
    float ld = (float)((mach_absolute_time() - t0) * tick2s / (n / sr)); view.load.store(std::max(ld, view.load.load(R) * .985f), R); if (ld > 1) view.late.fetch_add(1, R);
  }
};

}  // namespace ch
