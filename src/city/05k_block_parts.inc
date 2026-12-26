// ============================================================================
//  4k. PARTS OUT OF BLOCKS
//      A piece of a building that can be put down somewhere else: copied,
//      moved, turned by quarters, repeated in a row, or kept in a file for
//      other maps.
//
//      Like the block brush it works everything out first, as a
//      Blocks::Plan, and MapRoom does it.
// ============================================================================
struct BlockPart {
  static const int SIDE = 200, RUNS = 40000;                                 // cells each way; runs in it
  static const int RAW = SIDE * SIDE * 2 + RUNS * 4 + 64, ZIP = 256 * 1024;  // bytes of it, unpacked and packed
  typedef CellMap::Run Run;
  int w = 0, d = 0;       // cells along x and z
  int foot = 0;           // how much of it was in the ground where it stood, in half metres
  Structure::Cut col[2];  // row by row, counted from its lowest block: what stands, and what is thin
  bool none() const { return col[0].run.empty() && col[1].run.empty(); }
  int high() const {
    int h = 0;
    for (const Structure::Cut &c : col)
      for (const Run &r : c.run) h = std::max(h, (int)r.b);
    return h;
  }
  size_t blocks() const {  // each half a metre high
    size_t n = 0;
    for (const Structure::Cut &c : col)
      for (const Run &r : c.run) n += (size_t)(r.b - r.a);
    return n;
  }
  static bool same(const Structure::Cut &a, const Structure::Cut &b) {
    return a.n == b.n && std::equal(a.run.begin(), a.run.end(), b.run.begin(), b.run.end(),
                                      [](const Run &p, const Run &q) { return p.a == q.a && p.b == q.b && p.m == q.m; });
  }
  bool operator==(const BlockPart &o) const { return w == o.w && d == o.d && foot == o.foot && same(col[0], o.col[0]) && same(col[1], o.col[1]); }

  // ---- taking it from the map ----
  struct Origin {
    int x, z, lo;  // its first cell, and its lowest block in half metres above CellMap::Y0
  };
  struct Bit {
    int i, j, thin;
    Run r;
  };
  // From pieces of the map, in the order of the cells. Neighbours of one material are joined, so that the same blocks are always the same part.
  static const char *gather(const CellMap &m, const std::vector<Bit> &v, BlockPart &o, Origin &at) {
    if (v.empty()) return "nothing out of blocks stands there";
    CellRect r;
    int lo = CellMap::HIGHEST;
    for (const Bit &b : v) r.add(b.i, b.j), lo = std::min(lo, (int)b.r.a);
    at = {r.i0, r.j0, lo};
    o = BlockPart();
    o.w = r.i1 - r.i0 + 1, o.d = r.j1 - r.j0 + 1;
    if (o.w > SIDE || o.d > SIDE || v.size() > (size_t)RUNS) return "that is too large to be taken at once";
    bool deep = false;
    for (int s = 0; s < 2; s++) {
      Structure::Cut &c = o.col[s];
      c.n.assign((size_t)o.w * o.d, 0);
      size_t last = (size_t)-1;
      for (const Bit &b : v) {
        if (b.thin != s) continue;
        const size_t cell = (size_t)(b.j - r.j0) * o.w + (b.i - r.i0);
        const Run q{(int16_t)(b.r.a - lo), (int16_t)(b.r.b - lo), b.r.m};
        if (cell == last && c.run.back().b == q.a && c.run.back().m == q.m)
          c.run.back().b = q.b;
        else
          c.run.push_back(q), c.n[cell]++;
        last = cell;
        deep |= m.Y0 + b.r.a * .5f < m.y[(size_t)b.j * m.GX + b.i] + .6f;
      }
    }
    if (deep) o.foot = std::max(0, std::min((int)CellMap::HIGHEST, ground(m, r.i0 + o.w / 2, r.j0 + o.d / 2) - lo));
    return nullptr;
  }
  static int ground(const CellMap &m, int i, int j) { return (int)floorf((m.y[(size_t)j * m.GX + i] - m.Y0) * 2 + .02f); }
  static const char *take(const CellMap &m, const Blocks::Region &q, BlockPart &o, Origin &at) {
    if (const char *no = q.no()) return no;
    std::vector<Bit> v;
    const CellRect r = q.cells(m);
    for (int j = r.j0; j <= r.j1; j++)
      for (int i = r.i0; i <= r.i1; i++) {
        if (!q.has(m, i, j)) continue;
        for (int s = 0; s < 2; s++) {
          const CellMap::Columns &c = s ? m.thin : m.stand;
          for (uint32_t n = c.first[j * m.GX + i]; n < c.first[j * m.GX + i + 1]; n++) {
            const int a = std::max((int)c.run[n].a, q.lo), b = std::min((int)c.run[n].b, q.hi);
            if (a < b) v.push_back({i, j, s, {(int16_t)a, (int16_t)b, c.run[n].m}});
          }
        }
      }
    return gather(m, v, o, at);
  }
  // Runs of the map by their numbers, in order.
  static std::vector<Bit> bits(const CellMap &m, const std::vector<uint32_t> *run) {
    std::vector<Bit> v;
    for (int s = 0; s < 2; s++) {
      const CellMap::Columns &c = s ? m.thin : m.stand;
      size_t k = 0;
      for (uint32_t n : run[s]) {
        k = (size_t)(std::upper_bound(c.first.begin() + (long)k, c.first.end(), n) - c.first.begin()) - 1;
        v.push_back({(int)(k % (size_t)m.GX), (int)(k / (size_t)m.GX), s, c.run[n]});
      }
    }
    return v;
  }
  static const char *take(const CellMap &m, const Structure &s, BlockPart &o, Origin &at) {
    if (s.kind == Structure::HOUSE) return "this is an ordinary house, not made of blocks";
    if (s.large) return "that is too large to be taken at once";
    return gather(m, bits(m, s.run), o, at);
  }

  // ---- turning ----
  // First mirrored along x, then turned by quarters, clockwise as seen from above.
  BlockPart turned(int quarters, bool mirror) const {
    BlockPart o = *this;
    auto to = [](const BlockPart &p, int w, int d, auto &&from) {  // from: which cell of p comes to that place
      BlockPart q;
      q.w = w, q.d = d, q.foot = p.foot;
      for (int s = 0; s < 2; s++) {
        std::vector<size_t> at(p.col[s].n.size() + 1, 0);
        for (size_t c = 0; c < p.col[s].n.size(); c++) at[c + 1] = at[c] + p.col[s].n[c];
        q.col[s].run.reserve(p.col[s].run.size());
        for (int j = 0; j < d; j++)
          for (int i = 0; i < w; i++) {
            const size_t c = from(i, j);
            q.col[s].n.push_back(p.col[s].n[c]);
            q.col[s].run.insert(q.col[s].run.end(), p.col[s].run.begin() + (long)at[c], p.col[s].run.begin() + (long)at[c + 1]);
          }
      }
      return q;
    };
    if (mirror) o = to(o, w, d, [&](int i, int j) { return (size_t)j * w + (w - 1 - i); });
    for (int k = 0; k < (quarters & 3); k++) {
      const int W = o.w, D = o.d;  // (a, b) comes to (D - 1 - b, a)
      o = to(o, D, W, [&](int i, int j) { return (size_t)(D - 1 - i) * W + j; });
    }
    return o;
  }

  // ---- as bytes ----
  std::vector<uint8_t> pack() const {
    std::vector<uint8_t> o{(uint8_t)w, (uint8_t)d, (uint8_t)foot, (uint8_t)(foot >> 8)};
    for (const Structure::Cut &c : col) {
      std::vector<uint8_t> n, gap, len, m;
      size_t e = 0;
      for (uint16_t k : c.n) {
        CellMap::var(n, k);
        int h = 0;
        for (int i = 0; i < k; i++, e++) {
          const Run &q = c.run[e];
          CellMap::var(gap, (uint32_t)(q.a - h)), CellMap::var(len, (uint32_t)(q.b - q.a)), m.push_back(q.m), h = q.b;
        }
      }
      for (const auto *v : {&n, &gap, &len, &m}) CellMap::part(o, *v);
    }
    return o;
  }
  // Anybody may have written it, so there is one way only to say the same: it begins at its edges and at 0, and what could be one run is one.
  static bool unpack(const std::vector<uint8_t> &raw, BlockPart &to) {
    CellMap::Bytes in{raw.data(), raw.data() + raw.size()};
    BlockPart o;
    o.w = in.byte(), o.d = in.byte(), o.foot = in.half();
    if (!in.ok || o.w < 1 || o.d < 1 || o.w > SIDE || o.d > SIDE || o.foot < 0 || o.foot > CellMap::HIGHEST) return false;
    int lo = CellMap::HIGHEST;
    CellRect r;
    std::vector<uint8_t> full((size_t)o.w * o.d * CellMap::HIGHEST / 8, 0);  // what stands and what is thin may not be at the same place
    for (Structure::Cut &c : o.col) {
      CellMap::Bytes n = in.part(), gap = in.part(), len = in.part(), m = in.part();
      if (!in.ok || n.left() < (size_t)o.w * o.d || m.left() > (size_t)RUNS) return false;
      for (int j = 0; j < o.d; j++)
        for (int i = 0; i < o.w; i++) {
          const uint32_t k = n.var();
          if (!n.ok || k > (uint32_t)CellMap::HIGHEST) return false;
          uint32_t h = 0;
          for (uint32_t e = 0; e < k; e++) {
            const uint32_t a = gap.var(), l = len.var(), top = CellMap::HIGHEST;
            const uint8_t what = m.byte();
            if (!gap.ok || !len.ok || !m.ok || a > top || !l || l > top || h + a + l > top || what >= MM_COUNT) return false;
            if (e && !a && c.run.back().m == what) return false;
            c.run.push_back({(int16_t)(h + a), (int16_t)(h + a + l), what});
            h += a;
            for (uint32_t y = h; y < h + l; y++) {
              const size_t bit = ((size_t)j * o.w + i) * CellMap::HIGHEST + y;
              if (full[bit / 8] >> (bit % 8) & 1) return false;
              full[bit / 8] |= (uint8_t)(1 << (bit % 8));
            }
            lo = std::min(lo, (int)h), r.add(i, j), h += l;
          }
          c.n.push_back((uint16_t)k);
        }
      if (!n.done() || !gap.done() || !len.done() || !m.done()) return false;
    }
    if (!in.done() || lo || r.i0 || r.j0 || r.i1 != o.w - 1 || r.j1 != o.d - 1 || o.col[0].run.size() + o.col[1].run.size() > (size_t)RUNS) return false;
    to = std::move(o);
    return true;
  }
  // As it is sent and kept: how many bytes it has unpacked, and those bytes packed.
  std::string zip() const {
    const std::vector<uint8_t> raw = pack(), z = Deflate(raw.data(), raw.size()).out;
    std::vector<uint8_t> o;
    CellMap::u32(o, (uint32_t)raw.size());
    o.insert(o.end(), z.begin(), z.end());
    return std::string(o.begin(), o.end());
  }
  static bool unzip(const std::string &s, BlockPart &to) {
    if (s.size() < 5 || s.size() > (size_t)ZIP) return false;
    const uint8_t *p = (const uint8_t *)s.data();
    const uint32_t raw = p[0] | p[1] << 8 | p[2] << 16 | (uint32_t)p[3] << 24;
    if (raw > (uint32_t)RAW) return false;
    const Inflate i(p + 4, s.size() - 4, raw);
    return i.ok && unpack(i.out, to);
  }
  int sum() const {  // 22 bits: whether two people speak of the same part
    const std::vector<uint8_t> raw = pack();
    return (int)(crc32(raw.data(), raw.size()) & 0x3fffff);
  }

  // ---- putting it down ----
  struct Put {
    static const int TIMES = 20, FAR = 320;  // how often in a row; cells from one to the next
    int x = 0, z = 0, lo = 0;                // where the first cell and the lowest block of the turned part come
    int turn = 0;
    bool mirror = false, pieces = false;     // pieces: where something is in the way it is left out, instead of nothing being done
    int times = 1, dx = 0, dz = 0, dy = 0;   // from one to the next; dy in half metres
    const char *no() const {
      if (x < -SIDE || z < -SIDE || x > CellMap::MOST || z > CellMap::MOST) return "that is outside the map";
      if (lo < -CellMap::HIGHEST || lo > CellMap::HIGHEST) return "that is too high or too low";
      if (times < 1 || times > TIMES || abs(dx) > FAR || abs(dz) > FAR || abs(dy) > CellMap::HIGHEST) return "that is too often or too far";
      if (times > 1 && !dx && !dz && !dy) return "they would all be at the same place";
      return nullptr;
    }
    bool operator==(const Put &o) const {
      return x == o.x && z == o.z && lo == o.lo && turn == o.turn && mirror == o.mirror && pieces == o.pieces &&
             times == o.times && dx == o.dx && dz == o.dz && dy == o.dy;
    }
  };
  // t: the part, turned already. from, at: what goes meanwhile, for a move. Either all of it finds its place or nothing is done, unless q.pieces.
  static Blocks::Plan plan(const Shaping &k, const BlockPart &t, const Put &q, const BlockPart *from, Origin at) {
    const CellMap &m = k.m;
    Blocks::Plan o;
    auto no = [&](const char *s) { return o = Blocks::Plan(), o.no = s, o; };
    if (const char *s = q.no()) return no(s);
    if (t.none()) return no("there is nothing in it");
    if (from && (q.pieces || q.times != 1)) return no("only a copy can be put down in pieces or in a row");
    if (from && at.x == q.x && at.z == q.z && at.lo == q.lo && *from == t) return no("it stands there already");
    if (q.lo + t.high() > CellMap::HIGHEST || q.lo + (q.times - 1) * q.dy + t.high() > CellMap::HIGHEST) return no("that is higher than a map can be");
    if (q.lo < 0 || q.lo + (q.times - 1) * q.dy < 0) return no("that is deeper than a map can be");
    std::unordered_map<uint32_t, Blocks::One> now;
    size_t had = 0;
    auto column = [&](uint32_t c) -> Blocks::One & {
      const auto e = now.emplace(c, Blocks::One());
      if (e.second)
        for (int s = 0; s < 2; s++) {
          const CellMap::Columns &v = s ? m.thin : m.stand;
          e.first->second.run[s].assign(v.run.begin() + v.first[c], v.run.begin() + v.first[c + 1]);
          had += v.first[c + 1] - v.first[c];
        }
      return e.first->second;
    };
    if (from) {
      size_t e[2] = {0, 0};
      for (size_t c = 0; c < from->col[0].n.size(); c++)
        for (int s = 0; s < 2; s++)
          for (int n = from->col[s].n[c]; n > 0; n--, e[s]++) {
            const Run g{(int16_t)(from->col[s].run[e[s]].a + at.lo), (int16_t)(from->col[s].run[e[s]].b + at.lo), 0};
            std::vector<Run> &v = column((uint32_t)(at.z + (int)c / from->w) * (uint32_t)m.GX + (uint32_t)(at.x + (int)c % from->w)).run[s], left;
            for (const Run &r : v) {
              if (r.b <= g.a || r.a >= g.b) {
                left.push_back(r);
                continue;
              }
              if (r.a < g.a) left.push_back({r.a, g.a, r.m});
              if (r.b > g.b) left.push_back({g.b, r.b, r.m});
            }
            v = std::move(left);
          }
    }
    for (int copy = 0; copy < q.times; copy++) {
      const int x = q.x + copy * q.dx, z = q.z + copy * q.dz, lo = q.lo + copy * q.dy;
      size_t e[2] = {0, 0};
      for (size_t c = 0; c < t.col[0].n.size(); c++) {
        const int i = x + (int)(c % (size_t)t.w), j = z + (int)(c / (size_t)t.w);
        if (!t.col[0].n[c] && !t.col[1].n[c]) continue;
        if (!m.on(i, j) || m.outsideAt(i, j)) {
          if (!q.pieces) return no("a part of it would be outside the map");
          o.spared = "that is outside the map";
          for (int s = 0; s < 2; s++) e[s] += t.col[s].n[c];
          continue;
        }
        Blocks::One &to = column((uint32_t)j * (uint32_t)m.GX + (uint32_t)i);
        std::vector<Blocks::Piece> v[2];
        for (int s = 0; s < 2; s++)
          for (const Run &r : to.run[s]) v[s].push_back({r, false});
        for (int s = 0; s < 2; s++)
          for (int n = t.col[s].n[c]; n > 0; n--, e[s]++) {
            const Run r = t.col[s].run[e[s]];
            const int a = r.a + lo, b = r.b + lo;
            int up = a, left = b - a;  // the air in it: neither kind may be there yet
            std::vector<Run> air;
            for (size_t f = 0, g = 0; f < to.run[0].size() || g < to.run[1].size();) {
              const bool first = g == to.run[1].size() || (f < to.run[0].size() && to.run[0][f].a <= to.run[1][g].a);
              const Run &h = first ? to.run[0][f++] : to.run[1][g++];
              if (h.a > up && up < b) air.push_back({(int16_t)up, (int16_t)std::min<int>(h.a, b), r.m});
              up = std::max<int>(up, h.b);
            }
            if (up < b) air.push_back({(int16_t)up, (int16_t)b, r.m});
            for (const Run &h : air) {
              if (const char *s_ = Blocks::free(k, i, j, h.a, h.b)) {
                if (!q.pieces) return no(s_);
                o.spared = s_;
                continue;
              }
              left -= h.b - h.a;
              v[s].push_back({h, true});
              o.full.push_back({i, j, h.a, h.b}), o.blocks += (size_t)(h.b - h.a);
            }
            if (left && !q.pieces) return no("something out of blocks is in the way");
            if (left && !o.spared) o.spared = "something out of blocks is there";
          }
        for (int s = 0; s < 2; s++) {
          std::sort(v[s].begin(), v[s].end(), [](const Blocks::Piece &a, const Blocks::Piece &b) { return a.run.a < b.run.a; });
          to.run[s].clear(), Blocks::join(v[s], to.run[s]);
        }
      }
    }
    if (!o.blocks) return no(o.spared ? o.spared : "there is no place for it");
    std::vector<std::pair<uint32_t, Blocks::One>> all;
    size_t has = 0;
    for (auto &c : now) has += c.second.run[0].size() + c.second.run[1].size(), all.push_back({c.first, std::move(c.second)});
    std::sort(all.begin(), all.end(), [](const auto &a, const auto &b) { return a.first < b.first; });
    Blocks::finish(k, all, had, has, from != nullptr, o);
    return o;
  }
};
