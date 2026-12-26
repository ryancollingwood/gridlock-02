// ---- races for several players ----
// Free for all: every racer has his own car, his own next gate and his own place, and is paid for that place as he crosses the line. There are GRID places to
// start from; computer drivers take those that nobody has asked for. Alone, races run as they always have: see raceStep.
static const float SHARE[] = {1, .5f, .25f, .1f};  // of the purse, for the first four
// One lap of the motocross course. Alone it is ridden against the clock: see Job::cross.
static const int PIT = Missions::PIT;
static_assert(PIT == Missions::RACE_M + RACE_N, "it comes after the street races");
static const RaceDef &raceDef(int m) {
  static const RaceDef pit = [] {
    std::vector<vec3> g = NJ_TRACK;
    g.push_back(g[0]);
    const vec3 f = g[1] - g[0];
    return RaceDef{"THE PIT", VK_SPORTBIKE, 12, 1, 1200, atan2f(f.z, f.x), g};
  }();
  return m == PIT ? pit : RACES[m - Missions::RACE_M];
}
struct Grid {
  std::vector<vec3> gate;
  bool lanes = true;
  int laps = 1, kind = VK_MUSCLE;
  float top = 22, more = 1;  // the slowest computer driver, and how much faster each next one is
  long purse = 0;
  bool again = false;  // the host has won it before
  vec3 p[Missions::GRID];
  float yaw = 0;
  const char *task = "";
};
const char *Missions::nameOf(int m) const {
  if (isMade(m)) return madeJob(m) ? madeJob(m)->name : "";
  return m >= RACE_M ? raceDef(m).name : melbourne() ? QUESTS[m].name : DEF[m].name;
}
Grid Missions::gridFor(int m) const {
  Grid g;
  auto rows = [&](vec3 at_, float yaw, float back, float a, float b) {  // two and two
    const vec3 f = yawDir(yaw), s{-f.z, 0, f.x};
    g.yaw = yaw;
    for (int i = 0; i < GRID; i++) g.p[i] = at_ + s * (i & 1 ? a : b) - f * (back * (float)(i / 2));
  };
  if (m >= RACE_M) {
    const RaceDef &d = raceDef(m);
    g.gate = d.gate;
    g.laps = d.laps;
    g.kind = d.kind;
    g.top = d.top + .5f, g.more = .5f;
    g.purse = d.purse;
    g.again = m == PIT ? best > 0 : raced >> (m - RACE_M) & 1;
    g.lanes = m != PIT;
    g.task = d.name;
    rows(d.gate[0], d.yaw, VEH[d.kind].half.x * 2 + 1.2f, m == PIT ? 1.3f : 3, m == PIT ? -1.3f : 0);
  } else if (melbourne()) {
    const QuestPlan plan_ = questPlan(m, quests[m]);
    g.gate = plan_.at;
    g.lanes = false;
    g.top = 16.3f + .5f * std::min(quests[m], 6), g.more = .8f;
    g.purse = QUESTS[m].pay;
    g.again = quests[m] > 0;
    g.task = QUESTS[m].name;
    float s;
    const int l = gMap.nearest(plan_.at[0], &s);
    vec3 f{1, 0, 0};
    for (int i = 0; i < GRID; i++) g.p[i] = gMap.at(l, clampf(6 + (GRID - 1 - i) * 8.5f, 0, gMap.lane[l].len), &f);  // one behind the other
    g.yaw = atan2f(f.z, f.x);
  } else {
    const bool bikes = m == 4;
    g.gate = jobWay(bikes ? JP_BIKES : JP_CARS);
    g.kind = bikes ? VK_SPORTBIKE : VK_SPORT;
    g.top = bikes ? 24 : 22;
    g.purse = DEF[m].pay;
    g.again = done >> m & 1;
    g.task = bikes ? "Race to the lookout in New Jersey" : "Race across town to the river";
    if (bikes) {
      g.yaw = PI / 2;
      for (int i = 0; i < GRID; i++) g.p[i] = g.gate[0] + vec3{4.6f - i * 3.f, 0, 0};
    } else
      rows(g.gate[0], PI, 7, 3, -1.2f);
  }
  return g;
}
vec3 Missions::raceAt(int m) const { return gridFor(m).p[0]; }
// Street races, for whoever comes to where they start. A car is waiting for each racer, so nobody has to bring one.
void Missions::raceOffers() {
  if (!cityDef().jobs) return;
  for (int m = racesOpen() ? (int)RACE_M : PIT; m <= PIT; m++) {
    if (running(m)) continue;
    const vec3 p = raceDef(m).gate[0];
    Seat *const he = idler(p);
    if (!he) return;
    for (Seat &s : seats())
      if (idlers() >> s.no() & 1) s.dash.blip(p, 0xff6a3a, BI_JOB, false, raceDef(m).name);
    const Turn turn(*he);
    if (len2(flat(p - gSeat->hero.p)) > 110 * 110) continue;
    const vec3 q = onLand(p);
    beacons.add(q, 1, 0xff6a3a, false);
    if (my().restT <= 0 && invitation.m < 0 && near2(q, gSeat->hero.p, 6, 3)) ask(m, raceDef(m).name);
  }
}
// Nobody else on the grid: neither the traffic nor a patrol car that was just passing.
void JobTools::gridClear(const vec3 *p) {
  auto patrol = [](const Vehicle &c) {  // the police mark their cars as taken, as jobs do
    for (auto &u : police.u)
      if (u.on && u.car == c.id && u.gen == c.gen) return true;
    return c.kind == VK_POLICE;
  };
  for (int i = 0; i < GRID; i++) {
    traffic.sweep(p[i], 14);
    for (const Vehicle &c : cars.v)
      if (c.on && (!c.mission || patrol(c)) && !Player::anyone(c.id) && len(c.p - p[i]) < (c.driver == DR_NONE ? 4.5f : 11.f)) cars.remove(c.id);
  }
}
void Job::raceBegin(int m, uint32_t who) {
  const Grid g = missions.gridFor(m);
  crew = who;
  shared = who & (who - 1);
  boss = __builtin_ctz(who);
  const Turn turn(gSeats[boss]);
  sideBegin(m == PIT ? (int)CROSS : m >= RACE_M ? (int)STREET : melbourne() ? (int)QUEST : m, m >= RACE_M ? m - RACE_M : 0);
  if (melbourne())
    quest = m;
  else if (m < DEF_N)
    early = !missions.open(m), repeat = missions.done >> m & 1;
  each([] { missions.my().failed = -1, missions.my().failT = 0; });
  traffic.thin |= who;
  if (!tileReady(g.p[0])) W.stream(g.p[0], {0, 0, 0}, true);
  raceStart(g.gate, g.laps, 12, g.lanes);
  race.contest = m;
  std::fill(came, came + SEATS, 0);
  std::fill(prize, prize + SEATS, 0);
  const vec3 f = yawDir(g.yaw);
  float behind = 9;
  for (Seat &s : seats()) {  // whoever only happens to be standing there is moved out of the way, with his car
    if (in(s)) continue;
    bool near_ = false;
    for (const vec3 &p : g.p) near_ |= len2(flat(p - s.hero.p)) < 36;
    if (!near_) continue;
    const Turn his(s);
    const vec3 p = onLand(g.p[GRID - 1] - f * behind);
    behind += 9;
    if (Vehicle *c = mine()) {
      for (auto &o : cars.v)
        if (o.on && !o.mission && !Player::anyone(o.id) && len2(o.p - p) < 49) cars.remove(o.id);
      c->p = p + vec3{0, .3f, 0};
      c->v = c->w = {0, 0, 0};
    } else
      s.player->toFoot(Player::freeNear(p, p.y + .5f), s.hero.yaw);
  }
  std::vector<int> order;
  for (const Seat &s : seats())
    if (in(s)) order.push_back(s.no());
  for (size_t i = order.size(); i > 1; i--) std::swap(order[i - 1], order[r.i((int)i)]);  // who stands in front is drawn by lot
  static const unsigned COL[GRID] = {0x1a4fd8, 0xf5c518, 0x1a9a4a, 0xd8201a};
  for (size_t i = 0; i < order.size(); i++) {  // all of them first, or the car of the one would be in the other's way
    const Turn his(gSeats[order[i]]);
    if (Vehicle *c = mine()) c->driver = DR_NONE, c->in = VehCtl();
    gSeat->player->toFoot(onLand(g.p[i]), g.yaw);
    gSeat->hero.healAll();
  }
  gridClear(g.p);
  for (size_t i = 0; i < order.size(); i++) {
    Seat &s = gSeats[order[i]];
    const Turn his(s);
    Race::Racer q;
    q.seat = s.no();
    q.slot = (int)i;
    race.racer.push_back(q);
    if (Vehicle *c = need((int)i, g.kind, g.p[i], g.yaw, rgb(COL[i]))) s.player->enter(c->id);
    s.viewer.turnAll(g.yaw);
    s.viewer.look = f;
    s.dash.tipT = 0;
    s.dash.say(missions.nameOf(m), fmt("Everybody for himself. First prize $%s", commas(racePrize(1)).c_str()), 0xffc020, 2.4f);
  }
  for (int i = (int)order.size(); i < GRID; i++)
    if (need(i, g.kind, g.p[i], g.yaw, rgb(COL[i]))) raceFoe(i, g.top + g.more * (float)(i - 1));
}
// What place n is worth. Whoever races against the computer only, and has won before, gets less, as he does when he plays alone.
long Job::racePrize(int n) const {
  if (n < 1 || n > GRID) return 0;
  const int m = race.contest;
  long p = m >= RACE_M ? raceDef(m).purse : melbourne() ? QUESTS[m].pay : DEF[m].pay;
  if (early || repeat) return (long)((float)(p / 4) * SHARE[n - 1]);  // a race of the story, not in its turn: see Missions::offered
  const bool again = m == PIT ? missions.best > 0 : m >= RACE_M ? missions.raced >> (m - RACE_M) & 1 : melbourne() ? missions.quests[m] > 0 : false;
  if (again && !(crew & (crew - 1)) && race.racer.size() < 2) p /= m >= RACE_M ? 3 : melbourne() ? 2 : 4;
  return (long)((float)p * SHARE[n - 1]);
}
Race::Racer *Job::racer() {
  for (auto &q : race.racer)
    if (q.seat == gSeat->no() && !q.in && !q.out) return &q;
  return nullptr;
}
// The car the job needs, for F: in a race everybody has his own.
int Job::wantedCar() {
  if (race.racer.empty()) return pull;
  const Race::Racer *q = racer();
  return q && veh(q->slot) ? car[q->slot].i : -1;
}
// Too long without wheels: back to his last gate with another set of the same.
void Job::raceAgain(Race::Racer &me) {
  me.off = 0;
  me.trail.clear();
  const vec3 a = race.g(me.at - 1), d = norm(flat(race.g(me.at) - a)), side{-d.z, 0, d.x};
  const float yaw = atan2f(d.z, d.x);
  const int m = race.contest, kind = m >= RACE_M ? raceDef(m).kind : melbourne() ? (int)VK_MUSCLE : m == 4 ? (int)VK_SPORTBIKE : (int)VK_SPORT;
  if (!tileReady(a)) W.stream(a, {0, 0, 0}, true);
  if (veh(me.slot) && !Player::anyone(car[me.slot].i)) cars.remove(car[me.slot].i);
  car[me.slot] = Slot();
  vec3 p = a;
  for (int k = 0; k < 9; k++) {  // beside or behind whoever is there already
    p = a - d * (8.f * (float)(k / 3)) + side * (k % 3 == 1 ? 3.4f : k % 3 == 2 ? -3.4f : 0.f);
    if (cars.nearest(p, 4, [](const Vehicle &c) { return c.mission || Player::anyone(c.id); }) < 0) break;
  }
  p = onLand(p);
  gSeat->player->toFoot(p, yaw);
  for (auto &c : cars.v)
    if (c.on && !c.mission && !Player::anyone(c.id) && len2(c.p - p) < 100) cars.remove(c.id);
  static const unsigned COL[GRID] = {0x1a4fd8, 0xf5c518, 0x1a9a4a, 0xd8201a};
  if (Vehicle *c = need(me.slot, kind, p, yaw, rgb(COL[me.slot]))) gSeat->player->enter(c->id);
  gSeat->viewer.turnAll(yaw);
  gSeat->viewer.look = yawDir(yaw);
  gSeat->dash.say("LAST GATE", "Somebody fished it out", 0xffc020, 1.6f);
}
// A computer driver on the dirt: along the middle of the course, slower where it bends. There are no streets that a Driver could find his way by.
void Job::dirt(Vehicle &c, Race::Foe &o, float top, float dt) {
  const auto &way = njCourse().p;
  const int n = (int)way.size();
  int k = 0;
  float d = 1e9f;
  for (int i = 0; i < n; i++)
    if (const float e = len(flat(vec3{way[i].x, 0, way[i].z} - c.p)); e < d) d = e, k = i;
  auto ahead = [&](float far_) {  // so many metres further on
    int i = k;
    for (float w = 0; w < far_; i = (i + 1) % n) w += std::max(.05f, len(flat(vec3{way[(i + 1) % n].x - way[i].x, 0, way[(i + 1) % n].z - way[i].z})));
    return vec3{way[i].x, 0, way[i].z};
  };
  const float v = c.speed();
  auto turn = [&](vec3 to) {
    const vec3 f = flat(c.fwd()), e = flat(to - c.p);
    return atan2f(f.x * e.z - f.z * e.x, dot(f, e));
  };
  const float bend = fabsf(turn(ahead(9 + v * .9f))), want = top * lerp(1.f, .42f, sat(bend / 1.1f));
  c.mode = VM_SIM;
  c.engine = true;
  c.in = VehCtl();
  c.in.steer = clampf(turn(ahead(4 + v * .35f)) * 1.8f, -1, 1);
  c.in.thr = sat((want - v) * .6f);
  c.in.brk = sat((v - want - 1.5f) * .3f);
  o.idle = fabsf(v) < 1 ? o.idle + dt : 0;
  if (o.idle < 4 && c.up().y > .2f) return;
  o.idle = 0;  // he has fallen: up again, where he was on the course
  const vec3 a = onLand({way[k].x, c.p.y + 2, way[k].z}), f = norm(flat(ahead(4) - a));
  c.p = a + vec3{0, .3f, 0};
  c.q = qaxis({0, 1, 0}, -atan2f(f.z, f.x));
  c.v = f * 3;
  c.w = {0, 0, 0};
}
void Job::raceTogether(float dt) {
  Race &q = race;
  t += dt;
  total += dt;
  pull = -1;
  traffic.thin |= crew;
  auto wheels = [&]() -> Vehicle * {  // what he sits in, if it may race here
    Vehicle *m = mine();
    return m && !m->wrecked && (q.contest != PIT || m->s().cls != VC_CAR) ? m : nullptr;
  };
  auto hero_ = [](const Race::Racer &a) -> const Hero & { return gSeats[a.seat].hero; };
  for (Seat &s : seats())
    if (in(s)) {
      s.dash.clearJob();
      police.hunt[s.no()].cap = 0;
    }
  for (auto &a : q.racer) a.out |= !a.in && !(crew >> a.seat & 1);
  if (q.count > 0) {
    const float c = q.count;
    if (c > 2.6f) {
      vec3 p[GRID];
      for (int i = 0; i < GRID; i++) p[i] = veh(i) ? veh(i)->p : vec3{0, -1e4f, 0};
      gridClear(p);
    }
    q.count -= dt;
    for (auto &a : q.racer) {
      if (a.out) continue;
      const Turn his(gSeats[a.seat]);
      if (Vehicle *m = mine()) {
        m->v = vec3{0, std::min(0.f, m->v.y), 0};
        m->in = VehCtl();
        m->in.hand = true;
      }
      for (int i = 3; i >= 1; i--)
        if (c > i && q.count <= i) gSeat->dash.say(std::to_string(i), "", 0xffc020, .8f);
      if (q.count <= 0) gSeat->dash.say("GO!", "", 0x7af08a, .9f);
      gSeat->dash.task = missions.nameOf(q.contest);
    }
    for (int i = 3; i >= 1; i--)
      if (c > i && q.count <= i) snd.play(SX_BELL, .5f, 0, .8f);
    if (q.count <= 0) snd.play(SX_BELL, .8f, 0, 1.4f);
    for (auto &o : q.foe)
      if (Vehicle *v = veh(o.slot)) {
        v->mode = VM_SIM;
        v->driver = DR_RACER;
        v->engine = true;
        v->in = VehCtl();
        v->in.hand = true;
      }
    return;
  }
  q.t += dt;
  q.liftT -= dt;
  const int all = (int)(q.racer.size() + q.foe.size());
  // over the line, in the order in which they come
  for (auto &a : q.racer) {
    if (a.in || a.out) continue;
    const Turn his(gSeats[a.seat]);
    if (!wheels() || !near2(q.g(a.at), gSeat->hero.p, q.R, 6)) continue;
    a.off = 0;
    if (++a.at <= q.last()) {
      if (gSeat->front()) snd.play(SX_CHECKPOINT, .6f);
      continue;
    }
    a.in = true;
    a.place = ++q.home;
    a.t = q.t;
    came[a.seat] = a.place;
    q.left = std::min(q.left, 30.f);
    const long p = racePrize(a.place);
    if (p) places.pay(p);
    prize[a.seat] = p;
    static const char *TH[] = {"FIRST PLACE", "SECOND PLACE", "THIRD PLACE", "FOURTH PLACE"};
    gSeat->dash.say(TH[a.place - 1], fmt("$%s  in %d:%02d", commas(p).c_str(), (int)q.t / 60, (int)q.t % 60), 0xffc020, 4);
    if (gSeat->front()) snd.play(a.place == 1 ? SX_CHEER : SX_PASSED, .7f);
    if (cur == CROSS && gSeat->front() && (missions.best <= 0 || q.t < missions.best)) missions.best = q.t;  // his record, as when he rides alone
    if (a.place > 1 || cur == CROSS) continue;
    if (cur == STREET)  // the story is the host's: a race is won when anybody in his city has won it
      missions.raced |= 1u << cnt;
    else if (cur == QUEST)
      missions.quests[quest] = std::min(missions.quests[quest] + 1, 9999);
    else if (!early)
      missions.done |= 1u << cur;
  }
  const Race::Racer *lead = nullptr, *hind = nullptr;
  auto far_ = [&](const Race::Racer &a) { return q.along(a.at, hero_(a).p); };
  for (auto &a : q.racer) {
    if (a.in || a.out) continue;
    if (!lead || far_(a) > far_(*lead)) lead = &a;
    if (!hind || far_(a) < far_(*hind)) hind = &a;
  }
  q.left -= dt;
  if (!lead || q.left <= 0) {
    raceOver();
    return;
  }
  // The computer's drivers wait for the first of the players when he falls behind, and hurry after him when he leads.
  const vec3 G = q.g(lead->at), at_ = hero_(*lead).p;
  for (auto &o : q.foe) {
    Vehicle *c = veh(o.slot);
    if (!c || c->wrecked || o.in) continue;
    if (c->driver < 0) c->driver = DR_RACER;
    vec3 g = q.g(o.at), nx = q.g(std::min(o.at + 1, q.last()));
    if (q.along(o.at, c->p) < far_(*hind) && q.liftT <= 0 && hind->trail.size() > 18 && fromSeats(c->p) > 260) {  // stuck far behind them all
      const Race::Mark &w = hind->trail[hind->trail.size() - 18];
      if (unseen(w.p, 60) && cars.nearest(w.p, 7) < 0) {
        c->p = w.p + vec3{0, .1f, 0};
        c->q = qaxis({0, 1, 0}, -atan2f(w.d.z, w.d.x));
        c->v = w.d * 18;
        c->w = {0, 0, 0};
        o.at = w.at;
        o.d = Driver();
        g = q.g(o.at);
        nx = q.g(std::min(o.at + 1, q.last()));
        q.liftT = 9;
      }
    }
    const float ahead = (o.at - lead->at) * 250.f + len(flat(G - at_)) - len(flat(g - c->p)), top = o.top * clampf(1 - ahead / 400, .5f, 1.1f);
    if (q.contest == PIT)
      dirt(*c, o, top, dt);
    else
      o.d.drive(*c, g, norm(flat(nx - g)) * 6, top, true, dt);
    if (near2(g, c->p, std::max(9.f, q.R), 7) && ++o.at > q.last()) {
      o.in = true;
      o.place = ++q.home;
      q.left = std::min(q.left, 90.f);
    }
  }
  for (auto &a : q.racer) {
    Seat &s = gSeats[a.seat];
    if (!in(s) || a.out) continue;
    const Turn his(s);
    Dash &d = s.dash;
    if (q.left < 100) d.timer = q.left;
    if (a.in) {
      noGoal(fmt("%d of %d. Waiting for the others", a.place, all));
      continue;
    }
    beacons.who = 1u << a.seat;  // everybody sees his own gates only
    goal(q.g(a.at), missions.nameOf(q.contest), q.R * .55f);
    if (a.at < q.last()) beacons.add(onLand(q.g(a.at + 1)), q.R * .35f, 0x8a7a40, false);
    const float me = far_(a);
    a.place = 1 + q.home;
    for (auto &o : q.racer)
      if (&o != &a && !o.in && !o.out) {
        a.place += far_(o) > me;
        d.blip(hero_(o).p, 0x4aa8ff, BI_ENEMY, true);
      }
    for (auto &o : q.foe)
      if (const Vehicle *c = veh(o.slot); c && !c->wrecked && !o.in) {
        a.place += q.along(o.at, c->p) > me;
        d.blip(c->p, 0xff6a3a, BI_ENEMY, true);
      }
    d.countName = "PLACE";
    d.count = a.place;
    d.countMax = all;
    if (Vehicle *m = wheels()) {
      a.off = 0;
      if (a.veh != m->id) a.veh = m->id, a.hp = 0;
      tough(m, .35f, a.hp);
      if (a.trail.empty() || len(flat(m->p - a.trail.back().p)) > 8) {
        a.trail.push_back({m->p, norm(flat(a.trail.empty() ? m->fwd() : m->p - a.trail.back().p)), a.at});
        if (a.trail.size() > 24) a.trail.erase(a.trail.begin());
      }
      a.roof = m->s().cls == VC_CAR && m->up().y < .35f && len(m->v) < 1.5f ? a.roof + dt : 0;
      if (a.roof > 3) {  // on its roof: turned over again
        const float w = m->yaw();
        a.roof = 0;
        m->p.y = W.ground(m->p.x, m->p.z, m->p.y + 1).y + .2f;
        m->q = qaxis({0, 1, 0}, -w);
        m->v = m->w = {0, 0, 0};
      }
    } else {
      a.off += dt;
      if (const Vehicle *c = veh(a.slot); c && !c->wrecked) {
        d.goal = c->p;
        d.blip(c->p, 0x4aa8ff, BI_CAR, true);
        d.task = "Get back in the race!";
        d.hint(fmt("F: back on your wheels, or wait %d seconds for new ones", std::max(1, (int)ceilf(12 - a.off))), .2f);
        if (a.off > 12) raceAgain(a);
      } else if (a.off > 3)
        raceAgain(a);
    }
  }
  beacons.who = ~0u;
}
// The last one is in, or time is up: everybody reads how it went.
void Job::raceOver() {
  Race &q = race;
  std::string all;
  for (int n = 1; n <= q.home; n++) {
    std::string who = "a professional";
    for (auto &a : q.racer)
      if (a.in && a.place == n) {
        const std::string &name = gSeats[a.seat].name;
        who = (a.gone ? "somebody who has left" : name.empty() ? fmt("player %d", a.seat + 1) : name) + " ($" + commas(prize[a.seat]) + ")";
      }
    all += fmt("%s%d. ", n > 1 ? ",  " : "", n) + who;
  }
  for (auto &a : q.racer) {
    Seat &s = gSeats[a.seat];
    if (a.gone) continue;
    if (!a.in && !a.out) s.dash.say("TIME IS UP", "No prize for whoever is still on the way", 0xff5a4a, 4);
    if (!all.empty()) s.dash.talk("RESULTS", all, 5);
  }
  for (Seat &s : seats())
    if (in(s)) s.dash.clearJob();
  traffic.thin &= ~crew;
  const Turn turn(gSeats[boss]);
  clean();
  race = Race();
  cur = -1;
  story = false;
  rest(6);
}
