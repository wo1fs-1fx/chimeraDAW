// A small Zstandard decoder (RFC 8878), written for one job: opening the Serum 2 presets installed on this Mac.
// macOS has no public zstd. Every read is bounds-checked, because preset files come from anywhere: a bad file returns
// false, it never reads or writes outside its buffers.
#pragma once
#include <cstdint>
#include <cstring>
#include <stdexcept>
#include <vector>

namespace zstdlite {
struct Bad : std::runtime_error { Bad(const char *w) : std::runtime_error(w) {} };
inline int hibit(uint32_t v) { return 31 - __builtin_clz(v); }

struct Fwd {                                 // little-endian bits, first to last
  const uint8_t *p; size_t n, bit = 0; Fwd(const uint8_t *q, size_t m) : p(q), n(m) {}
  uint32_t get(int c) { uint32_t v = 0; for (int i = 0; i < c; i++, bit++) { if (bit / 8 >= n) throw Bad("bits"); v |= (uint32_t)(p[bit / 8] >> (bit % 8) & 1) << i; } return v; }
  size_t bytes() const { return (bit + 7) / 8; }
};
struct Back {                                // the same, read from the end backwards; past the start it gives zeros
  const uint8_t *p; int64_t pos; Back(const uint8_t *q, size_t n) : p(q) { if (!n || !q[n - 1]) throw Bad("stream end"); pos = (int64_t)(n - 1) * 8 + hibit(q[n - 1]); }
  uint32_t get(int c) { uint32_t v = 0; for (int i = 0; i < c; i++) { pos--; v = v << 1 | (pos >= 0 ? p[pos / 8] >> (pos % 8) & 1 : 0); } return v; }
};
struct Fse { struct E { uint16_t base; uint8_t sym, bits; }; std::vector<E> t; int log = 0;
  void rle(uint8_t s) { log = 0; t.assign(1, {0, s, 0}); }
  void build(const std::vector<int16_t> &norm, int lg) {
    log = lg; int size = 1 << lg, high = size; t.assign(size, {0, 0, 0}); std::vector<uint16_t> next(norm.size());
    for (size_t s = 0; s < norm.size(); s++) if (norm[s] == -1) { if (high <= 0) throw Bad("fse"); t[--high].sym = (uint8_t)s; next[s] = 1; }
    int step = (size >> 1) + (size >> 3) + 3, mask = size - 1, pos = 0; for (size_t s = 0; s < norm.size(); s++) { if (norm[s] <= 0) continue; next[s] = (uint16_t)norm[s]; for (int i = 0; i < norm[s]; i++) { t[pos].sym = (uint8_t)s; do pos = (pos + step) & mask; while (pos >= high); } }
    if (pos) throw Bad("fse spread"); for (int i = 0; i < size; i++) { uint16_t x = next[t[i].sym]++; if (!x) throw Bad("fse state"); t[i].bits = (uint8_t)(lg - hibit(x)); t[i].base = (uint16_t)((x << t[i].bits) - size); }
  }
  size_t read(const uint8_t *p, size_t n, int maxLog, int maxSym) {
    Fwd b(p, n); int lg = (int)b.get(4) + 5; if (lg > maxLog) throw Bad("fse log"); int left = 1 << lg; std::vector<int16_t> norm;
    while (left > 0) { int bits = hibit((uint32_t)left + 1) + 1; uint32_t v = b.get(bits), low = (1u << (bits - 1)) - 1, thr = (1u << bits) - 1 - (uint32_t)(left + 1); if ((v & low) < thr) { b.bit--; v &= low; } else if (v > low) v -= thr; int pr = (int)v - 1; left -= pr < 0 ? -pr : pr; norm.push_back((int16_t)pr); if (pr == 0) for (;;) { uint32_t r = b.get(2); for (uint32_t i = 0; i < r; i++) norm.push_back(0); if (r != 3) break; } if ((int)norm.size() > maxSym + 1) throw Bad("fse symbols"); }
    if (left) throw Bad("fse sum"); build(norm, lg); return b.bytes();
  }
};
struct Huf { struct E { uint8_t sym, bits; }; std::vector<E> t; int log = 0;
  size_t read(const uint8_t *p, size_t n) {
    if (!n) throw Bad("huf"); int hb = p[0]; std::vector<uint8_t> w; size_t used;
    if (hb >= 128) { int c = hb - 127; used = 1 + (size_t)(c + 1) / 2; if (used > n) throw Bad("huf raw"); for (int i = 0; i < c; i++) w.push_back(i & 1 ? p[1 + i / 2] & 15 : p[1 + i / 2] >> 4); }
    else { used = 1 + (size_t)hb; if (used > n) throw Bad("huf fse"); Fse f; size_t h = f.read(p + 1, (size_t)hb, 6, 255); if (h >= (size_t)hb) throw Bad("huf fse"); Back b(p + 1 + h, (size_t)hb - h); uint32_t s1 = b.get(f.log), s2 = b.get(f.log);
      for (;;) { if (w.size() > 254) throw Bad("huf count"); auto &a = f.t[s1]; w.push_back(a.sym); s1 = a.base + b.get(a.bits); if (b.pos < 0) { w.push_back(f.t[s2].sym); break; } auto &c = f.t[s2]; w.push_back(c.sym); s2 = c.base + b.get(c.bits); if (b.pos < 0) { w.push_back(f.t[s1].sym); break; } } }
    uint32_t sum = 0; for (uint8_t x : w) { if (x > 12) throw Bad("huf weight"); sum += x ? 1u << (x - 1) : 0; } if (!sum) throw Bad("huf empty"); log = hibit(sum) + 1; if (log > 12) throw Bad("huf log"); uint32_t rest = (1u << log) - sum; if (rest & (rest - 1)) throw Bad("huf last"); w.push_back((uint8_t)(hibit(rest) + 1)); if (w.size() > 256) throw Bad("huf size");
    t.assign((size_t)1 << log, {0, 0}); size_t at = 0; for (int x = 1; x <= log; x++) for (size_t s = 0; s < w.size(); s++) if (w[s] == x) { size_t c = (size_t)1 << (x - 1); if (at + c > t.size()) throw Bad("huf fill"); for (size_t i = 0; i < c; i++) t[at + i] = {(uint8_t)s, (uint8_t)(log + 1 - x)}; at += c; } if (at != t.size()) throw Bad("huf gap"); return used;
  }
  void run(const uint8_t *p, size_t n, uint8_t *o, size_t count) const { Back b(p, n); uint32_t st = b.get(log), mask = (1u << log) - 1; for (size_t i = 0; i < count; i++) { const E &e = t[st]; o[i] = e.sym; st = ((st << e.bits) | b.get(e.bits)) & mask; } if (b.pos < -(int64_t)log || b.pos > 0) { if (b.pos != -(int64_t)log) throw Bad("huf length"); } }
};
inline bool decompress(const uint8_t *in, size_t n, std::vector<uint8_t> &out, size_t limit = 64u << 20) {
  static const uint32_t LB[36] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 18, 20, 22, 24, 28, 32, 40, 48, 64, 128, 256, 512, 1024, 2048, 4096, 8192, 16384, 32768, 65536}; static const uint8_t LX[36] = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 3, 3, 4, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16};
  static const uint32_t MB[53] = {3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31, 32, 33, 34, 35, 37, 39, 41, 43, 47, 51, 59, 67, 83, 99, 131, 259, 515, 1027, 2051, 4099, 8195, 16387, 32771, 65539}; static const uint8_t MX[53] = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 3, 3, 4, 4, 5, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16};
  static const std::vector<int16_t> DL = {4, 3, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 1, 1, 1, 2, 2, 2, 2, 2, 2, 2, 2, 2, 3, 2, 1, 1, 1, 1, 1, -1, -1, -1, -1}, DM = {1, 4, 3, 2, 2, 2, 2, 2, 2, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, -1, -1, -1, -1, -1, -1, -1}, DO = {1, 1, 1, 1, 1, 1, 2, 2, 2, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, -1, -1, -1, -1, -1};
  try {
    out.clear(); if (n < 6 || in[0] != 0x28 || in[1] != 0xB5 || in[2] != 0x2F || in[3] != 0xFD) throw Bad("magic"); size_t p = 4; uint8_t d = in[p++]; bool single = d >> 5 & 1; if (d & 3) throw Bad("dictionary"); if (!single) p++; static const int FC[4] = {0, 2, 4, 8}; p += (size_t)((d >> 6) == 0 ? (single ? 1 : 0) : FC[d >> 6]);
    Huf huf; bool haveHuf = false; Fse fl, fo, fm; uint32_t rep[3] = {1, 4, 8}; bool last = false;
    while (!last) {
      if (p + 3 > n) throw Bad("block"); uint32_t h = in[p] | in[p + 1] << 8 | in[p + 2] << 16; p += 3; last = h & 1; int type = h >> 1 & 3; size_t size = h >> 3;
      if (type == 0) { if (p + size > n || out.size() + size > limit) throw Bad("raw"); out.insert(out.end(), in + p, in + p + size); p += size; continue; }
      if (type == 1) { if (p >= n || out.size() + size > limit) throw Bad("rle"); out.insert(out.end(), size, in[p++]); continue; }
      if (type == 3 || size > (1u << 17) || p + size > n || !size) throw Bad("block type"); const uint8_t *b = in + p; p += size; size_t q = 0; int lt = b[0] & 3, sf = b[0] >> 2 & 3; std::vector<uint8_t> lit;
      if (lt < 2) { size_t len; if (sf == 1) { if (size < 2) throw Bad("lit"); len = (b[0] | b[1] << 8) >> 4; q = 2; } else if (sf == 3) { if (size < 3) throw Bad("lit"); len = (size_t)(b[0] | b[1] << 8 | b[2] << 16) >> 4; q = 3; } else { len = b[0] >> 3; q = 1; } if (len > (1u << 17)) throw Bad("lit"); if (lt == 0) { if (q + len > size) throw Bad("lit"); lit.assign(b + q, b + q + len); q += len; } else { if (q >= size) throw Bad("lit"); lit.assign(len, b[q++]); } }
      else {
        int hl = sf < 2 ? 3 : sf == 2 ? 4 : 5, nb = sf < 2 ? 10 : sf == 2 ? 14 : 18; if ((size_t)hl > size) throw Bad("lit head"); uint64_t v = 0; for (int i = 0; i < hl; i++) v |= (uint64_t)b[i] << (8 * i); size_t regen = v >> 4 & ((1u << nb) - 1), comp = v >> (4 + nb) & ((1u << nb) - 1); q = (size_t)hl; if (q + comp > size || regen > (1u << 17)) throw Bad("lit size"); const uint8_t *s = b + q; size_t left = comp; q += comp;
        if (lt == 2) { size_t u = huf.read(s, left); s += u; left -= u; haveHuf = true; } else if (!haveHuf) throw Bad("no tree"); lit.resize(regen);
        if (sf == 0) huf.run(s, left, lit.data(), regen); else { if (left < 6) throw Bad("jump"); size_t a[4] = {(size_t)(s[0] | s[1] << 8), (size_t)(s[2] | s[3] << 8), (size_t)(s[4] | s[5] << 8), 0}; if (a[0] + a[1] + a[2] + 6 > left) throw Bad("jump"); a[3] = left - 6 - a[0] - a[1] - a[2]; s += 6; size_t seg = (regen + 3) / 4, o = 0; for (int i = 0; i < 4; i++) { size_t c = i < 3 ? seg : regen - o; if (o + c > regen) throw Bad("streams"); huf.run(s, a[i], lit.data() + o, c); s += a[i]; o += c; } }
      }
      if (q >= size) throw Bad("seq"); size_t ns = b[q++]; if (ns >= 128) { if (ns < 255) { if (q >= size) throw Bad("seq"); ns = ((ns - 128) << 8) + b[q++]; } else { if (q + 2 > size) throw Bad("seq"); ns = b[q] + (b[q + 1] << 8) + 0x7F00; q += 2; } } size_t lp = 0;
      if (ns) {
        if (q >= size) throw Bad("modes"); int md = b[q++]; auto table = [&](Fse &f, int m, const std::vector<int16_t> &def, int dl, int ml, int ms) { if (m == 0) f.build(def, dl); else if (m == 1) { if (q >= size || b[q] > ms) throw Bad("rle table"); f.rle(b[q++]); } else if (m == 2) q += f.read(b + q, size - q, ml, ms); else if (f.t.empty()) throw Bad("no table"); };
        table(fl, md >> 6 & 3, DL, 6, 9, 35); table(fo, md >> 4 & 3, DO, 5, 8, 31); table(fm, md >> 2 & 3, DM, 6, 9, 52); if (q >= size) throw Bad("seq bits"); Back r(b + q, size - q); uint32_t sl = r.get(fl.log), so = r.get(fo.log), sm = r.get(fm.log);
        for (size_t i = 0; i < ns; i++) {
          int oc = fo.t[so].sym, lc = fl.t[sl].sym, mc = fm.t[sm].sym; if (oc > 30 || lc > 35 || mc > 52) throw Bad("code"); uint32_t ov = (1u << oc) + r.get(oc), ml = MB[mc] + r.get(MX[mc]), ll = LB[lc] + r.get(LX[lc]), off;
          if (ov > 3) { off = ov - 3; rep[2] = rep[1]; rep[1] = rep[0]; rep[0] = off; } else { uint32_t k = ov - 1 + (ll == 0); if (k == 0) off = rep[0]; else { off = k < 3 ? rep[k] : rep[0] - 1; if (k > 1) rep[2] = rep[1]; rep[1] = rep[0]; rep[0] = off; } }
          if (lp + ll > lit.size() || out.size() + ll + ml > limit) throw Bad("literals"); out.insert(out.end(), lit.begin() + (long)lp, lit.begin() + (long)(lp + ll)); lp += ll; if (!off || off > out.size()) throw Bad("offset"); size_t from = out.size() - off; for (uint32_t j = 0; j < ml; j++) { uint8_t c = out[from + j]; out.push_back(c); }
          if (i + 1 < ns) { auto &a = fl.t[sl]; sl = a.base + r.get(a.bits); auto &c = fm.t[sm]; sm = c.base + r.get(c.bits); auto &e = fo.t[so]; so = e.base + r.get(e.bits); } if (r.pos < 0 && i + 1 < ns) throw Bad("seq length");
        }
      }
      if (out.size() + lit.size() - lp > limit) throw Bad("size"); out.insert(out.end(), lit.begin() + (long)lp, lit.end());
    }
    return true;
  } catch (const std::exception &) { out.clear(); return false; }
}
}  // namespace zstdlite
