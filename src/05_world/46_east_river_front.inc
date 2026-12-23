  // ---- the East River front ----
  void east(int n, bool fine) {
    const float za = stZ(n + 1), zb = stZ(n), xw = avX(A1), xk = xw + 8, xd = EDR_X - EDR_HW, xe = EDR_X + EDR_HW;
    MB m = mb();
    Rng r(n * 53 + 9);
    m.st = S(0x434345, M_ASPHALT, .9f);
    m.quad({xw, 0, zb}, {xk, 0, zb}, {xk, 0, za}, {xw, 0, za});
    m.quad({xd, 0, zb}, {xe, 0, zb}, {xe, 0, za}, {xd, 0, za});
    auto cross_ = [](int s) { return s == 59 || s == 42 || s == 34; };
    float a = za + (cross_(n + 1) ? stHW(n + 1) : 0), b = zb - (cross_(n) ? stHW(n) : 0);
    if (cross_(n + 1)) m.quad({xk, 0, a}, {xd, 0, a}, {xd, 0, za}, {xk, 0, za});
    if (cross_(n)) m.quad({xk, 0, zb}, {xd, 0, zb}, {xd, 0, b}, {xk, 0, b});
    padPoly({{xk, a}, {xd - .02f, a}, {xd - .02f, b}, {xk, b}}, CURB, S(0xb4aca0, M_SIDEWALK, .9f), S(0xa09a92, M_STONE, .8f, 0, 1), CURB);
    padPoly({{xe, za}, {SHORE_E, za}, {SHORE_E, zb}, {xe, zb}}, CURB, S(0xb4aca0, M_SIDEWALK, .9f), S(0xa09a92, M_STONE, .8f, 0, 1), CURB);
    m.st = S(0x7c766a, M_STONE, .95f, 0, .6f);
    m.quad({SHORE_E, RIVERBED, zb}, {SHORE_E, RIVERBED, za}, {SHORE_E, CURB, za}, {SHORE_E, CURB, zb});
    const Finish conc = S(0xb8b0a0, M_STONE, .85f, 0, 1);
    m.st = conc;
    float g0 = za + (cross_(n + 1) ? 16.f : n == 59 ? 24.f : 0), g1 = zb - (cross_(n) ? 16.f : n == 33 ? 24.f : 0);
    m.bbox({EDR_X - .22f, 0, g0}, {EDR_X + .22f, .82f, g1}, 4);
    if (n >= 43 && n <= 47)
      council(n, fine);
    else if (n == 48 || n == 42 || n == 50 || n == 53) {
      lawn(xk + 4, xd - 1, a + 2, b - 2, CURB + .02f);
      for (int i = 0; i < 9; i++) grove(r.r(xk + 6, xd - 3), CURB, r.r(a + 4, b - 4), r.r(6, 10), fall(r), n * 10 + i, fine);
    } else {
      float x0 = xk + 4.6f, x1 = xd - 2, z0 = a + 1, z1 = b - 1, h = 26 + r.f() * r.f() * 90, sp = r.i(8);
      unsigned c = (const unsigned[]){0x8a5a48, 0xc8bca4, 0x9a8c7c, 0x7a4a3c, 0xb8b0a4}[r.i(5)];
      float mid = z0 + (z1 - z0) * r.r(.35f, .65f), h2 = r.r(18, 40);
      for (int k = 0; k < 2; k++) {
        float u = k ? mid + .3f : z0, v = k ? z1 : mid - .3f, H = k ? h2 : h;
        Finish f = S(k ? 0x94705c : c, M_FACADE, .9f, 0, (int)(sp + k * 3) % 8 / 8.f);
        vec3 cr[4] = {{x1, CURB, v}, {x1, CURB, u}, {x0, CURB, u}, {x0, CURB, v}};
        for (int s = 0; s < 4; s++) {
          vec3 p = cr[s], q = cr[(s + 1) % 4], d = norm(q - p);
          float w = len(q - p);
          MB g = facade(p, d, cross(d, vec3{0, 1, 0}));
          g.st = f;
          float U = (n * 4 + k * 2 + s) * 64.f;
          g.quadUV({0, 0, 0}, {w, 0, 0}, {w, H, 0}, {0, H, 0}, {U, 0, U + w, H});
        }
        m.st = S(0x5e5850, M_ROOF, .95f);
        m.quad({x0, CURB + H, v}, {x1, CURB + H, v}, {x1, CURB + H, u}, {x0, CURB + H, u});
        m.st = S(0xc8bfa8, M_STONE, .8f, 0, 1);
        m.bbox({x0 - .15f, CURB + H - .8f, u - .1f}, {x1 + .15f, CURB + H + .9f, v + .1f}, 12);
        m.bbox({x0 - .1f, CURB, u}, {x1 + .1f, CURB + 4.6f, v}, 12);
        if (fine) {
          solidBox({x0, 0, u}, {x1, CURB + H, v}, SF_BRICK);
          for (float z = u + 2; z < v - 3; z += 4.4f) {
            m.st = S(0x24343a, M_METAL, .12f, 0, .85f);
            m.bbox({x0 - .13f, CURB + .6f, z}, {x0 - .1f, CURB + 3.4f, z + 2.8f}, 60);
            m.bbox({x1 + .1f, CURB + .6f, z}, {x1 + .13f, CURB + 3.4f, z + 2.8f}, 60);
          }
          m.st = S(0x2a5a3a, M_CLOTH, .8f);
          m.box({x0 - 1.4f, CURB + 3.1f, (u + v) * .5f}, {1.3f, .1f, 1.5f});
        }
      }
    }
    if (!fine) return;
    solidBox({xk, -.5f, a}, {xd, CURB, b}, SF_CONCRETE);
    solidBox({xe, RIVERBED, za}, {SHORE_E, CURB, zb}, SF_CONCRETE);
    solidBox({EDR_X - .2f, 0, g0}, {EDR_X + .2f, .82f, g1}, SF_CONCRETE, true);
    rail({{EDR_X, .84f, g0}, {EDR_X, .84f, g1}}, SF_CONCRETE, "Drive Divider");
    for (float s : {-1.f, 1.f}) {
      line(EDR_X + s * .55f, g0, EDR_X + s * .55f, g1, .1f, 0xd8a81c);
      line(EDR_X + s * (EDR_HW - .4f), za, EDR_X + s * (EDR_HW - .4f), zb, .1f, 0xe8e4d8);
      for (float z = za + 3; z < zb - 3; z += 12) line(EDR_X + s * 3.7f, z, EDR_X + s * 3.7f, z + 3, .1f, 0xe8e4d8);
    }
    if (cross_(n)) {
      line(xk + 2, zb - .15f, xd - 5, zb - .15f, .1f, 0xd8a81c);
      for (float x = xk + 1.2f; x < xk + 1.3f; x += 1)
        for (float z = zb - 8; z < zb; z += 1.1f) line(x - 1, z, x + 1.4f, z, .5f, 0xe8e4d8);
      prop(PR_SIGNAL, {xd - .8f, 0, zb - stHW(n) - .8f}, PI / 2);
      prop(PR_SIGNAL, {xe + .6f, 0, zb + .1f - stHW(n)}, PI);
    }
    const float x = SHORE_E - .4f, ra = n == 41 ? za + 3.3f : za, rb = n == 42 ? zb - 3.3f : zb;
    {
      MB q = mb();  // the railing leaves a gap at the end of 42nd Street, where somebody built a ramp
      q.st = S(0x3c4a4a, M_METAL, .5f, 0, .3f);
      for (float y : {.4f, .72f, 1.03f}) strut(q, {x, CURB + y, ra}, {x, CURB + y, rb}, y > 1 ? .1f : .04f, .06f);
      for (float z = ra; z < rb; z += 2.53f) q.box({x, CURB + .5f, z}, {.04f, .5f, .04f}, 12);
    }
    solidBox({x - .05f, 0, ra}, {x + .05f, CURB + 1.06f, rb}, SF_METAL, true);
    rail({{x, CURB + 1.08f, ra}, {x, CURB + 1.08f, rb}}, SF_METAL, "East River Railing");
    ladder({SHORE_E, WATER_Y, za + 38}, 0, CURB - WATER_Y);
    for (float z = za + 8; z < zb - 4; z += 24) {
      prop(PR_LAMP, {xe + .7f, 0, z}, PI);
      prop(PR_BENCH, {SHORE_E - 1.6f, CURB, z + 9}, PI / 2);
      if (fabsf(z - a) > 6) prop(PR_LAMP, {xk + .6f, 0, z + 6}, PI);
      if (r.chance(.6f) && z + 15 > a + 1 && z + 15 < b - 1) prop(PR_TREE_A + r.i(3), {xk + 1.5f, CURB, z + 15});
    }
  }
  // The World Council: a marble-ended glass slab, a low hall with a saucer dome, a row of flags. Built tile by tile between 43rd and 48th Streets.
  void council(int n, bool fine) {
    MB m = mb();
    const float X0 = 1862, X1 = 1878;
    if (n == 46 || n == 45) {
      float z0 = n == 46 ? 18.f : 76, z1 = n == 46 ? 76.f : 112, H = 150;
      for (int s = 0; s < 2; s++) {
        MB q = facade({s ? X1 : X0, CURB, s ? z1 : z0}, {0, 0, s ? -1.f : 1.f}, {s ? 1.f : -1.f, 0, 0});
        float w = z1 - z0;
        q.st = S(0x6a9a94, M_CURTAIN, .15f, 0, 0);
        q.quadUV({0, 0, 0}, {w, 0, 0}, {w, H, 0}, {0, H, 0}, {z0 + 300, 0, z0 + 300 + w, H});
        q.st = S(0x8a928e, M_METAL, .5f);
        for (float y : {38.f, 78.f, 118.f}) q.bbox({0, y, 0}, {w, y + 3.4f, .12f}, 16);
      }
      m.st = S(0xe0dccf, M_STONE, .7f, 0, 1);
      if (n == 46)
        m.bbox({X0 - .3f, CURB, z0 - 1}, {X1 + .3f, H + 2, z0});
      else
        m.bbox({X0 - .3f, CURB, z1}, {X1 + .3f, H + 2, z1 + 1});
      m.bbox({X0 - .3f, H, z0}, {X1 + .3f, H + 2, z1});
      if (fine) solidBox({X0 - .3f, 0, z0 - (n == 46 ? 1 : 0)}, {X1 + .3f, H + 2, z1 + (n == 45 ? 1 : 0)}, SF_CONCRETE);
    }
    if (n == 47) {
      m.st = S(0xd8d4c6, M_STONE, .75f, 0, .4f);
      const int N = fine ? 20 : 8;
      patch(m, N, 1, [](float u, float v) {
        float z = lerp(-66, -4, u), h = 11 + 5 * powf(fabsf(u - .5f) * 2, 1.6f);
        return vec3{1885 - 0 * v, v * h, lerp(-4, -66, u) + 0 * z};
      });
      patch(m, N, 1, [](float u, float v) {
        float h = 11 + 5 * powf(fabsf(u - .5f) * 2, 1.6f);
        return vec3{1861.5f, v * h, lerp(-66, -4, u)};
      });
      patch(m, N, 1, [](float u, float v) {
        float h = 11 + 5 * powf(fabsf(u - .5f) * 2, 1.6f);
        return vec3{lerp(1885, 1861.5f, v), h, lerp(-4, -66, u)};
      });
      for (float z : {-66.f, -4.f}) m.quad({1861.5f, CURB, z}, {1885, CURB, z}, {1885, 16, z}, {1861.5f, 16, z});
      m.st = S(0x8fb0a0, M_METAL, .4f, 0, .5f);
      lathe(m, {1873, 11.0f, -38}, {0, 1, 0}, {{9, 0}, {9, 1.2f}, {8, 2.6f}, {5, 4.2f}, {.1f, 5}}, fine ? 28 : 12);
      m.st = S(0x24343a, M_METAL, .12f, 0, .85f);
      m.bbox({1861.4f, CURB + .3f, -58}, {1861.5f, 6, -12}, 60);
      if (fine) solidBox({1861.5f, 0, -66}, {1885, 11, -4}, SF_CONCRETE);
    }
    if (n == 44 || n == 43) lawn(1861, 1886, stZ(n + 1) + 6, stZ(n) - 6, CURB + .02f);
    static const unsigned fc[] = {0xb0202c, 0x1f4a8a, 0xf2c21a, 0x2a7a4a, 0xf0ece2, 0xe8641c, 0x141414, 0x5a9ad0};
    Rng r(n * 3);
    for (float z = stZ(n + 1) + 3; z < stZ(n); z += 5.2f) {
      vec3 p{1858.6f, CURB, z};
      m.st = S(0xd8d8d2, M_METAL, .4f);
      m.cyl(p, p + vec3{0, 9, 0}, .07f, .05f, fine ? 7 : 3, false);
      int a = r.i(8), b = r.i(8), k = r.i(3);
      for (int i = 0; i < 3; i++) {
        m.st = S(fc[i == 1 ? b : k ? a : r.i(8)], M_CLOTH, .8f);
        float u0 = i / 3.f, u1 = (i + 1) / 3.f;
        m.quad(p + vec3{-u0 * 1.9f, 7.6f - u0 * .5f, .12f * sinf(u0 * 6)}, p + vec3{-u1 * 1.9f, 7.6f - u1 * .5f, .12f * sinf(u1 * 6)},
               p + vec3{-u1 * 1.9f, 8.8f - u1 * .3f, .12f * sinf(u1 * 6)}, p + vec3{-u0 * 1.9f, 8.8f - u0 * .3f, .12f * sinf(u0 * 6)});
      }
    }
    if (n == 45 && fine) {
      fountainAt({1868, CURB, 132});
      say(22, {1859.4f, CURB + .5f, 124}, {0, 0, -9}, .8f);
      m.st = S(0xb8b0a0, M_STONE, .8f, 0, 1);
      m.bbox({1859.4f, CURB, 114.6f}, {1859.9f, CURB + 1.5f, 124.4f}, 4);
      solidBox({1859.4f, 0, 114.6f}, {1859.9f, CURB + 1.5f, 124.4f}, SF_CONCRETE, true);
    }
  }
  void fountainAt(vec3 c) {
    MB m = mb();
    m.st = S(0xb8b0a0, M_STONE, .8f, 0, 1);
    lathe(m, c, {0, 1, 0}, {{5, 0}, {5, .5f}, {5, .5f}, {4.6f, .5f}, {4.6f, .5f}, {4.6f, .1f}}, 32);
    m.st = S(0x3a7a8a, M_WATER, .06f);
    m.cyl(c, c + vec3{0, .34f, 0}, 4.6f, 4.6f, 32);
    m.st = S(0x5a7a6a, M_METAL, .4f, 0, .6f);
    lathe(m, c, {0, 1, 0}, {{.9f, .3f}, {.3f, 1.2f}, {1.4f, 2.2f}, {1.3f, 2.3f}, {.1f, 2.1f}}, 18);
    solid(SOL_CYL, c, {5, 0, 5}, 0, c.y - .2f, c.y + .5f, c.y + .5f, SF_CONCRETE);
    std::vector<vec3> p;
    for (int i = 0; i < 28; i++) {
      float a = TAU * i / 28;
      p.push_back({c.x + cosf(a) * 5, c.y + .52f, c.z + sinf(a) * 5});
    }
    rail(p, SF_CONCRETE, "Council Fountain", true);
  }
  void eastNear(int n) { east(n, true); }
  void eastFar(int n) { east(n, false); }
