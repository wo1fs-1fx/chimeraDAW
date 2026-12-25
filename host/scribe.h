// From regions of sound to notes: which stretch of which file is listened to, and where in the song lies what was heard there (engine/scribe.h does the hearing). A region can go round, run backwards, be pulled to
// the tempo of the song, run like a tape or at a speed of its own, and the song can slow down under it. Nothing here needs the app, so tests/scribe.cpp can ask it everything. scribe.mm does the rest.
#pragma once
#include "midi.h"
#include "../engine/scribe.h"

namespace ch {
enum ScribeKind { SB_BASS, SB_TUNE, SB_DRUMS };
// grid: on the song's sixteenths, or as it was played. inKey: only notes of the key the section is in
struct ScribeHow { int kind = SB_BASS; bool grid = true, inKey = false; };
// A stretch of a file, turned the way it is played, that some of the regions need: from q0 to q1, in frames along that way. What was heard in it as a bass, as a tune and as drums is kept, because listening takes a while and asking doesn't
struct HeardFile {
  std::shared_ptr<Sample> of; int8_t dir = 1; double q0 = 0, q1 = 0; std::shared_ptr<Listened> line[2]; std::shared_ptr<Strokes> beat;
  bool has(int kind) const { return kind == SB_DRUMS ? beat != nullptr : line[kind == SB_TUNE] != nullptr; }
  void listen(int kind, const std::atomic<bool> *stop = nullptr) {
    if (has(kind) || !of) return; Sample s; s.sr = of->sr; const long n = of->n(), a = (long)std::floor(q0), b = std::max(a, (long)std::ceil(q1)); s.l.reserve((size_t)(b - a)); s.r.reserve((size_t)(b - a)); for (long i = a; i < b; i++) { const long f = dir < 0 ? -i : i; const bool in = f >= 0 && f < n; s.l.push_back(in ? of->l[(size_t)f] : 0.f); s.r.push_back(in ? of->r[(size_t)f] : 0.f); }
    const double above = loudest(*of); if (kind == SB_DRUMS) { auto x = std::make_shared<Strokes>(s, stop, above); if (!stop || !*stop) beat = x; } else { auto x = std::make_shared<Listened>(s, kind == SB_BASS ? SCRIBE_BASS : SCRIBE_TUNE, stop, above); if (!stop || !*stop) line[kind == SB_TUNE] = x; } }
};
struct ScribeNotes { std::vector<MidiNote> n; double clear = 0, len = 0; int hits[4] = {0}; double sure() const { return len > 0 ? clear / len : 0; } };          // in beats along the song. clear, len: how sure it is of them, and how long they are together. hits: how many kicks, snares, hats and open hats

// Where in its file a region is, so many beats after the start of one time round, and the other way about. t0: where that time round starts in the song
inline double fileAt(const Project &q, const Clip &c, double t0, double x) { return c.off + (c.sync == SY_OFF ? q.secsOn(t0, t0 + x) * c.s->sr * std::exp2((double)c.semis / 12) : x * c.spb); }
inline double beatsTo(const Project &q, const Clip &c, double t0, double place) { if (c.sync != SY_OFF) return (place - c.off) / c.spb; if (place <= c.off) return 0; double a = 0, b = 1; while (fileAt(q, c, t0, b) < place && b < 4096) b *= 2; for (int i = 0; i < 48; i++) { const double m = (a + b) / 2; (fileAt(q, c, t0, m) < place ? a : b) = m; } return (a + b) / 2; }
// How many semitones higher than in its file it sounds there: a tape that runs faster is higher
inline double raisedBy(const Project &q, const Clip &c, double t0, double x) { if (c.sync != SY_TAPE) return c.semis; const double secs = q.secsOn(t0 + x, t0 + x + .25); return c.semis + (secs > 0 ? 12 * std::log2(.25 * c.spb / (secs * c.s->sr)) : 0); }
// The stretches the regions need: each file once for each way it is played
inline std::vector<HeardFile> filesFor(const Project &q, const ClipSet &set) {
  std::vector<HeardFile> v; for (const Clip &c : set.c) { std::shared_ptr<Sample> of; for (auto &h : set.hold) if (h.get() == c.s) of = h; if (!of) continue; const double span = c.end - c.at, round = c.loop > 0 ? std::min(c.loop, span) : span, pad = .3 * c.s->sr; double a = c.off - pad, b = c.off + pad; for (double t0 = c.at; t0 < c.end - 1e-6; t0 += round) { b = std::max(b, fileAt(q, c, t0, std::min(round, c.end - t0)) + pad); if (c.loop <= 0 || c.sync != SY_OFF) break; }
    HeardFile *f = nullptr; for (auto &x : v) if (x.of == of && x.dir == c.dir) f = &x; if (!f) { HeardFile x; x.of = of; x.dir = c.dir; x.q0 = a; x.q1 = b; v.push_back(x); continue; } f->q0 = std::min(f->q0, a); f->q1 = std::max(f->q1, b); }
  for (auto &f : v) { const double n = f.of->n(); f.q0 = std::floor(std::max(f.q0, f.dir < 0 ? 1 - n : 0)); f.q1 = std::ceil(std::min(f.q1, f.dir < 0 ? 1 : n)); } return v;
}
// Where regions cross over (host/cross.h), each gives the notes that lie in itself: what is hidden of its neighbor is heard there, too, and would be written down a second time
inline void eachItsOwn(HeadM &m) { for (auto &c : m.clips) c.x = CrossM(); }
// A region whose hits are pinned to beats comes in pieces, one from each pin to the next. From piece i on: the last one that reads on where the one before it ended. A note that is held over a pin is one note, so they are listened to together
inline size_t readsOn(const ClipSet &s, size_t i) { while (i + 1 < s.c.size()) { const Clip &a = s.c[i], &b = s.c[i + 1]; if (!b.on || a.id != b.id || a.s != b.s || a.dir != b.dir || a.loop > 0 || b.loop > 0 || std::fabs(a.end - b.at) > 1e-6 || std::fabs(a.off + (a.end - a.at) * a.spb - b.off) > 2) break; i++; } return i; }
inline const Section &sectionAt(const Project &q, double x) { size_t i = 0; double p = 0; for (size_t k = 0; k < q.sec.size(); k++) { if (x >= p - 1e-6) i = k; p += std::max<int>(1, q.sec[k].bars) * 4.; } return q.sec[i]; }
inline unsigned keysIn(const Section &z) { const Scale &s = scaleOf(z.scale); unsigned k = 0; for (int i = 0; i < s.n; i++) k |= 1u << (((z.root + s.st[i]) % 12 + 12) % 12); return k; }
// All that was heard in the regions of a set, in the song
inline ScribeNotes notesFor(const Project &q, const ClipSet &set, const std::vector<HeardFile> &files, const ScribeHow &how) {
  ScribeNotes o; const bool drums = how.kind == SB_DRUMS; if (q.sec.empty()) return o;
  for (size_t ci = 0; ci < set.c.size(); ci++) {
    const Clip &c = set.c[ci]; const size_t from = ci, last = drums ? ci : readsOn(set, ci); ci = last; const Clip &zc = set.c[last]; auto whose = [&](double x) -> const Clip & { size_t i = last; while (i > from && set.c[i].at > x + 1e-9) i--; return set.c[i]; };          /* whose: which of the pieces sounds at a beat. Most regions are one */
    const HeardFile *f = nullptr; for (auto &x : files) if (x.of.get() == c.s && x.dir == c.dir) f = &x; if (!f || !f->has(how.kind)) continue; const double sr = c.s->sr, span = zc.end - c.at, round = c.loop > 0 ? std::min(c.loop, span) : span; auto in = [&](double place) { return (place - f->q0) / sr; };
    for (double t0 = c.at; t0 < c.end - 1e-6; t0 += round) {
      const double most = std::min(round, c.end - t0), first = std::ceil(t0 * 4 - 1e-6) / 4 - t0; ScribeAsk ask; ask.from = in(fileAt(q, c, t0, 0)); ask.to = in(fileAt(q, c, t0, most)); ask.first = in(fileAt(q, c, t0, first)); ask.step = in(fileAt(q, c, t0, first + .25)) - ask.first; if (last != from) { ask.to = in(zc.off + (zc.end - zc.at) * zc.spb); ask.first = ask.step = 0; }          /* the lines of the grid lie at another distance in every piece, so here they say nothing */
      auto beat = [&](double secs) { if (last != from) { const double place = f->q0 + secs * sr; size_t i = last; while (i > from && set.c[i].off > place) i--; return clampv(set.c[i].at + (place - set.c[i].off) / set.c[i].spb, c.at, zc.end); } return t0 + clampv(beatsTo(q, c, t0, f->q0 + secs * sr), 0., most); };
      if (drums) { static const int LANE[4] = {0, 1, 3, 4}; for (auto &h : drumsOf(*f->beat, ask)) { o.n.push_back({beat(h.at), .2, gmKey(LANE[h.lane]), clampv((int)std::lround(30 + 97 * std::pow(h.loud, .7f)), 1, 127)}); o.clear += .2 * h.sure; o.len += .2; } }
      else {
        const Listened &z = *f->line[how.kind == SB_TUNE]; HeardNotes h = notesOf(z, ask); if (how.inKey) { const int up = (int)std::lround(raisedBy(q, c, t0, 0) + h.tune); unsigned keys = 0; for (double x = t0; x < t0 + most; x += 4) keys |= keysIn(sectionAt(q, x)); ask.keys = 0; for (int i = 0; i < 12; i++) if (keys >> i & 1) ask.keys |= 1u << (((i - up) % 12 + 12) % 12); h = notesOf(z, ask); }
        for (auto &n : h.note) {
          const double a = beat(n.at), b = beat(n.at + n.len); if (b - a < .04) continue; int key = (int)std::lround(n.pitch) + (int)std::lround((last != from ? raisedBy(q, whose(a), whose(a).at, a - whose(a).at) : raisedBy(q, c, t0, a - t0)) + h.tune); if (how.inKey) { const unsigned keys = keysIn(sectionAt(q, a)); for (int d = 0; d < 7; d++) { const int s = n.off < 0 ? -d : d; if (keys >> (((key + s) % 12 + 12) % 12) & 1) { key += s; break; } if (keys >> (((key - s) % 12 + 12) % 12) & 1) { key -= s; break; } } }          /* where a region runs from one key into another, each note is in the key it is played in */
          if (key < 0 || key > 127) continue; o.n.push_back({a, b - a, key, clampv((int)std::lround(38 + 82 * std::pow(n.loud, .8f)), 1, 127)}); o.clear += n.len * n.sure; o.len += n.len; } }
      if (c.loop <= 0) break; } }
  std::stable_sort(o.n.begin(), o.n.end(), [](auto &a, auto &b) { return a.at < b.at; });
  if (how.grid) {                            // of two that fall on the same sixteenth the longer one stays, of two strokes the louder one
    std::vector<MidiNote> v; for (MidiNote n : o.n) {
      const double end = n.at + n.len; n.at = swung(stepNear(n.at * 4, q.swing), q.swing) / 4; n.len = std::max(.125, end - n.at); bool two = false;
      for (size_t i = v.size(); i-- > 0 && v[i].at > n.at - .01;) if (!drums || v[i].key == n.key) { two = true; if (drums ? n.vel > v[i].vel : n.len > v[i].len) v[i] = n; break; } if (!two) v.push_back(n); }
    if (!drums) for (size_t i = 0; i + 1 < v.size(); i++) v[i].len = std::min(v[i].len, v[i + 1].at - v[i].at); o.n = v; }
  if (drums) for (auto &n : o.n) o.hits[n.key == gmKey(0) ? 0 : n.key == gmKey(1) ? 1 : n.key == gmKey(3) ? 2 : 3]++; return o;
}
}  // namespace ch
