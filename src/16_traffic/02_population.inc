// ---- who, where and how many -------------------------------------------------
// Cars per metre of lane at this hour. Midtown is slow all day and only thins out in the small hours; the theatres keep their streets busy until midnight.
inline float Traffic::density(int id) const {
  if (geo[id].shut) return 0;
  const Lane &l = gMap.lane[id];
  const Road &q = gMap.road[l.road];
  vec3 m = l.p[l.p.size() / 2];
  const int ds = districtAt(m + vec3{0, 5, 0});
  const float h = gEnv.hour;
  auto peak = [&](float at, float wide) {
    float d = fabsf(wrapPi((h - at) * PI / 12)) * 12 / PI;
    return std::max(0.f, 1 - d * d / (wide * wide));
  };
  float day = .30f + .42f * smooth(5.5f, 7.5f, h) * smooth(24.5f, 20, h) + .28f * peak(8.6f, 2.4f) + .34f * peak(17.6f, 3.2f);
  if (ds == DS_THEATER) day = std::max(day, .85f * smooth(17, 19, h) + .9f * smooth(1.8f, .3f, h));
  static const float per[] = {4.0f, 5.4f, 5.2f, 5.2f, 5.0f, 4.2f, 4.0f, 3.7f, 0, 2.0f, 3.0f, 0};
  float k = per[ds];
  if (q.kind == RK_STREET) k *= stHW(33) < q.hw ? .85f : ds == DS_HELLS || ds == DS_TURTLE ? .55f : .72f;
  if (q.kind == RK_BROADWAY) k *= 1.05f;
  if (l.spd > 16) k = std::min(k, 3.4f);
  if (tramStreet(l)) k *= .5f;  // the trams' streets carry half the cars
  return k * day * .01f * geo[id].ease * std::min(W.busy(m), 2.f);  // twice the cars is as much as the junctions can take
}
inline int Traffic::kindFor(int id) {
  const Lane &l = gMap.lane[id];
  const Road &q = gMap.road[l.road];
  const int ds = districtAt(l.p[l.p.size() / 2] + vec3{0, 5, 0});
  const float h = gEnv.hour;
  const bool night = h > 22 || h < 5.5f, work = h > 7 && h < 18, fast = l.spd > 16;
  //                          cab  sedan comp sport musc suv  limo police van truck bus sbike chop scoot bmx
  static const float city[] = {45, 17, 5, .7f, 1.8f, 7, 1.6f, 1.7f, 6.5f, 3.4f, 0, 1.4f, 1.0f, 1.4f, 2.6f},
                     hell[] = {33, 22, 9, .5f, 4, 9, .8f, 1.7f, 9, 5, 0, 1.4f, 2.0f, 1.0f, 1.6f},
                     nj[] = {3, 36, 17, 1.2f, 6, 18, .8f, 1.6f, 9, 6, 0, 1.4f, 2.2f, .6f, 0};
  const float *t = q.kind == RK_JERSEY ? nj : ds == DS_HELLS || ds == DS_PIERS || ds == DS_BRIDGE || ds == DS_TURTLE ? hell : city;
  float w[VK_N], sum = 0;
  for (int k = 0; k < VK_N; k++) w[k] = t[k];
  if (kerbLane(l) && (q.kind == RK_AVENUE || q.hw > 8) && !fast && ds != DS_JERSEY) w[VK_BUS] = night ? 3 : 11;
  w[VK_CAB] *= cityDef().cabs;
  if (night) {
    w[VK_CAB] *= 1.4f;
    w[VK_BMX] = 0;
    w[VK_TRUCK] *= 1.3f;
  }
  if (!work) w[VK_VAN] *= .5f;
  if (ds == DS_THEATER) {
    w[VK_LIMO] *= h > 17 || h < 2 ? 5.f : 2.f;
    if (h > 17) w[VK_CAB] *= 1.25f;
  }
  if (ds == DS_MIDTOWN) w[VK_LIMO] *= 2.2f;
  if (ds == DS_GARMENT && work) w[VK_VAN] *= 2, w[VK_TRUCK] *= 2;
  if (fast || q.kind == RK_BRIDGE) w[VK_BMX] = 0, w[VK_SCOOTER] = 0, w[VK_CAB] *= .7f, w[VK_SEDAN] *= 1.5f;
  if (std::string(q.name) == "EAST RIVER DR") w[VK_TRUCK] = w[VK_BUS] = 0;
  for (const Seat &s : seats())
    if (s.hero.heat > 0) w[VK_POLICE] = 0;
  for (float x : w) sum += x;
  float f = r.f() * sum;
  for (int k = 0; k < VK_N; k++)
    if ((f -= w[k]) < 0) return k;
  return VK_CAB;
}
// Could a player notice something appearing at p? Behind him, round a corner or beyond reach he could not.
inline bool Traffic::seen(vec3 p, float reach) {
  for (const Seat &s : seats())
    if (seenBy(s, p, reach)) return true;
  return false;
}
inline bool Traffic::seenBy(const Seat &s, vec3 p, float reach) {
  const vec3 eye = s.eye(), q = p + vec3{0, 1.2f, 0}, d = q - eye;
  const float L = len(d);
  if (L > reach) return false;
  if (L < 16) return true;
  float c = dot(d, flat(s.hero.look)) / (L * std::max(.05f, len(flat(s.hero.look))));
  if (s.player->lookBack) c = -c;
  if (c < .52f) return false;
  return W.clear(eye, q);
}
// Puts a new driver on a lane. open: even where the player can see it, for filling the streets at the start.
inline bool Traffic::put(int id, float s, bool open) {
  const int kind = kindFor(id);
  const VehSpec &sp = VEH[kind];
  const Lane &l = gMap.lane[id];
  const float back = sp.axF + sp.half.x;
  if (s < back + 2 || s > l.len - sp.half.x - 3) return false;
  vec3 p, d;
  eval(id, s - sp.axF, p, d);
  const vec3 rt{-d.z, 0, d.x};
  const float D = fromSeats(p);
  if (D < (open ? 13.f : 30.f)) return false;
  auto hits = [&](vec3 q, float hx, float hz) {
    vec3 e = q - p;
    return fabsf(e.y) < 4 && fabsf(dot(e, d)) < sp.half.x + hx + 2.2f && fabsf(dot(e, rt)) < sp.half.z + hz + .35f;
  };
  int slot_ = -1;
  for (int i = 0; i < agents(); i++) {
    const Agent &o = ag[i];
    if (!o.on) {
      if (slot_ < 0) slot_ = i;
      continue;
    }
    if (hits(o.p, VEH[o.kind].half.x, VEH[o.kind].half.z)) return false;
  }
  if (slot_ < 0) return false;
  for (auto &c : cars.v)
    if (c.on && c.mode != VM_RAIL && hits(c.p, c.s().half.x, c.s().half.z)) return false;
  if (blocked(p + d * 6.f, d, sp.half.x + 7, sp.half.z + .2f)) return false;  // with room to stop
  if (!open && D < SIGHT && seen(p, SIGHT)) return false;
  float go = l.spd * .75f;
  go = std::min(go, sqrtf(3.2f * std::max(0.f, l.len - s - 5)));
  for (int e = lo[id]; e < hi[id]; e++) {
    const Agent &o = ag[ord[e]];
    const float f = o.s - rearOf(o) - s - (sp.half.x - sp.axF), b = s - back - o.s - noseOf(o);
    if (o.s > s) {
      go = std::min(go, sqrtf(o.v * o.v + 3.2f * std::max(0.f, f - 2.5f)));
      break;
    }
    if (b < 3 + o.v * 1.1f + std::max(0.f, o.v * o.v - go * go) / 5) return false;
  }
  Agent &a = ag[slot_];
  a = Agent();
  a.on = true;
  a.kind = (uint8_t)kind;
  a.gen = ++cars.gens;
  a.col = cars.paintFor(kind);
  a.drv = kind == VK_POLICE ? DR_COP : DR_CIVIL;
  a.at = tick;
  a.plan[0] = id;
  a.s = s;
  extend(a, 0);
  a.rude = kind == VK_CAB ? r.r(.35f, 1) : kind == VK_LIMO || kind == VK_BUS ? r.r(0, .4f) : r.r(0, .8f);
  a.pace = r.r(.84f, 1.08f) + a.rude * .10f;
  a.head = lerp(1.45f, .75f, a.rude) * r.r(.9f, 1.1f);
  a.s0 = lerp(2.7f, 1.4f, a.rude);
  a.A = lerp(1.9f, 2.9f, a.rude);
  a.off = r.r(.75f, 1.9f);
  a.vacant = kind == VK_CAB && r.chance(gEnv.hour > 16 && gEnv.hour < 19 ? .15f : .45f);
  if (kind == VK_BUS || kind == VK_TRUCK) a.A = 1.15f, a.pace *= .84f, a.s0 += .5f;
  if (kind == VK_BMX) a.pace = r.r(6.5f, 8.2f) / l.spd, a.A = 1.4f, a.head = .5f, a.s0 = 1;
  if (kind == VK_SCOOTER) a.pace = std::min(a.pace, 11 / l.spd);
  if (kind == VK_SPORTBIKE || kind == VK_CHOPPER) a.A = 3.6f, a.head = .7f, a.pace += .15f;
  if (sp.cls != VC_CAR) a.s0 = 1.2f;
  a.v = std::min(go, l.spd * a.pace);
  a.odo = r.r(0, 50);
  a.mindT = r.f();
  stand(a);
  return true;
}
// Axles on the path, the body between them. Used when a car first appears or comes back to its lane from nowhere.
inline void Traffic::stand(Agent &a) {
  const VehSpec &sp = VEH[a.kind];
  vec3 d, e;
  along(a, 0, a.F, d);
  a.F += vec3{-d.z, 0, d.x} * a.lat;
  along(a, sp.axR - sp.axF, a.T, e);
  a.T += vec3{-e.z, 0, e.x} * a.lat;
  a.dir = norm(a.F - a.T);
  a.T = a.F - a.dir * (sp.axF - sp.axR);
  a.p = a.T - a.dir * sp.axR;
}
inline void Traffic::drop(Agent &a) {
  if (a.car >= 0 && slot[a.car] == a.gen && cars.v[a.car].on && cars.v[a.car].gen == a.gen) cars.remove(a.car);
  if (a.car >= 0) slot[a.car] = 0;
  a.on = false;
  a.car = -1;
}
inline void Traffic::release(int car) {
  for (auto &a : ag)
    if (a.on && a.car == car) {
      slot[car] = 0;
      a.on = false;
      a.car = -1;
      Vehicle &c = cars.v[car];
      if (c.mode == VM_RAIL) c.mode = VM_SIM;
      c.lane = -1;
      c.in = VehCtl();
    }
}
inline void Traffic::sweep(vec3 p, float R) {
  for (auto &a : ag)
    if (a.on && len(a.p - p) < R) drop(a);
}

// One of several players has been moved. The others keep their traffic; here it is thickened at once, without queues at the lights.
inline void Traffic::settle(const Seat &s) {
  coverage(true);
  sort();
  for (auto &q : act) {
    const Lane &l = gMap.lane[q.lane];
    if (len(flat(l.p[l.p.size() / 2] - s.hero.p)) > SIGHT) continue;
    const float n = q.want * ease * l.len - (hi[q.lane] - lo[q.lane]);
    int k = (int)n + (r.f() < n - (int)n);
    while (k-- > 0) {
      const float at = r.r(4, l.len - 4);
      const vec3 p = gMap.at(q.lane, at);
      bool room = true;  // whatever a job or a player has just put there is not in the lists yet
      for (const Vehicle &c : cars.v) room &= !c.on || !(c.mission || isPlayer(c.driver)) || len(c.p - p) > 12;
      if (room) put(q.lane, at, true);
    }
  }
}
inline void Traffic::relay() {
  auto needed = [](int k) {  // somebody sits in it or gets in, or a job needs it
    return cars.v[k].mission || Player::anyone(k);
  };
  for (auto &a : ag)
    if (a.on) a.car >= 0 && needed(a.car) ? release(a.car) : drop(a);
  for (const Spot &o : spot)
    if (o.car >= 0 && slot[o.car] && cars.v[o.car].on && !needed(o.car)) cars.remove(o.car);
  std::fill(slot, slot + VEH_MAX, 0u);
  for (Vehicle &c : cars.v) c.lane = -1;
  spot.clear(), near_.clear(), asks.clear(), stray.clear(), touched.clear(), ord.clear(), act.clear(), narrow.clear(), barred.clear();
  fixedWas.clear(), bars.clear(), cityShut.clear();  // what a level closes is looked for again, on the new lanes
  std::atomic_store(&gMap.shut, std::shared_ptr<const Closures>());
  init();
  fixedAt = -1;
  reset();
}
inline bool Traffic::respot() {
  if (!ready || !cellLand()) return false;
  std::vector<Spot> now;
  const auto stopped = stops;
  now.swap(spot);
  melKerbs();
  now.swap(spot);
  stops = stopped;
  if (std::equal(now.begin(), now.end(), spot.begin(), spot.end(), [](const Spot &a, const Spot &b) { return a.kind == b.kind && a.p.x == b.p.x && a.p.z == b.p.z; }))
    return false;
  relay();
  return true;
}
// The player has been moved: start again around the new place, with queues at the lights as if it had always been there.
inline void Traffic::reset() {
  if (gLevel.on) placed();
  for (auto &a : ag)
    if (a.on) {
      if (a.car >= 0 && a.car == gSeat->hero.veh)
        slot[a.car] = 0, a.on = false;
      else
        drop(a);
    }
  for (auto &o : spot)
    if (o.car >= 0) {
      Vehicle &v = cars.v[o.car];
      if (v.on && slot[o.car] && o.car != gSeat->hero.veh) cars.remove(o.car);
      slot[o.car] = 0;
      o.car = -1;
    }
  for (Round &q : round) q.mid = q.spotMid = {1e6f, 0, 0};
  act.clear();
  jam = 0;
  coverage();
  for (int pass = 0; pass < 3; pass++)
    for (auto &q : act) {
      const float L = gMap.lane[q.lane].len, n = q.want * ease * L / 3;
      int k = (int)n + (r.f() < n - (int)n);
      while (k-- > 0) put(q.lane, r.r(4, L - 4), true);
    }
  const float dt = .1f;
  for (int k = 170; k-- > 0;) {
    clock_ = gTime - k * dt;
    sort();
    obstacles();
    for (int i = 0; i < AG; i++)
      if (ag[i].on) {
        think(i);
        move(i, dt);
        if ((k + i) % 3 == 0) ponder(i, .3f);
      }
  }
  clock_ = gTime;
  for (auto &a : ag) {
    a.at = tick;
    a.wait = std::min(a.wait, 3.f);
  }
}
// The lanes in reach and how many cars each should carry. The road a player is on, and what he can look along, gets its full share.
inline void Traffic::coverage(bool now) {
  now |= actT <= 0;
  for (const Seat &s : seats()) now |= !(len(flat(s.hero.p - round[s.no()].mid)) < 18);
  if (!now) return;
  actT = 6;
  act.clear();
  float sum = 0;
  static std::vector<int> at;  // where in act a lane is, if it is there
  at.assign(gMap.lane.size(), -1);
  for (const Seat &s : seats()) {
    const vec3 c = round[s.no()].mid = s.hero.p;
    std::vector<int> ln;
    gMap.around(c, SIGHT + 20, ln);
    for (int id : ln) {
      const Lane &l = gMap.lane[id];
      vec3 a = l.p[0], b = l.p.back();
      float d = INF;
      for (auto &q : l.p) d = std::min(d, len(flat(q - c)));
      if (d > SIGHT + 20 || l.len < 16) continue;
      const bool sight = fabsf(cross(norm(flat(b - a)), flat(c - a)).y) < 24 || d < 100;
      float w = density(id) * (sight ? 1.f : .5f);
      if (thin >> s.no() & 1) w *= .2f;
      if (int &k = at[id]; k < 0) {
        k = (int)act.size();
        act.push_back({id, w});
        sum += w * l.len;
      } else if (w > act[k].want) {
        sum += (w - act[k].want) * l.len;
        act[k].want = w;
      }
    }
  }
  const float most = agents() * .9f;
  if (sum > most)
    for (auto &q : act) q.want *= most / sum;
}
inline void Traffic::refill() {
  // jam: share of drivers who have been standing for long without a red light. The more it is, the fewer come and the sooner those out of sight leave, so that
  // a full junction clears again. Every lane has its own share, but lanes that a green light has just emptied would draw in more and more cars, so there is a
  // limit for all of them together too. A chase empties the streets: people hear it coming
  coverage();
  if (act.empty()) return;
  float hunt = 9;  // stars of whoever has the fewest: a chase empties the streets only when everybody is in it
  for (const Seat &s : seats()) hunt = std::min(hunt, s.hero.heat);
  const float few = ease * (1 - .6f * sat(jam * 8 - .1f)) * (hunt > 2 ? .38f : hunt > 1 ? .55f : 1.f),
      soon = 1 + 2.5f * sat(jam * 8 - .1f);
  float all = 0;
  for (auto &q : act) all += q.want * gMap.lane[q.lane].len;
  all = (all * 1.2f + 60) * few;
  for (int k = 0; k < 4 * gTaken && ord.size() < all; k++) {
    const Act &q = act[r.i((int)act.size())];
    const float L = gMap.lane[q.lane].len, n = (float)(hi[q.lane] - lo[q.lane]);
    if (n + r.f() > q.want * L * few) continue;
    float held = 0;
    for (int e = lo[q.lane]; e < hi[q.lane]; e++) held += ag[ord[e]].wait;
    if (held > 5 * n && n > 1) continue;
    if (put(q.lane, r.r(4, L - 4), false)) {
      sort();
      break;
    }
  }
  Agent &a = ag[tick % agents()];
  if (!a.on || a.st != T_DRIVE) return;
  const float d = fromSeats(a.p);
  const bool clean = a.car < 0 || (!cars.v[a.car].mission && !cars.v[a.car].stolen);
  if (!clean) return;
  const float w = a.wait * soon;
  jam += ((a.wait > 12) - jam) * .0015f;
  if (!fixed.empty() && d > 25 && w > 20 && !seen(a.p)) return drop(a);  // things in the road make for tight corners that not everybody gets out of
  if (d > GONE || (d > (hunt > 1 ? 60 : 110) && ord.size() > all * 1.06f && !seen(a.p)) || (d > 120 && w > 10 && !seen(a.p)) ||
      (d > 60 && a.slow > 48 && !seen(a.p)) || (d > 90 && w > 22 && !seen(a.p)) || (d > 45 && w > 45 && !seen(a.p)) ||
      (d > 170 && gMap.lane[a.plan[0]].link == false && hi[a.plan[0]] - lo[a.plan[0]] > 3 + 26 * gMap.lane[a.plan[0]].len * .01f && !seen(a.p)))
    drop(a);
}

