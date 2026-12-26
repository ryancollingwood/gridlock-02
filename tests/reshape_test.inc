// ---- the map changes while the game runs: steps 13 to 15 of the plan ----
struct ReshapeTest {
  static CellMap &map() { return *gMapInUse.cells; }
  static bool begin(int seed) {
    useMap(OWN_MAP, std::make_unique<CellMap>(freshMap(77 + seed, "TEST TOWN", 512)));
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
    low(gSeat->hero.p, .4f, fmt("the player (%d)", (int)gSeat->hero.mode));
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
    if (!ShapingTest::same(a, b, why)) return false;
    if (a.road.size() != b.road.size() || a.node.size() != b.node.size()) return why = "the roads", false;
    if (a.house.size() != b.house.size() || a.place.trail.size() != b.place.trail.size()) return why = "houses or paths", false;
    for (size_t i = 0; i < a.house.size(); i++)
      if (a.house[i].y != b.house[i].y) return why = "how high a house stands", false;
    return true;
  }
  static MapStep any(Rng &r, int pull) {
    MapStep s;
    const int k = r.i(10);
    if (k < 6) {
      s.id = pull;
      for (int i = 1 + r.i(4); i > 0; i--) s.dab.push_back(ShapingTest::anyStroke(r, map()));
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
};
static void testReshape(int seed) {
  typedef ReshapeTest T;
  if (!T::begin(seed)) return;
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
