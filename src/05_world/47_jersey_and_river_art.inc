  // ---- printed matter: two atlas pages ----
  inline static vec4 tGreen[16], tLine[4], tStars, tSay[64], tTown[32], tRoad[8];
  // Highway sign: green (or another colour) with a white border. lines: text, size, and an optional shield before it.
  static void highway(Paint &p, unsigned bg, std::vector<std::pair<const char *, float>> lines, const char *foot = nullptr) {
    p.all(bg);
    p.frame(0xf4f4ee, 9, 5);
    float sum = 0;
    for (auto &l : lines) sum += l.second * 1.18f;
    float y0 = foot ? 52 : 8, y = y0 + (p.h - y0 - 8 + sum) * .5f;
    for (auto &l : lines) {
      y -= l.second * 1.18f;
      p.text(l.first, F_HELV, l.second, p.w * .5f, y + l.second * .56f, 0xf4f4ee, p.w - 50);
    }
    if (foot) {
      p.fill(0xf2c21a, 14, 14, p.w - 28, 44);
      p.text(foot, F_HELV, 34, p.w * .5f, 36, 0x141414, p.w - 60);
    }
  }
  static void arrow(Paint &p, unsigned c, float x, float y, float s, float a) {
    auto R_ = [&](float u, float v) { return vec2{x + (u * cosf(a) - v * sinf(a)) * s, y + (u * sinf(a) + v * cosf(a)) * s}; };
    p.poly(c, {R_(-1, -.16f), R_(.25f, -.16f), R_(.25f, .16f), R_(-1, .16f)});
    p.poly(c, {R_(.1f, -.55f), R_(1, 0), R_(.1f, .55f)});
  }
  inline static vec4 tStop;
  void paintJersey() {
    tStop = gAtlas.add(200, 200, [](Paint &p) {
      std::vector<vec2> o;
      for (int i = 0; i < 8; i++) {
        float a = TAU * (i + .5f) / 8;
        o.push_back({100 + cosf(a) * 98, 100 + sinf(a) * 98});
      }
      p.poly(0xffffff, o);
      for (auto &q : o) q = {100 + (q.x - 100) * .93f, 100 + (q.y - 100) * .93f};
      p.poly(0xb3141b, o);
      p.text("STOP", F_COND, 76, 100, 100, 0xffffff, 160);
    });
    Atlas &A = gAtlas;
    auto G = [&](int i, std::vector<std::pair<const char *, float>> l, const char *foot = nullptr, unsigned bg = 0x0c5a3a) {
      tGreen[i] = A.add(500, 180, [&](Paint &p) { highway(p, bg, l, foot); });
    };
    G(0, {{"HUDSON BRIDGE", 56}, {"New Jersey", 48}}, "ALL LANES");
    G(1, {{"10 Avenue", 56}, {"W 57 St  Midtown", 48}}, "SIGNAL AHEAD");
    G(2, {{"Palisade Heights", 54}, {"Jersey Turnpike", 50}}, "TOLL AHEAD");
    tGreen[3] = A.add(500, 180, [](Paint &p) {
      highway(p, 0x0c5a3a, {{"West Side Hwy", 54}, {"12 Avenue", 48}}, "EXIT 1    RIGHT LANE");
      arrow(p, 0xf4f4ee, 448, 100, 30, -PI / 4);
    });
    G(4, {{"TOLL PLAZA  1/2 MILE", 44}, {"Cars $6   Trucks $6 per axle", 34}}, "QUIKTAG  ALL LANES");
    G(5, {{"Manhattan", 60}, {"W 57 St   West Side Hwy", 38}});
    G(6, {{"Boulevard East", 52}, {"Palisade Av   Bergenline Av", 38}}, "TOLLS");
    G(7, {{"HUDSON BRIDGE", 52}, {"New York City", 48}}, "SPEED LIMIT 45");
    tGreen[8] = A.add(500, 214, [](Paint &p) { highway(p, 0x0c5a3a, {{"HUDSON BRIDGE", 54}, {"New Jersey", 50}}, "TOLL BRIDGE"); });
    tLine[0] = A.add(300, 102, [](Paint &p) {
      p.all(0x1f3f7a);
      p.frame(0xf4f4ee, 5, 3);
      p.text("WELCOME TO", F_HELV, 24, 150, 78, 0xf4f4ee);
      p.text("NEW JERSEY", F_ROCK, 42, 150, 38, 0xf7d95a, 280);
    });
    tLine[1] = A.add(300, 102, [](Paint &p) {
      p.all(0x1f3f7a);
      p.frame(0xf4f4ee, 5, 3);
      p.text("WELCOME TO", F_HELV, 24, 150, 78, 0xf4f4ee);
      p.text("NEW YORK", F_ROCK, 42, 150, 38, 0xf7d95a, 280);
    });
    tLine[2] = A.add(900, 156, [](Paint &p) {
      p.text("HUDSON RIVER BRIDGE", F_COPPER, 74, 450, 108, 0x6e6452, 860);
      p.text("A.D.  MCMXXXI", F_COPPER, 44, 450, 34, 0x6e6452);
    });
    // plain lettering: text, face, ground, letters, and a second line
    struct T {
      int k;
      const char *s;
      const char *font;
      unsigned bg, fg;
      int w, h;
      const char *sub;
    };
    static const T say[] = {{1, "USS VIGILANCE", F_ROCK, 0x1f2f55, 0xf4f0e4, 500, 104, "SEA AIR AND SPACE MUSEUM"},
                            {2, "11", F_HELV, 0, 0xf0ece2, 200, 200, nullptr},
                            {3, "NO STEP", F_HELV, 0xb01c1c, 0xffffff, 120, 30, nullptr},
                            {4, "577", F_HELV, 0, 0xe8e4d8, 220, 76, nullptr},
                            {5, "AEROLINEA ATLANTICA", F_FUTURA, 0, 0x1f3f7a, 620, 44, nullptr},
                            {6, "MERIDIAN STAR", F_COPPER, 0, 0xf4f0e4, 520, 56, nullptr},
                            {7, "PASSENGER SHIP TERMINAL", F_HELV, 0x2f5f86, 0xf4f4ee, 800, 54, nullptr},
                            {8, "HUDSON TEES", F_IMPACT, 0x16402c, 0xf7e27a, 800, 62, nullptr},
                            {9, "MIDTOWN HELIPORT", F_HELV, 0x1f3f7a, 0xffffff, 540, 46, nullptr},
                            {10, "W 60 ST YARDS", F_ROCK, 0, 0xc8b8a0, 420, 64, nullptr},
                            {11, "MARINE TRANSFER STATION", F_COND, 0x3c5a4a, 0xe8e4d8, 560, 54, nullptr},
                            {12, "PIER 94  EXPO HALL", F_FUTURA, 0x2a2a30, 0xffffff, 700, 44, nullptr},
                            {13, "MARINE COMPANY 4", F_ROCK, 0x8a1c1c, 0xf7d95a, 440, 44, nullptr},
                            {14, "FIRE BOAT", F_HELV, 0, 0xffffff, 400, 46, nullptr},
                            {15, "USS VIGILANCE", F_HELV, 0x1f2f55, 0xf4f0e4, 420, 92, "ADULTS $14  KIDS $7  VETS FREE"},
                            {16, "HARBOR RING CRUISES", F_FUTURA, 0x2a7a4a, 0xffffff, 560, 64, nullptr},
                            {17, "THE RUSTY ANCHOR", F_BRUSH, 0x20303a, 0xffd060, 480, 46, nullptr},
                            {18, "TRANS-HUDSON FERRY", F_HELV, 0x1f3f8a, 0xffffff, 640, 46, nullptr},
                            {19, "TRANS-HUDSON", F_HELV, 0, 0x1f3f8a, 480, 54, nullptr},
                            {20, "TOW POUND  CASH ONLY", F_COND, 0xf2c21a, 0x141414, 560, 36, nullptr},
                            {22, "WORLD COUNCIL", F_COPPER, 0, 0x5a5444, 480, 48, nullptr},
                            {21, "ELEVENTH AV COLD STORAGE", F_ROCK, 0, 0xe8dcc0, 700, 42, nullptr},
                            {32, "KESTREL LINE", F_HELV, 0, 0xf4f4ee, 300, 60, nullptr},
                            {33, "OROSUN", F_IMPACT, 0, 0xf7e27a, 300, 60, nullptr},
                            {34, "NORDHAV", F_HELV, 0, 0xffffff, 300, 60, nullptr},
                            {35, "BLUE CAPE", F_FUTURA, 0, 0xd8ecff, 300, 60, nullptr},
                            {36, "TRANSPAC 7", F_COND, 0, 0xf4f4ee, 300, 60, nullptr},
                            {37, "MARISOL", F_BRUSH, 0, 0xffffff, 300, 60, nullptr}};
    for (auto &t : say)
      tSay[t.k] = A.add(t.w, t.h, [&](Paint &p) {
        if (t.bg) p.all(t.bg);
        float y = t.sub ? t.h * .62f : t.h * .5f, z = t.sub ? t.h * .5f : t.h * .78f;
        p.text(t.s, t.font, z, t.w * .5f, y, t.fg, t.w * .92f);
        if (t.sub) p.text(t.sub, F_HELV, t.h * .2f, t.w * .5f, t.h * .2f, t.fg, t.w * .9f);
      });
    G(9, {{"JERSEY TURNPIKE", 48}, {"Pay Toll Ahead   West  South", 34}}, "TRUCKS KEEP RIGHT");
    // the town's shop fronts and signs: name, second line, face, ground, letters, trim, script size
    struct B {
      int k;
      const char *s, *sub, *font;
      unsigned bg, fg, trim;
      int w, h;
    };
    static const B town[] = {{0, "PALCO", nullptr, F_IMPACT, 0xf0ece2, 0xd8301f, 0x1f4a8a, 300, 30},
                             {1, "PALCO MART", nullptr, F_HELV, 0xd8301f, 0xffffff, 0xffffff, 440, 30},
                             {4, "THE CHROMIUM DINER", "OPEN 24 HOURS", F_BRUSH, 0, 0xff4060, 0, 640, 80},
                             {5, "SUDZ  CAR WASH", nullptr, F_IMPACT, 0x1f5fb0, 0xffffff, 0xf2c21a, 480, 86},
                             {8, "FOODARAMA", nullptr, F_ROCK, 0xb01c1c, 0xffffff, 0xf2c21a, 380, 60},
                             {9, "HUDSON CARPETS", nullptr, F_COND, 0xf2c21a, 0x141414, 0x141414, 380, 60},
                             {10, "TV BARN", nullptr, F_IMPACT, 0x141414, 0xf2c21a, 0xd8301f, 380, 60},
                             {11, "SOL Y MAR BAKERY", nullptr, F_BRUSH, 0x2a7a8a, 0xffffff, 0xf7e27a, 380, 60},
                             {12, "DISCOUNT LIQUORS", nullptr, F_HELV, 0x1f5a34, 0xffffff, 0xffffff, 380, 60},
                             {13, "NAIL PALACE", nullptr, F_COPPER, 0xd86a9a, 0xffffff, 0xffffff, 380, 60},
                             {14, "MARINO'S PIZZA", nullptr, F_ROCK, 0xf0ece2, 0xb01c1c, 0x1f5a34, 380, 60},
                             {16, "ST. BRENDAN", "SUNDAY  8  10  NOON", F_COPPER, 0x2a2a30, 0xf0ece2, 0xc8b070, 260, 130},
                             {18, "PALISADE HEIGHTS ENGINE CO. 3", nullptr, F_ROCK, 0, 0x5a1c14, 0, 700, 40},
                             {19, "TRI-COUNTY COLLISION", "FREE ESTIMATES  24 HR TOWING", F_COND, 0x2a4a86, 0xffffff, 0xf2c21a, 760, 40},
                             {20, "HONEST GUS", "NO CREDIT?  NO PROBLEM!", F_IMPACT, 0xf2c21a, 0xb01c1c, 0x1f3f9a, 560, 82},
                             {21, "MIDTOWN VIEW", "PALISADE HEIGHTS PARKS DEPT", F_FUTURA, 0x3a4a3a, 0xf0ece2, 0xc8b070, 280, 140},
                             {23, "GARDEN STATE EXPORT", "CARS BOUGHT  NO QUESTIONS", F_COND, 0x24303a, 0xf2c21a, 0xf2c21a, 340, 56},
                             {24, "WEEHAWK TERMINAL WAREHOUSE", nullptr, F_ROCK, 0, 0xf0e4c8, 0, 1000, 46},
                             {25, "CLIFFSIDE MARINA", "BAIT  FUEL  SLIPS", F_BRUSH, 0x1f3f5a, 0xffffff, 0xf2c21a, 380, 40},
                             {30, "EAT", "BREAKFAST ALL DAY   PIE ALL NIGHT", F_IMPACT, 0x1f6a72, 0xfff2d8, 0xffd060, 420, 120},
                             {28, "HARGROVE OIL", nullptr, F_HELV, 0, 0x1f4a8a, 0, 400, 100}};
    for (auto &t : town)
      tTown[t.k] = A.add(t.w, t.h, [&](Paint &p) {
        if (t.bg) {
          p.all(t.bg);
          if (t.h > 50) p.frame(t.trim, 5, 3);
        }
        p.text(t.s, t.font, t.sub ? t.h * .50f : t.h * .70f, t.w * .5f, t.sub ? t.h * .62f : t.h * .5f, t.fg, t.w * .9f);
        if (t.sub) p.text(t.sub, F_HELV, t.h * .20f, t.w * .5f, t.h * .21f, t.bg ? t.trim : t.fg, t.w * .88f);
      });
    tTown[2] = A.add(180, 135, [](Paint &p) {
      p.all(0xf0ece2);
      p.fill(0xd8301f, 0, 88, 180, 47);
      p.text("PALCO", F_IMPACT, 40, 90, 111, 0xffffff);
      p.text("REG  1.39", F_HELV, 28, 90, 64, 0x141414, 164);
      p.text("SUP  1.57", F_HELV, 28, 90, 26, 0x141414, 164);
    });
    tTown[3] = A.add(320, 240, [](Paint &p) {
      p.all(0x2f7a86);
      p.frame(0xf7e27a, 8, 6);
      star(p, 0xf7e27a, 262, 190, 34, 5);
      p.text("SKYVIEW", F_BRUSH, 78, 150, 170, 0xffffff, 280);
      p.text("MOTOR LODGE", F_HELV, 30, 160, 108, 0xffffff, 280);
      p.fill(0xd8301f, 24, 26, 272, 48);
      p.text("POOL  CABLE  VACANCY", F_COND, 32, 160, 50, 0xffffff, 256);
    });
    tTown[17] = A.add(1000, 230, [](Paint &p) {
      p.text("PALISADE", F_ROCK, 108, 500, 166, 0x1f3f6a, 960);
      p.text("HEIGHTS", F_ROCK, 108, 500, 56, 0x1f3f6a, 960);
    });
    tTown[22] = A.add(280, 326, [](Paint &p) {
      p.all(0xf0ece2);
      p.fill(0x8a4a38, 0, 250, 280, 76);
      p.text("HEIGHTS PLAZA", F_ROCK, 36, 140, 288, 0xffffff, 260);
      static const char *s[] = {"FOODARAMA", "HUDSON CARPETS", "TV BARN", "SOL Y MAR", "LIQUORS"};
      static const unsigned c[] = {0xb01c1c, 0x141414, 0x1f3f9a, 0x2a7a8a, 0x1f5a34};
      for (int i = 0; i < 5; i++) {
        p.fill(c[i], 12, 204 - i * 48.f, 256, 40);
        p.text(s[i], F_HELV, 26, 140, 224 - i * 48.f, 0xffffff, 240);
      }
    });
    tTown[26] = A.add(1000, 142, [](Paint &p) { p.text("MONTALVO COFFEE", F_ROCK, 112, 500, 74, 0xff3a28, 980); });
    tTown[27] = A.add(260, 260, [](Paint &p) {
      p.poly(0xff3a28, {{40, 130}, {60, 34}, {160, 34}, {180, 130}});
      p.fill(0xff3a28, 20, 16, 180, 12);
      for (int i = 0; i < 20; i++) {
        float a = -1.4f + 2.8f * i / 19;
        p.disc(0xff3a28, 180 + cosf(a) * 32, 88 + sinf(a) * 30, 8);
      }
      for (int k = 0; k < 3; k++)
        for (int i = 0; i < 40; i++) {
          float v = i / 39.f;
          p.disc(0xffe0b0, 70 + k * 40 + sinf(v * 7 + k) * 10, 148 + v * 92, 5.5f - v * 2);
        }
    });
    tTown[29] = A.add(1000, 208, [](Paint &p) { p.text("Sparkle Cola", F_BRUSH, 190, 500, 108, 0xff2a2a, 980); });
    tRoad[0] = A.add(140, 140, [](Paint &p) {
      p.poly(0x141414, {{70, 2}, {138, 70}, {70, 138}, {2, 70}});
      p.poly(0xf2c21a, {{70, 8}, {132, 70}, {70, 132}, {8, 70}});
      for (int i = 0; i < 24; i++) {
        float t = i / 23.f;
        p.disc(0x141414, 70 + sinf(t * TAU) * 16, 34 + t * 66, 5);
      }
      arrow(p, 0x141414, 70, 104, 14, PI / 2);
    });
    tRoad[1] = A.add(700, 88, [](Paint &p) {
      p.all(0xf2c21a);
      p.frame(0x141414, 6, 4);
      p.text("PALISADE MX  QUARRY RACEWAY", F_IMPACT, 50, 350, 44, 0x141414, 650);
    });
    tRoad[2] = A.add(900, 56, [](Paint &p) {
      p.all(0x14402c);
      p.text("HUDSON BRIDGE    TOLL PLAZA", F_HELV, 40, 450, 28, 0xf4f4ee, 860);
    });
    tRoad[3] = A.add(260, 80, [](Paint &p) {
      p.all(0x0c0c0e);
      p.text("CASH  $6.00", F_COND, 50, 130, 40, 0xffb030, 240);
    });
    tRoad[4] = A.add(260, 80, [](Paint &p) {
      p.all(0x5a2a8a);
      p.text("QUIKTAG", F_HELV, 46, 130, 40, 0xffffff, 230);
    });
    tStars = A.add(270, 500, [](Paint &p) {
      for (int i = 0; i < 13; i++) p.fill(i & 1 ? 0xf0ece2 : 0xb0202c, i * 270.f / 13, 0, 270 / 13.f + .5f, 500);
      float cw = 270 * 7 / 13.f, ch = 200;
      p.fill(0x26356a, 0, 500 - ch, cw, ch);
      for (int r = 0; r < 11; r++)
        for (int c = 0; c < 9; c++)
          if (!((r + c) & 1)) star(p, 0xf0ece2, (c + 1) * cw / 10, 500 - ch + (r + 1) * ch / 12, 6.4f, 5, .42f, 0);
    });
  }
  void waterFar() {
    if (melbourne()) {
      melSurroundings();
      return;
    }
    MB m = mb();
    m.st = S(0x2a4a50, M_RIVER, .05f, 0, .3f);
    for (float x = -3400; x < 3400; x += 200)
      if (x < SHORE_W || x + 200 > SHORE_E)
        for (float z = -3000; z < 3000; z += 200) m.quad({x, WATER_Y, z + 200}, {x + 200, WATER_Y, z + 200}, {x + 200, WATER_Y, z}, {x, WATER_Y, z});
    horizon();
  }
};
// Draws a trade from the list, then a name in that trade that the row does not have yet, and among those one that is still rare. A trade whose names have all
// been used is passed over; only if that happens again and again does a name come back, the one that is furthest away.
inline CityPlan::Tenant CityPlan::dealShop(const Module &q, float at, Row &row, Rng &r) {
  const float APART = 200;  // metres; no side of a block is much longer
  const auto &f = Kit::fascias();
  const int OLD = 1000;  // the shops of the old street are numbered from here in a row
  const bool old = q.kind == MD_OLD;
  const int n = old ? (int)strlen(OLD_TRADES) : (int)f.size(), base = old ? OLD : 0;
  auto trade = [&](int i) { return old ? OLD_TRADES[i] : f[i].trade; };
  auto near = [&](int i) {
    float d = 1e9f;
    for (auto &h : row.had)
      if (h.first == base + i) d = std::min(d, fabsf(at - h.second));
    return d;
  };
  if (row.count.empty()) row.count.assign(OLD + 32, 0);
  int best = -1;
  for (int go = 0; go < 12 && best < 0; go++) {
    const char t = q.trades[r.i((int)strlen(q.trades))];
    int ties = 0;
    for (int i = 0; i < n; i++) {
      if (trade(i) != t || near(i) < APART) continue;
      const int c = row.count[base + i], b = best < 0 ? 1 << 30 : row.count[base + best];
      if (c < b) ties = 0;
      if (c <= b && !r.i(++ties)) best = i;
    }
  }
  if (best < 0)
    for (int i = 0; i < n; i++)
      if (strchr(q.trades, trade(i)) && (best < 0 || near(i) > near(best))) best = i;
  best = std::max(best, 0);
  row.had.push_back({base + best, at});
  row.count[base + best]++;
  return {best};
}
