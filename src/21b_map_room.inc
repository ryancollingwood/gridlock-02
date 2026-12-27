// ============================================================================
//  21b. THE MAP ROOM
//      Changes the map while people drive and walk on it. Shaping (in
//      city/05d_shaping.inc) knows how a map is changed; here is what the
//      running game has to do about it: wait until no worker reads the map,
//      build the tiles again, lay out roads and walks anew, and lift whatever
//      stands on the ground. Everybody who plays together does the same steps
//      in the same order, so that all have the same map.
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
  enum What { STROKES, ROAD, RUB_ROAD, PATH, RUB_PATH, FILL, CLEAR, TAKE, CUT, DYE, DRAIN, SURFACE, ADD, RUB, TINT, SWAP,
              COPY, MOVE, GIVE, PUT, LOOSE, TREE, HOUSE, ADOPT, DECK, HIGH_ROAD, BACK, AGAIN, FORGET, LAID, DROP, WHATS };
  static const int DABS = 40, POINTS = 60, SPOTS = 64, BYTES = 24000;
  int what = STROKES, id = 0, type = 0;  // id: STROKES that belong together, and are taken back together; which road goes; chance for the houses;
                                         // TAKE, DYE: how high the point is, in half metres above CellMap::Y0; CUT: from where to where, 10 bits each
  std::vector<Stroke> dab;
  std::vector<vec2> p;
  std::vector<Blocks::Spot> spot;
  std::string bytes;  // GIVE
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

struct MapRoom {
  typedef std::function<void(bool, const std::string &why)> Then;
  struct Wish {
    int seat;
    MapStep step;
    Then then;
    std::function<void()> also;  // something else that has to wait for its turn, instead of a step
    long at = 0;                 // Workshop::steps when it was asked for: what comes last is what he did last, however long this waits
  };
  // What a step has changed: the cells before and after, and all the rest if it was more than cells.
  struct Past {
    int pull = 0;  // MapStep::id of its strokes or spots, or 0
    CellRect r;
    std::vector<float> y0, y1;
    std::vector<uint8_t> c0, c1;
    std::vector<int16_t> w0, w1;  // CellMap::pool
    std::shared_ptr<const Shaping::Net> n0, n1;
    std::shared_ptr<const std::array<Structure::Cut, 2>> s0, s1;  // the columns in r, if some of them were taken away: what stands, and what is thin
    bool whole = false;                         // it was moved: either all of it goes back or nothing
    std::shared_ptr<const Blocks::Kept> kept;   // steps with blocks: all that they have changed. Then r is empty, and roads and houses do not matter
    std::shared_ptr<const Trees::Change> tree;  // TREE: the same goes for that
    std::shared_ptr<const Homes::Change> home;  // HOUSE, if it was there before: and for that
    std::shared_ptr<const Decks::Change> deck;  // DECK: and for that
    int H2 = 0;                                // CellMap::H2 before that
    long at0 = 0, at1 = 0;  // MapRoom::net before and after
    long at = 0;            // as Workshop::Step::at
  };
  static const size_t KEEP = 60, BYTES = 64 << 20;  // steps that he can take back; and what blocks that were added or erased may take of the memory
  static constexpr float LINGER = .8f;  // seconds without a stroke before the walks are laid out on the new land
  std::deque<Wish> todo;
  std::vector<Past> done[SEATS], undone[SEATS];
  struct Given {
    std::string bytes;
    int next = 0;  // the piece that has to come now
    BlockPart part;
    int sum = -1;  // of the part, when all of it is there
  } given[SEATS];  // parts that somebody has sent, for PUT
  static constexpr const char *RESEND = "the part has to be sent again", *CHANGED = "it has been changed since: take it again";
  long net = 0, nets = 0;  // which state roads, houses and paths are in; taking back leads to an earlier number
  int version = 0;         // changes with every step
  float walkT = 0;
  bool dirty = false;      // something is not in the file yet
  bool away = false;       // whoever sits at this computer flies about and builds
  double worst = 0;        // milliseconds that a step took, for tests
  std::function<void()> laid;  // called when lanes, links and parked cars have other numbers now
  std::function<void(int seat, const MapStep &)> told;  // called after every step that was done: the host passes it on

  static bool can() { return gCity == OWN_MAP && gMapInUse.cells; }
  void ask(int seat, MapStep s, Then t = nullptr) { todo.push_back({seat, std::move(s), std::move(t), nullptr, ++Workshop::steps}); }
  void next(int seat, MapStep s, Then t, long at) { todo.push_front({seat, std::move(s), std::move(t), nullptr, at}); }  // before all that wait
  void after(std::function<void()> f, int seat = -1) { todo.push_back({seat, {}, nullptr, std::move(f), 0}); }
  bool waiting(int seat) const {  // is something that he asked for still to come?
    return std::any_of(todo.begin(), todo.end(), [&](const Wish &w) { return w.seat == seat; });
  }
  void forget() {
    for (int i = 0; i < SEATS; i++) done[i].clear(), undone[i].clear(), given[i] = Given();
  }
  // Once per frame, before the tiles are looked after.
  void step(float dt) {
    if (!gGuest && walkT > 0 && todo.empty() && (walkT -= dt) <= 0) layOut();
    if (todo.empty()) return;
    W.hush = true;
    if (!W.still()) return;
    chart.settle();
    while (!todo.empty()) {
      Wish w = std::move(todo.front());
      todo.pop_front();
      if (w.also) {
        w.also();
        continue;
      }
      std::string why;
      const auto t = std::chrono::steady_clock::now();
      const bool ok = apply(w.seat, w.step, w.at, why);
      worst = std::max(worst, std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t).count());
      if (ok && told) told(w.seat, w.step);
      if (w.then) w.then(ok, why);
    }
    W.hush = false;
  }
  // Walks and places to park as somebody finds them who comes now and lays out all of it. The host says when: they are known by their numbers, so everybody
  // has to do it between the same two steps.
  void layOut() {
    walkT = 0;
    const bool walks = life.relay(), places_ = traffic.respot();
    if (walks || places_) {
      if (laid) laid();
      recd.forget();
    }
    MapStep s;
    s.what = MapStep::LAID;
    if (told) told(0, s);
  }
  void flush() {  // now, however long it takes
    while (!todo.empty()) {
      step(0);
      if (!todo.empty()) std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
  }

  // The same number on two computers: they have the same land, roads and houses.
  static uint32_t sum() {
    const CellMap &m = cellMap();
    const std::string t = MapFile::text(m);
    const std::vector<uint8_t> c = m.pack(), b = m.base.empty() ? std::vector<uint8_t>() : m.packBase(), w = m.packPool();
    return crc32((const uint8_t *)t.data(), t.size()) ^ crc32(c.data(), c.size()) * 3 ^ crc32(b.data(), b.size()) * 5 ^ crc32(w.data(), w.size()) * 7;
  }
  // Another state of the map in use, from the host. False if it is not that map.
  bool replace(CellMap to) {
    CellMap &m = *gMapInUse.cells;
    if (!can() || to.id != m.id || to.GX != m.GX || to.GZ != m.GZ || to.X0 != m.X0 || to.Z0 != m.Z0) return false;
    const Stands old = stands();
    m = std::move(to);
    mapChanged();
    version++, net = ++nets;
    forget();
    const CellRect all{0, 0, m.GX - 1, m.GZ - 1};
    lift(old, all);
    places.stand();
    W.reland((float)m.X0, (float)m.X0 + m.GX, (float)m.Z0, (float)m.Z0 + m.GZ);
    relay();
    return true;
  }

  // ---- one step ----
  // Everything that stands on the ground, and how high that is there.
  struct Stands {
    struct Body {
      vec3 *p;
      float h, *floor;
      bool air;  // he jumps, or stands on something: the land does not take him along, but it does not swallow him either
    };
    std::vector<Body> body;
    std::vector<std::pair<Ragdoll *, float>> fallen;  // they lie where their joints are
    std::vector<std::pair<int, float>> edit;    // things of the level, by number
    std::vector<std::pair<Edit *, float>> old;  // and as they are remembered by undo, which goes on working like this
  };
  static Stands stands() {
    const CellMap &m = cellMap();
    Stands o;
    auto add = [&](vec3 &p, float *floor = nullptr) {
      const float h = m.floor(p.x, p.z, p.y + 1);
      o.body.push_back({&p, h, floor, fabsf(p.y - h) >= 2});
    };
    for (Seat &s : seats()) {
      add(s.hero.p);
      add(s.sk8->pos);
    }
    for (Vehicle &c : cars.v)
      if (c.on) add(c.p);
    for (auto &n : life.npc)
      if (n.on) add(n.p, &n.gy);
    auto lies = [&](Ragdoll &q) {
      if (const float h = m.floor(q.p[J_PELVIS].x, q.p[J_PELVIS].z, q.p[J_PELVIS].y + 1); q.on && fabsf(q.p[J_PELVIS].y - h) < 2) o.fallen.push_back({&q, h});
    };
    for (Seat &s : seats()) lies(s.player->rag);
    for (Ragdoll &q : life.rag) lies(q);
    for (Ragdoll &q : police.rag) lies(q);
    if (gGuest) return o;  // the host says where they are
    for (const Edit &e : gLevel.list)
      if (e.placed()) o.edit.push_back({e.id, m.level(e.p.x, e.p.z, e.p.y)});
    workshop.eachPast([&](Edit &e) {
      if (e.placed()) o.old.push_back({&e, m.level(e.p.x, e.p.z, e.p.y)});
    });
    return o;
  }
  // Whether one of the players is where blocks would come. Only the host asks: he alone knows where everybody is.
  bool inTheWay(const std::vector<Blocks::Range> &v) const {
    const CellMap &m = cellMap();
    for (const Seat &s : seats()) {
      if (s.viewer.builds || (s.front() && away)) continue;  // he gets a free place when he comes back: see Building::arrive
      const vec3 p = s.hero.p;
      const float R = s.hero.mode == PM_CAR ? 2.4f : .45f;
      for (const Blocks::Range &q : v) {
        const float x = m.X0 + q.i + .5f - p.x, z = m.Z0 + q.j + .5f - p.z;
        if (fabsf(x) < R + .5f && fabsf(z) < R + .5f && m.Y0 + q.b * .5f > p.y + .05f && m.Y0 + q.a * .5f < p.y + 1.9f) return true;
      }
    }
    return false;
  }
  bool inTheWay(const Decks::Change &c) const {  // a new deck may come under somebody's feet, but not through his body
    const CellMap &m = cellMap();
    for (const Seat &s : seats()) {
      if (s.viewer.builds || (s.front() && away)) continue;
      const vec3 p = s.hero.p;
      const float R = s.hero.mode == PM_CAR ? 2.4f : .45f;
      for (const Decks::Cell &q : c)
        if (q.o1 && fabsf(m.X0 + q.i + .5f - p.x) < R + .5f && fabsf(m.Z0 + q.j + .5f - p.z) < R + .5f && !(q.o0 && fabsf(q.y0 - p.y) < 1) && q.y1 > p.y + .3f &&
            q.y1 - CellMap::DECK < p.y + 1.9f)
          return true;
    }
    return false;
  }
  bool inTheWay(const MapHouse &h) const {
    for (const Seat &s : seats())
      if (!s.viewer.builds && !(s.front() && away) && fabsf(s.hero.p.y - h.y) < h.h + 3 && Shaping::touches(h, at(s.hero.p), 2)) return true;
    return false;
  }
  static MapRoad at(vec3 p) {  // as a road of one point, which is what touches() takes
    MapRoad r{};
    return r.p = {p}, r;
  }
  // Whoever stands on the roof of a house stays on it, however high that is now.
  static void roofs(const Homes::Change &c, bool back) {
    if (gGuest) return;
    for (const auto &q : c) {
      const MapHouse &h = back ? q.second : q.first;
      const float was = h.y + CityPlan::melLot(h).H, up = h.y + CityPlan::melLot(back ? q.first : q.second).H - was;
      auto lift_ = [&](vec3 &p) {
        if (p.y > was - 1 && p.y < was + 4 && Shaping::inside(h, {p.x, p.z})) p.y += up;
      };
      for (Seat &s : seats()) lift_(s.hero.p), lift_(s.sk8->pos);
      for (Vehicle &v : cars.v)
        if (v.on) lift_(v.p);
      for (auto &n : life.npc)
        if (n.on) lift_(n.p);
    }
  }
  // Whoever is in a block now gets on top of it.
  static void free(const CellRect &r) {
    if (gGuest || r.none()) return;
    const CellMap &m = cellMap();
    auto top = [&](vec3 p) {
      const int i = m.cx(p.x), j = m.cz(p.z);
      float y = p.y;
      if (i < r.i0 || i > r.i1 || j < r.j0 || j > r.j1) return y;
      for (const CellMap::Columns *c : {&m.stand, &m.thin})
        for (uint32_t n = c->first[j * m.GX + i]; n < c->first[j * m.GX + i + 1]; n++)
          if (m.Y0 + c->run[n].b * .5f > y + .3f && m.Y0 + c->run[n].a * .5f < y + 1.7f) y = m.Y0 + c->run[n].b * .5f;
      return y;
    };
    auto up = [&](vec3 &p) { p.y = top(p); };
    for (Seat &s : seats()) up(s.hero.p), up(s.sk8->pos);
    for (Vehicle &c : cars.v)
      if (c.on) c.p.y = std::max({top(c.p), top(c.p + yawDir(c.yaw()) * 1.8f), top(c.p - yawDir(c.yaw()) * 1.8f)});
    for (auto &n : life.npc)
      if (n.on) n.p.y = top(n.p), n.gy = std::max(n.gy, n.p.y);
  }
  static void lift(const Stands &o, const CellRect &r) {
    const CellMap &m = cellMap();
    auto in = [&](vec3 p) { return m.cx(p.x) >= r.i0 - 1 && m.cx(p.x) <= r.i1 + 1 && m.cz(p.z) >= r.j0 - 1 && m.cz(p.z) <= r.j1 + 1; };
    // How far up it is out of the land, or onto a bridge that has come where his legs are.
    auto out = [&](vec3 p) { return std::max(0.f, m.floor(p.x, p.z, p.y + 1) - p.y); };
    for (const auto &q : o.body)
      if (in(*q.p)) {
        float d = q.air ? 0 : m.level(q.p->x, q.p->z, q.h) - q.h;
        d += out(*q.p + vec3{0, d, 0});
        q.p->y += d;
        if (q.floor) *q.floor += d;
      }
    for (const auto &q : o.fallen)
      if (Ragdoll &g = *q.first; in(g.p[J_PELVIS])) {
        float d = m.level(g.p[J_PELVIS].x, g.p[J_PELVIS].z, q.second) - q.second;
        d += out(g.p[J_PELVIS] + vec3{0, d, 0});
        for (int i = 0; i < J_N; i++) g.p[i].y += d, g.q[i].y += d, g.lie.j[i].y += d;
        g.foot.y += d;
      }
    auto moved = [&](Edit &e, float h) {
      const float d = m.level(e.p.x, e.p.z, h) - h;
      if (!in(e.p) || fabsf(d) < 1e-4f) return false;
      Edit k = e;
      k.p.y += d;
      if (Level::check(k)) return false;
      e = k;
      return true;
    };
    for (const auto &q : o.edit)
      if (const Edit *old = gLevel.find(q.first))
        if (Edit e = *old; moved(e, q.second)) workshop.now(e.id, {e, true}), workshop.dirty = true;
    for (const auto &q : o.old) moved(*q.first, q.second);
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
  bool apply(int seat, const MapStep &s, long at, std::string &why) {
    if (!can()) return why = "this city cannot be changed", false;
    if (s.what == MapStep::FORGET) return forget(), true;
    if (s.what == MapStep::LAID) return layOut(), true;
    if (s.what == MapStep::DROP) {
      auto &from = s.id ? undone[seat] : done[seat];
      if (from.empty()) return why = "there is nothing to forget", false;
      return from.pop_back(), true;
    }
    if (s.what == MapStep::GIVE) return give(seat, s, why);
    CellMap &m = *gMapInUse.cells;
    if (s.what < 0 || s.what >= MapStep::WHATS || s.dab.size() > (size_t)MapStep::DABS || s.p.size() > (size_t)MapStep::POINTS) return why = "that is no step", false;
    for (vec2 q : s.p)
      if (!(fabsf(q.x) < 4000 && fabsf(q.y) < 4000)) return why = "that is outside the map", false;
    Shaping k(m);
    k.own();
    const Stands old = stands();
    const bool cells = s.what == MapStep::STROKES || s.what == MapStep::DRAIN || s.what == MapStep::SURFACE;
    const long was = net;
    bool tall = s.what == MapStep::TAKE || s.what == MapStep::CUT || s.what == MapStep::DYE || s.blocky() || s.partly();
    if (s.what == MapStep::BACK || s.what == MapStep::AGAIN) {
      const auto &from = s.what == MapStep::AGAIN ? undone[seat] : done[seat];
      tall = !from.empty() && (from.back().s0 || from.back().kept);
      if (!back(k, seat, s.what == MapStep::AGAIN, at, why)) return false;
    } else if (s.blocky() || s.partly()) {
      Blocks::Plan q = s.blocky() ? Blocks::plan(k, s.job()) : partly(k, seat, s);
      if (!gGuest && !q.no && inTheWay(q.full)) return why = "somebody stands there", false;
      Past p;
      p.H2 = m.H2, p.at0 = p.at1 = net, p.at = at, p.pull = s.spot.empty() ? 0 : s.id, p.whole = s.what == MapStep::MOVE;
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
      roofs(c, false);
      Past p;
      p.home = std::make_shared<const Homes::Change>(std::move(c)), p.at0 = p.at1 = net, p.at = at;
      done[seat].push_back(std::move(p)), room(done[seat]);
      undone[seat].clear();
    } else if (s.what == MapStep::DECK) {
      if (s.p.size() != 3 || s.type > 1) return why = "that is no deck", false;
      if (!gGuest && !s.type && inTheWay(Decks::plan(m, s.p[0], s.p[1], s.p[2].x, s.p[2].y, false).cells)) return why = "somebody stands there", false;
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
      if (MapHouse h{}; !gGuest && s.what == MapStep::HOUSE && s.p.size() == 2)
        if (const char *no = nullptr; Homes::fresh(m, s.p[0], s.p[1].x, s.p[1].y, s.look, h, no) && inTheWay(h)) return why = "somebody stands there", false;
      Past p;
      p.r = reach(m, s);
      p.y0 = cut(m.base, m.GX, p.r), p.c0 = cut(m.under, m.GX, p.r), p.w0 = pools(m, p.r);
      p.pull = s.what == MapStep::STROKES ? s.id : 0, p.at0 = net;
      if (!cells) p.n0 = std::make_shared<const Shaping::Net>(k.net());
      if (tall) p.s0 = columns(m, p.r);
      if (!run(k, s)) return why = k.why, false;
      p.y1 = cut(m.base, m.GX, p.r), p.c1 = cut(m.under, m.GX, p.r), p.w1 = pools(m, p.r);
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
    mapChanged();
    version++, dirty = true;
    lift(old, k.changed);
    if (s.what == MapStep::ADD || (s.partly() && s.what != MapStep::LOOSE) || (tall && (s.what == MapStep::BACK || s.what == MapStep::AGAIN))) free(k.changed);
    places.stand();
    const CellRect r = k.changed.wider(tall ? 44 : 2);  // walls are rounded by what is built within 21 cells of the coarser picture: see MelRound
    const float x0 = (float)m.X0 + r.i0, x1 = (float)m.X0 + r.i1 + 1, z0 = (float)m.Z0 + r.j0, z1 = (float)m.Z0 + r.j1 + 1;
    if (!r.none()) W.reland(x0, x1, z0, z1);
    if (!r.none() && net == was) life.net.follow(x0, x1, z0, z1);
    if (net != was)
      relay();
    else
      walkT = LINGER;
    return true;
  }
  bool give(int seat, const MapStep &s, std::string &why) {  // id: which piece, and how many there are
    Given &g = given[seat];
    const int no = s.id & 1023, all = s.id >> 10;
    if (!no) g = Given();
    if (no != g.next || all < 1 || all > BlockPart::ZIP / MapStep::BYTES + 1 || no >= all || s.bytes.empty() || g.sum >= 0)
      return g = Given(), why = RESEND, false;
    g.bytes += s.bytes, g.next++;
    if (g.next < all) return true;
    if (!BlockPart::unzip(g.bytes, g.part)) return g = Given(), why = "the part is damaged", false;
    g.bytes.clear(), g.sum = g.part.sum();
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
      return g.sum < 0 || g.sum != sum ? (o.no = RESEND, o) : BlockPart::plan(k, g.part.turned(q.turn, q.mirror), q, nullptr, {0, 0, 0});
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
    for (n = v.size(); n > 0 && (all += v[n - 1].kept ? v[n - 1].kept->bytes() : 0) <= BYTES;) n--;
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
    o.w0.resize(o.r.cells()), o.w1.resize(o.r.cells());
    auto put = [&](const Past &q, int qw, bool first) {
      for (int j = q.r.j0; j <= q.r.j1; j++)
        for (int i = q.r.i0; i <= q.r.i1; i++) {
          const size_t c = (size_t)(j - q.r.j0) * qw + (i - q.r.i0), d = (size_t)(j - o.r.j0) * w + (i - o.r.i0);
          if (q.c0[c] == 255) continue;
          if (first || o.c0[d] == 255) o.y0[d] = q.y0[c], o.c0[d] = q.c0[c], o.w0[d] = q.w0[c];
          o.y1[d] = q.y1[c], o.c1[d] = q.c1[c], o.w1[d] = q.w1[c];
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
  bool back(Shaping &k, int seat, bool again, long at, std::string &why) {
    auto &from = again ? undone[seat] : done[seat], &to = again ? done[seat] : undone[seat];
    if (from.empty()) return why = again ? "there is nothing to do again" : "there is nothing to undo", false;
    Past p = std::move(from.back());
    from.pop_back();
    if (p.n0 && net != (again ? p.at0 : p.at1)) {
      MapStep s;
      s.what = MapStep::DROP, s.id = again;
      if (told) told(seat, s);  // a step that failed is not passed on, but the others have to forget this one as well
      return why = "somebody has changed the roads or houses since", false;
    }
    CellMap &m = k.m;
    if (p.tree || p.home || p.deck) {
      if (p.tree ? !Trees::back(k, *p.tree, again) : p.home ? !Homes::back(k, *p.home, again) : !Decks::back(k, *p.deck, again)) {
        MapStep s;
        s.what = MapStep::DROP, s.id = again;
        if (told) told(seat, s);
        return why = k.why, false;
      }
      if (p.home) roofs(*p.home, !again);
      return p.at = at, to.push_back(std::move(p)), true;
    }
    if (p.kept) {
      if (!Blocks::back(k, *p.kept, again, p.whole)) {  // a part of it would be lost, or there twice
        MapStep s;
        s.what = MapStep::DROP, s.id = again;
        if (told) told(seat, s);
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
    size_t n = 0;
    for (int j = p.r.j0; j <= p.r.j1; j++)
      for (int i = p.r.i0; i <= p.r.i1; i++, n++) {
        const size_t q = (size_t)j * m.GX + i;
        if (c[n] == 255 || m.base[q] != old[n] || m.under[q] != had[n] || (m.pool.empty() ? CellMap::AS_BEFORE : m.pool[q]) != stood[n]) continue;
        m.base[q] = y[n], m.under[q] = c[n], m.setPool(q, w[n]);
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
  // Roads, houses or paths are others now.
  void relay() {
    gMap = RoadMap();
    gMap.build();
    layTramLines();
    streets = Streets();
    streets.init();
    traffic.relay();
    trams.relay();
    life.relay();
    signalArt.relay();
    chart.relay();
    if (laid) laid();
    recd.forget();  // it knows people far away by the walks they are on
  }
};
static MapRoom mapRoom;
