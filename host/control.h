// Everything the interface can ask for. Runs on the main thread: edits the project, tells the engine, tells the windows.
#pragma once
#import "plugins.h"
#import "library.h"
#import "server.h"
#include "defaults.h"
#include "bounce.h"
#include <set>
#include <regex>

namespace ch {
struct Recorder {                            // writes what is playing to 24-bit WAV files, straight from the taps
  struct File { FILE *f = nullptr; Tap *tap = nullptr; uint64_t at = 0, frames = 0; std::string path; bool silent = true; }; std::vector<File> files; std::thread th; std::atomic<bool> on{false}; std::string dir; double began = 0; std::atomic<bool> lost{false};
  bool start(const std::string &folder, const std::vector<std::pair<std::string, Tap *>> &taps, std::string &err, const std::atomic<uint32_t> *rounds = nullptr); std::string stop(); ~Recorder() { stop(); }
 private: void drain(bool last);
};
NSArray *nodesJson(const Project &p); NSDictionary *freshJson(const Project &p); void readFresh(NSDictionary *d, Project &p); NSData *tablesData(); void readNodes(NSArray *a, Project &p); std::map<int, std::pair<float, float>> seatsOf(const Project &p); uint64_t printOf(const HeadM &m); uint64_t formOf(const Project &p); void bodyFrom(Project &p); std::string jsonIn(const std::string &s); Section secFrom(NSDictionary *d); Letter letterFrom(NSArray *a);
// What the music is doing this moment, worked out from the engine's own taps (host/link.mm)
struct LinkEar {
  struct Level { float ref = -46, v = 0; } level[7]; std::map<int, uint64_t> at0; std::map<int, uint32_t> seen; float hit[LANES] = {0}, env[LANES] = {0}, out[7] = {0}, kick = 0, slow[3] = {-90, -90, -90}, since[3] = {1, 1, 1}; bool exact = false, tuned = false; std::vector<std::pair<int, float>> fresh; std::vector<float> mix, parts[7]; Biquad lp[7][2], split[8]; int phase[7] = {0};
  struct Wide { RFft fft{12}; std::vector<float> win = std::vector<float>(4096), x = win, re = std::vector<float>(2048), im = re; float fall[16] = {0}; Wide(); void hear(Engine &e, double dt, uint8_t *o); }; std::shared_ptr<Wide> wide; uint8_t bands[16] = {0}; bool live = true, begun = false;       // live: it comes into a song that is playing, so what was struck before is no news      // the spectrum in sixteen bands
  void hear(Engine &e, const std::map<int, int> &roles, double dt); NSMutableDictionary *channels(const Section &s, double into, double beat, const float *mac, float duck, int index) const;
};
// Where every module stood, and which part of a song it was
struct Seats { std::map<int, std::pair<float, float>> at; std::map<int, std::string> part; Seats() = default; explicit Seats(const Project &p) : at(seatsOf(p)) { for (auto &[s, m] : p.heads) part[s] = m.part; } };
// What the music was doing when the engine made it, kept until it is heard: the speakers are a little behind, and wireless headphones a fifth of a second
struct LinkHeld { double t = 0, start = 0, into = 0, bpm = 120; bool still = true, exact = false; int sec = 0; NSDictionary *ch = nil; NSArray *spec = nil, *bands = nil, *hits = nil; std::vector<float> mix, parts[7]; };
struct Control {
  Engine *e; PluginHost host; Server srv; Library lib; Project P; std::map<int, Project> built; int docs = 0; Recorder rec; bool dirty = false; std::string support, music;        // built: each song as it was opened, for “As built”
  double outLatency = 0; int selected = 1, look = -1; bool undoDue = false, noPlugins = false; std::string notice; std::function<void()> changedTitle; std::function<void(const std::string &)> window; std::function<void(bool save, std::function<void(std::string)>)> askPath; std::function<void(std::function<void(std::vector<std::string>)>)> askFiles;       // both answer later: a panel must not hold up the meters, the windows and the keyboard
  std::function<void(const std::string &)> openView; std::string askSay;        // askSay: what the next file chooser is for, when it is not the usual
  std::vector<std::string> landed; double landedAt = -1e9;                     // the files that were just dropped on a window, by path: the page only gets to see what is in them
  explicit Control(Engine *eng) : e(eng) {}
  void boot(const std::string &web, int port, const std::string &token, bool plugins, bool fresh); void tick(); bool save(const std::string &to); bool open(const std::string &from); void fresh(bool quietly = false); void quit(); void handle(std::shared_ptr<Client> c, NSDictionary *j); void openEditor(int slot, bool insert); void undo(bool redo); bool wantsSave() const { return dirty; }
  void say(const std::string &text); void toast(const std::string &s, bool bad = false);
  NSDictionary *model(); std::string tryEditors(const std::string &folder);                              // for the window test
 private:
  void forge(bool again); bool firstKit(HeadM &m); static NSDictionary *gaveJson(const HeadM &m); static void readGave(HeadM &m, NSDictionary *d); bool forging = false, remade = false; std::vector<std::string> lost; double lostAt = 0; void tellLost(); int forged = 0, toForge = 0;     // the sounds the app makes itself: are they being made, and how many are
  std::map<int, Head *> placed, waiting;   // this thread's own record of what is on the board
  std::map<int, NSWindow *> windows; std::map<int, AuInst *> windowFor; std::map<int, bool> learn; std::vector<Project> past, future; std::string lastGesture; uint64_t steps = 0, madeAt = ~0ull;          /* how many steps of Undo there have been, both ways, and which of them the last piece is */ double lastGestureAt = 0, savedAt = 0, irAt = 0; IrSpec ir; bool irBusy = false; std::map<int, std::pair<double, double>> presetAsk; std::map<int, int> presetAt; std::shared_ptr<bool> alive = std::make_shared<bool>(true);
  RFft fft{12}; std::vector<float> win, bank; std::vector<int> bankLo; float spec[64] = {0}; Biquad kw[4]; uint64_t kwAt = 0; double msNow = 0, ms[30] = {0}; int msI = 0, msN = 0; std::map<int, uint64_t> seen; uint32_t frameNo = 0; std::vector<uint8_t> buf;
  Head *at(int slot) { auto w = waiting.find(slot); if (w != waiting.end()) return w->second; auto p = placed.find(slot); return p != placed.end() ? p->second : slot >= USERHEADS && slot < MAXHEADS ? e->head[slot] : nullptr; }
  PluginHead *plug(int slot) { Head *h = at(slot); return h && h->type == T_PLUGIN ? (PluginHead *)h : nullptr; }
  void send(const Cmd &c) { e->send(c); } void par(int slot, int i, float v, bool adopt = false); void song(int cur = -1, double slid = 0); void letters(int slot); void cables(int slot); void addHead(int slot, HeadM m, bool late = true); void removeHead(int slot); void place(int slot, Head *h); void apply(Project np); void snap(const std::string &gesture); void mark() { dirty = true; } int freeSlot();
  Head *build(int slot, HeadM &m); bool swapSound(int slot, PluginInfo i); void capture(); AuInst *load(const PluginInfo &i); bool setInsert(int slot, PluginInfo *i); Insert *makeInsert(PluginInfo &i); void untap(Head *h); void mark0(); bool fitCycle(); Project::Mark m0, m1;
  NSDictionary *headJson(int slot, const HeadM &m); NSDictionary *secJson(const Section &s); NSArray *specJson(const Spec *s, int n); void tellHead(int slot, int except = -1); void tellSong(int except = -1); void tellAll(); void tell(NSDictionary *d, int except = -1); void doMove(const std::string &name, bool all); void loadLoop(NSDictionary *j, NSData *d); Sample *decode(const std::string &file, HeadM &m); void space(); NSDictionary *toFile(bool autosave = false); bool fromFile(NSDictionary *j, Project &p);
  // clips.mm: clips, pads, the cycle range and the library
  NSArray *clipsJson(const HeadM &m, bool file); NSArray *padsJson(const HeadM &m, bool file); std::string soundOf(NSDictionary *d, const std::map<std::string, std::string> &known); void readClips(HeadM &m, id list); void readPads(HeadM &m, id list); static int padForKey(int type, int key);
  GetSample getter(); void sendClips(int slot); void sendPads(int slot); int nextClip(); void copyClips(int from, int to); std::set<int> uniqueClips(); NSDictionary *libJson(); void openLibrary(); void tellNews(bool now = false); void keep(std::shared_ptr<Client> who, NSDictionary *j, NSData *d); void hear(); void more(std::shared_ptr<Client> who, NSDictionary *j, const std::string &c, int h, HeadM *m);
  struct Hearing { std::string file; int q = -1, dim = 0; double from = 0, bpm = 0; } hearing; std::set<std::string> fresh_; std::map<std::string, std::vector<std::pair<int, std::string>>> awaiting; std::map<std::string, std::string> ever;                  // ever: every sound a clip or pad has named, by id, so one whose file is away keeps its name
  bool newsDue = false, batch = false, snapped = false; double newsAt = 0; int lastAdded = -1;
  // live.mm: the transport, playing by hand, recording it, tracks in order, and the arrangement
  struct Held { int h, key, l, lane, i; double at, due; }; struct Late { double beat; Cmd c; }; std::string ui; bool running = true, clicking = false, taking = false, takeSnapped = false; std::vector<Held> held; std::vector<Late> late_; double restedAt = 0;
  double heard() const; void run(bool on, double from = -1); void playKey(int h, int key, int deg, float vel, double grid, bool stop); void putStep(int h, int l, int lane, int i, const Step &s, double due); void sendLate(bool all); void takeOff(); 
  // maker.mm: Auto Song
  std::vector<std::string> mineWas; double mineAt = 0; std::map<int, float> leaned; bool make(NSDictionary *j); std::vector<std::string> mine() const; void tellMaker(bool always = false); std::set<int> asMade() const; void stamp(const std::set<int> &v); std::string keepCopy(); void tellKept(const std::string &path, const std::string &title);
   void tellUndo(); bool extra(std::shared_ptr<Client> who, NSDictionary *j, const std::string &c, int h, HeadM *m); float order(int slot) const; void tidyOrder(); void secEdit(NSDictionary *j);
  // stems.mm: a finished song, or its stems, laid out as a song of ours, after split.mm has taken it apart
  bool stemBusy = false; std::vector<std::string> stemRetry; bool stemRetrySplit = false; std::string stemRetryModel, stemRetryGraft;          // stemRetry: the song that could not be laid out for want of a tempo, kept until one is typed
  void possessed(std::shared_ptr<Client> who, NSDictionary *j); NSDictionary *stemsInfo(); void stemsSay(const std::string &text, bool done = false, bool bad = false, double at = -1); void stemsLay(const void *plan); void stemsRun(std::vector<std::string> paths, const void *given, bool split, const std::string &model, double typed, double first, double before, bool fetch, const std::string &graft = ""); void stemsGo(std::vector<std::string> paths, bool split, const std::string &model, double hint = 0, bool fetch = false, const std::string &graft = ""); void stemsAgain(double typed); void stemsSync(); void stemsShift(double beats); void stemsStop(bool out = false); void stemsTidy(); std::string stemFolder() const; void stemsFetch(const std::string &from, const std::string &model); void stems(std::shared_ptr<Client> who, NSDictionary *j);
  // bounce.mm: writing files faster than they play
  std::shared_ptr<Bounce> bouncing; std::string lastKit; void bounceStart(NSDictionary *j); void bounceGo(); void kitStart(NSDictionary *j); void blender(NSDictionary *j); void bounceTick(); bool putBack(Bounce &z, const std::vector<Bounce::Out> &got); std::unique_ptr<Engine> shadow(Project &q, const std::set<int> &need, Bounce &job); static IrSpec roomOf(const HeadM &m); void tempo(double v, int except = -1);
  // link.mm: the music, for ChimeraMX and Blender
  LinkEar ear; int linked = 0; uint32_t linkN = 0; double linkAt = 0, roleAt = 0, saidAt = 0; std::string linkSaid; std::map<int, int> rolesNow; std::deque<LinkHeld> linkHeld; LinkHeld linkNow; int roleOf(int slot); void linkOpen(); void linkClose(); void linkTick(); NSDictionary *linkSong();
  // gear.mm: the devices in every track's chain. gear: this thread's record of them, by name tag, for their live numbers
  std::map<int, Device *> gear; int devNext = 0; NSArray *rackJson(const HeadM &m); void readRack(HeadM &m, id list); NSArray *devicesJson(); void devDo(std::shared_ptr<Client> who, NSDictionary *j, int h, HeadM *m); void rackTo(int slot, const HeadM &was, const HeadM &now); void wear(Head *h); void shed(Head *h); bool refused(Device *x); int newTag(); void tellRack(int slot, int except = -1); DevM devFrom(NSDictionary *d); void nameDevs(Project &p);
  // nodes.mm: the nodes on the board. replacing: a whole song is coming in, with its nodes where they belong
  bool nodesDue = false, nodesThere = false; void nodesTo(Engine &to, const Project &p); bool replacing = false; void carry(const Seats &was, Project &now); void aside(int slot); void nodeTick(); void nodeDo(std::shared_ptr<Client> who, NSDictionary *j); void tellNodes(int except = -1, int born = 0); std::vector<float> specOf; std::vector<int> bands; std::map<int, std::array<uint8_t, 24>> heard24; void listenTo();
  void frame(); void analyse(); int cur() const { return clampv(e->view.cur.load(), 0, std::max(0, (int)P.sec.size() - 1)); }
};
}  // namespace ch
