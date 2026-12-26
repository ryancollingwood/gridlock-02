// ---- one job, while it is done ----
// Everything that belongs to it and to nothing else: how far it is, its cars and people, the race, the talking scene, and who is in it. What belongs to the
// city (what has been done, who offers what, what he owns) is in Missions.
// The scripts speak of one player. With several it is the boss of the moment, one of the crew: gSeat is he while they run, and what they tell him the others
// are told too. See 10_jobs_together.inc.
struct Job : JobTools {
  int cur = -1, st = 0;  // which one, numbered as in DEF, or TAXI and so on; -1: none. st: its stage
  float t = 0, total = 0;  // seconds in this stage, and in all
  bool fresh = false, enter = false;  // the first tick of a stage; the next tick will be one
  bool story = false;                 // it can be tried again when it goes wrong
  uint32_t crew = 1;                  // who is in it: a bit for each seat
  int boss = 0;
  int no = 0;           // its place in Missions::jobs
  bool shared = false;  // it was begun by several and more than one is left. It never comes back: whoever is alone in a job stays alone
  Slot car[12];
  CastMember act[8];
  Race race;
  int came[SEATS] = {};  // the place of each player in the last race, 0 for whoever did not come in
  long prize[SEATS] = {};
  Driver drv[8];
  float num[8] = {}, nurseHp = 0, tipT = 0, stuckT = 0;  // num: whatever the script wants to remember
  int nurseV = -1, pull = -1;
  std::vector<int> goons;
  vec3 mark[4];
  int cnt = 0;
  // a talking scene: the player stands still, the camera cuts between the speakers
  struct Beat {
    int who;
    const char *text;
  };
  std::vector<Beat> scene;
  size_t beat = 0;
  float beatT = 0, beatD = 0;
  int with = 0;
  std::function<void()> after;
  bool own = false, rerun = false, face = false;  // rerun: a second try, which skips the opening scene. face: the camera is about to turn to the next goal
  // How it stands in the story, decided as it begins, so that nobody who comes or goes changes it. early: before its turn, so the story does not count it.
  // repeat: done already. Both pay a quarter
  bool early = false, repeat = false;
  // points for tricks: what each has scored since they count, and his score when that was last looked at. offT: so long nobody has been where they count
  Big got[SEATS] = {}, scoreWas[SEATS] = {};
  float offT = 0;
  // a shift
  long shift = 0;
  int streak = 0, level = 0;
  std::string where;
  // a quest of Melbourne
  int quest = 0;
  QuestPlan plan;
  std::shared_ptr<const MadeJob> made;  // a job of the level, for MADE

  bool in(const Seat &s) const { return crew >> s.no() & 1; }
  // Which one, by the numbers that jobs are proposed with: see Missions::Invitation. -1 for shifts and skate spots.
  int name() const {
    return race.racer.size() ? race.contest : cur == QUEST ? quest : cur == MADE ? made->id : cur == STREET ? RACE_M + cnt : cur == CROSS ? PIT : cur < DEF_N ? cur : -1;
  }
  template <class F>
  void each(F &&f) {  // in the turn of everybody in the job
    for (Seat &s : seats())
      if (in(s)) {
        const Turn turn(s);
        f();
      }
  }
  template <class F>
  bool anyone(F &&f) {  // whether it is true of somebody in the job, in his turn
    bool b = false;
    each([&] { b |= f(); });
    return b;
  }
  void pay(long d, const char *why = nullptr) {  // the same for everybody in the job
    each([&] { places.pay(d, gSeat->no() == boss ? why : nullptr); });
  }
  // With several in the job: where it goes on after this stop, so that somebody can wait there.
  void nextStop(vec3 p) {
    if (!(crew & (crew - 1))) return;
    gSeat->dash.blip(p, 0x7ad0ff, BI_DOT, true, "The stop after this one");
    beacons.add(onLand(p), .8f, 0x7ad0ff, false);
  }
  Seat &nearestIn(vec3 p) {  // of those in the job
    Seat *b = gSeat;
    for (Seat &s : seats())
      if (in(s) && len2(s.hero.p - p) < len2(b->hero.p - p)) b = &s;
    return *b;
  }
  void rest(float t);  // so long nobody in it is offered anything else
  void dip(std::function<void()> f) { places.dip(std::move(f), this); }  // its next step, done in the dark unless the job is over before
  // its beginning and its end: 06b_job_life.inc
  void begin(int m, bool place, bool again = false);
  void sideBegin(int kind, int n = 0);
  void questBegin(int q, bool again = false);
  void start(int m, uint32_t who);
  void pass(const char *last = nullptr);
  void questPass();
  void madeBegin(int id, bool place, bool again = false, int from = 0);
  void madePass();
  void madeStep(float dt);
  void release(int k);
  void fail(const std::string &why);
  void quit(const std::string &why);
  void giveUp();
  void phone(int who, const char *s, float in = 0);
  // its stages
  void work(float dt);
  void script(float dt);
  void side(float dt);
  void taxi(float dt);
  void vigil(float dt);
  void street(float dt);
  void cross(float dt);
  void tricks(float dt);
  void questStep(float dt);
  // with several players
  void together(float dt);
  void chooseBoss();
  bool trickSpot(vec3 &p, float &R) const;
  bool onSpot() const;
  bool offSpot(float dt);
  void countTricks();
  Big tricked(float start);
  void raceBegin(int m, uint32_t who);
  void raceTogether(float dt);
  void raceOver();
  long racePrize(int n) const;
  int wantedCar();
  Race::Racer *racer();
  void raceAgain(Race::Racer &me);
  void dirt(Vehicle &c, Race::Foe &o, float top, float dt);
  // ---- what the scripts are written with ----
  void next(int s = -1) {
    st = s < 0 ? st + 1 : s;
    t = 0;
    enter = true;
  }
  vec3 mine_right() const { return gSeat->hero.riding() && gSeat->hero.veh >= 0 ? cars.v[gSeat->hero.veh].right() : vec3{0, 0, 1}; }
  Vehicle *veh(int k) const {
    const Slot &s = car[k];
    return s.i >= 0 && cars.v[s.i].on && cars.v[s.i].gen == s.gen ? &cars.v[s.i] : nullptr;
  }
  bool lost(int k) const { return car[k].i >= 0 && !veh(k); }
  bool aboard(int k) const { return gSeat->hero.riding() && gSeat->hero.veh >= 0 && veh(k) && gSeat->hero.veh == car[k].i; }
  // Puts a mission car in its place as soon as the streets there are loaded. Null until then.
  Vehicle *need(int k, int kind, vec3 p, float yaw, vec3 col = {-1, 0, 0}) {
    if (Vehicle *c = veh(k)) return c;
    if (car[k].i >= 0 || len2(flat(p - gSeat->hero.p)) > 140 * 140 || !Driver::loaded(p)) return nullptr;
    p = onLand(p);
    for (auto &c : cars.v)
      if (c.on && !Player::anyone(c.id) && !c.mission && len(c.p - p) < VEH[kind].half.x + c.s().half.x + .6f) cars.remove(c.id);
    int i = cars.spawn(kind, p, yaw, VM_PARKED, col);
    if (i < 0) {
      int far = -1;
      float fd = 60;
      for (auto &c : cars.v)
        if (c.on && !c.mission && !Player::anyone(c.id) && c.driver != DR_COP) {
          float d = awayFromSeats(c.p);
          if (d > fd) {
            fd = d;
            far = c.id;
          }
        }
      cars.remove(far);
      i = cars.spawn(kind, p, yaw, VM_PARKED, col);
    }
    if (i < 0) return nullptr;
    cars.v[i].mission = true;
    car[k] = {i, cars.v[i].gen};
    return &cars.v[i];
  }
  // The same for whatever the player drives on a job, so that one bad corner does not cost him the evening.
  void nurse(float f) {
    if (gSeat->hero.veh != nurseV) {
      nurseV = gSeat->hero.veh;
      nurseHp = 0;
    }
    tough(mine(), f, nurseHp);
  }
  bool dead(int k) const { return car[k].i >= 0 && (!veh(k) || veh(k)->wrecked || veh(k)->health < .1f); }
  static vec3 nearSpray() {
    vec3 b = SPRAY[0].p;
    for (auto &q : SPRAY)
      if (len2(q.p - gSeat->hero.p) < len2(b - gSeat->hero.p)) b = q.p;
    return b;
  }
  // How hard somebody in the job ran into mission car k in this tick, m/s. Ramming hurts these more than it hurts the rest of the city.
  float rammed(int k) const {
    float m = 0;
    auto theirs = [&](int c) {  // the car of somebody in the job
      for (const Seat &s : seats())
        if (in(s) && s.hero.veh == c && (c >= 0 || gTaken == 1)) return true;
      return false;
    };
    if (veh(k))
      for (auto &e : gEvents.last)
        if (e.type == EV_CRASH && ((e.who == car[k].i && isPlayer(e.by) && in(seatOf(e.by))) || (theirs(e.who) && len2(flat(e.p - cars.v[car[k].i].p)) < 16)))
          m = std::max(m, e.mag);
    return m;
  }
  void show(int k, unsigned col, int icon, const char *name = nullptr) {
    if (Vehicle *c = veh(k)) gSeat->dash.blip(c->p, col, icon, true, name);
  }
  // Mission car k is where he should be: points him back to it when he is not aboard.
  bool atWheel(int k, const char *what) {
    if (Vehicle *c = veh(k)) {
      tipT = c->up().y < .35f && len(c->v) < 1.5f && c->s().cls == VC_CAR ? tipT + DT : 0;
      if (tipT > 3) {
        tipT = 0;
        float w = c->yaw();
        c->p.y = W.ground(c->p.x, c->p.z, c->p.y + 1).y + .2f;
        c->q = qaxis({0, 1, 0}, -w);
        c->v = c->w = {0, 0, 0};
        snd.play(SX_THUD, .6f);
      }
    }  // on its roof nobody could get in: friendly New Yorkers turn it over
    if (aboard(k)) {
      stuckT = 0;
      return true;
    }
    if (Vehicle *c = veh(k)) {
      pull = c->id;
      if (gSeat->hero.mode == PM_ENTER && (stuckT += DT) > 9) {
        float s;
        int l = gMap.nearest(c->p, &s, {0, 0, 0}, false, 40);
        stuckT = 0;
        if (l >= 0) {
          vec3 d, q = gMap.at(l, s, &d);
          for (auto &o : cars.v)
            if (o.on && !o.mission && !isPlayer(o.driver) && len2(o.p - q) < 40) cars.remove(o.id);
          c->p = q + vec3{0, .2f, 0};
          c->q = qaxis({0, 1, 0}, -atan2f(d.z, d.x));
          c->v = c->w = {0, 0, 0};
          snd.play(SX_THUD, .5f);
          gSeat->dash.hint("Two pigeons and a tourist pull it out onto the road", 3);
        }
      }  // wedged where he cannot climb in
      gSeat->dash.task = what;
      gSeat->dash.goalOn = true;
      gSeat->dash.goal = c->p;
      gSeat->dash.blip(c->p, 0x4aa8ff, BI_CAR, true);
      beacons.add(c->p, 1.4f, 0x4aa8ff);
    }
    return false;
  }
  void talk(int slot, std::vector<Beat> b, std::function<void()> then = nullptr) {
    if (rerun && st == 0) {
      then();
      face = true;
      return;
    }
    if (gTaken > 1) {  // nobody is held up: they hear it on the way
      for (auto &q : b) gSeat->dash.talk(CAST_NAME[q.who], q.text);
      after = std::move(then);
      return;
    }
    with = slot;
    scene = std::move(b);
    beat = 0;
    beatT = 0;
    beatD = 0;
    after = std::move(then);
    gSeat->dash.line.clear();
    gSeat->dash.lineT = 0;
  }
  bool talking() const { return !scene.empty(); }

  // The last good moment of a long job: T goes back to it, in the same car.
  struct Save {
    int m = -1, st = 0, kind = 0, cnt = 0;
    vec3 p, col;
    float yaw = 0, heat = 0, health = 1, num[8] = {};
    int slot = 0;
  } save;
  void keep(int slot = 0) {
    const Vehicle *c = mine();
    if (!c) c = veh(slot);
    if (!c) return;
    save.slot = slot;
    save.health = std::max(.8f, c->health);
    save.m = cur;
    save.st = st;
    save.cnt = cnt;
    save.kind = c->kind;
    save.p = c->p;
    save.col = c->col;
    save.yaw = c->yaw();
    save.heat = gSeat->hero.heat;
    std::copy(num, num + 8, save.num);
  }
  void resume() {
    st = save.st;
    cnt = save.cnt;
    std::copy(save.num, save.num + 8, num);
    act[0].on = false;
    W.stream(save.p, {0, 0, 0}, true);
    gSeat->player->toFoot(save.p, save.yaw);
    for (auto &c : cars.v)
      if (c.on && !Player::anyone(c.id) && len2(c.p - save.p) < 100) cars.remove(c.id);
    if (Vehicle *c = need(save.slot, save.kind, save.p + vec3{0, .3f, 0}, save.yaw, save.col)) {
      c->health = save.health;
      gSeat->player->enter(c->id);
    }
    gSeat->viewer.turnAll(save.yaw);
    police.resume(save.heat);
  }
  int goon(vec3 p, float yaw, float hp = .35f) {
    static Rng q(77);
    int i = police.thug(onLand(p), yaw, WP_FISTS, bootLook(q), false, hp, no);
    if (i >= 0) goons.push_back(i);
    return i;
  }  // one of Lott's Boot Boys, on guard until roused
  void clean() {
    police.callOff(no);
    goons.clear();
    for (auto &s : car) {
      if (s.i >= 0 && cars.v[s.i].on && cars.v[s.i].gen == s.gen) {
        Vehicle &c = cars.v[s.i];
        c.mission = false;
        if (isOther(c.driver)) {
          c.driver = DR_NONE;
          c.in = VehCtl();
          c.in.brk = 1;
        }
        if (len(c.p - nearestSeat(c.p).hero.p) > 130) cars.remove(s.i);
      }
      s = Slot();
    }
    scene.clear();
    after = nullptr;
    places.dipOff(this);
    own = false;
    gSeat->dash.clearJob();
  }
