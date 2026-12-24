// ---- several jobs at once ----
// Six players. One does a job by himself, two share another one until one of them is killed, and in the meantime a third is proposed. Each has his own task,
// lights, gangsters and pay. Then who gives up what, who may try again, and a race that goes on with one of two.
struct SoloTest {
  int stage = 0, A = 1, B = 2, C = 3;
  float t = 0, was = 0;
  long cash[SEATS] = {};
  static constexpr int STAGES = 17;
  void next() { stage++, t = 0; }
  static void propose(int k, int m) {
    const Turn turn(gSeats[k]);
    missions.propose(m);
  }
  static void press(int k, int key) { gSeats[k].in.hit[key] = true; }
  static Job *of(int k) { return missions.jobOf(gSeats[k]); }
  static void finish(int k) {
    const Turn turn(gSeats[k]);
    if (melbourne())
      of(k)->questPass();
    else
      of(k)->pass();
  }
  void purses() {
    for (const Seat &s : seats()) cash[s.no()] = s.hero.cash;
  }
  // Only those in `who` have been paid since the last look.
  void paid(uint32_t who, const char *what) {
    for (const Seat &s : seats())
      check(who >> s.no() & 1 ? s.hero.cash > cash[s.no()] : s.hero.cash <= cash[s.no()], fmt("%s: player %d gets what is due to him", what, s.no()));
    purses();
  }
  static bool lit(int k, vec3 p) {  // whether he sees a light there
    for (const auto &b : beacons.list)
      if (b.who >> k & 1 && len(flat(b.p - p)) < 1) return true;
    return false;
  }
  static void alone(const Job *j, int k, const char *what) { check(j && j->cur >= 0 && !j->shared && j->crew == 1u << k, what); }
  // A place is loaded for somebody who is about to be put there. Another one in the same frame must not take it away again.
  static void twoPlaces() {
    const vec3 here = gSeat->hero.p;
    vec3 p = here;
    for (auto &t : W.tile)  // somewhere that nobody is near
      if (t->state == Tile::EMPTY && t->kind != TK_WATER) p = {(t->x0 + t->x1) / 2, 0, (t->z0 + t->z1) / 2};
    check(!tileReady(p), "there is a place that is not loaded");
    W.stream(p, {0, 0, 0}, true);
    W.stream(here, {0, 0, 0}, true);
    check(tileReady(p) && tileReady(here), "both places are loaded");
  }
  void step(float dt) {
    if (game.mode != Game::PLAY) return;
    t += dt;
    for (Seat &s : seats()) {
      if (!s.hero.dead) s.hero.hp = 1;
      if (const Turn turn(s); s.hero.heat > 0) police.clear();
    }
    Missions::Invitation &ask = missions.invitation;
    switch (stage) {
      case 0:
        if (melbourne())
          missions.quests[0] = 1;
        else
          missions.done = 0b111, missions.told = 0xfff, A = 1, B = 3, C = 2;
        twoPlaces();
        for (auto &w : missions.worker) w.restT = 0;
        purses();
        propose(1, A);
        check(ask.m == A, "a job can be proposed");
        ask.left = .5f;
        next();
        break;
      case 1:  // nobody has joined
        if (ask.m >= 0) break;
        alone(of(1), 1, "without anybody else it is a job for one from the start");
        propose(2, A);
        check(ask.m < 0, "the same job does not run twice");
        propose(1, B);
        check(ask.m < 0, "whoever has a job does not propose another one");
        propose(2, B);
        check(ask.m == B, "somebody else can propose a shared one at once");
        next();
        break;
      case 2:
        if (t - dt <= .5f && t > .5f) press(3, K_T);
        if (t < 1) break;
        check(gSeats[1].dash.tip.find("T: join, and give up") != std::string::npos, "whoever has a job is told that he would give it up");
        check(gSeats[4].dash.tip.find("be taken there") != std::string::npos, "and whoever has none is not");
        check(ask.yes == 0b1100, "two are in");
        ask.left = 0;
        next();
        break;
      case 3: {
        if (t < 2) break;
        Job *a = of(1), *b = of(2);
        alone(a, 1, "the first job still runs");
        check(b && b != a && b->shared && b->crew == 0b1100, "and the second one beside it, with two in it");
        if (!a || !b) break;
        propose(4, C);
        check(ask.m < 0, "there is one shared job at a time");
        check(!gSeats[1].dash.task.empty() && !gSeats[2].dash.task.empty() && gSeats[2].dash.task == gSeats[3].dash.task, "everybody in a job knows his task");
        check(gSeats[1].dash.task != gSeats[2].dash.task, "each job has its own");
        check(gSeats[0].dash.task.empty() && gSeats[4].dash.task.empty(), "nobody else is told");
        for (const auto &l : beacons.list) check(!(l.who & a->crew) || !(l.who & b->crew) || l.who == ~0u, "no light is for two jobs");
        for (int k : {1, 2})
          if (const Dash &d = gSeats[k].dash; d.goalOn && lit(k, d.goal)) check(!lit(0, d.goal) && !lit(4, d.goal), "the lights of a job are for those in it");
        check(police.marked[a->no] == a->crew && police.marked[b->no] == b->crew, "gangsters are after those in their own job");
        check(a->act[0].on && b->act[0].on && !missions.host[A].on && !missions.host[B].on, "whoever gave the work stands there once");
        const vec3 at_ = melbourne() ? missions.post[A] : DEF[A].at;
        for (int k : {0, 4, 1})
          for (const auto &l : gSeats[k].dash.blips)
            check((l.icon != BI_MISSION && l.icon != BI_JOB) || (k != 1 && len(flat(l.p - at_)) > 1), "a job that runs is not offered, and nothing is to those who have one");
        was = b->total;
        places.freebie = b->crew;
        purses();
        gSeats[3].hero.hurt(9);
        next();
        break;
      }
      case 4: {
        if (t < .1f) break;
        const Job *b = of(2);
        alone(b, 2, "after the death of the one the other goes on by himself");
        check(b && b->total > was && b->name() == B, "where they were");
        check(!of(3) && places.freebie == 0b100, "the dead man is out, and what the job pays for is not for him");
        places.freebie = 0;
        alone(of(1), 1, "the first job does not notice");
        missions.worker[5].soon = C;
        propose(4, C);
        check(ask.m < 0, "what somebody is about to begin is not proposed");
        missions.worker[5].soon = -1;
        propose(4, C);
        check(ask.m == C, "and the next one can be proposed at once");
        next();
        break;
      }
      case 5:
        if (t < .5f) break;
        cash[3] = std::max(cash[3], gSeats[3].hero.cash);
        finish(2);
        paid(0b100, "the job finished alone");
        check(!of(2) && of(1), "one job ends, the other does not");
        press(1, K_T);
        press(2, K_T);
        next();
        break;
      case 6: {
        if (t < .5f) break;
        check(ask.yes == 0b10110, "both are in");
        press(2, K_T);
        was = (float)of(1)->no;
        of(1)->shift = 700;
        of(1)->phone(C_MINA, "About the first job.", 90);
        next();
        break;
      }
      case 7:
        if (t < .5f) break;
        alone(of(1), 1, "he has his own job until the other one begins");
        purses();
        ask.left = 0;
        next();
        break;
      case 8: {
        if (t < 1) break;
        const Job *c = of(1);
        check(c && c == of(4) && c->shared && c->crew == 0b10010 && c->name() == C, "then he is in the new one");
        check(!missions.running(A), "and has given up his own, which is on offer again");
        check(gSeats[1].hero.cash == cash[1], "what he has earned stays his");
        for (const auto &l : missions.worker[1].call) check(std::string(l.text) != "About the first job.", "nobody calls him about it any more");
        standUp(gSeats[4]);
        next();
        break;
      }
      case 9:
        if (t < .1f) break;
        alone(of(1), 1, "after one has left the city the other goes on by himself");
        gSeats[1].hero.hurt(9);
        next();
        break;
      case 10:
        if (t < .1f) break;
        check(!of(1), "with the last one down it is over");
        for (const Seat &s : seats())
          check(s.no() == 1 ? missions.worker[1].failT > 20 : missions.worker[s.no()].failT <= 0, "only he may try again");
        if (gSeats[1].hero.dead || gSeats[1].hero.busted) {
          check(t < 15, "he wakes up");
          missions.worker[1].failT = 25;
          t = .1f;
          if ((was += dt) > 20) next();
          break;
        }
        press(1, K_T);
        next();
        break;
      case 11: {
        if (t < .1f) break;
        check(ask.m == C && ask.by == 1, "T proposes it again");
        ask = Missions::Invitation();
        // two in a race, and one with a job of his own
        for (int k : {1, 2, 0}) check(!of(k), "nobody has anything to do");
        missions.vacant().start(melbourne() ? (int)Q_RACE : (int)Missions::RACE_M, 0b101);
        propose(1, A);
        check(ask.m < 0, "a race is a shared job, too");
        // beside it others begin theirs by themselves: where the work is, and with T
        if (!melbourne()) missions.done &= ~(1u << A);  // Mina has work again
        const Turn turn(gSeats[1]);
        const float yaw = melbourne() ? missions.postYaw[A] : DEF[A].yaw;
        const vec3 p = (melbourne() ? missions.post[A] : DEF[A].at) + yawDir(yaw) * 1.5f;
        jumpTo(p, p.y + 1);
        gSeat->player->toFoot(onLand(p), yaw);
        gSeat->player->board = true;
        missions.worker[1].restT = 0;
        missions.worker[5].failed = missions.worker[5].quest = C, missions.worker[5].failT = 20;
        next();
        break;
      }
      case 12:
        if (t < .3f) break;
        check(gSeats[1].dash.tip.find("by yourself") != std::string::npos, "while others share a job, he is offered one for himself: " + gSeats[1].dash.tip);
        check(gSeats[5].dash.tip == "T: try again by yourself", "and so is whoever may try again: " + gSeats[5].dash.tip);
        for (int k : {1, 5}) gSeats[k].hero.heat = 1;
        press(1, K_ACT);
        press(5, K_T);
        next();
        break;
      case 13:
        if (t < .1f) break;
        check(!of(1) && !of(5), "whoever is wanted has to lose the police first");
        press(1, K_ACT);
        press(5, K_T);
        next();
        break;
      case 14:
        if (t < 5) break;
        check(ask.m < 0, "nobody is asked");
        alone(of(5), 5, "T begins the job again, for him alone");
        check(of(5) && of(5)->name() == C, "the one that had gone wrong");
        if (Job *j = of(5)) {
          const Turn turn(gSeats[5]);
          j->giveUp();
        }
        check(of(2) && of(2) == of(0) && of(2)->shared && traffic.thin == 0b101, "both are in the race, with little traffic around them");
        alone(of(1), 1, "and another one works");
        gSeats[0].hero.hurt(9);
        next();
        break;
      case 15: {
        if (t < .1f) break;
        const Job *r = of(2);
        alone(r, 2, "the race goes on with one of them");
        check(r && r->race.racer.size() == 2 && r->race.t > 0 && traffic.thin == 0b100, "it is the same race");
        propose(5, C);
        check(ask.m == C, "and the next job can be proposed");
        ask = Missions::Invitation();
        // somebody comes to town while people talk to the one who was alone in it
        Job &a = *of(1);
        a.scene = {{C_MINA, "One."}, {C_MINA, "Two."}};
        a.beat = 1;
        next();
        break;
      }
      case 16: {
        if (t < .1f) break;
        const auto &l = gSeats[1].dash.line;
        check(of(1) && !of(1)->talking() && !l.empty() && l.back().text == "Two.", "nobody has to stand still for a talk, but he hears the rest");
        standUp(gSeats[1]);
        standUp(gSeats[2]);
        next();
        break;
      }
      case STAGES:
        if (t < .1f) break;
        for (const Job &j : missions.jobs) check(j.cur < 0, "a job ends when the only one in it leaves the city");
        for (int k : {1, 2}) check(gSeats[k].dash.line.empty() && gSeats[k].dash.big.empty(), "nothing is said to a seat with nobody in it");
        check(!traffic.thin && traffic.ease == 1, "and the streets fill again");
        next();
        break;
      default: break;
    }
  }
};
