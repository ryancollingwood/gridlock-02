// ---- a new game with several players ----
// Six players in a city where nothing has been done yet. They do a job before its turn, then again when its turn has come, then once more. The story counts the
// second time only. Then the two jobs that one person has, the finale, a race of the story and a street race. When the others have left, the order of the story
// is back. In Melbourne quests count from the start.
struct EarlyTest {
  enum { MO = 3, MURRAY = 1, COINS = 8, CARS = 9, FINALE = 11 };
  static constexpr int STAGES = 15;
  int stage = 0;
  float t = 0;
  long cash[SEATS] = {};
  void next() { stage++, t = 0; }
  static Job *of(int k) { return SoloTest::of(k); }
  static bool has(const std::string &s, const char *what) { return s.find(what) != std::string::npos; }
  static void press(int k, int key) { SoloTest::press(k, key); }
  static vec3 at_(int m) { return melbourne() ? missions.post[m] : DEF[m].at; }
  static void begin(int m, uint32_t who) { missions.vacant().start(m, who); }
  // What the map shows him there: BI_MISSION, BI_JOB, or -1 for nothing. By its name, because one person may have two jobs.
  static int shown(int k, int m) {
    for (const auto &b : gSeats[k].dash.blips)
      if ((b.icon == BI_MISSION || b.icon == BI_JOB) && b.name && !strcmp(b.name, missions.nameOf(m))) return b.icon;
    return -1;
  }
  static void beside(int k, int m) {  // where he is offered it
    const Turn turn(gSeats[k]);
    const float yaw = melbourne() ? missions.postYaw[m] : DEF[m].yaw;
    const vec3 p = at_(m) + yawDir(yaw) * 1.5f;
    jumpTo(p, p.y + 1);
    gSeat->player->toFoot(onLand(p), yaw);
    gSeat->player->board = true;
  }
  void purses() {
    for (Seat &s : seats()) cash[s.no()] = s.hero.cash;
    for (auto &w : missions.worker) w.restT = 0;
  }
  // Those in the job of player k finish it, and each of them gets so much.
  void finish(int k, long pay, const char *what) {
    const uint32_t crew = of(k) ? of(k)->crew : 0;
    check(crew, fmt("%s: it runs", what));
    if (!crew) return;
    purses();
    SoloTest::finish(k);
    for (const Seat &s : seats()) {
      const long got = s.hero.cash - cash[s.no()];
      check(got == (crew >> s.no() & 1 ? pay : 0), fmt("%s: player %d gets %ld", what, s.no(), got));
    }
    for (auto &w : missions.worker) w.restT = 0;
  }
  static void story(uint32_t done, const char *what) {
    check(missions.done == done, fmt("%s: the story stands at %x", what, missions.done));
    check((uint32_t)saves.take().jobs == done, fmt("%s: and so does the saved game", what));
  }
  // Player k crosses the finish. True once he has.
  bool wins(int k, long prize, const char *what) {
    Job *j = of(k);
    check(j && t < 15, fmt("%s: the race starts", what));
    if (!j || j->race.count > 0) return !j;
    const Turn turn(gSeats[k]);
    if (!j->came[k]) {
      Race::Racer *q = j->racer();
      Vehicle *c = Job::mine();
      check(q && c, fmt("%s: he is in it, in a car", what));
      if (!q || !c) return true;
      if (q->at < j->race.last()) purses();
      q->at = j->race.last();
      const vec3 p = j->race.g(q->at);
      W.stream(p, {0, 0, 0}, true);
      c->p = onLand(p) + vec3{0, .4f, 0};
      c->v = c->w = {0, 0, 0};
      return false;
    }
    check(j->came[k] == 1 && j->prize[k] == prize, fmt("%s: place %d is worth %ld", what, j->came[k], j->prize[k]));
    check(gSeat->hero.cash - cash[k] == prize, fmt("%s: and he has %ld more", what, gSeat->hero.cash - cash[k]));
    j->raceOver();
    for (auto &w : missions.worker) w.restT = 0;
    return true;
  }
  static void everybodyLeaves() {
    for (Seat &s : seats()) standUp(s);
    check(playing() == 1, "one player is left");
  }
  void step(float dt) {
    if (game.mode != Game::PLAY) return;
    t += dt;
    for (Seat &s : seats()) {
      if (!s.hero.dead) s.hero.hp = 1;
      if (const Turn turn(s); s.hero.heat > 0) police.clear();
    }
    if (melbourne())
      quests();
    else
      jobs();
  }
  void jobs() {
    Missions::Invitation &ask = missions.invitation;
    switch (stage) {
      case 0:
        missions.done = missions.told = missions.raced = 0;
        purses();
        next();
        break;
      case 1: {
        if (t < .3f) break;
        check(shown(0, 0) == BI_MISSION, "the story begins with the first job");
        for (int m = 1; m < DEF_N; m++) {
          const bool on = m != FINALE && m != COINS;  // Murray has two jobs, and shows one at a time
          check(shown(0, m) == (on ? BI_JOB : -1), fmt("job %d is %s", m, on ? "open before its turn" : "not shown"));
          check(m == FINALE ? !missions.offered(m) : missions.offered(m) && missions.quarter(m), fmt("job %d has its rules", m));
        }
        check(shown(0, Missions::RACE_M) == BI_JOB, "street races are open");
        check(!(missions.told & ~1u), "nobody calls about a job before its turn");
        beside(1, MO);
        next();
        break;
      }
      case 2:
        if (t < .5f) break;
        check(has(gSeats[1].dash.tip, "before its turn, for a quarter of the pay"), "he is told before he asks: " + gSeats[1].dash.tip);
        press(1, K_ACT);
        next();
        break;
      case 3:
        if (t < .5f) break;
        check(ask.m == MO, "and can ask the others");
        check(has(gSeats[4].dash.tip, "a quarter of the pay"), "they are told before they join: " + gSeats[4].dash.tip);
        ask.yes = 0b110;
        ask.left = 0;
        next();
        break;
      case 4: {  // its turn comes while they are at it, and one of them leaves
        if (t < .5f) break;
        check(of(1) && of(1)->early && of(1) == of(2), "two do a job before its turn");
        missions.done = 0b11;
        gSeats[2].hero.hurt(9);
        next();
        break;
      }
      case 5:
        if (t < .5f) break;
        finish(1, DEF[MO].pay / 4, "before its turn");
        story(0b11, "before its turn");
        check(missions.offered(MO) && !missions.quarter(MO), "now it is its turn");
        next();
        break;
      case 6:
        if (t < .5f) break;
        check(shown(0, MO) == BI_MISSION, "it is part of the story again");
        begin(MO, 0b11010);
        finish(1, DEF[MO].pay, "in its turn");
        story(0b1011, "in its turn");
        begin(MO, 0b10);
        check(of(1) && of(1)->repeat, "it can be done again");
        finish(1, DEF[MO].pay / 4, "once more");
        story(0b1011, "once more");
        // Murray, who has two jobs
        missions.done = 1;
        beside(1, MURRAY);
        next();
        break;
      case 7:
        if (t < .5f) break;
        check(shown(0, MURRAY) == BI_MISSION && shown(0, COINS) < 0, "the job that the story waits for comes first");
        check(has(gSeats[1].dash.tip, DEF[MURRAY].name) && has(gSeats[1].dash.tip, "T: NINE TONS"), "he hears of the other one: " + gSeats[1].dash.tip);
        press(1, K_T);
        next();
        break;
      case 8:
        if (t < .5f) break;
        check(shown(0, COINS) == BI_JOB && shown(0, MURRAY) < 0, "T brings the other one");
        check(has(gSeats[1].dash.tip, "join NINE TONS"), "which he can ask for: " + gSeats[1].dash.tip);
        check(!missions.host[MURRAY].on && missions.host[COINS].on, "and Murray stands there once");
        press(1, K_ACT);
        next();
        break;
      case 9:
        if (t < .3f) break;
        check(ask.m == COINS, "he asks for that one");
        ask = Missions::Invitation();
        begin(COINS, 0b10);
        check(missions.running(MURRAY) && !missions.doing(MURRAY), "nobody can be sent to Murray while he is busy");
        finish(1, DEF[COINS].pay / 4, "the other job");
        story(1, "the other job");
        // the finale
        missions.done = 1 | 1 << 8 | 1 << 9 | 1 << 10;
        check(missions.offered(FINALE) && !missions.quarter(FINALE), "the finale opens after the three before it");
        begin(FINALE, 0b10);
        finish(1, DEF[FINALE].pay, "the finale");
        story(1 | 0xf << 8, "the finale");
        check(missions.roll >= 0, "the credits roll");
        missions.roll = -1;
        begin(FINALE, 0b10);
        finish(1, DEF[FINALE].pay / 4, "the finale again");
        check(missions.roll < 0, "but only once");
        missions.done = 1;
        begin(CARS, 0b10010);
        check(of(1) && of(1)->early, "a race of the story before its turn");
        if (of(1)) check(of(1)->racePrize(1) == DEF[CARS].pay / 4 && of(1)->racePrize(2) == DEF[CARS].pay / 8, "it pays a quarter, too");
        next();
        break;
      case 10:
        if (!wins(1, DEF[CARS].pay / 4, "a race of the story")) break;
        story(1, "a race of the story");
        next();
        break;
      case 11:
        if (t < .3f) break;
        begin(Missions::RACE_M, 0b10010);
        next();
        break;
      case 12:
        if (!wins(1, raceDef(Missions::RACE_M).purse, "a street race")) break;
        story(1, "a street race");
        check(missions.raced == 1 && saves.take().races == 1, "street races count as they always have");
        // what is left for somebody who is alone
        begin(5, 0b1);
        check(of(0) && of(0)->early, "the host begins one before its turn");
        everybodyLeaves();
        next();
        break;
      case 13: {
        if (t < .3f) break;
        finish(0, DEF[5].pay / 4, "alone with it");
        story(1, "alone with it");
        missions.worker[0].failed = 5, missions.worker[0].failT = 20;
        gSeats[0].dash.tip.clear();
        next();
        break;
      }
      case 14:
        if (t < .3f) break;
        for (int m = 0; m < DEF_N; m++) check(missions.offered(m) == (m == 1) && (m == 1 || shown(0, m) < 0), fmt("job %d is as the story has it", m));
        check(shown(0, Missions::RACE_M) < 0, "street races wait for Murray again");
        check(!has(gSeats[0].dash.tip, "try again"), "and what was before its turn cannot be tried again");
        next();
        break;
      default: break;
    }
  }
  void quests() {
    switch (stage) {
      case 0:
        std::fill(missions.quests, missions.quests + QUEST_N, 0);
        missions.told = 0;
        purses();
        next();
        break;
      case 1:
        if (t < .3f) break;
        for (int q = 0; q < QUEST_N; q++) check(shown(0, q) == (q == Q_BUS ? -1 : BI_MISSION), fmt("quest %d is %s", q, q == Q_BUS ? "not open" : "open"));
        begin(Q_LOST, 0b110);
        next();
        break;
      case 2:
        if (t < .3f) break;
        finish(1, QUESTS[Q_LOST].pay, "before the first coffee");
        check(missions.quests[Q_LOST] == 1 && saves.take().quests[Q_LOST] == 1, "it counts");
        begin(Q_LOST, 0b110);
        finish(1, QUESTS[Q_LOST].pay / 2, "the second round");
        check(!(missions.told & ~1u), "nobody else calls before the first coffee");
        begin(Q_RACE, 0b110);
        next();
        break;
      case 3:
        if (!wins(1, QUESTS[Q_RACE].pay, "the race")) break;
        check(missions.quests[Q_RACE] == 1, "it counts, too");
        for (int q = 0; q < Q_BUS; q++) missions.quests[q] = 1;
        check(missions.questOpen(Q_BUS), "the bus comes after all the others");
        std::fill(missions.quests, missions.quests + QUEST_N, 0);
        missions.quests[Q_LOST] = 1;
        everybodyLeaves();
        next();
        break;
      case 4:
        if (t < .3f) break;
        for (int q = 0; q < QUEST_N; q++) check((shown(0, q) >= 0) == (q == Q_COFFEE), fmt("alone, quest %d waits for the first coffee", q));
        stage = STAGES - 1;
        next();
        break;
      default: break;
    }
  }
};
