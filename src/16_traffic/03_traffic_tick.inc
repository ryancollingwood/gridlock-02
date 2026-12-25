// ---- the tick ----------------------------------------------------------------
// Agents in the order they stand on their lanes. The order hardly changes from tick to tick, so sorting by insertion is next to free.
inline void Traffic::sort() {
  for (int l : touched) lo[l] = hi[l] = 0;
  touched.clear();
  static std::vector<uint8_t> has;
  has.assign(AG, 0);
  size_t n = 0;
  for (int i : ord)
    if (ag[i].on && ag[i].st == T_DRIVE) ord[n++] = i, has[i] = 1;
  ord.resize(n);
  for (int i = 0; i < AG; i++)
    if (ag[i].on && ag[i].st == T_DRIVE && !has[i]) ord.push_back(i);
  auto less = [&](int a, int b) {
    const Agent &x = ag[a], &y = ag[b];
    return x.plan[0] != y.plan[0] ? x.plan[0] < y.plan[0] : x.s < y.s;
  };
  for (size_t i = 1; i < ord.size(); i++) {
    int v = ord[i];
    size_t j = i;
    while (j > 0 && less(v, ord[j - 1])) {
      ord[j] = ord[j - 1];
      j--;
    }
    ord[j] = v;
  }
  for (size_t i = 0; i < ord.size();) {
    int l = ag[ord[i]].plan[0];
    size_t j = i;
    while (j < ord.size() && ag[ord[j]].plan[0] == l) j++;
    lo[l] = (int)i;
    hi[l] = (int)j;
    touched.push_back(l);
    i = j;
  }
}
// Everything a driver must not run into, hashed by place.
inline void Traffic::obstacles() {
  asks.clear();
  for (int i : ord)
    if (Agent &a = ag[i]; a.askLane >= 0) {
      if (a.wait < 1) {
        a.askLane = -1;
        a.asked = 0;
        continue;
      }
      const Lane &l = gMap.lane[a.askLane];
      asks.push_back({a.askLane, i, a.s * l.len / gMap.lane[a.plan[0]].len - rearOf(a)});
    }
  ob.clear();
  for (int i = 0; i < AG; i++)
    if (const Agent &a = ag[i]; a.on && (a.st == T_DRIVE || a.st == T_LEAVE)) {
      const VehSpec &s = VEH[a.kind];
      ob.push_back({a.p, a.dir, a.dir * a.v, s.half.x, s.half.z, i, -1});
      // somebody has turned round and cannot get into the lane for all who drive by
      vec3 p, d;
      if (float s_; a.st == T_LEAVE && a.turnTo >= 0 && a.turnTo != a.plan[0] && a.tm > 10 && nearWay(gMap.lane[a.turnTo].p, a.F, 8, p, &s_)) {
        eval(a.turnTo, s_, p, d);
        if (dot(a.dir, d) > .6f) asks.push_back({a.turnTo, i, s_ - rearOf(a) - 3});
      }
    }
  for (auto &c : cars.v)
    if (c.on && c.mode != VM_RAIL) ob.push_back({c.p, norm(flat(c.fwd())), c.v, c.s().half.x, c.s().half.z, 1000 + c.id, -1});
  for (size_t i = 0; i < trams.t.size(); i++) {
    const Trams::Tram &q = trams.t[i];
    ob.push_back({q.p, q.f, q.f * q.v, TRAM_L, TRAM_W, TRAM + (int)i, -1});
  }
  if (gPast.count) {
    const Snap &s = gPast.now;
    for (int i = 0; i < NPC_N; i++) {
      const NpcS &n = s.npc[i];
      if (n.id < 0 || n.pose == PK_DRIVE || n.pose == PK_ENTER) continue;
      vec3 f = yawDir(n.yaw);
      ob.push_back({n.p, f, f * n.speed, .3f, .3f, 2000 + i, -1});
    }
  }
  for (const Seat &s : seats())
    if (!s.hero.riding() && s.hero.mode != PM_SWIM) ob.push_back({s.hero.p, yawDir(s.hero.yaw), s.hero.v, .32f, .32f, WALKER + s.no(), -1});
  for (const Thing &q : fixed)
    if (!q.down) ob.push_back(q.o);
  std::fill(cell.begin(), cell.end(), -1);
  for (int i = 0; i < (int)ob.size(); i++) {
    int k = ((int)floorf(ob[i].p.x / 20) & 31) * 32 + ((int)floorf(ob[i].p.z / 20) & 31);
    ob[i].next = cell[k];
    cell[k] = i;
  }
}
inline void Traffic::step(float dt) {
  if (!ready) init();
  if (gLevel.on || !fixed.empty()) placed();
  tick++;
  clock_ = gTime;
  actT -= dt;
  for (const Seat &s : seats()) {
    vec3 &last = round[s.no()].last;
    if (len(flat(s.hero.p - last)) > 60) gTaken > 1 ? settle(s) : reset();
    last = s.hero.p;
  }
  hear();
  for (int i = 0; i < AG; i++) {
    Agent &a = ag[i];
    if (!a.on || a.car < 0) continue;
    Vehicle &v = cars.v[a.car];
    if (!v.on || v.gen != a.gen) {
      slot[a.car] = 0;
      a.on = false;
      continue;
    }
    if (isPlayer(v.driver) || v.stolen || v.mission) {
      slot[a.car] = 0;
      stray.push_back({a.car, a.gen, gTime});
      a.on = false;
      continue;
    }
    if ((a.st == T_DRIVE || a.st == T_LEAVE) && v.mode != VM_RAIL) {
      a.st = T_HIT;
      a.tm = 0;
      a.wait = 0;
    }
  }
  sort();
  obstacles();
  for (int i = 0; i < AG; i++) {
    Agent &a = ag[i];
    if (!a.on) continue;
    if (a.st == T_LEAVE) {
      leaving(i, dt);
      continue;
    }
    if (a.st != T_DRIVE) {
      crashed(i, dt);
      continue;
    }
    const int ph = (int)((tick + i) & 3);
    if (a.car >= 0) {
      if (ph & 1) think(i);
      if (gMap.shut && (ph & 1) && trapped(a) && leave(i)) continue;
      move(i, dt);
      sync(i, dt);
    } else if (!ph) {
      think(i);
      if (gMap.shut && trapped(a) && leave(i)) continue;
      move(i, (tick - a.at) * dt);
    }
    a.at = a.car >= 0 || !ph ? tick : a.at;
    if (((tick + i) & 31) == 0 && ag[i].on) ponder(i, 32 * dt);
  }
  refill();
  if ((tick & 3) == 0) {
    promote();
    record();
  }
  if (tick % 5 == 0) parked();
}

