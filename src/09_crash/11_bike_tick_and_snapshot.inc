  // ---- everything the drawing needs that is not physics ----
  void dress() {
    float asp = fabsf(b.s), still = c.driver >= 0 && asp < .9f && b.mode == BM_ROLL ? 1.f : 0;
    bool air_ = b.mode == BM_AIR;
    auto &e = b.ex;
    e[BX_KICK] = damp(e[BX_KICK], b.mode == BM_TUMBLE ? 0 : c.driver < 0 ? 1.f : still * -1.f, 9, dt);
    e[BX_CROUCH] = damp(e[BX_CROUCH], air_ ? .12f + .5f * sat(1 - b.tl * 3) : std::max(b.crouch, sat((b.comp[1] / g.susR - .45f) * 1.3f) * .6f), 14, dt);
    e[BX_BACK] = damp(e[BX_BACK], b.man > 0 ? 1.f : b.man < 0 ? -.8f : c.in.brk > .5f && asp > 3 ? .25f : 0, 8, dt);
    bool pedal = bmx && b.mode == BM_ROLL && c.in.thr > 0 && c.driver >= 0 && !b.man && b.crouch <= 0;
    e[BX_RISE] = damp(e[BX_RISE],
                      bmx                                      ? (pedal && asp > 8.5f           ? .85f
                                                                  : b.mode != BM_ROLL || !pedal ? (asp > 1.2f || b.mode != BM_ROLL ? 1.f : 0)
                                                                  : asp < 4                     ? 1.f
                                                                                                : .45f)
                      : air_                                   ? .8f
                      : b.mode == BM_ROLL && fabsf(b.vy) > .7f ? .5f
                                                               : 0,
                      7, dt);
    e[BX_TUCK] = damp(e[BX_TUCK], bmx || b.man ? 0 : sat((asp - 16) / 18) * (c.in.brk > 0 ? 0 : 1.f), 3, dt);
    if (bmx) {
      float level = PI * roundf(b.crank / PI);
      if (pedal)
        b.crank += std::max(3.5f, asp / s.wheelR / 2.5f) * dt;
      else
        b.crank = damp(b.crank, level, 9, dt);
      e[BX_CRANK] = b.crank;
    }
    if (b.pose == BZ_TABLE)
      e[BX_TABLE] = smooth(0, 1, e[BX_POSE]) * (b.yawV < -.5f || c.in.steer < 0 ? -1.f : 1.f);
    else
      e[BX_TABLE] = damp(e[BX_TABLE], 0, 12, dt);
    if (b.pose == BZ_XUP) e[BX_BARS] = smooth(0, 1, e[BX_POSE]) * 2.5f;
    if (!air_) {
      e[BX_POSE] = std::max(0.f, e[BX_POSE] - dt / .15f);
      if (b.pose == BZ_XUP && e[BX_POSE] <= 0) e[BX_BARS] = 0;
    }
    if (e[BX_POSE] <= 0) b.pose = b.barGo - e[BX_BARS] > .1f ? BZ_BARSPIN : b.whipGo - e[BX_WHIP] > .1f ? BZ_WHIP : 0;
    float vis = c.driver < 0 ? .28f
                : asp > .8f  ? atanf(b.yawV * L() / std::max(asp, 1.2f) * sgn(b.s)) - b.lnV * .05f * sat(asp / 6) - b.slip * .5f
                             : c.in.steer * .45f;
    if (air_ || b.mode == BM_GRIND) vis = c.in.steer * .15f;
    c.steer = damp(c.steer, clampf(vis, -t.steer, t.steer), 14, dt);
    c.lean = b.ln + b.bank;
    b.cam = lerpAng(b.cam,
                    len(flat(c.v)) > 2 && b.mode != BM_TUMBLE ? atan2f(c.v.z, c.v.x) + (b.mode == BM_ROLL && b.s < 0 && !b.rev ? PI : 0)
                    : b.mode == BM_ROLL                       ? b.yaw
                                                              : b.cam,
                    1 - expf(-(b.vert ? 1.f : 7.f) * dt));
    bool burn = b.burn > 0;
    c.spin[0] += b.s / s.wheelR * dt;
    c.spin[2] += (burn ? 45.f : b.slid ? 0 : b.s / s.wheelR + (air_ && !bmx ? c.in.thr * 20 : 0)) * dt;
    c.spin[1] = c.spin[0];
    c.spin[3] = c.spin[2];
    c.susp[0] = c.susp[1] = sat(b.comp[0] / g.susF);
    c.susp[2] = c.susp[3] = sat(b.comp[1] / g.susR);
    c.slip[2] = burn ? 1 : fabsf(b.slip);
    c.thr = std::max(0.f, c.in.thr);
    if (!bmx) {
      static const float GR[] = {.24f, .40f, .56f, .72f, .87f, 1.02f};
      int n = k == 2 ? 1 : k == 1 ? 5 : 6;
      float f = k == 2 ? sat(asp / s.vmax) : asp / s.vmax;
      int gear = 0;
      while (gear + 1 < n && f > GR[gear + 6 - n] * .92f) gear++;
      if (gear + 1 != c.gear) {
        if (gear + 1 > c.gear && me) bikeSfx(c, SX_SHIFT, .16f, 1.2f);
        c.gear = gear + 1;
      }
      float hi = k == 0   ? 11500.f
                 : k == 1 ? 5600.f
                          : 8200.f,
            lo = k == 1 ? 850.f : 1300.f,
            want = burn   ? hi * .85f
                   : air_ ? lo + (hi - lo) * (.35f + .6f * c.thr)
                          : lo + (hi - lo) * std::min(1.f, k == 2 ? .35f * c.thr + f * .6f : f / GR[gear + 6 - n]);
      c.rpm = damp(c.rpm, c.engine ? want : 0, 9, dt);
    }
    c.lights = (c.lights & VL_FIRE) | (c.in.brk > .1f || (c.in.hand && !bmx) ? VL_BRAKE : 0) | ((gEnv.lamps() || (c.engine && !bmx)) && c.driver >= 0 && !bmx ? VL_HEAD : 0) |
               (c.in.horn ? VL_HORN : 0);
  }

  void run() {
    if (b.gen != c.gen) {
      b = Bike();
      b.gen = c.gen;
      b.yaw = b.cam = c.yaw();
      b.s = dot(c.v, F());
      b.lastV = c.v;
      b.lastP = c.p;
      b.lastQ = c.q;
      b.comp[0] = BIKE_SAG * g.susF;
      b.comp[1] = BIKE_SAG * g.susR;
      b.crank = PI;
    }
    if (len(c.p - b.lastP) > 2 || fabsf(c.q.x * b.lastQ.x + c.q.y * b.lastQ.y + c.q.z * b.lastQ.z + c.q.w * b.lastQ.w) < .9995f) {
      b.yaw = c.yaw();
      if (b.mode != BM_TUMBLE) {
        b.mode = BM_ROLL;
        b.th = 0;
        b.ln = 0;
        b.thV = b.lnV = 0;
        b.man = 0;
        b.vert = false;
        b.rail = -1;
        b.off = 0;
      }
    }  // somebody moved it
    vec3 dv = c.v - b.lastV;
    if (len(dv) > .01f || len(c.w - b.lastW) > 2) {
      if (b.mode == BM_TUMBLE)
        b.sleep = 0;
      else {
        b.s += dot(dv, F());
        b.vl += dot(dv, Rt());
        b.vy += dv.y;
        if (bikeThrows(c, dv) || len(c.w - b.lastW) > 4) thrown(len(dv), "Knocked off!", {0, 1, 0}, len(c.w) > .5f ? c.w : F() * (sgn(dot(dv, Rt())) * 4));
      }
    }  // somebody hit it
    if (b.mode == BM_TUMBLE && c.driver >= 0) {
      b.fling = {0, 0, 0};
      b.over = -1;
      if (b.sleep > .1f || len(c.v) < 2) {
        b.yaw = c.yaw();
        b.mode = BM_ROLL;
        b.th = b.ln = b.thV = b.lnV = b.bank = b.s = b.vl = b.vy = 0;
        const float lie = W.ground(c.p.x, c.p.z, c.p.y + 1).y;
        c.p.y = clampf(c.p.y, lie, lie + .18f);
        c.v = c.w = {0, 0, 0};
        b.comp[0] = BIKE_SAG * g.susF;
        b.comp[1] = BIKE_SAG * g.susR;
        ease();
      }
    }  // picked up again
    if (c.driver < 0 && b.mode != BM_TUMBLE) {
      b.rest += dt;
      if (b.rest > .30f && (len(c.v) > 2.2f || b.mode != BM_ROLL)) {
        c.w = F() * 1.5f;
        b.mode = BM_TUMBLE;
        b.sleep = 0;
      }
    } else
      b.rest = 0;
    bool asleep = c.driver < 0 && b.mode == BM_ROLL && fabsf(b.s) < .05f && fabsf(b.vy) < .05f && b.off <= 0 && b.restill > .6f;
    if (c.driver < 0 && b.mode == BM_ROLL && fabsf(b.s) < .05f)
      b.restill += dt;
    else
      b.restill = 0;
    b.barAsk = hit(K_KICK) ? .22f : b.barAsk - dt;
    b.whipAsk = hit(K_HEEL) ? .22f : b.whipAsk - dt;  // a tap just before take-off still counts
    if (!asleep) switch (b.mode) {
        case BM_ROLL:
          roll();
          break;
        case BM_QUARTER:
          quarter();
          break;
        case BM_AIR:
          air();
          break;
        case BM_GRIND:
          grind();
          break;
        case BM_WALL:
          wall();
          break;
        default:
          tumble();
      }
    if (b.mode != BM_TUMBLE) {
      if (!(b.mode == BM_AIR && b.vert) && b.mode != BM_WALL) pose();
      c.w = {0, -b.yawV, 0};
    }
    dress();
    water();
    if (!(fabsf(c.p.x) < 1e5f && fabsf(c.p.y) < 1e5f && fabsf(c.p.z) < 1e5f && fabsf(c.q.w) <= 1.01f && fabsf(b.s) < 1e4f)) {
      const vec3 at = b.lastP;
      b = Bike();
      b.gen = c.gen;
      c.p = at;
      c.v = c.w = {0, 0, 0};
      c.q = quat();
    }
    b.lastP = c.p;
    b.lastV = c.v;
    b.lastW = c.w;
    b.lastQ = c.q;
  }
  void water() {
    float wy = waterY(c.p.x, c.p.z);
    if (c.p.y > wy - .15f) return;
    if (fordAt(c.p)) {  // he stays on
      const float v = len(flat(c.v));
      c.v -= flat(c.v) * std::min(.5f, (.6f + .1f * v) * dt);
      if (v > 2 && debris.r.chance(.3f)) fx.wake({c.p.x, wy, c.p.z}, flat(c.v), .3f);
      return;
    }
    if (c.driver >= 0) {
      fx.splash({c.p.x, wy, c.p.z}, 3);
      bikeSfx(c, SX_SPLASH, .8f);
      gEvents.push(EV_SPLASH, c.p, len(c.v), c.id, c.driver);
      thrown(len(c.v), "Splash!", {0, 0, 0}, {.5f, 0, .5f});
    }
    c.engine = false;
    c.v *= expf(-2.5f * dt);
    c.w *= expf(-2 * dt);
    if (c.p.y < wy - 6) c.v = {0, 0, 0};
  }
};
static void bikeStep(Vehicle &c, float dt) {
  {
    const Turn turn(isPlayer(c.driver) ? seatOf(c.driver) : *gSeat);  // his tricks count for him
    BikeSim(c, gBikes[c.id], dt).run();
  }
  for (Seat &q : seats())
    if (q.bikeKeys.id == c.id) memset(q.bikeKeys.in.hit, 0, sizeof q.bikeKeys.in.hit);
}
static int bikeFlags(const Vehicle &c) {  // Snap::flags for whoever rides it
  const Bike &b = gBikes[c.id];
  if (b.gen != c.gen) return SNF_GROUND;
  int f = b.mode == BM_ROLL || b.mode == BM_QUARTER ? SNF_GROUND : 0;
  if (b.mode == BM_GRIND) f |= SNF_GRIND | (b.rail >= 0 && W.rails[b.rail].surf == SF_METAL ? SNF_METAL : 0);
  if (b.mode == BM_WALL) f |= SNF_GRIND;
  if (b.man) f |= SNF_MANUAL;
  if (b.mode == BM_TUMBLE) f |= SNF_BAIL;
  if (c.in.brk > .1f) f |= SNF_BRAKE;
  return f;
}
static void bikeWrite(const Vehicle &c, VehS &o) {
  Bike &b = gBikes[c.id];
  if (c.mode == VM_SIM && b.gen == c.gen) {
    for (int i = 0; i < BX_N; i++) o.ex[i] = b.ex[i];
    o.pose = (int16_t)b.pose;
    return;
  }
  const VehSpec &s = c.s();
  o.susp[0] = o.susp[1] = o.susp[2] = o.susp[3] = BIKE_SAG;
  if (c.mode == VM_PARKED) {
    o.ex[BX_KICK] = 1;
    o.steer = .30f;
    return;
  }
  float yaw = c.yaw(), sp = len(c.v);
  if (b.gen != c.gen) {
    b = Bike();
    b.gen = c.gen;
    b.railYaw = yaw;
  }
  float om = clampf(wrapPi(yaw - b.railYaw) * 120, -3, 3);
  b.railYaw = yaw;
  b.railLean = damp(b.railLean, atanf(sp * om / BG) * .9f, 5, 1 / 120.f);
  b.yaw = yaw;
  b.s = sp;
  b.lastP = c.p;
  b.lastQ = c.q;
  b.lastV = c.v;
  o.lean = b.railLean;  // on rails: the lean follows from how fast the lane turns
  o.q = qmul(c.q, qaxis({1, 0, 0}, b.railLean));
  o.steer = atanf(om * (s.axF - s.axR) / std::max(sp, 2.f));
  if (s.cls == VC_BICYCLE) {
    o.ex[BX_CRANK] = c.spin[2] / 2.5f;
    o.ex[BX_RISE] = sp > 6 ? .4f : 0;
  } else
    o.ex[BX_TUCK] = sat((sp - 18) / 18);
  o.ex[BX_KICK] = -sat(1.2f - sp);
}
// The whole snapshot entry of a bike, for whoever needs its rider before the garage writes its own.
static VehS bikeSnap(const Vehicle &c) {
  VehS o;
  o.p = c.p;
  o.q = c.q;
  o.col = c.col;
  o.steer = c.steer;
  o.spinF = c.spin[0];
  o.spinR = c.spin[2];
  for (int k = 0; k < 4; k++) o.susp[k] = c.susp[k];
  o.lean = c.lean;
  o.rpm = c.rpm;
  o.kind = (int16_t)c.kind;
  o.gen = c.gen;
  o.broken = c.broken;
  o.lights = c.lights;
  o.driver = (int8_t)c.driver;
  bikeWrite(c, o);
  return o;
}
static vec3 bikePos(const Vehicle &c) {
  const Bike &b = gBikes[c.id];
  return b.gen == c.gen && b.mode == BM_AIR ? c.cg() - vec3{0, c.s().cgY, 0} : c.p;
}  // and where: the wheels swing round the middle in a flip
static float bikeHeading(const Vehicle &c) {
  return gBikes[c.id].gen == c.gen ? gBikes[c.id].cam : c.yaw();
}  // where a camera should look: steady through spins and flips
