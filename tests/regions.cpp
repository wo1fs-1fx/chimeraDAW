// The rules for regions that the app follows when it lays one down by itself (host/regions.h), for tests/regions.mjs: it reads tracks and what is to be done to them, and says what became of them.
#include "../host/defaults.h"
#include "../host/regions.h"
using namespace ch;
static void say(const std::vector<ClipM> &v) { putchar('['); for (size_t i = 0; i < v.size(); i++) { const ClipM &c = v[i]; printf("%s[%d,%d,%.12g,%.12g,%.12g,%.12g,%.12g,%.12g,%.12g,%d,%d]", i ? "," : "", c.id, c.sec, c.at, c.len, c.off, c.bpm, c.fin, c.fout, c.loop, (int)c.rev, c.sync); } puts("]"); }
int main() {
  Project p; std::vector<ClipM> l; TakesM q; char w; while (scanf(" %c", &w) == 1) {
    if (w == 'P') { int n = 0; p = Project(); if (scanf("%lf %d", &p.bpm, &n) != 2) return 1; for (int i = 0; i < n; i++) { Section s; int uid, bars; if (scanf("%d %d", &uid, &bars) != 2) return 1; s.uid = uid; s.bars = (int16_t)bars; p.sec.push_back(s); } l.clear(); }
    if (w == 'C') { ClipM c; double semis; int rv; if (scanf("%d %d %lf %lf %lf %lf %lf %lf %lf %lf %d %d", &c.id, &c.sec, &c.at, &c.len, &c.off, &c.bpm, &semis, &c.fin, &c.fout, &c.loop, &rv, &c.sync) != 12) return 1; c.semis = (float)semis; c.rev = rv; l.push_back(c); }
    if (w == 'S') { double x, least; if (scanf("%lf %lf", &x, &least) != 2) return 1; say(clipSplit(p, l[0], x, least)); l.clear(); }
    if (w == 'V') { double a, b; if (scanf("%lf %lf", &a, &b) != 2) return 1; say(clipCarve(p, l, a, b)); l.clear(); }
    if (w == 'A') { double x; if (scanf("%lf", &x) != 1) return 1; say({clipAt(p, l[0], x)}); l.clear(); }
    if (w == 'T') { int n = 0, m = 0; q = TakesM(); if (scanf("%lf %d %d", &q.sec, &n, &m) != 3) return 1; for (int i = 0; i < n; i++) { TakeM t; if (scanf("%d %lf %lf %lf %lf", &t.id, &t.at, &t.len, &t.off, &t.k) != 5) return 1; q.all.push_back(t); } for (int i = 0; i < m; i++) { CompM c; if (scanf("%lf %d", &c.at, &c.take) != 2) return 1; q.comp.push_back(c); } }
    if (w == 'K') { double off, span; int rv, alone; if (scanf("%lf %lf %d %d", &off, &span, &rv, &alone) != 4) return 1; bool some = false; putchar('['); for (auto &x : takeCuts(q, off, span, rv, alone)) { printf("%s[%d,%.12g,%.12g,%.12g,%.12g,%.12g,%.12g,%.12g]", some ? "," : "", q.all[(size_t)x.i].id, x.from, x.to, x.in, x.out, x.off, x.pre, x.post); some = true; } puts("]"); }
    if (w == 'B') { int id; double a, b; if (scanf("%d %lf %lf", &id, &a, &b) != 3) return 1; takePaint(q, id, a, b); bool some = false; putchar('['); for (auto &c : q.comp) { printf("%s[%.12g,%d]", some ? "," : "", c.at, c.take); some = true; } puts("]"); }
  } return 0;
}
