// ============================================================================
//  22m. ONE HOUSE OF A MAP, FOR THE EDITOR
//      What the keys make of an ordinary house of a map: how many floors it
//      has, its walls, its colour; and one more beside a street. How that looks
//      before it is done. What becomes of the map is in city/05m_homes.inc.
// ============================================================================
struct HomeTool {
  typedef Homes::Look Look;
  int id = -1;              // the house that he has chosen, or -1: a new one follows the cross
  std::vector<MapHouse> was;  // its parts, as they were then
  Look look;                // what he has changed about it
  int character = CH_OLD;   // of the new one, and all about it
  Look fresh;
  float wide = 9, deep = 14, held = 0;
  std::vector<MapHouse> parts;  // as it would be
  const char *no = nullptr;     // why it cannot be
  GpuMesh ghost;
  std::vector<MapHouse> cast;  // what ghost shows
  vec3 lastAt{1e9f, 0, 0};
  int lastV = -1;
  bool stale = true;

  static CityPlan::Lot lot(const MapHouse &h) { return CityPlan::melLot(h); }
  static bool glassy(const MapHouse &h) { return lot(h).use == CityPlan::US_SLAB; }
  static bool same(const MapHouse &a, const MapHouse &b) {
    return a.id == b.id && a.y == b.y && Homes::same(a, b) &&
           std::equal(a.corner.begin(), a.corner.end(), b.corner.begin(), b.corner.end(), [](const MapCorner &p, const MapCorner &q) { return p.x == q.x && p.z == q.z; });
  }
  bool chosen() const { return id >= 0; }
  const MapHouse *main() const {  // the part that he pointed to
    for (const MapHouse &h : parts)
      if (!chosen() || h.id == id) return &h;
    return nullptr;
  }
  void leave() { id = -1, look = Look(), stale = true; }
  void take(int house) {
    id = house, look = Look(), was.clear(), stale = true;
    for (const auto &q : Homes::plan(cellMap(), id, look)) was.push_back(q.first);
    follow(true, {});
  }
  // The usual house of a character, to begin with.
  void usual(int c) {
    static const struct {
      float wide, deep;
      Look look;
    } K[CH_N] = {{9, 14, {130, 9, 0, 0xb87a5c}}, {24, 24, {400, Homes::GLASS, 5, 0x94928c}}, {11, 10, {65, 9, 0, 0xe6e4de}}, {28, 24, {90, 2, 0, 0x8a4632}}};
    character = std::max(0, std::min(CH_N - 1, c)), wide = K[character].wide, deep = K[character].deep, fresh = K[character].look, stale = true;
    fresh.wall |= (int)MapHouse::PAINTED;
  }
  // Works out what stands there, or would. False if the house that he has chosen is another one now.
  bool follow(bool hit, vec3 at) {
    const CellMap &m = cellMap();
    if (!stale && lastV == mapRoom.version && (chosen() || len(at - lastAt) < .05f) && hit == !(!chosen() && lastAt.x > 1e8f)) return true;
    stale = false, lastV = mapRoom.version, lastAt = hit ? at : vec3{1e9f, 0, 0};
    parts.clear(), no = nullptr;
    if (chosen()) {
      const Homes::Change c = Homes::plan(m, id, look);
      if (c.size() != was.size() || !std::equal(c.begin(), c.end(), was.begin(), [](const auto &a, const MapHouse &b) { return same(a.first, b); })) return leave(), false;
      for (const auto &q : c) {
        parts.push_back(q.second);
        if (q.second.h > q.first.h && Homes::under(m, q.first, q.first.y + q.first.h, q.second.y + q.second.h)) no = "something is above it";
      }
    } else if (hit) {
      MapHouse h{};
      if (Homes::fresh(m, {at.x, at.z}, wide, deep, fresh, h, no)) parts.push_back(h);
    }
    return true;
  }
  // d floors more or less: by half metres, until there is another number of them.
  void grow(int d) {
    const MapHouse *h = main();
    if (!h && chosen()) return;
    MapHouse q = h ? *h : MapHouse{};
    if (!h) q.h = fresh.high * .1f, q.glass = (uint8_t)fresh.glass, q.corner = {{0, 0, 3}, {0, 9, 1}, {-9, 9, 1}, {-9, 0, 1}}, q.wall = (unsigned)fresh.wall;
    const int from = lot(q).floors;
    const bool glass = glassy(q);
    for (int n = 1; n < 30; n++) {
      q.h = roundf(q.h * 2) * .5f + d * .5f;
      if (q.h < Homes::LOWEST || q.h > Homes::TALLEST) return;
      if (!glass && glassy(q)) q.glass = Homes::STONE, set().glass = Homes::STONE;  // high walls are of glass as soon as a part of them is
      if (lot(q).floors != from) break;
    }
    set().high = (int)lroundf(q.h * 10), stale = true;
    if (chosen())
      for (const MapHouse &w : was)
        if (w.id == id && w.h == q.h) look.high = 0;
  }
  Look &set() { return chosen() ? look : fresh; }
  const MapHouse *first() const {  // as it was
    for (const MapHouse &w : was)
      if (chosen() && w.id == id) return &w;
    return nullptr;
  }
  int walls() const {  // 0: with windows, 1 and more: a style of glass
    const MapHouse *h = main();
    return h ? glassy(*h) ? 1 + h->tint : 0 : fresh.glass > 24 ? 1 + fresh.tint : 0;
  }
  static const char *wallName(int k) {
    static const char *N[] = {"With windows", "Teal glass", "Bronze glass", "Grey glass", "Dark glass", "Green glass", "Blue glass"};
    return N[k];
  }
  void nextWall(int d) {
    const int to = (walls() + d + 7) % 7;
    const MapHouse *w = first();
    Look &l = set();
    if (to) l.tint = to - 1, l.glass = w && w->glass > 24 ? w->glass : Homes::GLASS;
    else l.glass = w && w->glass <= Homes::STONE ? w->glass : Homes::STONE, l.tint = w ? (int)w->tint : 0;
    stale = true;
  }
  const char *colour(int d) {
    if (walls()) return "Glass has no colour of its own. [ and ] choose another one.";
    const std::vector<int> &K = HouseTool::colours();
    Look &l = set();
    const int n = (int)K.size(), now = l.wall < 0 ? -1 : l.wall & 0xffffff;
    int i = (int)(std::find(K.begin(), K.end(), now) - K.begin());
    i = i == n ? (d > 0 ? 1 : n - 1) : (i + d + n) % n;
    if (!chosen() && K[(size_t)i] < 0) i = (i + d + n) % n;  // a new one was never any other way
    return l.wall = K[(size_t)i] < 0 ? -1 : K[(size_t)i] | (int)MapHouse::PAINTED, stale = true, nullptr;
  }
  void size(int which, int d) {  // 0 width, 1 depth
    float &v = which ? deep : wide;
    v = clampf(v + d * .5f, which ? Homes::SHORT : Homes::NARROW, which ? Homes::DEEP : Homes::WIDE), stale = true;
  }
  void copy(const MapHouse &h) {  // all about it but its outline
    set() = Look{(int)lroundf(clampf(h.h, Homes::LOWEST, Homes::TALLEST) * 10), h.glass, h.tint, (int)h.wall}, stale = true;
  }
  MapStep step(vec3 at) const {
    if (!chosen()) return MapStep::home(0, {at.x, at.z}, {wide, deep}, fresh);
    const MapCorner &c = main()->corner[0];
    return MapStep::home(id + 1, {c.x, c.z}, {0, 0}, look);
  }
  void show() {  // a little larger than the one that still stands there
    if (parts.empty()) return;
    if (!std::equal(cast.begin(), cast.end(), parts.begin(), parts.end(), same) || !ghost.n) {
      Kit k;
      k.farView = true;
      for (const MapHouse &h : parts) {
        CityPlan::Lot l = lot(h);
        CityPlan::dealAlone(l, h.b);
        k.melHouse(l, h.b, h.y, -1);
      }
      for (Vtx &v : k.mesh.v) v.p += v.n * .06f;
      ghost.free();
      if (!k.mesh.i.empty()) ghost.upload(k.mesh);
      cast = parts;
    }
    if (ghost.n) R.inst(&ghost, mat4());
  }
  template <class F>
  void lines(F &&f) const {
    for (const MapHouse &h : parts)
      for (const CityPlan::Tier &t : lot(h).tier)
        for (size_t i = 0; i < t.p.size(); i++) {
          const vec2 a = t.p[i], b = t.p[(i + 1) % t.p.size()];
          f(vec3{a.x, h.y + t.y0 + .1f, a.y}, vec3{b.x, h.y + t.y0 + .1f, b.y});
          f(vec3{a.x, h.y + t.y1, a.y}, vec3{b.x, h.y + t.y1, b.y});
          f(vec3{a.x, h.y + t.y0, a.y}, vec3{a.x, h.y + t.y1, a.y});
        }
  }
};
