struct Grid;
struct Missions {
  enum { TAXI = 20, VIGIL, STREET, CROSS, TRICKS, QUEST };
  int cur = -1, st = 0;
  float t = 0, total = 0;
  bool fresh = false, enter = false;
  uint32_t done = 0;
  int failed = -1;
  float failT = 0, restT = 0;
  bool story = false;
  int calls = 0;
  struct Slot {
    int i = -1;
    uint32_t gen = 0;
  };
  Slot car[12];
  CastMember act[8];
  Race race;
  Driver drv[8];
  float num[8] = {}, nurseHp = 0, tipT = 0, stuckT = 0;
  int nurseV = -1, pull = -1;
  std::vector<int> goons;
  vec3 mark[4];
  int cnt = 0;
  Rng r{2002};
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
  struct Call {
    float t;
    int who;
    const char *text;
  };
  std::vector<Call> call;
  // ---- several players: one job at a time for the whole city ----
  // The scripts below speak of one player. With several it is the boss of the moment, one of the crew: gSeat is he while they run, and what they tell him the
  // others are told too. See 10_jobs_together.inc.
  uint32_t crew = 1;  // who is in the job: a bit for each seat
  int boss = 0;
  struct Invitation {
    int m = -1;  // the job, or the quest in Melbourne, or RACE_M + a street race; -1: there is none
    float left = 0;
    uint32_t yes = 0;
    vec3 at;
    int by = 0;        // who asked. His place is kept while the police are after him
    bool off = false;  // he has changed his mind
  } invitation;
  static constexpr int RACE_M = 100, GRID = 4;  // so many can start in a race
  static bool isRace(int m) { return m >= RACE_M || (melbourne() ? m == Q_RACE : m == 4 || m == 9); }
  static int placesIn(int m) { return std::min(playing(), isRace(m) ? (int)GRID : SEATS); }  // how many can join
  static constexpr float NOTICE = 30;  // seconds to make up one's mind
  bool in(const Seat &s) const { return crew >> s.no() & 1; }
  void pay(long d, const char *why = nullptr) {  // the same for everybody in the job
    for (Seat &s : seats())
      if (in(s)) {
        const Turn turn(s);
        places.pay(d, s.no() == boss ? why : nullptr);
      }
  }
  const char *nameOf(int m) const;
  Grid gridFor(int m) const;
  vec3 raceAt(int m) const;  // where its cars stand
  void raceOffers();
  void raceBegin(int m, uint32_t who);
  void raceTogether(float dt);
  void dirt(Vehicle &c, Race::Foe &o, float top, float dt);
  static void gridClear(const vec3 *p);
  void raceAgain(Race::Racer &me);
  void raceOver();
  long racePrize(int n) const;
  Race::Racer *racer();
  int came[SEATS] = {};  // the place of each player in the last race, 0 for whoever did not come in
  long prize[SEATS] = {};
  int wantedCar();
  void propose(int m);
  void invite(float dt);
  void start(int m, uint32_t who);
  void chooseBoss();
  void together(float dt);
  template <class F>
  void tellAll(uint32_t whom, F &&f);
  float ring = 0;
  Look dex;

  void init() {
    places.init();
    if (melbourne()) questPosts();
  }
  // ---- what the scripts are written with ----
  void next(int s = -1) {
    st = s < 0 ? st + 1 : s;
    t = 0;
    enter = true;
  }
  void say(int who, const char *s) { gSeat->dash.talk(CAST_NAME[who], s); }
  void phone(int who, const char *s, float in = 0) { call.push_back({in, who, s}); }
  void task(const std::string &s) { gSeat->dash.task = s; }
  void goal(vec3 p, const std::string &s, float R = 3, bool light = true) {
    gSeat->dash.task = s;
    gSeat->dash.goalOn = true;
    gSeat->dash.goal = p;
    gSeat->dash.blip(p, 0xffd040, BI_GOAL, true);
    if (light) beacons.add(onLand(p), R, 0xffc030);
  }
  static void hint_(const std::string &s, float d = 5) { gSeat->dash.hint(s, d); }
  vec3 mine_right() const { return gSeat->hero.riding() && gSeat->hero.veh >= 0 ? cars.v[gSeat->hero.veh].right() : vec3{0, 0, 1}; }
  void noGoal(const std::string &s) {
    gSeat->dash.task = s;
    gSeat->dash.goalOn = false;
  }
  bool at(vec3 p, float R) const { return near2(p, gSeat->hero.p, R, 5); }
  bool driving(int kind) const { return gSeat->hero.riding() && gSeat->hero.veh >= 0 && cars.v[gSeat->hero.veh].kind == kind; }
  Vehicle *mine() const { return gSeat->hero.riding() && gSeat->hero.veh >= 0 ? &cars.v[gSeat->hero.veh] : nullptr; }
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
          float d = len(c.p - gSeat->hero.p);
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
  // A car that has to last: it keeps its wheels, and only share f of any damage counts. `last` remembers its health.
  static void tough(Vehicle *c, float f, float &last) {
    if (!c || c->wrecked) return;
    if (last <= 0 || c->health > last) last = c->health;
    c->health = last = last - (last - c->health) * f;
    c->broken &= ~(15u << VP_WHEEL_FL);
    c->loose &= ~(15u << VP_WHEEL_FL);
    for (float &q : c->toe) q = clampf(q, -.05f, .05f);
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
  // How hard the player ran into mission car k in this tick, m/s. Ramming hurts these more than it hurts the rest of the city.
  float rammed(int k) const {
    float m = 0;
    if (veh(k))
      for (auto &e : gEvents.last)
        if (e.type == EV_CRASH && ((e.who == car[k].i && isPlayer(e.by)) || (e.who == gSeat->hero.veh && len2(flat(e.p - cars.v[car[k].i].p)) < 16)))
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
  // Sees the keys before the player does. True while his hands are tied.
  bool keys(const Input &in) {
    if (awake < 0) awake = 0;
    if (in.hit[K_ACT]) gSeat->keys.act = true;
    if (in.hit[K_T]) gSeat->keys.retry = true;
    if (in.hit[K_OK] || in.hit[K_OLLIE] || in.hit[K_ENTER]) gSeat->keys.ok = true;
    if (talking() && (gTaken == 1 || this->in(*gSeat))) return true;
    if ((places.busy() && gSeat->front()) || (own && boss == gSeat->no()) || (race.count > 0 && racer())) return true;
    // F takes the car the job needs, also when something else is parked closer
    if (in.hit[K_ENTER] && gSeat->player->sinceMode > .2f && reach(wantedCar())) {
      gSeat->player->beginEnter(wantedCar());
      return true;
    }
    return false;
  }
  bool reach(int i) const {
    if (i < 0 || gSeat->hero.mode != PM_FOOT) return false;
    const Vehicle &c = cars.v[i];
    vec3 l = c.local(gSeat->hero.p + vec3{0, .5f, 0}), h = c.s().half;
    return c.on && !c.wrecked && (c.up().y > .35f || c.s().cls != VC_CAR) && len(c.v) < 7 && fabsf(l.x) < h.x + 2 && fabsf(l.z) < h.z + 2 && fabsf(l.y) < 2;
  }  // beside car i, and it can be got into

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
  void begin(int m, bool place, bool again = false) {
    if (!place || save.m != m) save.m = -1;
    rerun = again;
    auto go_ = [this, m] {
      cur = m;
      story = true;
      st = 0;
      t = total = 0;
      enter = true;
      cnt = 0;
      failed = -1;
      failT = 0;  // or T would still offer a job that is no longer there
      for (auto &n : num) n = 0;
      for (int i = 1; i < 8; i++) act[i].on = false;
      for (auto &c : car) c = Slot();
      race = Race();
      for (auto &d : drv) d = Driver();
      gSeat->dash.clearJob();
      if (DEF[m].phone)
        act[0].on = false;
      else
        act[0].put(DEF[m].who, DEF[m].at, DEF[m].yaw);
    };
    clean();
    if (!place) {
      go_();
      return;
    }
    places.dip([this, m, go_] {
      const Def &d = DEF[m];
      vec3 p = d.at + yawDir(d.yaw) * (d.phone ? .9f : 2.f);
      if (gSeat->hero.veh >= 0) {
        cars.v[gSeat->hero.veh].driver = DR_NONE;
        cars.v[gSeat->hero.veh].in = VehCtl();
      }
      W.stream(p, {0, 0, 0}, true);
      if (m == 0) {
        gSeat->player->toFoot({-33, 0, -1}, 0);
        gSeat->player->toBoard();
        gSeat->sk8->respawn(gSeat->hero.p, 0);
      } else
        gSeat->player->toFoot(Player::freeNear(onLand(p), p.y + .5f), wrapPi(d.yaw + PI));
      gSeat->viewer.turnAll(gSeat->hero.yaw);
      gSeat->hero.healAll();
      police.forgive();
      go_();
      if (save.m == m) resume();
    });
  }
  int goon(vec3 p, float yaw, float hp = .35f) {
    static Rng q(77);
    int i = police.thug(onLand(p), yaw, WP_FISTS, bootLook(q), false, hp);
    if (i >= 0) goons.push_back(i);
    return i;
  }  // one of Lott's Boot Boys, on guard until roused
  void clean() {
    police.callOff();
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
    own = false;
    gSeat->dash.clearJob();
  }
  // It is done: the credits roll beside whatever he does next (Front::credits), the limousine comes home, and from now on the block pays rent.
  void finale() {
    roll = 0;
    park(VK_LIMO, 0x0c0d10);
    phone(C_LORRAINE, "Checked the river, hon. Your limousine FLOATS. I left it outside your place. It smells like mints and bass.", 24);
    phone(C_MINA, "We own a parking lot now, Dex. A small one. Four spaces. You get the rent every morning. Don't be weird about it.", 34);
  }
  void park(int kind, unsigned col) {
    owns.push_back({kind, col});
    fetch(owns.size() - 1);
  }  // his from now on, and outside home
  void fetch(size_t i) {
    pick = i;
    garage = owns[i].first;
    garageCol = owns[i].second;
    giftGone = false;
    if (gift.i >= 0 && cars.v[gift.i].on && cars.v[gift.i].gen == gift.gen) {
      cars.v[gift.i].mission = false;
      if (!Player::anyone(gift.i)) cars.remove(gift.i);
    }
    gift = Slot();
  }
  void pass(const char *last = nullptr) {
    save.m = -1;
    const Def &d = DEF[cur];
    int m = cur;
    bool again = done >> m & 1;
    done |= 1u << m;
    pay(again ? d.pay / 4 : d.pay);
    gSeat->dash.say("JOB DONE", std::string(d.name) + (again ? "  (again)  $" : "  $") + commas(again ? d.pay / 4 : d.pay), 0xffc020, 5);
    snd.play(SX_PASSED, .75f);
    if (last) say(d.who, last);
    if (m == 11 && !again) finale();
    clean();
    cur = -1;
    story = false;
    restT = 6;
  }
  void fail(const std::string &why) {
    int m = cur;
    bool s = story;
    clean();
    cur = -1;
    story = false;
    restT = 5;
    gSeat->dash.say(s ? "JOB BUNGLED" : "OVER", why, 0xff5a4a, 4);
    snd.play(SX_FAILED, .65f);
    if (s) {
      failed = m;
      failT = 25;
    }
  }
  bool open(int m) const {
    if (m && !(done & 1)) return false;
    for (int n : DEF[m].need)
      if (n >= 0 && !(done >> n & 1)) return false;
    return true;
  }

