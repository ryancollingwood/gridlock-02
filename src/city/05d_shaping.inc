// ============================================================================
//  4i. SHAPING A MAP
//      What somebody does who makes a map: brushes for the land, roads that
//      shape the ground they run on, and blocks that fill with houses.
//
//      The land as the brush left it (CellMap::base) is kept apart from the
//      land with roads on it, which is always worked out from it anew. So a
//      road that goes leaves no trace, and a hill can be moved below a road.
//
//      The same steps in the same order give the same map on every computer:
//      heights are rounded to 1/32 m, as in the file, and chance comes from Rng.
//      Nothing here draws or knows the game; see MapRoom for that.
// ============================================================================
struct CellRect {
  int i0 = 1 << 30, j0 = 1 << 30, i1 = -1, j1 = -1;  // both ends belong to it
  bool none() const { return i1 < i0 || j1 < j0; }
  void add(int i, int j) { i0 = std::min(i0, i), j0 = std::min(j0, j), i1 = std::max(i1, i), j1 = std::max(j1, j); }
  void add(const CellRect &r) {
    if (!r.none()) add(r.i0, r.j0), add(r.i1, r.j1);
  }
  CellRect wider(int n) const { return none() ? *this : CellRect{i0 - n, j0 - n, i1 + n, j1 + n}; }
  CellRect on(const CellMap &m) const { return none() ? *this : CellRect{std::max(i0, 0), std::max(j0, 0), std::min(i1, m.GX - 1), std::min(j1, m.GZ - 1)}; }
  size_t cells() const { return none() ? 0 : (size_t)(i1 - i0 + 1) * (size_t)(j1 - j0 + 1); }
};

// One dab of the brush, or one pull of the ramp.
struct Stroke {
  enum Tool { RAISE, LEVEL, SMOOTH, RAMP, PAINT, PUDDLE, BLEND, TOOLS };
  static constexpr float LEAST = .5f, MOST = 40, FAR = 200;  // radius; length of a ramp
  static constexpr float FINE = 1.5f;  // a brush smaller than this may hold no middle of a cell: the cell under it always counts, and fully
  static constexpr float FREE = 1000;                         // for till: no limit
  int tool = RAISE;
  vec3 p, q;           // q: the other end of a ramp
  float R = 8;         // of the brush; half the width of a ramp
  float amount = .5f;  // metres up or down; how much of the way for LEVEL and SMOOTH; below 0 PUDDLE wipes puddles away
  int cover = MC_GRASS;  // for BLEND a BlendKind
  bool walks = false;  // footways that came with the map change, too; its roads and tram tracks never do
  float till = FREE;   // the height at which RAISE stops, up or down
  static constexpr float SHALLOW = .3f, DEEP = 10;
  float depth = CellMap::POOL;  // of the water that PAINT leaves
  bool fixed = false;           // and it stands exactly as high as p. Otherwise like the water beside it, or like the ground there
};

struct RoadType {
  const char *name;
  int kind, tram;
  float hw, walk;  // between the kerbs, half; the footway beside it
};
static const RoadType ROAD_TYPES[] = {{"Lane, one way", 2, 0, 3, 3}, {"Street", 1, 0, 5.2f, 4}, {"Wide street", 0, 0, 7.6f, 4}, {"Avenue", 0, 0, 11.4f, 5}};
static const int ROAD_TYPE_N = sizeof ROAD_TYPES / sizeof *ROAD_TYPES;
enum Character { CH_OLD, CH_OFFICES, CH_SUBURB, CH_DOCKS, CH_N };
static const char *const CHARACTERS[CH_N] = {"Old town", "Offices", "Suburb", "Docks"};

struct Shaping {
  static constexpr float KERB = .15f, SLOPE = .1f, BANK = .5f, ROUND = 9.5f, REACH = 46,
                         TALL = 3, TRACK = 3.25f;  // TRACK: so far from the middle of a street lie its tram tracks. ROUND: where a road ends; TALL: more air than that makes a bridge
  static const int EDGE = 30, NODE_MOST = 4;
  // From one road up to another that passes over it: DECK, and 4.1 m for a bus. TRAMS: the same over tracks, for the poles of the wires.
  // Less than TALL between them, and they meet in a junction.
  static constexpr float CLEAR = 5, TRAMS = 8.5f;
  CellMap &m;
  std::string why;  // it was refused
  CellRect changed;
  explicit Shaping(CellMap &map) : m(map) {}
  bool no(const char *s) { return why = s, false; }

  static float grain(float v) { return floorf(v * 32 + .5f) / 32; }
  void own() {  // from now on the land without its roads is kept apart
    if (!m.base.empty()) return;
    m.base = m.y;
    m.under = m.flag;
    m.deckBase = {m.bx, m.bz, m.bw, m.bh, m.dy, m.over};
  }
  bool bare(int i, int j) const {  // nothing out of blocks stands there, and the player can get there
    const int c = j * m.GX + i;
    return m.on(i, j) && !m.outsideAt(i, j) && m.stand.first[c] == m.stand.first[c + 1] && m.thin.first[c] == m.thin.first[c + 1];
  }
  float mid(int i, bool z = false) const { return (z ? m.Z0 : m.X0) + i + .5f; }
  float ground(float x, float z) const { return CellMap::tri(m.base.empty() ? m.y : m.base, m.GX, m.GZ, x - m.X0 - .5f, z - m.Z0 - .5f); }

  // Whether the roof of a tunnel is there, and how high. Of the map without its drawn roads, as base.
  bool roofed(int i, int j, float *y = nullptr) const {
    const bool own_ = !m.base.empty();
    const int a = i - (own_ ? m.deckBase.bx : m.bx), b = j - (own_ ? m.deckBase.bz : m.bz), w = own_ ? m.deckBase.bw : m.bw, h = own_ ? m.deckBase.bh : m.bh;
    if (a < 0 || b < 0 || a >= w || b >= h) return false;
    const size_t c = (size_t)b * w + a;
    if (!CellMap::soil((own_ ? m.deckBase.over : m.over)[c])) return false;
    if (y) *y = (own_ ? m.deckBase.dy : m.dy)[c];
    return true;
  }
  // Somebody at height y works on top of a tunnel there, and not in it.
  bool above(int i, int j, float y) const {
    float up;
    return roofed(i, j, &up) && fabsf(up - y) < fabsf((m.base.empty() ? m.y : m.base)[(size_t)j * m.GX + i] - y);
  }

  // Somebody at height y works on top of a bridge there, and does not see the land far below its deck: at the end of a road that is the river bed.
  bool hidden(int i, int j, float y) const {
    if (!m.deckAt(i, j) || m.roofAt(i, j)) return false;
    const float up = m.deckY(i, j), low = (m.base.empty() ? m.y : m.base)[(size_t)j * m.GX + i];
    return up - low >= 1.5f && fabsf(up - y) < fabsf(low - y);
  }

  float ownWater(float x, float z) const {  // the surface there, if it is one with a height of its own, or far below
    const int i = m.cx(x), j = m.cz(z);
    const size_t c = (size_t)j * m.GX + i;
    return m.on(i, j) && !m.under.empty() && (m.under[c] & 15) == MC_WET && m.own(c) ? m.surface(c) / (float)CellMap::WET : -1e9f;
  }

  // ---- the brush ----
  static bool sane(const Stroke &s) {
    auto fine = [](vec3 p) { return fabsf(p.x) < 4000 && fabsf(p.z) < 4000 && p.y >= CellMap::LOW && p.y <= CellMap::HIGH; };
    return s.tool >= 0 && s.tool < Stroke::TOOLS && fine(s.p) && fine(s.q) && s.R >= Stroke::LEAST && s.R <= Stroke::MOST && fabsf(s.amount) <= 5 &&
           fabsf(s.till) <= Stroke::FREE && s.depth >= Stroke::SHALLOW && s.depth <= Stroke::DEEP &&
           (s.tool == Stroke::BLEND ? s.cover >= 0 && s.cover < BLENDS
                                    : s.cover == MC_GRASS || s.cover == MC_DIRT || s.cover == MC_WET || s.cover == MC_PLAZA || s.cover == MC_STONE) &&
           (s.tool != Stroke::RAMP || (len(flat(s.q - s.p)) >= 2 && len(flat(s.q - s.p)) <= Stroke::FAR));
  }
  static CellRect reach(const CellMap &m, const Stroke &s) {
    CellRect r;
    for (vec3 p : {s.p, s.tool == Stroke::RAMP ? s.q : s.p}) r.add(m.cx(p.x - s.R), m.cz(p.z - s.R)), r.add(m.cx(p.x + s.R), m.cz(p.z + s.R));
    return r.on(m);
  }
  bool stroke(const Stroke &s) {
    if (!sane(s)) return no("that is no stroke of a brush");
    own();
    const CellRect r = reach(m, s);
    if (r.none()) return no("that is outside the map");
    std::vector<float> &y = m.base;
    const std::vector<float> was = s.tool == Stroke::SMOOTH ? y : std::vector<float>();
    const bool pours = s.tool == Stroke::PAINT && s.cover == MC_WET;
    // How high new water stands; water that is there already goes on at its own height.
    int stands = (int)lroundf((s.fixed ? s.p.y : grain(s.p.y - s.depth) + s.depth) * CellMap::WET);
    stands = std::max(CellMap::WET_LOW + CellMap::SHALLOW, std::min(CellMap::WET_HIGH, stands));
    int clear = CellMap::CLEAR;
    if (pours) {
      float near = 1e9f;
      const CellRect w = r.wider(2).on(m);
      for (int j = w.j0; j <= w.j1; j++)
        for (int i = w.i0; i <= w.i1; i++)
          if (const float d = len(vec2{mid(i) - s.p.x, mid(j, true) - s.p.z}); (m.under[j * m.GX + i] & 15) == MC_WET && d < near)
            near = d, stands = s.fixed ? stands : m.surface((size_t)j * m.GX + i), clear = m.under[j * m.GX + i] & CellMap::CLEAR;
    }
    const vec3 way = flat(s.q - s.p);
    const float L = len(way);
    // How far a cell is from the brush.
    auto off = [&](int i, int j) {
      if (s.R < Stroke::FINE && i == m.cx(s.p.x) && j == m.cz(s.p.z)) return 0.f;
      return len(vec2{mid(i) - s.p.x, mid(j, true) - s.p.z});
    };
    for (int j = r.j0; j <= r.j1; j++)
      for (int i = r.i0; i <= r.i1; i++) {
        if (s.tool == Stroke::BLEND) {  // anywhere: only the picture changes
          if (!m.outsideAt(i, j) && off(i, j) <= s.R) m.setBlend((size_t)j * m.GX + i, (uint8_t)s.cover);
          continue;
        }
        if (above(i, j, s.p.y)) continue;  // the ground there is the roof of a tunnel, and what lies below is its floor
        if (s.tool == Stroke::PUDDLE) {  // also on the streets of the city: no height changes
          uint8_t &u = m.under[j * m.GX + i];
          if (bare(i, j) && (u & 15) != MC_WET && off(i, j) <= s.R)
            u = (uint8_t)(s.amount > 0 ? u | CellMap::PUDDLE : u & ~CellMap::PUDDLE);
          continue;
        }
        if (const int was_ = m.under[j * m.GX + i] & 15; was_ == MC_ROAD || was_ == MC_TRACK || (was_ == MC_WALK && !s.walks)) continue;  // a street of the city
        if (!bare(i, j) || (pours && needed(mid(i), mid(j, true)))) continue;
        const int c = j * m.GX + i;
        const vec3 at{mid(i) - s.p.x, 0, mid(j, true) - s.p.z};
        float d = off(i, j), t = 0, R = s.R;
        if (s.tool == Stroke::RAMP) {
          t = sat(dot(at, way) / (L * L));
          d = len(at - way * t), R = std::max(R, .71f);  // narrower, it would pass between the middles of cells
        }
        if (d > R) continue;
        if (s.tool == Stroke::SMOOTH && hidden(i, j, s.p.y)) continue;
        const bool wet = (m.under[c] & 15) == MC_WET;
        const float k = 1 - d / R, soft = k * k * (3 - 2 * k);
        float h = y[c];
        switch (s.tool) {
          case Stroke::RAISE:
            h += s.amount * soft;
            if (s.till != Stroke::FREE)  // what is beyond it already stays
              h = s.amount > 0 ? std::max(y[c], std::min(h, s.till)) : std::min(y[c], std::max(h, s.till));
            break;
          case Stroke::LEVEL: {
            const float gap = s.p.y - h, step = gap * sat(s.amount * std::min(1.f, k * 3)), least = 1 / 32.f;
            // Less than grain() keeps would be lost, and the land would stop short of the height. Only in the flat middle: the edge stays soft.
            h += s.amount > 0 && k * 3 >= 1 && fabsf(step) < least ? clampf(gap, -least, least) : step;
            break;
          }
          case Stroke::RAMP: h += (s.p.y + (s.q.y - s.p.y) * t - h) * sat(k * 3); break;
          case Stroke::SMOOTH: {
            float sum = 0;
            int n = 0;
            for (int b = std::max(0, j - 1); b <= std::min(m.GZ - 1, j + 1); b++)
              for (int a = std::max(0, i - 1); a <= std::min(m.GX - 1, i + 1); a++)
                if (((m.under[b * m.GX + a] & 15) != MC_WET || wet) && !hidden(a, b, s.p.y)) sum += was[b * m.GX + a], n++;
            h += (sum / n - h) * sat(s.amount * soft * 2);
            break;
          }
          case Stroke::PAINT:
            if (pours) {  // water that is there keeps its surface, unless he has said how high
              const int to = wet && !s.fixed ? m.surface((size_t)c) : stands;
              h = CellMap::bed(to, to / (float)CellMap::WET - s.depth);
              if (!CellMap::holds(h, to)) continue;
              y[c] = h, m.under[c] = (uint8_t)((m.under[c] & ~(15 | CellMap::CLEAR)) | MC_WET | (wet ? m.under[c] & CellMap::CLEAR : clear));
              m.setSurface((size_t)c, to);
              continue;
            }
            if (wet && m.own((size_t)c))
              h = m.surface((size_t)c) / (float)CellMap::WET;
            else if (wet)
              h += h < -3 ? -h : CellMap::POOL;
            m.under[c] = (uint8_t)((m.under[c] & ~(wet ? 15 | CellMap::CLEAR : 15)) | s.cover);
            m.setPool((size_t)c, CellMap::AS_BEFORE);
        }
        if (wet && s.tool != Stroke::PAINT) {  // the bed: the surface stays as it is, and the brush never makes land of water
          const int up = m.surface((size_t)c);
          if (!CellMap::holds(y[c], up)) continue;
          y[c] = CellMap::bed(up, h), m.setSurface((size_t)c, up);
          continue;
        }
        y[c] = grain(clampf(h, -20, 200));
      }
    derive(r);
    return true;
  }

  bool needed(float x, float z, float far = 8) const {  // beside a place that every map has: there must be land
    const MapPlaces &q = m.place;
    auto by = [&](vec3 p) { return fabsf(p.x - x) < far && fabsf(p.z - z) < far; };
    auto any = [&](const auto &v) { return std::any_of(v.begin(), v.end(), [&](const auto &k) { return by(k.p); }); };
    return by(q.home) || any(q.hospital) || any(q.police) || any(q.paint) || any(q.stall) || any(q.flat);
  }

  // ---- the land with its roads ----
  static float walkOf(const MapRoad &r) {
    for (const RoadType &t : ROAD_TYPES)
      if (fabsf(t.hw - r.hw) < .05f) return t.walk;
    return 4;
  }
  CellRect box(const MapRoad &r, float more) const {
    CellRect o;
    for (vec3 p : r.p) o.add(m.cx(p.x - more), m.cz(p.z - more)), o.add(m.cx(p.x + more), m.cz(p.z + more));
    return o.on(m);
  }
  int ways(int id) const {
    int n = 0;
    for (const MapRoad &r : m.road) n += (r.a == id) + (r.b == id);
    return n;
  }
  bool tiered() const {  // is there a road with heights of its own?
    return std::any_of(m.road.begin(), m.road.end(), [](const MapRoad &q) { return q.high; });
  }
  // What the roads want of the cells of a rectangle. Where a road with heights of its own is near, those that pass each other are kept apart: at has
  // the lower one then.
  struct Near {
    float w = 0, h = 0, kerb = 1e9f, walk = 1e9f, track = 1e9f;
  };  // weights, heights by weight; metres to the nearest kerb, below 0 on the road; to the far edge of the footway; to the middle of a street with trams
  struct Touch {
    int next;
    const MapRoad *q;
    float w, h, kerb, walk, d;
  };
  struct Look {
    CellRect all;
    int W = 0;
    std::vector<Near> at, top, side;  // top: the road over that one; side: those beside which the land is a bank there. Both by how_
    std::vector<uint8_t> how_;        // 0: as ever; 1: a road with heights of its own is near; 2: one passes over another; 3: there would be three
    size_t of(int i, int j) const { return (size_t)(j - all.j0) * W + (i - all.i0); }
    const Near &near(int i, int j) const { return at[of(i, j)]; }
    const Near &over(int i, int j) const { return top[of(i, j)]; }
    const Near &beside(int i, int j) const { return side[of(i, j)]; }
    int how(int i, int j) const { return how_.empty() ? 0 : how_[of(i, j)]; }
  };
  static bool meet(const MapRoad &p, const MapRoad &q) { return p.a == q.a || p.a == q.b || p.b == q.a || p.b == q.b; }
  Look look(CellRect r) const {
    Look o;
    o.all = r;
    const int W = r.i1 - r.i0 + 1, H = r.j1 - r.j0 + 1;
    o.W = W;
    std::vector<Near> &at = o.at;
    at.resize((size_t)W * H);
    std::vector<Touch> near_;  // every road that reaches a cell, one after another from first[cell]. Only if one of them has heights of its own
    std::vector<int> first;
    if (std::any_of(m.road.begin(), m.road.end(), [&](const MapRoad &q) {
          const CellRect b = box(q, REACH + q.hw);
          return q.high && b.i0 <= r.i1 && b.i1 >= r.i0 && b.j0 <= r.j1 && b.j1 >= r.j0;
        }))
      first.assign(at.size(), -1), o.how_.assign(at.size(), 0);
    for (const MapRoad &q : m.road) {
      if (!q.made) continue;
      const CellRect b = box(q, REACH + q.hw);
      if (b.i0 > r.i1 || b.i1 < r.i0 || b.j0 > r.j1 || b.j1 < r.j0) continue;
      const float walk = walkOf(q);
      std::vector<vec2> best;  // for this road alone: distance, height
      best.assign(at.size(), {1e9f, 0});
      std::vector<uint8_t> below(at.size(), 0);  // the road runs through a tunnel there
      const float out = REACH + q.hw;
      for (size_t k = 1; k < q.p.size(); k++) {
        const vec3 a = q.p[k - 1], e = q.p[k] - a;
        const float L2 = e.x * e.x + e.z * e.z;
        if (L2 < 1e-6f) continue;
        const int i0 = std::max(r.i0, m.cx(std::min(a.x, a.x + e.x) - out)), i1 = std::min(r.i1, m.cx(std::max(a.x, a.x + e.x) + out)),
                  j0 = std::max(r.j0, m.cz(std::min(a.z, a.z + e.z) - out)), j1 = std::min(r.j1, m.cz(std::max(a.z, a.z + e.z) + out));
        for (int j = j0; j <= j1; j++)
          for (int i = i0; i <= i1; i++) {
            const float x = mid(i) - a.x, z = mid(j, true) - a.z, t = sat((x * e.x + z * e.z) / L2), dx = x - e.x * t, dz = z - e.z * t, d = dx * dx + dz * dz;
            vec2 &o = best[(size_t)(j - r.j0) * W + (i - r.i0)];
            if (d >= o.x) continue;
            o = {d, a.y + e.y * t};
            float up;
            below[(size_t)(j - r.j0) * W + (i - r.i0)] = roofed(m.cx(a.x + e.x * t), m.cz(a.z + e.z * t), &up) && up - o.y > TALL;
          }
      }
      vec3 round[2];  // cars turn where a road ends
      int rounds = 0;
      if (ways(q.a) == 1) round[rounds++] = q.p[0];
      if (ways(q.b) == 1) round[rounds++] = q.p.back();
      for (size_t c = 0; c < at.size(); c++) {
        if (best[c].x > out * out) continue;
        // The walls of a tunnel, and the hill behind them, are no bank of the road in it.
        if (below[c] && m.base[(size_t)(r.j0 + (int)(c / (size_t)W)) * m.GX + (size_t)(r.i0 + (int)(c % (size_t)W))] - best[c].y > TALL) continue;
        const float d = sqrtf(best[c].x), w = 1 / ((best[c].x + .05f) * (best[c].x + .05f));
        // And the other way round: a road over a tunnel has no bank on its floor.
        if (const int i = r.i0 + (int)(c % (size_t)W), j = r.j0 + (int)(c / (size_t)W); d - q.hw - walk > 0
            && best[c].y - m.base[(size_t)j * m.GX + i] > TALL && roofed(i, j)) continue;
        Near &n = at[c];
        n.w += w;
        n.h += w * best[c].y;
        float kerb = d - q.hw;
        for (int k = 0; k < rounds; k++)
          kerb = std::min(kerb, len(vec2{mid(r.i0 + (int)(c % (size_t)W)) - round[k].x, mid(r.j0 + (int)(c / (size_t)W), true) - round[k].z}) - ROUND);
        n.kerb = std::min(n.kerb, kerb);
        n.walk = std::min(n.walk, kerb - walk);
        if (q.tram) n.track = std::min(n.track, d);
        if (first.empty()) continue;
        near_.push_back({first[c], &q, w, best[c].y, kerb, kerb - walk, d}), first[c] = (int)near_.size() - 1;
        if (q.high) o.how_[c] = 1;
      }
    }
    if (std::find(o.how_.begin(), o.how_.end(), 1) == o.how_.end()) return o;
    o.top.resize(at.size()), o.side.resize(at.size());
    std::vector<const Touch *> v;
    for (size_t c = 0; c < at.size(); c++) {
      if (!o.how_[c]) continue;
      v.clear();
      for (int k = first[c]; k >= 0; k = near_[(size_t)k].next) v.push_back(&near_[(size_t)k]);
      const float land = m.base[(size_t)(r.j0 + (int)(c / (size_t)W)) * m.GX + (size_t)(r.i0 + (int)(c % (size_t)W))];
      auto put = [](Near &n, const Touch &t) {
        n.w += t.w, n.h += t.w * t.h;
        n.kerb = std::min(n.kerb, t.kerb), n.walk = std::min(n.walk, t.walk);
        if (t.q->tram) n.track = std::min(n.track, t.d);
      };
      float low = 1e9f, up = 1e9f;
      bool high = false, more = false;
      for (const Touch *t : v)
        if (t->walk > 0) {
          if (!t->q->high || t->h - land <= TALL + t->walk * BANK) put(o.side[c], *t);  // a bridge has no bank
        } else
          low = std::min(low, t->h), high |= t->q->high;
      if (low > 1e8f) {
        at[c] = o.side[c];
        continue;
      }
      for (const Touch *t : v)
        if (high && t->walk <= 0 && t->h - low >= TALL) up = std::min(up, t->h);
      // Those that lie there at about that height, and whatever used to have a say in it: only roads that pass each other have none.
      auto level = [&](float from, float to) {
        Near n;
        auto in = [&](const Touch *t) { return t->walk <= 0 && t->h >= from && t->h < to; };
        for (const Touch *t : v) {
          bool with = in(t) || t->walk > 0;
          for (const Touch *u : v)
            if (with && !in(t) && in(u) && (t->q->high || u->q->high)) with = meet(*t->q, *u->q) && fabsf(t->h - u->h) < TALL;
          if (with) put(n, *t);
        }
        return n;
      };
      at[c] = level(-1e9f, up);
      if (up > 1e8f) continue;
      for (const Touch *t : v) more |= t->walk <= 0 && t->h - up >= TALL;
      o.top[c] = level(up, 1e9f), o.how_[c] = more ? 3 : 2;
    }
    return o;
  }
  // Is there a bridge at that cell? It has to be one with a road.
  bool spans(const Look &k, int i, int j) const {
    const Near &n = k.near(i, j);
    if (const int how = k.how(i, j)) {
      if (how > 1) return false;  // whatever the land does later, the lower one of the two stays on it: there is room for one deck only
      for (int b = std::max(k.all.j0, j - 1); b <= std::min(k.all.j1, j + 1); b++)
        for (int a = std::max(k.all.i0, i - 1); a <= std::min(k.all.i1, i + 1); a++)
          if (k.how(a, b) > 1 && fabsf(k.over(a, b).h / k.over(a, b).w - n.h / n.w) < 1.5f) return true;  // the deck over a cutting begins on firm ground
    }
    return airy(n, i, j);
  }
  bool airy(const Near &n, int i, int j) const {
    const int c = j * m.GX + i;
    if (const CellMap::Decks &o = m.deckBase; i >= o.bx && j >= o.bz && i < o.bx + o.bw && j < o.bz + o.bh)
      // it runs over a bridge that is there
      if (const size_t k = (size_t)(j - o.bz) * o.bw + (i - o.bx); o.over[k] && fabsf(o.dy[k] - n.h / n.w) < 1.5f) return true;
    if ((m.under[c] & 15) == MC_WET && m.own((size_t)c)) return n.h / n.w > m.surface((size_t)c) / (float)CellMap::WET + KERB;  // however deep it is
    const float air = n.h / n.w - m.base[c];
    return air > TALL || ((m.under[c] & 15) == MC_WET && air > CellMap::POOL);  // water that is higher than the road gives way to it
  }
  // Works out the land in r from what the brush left and the roads that somebody has drawn.
  void derive(CellRect r) {
    own();
    r = r.on(m);
    if (r.none()) return;
    const bool tiers = tiered();
    const CellRect in = r.wider(tiers ? 2 : 1).on(m);  // what a cell becomes depends on those beside it, so they have to be looked at again, too
    const Look look_ = look(r.wider(tiers ? 4 : 2).on(m));
    auto spans = [&](int i, int j) { return this->spans(look_, i, j); };
    auto lies = [&](int i, int j) { return look_.near(i, j).w > 0 && look_.near(i, j).walk <= 0 && bare(i, j) && !spans(i, j); };  // on a bank, not on a bridge
    const CellRect &all = look_.all;
    std::vector<vec3> deck;  // cells of bridges: i, height, j
    // A bank up or down to the land; below a bridge it stays as it is.
    auto bank = [&](const Near &n, int c) {
      const float road = n.h / n.w, top = road + (n.kerb > 0 ? KERB : 0);
      if (road - m.base[c] <= TALL + n.walk * BANK) m.y[c] = grain(clampf(m.base[c], top - n.walk * BANK, top + n.walk * BANK));
    };
    auto lay = [&](const Near &n, int i, int j) {
      deck.push_back({(float)i, grain(n.h / n.w + (n.kerb > 0 ? KERB : 0)), (float)j});
      deck.back().x += n.kerb > 0 ? .5f : n.track < TRACK ? .25f : 0;  // half: a footway; a quarter: tracks
    };
    r = in;
    for (int j = r.j0; j <= r.j1; j++)
      for (int i = r.i0; i <= r.i1; i++) {
        const int c = j * m.GX + i;
        const Near &n = look_.near(i, j);
        m.y[c] = m.base[c];
        m.flag[c] = m.under[c];
        if (look_.how(i, j) > 1 && bare(i, j)) lay(look_.over(i, j), i, j);
        if (n.w <= 0 || !bare(i, j)) continue;
        const int city = m.under[c] & 15;
        if (n.kerb > 0 && (city == MC_ROAD || city == MC_TRACK) && !spans(i, j)) continue;  // no footway across a street that came with the map
        const bool track = city == MC_TRACK || n.track < TRACK;
        const float road = n.h / n.w, top = road + (n.kerb > 0 ? KERB : 0);
        const bool wet = (m.under[c] & 15) == MC_WET;
        const int keep = wet ? ~(15 | CellMap::CLEAR) : ~15;
        if (n.walk <= 0) {
          if (spans(i, j)) {
            bool end = false;  // of the bridge: the land comes up to it
            for (int b = std::max(all.j0, j - 1); b <= std::min(all.j1, j + 1); b++)
              for (int a = std::max(all.i0, i - 1); a <= std::min(all.i1, i + 1); a++)
                // and not the road that it passes over
                end |= lies(a, b) && (!look_.how(i, j) || fabsf(look_.near(a, b).h / look_.near(a, b).w - road) < 1.5f);
            if (end) m.y[c] = grain(top) - 1 / 32.f, m.flag[c] = (uint8_t)((m.under[c] & keep) | MC_STONE);
            else if (look_.how(i, j) && !wet && look_.beside(i, j).w > 0) bank(look_.beside(i, j), c);  // of a road down there
            lay(n, i, j);
            continue;
          }
          m.y[c] = grain(top);
          m.flag[c] = (uint8_t)((m.under[c] & keep) | (n.kerb > 0 ? MC_WALK : track ? MC_TRACK : MC_ROAD));
        } else if (!wet)
          bank(n, c);
      }
    decks(r, deck);
    for (Trail &t : m.place.trail)
      if (t.made)
        for (size_t k = 1; k < t.p.size(); k++) strip(r, t.p[k - 1], t.p[k]);
    follow(r);
    changed.add(r.wider(1).on(m));
  }
  void strip(const CellRect &r, vec2 a, vec2 b) {  // of paving, for people on foot
    const vec2 e = b - a;
    const float L2 = std::max(1e-6f, e.x * e.x + e.y * e.y), R = 1.6f;
    const CellRect q = CellRect{std::max(r.i0, m.cx(std::min(a.x, b.x) - R)), std::max(r.j0, m.cz(std::min(a.y, b.y) - R)),
                                std::min(r.i1, m.cx(std::max(a.x, b.x) + R)), std::min(r.j1, m.cz(std::max(a.y, b.y) + R))};
    if (q.none()) return;
    for (int j = q.j0; j <= q.j1; j++)
      for (int i = q.i0; i <= q.i1; i++) {
        const vec2 p{mid(i) - a.x, mid(j, true) - a.y};
        const float t = sat((p.x * e.x + p.y * e.y) / L2);
        uint8_t &f = m.flag[j * m.GX + i];
        const int c = f & 15;
        if (len(p - e * t) <= R && c != MC_ROAD && c != MC_WALK && c != MC_WET && c != MC_TRACK) f = (uint8_t)((f & ~15) | MC_PLAZA);
      }
  }
  // All decks lie in one rectangle, which grows when a bridge needs it. Those of the cells in r are made anew.
  void decks(const CellRect &r, const std::vector<vec3> &add) {
    const CellMap::Decks &o = m.deckBase;
    CellRect all;
    if (m.bw) all.add(m.bx, m.bz), all.add(m.bx + m.bw - 1, m.bz + m.bh - 1);
    if (o.bw) all.add(o.bx, o.bz), all.add(o.bx + o.bw - 1, o.bz + o.bh - 1);
    bool touched = !add.empty();
    for (int j = std::max(r.j0, o.bz); j <= std::min(r.j1, o.bz + o.bh - 1) && !touched; j++)
      for (int i = std::max(r.i0, o.bx); i <= std::min(r.i1, o.bx + o.bw - 1) && !touched; i++) touched = o.over[(size_t)(j - o.bz) * o.bw + (i - o.bx)];
    for (int j = std::max(r.j0, all.j0); j <= std::min(r.j1, all.j1) && !touched; j++)
      for (int i = std::max(r.i0, all.i0); i <= std::min(r.i1, all.i1) && !touched; i++) touched = m.deckAt(i, j);
    if (!touched) return;
    for (vec3 c : add) all.add((int)c.x - 3, (int)c.z - 3), all.add((int)c.x + 3, (int)c.z + 3);
    all = all.on(m);
    const int w = all.i1 - all.i0 + 1, h = all.j1 - all.j0 + 1;
    std::vector<float> dy((size_t)w * h, 0.f);
    std::vector<uint8_t> over((size_t)w * h, 0);
    for (int j = 0; j < m.bh; j++)
      for (int i = 0; i < m.bw; i++) {
        const int a = m.bx + i, b = m.bz + j;
        const size_t to = (size_t)(b - all.j0) * w + (a - all.i0);
        if (a >= r.i0 && a <= r.i1 && b >= r.j0 && b <= r.j1) continue;
        dy[to] = m.dy[(size_t)j * m.bw + i], over[to] = m.over[(size_t)j * m.bw + i];
      }
    for (int b = std::max(r.j0, o.bz); b <= std::min(r.j1, o.bz + o.bh - 1); b++)
      for (int a = std::max(r.i0, o.bx); a <= std::min(r.i1, o.bx + o.bw - 1); a++) {
        const size_t from = (size_t)(b - o.bz) * o.bw + (a - o.bx), to = (size_t)(b - all.j0) * w + (a - all.i0);
        dy[to] = o.dy[from], over[to] = o.over[from];
      }
    for (vec3 c : add) {
      const size_t to = (size_t)((int)c.z - all.j0) * w + ((int)c.x - all.i0);
      dy[to] = c.y, over[to] = c.x > floorf(c.x) + .3f ? MC_WALK : c.x > floorf(c.x) ? MC_TRACK : MC_ROAD;
    }
    m.bx = all.i0, m.bz = all.j0, m.bw = w, m.bh = h, m.dy = std::move(dy), m.over = std::move(over);
    m.rimDeck();
  }
  // Houses and places stand on the new ground.
  void follow(const CellRect &r) {
    auto in = [&](float x, float z) { return m.cx(x) >= r.i0 && m.cx(x) <= r.i1 && m.cz(z) >= r.j0 && m.cz(z) <= r.j1; };
    for (MapHouse &h : m.house)
      if (h.made) {
        const vec2 f = front(h);
        if (!in(f.x, f.y) || h.y == m.land(f.x, f.y)) continue;
        h.y = m.land(f.x, f.y);
        for (const MapCorner &c : h.corner) changed.add(m.cx(c.x), m.cz(c.z));
      }
    if (!m.made) return;
    auto put = [&](vec3 &p) {
      if (in(p.x, p.z)) p.y = m.level(p.x, p.z, p.y);
    };
    put(m.place.home);
    for (auto *l : {&m.place.hospital, &m.place.police})
      for (Refuge &q : *l) put(q.p);
    for (auto *l : {&m.place.paint, &m.place.stall, &m.place.flat})
      for (Booth &q : *l) put(q.p);
  }
  static vec2 front(const MapHouse &h) {  // a step outside the middle of its first wall, which is the one with the door
    const vec2 a{h.corner[0].x, h.corner[0].z}, b{h.corner[1].x, h.corner[1].z}, u = norm(b - a);
    return (a + b) * .5f + vec2{-u.y, u.x} * 1.f;
  }

  // ---- roads ----
  struct On {
    int road = -1;
    size_t k = 0;  // between points k - 1 and k
    float s = 0, d = 1e9f;
    vec3 p;
  };
  static float length(const std::vector<vec3> &p) {
    float L = 0;
    for (size_t k = 1; k < p.size(); k++) L += len(flat(p[k] - p[k - 1]));
    return L;
  }
  // y: at that height, if there is a choice because roads pass over each other; strict: or none.
  On nearest(vec2 p, float R, const float *y = nullptr, bool strict = false) const {
    On o;
    o.d = R;
    if (y && !tiered()) y = nullptr;
    for (int i = 0; i < (int)m.road.size(); i++) {
      const auto &q = m.road[(size_t)i].p;
      float s = 0;
      for (size_t k = 1; k < q.size(); k++) {
        const vec3 e = q[k] - q[k - 1];
        const float L2 = e.x * e.x + e.z * e.z, L = sqrtf(L2);
        const float t = L2 > 0 ? sat(((p.x - q[k - 1].x) * e.x + (p.y - q[k - 1].z) * e.z) / L2) : 0;
        const vec3 at = q[k - 1] + e * t;
        const float d = len(vec2{at.x - p.x, at.z - p.y});
        if (d < o.d && !(y && fabsf(at.y - *y) >= TALL)) o = {i, k, s + L * t, d, at};
        s += L;
      }
    }
    return o.road < 0 && y && !strict ? nearest(p, R) : o;
  }
  int nodeAt(vec2 p, float R, const float *y = nullptr, bool strict = false) const {  // its id, or -1
    int o = -1;
    if (y && !tiered()) y = nullptr;
    const float all = R;
    for (const MapNode &n : m.node)
      if (const float d = len(vec2{n.x - p.x, n.z - p.y}); d < R && !(y && fabsf(n.y - *y) >= TALL)) R = d, o = n.id;
    return o < 0 && y && !strict ? nodeAt(p, all) : o;
  }
  int newNode(vec3 p) {
    m.node.push_back({m.next, p.x, p.y, p.z, false});
    return m.next++;
  }
  const MapNode &node(int id) const { return m.node[(size_t)CellMap::find(m.node, id)]; }
  // A junction in the middle of a road. Its first part keeps the number.
  int split(const On &o) {
    const int n = newNode(o.p);
    MapRoad &a = m.road[(size_t)o.road];
    MapRoad b = a;
    b.id = m.next++;
    b.a = a.b = n;
    b.p.assign(a.p.begin() + (long)o.k, a.p.end());
    if (len(flat(b.p[0] - o.p)) > .5f || b.p.size() < 2)
      b.p.insert(b.p.begin(), o.p);
    else
      b.p[0] = o.p;
    a.p.resize(o.k);
    if (len(flat(a.p.back() - o.p)) > .5f || a.p.size() < 2)
      a.p.push_back(o.p);
    else
      a.p.back() = o.p;
    m.road.push_back(b);
    return n;
  }
  static float bend(float hw) { return hw + 7; }  // the tightest one, for the middle of the road
  // The line that a car can follow through the points: every corner becomes part of a circle. Empty when there is no room for it.
  static std::vector<vec2> rounded(const std::vector<vec2> &p, float R) {
    std::vector<vec2> o{p[0]};
    std::vector<float> used(p.size(), 0);
    for (size_t k = 1; k + 1 < p.size(); k++) {
      const vec2 a = p[k - 1] - p[k], b = p[k + 1] - p[k], u = norm(a), v = norm(b);
      const float cs = clampf(u.x * v.x + u.y * v.y, -1, 1), half = sqrtf(std::max(0.f, (1 + cs) / 2)), sn = sqrtf(std::max(0.f, (1 - cs) / 2));
      if (sn > .999f) {
        o.push_back(p[k]);
        continue;
      }
      if (sn < .1f) return {};
      const float cut = R * half / sn;
      used[k] = cut;
      if (cut > len(a) - used[k - 1] - (k == 1 ? 12 : 0) || cut > len(b) - (k + 2 == p.size() ? 12 : 0)) return {};
      const vec2 A = p[k] + u * cut, B = p[k] + v * cut, C = p[k] + norm(u + v) * (R / sn);
      const int n = std::max(2, (int)(cut * 2 / 5));
      for (int i = 0; i <= n; i++) {  // by halves of a chord, without angles: the same on every computer
        const float t = (float)i / n;
        const vec2 q = A + (B - A) * t - C;
        o.push_back(C + norm(q) * R);
      }
    }
    o.push_back(p.back());
    std::vector<vec2> fine;  // a point every few metres, for the height
    for (size_t k = 0; k + 1 < o.size(); k++) {
      const vec2 e = o[k + 1] - o[k];
      const float L = len(e);
      if (L < .5f && k + 2 < o.size()) continue;
      const int n = std::max(1, (int)(L / 6));
      for (int i = 0; i < n; i++) fine.push_back(o[k] + e * ((float)i / n));
    }
    fine.push_back(o.back());
    return fine;
  }
  // How high the road runs: along the ground, but no steeper than SLOPE, level beside both junctions, and straight on over water.
  bool profile(std::vector<vec3> &p, float ya, float yb) {
    const size_t n = p.size();
    std::vector<float> s(n, 0);
    for (size_t k = 1; k < n; k++) s[k] = s[k - 1] + len(flat(p[k] - p[k - 1]));
    const float L = s[n - 1], flat_ = std::min(14.f, L * .25f);
    auto away = [&](size_t k, size_t j) { return fabsf(clampf(s[k], flat_, L - flat_) - clampf(s[j], flat_, L - flat_)); };
    if (fabsf(ya - yb) > SLOPE * (L - 2 * flat_)) return no("it is too steep");
    std::vector<uint8_t> wet(n, 0);
    for (size_t k = 0; k < n; k++)
      p[k].y = ground(p[k].x, p[k].z), wet[k] = m.on(m.cx(p[k].x), m.cz(p[k].z)) && (m.under[m.cz(p[k].z) * m.GX + m.cx(p[k].x)] & 15) == MC_WET;
    // Where there is a tunnel the road goes on at the height that it comes from: through it, or over its roof.
    for (size_t k = 0; k < n; k++)
      if (float up; roofed(m.cx(p[k].x), m.cz(p[k].z), &up) && fabsf(up - (k ? p[k - 1].y : ya)) < fabsf(p[k].y - (k ? p[k - 1].y : ya))) p[k].y = up;
    p[0].y = ya, p[n - 1].y = yb, wet[0] = wet[n - 1] = 0;
    for (size_t k = 0; k < n; k++)
      if (wet[k]) {
        size_t e = k;
        while (wet[e]) e++;
        const float a = p[k - 1].y, b = p[e].y;
        for (size_t i = k; i < e; i++) p[i].y = a + (b - a) * (s[i] - s[k - 1]) / (s[e] - s[k - 1]) + 1.2f * sat(std::min(s[i] - s[k - 1], s[e] - s[i]) / 12);
        for (size_t i = k; i < e; i++)  // also over water that stands higher than its banks
          if (const float up = ownWater(p[i].x, p[i].z); up > -100) p[i].y = std::max(p[i].y, up + 1.2f * sat(std::min(s[i] - s[k - 1], s[e] - s[i]) / 12));
        k = e;
      }
    const std::vector<vec3> was = p;
    for (size_t k = 1; k + 1 < n; k++) {  // small bumps are cut off
      float sum = 0, w = 0;
      for (size_t j = 0; j < n; j++)
        if (const float d = fabsf(s[j] - s[k]); d < 16) sum += was[j].y * (16 - d), w += 16 - d;
      p[k].y = sum / w;
    }
    for (size_t k = 0; k < n; k++) {
      const float up = std::min(ya + SLOPE * away(k, 0), yb + SLOPE * away(k, n - 1)), low = std::max(ya - SLOPE * away(k, 0), yb - SLOPE * away(k, n - 1));
      p[k].y = clampf(p[k].y, low, up);
    }
    const std::vector<vec3> high = p;
    for (size_t k = 0; k < n; k++)
      for (size_t j = 0; j < n; j++) p[k].y = std::min(p[k].y, high[j].y + SLOPE * away(k, j));
    for (vec3 &q : p) q.y = grain(q.y);
    return true;
  }
  // The height of a road where somebody has set a point: that of the land, or his own.
  struct Rise {
    enum { NONE, LAND, SET };
    float y = 0;  // LAND: about where he pointed to, which tells a bridge from the road below it
    int is = NONE, no = 0;  // no: which point, from 1
  };
  float dry(float x, float z) const {  // the land, or a little above the water on it
    const int c = m.cz(z) * m.GX + m.cx(x);
    return m.on(m.cx(x), m.cz(z)) && (m.under[(size_t)c] & 15) == MC_WET ? std::max(ground(x, z), m.surface((size_t)c) / (float)CellMap::WET + 1.2f) : ground(x,
        z);
  }
  // Gives those points a place of their own in the line that came out of rounded().
  static std::vector<Rise> pin(std::vector<vec2> &l, const std::vector<vec2> &p, const std::vector<Rise> &up) {
    std::vector<Rise> o(l.size());
    size_t from = 1;
    for (size_t i = 1; i + 1 < p.size(); i++) {
      size_t k = from;
      vec2 at = l[k];
      float d = 1e9f;
      for (size_t n = from; n < l.size(); n++) {
        const vec2 e = l[n] - l[n - 1], w = p[i] - l[n - 1];
        const float L2 = e.x * e.x + e.y * e.y;
        const vec2 q = l[n - 1] + e * (L2 > 0 ? sat((w.x * e.x + w.y * e.y) / L2) : 0);
        if (len(q - p[i]) < d) d = len(q - p[i]), k = n, at = q;
      }
      if (len(at - l[k]) < .6f && k + 1 < l.size() && !o[k].is) o[k] = up[i], from = k;
      else if (k > 1 && len(at - l[k - 1]) < .6f) {
        if (!o[k - 1].is) o[k - 1] = up[i], from = k - 1;
      } else
        l.insert(l.begin() + (long)k, at), o.insert(o.begin() + (long)k, up[i]), from = k;
      from = std::max<size_t>(from, 1);
    }
    return o;
  }
  // How high a road with heights of its own runs: evenly from one of them to the next, level beside both junctions, and along the ground where none is set.
  // sure: refuse what is too steep. Otherwise it is only asked about how high the road will be.
  bool climb(std::vector<vec3> &p, const std::vector<Rise> &up, float ya, float yb, bool sure) {
    const size_t n = p.size();
    std::vector<float> s(n, 0);
    for (size_t k = 1; k < n; k++) s[k] = s[k - 1] + len(flat(p[k] - p[k - 1]));
    const float flat_ = std::min(14.f, s[n - 1] * .25f);
    std::vector<size_t> at{0};
    for (size_t k = 1; k + 1 < n; k++)
      if (up[k].is) at.push_back(k);
    at.push_back(n - 1);
    auto own = [&](size_t i) { return up[at[i]].is == Rise::SET; };  // also at an end: the junction there has the height then, and the road goes there evenly
    auto high = [&](size_t i) { return !i ? ya : i + 1 == at.size() ? yb : own(i) ? up[at[i]].y : dry(p[at[i]].x, p[at[i]].z); };
    auto name = [&](size_t i) { return !i || i + 1 == at.size() ? std::string("a junction or its end") : "point " + std::to_string(up[at[i]].no); };
    for (size_t i = 0; i + 1 < at.size();) {
      size_t e = i + 1;
      const bool land = !own(i) && !own(e);
      while (land && e + 1 < at.size() && !own(e + 1)) e++;  // as far as nobody has set a height
      const size_t a = at[i], b = at[e];
      const float ha = high(i), hb = high(e);
      bool done = false;
      if (land) {
        std::vector<vec3> q(p.begin() + (long)a, p.begin() + (long)b + 1);
        const std::string was = why;
        done = profile(q, ha, hb);
        if (done) std::copy(q.begin(), q.end(), p.begin() + (long)a);
        else if (!sure) why = was;
      }
      if (!done) {
        const float s0 = s[a] + (a ? 0 : flat_), s1 = s[b] - (b + 1 == n ? flat_ : 0);
        if (sure && (land || fabsf(hb - ha) > SLOPE * (s1 - s0) + .02f)) return why = "it is too steep between " + name(i) + " and " + name(e), false;
        for (size_t k = a; k <= b; k++) p[k].y = grain(ha + (hb - ha) * (s1 > s0 ? sat((s[k] - s0) / (s1 - s0)) : k == b));
      }
      i = e;
    }
    p[0].y = ya, p[n - 1].y = yb;
    return true;
  }
  static vec3 heading(const MapRoad &r, bool end) {  // away from that end, a few metres on
    const auto &p = r.p;
    const vec3 a = end ? p.back() : p[0];
    vec3 q = a;
    for (size_t k = 1; k < p.size() && len(flat(q - a)) < 9; k++) q = end ? p[p.size() - 1 - k] : p[k];
    return norm(flat(q - a));
  }
  static float least(float hw) { return 2 * (hw + 6) + 14; }  // so long a road has to be, or cars find no place between its junctions
  // Everything that a road needs, as the network stands now.
  // A street that came with the map is asked again when a drawn one divides it. Its ground stays as it is, so what has always stood beside it, or gone
  // over and under it, is no reason against that.
  bool allowed(const MapRoad &r) {
    for (int e = 0; e < 2; e++) {
      const int id = e ? r.b : r.a;
      const vec3 d = heading(r, e != 0);
      int n = 0;
      for (const MapRoad &q : m.road)
        for (int f = 0; f < 2; f++)
          if ((f ? q.b : q.a) == id && !(q.id == r.id && f == e)) {
            n++;
            if (dot(heading(q, f != 0), d) > .64f) return no("two roads meet at too sharp an angle");
          }
      if (n + 1 > NODE_MOST) return no("too many roads meet there");
    }
    if (r.a == r.b) return no("it ends where it begins");
    float wide = r.hw;
    for (const MapRoad &q : m.road)
      if (q.a == r.a || q.a == r.b || q.b == r.a || q.b == r.b) wide = std::max(wide, q.hw);
    if (length(r.p) < least(wide)) return no("two junctions are too close together");
    const float edge = r.hw + walkOf(r);
    float s = 0;
    const float L = length(r.p);
    for (size_t k = 0; k < r.p.size(); k++) {
      const vec3 p = r.p[k];
      if (k) s += len(flat(p - r.p[k - 1]));
      if (p.x < m.X0 + EDGE || p.z < m.Z0 + EDGE || p.x > m.X0 + m.GX - EDGE || p.z > m.Z0 + m.GZ - EDGE) return no("that is too close to the edge of the map");
      const vec3 f = norm(flat(r.p[std::min(k + 1, r.p.size() - 1)] - r.p[k ? k - 1 : 0])), side_{-f.z, 0, f.x};
      for (float o = -edge; r.made && o <= edge; o += 1)
        if (!bare(m.cx(p.x + side_.x * o), m.cz(p.z + side_.z * o))) return no("something is in the way");
      if (float up; r.made && roofed(m.cx(p.x), m.cz(p.z), &up) && up - p.y > TALL)
        for (float o = -r.hw; o <= r.hw; o += .5f) {
          const int i = m.cx(p.x + side_.x * o), j = m.cz(p.z + side_.z * o);
          if (m.on(i, j) && m.base[(size_t)j * m.GX + i] - p.y > TALL) return no("a tunnel is in the way, or too narrow for that street");
        }
      for (const MapRoad &q : m.road) {
        if (q.id == r.id || q.high || r.high || (!q.made && !r.made)) continue;
        const bool a = q.a == r.a || q.b == r.a, b = q.a == r.b || q.b == r.b;
        const float apart = edge + q.hw + walkOf(q) + 2;
        if ((a && s < apart * 1.6f) || (b && L - s < apart * 1.6f)) continue;
        for (size_t j = 1; j < q.p.size(); j++) {
          const vec3 e = q.p[j] - q.p[j - 1], w = p - q.p[j - 1];
          const float L2 = e.x * e.x + e.z * e.z, t = L2 > 0 ? sat((w.x * e.x + w.z * e.z) / L2) : 0;
          if (len(flat(w - e * t)) < apart) return no("it comes too close to another road");
        }
      }
    }
    for (const MapHouse &h : m.house)
      if (touches(h, r, edge + .3f)) return no("a house is in the way");
    return passes(r);
  }
  // Beside, above or below every other road there is room enough, if one of the two has heights of its own.
  bool passes(const MapRoad &r) {
    if (!tiered()) return true;
    struct Step {
      vec3 p;
      float s;
    };
    const float L = length(r.p), edge = r.hw + walkOf(r);
    const bool ends[2] = {ways(r.a) == 1, ways(r.b) == 1};
    std::vector<Step> way;
    float s = 0;
    for (size_t k = 1; k < r.p.size(); k++) {
      const vec3 e = r.p[k] - r.p[k - 1];
      const float l = len(flat(e));
      for (int n = std::max(1, (int)(l / 2)), i = k > 1; i <= n; i++) way.push_back({r.p[k - 1] + e * ((float)i / n), s + l * ((float)i / n)});
      s += l;
    }
    auto wide = [&](float at) { return (ends[0] && at < ROUND) || (ends[1] && L - at < ROUND) ? std::max(edge, ROUND + walkOf(r)) : edge; };  // cars turn there
    if (r.high)
      for (size_t i = 0; i < way.size(); i++)
        for (size_t j = 0; j < i; j++)
          if (way[i].s - way[j].s > edge * 3.5f && len(flat(way[i].p - way[j].p)) < edge * 2 + 2)
              return no("it comes too close to itself: build it in two pieces");
    for (const MapRoad &q : m.road) {
      if (q.id == r.id || !(q.high || r.high)) continue;
      const bool a = q.a == r.a || q.b == r.a, b = q.a == r.b || q.b == r.b;
      const float room = q.hw + walkOf(q) + 2;
      const CellRect u = box(q, room + 14 + edge), v = box(r, 0);
      if (u.i0 > v.i1 || u.i1 < v.i0 || u.j0 > v.j1 || u.j1 < v.j0) continue;
      for (const Step &w : way) {
        const float apart_ = wide(w.s) + room;
        if ((a && w.s < apart_ * 1.6f) || (b && L - w.s < apart_ * 1.6f)) continue;
        for (size_t j = 1; j < q.p.size(); j++) {
          const vec3 e = q.p[j] - q.p[j - 1], f = w.p - q.p[j - 1];
          const float L2 = e.x * e.x + e.z * e.z, t = L2 > 0 ? sat((f.x * e.x + f.z * e.z) / L2) : 0;
          const float d = len(flat(f - e * t)), up = f.y - e.y * t;
          if (d >= apart_) continue;
          if (fabsf(up) < TALL) return no("it comes too close to another road");
          if (d >= apart_ - 2) continue;  // beside each other, and none above the other
          if (fabsf(up) < ((up > 0 ? q.tram : r.tram) ? TRAMS : CLEAR))
              return no((up > 0 ? q.tram : r.tram) ? "it passes too low over tracks: 8.5 m are needed" : "two roads pass too close above each other: 5 m are needed");
          if (up < 0 && !q.made && !bridge(w.p + vec3{0, -up, 0})) return no("a street that came with the map would lose its ground: take that one over first");
        }
      }
    }
    return true;
  }
  bool bridge(vec3 p) const {  // of the map, at about that height
    const CellMap::Decks &o = m.deckBase;
    const int i = m.cx(p.x) - o.bx, j = m.cz(p.z) - o.bz;
    return i >= 0 && j >= 0 && i < o.bw && j < o.bh && o.over[(size_t)j * o.bw + i] && fabsf(o.dy[(size_t)j * o.bw + i] - p.y) < 1.5f;
  }
  // The land has one ground and one deck above it. Would that road need more?
  bool stacks(const MapRoad &r) {
    const CellRect b = box(r, std::max(r.hw, ROUND) + walkOf(r));
    if (b.none()) return true;
    const Look k = look(b.wider(1).on(m));
    if (k.how_.empty()) return true;
    const CellMap::Decks &o = m.deckBase;
    for (int j = b.j0; j <= b.j1; j++)
      for (int i = b.i0; i <= b.i1; i++) {
        const int how = k.how(i, j);
        const Near &n = k.near(i, j);
        if (!how || n.w <= 0 || n.walk > 0) continue;
        const float h = n.h / n.w, up = how > 1 ? k.over(i, j).h / k.over(i, j).w : h;
        if (how > 2 || (how > 1 && airy(n, i, j))) return no("two bridges would lie over each other");
        const int a = i - o.bx, c = j - o.bz;
        if (a < 0 || c < 0 || a >= o.bw || c >= o.bh || !o.over[(size_t)c * o.bw + a]) continue;
        const float d = o.dy[(size_t)c * o.bw + a];
        if (fabsf(d - up) < 1.5f) continue;  // it runs over the one that is there
        if (how > 1 || h > d || airy(n, i, j)) return no("two bridges would lie over each other");
        if (d - h < CLEAR) return no("it passes too low under a bridge: 5 m are needed");
      }
    return true;
  }
  static bool inside(const MapHouse &h, vec2 p) {
    bool in = false;
    for (size_t i = 0, j = h.corner.size() - 1; i < h.corner.size(); j = i++) {
      const MapCorner &a = h.corner[i], &b = h.corner[j];
      if ((a.z > p.y) != (b.z > p.y) && p.x < (b.x - a.x) * (p.y - a.z) / (b.z - a.z) + a.x) in = !in;
    }
    return in;
  }
  static float apart(vec2 p, vec2 a, vec2 b) {
    const vec2 e = b - a, w = p - a;
    const float L2 = e.x * e.x + e.y * e.y;
    return len(w - e * (L2 > 0 ? sat((w.x * e.x + w.y * e.y) / L2) : 0));
  }
  static bool touches(const MapHouse &h, const MapRoad &r, float edge) {
    for (size_t k = 0; k < r.p.size(); k++) {
      const vec2 a{r.p[k].x, r.p[k].z}, b = k ? vec2{r.p[k - 1].x, r.p[k - 1].z} : a;
      if (inside(h, a)) return true;
      for (size_t i = 0; i < h.corner.size(); i++) {
        const MapCorner &c = h.corner[i], &e = h.corner[(i + 1) % h.corner.size()];
        if (apart({c.x, c.z}, a, b) < edge || apart(a, {c.x, c.z}, {e.x, e.z}) < edge) return true;
      }
    }
    return false;
  }
  static std::string street(int id, int type) {
    static const char *const N[] = {"MILL", "HIGH", "CHURCH", "STATION", "BRIDGE", "GARDEN", "MARKET", "COOPER", "HARBOUR", "ORCHARD", "FOUNDRY", "CHAPEL",
                                    "WATER", "PRINCE", "VICTOR", "ALMA", "ROSE", "ARGYLE", "BARKLY", "DOVER", "ELGIN", "FERRY", "GLASS", "HOPE",
                                    "IRON", "JUNCTION", "KENT", "LAUREL", "MASON", "NELSON", "OAK", "PARK", "QUARRY", "RIDGE", "SMITH", "TOWER"};
    const int n = sizeof N / sizeof *N;
    return std::string(N[id % n]) + (type == 0 ? " LANE" : type == 3 ? " AV" : id / n % 2 ? " RD" : " ST");
  }
  static bool sane(const std::vector<vec2> &p, const std::vector<Rise> &up) {
    return up.size() == p.size() && std::all_of(up.begin(), up.end(), [](const Rise &q) { return q.y >= -20 && q.y <= 200 &&
        (q.is == Rise::LAND || q.is == Rise::SET); });
  }
  // Draws a road through the points. Ends snap to junctions and to other roads, and where it crosses one there is a new junction. All of it or nothing.
  // rise: how high each of them is. Then it passes over and under other roads where the heights leave room for that.
  bool draw(const std::vector<vec2> &points, int type, const std::vector<Rise> &rise = {}) {
    if (type < 0 || type >= ROAD_TYPE_N || points.size() < 2 || points.size() > 60) return no("that is no road");
    if (!rise.empty() && !sane(points, rise)) return no("that is no road");
    own();
    std::vector<vec2> p;
    std::vector<Rise> up;
    for (size_t i = 0; i < points.size(); i++)
      if (const vec2 q = points[i]; p.empty() || len(q - p.back()) > 3) {
        p.push_back(q);
        if (!rise.empty()) up.push_back(rise[i]), up.back().y = grain(rise[i].y), up.back().no = (int)i + 1;
      }
    if (p.size() < 2) return no("it is too short");
    const RoadType &t = ROAD_TYPES[type];
    const Net was = net();
    if (put(p, t, type, up)) return true;
    restore(was, net());
    return false;
  }
  bool put(std::vector<vec2> p, const RoadType &t, int type, const std::vector<Rise> &up) {
    const std::string name = street(m.next, type);
    int end[2];
    for (int e = 0; e < 2; e++) {
      vec2 &q = e ? p.back() : p[0];
      const Rise *own_ = up.empty() ? nullptr : e ? &up.back() : &up[0];
      const float about = own_ ? own_->y : ground(q.x, q.y);
      int n = nodeAt(q, 14, &about);
      if (n < 0)
        if (const On o = nearest(q, 13, &about); o.road >= 0) n = split(o);
      if (n < 0) n = newNode({q.x, own_ && own_->is == Rise::SET ? own_->y : grain(own_ ? dry(q.x, q.y) : std::max(ground(q.x, q.y), ownWater(q.x, q.y))),
          q.y});
      q = {node(n).x, node(n).z};
      end[e] = n;
    }
    std::vector<vec2> l = rounded(p, bend(t.hw));
    if (l.empty()) return no("a bend is too tight");
    std::vector<Rise> tag;
    std::vector<float> about;  // how high it will be there, before the junctions on its way are known
    if (!up.empty()) {
      tag = pin(l, p, up);
      tag[0] = up[0], tag.back() = up.back();
      std::vector<vec3> q;
      for (vec2 v : l) q.push_back({v.x, 0, v.y});
      climb(q, tag, node(end[0]).y, node(end[1]).y, false);
      for (vec3 v : q) about.push_back(v.y);
    }
    // Whether it passes the other road there, instead of meeting it.
    auto pass = [&](const MapRoad &r, vec3 q, size_t k, float u) {
      if (up.empty() && !r.high) return false;
      const float y = up.empty() ? ground(q.x, q.z) : about[k - 1] + (about[k] - about[k - 1]) * u;
      return fabsf(y - q.y) >= TALL;
    };
    // A junction on the way: between two points of which one was set the road goes on evenly, so it counts as set, too.
    auto on_ = [&](size_t k) {
      Rise o;
      if (tag.empty()) return o;
      size_t a = k - 1, b = k;
      while (a > 0 && !tag[a].is) a--;
      while (b + 1 < tag.size() && !tag[b].is) b++;
      o.is = tag[a].is == Rise::SET || tag[b].is == Rise::SET ? Rise::SET : Rise::LAND;
      return o;
    };
    // where it crosses others, in order
    struct Cut {
      size_t k;
      float t;
      int node;
    };
    std::vector<Cut> cut;
    for (size_t k = 1; k < l.size(); k++) {
      std::vector<Cut> here;
      for (int guard = 0; guard < 8; guard++) {
        On o;
        float at = 0;
        for (int i = 0; i < (int)m.road.size() && o.road < 0; i++) {
          const MapRoad &r = m.road[(size_t)i];
          float s = 0;
          for (size_t j = 1; j < r.p.size() && o.road < 0; j++) {
            const vec2 a{r.p[j - 1].x, r.p[j - 1].z}, e = vec2{r.p[j].x, r.p[j].z} - a, d = l[k] - l[k - 1], w = a - l[k - 1];
            const float x = d.x * e.y - d.y * e.x, u = fabsf(x) > 1e-6f ? (w.x * e.y - w.y * e.x) / x : -1,
                        v = fabsf(x) > 1e-6f ? (w.x * d.y - w.y * d.x) / x : -1;
            const vec3 q = r.p[j - 1] + (r.p[j] - r.p[j - 1]) * v;
            bool known = u < 0 || u > 1 || v < 0 || v > 1;
            for (int n : {r.a, r.b})
              known |= !known && len(vec2{node(n).x - q.x, node(n).z - q.z}) < .6f &&
                       (n == end[0] || n == end[1] || (!cut.empty() && cut.back().node == n) || (!here.empty() && here.back().node == n));
            if (!known && !pass(r, q, k, u)) o = {i, j, s + len(e) * v, 0, q}, at = u;
            s += len(e);
          }
        }
        if (o.road < 0) break;
        const int old = nodeAt({o.p.x, o.p.z}, 1, &o.p.y, true);
        here.push_back({k, at, old >= 0 ? old : split(o)});
      }
      std::sort(here.begin(), here.end(), [](const Cut &a, const Cut &b) { return a.t < b.t; });
      cut.insert(cut.end(), here.begin(), here.end());
    }
    cut.push_back({l.size(), 0, end[1]});
    std::vector<vec3> now{{l[0].x, 0, l[0].y}};
    std::vector<Rise> what{tag.empty() ? Rise() : tag[0]};  // the points of now, if they have heights
    int from = end[0];
    std::vector<int> mine;
    size_t k = 1;
    for (const Cut &c : cut) {
      for (; k < c.k; k++)
        if (const vec3 q{l[k].x, 0, l[k].y}; len(q - now.back()) > .5f) now.push_back(q), what.push_back(tag.empty() ? Rise() : tag[k]);
      const MapNode &n = node(c.node);
      const vec3 last{n.x, 0, n.z};
      if (now.size() > 1 && len(last - now.back()) < 1.f) now.pop_back(), what.pop_back();
      const Rise there = c.k < l.size() ? on_(c.k) : tag.empty() ? Rise() : tag.back();
      now.push_back(last), what.push_back(there);
      MapRoad r{};
      r.name = kept(name);
      r.a = from, r.b = c.node, r.kind = t.kind, r.tram = t.tram, r.hw = t.hw, r.made = true;
      r.p = now;
      r.high = !up.empty() || std::any_of(m.road.begin(), m.road.end(), [&](const MapRoad &q) { return q.high &&
          (q.a == r.a || q.b == r.a || q.a == r.b || q.b == r.b); });
      if (length(r.p) < 8 || !(up.empty() ? profile(r.p, node(from).y, n.y) : climb(r.p, what, node(from).y, n.y, true))) return why.empty() ||
          length(r.p) < 8 ? no("two junctions are too close together") : false;
      r.id = m.next++;
      mine.push_back(r.id);
      m.road.push_back(r);
      from = c.node;
      now = {last}, what.assign(1, there);
    }
    CellRect all;
    for (const MapRoad &r : m.road) {
      const bool new_ = std::find(mine.begin(), mine.end(), r.id) != mine.end(), beside = std::any_of(mine.begin(), mine.end(), [&](int id) {
        const MapRoad &q = m.road[(size_t)CellMap::find(m.road, id)];
        return r.a == q.a || r.b == q.a || r.a == q.b || r.b == q.b;
      });
      if (!new_ && !beside) continue;
      if (!allowed(r)) return false;
      if (tiered() && !stacks(r)) return false;
      all.add(box(r, REACH + r.hw));  // also of a road that has been split: two parts weigh more than one
    }
    {
      const auto net = std::make_unique<RoadMap>();
      net->lay(m);
      if (!net->sound()) return no("cars would find no way through it");
    }
    lights(mine);
    fell(mine);
    derive(all);
    return true;
  }
  void fell(const std::vector<int> &roads) {  // trees that stand where the roads are
    for (int id : roads) {
      const MapRoad &r = m.road[(size_t)CellMap::find(m.road, id)];
      const float edge = r.hw + walkOf(r) - 1;
      for (CellMap::Tree &t : m.tree)
        for (size_t k = 1; k < r.p.size() && !t.gone(); k++)
          if (apart({t.x, t.z}, {r.p[k - 1].x, r.p[k - 1].z}, {r.p[k].x, r.p[k].z}) < edge) t = m.felled();
    }
    trim();
  }
  void trim() {  // holes at the end of the list of trees say nothing
    while (!m.tree.empty() && m.tree.back().gone()) m.tree.pop_back();
  }
  void lights(const std::vector<int> &roads) {  // signals at the ends of those roads, where three streets meet and one of them is wide, or four of any kind but lanes
    std::vector<int> ends;  // the others keep theirs: a street that was taken over has the signals that its city gave it
    for (int id : roads)
      if (const int i = CellMap::find(m.road, id); i >= 0) ends.push_back(m.road[(size_t)i].a), ends.push_back(m.road[(size_t)i].b);
    signals(ends);
  }
  void signals(const std::vector<int> &nodes) {
    for (MapNode &n : m.node) {
      if (std::find(nodes.begin(), nodes.end(), n.id) == nodes.end()) continue;
      int all = 0, wide = 0;
      bool made = false;
      for (const MapRoad &r : m.road)
        if (r.a == n.id || r.b == n.id) all += r.kind != 2, wide += r.hw > 7, made |= r.made;
      if (made) n.lights = all > 3 || (all > 2 && wide > 0);
    }
  }
  bool erase(int id) {
    const int i = CellMap::find(m.road, id);
    if (i < 0) return no("it is gone");
    if (m.made && loops(id) < 1) return no("a map needs a road that goes round and never ends");
    own();
    if (!m.road[(size_t)i].made) dig(m.road[(size_t)i]);
    const CellRect r = box(m.road[(size_t)i], REACH + m.road[(size_t)i].hw);
    const std::vector<int> ends{m.road[(size_t)i].a, m.road[(size_t)i].b};
    m.road.erase(m.road.begin() + i);
    m.node.erase(std::remove_if(m.node.begin(), m.node.end(), [&](const MapNode &n) { return !ways(n.id); }), m.node.end());
    signals(ends);
    derive(r);
    return true;
  }
  // A street of the city leaves a bare strip of ground behind. open: only what the same street covers when it is
  // laid here, and nothing under poles and stops: the rest of its footway stays as it was.
  void dig(const MapRoad &r, bool open = false) {
    const float edge = r.hw + (open ? walkOf(r) : 5);
    const CellRect b = box(r, edge);
    auto far = [&](const MapRoad &q, vec2 p) {
      float d = 1e9f;
      for (size_t k = 1; k < q.p.size(); k++) d = std::min(d, apart(p, {q.p[k - 1].x, q.p[k - 1].z}, {q.p[k].x, q.p[k].z}));
      return d;
    };
    std::vector<const MapRoad *> near;
    for (const MapRoad &q : m.road)
      if (const CellRect o = box(q, edge); !q.made && q.id != r.id && o.i0 <= b.i1 && o.i1 >= b.i0 && o.j0 <= b.j1 && o.j1 >= b.j0) near.push_back(&q);
    for (int j = b.j0; j <= b.j1; j++)
      for (int i = b.i0; i <= b.i1; i++) {
        uint8_t &u = m.under[(size_t)j * m.GX + i];
        const vec2 p{mid(i), mid(j, true)};
        if (((u & 15) != MC_ROAD && (u & 15) != MC_WALK && (u & 15) != MC_TRACK) || far(r, p) > edge || (open && !bare(i, j))) continue;
        if (std::none_of(near.begin(), near.end(), [&](const MapRoad *q) { return far(*q, p) < q->hw + 5; })) u = (uint8_t)((u & ~15) | MC_PLAZA);
      }
  }
  int loops(int without = -1) const {  // roads that could go before the network falls apart
    std::unordered_map<int, int> up;
    std::function<int(int)> top = [&](int n) { return !up.count(n) || up[n] == n ? n : up[n] = top(up[n]); };
    int n = 0;
    for (const MapRoad &r : m.road) {
      if (r.id == without || r.kind == 2) continue;
      const int a = top(r.a), b = top(r.b);
      a == b ? (void)n++ : (void)(up[a] = b);
    }
    return n;
  }
  bool path(const std::vector<vec2> &p) {  // for people on foot
    if (p.size() < 2 || p.size() > 60 || m.place.trail.size() >= 200) return no("that is no path");
    for (size_t i = 0; i < p.size(); i++) {
      if (i && len(p[i] - p[i - 1]) < 2) return no("two of its points are too close together");
      if (!bare(m.cx(p[i].x), m.cz(p[i].y))) return no("something is in the way");
      if (m.cover(p[i].x, p[i].y) == MC_WET) return no("it leads into the water");
    }
    own();
    Trail t{};
    t.square = false, t.p = p, t.h = m.land(p[0].x, p[0].y), t.made = true;
    m.place.trail.push_back(t);
    derive(along(t));
    return true;
  }
  CellRect along(const Trail &t) const {
    CellRect r;
    for (vec2 q : t.p) r.add(m.cx(q.x), m.cz(q.y));
    return r.wider(3).on(m);
  }
  size_t pathAt(vec2 p, float R) const {  // which of those that somebody has made is within R, or one too many
    size_t o = m.place.trail.size();
    for (size_t i = 0; i < m.place.trail.size(); i++)
      if (const Trail &t = m.place.trail[i]; t.made)
        for (size_t k = 1; k < t.p.size(); k++)
          if (const float d = apart(p, t.p[k - 1], t.p[k]); d < R) R = d, o = i;
    return o;
  }
  bool erasePath(size_t i) {
    if (i >= m.place.trail.size() || !m.place.trail[i].made) return no("it is gone");
    const CellRect r = along(m.place.trail[i]);
    m.place.trail.erase(m.place.trail.begin() + (long)i);
    derive(r);
    return true;
  }

  // ---- houses along the streets ----
  // The part of the block around p that the roads leave free: 1 for every cell of it, in the rectangle o.
  std::vector<uint8_t> block(vec2 p, CellRect &o, bool &open) const {
    const int R = 130, ci = m.cx(p.x), cj = m.cz(p.y);
    o = CellRect{ci - R, cj - R, ci + R, cj + R}.on(m);
    open = false;
    if (o.none()) return {};
    const int W = o.i1 - o.i0 + 1;
    std::vector<uint8_t> in(o.cells(), 0);
    auto free_ = [&](int i, int j) {
      const int c = m.coverAt(i, j);
      return bare(i, j) && c != MC_ROAD && c != MC_WALK && c != MC_TRACK && c != MC_WET && !m.deckAt(i, j);
    };
    std::vector<std::pair<int, int>> todo;
    auto go = [&](int i, int j) {
      if (i < o.i0 || j < o.j0 || i > o.i1 || j > o.j1) return void(open = true);
      uint8_t &q = in[(size_t)(j - o.j0) * W + (i - o.i0)];
      if (!q && free_(i, j)) q = 1, todo.push_back({i, j});
    };
    go(ci, cj);
    while (!todo.empty()) {
      const auto [i, j] = todo.back();
      todo.pop_back();
      go(i + 1, j), go(i - 1, j), go(i, j + 1), go(i, j - 1);
    }
    return in;
  }
  struct Style {
    float w0, w1, deep, setback, gap, h0, h1;
  };
  static const Style &style(int c) {
    static const Style S[CH_N] = {{6.5f, 11, 15, 0, 0, 7.5f, 15}, {18, 32, 26, 0, 0, 18, 62}, {9, 13, 10, 5, 4.5f, 5.5f, 8}, {24, 40, 26, 1, 3, 7, 11}};
    return S[c];
  }
  // Fills the block around p. The same character and seed always give the same houses.
  int fill(vec2 p, int character, int seed) {
    if (character < 0 || character >= CH_N) return no("there is no such character"), 0;
    CellRect o;
    bool open;
    std::vector<uint8_t> in = block(p, o, open);
    if (std::count(in.begin(), in.end(), 1) < 80) return no("there is no room here"), 0;
    const int W = o.i1 - o.i0 + 1;
    auto at = [&](float x, float z) -> uint8_t * {
      const int i = m.cx(x), j = m.cz(z);
      return i < o.i0 || j < o.j0 || i > o.i1 || j > o.j1 ? nullptr : &in[(size_t)(j - o.j0) * W + (i - o.i0)];
    };
    for (const MapHouse &h : m.house) {  // those that are there stay
      CellRect b;
      for (const MapCorner &c : h.corner) b.add(m.cx(c.x), m.cz(c.z));
      b.i0 = std::max(b.i0 - 1, o.i0), b.j0 = std::max(b.j0 - 1, o.j0), b.i1 = std::min(b.i1 + 1, o.i1), b.j1 = std::min(b.j1 + 1, o.j1);
      for (int j = b.j0; j <= b.j1; j++)
        for (int i = b.i0; i <= b.i1; i++)
          if (inside(h, {mid(i), mid(j, true)})) in[(size_t)(j - o.j0) * W + (i - o.i0)] = 2;
    }
    if (m.made) {  // and what a map needs keeps its room
      auto keep = [&](vec3 q) {
        for (float x = -9; x <= 9; x++)
          for (float z = -9; z <= 9; z++)
            if (uint8_t *c = at(q.x + x, q.z + z)) *c = 0;
      };
      keep(m.place.home);
      for (const auto *l : {&m.place.hospital, &m.place.police})
        for (const Refuge &q : *l) keep(q.p);
      for (const auto *l : {&m.place.paint, &m.place.stall, &m.place.flat})
        for (const Booth &q : *l) keep(q.p);
    }
    const Style &t = style(character);
    Rng r((uint32_t)seed * 977u + (uint32_t)character + 1);
    const size_t first = m.house.size();
    for (const MapRoad &q : m.road) {
      const CellRect b = box(q, q.hw + 12);
      if (b.i0 > o.i1 || b.i1 < o.i0 || b.j0 > o.j1 || b.j1 < o.j0) continue;
      const float L = length(q.p);
      for (int side = 0; side < 2; side++) {
        const float sg = side ? -1.f : 1.f;
        auto line = [&](float s) {  // along the edge of the footway
          size_t k = 1;
          while (k + 1 < q.p.size() && s > len(flat(q.p[k] - q.p[k - 1]))) s -= len(flat(q.p[k] - q.p[k - 1])), k++;
          const vec3 e = flat(q.p[k] - q.p[k - 1]), d = norm(e);
          return vec2{q.p[k - 1].x + d.x * s, q.p[k - 1].z + d.z * s} + vec2{-d.z, d.x} * (sg * (q.hw + walkOf(q)));
        };
        float w = r.r(t.w0, t.w1);
        for (float s = 0; s + w < L && m.house.size() < 19000;) {
          bool done = false;
          const vec2 a0 = line(s), b0 = line(s + w);
          if (len(b0 - a0) > w * .6f) {
            const vec2 u = norm(b0 - a0), back = vec2{-u.y, u.x} * sg;
            for (float set = .7f; set < 3 && !done; set += .7f)
              for (float k : {1.f, .8f, .6f}) {
                const vec2 a = a0 + back * (set + t.setback), c = a + u * len(b0 - a0);
                const float deep = t.deep * k;
                if (!fits(a, u, len(b0 - a0), back, deep, at)) continue;
                house(a, c, back, deep, sg, character, q.hw, r);
                for (float x = .2f; x < len(b0 - a0); x += .5f)
                  for (float z = .2f; z < deep; z += .5f)
                    if (uint8_t *cell = at(a.x + u.x * x + back.x * z, a.y + u.y * x + back.y * z)) *cell = 2;
                done = true;
                break;
              }
          }
          s += done ? w + .05f + t.gap : 1.5f;
          if (done) w = r.r(t.w0, t.w1);
        }
      }
    }
    faces(first);
    changed.add(o);
    const int n = (int)(m.house.size() - first);
    if (!n) no("no house fits there");
    return n;
  }
  template <class At>
  bool fits(vec2 a, vec2 u, float w, vec2 back, float deep, At &&at) const {
    const vec2 f = a + u * (w * .5f) - back * 1.f;
    const float y = m.land(f.x, f.y);
    bool door = false;  // onto a footway, and none that goes over a bridge here
    for (float d = 0; d < 9 && !door; d += .5f) door = m.cover(f.x - back.x * d, f.y - back.y * d) == MC_WALK;
    if (!door) return false;
    for (int k = 0; k <= (int)(w / .8f) + 1; k++)
      for (int l = 0; l <= (int)(deep / .8f) + 1; l++) {
        const float x = std::min(w - .06f, k * .8f + .06f), z = std::min(deep, l * .8f);
        const vec2 q = a + u * x + back * z;
        const uint8_t *c = at(q.x, q.y);
        const float g = m.land(q.x, q.y);
        if (!c || g > y + 1.8f || g < y - 3.4f) return false;
        if (*c == 0) return false;  // 2: a neighbour has part of that cell
      }
    const vec2 mine[4] = {a, a + u * w, a + u * w + back * deep, a + back * deep}, axis[2] = {u, back};
    for (size_t i = m.house.size(); i-- > 0;) {
      const auto &o = m.house[i].corner;
      if (fabsf(o[0].x - a.x) > 130 || fabsf(o[0].z - a.y) > 130) continue;
      bool clear = false;  // is there a line between the two, along a wall of either?
      for (size_t k = 0; k < o.size() + 2 && !clear; k++) {
        const MapCorner &p = o[k % o.size()], &q = o[(k + 1) % o.size()];
        const vec2 n = k < o.size() ? norm(vec2{p.z - q.z, q.x - p.x}) : axis[k - o.size()];
        float a0 = 1e9f, a1 = -1e9f, b0 = 1e9f, b1 = -1e9f;
        for (vec2 c : mine) a0 = std::min(a0, n.x * c.x + n.y * c.y), a1 = std::max(a1, n.x * c.x + n.y * c.y);
        for (const MapCorner &c : o) b0 = std::min(b0, n.x * c.x + n.y * c.z), b1 = std::max(b1, n.x * c.x + n.y * c.z);
        clear = a0 > b1 - .02f || b0 > a1 - .02f;
      }
      if (!clear) return false;
    }
    return true;
  }
  // a, b: its front, along the street; sg: on which side of that it is, and hw how wide the street
  static std::vector<MapCorner> outline(vec2 a, vec2 b, vec2 back, float deep, float sg, float hw) {
    const uint8_t f = hw > 7 ? CityPlan::FC_AVENUE : CityPlan::FC_STREET;
    const vec2 d = b + back * deep, e = a + back * deep;
    // walls run so that the street is on the right of the first one, seen from above with x to the right and z down
    if (sg > 0) return {{b.x, b.y, f}, {a.x, a.y, CityPlan::FC_REAR}, {e.x, e.y, CityPlan::FC_REAR}, {d.x, d.y, CityPlan::FC_REAR}};
    return {{a.x, a.y, f}, {b.x, b.y, CityPlan::FC_REAR}, {d.x, d.y, CityPlan::FC_REAR}, {e.x, e.y, CityPlan::FC_REAR}};
  }
  void house(vec2 a, vec2 b, vec2 back, float deep, float sg, int character, float hw, Rng &r) {
    static const unsigned OLD[] = {0xb87a5c, 0x9c5a44, 0xc4a888, 0xd2c49e, 0xa8694a, 0xd6d2c6}, OFF[] = {0xb4b6b6, 0x94928c, 0xd6d2c6, 0x5c6064},
                          SUB[] = {0xd8cba8, 0xe6e4de, 0xa8694a, 0xb8c0b4}, DOCK[] = {0x8a4632, 0x94928c, 0x5e4638, 0x6f8f78};
    const Style &t = style(character);
    const float tall = r.f(), h = lerp(t.h0, t.h1, character == CH_OFFICES ? tall * tall : tall);
    MapHouse q{};
    q.id = m.next++;
    q.h = floorf(h * 2) / 2;
    q.glass = (uint8_t)(character == CH_OFFICES ? 8 + r.i(34) : character == CH_DOCKS ? 2 : 9);
    q.tint = (uint8_t)r.i(6);
    q.wall = character == CH_OLD ? OLD[r.i(6)] : character == CH_OFFICES ? OFF[r.i(4)] : character == CH_SUBURB ? SUB[r.i(4)] : DOCK[r.i(4)];
    q.b = q.id;
    q.made = true;
    q.corner = outline(a, b, back, deep, sg, hw);
    const vec2 p = front(q);
    q.y = m.land(p.x, p.y);
    m.house.push_back(q);
  }
  // What the other walls look at: a neighbour, another street, or a yard.
  void faces(size_t first) { faces(first, first); }
  void faces(size_t first, size_t near) {  // of the houses from first on; the neighbours that count are those from near on
    for (size_t n = first; n < m.house.size(); n++) {
      MapHouse &h = m.house[n];
      for (size_t i = 1; i < h.corner.size(); i++) {
        const vec2 a{h.corner[i].x, h.corner[i].z}, b{h.corner[(i + 1) % h.corner.size()].x, h.corner[(i + 1) % h.corner.size()].z}, u = norm(b - a),
                                                                                                                                     out{-u.y, u.x};
        int wall = 0, road = 0;
        for (float t : {.2f, .5f, .8f}) {
          const vec2 p = a + (b - a) * t;
          for (size_t k = near; k < m.house.size(); k++)
            if (k != n && inside(m.house[k], p + out * .5f)) {
              wall++;
              break;
            }
          const int c = m.cover(p.x + out.x * 2.5f, p.y + out.y * 2.5f);
          road += c == MC_WALK || c == MC_ROAD;
        }
        h.corner[i].face = (uint8_t)(wall > 1 ? CityPlan::FC_PARTY : road == 3 ? CityPlan::FC_STREET : CityPlan::FC_REAR);
      }
    }
  }
  int clear(vec2 p) {  // the houses of the block around p that somebody has made
    CellRect o;
    bool open;
    const std::vector<uint8_t> in = block(p, o, open);
    if (in.empty()) return no("there is no block here"), 0;
    const size_t was = m.house.size();
    m.house.erase(std::remove_if(m.house.begin(), m.house.end(),
                                 [&](const MapHouse &h) {
                                   float x = 0, z = 0;
                                   for (const MapCorner &c : h.corner) x += c.x / h.corner.size(), z += c.z / h.corner.size();
                                   const int i = m.cx(x), j = m.cz(z);
                                   return h.made && i >= o.i0 && i <= o.i1 && j >= o.j0 && j <= o.j1 && in[(size_t)(j - o.j0) * (o.i1 - o.i0 + 1) + (i - o.i0)];
                                 }),
                  m.house.end());
    changed.add(o);
    if (was == m.house.size()) no("there is no house here that could go");
    return (int)(was - m.house.size());
  }

  // ---- taking back ----
  struct Net {  // all but the cells
    std::vector<MapNode> node;
    std::vector<MapRoad> road;
    std::vector<MapHouse> house;
    std::vector<CellMap::Tree> tree;
    MapPlaces place;
    int next;
  };
  Net net() const { return {m.node, m.road, m.house, m.tree, m.place, m.next}; }
  // had: as it was left. A tree or the look of a house that somebody has changed since stays as it is now.
  void restore(const Net &n, const Net &had) {
    std::vector<MapHouse> house = n.house;
    for (MapHouse &h : house) {
      const int now = CellMap::find(m.house, h.id), then = CellMap::find(had.house, h.id);
      if (now >= 0 && then >= 0 && !m.house[(size_t)now].alike(had.house[(size_t)then])) h.wear(m.house[(size_t)now]);
    }
    m.node = n.node, m.road = n.road, m.house = std::move(house), m.place = n.place, m.next = n.next;
    auto at = [&](const std::vector<CellMap::Tree> &v, size_t i) { return i < v.size() ? v[i] : m.felled(); };
    m.tree.resize(std::max(m.tree.size(), n.tree.size()), m.felled());
    for (size_t i = 0; i < m.tree.size(); i++)
      if (m.tree[i] == at(had.tree, i)) m.tree[i] = at(n.tree, i);
    trim();
  }
  void differ(const Net &was) {  // after restore(): the land where something else was before
    auto line = [](const std::vector<vec3> &a, const std::vector<vec3> &b) {
      return a.size() == b.size() && std::equal(a.begin(), a.end(), b.begin(), [](vec3 p, vec3 q) { return p.x == q.x && p.y == q.y && p.z == q.z; });
    };
    auto way = [](const Trail &a, const Trail &b) {
      return a.made == b.made && a.p.size() == b.p.size() && std::equal(a.p.begin(), a.p.end(), b.p.begin(), [](vec2 p, vec2 q) { return p.x == q.x && p.y == q.y; });
    };
    std::vector<CellRect> r;
    auto gone = [&](const Net &a, const Net &b) {
      for (const MapRoad &q : a.road)
        if (const int i = CellMap::find(b.road, q.id); i < 0 || !line(q.p, b.road[(size_t)i].p) || q.made != b.road[(size_t)i].made ||
            q.high != b.road[(size_t)i].high) r.push_back(box(q, REACH + q.hw));
      for (const Trail &t : a.place.trail)
        if (std::none_of(b.place.trail.begin(), b.place.trail.end(), [&](const Trail &o) { return way(t, o); })) r.push_back(along(t));
      for (const MapHouse &h : a.house)
        if (CellMap::find(b.house, h.id) < 0)
          for (const MapCorner &c : h.corner) changed.add(m.cx(c.x), m.cz(c.z));
    };
    const Net now = net();
    gone(now, was), gone(was, now);
    for (const CellRect &q : r) derive(q);
  }
  void followAll() { follow({0, 0, m.GX - 1, m.GZ - 1}); }
};

// The least that a map needs: level grass with a ring of streets and a cross in it, a home, a hospital, a police station and a paint shop.
static CellMap freshMap(uint64_t id, const std::string &name, int size) {
  CellMap m;
  m.id = id, m.name = name, m.made = true;
  m.GX = m.GZ = std::max(256, std::min(1024, size / 64 * 64));
  m.X0 = m.Z0 = -m.GX / 2;
  m.H2 = 1;
  const size_t n = (size_t)m.GX * m.GZ;
  const float Y = 4;
  m.y.assign(n, Y);
  m.flag.assign(n, MC_GRASS);
  m.stand.first.assign(n + 1, 0), m.thin.first.assign(n + 1, 0);
  for (int j = 0; j < m.GZ; j++)
    for (int i = 0; i < m.GX; i++)
      if (std::min({i, j, m.GX - 1 - i, m.GZ - 1 - j}) < 2) m.flag[(size_t)j * m.GX + i] |= 16;
  Shaping s(m);
  const float R = 84;
  s.draw({{-R, -R}, {R, -R}}, 1), s.draw({{R, -R}, {R, R}}, 1), s.draw({{R, R}, {-R, R}}, 1), s.draw({{-R, R}, {-R, -R}}, 1);
  s.draw({{-R, 0}, {R, 0}}, 2), s.draw({{0, -R}, {0, R}}, 1);
  MapPlaces &q = m.place;
  q.left = true;
  q.slogan = "A town somebody made";
  const float d = 17;  // from the middle of a street, on the grass behind its footway
  q.home = {d, Y, d + 3}, q.homeYaw = -PI / 2;
  q.hospital = {{{-R + d, Y, R - d - 20}, 0, kept("HOSPITAL")}};
  q.police = {{{R - d, Y, -R + d + 20}, PI, kept("POLICE")}};
  q.flat = {{kept("HOME"), {d + 6, Y, d + 8}, -PI / 2}};
  q.paint = {{kept("PAINT SHOP"), {-40, Y, -d}, PI / 2}};
  q.chart = {(float)m.X0, (float)m.X0 + m.GX, (float)m.Z0, (float)m.Z0 + m.GZ};
  for (auto &k : q.district) k = kept(name);
  Rng r((uint32_t)id | 1);
  for (int k = 0; k < m.GX / 5; k++) {
    const float x = r.r(m.X0 + 30.f, m.X0 + m.GX - 30.f), z = r.r(m.Z0 + 30.f, m.Z0 + m.GZ - 30.f);
    if (std::max(fabsf(x), fabsf(z)) > R + 16) m.tree.push_back({floorf(x), floorf(z), 6 + (float)r.i(6), 2.5f + (float)r.i(2)});
  }
  return m;
}
