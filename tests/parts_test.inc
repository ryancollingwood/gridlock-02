// ---- parts out of blocks: copied, moved, turned, repeated and kept --------------------------------
#ifdef GRIDLOCK_LEVEL_MAPS
// On a copy of Melbourne. LOOK=<folder>: pictures.
struct PartsTest : BlocksTest {
  explicit PartsTest(int seed) : BlocksTest(seed) {}
  typedef BlockPart::Put Put;
  // ---- steps ----
  static MapStep source(int what, const Blocks::Region &q) {
    MapStep s = MapStep::blocks(MapStep::ADD, q);
    return s.what = what, s.type = 0, s;
  }
  static MapStep source(int what, vec3 p) {  // the structure at that point
    MapStep s;
    return s.what = what, s.p = {{p.x, p.z}}, s.id = (int)floorf((p.y - m().Y0) * 2), s;
  }
  static const char *part(MapStep s, BlockPart &o, BlockPart::Origin &at) {
    if (s.p.size() == 3) s.p.resize(8);
    return MapRoom::source(m(), s, o, at);
  }
  static MapStep with(MapStep s, const Put &q) {
    BlockPart t;
    BlockPart::Origin at{0, 0, 0};
    s.put(part(s, t, at) ? 0 : t.sum(), q);
    return s;
  }
  static Put to(int x, int z, int lo, int turn = 0, bool mirror = false) {
    Put q;
    return q.x = x, q.z = z, q.lo = lo, q.turn = turn, q.mirror = mirror, q;
  }
  static std::array<size_t, MM_COUNT> stuff() {  // how many half metres of each material the map has
    std::array<size_t, MM_COUNT> o{};
    for (const CellMap::Columns *c : {&m().stand, &m().thin})
      for (const CellMap::Run &q : c->run) o[q.m] += (size_t)(q.b - q.a);
    return o;
  }
  // The map has that part there, half metre for half metre.
  static bool stands(const BlockPart &t, int x, int z, int lo) {
    const std::vector<uint8_t> g = grid({x, z, x + t.w - 1, z + t.d - 1});
    size_t e[2] = {0, 0};
    for (size_t c = 0; c < t.col[0].n.size(); c++)
      for (int s = 0; s < 2; s++)
        for (int n = t.col[s].n[c]; n > 0; n--, e[s]++)
          for (int h = t.col[s].run[e[s]].a; h < t.col[s].run[e[s]].b; h++)
            if (g[c * CellMap::HIGHEST + (size_t)(h + lo)] != t.col[s].run[e[s]].m + 1 + 100 * s) return false;
    return true;
  }
  // Something without any symmetry, 5 by 3 cells and 4 m high.
  void build(vec3 p) {
    const int i = m().cx(p.x), j = m().cz(p.z), h = half(p.y);
    auto put = [&](std::vector<Blocks::Spot> v, int stuff) { check(now(MapStep::blocks(MapStep::ADD, v, false, ++pulls, stuff)), "it is built: " + why); };
    std::vector<Blocks::Spot> base, tower;
    for (int n = 0; n < 15; n++) base.push_back({i + n % 5, j + n / 5, h});
    for (int n = 1; n < 4; n++) tower.push_back({i, j, h + n * 2});
    put(base, MM_BRICK), put(tower, MM_STONE), put({{i + 3, j + 2, h + 2}, {i + 4, j + 2, h + 2}}, MM_BRICK + 1), put({{i + 1, j, h + 6}}, MM_STONE);
  }
  int pulls = 700;
  std::vector<vec3> near(int n) {  // places with something out of blocks
    std::vector<vec3> o;
    while ((int)o.size() < n) {
      const int i = r.i(m().GX), j = r.i(m().GZ), c = j * m().GX + i;
      if (m().outsideAt(i, j) || m().stand.first[c] == m().stand.first[c + 1]) continue;
      const CellMap::Run &q = m().stand.run[m().stand.first[c]];
      o.push_back({m().X0 + i + .5f, m().Y0 + (q.a + q.b) * .25f, m().Z0 + j + .5f});
    }
    return o;
  }

  // ---- a part by itself ----
  void turns() {
    int whole = 0, boxes = 0;
    for (const vec3 &p : near(60)) {
      BlockPart t, u;
      BlockPart::Origin at{0, 0, 0};
      const bool box_ = r.chance(.5f);
      Blocks::Region q = box(p, 1 + r.i(30), 1 + r.i(20), 1 + r.i(30));
      q.round = r.chance(.3f), q.yaw = r.r(-3, 3);
      if (part(box_ ? source(MapStep::COPY, q) : source(MapStep::COPY, p), t, at)) continue;
      (box_ ? boxes : whole)++;
      check(stands(t, at.x, at.z, at.lo), "what is taken is what stands there");
      for (int mirror = 0; mirror < 2; mirror++) {
        u = t.turned(0, mirror);
        for (int n = 0; n < 4; n++) {
          check(u.turned(1, false) == t.turned(n + 1, mirror), "a turn by two quarters is two turns by one");
          u = u.turned(1, false);
        }
        check(u.turned(0, mirror) == t, "turned four times, and mirrored twice, it is as before");
      }
      check(t.turned(1, false).blocks() == t.blocks() && t.turned(1, false).w == t.d, "nothing is lost by turning");
      check(BlockPart::unpack(t.pack(), u) && u == t, "and as bytes it stays the same");
      check(BlockPart::unzip(t.zip(), u) && u == t && u.sum() == t.sum(), "packed too");
    }
    printf("%d structures and %d boxes turned and packed\n", whole, boxes);
    check(whole > 10 && boxes > 10, "enough of both");
    BlockPart a;
    a.w = 3, a.d = 1, a.col[0].n = {1, 0, 1}, a.col[1].n = {0, 1, 0}, a.col[0].run = {{0, 2, MM_BRICK}, {0, 4, MM_STONE}}, a.col[1].run = {{1, 2, MM_BRICK}};
    const BlockPart b = a.turned(1, false), c = a.turned(0, true);
    check(b.w == 1 && b.d == 3 && b.col[0].n == std::vector<uint16_t>({1, 0, 1}) && b.col[0].run[0].m == MM_BRICK, "a quarter with the clock: the west end comes to the north");
    check(c.w == 3 && c.col[0].run[0].m == MM_STONE && c.col[0].run[1].m == MM_BRICK, "and mirrored the ends change places");
  }

  // ---- single cases on open ground ----
  void cases(vec3 p) {
    const CellMap start = m();
    const vec3 a = p + vec3{-9, 0, -8};
    build(a);
    const int i = m().cx(a.x), j = m().cz(a.z), h = half(a.y);
    const uint32_t built = MapRoom::sum();
    const auto had = stuff();
    const size_t steps = mapRoom.done[0].size();
    BlockPart t;
    BlockPart::Origin at{0, 0, 0};
    const vec3 in = a + vec3{0, .4f, 0};
    check(!part(source(MapStep::COPY, in), t, at) && t.w == 5 && t.d == 3 && t.high() == 8 && t.blocks() == 42 && at.x == i && at.z == j && at.lo == h, "the structure under the cross is taken");
    // A copy, in every direction.
    for (int n = 0; n < 8; n++) {
      const Put q = to(i + 8, j + 5, h, n & 3, n > 3);
      check(now(with(source(MapStep::COPY, in), q)), "it is copied: " + why);
      check(stands(t, i, j, h) && stands(t.turned(n & 3, n > 3), i + 8, j + 5, h), fmt("both stand there, turned by %d", n));
      check(now(undo) && MapRoom::sum() == built, "and it is taken back in one step");
    }
    // Moved: nothing is lost and nothing is left, also when it only goes one cell further, into its own place.
    for (const Put &q : {to(i + 8, j + 5, h, 1), to(i + 1, j, h), to(i, j, h, 2), to(i, j + 1, h, 1, true), to(i, j, h + 1), to(i + 2, j + 1, h + 9)}) {
      check(now(with(source(MapStep::MOVE, in), q)), "it is moved: " + why);
      check(stands(t.turned(q.turn, q.mirror), q.x, q.z, q.lo) && stuff() == had && !wrong(), "all of it is there, and once only");
      check(mapRoom.done[0].size() == steps + 1, "that is one step");
      check(now(undo) && MapRoom::sum() == built && now(redo) && stuff() == had && now(undo) && MapRoom::sum() == built, "taken back, done again, taken back");
    }
    check(!now(with(source(MapStep::MOVE, in), to(i, j, h))), "to where it stands it need not go: " + why);
    // Four quarters, one after another.
    BlockPart u = t;
    int x = i, z = j;
    for (int n = 0; n < 4; n++) {
      check(now(with(source(MapStep::MOVE, vec3{m().X0 + x + .5f, a.y + .4f, m().Z0 + z + .5f}), to(x, z, h, 1))), "a quarter: " + why);
      u = u.turned(1, false);
      check(stands(u, x, z, h), "it has turned in its place");
    }
    check(MapRoom::sum() == built, "after four quarters the map is as it was");
    for (int n = 0; n < 4; n++) now(undo);
    check(MapRoom::sum() == built, "and also when they are taken back");
    // A row, on the ground and upwards; one of them does not fit.
    Put row = to(i + 6, j, h);
    row.times = 3, row.dx = 6;
    const bool fits = now(with(source(MapStep::COPY, in), row));
    check(fits && stands(t, i + 6, j, h) && stands(t, i + 12, j, h) && stands(t, i + 18, j, h), "three in a row: " + why);
    check(now(undo) && MapRoom::sum() == built, "are taken back at once");
    row = to(i, j, h + 8), row.times = 4, row.dy = 8;
    check(now(with(source(MapStep::COPY, in), row)) && stands(t, i, j, h + 8) && stands(t, i, j, h + 32), "four on top of each other: " + why);
    check(now(undo) && MapRoom::sum() == built, "are taken back at once too");
    row = to(i, j + 4, h), row.times = 3, row.dx = 2;
    check(!now(with(source(MapStep::COPY, in), row)) && MapRoom::sum() == built, "a row that is in its own way is refused: " + why);
    row.pieces = true;
    check(now(with(source(MapStep::COPY, in), row)) && !wrong(), "but what fits of it can be had: " + why);
    check(now(undo) && MapRoom::sum() == built, "and goes again");
    // Something in the way: all or nothing.
    const Put onto = to(i + 2, j + 1, h);
    check(!now(with(source(MapStep::COPY, in), onto)) && MapRoom::sum() == built, "where it does not fit nothing is done: " + why);
    check(now(MapStep::blocks(MapStep::ADD, {{i + 12, j + 6, h + 2}}, false, ++pulls, MM_BRICK)), "a block in the way");
    const uint32_t blocked = MapRoom::sum();
    check(!now(with(source(MapStep::MOVE, in), to(i + 12, j + 6, h + 2))) && MapRoom::sum() == blocked, "a move that does not fit changes nothing: " + why);
    Put some = to(i + 12, j + 6, h + 2);
    some.pieces = true;
    check(!now(with(source(MapStep::MOVE, in), some)) && MapRoom::sum() == blocked, "and it is never done in pieces: " + why);
    const auto before = stuff();
    check(now(with(source(MapStep::COPY, in), some)), "a copy may be: " + why);
    const auto after = stuff();
    check(after[MM_BRICK] == before[MM_BRICK] + 28 && after[MM_STONE] == before[MM_STONE] + 8, "all but what was there already");
    now(undo), now(undo);
    // Not what he saw.
    MapStep old = with(source(MapStep::MOVE, in), to(i + 8, j + 5, h));
    check(now(MapStep::blocks(MapStep::TINT, {{i, j, h}}, false, ++pulls, MM_STONE)), "somebody paints it meanwhile: " + why);
    check(!now(old) && why == MapRoom::CHANGED, "then it is not taken: " + why);
    now(undo);
    check(now(old), "but it is when it is as before: " + why);
    // Moved, and then somebody builds where it was, or takes a part of it: it cannot go back, and nothing is lost.
    MapStep s = MapStep::blocks(MapStep::ADD, {{i, j, h}}, false, ++pulls, MM_BRICK);
    mapRoom.ask(1, s, nullptr), mapRoom.flush();
    const auto now_ = stuff();
    std::string told_;
    int drops = 0;
    mapRoom.told = [&](int, const MapStep &q) { drops += q.what == MapStep::DROP; };
    check(!now(undo) && drops == 1, "a move does not go back to where somebody has built: " + why);
    mapRoom.told = nullptr;
    check(stuff() == now_ && stands(t, i + 8, j + 5, h), "and it stays whole where it is now");
    mapRoom.ask(1, undo, nullptr), mapRoom.flush();
    check(now(with(source(MapStep::MOVE, a + vec3{8, .4f, 5}), to(i, j, h))) && MapRoom::sum() == built, "it can be moved back by hand: " + why);
    check(mapRoom.replace(start), "the map can be as it was");
  }
  // In a street, outside, above the sky and in a house.
  void limits(vec3 p) {
    build(p);
    const vec3 in = p + vec3{0, .4f, 0};
    const uint32_t sum = MapRoom::sum();
    const auto had = stuff();
    int street = -1;
    for (int c = 0; street < 0; c++) {
      const int i = m().cx(p.x) + (int)(cosf(c * 2.4f) * sqrtf((float)c) * 2), j = m().cz(p.z) + (int)(sinf(c * 2.4f) * sqrtf((float)c) * 2);
      if (m().on(i, j) && m().coverAt(i, j) == MC_ROAD && !m().outsideAt(i, j) && !m().deckAt(i, j)) street = j * m().GX + i;
    }
    const int si = street % m().GX, sj = street / m().GX, sh = BlockPart::ground(m(), si, sj);
    check(!now(with(source(MapStep::MOVE, in), to(si, sj, sh))) && why.find("street") != std::string::npos, "a street stays free: " + why);
    check(MapRoom::sum() == sum && stuff() == had, "and what should have gone there is where it was");
    check(!now(with(source(MapStep::MOVE, in), to(-3, 40, half(p.y)))), "nothing goes outside the map: " + why);
    check(!now(with(source(MapStep::MOVE, in), to(m().cx(p.x), m().cz(p.z), CellMap::HIGHEST - 3))), "or higher than a map can be: " + why);
    check(!now(with(source(MapStep::MOVE, in), to(m().cx(p.x), m().cz(p.z), -2))), "or deeper: " + why);
    check(!now(with(source(MapStep::COPY, p + vec3{0, 60, 0}), to(3, 3, 3))), "out of the air nothing can be taken: " + why);
    check(MapRoom::sum() == sum, "all of that has changed nothing");
    // Whoever stands there.
    vec3 q = p + vec3{0, 0, 8};
    gSeat->hero.p = {q.x, W.ground(q.x, q.z, q.y + 2).y, q.z};
    check(!now(with(source(MapStep::MOVE, in), to(m().cx(q.x) - 2, m().cz(q.z) - 1, half(q.y)))) && MapRoom::sum() == sum, "nobody is built in: " + why);
    while (now(undo)) {}
  }

  // ---- by chance, all over the city ----
  void chance() {
    const uint32_t sum = MapRoom::sum();
    const std::vector<vec3> at = near(50);
    int moved = 0, copied = 0, refused = 0, back = 0;
    for (int n = 0; n < 160; n++) {
      const vec3 p = at[(size_t)r.i((int)at.size())];
      const bool move = r.chance(.6f);
      Blocks::Region b = box({p.x, m().y[m().cz(p.z) * m().GX + m().cx(p.x)], p.z}, 1 + r.i(12), 1 + r.i(9), 1 + r.i(12));
      const int what = move ? MapStep::MOVE : MapStep::COPY;
      const MapStep s = r.chance(.4f) ? source(what, p) : source(what, b);
      BlockPart t;
      BlockPart::Origin from{0, 0, 0};
      if (part(s, t, from)) continue;
      Put q = to(from.x + r.i(80) - 40, from.z + r.i(80) - 40, from.lo + (r.chance(.5f) ? t.high() + r.i(40) : r.i(5) - 2), r.i(4), r.chance(.5f));
      if (!move) q.pieces = r.chance(.4f), q.times = 1 + r.i(4), q.dx = r.i(30) - 15, q.dz = r.i(30) - 15, q.dy = r.i(6);
      const auto had = stuff();
      const uint32_t was = MapRoom::sum();
      const BlockPart u = t.turned(q.turn, q.mirror);
      const Blocks::Plan plan = BlockPart::plan(Shaping(const_cast<CellMap &>(m())), u, q, move ? &t : nullptr, from);
      const bool ok = now(with(s, q));
      check(ok == !plan.no, "what is said beforehand comes true: " + why);
      check(!wrong(), "every column is in order");
      const auto has = stuff();
      if (!ok) {
        refused++;
        check(MapRoom::sum() == was, "a refusal changes nothing");
      } else if (move) {
        moved++;
        check(has == had && stands(u, q.x, q.z, q.lo), "a move loses nothing and adds nothing");
      } else {
        copied++;
        size_t more = 0;
        for (int i = 0; i < MM_COUNT; i++) more += has[(size_t)i] - had[(size_t)i];
        check(more == plan.blocks && (q.pieces || more == u.blocks() * (size_t)q.times), "a copy adds what was said");
        for (int c = 0; c < q.times && !q.pieces; c++) check(stands(u, q.x + c * q.dx, q.z + c * q.dz, q.lo + c * q.dy), "each of the row stands");
      }
      if (ok && r.chance(.4f)) back++, check(now(undo) && MapRoom::sum() == was && now(redo) && stuff() == has, "back, and once more");
    }
    printf("%d moved, %d copied, %d refused, %d taken back and done again\n", moved, copied, refused, back);
    check(moved > 8 && copied > 8 && refused > 8, "enough of each");
    while (now(undo)) {}
    check(MapRoom::sum() == sum, "all of it can be taken back");
  }

  // ---- files, and what comes over the network ----
  void rubbish(vec3 p) {
    const uint32_t sum = MapRoom::sum();
    BlockPart t = ReshapeTest::kept(), u;
    const std::vector<uint8_t> raw = t.pack();
    int took = 0;
    for (int n = 0; n < 60000; n++) {
      std::vector<uint8_t> v = raw;
      for (int k = 1 + r.i(3); k > 0; k--) {
        const int how = r.i(5);
        if (how == 0) v.resize((size_t)r.i((int)v.size() + 1));
        else if (how == 1) v.push_back((uint8_t)r.i(256));
        else if (!v.empty()) v[(size_t)r.i((int)v.size())] = (uint8_t)(how == 2 ? r.i(256) : how == 3 ? r.i(4) : 255 - r.i(3));
      }
      if (!BlockPart::unpack(v, u)) continue;
      took++;
      check(u.pack() == v, "what is taken has only one way to be written");
      check(u.w <= BlockPart::SIDE && u.high() <= CellMap::HIGHEST && !u.none() && u.turned(4, false) == u, "and is a part like any other");
    }
    printf("%d of 60000 damaged parts still make sense\n", took);
    auto refuse = [&](const char *what, const std::function<void(BlockPart &)> &f) {
      BlockPart v = t;
      f(v);
      check(!BlockPart::unpack(v.pack(), u), std::string("refused: ") + what);
    };
    refuse("two runs that are one", [](BlockPart &v) { v.col[0].n[0] = 2, v.col[0].run[0].b = 3, v.col[0].run.insert(v.col[0].run.begin() + 1, {3, 6, MM_BRICK}); });
    refuse("an unknown material", [](BlockPart &v) { v.col[0].run[0].m = MM_COUNT; });
    refuse("an empty run", [](BlockPart &v) { v.col[0].run[0].b = 0; });
    refuse("higher than a map", [](BlockPart &v) { v.col[0].run[0].b = CellMap::HIGHEST + 1; });
    refuse("not down to 0", [](BlockPart &v) { for (auto &c : v.col) for (auto &q : c.run) q.a++, q.b++; });
    refuse("an empty side", [](BlockPart &v) { v.w = 4, v.d = 2; for (auto &c : v.col) c.n = {c.n[0], c.n[1], c.n[2], 0, c.n[3], c.n[4], c.n[5], 0}; });
    refuse("thin where something stands", [](BlockPart &v) { v.col[1].n = {1, 0, 0, 0, 0, 0}; });
    refuse("nothing at all", [](BlockPart &v) { for (auto &c : v.col) c.run.clear(), c.n.assign(6, 0); });
    refuse("too wide", [](BlockPart &v) { v.w = 201, v.d = 1; for (auto &c : v.col) c.n.resize(201, 0); });
    for (int n = 0; n < 3000; n++) {
      std::string z = t.zip();
      for (int k = 1 + r.i(4); k > 0; k--) z[(size_t)r.i((int)z.size())] = (char)r.i(256);
      if (r.chance(.2f)) z.resize((size_t)r.i((int)z.size()));
      BlockPart::unzip(z, u);  // it only has to end, and leave the memory alone
    }
    std::string bomb = t.zip();
    bomb[0] = bomb[1] = bomb[2] = (char)255, bomb[3] = 127;
    check(!BlockPart::unzip(bomb, u) && !BlockPart::unzip("", u) && !BlockPart::unzip(std::string((size_t)BlockPart::ZIP + 1, 'x'), u), "too large is refused before any memory is taken");
    // Pieces in any order, and steps with anything in them.
    const std::string z = t.zip();
    auto give = [&](int no, int all, const std::string &b) {
      MapStep s;
      return s.what = MapStep::GIVE, s.id = no | all << 10, s.bytes = b, s;
    };
    MapStep put;
    put.what = MapStep::PUT, put.put(t.sum(), to(m().cx(p.x), m().cz(p.z), half(p.y)));
    check(!now(put) && why == MapRoom::RESEND, "a part that nobody has sent cannot be put down: " + why);
    check(now(give(0, 2, z.substr(0, 9))) && !now(put), "nor half of one: " + why);
    check(!now(give(0, 0, z)) && !now(give(1, 2, z)) && !now(give(0, 999, z)) && !now(give(0, 1, "")), "pieces that make no sense: " + why);
    check(now(give(0, 2, z.substr(0, 9))) && !now(give(0, 1, z.substr(0, 20))) && !now(put), "a damaged one is forgotten: " + why);
    check(MapRoom::sum() == sum && mapRoom.done[0].empty(), "none of them changes the map, or can be taken back");
    check(now(give(0, 2, z.substr(0, 9))) && now(give(1, 2, z.substr(9))) && now(put) && stands(t, m().cx(p.x), m().cz(p.z), half(p.y)), "in two pieces it arrives: " + why);
    check(now(undo) && MapRoom::sum() == sum, "and goes again");
    mapRoom.forget();
    check(!now(put) && why == MapRoom::RESEND, "whoever comes later cannot know it, so it has to be sent again");
    static const float ODD[] = {0, -1, 1, 3999, -3999, 4001, 1e9f, NAN, INFINITY, .5f, 2047, 2048, 15, 16};
    int did = 0;
    for (int n = 0; n < 4000; n++) {
      MapStep s;
      s.what = r.i(4) == 0 ? MapStep::PUT : r.i(3) == 0 ? MapStep::GIVE : r.chance(.5f) ? MapStep::COPY : MapStep::MOVE;
      s.id = r.chance(.5f) ? r.i(1 << 22) : (int)((uint32_t)r.i(1 << 30) * 2654435761u);
      static const int N[] = {0, 1, 3, 4, 5, 6, 7, 8, 9, 60};
      s.p.resize((size_t)N[r.i(10)]);
      for (vec2 &q : s.p) q = {r.chance(.5f) ? ODD[r.i(14)] : r.r(-500, 500), r.chance(.5f) ? ODD[r.i(14)] : (float)r.i(600)};
      if (r.chance(.3f)) s.bytes = std::string((size_t)r.i(300), (char)r.i(256));
      did += now(s) && s.what != MapStep::GIVE;
      Writer w;
      pass(w, s);
      if (r.chance(.5f) && !w.b.empty()) w.b[(size_t)r.i((int)w.b.size())] = (uint8_t)r.i(256);
      Reader in(w.b.data(), w.b.size());
      MapStep q;
      pass(in, q);
      if (!in.bad) did += now(q) && q.what != MapStep::GIVE;
    }
    check(!wrong(), "the map is in order after steps with anything in them");
    while (now(undo)) {}
    check(MapRoom::sum() == sum, fmt("and %d of them were done and taken back", did));
    // The folder.
    const std::string dir = PartFiles::folder();
    check(dir == T.dir + "/parts", "the parts of a test are not those of the player");
    PartFiles f;
    f.look();
    check(f.all.empty() && !f.bad, "no parts yet");
    check(!f.keep("MY TOWER", t) && f.all.size() == 1 && f.all[0].part == t && f.all[0].name == "MY TOWER", "one is kept");
    check(f.keep("MY TOWER", t) && f.keep("my-tower", t) && f.keep("", t) && f.keep("../X", t), "not twice, and not under any name");
    std::string s, w;
    check(readFile(dir + "/my-tower.part", 1 << 20, s), "it has a file of its own");
    PartFiles::Kept k;
    int good = 0;
    for (int n = 0; n < 4000; n++) {
      std::string v = s;
      if (r.chance(.3f)) v.resize((size_t)r.i((int)v.size()));
      else v[(size_t)r.i((int)v.size())] ^= (char)(1 << r.i(8));
      good += PartFiles::read(v, k, w);
    }
    check(!good, fmt("a damaged file is never taken: %d", good));
    Saves::write(dir, "broken.part", s.substr(0, s.size() - 3)), Saves::write(dir, "huge.part", std::string(BlockPart::ZIP + 999, 'x')), Saves::write(dir, "note.txt", "hello");
    f.look();
    check(f.all.size() == 1 && f.bad == 2, fmt("the damaged ones are left out and counted: %d, %d", (int)f.all.size(), f.bad));
    for (const std::string &q : disk::list(dir)) disk::drop(dir + "/" + q);
  }

  // ---- a second computer ----
  void together() {
    const CellMap start = m();
    std::vector<std::vector<uint8_t>> sent;
    std::array<int, MapStep::WHATS> of{};
    const std::vector<vec3> at = near(30);
    mapRoom.told = [&](int seat, const MapStep &s) {
      StepS q{seat, s};
      of[(size_t)s.what]++, sent.push_back(packed(q));
    };
    for (int n = 0; n < 420; n++) {
      MapStep s;
      const float f = r.f();
      if (f < .2f) s = undo;
      else if (f < .28f) s = redo;
      else if (f < .45f) {  // up into free air, so that enough of them succeed
        const vec3 &p = at[(size_t)r.i((int)at.size())];
        const int i = m().cx(p.x), j = m().cz(p.z);
        s = source(r.chance(.5f) ? MapStep::COPY : MapStep::MOVE, box({p.x, m().y[j * m().GX + i], p.z}, 1 + r.i(9), 1 + r.i(6), 1 + r.i(9)));
        s = with(s, to(i + r.i(30) - 15, j + r.i(30) - 15, half(m().y[j * m().GX + i]) + 40 + r.i(200), r.i(4), r.chance(.5f)));
      } else
        s = ReshapeTest::anyBlocks(r, n);
      Writer w;  // rounded, as Building::decide does it
      pass(w, s);
      Reader in(w.b.data(), w.b.size());
      MapStep q;
      pass(in, q);
      mapRoom.ask(r.i(3), q, nullptr), mapRoom.flush();
    }
    check(!wrong(), "every column is in order after several people");
    mapRoom.told = nullptr;
    const uint32_t sum = MapRoom::sum();
    const CellMap end = m();
    check(mapRoom.replace(start), "the map can be as it was");
    int failed = 0;
    for (const auto &b : sent) {
      Reader in(b.data(), b.size());
      StepS q;
      pass(in, q);
      check(!in.bad, "the step arrives");
      mapRoom.ask(q.seat, q.step, [&](bool ok, const std::string &) { failed += !ok; });
    }
    mapRoom.flush();
    printf("%d steps repeated on a second map: %d copies, %d moves, %d kept parts\n", (int)sent.size(), of[MapStep::COPY], of[MapStep::MOVE], of[MapStep::PUT]);
    check(!failed && MapRoom::sum() == sum && same(m().stand, end.stand) && same(m().thin, end.thin), fmt("the same steps give the same map: %d of them failed", failed));
    check(of[MapStep::COPY] > 3 && of[MapStep::MOVE] > 3 && of[MapStep::PUT] > 3, "with some of each");
    mapRoom.replace(start);
  }

  // ---- how long it takes ----
  void times() {
    BlockPart best;
    MapStep from;
    BlockPart::Origin at{0, 0, 0};
    double worst = 0, find = 0;
    for (const vec3 &p : near(120)) {
      BlockPart t;
      BlockPart::Origin o{0, 0, 0};
      const auto a = std::chrono::steady_clock::now();
      const MapStep s = source(MapStep::COPY, p);
      if (part(s, t, o)) continue;
      const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - a).count();
      if (t.blocks() > best.blocks() && o.lo + 2 * t.high() <= CellMap::HIGHEST) best = t, from = s, at = o, find = ms;
      worst = std::max(worst, ms);
    }
    auto time = [&](const char *what, const std::function<void()> &f) {
      const auto a = std::chrono::steady_clock::now();
      f();
      const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - a).count();
      return printf("  %-34s %7.1f ms\n", what, ms), ms;
    };
    printf("  the largest of 120 structures: %d x %d m, %.0f m high, %d runs, %d bytes packed; found in %.1f ms (at worst %.1f)\n", best.w, best.d, best.high() * .5f,
           (int)(best.col[0].run.size() + best.col[1].run.size()), (int)best.zip().size(), find, worst);
    PartHand h;
    const double a = time("into the hand", [&] { h.hold(best); });
    time("a quarter", [&] { h.spin(1); });
    Put q = to(at.x, at.z, at.lo + best.high());
    q.times = std::max(1, std::min((CellMap::HIGHEST - q.lo) / best.high(), 5)), q.dy = best.high();
    h.turn = 0, h.turned();
    const double b = time("whether it fits", [&] { h.tally(q); });
    printf("  outline of %d lines, %d on top of each other\n", (int)h.edge.size(), q.times);
    mapRoom.worst = 0;
    check(now(with(from, q)), "it stands on itself: " + why);
    printf("  %-34s %7.1f ms\n", "copied", mapRoom.worst);
    mapRoom.worst = 0, check(now(undo), "taken back: " + why);
    printf("  %-34s %7.1f ms\n", "taken back", mapRoom.worst);
    // The limit is for players. A sanitizer takes several times as long, more so beside other tests, and that says nothing about them.
    float slower = 1;
#if defined(__has_feature)
#if __has_feature(thread_sanitizer) || __has_feature(address_sanitizer)
    slower = 10;
#ifdef _WIN32
    slower = 25;  // its sanitizer slows this some 45 times: 1.1 s alone, 2 s beside eight other scenes
#endif
#endif
#endif
    check(a < 200 * slower && b < 200 * slower, "soon enough for whoever holds it");
  }
#include "parts_keys_test.inc"
};
static void testParts(int seed) {
  PartsTest B(seed);
  srand((unsigned)seed);
  if (!beginBlocks(B, "PARTS")) return;
  const uint32_t sum = MapRoom::sum();
  const vec3 p = B.open(gSeat->hero.p, 13);
  auto end = [&](const char *what) { check(MapRoom::sum() == sum, std::string("after ") + what + " the map is as it was"), mapRoom.forget(); };
  B.turns(), end("turning");
  B.cases(p), end("single cases");
  B.limits(p), end("what is refused");
  B.chance(), end("parts by chance");
  B.rubbish(p), end("rubbish");
  B.together(), end("several people");
  B.times(), end("large ones");
  B.keys(p);
  endBlocks(B);
}
#endif
