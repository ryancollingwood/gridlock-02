// ---- trams on the move ---------------------------------------------------------
inline void Trams::init() {
  ready = true;
  for (const Tram &q : t) W.remove(q.sol);
  t.clear();
  const auto &all = tramLines();
  if (all.empty()) return;
  for (int l = 0; l < (int)all.size(); l++) {
    const int n = l ? 2 : 4;
    for (int i = 0; i < n; i++) {  // evenly spread over both ways
      Tram q;
      const float L = all[l].run[0].len, s = 2 * L * (i + .3f + .17f * l) / n;
      q.line = l;
      q.run = s >= L;
      q.s = clampf(s - (q.run ? L : 0), 50, L - 55);
      for (auto &j : all[l].run[q.run].node)
        if (q.s + TRAM_L > j.line && q.s + TRAM_L < j.out) q.s = j.line - TRAM_L - 1;
      const auto &st = all[l].run[q.run].stop;
      while (q.stop + 1 < st.size() && st[q.stop].s < q.s + TRAM_L) q.stop++;
      q.back = q.run;
      t.push_back(q);
    }
  }
  for (auto &q : t) place(q);
  meet.assign(gMap.lane.size(), {});
  for (int id = 0; id < (int)gMap.lane.size(); id++) {
    const Lane &k = gMap.lane[id];
    if (!k.link) continue;
    for (int l = 0; l < (int)all.size(); l++)
      for (int w = 0; w < 2; w++) {
        const TramRun &r = all[l].run[w];
        Meet m{l, w, 1e9f, -1e9f, 1e9f};
        for (float a = 0; a <= k.len; a += 1) {
          const vec3 p = gMap.at(id, a);
          for (size_t i = 0; i < r.p.size(); i++)
            if (dot(flat(r.p[i] - p), flat(r.p[i] - p)) < 2.5f * 2.5f && fabsf(r.p[i].y - p.y) < 3) {
              m.s0 = std::min(m.s0, i * TramRun::STEP);
              m.s1 = std::max(m.s1, i * TramRun::STEP);
              m.a0 = std::min(m.a0, a);
            }
        }
        if (m.s1 >= m.s0) meet[id].push_back(m);
      }
  }
}
// Puts the body on its two bogies, and its solid with it.
inline void Trams::place(Tram &q) {
  const TramRun &r = tramLines()[q.line].run[q.run];
  const vec3 a = r.at(q.s - 3.5f), b = r.at(q.s + 3.5f), d = b - a;
  q.p = (a + b) * .5f;
  q.f = norm(flat(d));
  const vec3 h = q.back ? -d : d;
  q.yaw = atan2f(h.z, h.x);
  q.pitch = atan2f(h.y, len(flat(h)));
  const Solid s = makeSolid(SOL_BOX, q.p, {TRAM_L, 0, TRAM_W}, q.yaw, q.p.y + .12f, q.p.y + ROOF, q.p.y + ROOF, SF_METAL);
  if (q.sol < 0)
    q.sol = W.add(s);
  else
    W.shift(q.sol, s);
}
// How far the track is free in front of the bumper, and how fast what is there moves away.
inline float Trams::ahead(Tram &q, float reach, float &vl) const {
  const TramRun &r = tramLines()[q.line].run[q.run];
  const float nose = q.s + TRAM_L;
  float best = 1e9f;
  q.foe = -1;
  vl = 0;
  auto look = [&](vec3 p, vec3 f, vec3 v, float hx, float hz, int who) {
    const vec3 c = p - q.p;
    if (c.x * c.x + c.z * c.z > (reach + hx + TRAM_L) * (reach + hx + TRAM_L) || fabsf(c.y) > 8) return;
    const int n = std::max(1, std::min(6, (int)(hx / hz + .6f)));
    for (int k = 0; k < n; k++) {
      const vec3 at = n == 1 ? p : p + f * ((hx - hz) * (2.f * k / (n - 1) - 1));
      float s = q.s + dot(at - q.p, q.f);  // the tracks hardly bend: twice is near enough
      vec3 w, e;
      for (int i = 0; i < 2; i++) {
        s = clampf(s, 0, r.len);
        w = r.at(s);
        e = norm(flat(r.at(s + 2) - r.at(s - 2)));
        s += dot(flat(at - w), e);
      }
      if (fabsf(at.y - w.y) > 2.5f) continue;
      const float d = s - hz - nose, z = -(at.x - w.x) * e.z + (at.z - w.z) * e.x, side = -v.x * e.z + v.z * e.x, edge = TRAM_W + hz + .22f;
      if (s < q.s + TRAM_L * .7f || d > reach) continue;
      const float when = std::max(0.f, d) / std::max(q.v, 1.f), then = z + side * when;
      if (fabsf(z) > edge && !(z * side < 0 && fabsf(side) > .8f && (z * then < 0 || fabsf(then) < edge) && (fabsf(z) - edge) / fabsf(side) < std::min(when + .4f, 1.6f)))
        continue;  // beside the track, and not about to run in front of it
      if (fabsf(z) < edge && z * side > 0 && fabsf(side) > 1.5f && (edge - fabsf(z)) / fabsf(side) < when * .7f) continue;  // gone by then
      if (d < best) best = std::max(0.f, d), vl = std::max(0.f, dot(v, e)), q.foe = who;
    }
  };
  const float R = reach + 14;
  const vec3 m = q.p;
  const auto &tr = traffic;
  if (!tr.ob.empty()) {
    const int x0 = (int)floorf((m.x - R) / 20), x1 = (int)floorf((m.x + R) / 20), z0 = (int)floorf((m.z - R) / 20), z1 = (int)floorf((m.z + R) / 20);
    for (int x = x0; x <= x1; x++)
      for (int z = z0; z <= z1; z++)
        for (int i = tr.cell[(x & 31) * 32 + (z & 31)]; i >= 0; i = tr.ob[i].next)
          if (const Traffic::Ob &o = tr.ob[i]; !Traffic::isTram(o.who) && (int)floorf(o.p.x / 20) == x && (int)floorf(o.p.z / 20) == z) look(o.p, o.f, o.v, o.hx, o.hz, o.who);
  }
  for (size_t i = 0; i < t.size(); i++)
    if (&t[i] != &q) look(t[i].p, t[i].f, t[i].f * t[i].v, TRAM_L, TRAM_W, Traffic::TRAM + (int)i);
  return best;
}
// Whoever is run into. The tram feels nothing of it.
inline void Trams::strike(Tram &q, float dt) {
  for (float &k : q.quiet) k = std::max(0.f, k - dt);
  float far2 = 1e9f;
  for (const Seat &s : seats()) {
    const float dx = q.p.x - s.hero.p.x, dz = q.p.z - s.hero.p.z;
    far2 = std::min(far2, dx * dx + dz * dz);
  }
  if (far2 > 200 * 200) return;
  auto depth = [&](vec3 p, float r, vec3 &n) {  // into the body, seen from the end that is in front
    const vec3 d = p - q.p;
    const float x = dot(d, q.f), z = -d.x * q.f.z + d.z * q.f.x;
    n = norm(q.f + vec3{-q.f.z, 0, q.f.x} * (z / TRAM_W * .5f));
    return p.y < q.p.y + ROOF - .3f && p.y > q.p.y - 2 && x > TRAM_L - 1.5f && x < TRAM_L + r + q.v * dt * 2 && fabsf(z) < TRAM_W + r * .7f;
  };
  vec3 n;
  if (q.v > 1.2f) {
    for (Seat &s : seats()) {
      const Turn turn(s);
      float &quiet = q.quiet[NPC_ALL + s.no()];
      const bool walks = (gSeat->hero.mode == PM_FOOT || gSeat->hero.mode == PM_BOARD || gSeat->hero.mode == PM_ENTER) && !gSeat->hero.dead;
      if (walks && quiet <= 0 && depth(gSeat->hero.p, .34f, n)) {
        const float close = dot(q.f * q.v - gSeat->hero.v, q.f);
        if (close > 2.6f) {
          quiet = 1;
          gSeat->hero.hurt(std::max(0.f, close - 3) * .045f);
          gEvents.push(EV_PED_HIT, gSeat->hero.p + vec3{0, .9f, 0}, close, gSeat->ped(), DR_CIVIL);
          snd.play(SX_CRASH, .45f, 0, .9f);
          gSeat->player->shake = std::max(gSeat->player->shake, sat(close / 10));
          gSeat->player->thrown(n * (q.v * 1.1f + 1.2f) + vec3{0, 1.2f + q.v * .15f, 0}, cross(n, vec3{0, 1, 0}) * -(.8f + q.v * .2f));
        }
      }
    }
    if (gPast.count)
      for (int i = 0; i < NPC_ALL; i++) {
        const NpcS &o = gPast.now.npc[i];
        if (o.id < 0 || q.quiet[i] > 0 || o.pose == PK_RAGDOLL || o.pose == PK_FALLEN || o.pose == PK_DRIVE || o.pose == PK_ENTER || !depth(o.p, .3f, n)) continue;
        q.quiet[i] = 1.5f;
        if (q.v > 2.4f) {
          life.hit(i, o.p + vec3{0, .8f, 0}, n * (q.v + 1) + vec3{0, 1.2f + q.v * .13f, 0}, sat((q.v - 4) / 13));
          noiseAt(SX_THUD, o.p, .25f + .6f * sat(q.v / 14), .8f);
        }
      }
  }
  // a car on the track wakes up when it is touched, and physics does the rest
  if (q.v > .05f)
    for (auto &c : cars.v)
      if (c.on && c.mode != VM_SIM && fabsf(c.p.x - q.p.x) < 14 && fabsf(c.p.z - q.p.z) < 14 && fabsf(c.p.y - q.p.y) < 3) {
        const vec3 h = c.s().half, d = c.p - q.p, cf = norm(flat(c.fwd()));
        const float cx = fabsf(dot(cf, q.f)), cz = sqrtf(std::max(0.f, 1 - cx * cx)), x = dot(d, q.f), z = -d.x * q.f.z + d.z * q.f.x;
        if (fabsf(z) > TRAM_W + h.z * cx + h.x * cz - .06f || x < TRAM_L * .6f || x > TRAM_L + h.x * cx + h.z * cz) continue;
        if (c.mode == VM_RAIL) {
          c.lane = -1;
          c.in = VehCtl();
          c.in.brk = 1;
        }
        c.mode = VM_SIM;
        c.idle = 0;
      }
}
inline void Trams::step(float dt) {
  if (!ready) init();
  if (t.empty()) return;
  const auto &all = tramLines();
  for (Tram &q : t) {
    const TramRun &r = all[q.line].run[q.run];
    const float nose = q.s + TRAM_L, reach = 16 + q.v * 4.5f, clearOf = TramRun::STAND + TramRun::CROSS + 4;
    float want = GO, free_ = 1e9f, vl;  // free_: metres to where it has to stand still
    q.bell -= dt;
    // the next stop
    const TramRun::Stop &st = r.stop[q.stop];
    if (q.dwell > 0) {
      q.v = 0;
      q.dwell -= dt;
      const float to = q.dwell > 1.6f ? 1.f : 0.f;
      const float was = q.door;
      q.door = clampf(q.door + (to > q.door ? dt : -dt) / 1.1f, 0, 1);
      if ((was == 0) != (q.door == 0) || (was == 1 && q.door < 1)) noiseAt(SX_DOOR, q.p + vec3{0, 1.4f, 0}, .3f, .7f);
      if (q.dwell > 0) continue;
      q.door = 0;
      if (st.end) {  // the driver has walked to the other end
        q.run ^= 1;
        q.back = !q.back;
        q.s = r.len - q.s;
        q.stop = 0;
        place(q);
      } else
        q.stop++;
      q.bell = 0;
      noiseAt(SX_BELL, q.p + vec3{0, 2.5f, 0}, .5f, .52f);
      continue;
    }
    if (power) free_ = st.s - nose;
    // the junctions
    for (const TramRun::Node &j : r.node) {
      const float d = j.line - nose;
      if (d < -.4f) continue;
      if (d > 40) break;
      const Signal light = gMap.light(j.id, j.phase, gTime);
      const float need = q.v * q.v / (2 * std::max(.1f, d));
      if (light == SG_RED ? need < HARD : light == SG_YELLOW && need < SLOW * 1.3f) q.go = false;
      if (d > q.v * q.v / (2 * SLOW) + 4) {
        free_ = std::min(free_, d);
        break;
      }
      if (light == SG_GREEN && power) q.go = gMap.light(j.id, j.phase, gTime + (j.out - nose) / 7.5f - 3) != SG_RED;  // time enough to get over
      for (auto &o : t)
        if (o.line != q.line && dot(flat(o.p - gMap.node[j.id].p), flat(o.p - gMap.node[j.id].p)) < 13 * 13) q.go = q.go && need > HARD;
      if (q.go) {
        float v2;
        if (const float room = ahead(q, j.out - nose + 6, v2); room < j.out - nose && v2 < 2 && q.foe >= 0 && !Traffic::isPerson(q.foe) && need < SLOW * 2) q.go = false;
      }
      if (!q.go) free_ = std::min(free_, d);
      break;
    }
    // the end of the line has to be free, crossover and all
    if (const float hold = r.len - clearOf; nose < hold + .5f)
      for (auto &o : t)
        if (&o != &q && o.line == q.line && ((o.run == q.run && o.s > hold) || (o.run != q.run && o.s - TRAM_L < clearOf))) free_ = std::min(free_, hold - nose);
    if (!power) {
      bool in = false;
      for (const TramRun::Node &j : r.node) in |= nose > j.line + .4f && nose < j.out;
      if (!in) want = -.9f;
    }
    // whatever stands or walks on the track
    const float gap = ahead(q, reach, vl);
    bool shove = false;
    if (Traffic::isCar(q.foe) && q.v < 1.5f && gap < 3 && power) {
      q.blocked += dt;
      shove = q.blocked > 14 && cars.v[q.foe - 1000].driver == DR_NONE;  // left standing there: eased aside
    } else if (gap > 5)
      q.blocked = 0;
    float top = TOP;
    if (nose < clearOf + 2 * TRAM_L || nose > r.len - clearOf) top = 5;
    if (shove) top = 1.1f;
    auto rest = [&](float d, float keep) {  // brakes in time to come to rest after d metres
      d -= keep;
      if (d < .05f) return q.v > 0 ? -HARD : 0.f;
      const float need = q.v * q.v / (2 * d);
      return need > SLOW * .85f ? -std::min(need * 1.05f, HARD * 1.6f) : d < 1.2f && q.v > d * .9f ? -SLOW : GO;
    };
    want = std::min(want, rest(free_, 0));
    if (gap < 1e8f && !shove) {
      const float a = rest(gap + vl * vl / (2 * SLOW), 1.6f);
      if (a < want) want = a;
      if (gap < 1.7f && q.v < .3f && vl < .3f) want = std::min(want, 0.f), q.v = 0;
    }
    if (q.v > top) want = std::min(want, -SLOW * .8f);
    if (gap < 14 && (q.v > 1 || q.blocked > 2) && q.foe != -1 && !Traffic::isTram(q.foe) && !Traffic::isFixed(q.foe) && q.bell < 0 && vl < 3) {
      q.bell = q.blocked > 2 ? 5.f : 2.2f;
      noiseAt(SX_BELL, q.p + vec3{0, 2.5f, 0}, .75f, .52f);
      if (q.v > 2) gEvents.push(EV_HORN, q.p + q.f * (TRAM_L + 4), 1, -1, DR_CIVIL);
    }
    q.brake = want < -.3f || q.v < .1f;
    q.v = clampf(q.v + want * dt, 0, top + 1);
    if (want < 0 && q.v < .04f) q.v = 0;
    if (power && st.s - nose < .35f && q.v < .25f) {
      q.v = 0;
      q.dwell = st.end ? 16 : 9 + (float)((q.stop * 5 + q.line * 3) % 5);
      noiseAt(SX_AIRBRAKE, q.p, .25f, 1.2f);
      continue;
    }
    if (q.v > 0) {
      q.s = std::min(q.s + q.v * dt, r.len - TRAM_L);
      if ((q.joint -= q.v * dt) < 0) {  // the wheels over the joints of the rails
        q.joint = 13;
        if (q.v > 2) noiseAt(SX_JOINT, q.p, .30f + .035f * q.v, .55f + .02f * q.v);
      }
      place(q);
    }
    strike(q, dt);
  }
}
inline void Trams::write(Snap &s) const {
  for (int i = 0; i < TRAM_N; i++) {
    TramS &o = s.tram[i];
    if (i >= (int)t.size()) continue;
    const Tram &q = t[i];
    o.on = true;
    o.p = q.p;
    o.yaw = q.yaw;
    o.pitch = q.pitch;
    o.v = q.v;
    o.door = q.door;
    o.line = (int8_t)q.line;
    o.back = q.back;
    o.brake = q.brake;
    o.dark = !power && q.v < .1f;
  }
}
