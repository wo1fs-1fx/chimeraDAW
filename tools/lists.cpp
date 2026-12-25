// The list of everything a sound of LEVIATHAN and a kit of BRONTES can say, out of engine/deep.h, for whoever needs it outside the engine: the reader of the page and its tests, so that nobody keeps a second list.
//   lists                 the whole list as JSON: values with their ranges, laws, units and choices (later: not here yet), blocks, sources, filters, lengths, usual curves, drums with their usual places
//   lists tidy < lines    reads each line and says how the engine writes it. Behind a tab stands an edit, which is read on top of what is before it. A line that begins with kit1 is a kit
//   c++ -std=c++20 -O2 tools/lists.cpp -o lists
#include "../engine/deep.h"
#include <iostream>
int main(int n, char **a) {
  using namespace ch::levi; if (n < 2) { puts(lists().c_str()); return 0; } if (std::string_view(a[1]) != "tidy") { fputs("lists, or lists tidy < lines\n", stderr); return 1; }
  for (std::string l; std::getline(std::cin, l);) { const size_t t = l.find('\t'); std::string_view first = std::string_view(l).substr(0, t), edit = t == l.npos ? std::string_view() : std::string_view(l).substr(t + 1); std::string o; if (l.compare(0, 4, "kit1") == 0) { Kit k; readKit(k, first); if (!edit.empty()) readKit(k, edit); o = writeKit(k); } else { Sound s; read(s, first); if (!edit.empty()) read(s, edit); o = write(s); } puts(o.c_str()); } }
