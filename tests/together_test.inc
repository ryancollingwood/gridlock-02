// ---- a paint job, a shared job and a race over the network ----
// A host and two guests, each a program of its own. The guests know only what they are told: they read the tips and the task, press the keys that these name,
// and drive their own cars by what they see. The host's test moves them along, so that it takes one minute and not five, and keeps them alive.
//   NET_SHOT   the second guest writes a picture of the light at the goal there, as NET_SHOT-goal.bmp
enum { PAINT_PRICE = 150, STREET_RACE = Missions::RACE_M, CAB_JOB = 1 };
static bool says(const std::string &s, const char *what) { return s.find(what) != std::string::npos; }
// The prize that a message on the screen speaks of; 0 when it is about something else.
static long prizeIn(const Dash::Big &b) {
  if (!says(b.a, " PLACE") || b.b[0] != '$') return 0;
  std::string s = b.b.substr(1, b.b.find(' ') - 1);
  s.erase(std::remove(s.begin(), s.end(), ','), s.end());
  return atol(s.c_str());
}
static void testTogetherHost(int port, double seconds) {
  NetRun q;
  if (!q.begin()) return;
  front.leave();
  game.mode = Game::PLAY;
  check(host.open("HOST", port), "the port is free");
  missions.done |= 1;
  missions.told = ~0u;
  Seat *g[2] = {};
  int stage = 0, begun = 0;
  float t = 0, moved = 0, hurried[SEATS] = {}, still[SEATS] = {};  // still: since when he looks for the same gate
  vec3 gate[SEATS];
  long cash[SEATS] = {}, said[SEATS] = {}, prize[SEATS] = {};
  vec3 col;
  auto next = [&](const char *what) {
    printf("%5.1f s  %s\n", gTime, what);
    stage++, t = moved = 0;
    for (Seat &s : seats()) cash[s.no()] = s.hero.cash;
  };
  auto stuck = [&](const Seat &s, vec3 p) {  // why does nobody offer him anything?
    const Hero &h = s.hero;
    printf("he is %.1f m away from there, health %.2f, wanted %.1f, mode %d, vehicle %d; tip \"%s\" for %.1f s; ", len(h.p - onLand(p)), h.hp, h.heat, (int)h.mode, h.veh,
           s.dash.tip.c_str(), s.dash.tipT);
    printf("shared job %d, invitation %d, rest %.1f s\n", missions.shared() ? missions.shared()->name() : -1, missions.invitation.m, missions.worker[s.no()].restT);
  };
  auto put = [&](Seat &s, vec3 p) {
    const Turn turn(s);
    p = onLand(p);
    jumpTo(p, p.y + 1);
    s.hero.v = {0, 0, 0};
  };
  auto carTo = [&](Vehicle &c, vec3 p, vec3 to, float v) {  // with room for it, looking there
    W.stream(p, {0, 0, 0}, true);
    for (auto &o : cars.v)
      if (o.on && o.id != c.id && !o.mission && !Player::anyone(o.id) && len(o.p - p) < 9) cars.remove(o.id);
    const vec3 d = norm(flat(to - p) + vec3{1e-4f, 0, 0});
    c.p = {p.x, W.ground(p.x, p.z, p.y + 2).y + .3f, p.z};
    c.q = qaxis({0, 1, 0}, -atan2f(d.z, d.x));
    c.v = d * v;
    c.w = {0, 0, 0};
  };
  q.run(seconds, [&](int f, float dt) {
    for (Seat &s : seats())
      if (!s.hero.dead) s.hero.hp = 1;
    if (stage && playing() < 3) return stage < 8;  // they leave when they have seen it all
    t += dt, moved += dt;
    for (Seat &s : seats()) {
      const Dash &d = s.dash;
      for (long k = std::min(d.said - said[s.no()], (long)d.big.size()); k > 0; k--)
        if (const long p = prizeIn(d.big[d.big.size() - (size_t)k])) prize[s.no()] = p;
      said[s.no()] = d.said;
    }
    if (says(gSeat->dash.tip, "T: join") && gSeat->dash.tipT > 0 && f % 40 == 0) gSeat->in.hit[K_T] = true;
    switch (stage) {
      case 0:
        if (playing() < 3) t = 0;
        if (t < 2) break;
        for (Seat &s : seats())
          if (!s.front()) g[s.name == "GUEST 2"] = &s;
        if (!g[0] || !g[1]) return check(false, "both guests have a name"), false;
        for (Seat *s : g) s->hero.cash = 1000;
        {  // outside the paint shop: the one in a car, wanted, and the other as a passer-by
          const Booth &b = SPRAY[0];
          const vec3 d = yawDir(b.yaw), p = b.p + d * 10.f;
          put(*g[1], b.p + d * 12.f + vec3{-d.z, 0, d.x} * 6.f);
          put(*g[0], p);
          const Turn turn(*g[0]);
          for (auto &c : cars.v)
            if (c.on && !isPlayer(c.driver) && len(c.p - p) < 12) cars.remove(c.id);
          const int i = cars.spawn(VK_SEDAN, onLand(p) + vec3{0, .3f, 0}, wrapPi(b.yaw + PI));
          if (i < 0) return check(false, "there is a car for him"), false;
          gSeat->player->enter(i);
          col = cars.v[i].col;
          police.wantAtLeast(2);
        }
        next("they are here; the first one goes to have his car painted");
        break;
      case 1: {
        const Hero &h = g[0]->hero;
        check(t < 20, "his car is painted");
        if (t >= 20) return false;
        if (h.veh < 0 || len(cars.v[h.veh].col - col) < .02f || h.heat > 0 || t < 1) break;
        check(h.cash == cash[g[0]->no()] - PAINT_PRICE && g[1]->hero.cash == cash[g[1]->no()], "he has paid for it, and nobody else");
        next("painted");
        break;
      }
      case 2:
        if (t < 3) break;  // until the shutter is up again
        for (Seat *s : g)
          if (const Turn turn(*s); true) police.clear();
        for (auto &w : missions.worker) w.restT = 0;
        put(*g[0], CrewTest::where(CAB_JOB));
        next("he stands beside somebody with a job");
        break;
      case 3:  // the job runs from its beginning to its end. What is done in it, the first guest does
        if (t >= 45) stuck(*g[0], CrewTest::where(CAB_JOB));
        check(t < 45, "the shared job is done: " + g[0]->dash.task);
        if (t >= 45) return false;
        if (g[0]->hero.cash > cash[g[0]->no()]) {
          for (const Seat &s : seats()) check(s.hero.cash == cash[s.no()] + DEF[CAB_JOB].pay, fmt("player %d is paid for the job", s.no()));
          next("the shared job is done");
          break;
        }
        if (const Turn turn(*g[0]); !gSeat->dash.goalOn || moved < 2 || places.busy()) break;  // not out of the paint shop while they are at work
        moved = 0;
        if (g[0]->hero.riding()) {
          const Turn turn(*g[0]);
          const Dash &d = g[0]->dash;
          Vehicle &c = cars.v[g[0]->hero.veh];
          if (len(flat(c.p - d.goal)) > 3) carTo(c, d.goal, d.goal + c.fwd(), 0);
        } else if (!begun++) {  // the other one looks on from some way off
          put(*g[1], g[0]->dash.goal + vec3{9, 0, 3});
          put(*g[0], g[0]->dash.goal + vec3{3, 0, 0});
        }
        break;
      case 4: {  // only so many messages can wait to be read, and GO! must not be one too many
        bool read = true;
        for (const Seat &s : seats()) read &= s.dash.big.empty();
        check(t < 20, "they have time to read");
        if (t >= 20) return false;
        if (!read) break;
        for (auto &w : missions.worker) w.restT = 0;
        for (Seat *s : g)
          if (const Turn turn(*s); true) police.clear();
        put(*g[1], raceDef(STREET_RACE).gate[0]);
        next("the second one stands where a race begins");
        break;
      }
      case 5:
        if (t >= 10) stuck(*g[1], raceDef(STREET_RACE).gate[0]);
        check(t < 10, "a race begins when all are in");
        if (t >= 10) return false;
        if (g[0]->hero.riding() && g[1]->hero.riding() && gSeat->hero.riding()) next("the race begins");
        break;
      case 6: {  // the guests drive; whoever has far to go is brought nearer
        check(t < 60, "the race comes to its end");
        if (t >= 60) return false;
        const bool both = prize[g[0]->no()] && prize[g[1]->no()];
        if (both && prize[0]) {
          const long p = raceDef(STREET_RACE).purse;
          std::set<long> left = {p, p / 2, p / 4, p / 10};
          for (const Seat &s : seats()) {
            check(left.erase(prize[s.no()]), fmt("$%ld is the prize of a place that nobody else has", prize[s.no()]));
            check(s.hero.cash >= cash[s.no()] + prize[s.no()], fmt("player %d has got his prize", s.no()));  // stunts on the way are paid as well
          }
          next("everybody is in");
          break;
        }
        for (Seat &s : seats()) {
          float &h = hurried[s.no()];
          h += dt;
          float &w = still[s.no()];
          w = len(s.dash.goal - gate[s.no()]) < 1 ? w + dt : 0;
          gate[s.no()] = s.dash.goal;
          if (t < 5 || h < (s.front() ? .3f : 1.5f) || prize[s.no()] || !s.hero.riding() || !s.dash.goalOn || (s.front() && !both)) continue;  // not before GO
          const Turn turn(s);
          Vehicle &c = cars.v[s.hero.veh];
          h = 0;
          if (s.front())
            carTo(c, s.dash.goal, s.dash.goal + c.fwd(), 0);
          else if (w > 9)  // there is something in his way
            printf("%5.1f s  %s cannot get to his gate and is taken there\n", gTime, s.name.c_str()), carTo(c, s.dash.goal, s.dash.goal + c.fwd(), 0), w = 0;
          else if (len(flat(s.dash.goal - c.p)) > 60)
            carTo(c, s.dash.goal + norm(flat(c.p - s.dash.goal)) * 45.f, s.dash.goal, 18);
        }
        break;
      }
      case 7:
        if (t > 1) next("the guests may go");
        break;
      default: break;
    }
    const View v = game.advance(dt);
    game.mix();
    if (f % 60 == 0) q.draw(v, dt);
    return true;
  });
  check(stage == 8, fmt("everything has been played, not only %d parts", stage));
  host.shut();
  q.end();
}
static void testTogetherGuest(int n, int port, double seconds) {
  NetRun q;
  if (!q.begin()) return;
  const char *shot = getenv("NET_SHOT");
  double in = 0, over = 0, pressed = 0;
  long said = 0, talked = 0;
  std::string tip;
  std::set<std::string> seen;  // what he has noticed, in words
  std::vector<vec3> gates;
  std::map<int, std::pair<uint32_t, vec3>> cols;
  Pilot ai;
  long before = 0, prize = 0;
  int look = 0;
  bool racing = false;
  float offered = 0;
  q.run(seconds, [&](int f, float dt) {
    if (!gGuest) {
      if (in > 0) return false;
      finder.step(port);
      for (auto &g : finder.found)
        if (guest.state != Guest::CALLING && f % 60 == 0 && g.f.name == "HOST") game.join(g.at, fmt("GUEST %d", n));
      game.advance(dt);
      if (gGuest) in = netNow();
      return true;
    }
    if (guest.state != Guest::IN || (over > 0 && netNow() - over > 1.5)) return false;
    game.mode = Game::PLAY;
    Dash &d = gSeat->dash;
    bool *down = gSeat->in.down;
    std::fill(down, down + K_COUNT, false);
    auto hit = [&](Key k) {  // not twice for the same tip: the answer takes a moment to arrive
      if (netNow() - pressed < .7) return;
      pressed = netNow();
      gSeat->in.hit[k] = true;
    };
    if (d.tipT > 0 && d.tip != tip) printf("%6.1f s  tip: %s\n", gTime, (tip = d.tip).c_str());
    if (d.tipT > 0) {
      if (says(d.tip, "E: ask everybody to join")) {
        seen.insert("the offer");
        if ((offered += dt) > .7f) hit(K_ACT), seen.insert("the offer for long enough to read it");  // it has to stay as long as he stands there
      }
      if (says(d.tip, "T: join")) hit(K_T), offered = 0, seen.insert("the invitation");
      if (says(d.tip, "F: get in")) hit(K_ENTER), seen.insert("the car for the job");
    }
    if (Vehicle *c = ride()) {
      const Booth &b = SPRAY[0];
      const float x = qrot(qaxis({0, 1, 0}, b.yaw), c->p - b.p).x, v = len(c->v);
      if (racing && d.goalOn) {
        const VehCtl w = ai.drive(*c, d.goal, {0, 0, 0}, 26, true, dt);
        down[K_UP] = w.thr > .1f, down[K_DOWN] = w.brk > .15f || w.thr < -.1f, down[K_LEFT] = w.steer < -.12f, down[K_RIGHT] = w.steer > .12f;
      } else if (d.task.empty() && !seen.count("his car in another colour") && len(flat(c->p - b.p)) < 14)  // into the paint shop, slowly
        down[K_UP] = x > 1.5f && v < 3.5f, down[K_OLLIE] = x < 1.8f;
    }
    if (look > 0 && d.goalOn) {  // he turns towards the goal
      const vec3 to = d.goal - gSeat->hero.p;
      mcam.yaw = cam.yaw = atan2f(to.z, to.x);
      mcam.freeT = 1.6f;
    }
    const View v = game.advance(dt);
    game.mix();
    for (long k = std::min(d.said - said, (long)d.big.size()); k > 0; k--) {
      const Dash::Big &b = d.big[d.big.size() - (size_t)k];
      printf("%6.1f s  %s | %s\n", gTime, b.a.c_str(), b.b.c_str());
      if (says(b.b, "New paint")) seen.insert("the paint shop's thanks");
      if (b.a == "JOB DONE") seen.insert("the end of the job"), prize = DEF[CAB_JOB].pay;
      if (b.a == "GO!") seen.insert("the start of the race"), before = gSeat->hero.cash;
      if (const long p = prizeIn(b)) seen.insert("his place in the race"), prize = p;
    }
    said = d.said;
    for (long k = std::min(d.talked - talked, (long)d.line.size()); k > 0; k--) {
      const Dash::Line &l = d.line[d.line.size() - (size_t)k];
      printf("%6.1f s  %s: %s\n", gTime, l.who.c_str(), l.text.c_str());
      if (l.who == "RESULTS" && says(l.text, "GUEST 1 ($") && says(l.text, "GUEST 2 ($") && says(l.text, "HOST ($")) seen.insert("the results"), over = netNow();
    }
    talked = d.talked;
    if (places.shut[0] > .9f) seen.insert("the shutter down");
    for (const Vehicle &c : cars.v) {  // the painted car, his own or the other's
      if (!c.on || !isPlayer(c.driver) || c.kind != VK_SEDAN) continue;
      auto &k = cols[c.id];
      if (k.first == c.gen && len(k.second - c.col) > .02f) seen.insert("his car in another colour");
      k = {c.gen, c.col};
    }
    if (gSeat->hero.cash == 1000 - (n == 1 ? PAINT_PRICE : 0)) seen.insert("what is left of his money");
    if (seen.count("the end of the job") && !before && gSeat->hero.cash == 1000 - (n == 1 ? PAINT_PRICE : 0) + DEF[CAB_JOB].pay) seen.insert("his pay");
    if (before && prize && seen.count("his place in the race") && gSeat->hero.cash >= before + prize) seen.insert("his prize");
    racing = d.countName == "PLACE" && d.goalOn;
    if (d.goalOn) {
      for (auto &b : beacons.list)
        if (len(flat(b.p - d.goal)) < 3) seen.insert(racing ? "the light at a gate" : "the light at the goal");
      if (racing && (gates.empty() || len(flat(gates.back() - d.goal)) > 20)) gates.push_back(d.goal);
      if (racing && d.countMax == 4) seen.insert("how he is doing");
      const float D = len(flat(d.goal - gSeat->hero.p));
      if (n == 2 && !racing && !seen.count("the picture") && gSeat->hero.mode == PM_FOOT && D > 5 && D < 14 && ++look == 60) {
        // the same picture twice, and once without the lights
        const std::vector<uint8_t> a = q.pixels(v), b = q.pixels(v);
        const std::vector<Beacon> lights = beacons.list;
        beacons.list.clear();
        const std::vector<uint8_t> dark = q.pixels(v);
        beacons.list = lights;
        auto differ = [](const std::vector<uint8_t> &x, const std::vector<uint8_t> &y) {
          int k = 0;
          for (size_t i = 0; i < x.size(); i += 4) k += abs(x[i] - y[i]) + abs(x[i + 1] - y[i + 1]) + abs(x[i + 2] - y[i + 2]) > 30;
          return k;
        };
        const int same = differ(a, b), lit = differ(b, dark);
        printf("the light at the goal covers %d of %d points; %d differ by chance\n", lit, PW * PH, same);
        check(lit > 500 && lit > 4 * same, "the light at the goal can be seen");
        seen.insert("the picture");
        if (shot) q.save(b, fmt("%s-goal.bmp", shot));
      }
    }
    if (f % 30 == 0) q.draw(v, dt);
    check(Game::fine(gSeat->hero.p) && Game::fine(v.eye) && Game::fine(v.at), fmt("picture %d: player and camera are somewhere", f));
    return true;
  });
  check(in > 0, "the host lets him in" + (guest.why.empty() ? "" : ": " + guest.why));
  std::vector<std::string> want = {"the shutter down",  "his car in another colour", "what is left of his money", "the invitation",      "the light at the goal", "the end of the job", "his pay",
                                   "the start of the race", "the light at a gate", "how he is doing", "his place in the race", "his prize", "the results",
                                   "the offer", "the offer for long enough to read it"};
  for (const char *s : n == 1 ? std::vector<const char *>{"the paint shop's thanks", "the car for the job"} : std::vector<const char *>{"the picture"}) want.push_back(s);
  size_t found = 0;
  for (auto &s : want) check(seen.count(s), fmt("guest %d has seen ", n) + s), found += seen.count(s);
  check(gates.size() >= raceDef(STREET_RACE).gate.size() - 1, fmt("guest %d has been shown every gate, not only %zu", n, gates.size()));
  check(!guest.nonsense, fmt("%ld times something made no sense", guest.nonsense));
  printf("guest %d has seen %zu of %zu things and %zu gates, and won $%ld\n", n, found, want.size(), gates.size(), prize);
  guest.end("");
  q.end();
}
