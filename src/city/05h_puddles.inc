// ============================================================================
//  4n. WHERE WATER LIES
//      Puddles that somebody has painted (CellMap::PUDDLE), and water of the
//      new kind, as one small picture of the map: a point for every cell, how
//      wet it is and how high it lies. The shaders take it to draw puddles with
//      soft edges, and steps, wheels and boards ask it whether they are in one.
//      Empty in New York and on every map that has none of this.
// ============================================================================
struct Lying {
  static constexpr float APART = .9f;  // so far from the ground of its cell something can be and still be on it
  static const int PATCH = 16;         // cells along a side of the squares that near() looks at
  int x0 = 0, z0 = 0, w = 0, h = 0;    // in metres; its edge is always dry
  std::vector<uint8_t> px;             // four for each cell: puddle, open water, and the height in hundredths of a metre above CellMap::LOW, low byte first
  std::vector<uint8_t> patch;
  int version = 0;

  static bool ours(const CellMap &m, size_t c) {  // water that is not as the city made it: it has a height of its own, or is clear
    return (m.flag[c] & 15) == MC_WET && (m.own(c) || (m.flag[c] & CellMap::CLEAR));
  }
  // A tree where somebody has made a lake is not there as long as the lake is.
  static bool drowned(const CellMap &m, float x, float z) { return ours(m, (size_t)m.cz(z) * m.GX + m.cx(x)); }
  void renew(const CellMap *m) {
    int i0 = 1 << 30, j0 = 1 << 30, i1 = -1, j1 = -1;
    if (m)
      for (int j = 0; j < m->GZ; j++)
        for (int i = 0; i < m->GX; i++)
          if (const size_t c = (size_t)j * m->GX + i; (m->flag[c] & CellMap::PUDDLE) || (!m->pool.empty() && ours(*m, c)))  // the same bit as CLEAR
            i0 = std::min(i0, i), j0 = std::min(j0, j), i1 = std::max(i1, i), j1 = std::max(j1, j);
    if (i1 < 0) {
      if (w) version++;
      w = h = 0, px.clear(), patch.clear();
      return;
    }
    version++;
    i0 -= 2, j0 -= 2, w = i1 + 3 - i0, h = j1 + 3 - j0, x0 = m->X0 + i0, z0 = m->Z0 + j0;
    px.assign((size_t)w * h * 4, 0), patch.assign((size_t)(w / PATCH + 1) * (h / PATCH + 1), 0);
    for (int j = 0; j < h; j++)
      for (int i = 0; i < w; i++) {
        const int a = std::max(0, std::min(m->GX - 1, i0 + i)), b = std::max(0, std::min(m->GZ - 1, j0 + j));
        const size_t c = (size_t)b * m->GX + a;
        const bool in = m->on(i0 + i, j0 + j), wet = in && ours(*m, c), puddle = in && !wet && (m->flag[c] & 15) != MC_WET && (m->flag[c] & CellMap::PUDDLE);
        const float y = wet ? m->surface(c) / (float)CellMap::WET : m->deckAt(a, b) ? m->deckY(a, b) : m->y[c];
        const int up = std::max(0, std::min(65535, (int)lroundf((y - CellMap::LOW) * 100)));
        uint8_t *const p = &px[((size_t)j * w + i) * 4];
        p[0] = puddle ? 255 : 0, p[1] = wet ? 255 : 0, p[2] = (uint8_t)up, p[3] = (uint8_t)(up >> 8);
        if (puddle || wet) patch[(size_t)(j / PATCH) * (w / PATCH + 1) + i / PATCH] = 1;
      }
  }
  // How much of a puddle is at p, 0 to 1, soft across the edge as in the picture.
  float at(vec3 p) const {
    const float u = p.x - x0 - .5f, v = p.z - z0 - .5f;
    if (!w || !(u >= 0 && v >= 0 && u < w - 1 && v < h - 1)) return 0;
    const int i = (int)u, j = (int)v;
    const uint8_t *const q = &px[((size_t)(p.z - z0) * w + (size_t)(p.x - x0)) * 4];
    if (fabsf((q[2] | q[3] << 8) * .01f + CellMap::LOW - p.y) > APART) return 0;
    auto k = [&](int a, int b) { return px[((size_t)(j + b) * w + i + a) * 4] / 255.f; };
    return lerp(lerp(k(0, 0), k(1, 0), u - i), lerp(k(0, 1), k(1, 1), u - i), v - j);
  }
  bool near(vec3 p, float R) const {  // is there a puddle or such water within about R metres?
    if (!w) return false;
    const int n = w / PATCH + 1, k = h / PATCH + 1;
    const auto cut = [](float v, int most) { return (int)clampf(floorf(v / PATCH), 0, (float)most); };
    if (p.x + R < x0 || p.z + R < z0 || p.x - R > x0 + w || p.z - R > z0 + h) return false;
    for (int j = cut(p.z - R - z0, k - 1); j <= cut(p.z + R - z0, k - 1); j++)
      for (int i = cut(p.x - R - x0, n - 1); i <= cut(p.x + R - x0, n - 1); i++)
        if (patch[(size_t)j * n + i]) return true;
    return false;
  }
};
static Lying gLying;  // of the map that is loaded: see mapChanged()
// Does somebody step into a puddle there that was painted?
static inline bool puddleAt(vec3 p) { return gLying.w && gLying.at(p) > .55f; }
// Water so shallow that one drives through it. None that the cities came with is.
static constexpr float FORD = .5f;
static inline bool fordAt(vec3 p) {
  if (!cellLand()) return false;
  const float d = waterY(p.x, p.z) - terrainY(p.x, p.z);
  return d > 0 && d < FORD;
}
