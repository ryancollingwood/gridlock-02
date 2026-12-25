  // ---- what sets one upper front apart from the next: windows, roof edge, bay windows, balconies, dressings of the wall ----
  // upperLook decides it all from the lot and the table of the city, 13c_city_styles.inc, so that near and far agree. The layout of the city does not depend on it.
  enum UpperWin {     // goes to the M_FACADE shader with the style: see windows
    UW_PLAIN,
    UW_ARCH,
    UW_HOOD,  // brick houses: a hood over each window. The rest: a wide window between two narrow ones
    UW_PAIRS,
    UW_ROUND,   // round arches, one or two to a bay
    UW_ROUNDS,
    UW_POINTED  // Venetian Gothic
  };
  enum RoofEdge {
    RE_USUAL,  // small houses: cornice with dentils. The rest: a plain cornice
    RE_BRACKETS,
    RE_PARAPET,  // small houses: brick, raised in the middle. The rest: piers that run up past the roof
    RE_GABLE,    // small houses: a pediment on the cornice. The rest: only a band of stone
    RE_MANSARD,
    RE_BALUSTRADE,  // stone balusters between piers with urns
    RE_DATED        // a parapet that rises in the middle, with the name and the year of the house
  };
  enum WallTrim { WT_NONE, WT_QUOINS, WT_BELTS, WT_PIERS };
  struct UpperLook {
    int win = UW_PLAIN, edge = RE_USUAL, trim = WT_NONE;
    bool oriel = false, balcony = false;
  };
  static bool smallHouse(const Lot &l) { return l.use == US_TENEMENT || l.use == US_BROWNSTONE; }
  static bool hasEscape(const Lot &l, float w) { return cityStyle().escapes && l.use == US_TENEMENT && l.floors >= 3 && w > 5 && (l.seed % 5); }
  static UpperLook upperLook(const Lot &l) {
    UpperLook o;
    if (l.p.empty() || l.mat != M_FACADE || l.use == US_GARAGE || l.use == US_FIRE || l.use == US_THEATRE || l.use == US_SITE) return o;
    const vec2 at = l.p[0];
    if (!melbourne() && fabsf(at.x) < 88 && fabsf(at.y) < 62) return o;  // the old street: its near version is modelled by hand
    Rng r((int)((unsigned)lroundf(at.x * 4) * 7919u + (unsigned)lroundf(at.y * 4) * 104729u + (unsigned)l.seed * 31u) & 0x3fffffff);
    const float a = r.f(), b = r.f(), t = r.f(), p = r.f();
    const CityStyle &c = cityStyle();
    const int k = houseKind(l), st = l.style;
    o.win = c.win[k][st].at(a);
    if (smallHouse(l) || l.H > 9) o.edge = c.edge[k].at(b);
    if (smallHouse(l) || (l.floors >= 3 && (st == 1 || st == 6 || st == 7))) o.trim = c.trim[k].at(t);
    o.oriel = l.floors >= 2 && p < c.oriel[k];
    o.balcony = l.use == US_POSTWAR && p < c.balcony;
    return o;
  }
  static float bayOf(const Lot &l, const UpperLook &o) { return l.mat == M_CURTAIN ? 1.6f : smallHouse(l) && o.win != UW_PAIRS && o.win != UW_ROUNDS ? 2.6f : 3.2f; }
  static int baysIn(const Lot &l, const UpperLook &o, float W) { return std::max(1, (int)roundf(W / bayOf(l, o))); }

  // How high an arch stands over its springing at t = -1 .. 1 across the opening, as a share of its rise. As under() in the shader.
  static float archOf(int win, float t) {
    return win == UW_ARCH ? 1 - t * t : win == UW_POINTED ? sqrtf(std::max(0.f, 4 - (1 + fabsf(t)) * (1 + fabsf(t)))) * .57735f : sqrtf(std::max(0.f, 1 - t * t));
  }
  // The floor right above the shops of a small house, close up: the windows that the shader draws higher up, here with depth.
  void upperFloor(MB &m, const Lot &l, const UpperLook &o, float w, float y, int hash) {
    const int nb = baysIn(l, o, w);
    const bool two = o.win == UW_PAIRS || o.win == UW_ROUNDS;
    const float bw = w / nb, k = bw / 3.2f, sill = .9f, wh = l.style == 7 ? 1.9f : 1.85f, hw = (two ? .46f : o.win == UW_POINTED ? .56f : l.style == 7 ? .70f : .62f) * k,
                y1 = y + sill + wh;
    std::vector<Op> ops;
    for (int i = 0; i < nb; i++) {
      const float c = (i + .5f) * bw;
      if (two)
        for (float s : {-.72f, .72f}) ops.push_back({c + s * k - hw, hw * 2, 0});
      else
        ops.push_back({c - hw, hw * 2, 0});
    }
    const Finish wall = wallOf(l), stone = S(l.trim, M_STONE, .8f, 0, 1);
    m.st = wall;
    Rng r(hash);
    const bool bare = o.win == UW_ARCH || o.win == UW_HOOD || o.win >= UW_ROUND;
    band(m, 0, w, y, l.F, sill, wh, ops, l.trim, bare ? 4 : l.style == 7 ? 2 : 0, r, hash);
    if (l.skin == WS_BANDS) bandsOf(m, ops, w, y, sill, wh);
    if (!bare) return;
    for (const Op &q : ops) {
      const float c = q.x + hw;
      if (o.win == UW_HOOD) {
        m.st = stone;
        m.bbox({c - hw - .2f, y1 + .08f, 0}, {c + hw + .2f, y1 + .24f, .17f}, 16);
        for (float s : {c - hw - .14f, c + hw + .04f}) m.bbox({s, y1 - .16f, 0}, {s + .1f, y1 + .08f, .12f}, 16 | 8);
        if (l.style == 7) gable(m, c, hw + .2f, y1 + .24f, .22f, 0, .13f);
        continue;
      }
      if (o.win >= UW_ROUND) {
        const float rise = hw / k * (o.win == UW_POINTED ? 1.35f : 1), y0 = y1 - rise, g = 1 + .15f * k / hw;
        const int n = 10;
        for (int i = 0; i < n; i++) {  // as below, but the ring grows from the springing
          const float s = -cosf(PI * i / n), t = -cosf(PI * (i + 1) / n), a = c + s * hw, b = c + t * hw, ya = y0 + rise * archOf(o.win, s),
                      yb = y0 + rise * archOf(o.win, t), A = c + (a - c) * g, B = c + (b - c) * g, YA = y0 + (ya - y0) * g, YB = y0 + (yb - y0) * g;
          m.st = wall;
          m.quad({a, ya, 0}, {b, yb, 0}, {b, y1, 0}, {a, y1, 0});
          m.st = stone;
          m.quad({a, ya, .06f}, {b, yb, .06f}, {B, YB, .06f}, {A, YA, .06f});
          m.quad({a, ya, -.12f}, {b, yb, -.12f}, {b, yb, .06f}, {a, ya, .06f});
          m.quad({A, YA, .06f}, {B, YB, .06f}, {B, YB, 0}, {A, YA, 0});
        }
        for (float s : {c - hw * g, c + hw}) m.bbox({s, y + sill, 0}, {s + hw * (g - 1), y0, .06f}, 16 | 8);
        if (o.win != UW_POINTED) m.bbox({c - .1f, y1 - .05f, 0}, {c + .1f, y1 + .26f, .13f}, 16);  // the keystone
        continue;
      }
      const float rise = l.style == 7 ? .34f : .31f;
      const int n = 6;
      for (int i = 0; i < n; i++) {  // the wall over the curve, and a ring of stone round it
        const float s = -1 + 2.f * i / n, t = -1 + 2.f * (i + 1) / n, a = c + s * hw, b = c + t * hw, ya = y1 - rise * s * s, yb = y1 - rise * t * t,
                    A = c + s * (hw + .1f), B = c + t * (hw + .1f);
        m.st = wall;
        m.quad({a, ya, 0}, {b, yb, 0}, {b, y1, 0}, {a, y1, 0});
        m.st = stone;
        m.quad({a, ya, .05f}, {b, yb, .05f}, {B, yb + .2f, .05f}, {A, ya + .2f, .05f});
        m.quad({a, ya, -.12f}, {b, yb, -.12f}, {b, yb, .05f}, {a, ya, .05f});
        m.quad({A, ya + .2f, .05f}, {B, yb + .2f, .05f}, {B, yb + .2f, 0}, {A, ya + .2f, 0});
      }
    }
  }
  // Courses of cream brick between the openings of that floor, at the heights where the shader draws them higher up.
  static void bandsOf(MB &m, const std::vector<Op> &ops, float w, float y, float sill, float wh) {
    const Finish was = m.st;
    m.st = S(0xd0c1a2, M_BRICK, .9f, 0, .5f);
    for (float h : {.42f, 1.42f, 2.26f, 3.12f}) {
      float x = 0;
      if (h > sill && h < sill + wh)
        for (const Op &q : ops) {
          flatWall(m, x, q.x - .02f, y + h - .075f, y + h + .075f, .008f);
          x = q.x + q.w + .02f;
        }
      flatWall(m, x, w, y + h - .075f, y + h + .075f, .008f);
    }
    m.st = was;
  }
  // A triangle c-h .. c+h wide on a ledge at y, with a sloping top that reaches from z0 to z1.
  static void gable(MB &m, float c, float h, float y, float up, float z0, float z1) {
    m.quad({c - h, y, z1}, {c, y, z1}, {c, y + up, z1}, {c, y + up, z1});
    m.quad({c, y, z1}, {c + h, y, z1}, {c, y + up, z1}, {c, y + up, z1});
    m.quad({c - h, y, z1}, {c, y + up, z1}, {c, y + up, z0}, {c - h, y, z0});
    m.quad({c, y + up, z1}, {c + h, y, z1}, {c + h, y, z0}, {c, y + up, z0});
  }

  // A bay window with three sides, from y0 to y1.
  void oriel(MB &m, const Lot &l, float c, float y0, float y1) {
    const float D = .62f, h = .82f, o = 1.24f, u = l.seed * 64.f + 32, v = 2 * l.F - l.G;
    const vec2 p[4] = {{c - o, 0}, {c - h, D}, {c + h, D}, {c + o, 0}};
    auto at = [](vec2 q, float y) { return vec3{q.x, y, q.y}; };
    m.st = S(l.wall, l.mat, .9f, 0, facadeParam(l.style, 0, l.skin));
    for (int i = 0; i < 3; i++)
      m.quadUV(at(p[i], y0), at(p[i + 1], y0), at(p[i + 1], y1), at(p[i], y1), {u + i * 3.2f, y0 + v, u + i * 3.2f + 3.2f, y1 + v});
    m.st = S(l.trim, M_STONE, .8f, 0, 1);
    const vec2 q[4] = {{c - .5f, 0}, {c - .3f, .05f}, {c + .3f, .05f}, {c + .5f, 0}},
               e[4] = {{c - o - .07f, 0}, {c - h - .04f, D + .07f}, {c + h + .04f, D + .07f}, {c + o + .07f, 0}};
    for (int i = 0; i < 3; i++) {
      m.quad(at(q[i], y0 - .6f), at(q[i + 1], y0 - .6f), at(p[i + 1], y0), at(p[i], y0));  // the corbel
      m.quad(at(e[i], y1), at(e[i + 1], y1), at(e[i + 1], y1 + .2f), at(e[i], y1 + .2f));
      if (!farView)
        for (float y = l.G + l.F; y < y1 - 1; y += l.F)
          if (y > y0 + 1) m.quad(at(e[i], y - .1f), at(e[i + 1], y - .1f), at(e[i + 1], y + .1f), at(e[i], y + .1f));
    }
    m.quad(at(e[1], y1 + .2f), at(e[2], y1 + .2f), at(e[3], y1 + .2f), at(e[0], y1 + .2f));
    if (!farView) m.quad(at(e[0], y1), at(e[3], y1), at(e[2], y1), at(e[1], y1));
  }

  // What stands out from the wall of windows, y0 to y1, of one side of a tier.
  void upperDress(MB &m, const Lot &l, const UpperLook &o, float w, float y0, float y1, bool ground) {
    if (w < 4) return;
    const bool small = smallHouse(l);
    const int nb = baysIn(l, o, w);
    const float bw = w / nb;
    const Finish stone = S(l.trim, M_STONE, .8f, 0, 1);
    if (!farView && o.trim == WT_QUOINS) {
      m.st = stone;
      int i = 0;
      for (float y = y0 + .2f; y + .5f < y1 - .3f; y += .5f, i++) {
        const float d = i & 1 ? .24f : .36f;
        m.bbox({0, y, 0}, {d, y + .46f, .04f}, 16 | 1);
        m.bbox({w - d, y, 0}, {w, y + .46f, .04f}, 16 | 2);
      }
    }
    if (!farView && o.trim == WT_BELTS) {
      m.st = stone;
      const int step = small ? 1 : 3;
      for (float y = l.G + step * l.F; y < y1 - 1; y += step * l.F)
        if (y > y0 + .5f) m.bbox({0, y + .1f, 0}, {w, y + .28f, .08f}, 16 | 3);
    }
    if (o.trim == WT_PIERS && (small || !farView)) {
      m.st = small ? stone : S(l.wall, wallOf(l).mat, .9f, 0, .5f);
      const float d = small ? .09f : .16f, h = small ? .28f : .18f;
      const int step = small ? nb : 2;
      for (int i = 0; i <= nb; i += step) {
        const float x = i * bw, a = std::max(0.f, x - h), b = std::min(w, x + h);
        if (farView)
          flatWall(m, a, b, y0, y1, d);
        else
          m.bbox({a, y0 + .16f, 0}, {b, y1, d}, 16 | 12);
      }
    }
    if (!ground) return;
    if (o.oriel && w > 5.4f && w < 14 && !hasEscape(l, w)) {
      const float from = l.use == US_BROWNSTONE ? l.G + .75f : l.G + l.F + .5f;
      const float in = std::max(bw * .5f, 1.35f);  // over the first or the last window, and clear of the neighbours
      if (y1 - .75f - from > 2.4f) oriel(m, l, l.seed & 1 ? in : w - in, from, y1 - .75f);
    }
    if (o.balcony && w > 9) {
      int left = 3;
      for (int i = 1; i < nb && left; i += 3, left--) {
        const float a = i * bw + .12f, b = (i + 1) * bw - .12f, D = 1.15f;
        for (float y = l.G + 2 * l.F; y < y1 - 2; y += l.F) {
          if (!farView) {
            m.st = S(0xb4b2aa, M_STONE, .8f, 0, 1);
            m.bbox({a, y - .02f, 0}, {b, y + .14f, D}, 16);
          }
          m.st = S(0xffffff, M_SIGN, .6f);
          m.quadUV({a, y + .14f, D}, {b, y + .14f, D}, {b, y + 1.1f, D}, {a, y + 1.1f, D}, tRail);
          if (farView) continue;
          vec4 e = tRail;
          e.z = lerp(e.x, e.z, .4f);
          m.quadUV({a, y + .14f, 0}, {a, y + .14f, D}, {a, y + 1.1f, D}, {a, y + 1.1f, 0}, e);
          m.quadUV({b, y + .14f, D}, {b, y + .14f, 0}, {b, y + 1.1f, 0}, {b, y + 1.1f, D}, e);
        }
      }
    }
  }

  // The street side of a roof; y = 0 is the roof, ph the height of the parapet. A mansard stands in its place.
  void mansard(MB &m, const Lot &l, float w, const UpperLook &o) {
    static const unsigned slate[] = {0x3c4048, 0x4a4a4e, 0x4a3c3a, 0x3a4640};
    const float h = 1.95f, d = .85f;
    const Finish roof = S(slate[l.seed % 4], M_ROOF, .8f), wood = S(l.trim, M_PLAIN, .7f);
    m.st = roof;
    m.quad({0, .1f, .05f}, {w, .1f, .05f}, {w, h, -d}, {0, h, -d});
    m.quad({w, 0, -d}, {0, 0, -d}, {0, h, -d}, {w, h, -d});
    m.quad({0, 0, -d}, {0, 0, .05f}, {0, .1f, .05f}, {0, h, -d});
    m.quad({w, 0, .05f}, {w, 0, -d}, {w, h, -d}, {w, .1f, .05f});
    m.st = wood;
    if (farView)
      m.quad({0, -.2f, .02f}, {w, -.2f, .02f}, {w, .14f, .4f}, {0, .14f, .4f});
    else {
      m.bbox({-.03f, -.22f, 0}, {w + .03f, .02f, .2f}, 16);
      m.bbox({-.08f, .02f, 0}, {w + .08f, .16f, .42f}, 16);
      m.bbox({0, h - .05f, -d - .05f}, {w, h + .07f, -d + .1f});
    }
    const int nb = baysIn(l, o, w);
    for (int i = 0; i < nb; i++) {
      const float x = (i + .5f) * w / nb, a = x - .46f, b = x + .46f;
      m.st = wood;
      if (farView)
        flatWall(m, a, b, .3f, 1.62f, 0);
      else {
        m.bbox({a, .16f, -d}, {b, 1.5f, 0}, 16 | 4);
        gable(m, x, .56f, 1.5f, .3f, -d, .06f);
        m.quad({a - .1f, 1.5f, -.05f}, {b + .1f, 1.5f, -.05f}, {b + .1f, 1.5f, .06f}, {a - .1f, 1.5f, .06f});
      }
      m.st = S(0xffffff, M_WINDOW, .1f);
      const float u = i * 3.1f + 1.2f + l.seed * 31.f;
      m.quadUV({x - .32f, .38f, .014f}, {x + .32f, .38f, .014f}, {x + .32f, 1.38f, .014f}, {x - .32f, 1.38f, .014f}, {u, .9f, u + .64f, 1.9f});
      if (farView) continue;
      m.st = S(0xd8d2c4, M_PLAIN, .5f);
      m.bbox({x - .32f, .86f, 0}, {x + .32f, .9f, .03f}, 19);
    }
  }
  void roofEdge(MB &m, const Lot &l, const UpperLook &o, float w, float ph) {
    if (o.edge == RE_BALUSTRADE || o.edge == RE_DATED) return melParapet(m, l, o, w, ph);
    const Finish paint = S(l.trim, M_PLAIN, .7f), stone = S(rgb(l.trim) * .95f, M_STONE, .8f, 0, 1);
    if (!smallHouse(l)) {
      if (l.mat != M_FACADE || l.style == 4 || l.style == 2) return;
      if (o.edge == RE_PARAPET) {
        const int nb = baysIn(l, o, w);
        m.st = S(rgb(l.wall) * 1.04f, M_STONE, .9f, 0, .5f);
        for (int i = 0; i <= nb; i += 2) {
          const float x = i * w / nb, a = std::max(0.f, x - .26f), b = std::min(w, x + .26f), h = ph + (i % 4 ? .35f : .8f);
          if (farView)
            flatWall(m, a, b, -1, h, .12f);
          else
            m.bbox({a, -1, -.3f}, {b, h, .16f}, 4);
        }
        return;
      }
      if (farView) {
        if (o.edge != RE_BRACKETS) return;
        m.st = stone;
        m.quad({0, -.2f, .02f}, {w, -.2f, .02f}, {w, .34f, .7f}, {0, .34f, .7f});
        return;
      }
      if (o.edge == RE_GABLE) {
        m.bbox({0, -.45f, 0}, {w, -.05f, .07f}, 16);
        return;
      }
      if (o.edge == RE_BRACKETS) {
        m.st = stone;
        m.bbox({-.05f, -.5f, 0}, {w + .05f, .08f, .16f}, 16);
        m.bbox({-.12f, .08f, 0}, {w + .12f, .34f, .72f}, 16);
        const int n = std::max(3, (int)(w / 1.3f));
        for (int i = 0; i <= n; i++) {
          const float x = lerp(.2f, w - .2f, (float)i / n);
          m.bbox({x - .11f, -.22f, .16f}, {x + .11f, .08f, .58f}, 16 | 8);
        }
        return;
      }
      m.bbox({-.05f, -.3f, 0}, {w + .05f, .05f, .3f}, 16);
      m.bbox({-.1f, .05f, 0}, {w + .1f, .22f, .45f}, 16);
      return;
    }
    const float c = w * .5f, gh = std::min(w * .26f, 1.9f);
    if (o.edge == RE_PARAPET) {
      const float h = ph + .7f, a = c - gh, b = c + gh;
      m.st = wallOf(l);
      if (farView)
        flatWall(m, a, b, ph, h);
      else {
        m.bbox({a, ph + .08f, -.28f}, {b, h, 0}, 12);
        m.st = stone;
        m.bbox({a - .06f, h, -.32f}, {b + .06f, h + .1f, .05f});
        m.bbox({0, -.22f, 0}, {w, -.08f, .07f}, 16);
        m.bbox({c - .5f, ph - .35f, 0}, {c + .5f, ph + .4f, .04f}, 16);  // a stone for the name of the house
        for (float x : {.3f, w - .3f}) {
          m.bbox({x - .16f, ph + .08f, -.2f}, {x + .16f, ph + .3f, .02f}, 4);
          m.box({x, ph + .42f, -.09f}, {.11f, .12f, .11f}, 4);
        }
      }
      return;
    }
    m.st = paint;
    if (farView) {
      const float lo = o.edge == RE_BRACKETS ? -.5f : -.1f, z = o.edge == RE_BRACKETS ? .74f : .6f;
      m.quad({0, lo, .02f}, {w, lo, .02f}, {w, .45f, z}, {0, .45f, z});
      if (o.edge == RE_GABLE) gable(m, c, gh, .46f, .85f, -.05f, .5f);
      return;
    }
    if (o.edge == RE_BRACKETS) {
      m.bbox({-.03f, -.52f, 0}, {w + .03f, .12f, .1f}, 16);
      m.bbox({-.1f, .12f, 0}, {w + .1f, .34f, .66f}, 16);
      m.bbox({-.14f, .34f, -.05f}, {w + .14f, .46f, .76f});
      const int n = std::max(2, (int)roundf(w / 2.1f));
      for (int i = 0; i <= n; i++) {
        const float x = lerp(.16f, w - .16f, (float)i / n);
        m.st = paint;
        m.bbox({x - .1f, -.14f, .1f}, {x + .1f, .12f, .56f}, 16 | 8);
        m.bbox({x - .1f, -.5f, .1f}, {x + .1f, -.14f, .3f}, 16 | 8);
        if (i == n) break;
        const float e = lerp(.16f, w - .16f, (i + 1.f) / n);
        m.st = S(rgb(l.trim) * .78f, M_PLAIN, .7f);
        flatWall(m, x + .3f, e - .3f, -.38f, -.02f, .106f);
      }
      return;
    }
    m.bbox({-.03f, -.25f, 0}, {w + .03f, .1f, .22f}, 16);
    m.bbox({-.08f, .1f, 0}, {w + .08f, .36f, .5f}, 16);
    m.bbox({-.1f, .36f, -.05f}, {w + .1f, .46f, .64f});
    const int nd = std::max(3, (int)(w / .8f));
    for (int k = 0; k <= nd; k++) {
      const float x = lerp(.12f, w - .12f, (float)k / nd);
      m.bbox({x - .08f, -.2f, .22f}, {x + .08f, .1f, .44f}, 16 | 8);
    }
    if (o.edge == RE_GABLE) {
      gable(m, c, gh, .46f, .85f, -.05f, .5f);
      m.quad({c + gh, .46f, -.05f}, {c, .46f, -.05f}, {c, 1.31f, -.05f}, {c, 1.31f, -.05f});
      m.quad({c, .46f, -.05f}, {c - gh, .46f, -.05f}, {c, 1.31f, -.05f}, {c, 1.31f, -.05f});
      m.st = S(rgb(l.trim) * .78f, M_PLAIN, .7f);
      m.quad({c - gh * .62f, .56f, .506f}, {c + gh * .62f, .56f, .506f}, {c, 1.09f, .506f}, {c, 1.09f, .506f});
    }
  }
