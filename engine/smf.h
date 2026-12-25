// MIDI files: reading whatever there is in one, and writing what every other program can read. Bytes go in and notes come out, and the other way round. Nothing in here knows the app,
// so that a test can ask it everything (tests/midifile.cpp). Times are beats, which is what such a file counts in itself. Whatever a file says is looked at before it is used: one that
// is cut off, lies about its lengths or is no MIDI file at all is refused, in words that can be shown as they are.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <deque>
#include <map>
#include <string>
#include <vector>

namespace ch {
struct MidiNote { double at = 0, len = 0; int key = 60, vel = 100; bool operator==(const MidiNote &) const = default; };
struct MidiPart { std::string name; int ch = 0, prog = -1; std::vector<MidiNote> n; int by = 0; bool kit = false; bool drums() const { return ch == 9 || kit; } };          // one instrument of the file. ch: from 0, and the tenth is the drums. prog: which sound of General MIDI it asks for, -1 for none. by: which instrument of ours is to play it, 0: whichever suits it. kit: drums on another channel (kitBy)
struct MidiMark { double at = 0; std::string name; };
struct MidiTempo { double at = 0, bpm = 120; };
struct MidiSong {
  std::string name; std::vector<MidiPart> part; std::vector<MidiMark> mark; std::vector<MidiTempo> tempo;          // tempo: empty if the file says none
  bool keyed = false, minor = false; int root = 0, num = 4, den = 4; bool metres = false; double len = 0; int late = 0;          // keyed: it says its key. num, den: 3/4 and so on, metres: and it changes. len: in beats. late: so many silent bars before it were left out (fromItself)
  size_t notes() const { size_t n = 0; for (auto &p : part) n += p.n.size(); return n; }
  double bpm() const { return tempo.empty() ? 120 : tempo[0].bpm; }
  double last() const { double e = 0; for (auto &p : part) for (auto &n : p.n) e = std::max(e, n.at); return e; }          // where the last note begins
};
constexpr int MIDI_PPQ = 960, MIDI_BARS = 10000; constexpr size_t MIDI_MOST = 200000, MIDI_BYTES = 24u << 20;          // so many ticks a beat when we write: a fifth of a millisecond at 174. And how many bars, notes and bytes a file may have: one wrong byte can put a note millions of bars away

// ================================================================ words
// A name out of a file: UTF-8 if it is that, else the letters of Western Europe, as programs wrote them before. No line breaks, nothing before or after it, not longer than n
inline std::string midiText(const uint8_t *d, size_t n, size_t most = 60) {
  auto whole = [&] { for (size_t i = 0; i < n;) { const uint8_t c = d[i]; const size_t k = c < 0x80 ? 1 : c >= 0xC2 && c < 0xE0 ? 2 : c >= 0xE0 && c < 0xF0 ? 3 : c >= 0xF0 && c < 0xF5 ? 4 : 0; if (!k || i + k > n) return false; for (size_t j = 1; j < k; j++) if ((d[i + j] & 0xC0) != 0x80) return false; if ((c == 0xE0 && d[i + 1] < 0xA0) || (c == 0xED && d[i + 1] > 0x9F) || (c == 0xF0 && d[i + 1] < 0x90) || (c == 0xF4 && d[i + 1] > 0x8F)) return false; i += k; } return true; };
  const bool u = whole(); std::string s; for (size_t i = 0; i < n; i++) { const uint8_t c = d[i]; if (c < 32 || c == 127) { if (c == 0) break; s += ' '; } else if (u || c < 128) s += (char)c; else if (c < 160) s += '?'; else { s += (char)(0xC0 | c >> 6); s += (char)(0x80 | (c & 63)); } }
  while (!s.empty() && s.back() == ' ') s.pop_back(); size_t a = 0; while (a < s.size() && s[a] == ' ') a++; s.erase(0, a); if (s.size() > most) { size_t k = most; while (k > 0 && ((uint8_t)s[k] & 0xC0) == 0x80) k--; s.resize(k); } return s;
}
// What an instrument without a name of its own is called, by the family of sounds it asks for
inline const char *midiFamily(int prog, bool drums) { static const char *F[16] = {"Piano", "Bells", "Organ", "Guitar", "Bass", "Strings", "Ensemble", "Brass", "Reed", "Flute", "Lead", "Pad", "Effect", "World", "Percussion", "Sound"}; return drums ? "Drums" : prog < 0 ? "Notes" : F[(prog & 127) / 8]; }

// Logic, Live and most others write drums on the first channel, like everything else. Then their name says it, unless it also names something that plays a melody, and if the name says nothing the notes do: a kick, a snare and a hat of General MIDI, short, two at once now
// and then, and hardly anything else. A track that is called after one drum and has one key is that drum, whatever the key is: a sampler with a single sound has it on a C
inline void kitBy(MidiPart &p, std::string name) {
  struct KitWord { const char *w; int key, how; };          // key: the drum it names. how: 2 says it alone, 1 only if the notes can be drums, -1 plays a melody. With a star, whatever goes on behind it
  static constexpr KitWord WORDS[] = {{"drum*", 0, 2}, {"kit", 0, 2}, {"breakbeat*", 0, 2}, {"perc*", 37, 2}, {"shaker*", 37, 2}, {"kick*", 36, 2}, {"snare*", 38, 2}, {"clap*", 39, 2}, {"hats", 42, 2}, {"hihat*", 42, 2}, {"cymbal*", 49, 2}, {"beat", 0, 1}, {"beats", 0, 1}, {"break", 0, 1}, {"breaks", 0, 1}, {"amen", 0, 1}, {"tops", 0, 1}, {"hat", 42, 1}, {"ride", 51, 1}, {"crash", 49, 1}, {"tom", 45, 1}, {"toms", 45, 1}, {"rim*", 37, 1},
    {"bass*", 0, -1}, {"sub", 0, -1}, {"reese*", 0, -1}, {"lead*", 0, -1}, {"synth*", 0, -1}, {"pad", 0, -1}, {"pads", 0, -1}, {"keys", 0, -1}, {"piano*", 0, -1}, {"organ*", 0, -1}, {"chord*", 0, -1}, {"string*", 0, -1}, {"arp*", 0, -1}, {"pluck*", 0, -1}, {"guitar*", 0, -1}, {"steel", 0, -1}, {"bell*", 0, -1}, {"stab*", 0, -1}, {"melod*", 0, -1}, {"vox", 0, -1}, {"voc*", 0, -1}, {"choir*", 0, -1}};
  for (char &c : name) c = c >= 'A' && c <= 'Z' ? (char)(c + 32) : c; if (const size_t i = name.find("bass drum"); i != std::string::npos) name.replace(i, 9, "kick"); int says = 0, key = 0; bool tune = false, open = false; std::string w;
  for (char c : name + " ") { if (c >= 'a' && c <= 'z') { w += c; continue; } open |= w == "open"; for (auto &x : WORDS) { const size_t n = std::strlen(x.w); if (x.w[n - 1] == '*' ? w.compare(0, n - 1, x.w, n - 1) : w.compare(x.w)) continue; if (x.how < 0) tune = true; else says = std::max(says, x.how); if (x.key) key = !key || key == x.key ? x.key : -1; } w.clear(); }
  size_t hit[3] = {0}, other = 0, both = 0; double len = 0; bool one = !p.n.empty(); for (size_t i = 0; i < p.n.size(); i++) { const int k = p.n[i].key; if (k == 35 || k == 36) hit[0]++; else if (k >= 38 && k <= 40) hit[1]++; else if (k == 42 || k == 44 || k == 46 || k == 49 || k == 51 || k == 53 || k == 57 || k == 59) hit[2]++; else other++; len += p.n[i].len; one &= k == p.n[0].key; both += i && k != p.n[i - 1].key && p.n[i].at - p.n[i - 1].at < .02; }
  const int kinds = (hit[0] > 0) + (hit[1] > 0) + (hit[2] > 0); const bool can = kinds > 1 && both && other * 4 <= p.n.size(), sure = can && kinds > 2 && both > 1 && len < .6 * (double)p.n.size() && p.prog < 1; p.kit = p.ch != 9 && (says && !tune ? says > 1 || one || can : sure && (says || !tune));
  if (p.kit && one && key > 0) for (auto &x : p.n) x.key = key == 42 && open ? 46 : key;
}

// The same key twice at the same moment is one note, as loud as the louder and as long as the longer of them: two layers on one channel, or two of a chord that meet. In the order of time; at says when one is
template <class F> inline void oneEach(std::vector<MidiNote> &l, F at) { std::array<size_t, 128> was; was.fill(SIZE_MAX); size_t k = 0; for (size_t i = 0; i < l.size(); i++) { const MidiNote n = l[i]; size_t &o = was[(size_t)(n.key & 127)]; if (o != SIZE_MAX && at(l[o]) == at(n)) { l[o].len = std::max(l[o].len, n.len); l[o].vel = std::max(l[o].vel, n.vel); continue; } o = k; l[k++] = n; } l.resize(k); }

// ================================================================ reading
struct MidiIn {                              // bytes, one after the other, and never one past the end
  const uint8_t *d; size_t n, i = 0; bool bad = false;
  int u8() { if (i >= n) { bad = true; return 0; } return d[i++]; } uint32_t be(int k) { uint32_t v = 0; while (k-- > 0) v = v << 8 | (uint32_t)u8(); return v; }
  uint32_t var() { uint32_t v = 0; for (int k = 0; k < 4; k++) { const int b = u8(); v = v << 7 | (uint32_t)(b & 127); if (!(b & 128)) return v; } bad = true; return v; }          // a number as long as it needs to be, four bytes at most
  bool is(const char *w) const { return i + 4 <= n && !std::memcmp(d + i, w, 4); } size_t left() const { return n - i; }
};
// Says "" and fills s, or says what is wrong with it
inline std::string readMidi(const uint8_t *data, size_t size, MidiSong &s) {
  s = MidiSong(); static const std::string NONE = "That is not a MIDI file", CUT = "This MIDI file is cut off: the end of it is missing", HURT = "This MIDI file is damaged, so nothing of it was taken";
  if (size > MIDI_BYTES) return "That file is far too large for a MIDI file"; MidiIn in{data, size};
  if (in.is("RIFF") && size > 20 && !std::memcmp(data + 8, "RMID", 4)) { in.i = 12; while (in.left() >= 8 && !in.is("data")) { in.i += 4; uint32_t k = 0; for (int b = 0; b < 4; b++) k |= (uint32_t)in.u8() << (8 * b); if (k > in.left()) return CUT; in.i += k + (k & 1); } if (in.left() < 8) return NONE; in.i += 8; }          // as Windows keeps them: in a box
  if (!in.is("MThd")) return size < 4 ? NONE : in.is("RIFF") || in.is("FORM") ? "That is audio, not a MIDI file" : NONE; in.i += 4; const uint32_t hl = in.be(4); if (in.bad || in.left() < 6) return CUT; if (hl < 6 || hl > in.left()) return HURT; const size_t h0 = in.i;
  const int form = (int)in.be(2), many = (int)in.be(2), div = (int)in.be(2); in.i = h0 + hl; if (form > 2) return "This kind of MIDI file is unknown here"; if (!many) return "There is nothing in this MIDI file"; const bool clock = div & 0x8000; const int fps = clock ? 256 - (div >> 8) : 0, tpf = div & 255; if (clock ? (fps != 24 && fps != 25 && fps != 29 && fps != 30) || !tpf : !div) return HURT;
  const double tick = clock ? 2. / ((fps == 29 ? 30000. / 1001 : fps) * tpf) : 1. / div;          // beats a tick. A file that counts in the frames of a film has no beats: it is read as one at 120
  int tracks = 0; std::string first; bool firstBare = false; size_t all = 0; std::vector<MidiTempo> tempo; std::vector<std::pair<double, std::pair<int, int>>> metre;
  while (in.left() >= 8 && tracks < many) {
    const bool mine = in.is("MTrk"); in.i += 4; const uint32_t len = in.be(4); if (len > in.left()) return CUT; if (!mine) { in.i += len; continue; } const int no = tracks++; MidiIn t{data + in.i, len}; in.i += len;
    struct Voice { MidiPart p; std::map<int, std::deque<size_t>> on; }; std::map<int, Voice> v; std::string name, inst; int64_t now = 0; int run = 0; bool over = false;
    while (t.left() && !over) {
      now += t.var(); if (t.bad || now > (int64_t)4e9) return HURT; const double at = now * tick; int st = t.u8(); if (t.bad) return CUT;
      if (st == 0xFF) {                      // what the file says about itself
        const int kind = t.u8(); const uint32_t k = t.var(); if (t.bad || k > t.left()) return HURT; const uint8_t *q = t.d + t.i; t.i += k;
        if (kind == 0x2F) over = true; else if (kind == 3 && name.empty()) name = midiText(q, k); else if (kind == 4 && inst.empty()) inst = midiText(q, k); else if (kind == 6) { const std::string w = midiText(q, k); if (!w.empty() && s.mark.size() < 2000) s.mark.push_back({at, w}); }
        else if (kind == 0x51 && k >= 3 && !clock) { const uint32_t us = (uint32_t)q[0] << 16 | (uint32_t)q[1] << 8 | q[2]; if (us && tempo.size() < 100000) tempo.push_back({at, 6e7 / us}); }
        else if (kind == 0x58 && k >= 2 && q[0] && q[1] < 7) metre.push_back({at, {q[0], 1 << q[1]}});
        else if (kind == 0x59 && k >= 2 && !s.keyed) { const int sf = (int8_t)q[0]; if (sf >= -7 && sf <= 7 && q[1] < 2) { s.keyed = true; s.minor = q[1]; s.root = ((sf * 7 + (s.minor ? 9 : 0)) % 12 + 12) % 12; } }          // so many sharps or flats
        continue; }
      if (st == 0xF0 || st == 0xF7) { const uint32_t k = t.var(); if (t.bad || k > t.left()) return HURT; t.i += k; continue; }          // meant for one machine alone
      if (st > 0xF0) return HURT; int a; if (st & 0x80) { run = st; a = t.u8(); } else { if (!run) return HURT; a = st; st = run; } const int what = st >> 4, ch = st & 15, b = what == 12 || what == 13 ? 0 : t.u8(); if (t.bad) return CUT; if ((a | b) & 0x80) return HURT;
      if (what == 12) { Voice &w = v[ch]; if (w.p.prog < 0) w.p.prog = a; } if (what != 8 && what != 9) continue; Voice &w = v[ch]; auto &on = w.on[a];
      if (what == 9 && b) { if (++all > MIDI_MOST) return "There are more than " + std::to_string(MIDI_MOST / 1000) + ",000 notes in this file. No song here could hold them"; on.push_back(w.p.n.size()); w.p.n.push_back({at, -1, a, b}); }
      else if (!on.empty()) { MidiNote &n = w.p.n[on.front()]; n.len = at - n.at; on.pop_front(); }          // the one that was struck first ends first
    }
    const double end = now * tick; s.len = std::max(s.len, end); size_t kinds = 0; for (auto &[c, w] : v) kinds += !w.p.n.empty(); if (!no) { first = name; firstBare = !kinds; }
    for (auto &[c, w] : v) if (!w.p.n.empty()) { w.p.ch = c; for (auto &n : w.p.n) if (n.len < 0) n.len = std::max(0., end - n.at); const std::string own = !name.empty() && !(form == 0) ? name : inst; std::stable_sort(w.p.n.begin(), w.p.n.end(), [](auto &x, auto &y) { return x.at < y.at; });
      oneEach(w.p.n, [](const MidiNote &x) { return x.at; }); kitBy(w.p, kinds > 1 ? "" : name + " " + inst); w.p.name = kinds > 1 || own.empty() ? (own.empty() ? "" : own + " ") + midiFamily(w.p.prog, w.p.drums()) : own; s.part.push_back(std::move(w.p)); }
  }
  if (!tracks) return in.left() ? HURT : CUT; for (auto &p : s.part) for (auto &n : p.n) if (n.at + n.len > MIDI_BARS * 4.) return "This MIDI file is more than 10,000 bars long. No song here could hold it"; if (form == 0 || firstBare) s.name = first;
  std::stable_sort(tempo.begin(), tempo.end(), [](auto &x, auto &y) { return x.at < y.at; }); std::stable_sort(s.mark.begin(), s.mark.end(), [](auto &x, auto &y) { return x.at < y.at; }); std::stable_sort(metre.begin(), metre.end(), [](auto &x, auto &y) { return x.first < y.first; });
  for (auto &x : tempo) { double b = std::min(std::max(x.bpm, 5.), 1000.); if (std::fabs(b - std::round(b)) < .002) b = std::round(b); else if (std::fabs(b * 10 - std::round(b * 10)) < .02) b = std::round(b * 10) / 10; if (!s.tempo.empty() && s.tempo.back().at == x.at) s.tempo.back().bpm = b; else if (s.tempo.empty() || std::fabs(s.tempo.back().bpm - b) > 1e-9) s.tempo.push_back({x.at, b}); }          // a file has whole microseconds a beat, so 174 is 173.99979 in it
  if (!s.tempo.empty() && s.tempo[0].at > 0) s.tempo.insert(s.tempo.begin(), {0, s.tempo[0].at < 1 ? s.tempo[0].bpm : 120}); if (s.tempo.size() > 1 && s.tempo[0].bpm == s.tempo[1].bpm) s.tempo.erase(s.tempo.begin() + 1);
  if (!metre.empty()) { s.num = metre[0].second.first; s.den = metre[0].second.second; for (auto &x : metre) s.metres |= x.second != metre[0].second; }
  std::map<std::string, int> same; for (auto &p : s.part) same[p.name] = 0; for (auto &p : s.part) { int &k = same[p.name]; if (k++) { const std::string w = p.name + " "; while (same.count(p.name = w + std::to_string(k))) k++; same[p.name] = 1; } }          // the second Lead is Lead 2, or the next number that nobody has. same: how many were called that
  return s.notes() ? "" : "There are no notes in this MIDI file";
}

// ================================================================ writing
struct MidiOut {
  std::vector<uint8_t> b; void u8(int v) { b.push_back((uint8_t)v); } void be(uint32_t v, int k) { while (k-- > 0) u8((int)(v >> (8 * k) & 255)); } void id(const char *w) { b.insert(b.end(), w, w + 4); }
  void var(uint32_t v) { v = std::min(v, 0xFFFFFFFu); uint8_t q[4]; int n = 0; do q[n++] = v & 127; while (v >>= 7); while (n-- > 0) u8(q[n] | (n ? 128 : 0)); } void text(int kind, const std::string &s) { u8(0xFF); u8(kind); var((uint32_t)s.size()); b.insert(b.end(), s.begin(), s.end()); }
};
// The first track has the tempo, the key, the bars and the names of the sections; then comes a track for every instrument, with its name. Everybody reads that (it is format 1)
inline std::vector<uint8_t> writeMidi(const MidiSong &s) {
  struct E { int64_t at; int rank; std::vector<uint8_t> b; }; auto tick = [](double b) { return (int64_t)std::llround(std::max(0., b) * MIDI_PPQ); };
  MidiOut o; o.id("MThd"); o.be(6, 4); o.be(1, 2); o.be((uint32_t)s.part.size() + 1, 2); o.be(MIDI_PPQ, 2);
  auto track = [&](std::vector<E> &e, int64_t end) { std::stable_sort(e.begin(), e.end(), [](const E &x, const E &y) { return x.at != y.at ? x.at < y.at : x.rank < y.rank; }); MidiOut t; int64_t was = 0; for (auto &x : e) { t.var((uint32_t)(x.at - was)); was = x.at; t.b.insert(t.b.end(), x.b.begin(), x.b.end()); } t.var((uint32_t)std::max<int64_t>(0, end - was)); t.u8(0xFF); t.u8(0x2F); t.u8(0); o.id("MTrk"); o.be((uint32_t)t.b.size(), 4); o.b.insert(o.b.end(), t.b.begin(), t.b.end()); };
  auto say = [](int kind, const std::string &w) { MidiOut m; m.text(kind, w); return m.b; }; std::vector<E> e; const int64_t end = tick(s.len);
  if (!s.name.empty()) e.push_back({0, 0, say(3, s.name)}); { int d = 0; while ((1 << d) < s.den && d < 6) d++; e.push_back({0, 1, {0xFF, 0x58, 4, (uint8_t)s.num, (uint8_t)d, 24, 8}}); }
  if (s.keyed) { int best = 0; for (int f = -5; f <= 6; f++) if (((f * 7 + (s.minor ? 9 : 0)) % 12 + 12) % 12 == (s.root % 12 + 12) % 12) best = f; e.push_back({0, 2, {0xFF, 0x59, 2, (uint8_t)(int8_t)best, (uint8_t)(s.minor ? 1 : 0)}}); }
  for (auto &x : s.tempo) { const uint32_t us = (uint32_t)std::min(std::max(std::llround(6e7 / std::max(x.bpm, 3.6)), 1LL), 0xFFFFFFLL); e.push_back({tick(x.at), 3, {0xFF, 0x51, 3, (uint8_t)(us >> 16), (uint8_t)(us >> 8), (uint8_t)us}}); }
  for (auto &x : s.mark) e.push_back({tick(x.at), 4, say(6, x.name)}); track(e, end);
  for (auto &p : s.part) {
    e.clear(); if (!p.name.empty()) e.push_back({0, 0, say(3, p.name)}); const uint8_t ch = (uint8_t)(p.ch & 15); std::vector<MidiNote> n = p.n; std::stable_sort(n.begin(), n.end(), [](auto &x, auto &y) { return x.at < y.at; }); oneEach(n, [&](const MidiNote &x) { return tick(x.at); }); int64_t stop = end; std::map<int, int64_t> next;
    for (size_t i = n.size(); i-- > 0;) {    // the same key again ends the one before it: two of them at once can't be told apart in a file
      const int64_t a = tick(n[i].at); int64_t z = std::max(a + 1, tick(n[i].at + n[i].len)); const int k = std::min(std::max(n[i].key, 0), 127); auto f = next.find(k); if (f != next.end()) { if (f->second <= a) continue; z = std::min(z, f->second); } next[k] = a; stop = std::max(stop, z);
      e.push_back({a, 6, {(uint8_t)(0x90 | ch), (uint8_t)k, (uint8_t)std::min(std::max(n[i].vel, 1), 127)}}); e.push_back({z, 5, {(uint8_t)(0x80 | ch), (uint8_t)k, 64}}); }
    std::reverse(e.begin() + (p.name.empty() ? 0 : 1), e.end()); track(e, stop); }          // chords in the order they were in
  return o.b;
}
}  // namespace ch
