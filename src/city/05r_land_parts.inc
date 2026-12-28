// ============================================================================
//  4r. PARTS OF LAND
//      A rectangle of land that can be put down somewhere else, also on another
//      map: a hill, a pit, the bank of a river. What BlockPart is for blocks.
//
//      It is taken from the land without its roads, and put there again, so
//      that Shaping::derive() lays the roads of that place on it. Water stays
//      out of it at both ends: its surface has to be level.
// ============================================================================
struct LandPart {
  static const int LEAST = 2, SIDE = 200, SOFT = 60;                 // cells each way; the widest edge that fades
  static const int RAW = SIDE * SIDE * 5 + 64, ZIP = 256 * 1024;     // bytes of it, unpacked and packed
  static const int HIGH = 224 * 32;                                  // the largest height, up or down: from the lowest land to the highest
  static constexpr const char *KIND = "land";                        // as a file, see KeptFile
  int w = 0, d = 0;       // cells along x and z
  std::vector<int16_t> h;  // row by row, in 1/32 m, which is what Shaping::grain() keeps. Counted from the land along its edge, so that a hill stays a hill
  std::vector<uint8_t> c;  // its LandCover; MC_WET: water was there, and that cell is left as it is
  std::vector<uint8_t> blend;  // its BlendKind; empty if every edge is angular
  bool none() const { return std::all_of(c.begin(), c.end(), [](uint8_t k) { return k == MC_WET; }); }
  bool operator==(const LandPart &o) const { return w == o.w && d == o.d && h == o.h && c == o.c && blend == o.blend; }
  bool edge(int i, int j) const { return !i || !j || i == w - 1 || j == d - 1; }
  // Streets, footways and ground that nobody has seen become paving.
  static int plain(int cover) { return cover == MC_GRASS || cover == MC_DIRT || cover == MC_STONE || cover == MC_WET ? cover : (int)MC_PLAZA; }
  // The height that it counts from: the mean along its edge, or of all of it if there is only water along that.
  int level() const {
    for (bool all : {false, true}) {
      long long sum = 0, n = 0;
      for (int j = 0; j < d; j++)
        for (int i = 0; i < w; i++)
          if (const size_t k = (size_t)j * w + i; c[k] != MC_WET && (all || edge(i, j))) sum += h[k], n++;
      if (n) return (int)(sum >= 0 ? sum / n : -((n - 1 - sum) / n));  // rounded down, so that it is 0 once it has been taken off
    }
    return 0;
  }

  // ---- taking it from the map ----
  static int fine(float y) { return (int)lroundf(Shaping::grain(y) * 32); }
  // at: how high its edge lies, in 1/32 m.
  static const char *take(const CellMap &m, const CellRect &r, LandPart &o, int &at) {
    if (r.none() || !m.on(r.i0, r.j0) || !m.on(r.i1, r.j1)) return "that is outside the map";
    o = LandPart();
    o.w = r.i1 - r.i0 + 1, o.d = r.j1 - r.j0 + 1;
    if (o.w < LEAST || o.d < LEAST) return "that is too small";
    if (o.w > SIDE || o.d > SIDE) return "that is too large to be taken at once";
    const std::vector<float> &y = m.base.empty() ? m.y : m.base;
    const std::vector<uint8_t> &u = m.under.empty() ? m.flag : m.under;
    for (int j = r.j0; j <= r.j1; j++)
      for (int i = r.i0; i <= r.i1; i++) {
        const size_t k = (size_t)j * m.GX + i;
        o.c.push_back((uint8_t)plain(u[k] & 15));
        o.h.push_back((int16_t)std::max(-HIGH / 2, std::min(HIGH / 2, fine(y[k]) - 90 * 32)));  // half way up a map, so that it fits
      }
    if (o.none()) return "there is only water";
    if (!m.blend.empty()) {
      for (int j = r.j0, k = 0; j <= r.j1; j++)
        for (int i = r.i0; i <= r.i1; i++, k++) o.blend.push_back(o.c[(size_t)k] == MC_WET ? (uint8_t)BL_ANGULAR : (uint8_t)m.blendAt(i, j));
      if (CellMap::angular(o.blend)) o.blend.clear();
    }
    const int mid = o.level();
    for (size_t k = 0; k < o.h.size(); k++) o.h[k] = o.c[k] == MC_WET ? 0 : (int16_t)(o.h[k] - mid);
    at = mid + 90 * 32;
    return nullptr;
  }
  // First mirrored along x, then turned by quarters, clockwise as seen from above: as a BlockPart.
  LandPart turned(int quarters, bool mirror) const {
    LandPart o = *this;
    auto to = [](const LandPart &p, int w, int d, auto &&from) {
      LandPart q;
      q.w = w, q.d = d;
      for (int j = 0; j < d; j++)
        for (int i = 0; i < w; i++) {
          const size_t k = from(i, j);
          q.h.push_back(p.h[k]), q.c.push_back(p.c[k]);
          if (!p.blend.empty()) q.blend.push_back(p.blend[k]);
        }
      return q;
    };
    if (mirror) o = to(o, w, d, [&](int i, int j) { return (size_t)j * w + (w - 1 - i); });
    for (int k = 0; k < (quarters & 3); k++) {
      const int W = o.w, D = o.d;
      o = to(o, D, W, [&](int i, int j) { return (size_t)(D - 1 - i) * W + j; });
    }
    return o;
  }

  // ---- as bytes ----
  std::vector<uint8_t> pack() const {  // each height as the step from the one before it, which packs far better
    std::vector<uint8_t> o{(uint8_t)w, (uint8_t)d};
    int was = 0;
    for (int16_t v : h) {
      const uint16_t s = (uint16_t)(v - was);
      o.push_back((uint8_t)s), o.push_back((uint8_t)(s >> 8)), was = v;
    }
    o.insert(o.end(), c.begin(), c.end());
    o.insert(o.end(), blend.begin(), blend.end());  // only if it has any, so that all others are the bytes that they always were
    return o;
  }
  // Anybody may have written it, so there is one way only to say the same.
  static bool unpack(const std::vector<uint8_t> &raw, LandPart &to) {
    if (raw.size() < 2) return false;
    LandPart o;
    o.w = raw[0], o.d = raw[1];
    const size_t n = (size_t)o.w * o.d;
    if (o.w < LEAST || o.d < LEAST || o.w > SIDE || o.d > SIDE || (raw.size() != 2 + n * 3 && raw.size() != 2 + n * 4)) return false;
    int was = 0;
    for (size_t k = 0; k < n; k++) {
      was = (int16_t)(uint16_t)(was + (raw[2 + k * 2] | raw[3 + k * 2] << 8));
      const uint8_t cover = raw[2 + n * 2 + k];
      if (abs(was) > HIGH || cover >= MC_COUNT || plain(cover) != cover || (cover == MC_WET && was)) return false;
      o.h.push_back((int16_t)was), o.c.push_back(cover);
    }
    if (raw.size() != 2 + n * 3) {
      o.blend.assign(raw.begin() + (long)(2 + n * 3), raw.end());
      for (size_t k = 0; k < n; k++)
        if (o.blend[k] >= BLENDS || (o.blend[k] && o.c[k] == MC_WET)) return false;
      if (CellMap::angular(o.blend)) return false;
    }
    if (o.none() || o.level()) return false;
    to = std::move(o);
    return true;
  }
  std::string zip() const { return BlockPart::zipped(pack()); }
  static bool unzip(const std::string &s, LandPart &to) {
    std::vector<uint8_t> raw;
    return BlockPart::unzipped(s, ZIP, RAW, raw) && unpack(raw, to);
  }
  int sum() const {  // 22 bits, as BlockPart::sum
    const std::vector<uint8_t> raw = pack();
    return (int)(crc32(raw.data(), raw.size()) & 0x3fffff);
  }

  // ---- putting it down ----
  struct Put {
    int x = 0, z = 0;      // where the first cell of the turned part comes
    int y = 0;             // how high its edge is to lie, in 1/32 m
    int soft = 8;          // over so many cells it fades into the land that is there
    int turn = 0;
    bool mirror = false, cover = true;  // cover: grass, earth, stone and paving come along, with the looks of their edges, and not only the heights
    const char *no() const {
      if (x < -SIDE || z < -SIDE || x > CellMap::MOST || z > CellMap::MOST) return "that is outside the map";
      if (y < -20 * 32 || y > 200 * 32) return "that is too high or too low";
      if (soft < 0 || soft > SOFT) return "its edge is too wide";
      return nullptr;
    }
    bool operator==(const Put &o) const {
      return x == o.x && z == o.z && y == o.y && soft == o.soft && turn == o.turn && mirror == o.mirror && cover == o.cover;
    }
  };
  CellRect box(const CellMap &m, const Put &q) const { return CellRect{q.x, q.z, q.x + w - 1, q.z + d - 1}.on(m); }
  float share(int i, int j, int soft) const {  // how much of a cell is the part, and not what was there: soft like the edge of a brush
    const float k = std::min(1.f, (float)(std::min({i, j, w - 1 - i, d - 1 - j}) + 1) / (float)(soft + 1));
    return k * k * (3 - 2 * k);
  }
  // Whether a cell of the map may change: the same ones that the brush leaves alone stay as they are.
  static bool open(const Shaping &k, int i, int j) {
    if (!k.bare(i, j)) return false;
    const int c = (k.m.under.empty() ? k.m.flag : k.m.under)[(size_t)j * k.m.GX + i] & 15;
    return c != MC_ROAD && c != MC_TRACK && c != MC_WALK && c != MC_WET && !k.needed(k.mid(i), k.mid(j, true)) && !k.roofed(i, j);
  }
  // This is the part as it was turned already. f(i, j, height, cover or -1) for each cell that changes. Returns how many of the others there are.
  template <class F>
  size_t each(const Shaping &k, const Put &q, F &&f) const {
    const CellMap &m = k.m;
    const std::vector<float> &y = m.base.empty() ? m.y : m.base;
    size_t left = 0;
    for (int j = 0; j < d; j++)
      for (int i = 0; i < w; i++) {
        const size_t n = (size_t)j * w + i;
        const int a = q.x + i, b = q.z + j;
        if (c[n] == MC_WET || !m.on(a, b) || !open(k, a, b)) {
          left++;
          continue;
        }
        const float was = y[(size_t)b * m.GX + a], to = (q.y + h[n]) / 32.f, s = share(i, j, q.soft);
        f(a, b, Shaping::grain(clampf(was + (to - was) * s, -20, 200)), q.cover && s >= .5f ? (int)c[n] : -1);
      }
    return left;
  }
  bool put(Shaping &k, const Put &q) const {
    if (const char *s = q.no()) return k.no(s);
    k.own();
    CellRect r;
    std::vector<std::pair<size_t, std::pair<float, int>>> all;  // nothing changes while it is looked at
    each(k, q, [&](int i, int j, float y, int cover) { r.add(i, j), all.push_back({(size_t)j * k.m.GX + i, {y, cover}}); });
    if (all.empty()) return k.no("there is no land that could change");
    for (const auto &e : all) {
      k.m.base[e.first] = e.second.first;
      if (e.second.second < 0) continue;
      k.m.under[e.first] = (uint8_t)((k.m.under[e.first] & ~15) | e.second.second);
      const size_t i = e.first % (size_t)k.m.GX - (size_t)q.x, j = e.first / (size_t)k.m.GX - (size_t)q.z;
      k.m.setBlend(e.first, blend.empty() ? (uint8_t)BL_ANGULAR : blend[j * (size_t)w + i]);
    }
    k.derive(r);
    return true;
  }
};
