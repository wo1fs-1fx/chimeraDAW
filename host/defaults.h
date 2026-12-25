// The song the DAW opens with: THREE HEADS, 174 BPM, F phrygian. Also the patterns a newly added head starts with, so a
// head you add has something to play the moment it lands.
#pragma once
#include "model.h"
#include "deep.h"
#include "lays.h"

namespace ch {

inline void patternsFor(HeadM &h, int style) {          // style: 0 by type, 1 a bass that answers, 2 a haunted melody, 3 chords
  auto &L = h.letters; auto D = [&](int l, int lane, const char *s) { drums(L[l].lane[lane], s); }; auto N = [&](int l, int lane, const char *s) { notes(L[l].lane[lane], s); };
  if (h.type == T_HAMMER) {
    D(0, 3, "..-...-...-..?-."); D(0, 7, "...?......g.....|...g......?...g."); D(0, 6, "o...............|................");                                                     // A  far away
    D(1, 0, "x...x...x...x..."); D(1, 2, "....o.......o..."); D(1, 3, "..x...x...x...x."); D(1, 7, "...g..g...g..g..");                                                              // B  gathering
    D(2, 0, "X.........x.....|X.....o...x....."); D(2, 1, "....X..g.g..X..g|....X..g....X.g."); D(2, 3, "x-o-x-o-x-o-x-o-"); D(2, 4, "..............o.|......o........."); D(2, 7, "......?...?.....");   // C  two-step
    D(3, 0, "X.....x...x.....|X..o......x..x.."); D(3, 1, "....X..g.g..X..g|....X..g.g..X.gg"); D(3, 2, "....o.......o..."); D(3, 3, "-o-o-o-o-o-o-o-2"); D(3, 5, "x.o.x.o.x.o.x.o."); D(3, 7, "..?...g...?...g.");  // D  two-step with a ride
    D(4, 0, "X.....x.........|X..x..........o."); D(4, 1, "........X.......|........X....g.g"); D(4, 2, "........o......."); D(4, 3, "x.-.x.-.x.-.x.2-|x.-.x-3.x.-.2.4."); D(4, 7, "...g..g....g..g."); D(4, 4, "............o...|................");  // E  half-time
    D(5, 0, "X.x.......xx....|X.x.......x....."); D(5, 1, "....X..g.g..X..g|....X..g.g....X."); D(5, 3, "-.-.-.-.-.-.-.-."); D(5, 5, "x.o.x.o.x.o.x.o."); D(5, 4, "..........o.....|................"); D(5, 7, "................|..g..g..........");    // F  break
    D(6, 0, "X..x..x...x..x..|X..x..x...x.x.x."); D(6, 1, "....X.......X..g|....X.......X.gg"); D(6, 2, "....o.......o..."); D(6, 3, "xoxoxoxoxoxo2o2o"); D(6, 5, "x...x...x...x..."); D(6, 4, "..o...o...o...o.");                                // G  swarm
    D(7, 0, "X.......x.......|X...x...x.x.x.x."); D(7, 1, "x..x..x.x..x..xx|x.x.xx2.x2x23344"); D(7, 3, "x.x.x.x.x.x.x.x."); D(7, 6, "......o...o...o.|..o...o...o.o.o.");                                                                 // H  fill
    for (int i = 0; i < 32; i++) { static const int T[8] = {4, 4, 2, 2, 0, 0, -3, -3}; L[7].lane[6].s[i].deg = (int8_t)T[i / 4]; } L[0].lane[6].s[0].deg = -3;
  } else if (h.type == T_SERPENT || (h.type == T_PLUGIN && style == 1)) {
    if (style != 1) {
      N(0, 0, "0/32- . . . . . . . . . . . . . . . | . . . . . . . . . . . . . . . .");
      N(1, 0, "0/14- . . . . . . . . . . . . . . . | 1/10- . . . . . . . . . . . 0/3-~ . . .");
      N(2, 0, "0/3! . . 0 . . 0/3 . . . 1/3~ . . 0/2 . . | 0/3! . . 0 . . -1/3 . . . 0/3~ . . 2/2 . .");
      N(3, 0, "0/5! . . . . . . . . . 0/2 . 1/2~ . . . | -2/5! . . . . . . . . . -2/2 . -1/2~ . . .");
      N(4, 0, "0/7! . . . . . . . . . 0/2 . . . 1/2~ . | 0/5 . . . . . -1/2 . -3/6! . . . . . 0 .");
      N(5, 0, "0/1.5- . 0/1.5- . 0/1.5- . 1/1.5- . 0/1.5- . 0/1.5- . -1/1.5- . 0/1.5- .");
      N(6, 0, "0/2! . . 0/2 . . 0/2 . . 0/2 . . 3/2~ . 2/2~ . | 0/2! . . 0/2 . . 0/2 . . 0/2 . . 1/2~ . -1/2~ .");
      N(7, 0, "0/15! . . . . . . . . . . . . . . . | 0/15 . . . . . . . . . . . . . . .");
    } else {
      N(0, 0, "0/30 . . . . . . . . . . . . . . . | . . . . . . . . . . . . . . . .");
      N(1, 0, "0/6 . . . . . . . 1/6 . . . . . . . | 0/6 . . . . . . . -1/6 . . . . . . .");
      N(2, 0, ". . . . . . 0/3! . . 0/1 . . . . 3/2 . | . . . . . . -2/3! . . -2/1 . . . . 1/2~ .");
      N(3, 0, "0/4! . . . . . 0/2 . . . 3/3 . . . 1/2~ . | 0/4! . . . . . 0/2 . . . 4/2 . 3/2~ . 1/2~ .");
      N(4, 0, "0/8! . . . . . . . . . . . 3/1 . 2/1 . | 1/8! . . . . . . . . . 0/1*2 . 0/1*3 . 0/1 .");
      N(5, 0, "0/1 . 0/1 . . 0/1 . . 0/1 . 0/1 . 1/2 . . .");
      N(6, 0, "0/1*2 . 0/1 . 3/1 . 0/1*2 . 0/1 . 1/1 . 0/1*3 . 0/1 .");
      N(7, 0, "0/16! . . . . . . . . . . . . . . .");
    }
  } else if (h.type == T_CLAW || (h.type == T_PLUGIN && style == 2) || (h.type == T_PLUGIN && style == 0)) {
    if (style != 2) {
      N(0, 0, "7/1- . . . . . 4/1- . . . . . 8/1-? . . . | . . 4/1- . . . . . 2/1- . . . . . 1/1- .");
      N(1, 0, "0/1 . 4/1 . 7/1 . 4/1 .");
      N(2, 0, "0/1 . 4/1- . 7/1 . 8/1- . 7/1 . 4/1- .");                                                                                                                                   // twelve steps: drifts against the bar
      N(3, 0, ". . 7/1 . . 7/1- . . 8/1 . . 4/1- . . . . | . . 7/1 . . 7/1- . . 5/1 . . 4/1- . 2/1 . .");
      N(4, 0, "7/1 4/1- 0/1 4/1- 7/1 4/1- 8/1 4/1-"); N(5, 0, "0/1*2 . . 7/1 . . 4/1 . . 8/1*2 . . 5/1 . 4/1 ."); N(6, 0, "14/1 11/1- 9/1 7/1- 11/1 9/1- 7/1 4/1- 9/1 7/1- 4/1 2/1-"); N(7, 0, "0/1 1/1 2/1 4/1 5/1 7/1 8/1 9/1 11/1 12/1 14/1 15/1 16/1 18/1 19/1 21/1");
    } else {
      N(0, 0, "7/3- . . . . . . . . . . . . . . . | 4/4- . . . . . . . 5/3- . . . 4/3- . . .");
      N(1, 0, "4/6 . . . . . . . 5/3 . . . 4/3 . . . | 2/6 . . . . . . . 1/6 . . . . . . .");
      N(2, 0, "7/3! . . 4/3 . . 5/4 . . . 4/2 . 2/4 . . . | 1/3 . . 2/3 . . 4/7 . . . . . . . 0/2 .");                                                                                   // the theme
      N(3, 0, "7/2! . . 4/2 . . 5/3 . . . 4/2 . 2/2 . 1/2 . | 7/2! . . 4/2 . . 8/3 . . . 7/2 . 5/2 . 4/2 .");
      N(4, 0, "0/2 . . . . . 7/1 . . . . . 8/2 . 7/1 ."); N(5, 0, "7/1 . 7/1 . . 8/1 . . 7/1 . 4/1 . 5/1 . 4/1 ."); N(6, 0, "14/1*2 . 12/1 . 11/1 . 9/1 . 8/1*2 . 7/1 . 5/1 . 4/1 ."); N(7, 0, "7/14 . . . . . . . . . . . . . . .");
    }
  } else if (h.type == T_HOLLOW || (h.type == T_PLUGIN && style == 3)) {
    auto chord = [&](int l, std::initializer_list<std::array<int, 4>> c, float gate, int every) { int b = 0; for (auto &v : c) { for (int k = 0; k < 4; k++) { Step s; s.on = 1; s.vel = (uint8_t)(k == 0 ? 78 : 66); s.deg = (int8_t)v[k]; s.gate = (uint8_t)clampv((int)(gate * 4), 1, 255); L[l].lane[k].s[b * every] = s; L[l].lane[k].len = (uint8_t)(every * c.size()); } b++; } };
    chord(0, {{0, 4, 7, 9}, {1, 5, 7, 10}}, 31, 32); chord(1, {{0, 4, 7, 9}, {-2, 2, 5, 9}, {1, 5, 7, 10}, {-1, 3, 6, 8}}, 15.5f, 16); chord(2, {{0, 4, 7, 11}, {1, 5, 8, 10}}, 6, 32); chord(3, {{0, 2, 4, 7}}, 15, 16);
    for (int k = 0; k < 4; k++) { N(4, k, ". . 0/1 . . . 0/1 . . . 0/1 . . . 0/1 ."); for (auto &s : L[4].lane[k].s) if (s.on) { static const int C[4] = {0, 4, 7, 9}; s.deg = (int8_t)C[k]; } N(5, k, "0/2 . . 0/2 . . 0/2 . . . 0/2 . . 0/1 . ."); for (auto &s : L[5].lane[k].s) if (s.on) { static const int C[4] = {0, 4, 9, 11}; s.deg = (int8_t)C[k]; } }
    chord(6, {{0, 4, 7, 12}, {1, 5, 8, 13}}, 15, 16); chord(7, {{0, 7, 14, 16}}, 60, 64);
  } else if (h.type == T_BREATH) { for (int l = 0; l < LETTERS; l++) { N(l, 0, "0/63 . . . . . . . . . . . . . . ."); for (int i = 1; i < STEPS; i++) L[l].lane[0].s[i] = Step(); L[l].lane[0].len = 64; L[l].lane[0].s[0].vel = (uint8_t)(90 - l * 4); static const int G[8] = {0, 0, 4, 1, 0, 3, 5, 0}; L[l].lane[0].s[0].deg = (int8_t)G[l]; }
  } else if (h.type == T_LOOP) {             // slices: straight through, then seven ways to cut it
    static const int8_t C[8][16] = {{0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15}, {0, 1, 2, 3, 0, 1, 2, 3, 8, 9, 10, 11, 8, 9, 10, 11}, {0, 0, 0, 3, 4, 5, 4, 5, 0, 0, 10, 11, 12, 12, 14, 15}, {0, 1, 2, 2, 2, 2, 6, 7, 8, 9, 10, 10, 12, 12, 12, 12}, {8, 9, 10, 11, 0, 1, 2, 3, 12, 13, 14, 15, 4, 5, 6, 7}, {0, 2, 4, 6, 8, 10, 12, 14, 1, 3, 5, 7, 9, 11, 13, 15}, {15, 14, 13, 12, 11, 10, 9, 8, 7, 6, 5, 4, 3, 2, 1, 0}, {0, 0, 0, 0, 0, 0, 0, 0, 4, 4, 4, 4, 12, 12, 12, 12}};
    for (int l = 0; l < LETTERS; l++) { L[l].lane[0].len = 64; for (int i = 0; i < 64; i++) { Step s; s.on = 1; s.vel = 100; s.gate = 4; s.deg = (int8_t)((i / 16) * 16 + C[l][i & 15]); if (l == 7 && (i & 15) >= 12) s.rat = 2; L[l].lane[0].s[i] = s; } }
  }
}
inline void wobbles(HeadM &h) {              // a bass that wobbles: every note says how fast
  auto N = [&](int l, const char *s) { notes(h.letters[l].lane[0], s); };
  N(0, "0/32-@3 . . . . . . . . . . . . . . . | . . . . . . . . . . . . . . . .");
  N(1, "0/16-@5 . . . . . . . . . . . . . . . | 1/8-@7 . . . . . . . 0/8-@10 . . . . . . .");
  N(2, "0/6!@7 . . . . . 0/2@13 . 0/4@10 . . . 1/3~@11 . . . | 0/6!@7 . . . . . -2/2~@13 . 0/4@11 . . . 3/4~@13 . . .");
  N(3, "0/10!@5 . . . . . . . . . 0/2@13 . 0/4@11 . . . | 0/8!@8 . . . . . . . 1/4~@10 . . . -1/4~@13 . . .");
  N(4, "0/4!@7 . . . . . 0/2@10 . . . 0/4@13 . . . 0/1 . | 0/4!@7 . . . . . 3/2@10 . . . 2/4~@11 . . . 1/1~ .");
  N(5, "0/3!@10 . . 0/3@10 . . 0/2@13 . 0/3@10 . . 0/3@10 . . 1/2~@13 .");
  N(6, "0/2!@13 . 0/2@13 . 0/4@11 . . . 7/2~@13 . 0/2~@13 . 0/4@14 . . . | 0/2!@13 . 0/2@13 . 0/4@11 . . . 3/2~@13 . 1/2~@13 . 0/4@14 . . .");
  N(7, "0/16!@5 . . . . . . . . . . . . . . . | 0/8@10 . . . . . . . 0/4@13 . . . 0/4@15 . . .");
}
inline void stabs(HeadM &h) {                // a swarm of saws: stabs, a riff, a siren
  auto chord = [&](int l, const char *s, std::initializer_list<int> c) { int k = 0; for (int d : c) { Lane &n = h.letters[l].lane[k++]; notes(n, s); for (Step &q : n.s) if (q.on) { q.deg = (int8_t)(q.deg + d); if (k > 1) q.vel = (uint8_t)(q.vel * .82f); } } };
  chord(0, "0/32- . . . . . . . . . . . . . . . | . . . . . . . . . . . . . . . .", {0, 7}); chord(1, ". . . . 0/1 . . . . . . . 0/1 . . .", {0, 2, 4});
  chord(2, "0/2! . . 0/2 . . 0/2 . . . 0/2 . . 0/1 . . | 0/2! . . 0/2 . . 1/2 . . . 1/2 . . -1/1 . .", {0, 2, 4}); chord(3, "7/3! . . 5/2 . . 4/3 . . . 2/2 . 4/2 . 1/2 . | 7/3! . . 5/2 . . 8/6 . . . . . 7/2 . 5/2 .", {0});
  chord(4, "0/6! . . . . . . . . . . . 0/2 . . . | 1/6! . . . . . . . . . . . -2/2 . . .", {0, 4, 7}); chord(5, ". . 0/1 . . . 0/1 . . . 0/1 . . . 0/1 .", {0, 2, 4, 6});
  chord(6, "0/1! 0/1- 0/1 . 0/1! 0/1- 0/1 . 1/1! 1/1- 1/1 . 3/1! 2/1- 1/1 .", {0, 2, 4}); chord(7, "0/16! . . . . . . . . . . . . . . .", {0, 4, 7});
}
inline HeadM newHead(int type, int style = 0) {
  const bool levi = type == T_LEVIATHAN; HeadM h = freshHead(type); patternsFor(h, levi ? 0 : style); if (type == T_BEHEMOTH || type == T_BASILISK || (levi && style != 1)) wobbles(h); if (type == T_HARPY || (levi && style == 1)) stabs(h);          // LEVIATHAN: lines for a sound with one voice, chords (style 1) for one with many, and for a horn that is two notes side by side, both of them (style 2)
  if (levi && style == 2) for (auto &l : h.letters) { l.lane[1] = l.lane[0]; for (Step &q : l.lane[1].s) if (q.on) q.deg = (int8_t)(q.deg + 1); }
  if (levi) for (auto &l : h.letters) for (auto &n : l.lane) for (Step &q : n.s) q.flags &= ~(15 << 2);          // its sounds move as fast as they were made to: a note has a speed of its own only once somebody gives it one
  return h; }

inline Section makeSection(const char *name, int bars, Kind k, const char *letters, std::array<float, 8> a, std::array<float, 8> b, int omen, Hand hand, int fill = -1) {
  Section s; std::snprintf(s.name, sizeof s.name, "%s", name); s.bars = (int16_t)bars; s.kind = (uint8_t)k; for (int i = 0; letters[i] && i < USERHEADS; i++) s.letter[i] = letters[i] == '-' ? -1 : (int8_t)(letters[i] - 'A'); for (int i = 0; i < MACROS; i++) { s.mac[i] = a[i]; s.end[i] = b[i]; }
  s.omen = (uint8_t)omen; s.hand = (uint8_t)hand; s.fill = (int8_t)fill; s.scale = 1; s.root = 5; return s;
}

// Slots: 0 HAMMER, 1 SERPENT, 2 a second bass (Serum 2 when it is installed), 3 CLAW, 4 HOLLOW, 5 a lead (Serum when it is
// installed), 6 BREATH, 7 OMEN, 8 NERVE. The host swaps the plug-ins in; without them Chimera's own heads play the parts.
inline Project defaultSong() {
  Project p; p.title = "Three Heads"; p.bpm = 174; p.swing = .53f;
  p.heads[0] = newHead(T_HAMMER); p.heads[1] = newHead(T_SERPENT);
  HeadM b2 = newHead(T_SERPENT, 1); b2.name = "SERPENT 2"; param(b2, "wave", .78f); param(b2, "throat", .62f); param(b2, "vowel", .3f); param(b2, "cutoff", 1500); param(b2, "wobble", 3.2f); param(b2, "rate", R_8); param(b2, "shape", S_TRI); param(b2, "type", W_FOLD); param(b2, "drive", 12); param(b2, "sub", .35f); param(b2, "octave", 2); param(b2, "level", -11); param(b2, "space", .06f); param(b2, "lowcut", 110); p.heads[2] = b2;
  p.heads[3] = newHead(T_CLAW); p.heads[4] = newHead(T_HOLLOW);
  HeadM ld = newHead(T_CLAW, 2); ld.name = "CLAW 2"; param(ld, "octave", 4); param(ld, "decay", .4f); param(ld, "sustain", .45f); param(ld, "cutoff", 700); param(ld, "shape", .7f); param(ld, "echo", .42f); param(ld, "space", .4f); param(ld, "level", -13); p.heads[5] = ld;
  p.heads[6] = newHead(T_BREATH); p.heads[7] = newHead(T_OMEN); p.heads[8] = newHead(T_NERVE);
  waysOut(p);
  p.heads[1].cables = {{4, B_VOWEL, .35f}}; p.heads[3].cables = {{0, C_CUT, .3f}, {3, C_SHAPE, .25f}}; p.heads[4].cables = {{4, H_CUT, .22f}};
  //                                       HAM SRP BS2 CLW HLW LD BRT OMN NRV     energy dens bright space tens drive morph weight
  auto S = [&](const char *n, int bars, Kind k, const char *l, std::array<float, 8> a, std::array<float, 8> b, int o, Hand h, int f = -1) { p.sec.push_back(makeSection(n, bars, k, l, a, b, o, h, f)); };
  S("DEN", 8, K_CALM, "A--AA-AAA", {.22f, .42f, .34f, .72f, .32f, .35f, .35f, .4f}, {.34f, .5f, .46f, .7f, .42f, .4f, .42f, .45f}, LEAD_REV, HAND_GLIDE);
  S("STIR", 8, K_BUILD, "BB-BAAAAA", {.4f, .5f, .36f, .62f, .42f, .42f, .4f, .42f}, {.72f, .62f, .74f, .6f, .82f, .55f, .55f, .3f}, LEAD_RISER | LEAD_ROLL, HAND_DIP, G_STUT);
  S("CLAWS", 16, K_DROP, "CC----AAA", {.8f, .5f, .54f, .42f, .46f, .55f, .42f, .62f}, {.84f, .56f, .58f, .42f, .5f, .58f, .52f, .62f}, OPEN_IMPACT | OPEN_SUB, HAND_CUT, G_ROLL);
  S("ROAR", 16, K_DROP, "DDCC--AAA", {.88f, .52f, .58f, .42f, .52f, .58f, .55f, .62f}, {.94f, .6f, .64f, .46f, .56f, .62f, .66f, .62f}, OPEN_IMPACT | LEAD_REV, HAND_CUT, G_STOP);
  S("HOLLOW", 8, K_BREAK, "-A-ABCAAA", {.3f, .46f, .42f, .78f, .36f, .4f, .4f, .42f}, {.36f, .5f, .5f, .78f, .44f, .42f, .48f, .44f}, OPEN_DOWN | LEAD_REV, HAND_GLIDE);
  S("VENOM", 8, K_BUILD, "BF-BBBAAA", {.48f, .5f, .4f, .62f, .5f, .48f, .5f, .4f}, {.86f, .66f, .78f, .58f, .9f, .62f, .7f, .26f}, LEAD_RISER | LEAD_ROLL | LEAD_REV, HAND_DIP, G_SWEEP);
  S("COIL", 16, K_DROP, "FGD--DAAA", {.92f, .5f, .6f, .42f, .52f, .6f, .6f, .64f}, {.96f, .58f, .66f, .44f, .56f, .62f, .72f, .64f}, OPEN_IMPACT | OPEN_SUB | OPEN_LASER, HAND_CUT, G_ROLL);
  S("LOCKJAW", 16, K_DROP, "EEED--AAA", {.84f, .48f, .54f, .5f, .58f, .64f, .68f, .7f}, {.9f, .58f, .62f, .5f, .62f, .68f, .8f, .7f}, OPEN_IMPACT | LEAD_REV | LEAD_ROLL, HAND_CUT, G_HALF);
  S("SWARM", 16, K_DROP, "GCCCCDAAA", {.96f, .54f, .64f, .46f, .56f, .62f, .58f, .64f}, {1, .66f, .72f, .5f, .62f, .66f, .7f, .64f}, OPEN_IMPACT | OPEN_SUB, HAND_CUT, G_STOP);
  S("EMBERS", 8, K_CALM, "AA-AACAAA", {.36f, .44f, .44f, .8f, .36f, .38f, .42f, .45f}, {.2f, .38f, .32f, .82f, .3f, .34f, .34f, .4f}, OPEN_DOWN, HAND_GLIDE);
  p.tag(); return p;
}

// The part that suits a preset, from the folder it lives in
inline int styleFor(const std::string &preset) { auto has = [&](const char *w) { return preset.find(w) != std::string::npos; }; return has("/Bass") || has("/BA ") ? 1 : has("/Pad") || has("/Chord") || has("/String") || has("/Orchestral") || has("/Soundscape") || has("/Choir") || has("/Organ") ? 3 : 2; }
// A head that is a plug-in. style 1 plays the second bass part, style 2 the melody, style 3 chords; par holds the common knobs, the
// octave and the note length (the plug-in's own knobs keep their values inside the plug-in's state).
inline HeadM pluginPart(const std::string &name, const std::string &maker, uint32_t type, uint32_t sub, uint32_t man, const std::string &preset, int style) {
  HeadM h; h.type = T_PLUGIN; h.name = name; for (auto &c : name) (void)c; for (char &c : h.name) c = (char)toupper(c); h.au.type = type; h.au.sub = sub; h.au.man = man; h.au.name = name; h.au.maker = maker; h.au.preset = preset; bool bass = style == 1; h.par = {bass ? 5.5f : -13.f, 0, bass ? .04f : style == 3 ? .12f : .4f, bass ? .06f : .42f, bass ? .65f : .4f, bass ? 95.f : 180.f, bass ? 1.f : style == 3 ? 3.f : 4.f, 1}; for (auto &l : h.letters) for (auto &n : l.lane) n.len = 16; patternsFor(h, style); return h;
}

// The devices of a track, made and put on its head before anybody hears it
inline void rackOn(Head &h, const HeadM &m, double sr) { h.curve = m.curve; if (Thing *d = deepFor(m, true)) delete h.wear(d); int at = 0; for (auto &x : m.rack) if (Device *d = makeDevice(x.type, x.id, (float)sr)) { d->place = at++; for (int i = 0; i < d->np && i < (int)x.par.size(); i++) d->set(i, x.par[(size_t)i]); d->snap(); d->steps = x.steps; d->on = x.on; d->mix = x.on ? 1.f : 0.f; if (!h.rack.add(d)) delete d; } }
// Hand a whole project to a running engine. Nothing stops: heads come in on the next bar.
inline void pushHead(Engine &e, int slot, const HeadM &m, Head *h, const Project *p = nullptr, const GetSample &get = {}) {
  h->slot = slot; int np = std::min(h->np, (int)m.par.size()); for (int i = 0; i < np; i++) { h->set(i, m.par[i]); h->base[i] = h->want[i]; h->nrm[i] = normOf(h->spec[i], h->base[i]); h->val[i] = h->base[i]; }
  h->letters = m.letters; h->mute = m.mute; h->solo = m.solo; for (int i = 0; i < MAXCABLE; i++) { h->cable[i] = Cable(); if (i < (int)m.cables.size()) h->cable[i] = {(int8_t)m.cables[i].src, (int8_t)m.cables[i].par, (int16_t)m.cables[i].dev, m.cables[i].depth}; } if (p) h->ride = ridesFor(*p, m); if (p && m.regs) { h->laid.more = moreFor(m); h->laid.set = laysFor(*p, m); } h->bus[0] = m.bus[0]; h->bus[1] = m.bus[1]; h->out = h->to = m.out; h->play = m.play; h->heed.now(m.heed);
  if (m.type == T_TRACK) { ((Track *)h)->fresh = m.fresh; ((Track *)h)->drum = drumName(m.name); } if (m.type == T_TRACK && p) delete h->take(clipsFor(*p, m, get, e.sr), 1e12, 1, 0); if (hasPads(m.type)) delete h->take(padsFor(m, get, e.sr), 0, 1, 0);
  Cmd c; c.type = C_ADD; c.a = (int16_t)slot; c.p = h; e.send(c);
}
// Sections, cycle range and clips go in one parcel, so they change in the same instant.
inline void pushSong(Engine &e, const Project &p, int cur = -1, const GetSample &get = {}, double slid = 0) {
  auto *d = new SongData; d->n = std::min<int>((int)p.sec.size(), MAXSEC); d->cur = cur; d->slid = slid; for (int i = 0; i < d->n; i++) { d->sec[i] = p.sec[i]; d->sec[i].root = (int8_t)(p.sec[i].root + p.shift); } d->cyc = p.cyc; d->c0 = p.c0; d->c1 = p.c1; d->q = p.quant; d->way = p.way; d->dice = p.dice; d->doc = p.doc; if (get) for (auto &[s, m] : p.heads) if (m.type == T_TRACK && s < USERHEADS) d->clips[s] = clipsFor(p, m, get, e.sr); for (auto &[s, m] : p.heads) if (s < MAXHEADS) d->ride[s] = ridesFor(p, m); for (auto &[s, m] : p.heads) if (s < USERHEADS) d->lays[s] = laysFor(p, m); Cmd c; c.type = C_SONG; c.p = d; e.send(c);
  for (int i = 0; i < 5; i++) { Cmd k; k.type = C_FRESH; k.a = -1; k.b = (int16_t)i; k.v = i == 0 ? p.fresh.fill : i == 1 ? p.fresh.swap : p.fresh.chop; if (i == 3) k.u = p.fresh.seed; k.c = (int16_t)p.fresh.laps; e.send(k); } }          // and how much the bars of the stems are played with: it belongs to the song

}  // namespace ch
