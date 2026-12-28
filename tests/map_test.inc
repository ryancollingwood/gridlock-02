// ---- map files ----------------------------------------------------------------
// Melbourne written to a file and read again, which is what every scene can be played on: MAP=1 in the environment, see main.
static void sameMap(const CellMap &a, const CellMap &b, const std::string &what) {
  auto bytes = [&](const auto &x, const auto &y, const char *n) {
    check(x.size() == y.size() && (x.empty() || !memcmp(x.data(), y.data(), x.size() * sizeof x[0])), what + ": the same " + n);
  };
  check(a.id == b.id && a.name == b.name && a.next == b.next, what + ": the same name and numbers");
  check(a.X0 == b.X0 && a.Z0 == b.Z0 && a.Y0 == b.Y0 && a.GX == b.GX && a.GZ == b.GZ && a.H2 == b.H2, what + ": the same grid");
  check(a.bx == b.bx && a.bz == b.bz && a.bw == b.bw && a.bh == b.bh, what + ": the same decks");
  bytes(a.y, b.y, "heights");
  bytes(a.dy, b.dy, "heights of decks");
  bytes(a.flag, b.flag, "cover");
  bytes(a.over, b.over, "cover of decks");
  bytes(a.base, b.base, "land without its roads");
  bytes(a.under, b.under, "cover without its roads");
  bytes(a.deckBase.dy, b.deckBase.dy, "heights of decks without its roads");
  bytes(a.deckBase.over, b.deckBase.over, "cover of decks without its roads");
  bytes(a.packPool(), b.packPool(), "heights of water");
  bytes(a.packBlend(), b.packBlend(), "looks of edges");
  const CellMap::Decks &p = a.deckBase, &q = b.deckBase;
  check(a.made == b.made && p.bx == q.bx && p.bz == q.bz && p.bw == q.bw && p.bh == q.bh, what + ": the same beginnings");
  auto made = [&](const auto &x, const auto &y, const char *n) {
    bool same = x.size() == y.size();
    for (size_t i = 0; same && i < x.size(); i++) same = x[i].made == y[i].made;
    check(same, what + ": the same " + n + " are drawn");
  };
  made(a.road, b.road, "roads"), made(a.house, b.house, "houses"), made(a.place.trail, b.place.trail, "paths");
  bytes(a.tree, b.tree, "trees");
  bytes(a.box, b.box, "houses around it");
  for (int k = 0; k < 2; k++) {
    const auto &x = k ? a.thin : a.stand, &y = k ? b.thin : b.stand;
    bytes(x.first, y.first, "columns");
    bool same = x.run.size() == y.run.size();  // there is a gap in a Run, so not byte by byte
    for (size_t i = 0; same && i < x.run.size(); i++) same = x.run[i].a == y.run[i].a && x.run[i].b == y.run[i].b && x.run[i].m == y.run[i].m;
    check(same, what + ": the same things on the land");
  }
  check(MapFile::text(a) == MapFile::text(b), what + ": the same roads, houses and places");
}
static std::unique_ptr<CellMap> writtenAndRead() {
  CellMap m = copyOfMap();
  m.id = 0x6f1c09a2b7e4d385ull;
  const std::string s = MapFile::write(m);
  auto o = std::make_unique<CellMap>();
  std::string why;
  check(MapFile::read(s, *o, why), "Melbourne can be read again: " + why);
  sameMap(m, *o, "Melbourne from a file");
  check(MapFile::write(*o) == s, "it is written the same way again");
  if (const char *f = getenv("MAP_OUT"))  // to look at with something else
    if (FILE *q = fopen(f, "wb")) fwrite(s.data(), 1, s.size(), q), fclose(q);
  return o;
}
#ifdef GRIDLOCK_LEVEL_MAPS
// A map as the menu begins it, by way of its file. SIZE: its side in metres.
static void freshFromFile() {
  const char *const size = getenv("SIZE");
  auto o = std::make_unique<CellMap>();
  std::string why;
  check(MapFile::read(MapFile::write(freshMap(0x5e1f, "NEW TOWN", size ? atoi(size) : 512)), *o, why), "a fresh map can be read: " + why);
  useMap(OWN_MAP, std::move(o));
}
// A copy of Melbourne, as the menu makes it, by way of its file.
static void copyFromFile() {
  CellMap m = copyOfMelbourne();
  m.id = 0xc0b1, m.name = "A COPY";
  auto o = std::make_unique<CellMap>();
  std::string why;
  check(MapFile::read(MapFile::write(m), *o, why), "a copy of Melbourne can be read: " + why);
  useMap(OWN_MAP, std::move(o));
}
#endif
// 128 x 128 m around a crossing, with something of every kind: small, so that it can be damaged thousands of times.
static CellMap smallMap(const CellMap &a) {
  const int N = 128, i0 = 600, j0 = 920;  // Princes Bridge
  CellMap m;
  m.id = 0x1234, m.name = "SMALL TOWN", m.GX = m.GZ = N, m.H2 = a.H2, m.X0 = a.X0 + i0, m.Z0 = a.Z0 + j0, m.Y0 = a.Y0;
  m.bx = 20, m.bz = 10, m.bw = 60, m.bh = 60;
  for (int j = 0; j < N; j++)
    for (int i = 0; i < N; i++) {
      const size_t c = (size_t)(j + j0) * a.GX + i + i0;
      m.y.push_back(a.y[c]);
      m.flag.push_back(a.flag[c]);
    }
  for (int j = m.bz; j < m.bz + m.bh; j++)
    for (int i = m.bx; i < m.bx + m.bw; i++) {
      const bool deck = a.deckAt(i + i0, j + j0);
      m.over.push_back(deck ? (uint8_t)a.deckCover(i + i0, j + j0) : 0);
      m.dy.push_back(deck ? a.deckY(i + i0, j + j0) : 0);
    }
  check(std::count(m.over.begin(), m.over.end(), 0) < (int)m.over.size(), "the small map has a bridge");
  m.rimDeck();
  for (int k = 0; k < 2; k++) {
    const auto &from = k ? a.thin : a.stand;
    auto &to = k ? m.thin : m.stand;
    for (int j = 0; j < N; j++)
      for (int i = 0; i < N; i++) {
        const size_t c = (size_t)(j + j0) * a.GX + i + i0;
        to.first.push_back((uint32_t)to.run.size());
        to.run.insert(to.run.end(), from.run.begin() + from.first[c], from.run.begin() + from.first[c + 1]);
      }
    to.first.push_back((uint32_t)to.run.size());
    check(!to.run.empty(), "the small map has something on its land");
  }
  for (int i = 0; i < 20; i++) m.tree.push_back({m.X0 + (i * 51 % 1280) * .1f, m.Z0 + (i * 77 % 1280) * .1f, (50 + i) * .1f, 20 * .1f});
  m.box.assign(a.box.begin(), a.box.begin() + 5);
  const float x = (float)m.X0, z = (float)m.Z0;
  auto node = [&](int id, float u, float v) { m.node.push_back({id, x + u, 8, z + v, true}); };
  node(3, 20, 20), node(4, 100, 20), node(9, 100, 100), node(10, 20, 100);  // numbers with gaps, as after something has been removed
  auto road = [&](int id, const char *name, int p, int q, int kind, int tram, float hw) {
    const MapNode &u = m.node[(size_t)CellMap::find(m.node, p)], &v = m.node[(size_t)CellMap::find(m.node, q)];
    m.road.push_back({id, name, p, q, kind, tram, hw, {{u.x, u.y, u.z}, {(u.x + v.x) * .5f, 8, (u.z + v.z) * .5f}, {v.x, v.y, v.z}}});
  };
  road(5, "NORTH ST", 3, 4, 0, 1, 8.5f), road(6, "EAST ST", 4, 9, 1, 0, 6), road(7, "SOUTH LANE", 9, 10, 2, 0, 3), road(20, "WEST ST", 10, 3, 1, 0, 6);
  m.house.push_back({2, 8, 12, 10, 3, 0x9a968c, 77, {{x + 40, z + 60, 2}, {x + 60, z + 60, 1}, {x + 60, z + 45, 1}, {x + 40, z + 45, 0}}});
  m.next = 21;
  MapPlaces &q = m.place;
  q = placesOf(CITIES[MELBOURNE]);
  const vec3 h{x + 30, 9, z + 30};
  q.home = h, q.slogan = "SMALL, BUT OURS.", q.chart = {x, x + 128, z, z + 128};
  for (auto *l : {&q.hospital, &q.police})
    for (Refuge &r : *l) r.p = h;
  for (auto *l : {&q.paint, &q.stall, &q.flat})
    for (Booth &r : *l) r.p = h;
  for (Stand &s : q.stand) s.x = h.x, s.z = h.z;
  q.trail = {{true, 8, {{x + 40, z + 40}, {x + 60, z + 70}}}, {false, 8, {{x + 70, z + 40}, {x + 70, z + 70}, {x + 90, z + 70}}}};
  q.tram = {{{"NORTH ST"}}};
  Shaping(m).own();
  for (size_t i = 0; i < m.base.size(); i += 37) m.base[i] -= (float)(i % 90) / 32, m.under[i] = MC_DIRT;  // as if some of it had been drawn
  m.road.back().made = m.house.back().made = q.trail.back().made = true;
  return m;
}
static void testPacking(Rng &r) {
  for (int k = 0; k < 300; k++) {
    std::vector<uint8_t> v((size_t)(k < 20 ? k : 1 + r.i(k % 10 ? 5000 : 300000)));
    const int kind = r.i(4), span = 1 + r.i(255);
    for (size_t i = 0; i < v.size(); i++)
      v[i] = (uint8_t)(kind == 0 ? 0 : kind == 1 ? r.i(256) : kind == 2 ? (r.i(9) ? (int)i % span : r.i(256)) : (int)(r.f() * r.f() * r.f() * 200));
    std::vector<uint8_t> z = Deflate(v.data(), v.size()).out;
    const Inflate back(z.data(), z.size(), v.size());
    check(back.ok && back.out == v, fmt("%d bytes of kind %d can be unpacked again", (int)v.size(), kind));
    check(!Inflate(z.data(), z.size(), v.size() + 1).ok && (v.empty() || !Inflate(z.data(), z.size(), v.size() - 1).ok), "another size is refused");
    for (int i = 0; i < 3; i++) z[(size_t)r.i((int)z.size())] ^= (uint8_t)(1 << r.i(8));
    check(Inflate(z.data(), z.size(), v.size()).out.size() <= v.size(), "damaged data do not grow");  // whatever comes of them
  }
  std::vector<uint8_t> noise(4000);
  for (int k = 0; k < 2000; k++) {
    for (uint8_t &b : noise) b = (uint8_t)r.i(256);
    noise[0] = (uint8_t)((noise[0] & ~7) | (k % 3) << 1);
    check(Inflate(noise.data(), 1 + (size_t)r.i(4000), 100000).out.size() <= 100000, "noise does not grow");
  }
}
// Everything that asks about a map before the city is drawn, on one that has been accepted.
static void walkMap() {
  const CellMap &m = cellMap();
  gMap = RoadMap();
  gMap.build();
  check(gMap.sound(), "the lanes of a map that was accepted are somewhere");
  float sum = 0;
  for (const Lane &l : gMap.lane)
    for (vec3 p : l.p) sum += terrainY(p.x, p.z) + (float)districtAt(p) + std::max(-99.f, waterY(p.x, p.z)) + (float)m.cover(p.x, p.z);
  for (int i = 0; i < 300; i++) {
    const float x = m.X0 - 20 + (m.GX + 40) * (i % 17) / 16.f, z = m.Z0 - 20 + (m.GZ + 40) * (i / 17) / 17.f;
    sum += m.land(x, z) + m.level(x, z, 5) + m.floor(x, z, 9);
  }
  for (const auto *c : {&m.stand, &m.thin})
    for (size_t i = 0; i + 1 < c->first.size(); i++)
      for (uint32_t k = c->first[i]; k < c->first[i + 1]; k++) sum += (float)(c->run[k].b - c->run[k].a);
  for (size_t n = 0; n < gMap.node.size(); n++) sum += (float)CityPlan::melPoles((int)n).size();
  check(sum == sum && fabsf(sum) < 1e12f, "every place on it has a height");
}
static void testMaps(int seed, int times) {
  Rng r(seed);
  testPacking(r);
  gCity = MELBOURNE;
  gMap.build();
  const RoadMap was = gMap;
  std::unique_ptr<CellMap> whole = writtenAndRead();
  const std::string big = MapFile::write(*whole);
  const size_t body = big.find("\ncells ") + 1;
  printf("Melbourne: %d bytes, %d of them text\n", (int)big.size(), (int)body);
  useMap(MELBOURNE, std::move(whole));
  gMap = RoadMap();
  gMap.build();
  bool same = was.lane.size() == gMap.lane.size() && was.node.size() == gMap.node.size();
  for (size_t i = 0; same && i < was.lane.size(); i++) {
    const Lane &a = was.lane[i], &b = gMap.lane[i];
    same = a.p.size() == b.p.size() && !memcmp(a.p.data(), b.p.data(), a.p.size() * sizeof a.p[0]) && a.next == b.next && a.spd == b.spd && a.phase == b.phase;
  }
  check(same, "the same lanes from the program and from the file");
  whole = useMap(MELBOURNE, nullptr);

  CellMap to = smallMap(*whole);
  const std::string good = MapFile::write(to);
  std::string why;
  CellMap other;
  check(MapFile::read(good, other, why), "a small map can be read: " + why);
  sameMap(to, other, "a small map");
  for (int side = 0; side < 2; side++) {  // both sides of the road: a car in a lane has the middle of the road on the right hand, or on the left
    CellMap m = other;
    m.place.left = !side;
    useMap(OWN_MAP, std::make_unique<CellMap>(std::move(m)));
    check(!strcmp(cityDef().name, "SMALL TOWN") && !strcmp(cityDef().save, "map-0000000000001234") && cellLand(), "its city is what the file says");
    check(keepLeft() == !side, "they drive where the file says");
    walkMap();
    const Lane &l = gMap.lane[0];
    const vec3 d = l.p[1] - l.p[0], in = gMap.road[l.road].p[0] - l.p[0];
    check((d.x * in.z - d.z * in.x > 0) == !side, "and the lanes are on that side");
  }

  {  // one that was drawn in the editor
    CellMap fresh = freshMap(77, "NEW TOWN", 256), back;
    Shaping s(fresh);
    s.stroke({Stroke::RAISE, {60, 4, 60}, {60, 4, 60}, 24, 3, MC_GRASS});
    const std::string f = MapFile::write(fresh);
    check(MapFile::read(f, back, why), "a fresh map can be read: " + why);
    sameMap(fresh, back, "a fresh map");
    printf("a fresh map: %d bytes\n", (int)f.size());
  }
  int refused = 0, accepted = 0;
  std::map<std::string, int> reasons;
  auto offer = [&](const std::string &s, bool must, const std::string &what) {
    std::string e;
    const float *const mine = to.y.data();
    if (!MapFile::read(s, to, e)) {
      refused++;
      check(!e.empty(), what + ": there is a reason");
      check(to.y.data() == mine && to.name == "SMALL TOWN" && to.road.size() == 4, what + ": what was loaded is untouched");
      const size_t i = e.compare(0, 5, "line ") ? 0 : e.find('(');  // without the number of the line
      reasons[i == std::string::npos ? e : e.substr(i)]++;
      return;
    }
    accepted++;
    check(!must, what + " is refused");
    CellMap b;
    check(MapFile::read(MapFile::write(to), b, e), what + ": what was accepted can be written and read again: " + e);
    useMap(OWN_MAP, std::make_unique<CellMap>(std::move(b)));
    walkMap();
    CellMap shaped = to;  // and somebody goes on building there
    Shaping sh(shaped);
    const vec3 c{(float)to.X0 + to.GX * .5f, 8, (float)to.Z0 + to.GZ * .5f};
    sh.stroke({Stroke::RAISE, c, c, 20, 1, MC_GRASS});
    if (!shaped.road.empty()) sh.erase(shaped.road.back().id);
    check(MapFile::read(good, to, e), "the good one can always be read");
  };
  auto seal = [&](const std::string &s) { return MapFile::sealed(s.substr(s.find('\n') + 1)); };  // a first line that fits
  auto swap = [&](const std::string &a, const std::string &b) {                                   // the first a becomes b
    std::string s = good;
    const size_t i = s.find(a);
    check(i != std::string::npos, "the small map has " + a);
    return i == std::string::npos ? s : seal(s.replace(i, a.size(), b));
  };
  for (size_t i = 0; i < 90; i++) {  // for the list of maps: cut anywhere, under a checksum that fits
    uint64_t id = 0;
    std::string name, e;
    if (!MapFile::head(MapFile::sealed(good.substr(good.find('\n') + 1, i)), id, name, e)) check(!e.empty(), "a beginning that is cut off is refused with a reason");
  }
  offer("", true, "nothing");
  offer("gridlock-map 1", true, "a first line without an end");
  offer(swap("home ", "home nan "), true, "a number too many");
  offer(swap("road 5 3 4", "road 5 3 5"), true, "a road to a junction that does not exist");
  offer(swap("road 5 3 4", "road 5 3 3"), true, "a road in a circle");
  offer(swap("road 6 4 9", "road 5 4 9"), true, "a number that is used twice");
  offer(swap("tram NORTH ST", "tram SOUTH LANE"), true, "a tram without tracks");
  offer(swap("tram NORTH ST", "tram NOWHERE ST"), true, "a tram through a street that does not exist");
  offer(swap("next 21", "next 20"), true, "a next number that is used");
  offer(swap(" bmx\n", " tank\n"), true, "a vehicle that does not exist");
  offer(swap("\npolice", "\nweather 1\npolice"), true, "an unknown line");
  offer(swap("drive left", "drive up"), true, "a third side of the road");
  offer(swap("name SMALL TOWN", "name %s%n"), true, "a name with marks of a printer");
  const std::string home = "home" + MapFile::number(other.place.home.x) + " ";
  for (const char *v : {"nan", "-nan", "inf", "-inf", "1e39", "1e9", "", "-", "0x", "--5"})
    offer(swap(home, std::string("home ") + v + " "), true, std::string("a home at '") + v + "'");
  for (const char *v : {"4294967295", "2147483647", "-1", "999999999999999999999", "0", "501"})
    offer(swap("road 5 3 4 0 1 8.5 3", std::string("road 5 3 4 0 1 8.5 ") + v), true, std::string("a road with ") + v + " points");
  const size_t cells = good.find("\ncells ") + 1, start = good.find('\n', cells) + 1;
  for (const char *v : {"4294967296 10", "33554433 10", "1 1", "-1 -1", "33554432 8388608", "nan nan"})
    offer(seal(good.substr(0, cells) + "cells " + v + "\n" + good.substr(start)), true, std::string("land of ") + v + " bytes");
  // the land packed again, with sizes and a checksum that fit
  const std::vector<uint8_t> raw = to.pack();
  const std::vector<uint8_t> raw2 = to.packBase(), zip2 = Deflate(raw2.data(), raw2.size()).out;
  const std::string tail(zip2.begin(), zip2.end());
  auto land = [&](const std::vector<uint8_t> &v) {
    const std::vector<uint8_t> z = Deflate(v.data(), v.size()).out;
    return seal(good.substr(0, cells) + "cells " + std::to_string(v.size()) + " " + std::to_string(z.size()) + "\n" + std::string(z.begin(), z.end()) + tail);
  };
  const size_t below = good.find("\nbase ") + 1;
  auto bottom = [&](const std::vector<uint8_t> &v) {  // the same for the land without its roads
    const std::vector<uint8_t> z = Deflate(v.data(), v.size()).out;
    return seal(good.substr(0, below) + "base " + std::to_string(v.size()) + " " + std::to_string(z.size()) + "\n" +
                good.substr(cells, good.size() - tail.size() - cells) + std::string(z.begin(), z.end()));
  };
  offer(bottom(raw2), false, "the land without roads as it was");
  offer(land(raw), false, "the land as it was");
  check(accepted == 2, "the land as it was is accepted");
  for (int f = 0; f < 5; f++)  // the same for the decks below its roads
    for (int32_t v : {-1, 0, 1, 63, 2049, 65536, INT32_MAX, INT32_MIN}) {
      std::vector<uint8_t> d = raw2;
      memcpy(&d[(size_t)f * 4], &v, 4);
      offer(bottom(d), d != raw2 && v < 0, fmt("number %d of the land without roads as %d", f, v));
    }
  {  // files from before there was anything to draw are read as well, and one without the land below its roads
    std::string old = good.substr(0, below) + good.substr(cells, good.size() - tail.size() - cells), e;
    for (size_t i; (i = old.find("drawn-")) != std::string::npos;) old.erase(i, 6);
    CellMap m;
    check(MapFile::read(seal(old), m, e) && m.base.empty() && !m.road.back().made, "a file without anything drawn can be read: " + e);
    offer(seal(good.substr(0, below) + good.substr(cells)), true, "more bytes than the file says");
  }
  for (int f = 0; f < 10; f++)  // the length of the first part, then what is in it: sizes, decks, how many trees and houses
    for (int32_t v : {-1, 0, 1, 63, 2049, 65536, INT32_MAX, INT32_MIN}) {
      std::vector<uint8_t> d = raw;
      memcpy(&d[(size_t)f * 4], &v, 4);
      offer(land(d), d != raw && f < 3, fmt("number %d of the land as %d", f, v));
    }
  // damage at random
  auto any = [&](size_t n) { return (size_t)r.i((int)n); };
  static const char *const BAD[] = {"nan", "inf", "-1", "0", "1", "99999999999", "1e30", "-1e30", "", "2147483647", "4294967295", ".0001", "3 3",
                                    "x", "250", "-3999"};
  for (int k = 0; k < times; k++) {
    std::string s = good, what;
    bool must = false;
    const int kind = k % 9;
    if (kind == 0) {
      s.resize(any(s.size()));
      must = true, what = fmt("cut off after %d bytes", (int)s.size());
    } else if (kind == 1) {
      for (int n = 1 + r.i(4); n > 0; n--) s[any(s.size())] ^= (char)(1 + r.i(255));
      must = s != good, what = "a few other bytes";
    } else if (kind == 2) {  // another number, or none, in a line of the text
      const size_t from = s.find('\n') + 1;
      size_t a = from + any(cells - from);
      while (a > from && s[a - 1] != ' ' && s[a - 1] != '\n') a--;
      size_t b = a;
      while (b < cells && s[b] != ' ' && s[b] != '\n') b++;
      s = seal(s.replace(a, b - a, BAD[r.i(sizeof BAD / sizeof *BAD)])), what = "another word";
    } else if (kind == 3) {  // a line is gone, or there twice, or has moved
      std::vector<std::string> l;
      for (size_t i = s.find('\n') + 1; i < cells; i = s.find('\n', i) + 1) l.push_back(s.substr(i, s.find('\n', i) + 1 - i));
      const size_t a = any(l.size());
      const std::string q = l[a];
      if (r.i(3)) l.erase(l.begin() + (std::ptrdiff_t)a);
      if (r.i(3)) l.insert(l.begin() + (std::ptrdiff_t)any(l.size() + 1), q);
      std::string o = "x\n";
      for (const std::string &x : l) o += x;
      s = seal(o + s.substr(cells)), what = "other lines";
    } else if (kind == 4) {
      for (int n = 1 + r.i(3); n > 0; n--) s[start + any(s.size() - start)] ^= (char)(1 << r.i(8));
      s = seal(s), what = "other bytes in the packed land";
    } else if (kind == 5 || kind == 6) {
      std::vector<uint8_t> d = raw;
      for (int n = 1 + r.i(3); n > 0; n--) d[kind == 5 ? any(d.size()) : any(60)] = (uint8_t)r.i(256);
      s = land(d), what = "other bytes in the land";
    } else if (kind == 8) {
      std::vector<uint8_t> d = raw2;
      for (int n = 1 + r.i(3); n > 0; n--) d[r.i(3) ? any(d.size()) : any(24)] = (uint8_t)r.i(256);
      s = bottom(d), what = "other bytes in the land without roads";
    } else {
      std::vector<uint8_t> d(raw.begin(), raw.begin() + (std::ptrdiff_t)(1 + any(raw.size() - 1)));
      s = land(d), must = true, what = "land that ends early";
    }
    offer(s, must, fmt("damage %d, %s", k, what.c_str()));
  }
  sameMap(to, other, "the small map after all that");
  // and the real one, which is large
  CellMap mine = *whole;
  const float *const y = mine.y.data();
  for (int k = 0; k < 40; k++) {
    std::string s = big, e;
    if (k & 1)
      s.resize(any(s.size()));
    else
      s[any(s.size())] ^= (char)(1 + r.i(255));
    check(!MapFile::read(s, mine, e) && !e.empty(), "a damaged Melbourne is refused");
    if (k > 12) continue;
    s = big;
    s[body + 24 + any(s.size() - body - 24)] ^= (char)(1 << r.i(8));
    CellMap any_;  // it may still make sense: another colour of a wall, say
    if (!MapFile::read(seal(s), any_, e)) check(!e.empty() && any_.y.empty(), "damaged land under a checksum that fits is refused as a whole");
  }
  check(mine.y.data() == y, "nothing of what was loaded has moved");
  sameMap(*whole, mine, "Melbourne after all that");
  useMap(MELBOURNE, nullptr);
  printf("%d damaged files refused, %d still made sense\n", refused, accepted);
  for (auto &q : reasons) printf("%6d  %s\n", q.second, q.first.c_str());
}
