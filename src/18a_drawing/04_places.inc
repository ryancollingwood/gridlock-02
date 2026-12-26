// ---- pick-ups, spray shops, the stall, ramps, and the light that marks a spot ----
static mat4 mScale(float k) {
  mat4 m;
  m.m[0] = m.m[5] = m.m[10] = k;
  return m;
}
static constexpr float BEACON_TAG = 777;
// The light itself is additive, so it goes through the particles: put in for one frame, taken out at the start of the next.
static void clearBeacons() {
  auto &ps = fx.ps;
  ps.erase(std::remove_if(ps.begin(), ps.end(), [](const Particle &p) { return p.rot == BEACON_TAG; }), ps.end());
}
static void drawBeacons(MB &b, const View &v, float t) {
  for (auto &q : beacons.list) {
    if (!(q.who >> gSeat->no() & 1)) continue;
    float d = len(q.p - v.eye);
    if (d > 420) continue;
    float beat = .5f + .5f * sinf(t * 3.4f),
          k = sat((d - 1.5f) * .4f) * sat((len(flat(q.p - v.eye)) - q.r * 1.2f - 1) * .4f) *
              lerp(.14f, 1.f, smooth(q.r * .6f, q.r + 3.5f, len(q.p - gSeat->hero.p)));  // never in the lens, and only a hint of it around whoever stands in it

    if (d < 118) {
      float H = 5.5f + q.r;
      for (int i = 0; i < 9; i++) {
        float a = TAU * i / 9 + t * .5f;
        vec3 o{cosf(a) * q.r * .8f, 0, sinf(a) * q.r * .8f};
        Particle p{
            q.p + o + vec3{0, H * .5f - .15f, 0}, {0, H * 25, 0}, 1, 1, .10f + q.r * .30f, .1f, q.col * (.75f * k), .18f + .05f * beat, Fx::SPARK, 0, 0, BEACON_TAG};
        p.s1 = p.s0;
        fx.ps.push_back(p);
      }
    }
    if (d < 160) {
      b.X = mTrans(q.p + vec3{0, .035f, 0});
      b.st = S(q.col, M_GLOW, .5f, .55f + .25f * beat);
      const int N = d < 50 ? 32 : 16;
      float r0 = q.r, r1 = q.r + .09f + .02f * q.r;
      for (int i = 0; i < N; i++) {
        float a = TAU * i / N, c = TAU * (i + 1) / N;
        b.quad({cosf(c) * r0, 0, sinf(c) * r0}, {cosf(c) * r1, 0, sinf(c) * r1}, {cosf(a) * r1, 0, sinf(a) * r1}, {cosf(a) * r0, 0, sinf(a) * r0});
      }
    }
    if (q.arrow) {
      float s = std::max(.34f, d * .011f);
      b.X = mTrans(q.p + vec3{0, 2.6f + s * 2 + .16f * sinf(t * 3), 0}) * mYaw(t * 1.6f);
      b.st = S(q.col, M_GLOW, .5f, .75f);
      for (int i = 0; i < 4; i++) {
        float a = TAU * i / 4, c = TAU * (i + 1) / 4;
        vec3 A{cosf(a) * s, s * .5f, sinf(a) * s}, C{cosf(c) * s, s * .5f, sinf(c) * s};
        uint32_t n = b.vert({0, -s, 0}, norm(A + C), {0, 0});
        b.vert(A, norm(A + C), {0, 0});
        b.vert(C, norm(A + C), {0, 0});
        b.tri(n, n + 1, n + 2);
        uint32_t m = b.vert({0, s * .5f, 0}, {0, 1, 0}, {0, 0});
        b.vert(C, {0, 1, 0}, {0, 0});
        b.vert(A, {0, 1, 0}, {0, 0});
        b.tri(m, m + 1, m + 2);
      }
    }
  }
  b.X = mat4();
}

// ---- painted signs of our own ----
static vec4 tSpraySign, tSurplus, tTapeLabel, tWanted, tLottSign, tMotors;
static void paintPlaces() {
  tSpraySign = gAtlas.add(512, 112, [](Paint &p) {
    p.all(0x14233a);
    for (int i = 0; i < 9; i++) p.disc(i % 3 == 0 ? 0xe8467c : i % 3 == 1 ? 0x2fb8a6 : 0xf5b52a, 24 + i * 58.f, i & 1 ? 26 : 88, 20 + i % 4 * 5.f, -1, .55f);
    p.text("NO QUESTIONS", F_FUTURA, 60, 256, 68, 0xfdf6e0, 480, 0, 0x14233a, 9);
    p.text("AUTO PAINT  *  IN & OUT  *  CASH", F_HELV, 21, 256, 24, 0xf5b52a, 480, 0, 0x14233a, 6);
  });
  tSurplus = gAtlas.add(384, 96, [](Paint &p) {
    p.all(0x3d4a2c);
    p.frame(0xe8dfb8, 5, 3);
    p.text("SAL'S SURPLUS", F_IMPACT, 46, 192, 60, 0xe8dfb8, 350);
    p.text("FELL OFF AN ARMY", F_HELV, 19, 192, 22, 0xe0b84a, 350);
  });
  tTapeLabel = gAtlas.add(128, 48, [](Paint &p) {
    p.all(0xf6f1df);
    p.fill(0xe8467c, 0, 36, 128, 12);
    p.text("SK8 '02", F_MARK, 28, 64, 18, 0x1c2a6a, 118);
  });
  tWanted = gAtlas.add(256, 320, [](Paint &p) {
    p.all(0x2f4a3a);
    p.frame(0x9a7a4a, 7, 14);
    p.text("LORRAINE'S", F_MARK, 34, 128, 282, 0xf6f1df, 220);
    p.text("ADOPTION LIST", F_MARK, 26, 128, 250, 0xf5b52a, 220);
    static const char *l[] = {"a sporty one",          "a long one",      "a loud one",         "something with a siren",
                              "two wheels, big heart", "a van. any van.", "a bus (long story)", "a truck. with a hat."};
    for (int i = 0; i < 8; i++) p.text(l[i], F_MARK, 20, 34, 214 - i * 25.f, 0xe8e6da, 200, -1);
  });
  tMotors = gAtlas.add(192, 256, [](Paint &p) {
    p.all(0xf5c22a);
    p.frame(0x141414, 6, 7);
    p.text("MURRAY'S", F_IMPACT, 40, 96, 206, 0x141414, 164);
    p.text("MOTORS", F_IMPACT, 40, 96, 162, 0x141414, 164);
    p.fill(0xb3141b, 18, 142, 156, 6);
    p.text("ONE OWNER.", F_HELV, 19, 96, 112, 0x141414, 160);
    p.text("SEVERAL NAMES.", F_HELV, 19, 96, 88, 0x141414, 160);
    p.text("no refunds, no returns,", F_MARK, 15, 96, 50, 0xb3141b, 166);
    p.text("no eye contact", F_MARK, 15, 96, 30, 0xb3141b, 166);
  });
  tLottSign = gAtlas.add(320, 128, [](Paint &p) {
    p.all(0xf5c518);
    p.frame(0x141414, 6, 6);
    p.text("LOTT PARKING", F_IMPACT, 52, 160, 84, 0x141414, 296);
    p.text("WE PUT THE LOT IN LOTT", F_HELV, 18, 160, 34, 0xb3141b, 296);
  });
}

struct PlacesArt {
  GpuMesh mesh[PU_N], booth, door, stall, board, easel, ramp;
  void init() {
    makePicks();
    makeBooth();
    makeStall();
    makeRamp();
  }
  void makePicks() {
    Mesh m;
    MB b(&m);
    auto done = [&](int k) {
      mesh[k].upload(m);
      m.clear();
      b.X = mat4();
    };
    b.st = S(0x17181c, M_PLAIN, .45f);
    b.roundBox({0, 0, 0}, {.19f, .105f, .026f}, .008f);
    b.st = S(0xffffff, M_SIGN, .6f, .1f, 1);
    b.quadUV({-.15f, .03f, .0275f}, {.15f, .03f, .0275f}, {.15f, .09f, .0275f}, {-.15f, .09f, .0275f}, tTapeLabel);
    b.quadUV({.15f, .03f, -.0275f}, {-.15f, .03f, -.0275f}, {-.15f, .09f, -.0275f}, {.15f, .09f, -.0275f}, tTapeLabel);
    for (float x : {-.075f, .075f})
      for (float z : {-1.f, 1.f}) {
        b.st = S(0xe9e6dd, M_PLAIN, .5f);
        b.cyl({x, -.03f, z * .022f}, {x, -.03f, z * .0285f}, .036f, .036f, 14);
        b.st = S(0x2a2c32, M_PLAIN, .5f);
        b.cyl({x, -.03f, z * .024f}, {x, -.03f, z * .030f}, .016f, .016f, 6);
      }
    done(PU_TAPE);
    b.st = S(0xd99a4e, M_PLAIN, .6f);
    for (float z : {-.04f, .04f}) {
      b.cyl({-.15f, 0, z}, {.15f, 0, z}, .05f, .05f, 12);
      b.ball({-.15f, 0, z}, {.05f, .05f, .05f}, 10, 6);
      b.ball({.15f, 0, z}, {.05f, .05f, .05f}, 10, 6);
    }
    b.st = S(0xa8402a, M_PLAIN, .35f);
    b.cyl({-.2f, .045f, 0}, {.2f, .045f, 0}, .036f, .036f, 12);
    b.ball({-.2f, .045f, 0}, {.036f, .036f, .036f}, 10, 6);
    b.ball({.2f, .045f, 0}, {.036f, .036f, .036f}, 10, 6);
    b.st = S(0xf5c21a, M_PLAIN, .4f);
    for (int i = 0; i < 9; i++) {
      float x = -.17f + i * .038f, z = i & 1 ? .018f : -.018f;
      b.cyl({x, .083f, z}, {x + .038f, .083f, -z}, .009f, .009f, 6);
    }
    done(PU_FOOD);
    b.st = S(0x1f3558, M_CLOTH, .9f);
    b.roundBox({0, 0, 0}, {.20f, .19f, .10f}, .05f);
    for (float x : {-.13f, .13f}) b.roundBox({x, .22f, 0}, {.05f, .07f, .09f}, .03f);
    b.st = S(0x2b4a78, M_CLOTH, .9f);
    for (float y : {-.10f, .02f})
      for (float z : {-1.f, 1.f}) b.roundBox({0, y, z * .10f}, {.16f, .045f, .015f}, .012f);
    b.st = S(0xe8e4d4, M_PLAIN, .5f);
    b.box({0, .12f, .104f}, {.07f, .022f, .004f});
    b.box({0, .12f, -.104f}, {.07f, .022f, .004f});
    done(PU_ARMOR);
    b.st = S(0xf5c22a, M_METAL, .28f, .12f, .8f);
    {
      vec3 c[10];
      for (int i = 0; i < 10; i++) {
        float a = PI / 2 + TAU * i / 10, q = i & 1 ? .10f : .23f;
        c[i] = {cosf(a) * q, sinf(a) * q, 0};
      }
      for (int s = -1; s <= 1; s += 2)
        for (int i = 0; i < 10; i++) {
          vec3 A = c[i], B = c[(i + 1) % 10], O{0, 0, s * .06f};
          if (s < 0) std::swap(A, B);
          vec3 n = norm(cross(A - O, B - O));
          uint32_t k = b.vert(O, n, {0, 0});
          b.vert(A, n, {0, 0});
          b.vert(B, n, {0, 0});
          b.tri(k, k + 1, k + 2);
        }
    }
    done(PU_BRIBE);
    b.st = S(0x4f8a56, M_PLAIN, .7f);
    b.roundBox({0, 0, 0}, {.12f, .035f, .055f}, .006f);
    b.st = S(0x9cc79a, M_PLAIN, .7f);
    b.box({0, .0355f, 0}, {.10f, .002f, .040f});
    b.st = S(0xe8dcb0, M_PLAIN, .7f);
    b.box({0, 0, 0}, {.022f, .038f, .058f});
    done(PU_CASH);
  }
  // Sheets of plywood on scaffold tubes; the skirt goes on into the ground, which is not level everywhere.
  void makeRamp() {
    Mesh m;
    MB b(&m);
    const float L = RAMP_SIZE.x, H = RAMP_SIZE.y, w = RAMP_SIZE.z;
    auto P = [&](float x, float z, float d = 0) { return vec3{x, H * (x + L) / (2 * L) + d, z}; };
    Rng q(47);
    for (int i = 0; i < 4; i++)
      for (int j = 0; j < 2; j++) {
        float x0 = -L + i * L * .5f, x1 = x0 + L * .5f - .02f, z0 = j ? .01f : -w, z1 = j ? w : -.01f;
        float k = q.r(.86f, 1.08f);
        b.st = S(rgb(0xc49a62) * k, M_PLY, .55f);
        b.quad(P(x0, z1, .012f), P(x1, z1, .012f), P(x1, z0, .012f), P(x0, z0, .012f));
      }
    b.st = S(0xf2ead6, M_PAINT, .6f);
    for (float x : {-2.2f, .1f, 2.4f})
      for (float s : {-1.f, 1.f}) {
        vec3 a = P(x + .9f, 0, .02f), c = P(x + 1.5f, 0, .02f), e = P(x, s * 1.5f, .02f), f = P(x + .6f, s * 1.5f, .02f);
        if (s > 0)
          b.quad(e, f, c, a);
        else
          b.quad(a, c, f, e);
      }
    b.st = S(0xe8501a, M_PAINT, .5f);
    b.quad(P(L - .35f, w, .022f), P(L, w, .022f), P(L, -w, .022f), P(L - .35f, -w, .022f));
    b.quad({L, 0, w}, {L, 0, -w}, {L, H, -w}, {L, H, w});
    b.st = S(0x7c5c38, M_WOOD, .8f);
    b.quad({L, -1.5f, w}, {L, -1.5f, -w}, {L, 0, -w}, {L, 0, w});
    for (float s : {-1.f, 1.f}) {
      vec3 a{-L, -1.5f, w * s}, c{L, -1.5f, w * s}, d = P(L, w * s), e = P(-L, w * s);
      if (s > 0)
        b.quad(a, c, d, e);
      else
        b.quad(c, a, e, d);
      for (float x : {-1.5f, 1.8f, 4.9f}) {
        b.st = S(0xb8bcc0, M_METAL, .35f, 0, .9f);
        b.cyl({x, -1.5f, (w + .08f) * s}, P(x, (w + .08f) * s, -.03f), .045f, .045f, 7, false);
      }
      b.cyl({-L + .4f, .06f, (w + .08f) * s}, {L, .3f, (w + .08f) * s}, .035f, .035f, 6, false);
      b.st = S(0x7c5c38, M_WOOD, .8f);
    }
    ramp.upload(m);
  }
  void makeBooth() {
    Mesh m;
    MB b(&m);
    Finish tin = S(0x8f9aa0, M_CORRUGATE, .6f, 0, .4f), teal = S(0x2f8f86, M_CORRUGATE, .55f), post = S(0xd8d2c0, M_PAINT, .6f),
           dark = S(0x2a2d32, M_METAL, .5f);
    for (float z : {-1.f, 1.f}) {
      b.st = teal;
      b.box({0, 1.75f, z * 2.75f}, {4.4f, 1.75f, .10f});
      b.st = post;
      b.box({4.42f, 1.75f, z * 2.75f}, {.14f, 1.78f, .20f});
      b.st = S(0xf5b52a, M_PAINT, .6f);
      b.box({4.60f, .45f, z * 2.72f}, {.10f, .45f, .10f});
    }
    b.st = teal;
    b.box({-4.4f, 1.75f, 0}, {.10f, 1.75f, 2.85f});
    b.st = tin;
    b.box({0, 3.52f, 0}, {4.65f, .08f, 3.05f});
    b.st = post;
    b.box({4.42f, 3.15f, 0}, {.14f, .30f, 2.9f});
    b.st = S(0x55585c, M_SIDEWALK, .95f);
    b.box({0, .01f, 0}, {4.4f, .012f, 2.7f}, 4);
    b.st = dark;
    b.box({4.36f, 4.10f, 0}, {.07f, .62f, 2.84f});
    b.st = S(0xffffff, M_SIGN, .55f, .30f, 1);
    b.quadUV({4.44f, 3.52f, 2.8f}, {4.44f, 3.52f, -2.8f}, {4.44f, 4.70f, -2.8f}, {4.44f, 4.70f, 2.8f}, tSpraySign);
    static const unsigned drip[] = {0xe8467c, 0xf5b52a, 0x2fb8a6, 0x4a68d8, 0xf0641a, 0x9ad84a};
    Rng q(5);
    for (int i = 0; i < 26; i++) {
      b.st = S(drip[i % 6], M_PAINT, .7f);
      float x = q.r(-4, 3.9f), y = q.r(.4f, 2.8f), s = q.r(.10f, .5f);
      int side = i % 3;
      if (side == 2) {
        float z = q.r(-2.4f, 2.4f);
        b.quad({-4.29f, y, z + s}, {-4.29f, y, z - s}, {-4.29f, y + s, z - s * .7f}, {-4.29f, y + s, z + s * .7f});
      } else {
        float z = side ? -2.64f : 2.64f, e = side ? 1.f : -1.f;
        b.quad({x - s * e, y, z}, {x + s * e, y, z}, {x + s * .7f * e, y + s * .8f, z}, {x - s * .7f * e, y + s * .8f, z});
      }
    }
    b.st = S(0xfff4d8, M_GLOW, .5f, .8f);
    for (float x : {-2.4f, 1.6f})
      for (float z : {-1.8f, 1.8f}) b.box({x, 3.40f, z}, {.7f, .03f, .07f});
    for (int i = 0; i < 8; i++) {
      b.st = S(drip[i % 6], M_METAL, .4f, 0, .3f);
      float x = -4.0f + i * .28f, z = i & 1 ? 2.45f : 2.28f;
      b.cyl({x, .02f, z}, {x, .32f, z}, .11f, .11f, 10);
    }
    booth.upload(m);
    m.clear();
    b.st = S(0xb8bcc0, M_CORRUGATE, .5f, 0, .3f);
    b.box({4.30f, 1.45f, 0}, {.03f, 1.45f, 2.62f});
    door.upload(m);
  }
  void makeStall() {
    Mesh m;
    MB b(&m);
    b.st = S(0x4a5a34, M_CLOTH, .95f);
    b.box({0, .86f, 0}, {1.5f, .03f, .42f});
    b.box({0, .5f, .43f}, {1.5f, .36f, .01f});
    b.st = S(0x6a6e74, M_METAL, .5f);
    for (float x : {-1.4f, 1.4f})
      for (float z : {-.36f, .36f}) b.cyl({x, 0, z}, {x, 2.5f, z}, .025f, .025f, 8);
    b.st = S(0x3d4a2c, M_CLOTH, .9f);
    b.quad({-1.7f, 2.42f, .8f}, {1.7f, 2.42f, .8f}, {1.7f, 2.72f, -.5f}, {-1.7f, 2.72f, -.5f});
    b.quad({-1.7f, 2.70f, -.5f}, {1.7f, 2.70f, -.5f}, {1.7f, 2.40f, .8f}, {-1.7f, 2.40f, .8f});
    b.st = S(0xffffff, M_SIGN, .6f, .12f, 1);
    b.quadUV({-1.3f, 1.98f, .42f}, {1.3f, 1.98f, .42f}, {1.3f, 2.44f, .42f}, {-1.3f, 2.44f, .42f}, tSurplus);
    b.quadUV({1.3f, 1.98f, .40f}, {-1.3f, 1.98f, .40f}, {-1.3f, 2.44f, .40f}, {1.3f, 2.44f, .40f}, tSurplus);
    b.st = S(0x5a4a2c, M_WOOD, .9f);
    for (int i = 0; i < 3; i++) b.box({-1.0f + i * .9f, .25f, -.75f}, {.36f, .25f, .24f});
    stall.upload(m);
    m.clear();
    b.st = S(0x6a4a2c, M_WOOD, .85f);
    for (float z : {-.92f, .92f}) b.box({0, 1.15f, z}, {.05f, 1.15f, .05f});
    b.box({-.03f, 1.55f, 0}, {.03f, .82f, .88f});
    b.st = S(0xffffff, M_SIGN, .8f, .10f, 1);
    b.quadUV({.005f, .76f, .82f}, {.005f, .76f, -.82f}, {.005f, 2.34f, -.82f}, {.005f, 2.34f, .82f}, tWanted);
    board.upload(m);
    m.clear();
    for (float s : {-1.f, 1.f}) {
      b.X = mYaw(s < 0 ? PI : 0) * mTrans({.26f, 0, 0}) * mQuat(qaxis({0, 0, 1}, .22f));
      b.st = S(0x5a4632, M_WOOD, .85f);
      b.box({-.012f, .58f, 0}, {.012f, .60f, .43f});
      b.st = S(0xffffff, M_SIGN, .7f, .06f, 1);
      b.quadUV({.003f, .10f, .40f}, {.003f, .10f, -.40f}, {.003f, 1.15f, -.40f}, {.003f, 1.15f, .40f}, tMotors);
    }
    b.X = mat4();
    easel.upload(m);  // a sandwich board on the sidewalk
  }
  void draw(MB &b, const Snap &s, const View &v) {
    auto near_ = [&](vec3 p, float d) { return len2(p - v.eye) < d * d; };
    for (int i = 0; i < SPRAY.n(); i++)
      if (near_(SPRAY[i].p, 260)) {
        mat4 X = mAt(SPRAY[i].p, SPRAY[i].yaw);
        R.inst(&booth, X);
        vec3 f = yawDir(SPRAY[i].yaw);
        if (near_(SPRAY[i].p, 90)) R.light(SPRAY[i].p + f * 1.f + vec3{0, 3.1f, 0}, {1.1f, 1.0f, .8f}, 8);
        float h = gSeat->viewer.replaying ? 0 : places.shut[i];
        if (h > .01f) R.inst(&door, X * mTrans({0, 2.9f * (1 - h), 0}));
      }
    for (auto &q : STALL)
      if (near_(q.p, 160)) {
        R.inst(&stall, mAt(q.p, q.yaw - PI / 2));
      }
    if (cityDef().jobs && near_(WANTED.p, 160)) R.inst(&board, mAt(WANTED.p, WANTED.yaw));
    if (cityDef().jobs && near_(MOTORS.p, 90)) R.inst(&easel, mAt(MOTORS.p + vec3{0, 0, -1.3f}, MOTORS.yaw));
    for (auto &q : RAMPS)
      if (near_(q.p, 420)) R.inst(&ramp, mAt(q.p, q.yaw));
    clearBeacons();
    if (gSeat->viewer.replaying) return;
    if (!gunArt.gun[WP_BAT].n) gunArt.make();
    finds.follow();
    const bool all = places.showAll;
    auto item = [&](int kind, vec3 p, float t, bool lying, bool own = false) {
      float h = lying ? 1.02f : .85f + .07f * sinf(t * 2.2f);
      mat4 X = mTrans(p + vec3{0, h, 0}) * mYaw(lying ? 0 : t * 1.9f);
      vec3 c = rgb(own ? OWN_TAPE_COL : PICK_COL[kind]);
      if (kind >= PU_BAT && kind <= PU_SMG) {
        int w = kind - PU_BAT + WP_BAT;
        mat4 G = w == WP_BAT ? mTrans({-.28f, 0, 0}) * mQuat(qaxis({0, 1, 0}, PI / 2)) : mTrans({-.09f, -.08f, 0}) * mQuat(qaxis({1, 0, 0}, -PI / 2));
        R.inst(&gunArt.gun[w], X * mScale(1.5f) * G);
      } else
        R.inst(&mesh[kind], X * mScale(kind == PU_TAPE ? 1.25f : 1.35f));
      if (lying) return;
      b.X = mTrans(p + vec3{0, .03f, 0});
      b.st = S(c, M_GLOW, .5f, .5f);
      for (int i = 0; i < 16; i++) {
        float a = TAU * i / 16, e = TAU * (i + 1) / 16;
        b.quad({cosf(e) * .42f, 0, sinf(e) * .42f}, {cosf(e) * .48f, 0, sinf(e) * .48f}, {cosf(a) * .48f, 0, sinf(a) * .48f},
               {cosf(a) * .42f, 0, sinf(a) * .42f});
      }
      b.X = mat4();
      if (near_(p, 40)) {
        Particle g{p + vec3{0, h, 0}, {0, .1f, 0}, 1, 1, .55f, .55f, c * 1.6f, .30f + .08f * sinf(t * 3), Fx::SPARK, 0, 0, BEACON_TAG};
        fx.ps.push_back(g);
      }
    };
    for (const Pick &q : finds.pick)
      if ((q.back <= 0 || all) && near_(q.p, 110) && (all || q.kind != PU_BRIBE || gSeat->hero.heat > 0 || near_(q.p, 40)))
        item(q.kind, onLand(q.p), s.t + q.id, q.price > 0);
    for (const Reel &q : finds.tape)
      if ((all || !places.my().tape.has(q.id)) && near_(q.p, 110)) item(PU_TAPE, onLand(q.p), s.t + q.id, false, q.id >= Finds::OWN);
    for (auto &c : places.coins)
      if (near_(c.p, 60)) R.inst(&mesh[PU_CASH], mTrans(c.p) * mYaw(c.t * 2));
    drawBeacons(b, v, s.t);
  }
};
static PlacesArt placesArt;
// The television camera beside a unique jump.
static void filmPlaces(View &v) {
  if (places.my().dipT >= 0) v.fade *= 1 - places.dark();
  const Visitor &m = places.my();
  if (!m.camOn) return;
  vec3 at = gSeat->hero.p + vec3{0, .8f, 0};
  float d = len(at - m.camAt);
  v = View();
  v.eye = m.camAt;
  v.at = at;
  v.fov = clampf(9.f / std::max(4.f, d) * 1.6f, .35f, .95f);
}
