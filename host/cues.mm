// Places in a song that set themselves: its top, where somebody begins to sing or where it is all there, the build, the drop, the break, the second build, the second drop, and its end. So whoever puts a record on for the first time has somewhere to jump to.
// They are found in what stands on its label (its sections) and in its picture (crate.h, Press), as soon as that has been taken. A place that you have set or thrown away yourself is yours, and is left alone.
#import "control.h"
#import "util.h"

namespace ch {
constexpr int SUNG = 56, PLAYED = 56;          // from this on up somebody is heard: a byte of the picture. web/js/djpads.js says the same
// g: the picture, eight bytes for every 24th of a beat, or nothing
static std::array<double, Disc::HOT> placesIn(const Disc &d, const uint8_t *g, size_t n) {
  struct Part { double a, b; int kind; }; std::vector<Part> s; double all = 0; for (auto &q : d.bits) { const double w = std::max(1, q.bars) * 4.; s.push_back({all, all + w, q.kind}); all += w; } std::array<double, Disc::HOT> h; h.fill(-1); if (s.empty()) return h;
  auto put = [&](int i, double b) { if (b < 0 || b > all - 4 + 1e-6) return; for (double x : h) if (x >= 0 && std::fabs(x - b) < 2) return; h[(size_t)i] = b; };          // never two in one place: the one that says more about it comes first
  auto rise = [&](double from, double drop) { double a = -1; for (auto &q : s) if (q.a > from - 1 && q.b < drop + 1) { if (q.kind != K_BUILD) a = -1; else if (a < 0) a = q.a; } if (a >= 0) return a; for (double u : {32., 16.}) if (drop - u > from + 1) return drop - u; return -1.; };          // where it begins to rise towards a drop. If no section says so, the last eight bars before it, or four
  const auto dr = d.drops(); put(0, 0); if (!dr.empty()) put(3, dr[0].first); if (s.size() > 1) put(7, s.back().kind != K_DROP ? s.back().a : all - 32 > s.back().a ? all - 32 : -1);
  if (!dr.empty()) put(2, rise(0, dr[0].first)); if (dr.size() > 1) { put(6, dr[1].first); put(5, rise(dr[0].second, dr[1].first)); } if (!dr.empty() && dr[0].second < all) put(4, dr[0].second);
  const double end = h[2] > 0 ? h[2] : h[3] > 0 ? h[3] : all / 2; auto most = [&](int bar, int k) { int v = 0; for (size_t i = (size_t)bar * 4 * Press::GRID, e = std::min(n, i + 4 * Press::GRID); i < e; i++) v = std::max<int>(v, g[i * Press::N + (size_t)k]); return v; };
  if (g) { const int bars = (int)(end / 4 + 1e-6); int once = -1, sung = -1, whole = -1; for (int b = 1; b < bars; b++) { if (sung < 0 && most(b, 6) > SUNG && most(b - 1, 6) <= SUNG) { if (once < 0) once = b; if (most(b + 1, 6) > SUNG) sung = b; } if (whole < 0 && most(b, 3) > PLAYED && most(b, 4) > PLAYED && (most(b - 1, 3) <= PLAYED || most(b - 1, 4) <= PLAYED)) whole = b; } put(1, 4. * (sung > 0 ? sung : once > 0 ? once : whole)); }          // somebody sings, for more than a bar if there is such a place, or the drums and the bass are both in
  for (size_t i = 1; i + 1 < h.size(); i++) if (h[i] < 0) { double lo = 0, hi = all; for (size_t k = 0; k < i; k++) lo = std::max(lo, h[k]); for (size_t k = i + 1; k < h.size(); k++) if (h[k] >= 0) { hi = h[k]; break; } for (auto &q : s) if (q.a > lo + 2 && q.a < hi - 2) { h[i] = q.a; break; } }          // what is still free takes the sections that lie between, so that one after the other they go through the song
  return h;
}
// Has anything moved?
bool Control::cuesSet(Disc &d, const std::string &picture) {
  NSData *w = [NSData dataWithContentsOfFile:N(picture)]; const uint8_t *b = (const uint8_t *)w.bytes; uint32_t hd[3] = {0, 0, 0}; if (w.length > 16) std::memcpy(hd, b, 12); const size_t n = hd[0] == 0x31575243 && hd[1] == (uint32_t)Press::GRID ? std::min<size_t>(hd[2], (w.length - 16) / Press::N) : 0; const auto h = placesIn(d, n ? b + 16 : nullptr, n); bool moved = false; d.seen = true;
  for (size_t i = 0; i < h.size(); i++) if (!(d.yours >> i & 1)) { double x = h[i]; for (size_t k = 0; k < h.size(); k++) if ((d.yours >> k & 1) && d.hot[k] >= 0 && std::fabs(d.hot[k] - x) < .5) x = -1; if (x != d.hot[i]) { d.hot[i] = x; moved = true; } } return moved;
}
// The song that is open has places, too, before it is a record. When it becomes one, they go with it. Another song, or another remix of this one, begins without any, and the picture that was taken of the one before is thrown away
Disc *Control::looseNow() {
  if (looseOf.doc == P.doc && looseOf.remix == P.remix) return &loose; const bool same = looseOf.doc == P.doc && sameRemix(looseOf, P); looseOf.doc = P.doc; looseOf.remix = P.remix; looseOf.body = P.body; if (same) return &loose;
  loose = Disc(); label(loose, P); looseNo++; deckDue = true; openAt = ~0ull; if (openPic == "there") openPic.clear(); if (hotTold != "?") unlink(pictureOf("open").c_str()); /* the one the app begins with is mostly the one it was closed with */ return &loose;
}
Disc *Control::discOn(int side) { const OnDeck d = onDeck(side); if (!d.p) return disc(cuedId); if (Disc *q = disc(d.p->record)) return q; return side == deck ? looseNow() : nullptr; }
// at: beats from its top, below 0 for none
void Control::hotTo(Disc &d, int i, double at) { if (i < 0 || i >= Disc::HOT) return; if (&d != &loose) discKeep(d.id); d.yours |= (uint8_t)(1 << i); d.hot[(size_t)i] = at < 0 ? -1 : std::min(std::round(at), std::max(0., d.beats - 1)); if (&d == &loose) deckDue = true; else crateTell(); }
// Records from before there were places, or whose picture lay there already: one at a time, and all of them are told of together
void Control::cueTick() {
  Disc *d = nullptr; for (auto &q : crate.list) if (q.pic && !q.due && !q.seen && !q.gone) { d = &q; break; } if (d && cuesSet(*d, pictureOf(d->id)) && !hotDue) { hotDue = true; hotAt = nowS(); } if (hotDue && (!d || nowS() - hotAt > .5)) { hotDue = false; crateTell(); }
}
}  // namespace ch
