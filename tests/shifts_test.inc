// ---- what one player does alone, beside the jobs of the others ----
// Six players: one does a job that nobody has joined, two share another one until one of them is killed, and meanwhile the others earn their own money. Those
// go their own way, each through his own steps. At the end everybody has been paid for his own work and for nothing else.
struct ShiftTest {
  struct Way {  // how far one of them is
    int at = 0;
    float t = 0;
    void next() { at++, t = 0; }
  };
  Way story, skater;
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
        gSeat->sk8->score += d.score + 100;
        w.next();
        break;
      case 4:
        if (w.t < .3f) break;
        check(!j && places.my().beaten == 2, "the spot is cleared");
        for (const Seat &s : seats()) check(s.no() == 4 || !places.visitor[s.no()].beaten, "by him and nobody else");
        owed[4] += d.pay;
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
      if (const Turn turn(s); s.hero.heat > 0) police.clear();
    }
    skate(dt);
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
  bool began() const { return skater.at > 3; }
  bool ended() const { return skater.at > 4; }
};
