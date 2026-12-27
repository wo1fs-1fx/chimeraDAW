// Wave tables of your own. Every WAV file in the folder Waves, beside the app's samples and patches, is one: 2048 samples for each place, one place behind the other, 256 of them at most, as Serum and nearly everybody else writes them. So whatever was made for Serum can lie there. A folder in it is a group of its own.
//
// A song names a table by the name of its file and nothing else. Ours (engine/tables.h) come first if two are called the same.
#pragma once
#include "../engine/tables.h"
#include <string>
#include <vector>
namespace ch::waves {
struct Group { std::string name; std::vector<std::string> of; };                  // name: of the folder; nothing for what lies loose
void home(const std::string &dir);                                                // where they lie: once, before the first song is opened
std::string dir();
std::shared_ptr<const levi::Table> find(const std::string &name, bool lean);      // null: there is none that is called so, or it can't be read. Whoever asks for the same one gets the same one, for as long as somebody holds it. From any thread but the one that plays
// The same, for whoever makes a sound out of a line of text (deep.h). home() puts the reader there. The tests of the engine have no app round them and no folder: for them there are no such tables
inline std::shared_ptr<const levi::Table> (*reader)(const std::string &, bool) = nullptr;
inline std::shared_ptr<const levi::Table> table(const std::string &name, bool lean) { return reader ? reader(name, lean) : nullptr; }
std::vector<Group> list();
std::vector<std::shared_ptr<const levi::Table>> tables(const std::vector<std::pair<std::string, bool>> &all);          // several at once, side by side
std::vector<int8_t> picture(const std::string &name);                             // sixteen places of 128 points from the first to the last, as the page draws them; nothing if there is none
// A WAV file as a table: its places, `size` samples each. channel: which side of it. False: it is none, and why says so in words for a person
bool read(const std::string &file, std::vector<float> &x, int &size, std::string *why = nullptr, int channel = 0);
}  // namespace ch::waves
