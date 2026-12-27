// At home in it: what the app knows of you rather than of a song. Its settings, the songs you had open last, your templates. All of it lies in the app's folder as plain JSON (home.mm), and none of it is ever written into a song
#pragma once
#import <Foundation/Foundation.h>
#include <string>
#include <vector>

namespace ch {
struct Home {
  // set: the settings by name, and only those that somebody has changed. Whoever reads one says what it is as long as nobody has, so a new one needs nothing here
  NSMutableDictionary *set = nil;
  // A song you had open, with a small picture of its arrangement, so that the list can be shown without opening a single file
  struct Seen { std::string path, title; double at = 0, bpm = 0; NSDictionary *pic = nil; }; std::vector<Seen> seen; static constexpr size_t MOST = 16;
  std::string now;          // the file of the open song, as the pages were told it last: when another song comes in, they hear of the list again, or the one you have just left would be missing in it
  std::string plays; int frames = 512;          // the output that was chosen, if the sound really comes out there, and how many frames it asks for at a time. Both hold from the start of the app to its end (speakers.h)
  std::string left, leftName;          // the song that was open when the app was closed, if the starting song took its place at this start: where it was kept, and what it is called. The first window that comes in is told
  bool first = false, asks = false;          // first: the app has never been opened here before. asks: it is to ask at every start what you want to do. Both hold until a window has shown the sheet
};
}  // namespace ch
