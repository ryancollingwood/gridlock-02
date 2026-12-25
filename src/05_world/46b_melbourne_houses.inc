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
  // A verandah: a flat roof hung from the wall over the footway, as far as the footway goes.
  void melVerandah(MB &m, const Lot &l, vec2 a, vec2 r, float x0, float x1) {
    const CellMap &g = cellMap();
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
  void melHouse(const Lot &l, int salt, float y) {  // y: of the footway
    const size_t v0 = mesh.v.size(), g0 = glass.v.size(), s0 = sol.size(), r0 = rails.size(), e0 = emit.size(), l0 = lights.size(), p0 = props.size();
    raise(l, salt);
    for (size_t i = 0; i < l.p.size(); i++) {
      const vec2 a = l.p[i], b = l.p[(i + 1) % l.p.size()], r = norm(b - a);
      const float w = len(b - a);
      if (l.face[i] == FC_INNER || w < .1f) continue;
      const vec3 u{r.x, 0, r.y}, n = cross(u, vec3{0, 1, 0});
      MB m = facade({a.x, CURB, a.y}, u, n);
      m.st = S(rgb(l.trim) * .5f, M_STONE, .9f, 0, 1);
      flatWall(m, 0, w, -4, .02f);  // down to the ground where the street falls away
      if (l.face[i] < FC_STREET) {
        if (!farView && l.face[i] == FC_REAR && w > 6)  // the lanes are painted from end to end
          for (float x = .6f; x + 4 < w; x += 5.2f) gateTags(m, x, .3f, 4.2f, 2.8f, .02f, (int)(x * 3) + salt);
        continue;
      }
      if (l.use == US_SLAB || l.use == US_POSTWAR || l.use == US_HOTEL) continue;
      float s = -1, e = 0;
      auto done = [&] {
        if (s >= 0 && e - s > 3) melVerandah(m, l, a, r, s, e);
        s = -1;
      };
      for (const Module &q : modules(l, i, salt)) {
        if (q.kind == MD_SHOP || (q.kind == MD_DOOR && s >= 0)) {
          if (s < 0) s = q.x;
          e = q.x + q.w;
        } else
          done();
      }
      done();
    }
    const float up = y - CURB;  // everything above was built for a footway at CURB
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
    if (!melbourne()) {  // a map of one's own: its houses are changed in the map itself
      for (const MapHouse &h : cellMap().house) {
        vec2 c{0, 0};
        for (const MapCorner &q : h.corner) c = c + vec2{q.x, q.z} * (1.f / (int)h.corner.size());
        if (c.x >= x0 && c.x < x1 && c.y >= z0 && c.y < z1) melHouse(melLot(h), h.b, h.y);
      }
      return;
    }
    const auto ch = changes(0);
    for (const Houses::House &h : Houses::in(0)) {
      if (!(h.at.x >= x0 && h.at.x < x1 && h.at.z >= z0 && h.at.z < z1)) continue;
      const Houses::Change *c = changed(ch, (size_t)h.no);
      if (c) melCleared(*c);
      if (!c || !c->lot.tier.empty()) melHouse(c ? c->lot : h.lot, h.salt, h.at.y);
    }
  }
