// Finishing a song (finish.h): the chains for the Stereo Out, and the report. For the report the song is played once through by an engine of its own, as fast as this Mac can and for nobody to hear, the way a
// bounce is, only that nothing is written. What you hear doesn't change while it listens.
#import "control.h"
#import "bounce.h"
#import "finish.h"
#import "util.h"

namespace ch {
static NSNumber *tenth(double v) { return @(std::isfinite(v) ? std::round(v * 10) / 10 : 0); }
static NSArray *tenths(const float *v) { NSMutableArray *a = [NSMutableArray new]; for (int i = 0; i < Balance::THIRDS; i++) [a addObject:tenth(v[i])]; return a; }

// ================================================================ the chains
// k: which of the six, -1 none of them. a: how much of it. The devices of a chain stay where they are on the Out, and whatever else is there is left alone. What was turned on one of them by hand stays turned when there is more or less of it
void Control::finishTo(int k, float a, bool step) {
  HeadM &m = P.heads[H_OUT]; const HeadM was = m; int at = -1, had = -1; float a0 = 0; for (size_t i = 0; i < m.rack.size(); i++) if (float x = 0; finishIn(m.rack[i], &x) >= 0 && at < 0) { at = (int)i; had = finishIn(m.rack[i]); a0 = x; } const auto now = finishOf(k, a), old = finishOf(had, a0); std::vector<size_t> mine; for (size_t i = 0; i < m.rack.size(); i++) if (finishIn(m.rack[i]) >= 0) mine.push_back(i);
  if (k < 0 && mine.empty()) return; const bool same = k >= 0 && had == k && mine.size() == now.size() && std::equal(mine.begin(), mine.end(), now.begin(), [&](size_t i, const DevM &d) { return m.rack[i].type == d.type; });
  if (same) {                                // more or less of the same: its knobs glide there
    if (step) snap("finish"); for (size_t q = 0; q < now.size(); q++) { DevM &d = m.rack[mine[q]]; const DevInfo *info = devInfo(d.type); for (size_t p = 0; p < d.par.size() && info; p++) { const Spec &s = info->spec[p]; const float x = old[q].par[p], y = now[q].par[p]; if (x == y) continue; float v = s.log && x > 0 ? d.par[p] * y / x : d.par[p] + y - x; if (std::fabs(v - y) < (s.hi - s.lo) * 1e-4f) v = y; d.par[p] = clampv(v, s.lo, s.hi); send(cmd(C_DPAR, H_OUT, d.id, (int)p, d.par[p])); }
      if (old[q].on != now[q].on && d.on != now[q].on) { d.on = now[q].on; send(cmd(C_DEV, H_OUT, DD_ON, d.id, d.on)); } d.preset = now[q].preset; }
    mark(); tellRack(H_OUT); return;
  }
  if (m.rack.size() - mine.size() + now.size() > MAXDEV) { toast("Eight devices on " + m.name + " is the limit. Take one off first", true); tellRack(H_OUT); return; } if (step) snap(""); std::erase_if(m.rack, [](const DevM &d) { return finishIn(d) >= 0; }); if (at < 0) at = (int)m.rack.size(); at = std::min(at, (int)m.rack.size()); for (DevM d : now) { d.id = newTag(); m.rack.insert(m.rack.begin() + at++, d); } outTo(was);
}
// The Out as it is now goes to the engine and to the page, and what turned the knobs of a device that is gone goes with it
void Control::outTo(const HeadM &was) {
  HeadM &m = P.heads[H_OUT]; auto gone = [&](int id) { return id && std::none_of(m.rack.begin(), m.rack.end(), [&](const DevM &x) { return x.id == id; }); }; const size_t r = std::erase_if(m.rides, [&](const RideM &x) { return gone(x.dev); }), c = std::erase_if(m.cables, [&](const CableM &x) { return gone(x.dev); }); if (r) rides(H_OUT); if (c) cables(H_OUT);
  for (size_t p = 0; p < m.par.size() && p < was.par.size(); p++) if (m.par[p] != was.par[p]) { par(H_OUT, (int)p, m.par[p]); tell(@{@"t": @"p", @"h": @(H_OUT), @"p": @(p), @"v": @(m.par[p])}); } if (!(m.rack == was.rack)) { rackTo(H_OUT, was, m); tellRack(H_OUT); } if (r || c) tellHead(H_OUT); mark(); tellUndo();
}

// ================================================================ listening to the whole song
struct Survey { Balance b; Loud l; std::vector<std::pair<int, bool>> who; Survey(double sr) : b(sr), l(sr) {} };          // who: every track that isn't a group, and whether it belongs to the voice. Nobody, if there is no voice in the song
void Control::surveyGo() {
  if (survey.job) return; survey.again = 0; if (P.sec.empty()) { toast("There is nothing to listen to yet"); return; } capture(); auto q = std::make_shared<Bounce>(); q->p = P; Project &p = q->p; p.cyc = false; p.partSolo = 0; for (auto &[s, m] : p.heads) m.solo = false;          /* it is about the whole mix, whatever is on solo just now */ restPlain(p, "song", false); auto w = std::make_shared<Survey>(e->sr); const auto part = partsOf(); if (std::count(part.begin(), part.end(), (int8_t)GP_VOICE)) for (int s = 0; s < USERHEADS; s++) if (part[(size_t)s] >= 0) w->who.push_back({s, part[(size_t)s] == GP_VOICE});
  const uint64_t print = discPrint(P); survey.doc = P.doc; q->e = shadow(p, {}, *q);
  q->job = [w](Bounce &z) {
    const Flush f; Engine &E = *z.e; constexpr int N = 512; std::vector<float> L(N), R(N), V(N), X(N); auto step = [&] { E.process(L.data(), R.data(), N, false); Trash t; while (E.out.pop(t)) z.junk.push_back(t); }; E.hushG = E.outV = 1; for (int i = 0; i < z.settle && !z.stop; i++) step(); { Cmd k; k.type = C_RUN; k.b = 1; E.send(k); }
    const long all = z.framesOn(0, z.p.total()); for (long at = 0; at < all && !z.stop; at += N) {
      step(); std::fill(V.begin(), V.end(), 0.f); std::fill(X.begin(), X.end(), 0.f); for (auto &[s, v] : w->who) if (const Head *h = E.head[s]) { const Head *g = E.into(*h); const float k = g && g->mute ? 0.f : .5f * (g ? db2lin(g->val[P_LEVEL]) : 1.f); auto &o = v ? V : X; for (int i = 0; i < N; i++) o[(size_t)i] += k * (h->L[(size_t)i] + h->R[(size_t)i]); }
      const bool two = !w->who.empty(); w->b.add(L.data(), R.data(), N, two ? V.data() : nullptr, two ? X.data() : nullptr); w->l.add(L.data(), R.data(), N); z.done = (float)at / (float)std::max(1L, all); }
    z.ok = !z.stop;
  };
  q->then = [this, w, print](Bounce &z) {
    if (!z.ok || P.doc != z.p.doc) { surveyTell(); return; } Weighed h; h.s = w->b.sum(); h.lufs = w->l.lufs(); h.top = w->l.top(); h.range = w->l.range(); h.sec = w->l.seconds(); if (!h.s.any) { toast("There is nothing to be heard in this song yet, so there is nothing to say about it"); surveyTell(); return; }
    if (survey.have) survey.was = std::make_shared<Weighed>(survey.is); survey.is = h; survey.have = true; survey.done = 0; survey.old = false; survey.print = print; survey.seen = ~0ull; surveyTell();
  };
  survey.job = q; survey.told = nowS(); surveyTell(); auto ok = alive;
  dispatch_async(dispatch_get_global_queue(QOS_CLASS_USER_INITIATED, 0), ^{ pthread_setname_np("chimera.survey"); q->work(); q->over = true; dispatch_async(dispatch_get_main_queue(), ^{ if (!*ok) return; auto z = survey.job; survey.job = nullptr; if (!z) return; z->then(*z); z->e.reset(); Bounce::sweep(z->junk); }); });
}
// Where a knob of the Out stands, and where the equalizer of the report cuts
static float outAt(const Project &p, int k) { const auto i = p.heads.find(H_OUT); return i != p.heads.end() && k < (int)i->second.par.size() ? i->second.par[(size_t)k] : 0; }
static DevM *knife(HeadM &m) { for (auto &d : m.rack) if (d.type == DV_SCALPEL && d.preset == REPORT) return &d; return nullptr; }
std::vector<Finding> Control::surveyLines() {
  Weighed r; const RefM *q = hark.at >= 0 ? &hark.list[(size_t)hark.at] : nullptr; if (q && (q->lufs < -90 || q->mid.size() != Balance::THIRDS)) q = nullptr; if (q) { r.lufs = q->lufs; r.top = q->top; r.s.any = true; r.s.deep = q->deep; r.s.wide = q->wide; r.s.harsh = q->harsh; } DevM *d = knife(P.heads[H_OUT]); return report(survey.is, q ? &r : nullptr, d && d->on ? d->par[SC_LC] : 20, outAt(P, M_MONO), outAt(P, M_CEIL), d && d->on ? -d->par[SC_BG] : 0);
}
NSDictionary *Control::surveyJson(bool say) {
  NSMutableDictionary *d = [@{@"p": @(survey.job ? survey.job->done.load() : -1), @"have": @(survey.have)} mutableCopy]; if (say) d[@"t"] = @"survey"; if (!survey.have) return d; const Weighed &h = survey.is; d[@"old"] = @(survey.old); d[@"lufs"] = tenth(h.lufs); d[@"top"] = tenth(h.top); d[@"range"] = tenth(h.range); d[@"sec"] = tenth(h.sec); d[@"mid"] = tenths(h.s.mid); d[@"side"] = tenths(h.s.side);
  NSMutableArray *a = [NSMutableArray new]; for (auto &l : survey.lines) [a addObject:@{@"w": @(l.what), @"s": @(l.state), @"is": tenth(l.is), @"most": tenth(l.most), @"fix": tenth(l.fix), @"done": @((survey.done >> l.what & 1) != 0)}]; d[@"lines"] = a; d[@"mended"] = @(mended()); if (survey.was) d[@"was"] = @{@"lufs": tenth(survey.was->lufs), @"top": tenth(survey.was->top)};
  if (hark.at >= 0) if (const RefM &r = hark.list[(size_t)hark.at]; r.mid.size() == Balance::THIRDS) d[@"ref"] = @{@"n": N(r.name), @"lufs": tenth(r.lufs), @"mid": tenths(r.mid.data()), @"side": tenths(r.side.data())}; return d;
}
void Control::surveyTell() { if (survey.have) survey.lines = surveyLines(); survey.told = nowS(); survey.mended = mended(); tell(surveyJson(true)); }
void Control::finishTick() {
  if (survey.doc != P.doc && (survey.have || survey.job)) { if (survey.job) survey.job->stop = true; survey.have = survey.old = false; survey.was = nullptr; survey.again = 0; survey.mends.clear(); survey.doc = P.doc; surveyTell(); }          // that was another song
  if (survey.job && nowS() - survey.told > .1) { survey.told = nowS(); tell(@{@"t": @"survey", @"p": @(survey.job->done.load())}); }
  { const RefM *q = hark.at >= 0 ? &hark.list[(size_t)hark.at] : nullptr; if (const std::pair<std::string, double> with = {q ? q->path : "", q ? q->lufs : 0}; with != survey.with) { survey.with = with; if (survey.have) surveyTell(); } }          // held against another song it reads differently
  if (survey.have && !survey.job && changes() != survey.seen && nowS() - survey.lookAt > 1) { survey.seen = changes(); survey.lookAt = nowS(); if (const bool old = discPrint(P) != survey.print; old != survey.old || (!old && survey.done)) { survey.old = old; if (!old) survey.done = 0; surveyTell(); } }          // the volume you listen at doesn't count, and after an Undo it may be right again, with nothing done about it
  if (survey.have && survey.mended != mended()) surveyTell();
  if (survey.again && nowS() > survey.again && !survey.job) surveyGo();
}

// ================================================================ what the page asks for
// c: finish. k: which chain (-1 none), a: how much of it, 0 to 1
// c: survey. Listens to the song from beginning to end. stop: no more
// c: mend. what: which line of the report (Flaw), v: what to set, if it isn't what the line itself says. One step of Undo each, and afterwards it listens again by itself, unless the song has plug-ins, which would all have to be opened once more. undo: takes the last of them back, if nothing else was done since
void Control::surveySoon() { if (survey.job) survey.job->stop = true; bool open = false; for (auto &[s, q] : P.heads) open |= q.type == T_PLUGIN || q.insert.sub; survey.again = open ? 0 : nowS() + 1.2; }
void Control::mendBack() {
  if (mended()) { auto &v = survey.mends; v.pop_back(); undo(false); if (!v.empty()) v.back() = steps; survey.old = discPrint(P) != survey.print; if (survey.old || survey.job) surveySoon(); else { survey.done = 0; survey.again = 0; } } surveyTell();          // what the report was about is there again: it is right as it stands
}
bool Control::finishDo(NSDictionary *j, const std::string &c) {
  if (c == "finish") { float a = .5f; int k = -1; for (auto &d : P.heads[H_OUT].rack) if (const int q = finishIn(d, &a); q >= 0) { k = q; break; } finishTo(clampv(I(j[@"k"], k), -1, (int)finishes().size() - 1), (float)clampv(D(j[@"a"], a), 0., 1.), true); return true; }
  if (c == "survey") { if (I(j[@"stop"])) { survey.again = 0; if (survey.job) survey.job->stop = true; } else surveyGo(); return true; }
  if (c != "mend") return false; if (I(j[@"undo"])) { mendBack(); return true; } const int what = I(j[@"what"], -1); double v = 0; for (auto &l : survey.lines) if (l.what == what) v = l.fix; v = D(j[@"v"], v); if (what < 0 || what >= NWORD || !v) return true; HeadM &m = P.heads[H_OUT]; const HeadM was = m; const uint64_t had = steps; lastGesture.clear();
  if (what == WD_DEEP || what == WD_HARSH) {
    if (!knife(m) && m.rack.size() >= MAXDEV) { toast("Eight devices on " + m.name + " is the limit. Take one off first", true); return true; } snap(""); if (!knife(m)) { DevM d = freshDev(DV_SCALPEL); d.id = newTag(); d.preset = REPORT; m.rack.insert(m.rack.begin(), d); } DevM &d = *knife(m); if (!d.on) { d.par = freshDev(DV_SCALPEL).par; d.on = true; }          // one that was switched off begins anew, or everything it did would be back
    if (what == WD_DEEP) d.par[SC_LC] = clampv((float)v, 20.f, 60.f); else { d.par[SC_BF] = 3200; d.par[SC_BQ] = .9f; d.par[SC_BG] = clampv(d.par[SC_BG] + (float)v, -(float)DULLEST, 0.f); } outTo(was);
  }
  else if (what == WD_WIDE || what == WD_PEAK) { snap(""); const int k = what == WD_WIDE ? M_MONO : M_CEIL; const Spec &s = typeInfo(T_OUT)->spec[k]; m.par[(size_t)k] = clampv((float)v, s.lo, s.hi); outTo(was); }
  else if (what == WD_VOICE) { snap(""); const float to = P.part[GP_VOICE] + (float)v; P.part[GP_VOICE] = std::min(6.f, to); if (to > 6) P.part[GP_MUSIC] = std::max(-24.f, P.part[GP_MUSIC] - (to - 6)); mark(); partsLook(); tell(partsJson(true)); tellUndo(); }          // its fader ends at +6: from there on the music makes room for it
  else if (v > 0) { float a = 0; int k = -1; for (auto &d : m.rack) if (const int q = finishIn(d, &a); q >= 0) { k = q; break; } float more = (float)v; if (k == 1 || (k < 0 && m.rack.size() + finishOf(1, 1).size() <= MAXDEV)) { if (k < 0) a = 0; const float to = clampv(a + more / 3, .05f, 1.f); more -= (to - a) * 3; if (to > a) finishTo(1, to, true); } if (more > .05f) { if (steps == had) snap(""); const float p = std::min(18.f, m.par[M_PUSH] + more * 1.5f); m.par[M_PUSH] = p; par(H_OUT, M_PUSH, p); tell(@{@"t": @"p", @"h": @(H_OUT), @"p": @(M_PUSH), @"v": @(p)}); mark(); tellUndo(); } }          // louder: the chain that is there for it, three LU with all of it. What is still missing then, or where another chain is on or there is no room for one, goes harder into the limiter
  else { snap(""); const float d = std::min(-(float)v, 12.f), p = std::min(d, m.par[M_PUSH]); m.par[M_PUSH] -= p; m.par[P_LEVEL] = std::max(-24.f, m.par[P_LEVEL] - (d - p)); m.par[M_CEIL] = std::max(-12.f, m.par[M_CEIL] - d); outTo(was); }          // quieter by that much, to two tenths of a dB: the limiter has as much to do as before, and only the tape in front of it (Warmth) rounds off a little less
  if (steps == had) return true; if (P == past.back()) { past.pop_back(); tellUndo(); toast("That is as far as it can be turned"); return true; } auto &v0 = survey.mends; if (!v0.empty() && v0.back() != had) v0.clear(); v0.push_back(steps); survey.done |= 1u << what; surveySoon(); surveyTell(); return true;
}
}  // namespace ch
