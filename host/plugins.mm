#import "plugins.h"
#import <AudioUnit/AUCocoaUIView.h>
#import <CommonCrypto/CommonDigest.h>
#include <algorithm>
#include "zstd.h"

namespace ch {

// ================================================================ the host's side of the conversation: where the song is
static OSStatus cbBeat(void *u, Float64 *beat, Float64 *tempo) { auto *a = (AuInst *)u; if (beat) *beat = a->beat; if (tempo) *tempo = a->bps * 60; return noErr; }
static OSStatus cbBar(void *u, UInt32 *delta, Float32 *num, UInt32 *den, Float64 *down) { auto *a = (AuInst *)u; if (delta) { double s = std::ceil(a->beat) - a->beat; *delta = (UInt32)(s / a->bps * 48000); } if (num) *num = 4; if (den) *den = 4; if (down) *down = a->down; return noErr; }
static OSStatus cbPlay(void *u, Boolean *play, Boolean *changed, Float64 *sample, Boolean *cyc, Float64 *cs, Float64 *ce) { auto *a = (AuInst *)u; if (play) *play = 1; if (changed) *changed = 0; if (sample) *sample = a->sample; if (cyc) *cyc = 0; if (cs) *cs = 0; if (ce) *ce = 0; return noErr; }
static OSStatus cbPlay2(void *u, Boolean *play, Boolean *rec, Boolean *changed, Float64 *sample, Boolean *cyc, Float64 *cs, Float64 *ce) { if (rec) *rec = 0; return cbPlay(u, play, changed, sample, cyc, cs, ce); }
static OSStatus cbInput(void *u, AudioUnitRenderActionFlags *, const AudioTimeStamp *, UInt32 bus, UInt32 n, AudioBufferList *b) {
  auto *a = (AuInst *)u; for (UInt32 i = 0; i < b->mNumberBuffers; i++) { const float *s = bus == 0 ? (i ? a->inR : a->inL) : nullptr; size_t by = std::min<size_t>(b->mBuffers[i].mDataByteSize, n * 4); if (!b->mBuffers[i].mData) continue; if (s) std::memcpy(b->mBuffers[i].mData, s, by); else std::memset(b->mBuffers[i].mData, 0, by); } return noErr;
}
static void where(AuInst &a, const Timeline &t, int behind = 0) { double org = t.org[0], shift = org - std::floor(org / 4) * 4; a.beat = t.b[0] - shift - behind * t.bps / t.sr; a.bps = t.bps; a.down = std::floor(a.beat / 4 + 1e-9) * 4; }
static OSStatus pull(AuInst &a, float *l, float *r, int n) {
  struct { AudioBufferList l; AudioBuffer more; } b; b.l.mNumberBuffers = 2; b.l.mBuffers[0] = {1, (UInt32)n * 4, l}; AudioBuffer *q = b.l.mBuffers; q[1] = {1, (UInt32)n * 4, r}; AudioUnitRenderActionFlags f = 0; AudioTimeStamp ts = {}; ts.mFlags = kAudioTimeStampSampleTimeValid; ts.mSampleTime = a.sample;
  OSStatus e = AudioUnitRender(a.au, &f, &ts, 0, (UInt32)n, &b.l); a.sample += n; if (e) { std::memset(l, 0, n * 4); std::memset(r, 0, n * 4); return e; } if (q[0].mData != l) std::memcpy(l, q[0].mData, n * 4); if (q[1].mData != r) std::memcpy(r, q[1].mData, n * 4); return noErr;
}

// ================================================================ the instrument head
PluginHead::PluginHead(AuInst *inst, float rate, int octave) : now(inst) { describe(*inst, octave); setup(T_PLUGIN, specs.data(), (int)specs.size(), rate); for (int i = 0; i < inst->n; i++) { int k = U_PAR + i; base[k] = want[k] = val[k] = inst->start[i]; nrm[k] = inst->start[i]; } shown = inst; }
PluginHead::~PluginHead() { delete now; delete tail; delete next.load(); delete used.load(); }
Spec PluginHead::face(const AuParam &a) {
  text.push_back("p" + std::to_string(a.id)); const char *k = text.back().c_str(); text.push_back(a.name); Spec s = {k, text.back().c_str(), 'f', 0, 0, 1, "%", false, nullptr, -1, 0, -1, 0, "The plug-in's own knob"}; if (a.id == 7000000 || a.id == 218) { s.m1 = M_MORPH; s.a1 = .3f; } return s;
}
void PluginHead::describe(const AuInst &a, int octave) {
  specs.reserve(MAXPAR); for (const Spec &q : SP_PLUGIN) specs.push_back(q); specs[U_OCT].def = (float)octave;
  for (int i = 0; i < a.n; i++) specs.push_back(face(a.par[i]));
}
// A preset may call its macros something else: show the names of the sound that is loaded.
void PluginHead::rename(const AuInst &a) { for (int i = 0; i < a.n && U_PAR + i < (int)specs.size(); i++) { text.push_back(a.par[i].name); specs[(size_t)(U_PAR + i)].label = text.back().c_str(); } }
void PluginHead::play(AuInst &a, const Timeline &t, double from, double to, float *l, float *r, bool notesOn) {
  double b0 = t.b[0], fpb = t.frames / (t.b[t.chunks] - b0); auto fr = [&](double b) { return clampv((int)((b - b0) * fpb), 0, t.frames - 1); }; nm = 0;
  if (notesOn) for (int i = 0; i < nev; i++) {
    const Ev &e = ev[i]; double at = e.beat; if (e.lane == LANE_OFF) { double b = b0 + e.frame / fpb; for (int k = 0; k < a.noff; k++) if (!a.off[k].live) a.off[k].beat = std::min(a.off[k].beat, b); continue; } if (at < from || at >= to) { if (!e.live) continue; }
    if (e.lane == LANE_KEYUP) { for (int k = 0; k < a.noff; k++) if (a.off[k].key == e.midi) a.off[k].beat = std::min(a.off[k].beat, b0 + e.frame / fpb); continue; }
    int k = key(e, t, (int)val[U_OCT]); lastNote = k; light(e); if (e.flags & SF_SLIDE) for (int j = 0; j < a.noff; j++) if (std::fabs(a.off[j].beat - at) < .03) a.off[j].beat = at + .03;    // overlap, so a mono sound glides
    for (int j = 0; j < a.noff; j++) if (a.off[j].key == k) { push(e.frame, 0, 0x80, k, 0); a.off[j] = a.off[--a.noff]; j--; }
    push(e.frame, 1, 0x90, k, clampv((int)(e.vel * 127), 1, 127)); double len = e.live ? 1e6 : std::max(.02, (double)e.gate * val[U_HOLD] * .985); if (a.noff < 96) a.off[a.noff++] = {e.live ? 1e9 : at + len, k, (bool)e.live};
  }
  double end = t.b[t.chunks]; for (int j = 0; j < a.noff; j++) if (a.off[j].beat < end) { push(std::max(0, fr(a.off[j].beat)), 0, 0x80, a.off[j].key, 0); a.off[j] = a.off[--a.noff]; j--; }
  for (int i = 1; i < nm; i++) { M x = midi[i]; int j = i - 1; while (j >= 0 && (midi[j].frame > x.frame || (midi[j].frame == x.frame && midi[j].order > x.order))) { midi[j + 1] = midi[j]; j--; } midi[j + 1] = x; }
  for (int i = 0; i < nm; i++) MusicDeviceMIDIEvent(a.au, midi[i].st, midi[i].key, midi[i].vel, (UInt32)midi[i].frame);
  where(a, t); pull(a, l, r, t.frames);
}
void PluginHead::run(const Timeline &t) {
  for (int c = 0; c < t.chunks; c++) settle(t, c); std::fill(A.begin(), A.begin() + t.frames, 0.f); double b0 = t.b[0], b1 = t.b[t.chunks], cut = 1e30;
  if (next.load(std::memory_order_acquire) && !tail && !used.load(std::memory_order_acquire)) {             // a new sound is waiting: change over on the bar line
    double bar = t.org[0] + std::ceil((b0 - t.org[0]) / 4 - 1e-9) * 4; if (bar < b1 || !now) cut = std::max(bar < b1 ? bar : b0, b0);
  }
  if (cut < 1e29) {
    tail = now; tailLeft = (int)(1.6f * sr); now = next.exchange(nullptr, std::memory_order_acq_rel); shown.store(now, std::memory_order_release); for (int i = 0; i < now->n && U_PAR + i < np; i++) { int k = U_PAR + i; base[k] = want[k] = val[k] = nrm[k] = now->start[i]; }
    if (tail) for (int j = 0; j < tail->noff; j++) tail->off[j].beat = std::min(tail->off[j].beat, cut);
  }
  for (int i = 0; i < now->n && U_PAR + i < np; i++) { float v = val[U_PAR + i]; if (std::fabs(v - now->sent[i]) > 2e-4f) { now->sent[i] = v; AudioUnitSetParameter(now->au, now->par[i].id, kAudioUnitScope_Global, 0, now->par[i].lo + (now->par[i].hi - now->par[i].lo) * v, 0); } }
  if (tail) { play(*tail, t, b0, cut < 1e29 ? cut : b0, tL.data(), tR.data(), cut < 1e29); play(*now, t, cut < 1e29 ? cut : b0, b1, L.data(), R.data(), true); float g = std::min(1.f, tailLeft / (.6f * sr)), st = 1 / (.6f * sr); for (int i = 0; i < t.frames; i++) { if (tailLeft-- < .6f * sr) g = std::max(0.f, g - st); L[i] += tL[i] * g; R[i] += tR[i] * g; } if (tailLeft <= 0) { used.store(tail, std::memory_order_release); tail = nullptr; } }
  else play(*now, t, b0, b1, L.data(), R.data(), true);
}

void AuInsert::process(float *L, float *R, int n, const Timeline &t) {
  where(*a, t, behind); a->inL = L; a->inR = R; if (pull(*a, oL.data(), oR.data(), n) == noErr) { std::memcpy(L, oL.data(), n * 4); std::memcpy(R, oR.data(), n * 4); }
}

// ================================================================ loading
static void later(void *u, AudioUnit, AudioUnitPropertyID, AudioUnitScope, AudioUnitElement) { ((AuInst *)u)->stirred = true; }          // on whatever thread the plug-in likes: only a note is made of it (Control::plugTick)
int AuInst::readLag(double sr) { Float64 s = 0; UInt32 z = 8; if (AudioUnitGetProperty(au, kAudioUnitProperty_Latency, kAudioUnitScope_Global, 0, &s, &z)) s = 0; latency = s; lag = (int)std::llround(clampv(s, 0., 2.) * sr); return lag; }
AuInst::~AuInst() { if (listener) AUListenerDispose(listener); if (au) { AudioUnitRemovePropertyListenerWithUserData(au, kAudioUnitProperty_Latency, later, this); AudioUnitUninitialize(au); AudioComponentInstanceDispose(au); } }
static std::string str(NSString *s) { return s ? s.UTF8String : ""; }
static NSString *ns(const std::string &s) { return [NSString stringWithUTF8String:s.c_str()] ?: [[NSString alloc] initWithBytes:s.data() length:s.size() encoding:NSISOLatin1StringEncoding]; }
static NSDictionary *classInfo(AudioUnit au) { CFPropertyListRef p = nullptr; UInt32 s = sizeof p; return AudioUnitGetProperty(au, kAudioUnitProperty_ClassInfo, kAudioUnitScope_Global, 0, &p, &s) == noErr && p ? (__bridge_transfer NSDictionary *)p : nil; }
static OSStatus setInfo(AudioUnit au, NSDictionary *d) { CFPropertyListRef p = (__bridge CFPropertyListRef)d; OSStatus e = AudioUnitSetProperty(au, kAudioUnitProperty_ClassInfo, kAudioUnitScope_Global, 0, &p, sizeof p); if (!e) { AudioUnitParameter q = {au, kAUParameterListener_AnyParameter, 0, 0}; AUParameterListenerNotify(nullptr, nullptr, &q); } return e; }

bool PluginHost::allowed(uint32_t man, const std::string &name) const { return only.empty() || (man == fourcc("appl") && std::find(only.begin(), only.end(), name) != only.end()); }
void PluginHost::scan() {
  entries.clear(); for (uint32_t ty : {(uint32_t)kAudioUnitType_MusicDevice, (uint32_t)kAudioUnitType_MusicEffect, (uint32_t)kAudioUnitType_Effect}) {
    AudioComponentDescription d = {ty, 0, 0, 0, 0}; AudioComponent c = nullptr; while ((c = AudioComponentFindNext(c, &d))) {
      AudioComponentDescription q; AudioComponentGetDescription(c, &q); CFStringRef nm = nullptr; AudioComponentCopyName(c, &nm); NSString *full = (__bridge_transfer NSString *)nm ?: @"?"; NSRange r = [full rangeOfString:@": "]; if (!allowed(q.componentManufacturer, str(r.length ? [full substringFromIndex:NSMaxRange(r)] : full))) continue; Entry e; e.type = q.componentType; e.sub = q.componentSubType; e.man = q.componentManufacturer; e.effect = ty != kAudioUnitType_MusicDevice; e.maker = r.length ? str([full substringToIndex:r.location]) : ""; e.name = r.length ? str([full substringFromIndex:NSMaxRange(r)]) : str(full); entries.push_back(e); } }
  auto rank = [](const Entry &e) { return e.man == XFER ? (e.sub == SERUM2 ? 0 : e.sub == SERUM1 ? 1 : 2) : e.man == fourcc("appl") ? 9 : 5; }; std::stable_sort(entries.begin(), entries.end(), [&](const Entry &a, const Entry &b) { return rank(a) != rank(b) ? rank(a) < rank(b) : a.name < b.name; });
}

static NSString *paramName(AudioUnit au, uint32_t id, AudioUnitParameterInfo &pi) {
  pi = {}; UInt32 s = sizeof pi; if (AudioUnitGetProperty(au, kAudioUnitProperty_ParameterInfo, kAudioUnitScope_Global, id, &pi, &s)) return nil; NSString *n = nil; if ((pi.flags & kAudioUnitParameterFlag_HasCFNameString) && pi.cfNameString) { n = [(__bridge NSString *)pi.cfNameString copy]; if (pi.flags & kAudioUnitParameterFlag_CFNameRelease) CFRelease(pi.cfNameString); } else n = [NSString stringWithUTF8String:pi.name]; return n ?: @"";
}
// Which of a plug-in's knobs sit on the head's face to begin with: its macros, then filter and wavetable position.
std::vector<uint32_t> PluginHost::favourites(AudioUnit au, uint32_t sub, const std::vector<uint32_t> &want) {
  if (!want.empty()) return want; UInt32 sz = 0; AudioUnitGetPropertyInfo(au, kAudioUnitProperty_ParameterList, kAudioUnitScope_Global, 0, &sz, nullptr); std::vector<uint32_t> ids(sz / 4), out; if (!ids.empty()) AudioUnitGetProperty(au, kAudioUnitProperty_ParameterList, kAudioUnitScope_Global, 0, ids.data(), &sz);
  // Serum renames its macros to whatever the preset calls them, so they are found by number, the rest by name.
  static const std::vector<uint32_t> MAC2 = {7000000, 7001000, 7002000, 7003000, 7004000, 7005000, 7006000, 7007000}, MAC1 = {218, 219, 220, 221}; NSArray *names = sub == SERUM2 ? @[@"Filter 1 Freq", @"Filter 1 Res", @"A WT Pos", @"B WT Pos"] : @[@"Fil Cutoff", @"Fil Reso", @"A WTPos", @"B WTPos", @"Fil Driv", @"Dist_Drv", @"Verb Wet", @"Dly_Wet"];
  if (sub == SERUM1 || sub == SERUM2) { for (uint32_t m : sub == SERUM2 ? MAC2 : MAC1) if (std::find(ids.begin(), ids.end(), m) != ids.end()) out.push_back(m); NSMutableDictionary *by = [NSMutableDictionary new]; for (uint32_t id : ids) { AudioUnitParameterInfo pi; NSString *n = paramName(au, id, pi); if (n && !by[n]) by[n] = @(id); } for (NSString *n in names) if (by[n]) out.push_back([by[n] unsignedIntValue]); }
  else for (uint32_t id : ids) { AudioUnitParameterInfo pi; NSString *n = paramName(au, id, pi); if (n.length && (pi.flags & kAudioUnitParameterFlag_IsWritable) && !(pi.flags & kAudioUnitParameterFlag_ExpertMode)) out.push_back(id); if (out.size() >= 12) break; }
  return out;
}

bool PluginHost::knob(AudioUnit au, uint32_t id, AuParam &p, float &at) {
  AudioUnitParameterInfo pi; NSString *n = paramName(au, id, pi); if (!n) return false; p.id = id; p.lo = pi.minValue; p.hi = pi.maxValue > pi.minValue ? pi.maxValue : pi.minValue + 1; p.def = pi.defaultValue; p.name = str(n); float v = p.lo; AudioUnitGetParameter(au, id, kAudioUnitScope_Global, 0, &v); at = clampv((v - p.lo) / (p.hi - p.lo), 0.f, 1.f); return true;
}

AuInst *PluginHost::make(const PluginInfo &i, std::string &err) {
  if (!allowed(i.man, i.name)) { err = i.name + " isn't one of the plug-ins this copy may open"; return nullptr; } AudioComponentDescription d = {i.type, i.sub, i.man, 0, 0}; AudioComponent c = AudioComponentFindNext(nullptr, &d); if (!c) { err = i.name + " isn't installed on this Mac"; return nullptr; }
  auto a = std::make_unique<AuInst>(); OSStatus e = AudioComponentInstanceNew(c, &a->au); if (e || !a->au) { err = i.name + " wouldn't open (error " + std::to_string((int)e) + ")"; a->au = nullptr; return nullptr; }
  a->effect = i.type != kAudioUnitType_MusicDevice; AudioStreamBasicDescription f = {sr, kAudioFormatLinearPCM, (AudioFormatFlags)kAudioFormatFlagsNativeFloatPacked | (AudioFormatFlags)kAudioFormatFlagIsNonInterleaved, 4, 1, 4, 2, 32, 0}; UInt32 mf = MAXF;
  AudioUnitSetProperty(a->au, kAudioUnitProperty_MaximumFramesPerSlice, kAudioUnitScope_Global, 0, &mf, 4); e = AudioUnitSetProperty(a->au, kAudioUnitProperty_StreamFormat, kAudioUnitScope_Output, 0, &f, sizeof f); if (e) { err = i.name + " can't do stereo at 48 kHz (error " + std::to_string((int)e) + ")"; return nullptr; }
  if (a->effect) { AudioUnitSetProperty(a->au, kAudioUnitProperty_StreamFormat, kAudioUnitScope_Input, 0, &f, sizeof f); AURenderCallbackStruct cb = {cbInput, a.get()}; AudioUnitSetProperty(a->au, kAudioUnitProperty_SetRenderCallback, kAudioUnitScope_Input, 0, &cb, sizeof cb); }
  HostCallbackInfo h = {}; h.hostUserData = a.get(); h.beatAndTempoProc = cbBeat; h.musicalTimeLocationProc = cbBar; h.transportStateProc = cbPlay; h.transportStateProc2 = cbPlay2; AudioUnitSetProperty(a->au, kAudioUnitProperty_HostCallbacks, kAudioUnitScope_Global, 0, &h, sizeof h);
  e = AudioUnitInitialize(a->au); if (e) { err = i.name + " wouldn't start (error " + std::to_string((int)e) + ")"; return nullptr; }
  if (!i.state.empty()) { if (!restore(a.get(), i.state)) err = i.name + " didn't accept its saved sound"; a->presetName = i.presetName; } else if (!i.preset.empty()) loadPreset(a.get(), i.preset, a->presetName, err);
  for (uint32_t id : favourites(a->au, i.sub, i.ids)) { int k = a->n; if (k >= MAXAU) break; if (knob(a->au, id, a->par[k], a->start[k])) { a->sent[k] = a->start[k]; a->n = k + 1; } }
  a->readLag(sr); AudioUnitAddPropertyListener(a->au, kAudioUnitProperty_Latency, later, a.get());
  AuInst *raw = a.get(); PluginHost *me = this; AUListenerCreateWithDispatchQueue(&a->listener, .03f, dispatch_get_main_queue(), ^(void *, const AudioUnitParameter *p, AudioUnitParameterValue v) { if (!p || !me->touched) return; auto k = raw->known.find(p->mParameterID); bool same = k != raw->known.end() && k->second == v; raw->known[p->mParameterID] = v; if (!same) me->touched(raw, p->mParameterID, v); });   // macOS also reports every knob once when listening starts: that isn't a move
 hear(raw, false); return a.release();
}

// macOS has no way to listen to all of a plug-in's knobs at once, so they are asked for one by one: the few on the face
// always, the rest (Serum 2 has 2,622) only while "Add a knob" is waiting for one to move.
void PluginHost::hear(AuInst *a, bool all) {
  if (!a || !a->listener) return; std::vector<uint32_t> ids; if (all) { UInt32 z = 0; AudioUnitGetPropertyInfo(a->au, kAudioUnitProperty_ParameterList, kAudioUnitScope_Global, 0, &z, nullptr); ids.resize(z / 4); if (z) AudioUnitGetProperty(a->au, kAudioUnitProperty_ParameterList, kAudioUnitScope_Global, 0, ids.data(), &z); } else for (int i = 0; i < a->n; i++) ids.push_back(a->par[i].id);
  std::sort(ids.begin(), ids.end()); for (uint32_t id : a->heard) if (!std::binary_search(ids.begin(), ids.end(), id)) { AudioUnitParameter p = {a->au, id, kAudioUnitScope_Global, 0}; AUListenerRemoveParameter(a->listener, nullptr, &p); }
  std::sort(a->heard.begin(), a->heard.end()); for (uint32_t id : ids) if (!std::binary_search(a->heard.begin(), a->heard.end(), id)) { AudioUnitParameter p = {a->au, id, kAudioUnitScope_Global, 0}; float v = 0; AudioUnitGetParameter(a->au, id, kAudioUnitScope_Global, 0, &v); a->known[id] = v; AUListenerAddParameter(a->listener, nullptr, &p); } a->heard = ids;
}

std::string PluginHost::state(AuInst *a) { NSDictionary *d = a && a->au ? classInfo(a->au) : nil; if (!d) return ""; NSData *x = [NSPropertyListSerialization dataWithPropertyList:d format:NSPropertyListBinaryFormat_v1_0 options:0 error:nil]; return x ? std::string((const char *)x.bytes, x.length) : ""; }
bool PluginHost::restore(AuInst *a, const std::string &s) { id d = [NSPropertyListSerialization propertyListWithData:[NSData dataWithBytes:s.data() length:s.size()] options:0 format:nil error:nil]; return [d isKindOfClass:NSDictionary.class] && setInfo(a->au, d) == noErr; }

// ---------------------------------------------------------------- presets straight from disk
// Serum 1 keeps its state as the same FXP chunk its preset files use. Two header fields in the files need correcting before
// the plug-in takes them: the chunk size (the files count eight bytes too many) and the parameter count.
static NSDictionary *fromFxp(NSDictionary *base, NSData *file, std::string &name) {
  NSData *own = base[@"vstdata"]; if (![own isKindOfClass:NSData.class] || own.length < 60 || file.length < 60 || std::memcmp(file.bytes, "CcnK", 4) || std::memcmp((const char *)file.bytes + 16, "XfsX", 4)) return nil;
  NSMutableData *x = [file mutableCopy]; uint8_t *b = (uint8_t *)x.mutableBytes; uint32_t n = CFSwapInt32HostToBig((uint32_t)x.length - 8); std::memcpy(b + 4, &n, 4); std::memcpy(b + 24, (const uint8_t *)own.bytes + 24, 4); char t[29] = {0}; std::memcpy(t, b + 28, 28); name = t; NSMutableDictionary *d = [base mutableCopy]; d[@"vstdata"] = x; d[@"name"] = ns(name); return d;
}
// Serum 2 presets and Serum 2's saved state are the same container: "XferJson", a JSON header, then CBOR inside Zstandard.
// A preset becomes plug-in state by naming the component it is for and wrapping it again.
static NSData *xfer(NSDictionary *meta, const std::vector<uint8_t> &cbor, NSString *component) {
  if (cbor.empty() || cbor[0] >> 5 != 5) return nil; int a = cbor[0] & 31; size_t skip; uint32_t n; std::vector<uint8_t> c; auto text = [&](const char *s) { size_t l = std::strlen(s); c.push_back((uint8_t)(0x60 | l)); c.insert(c.end(), s, s + l); }; const char *comp = component.UTF8String;
  if (a < 24) { n = (uint32_t)a; skip = 1; } else if (a == 24 && cbor.size() > 2) { n = cbor[1]; skip = 2; } else if (a == 25 && cbor.size() > 3) { n = cbor[1] << 8 | cbor[2]; skip = 3; } else if (a == 31) { n = 0; skip = 1; } else return nil;
  if (a == 31) { c.push_back(cbor[0]); text("component"); text(comp); c.insert(c.end(), cbor.begin() + 1, cbor.end()); } else { n++; c = {0xB9, (uint8_t)(n >> 8), (uint8_t)n}; c.insert(c.end(), cbor.begin() + (long)skip, cbor.end()); text("component"); text(comp); }
  std::vector<uint8_t> z = {0x28, 0xB5, 0x2F, 0xFD, 0xA0}; uint32_t cn = (uint32_t)c.size(); for (int i = 0; i < 4; i++) z.push_back((uint8_t)(cn >> (8 * i))); for (size_t o = 0; o < c.size();) { size_t k = std::min<size_t>(131072, c.size() - o); uint32_t h = (uint32_t)(k << 3) | (o + k >= c.size()); for (int i = 0; i < 3; i++) z.push_back((uint8_t)(h >> (8 * i))); z.insert(z.end(), c.begin() + (long)o, c.begin() + (long)(o + k)); o += k; }
  unsigned char md[16];
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-declarations"
  CC_MD5(z.data(), (CC_LONG)z.size(), md);   // the container's own checksum, not security
#pragma clang diagnostic pop
  NSMutableString *hash = [NSMutableString new]; for (int i = 0; i < 16; i++) [hash appendFormat:@"%02x", md[i]]; NSMutableDictionary *j = [NSMutableDictionary dictionaryWithDictionary:@{@"component": component, @"hash": hash}];
  for (NSString *k in @[@"product", @"productVersion", @"url", @"vendor", @"version"]) if (meta[k]) j[k] = meta[k]; if ([component isEqual:@"controller"]) for (NSString *k in @[@"presetAuthor", @"presetDescription", @"presetName"]) j[k] = meta[k] ?: @"";
  NSData *js = [NSJSONSerialization dataWithJSONObject:j options:NSJSONWritingWithoutEscapingSlashes error:nil]; if (!js) return nil; NSMutableData *o = [NSMutableData dataWithBytes:"XferJson\0" length:9]; uint64_t jl = js.length; [o appendBytes:&jl length:8]; [o appendData:js]; uint32_t tail[2] = {cn, 2}; [o appendBytes:tail length:8]; [o appendBytes:z.data() length:z.size()]; return o;
}
static NSDictionary *fromSerum2(NSDictionary *base, NSData *file, std::string &name) {
  const uint8_t *b = (const uint8_t *)file.bytes; size_t n = file.length; if (n < 40 || std::memcmp(b, "XferJson", 8)) return nil; uint64_t jl; std::memcpy(&jl, b + 9, 8); if (jl > n - 25) return nil; id meta = [NSJSONSerialization JSONObjectWithData:[file subdataWithRange:NSMakeRange(17, jl)] options:0 error:nil]; if (![meta isKindOfClass:NSDictionary.class]) return nil;
  std::vector<uint8_t> c; if (!zstdlite::decompress(b + 17 + jl + 8, n - 17 - jl - 8, c)) return nil; NSData *p = xfer(meta, c, @"processor"), *q = xfer(meta, c, @"controller"); if (!p || !q) return nil; name = str([meta[@"presetName"] isKindOfClass:NSString.class] ? meta[@"presetName"] : @""); NSMutableDictionary *d = [base mutableCopy]; d[@"Processor State"] = p; d[@"Controller State"] = q; [d removeObjectForKey:@"data"]; d[@"name"] = ns(name); return d;
}
bool PluginHost::loadPreset(AuInst *a, const std::string &path, std::string &name, std::string &err) {
  NSString *p = ns(path); NSData *f = [NSData dataWithContentsOfFile:p]; NSDictionary *base = classInfo(a->au), *d = nil; if (!f) { err = "Couldn't read " + str(p.lastPathComponent); return false; } NSString *x = p.pathExtension.lowercaseString;
  if ([x isEqual:@"fxp"]) d = fromFxp(base, f, name); else if ([x isEqual:@"serumpreset"]) d = fromSerum2(base, f, name); else if ([x isEqual:@"aupreset"]) { id q = [NSPropertyListSerialization propertyListWithData:f options:0 format:nil error:nil]; if ([q isKindOfClass:NSDictionary.class]) { d = q; name = str([q[@"name"] isKindOfClass:NSString.class] ? q[@"name"] : nil); } }
  if (!d) { err = str(p.lastPathComponent) + " isn't a preset this plug-in can read"; return false; } if (name.empty()) name = str(p.lastPathComponent.stringByDeletingPathExtension); OSStatus e = setInfo(a->au, d); if (e) { err = "The plug-in refused " + name + " (error " + std::to_string((int)e) + ")"; return false; } return true;
}
const std::vector<PluginHost::Preset> &PluginHost::presets(const PluginInfo &i) {
  auto it = cache.find(i.sub); if (it != cache.end()) return it->second; std::vector<Preset> v; NSFileManager *fm = NSFileManager.defaultManager; NSMutableArray<NSString *> *roots = [NSMutableArray new]; NSSet *ext;
  if (i.man == XFER && i.sub == SERUM1) { ext = [NSSet setWithObject:@"fxp"]; [roots addObjectsFromArray:@[@"/Library/Audio/Presets/Xfer Records/Serum Presets/Presets", [@"~/Library/Audio/Presets/Xfer Records/Serum Presets/Presets" stringByExpandingTildeInPath]]]; }
  else if (i.man == XFER && i.sub == SERUM2) { ext = [NSSet setWithObject:@"serumpreset"]; [roots addObjectsFromArray:@[@"/Library/Audio/Presets/Xfer Records/Serum 2 Presets/Presets", [@"~/Library/Audio/Presets/Xfer Records/Serum 2 Presets/Presets" stringByExpandingTildeInPath]]]; }
  else { ext = [NSSet setWithObject:@"aupreset"]; for (NSString *b in @[@"/Library/Audio/Presets", [@"~/Library/Audio/Presets" stringByExpandingTildeInPath]]) if (![[NSString stringWithFormat:@"/%@/%@/", ns(i.maker), ns(i.name)] containsString:@"/../"]) [roots addObject:[NSString stringWithFormat:@"%@/%@/%@", b, ns(i.maker), ns(i.name)]]; }          // a song from somebody else says these names: they stay in there
  for (NSString *r in roots) for (NSString *f in [fm enumeratorAtPath:r]) if ([ext containsObject:f.pathExtension.lowercaseString]) { NSString *c = f.stringByDeletingLastPathComponent; if ([c hasPrefix:@"Factory/"]) c = [c substringFromIndex:8]; v.push_back({str(f.lastPathComponent.stringByDeletingPathExtension), c.length ? str(c) : "Presets", str([r stringByAppendingPathComponent:f])}); }
  std::sort(v.begin(), v.end(), [](const Preset &a, const Preset &b) { int c = strcasecmp(a.cat.c_str(), b.cat.c_str()); return c ? c < 0 : strcasecmp(a.name.c_str(), b.name.c_str()) < 0; }); return cache[i.sub] = v;
}

// ================================================================ the plug-in's own window
NSView *PluginHost::editor(AuInst *a) {
  UInt32 s = 0; Boolean w; if (AudioUnitGetPropertyInfo(a->au, kAudioUnitProperty_CocoaUI, kAudioUnitScope_Global, 0, &s, &w) || s < sizeof(AudioUnitCocoaViewInfo)) return nil; std::vector<uint8_t> b(s); if (AudioUnitGetProperty(a->au, kAudioUnitProperty_CocoaUI, kAudioUnitScope_Global, 0, b.data(), &s)) return nil; auto *v = (AudioUnitCocoaViewInfo *)b.data();
  NSString *cn = (__bridge_transfer NSString *)v->mCocoaAUViewClass[0]; NSURL *u = (__bridge_transfer NSURL *)v->mCocoaAUViewBundleLocation; Class k = NSClassFromString(cn); if (!k && u) k = [[NSBundle bundleWithURL:u] classNamed:cn]; if (!k) return nil; id f = [k new]; return [f respondsToSelector:@selector(uiViewForAudioUnit:withSize:)] ? [f uiViewForAudioUnit:a->au withSize:NSMakeSize(0, 0)] : nil;
}

}  // namespace ch
