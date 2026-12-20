// Renders the default song offline and prints what came out, section by section. No audio device is touched.
//   render OUT.wav [seconds] [block] [helpers]
#include "../host/defaults.h"
#include <map>
using namespace ch;
static void wav(const char *path, const std::vector<float> &x, int sr) { FILE *f = fopen(path, "wb"); uint32_t n = (uint32_t)x.size() * 2; auto w4 = [&](uint32_t v) { fwrite(&v, 4, 1, f); }; auto w2 = [&](uint16_t v) { fwrite(&v, 2, 1, f); }; fwrite("RIFF", 1, 4, f); w4(36 + n); fwrite("WAVEfmt ", 1, 8, f); w4(16); w2(1); w2(2); w4(sr); w4(sr * 4); w2(4); w2(16); fwrite("data", 1, 4, f); w4(n); for (float v : x) { int16_t s = (int16_t)(clampv(v, -1.f, 1.f) * 32767); fwrite(&s, 2, 1, f); } fclose(f); }
struct KW { Biquad a, b; void init(double sr) { double G = 3.999843853973347, Q = .7071752369554196, fc = 1681.974450955533, K = tan(M_PI * fc / sr), Vh = pow(10, G / 20), Vb = pow(Vh, .4996667741545416), a0 = 1 + K / Q + K * K; a.b0 = (Vh + Vb * K / Q + K * K) / a0; a.b1 = 2 * (K * K - Vh) / a0; a.b2 = (Vh - Vb * K / Q + K * K) / a0; a.a1 = 2 * (K * K - 1) / a0; a.a2 = (1 - K / Q + K * K) / a0; Q = .5003270373238773; fc = 38.13547087602444; K = tan(M_PI * fc / sr); a0 = 1 + K / Q + K * K; b.b0 = 1; b.b1 = -2; b.b2 = 1; b.a1 = 2 * (K * K - 1) / a0; b.a2 = (1 - K / Q + K * K) / a0; } float tick(float x) { return b.tick(a.tick(x)); } };
int main(int argc, char **argv) {
  const char *out = argc > 1 ? argv[1] : "out.wav"; double secs = argc > 2 ? atof(argv[2]) : 60; int N = argc > 3 ? atoi(argv[3]) : 512, helpers = argc > 4 ? atoi(argv[4]) : 0; const int SR = 48000;
  __builtin_arm_wsr64("fpcr", __builtin_arm_rsr64("fpcr") | (1ull << 24));
  auto e = std::make_unique<Engine>(); e->init(SR, helpers, N / 48000.0); Project p = defaultSong(); e->swing = p.swing; e->bpm = e->bpmT = p.bpm; int startAt = -1;
  for (int i = 5; i < argc; i++) { std::string a = argv[i]; size_t d = a.find('.'), q = a.find('='); if (a.rfind("from=", 0) == 0) { for (size_t k = 0; k < p.sec.size(); k++) if (a.substr(5) == p.sec[k].name) startAt = (int)k; } else if (d != std::string::npos && q != std::string::npos) param(p.heads[atoi(a.c_str())], a.substr(d + 1, q - d - 1).c_str(), (float)atof(a.c_str() + q + 1)); }
  if (startAt > 0) std::rotate(p.sec.begin(), p.sec.begin() + startAt, p.sec.end());
  for (int i : {H_ECHO, H_SPACE, H_GLITCH, H_OUT}) for (size_t k = 0; k < p.heads[i].par.size(); k++) e->head[i]->set((int)k, p.heads[i].par[k]);
  std::vector<float> l, r; IrSpec ir; ir.decay = 2.6f; ir.size = .7f; ir.lowcut = 170; ir.highcut = 7600; ir.width = 1.1f; ir.predelay = .011f; reverbIr(SR, ir, l, r); e->conv.next = new ConvKernel(l, r);
  pushSong(*e, p); for (auto &[s, m] : p.heads) if (s < USERHEADS) pushHead(*e, s, m, makeHead(m.type, SR));
  std::vector<float> L(N), R(N), x; KW k[2]; k[0].init(SR); k[1].init(SR); struct St { double ms = 0, n = 0, pk = 0, t = 0, gr = 1; std::map<int, double> h; }; std::vector<St> st(p.sec.size()); uint64_t t0 = mach_absolute_time(); double worst = 0; std::vector<uint64_t> tp(MAXHEADS, 0); std::map<int, double> cost;
  int blocks = (int)(secs * SR / N); for (int b = 0; b < blocks; b++) {
    uint64_t q = mach_absolute_time(); e->process(L.data(), R.data(), N, false); double dt = (mach_absolute_time() - q) * e->tick2s; worst = std::max(worst, dt); St &s = st[e->song.cur]; s.t += dt;
    for (int i = 0; i < N; i++) { float a = k[0].tick(L[i]), c = k[1].tick(R[i]); s.ms += a * a + c * c; s.pk = std::max(s.pk, (double)std::max(fabsf(L[i]), fabsf(R[i]))); x.push_back(L[i]); x.push_back(R[i]); } s.n += N; s.gr = std::min(s.gr, (double)e->view.gr);
    for (int i = 0; i < MAXHEADS; i++) if (Head *h = e->head[i]) { double m = 0; for (int j = 0; j < N; j++) m += h->L[j] * h->L[j] + h->R[j] * h->R[j]; if (i != H_GLITCH && i != H_OUT) s.h[i] += m; cost[i] = h->cost; }
    Trash tr; while (e->out.pop(tr)) { if (tr.kind == Trash::SONG) delete (SongData *)tr.p; else if (tr.kind == Trash::HEAD) delete (Head *)tr.p; }
  }
  double el = (mach_absolute_time() - t0) * e->tick2s; printf("%.0f s of music in %.2f s: %.1f%% of one core, worst buffer %.2f ms of %.2f\n", secs, el, 100 * el / secs, worst * 1e3, N / 48.0);
  printf("%-9s %6s %6s %5s |", "section", "LUFS", "peak", "gr"); for (auto &[s, m] : p.heads) if (s != H_GLITCH && s != H_OUT && s != 8) printf(" %9.9s", m.name.c_str()); puts("   (dB RMS into the mix)");
  for (size_t i = 0; i < st.size(); i++) { St &s = st[i]; if (!s.n) continue; printf("%-9s %6.1f %6.2f %5.1f |", p.sec[i].name, -.691 + 10 * log10(s.ms / s.n + 1e-12), 20 * log10(s.pk + 1e-9), 20 * log10(s.gr)); for (auto &[q, m] : p.heads) if (q != H_GLITCH && q != H_OUT && q != 8) printf(" %9.1f", 10 * log10(s.h[q] / s.n / 2 + 1e-12)); puts(""); }
  printf("cost per buffer, us:"); for (auto &[i, c] : cost) if (c > 0) printf(" %s %.0f", p.heads[i].name.c_str(), c * 1e6); puts(""); bool bad = false; for (float v : x) if (!std::isfinite(v)) bad = true; printf("finite: %s\n", bad ? "NO" : "yes"); wav(out, x, SR);
}
