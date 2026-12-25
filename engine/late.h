// The desk of a song in which something is late (behind.h says why). The same steps as in Engine::process and in the same order; only that each of them is told the time its sound was made at, and that whatever would be there too early waits.
// It goes like this: the tracks sing now. Then every one of them waits for the latest one; one that plays into a group with something late on it waits less by that much, because its group is late after it. A and B come next, then Echo, Space and the way out,
// and whatever goes past one of them waits for it. All of these waits are whole chunks, so that a line, a cable or a kick meets its sound on the very frame: a song with a late plug-in on it is the same song, later.
#pragma once
// (included at the end of engine.h)

namespace ch {

// ---------------------------------------------------------------- one plug-in on a head
inline void Insert::run(float *L, float *R, int n, const Timeline &t, int64_t f, float sr) {
  const float to = in && on && !left && !apart ? 1.f : 0.f; if (to == 1 && mix == 1 && hold <= 0) { if (lag && dry.mask > 0) { dry.put(L, R, n, f); dry.stand(lag); } process(L, R, n, t); return; }          // the way it nearly always is
  float *a = wL.data(), *b = wR.data(); std::copy(L, L + n, a); std::copy(R, R + n, b); if (lag && dry.mask > 0) { dry.put(L, R, n, f); if (in) dry.take(L, R, n, lag, sr); }
  if (left && mix <= 0) { if (dry.mask > 0) { if (!lag) dry.put(L, R, n, f); dry.take(L, R, n, lag, sr); } return; }          // it has gone, and its place slides back to where there is nothing late any more
  if (!in) { process(a, b, n, t); hold -= n; return; }                                         // it isn't heard yet: it gets to know the sound
  if (apart && mix <= 0) { process(a, b, n, t); return; }
  if (to == 0 && mix <= 0) { hold = lag; if (rest <= 0) return; std::fill(a, a + n, 0.f); std::fill(b, b + n, 0.f); process(a, b, n, t); float p = 0; for (int i = 0; i < n; i++) p = std::max(p, std::max(std::fabs(a[i]), std::fabs(b[i]))); rest = p < 1e-5f && rest < 7.5f * sr ? 0 : rest - n; return; }          // switched off, what it still has in it dies away unheard, for at most eight seconds. Then it costs nothing
  process(a, b, n, t); if (to == 1 && hold > 0) { hold -= n; return; }                         // it has to hear as much as it is late by before what it gives back is this sound and not an old one
  const float k = 1.f / (.012f * sr); for (int i = 0; i < n; i++) { mix = to > mix ? std::min(to, mix + k) : std::max(to, mix - k); L[i] += (a[i] - L[i]) * mix; R[i] += (b[i] - R[i]) * mix; } if (to == 0) rest = (int)(8 * sr);
}

inline void Engine::plugs(Head &q, float *L, float *R) {
  int at = 0; const auto go = [&](Insert &x) { x.behind = at; x.run(L, R, t.frames, t, clock(), (float)sr); if (x.in) at += x.lag; }; for (int i = 0; i < MAXINS; i++) { for (Insert *x : q.gone) if (x && x->place == i) go(*x); if (q.ins[i]) go(*q.ins[i]); } for (float *x : {L, R}) for (int f = 0; f < t.frames; f++) if (!(std::fabs(x[f]) < 64.f)) x[f] = 0;
}

// ---------------------------------------------------------------- who waits for whom
inline int Engine::reckon(Late &p, bool all) const {
  const auto up = [](int n) { return (n + CHUNK - 1) / CHUNK * CHUNK; }; const auto of = [all](const Head &h) { return h.slows(all); };
  p = Late(); int most = 0; for (int i = 0; i < USERHEADS; i++) if (const Head *h = head[i]) { if (all || bareIn) p.bare = std::max(p.bare, up(h->slow())); if (const Head *g = into(*h)) p.grp[i] = up(of(*g)); most = std::max(most, of(*h) + p.grp[i]); }
  p.heads = p.bare + up(most); p.ab = up(std::max(of(*head[H_A]), of(*head[H_B]))); p.echo = up(of(*head[H_ECHO])); p.space = up(of(*head[H_SPACE])); p.out = up(of(*head[H_OUT])); return p.all = p.heads + p.ab + p.echo + p.space + p.out;
}
// The same, but never less than it has been since the music began: what has become late stays that late until the song stands still, or it would stumble forward whenever something late goes. If there is no room for that, it does
inline Engine::Late Engine::due(bool all) const {
  Late p; reckon(p, all); if (still || !bh) return p; Late q = p; const int own = std::max(p.heads - p.bare, plan.heads - plan.bare); q.bare = std::max(p.bare, plan.bare); q.heads = q.bare + own; q.ab = std::max(p.ab, plan.ab); q.echo = std::max(p.echo, plan.echo); q.space = std::max(p.space, plan.space); q.out = std::max(p.out, plan.out); q.all = q.heads + q.ab + q.echo + q.space + q.out; return q.all <= bh->most() ? q : p;
}
// Before every buffer. A plug-in that has just come is heard from the moment on at which everybody can wait for it: the desk has to remember far enough back, or there would be a hole in the music as long as the plug-in is late
inline void Engine::joinIn() {
  bool ask = false; for (Head *h : head) if (h) {
    if (h->order >= 0 && std::none_of(h->ins, h->ins + MAXINS, [](const Insert *x) { return x && x->apart && x->mix > 0; })) settled(*h);
    for (Insert *x : h->ins) if (x && !x->in) { if (x->lag) ask = true; else x->in = true; } for (Insert *&x : h->gone) if (x) { if (x->in && x->mix <= 0 && x->lag) { if (still) x->lag = 0; } else if ((!x->in || (x->mix <= 0 && (x->dry.mask <= 0 || x->dry.stands(0) || h->asleep))) && out.push({Trash::INSERT, x})) x = nullptr; }
  }
  if (bhNext) { const int all = due(true).all; if (!bh) { bh = bhNext; bhNext = nullptr; } else if (bhNext->knows(clock(), std::max(all, plan.all)) && out.push({Trash::THING, bh})) { for (int i = 0; i < Behind::NW; i++) bhNext->w[i].like(bh->w[i]); bh = bhNext; bhNext = nullptr; } }
  if (ask && bh) { const int all = due(true).all; if (all <= bh->most() && bh->knows(clock(), all)) for (Head *h : head) if (h) for (Insert *x : h->ins) if (x && !x->in && x->hold <= 0) { x->in = true; if (h->mum) x->mix = x->on ? 1 : 0; int by = x->lag; for (Insert *g : h->gone) if (g && g->in) { const int d = std::min(by, g->lag); g->lag -= d; by -= d; } }          // one that has gone from this track made it wait: the new one takes that over
    if (all > bh->most()) for (Head *h : head) if (h) for (Insert *g : h->gone) if (g) g->lag = 0; }
  int slow = 0; if (bh) for (int i = 0; i < USERHEADS; i++) if (head[i]) slow = std::max(slow, head[i]->slow()); if (!slow && (still || !bh || !plan.bare)) { bareFrom = -1; bareIn = false; } else { if (bareFrom < 0) bareFrom = clock(); bareIn |= clock() - bareFrom >= slow + CHUNK; }          // an instrument that is late: from then on everybody's bare sound is kept, and when there is enough of it they wait for it
  for (Head *h : head) if (h && h->mum) h->mum = std::any_of(h->ins, h->ins + MAXINS, [](Insert *x) { return x && !x->in; });
  plan = bh ? due(false) : Late(); calm = plan.all || ask ? 0 : calm + 1; if (bh && !bhNext && bhOff && calm > 20 && out.push({Trash::THING, bh})) { bh = nullptr; bhOff = false; }          // calm: for how many buffers nothing has been late. Only when everybody has slid back is it over
}
inline void Engine::wait(int id, float *L, float *R, int n, int want) { if (bhNext) bhNext->w[id].put(L, R, n, clock()); bh->w[id].run(L, R, n, want, clock(), (float)sr); }

// From here on everything works on a sound that was made `late` frames ago
inline void Engine::turnBack(int late, int n) {
  if (late == stage) return; stage = late; leapNow = bh->at(t, clock() - late, n, clickFrom, dipEnd); for (int i = 0; i < USERHEADS; i++) if (keep_ >> i & 1 && head[i]) { float *K = bh->key[i].data(); bh->w[Behind::W_KEY + i].peek(K, K + MAXF, n, std::max(0, late - head[i]->slow())); keyOf[i] = K; } nodeLay(); crew.at(clock() + n + plan.all - late);
}
inline void Engine::asWas(Head &h, int n) { if (h.slot < USERHEADS) bh->wear(h, clock() - stage, n); }
inline void Engine::stir(Head &q, bool own) { if (!leapNow) return; if (own) q.leap = true; for (int i = 0; i < q.rack.n; i++) for (Device *d = q.rack.d[i]; d; d = d->heir) d->leap = true; }          // the song starts here, so whatever a lane turns is where the lane says at once

// ---------------------------------------------------------------- first the tracks: they sing now, put on what is on them, and wait
inline void Engine::singLate(int nh, uint32_t need, int n) {
  const int64_t f = clock(); tNow = t; keep_ = need; stage = 0; for (int i = 0; i < nh; i++) jobs[i]->veil = plan.all ? f : -1; for (Behind *q : {bh, bhNext}) if (q) q->note(t, f, clickFrom, dipEnd, begun); leapNow = begun; crew.at(f + n + plan.all);
  if (keyed || plan.bare) pool.run([](void *e, int i) { ((Engine *)e)->sing(*((Engine *)e)->jobs[i]); }, this, nh); else pool.run([](void *e, int i) { ((Engine *)e)->sing(*((Engine *)e)->jobs[i]); ((Engine *)e)->dressLate(*((Engine *)e)->jobs[i]); }, this, nh);
  for (int i = 0; i < nh; i++) { Head &q = *jobs[i]; std::copy(q.val, q.val + P_OWN, valNow[q.slot]); for (Behind *b : {bh, bhNext}) if (b) { b->keep(q, t.chunks); if (need >> q.slot & 1) { b->w[Behind::W_KEY + q.slot].put(q.K.data(), q.K.data() + MAXF, n, f); if (q.tunes()) b->struck(q, f); } } }
  if (keyed || plan.bare) { if (plan.bare) turnBack(plan.bare, n); pool.run([](void *e, int i) { ((Engine *)e)->dressLate(*((Engine *)e)->jobs[i]); }, this, nh); }
}
inline void Engine::dressLate(Head &q) {
  const uint64_t a = mach_absolute_time(); const int n = t.frames, s = q.slot; if (q.type == T_GROUP) { std::fill(q.L.begin(), q.L.begin() + n, 0.f); std::fill(q.R.begin(), q.R.begin() + n, 0.f); return; }
  if (bareFrom >= 0) wait(Behind::W_BARE + s, q.L.data(), q.R.data(), n, plan.bare ? plan.bare - q.slow() : 0); if (q.type == T_HAMMER || q.type == T_MAW || q.type == T_OMEN) wait(Behind::W_AUX + s, q.A.data(), nullptr, n, plan.heads - plan.grp[s]);
  if (q.cold) restOn(q, bareFrom >= 0 && plan.bare ? plan.bare : q.slow()); else worn(q); if (q.spy) { std::copy_n(q.L.begin(), n, q.spy->L.begin()); std::copy_n(q.R.begin(), n, q.spy->R.begin()); } q.even.run(q.L.data(), q.R.data(), n, lag - back - q.rack.lag() - under(q), (float)sr); wait(Behind::W_HEAD + s, q.L.data(), q.R.data(), n, plan.heads - plan.grp[s] - plan.bare - q.slows()); const double x = (double)(mach_absolute_time() - a + q.took) * tick2s; q.cost = q.cost + ((float)x - q.cost) * .1f;
}

// ---------------------------------------------------------------- and then the desk
inline void Engine::slowly(Head **inSlot, int nh, bool solo, uint32_t with, int n) {
  const Late &p = plan; const float S = (float)sr; int at[USERHEADS]; for (int i = 0; i < nh; i++) at[i] = inSlot[i]->slot; const auto alone = [&](const Head &q) { return solo && !(with >> q.slot & 1); }; const auto felt = [&](uint32_t who) { for (int i = 0; i < nh; i++) if (who >> at[i] & 1) field(*inSlot[i], inSlot[i]->L.data(), inSlot[i]->R.data()); };
  uint32_t early = 0, tracks = 0, groups = 0, worked = 0; for (int i = 0; i < nh; i++) { const Head &q = *inSlot[i]; const uint32_t b = 1u << q.slot; if (q.type == T_GROUP) groups |= b; else if (p.grp[q.slot]) early |= b; else tracks |= b; }          // early: whose group is late after them. at: their slots, because one that has faded out is gone as soon as it has been mixed, and nobody may ask it anything any more
  turnBack(p.heads, n); for (int i = 0; i < nh; i++) if ((tracks | groups) >> at[i] & 1) asWas(*inSlot[i], n); felt(tracks); for (int i = 0; i < nh; i++) if (tracks >> at[i] & 1) mix(*inSlot[i], alone(*inSlot[i]), n);
  if (early) for (int g = 0; g < USERHEADS; g++) if (groups >> g & 1) {          // a group with something late on it: its tracks come earlier by that much, and what they send past it waits
    uint32_t mine = 0; int late = 0; for (int i = 0; i < nh; i++) if (early >> at[i] & 1 && into(*inSlot[i]) && into(*inSlot[i])->slot == g) { mine |= 1u << at[i]; late = p.grp[at[i]]; } if (!mine) continue; early &= ~mine; worked |= 1u << g;
    Head &G = *head[g]; turnBack(p.heads - late, n); asWas(G, n); for (int i = 0; i < nh; i++) if (mine >> at[i] & 1) asWas(*inSlot[i], n); felt(mine);
    std::vector<float> *const to[7] = {&eL, &eR, &sM, &wL[0], &wR[0], &wL[1], &wR[1]}; for (int k = 0; k < 7; k++) { std::swap(*to[k], bh->side[k]); std::fill(to[k]->begin(), to[k]->begin() + n, 0.f); } for (int i = 0; i < nh; i++) if (mine >> at[i] & 1) mix(*inSlot[i], alone(*inSlot[i]), n); for (int k = 0; k < 7; k++) std::swap(*to[k], bh->side[k]);
    float *v[7]; for (int k = 0; k < 7; k++) v[k] = bh->side[k].data(); const int id = Behind::W_SEND + 4 * g; wait(id, v[0], v[1], n, late); wait(id + 1, v[2], nullptr, n, late); wait(id + 2, v[3], v[4], n, late); wait(id + 3, v[5], v[6], n, late); for (int k = 0; k < 7; k++) { float *a = to[k]->data(); for (int i = 0; i < n; i++) a[i] += v[k][i]; }
    uint64_t w = mach_absolute_time(); stir(G, false); if (G.cold) restOn(G, 0); else worn(G); spent(G, w); wait(Behind::W_HEAD + g, G.L.data(), G.R.data(), n, late - G.slows());
  }
  turnBack(p.heads, n); for (int g = 0; g < USERHEADS; g++) if (Head *q = head[g]; q && q->type == T_GROUP) { asWas(*q, n); if (!(worked >> g & 1)) { uint64_t w = mach_absolute_time(); stir(*q, false); if (q->cold) restOn(*q, 0); else worn(*q); spent(*q, w); wait(Behind::W_HEAD + g, q->L.data(), q->R.data(), n, 0); } field(*q, q->L.data(), q->R.data()); mix(*q, alone(*q), n); }
  // A and B, and what goes past them
  past[0].run(mL.data(), mR.data(), n, back, S); past[1].run(eL.data(), eR.data(), n, back, S); past[2].run(sM.data(), sM.data(), n, back, S); wait(Behind::W_MIX, mL.data(), mR.data(), n, p.ab); wait(Behind::W_ECHO, eL.data(), eR.data(), n, p.ab); wait(Behind::W_ROOM, sM.data(), nullptr, n, p.ab);
  for (int k = 0; k < 2; k++) { Head &q = *head[H_A + k]; std::copy(wL[k].begin(), wL[k].begin() + n, q.L.begin()); std::copy(wR[k].begin(), wR[k].begin() + n, q.R.begin()); uint64_t w = mach_absolute_time(); stir(q, false); worn(q); spent(q, w); q.even.run(q.L.data(), q.R.data(), n, back - q.rack.lag(), S); wait(Behind::W_A + k, q.L.data(), q.R.data(), n, p.ab - q.slows()); }
  turnBack(p.heads + p.ab, n); for (int k = 0; k < 2; k++) { Head &q = *head[H_A + k]; stir(q, true); q.run(t); field(q, q.L.data(), q.R.data()); mix(q, false, n); }
  { Head &e = *head[H_ECHO]; stir(e, true); e.run(t); head[H_SPACE]->leapt = false; } returns(n); listen(n);
  uint64_t w = mach_absolute_time(); { Head &g = *head[H_GLITCH], &o = *head[H_OUT]; stir(g, true); g.run(t); glitch(mL.data(), mR.data(), n); for (Head *q : {&g, &o}) field(*q, mL.data(), mR.data()); stir(o, false); gear(o, mL.data(), mR.data()); if (o.wears()) plugs(o, mL.data(), mR.data()); wait(Behind::W_OUT, mL.data(), mR.data(), n, p.out - o.slows()); turnBack(p.all, n); stir(o, true); o.run(t); }
  for (int c = 0; c < t.chunks; c++) { const int m = std::min(CHUNK, n - c * CHUNK); const double by = p.all * (t.b[c + 1] - t.b[c]) / m; lateB[c] = t.b[c] + by; lateB[c + 1] = t.b[c + 1] + by; } finish(mL.data(), mR.data(), n); spent(*head[H_OUT], w);          // the other deck and the pads count back from now by all that the mix is late
}
// Between Echo and its level, and between Space and its own: what goes past them waits, and from here on it is later by that much
inline void Engine::offEcho(int n) {
  Fixed &e = (Fixed &)*head[H_ECHO], &s = (Fixed &)*head[H_SPACE]; for (Behind *q : {bh, bhNext}) if (q) q->keep(0, e, t.chunks); wait(Behind::W_ECHO2, e.L.data(), e.R.data(), n, plan.echo - e.slows()); wait(Behind::W_MIX2, mL.data(), mR.data(), n, plan.echo); wait(Behind::W_ROOM2, sM.data(), nullptr, n, plan.echo);
  turnBack(stage + plan.echo, n); if (plan.echo) bh->wear(0, e, clock() - plan.echo, n); stir(s, true); s.run(t); if (s.leapt && s.rider.on) spaceLv.set = false;
}
inline void Engine::offSpace(int n) {
  Fixed &s = (Fixed &)*head[H_SPACE]; for (Behind *q : {bh, bhNext}) if (q) q->keep(1, s, t.chunks); wait(Behind::W_SPACE2, s.L.data(), s.R.data(), n, plan.space - s.slows()); wait(Behind::W_MIX3, mL.data(), mR.data(), n, plan.space); turnBack(stage + plan.space, n); if (plan.space) bh->wear(1, s, clock() - plan.space, n);
}
inline void Engine::comeBack() {
  const int n = t.frames; const Late &p = plan; for (int i = 0; i < USERHEADS; i++) if (head[i]) std::copy(valNow[i], valNow[i] + P_OWN, head[i]->val); t = tNow; stage = 0; begun = false;          // everything as it is now
  for (int i = 0; i < MAXHEADS; i++) if (Head *h = head[i]) { h->show(p.all ? clock() - p.all : INT64_MAX); const int by = i < USERHEADS ? p.all - p.heads + p.grp[i] : i == H_A || i == H_B ? p.echo + p.space + p.out : i == H_ECHO ? p.space + p.out : i == H_SPACE ? p.out : 0; if (by || h->early) { h->early = by; h->peak = std::max(h->metered(by, n), h->peak.load()); } }          // and the windows are shown what is heard now
}

}  // namespace ch
