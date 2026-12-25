  // ---- the ordinary buildings of Melbourne as lots: outline and walls from the model, the look from the number of the building ----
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
                                             : h.wall;
    const vec3 w = rgb(as) * r.r(.86f, 1.06f);
    auto hex = [](vec3 c) {
      auto b = [](float v) { return (unsigned)clampf(powf(std::max(v, 0.f), 1 / 2.2f) * 255 + .5f, 0, 255); };
      return b(c.x) << 16 | b(c.y) << 8 | b(c.z);
    };
    o.wall = hex(w);
    o.trim = pick({0xc8b8a0, 0xa89c88, 0xd8ccb4, 0xb8ac98});
    const bool brick = w.x > w.z * 1.7f && w.x < .5f;  // brick and clay colours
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
    o.floors = o.use == US_RETAIL ? 0 : std::max(1, (int)roundf((h.h - o.G) / o.F));
    o.H = o.floors ? o.G + o.floors * o.F + .15f : std::max(h.h, o.G + .6f);
    Tier t;
    t.p = o.p;
    t.face = o.face;
    t.y0 = 0;
    t.y1 = o.H;
    o.tier.push_back(t);
    return o;
  }
