// ============================================================================
//  21b. THE MAP ROOM
//      Changes the map while people drive and walk on it. MapEdit (in
//      city/05q_map_steps.inc) carries out a step; here is what the
//      running game has to do about it: wait until no worker reads the map,
//      build the tiles again, lay out roads and walks anew, and lift whatever
//      stands on the ground. Everybody who plays together does the same steps
//      in the same order, so that all have the same map.
// ============================================================================
struct MapRoom : MapEdit {
  static_assert(HANDS == SEATS, "everybody who plays can build");
  typedef std::function<void(bool, const std::string &why)> Then;
  struct Wish {
    int seat;
    MapStep step;
    Then then;
    std::function<void()> also;  // something else that has to wait for its turn, instead of a step
    long at = 0;                 // Workshop::steps when it was asked for: what comes last is what he did last, however long this waits
  };
  static constexpr float LINGER = .8f;  // seconds without a stroke before the walks are laid out on the new land
  std::deque<Wish> todo;
  int version = 0;         // changes with every step
  float walkT = 0;
  bool dirty = false;      // something is not in the file yet
  bool away = false;       // whoever sits at this computer flies about and builds
  double worst = 0;        // milliseconds that a step took, for tests
  std::function<void()> laid;  // called when lanes, links and parked cars have other numbers now
  std::function<void(int seat, const MapStep &)> told;  // called after every step that was done: the host passes it on

  static bool can() { return gCity == OWN_MAP && gMapInUse.cells; }
  void ask(int seat, MapStep s, Then t = nullptr) { todo.push_back({seat, std::move(s), std::move(t), nullptr, ++Workshop::steps}); }
  void next(int seat, MapStep s, Then t, long at) { todo.push_front({seat, std::move(s), std::move(t), nullptr, at}); }  // before all that wait
  void after(std::function<void()> f, int seat = -1) { todo.push_back({seat, {}, nullptr, std::move(f), 0}); }
  bool waiting(int seat) const {  // is something that he asked for still to come?
    return std::any_of(todo.begin(), todo.end(), [&](const Wish &w) { return w.seat == seat; });
  }
  // Once per frame, before the tiles are looked after.
  void step(float dt) {
    if (!gGuest && walkT > 0 && todo.empty() && (walkT -= dt) <= 0) layOut();
    if (todo.empty()) return;
    W.hush = true;
    if (!W.still()) return;
    chart.settle();
    while (!todo.empty()) {
      Wish w = std::move(todo.front());
      todo.pop_front();
      if (w.also) {
        w.also();
        continue;
      }
      std::string why;
      const auto t = std::chrono::steady_clock::now();
      const bool ok = apply(w.seat, w.step, w.at, why);
      worst = std::max(worst, std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t).count());
      if (ok && told) told(w.seat, w.step);
      if (w.then) w.then(ok, why);
    }
    W.hush = false;
  }
  // Walks and places to park as somebody finds them who comes now and lays out all of it. The host says when: they are known by their numbers, so everybody
  // has to do it between the same two steps.
  void layOut() {
    walkT = 0;
    const bool walks = life.relay(), places_ = traffic.respot();
    if (walks || places_) {
      if (laid) laid();
      recd.forget();
    }
    MapStep s;
    s.what = MapStep::LAID;
    if (told) told(0, s);
  }
  void flush() {  // now, however long it takes
    while (!todo.empty()) {
      step(0);
      if (!todo.empty()) std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
  }

  // The same number on two computers: they have the same land, roads and houses.
  static uint32_t sum() {
    const CellMap &m = cellMap();
    const std::string t = MapFile::text(m);
    const std::vector<uint8_t> c = m.pack(), b = m.base.empty() ? std::vector<uint8_t>() : m.packBase(), w = m.packPool(), e = m.packBlend();
    return crc32((const uint8_t *)t.data(), t.size()) ^ crc32(c.data(), c.size()) * 3 ^ crc32(b.data(), b.size()) * 5 ^ crc32(w.data(), w.size()) * 7 ^
           crc32(e.data(), e.size()) * 9;
  }
  // Another state of the map in use, from the host. False if it is not that map.
  bool replace(CellMap to) {
    CellMap &m = *gMapInUse.cells;
    if (!can() || to.id != m.id || to.GX != m.GX || to.GZ != m.GZ || to.X0 != m.X0 || to.Z0 != m.Z0) return false;
    const Stands old = stands();
    m = std::move(to);
    mapChanged();
    version++, net = ++nets;
    forget();
    const CellRect all{0, 0, m.GX - 1, m.GZ - 1};
    lift(old, all);
    places.stand();
    W.reland((float)m.X0, (float)m.X0 + m.GX, (float)m.Z0, (float)m.Z0 + m.GZ);
    relay();
    return true;
  }

  // ---- one step ----
  // Everything that stands on the ground, and how high that is there.
  struct Stands {
    struct Body {
      vec3 *p;
      float h, *floor;
      bool air;  // he jumps, or stands on something: the land does not take him along, but it does not swallow him either
    };
    std::vector<Body> body;
    std::vector<std::pair<Ragdoll *, float>> fallen;  // they lie where their joints are
    std::vector<std::pair<int, float>> edit;    // things of the level, by number
    std::vector<std::pair<Edit *, float>> old;  // and as they are remembered by undo, which goes on working like this
  };
  static Stands stands() {
    const CellMap &m = cellMap();
    Stands o;
    auto add = [&](vec3 &p, float *floor = nullptr) {
      const float h = m.floor(p.x, p.z, p.y + 1);
      o.body.push_back({&p, h, floor, fabsf(p.y - h) >= 2});
    };
    for (Seat &s : seats()) {
      add(s.hero.p);
      add(s.sk8->pos);
    }
    for (Vehicle &c : cars.v)
      if (c.on) add(c.p);
    for (auto &n : life.npc)
      if (n.on) add(n.p, &n.gy);
    auto lies = [&](Ragdoll &q) {
      if (const float h = m.floor(q.p[J_PELVIS].x, q.p[J_PELVIS].z, q.p[J_PELVIS].y + 1); q.on && fabsf(q.p[J_PELVIS].y - h) < 2) o.fallen.push_back({&q, h});
    };
    for (Seat &s : seats()) lies(s.player->rag);
    for (Ragdoll &q : life.rag) lies(q);
    for (Ragdoll &q : police.rag) lies(q);
    if (gGuest) return o;  // the host says where they are
    for (const Edit &e : gLevel.list)
      if (e.placed()) o.edit.push_back({e.id, m.level(e.p.x, e.p.z, e.p.y)});
    workshop.eachPast([&](Edit &e) {
      if (e.placed()) o.old.push_back({&e, m.level(e.p.x, e.p.z, e.p.y)});
    });
    return o;
  }
  // Whether one of the players is where blocks would come. Only the host asks: he alone knows where everybody is.
  bool inTheWay(const std::vector<Blocks::Range> &v) const override {
    if (gGuest) return false;
    const CellMap &m = cellMap();
    for (const Seat &s : seats()) {
      if (s.viewer.builds || (s.front() && away)) continue;  // he gets a free place when he comes back: see Building::arrive
      const vec3 p = s.hero.p;
      const float R = s.hero.mode == PM_CAR ? 2.4f : .45f;
      for (const Blocks::Range &q : v) {
        const float x = m.X0 + q.i + .5f - p.x, z = m.Z0 + q.j + .5f - p.z;
        if (fabsf(x) < R + .5f && fabsf(z) < R + .5f && m.Y0 + q.b * .5f > p.y + .05f && m.Y0 + q.a * .5f < p.y + 1.9f) return true;
      }
    }
    return false;
  }
  bool inTheWay(const Decks::Change &c) const override {  // a new deck may come under somebody's feet, but not through his body
    if (gGuest) return false;
    const CellMap &m = cellMap();
    for (const Seat &s : seats()) {
      if (s.viewer.builds || (s.front() && away)) continue;
      const vec3 p = s.hero.p;
      const float R = s.hero.mode == PM_CAR ? 2.4f : .45f;
      for (const Decks::Cell &q : c)
        if (q.o1 && fabsf(m.X0 + q.i + .5f - p.x) < R + .5f && fabsf(m.Z0 + q.j + .5f - p.z) < R + .5f && !(q.o0 && fabsf(q.y0 - p.y) < 1) && q.y1 > p.y + .3f &&
            q.y1 - CellMap::DECK < p.y + 1.9f)
          return true;
    }
    return false;
  }
  bool inTheWay(const MapHouse &h) const override {
    if (gGuest) return false;
    for (const Seat &s : seats())
      if (!s.viewer.builds && !(s.front() && away) && fabsf(s.hero.p.y - h.y) < h.h + 3 && Shaping::touches(h, at(s.hero.p), 2)) return true;
    return false;
  }
  static MapRoad at(vec3 p) {  // as a road of one point, which is what touches() takes
    MapRoad r{};
    return r.p = {p}, r;
  }
  // Whoever stands on the roof of a house stays on it, however high that is now.
  static void roofs(const Homes::Change &c, bool back) {
    if (gGuest) return;
    for (const auto &q : c) {
      const MapHouse &h = back ? q.second : q.first;
      const float was = h.y + CityPlan::melLot(h).H, up = h.y + CityPlan::melLot(back ? q.first : q.second).H - was;
      auto lift_ = [&](vec3 &p) {
        if (p.y > was - 1 && p.y < was + 4 && Shaping::inside(h, {p.x, p.z})) p.y += up;
      };
      for (Seat &s : seats()) lift_(s.hero.p), lift_(s.sk8->pos);
      for (Vehicle &v : cars.v)
        if (v.on) lift_(v.p);
      for (auto &n : life.npc)
        if (n.on) lift_(n.p);
    }
  }
  // Whoever is in a block now gets on top of it.
  static void free(const CellRect &r) {
    if (gGuest || r.none()) return;
    const CellMap &m = cellMap();
    auto top = [&](vec3 p) {
      const int i = m.cx(p.x), j = m.cz(p.z);
      float y = p.y;
      if (i < r.i0 || i > r.i1 || j < r.j0 || j > r.j1) return y;
      for (const CellMap::Columns *c : {&m.stand, &m.thin})
        for (uint32_t n = c->first[j * m.GX + i]; n < c->first[j * m.GX + i + 1]; n++)
          if (m.Y0 + c->run[n].b * .5f > y + .3f && m.Y0 + c->run[n].a * .5f < y + 1.7f) y = m.Y0 + c->run[n].b * .5f;
      return y;
    };
    auto up = [&](vec3 &p) { p.y = top(p); };
    for (Seat &s : seats()) up(s.hero.p), up(s.sk8->pos);
    for (Vehicle &c : cars.v)
      if (c.on) c.p.y = std::max({top(c.p), top(c.p + yawDir(c.yaw()) * 1.8f), top(c.p - yawDir(c.yaw()) * 1.8f)});
    for (auto &n : life.npc)
      if (n.on) n.p.y = top(n.p), n.gy = std::max(n.gy, n.p.y);
  }
  static void lift(const Stands &o, const CellRect &r) {
    const CellMap &m = cellMap();
    auto in = [&](vec3 p) { return m.cx(p.x) >= r.i0 - 1 && m.cx(p.x) <= r.i1 + 1 && m.cz(p.z) >= r.j0 - 1 && m.cz(p.z) <= r.j1 + 1; };
    // How far up it is out of the land, or onto a bridge that has come where his legs are.
    auto out = [&](vec3 p) { return std::max(0.f, m.floor(p.x, p.z, p.y + 1) - p.y); };
    for (const auto &q : o.body)
      if (in(*q.p)) {
        float d = q.air ? 0 : m.level(q.p->x, q.p->z, q.h) - q.h;
        d += out(*q.p + vec3{0, d, 0});
        q.p->y += d;
        if (q.floor) *q.floor += d;
      }
    for (const auto &q : o.fallen)
      if (Ragdoll &g = *q.first; in(g.p[J_PELVIS])) {
        float d = m.level(g.p[J_PELVIS].x, g.p[J_PELVIS].z, q.second) - q.second;
        d += out(g.p[J_PELVIS] + vec3{0, d, 0});
        for (int i = 0; i < J_N; i++) g.p[i].y += d, g.q[i].y += d, g.lie.j[i].y += d;
        g.foot.y += d;
      }
    auto moved = [&](Edit &e, float h) {
      const float d = m.level(e.p.x, e.p.z, h) - h;
      if (!in(e.p) || fabsf(d) < 1e-4f) return false;
      Edit k = e;
      k.p.y += d;
      if (Level::check(k)) return false;
      e = k;
      return true;
    };
    for (const auto &q : o.edit)
      if (const Edit *old = gLevel.find(q.first))
        if (Edit e = *old; moved(e, q.second)) workshop.now(e.id, {e, true}), workshop.dirty = true;
    for (const auto &q : o.old) moved(*q.first, q.second);
  }
  bool apply(int seat, const MapStep &s, long at, std::string &why) {
    if (!can()) return why = "this city cannot be changed", false;
    if (s.what == MapStep::LAID) return layOut(), true;
    CellMap &m = *gMapInUse.cells;
    Done q;
    if (s.what == MapStep::FORGET || s.what == MapStep::DROP || s.what == MapStep::GIVE) return change(m, seat, s, at, q, why);  // the map stays as it is
    const Stands old = stands();
    const bool ok = change(m, seat, s, at, q, why);
    if (q.drop && told) {  // a step that failed is not passed on, but the others have to forget this one as well
      MapStep t;
      t.what = MapStep::DROP, t.id = s.what == MapStep::AGAIN;
      told(seat, t);
    }
    if (!ok) return false;
    if (q.home) roofs(*q.home, q.back);
    mapChanged();
    version++, dirty = true;
    lift(old, q.changed);
    if (q.fills) free(q.changed);
    places.stand();
    const CellRect r = q.changed.wider(q.tall ? 44 : Kit::MEL_BORDER + 1);  // walls: 21 cells of the coarser picture, see MelRound
    const float x0 = (float)m.X0 + r.i0, x1 = (float)m.X0 + r.i1 + 1, z0 = (float)m.Z0 + r.j0, z1 = (float)m.Z0 + r.j1 + 1;
    if (!r.none()) W.reland(x0, x1, z0, z1);
    if (!r.none() && !q.net) life.net.follow(x0, x1, z0, z1);
    if (q.net)
      relay();
    else
      walkT = LINGER;
    return true;
  }
  // Roads, houses or paths are others now.
  void relay() {
    gMap = RoadMap();
    gMap.build();
    layTramLines();
    streets = Streets();
    streets.init();
    traffic.relay();
    trams.relay();
    life.relay();
    signalArt.relay();
    chart.relay();
    if (laid) laid();
    recd.forget();  // it knows people far away by the walks they are on
  }
};
static MapRoom mapRoom;
