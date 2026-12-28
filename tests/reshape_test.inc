// ---- the map changes while the game runs: steps 13 to 15 of the plan ----
struct ReshapeTest {
  static CellMap &map() { return *gMapInUse.cells; }
  // Towers of blocks, as on a map that was made of another one. The same on every computer.
  static CellMap withBlocks(CellMap m) {
    Rng r(31);
    m.H2 = 60;
    std::vector<std::vector<CellMap::Run>> on(m.y.size());
    for (int n = 0; n < 60; n++) {
      const int w = 4 + r.i(14), h = 4 + r.i(14), i0 = 40 + r.i(m.GX - 100), j0 = 40 + r.i(m.GZ - 100), top = 14 + r.i(36);
      bool free_ = true;
      for (int j = j0 - 2; j < j0 + h + 2; j++)
        for (int i = i0 - 2; i < i0 + w + 2; i++) free_ &= abs(m.X0 + i) + abs(m.Z0 + j) > 70 && m.coverAt(i, j) == MC_GRASS && on[(size_t)j * m.GX + i].empty();
      if (!free_) continue;
      for (int j = j0; j < j0 + h; j++)
        for (int i = i0; i < i0 + w; i++) {
          const int c = j * m.GX + i, foot = std::max(0, (int)floorf((m.y[c] - m.Y0) * 2));
          on[c].push_back({(int16_t)foot, (int16_t)(foot + top / 2), (uint8_t)(1 + n % 5)});
          if (i > i0) on[c].push_back({(int16_t)(foot + top / 2), (int16_t)(foot + top), 0});
          m.flag[c] = (uint8_t)((m.flag[c] & ~15) | MC_NONE);
          if (!m.under.empty()) m.under[c] = m.flag[c];
        }
    }
    CellMap::Columns o;
    for (const auto &v : on) o.first.push_back((uint32_t)o.run.size()), o.run.insert(o.run.end(), v.begin(), v.end());
    o.first.push_back((uint32_t)o.run.size());
    m.stand = o;
    return m;
  }
  static bool begin(int seed, bool blocks = false) {
    const CellMap m = freshMap(77 + seed, "TEST TOWN", 512);
    useMap(OWN_MAP, std::make_unique<CellMap>(blocks ? withBlocks(m) : m));
    return readyCity();
  }
  // Nobody is under the ground, and there is always ground under the player.
  static void sound(const char *when) {
    static int told = 0;
    if (told > 10) return;
    auto low = [&](vec3 p, float room, const std::string &who) {
      const float g = floorY(p.x, p.z, p.y);
      if (p.y < g - room)
        told++, check(false, fmt("%s: %s is %.2f m under the ground at %.1f %.2f %.1f, %.2f s, step %d", when, who.c_str(), g - p.y, p.x, p.y, p.z, gTime,
                                 mapRoom.version));
    };
    // Whoever climbs goes from where he was to the top of the ledge, and on a bank that slopes his feet are in it for a moment. But he has to come out.
    static float from = 0;
    const Player &q = *gSeat->player;
    const bool climbs = q.act == Player::A_CLIMB || q.act == Player::A_VAULT || q.act == Player::A_FENCE;
    if (!climbs || gTime < from) from = gTime;
    low(gSeat->hero.p, climbs && gTime - from < 3 ? 3 : .4f, fmt("the player (%d, %d)", (int)gSeat->hero.mode, (int)q.act));
    for (const auto &n : life.npc)  // on a steep new slope it takes them a moment to climb up from the straight line of their walk
      if (n.on && n.mode != Life::M_DOWN) low(n.p, 1.5f, fmt("somebody (%d)", n.mode));
    for (const Vehicle &c : cars.v)
      if (c.on) low(c.p, 1.f, fmt("a car (%d)", (int)c.mode));
    bool in = false;
    for (const auto &t : W.tile)
      if (t->kind == TK_MEL && t->dist(gSeat->hero.p) <= 0) in |= t->state == Tile::LIVE;
    if (!in) told++, check(false, std::string(when) + ": there is no tile under the player");
  }
  static bool same(const CellMap &a, const CellMap &b, std::string &why) {
    if (!ShapingTest::same(a, b, why)) {
      for (size_t c = 0, n = 0; c < a.y.size() && n < 5; c++)  // where, for whoever looks for the reason
        if (a.y[c] != b.y[c] || a.flag[c] != b.flag[c])
          n++, printf("  cell %d %d: %.3f %.3f, cover %d %d\n", (int)(c % a.GX), (int)(c / a.GX), a.y[c], b.y[c], a.flag[c], b.flag[c]);
      return false;
    }
    if (a.under != b.under || a.packPool() != b.packPool()) return why = "how high water stands", false;
    if (a.packBlend() != b.packBlend()) return why = "how edges look", false;
    if (a.road.size() != b.road.size() || a.node.size() != b.node.size()) return why = "the roads", false;
    const auto alike = [](const CellMap::Columns &p, const CellMap::Columns &q) {
      const auto one = [](const CellMap::Run &u, const CellMap::Run &v) { return u.a == v.a && u.b == v.b && u.m == v.m; };
      return p.first == q.first && std::equal(p.run.begin(), p.run.end(), q.run.begin(), q.run.end(), one);
    };
    if (!alike(a.stand, b.stand) || !alike(a.thin, b.thin)) return why = "what stands on it", false;
    if (a.house.size() != b.house.size() || a.place.trail.size() != b.place.trail.size()) return why = "houses or paths", false;
    for (size_t i = 0; i < a.house.size(); i++)
      if (a.house[i].y != b.house[i].y) return why = "how high a house stands", false;
    return true;
  }
  static MapStep anyTake(Rng &r) {  // one of the structures: there has to be one
    const CellMap &m = map();
    MapStep s;
    const uint32_t n = (uint32_t)r.i((int)m.stand.run.size());
    const int c = (int)(std::upper_bound(m.stand.first.begin(), m.stand.first.end(), n) - m.stand.first.begin()) - 1;
    s.what = MapStep::TAKE, s.id = m.stand.run[n].a + 1, s.p = {{m.X0 + c % m.GX + .5f, m.Z0 + c / m.GX + .5f}};
    return s;
  }
  // A small part, as it would come from a file.
  static const BlockPart &kept() {
    static const BlockPart p = [] {
      BlockPart o;
      o.w = 3, o.d = 2, o.foot = 1;
      o.col[0].n = {1, 0, 2, 1, 1, 0}, o.col[0].run = {{0, 6, MM_BRICK}, {0, 2, MM_STONE}, {2, 6, MM_BRONZE}, {4, 6, MM_BRICK}, {0, 1, MM_STONE}};
      o.col[1].n = {0, 0, 0, 0, 0, 1}, o.col[1].run = {{1, 3, MM_BRONZE}};
      return o;
    }();
    return p;
  }
  // Blocks that come, go, are painted and carried somewhere else.
  static MapStep anyBlocks(Rng &r, int pull) {
    const CellMap &m = map();
    auto half = [&](int i, int j) { return BlockPart::ground(m, i, j); };
    int i = m.cx(r.r(-60, 60)), j = m.cz(r.r(-60, 60));
    if (!m.stand.run.empty() && r.chance(.6f)) {  // where something stands already
      const uint32_t n = (uint32_t)r.i((int)m.stand.run.size());
      const int c = (int)(std::upper_bound(m.stand.first.begin(), m.stand.first.end(), n) - m.stand.first.begin()) - 1;
      i = c % m.GX, j = c / m.GX;
    }
    if (!m.on(i, j)) i = m.GX / 2, j = m.GZ / 2;
    Blocks::Region q;
    q.round = r.chance(.3f), q.at = {m.X0 + i + .5f, m.Z0 + j + .5f}, q.half = {1 + r.i(12) * .5f, 1 + r.i(12) * .5f}, q.yaw = r.chance(.5f) ? 0 : r.r(-3, 3);
    q.lo = std::max(0, half(i, j) + r.i(5) - 1), q.hi = q.lo + 1 + r.i(12);
    const int stuff = 1 + r.i(MM_COUNT - 1), k = r.i(12);
    if (k == 0) return MapStep::swap(1 + r.i(MM_COUNT - 1), stuff);
    if (k < 5) {
      const int what = k < 3 ? MapStep::ADD : k == 3 ? MapStep::RUB : MapStep::TINT;
      if (r.chance(.6f)) return MapStep::blocks(what, q, stuff);
      std::vector<Blocks::Spot> v;
      for (int n = 1 + r.i(9); n > 0; n--) v.push_back({i + r.i(5), j + r.i(5), q.lo + r.i(5)});
      return MapStep::blocks(what, v, r.chance(.4f), 5000 + pull / 3, stuff);
    }
    BlockPart::Put to;
    to.x = i + r.i(60) - 30, to.z = j + r.i(60) - 30, to.turn = r.i(4), to.mirror = r.chance(.5f), to.pieces = r.chance(.3f), to.times = r.chance(.3f) ? 1 + r.i(5) : 1;
    to.lo = m.on(to.x, to.z) ? half(to.x, to.z) + (r.chance(.4f) ? 10 + r.i(50) : r.i(3) - 1) : 5, to.dx = r.i(20) - 10, to.dz = r.i(20) - 10, to.dy = r.i(4);
    MapStep s;
    if (k == 5) return s.what = MapStep::GIVE, s.id = 1 << 10, s.bytes = kept().zip(), s;
    if (k == 6 && r.chance(.5f)) return s.what = MapStep::LOOSE, s.p = {q.at}, s.id = q.lo + r.i(30), s;
    if (k < 8) return s.what = MapStep::PUT, s.put(kept().sum(), to), s;
    if (r.chance(.4f)) {
      s.p = {q.at}, s.id = q.lo;
    } else
      s = MapStep::blocks(MapStep::ADD, q);
    s.what = r.chance(.5f) ? MapStep::COPY : MapStep::MOVE, s.type = 0;
    if (s.what == MapStep::MOVE) to.pieces = false, to.times = 1;
    BlockPart t;
    BlockPart::Origin at{0, 0, 0};
    MapStep of = s;
    if (of.p.size() == 3) of.p.resize(8);
    const bool there = !MapRoom::source(m, of, t, at);
    s.put(there && !r.chance(.1f) ? t.sum() : r.i(1 << 22), to);
    return s;
  }
  // Trees, single houses, streets that came with the map, and decks.
  static MapStep anyTouch(Rng &r, int pull) {
    const CellMap &m = map();
    const int k = r.i(8);
    const vec2 p{r.r(-150, 150), r.r(-150, 150)};
    if (k < 3) {
      const int n = m.tree.empty() || r.chance(.4f) ? 0 : 1 + r.i((int)m.tree.size());
      const CellMap::Tree was = n ? m.tree[(size_t)n - 1] : CellMap::Tree{p.x, p.y, 5, 2};
      CellMap::Tree to = was;
      to.x += r.r(-9, 9), to.z += r.r(-9, 9), to.h = 2 + r.f() * 12, to.r = to.h * .3f;
      return MapStep::tree(n, was, n && r.chance(.3f) ? nullptr : &to);
    }
    if (k < 6) {
      Homes::Look l;
      const int n = m.house.empty() || r.chance(.4f) ? 0 : m.house[(size_t)r.i((int)m.house.size())].id + 1;
      l.high = 40 + r.i(400), l.glass = r.chance(.5f) ? r.i(101) : 0, l.tint = r.i(6), l.wall = r.i(0x1000000) | (r.chance(.5f) ? (int)MapHouse::PAINTED : 0);
      if (n && r.chance(.5f)) l.high = 0;
      return MapStep::home(n, p, {6 + r.f() * 20, 8 + r.f() * 20}, l);
    }
    if (k == 6 && !m.road.empty()) {
      MapStep s;
      return s.what = MapStep::ADOPT, s.id = m.road[(size_t)r.i((int)m.road.size())].id, s;
    }
    vec2 a = p;
    float y = 6 + r.f() * 6;
    if (m.bw && r.chance(.8f)) {  // beside a deck that is there
      const int i = m.bx + r.i(m.bw), j = m.bz + r.i(m.bh);
      a = {m.X0 + i + .5f, m.Z0 + j + .5f};
      if (m.deckAt(i, j)) y = m.deckY(i, j);
    }
    return MapStep::deck(a, a + vec2{r.r(-5, 5), r.r(-5, 5)}, 1 + r.f() * 4, y, r.chance(.3f), 9000 + pull / 3);
  }
  static MapStep any(Rng &r, int pull) {
    MapStep s;
    if (r.chance(.25f)) return anyBlocks(r, pull);
    if (r.chance(.2f)) return anyTouch(r, pull);
    if (!map().stand.run.empty() && r.chance(.15f)) return anyTake(r);
    const int k = r.i(10);
    if (k < 6) {
      s.id = pull;
      for (int i = 1 + r.i(4); i > 0; i--) s.dab.push_back(ShapingTest::anyStroke(r, map()));
      if (pull % 7 == 3)  // how edges look, without another random number, or all scenes would become others
        for (Stroke &q : s.dab) q.tool = Stroke::BLEND, q.cover = pull % BLENDS;
    } else if (k < 8) {
      s.what = r.i(5) ? MapStep::ROAD : MapStep::PATH, s.type = r.i(ROAD_TYPE_N);
      s.p = ShapingTest::anyLine(r, map());
    } else if (k == 8 && map().road.size() > 10)
      s.what = MapStep::RUB_ROAD, s.id = map().road[(size_t)r.i((int)map().road.size())].id;
    else
      s.what = r.i(4) ? MapStep::FILL : MapStep::CLEAR, s.type = r.i(CH_N), s.id = pull, s.p = {{r.r(-200, 200), r.r(-200, 200)}};
    return s;
  }
  static bool now(const MapStep &s, std::string *why = nullptr) {
    bool done = false;
    mapRoom.ask(0, s, [&](bool ok, const std::string &w) {
      done = ok;
      if (why) *why = w;
    });
    mapRoom.flush();
    return done;
  }
  // Somebody who is up in the air, or on top of something, when the land comes: it lifts him, but does not take him along.
  static void above() {
    vec3 &h = gSeat->hero.p;
    const vec3 was = h;
    const CellMap &m = map();
    vec3 at = h;
    bool open = false;  // grass with nothing near it
    for (int j = 40; j < m.GZ - 40 && !open; j += 7)
      for (int i = 40; i < m.GX - 40 && !open; i += 7) {
        open = true;
        for (int b = -14; b <= 14; b += 2)
          for (int a = -14; a <= 14; a += 2) open &= (m.flag[(size_t)(j + b) * m.GX + i + a] & 15) == MC_GRASS && !m.deckAt(i + a, j + b);
        at = {m.X0 + i + .5f, 0, m.Z0 + j + .5f};
      }
    check(open, "there is open grass");
    int pull = 100000;
    for (float up : {2.5f, 12.f}) {
      const float land = floorY(at.x, at.z, 50);
      h = {at.x, land + up, at.z};
      MapStep s;
      Stroke q;
      q.tool = Stroke::RAISE, q.p = q.q = {at.x, land, at.z}, q.R = 12, q.amount = 5;
      s.what = MapStep::STROKES, s.id = ++pull, s.dab = {q};
      check(now(s), "the land rises under him");
      const float g = m.land(at.x, at.z);
      check(g > land + 3 && fabsf(h.y - std::max(g, land + up)) < .01f, fmt("%.1f m up, the land rises by %.2f m: he is %.2f m above it", up, g - land, h.y - g));
      s = MapStep(), s.what = MapStep::BACK;
      check(now(s), "and sinks again");
    }
    // The deck of a bridge comes back where his legs are, as over a pond that is taken back. It lifts him, too.
    CellMap &w = *gMapInUse.cells;
    const float land = floorY(at.x, at.z, 50);
    h = {at.x, land, at.z};
    const MapRoom::Stands old = MapRoom::stands();
    const auto box = std::make_tuple(w.bx, w.bz, w.bw, w.bh);
    auto dy = w.dy;
    auto over = w.over;
    w.bx = w.cx(at.x) - 3, w.bz = w.cz(at.z) - 3, w.bw = w.bh = 7;
    w.dy.assign(49, land + .97f), w.over.assign(49, 1);
    CellRect r;
    r.add(w.cx(at.x), w.cz(at.z));
    MapRoom::lift(old, r);
    check(fabsf(h.y - land - .97f) < .01f, fmt("a deck comes 0.97 m above the land, and he is %.2f m above it", h.y - land));
    std::tie(w.bx, w.bz, w.bw, w.bh) = box;
    w.dy.swap(dy), w.over.swap(over);
    h = was;
  }
};
// A guest does only what the host tells him. Three people change the map from `before` on and take back a lot, also what cannot be taken back any more;
// whoever begins with the same map and hears of the steps has to end with the same map, and none of the steps may fail there.
static void testRepeat(Rng &r, const CellMap &before) {
  typedef ReshapeTest T;
  std::vector<std::pair<int, MapStep>> heard;
  check(mapRoom.replace(before), "the map can be as it was");
  mapRoom.told = [&](int seat, const MapStep &s) { heard.push_back({seat, s}); };
  int refused = 0, failed = 0;
  for (int i = 0; i < 240; i++) {
    MapStep s;
    if (r.f() < .45f)
      s.what = r.chance(.7f) ? MapStep::BACK : MapStep::AGAIN;
    else
      s = T::any(r, 9000 + i);
    mapRoom.ask(r.i(3), s, [&](bool, const std::string &why) { refused += why.find("since") != std::string::npos; });
    mapRoom.flush();
  }
  mapRoom.told = nullptr;
  const uint32_t sum = MapRoom::sum();
  mapRoom.replace(before);
  for (const auto &q : heard) mapRoom.ask(q.first, q.second, [&](bool ok, const std::string &) { failed += !ok; });
  mapRoom.flush();
  printf("%d steps repeated, %d times it was too late to take something back\n", (int)heard.size(), refused);
  check(refused > 0, "somebody was too late");
  check(!failed && MapRoom::sum() == sum, fmt("a guest who does the same steps has the same map: %d of them failed", failed));
}
static void testReshape(int seed) {
  typedef ReshapeTest T;
  if (!T::begin(seed, true)) return;
  Rng r(seed);
  const CellMap before = T::map();
  Edit thing;
  thing.kind = ED_PIECE, thing.what = 0, thing.size = PIECES[0].size, thing.p = onLand({30, 4, 30});
  gLevel.on = true;
  const int id = workshop.set(thing);
  check(id, "something stands on the land");
  const float over = gLevel.find(id)->p.y - floorY(30, 30, 5);
  int asked = 0, done = 0, waited = 0, longest = 0;
  std::map<std::string, int> no;
  auto told = [&](bool ok, const std::string &why) { ok ? (void)done++ : (void)no[why]++; };
  playOn(2);
  T::sound("before it is shaped");
  int pull = 1;
  while (asked < 1000) {
    if (asked % 3 == 0) {
      const vec3 at = gSeat->hero.p;
      MapStep s;
      s.id = r.i(4) ? pull : ++pull;
      for (int k = 1 + r.i(4); k > 0; k--, asked++) {
        Stroke q = ShapingTest::anyStroke(r, T::map());
        if (r.i(3)) q.p = onLand(at + vec3{r.r(-30, 30), 0, r.r(-30, 30)}), q.q = q.p + vec3{r.r(5, 40), r.r(-3, 3), 3};
        s.dab.push_back(q);
      }
      mapRoom.ask(0, s, told);
    } else
      asked++;
    if (asked % 97 == 0) {
      MapStep s;
      s.what = MapStep::ROAD, s.type = r.i(ROAD_TYPE_N), s.p = ShapingTest::anyLine(r, T::map());
      if (s.p.size() > 1) mapRoom.ask(0, s, told);
    }
    if (asked % 131 == 0 && T::map().road.size() > 12) {
      MapStep s;
      s.what = MapStep::RUB_ROAD, s.id = T::map().road[(size_t)r.i((int)T::map().road.size())].id;
      mapRoom.ask(0, s, told);
    }
    if (asked % 59 == 0) {
      MapStep s;
      s.what = r.i(4) ? MapStep::FILL : MapStep::CLEAR, s.type = r.i(CH_N), s.id = asked, s.p = {{r.r(-200, 200), r.r(-200, 200)}};
      mapRoom.ask(0, s, told);
    }
    if (asked % 83 == 0 && !T::map().stand.run.empty()) mapRoom.ask(0, T::anyTake(r), told);
    if (asked % 5 == 0) press(r);
    playOn(2);
    waited = mapRoom.todo.empty() ? 0 : waited + 2;
    longest = std::max(longest, waited);
    T::sound("while it is shaped");
  }
  gSeat->in = Input();
  mapRoom.flush();
  playOn(120);
  T::sound("afterwards");
  soundWorld("afterwards");
  const Edit *e = gLevel.find(id);
  check(e && fabsf(e->p.y - floorY(e->p.x, e->p.z, e->p.y) - over) < .02f,
        fmt("what stood on the land still does: %.2f", e ? e->p.y - floorY(e->p.x, e->p.z, e->p.y) - over : 0));
  printf("%d steps done, the slowest %.0f ms, the longest wait %d pictures; %d roads, %d houses\n", done, mapRoom.worst, longest, (int)T::map().road.size(),
         (int)T::map().house.size());
  for (auto &q : no) printf("  %4d %s\n", q.second, q.first.c_str());
  const CellMap after = T::map();
  printf("%d of %d columns still stand\n", (int)after.stand.run.size(), (int)before.stand.run.size());
  check(!before.stand.run.empty() && after.stand.run.size() < before.stand.run.size(), "structures were taken away");
  std::string what;
  int back = 0, again = 0;
  MapStep s;
  s.what = MapStep::BACK;
  const bool all = mapRoom.done[0].size() < MapRoom::KEEP;
  while (T::now(s, &what)) back++, T::sound("while it is taken back");
  check(what == "there is nothing to undo", "everything can be taken back: " + what);
  if (all) check(T::same(T::map(), before, what), "then the map is as it was: " + what);
  s.what = MapStep::AGAIN;
  while (T::now(s)) again++;
  check(again == back && T::same(T::map(), after, what), fmt("%d taken back, %d done again: ", back, again) + what);
  playOn(60);
  T::sound("at the end");
  // Whoever comes now lays out lanes, walks and parked cars on the land as it is. Those who were here have the same, also where only the land has changed.
  int others = 0, moved = 0;
  const auto rest = [] {
    for (int i = 0; i < 70; i++) mapRoom.step(1 / 60.f);
  };
  rest();
  for (int i = 0; i < 40; i++) {
    MapStep q;
    if (i % 4 || traffic.spot.empty())
      q = T::any(r, 5000 + i);
    else {
      Stroke k;  // under the street there is water, or land again: nobody parks on a bridge
      k.tool = Stroke::PAINT, k.cover = moved % 2 ? (int)MC_GRASS : (int)MC_WET, k.p = k.q = traffic.spot[(size_t)r.i((int)traffic.spot.size())].p, k.R = 14, k.amount = 1;
      q.id = 5000 + i, q.dab = {k};
    }
    const size_t spots = traffic.spot.size();
    T::now(q), rest();
    moved += traffic.spot.size() != spots;
    const uint32_t old = worldSum();
    traffic.relay(), life.relay();
    others += worldSum() != old;
  }
  check(!others, fmt("%d times somebody who comes later would have other places to park or to walk", others));
  printf("%d times there were more or fewer places to park\n", moved);
  testRepeat(r, before);
  T::above();
  check(glGetError() == GL_NO_ERROR, "no OpenGL error");
  W.shut();
}

// Traffic and walkers on networks that somebody has drawn at random. Every one a minute.
// On a city of the program: the same without changing it, as a yardstick.
static void testNetworks(int seed, int maps, float seconds) {
  typedef ReshapeTest T;
  const bool city = gCity == MELBOURNE;
  if (city ? !readyCity() : !T::begin(seed)) return;
  int stuck = 0, met = 0, trips = 0, astray = 0, walkers = 0;
  float way = 0;
  std::map<std::string, int> refused;
  gEnv.hour = 17;
  for (int n = 0; n < maps; n++) {
    Rng r((uint32_t)(seed * 100 + n));
    MapStep s;
    s.what = MapStep::BACK;
    while (!city && T::now(s)) {}
    s.what = MapStep::ROAD;
    int roads = 0;
    for (int k = 0; !city && k < 80 && roads < 7; k++) {  // most lines at random are no good roads
      s.type = r.i(ROAD_TYPE_N), s.p = ShapingTest::anyLine(r, T::map());
      std::string why;
      const bool ok = s.p.size() > 1 && T::now(s, &why);
      roads += ok;
      if (!ok) refused[why]++;
    }
    const MapNode &c = cellMap().node[(size_t)r.i((int)cellMap().node.size())];
    gSeat->player->toFoot(Player::freeNear({c.x + 14, c.y, c.z + 14}, c.y + 1), 0);
    gSeat->in = Input();
    W.stream(gSeat->hero.p, {0, 0, 0}, true);
    playOn(2);
    std::vector<float> still(Traffic::AG, 0);
    std::vector<uint32_t> who(Traffic::AG, 0);
    std::set<std::pair<int, int>> pairs;
    float most = 0;
    int mostAt = -1;
    for (int f = 0; f < (int)(seconds * 60); f++) {
      if (!city && f == (int)(seconds * 30) && !mapRoom.done[0].empty()) {  // a road goes while there is traffic on it
        MapStep q;
        q.what = MapStep::RUB_ROAD, q.id = T::map().road.back().id;
        T::now(q);
        still.assign(Traffic::AG, 0);
      }
      playOn(1);
      if (f % 6) continue;
      if (!city) T::sound("on a drawn road");
      std::vector<int> on;
      for (int i = 0; i < Traffic::AG; i++) {
        const auto &a = traffic.ag[i];
        if (!a.on) continue;
        if (who[i] != a.gen) who[i] = a.gen, still[i] = 0;
        way += a.v * .1f;
        still[i] = a.v > .3f ? 0 : still[i] + .1f;
        if (still[i] > most) most = still[i], mostAt = i;
        if (const float d = cellMap().level(a.p.x, a.p.z, a.p.y) - a.p.y; a.age > .2f && a.st == Traffic::T_DRIVE && fabsf(d) > .8f)
          if (astray++ < 6) printf("  map %d, %.0f s: a %s is %.1f m under the road at %.0f %.0f, lane %d of %s\n", n, f / 60.f, VEH[a.kind].name, d, a.p.x, a.p.z, a.plan[0], gMap.road[gMap.lane[a.plan[0]].road].name);
        on.push_back(i);
      }
      for (size_t x = 0; x < on.size(); x++)
        for (size_t y = 0; y < x; y++) {
          const auto &a = traffic.ag[on[x]], &b = traffic.ag[on[y]];
          if (len2(a.p - b.p) > 100 || fabsf(a.p.y - b.p.y) > 2 || a.st != Traffic::T_DRIVE || b.st != Traffic::T_DRIVE) continue;
          if (boxesMeet(a.p, flat(a.dir), VEH[a.kind].half.x - .15f, VEH[a.kind].half.z - .15f, b.p, flat(b.dir), VEH[b.kind].half.x - .15f, VEH[b.kind].half.z - .15f))
            if (pairs.insert({std::max(on[x], on[y]), std::min(on[x], on[y])}).second && met < 12)
              printf("  map %d, %.0f s: %d and %d meet at %.0f %.0f\n", n, f / 60.f, on[x], on[y], a.p.x, a.p.z);
        }
      for (const auto &q : life.npc)
        if (q.on && q.mode == Life::M_WALK && q.link >= 0) {
          walkers++;
          const int cv = cellMap().cover(q.p.x, q.p.z);
          if (cv == MC_ROAD && life.net.link[q.link].kind == WalkNet::SIDE && cellMap().deck(q.p.x, q.p.z) < -100) trips++;
        }
    }
    met += (int)pairs.size();
    if (most > 50) {
      stuck++;
      const auto &a = traffic.ag[mostAt];
      printf("  map %d: %s stood still for %.0f s at %.0f %.0f, because of %c %d\n", n, VEH[a.kind].name, most, a.p.x, a.p.z, a.why ? a.why : '-', a.foe);
    }
    if (n % 10 == 9 || n + 1 == maps) printf("map %d: %d roads drawn, %d cars, longest stand %.0f s\n", n, roads, traffic.count(), most);
  }
  printf("%.1f km driven, %d pairs of cars met, %d stood for good, %.2f%% of the walkers on the road beside a footway\n", way / 1000, met, stuck,
         100.f * trips / std::max(1, walkers));
  for (auto &q : refused) printf("  %4d %s\n", q.second, q.first.c_str());
  check(way > 200 * maps, "there is traffic");
  check(met <= 1 + way / 60000, "cars keep apart");  // in Melbourne six pairs touch in 1,000 km, here ten
  check(!stuck, "nobody stands for good");
  check(!astray, "they are on top of their roads");
  check(trips < walkers / 50, "people keep to the footways");
  W.shut();
}
