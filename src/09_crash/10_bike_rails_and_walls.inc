  // ---- pegs on metal and stone ----
  bool findRail(vec3 at, float rad, float lo, float hi, RailAt &o) const {  // the nearest edge under the pegs
    float best = 1e9f;
    vec3 f = norm(flat(c.v));
    for (int i : W.railList(at, 2.f)) {
      const Rail &q = W.rails[i];
      if (i == b.lastRail && b.noGrind > 0) continue;
      for (size_t j = 1; j < q.p.size(); j++) {
        vec3 a = q.p[j - 1], e = q.p[j] - a;
        float Le = len(e);
        if (Le < .05f) continue;
        vec3 d = e / Le;
        float x = clampf(dot(at - a, d), 0, Le);
        vec3 p = a + d * x;
        float dy = at.y + s.wheelR - p.y, dx = len(flat(at - p));
        if (dy < lo || dy > hi || dx > rad || len(flat(d)) < .5f) continue;
        if (fabsf(dot(norm(flat(d)), f)) < .35f) continue;
        if (dx + fabsf(dy) < best) {
          best = dx + fabsf(dy);
          o = {i, q.d[j - 1] + x, p, d};
        }
      }
    }
    return best < 1e8f;
  }
  bool seekRail() {
    RailAt q;
    if (findRail(c.p, .46f, -.26f, .10f, q) && c.v.y < .6f) {
      grindOn(q);
      return true;
    }
    if (c.v.y < 1 && findRail(c.p, .95f, -.05f, 1.1f, q)) {
      vec3 off = flat(q.p - c.p);
      off = projPlane(off, norm(flat(q.d)));
      c.v += off * (9.f * dt);
      c.v.y -= 11 * dt;
    }
    return false;  // a little help lining up
  }
  void grindOn(const RailAt &q) {
    float along = dot(c.v, q.d);
    vec3 dd = q.d * sgn(along), rr{-dd.z, 0, dd.x};
    float a = wrapPi(b.yaw - atan2f(dd.z, dd.x));
    if (fabsf(a) > PI / 2) a = wrapPi(a + PI);
    const Rail &rl = W.rails[q.i];
    float off = dot(c.p - q.p, rr);
    b.gSide = rl.side ? (rl.side * sgn(along) > 0 ? -1.f : 1.f) : off >= 0 ? 1.f : -1.f;  // which side the bike hangs on
    b.mode = BM_GRIND;
    b.rail = q.i;
    b.gs = q.s;
    b.gv = std::max(2.8f, fabsf(along));
    b.gT = 0;
    b.bal = 0;
    b.balV = 0;
    b.snap = c.p;
    ease();
    int st = (int)c.in.steer;
    bool fw = down(K_UP) && !b.wOld, bk = down(K_DOWN);
    b.gType = fabsf(a) > .8f ? 5 : bk ? 1 : fw ? 2 : st && st * b.gSide < 0 ? 3 : st ? 4 : 0;
    static const char *N[] = {"Double Peg", "Icepick", "Toothpick", "Feeble", "Smith", "Sprocket Slide"};
    static const float P[] = {120, 220, 260, 200, 220, 240};
    if (me) {
      bikeCue(2);
      landedTurns();
      const bool again = bikeAgain(q.i);
      bikeTrick(N[b.gType], P[b.gType] * (again ? .5f : 1), !again);
    }
    bikeSfx(c, SX_CLANK, .6f, .9f);
    fx.sparks(q.p, c.v, 8);
    b.ex[BX_BARS] = b.ex[BX_WHIP] = b.barGo = b.whipGo = 0;
    b.hold = 0;
  }
  void landedTurns() {
    int h = (int)roundf(fabsf(b.turn) / PI);
    if (h >= 1 && b.airT > .2f) bikeTrick(fmt("%d In", h * 180), 90 * h);
    b.turn = 0;
  }
  void grind() {
    const Rail &q = W.rails[b.rail];
    vec3 d, p;
    if (q.p.size() > 1) p = q.at(b.gs, &d);
    if (q.p.size() < 2 || len(p - c.p) > 4) {
      offRail(0, {0, 0, 0}, false);
      return;
    }  // its street was unloaded, or something knocked the thing over
    float dir = 1;
    if (dot(d, yawDir(b.railYaw)) < 0 && b.gT > 0) dir = -1;
    if (b.gT <= 0) dir = sgn(dot(c.v, d));
    d = d * dir;
    b.railYaw = atan2f(d.z, d.x);
    b.gT += dt;
    b.gv += (-BG * d.y * .8f - .55f) * dt;
    b.gs += dir * b.gv * dt;
    vec3 rr = norm(cross(flat(d), vec3{0, 1, 0}));
    float hard = .8f + b.gT * .30f, drift = sinf(b.gT * 2.7f + c.gen + b.rail) * .5f + sinf(b.gT * 4.3f) * .3f;
    b.balV = damp(b.balV, (b.bal * 1.6f + drift * .5f) * hard, 6, dt);
    b.bal += (b.balV + (b.gT > .15f ? c.in.steer * 2.3f : 0)) * dt;
    if (me) bikeHold(140, dt);
    b.scrape += dt;
    bool metal = q.surf == SF_METAL;
    if (metal && bikeNear(c))
      for (int n = fx.rate(9, 46, dt); n > 0; n--) fx.sparks(p + rr * (b.gSide * .04f), d * (-b.gv * .3f), 1);
    static const float Y[] = {0, .06f, -.05f, -.22f, .20f, 1.35f}, T[] = {0, .52f, -.46f, .10f, -.10f, 0}, H[] = {-.225f, -.225f, -.225f, -.18f, -.18f, .02f};
    int g_ = b.gType;
    float out = b.gType == 5 ? 0 : .115f;
    b.yaw = atan2f(d.z, d.x) + Y[g_] * b.gSide;
    b.th = damp(b.th, asinf(clampf(d.y, -1, 1)) + T[g_], 12, dt);
    b.ln = b.bal * .38f + (g_ == 5 ? 0 : -b.gSide * .06f);
    b.bank = 0;
    b.lnV = b.thV = b.yawV = 0;
    b.s = b.gv;
    b.vl = 0;
    float px = g_ == 1 || g_ == 3 ? s.axR : g_ == 2 || g_ == 4 ? s.axF : 0;
    vec3 want = p + rr * (b.gSide * out);
    pose();
    vec3 peg = qrot(rot(b.ln), {px, s.wheelR + H[g_] + .225f, 0});
    want = want - peg + vec3{0, .02f, 0};
    if (g_ != 0 && g_ != 5) want += d * (px * cosf(b.th));
    float e = sat(b.gT / .10f);
    c.p = lerp(b.snap + d * (b.gv * b.gT), want, e);
    c.v = d * b.gv;
    c.contact[0] = c.contact[2] = false;
    if (c.in.jump)
      b.crouch = std::min(1.f, b.crouch + dt / .30f);
    else if (b.crouch > 0) {
      float ch = b.crouch;
      b.crouch = 0;
      offRail(2.6f + 2.4f * ch, rr * (c.in.steer * 1.6f + b.gSide * .5f), true);
      return;
    }
    if (fabsf(b.bal) > 1) {
      offRail(1.0f, rr * (sgn(b.bal) * 1.6f), false);
      if (b.gv > 7) {
        fall(b.gv * .6f, "Lost the grind!");
      }
      return;
    }
    if ((!q.closed && (b.gs <= 0 || b.gs >= q.total)) || b.gv < .9f) {
      offRail(1.3f, rr * (b.gSide * .4f), false);
      return;
    }
    vec3 v0 = c.v, n;
    bool jam;
    float hit = walls(n, jam);
    if (hit > 3 && dot(n, d) < -.5f) {
      if (hit > t.wall) {
        thrown(hit, "Slammed!", {0, 2, 0}, rr * -4.f);
        return;
      }
      c.v = v0 * .2f;
      offRail(1, rr * b.gSide, false);
    }
  }
  void offRail(float up, vec3 side, bool pop) {
    if (me) bikeCue(5);
    b.lastRail = b.rail;
    b.noGrind = pop ? .25f : .5f;
    b.rail = -1;
    c.v = c.v + side + vec3{0, up, 0};
    b.th = clampf(b.th, -.4f, .5f);
    b.s = dot(c.v, F());
    toAir(pop);
    ease();
    if (pop) bikeSfx(c, SX_POP, .5f, .85f);
  }

  // ---- riding along a wall ----
  bool wallRide(vec3 v0) {
    vec3 n = norm(c.v - v0);
    n = flat(n);
    if (len(n) < .7f || !down(K_OLLIE) || b.vert || b.airT < .08f) return false;
    n = norm(n);
    vec3 al = projPlane(v0, n);
    al = flat(al);
    float sp = len(al);
    if (sp < 3.2f || c.p.y < W.ground(c.p.x, c.p.z, c.p.y).y + .35f) return false;
    vec3 p = c.p + vec3{0, .6f, 0};
    if (W.ray(p, -n, 1.6f, true) > 1.5f) return false;
    b.mode = BM_WALL;
    b.wn = n;
    b.wallT = 0;
    b.yaw = atan2f(al.z, al.x);
    c.v = norm(al) * sp + vec3{0, std::max(v0.y, 1.4f), 0};
    ease();
    bikeCue(2);
    bikeTrick("Wall Ride", 300);
    bikeSfx(c, SX_CURB, .6f);
    return true;
  }
  void wall() {
    b.wallT += dt;
    c.v.y -= BG * .42f * dt;
    vec3 n = b.wn, p = c.p + n * .4f + vec3{0, .25f, 0};
    float d = W.ray(p, -n, 1.4f, true);
    c.p += c.v * dt;
    bikeHold(260, dt);
    quat q = qbasis(norm(c.v + vec3{0, .4f, 0}), norm(n + vec3{0, .35f, 0}));
    b.blend = std::min(1.f, b.blend + dt * 7);
    c.q = qlerp(b.q0, q, smooth(0, 1, b.blend));
    Ground gr = W.ground(c.p.x, c.p.z, c.p.y + .1f);
    if (d < 1.3f) c.p += -n * (std::min(d - .42f, .06f));
    bool go = !down(K_OLLIE);
    if (go || d > 1.3f || b.wallT > 1.1f || c.p.y < gr.y + .1f) {
      vec3 out = n * (go ? 3.0f : 1.6f) + vec3{0, go ? 3.2f : .6f, 0};
      c.v += out;
      b.yaw = atan2f(c.v.z, c.v.x);
      b.th = 0;
      b.ln = 0;
      b.thV = b.lnV = 0;
      b.noGrind = 0;
      toAir(go);
      ease();
      if (go) bikeSfx(c, SX_POP, .5f, .85f);
    }
  }

  // ---- on its own: a rigid body on a dozen contact points ----
  void tumble() {
    if (b.sleep > .6f) {
      c.v = c.w = {0, 0, 0};
      return;
    }
    const vec3 I{.10f, .42f, .40f};
    const float R = s.wheelR;
    const vec3 P[] = {{s.axF, 0, 0},
                      {s.axF + R, R, 0},
                      {s.axF, 2 * R, 0},
                      {s.axR, 0, 0},
                      {s.axR - R, R, 0},
                      {s.axR, 2 * R, 0},
                      {g.grip.x, g.grip.y, g.grip.z + .05f},
                      {g.grip.x, g.grip.y, -g.grip.z - .05f},
                      {-.15f, bmx ? .28f : g.foot.y, bmx ? .20f : s.half.z * .75f},
                      {-.15f, bmx ? .28f : g.foot.y, bmx ? -.20f : -s.half.z * .75f},
                      {s.seat.x - .2f, s.seat.y, 0},
                      {.1f, s.seat.y + .05f, 0},
                      {0, .12f, 0}};
    c.v.y -= BG * dt;
    c.v *= expf(-.05f * dt);
    c.w *= expf(-.35f * dt);
    float cy = s.cgY * .9f;
    vec3 cg = c.at({0, cy, 0}) + c.v * dt;
    float wl = len(c.w);
    if (wl > 14) c.w *= 14 / wl;
    c.q = qnorm(qmul(qaxis(norm(c.w + vec3{0, 1e-6f, 0}), len(c.w) * dt), c.q));
    int touch = 0;
    float worst = 0;
    auto invI = [&](vec3 x) {
      vec3 l = qrot(qconj(c.q), x);
      return qrot(c.q, vec3{l.x / I.x, l.y / I.y, l.z / I.z});
    };
    for (int it = 0; it < 2; it++)
      for (const vec3 &q : P) {
        vec3 r = qrot(c.q, q - vec3{0, cy, 0}), p = cg + r;
        Ground gr = W.ground(p.x, p.z, std::max(p.y, cg.y) + .25f);
        float pen = gr.y - p.y;
        if (pen <= 0) continue;
        touch++;
        cg.y += pen * (it ? .3f : .5f);
        vec3 n = gr.n, vr = c.v + cross(c.w, r);
        float vn = dot(vr, n);
        if (vn < 0) {
          worst = std::max(worst, -vn);
          float rn = 1 + dot(cross(invI(cross(r, n)), r), n), j = -vn * (vn < -2 ? 1.22f : 1.f) / rn;
          vec3 J = n * j, vt = vr - n * vn;
          float tl = len(vt);
          if (tl > .01f) {
            vec3 td = vt / tl;
            float rt = 1 + dot(cross(invI(cross(r, td)), r), td);
            J -= td * std::min(tl / rt, j * .55f + BG * dt * .16f);
          }
          c.v += J;
          c.w += invI(cross(r, J));
        }
      }
    for (float x : {0.f, s.axF, s.axR}) {
      vec3 p = cg + qrot(c.q, {x, x != 0 ? R - cy : 0, 0}) - vec3{0, .3f, 0}, p0 = p, n;
      if (!W.collide(p, x != 0 ? R * .9f : .34f, .25f, .7f, n)) continue;
      cg.x += p.x - p0.x;
      cg.z += p.z - p0.z;
      float vn = dot(c.v, n);
      if (vn < 0) {
        c.v -= n * (vn * 1.3f);
        c.w = c.w * .8f + cross(vec3{0, 1, 0}, n) * (vn * -.4f);
        worst = std::max(worst, -vn);
      }
    }
    vec3 ba = cg - qrot(c.q, {0, cy, 0});
    float top = std::max(W.ground(cg.x, cg.z, cg.y + .8f).y, W.ground(ba.x, ba.z, ba.y + .8f).y);
    bool stuck = top > cg.y - .05f;
    if (stuck) {
      cg.y += std::min(top - cg.y + .05f, 4 * dt);
      c.v.y = std::max(c.v.y, 0.f);
    }  // never left inside something
    c.p = cg - qrot(c.q, {0, cy, 0});
    b.scrape += dt;
    float sp = len(c.v);
    if (worst > 2.2f && b.scrape > .12f) {
      b.scrape = 0;
      bikeSfx(c, worst > 5 ? SX_CRASH : SX_CLANK, sat(worst / 10) * .6f + .1f, bmx ? 1.4f : 1);
    }
    if (touch && sp > 3 && !bmx && bikeNear(c))
      for (int i = fx.rate(10, sp * 5, dt); i > 0; i--) fx.sparks(cg - vec3{0, .3f, 0}, c.v, 1);
    b.still = sp < .5f ? b.still + dt : 0;
    if (touch && sp < 1.5f && b.still < 3 && c.dir({0, 1, 0}).y < -.45f) {
      c.w += c.dir({1, 0, 0}) * ((c.dir({0, 0, 1}).y < 0 ? -1.f : 1.f) * (bmx ? 60 : 26) * dt);
      b.sleep = 0;
      return;
    }  // bars and saddle are no place to come to rest, unless it is wedged there
    if (b.still > 3 || (touch && !stuck && sp < .5f && len(c.w) < .8f)) {
      b.sleep += dt;
      c.v *= .92f;
      c.w *= .90f;
    } else
      b.sleep = 0;
    if (c.p.y < W.ground(c.p.x, c.p.z, cg.y + .3f).y - 1.2f) {
      c.p.y = W.ground(c.p.x, c.p.z, 200).y + .3f;
      c.v = c.w = {0, 0, 0};
    }
  }

