// The line between the interface and the engine: a tiny HTTP and WebSocket server on 127.0.0.1.
// Only this Mac can reach it, and only with the secret made up for this launch: a page in your browser that guesses the
// port is turned away, because it doesn't know the secret and its origin is wrong.
#pragma once
#import <Foundation/Foundation.h>
#include <atomic>
#include <condition_variable>
#include <deque>
#include <functional>
#include <memory>
#include <mutex>
#include <string>
#include <vector>

namespace ch {
struct Client {
  int fd = -1, id = 0, seen = 0, told = 0; double since = 0; std::mutex wm; std::atomic<bool> open{true}, ws{false}; std::atomic<int> link{0}; std::atomic<bool> film{false};        // link: it listens to the music (1), to the mix as sound (2), to every part (4). film: it draws a film (film.mm), and only gets what is meant for it alone
  ~Client(); bool frame(int op, const void *p, size_t n); size_t queued() const;
  // What is on its way to this window, in order. Its own thread sends it, so a window that stops reading holds up nobody else
  struct Out { int op; std::shared_ptr<const std::string> d; }; std::deque<Out> out; std::atomic<size_t> waiting{0}; std::mutex qm; std::condition_variable qc; void post(int op, std::shared_ptr<const std::string> d); void pump();
};
struct Server {
  int port = 0; std::string token, root, linkKey;
  std::function<void(std::shared_ptr<Client>, NSDictionary *)> json; std::function<void(std::shared_ptr<Client>, NSDictionary *, NSData *)> file; std::function<void(std::shared_ptr<Client>)> joined; std::function<void()> linkJoined;   // all on the main thread
  std::function<NSData *(const std::string &url, int d)> fetch;              // a sample's picture. On the connection's own thread
  void films(const std::string &key) { std::lock_guard<std::mutex> g(m); filmKey = key; } std::function<void(std::string &)> picture;          // the secret of the page that draws the film of now, and what it sends: one picture after the other. On the connection's own thread, so while that is busy with one the page can't get ahead
  std::function<void(int id)> parted;        // a window is gone. On the main thread
  bool start(int want);
  void text(const std::string &s, int except = -1); void seen();          // seen: tells each window how many of its changes the app has taken in, before a piece of the song goes out
  void text(Client &c, const std::string &s) { c.post(1, std::make_shared<const std::string>(s)); }
  void live(const void *p, size_t n);        // skips a client that is behind, so a slow window never holds up the rest
  int clients(); bool here(int id); int linkers(); void link(char what, const std::string &d, bool sure, int sound = 0);        // to whoever moves with the music (host/link.mm). sure: it may not be skipped
 private:
  std::string filmKey; bool draws(const std::string &q) { std::lock_guard<std::mutex> g(m); return !filmKey.empty() && ("&" + q + "&").find("&film=" + filmKey + "&") != std::string::npos; }
  int ls = -1; std::mutex m; std::vector<std::shared_ptr<Client>> all; int nextId = 1; void serve(std::shared_ptr<Client> c); void talk(std::shared_ptr<Client> c); void drop(int id); std::vector<std::shared_ptr<Client>> copy();
};
std::string randomToken();
}  // namespace ch
