// ---- streets that a level closes ----
struct ClosedTest {
  int road = -1, lane = -1;  // the street, and one of its lanes
  std::vector<int> ids;      // walls across it
  vec3 at, d;                // where they stand, along the street
  vec3 from, to, on;         // a way that leads through it: from the street before to the street behind; on: how he sets out
  bool stare = false;
  vec3 post, look;
  int vanished = 0, born = 0, meets = 0, turned = 0, backed = 0;
  std::map<uint32_t, vec3> was;
  std::map<uint32_t, int> state;
  struct Pose {
    bool in;
    vec3 p, f;
  };
  std::map<uint32_t, Pose> deep;  // who turns or backs: where he stood a moment ago, and was he in somebody there already?
  int rams = 0, hit = 0;

  // Straight, with a choice at its end, and no tram. two: cars come the other way as well.
  bool find(Rng &r, bool two) {
    const vec3 home = gSeat->hero.p;
    for (int k = 0; k < 60000; k++) {
      const int i = r.i((int)gMap.lane.size());
      const Lane &l = gMap.lane[(size_t)i];
      if (l.link || l.len < 75 || l.len > 190 || l.spd > 16 || l.next.empty() || len(flat(l.p[0] - home)) > 1300) continue;
      const Road &q = gMap.road[(size_t)l.road];
      if (q.back.empty() == two || q.hw > 11 || traffic.geo[(size_t)i].shut || traffic.geo[(size_t)i].ease < .6f) continue;
      if (len(l.p.back() - l.p[0]) < l.len - .3f || fabsf(l.p.back().y - l.p[0].y) > 3) continue;
      if (TrafficTest::density(i) * l.len < (cellLand() ? .8f : 1.6f)) continue;
      at = gMap.at(i, l.len * .62f, &d);
      vec3 p;
      bool tram = false;
      for (auto &t : tramLines())
        for (auto &u : t.run) tram |= nearWay(u.p, at, 30, p);
      if (tram || !nearWay(q.p, at, 20, p)) continue;
      const int a = TrafficTest::before(i);
      int b = -1;
      for (int n : l.next)
        if (gMap.lane[(size_t)n].turn == 0) b = gMap.lane[(size_t)n].next[0];
      if (a < 0 || b < 0) continue;
      from = gMap.at(a, gMap.lane[(size_t)a].len * .5f, &on), to = gMap.at(b, gMap.lane[(size_t)b].len * .5f);
      at = p, road = l.road, lane = i;
      if (!crosses(gMap.route(from, to, on))) continue;
      return true;
    }
    return false;
  }
  // A bus stop in a closed street stays one: a change of the land elsewhere must not lay out the traffic anew.
  void busStop() {
    int n = 0;
    ids.clear();
    for (size_t i = 0; i < traffic.stops.size() && n < 12; i++) {
      if (traffic.stops[i].empty() || traffic.geo[i].shut || cellMap().deck(gMap.at((int)i, 20).x, gMap.at((int)i, 20).z) > -100) continue;
      Edit e;
      e.what = PC_WALL, e.p = gMap.at((int)i, gMap.lane[i].len * .8f, &d), e.yaw = atan2f(d.x, -d.z), e.size = {5, 3, .4f};
      if (const int id = workshop.set(e)) ids.push_back(id), n++;
    }
    traffic.heed();
    int closed = 0;
    for (size_t i = 0; i < traffic.stops.size(); i++) closed += !traffic.stops[i].empty() && traffic.geo[i].shut;
    check(closed || !n, "a wall at a bus stop closes its lane");
    check(!traffic.respot(), "the places to park are as they were");
    printf("%d walls at bus stops, %d of them in a closed lane\n", n, closed);
    for (int id : ids) workshop.take(id);
    traffic.heed();
    ids.clear();
    // Somebody is moved to a place that is not loaded, while a change of the map waits.
    for (auto &t : W.tile)
      if (t->kind == TK_MEL && t->state == Tile::EMPTY) {
        W.hush = true;
        W.stream({(t->x0 + t->x1) / 2, 0, (t->z0 + t->z1) / 2}, {0, 0, 0});
        W.hush = false;
        check(t->state == Tile::LIVE, "the ground is there also while a change of the map waits");
        printf("loaded while a change waits\n");
        break;
      }
  }
  void wall() {
    const vec3 rt{-d.z, 0, d.x};
    const float half = gMap.road[(size_t)road].hw + 1;
    const int n = (int)ceilf(2 * half / 15);
    for (int i = 0; i < n; i++) {
      Edit e;
      e.what = PC_WALL;
      e.p = at + rt * (half * ((2 * i + 1.f) / n - 1));
      e.p.y = at.y;
      e.yaw = atan2f(rt.z, rt.x);
      e.size = {2 * half / n + .1f, 3, .4f};
      if (n == 1) check(worries(e) & WO_BLOCKS, "the editor says that this blocks the street");
      ids.push_back(workshop.set(e));
      check(ids.back(), std::string("a wall can be put there: ") + (workshop.why ? workshop.why : ""));
    }
  }
  bool in(const Traffic::Agent &a) const {  // on this street? Who has just got into an abandoned car is on no lane yet.
    return a.on && a.plan[0] >= 0 && !gMap.lane[(size_t)a.plan[0]].link && gMap.lane[(size_t)a.plan[0]].road == road;
  }
  int before() const {  // drivers on this street who have the wall in front of them, or had, if it stood there
    int n = 0;
    for (const Traffic::Agent &a : traffic.ag) {
      if (!in(a)) continue;
      const vec3 e = norm(flat(gMap.lane[(size_t)a.plan[0]].p.back() - gMap.lane[(size_t)a.plan[0]].p[0]));
      n += dot(at - a.p, e) > 0;
    }
    return n;
  }
  int street() const {
    int n = 0;
    for (const Traffic::Agent &a : traffic.ag) n += in(a);
    return n;
  }
  int moving() const {
    int m = 0;
    for (const Traffic::Agent &a : traffic.ag) m += a.on && fabsf(a.v) > 1 && len(flat(a.p - at)) > 60;
    return m;
  }
  // So many seconds; the average of drivers before the wall, and of those who move elsewhere.
  float all = 0;   // drivers on the whole street, on the average of the last run
  int past = 0;    // and how many drove past the place of the wall
  std::map<std::pair<uint32_t, size_t>, vec3> side;  // two cars that have left the same parking place have the same number
  void run(float seconds, float &here, float &there) {
    here = there = all = 0;
    past = 0;
    const int n = (int)(seconds * 60);
    for (int f = 0; f < n; f++) {
      if (len(flat(gSeat->hero.p - post)) > 1) gSeat->player->toFoot(post, 0);
      gSeat->in = Input();
      gEnv.hour = 13;  // at night there are fewer cars anyway, and all of this takes some hours
      if (stare) {
        const vec3 q = norm(flat(look - gSeat->hero.p));
        gSeat->hero.look = gSeat->viewer.look = q;
        gSeat->viewer.turnAll(atan2f(q.z, q.x));
      } else
        gSeat->in.mx = 3;  // he looks round, as people do
      if (gSeat->hero.heat > 0) police.clear();
      const int gone = (int)workshop.done.size();
      look0 = gSeat->hero.look;
      std::unordered_set<uint32_t> stood;  // cars that are there already: somebody may get into one that was parked
      for (const Vehicle &c : cars.v)
        if (c.on) stood.insert(c.gen);
      playOn(1);
      here += (float)before() / n, there += (float)moving() / n, all += (float)street() / n;
      std::map<uint32_t, vec3> now;
      for (const Traffic::Agent &a : traffic.ag)
        if (a.on) {
          now[a.gen] = a.p;
          if (in(a)) {
            const auto q = side.insert({{a.gen, (size_t)(&a - &traffic.ag[0])}, a.p}).first;  // (a new driver is not in his place in his first moment)
            past += (dot(a.p - at, d) > 0) != (dot(q->second - at, d) > 0) && len(a.p - q->second) < 3;
            q->second = a.p;
          }
          int &s = state[a.gen];
          if (a.st == Traffic::T_LEAVE && s != Traffic::T_LEAVE) (a.turnTo >= 0 ? turned : backed)++;
          s = a.st;
          if (a.st == Traffic::T_LEAVE && f % 4 == 0) {
            const bool in = into(a, a.p, a.dir);
            const auto q = deep.insert({a.gen, {in, a.p, a.dir}}).first;
            if (in && !q->second.in) into(a, q->second.p, q->second.f) ? hit++ : rams++;  // had he stood still, would the other be in him all the same?
            q->second = {in, a.p, a.dir};
          } else if (a.st != Traffic::T_LEAVE)
            deep.erase(a.gen);
          if (a.st == Traffic::T_LEAVE)
            for (int id : ids)
              if (const Edit *e = gLevel.find(id))
                meets += boxesMeet(a.p, a.dir, VEH[a.kind].half.x - .05f, VEH[a.kind].half.z - .05f, e->p, yawDir(e->yaw), e->box().hx, e->box().hz);
        }
      if (gone == seen && !was.empty()) {
        for (auto &q : was)
          if (!now.count(q.first) && len(flat(q.second - post)) < 150 && inView(q.second) && !taken(q.first))
            if (vanished++ < 4) printf("  %.1f s: one has vanished %.0f m away\n", f / 60.f, len(q.second - post));
        for (auto &q : now)  // in the first moment the wall that is gone may still have hidden the place
          if (!was.count(q.first) && !stood.count(q.first) && len(flat(q.second - post)) < 150 && f > 3 && inView(q.second) && len(flat(q.second - post)) > 1)
            if (born++ < 4) printf("  %.1f s: one has appeared %.0f m away\n", f / 60.f, len(q.second - post));
      }
      for (auto q = side.begin(); q != side.end();)
        q = traffic.ag[q->first.second].on && traffic.ag[q->first.second].gen == q->first.first ? std::next(q) : side.erase(q);
      seen = gone;
      was.swap(now);
    }
  }
  static bool into(const Traffic::Agent &a, vec3 at, vec3 dir) {  // would he, standing there, be more than 20 cm in another vehicle?
    const vec3 h = VEH[a.kind].half;
    auto meet = [&](vec3 p, vec3 f, float hx, float hz, float less) {
      return len(flat(p - at)) < 12 && fabsf(p.y - at.y) < 3 && boxesMeet(at, dir, h.x - less, h.z - less, p, f, hx, hz);
    };
    for (const Traffic::Agent &o : traffic.ag)
      if (o.on && &o != &a && meet(o.p, o.dir, VEH[o.kind].half.x, VEH[o.kind].half.z, .22f)) return true;
    for (const Vehicle &c : cars.v)
      if (c.on && c.gen != a.gen && c.mode != VM_RAIL && meet(c.p, norm(flat(c.fwd())), c.s().half.x, c.s().half.z, .22f)) return true;
    return false;
  }
  int seen = -1;
  vec3 look0;
  bool inView(vec3 p) const {  // before the tick and after it: he turns his head meanwhile
    const vec3 now = gSeat->hero.look;
    bool both = TrafficTest::seen(p);
    gSeat->hero.look = look0;
    both &= TrafficTest::seen(p);
    gSeat->hero.look = now;
    return both;
  }
  static bool taken(uint32_t gen) {  // not gone: it is a car like any other now
    for (const Vehicle &c : cars.v)
      if (c.on && c.gen == gen) return true;
    return false;
  }
  bool crosses(const std::vector<vec3> &way) const {
    for (size_t i = 1; i < way.size(); i++) {
      const vec3 e = flat(way[i] - way[i - 1]);
      const float L = len(e);
      if (L < .01f || fabsf(way[i].y - at.y) > 4) continue;
      if (boxesMeet(at, d, .3f, gMap.road[(size_t)road].hw, (way[i] + way[i - 1]) * .5f, e / L, L * .5f, .1f)) return true;
    }
    return false;
  }
  // Is there any way of open lanes from the street before to the one behind?
  bool round() const {
    float s;
    const int a = gMap.nearest(from, &s, on, false, 14), b = gMap.nearest(to, &s, on, false, 14);
    std::vector<int> q = {a};
    std::vector<bool> been(gMap.lane.size());
    for (size_t i = 0; a >= 0 && b >= 0 && i < q.size(); i++) {
      std::vector<int> on_ = gMap.lane[(size_t)q[i]].next;
      on_.push_back(gMap.lane[(size_t)q[i]].left), on_.push_back(gMap.lane[(size_t)q[i]].right);
      for (int n : on_)
        if (n >= 0 && !been[(size_t)n] && !gMap.shut->lane[(size_t)n]) been[(size_t)n] = true, q.push_back(n);
    }
    return b >= 0 && been[(size_t)b];
  }
  void play(Rng &r, bool two, bool stares) {
    *this = ClosedTest();
    stare = stares;
    const std::string what = std::string(two ? "a street with two directions" : "a one-way street") + (stares ? ", watched" : "");
    if (!find(r, two)) return check(false, "there is " + what);
    const Lane &l = gMap.lane[(size_t)lane];
    const vec3 rt{-d.z, 0, d.x};
    post = at - d * (stares ? 4.f : 10.f) + rt * (gMap.road[(size_t)road].hw + 1.2f);
    look = l.p[0];
    W.stream(post, {0, 0, 0}, true);
    post = Player::freeNear(onLand(post), at.y + 1.5f);
    gSeat->player->toFoot(post, 0);
    playOn(5);
    traffic.restart();
    post = gSeat->hero.p;
    float n0, m0, n1, m1, n2, m2, n3, m3;
    run(15, n0, m0);
    run(60, n0, m0);
    const float usual = all;
    const int through = past;
    std::vector<int> leg;
    float s0, s1;
    const int had = before();
    wall();
    traffic.heed();
    check(TrafficTest::shut(lane), what + ": its lanes are closed at once");
    const std::vector<vec3> way = gMap.route(from, to, on);
    const bool open = round();
    check(!way.empty() && (!open || !crosses(way)), what + ": the way to the other side leads round it");
    printf("%s, %.0f m, %s\n", what.c_str(), l.len, gMap.road[(size_t)road].name);
    if (!open) printf("  at the edge of the city: there is no other way\n");
    const bool found = streets.find(from, on, to, leg, s0, s1);
    check(found, what + ": and one for racers and the police");
    if (found) {
      const Streets::Way &q = streets.way[(size_t)road];
      for (size_t i = 0; i < leg.size(); i++)
        if (leg[i] >> 1 == road) {
          const float x = i ? 0 : s0, y = i + 1 == leg.size() ? s1 : q.len;
          check(!gMap.shut->between(road, leg[i] & 1 ? q.len - x : x, leg[i] & 1 ? q.len - y : y), what + ": which goes round it too");
        }
    }
    run(55, n1, m1);
    run(5, n1, m1);
    check(n1 <= 1, what + fmt(": a minute later it is empty: %d cars when the wall was put there, %.1f now", had, n1));
    run(60, n2, m2);
    check(n2 < .7f, what + fmt(": and it stays so (%.1f)", n2));
    check(!past, what + fmt(": nobody drives through the wall (%d)", past));
    check(m2 > m0 * .6f, what + fmt(": elsewhere traffic goes on: %.0f cars moved, now %.0f", m0, m2));
    for (int id : ids) workshop.take(id);
    traffic.heed();
    check(!TrafficTest::shut(lane) && !gMap.shut && TrafficTest::asBefore(), what + ": without the wall every lane is as it was");
    run(50, n3, m3);
    run(60, n3, m3);
    check(all > std::min(1.f, usual * .35f) && (past || !through),
          what + fmt(": and it fills again: %.1f cars before, %.1f after, %d and %d drove past", usual, all, through, past));
    check(!vanished && !born, what + fmt(": nobody vanishes (%d) or appears (%d) where he looks", vanished, born));
    check(!rams && !hit, what + fmt(": nobody who turns or backs drives into others (%d), nor they into him (%d)", rams, hit));
    check(!meets, what + fmt(": nobody backs or turns into the wall (%d)", meets));
    printf("%s: %.1f cars, %d when it was closed, %.1f after a minute, %.1f in the next, %.1f when open again (%d drove past, %d before); "
           "%d turned round, %d backed out\n", what.c_str(), n0, had, n1,
           n2, n3, past, through, turned, backed);
  }
};
// A new map has no street that is long enough and goes on at both ends, so it gets more of them. They drive on the left there; with an even seed on the right.
static void closedMap(int seed) {
  auto m = std::make_unique<CellMap>(freshMap(0xc105ed, "NEW TOWN", 1024));
  m->place.left = seed & 1;
  Shaping s(*m);
  const float R = 84, far_ = 316;  // R: its own streets make a square, as far from the middle as this
  auto street = [&](vec2 a, vec2 b) { check(s.draw({a, b}, 1) && s.draw({{a.y, a.x}, {b.y, b.x}}, 1), "a street can be drawn: " + s.why); };
  for (float x : {-far_, -200.f, 200.f, far_}) street({-far_, x}, {far_, x});
  for (float x : {-R, 0.f, R})
    for (float side : {-1.f, 1.f}) street({side * R, x}, {side * far_, x});
  useMap(OWN_MAP, std::move(m));
}
static void testClosed(int seed, bool fresh) {
  if (fresh) closedMap(seed);  // a new map has too few streets; a copy or a map from a file is played as it is
  gLevel = Level();
  gLevel.on = true, gLevel.id = 0xc105ed, gLevel.name = "CLOSED", gLevel.city = gCity;
  srand((unsigned)seed);
  if (!readyCity()) return;
  Rng r(seed);
  playOn(2);
  ClosedTest T;
  for (int n = 0; n < 2; n++) {
    if (!cellLand()) T.play(r, false, n);
    T.play(r, true, n);
  }
  if (cellLand()) T.busStop();
  snd.stop();
  W.shut();
}
