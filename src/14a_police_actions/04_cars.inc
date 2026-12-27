// ---- cars ----
int Police::unit(int kind, vec3 p, float yaw, int crew, int task) {
  int i = 0;
  while (i < units() && u[i].on) i++;
  if (i == units()) return -1;
  if (kind == VK_VAN)
    while (((cars.gens + 1) * 2654435761u) >> 17 & 3) cars.gens++;  // a plain van without a plumber's name on it
  int c = cars.spawn(kind, p, yaw, task == Squad::BLOCK ? VM_PARKED : VM_SIM, kind == VK_POLICE ? vec3{-1, 0, 0} : vec3{.016f, .018f, .024f});
  if (c < 0) return -1;
  Vehicle &v = cars.v[c];
  v.driver = DR_COP;
  v.mission = true;
  v.engine = true;
  v.siren = task != Squad::PATROL;
  if (task != Squad::BLOCK) v.v = v.fwd() * 11;
  for (float &w : v.wv) w = 11 / v.s().wheelR;
  Squad n;
  n.on = true;
  n.prey = gSeat->no();
  n.car = c;
  n.gen = v.gen;
  n.crew = crew;
  n.task = task;
  n.fire = r.r(1, 3);
  n.weapon = kind == VK_POLICE ? WP_PISTOL : WP_SMG;
  u[i] = n;
  return i;
}
int Police::gang(int kind, vec3 p, float yaw, int crew, int weapon) {
  int i = unit(kind, p, yaw, crew, Squad::CHASE);
  if (i < 0) return -1;
  u[i].law = false;
  u[i].weapon = weapon;
  Vehicle &c = cars.v[u[i].car];
  c.driver = DR_GANG;
  c.siren = false;
  c.col = cars.paintFor(kind);
  return u[i].car;
}
void Police::enlist(int car, int crew, int band) {
  for (int i = 0; i < units(); i++)
    if (Squad &q = u[i]; !q.on) {
      Squad n;
      n.on = true;
      n.law = false;
      n.boots = true;
      n.car = car;
      n.gen = cars.v[car].gen;
      n.crew = crew;
      n.band = band;
      n.weapon = WP_FISTS;
      n.fire = 9;
      q = n;
      cars.v[car].driver = DR_GANG;
      return;
    }
}
void Police::callOff(int band) {
  for (auto &q : u)
    if (q.on && !q.law && q.band == band) {
      q.on = false;
      Vehicle &c = cars.v[q.car];
      if (c.on && c.gen == q.gen && c.driver == DR_GANG) {
        c.driver = DR_NONE;
        c.in = VehCtl();
        c.in.brk = 1;
      }
    }
  for (auto &n : a)
    if (n.on && n.role == AR_THUG && n.band == band) {
      n.job = Actor::FLEE;
      n.unit = -1;
    }
}
// Makes room in the pool of vehicles: the farthest one nobody would miss goes.
int Police::room() {
  int n = 0, b = -1;
  float bd = 60;
  for (auto &c : cars.v) {
    if (!c.on) {
      n += c.id < vehicleSlots();
      continue;
    }
    if (c.mission || isPlayer(c.driver) || Player::anyone(c.id) || c.stolen) continue;
    float d = len(c.p - nearestSeat(c.p).hero.p);
    if (d > bd && ::unseen(c.p, 60)) {
      bd = d;
      b = c.id;
    }
  }
  if (n < 4 && b >= 0) {
    cars.remove(b);
    n++;
  }
  return n;
}
// A place on the road between r0 and r1 metres from the player that he cannot see. side: 1 on the way he is going, -1 behind him and heading the same way, 0
// anywhere.
bool Police::spot(float r0, float r1, int side, vec3 &p, float &yaw) {
  const vec3 o = gSeat->hero.heat > 0 && his().unseen > 1.2f
                     ? gSeat->hero.p + slower(his().last - gSeat->hero.p, std::max(20.f, 100 - 14.f * gSeat->hero.stars()))
                                                : gSeat->hero.p;  // reinforcements are sent more or less to where he was seen, the fewer stars the more
  static std::vector<int> ln;
  gMap.around(o, r1, ln);
  if (ln.empty()) return false;
  vec3 f = norm(flat(gSeat->hero.v) + vec3{1e-3f, 0, 0});
  for (int k = 0; k < 24; k++) {
    int l = ln[(size_t)r.i((int)ln.size())];
    const Lane &q = gMap.lane[l];
    if (q.link || q.len < 12) continue;
    vec3 d;
    p = gMap.at(l, r.r(4, q.len - 4), &d);
    vec3 e = p - o;
    float m = len(flat(e));
    if (m < r0 || m > r1 || fabsf(e.y) > 14 || (side > 0 && dot(e, f) < m * .35f) || (side < 0 && (dot(e, f) > m * -.8f || dot(d, f) < .5f)) ||
        cars.nearest(p, 6) >= 0 || !tileReady(p) || !::unseen(p, side < 0 ? 42 : 60))
      continue;
    if (side >= 0 && dot(d, e) > 0 && r.chance(.7f)) {
      const Road &w = gMap.road[q.road];
      if (!w.fwd.empty() && !w.back.empty()) continue;
    }
    yaw = atan2f(d.z, d.x);
    return true;
  }
  return false;
}
bool Police::sound(const Vehicle &c) {  // still fit to drive
  int wheels = 0;
  for (int w = VP_WHEEL_FL; w <= VP_WHEEL_RR; w++) wheels += c.broken >> w & 1;
  return !(c.wrecked || c.health < .10f || wheels > 1 || (wheels && c.s().cls != VC_CAR));
}
bool Police::runs(const Squad &m) const {  // they still have their car, and it can go on
  const Vehicle &c = cars.v[m.car];
  return c.on && c.gen == m.gen && m.over <= 2 && sound(c);
}
int Police::adopt() {  // a cruiser on its rounds joins in. Returns its place in u, or -1
  for (auto &c : cars.v)
    if (c.on && c.kind == VK_POLICE && c.mode == VM_RAIL && !c.mission && sound(c) && len(c.p - (his().unseen < 1.2f ? gSeat->hero.p : his().last)) < 130) {
      bool mine = false;
      for (auto &q : u) mine |= q.on && q.car == c.id;
      if (mine) continue;
      for (int i = 0; i < units(); i++)
        if (Squad &q = u[i]; !q.on) {
          Squad n;
          n.on = true;
          n.prey = gSeat->no();
          n.car = c.id;
          n.gen = c.gen;
          n.task = Squad::CHASE;
          n.fire = 2;
          q = n;
          c.mode = VM_SIM;
          c.driver = DR_COP;
          c.mission = true;
          c.siren = true;
          return i;
        }
    }
  return -1;
}
void Police::getOut(int i) {
  Squad &m = u[i];
  Vehicle &c = cars.v[m.car];
  int left = 0;
  for (int k = 0; k < m.crew; k++) {
    vec3 q = c.s().door;
    if (k & 1) q.z = -q.z;
    if (k > 1) q.x = -c.s().half.x - .7f, q.z = k == 2 ? -.4f : .4f;
    q = c.at(q);
    int n = person(m.law ? c.kind == VK_POLICE ? AR_COP : AR_SWAT : AR_THUG, q, c.yaw() + (k & 1 ? PI / 2 : -PI / 2), m.weapon, i);
    if (n < 0) {
      left++;
      continue;
    }
    a[n].probe = 0;
    a[n].band = m.band;
    if (m.task == Squad::BLOCK) a[n].job = Actor::POST;
    if (!m.law) {
      dress(n, m.boots ? bootLook(r) : thugLook(r, i));
    }
    if (m.task == Squad::CROOK) a[n].hostile = false, a[n].job = Actor::FLEE, a[n].post = c.p, a[n].unit = -1;
    if (m.task == Squad::ANSWER) {
      a[n].hostile = false;
      a[n].job = Actor::BEAT;
      a[n].beat = r.r(16, 27);
      a[n].post = m.to + turned({1.6f, 0, 0}, r.r(-PI, PI));
    }
  }
  m.crew = left;
  m.still = 0;
  if (!left) {
    c.driver = DR_NONE;
    c.in = VehCtl();
    c.in.hand = true;
    c.door = .8f;
    noiseAt(SX_DOOR, c.p, .6f);
  }
}
void Police::drive(int i, float dt) {
  Squad &m = u[i];
  Vehicle &c = cars.v[m.car];
  if (!c.on || c.gen != m.gen || isPlayer(c.driver)) {
    m.on = false;
    for (auto &n : a)
      if (n.on && n.unit == i) n.unit = -1;
    if (c.on && c.gen == m.gen) c.siren = false;
    return;
  }
  m.t += dt;
  const float d = len(c.p - gSeat->hero.p), v = len(c.v), hv = len(gSeat->hero.v);
  const bool car = gSeat->hero.riding() && gSeat->hero.veh >= 0;
  m.over = c.up().y < .35f ? m.over + dt : 0;
  const bool dead = !runs(m);
  if ((i + tick) % 30 == 0 &&
      (d > (m.task == Squad::BLOCK ? 420
            : hv > 10 && m.law     ? 145
                                   : 215) ||
       !tileReady(c.p) ||
       ((m.task == Squad::BLOCK ? m.t > 60 : m.crew == 0 || dead || m.task == Squad::LEAVE || (m.law && m.foe < 0 && !gSeat->hero.stars())) && d > 70)) &&
      ::unseen(c.p, 60)) {
    for (auto &n : a)
      if (n.on && n.unit == i) n.unit = -1;
    cars.remove(m.car);
    m.on = false;
    return;
  }
  if (dead) {
    if (m.crew > 0 && !c.wrecked) getOut(i);
    m.crew = c.wrecked ? 0 : m.crew;
    for (auto &n : a)
      if (n.on && n.unit == i) n.unit = -1;
    if (c.driver == DR_COP || c.driver == DR_GANG) c.driver = DR_NONE;
    return;
  }
  if (m.crew <= 0) {
    c.in = VehCtl();
    c.in.hand = true;
    m.still = 0;
    return;
  }
  if (c.driver == DR_NONE) {
    const int out = insiders(i);
    if (out && m.still < 5 && d > 12) {
      m.still += dt;
      return;
    }
    c.driver = m.law ? DR_COP : DR_GANG;
    c.mode = VM_SIM;
    c.engine = true;
    c.door = 0;
    m.still = 0;
    m.pilot.reset();
    if (m.task == Squad::BLOCK) m.task = Squad::CHASE;
  }
  if (m.task == Squad::BLOCK) return;
  if (c.mode == VM_PARKED) c.mode = VM_SIM;
  const int st = m.law ? gSeat->hero.stars() : 3;
  vec3 goal = gSeat->hero.p, gv = gSeat->hero.v;
  float top = 26;
  m.pilot.way = Pilot::GO;
  m.pilot.prey = -1;
  if (m.law && st == 0 && m.task == Squad::CHASE && m.foe < 0) {
    m.task = Squad::LEAVE;
    c.siren = false;
    m.t = 0;
  }
  if (m.task == Squad::PATROL || m.task == Squad::LEAVE) {
    if (st > 0 && m.law && (len(c.p - gSeat->hero.p) < 60 || his().unseen < 1)) {
      m.task = Squad::CHASE;
      c.siren = true;
      m.pilot.reset();
      return;
    }
    if ((m.toT -= dt) <= 0 || len(flat(c.p - m.to)) < 25) {
      m.toT = 40;
      vec3 e = turned({1, 0, 0}, r.r(-PI, PI)) * r.r(m.task == Squad::LEAVE ? 260 : 90, 320);
      static std::vector<int> ln;
      gMap.around(gSeat->hero.p + e, 60, ln);
      if (!ln.empty()) {
        int l = ln[(size_t)r.i((int)ln.size())];
        m.to = gMap.at(l, gMap.lane[l].len * .5f);
      }
    }
    c.in = m.pilot.drive(c, m.to, {0, 0, 0}, 14, false, dt);
    if (c.kind == VK_POLICE && m.t > 2 && c.health > .8f && !insiders(i) && fmodf(m.t, 7) > 4.5f) {  // pulls into a lane and becomes one of many again
      c.in = VehCtl();
      c.in.brk = .6f;
      c.siren = c.mission = false;
      if (v < 1 && traffic.adopt(m.car)) {
        m.on = false;
        return;
      }
      c.mission = true;
    }
    return;
  }
  if (m.task == Squad::ANSWER) {  // somebody has rung up: there with the siren, out for a look round, and off again
    if (st > 0) {
      m.task = Squad::CHASE;
      m.pilot.reset();
      return;
    }
    const float D = len(flat(c.p - m.to));
    m.still = v < 1 ? m.still + dt : 0;
    if (D < 15 || (D < 45 && m.still > 2) || m.still > 9 || m.t > 50) {
      c.in = VehCtl();
      c.in.brk = 1;
      c.siren = false;
      if (v < .7f) {
        if (D < 45) getOut(i);
        m.task = Squad::LEAVE;
        m.t = 0;
        m.pilot.reset();
      }
      return;
    }
    c.in = m.pilot.drive(c, m.to, {0, 0, 0}, std::min(21.f, 5 + D * .35f), true, dt);
    return;
  }
  if (m.task == Squad::CROOK) {
    m.still = v < 1.5f ? m.still + dt : 0;
    if (m.still > 4 || (m.t > 40 && m.still > .5f)) {
      getOut(i);
      m.on = false;
      c.mission = false;
      traffic.stray.push_back({m.car, m.gen, gTime});
      return;
    }
    if ((m.toT -= dt) <= 0 || len(flat(c.p - m.to)) < 40) {
      m.toT = 60;
      vec3 e = norm(flat(m.to - c.p) + vec3{.01f, 0, 0}) * 420.f;
      static std::vector<int> ln;
      gMap.around(c.p + e, 90, ln);
      if (!ln.empty()) {
        int l = ln[(size_t)r.i((int)ln.size())];
        m.to = gMap.at(l, gMap.lane[l].len * .5f);
      }
    }
    c.in = m.pilot.drive(c, m.to, {0, 0, 0}, 25, true, dt);
    return;
  }
  if (m.foe >= 0) {
    const Vehicle &f = cars.v[m.foe];
    if (!f.on || (m.law && st > 0)) {
      m.foe = -1;
      return;
    }
    if (f.driver != DR_GANG) {
      m.over = 0;
      if (d > 40 || (m.toT -= dt) < -5) {
        m.foe = -1;
        m.toT = 0;
        return;
      }
      c.in = VehCtl();
      c.in.brk = 1;
      return;
    }
    m.pilot.way = Pilot::BEHIND;
    m.pilot.prey = m.foe;
    c.in = m.pilot.drive(c, f.p, f.v, 27, true, dt);
    return;
  }

  // after the player
  static const float fastest[] = {20, 21, 25, 29, 33, 42};
  top = clampf(hv * (st > 4 ? 1.12f : 1.f) + 3 + std::min(d, 110.f) * (st > 4 ? .18f : .07f), 16, fastest[st]);
  if (!m.law) top = clampf(hv + 5, 18, 34);
  const bool hot = !m.law || his().unseen < 1.2f;
  const float vis = m.law ? 40.f + 4 * st : 200;
  if ((i + tick) % 26 == 0 && d < vis) {
    const bool odd = car && his().known != cars.v[gSeat->hero.veh].gen + 1;
    if (m.law && (!odd || d < 16) && W.clear(c.p + vec3{0, 1.3f, 0}, gSeat->hero.p + vec3{0, 1.1f, 0})) spotted();
  }
  if (!hot) {  // searching: from one road inside the circle to the next
    if ((m.toT -= dt) <= 0 || len(flat(c.p - m.to)) < 14) {
      m.toT = 11;
      static std::vector<int> ln;
      gMap.around(his().last, gSeat->dash.searchR * .8f, ln);
      m.to = his().last;
      if (!ln.empty() && (m.rank > 0 || m.t > 6))
        for (int q = 0; q < 6; q++) {
          int l = ln[(size_t)r.i((int)ln.size())];
          if (gMap.lane[l].link) continue;
          m.to = gMap.at(l, gMap.lane[l].len * r.f());
          break;
        }
    }
    goal = m.to;
    gv = {0, 0, 0};
    top = 17;
  } else
    m.toT = 0;
  const bool slow = !car || hv < 2.6f;
  if (hot && !slow) {  // on wheels: the closest stays on him, the others come alongside or get in front
    m.pilot.prey = gSeat->hero.veh;
    m.pilot.side = i & 1 ? 1.f : -1.f;
    const float g = fmodf(m.t, 9);
    m.pilot.way = m.law && st <= 2        ? (m.rank == 0 && g > 6.5f ? Pilot::RAM
                                             : m.rank == 1           ? Pilot::BESIDE
                                                                     : Pilot::BEHIND)
                  : m.rank == 0           ? (g > 3 ? Pilot::RAM : Pilot::BEHIND)
                  : m.rank == 1           ? (g < 6 ? Pilot::BESIDE : Pilot::RAM)
                  : m.rank == 2 && st > 4 ? Pilot::AHEAD
                  : g < 4.5f              ? Pilot::RAM
                                          : Pilot::BEHIND;
    m.still = 0;
    // whoever sits beside the driver shoots from the window
    if (m.crew > 1 && m.weapon >= WP_PISTOL && st >= 3 && d < 24 && (m.fire -= dt) <= 0 && his().shooters < st - 1 && !gSeat->hero.dead &&
        gSeat->hero.mode != PM_RAGDOLL) {
      his().shooters++;
      const bool tyre = st >= 4 && m.law;
      float s = c.local(gSeat->hero.p).z > 0 ? 1.f : -1.f;
      vec3 o = c.at({.25f, c.s().cy + c.s().half.y * .55f, s * (c.s().half.z + .32f)}), to = mark(tyre);
      m.fire = m.weapon == WP_SMG ? r.r(.12f, .5f) : r.r(1.0f, 2.2f);
      if (r.chance(m.weapon == WP_SMG ? .22f : .12f)) m.fire += 1.8f;
      if (lineFree(o, to, -1)) {
        vec3 e = norm(to - o + r.dir() * .85f);
        fx.flash(o + e * .3f, e);
        noiseAt(m.weapon == WP_SMG ? SX_SMG : SX_SHOT, o, .7f, r.r(.9f, 1));
        gEvents.push(EV_SHOT, o, 1, m.car, m.law ? DR_COP : DR_GANG);
        float t = gSeat->player->bullet(o, e, 60, m.weapon == WP_SMG ? .055f : .10f, m.law ? DR_COP : DR_GANG, -1);
        if (tyre && car)
          for (int w = 0; w < 4; w++)
            if (len(o + e * t - cars.v[gSeat->hero.veh].at(wheelHub(cars.v[gSeat->hero.veh].kind, w, .4f, nullptr))) < .5f &&
                r.chance(.25f)) flats.puncture(gSeat->hero.veh, w, r);
      }
    }
  } else if (hot) {
    const float gap = car ? 7.5f : 9;
    top = std::min(top, 5 + sqrtf(2 * 5.f * std::max(0.f, d - gap)));
    m.still = v < 2.2f && (d < 24 || m.pilot.jams > 1) && d < 60 ? m.still + dt : 0;
    if (d < gap + v * .25f && W.clear(c.p + vec3{0, 1, 0}, gSeat->hero.p + vec3{0, 1, 0})) {
      c.in = VehCtl();
      c.in.brk = 1;
      c.in.hand = v < 4;
      if (v < 1.6f) {
        getOut(i);
        return;
      }
      return;
    }
    if (m.still > 1.3f) {
      getOut(i);
      return;
    }
  } else if (len(flat(c.p - goal)) < 60 && v < 1.5f && m.pilot.jams > 2)
    m.toT = 0;
  c.in = m.pilot.drive(c, goal, gv, top, true, dt);
}

