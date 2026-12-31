// ---- roads and level files -------------------------------------------------------
static void testRoads() {
  const uint8_t digits[] = "123456789", raw[] = {0x73, 0x0f, 0xf2, 0x74, 0xf1, 0xf1, 0x77, 0xf6, 0x56, 0x70, 0x1f, 0x3a, 0x0c, 0x75, 0x03, 0x23, 0x00};
  check(crc32(digits, 9) == 0xcbf43926u, "the checksum is that of zip");
  std::string said;  // packed by zlib itself, so that both directions here cannot be wrong in the same way
  for (int i = 0; i < 20; i++) said += "GRIDLOCK ";
  said += "'02";
  const Inflate z(raw, sizeof raw, said.size());
  check(z.ok && std::string(z.out.begin(), z.out.end()) == said && crc32(z.out.data(), z.out.size()) == 65858904u, "what zlib has packed can be unpacked");

  for (City c : {NEW_YORK, MELBOURNE}) {
    gCity = c;
    const char *const name = cityDef().name;
    gMap = RoadMap();
    gMap.build();
    const RoadMap was = gMap;
    gMap = RoadMap();
    gMap.build();
    bool same = was.lane.size() == gMap.lane.size() && was.node.size() == gMap.node.size() && was.block.size() == gMap.block.size();
    for (size_t i = 0; same && i < was.lane.size(); i++) same = was.lane[i].len == gMap.lane[i].len && was.lane[i].next == gMap.lane[i].next;
    check(same, fmt("%s comes out the same every time", name));
    const RoadMap &m = gMap;
    check(m.sound() && m.lane.size() > 300 && m.node.size() > 30, fmt("%s has roads, and every lane is somewhere", name));
    const int lanes = (int)m.lane.size(), nodes = (int)m.node.size();
    int stuck = 0;
    for (int i = 0; i < lanes; i++) {
      const Lane &l = m.lane[(size_t)i];
      check(l.p.size() > 1 && l.d.size() == l.p.size() && near(m.at(i, 0), l.p[0]) && near(m.at(i, l.len + 9), l.p.back(), .01f),
            "a lane goes from its first point to its last");
      check(l.link || (l.n0 >= 0 && l.n0 < nodes && l.n1 >= 0 && l.n1 < nodes), "from one junction to another");
      stuck += l.next.empty();
      for (int n : l.next) {
        check(n >= 0 && n < lanes, "what follows a lane exists");
        if (n >= 0 && n < lanes) check(len(m.lane[(size_t)n].p[0] - l.p.back()) < 1, "and begins where it ends");
      }
    }
    check(stuck < lanes / 50, fmt("%s: %d of %d lanes lead nowhere", name, stuck, lanes));
    int ways = 0, asked = 0;
    Rng r(3);
    for (int k = 0; k < 60; k++) {
      const vec3 a = m.at(r.i(lanes), 5), b = m.at(r.i(lanes), 5);
      const std::vector<vec3> w = m.route(a, b);
      asked++;
      if (w.empty()) continue;
      ways++;
      check(near(w[0], a) && near(w.back(), b) && std::all_of(w.begin(), w.end(), isPlace), "a way begins here and ends there");
    }
    check(ways > asked * 9 / 10, fmt("%s: there is a way for %d of %d", name, ways, asked));
    for (const Refuge &h : cityDef().hospital) check(!m.route(cityDef().home, h.p).empty(), fmt("%s: from home to %s", name, h.name));
    printf("%s: %d junctions, %d lanes, %d dead ends, %d of %d ways\n", name, nodes, lanes, stuck, ways, asked);
    if (c != MELBOURNE) continue;
    // Where a road goes on to a bridge, it stays level to the very edge of the deck: it once dipped there into a slot down to the river.
    const CellMap &g = cellMap();
    const int step[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
    int ends = 0;
    float dip = 0;
    for (int j = 0; j < g.GZ; j++)
      for (int i = 0; i < g.GX; i++)
        for (const auto &d : step) {
          const int a = i + d[0], b = j + d[1];
          const float road = g.y[(size_t)j * g.GX + i];
          if (g.deckAt(i, j) || !g.deckAt(a, b) || g.roofAt(a, b) || fabsf(g.deckY(a, b) - road) > .5f) continue;
          ends++;
          dip = std::max(dip, road - g.floor(g.X0 + i + .5f + d[0] * .49f, g.Z0 + j + .5f + d[1] * .49f, road + 1));
        }
    check(ends > 50 && dip < .3f, fmt("no slot where one of %d road edges goes on to a bridge: %.2f m", ends, dip));
    printf("%d edges to a bridge, the deepest dip there %.2f m\n", ends, dip);
    if (c != MELBOURNE) continue;
    // Smoothing where Princes Bridge begins: from on top it must not reach the river bed hidden under the deck, from below it works as ever.
    CellMap copy = g;
    Stroke s;
    s.tool = Stroke::SMOOTH, s.p = {-12.31f, 8.85f, 384.91f}, s.R = 3, s.amount = 1, s.walks = true;
    const auto lowest = [&] {
      float low = 1e9f;
      for (float z = 383; z < 387; z += .05f) low = std::min(low, copy.floor(s.p.x, z, 10));
      return low;
    };
    const float before = lowest();
    for (int i = 0; i < 40; i++) check(Shaping(copy).stroke(s), "the brush smooths there");
    check(lowest() > before - .2f, fmt("smoothing where a bridge begins opens no hole: from %.2f to %.2f m", before, lowest()));
    // The smallest brush still takes the cell under it, and only that one.
    copy = g;
    s.tool = Stroke::RAISE, s.amount = .5f, s.p = {-12.31f, 8.85f, 380.2f}, s.R = Stroke::LEAST;
    check(Shaping(copy).stroke(s), "a brush 1 m across is a brush");
    int moved = 0;
    for (int j = copy.cz(s.p.z) - 3; j <= copy.cz(s.p.z) + 3; j++)
      for (int i = copy.cx(s.p.x) - 3; i <= copy.cx(s.p.x) + 3; i++) moved += fabsf(copy.y[(size_t)j * copy.GX + i] - g.y[(size_t)j * g.GX + i]) > .01f;
    check(moved == 1, fmt("a brush 1 m across moves one cell: %d", moved));
    s.p = {-12.31f, 8.85f, 384.91f}, s.R = 3;
    // Raised or dug, the road still reaches the deck: the ground there is no lower than the road at its end, or than the deck.
    for (float by : {.5f, -.5f}) {
      copy = g;
      s.tool = Stroke::RAISE, s.amount = by;
      for (int i = 0; i < 4; i++) check(Shaping(copy).stroke(s), "the brush raises and digs there");
      const float end = copy.y[(size_t)copy.cz(384.5f) * copy.GX + copy.cx(s.p.x)];
      check(lowest() > std::min(end, before) - .2f, fmt("no hole where the road before a bridge has been %s: %.2f, the road %.2f m", by > 0 ? "raised" : "dug",
                                                    lowest(), end));
    }
  }
}
static std::string wholeFile(const char *path) {
  std::string s;
  if (FILE *f = fopen(path, "rb")) {
    char b[4096];
    for (size_t n; (n = fread(b, 1, sizeof b, f)) > 0;) s.append(b, n);
    fclose(f);
  }
  return s;
}
// Levels are passed from hand to hand, so a file may hold anything.
static void testLevelFile(int seed) {
  Rng r((uint32_t)seed);
  std::string why;
  auto land = std::make_unique<CellMap>();
  check(MapFile::read(wholeFile("../examples/6578616d706c6501.map"), *land, why), "the example map can be read: " + why);
  if (failures) return;
  useMap(OWN_MAP, std::move(land));
  gMap.build();
  const std::string file = wholeFile("../examples/one-of-everything.txt");
  Level l;
  check(Level::parse(file, l, why), "the example level can be read: " + why);
  if (failures) return;
  const std::string good = l.text();
  Level back;
  check(l.map == cellMap().id && l.list.size() > 60 && l.name == "ONE OF EVERYTHING", "it is on that map, with everything in it");
  check(Level::parse(good, back, why) && back.list == l.list && back.text() == good, "it comes back word for word: " + why);

  std::vector<std::string> lines;
  for (size_t i = 0; i < good.size(); i = good.find('\n', i) + 1) lines.push_back(good.substr(i, good.find('\n', i) + 1 - i));
  static const char *const BAD[] = {"nan",        "inf",        "-1",          "0",     "1",    "99999999999", "1e30", "-1e30", "",
                                    "2147483647", "4294967295", "-2147483648", ".0001", "%s%n", "x",           "1000", "1001"};
  int refused = 0, accepted = 0;
  for (int k = 0; k < 6000; k++) {
    std::string s = good;
    std::vector<std::string> q = lines;
    const size_t at = (size_t)r.i((int)q.size());
    const int kind = k % 5;
    if (kind == 0)
      s.resize((size_t)r.i((int)s.size() - 4));
    else if (kind == 1)
      for (int n = 1 + r.i(3); n > 0; n--) s[(size_t)r.i((int)s.size())] ^= (char)(1 + r.i(255));
    else {
      if (kind == 2) {  // another word
        std::string &w = q[at];
        size_t a = (size_t)r.i((int)w.size());
        while (a > 0 && w[a - 1] != ' ') a--;
        w.replace(a, w.find_first_of(" \n", a) - a, BAD[r.i(sizeof BAD / sizeof *BAD)]);
      } else if (kind == 3)  // a line is gone
        q.erase(q.begin() + (std::ptrdiff_t)at);
      else  // or there twice
        q.insert(q.begin() + r.i((int)q.size()), q[at]);
      s.clear();
      for (const std::string &w : q) s += w;
    }
    Level to;
    to.name = "UNTOUCHED", why.clear();
    if (!Level::parse(s, to, why)) {
      refused++;
      check(!why.empty() && to.name == "UNTOUCHED" && to.list.empty(), fmt("damage %d: there is a reason, and what was loaded is untouched", k));
      continue;
    }
    accepted++;
    check(kind != 0, fmt("damage %d: half a file is refused", k));
    const std::string once = to.text();
    check(Level::parse(once, back, why) && back.text() == once, fmt("damage %d: what was accepted can be written and read again: ", k) + why);
  }
  check(refused > 1000 && accepted > 100, "damage of both kinds has been tried");
  printf("%d edits; %d damaged files refused, %d still made sense\n", (int)l.list.size(), refused, accepted);
}
