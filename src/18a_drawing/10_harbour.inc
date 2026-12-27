// ---- the harbour in motion ---------------------------------------------------
// River traffic, buoys, gulls and the lights of the crossing. Everything here is a function of gTime and gEnv alone, so a replay shows it as it was.
struct Harbor {
  enum { RING, FERRY, TUG, BARGE, SAIL_A, SAIL_B, BUOY_R, BUOY_G, N };
  GpuMesh mesh[N];
  bool built = false;
  struct Run {
    int mesh;
    float x, z0, v, L, B;
  };  // v: metres a second along +z
  void build() {
    built = true;
    for (int i = 0; i < N; i++) {
      Kit k;
      MB m = k.mb();
      if (i == RING) k.tourBoat({0, 0, 0}, 0, 44, 9.5f, 2, 0xf4f4f0, 0x2a7a4a, 16, true);
      if (i == FERRY) k.tourBoat({0, 0, 0}, 0, 32, 9, 2, 0x1f3f8a, 0xf2c21a, 19, true);
      if (i == SAIL_A) k.sailBoat({0, 0, 0}, 0, 11, 3, true);
      if (i == SAIL_B) k.sailBoat({0, 0, 0}, 0, 9, 8, true);
      if (i == TUG) {
        Kit::hull(m, 22, 7.4f, .2f, 1.6f, S(0x7a1f1c, M_METAL, .6f), 0x15161a, 12, .55f, .7f, .85f);
        m.st = S(0x6a4a3a, M_PLAIN, .8f);
        Kit::deckTop(m, 22, 7.4f, -.2f, .55f, .85f, 0, 10);
        m.st = S(0xe8dcc0, M_PLAIN, .5f);
        m.bbox({6, -.2f, -2.2f}, {14, 2.4f, 2.2f}, 4);
        m.bbox({9, 2.4f, -1.8f}, {13.4f, 5.6f, 1.8f}, 4);
        m.st = S(0x24343a, M_METAL, .1f, 0, .9f);
        m.bbox({8.96f, 4.0f, -1.84f}, {13.44f, 5.0f, 1.84f}, 12);
        m.st = S(0x15161a, M_METAL, .6f);
        m.cyl({6.8f, 2.4f, 0}, {6.6f, 6.0f, 0}, .7f, .6f, 14);
        m.st = S(0xf2b01a, M_PLAIN, .5f);
        m.cyl({6.72f, 4.2f, 0}, {6.68f, 4.9f, 0}, .7f, .69f, 14, false);
        m.st = S(0xb8bcbc, M_METAL, .4f);
        m.cyl({11, 5.6f, 0}, {11, 9.4f, 0}, .08f, .04f, 8);
        m.st = S(0x161718, M_RUBBER, .9f);
        for (float z = -2.8f; z < 3; z += 1.4f) m.cyl({21.4f - fabsf(z) * .9f, -.6f, z}, {21.8f - fabsf(z) * .9f, -.6f, z}, .55f, .55f, 12);
      }
      if (i == BARGE) {
        m.st = S(0x5a4038, M_METAL, .85f);
        m.bbox({0, -3, -6}, {52, -.2f, 6});
        m.st = S(0x7a6a4a, M_ROOF, .95f);
        for (float x : {9.f, 21.f, 33.f, 44.f}) m.cyl({x, -.2f, 0}, {x, 3.6f, 0}, 5.6f, .5f, 20);
        m.st = S(0x6a4a40, M_METAL, .85f);
        for (float z : {-5.8f, 5.8f}) m.bbox({0, -.2f, z - .15f}, {52, .7f, z + .15f});
      }
      if (i == BUOY_R || i == BUOY_G) {
        Finish c = S(i == BUOY_R ? 0xb8241c : 0x1f7a44, M_METAL, .5f);
        m.st = c;
        m.cyl({0, -.5f, 0}, {0, .55f, 0}, 1.1f, 1.1f, 18);
        for (int q = 0; q < 4; q++) {
          vec3 d = yawDir(q * PI / 2 + .4f);
          m.cyl(d * .8f + vec3{0, .5f, 0}, d * .22f + vec3{0, 3.1f, 0}, .05f, .05f, 6, false);
          m.quad(d * .5f + vec3{0, 1.7f, 0}, d * .5f + vec3{0, 1.7f, 0}, d * .28f + vec3{0, 2.7f, 0}, d * .28f + vec3{0, 2.7f, 0});
        }
        if (i == BUOY_R)
          m.cyl({0, 1.7f, 0}, {0, 2.7f, 0}, .42f, .06f, 12);
        else
          m.cyl({0, 1.7f, 0}, {0, 2.6f, 0}, .36f, .36f, 12);
        m.cyl({0, 3.0f, 0}, {0, 3.15f, 0}, .3f, .3f, 12);
        m.st = S(0xe8e4d8, M_PLAIN, .4f);
        m.cyl({0, 3.15f, 0}, {0, 3.45f, 0}, .12f, .12f, 10);
      }
      k.edges();
      mesh[i].upload(k.mesh);
    }
  }
  // A lamp seen from anywhere: a small glowing diamond that never shrinks below about a pixel.
  static void bulb(MB &b, vec3 p, vec3 eye, vec3 c, float r, float e) {
    vec3 d = p - eye;
    float l = len(d);
    if (l > 2600) return;
    r = std::max(r, l * .0011f);
    vec3 s = norm(cross(d, vec3{0, 1, 0})) * r, u = norm(cross(s, d)) * r;
    b.st = S(c, M_GLOW, .5f, e);
    b.quad(p - u, p + s, p + u, p - s);
  }
  void wake(MB &b, vec3 p, float dir, float B, float v) {
    b.st = S(0xa8bcc0, M_PLAIN, .5f);
    float y = WATER_Y + .04f;
    for (float s : {-1.f, 1.f}) {
      vec3 a{p.x + s * B * .42f, y, p.z}, c{p.x + s * (B * .42f + v * 2.2f), y, p.z - dir * v * 6};
      b.quad(a, a + vec3{0, 0, dir * .1f}, c, c + vec3{-s * .5f, 0, 0});
    }
    b.st = S(0x93aab0, M_PLAIN, .5f);
    b.quad({p.x - B * .3f, y, p.z}, {p.x + B * .3f, y, p.z}, {p.x + B * .16f, y, p.z - dir * v * 4}, {p.x - B * .16f, y, p.z - dir * v * 4});
  }
  void gulls(MB &b, vec3 eye) {
    float x = eye.x < -300 ? clampf(eye.x, NJ_SHORE + 30, SHORE_W - 30) : eye.x > 1750 ? SHORE_E + 12.f : 1e9f;
    if (x > 1e8f || eye.y > 90) return;
    int k0 = (int)floorf(eye.z / 80);
    for (int k = k0 - 1; k <= k0 + 2; k++)
      for (int i = 0; i < 4; i++) {
        Rng r(k * 97 + i * 13 + 5);
        r.f();
        float R = r.r(9, 26), w = r.r(.28f, .45f) * (r.chance(.5f) ? 1 : -1), h = r.r(7, 24), a = r.r(0, TAU) + gTime * w;
        vec3 c{x + r.r(-24, 24), h + sinf(gTime * .3f + i) * 1.6f, k * 80 + r.r(0, 80)}, p = c + vec3{cosf(a) * R, 0, sinf(a) * R};
        if (len(p - eye) > 170) continue;
        vec3 f = vec3{-sinf(a), 0, cosf(a)} * sgn(w), s{-f.z, 0, f.x};
        float gl = sinf(gTime * .5f + i * 2 + k), fl = gl > .1f ? sinf(gTime * 9 + i) * .5f : .16f;
        vec3 up{0, 1, 0}, in = s * (.3f * sgn(w)) + up;
        b.st = S(0xf0efe8, M_PLAIN, .7f);
        b.ball(p, {.09f, .08f, .09f}, 7, 5);
        b.quad(p + f * .32f + in * .01f, p - s * .07f, p - f * .34f, p + s * .07f);
        for (float q : {-1.f, 1.f}) {
          vec3 o = norm(s * q + up * fl), t = norm(s * q - up * (.18f + fl * .5f) - f * .35f), e = p + o * .42f;
          b.st = S(0xc4c8ca, M_PLAIN, .7f);
          b.quad(p + f * .13f, p - f * .12f, e - f * .08f, e + f * .15f);
          b.st = S(0xb4b8bc, M_PLAIN, .7f);
          b.quad(e + f * .15f, e - f * .08f, e + t * .5f - f * .02f, e + t * .5f + f * .02f);
        }
      }
  }
  void draw(MB &b, const View &v, bool ships = true) {
    if (!built) build();
    static const Run run[] = {{RING, -880, 300, 5.2f, 44, 9.5f},     {FERRY, -960, -500, -7.5f, 32, 9},    {TUG, -1020, 700, 2.6f, 22, 7.4f},
                              {RING, -1000, -1300, -5.0f, 44, 9.5f}, {SAIL_A, -920, -200, 1.8f, 11, 3.3f}, {SAIL_B, -1060, 120, -1.5f, 9, 2.7f},
                              {SAIL_A, -850, 560, -1.7f, 11, 3.3f},  {SAIL_B, -1080, -620, 1.6f, 9, 2.7f}, {FERRY, 1985, 200, 6.4f, 32, 9}};
    float n = gEnv.night();
    for (auto &r : run) {
      if (!ships) break;
      float z = fmodf(r.z0 + r.v * gTime + 1900 + 38000, 3800.f) - 1900, dir = sgn(r.v), t = gTime + r.x;
      vec3 p{r.x, .12f * sinf(t * .8f), z};
      if (len(p - v.eye) > 1700) continue;
      float yaw = dir > 0 ? PI / 2 : -PI / 2;
      bool sail = r.mesh == SAIL_A || r.mesh == SAIL_B;
      mat4 X = mAt(p - vec3{0, 0, dir * r.L * .5f}, yaw) * mQuat(qaxis({1, 0, 0}, sinf(t * .6f) * (sail ? .05f : .012f) + (sail ? .09f : 0.f)));
      R.inst(&mesh[r.mesh], X);
      wake(b, p - vec3{0, 0, dir * r.L * .5f}, dir, r.B, fabsf(r.v));
      if (r.mesh == TUG) R.inst(&mesh[BARGE], mAt(p + vec3{0, 0, dir * (r.L * .5f + .5f)}, yaw));
      if (n > .05f) {
        vec3 f{0, 0, dir}, s{-dir, 0, 0}, m = p + vec3{0, sail ? 10.f : 9.4f, 0};
        bulb(b, m, v.eye, rgb(0xfff2d8), .1f, n);
        bulb(b, p + f * (r.L * .3f) + s * (r.B * .5f) + vec3{0, 2, 0}, v.eye, rgb(0x20ff70), .08f, n);
        bulb(b, p + f * (r.L * .3f) - s * (r.B * .5f) + vec3{0, 2, 0}, v.eye, rgb(0xff3020), .08f, n);
      }
    }
    for (int i = 0; i < 14; i++) {
      bool red = i & 1;
      vec3 p{red ? -1090.f : -835.f, WATER_Y + .1f * sinf(gTime * .9f + i), -1180 + (i / 2) * 370.f};
      if (len(p - v.eye) > 900) continue;
      R.inst(&mesh[red ? BUOY_R : BUOY_G], mTrans(p) * mQuat(qaxis({sinf((float)i), 0, cosf((float)i)}, .09f * sinf(gTime * 1.1f + i * 2))));
      if (fmodf(gTime + i * .7f, 4.f) < .5f) bulb(b, p + vec3{0, 3.35f, 0}, v.eye, rgb(red ? 0xff3020 : 0x20ff70), .13f, .3f + .7f * n);
    }
    if (ships) gulls(b, v.eye);
    float blink = .35f + .65f * (.5f + .5f * sinf(gTime * 2.2f));
    for (float x : {BR_TOWER_E, BR_TOWER_W})
      for (float s : {-1.f, 1.f})
        for (float q : {-4.f, 4.f}) bulb(b, {x + q, Kit::TOWER_TOP + 3, BR_Z + s * 16.1f}, v.eye, rgb(0xff2818), .28f, blink * (.35f + .65f * n));
    if (n < .02f) return;
    for (float s : {-1.f, 1.f})
      for (float x = Kit::CAB_E - 6; x > Kit::CAB_W + 6; x -= 9.6f)
        bulb(b, {x, Kit::cableY(x) + .75f, BR_Z + s * Kit::cableZ(x)}, v.eye, rgb(0xffe6b8), .17f, n);  // the necklace
    static const struct {
      vec3 p;
      unsigned c;
      float r;
    } lit[] = {{{TOLL_X, NJ_Y + 5.6f, BR_Z - 10}, 0xe8f4ff, 20}, {{TOLL_X, NJ_Y + 5.6f, BR_Z}, 0xe8f4ff, 20}, {{TOLL_X, NJ_Y + 5.6f, BR_Z + 10}, 0xe8f4ff, 20},
               {{NJ_YARD.x, 9, NJ_YARD.z}, 0xffd8a0, 34},        {{-1588, NJ_Y + 9, -346}, 0xfff0d8, 30},     {{-1392, NJ_Y + 5, -560}, 0xffe0b0, 18},
               {{-1696, PIT_Y + 14, 600}, 0xfff4e0, 60}};
    for (auto &l : lit)
      if (len(l.p - v.eye) < 190) R.light(l.p, rgb(l.c) * (3 * n), l.r);
    for (float x : {BR_TOWER_E, BR_TOWER_W})
      for (float s : {-1.f, 1.f})
        if (len(vec3{x, 60, BR_Z} - v.eye) < 420)
          R.light({x + 12, bridgeY(x) - 2, BR_Z + s * 20}, rgb(0xd8e8ff) * (5 * n), 90, norm(vec3{-.14f, 1, -s * .05f}), .92f);  // floodlit steel
  }
};
static Harbor harbor;

