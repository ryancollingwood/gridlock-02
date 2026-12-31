// Checks and changes map files from a script, with the same code as the game, and without a window. From the project folder, on any system:
//   clang++ -std=c++17 -O2 -Isrc tools/mapedit.cpp -o build/mapedit
// docs/MAP_STEPS.md says what it can do, and what the lines of a list of steps are.
#include "city.h"

#include <cstdio>
#include <fstream>
#include <iterator>

static int fail(const std::string &s) { return fprintf(stderr, "mapedit: %s\n", s.c_str()), 1; }
static bool load(const std::string &file, std::string &s, std::string &why) {
  std::ifstream f(file, std::ios::binary);
  if (!f) return why = file + ": cannot be read", false;
  s.assign(std::istreambuf_iterator<char>(f), {});
  return f.bad() ? (why = file + ": cannot be read", false) : true;
}
static bool save(const std::string &file, const std::string &s, std::string &why) {
  std::ofstream f(file, std::ios::binary);
  f.write(s.data(), (std::streamsize)s.size()), f.close();
  return f ? true : (why = file + ": cannot be written", false);
}
static bool open(const std::string &file, CellMap &m, std::string &why) {
  std::string s;
  if (!load(file, s, why)) return false;
  if (s.size() > (size_t)MapFile::SIZE) return why = file + ": it is larger than a map can be", false;
  return MapFile::read(s, m, why) ? true : (why = file + ": " + why, false);
}
static bool number(const char *s, float &v) {
  char *e = nullptr;
  v = strtof(s, &e);
  return *s && !*e && fabsf(v) < 4000;
}
static std::string named(int n, char **v, int at, const char *usual) {
  std::string s = n > at ? v[at] : usual;
  for (char &c : s) c = (char)toupper((unsigned char)c);
  return s;
}

static int check(char **v) {
  CellMap m;
  std::string why;
  if (!open(v[2], m, why)) return fail(why);
  size_t blocks = 0;
  for (const CellMap::Columns *c : {&m.stand, &m.thin})
    for (const CellMap::Run &r : c->run) blocks += (size_t)(r.b - r.a);
  printf("%s: %d x %d m from x %d, z %d, y %g; land from %.1f to %.1f m; %d roads, %d houses, %d trees, %d blocks (0.5 m)\n", m.name.c_str(), m.GX, m.GZ, m.X0,
         m.Z0, m.Y0, *std::min_element(m.y.begin(), m.y.end()), *std::max_element(m.y.begin(), m.y.end()), (int)m.road.size(), (int)m.house.size(),
         (int)std::count_if(m.tree.begin(), m.tree.end(), [](const CellMap::Tree &t) { return !t.gone(); }), (int)blocks);
  return 0;
}
// The structure at a point, as a file for the folder `parts`.
static int parts(int n, char **v) {
  CellMap m;
  std::string why;
  vec3 p;
  if (!open(v[2], m, why)) return fail(why);
  if (!number(v[3], p.x) || !number(v[4], p.y) || !number(v[5], p.z)) return fail("X, Y and Z have to be numbers");
  const Structure s = Structure::at(m, p);
  if (!s.kind) return fail("nothing out of blocks stands there");
  BlockPart b;
  BlockPart::Origin o{0, 0, 0};
  if (const char *no = BlockPart::take(m, s, b, o)) return fail(no);
  const std::string name = named(n, v, 7, "PART 1");
  if (!KeptFile::named(name)) return fail("that is no name for a part: up to 32 letters, digits, spaces and '-.,!&");
  if (b.zip().size() > (size_t)BlockPart::ZIP) return fail("it is too large to be kept");
  if (!save(v[6], KeptFile::write(name, b), why)) return fail(why);
  return printf("%s: %d x %d x %.1f m, %d blocks (0.5 m); its first cell at %d %d, height %g\n", name.c_str(), b.w, b.d, b.high() * .5f, (int)b.blocks(), m.X0 + o.x,
                m.Z0 + o.z, m.Y0 + o.lo * .5f), 0;
}
// A rectangle of land, as a file for the folder `land`.
static int land(int n, char **v) {
  CellMap m;
  std::string why;
  float q[4];
  if (!open(v[2], m, why)) return fail(why);
  for (int i = 0; i < 4; i++)
    if (!number(v[3 + i], q[i])) return fail("X, Z, WIDE and DEEP have to be numbers");
  LandPart l;
  int at = 0;
  const int i = m.cx(q[0]), j = m.cz(q[1]);
  if (const char *no = LandPart::take(m, {i, j, i + (int)q[2] - 1, j + (int)q[3] - 1}, l, at)) return fail(no);
  const std::string name = named(n, v, 8, "LAND 1");
  if (!KeptFile::named(name)) return fail("that is no name for a part: up to 32 letters, digits, spaces and '-.,!&");
  if (l.zip().size() > (size_t)LandPart::ZIP) return fail("it is too large to be kept");
  if (!save(v[7], KeptFile::write(name, l), why)) return fail(why);
  return printf("%s: %d x %d m; its edge at %.2f m, from %.2f m below that to %.2f m above\n", name.c_str(), l.w, l.d, at / 32.f,
                -*std::min_element(l.h.begin(), l.h.end()) / 32.f, *std::max_element(l.h.begin(), l.h.end()) / 32.f), 0;
}
// Either all steps are done or no file is written.
static int apply(char **v) {
  CellMap m, back;
  std::string why, steps;
  if (!open(v[2], m, why) || !load(v[3], steps, why)) return fail(why);
  const std::string list = v[3], dir = list.find_last_of("/\\") == std::string::npos ? "" : list.substr(0, list.find_last_of("/\\") + 1);
  MapScript s;
  auto part = [&](const std::string &file, std::string &bytes, std::string &no) { return load(file[0] == '/' ? file : dir + file, bytes, no); };  // beside the list
  if (!s.run(m, steps, part, why)) return fail(fmt("%s, line %d: %s", v[3], s.line, why.c_str()));
  const std::string out = MapFile::write(m);
  if (out.size() > (size_t)MapFile::SIZE) return fail("the map would be larger than a map can be");
  if (!MapFile::read(out, back, why)) return fail("the map would not be in order: " + why);
  if (!save(v[4], out, why)) return fail(why);
  return printf("%s: %d steps, %d bytes\n", v[4], s.done, (int)out.size()), 0;
}

int main(int n, char **v) {
  const std::string what = n > 1 ? v[1] : "";
  if (what == "check" && n == 3) return check(v);
  if (what == "parts" && (n == 7 || n == 8)) return parts(n, v);
  if (what == "land" && (n == 8 || n == 9)) return land(n, v);
  if (what == "apply" && n == 5) return apply(v);
  fprintf(stderr, "mapedit check MAP                                 reads a map as the game does, and says what is wrong with it\n"
                  "mapedit parts MAP X Y Z OUT.part [NAME]           takes the structure at that point out of a map, for the folder `parts`\n"
                  "mapedit land MAP X Z WIDE DEEP OUT.land [NAME]    takes a rectangle of land, for the folder `land`\n"
                  "mapedit apply MAP STEPS OUT.map                   carries out a list of steps, one in a line: see docs/MAP_STEPS.md\n");
  return 2;
}
