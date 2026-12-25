// Control, continued: the takes of a region (comp.h). How they are written down, how a recording joins what was sung in the same place before, one take listened to by itself, and all that is heard of them made into one file.
#import "control.h"
#import "regions.h"
#import "util.h"
#include <sys/stat.h>
#include <unistd.h>

namespace ch {
// ================================================================ as JSON. In the file they name their audio; the windows use its short id
NSDictionary *Control::takesJson(const TakesM &q, bool file) {
  NSMutableArray *a = [NSMutableArray new], *c = [NSMutableArray new]; for (auto &t : q.all) { NSMutableDictionary *d = [@{@"id": @(t.id), @"f": N(Library::idOf(t.file)), @"n": N(t.name), @"at": @(t.at), @"len": @(t.len), @"off": @(t.off), @"k": @(t.k), @"g": @(t.gain)} mutableCopy]; if (file) d[@"file"] = N(t.file); [a addObject:d]; } for (auto &x : q.comp) [c addObject:@[@(x.at), @(x.take)]]; return @{@"sec": @(q.sec), @"all": a, @"comp": c};
}
std::shared_ptr<const TakesM> Control::readTakes(NSDictionary *j, const std::map<std::string, std::string> &known) {
  if (!j.count) return nullptr; auto q = std::make_shared<TakesM>(); q->sec = clampv(D(j[@"sec"]), 0., 36000.);
  for (id x in A(j[@"all"])) { NSDictionary *d = O(x); TakeM t; t.id = I(d[@"id"]); t.file = soundOf(d, known); if (t.file.empty() || t.id <= 0 || q->by(t.id) || q->all.size() >= TakesM::MOST) continue; t.name = cut(U(d[@"n"]), 60); t.at = clampv(D(d[@"at"]), 0., q->sec); t.len = clampv(D(d[@"len"]), 0., q->sec - t.at); t.off = clampv(D(d[@"off"]), -3600., 36000.); t.k = clampv(D(d[@"k"], 1), .05, 20.); t.gain = (float)clampv(D(d[@"g"]), -60., 24.); if (t.len > 1e-4) q->all.push_back(t); }
  if (q->all.empty()) return nullptr; for (id x in A(j[@"comp"])) { NSArray *a = A(x); const int t = I(a.count > 1 ? a[1] : nil); const double at = clampv(D(a.count ? a[0] : nil), 0., q->sec); if (!q->by(t) || q->comp.size() >= 4000 || (!q->comp.empty() && (at < q->comp.back().at || t == q->comp.back().take))) continue; q->comp.push_back({q->comp.empty() ? 0 : at, t}); }
  if (q->comp.empty()) q->comp.push_back({0, q->all.back().id}); return q;
}

// ================================================================ one of them alone, and all that is heard of them in one file
bool Control::compDo(NSDictionary *j, const std::string &c, int h, HeadM *m) {
  if (c != "comp") return false; const std::string w = U(j[@"do"]); const int id = I(j[@"id"]); if (w == "hear") { hearAlone(id, I(j[@"take"])); return true; } if (w == "look") { chosenClip = id; tell(@{@"t": @"chosen", @"id": @(id)}); return true; }
  if (w == "back") {          // Escape in the middle of a swipe: the takes are what they were before it, and there is no step to undo. If something else has been done since, that stays, and the window is told how things are
    if (!m || past.empty() || past.back().doc != P.doc || lastGesture != U(j[@"why"]) || !past.back().heads.count(h)) { tellAll(); return true; } m->clips = past.back().heads[h].clips; past.pop_back(); lastGesture.clear(); undoDue = true; sendClips(h); tell(@{@"t": @"clips", @"h": @(h), @"list": clipsJson(*m, false)}); mark(); return true; }
  if (w != "flat" || !m || m->type != T_TRACK) return true; auto i = std::find_if(m->clips.begin(), m->clips.end(), [&](const ClipM &x) { return x.id == id; }); if (i == m->clips.end() || !i->tk) return true; hearAlone(0, 0);
  if (ears.free(lib.root) < 200e6) { toast("There is hardly any room left on the disk, so they stay as they are", true); return true; } if (!flats.insert({P.doc, id}).second) return true;          /* it is being made already */
  auto t = i->tk; const double bpm = i->bpm;
  auto have = std::make_shared<std::map<std::string, std::shared_ptr<Sample>>>(); for (auto &x : t->comp) if (const TakeM *q = t->by(x.take)) (*have)[q->file] = lib.get(q->file); const double sr = e->sr; const int doc = P.doc; auto live = alive; const std::string root = lib.root, dir = "Recordings/" + safe(P.title), name = safe(m->name) + " Comp", what = P.title + ", " + m->name + ", from " + std::to_string(t->all.size()) + " takes"; const double place = std::max(0., clipStart(P, *i)) * 60 / P.bpm - i->off; [NSFileManager.defaultManager createDirectoryAtPath:N(root + "/" + dir) withIntermediateDirectories:YES attributes:nil error:nil];
  static const dispatch_queue_t row = dispatch_queue_create("chimera.flat", dispatch_queue_attr_make_with_qos_class(DISPATCH_QUEUE_SERIAL, QOS_CLASS_USER_INITIATED, 0)); const std::string why = U(j[@"why"]);          // one after the other: two of the same track would ask for the same name at the same moment. why: several at once are one step of Undo
  dispatch_async(row, ^{ @autoreleasepool {
    std::string bad, file; bool two = false; for (auto &[f, s] : *have) { if (!s) s = Library::decode(root + "/" + f, sr); if (!s) bad = "The file of one of the takes can't be read, so they stay as they are"; else two |= s->l != s->r; } std::vector<float> l, r; float top = 0;
    if (bad.empty()) { takesFlat(t, bpm, [&](const std::string &f) { auto i = have->find(f); return i == have->end() ? nullptr : i->second; }, sr, l, r); for (auto *b : {&l, &r}) for (float q : *b) top = std::max(top, std::fabs(q)); }
    float down = 0; if (top > .9999f) { const float g = .9999f / top; down = -20 * std::log10(g); for (auto *b : {&l, &r}) for (float &q : *b) q *= g; }          /* a take that was turned up is more than a file holds. The region makes up for it */ struct stat st; if (bad.empty()) { file = dir + "/" + name + ".wav"; for (int k = 2; !stat((root + "/" + file).c_str(), &st); k++) file = dir + "/" + name + " " + std::to_string(k) + ".wav"; if (!Ears::write(root + "/" + file, l.data(), two ? r.data() : nullptr, (int64_t)l.size(), sr, place, what, bad)) bad = "The disk is full, so they stay as they are"; }
    dispatch_async(dispatch_get_main_queue(), ^{ if (!*live) return; flats.erase({doc, id}); auto h2 = P.heads.find(h); ClipM *c = nullptr; if (P.doc == doc && h2 != P.heads.end()) for (auto &x : h2->second.clips) if (x.id == id && x.tk && *x.tk == *t) c = &x; if (!bad.empty() || !c) { if (bad.empty()) { unlink((root + "/" + file).c_str()); /* it has just been made, and nobody knows of it yet */ if (P.doc == doc) toast("They were changed in the meantime, so they stay as they are", true); } else toast(bad, true); tell(@{@"t": @"flat", @"h": @(h), @"id": @(id), @"f": @""}); return; }
      { std::lock_guard<std::mutex> g(sungM); sungAt[file] = c->bpm; } lib.scan(); snap(why); c->file = file; c->tk = nullptr; c->gain = (float)std::min(24., (double)c->gain + down); sendClips(h); tell(@{@"t": @"clips", @"h": @(h), @"list": clipsJson(h2->second, false)}); mark(); tell(@{@"t": @"flat", @"h": @(h), @"id": @(id), @"f": N(Library::idOf(file)), @"n": @(t->all.size())}); });
  } }); return true;
}
// It is a way of listening: no step of Undo, and it ends as soon as the region is gone, or its take, or another song is open
void Control::hearAlone(int clip, int take) {
  int on = -1, was = -1; for (auto &[s, m] : P.heads) if (m.type == T_TRACK) for (auto &c : m.clips) { if (P.alone.clip && c.id == P.alone.clip) was = s; if (clip && take && c.id == clip && c.tk && c.tk->by(take)) on = s; } const Alone n = on < 0 ? Alone() : Alone{clip, take}; if (n.clip == P.alone.clip && n.take == P.alone.take) return; P.alone = n; if (was >= 0) sendClips(was); if (on >= 0 && on != was) sendClips(on); tell(@{@"t": @"alone", @"id": @(n.clip), @"take": @(n.take)});
}
// The cuts of a region that goes at a speed of its own lie where they are in time (takesFor, host/model.h): when the song goes at another tempo, that is somewhere else in it. As soon as the tempo rests, such regions are laid anew
void Control::compTick() { if (P.bpm != cutBpm) { cutBpm = P.bpm; cutAt = nowS(); } else if (cutAt > 0 && nowS() - cutAt > .1) { cutAt = 0; for (auto &[s, m] : P.heads) if (std::any_of(m.clips.begin(), m.clips.end(), [](const ClipM &c) { return c.tk && c.sync == SY_OFF; })) sendClips(s); }
  if (P.alone.clip) { for (auto &[s, m] : P.heads) for (auto &c : m.clips) if (c.id == P.alone.clip && c.tk && c.tk->by(P.alone.take)) return; hearAlone(0, 0); } }
}  // namespace ch
