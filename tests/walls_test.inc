// ---- rows of windows, edges of roofs, and shapes dressed like buildings -----------------------------------
// Their lines in a file, damaged ones too, where they may be, several players, the picture, the keys of a player, and dressed shapes in place of buildings of
// New York, by day, by night and from afar. LOOK=<folder>: pictures. TIME=1: how long tiles with and without them take.
struct WallsTest {
  static WallAbove any(Rng &r, int side, int high) {
    WallAbove q;
    q.side = side, q.kind = r.i(ABOVE_N), q.win = r.i(WINDOW_N), q.roof = r.i(ROOF_N), q.look = r.i(WallAbove::LOOKS + 1);
    q.first = r.i(std::max(1, high - 100)), q.floor = WallAbove::LOWEST + r.i(WallAbove::HIGHEST - WallAbove::LOWEST + 1);
    q.wall = r.i(0x1000000), q.trim = r.i(0x1000000);
    return q;
  }
  static int wear(Rng &r, Edit &e) {
    e.shape.above.clear();
    ShapeBody b;
    if (b.make(e.shape, e.size)) return 0;
    for (int i = 0; i < e.shape.sides(); i++) {
      ShapeBody::Wall w;
      if (!b.wall(e.shape, i, w) || w.high < 1 || r.i(4) == 0) continue;
      WallAbove q = any(r, i, (int)(w.high * 1000));
      for (const WallFront &f : e.shape.fronts)
        if (f.side == i) q.first = std::max(q.first, f.h);
      e.shape.above.push_back(q);
      if (b.fronts(e.shape)) e.shape.above.pop_back();
    }
    return (int)e.shape.above.size();
  }
};
static void testWallLines(int seed) {
  typedef FrontsTest X;
  Rng r((uint32_t)seed);
  std::string why;
  size_t line = 0, block = 0;
  int n = 0;
  for (int i = 0; i < 1200; i++) {
    Edit e = i % 2 ? X::box({0, 60, 0}, {6.f + r.i(34), 4.f + r.i(36), 6.f + r.i(34)}, r.i(SHAPE_LOOK_N)) : anyShape(r, {-900, 60, -900}, 90), d;
    if (i % 2 == 0) e.size = {8.f + r.i(30), 4.f + r.i(30), 8.f + r.i(30)};
    e.id = Level::LAST - 1 - i % 2;
    if (Level::check(e)) continue;
    if (i % 3) X::wear(r, e, 20);
    if (!WallsTest::wear(r, e)) continue;
    if (i % 4 == 0) TextureTest::wear(r, e.shape);
    if (const char *no = Level::check(e)) return check(false, no);
    const std::string s = Level::line(e);
    block = std::max(block, s.size()), n += (int)e.shape.above.size();
    for (size_t a = 0, b; a < s.size(); a = b + 1) b = std::min(s.size(), s.find('\n', a)), line = std::max(line, b - a);
    check(Level::one(s, d, why) && d == e, "it comes back: " + s + ": " + why);
  }
  printf("%d walls with windows; the longest line has %d letters, the longest shape %d\n", n, (int)line, (int)block);
  check(line <= (size_t)Level::LINE && block <= (size_t)Level::BLOCK && n > 1500, "all of it fits");
  {  // as much as one shape can have: is it still one block?
    Edit e = X::box({0, 60, 0}, {38, 39, 38});
    e.id = Level::LAST - 1;
    e.shape.corners = Shape::CORNERS;
    for (int i = 0; i < Shape::CORNERS; i++) {
      const double a = (i + .5) * 2 * 3.14159265 / Shape::CORNERS;
      e.shape.corner[i].x = (int)lround(1000 * cos(a) / cos(3.14159265 / 16)), e.shape.corner[i].z = (int)lround(1000 * sin(a) / cos(3.14159265 / 16));
    }
    for (int i = 0; i < Shape::CORNERS; i++) {
      TexFit t;
      t.side = i, t.size = 9999, t.x = t.y = -39999, t.turn = 359;
      e.shape.skin.push_back(t);
      WallAbove q;
      q.side = i, q.kind = 2, q.first = 30001, q.floor = 5999, q.win = 1, q.roof = 3, q.look = 99;
      e.shape.above.push_back(q);
    }
    for (int i = 0; i < WallFront::MOST; i++) {
      WallFront f = X::of(1, i % 16, i / 16 * 3000);
      f.kind = 0, f.w = 3001, f.x = i / 16 * 3500, f.h = 7999, f.art = 1, f.form = 3, f.look = 99;
      e.shape.fronts.push_back(f);
    }
    const char *no = Level::check(e);
    if (no) printf("  the fullest shape: %s\n", no);
    Edit d;
    const std::string s = Level::line(e);
    printf("the fullest shape has %d letters\n", (int)s.size());
    check(no || (s.size() <= (size_t)Level::BLOCK && Level::one(s, d, why) && d == e), "and comes back: " + why);
  }
  const std::string box = "shape 1000 1 60 3 yaw 0 size 20 12 20 look brick 9c5b45 plan -1000,-1000 1000,-1000 1000,1000 -1000,1000";
  const std::string wall = "above of 1000 0 tenement from 4.300 floor 3.400 windows arched roof brackets look 3 wall 9c5b45 trim c8b8a0";
  Edit d;
  check(Level::one(box + "\n" + wall, d, why) && d.shape.above.size() == 1, "a wall is read: " + why);
  check(Level::line(d).substr(Level::line(d).find('\n') + 1) == wall, "and written the same: " + Level::line(d));
  for (const char *no :
       {"above",
        "above of 1000",
        "above of 1000 0",
        "above of 1000 0 tenement",
        "above of 1000 0 castle from 4 floor 3 roof any wall 9c5b45 trim c8b8a0",
        "above of 1000 all tenement from 4 floor 3 roof any wall 9c5b45 trim c8b8a0",
        "above of 1000 top tenement from 4 floor 3 roof any wall 9c5b45 trim c8b8a0",
        "above of 1000 4 tenement from 4 floor 3 roof any wall 9c5b45 trim c8b8a0",
        "above of 1000 0 tenement from -1 floor 3 roof any wall 9c5b45 trim c8b8a0",
        "above of 1000 0 tenement from 12 floor 3 roof any wall 9c5b45 trim c8b8a0",
        "above of 1000 0 tenement from 4 floor 2 roof any wall 9c5b45 trim c8b8a0",
        "above of 1000 0 tenement from 4 floor 7 roof any wall 9c5b45 trim c8b8a0",
        "above of 1000 0 tenement from nan floor 3 roof any wall 9c5b45 trim c8b8a0",
        "above of 1000 0 tenement from 4 floor 3 roof dome wall 9c5b45 trim c8b8a0",
        "above of 1000 0 tenement from 4 floor 3 windows round roof any wall 9c5b45 trim c8b8a0",
        "above of 1000 0 tenement from 4 floor 3 roof any look 100 wall 9c5b45 trim c8b8a0",
        "above of 1000 0 tenement from 4 floor 3 roof any wall red trim c8b8a0",
        "above of 1000 0 tenement from 4 floor 3 roof any wall 9c5b45",
        "above of 1000 0 tenement from 4 floor 3 roof any wall 9c5b45 trim c8b8a0 more",
        "above of 1000 0 tenement from 4 floor 3 roof any wall 9c5b45 trim c8b8a0\nabove of 1000 0 tenement from 4 floor 3 roof any wall 9c5b45 trim c8b8a0",
        "front of 1000 0 shop at 1 wide 6 high 5 trim c8bba0\nabove of 1000 0 tenement from 4 floor 3 roof any wall 9c5b45 trim c8b8a0"}) {
    Level b;
    check(!Level::one(box + "\n" + no, d, why), std::string("this makes no sense: ") + no);
    check(!Level::parse(levelWith(box + "\n" + no), b, why) && !why.empty(), std::string("nor in a file: ") + no);
  }
  int taken = 0;
  for (int i = 0; i < 4000; i++) {  // damaged anywhere
    std::string s = box + "\n" + wall;
    for (int k = 1 + r.i(3); k > 0; k--) s[(size_t)r.i((int)s.size())] = (char)(r.i(20) ? 32 + r.i(95) : 10);
    if (!Level::one(s, d, why)) continue;
    taken++;
    Edit o;
    check(!Level::check(d) && Level::one(Level::line(d), o, why) && o == d, "what is taken is as good as any other: " + s);
  }
  check(taken > 20, fmt("some of it is still a shape: %d", taken));
}
// Every kind of building on shapes of many sizes: dressed or refused with a reason, and never more than is allowed.
static void testDressUp(int seed) {
  typedef FrontsTest X;
  Rng r((uint32_t)seed + 9);
  int done = 0, refused = 0, plain = 0;
  for (int i = 0; i < 1500; i++) {
    Edit e = i % 5 ? X::box({900, 60, 900}, {3.f + r.i(38), 3.f + r.i(38), 3.f + r.i(38)}) : anyShape(r, {900, 60, 900}, 30);
    if (i % 5 == 0) e.size = {8.f + r.i(30), 8.f + r.i(30), 8.f + r.i(30)};
    if (Level::check(e)) continue;
    const int side = r.i(e.shape.sides()), what = r.i(WallTool::dresses());
    Edit o = e;
    if (const char *no = DressUp::on(o, side, what, r.i(100))) {
      refused++, check(*no != 0, "a refusal has a reason");
      continue;
    }
    const char *no = Level::check(o);
    check(!no, std::string("what it is dressed in is allowed: ") + (no ? no : ""));
    int there = 0;
    for (const WallFront &q : o.shape.fronts) there += q.side == side;
    if (o.size.y > 7 && i % 5 && !there) plain++;
    done++;
  }
  printf("%d dressed, %d refused, %d without a ground floor\n", done, refused, plain);
  check(done > 700 && plain < done / 20, "nearly all of them");
}
static void testWallPicture(int seed) {
  typedef FrontsTest X;
  Rng r((uint32_t)seed);
  int tris = 0, most = 0, from = 0, n = 0;
  for (int k = 0; k < ABOVE_N; k++)
    for (int i = 0; i < 60; i++) {
      Edit e = X::box({0, 0, 0}, {4.f + r.i(36), 8.f + r.i(32), 24});
      WallAbove q = WallsTest::any(r, r.i(4), (int)(e.size.y * 1000));
      q.kind = k;
      Edit bare = e;
      e.shape.above = {q};
      if (const char *no = Level::check(e)) return check(false, no);
      for (bool far : {false, true}) {
        Kit a, b;
        a.shape(e, far), b.shape(bare, far);
        check(a.sol.size() == b.sol.size(), "nothing of it is in anybody's way that is not counted");
        ShapeBody body;
        ShapeBody::Wall w;
        body.make(e.shape, e.size), body.wall(e.shape, q.side, w);
        const vec3 f = yawDir(e.yaw), rr{-f.z, 0, f.x}, u = f * (float)w.ux + rr * (float)w.uz, out = cross(u, vec3{0, 1, 0}),
                   o = f * (float)w.ax + rr * (float)w.az;
        Kit only;  // without its shape
        only.sideAbove(e, body, q, far);
        for (const Vtx &v : only.mesh.v) {
          const float x = dot(v.p - o, u), z = dot(v.p - o, out);
          if (z > 3.2f || x < -2.6f || x > w.L + 2.6f || v.p.y > e.size.y + 6 || !(v.p.y > -.1f))
            return check(false, fmt("%s: a point is at %.2f %.2f %.2f", ABOVES[k].name, x, v.p.y, z));
        }
        const int t = (int)a.mesh.i.size() / 3 - (int)b.mesh.i.size() / 3;
        if (far)
          from = std::max(from, t);
        else
          tris += t, most = std::max(most, t), n++;
      }
    }
  printf("%d walls: %d triangles each, at most %d; from afar at most %d\n", n, tris / std::max(1, n), most, from);
}
static void testWallRules(int seed) {
  typedef BuildingTest T;
  typedef FrontsTest X;
  LockTest::begin();
  Rng r((uint32_t)seed);
  Level copy = gLevel, back;
  bool sense = true;
  std::string why;
  const int one = T::change(1, {Building::set(X::box({900, 60, 900}, {20, 18, 20}))}).id;
  auto put = [&](int seat, int side) {
    Edit e = *gLevel.find(one);
    WallTool w;
    w.take(2);
    if (w.put(e, side, false)) return false;
    return T::change(seat, {Building::set(e)}).id == one;
  };
  check(put(1, 0) && put(2, 2) && gLevel.find(one)->shape.above.size() == 2, "ANN and BOB give one side each its windows");
  check(T::ask(2, WANT_UNDO).id && gLevel.find(one)->shape.above.size() == 1 && T::ask(2, WANT_REDO).id && gLevel.find(one)->shape.above.size() == 2,
        "his go and come again");
  Edit n = *gLevel.find(one);
  n.locked = true;
  check(T::change(0, {Building::set(n)}).id && !put(2, 1) && T::ask(0, WANT_UNDO).id, "a locked shape takes none");
  Edit d = *gLevel.find(one);
  const char *no = DressUp::on(d, 0, 0, 4);
  if (!no) no = Level::check(d);
  const bool took = !no && T::change(1, {Building::set(d)}).id;
  const Edit *all = gLevel.find(one);
  check(took && !all->shape.fronts.empty() && all->shape.above.size() == 4, fmt("ANN dresses all of it: %s, %d fronts, %d rows",
                                                                                no             ? no
                                                                                : workshop.why ? workshop.why
                                                                                               : "done",
                                                                                (int)all->shape.fronts.size(), (int)all->shape.above.size()));
  check(all->fronts == (int)(all->shape.fronts.size() + all->shape.above.size()), "both count for the tile");
  check(T::ask(1, WANT_UNDO).id && gLevel.find(one)->shape.fronts.empty() && T::ask(1, WANT_REDO).id, "in one go, and back in one");
  const Edit whole = *gLevel.find(one);
  int more = 0;
  for (int i = 1; i < 30; i++) {
    Edit o = whole;
    o.id = 0, o.p.y += i * 20;
    if (!T::change(2, {Building::set(o)}).id) break;
    more++;
  }
  check((more + 1) * whole.fronts <= Level::FRONTS_CELL && (more + 2) * whole.fronts > Level::FRONTS_CELL,
        fmt("%d more of %d find room there", more, whole.fronts));
  while (more-- > 0) T::ask(2, WANT_UNDO);
  const int stand = LockTest::unite(1, "HOUSE", {one}).id;
  check(stand && gLevel.find(one)->shape == whole.shape, "as a part of an object it keeps all of it");
  ObjectFiles::Kept kept;
  check(ObjectFiles::read(ObjectFiles::write("HOUSE", {*gLevel.find(one)}), kept, why) && kept.part[0].shape == whole.shape,
        "the file of the object has it: " + why);
  T::tell(copy, sense);
  check(sense && copy.list == gLevel.list && Level::parse(gLevel.text(), back, why) && back.list == gLevel.list, "guests and the file have the same: " + why);
  // Corners that come and go take the windows with them.
  ShapeLines l;
  Edit e = whole;
  e.shape.fronts.clear();
  const Edit was = e;
  l.open(e), l.now = {ShapeLines::SIDE, 0};
  if (const char *no = l.split(e))
    check(false, no);
  else
    check(!Level::check(e) && e.shape.above.size() >= 3 && e.shape.sides() > 4, "the other sides keep their windows when one is cut");
}
#ifdef GRIDLOCK_LEVEL_MAPS
static void testWalls(int seed) {
  testWallLines(seed), testDressUp(seed);
  typedef FrontsTest X;
  HouseShots S;
  EditTest &T = S.T;
  if (const char *l = getenv("LOOK")) T.shots = l;
  T.dir = testFolder();
  std::string why;
  Level first;
  first.id = 0x7e49, first.name = "WALLS", first.city = NEW_YORK;
  const std::string path = T.dir + "/levels/walls.txt";
  check(LevelFiles::write(path, first.text()) && levelFiles.open(path, why), "the level can be opened: " + why);
  if (!openGL(T.fb)) return check(false, "there is a picture");
  srand((unsigned)seed);
  R.budget = 1e9f;
  saves.open(T.dir);
  game.init();
  front.leave();
  game.mode = Game::PLAY;
  gSeat->in = Input();
  testWallPicture(seed);
  T.frames(30);
  T.swap();
  editor.scene.use(Setting::NOON), editor.scene.use(Setting::CARS), editor.scene.use(Setting::WALKERS);

  // With the keys: over the roofs, where nothing else is.
  const vec3 spot = gSeat->hero.p + vec3{0, 70, 0};
  auto settle = [&] {
    for (int i = 0; i < 3; i++) W.stream(spot, {0, 0, 0}, true), T.frames(2);
  };
  const int a = workshop.set(X::box(spot, {24, 20, 14}));
  check(a, workshop.why ? workshop.why : "a box");
  settle();
  auto now = [&] { return gLevel.find(a)->shape; };
  T.tool(Editor::SKATE);
  editor.ware[Editor::SKATE] = PC_N + RS_N + SHAPE_LOOK_N + FRONT_N, editor.take();
  check(editor.above.on && !editor.above.whole, "windows from the catalogue");
  T.aim(spot + vec3{0, 6, 7}, {0, 3, 26});
  T.look("walls-1-in-hand");
  T.tap(K_FIRE), settle();
  check(now().above.size() == 1, "a click gives this side its windows");
  T.tap(K_FIRE);
  check(now().above.size() == 1, "twice is once");
  const WallAbove was = editor.above.hand;
  T.tap(K_SHOVE), T.tap(K_IMP), T.tap(K_HARD), T.tap(K_HORN), T.tap(K_METHOD);
  EditTest::stroke(30), T.frames(1), EditTest::stroke(47), T.frames(1);
  const WallAbove &h = editor.above.hand;
  check(h.wall != was.wall && h.first == was.first + 100 && h.floor == was.floor + 100 && h.look == 1 && h.trim != was.trim && h.win == 1 &&
            h.roof == was.roof + 1,
        "every key changes what it says");
  gSeat->in.down[K_MANUAL] = true, T.tap(K_FIRE), gSeat->in.down[K_MANUAL] = false, settle();
  check(now().above.size() == 4, "with Shift all flat sides");
  T.tap(K_X);
  check(now().above.size() == 3, "X takes those of one side"), T.tap(K_T);
  check(now().above.size() == 4, "T brings them back");
  T.tap(K_REPLAY);
  check(editor.above.whole && editor.above.what == WallTool::dresses() - 1, "Z goes round to the buildings");
  while (editor.above.what) T.tap(K_REPLAY);
  T.tap(K_FIRE), settle();
  check(now().fronts.size() > 3 && now().above.size() == 4, "a click dresses the whole shape");
  T.look("walls-2-dressed");
  T.tap(K_X);
  check(now().fronts.empty() && now().above.empty(), "X takes all of it off"), T.tap(K_T);
  check(now().fronts.size() > 3, "and T puts it on again");
  editor.above.take(1), T.tap(K_ENTER);
  check(editor.above.hand.kind == now().aboveOf(editor.fronts.side)->kind, "F takes what is there");
  T.tap(K_AIM);
  check(!editor.above.on, "and out again");
  T.tap(K_OK);
  std::string file;
  Level back;
  check(readFile(path, 1 << 20, file) && Level::parse(file, back, why) && back.list == gLevel.list, "it is saved, and comes back: " + why);

  // In place of buildings of New York.
  T.swap();
  gLevel.on = true;
  Rng r((uint32_t)seed + 3);
  auto photos = [&](const Houses::House &h, const std::string &name) {
    if (T.shots.empty()) return;
    const vec2 fd = Houses::along(h.lot.p, (size_t)Houses::front(h.lot)), fn{-fd.y, fd.x};
    const vec3 n{fn.x, 0, fn.y}, s{fd.x, 0, fd.y}, at = h.at + vec3{0, h.lot.H * .4f, 0};
    vec3 off = h.at + n * 150 + vec3{0, 260, 0};  // from where nothing stands before it
    for (float up : {260.f, 200.f, 150.f, 110.f, 80.f})
      for (float to : {-90.f, 90.f, 40.f, 0.f}) {
        const vec3 eye = h.at + n * 170 + s * to + vec3{0, up, 0};
        bool free = true;
        W.stream(h.at + n * 60, {0, 0, 0}, true);
        for (float x : {-.4f, .4f}) {
          const vec3 q = h.at + n * (h.R + 1) + s * (h.R * x) + vec3{0, h.lot.H * .5f, 0};
          free &= W.ray(q, norm(eye - q), 120, true) >= 119;
        }
        if (free) off = eye;
      }
    for (int hour : {(int)Setting::NOON, (int)Setting::MIDNIGHT}) {
      gEnv.hour = hour == (int)Setting::NOON ? 13.f : 23.f, T.frames(3);
      const char *w = hour == Setting::NOON ? "day" : "night";
      S.shot(name + "-" + w, h.at + n * (h.R + 15) + s * 9 + vec3{0, 3, 0}, at);
      S.shot(name + "-far-" + w, off, at);
    }
    gEnv.hour = 13;
  };
  for (int what = 0; what < WallTool::dresses(); what++) {
    const DressUp::Def &d = DressUp::all()[(size_t)what];
    for (int n = 0; n < 30000; n++) {
      const auto &in = Houses::in(r.i((int)gMap.block.size()));
      if (in.empty()) continue;
      const Houses::House h = in[(size_t)r.i((int)in.size())];
      if (h.lot.use != d.use || h.lot.p.size() != 4 || (n < 15000 && (h.lot.tier.size() != 1 || h.lot.H > 39.5f)) || h.at.y > 30) continue;
      const vec2 u = Houses::along(h.lot.p, (size_t)Houses::front(h.lot)), v{-u.y, u.x};
      float lo[2] = {1e9f, 1e9f}, hi[2] = {-1e9f, -1e9f};
      for (vec2 q : h.lot.p)
        for (int i = 0; i < 2; i++) lo[i] = std::min(lo[i], dot(q, i ? v : u)), hi[i] = std::max(hi[i], dot(q, i ? v : u));
      const float w = hi[0] - lo[0], t = hi[1] - lo[1];
      if (w > 39 || t > 39 || fabsf(w * t - fabsf(polyArea(h.lot.p))) > 1.f) continue;
      Edit none = Houses::asIs(h);
      none.use = CityPlan::US_EMPTY;
      if (Houses::no(none)) continue;
      W.stream(h.at, {0, 0, 0}, true);
      const Tile *tile = tileOf(h);
      if (!tile) continue;
      photos(h, std::string("house-") + HOUSE_USE[d.use].key + "-real");
      auto work = [&](const char *of) {
        if (!getenv("TIME")) return;
        size_t near_ = 0, far_ = 0;
        float best[2] = {1e9f, 1e9f};
        for (int i = 0; i < 5; i++) {
          const auto a = std::chrono::steady_clock::now();
          const auto k = assemble(*tile);
          const auto b = std::chrono::steady_clock::now();
          Kit f;
          buildFar(*tile, f);
          const auto c = std::chrono::steady_clock::now();
          near_ = k->mesh.i.size() / 3, far_ = f.mesh.i.size() / 3;
          best[0] = std::min(best[0], std::chrono::duration<float, std::milli>(b - a).count()),
          best[1] = std::min(best[1], std::chrono::duration<float, std::milli>(c - b).count());
        }
        printf("%-12s %-8s near %6d triangles %6.1f ms, far %5d triangles %5.1f ms\n", HOUSE_USE[d.use].key, of, (int)near_, best[0], (int)far_, best[1]);
      };
      work("real");
      check(workshop.set(none), std::string("the lot can be empty: ") + (workshop.why ? workshop.why : ""));
      settle(), W.stream(h.at, {0, 0, 0}, true);
      work("empty");
      if (getenv("EMPTY")) photos(h, std::string("house-") + HOUSE_USE[d.use].key + "-empty");
      const vec2 mid = u * ((lo[0] + hi[0]) * .5f) + v * ((lo[1] + hi[1]) * .5f);
      Edit e = X::box({mid.x, h.at.y, mid.y}, {w, std::min(h.lot.H, 38.f), t});
      e.yaw = atan2f(u.y, u.x);
      Edit good;
      ShapeBody b;
      b.make(e.shape, e.size);
      const vec3 f = yawDir(e.yaw), rr{-f.z, 0, f.x};
      int side = -1;
      for (int i = 0; i < 4; i++)
        if (ShapeBody::Wall q; b.wall(e.shape, i, q)) {
          const vec3 uu = f * (float)q.ux + rr * (float)q.uz, out = cross(uu, vec3{0, 1, 0});
          if (out.x * v.x + out.z * v.y > .9f) side = i;
        }
      if (const char *no = DressUp::on(e, side, what, r.i(100))) {
        printf("%s: %s\n", d.name, no);
        workshop.undo();
        continue;
      }
      for (WallAbove &q : e.shape.above) q.wall = (int)h.lot.wall, q.trim = (int)h.lot.trim;  // for a fair look
      for (WallFront &q : e.shape.fronts) q.trim = (int)h.lot.trim;
      e.shape.colour = (int)h.lot.wall;
      check(workshop.set(e), std::string("a dressed box stands there: ") + (workshop.why ? workshop.why : ""));
      for (int i = 0; i < 3; i++) W.stream(h.at, {0, 0, 0}, true);
      if (getenv("TIME"))
        for (bool far : {false, true}) {
          const auto a = std::chrono::steady_clock::now();
          Kit k;
          k.shape(e, far);
          const float t = std::chrono::duration<float, std::milli>(std::chrono::steady_clock::now() - a).count();
          printf("%-12s the dressed shape alone, %s: %d triangles, %.2f ms, %d fronts\n", HOUSE_USE[d.use].key, far ? "far" : "near", (int)k.mesh.i.size() / 3,
                 t, (int)e.shape.fronts.size());
        }
      photos(h, std::string("house-") + HOUSE_USE[d.use].key + "-shape");
      break;
    }
  }
  testWallRules(seed);
}
#endif
