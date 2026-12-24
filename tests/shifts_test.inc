// ---- what one player does alone, beside the jobs of the others ----
// Six players: one does a job that nobody has joined, two share another one until one of them is killed, and meanwhile the others earn their own money. Those
// go their own way, each through his own steps. At the end everybody has been paid for his own work and for nothing else.
struct ShiftTest {
  struct Way {  // how far one of them is
    int at = 0;
    float t = 0;
    void next() { at++, t = 0; }
  };
  Way story, skater, driver, officer[2];  // player 0 is on duty from the start, and player 5 when he has had enough of his cab
  long earned = 0;
  int taken = -1;            // the suspect's car that player 4 drives off with
  bool chased[2] = {};       // whether an officer was wanted while he had a suspect
  int A = 1, B = 2, C = 3;
  long start[SEATS] = {}, owed[SEATS] = {};
  static constexpr int END = 7;
  static Job *of(int k) { return missions.jobOf(gSeats[k]); }
  static void press(int k, int key) { gSeats[k].in.hit[key] = true; }
  bool over() const { return story.at >= END; }
  // Player 4 clears a skate spot.
  void skate(float dt) {
    Way &w = skater;
    const Turn turn(gSeats[4]);
    const TrickDef &d = SPOTS[1];
    Job *j = of(4);
    if (over()) return;
    w.t += dt;
    switch (w.at) {
      case 0:
        if (story.at < 3) return;  // the shared job runs
        jumpTo(d.p, d.p.y + 1);
        gSeat->player->toFoot(onLand(d.p), 0);
        gSeat->player->toBoard();
        gSeat->sk8->respawn(onLand(d.p), 0);
        missions.my().restT = 0;
        w.next();
        break;
      case 1:
        if (w.t < .2f) break;
        check(gSeat->dash.tip.find(d.name) != std::string::npos, "a skater is offered the spot: " + gSeat->dash.tip);
        check(gSeats[1].dash.tip.find(d.name) == std::string::npos, "and nobody else");
        gSeat->hero.heat = 1;
        press(4, K_ACT);
        w.next();
        break;
      case 2:
        if (w.t < .1f) break;
        check(!j, "whoever is wanted has to lose the police first");
        press(4, K_ACT);
        w.next();
        break;
      case 3:
        if (w.t < .3f) break;
        SoloTest::alone(j, 4, "he skates by himself");
        check(j && j->cur == JobTools::TRICKS && gSeat->dash.countName == "POINTS" && gSeats[2].dash.countName != "POINTS", "only he counts points");
        check(missions.shared(), "beside a shared job");
        check(SoloTest::lit(4, d.p) && !SoloTest::lit(1, d.p) && !SoloTest::lit(2, d.p), "its light is for him");
        gSeat->sk8->score += d.score + 100;
        w.next();
        break;
      case 4:
        if (w.t < .3f) break;
        check(!j && places.my().beaten == 2, "the spot is cleared");
        for (const Seat &s : seats()) check(s.no() == 4 || !places.visitor[s.no()].beaten, "by him and nobody else");
        {  // what a guest is told about it, and that it takes nothing away from him
          SelfS a, b;
          a.take(host.scratch);
          Writer to;
          pass(to, a);
          Reader from(to.b.data(), to.b.size());
          pass(from, b);
          check(!from.bad && !from.left() && b.beaten == 2, "a guest is told of the spot he has cleared");
          places.my().beaten = 4;
          b.give();
          check(places.my().beaten == 6, "and keeps those that he had");
          places.my().beaten = 2;
        }
        owed[4] += d.pay;
        w.next();
        break;
      default: break;
    }
  }
  // The middle of a street where nobody offers anything.
  static vec3 quiet(int n) {
    for (const Lane &l : gMap.lane) {
      const vec3 p = l.p[l.p.size() / 2];
      bool far_ = !l.link && l.len > 60 && p.x > -400 && (melbourne() || p.x < 900);
      for (int m = 0; m < (melbourne() ? (int)QUEST_N : DEF_N); m++) far_ &= len(flat(p - (melbourne() ? missions.post[m] : DEF[m].at))) > 40;
      for (int m = 0; m < SPOTS.n(); m++) far_ &= len(flat(p - SPOTS[m].p)) > 40;
      if (far_ && n-- <= 0) return p;
    }
    check(false, "there is a quiet street");
    return {};
  }
  // Puts somebody into a car of this kind on the nearest street.
  static void seat(int kind, vec3 p) {
    jumpTo(p, p.y + 4);
    float at_ = 0;
    const int l = gMap.nearest(p, &at_);
    vec3 d;
    const vec3 q = gMap.at(l, at_, &d);
    for (auto &c : cars.v)
      if (c.on && !c.mission && !Player::anyone(c.id) && len(c.p - q) < 8) cars.remove(c.id);
    const int i = cars.spawn(kind, q, atan2f(d.z, d.x), VM_PARKED);
    check(i >= 0, "there is room for his car");
    if (i >= 0) gSeat->player->enter(i);
    missions.my().restT = 0;
  }
  // Takes him there with his car, to the middle of the street.
  static void drive(vec3 p) {
    W.stream(p, {0, 0, 0}, true);
    Vehicle *c = ride();
    if (!c) return;
    float at_ = 0;
    const int l = gMap.nearest(p, &at_);
    vec3 d;
    const vec3 q = gMap.at(l, at_, &d);
    for (auto &o : cars.v)
      if (o.on && o.id != c->id && !o.mission && !Player::anyone(o.id) && len(o.p - q) < 9) cars.remove(o.id);
    c->p = q + vec3{0, .3f, 0};
    c->q = qaxis({0, 1, 0}, -atan2f(d.z, d.x));
    c->v = c->w = {0, 0, 0};
  }
  // Player 5 drives a cab: two fares, then he has had enough.
  void cab(float dt) {
    Way &w = driver;
    const Turn turn(gSeats[5]);
    Job *j = of(5);
    if (over()) return;
    w.t += dt;
    switch (w.at) {
      case 0:
        if (story.at < 3) return;
        seat(VK_CAB, quiet(0));
        w.next();
        break;
      case 1:
        if (w.t < .3f) break;
        check(gSeat->dash.tip == "E: start a taxi shift", "whoever sits in a cab is offered a shift: " + gSeat->dash.tip);
        press(5, K_ACT);
        w.next();
        break;
      case 2:
        if (w.t < .2f) break;
        SoloTest::alone(j, 5, "he drives by himself");
        check(j && j->cur == JobTools::TAXI && gSeat->dash.countName == "FARES", "a cab shift");
        w.next();
        break;
      case 3:  // to somebody who waits
      case 5:
        if (!j || j->cur != JobTools::TAXI || w.t > 25) {
          check(false, fmt("the shift goes on, step %d", w.at));
          w.at = 9;
          break;
        }
        if (j->act[0].on) {
          check(!missions.waits(j->act[0].p), "his own fare is his");
          const Turn other(gSeats[0]);
          check(missions.waits(j->act[0].p), "and nobody else's");
        }
        check(JobTools::othersSee(gSeats[4].hero.p), "nothing appears beside another player");
        if (j->st == 1) {
          w.next();
          break;
        }
        if (j->act[0].on && j->st == 0 && len(flat(j->act[0].home - gSeat->hero.p)) > 8 && fmodf(w.t, 1) < dt) drive(j->act[0].home);
        break;
      case 4:  // and with him to where he wants to go
      case 6:
        if (w.t < .3f) break;
        if (!j || j->streak >= w.at / 2 - 1) {
          check(j && j->streak == w.at / 2 - 1, "a fare has been brought home");
          if (j) earned = j->shift;
          check(gSeat->hero.cash == start[5] + earned && earned > 0, "and has paid");
          w.next();
          break;
        }
        check(w.t < 20, "he gets there");
        if (j->st == 1 && fmodf(w.t, 1) < dt) drive(j->mark[0]);
        break;
      case 7:
        if (w.t < 1) break;
        press(5, K_ACT);
        w.next();
        break;
      case 8:
        if (w.t < .2f) break;
        check(!j, "E ends the shift");
        owed[5] += earned;
        w.next();
        break;
      default: break;
    }
  }
  // Each of the two stops a suspect of his own.
  void police_(int n, float dt) {
    Way &w = officer[n];
    const int k = n ? 5 : 0;
    const Turn turn(gSeats[k]);
    Job *j = of(k);
    Vehicle *q = j && j->cur == JobTools::VIGIL ? j->veh(0) : nullptr;
    if (over()) return;
    w.t += dt;
    switch (w.at) {
      case 0:
        if (n ? driver.at < 9 : story.at < 5 || w.t < 1) return;
        seat(VK_POLICE, quiet(n ? 2 : 1));
        w.next();
        break;
      case 1:
        if (w.t < .3f) break;
        check(gSeat->dash.tip == "E: answer police calls", "whoever sits in a police car is offered a shift: " + gSeat->dash.tip);
        press(k, K_ACT);
        w.next();
        break;
      case 2:
        if (w.t < .2f) break;
        SoloTest::alone(j, k, "he is on duty by himself");
        check(j && j->cur == JobTools::VIGIL && j->level == 1, "a police shift, from its beginning");
        w.next();
        break;
      case 3:
        check(w.t < 25, fmt("player %d has somebody to chase", k));
        if (!q || j->st != 1 || w.t < 3) break;
        check(q->driver == DR_GANG && q->mission && gSeat->dash.meterName == "SUSPECT", "he drives away from him");
        for (const Job &o : missions.jobs) check(&o == j || o.cur < 0 || !o.veh(0) || o.veh(0) != q, "everybody has a suspect of his own");
        check(!chased[n], "nobody is wanted because of him");
        if (!n && officer[1].at < 3) break;  // until both have one
        if (n && taken < 0) {
          taken = q->id;
          const Turn thief(gSeats[4]);
          gSeat->player->enter(taken);
          w.t = 0;
          break;
        }
        check(!n || (cars.v[taken].driver == gSeats[4].driver() && q->id != taken && !j->streak), "a car that somebody else has taken is not the suspect's any more");
        q->health = .4f;
        w.next();
        break;
      case 4:
        if (w.t < .1f) break;
        check(j && j->streak == 1 && j->shift == (n ? 400 : 250), "one arrest, and the money for it");
        w.next();
        break;
      case 5:
        if (w.t < 1) break;
        press(k, K_ACT);
        w.next();
        break;
      case 6:
        if (w.t < .2f) break;
        check(!j, "E ends the shift");
        owed[k] += n ? 400 : 250;  // the second suspect is worth more
        w.next();
        break;
      default: break;
    }
  }
  void step(float dt) {
    if (game.mode != Game::PLAY) return;
    Way &w = story;
    w.t += dt;
    for (Seat &s : seats()) {
      if (!s.hero.dead) s.hero.hp = 1;
      for (int n : {0, 1}) chased[n] |= s.no() == (n ? 5 : 0) && officer[n].at == 3 && s.hero.heat > 0;
      if (const Turn turn(s); s.hero.heat > 0) police.clear();
    }
    skate(dt);
    cab(dt);
    for (int n : {0, 1}) police_(n, dt);
    Missions::Invitation &ask = missions.invitation;
    switch (w.at) {
      case 0:
        if (melbourne())
          missions.quests[0] = 1;
        else
          missions.done = 0b111, missions.told = 0xfff, A = 1, B = 3, C = 2;
        for (auto &k : missions.worker) k.restT = 0;
        for (const Seat &s : seats()) start[s.no()] = s.hero.cash;
        SoloTest::propose(1, A);
        ask.left = .5f;
        w.next();
        break;
      case 1:
        if (ask.m >= 0) break;
        SoloTest::alone(of(1), 1, "nobody has joined");
        SoloTest::propose(2, B);
        ask.yes = 0b1100;
        ask.left = .5f;
        w.next();
        break;
      case 2:
        if (ask.m >= 0) break;
        check(of(2) && of(2) == of(3) && of(2)->shared, "two share a job");
        w.next();
        break;
      case 3:
        if (!began()) {
          check(w.t < 20, "the others begin their own work beside it");
          break;
        }
        gSeats[3].hero.hurt(9);
        w.next();
        break;
      case 4:
        if (w.t < .2f) break;
        SoloTest::alone(of(2), 2, "one of the two goes on by himself");
        SoloTest::propose(0, C);
        check(ask.m == C, "and the next shared job can be proposed");
        ask.yes = 0, ask.off = true, ask.left = 0;
        w.next();
        break;
      case 5:
        if (w.t < .2f) break;
        for (int k : {1, 2}) {
          const long was = gSeats[k].hero.cash;
          SoloTest::finish(k);
          owed[k] += gSeats[k].hero.cash - was;
          check(gSeats[k].hero.cash > was, "a job done alone is paid for");
        }
        w.next();
        break;
      case 6:
        if (!ended()) {
          check(w.t < 60, "everybody gets his work done");
          break;
        }
        for (const Seat &s : seats())
          if (s.no() != 3)  // he has a hospital to pay
            check(s.hero.cash == start[s.no()] + owed[s.no()],
                  fmt("player %d has been paid for his own work only: $%ld, not $%ld", s.no(), s.hero.cash - start[s.no()], owed[s.no()]));
        for (const Job &j : missions.jobs) check(j.cur < 0, "nothing is left running");
        w.next();
        break;
      default: break;
    }
  }
  bool began() const { return skater.at > 3 && driver.at > 2; }
  bool ended() const { return skater.at > 4 && driver.at > 8 && officer[0].at > 6 && officer[1].at > 6; }
};
