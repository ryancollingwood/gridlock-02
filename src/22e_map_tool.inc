// ============================================================================
//  22e. SHAPING A MAP
//      What the editor does with the land, the roads and the blocks of a map
//      that somebody has made: which tool he has, what the keys make of it, how
//      that looks before it is done. How a map is changed is in
//      city/05d_shaping.inc, and what the running game does about it in
//      21b_map_room.inc.
// ============================================================================

struct MapTool {
  enum { BRUSH, PAINT, LINE, BLOCK, CUT, DYE };  // kinds of tools
  static const int PUDDLES = MC_COUNT;  // a PAINT that is no cover of its own
  struct Tool {
    const char *name;
    int kind, type;  // type: Stroke::Tool, LandCover, number in ROAD_TYPES or -1 for a path, Character, 1 for a round cut, or MM_...
    float sign;
  };
  static const std::vector<Tool> &tools() {
    static const std::vector<Tool> all = [] {
      std::vector<Tool> o = {{"Raise", BRUSH, Stroke::RAISE, 1},   {"Dig", BRUSH, Stroke::RAISE, -1},  {"Level", BRUSH, Stroke::LEVEL, 1},
                             {"Smooth", BRUSH, Stroke::SMOOTH, 1}, {"Slope", BRUSH, Stroke::RAMP, 1},  {"Grass", PAINT, MC_GRASS, 0},
                             {"Earth", PAINT, MC_DIRT, 0},         {"Paving", PAINT, MC_PLAZA, 0},     {"Stone", PAINT, MC_STONE, 0},
                             {"Water", PAINT, MC_WET, 0},          {"Puddle", PAINT, PUDDLES, 0}};
      for (int i = 0; i < ROAD_TYPE_N; i++) o.push_back({ROAD_TYPES[i].name, LINE, i, 0});
      o.push_back({"Footpath", LINE, -1, 0});
      for (int i = 0; i < CH_N; i++) o.push_back({CHARACTERS[i], BLOCK, i, 0});
      o.push_back({"Cut a box", CUT, 0, 0}), o.push_back({"Cut a round", CUT, 1, 0});
      for (int i = MM_CORE + 1; i < MM_COUNT; i++) o.push_back({Blocks::name(i), DYE, i, 0});
      return o;
    }();
    return all;
  }
  static constexpr float PACE = .05f, SEND = .1f;  // seconds between two dabs, and between two lots of them
  int tool = 0, seed = 1, pull = 0;                // pull: a number for every time he presses the button; its dabs are taken back together
  float R = 8, power = 3;                          // of the brush; metres a second
  float dabT = 0, sendT = 0, level = 0;            // level: the height where he pressed, which LEVEL spreads
  bool pulling = false;
  bool locked = false;  // LEVEL, Raise and Dig work towards this height, wherever he points, until he lets go of it
  float lock = 0;
  float deep = CellMap::POOL;  // of the water that he paints, before it is rounded to tenths of a metre
  bool wiping = false;         // puddles go where he paints
  MapStep dabs;
  std::vector<vec3> p;  // a road, a path or a slope so far

  const Tool &now() const { return tools()[(size_t)tool]; }
  bool slope() const { return now().kind == BRUSH && now().type == Stroke::RAMP; }
  bool line() const { return now().kind == LINE || slope(); }
  bool pours() const { return now().kind == PAINT && now().type == MC_WET; }
  bool puddles() const { return now().kind == PAINT && now().type == PUDDLES; }
  float depth() const { return clampf(roundf(deep * 10) / 10, Stroke::SHALLOW, Stroke::DEEP); }
  bool locks() const { return pours() || now().kind == BRUSH && (now().type == Stroke::LEVEL || now().type == Stroke::RAISE); }
  bool toLock() const { return locked && locks(); }
  static vec3 land(vec3 q) { return {q.x, cellMap().level(q.x, q.z, q.y), q.z}; }
  static vec3 top(vec3 q) {  // the same, or the water that covers it
    const vec3 g = land(q);
    return {q.x, std::max(g.y, waterY(q.x, q.z)), q.z};
  }
  static bool wet(vec3 q) { return waterY(q.x, q.z) > land(q).y; }
  // How far the look of the cross goes before it meets water, at most t: one cannot point through it. Nothing of that for whoever is in the water himself.
  static bool afloat(vec3 o, vec3 d, float &t) {
    const float STEP = .5f;
    if (d.y >= 0 || waterY(o.x, o.z) > o.y) return false;
    auto in = [&](float k) { return o.y + d.y * k < waterY(o.x + d.x * k, o.z + d.z * k); };
    for (float k = 0; k < t; k += STEP) {
      float a = k, b = std::min(t, k + STEP);
      if (!in(b)) continue;
      for (int i = 0; i < 10; i++) (in((a + b) * .5f) ? b : a) = (a + b) * .5f;
      return t = b, true;
    }
    return false;
  }

  // ---- what is to be cut out of the blocks ----
  vec3 cut{16, 12, 16};  // length, height, width
  float cutYaw = 0, cutLift = 0;
  bool set = false;  // it stays where it is, while he looks at it from all sides
  vec3 setAt, cutAt;
  float cutT = 0;
  // at: what the cross points to. Whole cells go, so its middle keeps to half metres.
  Blocks::Region region(vec3 at) const {
    const CellMap &m = cellMap();
    if (set) at = setAt;
    Blocks::Region q;
    q.round = now().type == 1, q.yaw = cutYaw;
    q.at = {roundf(at.x * 2) * .5f, roundf(at.z * 2) * .5f}, q.half = {cut.x * .5f, cut.z * .5f};
    q.lo = std::max(0, std::min((int)CellMap::HIGHEST - 1, (int)lroundf((at.y + cutLift - m.Y0) * 2)));
    q.hi = std::min((int)CellMap::HIGHEST, q.lo + (int)lroundf(cut.y * 2));
    return q;
  }
  // d: which way each of length and width together, height, width alone, and how high it begins; whole: by two metres. Returns which has changed, or -1.
  int resize(const int d[4], bool whole, float dt) {
    int which = -1;
    for (int i = 0; i < 4; i++)
      if (d[i]) which = i;
    if (which < 0) return cutT = 0, -1;
    if (cutT > 0 && (cutT -= dt) > 0) return -1;
    cutT = cutT == 0 ? .35f : .07f;
    const float by = d[which] * (whole ? 2.f : .5f), most = Blocks::Region::MOST * 2;
    if (which == 0) {
      const float to = clampf(cut.x + by, 1, most), z = cut.z + to - cut.x;
      if (z >= 1 && z <= most) cut.x = to, cut.z = z;
    }
    if (which == 1) cut.y = clampf(cut.y + by, .5f, 200);
    if (which == 2) cut.z = clampf(cut.z + by, 1, most);
    if (which == 3) cutLift = clampf(cutLift + by, -100, 60);
    return which;
  }

  // ---- the keys. ask: sends a step off ----
  void choose(int i) {
    if (i == tool) return;
    const int had = now().kind;
    tool = i;
    pulling = false;
    if (now().kind != CUT) set = false;
    if (now().kind != had || had != LINE || now().type < 0) p.clear();  // another width for the same road
  }
  void shape(int which, float d) {  // 0: wider, 1: stronger
    if (which == 0) R = clampf(R * (1 + .08f * d), Stroke::LEAST, Stroke::MOST);
    if (which == 1 && pours()) return void(deep = clampf(deep * (1 + .1f * d), Stroke::SHALLOW, Stroke::DEEP));
    if (which == 1) power = clampf(power * (1 + .1f * d), .25f, 40);
  }
  // The height that counts at the moment: the locked one, the one that LEVEL is spreading, or that of the ground.
  float height(vec3 at) const { return toLock() ? lock : pours() ? top(at).y : pulling && now().type == Stroke::LEVEL && now().kind == BRUSH ? level : land(at).y; }
  void hold(vec3 at) {  // the same key locks it and lets it go
    if (!locked) lock = height(at);
    locked = !locked;
  }
  // To the next tenth of a metre, or by whole metres. As exact as it was taken from the ground otherwise, so that new land meets the old without a step.
  void lift(int d, bool far) {
    if (far) lock += (float)d;
    else lock = (d > 0 ? floorf(lock * 10 + 1.01f) : ceilf(lock * 10 - 1.01f)) / 10;
    lock = clampf(lock, -20, 200);  // as Shaping::stroke
  }
  template <class F>
  void brush(bool down, bool hit, vec3 at, float dt, F &&ask) {
    if (now().kind > PAINT || slope()) return;
    if (down && !pulling && hit) pulling = true, pull++, level = land(at).y, dabT = 0, sendT = SEND, dabs = MapStep();
    if (pulling && down && hit)
      for (dabT -= dt; dabT <= 0; dabT += PACE) {
        Stroke s;
        s.tool = puddles() ? (int)Stroke::PUDDLE : now().kind == PAINT ? (int)Stroke::PAINT : now().type;
        s.cover = now().kind == PAINT && !puddles() ? now().type : (int)MC_GRASS;
        s.p = land(at), s.q = s.p, s.R = R;
        if (s.tool == Stroke::LEVEL) s.p.y = locked ? lock : level;
        if (s.tool == Stroke::RAISE && locked) s.till = lock;
        s.amount = s.tool == Stroke::RAISE ? clampf(now().sign * power * PACE, -5, 5) : sat(power * PACE);
        if (pours()) s.depth = depth(), s.fixed = locked, s.p.y = locked ? lock : s.p.y;
        if (puddles()) s.amount = wiping ? -1.f : 1.f;
        if (dabs.dab.size() < (size_t)MapStep::DABS) dabs.dab.push_back(s);
      }
    if (!pulling) return;
    sendT -= dt;
    if ((sendT > 0 && down) || (dabs.dab.empty() && down)) return;
    if (!dabs.dab.empty()) {
      dabs.what = MapStep::STROKES, dabs.id = pull;
      ask(dabs);
    }
    dabs = MapStep(), sendT = SEND;
    pulling = down;
  }
  // The button went down once. Returns what he should be told, or nullptr.
  template <class F>
  const char *click(vec3 at_, F &&ask) {
    const vec3 at = land(at_);
    MapStep s;
    if (now().kind == BLOCK) {
      s.what = MapStep::FILL, s.type = now().type, s.id = seed, s.p = {{at.x, at.z}};
      ask(s);
    } else if (now().kind == CUT) {
      ask(MapStep::cut(region(at_)));
      set = false;
    } else if (now().kind == DYE) {
      if (over.kind != Structure::BLOCKS) return over.kind ? "This is a house, not blocks. X takes it away." : "Point to something that came with the map.";
      s.what = MapStep::DYE, s.type = now().type, s.id = std::max(0, (int)lroundf((overAt.y - cellMap().Y0) * 2)), s.p = {{overAt.x, overAt.z}};
      ask(s);
    } else if (line()) {
      if (!p.empty() && len(flat(p.back() - at)) < 3) return finish(ask);  // twice at the same place
      if (p.size() >= (size_t)MapStep::POINTS) return "It has as many points as a road can have. F builds it.";
      p.push_back(at);
      if (slope() && p.size() == 2) return finish(ask);
    }
    return nullptr;
  }
  template <class F>
  const char *finish(F &&ask) {
    if (!line()) return nullptr;
    if (p.size() < 2) return "It needs two points or more.";
    MapStep s;
    if (slope()) {
      Stroke q;
      q.tool = Stroke::RAMP, q.p = p[0], q.q = p[1], q.R = R, q.amount = 1;
      if (!Shaping::sane(q)) return p.pop_back(), "That slope is too long or too short.";
      s.what = MapStep::STROKES, s.id = ++pull, s.dab = {q};
    } else {
      s.what = now().type < 0 ? MapStep::PATH : MapStep::ROAD, s.type = std::max(0, now().type);
      for (vec3 q : p) s.p.push_back({q.x, q.z});
    }
    ask(s);  // the points stay until it is built, so that he can move the one that was wrong
    return nullptr;
  }
  // The whole pond under the cross gets the height that is locked. Returns what he should be told, or nullptr.
  template <class F>
  const char *stand(bool hit, vec3 at, F &&ask) {
    if (!hit || !wet(at)) return "Point to the water that should stand higher or lower.";
    if (!locked) return "Lock a height with SPACE first. F gives it to the whole pond.";
    MapStep s;
    s.what = MapStep::SURFACE, s.p = {{at.x, at.z}}, s.id = std::max(0, (int)lroundf(lock * CellMap::WET) - CellMap::WET_LOW);
    ask(s);
    return nullptr;
  }
  // Whether water that he paints here would stand above dry land beside it.
  bool spills(vec3 at) const {
    if (!pours()) return false;
    const float up = height(at);
    for (int i = 0; i < 24; i++)
      if (const vec3 q = at + yawDir(TAU * i / 24) * (R + 1.5f); !wet(q) && land(q).y < up - .1f) return true;
    return false;
  }
  // What is taken away at that place with the tool he has: water, a road, a path, or the houses of the block.
  bool rub(vec3 at, MapStep &s) const {
    const CellMap &m = cellMap();
    const Shaping k(const_cast<CellMap &>(m));
    s = MapStep();
    s.p = {{at.x, at.z}};
    if (over.kind && !(now().kind == BLOCK && ownHouse())) {  // a wall under the cross comes first, whatever the tool
      s.what = MapStep::TAKE, s.p = {{overAt.x, overAt.z}}, s.id = std::max(0, (int)lroundf((overAt.y - m.Y0) * 2));
      return !over.large;
    }
    if (now().kind == BLOCK) return s.what = MapStep::CLEAR, true;
    if (now().kind <= PAINT && !puddles() && wet(at)) return s.what = MapStep::DRAIN, true;
    if (now().kind != LINE) return false;
    if (now().type < 0) return s.what = MapStep::RUB_PATH, k.pathAt(s.p[0], 3) < m.place.trail.size();
    const Shaping::On o = k.nearest(s.p[0], 14);
    if (o.road < 0 || o.d > m.road[(size_t)o.road].hw + 2) return false;
    return s.what = MapStep::RUB_ROAD, s.id = m.road[(size_t)o.road].id, true;
  }

  // ---- the structure under the cross ----
  Structure over;
  vec3 overAt;  // a point in it
  int overV = -1;
  std::vector<std::pair<vec3, vec3>> edge;  // its outline, on the ground and as high as it is
  bool ownHouse() const {  // made in the editor
    const int i = over.kind == Structure::HOUSE ? CellMap::find(cellMap().house, over.house) : -1;
    return i >= 0 && cellMap().house[(size_t)i].made;
  }
  // at: what the cross points to; d: the way that he looks. Walls are smoother than the blocks they come from, so it is looked for a little behind them.
  void look(bool hit, vec3 at, vec3 d) {
    const CellMap &m = cellMap();
    const vec3 q = at + d * .6f;
    const bool still = hit && overV == mapRoom.version;
    if (still && over.kind && !over.large && over.has(m.cx(q.x), m.cz(q.z)) && q.y > over.y0 && q.y < over.y1) return void(overAt = q);
    if (still && len(q - lookedAt) < .25f) return;
    lookedAt = q, overV = mapRoom.version;
    over = Structure(), edge.clear();
    if (!hit) return;
    for (float k : {.6f, .2f, 1.1f, 1.7f}) {
      overAt = at + d * k;
      if (overAt.y < m.level(overAt.x, overAt.z, overAt.y) - .3f) continue;  // it went into the ground
      over = Structure::at(m, overAt);
      if (over.kind) break;
    }
    if (!over.kind || over.large) return;
    const CellRect &r = over.r;
    auto wall = [&](bool z, int fixed, int from, int to) {  // along a line of the grid
      auto P = [&](int k) { return z ? vec3{(float)m.X0 + fixed, 0, (float)m.Z0 + k} : vec3{(float)m.X0 + k, 0, (float)m.Z0 + fixed}; };
      const vec3 a = P(from), b = P(to);
      edge.push_back({{a.x, m.land(a.x, a.z) + .15f, a.z}, {b.x, m.land(b.x, b.z) + .15f, b.z}});
      edge.push_back({{a.x, over.y1, a.z}, {b.x, over.y1, b.z}});
    };
    for (int s = -1; s <= 1; s += 2) {
      for (int j = r.j0; j <= r.j1; j++)
        for (int i = r.i0, from = -1; i <= r.i1 + 1; i++) {
          const bool on = over.has(i, j) && !over.has(i, j + s);
          if (on && from < 0) from = i;
          if (!on && from >= 0) wall(false, j + (s > 0), from, i), from = -1;
        }
      for (int i = r.i0; i <= r.i1; i++)
        for (int j = r.j0, from = -1; j <= r.j1 + 1; j++) {
          const bool on = over.has(i, j) && !over.has(i + s, j);
          if (on && from < 0) from = j;
          if (!on && from >= 0) wall(true, i + (s > 0), from, j), from = -1;
        }
    }
  }
  vec3 lookedAt{1e9f, 0, 0};
  std::string about() const {
    if (now().kind == DYE && over.kind == Structure::BLOCKS) {  // it is the material that counts
      int k;
      uint32_t n;
      if (Blocks::at(cellMap(), overAt, k, n)) return fmt("%s, now", Blocks::name((k ? cellMap().thin : cellMap().stand).run[n].m));
    }
    return fmt("%s, %d x %d m, %.0f m high", over.kind == Structure::HOUSE ? "House" : "Structure", over.r.i1 - over.r.i0 + 1, over.r.j1 - over.r.j0 + 1,
               over.y1 - over.y0);
  }
  // How the ground lies to the locked height.
  std::string gap(vec3 at) const {
    const float d = land(at).y - lock;
    return fabsf(d) < .05f ? "At the locked height" : fmt("%.1f m %s the locked height", fabsf(d), d < 0 ? "below" : "above");
  }
  // Why the brush does nothing here, or nullptr.
  const char *spared(vec3 at) const {
    if (now().kind > PAINT || slope()) return nullptr;
    const CellMap &m = cellMap();
    if (over.kind == Structure::BLOCKS) return "The brush leaves structures as they are. X takes this one away.";
    const int i = m.cx(at.x), j = m.cz(at.z), c = m.on(i, j) ? (m.under.empty() ? m.flag : m.under)[(size_t)j * m.GX + i] & 15 : (int)MC_GRASS;
    if (puddles()) return c == MC_WET ? "There is water already." : nullptr;
    if (pours() && Shaping(const_cast<CellMap &>(m)).needed(at.x, at.z)) return "There has to be land beside a place that every map needs.";
    if (c == MC_ROAD || c == MC_WALK || c == MC_TRACK) return "The brush leaves the streets of this city as they are.";
    if (toLock() && now().type == Stroke::RAISE && (land(at).y - lock) * now().sign > -.02f)
      return now().sign > 0 ? "The ground is as high as the locked height already." : "The ground is as low as the locked height already.";
    return nullptr;
  }

  // ---- how it looks ----
  float length() const {  // of the road so far
    float L = 0;
    for (size_t i = 1; i < p.size(); i++) L += len(flat(p[i] - p[i - 1]));
    return L;
  }
  // The block under the cross, worked out again only when he looks at another cell of another map.
  std::vector<std::pair<vec3, vec3>> rim;
  int rimI = -1, rimJ = -1, rimAt = -1;
  void block(vec3 at) {
    const CellMap &m = cellMap();
    const int i = m.cx(at.x), j = m.cz(at.z);
    if (i == rimI && j == rimJ && rimAt == mapRoom.version) return;
    rimI = i, rimJ = j, rimAt = mapRoom.version;
    rim.clear();
    CellRect o;
    bool open = false;
    const std::vector<uint8_t> in = Shaping(const_cast<CellMap &>(m)).block({at.x, at.z}, o, open);
    const int w = o.none() ? 0 : o.i1 - o.i0 + 1, h = w ? (int)in.size() / w : 0;
    auto on = [&](int a, int b) { return a >= 0 && b >= 0 && a < w && b < h && in[(size_t)b * w + a]; };
    auto P = [&](int a, int b) { return land({(float)m.X0 + o.i0 + a, at.y, (float)m.Z0 + o.j0 + b}) + vec3{0, .15f, 0}; };
    for (int b = 0; b < h; b++)
      for (int a = 0; a < w; a++) {
        if (!on(a, b)) continue;
        if (!on(a - 1, b)) rim.push_back({P(a, b), P(a, b + 1)});
        if (!on(a + 1, b)) rim.push_back({P(a + 1, b), P(a + 1, b + 1)});
        if (!on(a, b - 1)) rim.push_back({P(a, b), P(a + 1, b)});
        if (!on(a, b + 1)) rim.push_back({P(a, b + 1), P(a + 1, b + 1)});
      }
  }
  // Every line of what the tool would do at the cross: from, to, and whether it is only a help.
  template <class F>
  void lines(bool hit, vec3 at, F &&f) {
    const vec3 up{0, .15f, 0};
    auto along = [&](vec3 a, vec3 b, float side, bool faint) {  // on the ground
      const vec3 d = flat(b - a);
      const float L = len(d);
      if (L < .1f) return;
      const vec3 r = vec3{-d.z, 0, d.x} * (side / L);
      const int n = std::max(1, std::min(60, (int)(L / 4)));
      vec3 was = top(a + r) + up;
      for (int i = 1; i <= n; i++) {
        const vec3 q = top(lerp(a, b, (float)i / n) + r) + up;
        f(was, q, faint);
        was = q;
      }
    };
    if (line()) {
      std::vector<vec3> q = p;
      if (hit) q.push_back(at);
      const float hw = slope() ? R : now().type < 0 ? 1.5f : ROAD_TYPES[now().type].hw;
      for (size_t i = 1; i < q.size(); i++) {
        along(q[i - 1], q[i], 0, true);
        along(q[i - 1], q[i], hw, false), along(q[i - 1], q[i], -hw, false);
      }
      for (const vec3 &c : q) f(c, c + vec3{0, 2.5f, 0}, false);
      return;
    }
    if (now().kind == CUT && (hit || set)) {
      const Blocks::Region q = region(at);
      const float y0 = cellMap().Y0 + q.lo * .5f, y1 = cellMap().Y0 + q.hi * .5f;
      const int n = q.round ? 32 : 4;
      auto P = [&](int i) {
        const vec2 u = q.round ? vec2{cosf(TAU * i / n), sinf(TAU * i / n)} : vec2{i % 4 < 2 ? 1.f : -1.f, (i + 1) % 4 < 2 ? 1.f : -1.f};
        const vec3 a = yawDir(q.yaw) * (u.x * q.half.x), b = vec3{-sinf(q.yaw), 0, cosf(q.yaw)} * (u.y * q.half.y);
        return vec3{q.at.x, 0, q.at.y} + a + b;
      };
      for (int i = 0; i < n; i++) {
        const vec3 a = P(i), b = P(i + 1), lo{0, y0, 0}, hi{0, y1, 0};
        f(a + lo, b + lo, false), f(a + hi, b + hi, false);
        if (!q.round || i % 4 == 0) f(a + lo, a + hi, q.round);
      }
      return;
    }
    if (!hit || now().kind == DYE || now().kind == CUT) return;
    if (now().kind == BLOCK) {
      block(at);
      for (const auto &q : rim) f(q.first, q.second, false);
      return;
    }
    const int n = 48;
    for (int i = 0; i < n; i++) {
      const vec3 a = top(at + yawDir(TAU * i / n) * R) + up, b = top(at + yawDir(TAU * (i + 1) / n) * R) + up;
      f(a, b, false);
    }
    if (toLock() || (now().type == Stroke::LEVEL && pulling && now().kind == BRUSH)) f({at.x, height(at), at.z}, at + vec3{0, .1f, 0}, true);
    for (int i = 0; i < n && toLock(); i++) {  // where the ground will be
      const vec3 a = at + yawDir(TAU * i / n) * R, b = at + yawDir(TAU * (i + 1) / n) * R;
      f({a.x, lock, a.z}, {b.x, lock, b.z}, true);
    }
  }
};
