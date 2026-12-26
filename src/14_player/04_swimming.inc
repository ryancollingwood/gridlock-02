  // ---- in the water ----
  void swim0() {
    float v = -vy;
    mode(PM_SWIM);
    act = A_MOVE;
    actT = 0;
    float wy = waterY(gSeat->hero.p.x, gSeat->hero.p.z);
    if (v > 3) {
      fx.splash({gSeat->hero.p.x, wy, gSeat->hero.p.z}, std::min(3.5f, 1 + v * .12f));
      snd.play(SX_SPLASH, std::min(1.f, .3f + v * .05f));
      gEvents.push(EV_SPLASH, gSeat->hero.p, v, -1, gSeat->driver());
    }
    vy = -std::min(v, 9.f) * .5f;
    ground = false;
    plat = -1;
    aiming = false;
    aimW = 0;
    blend(.3f);
  }
  void swimming(const Input &in, float dt) {
    if (act == A_CLIMB || act == A_FENCE) {
      climbing(dt);
      if (act != A_CLIMB && act != A_FENCE) mode(PM_FOOT);
      return;
    }
    vec3 w = wish(in);
    float wl = len(w);
    bool fast = in.down[K_MANUAL] && windedT <= 0 && wl > .1f;
    if (fast) {
      gSeat->hero.stamina -= dt / 10;
      if (gSeat->hero.stamina <= 0) windedT = 3;
    } else
      gSeat->hero.stamina = std::min(1.f, gSeat->hero.stamina + dt / 14);
    windedT -= dt;
    const float top = fast ? 3.3f : 2.1f;
    if (wl > .1f) gSeat->hero.yaw = lerpAng(gSeat->hero.yaw, atan2f(w.z, w.x), 1 - expf(-4 * dt));
    vec3 to = yawDir(gSeat->hero.yaw) * (wl > .1f ? top : 0);
    hv = damp(hv, to, 2.4f, dt);
    float wy = waterY(gSeat->hero.p.x, gSeat->hero.p.z), rest = wy - (wl > .1f ? 1.27f : 1.36f) + .03f * sinf(clock * 1.7f);
    vec3 p = gSeat->hero.p + hv * dt, n;
    W.collide(p, .30f, .35f, 1.5f, n);
    if (dot(hv, n) < 0) hv -= n * dot(hv, n);
    keepOut(p, gSeat->hero.p, .35f, 1.5f);
    float ny = waterY(p.x, p.z);
    // Over the edge of a fall, onto lower water or dry land that is lower: he drops. The land beside a pond slopes, so it is asked for a little farther on.
    const vec3 ahead = p + yawDir(gSeat->hero.yaw) * 1.1f;
    if (wl > .1f && gLying.w && (ny > -100 ? ny < wy - .3f : waterY(ahead.x, ahead.z) < -100 && terrainY(ahead.x, ahead.z) < wy - 1.2f)) {
      gSeat->hero.v = (p - gSeat->hero.p) / dt;
      gSeat->hero.p = p;
      mode(PM_FOOT);
      act = A_MOVE;
      ground = false;
      vy = std::min(vy, -.5f);
      blend(.25f);
      return;
    }
    if (ny < -100 || ny > wy + .3f || terrainY(p.x, p.z) > wy + .1f) {
      p = gSeat->hero.p;
      hv *= .5f;
    }
    vy = damp(vy + clampf(rest - gSeat->hero.p.y, -1, .8f) * 14 * dt, 0, 2.6f, dt);
    p.y = std::max(gSeat->hero.p.y + vy * dt, W.ground(p.x, p.z, gSeat->hero.p.y + .4f).y);
    gSeat->hero.v = (p - gSeat->hero.p) / dt;
    gSeat->hero.p = p;
    phase += dt * (wl > .1f ? (fast ? 7.2f : 5.0f) : 3);
    actT += dt;
    if (meetCars()) return;
    float g = W.ground(p.x, p.z, p.y + .5f).y;
    if (g > wy - 1.05f && p.y < g + .1f) {
      mode(PM_FOOT);
      act = A_MOVE;
      ground = true;
      vy = 0;
      gSeat->hero.p.y = g;
      blend(.35f);
      return;
    }
    if (fmodf(clock, .5f) < dt && wl > .1f)
      fx.burst({p.x + cosf(gSeat->hero.yaw) * .6f, wy, p.z + sinf(gSeat->hero.yaw) * .6f}, hv * .4f + vec3{0, .8f, 0}, 7, .9f, {.86f, .93f, 1}, .5f, .02f,
          Fx::DROP, 9.8f,
               .5f);
    if ((in.hit[K_OLLIE] || (wl > .1f && fmodf(clock, .2f) < dt)) && climbOut(wl > .1f ? norm(w) : yawDir(gSeat->hero.yaw))) return;
    if (in.hit[K_ENTER]) {
      nearVeh = canEnter();
    }
  }
  // Up a bank, a pier or the river wall. The land's own edge has no solid, so it is found by its height.
  bool climbOut(vec3 d) {
    Ledge l;
    if (findLedge(d, .8f, 2.7f, l) && !l.over) {
      startClimb(l);
      gSeat->hero.mode = PM_SWIM;
      return true;
    }
    for (float a : {0.f, .6f, -.6f, 1.2f, -1.2f}) {
      vec3 e{d.x * cosf(a) - d.z * sinf(a), 0, d.x * sinf(a) + d.z * cosf(a)};
      for (float s = .2f; s < .95f; s += .15f) {
        vec3 q = gSeat->hero.p + e * s;
        float y = W.ground(q.x, q.z, gSeat->hero.p.y + 6.6f).y;
        if (y < gSeat->hero.p.y + (gLying.w ? .9f : 1.3f)) continue;  // the bank of a lake that somebody has made can be no higher than the water
        vec3 z = q + e * .45f;
        z.y = floorAt(z, y + .3f);
        l = Ledge();
        l.edge = {q.x, y, q.z};
        if (fabsf(z.y - y) > .4f || !roomAt(z)) {  // a railing on top of the wall: over that as well
          int s1, c1;
          const vec3 f = q - e * .2f;
          float t = cast({f.x, y + .5f, f.z}, e, 1.5f, &s1, &c1);
          if (s1 < 0) break;
          const Solid &g = W.sol[s1];
          float u, v;
          vec3 h = f + e * (t + .03f);
          g.local(h.x, h.z, u, v, .1f);
          float top = g.over(u, v);
          if (top > y + 1.4f) break;
          for (float b = .45f; b < 1.3f && !l.over; b += .2f) {
            z = f + e * (t + b);
            z.y = floorAt(z, y + .3f);
            l.over = fabsf(z.y - y) < .4f && roomAt(z);
          }
          if (!l.over) break;
          l.edge = {h.x, top, h.z};
        }
        l.n = -e;
        l.land = z;
        l.h = l.edge.y - gSeat->hero.p.y;
        startClimb(l);
        gSeat->hero.mode = PM_SWIM;
        return true;
      }
    }
    return false;
  }

