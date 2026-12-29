// ---- a road passes over another without a junction, and roads with heights of their own ----
// LOOK=<folder>: pictures.
struct OverTest {
  EditTest T;
  std::string why;
  static CellMap &m() { return *gMapInUse.cells; }
  static MapStep high(int type, const std::vector<vec3> &p, std::vector<uint8_t> set = {}) {  // unless it is said otherwise, every height was chosen
    set.resize(p.size(), 1);
    return MapStep::high(type, p, set);
  }
  bool now(const MapStep &s) { return ReshapeTest::now(s, &why); }
  // Land that is flat, with no streets but those that the scene draws.
  static CellMap flat_(int seed) {
    CellMap m = freshMap(300 + seed, "OVER", 512);
    m.road.clear(), m.node.clear(), m.house.clear(), m.tree.clear(), m.place.trail.clear();
    for (size_t c = 0; c < m.y.size(); c++) m.y[c] = 4, m.flag[c] = MC_GRASS;
    m.under.clear(), m.base.clear();
    return m;
  }
  // The game runs only once, with one picture; from then on the map is changed below it.
  bool begin(int seed) {
    // Ambient getaway chases turn into gunfights: bullets release lane-bound cars and make walkers flee, unrelated to the crossing geometry.
    police.crookT = 1e9f;
    if (T.fb) {
      const bool ok = mapRoom.replace(flat_(seed));
      return mapRoom.forget(), Shaping(m()).own(), ok;
    }
    gLevel.on = true, gLevel.id = 0x0e52, gLevel.name = "OVER", gLevel.city = OWN_MAP;
    useMap(OWN_MAP, std::make_unique<CellMap>(flat_(seed)));
    T.dir = testFolder();
    saves.dir = T.dir;
    if (!openGL(T.fb)) return check(false, "OpenGL 4.1 is available"), false;
    R.budget = 1e9f;
    game.init();
    front.leave();
    game.mode = Game::PLAY;
    gSeat->in = Input();
    Shaping(m()).own();  // as after the first change of any kind
    return true;
  }
  static vec3 on(const MapRoad &r, float s, vec3 *dir) {
    size_t k = 1;
    while (k + 1 < r.p.size() && s > len(flat(r.p[k] - r.p[k - 1]))) s -= len(flat(r.p[k] - r.p[k - 1])), k++;
    const vec3 e = r.p[k] - r.p[k - 1];
    return *dir = norm(flat(e)), r.p[k - 1] + e * (s / std::max(.01f, len(flat(e))));
  }
  struct Seen {
    int cars = 0, walkers = 0, buses = 0, across = 0, walked = 0;  // looks at them near the crossing; across: how many got from one side of it to the other
    float under = 0;                                               // the tallest that passed below
  };
  // A police chase rams whoever is in its way, on any street: is a car here that drives, but is not one of the traffic?
  static bool chase(vec3 p) {
    for (const auto &v : cars.v) {
      if (!v.on || len(v.v) < 1 || len(v.p - p) > 9) continue;
      bool own = false;
      for (const auto &a : traffic.ag) own |= a.on && a.car == v.id;
      if (!own) return true;
    }
    return false;
  }
  // Ten minutes at the crossing. x: where, up and low: how high the two roads are there.
  void traffic_(const char *name, vec2 x, float low, float up, float minutes, vec3 dirLow, vec3 dirUp) {
    Seen o[2];
    int fell = 0, changed = 0, sank = 0, wrong = 0, waits = 0;
    float longest = 0;
    std::map<std::pair<int, uint32_t>, std::pair<int, float>> level, foot;  // who: on which level, and how far along when first seen
    std::map<int, float> still;
    std::set<int> left;
    std::set<std::pair<int, uint32_t>> seenOdd;
    int odd = 0, hits = 0;
    std::map<int, int> seenCar, seenFoot;  // when he was here last: whoever comes back after a round may well come by the other road
    const vec3 d[2] = {dirLow, dirUp};
    const float hs[2] = {low, up};
    auto which = [&](vec3 p) { return fabsf(p.y - low) < fabsf(p.y - up) ? 0 : 1; };
    for (int f = 0; f < (int)(minutes * 3600); f++) {
      std::map<int, vec3> was;
      for (const auto &n : life.npc)
        if (n.on) was[n.id] = n.p;
      playOn(1);
      for (const auto &n : life.npc) {  // how somebody left the deck
        if (!n.on || n.rag >= 0 || len(flat(n.p) - vec3{x.x, 0, x.y}) > 40) continue;
        const auto w = was.find(n.id);
        const vec3 p = w == was.end() ? n.p : w->second;
        const float e = cellMap().deck(p.x, p.z), g = cellMap().floor(n.p.x, n.p.z, n.p.y + .6f);
        if (n.p.y - g > 1 && left.insert(n.id).second && left.size() < 9)
          printf("  %s, %.1f s: number %d%s, mode %d, is %.2f m in the air: from %.2f %.2f %.2f (deck %.2f) to %.2f %.2f %.2f, footway %d\n", name, f / 60.f,
              n.id,
                 w == was.end() ? " (new)" : "", (int)n.mode, n.p.y - g, p.x, p.y, p.z, e, n.p.x, n.p.y, n.p.z, n.link);
      }
      if (f % 6) continue;
      if (f % 60 == 0) ReshapeTest::sound(name);
      for (int i = 0; i < Traffic::AG; i++) {
        const auto &a = traffic.ag[i];
        if (a.on && a.st != Traffic::T_DRIVE && len(flat(a.p) - vec3{x.x, 0, x.y}) < 40 && seenOdd.insert({i, a.gen}).second) {
          const bool rammed = chase(a.p);
          (rammed ? hits : odd)++;
          printf("  %s, %.0f s: a %s is not in its lane, but in state %d at %.1f %.2f %.1f%s\n", name, f / 60.f, VEH[a.kind].name, (int)a.st, a.p.x, a.p.y,
              a.p.z,
                 rammed ? ", rammed in a police chase" : "");
        }
        if (!a.on || a.st != Traffic::T_DRIVE) continue;
        const vec3 q = a.p - vec3{x.x, 0, x.y};
        const float r = len(flat(q));
        if (a.age > .3f && fabsf(cellMap().level(a.p.x, a.p.z, a.p.y) - a.p.y) > .8f && fell++ < 6)
          printf("  %s, %.0f s: a %s at %.1f %.2f %.1f is off its road: land %.2f, deck %.2f\n", name, f / 60.f, VEH[a.kind].name, a.p.x, a.p.y, a.p.z,
              cellMap().land(a.p.x, a.p.z), cellMap().deck(a.p.x, a.p.z));
        if (r > 28) continue;
        const int w = which(a.p);
        if (auto s = seenCar.insert({i, f}); !s.second && f - std::exchange(s.first->second, f) > 60) level.erase({i, a.gen});
        o[w].cars++, o[w].buses += a.kind == VK_BUS;
        if (!w && r < 9) o[0].under = std::max(o[0].under, VEH[a.kind].cy + VEH[a.kind].half.y);
        const float s = dot(q, d[w]);
        auto it = level.insert({{i, a.gen}, {w, s}});
        if (it.first->second.first != w && changed++ < 6) printf("  %s, %.0f s: a car went from one road to the other at %.1f %.2f %.1f\n", name, f / 60.f,
            a.p.x, a.p.y, a.p.z);
        if (!it.second && it.first->second.second * s < 0 && fabsf(s) > 14) o[w].across++, it.first->second.second = s;
        if (a.v > .3f || r > 24) still[i] = 0;
        else {
          still[i] += .1f, longest = std::max(longest, still[i]);
          // Cabs and vans stop by themselves, and others wait behind them. Without any of that there is no reason to stand here: no junction is near.
          int first = i;
          for (int k = 0; k < 20 && traffic.ag[first].foe >= 0 && traffic.ag[first].foe < Traffic::AG; k++) first = traffic.ag[first].foe;
          const bool reason = traffic.ag[first].halt != Traffic::H_NONE || traffic.ag[first].st != Traffic::T_DRIVE || traffic.ag[first].foe >= 0 ||
              traffic.ag[first].v > .3f ||
                              traffic.ag[first].want > .5f;  // the last: he has just set somebody down, and drives off
          if (still[i] > 5 && still[i] < 5.15f && !reason) {
            const auto &z = traffic.ag[first];
            printf("  first is a %s, number %d at %.1f %.2f %.1f: speed %.2f, wants %.2f, %.1f s since a siren, gives way %.1f, waits %.1f, asks for lane %d, mind %.1f, lane %d, %.1f m along, %.1f aside\n", VEH[z.kind].name, first,
                   z.p.x, z.p.y, z.p.z, z.v, z.want, z.clear, z.give, z.wait, z.askLane, z.mindT, z.plan[0], z.s, z.lat);
          }
          if (still[i] > 5 && still[i] < 5.15f && !reason) waits++, printf("  %s, %.0f s: a %s on the %s road stands for 5 s, because of %c %d\n", name,
              f / 60.f, VEH[a.kind].name, w ? "upper" : "lower", a.why ? a.why : '-', a.foe);
        }
        if (a.foe >= 0 && a.v < .3f) {  // is it on the other road, what he waits for?
          float h = a.p.y;
          if (a.foe < Traffic::AG) h = traffic.ag[a.foe].p.y;
          else if (Traffic::isCar(a.foe) && a.foe - 1000 < VEH_MAX) h = cars.v[a.foe - 1000].p.y;
          else if (Traffic::isPerson(a.foe) && a.foe - 2000 < (int)std::size(life.npc)) h = life.npc[a.foe - 2000].p.y;
          wrong += fabsf(h - a.p.y) > 3.5f;
        }
      }
      for (const auto &n : life.npc) {
        if (!n.on || n.mode != Life::M_WALK) continue;
        const vec3 q = n.p - vec3{x.x, 0, x.y};
        if (len(flat(q)) > 28) continue;
        const int w = which(n.p);
        if (auto s = seenFoot.insert({n.id, f}); !s.second && f - std::exchange(s.first->second, f) > 60) foot.erase({n.id, 0});
        o[w].walkers++;
        const float s = dot(q, d[w]), g = floorY(n.p.x, n.p.z, n.p.y);
        if (n.p.y < g - 1 || fabsf(n.p.y - hs[w]) > 2) sank += sank < 1000;
        auto it = foot.insert({{n.id, 0}, {w, s}});
        if (it.first->second.first != w && changed++ < 6) printf("  %s, %.0f s: somebody on foot went from one road to the other at %.1f %.2f %.1f\n", name,
            f / 60.f, n.p.x, n.p.y, n.p.z);
        if (!it.second && it.first->second.second * s < 0 && fabsf(s) > 8) o[w].walked++, it.first->second.second = s;
      }
    }
    for (int w = 0; w < 2; w++)
      printf("%s, %s road: %d looks at cars, %d of them buses, %d drove through; %d at walkers, %d walked through%s\n", name, w ? "upper" : "lower", o[w].cars,
          o[w].buses, o[w].across,
             o[w].walkers, o[w].walked, w ? "" : fmt("; the tallest below was %.1f m", o[0].under).c_str());
    printf("%s: %d off the road, %d changed level, %d sank, %d waited for the other road, %d stood for 5 s, at most %.1f s\n", name, fell, changed, sank, wrong,
        waits, longest);
    for (int w = 0; w < 2; w++) check(o[w].across > 3 * minutes  /* it gets late */ && o[w].walked > minutes,
        fmt("%s: cars and walkers use the %s road", name, w ? "upper" : "lower"));
    check(!odd, fmt("%s: no car is knocked off its lane or turns round without a chase: %d, and %d in one", name, odd, hits));
    check(!fell && !sank, fmt("%s: nobody falls through", name));
    check(!changed, fmt("%s: nobody changes to the other road", name));
    check(!wrong && !waits, fmt("%s: nobody stops for what is on the other one", name));
  }
  // Two roads that cross at an angle, joined at their ends to a ring, so that there is somewhere to drive.
  bool crossing(int seed, float angle, float up, int typeLow, int typeUp) {
    if (!begin(seed)) return false;
    const float H = 190;
    auto road = [&](int type, const std::vector<vec2> &p) {
      MapStep s;
      s.what = MapStep::ROAD, s.type = type, s.p = p;
      const bool ok = now(s);
      check(ok, "a street on the ground can be drawn: " + why);
      return ok;
    };
    bool ok = road(1, {{-H, -H}, {H, -H}}) && road(1, {{H, -H}, {H, H}}) && road(1, {{H, H}, {-H, H}}) && road(1, {{-H, H}, {-H, -H}});
    ok = ok && road(typeLow, {{-H, 0}, {H, 0}});
    const float t = angle * PI / 180, k = tanf(t);
    // from the top of the ring to the bottom, and at that angle to the lower one where they cross
    const vec2 a{std::min(120.f, 130 / fabsf(k)), std::min(120 * fabsf(k), 130.f)}, u{cosf(t), sinf(t)};
    const float y = m().land(0, 0);
    const MapStep s = high(typeUp, {{-a.x, y, -H}, {-a.x, y, -a.y}, {-u.x * 45, y + up, -u.y * 45}, {u.x * 45, y + up, u.y * 45}, {a.x, y, a.y}, {a.x, y, H}},
        {0, 0, 1, 1, 0, 0});
    const int nodes = (int)m().node.size();
    const bool done = now(s);
    check(done, fmt("a road %.0f degrees across another, %.1f m above it: ", angle, up) + why);
    if (!ok || !done) return false;
    check((int)m().node.size() == nodes + 2 || (int)m().node.size() == nodes, fmt("no junction where they pass: %d new ones, and only on the ring",
        (int)m().node.size() - nodes));
    for (const MapNode &n : m().node) check(len(vec2{n.x, n.z}) > 60, "no junction near it");
    return true;
  }
  void pictures(const char *name, vec3 dirLow, vec3 dirUp, float up) {
    if (T.shots.empty()) return;
    const float y = m().land(0, 0);
    auto shot = [&](const char *what, vec3 eye, vec3 to) {
      for (int i = 0; i < 3; i++) W.stream(to, {0, 0, 0}, true), T.frames(3);
      if (game.mode == Game::PLAY) T.swap();
      T.aim(to, eye - to), T.look(fmt("over-%s-%s", name, what).c_str());
    };
    gEnv.hour = 13;
    shot("side", dirLow * 26.f + vec3{-dirLow.z, 0, dirLow.x} * -40.f + vec3{0, y + 9, 0}, {0, y + up * .5f, 0});
    shot("below", dirLow * -34.f + vec3{0, y + 2, 0}, {0, y + 2.5f, 0});
    shot("above", dirUp * -40.f + vec3{0, y + up + 3, 0}, {0, y + up, 0});
    shot("ramp", dirUp * -130.f + vec3{-dirUp.z, 0, dirUp.x} * 40.f + vec3{0, y + 22, 0}, dirUp * -70.f + vec3{0, y + 2, 0});
    if (game.mode != Game::PLAY) T.swap();
    gSeat->player->toFoot({12, y, 14}, 0);
    T.frames(2);
    front.openMap(true), game.mode = Game::PAUSE, T.frames(90), T.photo(fmt("over-%s-chart", name).c_str());
    front.leave(), game.mode = Game::PLAY, T.frames(2);
  }
  void trial(int seed, float minutes) {
    struct {
      const char *name;
      float angle, up;
      int low, high;
    } const ROW[] = {{"straight", 90, 6, 3, 1}, {"askew", 40, 5.2f, 2, 3}}  /* avenues, so that buses come */;
    for (const auto &q : ROW) {
      if (!crossing(seed, q.angle, q.up, q.low, q.high)) continue;
      const float t = q.angle * PI / 180, y = m().land(0, 0);
      const vec3 low{1, 0, 0}, up{cosf(t), 0, sinf(t)};
      check(fabsf(y - 4) < .1f && fabsf(m().deck(0, 0) - y - q.up) < .1f, fmt("one deck, one ground: %.2f %.2f", y, m().deck(0, 0)));
      float room = 99;
      for (float s = -30; s < 30; s += .5f)
        for (float o = -4; o <= 4; o += .5f)
          if (const float d = m().deck(s, o); d > -100 && d > y + 1) room = std::min(room, d - CellMap::DECK - m().land(s, o));
      printf("%s: %.2f m of room below, a bus is %.2f m high\n", q.name, room, VEH[VK_BUS].cy + VEH[VK_BUS].half.y);
      check(room > VEH[VK_BUS].cy + VEH[VK_BUS].half.y + .3f, "a bus fits underneath");
      // routes
      auto from = [&](vec3 d, float s, float h) { return vec3{d.x * s, y + h, d.z * s}; };
      for (int w = 0; w < 2; w++) {
        const vec3 d = w ? up : low;
        if (!w)
          for (const auto &v : {m().place.paint, m().place.stall, m().place.flat})
            for (const auto &p : v)
              if (len(flat(p.p)) < 60) printf("%s: a place that every map has stands at %.0f %.0f\n", q.name, p.p.x, p.p.z);
        const auto way = gMap.route(from(d, -45, w ? q.up : 0), from(d, 45, w ? q.up : 0), d);
        float off = 0, L = 0;
        for (size_t i = 0; i < way.size(); i++) off = std::max(off, fabsf(way[i].y - y - (w ? q.up : 0))), L += i ? len(way[i] - way[i - 1]) : 0;
        check(way.size() > 1 && off < 1 && L < 110, fmt("%s: the way along the %s road goes straight on: %.0f m, %.1f m off", q.name, w ? "upper" : "lower", L,
            off));
      }
      const auto way = gMap.route(from(low, -30, 0), from(up, 30, q.up), low);
      float L = 0;
      for (size_t i = 1; i < way.size(); i++) L += len(way[i] - way[i - 1]);
      check(way.size() > 1 && L > 200, fmt("%s: from one road to the other it is a long way round: %.0f m", q.name, L));
      W.stream({0, y, 0}, {0, 0, 0}, true);
      int lamps = 0, bad = 0, parked = 0;
      for (const auto &tl : W.tile)
        if (tl->state == Tile::LIVE)
          for (int i = tl->prop0; i < tl->prop0 + tl->nprop; i++) {
            const Prop &p = W.props[(size_t)i];
            if (p.kind != PR_LAMP) continue;
            lamps++;
            const float d = m().deck(p.p.x, p.p.z);
            bad += d > p.p.y + 1 && d < p.p.y + 9;
            bad += fabsf(m().level(p.p.x, p.p.z, p.p.y) - p.p.y) > .3f;
          }
      for (const auto &k : traffic.spot) {
        parked++;
        bad += m().deck(k.p.x, k.p.z) > -100 || fabsf(m().land(k.p.x, k.p.z) - k.p.y) > .2f;
      }
      printf("%s: %d lamps, %d places to park\n", q.name, lamps, parked);
      check(lamps > 10 && !bad, fmt("%s: lamps and parked cars stand where they belong: %d do not", q.name, bad));
      gSeat->player->toFoot({-22, y, 14}, 0);
      gSeat->in = Input();
      gEnv.hour = 17;
      W.stream(gSeat->hero.p, {0, 0, 0}, true);
      playOn(120 + (seed * 137) % 1800);  // another moment, so other traffic
      traffic_(q.name, {0, 0}, y, y + q.up, minutes, low, up);
      pictures(q.name, low, up, q.up);
    }
  }
  // ---- roads whose height is chosen point by point ----
  std::vector<std::vector<uint8_t>> sent;
  static MapStep of(int what) {
    MapStep s;
    return s.what = what, s;
  }
  static MapStep plain(int type, const std::vector<vec2> &p) {
    MapStep s = of(MapStep::ROAD);
    return s.type = type, s.p = p, s;
  }
  // The same land, bridges and network. Not by the digest: the rectangle that holds the decks stays as large as it was.
  static bool alike(const CellMap &a, const CellMap &b) {
    std::string no;
    auto text = [](CellMap m) { return m.next = 0, MapFile::text(m); };  // a number is never used twice, so that one goes on
    const bool ok = ReshapeTest::same(a, b, no) && text(a) == text(b) && a.base == b.base;
    if (!ok) printf("  not the same: %s\n", no.empty() ? "the text or the land below" : no.c_str());
    return ok;
  }
  // Every road lies on the ground or on its bridge, all along, and nothing is buried.
  static int loose(const char *when) {
    int bad = 0;
    for (const MapRoad &r : m().road)
      for (size_t k = 1; k < r.p.size(); k++) {
        const vec3 e = r.p[k] - r.p[k - 1];
        const int n = std::max(1, (int)(len(e) / 2));
        for (int i = 0; i <= n; i++) {
          const vec3 q = r.p[k - 1] + e * ((float)i / n);
          const float d = fabsf(m().level(q.x, q.z, q.y) - q.y);
          if (d > .6f && bad++ < 4) printf("  %s: road %d%s is %.2f m off at %.1f %.2f %.1f: land %.2f, deck %.2f\n", when, r.id, r.high ? " (high)" : "", d,
              q.x, q.y, q.z, m().land(q.x, q.z), m().deck(q.x, q.z));
        }
      }
    return bad;
  }
  void refused(const MapStep &s, const char *part, const std::string &what) {
    const uint32_t sum = MapRoom::sum();
    const bool ok = now(s);
    check(!ok && why.find(part) != std::string::npos, what + ": it says \"" + (ok ? "done" : why) + "\"");
    check(MapRoom::sum() == sum, what + ": nothing has changed");
    if (ok) now(of(MapStep::BACK));
  }
  void rules(int seed) {
    if (!begin(seed)) return;
    const CellMap start = m();
    sent.clear();
    mapRoom.told = [this](int seat, const MapStep &s) {
      StepS q;
      q.seat = seat, q.step = s;
      Writer w;
      pass(w, q);
      sent.push_back(w.b);
    };
    const float y = 4;
    const CellMap map0 = m();
    check(now(plain(2, {{-150, 0}, {150, 0}})), "a street on the ground: " + why);
    const CellMap map1 = m();
    check(now(high(1, {{0, y, -150}, {0, y + 7, -40}, {0, y + 7, 40}, {0, y, 150}})), "a bridge over it: " + why);
    const CellMap map2 = m();
    check(m().road.size() == 2 && m().node.size() == 4, "two roads and no junction");
    check(fabsf(m().deck(0, 0) - y - 7) < .1f && fabsf(m().land(0, 0) - y) < .1f, "both are there");
    check(!loose("a bridge"), "roads lie on what is there");
    check(now(of(MapStep::BACK)) && alike(m(), map1) && now(of(MapStep::BACK)) && alike(m(), map0), "both can be taken back");
    check(now(of(MapStep::AGAIN)) && now(of(MapStep::AGAIN)) && alike(m(), map2), "and done again");
    refused(high(1, {{60, y, -150}, {60, y + 4, -50}, {60, y + 4, 50}, {60, y, 150}}), "too close", "4 m above a street");
    refused(high(1, {{60, y, -80}, {60, y + 8, -20}, {60, y + 8, 60}, {60, y, 150}}), "too steep between", "8 m up in 60 m");
    refused(high(1, {{-150, y, 40}, {-50, y, 40}, {-40, y + 13, 20}, {60, y + 13, 20}, {150, y, 30}}), "", "far too steep, and through the bridge");
    refused(high(0, {{-200, y, -30}, {-50, y + 12.6f, -30}, {50, y + 12.6f, -30}, {200, y, -30}}), "over each other", "a bridge over a bridge");
    // Both levels can be joined, each where he points to it.
    const int nodes = (int)m().node.size();
    check(now(high(1, {{0, y + 7, 25}, {70, y + 7, 25}, {165, y, 60}})), "a road begins on the bridge: " + why);
    const MapRoad up = m().road.back();
    check(fabsf(up.p[0].y - y - 7) < .1f && (int)m().node.size() == nodes + 2, "at its height, with a junction there");
    check(now(high(1, {{-70, y, 0}, {-70, y, 90}}, {0, 1})), "one begins at the street below: " + why);
    check(fabsf(m().road.back().p[0].y - y) < .1f || fabsf(m().road.back().p.back().y - y) < .1f, "at its height");
    check(!loose("joined"), "roads lie on what is there");
    // Set at its ends only, and cut by a junction on its way: it stays up all along.
    check(now(high(1, {{-200, y + 9, 170}, {200, y + 9, 170}})) && fabsf(m().deck(-60, 170) - y - 9) < .1f, "two points are enough for a bridge: " + why);
    check(now(high(1, {{120, y + 9, 120}, {120, y + 9, 215}})) && fabsf(m().deck(120, 145) - y - 9) < .1f && fabsf(m().deck(120, 200) - y - 9) < .1f,
        "also across another bridge, with a junction: " + why);
    // An ordinary street that is drawn later goes through below, and meets the one on the ground.
    const int before = (int)m().node.size();
    check(now(plain(1, {{60, -120}, {60, -28}, {-60, -28}, {-60, -130}})), "an ordinary street passes below the bridge: " + why);
    check((int)m().node.size() == before + 2, "without a junction");
    check(!loose("below"), "roads lie on what is there");
    // The land may change below; the road stays.
    MapStep dig = of(MapStep::STROKES);
    Stroke k;
    k.tool = Stroke::RAISE, k.p = k.q = {0, y, 0}, k.R = 16, k.amount = -3, dig.id = 5, dig.dab = {k};
    check(now(dig) && !loose("dug"), "digging at the crossing moves neither road: " + why);
    refused(MapStep::deck({0, -10}, {1, -10}, 2, y + 14, false, 90), "over each other", "a deck by hand over the bridge");
    // How small an angle it may be.
    int passed = 0;
    for (float deg : {75.f, 50.f, 30.f, 20.f, 12.f}) {
      check(mapRoom.replace(start) && (mapRoom.forget(), now(plain(1, {{-200, 0}, {200, 0}}))), "a street to cross");
      const float t = deg * PI / 180;
      const vec2 u{cosf(t), sinf(t)};
      const bool ok = now(high(1, {{-u.x * 190, y, -u.y * 190}, {-u.x * 110, y + 6, -u.y * 110}, {u.x * 110, y + 6, u.y * 110}, {u.x * 190, y, u.y * 190}}));
      printf("across at %.0f degrees: %s\n", deg, ok ? "yes" : why.c_str());
      if (ok) passed++, check(!loose("at an angle") && m().node.size() == 4, "roads lie on what is there");
      check(ok || deg < 35, fmt("%.0f degrees are possible", deg));
    }
    // A level line in the air alone is a bridge; low above the ground it is a bank.
    check(mapRoom.replace(start), "from the start"), mapRoom.forget();
    check(now(high(1, {{-150, y + 2, 0}, {150, y + 2, 0}})) && m().deck(0, 0) < -100 && fabsf(m().land(0, 0) - y - 2) < .1f,
        fmt("2 m up is a bank: land %.2f, deck %.2f, ", m().land(0, 0), m().deck(0, 0)) + why);
    check(now(high(1, {{-150, y + 8, 60}, {150, y + 8, 60}})) && fabsf(m().deck(0, 60) - y - 8) < .1f && m().land(0, 60) < y + .1f,
        fmt("8 m up is a bridge: land %.2f, deck %.2f, ", m().land(0, 60), m().deck(0, 60)) + why);
    check(now(high(1, {{-150, y - 6, -90}, {-60, y - 6, -90}, {60, y - 6, -90}, {150, y - 6, -90}})) && fabsf(m().land(0, -90) - y + 6) < .1f,
        "6 m down is a cutting: " + why);
    check(now(plain(1, {{0, -200}, {0, -40}})), "and a street on the ground bridges it: " + why);
    check(m().deck(0, -90) > y - 1, "with a bridge"), check(!loose("a cutting"), "roads lie on what is there");
    mapRoom.told = nullptr;
  }
  static MapStep any(Rng &r) {
    std::vector<vec2> l = ShapingTest::anyLine(r, m());
    std::vector<vec3> p;
    std::vector<uint8_t> set;
    const float top = m().land(l[0].x, l[0].y) + r.r(-4, 14);
    for (vec2 q : l) {
      set.push_back(r.chance(.6f));
      p.push_back({q.x, set.back() ? r.chance(.7f) ? top : top + r.r(-4, 4) : m().level(q.x, q.y, r.r(-5, 20)), q.y});
    }
    return high(r.i(ROAD_TYPE_N), p, set);
  }
  // Everything at random: refused steps change nothing, a second player and the file have the same map, and all of it can be taken back.
  void random(int seed) {
    std::map<std::string, int> no;
    int drawn = 0, bridges = 0, over = 0, off = 0;
    double slow = 0;
    for (int n = 0; n < 12; n++) {
      Rng r((uint32_t)(seed * 100 + n));
      CellMap from = n % 2 ? flat_(seed) : freshMap(300 + seed, "OVER", 512);  // the same map as far as its number goes
      from.id = m().id;
      check(mapRoom.replace(from), "another beginning"), mapRoom.forget();
      Shaping(m()).own();
      sent.clear();
      mapRoom.told = [this](int seat, const MapStep &s) {
        StepS q;
        q.seat = seat, q.step = s;
        Writer w;
        pass(w, q);
        sent.push_back(w.b);
      };
      const CellMap begin_ = m();
      int did = 0;
      for (int k = 0; k < 60; k++) {
        const uint32_t was = MapRoom::sum();
        const CellMap before = m();
        MapStep s = r.chance(.65f) ? any(r) : plain(r.i(ROAD_TYPE_N), ShapingTest::anyLine(r, m()));
        if (r.chance(.12f) && !m().road.empty()) s = of(MapStep::RUB_ROAD), s.id = m().road[(size_t)r.i((int)m().road.size())].id;
        const double t = netNow();
        const bool ok = now(s);
        slow = std::max(slow, netNow() - t);
        if (!ok) no[why.substr(0, 40)]++, check(MapRoom::sum() == was, "a refused step changes nothing: " + why);
        else did++, drawn += s.what == MapStep::HIGH_ROAD;
        if (ok && r.chance(.2f)) check(now(of(MapStep::BACK)) && alike(m(), before) && now(of(MapStep::AGAIN)), "a step can be taken back: " + why);
      }
      off += loose(fmt("map %d", n).c_str());
      for (const MapRoad &q : m().road)
        for (vec3 p : q.p)
          if (q.high && fabsf(m().deck(p.x, p.z) - p.y) < 1) bridges++, over += (m().coverAt(m().cx(p.x), m().cz(p.z)) & 15) == MC_ROAD;
      mapRoom.told = nullptr;
      const uint32_t sum = MapRoom::sum();
      const CellMap end = m();
      CellMap back;
      check(MapFile::read(MapFile::write(end), back, why), "it can be written and read: " + why);
      check(digest(back) == sum, "and is the same");
      for (int i = 0; i < did; i++) now(of(MapStep::BACK));
      check(did > 50 || alike(m(), begin_), "all of it can be taken back");  // no more than 50 are kept
      check(mapRoom.replace(begin_), "a second player begins"), mapRoom.forget();
      int failed = 0;
      for (const auto &b : sent) {
        Reader in(b.data(), b.size());
        StepS q;
        pass(in, q);
        check(!in.bad, "the step arrives");
        mapRoom.ask(q.seat, q.step, [&](bool ok, const std::string &) { failed += !ok; });
      }
      mapRoom.flush();
      check(!failed && MapRoom::sum() == sum, fmt("a second player has the same map: %d steps failed", failed));
      // and one who begins with the file goes on in the same way
      CellMap a = end;
      const MapStep s = any(r);
      std::vector<vec2> at;
      std::vector<Shaping::Rise> up;
      if (s.rises(at, up)) Shaping(a).draw(at, s.type, up), Shaping(back).draw(at, s.type, up),
          check(digest(a) == digest(back), "the next road is the same on the map from the file");
    }
    printf("%d roads with heights, %d points of them on bridges, %d of those over a road, %d places off the road, %.0f ms at most\n", drawn, bridges, over, off,
        slow * 1000);
    for (const auto &q : no) printf("  %4d %s\n", q.second, q.first.c_str());
    check(drawn > 40 && bridges > 40 && over > 0, "there was something to test");
    check(!off, "every road lies on the ground or on its bridge");
  }
  void hostile(int seed) {
    if (!begin(seed)) return;
    check(now(plain(1, {{-150, 0}, {150, 0}})) && now(high(1, {{0, 4, -150}, {0, 11, -40}, {0, 11, 40}, {0, 4, 150}})), "a crossing: " + why);
    const float NONE_ = NAN, ENDLESS = INFINITY;
    auto bad = [&](std::vector<vec2> p, const char *what) {
      MapStep s = of(MapStep::HIGH_ROAD);
      s.type = 1, s.p = std::move(p);
      const uint32_t sum = MapRoom::sum();
      const CellMap was = m();
      check(!now(s) && MapRoom::sum() == sum, std::string("refused: ") + what);
      StepS q, back;
      q.step = s;
      Writer w;
      pass(w, q);
      Reader in(w.b.data(), w.b.size());
      pass(in, back);
      const bool ok = now(back.step);
      if (ok) now(of(MapStep::BACK));
      check(alike(m(), was), std::string("nor does it do harm over the network: ") + what);
    };
    bad({}, "nothing"), bad({{0, 60}}, "one value"), bad({{0, 60}, {4, 1}}, "one point"), bad({{0, 60}, {90, 60}, {4, 1}}, "an odd number");
    bad({{-90, 60}, {90, 60}, {NONE_, 1}, {4, 1}}, "no number for a height"), bad({{-90, 60}, {90, 60}, {ENDLESS, 1}, {4, 1}}, "an endless height");
    bad({{-90, 60}, {90, 60}, {-21, 1}, {4, 1}}, "too deep"), bad({{-90, 60}, {90, 60}, {201, 1}, {4, 1}}, "too high");
    bad({{-90, 60}, {90, 60}, {4, .5f}, {4, 1}}, "half a mark"), bad({{-90, 60}, {90, 60}, {4, NONE_}, {4, 1}}, "no number for a mark");
    bad({{NONE_, 60}, {90, 60}, {4, 1}, {4, 1}}, "no number for a place"), bad({{-3999, 60}, {3999, 60}, {4, 1}, {4, 1}}, "far outside");
    MapStep s = high(1, {{-90, 4, 60}, {90, 4, 60}});
    s.type = 31;
    const uint32_t sum = MapRoom::sum();
    check(!now(s) && MapRoom::sum() == sum, "refused: no such road");
    Rng r(seed);
    for (int i = 0; i < 300; i++) {  // whatever it is, it ends well
      MapStep q = any(r);
      for (vec2 &p : q.p)
        if (r.chance(.1f)) (r.i(2) ? p.x : p.y) = r.i(3) ? r.r(-300, 300) : r.i(2) ? 1e30f : NONE_;
      if (now(q)) check(!loose("anything"), "a road that is built is a good one"), now(of(MapStep::BACK));
    }
    // Files: heights that are none, and a road with heights anywhere.
    const std::string text = MapFile::text(m());
    check(text.find("high-road ") != std::string::npos, "the file says which it is");
    int read = 0;
    for (int i = 0; i < 200; i++) {
      CellMap a = m(), b;
      MapRoad &q = a.road[(size_t)r.i((int)a.road.size())];
      vec3 &p = q.p[(size_t)r.i((int)q.p.size())];
      const float v = r.i(4) ? r.r(-60, 260) : r.i(2) ? 1e9f : NONE_;
      (r.i(3) ? p.y : r.i(2) ? p.x : p.z) = v;
      if (r.chance(.3f)) q.high = q.made = !q.high;
      std::string no;
      if (!MapFile::read(MapFile::write(a), b, no)) continue;
      read++;
      Shaping k(b);
      Stroke t;
      t.tool = Stroke::RAISE, t.p = t.q = {0, 4, 0}, t.R = 24, t.amount = 1;
      k.stroke(t), k.draw({{-120, -80}, {120, 80}}, 1);  // it can be worked with
    }
    printf("%d of 200 damaged files could be read, and be worked with\n", read);
  }
  // With the keys, as a person does it.
  void keys(int seed) {
    if (!begin(seed)) return;
    check(now(plain(1, {{-150, 0}, {150, 0}})), "a street: " + why);
    T.frames(5);
    if (game.mode == Game::PLAY) T.swap();
    check(game.mode == Game::EDIT, "he builds");
    T.tool(Editor::ROADS);
    for (size_t i = 0; i < MapTool::tools().size(); i++)
      if (MapTool::tools()[i].kind == MapTool::LINE && MapTool::tools()[i].type == 1) editor.map.choose((int)i);
    check(editor.map.roads(), "a street is in his hand");
    auto at = [&](vec3 p) { T.aim(p, {-6, 14, -6}); };
    auto click = [&] { gSeat->in.hit[K_FIRE] = true, T.frames(1); };
    at({0, 4, -140}), click();
    check(editor.map.p.size() == 1 && !editor.map.rises(), "the first point is on the ground");
    at({0, 4, -40});
    T.tap(K_OLLIE);
    check(editor.map.locked && fabsf(editor.map.lock - 4) < .3f, fmt("SPACE locks the height of the ground: %.2f", editor.map.lock));
    gSeat->in.down[K_MANUAL] = true;
    for (int i = 0; i < 7; i++) T.tap(K_HORN);
    gSeat->in.down[K_MANUAL] = false;
    const float y = editor.map.lock;
    check(fabsf(y - 11) < .3f, fmt("SHIFT with the key for up goes by whole metres: %.2f", y));
    at({0, y, -40}), click();
    at({0, y, 40}), T.look("over-keys"), click();
    check(editor.map.p.size() == 3 && editor.map.set_(2) && len(editor.map.p[2] - vec3{0, y, 40}) < .5f, "points lie in the plane of that height");
    at({0, y, 70});
    check(MapTool::steep(editor.map.route(true, {0, y, 70}), 3) < .01f, "level so far");
    T.tap(K_OLLIE);
    check(!editor.map.locked, "SPACE lets go of it");
    at({0, 4, 70});
    const MapTool::Way w = editor.map.route(true, {0, 4, 70});
    check(MapTool::steep(w, w.p.size() - 1) > .1f && editor.panel().worry.find("steep") != std::string::npos, "down in 30 m is too steep, and he is told");
    T.aim({0, 6, 55}, {-24, 14, -24}), T.look("over-keys-steep");
    at({0, 4, 140}), click();
    check(editor.panel().worry.empty(), "down in 100 m is not: " + editor.panel().worry);
    const size_t roads = m().road.size();
    T.tap(K_ENTER);
    // not while a worker reads the land
    for (int i = 0; i < 600 && m().road.size() == roads; i++) T.frames(1), std::this_thread::sleep_for(std::chrono::milliseconds(2));
    T.frames(5);
    check(m().road.size() == roads + 1 && editor.map.p.empty(), "F builds it: " + editor.say);
    check(m().road.back().high && fabsf(m().deck(0, 0) - y) < .1f && fabsf(m().land(0, 0) - 4) < .1f, "a bridge over the street");
    W.stream({0, 4, 0}, {0, 0, 0}, true), T.frames(6), W.stream({0, 4, 0}, {0, 0, 0}, true), T.aim({0, y - 2, 0}, {-34, 14, -30}), T.look("over-keys-built");
    T.swap();
  }
};
static void testOver(int seed, float minutes) {
  OverTest o;
  if (const char *l = getenv("LOOK")) o.T.shots = l;
  o.trial(seed, minutes);
  o.rules(seed), o.random(seed), o.hostile(seed), o.keys(seed);
  check(glGetError() == GL_NO_ERROR, "no OpenGL error");
  W.shut();
}
