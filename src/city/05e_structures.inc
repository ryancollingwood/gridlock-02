// ============================================================================
//  4j. STRUCTURES
//      What stands on a map that came out of blocks: columns of them, in which
//      nothing says where one building ends, and houses that were made of the
//      plain ones. Here one of them is found from a point on it, and taken
//      away. Taking back is up to MapRoom, which keeps the columns.
//
//      The same point on the same map finds the same structure on every
//      computer, so that a step says no more than where it was.
// ============================================================================
struct Structure {
  enum Kind { NOTHING, BLOCKS, HOUSE };
  static const int MOST = 60000, FENCE = 3;  // runs that can be taken away at once, wherever on it one points; how far what is thin goes along with it
  typedef CellMap::Columns Columns;
  int kind = NOTHING, house = 0;  // house: its number
  bool large = false;             // more than can be taken away at once
  CellRect r;
  std::vector<uint8_t> in;        // 1 for every cell of r that it stands on
  std::vector<uint32_t> run[2];   // what goes of the columns that stand and of those that are thin, in order
  float y0 = 0, y1 = 0;           // how high it stands
  bool has(int i, int j) const { return i >= r.i0 && j >= r.j0 && i <= r.i1 && j <= r.j1 && in[(size_t)(j - r.j0) * (r.i1 - r.i0 + 1) + (i - r.i0)]; }

  // The parts of one building of the model share its number b; one of the editor stands for itself.
  static bool together(const MapHouse &a, const MapHouse &b) { return a.id == b.id || (!a.made && !b.made && a.b == b.b); }
  // What is at that point, or else within half a metre above or below it.
  static Structure at(const CellMap &m, vec3 p) {
    Structure o;
    const int i = m.cx(p.x), j = m.cz(p.z);
    if (m.outsideAt(i, j)) return o;
    const float h = (p.y - m.Y0) * 2;
    for (int near = 0; near < 2; near++)
      for (int k = 0; k < 2; k++) {
        const Columns &c = k ? m.thin : m.stand;
        for (uint32_t n = c.first[j * m.GX + i]; n < c.first[j * m.GX + i + 1]; n++)
          if (h >= c.run[n].a - near && h <= c.run[n].b + near) return o.follow(m, k, i, j, n), o;
      }
    for (const MapHouse &q : m.house)
      if (p.y > q.y - 4 && p.y < q.y + q.h + 1 && fabsf(q.corner[0].x - p.x) < 200 && fabsf(q.corner[0].z - p.z) < 200 && Shaping::inside(q, {p.x, p.z})) {
        o.building(m, q);
        break;
      }
    return o;
  }
  void building(const CellMap &m, const MapHouse &h) {
    kind = HOUSE, house = h.id, y0 = h.y, y1 = h.y + h.h;
    std::vector<const MapHouse *> all;
    for (const MapHouse &q : m.house)
      if (together(h, q)) {
        all.push_back(&q);
        y0 = std::min(y0, q.y), y1 = std::max(y1, q.y + q.h);
        for (const MapCorner &c : q.corner) r.add(m.cx(c.x), m.cz(c.z));
      }
    r = r.on(m);
    if (r.none() || r.cells() > (size_t)MOST * 4) return large = true, r = CellRect(), void();
    in.assign(r.cells(), 0);
    size_t n = 0;
    for (int j = r.j0; j <= r.j1; j++)
      for (int i = r.i0; i <= r.i1; i++, n++)
        for (const MapHouse *q : all)
          if (Shaping::inside(*q, {m.X0 + i + .5f, m.Z0 + j + .5f})) in[n] = 1;
  }
  // From one run to all that touch it side by side. Hedges are no part of a building. What is thin, such as railings, goes along where it touches the walls,
  // but only a few metres: a fence would lead to the next house.
  void follow(const CellMap &m, int k0, int i0, int j0, uint32_t n0) {
    struct Step {
      int k, i, j;
      uint32_t n;
      int far;
    };
    kind = BLOCKS;
    std::vector<uint8_t> seen[2] = {std::vector<uint8_t>(m.stand.run.size(), 0), std::vector<uint8_t>(m.thin.run.size(), 0)};
    std::vector<Step> todo{{k0, i0, j0, n0, 0}};
    seen[k0][n0] = 1;
    std::vector<std::pair<int, int>> cell;
    auto side = [&](const Step &s, int k, int i, int j, int far) {
      if (m.outsideAt(i, j)) return;
      const Columns &c = k ? m.thin : m.stand;
      const CellMap::Run &a = (s.k ? m.thin : m.stand).run[s.n];
      for (uint32_t n = c.first[j * m.GX + i]; n < c.first[j * m.GX + i + 1]; n++) {
        const CellMap::Run &b = c.run[n];
        if (seen[k][n] || b.a > a.b + 1 || a.a > b.b + 1 || (a.m == MM_HEDGE) != (b.m == MM_HEDGE)) continue;
        seen[k][n] = 1;
        todo.push_back({k, i, j, n, far});
      }
    };
    for (size_t t = 0; t < todo.size() && !large; t++) {  // the nearest first, so that `far` is the shortest way
      const Step s = todo[t];
      if (todo.size() > (size_t)MOST) large = true;
      r.add(s.i, s.j);
      cell.push_back({s.i, s.j});
      run[s.k].push_back(s.n);
      const CellMap::Run &a = (s.k ? m.thin : m.stand).run[s.n];
      y0 = t ? std::min(y0, m.Y0 + a.a * .5f) : m.Y0 + a.a * .5f, y1 = t ? std::max(y1, m.Y0 + a.b * .5f) : m.Y0 + a.b * .5f;
      const bool all = k0 == 1;  // it began at something thin: then it is a fence, and all of it goes
      for (int b = -1; b <= 1; b++)
        for (int c = -1; c <= 1; c++) {
          if (!s.k && (!b || !c)) side(s, 0, s.i + b, s.j + c, 0);
          if (all || (s.k ? s.far < FENCE : true)) side(s, 1, s.i + b, s.j + c, s.k ? s.far + 1 : 1);
        }
    }
    if (large) return r = CellRect(), run[0].clear(), run[1].clear(), void();
    in.assign(r.cells(), 0);
    for (const auto &q : cell) in[(size_t)(q.second - r.j0) * (r.i1 - r.i0 + 1) + (q.first - r.i0)] = 1;
    for (auto &v : run) std::sort(v.begin(), v.end());
  }

  // ---- the columns of a rectangle, to be put back ----
  struct Cut {
    std::vector<uint16_t> n;  // runs in every cell: CellMap::HIGHEST at the most
    std::vector<CellMap::Run> run;
  };
  static Cut cut(const Columns &c, int GX, const CellRect &r) {
    Cut o;
    for (int j = r.j0; j <= r.j1; j++)
      for (int i = r.i0; i <= r.i1; i++) {
        const uint32_t a = c.first[j * GX + i], b = c.first[j * GX + i + 1];
        o.n.push_back((uint16_t)(b - a));
        o.run.insert(o.run.end(), c.run.begin() + a, c.run.begin() + b);
      }
    return o;
  }
  static void put(Columns &c, int GX, const CellRect &r, const Cut &q) {
    Columns o;
    o.first.reserve(c.first.size()), o.run.reserve(c.run.size() + q.run.size());
    size_t cell = 0, at = 0;
    for (size_t k = 0; k + 1 < c.first.size(); k++) {
      const int i = (int)(k % (size_t)GX), j = (int)(k / (size_t)GX);
      o.first.push_back((uint32_t)o.run.size());
      if (i < r.i0 || i > r.i1 || j < r.j0 || j > r.j1)
        o.run.insert(o.run.end(), c.run.begin() + c.first[k], c.run.begin() + c.first[k + 1]);
      else {
        o.run.insert(o.run.end(), q.run.begin() + (long)at, q.run.begin() + (long)(at + q.n[cell]));
        at += q.n[cell++];
      }
    }
    o.first.push_back((uint32_t)o.run.size());
    c = std::move(o);
  }
  static void without(Columns &c, const std::vector<uint32_t> &gone) {
    if (gone.empty()) return;
    std::vector<uint32_t> first;
    first.reserve(c.first.size());
    size_t g = 0, to = 0;
    for (size_t k = 0; k + 1 < c.first.size(); k++) {
      first.push_back((uint32_t)to);
      for (uint32_t n = c.first[k]; n < c.first[k + 1]; n++) {
        if (g < gone.size() && gone[g] == n)
          g++;
        else
          c.run[to++] = c.run[n];
      }
    }
    first.push_back((uint32_t)to);
    c.run.resize(to);
    c.first = std::move(first);
  }

  // ---- taking it away ----
  CellRect land(const CellMap &m) const { return r.wider(1).on(m); }  // where the ground may get another cover
  // The ground below a building was never seen, so it has no cover of its own: from now on it is paved.
  static bool take(Shaping &k, vec3 p) {
    CellMap &m = k.m;
    const Structure s = at(m, p);
    if (!s.kind) return k.no("nothing stands there");
    if (s.large) return k.no("it is too large to be taken away at once");
    k.own();
    if (s.kind == HOUSE) {
      const MapHouse h = m.house[(size_t)CellMap::find(m.house, s.house)];
      m.house.erase(std::remove_if(m.house.begin(), m.house.end(), [&](const MapHouse &q) { return together(h, q); }), m.house.end());
    } else
      without(m.stand, s.run[0]), without(m.thin, s.run[1]);
    const CellRect r = s.land(m);
    for (int j = r.j0; j <= r.j1; j++)
      for (int i = r.i0; i <= r.i1; i++) {
        bool near = false;
        for (int b = -1; b <= 1; b++)
          for (int a = -1; a <= 1; a++) near |= s.has(i + a, j + b);
        uint8_t &f = m.under[j * m.GX + i];
        if (near && (f & 15) == MC_NONE && k.bare(i, j)) f = (uint8_t)((f & ~15) | MC_PLAZA);
      }
    k.derive(r);
    k.changed.add(r);
    return true;
  }
};
