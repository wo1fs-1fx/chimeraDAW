// The clock that everything in the app waits by goes on evenly, whatever happens to the one on the wall.     clock
#include <mach/mach_time.h>
static double wall = 700000000; extern "C" double CFAbsoluteTimeGetCurrent(void) { return wall; }          // the one on the wall is ours here: we set it back, as the net does it, or somebody in the settings
#import "../host/util.h"
#include <cstdio>
using namespace ch;
int main() {
  int fails = 0; auto check = [&](bool ok, const char *what, double x) { printf("%s  clock: %s  (%.3f)\n", ok ? "pass" : "FAIL", what, x); fails += !ok; };
  const double a = nowS(); check(std::fabs(a - wall) < 1, "it begins with the time on the wall, for what is written down with it", a - wall); usleep(30000); const double b = nowS(); check(b - a > .02 && b - a < 1, "it goes on", b - a);
  wall -= 3600; const double c = nowS(); check(c >= b && c - b < 1, "the one on the wall is set back by an hour, and it goes on as before, or an evening of Endless would stand still for that hour", c - b);
  wall += 86400; const double d = nowS(); check(d >= c && d - c < 1, "and set forwards by a day, nothing jumps", d - c); usleep(20000); check(nowS() > d, "and it still goes on", nowS() - d);
  printf(fails ? "\n%d FAILED\n" : "\nall passed\n", fails); return fails != 0;
}
