// Small conversions between Foundation, JSON and the engine, shared by the host's files. Everything that comes from a window
// is checked here: a number is a finite number or the default, a string is a string or empty.
#pragma once
#import <Foundation/Foundation.h>
#include <string>
#include "../engine/engine.h"

namespace ch {
static inline double nowS() { return CFAbsoluteTimeGetCurrent(); }
static inline NSString *N(const std::string &s) { return [NSString stringWithUTF8String:s.c_str()] ?: @""; }
static inline std::string U(id s) { return [s isKindOfClass:NSString.class] ? [s UTF8String] : ""; }
static inline double D(id v, double d = 0) { return [v isKindOfClass:NSNumber.class] && std::isfinite([v doubleValue]) ? [v doubleValue] : d; }
static inline int I(id v, int d = 0) { return (int)clampv(D(v, d), -1e9, 1e9); }
static inline std::string J(id o) { NSData *d = [NSJSONSerialization isValidJSONObject:o] ? [NSJSONSerialization dataWithJSONObject:o options:0 error:nil] : nil; return d ? std::string((const char *)d.bytes, d.length) : "{}"; }
static inline Cmd cmd(CmdType t, int a = 0, int b = 0, int c = 0, float v = 0, int q = Q_BAR) { Cmd k; k.type = t; k.a = (int16_t)a; k.b = (int16_t)b; k.c = (int16_t)c; k.v = v; k.q = (int8_t)q; return k; }
static inline NSString *hex(uint64_t v) { return [NSString stringWithFormat:@"%llx", v]; } static inline uint64_t unhex(id s) { return [s isKindOfClass:NSString.class] ? strtoull([s UTF8String], nullptr, 16) : 0; }                // a number this long doesn't survive JSON as a number
static inline std::string cut(const std::string &s, size_t n) { if (s.size() <= n) return s; while (n > 0 && ((unsigned char)s[n] & 0xC0) == 0x80) n--; return s.substr(0, n); }       // at most n bytes, never half a character
static inline std::string safe(std::string s) { for (char &c : s) if (c == '/' || c == ':' || (unsigned char)c < 32) c = '-'; if (s.empty() || s[0] == '.') s = "Untitled"; return cut(s, 80); }
static inline std::string safeFile(std::string s) { for (char &c : s) if (c == '/' || (unsigned char)c < 32) c = '-'; while (!s.empty() && s[0] == '.') s.erase(0, 1); size_t p = s.rfind('.'); std::string e = p == std::string::npos ? "" : cut(s.substr(p), 12), b = cut(s.substr(0, p), 180); return (b.empty() ? "Sound" : b) + e; }      // a long name keeps its ending
static inline float at2(id v) { return (float)clampv(D(v, -1), -1e5, 1e5); }          // a place on the board
static inline NSArray *A(id a) { return [a isKindOfClass:NSArray.class] ? (NSArray *)a : @[]; }
static inline NSDictionary *O(id d) { return [d isKindOfClass:NSDictionary.class] ? (NSDictionary *)d : @{}; }
NSArray *letterJson(const Letter &l); Step stepFrom(NSArray *q, int o); Letter letterFrom(NSArray *a);
}  // namespace ch
