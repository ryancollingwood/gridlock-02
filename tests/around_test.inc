// Wreckage belongs to every player, not only to the first: cars crash beside somebody a kilometre away. harness around [seed] [seconds] [players]
struct AroundTest {
  int stage = 0, tries = 0;
  float t = 0;
  int parts[SEATS] = {};
  float way[SEATS] = {};  // the direction in which there is room for two cars
  Rng r;
  explicit AroundTest(int seed) : r(seed) {}
  static const int LAST = 3;

  static bool level(vec3 p, float y) { return Life::openGround(p) && fabsf(W.ground(p.x, p.z, y + 1).y - y) < .5f; }
  static bool roomFor(vec3 p, float &yaw) {  // two cars can meet 14 m from p
    for (int k = 0; k < 16; k++) {
      yaw = TAU * k / 16;
      const vec3 c = p + yawDir(yaw) * 14.f, u = yawDir(yaw + PI / 2);
      bool ok = true;
      for (float a = -11; ok && a <= 11; a += 1) ok = level(c + u * a, p.y) && level(c + u * a + yawDir(yaw), p.y) && level(c + u * a - yawDir(yaw), p.y);
      if (ok) return true;
    }
    return false;
  }
  vec3 somewhere() {
    for (;;) {
      const vec3 p = melbourne() ? vec3{r.r(-560, 290), 0, r.r(-450, 900)} : vec3{r.r(-1700, 1800), 0, r.r(-1300, 1000)};
      if (const int l = life.net.find(p, 14); l >= 0) return life.at(l).p;
    }
  }
  static void put(int k, vec3 p) {
    const Turn turn(gSeats[k]);
    gSeat->player->toFoot(p, 0);
    gSeat->hero.v = {0, 0, 0};
  }
  // Everybody stands by himself: the second a kilometre from the first, the others at least 250 m from everybody.
  void scatter() {
    std::vector<vec3> at;
    int tries = 0;
    while ((int)at.size() < gTaken && tries++ < 4000) {
      if (at.size() == 1 && tries % 200 == 199) at.clear();  // in the middle of the town nothing is that far away
      vec3 p = somewhere();
      bool ok = true;
      for (size_t i = 0; i < at.size(); i++) ok &= len(flat(p - at[i])) > (at.size() == 1 ? 1000 : 250);
      if (!ok) continue;
      W.stream(p, {0, 0, 0}, true);
      p = Player::freeNear(p, p.y + 1);
      if (roomFor(p, way[at.size()])) at.push_back(p);
    }
    check((int)at.size() == gTaken, "there is a place for everybody");
    for (size_t i = 0; i < at.size(); i++) put((int)i, at[i]);
  }
  static int partsNear(vec3 p) {
    int n = 0;
    for (const auto &o : debris.b) n += o.on && o.mesh >= 100 && len(o.c - p) < 190;
    return n;
  }
  void crash(int k) {
    const vec3 p = gSeats[k].hero.p, c = p + yawDir(way[k]) * 14.f, u = yawDir(way[k] + PI / 2);
    for (auto &o : cars.v)
      if (o.on && !isPlayer(o.driver) && len(o.p - c) < 16) cars.remove(o.id);
    for (float side : {-1.f, 1.f}) {
      const int i = cars.spawn(VK_SEDAN, onLand(c + u * (side * 7)) + vec3{0, .3f, 0}, way[k] - side * PI / 2, VM_SIM);
      check(i >= 0, "there is a car for the crash");
      if (i >= 0) cars.v[i].v = u * (side * -24);
    }
  }
  void next() { stage++, t = 0; }
  void step(float dt) {
    if (game.mode != Game::PLAY) return;
    t += dt;
    for (Seat &s : seats()) s.hero.hp = 1;
    switch (stage) {
      case 0:
        if (t < 1) break;
        scatter();
        next();
        break;
      case 1:  // two cars meet beside each of them
        if (t < 2) break;
        for (const Seat &s : seats()) crash(s.no());
        next();
        break;
      case 2:
        if (t < 1.5f) break;
        if (t - dt < 1.5f) {
          bool missed = false;  // something drove in between: once more
          for (const Seat &s : seats())
            if (!partsNear(s.hero.p) && tries < 4) crash(s.no()), missed = true;
          if (missed) {
            tries++;
            t = 0;
            break;
          }
          for (const Seat &s : seats()) {
            parts[s.no()] = partsNear(s.hero.p);
            check(parts[s.no()] > 0, fmt("cars lose something in a crash beside player %d", s.no()));
          }
        }
        if (t < 6.5f) break;
        for (const Seat &s : seats()) {
          const int n = partsNear(s.hero.p);
          printf("player %d, %4.0f m from the first: %d pieces after the crash, %d five seconds later\n", s.no(), len(s.hero.p - gSeats[0].hero.p), parts[s.no()], n);
          check(n >= parts[s.no()], fmt("the wreckage beside player %d stays", s.no()));
        }
        {  // more pieces than there is room for, far from everybody: those are the ones to do without
          vec3 p = somewhere();
          for (int k = 0; k < 9999 && fromSeats(p) < 200; k++) p = somewhere();
          int spare = 0, had = 0, left = 0;
          for (const auto &o : debris.b) spare += !o.on;
          for (const Seat &s : seats()) had += partsNear(s.hero.p);
          for (int k = 0; k < DEB_N + 5; k++) debris.add(PR_CONE, p, quat(), {0, .33f, 0}, {.17f, .33f, .17f}, 3, {0, 0, 0}, {0, 0, 0}, {1, 1, 1}, -1);
          for (const Seat &s : seats()) left += partsNear(s.hero.p);
          check(left >= had - !spare, "pieces beside a player are kept before those that nobody sees");  // if all places are taken, one has to go
          for (auto &o : debris.b)
            if (o.on && o.mesh == PR_CONE && len(o.c - p) < 5) o.on = false;
        }
        next();
        break;
    }
  }
  bool over() const { return stage == LAST; }
};
