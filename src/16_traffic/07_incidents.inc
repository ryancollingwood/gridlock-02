// ---- what happens to them ----------------------------------------------------
inline void Traffic::hear() {
  for (const Event &e : gEvents.last) {
    const bool shot = e.type == EV_SHOT, bang = e.type == EV_EXPLODE;
    if (shot || bang) {
      for (auto &a : ag)
        if (a.on && a.st == T_DRIVE) {
          const float d = len(a.p - e.p);
          if (d > (bang ? 90 : 55)) continue;
          const bool fresh = a.panic <= 0;
          a.panic = std::max(a.panic, r.r(6, 11));
          a.fear = e.p;
          if (a.halt != H_NONE) a.halt = H_NONE, a.haltLane = -1, a.latT = 0;
          if (!fresh) continue;
          extend(a, gMap.lane[a.plan[0]].link ? 1 : 0);
          if (r.chance(.25f)) blow(a, .5f);
          if (a.car >= 0 && a.v < 1.5f && d < 32 && VEH[a.kind].cls == VC_CAR && a.kind != VK_BUS && a.drv == DR_CIVIL && r.chance(d < 14 ? .22f : .06f))
            getOut(a, 1);
        }
    } else if (e.type == EV_HORN && isPlayer(e.by)) {
      const vec3 f = yawDir(seatOf(e.by).hero.yaw);
      for (auto &a : ag)
        if (a.on && a.st == T_DRIVE) {
          vec3 d = a.p - e.p;
          if (dot(d, f) > 0 && dot(d, f) < 26 && fabsf(cross(f, d).y) < 2.2f && a.halt == H_NONE) {
            a.wait = std::max(a.wait, 5.f);
            a.mindT = 0;
            if (r.chance(.2f)) blow(a, .4f);
          }
        }
    } else if (e.type == EV_CRASH && e.mag > 4)
      for (auto &a : ag)
        if (a.on && a.st == T_DRIVE && a.honk < -3 && len(a.p - e.p) < 30 && r.chance(.12f)) blow(a, .4f);
  }
  auto hunted = [](int car) {
    for (const Seat &s : seats())
      if (s.hero.veh == car && s.hero.heat > 1) return true;
    return false;
  };
  if (tick % 15 == 0)
    for (auto &v : cars.v)
      if (v.on &&
          ((v.siren && len(v.v) > 4) ||
           (hunted(v.id) &&
            len(v.v) >
                8))) {  // sirens, and whoever they are after: out to the sides, over the crossing if that is close, and nobody drives in from the side streets
        const vec3 f = norm(flat(v.v));
        const float reach = 35 + 2.5f * len(v.v);
        for (auto &a : ag)
          if (a.on && a.st == T_DRIVE && a.car != v.id) {
            const vec3 d = a.p - v.p;
            const float x = dot(d, f), z = cross(f, d).y;
            if (x < -4 || x > reach || fabsf(z) > 45 || fabsf(d.y) > 6 || a.halt == H_GOODS) continue;
            const Lane &l = gMap.lane[a.plan[0]];
            const float end = l.len - a.s;
            if (l.link) continue;
            if (fabsf(dot(a.dir, f)) < .5f) {
              const vec3 q = l.p.back() - v.p;
              if (end < 40 && dot(q, f) > 0 && fabsf(cross(f, q).y) < 22) a.give = .5f;
              continue;
            }
            if (fabsf(z) > 9 || dot(a.dir, f) < .5f) continue;
            if (end < 48) a.clear = 1.2f;
            if (end < 14) continue;
            a.way = 1.2f;
            const bool one = l.left < 0 && l.right < 0;
            const int outer = melbourne() ? l.left : l.right, inner = melbourne() ? l.right : l.left;
            a.latT = toKerb(one || inner >= 0 ? (outer >= 0 ? .85f : 1.0f) : -.95f);
            if (l.left >= 0 && l.right >= 0) a.latT = z < 0 ? .85f : -.85f;
          }
      }
}
// The driver leaves the car where it is. mood 0: he has a word with the player first; 1: he runs.
inline void Traffic::getOut(Agent &a, int mood) {
  if (a.car < 0) return;
  Vehicle &c = cars.v[a.car];
  const Look who = crewOf(c);
  const vec3 d = c.s().door;
  vec3 q = c.at({d.x, 0, d.z * (a.kind == VK_BUS ? 1.05f : 1.f)});
  q.y = W.ground(q.x, q.z, c.p.y + .8f).y;
  const vec3 him = nearestSeat(q).hero.p;
  life.stepOut(q, atan2f(him.z - q.z, him.x - q.x) + (mood ? PI : 0), who, mood);
  noiseAt(SX_DOOR, q, .5f);
  if (!mood) noiseAt(SX_SHOUT, q + vec3{0, 1.6f, 0}, .8f, who.fem ? 1.6f : 1);
  c.driver = DR_NONE;
  c.door = c.s().cls == VC_CAR && a.kind != VK_BUS ? 1.f : 0;
  c.locked = false;
  c.in = VehCtl();
  if (c.mode == VM_RAIL) c.mode = VM_SIM, c.in.hand = true;
  c.lane = -1;
  slot[a.car] = 0;
  stray.push_back({a.car, a.gen, gTime});
  a.on = false;
  a.car = -1;
}
// Physics has this car. When it has come to rest its driver collects himself and drives on, limps on, or gives up.
inline void Traffic::crashed(int i, float dt) {
  Agent &a = ag[i];
  Vehicle &c = cars.v[a.car];
  a.p = c.p;
  a.dir = norm(flat(c.fwd()));
  a.v = len(c.v);
  a.tm += dt;
  if (Player::wanted(a.car)) {
    a.tm = 0;
    if (c.mode == VM_RAIL) c.mode = VM_SIM;
    return;
  }
  if (c.driver < 0) {
    if (VEH[a.kind].cls != VC_CAR || c.wrecked) {
      slot[a.car] = 0;
      stray.push_back({a.car, a.gen, gTime});
      a.on = false;
      return;
    }
  }
  bool shoved = false;
  for (const Seat &s : seats()) {
    const Vehicle *h = s.hero.mode == PM_CAR && s.hero.veh >= 0 && s.hero.veh != a.car ? &cars.v[s.hero.veh] : nullptr;
    shoved |= h && h->in.thr > .3f && dot(h->fwd(), c.p - h->p) > 0 && len(flat(h->p - c.p)) < c.s().half.x + h->s().half.x + .7f;
  }  // his foot slips off the brake when the player pushes
  c.in = VehCtl();
  c.in.brk = shoved ? .10f : 1;
  c.lights |= a.limp ? VL_LEFT | VL_RIGHT : 0;
  const bool bad = c.health < .22f || c.fireT > 0 || c.wrecked || c.up().y < .5f || c.broken >> VP_WHEEL_FL & 15, still = len(c.v) < .4f;
  if (bad && (still || c.fireT > 1.2f) && a.tm > .8f) {
    getOut(a, c.fireT > 0 || c.health < .1f || (a.gen & 3) ? 1 : 0);
    return;
  }
  if (!still && a.st == T_HIT) return;
  if (a.st == T_HIT) {
    a.wait += dt;
    const float dazed = 1.0f + (a.gen % 13) * .16f + sat(c.hitV / 14) * 1.5f;
    if (a.wait < dazed) return;
    const bool him = isPlayer(c.blame) && len(seatOf(c.blame).hero.p - c.p) < 24;
    if (him && c.hitV > 3 && (a.gen >> 3) % 100 < 30 && a.kind != VK_BUS && VEH[a.kind].cls == VC_CAR) {
      getOut(a, (a.gen >> 6) % 3 == 0);
      return;
    }
    if (him) noiseAt(SX_SHOUT, c.p + vec3{0, 1, 0}, .7f, a.gen & 1 ? 1.6f : 1), a.honk = 0, blow(a, .5f);
    a.st = T_BACK;
    a.tm = 0;
    a.wait = 0;
    a.limp = c.health < .55f;
  }
  if (rejoin(a)) return;
  if (a.tm > 13) {
    getOut(a, 0);
    return;
  }  // steer back by hand, forwards and backwards in turns
  float s = 0;
  int l = gMap.nearest(c.p, &s, a.dir, true, 9);
  if (l < 0) l = gMap.nearest(c.p, &s, {0, 0, 0}, true, 16);
  if (l < 0) return;
  vec3 p, d;
  eval(l, s, p, d);
  const vec3 q = p + d * 6.5f;
  const float ahead = space(a, i, 1), behind = space(a, i, -1);
  const bool back = (fmodf(a.tm, 4.6f) > 2.6f || ahead < 1.2f) && behind > 1;
  const float err = dot(a.dir, d) > .3f ? atan2f(c.local(q).z, c.local(q).x) : wrapPi(atan2f(d.z, d.x) - c.yaw());
  c.in.brk = 0;
  c.in.thr = back ? (c.speed() > -2.4f ? -.5f : 0) : c.speed() < 2.6f && ahead > 1 ? .45f : 0;
  if (!back && ahead < 1) c.in.brk = 1;
  c.in.steer = clampf(err * 1.6f, -1, 1) * (back ? -1.f : 1.f);
  c.lights |= VL_LEFT | VL_RIGHT;
}
// A car that stands more or less along a lane is put back on its rails exactly where it is.
inline bool Traffic::rejoin(Agent &a) {
  Vehicle &c = cars.v[a.car];
  const VehSpec &sp = c.s();
  if (c.up().y < .985f && fabsf(c.p.y) < .3f) return false;
  if (len(c.v) > 1.2f || len(c.w) > .5f) return false;
  const vec3 F = c.at({sp.axF, 0, 0}), f = norm(flat(c.fwd()));
  float s = 0;
  int l = gMap.nearest(F, &s, f, false, 4.4f);
  if (l < 0) l = gMap.nearest(F, &s, f, true, 4.4f);
  if (l < 0) return false;
  vec3 p, d;
  if (gMap.lane[l].link && geo[l].shut) {
    const int nd = gMap.lane[l].n0;
    float best = 4.4f;
    l = -1;
    for (int e : gMap.node[nd].in)
      for (int k : gMap.lane[e].next)
        if (!geo[k].shut)
          for (float x = .5f; x < gMap.lane[k].len; x += .5f) {
            eval(k, x, p, d);
            const float m = len(F - p);
            if (m < best && dot(d, f) > .62f) best = m, l = k, s = x;
          }
    if (l < 0) return false;
  }  // nobody drives there: the nearest way that is open
  eval(l, s, p, d);
  s = clampf(s + dot(F - p, d), 0, gMap.lane[l].len);
  eval(l, s, p, d);
  const float side = dot(F - p, vec3{-d.z, 0, d.x});
  if (dot(d, f) < .62f || fabsf(side) > 4.2f || fabsf(F.y - p.y) > .35f || s < .5f || s > gMap.lane[l].len - .5f) return false;
  if (blocked(c.p, f, sp.half.x, sp.half.z)) return false;
  a.plan[0] = l;
  a.back[0] = a.back[1] = -1;
  a.s = s;
  a.lat = side;
  a.latV = 0;
  a.latT = 0;
  a.v = a.acc = a.want = 0;
  a.F = F;
  a.F.y = p.y;
  a.T = c.at({sp.axR, 0, 0});
  a.T.y = p.y;
  a.dir = f;
  a.halt = H_NONE;
  a.haltLane = -1;
  a.run = false;
  a.wait = 0;
  a.dive = a.diveV = a.roll = 0;
  a.honk = 0;
  extend(a, 0);
  a.ticket = ++tickets;
  a.st = T_DRIVE;
  a.at = tick;
  c.mode = VM_RAIL;
  c.lane = l;
  c.v = c.w = {0, 0, 0};
  sort();
  return true;
}
inline bool Traffic::adopt(int car, bool steer) {
  if (car < 0 || !cars.v[car].on || !isOther(cars.v[car].driver) || slot[car]) return false;
  for (auto &a : ag)
    if (!a.on) {
      Vehicle &c = cars.v[car];
      a = Agent();
      a.on = true;
      a.kind = (uint8_t)c.kind;
      a.gen = c.gen;
      a.col = c.col;
      a.drv = (int8_t)c.driver;
      a.car = car;
      a.off = r.r(.8f, 1.8f);
      a.rude = .3f;
      a.at = tick;
      if (!rejoin(a)) {
        if (!steer) {
          a.on = false;
          a.car = -1;
          return false;
        }
        a.st = T_BACK;
        a.p = c.p;
        a.dir = norm(flat(c.fwd()));
        if (c.mode != VM_SIM) c.mode = VM_SIM;
      }
      slot[car] = a.gen;
      return true;
    }
  return false;
}
// An abandoned car or motorcycle stands in the way: whoever walks closest goes there, gets in and drives on.
inline bool Traffic::fetch(int car) {
  Vehicle &v = cars.v[car];
  const vec3 f = yawDir(v.yaw()), to = v.p + vec3{f.z, 0, -f.x} * (v.up().y < .6f ? 1.3f : v.s().half.z + .45f);
  int b = -1;
  float bd = 26;
  for (int i = 0; i < NPC_N; i++) {
    auto &n = life.npc[i];
    if (!n.on || n.rag >= 0 || n.puppet || n.vendor || n.kit || n.car >= 0) continue;
    const float D = len(flat(n.p - to));
    if ((n.mode == Life::M_GO || n.mode == Life::M_ACT) && len(flat(n.goal - to)) < .5f) {
      if (D > .8f && (n.t < 0 || D > 2.6f)) return false;
      v.driver = DR_CIVIL;
      if (v.up().y < .9f) v.q = qaxis({0, 1, 0}, -v.yaw()), v.p.y += .3f, v.w = v.v = {0, 0, 0};
      if (adopt(car, true)) {
        life.drop(i);
        v.in = VehCtl();
        return true;
      }
      v.driver = DR_NONE;
      return false;
    }
    if (n.mode == Life::M_WALK && n.mate < 0 && fabsf(n.p.y - v.p.y) < 1.5f && D < bd) bd = D, b = i;
  }
  if (b >= 0) {
    auto &n = life.npc[b];
    n.mode = Life::M_GO;
    n.act = Life::AC_NONE;
    n.goal = to;
    n.t = -bd / 2;
    n.want = std::max(n.want, 1.9f);
    n.fuss = 3;
  }
  return false;
}
