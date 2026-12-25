// Shape it like a song: a finished song is heard once, beside everything else, and what comes out is how long its parts are and how its energy goes over them (engine/shape.h). Whoever asked is told that in a few hundred
// numbers from 0 to 100. Nothing of it is kept and nothing is written: what the page makes of it is a song whose parts are laid out like that (web/js/alike.js)
#import "control.h"
#import "util.h"
#include "../engine/shape.h"
#include "../engine/listen.h"
#include <sys/stat.h>

namespace ch {
constexpr double HEARD_AT = 24000;          // the beats and the low end are all in there, and it is half the work and half the memory
static std::string calledIn(const std::string &p) { const size_t a = p.rfind('/') + 1, b = p.rfind('.'); return safe(p.substr(a, b == std::string::npos || b < a ? std::string::npos : b - a)); }
void Control::shapeHear(std::shared_ptr<Client> who, const std::string &path) {
  if (!who) return; if (shaping) *shaping = true; auto stop = shaping = std::make_shared<std::atomic<bool>>(false); auto ok = alive; const std::string name = calledIn(path), file = path;          /* file: a block doesn't copy what is only lent to it */ auto bad = [this, who](const std::string &t) { srv.text(*who, J(@{@"t": @"shape", @"bad": N(t)})); };
  if (struct stat st; !stat(path.c_str(), &st) && S_ISDIR(st.st_mode)) { bad("That is a folder. One finished song is what I can listen to"); return; } if (!Library::audio(path)) { bad("“" + name + "” is no audio file"); return; } srv.text(*who, J(@{@"t": @"shape", @"hears": N(name)}));
  dispatch_async(dispatch_get_global_queue(QOS_CLASS_USER_INITIATED, 0), ^{ @autoreleasepool {
    std::string err; double sec = 0; auto o = std::make_shared<Outline>(); { auto s = Library::decode(file, HEARD_AT, &err, nullptr, 1200, stop.get()); if (*stop) return; if (s) { sec = s->n() / HEARD_AT; bool said = false; const double t = tempoInName(name, &said); *o = outlineOf(*s, t, t > 0 && said); } else if (err.empty()) err = "couldn't be read"; }          /* said: its name has "174bpm" in it, and not just a number */
    const std::string e = !err.empty() ? "“" + name + "” " + err : o->bpm <= 0 ? "I can't find a steady beat in “" + name + "”, so I can't count its bars" : o->parts.size() < 2 ? "“" + name + "” is too short to have a shape" : "";
    dispatch_async(dispatch_get_main_queue(), ^{ if (!*ok || *stop) return; if (shaping == stop) shaping.reset(); if (!e.empty()) { bad(e); return; } NSMutableArray *b = [NSMutableArray new], *l = [NSMutableArray new]; for (auto &p : o->parts) [b addObject:@[N(p.name), @(p.bars), @(p.kind)]]; for (float v : o->e) [l addObject:@((int)std::lround(v * 100))];
      srv.text(*who, J(@{@"t": @"shape", @"n": N(name), @"bpm": @(std::round(o->bpm * 1000) / 1000), @"sure": @(o->sure), @"sec": @(std::round(sec)), @"bits": b, @"e": l})); });
  } });
}
// c: shape, do: pick (choose a file), dropped (the one that was just let go over a window), stop (I have closed the sheet)
bool Control::shapeDo(std::shared_ptr<Client> who, NSDictionary *j, const std::string &c) {
  if (c != "shape") return false; const std::string w = U(j[@"do"]);
  if (w == "stop") { if (shaping) { *shaping = true; shaping.reset(); } }
  else if (w == "pick") { if (askFiles) { askSay = "Choose a finished song. Only its shape is taken: how long its parts are, and how its energy goes over them"; askFiles([this, who](std::vector<std::string> v) { if (!v.empty()) shapeHear(who, v[0]); }); } }
  else if (w == "dropped") { const std::vector<std::string> v = nowS() - landedAt < 60 ? landed : std::vector<std::string>(); landed.clear(); if (v.empty()) srv.text(*who, J(@{@"t": @"shape", @"bad": @"That can't be read from here. Choose it as a file instead"})); else shapeHear(who, v[0]); }          // the page may only see what is in a file, not where it lies
  return true;
}
}  // namespace ch
