// ============================================================================
//  4s. TUNNELS
//      The land has one height for each cell, so there can be no hole in it.
//      A tunnel is dug from above: its floor becomes the land, and a deck as
//      high as the hill was becomes its roof, with the same grass on it. See
//      CellMap::roofAt. Where the hill is too low for a roof the way stays
//      open, so that its ends come by themselves.
// ============================================================================
struct Tunnel {
  static constexpr float LEAST = Stroke::LEAST, MOST = 12, SHORT = 4, FAR = Stroke::FAR, STEEP = .5f;  // half its width; its length; metres up for each along
  static constexpr float ROOM = Decks::ROOM;  // what is free between the floor and the roof, so that a street fits in
  static constexpr float LAP = 1 / 8.f;       // so far the land beside it lies below the edge of the roof, or both would be drawn at the same height
  struct Cell {
    int i, j;
    float y0, y1;
    uint8_t c0, c1;  // CellMap::under
  };
  struct Plan {
    std::vector<Cell> land;
    Decks::Change roof;
    CellRect r;
    float length = 0;  // how much of it lies under a roof, along its middle
    const char *no = nullptr;
  };
  static float height(const CellMap &m, size_t c) { return (m.base.empty() ? m.y : m.base)[c]; }
  static uint8_t cover(const CellMap &m, size_t c) { return (m.under.empty() ? m.flag : m.under)[c]; }
  // From a to b, which are points of its floor; R: half its width; floor: what lies on it. All of it or nothing.
  static Plan plan(const CellMap &m, vec3 a, vec3 b, float R, int floor) {
    Plan o;
    auto no = [&](const char *s) { return o = Plan(), o.no = s, o; };
    for (vec3 p : {a, b})
      if (!(fabsf(p.x) < 4000 && fabsf(p.z) < 4000 && p.y >= -20 && p.y <= 200)) return no("that is outside the map");
    const vec3 e = flat(b - a);
    const float L = len(e);
    if (!(R >= LEAST && R <= MOST) || (floor != MC_GRASS && floor != MC_DIRT && floor != MC_PLAZA && floor != MC_STONE)) return no("that is no tunnel");
    if (!(L >= SHORT && L <= FAR)) return no("a tunnel is 4 to 200 m long");
    if (fabsf(b.y - a.y) > STEEP * L) return no("it is too steep");
    const vec3 u = e * (1 / L);
    const Shaping k(const_cast<CellMap &>(m));
    CellRect r;
    for (vec3 p : {a, b}) r.add(m.cx(p.x - R), m.cz(p.z - R)), r.add(m.cx(p.x + R), m.cz(p.z + R));
    if (r.none() || !m.on(r.i0, r.j0) || !m.on(r.i1, r.j1)) return no("that is outside the map");
    const CellRect all = r.wider(1).on(m);
    const int W = all.i1 - all.i0 + 1;
    std::vector<uint8_t> what(all.cells(), 0);  // 1: of the tunnel; 2: and it has a new roof
    std::vector<float> low(all.cells(), 0);     // its floor
    auto of = [&](int i, int j) { return (size_t)(j - all.j0) * W + (i - all.i0); };
    std::vector<const MapHouse *> house;
    for (const MapHouse &h : m.house) {
      CellRect q;
      for (const MapCorner &c : h.corner) q.add(m.cx(c.x), m.cz(c.z));
      if (q.i0 <= all.i1 && q.i1 >= all.i0 && q.j0 <= all.j1 && q.j1 >= all.j0) house.push_back(&h);
    }
    for (const Trail &t : m.place.trail)
      for (size_t n = 1; n < t.p.size(); n++)
        for (float s = 0, l = len(t.p[n] - t.p[n - 1]); s <= l; s += 1) {
          const vec2 p = t.p[n - 1] + (t.p[n] - t.p[n - 1]) * (l > 0 ? s / l : 0.f);
          const vec3 w{p.x - a.x, 0, p.y - a.z};
          if (const float q = dot(w, u); q > -2 && q < L + 2 && len(w - u * q) < R + 2) return no("a path runs there");
        }
    // metre by metre: is there a roof; and is the hill too low for one somewhere across it
    std::vector<uint8_t> along((size_t)L + 1, 0), open((size_t)L + 1, 0);
    for (int j = r.j0; j <= r.j1; j++)  // or the roof would hang into the entrance where a round hill reaches further out in the middle
      for (int i = r.i0; i <= r.i1; i++) {
        const vec3 w{k.mid(i) - a.x, 0, k.mid(j, true) - a.z};
        const float s = dot(w, u);
        if (s < 0 || s > L || len(w - u * s) > R) continue;
        float up;
        uint8_t on;
        Decks::get(m, i, j, up, on);
        if (!on && height(m, (size_t)j * m.GX + i) - CellMap::DECK - Shaping::grain(a.y + (b.y - a.y) * s / L) < ROOM) open[(size_t)s] = 1;
      }
    for (int j = r.j0; j <= r.j1; j++)
      for (int i = r.i0; i <= r.i1; i++) {
        const vec3 w{k.mid(i) - a.x, 0, k.mid(j, true) - a.z};
        const float s = dot(w, u);
        if (s < 0 || s > L || len(w - u * s) > R) continue;
        const size_t c = (size_t)j * m.GX + i;
        const float to = Shaping::grain(a.y + (b.y - a.y) * s / L), y = height(m, c);
        if (y <= to + 1 / 32.f) continue;  // it is in the open there, or somebody has dug it already
        if (m.outsideAt(i, j)) return no("that is outside the map");
        const int is = cover(m, c) & 15, now = m.flag[c] & 15;
        if (is == MC_WET) return no("there is water in the way");
        for (int q : {is, now})
          if (q == MC_ROAD || q == MC_TRACK || q == MC_WALK) return no("a street runs there");
        if (k.needed(k.mid(i), k.mid(j, true))) return no("a place that every map needs is there");
        for (const MapHouse *h : house)
          if (Shaping::inside(*h, {k.mid(i), k.mid(j, true)})) return no("a house is in the way");
        float up;
        uint8_t on;
        Decks::get(m, i, j, up, on);
        if (!on && m.deckAt(i, j)) return no("a bridge is there");
        const float top = on ? up : y;
        const bool roof = on || !open[(size_t)s];
        if (on && top - CellMap::DECK - to < ROOM) return no("it would lie too close below a deck: 5.4 m are needed");
        for (const CellMap::Columns *v : {&m.stand, &m.thin})
          for (uint32_t n = v->first[c]; n < v->first[c + 1]; n++)
            if (m.Y0 + v->run[n].b * .5f > to && (!roof || m.Y0 + v->run[n].a * .5f < top - CellMap::DECK)) return no("blocks are in the way");
        const size_t q = of(i, j);
        what[q] = 1, low[q] = to;
        o.land.push_back({i, j, y, to, cover(m, c), (uint8_t)floor});
        if (roof) along[(size_t)s] = 1;
        if (!roof || on) continue;
        what[q] = 2;
        o.roof.push_back({i, j, 0, Shaping::grain(top), 0, (uint8_t)(CellMap::soil(is) ? is : MC_STONE)});
      }
    if (o.roof.empty()) return no(std::any_of(along.begin(), along.end(), [](uint8_t q) { return q; }) ? "it is like that already"
        : "there is too little ground above it: 5.4 m are needed");
    // The roof reaches over the first cell of the hill on both sides: the wall rises within that one, from the floor to the top.
    for (int j = all.j0; j <= all.j1; j++)
      for (int i = all.i0; i <= all.i1; i++) {
        if (what[of(i, j)]) continue;
        float to = -1e9f;
        for (int d = 0; d < 9; d++)
          if (const int x = i + d % 3 - 1, z = j + d / 3 - 1; x >= all.i0 && z >= all.j0 && x <= all.i1 && z <= all.j1 && what[of(x,
              z)] == 2) to = std::max(to, low[of(x, z)]);
        if (to < -1e8f || !k.bare(i, j) || k.needed(k.mid(i), k.mid(j, true))) continue;
        const size_t c = (size_t)j * m.GX + i;
        const int is = cover(m, c) & 15, now = m.flag[c] & 15;
        if (m.deckAt(i, j) || height(m, c) - CellMap::DECK - to < ROOM || is == MC_WET || is != now || is == MC_ROAD || is == MC_TRACK
            || is == MC_WALK) continue;
        if (std::any_of(house.begin(), house.end(), [&](const MapHouse *h) { return Shaping::inside(*h, {k.mid(i), k.mid(j, true)}); })) continue;
        const float y = height(m, c);
        o.land.push_back({i, j, y, Shaping::grain(y - LAP), cover(m, c), (uint8_t)MC_STONE});
        o.roof.push_back({i, j, 0, Shaping::grain(y), 0, (uint8_t)(CellMap::soil(is) ? is : MC_STONE)});
      }
    for (const Cell &c : o.land) o.r.add(c.i, c.j);
    o.length = (float)std::count(along.begin(), along.end(), 1);
    return o;
  }
  static bool run(Shaping &k, const Plan &p) {
    if (p.no) return k.no(p.no);
    k.own();
    for (const Cell &c : p.land) {
      const size_t q = (size_t)c.j * k.m.GX + c.i;
      k.m.base[q] = c.y1, k.m.under[q] = c.c1;
    }
    Decks::set(k, p.roof, false);
    k.derive(p.r);
    return true;
  }
  // The roof as it was, or as it was made: only if all of it is still there, for half a tunnel is none.
  static bool same(const CellMap &m, const Decks::Change &c, bool again) {
    for (const Decks::Cell &q : c) {
      float y;
      uint8_t o;
      Decks::get(m, q.i, q.j, y, o);
      if (o != (again ? q.o0 : q.o1) || (o && y != (again ? q.y0 : q.y1))) return false;
    }
    return true;
  }
};
