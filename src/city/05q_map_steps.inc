// ============================================================================
//  4q. STEPS THAT CHANGE A MAP
//      MapStep is one change of a map as data: what the editor asks for, what
//      travels between players, and what a script can write down. MapEdit does
//      it, and keeps what is needed to take it back. Neither knows the game:
//      what that has to do about a change, such as to lift whoever stands
//      there, is in 21b_map_room.inc. tools/mapedit.cpp uses it without a game.
//
//      The same steps in the same order give the same map on every computer.
// ============================================================================
struct MapStep {
  // TAKE: a Structure goes. CUT: what is in a Blocks::Region, see region(). DYE: another material (type) for the Blocks::Patch there. DRAIN: the water there goes,
  // all of one surface. SURFACE: it stands at another height, which is in id. From BACK on they are the host's: no guest can ask for them, see Building::decide.
  // FORGET: nobody can take back anything any more. LAID: layOut(). DROP: his last step (id: of those he has taken back) can no longer be taken back, and is
  // forgotten
  // ADD: blocks of a material (type) where there is air. RUB: they go. TINT: they get that material. SWAP: all of one material (id) on the map do. The others either in a Blocks::Region or at some spots, see job().
  // COPY, MOVE: a BlockPart of the map, to another place. GIVE: a piece of one that comes from a file, for that seat; PUT: it is put down. LOOSE: what
  // hangs in the air at that place goes. TREE: a tree of the map, see tree(). HOUSE: one house, see home().
  // ADOPT: street id, which came with the map, is one of those drawn here from now on. DECK: of a bridge, see deck(). HIGH_ROAD: with heights, see high().
  // LAY: a LandPart that was given before is put down, see lay(). TUNNEL: a way through a hill, see tunnel(). EARTH: a tool for blocks on land, see earth().
  // MOULD: a brush for land on blocks, see mould().
  enum What { STROKES, ROAD, RUB_ROAD, PATH, RUB_PATH, FILL, CLEAR, TAKE, CUT, DYE, DRAIN, SURFACE, ADD, RUB, TINT, SWAP,
              COPY, MOVE, GIVE, PUT, LOOSE, TREE, HOUSE, ADOPT, DECK, HIGH_ROAD, LAY, TUNNEL, EARTH, MOULD, BACK, AGAIN, FORGET, LAID, DROP, WHATS };
  static const int DABS = 40, POINTS = 60, SPOTS = 64, BYTES = 24000;
  int what = STROKES, id = 0, type = 0;  // id: STROKES that belong together, and are taken back together; which road goes; chance for the houses;
                                         // TAKE, DYE: how high the point is, in half metres above CellMap::Y0; CUT: from where to where, 10 bits each
  std::vector<Stroke> dab;
  std::vector<vec2> p;
  std::vector<Blocks::Spot> spot;
  std::string bytes;  // GIVE; type says what it is a piece of: 0 a BlockPart, 1 a LandPart
  Homes::Look look;  // HOUSE
  // A CUT: p has its middle, half its size, and its direction. type: 1 if it is round.
  static MapStep cut(const Blocks::Region &q) {
    MapStep s;
    s.what = CUT, s.type = q.round, s.id = std::max(0, std::min(1023, q.lo)) | std::max(0, std::min(1023, q.hi)) << 10;
    s.p = {q.at, q.half, {q.yaw, 0}};
    return s;
  }
  Blocks::Region region() const {
    Blocks::Region q;
    if ((what != CUT && what != ADD && what != RUB && what != TINT && !carries()) || p.size() != (carries() ? 8 : 3)) return q;
    q.round = what == CUT ? type == 1 : id >> 20 & 1, q.at = p[0], q.half = p[1], q.yaw = p[2].x, q.lo = id & 1023, q.hi = id >> 10 & 1023;
    return q;
  }
  // ADD, RUB and TINT: p as for a CUT, and in id also whether it is round. Or the spots; then id says in its last bit whether they are half a metre high and not a
  // whole one, and in the others which pull of the brush they belong to: what one pull has done is taken back together.
  static MapStep blocks(int what, const Blocks::Region &q, int material = 0) {
    MapStep s = cut(q);
    s.what = what, s.type = material, s.id |= (int)q.round << 20;
    return s;
  }
  static MapStep blocks(int what, std::vector<Blocks::Spot> v, bool half, int pull, int material = 0) {
    MapStep s;
    s.what = what, s.type = material, s.id = (pull & 0xffffff) << 1 | (int)half, s.spot = std::move(v);
    return s;
  }
  static MapStep swap(int from, int to) {
    MapStep s;
    s.what = SWAP, s.id = from, s.type = to;
    return s;
  }
  // COPY and MOVE: p begins with a region as above, or with a point of the structure, whose height is in id. Then comes the sum of the part, so that nothing else
  // is taken when somebody has changed it meanwhile, and where it is to come. PUT: only that, and the sum in id. All of them are whole numbers.
  bool carries() const { return what == COPY || what == MOVE; }
  void put(int sum, const BlockPart::Put &q) {
    if (carries()) p.push_back({(float)(sum & 2047), (float)(sum >> 11)});
    else id = sum;
    p.push_back({(float)q.x, (float)q.z}), p.push_back({(float)q.lo, (float)(q.turn | q.mirror << 2 | q.pieces << 3)});
    p.push_back({(float)q.times, (float)q.dy}), p.push_back({(float)q.dx, (float)q.dz});
  }
  bool putting(int &sum, BlockPart::Put &q) const {  // false: it makes no sense
    const size_t n = p.size();
    if (carries() ? n != 8 && n != 6 : what != PUT || n != 4) return false;
    for (size_t i = n - (carries() ? 5 : 4); i < n; i++)
      if (!(fabsf(p[i].x) < 4000 && fabsf(p[i].y) < 4000) || p[i].x != floorf(p[i].x) || p[i].y != floorf(p[i].y)) return false;
    if (carries() && (p[n - 5].x < 0 || p[n - 5].y < 0)) return false;
    const vec2 *v = p.data() + n - 4;
    const int how = (int)v[1].y;
    if (how < 0 || how > 15) return false;
    q.x = (int)v[0].x, q.z = (int)v[0].y, q.lo = (int)v[1].x, q.turn = how & 3, q.mirror = how >> 2 & 1, q.pieces = how >> 3 & 1;
    q.times = (int)v[2].x, q.dy = (int)v[2].y, q.dx = (int)v[3].x, q.dz = (int)v[3].y;
    sum = carries() ? (int)v[-1].x | (int)v[-1].y << 11 : id;
    return true;
  }
  // The bytes of a part, in pieces that go into a message each. land: of a LandPart.
  static std::vector<MapStep> give(const std::string &zip, bool land = false) {
    const int n = (int)((zip.size() + BYTES - 1) / BYTES);
    std::vector<MapStep> o;
    for (int i = 0; i < n; i++) {
      MapStep q;
      q.what = GIVE, q.type = land, q.id = i | n << 10, q.bytes = zip.substr((size_t)i * BYTES, BYTES);
      o.push_back(std::move(q));
    }
    return o;
  }
  // LAY: the sum of the part is in id, how it is turned in type. In p are its place, how high its edge is to lie in metres, and Put::soft.
  static MapStep lay(int sum, const LandPart::Put &q) {
    MapStep s;
    s.what = LAY, s.id = sum, s.type = q.turn | q.mirror << 2 | q.cover << 3, s.p = {{(float)q.x, (float)q.z}, {q.y / 32.f, (float)q.soft}};
    return s;
  }
  bool laying(LandPart::Put &q) const {  // false: it makes no sense
    if (what != LAY || p.size() != 2 || type < 0 || type > 15) return false;
    const float v[4] = {p[0].x, p[0].y, p[1].x * 32, p[1].y};
    for (float k : v)
      if (!(fabsf(k) < 4000 * 32) || k != floorf(k)) return false;
    q.x = (int)v[0], q.z = (int)v[1], q.y = (int)v[2], q.soft = (int)v[3];
    q.turn = type & 3, q.mirror = type >> 2 & 1, q.cover = type >> 3 & 1;
    return true;
  }
  // p: the ends of its floor, their heights, half its width. type: the cover of the floor.
  static MapStep tunnel(vec3 a, vec3 b, float R, int cover) {
    MapStep s;
    s.what = TUNNEL, s.type = cover, s.p = {{a.x, a.z}, {b.x, b.z}, {a.y, b.y}, {R, 0}};
    return s;
  }
  Tunnel::Plan tunnel(const CellMap &m) const {
    if (what != TUNNEL || p.size() != 4) return Tunnel::plan(m, {1e9f, 0, 0}, {}, 0, 0);
    return Tunnel::plan(m, {p[0].x, p[2].x, p[0].y}, {p[1].x, p[2].y, p[1].y}, p[3].x, type);
  }
  // type: Earth::Work. id: the cover in its last 4 bits, the one that goes in the next 4, and above them, for CELLS, which pull of the brush it is. p: middle,
  // half the size, direction and whether it is round, and both heights; or a point; or, for CELLS, by how many metres, and then a point in each of them.
  static MapStep earth(const Earth::Job &t, int pull = 0) {
    MapStep s;
    s.what = EARTH, s.type = t.work, s.id = (t.cover & 15) | (t.from & 15) << 4 | (pull & 0xfffff) << 8;
    if (t.work <= Earth::PAINT) s.p = {t.q.at, t.q.half, {t.q.yaw, (float)t.q.round}, t.work == Earth::PAINT ? vec2{0, 0} : vec2{t.lo, t.hi}};
    else if (t.work == Earth::CELLS) s.p = {{t.lift, 0}}, s.p.insert(s.p.end(), t.cell.begin(), t.cell.end());
    else if (t.work != Earth::SWAP) s.p = {t.at};
    return s;
  }
  bool earthly(Earth::Job &t) const {  // false: it makes no sense
    if (what != EARTH || type < 0 || type >= Earth::WORKS) return false;
    const size_t n = p.size();
    if (type <= Earth::PAINT ? n != 4 : type == Earth::CELLS ? n < 2 : type == Earth::SWAP ? n != 0 : n != 1) return false;
    t.work = type, t.cover = id & 15, t.from = id >> 4 & 15;
    if (type <= Earth::PAINT) {
      if (p[2].y != 0 && p[2].y != 1) return false;
      t.q.at = p[0], t.q.half = p[1], t.q.yaw = p[2].x, t.q.round = p[2].y != 0, t.q.lo = 0, t.q.hi = 1, t.lo = p[3].x, t.hi = p[3].y;
    } else if (type == Earth::CELLS) t.lift = p[0].x, t.cell.assign(p.begin() + 1, p.end());
    else if (n) t.at = p[0];
    return true;
  }
  // One stroke with a brush for land, on blocks. type: the material where there is none to go on with; id: which pull of the brush it is.
  static MapStep mould(const Stroke &q, int material, int pull) {
    MapStep s;
    s.what = MOULD, s.type = material, s.id = pull, s.dab = {q};
    return s;
  }
  Blocks::Plan mould(const Shaping &k) const {
    if (what == MOULD && dab.size() == 1) return BlockStrokes::plan(k, dab[0], type);
    Blocks::Plan o;
    return o.no = "that is no stroke of a brush", o;
  }
  bool partly() const { return carries() || what == PUT || what == LOOSE; }
  // number: which one, from 1, or 0 for a new one; was: as it stood when he chose it; now: as it is to be, or nothing if it goes.
  static MapStep tree(int number, const CellMap::Tree &was, const CellMap::Tree *now) {
    MapStep s;
    const CellMap::Tree &to = now ? *now : was;
    s.what = TREE, s.id = number, s.type = !now, s.p = {{was.x, was.z}, {to.x, to.z}, {to.h, to.r}};
    return s;
  }
  // number: of the house, from 1, and at where it stands; look is what changes about it. Or 0: a new one of that size (width, depth), its front at that place.
  static MapStep home(int number, vec2 at, vec2 size, const Homes::Look &look) {
    MapStep s;
    s.what = HOUSE, s.id = number, s.p = {at, size}, s.look = look;
    return s;
  }
  // The brush went from a to b, R wide to each side, and leaves a deck at height y, or none.
  static MapStep deck(vec2 a, vec2 b, float R, float y, bool away, int pull) {
    MapStep s;
    s.what = DECK, s.id = pull, s.type = away, s.p = {a, b, {R, y}};
    return s;
  }
  // A road through points with heights. set: which of them were chosen; the others are about where he pointed to, and the road follows the land there.
  // p has the points first, and then for each of them its height, and 1 or 0 for that.
  static MapStep high(int type, const std::vector<vec3> &at, const std::vector<uint8_t> &set) {
    MapStep s;
    s.what = HIGH_ROAD, s.type = type;
    for (vec3 q : at) s.p.push_back({q.x, q.z});
    for (size_t i = 0; i < at.size(); i++) s.p.push_back({clampf(at[i].y, -20, 200), set[i] ? 1.f : 0.f});
    return s;
  }
  bool rises(std::vector<vec2> &at, std::vector<Shaping::Rise> &up) const {  // false: it makes no sense
    const size_t n = p.size() / 2;
    if (what != HIGH_ROAD || p.size() % 2 || n < 2) return false;
    at.assign(p.begin(), p.begin() + (long)n);
    for (size_t i = n; i < p.size(); i++) {
      if (p[i].y != 0 && p[i].y != 1) return false;
      up.push_back({p[i].x, p[i].y != 0 ? Shaping::Rise::SET : Shaping::Rise::LAND});
    }
    return Shaping::sane(at, up);
  }
  bool blocky() const { return what == ADD || what == RUB || what == TINT || what == SWAP; }
  Blocks::Job job() const {
    Blocks::Job t;
    t.work = what == RUB ? Blocks::Job::RUB : what == TINT ? Blocks::Job::TINT : what == SWAP ? Blocks::Job::SWAP : Blocks::Job::ADD, t.to = type;
    if (what == SWAP) return t.from = id, t;
    t.boxed = spot.empty(), t.q = region(), t.spot = spot, t.tall = id & 1 ? 1 : 2;
    if (p.size() != 3 && t.boxed) t.q.half = {0, 0};  // it has no place
    return t;
  }
};

struct MapEdit {
  static const int HANDS = 8;  // so many can work on a map, and each takes back his own steps
  // What a step has changed: the cells before and after, and all the rest if it was more than cells.
  struct Past {
    int pull = 0;  // MapStep::id of its strokes or spots, or 0
    CellRect r;
    std::vector<float> y0, y1;
    std::vector<uint8_t> c0, c1;
    std::vector<int16_t> w0, w1;  // CellMap::pool
    std::vector<uint8_t> b0, b1;  // CellMap::blend
    std::shared_ptr<const Shaping::Net> n0, n1;
    std::shared_ptr<const std::array<Structure::Cut, 2>> s0, s1;  // the columns in r, if some of them were taken away: what stands, and what is thin
    bool whole = false;                         // it was moved: either all of it goes back or nothing
    std::shared_ptr<const Blocks::Kept> kept;   // steps with blocks: all that they have changed. Then r is empty, and roads and houses do not matter
    std::shared_ptr<const Trees::Change> tree;  // TREE: the same goes for that
    std::shared_ptr<const Homes::Change> home;  // HOUSE, if it was there before: and for that
    std::shared_ptr<const Decks::Change> deck;  // DECK: and for that
    bool roof = false;                          // TUNNEL: cells and deck belong together, and go back together or not at all
    int H2 = 0;                                // CellMap::H2 before that
    long at0 = 0, at1 = 0;  // MapRoom::net before and after
    long at = 0;            // as Workshop::Step::at
  };
  static const size_t KEEP = 60, BYTES = 64 << 20;  // steps that he can take back; and what they may take of the memory
  std::vector<Past> done[HANDS], undone[HANDS];
  struct Given {
    std::string bytes;
    int next = 0;  // the piece that has to come now
    bool ground = false;  // it is land, and not blocks
    BlockPart part;
    LandPart land;
    int sum = -1;  // of the part, when all of it is there
  } given[HANDS];  // parts that somebody has sent, for PUT and LAY
  static constexpr const char *RESEND = "the part has to be sent again", *CHANGED = "it has been changed since: take it again";
  long net = 0, nets = 0;  // which state roads, houses and paths are in; taking back leads to an earlier number
  // What has come of a step.
  struct Done {
    CellRect changed;
    bool net = false;    // roads, houses or paths are others now
    bool tall = false;   // columns have changed: walls near them look different
    bool fills = false;  // there can be blocks now where there was air
    bool drop = false;   // it could not be taken back, and is forgotten: whoever keeps a copy of the map has to forget it as well
    bool back = false;   // home goes from its second side to the first
    std::shared_ptr<const Homes::Change> home;  // houses that are higher or lower now
  };
  // Whether somebody is where something would come. Nobody is, unless whoever has people on his map says so.
  virtual bool inTheWay(const std::vector<Blocks::Range> &) const { return false; }
  virtual bool inTheWay(const Decks::Change &) const { return false; }
  virtual bool inTheWay(const MapHouse &) const { return false; }
  void forget() {
    for (int i = 0; i < HANDS; i++) done[i].clear(), undone[i].clear(), given[i] = Given();
  }
  static CellRect reach(const CellMap &m, const MapStep &s) {  // the cells of the land without roads that it can change
    CellRect r;
    if (s.what == MapStep::STROKES)
      for (const Stroke &q : s.dab)
        if (Shaping::sane(q)) r.add(Shaping::reach(m, q));
    if (s.what == MapStep::RUB_ROAD || s.what == MapStep::ADOPT)
      if (const int i = CellMap::find(m.road, s.id); i >= 0 && !m.road[(size_t)i].made) r = Shaping(const_cast<CellMap &>(m)).box(m.road[(size_t)i], m.road[(size_t)i].hw + 6);
    if (s.what == MapStep::TAKE && !s.p.empty())
      if (const Structure q = Structure::at(m, place(m, s)); q.kind && !q.large) r = q.land(m);
    if (s.what == MapStep::CUT)
      if (const Blocks::Region q = s.region(); !q.no()) r = q.cells(m).wider(1).on(m);
    if (s.what == MapStep::DYE && !s.p.empty())
      if (const Blocks::Patch q = Blocks::patch(m, place(m, s)); q.m >= 0 && !q.large) r = q.r;
    if ((s.what == MapStep::DRAIN || s.what == MapStep::SURFACE) && !s.p.empty())
      if (const Pond q = Pond::at(m, s.p[0]); !q.large) r = q.r;
    return r;
  }
  static vec3 place(const CellMap &m, const MapStep &s, float up = 0) { return {s.p[0].x, m.Y0 + std::min(s.id, (int)CellMap::HIGHEST) * .5f + up, s.p[0].y}; }
  static std::shared_ptr<const std::array<Structure::Cut, 2>> columns(const CellMap &m, const CellRect &r) {
    typedef std::array<Structure::Cut, 2> Both;
    return std::make_shared<const Both>(Both{Structure::cut(m.stand, m.GX, r), Structure::cut(m.thin, m.GX, r)});
  }
  template <class T>
  static std::vector<T> cut(const std::vector<T> &v, int GX, const CellRect &r) {
    std::vector<T> o;
    o.reserve(r.cells());
    for (int j = r.j0; j <= r.j1; j++) o.insert(o.end(), v.begin() + (long)j * GX + r.i0, v.begin() + (long)j * GX + r.i1 + 1);
    return o;
  }
  static std::vector<int16_t> pools(const CellMap &m, const CellRect &r) {
    return m.pool.empty() ? std::vector<int16_t>(r.cells(), CellMap::AS_BEFORE) : cut(m.pool, m.GX, r);
  }
  static std::vector<uint8_t> blends(const CellMap &m, const CellRect &r) {
    return m.blend.empty() ? std::vector<uint8_t>(r.cells(), BL_ANGULAR) : cut(m.blend, m.GX, r);
  }
  // Does a step of that hand (a player, for the game) on the map m. `to` says what has come of it, also when it could not be done.
  bool change(CellMap &m, int seat, const MapStep &s, long at, Done &to, std::string &why) {
    if (s.what == MapStep::FORGET) return forget(), true;
    if (s.what == MapStep::DROP) {
      auto &from = s.id ? undone[seat] : done[seat];
      if (from.empty()) return why = "there is nothing to forget", false;
      return from.pop_back(), true;
    }
    if (s.what == MapStep::GIVE) return give(seat, s, why);
    if (s.what < 0 || s.what >= MapStep::WHATS || s.dab.size() > (size_t)MapStep::DABS || s.p.size() > (size_t)MapStep::POINTS) return why = "that is no step", false;
    for (vec2 q : s.p)
      if (!(fabsf(q.x) < 4000 && fabsf(q.y) < 4000)) return why = "that is outside the map", false;
    Shaping k(m);
    k.own();
    const bool cells = s.what == MapStep::STROKES || s.what == MapStep::LAY || s.what == MapStep::EARTH || s.what == MapStep::TUNNEL
        || s.what == MapStep::DRAIN || s.what == MapStep::SURFACE;
    const long was = net;
    bool tall = s.what == MapStep::MOULD || s.what == MapStep::TAKE || s.what == MapStep::CUT || s.what == MapStep::DYE || s.blocky() || s.partly();
    if (s.what == MapStep::BACK || s.what == MapStep::AGAIN) {
      const auto &from = s.what == MapStep::AGAIN ? undone[seat] : done[seat];
      tall = !from.empty() && (from.back().s0 || from.back().kept);
      if (!back(k, seat, s.what == MapStep::AGAIN, at, to, why)) return false;
    } else if (s.blocky() || s.partly() || s.what == MapStep::MOULD) {
      Blocks::Plan q = s.what == MapStep::MOULD ? s.mould(k) : s.blocky() ? Blocks::plan(k, s.job()) : partly(k, seat, s);
      if (!q.no && inTheWay(q.full)) return why = "somebody stands there", false;
      Past p;
      p.H2 = m.H2, p.at0 = p.at1 = net, p.at = at, p.pull = s.spot.empty() && s.what != MapStep::MOULD ? 0 : s.id, p.whole = s.what == MapStep::MOVE;
      if (!Blocks::run(k, q)) return why = k.why, false;
      auto &v = done[seat];
      if (p.pull && !v.empty() && v.back().kept && v.back().pull == p.pull)
        v.back().kept = std::make_shared<const Blocks::Kept>(Blocks::merge(*v.back().kept, q.kept)), v.back().at = at;
      else
        p.kept = std::make_shared<const Blocks::Kept>(std::move(q.kept)), v.push_back(std::move(p));
      room(v);
      undone[seat].clear();
    } else if (s.what == MapStep::TREE) {
      Trees::Change c;
      if (s.p.size() != 3 || s.type > 1) return why = "that is no tree", false;
      if (!Trees::change(k, s.id, s.p[0], {s.p[1].x, s.p[1].y, s.p[2].x, s.p[2].y}, s.type, c)) return why = k.why, false;
      Past p;
      p.tree = std::make_shared<const Trees::Change>(c), p.at0 = p.at1 = net, p.at = at;
      done[seat].push_back(std::move(p)), room(done[seat]);
      undone[seat].clear();
    } else if (s.what == MapStep::HOUSE && s.id) {
      Homes::Change c;
      if (!Homes::change(k, s.id - 1, s.look, c)) return why = k.why, false;
      Past p;
      p.home = to.home = std::make_shared<const Homes::Change>(std::move(c)), p.at0 = p.at1 = net, p.at = at;
      done[seat].push_back(std::move(p)), room(done[seat]);
      undone[seat].clear();
    } else if (s.what == MapStep::DECK) {
      if (s.p.size() != 3 || s.type > 1) return why = "that is no deck", false;
      if (!s.type && inTheWay(Decks::plan(m, s.p[0], s.p[1], s.p[2].x, s.p[2].y, false).cells)) return why = "somebody stands there", false;
      Decks::Change c;
      if (!Decks::run(k, s.p[0], s.p[1], s.p[2].x, s.p[2].y, s.type, c)) return why = k.why, false;
      auto &v = done[seat];
      if (s.id && !v.empty() && v.back().deck && v.back().pull == s.id)
        v.back().deck = std::make_shared<const Decks::Change>(Decks::merge(*v.back().deck, c)), v.back().at = at;
      else {
        Past p;
        p.deck = std::make_shared<const Decks::Change>(std::move(c)), p.at0 = p.at1 = net, p.at = at, p.pull = s.id;
        v.push_back(std::move(p));
      }
      room(v);
      undone[seat].clear();
    } else {
      if (MapHouse h{}; s.what == MapStep::HOUSE && s.p.size() == 2)
        if (const char *no = nullptr; Homes::fresh(m, s.p[0], s.p[1].x, s.p[1].y, s.look, h, no) && inTheWay(h)) return why = "somebody stands there", false;
      LandPart::Put to_;
      const Given &g = given[seat];
      if (s.what == MapStep::LAY) {
        if (!s.laying(to_)) return why = "it has no place", false;
        if (g.sum < 0 || !g.ground || g.sum != s.id) return why = RESEND, false;
      }
      const LandPart land = s.what == MapStep::LAY ? g.land.turned(to_.turn, to_.mirror) : LandPart();
      Tunnel::Plan way;
      Earth::Plan work;
      if (s.what == MapStep::TUNNEL) {
        if (way = s.tunnel(m); way.no) return why = way.no, false;
        if (inTheWay(way.roof)) return why = "somebody stands there", false;
      }
      if (s.what == MapStep::EARTH) {
        Earth::Job t;
        if (!s.earthly(t)) return why = "that is no work on land", false;
        if (work = Earth::plan(k, t); work.no) return why = work.no, false;
      }
      Past p;
      p.r = s.what == MapStep::LAY ? land.box(m, to_) : s.what == MapStep::TUNNEL ? way.r : s.what == MapStep::EARTH ? work.r : reach(m, s);
      if (s.what == MapStep::LAY && p.r.none()) return why = "that is outside the map", false;  // before anything is cut out of the map there
      p.y0 = cut(m.base, m.GX, p.r), p.c0 = cut(m.under, m.GX, p.r), p.w0 = pools(m, p.r), p.b0 = blends(m, p.r);
      p.pull = s.what == MapStep::STROKES ? s.id : s.what == MapStep::EARTH ? -(s.id >> 8) : 0, p.at0 = net;
      if (!cells) p.n0 = std::make_shared<const Shaping::Net>(k.net());
      if (tall) p.s0 = columns(m, p.r);
      if (s.what == MapStep::LAY ? !land.put(k, to_) : s.what == MapStep::TUNNEL ? !Tunnel::run(k, way) : s.what == MapStep::EARTH ? !Earth::run(k, work)
          : !run(k, s))
        return why = k.why, false;
      if (s.what == MapStep::TUNNEL) p.deck = std::make_shared<const Decks::Change>(std::move(way.roof)), p.roof = true;
      p.y1 = cut(m.base, m.GX, p.r), p.c1 = cut(m.under, m.GX, p.r), p.w1 = pools(m, p.r), p.b1 = blends(m, p.r);
      if (!cells) p.n1 = std::make_shared<const Shaping::Net>(k.net()), net = ++nets;
      if (tall) p.s1 = columns(m, p.r);
      p.at1 = net, p.at = at;
      auto &v = done[seat];
      if (p.pull && !v.empty() && !v.back().kept && !v.back().deck && v.back().pull == p.pull)
        merge(v.back(), p);
      else
        v.push_back(std::move(p));
      room(v);
      undone[seat].clear();
    }
    to.changed = k.changed, to.net = net != was, to.tall = tall;
    to.fills = s.what == MapStep::ADD || s.what == MapStep::MOULD || (s.partly() && s.what != MapStep::LOOSE) || (tall && (s.what == MapStep::BACK
        || s.what == MapStep::AGAIN));
    return true;
  }
  bool give(int seat, const MapStep &s, std::string &why) {  // id: which piece, and how many there are
    Given &g = given[seat];
    const int no = s.id & 1023, all = s.id >> 10;
    if (!no) g = Given(), g.ground = s.type == 1;
    if (no != g.next || all < 1 || all > BlockPart::ZIP / MapStep::BYTES + 1 || no >= all || s.bytes.empty() || g.sum >= 0 || s.type != (int)g.ground)
      return g = Given(), why = RESEND, false;
    g.bytes += s.bytes, g.next++;
    if (g.next < all) return true;
    if (g.ground ? !LandPart::unzip(g.bytes, g.land) : !BlockPart::unzip(g.bytes, g.part)) return g = Given(), why = "the part is damaged", false;
    g.bytes.clear(), g.sum = g.ground ? g.land.sum() : g.part.sum();
    return true;
  }
  // The part that a step speaks of, and where it stands. Returns why there is none, or nullptr.
  static const char *source(const CellMap &m, const MapStep &s, BlockPart &o, BlockPart::Origin &at) {
    if (s.p.size() == 8) return BlockPart::take(m, s.region(), o, at);
    const Structure q = Structure::at(m, place(m, s));
    if (!q.kind) return "nothing out of blocks stands there";
    return BlockPart::take(m, q, o, at);
  }
  Blocks::Plan partly(const Shaping &k, int seat, const MapStep &s) const {
    Blocks::Plan o;
    if (s.what == MapStep::LOOSE) return s.p.size() == 1 ? LooseBlocks::plan(k, place(k.m, s, .25f)) : (o.no = "it has no place", o);
    int sum = 0;
    BlockPart::Put q;
    if (!s.putting(sum, q)) return o.no = "it has no place", o;
    if (s.what == MapStep::PUT) {
      const Given &g = given[seat];
      return g.sum < 0 || g.ground || g.sum != sum ? (o.no = RESEND, o) : BlockPart::plan(k, g.part.turned(q.turn, q.mirror), q, nullptr, {0, 0, 0});
    }
    BlockPart t;
    BlockPart::Origin at{0, 0, 0};
    if (const char *no = source(k.m, s, t, at)) return o.no = no, o;
    if (t.sum() != sum) return o.no = CHANGED, o;
    return BlockPart::plan(k, t.turned(q.turn, q.mirror), q, s.what == MapStep::MOVE ? &t : nullptr, at);
  }
  static void room(std::vector<Past> &v) {  // forgets what is too long ago, but not the last one, however large that was
    if (v.size() > KEEP) v.erase(v.begin());
    size_t n = 0, all = 0;
    for (n = v.size(); n > 0 && (all += (v[n - 1].kept ? v[n - 1].kept->bytes() : 0) + v[n - 1].y0.size() * 16) <= BYTES;) n--;
    if (n > 0) v.erase(v.begin(), v.begin() + (long)std::min(n, v.size() - 1));
  }
  static bool run(Shaping &k, const MapStep &s) {
    auto one = [&] { return !s.p.empty() || k.no("it has no place"); };
    switch (s.what) {
      case MapStep::STROKES: {
        bool any = false;
        for (const Stroke &q : s.dab) any |= k.stroke(q);
        return any || k.no("that is outside the map");
      }
      case MapStep::ROAD: return k.draw(s.p, s.type);
      case MapStep::HIGH_ROAD: {
        std::vector<vec2> at;
        std::vector<Shaping::Rise> up;
        return s.rises(at, up) ? k.draw(at, s.type, up) : k.no("that is no road");
      }
      case MapStep::RUB_ROAD: return k.erase(s.id);
      case MapStep::ADOPT: return Adopt::street(k, s.id);
      case MapStep::PATH: return k.path(s.p);
      case MapStep::RUB_PATH: return one() && k.erasePath(k.pathAt(s.p[0], 3));
      case MapStep::FILL: return one() && k.fill(s.p[0], s.type, s.id) > 0;
      case MapStep::CLEAR: return one() && k.clear(s.p[0]) > 0;
      case MapStep::DRAIN: return one() && Pond::drain(k, s.p[0]);
      case MapStep::SURFACE: return one() && Pond::stand(k, s.p[0], s.id + CellMap::WET_LOW);
      case MapStep::TAKE: return one() && Structure::take(k, place(k.m, s));
      case MapStep::CUT: return Blocks::cut(k, s.region());
      case MapStep::HOUSE: return s.p.size() == 2 ? Homes::add(k, s.p[0], s.p[1].x, s.p[1].y, s.look) : k.no("it has no place");
      case MapStep::DYE: return one() && Blocks::paint(k, place(k.m, s), s.type);
    }
    return false;
  }
  static void merge(Past &a, const Past &b) {  // b came right after a, by the same hand
    Past o;
    o.pull = a.pull, o.at0 = a.at0, o.at1 = b.at1, o.at = b.at;
    o.r = a.r, o.r.add(b.r);
    const int w = o.r.i1 - o.r.i0 + 1, aw = a.r.i1 - a.r.i0 + 1, bw = b.r.i1 - b.r.i0 + 1;
    o.y0.resize(o.r.cells()), o.y1.resize(o.r.cells()), o.c0.assign(o.r.cells(), 255), o.c1.assign(o.r.cells(), 255);  // 255: neither has touched it
    o.w0.resize(o.r.cells()), o.w1.resize(o.r.cells()), o.b0.resize(o.r.cells()), o.b1.resize(o.r.cells());
    auto put = [&](const Past &q, int qw, bool first) {
      for (int j = q.r.j0; j <= q.r.j1; j++)
        for (int i = q.r.i0; i <= q.r.i1; i++) {
          const size_t c = (size_t)(j - q.r.j0) * qw + (i - q.r.i0), d = (size_t)(j - o.r.j0) * w + (i - o.r.i0);
          if (q.c0[c] == 255) continue;
          if (first || o.c0[d] == 255) o.y0[d] = q.y0[c], o.c0[d] = q.c0[c], o.w0[d] = q.w0[c], o.b0[d] = q.b0[c];
          o.y1[d] = q.y1[c], o.c1[d] = q.c1[c], o.w1[d] = q.w1[c], o.b1[d] = q.b1[c];
        }
    };
    put(a, aw, true), put(b, bw, false);
    a = std::move(o);
  }
  // The columns of a rectangle as they are to be, but for the cells where the block brush has been since.
  static void restore(CellMap &m, const CellRect &r, const std::array<Structure::Cut, 2> &had, const std::array<Structure::Cut, 2> &to) {
    std::array<Structure::Cut, 2> now = *columns(m, r), o;
    size_t a[2] = {0, 0}, b[2] = {0, 0}, c[2] = {0, 0};
    for (size_t n = 0; n < r.cells(); n++) {
      bool same = true;
      for (int s = 0; s < 2; s++) {
        same &= had[s].n[n] == now[s].n[n];
        for (size_t e = 0; same && e < had[s].n[n]; e++) {
          const CellMap::Run &x = had[s].run[a[s] + e], &y = now[s].run[b[s] + e];
          same = x.a == y.a && x.b == y.b && x.m == y.m;
        }
      }
      for (int s = 0; s < 2; s++) {
        const Structure::Cut &q = same ? to[s] : now[s];
        const auto from = q.run.begin() + (long)(same ? c[s] : b[s]);
        o[s].n.push_back(q.n[n]), o[s].run.insert(o[s].run.end(), from, from + q.n[n]);
        a[s] += had[s].n[n], b[s] += now[s].n[n], c[s] += to[s].n[n];
      }
    }
    Structure::put(m.stand, m.GX, r, o[0]), Structure::put(m.thin, m.GX, r, o[1]);
    Blocks::highest(m, o[0]), Blocks::highest(m, o[1]);
  }
  // Takes back his last step. Land that somebody else has shaped since stays as it is; roads, houses and paths go back only as a whole.
  bool back(Shaping &k, int seat, bool again, long at, Done &done_, std::string &why) {
    auto &from = again ? undone[seat] : done[seat], &to = again ? done[seat] : undone[seat];
    if (from.empty()) return why = again ? "there is nothing to do again" : "there is nothing to undo", false;
    Past p = std::move(from.back());
    from.pop_back();
    if (p.n0 && net != (again ? p.at0 : p.at1)) {
      done_.drop = true;
      return why = "somebody has changed the roads or houses since", false;
    }
    CellMap &m = k.m;
    if (p.tree || p.home || (p.deck && !p.roof)) {
      if (p.tree ? !Trees::back(k, *p.tree, again) : p.home ? !Homes::back(k, *p.home, again) : !Decks::back(k, *p.deck, again)) {
        done_.drop = true;
        return why = k.why, false;
      }
      done_.home = p.home, done_.back = !again;
      return p.at = at, to.push_back(std::move(p)), true;
    }
    if (p.kept) {
      if (!Blocks::back(k, *p.kept, again, p.whole)) {  // a part of it would be lost, or there twice
        done_.drop = true;
        return why = "somebody has built there since", false;
      }
      if (!again) {  // as high as before, unless somebody has built higher meanwhile
        m.H2 = p.H2;
        for (const CellMap::Columns *c : {&m.stand, &m.thin})
          for (const CellMap::Run &q : c->run) m.H2 = std::max(m.H2, (int)q.b);
      }
      p.at = at;
      to.push_back(std::move(p));
      return true;
    }
    const auto &y = again ? p.y1 : p.y0, &old = again ? p.y0 : p.y1;
    const auto &c = again ? p.c1 : p.c0, &had = again ? p.c0 : p.c1;
    const auto &w = again ? p.w1 : p.w0, &stood = again ? p.w0 : p.w1;
    const auto &edge = again ? p.b1 : p.b0, &looked = again ? p.b0 : p.b1;
    if (p.roof) {
      bool all = Tunnel::same(m, *p.deck, again);
      size_t e = 0;
      for (int j = p.r.j0; j <= p.r.j1; j++)
        for (int i = p.r.i0; i <= p.r.i1; i++, e++) all &= (y[e] == old[e] && c[e] == had[e]) || (m.base[(size_t)j * m.GX + i] == old[e]
            && m.under[(size_t)j * m.GX + i] == had[e]);
      if (!all) {
        done_.drop = true;
        return why = "somebody has changed the tunnel since", false;
      }
      Decks::set(k, *p.deck, !again);
    }
    size_t n = 0;
    for (int j = p.r.j0; j <= p.r.j1; j++)
      for (int i = p.r.i0; i <= p.r.i1; i++, n++) {
        const size_t q = (size_t)j * m.GX + i;
        if (c[n] == 255 || m.base[q] != old[n] || m.under[q] != had[n] || (m.pool.empty() ? CellMap::AS_BEFORE : m.pool[q]) != stood[n]) continue;
        m.base[q] = y[n], m.under[q] = c[n], m.setPool(q, w[n]);
        if ((m.blend.empty() ? (uint8_t)BL_ANGULAR : m.blend[q]) == looked[n]) m.setBlend(q, edge[n]);
      }
    if (p.s0) {  // nothing has been built there meanwhile, or the net would be another one
      restore(m, p.r, *(again ? p.s0 : p.s1), *(again ? p.s1 : p.s0));
      k.changed.add(p.r);
    }
    if (p.n0) {
      const Shaping::Net now = k.net();
      k.restore(again ? *p.n1 : *p.n0, again ? *p.n0 : *p.n1);
      m.next = std::max(m.next, now.next);  // a number is never used twice
      k.differ(now);
      net = again ? p.at1 : p.at0;
    }
    k.derive(p.r);
    k.followAll();
    p.at = at;
    to.push_back(std::move(p));
    return true;
  }
};
