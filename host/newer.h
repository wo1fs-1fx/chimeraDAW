// What a newer Chimera DAW wrote into a song, and this one doesn't know (newer.mm). It is kept as text, the way it stood there, and written back in its place. It belongs to whatever it stood on, and is copied, undone and deleted with it.
#pragma once
#include <cstdint>
#include <memory>
#include <string>

namespace ch {
// Some keys and what they say, as JSON. Copies share the text, so sixty steps of Undo hold it once. no: a number made of it, by which a window can hand it back without ever seeing it (ticketOf)
struct Newer {
  struct Text { std::string s; uint64_t no = 0; }; std::shared_ptr<const Text> t;
  bool any() const { return t != nullptr; } bool operator==(const Newer &o) const { return t == o.t || (t && o.t && t->no == o.t->no && t->s == o.t->s); }
};
}  // namespace ch

#ifdef __OBJC__
#import <Foundation/Foundation.h>
namespace ch {
struct HeadM; struct Project;
// As long as a song is read from a file there is one of these: how much of what isn't known may still be kept (left: letters, for the whole song), whether there was any, and how many things were too large or too deep. Without one, what is read comes from a window
struct Reading { size_t left = 16u << 20; bool any = false; int lost = 0; Reading *over; Reading(); ~Reading(); static Reading *now(); static int lastLost; };
enum Whose { W_SONG, W_SEC, W_TRACK, W_CLIP, W_PAD, W_DEV, W_NODE, W_MARK, W_LANE, W_FRESH, W_PARTS, W_SAMPLE, W_TAKES, NWHOSE };          // what a list of known keys is for (newer.mm)
Newer newerOf(NSDictionary *d, Whose w); NSDictionary *withNewer(NSDictionary *d, Whose w, const Newer &n); NSString *ticketOf(const Newer &n); bool nodeKnown(NSDictionary *d);
id readable(id heads); void strangersIn(NSDictionary *file, Project &p); void songNewer(NSDictionary *file, Project &p); NSDictionary *trackWith(NSDictionary *d, int slot, const HeadM &m, const Project &p); NSDictionary *songWith(NSDictionary *o, const Project &p);
Newer otherSound(const Newer &was, const Newer &now);
struct Learning { Learning(); ~Learning(); };          // while one of these is there, a song that is written forgets of what it keeps all that is written anyway
std::string newerWords(const Project &p, int lost);
}  // namespace ch
#endif
