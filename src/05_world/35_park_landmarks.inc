    // ---- the small landmarks ----
    void carousel() {
      const vec3 c{640, 3.5f, -1110};
      Finish br = S(0x9a4a34, M_BRICK, .9f), st = S(0xc8bca2, M_STONE, .8f, 0, 1);
      Poly o = ngon(c.x, c.z, 9.4f, 8, PI / 8);
      for (int i = 0; i < 8; i++) {
        vec2 a = o[i], b = o[(i + 1) & 7];
        m.st = st;
        m.quad({a.x, 1.5f, a.y}, {b.x, 1.5f, b.y}, {b.x, c.y, b.y}, {a.x, c.y, a.y});
        box({a.x - .55f, c.y, a.y - .55f}, {a.x + .55f, c.y + 4.6f, a.y + .55f}, br, SF_BRICK, false, 4);
        MB w = fr(a, b, c.y);
        float L = len(b - a);
        arched(w, 0, L, 3.4f, 4.6f, {L * .5f, L * .5f - .6f, 3.4f, 3.4f, 1}, .5f, br, st);
        w.st = S(i & 1 ? 0xf0e8d8 : 0xc8302a, M_CLOTH, .8f);
        w.quad({.5f, 4.05f, .3f}, {L - .5f, 4.05f, .3f}, {L - .5f, 4.5f, .3f}, {.5f, 4.5f, .3f});
      }
      lid(o, c.y, S(0xb8b0a0, M_STONE, .7f, 0, 1));
      solidP(o, 0, c.y);
      cornice(o, c.y + 4.4f, .5f, .4f, st, false);
      cone(ngon(c.x, c.z, 10, 8, PI / 8), c.y + 4.9f, c + vec3{0, 8.6f, 0}, S(0x5a6a60, M_ROOF));
      cyl(c + vec3{0, 8.4f, 0}, 1, .9f, .7f, 8, st);
      m.st = gold();
      m.ball(c + vec3{0, 9.9f, 0}, {.4f, .5f, .4f}, 8, 5);
      for (vec3 q : {vec3{0, 0, 9.2f}, vec3{0, 0, -9.2f}, vec3{-9.2f, 0, 0}, vec3{9.2f, 0, 0}}) {
        float yb = gy(c.x + q.x * 1.45f, c.z + q.z * 1.45f) - .02f;
        slope({c.x + q.x * 1.4f, yb, c.z + q.z * 1.4f}, atan2f(-q.z, -q.x), 4.6f, 3.4f, c.y - yb, st);
      }
      cyl(c, .22f, 6.6f, 6.6f, 32, S(0xa87a48, M_WOOD, .6f), SF_WOOD);
      cyl(c, 4.2f, 1.5f, 1.5f, 12, S(0xd8c890, M_PAINT, .4f), SF_WOOD);
      cyl(c + vec3{0, 3.7f, 0}, .5f, 6.4f, 6.6f, 24, S(0xc8302a, M_CARPAINT, .4f));
      if (!nr) return;
      static const unsigned hc[] = {0xf0ece0, 0x3a2418, 0x8a4a24, 0xd8d0c0, 0x24201c};
      for (int r2 = 0; r2 < 2; r2++)
        for (int i = 0; i < 9; i++) {
          float a = TAU * i / 9 + r2 * .35f, R = 3.4f + r2 * 2.1f;
          vec3 p = c + vec3{cosf(a) * R, .45f + .18f * sinf(i * 2.4f), sinf(a) * R};
          horse(p, a + PI / 2, .72f, S(hc[(i + r2 * 2) % 5], M_CARPAINT, .4f));
          MB w = k.mb();
          w.X = mAt(p, a + PI / 2);
          w.st = S(i & 1 ? 0xb8242a : 0x2a4aa8, M_CLOTH, .7f);
          w.box({-.05f, 1.17f, 0}, {.22f, .05f, .23f});
          m.st = gold();
          m.cyl(p + vec3{0, .3f, 0}, {p.x, c.y + 3.8f, p.z}, .03f, .03f, 6, false);
          k.solid(SOL_CYL, p, {.3f, 0, .3f}, 0, c.y, c.y + 1.5f, c.y + 1.5f, SF_WOOD, true);
        }
      for (int i = 0; i < 16; i++) {
        float a = TAU * i / 16;
        m.st = lit(i & 1 ? 0xffe2a0 : 0xff9a5a, .35f);
        m.ball(c + vec3{cosf(a) * 6.62f, 3.95f, sinf(a) * 6.62f}, {.09f, .09f, .09f}, 6, 4);
      }
    }
    void bandshell() {
      const vec3 c{510, 4.25f, -1082};
      Finish st = S(0xc4bca8, M_STONE, .75f, 0, 1);
      box({c.x - 9, 2, c.z - 6}, {c.x + 8, c.y + .9f, c.z + 6}, st, SF_CONCRETE);
      stairs({c.x + 11.8f, c.y - .70f, c.z}, PI, 9, 9, .178f, .42f, st, 0, 0);
      {
        MB w = k.mb();
        w.X = mAt({c.x + 4, c.y + .9f, c.z}, PI);
        w.st = S(0xd0c8b2, M_STONE, .8f, 0, 1);
        auto shell = [](float u, float v) {
          float a = PI * u, b = v * PI * .5f;
          return vec3{sinf(b) * 7, sinf(a) * cosf(b) * 7.2f, -cosf(a) * cosf(b) * 6};
        };
        patch(w, nr ? 24 : 8, nr ? 10 : 4, shell);
        if (nr)
          for (int j = 0; j < 24; j++) {
            vec3 a = shell(j / 24.f, 0), b = shell((j + 1) / 24.f, 0);
            w.st = st;
            w.quad(a + vec3{-.3f, 0, 0}, b + vec3{-.3f, 0, 0}, b * 1.09f + vec3{-.3f, 0, 0}, a * 1.09f + vec3{-.3f, 0, 0});
            w.quad(a + vec3{-.3f, 0, 0}, b + vec3{-.3f, 0, 0}, b + vec3{.3f, 0, 0}, a + vec3{.3f, 0, 0});
          }
      }
      if (nr) {
        k.solidBox({c.x - 4, c.y, c.z - 6.2f}, {c.x - 2.6f, c.y + 6, c.z + 6.2f}, SF_CONCRETE);
        k.rail({{c.x + 8, c.y + .9f, c.z - 6}, {c.x + 8, c.y + .9f, c.z + 6}}, SF_CONCRETE, "Bandshell Stage");
        for (int i = 0; i < 3; i++)
          for (float e : {-1.f, 1.f}) {
            vec2 q{c.x + 15 + i * 2.6f, c.z + e * 3.4f};
            k.prop(PR_BENCH, on(q.x, q.y), -PI / 2);
          }
      }
    }
    void obelisk() {
      const vec3 c{650, 3.5f, -1302};
      Finish st = S(0xb09a84, M_STONE, .7f, 0, .7f);
      for (int i = -1; i < 3; i++)
        box({c.x - 5.5f + i * 1.0f, 1.5f, c.z - 5.5f + i * 1.0f}, {c.x + 5.5f - i * 1.0f, c.y + i * .3f, c.z + 5.5f - i * 1.0f}, st, SF_CONCRETE);
      box({c.x - 1.6f, c.y + .6f, c.z - 1.6f}, {c.x + 1.6f, c.y + 2.6f, c.z + 1.6f}, st, SF_CONCRETE);
      m.st = st;
      auto fr4 = [&](float y0, float r0, float y1, float r1) {
        for (int i = 0; i < 4; i++) {
          float s[4][2] = {{-1, 1}, {1, 1}, {1, -1}, {-1, -1}};
          int j = (i + 1) & 3;
          m.quad({c.x + s[i][0] * r0, y0, c.z + s[i][1] * r0}, {c.x + s[j][0] * r0, y0, c.z + s[j][1] * r0}, {c.x + s[j][0] * r1, y1, c.z + s[j][1] * r1},
                 {c.x + s[i][0] * r1, y1, c.z + s[i][1] * r1});
        }
      };
      fr4(c.y + 2.9f, 1.15f, c.y + 21.5f, .78f);
      fr4(c.y + 21.5f, .78f, c.y + 23.4f, .02f);
      for (float x : {-.95f, .95f})
        for (float z : {-.95f, .95f}) {
          m.st = bronze();
          m.ball(c + vec3{x, 2.75f, z}, {.25f, .18f, .25f}, 8, 5);
        }
      if (nr) {
        k.solidBox({c.x - 1.1f, c.y, c.z - 1.1f}, {c.x + 1.1f, c.y + 22, c.z + 1.1f}, SF_CONCRETE);
        for (int e : {-1, 1}) k.rail({{c.x - 3.5f, c.y + .6f, c.z + e * 3.5f}, {c.x + 3.5f, c.y + .6f, c.z + e * 3.5f}}, SF_CONCRETE, "Obelisk Step");
      }
    }
    void folly() {  // a toy castle on the park's highest rock
      const float X = 458, Z = -1213, T = 5.75f;
      Finish st = S(0x8f8a7e, M_ROCK, .9f), s2 = S(0x9a9488, M_STONE, .85f, 0, .4f), pv = S(0x8a857a, M_PAVER, .8f);
      Poly b = {{X - 10, Z + 7}, {X + 10, Z + 7}, {X + 11, Z - 6}, {X + 3, Z - 10}, {X - 9, Z - 8}};
      walls(b, 2.4f, T, st);
      lid(b, T, pv);
      solidP(b, 0, T);
      stairs({X, 4.95f, Z + 8.4f}, -PI / 2, 5, 5, .16f, .3f, s2, 1, 0);
      auto cren = [&](const Poly &p, float y) {
        for (size_t i = 0; i < p.size(); i++) {
          vec2 a = p[i], e = p[(i + 1) % p.size()];
          float L = len(e - a);
          MB w = fr(a, e, y);
          w.st = s2;
          w.bbox({0, 0, -.35f}, {L, .55f, .1f}, 4);
          int n = std::max(2, (int)(L / 1.1f));
          if (nr)
            for (int j = 0; j < n; j++) w.bbox({(j + .2f) * L / n, .55f, -.35f}, {(j + .75f) * L / n, 1.05f, .1f}, 4);
        }
      };
      Poly h = rc(X - 8, X - 1, Z - 6, Z + 1);
      walls(h, T, T + 6.5f, s2);
      lid(h, T + 6.5f, roofing());
      solidP(h, T, T + 6.5f);
      cren(h, T + 6.5f);
      Poly t = ngon(X + 2.4f, Z - 3.4f, 2.9f, nr ? 14 : 7);
      walls(t, T, T + 14, s2);
      solidP(ngon(X + 2.4f, Z - 3.4f, 2.9f, 6), T, T + 14);
      cornice(t, T + 11.4f, .5f, .3f, s2, false);
      cren(t, T + 14);
      cone(ngon(X + 2.4f, Z - 3.4f, 2.0f, nr ? 12 : 6), T + 14, {X + 2.4f, T + 18.5f, Z - 3.4f}, S(0x5a6a60, M_ROOF));
      flag({X + 2.4f, T + 18, Z - 3.4f}, 3, tFlags[5], .4f, 1.6f);
      for (int i : {0, 1, 3}) {
        MB w = fr(h[i], h[(i + 1) & 3], T);
        for (float x : {1.8f, 5.2f}) {
          Arch a{x, .55f, i ? 1.2f : (x < 3 ? 0 : 1.2f), 2.2f, .9f, true};
          pane(w, a, .05f, dark());
          archTrim(w, a, .2f, .15f, s2);
          Arch a2{x, .5f, 4, 5, .7f, true};
          pane(w, a2, .05f, dark());
          archTrim(w, a2, .18f, .15f, s2);
        }
      }
      if (nr) {
        for (int i = 0; i < 5; i++) {
          vec2 a = b[i], e = b[(i + 1) % 5];
          if (!i) {
            for (float s : {-1.f, 1.f}) box({X + s * 6.5f - 3.4f, T, Z + 6.6f}, {X + s * 6.5f + 3.4f, T + .9f, Z + 7}, s2, SF_CONCRETE, true);
            continue;
          }
          vec2 d = norm(e - a);
          float L = len(e - a);
          MB w = fr(a, e, T);
          w.st = s2;
          w.bbox({0, 0, -.4f}, {L, .9f, 0}, 4);
          vec2 c = (a + e) * .5f;
          k.solid(SOL_BOX, {c.x + d.y * .2f, 0, c.y - d.x * .2f}, {L * .5f, 0, .2f}, atan2f(d.y, d.x), T, T + .9f, T + .9f, SF_CONCRETE, true);
        }
        bed({X + 6, T, Z - 2}, {X + 8.6f, T + .45f, Z + 3}, "Castle Planter", 5);
      }
    }
    void zoo() {  // brick quadrangle by the avenue: gate, clock tower, pool with sea lions
      const float x0 = 742, x1 = 777, z0 = -1139, z1 = -1091, T = 1.5f;
      Finish br = S(0x8f4a34, M_BRICK, .9f), st = S(0xc4b89e, M_STONE, .8f, 0, 1), rf = S(0x4a5a58, M_ROOF);
      Poly p = rc(x0, x1, z0, z1);
      walls(p, -1, T, st);
      lid(p, T, S(0x9a6a54, M_PAVER, .8f));
      solidP(p, -1, T);
      auto shed = [&](float a, float b, float c, float d, float h) {
        Poly q = rc(a, b, c, d);
        walls(q, T, T + h, br);
        solidP(q, 0, T + h);
        hip(a - .4f, b + .4f, c - .4f, d + .4f, T + h, T + h + 2.6f, std::min(b - a, d - c) * .5f, rf);
        if (nr) course(q, T + h - .5f, .5f, .2f, st);
        for (int i = 0; i < 4; i++) {
          MB w = fr(q[i], q[(i + 1) & 3], T);
          float L = len(q[(i + 1) & 3] - q[i]);
          int n = std::max(1, (int)(L / 4));
          for (int j = 0; j < n; j++) {
            Arch g{L * (j + .5f) / n, .9f, .9f, 2.3f, .9f};
            pane(w, g, .05f, curtain(0x4a3a28, 1), nullptr, j * 9.f);
            if (nr) archTrim(w, g, .22f, .12f, st);
          }
        }
      };
      shed(745, 774, -1138, -1130, 4.2f);
      shed(745, 757, -1100, -1092, 4.2f);
      shed(761, 774, -1100, -1092, 4.2f);
      stairs({781.6f - 1.2f, C, -1115}, PI, 9, 8, .17f, .42f, st, 1, 1);
      {
        float yb = gy(733, -1115) - .02f;
        slope({733, yb, -1115}, 0, 9, 4.6f, T - yb, S(0x8a857c, M_STONE, .8f, 0, 1));
      }
      for (float x : {742.4f, 776.6f}) {
        for (float z : {-1119.6f, -1110.4f}) {
          box({x - .7f, T, z - .7f}, {x + .7f, T + 4.4f, z + .7f}, br, SF_BRICK);
          box({x - .9f, T + 4.4f, z - .9f}, {x + .9f, T + 4.8f, z + .9f}, st);
          if (nr) bird({x, T + 4.8f, z}, x > 760 ? 0 : PI, true, 0x4a5a4c);
        }
        box({x - .25f, T + 3.4f, -1119}, {x + .25f, T + 4.5f, -1111}, iron());
        for (float e : {-.3f, .3f}) {
          MB w = e > 0 ? fr({x + e, -1111.5f}, {x + e, -1118.5f}, T + 3.25f) : fr({x + e, -1118.5f}, {x + e, -1111.5f}, T + 3.25f);
          decal(w, {0, 0, 0}, {7, 0, 0}, {0, 1.45f, 0}, tZoo, .05f);
        }
        for (auto z : {vec2{-1130, -1120.3f}, vec2{-1109.7f, -1100}}) railings({x, T, z.x}, {x, T, z.y}, 2.2f, iron());
      }
      box({757.5f, T, -1099}, {760.7f, T + 8, -1095.6f}, br, SF_BRICK);
      cone(rc(757.1f, 761.1f, -1099.4f, -1095.2f), T + 8, {759.1f, T + 11, -1097.3f}, rf);
      {
        MB w = fr({760.7f, -1099}, {757.5f, -1099}, T);
        decal(w, {.4f, 5.2f, .05f}, {2.4f, 0, 0}, {0, 2.4f, 0}, tClock, .05f);
        w.st = bronze();
        if (nr)
          for (int i = 0; i < 5; i++) w.cyl({.6f + i * .5f, 4.0f, .3f}, {.6f + i * .5f, 4.4f, .3f}, .2f, .08f, 8);
      }
      const vec3 c{759, T, -1115};
      cyl(c, .5f, 6, 6, 32, granite(0x8a857c), SF_CONCRETE);
      m.st = S(0x2a6a70, M_WATER, .05f, 0, .3f);
      m.cyl(c + vec3{0, .5f, 0}, c + vec3{0, .52f, 0}, 5.5f, 5.5f, nr ? 32 : 10);
      m.st = S(0x7a766e, M_ROCK, .9f);
      m.roundBox(c + vec3{0, .5f, 0}, {1.6f, .6f, 1.2f}, .4f);
      m.roundBox(c + vec3{.4f, 1.2f, .1f}, {.9f, .5f, .8f}, .3f);
      if (!nr) return;
      for (int i = 0; i < 4; i++) {
        static const vec3 q[] = {{.4f, 1.68f, 0}, {-1.1f, 1.1f, .3f}, {3, .48f, 1.6f}, {-2.6f, .48f, -2.4f}};
        MB w = k.mb();
        w.X = mAt(c + q[i], i * 1.7f);
        w.st = S(0x2f2622, M_CARPAINT, .25f);
        w.ball({-.35f, .16f, 0}, {.62f, .19f, .22f}, 10, 6);
        w.cyl({.05f, .18f, 0}, {.32f, .62f, 0}, .19f, .12f, 8, false);
        w.ball({.38f, .70f, 0}, {.17f, .11f, .11f}, 8, 5);
        for (float e : {-1.f, 1.f}) w.quad({.05f, .06f, e * .15f}, {.3f, .02f, e * .2f}, {.2f, .02f, e * .55f}, {-.05f, .03f, e * .5f});
      }
      std::vector<vec3> r;
      for (int i = 0; i <= 24; i++) {
        float a = TAU * i / 24;
        r.push_back(c + vec3{cosf(a) * 5.95f, .51f, sinf(a) * 5.95f});
      }
      k.rail(r, SF_CONCRETE, "Sea Lion Pool");
      for (float x : {749.f, 769.f})
        for (float z : {-1127.f, -1103.5f}) bed({x - 2, T, z - .9f}, {x + 2, T + .45f, z + .9f}, "Zoo Planter", (int)(x + z), .4f);
      for (float x : {747.f, 771.f}) lantern({x, T, -1115 + (x < 760 ? 5.5f : -5.5f)});
    }
    void plaza(vec3 c, float R, vec3 foot, float yaw) {
      Finish f = S(0xa8a094, M_STONE, .7f, 0, 1);
      cyl({c.x, -.6f, c.z}, .6f + c.y, R, R, 40, f, SF_CONCRETE);
      cyl({c.x, -.6f, c.z}, .6f + (c.y + C) * .5f, R + 1.6f, R + 1.6f, 40, f, SF_CONCRETE);
      slope(foot, yaw, len(vec2{c.x - foot.x, c.z - foot.z}) - R + .1f, 5, c.y - foot.y, f);
    }                 // a round stone platform with one step and a ramp from the corner
    void corners() {  // what stands at the park's two southern corners
      if (in(287, -936)) {
        const float y = .92f;
        vec3 c{287, y, -936};
        plaza(c, 8.5f, {278.5f, C, -927.5f}, -PI / 4);
        box(c + vec3{-3, 0, -2}, c + vec3{3, 1.2f, 2}, granite(0xb0a898), SF_CONCRETE);
        box(c + vec3{-1.7f, 1.2f, -1.4f}, c + vec3{1.7f, 12.5f, 1.4f}, S(0xc0b8a4, M_STONE, .7f, 0, .7f), SF_CONCRETE);
        box(c + vec3{-2.1f, 12.5f, -1.8f}, c + vec3{2.1f, 13.3f, 1.8f}, S(0xc8c0ac, M_STONE, .7f, 0, 1));
        for (float e : {-1.f, 1.f}) {
          horse(c + vec3{e * .9f, 13.3f, 0}, 2.3f, 1.05f, gold());
          figure(c + vec3{e * 2.3f, 1.2f, 1.2f}, 2.2f, 1.25f, S(0xb8b0a0, M_STONE, .8f), seated(), true);
        }
        figure(c + vec3{0, 13.3f, .5f}, 2.3f, 1.7f, gold(),
               {{0, .95f, 0},
                {.04f, 1.36f, 0},
                {.08f, 1.70f, 0},
                {.30f, 1.05f, -.40f},
                {.05f, 1.15f, -.36f},
                {.30f, 1.95f, .34f},
                {.10f, 1.60f, .42f},
                {.06f, .5f, -.1f},
                {0, .05f, -.12f},
                {.1f, .5f, .13f},
                {.02f, .05f, .16f}},
               true);
        if (nr) {
          for (float e : {-1.f, 1.f}) k.rail({c + vec3{-3, 1.21f, e * 2}, c + vec3{3, 1.21f, e * 2}}, SF_CONCRETE, "Merchants Ledge");
        }
      }
      if (in(768, -937)) {
        const float y = .80f;
        vec3 c{768, y, -937};
        plaza(c, 10, {777.6f, C, -927.4f}, -PI * .75f);
        {
          float yb = gy(750.4f, -938.6f) - .02f;
          slope({750.4f, yb, -938.6f}, 0, 7.9f, 3.4f, y - yb, S(0xa8a094, M_STONE, .7f, 0, 1));
        }
        box(c + vec3{-1.5f, 0, -3}, c + vec3{1.5f, .6f, 3}, granite(0x8a5a4a), SF_CONCRETE);
        box(c + vec3{-1.1f, .6f, -2.5f}, c + vec3{1.1f, 3.4f, 2.5f}, granite(0x8a5a4a), SF_CONCRETE);
        horse(c + vec3{0, 3.4f, -.3f}, PI / 2, 1.55f, gold());
        figure(c + vec3{0, 3.4f + 1.62f * 1.55f - .7f, -.3f}, PI / 2, 1.5f, gold(),
               {{0, .50f, 0},
                {.02f, .95f, 0},
                {.06f, 1.28f, 0},
                {.36f, .72f, -.16f},
                {.08f, .75f, -.32f},
                {.28f, .70f, .22f},
                {.05f, .75f, .34f},
                {.24f, .36f, -.28f},
                {.12f, -.05f, -.30f},
                {.24f, .36f, .28f},
                {.12f, -.05f, .30f}});
        figure(c + vec3{.3f, 3.4f, 2}, PI / 2, 1.4f, gold(),
               {{0, .95f, 0},
                {.06f, 1.36f, 0},
                {.12f, 1.70f, 0},
                {.50f, 1.75f, .30f},
                {.24f, 1.45f, .30f},
                {.30f, 1.0f, -.4f},
                {.04f, 1.1f, -.36f},
                {.24f, .55f, -.1f},
                {.30f, .05f, -.12f},
                {-.02f, .5f, .13f},
                {-.3f, .1f, .16f}},
               true);
        if (nr) {
          for (float e : {-1.5f, 1.5f}) k.rail({c + vec3{e, .61f, -3}, c + vec3{e, .61f, 3}}, SF_CONCRETE, "General's Ledge");
          for (int i = 0; i < 6; i++) {
            float a = TAU * i / 6 + .5f;
            vec3 q = c + vec3{cosf(a) * 9, 0, sinf(a) * 9};
            lantern(q);
            if (i && i != 2) k.prop(PR_BENCH, c + vec3{cosf(a + .5f) * 9, 0, sinf(a + .5f) * 9}, a + .5f + PI / 2);
          }
        }
      }
    }
    void ballfield() {  // dirt diamond with chalk lines and a wire backstop
      const vec2 h{430, -1272};
      auto P = [&](float a, float r) {
        vec2 q = h + vec2{cosf(a), sinf(a)} * r;
        return on(q.x, q.y, .03f);
      };
      m.st = S(0xa0784e, M_ROOF, .95f);
      const float a0 = -PI * .75f, a1 = -PI * .25f;
      const int n = nr ? 16 : 6, rr = nr ? 8 : 2;
      for (int i = 0; i < n; i++)
        for (int j = 0; j < rr; j++) {
          float a = lerp(a0, a1, (float)i / n), b = lerp(a0, a1, (i + 1.f) / n), r0 = 24.f * j / rr, r1 = 24.f * (j + 1) / rr;
          m.quad(P(a, r0), P(b, r0), P(b, r1), P(a, r1));
        }
      if (!nr) return;
      m.st = S(0xe8e4d8, M_PAINT, .9f);
      for (float a : {a0, a1})
        for (int j = 0; j < 14; j++) {
          vec3 p = P(a, j * 2.f), q = P(a, j * 2 + 2.f), s = norm(cross(q - p, vec3{0, 1, 0})) * .06f, u{0, .012f, 0};
          m.quad(p - s + u, q - s + u, q + s + u, p + s + u);
        }
      m.st = S(0xf4f2ea, M_PLAIN, .7f);
      for (vec2 q : {vec2{0, 0}, vec2{a0, 18}, vec2{a1, 18}, vec2{-PI / 2, 25.4f}}) m.box(P(q.x, q.y) + vec3{0, .03f, 0}, {.22f, .04f, .22f});
      for (int i = 0; i < 5; i++) {
        float a = PI / 2 + (i - 2.5f) * .42f, b = a + .42f;
        vec3 p = P(a, 7), q = P(b, 7), u{0, 4.6f, 0};
        m.st = iron();
        m.cyl(p, p + u, .05f, .05f, 6);
        m.st = S(0x9aa0a0, M_FENCE);
        m.quadUV(p, q, q + u, p + u, {0, 0, len(q - p), 4.6f});
        k.solid(SOL_BOX, (p + q) * .5f, {len(q - p) * .5f, 0, .05f}, atan2f(q.z - p.z, q.x - p.x), p.y - .4f, p.y + 4.6f, p.y + 4.6f, SF_METAL, true);
      }
      for (float e : {-1.f, 1.f})
        for (int i = 0; i < 3; i++) {
          vec3 c = on(h.x + e * 13, h.y + 7);
          box({c.x - 4, c.y + i * .42f, c.z + i * .7f}, {c.x + 4, c.y + .42f + i * .42f, c.z + .55f + i * .7f}, S(0x9aa4a8, M_METAL, .5f, 0, .4f), SF_METAL,
              true);
          k.rail({{c.x - 4, c.y + .42f + i * .42f, c.z + i * .7f}, {c.x + 4, c.y + .42f + i * .42f, c.z + i * .7f}}, SF_METAL, "Bleachers");
        }
    }

