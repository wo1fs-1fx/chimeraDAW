// Tracks that rest: frozen, or switched off. (included at the end of engine.h)
// A track goes to sleep in three steps. First it fades out, in 12 ms; if it is frozen, its frozen sound comes in meanwhile, which is the same sound, so nobody hears it change. Then it lets go of its notes and runs on unheard until it is quiet, for eight seconds at most, because what
// is left in an echo now would come out when it wakes. Then it sleeps: neither its instrument nor its devices nor its plug-ins are asked for anything. Its knobs still go where the song says, and where its pattern is is still counted, so it wakes in the right place.
#pragma once

namespace ch {
struct Lines { Line a[MAXCH * 2 + 64]; int n = 0; void add(const Line &l) { if (n < (int)(sizeof(a) / sizeof(a[0]))) a[n++] = l; } };
inline float toward(float from, float to, float k, int i) { const float x = k * (float)(i + 1); return to > from ? std::min(to, from + x) : std::max(to, from - x); }

// It is to be heard again, `warm` frames from now: until then it plays along unheard, because what is late on it needs that long to say anything
inline void Engine::wake(Head &h, int warm) {
  if (h.hushed || h.asleep) { for (int i = 0; i < h.rack.n; i++) { Rack::hush(*h.rack.d[i]); for (Device *d = h.rack.d[i]; d; d = d->heir) d->leap = true; } h.leap = h.chase = true; if (h.type == T_TRACK) { Track &q = (Track &)h; for (auto &x : q.clips.v) x.on = false; q.wEnd = -1e30; q.wg = 1; } if (h.pend == NONE) schedule(h, h.cur, beat, h.origin, h.handSet); }
  h.asleep = h.hushed = false; h.warm = warm; h.lull = 0;
}
// Something on it is changed while it sleeps: it gets up for a moment, unheard, so that what goes can go
inline void Engine::nudge(Head &h) { if (h.asleep) { h.asleep = false; h.lull = 0; h.doze = (int)(.5 * sr); } }
// Before every buffer: what has melted goes back to whoever made it
inline void Engine::thawed() { for (Head *h : head) if (h && h->melt && h->melt->g <= 0 && out.push({Trash::THING, h->melt})) h->melt = nullptr; }

// Its bare sound, instead of Head::run. What the others hear of it goes to L and R for now, and its own is kept in oL and oR (sing changes them back)
inline void Engine::rest(Head &q) {
  const int n = t.frames; q.own0 = q.own; if (q.type == T_GROUP) return; const float want = q.wants(), k = 1.f / (.012f * (float)sr);
  if (!q.asleep) {
    if (want > 0 || q.own > 0 || q.warm > 0) q.run(t);
    else {                                   // nobody hears it any more: it lets go of everything, and whatever still rings dies away
      const int was = q.nev; const Ev first = q.ev[0]; q.nev = 0; if (!q.hushed) { Ev off{}; off.lane = LANE_OFF; off.flags = 1; off.beat = t.b[0]; q.ev[0] = off; q.nev = 1; q.hushed = true; q.lull = 0; q.doze = (int)(8 * sr); }
      if (q.type == T_TRACK) { for (int c = 0; c < t.chunks; c++) q.settle(t, c); for (auto *x : {&q.L, &q.R, &q.A}) std::fill_n(x->begin(), n, 0.f); } else q.run(t); q.nev = was; q.ev[0] = first;
    }
  } else { for (int c = 0; c < t.chunks; c++) q.settle(t, c, P_OWN); for (auto *x : {&q.L, &q.R, &q.A}) std::fill_n(x->begin(), n, 0.f); }
  std::copy_n(q.L.begin(), n, q.oL.begin()); std::copy_n(q.R.begin(), n, q.oR.begin()); const bool key = keyOf[q.slot] != nullptr; if (q.own0 < 1 || want < 1) for (int i = 0; i < n; i++) { const float x = toward(q.own0, want, k, i); q.A[(size_t)i] *= x; q.L[(size_t)i] *= x; q.R[(size_t)i] *= x; }
  Lines way; const Line *line = t.line; int lines = t.lines; if (Track *z = q.type == T_TRACK && (q.hushed || q.asleep) ? (Track *)&q : nullptr) { if (z->loan.on || z->dueAt < 1e29) { for (int i = 0; i < t.lines; i++) { const Line &a = t.line[i]; if (a.p < 1e9 && a.bpf > 0) z->lent(a, t, [&](const Line &l) { way.add(l); }); else way.add(a); } line = way.a; lines = way.n; } z->told(t.b[t.chunks]); }          // a hand is on a part of the song: a frozen track goes along with it
  for (Ice *x : {q.ice, q.melt}) if (x) { const float to = q.icy(x); x->g0 = x->g; if (x->g <= 0 && to <= 0) { x->away(); continue; } x->run(line, lines, n); if (key) x->waitKey(n, q.slow(), clock()); for (int i = 0; i < n; i++) { const float g = toward(x->g0, to, k, i); q.A[(size_t)i] += x->A[(size_t)i] * g; if (key) { q.L[(size_t)i] += x->kL[(size_t)i] * g; q.R[(size_t)i] += x->kR[(size_t)i] * g; } } }
  if (q.ice && !q.dark && (q.hushed || q.asleep)) { if (q.type == T_TRACK) for (int i = 0; i < q.ice->ng; i++) ((Track &)q).beat(q.ice->got[i].b, q.ice->got[i].v, q.ice->got[i].at); else for (int i = 0; i < q.nev; i++) if (q.ev[i].lane < LANE_KEYUP) q.light(q.ev[i]); }          // its pads and keys light up as if it played
}
// And what is on it, instead of worn(). late: how late its bare sound is by now
inline void Engine::restOn(Head &q, int late) {
  const int n = t.frames; const float want = q.wants(), k = 1.f / (.012f * (float)sr); if (q.type == T_GROUP && want <= 0 && q.own <= 0 && !q.hushed) { q.hushed = true; q.lull = 0; q.doze = (int)(8 * sr); }
  float pk = 0; if (!q.asleep) { worn(q); for (int i = 0; i < n; i++) pk = std::max(pk, std::max(std::fabs(q.L[(size_t)i]), std::fabs(q.R[(size_t)i]))); } else { std::fill_n(q.L.begin(), n, 0.f); std::fill_n(q.R.begin(), n, 0.f); }
  if (q.own0 < 1 || want < 1) for (int i = 0; i < n; i++) { const float x = toward(q.own0, want, k, i); q.L[(size_t)i] *= x; q.R[(size_t)i] *= x; } q.own = toward(q.own0, want, k, n - 1);
  const int by = late + q.rack.lag() + q.slows(); for (Ice *x : {q.ice, q.melt}) if (x) { const float to = q.icy(x); if (x->g0 <= 0 && to <= 0) continue; x->waitAll(n, by, clock()); for (int i = 0; i < n; i++) { const float g = toward(x->g0, to, k, i); q.L[(size_t)i] += x->L[(size_t)i] * g; q.R[(size_t)i] += x->R[(size_t)i] * g; } x->g = toward(x->g0, to, k, n - 1); }
  if (q.hushed && !q.asleep) { q.lull = pk < 1e-5f ? q.lull + n : 0; q.doze -= n; if (q.lull > .25 * sr || q.doze <= 0) q.asleep = true; } if (q.warm > 0) q.warm = std::max(0, q.warm - n); if (q.own >= 1 && !q.ice && !q.melt && !q.dark) q.cold = false;          // it is a track like any other again
}
}  // namespace ch
