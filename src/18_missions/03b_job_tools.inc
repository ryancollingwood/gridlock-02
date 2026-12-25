// So many jobs or quests the city itself has: those that somebody can give, by number. None on a map that somebody has made: there only a level brings some.
static inline int cityWork() { return cityDef().quests ? (int)QUEST_N : cityDef().jobs ? DEF_N : 0; }
// What scripts and offers are written with. All of it is about the player whose turn it is (gSeat); nothing here remembers anything about a job.
struct JobTools {
  enum { TAXI = 20, VIGIL, STREET, CROSS, TRICKS, QUEST, MADE };  // what can be running besides the twelve jobs
  struct Slot {
    int i = -1;
    uint32_t gen = 0;
  };
  static constexpr int RACE_M = 100, PIT = RACE_M + 4, GRID = 4;  // so many can start in a race
  static bool isMade(int m) { return m >= Level::OWN; }  // a job that a level has added, by its number there
  static bool isRace(int m) { return !isMade(m) && (m >= RACE_M || (melbourne() ? m == Q_RACE : cityDef().jobs && (m == 4 || m == 9))); }
  static bool several() { return playing() > 1; }
  static int placesIn(int m) { return std::min(playing(), isRace(m) ? (int)GRID : SEATS); }  // how many can join
  static inline Rng r{2002};  // one for the whole city: what each job draws depends on what the others have drawn

  static void say(int who, const char *s) { gSeat->dash.talk(CAST_NAME[who], s); }
  static void task(const std::string &s) { gSeat->dash.task = s; }
  static void goal(vec3 p, const std::string &s, float R = 3, bool light = true) {
    gSeat->dash.task = s;
    gSeat->dash.goalOn = true;
    gSeat->dash.goal = p;
    gSeat->dash.blip(p, 0xffd040, BI_GOAL, true);
    if (light) beacons.add(onLand(p), R, 0xffc030);
  }
  static void hint_(const std::string &s, float d = 5) { gSeat->dash.hint(s, d); }
  static void noGoal(const std::string &s) {
    gSeat->dash.task = s;
    gSeat->dash.goalOn = false;
  }
  static bool at(vec3 p, float R) { return near2(p, gSeat->hero.p, R, 5); }
  static bool driving(int kind) { return gSeat->hero.riding() && gSeat->hero.veh >= 0 && cars.v[gSeat->hero.veh].kind == kind; }
  static Vehicle *mine() { return gSeat->hero.riding() && gSeat->hero.veh >= 0 ? &cars.v[gSeat->hero.veh] : nullptr; }
  // A car that has to last: it keeps its wheels, and only share f of any damage counts. `last` remembers its health.
  static void tough(Vehicle *c, float f, float &last) {
    if (!c || c->wrecked) return;
    if (last <= 0 || c->health > last) last = c->health;
    c->health = last = last - (last - c->health) * f;
    c->broken &= ~(15u << VP_WHEEL_FL);
    c->loose &= ~(15u << VP_WHEEL_FL);
    for (float &q : c->toe) q = clampf(q, -.05f, .05f);
  }
  // Beside car i, and it can be got into.
  static bool reach(int i) {
    if (i < 0 || gSeat->hero.mode != PM_FOOT) return false;
    const Vehicle &c = cars.v[i];
    vec3 l = c.local(gSeat->hero.p + vec3{0, .5f, 0}), h = c.s().half;
    return c.on && !c.wrecked && (c.up().y > .35f || c.s().cls != VC_CAR) && len(c.v) < 7 && fabsf(l.x) < h.x + 2 && fabsf(l.z) < h.z + 2 && fabsf(l.y) < 2;
  }
  // After a scene and at the start of a second try he looks down the road he has to take.
  static void look(vec3 to) {
    vec3 w = flat(to - gSeat->hero.p);
    if (len(w) > 60) {
      auto r = gMap.route(gSeat->hero.p, to);
      float go_ = 24;
      for (size_t i = 1; i < r.size(); i++)
        if ((go_ -= len(r[i] - r[i - 1])) < 0) {
          w = flat(r[i] - gSeat->hero.p);
          break;
        }
    }
    if (len(w) < 1) return;
    const float y = atan2f(w.z, w.x);
    gSeat->viewer.turn(y);
    if (gSeat->hero.mode == PM_FOOT) gSeat->player->face(y);
  }
  static vec3 game_head() {
    return gSeat->hero.riding() && gSeat->hero.mode == PM_CAR ? cars.v[gSeat->hero.veh].at(cars.v[gSeat->hero.veh].s().seat + vec3{0, .72f, 0})
           : gSeat->hero.mode == PM_BOARD              ? gSeat->sk8->sk.j[J_HEAD]
                                                : gSeat->player->sk.j[J_HEAD];
  }
  // Whether somebody else is looking there: nothing may appear in front of him only because another player's job needs it.
  static bool othersSee(vec3 p) {
    for (const Seat &s : seats())
      if (&s != gSeat && !unseenBy(s.hero, p, 30)) return true;
    return false;
  }
  static void gridClear(const vec3 *p);
  static vec3 kerb(vec3 c, float r0, float r1);
  static vec3 kerbSide(vec3 p, float *yaw = nullptr);
  // Runs f in the turn of the player in seat `from`, and tells the others in `whom` what it told him.
  template <class F>
  static void tellAll(int from, uint32_t whom, F &&f);
};
