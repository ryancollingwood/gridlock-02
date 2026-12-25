// ============================================================================
//  4d. THE LAND OF MELBOURNE
//      A model made of one-metre cells, packed into 00_melbourne_data.inc by
//      tools/minecraft. This file unpacks it, once, when somebody first asks.
// ============================================================================

static const CellMap &melbourneCells() {
  static const CellMap all = [] {
    std::vector<uint8_t> z;
    z.reserve(MEL_ZIP + 160);
    uint32_t w = 0;
    int k = 0;
    for (const char *s : MEL_DATA)
      for (; *s; s++) {
        w = w * 85 + (uint32_t)(*s - 35 - (*s > '\\'));
        if (++k < 5) continue;
        for (int b = 24; b >= 0; b -= 8) z.push_back((uint8_t)(w >> b));
        w = 0;
        k = 0;
      }
    CellMap m;
    m.name = "MELBOURNE";
    m.X0 = MEL_X0;
    m.Z0 = MEL_Z0;
    m.Y0 = MEL_Y0;
    const Inflate raw(z.data(), std::min(z.size(), (size_t)MEL_ZIP), MEL_RAW);
    std::string why;
    if (!raw.ok || !m.unpack(raw.out, why)) {
      fprintf(stderr, "the Melbourne map is damaged\n");
      exit(1);
    }
    // Numbers are places in the lists of the data. What a house looks like depends on them, so they stay as they are.
    static const int GRID = 21;  // the first nodes are the crossings of the inner city, and all of these have signals
    for (const MelNode &q : MEL_NODE) m.node.push_back({(int)m.node.size(), q.x, q.y, q.z, (int)m.node.size() < GRID});
    for (const MelRoad &r : melRoads()) m.road.push_back({(int)m.road.size(), r.name, r.a, r.b, r.kind, r.tram, r.hw, r.p});
    for (const MelHouse &h : MEL_HOUSE) {
      MapHouse o{(int)m.house.size(), h.y, h.h, h.glass, h.tint, h.wall, h.b, {}};
      for (int i = 0; i < h.n; i++) o.corner.push_back({MEL_CORNER[h.corner + i].x, MEL_CORNER[h.corner + i].z, MEL_CORNER[h.corner + i].face});
      m.house.push_back(std::move(o));
    }
    m.next = (int)std::max({m.node.size(), m.road.size(), m.house.size()});
    return m;
  }();
  return all;
}
static const CellMap *gCells = nullptr;  // a map from a file, or none: see useMap
static const CellMap &cellMap() { return gCells ? *gCells : melbourneCells(); }
