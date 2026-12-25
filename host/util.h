// Small conversions between Foundation, JSON and the engine, shared by the host's files. Everything that comes from a window
// is checked here: a number is a finite number or the default, a string is a string or empty.
#pragma once
#import <Foundation/Foundation.h>
#include <string>
#include "../engine/engine.h"

namespace ch {
inline double nowS() { static const double from = CFAbsoluteTimeGetCurrent() - 1e-9 * (double)clock_gettime_nsec_np(CLOCK_MONOTONIC_RAW); return from + 1e-9 * (double)clock_gettime_nsec_np(CLOCK_MONOTONIC_RAW); }          // the time by which everything here waits: the clock on the wall when the app was opened, and from then on it only goes forwards, also through sleep. The one on the wall can be set back, by hand or by the net, and an evening would stand still until it is as late again
static inline NSString *N(const std::string &s) { return [NSString stringWithUTF8String:s.c_str()] ?: @""; }
static inline std::string U(id s) { return [s isKindOfClass:NSString.class] ? [s UTF8String] : ""; }
static inline double D(id v, double d = 0) { return [v isKindOfClass:NSNumber.class] && std::isfinite((float)[v doubleValue]) ? [v doubleValue] : d; }          // one that no float can hold is none: it would be written as infinity, and that is not JSON
static inline int I(id v, int d = 0) { return (int)clampv(D(v, d), -1e9, 1e9); }
static inline id tame(id o) { if ([o isKindOfClass:NSNumber.class]) return std::isfinite([o doubleValue]) ? o : @0; if ([o isKindOfClass:NSArray.class]) { NSMutableArray *a = [NSMutableArray new]; for (id x in (NSArray *)o) [a addObject:tame(x)]; return a; } if ([o isKindOfClass:NSDictionary.class]) { NSMutableDictionary *d = [NSMutableDictionary new]; [(NSDictionary *)o enumerateKeysAndObjectsUsingBlock:^(id k, id x, BOOL *) { d[k] = tame(x); }]; return d; } return o; }          // the same with 0 for every number that JSON has no word for
static inline std::string J(id o) { NSData *d = [NSJSONSerialization isValidJSONObject:o] || [NSJSONSerialization isValidJSONObject:(o = tame(o))] /* one infinity in it, and the page would get nothing at all of a whole song */ ? [NSJSONSerialization dataWithJSONObject:o options:0 error:nil] : nil; return d ? std::string((const char *)d.bytes, d.length) : "{}"; }
static inline Cmd cmd(CmdType t, int a = 0, int b = 0, int c = 0, float v = 0, int q = Q_BAR) { Cmd k; k.type = t; k.a = (int16_t)a; k.b = (int16_t)b; k.c = (int16_t)c; k.v = v; k.q = (int8_t)q; return k; }
static inline NSString *hex(uint64_t v) { return [NSString stringWithFormat:@"%llx", v]; } static inline uint64_t unhex(id s) { return [s isKindOfClass:NSString.class] ? strtoull([s UTF8String], nullptr, 16) : 0; }                // a number this long doesn't survive JSON as a number
static inline std::string cut(const std::string &s, size_t n) { if (s.size() <= n) return s; while (n > 0 && ((unsigned char)s[n] & 0xC0) == 0x80) n--; return s.substr(0, n); }       // at most n bytes, never half a character
static inline std::string safe(std::string s) { for (char &c : s) if (c == '/' || c == ':' || (unsigned char)c < 32) c = '-'; if (s.empty() || s[0] == '.') s = "Untitled"; return cut(s, 80); }
// The same for a title, or for a file that is called after one (rest: what comes behind it). If the song has a long name, its own name gives way: which remix it is, which version and how fast stay at the end
static inline std::string fitted(const std::string &title, const std::string &rest = "") {
  const std::string t = title.size() > 80 ? title : safe(title); if (t.size() + rest.size() <= 80) return safe(t + rest); size_t z = t.rfind(" ("); if (z == std::string::npos || t.size() - z > 48) z = t.back() == ']' ? t.rfind(" [") : std::string::npos; if (z == std::string::npos || t.size() - z > 48) z = t.size();
  const std::string end = cut(t.substr(z) + rest, 76); std::string own = cut(t.substr(0, z), 80 - end.size()); for (size_t n = 1; n && !own.empty();) { n = own.back() == ' ' || own.back() == ',' ? 1 : own.ends_with("×") ? 2 : 0; own.resize(own.size() - n); } return safe(own + end);
}
static inline std::string safeFile(std::string s) { for (char &c : s) if (c == '/' || (unsigned char)c < 32) c = '-'; while (!s.empty() && s[0] == '.') s.erase(0, 1); size_t p = s.rfind('.'); std::string e = p == std::string::npos ? "" : cut(s.substr(p), 12), b = cut(s.substr(0, p), 180); return (b.empty() ? "Sound" : b) + e; }      // a long name keeps its ending
static inline float at2(id v) { return (float)clampv(D(v, -1), -1e5, 1e5); }          // a place on the board
static inline NSArray *A(id a) { return [a isKindOfClass:NSArray.class] ? (NSArray *)a : @[]; }
static inline NSDictionary *O(id d) { return [d isKindOfClass:NSDictionary.class] ? (NSDictionary *)d : @{}; }
static inline std::string few(double v) { char s[32]; std::snprintf(s, sizeof s, "%.1f", v); std::string q = s; if (q.ends_with(".0")) q.resize(q.size() - 2); return q; }          // one figure behind the point, and none if that is a zero
static inline std::string safeName(const std::string &s) { std::string q = safeFile(s + "."); if (q.back() != '.') return ""; q.pop_back(); return q; }          // a name that has no ending: a point in it is only a point
NSArray *letterJson(const Letter &l); Step stepFrom(NSArray *q, int o); Letter letterFrom(NSArray *a);
}  // namespace ch
