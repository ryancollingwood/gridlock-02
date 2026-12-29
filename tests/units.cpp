// Checks of the lower layers alone: core, city, snapshot and net. They need no Mac, no OpenGL and no window, so any computer with clang can run them.
//
//   units core [seed]        maths, chance, text, time of day, events
//   units net [seed]         numbers as bytes, damaged packets, a connection that loses some, sockets on this computer
//   units snapshot [seed]    a moment between two others, and the tape of the replay
//   units roads              lanes and ways in both cities
//   units levels [seed]      the example level: round trip, thousands of damaged ones
//   units maps [seed]        map files, from map_test.inc
//   units shaping [seed]     maps that somebody draws, from shaping_test.inc
//   units solids [seed]      blocks with a leaning top, from solids_test.inc
//
// tests/units.sh builds this and runs all of it. The exit code is 0 when every check holds. The last three are scenes of tests/harness.cpp as well: a test file
// can be used here when it needs nothing above these layers.
#pragma STDC FP_CONTRACT OFF  // as in gridlock.cpp
#include "../src/core.h"
#include "../src/city.h"
#include "../src/snapshot.h"
#include "../src/net.h"

// Declared by the city, defined where tiles are drawn. No tile is made here.
struct TileArt {};
Tile::Tile() {}
Tile::~Tile() = default;

static int failures = 0;
static void check(bool ok, const std::string &what) {
  if (ok) return;
  if (++failures <= 20) printf("FAIL: %s\n", what.c_str());
}
static bool near(float a, float b, float by = 1e-4f) { return fabsf(a - b) <= by; }
static bool near(vec3 a, vec3 b, float by = 1e-4f) { return len(a - b) <= by; }

#include "units_core.inc"
#include "units_net.inc"
#include "units_snapshot.inc"
#include "units_city.inc"
#include "map_test.inc"
#include "shaping_test.inc"
#include "solids_test.inc"

int main(int c, char **v) {
#ifdef _WIN32
  setvbuf(stdout, nullptr, _IONBF, 0);  // the Windows CRT rejects line buffering, as in harness.cpp
#else
  setvbuf(stdout, nullptr, _IOLBF, 0);
#endif
  const std::string mode = c > 1 ? v[1] : "";
  const int seed = c > 2 ? atoi(v[2]) : 1;
  if (mode == "core")
    testCore(seed);
  else if (mode == "net")
    testNet(seed);
  else if (mode == "snapshot")
    testSnapshot(seed);
  else if (mode == "roads")
    testRoads();
  else if (mode == "levels")
    testLevelFile(seed);
  else if (mode == "maps")
    testMaps(seed, 4000);
  else if (mode == "shaping")
    testShaping(seed);
  else if (mode == "solids")
    testSolids(seed);
  else {
    fprintf(stderr, "usage: units core|net|snapshot|roads|levels|maps|shaping|solids [seed]\n");
    return 2;
  }
  printf("%s: %s\n", mode.c_str(), failures ? fmt("%d checks FAILED", failures).c_str() : "ok");
  return failures ? 1 : 0;
}
