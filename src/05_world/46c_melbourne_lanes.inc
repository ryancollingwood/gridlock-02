  // ---- the lanes of Melbourne ----
  // The backs of the ordinary buildings: walls marked FC_REAR. raise leaves their ground floor blank, and here it gets what a lane has: roller doors, back
  // doors, barred windows, pipes, kitchen ducts, loading doors with a hoist on the old warehouses, and in some lanes paint from end to end.
  inline static vec4 tMelMural[6], tMelScrawl[2], tMelLane[2];
  static void melLaneArt(Sheet &A) {
    const int W = 680, H = 300;
    auto sky = [](Paint &p, unsigned lo, unsigned hi) {
      for (int i = 0; i < 20; i++) p.fill(hex(mix3(lo, hi, i / 19.f)), 0, i * p.h / 20, p.w, p.h / 20 + 1);
    };
    auto leaf = [](Paint &p, unsigned c, float x, float y, float a, float l) {  // of a gum: long, thin and bent
      const vec2 d{cosf(a), sinf(a)}, s{-d.y, d.x}, o{x, y};
      p.poly(c, {o, o + d * (l * .35f) + s * (l * .12f), o + d * (l * .7f) + s * (l * .10f), o + d * l - s * (l * .06f), o + d * (l * .6f) - s * (l * .04f)});
    };
    tMelMural[0] = A.add(W, H, [&](Paint &p) {  // a cockatoo with its crest up
      sky(p, 0x0f5a66, 0x37b8a8);
      Rng r(3);
      for (int i = 0; i < 70; i++) leaf(p, i % 3 ? 0x1c7a5a : 0x8fd070, r.r(-20, 680), r.r(-20, 300), r.r(0, TAU), r.r(40, 90));
      p.disc(0x0a3a44, 356, 96, 176, 150);
      p.disc(0xf6f4ea, 350, 60, 160, 140);
      p.disc(0xf6f4ea, 330, 190, 84, 80);
      for (int i = 0; i < 6; i++) {
        const float a = 1.35f + i * .24f;
        const vec2 b{334 + cosf(a) * 66, 200 + sinf(a) * 60}, t{b.x + cosf(a + .15f) * 74, b.y + sinf(a + .15f) * 56}, s{-sinf(a) * 13, cosf(a) * 13};
        p.poly(0xf5c518, {b - s, b + s, t + s * .4f, t - s * .2f});
      }
      p.poly(0x2c2c34, {{398, 214}, {452, 196}, {446, 150}, {424, 168}, {396, 164}});
      p.disc(0x16161c, 366, 206, 14);
      p.disc(0xffffff, 371, 211, 4);
      p.disc(0xf7e08a, 336, 168, 24, 16, .7f);
      for (int i = 0; i < 9; i++) p.disc(i & 1 ? 0xe2dfd2 : 0xd2d6d8, 250 + (i % 5) * 44.f, 20 + (i / 5) * 44.f, 30, 22);
    });
    tMelMural[1] = A.add(W, H, [&](Paint &p) {  // a face in planes of two colours
      sky(p, 0xf28a30, 0xe5386f);
      for (int i = 0; i < 9; i++) p.poly(i & 1 ? 0xf5c518 : 0xf26a3c, {{340, 150}, {340 + cosf(i * .7f) * 700, 150 + sinf(i * .7f) * 700}, {340 + cosf(i * .7f + .35f) * 700, 150 + sinf(i * .7f + .35f) * 700}});
      p.disc(0x1a1440, 340, 170, 176, 190);
      p.poly(0x2f6fd0, {{230, 250}, {340, 280}, {340, 0}, {290, 14}, {236, 90}});
      p.poly(0x7ad0f0, {{340, 280}, {450, 250}, {444, 90}, {390, 14}, {340, 0}});
      p.poly(0x1a3a8a, {{230, 250}, {262, 180}, {236, 90}});
      p.poly(0xc8f0ff, {{340, 200}, {340, 96}, {372, 100}});
      for (float x : {286.f, 394.f}) {
        p.poly(0xffffff, {{x - 36, 176}, {x, 196}, {x + 36, 176}, {x, 160}});
        p.disc(0xe5386f, x, 177, 16);
        p.disc(0x100c24, x, 177, 8);
        p.line(0x100c24, x - 40, 206, x + 38, 214, 9);
      }
      p.poly(0xe5186f, {{296, 62}, {326, 76}, {340, 70}, {354, 76}, {384, 62}, {340, 40}});
      p.line(0x5a0c30, 296, 62, 384, 62, 4);
    });
    tMelMural[2] = A.add(W, H, [&](Paint &p) {  // letters over bubbles
      sky(p, 0x2a1a5a, 0x1f9ad0);
      Rng r(12);
      for (int i = 0; i < 60; i++) p.disc(i % 3 == 0 ? 0xffe04a : i % 3 == 1 ? 0xff70d0 : 0x58f0d0, r.r(0, 680), r.r(0, 300), r.r(6, 40), -1, .5f);
      p.text("LANEWAY", F_FUTURA, 190, 350, 138, 0x0c0820, 620, 0, 0x0c0820, 44, .04f);
      p.text("LANEWAY", F_FUTURA, 190, 340, 150, 0xffffff, 620, 0, 0xffffff, 26, .04f);
      p.text("LANEWAY", F_FUTURA, 190, 340, 150, 0xd8301f, 620, 0, 0x1c1440, 14, .04f);
      banded(p, "LANEWAY", F_FUTURA, 190, 340, 150, 0xe5186f, 0xffe04a, 620, .04f);
      for (int i = 0; i < 7; i++) star(p, 0xffffff, 60 + i * 95.f, i & 1 ? 262.f : 34.f, 14, 4, .22f);
      p.text("3000", F_MARK, 44, 612, 40, 0xffffff, 110, 0, 0x0c0820, 8, -.08f);
    });
    tMelMural[3] = A.add(W, H, [&](Paint &p) {  // banksias and gum leaves by night
      p.all(0x14202c);
      Rng r(8);
      for (int i = 0; i < 80; i++) leaf(p, i % 4 == 0 ? 0x9ab8a0 : i % 4 == 1 ? 0x4a8a6a : 0x2a5a4c, r.r(-20, 680), r.r(-10, 290), r.r(-.8f, 2.4f), r.r(60, 120));
      for (int k = 0; k < 4; k++) {
        const float x = 90 + k * 168.f, y = k & 1 ? 120 : 170;
        p.line(0x5a4030, x, 0, x, y - 60, 9);
        p.disc(0x7a2a14, x, y, 50, 88);
        for (int j = 0; j < 11; j++)
          for (int i = 0; i < 9; i++) {
            const float u = (i - 4 + (j & 1) * .5f) / 4.6f, v = (j - 5) / 5.5f;
            if (u * u + v * v < 1) p.disc((i + j) % 3 ? k & 1 ? 0xf5b81c : 0xe8482c : 0xffe08a, x + u * 52, y + v * 88, 6, 8);
          }
      }
    });
    tMelMural[4] = A.add(W, H, [&](Paint &p) {  // an octopus that has hold of everything
      sky(p, 0x101a4a, 0x2a7ac0);
      for (int i = 0; i < 8; i++) {
        vec2 q{340 + (i - 3.5f) * 28, 120};
        const float dir = i < 4 ? -1.f : 1.f, far = fabsf(i - 3.5f);
        for (int k = 0; k < 40; k++) {
          const float s = k / 39.f, x = q.x + dir * s * (70 + far * 72), y = 120 - sinf(s * 3.4f + far) * 70 - s * 20 + far * 12 * s;
          p.disc(0xd8302c, x, y, 25 * (1 - s) + 5);
          if (k % 4 == 1) p.disc(0xffb09a, x, y - 6 * (1 - s), 7 * (1 - s) + 2);
        }
      }
      p.disc(0xe8432f, 340, 196, 92, 88);
      p.disc(0xf0684a, 318, 226, 46, 34);
      for (float x : {304.f, 380.f}) {
        p.disc(0xffe9a8, x, 158, 21);
        p.disc(0x140c1c, x, 158, 17, 6);
      }
      Rng r(4);
      for (int i = 0; i < 26; i++) p.ring(0xbfeaff, r.r(0, 680), r.r(150, 290), r.r(4, 13), 2.5f);
    });
    tMelMural[5] = A.add(W, H, [&](Paint &p) {  // the last tram home
      sky(p, 0xf0703c, 0x3a1a6a);
      p.disc(0xffd46a, 520, 150, 84);
      Rng r(6);
      for (int i = 0; i < 18; i++) {
        const float x = i * 40.f, h = r.r(80, 190);
        p.fill(0x24124a, x, 0, 41, h);
        for (int k = 0; k < 8; k++)
          if (r.chance(.5f)) p.fill(0xffc860, x + 7 + (k & 1) * 16, 70 + (k / 2) * 24.f, 8, 11);
      }
      p.fill(0x140a28, 0, 0, 680, 46);
      p.line(0x8a7ab0, 0, 28, 680, 28, 4);
      p.fill(0x1a5a3a, 90, 52, 400, 152);
      p.fill(0xe8d8a0, 90, 118, 400, 60);
      p.fill(0x123f2a, 80, 200, 420, 16);
      for (int i = 0; i < 8; i++) p.fill(i == 3 || i == 4 ? 0x5a3a1c : 0xffe9a0, 102 + i * 48.f, 122, 38, 52);
      p.fill(0xf5c518, 90, 98, 400, 8);
      p.line(0x140a28, 290, 214, 350, 290, 5);
      p.line(0x140a28, 0, 290, 680, 290, 3);
      for (float x : {170.f, 220.f, 360.f, 410.f}) p.disc(0x0c0818, x, 48, 20), p.disc(0x6a6a72, x, 48, 8);
      p.poly(0xfff0b0, {{490, 92}, {680, 130}, {680, 40}}, .4f);
      p.text("LAST TRAM", F_ROCK, 26, 290, 78, 0xe8d8a0, 240);
    });
    for (int k = 0; k < 2; k++)
      tMelScrawl[k] = A.add(560, 250, [&](Paint &p) {  // years of names on top of each other
        static const char *t[] = {"KROM", "yarra", "NORTHSIDE", "ZEPH", "TRE", "magpie", "96", "DUSK", "ROO", "BAYSIDE", "no comply", "OLLIE", "METHOD", "3000", "possum"};
        static const unsigned c[] = {0x3ad0e8, 0xf23c78, 0xf7d02c, 0x7ee04a, 0xb070ff, 0xff7a2a, 0xf0f0f0, 0xe23030, 0x141418, 0x2f6fd0};
        static const char *f[] = {F_MARK, F_BRUSH, F_CHALK, F_FUTURA, F_IMPACT, F_MARK};
        Rng r(k * 7 + 5);
        for (int i = 0; i < 16; i++) p.disc(c[r.i(10)], r.r(60, 500), r.r(50, 200), r.r(24, 60), r.r(18, 48), .85f);
        for (int i = 0; i < 44; i++) {
          const bool big = i > 30;
          p.text(t[r.i(15)], f[r.i(6)], big ? r.r(64, 104) : r.r(24, 50), r.r(100, 460), r.r(40, 210), c[r.i(10)], big ? 250.f : 170.f, 0, i & 1 ? 0x101014 : 0xf4f0e4, big ? 11 : i % 3 ? 0.f : 5.f,
                 r.r(-.22f, .22f));
        }
        for (int i = 0; i < 9; i++) {  // it has run
          const float x = r.r(70, 490), y = r.r(60, 130);
          p.line(c[r.i(8)], x, y, x, y - r.r(20, 50), 3);
        }
      });
    tMelLane[0] = A.add(180, 90, [](Paint &p) {
      p.all(0xf4f0e4);
      p.frame(0xc21d1d, 4, 5);
      p.text("LOADING ZONE", F_HELV, 21, 90, 62, 0xc21d1d, 158);
      p.text("DELIVERIES 6AM - 11AM", F_HELV, 12, 90, 38, 0x1c1c22, 158);
      p.text("NO STANDING OTHER TIMES", F_HELV, 11, 90, 20, 0x1c1c22, 158);
    });
    tMelLane[1] = A.add(180, 90, [](Paint &p) {
      p.all(0xf5c518);
      p.frame(0x1c1c22, 4, 4);
      p.text("KEEP CLEAR", F_IMPACT, 30, 90, 58, 0x1c1c22, 158);
      p.text("DOORS IN CONSTANT USE", F_HELV, 12, 90, 24, 0x1c1c22, 158);
    });
  }
  struct LaneWall {
    float gap = 99;    // metres to the wall across, 99 if there is none
    bool art = false;  // painted from end to end
  };
  // For each wall of a building; only those marked FC_REAR are filled in. no: which of Houses::in(0) it is. The others count as the city was made, never as a
  // level has changed them, or changing one building would change its neighbours.
  static std::vector<LaneWall> laneWalls(const Lot &l, int no) {
    std::vector<LaneWall> o(l.p.size());
    for (size_t i = 0; i < l.p.size(); i++) {
      const vec2 a = l.p[i], b = l.p[(i + 1) % l.p.size()];
      if (l.face[i] != FC_REAR || len(b - a) < 1) continue;
      const vec2 r = norm(b - a), n{-r.y, r.x}, m = (a + b) * .5f;
      LaneWall &w = o[i];
      for (const Houses::House &h : Houses::in(0)) {
        const Lot &q = h.no == no ? l : h.lot;
        for (size_t j = 0; j < q.p.size(); j++) {
          const vec2 c = q.p[j] - m, e = q.p[(j + 1) % q.p.size()] - q.p[j];
          const float D = n.x * e.y - n.y * e.x;
          if (fabsf(D) < 1e-5f) continue;
          const float t = (c.x * e.y - c.y * e.x) / D, u = (c.x * n.y - c.y * n.x) / D;
          if (t > .05f && t < w.gap && u >= 0 && u <= 1) w.gap = t;
        }
      }
      if (w.gap > 12) continue;
      const vec2 mid = m + n * (w.gap * .5f);  // both sides of a lane come to the same answer, but for the odd wall
      const bool hosier = mid.x > 60 && mid.x < 230 && mid.y > 0 && mid.y < 180;  // the painted lanes about Flinders Lane, east of Swanston Street
      Rng r_((int)floorf(mid.x / 28) * 71 + (int)floorf(mid.y / 56) * 1009 + 40000);
      w.art = r_.chance(hosier ? .8f : .16f);
    }
    return o;
  }
  static const std::vector<std::vector<LaneWall>> &melLaneWalls() {  // of all, as the city was made
    static const std::vector<std::vector<LaneWall>> all = [] {
      std::vector<std::vector<LaneWall>> o;
      for (const Houses::House &h : Houses::in(0)) o.push_back(laneWalls(h.lot, h.no));
      return o;
    }();
    return all;
  }
  // There are kilometres of these walls, so their doors and windows are plainer than steelDoor and barWindow.
  static void laneDoor(MB &m, float x, float y) {
    m.st = S(0x2c3236, M_METAL, .5f);
    m.bbox({x - .08f, y, 0}, {x + 1.08f, y + 2.2f, .07f}, 16);
    decal(m, {x, y + .02f, .075f}, {1.0f, 0, 0}, {0, 2.1f, 0}, tSteel);
    m.st = S(0x2c3236, M_METAL, .5f);
    m.bbox({x + .36f, y + 2.6f, 0}, {x + .64f, y + 2.68f, .3f}, 16);
    m.st = S(0xffcf8a, M_GLOW, .5f, .4f);
    m.bbox({x + .43f, y + 2.53f, .1f}, {x + .57f, y + 2.6f, .24f}, 16);
  }
  static void laneWindow(MB &m, float x, float y, float w, float h, int k) {
    m.st = S(0xa89c88, M_STONE, .8f, 0, 1);
    m.bbox({x - .1f, y - .1f, 0}, {x + w + .1f, y, .09f}, 16);
    m.bbox({x - .1f, y + h, 0}, {x + w + .1f, y + h + .16f, .06f}, 16);
    m.st = S(0xffffff, M_WINDOW, .1f);
    const float u = k * 3.1f + 1;
    m.quadUV({x, y, .012f}, {x + w, y, .012f}, {x + w, y + h, .012f}, {x, y + h, .012f}, {u, .8f, u + w, .8f + h});
    m.st = S(0x1d2322, M_METAL, .6f);
    const int n = (int)(w / .16f);
    for (int i = 0; i <= n; i++) flatWall(m, x + w * i / n - .009f, x + w * i / n + .009f, y, y + h, .066f);
    for (float q : {.2f, .8f}) flatWall(m, x - .04f, x + w + .04f, y + h * q, y + h * q + .025f, .07f);
  }
  // A pipe up the wall with its brackets.
  static void lanePipe(MB &m, float x, float y0, float y1, float r, unsigned c) {
    m.st = S(c, M_METAL, .6f, 0, .1f);
    m.cyl({x, y0, r + .04f}, {x, y1, r + .04f}, r, r, 5, false);
    for (float y = y0 + 1.1f; y < std::min(y1, 14.f); y += 4.2f) m.bbox({x - r - .03f, y, 0}, {x + r + .03f, y + .05f, r * 2 + .06f}, 16);
  }
  static void laneDuct(MB &m, float x, float y0, float y1) {  // from a kitchen to above the roof
    m.st = S(0xa8aeb0, M_METAL, .45f, 0, .7f);
    m.bbox({x, y0, .06f}, {x + .52f, y1, .5f});
    m.bbox({x - .06f, y0 - .34f, 0}, {x + .58f, y0, .62f});
    m.st = S(0x7c8486, M_METAL, .5f, 0, .6f);
    for (float y = y0 + 1.3f; y < y1; y += 3.6f) m.bbox({x - .03f, y, 0}, {x + .55f, y + .06f, .53f}, 16);
  }
  static void loftDoors(MB &m, const Lot &l, float x) {  // one above the other, under a beam with a pulley
    static const unsigned K[] = {0x2f5a4a, 0x6a2a24, 0x3a4a5c, 0x6a5a40};
    const int n = std::min(l.floors, 5);
    for (int f = 0; f < n; f++) {
      const float y = l.G + f * l.F + .15f;
      m.st = S(rgb(l.trim) * .8f, M_STONE, .8f, 0, 1);
      m.bbox({x - .16f, y - .14f, 0}, {x + 1.96f, y, .22f}, 16);
      m.bbox({x - .16f, y + 2.5f, 0}, {x + 1.96f, y + 2.72f, .1f}, 16);
      m.st = S(K[l.seed & 3], M_PLAIN, .8f);
      m.bbox({x - .1f, y, 0}, {x + 1.9f, y + 2.5f, .06f}, 16);
      m.st = S(rgb(K[l.seed & 3]) * .6f, M_PLAIN, .8f);
      m.bbox({x + .87f, y, .06f}, {x + .93f, y + 2.5f, .075f}, 16);
      for (float q : {.35f, 1.9f}) m.bbox({x - .02f, y + q, .06f}, {x + 1.82f, y + q + .13f, .085f}, 16);
    }
    const float y = l.G + (n - 1) * l.F + 3.05f;
    m.st = S(0x2a2c2e, M_METAL, .6f, 0, .3f);
    m.bbox({x + .81f, y, 0}, {x + .99f, y + .24f, 1.25f});
    m.cyl({x + .9f, y - .16f, 1.08f}, {x + .9f, y, 1.08f}, .11f, .11f, 8);
    m.cyl({x + .9f, y - .8f, 1.08f}, {x + .9f, y - .16f, 1.08f}, .014f, .014f, 4, false);
  }
  // The ground floor of one wall on a lane. m: its facade, with y = 0 at the level of the house; a, r: where it starts and runs on the map;
  // at: how high the house stands.
  void melLane(MB &m, const Lot &l, int salt, float at, const LaneWall &g, size_t side, vec2 a, vec2 r, float w) {
    if (g.gap < 2 || w < 2.5f) return;
    Rng q(salt * 131 + (int)side * 17 + 3);
    const vec2 n{-r.y, r.x};
    const float out = std::min(1.f, g.gap * .4f);
    auto foot = [&](float x) {
      const vec2 p = a + r * x + n * out;
      return cellMap().floor(p.x, p.y, at + 1.5f) - at;
    };
    auto level = [&](float x0, float x1) { return std::min(foot(x0), foot(x1)); };
    auto reach = [&](float y) { return y > -1.6f && y < .7f; };  // the lane is about as high as the house stands: a door makes sense
    auto paint = [&](float x, float W, vec4 uv, float ratio, float z) {
      const float y = std::max(.12f, foot(x + W * .5f) + .12f), H = std::min(W * ratio, l.G - .2f - y);
      if (H > 1.6f) decal(m, {x + (W - H / ratio) * .5f, y, z}, {H / ratio, 0, 0}, {0, H, 0}, uv);
    };
    const int first = q.i(6);
    int hung = 0;
    if (!farView) {
      m.st = S(rgb(l.trim) * .8f, M_STONE, .8f, 0, 1);
      m.bbox({0, l.G - .06f, 0}, {w, l.G + .12f, .08f}, 16);
      const float x = q.r(.35f, .9f);
      if (l.H < 44) {
        lanePipe(m, x, foot(x), l.H, .06f, 0x5a4a40);
        if (w > 9) lanePipe(m, w - x, foot(w - x), l.H, q.r(.045f, .08f), 0x6a7074);
      }
    }
    for (float x = 1.3f; x < w - 2.2f;) {
      const float left = w - 1.2f - x, k = q.f();
      float W;
      if (g.art) {
        if (left > 6.4f && k < .55f) {
          W = std::min(left, q.r(7, 8.6f));
          paint(x, W, tMelMural[(first + hung++) % 6], 300 / 680.f, .02f);
        } else if (left > 3.4f && k < .85f) {
          W = std::min(left, q.r(5, 6.6f));
          paint(x, W, tMelScrawl[q.i(2)], 250 / 560.f, .018f);
        } else {
          W = 1.5f;
          const float y = level(x, x + 1);
          if (!farView && reach(y)) {
            laneDoor(m, x + .2f, y);
            decal(m, {x + .25f, y + .7f, .08f}, {.9f, 0, 0}, {0, .4f, 0}, tMelScrawl[q.i(2)]);
          }
        }
        x += W + q.r(.1f, .5f);
        continue;
      }
      if (farView) return;
      if (left > 3.4f && k < .3f && g.gap > 2.9f) {
        W = 3.4f;
        const float y = level(x, x + 3), H = std::min(3.1f, l.G - .5f - y);
        if (reach(y)) {
          rollGate(m, x + .15f, y, 3, H, tGate, q.chance(.3f) ? q.i(8) : -1);
          if (q.chance(.6f)) decal(m, {x + 1.2f, y + H + .06f, .35f}, {.6f, 0, 0}, {0, .3f, 0}, tMelLane[q.i(2)]);
          m.st = S(0xd8b020, M_METAL, .6f);
          for (float s : {x - .02f, x + 3.3f}) m.cyl({s, y, .3f}, {s, y + .95f, .3f}, .07f, .07f, 6);
        }
      } else if (k < .5f) {
        W = 1.7f;
        const float y = level(x, x + 1);
        if (reach(y)) laneDoor(m, x + .3f, y);
      } else if (k < .72f) {
        W = std::min(left, 3.6f);
        for (float s = x + .2f; s + 1 < x + W; s += 1.7f) laneWindow(m, s, 1.75f, 1.05f, 1.1f, q.i(40));
      } else if (k < .8f) {
        W = 1.7f;
        meters(m, x + .1f, std::max(.9f, foot(x) + .9f));
      } else if (k < .9f) {
        W = std::min(left, 4.f);
        paint(x, W, q.chance(.5f) ? tTags[q.i(8)] : tMelScrawl[q.i(2)], .42f, .018f);
      } else
        W = q.r(1.2f, 2.6f);
      x += W + q.r(.4f, 1.6f);
    }
    if (farView) return;
    if (l.use == US_LOFT && l.floors > 1 && w > 7 && g.gap > 2.8f && q.chance(.6f)) loftDoors(m, l, w * q.r(.3f, .6f));
    if (l.H < 34 && w > 5 && q.chance(.3f)) laneDuct(m, w * q.r(.12f, .85f), 3.1f, l.H + 1.4f);
  }
