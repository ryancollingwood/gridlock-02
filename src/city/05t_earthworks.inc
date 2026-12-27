// ============================================================================
//  4t. BLOCK TOOLS ON LAND
//      What the tools for blocks do to the ground: a box or a round is cut or
//      filled, a cell goes up or down, one kind of ground becomes another, a
//      pit is closed. The land has one height for each cell, so all of them
//      say how high it is, and never what is inside it. For a hole through a
//      hill see 05s_tunnels.inc.
//
//      They leave alone what a part of land does: see LandPart::open.
// ============================================================================
struct Earth {
  // CUT: down to lo. FILL: up to hi. PAINT: another cover. All three in q, whose own heights do not count. CELLS: some cells, by so many metres. SWAP: all of
  // one cover on the map. TOUCH: all of one cover that hangs together. HOLE: a pit is filled up to its rim.
  enum Work { CUT, FILL, PAINT, CELLS, SWAP, TOUCH, HOLE, WORKS };
  static const int MOST = 60000, PIT = 20000;  // cells that can hang together; and those of a pit, with what one has to look at to find its rim
  struct Job {
    int work = CUT;
    Blocks::Region q;
    float lo = 0, hi = 0, lift = 0;
    int cover = 0, from = 0;  // 0: it stays as it is
    vec2 at;
    std::vector<vec2> cell;
  };
  struct Cell {
    int i, j;
    float y;
    uint8_t c;
  };
  struct Plan {
    std::vector<Cell> cells;
    CellRect r;
    size_t left = 0;  // cells that stay as they are, because of what is there
    float up = 0;     // HOLE: how high its rim is
    const char *no = nullptr;
  };
  static bool ground(int c) { return c == MC_GRASS || c == MC_DIRT || c == MC_PLAZA || c == MC_STONE; }
  static float height(const CellMap &m, size_t c) { return Tunnel::height(m, c); }
  static Plan plan(const Shaping &k, const Job &t) {
    const CellMap &m = k.m;
    Plan o;
    auto no = [&](const char *s) { return o = Plan(), o.no = s, o; };
    if ((t.cover && !ground(t.cover)) || t.work < 0 || t.work >= WORKS) return no("there is no such ground");
    const bool paints = t.work == PAINT || t.work == SWAP || t.work == TOUCH;
    if (paints && !t.cover) return no("there is no such ground");
    // One cell gets that height, if it may.
    auto put = [&](int i, int j, float y, int cover) {
      const size_t c = (size_t)j * m.GX + i;
      if (!LandPart::open(k, i, j)) return void(o.left++);
      const uint8_t was = Tunnel::cover(m, c), is = cover ? (uint8_t)((was & ~15) | cover) : was;
      y = Shaping::grain(clampf(y, -20, 200));
      if (y == height(m, c) && is == was) return;
      o.cells.push_back({i, j, y, is}), o.r.add(i, j);
    };
    const char *none = "it is like that already";
    if (t.work <= PAINT) {
      if (const char *s = t.q.no()) return no(s);
      if (t.work != PAINT && !(t.lo >= -20 && t.hi <= 400 && t.lo < t.hi)) return no("the ground can lie between -20 and 200 m");
      const CellRect r = t.q.cells(m);
      if (r.none()) return no("that is outside the map");
      for (int j = r.j0; j <= r.j1; j++)
        for (int i = r.i0; i <= r.i1; i++) {
          if (!t.q.has(m, i, j)) continue;
          const float y = height(m, (size_t)j * m.GX + i);
          if (t.work == CUT && y > t.hi && LandPart::open(k, i, j)) return no("ground would be left above it: make it higher, or dig a tunnel");
          if (t.work == CUT ? y <= t.lo : t.work == FILL ? y >= t.hi : false) continue;  // nothing to be done, so its cover stays, too
          put(i, j, t.work == CUT ? t.lo : t.work == FILL ? t.hi : y, t.cover);
        }
      if (o.cells.empty() && !o.left && t.work != PAINT) none = t.work == CUT ? "there is no ground in it" : "the ground is higher than that already";
    } else if (t.work == CELLS) {
      if (!(fabsf(t.lift) <= 5) || (t.lift == 0 && !t.cover)) return no("that changes nothing");
      std::vector<std::pair<int, int>> v;
      for (vec2 p : t.cell)
        if (m.on(m.cx(p.x), m.cz(p.y))) v.push_back({m.cz(p.y), m.cx(p.x)});
      std::sort(v.begin(), v.end()), v.erase(std::unique(v.begin(), v.end()), v.end());  // each of them once
      if (v.empty()) return no("that is outside the map");
      for (const auto &q : v) put(q.second, q.first, height(m, (size_t)q.first * m.GX + q.second) + t.lift, t.cover);
    } else if (t.work == SWAP) {
      if (!ground(t.from)) return no("there is no such ground");
      if (t.from == t.cover) return no(none);
      for (int j = 0; j < m.GZ; j++)
        for (int i = 0; i < m.GX; i++)
          if (const size_t c = (size_t)j * m.GX + i; !m.outsideAt(i, j) && (Tunnel::cover(m, c) & 15) == t.from) put(i, j, height(m, c), t.cover);
      if (o.cells.empty()) none = "there is none of that ground";
    } else {
      const int i0 = m.cx(t.at.x), j0 = m.cz(t.at.y);
      if (!m.on(i0, j0) || m.outsideAt(i0, j0)) return no("that is outside the map");
      if (t.work == TOUCH) touch(k, t, i0, j0, put, o);
      else pit(k, t, i0, j0, put, o);
      if (o.no) return no(o.no);
    }
    if (o.cells.empty()) return no(o.left ? "water, blocks, streets and places that every map needs stay as they are" : none);
    return o;
  }
  template <class F>
  static void each(const CellMap &m, uint32_t c, F &&f) {  // of the four beside it
    const int i = (int)(c % (uint32_t)m.GX), j = (int)(c / (uint32_t)m.GX);
    static const int D[4][2] = {{0, -1}, {-1, 0}, {1, 0}, {0, 1}};
    for (const auto &d : D) f(i + d[0], j + d[1]);
  }
  template <class F>
  static void touch(const Shaping &k, const Job &t, int i0, int j0, F &&put, Plan &o) {
    const CellMap &m = k.m;
    const uint32_t c0 = (uint32_t)j0 * (uint32_t)m.GX + (uint32_t)i0;
    const int is = Tunnel::cover(m, c0) & 15;
    if (!ground(is)) return void(o.no = "that is no ground which can be changed");
    if (is == t.cover) return void(o.no = "it is like that already");
    std::vector<uint8_t> seen((size_t)m.GX * m.GZ, 0);
    std::vector<uint32_t> todo{c0};
    seen[c0] = 1;
    for (size_t n = 0; n < todo.size(); n++) {
      if (todo.size() > (size_t)MOST) return void(o.no = "too much ground of that kind hangs together there");
      each(m, todo[n], [&](int i, int j) {
        const size_t c = (size_t)j * m.GX + i;
        if (!m.on(i, j) || m.outsideAt(i, j) || seen[c] || (Tunnel::cover(m, c) & 15) != is) return;
        seen[c] = 1, todo.push_back((uint32_t)c);
      });
    }
    std::sort(todo.begin(), todo.end());
    for (uint32_t c : todo) put((int)(c % (uint32_t)m.GX), (int)(c / (uint32_t)m.GX), height(m, c), t.cover);
  }
  // As water would fill it: from the lowest cell beside it on, until it runs over. A dip in its floor is no pit of its own.
  template <class F>
  static void pit(const Shaping &k, const Job &t, int i0, int j0, F &&put, Plan &o) {
    static constexpr float SHALLOW = .5f, LEAST = .1f;
    const CellMap &m = k.m;
    const char *none = "there is no pit";
    typedef std::pair<float, uint32_t> At;
    std::vector<uint8_t> seen((size_t)m.GX * m.GZ, 0);
    std::vector<At> next, in;  // next: a heap, the lowest first, and of those the first on the map
    const std::greater<At> last;
    const uint32_t c0 = (uint32_t)j0 * (uint32_t)m.GX + (uint32_t)i0;
    float up = height(m, c0), low = up;
    size_t same = 0;  // cells in a row that lie exactly at the height of the water: a plain round the pit
    bool rim = false;
    next.push_back({up, c0}), seen[c0] = 1;
    while (!next.empty()) {
      std::pop_heap(next.begin(), next.end(), last);
      const At q = next.back();
      next.pop_back();
      const bool deep = up - low >= SHALLOW;
      if (q.first < up && deep) {
        rim = true;
        break;
      }
      if (q.first > up) up = q.first, same = 0;
      else if (q.first == up && up - low >= LEAST && ++same > 64 + 4 * in.size()) {
        rim = true;
        break;
      }
      low = std::min(low, q.first);
      in.push_back(q);
      if (in.size() > (size_t)PIT) break;
      bool edge = false;
      each(m, q.second, [&](int i, int j) {
        const size_t c = (size_t)j * m.GX + i;
        if (!m.on(i, j) || m.outsideAt(i, j)) return void(edge = true);
        if (seen[c]) return;
        seen[c] = 1, next.push_back({height(m, c), (uint32_t)c}), std::push_heap(next.begin(), next.end(), last);
      });
      if (edge) {  // out of the map it runs, too
        rim = true;
        break;
      }
    }
    if (!rim || up - low < LEAST || height(m, c0) >= up) return void(o.no = none);
    std::sort(in.begin(), in.end(), [](const At &a, const At &b) { return a.second < b.second; });
    for (const At &q : in)
      if (q.first < up) put((int)(q.second % (uint32_t)m.GX), (int)(q.second / (uint32_t)m.GX), up, t.cover);
    o.up = up;
  }
  static bool run(Shaping &k, const Plan &p) {
    if (p.no) return k.no(p.no);
    k.own();
    for (const Cell &c : p.cells) {
      const size_t q = (size_t)c.j * k.m.GX + c.i;
      k.m.base[q] = c.y, k.m.under[q] = c.c;
    }
    k.derive(p.r);
    return true;
  }
};
