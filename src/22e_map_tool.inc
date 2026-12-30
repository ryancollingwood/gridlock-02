// ============================================================================
//  22e. SHAPING A MAP
//      What the editor does with the land, the roads and the blocks of a map
//      that somebody has made: which tool he has, what the keys make of it, how
//      that looks before it is done. How a map is changed is in
//      city/05d_shaping.inc, and what the running game does about it in
//      21b_map_room.inc.
// ============================================================================

struct MapTool {
  // Kinds of tools. BLOCK: houses for one; from there on all but HOME, DECK, GROUND and TUNNEL are about blocks that stand on the land
  enum { BRUSH, PAINT, LINE, BLOCK, CUT, DYE, ADD, TINT, SWAP, PART, FLOAT, HOLE, HOME, DECK, GROUND, TUNNEL };
  static const int PUDDLES = MC_COUNT, EDGES = PUDDLES + 1;  // a PAINT that is no cover of its own; from EDGES on a BlendKind
  struct Tool {
    const char *name;
    int kind, type;  // type: Stroke::Tool, LandCover, number in ROAD_TYPES or -1 for a path, Character (also HOME: one house), 1 for a round cut, MM_...
                     // For ADD and TINT 0 single blocks, 1 a box, 2 something round; for PART 0 a structure, 1 and 2 the same, 3 one that was kept. GROUND: 0 land of this map, 1 what was kept
    float sign;
  };
  static const std::vector<Tool> &tools() {
    static const std::vector<Tool> all = [] {
      std::vector<Tool> o = {{"Raise", BRUSH, Stroke::RAISE, 1},   {"Dig", BRUSH, Stroke::RAISE, -1},  {"Level", BRUSH, Stroke::LEVEL, 1},
                             {"Smooth", BRUSH, Stroke::SMOOTH, 1}, {"Slope", BRUSH, Stroke::RAMP, 1},  {"Tunnel", TUNNEL, 0, 0},
                             {"Grass", PAINT, MC_GRASS, 0},
                             {"Earth", PAINT, MC_DIRT, 0},         {"Paving", PAINT, MC_PLAZA, 0},     {"Stone", PAINT, MC_STONE, 0},
                             {"Water", PAINT, MC_WET, 0},          {"Puddle", PAINT, PUDDLES, 0},
                             {"Angular edge", PAINT, EDGES + BL_ANGULAR, 0}, {"Curved edge", PAINT, EDGES + BL_CURVED, 0},
                             {"Fade", PAINT, EDGES + BL_FADE, 0},  {"Merge", PAINT, EDGES + BL_MERGE, 0},
                             {"Edging", PAINT, EDGES + BL_EDGING, 0}, {"Stepped edge", PAINT, EDGES + BL_STEPS, 0},
                             {"Copy land", GROUND, 0, 0},          {"Kept land", GROUND, 1, 0}};
      for (int i = 0; i < ROAD_TYPE_N; i++) o.push_back({ROAD_TYPES[i].name, LINE, i, 0});
      o.push_back({"Footpath", LINE, -1, 0});
      o.push_back({"Bridge deck", DECK, 0, 0});
      o.push_back({"Single blocks", ADD, 0, 0}), o.push_back({"Add a box", ADD, 1, 0}), o.push_back({"Add a round", ADD, 2, 0});
      o.push_back({"Cut a box", CUT, 0, 0}), o.push_back({"Cut a round", CUT, 1, 0});
      o.push_back({"Paint blocks", TINT, 0, 0}), o.push_back({"Paint a box", TINT, 1, 0}), o.push_back({"Paint a round", TINT, 2, 0});
      o.push_back({"Everywhere on the map", SWAP, 0, 0});
      o.push_back({"Copy a structure", PART, 0, 0}), o.push_back({"Copy a box", PART, 1, 0}), o.push_back({"Copy a round", PART, 2, 0});
      o.push_back({"Kept parts", PART, 3, 0});
      o.push_back({"Floating blocks", FLOAT, 0, 0}), o.push_back({"Close a hole", HOLE, 0, 0});
      for (int i = MM_CORE + 1; i < MM_COUNT; i++) o.push_back({Blocks::name(i), DYE, i, 0});
      for (int i = 0; i < CH_N; i++) o.push_back({CHARACTERS[i], BLOCK, i, 0});
      static const char *const ONE[CH_N] = {"House, old town", "House, offices", "House, suburb", "House, docks"};
      for (int i = 0; i < CH_N; i++) o.push_back({ONE[i], HOME, i, 0});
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
  bool walks = false;  // the brushes change footways that came with the map, too, until he switches it off
  MapStep dabs;
  std::vector<vec3> p;  // a road, a path or a slope so far
  std::vector<uint8_t> fixed;  // of those, whose height was chosen. Points only ever go from the end, so it may be longer than p

  const Tool &now() const { return tools()[(size_t)tool]; }
  bool slope() const { return now().kind == BRUSH && now().type == Stroke::RAMP; }
  bool bores() const { return now().kind == TUNNEL; }
  bool line() const { return now().kind == LINE || slope() || bores(); }
  bool pours() const { return now().kind == PAINT && now().type == MC_WET; }
  static bool atEdge(const Tool &t) { return t.kind == PAINT && t.type >= EDGES; }
  bool edges() const { return atEdge(now()); }  // how two things meet, on land and on blocks alike
  bool puddles() const { return now().kind == PAINT && now().type == PUDDLES; }
  float depth() const { return clampf(roundf(deep * 10) / 10, Stroke::SHALLOW, Stroke::DEEP); }
  bool roads() const { return now().kind == LINE && now().type >= 0; }
  bool locks() const { return pours() || roads() || bores() || now().kind == DECK || (now().kind == BRUSH && (now().type == Stroke::LEVEL
      || now().type == Stroke::RAISE)); }
  // A map that was begun in the editor has no footways but those of its roads, and they follow the road.
  bool footways() const { return now().kind <= PAINT && !molds() && !puddles() && !edges() && !cellMap().made; }
  bool toLock() const { return locked && locks(); }

  // ---- a tool for blocks on land, or one for land on blocks: see docs/BLOCKS_AND_LAND.md ----
  bool turned = false;  // he has turned it round. Only until he goes on to a tool of another family
  // 1: for land, 2: for blocks
  static int family(int kind) { return kind <= PAINT || kind == GROUND || kind == TUNNEL ? 1 : kind >= CUT && kind <= HOLE ? 2 : 0; }
  bool crosses() const { return now().kind == BRUSH || (now().kind >= CUT && now().kind <= SWAP) || now().kind == HOLE; }
  bool earthy() const { return turned && crosses() && now().kind != BRUSH; }  // it is one for blocks, and works on land
  bool molds() const { return turned && now().kind == BRUSH; }                // it is one for land, and works on blocks
  const char *turnRound() {
    if (!crosses())
      return edges() ? "This brush works on land and on blocks alike."
             : now().kind == PAINT ? "Blocks have no grass or earth. Paint a round, under 7, gives them a material."
             : family(now().kind) ? "This tool has no meaning for the other one." : "This tool is neither about land nor about blocks.";
    turned = !turned, p.clear(), pullOf = Pull(), swapping = 0, set = false, pulling = false, rowOn = false;
    return nullptr;
  }
  static const int GROUNDS = 4;
  int soil = -1;  // which of them, or -1: the ground stays what it is
  bool keeps() const { return now().kind == CUT || now().kind == ADD || now().kind == HOLE; }  // these change heights, and can leave the ground what it is
  int cover() const {
    static const int C[GROUNDS] = {MC_GRASS, MC_DIRT, MC_PLAZA, MC_STONE};
    return soil >= 0 ? C[soil] : keeps() ? 0 : bores() ? (int)MC_PLAZA : (int)MC_GRASS;
  }
  static const char *soilName(int c) { return c == MC_GRASS ? "Grass" : c == MC_DIRT ? "Earth" : c == MC_PLAZA ? "Paving" : c == MC_STONE ? "Stone"
      : "As it is"; }
  bool lays() const { return earthy() || bores(); }  // it has a kind of ground, which [ and ] change
  void nextSoil(int d) {
    const int from = keeps() ? -1 : 0, n = GROUNDS - from, is = bores() && soil < 0 ? 2 : std::max(from, soil);  // 2: paving
    soil = from + (is - from + d + n) % n;
  }
  static int groundAt(vec3 q) {  // which kind lies there, or 0
    const CellMap &m = cellMap();
    const int i = m.cx(q.x), j = m.cz(q.z);
    return m.outsideAt(i, j) || !Earth::ground(Tunnel::cover(m, (size_t)j * m.GX + i) & 15) ? 0 : Tunnel::cover(m, (size_t)j * m.GX + i) & 15;
  }
  Earth::Job job(vec3 at) const {  // what a click does to the land
    Earth::Job t;
    const vec3 g = set ? setAt : at;
    t.work = now().kind == CUT ? Earth::CUT : now().kind == ADD ? Earth::FILL : now().kind == TINT ? Earth::PAINT : now().kind == SWAP ? Earth::SWAP
             : now().kind == DYE ? Earth::TOUCH : Earth::HOLE;
    t.cover = cover(), t.from = swapping, t.at = {at.x, at.z};
    if (boxy()) {
      t.q = region(at), t.q.lo = 0, t.q.hi = 1;
      // A cut goes as deep as the box is high, and takes away as much above that: the ground is never level.
      const float y = Shaping::grain(g.y + cutLift);
      t.lo = clampf(t.work == Earth::CUT ? y - cut.y : y, -20, 199), t.hi = std::max(t.lo + .5f, y + cut.y);
    }
    return t;
  }
  // What it would do, worked out again only when something about it has changed.
  mutable Earth::Plan bed_;
  mutable std::string bedOf;
  const Earth::Plan &bed(vec3 at) const {
    const std::string s = StepLines::text(cellMap(), MapStep::earth(job(at))) + std::to_string(mapRoom.version);
    if (s != bedOf) bedOf = s, bed_ = Earth::plan(Shaping(const_cast<CellMap &>(cellMap())), job(at));
    return bed_;
  }
  mutable Tunnel::Plan bore_;
  mutable std::string boreOf;
  MapStep bore(vec3 a, vec3 b) const { return MapStep::tunnel(a, b, clampf(R, Tunnel::LEAST, Tunnel::MOST), cover()); }
  const Tunnel::Plan &boring(vec3 at) const {  // from the first point to there
    const MapStep s = bore(p[0], p.size() > 1 ? p[1] : at);
    const std::string t = StepLines::text(cellMap(), s) + std::to_string(mapRoom.version);
    if (t != boreOf) boreOf = t, bore_ = s.tunnel(cellMap());
    return bore_;
  }
  vec3 end(vec3 at) const {  // of a tunnel, or of a slope out of blocks: where the cross points to, at the locked height if there is one
    return {at.x, clampf(Shaping::grain(toLock() ? lock : at.y), -20, 200), at.z};
  }
  // Single cells of land, up or down while he holds the button: each of them once.
  std::vector<vec2> row, rowNext;
  bool rowOn = false, rowDown = false;
  float rowT = 0;
  float byCell() const { return now().kind == TINT ? 0 : (rowDown ? -1 : 1) * (half ? .5f : 1.f); }
  template <class F>
  const char *cells(bool up, bool down, bool hit, vec3 at, float dt, F &&ask) {
    const CellMap &m = cellMap();
    auto mid = [&](vec3 q) { return vec2{m.X0 + m.cx(q.x) + .5f, m.Z0 + m.cz(q.z) + .5f}; };
    const char *no = nullptr;
    if (!rowOn && !up && !down) return rowT = 0, nullptr;
    if (!rowOn && rowT < 0) return nullptr;
    auto add = [&](vec2 q) {
      if (row.size() >= 4000 || std::any_of(row.begin(), row.end(), [&](vec2 v) { return v.x == q.x && v.y == q.y; })) return;
      Earth::Job t;
      t.work = Earth::CELLS, t.lift = byCell(), t.cover = cover(), t.cell = {q};
      const char *why = Earth::plan(Shaping(const_cast<CellMap &>(m)), t).no;
      if (why && row.empty()) no = why;
      row.push_back(q);
      if (!why) rowNext.push_back(q);
    };
    if (!rowOn) {
      if (!hit) return rowT = -1, "Point to the ground.";
      rowOn = true, rowDown = down, pull++, row.clear(), rowNext.clear(), rowT = 0;
      add(mid(at));
      if (no) return rowOn = false, rowT = -1, no;
    } else if (hit && (rowDown ? down : up)) {
      const vec2 a = row.back(), b = mid(at);
      const int n = std::min(200, (int)ceilf(std::max(fabsf(b.x - a.x), fabsf(b.y - a.y))));
      for (int i = 1; i <= n; i++) add(mid({a.x + (b.x - a.x) * i / n, 0, a.y + (b.y - a.y) * i / n}));
    }
    const bool over = !(rowDown ? down : up);
    rowT -= dt;
    if (!rowNext.empty() && (over || rowT <= 0)) {
      for (size_t i = 0; i < rowNext.size(); i += MapStep::POINTS - 1) {
        Earth::Job t;
        t.work = Earth::CELLS, t.lift = byCell(), t.cover = cover();
        t.cell.assign(rowNext.begin() + (long)i, rowNext.begin() + (long)std::min(rowNext.size(), i + MapStep::POINTS - 1));
        ask(MapStep::earth(t, pull));
      }
      rowNext.clear(), rowT = SEND;
    }
    if (over) rowOn = false, rowT = 0;
    return nullptr;
  }
  // The brushes on blocks. They are held down as on land, but work in steps of half a metre: what is less than that waits.
  float owed = 0;
  template <class F>
  void mold(bool down, bool hit, vec3 at, float dt, F &&ask) {
    const int k = now().type;
    if (!down) return void(pulling = false);
    if (!hit) return;
    if (!pulling) {  // the top of the block that he points to, also when that is its side
      const int up = target.block ? BlockStrokes::top(cellMap(), target.hit.i, target.hit.j) : -1;
      pulling = true, pull++, level = up >= 0 ? cellMap().Y0 + up * .5f : end(at).y, owed = .5f, sendT = 0;
    }
    owed = std::min(2.f, owed + power * dt), sendT -= dt;
    if (sendT > 0 || (k != Stroke::LEVEL && owed < .5f)) return;
    Stroke s;
    s.tool = k, s.p = end(at), s.R = R, s.amount = 1;
    if (k == Stroke::LEVEL) s.p.y = locked ? lock : level;
    if (k == Stroke::RAISE) {
      const int n = std::min(4, (int)(owed * 2));
      s.amount = now().sign * n * .5f, owed -= n * .5f;
      if (locked) s.till = lock;
    }
    if (k == Stroke::SMOOTH) owed = 0;
    s.q = s.p, sendT = SEND;
    if (const MapStep q = MapStep::mould(s, stuff, pull); !q.mould(Shaping(const_cast<CellMap &>(cellMap()))).no) ask(q);
  }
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

  // ---- a box or something round among the blocks ----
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
    q.round = now().type == (now().kind == CUT ? 1 : 2), q.yaw = cutYaw;
    q.at = {roundf(at.x * 2) * .5f, roundf(at.z * 2) * .5f}, q.half = {cut.x * .5f, cut.z * .5f};
    float up = (at.y + cutLift - m.Y0) * 2;
    if (now().kind != CUT) {  // as wide as it says, not a cell more: an odd number of cells has its middle in one of them. And no gap below it
      const float c = fabsf(cosf(cutYaw));
      auto middle = [](float v, float w) { return (int)roundf(w) % 2 ? floorf(v) + .5f : roundf(v); };
      if (c > .999f || c < .001f) q.at = {middle(at.x, c > .5f ? cut.x : cut.z), middle(at.z, c > .5f ? cut.z : cut.x)};
      up = floorf(up + .02f);
    }
    q.lo = std::max(0, std::min((int)CellMap::HIGHEST - 1, (int)lroundf(up)));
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

  // ---- single blocks ----
  int stuff = MM_BRICK;  // the material
  bool half = false;     // half a metre high, not a whole one
  bool boxy() const {
    const int k = now().kind, t = now().type;
    return k == CUT || ((k == ADD || k == TINT) && t) || (k == PART && !hand.on && (t == 1 || t == 2));
  }
  bool single() const { return (now().kind == ADD || now().kind == TINT) && !now().type; }
  bool paints() const { return now().kind == TINT || now().kind == SWAP; }
  bool stuffed() const { return now().kind == ADD || paints(); }  // it has a material, which [ and ] change
  // ---- parts, and what a conversion leaves ----
  PartHand hand;
  LandHand land_;  // the same for land
  LooseList loose;
  BlockHole hole;  // the one under the cross
  int holeAt = -1;
  Blocks::Spot holeOf{0, 0, 0};
  // Tools that only look for something, or have a part in the hand: X and the brushes do not know them.
  bool repairs() const { return now().kind == PART || now().kind == FLOAT || now().kind == HOLE; }
  // On top of a block, beside its wall, or on the ground.
  BlockPart::Put put(vec3 at) const {
    const CellMap &m = cellMap();
    return target.block ? hand.place({m.X0 + target.add.i + .5f, m.Y0 + target.add.lo * .5f, m.Z0 + target.add.j + .5f}, false) : hand.place(at, true);
  }

  // The nearest air under the cross that belongs to a hole: he looks into it, or through it.
  void seekHole(bool hit, vec3 at) {
    const CellMap &m = cellMap();
    const float far = std::min(hit ? len(at - from) + 1 : 80.f, 80.f);
    Blocks::Spot last{-1, 0, 0};
    std::vector<Blocks::Spot> way_;
    for (float t = 0; t < far; t += .1f) {
      const vec3 q = from + way * t;
      const Blocks::Spot s{m.cx(q.x), m.cz(q.z), (int)floorf((q.y - m.Y0) * 2)};
      if (s == last) continue;
      last = s;
      if (BlockHole::at(m, s.i, s.j, s.lo) >= 0) break;
      way_.push_back(s);
    }
    if (holeAt == mapRoom.version && !way_.empty() && way_.back() == holeOf) return;
    hole = BlockHole(), holeAt = mapRoom.version;
    if (!way_.empty()) holeOf = way_.back();
    // Out in the open nothing is closed, so only air beside a block can be in a hole.
    for (const Blocks::Spot &s : way_) {
      int walls = 0;
      for (int d = 0; d < 6; d++) walls += BlockHole::at(m, s.i + (d == 0) - (d == 1), s.j + (d == 2) - (d == 3), s.lo + (d == 4) - (d == 5)) >= 0;
      if (!walls) continue;
      hole = BlockHole::find(m, s, way);
      if (!hole.none()) return;
    }
  }
  // Whatever is under the cross, or the box, comes into his hand. Returns why not, or nullptr.
  const char *grab(vec3 at) {
    const CellMap &m = cellMap();
    MapStep s;
    if (now().type == 0) {
      if (!over.kind) return "Point to something that is made of blocks.";
      if (over.large) return "That is too large. Take a part of it with a box.";
      s.p = {{overAt.x, overAt.z}}, s.id = std::max(0, (int)lroundf((overAt.y - m.Y0) * 2));
    } else
      s = MapStep::blocks(MapStep::ADD, region(at));
    s.what = MapStep::COPY, s.type = 0;
    BlockPart t;
    BlockPart::Origin o{0, 0, 0};
    if (now().type) s.p.resize(8);  // as many as it will have, so that it is a region
    if (const char *no = MapRoom::source(m, s, t, o)) return no;
    if (now().type) s.p.resize(3);
    hand.from = s, hand.at = o, hand.kept = -1, set = false;
    hand.hold(std::move(t));
    return nullptr;
  }
  const char *holdKept(int i) {
    const int n = (int)partFiles.all.size();
    if (!n) return hand.drop(), "Nothing is kept yet. ; keeps what is in your hand.";
    hand.kept = ((i % n) + n) % n;
    hand.hold(partFiles.all[(size_t)hand.kept].part);
    return nullptr;
  }

  // What the cross points to: a block, or else the ground. add: where a new one goes, on that side of it.
  struct Target {
    bool on = false, block = false;
    Blocks::Spot hit, add;
    int axis = 1, side = 1;  // which way that side looks: 0 x, 1 up or down, 2 z; and to which end of it
    float face = 0;          // where that side is, in metres
    int m = -1;              // the material of the block
  } target;
  vec3 from, way{1, 0, 0};  // where he looks from, and how
  // Follows the look from cell to cell, so that it meets the blocks as they are in the map: walls in the picture are smoother, and come a moment later.
  Target seek(bool hit, vec3 at) const {
    const CellMap &m = cellMap();
    const int tall = half ? 1 : 2;
    Target o;
    if (!hit) return o;
    const bool inside = len(at - from) < .1f;  // his eye is in the box of an awning or a tree, which is no reason to see nothing
    const float far = inside ? 60 : len(at - from) + 2;
    int i = m.cx(from.x), j = m.cz(from.z), axis = 1, side = 1;
    for (float t = 0; t < far;) {
      auto edge = [&](float p, float d, int c) { return fabsf(d) < 1e-6f ? 1e9f : ((float)(c + (d > 0)) - p) / d; };
      const float tx = edge(from.x - m.X0, way.x, i), tz = edge(from.z - m.Z0, way.z, j), end = std::min({tx, tz, far});
      const float y0 = (from.y + way.y * t - m.Y0) * 2, y1 = (from.y + way.y * end - m.Y0) * 2;
      if (!m.outsideAt(i, j)) {
        float best = 1e9f;
        const CellMap::Run *run = nullptr;
        for (const CellMap::Columns *c : {&m.stand, &m.thin})
          for (uint32_t n = c->first[j * m.GX + i]; n < c->first[j * m.GX + i + 1]; n++) {
            const CellMap::Run &r = c->run[n];
            float k = 1e9f;
            int a = axis, s = side;
            if (y0 >= r.a && y0 < r.b) k = t > 0 ? t : 1e9f;  // through the side. Not the one that he is in himself
            else if (y0 >= r.b && y1 < r.b) k = ((r.b * .5f + m.Y0) - from.y) / way.y, a = 1, s = 1;
            else if (y0 < r.a && y1 >= r.a) k = ((r.a * .5f + m.Y0) - from.y) / way.y, a = 1, s = -1;
            if (k < best) best = k, run = &r, o.axis = a, o.side = s;
          }
        const vec3 p = from + way * best;
        if (run && p.y < m.level(p.x, p.z, p.y) - .05f) return inside ? Target() : ground(at);  // the ground came first
        if (run) {
          o.on = o.block = true, o.m = run->m;
          int h = o.axis != 1 ? (int)floorf((p.y - m.Y0) * 2) : o.side > 0 ? run->b - 1 : run->a;
          h = std::max((int)run->a, std::min(run->b - 1, h));
          o.hit = {i, j, run->a + (h - run->a) / tall * tall};
          if (o.axis == 1 && o.side > 0) o.hit.lo = std::max((int)run->a, run->b - tall);
          o.add = {i + (o.axis == 0) * o.side, j + (o.axis == 2) * o.side, o.axis != 1 ? o.hit.lo : o.side > 0 ? (int)run->b : run->a - tall};
          o.face = o.axis == 0 ? (float)(m.X0 + i + (o.side > 0)) : o.axis == 2 ? (float)(m.Z0 + j + (o.side > 0)) : m.Y0 + (o.side > 0 ? run->b : run->a) * .5f;
          return o;
        }
      }
      t = end;
      if (end == far) break;
      if (tx <= tz) i += way.x > 0 ? 1 : -1, axis = 0, side = way.x > 0 ? -1 : 1;
      else j += way.z > 0 ? 1 : -1, axis = 2, side = way.z > 0 ? -1 : 1;
    }
    return inside ? o : ground(at);
  }
  // On the ground, or in front of something that is not made of blocks.
  Target ground(vec3 at) const {
    const CellMap &m = cellMap();
    const vec3 q = at - way * .05f;
    Target o;
    const bool land = at.y < m.level(at.x, at.z, at.y) + .3f;
    o.on = !m.outsideAt(m.cx(q.x), m.cz(q.z));
    o.add = o.hit = {m.cx(q.x), m.cz(q.z), (int)floorf(((land ? at.y : q.y) - m.Y0) * 2 + .02f)};
    o.face = at.y;
    return o;
  }
  // One pull: it goes on in the plane where he began, so that a wall can be drawn.
  struct Pull {
    bool on = false, erase = false, paint = false;
    Target begin;
    int tall = 2;
    vec2 last{0, 0};                 // in the plane, in blocks
    std::vector<Blocks::Spot> all;   // so far
    std::vector<Blocks::Spot> next;  // not sent yet
    float t = 0;
  } pullOf;
  static vec2 across(const Target &b, vec3 p) {  // where that is in the plane, in cells and half metres from the corner of the map
    const CellMap &m = cellMap();
    const float u = p.x - m.X0, v = p.z - m.Z0, h = (p.y - m.Y0) * 2;
    return b.axis == 0 ? vec2{v, h} : b.axis == 2 ? vec2{u, h} : vec2{u, v};
  }
  Blocks::Spot spotAt(vec2 q) const {
    const Target &b = pullOf.begin;
    const Blocks::Spot &s = pullOf.erase || pullOf.paint ? b.hit : b.add;
    if (b.axis == 1) return {(int)floorf(q.x), (int)floorf(q.y), s.lo};
    const int lo = s.lo + pullOf.tall * (int)floorf((q.y - s.lo) / pullOf.tall);
    return b.axis == 0 ? Blocks::Spot{s.i, (int)floorf(q.x), lo} : Blocks::Spot{(int)floorf(q.x), s.j, lo};
  }
  Blocks::Job jobOf(std::vector<Blocks::Spot> v, bool erase) const {
    Blocks::Job t;
    t.work = paints() ? Blocks::Job::TINT : erase ? Blocks::Job::RUB : Blocks::Job::ADD, t.to = stuff, t.tall = pullOf.on ? pullOf.tall : half ? 1 : 2, t.spot = std::move(v);
    return t;
  }
  // Once per picture. add, erase: that button is down. Returns why nothing can be done where he began, or nullptr.
  template <class F>
  const char *lay(bool add, bool erase, float dt, F &&ask) {
    const char *no = nullptr;
    Pull &p = pullOf;
    const Shaping k(const_cast<CellMap &>(cellMap()));
    auto put = [&](const Blocks::Spot &s) {
      if (p.all.size() >= 4000 || std::find(p.all.begin(), p.all.end(), s) != p.all.end()) return;
      p.all.push_back(s);
      if (const char *why = Blocks::plan(k, jobOf({s}, p.erase)).no) {
        if (p.all.size() == 1) no = why;
      } else
        p.next.push_back(s);
    };
    if (!p.on && !add && !erase) return p.t = 0, nullptr;
    if (!p.on && p.t < 0) return nullptr;  // he has begun where nothing can be done, and still holds the button
    if (!p.on) {
      const bool there = erase || paints();  // it is about the block at the cross, and not the place beside it
      if (!target.on || (there && !target.block)) return p.t = -1, there ? "the cross points to no block" : "the cross points to nothing";
      p = Pull();
      p.on = true, p.erase = erase, p.paint = paints(), p.begin = target, p.tall = half ? 1 : 2, pull++;
      p.last = across(target, from + way * planeAt());
      if (const Blocks::Spot s = spotAt(p.last), b = there ? target.hit : target.add; !(s == b)) p.last = across(target, middle(b));
      put(there ? target.hit : target.add);
    } else if (const float t = planeAt(); (p.erase ? erase : add) && t > 0 && t < 200) {
      const vec2 q = across(p.begin, from + way * t);
      const int n = (int)ceilf(std::max(fabsf(q.x - p.last.x), fabsf(q.y - p.last.y)) * 2);
      for (int i = 1; i <= n && n < 400; i++) put(spotAt(p.last + (q - p.last) * ((float)i / n)));
      p.last = q;
    }
    const bool over = !(p.erase ? erase : add);
    p.t -= dt;
    if (!p.next.empty() && (over || p.t <= 0 || p.next.size() >= (size_t)MapStep::SPOTS)) {
      for (size_t i = 0; i < p.next.size(); i += MapStep::SPOTS)
        ask(MapStep::blocks(p.paint ? MapStep::TINT : p.erase ? MapStep::RUB : MapStep::ADD,
                            {p.next.begin() + (long)i, p.next.begin() + (long)std::min(p.next.size(), i + MapStep::SPOTS)}, p.tall == 1, pull, stuff));
      p.next.clear(), p.t = SEND;
    }
    if (over) p = Pull();
    if (no) p = Pull(), p.t = -1;
    return no;
  }
  float planeAt() const {  // how far that plane is, the way he looks
    const Target &b = pullOf.on ? pullOf.begin : target;
    const float d = b.axis == 0 ? way.x : b.axis == 1 ? way.y : way.z, o = b.axis == 0 ? from.x : b.axis == 1 ? from.y : from.z;
    return fabsf(d) < 1e-4f ? -1 : (b.face - o) / d;
  }
  vec3 middle(const Blocks::Spot &s) const {
    const CellMap &m = cellMap();
    return {m.X0 + s.i + .5f, m.Y0 + s.lo * .5f + (half ? .25f : .5f), m.Z0 + s.j + .5f};
  }
  const char *pick() {  // the material under the cross
    if (!target.block) return "Point to a block that has the material.";
    if (target.m <= MM_CORE) return "That is only the filling of the walls.";
    return stuff = target.m, nullptr;
  }
  void nextStuff(int d) { stuff = 1 + (stuff - 1 + d + MM_COUNT - 1) % (MM_COUNT - 1); }
  // One material for another, everywhere: the first click only asks.
  int swapping = 0;     // the material that is to go, or 0
  size_t swapN = 0;     // how many blocks that is, half a metre high each
  int swapAt = -1;      // counted for this version of the map
  void count() {
    if (!swapping || swapAt == mapRoom.version) return;
    const CellMap &m = cellMap();
    swapAt = mapRoom.version, swapN = 0;
    for (const CellMap::Columns *c : {&m.stand, &m.thin})
      for (size_t k = 0; k + 1 < c->first.size(); k++)
        for (uint32_t n = c->first[k]; n < c->first[k + 1]; n++)
          if (c->run[n].m == swapping && !m.outsideAt((int)(k % (size_t)m.GX), (int)(k / (size_t)m.GX))) swapN += (size_t)(c->run[n].b - c->run[n].a);
  }
  // What the box would do, worked out again only when it or the map has changed.
  struct Tally {
    size_t blocks = 0;
    const char *no = nullptr, *spared = nullptr;
  };
  mutable Tally tally_;
  mutable MapStep tallyOf;
  mutable int tallyAt = -1;
  const Tally &tally(vec3 at) const {
    const MapStep s = MapStep::blocks(paints() ? MapStep::TINT : MapStep::ADD, region(at), stuff);
    auto same = [](vec2 a, vec2 b) { return a.x == b.x && a.y == b.y; };
    if (tallyAt == mapRoom.version && s.what == tallyOf.what && s.id == tallyOf.id && s.type == tallyOf.type && std::equal(s.p.begin(), s.p.end(), tallyOf.p.begin(), tallyOf.p.end(), same)) return tally_;
    tallyAt = mapRoom.version, tallyOf = s;
    const Blocks::Plan p = Blocks::plan(Shaping(const_cast<CellMap &>(cellMap())), s.job());
    return tally_ = {p.blocks, p.no, p.spared};
  }

  // ---- the keys. ask: sends a step off ----
  void choose(int i) {
    if (i == tool && now().kind == GROUND) return (void)(now().type && !land_.on && land_.holdKept(land_.kept));
    if (i == tool) return (void)(now().kind == PART && now().type == 3 && !hand.on && holdKept(hand.kept));
    const int had = now().kind;
    tool = i;
    if (family(had) != family(now().kind)) turned = false;
    rowOn = false;
    if (roads() && had != LINE) locked = false;  // a height for the land is none for a road, which would become a bridge unasked
    pulling = false;
    if (!boxy()) set = false;
    if (now().kind == DYE) stuff = now().type;
    pullOf = Pull(), swapping = 0;
    hand.drop(), land_.drop();
    if (now().kind == GROUND && now().type) landFiles.look(), land_.holdKept(0);
    loose.begin(from), hole = BlockHole(), holeAt = -1;
    if (now().kind == PART && now().type == 3) partFiles.look(), holdKept(0);
    if (now().kind != had || had != LINE || now().type < 0) p.clear();  // another width for the same road
  }
  void shape(int which, float d) {  // 0: wider, 1: stronger
    if (which == 0) R = clampf(R * (1 + .08f * d), Stroke::LEAST, Stroke::MOST);
    if (which == 1 && pours()) return void(deep = clampf(deep * (1 + .1f * d), Stroke::SHALLOW, Stroke::DEEP));
    if (which == 1) power = clampf(power * (1 + .1f * d), .25f, 40);
  }
  // The height that counts at the moment: the locked one, the one that LEVEL is spreading, or that of the ground.
  float height(vec3 at) const { return toLock() ? lock : molds() || bores() ? pulling && now().type == Stroke::LEVEL ? level : end(at).y : pours()
      ? top(at).y : pulling && now().type == Stroke::LEVEL && now().kind == BRUSH ? level : land(at).y; }
  void hold(vec3 at) {  // the same key locks it and lets it go
    if (!locked) lock = roads() ? clampf(Shaping::grain(at.y), -20, 200) : height(at);  // of a road also that of a shape or a roof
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
    if (now().kind > PAINT || slope() || molds()) return;
    if (down && !pulling && hit) pulling = true, pull++, level = land(at).y, dabT = 0, sendT = SEND, dabs = MapStep();
    if (pulling && down && hit)
      for (dabT -= dt; dabT <= 0; dabT += PACE) {
        Stroke s;
        s.tool = edges() ? (int)Stroke::BLEND : puddles() ? (int)Stroke::PUDDLE : now().kind == PAINT ? (int)Stroke::PAINT : now().type;
        s.cover = edges() ? wiping ? (int)BL_ANGULAR : now().type - EDGES : now().kind == PAINT && !puddles() ? now().type : (int)MC_GRASS;
        s.p = land(at), s.q = s.p, s.R = R, s.walks = walks;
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
    if (roads() && locked && !aloft(at_)) return "Look down to that height.";
    const vec3 at = bores() || (molds() && slope()) ? end(at_) : roads() && locked ? at_ : land(at_);
    MapStep s;
    if (earthy()) {
      if (now().kind == SWAP && !swapping) {
        if (!groundAt(at)) return "Point to grass, earth, paving or stone.";
        if (groundAt(at) == cover()) return "It is that ground already. [ and ] choose another.";
        return swapping = groundAt(at), nullptr;
      }
      if (const char *no = bed(at_).no; no && now().kind == HOLE) return "There is no pit under the cross.";
      ask(MapStep::earth(job(at_))), set = false, swapping = 0;
      return nullptr;
    }
    if (now().kind == BLOCK) {
      s.what = MapStep::FILL, s.type = now().type, s.id = seed, s.p = {{at.x, at.z}};
      ask(s);
    } else if (now().kind == CUT) {
      ask(MapStep::cut(region(at_)));
      set = false;
    } else if (now().kind == ADD || now().kind == TINT) {
      ask(MapStep::blocks(paints() ? MapStep::TINT : MapStep::ADD, region(at_), stuff));
      set = false;
    } else if (now().kind == FLOAT) {
      if (!target.block || !loose.point(target.hit)) return "Nothing that hangs in the air is there. J and L go from one to the next.";
    } else if (now().kind == HOLE) {
      if (hole.none()) return "There is no hole under the cross that is closed on all sides and small enough.";
      pull++;
      for (size_t i = 0; i < hole.spot.size(); i += MapStep::SPOTS)
        ask(MapStep::blocks(MapStep::ADD, {hole.spot.begin() + (long)i, hole.spot.begin() + (long)std::min(hole.spot.size(), i + MapStep::SPOTS)}, true, pull, hole.m));
    } else if (now().kind == PART) {
      return now().type == 3 ? holdKept(hand.kept) : grab(at_);
    } else if (now().kind == SWAP) {
      if (swapping) return ask(MapStep::swap(swapping, stuff)), swapping = 0, nullptr;
      if (!target.block) return "Point to a block that has the old material.";
      if (target.m <= MM_CORE) return "That is only the filling of the walls.";
      if (target.m == stuff) return "It has that material already. [ and ] choose another.";
      swapping = target.m, swapAt = -1, count();
    } else if (now().kind == DYE) {
      if (over.kind != Structure::BLOCKS) return over.kind ? "This is a house, not blocks. X takes it away." : "Point to something that came with the map.";
      s.what = MapStep::DYE, s.type = now().type, s.id = std::max(0, (int)lroundf((overAt.y - cellMap().Y0) * 2)), s.p = {{overAt.x, overAt.z}};
      ask(s);
    } else if (line()) {
      if (!p.empty() && len(flat(p.back() - at)) < 3) return finish(ask);  // twice at the same place
      if (p.size() >= (size_t)MapStep::POINTS) return "It has as many points as a road can have. F builds it.";
      fixed.resize(p.size()), fixed.push_back(roads() && locked);
      p.push_back(at);
      if ((slope() || bores()) && p.size() == 2) return finish(ask);
    }
    return nullptr;
  }
  // The street that came with the map, and is to be one of those drawn here. Or -1.
  int city(bool hit, vec3 at) const { return now().kind == LINE && now().type >= 0 && p.empty() && hit && !over.kind ? Adopt::at(cellMap(), at) : -1; }
  template <class F>
  const char *finish(F &&ask) {
    if (!line()) return nullptr;
    if (p.size() < 2) return "It needs two points or more.";
    MapStep s;
    if (bores()) {
      if (const char *no = boring(p[1]).no) return p.pop_back(), no;
      s = bore(p[0], p[1]);
    } else if (slope()) {
      Stroke q;
      q.tool = Stroke::RAMP, q.p = p[0], q.q = p[1], q.R = R, q.amount = 1, q.walks = walks;
      if (!Shaping::sane(q)) return p.pop_back(), "That slope is too long or too short.";
      if (molds()) s = MapStep::mould(q, stuff, ++pull);
      else s.what = MapStep::STROKES, s.id = ++pull, s.dab = {q};
    } else if (rises()) {
      if (p.size() > (size_t)MapStep::POINTS / 2) return "A road with heights of its own can have 30 points. RMB takes one back.";
      s = MapStep::high(now().type, p, {fixed.begin(), fixed.begin() + (long)p.size()});
    } else {
      s.what = now().type < 0 ? MapStep::PATH : MapStep::ROAD, s.type = std::max(0, now().type);
      for (vec3 q : p) s.p.push_back({q.x, q.z});
    }
    ask(s);  // the points stay until it is built, so that he can move the one that was wrong
    return nullptr;
  }
  // ---- a road with heights of its own ----
  bool set_(size_t i) const { return i < p.size() && i < fixed.size() && fixed[i]; }
  bool rises() const {
    bool any = false;
    for (size_t i = 0; i < p.size(); i++) any |= set_(i);
    return any && roads();
  }
  // Where the cross meets the locked height, and not the ground far below it.
  bool aloft(vec3 &at) const {
    const float k = fabsf(way.y) < 1e-4f ? -1 : (lock - from.y) / way.y;
    if (!(k > 0 && k < 200)) return false;
    return at = from + way * k, true;
  }
  // The points so far and the one under the cross, as high as the road will be there. An end takes the height of the road that it joins.
  struct Way {
    std::vector<vec3> p;
    std::vector<uint8_t> set;
  };
  Way route(bool hit, vec3 at) const {
    Way o;
    for (size_t i = 0; i < p.size(); i++) o.p.push_back(p[i]), o.set.push_back(set_(i));
    if (roads() && locked) hit = aloft(at);
    if (bores() || molds()) at = end(at);
    if (hit && (p.empty() || len(flat(p.back() - at)) >= 3)) o.p.push_back(at), o.set.push_back(roads() && locked);
    if (!roads()) return o;
    const Shaping k(const_cast<CellMap &>(cellMap()));
    for (size_t i : {(size_t)0, o.p.size() - 1}) {
      if (i >= o.p.size() || (i && o.p.size() < 2)) continue;
      vec3 &q = o.p[i];
      const float y = q.y;
      if (const int n = k.nodeAt({q.x, q.z}, 14, &y); n >= 0) q.y = cellMap().node[(size_t)CellMap::find(cellMap().node, n)].y;
      else if (const Shaping::On r = k.nearest({q.x, q.z}, 13, &y); r.road >= 0) q.y = r.p.y;
    }
    return o;
  }
  // How steep the piece before point i is, 1 for 100%; 0 where the road follows the land. The bends are not in it, so the map may still refuse a close one.
  static float steep(const Way &w, size_t i) {
    if (!i || i >= w.p.size() || (!w.set[i] && !w.set[i - 1])) return 0;
    float L = 0;
    for (size_t k = 1; k < w.p.size(); k++) L += len(flat(w.p[k] - w.p[k - 1]));
    const float level = std::min(14.f, L * .25f), run = len(flat(w.p[i] - w.p[i - 1])) - (i == 1 ? level : 0) - (i + 1 == w.p.size() ? level : 0);
    return fabsf(w.p[i].y - w.p[i - 1].y) / std::max(run, .1f);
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
    if (earthy() || molds() || edges()) return false;
    if (now().kind == ADD) return s = MapStep::blocks(MapStep::RUB, region(at)), boxy();  // the same brush, the other way round
    if (paints() || repairs() || now().kind == GROUND) return false;
    s.p = {{at.x, at.z}};
    if (over.kind && !(now().kind == BLOCK && ownHouse())) {  // a wall under the cross comes first, whatever the tool
      s.what = MapStep::TAKE, s.p = {{overAt.x, overAt.z}}, s.id = std::max(0, (int)lroundf((overAt.y - m.Y0) * 2));
      return !over.large;
    }
    if (now().kind == BLOCK) return s.what = MapStep::CLEAR, true;
    if (now().kind <= PAINT && !puddles() && wet(at)) return s.what = MapStep::DRAIN, true;
    if (now().kind != LINE) return false;
    if (now().type < 0) return s.what = MapStep::RUB_PATH, k.pathAt(s.p[0], 3) < m.place.trail.size();
    const Shaping::On o = k.nearest(s.p[0], 14, &at.y);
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
  void look(bool hit, vec3 at, vec3 d, vec3 eye) {
    const CellMap &m = cellMap();
    from = eye, way = d;
    target = (single() && !earthy()) || molds() || ((stuffed() || repairs()) && hit) ? seek(hit, at) : Target();
    if (now().kind == FLOAT) loose.look();
    if (now().kind == HOLE && !earthy()) seekHole(hit, at);
    if (earthy() || molds() || bores()) return over = Structure(), edge.clear(), overV = -1, void();
    if (repairs() && (now().kind != PART || now().type || hand.on)) return over = Structure(), edge.clear(), overV = -1, void();
    if (stuffed() || now().kind == DECK || now().kind == GROUND) return over = Structure(), edge.clear(), overV = -1, void();  // it is about blocks, not about what they belong to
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
    if (now().kind > PAINT || slope() || molds() || edges()) return nullptr;
    const CellMap &m = cellMap();
    if (over.kind == Structure::BLOCKS) return "The brush leaves structures as they are. X takes this one away.";
    const int i = m.cx(at.x), j = m.cz(at.z), c = m.on(i, j) ? (m.under.empty() ? m.flag : m.under)[(size_t)j * m.GX + i] & 15 : (int)MC_GRASS;
    if (puddles()) return c == MC_WET ? "There is water already." : nullptr;
    if (pours() && Shaping(const_cast<CellMap &>(m)).needed(at.x, at.z)) return "There has to be land beside a place that every map needs.";
    if (c == MC_WALK && !walks) return "The brush leaves footways as they are. V unlocks them.";
    if (c == MC_ROAD || c == MC_TRACK) return "The brush leaves the streets of this city as they are.";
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
    if (const int i = CellMap::find(cellMap().road, city(hit, at)); i >= 0) {
      const MapRoad &r = cellMap().road[(size_t)i];
      for (size_t k = 1; k < r.p.size(); k++)
        for (float s : {-r.hw, r.hw}) along(r.p[k - 1], r.p[k], s, true);
    }
    if (line()) {
      const Way w = route(hit, at);
      const std::vector<vec3> &q = w.p;
      const float hw = bores() ? clampf(R, Tunnel::LEAST, Tunnel::MOST) : slope() ? R : now().type < 0 ? 1.5f : ROAD_TYPES[now().type].hw;
      for (size_t i = 1; i < q.size(); i++) {
        if (w.set[i] || w.set[i - 1] || bores() || (molds() && slope())) {  // evenly from one to the other, whatever lies below
          const vec3 d = norm(flat(q[i] - q[i - 1])), r = vec3{-d.z, 0, d.x} * hw;
          f(q[i - 1] + r, q[i] + r, false), f(q[i - 1] - r, q[i] - r, false), f(q[i - 1], q[i], true);
          continue;
        }
        along(q[i - 1], q[i], 0, true);
        along(q[i - 1], q[i], hw, false), along(q[i - 1], q[i], -hw, false);
      }
      for (const vec3 &c : q) f(c, c + vec3{0, 2.5f, 0}, false);
      for (size_t i = 0; i < q.size(); i++)
        if (w.set[i]) f({q[i].x, cellMap().land(q[i].x, q[i].z), q[i].z}, q[i], true);  // how far above the ground it is
      return;
    }
    if (single() && earthy()) {
      const CellMap &m = cellMap();
      auto cell = [&](vec2 q) {
        const float g = .5f, y = height({q.x, at.y, q.y}) + .08f;
        const vec3 a{q.x - g, y, q.y - g}, b{q.x + g, y, q.y - g}, c{q.x + g, y, q.y + g}, d{q.x - g, y, q.y + g};
        f(a, b, false), f(b, c, false), f(c, d, false), f(d, a, false);
      };
      for (size_t i = row.size() > 60 ? row.size() - 60 : 0; rowOn && i < row.size(); i++) cell(row[i]);
      if (hit && !rowOn) cell({m.X0 + m.cx(at.x) + .5f, m.Z0 + m.cz(at.z) + .5f});
      return;
    }
    if (earthy() && now().kind == HOLE) {  // the cells at its edge, as high as it will be
      if (!hit || bed(at).no) return;
      const CellMap &m = cellMap();
      const Earth::Plan &q = bed(at);
      std::set<std::pair<int, int>> in;
      for (const Earth::Cell &c : q.cells) in.insert({c.i, c.j});
      for (const auto &c : in) {
        const float x = (float)m.X0 + c.first, z = (float)m.Z0 + c.second, y = q.up + .05f;
        if (!in.count({c.first, c.second - 1})) f({x, y, z}, {x + 1, y, z}, false);
        if (!in.count({c.first, c.second + 1})) f({x, y, z + 1}, {x + 1, y, z + 1}, false);
        if (!in.count({c.first - 1, c.second})) f({x, y, z}, {x, y, z + 1}, false);
        if (!in.count({c.first + 1, c.second})) f({x + 1, y, z}, {x + 1, y, z + 1}, false);
      }
      return;
    }
    if (single()) {
      auto cube = [&](const Blocks::Spot &s, int tall, bool faint) {
        const float g = .02f;
        const vec3 a{cellMap().X0 + s.i - g, cellMap().Y0 + s.lo * .5f - g, cellMap().Z0 + s.j - g}, b = a + vec3{1 + 2 * g, tall * .5f + 2 * g, 1 + 2 * g};
        for (int i = 0; i < 4; i++) {
          const float x = i & 1 ? b.x : a.x, z = i & 2 ? b.z : a.z, y = i & 1 ? b.y : a.y;
          f({x, a.y, z}, {x, b.y, z}, faint), f({a.x, y, z}, {b.x, y, z}, faint);
          f({i & 2 ? b.x : a.x, y, a.z}, {i & 2 ? b.x : a.x, y, b.z}, faint);
        }
      };
      if (pullOf.on)
        for (size_t i = pullOf.all.size() > 60 ? pullOf.all.size() - 60 : 0; i < pullOf.all.size(); i++) cube(pullOf.all[i], pullOf.tall, false);
      else if (target.on) {
        if (!paints()) cube(target.add, half ? 1 : 2, false);
        if (target.block) cube(target.hit, half ? 1 : 2, !paints());  // what X would take, or what is painted
      }
      return;
    }
    if (now().kind == GROUND) {
      if (land_.on && (hit || land_.set)) land_.lines(land_.place(at), f);
      if (!land_.on && hit && !now().type) land_.frame(at, f);
      return;
    }
    if (hand.on) {
      if (hit || hand.set) hand.lines(put(at), f);
      return;
    }
    auto cells = [&](int i0, int j0, int a, int i1, int j1, int b, bool faint) {  // a box round them
      const CellMap &m = cellMap();
      const float g = .04f;
      const vec3 p{m.X0 + i0 - g, m.Y0 + a * .5f - g, m.Z0 + j0 - g}, q{m.X0 + i1 + 1 + g, m.Y0 + b * .5f + g, m.Z0 + j1 + 1 + g};
      for (int i = 0; i < 4; i++) {
        const float x = i & 1 ? q.x : p.x, z = i & 2 ? q.z : p.z, y = i & 1 ? q.y : p.y;
        f({x, p.y, z}, {x, q.y, z}, faint), f({p.x, y, z}, {q.x, y, z}, faint), f({i & 2 ? q.x : p.x, y, p.z}, {i & 2 ? q.x : p.x, y, q.z}, faint);
      }
    };
    if (now().kind == FLOAT) {
      for (const LooseBlocks &q : loose.all)
        if (const bool mine = &q == loose.it(); mine || len2(q.at - from) < 120 * 120) cells(q.r.i0, q.r.j0, q.a, q.r.i1, q.r.j1, q.b, !mine);
      return;
    }
    if (now().kind == HOLE)
      for (const Blocks::Spot &q : hole.spot) cells(q.i, q.j, q.lo, q.i, q.j, q.lo + 1, false);
    if (boxy() && (hit || set)) {
      const Blocks::Region q = region(at);
      const Earth::Job t = earthy() ? job(at) : Earth::Job();
      const float y0 = earthy() ? t.lo : cellMap().Y0 + q.lo * .5f, y1 = earthy() ? t.hi : cellMap().Y0 + q.hi * .5f;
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
    if (!hit || now().kind == DYE || now().kind >= CUT) return;
    if (now().kind == BLOCK) {
      block(at);
      for (const auto &q : rim) f(q.first, q.second, false);
      return;
    }
    const int n = 48;
    for (int i = 0; i < n; i++) {
      vec3 a = at + yawDir(TAU * i / n) * R, b = at + yawDir(TAU * (i + 1) / n) * R;
      if (!molds()) a = top(a), b = top(b);  // on blocks it lies as high as the cross
      a += up, b += up;
      f(a, b, false);
    }
    if (toLock() || (now().type == Stroke::LEVEL && pulling && now().kind == BRUSH)) f({at.x, height(at), at.z}, at + vec3{0, .1f, 0}, true);
    for (int i = 0; i < n && toLock(); i++) {  // where the ground will be
      const vec3 a = at + yawDir(TAU * i / n) * R, b = at + yawDir(TAU * (i + 1) / n) * R;
      f({a.x, lock, a.z}, {b.x, lock, b.z}, true);
    }
  }
};
