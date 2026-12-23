  // ---- pigeons ----
  static bool openGround(vec3 p) {
    return !solidNear(p, .4f, [&](const Solid &s) {
      float u, v;
      return !(s.thin && s.yb > p.y + 40) && s.local(p.x, p.z, u, v, .16f) && s.y0 < p.y + .3f && s.top(clampf(u, -s.hx, s.hx)) > p.y + .05f;
    });
  }
  vec3 roost(vec3 c) {
    for (int k = 0; k < 14; k++) {
      vec3 p = c + vec3{r.r(-2.8f, 2.8f), 0, r.r(-1.8f, 1.8f)};
      Ground g = W.ground(p.x, p.z, c.y + .6f);
      p.y = g.y;
      if (fabsf(p.y - c.y) < .8f && g.n.y > .97f && openGround(p)) return p;
    }
    return c;
  }
  // Finds two or three spots with room for a flock: the plaza first, then lawns, piers and quiet stretches of pavement.
  void nest() {
    vec3 h[3];
    int n = 0;
    if (len(me - vec3{-14, 0, 24}) < 60) {
      h[n++] = {-24, CURB, 24.2f};
      h[n++] = {-3, CURB, 31};
      h[n++] = {-14, CURB, 24.6f};
    }
    for (int k = 0; k < 60 && n < 3; k++) {
      vec3 p = me + yawDir(r.r(0, TAU)) * r.r(9, 48);
      int l = net.find(p, 14);
      if (l < 0) continue;
      const auto &q = at(l);
      bool green = q.kind == WalkNet::PATH || q.kind == WalkNet::PIER || q.kind == WalkNet::PLAZA;
      if (q.kind == WalkNet::CROSS || q.kind == WalkNet::DRIVE || q.kind == WalkNet::DECK || (!green && k < 30)) continue;
      p.y = q.p.y;
      if (!green) p = q.p + q.d * clampf(dot(p - q.p, q.d), 0, q.len) + side(q.d) * r.r(q.lo, q.hi);
      Ground g = W.ground(p.x, p.z, p.y + 1);
      if (fabsf(g.y - p.y) > 1.2f || g.y < waterY(p.x, p.z) + .1f) continue;
      p.y = g.y;
      if (!openGround(p) || carAt(p, 1.5f) >= 0) continue;
      bool far = true;
      for (int i = 0; i < n; i++) far &= len(h[i] - p) > 9;
      if (far) h[n++] = p;
    }
    for (int i = 0; i < BIRD_N; i++) {
      Bird &b = bird[i];
      if (b.st > 0 && len(b.p - me) < 60) continue;
      if (!n || gEnv.night() > .7f || gEnv.rain > .6f) {
        b.st = -1;
        continue;
      }
      vec3 c = h[i < 10 ? 0 : i < 15 ? std::min(1, n - 1) : n - 1];
      if (b.st == 0 && len(b.p - me) < 30 && len(b.home - c) < 60) continue;
      b = Bird();
      b.home = b.p = b.tgt = roost(c);
      b.yaw = r.r(0, 6);
      b.t = r.r(0, 5);
    }
    nestAt = me;
  }
  void flock(float dt) {
    if (tick % 120 == 0 && (len(me - nestAt) > 34 || bird[0].st < 0)) nest();
    bool scared = false;
    vec3 rise;
    vec3 loud;
    float boom = 0;
    for (const Event &e : gEvents.last)
      if (e.type == EV_SHOT || e.type == EV_EXPLODE || (e.type == EV_CRASH && e.mag > 4)) {
        loud = e.p;
        boom = 40;
      }
    for (int i = 0; i < BIRD_N; i++) {
      Bird &b = bird[i];
      if (b.st < 0) continue;
      b.t -= dt;
      const float ds = len(b.p - me);
      if (b.scare > 0) b.scare -= dt;
      if (b.st == 0) {  // on the ground: potter about, peck, look up
        b.pt += dt;
        float pk = 0;
        if (b.t < 0) {
          b.t = r.r(.7f, 2.6f);
          b.pt = 0;
          float c = r.f();
          b.v = {0, 0, 0};
          if (c < .45f)
            b.peck = std::max(b.peck, .01f);
          else if (c < .85f) {
            b.peck = 0;
            for (int k = 0; k < 6; k++) {
              vec3 h = b.home - b.p;
              float a = len(flat(h)) > 2.2f && k < 4 ? toYaw(h) + r.r(-.5f, .5f) : b.yaw + r.r(-1.3f, 1.3f) * (1 + k * .3f);
              vec3 u = yawDir(a);
              float L = r.r(.3f, .8f);
              if (openGround(b.p + u * (L * .5f)) && openGround(b.p + u * (L + .15f)) &&
                  fabsf(W.ground(b.p.x + u.x * L, b.p.z + u.z * L, b.p.y + .3f).y - b.p.y) < .2f) {
                b.v = u * .34f;
                b.t = L / .34f;
                break;
              }
            }
          } else
            b.peck = 0;
        }
        bool eat = b.peck > 0;
        if (eat) pk = std::max(0.f, sinf(b.pt * 13)) * (sinf(b.pt * 3.1f + i) > -.35f ? 1.f : 0.f);
        b.peck = eat ? std::max(.01f, damp(b.peck, pk, 30, dt)) : damp(b.peck, 0, 20, dt);
        if (len(b.v) > .05f) b.yaw += wrapPi(toYaw(b.v) - b.yaw) * (1 - expf(-9 * dt));
        if ((tick + i) % 6 == 0) {
          for (auto &n : folk())
            if (n.on && n.sp > .3f) {
              vec3 a = flat(b.p - n.p);
              float L = len(a), m = n.kit & KT_DOG ? 1.7f : n.sp > 2 ? 1.5f : .95f;
              if (L < m && L > .01f && fabsf(n.p.y - b.p.y) < .5f) {
                if ((L < .45f || n.sp > 2 || n.kit & KT_DOG) && b.scare <= 0)
                  b.scare = .05f;
                else {
                  vec3 u = a / L;
                  if (openGround(b.p + u * .3f)) {
                    b.v = u * .75f;
                    b.t = std::max(b.t, .3f);
                    b.peck = 0;
                  }
                }
              }
            }
          for (auto &c : cars.v)
            if (c.on && fabsf(c.p.x - b.p.x) < 12 && fabsf(c.p.z - b.p.z) < 12 && len(c.v) > 1.5f && len(c.p - b.p) < 3.2f + len(c.v) * .45f && b.scare <= 0)
              b.scare = r.r(.01f, .2f);
        }
        b.p += b.v * dt;
        if ((tick + i) % 4 == 0) b.home.y = W.ground(b.p.x, b.p.z, b.p.y + .3f).y;
        b.p.y = damp(b.p.y, b.home.y, 12, dt);
        b.fly = damp(b.fly, 0, 9, dt);
        b.flap += len(b.v) * 42 * dt;
        if (ds < 1.6f + spd * .28f && spd > 1.2f && fabsf(b.p.y - me.y) < 2.5f && b.scare <= 0) b.scare = .01f + r.r(0, .10f) * ds;
        if (len(b.p - loud) < boom && b.scare <= 0) b.scare = r.r(.02f, .3f);
        if (b.scare > 0 && b.scare - dt <= 0) {
          b.scare = -1;
          vec3 aw = norm(flat(b.p - me) + flat(r.dir()) * 1.2f);
          b.v = {aw.x * 3.2f, r.r(3.6f, 5.2f), aw.z * 3.2f};
          b.st = 1;
          b.t = r.r(4.5f, 8.5f);
          b.tgt = roost(b.home);
          b.peck = 0;
          if (ds < 40) scared = true, rise = b.p;
          for (auto &o : bird)
            if (o.st == 0 && o.scare <= 0 && len(o.p - b.p) < 1.6f) o.scare = r.r(.06f, .35f);
        }
      } else {  // in the air: wheel around together, then glide back down
        bool down = b.t < 0;
        if (down && b.t > -.1f && len(b.tgt - me) < 5 && spd > 1) b.t = 1.5f;
        float a = gTime * .55f + (i % 7) * .16f + b.home.x, rad = 9 + (i % 5) * .8f;
        vec3 tgt = down ? b.tgt + vec3{0, std::max(0.f, len(flat(b.tgt - b.p)) * .55f - .4f), 0}
                        : b.home + vec3{cosf(a) * rad, 8.5f + (i % 4) * .7f, sinf(a) * rad * .7f},
             to = tgt - b.p;
        float L = len(to), vm = down ? std::min(6.5f, L * 1.7f + .5f) : 7.f;
        b.v = damp(b.v, norm(to) * vm, down ? 3.2f : 1.5f, dt);
        if ((tick + i) % 5 == 0) {
          float top = W.ground(b.p.x + b.v.x * .2f, b.p.z + b.v.z * .2f, b.p.y + 6).y;
          b.top = b.p.y < top + .25f && len(flat(b.tgt - b.p)) > .3f ? 26.f : 0;
          b.low = W.ground(b.p.x, b.p.z, b.p.y + .2f).y;
        }
        b.v.y += b.top * dt;
        b.p += b.v * dt;
        b.yaw += wrapPi(toYaw(b.v) - b.yaw) * (1 - expf(-8 * dt));
        bool glide = !down && b.v.y < .4f && sinf(gTime * .9f + i) > .2f;
        b.flap += dt * (glide ? 6 : 36);
        b.fly = damp(b.fly, 1, 14, dt);
        b.p.y = std::max(b.p.y, b.low);
        if (down && len(b.p - b.tgt) < .12f) {
          b.st = 0;
          b.home.y = b.p.y;
          b.v = {0, 0, 0};
          b.t = r.r(.4f, 1.4f);
          b.peck = 0;
          b.scare = -1;
        }
      }
    }
    if (scared) {
      const float p = r.r(.92f, 1.1f);
      if (fabsf(gTime - wingT) > .35f) {
        wingT = gTime;
        noiseAt(SX_FLUTTER, rise, .55f, p);
      }
    }  // they go up one after another, but it is one rush of wings
  }
