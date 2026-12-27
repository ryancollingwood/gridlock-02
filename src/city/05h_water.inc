// ============================================================================
//  4m. WATER AS A WHOLE
//      The brush changes water a dab at a time (Shaping::stroke). Here is what
//      somebody does with a whole pond: take it away, or let it stand higher or
//      lower. How high water stands is in CellMap::pool, and the land below it
//      is its bed, in CellMap::base.
// ============================================================================
struct Pond {
  static const int MOST = 40000;  // cells: a lake of 200 x 200 m. A river of the city is more than that, and stays
  CellRect r;
  std::vector<uint32_t> cell;
  int surface = 0;     // in steps of 1 / CellMap::WET m
  bool large = false;  // more than MOST: then the cells are only some of it

  static bool wet(const CellMap &m, size_t c) { return ((m.under.empty() ? m.flag : m.under)[c] & 15) == MC_WET; }
  // Everything that is connected with the water at p, side by side, and stands as high. Nothing where there is none.
  static Pond at(const CellMap &m, vec2 p) {
    Pond o;
    const Shaping k(const_cast<CellMap &>(m));
    const int i0 = m.cx(p.x), j0 = m.cz(p.y);
    if (!k.bare(i0, j0) || !wet(m, (size_t)j0 * m.GX + i0)) return o;
    o.surface = m.surface((size_t)j0 * m.GX + i0);
    std::vector<uint8_t> seen(m.y.size(), 0);
    auto add = [&](int i, int j) {
      if (!m.on(i, j)) return;
      const size_t c = (size_t)j * m.GX + i;
      if (seen[c] || !wet(m, c) || m.surface(c) != o.surface || !k.bare(i, j)) return;
      seen[c] = 1, o.cell.push_back((uint32_t)c), o.r.add(i, j);
    };
    add(i0, j0);
    for (size_t n = 0; n < o.cell.size() && !o.large; n++) {
      const int i = (int)(o.cell[n] % (uint32_t)m.GX), j = (int)(o.cell[n] / (uint32_t)m.GX);
      add(i - 1, j), add(i + 1, j), add(i, j - 1), add(i, j + 1);
      o.large = o.cell.size() > (size_t)MOST;
    }
    return o;
  }
  // Land again, as high as the water was, with the cover that is most common around it.
  static bool drain(Shaping &k, vec2 p) {
    k.own();
    CellMap &m = k.m;
    const Pond o = at(m, p);
    if (o.cell.empty()) return k.no("there is no water");
    if (o.large) return k.no("it is too large to be taken away at once");
    static const int KIND[] = {MC_GRASS, MC_DIRT, MC_PLAZA, MC_STONE};
    int n[MC_COUNT] = {}, best = MC_GRASS;
    for (const uint32_t c : o.cell) {
      const int i = (int)(c % (uint32_t)m.GX), j = (int)(c / (uint32_t)m.GX);
      for (int a = -1; a <= 1; a++)
        for (int b = -1; b <= 1; b++)
          if (m.on(i + a, j + b)) n[m.under[(size_t)(j + b) * m.GX + i + a] & 15]++;
    }
    for (const int q : KIND)
      if (n[q] > n[best]) best = q;
    for (const uint32_t c : o.cell) {
      float &h = m.base[c];
      h = Shaping::grain(clampf(m.own(c) ? m.surface(c) / (float)CellMap::WET : h < -3 ? 0 : h + CellMap::POOL, -20, 200));
      m.under[c] = (uint8_t)((m.under[c] & ~(15 | CellMap::CLEAR)) | best);
      m.setPool(c, CellMap::AS_BEFORE);
    }
    k.derive(o.r);
    return true;
  }
  // Higher or lower. The bed stays, but where the water would be too shallow it goes down: a pond that is lowered stays a pond.
  static bool stand(Shaping &k, vec2 p, int to) {
    if (to < CellMap::WET_LOW + CellMap::SHALLOW || to > CellMap::WET_HIGH) return k.no("water cannot stand at that height");
    k.own();
    CellMap &m = k.m;
    const Pond o = at(m, p);
    if (o.cell.empty()) return k.no("there is no water");
    if (o.large) return k.no("it is too large to be changed at once");
    if (o.surface == to) return k.no("it stands at that height already");
    for (const uint32_t c : o.cell)
      if (CellMap::above(m.base[c], to) > CellMap::DEEP) return k.no("it would be deeper than 30 m");
    for (const uint32_t c : o.cell) {
      if (CellMap::above(m.base[c], to) < CellMap::SHALLOW) m.base[c] = CellMap::bed(to, m.base[c]);
      if (CellMap::holds(m.base[c], to)) m.setSurface(c, to);
    }
    k.derive(o.r);
    return true;
  }
};
