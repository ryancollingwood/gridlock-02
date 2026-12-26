// ---- taking away what stands on a map out of blocks --------------------------------------
#ifdef GRIDLOCK_LEVEL_MAPS
// On a copy of Melbourne. LOOK=<folder>: pictures.
static void testTaking(int seed) {
  EditTest T;
  if (const char *l = getenv("LOOK")) T.shots = l;
  T.dir = testFolder();
  std::string why;
  saves.dir = T.dir;
  const uint64_t id = MapFiles::copy(MELBOURNE, 0, "BLOCKS", why);
  check(id, "Melbourne can be copied: " + why);
  Level first;
  first.id = 0x7a6e, first.name = "BLOCKS", first.city = OWN_MAP, first.map = id;
  const std::string path = T.dir + "/levels/blocks.txt";
  check(LevelFiles::write(path, first.text()) && levelFiles.begin(path, T.dir + "/maps", why), "the level can be opened: " + why);
  if (gCity != OWN_MAP) return;
  if (!openGL(T.fb)) return check(false, "there is a picture");
  srand((unsigned)seed);
  R.budget = 1e9f;
  saves.open(T.dir);
  game.init();
  front.leave();
  game.mode = Game::PLAY;
  gSeat->in = Input();
  T.frames(30);
  const CellMap &m = cellMap();
  Rng r(seed);

  // Everything that stands there: how much of it hangs together?
  struct One {
    vec3 p;
    size_t runs;
    CellRect r;
    float high;
  };
  std::vector<One> all;
  // Which runs hang together, worked out in another way: all at once.
  std::vector<uint32_t> up(m.stand.run.size());
  for (size_t n = 0; n < up.size(); n++) up[n] = (uint32_t)n;
  auto root = [&](uint32_t n) {
    while (up[n] != n) n = up[n] = up[up[n]];
    return n;
  };
  const auto &F = m.stand.first;
  for (int j = 0; j < m.GZ; j++)
    for (int i = 0; i < m.GX; i++) {
      const int c = j * m.GX + i;
      for (int k = 0; k < 3 && !m.outsideAt(i, j); k++) {  // itself, and the two cells after it
        const int a = i + (k == 1), b = j + (k == 2), d = b * m.GX + a;
        if (m.outsideAt(a, b)) continue;
        for (uint32_t n = F[c]; n < F[c + 1]; n++)
          for (uint32_t q = F[d]; q < F[d + 1]; q++) {
            const CellMap::Run &x = m.stand.run[n], &y = m.stand.run[q];
            if (n != q && y.a <= x.b + 1 && x.a <= y.b + 1 && (x.m == MM_HEDGE) == (y.m == MM_HEDGE)) up[root(n)] = root(q);
          }
      }
    }
  std::map<uint32_t, std::pair<size_t, CellRect>> part;
  std::map<uint32_t, vec3> from;
  for (int j = 0; j < m.GZ; j++)
    for (int i = 0; i < m.GX; i++)
      for (uint32_t n = F[j * m.GX + i]; n < F[j * m.GX + i + 1] && !m.outsideAt(i, j); n++) {
        auto &q = part[root(n)];
        if (!q.first++) from[root(n)] = {m.X0 + i + .5f, m.Y0 + (m.stand.run[n].a + m.stand.run[n].b) * .25f, m.Z0 + j + .5f};
        q.second.add(i, j);
      }
  int large = 0;
  double slow = 0;
  for (const auto &q : part) {
    const vec3 p = from[q.first];
    const auto t = std::chrono::steady_clock::now();
    const Structure s = Structure::at(m, p);
    slow = std::max(slow, std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t).count());
    check(s.kind == Structure::BLOCKS, "there is something where a column is");
    if (s.large) {
      large++;
      const CellRect &r = q.second.second;
      printf("  too large: %d runs, x %d to %d, z %d to %d\n", (int)q.second.first, m.X0 + r.i0, m.X0 + r.i1, m.Z0 + r.j0, m.Z0 + r.j1);
      continue;
    }
    check(s.run[0].size() == q.second.first, fmt("all that hangs together is found: %d, it should be %d", (int)s.run[0].size(), (int)q.second.first));
    all.push_back({p, s.run[0].size() + s.run[1].size(), s.r, s.y1 - s.y0});
  }
  std::sort(all.begin(), all.end(), [](const One &a, const One &b) { return a.runs > b.runs; });
  printf("%d structures, %d are too large; the slowest took %.1f ms\n", (int)all.size(), large, slow);
  for (size_t i = 0; i < std::min<size_t>(12, all.size()); i++) {
    const One &o = all[i];
    printf("  %d x %d m, %.0f m high, %d runs, at %.0f %.0f\n", o.r.i1 - o.r.i0 + 1, o.r.j1 - o.r.j0 + 1, o.high, (int)o.runs, o.p.x, o.p.z);
  }
  check(all.size() > 50, "there are many");
  if (all.size() < 20) return;

  auto take = [&](vec3 p) {
    MapStep s;
    s.what = MapStep::TAKE, s.p = {{p.x, p.z}}, s.id = (int)lroundf((p.y - m.Y0) * 2);
    return s;
  };
  MapStep back, again;
  back.what = MapStep::BACK, again.what = MapStep::AGAIN;
  ReshapeTest::now(take({1e3f, 900, 1e3f}), &why);
  check(why == "nothing stands there", "in the air there is nothing: " + why);
  MapStep odd = take(all[0].p);
  odd.id = 1 << 30, ReshapeTest::now(odd), odd.id = -5, ReshapeTest::now(odd), odd.p = {{NAN, 3}}, ReshapeTest::now(odd), odd.p.clear(), ReshapeTest::now(odd);
  while (ReshapeTest::now(back)) {}
  const uint32_t sum0 = MapRoom::sum();
  const size_t houses0 = m.house.size();
  std::vector<vec3> spots;
  for (size_t i : {(size_t)0, (size_t)1, (size_t)4, all.size() / 8, all.size() / 3}) spots.push_back(all[i].p);
  for (int i = 0; i < 3 && !m.house.empty(); i++) {
    const MapHouse &h = m.house[(size_t)r.i((int)m.house.size())];
    vec2 mid{0, 0};
    for (const MapCorner &c : h.corner) mid = mid + vec2{c.x, c.z} * (1.f / h.corner.size());
    if (Shaping::inside(h, mid) && Structure::at(m, {mid.x, h.y + h.h * .5f, mid.y}).kind == Structure::HOUSE) spots.push_back({mid.x, h.y + h.h * .5f, mid.y});
  }
  int took = 0;
  mapRoom.worst = 0;
  std::vector<uint32_t> sums{sum0};
  for (vec3 p : spots) {
    const Structure s = Structure::at(m, p);
    if (!s.kind) continue;  // it went with another one
    const uint32_t was = MapRoom::sum();
    const size_t runs = m.stand.run.size() + m.thin.run.size();
    check(ReshapeTest::now(take(p), &why), "it can be taken away: " + why);
    took++;
    const Structure next = Structure::at(m, p);  // a hedge beside it may still be there
    const size_t left = m.stand.run.size() + m.thin.run.size();
    check(left + s.run[0].size() + s.run[1].size() == runs, "then it is gone, and nothing else");
    check(!next.kind || next.kind != s.kind || next.run[0].size() != s.run[0].size() || next.y1 != s.y1, "and not to be found again");
    int bare = 0;
    for (int j = s.r.j0; j <= s.r.j1; j++)
      for (int i = s.r.i0; i <= s.r.i1; i++) bare += s.has(i, j) && Shaping(const_cast<CellMap &>(m)).bare(i, j) && m.coverAt(i, j) == MC_NONE;
    check(!bare, fmt("%d cells have no ground to be seen", bare));
    const uint32_t gone = MapRoom::sum();
    check(gone != was && ReshapeTest::now(back) && MapRoom::sum() == was, "it can be taken back");
    check(ReshapeTest::now(again) && MapRoom::sum() == gone, "and done again");
    sums.push_back(gone);
  }
  printf("%d taken away, the slowest step took %.0f ms; %d of %d houses are left\n", took, mapRoom.worst, (int)m.house.size(), (int)houses0);
  {  // it goes through the file
    CellMap copy;
    const std::string s = MapFile::write(m);
    check(MapFile::read(s, copy, why) && MapFile::write(copy) == s && copy.stand.run.size() == m.stand.run.size(), "the file has it: " + why);
  }
  for (int i = took; i > 0; i--) check(ReshapeTest::now(back) && MapRoom::sum() == sums[(size_t)i - 1], "one after the other they come back");
  check(MapRoom::sum() == sum0, "and all is as it was");

  // With the keys of a player: one of middling size that can be seen from the side.
  T.swap();
  check(game.mode == Game::EDIT, "he builds");
  T.tap(K_5);
  auto wait = [&](vec3 p) {
    for (int i = 0; i < 3; i++) W.stream(p, {0, 0, 0}, true), T.frames(3);
  };
  int seen_ = 0;
  const size_t runs0 = m.stand.run.size();
  for (size_t n = all.size() / 60; n < all.size() && seen_ < 3; n += all.size() / 60 + 1) {
    const One &o = all[n];
    if (o.high < 6 || o.r.i1 - o.r.i0 < 6 || o.r.j1 - o.r.j0 < 6) continue;
    const vec3 mid{m.X0 + (o.r.i0 + o.r.i1 + 1) * .5f, 0, m.Z0 + (o.r.j0 + o.r.j1 + 1) * .5f};
    const vec3 at{mid.x, m.land(mid.x, mid.z) + o.high * .4f, mid.z};
    const float far = (o.r.i1 - o.r.i0 + o.r.j1 - o.r.j0) * .5f + 20;
    editor.eye = at + vec3{far, 14, 0};
    wait(at);
    for (int k = 0; k < 8; k++) {
      T.aim(at, turned(vec3{far, 16 + o.high * .4f, 0}, k * TAU / 8));
      const CellRect &q = editor.map.over.r;
      if (editor.map.over.kind == Structure::BLOCKS && !editor.map.over.large && q.i0 == o.r.i0 && q.j0 == o.r.j0 && q.i1 == o.r.i1) break;
    }
    const Structure s = editor.map.over;
    if (s.kind != Structure::BLOCKS || s.large || s.r.i0 != o.r.i0) continue;  // something else is in the way
    seen_++;
    const vec3 hit = editor.at;
    check(!editor.map.edge.empty() && editor.map.about().find("Structure") == 0, "it is outlined and named: " + editor.map.about());
    const std::vector<KeyRow> strip = editor.panel().strip;
    const bool offered = std::any_of(strip.begin(), strip.end(), [](const KeyRow &q) { return !strcmp(q.k, "X") && !strcmp(q.d, "Take it away"); });
    check(strip.size() <= 4 && offered, "X is offered");
    T.look(fmt("take-%d-before", seen_).c_str());
    T.tap(K_FIRE), mapRoom.flush();
    check(editor.say.find("The brush leaves structures") == 0, "the brush says that it does nothing there: " + editor.say);
    const uint32_t sum1 = MapRoom::sum();  // it does shape the land beside it
    T.tap(K_X), mapRoom.flush();
    wait(at);
    check(m.stand.run.size() == runs0 - s.run[0].size(), "X takes it away: " + editor.say);
    const vec3 d = norm(hit - editor.eye);
    check(W.sight(editor.eye, d, 400, true) > len(hit - editor.eye) + 1, "and nothing stops anybody there any more");
    T.look(fmt("take-%d-after", seen_).c_str());
    T.tap(K_T), mapRoom.flush();
    wait(at);
    const float now = W.sight(editor.eye, d, 400, true);
    check(MapRoom::sum() == sum1, "T brings it back: " + editor.say);
    check(fabsf(now - len(hit - editor.eye)) < .1f, fmt("walls and all: %.2f, it was %.2f", now, len(hit - editor.eye)));
    while (ReshapeTest::now(back)) {}
  }
  check(seen_ > 0, fmt("%d of them were taken away with a key", seen_));

  // Footways: V unlocks them, and locks them again.
  auto shown = [&] {
    for (const PanelRow &q : editor.panel().row)
      if (q.name == "Footways") return q.value;
    return std::string();
  };
  vec3 foot{1e9f, 0, 0};
  for (int j = 20; j < m.GZ - 20 && foot.x > 1e8f; j++)
    for (int i = 20; i < m.GX - 20 && foot.x > 1e8f; i++) {
      bool ok = true;
      for (int b = -6; b <= 6 && ok; b++)
        for (int a = -6; a <= 6 && ok; a++)
          ok = Shaping(const_cast<CellMap &>(m)).bare(i + a, j + b) && !m.deckAt(i + a, j + b) && (abs(a) > 1 || abs(b) > 1 || m.coverAt(i + a, j + b) == MC_WALK);
      if (ok) foot = {m.X0 + i + .5f, m.y[(size_t)j * m.GX + i], m.Z0 + j + .5f};
    }
  check(foot.x < 1e8f, "there is an open footway");
  editor.eye = foot + vec3{-4, 9, 0};
  wait(foot);
  T.aim(foot, {-4, 9, 0});
  const uint32_t sumF = MapRoom::sum();
  const float y = m.land(foot.x, foot.z);
  check(shown() == "Locked", "the inspector says that footways are locked: " + shown());
  T.hold(K_FIRE, 40), T.frames(3), mapRoom.flush();  // the last dabs leave after the button is up
  check(m.land(foot.x, foot.z) == y && editor.say.find("The brush leaves footways") == 0, "it stays as it is, and he is told why: " + editor.say);
  while (ReshapeTest::now(back)) {}
  T.tap(K_V);
  check(shown() == "Unlocked", "V unlocks them: " + shown());
  T.look("footway-unlocked");
  T.hold(K_FIRE, 40), T.frames(3), mapRoom.flush();  // the last dabs leave after the button is up
  check(m.land(foot.x, foot.z) > y + .5f, fmt("now it rises: %.2f, it was %.2f", m.land(foot.x, foot.z), y));
  wait(foot);
  const vec3 top{foot.x, m.land(foot.x, foot.z), foot.z};
  T.aim(top, {-7, 5, 0});
  check(fabsf(W.sight(editor.eye, norm(top - editor.eye), 60, true) - len(top - editor.eye)) < .6f, "and what the cross meets rises with it");  // sight goes by half metres
  T.look("footway-raised");
  T.tap(K_T), mapRoom.flush();
  check(MapRoom::sum() == sumF, "T takes it back: " + editor.say);
  T.tap(K_V);
  check(shown() == "Locked" && !editor.map.walks, "V locks them again");
  check(glGetError() == GL_NO_ERROR, "no OpenGL error");
  W.shut();
  for (const char *d : {"/levels", "/maps", ""}) {
    for (const std::string &f : disk::list(T.dir + d)) disk::drop(T.dir + d + "/" + f);
    remove((T.dir + d).c_str());
  }
}
#endif
