// ---- what a conversion leaves: blocks that hang in the air, and holes in walls -------------------
#ifdef GRIDLOCK_LEVEL_MAPS
// On a copy of Melbourne. LOOK=<folder>: pictures.
struct RepairTest : PartsTest {
  explicit RepairTest(int seed) : PartsTest(seed) {}
  typedef Blocks::Spot Spot;
  static bool holds(const LooseBlocks &q, Spot s) {
    for (const BlockPart::Bit &b : BlockPart::bits(m(), q.run))
      if (b.i == s.i && b.j == s.j && s.lo >= b.r.a && s.lo < b.r.b) return true;
    return false;
  }
  static int found(const std::vector<LooseBlocks> &v, Spot s) {
    int n = 0;
    for (const LooseBlocks &q : v) n += holds(q, s);
    return n;
  }
  void add(std::vector<Spot> v, int stuff = MM_BRICK, bool half = false) { check(now(MapStep::blocks(MapStep::ADD, v, half, ++pulls, stuff)), "it is built: " + why); }
  // The slow way: what reaches the ground, a deck, the edge or a house by touching is held. One material for each cell and half metre is not needed for that.
  void compare(const std::vector<LooseBlocks> &v) {
    std::vector<uint8_t> loose[2] = {std::vector<uint8_t>(m().stand.run.size(), 0), std::vector<uint8_t>(m().thin.run.size(), 0)};
    for (const LooseBlocks &q : v)
      for (int k = 0; k < 2; k++)
        for (uint32_t n : q.run[k]) check(!loose[k][n], "no run is in two of them"), loose[k][n] = 1;
    int touch = 0, ground = 0;
    for (int k = 0; k < 2; k++) {
      const CellMap::Columns &c = k ? m().thin : m().stand;
      for (int j = 0; j < m().GZ; j++)
        for (int i = 0; i < m().GX; i++)
          for (uint32_t n = c.first[j * m().GX + i]; n < c.first[j * m().GX + i + 1]; n++) {
            if (!loose[k][n]) continue;
            ground += m().Y0 + c.run[n].a * .5f < m().y[j * m().GX + i] + .6f || m().outsideAt(i, j);
            for (int d = 0; d < 9; d++) {
              const int a = i + d % 3 - 1, b = j + d / 3 - 1;
              if (!m().on(a, b)) continue;
              for (int s = 0; s < 2; s++) {
                const CellMap::Columns &o = s ? m().thin : m().stand;
                for (uint32_t e = o.first[b * m().GX + a]; e < o.first[b * m().GX + a + 1]; e++)
                  touch += !loose[s][e] && o.run[e].a <= c.run[n].b && c.run[n].a <= o.run[e].b;
              }
            }
          }
    }
    check(!touch && !ground, fmt("none of them stands on the ground (%d) or touches what does (%d)", ground, touch));
  }
  void floating(vec3 p) {
    const uint32_t sum = MapRoom::sum();
    const auto t0 = std::chrono::steady_clock::now();
    const std::vector<LooseBlocks> first = LooseBlocks::all(m());
    const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
    printf("%d floating pieces in Melbourne, found in %.1f ms\n", (int)first.size(), ms);
    check(first.size() > 50 && first.size() < 400 && ms < 1000, "Melbourne has some");
    compare(first);
    const int i = m().cx(p.x), j = m().cz(p.z), h = half(p.y);
    add({{i, j, h}, {i, j, h + 2}, {i, j, h + 4}});                          // a post that stands
    add({{i + 1, j + 1, h + 6}}, MM_STONE);                                  // held at a corner of it only
    add({{i + 5, j, h + 6}, {i + 6, j, h + 6}, {i + 7, j + 1, h + 8}});      // hangs, held together at an edge
    add({{i + 5, j, h + 10}}, MM_STONE);                                     // hangs over it, with a gap
    add({{i - 5, j, h + 1}}, MM_STONE, true);                                // half a metre above the ground: it nearly touches it
    std::vector<LooseBlocks> v = LooseBlocks::all(m());
    check(v.size() == first.size() + 2, fmt("two more: %d and %d", (int)first.size(), (int)v.size()));
    check(!found(v, {i, j, h + 4}) && !found(v, {i + 1, j + 1, h + 6}) && !found(v, {i - 5, j, h + 1}), "what stands, or is held at a corner, is none");
    check(found(v, {i + 5, j, h + 6}) == 1 && found(v, {i + 7, j + 1, h + 8}) == 1 && found(v, {i + 5, j, h + 10}) == 1, "what hangs is found once");
    for (const LooseBlocks &q : v)
      if (holds(q, {i + 5, j, h + 6})) {
        check(q.blocks == 6 && q.a == h + 6 && q.b == h + 10 && q.r.i0 == i + 5 && q.r.i1 == i + 7 && q.m == MM_BRICK, "with its size and material");
        const uint32_t was = MapRoom::sum();
        const auto had = stuff();
        check(now(LooseList::step(q)), "it goes: " + why);
        auto less = had;
        less[MM_BRICK] -= 6;
        check(stuff() == less && !wrong(), "it, and nothing else");
        check(LooseBlocks::all(m()).size() == first.size() + 1, "and is not found any more");
        check(now(undo) && MapRoom::sum() == was, "in one step that can be taken back");
      }
    MapStep s;
    s.what = MapStep::LOOSE, s.p = {{m().X0 + i + .5f, m().Z0 + j + .5f}}, s.id = h + 2;
    check(!now(s), "what stands does not go: " + why);
    s.id = h + 40;
    check(!now(s), "nor does air: " + why);
    s.p.clear();
    check(!now(s), "nor nothing: " + why);
    add({{i + 5, j, h}, {i + 5, j, h + 2}, {i + 5, j, h + 4}});
    check(LooseBlocks::all(m()).size() == first.size() + 1, "a post below it, and it stands");
    while (now(undo)) {}
    // Those of the city, by steps: as many as can be taken back, and then all.
    int gone = 0, some = 0;
    mapRoom.forget();
    for (size_t n = 0; n < 50; n++) some += now(LooseList::step(first[n]));
    while (now(undo)) some--;
    check(!some && MapRoom::sum() == sum, "fifty of the city go and come back");
    for (const LooseBlocks &q : first) gone += now(LooseList::step(q));
    check(gone == (int)first.size() && LooseBlocks::all(m()).empty(), fmt("all of the city can go: %d of %d", gone, (int)first.size()));
    check(!wrong(), "every column is in order");
    mapRoom.forget();
  }
  // A wall of 9 by 1 cells along x, 6 m high, with a hole; and a roof.
  void holes(vec3 p) {
    const uint32_t sum = MapRoom::sum();
    const int i = m().cx(p.x) - 4, j = m().cz(p.z), h = half(p.y);
    Blocks::Region w = box(p, 9, 6, 1);
    check(now(MapStep::blocks(MapStep::ADD, w, MM_BRICK)), "a wall: " + why);
    const uint32_t wall = MapRoom::sum();
    const vec3 in{0, 0, 1};
    auto cut = [&](std::vector<Spot> v) { check(now(MapStep::blocks(MapStep::RUB, v, true, ++pulls)), "a hole: " + why); };
    auto close = [&](const BlockHole &q) { return now(MapStep::blocks(MapStep::ADD, q.spot, true, ++pulls, q.m)); };
    std::vector<Spot> hole;
    for (int a = 3; a < 6; a++)
      for (int b = 4; b < 8; b++)
        if (a != 5 || b != 7) hole.push_back({i + a, j, h + b});
    cut(hole);
    BlockHole q = BlockHole::find(m(), {i + 4, j, h + 5}, in);
    check(q.spot.size() == hole.size() && q.axis == 2 && q.m == MM_BRICK, fmt("the hole is found, %d of %d, of brick", (int)q.spot.size(), (int)hole.size()));
    check(close(q) && MapRoom::sum() == wall, "and closed without a trace: " + why);
    now(undo);
    check(BlockHole::find(m(), {i + 4, j - 1, h + 5}, in).none() && BlockHole::find(m(), {i - 3, j, h + 5}, in).none() && BlockHole::find(m(), {i + 4, j, h + 30}, in).none(),
          "in front of it, beside it and in the sky there is none");
    now(undo);
    cut({{i, j, h + 4}, {i + 1, j, h + 4}});
    check(BlockHole::find(m(), {i + 1, j, h + 4}, in).none(), "a notch at the end is open");
    now(undo);
    cut({{i + 4, j, h}, {i + 4, j, h + 1}, {i + 4, j, h + 2}});
    q = BlockHole::find(m(), {i + 4, j, h + 1}, in);
    const size_t above = 3 - (size_t)(BlockHole::at(m(), i + 4, j, h) >= 0);  // the lowest may lie in the ground, all but a finger's breadth
    check(q.spot.size() == above, fmt("down to the ground, which closes it below: %d of %d", (int)q.spot.size(), (int)above));
    check(close(q) && (above < 3 || MapRoom::sum() == wall), "and it can be closed: " + why);
    now(undo), now(undo);
    check(MapRoom::sum() == wall, "back");
    std::vector<Spot> large;
    for (int a = 1; a < 8; a++)
      for (int b = 1; b < 9; b++) large.push_back({i + a, j, h + b});
    cut(large);
    check(BlockHole::find(m(), {i + 4, j, h + 5}, in).none(), "56 half metres are too large for a hole");
    now(undo);
    // Three cells thick: the wall is filled through, and a room behind it is not.
    Blocks::Region thick = box(p + vec3{0, 0, 1}, 9, 6, 3);
    now(MapStep::blocks(MapStep::ADD, thick, MM_STONE));
    const uint32_t three = MapRoom::sum();
    std::vector<Spot> through;
    for (int d = 0; d < 3; d++) through.push_back({i + 4, j + d, h + 5}), through.push_back({i + 4, j + d, h + 6});
    cut(through);
    q = BlockHole::find(m(), {i + 4, j, h + 5}, in);
    check(q.spot.size() == 6 && q.m == MM_BRICK, fmt("a hole through three cells is filled through: %d", (int)q.spot.size()));
    check(BlockHole::find(m(), {i + 4, j + 2, h + 5}, vec3{0, 0, -1}).spot.size() == 6, "from the other side as well");
    now(undo);
    check(MapRoom::sum() == three, "back");
    while (now(undo)) {}
    // A roof, one block thick, over a room.
    const Blocks::Region roof = [&] { auto r_ = box(p, 9, .5f, 9); return r_.lo += 10, r_.hi += 10, r_; }();
    now(MapStep::blocks(MapStep::ADD, roof, MM_SLATE));
    cut({{i + 4, j, h + 10}, {i + 5, j, h + 10}, {i + 5, j + 1, h + 10}});
    q = BlockHole::find(m(), {i + 4, j, h + 10}, {0, -1, 0});
    check(q.spot.size() == 3 && q.axis == 1 && q.m == MM_SLATE, fmt("a hole in a roof: %d", (int)q.spot.size()));
    while (now(undo)) {}
    check(MapRoom::sum() == sum, "nothing is left");
    mapRoom.forget();
  }
  // In every wall of the city something is taken out, and found again.
  void chance() {
    const uint32_t sum = MapRoom::sum();
    int made = 0, right = 0, open = 0;
    for (int n = 0; n < 60000 && made < 150; n++) {
      const int i = r.i(m().GX), j = r.i(m().GZ), c = j * m().GX + i;
      if (m().outsideAt(i, j) || m().stand.first[c] == m().stand.first[c + 1]) continue;
      const CellMap::Run &q = m().stand.run[m().stand.first[c]];
      if (q.b - q.a < 8 || q.m <= MM_CORE) continue;
      const Spot s{i, j, q.a + 3 + r.i(q.b - q.a - 6)};
      // Full on all four sides in a plane, and open in front: a wall.
      const auto full = [&](int a, int b, int d) { return BlockHole::at(m(), i + a, j + b, s.lo + d) >= 0; };
      const bool ew = full(1, 0, 0) && full(-1, 0, 0) && (!full(0, 1, 0) || !full(0, -1, 0));
      if (!ew || !full(0, 0, 1) || !full(0, 0, -1) || Blocks::free(Shaping(const_cast<CellMap &>(m())), i, j, s.lo, s.lo + 1)) continue;
      if (BlockHole::at(m(), i + 1, j, s.lo) <= MM_CORE && BlockHole::at(m(), i - 1, j, s.lo) <= MM_CORE && BlockHole::at(m(), i, j, s.lo + 1) <= MM_CORE &&
          BlockHole::at(m(), i, j, s.lo - 1) <= MM_CORE)
        continue;  // nothing but filling round it: there is no material to take
      const float way_ = full(0, -1, 0) ? -1.f : 1.f;
      const uint32_t was = MapRoom::sum();
      const std::vector<uint8_t> before = grid({i, j, i, j});  // not the sum: two runs of one material on each other may be one now
      if (!now(MapStep::blocks(MapStep::RUB, {s}, true, ++pulls))) continue;
      if (BlockHole::at(m(), s.i, s.j, s.lo) >= 0) {  // it lies in the ground, where nobody sees it
        now(undo);
        continue;
      }
      made++;
      const BlockHole k = BlockHole::find(m(), s, {0, 0, way_});
      if (k.spot.size() == 1 && k.m == q.m) right++;
      else open += k.none();
      if (k.none()) printf("  not found: %d %d %d, at the edge: %d\n", s.i, s.j, s.lo, m().outsideAt(i + 1, j) || m().outsideAt(i - 1, j));
      if (k.spot.size() == 1 && k.m == q.m) check(now(MapStep::blocks(MapStep::ADD, k.spot, true, ++pulls, k.m)) && grid({i, j, i, j}) == before, "closed without a trace: " + why), now(undo);
      now(undo);
      check(MapRoom::sum() == was, "back");
    }
    printf("%d holes made in the walls of the city: %d closed as they were, %d not found\n", made, right, open);
    check(made > 50 && !open, "every hole is found");
    check(right > made / 2, "and most of them get the material they had");
    mapRoom.forget();
    check(MapRoom::sum() == sum, "the city is as it was");
  }
  void keys(vec3 p) {
    MapTool &k = editor.map;
    const int i = m().cx(p.x), j = m().cz(p.z), h = half(p.y);
    add({{i + 2, j + 2, h + 8}, {i + 3, j + 2, h + 8}, {i + 3, j + 3, h + 8}}, MM_ORANGE);
    check(now(MapStep::blocks(MapStep::ADD, box(p + vec3{0, 0, -5}, 9, 6, 1), MM_BRICK)), "a wall: " + why);
    const uint32_t wall = MapRoom::sum();
    check(now(MapStep::blocks(MapStep::RUB, {{i, j - 5, h + 4}, {i + 1, j - 5, h + 4}, {i + 1, j - 5, h + 2}}, false, ++pulls)), "with a hole");
    const uint32_t hole = MapRoom::sum();
    gSeat->hero.p = p;
    T.swap();
    T.tool(Editor::BLOCKS);
    auto value = [&](const char *name) {
      for (const PanelRow &q : editor.panel().row)
        if (q.name == name) return q.value;
      return std::string("-");
    };
    wait(p);
    editor.eye = p + vec3{-6, 6, 6}, T.frames(2);
    ware("Floating blocks");
    T.frames(2);
    const int all = (int)k.loose.all.size();
    check(all > 50 && k.loose.it() && holds(*k.loose.it(), {i + 2, j + 2, h + 8}), "it begins with the nearest one");
    check(value("Which one") == fmt("1 of %d", all) && value("Most of it is") == Blocks::name(MM_ORANGE) && value("Blocks (0.5 m)") == "6", "the inspector says which, and what it is");
    T.tap(K_SHOVE);
    const vec3 other = editor.eye;
    check(k.loose.now == 1 && len(other - p) > 5, "L goes to the next");
    int seen = 0;
    for (int n = 0; n < 12; n++) {
      T.tap(K_SHOVE);
      const LooseBlocks &q = *k.loose.it();
      const vec3 c = LooseList::middle(q), d = norm(c - editor.eye);
      seen += dot(d, editor.dir()) > .99f && len(c - editor.eye) < 70;
      if (n == 3) wait(c), T.look("repair-1-next");
    }
    check(seen == 12, fmt("and the camera looks at each: %d of 12", seen));
    for (int n = 0; n < 13; n++) T.tap(K_KICK);
    check(k.loose.now == 0, "J goes back");
    wait(p), T.look("repair-2-orange");
    T.tap(K_X), settle();
    check((int)k.loose.all.size() == all - 1 && !found(k.loose.all, {i + 2, j + 2, h + 8}), "X takes it away: " + editor.say);
    T.tap(K_T), settle();
    check((int)k.loose.all.size() == all && MapRoom::sum() == hole, "and T brings it back");
    T.tap(K_SHOVE);
    T.aim({p.x + 3, m().Y0 + (h + 9) * .5f, p.z + 2}, {-6, 4, -5}), T.tap(K_FIRE);
    check(k.loose.it() && holds(*k.loose.it(), {i + 2, j + 2, h + 8}), "a click chooses the one under the cross: " + editor.say);
    const uint32_t was = MapRoom::sum();
    T.aim(p + vec3{0, 0, 3}, {-6, 4, 3}), T.tap(K_FIRE);
    check(MapRoom::sum() == was && editor.sayT > 0, "beside it he is told so: " + editor.say);
    // The hole, looked into from a slope.
    ware("Close a hole");
    T.aim({p.x + .4f, m().Y0 + (h + 5) * .5f, p.z - 5}, {-2, 1, 7});
    check(k.hole.spot.size() == 6 && k.hole.m == MM_BRICK, fmt("the hole under the cross is shown: %d", (int)k.hole.spot.size()));
    wait(p), T.look("repair-3-hole");
    check(MapRoom::sum() == hole, "nothing has changed yet");
    T.tap(K_FIRE), settle();
    check(MapRoom::sum() == wall, "a click closes it: " + editor.say);
    T.look("repair-4-closed");
    T.tap(K_T), settle();
    check(MapRoom::sum() == hole, "in one step");
    T.aim(p + vec3{4, 0, 4}, {-6, 4, 3});
    check(k.hole.none(), "on open ground there is none");
    T.tap(K_FIRE), settle();
    check(MapRoom::sum() == hole, "and a click does nothing: " + editor.say);
    tabKey(true), T.frames(2), T.photo("repair-5-catalogue"), tabKey(false), T.frames(1);
    T.swap();
  }
};
static void testRepair(int seed) {
  RepairTest B(seed);
  srand((unsigned)seed);
  if (!beginBlocks(B, "REPAIR")) return;
  const vec3 p = B.open(gSeat->hero.p, 13);
  B.holes(p);
  B.chance();
  const uint32_t sum = MapRoom::sum();
  B.keys(p);
  while (B.now(B.undo)) {}
  check(MapRoom::sum() == sum, "all of it can be taken back");
  B.floating(p);
  endBlocks(B);
}
#endif
