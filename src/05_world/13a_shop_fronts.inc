  // ---- shapes of shop fronts: what stands between the pavement and the floor above, for shops of every trade ----
  // The shape follows from the lot, the trade, the width and the seed alone, so that near and far agree. All of them keep the shop window, M_SHOPWIN,
  // and the painted sign; in Melbourne everything has to stay below the verandahs, 3.95 m.
  enum ShopShape {
    SP_USUAL,   // stone piers, sign box, door in a recess: the rest of shopLite
    SP_GLASS,   // modern: glass from the floor to a slim sign, all in one plane
    SP_TIMBER,  // old: panels, posts, small panes over the window, a cornice
    SP_OPEN,    // no window at all: crates of fruit out on the pavement under an awning
    SP_PUB,     // dark panelling, high sills, double doors, lanterns and flower boxes
    SP_HATCH,   // a tiled wall with a counter to the street
    SP_TALL,    // iron columns and glass over two levels, in high ground floors
    SP_RAISED,  // up a few steps, over a half basement
    SP_EMPTY,   // closed down: papered windows, faded sign
    SP_N
  };
  static int shopShape(const Lot &l, char trade, float w, int seed) {
    auto is = [&](const char *t) { return strchr(t, trade) != nullptr; };
    const bool old = l.use == US_TENEMENT || l.use == US_BROWNSTONE,
               modern = l.use == US_OFFICE || l.use == US_SLAB || l.use == US_HOTEL || l.use == US_POSTWAR || l.mat == M_CURTAIN;
    float c[SP_N] = {};
    c[SP_USUAL] = 3;
    c[SP_GLASS] = (modern ? 4 : old ? .4f : 1.2f) * (is("qychxeno") ? 1 : is("bgl") ? 0 : .4f);
    c[SP_TIMBER] = w > 11 ? 0 : (old || l.use == US_PREWAR ? 2.6f : l.use == US_RETAIL ? 1.6f : .4f) * (is("rhjcqxtlmy") ? 1 : is("bg") ? 0 : .4f);
    c[SP_OPEN] = is("g") ? 12 : is("sd") ? 1.2f : 0;
    c[SP_PUB] = is("b") ? 8 : 0;
    c[SP_HATCH] = w > 6.6f ? 0 : is("p") ? 5 : is("yd") ? 2 : 0;
    c[SP_TALL] = l.G > 4.9f && !melbourne() && is("fcqyrxehv") ? (l.use == US_LOFT ? 5 : 2.5f) : 0;
    c[SP_RAISED] = old && !melbourne() && w > 4 && w < 9 && is("hjnlmcrbto") ? 1.8f : 0;
    c[SP_EMPTY] = .3f;
    float sum = 0;
    for (float q : c) sum += q;
    Rng r(seed * 7 + 3);
    float at = r.f() * sum;
    for (int i = 0; i < SP_N; i++)
      if ((at -= c[i]) < 0) return i;
    return SP_USUAL;
  }

  struct Shopfront {
    float x0, w, G;
    int k;       // which sign
    float u, a;  // what the window shows: u is its place in M_SHOPWIN at x = a
    unsigned trim;
    int seed;
    float mid() const { return x0 + w * .5f; }
  };
  // The room behind the window. floor: where that room begins.
  static void shopPane(MB &m, const Shopfront &f, float p, float q, float y0, float y1, float z, float floor = 0) {
    if (q - p < .05f) return;
    m.st = S(0xffffff, M_SHOPWIN, .1f);
    m.quadUV({p, y0, z}, {q, y0, z}, {q, y1, z}, {p, y1, z}, {f.u + p - f.a, y0 - floor, f.u + q - f.a, y1 - floor});
  }
  // The name, no wider than its board and not stretched.
  static void shopName(MB &m, const Shopfront &f, float y, float h, float z, float shade = .82f) {
    const float sw = std::min(f.w - .5f, h * 8), c = f.mid();
    m.st = S({shade, shade, shade}, M_SIGN, .5f, .05f, 1);
    m.quadUV({c - sw * .5f, y, z}, {c + sw * .5f, y, z}, {c + sw * .5f, y + sw / 8, z}, {c - sw * .5f, y + sw / 8, z}, tFascia[f.k]);
  }
  // A glass door d behind the front, with the walls, floor and ceiling of its recess.
  static void shopDoor(MB &m, const Shopfront &f, float x, float dw, float y0, float top, float d, const Finish &side, const Finish &frame) {
    shopPane(m, f, x + .1f, x + dw - .1f, y0 + .15f, top, -d, y0);
    m.st = S(0x1c1f20, M_PLAIN, .5f);
    m.quad({x, y0 + .012f, -.02f}, {x + dw, y0 + .012f, -.02f}, {x + dw, y0 + .012f, -d - .05f}, {x, y0 + .012f, -d - .05f});
    m.st = side;
    m.quad({x, y0, -.02f}, {x, y0, -d}, {x, top, -d}, {x, top, -.02f});
    m.quad({x + dw, y0, -d}, {x + dw, y0, -.02f}, {x + dw, top, -.02f}, {x + dw, top, -d});
    m.quad({x, top, -d - .03f}, {x + dw, top, -d - .03f}, {x + dw, top, -.02f}, {x, top, -.02f});
    m.st = frame;
    for (float q : {x + .06f, x + dw - .06f}) m.bbox({q - .05f, y0, -d - .03f}, {q + .05f, top, -d + .05f}, 16 | 12);
    m.bbox({x, y0, -d - .03f}, {x + dw, y0 + .15f, -d + .05f}, 19);
    m.bbox({x, y0 + 2.2f, -d - .03f}, {x + dw, y0 + 2.27f, -d + .05f}, 19);
    m.bbox({x + dw - .26f, y0 + .95f, -d + .05f}, {x + dw - .22f, y0 + 1.35f, -d + .1f}, 16);
  }
  // n equal panes with a bar at each end.
  static void shopBars(MB &m, float p, float q, float y0, float y1, float z, float t, float pitch) {
    const int n = std::max(1, (int)roundf((q - p) / pitch));
    for (int i = 0; i <= n; i++) {
      const float x = clampf(lerp(p, q, (float)i / n), p + t, q - t);
      m.bbox({x - t, y0, z - .06f}, {x + t, y1, z + .04f}, 28);
    }
  }
  static void lantern(MB &m, float x, float y) {
    m.st = S(0x1c1f20, M_METAL, .5f);
    m.bbox({x - .015f, y + .14f, 0}, {x + .015f, y + .17f, .24f}, 16);
    m.bbox({x - .08f, y + .10f, .14f}, {x + .08f, y + .14f, .30f});
    m.st = S(0xffcf8a, M_GLOW, .5f, .22f);
    m.bbox({x - .055f, y - .12f, .165f}, {x + .055f, y + .10f, .275f}, 8);
  }

  void shopGlass(MB &m, const Shopfront &f) {
    const Fascia &s = fascias()[f.k];
    const float a = f.x0 + .1f, b = f.x0 + f.w - .1f, top = 3.12f, st = 3.72f;
    shopPane(m, f, a, b, farView ? 0 : .1f, top, farView ? .02f : -.05f);
    shopName(m, f, top + .02f, .56f, farView ? .08f : .096f);
    if (farView) return;
    Rng r(f.seed + 1);
    const Finish steel = S(r.chance(.5f) ? 0x24272a : 0xa8acae, M_METAL, .3f, 0, .8f);
    m.st = S(rgb(s.bg) * .82f, M_PLAIN, .4f);
    m.bbox({f.x0, top, -.3f}, {f.x0 + f.w, st, .09f}, 16);
    m.st = S(f.trim, M_STONE, .5f, 0, .5f);
    flatWall(m, f.x0, f.x0 + f.w, st, f.G);
    m.st = steel;
    m.bbox({f.x0, 0, -.2f}, {f.x0 + f.w, .1f, 0}, 16 | 4);
    for (float q : {f.x0, b}) m.bbox({q, .1f, -.2f}, {q + .1f, top, .02f}, 28);
    const float dw = 1.7f, dx = r.chance(.5f) ? f.mid() - dw * .5f : r.chance(.5f) ? a + .5f : b - dw - .5f;
    auto bars = [&](float p, float q) {
      if (q - p > .4f) shopBars(m, p, q, .1f, top, -.05f, .018f, 1.7f);
    };
    bars(a, dx);
    bars(dx + dw, b);
    for (float q : {dx, dx + dw * .5f, dx + dw}) m.bbox({q - .025f, .1f, -.1f}, {q + .025f, 2.3f, .01f}, 28);
    m.bbox({dx, 2.3f, -.1f}, {dx + dw, 2.36f, .01f}, 16 | 3);
    for (float q : {-.09f, .09f}) m.cyl({dx + dw * .5f + q, .8f, .05f}, {dx + dw * .5f + q, 1.7f, .05f}, .016f, .016f, 5, false);
    for (int i = r.i(3); i < 2; i++) {
      const float q = r.r(a + .1f, b - .7f);
      if (q < dx - .6f || q > dx + dw) decal(m, {q, r.r(.9f, 1.6f), -.042f}, {.52f, 0, 0}, {0, .72f, 0}, tPosters[r.i(12)]);
    }
    if (r.chance(.5f)) {  // a line of light under the sign
      m.st = S(s.trim, M_GLOW, .5f, .14f);
      m.bbox({a, top - .035f, .02f}, {b, top, .06f}, 16 | 8 | 3);
    }
  }

  void shopTimber(MB &m, const Shopfront &f) {
    const Fascia &s = fascias()[f.k];
    const float a = f.x0 + .26f, b = f.x0 + f.w - .26f, sill = .68f, bar = 2.28f, top = 2.96f, st = 3.84f;
    static const unsigned paint[] = {0x1f3a2c, 0x4a1418, 0x1c2a44, 0x2a2622, 0x5a3a22, 0x6e7a6a, 0xc8bea4, 0x274a50};
    const Finish wood = S(paint[f.seed % 8], M_PAINT, .45f), deep = S(rgb(paint[f.seed % 8]) * .72f, M_PAINT, .5f);
    if (farView) {
      m.st = wood;
      flatWall(m, f.x0, f.x0 + f.w, 0, st + .08f, .02f);
      shopPane(m, f, a, b, sill, top, .04f);
      shopName(m, f, top + .04f, .8f, .1f);
      return;
    }
    Rng r(f.seed + 1);
    const float dw = 1.1f, dx = f.w > 5.2f || r.chance(.4f) ? f.mid() - dw * .5f : r.chance(.5f) ? a + .1f : b - dw - .1f;
    m.st = wood;
    m.bbox({f.x0, top, -.3f}, {f.x0 + f.w, st, .1f}, 16);
    for (float q : {f.x0, b}) {  // posts with a foot and a bracket under the cornice
      m.bbox({q, 0, -.3f}, {q + .26f, top, .12f}, 16 | 12);
      m.bbox({q - .0f, 0, .12f}, {q + .26f, .3f, .16f}, 16 | 4);
      m.bbox({q + .05f, top - .1f, .1f}, {q + .21f, st, .2f}, 16);
    }
    m.bbox({f.x0 - .04f, st, -.02f}, {f.x0 + f.w + .04f, st + .08f, .3f}, 16);
    m.st = S(f.trim, M_STONE, .8f, 0, .5f);
    flatWall(m, f.x0, f.x0 + f.w, st, f.G);
    shopName(m, f, top + .04f, .8f, .106f);
    auto window = [&](float p, float q) {
      if (q - p < .3f) return;
      shopPane(m, f, p, q, sill, top, -.1f);
      m.st = wood;
      m.bbox({p, 0, -.2f}, {q, sill, 0}, 16 | 4);
      m.bbox({p, sill, -.12f}, {q, sill + .06f, .07f}, 16);
      m.bbox({p, bar, -.14f}, {q, bar + .07f, .0f}, 16 | 3);
      shopBars(m, p, q, sill, bar, -.06f, .025f, 1.5f);
      shopBars(m, p, q, bar, top, -.06f, .014f, .36f);  // the small panes
      m.bbox({p, (bar + top) * .5f + .02f, -.12f}, {q, (bar + top) * .5f + .045f, -.02f}, 16 | 3);
      m.st = deep;
      const int n = std::max(1, (int)roundf((q - p) / .8f));
      for (int i = 0; i < n; i++) {
        const float e = (q - p) / n, x = p + e * i;
        m.quad({x + .1f, .14f, .004f}, {x + e - .1f, .14f, .004f}, {x + e - .1f, sill - .1f, .004f}, {x + .1f, sill - .1f, .004f});
      }
    };
    window(a, dx);
    window(dx + dw, b);
    shopDoor(m, f, dx, dw, 0, top, .75f, wood, wood);
    if (strchr("rbyp", s.trade)) decal(m, {dx > f.mid() ? dx - .6f : dx + dw + .1f, 1.1f, -.07f}, {.5f, 0, 0}, {0, .42f, 0}, tMenuBoard);
    for (float q : {f.x0 + .13f, b + .13f}) lantern(m, q, 2.45f);
  }

  void shopOpen(MB &m, const Shopfront &f) {
    const Fascia &s = fascias()[f.k];
    const float a = f.x0 + .22f, b = f.x0 + f.w - .22f, top = 2.75f, sg = 3.0f, st = 3.84f;
    const vec3 cloth = rgb(s.bg) * .9f;
    if (farView) {
      shopPane(m, f, a, b, 0, top, .02f);
      shopName(m, f, sg, .84f, .1f);
      m.st = S(cloth, M_CLOTH, .9f);
      m.quad({a, 2.4f, 1.5f}, {b, 2.4f, 1.5f}, {b, sg - .02f, .1f}, {a, sg - .02f, .1f});
      return;
    }
    Rng r(f.seed + 1);
    shopPane(m, f, a, b, 0, top, -.12f);  // no further in: a lobby round the corner may reach to just behind the wall
    m.st = S(f.trim, M_STONE, .8f, 0, .5f);
    for (float q : {f.x0, b}) m.bbox({q, 0, -.35f}, {q + .22f, sg, .06f}, 28);
    flatWall(m, f.x0, f.x0 + f.w, st, f.G);
    m.st = S(0x6a655c, M_STONE, .8f);
    m.quad({a, .012f, 0}, {b, .012f, 0}, {b, .012f, -.13f}, {a, .012f, -.13f});
    m.st = S(0x565b5e, M_METAL, .5f, 0, .3f);  // the rolled-up gate
    m.bbox({a, top, -.35f}, {b, sg, .08f}, 16 | 3);
    m.st = S(rgb(s.bg) * .82f, M_PLAIN, .55f);
    m.bbox({f.x0 + .05f, sg, -.3f}, {f.x0 + f.w - .05f, st, .15f}, 16);
    shopName(m, f, sg + .03f, .84f, .156f);
    const float d = 1.5f, y = 2.4f;
    const int n = std::max(4, (int)(f.w / .7f));
    for (int i = 0; i < n; i++) {
      const float p = lerp(a, b, (float)i / n), q = lerp(a, b, (i + 1.f) / n);
      m.st = S(i & 1 ? cloth : rgb(0xd8d2c4) * .9f, M_CLOTH, .9f);
      m.quad({p, y, d}, {q, y, d}, {q, sg - .02f, .1f}, {p, sg - .02f, .1f});
      m.quad({p, y - .16f, d}, {q, y - .16f, d}, {q, y, d}, {p, y, d});
    }
    m.st = S(0xa8acae, M_METAL, .35f, 0, .8f);
    for (float q : {a + .08f, b - .08f}) m.cyl({q, y - .02f, d - .02f}, {q, 2.75f, .02f}, .013f, .013f, 4, false);
    // two stands of crates, with a way in between them
    const float way = std::min(1.5f, (b - a) * .4f), dx = r.chance(.5f) ? f.mid() - way * .5f : r.chance(.5f) ? a + .1f : b - way - .1f;
    static const unsigned fruit[] = {0xc8261c, 0xe07a18, 0xe0b81e, 0x5a8a2a, 0x8aae3a, 0x6a2a4a, 0xb0502a, 0xd8c890};
    static const unsigned goods[] = {0x2a5a9a, 0xd0d0c8, 0xb02a24, 0xe0b81e, 0x2a2a2c, 0x3a7a4a};
    const bool grocer = s.trade == 'g' || s.trade == 'd';
    auto stand = [&](float p, float q) {
      if (q - p < .5f) return;
      const int k = std::min(4, std::max(1, (int)((q - p) / .7f)));
      const float e = (q - p) / k;
      for (int row = 0; row < 2; row++) {
        const float z0 = row ? .05f : .38f, z1 = z0 + .33f, h = row ? .92f : .62f;
        m.st = S(0x7a6040, M_WOOD, .8f);
        m.bbox({p, 0, z0}, {q, h, z1}, 16 | 4);
        for (int i = 0; i < k; i++) {
          const float x = p + e * i;
          m.st = S(0xb09468, M_WOOD, .85f);
          m.bbox({x + .02f, h, z1 - .03f}, {x + e - .02f, h + .1f, z1}, 4);
          m.st = S(rgb(grocer ? fruit[r.i(8)] : goods[r.i(6)]) * r.r(.8f, 1), M_PLAIN, .5f);
          if (grocer) {
            m.quad({x + .03f, h + .05f, z1 - .03f}, {x + e - .03f, h + .05f, z1 - .03f}, {x + e - .03f, h + .13f, z0}, {x + .03f, h + .13f, z0});
            for (int j = 0; j < 2; j++) m.ball({x + e * (.3f + .4f * j), h + .09f, z0 + r.r(.11f, .2f)}, {e * .2f, .07f, .11f}, 5, 2);
          } else
            m.bbox({x + .06f, h, z0 + .04f}, {x + e - .06f, h + r.r(.12f, .3f), z1 - .08f}, 4);
        }
      }
      hold(m, {p, 0, 0}, {q, .75f, .71f}, SF_WOOD);
    };
    stand(a + .05f, dx);
    stand(dx + way, b - .75f);  // room for a board on the pavement: CityPlan::furnish
    m.st = S(0xffe2b4, M_GLOW, .5f, .4f);
    for (float q : {.3f, .7f}) m.ball({lerp(a, b, q), 2.3f, .5f}, {.06f, .08f, .06f}, 6, 4);
  }

  void shopPub(MB &m, const Shopfront &f) {
    const float a = f.x0 + .3f, b = f.x0 + f.w - .3f, sill = 1.02f, top = 2.8f, st = 3.76f;
    static const unsigned paint[] = {0x14241c, 0x3a0e10, 0x141c30, 0x18181a, 0x3a2416, 0x5a1a14};
    const vec3 col = rgb(paint[f.seed % 6]);
    if (farView) {
      m.st = S(col, M_PAINT, .4f);
      flatWall(m, f.x0, f.x0 + f.w, 0, st, .02f);
      shopPane(m, f, a, b, sill, top, .04f);
      shopName(m, f, top + .06f, .84f, .1f);
      return;
    }
    Rng r(f.seed + 1);
    const Finish wood = S(col, M_PAINT, .35f), light = S(col * 1.7f + vec3{.01f, .01f, .01f}, M_PAINT, .35f), gold = S(0xb08a3a, M_METAL, .35f, 0, .8f);
    const float dw = 1.7f, dx = f.w > 6 ? f.mid() - dw * .5f : r.chance(.5f) ? a + .1f : b - dw - .1f;
    m.st = wood;
    m.bbox({f.x0, top, -.3f}, {f.x0 + f.w, st, .12f}, 16);
    m.st = gold;
    for (float y : {top + .015f, st - .035f}) m.bbox({f.x0 + .04f, y, .12f}, {f.x0 + f.w - .04f, y + .02f, .135f}, 16);
    m.st = S(f.trim, M_STONE, .8f, 0, .5f);
    flatWall(m, f.x0, f.x0 + f.w, st, f.G);
    shopName(m, f, top + .06f, .84f, .126f);
    auto post = [&](float x) {
      m.st = wood;
      m.bbox({x, 0, -.3f}, {x + .3f, top, .12f}, 28);
      m.st = light;
      m.quad({x + .07f, .3f, .124f}, {x + .23f, .3f, .124f}, {x + .23f, top - .3f, .124f}, {x + .07f, top - .3f, .124f});
      lantern(m, x + .15f, 2.3f);
    };
    auto window = [&](float p, float q) {
      if (q - p < .35f) return;
      const int n = std::max(1, (int)roundf((q - p) / 1.5f));
      const float e = (q - p) / n;
      shopPane(m, f, p, q, sill, top, -.1f);
      m.st = wood;
      m.bbox({p, 0, -.2f}, {q, sill, .03f}, 16 | 4);
      m.bbox({p, sill, -.12f}, {q, sill + .06f, .1f}, 16);
      m.bbox({p, 2.2f, -.14f}, {q, 2.26f, .0f}, 16 | 3);
      shopBars(m, p, q, sill, top, -.06f, .04f, 1.5f);
      m.st = gold;
      m.bbox({p, 1.62f, -.08f}, {q, 1.64f, -.06f}, 16 | 3);  // the rail of a half curtain
      m.st = S(col * .6f + vec3{.10f, .03f, .02f}, M_CLOTH, .9f);
      flatWall(m, p, q, sill + .06f, 1.62f, -.085f);
      for (int i = 0; i < n; i++) {
        const float x = p + e * i;
        m.st = light;
        m.quad({x + .12f, .2f, .034f}, {x + e - .12f, .2f, .034f}, {x + e - .12f, sill - .15f, .034f}, {x + .12f, sill - .15f, .034f});
      }
      if (f.seed & 1) {
        m.st = S(0x2a2420, M_WOOD, .8f);
        m.bbox({p + .1f, sill - .14f, .03f}, {q - .1f, sill + .08f, .24f}, 16);
        foliage(m, {(p + q) * .5f, sill + .16f, .15f}, {(q - p) * .46f, .1f, .09f}, (int)((q - p) * 6), r, .1f, .45f);
      }
    };
    post(f.x0);
    post(b);
    window(a, dx);
    window(dx + dw, b);
    m.st = wood;  // double doors, a little way in, with glass in the upper half and a light over them
    m.quad({dx, 0, 0}, {dx, 0, -.3f}, {dx, top, -.3f}, {dx, top, 0});
    m.quad({dx + dw, 0, -.3f}, {dx + dw, 0, 0}, {dx + dw, top, 0}, {dx + dw, top, -.3f});
    m.bbox({dx, 2.2f, -.34f}, {dx + dw, 2.28f, -.24f}, 16 | 3);
    flatWall(m, dx, dx + dw, 0, 1.0f, -.29f);
    shopPane(m, f, dx, dx + dw, 1.0f, 2.2f, -.3f);
    for (float q : {dx + .05f, dx + dw * .5f, dx + dw - .05f}) {
      m.st = wood;
      m.bbox({q - .07f, 0, -.34f}, {q + .07f, 2.2f, -.26f}, 28);
    }
    m.st = S(0xffc880, M_GLOW, .5f, .12f);
    flatWall(m, dx, dx + dw, 2.28f, top, -.29f);
    m.st = gold;
    for (float q : {-.13f, .13f}) m.bbox({dx + dw * .5f + q - .02f, .9f, -.26f}, {dx + dw * .5f + q + .02f, 1.25f, -.22f}, 16);
  }

  void shopHatch(MB &m, const Shopfront &f) {
    const Fascia &s = fascias()[f.k];
    const float a = f.x0 + .3f, b = f.x0 + f.w - .3f, sg = 3.0f, st = 3.84f, y0 = 1.06f, y1 = 2.35f, dw = 1.0f;
    static const unsigned tile[] = {0xd8d4c6, 0xb8c8c0, 0xc8b898, 0x8a2a20, 0x2a4a5a, 0xd0a83a};
    const Finish wall = S(tile[f.seed % 6], M_STONE, .3f, 0, .5f);
    const bool door = b - a > 3.2f, left = f.seed & 1;
    const float p = door && left ? a + dw + .5f : a, q = door && !left ? b - dw - .5f : b;
    m.st = wall;
    if (farView) {
      flatWall(m, f.x0, f.x0 + f.w, 0, sg, .02f);
      shopPane(m, f, p, q, y0, y1, .04f);
      shopName(m, f, sg, .84f, .1f);
      return;
    }
    flatWall(m, f.x0, p, 0, sg);
    flatWall(m, q, f.x0 + f.w, 0, sg);
    flatWall(m, p, q, 0, y0);
    flatWall(m, p, q, y1, sg);
    m.quad({p, y0, 0}, {p, y0, -.12f}, {p, y1, -.12f}, {p, y1, 0});
    m.quad({q, y0, -.12f}, {q, y0, 0}, {q, y1, 0}, {q, y1, -.12f});
    m.quad({p, y1, -.12f}, {q, y1, -.12f}, {q, y1, 0}, {p, y1, 0});
    shopPane(m, f, p, q, y0, y1, -.12f);
    const Finish met = S(0xa8acae, M_METAL, .3f, 0, .8f);
    m.st = met;
    m.bbox({p - .08f, y0 - .06f, -.12f}, {q + .08f, y0, .36f}, 16);  // the counter
    for (float x : {p + .2f, q - .2f}) m.bbox({x - .02f, y0 - .34f, 0}, {x + .02f, y0 - .06f, .28f}, 16);
    hold(m, {p - .08f, y0 - .06f, 0}, {q + .08f, y0, .36f}, SF_METAL);
    m.st = S(rgb(s.trade == 'p' ? 0xb0281e : s.bg) * .9f, M_PAINT, .5f);  // the shutter, propped open
    m.quad({p - .05f, y1 + .06f, .95f}, {q + .05f, y1 + .06f, .95f}, {q + .05f, y1 + .34f, .02f}, {p - .05f, y1 + .34f, .02f});
    m.quad({p - .05f, y1 + .33f, .02f}, {q + .05f, y1 + .33f, .02f}, {q + .05f, y1 + .05f, .95f}, {p - .05f, y1 + .05f, .95f});
    m.st = met;
    for (float x : {p, q}) m.cyl({x, y1 - .4f, .02f}, {x, y1 + .06f, .9f}, .012f, .012f, 4, false);
    m.st = S(0xffe2b4, M_GLOW, .5f, .3f);
    m.bbox({p + .1f, y1 - .05f, -.1f}, {q - .1f, y1 - .01f, -.04f}, 8);
    m.st = S(rgb(s.bg) * .82f, M_PLAIN, .55f);
    m.bbox({f.x0 + .05f, sg, -.1f}, {f.x0 + f.w - .05f, st, .15f}, 16);
    shopName(m, f, sg + .03f, .84f, .156f);
    m.st = S(f.trim, M_STONE, .8f, 0, .5f);
    flatWall(m, f.x0, f.x0 + f.w, st, f.G);
    if (door) steelDoor(m, left ? a + .1f : b - dw - .1f, 0);
    Rng r(f.seed + 1);
    for (float x = p + .1f; x + .5f < q; x += .62f)
      if (r.chance(.6f)) decal(m, {x, .28f, .006f}, {.5f, 0, 0}, {0, .5f, 0}, r.chance(.5f) ? tMenuBoard : tPosters[r.i(12)]);
  }

  void shopTall(MB &m, const Shopfront &f) {
    const Fascia &s = fascias()[f.k];
    const float a = f.x0 + .2f, b = f.x0 + f.w - .2f, mid = 2.95f, up = 3.22f, sh = .8f, top = f.G - sh - .1f, st = f.G - .1f;
    const float z = farView ? .02f : -.12f;
    shopPane(m, f, a, b, farView ? 0 : .5f, mid, z);
    shopPane(m, f, a, b, up, top, z, up - .9f);  // the upper level has a room of its own; from the street one sees its upper part
    shopName(m, f, top + .02f, sh, farView ? .1f : .146f);
    if (farView) return;
    Rng r(f.seed + 1);
    static const unsigned paint[] = {0x24282a, 0x2c4038, 0x8a8478, 0x4a2a24, 0x34404c};
    const Finish iron = S(paint[f.seed % 5], M_PAINT, .45f), deep = S(rgb(paint[f.seed % 5]) * .7f, M_PAINT, .5f);
    const int n = std::max(1, (int)roundf((b - a) / 2.6f)), at = r.i(n);
    const float e = (b - a) / n, dw = 1.1f, dx = a + e * (at + .5f) - dw * .5f;
    m.st = S(rgb(s.bg) * .82f, M_PLAIN, .5f);
    m.bbox({f.x0, top, -.3f}, {f.x0 + f.w, st, .14f}, 16);
    m.st = iron;
    flatWall(m, f.x0, f.x0 + f.w, st, f.G);
    m.bbox({f.x0, mid, -.2f}, {f.x0 + f.w, up, .03f}, 16 | 3);
    m.st = deep;
    for (int i = 0; i < n; i++) m.quad({a + e * i + .2f, mid + .06f, .034f}, {a + e * (i + 1) - .2f, mid + .06f, .034f}, {a + e * (i + 1) - .2f, up - .06f, .034f}, {a + e * i + .2f, up - .06f, .034f});
    m.st = iron;
    for (int i = 0; i <= n; i++) {  // columns with foot and capital
      const float x = clampf(a + e * i, f.x0 + .11f, f.x0 + f.w - .11f);
      m.cyl({x, .25f, .0f}, {x, top - .16f, .0f}, .09f, .075f, 8, false);
      m.bbox({x - .11f, 0, -.12f}, {x + .11f, .25f, .11f}, 16 | 4);
      m.bbox({x - .11f, top - .16f, -.12f}, {x + .11f, top, .12f}, 16);
    }
    for (float q : {f.x0, b}) m.bbox({q, 0, -.2f}, {q + .2f, top, -.02f}, 28);
    shopBars(m, a, b, up, top, -.08f, .02f, e / 2);
    auto base = [&](float p, float q) {
      if (q - p < .05f) return;
      m.st = iron;
      m.bbox({p, 0, -.2f}, {q, .5f, -.03f}, 16 | 4);
    };
    base(a, dx);
    base(dx + dw, b);
    m.st = iron;  // the door stands in the plane of the glass
    for (float q : {dx, dx + dw}) m.bbox({q - .05f, 0, -.16f}, {q + .05f, mid, -.03f}, 28);
    m.bbox({dx, 2.2f, -.16f}, {dx + dw, 2.27f, -.03f}, 16 | 3);
    m.bbox({dx, 0, -.16f}, {dx + dw, .16f, -.03f}, 16 | 7);
    shopPane(m, f, dx, dx + dw, .1f, .5f, -.12f);
    m.st = S(0xb8a060, M_METAL, .3f, 0, .8f);
    m.bbox({dx + dw - .2f, .95f, -.12f}, {dx + dw - .16f, 1.35f, -.06f}, 16);
    if (r.chance(.4f)) decal(m, {a + e * ((at + 1) % n) + .4f, 2.0f, -.105f}, {1.2f, 0, 0}, {0, .46f, 0}, tNeon[r.i(2) ? 8 : 11], .30f);
  }

  void shopRaised(MB &m, const Shopfront &f) {
    const Fascia &s = fascias()[f.k];
    const float a = f.x0 + .28f, b = f.x0 + f.w - .28f, fl = .95f, sill = fl + .4f, top = 3.05f, sg = 3.12f, st = 3.92f;
    if (farView) {
      shopPane(m, f, a, b, sill, top, .02f, fl);
      shopName(m, f, sg, .8f, .1f);
      return;
    }
    Rng r(f.seed + 1);
    const float dw = 1.1f, dx = a + .1f;  // the steps are on the left: near the right end CityPlan::furnish may put a board on the pavement
    const Finish stone = S(f.trim, M_STONE, .8f, 0, .5f), iron = S(0x1d2322, M_METAL, .6f), wood = S(rgb(s.trim) * .5f, M_PAINT, .5f);
    m.st = stone;
    for (float q : {f.x0, b}) m.bbox({q, 0, -.3f}, {q + .28f, sg, .08f}, 28);
    flatWall(m, f.x0, f.x0 + f.w, st, f.G);
    m.st = S(rgb(s.bg) * .82f, M_PLAIN, .55f);
    m.bbox({f.x0 + .05f, sg, -.3f}, {f.x0 + f.w - .05f, st, .15f}, 16);
    shopName(m, f, sg + .01f, .8f, .156f);
    m.st = S(0x1c1f20, M_PLAIN, .5f);
    m.bbox({a, top, -.2f}, {b, sg, .02f}, 16 | 8 | 3);
    const float p = dx + dw, q = b;
    shopPane(m, f, p, q, sill, top, -.12f, fl);
    m.st = stone;
    m.bbox({p, .86f, -.2f}, {q, sill, 0}, 16);
    m.bbox({p, sill, -.12f}, {q, sill + .06f, .1f}, 16);
    flatWall(m, p, q, 0, .12f);
    m.st = wood;
    shopBars(m, p, q, sill, top, -.08f, .03f, 1.4f);
    // the half basement: low windows behind bars, lit now and then
    m.st = S(0xffffff, M_WINDOW, .1f);
    const float u = r.i(60) * 3.1f + .8f;
    m.quadUV({p, .12f, -.06f}, {q, .12f, -.06f}, {q, .86f, -.06f}, {p, .86f, -.06f}, {u, 1.2f, u + q - p, 1.94f});
    m.st = iron;
    for (float x = p + .12f; x < q; x += .16f) m.bbox({x - .01f, .12f, -.02f}, {x + .01f, .86f, .0f}, 28);
    m.st = stone;
    m.bbox({(p + q) * .5f - .1f, .12f, -.1f}, {(p + q) * .5f + .1f, .86f, .0f}, 28);
    shopDoor(m, f, dx, dw, fl, top, .55f, stone, wood);
    m.st = S(0x9a948a, M_STONE, .8f);
    const int n = 5;
    for (int i = 0; i < n; i++) {
      const float h = fl * (n - i) / n, z0 = i ? .24f * i : -.02f, z1 = .24f * (i + 1);
      m.bbox({dx - .12f, 0, z0}, {dx + dw + .12f, h, z1}, 16 | 4);
      hold(m, {dx - .12f, 0, z0}, {dx + dw + .12f, h, z1}, SF_CONCRETE, false);
    }
    m.st = iron;
    for (float x : {dx - .08f, dx + dw + .08f}) {
      m.cyl({x, fl + .85f, .06f}, {x, .19f + .85f, 1.1f}, .02f, .02f, 5, false);
      for (float t : {.0f, .33f, .66f, 1.f}) m.cyl({x, lerp(fl, .19f, t) - .02f, lerp(.06f, 1.1f, t)}, {x, lerp(fl, .19f, t) + .86f, lerp(.06f, 1.1f, t)}, .012f, .012f, 4, false);
    }
  }

  void shopEmpty(MB &m, const Shopfront &f) {
    const float a = f.x0 + .28f, b = f.x0 + f.w - .28f, bh = .55f, gt = 2.85f, sg = 3.0f, st = 3.84f, dw = 1.1f;
    Rng r(f.seed + 1);
    static const unsigned paper[] = {0x8a7452, 0x9a9484, 0x6e6a60, 0xa8a496};
    const unsigned pc = paper[r.i(4)];
    if (farView) {
      m.st = S(pc, M_PLAIN, .6f);
      flatWall(m, a, b, 0, gt, .02f);
      shopName(m, f, sg, .84f, .1f, .34f);
      return;
    }
    const float dx = r.chance(.5f) ? a + .1f : b - dw - .1f;
    m.st = S(f.trim, M_STONE, .85f, 0, .5f);
    for (float q : {f.x0, b}) m.bbox({q, 0, -.3f}, {q + .28f, sg, .08f}, 28);
    flatWall(m, f.x0, f.x0 + f.w, st, f.G);
    m.st = S(0x5a564e, M_PLAIN, .8f);
    m.bbox({f.x0 + .05f, sg, -.3f}, {f.x0 + f.w - .05f, st, .12f}, 16);
    shopName(m, f, sg + .03f, .84f, .126f, .34f);
    const float p = dx > f.mid() ? a : dx + dw, q = dx > f.mid() ? dx : b;
    m.st = S(0x3a3c3c, M_PLAIN, .6f);
    m.bbox({a, gt, -.2f}, {b, sg, .02f}, 16 | 8 | 3);
    m.bbox({p, 0, -.2f}, {q, bh, -.02f}, 16 | 4);
    const int n = std::max(2, (int)((q - p) / .75f));  // sheets of paper, not quite straight, behind the glass
    for (int i = 0; i < n; i++) {
      const float x0 = lerp(p, q, (float)i / n), x1 = lerp(p, q, (i + 1.f) / n), d = r.r(-.05f, .05f);
      m.st = S(rgb(pc) * r.r(.78f, 1.05f), M_PLAIN, .16f);
      m.quad({x0, bh, -.12f}, {x1, bh, -.12f}, {x1, gt, -.12f}, {x0, gt, -.12f});
      m.st = S(rgb(pc) * .6f, M_PLAIN, .3f);
      m.quad({x1 - .012f + d, bh, -.115f}, {x1 + .012f + d, bh, -.115f}, {x1 + .012f, gt, -.115f}, {x1 - .012f, gt, -.115f});
    }
    m.st = S(0x7a7e80, M_METAL, .5f, 0, .5f);
    shopBars(m, p, q, bh, gt, -.09f, .03f, 1.9f);
    m.st = S(0xb08a5a, M_PLY, .8f);  // the door is boarded up
    m.bbox({dx, 0, -.2f}, {dx + dw, gt, -.05f}, 16 | 12);
    if (r.chance(.6f)) gateTags(m, dx, .1f, dw, 2.0f, -.044f, r.i(8));
    for (int i = 0, k = 2 + r.i(4); i < k; i++) {
      const float x = r.r(p, std::max(p + .01f, q - .55f));
      decal(m, {x, r.r(bh + .1f, 1.7f), -.10f + i * .002f}, {.52f, 0, 0}, {0, .72f, 0}, tPosters[r.i(12)]);
    }
  }

  void shapedShop(MB &m, int shape, const Shopfront &f) {
    switch (shape) {
      case SP_GLASS:
        shopGlass(m, f);
        break;
      case SP_TIMBER:
        shopTimber(m, f);
        break;
      case SP_OPEN:
        shopOpen(m, f);
        break;
      case SP_PUB:
        shopPub(m, f);
        break;
      case SP_HATCH:
        shopHatch(m, f);
        break;
      case SP_TALL:
        shopTall(m, f);
        break;
      case SP_RAISED:
        shopRaised(m, f);
        break;
      case SP_EMPTY:
        shopEmpty(m, f);
        break;
    }
  }
