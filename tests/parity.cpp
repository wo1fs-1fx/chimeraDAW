// Prints what the live port computes, one named list a line. tests/parity.py compares it with Mixxer's own Python.
#include "../engine/dsp.h"
using namespace ch;
static void out(const char *n, const std::vector<double> &v) { printf("%s", n); for (double x : v) printf(" %.9g", x); puts(""); }
int main() {
  const float SR = 48000; std::vector<double> v; for (int i = 0; i < NRATES; i++) v.push_back(beatsOf(i)); out("rates", v);
  for (int s = 0; s < 6; s++) { v.clear(); for (int i = 0; i < 200; i++) v.push_back(lfo(i * .0371 + .003, s, 1)); out(("lfo" + std::to_string(s)).c_str(), v); }
  for (int k = 0; k < 6; k++) for (int b = 0; b < 2; b++) { v.clear(); for (int i = -60; i <= 60; i++) v.push_back(shape(k, i / 60.f, db2lin(18), b * .2f)); out(("shape" + std::to_string(k) + (b ? "b" : "")).c_str(), v); }
  BiKind K[7] = {BQ_LP, BQ_HP, BQ_BP, BQ_NOTCH, BQ_BELL, BQ_LS, BQ_HS}; for (int k = 0; k < 7; k++) { v.clear(); for (double f : {60., 900., 9000.}) { Biquad b; b.set(K[k], f, SR, .9, 5); for (double x : {(double)b.b0, (double)b.b1, (double)b.b2, (double)b.a1, (double)b.a2}) v.push_back(x); } out(("biquad" + std::to_string(k)).c_str(), v); }
  v.clear(); for (int i = -60; i <= 0; i++) v.push_back(gainComputer((float)i, -18, 4, 6)); out("comp", v);
  v.clear(); for (int i = 0; i < 100; i++) v.push_back(pumpShape(i / 100.f / .6f, 1.8f)); out("pump", v);
  for (int s = 0; s < 4; s++) { v.clear(); for (int i = 0; i < 100; i++) v.push_back(lfo01(s, i * .0371 + .003, .25f)); out(("trem" + std::to_string(s)).c_str(), v); }
  v.clear(); for (int i = 0; i < 7; i++) v.push_back(gatePattern(i)); out("gates", v);
  for (int m = 0; m < 6; m++) { MxFilter f; f.set(m, 800, .5f, SR); v.clear(); const int N = 16384; std::vector<float> h(N); for (int i = 0; i < N; i++) h[i] = f.tick(i == 0); for (double fr : {100., 300., 600., 800., 1000., 1600., 3200.}) { double c = 0, s = 0; for (int i = 0; i < N; i++) { c += h[i] * cos(DTAU * fr * i / SR); s += h[i] * sin(DTAU * fr * i / SR); } v.push_back(20 * log10(sqrt(c * c + s * s) + 1e-9)); } out(("filter" + std::to_string(m)).c_str(), v); }
  { Over2 o; v.clear(); for (int i = 0; i < 2000; i++) v.push_back(o.tick(.8f * std::sin(TAU * 997 * i / SR), [](float x) { return shape(W_TUBE, x, 8, 0); })); out("over", v); }
  { StereoDelay d; d.init(SR); d.times(.1293103f, .1724138f); d.tone(220, 4800); v.clear(); std::vector<double> e(60); for (int i = 0; i < SR * 1.5; i++) { float l, r; d.tick(i == 0, 0, .5f, .7f, 0, 0, 0, l, r); int b = (int)(i / (SR * .025)); if (b < 60) e[b] += l * l + r * r; } for (double x : e) v.push_back(x); out("delay", v); }
  for (int room = 0; room < 6; room++) { IrSpec p; p.room = room; std::vector<float> l, r; reverbIr(SR, p, l, r); v.clear(); double tot = 0; for (float x : l) tot += x * x; for (float x : r) tot += x * x; v.push_back(tot / 2);
    for (int band = 0; band < 3; band++) { Biquad a, b; double fc[3] = {400, 1800, 6000}; a.set(BQ_BP, fc[band], SR, 1.5); b.set(BQ_BP, fc[band], SR, 1.5); std::vector<double> en; double acc = 0; int c = 0; for (float x : l) { float y = b.tick(a.tick(x)); acc += y * y; if (++c == 2400) { en.push_back(10 * log10(acc + 1e-30)); acc = 0; c = 0; } } int i0 = 2, i1 = 2; while (i1 + 1 < (int)en.size() && en[i1] > en[i0] - 22) i1++; double sx = 0, sy = 0, sxx = 0, sxy = 0; int n = 0; for (int i = i0; i <= i1; i++) { sx += i; sy += en[i]; sxx += (double)i * i; sxy += i * en[i]; n++; } double slope = (n * sxy - sx * sy) / (n * sxx - sx * sx) / .05; v.push_back(-60 / slope); } out(("space" + std::to_string(room)).c_str(), v); }
}
