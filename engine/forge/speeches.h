// The voices of the app that say words, and what they say. pack.h makes sounds of them; the app opens one on its sheet (web/js/voice.js), and the same voice says something else.
// note: the one it is held on, as a MIDI number. 0: it speaks. A name that ends in F is on F, like all the others that have a note
#pragma once
#include "says.h"
#include "tones.h"
namespace ch::smith {
struct Speech { const char *name, *who, *words; int note; };
inline const Speech SPEECHES[] = {
  {"Ghost, Come Closer", "ghost", "Come closer", 0}, {"Ghosts, Wake the Deep", "ghosts", "Wake the deep", 0}, {"Giant, Bow Down", "giant", "Bow down", 0}, {"Whisper, Right Behind You", "whisper", "Right behind you", 0},
  {"Witch, Into the Fire", "witch", "Into the fire", 0}, {"Demon, No Way Out", "demon", "No way out", 0}, {"Possessed, We Are Inside", "possessed", "We are inside", 0}, {"Choir, Forever F", "choir", "Forever", 41},
  {"Robot, Feed the Machine", "robot", "Feed the machine", 0}, {"Radio, Nobody Is Left", "radio", "Nobody is left", 0}, {"Drowned, Let Me Go", "drowned", "Let me go", 0}, {"Swarm, All of You", "swarm", "All of you", 0},
  {"Old Record, Long Ago", "record", "Long ago", 0}, {"Backwards, Turn Around", "backwards", "Turn around", 0}, {"Announcer, Nobody Leaves", "announcer", "Nobody leaves", 0}, {"Talking Bass, Go Under F", "bass", "Go under", 29}};
inline ch::say::Order orderOf(const Speech &s) { ch::say::Order o; o.text = s.words; o.who = s.who; o.d = ch::say::own(ch::say::creature(s.who)); o.note = s.note ? hz(s.note) : 0; return o; }
}  // namespace ch::smith
