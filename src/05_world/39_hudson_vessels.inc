  // ---- the Manhattan side of the river: 12th Avenue, the promenade, the piers and what is tied up at them ----
  static constexpr float PROM = -466, KERB12 = -453;
  static float bikeX(float z) { return lerp(-457.4f, -466.5f, smooth(58, 26, fabsf(z - BR_Z))); }  // the bike path swings through the arch of the anchorage
  // Timber-edged pier from the bulkhead west to x1. Solid down to the riverbed, so a swimmer meets a wall and looks for a ladder.
  void pier(float x0, float x1, float z0, float z1, bool fine, Finish top, float y = CURB, bool curb = true) {
    MB m = mb();
    m.st = top;
    m.quad({x0, y, z1}, {x1, y, z1}, {x1, y, z0}, {x0, y, z0});
    m.st = S(0x6b6154, M_STONE, .9f, 0, .6f);
    m.bbox({x0, y - .9f, z0}, {x1, y - .001f, z1}, 12);
    m.st = S(0x14171a, M_PLAIN, .95f);
    m.bbox({x0 + 1.1f, RIVERBED, z0 + 1.1f}, {x1 - 1.1f, y - .9f, z1 - 1.1f}, 12);
    if (!fine) return;
    solidBox({x0, RIVERBED, z0}, {x1, y, z1}, SF_CONCRETE);
    m.st = S(0x4a3c30, M_WOOD, .9f, 0, .6f);
    for (float z : {z0 + .25f, z1 - .25f})
      for (float x = x0 + 1.5f; x < x1; x += 4.5f) m.cyl({x, RIVERBED + 4, z}, {x, y - .85f, z}, .22f, .2f, 7, false);
    for (float z = z0 + 3; z < z1; z += 4) m.cyl({x0 + .25f, RIVERBED + 4, z}, {x0 + .25f, y - .85f, z}, .22f, .2f, 7, false);
    if (curb) {
      const Finish tim = S(0x5c4a38, M_WOOD, .85f, 0, .5f);
      auto beam = [&](vec3 lo, vec3 hi) {
        MB q = mb();
        q.st = tim;
        q.bbox(lo, hi, 4);
        solidBox(lo, hi, SF_WOOD, true);
      };
      beam({x0, y, z0}, {x1 - .3f, y + .3f, z0 + .3f});
      beam({x0, y, z1 - .3f}, {x1 - .3f, y + .3f, z1});
      beam({x0, y, z0}, {x0 + .3f, y + .3f, z1});
      rail({{x1, y + .31f, z0 + .15f}, {x0 + .15f, y + .31f, z0 + .15f}, {x0 + .15f, y + .31f, z1 - .15f}, {x1, y + .31f, z1 - .15f}}, SF_WOOD, "Stringpiece");
    }
    m.st = S(0x2c2e30, M_METAL, .6f);
    for (float z : {z0 + .8f, z1 - .8f})
      for (float x = x0 + 5; x < x1 - 2; x += 16) {
        m.cyl({x, y, z}, {x, y + .5f, z}, .17f, .14f, 10, false);
        m.cyl({x, y + .5f, z}, {x, y + .62f, z}, .25f, .25f, 10);
      }
    for (float x : {x0 + 9, (x0 + x1) * .5f}) {
      ladder({x, WATER_Y, z0}, -PI / 2, y - WATER_Y);
      ladder({x + 6, WATER_Y, z1}, PI / 2, y - WATER_Y);
    }
  }
  // A pile that is all that is left of a pier.
  void stumps(float x0, float x1, float z0, float z1, int seed, bool fine) {
    Rng r(seed);
    MB m = mb();
    if (!fine) x1 = std::min(x1, x0 + 70);
    for (float x = x0; x < x1; x += 4.4f)
      for (float z = z0; z < z1; z += 3.6f) {
        if (r.chance(.24f)) continue;
        float h = r.r(-1.7f, .7f), a = r.r(-.16f, .16f);
        vec3 q{x + r.r(-.4f, .4f), 0, z + r.r(-.4f, .4f)};
        m.st = S(rgb(0x4c4034) * r.r(.7f, 1.15f), M_WOOD, .95f, 0, .7f);
        m.cyl({q.x, WATER_Y - 1.4f, q.z}, {q.x + a, h, q.z + a}, .2f, .17f, fine ? 8 : 3, fine);
        if (fine) solid(SOL_CYL, q, {.2f, 0, .2f}, 0, RIVERBED, h, h, SF_WOOD, true);
      }
  }
  // Long shed with a shallow roof along x. Doors on the shore end; windows down both sides.
  void shed(float x0, float x1, float z0, float z1, float y, float h, unsigned wall, unsigned roof, bool fine, bool flat_ = false) {
    MB m = mb();
    m.st = S(wall, M_CORRUGATE, .8f);
    m.bbox({x0, y, z0}, {x1, y + h, z1}, 12);
    float zc = (z0 + z1) * .5f, rise = flat_ ? 0 : (z1 - z0) * .11f;
    m.st = S(roof, M_ROOF, .9f);
    if (flat_)
      m.quad({x0, y + h, z1}, {x1, y + h, z1}, {x1, y + h, z0}, {x0, y + h, z0});
    else {
      const float e = .8f;
      m.quad({x0 - e, y + h - .1f, z1 + e}, {x1 + e, y + h - .1f, z1 + e}, {x1 + e, y + h + rise, zc}, {x0 - e, y + h + rise, zc});
      m.quad({x1 + e, y + h - .1f, z0 - e}, {x0 - e, y + h - .1f, z0 - e}, {x0 - e, y + h + rise, zc}, {x1 + e, y + h + rise, zc});
      m.st = S(wall, M_CORRUGATE, .8f);
      m.quad({x1, y + h, z1}, {x1, y + h, z0}, {x1, y + h + rise, zc}, {x1, y + h, z1});
      m.quad({x0, y + h, z0}, {x0, y + h, z1}, {x0, y + h + rise, zc}, {x0, y + h, z0});
    }
    int n = std::max(1, (int)((x1 - x0) / 7));
    panes({x0, y, z1}, {1, 0, 0}, {0, 0, 1}, x1 - x0, n, 1, 4.6f, 1.7f, h - 3.0f, 3, (int)x0);
    panes({x1, y, z0}, {-1, 0, 0}, {0, 0, -1}, x1 - x0, n, 1, 4.6f, 1.7f, h - 3.0f, 3, (int)x0 + 3);
    if (!fine) return;
    solidBox({x0, y - 1, z0}, {x1, y + h, z1}, SF_METAL);
    if (rise > 0)
      for (float s : {-1.f, 1.f})
        solid(SOL_WEDGE, {(x0 + x1) * .5f, 0, zc + s * (z1 - z0) * .25f}, {(z1 - z0) * .25f, 0, (x1 - x0) * .5f}, s * -PI / 2, y + h - .3f, y + h, y + h + rise,
              SF_METAL);
    m.st = S(0x55595a, M_METAL, .6f);
    for (int i = 0; i <= n; i++) {
      float x = lerp(x0, x1, (float)i / n);
      for (float s : {-1.f, 1.f}) m.box({x, y + h * .5f, (s < 0 ? z0 : z1) + s * .08f}, {.12f, h * .5f, .08f}, 12);
    }
    for (float s : {-1.f, 1.f}) m.box({(x0 + x1) * .5f, y + .5f, (s < 0 ? z0 : z1) + s * .05f}, {(x1 - x0) * .5f, .5f, .05f}, 4);
  }
  // Roll-up doors in a wall. o: foot of the wall, r: along, n: out.
  void docks(vec3 o, vec3 r, vec3 n, float w, int k, float dw, float dh, int tag = -1) {
    MB m = facade(o, r, n);
    for (int i = 0; i < k; i++) {
      float x = (i + .5f) * w / k - dw * .5f;
      rollGate(m, x, 0, dw, dh, tGate, tag < 0 ? -1 : tag + i);
      m.st = S(0xd8a81c, M_PAINT, .7f);
      m.bbox({x - .22f, 0, .02f}, {x - .08f, 1.1f, .14f}, 16);
      m.bbox({x + dw + .08f, 0, .02f}, {x + dw + .22f, 1.1f, .14f}, 16);
    }
  }
  void say(int k, vec3 a, vec3 r, float h, float emis = .05f) { sign(a, r, {0, h, 0}, tSay[k], emis); }
  void lawn(float x0, float x1, float z0, float z1, float y) {
    MB m = mb();
    m.st = S(0x64763e, M_GRASS, .9f);
    m.quad({x0, y, z1}, {x1, y, z1}, {x1, y, z0}, {x0, y, z0});
  }
  // Leafy crown for planting in numbers: a few hundred vertices near, one blob far away.
  void grove(float x, float y, float z, float h, unsigned leaf, int seed, bool fine) {
    Rng r(seed);
    MB m = mb();
    m.st = S(0x4a3a2c, M_WOOD, .9f, 0, 1);
    m.cyl({x, y - .4f, z}, {x + r.r(-.2f, .2f), y + h * .5f, z}, h * .028f, h * .016f, fine ? 7 : 4, false);
    vec3 c{x, y + h * .66f, z}, lc = rgb(leaf) * r.r(.8f, 1.1f);
    if (!fine) {
      m.crown(c, {h * .27f, h * .34f, h * .27f}, lc * .9f, (float)seed);
      return;
    }
    for (int b = 0; b < 4; b++) {
      float a = TAU * b / 4 + r.r(0, 1);
      m.cyl({x, y + h * r.r(.3f, .45f), z}, {x + cosf(a) * h * .16f, y + h * .66f, z + sinf(a) * h * .16f}, h * .012f, h * .006f, 5, false);
    }
    for (int i = 0; i < 130; i++) {
      vec3 d = r.dir(), t = c + vec3{d.x * h * .27f, d.y * h * .34f, d.z * h * .27f} * r.r(.32f, 1.05f), n = norm(d + r.dir() * .7f),
           u = norm(cross(n, r.dir())), w = cross(n, u);
      float s = h * r.r(.055f, .090f);
      m.st = S(lc * r.r(.65f, 1.2f), M_LEAF, .85f);
      vec2 o{(float)r.i(9), (float)r.i(9)};
      uint32_t k = m.vert(t - u * s - w * s, d, o);
      m.vert(t + u * s - w * s, d, {o.x + 1, o.y});
      m.vert(t + u * s + w * s, d, {o.x + 1, o.y + 1});
      m.vert(t - u * s + w * s, d, {o.x, o.y + 1});
      m.tri(k, k + 1, k + 2);
      m.tri(k, k + 2, k + 3);
    }
    solid(SOL_CYL, {x, 0, z}, {.2f, 0, .2f}, 0, y - .5f, y + 3, y + 3, SF_WOOD, true);
  }
  static unsigned fall(Rng &r) {
    static const unsigned c[] = {0x5f7a30, 0x6c8232, 0xb79a2a, 0xc8761c, 0xa8481f, 0x4f6e2c, 0xd0a030};
    return c[r.i(7)];
  }
  // Swept-wing carrier jet, nose +x. kind: 0 twin-tail fighter, 1 single-tail attack plane.
  void jet(vec3 p, float yaw, int kind, bool fine) {
    MB m = mb();
    m.X = mAt(p, yaw);
    Finish sk = S(kind ? 0xb8bec0 : 0x8f999e, M_METAL, .55f), dk = S(0x4a5256, M_METAL, .6f);
    int seg = fine ? 14 : 6;
    m.st = sk;
    lathe(m, {-6.5f, 2.0f, 0}, {1, 0, 0}, {{.55f, 0}, {.8f, 1.2f}, {.95f, 4}, {.95f, 8}, {.72f, 11}, {.34f, 13.6f}, {.02f, 15}}, seg);
    m.st = dk;
    lathe(m, {-6.5f, 2.0f, 0}, {-1, 0, 0}, {{.55f, 0}, {.42f, .5f}, {.02f, .52f}}, seg);
    m.st = sk;
    for (float s : {-1.f, 1.f}) {
      m.st = sk;
      auto Q = [&](float x, float y, float z) { return vec3{x, y, z * s}; };
      plate(m, Q(2.6f, 2.0f, .7f), Q(-1.6f, 1.95f, 5.4f), Q(-3.3f, 1.95f, 5.4f), Q(-3.6f, 2.0f, .7f), .14f);
      plate(m, Q(-4.2f, 2.05f, .6f), Q(-6.0f, 2.05f, 2.9f), Q(-7.2f, 2.05f, 2.9f), Q(-6.7f, 2.05f, .6f), .1f);
      if (!kind) {
        plate(m, Q(-3.4f, 2.5f, .75f), Q(-5.6f, 5.0f, 1.25f), Q(-6.7f, 5.0f, 1.25f), Q(-6.0f, 2.5f, .75f), .1f);
        m.st = dk;
        m.box(Q(1.2f, 1.75f, 1.05f), {2.4f, .5f, .32f});
        m.st = sk;
      }
      if (fine) {
        m.st = S(0xe8e4d8, M_PLAIN, .6f);
        m.cyl(Q(-3.4f, 1.75f, 3.4f), Q(.2f, 1.75f, 3.4f), .12f, .1f, 8);
        m.st = S(0x2a2c2e, M_METAL, .5f);
        m.cyl(Q(-1.8f, .5f, 1.2f), Q(-1.8f, 1.6f, .7f), .07f, .07f, 6, false);
        m.st = S(0x141414, M_RUBBER, .9f);
        m.cyl(Q(-1.8f, .38f, 1.05f), Q(-1.8f, .38f, 1.35f), .38f, .38f, 14);
      }
    }
    m.st = sk;
    if (kind) plate(m, {-3.2f, 2.8f, .06f}, {-6.0f, 5.6f, .06f}, {-7.1f, 5.6f, .06f}, {-6.4f, 2.8f, .06f}, .12f);
    m.st = S(0x2a3a40, M_METAL, .12f, 0, .9f);
    m.ball({4.6f, 2.72f, 0}, {1.5f, .52f, .48f}, fine ? 14 : 6, fine ? 8 : 4);
    m.st = dk;
    m.cyl({5.2f, .3f, 0}, {5.0f, 1.5f, 0}, .08f, .08f, 6, false);
    if (fine) {
      m.st = S(0x141414, M_RUBBER, .9f);
      m.cyl({5.2f, .3f, -.12f}, {5.2f, .3f, .12f}, .3f, .3f, 14);
      vec3 f = yawDir(yaw);
      solid(SOL_BOX, p + f * .8f, {7.2f, 0, .95f}, yaw, p.y, p.y + 2.9f, p.y + 2.9f, SF_METAL, true);
      solid(SOL_BOX, p - f * 1.6f, {2.4f, 0, 5.2f}, yaw, p.y + 1.7f, p.y + 2.0f, p.y + 2.0f, SF_METAL, true);
    }
  }
  void helicopter(vec3 p, float yaw, unsigned c, unsigned trim, bool fine) {
    MB m = mb();
    m.X = mAt(p, yaw);
    m.st = S(c, M_CARPAINT, .25f);
    int s = fine ? 18 : 8;
    m.ball({.4f, 1.75f, 0}, {2.3f, 1.15f, 1.05f}, s, s / 2);
    m.st = S(trim, M_CARPAINT, .3f);
    m.cyl({-1.4f, 2.1f, 0}, {-6.4f, 2.5f, 0}, .42f, .14f, s / 2, false);
    plate(m, {-5.9f, 2.4f, .05f}, {-7.2f, 4.0f, .05f}, {-7.7f, 4.0f, .05f}, {-6.6f, 2.4f, .05f}, .1f);
    m.st = S(0x1c2a30, M_METAL, .08f, 0, 1);
    m.ball({1.25f, 1.85f, 0}, {1.55f, .88f, .97f}, s, s / 2);
    m.st = S(0x2a2c2e, M_METAL, .5f);
    m.cyl({0, 2.8f, 0}, {0, 3.35f, 0}, .14f, .1f, 8);
    for (int k = 0; k < 4; k++) {
      float a = k * PI / 2 + .5f;
      vec3 d{cosf(a), 0, sinf(a)};
      strut(m, {d.x * .2f, 3.3f, d.z * .2f}, {d.x * 5.4f, 3.16f, d.z * 5.4f}, .3f, .035f);
    }
    if (!fine) return;
    m.cyl({-6.9f, 3.0f, .2f}, {-6.9f, 3.0f, .26f}, .85f, .85f, 16);
    for (float q : {-1.05f, 1.05f}) {
      m.cyl({-1.7f, .08f, q}, {2.1f, .08f, q}, .055f, .055f, 7);
      m.cyl({2.1f, .08f, q}, {2.5f, .3f, q}, .055f, .04f, 7);
      for (float x : {-1.f, 1.1f}) m.cyl({x, .08f, q}, {x, .95f, q * .6f}, .045f, .045f, 6, false);
    }
    solid(SOL_BOX, p + yawDir(yaw) * .3f, {2.2f, 0, 1.0f}, yaw, p.y, p.y + 2.8f, p.y + 2.8f, SF_METAL, true);
    solid(SOL_BOX, p - yawDir(yaw) * 4.4f, {2.6f, 0, .25f}, yaw, p.y + 1.7f, p.y + 2.7f, p.y + 2.7f, SF_METAL, true);
  }
  // Passenger boat with glazed decks, bow +x, stern at p. decks: how many; name: sign on its side, or -1.
  void tourBoat(vec3 p, float yaw, float L, float B, int decks, unsigned hullC, unsigned band_, int name, bool fine) {
    MB m = mb();
    m.X = mAt(p, yaw);
    Finish wh = S(0xeeece4, M_PLAIN, .45f);
    float y = .1f;
    hull(m, L, B, y + .5f, 2.4f, S(hullC, M_CARPAINT, .4f), 0x5a1e18, fine ? 14 : 7, .6f, .8f, .86f);
    m.st = S(0x8a8f8e, M_PLAIN, .8f);
    deckTop(m, L, B, y, .6f, .86f, 0, fine ? 12 : 6);
    float a = L * .06f, b = L * .74f, w = B * .5f - .55f;
    for (int d = 0; d < decks; d++) {
      float y0 = y + d * 2.6f, k = d * .8f;
      m.st = wh;
      m.bbox({a + k, y0, -w}, {b - k * 2, y0 + .85f, w}, 4);
      m.bbox({a + k - .4f, y0 + 2.35f, -w - .25f}, {b - k * 2 + .6f, y0 + 2.6f, w + .25f});
      m.st = S(band_, M_PLAIN, .5f);
      m.bbox({a + k, y0 + .85f, -w - .02f}, {b - k * 2, y0 + 1.0f, w + .02f}, 12);
      for (int s = 0; s < 2; s++) {
        MB q = facade(xform(m.X, {s ? b - k * 2 : a + k, y0 + 1, s ? -w : w}), xdir(m.X, {s ? -1.f : 1.f, 0, 0}), xdir(m.X, {0, 0, s ? -1.f : 1.f}));
        q.st = S(0xffffff, M_WINDOW, .1f);
        float l = b - a - 3 * k;
        q.quadUV({0, 0, 0}, {l, 0, 0}, {l, 1.36f, 0}, {0, 1.36f, 0}, {s * 40.f + d * 13, 1, s * 40.f + d * 13 + l, 2.36f});
        q.st = wh;
        if (fine)
          for (float x = 0; x <= l; x += 2.4f) q.bbox({x - .07f, 0, 0}, {x + .07f, 1.36f, .05f}, 16);
      }
      m.st = S(0x24343a, M_METAL, .1f, 0, .9f);
      m.quad({b - k * 2, y0 + 1, w}, {b - k * 2, y0 + 1, -w}, {b - k * 2, y0 + 2.36f, -w}, {b - k * 2, y0 + 2.36f, w});
      m.quad({a + k, y0 + 1, -w}, {a + k, y0 + 1, w}, {a + k, y0 + 2.36f, w}, {a + k, y0 + 2.36f, -w});
    }
    float yt = y + decks * 2.6f;
    m.st = wh;
    m.bbox({b * .55f, yt, -1.6f}, {b * .55f + 3.4f, yt + 1, 1.6f}, 4);
    m.st = S(0x24343a, M_METAL, .1f, 0, .9f);
    m.bbox({b * .55f + .05f, yt + 1, -1.55f}, {b * .55f + 3.35f, yt + 1.7f, 1.55f}, 12);
    m.st = wh;
    m.bbox({b * .55f - .3f, yt + 1.7f, -1.9f}, {b * .55f + 3.8f, yt + 1.9f, 1.9f});
    m.cyl({b * .5f, yt, 0}, {b * .5f, yt + 4.6f, 0}, .07f, .04f, 6, false);
    if (name >= 0)
      for (int s = 0; s < 2; s++) {
        float w2 = L * .44f;
        decal(m, {s ? a + L * .56f : a + L * .12f, -1.25f, s ? -B * .5f - .06f : B * .5f + .06f}, {s ? -w2 : w2, 0, 0}, {0, w2 * .115f, 0}, tSay[name]);
      }
    if (!fine) return;
    m.st = S(0xb8bcbc, M_METAL, .4f, 0, .7f);
    for (float s : {-1.f, 1.f})
      for (float h : {.5f, 1.f}) {
        m.cyl({a + decks * .8f, yt + h, s * w}, {b - decks * 1.6f, yt + h, s * w}, .025f, .025f, 5, false);
        if (h > .9f)
          for (float x = a + decks * .8f; x < b - decks * 1.6f; x += 2) m.cyl({x, yt, s * w}, {x, yt + 1, s * w}, .02f, .02f, 5, false);
      }
    hullSolid(p, yaw, L, B, y, SF_METAL);
    vec3 f = yawDir(yaw);
    solid(SOL_BOX, p + f * ((a + b) * .5f), {(b - a) * .5f, 0, w}, yaw, y, yt, yt, SF_METAL);
  }
  void container(MB &m, vec3 lo, bool alongX, unsigned c, int tag, float L = 12.2f) {
    vec3 h = alongX ? vec3{L * .5f, 1.3f, 1.22f} : vec3{1.22f, 1.3f, L * .5f}, q = lo + vec3{alongX ? L * .5f : 1.22f, 1.3f, alongX ? 1.22f : L * .5f};
    m.st = S(c, M_CORRUGATE, .7f);
    m.box(q, h, 4);
    if (tag >= 0) {
      float s = tag & 1 ? 1.f : -1.f, w = 6;
      if (alongX)
        decal(m, {q.x - s * w * .5f, lo.y + .7f, q.z + s * 1.235f}, {s * w, 0, 0}, {0, w * .2f, 0}, tSay[32 + (tag >> 1) % 6]);
      else
        decal(m, {q.x + s * 1.235f, lo.y + .7f, q.z + s * w * .5f}, {0, 0, -s * w}, {0, w * .2f, 0}, tSay[32 + (tag >> 1) % 6]);
    }
  }

  // USS Vigilance: flight deck 15 m above the river, reached by a long ramp from the pier; a stunt jump over the bow.
  void carrier(bool fine) {
    const float XS = -488, L = 214, ZC = 46, Y = 15, B = 32;
    MB m = mb();
    vec3 p{XS, 0, ZC};
    m.X = mAt(p, PI);
    Finish gr = S(0x6d777c, M_PLAIN, .6f), dk = S(0x4b5054, M_ASPHALT, .9f);
    hull(m, L - 4, B - 4, Y - 1.4f, 14, S(0x7c868a, M_METAL, .75f, 0, .25f), 0x4e1d1a, fine ? 26 : 12, .62f, .0f, .8f);
    std::vector<vec2> o = {{0, -17},         {L * .42f, -17}, {L * .60f, -14}, {L * .97f, -9.5f}, {L, -7},        {L, 7},
                           {L * .97f, 9.5f}, {L * .78f, 14},  {L * .70f, 21},  {L * .22f, 21},    {L * .12f, 15}, {0, 15}};
    m.st = dk;
    for (size_t i = 0; i + 1 < o.size() / 2; i++) {
      vec2 a = o[i], b = o[i + 1], c = o[o.size() - 2 - i], d = o[o.size() - 1 - i];
      m.quad({d.x, Y, d.y}, {c.x, Y, c.y}, {b.x, Y, b.y}, {a.x, Y, a.y});
      m.st = S(0x5a6266, M_METAL, .7f);
      m.quad({a.x, Y - 1.6f, a.y}, {b.x, Y - 1.6f, b.y}, {c.x, Y - 1.6f, c.y}, {d.x, Y - 1.6f, d.y});
      m.st = dk;
    }
    m.st = gr;
    for (size_t i = 0; i < o.size(); i++) {
      vec2 a = o[i], b = o[(i + 1) % o.size()];
      m.quad({b.x, Y - 1.6f, b.y}, {a.x, Y - 1.6f, a.y}, {a.x, Y, a.y}, {b.x, Y, b.y});
    }
    const mat4 M0 = m.X;
    auto W_ = [&](vec3 q) { return xform(M0, q); };
    auto mark = [&](vec2 a, vec2 b, float w, unsigned c) {
      m.st = S(c, M_PAINT, .8f);
      vec2 d = norm(b - a), n{-d.y * w * .5f, d.x * w * .5f};
      m.quad({a.x + n.x, Y + .012f, a.y + n.y}, {b.x + n.x, Y + .012f, b.y + n.y}, {b.x - n.x, Y + .012f, b.y - n.y}, {a.x - n.x, Y + .012f, a.y - n.y});
    };
    mark({3, -5}, {L * .72f, 13}, .5f, 0xe8e4d8);
    mark({5, -14}, {L * .55f, 2}, .4f, 0xe8e4d8);
    for (int i = 0; i < 9; i++) {
      vec2 a{6.f + i * 14, -9 + i * 1.7f};
      mark(a, a + vec2{7, .85f}, .35f, 0xd8a81c);
    }
    mark({L * .6f, -6}, {L - 4, -4}, .35f, 0xd8d4c8);
    mark({L * .6f, 6}, {L - 4, 4}, .35f, 0xd8d4c8);
    m.st = S(0xffffff, M_SIGN, .8f);
    m.quadUV({L - 12, Y + .02f, 5}, {L - 12, Y + .02f, -5}, {L - 22, Y + .02f, -5}, {L - 22, Y + .02f, 5}, tSay[2]);
    for (int s = 0; s < 2; s++) decal(m, {s ? L - 9.f : L - 25, Y - 6.5f, s ? -6.9f : 6.9f}, {s ? -14.f : 14, 0, s ? -5.f : -5.f}, {0, 5, 0}, tSay[2]);
    const float ix = L * .47f;
    m.st = gr;
    auto bx = [&](vec3 lo, vec3 hi) {
      m.bbox(lo, hi, 4);
      if (fine) {
        vec3 a = W_(lo), b = W_(hi);
        solidBox({std::min(a.x, b.x), lo.y, std::min(a.z, b.z)}, {std::max(a.x, b.x), hi.y, std::max(a.z, b.z)}, SF_METAL);
      }
    };  // the island, on the starboard side
    bx({ix, Y, -16.6f}, {ix + 26, Y + 6, -10});
    bx({ix + 3, Y + 6, -16.2f}, {ix + 22, Y + 9.4f, -10.6f});
    bx({ix + 6, Y + 9.4f, -15.8f}, {ix + 18, Y + 12.4f, -10});
    m.bbox({ix + 8, Y + 12.4f, -15}, {ix + 13, Y + 18, -11.5f}, 4);
    m.st = S(0x26292b, M_METAL, .6f);
    m.bbox({ix + 7.8f, Y + 18, -15.2f}, {ix + 13.2f, Y + 19, -11.3f}, 4);
    m.st = S(0x24343a, M_METAL, .1f, 0, .9f);
    m.bbox({ix + 5.9f, Y + 10.6f, -15.9f}, {ix + 18.1f, Y + 11.8f, -9.9f}, 12);
    m.st = S(0x6a7276, M_METAL, .6f);
    m.cyl({ix + 15.5f, Y + 12, -13}, {ix + 15.5f, Y + 31, -13}, .45f, .18f, fine ? 8 : 4, false);
    for (float h : {19.f, 23.f, 27.f}) m.bbox({ix + 15.2f, Y + h, -13 - (31 - h) * .4f}, {ix + 15.8f, Y + h + .25f, -13 + (31 - h) * .4f});
    m.bbox({ix + 13.4f, Y + 22, -15.6f}, {ix + 13.8f, Y + 25, -10.4f});
    for (int k = 0; k < 2; k++) decal(m, {ix + (k ? 25.f : 1), Y + 2.6f, k ? -16.65f : -9.95f}, {k ? -10.f : 10, 0, 0}, {0, 2.4f, 0}, tSay[1]);
    struct Pk {
      float x, z, a;
      int k;
    };
    for (Pk q : {Pk{L * .70f, 16.6f, -2.6f, 0}, Pk{L * .30f, -11, -.4f, 1}, Pk{L * .21f, -11, -.4f, 1}, Pk{L * .60f, 15.6f, -2.6f, 0},
                 Pk{L * .50f, 16.6f, -2.6f, 0}, Pk{L * .40f, 16.6f, -2.6f, 1}})
      jet(W_({q.x, Y, q.z}), PI + q.a, q.k, fine);
    helicopter(W_({L * .12f, Y, 9.5f}), 2.2f, 0x6a7a5a, 0x5a6a4c, fine);
    // the ramp up from the pier, and the pier's gangway shed
    vec3 a{-500, CURB, 17}, b{-606, Y, 17};
    Way w({a, b});
    ribbon(w, 0, 1, -3.4f, 3.4f, .01f, S(0x9a958a, M_SIDEWALK, .9f));
    m.X = mat4();
    m.st = S(0x7f8a8e, M_METAL, .6f);
    m.quad({a.x, -.3f, 20.4f}, {b.x, Y - .5f, 20.4f}, {b.x, Y - .5f, 13.6f}, {a.x, -.3f, 13.6f});
    for (float z : {13.6f, 20.4f}) {
      strut(m, {a.x, a.y - .1f, z}, {b.x, b.y - .1f, z}, .14f, .5f);
      if (z < 17) strut(m, {a.x, a.y + 1, z}, {b.x, b.y + 1, z}, .07f, .07f);
    }
    m.st = S(0x9a958a, M_SIDEWALK, .9f);
    m.bbox({-618, Y - .5f, 13.6f}, {-606, Y, 26.2f});
    m.st = S(0x7f8a8e, M_METAL, .6f);
    for (float x = -524; x > -620; x -= 15) {
      float y = std::min(Y, lerp(CURB, Y, (-500 - x) / 106)) - .5f;
      for (float z : {14.f, 20.f}) m.cyl({x, CURB, z}, {x, y, z}, .2f, .2f, 8, false);
      if (fine) solidBox({x - .25f, 0, 13.75f}, {x + .25f, y, 20.25f}, SF_METAL, true);
    }
    for (float z : {7.8f, 0.f})
      if (z > 1) {
        m.st = S(0xffffff, M_PLAIN);
        shed(-560, -492, 3.4f, 11.2f, CURB, 5, 0xd8d8d0, 0x4c5a66, fine);
        say(1, {-491.6f, 3, 11.2f}, {0, 0, -7.8f}, 1.6f);
      }
    if (!fine) return;
    slope(a, b, 3.4f, 1.2f, 0, SF_METAL, false, .2f);
    slope({a.x - 14, a.y + 1.98f, 13.6f}, {b.x, b.y, 13.6f}, .06f, .2f, 1.04f, SF_METAL, true);
    rail({{a.x, a.y + 1.05f, 13.6f}, {b.x, b.y + 1.05f, 13.6f}}, SF_METAL, "Gangway Rail");
    solidBox({-618, Y - 1.6f, 13.6f}, {-606, Y, 26.2f}, SF_METAL);
    for (vec2 z : {vec2{13.6f, 13.7f}}) solidBox({-618, Y, z.x}, {-606, Y + 1.04f, z.y}, SF_METAL, true);
    hullSolid(p, PI, L - 4, B - 4, Y - 1.4f);
    auto wp = [&](std::initializer_list<int> id) {
      Poly q;
      for (int i : id) {
        vec3 v = W_({o[i].x, 0, o[i].y});
        q.push_back({v.x, v.z});
      }
      solidPoly(q, Y - 1.6f, Y, SF_ASPHALT);
    };
    wp({0, 1, 2, 9, 10, 11});
    wp({2, 3, 6, 7, 8, 9});
    wp({3, 4, 5, 6});
    // safety nets along the deck edge, catwalk lights, planes' chocks and the jump
    m.st = S(0xb8a030, M_PAINT, .7f);
    for (size_t i = 0; i < o.size(); i++) {
      vec3 u = W_({o[i].x, Y + .06f, o[i].y}), v = W_({o[(i + 1) % o.size()].x, Y + .06f, o[(i + 1) % o.size()].y});
      if (i == 4) continue;
      m.st = S(0xc0b04a, M_METAL, .6f);
      strut(m, u, v, .22f, .14f);
      rail({u + vec3{0, .08f, 0}, v + vec3{0, .08f, 0}}, SF_METAL, "Flight Deck Edge");
    }
    kicker(XS - L + 9, ZC, PI, 7, 4, 2.6f, Y);
    say(3, {XS - L * .5f, Y + .02f, ZC - 1}, {-1, 0, 0}, .01f);
    ladder({XS - 60, WATER_Y, ZC + 16}, PI / 2, Y - WATER_Y);
  }
  void submarine(vec3 p, bool fine) {
    MB m = mb();
    m.X = mAt(p, PI);
    m.st = S(0x24282a, M_METAL, .6f);
    int s = fine ? 20 : 8;
    lathe(m, {0, WATER_Y + .2f, 0}, {1, 0, 0}, {{.1f, 0}, {1.4f, 8}, {2.7f, 20}, {2.9f, 32}, {2.9f, 66}, {2.4f, 78}, {1.3f, 84}, {.05f, 87}}, s);
    m.bbox({44, .4f, -.85f}, {53, 6.2f, .85f}, 4);
    m.bbox({47, 4.6f, -3}, {49, 4.8f, 3});
    m.bbox({22, .4f, -1.0f}, {66, .9f, 1.0f}, 4);
    m.cyl({50, 6, 0}, {50, 9.4f, 0}, .12f, .1f, 6);
    m.cyl({47.5f, 6, .3f}, {47.5f, 8.4f, .3f}, .09f, .08f, 6);
    m.st = S(0xffffff, M_SIGN);
    decal(m, {45.5f, 2.6f, .87f}, {5, 0, 0}, {0, 1.7f, 0}, tSay[4]);
    decal(m, {50.5f, 2.6f, -.87f}, {-5, 0, 0}, {0, 1.7f, 0}, tSay[4]);
    if (fine) {
      solidBox({p.x - 82, RIVERBED, p.z - 2.4f}, {p.x - 6, .9f, p.z + 2.4f}, SF_METAL);
      solidBox({p.x - 53, .9f, p.z - .85f}, {p.x - 44, 6.2f, p.z + .85f}, SF_METAL);
      rail({{p.x - 22, .92f, p.z + 1}, {p.x - 66, .92f, p.z + 1}}, SF_METAL, "Submarine");
    }
  }
  // Delta-winged airliner of another age, on a barge.
  void airliner(vec3 p, float yaw, bool fine) {
    MB m = mb();
    m.X = mAt(p, yaw);
    Finish wh = S(0xf2f1ec, M_CARPAINT, .3f);
    int s = fine ? 18 : 8;
    m.st = wh;
    lathe(m, {-24, 5.2f, 0}, {1, 0, 0}, {{.06f, 0}, {.9f, 8}, {1.45f, 16}, {1.45f, 42}, {1.1f, 49}, {.5f, 54}, {.04f, 58}}, s);
    for (float q : {-1.f, 1.f}) {
      auto Q = [&](float x, float z) { return vec3{x, 4.6f, z * q}; };
      plate(m, Q(20, .8f), Q(2, 4.2f), Q(-16, 4.2f), Q(-18, .8f), .4f);
      plate(m, Q(2, 4.2f), Q(-13, 12.4f), Q(-16.5f, 12.4f), Q(-16, 4.2f), .25f);
      m.st = S(0xb8bcc0, M_METAL, .4f);
      m.box(Q(-11, 5.6f) - vec3{0, 1.1f, 0}, {5.5f, .8f, 1.3f});
      m.st = wh;
      m.st = S(0x2a2c2e, M_METAL, .6f);
      m.cyl({-4, 0, q * 3.4f}, {-4, 4.3f, q * 3.4f}, .2f, .2f, 6, false);
      m.st = wh;
    }
    plate(m, {-10, 6.4f, .12f}, {-22, 12.6f, .12f}, {-26, 12.6f, .12f}, {-23, 6, .12f}, .24f);
    m.st = S(0x2a2c2e, M_METAL, .6f);
    m.cyl({19, 0, 0}, {19, 4.2f, 0}, .18f, .18f, 6, false);
    m.st = S(0x24343a, M_METAL, .15f, 0, .8f);
    for (float q : {-1.f, 1.f}) m.bbox({-6, 5.55f, q * 1.40f - .05f}, {22, 5.8f, q * 1.40f + .05f}, 12);
    decal(m, {2, 6.0f, 1.32f}, {12, 0, 0}, {0, .85f, 0}, tSay[5]);
    decal(m, {14, 6.0f, -1.32f}, {-12, 0, 0}, {0, .85f, 0}, tSay[5]);
    if (fine) {
      vec3 f = yawDir(yaw);
      solid(SOL_BOX, p + f * 3, {26, 0, 1.4f}, yaw, 3.6f, 6.6f, 6.6f, SF_METAL);
      solid(SOL_BOX, p - f * 9, {9, 0, 10}, yaw, 4.2f, 4.65f, 4.65f, SF_METAL, true);
    }
  }
  // The cruise ship at the passenger terminal.
  void liner(bool fine) {
    const float XS = -486, L = 212, B = 27, ZC = -334;
    vec3 p{XS, 0, ZC};
    MB m = mb();
    m.X = mAt(p, PI);
    Finish wh = S(0xf2f0ea, M_PLAIN, .45f);
    hull(m, L, B, 7.5f, 16, S(0x1d2c52, M_CARPAINT, .45f), 0x7a2018, fine ? 26 : 12, .68f, 2.2f, .85f);
    m.st = S(0xa8805a, M_WOOD, .8f, 0, .4f);
    deckTop(m, L, B, 7.5f, .68f, .85f, 2.2f, fine ? 20 : 8);
    const int N = 6;
    for (int d = 0; d < N; d++) {
      float x0 = 10 + d * 1.6f, x1 = L * .80f - d * 4.2f, w = B * .5f - .6f - (d > 3 ? 1.2f : 0), y = 7.5f + d * 2.9f;
      m.st = wh;
      m.bbox({x0, y, -w}, {x1, y + 2.9f, w}, 4);
      m.bbox({x0 - .8f, y + 2.7f, -w - .6f}, {x1 + 1.2f, y + 2.9f, w + .6f});
      for (int s = 0; s < 2; s++) {
        MB q = facade(xform(m.X, {s ? x1 : x0, y, s ? -w : w}), xdir(m.X, {s ? -1.f : 1.f, 0, 0}), xdir(m.X, {0, 0, s ? -1.f : 1.f}));
        float l = x1 - x0;
        q.st = S(0xffffff, M_WINDOW, .1f);
        q.quadUV({1, .5f, .03f}, {l - 1, .5f, .03f}, {l - 1, 2.3f, .03f}, {1, 2.3f, .03f}, {d * 31.f + s * 77, .9f, d * 31.f + s * 77 + l - 2, 2.7f});
        if (fine) {
          q.st = wh;
          for (float x = 1; x < l; x += 3.1f) q.bbox({x - .09f, 0, 0}, {x + .09f, 2.7f, .5f}, 16);
          q.st = S(0x8fb0b8, M_METAL, .2f, 0, .6f);
          q.quad({1, .1f, .52f}, {l - 1, .1f, .52f}, {l - 1, 1.0f, .52f}, {1, 1.0f, .52f});
        }
      }
      m.st = S(0x24343a, M_METAL, .12f, 0, .9f);
      if (d >= 3) m.bbox({x1 - .1f, y + .9f, -w + .4f}, {x1 + .04f, y + 2.2f, w - .4f}, 12);
    }
    float yt = 7.5f + N * 2.9f;
    m.st = wh;
    m.bbox({60, yt, -8}, {120, yt + 3, 8}, 4);
    m.st = S(0x2f86b8, M_METAL, .08f, 0, .4f);
    m.quad({28, yt + .06f, 4}, {48, yt + .06f, 4}, {48, yt + .06f, -4}, {28, yt + .06f, -4});
    m.st = S(0xd8481f, M_CARPAINT, .4f);
    for (float x : {66.f, 88.f}) {
      vec3 a{x, yt + 3, 0}, b{x - 3.4f, yt + 12.5f, 0};
      m.cyl(a, b, 3.6f, 3.1f, fine ? 20 : 8, false);
      m.st = S(0x1d2c52, M_PLAIN, .5f);
      m.cyl(b - vec3{0, 1.8f, 0}, b + vec3{-.1f, .2f, 0}, 3.2f, 3.2f, fine ? 20 : 8);
      m.st = S(0xd8481f, M_CARPAINT, .4f);
    }
    m.st = wh;
    m.cyl({112, yt + 3, 0}, {110, yt + 15, 0}, .5f, .2f, 8, false);
    m.bbox({109.6f, yt + 9, -4}, {111.4f, yt + 9.4f, 4});
    for (int s = 0; s < 2; s++) {
      float z = (B * .5f + .9f) * (s ? -1 : 1);
      if (fine || s == 0)
        for (float x = 24; x < 150; x += 12) {
          m.st = S(0xe8641c, M_CARPAINT, .4f);
          m.ball({x, 11.2f, z}, {4.0f, 1.0f, 1.1f}, fine ? 10 : 6, fine ? 6 : 4);
          m.st = wh;
          m.box({x, 11.8f, z}, {3.2f, .7f, .9f});
        }
      decal(m, {s ? L * .93f : L * .72f, 4.6f, s ? -B * .5f + .8f : B * .5f - .8f}, {s ? -L * .2f : L * .2f, 0, s ? -4.2f : -4.2f}, {0, 2.9f, 0}, tSay[6]);
    }
    decal(m, {-.1f, 3, -7}, {0, 0, 14}, {0, 1.6f, 0}, tSay[6]);
    if (fine) {
      hullSolid(p, PI, L, B, 7.5f);
      solidBox({XS - L * .80f, 7.5f, ZC - B * .5f + .6f}, {XS - 10, yt, ZC + B * .5f - .6f}, SF_METAL);
      m.X = mat4();
      m.st = S(0xe8e8e2, M_METAL, .6f);
      strut(m, {-560, 9.6f, -315}, {-560, 9.6f, -320}, 3, 3);
    }
  }
