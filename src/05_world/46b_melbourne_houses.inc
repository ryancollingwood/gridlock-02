  // ---- the ordinary buildings of Melbourne ----
  // The converter finds them in the model and lists them in MEL_HOUSE. They are put up with the same shop fronts, windows and roofs as New York, under
  // names and in colours of their own, with verandahs over the footway.
  static const std::vector<Fascia> &melFascias() {
    static const std::vector<Fascia> f = {{'d', "SWANSTON MILK BAR", "PIES * LOLLIES * COLD DRINKS", 0x1f3f9a, 0xffffff, 0xf5c518, 0, 0},
                                          {'d', "NICK'S SANDWICHES", "ROLLS * FOCACCIA * MILKSHAKES", 0xf5c518, 0xb3141b, 0x0d5c36, 0, 0},
                                          {'d', "CONVENIENCE 24", "PHONE CARDS * ICE * PAPERS", 0x0d5c36, 0xffffff, 0xf5c518, 1, 2},
                                          {'d', "THE GOLDEN PIE", "PIES * PASTIES * SAUSAGE ROLLS", 0xc21d1d, 0xffe04a, 0xffffff, 3, 0},
                                          {'p', "PAPA GINO'S", "PIZZA * PASTA * BYO", 0x1a7a3c, 0xffffff, 0xc21d1d, 4, 3},
                                          {'p', "LA PORCHETTINA", "WOOD FIRED PIZZA", 0xf4f0e4, 0xc21d1d, 0x1a7a3c, 4, 0},
                                          {'r', "JADE PAVILION", "YUM CHA DAILY 11 TILL 3", 0xb3141b, 0xf5c518, 0xf5c518, 5, 0},
                                          {'r', "SUPPER HOUSE", "CONGEE * NOODLES * OPEN LATE", 0x8a1a1a, 0xffe9a8, 0xf5c518, 5, 5},
                                          {'r', "STALACTITE TAVERNA", "SOUVLAKI * ALL NIGHT", 0x1f5fae, 0xffffff, 0xffffff, 3, 3},
                                          {'r', "PHO SAIGON 8", "NOODLE SOUP * RICE PAPER ROLLS", 0x1a5a4a, 0xffe9a8, 0xd8301f, 1, 5},
                                          {'r', "TRATTORIA BIANCA", "PASTA * VINO * SINCE 1954", 0x14301f, 0xe8d8a0, 0xc8a050, 5, 5},
                                          {'r', "LAKSA KING OF RUSSELL ST", "MALAYSIAN HAWKER FOOD", 0xf28a30, 0x3a1c10, 0xffffff, 0, 2},
                                          {'r', "OUTBACK CHARCOAL GRILL", "STEAK * PARMA * POTS $2", 0x3a1c10, 0xf5a21c, 0xd8301f, 0, 1},
                                          {'b', "THE YOUNG & JOLLY", "HOTEL  EST. 1861", 0x16223a, 0xe8d8a0, 0xa8481f, 5, 5},
                                          {'b', "DUCKBOARD HOUSE BAR", "BASEMENT * BANDS * LATE", 0x1a0c10, 0xff4a4a, 0xff4a4a, 1, 1},
                                          {'b', "THE TRAM STOP HOTEL", "BISTRO * POKIES * COUNTER MEALS", 0x0f3a22, 0xf5c518, 0xf5c518, 5, 0},
                                          {'b', "BEER GARDEN 3000", "POTS * JUGS * FOOTY ON THE BIG SCREEN", 0x1c1c22, 0xffe04a, 0xd8301f, 0, 2},
                                          {'y', "DEGRAVES ESPRESSO", "FLAT WHITE * TOAST * CAKES", 0x141414, 0xf4ead0, 0xf28a30, 2, 4},
                                          {'y', "CAFE PELLEGRINO", "ESPRESSO BAR", 0x5a1420, 0xf0e2c0, 0xc8a050, 5, 5},
                                          {'y', "LANEWAY ROASTERS", "COFFEE * MUFFINS * FOCACCIA", 0x3a2418, 0xf0dcb0, 0x7ab040, 3, 4},
                                          {'y', "HOPE TEA ROOMS", "SCONES * SLICES * SINCE 1892", 0xd8e4d0, 0x1a4a3a, 0xc8a050, 5, 5},
                                          {'y', "SUSHI ROLL-UP", "HAND ROLLS $1.80 * MISO", 0xf4f0e4, 0xd8301f, 0x141414, 2, 0},
                                          {'g', "ASIAN GROCER", "RICE * SAUCES * FROZEN DUMPLINGS", 0xd8301f, 0xffe04a, 0xffe04a, 0, 2},
                                          {'g', "CITY GREENGROCER", "FRUIT & VEG * FLOWERS", 0x2a8a3c, 0xfff6e0, 0xf28a30, 3, 5},
                                          {'s', "KOALA KORNER", "SOUVENIRS * UGG BOOTS * OPALS", 0xf5c518, 0x1a5a3a, 0x1a5a3a, 0, 3},
                                          {'s', "TRUE BLUE GIFTS", "T-SHIRTS 3 FOR $20 * BOOMERANGS", 0x1f3f9a, 0xffffff, 0xd8301f, 0, 0},
                                          {'s', "FOOTY COLOURS", "SCARVES * BEANIES * GUERNSEYS", 0x101014, 0xffe04a, 0xd8301f, 0, 2},
                                          {'v', "GAME ON ARCADE", "PINBALL * DANCE MACHINES", 0x2a1a5a, 0x60ff90, 0xffe04a, 2, 1},
                                          {'v', "MINOTAUR VIDEO", "CULT * ANIME * COMICS", 0x3a1a6a, 0xff70d0, 0x58f0d0, 0, 1},
                                          {'e', "ELIZABETH ST CAMERAS", "NEW * SECOND HAND * FILM", 0xd8301f, 0xffffff, 0xf5c518, 0, 2},
                                          {'e', "MOBILE MADNESS", "PREPAID * REPAIRS * CASES", 0x1f5fae, 0xffe04a, 0xffffff, 2, 5},
                                          {'f', "FLINDERS LANE FABRICS", "WHOLESALE * SILK * WOOL", 0xf0e6cc, 0x2c241c, 0xa8402c, 3, 0},
                                          {'f', "RAG TRADE BUTTONS", "TRIMMINGS * ZIPS * BEADS", 0x2a4a7a, 0xffffff, 0xf5c518, 3, 0},
                                          {'c', "BLACK ON BLACK", "MEN * WOMEN * BLACK ONLY", 0x0c0c10, 0xffffff, 0xffffff, 2, 1},
                                          {'c', "SURF SHACK", "BOARDIES * WETSUITS * THONGS", 0x2f8fd0, 0xffffff, 0xf5c518, 4, 3},
                                          {'c', "CITY HATTERS CORNER", "AKUBRAS * FEDORAS * REPAIRS", 0x4a3018, 0xf0dcb0, 0xc8a050, 3, 5},
                                          {'h', "ARCADE COBBLER", "SHOE REPAIRS * KEYS CUT", 0x5a3418, 0xf0dcb0, 0xc8a050, 3, 0},
                                          {'h', "BOOT TRADERS", "WORK * WALKING * DANCING", 0xd8301f, 0xffffff, 0xffffff, 1, 3},
                                          {'x', "CENTRAL CHEMIST", "SCRIPTS * PHOTOS * SUNSCREEN", 0x1f3f9a, 0xffffff, 0xd8301f, 1, 2},
                                          {'x', "COLLINS ST PHARMACY", "PRESCRIPTIONS * PERFUME", 0x1a5a4a, 0xf4ead0, 0xc8a050, 5, 5},
                                          {'o', "RED CENTRE TRAVEL", "BALI $499 * LONDON $1799", 0xd8301f, 0xffffff, 0xf5c518, 1, 3},
                                          {'o', "UNI PRINT & COPY", "THESES BOUND * FAX * INTERNET", 0xf28a30, 0x1c1c22, 0xffffff, 1, 5},
                                          {'o', "CITY NEWSAGENCY", "PAPERS * TATTSLOTTO * TRAM TICKETS", 0x1f5fae, 0xffffff, 0xf5c518, 0, 2},
                                          {'j', "OPAL EXCHANGE", "BLACK OPAL * DUTY FREE", 0x101014, 0xf0d070, 0xf0d070, 5, 1},
                                          {'j', "THE BLOCK JEWELLER", "RINGS * WATCHES * REPAIRS", 0x4a1020, 0xf0dcb0, 0xc8a050, 5, 5},
                                          {'l', "SWAN DRY CLEANERS", "IN BY 9 OUT BY 5", 0x2f8fd0, 0xffffff, 0xffffff, 4, 4},
                                          {'n', "MR RAZOR", "BARBER * NO APPOINTMENT", 0xd8301f, 0xffffff, 0x1f3f9a, 0, 3},
                                          {'n', "SALON LOLITA", "CUT * COLOUR * FOILS", 0x26262c, 0xe8c8d8, 0xd8a8c0, 2, 1},
                                          {'t', "HALF TIX", "THEATRE * COMEDY * FOOTY", 0xd8301f, 0xffffff, 0xffe04a, 0, 2},
                                          {'t', "BASEMENT DISCS", "CDS * VINYL * IN-STORES", 0x1c1c22, 0xf4f0e4, 0xc8a050, 3, 5},
                                          {'q', "BUCKLEY & MYERS", "DEPARTMENT STORE", 0x1a2a22, 0xe8d8a0, 0xc8a050, 5, 5},
                                          {'q', "MAISON COLLINS", "PARIS  MELBOURNE  MILAN", 0xece4d4, 0x2a2420, 0xc8a050, 5, 5},
                                          {'q', "HILL OF BOOKS", "NEW * RARE * READINGS UPSTAIRS", 0x1a3a4a, 0xf4ead0, 0xf28a30, 3, 5},
                                          {'q', "ORSINO", "MELBOURNE", 0x101012, 0xf4f0ec, 0x3a3a40, 5, 1},
                                          {'m', "LITTLE BOURKE HERBS", "CHINESE MEDICINE * ACUPUNCTURE", 0x7a1420, 0xf7e27a, 0xf7e27a, 1, 5},
                                          {'m', "SPACEY ADVICE", "TAROT * CRYSTALS * INCENSE", 0x3a1a6a, 0xffd0ff, 0x58f0d0, 4, 1},
                                          {'m', "MELBOURNE LOCKSMITHS", "KEYS * SAFES * 24 HOURS", 0xf5c518, 0xb3141b, 0x111111, 0, 0}};
    return f;
  }
  // Names and years for the parapets, to be tinted.
  static void melDates(Sheet &A) {
    static const char *t[][2] = {{"EUREKA HOUSE", "1854"}, {"MERCHANTS", "1869"}, {"COMMERCE", "1874"}, {"TEMPERANCE", "1882"},
                                 {"EXCHANGE", "1886"},     {"MARVELLOUS", "1888"}, {"PROVIDENT", "1891"}, {"FEDERATION", "1901"}};
    for (auto &q : t)
      tDates.push_back(A.add(200, 100, [&q](Paint &p) {
        p.text(q[0], F_COPPER, 24, 100, 76, 0xffffff, 188);
        p.text(q[1], F_COPPER, 52, 100, 32, 0xffffff, 170);
      }));
  }
  static void urn(MB &m, float x, float y, float z) {
    m.cyl({x, y, z}, {x, y + .12f, z}, .13f, .05f, 7, false);
    m.cyl({x, y + .12f, z}, {x, y + .36f, z}, .06f, .19f, 7, false);
    m.cyl({x, y + .36f, z}, {x, y + .46f, z}, .21f, .09f, 7, false);
    m.cyl({x, y + .46f, z}, {x, y + .62f, z}, .07f, .01f, 7, false);
  }
  // The street side of a roof of the boom years: cornice, then balusters between piers, or a middle that rises with name and year. As roofEdge.
  void melParapet(MB &m, const Lot &l, const UpperLook &o, float w, float ph) {
    const Finish stone = S(rgb(l.trim) * .96f, M_STONE, .8f, 0, l.skin == WS_RENDER ? 4 / 255.f : 1), body = wallOf(l);
    m.st = stone;
    if (farView)
      m.quad({0, -.34f, .02f}, {w, -.34f, .02f}, {w, .12f, .42f}, {0, .12f, .42f});
    else {
      m.bbox({-.02f, -.42f, 0}, {w + .02f, -.12f, .12f}, 16);
      m.bbox({-.06f, -.12f, 0}, {w + .06f, .12f, .42f}, 16);
      for (int i = 0, n = std::max(1, (int)(w / .75f)); i <= n && w > 1; i++) {
        const float x = lerp(.12f, w - .12f, (float)i / n);
        m.bbox({x - .07f, -.32f, .12f}, {x + .07f, -.12f, .34f}, 16 | 8);
      }
    }
    if (w < 3.4f) return;
    const float y = ph + .08f, z = -.14f;
    const bool dated = o.edge == RE_DATED;
    const float c = w * .5f, gh = dated ? clampf(w * .2f, 1.05f, 2.1f) : 0, top = y + 1.15f;
    auto pier = [&](float x, float h) {
      const float a = clampf(x - .2f, 0, w - .4f);
      m.st = stone;
      if (farView) return flatWall(m, a, a + .4f, 0, y + h, .05f);
      m.bbox({a, .12f, -.32f}, {a + .4f, y + h, .07f}, 4);
      m.bbox({a - .04f, y + h, -.36f}, {a + .44f, y + h + .09f, .11f});
      urn(m, a + .2f, y + h + .09f, z + .015f);
    };
    if (!dated) {
      const int n = std::max(1, (int)roundf(w / 3.4f));
      for (int i = 0; i <= n; i++) pier(w * i / n, .62f);
      m.st = stone;
      if (farView) return flatWall(m, 0, w, y, y + .66f, .03f);
      m.bbox({0, y + .52f, -.27f}, {w, y + .66f, .01f}, 3);
      for (int i = 0; i < n; i++) {
        const float a = w * i / n + .3f, b = w * (i + 1) / n - .3f;
        const int k = std::max(2, (int)((b - a) / .3f));
        for (int j = 0; j <= k; j++) {
          const float x = lerp(a, b, (float)j / k);
          m.cyl({x, y, z}, {x, y + .2f, z}, .045f, .08f, 5, false);
          m.cyl({x, y + .2f, z}, {x, y + .52f, z}, .08f, .04f, 5, false);
        }
      }
      return;
    }
    for (float x : {0.f, w}) pier(x, .3f);
    const float p = c - gh, q = c + gh, u = std::min(.95f, p - .45f);
    m.st = body;
    if (farView)
      flatWall(m, p, q, 0, top, .05f);
    else
      m.bbox({p, .12f, -.3f}, {q, top, .05f}, 4);
    m.st = stone;
    if (u > .25f)  // the shoulders come down in a curve
      for (int i = 0; i < 4; i++) {
        const float s = i / 4.f, t = (i + 1) / 4.f, ya = y + 1.0f * (1 - s) * (1 - s), yb = y + 1.0f * (1 - t) * (1 - t);
        for (int d : {-1, 1}) {
          vec3 A{c + d * (gh + u * s), y, .02f}, B{c + d * (gh + u * t), y, .02f}, C{B.x, yb, .02f}, D{A.x, ya, .02f};
          if (d < 0) std::swap(A, B), std::swap(C, D);
          m.quad(A, B, C, D);
          if (farView) continue;
          const vec3 k{0, 0, -.26f};
          m.quad(B + k, A + k, D + k, C + k);
          m.quad(D, C, C + k, D + k);
        }
      }
    if (!farView) {
      for (float x : {p, q - .26f}) m.bbox({x, .12f, .05f}, {x + .26f, top, .13f}, 16 | 12);
      m.bbox({p - .08f, top, -.34f}, {q + .08f, top + .13f, .2f});
    }
    const float crown = top + .13f, h = gh + .08f;
    if (l.seed & 1) {
      gable(m, c, h, crown, h * .42f, -.3f, .16f);
      if (!farView) m.quad({c + h, crown, -.3f}, {c - h, crown, -.3f}, {c, crown + h * .42f, -.3f}, {c, crown + h * .42f, -.3f});
    } else
      for (int i = 0; i < 8; i++) {  // a flat arch
        const float s = -1 + i / 4.f, t = -1 + (i + 1) / 4.f, ya = crown + h * .42f * (1 - s * s), yb = crown + h * .42f * (1 - t * t), a = c + s * h, b = c + t * h;
        m.quad({a, crown, .16f}, {b, crown, .16f}, {b, yb, .16f}, {a, ya, .16f});
        m.quad({a, ya, .16f}, {b, yb, .16f}, {b, yb, -.3f}, {a, ya, -.3f});
        if (!farView) m.quad({b, crown, -.3f}, {a, crown, -.3f}, {a, ya, -.3f}, {b, yb, -.3f});
      }
    if (!farView) urn(m, c, crown + h * .42f - .04f, -.07f);
    const float s = std::min(gh - .3f, 1.15f), at = (y + top) * .5f - .32f;
    m.st = S(l.skin == WS_RENDER || l.skin == WS_USUAL ? 0x4a3c2c : 0xe8d8b0, M_SIGN, .6f);
    m.quadUV({c - s, at - s * .5f + .1f, .07f}, {c + s, at - s * .5f + .1f, .07f}, {c + s, at + s * .5f + .1f, .07f}, {c - s, at + s * .5f + .1f, .07f},
             tDates[l.seed % tDates.size()]);
  }
  // What its buildings may have, and how often: see 13c_city_styles.inc.
  static const CityStyle &melbourneStyle() {
    static const CityStyle s = [] {
      CityStyle c = newYorkStyle();
      c.shape[SP_TALL] = c.shape[SP_RAISED] = 0;  // the verandahs would run into them
      c.highSigns = c.escapes = c.tanks = c.coolers = false;
      c.lanes = true;
      //                          plain arched hoods pairs round rounds pointed
      Share *w = c.win[HK_TENEMENT], *b = c.win[HK_REST];
      w[0] = w[7] = {.16f, .28f, .42f, .5f, .7f, .9f, 1};
      b[1] = b[7] = {.26f, .34f, .46f, .56f, .74f, .92f, 1};
      b[6] = {.4f, .56f, .66f, .74f, 1};
      //                      usual brackets parapet gable mansard balustrade dated
      c.edge[HK_TENEMENT] = {0, 0, .16f, .28f, .28f, .6f, 1};
      c.edge[HK_REST] = {.16f, .16f, .32f, .46f, .46f, .76f, 1};
      c.edge[HK_TOWER] = {.5f, .5f, .75f, 1};
      //                      none quoins belts piers
      c.trim[HK_TENEMENT] = {.26f, .5f, .82f, 1};
      c.oriel[HK_TENEMENT] = .1f;
      return c;
    }();
    return s;
  }
  static Lot melLot(const MelHouse &h) {
    Lot o;
    Rng r(h.b * 37 + 5);
    auto pick = [&](std::initializer_list<unsigned> l) { return *(l.begin() + r.i((int)l.size())); };
    int fronts = 0;
    o.main = false;
    vec2 was{0, 0};
    for (int i = 0; i < h.n; i++) {
      const MelCorner &c = MEL_CORNER[h.corner + i], &e = MEL_CORNER[h.corner + (i + 1) % h.n];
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
    if (small || large) {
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
    melPodium(o, h);
    return o;
  }
  // A verandah: a flat roof hung from the wall over the footway, as far as the footway goes, or one with posts and iron lace. level: how high the house stands.
  void melVerandah(MB &m, const Lot &l, vec2 a, vec2 r, float x0, float x1, float level) {
    const MelLand &g = melLand();
    const vec2 n{-r.y, r.x};
    float d = 3.2f;
    for (float x = x0 + .5f; x < x1; x += 2)
      for (float o = .5f; o < d + .6f; o += .5f) {
        const vec2 p = a + r * x + n * o;
        const int c = g.cover(p.x, p.y);
        if (c == MC_ROAD || c == MC_TRACK) d = o - .7f;
      }
    for (auto &t : g.tree) {
      const vec2 q = vec2{t.x, t.z} - a;
      const float u = dot(q, r), v = dot(q, n);
      if (u > x0 - .5f && u < x1 + .5f && v > 0 && v < d + .5f) d = v - .5f;
    }
    if (d < 1.2f) return;
    if (const int kind = melVerandahKind(l, d); kind != VK_HANGING) {
      auto foot = [&](float x, float z) {
        const vec2 p = a + r * x + n * z;
        const int c = g.cover(p.x, p.y);
        return c == MC_ROAD || c == MC_TRACK ? 9.f : g.floor(p.x, p.y, level + 1.5f) - level;  // no post on a road
      };
      if (melIronVerandah(m, l, kind, x0, x1, d, foot)) return;
    }
    static const unsigned K[] = {0x2f5a4a, 0x5a1c20, 0x2a3440, 0xc8beaa, 0x3a3632, 0x6a7a80, 0x8a7a58};
    const float y = 3.95f, w = x1 - x0;
    m.st = S(K[l.seed % 7], M_METAL, .6f, 0, .1f);
    m.bbox({x0, y, 0}, {x1, y + .16f, d}, 16);
    m.bbox({x0, y - .1f, d - .06f}, {x1, y + .42f, d}, 0);
    if (farView) return;
    for (float x : {x0, x1 - .06f}) m.bbox({x, y - .1f, 0}, {x + .06f, y + .42f, d - .06f}, 16);
    m.st = S(0x3a3c3e, M_METAL, .5f, 0, .6f);
    const int k = std::max(1, (int)roundf(w / 4.5f));
    for (int i = 0; i <= k; i++) {
      const float x = lerp(x0 + .3f, x1 - .3f, (float)i / k);
      m.cyl({x, y + .3f, d - .15f}, {x, y + 1.9f, .02f}, .022f, .022f, 5, false);
    }
    m.st = S(0xffe6bc, M_GLOW, .5f, .3f);
    for (int i = 0; i < k; i++) m.box({lerp(x0, x1, (i + .5f) / k), y - .012f, d * .5f}, {.55f, .012f, .07f}, 0);
    hold(m, {x0, y, 0}, {x1, y + .3f, d}, SF_METAL);
  }
  // All of them, in the order of MEL_HOUSE, with their shops: neighbours must know of each other.
  static const std::vector<Lot> &melLots() {
    static const std::vector<Lot> all = [] {
      std::vector<Lot> o;
      for (const MelHouse &h : MEL_HOUSE) o.push_back(melLot(h));
      std::vector<std::pair<Lot *, int>> q;
      for (size_t i = 0; i < o.size(); i++) q.push_back({&o[i], MEL_HOUSE[i].b});
      deal(q);
      return o;
    }();
    return all;
  }
  void melHouse(const MelHouse &h) {
    const Lot &l = melLots()[&h - MEL_HOUSE];
    const size_t v0 = mesh.v.size(), g0 = glass.v.size(), s0 = sol.size(), r0 = rails.size(), e0 = emit.size(), l0 = lights.size(), p0 = props.size();
    raise(l, h.b);
    melTower(l, &h - MEL_HOUSE);
    melTurret(l);
    for (size_t i = 0; i < l.p.size(); i++) {
      const vec2 a = l.p[i], b = l.p[(i + 1) % l.p.size()], r = norm(b - a);
      const float w = len(b - a);
      if (l.face[i] == FC_INNER || w < .1f) continue;
      const vec3 u{r.x, 0, r.y}, n = cross(u, vec3{0, 1, 0});
      MB m = facade({a.x, CURB, a.y}, u, n);
      m.st = S(rgb(l.trim) * .5f, M_STONE, .9f, 0, 1);
      flatWall(m, 0, w, -4, .02f);  // down to the ground where the street falls away
      if (l.face[i] < FC_STREET) {
        if (l.face[i] == FC_REAR) melLane(m, l, h, melLaneWalls()[&h - MEL_HOUSE][i], i, a, r, w);
        continue;
      }
      if (l.use == US_SLAB || l.use == US_POSTWAR || l.use == US_HOTEL) continue;
      float s = -1, e = 0;
      auto done = [&] {
        if (s >= 0 && e - s > 3) melVerandah(m, l, a, r, s, e, h.y);
        s = -1;
      };
      for (const Module &q : modules(l, i, h.b)) {
        if (q.kind == MD_SHOP || (q.kind == MD_DOOR && s >= 0)) {
          if (s < 0) s = q.x;
          e = q.x + q.w;
        } else
          done();
      }
      done();
    }
    const float up = h.y - CURB;  // everything above was built for a footway at CURB
    for (size_t i = v0; i < mesh.v.size(); i++) mesh.v[i].p.y += up;
    for (size_t i = g0; i < glass.v.size(); i++) glass.v[i].p.y += up;
    for (size_t i = s0; i < sol.size(); i++) sol[i].y0 += sol[i].y0 < .5f ? up - 4 : up, sol[i].ya += up, sol[i].yb += up;
    for (size_t i = r0; i < rails.size(); i++)
      for (vec3 &p : rails[i].p) p.y += up;
    for (size_t i = e0; i < emit.size(); i++) emit[i].p.y += up;
    for (size_t i = l0; i < lights.size(); i++) lights[i].p.y += up;
    for (size_t i = p0; i < props.size(); i++) props[i].p.y += up;
  }
  void melHouses(float x0, float x1, float z0, float z1) {
    for (const MelHouse &h : MEL_HOUSE) {
      vec2 c{0, 0};
      for (int i = 0; i < h.n; i++) c = c + vec2{MEL_CORNER[h.corner + i].x, MEL_CORNER[h.corner + i].z} * (1.f / h.n);
      if (c.x >= x0 && c.x < x1 && c.y >= z0 && c.y < z1) melHouse(h);
    }
  }
