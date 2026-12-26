// ---- streets that a level has blocked ----------------------------------------
// A lane is closed when nobody gets past what stands in it, or when every way on at its end is closed. Then nobody chooses it any more, nobody appears in it,
// and whoever is in it already moves over, turns round or backs out; where no player sees it he is simply gone.

// The stretches of a lane that nobody gets through, not even over the part of the road beside it that think() would use.
inline void Traffic::barsOf(int id) {
  bars.erase(std::remove_if(bars.begin(), bars.end(), [&](const Closures::Bar &b) { return b.lane == id; }), bars.end());
  const Lane &l = gMap.lane[id];
  vec3 mid = (l.p[0] + l.p.back()) * .5f;
  float R = 0;
  for (const vec3 &p : l.p) R = std::max(R, len(p - mid));
  static std::vector<const Thing *> here;
  here.clear();
  for (const Thing &q : fixed)
    if (!q.down && len(flat(q.o.p - mid)) < R + q.o.hx + q.o.hz + 12) here.push_back(&q);
  if (here.empty()) return;
  const Road &rd = gMap.road[l.road];
  const auto &of = rd.fwd.size() > (size_t)l.idx ? rd.fwd : rd.back;
  const bool left_ = keepLeft();
  const float hz = VEH[VK_SEDAN].half.z;  // what is wider than an ordinary car waits, and goes when nobody looks
  const int outer = left_ ? l.left : l.right, inner = left_ ? l.right : l.left;
  const float mid_ = l.link || (size_t)l.idx >= of.size() ? 0 : left_ ? -of[l.idx] : of[l.idx];
  const float curb = rd.hw - (rd.kind == RK_BRIDGE || l.spd > 16 ? .5f : 2.35f), kerb = outer >= 0 ? 2.1f : clampf(curb - mid_ - hz, 0, 2.9f);
  const float middle = clampf(inner >= 0 ? 2.1f : rd.back.empty() ? curb + mid_ - hz : mid_ - hz - .2f, 0, 2.9f);
  const float right = left_ ? middle : kerb, left = left_ ? kerb : middle;
  auto free = [&](float s, float z) {
    vec3 p, d;
    eval(id, s, p, d);
    p += vec3{-d.z, 0, d.x} * z;
    for (const Thing *q : here)
      if (fabsf(q->o.p.y - p.y) < 3 && boxesMeet(p, d, 1, hz + .1f, q->o.p, q->o.f, q->o.hx, q->o.hz)) return false;
    return true;
  };
  bool was = false;
  for (float s = 0; s <= l.len; s += 1) {
    bool any = free(s, 0);
    for (float z = .3f; !any && z < std::max(left, right) + .3f; z += .3f)
      any = (z < right + .3f && free(s, std::min(z, right))) || (z < left + .3f && free(s, -std::min(z, left)));
    if (!any && !rd.back.empty() && inner < 0 && outer < 0 && !l.link && l.phase >= 0 && l.len - s > 24) any = free(s, left_ ? 2 * mid_ : -2 * mid_);
    if (!any && was) bars.back().s1 = s;
    if (!any && !was) bars.push_back({id, s, s + .5f});
    was = !any;
  }
}
// After every change of what stands in the way: looks again at the lanes beside it, and at no others.
inline void Traffic::closeLanes() {
  auto same = [](const Thing &a, const Thing &b) {
    return a.o.who == b.o.who && a.down == b.down && len(a.o.p - b.o.p) == 0 && len(a.o.f - b.o.f) == 0 && a.o.hx == b.o.hx && a.o.hz == b.o.hz;
  };
  std::vector<char> look(gMap.lane.size(), 0);
  bool any = false;
  auto beside = [&](const Thing &q) {
    static std::vector<int> ln;
    gMap.around(q.o.p, q.o.hx + q.o.hz + 6, ln, true);
    for (int id : ln) look[(size_t)id] = any = true;
  };
  size_t i = 0, k = 0;
  while (i < fixedWas.size() || k < fixed.size()) {  // both in the order of their numbers
    const int a = i < fixedWas.size() ? fixedWas[i].o.who : INT_MAX, b = k < fixed.size() ? fixed[k].o.who : INT_MAX, who = std::min(a, b);
    size_t i1 = i, k1 = k;
    while (i1 < fixedWas.size() && fixedWas[i1].o.who == who) i1++;
    while (k1 < fixed.size() && fixed[k1].o.who == who) k1++;
    bool eq = i1 - i == k1 - k;
    for (size_t n = 0; eq && n < i1 - i; n++) eq = same(fixedWas[i + n], fixed[k + n]);
    if (!eq) {
      for (size_t n = i; n < i1; n++) beside(fixedWas[n]);
      for (size_t n = k; n < k1; n++) beside(fixed[n]);
    }
    i = i1, k = k1;
  }
  if (!any) return;
  fixedWas = fixed;
  for (size_t id = 0; id < look.size(); id++)
    if (look[id]) barsOf((int)id);
  if (bars.empty() && !gMap.shut) return;

  if (cityShut.empty())
    for (const Geo &g : geo) cityShut.push_back(g.shut);
  auto now = std::make_shared<Closures>();
  now->bar = bars;
  now->lane.assign(gMap.lane.size(), 0);
  for (const Closures::Bar &b : bars) now->lane[(size_t)b.lane] = Closures::BARRED;
  for (bool more = !bars.empty(); more;) {  // from there backwards, as far as there is no choice
    more = false;
    for (size_t id = 0; id < gMap.lane.size(); id++) {
      const Lane &l = gMap.lane[id];
      if (now->lane[id] & Closures::DEAD || l.next.empty()) continue;
      bool on = false, open = false;  // on: the city itself knows a way
      for (int n : l.next)
        if (l.link || !cityShut[(size_t)n]) on = true, open |= !now->lane[(size_t)n];
      if (on && !open) now->lane[id] |= Closures::DEAD, more = true;
    }
  }
  for (size_t r = 0; r < gMap.road.size(); r++) {
    int all = 0, barred = 0;
    std::vector<Closures::Wall> at;
    for (const Closures::Bar &b : bars) {
      const Lane &l = gMap.lane[(size_t)b.lane];
      vec3 p;
      if (float s; !l.link && l.road == (int)r && nearWay(gMap.road[r].p, gMap.at(b.lane, (b.s0 + b.s1) * .5f), 40, p, &s)) at.push_back({(int)r, s});
    }
    if (at.empty()) continue;
    for (size_t id = 0; id < gMap.lane.size(); id++)
      if (!gMap.lane[id].link && gMap.lane[id].road == (int)r) all++, barred += now->lane[id] & Closures::BARRED;
    if (all == barred) now->wall.insert(now->wall.end(), at.begin(), at.end());
  }
  for (size_t id = 0; id < geo.size(); id++) geo[id].shut = cityShut[id] || now->lane[id];
  std::atomic_store(&gMap.shut, bars.empty() ? std::shared_ptr<const Closures>() : std::shared_ptr<const Closures>(now));
  actT = 0;  // the cars are shared out anew
  for (Agent &a : ag)
    if (a.on && a.st == T_DRIVE)
      for (int q = 1; q < 4; q++)
        if (a.plan[q] >= 0 && geo[a.plan[q]].shut) {
          extend(a, gMap.lane[a.plan[0]].link ? 1 : 0);
          break;
        }
}
// Is he on a lane that he has to leave again the way he came?
inline bool Traffic::trapped(const Agent &a) const {
  if (!gMap.shut || !gMap.shut->ahead(a.plan[0], a.s)) return false;
  return !gMap.lane[a.plan[0]].link || (gMap.shut->lane[(size_t)a.plan[0]] & Closures::BARRED) || a.s < 3;  // halfway across a junction he goes on first
}
// The lane beside him that leads back, or -1. free: nobody is coming there, and nobody stands where he would turn.
inline int Traffic::wayBack(const Agent &a, bool &free) const {
  const Lane &l = gMap.lane[a.plan[0]];
  int opp = -1;
  float at = 0;
  free = false;
  if (l.link || a.tried || !gMap.shut) return -1;  // nothing: what was in the way has gone while he turned round
  // what is longer than the street is wide gets wedged: a bus nearly everywhere, a limousine in the smaller streets with parked cars.
  // Below 4.9 nobody parks (melKerbs)
  float hw = gMap.road[l.road].hw;
  if (VEH[a.kind].half.x > hw - (hw < 4.9f ? .15f : 2.15f)) return -1;
  for (int k : gMap.node[l.n1].out) {
    const Lane &o = gMap.lane[k];
    vec3 p;
    if (float s, d; o.road == l.road && o.n1 == l.n0 && nearWay(o.p, a.F, 14, p, &s) && s < o.len - 14 && !cityShut[(size_t)k] && !gMap.shut->ahead(k, s) &&
                    ((d = len(flat(p - a.F))), opp < 0 || d < len(flat(gMap.at(opp, at) - a.F))))
      opp = k, at = s;
  }
  if (opp < 0) return -1;
  // one after the other, unless the first one gets nowhere: side by side two get wedged
  for (const Agent &x : ag)
    if ((a.st != T_LEAVE || a.tm < 25) && x.on && &x != &a && x.st == T_LEAVE && x.turnTo >= 0 &&
        len(x.p - a.p) < 7 + VEH[a.kind].half.x + VEH[x.kind].half.x)
      return -1;
  free = true;
  for (int e = lo[opp]; e < hi[opp]; e++)
    if (const Agent &o = ag[ord[e]]; o.s > at - 10 - o.v * 4 && o.s < at + 6 && !(o.v < .1f && o.s < at - 8)) free = false;
  return opp;
}
// What somebody does who drives and cannot go on. true: he does not drive any more.
inline bool Traffic::leave(int i) {
  Agent &a = ag[i];
  const Lane &l = gMap.lane[a.plan[0]];
  int to = -1;
  if (!l.link)
    for (int k : {l.left, l.right})
      if (k >= 0 && !geo[k].shut) to = k;
  a.hid = seen(a.p) ? 0 : (uint8_t)std::min(a.hid + 1, 99);
  if (clean(a) && (to < 0 || a.wait > 4) && a.hid > 12) return drop(a), true;
  if (a.halt != H_NONE) a.halt = H_NONE, a.haltLane = -1, a.latT = 0;
  if (to >= 0) {
    if ((tick + i) % 16 < 4 && change(i, to, -INF)) return false;
    if (a.wait > 2) a.askLane = to;  // somebody there lets him in
    // Until then he does not go on into the closed street. He stops where he still has the room to move over.
    if (const float left = l.len - 9 - a.s; a.wait < 30 && left > -8) a.want = std::min(a.want, halt(std::max(0.f, left), a.v));
    return false;
  }
  a.want = std::min(a.want, a.v > .3f ? -2.5f : 0.f);
  if (a.v > .3f) return false;  // who only creeps has stopped
  bool free;
  const int opp = wayBack(a, free);
  if (opp >= 0 && !free && a.wait < 8) return false;  // he lets them pass first, but not a whole queue
  a.st = T_LEAVE;
  a.turnTo = free ? opp : -1;
  a.gear = 1;
  a.tm = a.acc = a.v = a.latV = a.wait = 0;
  a.back_ = a.push = 0;
  return true;
}
inline void Traffic::leaving(int i, float dt) {
  Agent &a = ag[i];
  if (a.car < 0) {
    if ((tick + i) & 3) return;
    dt *= (float)(tick - a.at);
  }
  a.at = tick;
  a.age += dt;
  a.tm += dt;
  a.panic = std::max(0.f, a.panic - dt);
  a.push -= dt;
  a.hid = seen(a.p) ? 0 : (uint8_t)std::min(a.hid + 1, 99);
  if (clean(a) && a.hid > (a.car < 0 ? 8 : 30)) return drop(a);
  const float was = a.v;
  if (a.turnTo >= 0)
    turnRound(i, dt);
  else
    backOut(i, dt);
  if (!a.on || a.st != T_LEAVE) return;
  a.odo += a.v * dt;
  a.lights &= VL_HEAD;
  if (VEH[a.kind].cls != VC_BICYCLE) a.lights |= VL_LEFT | VL_RIGHT | (a.v < -.05f || a.gear < 0 ? VL_REVERSE : 0) | (fabsf(a.v) < fabsf(was) ? VL_BRAKE : 0);
  sync(i, dt);
}
// Back to driving, on this lane at s, without moving him.
inline void Traffic::setOff(Agent &a, int lane, float s) {
  vec3 p, d;
  eval(lane, s, p, d);
  a.lat = dot(a.F - p, vec3{-d.z, 0, d.x});
  a.latV = a.latT = a.v = a.acc = a.want = a.wait = a.slow = 0;
  a.plan[0] = lane;
  a.s = s;
  a.back[0] = gMap.lane[lane].link ? geo[lane].from : -1;
  a.back[1] = -1;
  a.askLane = -1;
  a.asked = a.mindT = 0;
  a.run = a.tried = false;
  a.hid = 0;
  a.lastBack = a.age;
  a.st = T_DRIVE;
  a.turnTo = -1;
  a.ticket = ++tickets;
  extend(a, 0);
}
// Can he stand at c, looking along f? pad: how far he keeps from others; less than 0: so far he may brush past other cars.
// (15 cm to the side of his own box are up to 20 where two stand askew.)
inline bool Traffic::fits(int i, vec3 c, vec3 f, float pad) const {
  const Agent &a = ag[i];
  const VehSpec &sp = VEH[a.kind];
  const vec3 was = a.T - a.dir * sp.axR;
  for (Ob q : ob) {
    if (q.who == i || q.who == 1000 + a.car || fabsf(q.p.y - c.y) >= 3 || len(flat(q.p - c)) >= 20) continue;
    if (q.who < 1000) q.p = ag[q.who].p, q.f = ag[q.who].dir;  // he may have moved already in this tick
    auto meets = [&](vec3 at, vec3 dir, float more) { return boxesMeet(at, dir, sp.half.x + more, sp.half.z + more, q.p, q.f, q.hx, q.hz); };
    const bool car = q.who < 2000 && q.hz > .5f;  // people, on two wheels too, and what stands fast are not brushed past
    const float more = car ? pad : std::max(0.f, pad), deep = car ? -.15f : -.02f;
    if (!meets(c, f, more)) continue;
    // whom he touches already he may leave, but not push, nor get deeper into him with a corner
    if (pad > 0 || len(flat(q.p - c)) < len(flat(q.p - was)) || !meets(was, a.dir, more)) return false;
    for (float e : {deep, deep - .05f})
      if (meets(c, f, e) && !meets(was, a.dir, e)) return false;
  }
  return true;
}
// Has he, driving on from `from`, looking along `was`, run into somebody who is turning round or backing out?
inline bool Traffic::bumps(int i, vec3 from, vec3 was) const {
  const Agent &a = ag[i];
  const vec3 h = VEH[a.kind].half;
  for (const Agent &o : ag) {
    if (!o.on || o.st != T_LEAVE || fabsf(o.p.y - a.p.y) >= 3 || len(flat(o.p - a.p)) >= 14) continue;
    const vec3 k = VEH[o.kind].half;
    auto meets = [&](vec3 at, vec3 dir, float mine, float his) {
      return boxesMeet(at, dir, h.x - mine, h.z - mine, o.p, o.dir, k.x - his, k.z - his);
    };
    if (meets(a.p, a.dir, .15f, 0) && !meets(from, was, .15f, 0)) return true;
    if (meets(a.p, a.dir, 0, .2f) && !meets(from, was, 0, .2f)) return true;  // the other has backed against him already: no deeper
  }
  return false;
}
// To and fro across the road, until he stands in the lane that leads back.
inline void Traffic::turnRound(int i, float dt) {
  Agent &a = ag[i];
  const VehSpec &sp = VEH[a.kind];
  const Lane &l = gMap.lane[a.plan[0]], &o = gMap.lane[a.turnTo];
  const Road &rd = gMap.road[l.road];
  const float wb = sp.axF - sp.axR;
  vec3 p, d;
  float s = 0;
  if (!nearWay(o.p, a.F, 25, p, &s)) return void(a.turnTo = -1);
  eval(a.turnTo, s, p, d);
  if (a.turnTo == a.plan[0] && dot(a.dir, d) > (a.tm < 18 ? .85f : .5f) && nearWay(l.p, a.T, 25, p, &s))  // from where he stands now backOut() goes on
    return a.s = std::min(l.len, s + wb), a.tm = a.v = 0, void(a.turnTo = -1);
  if (const float aside = fabsf(dot(a.F - p, vec3{-d.z, 0, d.x})), c = dot(a.dir, d); a.turnTo != a.plan[0] && s > .5f && s < o.len - 1) {
    bool beside = false;  // who is stuck pulls out from the kerb as soon as nobody is beside him
    for (int e = lo[a.turnTo]; e < hi[a.turnTo] && !beside; e++) {
      const Agent &x = ag[ord[e]];
      beside = x.s - rearOf(x) < s + noseOf(a) + 1 && x.s + noseOf(x) + .5f + x.v > s - rearOf(a);
    }
    if ((c > .88f && aside < 1.2f) || (a.tm > 10 && c > .6f && aside < 5 && !beside)) return setOff(a, a.turnTo, s);
  }
  if (a.tm > 40) {  // no room: back into his own lane, and out of it backwards; but who is nearly round by now goes on that way
    a.tm = 11;
    if (dot(a.dir, d) > .5f) return;
    a.tried = a.turnTo != a.plan[0];
    bool free;
    const int opp = a.tried ? a.plan[0] : wayBack(a, free);
    if (opp >= 0) a.turnTo = opp, a.tm = 0;
    return;
  }
  const vec3 rt{-d.z, 0, d.x};
  vec3 mid;
  if (!nearWay(rd.p, a.p, 40, mid)) mid = p;
  vec3 end, on;
  eval(a.turnTo, o.len, end, on);
  auto room = [&](vec3 T, vec3 f, float pad) {
    auto out = [&](vec3 at, vec3 dir) { return fabsf(dot(at - mid, rt)) + sp.half.x * fabsf(dot(dir, rt)) + sp.half.z * fabsf(dot(dir, d)) - rd.hw; };
    const vec3 c = T - f * sp.axR;
    // out on the junction there is no lane to turn into
    if (const float past = dot(T + f * wb - end, on); past > -1.5f && past > dot(a.F - end, on)) return false;
    const float o = out(c, f);
    if ((o > -.15f && pad > 0) || (o > .8f && o > out(a.T - a.dir * sp.axR, a.dir))) return false;  // who is stuck goes over the kerb with a wheel, no further
    return fits(i, c, f, pad);
  };
  const float c = dot(a.dir, d), z = a.dir.x * rt.x + a.dir.z * rt.z, off = atan2f(-z, c);  // off: how far he still has to turn, to the right
  const vec3 q = p + d * 6.f - a.F;
  const float to = c > .4f && a.gear > 0 && a.turnTo != a.plan[0] ? atan2f(-q.x * a.dir.z + q.z * a.dir.x, dot(q, a.dir))
                   : fabsf(off) > 2.6f              ? (keepLeft() ? 1.f : -1.f)
                                                    : off;
  const float lock = a.latV > 0 ? 0 : clampf(to * 1.6f, -1, 1) * sp.steer * (float)a.gear;  // latV: so many metres straight on first
  a.steer += clampf(lock - a.steer, -2.5f * dt, 2.5f * dt);
  if (a.gear < 0 && fabsf(off) < .5f && room(a.T + a.dir, a.dir, 0) && room(a.T + a.dir * 2.f, a.dir, 0)) a.gear = 1;  // nearly round: on he goes, once he can
  const float v = std::min(2.f, fabsf(a.v) + 1.5f * dt) * (float)a.gear, step = v * dt, turn = step / wb * tanf(a.steer);
  const vec3 f = norm(flat(a.dir + vec3{-a.dir.z, 0, a.dir.x} * turn)), T = a.T + a.dir * step;
  // Who stands close to somebody already may still move away. Who is stuck uses every inch, and at last he brushes past the others, or two would wait
  // for each other for ever. Never past people and what stands fast.
  const float pad = a.tm > 10 ? -.15f : a.tm < 8 && room(a.T, a.dir, .2f) ? .2f : 0;
  if (!room(T, f, pad)) {
    a.v = 0;
    if (a.tm > 8)
      for (const Ob &q : ob)
        if (q.who < 1000 && q.who != i && ag[q.who].st == T_DRIVE && len(flat(q.p - a.p)) < sp.half.x + q.hx + 1) ag[q.who].push = .8f;
    if (fabsf(lock - a.steer) > .03f) return;  // first he turns the wheel as far as it goes
    // Often it is only a corner that does not get round: he rolls a little further and tries it again from there.
    if (a.latV <= 0 && room(a.T + a.dir * (.3f * (float)a.gear), a.dir, pad))
      a.latV = 1;
    else
      a.latV = 0, a.gear = (int8_t)-a.gear;
    return;
  }
  a.latV = std::max(0.f, a.latV - fabsf(step));
  a.v = v;
  a.T = T;
  a.dir = f;
  a.F = T + f * wb;
  a.F.y = a.T.y = p.y;
  a.p = a.T - f * sp.axR;
}
// A link by which somebody can have come into this lane.
inline int Traffic::leadsTo(int lane) const {
  int best = -1, most = -1;
  for (int e : gMap.node[gMap.lane[lane].n0].in)
    for (int k : gMap.lane[e].next) {
      if (gMap.lane[k].next[0] != lane) continue;
      const int good = 2 * (cityShut.empty() || !cityShut[(size_t)e]) + (gMap.lane[k].turn == 0);  // not from a street without cars, and straight on
      if (good > most) most = good, best = k;
    }
  return best;
}
// Can somebody back across the junction on this link just now?
// bold: 1: he has waited long enough not to mind those who stand on it, nor those who can still brake, and at a red light he goes if nobody is about;
// 2: he goes as soon as the lights let him.
inline bool Traffic::quiet(int link, int bold) const {
  const Lane &l = gMap.lane[link];
  const bool lights = gMap.node[l.n0].signal;
  const bool red = lights && (gMap.light(l.n0, l.phase, clock_) != SG_GREEN || gMap.light(l.n0, l.phase, clock_ + (bold ? 3 : 5)) != SG_GREEN);
  if (red && !bold) return false;
  if (bold > 1 && !red) return true;
  for (const Clash &c : clash[link]) {
    for (int e = lo[c.o]; e < hi[c.o]; e++)
      if (!bold || red || ag[ord[e]].v > .3f) return false;
    if (const int from = geo[c.o].from; (!lights || red) && lo[from] < hi[from])
      if (const Agent &x = ag[ord[hi[from] - 1]]; x.v > .5f && gMap.lane[from].len - x.s < (bold && !red ? 3 + x.v : 25)) return false;
  }
  return true;
}
// ds < 0: so far back along the lane, the rear axle first and the front one after it.
inline void Traffic::backStep(Agent &a, float ds) const {
  const float wb = VEH[a.kind].axF - VEH[a.kind].axR;
  a.s += ds;
  a.lat -= a.lat * std::min(1.f, .15f * fabsf(ds));
  if (a.s < 0 && a.back[0] >= 0) {
    for (int k = 3; k > 0; k--) a.plan[k] = a.plan[k - 1];
    a.plan[0] = a.back[0];
    a.back[1] = -1;
    a.back[0] = gMap.lane[a.plan[0]].link ? geo[a.plan[0]].from : leadsTo(a.plan[0]);
    a.s += gMap.lane[a.plan[0]].len;
  }
  vec3 b, e, q;
  along(a, -wb, b, e);
  a.T = b + vec3{-e.z, 0, e.x} * a.lat;
  const vec3 f = a.F - a.T;
  a.dir = norm(vec3{f.x, 0, f.z});
  eval(a.plan[0], std::max(0.f, a.s), q, e);
  a.F = a.T + a.dir * wb;
  a.F.y = q.y;
  a.dir = norm(a.F - a.T);
  a.F = a.T + a.dir * wb;
  a.p = a.T - a.dir * VEH[a.kind].axR;
}
// Backwards along his lane, across the junction by which he came, and off another way.
inline void Traffic::backOut(int i, float dt) {
  Agent &a = ag[i];
  const VehSpec &sp = VEH[a.kind];
  const float wb = sp.axF - sp.axR;
  if (const Lane &l = gMap.lane[a.plan[0]]; !l.link) {
    if (!trapped(a)) return setOff(a, a.plan[0], a.s);  // it is open again
    // back in the street before, where only this lane leads nowhere else: he drives on beside it
    if (!(gMap.shut->lane[(size_t)a.plan[0]] & Closures::BARRED) && a.s < l.len - 12 && a.tm > 3)
      for (int k : {l.left, l.right})
        if (k >= 0 && !geo[k].shut) return setOff(a, a.plan[0], a.s);
  }
  if (a.back[0] < 0) a.back[0] = gMap.lane[a.plan[0]].link ? geo[a.plan[0]].from : leadsTo(a.plan[0]);
  if (gMap.lane[a.plan[0]].link)
    for (int k : gMap.lane[geo[a.plan[0]].from].next) {  // as soon as another way across the junction runs through here he takes it
      vec3 p, q, d, e;
      if (geo[k].shut || a.s > gMap.lane[k].len) continue;
      eval(a.plan[0], a.s, p, d);
      eval(k, a.s, q, e);
      if (len(p - q) < .4f && dot(a.dir, e) > .97f) return setOff(a, k, std::max(.01f, a.s));
    }
  a.wait = a.v > -.05f ? a.wait + dt : 0;
  if (a.wait > 15) a.tried = false, a.wait = 0;  // others have moved meanwhile
  if (bool free; a.v > -.05f && a.tm > 3 && ((tick + i) & 15) == 0 && gMap.shut)  // while he waits to be let out behind: can he turn round by now?
    if (const int opp = wayBack(a, free); opp >= 0 && (free || a.tm > 15)) return a.turnTo = opp, a.gear = 1, a.tm = a.v = a.latV = 0, void();
  vec3 b, e;
  along(a, -wb, b, e);
  if (a.tm <= dt * 1.5f) {
    // in a bend his rear axle is not where the lane has it, and he must not jump there
    for (int k = 0; k < 4; k++) a.s += dot(a.T - b, e), along(a, -wb, b, e);
    a.lat = dot(a.T - b, vec3{-e.z, 0, e.x});
  }
  int who = -1;
  const float room = space(a, i, -1, &who, a.tm < 5 ? .25f : .03f) - .7f, rear = a.s - rearOf(a);
  if (room < 2.5f && who >= 0 && who < 1000 && ag[who].st == T_DRIVE) ag[who].push = .8f;
  float go = room <= 0 ? 0 : std::min(4.f, sqrtf(3 * room));
  if (!gMap.lane[a.plan[0]].link && rear < 9 && rear > -.5f && a.back[0] >= 0 && !quiet(a.back[0], a.tm > 30 ? 2 : a.tm > 15 || a.wait > 5))
    go = std::min(go, sqrtf(3 * std::max(0.f, rear - .4f)));
  if (a.back[0] < 0) go = std::min(go, sqrtf(3 * std::max(0.f, a.s - wb - 1)));
  if (go < .1f && a.tm > 4 && room < .2f && who >= 0) {  // askew he does not go where his tail points: try the step itself
    Agent b = a;
    backStep(b, -.12f);
    if (fits(i, b.p, b.dir, a.tm > 10 ? -.15f : .03f)) go = .7f;
  }
  // Somebody who drives cannot get past his tail and tells him so: one of the two has to go the other way, and he has the room to.
  // (once he rolls he goes on while he is asked to: the room he leaves behind him is not for himself)
  if (a.push > 0 && (a.v > .05f || (go < .1f && a.wait > 3)) && a.s < gMap.lane[a.plan[0]].len - .5f) {
    int ahead = -1;
    if (space(a, i, 1, &ahead) > 1) {
      const float v = std::min(1.3f, std::max(0.f, a.v) + 1.5f * dt);
      Agent b = a;
      backStep(b, v * dt);
      if (fits(i, b.p, b.dir, 0)) {
        a.v = v, a.steer = 0;
        return backStep(a, v * dt);
      }
    } else if (ahead >= 0 && ahead < 1000 && ag[ahead].st == T_LEAVE)
      ag[ahead].push = std::max(ag[ahead].push, 3.f);  // who is in front backs out as well: he has to make room first, a car's length of it
  }
  a.v = -std::min(go, fabsf(std::min(a.v, 0.f)) + 1.5f * dt);
  if (Agent b = a; a.v < 0) {  // round a bend his tail swings out, into who comes past beside him
    backStep(b, a.v * dt);
    if (!fits(i, b.p, b.dir, -.15f)) {
      a.v = 0;
      if (a.wait > 2)
        for (const Ob &q : ob)
          if (q.who < 1000 && q.who != i && ag[q.who].st == T_DRIVE && len(flat(q.p - a.p)) < sp.half.x + q.hx + 1) ag[q.who].push = .8f;
    }
  }
  backStep(a, a.v * dt);
  a.steer = 0;
}
