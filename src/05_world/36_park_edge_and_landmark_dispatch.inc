    // ---- the edge: roads, sidewalk, boundary wall, and what faces the park across the avenues ----
    void border() {
      float x0 = cell.x, x1 = cell.y, z0 = cell.z, z1 = cell.w;
      const bool W0 = x0 < 270, E0 = x1 > 785, S0 = z1 > -915;
      Finish hex = S(0x8f897e, M_PAVER, .85f), kerb = S(0xa09a92, M_STONE, .8f, 0, 1);
      auto walk = [&](float a, float b, float c, float d) {
        box({a, 0, c}, {b, C, d}, kerb, SF_CONCRETE, false, 12);
        paving(a, b, c, d, C, hex);
      };
      const float zb = std::min(z1, -1098.f);
      if (W0) {
        k.roads(264, 272, z0, z1);
        if (zb > z0) {
          k.roads(256, 264, z0, zb);
          walk(251, 256, z0, zb);
        }
      }
      if (E0) {
        k.roads(784, 792, z0, z1);
        if (zb > z0) {
          k.roads(792, 800, z0, zb);
          walk(800, 805, z0, zb);
        }
      }
      if (S0) {
        k.roads(x0, x1, -921, -912);
        walk(std::max(x0, 272.f), std::min(x1, 784.f), -926, -921);
      }
      float zs = S0 ? -926 : z1;
      if (W0) walk(272, 277, z0, zs);
      if (E0) walk(779, 784, z0, zs);
      auto gate = [&](float x, float z) {
        for (float d = -3; d <= 3; d++)
          if (raster().at(x + (z > -930 ? d : 0), z + (z > -930 ? 0 : d)) & (ROAD | PATH)) return true;
        return false;
      };  // keep the mouths of drives and paths clear
      if (nr) {
        for (float z = floorf(z0 / 13) * 13; z < zs; z += 13) {
          if (z < z0 || z < -1400) continue;
          if (W0) {
            if (!gate(278, z)) k.prop(PR_LAMP, {272.6f, C, z}, PI);
            if (!gate(278, z + 6.5f)) k.prop(PR_TREE_A + ((int)z & 1), {273.4f, C, z + 6.5f}, z);
            if (wallAt(false, 277, z + 3)) k.prop(PR_BENCH, {276.1f, C, z + 3}, PI / 2 + PI);
          }
          if (E0) {
            if (!gate(778, z)) k.prop(PR_LAMP, {783.4f, C, z}, 0);
            if (!gate(778, z + 6.5f)) k.prop(PR_TREE_A + ((int)z & 1), {782.6f, C, z + 6.5f}, z);
            if (wallAt(false, 779, z + 3)) k.prop(PR_BENCH, {779.9f, C, z + 3}, -PI / 2 + PI);
          }
        }
        if (S0)
          for (float x = ceilf(x0 / 13) * 13; x < x1; x += 13) {
            if (x < 280 || x > 776) continue;
            if (!gate(x, -927)) k.prop(PR_LAMP, {x, C, -921.6f}, PI / 2);
            if (!gate(x + 6.5f, -927)) k.prop(PR_TREE_A + ((int)x & 1), {x + 6.5f, C, -922.4f}, x);
            if (wallAt(true, x + 3, -926)) k.prop(PR_BENCH, {x + 3, C, -925.1f}, PI);
            if ((int)x % 39 == 0) k.prop(PR_TRASH, {x + 5, C, -921.8f});
          }
      }
      const float seg = 6.35f;
      Finish st = S(0x8a8074, M_STONE, .9f, 0, .5f), cp = S(0xa89e90, M_STONE, .8f, 0, 1);
      auto wl = [&](bool ew, float f, float a, float b) {
        bool any = false;
        float s0 = a;
        for (float t = a; t < b - .01f; t += seg) {
          float e = std::min(b, t + seg);
          bool w = wallAt(ew, ew ? (t + e) * .5f : f, ew ? f : (t + e) * .5f);
          if (w && !any) s0 = t;
          if ((!w || e >= b - .01f) && (any || w)) {
            float s1 = w ? e : t;
            if (s1 - s0 > .5f) {
              vec3 lo = ew ? vec3{s0, -.4f, f - .3f} : vec3{f - .3f, -.4f, s0}, hi = ew ? vec3{s1, 1.05f, f + .3f} : vec3{f + .3f, 1.05f, s1};
              box(lo, hi, st, -1, false, 12);
              box({lo.x - (ew ? 0 : .06f), 1.05f, lo.z - (ew ? .06f : 0)}, {hi.x + (ew ? 0 : .06f), 1.18f, hi.z + (ew ? .06f : 0)}, cp, -1, false, 4);
              if (nr) {
                k.solidBox(lo, {hi.x, 1.18f, hi.z}, SF_CONCRETE, true);
                if (ew)
                  k.rail({{s0, 1.18f, f + (f > -900 ? 0 : .3f)}, {s1, 1.18f, f + .3f}}, SF_CONCRETE, "Park Wall");
                else {
                  float q = f < 500 ? f - .3f : f + .3f;
                  k.rail({{q, 1.18f, s0}, {q, 1.18f, s1}}, SF_CONCRETE, "Park Wall");
                }
                for (float e2 : {s0, s1}) {
                  vec3 q = ew ? vec3{e2, 0, f} : vec3{f, 0, e2};
                  if (fabsf(e2 - a) > .1f && fabsf(e2 - b) > .1f) {
                    box(q - vec3{.45f, .4f, .45f}, q + vec3{.45f, 1.55f, .45f}, cp, SF_CONCRETE, true);
                  }
                }
              }
            }
          }
          any = w;
        }
      };
      if (S0) wl(true, -926, std::max(x0, 277.f), std::min(x1, 779.f));
      if (W0) wl(false, 277, std::max(z0, -1406.f), zs);
      if (E0) wl(false, 779, std::max(z0, -1406.f), zs);
      // apartment houses facing the park beyond the last city block, plain backs behind them
      struct Lot {
        float a, b, h;
        unsigned c;
        int style;
        float set;
      };
      static const Lot wst[] = {{-1134, -1099, 52, 0xb8a484, 1, 0},
                                {-1210, -1146, 62, 0xb0a288, 1, -1},
                                {-1286, -1222, 58, 0x8a5a44, 7, 0},
                                {-1362, -1298, 70, 0xb8a68a, 1, -1},
                                {-1440, -1374, 54, 0x9a7a5c, 1, 44}},
                       est[] = {{-1134, -1099, 46, 0xc4b89e, 1, 0},
                                {-1210, -1146, 26, 0xc8c0ac, 1, 0},
                                {-1286, -1222, 60, 0xbcae90, 1, 48},
                                {-1362, -1298, 52, 0xa8947a, 2, 0},
                                {-1440, -1374, 66, 0xc0b498, 1, 54}};
      for (int e = 0; e < 2; e++)
        if (e ? E0 : W0)
          for (int i = 0; i < 5; i++) {
            const Lot &l = e ? est[i] : wst[i];
            float zc = std::max((l.a + l.b) * .5f, -1405.f);
            if (!in(e ? 790.f : 266.f, zc)) continue;
            float a = e ? 805 : 204, b = e ? 852 : 251;
            plain(a, b, l.a, l.b, l.h, l.c, l.style, 0xc8bca2, 200 + i * 3 + e, 0, std::max(0.f, l.set), 6);
            if (l.set < 0)
              for (float z : {l.a + 11, l.b - 11}) {
                Poly t = rc(b - 22, b - 4, z - 8, z + 8);
                float y = C + 5.1f + roundf((l.h - 5.1f) / 3.4f) * 3.4f;
                tower({{t, y + 30.6f}, {rc(b - 20, b - 6, z - 6, z + 6), y + 40.8f}}, y, face(l.c, 1), lime(), i * 5 + 3);
                Poly c = ngon(b - 13, z, 3.6f, 8, PI / 8);
                prism(c, y + 40.8f, y + 47, lime(), 0, -1, false);
                cone(ngon(b - 13, z, 4.2f, 8, PI / 8), y + 47, {b - 13, y + 54, z}, verdigris());
              }
            box({e ? 880.f : 120.f, 0, l.a - 14}, {e ? 930.f : 170.f, 34.f + 9 * ((i * 7 + e) % 5), l.b + 4}, S(0x8a7a68, M_FACADE, .9f, 0, (i % 3) / 8.f));
            k.roads(e ? 805 : 170, e ? 880 : 251, l.a - 12, l.a);
          }
      if (z0 < -1400) north(x0, x1);
    }
    static bool wallAt(bool ew, float x, float z) {
      auto r = [](float v, float a, float b) { return v > a && v < b; };
      if (ew) return !(r(x, 270, 306) || r(x, 432, 448) || r(x, 607, 625) || r(x, 742, 790));
      if (x < 500) return !(r(z, -948, -900) || r(z, -983, -967) || r(z, -1197, -1183) || r(z, -1237, -1227));
      return !(r(z, -985, -900) || r(z, -1121, -1109) || r(z, -1167, -1153));
    }
    void north(float x0, float x1) {  // green hoarding across the park where the map ends, and more park behind it
      const float z = -1407;
      float a = x0 < 270 ? 251 : x0, b = x1 > 785 ? 805 : x1;
      MB w = fr({a, z}, {b, z}, 0);
      int n = (int)((b - a) / 2.44f);
      for (int i = 0; i < n; i++) {
        float u = (b - a) * i / n, v = (b - a) * (i + 1) / n, y0 = std::min(gy(a + u, z), gy(a + v, z)) - .3f, y1 = std::max(gy(a + u, z), gy(a + v, z)) + 2.5f;
        w.st = S(rgb(0x24503c) * (i & 1 ? 1.f : .93f), M_PLY, .8f);
        w.quad({u, y0, 0}, {v, y0, 0}, {v, y1, 0}, {u, y1, 0});
        if (nr && i % 9 == 4) decal(w, {u + .2f, y1 - 1.5f, .04f}, {2.1f, 0, 0}, {0, .64f, 0}, tClosed);
        if (nr && i % 9 == 6) decal(w, {u + .3f, y1 - 2.0f, .04f}, {1.4f, 0, 0}, {0, 1.4f, 0}, tPost[(i / 9) % 3]);
      }
      if (nr) k.solidBox({a, -1, z - .3f}, {b, 9, z}, SF_WOOD);
      m.st = S(0x5a6a34, M_GRASS, .95f);
      const int N = 5;
      for (int i = 0; i < N; i++)
        for (int j = 0; j < 4; j++) {
          float u0 = std::max(277.f, lerp(x0, x1, (float)i / N)), u1 = std::min(779.f, lerp(x0, x1, (i + 1.f) / N)), v0 = -1420 - j * 45.f, v1 = v0 - 45;
          m.quad({u0, terrainY(u0 + .1f, v0) - .1f, v0}, {u1, terrainY(u1 - .1f, v0) - .1f, v0}, {u1, terrainY(u1 - .1f, v1), v1},
                 {u0, terrainY(u0 + .1f, v1), v1});
        }
      Rng r((unsigned)x0);
      for (int i = 0; i < (nr ? 60 : 34); i++) {
        float x = r.r(std::max(280.f, x0), std::min(776.f, x1)), zz = -1414 - r.f() * r.f() * 150, h = r.r(9, 15);
        unsigned lc = autumn(r, x, zz);
        if (nr && zz > -1450) {
          bigTree(x, zz, h, lc, i * 7, 0);
          continue;
        }
        m.crown({x, terrainY(x, zz) + h * .55f, zz}, {h * .32f, h * .45f, h * .32f}, rgb(lc) * .9f, x);
      }
      for (float e : {0.f, 1.f})
        if (e ? x1 > 785 : x0 < 270) k.roads(e ? 784 : 256, e ? 800 : 272, -1600, -1420);
    }

    void park(vec4 c) {
      cell = c;
      ground();
      strips();
      border();
      woods();
      int n = 0;
      for (vec4 q : rocks()) {
        n++;
        if (in(q.x, q.y)) outcrop(q, n * 17);
      }
      if (in(506, -958)) {
        launchRock();
        outcrop({507, -966.2f, 4.2f, 1.7f}, 71);
        outcrop({511, -953.4f, 2.0f, 1.2f}, 73);
      }
      if (in(676, -1032)) bridge();
      if (in(620, -1010)) shore();
      if (in(532, -1005)) saucer();
      if (in(544, -1172)) terrace();
      if (in(640, -1110)) carousel();
      if (in(510, -1082)) bandshell();
      if (in(650, -1302)) obelisk();
      if (in(458, -1213)) folly();
      if (in(759, -1115)) zoo();
      if (in(430, -1272)) ballfield();
      corners();
      if (in(334, -1216)) {
        const float y = gy(334, -1216) + .30f;
        vec3 o{334, y, -1216};
        cyl({334, y - 1.6f, -1216}, 1.6f, 5.2f, 5.2f, 32, S(0x8a857c, M_STONE, .7f, 0, 1), SF_CONCRETE);
        decal(m, o + vec3{-3, .012f, 3}, {6, 0, 0}, {0, 0, -6}, tMosaic);
        if (nr)
          for (int i = 0; i < 5; i++) {
            float a = TAU * i / 5 + .3f;
            k.prop(PR_BENCH, o + vec3{cosf(a) * 4.5f, 0, sinf(a) * 4.5f}, a + PI / 2);
          }
      }
      if (nr) {
        static const vec2 mb[] = {{301, -929.5f}, {620.4f, -929}, {444.6f, -929}, {771, -967}, {281, -1184.4f}, {773, -1154.6f}};
        for (vec2 q : mb)
          if (in(q.x, q.y)) {
            vec3 p = on(q.x + 3, q.y);
            MB w = fr({q.x, q.y}, {q.x + 4, q.y}, gy(q.x, q.y));
            w.st = S(0x2f4034, M_METAL, .5f);
            for (float x : {.1f, 3.3f}) w.cyl({x, 0, -.06f}, {x, 2.7f, -.06f}, .06f, .06f, 8);
            w.bbox({0, .8f, -.12f}, {3.4f, 2.7f, -.02f});
            decal(w, {.1f, .85f, 0}, {3.2f, 0, 0}, {0, 1.8f, 0}, tLobby);
            k.solid(SOL_BOX, p - vec3{1.3f, 0, .06f}, {1.7f, 0, .1f}, 0, p.y - .5f, p.y + 2.7f, p.y + 2.7f, SF_METAL, true);
          }  // map boards at the gates
        if (in(395, -1080))
          for (int i = 0; i < 9; i++) {
            Rng r(i + 60);
            float x = 372 + r.r(-22, 34), z = -1088 + r.r(-20, 22);
            vec3 n = terrainN(x, z), u = norm(cross(n, vec3{sinf(i * 1.f), 0, .8f})), w = cross(u, n), p = on(x, z, .03f);
            static const unsigned bc[] = {0xb8342a, 0x2a5a8a, 0xe0b63e, 0x3a7a5a, 0xe8e0cc};
            m.st = S(bc[i % 5], M_CLOTH, .9f);
            m.quad(p - u * 1.1f - w * .8f, p + u * 1.1f - w * .8f, p + u * 1.1f + w * .8f, p - u * 1.1f + w * .8f);
            m.st = S(0x9a7044, M_WOOD, .9f);
            m.roundBox(p + u * .6f + vec3{0, .15f, 0}, {.22f, .15f, .16f}, .04f);
          }
      }
    }
    static int surface(float x, float z) {
      int f = raster().at(x, z);
      return f & ROAD ? SF_ASPHALT : f & PATH ? SF_CONCRETE : SF_GRASS;
    }
    bool block(const Block &b) {
      switch (b.special) {
        case BK_ROCK:
          rock(b);
          break;
        case BK_PATRICK:
          patrick(b);
          break;
        case BK_MOMA:
          moma(b);
          break;
        case BK_CENTRAL:
          terminal(b);
          break;
        case BK_HELMSLEY:
          gate(b);
          break;
        case BK_CHRYSLER:
          crown(b);
          break;
        case BK_CITICORP:
          slant(b);
          break;
        case BK_LEVER:
          lever(b);
          break;
        case BK_PLAZA:
          hotel(b);
          break;
        case BK_CARNEGIE:
          hall(b);
          break;
        case BK_CIRCLE:
          circle(b);
          break;
        default:
          return false;
      }
      return true;
    }
  };
  void paintEast() { East::paint(); }
  bool eastNear(const Block &b) { return East(*this, true).block(b); }
  bool eastFar(const Block &b) { return East(*this, false).block(b); }
  void parkNear(float x0, float x1, float z0, float z1) { East(*this, true).park({x0, x1, z0, z1}); }
  void parkFar(float x0, float x1, float z0, float z1) { East(*this, false).park({x0, x1, z0, z1}); }
  static int parkSurf(float x, float z) {
    return East::surface(x, z);
  }  // what the park is paved with at a point: roads asphalt, paths concrete, the rest grass
  // Rolling ground as a grid of the given step.
  void hills(float x0, float x1, float z0, float z1, float step) {
    MB m = mb();
    m.st = S(0x5a6a34, M_GRASS, .95f);
    int nx = (int)ceilf((x1 - x0) / step), nz = (int)ceilf((z1 - z0) / step);
    std::vector<uint32_t> id;
    for (int j = 0; j <= nz; j++)
      for (int i = 0; i <= nx; i++) {
        float x = lerp(x0, x1, (float)i / nx), z = lerp(z0, z1, (float)j / nz);
        id.push_back(m.vert({x, terrainY(x, z), z}, terrainN(x, z), {x, z}));
      }
    for (int j = 0; j < nz; j++)
      for (int i = 0; i < nx; i++) {
        uint32_t a = id[j * (nx + 1) + i], b = a + 1, c = a + nx + 1;
        m.tri(a, c, c + 1);
        m.tri(a, c + 1, b);
      }
  }
  bool specialNear(const Block &b) {
    if (b.special == BK_SKATE) {
      if (b.n == 46) {
        ground_();
        plaza();
        park();
        street();
        city();
      }
      return true;
    }
    return b.special != BK_CITY && (westNear(b) || eastNear(b));
  }
  bool specialFar(const Block &b) { return b.special != BK_CITY && (westFar(b) || eastFar(b)); }
