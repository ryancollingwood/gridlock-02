// Cruisers across the road where he is heading, barriers in the gaps, a spike strip on the open lane.
// left: metres of road between him and the roadblock. It is built where he cannot see it: round a corner or far down the avenue. The radio tells him, so he can
// turn off, look for the gap or put his foot down.
void Police::barricade(float left) {
  if (room() < 3) return;
  float s;
  int w = streets.nearest(gSeat->hero.p, s);
  if (w < 0) return;
  vec3 d, f = norm(flat(gSeat->hero.v));
  streets.at(2 * w, s, &d);
  if (fabsf(dot(d, f)) < .8f) {
    his().blockT = .3f;
    return;
  }
  int leg = 2 * w + (dot(d, f) < 0);
  if (leg & 1) s = streets.way[w].len - s;
  for (int k = 0; k < 8; k++) {
    const Streets::Way &q = streets.way[leg >> 1];
    float to = s + left;
    if (to < q.len - q.hw - 9 && to > 16) {
      s = to;
      left = 0;
      break;
    }
    if (to < q.len && q.len > 45) {
      s = std::max(17.f, q.len - q.hw - 14);
      left = 0;
      break;
    }
    left = std::max(6.f, left - (q.len - s));
    vec3 e, u0;
    streets.at(leg, q.len, &e);
    int b = -1;
    float bd = .6f;
    for (int n : streets.out[streets.end(leg)]) {
      streets.at(n, 0, &u0);
      float x = dot(flat(e), flat(u0));
      if (x > bd) {
        bd = x;
        b = n;
      }
    }
    if (b < 0) return;
    leg = b;
    s = 0;
  }
  if (left > 0) return;
  vec3 p = streets.at(leg, s, &d);
  d = norm(flat(d));
  const Streets::Way &q = streets.way[leg >> 1];
  if (!tileReady(p) || !::unseen(p, 75) || len(p - gSeat->hero.p) < 70 || q.hw < 4) return;
  vec3 rt{-d.z, 0, d.x};
  const bool split = q.split;
  const float lo = split ? 1.5f : -q.hw, W_ = q.hw - lo;
  for (float o = lo + 1; o < q.hw; o += 1.5f)
    if (!::unseen(p + rt * o, 75)) return;  // all of it out of his sight, not only the middle
  for (auto &c : cars.v)
    if (c.on && len(c.p - p) < 11 + W_ * .3f) {
      if (c.mission || isPlayer(c.driver) || !::unseen(c.p, 60)) return;
      cars.remove(c.id);
    }
  traffic.sweep(p, 11 + W_ * .3f);
  const float gap = W_ > 13 ? 4.6f : 3.4f, at = lo + (r.chance(.5f) ? .22f : .78f) * W_;
  std::vector<float> x;
  for (float o = at - gap * .5f - 2.5f; o > lo + .9f; o -= 5.5f) x.push_back(o);
  for (float o = at + gap * .5f + 2.5f; o < q.hw - .9f; o += 5.5f) x.push_back(o);
  if (x.empty()) x.push_back(at > lo + W_ * .5f ? lo + 2.2f : q.hw - 2.2f);
  int n = 0;
  for (float o : x) {
    if (n >= 4) break;
    int i = unit(gSeat->hero.stars() >= 5 && n == 0 ? VK_VAN : VK_POLICE, p + rt * o + d * (n & 1 ? .8f : -.5f),
                 atan2f(rt.z, rt.x) + r.r(.10f, .26f) * (n & 1 ? 1 : -1) + (r.chance(.5f) ? PI : 0), n < 2 ? 2 : 1, Squad::BLOCK);
    if (i >= 0) {
      n++;
      getOut(i);
    }
  }
  if (!n) return;
  {
    const size_t w = (size_t)(leg >> 1);
    const int far = std::max(1, (int)(len(p - gSeat->hero.p) / ST_P + .5f));
    static const char *N[] = {"", "one block", "two blocks", "three blocks", "four blocks", "five blocks"};
    gSeat->dash.talk("DISPATCH", fmt("Roadblock is up%s%s, %s ahead of him.", w < gMap.road.size() ? " on " : "", w < gMap.road.size() ? gMap.road[w].name : "",
                               N[std::min(far, 5)]));
  }
  for (auto &m : a)
    if (m.on && m.job == Actor::POST && m.t < DT && len(m.p - p) < 14) {
      m.p += d * 2.2f;
      m.p = outOfCars(m.p, .35f);
      m.yaw = atan2f(-d.z, -d.x);
    }
  for (float o = lo + .9f; o < q.hw; o += 2.7f) {
    bool car = false;
    for (float y : x) car |= fabsf(o - y) < 3.2f;
    if (car || fabsf(o - at) > gap * .5f + 1.4f) continue;
    vec3 b = p + rt * o - d * 4.4f;
    debris.add(PR_SAWHORSE, b, qaxis({0, 1, 0}, -atan2f(rt.z, rt.x)), {0, .47f, 0}, {1.3f, .47f, .16f}, 24, {0, 0, 0}, {0, 0, 0}, {1, 1, 1}, -1);
  }
  for (float o : {lo + .5f, q.hw - .5f, at - 1.5f, at + 1.5f})
    debris.add(PR_CONE, p + rt * o - d * 9.f, quat(), {0, .33f, 0}, {.17f, .33f, .17f}, 3, {0, 0, 0}, {0, 0, 0}, {1, 1, 1}, -1);
  int k = 0;
  for (int i = 1; i < STRIPS; i++)
    if (stripT[i] < stripT[k]) k = i;
  const bool all = gSeat->hero.stars() > 3;
  strip[k].p = p + rt * (all ? at : at + gap * (r.chance(.5f) ? .3f : -.3f)) - d * 7.f;
  strip[k].yaw = atan2f(rt.z, rt.x);
  strip[k].half = all ? gap * .5f + .9f : gap * .3f;  // at three stars a steady hand can pass beside it
  stripT[k] = 40;
  his().blockT = gSeat->hero.stars() >= 5 ? 19 : gSeat->hero.stars() == 4 ? 34 : 42;
}
// Somebody else is having a bad day: a getaway car with a cruiser behind it goes past.
void Police::crooks() {
  vec3 p;
  float yaw;
  if (room() < 6 || !spot(80, 135, 0, p, yaw)) return;
  vec3 f = yawDir(yaw), b = p - f * 17.f;
  if (cars.nearest(b, 5) >= 0 || !tileReady(b) || !::unseen(b, 60)) return;
  static const int K[] = {VK_MUSCLE, VK_SEDAN, VK_SPORT, VK_VAN};
  int i = unit(K[r.i(4)], p, yaw, 2, Squad::CROOK);
  if (i < 0) return;
  Squad &m = u[i];
  m.law = false;
  Vehicle &c = cars.v[m.car];
  c.siren = false;
  c.driver = DR_GANG;
  c.col = cars.paintFor(c.kind);
  c.v = f * 17.f;
  m.to = gSeat->hero.p + norm(flat(gSeat->hero.p - p)) * 260.f;
  m.toT = 40;
  int k = unit(VK_POLICE, b, yaw, 2, Squad::CHASE);
  if (k >= 0) {
    u[k].foe = m.car;
    cars.v[u[k].car].v = f * 17.f;
  }
}
// Somebody has rung up about something that happened at p: a car comes to have a look, the one on patrol nearby or a new one.
void Police::answer(vec3 p) {
  for (auto &q : u)
    if (q.on && q.task == Squad::ANSWER && runs(q)) return;  // one that has broken down on the way does not keep the others from coming
  answerT = 40;
  int n = -1;
  for (int i = 0; i < UNITS; i++) n = u[i].on && u[i].law && u[i].task == Squad::PATROL && runs(u[i]) ? i : n;
  vec3 q;
  float yaw;
  if (n < 0) n = adopt();  // that one: others who chase may be gangsters, a wreck, or after another player
  if (n < 0 && room() > 3 && spot(80, 150, 0, q, yaw)) n = unit(VK_POLICE, q, yaw, 2, Squad::ANSWER);
  if (n < 0) {
    answerT = 3;
    life.calls.push_back({p, gTime - 5});
    return;
  }
  Squad &m = u[n];
  m.task = Squad::ANSWER;
  m.to = p;
  m.t = m.still = 0;
  m.pilot.reset();
  cars.v[m.car].siren = true;
  float s;
  if (int l = gMap.nearest(p, &s, {0, 0, 0}, false, 40); l >= 0) m.to = gMap.at(l, s);
  gSeat->dash.talk("DISPATCH", r.chance(.5f) ? "We have a caller. Nearest car, please respond." : "Caller reports a disturbance. One unit, check it out.");
}
// What happens in the city without a player's doing, near one of them.
void Police::elsewhere(float dt) {
  if ((crookT -= dt) <= 0) {
    crookT = r.r(260, 480);
    const Turn turn(gTaken > 1 ? anyone(r.i(playing())) : *gSeat);
    if (gSeat->hero.stars() == 0 && !gSeat->hero.busted) {
      crooks();
      bool ok = false;
      for (auto &q : u) ok |= q.on && q.task == Squad::CROOK;
      if (!ok) crookT = 12;
    }
  }
  if ((answerT -= dt) <= 0 && !life.calls.empty()) {
    const Life::Call q = life.calls.back();
    life.calls.clear();
    const Turn turn(nearestSeat(q.p));
    const int st = gSeat->hero.stars();
    if (st == 0 && !gSeat->hero.busted && gTime - q.t < 30)
      answer(q.p);
    else if (st > 0 && his().unseen > 1.2f && len(q.p - gSeat->hero.p) < 40)
      his().last = q.p, his().evade = std::max(0.f, his().evade - .25f);
  }  // while he is being looked for a call tells them where he was
}
// Sends what the player whose turn it is has earned.
void Police::dispatch(float dt) {
  const int st = gSeat->hero.stars();
  his().spawnT -= dt;
  his().heliT -= dt;
  if ((his().beatT -= dt) <= 0) {
    his().beatT = 1.2f;
    int n = 0;
    for (auto &q : a) n += q.on && !q.out && q.role != AR_THUG && q.unit < 0 && len(q.p - gSeat->hero.p) < 110;
    if (n < (st < 2 ? 2 : 0) && !gSeat->hero.busted) {
      vec3 c = gSeat->hero.p + turned({1, 0, 0}, r.r(-PI, PI)) * r.r(45, 85);
      if (cellLand()) {
        float s = 0;
        const int l = life.net.find(c + vec3{0, W.ground(c.x, c.z, gSeat->hero.p.y + 3).y - c.y, 0}, 30, &s);
        if (l >= 0 && life.net.link[l].kind != WalkNet::CROSS) {
          const vec3 q = life.net.link[l].p + life.net.link[l].d * s;
          vec3 nn, w = q;
          if (len(q - gSeat->hero.p) > 28 && tileReady(q) && ::unseen(q, 28) && !W.collide(w, .4f, .4f, 1.6f, nn)) {
            const int k = person(AR_COP, q, r.r(-PI, PI), WP_PISTOL);
            if (k >= 0) a[k].job = Actor::BEAT;
          }
        }
      } else if (const Block *b = gMap.blockAt(c.x, c.z)) {
        vec3 q{r.chance(.5f) ? b->x0 + 2.4f : b->x1 - 2.4f, CURB, clampf(c.z, b->z0 + 4, b->z1 - 4)};
        if (r.chance(.6f)) q = {clampf(c.x, b->x0 + 4, b->x1 - 4), CURB, r.chance(.5f) ? b->z0 + 2.4f : b->z1 - 2.4f};
        vec3 nn, w = q;
        if (len(q - gSeat->hero.p) > 28 && tileReady(q) && ::unseen(q, 28) && !W.collide(w, .4f, .4f, 1.6f, nn)) {
          int k = person(AR_COP, q, r.r(-PI, PI), WP_PISTOL);
          if (k >= 0) a[k].job = Actor::BEAT;
        }
      }
    }
  }
  if (gSeat->front()) elsewhere(dt);
  if (gSeat->hero.busted || gSeat->hero.dead) return;
  if ((his().rankT -= dt) <= 0) {
    his().rankT = .3f;
    std::vector<std::pair<float, int>> q;
    for (int i = 0; i < UNITS; i++)
      if (u[i].on && u[i].law && u[i].task == Squad::CHASE && u[i].prey == gSeat->no() && u[i].crew > 0 && u[i].foe < 0)
        q.push_back({len(cars.v[u[i].car].p - gSeat->hero.p), i});
    std::sort(q.begin(), q.end());
    for (size_t i = 0; i < q.size(); i++) u[q[i].second].rank = (int)i;
  }
  if (st == 0) return;
  his().blockT -= dt * (his().unseen < 1.5f);
  static const int cars_[] = {0, 1, 2, 3, 4, 7}, suvs[] = {0, 0, 0, 0, 1, 2}, vans[] = {0, 0, 0, 0, 0, 2};
  int hunted = 0;
  for (const Seat &s : seats()) hunted += s.hero.heat > 0;
  const int most = hunted < 2 ? cars_[st] : std::min(cars_[st], std::max(2, (units() - 4) / hunted));  // there are only so many for all of them
  int n = his().unseen > 5 ? std::max(0, cars_[st] - 3) : 0, big = 0, van = 0;
  for (auto &q : u)
    if (q.on && q.law && q.task == Squad::CHASE && q.prey == gSeat->no()) {
      n += q.crew > 0 || insiders((int)(&q - u)) > 0;
      big += cars.v[q.car].kind == VK_SUV;
      van += cars.v[q.car].kind == VK_VAN;
    }
  if (his().spawnT <= 0) {
    his().spawnT = .5f;
    if (n < most) {
      vec3 p;
      float yaw;
      if (adopt() >= 0)
        his().spawnT = 1.5f;
      else if (room() > 1) {
        const float hv = gSeat->hero.riding() ? len(gSeat->hero.v) : 0;
        const int side = hv < 8 || his().unseen > 1.2f ? 0 : his().quick > 0 && r.chance(.5f) ? -1 : 1;
        if (!spot(side < 0 ? 44 : 75, side < 0 ? 95 : 145, side, p, yaw)) return;
        int k = van < vans[st] ? VK_VAN : big < suvs[st] ? VK_SUV : VK_POLICE;
        int i = unit(k, p, yaw, k == VK_VAN ? 4 : 2, Squad::CHASE);
        if (i >= 0 && side < 0) {
          Vehicle &c = cars.v[u[i].car];
          c.v = c.fwd() * std::min(hv + 3, 32.f);
          for (float &w : c.wv) w = len(c.v) / c.s().wheelR;
        }
        his().quick--;
        his().spawnT = (his().quick > 0 ? 1.f : st > 4 ? 3.f : (float)(12 - st)) * r.r(.7f, 1.5f);
      }
    }
  }
  if (st >= 3 && his().blockT <= 0 && gSeat->hero.riding() && len(gSeat->hero.v) > 9) {
    his().blockT = .8f;
    for (float left : {std::min(170.f, 95 + len(gSeat->hero.v) * 2.2f), 268.f, 330.f})
      if (his().blockT < 1) barricade(left);
  }
  if (st >= 4 && !heli.on && his().heliT <= 0) {
    heli = Chopper();
    heli.on = true;
    heli.prey = gSeat->no();
    vec3 e = turned({1, 0, 0}, r.r(-PI, PI)) * 190.f;
    heli.p = gSeat->hero.p + e;
    float s;
    int w = streets.nearest(heli.p, s);
    if (w >= 0) heli.p = streets.at(2 * w, s);
    heli.p.y = gSeat->hero.p.y + 60;
    heli.beam = heli.via = gSeat->hero.p;
    gSeat->dash.talk("AIR 4", "Air Four on station. We have eyes on him.");
  }
}

