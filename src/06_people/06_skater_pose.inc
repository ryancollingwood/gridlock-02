// ---- skater pose: a vector of parameters, every one eased toward a target ----
// Feet are given on the deck: along the board, height over the grip, across toward the toes, then yaw toward the nose, pitch (toe up) and roll.
enum PoseP {
  P_CROUCH,
  P_BEND,
  P_TILT,
  P_TWIST,
  P_HIPTW,
  P_SHX,
  P_SHZ,
  P_LX,
  P_LY,
  P_LZ,
  P_LYAW,
  P_LPIT,
  P_LROL,
  P_RX,
  P_RY,
  P_RZ,
  P_RYAW,
  P_RPIT,
  P_RROL,
  P_ALX,
  P_ALY,
  P_ALZ,
  P_ARX,
  P_ARY,
  P_ARZ,
  P_GRAB,
  P_N
};
struct Pose {
  float v[P_N] = {};
  float &operator[](int i) { return v[i]; }
  float operator[](int i) const { return v[i]; }
};
static Pose restPose() {
  Pose p;
  p[P_CROUCH] = .15f;
  p[P_BEND] = .20f;
  p[P_TWIST] = .55f;
  p[P_HIPTW] = .12f;
  p[P_LX] = .20f;
  p[P_RX] = -.25f;
  p[P_LYAW] = .50f;
  p[P_RYAW] = .06f;
  p[P_ALX] = .14f;
  p[P_ALY] = -.46f;
  p[P_ALZ] = .12f;
  p[P_ARX] = -.12f;
  p[P_ARY] = -.47f;
  p[P_ARZ] = .10f;
  return p;
}
static float deckRise(float x) {
  float a = fabsf(x);
  return a > .245f ? powf((std::min(a, BOARD_HALF) - .245f) / .16f, 1.5f) * .062f : 0.f;
}
// Board frame: F toward the front (left) foot, U out of the deck, T = toe side. `body` is the up axis the rider balances around.
static Skel skaterSkel(const Pose &p, vec3 board, quat bq, vec3 body, vec3 look, vec3 grabPt) {
  vec3 F = qrot(bq, {1, 0, 0}), U = qrot(bq, {0, 1, 0}), T = qrot(bq, {0, 0, 1});
  BodyIn b;
  vec3 top = board + U * DECK_Y;
  vec3 Bt = norm(projPlane(T, body)), Bf = norm(cross(body, Bt));
  if (dot(Bf, F) < 0) Bf = -Bf;
  auto foot = [&](const float *q, vec3 &an, vec3 &toe, vec3 &up) {  // pitching pivots on the ball or the heel; a standing foot follows the kick of the deck
    float on = smooth(.09f, .01f, fabsf(q[1])), r0 = deckRise(q[0] - .035f), r1 = deckRise(q[0] + .035f), rl = q[5] - on * atanf((r1 - r0) / .07f),
          sp = sinf(q[4]), cp = cosf(q[4]);
    vec3 d0 = norm(T * cosf(q[3]) + F * sinf(q[3])), n = norm(U * cosf(rl) + F * sinf(rl));
    d0 = norm(projPlane(d0, n));
    vec3 c = top + F * q[0] + U * (q[1] + on * (.006f + std::max(r0, r1) * .8f)) + T * q[2], d = d0 * cp + n * sp;
    up = n * cp - d0 * sp;
    float pv = q[4] < 0 ? .065f : -.105f;
    vec3 at = c + d0 * pv;
    an = at - d * (pv + .055f) + up * ANKLE;
    toe = an + d * .15f;
  };
  foot(&p.v[P_LX], b.anL, b.toeL, b.upL);
  foot(&p.v[P_RX], b.anR, b.toeR, b.upR);
  float cr = p[P_CROUCH], h = lerp(.845f, .36f, cr);
  vec3 mid = top + U * ANKLE;
  float ht = p[P_HIPTW], tw = p[P_TWIST], bd = p[P_BEND];
  b.up = norm(body - Bf * p[P_TILT] * .6f);
  b.hipR = norm(-Bf * cosf(ht) + Bt * sinf(ht));
  b.pelvis = mid + body * h - (Bt * cosf(ht) + Bf * sinf(ht)) * (.04f + .19f * cr) + Bf * p[P_SHX] + Bt * p[P_SHZ];
  for (int it = 0; it < 4; it++)
    for (int q = 0; q < 2; q++) {
      vec3 hp = b.pelvis + b.hipR * (q ? .095f : -.095f) - b.up * .03f, d = (q ? b.anR : b.anL) - hp;
      float l = len(d);
      if (l > .842f) b.pelvis += d * (1 - .842f / l);
    }  // never leave a foot out of reach
  vec3 fd = norm(Bt * cosf(tw * .8f) + Bf * sinf(tw * .8f));
  b.spine = norm(body * cosf(bd) + fd * sinf(bd) - Bf * p[P_TILT]);
  b.shR = norm(projPlane(-Bf * cosf(tw) + Bt * sinf(tw), b.spine));
  float g = sat(fabsf(p[P_GRAB])), go = sgn(dot(grabPt - board, T));
  bool rt = p[P_GRAB] > 0;
  vec3 gw = grabPt + T * (go * .024f) + U * .060f;  // wrist just outside the edge, fingers under the deck
  for (int it = 0; it < 6 && g > .01f; it++) {
    vec3 sh = b.pelvis + b.spine * .36f + norm(b.spine + b.up * .5f) * .085f + b.shR * (rt ? .185f : -.185f), d = gw - sh;
    float e = std::max(0.f, len(d) - .535f) * g;
    d = norm(d);
    b.pelvis += d * (e * .55f);
    b.spine = norm(b.spine + projPlane(d, b.spine) * (e * 1.5f));
    b.shR = norm(projPlane(b.shR + d * (rt ? e : -e), b.spine));
  }  // the body folds until the arm is long enough
  {
    vec3 f = norm(cross(body, b.shR)), v = norm(projPlane(look, body));
    float a = atan2f(dot(cross(v, f), body), dot(f, v)), m = clampf(a, -1.25f, 1.25f);
    b.look = norm((f * cosf(m) + cross(f, body) * sinf(m)) * len(projPlane(look, body)) + body * dot(look, body));
  }  // the neck only turns so far
  vec3 ch = b.pelvis + b.spine * .36f + norm(b.spine + b.up * .5f) * .085f, sl = ch - b.shR * .185f, sr = ch + b.shR * .185f;
  b.haL = sl + Bf * p[P_ALX] + body * p[P_ALY] + Bt * p[P_ALZ];
  b.haR = sr + Bf * p[P_ARX] + body * p[P_ARY] + Bt * p[P_ARZ];
  if (g > .01f) {
    vec3 &ha = rt ? b.haR : b.haL;
    ha = lerp(ha, gw, g);
    if (g > .5f) (rt ? b.pmR : b.pmL) = T * (-go * .118f);
  }
  vec3 tl = norm(b.toeL - b.anL), trr = norm(b.toeR - b.anR);
  b.kneeL = projPlane(tl, U) - Bf * .12f + body * .1f;
  b.kneeR = projPlane(trr, U) + Bf * .02f + body * .1f;
  b.elbL = -Bt * .7f - body * .7f + Bf * .35f;
  b.elbR = -Bt * .7f - body * .7f - Bf * .35f;
  return solveBody(b);
}

