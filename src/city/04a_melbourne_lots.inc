  // ---- the ordinary buildings of Melbourne as lots: outline and walls from the model, the look from the number of the building ----
  enum WallSkin { WS_USUAL, WS_BLUESTONE, WS_BANDS, WS_RENDER };  // Lot::skin: what a wall is made of beyond the brick and stone of its style
  // The outline with its walls moved in by d, except where the same building goes on. Empty if there is no room for that.
  static Poly melSetBack(const Poly &p, const std::vector<uint8_t> &face, float d) {
    const size_t n = p.size();
    Poly o;
    for (size_t i = 0; i < n; i++) {  // the corner between the wall before and the wall after
      const size_t j = (i + n - 1) % n;
      const vec2 u = norm(p[i] - p[j]), v = norm(p[(i + 1) % n] - p[i]), a{u.y, -u.x}, b{v.y, -v.x};  // a, b: into the house
      const float da = face[j] == FC_INNER ? 0 : d, db = face[i] == FC_INNER ? 0 : d, D = u.x * v.y - u.y * v.x;
      if (fabsf(D) < .05f) {
        if (da != db || dot(u, v) < 0) return {};
        o.push_back(p[i] + a * da);
        continue;
      }
      const vec2 A = p[i] + a * da, B = p[i] + b * db, w = B - A;
      o.push_back(A + u * ((w.x * v.y - w.y * v.x) / D));
    }
    for (size_t i = 0; i < n; i++) {
      const vec2 was = p[(i + 1) % n] - p[i], now = o[(i + 1) % n] - o[i];
      if (dot(was, now) <= 0 || (len(was) > 4 && len(now) < 3.5f)) return {};
    }
    return fabsf(polyArea(o)) > fabsf(polyArea(p)) * .42f ? o : Poly();
  }
  // Called when the lot is planned: splits its one tier into podium and tower.
  static void melPodium(Lot &l, int b) {
    if (l.H < 48 || l.floors < 9 || fabsf(polyArea(l.p)) < 300) return;
    Rng r(b * 389 + 21);
    if (!r.chance(.75f)) return;
    Tier &base = l.tier[0], top = base;
    top.p = melSetBack(l.p, l.face, r.r(2.4f, 4));
    if (top.p.empty()) top.p = melSetBack(l.p, l.face, 1.6f);
    if (top.p.empty()) return;
    top.y0 = base.y1 = l.G + (2 + r.i(4)) * l.F + .15f;
    l.tier.push_back(top);
  }
  static Lot melLot(const MapHouse &h) {
    Lot o;
    Rng r(h.b * 37 + 5);
    auto pick = [&](std::initializer_list<unsigned> l) { return *(l.begin() + r.i((int)l.size())); };
    int fronts = 0;
    o.main = false;
    vec2 was{0, 0};
    for (size_t i = 0; i < h.corner.size(); i++) {
      const MapCorner &c = h.corner[i], &e = h.corner[(i + 1) % h.corner.size()];
      const vec2 d = norm(vec2{e.x - c.x, e.z - c.z});
      o.p.push_back({c.x, c.z});
      o.face.push_back(c.face);
      if (c.face != FC_STREET && c.face != FC_AVENUE) continue;
      o.main |= c.face == FC_AVENUE;
      if (!fronts || dot(d, was) < .9f) fronts++;
      was = d;
    }
    o.corner = fronts > 1;
    o.seed = r.i(60);
    o.G = 4.3f;
    o.F = 3.4f;
    o.mat = M_FACADE;
    // the model is full of white houses; the city is stone, render and pale brick
    const unsigned as = h.wall == 0xd6d2c6   ? pick({0xd6d2c6, 0xb8ac94, 0xa8a498, 0xc4a888, 0x9c8c78, 0xb87a5c})
                        : h.wall == 0xd2c49e ? pick({0xd2c49e, 0xbca67c, 0xa88e6c, 0xb0a48c})
                                             : h.wall & 0xffffff;
    const bool painted = h.wall & MapHouse::PAINTED;
    const float shade = r.r(.86f, 1.06f);
    const vec3 w = rgb(as) * (painted ? 1 : shade);
    auto hex = [](vec3 c) {  // back to what rgb() took apart: neither of them bends the brightness
      auto b = [](float v) { return (unsigned)clampf(v * 255 + .5f, 0, 255); };
      return b(c.x) << 16 | b(c.y) << 8 | b(c.z);
    };
    o.wall = hex(w);
    o.trim = pick({0xc8b8a0, 0xa89c88, 0xd8ccb4, 0xb8ac98});
    const bool brick = w.x > w.z * 1.7f;  // brick and clay colours
    const float k = r.f();
    if (h.glass > 24 || (h.h > 42 && h.glass > 9 && k < .7f)) {
      o.use = US_SLAB;
      o.mat = M_CURTAIN;
      o.G = 6;
      o.F = 3.9f;
      o.style = h.tint;
      o.trim = 0xa8a8a4;
    } else if (h.h > 42) {
      o.use = k < .7f || !o.main ? US_OFFICE : US_POSTWAR;  // no canopies out to the kerb in the little streets
      o.style = brick ? 7 : k < .35f ? 3 : k < .7f ? 4 : 2;
      o.G = 5.4f;
    } else if (h.h > 21) {
      o.use = brick || k < .4f ? US_LOFT : k < .55f && o.main ? US_HOTEL : US_OFFICE;
      o.style = o.use == US_LOFT ? 6 : brick ? 7 : k < .75f ? 1 : 3;
      o.G = 5;
    } else if (h.h > 7.5f) {
      o.use = US_TENEMENT;
      o.style = k < .5f ? 7 : 0;
      if (k > .6f) o.trim = pick({0x4a3a34, 0x2f5a4a, 0x6a2a24, 0xd8ccb4});
    } else {
      o.use = US_RETAIL;
      o.style = 5;
    }
    // The city of the gold rush: bluestone, red brick with cream courses, and render painted in every colour. The small houses, and part of the larger ones.
    Rng s(h.b * 53 + 11);
    const bool small = o.use == US_TENEMENT, large = (o.use == US_LOFT || o.use == US_OFFICE) && h.h <= 42;
    if ((small || large) && !painted) {
      const bool dark = !brick && w.x + w.y + w.z < 1.5f;
      const float q = s.f(), red = small ? .24f : .14f, blue = red + (small ? .1f : .05f), paint = blue + (small ? .38f : .24f);
      auto choose = [&](std::initializer_list<unsigned> l) { return hex(rgb(*(l.begin() + s.i((int)l.size()))) * s.r(.92f, 1.06f)); };
      if (brick ? q < .55f : !dark && q < red) {
        o.skin = q < (brick ? .55f : red * .7f) ? WS_BANDS : WS_USUAL;
        if (!brick) o.wall = choose({0x8a4634, 0x7c3c2e, 0x94503a, 0xa06a4c});
        o.trim = choose({0xe0d0a8, 0xd8ccb4, 0xcbb890});
      } else if (!brick && (dark ? q < .8f : q < blue)) {
        o.skin = WS_BLUESTONE;
        o.wall = choose({0x5e6468, 0x686c6e, 0x6e6e6a});
        o.trim = choose({0xc8b8a0, 0xa8a69c, 0xd8ccb4});
      } else if (!brick && !dark && q < paint) {
        o.skin = WS_RENDER;
        o.wall = choose({0xe2d8c0, 0xd8bf88, 0xc89c78, 0xb4c0ac, 0xd4ada0, 0xa4b2bc, 0xe8e2d4, 0xc4b498});
        o.trim = choose({0xf0ebe0, 0xe4dac4, 0xf4f0e8});
      }
      if (o.use == US_OFFICE && (o.skin || o.wall != hex(w))) o.style = 7;
    }
    o.floors = o.use == US_RETAIL ? 0 : std::max(1, (int)roundf((h.h - o.G) / o.F));
    o.H = o.floors ? o.G + o.floors * o.F + .15f : std::max(h.h, o.G + .6f);
    Tier t;
    t.p = o.p;
    t.face = o.face;
    t.y0 = 0;
    t.y1 = o.H;
    o.tier.push_back(t);
    melPodium(o, h.b);
    return o;
  }
