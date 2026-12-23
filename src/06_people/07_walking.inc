// ---- walking, jogging, sprinting ----
struct Move {
  float phase = 0, speed = 0, dir = 0, lean = 0, acc = 0, crouch = 0;
};  // dir: way of travel relative to the facing (strafing, backing up); lean: sideways into a turn; acc: -1 braking .. 1 setting off
// Metres covered by one cycle of two steps. Advance phase by speed * dt * TAU / strideOf(speed) and planted feet stay where they are.
static float strideOf(float v) {
  static const float T[][2] = {{0, 1.32f}, {1.6f, 1.32f}, {2.4f, 1.72f}, {3.9f, 2.45f}, {5.5f, 3.2f}, {7.2f, 3.9f}, {9, 4.5f}};
  return v < 1.6f ? 1.32f : curve(T, 7, v);
}
static vec3 shoulderAt(const BodyIn &b, int q) { return b.pelvis + b.spine * .36f + norm(b.spine + b.up * .5f) * .085f + b.shR * (q ? b.shW : -b.shW); }
static BodyIn moveBody(vec3 p, float yaw, const Move &m, const Look &L, float tm) {
  BodyIn b;
  const bool back = fabsf(m.dir) > 1.95f;
  const float dir = back ? wrapPi(m.dir + PI) : m.dir;
  const vec3 F = yawDir(yaw), U{0, 1, 0}, R_ = cross(F, U), D = yawDir(yaw + dir), H = yawDir(yaw + dir * .55f), HR = cross(H, U);
  b.shW = L.fem ? .158f : .185f;
  const float v = m.speed, st = smooth(.05f, .8f, v), rn = smooth(2.1f, 3.6f, v), sp = smooth(4.4f, 7.f, v), per = strideOf(v),
              cl = std::min(.62f * per, lerp(.84f, .92f, sp)), duty = cl / per, lat = lerp(L.fem ? .062f : .082f, .055f, rn), cr = m.crouch;
  float c0 = m.phase / TAU, cyc = c0 - floorf(c0);
  if (back) cyc = 1 - cyc;
  const float sw = cosf(TAU * cyc), roll = cosf(TAU * (cyc - .30f)), br = sinf(tm * 1.6f);
  float hh = lerp(lerp(.950f, .914f, st), .900f - .008f * sp, rn) -
             st * lerp(.027f * cosf(2 * TAU * (cyc - .06f)), (.034f + .008f * sp) * cosf(2 * TAU * (cyc - duty * .5f)), rn) - .26f * cr -
             .05f * std::max(0.f, -m.acc);
  b.up = norm(U + F * (.05f * rn + .05f * sp + .12f * m.acc + .10f * cr) + R_ * (m.lean * .7f));
  b.pelvis = p + U * hh + HR * (.020f * st * (1 - .5f * rn) * roll) + F * (.02f * rn + .05f * m.acc - .06f * cr) + R_ * (m.lean * .22f);
  b.hipR = norm(HR + H * (lerp(.13f, .24f, rn) * st * sw) + U * (.035f * st * roll));
  b.spine = norm(U + F * (.045f + .045f * st + .11f * rn + .10f * sp + .22f * m.acc + .42f * cr - .03f * L.belly) + R_ * (m.lean * .9f) +
                 F * (.004f * br * (1 - st)));
  b.shR = norm(R_ - F * (lerp(.16f, .34f, rn) * st * sw));
  b.look = norm(F + U * (-.06f - .05f * sp + .05f * cr) + R_ * (m.lean * .3f));
  for (int q = 0; q < 2; q++) {
    const float o = q ? 1.f : -1.f, x1 = lerp(cl * .5f - .055f, cl * .42f, rn), x0 = x1 - cl;
    float c = cyc + (q ? 0 : .5f), x, pt, y = 0;
    c -= floorf(c);
    if (c < duty) {
      float k = c / duty;
      x = x1 - c * per;
      pt = lerp(.30f, .12f, rn) * smooth(.16f, 0, k) - .95f * powf(sat((k - .55f) / .45f), 1.4f);
    } else {
      float u = (c - duty) / (1 - duty), u2 = u * u, u3 = u2 * u, ms = lerp(-.28f, -.85f, rn);
      x = x0 * (2 * u3 - 3 * u2 + 1) + ms * (u3 - 2 * u2 + u) + x1 * (3 * u2 - 2 * u3) + ms * (u3 - u2);
      pt = lerp(-.95f, .30f, smooth(.05f, .80f, u));
      pt = lerp(pt, lerp(-1.35f, .12f, smooth(.25f, .85f, u)), rn);
      y = lerp(.045f * sinf(PI * u), lerp(.21f, .34f, sp) * sinf(PI * powf(u, .72f)), rn);
    }
    float side = lerp(.105f, lat, st);
    x = lerp(q ? -.05f : .06f, x, st);
    pt *= st;
    y *= st;
    vec3 d0 = norm(H + HR * (o * lerp(.26f, .08f, st))), d = d0 * cosf(pt) + U * sinf(pt), up = U * cosf(pt) - d0 * sinf(pt), at;
    float pv = pt < 0 ? .13f : -.06f;
    at = p + D * x + d0 * pv + HR * (o * side) + U * y;
    vec3 an = at - d * pv + up * ANKLE;
    (q ? b.anR : b.anL) = an;
    (q ? b.toeR : b.toeL) = an + d * .15f;
    (q ? b.upR : b.upL) = up;
    (q ? b.kneeR : b.kneeL) = H + HR * (o * .10f);
  }
  for (int q = 0; q < 2; q++) {  // arms swing against the legs; elbows fold as the pace rises
    const float o = q ? 1.f : -1.f, a = q ? -sw : sw, fs = a * st, t = .5f + .5f * a;
    vec3 sh = shoulderAt(b, q), out = R_ * o;
    float fat = .02f + .06f * (L.bulk - 1) + (L.topT == 5 ? .05f : L.topT == 3 ? .025f : 0) + (L.fem ? .015f : 0);
    vec3 w = F * (.055f + (fs > 0 ? .21f : .18f) * fs + .06f * cr) - U * (.525f - .075f * std::max(0.f, fs) - .03f * fabsf(fs) - .004f * br * (1 - st)) +
             out * (.045f + fat - .03f * std::max(0.f, fs)),
         bk = lerp(F * -.17f - U * .31f + out * .07f, F * -.27f - U * .25f + out * .06f, sp),
         fw = lerp(F * .31f - U * .13f - out * .07f, F * .36f + U * .02f - out * .09f, sp), r = lerp(bk, fw, t) - U * (.07f * sinf(PI * t));
    vec3 fd = lerp(w, r, rn);
    (q ? b.haR : b.haL) = sh + fd;
    (q ? b.elbR : b.elbL) = F * lerp(-1.f, -.7f, rn) - U * lerp(.35f, .55f, rn) + out * .35f;
    if (rn > .5f) (q ? b.pmR : b.pmL) = restPalm(norm(fd + F * .3f), F, b.spine, q) * .105f;
  }
  return b;
}
static Skel sized(Skel k, vec3 p, float s) {
  if (s != 1)
    for (auto &q : k.j) q = p + (q - p) * s;
  return k;
}  // a taller or shorter person, feet on the same spot

// ---- pedestrians ----
// Pose from a walk phase. react throws the hands up (0..1), cheer celebrates, sit folds the legs.
static Skel walkSkel(vec3 p, float yaw, float phase, float speed, float react, float cheer, bool sit, const Look &L, int seed) {
  if (speed > 2.1f && !sit) {
    Move m;
    m.phase = phase;
    m.speed = speed;
    return sized(solveBody(moveBody(p, yaw, m, L, gTime + seed)), p, L.scale);
  }  // running people: see strideOf for the phase
  BodyIn b;
  const vec3 F = yawDir(yaw), U{0, 1, 0}, R_ = cross(F, U);
  const float st = sit ? 0 : smooth(.05f, .7f, speed), idle = 1 - st, sc = L.scale, tm = gTime + seed * 1.7f;
  const int kind = seed % 5;
  b.shW = L.fem ? .158f : .185f;
  // the phase runs 4.75 rad per metre, so a planted foot travels back exactly as fast as the body moves on
  const float per = TAU / 4.75f / sc, duty = .62f, c0 = phase / TAU;
  float cyc = c0 - floorf(c0), sw = cosf(TAU * cyc);
  float lat = L.fem ? .062f : .082f;
  float hh = lerp(.950f, .913f - .027f * cosf(2 * TAU * (cyc - .06f)), st) - .085f * react, wt = idle * (kind & 1 ? 1.f : -1.f),
        sway = .006f * sinf(tm * .9f) * idle;
  cheer = sat(cheer * 1.8f);
  float beat = sinf(tm * 8.5f);
  hh -= cheer * (.045f + .035f * beat);
  b.up = U;
  b.pelvis = p + U * hh + R_ * (.020f * st * cosf(TAU * (cyc - .30f)) + .045f * wt * (1 - cheer) + sway) - F * (react * .10f - .01f * st);
  b.hipR = norm(R_ + F * (.13f * st * sw + .10f * wt) + U * (.035f * st * cosf(TAU * (cyc - .30f)) + .05f * wt));
  b.spine = norm(U + F * (.045f + .045f * st - .03f * L.belly - react * .22f + cheer * .02f) - R_ * (.045f * wt * (1 - cheer)));
  b.shR = norm(R_ - F * (.16f * st * sw + .06f * wt));
  float lk = .32f * sinf(tm * .37f) + .12f * sinf(tm * 1.1f);
  b.look = norm(F + U * (-.06f + react * .05f) + R_ * (lk * (1 - st * .75f) * (1 - react)));
  if (sit) {
    Ground g = W.ground(p.x + F.x * .5f, p.z + F.z * .5f, p.y - .05f);
    float gy = std::max(g.y, p.y - .52f) - p.y;
    b.pelvis = p + U * .115f - F * .02f;
    b.spine = norm(U + F * .22f);
    b.hipR = b.shR = R_;
    for (int q = 0; q < 2; q++) {
      float o = q ? 1.f : -1.f;
      vec3 a = p + F * (.44f - .06f * q) + R_ * (o * .13f) + U * (gy + ANKLE);
      (q ? b.anR : b.anL) = a;
      (q ? b.toeR : b.toeL) = a + norm(F + R_ * (o * .25f)) * .15f;
      (q ? b.kneeR : b.kneeL) = U + F * .4f + R_ * (o * .15f);
    }
  } else
    for (int q = 0; q < 2; q++) {
      float o = q ? 1.f : -1.f, c = cyc + (q ? 0 : .5f);
      c -= floorf(c);
      const float x1 = duty * per * .5f - .055f, x0 = x1 - duty * per;
      float x, pt, y = 0;
      if (c < duty) {
        x = x1 - c * per;
        pt = .30f * smooth(.10f, 0, c) - .95f * powf(sat((c - .36f) / (duty - .36f)), 1.4f);
      } else {
        float u = (c - duty) / (1 - duty), u2 = u * u, u3 = u2 * u, ms = -.28f;
        x = x0 * (2 * u3 - 3 * u2 + 1) + ms * (u3 - 2 * u2 + u) + x1 * (3 * u2 - 2 * u3) + ms * (u3 - u2);
        pt = lerp(-.95f, .30f, smooth(.05f, .80f, u));
        y = .045f * sinf(PI * u);
      }
      float side = lerp(L.fem ? .085f : .105f, lat, st), rx = -.10f * react * q + .03f * react * !q;
      x = lerp((q == (kind & 1) ? -.005f : .035f) + rx * 2, x, st);
      pt *= st;
      y *= st;
      vec3 d0 = norm(F + R_ * (o * lerp(.26f, .10f, st))), d = d0 * cosf(pt) + U * sinf(pt), up = U * cosf(pt) - d0 * sinf(pt);
      float pv = pt < 0 ? .13f : -.06f;
      vec3 at = p + F * x + d0 * pv + R_ * (o * side) + U * y, an = at - d * pv + up * ANKLE;
      (q ? b.anR : b.anL) = an;
      (q ? b.toeR : b.toeL) = an + d * .15f;
      (q ? b.upR : b.upL) = up;
      (q ? b.kneeR : b.kneeL) = F + R_ * (o * .10f);
    }
  vec3 ch = b.pelvis + b.spine * .36f + norm(b.spine + U * .5f) * .085f, hd = b.pelvis + b.spine * .36f + U * .305f + F * .03f;
  bool pock = !L.bag && !L.hold && (L.topT == 1 || L.topT == 5) && kind < 3;
  for (int q = 0; q < 2; q++) {
    float o = q ? 1.f : -1.f, a = q ? -sw : sw;
    const bool load = q && (L.bag == 2 || L.bag == 3);
    vec3 sh = ch + b.shR * (o * b.shW), out = R_ * o, h, pm{}, el = -F - U * .35f + out * .35f;
    float fat = .02f + .06f * (L.bulk - 1) + (L.topT == 5 ? .05f : L.topT == 3 ? .025f : 0) + (L.fem ? .015f : 0);
    float fs = a * st;
    h = sh + F * (.055f + (fs > 0 ? .21f : .18f) * fs) - U * (.525f - .075f * std::max(0.f, fs) - .03f * fabsf(fs)) +
        out * (.045f + fat - .03f * std::max(0.f, fs));
    if (sit) {
      h = b.pelvis + F * .33f + out * .11f + U * .10f;
      el = -F * .3f - U + out * .5f;
      pm = -U * .07f;
    }
    if (pock) {
      h = b.pelvis + out * .165f + F * .10f - U * .015f;
      el = -F + out * .8f;
      pm = -out * .07f;
    } else if (idle > .5f && !sit && !L.hold && L.bag < 2) {
      if (kind == 2) {
        h = q ? ch - R_ * .115f + F * .185f - U * .145f : ch + R_ * .085f + F * .165f - U * .205f;
        el = -U + out * .7f + F * .1f;
        pm = -F * .07f;
      }  // arms folded
      else if (kind == 4) {
        h = b.pelvis + out * .19f + U * .07f + F * .04f;
        el = out - F * .5f;
        pm = -out * .07f;
      }  // hands on hips
    }
    if (L.hold == 1 && !q) {
      h = hd - R_ * .150f + F * .015f - U * .060f;
      pm = R_ * .075f - U * .01f;
      el = -U - R_ * .55f + F * .2f;
    }
    if (L.hold == 2 && !q) {
      h = ch - R_ * .13f + F * (.20f + .01f * sw * st) - U * .16f;
      pm = R_ * .07f;
      el = -U - R_ * .3f - F * .3f;
    }
    if (load) {
      h = sh + out * (.075f + fat) - U * .535f + F * (.03f + .06f * fs);
    }
    if (react > .02f) {
      float k = smooth(0, .8f, react) * (load ? .25f : 1);
      h = lerp(h, sh + F * .33f + U * (.06f + .05f * o) + out * .06f, k);
      if (k > .5f) pm = norm(F + U * .25f) * .07f;
      el = lerp(el, -U + out * .8f, k);
    }
    if (cheer > .02f) {
      vec3 t;
      int v = seed % 3;
      if (v == 0) {
        t = sh + U * (.44f + .05f * beat) + out * (.16f + .04f * beat) + F * .10f;
        if (cheer > .5f) pm = F * .07f;
      } else if (v == 1) {
        t = ch + F * .33f - U * .03f + out * (.035f + .10f * sat(sinf(tm * 21) * .8f + .4f));
        if (cheer > .5f) pm = -out * .07f;
      } else if (q) {
        t = sh + U * (.42f + .08f * beat) + F * .14f + out * .05f;
        if (cheer > .5f) pm = -out * .12f;
      } else
        t = lerp(h, sh + F * .20f - U * .30f, .6f);
      if (load) {
        t = h;
        pm = {};
      }
      h = lerp(h, t, cheer);
      el = lerp(el, F * .25f + out - U * .4f, cheer);
    }
    (q ? b.haR : b.haL) = h;
    (q ? b.elbR : b.elbL) = el;
    (q ? b.pmR : b.pmL) = pm;
  }
  Skel k = solveBody(b);
  if (sc != 1)
    for (auto &q : k.j) q = p + (q - p) * sc;
  return k;
}
