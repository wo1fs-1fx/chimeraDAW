#import "server.h"
#import <CommonCrypto/CommonDigest.h>
#import <Security/Security.h>
#include <arpa/inet.h>
#include <netinet/tcp.h>
#include <sys/socket.h>
#include <thread>
#include <unistd.h>

namespace ch {
std::string randomToken() { uint8_t b[18]; if (SecRandomCopyBytes(kSecRandomDefault, sizeof b, b)) arc4random_buf(b, sizeof b); static const char *H = "0123456789abcdef"; std::string s; for (uint8_t x : b) { s += H[x >> 4]; s += H[x & 15]; } return s; }
static bool sendAll(int fd, const void *p, size_t n) { const char *c = (const char *)p; while (n) { ssize_t k = send(fd, c, n, 0); if (k <= 0) { if (k < 0 && errno == EINTR) continue; return false; } c += k; n -= (size_t)k; } return true; }
static bool readAll(int fd, void *p, size_t n) { char *c = (char *)p; while (n) { ssize_t k = recv(fd, c, n, 0); if (k <= 0) { if (k < 0 && errno == EINTR) continue; return false; } c += k; n -= (size_t)k; } return true; }
Client::~Client() { if (fd >= 0) close(fd); }
size_t Client::queued() const { int n = 0; socklen_t l = sizeof n; return getsockopt(fd, SOL_SOCKET, SO_NWRITE, &n, &l) ? 0 : (size_t)n; }
bool Client::frame(int op, const void *p, size_t n) {
  if (!open) return false; uint8_t h[10]; size_t k = 2; h[0] = (uint8_t)(0x80 | op); if (n < 126) h[1] = (uint8_t)n; else if (n < 65536) { h[1] = 126; h[2] = (uint8_t)(n >> 8); h[3] = (uint8_t)n; k = 4; } else { h[1] = 127; for (int i = 0; i < 8; i++) h[2 + i] = (uint8_t)((uint64_t)n >> (56 - 8 * i)); k = 10; }
  std::lock_guard<std::mutex> g(wm); if (!sendAll(fd, h, k) || !sendAll(fd, p, n)) { open = false; shutdown(fd, SHUT_RDWR); return false; } return true;
}
void Client::post(int op, std::shared_ptr<const std::string> d) {
  std::lock_guard<std::mutex> g(qm); if (!open) return; if (op == 2 && waiting > 0) return; if (waiting + d->size() > (96u << 20)) { open = false; shutdown(fd, SHUT_RDWR); qc.notify_all(); return; } waiting += d->size(); out.push_back({op, std::move(d)}); qc.notify_one();            // a picture is skipped while anything waits. One that is 96 MB behind is gone, and will connect again
}
void Client::pump() { while (open) { Out o; { std::unique_lock<std::mutex> g(qm); qc.wait_for(g, std::chrono::seconds(1), [this] { return !out.empty() || !open; }); if (!open) return; if (out.empty()) continue; o = out.front(); out.pop_front(); } bool ok = o.op < 0 ? sendAll(fd, o.d->data(), o.d->size()) : frame(o.op, o.d->data(), o.d->size()); if (!ok) { open = false; shutdown(fd, SHUT_RDWR); } { std::lock_guard<std::mutex> g(qm); waiting -= o.d->size(); } if (!ok) return; } }
std::vector<std::shared_ptr<Client>> Server::copy() { std::lock_guard<std::mutex> g(m); return all; }
int Server::clients() { std::lock_guard<std::mutex> g(m); int n = 0; for (auto &c : all) n += c->ws && c->open; return n; }
void Server::text(const std::string &s, int except) { std::shared_ptr<const std::string> d; for (auto &c : copy()) if (c->ws && c->id != except) { if (!d) d = std::make_shared<const std::string>(s); c->post(1, d); } }
void Server::seen() { for (auto &c : copy()) if (c->ws && c->told != c->seen) { c->told = c->seen; text(*c, "{\"t\":\"at\",\"n\":" + std::to_string(c->seen) + "}"); } }
void Server::live(const void *p, size_t n) { std::shared_ptr<const std::string> d; for (auto &c : copy()) if (c->ws && c->queued() < 262144) { if (!d) d = std::make_shared<const std::string>((const char *)p, n); c->post(2, d); } }
void Server::drop(int id) { std::lock_guard<std::mutex> g(m); for (size_t i = 0; i < all.size(); i++) if (all[i]->id == id) { all.erase(all.begin() + (long)i); break; } }

int Server::linkers() { std::lock_guard<std::mutex> g(m); int n = 0; for (auto &c : all) n += c->link && c->open; return n; }
void Server::link(char what, const std::string &d, bool sure, int sound) { std::shared_ptr<const std::string> o; for (auto &c : copy()) if (c->link && (!sound || (c->link & sound * 2)) && (sure || (c->queued() < 262144 && c->waiting < 1u << 20))) { if (!o) { std::string z(5, 0); z[0] = what; const uint32_t n = (uint32_t)d.size(); std::memcpy(&z[1], &n, 4); o = std::make_shared<const std::string>(z + d); } c->post(-1, o); } }

bool Server::start(int want) {
  ls = socket(AF_INET, SOCK_STREAM, 0); int on = 1; setsockopt(ls, SOL_SOCKET, SO_REUSEADDR, &on, sizeof on); sockaddr_in a = {}; a.sin_family = AF_INET; a.sin_addr.s_addr = htonl(INADDR_LOOPBACK); a.sin_port = htons((uint16_t)want);
  if (bind(ls, (sockaddr *)&a, sizeof a) && want) { a.sin_port = 0; if (bind(ls, (sockaddr *)&a, sizeof a)) return false; } socklen_t l = sizeof a; getsockname(ls, (sockaddr *)&a, &l); port = ntohs(a.sin_port); if (listen(ls, 16)) return false; if (token.empty()) token = randomToken();
  std::thread([this] { pthread_setname_np("chimera.door"); for (;;) { int fd = accept(ls, nullptr, nullptr); if (fd < 0) { if (errno == EINTR || errno == ECONNABORTED) continue; usleep(50000); continue; } int on = 1; setsockopt(fd, SOL_SOCKET, SO_NOSIGPIPE, &on, sizeof on); setsockopt(fd, IPPROTO_TCP, TCP_NODELAY, &on, sizeof on); int buf = 1 << 20; setsockopt(fd, SOL_SOCKET, SO_SNDBUF, &buf, sizeof buf); timeval tv = {20, 0}, rt = {5, 0}; setsockopt(fd, SOL_SOCKET, SO_SNDTIMEO, &tv, sizeof tv); setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &rt, sizeof rt);          // five seconds to say what it wants; a window, once it is one, may be quiet for as long as it likes
      auto c = std::make_shared<Client>(); c->fd = fd; { std::lock_guard<std::mutex> g(m); if (all.size() > 256) continue; c->id = nextId++; all.push_back(c); } std::thread([this, c] { @autoreleasepool { serve(c); } c->open = false; drop(c->id); }).detach(); } }).detach(); return true;
}
static std::string lower(std::string s) { for (char &c : s) c = (char)tolower(c); return s; }
static std::string header(const std::string &h, const char *name) { std::string l = lower(h), k = std::string("\r\n") + name + ":"; size_t p = l.find(k); if (p == std::string::npos) return ""; p += k.size(); size_t e = h.find("\r\n", p); std::string v = h.substr(p, e - p); while (!v.empty() && v[0] == ' ') v.erase(0, 1); return v; }
void Server::serve(std::shared_ptr<Client> c) {
  std::string h; char b; while (h.size() < 16384) { if (recv(c->fd, &b, 1, 0) != 1) return; h += b; if (h.size() >= 4 && !h.compare(h.size() - 4, 4, "\r\n\r\n")) break; }
  auto reply = [&](const char *st, const std::string &type, const void *p, size_t n) { std::string r = std::string("HTTP/1.1 ") + st + "\r\nContent-Type: " + type + "\r\nContent-Length: " + std::to_string(n) + "\r\nCache-Control: no-store\r\nX-Content-Type-Options: nosniff\r\nReferrer-Policy: no-referrer\r\nContent-Security-Policy: default-src 'self'; connect-src 'self' ws://127.0.0.1:* ws://localhost:*; style-src 'self' 'unsafe-inline'; img-src 'self' data: blob:\r\nConnection: close\r\n\r\n"; sendAll(c->fd, r.data(), r.size()); sendAll(c->fd, p, n); };
  std::string host = header(h, "host"), a1 = "127.0.0.1:" + std::to_string(port), a2 = "localhost:" + std::to_string(port); if (h.compare(0, 4, "GET ") || (host != a1 && host != a2)) return reply("403 Forbidden", "text/plain", "no", 2);
  size_t e = h.find(' ', 4); std::string url = h.substr(4, e == std::string::npos ? 0 : e - 4), q; size_t qm = url.find('?'); if (qm != std::string::npos) { q = url.substr(qm + 1); url.resize(qm); } bool knows = ("&" + q + "&").find("&k=" + token + "&") != std::string::npos;
  if (url == "/ws") {
    std::string origin = header(h, "origin"), key = header(h, "sec-websocket-key"); if (!knows || key.empty() || (origin != "http://" + a1 && origin != "http://" + a2)) return reply("403 Forbidden", "text/plain", "no", 2); key += "258EAFA5-E914-47DA-95CA-C5AB0DC85B11"; uint8_t d[20]; CC_SHA1(key.data(), (CC_LONG)key.size(), d); NSString *ac = [[NSData dataWithBytes:d length:20] base64EncodedStringWithOptions:0];
    std::string r = std::string("HTTP/1.1 101 Switching Protocols\r\nUpgrade: websocket\r\nConnection: Upgrade\r\nSec-WebSocket-Accept: ") + ac.UTF8String + "\r\n\r\n"; if (!sendAll(c->fd, r.data(), r.size())) return; timeval no = {0, 0}; setsockopt(c->fd, SOL_SOCKET, SO_RCVTIMEO, &no, sizeof no); c->ws = true; std::thread([c] { pthread_setname_np("chimera.window"); c->pump(); }).detach(); dispatch_async(dispatch_get_main_queue(), ^{ if (joined) joined(c); }); return talk(c);
  }
  if (url == "/link") {                      // the music as it goes by, for ChimeraMX and Blender. It has a key of its own, which opens nothing else
    if (linkKey.empty() || ("&" + q + "&").find("&k=" + linkKey + "&") == std::string::npos || !header(h, "origin").empty()) return reply("403 Forbidden", "text/plain", "no", 2); const std::string r = "HTTP/1.1 200 OK\r\nContent-Type: application/x-chimera-link\r\nCache-Control: no-store\r\nX-Content-Type-Options: nosniff\r\nConnection: close\r\n\r\n"; if (!sendAll(c->fd, r.data(), r.size())) return; timeval no = {0, 0}; setsockopt(c->fd, SOL_SOCKET, SO_RCVTIMEO, &no, sizeof no);
    c->link = 1 | (q.find("mix") != std::string::npos ? 2 : 0) | (q.find("parts") != std::string::npos ? 4 : 0); dispatch_async(dispatch_get_main_queue(), ^{ if (linkJoined) linkJoined(); }); std::thread([c] { pthread_setname_np("chimera.link"); c->pump(); }).detach(); char z[256]; while (c->open && recv(c->fd, z, sizeof z, 0) > 0) {} c->open = false; c->qc.notify_all(); return;
  }
  if (url == "/tables") { if (!knows) return reply("403 Forbidden", "text/plain", "no", 2); NSData *d = fetch ? fetch(url, 0) : nil; return d ? reply("200 OK", "application/octet-stream", d.bytes, d.length) : reply("404 Not Found", "text/plain", "no", 2); }
  if (url.rfind("/wave/", 0) == 0 || url.rfind("/tint/", 0) == 0) { if (!knows) return reply("403 Forbidden", "text/plain", "no", 2); for (size_t i = 6; i < url.size(); i++) if (!isxdigit((unsigned char)url[i])) return reply("404 Not Found", "text/plain", "no", 2); size_t p = ("&" + q).find("&d="); int d = p == std::string::npos ? 256 : atoi(q.c_str() + p + 2); NSData *f = fetch ? fetch(url, std::max(1, d)) : nil; if (!f) return reply("404 Not Found", "text/plain", "no", 2); return reply("200 OK", "application/octet-stream", f.bytes, f.length); }
  if (url == "/") { if (!knows) return reply("403 Forbidden", "text/plain", "Open Chimera DAW from its own window.", 37); url = "/index.html"; } for (char ch : url) if (!isalnum((unsigned char)ch) && !strchr("/._-@", ch)) return reply("404 Not Found", "text/plain", "no", 2); if (url.find("..") != std::string::npos) return reply("404 Not Found", "text/plain", "no", 2);
  NSString *p = [NSString stringWithUTF8String:(root + url).c_str()]; NSData *f = [NSData dataWithContentsOfFile:p]; if (!f) return reply("404 Not Found", "text/plain", "no", 2); NSString *x = p.pathExtension; NSDictionary *T = @{@"html": @"text/html; charset=utf-8", @"js": @"text/javascript; charset=utf-8", @"css": @"text/css; charset=utf-8", @"png": @"image/png", @"webp": @"image/webp", @"svg": @"image/svg+xml", @"woff": @"font/woff", @"ttf": @"font/ttf", @"json": @"application/json"}; reply("200 OK", [(T[x] ?: @"application/octet-stream") UTF8String], f.bytes, f.length);
}
// How deep the brackets go: the JSON reader climbs down one step of its stack for each
static bool shallow(const std::string &s) { int d = 0; bool q = false; for (size_t i = 0; i < s.size(); i++) { char c = s[i]; if (q) { if (c == '\\') i++; else if (c == '"') q = false; } else if (c == '"') q = true; else if (c == '[' || c == '{') { if (++d > 64) return false; } else if (c == ']' || c == '}') d--; } return true; }
void Server::talk(std::shared_ptr<Client> c) {
  std::string msg; int kind = 0; NSDictionary *__block pending = nil;
  while (c->open) { @autoreleasepool {
    uint8_t h[2]; if (!readAll(c->fd, h, 2)) return; bool fin = h[0] & 0x80, mask = h[1] & 0x80; int op = h[0] & 15; uint64_t n = h[1] & 127; if (n == 126) { uint8_t x[2]; if (!readAll(c->fd, x, 2)) return; n = x[0] << 8 | x[1]; } else if (n == 127) { uint8_t x[8]; if (!readAll(c->fd, x, 8)) return; n = 0; for (uint8_t v : x) n = n << 8 | v; }
    if (!mask || n > (200u << 20) || msg.size() + n > (200u << 20)) return; uint8_t k[4]; if (!readAll(c->fd, k, 4)) return; size_t at = op < 8 ? msg.size() : 0; std::string ctl; std::string &to = op < 8 ? msg : ctl; to.resize(at + n); if (n && !readAll(c->fd, &to[at], n)) return; for (uint64_t i = 0; i < n; i++) to[at + i] ^= (char)k[i & 3];
    if (op == 8) { c->frame(8, "", 0); c->open = false; c->qc.notify_all(); return; } if (op == 9) { c->frame(10, ctl.data(), ctl.size()); continue; } if (op >= 8) continue; if (op) kind = op; if (!fin) continue; const bool sane = kind != 1 || shallow(msg); NSData *d = [NSData dataWithBytes:msg.data() length:msg.size()]; msg.clear(); if (!sane) continue;
    if (kind == 1) { id j = d.length < (4u << 20) ? [NSJSONSerialization JSONObjectWithData:d options:0 error:nil] : nil; if (![j isKindOfClass:NSDictionary.class]) continue; if ([j[@"c"] isEqual:@"upload"]) pending = j; else dispatch_async(dispatch_get_main_queue(), ^{ if (json) json(c, j); }); }
    else if (kind == 2 && pending) { NSDictionary *p = pending; pending = nil; dispatch_async(dispatch_get_main_queue(), ^{ if (file) file(c, p, d); }); }
  } }
}
}  // namespace ch
