  // ---- the picture of him ----
  BodyIn standing(float dt) {  // everything he does on his own two feet, in the world
    const vec3 b = base(), F = yawDir(gSeat->hero.yaw), U{0, 1, 0};
    Move m;
    m.phase = phase;
    m.speed = len(hv);
    m.lean = lean;
    m.acc = acc;
    m.crouch = std::max(sneaking ? .8f : 0, dip);
    if (aiming && m.speed > .1f) m.dir = wrapPi(atan2f(hv.z, hv.x) - gSeat->hero.yaw);
    const float grip = gSeat->hero.weapon ? 1.f : 0;
    if (act == A_CLIMB || act == A_VAULT || act == A_FENCE) {
      float sc;
      const float u = climbT(sc);
      PoseKey k = act == A_VAULT ? mirrored(keyAt(CL_VAULT, u)) : keyAt(CL_CLIMB, u);
      if (act == A_FENCE) {
        PoseKey a = keyAt(CL_CLIMB, u * 1.25f), v = keyAt(CL_VAULT, lerp(.25f, 1, smooth(.5f, 1, u)));
        k = mixKey(a, v, smooth(.50f, .62f, u));
      }
      const float beat = gSeat->hero.p.y * 5.5f;
      if (sc < 1) {
        k = keyAt(CL_CLIMB, .2f);
        k.v[KP_LY] = .16f + .20f * sinf(beat);
        k.v[KP_RY] = .16f - .20f * sinf(beat);
        k.v[KP_LX] = k.v[KP_RX] = .22f;
      }
      BodyIn o = poseBody(b, gSeat->hero.yaw, k, look);
      vec3 e = lg.car >= 0 ? cars.v[lg.car].at(lg.edge) : lg.edge, rt = cross(F, U);
      float w = act == A_VAULT ? smooth(.05f, .2f, u) * smooth(.75f, .55f, u)
                               : smooth(.02f, .14f, u) * smooth(act == A_FENCE ? .72f : .84f, act == A_FENCE ? .6f : .7f, u);
      if (sc < 1) {
        w = 1;
        for (int q = 0; q < 2; q++)
          reachTo(o, q, vec3{e.x, b.y + 1.66f + (q ? .20f : -.20f) * sinf(beat), e.z} + rt * (q ? .20f : -.20f) - F * .02f,
                  -F * .4f + rt * (q ? .6f : -.6f) - U * .4f, 1);
      } else
        for (int q = 0; q < 2; q++)
          if (act != A_VAULT || q == 1)
            reachTo(o, q, e + rt * (q ? .20f : -.20f) + F * .05f + U * .035f, -F * .4f + rt * (q ? .6f : -.6f) - U * .4f, w, F * .02f - U * .07f);
      return o;
    }
    if (act == A_ROLL) return poseBody(b, gSeat->hero.yaw, keyAt(CL_ROLL, actT), look);
    if (act == A_LAND) {
      PoseKey k = keyAt(CL_LAND, actT / actD * CL_LAND.len());
      return poseBody(b, gSeat->hero.yaw, k, look, grip);
    }
    if (act == A_HIT && clip) {
      BodyIn o = poseBody(b, gSeat->hero.yaw, keyAt(*clip, actT), look, 1);
      if (clip == &CL_BAT) {
        vec3 rt = cross(F, U);
        float a = lerp(-2.6f, 2.2f, smooth(.10f, .34f, actT));
        a = lerp(a, 1.2f, smooth(.36f, .6f, actT));
        vec3 t = norm(F * (sinf(a + 1.2f) * .9f) - rt * cosf(a + 1.2f) + U * lerp(.75f, .15f, smooth(.1f, .22f, actT)));
        reachTo(o, 0, o.haR + (o.haL - o.haR) * .12f, -U - rt, 1);
        gripAlong(o, 1, t);
        gripAlong(o, 0, t);
      }
      return o;
    }
    if (act == A_AIR) {
      static const PoseKey rise = {{0,     0,    .93f, .08f, .10f, 0,     .1f,  -.1f, .20f,  .20f, .09f, -.5f,
                                    -.12f, .05f, .10f, -.9f, .24f, -.16f, .14f, .10f, -.26f, .18f, .05f}},
                           drop = {
                               {0, 0, .94f, -.02f, .14f, 0, 0, 0, .16f, .10f, .13f, .1f, -.06f, .16f, .14f, -.3f, .16f, .08f, .34f, .14f, .06f, .36f, -.35f}};
      PoseKey k = mixKey(rise, drop, smooth(2.5f, -2.5f, vy));
      float fl = smooth(-6, -11, vy);
      for (int q = 0; q < 2; q++) {
        float a = clock * 9 + q * PI;
        k.v[(q ? KP_BX : KP_AX)] += .22f * fl * cosf(a);
        k.v[(q ? KP_BY : KP_AY)] += .22f * fl * sinf(a);
        k.v[q ? KP_RX : KP_LX] += .14f * fl * sinf(a);
      }
      BodyIn o = poseBody(b, gSeat->hero.yaw, k, look, grip);
      if (aimW > .02f) aimPose(o, aimDir, gSeat->hero.weapon == WP_SMG, aimW, kick);
      return o;
    }
    if (idleClip >= 0 && act == A_MOVE) return poseBody(b, gSeat->hero.yaw, keyAt(idler(), actT), look, grip);
    BodyIn o = moveBody(b, gSeat->hero.yaw, m, look, clock);
    float gl = 0, gr = 0;
    if (ground && plat < 0) {
      auto at = [&](vec3 q) { return clampf(W.ground(q.x, q.z, gSeat->hero.p.y + .36f).y - gSeat->hero.p.y, -.30f, .36f); };
      gl = at(o.anL);
      gr = at(o.anR);
    }
    footL = damp(footL, gl, 20, dt);
    footR = damp(footR, gr, 20, dt);
    o.anL.y += footL;
    o.toeL.y += footL;
    o.anR.y += footR;
    o.toeR.y += footR;
    o.pelvis.y += std::min(0.f, std::min(footL, footR)) * .85f;
    o.haL.y += std::min(0.f, std::min(footL, footR)) * .85f;
    o.haR.y += std::min(0.f, std::min(footL, footR)) * .85f;  // each foot finds its own stair or slope
    if (slope.y < .72f && ground) {
      o.pelvis += U * -.16f;
      o.spine = norm(o.spine - flat(slope) * .35f);
      for (int q = 0; q < 2; q++) (q ? o.haR : o.haL) += U * .28f + cross(F, U) * (q ? .24f : -.24f);
    }
    if (grip > 0 && aimW < .5f)
      for (int q = 0; q < 2; q++)
        if (q || gSeat->hero.weapon == WP_SMG) {
          if (gSeat->hero.weapon == WP_SMG) {
            vec3 rt = cross(F, U), g = o.pelvis + F * .24f + U * .16f + rt * .08f;
            reachTo(o, q, q ? g : g + F * .16f - rt * .16f + U * .05f, -U + (q ? rt : -rt), 1, q ? rt * -.112f : U * .11f);
          } else if (len(o.pmR) < .1f)
            gripAlong(o, 1, norm(F + U * (gSeat->hero.weapon == WP_BAT ? -.35f : -.9f)));
        }
    if (aimW > .02f) {
      if (gunOut())
        aimPose(o, aimDir, gSeat->hero.weapon == WP_SMG, aimW, kick);
      else {
        PoseKey g = keyAt(CL_JAB, 0);
        BodyIn e = poseBody(b, gSeat->hero.yaw, g, look, 1);
        o.haL = lerp(o.haL, e.haL, aimW);
        o.haR = lerp(o.haR, e.haR, aimW);
        o.pmL = e.pmL;
        o.pmR = e.pmR;
        o.look = norm(aimDir);
      }
    }
    if (gSeat->hero.busted) {
      BodyIn e = poseBody(b, gSeat->hero.yaw, keyAt(CL_HANDSUP, .5f), look);
      float w = smooth(0, .4f, gSeat->hero.deadT);
      o.haL = lerp(o.haL, e.haL, w);
      o.haR = lerp(o.haR, e.haR, w);
      o.elbL = e.elbL;
      o.elbR = e.elbR;
    }
    return o;
  }
  BodyIn swimmer() const {  // crawl when he is going somewhere, treading water when he is not
    const vec3 b = base();
    float v = sat(len(flat(hv)) / 1.2f), a = phase;
    if (act == A_CLIMB || act == A_FENCE) return BodyIn();
    PoseKey k = {};
    float s = sinf(a), c = cosf(a), tread = clock * 4;
    float *q = k.v;
    q[KP_X] = -.10f * v;
    q[KP_Y] = lerp(.88f, 1.26f, v);
    q[KP_TILT] = lerp(.12f, 1.38f, v);
    q[KP_BEND] = lerp(.05f, -.14f, v);
    q[KP_HTW] = .16f * s * v;
    q[KP_STW] = -.42f * c * v;
    q[KP_SIDE] = 0;
    float kl = sinf(a * 3) * .13f, wl = .5f + .5f * sinf(tread);
    q[KP_LX] = lerp(.08f - .16f * wl, -.86f, v);
    q[KP_LY] = lerp(.10f + .16f * wl, 1.10f + kl, v);
    q[KP_LZ] = lerp(.16f + .12f * wl, .09f, v);
    q[KP_LP] = lerp(-.4f, -2.7f, v);
    q[KP_RX] = lerp(.08f - .16f * (1 - wl), -.86f, v);
    q[KP_RY] = lerp(.26f - .16f * wl, 1.10f - kl, v);
    q[KP_RZ] = lerp(.28f - .12f * wl, .10f, v);
    q[KP_RP] = q[KP_LP];
    q[KP_LOOK] = lerp(.05f, -.25f, v);
    auto arm = [&](int o, float t) {
      float up = sinf(t), fw = cosf(t);
      q[o] = lerp(.26f + .06f * sinf(tread * 1.3f + o), up > 0 ? -.10f - .22f * up : .16f - .30f * up, v);
      q[o + 1] = lerp(-.16f, .12f + .42f * fw, v);
      q[o + 2] = lerp(.30f + .10f * cosf(tread * 1.3f), .10f + .12f * std::max(0.f, up), v);
    };
    arm(KP_AX, a);
    arm(KP_BX, a + PI);
    return poseBody(b, gSeat->hero.yaw, k, look);
  }
  void pose(float dt) {
    const bool busy =
        gSeat->hero.mode != PM_FOOT || act == A_CLIMB || act == A_FENCE || act == A_ROLL || act == A_HIT || gSeat->hero.weapon == WP_SMG ||
            gSeat->hero.busted || aimW > .2f;
    stowT = busy && !(gSeat->hero.mode == PM_ENTER && stage == S_WALK) ? .8f : stowT - dt;
    stow = damp(stow, stowT > 0 ? 1 : 0, 11, dt);
    if (gSeat->hero.mode == PM_RAGDOLL) {
      sk = rag.skel(look);
      slide = {0, 0, 0};
      loc = moved(sk, base(), gSeat->hero.yaw, {0, 0, 0}, 0);
      return;
    }
    if (gSeat->hero.riding()) {
      sk = seated(cars.v[gSeat->hero.veh], look);
      slide = {0, 0, 0};
      loc = moved(sk, base(), gSeat->hero.yaw, {0, 0, 0}, 0);
      stow = 1;
      return;
    }
    Skel t;
    if (gSeat->hero.mode == PM_ENTER && target >= 0 && stage != S_WALK)
      t = doorway(cars.v[target]);
    else if (gSeat->hero.mode == PM_SWIM && act != A_CLIMB && act != A_FENCE)
      t = sized(solveBody(swimmer()), base(), look.scale);
    else {
      BodyIn b = standing(dt);
      if (board && stow < .99f) hold(b);
      t = sized(solveBody(b), base(), look.scale);
    }
    Skel l = moved(t, base(), gSeat->hero.yaw, {0, 0, 0}, 0);
    if (mixT < mixD) {
      mixT += dt;
      l = blendSkel(from, l, smooth(0, 1, mixT / mixD));
    }
    loc = l;
    sk = world(l);
  }
  Skel doorway(const Vehicle &c) const {  // reaching for the handle, pulling the driver out, sliding in, climbing out
    const bool two = twoWheels(c);
    Move m;
    BodyIn b = moveBody(gSeat->hero.p, gSeat->hero.yaw, m, look, clock);
    vec3 U{0, 1, 0}, F = yawDir(gSeat->hero.yaw), rt = cross(F, U);
    const int h = side < 0 ? 0 : 1;
    if (stage == S_SMASH) {
      PoseKey k = keyAt(CL_HOOK, stT * .75f);
      if (side > 0) k = mirrored(k);
      return sized(solveBody(poseBody(gSeat->hero.p, gSeat->hero.yaw, k, look, 1)), gSeat->hero.p, look.scale);
    }
    if (stage == S_OPEN) {
      b.spine = norm(b.spine + F * .12f);
      reachTo(b, h, handle(c, fabsf(c.door)), -U + rt * (h ? .6f : -.6f), smooth(0, .10f, stT));
      return sized(solveBody(b), gSeat->hero.p, look.scale);
    }
    if (stage == S_PULL) {
      float w = smooth(0, .22f, stT), out = smooth(.26f, .5f, stT);
      b.spine = norm(b.spine + F * (.55f * w * (1 - out)) - F * (.25f * out));
      b.pelvis -= U * (.10f * w) + F * (.10f * out);
      b.shR = norm(b.shR + F * (.5f * out));
      vec3 s = c.at(c.s().seat + vec3{.05f, .35f, side * .12f}), e = c.at(doorLocal(c, side) + vec3{-.7f, 1.0f, side * .4f});
      for (int q = 0; q < 2; q++) reachTo(b, q, lerp(s, e, out) + rt * (q ? .1f : -.1f), -U + rt * (q ? .5f : -.5f), w * smooth(.62f, .5f, stT));
      return sized(solveBody(b), gSeat->hero.p, look.scale);
    }
    Skel a = sized(solveBody(b), gSeat->hero.p, look.scale), d = ducking(c, c.yaw()), s = seated(c, look);
    if (stage == S_OUT) {
      float D = two ? .36f : .60f, u = sat((stT - (two ? 0 : .10f)) / (D - (two ? 0 : .10f)));
      return u < .5f ? blendSkel(s, d, smooth(0, .5f, u)) : blendSkel(d, a, smooth(.5f, 1, u));
    }
    vec3 q = st0;
    a = moved(a, gSeat->hero.p, gSeat->hero.yaw, q, gSeat->hero.yaw);
    float u = sat(stT / sitD);
    return u < .42f ? blendSkel(a, d, smooth(0, .42f, u)) : blendSkel(d, s, smooth(.42f, 1, u));
  }
  void hold(BodyIn &b) const {
    float w = 1 - stow;
    vec3 F = yawDir(gSeat->hero.yaw), rt = cross(F, vec3{0, 1, 0}), sh = shoulderAt(b, 0);
    reachTo(b, 0, sh - vec3{0, .50f, 0} - rt * .055f + F * .03f, -F - rt * .3f, w, rt * .085f);
  }  // the board rides under the left arm
  // Where the carried skateboard is: under the arm, or across the back when both hands are busy.
  mutable bool put = false;  // the board is with the car or strapped to the bike, and stays there when he is thrown off
  bool carried(vec3 &p, quat &q) const {
    if (gSeat->hero.riding())
      put = true;
    else if (gSeat->hero.mode != PM_RAGDOLL)
      put = false;
    if (!board || put || gSeat->hero.mode == PM_BOARD || (gSeat->hero.mode == PM_ENTER && (stage == S_IN || (stage == S_OUT && stT < .35f)))) return false;
    const vec3 *j = sk.j;
    vec3 up = norm(j[J_CHEST] - j[J_PELVIS]), rt = norm(j[J_SHR] - j[J_SHL]), f = norm(cross(up, rt));
    vec3 a = norm(f + up * .12f), lie = cross(norm(j[J_ELL] - j[J_HAL]), a), n = norm(projPlane((dot(lie, rt) < 0 ? lie : -lie) - rt * .30f - up * .03f, a)),
         p0 = j[J_HAL] + vec3{0, .105f, 0} + n * .058f + f * .02f - n * DECK_Y;  // flat against the outside of the forearm
    quat q0 = qbasis(a, n);
    a = norm(up + rt * .35f);
    n = norm(projPlane(-f, a));
    vec3 p1 = j[J_CHEST] - f * .155f - up * (gSeat->hero.mode == PM_SWIM ? .20f : .05f);
    float w = smooth(0, 1, stow);
    p = lerp(p0, p1, w) - (rt + f * .5f) * (.20f * sinf(PI * w));
    q = qlerp(q0, qbasis(a, n), w);
    return true;
  }

