// ---- work for anybody, any time: cab fares, police work, races, laps, tricks and the export list ----
struct RaceDef {
  const char *name;
  int kind;
  float top;
  int laps;
  long purse;
  float yaw;
  std::vector<vec3> gate;
};  // kind: the vehicle everybody rides
static const RaceDef RACES[] = {
    {"HIGHWAY ROBBERY", VK_MUSCLE, 24, 1, 1500, -PI / 2, {{-434, 1, 720}, {-434, 1, 420}, {-434, 1, 120}, {-434, 1, -110}, {-434, 1, -340}}},
    {"THE THEATER LOOP",
     VK_SPORT,
     22,
     1,
     2500,
     -PI / 2,
     {{264, 1, 116}, {264, 1, -340}, {264, 1, -640}, {352, 1, -756}, {440, 1, -640}, {440, 1, -340}, {440, 1, 38}, {352, 1, 152}}},
    {"PALISADES PLUNGE",
     VK_SPORTBIKE,
     22.5f,
     1,
     2500,
     PI / 2,
     {{-1423, 41, -560}, {-1423, 41, -200}, {-1423, 41, 90}, {-1423, 41, 180}, {-1300, 3, -60}, {-1300, 3, -500}, {-1300, 3, -960}}},
    {"MESSENGERS' BALL",
     VK_BMX,
     9.6f,
     1,
     900,
     PI / 2,
     {{792, 1, -490}, {792, 1, -266}, {792, 1, 38}, {704, 1, 152}, {616, 1, 114}, {616, 1, -190}, {704, 1, -228}, {792, 1, -190}, {792, 1, 38}}},
};
static const int RACE_N = sizeof RACES / sizeof *RACES;
struct TrickDef {
  const char *name;
  vec3 p;
  float r, time;
  long score, pay;
};
static const TrickDef SPOTS_NY[] = {{"THE BLOCK", {-24, 1, 6.6f}, 75, 60, 8000, 400},     {"BRYANT PARK", {600, 1, 392}, 90, 60, 9000, 500},
                                 {"THE BOWL", {527, 1.6f, -1001}, 45, 60, 12000, 700}, {"FIREHOUSE", {-1574, 41, -362}, 40, 60, 15000, 900},
                                 {"RINK SIDE", {776, 1, -196}, 60, 60, 8000, 600},     {"PIER PRESSURE", {-470, 1, 640}, 70, 60, 6000, 500},
                                 {"HOME PLATE", {-1500, 41, 300}, 60, 60, 15000, 800}, {"UPTOWN MARBLE", {1350, 1, -482}, 60, 60, 12000, 800}};
static const TrickDef SPOTS_MEL[] = {{"FED SQUARE", {30, 9.8f, 320}, 60, 60, 8000, 500},
                                     {"CITY SQUARE", {20, 8, 70}, 55, 60, 7000, 400},
                                     {"SOUTHBANK PROMENADE", {-112, .8f, 460}, 60, 60, 8000, 600},
                                     {"BIRRARUNG MARR", {107.5f, 2.8f, 417.5f}, 60, 60, 8000, 600}};
static const Both<TrickDef> SPOTS(SPOTS_NY, SPOTS_MEL);
static const int SPOT_N = sizeof SPOTS_NY / sizeof *SPOTS_NY;  // the most that a city has
static const struct {
  int kind;
  const char *what;
} LIST[] = {{VK_SPORT, "a sporty one (Vesper GT)"},
            {VK_LIMO, "a long one (limousine)"},
            {VK_MUSCLE, "a loud one (Bandit 427)"},
            {VK_POLICE, "something with a siren"},
            {VK_CHOPPER, "two wheels, big heart (Night Shift)"},
            {VK_VAN, "a van. any van"},
            {VK_BUS, "a bus (long story)"},
            {VK_TRUCK, "a truck. with a hat"}};
static const int LIST_N = 8;
static const vec3 LAP_AT{-1771, 27, 694};

// A free place to stand on a pavement between r0 and r1 metres away.
vec3 JobTools::kerb(vec3 c, float r0, float r1) {
  static std::vector<int> ln;
  gMap.around(c, r1, ln);
  for (int tr = 0; tr < 60 && !ln.empty(); tr++) {
    const Lane &l = gMap.lane[ln[r.i((int)ln.size())]];
    if (l.link || l.len < 40) continue;
    vec3 d, p = gMap.at((int)(&l - &gMap.lane[0]), r.r(14, l.len - 14), &d);
    float D = len(flat(p - c));
    if (D < r0 || D > r1 || p.y > c.y + 25 || !Driver::loaded(p)) continue;
    vec3 sd = vec3{-d.z, 0, d.x} * Streets::hand();
    for (float o = 1.5f; o < 10; o += .5f) {
      vec3 q = p + sd * o;
      float g = W.ground(q.x, q.z, p.y + .5f).y;
      if (g > p.y + .08f && g < p.y + .4f) {
        q += sd * .7f;
        q.y = g;
        if (Player::roomAt(q)) return q;
        break;
      }
    }
  }
  return {0, -1e6f, 0};
}

void Job::taxi(float dt) {
  static const char *chat[] = {"Take the scenic route. No, the OTHER scenic route.",
                               "Is it always this fast, or am I having a stroke?",
                               "I'm late for my own surprise party.",
                               "You're not Murray. Murray sings.",
                               "My ex lives there. Wait in front. Honk a lot.",
                               "I once met a man who found a parking space on 43rd. He was radiant.",
                               "Do you take buttons?",
                               "Don't talk to me. OK, talk to me.",
                               "I have a parrot in this bag. Don't brake.",
                               "If you hit the pothole on Sixth, I can see my old apartment.",
                               "Follow that... never mind. It turned.",
                               "I'm a critic. Of taxis."};
  Vehicle *c = mine();
  if (!c || c->kind != VK_CAB || c->wrecked) {
    if ((num[7] += dt) > 6) {
      quit("END OF SHIFT");
      return;
    }
    noGoal("Get back in a cab, or the shift is over");
    return;
  }
  num[7] = 0;
  nurse(.6f);
  if (gSeat->keys.act && t > .5f) {
    gSeat->keys.act = false;
    quit("END OF SHIFT");
    return;
  }
  gSeat->dash.countName = "FARES";
  gSeat->dash.count = streak;
  gSeat->dash.countMax = 0;
  CastMember &a = act[0];
  c->lights = st == 0 ? c->lights | VL_TAXI : c->lights & ~VL_TAXI;
  if (st == 0) {  // of eight people at the kerb the one he gets to with the shortest drive: streets are one way
    if (total < dt * 1.5f) gSeat->dash.say("ON DUTY", "Nobody in this town ever tickets a cab", 0xffc020, 3);
    if (fresh || (!a.on && fmodf(t, 1) < dt)) {
      vec3 p{0, -1e6f, 0};
      float way = 1e9f;
      for (int k = 0; k < 8; k++) {
        const vec3 q = kerb(gSeat->hero.p, 45, 125);
        if (q.y < -1e5f || othersSee(q) || missions.waits(q)) continue;
        float l = 0;
        const auto w = gMap.route(gSeat->hero.p, q, c->fwd());
        for (size_t i = 1; i < w.size(); i++) l += len(w[i] - w[i - 1]);
        if (l < way) {
          way = l;
          p = q;
        }
      }
      if (p.y > -1e5f) {
        a.put(C_FARE, p, 0, r.next());
        a.face = atan2f(gSeat->hero.p.z - p.z, gSeat->hero.p.x - p.x);
      }
    }
    if (!a.on) {
      noGoal("Looking for a fare... keep driving");
      return;
    }
    float d = len(flat(a.p - gSeat->hero.p));
    if (d > 260 && !othersSee(a.p)) {
      a.on = false;
      return;
    }
    goal(a.home, "Pick up the fare. E: end the shift", 2);
    if (d < 9 && len(gSeat->hero.v) < 1.2f) {
      a.walk(c->at({-.4f, 0, c->local(a.p).z > 0 ? 1.5f : -1.5f}), 2.4f);
      if (d < 2.6f) {
        a.on = false;
        snd.play(SX_DOOR);
        next();
      }
    }
  } else {
    if (fresh) {
      const Lane *l = nullptr;
      for (int k = 0; k < 200; k++) {
        const Lane &q = gMap.lane[r.i((int)gMap.lane.size())];
        vec3 p = q.p[q.p.size() / 2];
        float d = len(flat(p - gSeat->hero.p));
        bool nj = p.x < -900, here = gSeat->hero.p.x < -900;
        if (q.link || q.len < 40 || d < 260 || d > 800 || nj != here || (p.x > -900 && p.x < -450 && !cellLand())) continue;
        l = &q;
        mark[0] = p;
        break;
      }
      if (!l) mark[0] = gMap.node[r.i((int)gMap.node.size())].p;
      if (!l && gCity == OWN_MAP) {  // a small map has nothing so far away, and he may stand on that very junction: rather one of its farther streets
        float most = 0;
        std::vector<vec3> all;
        for (const Lane &q : gMap.lane)
          if (!q.link && q.len >= 40) all.push_back(q.p[q.p.size() / 2]), most = std::max(most, len(flat(all.back() - gSeat->hero.p)));
        all.erase(std::remove_if(all.begin(), all.end(), [&](vec3 p) { return len(flat(p - gSeat->hero.p)) < most * .6f; }), all.end());
        if (!all.empty()) mark[0] = all[(size_t)r.i((int)all.size())];
      }
      mark[0].y += .5f;
      where = std::string(gMap.nameAt(mark[0])) + ", " + districtName(districtAt(mark[0]));
      const float d = len(flat(mark[0] - gSeat->hero.p));
      float way = 0;
      const auto w = gMap.route(gSeat->hero.p, mark[0], c->fwd());
      for (size_t i = 1; i < w.size(); i++) way += len(w[i] - w[i - 1]);
      num[0] = std::max(d * 1.25f, way) / 7 + 40;
      num[1] = 8 + d * .045f;
      num[2] = c->health;
      gSeat->dash.talk("FARE", where + ". " + chat[r.i(12)]);
    }
    num[0] -= dt;
    gSeat->dash.timer = std::max(0.f, num[0]);
    goal(mark[0], "Drive to " + where, 3);
    if (num[2] - c->health > .06f) {
      num[2] = c->health;
      num[1] *= .85f;
      static const char *ow[] = {"HEY! My spine!", "That was a mailbox! With MAIL in it!", "I'm deducting that!"};
      gSeat->dash.talk("FARE", ow[r.i(3)]);
    }
    if (num[0] <= 0) {
      gSeat->dash.talk("FARE", "I could have WALKED. I'm getting out. Here's nothing.");
      a.put(C_FARE, gSeat->hero.p + c->right() * 2 + vec3{0, .4f, 0}, c->yaw(), 1);
      a.walk(a.p + c->right() * 14, 1.6f, true);
      streak = 0;
      next(2);
      return;
    }
    if (st == 1 && at(mark[0], 7) && len(gSeat->hero.v) < 1.2f) {
      streak++;
      long d = (long)(num[1] * (1 + .15f * std::min(streak, 10)) + num[0] * .6f);
      shift += d;
      places.pay(d, streak > 1 ? fmt("%d fares in a row", streak).c_str() : "Keep the change");
      a.put(C_FARE, gSeat->hero.p + c->right() * 2.1f + vec3{0, .4f, 0}, c->yaw(), r.next());
      a.walk(a.p + c->right() * 16, 1.6f, true);
      snd.play(SX_DOOR);
      next(2);
    }
    if (st == 2 && t > 3) {
      a.on = false;
      next(0);
    }
  }
}

void Job::vigil(float dt) {
  static const char *who[] = {"A man who microwaves fish at the office",
                              "The guy who sold the bridge. Twice",
                              "A dentist in Rotterdam's worst enemy",
                              "A pickpocket with very cold hands",
                              "Somebody who talks during movies",
                              "A squeegee man who used soup",
                              "An usher gone bad",
                              "The Upper East Side Umbrella Thief"};
  Vehicle *c = mine();
  if (!c || c->kind != VK_POLICE || c->wrecked) {
    if ((num[7] += dt) > 12) {
      quit("BADGE RETURNED");
      return;
    }
    noGoal("Get back in a police car, or hand in the badge");
    return;
  }
  num[7] = 0;
  if (gSeat->keys.act && t > .5f) {
    gSeat->keys.act = false;
    quit("BADGE RETURNED");
    return;
  }
  if (st == 0) {
    if (fresh) {
      car[0] = Slot();
      level++;
    }
    if (fmodf(t, .5f) < dt) {
      static std::vector<int> ln;
      gMap.around(gSeat->hero.p, 170, ln);
      for (int k = 0; k < 30 && !ln.empty(); k++) {
        int l = ln[r.i((int)ln.size())];
        if (gMap.lane[l].link || gMap.lane[l].len < 30) continue;
        vec3 d, p = gMap.at(l, gMap.lane[l].len * .5f, &d);
        float D = len(p - gSeat->hero.p);
        if (D < 60 || D > 135 || cars.nearest(p, 6) >= 0 || othersSee(p)) continue;
        static const int kd[] = {VK_SEDAN, VK_COMPACT, VK_MUSCLE, VK_VAN, VK_SUV, VK_SPORT};
        if (Vehicle *q = need(0, kd[r.i(6)], p + vec3{0, .5f, 0}, atan2f(d.z, d.x))) {
          q->driver = DR_GANG;
          q->mode = VM_SIM;
          q->engine = true;
          num[0] = 100;
          drv[0] = Driver();
          gSeat->dash.talk("DISPATCH", std::string(who[r.i(8)]) + ", " + gMap.nameAt(p) + ". Stop the car.");
          next();
          break;
        }
      }
    }
    noGoal("Dispatch is typing with two fingers...");
  } else if (st == 1) {
    Vehicle *q = veh(0);
    num[0] -= dt;
    gSeat->dash.timer = std::max(0.f, num[0]);
    gSeat->dash.countName = "ARRESTS";
    gSeat->dash.count = streak;
    gSeat->dash.countMax = 0;
    if (!q) {
      next(0);
      return;
    }
    if (isPlayer(q->driver)) {  // another player has pulled him out: the car is his now
      q->mission = false;
      car[0] = Slot();
      gSeat->dash.talk("DISPATCH", "Somebody has taken his car. That is a different form. Next one.");
      next(2);
      return;
    }
    nurse(.5f);
    if (float m = rammed(0)) q->health = std::max(.05f, q->health - m * .025f);
    if (len(q->p - c->p) < q->s().half.x + c->s().half.x + 1.2f) q->health = std::max(.05f, q->health - (len(q->v) < 3 ? .12f : .05f) * dt);
    if (q->wrecked || q->health < .5f) {
      streak++;
      long d = 150L * std::min(level, 12) + 100;
      shift += d;
      places.pay(d, fmt("Suspect %d stopped", streak).c_str());
      q->in = VehCtl();
      q->in.brk = 1;
      q->driver = DR_NONE;
      q->mission = false;
      police.forgive();
      next(2);
      return;
    }
    vec3 fw = flat(q->p - gSeat->hero.p);
    if (fmodf(t, 5) < dt || near2(mark[0], q->p, 30)) {
      float bs = -1e9f;
      for (auto &n : gMap.node) {
        float D = len(n.p - q->p);
        if (D < 90 || D > 420) continue;
        float s = dot(norm(flat(n.p - q->p)), norm(fw)) * 200 - D * .2f + r.r(0, 80);
        if (s > bs) {
          bs = s;
          mark[0] = n.p;
        }
      }
    }
    drv[0].drive(*q, mark[0], {0, 0, 0}, (14.f + std::min(level, 8) * .8f) * (len(fw) > 110 ? .55f : 1.f), true, dt);
    goal(q->p, "Ram the suspect's car, or box it in. E: hand in the badge", 1.5f);
    gSeat->dash.meter = sat((q->health - .5f) * 2);
    gSeat->dash.meterName = "SUSPECT";
    if (num[0] <= 0) {
      gSeat->dash.talk("DISPATCH", "Lost him. He just called in to say thanks.");
      streak = 0;
      level = 0;
      q->mission = false;
      next(2);
    }
  } else if (t > 3)
    next(0);
}

// In the dark while the grid lines up the traffic is laid out anew (last), as thin as a race wants it.
void Job::street(float dt) {
  const RaceDef &d = RACES[cnt];
  vec3 f = yawDir(d.yaw), s{-f.z, 0, f.x};
  if (st == 0) {
    if (num[1] > 0 || places.busy()) return;
    num[1] = 1;
    dip([this, &d, f, s] {
      if (cur != STREET) return;
      for (int i = 1; i < 4; i++) {
        static const unsigned c[] = {0xf5c518, 0x1a9a4a, 0xd8201a};
        vec3 p = d.gate[0] + s * ((i & 1) ? 3.f : 0.f) - f * (VEH[d.kind].half.x * 2 + 1.2f) * (float)(i / 2);
        need(i, d.kind, p, d.yaw, rgb(c[i - 1]));
      }
      if (Vehicle *c = mine()) {
        vec3 p = onLand(d.gate[0]);
        c->p = p;
        c->q = qaxis({0, 1, 0}, -d.yaw);
        c->v = c->w = {0, 0, 0};
        gSeat->viewer.turn(d.yaw);
      }
      traffic.restart();
      raceStart(d.gate, d.laps, 12);
      for (int i = 1; i < 4; i++) raceFoe(i, d.top + i * .5f);
      next();
    });
    return;
  }
  if (!mine() && race.count <= 0) {
    if ((num[0] += dt) > 25) {
      fail("You need something to drive to win a race. It's in the rules.");
      return;
    }
    noGoal("Get back in the race!");
    return;
  }
  num[0] = 0;
  nurse(.4f);
  if (raceStep(dt, d.name)) {
    bool first = !(missions.raced >> cnt & 1);
    if (race.place == 1) {
      missions.raced |= 1u << cnt;
      long p = first ? d.purse : d.purse / 3;
      places.pay(p);
      gSeat->dash.say("FIRST PLACE", std::string(d.name) + "  $" + commas(p) + fmt("  in %d:%02d", (int)race.t / 60, (int)race.t % 60), 0xffc020, 4);
      snd.play(SX_CHEER, .8f);
      quit("");
    } else
      fail(race.place == 2 ? "Number 2. Second place is just the first loser with nicer hair."
                           : fmt("Number %d. They gave your trophy to a traffic cone.", race.place));
  }
}

void Job::cross(float dt) {
  if (fresh) {
    raceStart(NJ_TRACK, 1, 11, false);
    race.gate.push_back(NJ_TRACK[0]);
    race.count = 0;
  }
  Vehicle *c = mine();
  if (!c || c->s().cls == VC_CAR) {
    if ((num[0] += dt) > 12) {
      fail("The track is for things with two wheels.");
      return;
    }
    noGoal("Back on the bike!");
    race.t += dt;
    return;
  }
  num[0] = 0;
  int e = raceStep(dt, "One lap of the pit. Follow the gates");
  gSeat->dash.timer = race.t;
  gSeat->dash.countName = "GATE";
  gSeat->dash.count = race.at - 1;
  gSeat->dash.countMax = race.last();
  if (e) {
    bool rec = missions.best == 0 || race.t < missions.best;
    const char *m = race.t < 62 ? "GOLD" : race.t < 75 ? "SILVER" : race.t < 95 ? "BRONZE" : "FINISHED";
    long p = race.t < 62 ? 1200 : race.t < 75 ? 600 : race.t < 95 ? 300 : 50;
    if (!rec) p /= 4;
    if (rec) missions.best = race.t;
    places.pay(p);
    gSeat->dash.say(fmt("%s  %.2f", m, race.t), rec ? "Best lap so far. $" + commas(p) : fmt("Your best is %.2f", missions.best), 0xffc020, 4.5f);
    snd.play(SX_CHEER, .7f);
    quit("");
  }
}

void Job::tricks(float dt) {
  const TrickDef &d = SPOTS[cnt];
  if (fresh) {
    num[0] = d.time;
    num[1] = (float)gSeat->sk8->score;
    gSeat->dash.say(d.name, fmt("%s points in %.0f seconds", commas(d.score).c_str(), d.time), 0xff8ad0, 2.5f);
    gSeat->sk8->recent.clear();
  }
  num[0] -= dt;
  Big got = gSeat->sk8->score - (Big)num[1];
  bool open_ = gSeat->sk8->cb.on;
  gSeat->dash.timer = std::max(0.f, num[0]);
  gSeat->dash.countName = "POINTS";
  gSeat->dash.count = (int)got;
  gSeat->dash.countMax = (int)d.score;
  noGoal("Skate or ride: bank the points before the time is up");
  beacons.add(onLand(d.p), .6f, 0xff8ad0, false);
  if (got >= d.score) {
    bool first = !(places.my().beaten >> cnt & 1);
    places.my().beaten |= 1u << cnt;
    long p = first ? d.pay : d.pay / 4;
    places.pay(p);
    gSeat->dash.say("SPOT CLEARED", fmt("%s  %d/%d  $%s", d.name, __builtin_popcount(places.my().beaten), SPOTS.n(), commas(p).c_str()), 0xff8ad0, 4);
    if (first && __builtin_popcount(places.my().beaten) == SPOTS.n()) places.pay(5000, melbourne() ? "Every spot in town" : "Every spot in two states");
    snd.play(SX_CHEER, .8f);
    quit("");
  } else if (len(flat(gSeat->hero.p - d.p)) > d.r)
    fail("You rolled off the spot.");
  else if (num[0] <= 0 && !open_)
    fail(fmt("%s points short. The pigeons gave you a four.", commas(d.score - got).c_str()));
  else if (num[0] <= -12)
    fail("Time!");
}

// Lorraine takes any car that is on her list, whenever it rolls into the yellow bay.
void Missions::yard() {
  if (!cityDef().jobs || len2(flat(gSeat->hero.p - NJ_YARD)) > 100 * 100) return;
  if (!(done >> 2 & 1)) return;
  if (wanted.empty())
    for (int i = 0; i < LIST_N; i++) wanted.push_back(LIST[i].kind);
  std::string l;
  for (auto &q : LIST)
    if (std::find(wanted.begin(), wanted.end(), q.kind) != wanted.end()) l += (l.empty() ? "" : ", ") + std::string(q.what);
  if (gSeat->hero.veh < 0 && near2(onLand(WANTED.p), gSeat->hero.p, 3)) gSeat->dash.hint("Still wanted: " + l, .3f);
  Vehicle *c = mine();
  if (!c) return;
  auto it = std::find(wanted.begin(), wanted.end(), c->kind);
  if (it == wanted.end()) return;
  beacons.add(onLand(NJ_YARD), 3, 0x4aa8ff);
  gSeat->dash.hint("Lorraine wants this one. Park it in the yellow bay", .3f);
  if (!at(NJ_YARD, 4.5f) || len(c->v) > 1) return;
  if (gSeat->hero.heat > 0) {
    gSeat->dash.hint("\"Not with THEM behind you, hon!\"", .3f);
    return;
  }
  long p = (long)(c->s().value * .045f * (.4f + .6f * c->health));
  int left = (int)wanted.size() - 1;
  wanted.erase(it);
  int i = c->id;
  gSeat->player->exit();
  places.dip([i] {
    if (gSeat->hero.veh != i) cars.remove(i);
  });
  places.pay(p);
  gSeat->dash.say("ADOPTED", fmt("$%s. %d left on the list", commas(p).c_str(), left), 0x4aa8ff, 4);
  static const char *w[] = {"He'll go to a good home, hon. A dentist.", "Look at those headlights. Like a puppy.",
                            "Did it cry when you started it? They do that.", "I'll tell it you said goodbye."};
  say(C_LORRAINE, w[r.i(4)]);
  if (left == 0) {
    places.pay(12000, "The whole list. Lorraine is crying on a forklift");
    wanted.clear();
  }
}

void Job::side(float dt) {
  switch (cur) {
    case TAXI:
      taxi(dt);
      break;
    case VIGIL:
      vigil(dt);
      break;
    case STREET:
      street(dt);
      break;
    case CROSS:
      cross(dt);
      break;
    case TRICKS:
      tricks(dt);
      break;
    case QUEST:
      questStep(dt);
      break;
    default:
      break;
  }
}

