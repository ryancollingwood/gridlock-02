    // ---- the chateau hotel on its fountain square ----
    void hotel(const Block &b) {
      street(b);
      const float x0 = 690, x1 = 738, z0 = -897.5f, z1 = -847.5f, H = 61.2f;
      Finish wh = face(0xd2cab6, 1), st = S(0xc8c0aa, M_STONE, .75f, 0, .8f), gr = verdigris(.95f);
      Poly p = rc(x0, x1, z0, z1);
      solidP(p, 0, H);
      walls(p, 11.9f, H, wh, 3, 10.2f);
      for (int i = 0; i < 4; i++) {
        MB w = fr(p[i], p[(i + 1) & 3], C);
        float L = len(p[(i + 1) & 3] - p[i]);
        int n = 8;
        for (int j = 0; j < n; j++) {
          float a = L * j / n, c = L * (j + 1) / n, mid = (a + c) * .5f;
          bool door = (i == 1 && (j == 3 || j == 4));
          if (!nr) {
            w.st = st;
            if (!j) w.quad({0, 0, 0}, {L, 0, 0}, {L, 11.8f, 0}, {0, 11.8f, 0});
            w.st = curtain(0x4a4030, 1);
            w.quad({mid - 1.7f, door ? 0 : 1.1f, .04f}, {mid + 1.7f, door ? 0 : 1.1f, .04f}, {mid + 1.7f, 5.8f, .04f}, {mid - 1.7f, 5.8f, .04f});
            continue;
          }
          Arch g{mid, 1.8f, door ? 0 : 1.1f, 4.4f, 1.8f};
          arched(w, a, c, 0, 7.4f, g, .7f, st, st);
          if (door)
            pane(w, g, -.7f, S({1, 1, 1}, M_SIGN, .5f, .02f), &tEntry);
          else
            pane(w, g, -.7f, curtain(0x4a4030, 1), nullptr, j * 20.f);
          archTrim(w, g, .35f, .2f, st);
          if (nr) {
            w.st = st;
            for (int q = 0; q < 5; q++) w.bbox({a, .9f + q * 1.3f, 0}, {a + 1.0f, 1.9f + q * 1.3f, .12f}, 16);
          }
          w.st = st;
          w.quad({a, 7.4f, 0}, {c, 7.4f, 0}, {c, 11.8f, 0}, {a, 11.8f, 0});
          w.st = curtain(0x4a4030, 1);
          w.quadUV({mid - 1.3f, 8.1f, .05f}, {mid + 1.3f, 8.1f, .05f}, {mid + 1.3f, 10.9f, .05f}, {mid - 1.3f, 10.9f, .05f},
                   {j * 9.f, 0, j * 9.f + 3.2f, 3.9f});
          if (nr) {
            w.st = st;
            w.bbox({mid - 1.7f, 7.5f, 0}, {mid + 1.7f, 7.8f, .7f}, 16);
            w.st = iron();
            for (int q = 0; q < 9; q++) w.box({mid - 1.6f + q * .4f, 8.2f, .62f}, {.02f, .4f, .02f});
            w.bbox({mid - 1.7f, 8.56f, .58f}, {mid + 1.7f, 8.62f, .66f});
          }
        }
      }
      cornice(p, 7.4f, .7f, .5f, st, false);
      cornice(p, 11.2f, 1.1f, .8f, st);
      course(p, 46, .7f, .4f, st);
      cornice(p, H - 2, 2.2f, 1.5f, st);
      // chateau roof: steep copper slopes, gables, dormers in two rows, chimneys, corner turrets under pointed caps
      hip(x0 + .5f, x1 - .5f, z0 + .5f, z1 - .5f, H, H + 15, 7, gr);
      if (nr) {
        m.st = S(0x5a8a78, M_METAL, .6f, 0, .2f);
        for (float x = x0 + 8; x < x1 - 7.5f; x += 1.1f)
          for (float z : {z0 + 7.5f, z1 - 7.5f}) m.box({x, H + 15.4f, z}, {.05f, .45f, .05f});
      }
      for (int i = 0; i < 4; i++) {
        MB w = fr(p[i], p[(i + 1) & 3], H);
        float L = len(p[(i + 1) & 3] - p[i]);
        gable(w, L * .5f - 8, L * .5f + 8, 0, 14, -.2f, st);
        w.st = curtain(0x4a4030, 1);
        w.quadUV({L * .5f - 3, 1, -.1f}, {L * .5f + 3, 1, -.1f}, {L * .5f + 3, 5.6f, -.1f}, {L * .5f - 3, 5.6f, -.1f}, {0, 0, 6.4f, 7.8f});
        w.st = gr;
        w.quad({L * .5f - 8, 0, -.2f}, {L * .5f, 14, -.2f}, {L * .5f, 14, -7}, {L * .5f - 8, 0, -7});
        w.quad({L * .5f, 14, -.2f}, {L * .5f + 8, 0, -.2f}, {L * .5f + 8, 0, -7}, {L * .5f, 14, -7});
        if (nr)
          for (int r2 = 0; r2 < 2; r2++)
            for (int j = 0; j < 8; j++) {
              float x = lerp(6.f, L - 6, j / 7.f);
              if (fabsf(x - L * .5f) < 9.2f - r2 * 3) continue;
              float y = 1.2f + r2 * 6, zz = -.5f - y * .467f;
              w.st = st;
              w.bbox({x - .9f, y, zz - 1.4f}, {x + .9f, y + 2.6f, zz + .5f}, 16);
              w.st = dark();
              w.quad({x - .55f, y + .4f, zz + .53f}, {x + .55f, y + .4f, zz + .53f}, {x + .55f, y + 2.2f, zz + .53f}, {x - .55f, y + 2.2f, zz + .53f});
              gable(w, x - 1.1f, x + 1.1f, y + 2.6f, 1.3f, zz + .55f, gr, false);
              w.st = gr;
              w.quad({x - 1.1f, y + 2.6f, zz + .55f}, {x, y + 3.9f, zz + .55f}, {x, y + 3.9f, zz - 2}, {x - 1.1f, y + 2.6f, zz - 2});
              w.quad({x, y + 3.9f, zz + .55f}, {x + 1.1f, y + 2.6f, zz + .55f}, {x + 1.1f, y + 2.6f, zz - 2}, {x, y + 3.9f, zz - 2});
            }
      }
      for (vec2 q : {vec2{x1 - 1.5f, z0 + 1.5f}, vec2{x1 - 1.5f, z1 - 1.5f}, vec2{x0 + 1.5f, z0 + 1.5f}, vec2{x0 + 1.5f, z1 - 1.5f}}) {
        Poly t = ngon(q.x, q.y, 4.6f, nr ? 14 : 8);
        walls(t, 11.9f, H + 5, wh, 3, 10.2f);
        m.st = st;
        m.cyl({q.x, 8, q.y}, {q.x, 11.9f, q.y}, 1.6f, 4.6f, nr ? 14 : 8);
        cornice(t, H + 3.6f, 1.6f, .7f, st, false);
        cone(ngon(q.x, q.y, 5.1f, nr ? 14 : 8), H + 5, {q.x, H + 19, q.y}, gr);
        m.st = gold();
        m.box({q.x, H + 19.8f, q.y}, {.1f, 1, .1f});
      }
      for (vec2 q : {vec2{702, -886}, vec2{726, -886}, vec2{702, -859}, vec2{726, -859}})
        box({q.x - 1, H + 8, q.y - 1.8f}, {q.x + 1, H + 19, q.y + 1.8f}, S(0xa87a5a, M_BRICK, .9f));
      {
        MB w = fr(p[1], p[2], C);
        w.st = S(0x7a1420, M_CLOTH, .85f);
        w.quad({19, 5.2f, 0}, {31, 5.2f, 0}, {31, 4.2f, 4.2f}, {19, 4.2f, 4.2f});
        decal(w, {19, 3.2f, 4.22f}, {12, 0, 0}, {0, 1.0f, 0}, tAwn, .05f);
        if (nr) {
          w.st = gold();
          for (float x : {19.2f, 25.f, 30.8f}) w.cyl({x, 0, 4.1f}, {x, 3.3f, 4.1f}, .06f, .06f, 8, false);
          w.st = S(0x8a1420, M_CLOTH, .9f);
          w.quad({22.6f, .02f, .1f}, {22.6f, .02f, 4.4f}, {27.4f, .02f, 4.4f}, {27.4f, .02f, .1f});
        }
        decal(w, {16, 12.6f, .3f}, {18, 0, 0}, {0, 2.5f, 0}, tHotel, .08f);
        if (nr)
          for (int i = 0; i < 4; i++) {
            vec3 q = xform(w.X, {13 + i * 8.f, 12.4f, .4f});
            flag(q, 5, tFlags[i * 3], .15f, 2.4f);
          }
      }
      // fountain square: five bowls stepping down from a bronze girl with a basket
      const vec3 f{760.5f, C, -872};
      Finish pv = S(0xb0a89c, M_STONE, .6f, 0, 1);
      paving(743, 779, z0, z1, C + .012f, pv);
      m.st = pv;
      auto bowl = [&](float y, float r, float h, float foot) {
        m.st = S(0xb8ae98, M_STONE, .7f, 0, .7f);
        lathe(m, f, {0, 1, 0},
              {{foot, y},
               {foot * 1.05f, y + h * .4f},
               {r * .7f, y + h * .75f},
               {r, y + h * .9f},
               {r, y + h * .9f},
               {r, y + h},
               {r, y + h},
               {r - .28f, y + h},
               {r - .28f, y + h},
               {r - .3f, y + h - .16f}},
              nr ? 40 : 14);
        m.st = S(0x2a6a70, M_WATER, .05f, 0, .3f);
        m.cyl(f + vec3{0, y + h - .14f, 0}, f + vec3{0, y + h - .12f, 0}, r - .29f, r - .29f, nr ? 40 : 14);
        if (nr) {
          m.st = S(0xbfd8e0, M_WATER, .05f, .02f, .2f);
          for (int i = 0; i < 26; i++) {
            float a = TAU * i / 26;
            vec3 q = f + vec3{cosf(a) * (r - .02f), y + h - .04f, sinf(a) * (r - .02f)}, o{cosf(a) * .12f, 0, sinf(a) * .12f};
            m.cyl(q, q + o * 1.6f + vec3{0, -h - .25f, 0}, .012f, .025f, 4, false);
          }
        }
      };
      bowl(0, 8.2f, .55f, 7.9f);
      bowl(.5f, 5.6f, .8f, 3.6f);
      bowl(1.3f, 3.9f, .9f, 2.0f);
      bowl(2.2f, 2.6f, .9f, 1.2f);
      bowl(3.1f, 1.6f, .8f, .7f);
      if (nr) {
        k.solid(SOL_CYL, f, {8.2f, 0, 8.2f}, 0, 0, C + .55f, C + .55f, SF_CONCRETE, true);
        k.solid(SOL_CYL, f, {5.6f, 0, 5.6f}, 0, 0, C + 1.3f, C + 1.3f, SF_CONCRETE);
        k.solid(SOL_CYL, f, {2.6f, 0, 2.6f}, 0, 0, C + 4, C + 4, SF_CONCRETE);
        std::vector<vec3> r;
        for (int i = 0; i <= 28; i++) {
          float a = TAU * i / 28;
          r.push_back(f + vec3{cosf(a) * 8.15f, .56f, sinf(a) * 8.15f});
        }
        k.rail(r, SF_CONCRETE, "Fountain Rim");
        for (int i = 0; i < 4; i++) {
          float a = TAU * i / 4 + .7f;
          jet(f + vec3{cosf(a) * 4.6f, 1.2f, sinf(a) * 4.6f});
        }
        jet(f + vec3{0, 3.9f, 0});
      }
      cyl(f + vec3{0, 3.8f, 0}, .5f, .6f, .5f, 12, bronze());
      figure(f + vec3{0, 4.3f, 0}, 0, 1.25f, bronze(),
             {{0, .95f, 0},
              {.05f, 1.33f, .02f},
              {.12f, 1.63f, .06f},
              {.46f, 1.02f, -.20f},
              {.18f, 1.08f, -.34f},
              {.46f, 1.02f, .20f},
              {.18f, 1.10f, .34f},
              {.08f, .52f, -.10f},
              {0, .05f, -.12f},
              {.14f, .56f, .12f},
              {-.12f, .14f, .14f}},
             true);
      m.st = bronze();
      m.cyl(f + vec3{.58f, 5.48f, 0}, f + vec3{.58f, 5.76f, 0}, .2f, .34f, 10);
      for (float e : {-1.f, 1.f}) stairs({760.5f, C, -872 + e * 12.2f}, -e * PI / 2, 14, 3, .15f, .45f, pv, 0, 0);
      for (float e : {-1.f, 1.f}) {
        bed({745, C, -872 + e * 20 - 1.4f}, {755, C + .5f, -872 + e * 20 + 1.4f}, "Square Planter", 7 + (int)e, .6f, .4f);
        bed({766, C, -872 + e * 20 - 1.4f}, {776, C + .5f, -872 + e * 20 + 1.4f}, "Square Planter", 9 + (int)e, .6f, .4f);
        shrub({750, C + .4f, -872 + e * 20}, 6, 0xd8a02a, 71, 150);
        shrub({771, C + .4f, -872 + e * 20}, 6, 0xc8b43a, 72, 150);
        for (float x : {746.f, 760.5f, 775.f}) lantern({x, C, -872 + e * 15.4f});
        if (nr)
          for (float x : {749.f, 772.f}) bench_(x, -872 + e * 15.4f, e > 0 ? PI : 0);
      }
      if (nr)
        for (int i = 0; i < 3; i++) carriage({700 + i * 11.f, 0, -904.2f}, PI, i);
      plain(629, 657, z0, z1, 112, 0xb8a888, 1, 0xc8bca2, 131, 13);
      plain(659, 688, z0, z1, 84, 0xa89880, 2, 0xc8bca2, 133, 5);
    }
    // Horse and open carriage waiting for a fare.
    void carriage(vec3 p, float yaw, int seed) {
      static const unsigned hc[] = {0x4a3020, 0xb8b0a4, 0x241a14}, cc[] = {0xf0ece0, 0x6a1420, 0x1a3a2a};
      horse(p + yawDir(yaw) * 2.4f, yaw, 1.05f, S(hc[seed % 3], M_PLAIN, .7f));
      MB w = k.mb();
      w.X = mAt(p, yaw);
      w.st = S(cc[seed % 3], M_CARPAINT, .35f);
      w.bbox({-2.0f, .62f, -.62f}, {-.2f, .72f, .62f});
      for (float z : {-.62f, .58f}) w.bbox({-1.9f, .72f, z}, {-.3f, 1.12f, z + .04f});
      w.bbox({-2.0f, .72f, -.62f}, {-1.9f, 1.55f, .62f});
      w.st = S(0x7a1420, M_CLOTH, .8f);
      w.bbox({-1.9f, .95f, -.55f}, {-1.35f, 1.1f, .55f});
      w.bbox({.1f, 1.25f, -.5f}, {.5f, 1.38f, .5f});
      w.st = dark();
      w.bbox({0, .7f, -.4f}, {.5f, 1.25f, .4f});
      patch(w, nr ? 8 : 2, 1, [](float u, float v) {
        float a = PI * .5f + u * 1.9f;
        return vec3{-1.55f + cosf(a) * .85f, 1.15f + sinf(a) * .85f, lerp(-.62f, .62f, v)};
      });
      for (float z : {-.62f, .62f})
        patch(w, nr ? 8 : 2, 1, [z](float u, float v) {
          float a = PI * .5f + u * 1.9f;
          return vec3{-1.55f + cosf(a) * .85f * v, 1.15f + sinf(a) * .85f * v, z};
        });
      for (float x : {-1.55f, .15f})
        for (float z : {-.78f, .78f}) {
          float r = x < 0 ? .58f : .42f;
          w.st = S(0xc8a050, M_PLAIN, .6f);
          int n = nr ? 20 : 8;
          for (int i = 0; i < n; i++) {
            float a = TAU * i / n, c = TAU * (i + 1) / n;
            w.quad({x + cosf(a) * r, r + sinf(a) * r, z}, {x + cosf(c) * r, r + sinf(c) * r, z}, {x + cosf(c) * r * .88f, r + sinf(c) * r * .88f, z},
                   {x + cosf(a) * r * .88f, r + sinf(a) * r * .88f, z});
          }
          if (nr)
            for (int i = 0; i < 6; i++) {
              float a = PI * i / 6;
              w.cyl({x - cosf(a) * r * .9f, r - sinf(a) * r * .9f, z}, {x + cosf(a) * r * .9f, r + sinf(a) * r * .9f, z}, .016f, .016f, 4, false);
            }
        }
      w.st = dark();
      for (float z : {-.42f, .42f}) w.cyl({.4f, .75f, z}, {2.9f, 1.15f, z}, .03f, .03f, 5, false);
      if (nr) {
        vec3 c = p + yawDir(yaw) * .8f;
        k.solid(SOL_BOX, c, {2.9f, 0, .7f}, yaw, 0, 1.5f, 1.5f, SF_WOOD);
      }
    }

    // ---- the concert hall, the needle beside it, the tea room and the black wedge ----
    void hall(const Block &b) {
      street(b);
      const float x0 = 453, x1 = 500, z0 = -745.5f, z1 = -695.5f;
      Finish tc = S(0x9a6a4a, M_STONE, .8f, 0, .6f), dk = S(0x7d5238, M_STONE, .8f, 0, .8f), wn = curtain(0x4a3a28, 1);
      Poly p = rc(x0, x1, z0, z1);
      solidP(p, 0, 27);
      for (int i = 0; i < 4; i++) {
        MB w = fr(p[i], p[(i + 1) & 3], C);
        float L = len(p[(i + 1) & 3] - p[i]);
        int n = i == 2 ? 7 : 8;
        bool front = i == 2;
        if (i == 1) {
          w.st = S(0x7a4a34, M_BRICK, .9f);
          w.quad({0, 0, 0}, {L, 0, 0}, {L, 27, 0}, {0, 27, 0});
          continue;
        }
        for (int j = 0; j < n; j++) {
          float a = L * j / n, c = L * (j + 1) / n, mid = (a + c) * .5f;
          bool door = front && j > 0 && j < n - 1;
          if (!nr) {
            w.st = tc;
            if (!j) w.quad({0, 0, 0}, {L, 0, 0}, {L, 27, 0}, {0, 27, 0});
            w.st = wn;
            for (vec2 y : {vec2{door ? 0 : 1.2f, 5.7f}, vec2{10, 16.3f}, vec2{20.4f, 23.6f}})
              w.quad({mid - 1.8f, y.x, .05f}, {mid + 1.8f, y.x, .05f}, {mid + 1.8f, y.y, .05f}, {mid - 1.8f, y.y, .05f});
            continue;
          }
          Arch g{mid, 2, door ? 0 : 1.2f, 4.2f, 2};
          arched(w, a, c, 0, 8, g, 1, dk, dk);
          if (door)
            pane(w, g, -1, S({1, 1, 1}, M_SIGN, .5f, .04f), &tEntry);
          else
            pane(w, g, -1, wn, nullptr, j * 20.f);
          archTrim(w, g, .4f, .25f, tc);
          Arch u{mid, 1.7f, 10, 15, 1.7f};
          arched(w, a, c, 9, 19, u, .7f, tc, dk);
          pane(w, u, -.7f, wn, nullptr, j * 20.f);
          archTrim(w, u, .35f, .3f, S(0xac7c5c, M_STONE, .8f));
          w.st = tc;
          w.quad({a, 8, 0}, {c, 8, 0}, {c, 9, 0}, {a, 9, 0});
          w.quad({a, 19, 0}, {c, 19, 0}, {c, 27, 0}, {a, 27, 0});
          w.st = wn;
          w.quadUV({mid - 1.6f, 20.4f, .05f}, {mid + 1.6f, 20.4f, .05f}, {mid + 1.6f, 23.6f, .05f}, {mid - 1.6f, 23.6f, .05f},
                   {j * 7.f, 0, j * 7.f + 3.2f, 3.9f});
          if (nr) {
            w.st = tc;
            w.bbox({a - .35f, 9, 0}, {a + .35f, 25, .4f}, 16);
            if (!door || j % 2) decal(w, {c - 1.0f, 1.4f, .12f}, {1.7f, 0, 0}, {0, 1.8f, 0}, tPost[(i + j) % 3], .03f);
          }
        }
        if (front) {
          decal(w, {L * .5f - 9, 8.05f, .7f}, {18, 0, 0}, {0, 2.5f, 0}, tConcert, .06f);
          if (nr) {
            w.st = bronze();
            w.bbox({L * .5f - 13, 6.9f, 0}, {L * .5f + 13, 7.3f, 3.6f});
            w.st = lit(0xffdca0, .3f);
            for (int j = 0; j < 13; j++) w.box({L * .5f - 12 + j * 2, 6.88f, 2}, {.2f, .03f, .2f});
            for (int j = 0; j < 3; j++) flag(xform(w.X, {L * .5f - 6 + j * 6, 11, .6f}), 4.5f, tFlags[j * 4], PI / 2, 2.2f);
          }
        }
      }
      cornice(p, 8.2f, 1, .6f, tc);
      cornice(p, 18.6f, .9f, .5f, tc);
      cornice(p, 25.6f, 2, 1.3f, tc);
      lid(p, 27, roofing());
      parapet(p, 27, 1.2f, tc);
      prism(rc(x0 + 4, x1 - 8, z0 + 16, z1 - 4), 27, 47, S(0x8a5a40, M_BRICK, .9f), 3);
      hip(x0 + 2, x1 - 2, z0 + 2, z0 + 15, 27, 33, 5, S(0x5a4a42, M_ROOF));
      if (nr) k.waterTower({x0 + 12, 47, z1 - 14}, 1);
      // the needle: sixty storeys, five windows wide, belts of green and ochre
      {
        Poly q = rc(502, 519.5f, z0, -713);
        shopRow(q[2], q[3], C, 5.1f, 0x8a5230, 71);
        for (int i : {0, 1, 3}) wall(q[i], q[(i + 1) & 3], C, C + 5.1f, S(0x9a5a36, M_BRICK, .9f));
        solidP(q, 0, 6);
        tower({{q, 150}, {rc(502, 519.5f, z0 + 4, -716), 231}}, C + 5.1f, face(0x8f6446, 7), S(0x6a3a22, M_STONE, .8f), 13, 0, 0, 0, 6.8f);
        for (int i = 1; i < 14; i++)
          course(i < 9 ? q : rc(502, 519.5f, z0 + 4, -716), 5 + i * 16.4f, .8f, .18f, S(i & 1 ? 0x3a5a48 : 0xc89a4a, M_STONE, .7f, 0, 1));
        Poly o = rc(502, 519.5f, z0 + 4, -716);
        for (int i : {0, 2}) {
          MB w = fr(o[i], o[(i + 1) & 3], 231);
          w.st = iron();
          w.bbox({-.4f, 0, 0}, {17.9f, 3.4f, 1.6f}, 16);
        }
      }
      {
        Poly q = rc(521.5f, 529.5f, z0, -713);
        solidP(q, 0, 15);
        walls(q, C, 15, S(0x9a3a2a, M_BRICK, .9f));
        lid(q, 15, roofing());
        cornice(q, 14, 1, .5f, gold());
        MB w = fr(q[2], q[3], C);
        w.st = S(0x7a1420, M_CLOTH, .8f);
        w.quad({.6f, 3.9f, 0}, {7.4f, 3.9f, 0}, {7.4f, 3.1f, 2.4f}, {.6f, 3.1f, 2.4f});
        decal(w, {.4f, 4.2f, .15f}, {7.2f, 0, 0}, {0, 1.16f, 0}, tVaria, .12f);
        decal(w, {3, 0, .06f}, {2, 0, 0}, {0, 2.9f, 0}, tEntry, .04f);
        w.st = S({1, 1, 1}, M_WINDOW, .3f);
        for (float x : {.6f, 5.4f}) w.quadUV({x, 1, .06f}, {x + 2, 1, .06f}, {x + 2, 2.9f, .06f}, {x, 2.9f, .06f}, {.5f, .6f, 2.6f, 2.6f});
        w.st = wn;
        for (int j = 0; j < 2; j++)
          for (int i = 0; i < 3; i++) {
            float x = .8f + i * 2.3f, y = 6.4f + j * 3.6f;
            w.quadUV({x, y, .06f}, {x + 1.7f, y, .06f}, {x + 1.7f, y + 2.4f, .06f}, {x, y + 2.4f, .06f},
                     {i * 3.2f, j * 3.9f, i * 3.2f + 1.6f, j * 3.9f + 3.5f});
          }
      }
      {
        Poly q = {{531.5f, -697}, {563, -697}, {567, -712}, {567, z0}, {543, z0}, {531.5f, -735}};
        for (size_t i = 0; i < 6; i++) lobby(q[i], q[(i + 1) % 6], C, 8.6f, S(0x24262a, M_METAL, .3f, 0, .5f), (int)i, i == 3);
        solidP(q, 0, C + 8.6f);
        prism(q, C + 8.6f, 196, curtain(0x14161a, 3), 17);
        Poly u = {{543, -701}, {559, -701}, {563, -714}, {563, z0 + 3}, {546, z0 + 3}, {538, -733}};
        prism(u, 196, 218, curtain(0x14161a, 3), 19);
        if (nr) ribs(q[4], q[5], C + 8.6f, 196, 3.2f, .1f, .3f, S(0x3a3c40, M_METAL, .3f));
      }
      plain(502, 529.5f, -711, z1, 52, 0x8a5a44, 7, 0xc8bca2, 141, 1);
      plain(569, 603, z0, z1, 102, 0xb0a288, 2, 0xc8bca2, 143, 7);
    }

    // ---- the circle: a column in the middle of the traffic, a curved white museum piece, the big hotel sign over the park ----
    void circle(const Block &b) {
      keep.push_back({268, 292, -905, -840});
      street(b);
      const vec3 o{264, 0, -912};
      Finish wh = S(0xd8d6ce, M_STONE, .6f, 0, 1);
      // island with ringed steps, rim, fountains and the column with its rostra and the navigator on top
      cyl(o, C + .02f, 4.6f, 4.5f, 40, S(0xb4aca0, M_STONE, .7f, 0, 1), SF_CONCRETE);
      cyl(o + vec3{0, C, 0}, .45f, 3.2f, 3.1f, 36, granite(0x9a948c), SF_CONCRETE);
      cyl(o + vec3{0, C + .45f, 0}, .5f, 2.4f, 2.3f, 30, granite(0x8a847c), SF_CONCRETE);
      box(o + vec3{-1.3f, C + .95f, -1.3f}, o + vec3{1.3f, 4.2f, 1.3f}, granite(0xa09a92), SF_CONCRETE);
      box(o + vec3{-1.6f, 4.2f, -1.6f}, o + vec3{1.6f, 4.6f, 1.6f}, granite(0xa09a92));
      column(o + vec3{0, 4.6f, 0}, 15.2f, .85f, granite(0xa8a29a));
      if (nr) {
        k.solid(SOL_CYL, o, {.9f, 0, .9f}, 0, 4, 22, 22, SF_CONCRETE);
        for (float y : {8.f, 11.f, 14.f})
          for (float e : {-1.f, 1.f}) {
            m.st = bronze();
            m.cyl(o + vec3{0, y, 0}, o + vec3{e * 1.9f, y + .25f, 0}, .32f, .08f, 8);
          }
        m.st = gold();
        for (int i = 0; i < 4; i++) {
          float a = TAU * i / 4 + PI / 4;
          jet(o + vec3{cosf(a) * 2.8f, C + .46f, sinf(a) * 2.8f});
        }
        std::vector<vec3> r;
        for (int i = 0; i <= 20; i++) {
          float a = TAU * i / 20;
          r.push_back(o + vec3{cosf(a) * 3.12f, C + .46f, sinf(a) * 3.12f});
        }
        k.rail(r, SF_CONCRETE, "Circle Ledge");
      }
      figure(o + vec3{0, 19.8f, 0}, PI / 2, 1.9f, S(0xc8c4ba, M_STONE, .7f), standing(), true);
      // the white building: a shallow curve facing the column, lollipop arcade at its foot, portholes up its edges, loggia on top
      auto xw = [](float z) { return 277.6f + .1853f * (z + 903) + 1.2f; };
      Poly p = {{xw(-860), -860}, {322, -860}, {322, -897.5f}};
      const int na = nr ? 14 : 6;
      float a0 = atan2f(-897.5f + 912, 297.f - 264), a1 = atan2f(-880.8f + 912, xw(-880.8f) - 264);
      for (int i = 0; i <= na; i++) {
        float a = lerp(a0, a1, (float)i / na);
        p.push_back({264 + cosf(a) * 36, -912 + sinf(a) * 36});
      }
      const float H = 43;
      for (size_t i = 0; i < p.size(); i++) wall(p[i], p[(i + 1) % p.size()], i < 3 || i + 1 == p.size() ? C : 5.6f, H, wh);
      lid(p, H, roofing());
      if (nr)
        for (size_t i = 1; i + 1 < p.size(); i++) k.solidPoly({p[0], p[i], p[i + 1]}, 0, H, SF_CONCRETE);
      course(p, 5.4f, .7f, .3f, wh);
      course(p, 38, .5f, .25f, wh);
      course(p, H - .6f, .9f, .3f, wh);
      {
        float L = 36 * (a1 - a0);
        int n = 9;
        for (int i = 0; i < n; i++) {
          float a = lerp(a0, a1, (i + .5f) / n);
          vec3 c{264 + cosf(a) * 35.8f, C, -912 + sinf(a) * 35.8f}, d{-cosf(a), 0, -sinf(a)}, s{-sinf(a), 0, cosf(a)};
          m.st = wh;
          m.cyl(c, c + vec3{0, 3.2f, 0}, .28f, .24f, nr ? 10 : 5, false);
          m.cyl(c + vec3{0, 3.9f, 0} - d * .2f, c + vec3{0, 3.9f, 0} + d * .2f, .95f, .95f, nr ? 24 : 8);
          m.st = S(0x3a6a4a, M_STONE, .3f);
          m.cyl(c + vec3{0, 3.9f, 0} + d * .2f, c + vec3{0, 3.9f, 0} + d * .22f, .55f, .55f, nr ? 20 : 6);
          MB w = k.facade(c + d * .25f - s * (L / n * .5f), s, d);
          Arch g{L / n * .5f, L / n * .36f, 38.8f, 41, L / n * .36f};
          pane(w, g, .02f, curtain(0x3a3630, 1));
          archTrim(w, g, .2f, .25f, wh);
          if (nr)
            for (int j = 0; j < 9; j++)
              if (i == 0 || i == n - 1 || j == 0 || j == 8) {
                m.st = dark();
                vec3 q = c + d * .22f + vec3{0, 7.6f + j * 3.5f, 0};
                m.cyl(q, q + d * .05f, .42f, .42f, 14);
                m.st = wh;
                hoop(q + d * .05f, s, {0, 1, 0}, .5f, .07f, 14);
              }
        }
        m.st = dark();
        for (int i = 0; i < na; i++) {
          vec2 e = p[3 + i], f = p[4 + i];
          vec2 in = norm(e - vec2{264, -912}) * 1.2f;
          m.quad({e.x + in.x, C, e.y + in.y}, {f.x + in.x, C, f.y + in.y}, {f.x + in.x, 5.6f, f.y + in.y}, {e.x + in.x, 5.6f, e.y + in.y});
        }
      }
      for (size_t i : {(size_t)2, p.size() - 1}) {  // the two straight sides: portholes down the edges, show windows and posters at the pavement
        MB w = fr(p[i], p[(i + 1) % p.size()], C);
        float L = len(p[(i + 1) % p.size()] - p[i]);
        int n = (int)(L / 5);
        for (int j = 0; j < n; j++) {
          float x = L * (j + .5f) / n;
          if (j % 2) {
            decal(w, {x - 1.1f, 1.1f, .06f}, {2.2f, 0, 0}, {0, 2.4f, 0}, tPost[j % 3], .03f);
            continue;
          }
          Arch g{x, 1.5f, .4f, 2.9f, 1.5f};
          pane(w, g, .05f, curtain(0x3a3630, 1), nullptr, j * 9.f);
          if (nr) archTrim(w, g, .25f, .2f, wh);
          Arch t{x, 1.5f, 38.8f, 41, 1.5f};
          pane(w, t, .05f, curtain(0x3a3630, 1));
        }
        if (nr)
          for (int j = 0; j < 9; j++)
            for (float x : {1.f, 2.6f, L - 2.6f, L - 1}) {
              if (j && j < 8 && fabsf(x - L * .5f) < L * .5f - 2) continue;
              float y = 7.6f + j * 3.5f;
              w.st = dark();
              w.cyl({x, y, 0}, {x, y, .05f}, .42f, .42f, 14);
            }
      }
      // forecourt: a curved bench of granite that begs to be ground
      if (nr) {
        std::vector<vec3> r;
        for (int i = 0; i <= 12; i++) {
          float a = lerp(a0 + .10f, a1 - .10f, i / 12.f);
          r.push_back({264 + cosf(a) * 28.5f, C + .46f, -912 + sinf(a) * 28.5f});
        }
        for (int i = 0; i < 12; i++) {
          vec3 c = (r[i] + r[i + 1]) * .5f, d = r[i + 1] - r[i];
          float L = len(d), yaw = atan2f(d.z, d.x);
          MB w = k.mb();
          w.X = mAt({c.x, C, c.z}, yaw);
          w.st = granite(0x55524e);
          w.bbox({-L * .5f - .06f, 0, -.35f}, {L * .5f + .06f, .46f, .35f}, 4);
          k.solid(SOL_BOX, c, {L * .5f + .05f, 0, .35f}, yaw, 0, C + .46f, C + .46f, SF_CONCRETE, true);
        }
        for (auto &q : r) {
          vec3 d = norm(vec3{264, 0, -912} - vec3{q.x, 0, q.z}) * .33f;
          q = q + d;
        }
        k.rail(r, SF_CONCRETE, "Circle Bench");
      }
      // hotel with the red letters on its roof
      {
        Poly q = rc(344, 386, -897.5f, -858);
        shopRow(q[0], q[1], C, 5.1f, 0xc8bca2, 81);
        shopRow(q[2], q[3], C, 5.1f, 0xc8bca2, 83);
        for (int i : {1, 3}) wall(q[i], q[(i + 1) & 3], C, C + 5.1f, S(0xa08a70, M_BRICK, .9f));
        solidP(q, 0, 6);
        tower({{q, 62}, {rc(349, 381, -897.5f, -860), 104}, {rc(354, 376, -893, -864), 134}}, C + 5.1f, face(0xb09a80, 1), S(0xc8bca2, M_STONE, .8f, 0, .5f),
              21, 3.2f, .8f, .35f, 6.8f);
        MB w = k.facade({379, 134, -894}, {-1, 0, 0}, {0, 0, -1});
        w.st = iron();
        if (nr)
          for (int i = 0; i <= 8; i++) {
            w.cyl({i * 3.5f, 0, -.4f}, {i * 3.5f, 6.4f, -.4f}, .1f, .1f, 4, false);
            w.cyl({i * 3.5f, 0, -3}, {i * 3.5f, 5, -.4f}, .08f, .08f, 4, false);
          }
        decal(w, {0, 1.2f, 0}, {28, 0, 0}, {0, 4.8f, 0}, tSussex, .5f);
      }
      plain(324, 342, -897.5f, -858, 72, 0x9a8a74, 1, 0xc8bca2, 151, 4);
      plain(388, 427, -897.5f, -847.5f, 92, 0xb8a486, 2, 0xc8bca2, 153, 7, 62, 5);
      plain(xw(-858) + 1, 330, -858, -847.5f, 34, 0x7a4636, 0, 0xc8bca2, 157, 1);
      plain(332, 386, -856, -847.5f, 48, 0x8a7a66, 6, 0xc8bca2, 159, 1);
    }
