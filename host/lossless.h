// 24 bits without loss (FLAC), for the sounds that the app makes for itself: the stems of a song, the pieces of its drums, the voices Endless has sung again. They take half of the room that floats do: a song of four minutes comes
// apart into 157 MB instead of 323. What is rounded off lies at -149 dB. Reading one takes a third of a second more, and bringing it to the rate of the sound card took three before. What goes over full scale can't be written in
// whole numbers: that stays in floats. What you ask for yourself is a WAV, as ever, for not every program reads these.
#pragma once
#import <AudioToolbox/ExtendedAudioFile.h>
#import <Foundation/Foundation.h>
#include <algorithm>
#include <cmath>
#include <cstring>
#include <functional>
#include <string>
#include <sys/stat.h>
#include <unistd.h>
#include <vector>

namespace ch {
constexpr double FULL24 = 8388608; constexpr int TOP24 = 8388606;          // so many steps to full scale, and that far a file of whole numbers goes
struct Lossless {          // the numbers come in as they are to lie there, 24 bits in the upper part of 32
  ExtAudioFileRef f = nullptr; ~Lossless() { if (f) ExtAudioFileDispose(f); }
  bool open(const std::string &p, double sr) { AudioStreamBasicDescription o = {}, c = {sr, kAudioFormatLinearPCM, (AudioFormatFlags)(kAudioFormatFlagIsSignedInteger | kAudioFormatFlagIsPacked), 8, 1, 8, 2, 32, 0}; o.mSampleRate = sr; o.mFormatID = kAudioFormatFLAC; o.mFormatFlags = kAppleLosslessFormatFlag_24BitSourceData; o.mChannelsPerFrame = 2; return !ExtAudioFileCreateWithURL((__bridge CFURLRef)[NSURL fileURLWithPath:@(p.c_str())], kAudioFileFLACType, &o, nullptr, kAudioFileFlags_EraseFile, &f) && !ExtAudioFileSetProperty(f, kExtAudioFileProperty_ClientDataFormat, sizeof c, &c); }
  bool put(int32_t *x, int n) { AudioBufferList l; l.mNumberBuffers = 1; l.mBuffers[0] = {2, (UInt32)n * 8, x}; return !ExtAudioFileWrite(f, (UInt32)n, &l); } bool close() { const OSStatus e = f ? ExtAudioFileDispose(f) : 1; f = nullptr; return !e; }
};
// One sound into one such file. No: something in it is over full scale, or it could not be written, and then there is none
inline bool lossless(const float *l, const float *r, long n, double sr, const std::string &path) {
  Lossless z; bool ok = z.open(path, sr); std::vector<int32_t> b(65536 * 2); for (long at = 0; ok && at < n; at += 65536) { const int m = (int)std::min<long>(65536, n - at); for (int i = 0; ok && i < m * 2; i++) { const double y = (double)(i & 1 ? r : l)[at + i / 2] * FULL24; ok = std::fabs(y) <= TOP24; b[(size_t)i] = ok ? (int32_t)std::lrint(y) * 256 : 0; } ok = ok && z.put(b.data(), m); }
  ok = z.close() && ok; if (!ok) unlink(path.c_str()); return ok;
}
// Are they one sound, the one in whole numbers and the other in floats (a WAV as stems.mm writes them), but for the rounding? They are read side by side, and only until they part
inline bool oneSound(const std::string &flac, const std::string &wav) {
  ExtAudioFileRef f = nullptr; FILE *h = fopen(wav.c_str(), "rb"); struct stat st; uint8_t q[44]; if (!h) return false; bool same = !fstat(fileno(h), &st) && fread(q, 1, 44, h) == 44 && !std::memcmp(q, "RIFF", 4) && q[20] == 3 && q[22] == 2 && q[34] == 32 && !std::memcmp(q + 36, "data", 4) && !ExtAudioFileOpenURL((__bridge CFURLRef)[NSURL fileURLWithPath:@(flac.c_str())], &f) && f; uint32_t sr = 0; std::memcpy(&sr, q + 24, 4);
  if (same) { AudioStreamBasicDescription in = {}, o = {(double)sr, kAudioFormatLinearPCM, (AudioFormatFlags)kAudioFormatFlagsNativeFloatPacked, 8, 1, 8, 2, 32, 0}; UInt32 z = sizeof in; SInt64 n = 0; same = !ExtAudioFileGetProperty(f, kExtAudioFileProperty_FileDataFormat, &z, &in) && in.mSampleRate == sr && (z = sizeof n, !ExtAudioFileGetProperty(f, kExtAudioFileProperty_FileLengthFrames, &z, &n)) && n * 8 + 44 == st.st_size && !ExtAudioFileSetProperty(f, kExtAudioFileProperty_ClientDataFormat, sizeof o, &o); }
  std::vector<float> a(65536), b(65536); while (same) { AudioBufferList l; l.mNumberBuffers = 1; l.mBuffers[0] = {2, (UInt32)(a.size() * 4), a.data()}; UInt32 n = 32768; if (ExtAudioFileRead(f, &n, &l)) same = false; if (!same || !n) break; same = fread(b.data(), 8, n, h) == n; for (size_t i = 0; same && i < n * 2; i++) same = std::fabs(a[i] - b[i]) < 5e-7f; }
  if (f) ExtAudioFileDispose(f); fclose(h); return same;
}
// The stems of a song, written down for good. x: what the net made, where the floats lie, one after the other for the left and the right. in: the song. share(b, i): how much of what got lost on the way stem i takes at the beginning of the bth
// piece of B frames. home: the stem that takes what is left when the others are written, with those in it that are none. So the rounding costs nothing: together they are the song again, to the last bit of a file. to: where each of them goes; it
// comes back empty where the floats have to do, and those are fitted in their place. going: false stops it. What it gives back: nothing, or what went wrong
inline std::string fitted(const float *l, const float *r, long long n, const std::vector<float *> &x, const std::vector<int> &real, int home, const float *share, int B, double sr, std::vector<std::string> &to, const std::function<bool()> &going) {
  const int S = (int)x.size(), R = (int)real.size(), CH = 64 * B; std::vector<Lossless> z((size_t)R); std::vector<uint8_t> loud((size_t)R, 0), bad((size_t)R, 0); std::vector<std::vector<int32_t>> v((size_t)R, std::vector<int32_t>((size_t)CH * 2)); std::vector<int32_t *> o; for (auto &q : v) o.push_back(q.data()); const char *const full = "there is no room to write its stems down";
  for (int k = 0; k < R; k++) if (!z[(size_t)k].open(to[(size_t)k], sr)) return full; float *const *const xs = x.data(); const int *const is = real.data(); int32_t *const *const po = o.data(); Lossless *const pz = z.data(); uint8_t *const pl = loud.data(), *const pb = bad.data();
  for (int pass = 0; pass < 2 && (!pass || std::count(loud.begin(), loud.end(), 1)); pass++) for (long long a = 0; a < n; a += CH) { if (!going()) return "stopped"; const long long e = std::min(n, a + CH); const int m = (int)(e - a);
    dispatch_apply((size_t)((m + B - 1) / B), DISPATCH_APPLY_AUTO, ^(size_t q) { const long long u0 = a + (long long)q * B, u1 = std::min(e, u0 + B), b = u0 / B; for (long long t = u0; t < u1; t++) { const float u = (float)(t - u0) / (float)B; for (int c = 0; c < 2; c++) { const float in = (c ? r : l)[t]; float left = in; for (int i = 0; i < S; i++) left -= xs[i][t * 2 + c];
      double rest = std::rint((double)in * FULL24); int h = 0; for (int k = 0; k < R; k++) { const int i = is[k]; if (i == home) { h = k; continue; } const double y = std::rint(std::clamp((double)(xs[i][t * 2 + c] + left * (share[b * S + i] * (1 - u) + share[(b + 1) * S + i] * u)) * FULL24, -5e8, 5e8)); rest -= y; po[k][(t - a) * 2 + c] = (int32_t)y; } po[h][(t - a) * 2 + c] = (int32_t)std::clamp(rest, -2e9, 2e9); } } });
    dispatch_apply((size_t)R, DISPATCH_APPLY_AUTO, ^(size_t k) { int32_t *const w = po[k]; if (pass && pl[k]) { float *const g = xs[is[k]] + a * 2; for (int i = 0; i < m * 2; i++) g[i] = (float)(w[i] / FULL24); } if (pass || pl[k]) return; int32_t top = 0; for (int i = 0; i < m * 2; i++) top = std::max(top, std::abs(w[i])); if (top > TOP24) { pl[k] = 1; return; } for (int i = 0; i < m * 2; i++) w[i] *= 256; if (!pz[k].put(w, m)) pb[k] = 1; }); if (std::count(bad.begin(), bad.end(), 1)) return full; }
  for (int k = 0; k < R; k++) { if (!z[(size_t)k].close() && !loud[(size_t)k]) return full; if (loud[(size_t)k]) { unlink(to[(size_t)k].c_str()); to[(size_t)k].clear(); } } return "";
}
}  // namespace ch
