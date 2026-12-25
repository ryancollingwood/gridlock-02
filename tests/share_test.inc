// ---- what everybody in a job can do for it ----
// Six players. Three do a job, one of them is killed or leaves in the middle, and somebody who has nothing to do with it tries to help. In New York Block Party
// and Zoom Zoom, in Melbourne the four quests in which more than the leader counts.
struct ShareTest {
  static void go(int n) { EyesTest::go(n); }
  static void stand(int k, vec3 p) { EyesTest::stand(k, onLand(p), p + vec3{1, 0, 0}); }
  static Job *of(int k) { return SoloTest::of(k); }
  static vec3 away(int k) { return (melbourne() ? missions.post[Q_LOST] : vec3{420, 1, 330}) + vec3{-60, 0, 25.f * (float)k}; }
  static Job &begin(int m, uint32_t who) {
    for (Seat &s : seats()) {
      const Turn turn(s);
      s.hero.hp = 1;
      for (int f = 0; f < 3000 && (s.hero.dead || s.hero.busted); f++) go(1);
      stand(s.no(), away(s.no()));
    }
    for (auto &w : missions.worker) w.restT = 0;
    Job &j = missions.vacant();
    j.start(m, who);
    go(3);
    check(j.cur >= 0 && j.crew == who, fmt("%s begins", missions.nameOf(m)));
    return j;
  }
  static void end(Job &j) {
    if (j.cur < 0) return;
    const Turn turn(gSeats[j.boss]);
    j.quit("");
  }
  static void score(int k, int points) { gSeats[k].sk8->score += points; }
  // Everybody in it reads the same number, and nobody else reads any.
  static void reads(const Job &j, int count, const std::string &what) {
    for (const Seat &s : seats())
      if (j.in(s))
        check(s.dash.count == count && s.dash.countMax > 0, fmt("%s: player %d reads %d, not %d", what.c_str(), s.no(), s.dash.count, count));
      else
        check(!s.dash.countMax, fmt("%s: player %d reads nothing", what.c_str(), s.no()));
  }
  // Those in it are paid the same, everybody else nothing.
  static void purses(long *cash) {
    for (const Seat &s : seats()) cash[s.no()] = s.hero.cash;
  }
  static void paid(const long *cash, uint32_t who, const char *what) {
    long pay = 0;
    for (const Seat &s : seats()) pay = std::max(pay, s.hero.cash - cash[s.no()]);
    for (const Seat &s : seats())
      check(pay > 0 && s.hero.cash - cash[s.no()] == (who >> s.no() & 1 ? pay : 0), fmt("%s: player %d is paid as he should be", what, s.no()));
  }
  static bool marked(int k, vec3 p) {  // as the stop after this one
    for (const auto &b : gSeats[k].dash.blips)
      if (b.name && std::string(b.name) == "The stop after this one") return len(flat(b.p - p)) < 1 && b.icon != BI_GOAL && SoloTest::lit(k, p);
    return false;
  }
  static bool anyMark(int k) {
    for (const auto &b : gSeats[k].dash.blips)
      if (b.name && std::string(b.name) == "The stop after this one") return true;
    return false;
  }

  // Points of three players, one of whom goes away and comes back, one is killed, and one leaves the city. 4 is a bystander on the same spot.
  static void points(Job &j, vec3 spot, int target, const char *name) {
    long cash[SEATS];
    go(2);
    reads(j, 0, fmt("%s: what they have scored before does not count", name));
    score(1, 100), score(2, 50), score(4, 5000);
    go(2);
    reads(j, 150, fmt("%s: points add up", name));
    stand(3, spot + vec3{0, 0, 420});
    go(2);
    score(3, 70);
    go(2);
    check(j.cur >= 0 && j.crew == 0b1110, fmt("%s: it goes on when one player goes away", name));
    reads(j, 150, fmt("%s: what is scored elsewhere does not count", name));
    check(EarlyTest::has(gSeats[3].dash.tip, "Tricks count only") && gSeats[3].dash.goalOn, fmt("%s: he is told where to go", name));
    check(!EarlyTest::has(gSeats[1].dash.tip, "Tricks count only"), fmt("%s: and nobody else is", name));
    stand(3, spot);
    go(2);
    score(3, 30);
    go(2);
    reads(j, 180, fmt("%s: and counts again when he is back", name));
    gSeats[j.boss].hero.hurt(9);  // whoever leads
    const int dead = j.boss, left = dead == 3 ? 2 : 3, last = 6 - dead - left;
    go(2);
    check(j.cur >= 0 && !(j.crew >> dead & 1), fmt("%s: it goes on when one is killed", name));
    reads(j, 180, fmt("%s: what he has scored stays", name));
    standUp(gSeats[left]);
    go(2);
    check(j.cur >= 0 && j.crew == 1u << last && !j.shared, fmt("%s: the last one goes on alone", name));
    Seat *late = sitDown(spot);
    check(late && late->no() == left, fmt("%s: somebody else comes", name));
    score(left, 9000);
    go(2);
    reads(j, 180, fmt("%s: he is not in it", name));
    stand(last, spot + vec3{0, 0, 420});
    go(300);
    check(j.cur >= 0, fmt("%s: there is time to come back", name));
    stand(last, spot);
    go(2);
    purses(cash);
    score(last, target - 180);
    go(2);
    check(j.cur < 0, fmt("%s: all of it together is enough", name));
    paid(cash, 1u << last, name);
  }
  static void leftAlone(Job &j, vec3 spot, const char *name) {  // everybody has gone
    for (const Seat &s : seats())
      if (j.in(s)) stand(s.no(), spot + vec3{0, 0, 420.f + 5 * (float)s.no()});
    go(600);
    check(j.cur >= 0, fmt("%s: it waits for 15 s", name));
    go(420);
    check(j.cur < 0, fmt("%s: and is over when nobody comes back", name));
  }
  // Player 0 is the last one in the city. What the others have scored still counts, and he may still go away for a moment.
  static void lastInTown() {
    Job &j = begin(melbourne() ? (int)Q_SKATE : 0, 0b0011);
    const vec3 spot = melbourne() ? SPOTS[j.plan.pick].p : vec3{-33, 1, -1};
    const int target = melbourne() ? (int)j.plan.score : 800;
    for (int k : {0, 1}) {
      stand(k, spot);
      const Turn turn(gSeats[k]);
      gSeat->player->toBoard();
    }
    if (melbourne())
      go(4);
    else
      j.next(2), go(1);
    check(j.st == 2, "the last in town: points count");
    j.num[0] = melbourne() ? 90 : j.num[0];
    score(1, 200);
    go(2);
    reads(j, 200, "the last in town: before");
    for (int k = SEATS - 1; k; k--)
      if (gSeats[k].here) standUp(gSeats[k]);
    go(2);
    check(playing() == 1 && j.cur >= 0 && !j.shared && j.crew == 1, "the last in town: he goes on");
    reads(j, 200, "the last in town: the points of those who have left stay");
    stand(0, spot + vec3{0, 0, 420});
    go(300);
    check(j.cur >= 0, "the last in town: there is time to come back");
    stand(0, spot);
    go(2);
    const long cash = gSeats[0].hero.cash;
    score(0, target - 200);
    go(2);
    check(j.cur < 0 && gSeats[0].hero.cash > cash, "the last in town: and is paid");
  }
  static void party() {
    const vec3 spot{-33, 1, -1};
    Job &j = begin(0, 0b1110);
    stand(4, spot);
    gSeats[4].sk8->cb.names = {"Kickflip"};
    go(2);
    check(j.st == 0, "the trick of somebody who only stands there does not count");
    gSeats[4].sk8->cb = Combo();
    const int k = j.boss == 2 ? 3 : 2;
    gSeats[k].sk8->cb.names = {"Kickflip"};
    go(2);
    check(j.st == 1, "anyone in the job can do the flip");
    gSeats[k].sk8->cb = Combo();
    auto grinds = [&](int who) {  // the skater's own tick would end it at once, as there is no rail below him
      gSeats[who].sk8->st = SK_GRIND;
      j.together(1 / 60.f);
      gSeats[who].sk8->st = SK_GROUND;
    };
    grinds(4);
    check(j.st == 1, "nor does his grind");
    const int g = j.boss == 3 ? 1 : 3;
    for (const int q : {1, 2, 3}) score(q, 7000);
    grinds(g);
    check(j.st == 2, "anyone in the job can grind the rail");
    points(j, spot, 800, "Block Party");
    Job &b = begin(0, 0b0110);
    leftAlone(b, spot, "Block Party");
  }
  static void council() {
    for (const int round : {0, 1}) {
      Job &j = begin(Q_SKATE, round ? 0b0110 : 0b1110);
      const TrickDef &s = SPOTS[j.plan.pick];
      for (Seat &q : seats())
        if (q.no() && q.no() < 5) {
          stand(q.no(), s.p);
          const Turn turn(q);
          q.player->toBoard();
          score(q.no(), 7000);
        }
      go(4);
      check(j.st == 2, "Council Approved: they are on the spot");
      j.num[0] = 90;
      if (round)
        leftAlone(j, s.p, "Council Approved");
      else
        points(j, s.p, (int)j.plan.score, "Council Approved");
    }
  }
  // The stop after this one is shown to those in the job, and whoever waits there is the next to deliver.
  static void relay(Job &j, const std::vector<vec3> &stop, const char *name) {
    const int n = (int)stop.size();
    long cash[SEATS];
    for (int i = 0; i < n - 1; i++) {
      check(j.cnt == i, fmt("%s: it is the turn of stop %d", name, i));
      for (int k : {1, 2, 3}) check(i + 1 < n ? marked(k, stop[i + 1]) : !anyMark(k), fmt("%s: player %d sees the one after stop %d", name, k, i));
      check(!anyMark(4) && !SoloTest::lit(4, stop[i + 1]), fmt("%s: nobody else does", name));
      if (!i) {
        stand(4, stop[0]);
        go(4);
        check(j.cnt == 0, fmt("%s: a bystander delivers nothing", name));
        stand(4, away(4));
      }
      const int k = j.boss == 2 ? 3 : 2;  // not the one who leads
      stand(k, stop[i]);
      go(4);
      for (auto &a : j.act)  // he may stand beside something
        if (j.cnt == i && a.on && a.who == C_FARE && len(flat(a.p - stop[i])) < 12) stand(k, a.p), go(4);
      check(j.cnt == i + 1, fmt("%s: whoever is at stop %d delivers there", name, i));
    }
    for (int k : {1, 2, 3}) check(!anyMark(k) && gSeats[k].dash.goalOn, fmt("%s: there is nothing after the last stop", name));
    purses(cash);
    gSeats[1].hero.hurt(9);
    go(2);
    check(j.crew == 0b1100, fmt("%s: it goes on without one", name));
    stand(3, stop[n - 1]);
    go(4);
    for (auto &a : j.act)
      if (j.cur >= 0 && a.on && a.who == C_FARE && len(flat(a.p - stop[n - 1])) < 12) stand(3, a.p), go(4);
    check(j.cur < 0, fmt("%s: and is done", name));
    paid(cash, 0b1100, name);
  }
  static void single(int m, const char *name) {  // one of two is killed: nobody can wait at the next stop any more
    Job &j = begin(m, 0b0110);
    ready(j);
    check(anyMark(1) && anyMark(2), fmt("%s: two of them see it", name));
    gSeats[2].hero.hurt(9);
    go(2);
    check(j.cur >= 0 && j.crew == 0b10 && !anyMark(1) && gSeats[1].dash.goalOn, fmt("%s: whoever is alone sees his own stop only", name));
    end(j);
  }
  static void ready(Job &j) {
    if (!melbourne()) {
      const Turn turn(gSeats[1]);
      check(j.veh(0), "Zoom Zoom: the BMX is there");
      if (Vehicle *c = j.veh(0)) gSeat->player->enter(c->id);
    }
    go(4);
  }
  static void tourists() {
    Job &j = begin(Q_LOST, 0b1110);
    long cash[SEATS];
    const int n = (int)j.plan.at.size();
    auto found = [&] { return __builtin_popcount((int)j.num[1]); };
    auto visit = [&](int k, int i) {
      stand(k, j.plan.at[i]);
      go(3);
      if (j.act[1 + i].on && !((int)j.num[1] >> i & 1)) stand(k, j.act[1 + i].p), go(3);
    };
    check(n >= 3 && j.st == 1, "Lost Property: they look for at least three");
    visit(4, 0);
    check(!found(), "Lost Property: a bystander finds nobody");
    stand(4, away(4));
    for (int k : {1, 2, 3}) stand(k, missions.post[Q_LOST]);
    go(3);
    // two at once, far from each other, while the leader is still on his way to a third
    stand(1, j.plan.at[0] + vec3{12, 0, 0});
    // who has led until here depends on where the seed has put the tourists
    j.boss = 1, gSeats[1].dash.goal = j.plan.at[0], gSeats[1].dash.goalOn = true;
    go(3);
    check(j.boss == 1 && !found(), "Lost Property: the first one leads");
    stand(2, j.plan.at[n - 1]), stand(3, j.plan.at[n - 2]);
    go(3);
    if (j.act[n].on) stand(2, j.act[n].p);
    if (j.act[n - 1].on) stand(3, j.act[n - 1].p);
    go(3);
    check(j.boss == 1, "Lost Property: and still does");
    check(found() == 2, fmt("Lost Property: two find one each at the same time, not %d", found()));
    reads(j, 2, "Lost Property");
    gSeats[3].hero.hurt(9);
    go(2);
    check(j.crew == 0b110, "Lost Property: it goes on without one");
    reads(j, 2, "Lost Property, after a death");
    standUp(gSeats[2]);
    sitDown(away(2));
    go(2);
    check(j.crew == 0b10 && !j.shared, "Lost Property: the last one goes on alone");
    for (int i = 0; i < n - 2; i++) visit(1, i);
    check(j.st == 2, "Lost Property: and finds the others");
    purses(cash);
    stand(1, missions.post[Q_LOST]);
    go(3);
    check(j.cur < 0, "Lost Property: and reports");
    paid(cash, 0b10, "Lost Property");
  }
  static void bandit() {
    Job &j = begin(Q_THIEF, 0b1110);
    long cash[SEATS];
    Vehicle *kev = j.veh(0);
    check(kev, "The Bickie Bandit: Kev's car is there");
    if (!kev) return;
    {
      const Turn turn(gSeats[1]);
      gSeat->player->enter(kev->id);
    }
    go(3);
    check(j.st == 2 && j.boss == 1, "The Bickie Bandit: one of them has it, and leads");
    stand(2, j.plan.at[0] + vec3{6, 0, 0});
    go(3);
    check(j.st == 3 && j.veh(1), "The Bickie Bandit: another one finds the hatchback");
    Vehicle *q = j.veh(1);
    if (!q) return end(j);
    const vec3 at = q->p, side = q->right(), ahead = q->fwd();
    const quat turned_ = q->q;
    for (auto &o : cars.v)
      if (o.on && !o.mission && !Player::anyone(o.id) && len(o.p - at) < 40) cars.remove(o.id);
    int own[SEATS] = {};
    for (int k : {2, 3, 4}) {
      own[k] = cars.spawn(VK_COMPACT, at + vec3{0, 0, 30.f * (float)k}, 0, VM_PARKED);
      check(own[k] >= 0, "there is a car for each");
      if (own[k] < 0) return end(j);
    }
    // so much he loses in a second with these beside him, without touching him
    auto beside = [&](uint32_t who) {
      q->health = 1;
      for (int f = 0; f < 60; f++) {
        float n = -1;
        for (int k : {2, 3, 4})
          if (who >> k & 1) {
            const Turn turn(gSeats[k]);
            Vehicle &c = cars.v[own[k]];
            if (gSeat->hero.veh != c.id) gSeat->player->enter(c.id);
            c.p = at + (n < 2 ? side * (n * 3.2f) : ahead * -5), c.q = turned_, c.v = c.w = {0, 0, 0};
            n += 2;
          }
        q->p = at, q->q = turned_, q->v = q->w = {0, 0, 0};
        j.drv[1] = Driver();
        j.num[0] = 100;
        const float was = q->health;
        go(1);
        if (j.cur < 0) return 9.f;
        if (was - q->health > .02f) q->health = was;  // they have touched after all
      }
      for (int k : {2, 3, 4})
        if (gSeats[k].hero.veh >= 0) stand(k, away(k));
      return 1 - q->health;
    };
    const float none = beside(0b10000), one = beside(0b00100), two = beside(0b01100);
    check(none < .01f, fmt("The Bickie Bandit: a bystander beside him does not count (%.2f)", none));
    check(fabsf(one - .12f) < .02f, fmt("The Bickie Bandit: one who does not lead counts (%.2f)", one));
    check(fabsf(two - .24f) < .03f, fmt("The Bickie Bandit: two count twice (%.2f)", two));
    // who has run into him
    for (int by : {4, 2}) {
      gEvents.last = {{EV_CRASH, q->p, 9, q->id, gSeats[by].driver()}};
      check((j.rammed(1) > 0) == (by == 2), fmt("The Bickie Bandit: a crash of player %d %s", by, by == 2 ? "counts" : "does not count"));
    }
    for (int k : {1, 2, 3}) check(gSeats[k].dash.meterName == "BICKIES", fmt("The Bickie Bandit: player %d sees how much he has left", k));
    gSeats[3].hero.hurt(9);
    go(2);
    check(j.cur >= 0 && j.crew == 0b110, "The Bickie Bandit: it goes on without one");
    purses(cash);
    {
      const Turn turn(gSeats[2]);
      gSeat->player->enter(own[2]);
    }
    q->health = .55f;
    for (int f = 0; f < 60 && j.cur >= 0; f++) {
      Vehicle &c = cars.v[own[2]];
      c.p = at - side * 3.2f, c.q = turned_, c.v = c.w = {0, 0, 0};
      q->p = at, q->q = turned_, q->v = q->w = {0, 0, 0};
      go(1);
    }
    check(j.cur < 0, "The Bickie Bandit: and he gives up");
    paid(cash, 0b110, "The Bickie Bandit");
  }
};
static void testShare(int seed) {
  GLuint fb = 0;
  if (!openGL(fb)) return check(false, "OpenGL 4.1 is available");
  game.init();
  game.warm(fb, PW, PH, 1);
  while (!snd.settled()) std::this_thread::sleep_for(std::chrono::milliseconds(2));
  front.leave();
  game.mode = Game::PLAY;
  Guests guests;
  guests.arrive(6);
  missions.done = 0, missions.told = 0xfff;
  if (melbourne()) missions.seed = 3000 + seed;
  auto play = [](const char *what, auto &&f) {
    const int was = failures;
    f();
    printf("%s: %s\n", what, failures == was ? "ok" : "FAILED");
  };
  if (melbourne()) {
    play("Council Approved", [] { ShareTest::council(); });
    play("Flat White, Run", [] {
      Job &j = ShareTest::begin(Q_COFFEE, 0b1110);
      ShareTest::ready(j);
      ShareTest::relay(j, j.plan.at, "Flat White, Run");
      ShareTest::single(Q_COFFEE, "Flat White, Run");
    });
    play("Lost Property", [] { ShareTest::tourists(); });
    play("The Bickie Bandit", [] { ShareTest::bandit(); });
  } else {
    play("Block Party", [] { ShareTest::party(); });
    play("Zoom Zoom", [] {
      Job &j = ShareTest::begin(3, 0b1110);
      ShareTest::ready(j);
      ShareTest::relay(j, {std::begin(DROPS), std::end(DROPS)}, "Zoom Zoom");
      ShareTest::single(3, "Zoom Zoom");
    });
  }
  play("the last in town", [] { ShareTest::lastInTown(); });
  snd.stop();
  W.shut();
}
