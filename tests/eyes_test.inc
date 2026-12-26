// ---- what somebody is looking at ----
// Three players. People whom a job has left behind go when nobody sees it, and a car that the computer drives for a job glides along its route only when nobody
// is near or watching: also when that is the second player, and the first one is far away.
struct EyesTest {
  static void go(int n) {  // pictures
    for (int i = 0; i < n; i++) {
      for (Seat &s : seats()) {
        const Turn turn(s);
        s.hero.hp = 1;
        s.in = Input();
        if (s.hero.heat > 0) police.clear();
      }
      game.mode = Game::PLAY;
      game.advance(1 / 60.f);
    }
  }
  static void look(int k, vec3 at) {
    Seat &s = gSeats[k];
    const vec3 d = norm(flat(at - s.hero.p));
    s.hero.look = s.viewer.look = d;
    s.hero.yaw = atan2f(d.z, d.x);
  }
  static void stand(int k, vec3 p, vec3 at) {
    const Turn turn(gSeats[k]);
    W.stream(p, {0, 0, 0}, true);
    gSeat->player->toFoot(p, 0);
    gSeat->hero.v = {0, 0, 0};
    look(k, at);
  }
  static bool sees(int k, vec3 p) { return !unseenBy(gSeats[k].hero, p, 0); }
  // Somewhere so far from p that player 1 sees it from there. He is put there.
  static bool watch(vec3 p, float from) {
    for (int i = 0; i < 48; i++) {
      const vec3 q = onLand(p + yawDir(TAU * i / 48) * from);
      if (fabsf(q.y - p.y) > 3) continue;
      stand(1, q, p);
      go(1);
      look(1, p);
      if (len(flat(gSeats[1].hero.p - q)) < 1 && sees(1, p)) return true;
    }
    return false;
  }
  template <class F>
  static void everybody(F &&f) {  // of the story
    for (Job &j : missions.jobs)
      for (auto &a : j.act) f(a);
    for (int m = 0; m < (melbourne() ? (int)QUEST_N : DEF_N); m++) f(missions.host[m]);
  }
  static void nobody() {
    everybody([](CastMember &a) { a.on = false; });
  }
  static vec3 giver() { return melbourne() ? missions.post[Q_LOST] : DEF[3].at; }

  // The next job takes a place where nobody is left, or nobody whom a player sees.
  static void places_() {
    nobody();
    CastMember &a = missions.jobs[0].act[1];
    vec3 p;
    bool ok = false;
    for (int i = 0; i < 16 && !ok; i++) p = onLand(giver() + yawDir(TAU * i / 16) * 6.f), ok = watch(p, 8);
    check(ok, "there is a clear view from 8 m");
    a.put(C_LOTT, p, 0);
    const int far_ = melbourne() ? (int)Q_COFFEE : 1;
    missions.vacant().start(far_, 1u << 2);
    go(2);
    check(a.on && a.who == C_LOTT, "somebody from the last job stays when another player begins one");
    const Job *j = missions.jobOf(gSeats[2]);
    check(j && j != &missions.jobs[0] && j->act[0].on, "which has its people somewhere else");
    if (const Turn turn(gSeats[2]); j) missions.jobOf(gSeats[2])->quit("");
    for (Job &q : missions.jobs) q.act[1].put(C_LOTT, p, 0), q.act[0].on = false;
    look(1, p);
    missions.jobs[5].act[1].put(C_LOTT, p + vec3{900, 0, 0}, 0);
    check(&missions.vacant() == &missions.jobs[5], "with people everywhere, it takes the place of those whom nobody sees");
    missions.jobs[5].act[1].put(C_LOTT, p, 0);
    check(missions.vacant().cur < 0, "and any place rather than none");
  }
  // Whoever has work again after a job is not there twice, and does not jump back.
  static void comesBack() {
    nobody();
    const int m = melbourne() ? (int)Q_LOST : 3, who = melbourne() ? (int)C_PRIYA : (int)C_MO;
    stand(1, giver() + vec3{400, 0, 0}, giver());
    go(2);
    const vec3 home = onLand(giver());
    vec3 p = home;
    for (int i = 0; i < 16; i++)  // with nothing between them
      if (p = onLand(home + yawDir(TAU * i / 16) * 9.f); fabsf(p.y - home.y) < .5f && W.clear(p + vec3{0, 1, 0}, home + vec3{0, 1, 0}) && watch(p, 9)) break;
    nobody();
    missions.jobs[3].act[2].put(who, p, 0);
    look(1, p);
    vec3 was = p;
    int two = 0, none = 0, jumps = 0;
    for (int f = 0; f < 900; f++) {
      go(1);
      look(1, was);
      int n = 0;
      vec3 at = was;
      everybody([&](CastMember &a) {
        if (a.on && a.who == who) n++, at = a.p;
      });
      two += n > 1, none += !n, jumps += len(flat(at - was)) > .5f;
      was = at;
    }
    check(!two && !none && !jumps, fmt("somebody with work again is there once: twice in %d pictures, not at all in %d, %d jumps", two, none, jumps));
    check(missions.host[m].on && len(flat(was - home)) < 1, "and has gone back to his place");
  }
  // Farther than 60 m he still does not go while somebody looks.
  static void farOff() {
    nobody();
    CastMember &a = missions.jobs[2].act[1];
    vec3 p;
    bool ok = false;
    for (int i = 0; i < 24 && !ok; i++) {
      p = onLand(giver() + yawDir(TAU * i / 24) * 7.f);
      if (!(ok = watch(p, 70))) continue;
      a.put(C_LOTT, p, 0);
    }
    check(ok, "there is a clear view from 70 m");
    for (int f = 0; f < 180; f++) look(1, p), go(1);
    check(a.on, "he stays while somebody looks at him from far away");
    for (int f = 0; f < 30; f++) look(1, gSeats[1].hero.p * 2.f - p), go(1);
    check(!a.on, "and goes when nobody does");
  }
  // The last one but one leaves the city, and what was open for several closes.
  static void closes() {
    nobody();
    const int m = melbourne() ? (int)Q_LOST : 3;
    const vec3 p = onLand(giver());
    check(watch(p, 12), "he can be seen from 12 m away");
    stand(0, gSeats[1].hero.p, p);
    go(5);
    CastMember &h = missions.host[m];
    check(h.on, "he has work for several players");
    standUp(gSeats[1]), standUp(gSeats[2]);
    for (int f = 0; f < 120; f++) look(0, p), go(1);
    check(!missions.several() && h.on, "he does not vanish because somebody has left");
    for (int f = 0; f < 10; f++) go(1);
    stand(0, p + vec3{500, 0, 300}, p + vec3{900, 0, 300});
    go(5);
    check(!h.on, "but he goes in the end");
  }
  // A computer driver near the second player, more than a kilometre from the first.
  static void driver(Rng &r) {
    int runs = 0;
    for (int n = 0; n < 400 && runs < 4; n++) {
      const int l = r.i((int)gMap.lane.size());
      if (gMap.lane[l].link || gMap.lane[l].len < 60) continue;
      vec3 d;
      const vec3 p = gMap.at(l, gMap.lane[l].len * .4f, &d);
      if (len(p) > 1500) continue;
      const vec3 far_ = onLand(p + norm(flat(vec3{100, 0, 60} - p)) * 1100.f);
      if (len(flat(far_)) > 1300) continue;
      const int l2 = r.i((int)gMap.lane.size());  // where he wants to go: far enough, and there is a way
      const vec3 goal = gMap.at(l2, gMap.lane[l2].len * .5f);
      if (len(goal - p) < 600 || len(goal - p) > 1500 || gMap.route(p, goal, d).size() < 5) continue;
      stand(0, far_, p), stand(2, far_, p), stand(1, onLand(p - d * 30.f), p);
      go(30);
      for (auto &o : cars.v)
        if (o.on && !Player::anyone(o.id) && len(o.p - p) < 12) cars.remove(o.id);
      const int i = cars.spawn(VK_VAN, p + vec3{0, .5f, 0}, atan2f(d.z, d.x), VM_SIM);
      if (i < 0) continue;
      Vehicle &c = cars.v[i];
      c.mission = true, c.driver = DR_GANG, c.engine = true;
      Driver drv;
      auto play = [&](int pictures, auto &&each) {  // in how many of them it glides
        int glides = 0;
        for (int f = 0; f < pictures; f++) {
          each(f);
          const Turn turn(gSeats[0]);
          drv.drive(c, goal, {0, 0, 0}, 12, false, 1 / 60.f);
          glides += drv.ghost;
          go(1);
        }
        return glides;
      };
      int g = play(1200, [&](int f) {
        if (f % 20 == 0) stand(1, onLand(c.p - norm(flat(c.fwd())) * 30.f), c.p);
      });
      check(len(flat(c.p - gSeats[0].hero.p)) > 300, "the first player is far away");
      check(!g, fmt("it drives beside the second player: it glides in %d of 1200 pictures", g));
      stand(1, far_, p);
      g = play(300, [](int) {});
      check(g > 200, fmt("it glides when he has left: in %d of 300 pictures", g));
      stand(1, onLand(c.p + c.fwd() * 60.f), c.p);
      play(180, [&](int) {
        for (auto &o : cars.v)  // it needs room, or it goes on gliding until there is some
          if (o.on && !o.mission && !Player::anyone(o.id) && len(o.p - c.p) < 12) cars.remove(o.id);
      });
      check(!drv.ghost, "and drives again when he comes back");
      // it cannot move, and he watches
      drv = Driver();
      c.mode = VM_SIM;
      const vec3 jam = c.p;
      if (!watch(jam, 60)) {  // not too near: whoever is within 45 m might turn round
        c.mission = false, cars.remove(i);
        continue;
      }
      runs++;
      const vec3 post = gSeats[1].hero.p;
      float began = -1;
      bool hidden = false;  // a tram came between them while he watched: then the car may go, and this place shows nothing
      auto stuck = [&](float from) {  // he looks away after so many seconds
        return [&, from](int f) {
          if (len(gSeats[1].hero.p - post) > .1f) stand(1, post, jam);  // somebody has run into him
          look(1, f / 60.f < from ? jam : post * 2.f - jam);
          if (drv.ghost && began < 0) began = f / 60.f;
          hidden |= began < 0 && f / 60.f < std::min(from, Driver::PATIENCE) && !sees(1, jam);
          if (began < 0) c.p = jam, c.v = c.w = {0, 0, 0};
        };
      };
      play(1080, stuck(99));
      if (hidden) {
        runs--, c.mission = false, cars.remove(i);
        continue;
      }
      check(began > 14 && began < 17, fmt("while he watches a stuck car, it waits for 15 s: %.1f s", began));
      drv = Driver();
      c.mode = VM_SIM, c.p = jam, c.v = {0, 0, 0};
      began = -1;
      play(600, stuck(8));
      if (hidden)
        runs--;
      else
        check(began > 7.9f && began < 9, fmt("and goes on as soon as he looks away after 8 s: %.1f s", began));
      c.mission = false;
      cars.remove(i);
    }
    check(runs == 4, fmt("there were enough places to try it, not only %d", runs));
  }
};
static void testEyes(int seed) {
  GLuint fb = 0;
  if (!openGL(fb)) return check(false, "OpenGL 4.1 is available");
  game.init();
  game.warm(fb, PW, PH, 1);
  while (!snd.settled()) std::this_thread::sleep_for(std::chrono::milliseconds(2));
  front.leave();
  game.mode = Game::PLAY;
  Guests guests;
  guests.arrive(3);
  missions.done = 0, missions.told = 0xfff;
  Rng r(seed);
  EyesTest::places_();
  EyesTest::comesBack();
  EyesTest::farOff();
  EyesTest::driver(r);
  EyesTest::closes();
  snd.stop();
  W.shut();
}
