// ============================================================================
//  4q. ONE HOUSE OF A MAP
//      What somebody can do to a single ordinary house: how high it is, whether
//      its walls are of stone or of glass, its colour; and put down one more
//      beside a street. The parts that a converted map has cut a building into
//      change together. What a house looks like in the end is up to
//      CityPlan::melLot; here is only what the map says about it.
// ============================================================================
struct Homes {
  static constexpr float LOWEST = 3, TALLEST = 250;      // metres that somebody can make one high. One that came with a map may be anything that its file allows
  static constexpr float NARROW = 5, WIDE = 60, SHORT = 6, DEEP = 60;  // of a new one
  static constexpr float STEP = .5f, BACK = 8;           // a new one that does not fit is moved back from the street in such steps, so far at most
  static const int STONE = 9, GLASS = 40;                // percent of glass that melLot takes for a wall with windows, and for one of glass
  // What is to change; -1 (high: 0) leaves that as it is.
  struct Look {
    int high = 0;  // tenths of a metre
    int glass = -1, tint = -1, wall = -1;  // as in MapHouse
    bool none() const { return !high && glass < 0 && tint < 0 && wall < 0; }
    bool sane() const {
      return (!high || (high >= LOWEST * 10 && high <= TALLEST * 10)) && glass >= -1 && glass <= 100 && tint >= -1 && tint <= 5 && wall >= -1 && wall <= (int)(MapHouse::PAINTED | 0xffffff);
    }
  };
  typedef std::vector<std::pair<MapHouse, MapHouse>> Change;  // every part, before and after

  static const MapHouse *find(const CellMap &m, int id) {
    const int i = CellMap::find(m.house, id);
    return i < 0 ? nullptr : &m.house[(size_t)i];
  }
  // All parts of the building, as they would be.
  static Change plan(const CellMap &m, int id, const Look &l) {
    Change o;
    const MapHouse *h = find(m, id);
    if (!h) return o;
    const float up = l.high ? l.high * .1f - h->h : 0;
    for (const MapHouse &q : m.house) {
      if (!Structure::together(*h, q)) continue;
      MapHouse to = q;
      if (l.high) to.h = q.id == id ? l.high * .1f : std::max(1.f, std::min(400.f, q.h + up));  // as many metres more or less: where two parts meet there is no wall
      if (l.glass >= 0) to.glass = (uint8_t)l.glass;
      if (l.tint >= 0) to.tint = (uint8_t)l.tint;
      if (l.wall >= 0) to.wall = (unsigned)l.wall;
      o.push_back({q, to});
    }
    return o;
  }
  // Whether blocks or a deck hang in the room that it would grow into.
  static bool under(const CellMap &m, const MapHouse &h, float y0, float y1) {
    CellRect r;
    for (const MapCorner &c : h.corner) r.add(m.cx(c.x), m.cz(c.z));
    r = r.on(m);
    for (int j = r.j0; j <= r.j1; j++)
      for (int i = r.i0; i <= r.i1; i++) {
        if (!Shaping::inside(h, {m.X0 + i + .5f, m.Z0 + j + .5f})) continue;
        if (m.deckAt(i, j)) return true;
        for (const CellMap::Columns *c : {&m.stand, &m.thin})
          for (uint32_t n = c->first[j * m.GX + i]; n < c->first[j * m.GX + i + 1]; n++)
            if (m.Y0 + c->run[n].b * .5f > y0 && m.Y0 + c->run[n].a * .5f < y1) return true;
      }
    return false;
  }
  static bool same(const MapHouse &a, const MapHouse &b) { return a.alike(b); }
  static bool change(Shaping &k, int id, const Look &l, Change &done) {
    if (!l.sane()) return k.no("a house cannot be like that");
    done = plan(k.m, id, l);
    if (done.empty()) return k.no("that house is not there any more");
    if (std::all_of(done.begin(), done.end(), [](const auto &q) { return same(q.first, q.second); })) return k.no("it is like that already");
    for (const auto &q : done)
      if (q.second.h > q.first.h && under(k.m, q.first, q.first.y + q.first.h, q.second.y + q.second.h)) return k.no("something is above it");
    for (const auto &q : done) put(k, q.second);
    return true;
  }
  static void put(Shaping &k, const MapHouse &to) {
    CellMap &m = k.m;
    MapHouse &h = m.house[(size_t)CellMap::find(m.house, to.id)];
    h.wear(to);
    for (const MapCorner &c : h.corner) k.changed.add(m.cx(c.x), m.cz(c.z));
    k.changed = k.changed.on(m);
  }
  // From one side of a change to the other, if the house is still as that change has left it.
  static bool back(Shaping &k, const Change &c, bool again) {
    for (const auto &q : c) {
      const MapHouse *h = find(k.m, q.first.id);
      if (!h || !same(*h, again ? q.first : q.second)) return k.no("somebody has changed that house since");
    }
    for (const auto &q : c) put(k, again ? q.second : q.first);
    return true;
  }

  // ---- one more ----
  struct Place {
    const char *no = nullptr;  // why there is none
    vec2 a, b, back;           // the ends of its front, and the way to its yard
    float sg = 1, hw = 0, deep = 0;
  };
  // Beside the street that is nearest to p, its front towards it, and p in the middle of that front if there is room.
  static Place place(const CellMap &m, vec2 p, float wide, float deep) {
    Place o;
    if (!(wide >= NARROW && wide <= WIDE && deep >= SHORT && deep <= DEEP)) return o.no = "a house cannot have that size", o;
    const Shaping k(const_cast<CellMap &>(m));
    const float y = m.land(p.x, p.y);
    const Shaping::On on = k.nearest(p, 45, &y);
    if (on.road < 0) return o.no = "it needs a street beside it", o;
    const MapRoad &q = m.road[(size_t)on.road];
    const float edge = q.hw + Shaping::walkOf(q);
    const vec2 way = norm(vec2{q.p[on.k].x - q.p[on.k - 1].x, q.p[on.k].z - q.p[on.k - 1].z}), to = p - vec2{on.p.x, on.p.z};
    o.sg = dot(to, vec2{-way.y, way.x}) < 0 ? -1.f : 1.f, o.hw = q.hw, o.deep = deep;
    o.back = vec2{-way.y, way.x} * o.sg;
    const vec2 mid{on.p.x, on.p.z};
    CellRect r;
    const float R = wide + deep + edge + BACK + 4;
    r.add(m.cx(p.x - R), m.cz(p.y - R)), r.add(m.cx(p.x + R), m.cz(p.y + R)), r = r.on(m);
    // 1: free, 0: not. The neighbours are looked at by fits() itself.
    auto free_ = [&](int i, int j) {
      const int c = m.coverAt(i, j);
      return k.bare(i, j) && c != MC_ROAD && c != MC_WALK && c != MC_TRACK && c != MC_WET && !m.deckAt(i, j) && !k.needed(k.mid(i), k.mid(j, true));
    };
    uint8_t cell;
    auto at = [&](float x, float z) -> uint8_t * {
      const int i = m.cx(x), j = m.cz(z);
      if (i < r.i0 || j < r.j0 || i > r.i1 || j > r.j1) return nullptr;
      return cell = free_(i, j), &cell;
    };
    const float first = std::max(edge + .2f, dot(to, o.back));
    for (float set = first; set <= first + BACK; set += STEP) {
      const vec2 c = mid + o.back * set;
      o.a = c - way * (wide * .5f), o.b = c + way * (wide * .5f);
      if (!k.fits(o.a, way, wide, o.back, deep, at)) continue;
      const vec2 u = way;
      for (const CellMap::Tree &t : m.tree)
        if (const vec2 d = vec2{t.x, t.z} - o.a; !t.gone() && dot(d, u) > -.5f && dot(d, u) < wide + .5f && dot(d, o.back) > -.5f && dot(d, o.back) < deep + .5f)
          return o.no = "a tree is in the way", o;
      return o;
    }
    return o.no = "there is no room for it beside a footway", o;
  }
  // The house as it would be. Its number is that of the next thing that the map gets.
  static bool fresh(const CellMap &m, vec2 p, float wide, float deep, const Look &l, MapHouse &to, const char *&no) {
    const Place o = place(m, p, wide, deep);
    if ((no = o.no)) return false;
    to = MapHouse{};
    to.id = to.b = m.next, to.made = true;
    to.h = l.high * .1f, to.glass = (uint8_t)std::max(0, l.glass), to.tint = (uint8_t)std::max(0, l.tint), to.wall = (unsigned)std::max(0, l.wall);
    to.corner = Shaping::outline(o.a, o.b, o.back, o.deep, o.sg, o.hw);
    const vec2 f = Shaping::front(to);
    to.y = m.land(f.x, f.y);
    return true;
  }
  static bool add(Shaping &k, vec2 p, float wide, float deep, const Look &l) {
    CellMap &m = k.m;
    const char *no = nullptr;
    MapHouse h{};
    if (!l.sane() || !l.high || l.glass < 0 || l.tint < 0 || l.wall < 0) return k.no("a house cannot be like that");
    if (m.house.size() >= 19000) return k.no("the map has too many houses");
    if (!fresh(m, p, wide, deep, l, h, no)) return k.no(no);
    m.next++;
    for (const MapCorner &c : h.corner) k.changed.add(m.cx(c.x), m.cz(c.z));
    m.house.push_back(h);
    k.faces(m.house.size() - 1, 0);
    k.changed = k.changed.on(m);
    return true;
  }
};
