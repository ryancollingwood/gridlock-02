// ---- jobs that a level adds ----
// One job with every kind of stage, and one that waits for it. It is played to its end, alone or with several players; then each stage that can go wrong does.
struct MadeTest {
  int first = 0, second = 0, stage[16] = {}, n = 0;
  int players = 1;
  static Job *of() { return missions.jobOf(gSeats[0]); }
  int put(Edit e, int kind_of, int order) {
    e.kind = (EditKind)kind_of, e.order = order;
    const int id = workshop.set(e);
    check(id, std::string("it can be added: ") + (workshop.why ? workshop.why : ""));
    return id;
  }
  int add(int kind, vec3 p, int amount = -1, int time = 0, const char *text = "", int car = -1, int who = -1) {
    Edit e;
    e.of = first, e.what = kind, e.p = p, e.amount = amount < 0 ? STAGES[kind].amount : amount, e.time = time, e.text = text, e.car = car, e.who = who;
    const int id = put(e, ED_STAGE, 10 * (n + 1));
    return stage[n++] = id;
  }
  void stop(int of, int k, vec3 p) {
    Edit e;
    e.of = of, e.p = p;
    put(e, ED_STOP, k);
  }
  int job(vec3 p, const char *name, int after) {
    Edit e;
    e.who = C_GIO, e.pay = 400, e.needs = 0, e.text = name, e.p = p, e.after[0] = after;
    return put(e, ED_MADE, 0);
  }
  void write(vec3 home) {
    const vec3 side = elsewhere(home, 14, 120, false), a = elsewhere(home, 40, 300, true), b = elsewhere(a, 60, 300, true), c = elsewhere(b, 90, 400, true);
    first = job(side, "EVERYTHING", 0);
    second = job(elsewhere(side, 16, 200, false, {side, home}), "AFTERWARDS", first);
    add(SG_SAY, side, 0, 0, "This is a test, 100% of it. %s %n", -1, C_GIO);
    add(SG_SAY, side, 0, 0, "Is it?", -1, C_DEX);
    add(SG_SAY, side, 1, 0, "I forgot something.", -1, C_GIO);
    add(SG_GO, elsewhere(side, 20, 200, false), 0, 60, "Walk round the corner");
    add(SG_CAR, a, 0, 0, "", VK_MUSCLE);
    add(SG_DRIVE, b, 50, 90);
    const int f = add(SG_FETCH, a, 0, 90, "", -1, C_FARE);
    vec3 p = a;
    for (int i = 0; i < 4; i++) stop(f, i + 1, p = elsewhere(p, 25, 200, false));
    const int r = add(SG_RACE, a, 2, 300);
    stop(r, 1, b), stop(r, 2, c), stop(r, 3, elsewhere(c, 90, 400, true));
    add(SG_TRICKS, elsewhere(side, 20, 200, false), 1500, 60);
    add(SG_CHASE, c, 0, 200, "", VK_COMPACT);
    add(SG_POLICE, a, 2);
    add(SG_POLICE, a, 0, 100);
    add(SG_SAY, a, 2, 0, "That was all.", -1, C_GIO);
    Edit e;
    e.of = second, e.what = SG_GO, e.p = a;
    put(e, ED_STAGE, 1);
  }
  // Does what the stage asks for, as somebody would who can fly.
  void help(int f) {
    Job *j = of();
    if (!j) return;
    if (f % 15 == 0) gSeats[0].in.hit[K_OK] = true;
    if (j->cur != JobTools::MADE || places.busy() || j->talking() || f % 20 != 10 || j->st >= (int)j->made->stage.size()) return;
    const Turn turn(gSeats[j->boss]);
    const MadeJob::Stage &s = j->made->stage[(size_t)j->st];
    Vehicle *c = ride();
    auto carTo = [&](vec3 p) {
      W.stream(p, {0, 0, 0}, true);
      c->p = {p.x, W.ground(p.x, p.z, p.y + 2).y + .3f, p.z};
      c->v = c->w = {0, 0, 0};
    };
    const vec3 g = gSeat->dash.goal;
    if (!c && j->pull >= 0 && cars.v[j->pull].on) {
      W.stream(cars.v[j->pull].p, {0, 0, 0}, true);
      gSeat->player->enter(j->pull);
      return;
    }
    switch (s.kind) {
      case SG_FETCH:
        if (j->crew & (j->crew - 1)) {  // everybody goes to another one
          for (Seat &o : seats())
            if (o.no() < (int)s.stop.size()) {
              const Turn his(o);
              jumpTo(s.stop[(size_t)o.no()], s.stop[(size_t)o.no()].y + 1);
            }
        } else
          jumpTo(g, g.y + 1);
        break;
      case SG_RACE:
        if (!c) break;
        if (j->race.gate.empty())
          carTo(g);
        else if (j->race.count <= 0)
          carTo(j->race.g(j->race.at));
        break;
      case SG_TRICKS:
        if (j->num[4] == 0) {
          jumpTo(s.p, s.p.y + 1);
          gSeat->player->toBoard();
        } else
          gSeat->sk8->score += 800;
        break;
      case SG_CHASE:
        if (j->num[4] == 0)
          jumpTo(g + vec3{6, 0, 0}, g.y + 1);
        else if (Vehicle *q = j->veh(4))
          q->health = .2f;
        break;
      case SG_POLICE:
        for (Seat &o : seats()) {
          const Turn his(o);
          police.clear();
        }
        break;
      default:
        if (!gSeat->dash.goalOn) break;
        c ? carTo(g) : jumpTo(g, g.y + 1);
    }
  }
  void well() {
    for (Seat &s : seats()) s.hero.hp = 1;
  }
  bool said(const char *a) const {
    return std::any_of(gSeats[0].dash.big.begin(), gSeats[0].dash.big.end(), [&](const auto &b) { return b.a == a; });
  }
  void begin(int id, int from) {
    if (Job *j = of()) j->giveUp();
    for (Seat &s : seats()) {
      const Turn turn(s);
      if (s.hero.veh >= 0) gSeat->player->toFoot(s.hero.p, 0);
      police.clear();
      s.hero.healAll();
      s.dash.big.clear();
    }
    playOn(10);
    Job &j = missions.vacant();
    if (players > 1) {
      j.start(id, (1u << players) - 1);
      if (from) {
        const MadeJob &m = *j.made;
        j.next(from);
        const Turn turn(gSeats[j.boss]);
        jumpTo(m.before((size_t)from), m.before((size_t)from).y + 1);
        float yaw = 0;
        const vec3 p = JobTools::kerbSide(gSeat->hero.p, &yaw);
        W.stream(p, {0, 0, 0}, true);
        if (Vehicle *c = m.wantsCar((size_t)from) ? j.need(0, VK_MUSCLE, p, yaw) : nullptr) gSeat->player->enter(c->id);
      }
    } else
      j.madeBegin(id, true, true, from);
    playOn(100);
  }
  // Runs until the job is over, or for so many seconds. Returns whether it is over.
  template <class F>
  bool until(float s, F &&f) {
    for (int i = 0; i < (int)(s * 60); i++) {
      if (!of()) return true;
      f(i);
      well();
      for (Seat &s : seats()) s.dash.age(1 / 60.f);  // nobody draws, so nobody reads
      playOn(1);
    }
    return !of();
  }
};
static void testMade(int seed, int players) {
  MadeTest T;
  T.players = players;
  gLevel = Level();
  gLevel.on = true, gLevel.id = 0x3ade, gLevel.name = "NEW JOBS", isHere(gLevel);
  srand((unsigned)seed);
  if (!readyCity()) return;
  gStory = false;
  T.write(gSeat->hero.p);
  if (failures) return;
  playOn(2);
  std::string why;
  Level back;
  check(Level::parse(gLevel.text(), back, why) && back.list == gLevel.list, "the jobs are read back as they were: " + why);
  for (const auto &t : missions.troubles()) check(false, "nothing is wrong with them: " + t.why);
  check(missions.mades.size() == 2 && missions.madeOffered(*missions.madeJob(T.first)) && !missions.madeOpen(*missions.madeJob(T.second)),
        "the second one waits for the first");
  while (gTaken < players) check(sitDown(gSeats[0].hero.p + turned({1, 0, 0}, (float)gTaken) * 3.f), "there is a seat for everybody");
  missions.done = 1, missions.callT = 1e9f;
  playOn(100);

  // It is offered to whoever comes by, and he does all of it.
  const MadeJob &m = *missions.madeJob(T.first);
  const vec3 spot = m.at + yawDir(m.yaw) * 1.5f;
  jumpTo(spot, spot.y + 1);
  for (Seat &s : seats()) missions.worker[s.no()].restT = 0;
  if (players == 1) {
    for (int i = 0; i < 200 && !T.of(); i++) playOn(1);
  } else {
    playOn(4);
    check(gSeat->dash.tip.find("EVERYTHING") != std::string::npos, "everybody can be asked to join: " + gSeat->dash.tip);
    gSeat->in.hit[K_ACT] = true;
    playOn(4);
    check(missions.invitation.m == T.first, "and they are");
    for (Seat &s : seats())
      if (s.no()) s.in.hit[K_T] = true;
    for (int i = 0; i < 2400 && !T.of(); i++) playOn(1);
  }
  check(T.of() && T.of()->cur == JobTools::MADE && T.of()->name() == T.first, "the job begins");
  if (!T.of()) return;
  check(__builtin_popcount(T.of()->crew) == players, "with all of them");
  std::vector<long> cash;
  for (Seat &s : seats()) cash.push_back(s.hero.cash);
  const long marks = saves.marks().back();
  uint32_t seen = 0;
  int last = -1;
  const Edit change = *gLevel.find(T.stage[3]);
  const bool over = T.until(260, [&](int f) {
    const Job *j = T.of();
    seen |= 1u << j->st, last = j->st;
    if (f == 30) {  // somebody changes it meanwhile
      Edit e = change;
      e.p += vec3{0, 0, 1};
      check(workshop.set(e) && workshop.take(T.stage[12]), "a stage can be changed and another one taken away");
    }
    if (f == 40) check(j->made->stage.size() == 13 && missions.madeJob(T.first)->stage.size() == 12, "a job that is running goes on as it began");
    T.help(f);
  });
  check(over && T.said("JOB DONE"), fmt("it is played to its end, and not only to stage %d of 13", last));
  check((seen & 0xbf8) == 0xbf8, fmt("stage by stage (%x)", seen));
  check(missions.madeDone(T.first) && missions.madeOpen(*missions.madeJob(T.second)), "it is done, and the second one is open");
  check(saves.marks().back() == marks + 1, "which is worth saving at once");
  for (Seat &s : seats()) check(s.hero.cash >= cash[(size_t)s.no()] + 400, fmt("player %d is paid", s.no()));
  workshop.undo(), workshop.undo();
  playOn(2);

  // Afterwards, also after starting again.
  SaveData d;
  d.made = missions.madeList;
  SaveData e;
  check(Saves::parse(Saves::text(d), e) && e.made == d.made && e.made.size() == 1, "what is done is in the saved game");
  check(players > 1 || !missions.madeOffered(m), "it is not offered again to somebody who is alone");

  // Things that go wrong.
  struct Way {
    int stage;
    const char *what;
    std::function<void(Job &, int)> f;
  };
  auto hurry = [](Job &j, int) { if (j.num[0] > 1) j.num[0] = 1; };
  const Way ways[] = {
      {3, "time is up", hurry},
      {5, "the car is wrecked", [](Job &j, int f) { if (f == 30 && j.veh(0)) j.veh(0)->health = 0, j.veh(0)->wrecked = true; }},
      {5, "the car is dented", [](Job &j, int f) { if (f > 30 && j.num[1] > 0 && j.veh(0)) j.veh(0)->health = j.nurseHp = .3f; }},
      {6, "nobody is found in time", hurry},
      {7, "the race is lost", [&](Job &j, int f) {
         if (j.race.gate.empty())
           T.help(f);
         else if (j.race.count <= 0)
           j.race.home = 2, j.race.at = j.race.last() + 1, j.race.place = 3, j.race.over = true;
       }},
      {8, "he rolls off", [&](Job &j, int f) {
         if (j.num[4] == 0) return T.help(f);
         for (Seat &s : seats()) {
           const Turn turn(s);
           if (f % 60 == 0) jumpTo(j.made->at, j.made->at.y + 1);
         }
       }},
      {9, "it gets away", [&](Job &j, int f) { j.num[4] == 0 ? T.help(f) : hurry(j, f); }},
      {10, "the police are not lost", [&](Job &j, int f) { hurry(j, f); for (Seat &s : seats()) s.hero.heat = 2; }},
  };
  for (const Way &w : ways) {
    T.begin(T.first, w.stage);
    check(T.of() && T.of()->st == w.stage + (w.stage == 10), fmt("somebody can begin with stage %d (%d)", w.stage, T.of() ? T.of()->st : -1));
    if (!T.of()) continue;
    const bool out = T.until(70, [&](int f) { w.f(*T.of(), f); });
    check(out && T.said("JOB BUNGLED"), std::string("it goes wrong when ") + w.what + (T.of() ? fmt(" (stage %d, %.1f)", T.of()->st, T.of()->num[0]) : ""));
    check(missions.worker[0].failed == T.first && missions.worker[0].failT > 0, "and he may try again");
  }
  if (players == 1) {
    playOn(4);
    gSeat->in.hit[K_T] = true;
    playOn(120);
    check(T.of() && T.of()->name() == T.first && T.of()->st > 0, "T begins it again, without the talking");
  }
  if (Job *j = T.of()) j->giveUp();

  // The level loses it: its stages go with it, and all come back.
  const size_t all = gLevel.list.size();
  T.begin(T.first, 3);
  check(workshop.take(T.first), "a job can be taken away");
  playOn(30);
  check(gLevel.list.size() == 2 && missions.mades.size() == 1 && T.of(), "with everything that belongs to it, while somebody does it");
  if (Job *j = T.of()) j->fail("");
  playOn(4);
  gSeat->in.hit[K_T] = true;
  playOn(60);
  check(!T.of(), "it cannot be tried again");
  check(workshop.undo() && gLevel.list.size() == all && gLevel.text() == back.text(), "undo brings all of it back");
}
