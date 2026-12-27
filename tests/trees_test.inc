// Part of TouchTest: the trees that came with the map.
static int standing() { return (int)std::count_if(m().tree.begin(), m().tree.end(), [](const CellMap::Tree &t) { return !t.gone(); }); }
MapStep treeTo(int i, CellMap::Tree to) { return MapStep::tree(i + 1, m().tree[(size_t)i], &to); }
void treeRules() {
  const size_t n = m().tree.size();
  float lo = 99, hi = 0;
  for (const auto &t : m().tree) lo = std::min(lo, t.size()), hi = std::max(hi, t.size());
  printf("%d trees, %.1f to %.1f m high\n", (int)n, lo, hi);
  for (const auto &t : m().tree) check(t == Trees::neat(m(), t), "a tree of the file is as neat() makes it");
  // By chance: moved, sized, copied, taken away, by two people, and taken back.
  const CellMap start = m();
  const uint32_t sum0 = MapRoom::sum();
  record();
  worst();
  double all = 0, most = 0;
  int did[4] = {}, refused = 0;
  std::string last;
  for (int k = 0; k < 400; k++) {
    const int seat = r.i(2), i = r.i((int)m().tree.size());
    const CellMap::Tree t = m().tree[(size_t)i];
    MapStep s;
    const int kind = r.i(4);
    if (kind == 3) s = r.chance(.6f) ? undo : redo;
    else if (t.gone()) continue;
    else {
      CellMap::Tree to{t.x + r.r(-9, 9), t.z + r.r(-9, 9), t.h, t.r};
      if (r.chance(.4f)) to = Trees::sized(m(), to, r.r(1, 40));
      s = kind == 0 ? treeTo(i, to) : kind == 1 ? MapStep::tree(0, to, &to) : MapStep::tree(i + 1, t, nullptr);
    }
    now(s, seat) ? did[kind]++ : refused++;
    const double ms = worst();
    all += ms, most = std::max(most, ms);
    check(m().tree.empty() || !m().tree.back().gone(), "the list ends with a tree");
  }
  mapRoom.told = nullptr;
  printf("%d moved, %d added, %d away, %d taken back, %d refused; a step takes %.1f ms on average, %.1f at most\n", did[0], did[1], did[2], did[3], refused,
         all / std::max(1, did[0] + did[1] + did[2] + did[3] + refused), most);
  check(did[0] > 20 && did[1] > 20 && did[2] > 40 && did[3] > 40, "all of it happens");
  file();
  repeat(start);
  mapRoom.replace(start), mapRoom.forget();
  check(MapRoom::sum() == sum0, "and it is as it was");
  // All that one has done, back and again.
  std::vector<uint32_t> sums{sum0};
  for (int k = 0; k < 200 && sums.size() < 30; k++) {
    const int i = r.i((int)m().tree.size());
    const CellMap::Tree t = m().tree[(size_t)i];
    if (t.gone()) continue;
    const CellMap::Tree to{t.x + r.r(-6, 6), t.z + r.r(-6, 6), t.h, t.r};
    if (now(k % 3 == 0 ? treeTo(i, to) : k % 3 == 1 ? MapStep::tree(0, to, &to) : MapStep::tree(i + 1, t, nullptr))) sums.push_back(MapRoom::sum());
  }
  for (int way = 0; way < 2; way++) {
    for (size_t k = sums.size() - 1; k > 0; k--) check(now(undo) && MapRoom::sum() == sums[k - 1], "one step back: " + why);
    if (!way)
      for (size_t k = 1; k < sums.size(); k++) check(now(redo) && MapRoom::sum() == sums[k], "and again: " + why);
  }
  // The others keep their look: they have their places in the list.
  check(now(MapStep::tree(3, m().tree[2], nullptr)), "the third goes: " + why);
  for (size_t i = 0; i < n; i++) check(i == 2 ? m().tree[i].gone() : m().tree[i] == start.tree[i], "and no other one becomes it");
  check(now(undo), "it is back");
  mapRoom.forget();
}
void treeRubbish() {
  const uint32_t sum0 = MapRoom::sum();
  int i = 0;
  while (Trees::no(m(), {m().tree[(size_t)i].x, m().tree[(size_t)i].z}, i)) i++;
  const CellMap::Tree t = m().tree[(size_t)i];
  auto bad = [&](const char *what, MapStep s) { check(!now(s) && !why.empty() && MapRoom::sum() == sum0, std::string("refused: ") + what); };
  auto to = [&](float x, float z, float h, float q) { return treeTo(i, {x, z, h, q}); };
  bad("nowhere", to(NAN, t.z, t.h, t.r));
  bad("far away", to(3999, t.z, t.h, t.r));
  bad("outside", to((float)m().X0 + .5f, (float)m().Z0 + .5f, t.h, t.r));
  bad("too high", to(t.x, t.z, 60, t.r));
  bad("too wide", to(t.x, t.z, t.h, 39));
  bad("no size", to(t.x, t.z, 0, 0));
  bad("less than none", to(t.x, t.z, -4, 3));
  bad("a size that is no number", to(t.x, t.z, NAN, 3));
  bad("the same", to(t.x, t.z, t.h, t.r));
  MapStep s = to(t.x, t.z, 9, 3);
  s.id = (int)m().tree.size() + 1, bad("a number that no tree has", s);
  s.id = 1 << 30, bad("a number far off", s);
  s = to(t.x, t.z, 9, 3), s.p[0].x += 3, bad("it stood elsewhere", s);
  s = to(t.x, t.z, 9, 3), s.p.pop_back(), bad("a part is missing", s);
  s = to(t.x, t.z, 9, 3), s.type = 7, bad("neither here nor away", s);
  s = MapStep::tree(0, t, nullptr), bad("none goes", s);
  const MapRoad &road = m().road[5];
  bad("in a street", to(road.p[1].x, road.p[1].z, t.h, t.r));
  bad("in a house", to((m().house[9].corner[0].x + m().house[9].corner[2].x) * .5f, (m().house[9].corner[0].z + m().house[9].corner[2].z) * .5f, t.h, t.r));
  bad("in another tree", to(m().tree[(size_t)i + 1].x, m().tree[(size_t)i + 1].z, t.h, t.r));
  bad("at the start", to(m().place.home.x, m().place.home.z, t.h, t.r));
}
// Two people and one tree, and a road through it.
void treeTogether() {
  MapStep road;
  road.what = MapStep::ROAD, road.type = 1;
  int i = -1, had = standing();
  for (int k = 0; k < (int)m().tree.size() && i < 0; k++) {  // one with room for a road
    const CellMap::Tree q = m().tree[(size_t)k];
    if (Trees::no(m(), {q.x, q.z}, k) || Trees::no(m(), {q.x + 2, q.z}, k) || Trees::no(m(), {q.x + 4, q.z}, k)) continue;
    road.p = {{q.x - 20, q.z}, {q.x + 20, q.z}};
    if (!now(road)) continue;
    if (Trees::at(m(), k).gone()) i = k;
    check(now(undo) && MapRoom::sum() != 0, "the road goes again: " + why);
  }
  check(i >= 0, "there is a tree with room for a road");
  if (i < 0) return;
  mapRoom.forget();
  const uint32_t sum0 = MapRoom::sum();  // numbers are never used twice, so it is not quite what it was
  CellMap::Tree t = m().tree[(size_t)i];
  CellMap::Tree to = t;
  to.x += 2;
  check(now(treeTo(i, to), 0), "the first moves it: " + why);
  const CellMap::Tree mid = m().tree[(size_t)i];
  to.x += 2;
  check(now(treeTo(i, to), 1), "then the other one: " + why);
  check(!now(undo, 0) && MapRoom::sum() != sum0, "what the first did cannot be taken back any more: " + why);
  check(now(undo, 1) && m().tree[(size_t)i] == mid, "what the second did can: " + why);
  check(now(treeTo(i, t), 1) && MapRoom::sum() == sum0, "and it stands where it stood: " + why);
  mapRoom.forget();
  road.p = {{t.x - 20, t.z}, {t.x + 20, t.z}};
  const std::vector<CellMap::Tree> before = m().tree;
  const bool drawn = now(road);
  printf("a road at %.0f %.0f fells %d trees\n", t.x, t.z, had - standing());
  check(drawn && m().tree.size() > (size_t)i && m().tree[(size_t)i].gone(), "a road through it fells it: " + why);
  int far = 0;  // meanwhile somebody moves another one
  while (len(vec2{m().tree[(size_t)far].x - t.x, m().tree[(size_t)far].z - t.z}) < 60 || m().tree[(size_t)far].gone()) far++;
  CellMap::Tree o = m().tree[(size_t)far];
  const CellMap::Tree left = o;
  for (int k = 0; k < 40 && o == left; k++) {
    CellMap::Tree q = left;
    q.x += r.r(-4, 4), q.z += r.r(-4, 4);
    if (now(treeTo(far, q), 1)) o = m().tree[(size_t)far];
  }
  check(!(o == left), "another tree has been moved");
  check(now(undo, 0) && m().tree[(size_t)i] == t && standing() == had, "without the road all of them are there again: " + why);
  check(m().tree[(size_t)far] == o, "and what the other one did stays");
  check(now(undo, 1) && m().tree == before, "until it is taken back as well: " + why);
  mapRoom.forget();
}
void treeKeys() {
  T.swap();
  check(game.mode == Game::EDIT, "he builds");
  T.tool(Editor::PROP);
  T.tap(K_AIM);  // nothing in his hand
  const uint32_t sum0 = MapRoom::sum();
  auto top = [&](const CellMap::Tree &t) { return vec3{t.x, m().land(t.x, t.z) + 1.2f, t.z}; };
  int i = -1;
  vec3 from{-9, 4, 3};
  for (int k = 0; k < (int)m().tree.size() && i < 0; k++) {
    const CellMap::Tree t = m().tree[(size_t)k];
    bool ok = !Trees::no(m(), {t.x, t.z}, k) && t.size() > 5;
    for (int b = -8; b <= 8 && ok; b++)
      for (int a = -12; a <= 8 && ok; a++) ok = Shaping(const_cast<CellMap &>(m())).bare(m().cx(t.x) + a, m().cz(t.z) + b) && (a * a + b * b < 2 || !Trees::no(m(), {t.x + a, t.z + b}, k));
    if (ok) i = k;
  }
  check(i >= 0, "there is a tree with room around it");
  if (i < 0) return;
  const CellMap::Tree t = m().tree[(size_t)i];
  wait(top(t));
  T.aim(top(t), from);
  check(editor.trees.over == i && !editor.under.on, fmt("the cross points to it: %d, not %d", editor.trees.over, i));
  T.look("tree-1-under-the-cross");
  T.tap(K_FIRE);
  check(editor.trees.on && editor.panel().title == "Tree", "a click takes it into his hand");
  T.aim(top(t) + vec3{3, -1.2f, 4}, from);
  T.look("tree-2-in-hand");
  T.tap(K_FIRE), settle();
  CellMap::Tree q = m().tree[(size_t)i];
  check(!editor.trees.on && fabsf(q.x - t.x - 3) < .8f && fabsf(q.z - t.z - 4) < .8f && q.h == t.h && q.r == t.r, fmt("another puts it there: %.1f %.1f; ", q.x - t.x, q.z - t.z) + editor.say);
  wait(top(q));
  T.look("tree-3-moved");
  T.aim(top(q), from);
  check(editor.trees.over == i, "it can be pointed to at its new place");
  T.tap(K_FIRE);
  gSeat->in.down[K_IMP] = true, T.frames(60), gSeat->in.down[K_IMP] = false;
  T.aim(top(q) + vec3{0, -1.2f, 0}, from);
  T.tap(K_FIRE), settle();
  check(m().tree[(size_t)i].size() > t.size() + 1, fmt("O makes it larger: %.1f m, it was %.1f; ", m().tree[(size_t)i].size(), t.size()) + editor.say);
  q = m().tree[(size_t)i];
  wait(top(q));
  T.look("tree-4-larger");
  T.aim(top(q), from);
  const size_t n = m().tree.size();
  T.tap(K_ENTER);
  check(editor.trees.on && editor.trees.i < 0, "F takes a copy");
  for (float x : {-4.f, -8.f}) T.aim(top(t) + vec3{x, -1.2f, 0}, from), T.tap(K_FIRE), settle();
  check(m().tree.size() == n + 2 && m().tree.back().h == q.h, "and he plants two of them: " + editor.say);
  T.aim(top(m().tree[(size_t)i]) + vec3{0, -1.2f, 0}, from), T.tap(K_FIRE), settle();
  check(m().tree.size() == n + 2 && editor.say.find("another tree") != std::string::npos, "but not in another one: " + editor.say);
  T.tap(K_AIM);
  check(!editor.trees.on, "RMB puts it away");
  wait(top(t));
  T.look("tree-5-copies");
  T.aim(top(m().tree.back()), from), T.tap(K_X), settle();
  check(m().tree.size() == n + 1, "X takes it away: " + editor.say);
  ware(Editor::PROP, "Tree of the map");
  check(editor.trees.on && editor.trees.i < 0, "the catalogue has a new one");
  tabKey(true), T.frames(2), T.photo("tree-6-catalogue"), tabKey(false), T.frames(1);
  T.aim(top(t) + vec3{-4, -1.2f, 5}, from), T.tap(K_FIRE), settle();
  check(m().tree.size() == n + 2, "which he plants: " + editor.say);
  T.tap(K_CAM);
  check(!editor.trees.on && editor.full, "C goes on to the props");
  T.tap(K_AIM);
  for (int k = 0; k < 6; k++) T.tap(K_T), settle();
  check(MapRoom::sum() == sum0, "T takes all of it back: " + editor.say);
  for (int k = 0; k < 6; k++) T.tap(K_RESET), settle();
  check(MapRoom::sum() != sum0 && m().tree.size() == n + 2, "R does it again: " + editor.say);
  for (int k = 0; k < 6; k++) T.tap(K_T), settle();
  check(MapRoom::sum() == sum0, "and back");
}
static void trees(int seed) {
  TouchTest B(seed);
  if (!B.begin(seed, "TREES")) return;
  B.treeRules();
  B.treeRubbish();
  B.treeTogether();
  B.treeKeys();
  B.end();
}
