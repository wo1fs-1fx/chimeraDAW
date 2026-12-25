// The ways in and out of the app that are no sound: MIDI files, and what other programs and machines send and get. What Control keeps for them is here, so that control.h needs one line for all of it.
#pragma once
#include <set>
#include "control.h"
#include "midi.h"

namespace ch {
// A file that is about to be written: from beat a to beat b of the song q, these tracks of it. only: of them just these, each in one section, and lays: these, from beat to beat (regions that are selected). say: what it is, for the message. bare: also with no notes in it, for its tempo and its sections
struct MidiJob { Project q; double a = 0, b = 0; std::map<int, Reads> read; std::set<std::pair<int, int>> only; std::string name, say; std::unique_ptr<Engine> e; std::vector<uint8_t> made; int tracks = 0; bool bare = false; struct Bit { int slot; double a, b; }; std::vector<Bit> lays; };

// What is learned (controllers.mm). A line says which knob or pad of a controller it is, what it does here and what that was called when it was learned. k: n10.36 is the note 36 on channel 10, c1.21 the control change 21, b1 the pitch wheel, which is how some faders send.
// how: 0 a knob that goes from 0 to 127, 1 to 3 one without an end, in the three ways there are to send its steps (pickup.js)
struct Learned { std::string k, to, say; int how = 0; };
// here: it is plugged in. lights: its pads are lit by what they do. out: where that goes, if it has a way in. want: what is lit, as the page says
struct Controller { std::string name; std::vector<Learned> map; bool here = false, lights = false; uint32_t out = 0; std::map<std::string, bool> want; };
struct Hands {
  std::vector<Controller> list; struct OnShow { std::weak_ptr<Client> who; std::string shows; double at = 0; }; std::vector<OnShow> pages;          // shows: which page a window has open. at: when somebody last had his hands on it
  std::weak_ptr<Client> ear; std::map<std::pair<std::string, int>, std::weak_ptr<Client>> down; uint32_t port = 0, out = 0; int dummies = 0; bool read = false;          // ear: the window that wants to hear all of it, while something is being learned (all 1) or the list is open (all 2). down: which window heard a pad or a button go down
  // Read on the thread that MIDI comes in on, so it has a lock
  struct Heard { std::string name; int k, v; }; std::mutex m; std::map<uint32_t, std::string> from; std::set<std::pair<std::string, int>> known; std::set<std::pair<uint32_t, int>> eaten; int all = 0; std::vector<Heard> q; bool due = false;          // from: which controller a port is. eaten: keys that are down and play no track
};

// controllers.mm: which ports a copy of the app may hear and speak to, and what one is called. From DUMMY up it is no port of the system, but one a test has made up
constexpr uint32_t DUMMY = 0xF0000000u; bool midiAllowed(const std::string &name); std::string midiCalled(uint32_t port);
// The clock for other gear (pulse.mm). to: the machines that get it, by name, whether they are there or not. late: how much later it comes than the sound, in ms, or earlier. ports: every machine that is there. run: the thread that sends it, while there is one to send to
struct Ticker; struct Beats { std::vector<std::string> to; double late = 0; std::map<std::string, uint32_t> ports; std::shared_ptr<Ticker> run; };

struct Scribed;          // scribe.mm: a sound that is being listened to, for the notes in it
struct Control::InOut {
  // midi.mm. in: the MIDI file that was read last, until another one is; the page lays it by its number, `no`. of: the song that was open then, as the question where it is to go was about that one
  std::shared_ptr<MidiSong> in; int no = 0, of = 0;
  // formats.mm. artist: who made it, as it goes into the files, whatever song is open (inout.json). picture: a cover that was chosen on the disk, until the app ends. waits: a bounce that waits for its cover out of the visuals, song: of this song, as it was then. cover: that cover, once it is there. bare: why there is none
  std::string artist, picture, bare; NSMutableDictionary *waits = nil; std::shared_ptr<Project> song; NSData *cover = nil;
  // controllers.mm
  Hands hands;
  // pulse.mm
  Beats beats;
  // scribe.mm
  std::shared_ptr<Scribed> scribe;
};
}  // namespace ch
