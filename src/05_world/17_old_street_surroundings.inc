  // ---- the block party's own block: what surrounds the old street, and how it looks from far away ----
  // Buildings of 33_block as lots, so that the far version has the same outlines and colours.
  static std::vector<Lot> skateOld(int n) {
    std::vector<Lot> o;
    int k = 0;
    auto add = [&](float x0, float x1, float z0, float z1, unsigned wall, unsigned trim, int floors, int style, bool north) {
      if (north != (n == 47)) return;
      Lot l;
      l.p = {{x0, z1}, {x1, z1}, {x1, z0}, {x0, z0}};
      l.face = {(uint8_t)(z1 < 60 && z1 > 50  ? FC_REAR
                          : z0 > 0 && z1 < 46 ? FC_PARTY
                                              : FC_STREET),
                FC_PARTY, (uint8_t)(z0 > 0 ? FC_STREET : FC_REAR), FC_PARTY};
      l.use = US_RETAIL;
      l.floors = floors;
      l.seed = 7 + k++;
      l.style = style;
      l.G = 4.3f;
      l.F = 3.3f;
      l.H = 4.3f + floors * 3.3f;
      l.wall = wall;
      l.trim = trim;
      l.mat = M_FACADE;
      l.corner = false;
      l.main = false;
      Tier t;
      t.p = l.p;
      t.face = l.face;
      t.y0 = 0;
      t.y1 = l.H;
      l.tier.push_back(t);
      o.push_back(l);
    };
    struct R {
      float w;
      unsigned c, t;
      int f, s;
    };
    float x = -75;
    for (R r : {R{14, 0x8a4632, 0xb8a88c, 4, 0}, R{12, 0x5a3a30, 0xc8bca4, 5, 0}, R{16, 0xb9ae98, 0xd4cab4, 5, 1}, R{15, 0x3f5a58, 0x7a9a94, 4, 6},
                R{13, 0x9c5238, 0xcabfa4, 5, 0}, R{14, 0xc7a27a, 0xe0d2b4, 4, 0}, R{14, 0x74382c, 0xb0a08a, 6, 0}, R{13, 0xcfc8b8, 0xe8e2d2, 4, 6},
                R{14, 0x6a4438, 0x8c7c6a, 4, 6}, R{13, 0x935040, 0xc4b69c, 5, 0}, R{12, 0xa89a84, 0xcabea6, 6, 1}}) {
      add(x, x + r.w, -27.5f, -11.5f, r.c, r.t, r.f, r.s, true);
      x += r.w;
    }
    x = 44;
    for (R r : {R{15, 0x7c4030, 0xb0a08a, 2, 0}, R{14, 0xb09a7c, 0xd0c4a8, 3, 0}, R{15, 0x5c3830, 0x9a8a76, 2, 6}, R{14, 0x94543c, 0xc4b69c, 3, 0},
                R{16, 0x8a8276, 0xb4ac9c, 2, 1}, R{14, 0x6e3a2e, 0xb0a08a, 3, 0}}) {
      add(x - r.w, x, 45, 59, r.c, r.t, r.f, r.s, false);
      x -= r.w;
    }
    add(-60, -44, 11, 45, 0x8a4a36, 0xc4b69c, 3, 0, false);
    add(-75, -60, 11, 45, 0xb4a68c, 0xd8ccb0, 4, 1, false);
    add(60, 75, 11, 45, 0x6a3c30, 0xb8a88c, 3, 0, false);
    add(44, 60, 11, 45, 0x9c8a70, 0xc8bca4, 3, 0, false);
    return o;
  }
  // The rest of the two blocks: a row on 48th Street, thin fronts on 46th against the backs of the plaza's buildings, and the avenue corners.
  static std::vector<Lot> skateLots(int n) {
    std::vector<Lot> o;
    Rng r(n * 11 + 3);
    Poly all = {{-75, n == 47 ? -64.5f : 11.f}, {75, n == 47 ? -64.5f : 11.f}, {75, n == 47 ? -11.5f : 64.5f}, {-75, n == 47 ? -11.5f : 64.5f}};
    std::vector<Side> yard;
    for (auto &s : sides(all))
      if (!(s.st >= 0 && s.st == 47) && !(n == 47 && s.n.y > .9f) && !(n == 46 && s.n.y < -.9f)) yard.push_back(s);
    auto put = [&](float x0, float x1, float z0, float z1, int use) { o.push_back(makeLot({{x0, z0}, {x1, z0}, {x1, z1}, {x0, z1}}, use, yard, r)); };
    auto row = [&](float x0, float x1, float z0, float z1, const char *mix) {
      float x = x0;
      while (x < x1 - .1f) {
        int u = useOf(mix[r.i((int)strlen(mix))]);
        float w = usual(u) * r.r(.9f, 1.15f), e = x + w;
        if (x1 - e < 6) e = x1;
        put(x, e, z0, z1, u);
        x = e;
      }
    };
    if (n == 47) {
      for (float s : {-1.f, 1.f}) {
        float a = s < 0 ? -75.f : 51.f;
        put(a, a + 24, -40.6f, -27.6f, US_TENEMENT);
        put(a, a + 24, -48.6f, -40.6f, US_TENEMENT);
        put(a, a + 24, -64.5f, -48.6f, s < 0 ? US_LOFT : US_TENEMENT);
      }
      row(-51, 51, -64.5f, -47.5f, "TTTTWTL");
    } else {
      row(-44, 44, 59.1f, 64.5f, "T");
      for (float s : {-1.f, 1.f}) {
        float a = s < 0 ? -75.f : 44.f;
        put(a, a + 31, 45.1f, 54, US_TENEMENT);
        put(a, a + 31, 54, 64.5f, US_TENEMENT);
      }
    }
    expose(o);
    return o;
  }
  static std::vector<Spot> skateCars() {
    std::vector<Spot> o;
    for (float x : {-60.f, -50.f, -39.f, -32.5f, 27.f, 35.f, 56.f}) o.push_back({{x, 0, -4.85f}, PI, x == -50 || x == 35 ? 2 : 0});
    for (float x : {-64.f, -54.f, 49.f, 57.f, 64.f}) o.push_back({{x, 0, 4.85f}, 0, x == -64 ? 2 : 0});
    return o;
  }  // both kerbs of the closed street
  // Shops and windows for the walls of the old corner buildings that now stand on an avenue.
  void dress(vec3 o, vec3 r, float w, float H, unsigned wall, unsigned trim, int style, int seed) {
    Lot l;
    l.wall = wall;
    l.trim = trim;
    l.style = style;
    l.mat = M_FACADE;
    l.G = 4.3f;
    l.F = 3.3f;
    l.H = H;
    l.seed = seed;
    l.floors = (int)((H - 4.3f) / 3.3f);
    l.use = US_TENEMENT;
    l.corner = false;
    l.main = true;
    vec3 n = cross(r, vec3{0, 1, 0});
    vec3 a = o + n * .04f, b = a + r * w;
    l.p = {{a.x, a.z}, {b.x, b.z}, {b.x - n.x * 4, b.z - n.z * 4}, {a.x - n.x * 4, a.z - n.z * 4}};
    l.face = {FC_AVENUE, FC_PARTY, FC_PARTY, FC_PARTY};
    MB m = facade(a, r, n);
    if (farView) {
      m.st = wallOf(l);
      flatWall(m, 0, w, 0, l.G);
    }
    auto mods = modules(l, 0, seed);
    for (size_t k = 0; k < mods.size(); k++) module(m, l, mods[k], seed * 31 + (int)k, WALK_AV);
    windows(m, l, w * 1.5f, 0, w, l.G, H);
    if (farView) return;
    m.st = S(trim, M_STONE, .7f, 0, 1);
    m.bbox({0, l.G - .08f, 0}, {w, l.G + .16f, .2f}, 16);
    if (w > 12) escapeLite(m, w * .5f - 2, 4, l.G, l.floors, l.F, seed);
  }
  void skateEdges(int n) {
    const vec3 W_{0, 0, 1}, E_{0, 0, -1};
    if (n == 47) {
      dress({-75, CURB, -27.5f}, W_, 16, 17.5f, 0x8a4632, 0xb8a88c, 0, 3);
      dress({75, CURB, -11.5f}, E_, 16, 24.1f, 0xa89a84, 0xcabea6, 1, 5);
    } else {
      dress({-75, CURB, 11}, W_, 34, 17.5f, 0xb4a68c, 0xd8ccb0, 1, 8);
      dress({75, CURB, 45}, E_, 34, 14.2f, 0x6a3c30, 0xb8a88c, 0, 12);
    }
    MB m = mb();
    m.st = S(0xd8d6cc, M_PAINT, .7f);
    if (n == 46)
      for (float s : {-1.f, 1.f})
        for (int i = 0; i < 10; i++) {
          float z = lerp(-5.4f, 5.4f, (i + .5f) / 10), y = farView ? .045f : .012f;
          m.quad({s * 77.6f - 1.4f, y, z + .28f}, {s * 77.6f + 1.4f, y, z + .28f}, {s * 77.6f + 1.4f, y, z - .28f}, {s * 77.6f - 1.4f, y, z - .28f});
        }
  }
  // Keeps the part of everything built so far that lies on this tile's side of 47th Street, without the old blind walls on the avenues.
  void keepHalf(bool north) {
    for (Mesh *q : {&mesh, &glass}) {
      std::vector<uint32_t> idx, map(q->v.size(), ~0u);
      std::vector<Vtx> v;
      for (size_t i = 0; i + 2 < q->i.size(); i += 3) {
        float z = (q->v[q->i[i]].p.z + q->v[q->i[i + 1]].p.z + q->v[q->i[i + 2]].p.z) / 3;
        if ((z < 0) != north || (fabsf(q->v[q->i[i]].p.x) > 74.7f && fabsf(q->v[q->i[i]].p.x) < 75.35f &&
                                 fabsf(q->v[q->i[i]].p.x - q->v[q->i[i + 1]].p.x) + fabsf(q->v[q->i[i]].p.x - q->v[q->i[i + 2]].p.x) < .01f &&
                                 q->v[q->i[i]].p.y > .1f && fabsf(z) > 9))
          continue;
        for (int k = 0; k < 3; k++) {
          uint32_t a = q->i[i + k];
          if (map[a] == ~0u) {
            map[a] = (uint32_t)v.size();
            v.push_back(q->v[a]);
          }
          idx.push_back(map[a]);
        }
      }
      q->v = std::move(v);
      q->i = std::move(idx);
    }
    auto drop = [&](auto &v, auto z) { v.erase(std::remove_if(v.begin(), v.end(), [&](const auto &e) { return (z(e) < 0) != north; }), v.end()); };
    drop(sol, [](const Solid &s) { return s.cz; });
    drop(rails, [](const Rail &r) { return (r.p[0].z + r.p.back().z) * .5f; });
    drop(emit, [](const Emitter &e) { return e.p.z; });
    drop(props, [](const Prop &p) { return p.p.z; });
  }
  void skateNear(const Block &b) {
    ground_();
    plaza();
    park();
    street();
    city();
    keepHalf(b.n == 47);
    roads(avX(b.i), avX(b.i + 1), stZ(b.n + 1), stZ(b.n));
    skateEdges(b.n);
    for (auto &l : skateLots(b.n)) raise(l, b.id);
    sidewalkLife(b, skateLots(b.n));
  }
  void skateFar(const Block &b) {
    roads(avX(b.i), avX(b.i + 1), stZ(b.n + 1), stZ(b.n));
    for (auto &p : b.pad) pavement(p, {}, 0, false);
    skateEdges(b.n);
    for (auto &l : skateLots(b.n)) raise(l, b.id);
    for (auto &l : skateOld(b.n)) {
      raise(l, b.id);
    }
    if (b.n == 47) return;
    MB m = mb();
    const float y = CURB + .03f;
    m.st = S(0x8a8078, M_PAVER, .85f);
    m.quad({-44, y, 45}, {0, y, 45}, {0, y, 11}, {-44, y, 11});
    m.st = S(0x3a3a3c, M_ASPHALT);
    m.quad({0, y, 45}, {44, y, 45}, {44, y, 11}, {0, y, 11});
    m.st = S(0x7d7a74, M_PAVER, .85f);
    m.bbox({-44, CURB, 31}, {-6, 1.4f, 45}, 4);
    m.st = S(0x8a3f2c, M_BRICK, .9f);
    m.quad({-27, CURB, 27.4f}, {-10, CURB, 27.4f}, {-10, 1.42f, 31}, {-27, 1.42f, 31});
    m.st = S(0xb08a5a, M_PLY, .5f);
    m.bbox({15.4f, CURB, 22.4f}, {28.4f, 1, 27.6f}, 4);
    m.st = S(0x9d978e, M_STONE, .8f, 0, .6f);
    m.cyl({fountain.x, CURB, fountain.z}, {fountain.x, CURB + .46f, fountain.z}, fountainR, fountainR, 14);
    m.st = S(0x2a6a70, M_WATER, .05f, 0, .3f);
    m.cyl({fountain.x, CURB + .46f, fountain.z}, {fountain.x, CURB + .47f, fountain.z}, fountainR - .4f, fountainR - .4f, 14);
    static const unsigned lf[] = {0xd99a1e, 0xc8761c, 0xb7a52a, 0xa8451c};
    int k = 0;
    for (vec2 t : {vec2{-41.6f, 12.8f}, vec2{-38, 12.8f}, vec2{-7.8f, 12.8f}, vec2{-4.4f, 12.8f}, vec2{-42, 42.8f}, vec2{-33, 43}, vec2{-24, 42.8f},
                   vec2{-16, 43}, vec2{-9, 42.6f}, vec2{12, 41.5f}, vec2{18, 41.8f}, vec2{37, 41.8f}})
      farTree({t.x, t.y > 40 && t.x < 0 ? 1.4f : CURB, t.y}, lf[k++ % 4]);
  }
