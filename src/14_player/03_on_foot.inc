  // ---- moving about on foot ----
  void fall() {
    ground = false;
    airT = 0;
    airTop = gSeat->hero.p.y;
    plat = -1;
    go(A_AIR, 0, .18f);
  }
  void landed(float imp) {
    ground = true;
    vy = 0;
    shake = std::max(shake, sat((imp - 5) / 10) * .4f);
    float sp = len(hv);
    if (imp > 3) snd.play(SX_LAND, .25f + .05f * imp, 0, .8f);
    if (imp > 10.2f) {
      gSeat->hero.hurt((imp - 9.2f) * .085f);
      snd.play(SX_BAIL, .8f);
      thrown(hv * .6f + vec3{0, -1.5f, 0});
      return;
    }
    if (imp > 6.4f && sp > 2.2f) {
      go(A_ROLL, CL_ROLL.len(), .10f);
      return;
    }
    if (imp > 7.6f) gSeat->hero.hurt(.04f);
    if (imp > 6) {
      go(A_LAND, CL_LAND.len() + .1f, .06f);
      return;
    }
    dip = std::max(dip, sat((imp - 1.5f) / 5));
    go(A_MOVE, 0, .09f);  // dip: his knees give after a small hop, and he keeps his speed
  }
  // Vehicles push him about, and knock him down when they come fast enough. Returns true when he went flying.
  bool meetCars() {
    for (auto &c : cars.v) {
      if (!carNear(c, gSeat->hero.p, .6f) || (c.id == ignoreCar && ignoreT > 0) || c.id == plat || c.id == target) continue;
      for (float h : {.32f, .85f, 1.4f}) {
        vec3 at = gSeat->hero.p + vec3{0, h, 0}, n;
        float d = carBall(c, at, .28f, n);
        if (d <= 0) continue;
        vec3 l = c.local(at);
        if (c.up().y > .8f && c.at({l.x, bodyTop(c.kind, clampf(l.x, -c.s().half.x, c.s().half.x)), l.z}).y < gSeat->hero.p.y + .42f) continue;
        vec3 f = flat(n);
        if (len(f) < .2f) f = flat(gSeat->hero.p - c.p);
        f = norm(f);
        vec3 cv = carVel(c, at);
        float close = dot(cv - gSeat->hero.v, f), own = dot(cv, f);
        if (close > 3.4f && own > 2.4f) {
          bool two = c.s().cls != VC_CAR;
          gSeat->hero.hurt(std::max(0.f, close - 4) * (two ? .018f : .030f));
          gEvents.push(EV_PED_HIT, at, close, gSeat->ped(), c.driver);
          shake = std::max(shake, sat(close / 12));
          vec3 v = f * (own * 1.05f) + flat(cv) * .25f + vec3{0, 1.2f + own * .16f, 0};
          vec3 sp = cross(f, vec3{0, 1, 0}) * -(.8f + own * .22f);
          thrown(v, sp);
          snd.play(SX_CRASH, .4f, 0, 1.2f);
          return true;
        }
        {
          vec3 q = gSeat->hero.p + f * std::min(d, .07f), z;
          W.collide(q, .29f, .43f, 1.62f, z);
          gSeat->hero.p = q;
        }
        float in = dot(hv, f);
        if (in < 0) hv -= f * in;
      }
    }
    return false;
  }
  // The side of a bridge that is too low to walk or swim under stops him as a wall does: he goes on along it. Whoever is under it already may leave.
  void keepOut(vec3 &p, vec3 from, float step, float height) {
    if (!W.lowDeck(p, step, height) || W.lowDeck(from, step, height)) return;
    for (vec3 q : {vec3{p.x, p.y, from.z}, vec3{from.x, p.y, p.z}})
      if (!W.lowDeck(q, step, height)) {
        (q.z == from.z ? hv.z : hv.x) = 0;
        p = q;
        return;
      }
    p.x = from.x, p.z = from.z;
    hv = {0, 0, 0};
  }
  void walkOn(float dt) {  // one step of the body through the world: walls, floors, kerbs, drops
    kickCones(gSeat->hero.p, hv, gSeat->driver());
    vec3 p0 = gSeat->hero.p, p = p0 + hv * dt, n;
    if (plat >= 0) {
      Vehicle &c = cars.v[plat];
      if (!c.on || c.gen != platGen || c.up().y < .75f)
        plat = -1;
      else {
        vec3 q = c.at(platP), d = q - gSeat->hero.p;
        p += flat(d);
        p0.y = gSeat->hero.p.y = q.y;
      }
    }
    if (ground)
      if (const Trams::Tram *t = trams.under(gSeat->hero.p)) p += t->f * (t->v * dt);  // the roof of a tram takes him along
    const float step = ground ? .43f : .22f;
    const vec3 want = hv;
    for (int i = 0; i < 2; i++)
      if (W.collide(p, .29f, step, 1.62f, n)) {
        float vn = dot(hv, n);
        if (vn < 0) hv -= n * vn;
      }
    if (!ground || len(want) < .4f || len(flat(p0 - heldP)) > .06f) {
      heldP = p0;
      heldT = 0;
    } else
      heldT += dt;
    if ((poleT -= dt) <= 0) {
      poleS = 0;
      if (heldT > .2f) poleT = .9f;
    }  // a parked car may push him back against the pole: then he keeps to the side he picked
    if (ground && len(want) > .08f && (poleT > 0 || len(flat(p - p0)) < .3f * len(want) * dt))
      for (int i : W.list(p, .6f)) {  // held up by a pole: round it on the side with room
        const Solid &o = W.sol[i];
        if (std::max(o.hx, o.hz) > .3f || o.over(0, 0) < p.y + step) continue;
        vec3 c{o.cx, p.y, o.cz}, w = norm(want), t{-w.z, 0, w.x}, z;
        if (poleT > 0 && dot(c - p, w) < 0) continue;
        if (poleS)
          t = t * poleS;
        else {
          if (dot(p - c, t) < 0) t = -t;
          if (!roomAt(c + t * (.34f + std::max(o.hx, o.hz)))) t = -t;
          if (poleT > 0) poleS = t.x * -w.z + t.z * w.x;
        }
        vec3 a = norm(p - c), b{-a.z, 0, a.x};
        if (dot(b, t) < 0) b = -b;
        p = p0 + b * (1.9f * dt);
        W.collide(p, .29f, step, 1.62f, z);
        hv = want;
        break;
      }
    if (!ground) {
      vec3 q = p, z;
      if (W.collide(q, .2f, step, 1.62f, z) && len(q - p) > .06f)
        for (int k = 0; k < 9; k++) {  // squeezed between a ledge and a wall on the way down: onto the ledge
          q = k < 8 ? gSeat->hero.p + vec3{cosf(k * PI / 4), 0, sinf(k * PI / 4)} * .34f : gSeat->hero.p;
          q.y = floorAt(q, gSeat->hero.p.y + .45f);
          if (k < 8 && (q.y < gSeat->hero.p.y - .05f || !roomAt(q))) continue;
          p.x = q.x;
          p.z = q.z;
          hv = {0, 0, 0};
          if (k < 8) {
            gSeat->hero.p.y = q.y;
            vy = 0;
          }
          break;
        }
    }
    if (terrainY(p.x, p.z) > gSeat->hero.p.y + .7f && terrainFlat(p.x, p.z)) {
      p.x = p0.x;
      p.z = p0.z;
      hv = {0, 0, 0};
    }
    p.x = clampf(p.x, MAP_X0 - 5.4f, MAP_X1 - 3);
    p.z = clampf(p.z, MAP_Z0 - 3.4f, MAP_Z1 + 3.4f);
    for (auto &q : life.npc)
      if (q.on) {
        vec3 d = flat(p - q.p);
        float l = len(d);
        if (l < .46f && l > .01f && fabsf(p.y - q.p.y) < 1.2f) p += d * ((.46f - l) * .5f / l);
      }
    keepOut(p, p0, step + .02f, 1.62f);
    int who = -1;
    float cg = carsGround(p, gSeat->hero.p.y + step + .02f, &who);
    Ground g = W.ground(p.x, p.z, gSeat->hero.p.y + step + .02f);
    slope = g.n;
    bool onCar = cg > g.y;
    float gy = onCar ? cg : g.y;
    if (onCar) slope = {0, 1, 0};
    if (!onCar) who = -1;
    if (ground) {
      if (gy < gSeat->hero.p.y - (slope.y < .95f ? .5f : .30f)) {
        p.y = gSeat->hero.p.y;
        gSeat->hero.v = (p - p0) / dt;
        gSeat->hero.p = p;
        vy = 0;
        fall();
        return;
      }
      visY = clampf(visY + gSeat->hero.p.y - gy, -.5f, .5f);
      p.y = gy;
      if (slope.y < .72f) {
        vec3 dn = norm(flat(slope));
        hv += dn * (11 * (1 - slope.y) * 2.2f * dt);
      }
    } else {
      if (vy > 0 && W.ray(gSeat->hero.p + vec3{0, 1.4f, 0}, {0, 1, 0}, .25f) < .25f) vy = 0;
      vy -= 11.6f * dt;
      p.y = gSeat->hero.p.y + vy * dt;
      airTop = std::max(airTop, p.y);
      if (p.y <= gy) {
        p.y = gy;
        float imp = -vy;
        gSeat->hero.v = (p - p0) / dt;
        gSeat->hero.p = p;
        if (who >= 0) {
          platP = cars.v[who].local(p);
          plat = who;
          platGen = cars.v[who].gen;
          hv -= flat(cars.v[who].v);
          imp = std::max(0.f, imp + cars.v[who].v.y);
        }
        landed(imp);
        return;
      }
    }
    gSeat->hero.v = (p - p0) / dt;
    gSeat->hero.p = p;
    if (who >= 0) {
      platP = cars.v[who].local(p);
      if (plat != who) {
        plat = who;
        platGen = cars.v[who].gen;
        hv -= flat(cars.v[who].v);
      }
    } else {
      if (plat >= 0) hv += flat(cars.v[plat].v);
      plat = -1;
    }
  }
  // Speed and heading from what is asked for. want: direction on the ground, length 0..1; top: speed to reach.
  void steerBody(vec3 want, float top, float dt, bool strafe) {
    float w = len(want), y0 = gSeat->hero.yaw, s0 = len(hv);
    vec3 to;
    if (strafe) {
      to = want * top;
      float ay = atan2f(aimDir.z, aimDir.x);
      gSeat->hero.yaw = lerpAng(gSeat->hero.yaw, ay, 1 - expf(-14 * dt));
    } else if (w > .1f) {
      float d = wrapPi(atan2f(want.z, want.x) - gSeat->hero.yaw), rate = lerp(13.f, 8.f, sat(s0 / 7));
      gSeat->hero.yaw += clampf(d * (1 - expf(-rate * dt)), -11 * dt, 11 * dt);
      to = yawDir(gSeat->hero.yaw) * (top * lerp(.25f, 1, smooth(-.3f, .6f, cosf(d))));
    }
    float k = !ground ? 3.5f : w > .1f ? 22 : 17;
    if (slope.y < .72f) k = 5;
    vec3 dv = to - hv;
    float l = len(dv);
    hv += l > k * dt ? dv * (k * dt / l) : dv;
    gSeat->hero.yaw = wrapPi(gSeat->hero.yaw);
    float s1 = len(hv);
    lean = damp(lean, strafe ? 0 : clampf(wrapPi(gSeat->hero.yaw - y0) / dt * s1 * .018f, -.28f, .28f), 9, dt);
    acc = damp(acc, clampf((s1 - s0) / dt / 22, -1, 1) * (strafe ? 0 : 1), 9, dt);
  }
  vec3 wish(const Input &in) const {
    vec3 c = norm(flat(gSeat->hero.look)), w = c * axis(in, K_UP, K_DOWN) + vec3{-c.z, 0, c.x} * axis(in, K_RIGHT, K_LEFT);
    float l = len(w);
    return l > 1 ? w / l : w;
  }
  void onFoot(const Input &in, float dt) {
    if (in.hit[K_RESET] && ground && act == A_MOVE && len(hv) < .6f && sinceMode > 1) {
      vec3 p = gSeat->hero.p;
      float y = gSeat->hero.yaw;
      if (Skater::sidewalk(p, y)) {
        toFoot(p, y);
        return;
      }
    }  // R: out of a corner he cannot climb out of
    nearVeh = canEnter();
    if (in.hit[K_ENTER] && sinceMode > .2f && act != A_CLIMB && act != A_FENCE && nearVeh >= 0) {
      beginEnter(nearVeh);
      return;
    }
    deckBuf = in.hit[K_BOARD] && sinceMode > .05f ? .9f : deckBuf - dt;
    if (deckBuf > 0 && sinceMode > .2f && ground && act == A_MOVE && plat < 0) {
      toBoard();
      return;
    }  // asked for in the air: under his feet when he comes down
    if (act == A_CLIMB || act == A_VAULT || act == A_FENCE) {
      climbing(dt);
      return;
    }
    vec3 w = wish(in);
    arms(in, dt);
    if (gSeat->hero.mode != PM_FOOT) return;
    mouseT = in.mx != 0 || in.my != 0 ? 3 : mouseT - dt;
    turn = aiming && in.down[K_Q] && lockNpc < 0 && lockCar < 0 && mouseT < 0 ? axis(in, K_RIGHT, K_LEFT) : 0;
    if (turn != 0) {
      vec3 c = norm(flat(gSeat->hero.look));
      w = c * dot(w, c);
    }
    float wl = len(w);
    sneaking = in.down[K_X] && ground;
    bool sprint = in.down[K_MANUAL] && wl > .1f && !aiming && windedT <= 0;
    if (sprint) {
      gSeat->hero.stamina -= dt / 14;
      if (gSeat->hero.stamina <= 0) {
        gSeat->hero.stamina = 0;
        windedT = 2.5f;
      }
    } else
      gSeat->hero.stamina = std::min(1.f, gSeat->hero.stamina + dt / 9);
    windedT -= dt;
    float top = sneaking ? 1.6f : aiming ? 2.3f : sprint ? 7.1f : 4.0f;
    if (slope.y < .9f) top *= lerp(.55f, 1.f, sat((slope.y - .6f) / .3f));
    actT += dt;
    if (act == A_ROLL) {
      hv = yawDir(gSeat->hero.yaw) * lerp(4.6f, 3.4f, sat(actT / actD));
      if (actT > actD) go(A_MOVE, 0, .15f);
    } else if (act == A_LAND) {
      steerBody(w, top * lerp(.25f, .9f, sat(actT / actD)), dt, false);
      if (actT > actD || (wl > .1f && actT > actD * .45f)) go(A_MOVE, 0, .16f);
    } else if (act == A_HIT) {
      hv = damp(hv, yawDir(gSeat->hero.yaw) * (actT < actD * .45f ? lungeV : 0), 12, dt);
    } else
      steerBody(w, top, dt, aiming);
    if (in.hit[K_OLLIE] && ground && act != A_ROLL && act != A_HIT) {
      Ledge l;
      vec3 d = wl > .1f ? norm(w) : yawDir(gSeat->hero.yaw);
      float sp = len(hv);
      if (findLedge(d, .75f + sp * .16f, 2.35f, l)) {
        startClimb(l);
        return;
      }
      vy = sprint ? 4.9f : 4.55f;
      ground = false;
      airT = 0;
      airTop = gSeat->hero.p.y;
      if (plat >= 0) hv += flat(cars.v[plat].v);
      plat = -1;
      go(A_AIR, 0, .10f);
      snd.play(SX_PUSH, .3f, 0, 1.3f);
    }
    if (act == A_AIR) {
      airT += dt;
      if (!in.down[K_OLLIE] && vy > 2.4f) vy = damp(vy, 2.4f, 10, dt);
      if (airT > .14f && vy < 3 && (in.down[K_OLLIE] || wl > .1f)) {
        Ledge l;
        vec3 d = wl > .1f ? norm(w) : yawDir(gSeat->hero.yaw);
        if (dot(d, yawDir(gSeat->hero.yaw)) > .5f && findLedge(d, .62f, 1.95f, l) && l.h > .55f) {
          startClimb(l);
          return;
        }
      }
    }
    float gait = len(hv);
    walkOn(dt);
    if (gSeat->hero.mode != PM_FOOT || meetCars()) return;
    phase += gait * dt * TAU / strideOf(gait);
    step_(gait);
    float wy = waterY(gSeat->hero.p.x, gSeat->hero.p.z);
    if (wy > gSeat->hero.p.y + 1.15f) {
      swim0();
      return;
    }
    idleT = gait > .1f || aiming || act != A_MOVE || holdT > 0 || sneaking ? 0 : idleT + dt;
    if (idleT > 9 && idleClip < 0) {
      idleClip = r.i(3);
      actT = 0;
      blend(.25f);
    }
    if (idleClip >= 0 && (idleT == 0 || actT > idler().len())) {
      idleClip = -1;
      idleT = 0;
      blend(.25f);
    }
  }
  const Clip &idler() const {
    static const Clip *c[] = {&CL_STRETCH, &CL_WATCH, &CL_SHAKE};
    return *c[idleClip];
  }
  void step_(float v) {
    float a = phase / PI;
    if (act == A_MOVE && v > .8f && floorf(a) != floorf(a - v * DT * 2 / strideOf(v))) {
      Ground g = W.ground(gSeat->hero.p.x, gSeat->hero.p.z, gSeat->hero.p.y + .1f);
      float wet = waterY(gSeat->hero.p.x, gSeat->hero.p.z) > gSeat->hero.p.y ? 1.f : 0;
      const bool puddle = puddleAt(gSeat->hero.p);
      snd.step(g.surf, wet > 0 || gEnv.wet > .6f || puddle, v);
      if (puddle) fx.splash(gSeat->hero.p, .2f);
      if (wet > 0) fx.splash({gSeat->hero.p.x, waterY(gSeat->hero.p.x, gSeat->hero.p.z), gSeat->hero.p.z}, .4f);
    }
  }  // a footfall every half cycle

