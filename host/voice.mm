// Words that are typed, and what says them (engine/forge/says.h). They are heard in time with the song like any sound that is tried out, and kept as a sound like any other: a WAV among your own, in the folder Voices.
// Behind its audio the file has a card of ours (a chunk called "CHvo", as JSON): the words, who said them, and how every dial stood. So they can be changed at any time, on another Mac and in another song as well. Who doesn't
// know the card, an older copy of this app or any other program, passes over it and plays the sound.
// Nothing here changes the song: a region of it is laid by the window with the same messages as every other (web/js/voice.js), and is a step of Undo like every other.
//
// All of it is one message, {c: 'voice', do: …}. A tag that comes with it is in the answer, {t: 'voice', …}, which goes only to the window that asked.
//   make    renders it, writes it down and says where: {do: 'made', id, file, n, sec, bpm, at, end, words, left, late, …} or {do: 'made', id: '', why} when there is nothing to say. What it takes, and only `text` has to be there:
//           text: the words. who: the creature (`who` lists them), left out: the Ghost. set: {pitch, speed, size, dirt, breath, room, crowd}, each left out: as the creature has it by itself.
//           beat: so many beats from one word to the next (.5, 1, 4 …), 0 or left out: freely spoken. bpm: at this tempo, left out: the song's.
//           note: 'spoken', 'key' (the key note), 0 to 11 (C to B, where the creature is at home) or 12 to 127 (this very note), left out: as the creature likes it. root: which key note, 0 to 11, left out: that of the section that plays.
//           take: 1, 2, 3 …: the same words said once more. n: what it shall be called, left out: after the creature and the first words. dir: in which folder of your sounds, left out: Voices.
//           The same order gives the same sound to the last bit, and then it is the same file. A song can use `file` at once; the library lists it a moment later.
//   hear    the same, but it is only heard, over and over until `hear` comes without a text (bye: and nobody needs it any more): {do: 'heard', sec, round, at, end, words, left, late}. dim: the song steps back meanwhile. Whoever turns a dial asks for it again and again: only the last one counts
//   try     the same without a sound: {do: 'tried', …}. Whoever shows what it will be asks for this, and what is heard or kept right after it is there at once
//           pic: with any of the three, the answer has the picture of it: so many numbers from 0 to 100, how loud each piece of it is at its loudest
//   ask     how the words of `text` would be said, without saying them: {do: 'words', words: [[word, its sounds, what stands behind it, where it begins and ends in what was typed: -1 for one that nobody typed, out of a number] …], left}
//   cards   f: a list of ids of sounds. Which of them are words that were typed: {do: 'cards', list: {id: card, or 0}}. The card also says sec, how long it is, and till, where the last word ends
//   who     the creatures: {do: 'who', list: [{id, n, about, hz, dirt, breath, room, crowd, sings} …]}
#import "control.h"
#import "util.h"
#include <sys/stat.h>
#include "../engine/forge/speeches.h"

namespace ch {
static constexpr char CARD[5] = "CHvo"; static constexpr int SPOKEN = -1, KEY = -2; static const char *const PLACE_ = "Voices";

// ---------------------------------------------------------------- what is asked for
// Made whole: every dial that was left out is the creature's own, the tempo and the key are those of the song. key: the same in one line, by which two that are the same are known
struct Control::SayM { std::string text, who; say::Dials d; double beat = 0, bpm = 174; int note = SPOKEN, root = 5; uint64_t take = 1; std::string key; };
static double hertz(int pc, double near) { const double f = smith::hz(60 + pc); return f * std::exp2(std::round(std::log2(near / f))); }          // the C, D … nearest to where the creature speaks
Control::SayM Control::sayOf(NSDictionary *j, double bpm, int root) {
  SayM w; w.text = cut(U(j[@"text"]), 2400); const say::Creature &c = say::creature(U(j[@"who"])); w.who = c.id; const say::Dials o = say::own(c); NSDictionary *s = O(j[@"set"]); auto num = [&](NSString *k, double was, double lo, double hi) { return std::round(clampv(D(s[k], was), lo, hi) * 1000) / 1000; };
  w.d.pitch = num(@"pitch", o.pitch, -24, 24); w.d.speed = num(@"speed", o.speed, .4, 2.5); w.d.size = num(@"size", o.size, .5, 2); w.d.dirt = num(@"dirt", o.dirt, 0, 1); w.d.breath = num(@"breath", o.breath, 0, 1); w.d.room = num(@"room", o.room, 0, 1); w.d.crowd = clampv(I(s[@"crowd"], o.crowd), 1, 12);
  w.beat = clampv(D(j[@"beat"]), 0., 16.); if (w.beat > 0) w.beat = std::max(w.beat, .125); w.bpm = clampv(D(j[@"bpm"], bpm), 20., 999.); w.root = clampv(I(j[@"root"], root), 0, 11); w.take = (uint64_t)clampv(I(j[@"take"], 1), 1, 1000000); const std::string n = U(j[@"note"]); w.note = n == "spoken" ? SPOKEN : n == "key" ? KEY : [j[@"note"] isKindOfClass:NSNumber.class] ? clampv(I(j[@"note"]), 0, 127) : c.sings ? KEY : SPOKEN;
  char b[320]; std::snprintf(b, sizeof b, "%s|%g|%g|%g|%g|%g|%g|%d|%.9g|%.9g|%d|%d|%llu|", w.who.c_str(), w.d.pitch, w.d.speed, w.d.size, w.d.dirt, w.d.breath, w.d.room, w.d.crowd, w.beat, w.beat > 0 ? w.bpm : 0, w.note, w.note == KEY ? w.root : 0, (unsigned long long)w.take); w.key = b + w.text; return w;
}
// The card of it. sec, at, end: how long it became, and where each word begins and ends, in seconds
NSMutableDictionary *Control::sayJson(const SayM &w) { NSMutableDictionary *d = [@{@"v": @1, @"text": N(w.text), @"who": N(w.who), @"set": @{@"pitch": @(w.d.pitch), @"speed": @(w.d.speed), @"size": @(w.d.size), @"dirt": @(w.d.dirt), @"breath": @(w.d.breath), @"room": @(w.d.room), @"crowd": @(w.d.crowd)}, @"beat": @(w.beat), @"bpm": @(w.beat > 0 ? w.bpm : 0), @"note": w.note == KEY ? (id)@"key" : w.note == SPOKEN ? (id)@"spoken" : @(w.note), @"take": @(w.take)} mutableCopy]; if (w.note == KEY) d[@"root"] = @(w.root); return d; }
static NSArray *times(const std::vector<double> &v) { NSMutableArray *a = [NSMutableArray new]; for (double x : v) [a addObject:@(std::round(x * 1e4) / 1e4)]; return a; }
static NSArray *wordsJson(const say::Said &s) { NSMutableArray *a = [NSMutableArray new]; for (auto &w : s.words) [a addObject:@[N(w.text), N(say::spell(w.ph)), N(w.after ? std::string(1, w.after) : ""), @(w.from), @(w.to)]]; return a; }

// ---------------------------------------------------------------- what comes of it
struct Control::SaidM { SayM w; say::Said said; std::string late; std::vector<double> at, end; double sec = 0, lufs = -70; NSData *wav = nil; std::shared_ptr<Sample> play; };
// How loud each of n pieces of it is, for a small picture
static NSArray *picOf(const Sample &s, int n) { NSMutableArray *a = [NSMutableArray new]; const size_t len = std::min(s.l.size(), s.r.size()); for (int k = 0; k < n; k++) { float m = 0; for (size_t i = len * (size_t)k / (size_t)n; i < len * (size_t)(k + 1) / (size_t)n; i++) m = std::max({m, std::fabs(s.l[i]), std::fabs(s.r[i])}); [a addObject:@((int)std::lround(std::min(1.f, m) * 100))]; } return a; }
// 24 bits, and the card behind them
static NSData *wavOf(const smith::Wave &w, NSDictionary *card) {
  NSData *c = [NSJSONSerialization dataWithJSONObject:card options:NSJSONWritingSortedKeys error:nil] ?: NSData.data; const size_t n = w.n(), pad = n * 6 & 1, body = 44 + n * 6 + pad, all = body + 8 + c.length + (c.length & 1); NSMutableData *o = [NSMutableData dataWithLength:all]; uint8_t *b = (uint8_t *)o.mutableBytes; auto p2 = [&](size_t at, uint32_t v) { b[at] = (uint8_t)v; b[at + 1] = (uint8_t)(v >> 8); }; auto p4 = [&](size_t at, uint32_t v) { p2(at, v & 0xFFFF); p2(at + 2, v >> 16); };
  std::memcpy(b, "RIFF", 4); p4(4, (uint32_t)(all - 8)); std::memcpy(b + 8, "WAVEfmt ", 8); p4(16, 16); p2(20, 1); p2(22, 2); p4(24, 48000); p4(28, 288000); p2(32, 6); p2(34, 24); std::memcpy(b + 36, "data", 4); p4(40, (uint32_t)(n * 6)); uint8_t *q = b + 44; for (size_t i = 0; i < n; i++) for (const double x : {w.l[i], w.r[i]}) { const int32_t v = (int32_t)std::lrint(std::clamp(x, -1., 1.) * 8388607); *q++ = (uint8_t)v; *q++ = (uint8_t)(v >> 8); *q++ = (uint8_t)(v >> 16); }
  std::memcpy(b + body, CARD, 4); p4(body + 4, (uint32_t)c.length); std::memcpy(b + body + 8, c.bytes, c.length); return o;
}
// As the engine plays it: at its own rate. Only where that isn't 48000 the system has to convert it, and it does that from a file
static std::shared_ptr<Sample> playOf(const smith::Wave *w, NSData *wav, double rate) {
  if (w && rate == smith::SR) { auto s = std::make_shared<Sample>(); s->sr = rate; s->l.assign(w->l.begin(), w->l.end()); s->r.assign(w->r.begin(), w->r.end()); return s; }
  const std::string p = U(NSTemporaryDirectory()) + "/chimera-voice-" + U(NSUUID.UUID.UUIDString) + ".wav"; auto s = [wav writeToFile:N(p) atomically:NO] ? Library::decode(p, rate) : nullptr; unlink(p.c_str()); return s;          // it has only just been made here
}
std::shared_ptr<const Control::SaidM> Control::saidOf(const SayM &w, double rate) {
  auto v = std::make_shared<SaidM>(); v->w = w; say::Order o; o.text = w.text; o.who = w.who; o.d = w.d; o.take = w.take; o.step = w.beat > 0 ? w.beat * 60 / w.bpm : 0; const double at = say::creature(w.who).hz; o.note = w.note == SPOKEN ? 0 : w.note == KEY ? hertz(w.root, at) : w.note < 12 ? hertz(w.note, at) : smith::hz(w.note); say::Spoken s = say::say(o); v->said = std::move(s.said); if (!s.w.n()) return v;
  v->late = s.late; v->at = s.at; v->end = s.end; v->sec = (double)s.w.n() / smith::SR; v->lufs = say::heard(s.w); NSMutableDictionary *c = sayJson(w); c[@"sec"] = @(std::round(v->sec * 1e4) / 1e4); c[@"at"] = times(v->at); c[@"end"] = times(v->end); v->wav = wavOf(s.w, c); v->play = playOf(&s.w, v->wav, rate); return v;
}
// What a file says of itself. Any thread. Nil if there is no card in it, or none with words on it
NSDictionary *Control::cardIn(const std::string &path) {
  FILE *f = path.ends_with(".wav") ? fopen(path.c_str(), "rb") : nullptr; if (!f) return nil; uint8_t h[12]; NSDictionary *d = nil; if (fread(h, 1, 12, f) == 12 && !std::memcmp(h, "RIFF", 4) && !std::memcmp(h + 8, "WAVE", 4)) for (int k = 0; k < 64 && fread(h, 1, 8, f) == 8; k++) { const uint32_t n = (uint32_t)h[4] | (uint32_t)h[5] << 8 | (uint32_t)h[6] << 16 | (uint32_t)h[7] << 24;
    if (!std::memcmp(h, CARD, 4)) { if (n > 1 && n < 65536) { NSMutableData *b = [NSMutableData dataWithLength:n]; if (fread(b.mutableBytes, 1, n, f) == n) d = O([NSJSONSerialization JSONObjectWithData:b options:0 error:nil]); } break; } if (fseeko(f, (off_t)n + (n & 1), SEEK_CUR)) break; } fclose(f); return U(d[@"text"]).empty() ? nil : d;
}
// Whoever listens to a new file needn't guess what this one is, nor how fast
bool Control::cardKnown(const std::string &path, std::string &kind, double &bpm) { NSDictionary *d = cardIn(path); if (!d) return false; const SayM w = sayOf(d, 174, 5); kind = "vox"; bpm = w.beat > 0 ? w.bpm : 0; return true; }

// ---------------------------------------------------------------- the message
bool Control::voiceDo(std::shared_ptr<Client> who, NSDictionary *j, const std::string &c) {
  if (c != "voice") return false; const std::string w = U(j[@"do"]); NSString *tag = N(cut(U(j[@"tag"]), 60)); auto reply = [this, who, tag](NSString *what, NSDictionary *d) { NSMutableDictionary *m = [d mutableCopy] ?: [NSMutableDictionary new]; m[@"t"] = @"voice"; m[@"do"] = what; m[@"tag"] = tag; answer(who, m); }; auto ok = alive; if (!voiceQ) voiceQ = dispatch_queue_create("chimera.voice", dispatch_queue_attr_make_with_qos_class(DISPATCH_QUEUE_SERIAL, QOS_CLASS_USER_INITIATED, 0));
  if (w == "who") { NSMutableArray *a = [NSMutableArray new]; for (auto &x : say::CREATURES) [a addObject:@{@"id": @(x.id), @"n": @(x.name), @"about": @(x.about), @"hz": @(x.hz), @"dirt": @(x.dirt), @"breath": @(x.breath), @"room": @(x.room), @"crowd": @(x.crowd), @"sings": @(x.sings)}]; reply(@"who", @{@"list": a}); return true; }
  if (w == "ask") { const say::Said s = say::read(cut(U(j[@"text"]), 2400)); reply(@"words", @{@"words": wordsJson(s), @"left": N(s.left)}); return true; }
  if (w == "cards") {          // read behind the scenes: a folder may lie on a slow disk. The app's own that say something have no card, but what they say is known
    std::vector<std::pair<std::string, std::string>> l; NSMutableDictionary *d = [NSMutableDictionary new]; for (id x in A(j[@"f"])) { const std::string id = U(x); Snd s; std::string f; if (lib.find(id, s)) f = s.file; else if (auto i = ever.find(id); i != ever.end()) f = i->second; if (f.empty() || l.size() > 4000) continue; d[N(id)] = @0; for (auto &q : smith::SPEECHES) if (f == std::string("Chimera/Voices/") + q.name + ".wav") { SayM v = sayOf(@{@"text": @(q.words), @"who": @(q.who)}, P.bpm, 5); d[N(id)] = sayJson(v); f.clear(); break; } if (!f.empty()) l.push_back({id, lib.path(f)}); }
    dispatch_async(dispatch_get_global_queue(QOS_CLASS_USER_INITIATED, 0), ^{ @autoreleasepool { for (auto &[id, p] : l) if (NSDictionary *k = cardIn(p)) { NSMutableDictionary *m = sayJson(sayOf(k, 174, 5)); m[@"sec"] = @(clampv(D(k[@"sec"]), 0., 600.)); m[@"till"] = @(clampv(D([A(k[@"end"]) lastObject]), 0., 600.)); d[N(id)] = m; } dispatch_async(dispatch_get_main_queue(), ^{ if (*ok) reply(@"cards", @{@"list": d}); }); } }); return true; }
  const bool aloud = w == "hear", dry = w == "try"; if (!aloud && !dry && w != "make") return true; if (aloud || dry) { voiceTurn->fetch_add(1); if (aloud && U(j[@"text"]).empty()) { hearing = Hearing(); hear(); tell(@{@"t": @"hearing", @"id": @""}); if (I(j[@"bye"])) voices.clear(); return true; } }
  const SayM q = sayOf(j, P.bpm, P.sec.empty() ? 5 : P.sec[(size_t)cur()].root); const int turn = voiceTurn->load(), dim = I(j[@"dim"]), pic = clampv(I(j[@"pic"]), 0, 1200); const double rate = e->sr; const std::string dir = U(j[@"dir"]).empty() ? PLACE_ : safe(U(j[@"dir"])), as = U(j[@"n"]);
  auto done = [this, reply, aloud, dry, dim, pic, dir, as](std::shared_ptr<const SaidM> v) {
    NSMutableDictionary *d = sayJson(v->w); [d addEntriesFromDictionary:@{@"sec": @(v->sec), @"lufs": @(std::round(v->lufs * 10) / 10), @"at": times(v->at), @"end": times(v->end), @"words": wordsJson(v->said), @"left": N(v->said.left), @"late": N(v->late), @"id": @"", @"why": @""}]; NSString *what = aloud ? @"heard" : dry ? @"tried" : @"made"; if (pic && v->play) d[@"pic"] = picOf(*v->play, pic); if (!v->play) { d[@"why"] = @"There is no word in it that anybody could say"; reply(what, d); return; }
    if (std::none_of(voices.begin(), voices.end(), [&](const auto &x) { return x == v; })) { voices.push_back(v); if (voices.size() > 3) voices.erase(voices.begin()); }
    if (dry) { reply(what, d); return; }
    if (aloud) {          // it goes round in whole bars with a pause behind it, so it comes back where it was in the bar
      const double beats = v->sec * P.bpm / 60, round = std::max(4., std::ceil((beats + .5) / 4) * 4); auto *n = new ClipSet; Clip k; k.id = 1; k.s = v->play.get(); k.gain = db2lin(clampv(-15.f - (float)v->lufs, -16.f, 12.f)); k.sync = v->w.beat > 0 ? SY_PITCH : SY_OFF; k.spb = v->play->sr * 60 / (v->w.beat > 0 ? v->w.bpm : P.bpm); k.loop = round; k.end = 1e7; n->c.push_back(k); n->hold.push_back(v->play); hearing = Hearing(); Cmd m = cmd(C_HEAR, 0, dim, 0, 0, v->w.beat >= 4 ? Q_BAR : Q_BEAT); m.p = n; send(m); tell(@{@"t": @"hearing", @"id": @""}); d[@"round"] = @(round * 60 / P.bpm); reply(what, d); return; }
    const std::string f = lib.adopt(safeFile((as.empty() ? voiceName(v->w) : as) + ".wav"), dir, v->wav); if (f.empty()) { d[@"why"] = @"There is no room for it on the disk"; reply(what, d); return; } const std::string id = Library::idOf(f), last = f.substr(f.rfind('/') + 1); ever[id] = f; lib.get(f); d[@"id"] = N(id); d[@"file"] = N(f); d[@"n"] = N(last.substr(0, last.size() - 4)); reply(what, d); };
  for (auto &v : voices) if (v->w.key == q.key && v->play->sr == rate) { done(v); return true; } auto turns = voiceTurn;
  dispatch_async(voiceQ, ^{ @autoreleasepool { const bool light = aloud || dry; if (light && turns->load() != turn) return; const auto v = saidOf(q, rate); dispatch_async(dispatch_get_main_queue(), ^{ if (*ok && (!light || turns->load() == turn)) done(v); }); } }); return true;
}
// "Ghost, Come closer the night": who says it, and as many of the first words as fit
std::string Control::voiceName(const SayM &w) { std::string t; bool in = false; for (const char ch : w.text) { if (ch == '[') in = true; else if (ch == ']') in = false; else if (!in) t += ch == '\n' || ch == '\t' || ch == '/' || ch == ':' ? ' ' : ch; } std::string s; for (const char ch : t) if (ch != ' ' || (!s.empty() && s.back() != ' ')) s += ch; if (s.size() > 34) { s = cut(s, 34); if (const size_t k = s.rfind(' '); k != std::string::npos && k > 12) s.resize(k); } while (!s.empty() && std::strchr(" ,.;:-!?", s.back())) s.pop_back(); if (!s.empty()) s[0] = (char)std::toupper((unsigned char)s[0]); return std::string(say::creature(w.who).name) + (s.empty() ? "" : ", " + s); }
}  // namespace ch
