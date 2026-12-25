// The song as it was at earlier times: a copy now and then, put away without being asked. File, Earlier Versions… shows them (web/js/history.js), versions.mm says when one is made and which ones go again.
//
// One file each, in the app's folder: Versions/<the number of the song>/<when it was made>.version. Its first line says what it is, with a small picture of the arrangement, and behind that comes the song, packed. So every file tells
// by itself whose it is. There is no list that could be lost or wrong, and whatever doesn't say of itself that it was made here is never counted, never shown and never touched.
#pragma once
#import <Foundation/Foundation.h>
#include <functional>
#include <map>
#include <string>
#include <vector>

namespace ch {
struct Elder { int64_t at = 0; long bytes = 0; uint64_t print = 0; };          // one of them. at: when it was made, in milliseconds, and that is what its file is called. print: all that is in it, as one number
class Attic {                          // everything here is done on a thread of its own, one thing after the other, and answered on the main one. Names come in as copies: a block that keeps a reference finds nothing there later
 public:
  long most = 200L << 20;              // all versions of all songs together never take more than this
  void open(const std::string &dir); void wait();
  // song: its number, or nothing: then it is found by the file it lies in (path), and if that is new here, too, it gets a number. then: which number it has, and whether a version was made. What is as the last one was makes none
  void put(std::string song, std::string path, uint64_t print, NSDictionary *label, NSDictionary *file, std::function<void(std::string, bool)> then);
  void list(std::string song, std::function<void(NSArray *, long)> then); void take(std::string song, int64_t at, std::function<void(NSDictionary *)> then);
  static std::string number(); static bool isNumber(const std::string &s); static std::vector<int64_t> surplus(const std::vector<Elder> &v, int64_t now, long zone);
 private:
  dispatch_queue_t q = nil; std::string dir; std::map<std::string, std::vector<Elder>> all; std::map<std::string, std::pair<int64_t, std::string>> lay;          // all: every song's, from the oldest to the newest. lay: in which file each song was the last time
  std::string file(const std::string &song, int64_t at) const { return dir + "/" + song + "/" + std::to_string(at) + ".version"; } NSDictionary *label(const std::string &song, int64_t at, NSData **rest = nullptr) const; bool drop(const std::string &song, int64_t at); void thin(const std::string &but, int64_t now); long bytes() const;
};
}  // namespace ch
