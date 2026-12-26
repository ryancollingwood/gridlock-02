  // A sand barge moored off the end of a jump: x1 its near end, L its length. The sand runs up at the far end, so that what lands on it stays on it.
  void landing(float x1, float zc, float L, bool fine) {
    const float Y = .9f, B = 10, x0 = x1 - L;
    MB m = mb();
    m.st = S(0x6a4438, M_METAL, .8f);
    m.bbox({x0, WATER_Y - 1.2f, zc - B}, {x1, Y, zc + B}, 4 | 8);
    const Finish sand = S(0xb89a68, M_ROOF, .95f), rim = S(0xd8a81c, M_METAL, .7f);
    m.st = sand;
    m.quad({x0 + 12, Y, zc + B}, {x1, Y, zc + B}, {x1, Y, zc - B}, {x0 + 12, Y, zc - B});
    m.quad({x0, Y + 3, zc + B}, {x0 + 12, Y, zc + B}, {x0 + 12, Y, zc - B}, {x0, Y + 3, zc - B});
    m.st = S(0x6a4438, M_METAL, .8f);
    for (float s : {-1.f, 1.f}) {
      vec3 a{x0, Y, zc + s * B}, b{x0 + 12, Y, zc + s * B}, c{x0, Y + 3, zc + s * B};
      if (s > 0)
        m.quad(a, b, b, c);
      else
        m.quad(b, a, c, b);
    }
    m.quad({x0, Y, zc - B}, {x0, Y, zc + B}, {x0, Y + 3, zc + B}, {x0, Y + 3, zc - B});
    m.st = rim;
    for (float s : {-1.f, 1.f}) m.bbox({x0 + 12, Y, zc + s * (B - .15f) - .15f}, {x1, Y + .45f, zc + s * (B - .15f) + .15f}, 4);
    m.st = S(0xf2f0e8, M_PAINT, .8f);
    for (int i = 0; i < 3; i++) {
      float x = x1 - 10 - i * 15.f;
      for (float s : {-1.f, 1.f}) m.quad({x - 4, Y + .015f, zc}, {x, Y + .015f, zc + s * 4}, {x + 1.6f, Y + .015f, zc + s * 4}, {x - 2.4f, Y + .015f, zc});
    }
    if (!fine) return;
    solidBox({x0, RIVERBED, zc - B}, {x1, Y, zc + B}, SF_DIRT);
    solid(SOL_WEDGE, {x0 + 6, 0, zc}, {6, 0, B}, PI, Y - .5f, Y, Y + 3, SF_DIRT);
    for (float s : {-1.f, 1.f}) {
      solidBox({x0 + 12, Y, zc + s * (B - .15f) - .15f}, {x1, Y + .45f, zc + s * (B - .15f) + .15f}, SF_METAL, true);
      ladder({x1 - 20, WATER_Y, zc + s * B}, s * PI / 2, Y - WATER_Y);
      ladder({x0 + 20, WATER_Y, zc + s * B}, s * PI / 2, Y - WATER_Y);
    }
    ladder({x1, WATER_Y, zc}, 0, Y - WATER_Y);
  }
  // Passenger terminal: a long two-storey shed whose roof is a car park reached by a ramp, with a jump off its river end.
  void terminal(bool fine) {
    const float X0 = -694, X1 = -492, Z0 = -306, Z1 = -240, H = 9;
    pier(-700, SHORE_W, -314, -232, fine, S(0x8c867a, M_SIDEWALK, .9f));
    MB m = mb();
    m.st = S(0xc8c0ae, M_STONE, .85f, 0, .5f);
    m.bbox({X0, CURB, Z0}, {X1, H, Z1}, 12);
    m.st = S(0x4a4a4c, M_ASPHALT, .9f);
    m.quad({X0, H, Z1}, {X1, H, Z1}, {X1, H, Z0}, {X0, H, Z0});
    int n = 28;
    for (int f = 0; f < 2; f++) {
      panes({X0, CURB, Z1}, {1, 0, 0}, {0, 0, 1}, X1 - X0, n, 1, 5.4f, 2.3f, .9f + f * 4.3f, 3, 11 + f);
      panes({X1, CURB, Z0}, {-1, 0, 0}, {0, 0, -1}, X1 - X0, n, 1, 5.4f, 2.3f, .9f + f * 4.3f, 3, 15 + f);
    }
    m.st = S(0x2f5f86, M_PLAIN, .6f);
    m.bbox({X0 - .3f, 4.3f, Z0 - .3f}, {X1 + .3f, 4.9f, Z1 + .3f});
    // portal toward the avenue
    m.st = S(0x2f5f86, M_PLAIN, .6f);
    m.bbox({X1, CURB, -291}, {X1 + 5, 11.5f, -289}, 4);
    m.bbox({X1, CURB, -257}, {X1 + 5, 11.5f, -255}, 4);
    m.bbox({X1, 8.6f, -291}, {X1 + 5, 11.5f, -255});
    say(7, {X1 + 5.06f, 9.0f, -257}, {0, 0, -32}, 2.1f, .15f);
    panes({X1, CURB, -240}, {0, 0, -1}, {1, 0, 0}, 14, 3, 2, 3.6f, 2.3f, .9f, 4.3f, 21);
    // roof ramp along the south side
    vec3 a{-490, CURB, -236}, b{-574, H, -236};
    Way w({a, b});
    ribbon(w, 0, 1, -3.8f, 3.8f, .012f, S(0x4a4a4c, M_ASPHALT, .9f));
    m.st = S(0xb8b0a0, M_STONE, .85f, 0, 1);
    m.quad({a.x, CURB, -232.2f}, {b.x, CURB, -232.2f}, {b.x, b.y, -232.2f}, {a.x, a.y, -232.2f});
    m.quad({b.x, CURB, -232.2f}, {b.x, CURB, -239.8f}, {b.x, b.y, -239.8f}, {b.x, b.y, -232.2f});
    m.bbox({-586, CURB, -240}, {-574, H, -232.2f}, 4);
    wall(w, 0, 1, -3.7f, .24f, 0, .8f, S(0xb8b0a0, M_STONE, .85f, 0, 1), S(0xc4bdae, M_STONE));
    m.st = S(0xb8b0a0, M_STONE, .85f, 0, 1);
    auto par = [&](vec3 lo, vec3 hi) {
      m.bbox(lo, hi, 4);
      if (fine) solidBox(lo, hi, SF_CONCRETE, true);
    };
    par({X0, H, Z0}, {X1, H + .85f, Z0 + .3f});
    par({X1 - .3f, H, Z0}, {X1, H + .85f, Z1});
    par({-574, H, Z1 - .3f}, {X1, H + .85f, Z1});
    par({X0, H, Z1 - .3f}, {-586, H + .85f, Z1});
    par({-586, H, -232.5f}, {-574, H + .85f, -232.2f});
    par({-586.3f, H, Z1}, {-586, H + .85f, -232.2f});
    par({X0, H, Z0}, {X0 + .3f, H + .85f, -279});
    par({X0, H, -267}, {X0 + .3f, H + .85f, Z1});
    m.st = S(0x9c9688, M_STONE, .8f);
    m.bbox({-640, H, -290}, {-633, H + 3, -284}, 4);
    if (fine) solidBox({-640, H, -290}, {-633, H + 3, -284}, SF_CONCRETE);
    landing(-718, -273, 70, fine);
    if (!fine) return;
    solidBox({X0, CURB, Z0}, {X1, H, Z1}, SF_CONCRETE);
    solidBox({-586, CURB, Z1}, {-574, H, -232.2f}, SF_CONCRETE);
    slope(a, b, 3.8f, 12, 0, SF_ASPHALT);
    slope(a + vec3{0, 0, 3.7f}, b + vec3{0, 0, 3.7f}, .12f, 0, .8f, SF_CONCRETE, true);
    rail({a + vec3{0, .82f, 3.7f}, b + vec3{0, .82f, 3.7f}}, SF_CONCRETE, "Terminal Ramp");
    rail({{X1, H + .87f, Z0 + .15f}, {X0, H + .87f, Z0 + .15f}}, SF_CONCRETE, "Terminal Roof");
    rail({{X1 - .15f, H + .87f, Z1}, {X1 - .15f, H + .87f, Z0}}, SF_CONCRETE, "Terminal Roof");
    Rng r(505);
    m.st = S(0xe8e4d8, M_PAINT, .7f);
    for (float z : {-300.f, -285.f, -262.f, -247.f})
      for (float x = X0 + 14; x < X1 - 6; x += 2.8f) {
        if (x > -645 && x < -628 && z > -290 && z < -255) continue;
        if (x < -570 && x > -592 && z > -250) continue;
        bool far_ = z == -300 || z == -262;
        m.st = S(0xe8e4d8, M_PAINT, .7f);
        float a0 = z - 2.6f;
        m.quad({x, H + .012f, a0 + 5.2f}, {x + .1f, H + .012f, a0 + 5.2f}, {x + .1f, H + .012f, a0}, {x, H + .012f, a0});
        if (r.chance(.24f)) tinCar({x + 1.45f, H, z}, far_ ? -PI / 2 : PI / 2, r.chance(.75f) ? 1 : 3, carTint(r), true);
      }
    for (float x : {-660.f, -600.f, -540.f})
      for (float z : {-292.f, -254.f}) prop(PR_LAMP, {x, H, z}, z < -270 ? PI / 2 : -PI / 2);
    kicker(-687, -273, PI, 6, 3.4f, 2.4f, H);
    docks({X1, CURB, -258}, {0, 0, -1}, {1, 0, 0}, 30, 4, 5, 3.8f);
  }
  static unsigned carTint(Rng &r) {
    static const unsigned c[] = {0x8a1c1c, 0x1f3a5c, 0x2c4a38, 0xb8b4a8, 0x202226, 0x6a7276, 0x7a6a4a, 0x9aa2a4, 0x3a2a44, 0xd8d4c8};
    return c[r.i(10)];
  }
  // A parked car whose wheels stand at p.y.
  void parkedAt(vec3 p, float yaw, int kind, unsigned tint) {
    size_t v0 = mesh.v.size(), g0 = glass.v.size(), s0 = sol.size();
    parked(p.x, p.z, yaw, kind, tint);
    for (size_t i = v0; i < mesh.v.size(); i++) mesh.v[i].p.y += p.y;
    for (size_t i = g0; i < glass.v.size(); i++) glass.v[i].p.y += p.y;
    for (size_t i = s0; i < sol.size(); i++) {
      sol[i].y0 += p.y;
      sol[i].ya += p.y;
      sol[i].yb += p.y;
    }
  }
  void drivingRange(bool fine) {
    const float X0 = -690, Z0 = 772, Z1 = 830, ZB = Z0 + 11;
    pier(X0, SHORE_W, Z0, Z1, fine, S(0x8c867a, M_SIDEWALK, .9f));
    lawn(X0 + 2, -520, Z0 + 2, Z1 - 2, CURB + .03f);
    MB m = mb();
    m.st = S(0xb8b0a0, M_STONE, .8f, 0, 1);
    for (int f = 0; f < 4; f++) m.bbox({-516, CURB + f * 3.3f - (f ? .3f : 0), ZB}, {-504, CURB + f * 3.3f + (f ? 0 : .05f), Z1 - 3});
    m.st = S(0x3c5a4a, M_PLAIN, .6f);
    m.bbox({-504, CURB, ZB}, {-494, CURB + 13.2f, Z1 - 3}, 4);
    panes({-494, CURB, Z1 - 3}, {0, 0, -1}, {1, 0, 0}, Z1 - ZB - 3, 11, 4, 3.2f, 1.8f, 1, 3.3f, 61);
    say(8, {-493.9f, 10.2f, Z1 - 5}, {0, 0, -40}, 3.0f, .2f);
    for (int f = 0; f < 4; f++)
      for (float z = ZB + 1; z < Z1 - 3; z += fine ? 3.4f : 13.f) {
        m.st = S(0xb8b0a0, M_STONE, .8f, 0, 1);
        m.bbox({-515.8f, CURB + f * 3.3f, z - .15f}, {-515.4f, CURB + f * 3.3f + 3, z + .15f}, 12);
        if (fine) {
          m.st = S(f & 1 ? 0x2f6a4a : 0x346e8a, M_PLAIN, .7f);
          m.box({-511, CURB + f * 3.3f + .55f, z}, {1.6f, .5f, .04f});
          m.st = S(0x3f7a3a, M_GRASS, .9f);
          m.box({-513.6f, CURB + f * 3.3f + .03f, z + 1.7f}, {.8f, .03f, .8f});
        }
      }
    m.st = S(0x5c4a38, M_WOOD);
    m.bbox({-516.4f, CURB + 13, ZB - 1}, {-493.5f, CURB + 13.4f, Z1 - 2});
    for (int i = 0; i < 6; i++) {
      float x = -550 - i * 24.f, z = 801 + (i % 3 - 1) * 14.f;
      m.st = S(0xe8e4d8, M_PAINT, .8f);
      m.cyl({x, CURB + .02f, z}, {x, CURB + .05f, z}, 5.f - i * .3f, 5.f - i * .3f, fine ? 28 : 12);
      m.st = S(i & 1 ? 0xc22a2a : 0x2a5ac2, M_PAINT, .8f);
      m.cyl({x, CURB + .03f, z}, {x, CURB + .07f, z}, 2.6f, 2.6f, fine ? 24 : 10);
      m.st = S(0xe8e4d8, M_METAL);
      m.cyl({x, CURB, z}, {x, CURB + 3, z}, .05f, .05f, 5, false);
      plate(m, {x, CURB + 3, z}, {x - 1.2f, CURB + 2.7f, z}, {x, CURB + 2.3f, z}, {x, CURB + 2.6f, z}, .02f);
    }
    const float H = 42;  // the net is torn away below at the end of the kicker
    m.st = S(0x4a5a52, M_METAL, .6f);
    std::vector<vec3> post;
    for (float x = -520; x > X0; x -= 24) {
      post.push_back({x, 0, Z0 + 1});
    }
    post.push_back({X0 + 1, 0, Z0 + 1});
    post.push_back({X0 + 1, 0, (Z0 + Z1) * .5f});
    post.push_back({X0 + 1, 0, Z1 - 1});
    for (float x = X0 + 24; x < -519; x += 24) post.push_back({x, 0, Z1 - 1});
    for (size_t i = 0; i < post.size(); i++) {
      vec3 a = post[i];
      m.st = S(0x4a5a52, M_METAL, .6f);
      m.cyl({a.x, CURB, a.z}, {a.x, H, a.z}, .42f, .2f, fine ? 8 : 4, false);
      if (fine) solid(SOL_CYL, a, {.42f, 0, .42f}, 0, 0, H, H, SF_METAL, true);
      if (i + 1 < post.size()) {
        vec3 b = post[i + 1];
        float L = len(b - a);
        const float lo = a.z < 774 && b.z > 774 ? 16 : CURB;
        m.st = S(0x5a6a62, M_FENCE);
        m.quadUV({a.x, lo, a.z}, {b.x, lo, b.z}, {b.x, H, b.z}, {a.x, H, a.z}, {0, 0, L * .5f, (H - lo) * .5f});
        if (fine) solid(SOL_BOX, (a + b) * .5f, {L * .5f, 0, .05f}, atan2f(b.z - a.z, b.x - a.x), lo, H, H, SF_METAL, true);
        m.st = S(0x4a5a52, M_METAL, .6f);
        m.cyl({a.x, H - .1f, a.z}, {b.x, H - .1f, b.z}, .06f, .06f, 4, false);
      }
    }
    landing(-702, 781, 80, fine);
    if (!fine) return;
    for (int f = 1; f < 4; f++) solidBox({-516, CURB + f * 3.3f - .3f, ZB}, {-504, CURB + f * 3.3f, Z1 - 3}, SF_CONCRETE);
    solidBox({-504, 0, ZB}, {-494, CURB + 13.2f, Z1 - 3}, SF_CONCRETE);
    kicker(-684, 781, PI, 6, 3.4f, 2.6f, CURB);
    docks({-494, CURB, Z1 - 10}, {0, 0, -1}, {1, 0, 0}, 12, 2, 4, 3);
    lamps(-486, Z0 + 6, Z1 - 4, 18);
  }
  void lamps(float x, float z0, float z1, float step, float yaw = 0) {
    for (float z = z0; z < z1; z += step) prop(PR_LAMP, {x, 0, z}, yaw);
  }
  void heliport(bool fine) {
    pier(-566, SHORE_W, 926, 966, fine, S(0x8c867a, M_SIDEWALK, .9f));
    MB m = mb();
    for (float x : {-502.f, -525.f, -548.f}) {
      m.st = S(0x55585a, M_ASPHALT, .9f);
      m.quad({x - 9, CURB + .01f, 957}, {x + 9, CURB + .01f, 957}, {x + 9, CURB + .01f, 939}, {x - 9, CURB + .01f, 939});
      m.st = S(0xe8b01a, M_PAINT, .7f);
      const int N = fine ? 32 : 12;
      for (int i = 0; i < N; i++) {
        float a = TAU * i / N, b = TAU * (i + 1) / N;
        m.quad({x + cosf(a) * 7.6f, CURB + .02f, 948 + sinf(a) * 7.6f}, {x + cosf(b) * 7.6f, CURB + .02f, 948 + sinf(b) * 7.6f},
               {x + cosf(b) * 7, CURB + .02f, 948 + sinf(b) * 7}, {x + cosf(a) * 7, CURB + .02f, 948 + sinf(a) * 7});
      }
      m.st = S(0xf0ece2, M_PAINT, .7f);
      for (float s : {-1.6f, 1.6f})
        m.quad({x + s - .35f, CURB + .02f, 950.6f}, {x + s + .35f, CURB + .02f, 950.6f}, {x + s + .35f, CURB + .02f, 945.4f},
               {x + s - .35f, CURB + .02f, 945.4f});
      m.quad({x - 1.6f, CURB + .02f, 948.35f}, {x + 1.6f, CURB + .02f, 948.35f}, {x + 1.6f, CURB + .02f, 947.65f}, {x - 1.6f, CURB + .02f, 947.65f});
    }
    helicopter({-525, CURB + .02f, 948}, -.6f, 0x1f4a8a, 0xf2efe8, fine);
    helicopter({-548, CURB + .02f, 948}, 2.6f, 0xc22a2a, 0xf2efe8, fine);
    m.st = S(0xd8d4c8, M_PLAIN, .7f);
    m.bbox({-498, CURB, 928.5f}, {-482, CURB + 4, 935}, 4);
    m.st = S(0x2f5f86, M_PLAIN, .6f);
    m.bbox({-498.4f, CURB + 4, 928.1f}, {-481.6f, CURB + 4.5f, 935.4f}, 4);
    panes({-498, CURB, 935}, {1, 0, 0}, {0, 0, 1}, 16, 5, 1, 2.6f, 1.6f, 1, 3, 71);
    say(9, {-497, CURB + 3.0f, 935.1f}, {12, 0, 0}, 1.0f, .2f);
    m.st = S(0xe8641c, M_CLOTH, .8f);
    m.cyl({-560, 6.4f, 929}, {-557.4f, 6.1f, 929.6f}, .34f, .16f, 10, false);
    m.st = S(0xd8d8d2, M_METAL);
    m.cyl({-560, CURB, 929}, {-560, 6.6f, 929}, .06f, .05f, 6, false);
    if (fine) {
      solidBox({-498, 0, 928.5f}, {-482, CURB + 4, 935}, SF_CONCRETE);
      fence({-481, CURB, 936}, {-481, CURB, 954}, 2.2f);
      for (float x : {-560.f, -536.f, -513.f})
        for (float z : {927.2f, 964.8f}) {
          m.st = S(0x50b0ff, M_GLOW, .5f, .5f);
          m.cyl({x, CURB + .3f, z}, {x, CURB + .55f, z}, .1f, .07f, 8);
        }
      prop(PR_CONE, {-512, CURB, 944});
      prop(PR_CONE, {-512, CURB, 952});
    }
  }
  void ventTower(vec3 c, bool fine) {
    MB m = mb();
    m.st = S(0xa8895e, M_BRICK, .9f, 0, .6f);
    m.bbox({c.x - 9, 0, c.z - 10}, {c.x + 9, 30, c.z + 10}, 12);
    m.bbox({c.x - 6.5f, 30, c.z - 7.5f}, {c.x + 6.5f, 38, c.z + 7.5f}, 4);
    m.st = S(0xb0a690, M_STONE, .9f, 0, .7f);
    m.bbox({c.x - 11, RIVERBED, c.z - 12}, {c.x + 11, .8f, c.z + 12});
    m.st = S(0xc8bfa8, M_STONE, .8f, 0, 1);
    m.bbox({c.x - 9.3f, 29, c.z - 10.3f}, {c.x + 9.3f, 30.2f, c.z + 10.3f});
    m.st = S(0x1c1f22, M_CORRUGATE, .8f);
    for (float s : {-1.f, 1.f})
      for (float q : {-5.f, 0.f, 5.f}) {
        m.box({c.x + s * 9.02f, 17, c.z + q * 1.2f}, {.05f, 9, 1.5f}, 12);
        m.box({c.x + q, 17, c.z + s * 10.02f}, {1.4f, 9, .05f}, 12);
      }
    if (fine) {
      solidBox({c.x - 11, RIVERBED, c.z - 12}, {c.x + 11, .8f, c.z + 12}, SF_CONCRETE);
      solidBox({c.x - 9, .8f, c.z - 10}, {c.x + 9, 30, c.z + 10}, SF_BRICK);
      solidBox({c.x - 6.5f, 30, c.z - 7.5f}, {c.x + 6.5f, 38, c.z + 7.5f}, SF_BRICK);
      ladder({c.x, WATER_Y, c.z + 12}, PI / 2, .8f - WATER_Y);
    }
  }
  // What stands on or lies at each stretch of the river front. n: the street at its southern end.
  void piers(int n, bool fine) {
    MB m = mb();
    const Finish deck = S(0x8c867a, M_SIDEWALK, .9f), plank = S(0x7a6a56, M_WOOD, .9f, 0, .5f);
    Rng r(n * 91 + 7);
    switch (n) {
      case 59: {  // rusting float-bridge gantry of the old rail yard
        m.st = S(0x5a3a2c, M_METAL, .8f);
        for (float z : {-968.f, -946.f}) {
          for (float x : {-484.f, -498.f})
            for (float q : {-3.f, 3.f}) {
              m.bbox({x - .3f, RIVERBED, z + q - .3f}, {x + .3f, 17, z + q + .3f}, 12);
              if (fine) solidBox({x - .3f, RIVERBED, z + q - .3f}, {x + .3f, 17, z + q + .3f}, SF_METAL);
            }
          for (float y : {5.f, 11.f, 17.f}) {
            strut(m, {-484, y, z - 3}, {-484, y, z + 3}, .3f, .4f);
            strut(m, {-498, y, z - 3}, {-498, y, z + 3}, .3f, .4f);
            for (float q : {-3.f, 3.f}) {
              strut(m, {-484, y, z + q}, {-498, y, z + q}, .3f, .4f);
              if (y > 6) {
                strut(m, {-484, y - 6, z + q}, {-498, y, z + q}, .2f, .2f);
                strut(m, {-498, y - 6, z + q}, {-484, y, z + q}, .2f, .2f);
              }
            }
          }
          m.bbox({-501, 17, z - 4.5f}, {-481, 20.5f, z + 4.5f});
        }
        strut(m, {-491, 15.5f, -968}, {-491, 15.5f, -946}, 1.2f, 2);
        say(10, {-480.9f, 17.6f, -950}, {0, 0, -14.4f}, 2.2f);
        stumps(-590, -506, -964, -942, 59, fine);
        break;
      }
      case 58:
        pier(-606, SHORE_W, -902, -866, fine, deck);
        shed(-600, -490, -898, -874, CURB, 9, 0x5f7a6a, 0x4a4f4c, fine);
        say(11, {-489.9f, 6.2f, -876}, {0, 0, -20}, 1.9f, .1f);
        if (fine) {
          docks({-490, CURB, -875}, {0, 0, -1}, {1, 0, 0}, 22, 3, 4.6f, 4.6f, 2);
          prop(PR_DUMPSTER, {-484, CURB, -870});
        }
        break;
      case 57:
        stumps(-560, -512, -826, -812, 57, fine);
        break;
      case 55:
        pier(-700, SHORE_W, -676, -618, fine, deck);
        shed(-694, -514, -672, -624, CURB, 11, 0xb8b0a0, 0x4a5a66, fine);
        say(12, {-513.9f, 7.4f, -627}, {0, 0, -42}, 2.6f, .1f);
        if (fine) {
          docks({-514, CURB, -626}, {0, 0, -1}, {1, 0, 0}, 44, 6, 5, 5, 0);
          for (int i = 0; i < 3; i++) parkedAt({-505, CURB, -634.f - i * 11}, PI / 2, 4, 0xe8e4d8);
        }
        break;
      case 53:
        stumps(-600, -512, -520, -500, 53, fine);
        break;
      case 51:
        liner(fine);
        break;
      case 50:
        terminal(fine);
        break;
      case 48:
        pier(-556, SHORE_W, -140, -124, fine, plank);
        m.st = S(0xa03a2c, M_BRICK, .9f, 0, .6f);
        m.bbox({-512, CURB, -139}, {-484, 8.5f, -127}, 4);
        m.st = S(0xf0ece2, M_STONE, .8f, 0, 1);
        m.bbox({-512.4f, 8.3f, -139.4f}, {-483.6f, 9, -126.6f});
        m.bbox({-496, 9, -136}, {-491, 13.5f, -131}, 4);
        m.st = S(0x3c4a52, M_METAL, .5f);
        lathe(m, {-493.5f, 13.5f, -133.5f}, {0, 1, 0}, {{3.4f, 0}, {2.2f, 1.6f}, {.05f, 3.4f}}, 8);
        panes({-512, CURB, -127}, {1, 0, 0}, {0, 0, 1}, 28, 7, 2, 1.5f, 1.9f, 1.2f, 3.8f, 48);
        say(13, {-483.9f, 5.8f, -127.6f}, {0, 0, -11}, 1.1f, .1f);
        tourBoat({-486, 0, -117}, PI, 36, 8, 1, 0xb01c1c, 0xb01c1c, 14, fine);
        if (fine) {
          solidBox({-512, 0, -139}, {-484, 9, -127}, SF_BRICK);
          docks({-484, CURB, -128}, {0, 0, -1}, {1, 0, 0}, 10, 2, 3.8f, 4);
          m.st = S(0xd8d4c8, M_METAL, .4f);
          for (float x : {-505.f, -516.f}) m.cyl({x, 2.6f, -117}, {x - 1.4f, 3.7f, -117}, .12f, .08f, 8);
        }
        break;
      case 47:
        m.st = S(0xa8a294, M_PAVER, .9f);
        m.quad({SHORE_W, CURB + .01f, -8}, {KERB12 - 7, CURB + .01f, -8}, {KERB12 - 7, CURB + .01f, -60}, {SHORE_W, CURB + .01f, -60});
        stumps(-600, -484, -64, -50, 47, fine);
        if (fine) {
          jet({-468, CURB, -34}, .8f, 1, true);
          helicopter({-468, CURB, -16}, 2.4f, 0x5a6a4c, 0x4c5a40, true);
          m.st = S(0x2a2c30, M_METAL);
          say(15, {-460.6f, 1, -25}, {0, 0, -5}, 1.1f);
          m.box({-460.7f, .9f, -27.5f}, {.06f, .9f, 2.6f});
        }
        break;
      case 46:
        pier(-700, SHORE_W, 2, 23, fine, deck);
        carrier(fine);
        landing(-736, 46, 76, fine);
        break;
      case 45:
        submarine({-492, 0, 84}, fine);
        m.st = S(0x5a4038, M_METAL, .8f);
        m.bbox({-566, WATER_Y - 1, 98}, {-484, .3f, 128}, 4);
        if (fine) {
          solidBox({-566, RIVERBED, 98}, {-484, .3f, 128}, SF_METAL);
          ladder({-540, WATER_Y, 128}, PI / 2, .3f - WATER_Y);
        }
        airliner({-527, .3f, 113}, PI, fine);
        m.st = S(0x9a958a, M_METAL, .7f);
        m.bbox({-484.2f, .2f, 109}, {-477.8f, .36f, 113});
        if (fine) solidBox({-484.2f, -1, 109}, {-477.8f, .36f, 113}, SF_METAL, true);
        break;
      case 44: {  // the green pier
        pier(-650, SHORE_W, 168, 214, fine, S(0xb4a68e, M_PAVER, .9f));
        lawn(-640, -496, 174, 187, CURB + .16f);
        lawn(-640, -496, 194, 208, CURB + .16f);
        m.st = S(0x9a938a, M_STONE, .8f, 0, 1);
        for (vec2 z : {vec2{174, 187}, vec2{194, 208}}) {
          m.bbox({-640.3f, CURB, z.x - .3f}, {-495.7f, CURB + .15f, z.y + .3f}, 4);
          if (fine) {
            solidBox({-640.3f, CURB, z.x - .3f}, {-495.7f, CURB + .16f, z.y + .3f}, SF_GRASS);
            rail({{-640, CURB + .17f, z.x - .3f}, {-496, CURB + .17f, z.x - .3f}}, SF_CONCRETE, "Lawn Curb");
            rail({{-640, CURB + .17f, z.y + .3f}, {-496, CURB + .17f, z.y + .3f}}, SF_CONCRETE, "Lawn Curb");
          }
        }
        for (int i = 0; i < (fine ? 26 : 14); i++) {
          float x = -632 + r.f() * 128, z = r.chance(.5f) ? r.r(176, 185) : r.r(196, 206);
          grove(x, CURB + .15f, z, r.r(5.5f, 8.5f), fall(r), 440 + i, fine);
        }
        for (float x : {-560.f, -600.f}) {
          m.st = S(0xf2efe8, M_CLOTH, .7f);
          vec3 top{x, 9, 191};
          for (int k = 0; k < 6; k++) {
            float a = TAU * k / 6, b = TAU * (k + 1) / 6;
            vec3 p{x + cosf(a) * 7, 3.6f + (k & 1) * .9f, 191 + sinf(a) * 7}, q{x + cosf(b) * 7, 3.6f + ((k + 1) & 1) * .9f, 191 + sinf(b) * 7};
            m.quad(p, q, top, top);
            if (fine) m.cyl({p.x, 0, p.z}, p, .06f, .06f, 6, false);
          }
          m.st = S(0x8c9296, M_METAL);
          m.cyl({x, 0, 191}, {x, 9.4f, 191}, .14f, .1f, 8, false);
        }
        if (fine) {
          for (float x = -632; x < -500; x += 13) {
            bench(x, 189.2f, 0);
            bench(x + 6, 191.8f, PI);
          }
          for (float x = -640; x < -490; x += 26) prop(PR_LAMP, {x, 0, 190.5f}, 0);
          pipeRail({-649, 1.05f, 170}, {-649, 1.05f, 212}, .04f, S(0x9aa0a2, M_METAL, .3f, 0, .9f), "Pier Railing", 2.4f);
        }
        break;
      }
      case 43:
        pier(-590, SHORE_W, 262, 274, fine, plank);
        tourBoat({-486, 0, 251}, PI, 52, 11, 2, 0xf2efe8, 0x2a7a4a, 16, fine);
        tourBoat({-490, 0, 285}, PI, 46, 10, 2, 0xf2efe8, 0x2a7a4a, 16, fine);
        m.st = S(0x2a7a4a, M_PLAIN, .6f);
        m.bbox({-476, CURB, 262}, {-466, 4, 272}, 4);
        m.st = S(0xf2efe8, M_PLAIN, .6f);
        m.bbox({-476.6f, 4, 261.4f}, {-465.4f, 5.4f, 272.6f});
        say(16, {-465.3f, 4.1f, 272}, {0, 0, -10}, 1.15f, .3f);
        if (fine) {
          solidBox({-476, 0, 262}, {-466, 5.4f, 272}, SF_WOOD);
          panes({-466, CURB, 272}, {0, 0, -1}, {1, 0, 0}, 10, 4, 1, 1.7f, 1.3f, 1.1f, 3, 43);
          prop(PR_HOTDOG, {-461, CURB, 278}, 0);
          for (int i = 0; i < 5; i++) prop(PR_BENCH, {-470, CURB, 281.f + i * 3}, PI / 2);
        }
        break;
      case 42:
        pier(-560, SHORE_W, 320, 331, fine, plank);
        tourBoat({-486, 0, 342}, PI, 40, 9, 2, 0xf2efe8, 0x2a7a4a, 16, fine);
        tourBoat({-486, 0, 310}, PI, 30, 7, 1, 0x1f3f7a, 0xf2c21a, -1, fine);
        break;
      case 41:
        pier(-520, SHORE_W, 414, 424, fine, plank);
        m.st = S(0x6b4a2a, M_WOOD, .8f);
        m.bbox({-560, -1, 402}, {-524, 6.5f, 436}, 4);
        m.st = S(0x2a4a5a, M_ROOF, .8f);
        m.quad({-561, 6.4f, 437}, {-523, 6.4f, 437}, {-528, 10, 419}, {-556, 10, 419});
        m.quad({-523, 6.4f, 401}, {-561, 6.4f, 401}, {-556, 10, 419}, {-528, 10, 419});
        m.quad({-523, 6.4f, 437}, {-523, 6.4f, 401}, {-528, 10, 419}, {-528, 10, 419});
        m.quad({-561, 6.4f, 401}, {-561, 6.4f, 437}, {-556, 10, 419}, {-556, 10, 419});
        panes({-524, 0, 436}, {0, 0, -1}, {1, 0, 0}, 34, 9, 2, 2.4f, 1.6f, .9f, 3, 41);
        panes({-560, 0, 436}, {1, 0, 0}, {0, 0, 1}, 36, 9, 2, 2.4f, 1.6f, .9f, 3, 42);
        say(17, {-523.5f, 6.8f, 428}, {0, 0, -18}, 1.7f, .4f);
        m.st = S(0x7a6a56, M_WOOD);
        m.bbox({-524, -.4f, 415}, {-519, CURB, 423}, 4);
        if (fine) {
          solidBox({-561, RIVERBED, 401}, {-524, 6.5f, 437}, SF_WOOD);
          solidBox({-524, RIVERBED, 415}, {-519, CURB, 423}, SF_WOOD);
          stringLights({-478, 3.4f, 414.5f}, {-520, 3.4f, 414.5f}, .7f);
          stringLights({-478, 3.4f, 423.5f}, {-520, 3.4f, 423.5f}, .7f);
        }
        break;
      case 40:
        pier(-540, SHORE_W, 466, 524, fine, deck);
        m.st = S(0xb8c4c4, M_CURTAIN, .2f, 0, .25f);
        m.bbox({-530, CURB, 474}, {-486, 9, 516}, 12);
        m.st = S(0xd8dcdc, M_METAL, .5f, 0, .5f);
        patch(m, fine ? 14 : 6, 1, [](float u, float v) { return vec3{lerp(-533, -484, v), 9 + 5.f * sinf(u * PI), lerp(471, 519, u)}; });
        m.quad({-484, 9, 519}, {-484, 9, 471}, {-484, 13, 487}, {-484, 13, 503});
        say(18, {-483.8f, 9.4f, 509}, {0, 0, -28}, 2.0f, .3f);
        tourBoat({-544, 0, 480}, PI, 30, 9, 2, 0xf2efe8, 0x1f3f8a, 19, fine);
        tourBoat({-544, 0, 508}, PI, 30, 9, 2, 0xf2efe8, 0x1f3f8a, 19, fine);
        if (fine) {
          solidBox({-530, 0, 474}, {-486, 9, 516}, SF_CONCRETE);
          solidBox({-533, 8.6f, 485}, {-484, 13.7f, 505}, SF_METAL);
          for (float s : {-1.f, 1.f}) solid(SOL_WEDGE, {-508.5f, 0, 495 + s * 17}, {7, 0, 24.5f}, -s * PI / 2, 8.6f, 9, 13.4f, SF_METAL);
          docks({-486, CURB, 508}, {0, 0, -1}, {1, 0, 0}, 26, 4, 4, 3);
          prop(PR_SHELTER, {-456, CURB, 495}, PI / 2);
        }
        break;
      case 39:
        ventTower({-524, 0, 574}, fine);
        break;
      case 38: {  // the tow pound
        pier(-630, SHORE_W, 618, 676, fine, S(0x55555a, M_ASPHALT, .9f));
        shed(-506, -486, 646, 672, CURB, 5.5f, 0x8a8f94, 0x3c4246, fine, true);
        say(20, {-485.9f, 3.9f, 670}, {0, 0, -22}, 1.4f, .1f);
        if (fine) {
          fence({-480, CURB, 619}, {-480, CURB, 628}, 2.6f);
          fence({-480, CURB, 640}, {-480, CURB, 675}, 2.6f);
          m.st = S(0xf2c21a, M_METAL, .5f);
          strut(m, {-480, 1.1f, 628.4f}, {-480, 1.1f, 633}, .1f, .12f);
          for (float z : {627.f, 641.f, 655.f, 669.f})
            for (float x = -622; x < (z > 641 ? -512 : -490); x += 3.1f)
              if (r.chance(.62f) && (z != 641 || x < -520)) tinCar({x, CURB, z}, r.chance(.5f) ? PI / 2 : -PI / 2, r.chance(.8f) ? 1 : 3, carTint(r), true);
          for (float x : {-610.f, -570.f, -530.f}) prop(PR_LAMP, {x, 0, 634}, PI / 2);
        }
        break;
      }
      case 37:
        stumps(-620, -486, 706, 736, 37, fine);
        break;
      case 36:
        drivingRange(fine);
        break;
      case 35:
        stumps(-560, -486, 868, 886, 35, fine);
        break;
      case 34:
        heliport(fine);
        break;
      case 33:
        pier(-600, SHORE_W, 1000, 1050, fine, deck);
        shed(-592, -496, 1005, 1045, CURB, 10, 0x8a5a44, 0x4a4540, fine);
        say(21, {-495.9f, 7, 1042}, {0, 0, -34}, 2.0f, .1f);
        if (fine) docks({-496, CURB, 1044}, {0, 0, -1}, {1, 0, 0}, 38, 5, 5, 4.6f, 1);
        break;
      default:
        break;
    }
  }
  // Stretches of a tile where the railing is left open: z ranges.
  static std::vector<vec2> openings(int n) {
    switch (n) {
      case 58:
        return {{-902, -866}};
      case 55:
        return {{-676, -618}};
      case 57:
      case 56:
        return {{-778, -742}};
      case 52:
      case 51:
        return {{-388, -372}, {-314, -232}};
      case 50:
        return {{-314, -232}};
      case 48:
        return {{-140, -124}};
      case 46:
        return {{2, 23}};
      case 45:
        return {{108, 114}};
      case 44:
        return {{168, 214}};
      case 43:
        return {{262, 274}};
      case 42:
        return {{320, 331}};
      case 41:
        return {{414, 424}};
      case 40:
        return {{466, 524}};
      case 38:
        return {{618, 676}};
      case 36:
        return {{772, 830}};
      case 34:
        return {{926, 966}};
      case 33:
        return {{1000, 1050}};
      default:
        return {};
    }
  }
  void shore(int n, bool fine) {
    const float za = stZ(n + 1), zb = stZ(n), xe = avX(A12), xk = KERB12;
    MB m = mb();
    roads(xk, xe, za, zb);
    Rng r(n * 37 + 1);
    auto rows = [&](float a, float b, auto &&fn) {
      std::vector<vec2> g = openings(n);
      float z = a;
      std::sort(g.begin(), g.end(), [](vec2 p, vec2 q) { return p.x < q.x; });
      for (vec2 q : g) {
        if (q.y <= a || q.x >= b) continue;
        if (q.x > z) fn(z, q.x);
        z = std::max(z, q.y);
      }
      if (z < b) fn(z, b);
    };
    const float RZ = RAMP_FOOT.z, G = RAMP_HW + 1.6f;
    auto pad = [&](float a, float b) {
      if (b - a < .1f) return;
      Poly q = {{SHORE_W, a}, {xk, a}, {xk, b}, {SHORE_W, b}};
      padPoly(q, CURB, S(0xb4aca0, M_SIDEWALK, .9f), S(0xa09a92, M_STONE, .8f, 0, 1), CURB);
      if (fine) solidBox({SHORE_W, RIVERBED, a}, {xk, CURB, b}, SF_CONCRETE);
      m.st = S(0x7c766a, M_STONE, .95f, 0, .6f);
      m.quad({SHORE_W, RIVERBED, a}, {SHORE_W, RIVERBED, b}, {SHORE_W, CURB, b}, {SHORE_W, CURB, a});
    };
    if (RZ > za && RZ - G < zb) {
      pad(za, RZ - G);
    } else if (RZ + G > za && RZ < zb)
      pad(RZ + G, zb);
    else
      pad(za, zb);
    if (fabsf(RZ - za) < 9 || fabsf(RZ - zb) < 9) {
      float a = std::max(za, RZ - G), b = std::min(zb, RZ + G);
      roads(SHORE_W, xk, a, b);
      m.st = S(0x7c766a, M_STONE, .95f, 0, .6f);
      m.quad({SHORE_W, RIVERBED, a}, {SHORE_W, RIVERBED, b}, {SHORE_W, 0, b}, {SHORE_W, 0, a});
      if (fine) solidBox({SHORE_W, RIVERBED, a}, {SHORE_W + 3, 0, b}, SF_ASPHALT);
    }
    std::vector<vec3> bp;
    for (float z = za; z <= zb + .1f; z += 4) bp.push_back({bikeX(z), 0, z});
    Way bw(bp);
    ribbon(bw, 0, bp.size() - 1, -2, 2, CURB + .006f, S(0x46484a, M_ASPHALT, .9f));
    if (fine) stripe(bw, 0, bw.len_, 0, .1f, 0xd8a81c, 1.5f, 1.5f, CURB + .014f);
    const std::vector<vec2> gates = openings(n);
    bool free_ = !(zb > BR_Z - 62 && za < BR_Z + 62) && n != 47 && n != 40 && n != 43;
    float ga = za + stHW(n + 1) + 6, gb = zb - stHW(n) - 6;
    if (n == 51) ga += 8;
    if (n == 52) gb -= 8;
    if (free_) {
      lawn(-465, -460, ga, gb, CURB + .02f);
      for (float z = ga + 5; z < gb - 3; z += fine ? 9.f : 14.f)
        if (std::none_of(gates.begin(), gates.end(), [&](vec2 q) { return z > q.x - 1 && z < q.y + 1 && q.y - q.x < 100; }))
          grove(-462.5f, CURB, z + r.r(-1, 1), r.r(6, 8.5f), fall(r), n * 100 + (int)z, fine);
    }
    // median: a low granite trough down the middle of the avenue
    const float ma = za + stHW(n + 1) + 9, mb_ = zb - stHW(n) - 9;
    std::vector<vec2> med = {{ma, mb_}};
    if (n == 34) med = {{ma, 950}};  // open from there on, where the jump over the dirt lot comes down
    for (vec2 q : med) {
      m.st = S(0x9a938a, M_STONE, .8f, 0, 1);
      m.bbox({xe - 1.2f, 0, q.x}, {xe + 1.2f, .34f, q.y}, 4);
      m.st = S(0x64763e, M_GRASS, .9f);
      m.quad({xe - .95f, .35f, q.y - .25f}, {xe + .95f, .35f, q.y - .25f}, {xe + .95f, .35f, q.x + .25f}, {xe - .95f, .35f, q.x + .25f});
    }
    piers(n, fine);
    ramps(za, zb, fine);
    if (!fine) return;
    for (vec2 q : med) {
      solidBox({xe - 1.2f, 0, q.x}, {xe + 1.2f, .34f, q.y}, SF_CONCRETE, true);
      for (float s : {-1.f, 1.f}) rail({{xe + s * 1.2f, .35f, q.x}, {xe + s * 1.2f, .35f, q.y}}, SF_CONCRETE, "Median Curb");
      foliage(m, {xe, .5f, (q.x + q.y) * .5f}, {.7f, .25f, (q.y - q.x) * .5f - 1}, (int)(900 * (q.y - q.x) / (mb_ - ma)), r, .12f, .05f);
      for (float z = q.x + 9; z < q.y - 4; z += 17)
        if (fabsf(z - BR_Z) > 16) grove(xe, .3f, z, 5.6f, fall(r), n * 100 + 50 + (int)z, true);
    }
    line(xk + .5f, ma, xk + .5f, mb_, .1f, 0xe8e4d8);  // the rest of the paint comes with roads()
    // promenade
    rows(za, zb, [&](float a, float b) {
      if (fabsf(a - RZ) < 9) a = std::max(a, RZ + G);
      if (fabsf(b - RZ) < 9) b = std::min(b, RZ - G);
      if (b - a < 2) return;
      float x = SHORE_W + .35f;
      MB q = mb();
      q.st = S(0x3c4a4a, M_METAL, .5f, 0, .3f);
      for (float y : {.42f, .74f}) strut(q, {x, CURB + y, a}, {x, CURB + y, b}, .03f, .05f);
      q.st = S(0x8c9696, M_METAL, .3f, 0, .8f);
      strut(q, {x, CURB + 1.03f, a}, {x, CURB + 1.03f, b}, .1f, .07f);
      q.st = S(0x3c4a4a, M_METAL, .5f, 0, .3f);
      int k = std::max(1, (int)((b - a) / 2.6f));
      for (int i = 0; i <= k; i++) q.box({x, CURB + .5f, lerp(a, b, (float)i / k)}, {.045f, .5f, .045f}, 12);
      solidBox({x - .05f, 0, a}, {x + .05f, CURB + 1.06f, b}, SF_METAL, true);
      rail({{x, CURB + 1.08f, a}, {x, CURB + 1.08f, b}}, SF_METAL, "River Railing");
    });
    std::vector<vec2> op = openings(n);
    auto blocked = [&](float z, float g) {
      if (fabsf(z - RZ) < 9 + g || fabsf(z - BR_Z) < 21 + g) return true;
      for (vec2 q : op)
        if (z > q.x - g && z < q.y + g) return true;
      return false;
    };
    if (!blocked(za + 30, 1))
      ladder({SHORE_W, WATER_Y, za + 30}, PI, CURB - WATER_Y);
    else if (!blocked(za + 5, 1))
      ladder({SHORE_W, WATER_Y, za + 5}, PI, CURB - WATER_Y);
    else if (!blocked(zb - 5, 1))
      ladder({SHORE_W, WATER_Y, zb - 5}, PI, CURB - WATER_Y);
    for (float z = za + 9; z < zb - 6; z += 19) {
      if (!blocked(z, 3)) {
        prop(PR_BENCH, {-474.6f, CURB, z}, -PI / 2);
        prop(PR_LAMP, {-471, 0, z + 6}, PI);
        if (r.chance(.5f)) prop(PR_TRASH, {-473.6f, CURB, z + 2.4f});
      }
      if (fabsf(z + 4 - RZ) > 12 && fabsf(z + 4 - BR_Z) > 14) {
        prop(PR_LAMP, {xk - .6f, 0, z + 4}, 0);
        if (r.chance(.35f)) prop(PR_HYDRANT, {xk - .8f, CURB, z + 9});
      }
    }
    if (float z = za + stHW(n + 1) + 1; fabsf(z - BR_Z) > 16 && fabsf(z - RZ) > 9) {
      prop(PR_SIGNAL, {xk - .5f, 0, z}, 0);
      prop(PR_SIGNPOST, {xk - .7f, CURB, z + 12}, 0);
    }
  }
  void shoreNear(int n) { shore(n, true); }
  void shoreFar(int n) { shore(n, false); }
