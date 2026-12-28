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

// Of what came out of blocks: cutting a part out of it, and giving it another material.
struct Blocks {
  typedef CellMap::Columns Columns;
  // A box, or something round in it, that stands on the map. Everything out of blocks inside goes.
  struct Region {
    static constexpr float LEAST = .5f, MOST = 40;  // half its size, in metres
    bool round = false;
    vec2 at, half{1, 1};
    float yaw = 0;
    int lo = 0, hi = 0;  // half metres above CellMap::Y0
    const char *no() const {
      if (!(fabsf(at.x) < 4000 && fabsf(at.y) < 4000 && fabsf(yaw) < 7)) return "that is outside the map";
      if (!(half.x >= LEAST && half.y >= LEAST && half.x <= MOST && half.y <= MOST)) return "that is too large or too small to be cut";
      if (lo < 0 || hi > CellMap::HIGHEST || lo >= hi) return "it has no height";
      return nullptr;
    }
    // Rounded, so that what is on the edge is in or out on every computer: the last digit of a cosine is not the same everywhere.
    bool has(float x, float z) const {
      const float c = roundf(cosf(yaw) * 65536) / 65536, s = roundf(sinf(yaw) * 65536) / 65536, u = (x - at.x) * c + (z - at.y) * s, v = (z - at.y) * c - (x - at.x) * s;
      if (round) return u * u / (half.x * half.x) + v * v / (half.y * half.y) <= 1;
      return fabsf(u) <= half.x && fabsf(v) <= half.y;
    }
    CellRect cells(const CellMap &m) const {
      const float c = fabsf(cosf(yaw)), s = fabsf(sinf(yaw)), a = half.x * c + half.y * s, b = half.x * s + half.y * c;
      CellRect r;
      r.add(m.cx(at.x - a), m.cz(at.y - b)), r.add(m.cx(at.x + a), m.cz(at.y + b));
      return r.on(m);
    }
    bool has(const CellMap &m, int i, int j) const { return has(m.X0 + i + .5f, m.Z0 + j + .5f) && !m.outsideAt(i, j); }
  };
  // What is left of a run without what lies between lo and hi, at the end of `to`. Returns how much of it goes, in half metres.
  static int without(const CellMap::Run &r, int lo, int hi, std::vector<CellMap::Run> &to) {
    if (r.b <= lo || r.a >= hi) return to.push_back(r), 0;
    if (r.a < lo) to.push_back({r.a, (int16_t)lo, r.m});
    if (r.b > hi) to.push_back({(int16_t)hi, r.b, r.m});
    return std::min<int>(r.b, hi) - std::max<int>(r.a, lo);
  }
  static bool cut(Shaping &k, const Region &q) {
    if (const char *no = q.no()) return k.no(no);
    CellMap &m = k.m;
    const CellRect r = q.cells(m);
    if (r.none()) return k.no("that is outside the map");
    size_t n = 0;
    for (Columns *c : {&m.stand, &m.thin}) {
      Columns o;
      o.first.reserve(c->first.size()), o.run.reserve(c->run.size() + 64);
      for (size_t a = 0; a + 1 < c->first.size(); a++) {
        const int i = (int)(a % (size_t)m.GX), j = (int)(a / (size_t)m.GX);
        o.first.push_back((uint32_t)o.run.size());
        const bool in = i >= r.i0 && i <= r.i1 && j >= r.j0 && j <= r.j1 && q.has(m, i, j);
        for (uint32_t e = c->first[a]; e < c->first[a + 1]; e++) {
          const CellMap::Run &b = c->run[e];
          if (!in) o.run.push_back(b);
          else if (without(b, q.lo, q.hi, o.run)) n++;
        }
      }
      o.first.push_back((uint32_t)o.run.size());
      if (n) *c = std::move(o);
    }
    if (!n) return k.no("nothing out of blocks stands in it");
    k.own();
    const CellRect w = r.wider(1).on(m);
    for (int j = w.j0; j <= w.j1; j++)  // the ground below was never seen: see Structure::take
      for (int i = w.i0; i <= w.i1; i++) {
        bool near = false;
        for (int b = -1; b <= 1; b++)
          for (int a = -1; a <= 1; a++) near |= m.on(i + a, j + b) && q.has(m, i + a, j + b);
        uint8_t &f = m.under[j * m.GX + i];
        if (near && (f & 15) == MC_NONE && k.bare(i, j)) f = (uint8_t)((f & ~15) | MC_PLAZA);
      }
    k.derive(w);
    k.changed.add(w);
    return true;
  }

  // ---- a job of the block brush ----
  // It touches some columns and nothing else: no road, no house. What it does is worked out first, for the picture too, and then done by put().
  static const int MOST = 1000000;                      // runs of a map, of both kinds: a file with as many can still be read. See docs/MAP_TOUCH_UP_PLAN.md
  static constexpr float OVER_ROAD = 6, OVER_WALK = 3;  // metres that stay free above a street, and above its footways
  struct Spot {                                         // a cell, and how high, in half metres above CellMap::Y0
    int i = 0, j = 0, lo = 0;
    bool operator==(const Spot &o) const { return i == o.i && j == o.j && lo == o.lo; }
  };
  struct Job {
    // TINT: another material for what is there. SWAP: for all of one material, wherever it is. MOULD: what is in shift
    enum Work { ADD, RUB, TINT, SWAP, MOULD };
    struct Shift {
      int i, j, a, b, m;  // filled with that material, or cleared if it is 0
    };
    int work = ADD, to = 0, from = 0;    // the material, and for SWAP the one that goes
    bool boxed = false;      // what is in q; otherwise the spots, each so many half metres high
    Region q;
    std::vector<Spot> spot;
    std::vector<Shift> shift;  // cell by cell, in the order of the map
    int tall = 2;
  };
  // Some columns as they were, and as they are after the job.
  struct Kept {
    struct Side {
      Structure::Cut col[2];       // of what stands, and of what is thin
      std::vector<uint8_t> under, blend;  // CellMap::under and CellMap::blend
    };
    std::vector<uint32_t> cell;  // in order
    Side was, is;
    std::vector<uint8_t> flag;  // CellMap::flag after the job
    CellRect r;
    size_t bytes() const {
      const size_t runs = was.col[0].run.size() + was.col[1].run.size() + is.col[0].run.size() + is.col[1].run.size();
      return cell.size() * (sizeof(uint32_t) + 4 * sizeof(uint16_t) + 5) + runs * sizeof(CellMap::Run);
    }
  };
  struct Range {
    int i, j, a, b;
  };
  struct Plan {
    Kept kept;
    size_t blocks = 0;        // how many change, each half a metre high
    std::vector<Range> full;  // where there was air
    std::unordered_map<uint32_t, uint8_t> blend;  // cells whose edges are to look different: some of those that change, see BlockPart::plan
    const char *no = nullptr, *spared = nullptr;  // why nothing can be done; why a part of it stays as it is
  };
  // Why nothing can be built there, or nullptr.
  static const char *free(const Shaping &k, int i, int j, int a, int b) {
    const CellMap &m = k.m;
    if (!m.on(i, j) || m.outsideAt(i, j)) return "that is outside the map";
    const float lo = m.Y0 + a * .5f, hi = m.Y0 + b * .5f, land = m.y[(size_t)j * m.GX + i];
    auto over = [](int c) { return c == MC_ROAD || c == MC_TRACK ? OVER_ROAD : c == MC_WALK ? OVER_WALK : 0.f; };
    if (m.deckAt(i, j)) {
      const float y = m.deckY(i, j) - (m.roofAt(i, j) ? .5f : 0.f);  // on a hill with a tunnel in it they may begin a little in the ground, as anywhere
      if (hi > y - CellMap::DECK && lo < y + over(m.deckCover(i, j))) return "a bridge is there";
    }
    if (const float room = over(m.coverAt(i, j)); room > 0 && hi > land && lo < land + room) return "a street has to stay free";
    const vec3 p{k.mid(i), 0, k.mid(j, true)};
    if (k.needed(p.x, p.z) && hi > land && lo < land + OVER_ROAD) return "a place that every map needs has to stay free";
    return nullptr;
  }
  struct Piece {
    CellMap::Run run;
    bool fresh;
  };
  static void join(const std::vector<Piece> &v, std::vector<CellMap::Run> &to) {  // with its neighbours, but only what is new: all else can come back as it was
    const size_t from = to.size();
    bool fresh = false;
    for (const Piece &p : v) {
      if (to.size() > from && to.back().b == p.run.a && to.back().m == p.run.m && (fresh || p.fresh))
        to.back().b = p.run.b;
      else
        to.push_back(p.run);
      fresh = p.fresh;
    }
  }
  static Plan plan(const Shaping &k, const Job &t) {
    const CellMap &m = k.m;
    Plan o;
    auto no = [&](const char *s) { return o.no = s, o; };
    auto real = [](int q) { return q > MM_CORE && q < MM_COUNT; };
    if ((t.work != Job::RUB && !real(t.to)) || (t.work == Job::SWAP && !real(t.from))) return no("there is no such material");
    const bool paint = t.work == Job::TINT || t.work == Job::SWAP;
    std::vector<Range> todo;
    if (t.work == Job::SWAP) {
      if (t.from == t.to) return no("it has that material already");
      for (int j = 0; j < m.GZ; j++)
        for (int i = 0; i < m.GX; i++) {
          if (m.outsideAt(i, j)) continue;
          const size_t at = (size_t)j * (size_t)m.GX + (size_t)i;
          bool any = false;
          for (const Columns *c : {&m.stand, &m.thin})
            for (uint32_t n = c->first[at]; n < c->first[at + 1] && !any; n++) any = c->run[n].m == t.from;
          if (any) todo.push_back({i, j, 0, CellMap::HIGHEST});
        }
      if (todo.empty()) return no("there is none of that material");
    } else if (t.work == Job::MOULD) {
      for (const Job::Shift &s : t.shift) todo.push_back({s.i, s.j, s.a, s.b});
    } else if (t.boxed) {
      if (const char *s = t.q.no()) return no(s);
      const CellRect r = t.q.cells(m);
      for (int j = r.j0; j <= r.j1; j++)
        for (int i = r.i0; i <= r.i1; i++)
          if (t.q.has(m, i, j)) todo.push_back({i, j, t.q.lo, t.q.hi});
    } else {
      if (t.tall < 1 || t.tall > 2) return no("it has no height");
      for (const Spot &s : t.spot)
        if (m.on(s.i, s.j) && !m.outsideAt(s.i, s.j) && s.lo >= 0 && s.lo + t.tall <= CellMap::HIGHEST) todo.push_back({s.i, s.j, s.lo, s.lo + t.tall});
      std::stable_sort(todo.begin(), todo.end(), [](const Range &a, const Range &b) { return a.j != b.j ? a.j < b.j : a.i < b.i; });
    }
    if (todo.empty()) return no("that is outside the map");
    const Columns *const c[2] = {&m.stand, &m.thin};
    const std::vector<uint8_t> &under = m.under.empty() ? m.flag : m.under;
    std::vector<std::pair<uint32_t, One>> now;
    size_t had = 0, has = 0;
    for (size_t n = 0; n < todo.size();) {
      const int i = todo[n].i, j = todo[n].j;
      const uint32_t at = (uint32_t)j * (uint32_t)m.GX + (uint32_t)i;
      One a;
      for (int s = 0; s < 2; s++) a.run[s].assign(c[s]->run.begin() + c[s]->first[at], c[s]->run.begin() + c[s]->first[at + 1]);
      const size_t before = a.run[0].size() + a.run[1].size();
      size_t changed = 0;
      for (; n < todo.size() && todo[n].i == i && todo[n].j == j; n++) {
        const Range &q = todo[n];
        const int with = t.work == Job::MOULD ? t.shift[n].m : t.to;
        if (t.work == Job::RUB || !with) {
          for (auto &v : a.run) {
            std::vector<CellMap::Run> left;
            for (const CellMap::Run &r : v) changed += (size_t)without(r, q.a, q.b, left);
            v = std::move(left);
          }
          continue;
        }
        if (paint) {
          for (auto &v : a.run) {
            std::vector<Piece> all;
            for (const CellMap::Run &r : v) {
              const int lo = std::max<int>(r.a, q.a), hi = std::min<int>(r.b, q.b);
              if (lo >= hi || r.m == t.to || (t.work == Job::SWAP ? r.m != t.from : t.boxed && r.m == MM_CORE)) {  // a box does not reach the filling of the walls
                all.push_back({r, false});
                continue;
              }
              if (r.a < lo) all.push_back({{r.a, (int16_t)lo, r.m}, false});
              all.push_back({{(int16_t)lo, (int16_t)hi, (uint8_t)t.to}, true});
              if (r.b > hi) all.push_back({{(int16_t)hi, r.b, r.m}, false});
              changed += (size_t)(hi - lo);
            }
            v.clear(), join(all, v);
          }
          continue;
        }
        if (m.Y0 + q.b * .5f <= m.y[at]) continue;  // nobody would ever see it
        std::vector<Range> air;
        int up = q.a;
        for (size_t x = 0, y = 0; x < a.run[0].size() || y < a.run[1].size();) {  // both kinds together, from the ground up
          const bool first = y == a.run[1].size() || (x < a.run[0].size() && a.run[0][x].a <= a.run[1][y].a);
          const CellMap::Run &r = first ? a.run[0][x++] : a.run[1][y++];
          if (r.a > up && up < q.b) air.push_back({i, j, up, std::min<int>(r.a, q.b)});
          up = std::max<int>(up, r.b);
        }
        if (up < q.b) air.push_back({i, j, up, q.b});
        std::vector<Piece> v;
        for (const CellMap::Run &r : a.run[0]) v.push_back({r, false});
        for (const Range &e : air) {
          if (const char *s = free(k, i, j, e.a, e.b)) {
            o.spared = s;
            continue;
          }
          v.push_back({{(int16_t)e.a, (int16_t)e.b, (uint8_t)with}, true});
          o.full.push_back(e), changed += (size_t)(e.b - e.a);
        }
        std::sort(v.begin(), v.end(), [](const Piece &x, const Piece &y) { return x.run.a < y.run.a; });
        a.run[0].clear(), join(v, a.run[0]);
      }
      if (!changed) continue;
      o.blocks += changed, had += before, has += a.run[0].size() + a.run[1].size();
      now.push_back({at, std::move(a)});
    }
    if (!o.blocks) return no(o.spared ? o.spared : t.work == Job::RUB ? "nothing out of blocks stands there" : t.work == Job::MOULD
        ? "it is like that already" : paint ? "no block there needs that material" : "there is no air to be filled");
    return finish(k, now, had, has, t.work == Job::RUB || t.work == Job::MOULD, o), o;
  }
  struct One {  // a column as it will be
    std::vector<CellMap::Run> run[2];
  };
  // The last part of a plan. now: the columns that change, in order; had, has: how many runs they have before and after; gone: blocks go, and what was below
  // them can show.
  static void finish(const Shaping &k, const std::vector<std::pair<uint32_t, One>> &now, size_t had, size_t has, bool gone, Plan &o) {
    const CellMap &m = k.m;
    const Columns *const c[2] = {&m.stand, &m.thin};
    const std::vector<uint8_t> &under = m.under.empty() ? m.flag : m.under;
    if (has > had && m.stand.run.size() + m.thin.run.size() + (has - had) > (size_t)MOST) return void(o.no = "the map has as many blocks as it can hold");
    // The ground below was never seen, so where it shows now it is paved: see Structure::take.
    std::map<uint32_t, uint8_t> paved;
    if (gone) {
      auto bare = [&](uint32_t at) {
        const auto q = std::lower_bound(now.begin(), now.end(), at, [](const auto &a, uint32_t b) { return a.first < b; });
        if (q != now.end() && q->first == at) return q->second.run[0].empty() && q->second.run[1].empty();
        return c[0]->first[at] == c[0]->first[at + 1] && c[1]->first[at] == c[1]->first[at + 1];
      };
      for (const auto &q : now)
        for (int d = 0; d < 9; d++) {
          const int i = (int)(q.first % (uint32_t)m.GX) + d % 3 - 1, j = (int)(q.first / (uint32_t)m.GX) + d / 3 - 1;
          if (m.outsideAt(i, j)) continue;
          const uint32_t at = (uint32_t)j * (uint32_t)m.GX + (uint32_t)i;
          if ((under[at] & 15) == MC_NONE && bare(at)) paved[at] = (uint8_t)((under[at] & ~15) | MC_PLAZA);
        }
    }
    auto keep = [&](uint32_t at, const One *a) {
      Kept &q = o.kept;
      q.cell.push_back(at), q.r.add((int)(at % (uint32_t)m.GX), (int)(at / (uint32_t)m.GX));
      for (int s = 0; s < 2; s++) {
        const auto from = c[s]->run.begin() + c[s]->first[at], to = c[s]->run.begin() + c[s]->first[at + 1];
        q.was.col[s].n.push_back((uint16_t)(to - from)), q.was.col[s].run.insert(q.was.col[s].run.end(), from, to);
        q.is.col[s].n.push_back((uint16_t)(a ? a->run[s].size() : (size_t)(to - from)));
        a ? q.is.col[s].run.insert(q.is.col[s].run.end(), a->run[s].begin(), a->run[s].end()) : q.is.col[s].run.insert(q.is.col[s].run.end(), from, to);
      }
      const auto p = paved.find(at);
      q.was.under.push_back(under[at]), q.is.under.push_back(p == paved.end() ? under[at] : p->second);
      const uint8_t edge = m.blend.empty() ? (uint8_t)BL_ANGULAR : m.blend[at];
      const auto e = o.blend.find(at);
      q.was.blend.push_back(edge), q.is.blend.push_back(e == o.blend.end() ? edge : e->second);
    };
    auto p = paved.begin();
    for (const auto &q : now) {
      for (; p != paved.end() && p->first < q.first; ++p) keep(p->first, nullptr);
      if (p != paved.end() && p->first == q.first) ++p;
      keep(q.first, &q.second);
    }
    for (; p != paved.end(); ++p) keep(p->first, nullptr);
  }
  // Gives these cells other columns. All others only move along, which is quick also on a large map.
  static void put(Columns &c, const std::vector<uint32_t> &cell, const Structure::Cut &q) {
    if (cell.empty()) return;
    const uint32_t a = cell.front(), b = cell.back(), from = c.first[a], to = c.first[b + 1];
    std::vector<CellMap::Run> all;
    all.reserve(to - from + q.run.size());
    size_t n = 0, at = 0;
    for (uint32_t k = a, x = from; k <= b; k++) {
      const uint32_t end = c.first[k + 1];
      c.first[k] = from + (uint32_t)all.size();
      if (n < cell.size() && cell[n] == k)
        all.insert(all.end(), q.run.begin() + (long)at, q.run.begin() + (long)(at + q.n[n])), at += q.n[n++];
      else
        all.insert(all.end(), c.run.begin() + x, c.run.begin() + end);
      x = end;
    }
    const size_t old = to - from;
    if (all.size() > old) c.run.insert(c.run.begin() + to, all.size() - old, CellMap::Run());
    if (all.size() < old) c.run.erase(c.run.begin() + (long)(from + all.size()), c.run.begin() + to);
    std::copy(all.begin(), all.end(), c.run.begin() + from);
    for (size_t k = b + 1; k < c.first.size(); k++) c.first[k] += (uint32_t)(all.size() - old);
  }
  static void highest(CellMap &m, const Structure::Cut &q) {  // nothing may stand higher than CellMap::H2 says
    for (const CellMap::Run &r : q.run) m.H2 = std::max(m.H2, (int)r.b);
  }
  static void ground(Shaping &k, const std::vector<uint32_t> &cell, const std::vector<uint8_t> &under) {
    CellRect r;
    for (size_t n = 0; n < cell.size(); n++)
      if (k.m.under[cell[n]] != under[n]) k.m.under[cell[n]] = under[n], r.add((int)(cell[n] % (uint32_t)k.m.GX), (int)(cell[n] / (uint32_t)k.m.GX));
    k.derive(r);
  }
  static bool run(Shaping &k, Plan &p) {
    if (p.no) return k.no(p.no);
    CellMap &m = k.m;
    Kept &q = p.kept;
    k.own();
    put(m.stand, q.cell, q.is.col[0]), put(m.thin, q.cell, q.is.col[1]);
    highest(m, q.is.col[0]), highest(m, q.is.col[1]);
    ground(k, q.cell, q.is.under);
    for (size_t n = 0; n < q.cell.size(); n++) m.setBlend(q.cell[n], q.is.blend[n]);
    for (uint32_t c : q.cell) q.flag.push_back(m.flag[c]);
    k.changed.add(q.r);
    return true;
  }
  // From one side of what was kept to the other. A cell that somebody else has changed since stays as it is, and so does one where a street or a house
  // would now be built over. whole: all of it or nothing, because what was moved would be lost, or there twice. Returns whether it was done.
  static bool back(Shaping &k, const Kept &q, bool again, bool whole = false) {
    CellMap &m = k.m;
    const Kept::Side &now = again ? q.was : q.is, &to = again ? q.is : q.was;
    Kept o;
    size_t x[2] = {0, 0}, y[2] = {0, 0};
    std::vector<const MapHouse *> near;
    for (const MapHouse &h : m.house)
      if (CellRect r; h.made) {
        for (const MapCorner &c : h.corner) r.add(m.cx(c.x), m.cz(c.z));
        if (r.i0 <= q.r.i1 && r.i1 >= q.r.i0 && r.j0 <= q.r.j1 && r.j1 >= q.r.j0) near.push_back(&h);
      }
    for (size_t n = 0; n < q.cell.size(); n++) {
      const uint32_t at = q.cell[n];
      bool same = true, more = false;
      for (int s = 0; s < 2; s++) {
        const Columns &c = s ? m.thin : m.stand;
        const CellMap::Run *a = now.col[s].run.data() + x[s], *b = c.run.data() + c.first[at];
        same &= c.first[at + 1] - c.first[at] == now.col[s].n[n];
        for (int e = 0; e < now.col[s].n[n] && same; e++) same = a[e].a == b[e].a && a[e].b == b[e].b && a[e].m == b[e].m;
        more |= to.col[s].n[n] > 0;
      }
      if (same && more && now.col[0].n[n] + now.col[1].n[n] == 0) {  // there was open ground meanwhile
        const int c = m.flag[at] & 15;
        same = m.flag[at] == q.flag[n] || (c != MC_ROAD && c != MC_TRACK && c != MC_WALK);
        const vec2 p{k.mid((int)(at % (uint32_t)m.GX)), k.mid((int)(at / (uint32_t)m.GX), true)};
        for (const MapHouse *h : near) same = same && !Shaping::inside(*h, p);
      }
      if (same) {
        o.cell.push_back(at), o.is.under.push_back(m.under[at] == now.under[n] ? to.under[n] : m.under[at]);
        const uint8_t edge = m.blend.empty() ? (uint8_t)BL_ANGULAR : m.blend[at];
        o.is.blend.push_back(edge == now.blend[n] ? to.blend[n] : edge);
        for (int s = 0; s < 2; s++) {
          const auto from = to.col[s].run.begin() + (long)y[s];
          o.is.col[s].n.push_back(to.col[s].n[n]), o.is.col[s].run.insert(o.is.col[s].run.end(), from, from + to.col[s].n[n]);
        }
      }
      for (int s = 0; s < 2; s++) x[s] += now.col[s].n[n], y[s] += to.col[s].n[n];
    }
    if (whole && o.cell.size() != q.cell.size()) return false;
    put(m.stand, o.cell, o.is.col[0]), put(m.thin, o.cell, o.is.col[1]);
    highest(m, o.is.col[0]), highest(m, o.is.col[1]);
    ground(k, o.cell, o.is.under);
    for (size_t n = 0; n < o.cell.size(); n++) m.setBlend(o.cell[n], o.is.blend[n]);
    k.changed.add(q.r);
    return true;
  }
  // Two jobs of one pull, a before b, become one.
  static Kept merge(const Kept &a, const Kept &b) {
    Kept o;
    size_t n[2] = {0, 0}, was[2][2] = {}, is[2][2] = {};
    const Kept *const q[2] = {&a, &b};
    auto side = [&](Kept::Side &to, const Kept::Side &from, size_t cell, const size_t *at) {
      for (int s = 0; s < 2; s++) {
        const auto r = from.col[s].run.begin() + (long)at[s];
        to.col[s].n.push_back(from.col[s].n[cell]), to.col[s].run.insert(to.col[s].run.end(), r, r + from.col[s].n[cell]);
      }
      to.under.push_back(from.under[cell]), to.blend.push_back(from.blend[cell]);
    };
    while (n[0] < a.cell.size() || n[1] < b.cell.size()) {
      const bool A = n[0] < a.cell.size() && (n[1] == b.cell.size() || a.cell[n[0]] <= b.cell[n[1]]);
      const bool B = n[1] < b.cell.size() && (n[0] == a.cell.size() || b.cell[n[1]] <= a.cell[n[0]]);
      const int first = A ? 0 : 1, last = B ? 1 : 0;
      o.cell.push_back(q[first]->cell[n[first]]), o.flag.push_back(q[last]->flag[n[last]]);
      side(o.was, q[first]->was, n[first], was[first]), side(o.is, q[last]->is, n[last], is[last]);
      for (int e = 0; e < 2; e++) {
        if (!(e ? B : A)) continue;
        for (int s = 0; s < 2; s++) was[e][s] += q[e]->was.col[s].n[n[e]], is[e][s] += q[e]->is.col[s].n[n[e]];
        n[e]++;
      }
    }
    o.r = a.r, o.r.add(b.r);
    return o;
  }

  static const char *name(int m) {
    static const char *N[MM_COUNT] = {"Filling",  "Shop window", "Dark glass", "Blue glass", "Teal glass", "Grey glass", "Bronze glass", "Green glass",
                                      "White",    "Cream",       "Silver",     "Stone",      "Slate",      "Black",      "Brick",        "Clay",
                                      "Brown",    "Tan",         "Wood",       "Yellow",     "Navy",       "Olive",      "Sky blue",     "Turquoise",
                                      "Orange",   "Red",         "Pink",       "Metal",      "Lamp",       "Hedge",      "Bluestone",    "Sand"};
    return m >= 0 && m < MM_COUNT ? N[m] : "";
  }
  // Which run is at that point, or within half a metre of it. k: 0 of those that stand, 1 of what is thin.
  static bool at(const CellMap &m, vec3 p, int &k, uint32_t &n) {
    const int i = m.cx(p.x), j = m.cz(p.z);
    if (m.outsideAt(i, j)) return false;
    const float h = (p.y - m.Y0) * 2;
    for (int near = 0; near < 2; near++)
      for (k = 0; k < 2; k++) {
        const Columns &c = k ? m.thin : m.stand;
        for (n = c.first[j * m.GX + i]; n < c.first[j * m.GX + i + 1]; n++)
          if (h >= c.run[n].a - near && h <= c.run[n].b + near) return true;
      }
    return false;
  }
  // All blocks of that material that touch, from that point on.
  struct Patch {
    int m = -1;
    bool large = false;
    CellRect r;
    std::vector<uint32_t> run[2];
  };
  static Patch patch(const CellMap &m, vec3 p) {
    Patch o;
    int k0;
    uint32_t n0;
    if (!at(m, p, k0, n0)) return o;
    struct Step {
      int k, i, j;
      uint32_t n;
    };
    o.m = (k0 ? m.thin : m.stand).run[n0].m;
    std::vector<uint8_t> seen[2] = {std::vector<uint8_t>(m.stand.run.size(), 0), std::vector<uint8_t>(m.thin.run.size(), 0)};
    std::vector<Step> todo{{k0, m.cx(p.x), m.cz(p.z), n0}};
    seen[k0][n0] = 1;
    static const int D[5][2] = {{0, 0}, {1, 0}, {-1, 0}, {0, 1}, {0, -1}};
    for (size_t t = 0; t < todo.size(); t++) {
      const Step s = todo[t];
      if (todo.size() > (size_t)Structure::MOST) return o.large = true, o;
      const CellMap::Run a = (s.k ? m.thin : m.stand).run[s.n];
      o.r.add(s.i, s.j), o.run[s.k].push_back(s.n);
      for (const auto &d : D) {
        const int i = s.i + d[0], j = s.j + d[1];
        if (m.outsideAt(i, j)) continue;
        for (int k = 0; k < 2; k++) {
          const Columns &c = k ? m.thin : m.stand;
          for (uint32_t n = c.first[j * m.GX + i]; n < c.first[j * m.GX + i + 1]; n++) {
            const CellMap::Run &b = c.run[n];
            if (seen[k][n] || b.m != o.m || b.a > a.b + 1 || a.a > b.b + 1) continue;
            seen[k][n] = 1;
            todo.push_back({k, i, j, n});
          }
        }
      }
    }
    return o;
  }
  static bool paint(Shaping &k, vec3 p, int to) {
    CellMap &m = k.m;
    const Patch q = patch(m, p);
    if (to <= MM_CORE || to >= MM_COUNT) return k.no("there is no such material");
    if (q.m < 0) return k.no("nothing out of blocks stands there");
    if (q.large) return k.no("too many blocks of that material hang together there");
    if (q.m == to) return k.no("it is made of that already");
    for (int i = 0; i < 2; i++)
      for (uint32_t n : q.run[i]) (i ? m.thin : m.stand).run[n].m = (uint8_t)to;
    k.changed.add(q.r);
    return true;
  }
};
