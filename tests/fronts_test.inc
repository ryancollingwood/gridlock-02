// ---- shops and doors of the city on the sides of shapes --------------------------------------------------
// Their lines in a file, damaged ones too, where they may be, several players, what comes of them when corners come and go, the picture, and then the keys
// of a player. LOOK=<folder>: pictures.
struct FrontsTest {
  // A box with its sides along the axes, and one front of each kind that fits on a side of it.
  static Edit box(vec3 p, vec3 size, int look = 1) {
    Edit e = shapeAt(RS_BOX, p);
    e.size = size, e.shape.wear(look);
    return e;
  }
  static vec3 where(const Edit &e, const WallFront &q) {
    ShapeBody b;
    ShapeBody::Wall w;
    check(!b.make(e.shape, e.size) && b.wall(e.shape, q.side, w), "it has a side");
    const vec3 f = yawDir(e.yaw), r{-f.z, 0, f.x};
    return e.p + f * (float)w.x(q.x / 1000., 0) + r * (float)w.z(q.x / 1000., 0);
  }
  static WallFront of(int kind, int side = 0, int x = 0) {
    WallFront q;
    q.side = side, q.kind = kind, q.x = x, q.w = FRONTS[kind].least, q.h = FRONTS[kind].high;
    return q;
  }
  static WallFront any(Rng &r, int side, int L, int H) {
    WallFront q = of(r.i(FRONT_N), side);
    const FrontDef &d = q.def();
    if (d.kind == CityPlan::MD_SHOP) q.form = r.i(FORM_N);
    const int lo = std::max(d.least, FORMS[q.form].least), hi = std::min(std::min(d.most, FORMS[q.form].most), std::max(L, lo)),
              g = std::max(d.high, FORMS[q.form].high);
    q.w = lo + r.i(hi - lo + 1), q.h = g + r.i(std::max(1, std::min((int)WallFront::HIGH, H) - g + 1));
    q.x = r.i(std::max(1, L - q.w + 1));
    q.art = d.arts ? r.i(d.arts) : 0, q.look = r.i(WallFront::LOOKS + 1), q.trim = r.i(0x1000000);
    return q;
  }
  // As many as find room, on any side of it.
  static int wear(Rng &r, Edit &e, int tries) {
    e.shape.fronts.clear();
    ShapeBody b;
    if (b.make(e.shape, e.size)) return 0;
    for (int i = 0; i < tries; i++) {
      const int side = r.i(std::max(1, e.shape.sides()));
      ShapeBody::Wall w;
      if (!b.wall(e.shape, side, w)) continue;
      Edit o = e;
      o.shape.fronts.push_back(any(r, side, (int)(w.L * 1000), (int)(w.high * 1000)));
      if (!Level::check(o)) e = o;
    }
    return (int)e.shape.fronts.size();
  }
  static bool says(Edit e, const char *what) {
    const char *no = Level::check(e);
    if (no && strstr(no, what)) return true;
    printf("  it says: %s\n", no ? no : "nothing");
    return false;
  }
};
static void testFrontLines(int seed) {
  typedef FrontsTest X;
  Rng r((uint32_t)seed);
  std::string why;
  size_t line = 0, block = 0;
  int n = 0, shapes = 0;
  Edit good;
  for (int i = 0; i < 1500; i++) {
    Edit e = i % 2 ? X::box({0, 60, 0}, {6.f + r.i(50), 4.f + r.i(30), 6.f + r.i(50)}, r.i(SHAPE_LOOK_N)) : anyShape(r, {-900, 60, -900}, 90), d;
    if (i % 2 == 0) e.size = {8.f + r.i(30), 4.f + r.i(30), 8.f + r.i(30)};
    e.id = Level::LAST - 1 - i % 2;
    if (Level::check(e)) continue;
    if (!X::wear(r, e, 40)) continue;
    if (i % 3 == 0) TextureTest::wear(r, e.shape);
    if (const char *no = Level::check(e)) return check(false, no);
    const std::string s = Level::line(e);
    if (s.size() > block) block = s.size(), good = e;
    n += (int)e.shape.fronts.size(), shapes++;
    for (size_t a = 0, b; a < s.size(); a = b + 1) b = std::min(s.size(), s.find('\n', a)), line = std::max(line, b - a);
    check(Level::one(s, d, why) && d == e, "it comes back: " + s + ": " + why);
    for (size_t k = 1; k < e.shape.fronts.size(); k++)
      if (const WallFront &p = e.shape.fronts[k - 1], &q = e.shape.fronts[k]; p.side == q.side) check(p.end() <= q.x, "in order, and none in another one");
    for (int k = 0; k < 3; k++) {  // moved a little it is right or refused, never something else
      Edit o = e;
      WallFront &q = o.shape.fronts[(size_t)r.i((int)o.shape.fronts.size())];
      (k ? k == 1 ? q.w : q.h : q.x) += r.i(4001) - 2000;
      if (!Level::check(o)) check(Level::one(Level::line(o), d, why) && d == o, "a change that is taken comes back: " + why);
    }
  }
  printf("%d fronts on %d shapes; the longest line has %d letters, the longest shape %d\n", n, shapes, (int)line, (int)block);
  check(line <= (size_t)Level::LINE && block <= (size_t)Level::BLOCK && n > 2000, "all of it fits");

  const std::string box = "shape 1000 1 60 3 yaw 0 size 20 8 20 look brick 9c5b45 plan -1000,-1000 1000,-1000 1000,1000 -1000,1000";
  const std::string shop = "front of 1000 0 shop at 1.000 wide 6.000 high 4.300 sign 17 form timber look 5 trim c8bba0";
  Edit d;
  check(Level::one(box + "\n" + shop, d, why) && d.shape.fronts.size() == 1, "a shop is read: " + why);
  const WallFront q = d.shape.fronts[0];
  check(q.x == 1000 && q.w == 6000 && q.h == 4300 && q.art == 17 && FORMS[q.form].key == std::string("timber") && q.look == 5 && q.trim == 0xc8bba0,
        "with what was written");
  check(Level::line(d).substr(Level::line(d).find('\n') + 1) == shop, "and written the same: " + Level::line(d));
  for (const char *no : {"front",
                         "front of 1000",
                         "front of 1000 0",
                         "front of 1000 0 shop",
                         "front of 1000 0 shop at 1",
                         "front of 1000 0 shop at 1 wide 6 high 4.3",
                         "front of 1000 0 pyramid at 1 wide 6 high 4.3 trim c8bba0",
                         "front of 1000 all shop at 1 wide 6 high 4.3 trim c8bba0",
                         "front of 1000 top shop at 1 wide 6 high 4.3 trim c8bba0",
                         "front of 1000 4 shop at 1 wide 6 high 4.3 trim c8bba0",
                         "front of 1000 0 shop at -1 wide 6 high 4.3 trim c8bba0",
                         "front of 1000 0 shop at 15 wide 6 high 4.3 trim c8bba0",
                         "front of 1000 0 shop at 1 wide 2 high 4.3 trim c8bba0",
                         "front of 1000 0 shop at 1 wide 17 high 4.3 trim c8bba0",
                         "front of 1000 0 shop at 1 wide 6 high 3 trim c8bba0",
                         "front of 1000 0 shop at 1 wide 6 high 8.1 trim c8bba0",
                         "front of 1000 0 shop at nan wide 6 high 4.3 trim c8bba0",
                         "front of 1000 0 shop at 1 wide 6 high 4.3 sign 1000 trim c8bba0",
                         "front of 1000 0 shop at 1 wide 6 high 4.3 sign -1 trim c8bba0",
                         "front of 1000 0 shop at 1 wide 6 high 4.3 form gothic trim c8bba0",
                         "front of 1000 0 door at 1 wide 2 high 4.3 form timber trim c8bba0",
                         "front of 1000 0 shop at 1 wide 6 high 4.3 look 100 trim c8bba0",
                         "front of 1000 0 shop at 1 wide 6 high 4.3 trim c8bba0 more",
                         "front of 1000 0 shop at 1 wide 6 high 4.3 trim zzz",
                         "front of 1000 0 shop at 1 wide 6 high 4.3 form hatch look 1 trim c8bba0\nfront of 1000 0 shop at 6 wide 6 high 4.3 trim c8bba0"}) {
    Level b;
    check(!Level::one(box + "\n" + no, d, why), std::string("this makes no sense: ") + no);
    check(!Level::parse(levelWith(box + "\n" + no), b, why) && !why.empty(), std::string("nor in a file: ") + no);
  }
  int taken = 0;
  const std::string from = Level::line(good);
  for (int i = 0; i < 4000; i++) {  // damaged anywhere
    std::string s = i % 2 ? from : box + "\n" + shop;
    for (int k = 1 + r.i(3); k > 0; k--) s[(size_t)r.i((int)s.size())] = (char)(r.i(20) ? 32 + r.i(95) : 10);
    if (!Level::one(s, d, why)) continue;
    taken++;
    Edit o;
    check(!Level::check(d) && Level::one(Level::line(d), o, why) && o == d, "what is taken is as good as any other: " + s);
  }
  check(taken > 20, fmt("some of it is still a shape: %d", taken));
}
// Where they may be, and what is said when they may not.
static void testFrontRoom(int seed) {
  typedef FrontsTest X;
  Rng r((uint32_t)seed);
  Edit e = X::box({0, 60, 0}, {20, 8, 20});
  for (int k = 0; k < FRONT_N; k++) {
    Edit o = e;
    o.shape.fronts = {X::of(k)};
    check(!Level::check(o), std::string(FRONTS[k].name) + " has room");
    o.shape.fronts[0].x = 20000 - o.shape.fronts[0].w;
    check(!Level::check(o), "up to the other end");
    o.shape.fronts[0].x += 5;
    check(X::says(o, "does not fit on its side"), "but no further");
    o.shape.fronts[0].x = 0, o.size.y = FRONTS[k].high / 1000.f - .1f;
    check(X::says(o, "higher than its side"), "not on a low one");
    if (FRONTS[k].deep < 250) continue;  // no shape is that thin
    Edit thin = e;
    thin.size = {20, 8, FRONTS[k].deep / 1000.f - .01f}, thin.shape.fronts = {X::of(k, 0)};
    ShapeBody b;
    b.make(thin.shape, thin.size);
    ShapeBody::Wall w;
    int wide = 0;
    while (wide < 3 && !(b.wall(thin.shape, wide, w) && w.L > 19)) wide++;
    thin.shape.fronts[0].side = wide;
    check(X::says(thin, "thicker"), "nor on a thin one");
    thin.size.z += .03f;
    check(!Level::check(thin), "a little thicker will do");
  }
  Edit o = e;
  o.shape.fronts = {X::of(0, 0, 0), X::of(0, 0, 3000), X::of(1, 0, 6000), X::of(1, 1, 0)};
  check(!Level::check(o), "several beside each other, and on another side");
  o.shape.fronts[1].x = 2990;
  check(X::says(o, "in another one"), "but not in each other");
  o = e, o.shape.fronts = {X::of(0)}, o.shape.corner[0].b = 100;
  check(X::says(o, "flat upright"), "not on a curve");
  o = shapeAt(RS_ROUND, {0, 60, 0}), o.size = {20, 8, 20}, o.shape.fronts = {X::of(0)};
  check(X::says(o, "no such side") || X::says(o, "flat upright"), "nor on what is round");
  o = e, o.shape.fronts = {X::of(0)}, o.shape.rises = 1, o.shape.rise[0] = {500, 1000, 0};
  check(X::says(o, "flat upright"), "nor on what leans");
  o = X::box({0, 60, 0}, {40, 8, 40});
  for (int i = 0; i < 25; i++) o.shape.fronts.push_back(X::of(0, i / 13, i % 13 * 3000));
  check(X::says(o, "too many"), "24 at most");
  o.shape.fronts.pop_back();
  check(!Level::check(o), "24 have room");

  // Corners come and go: the fronts stay where they are in the city.
  e.yaw = .7f, e.shape.fronts = {X::of(0, 0, 500), X::of(0, 0, 16000), X::of(3, 2, 8000)};
  check(!Level::check(e), "three fronts");
  const Edit was = e;
  auto stay = [&](const char *what) {
    check(!Level::check(e) && e.shape.fronts.size() == was.shape.fronts.size(), std::string(what) + ": all are there");
    for (const WallFront &q : was.shape.fronts) {
      float best = 1e9f;
      for (const WallFront &p : e.shape.fronts)
        if (p.kind == q.kind) best = std::min(best, len(X::where(e, p) - X::where(was, q)));
      check(best < .02f, fmt("%s: one is %.3f m from where it was", what, best));
    }
  };
  typedef ShapeLines L;
  L l;
  l.open(e), l.now = {L::SIDE, 1};
  const char *no = l.split(e);
  check(!no, std::string("another side is cut in three: ") + (no ? no : ""));
  stay("cut elsewhere");
  check(!l.pull(e, 1), "and its middle is pulled out"), stay("pulled out");
  l.open(e = was), l.now = {L::SIDE, 0};
  no = l.split(e);
  if (!no) stay("cut in three");
  printf("a side with fronts cut in three: %s\n", no ? no : "yes");
  l.open(e = was), l.now = {L::SIDE, 0};
  const Edit before = e;
  no = nullptr;
  for (int i = 0; i < 60 && !no; i++) no = l.bend(e, 50);
  check(no && strstr(no, "the shop on side") && e.shape.fronts.size() == 3 && !e.shape.corner[0].b,
        std::string("a side with fronts cannot be bent: ") + (no ? no : ""));
  l.open(e = was), l.now = {L::TOP, 0};
  no = nullptr;
  for (int i = 0; i < 200 && !no; i++) no = l.pull(e, -.1f);
  check(no && strstr(no, "higher than its side") && e.size.y >= 3.99f, std::string("nor made lower than they are: ") + (no ? no : ""));
}
// The picture: open where a front is, all that it draws is near its side (the flags of a hotel may be higher than a low shape), and what stands on the pavement
// is no more than what is counted. The names of the shops are painted when the game begins, so not before that.
static void testFrontPicture(int seed) {
  typedef FrontsTest X;
  Rng r((uint32_t)seed);
  int tris = 0, most = 0, fronts = 0, solid = 0;
  for (int k = 0; k < FRONT_N; k++)
    for (int form = 0; form < (k ? 1 : FORM_N); form++)
      for (int i = 0; i < 40; i++) {
        Edit e = X::box({0, 0, 0}, {24, 6.f + r.i(14), 24});
        const int side = r.i(4);
        WallFront q = X::any(r, side, 24000, (int)(e.size.y * 1000));
        q.kind = k, q.form = form, q.art = FRONTS[k].arts ? r.i(FRONTS[k].arts) : 0;
        q.w = std::min(std::max(q.w, std::max(FRONTS[k].least, FORMS[form].least)), std::min(FRONTS[k].most, FORMS[form].most));
        q.h = std::max(q.h, std::max(FRONTS[k].high, FORMS[form].high)), q.x = r.i(24000 - q.w + 1);
        Edit bare = e;
        e.shape.fronts = {q};
        if (const char *no = Level::check(e)) return check(false, std::string(FRONTS[k].name) + ": " + no);
        for (bool far : {false, true}) {
          Kit a, b;
          a.shape(e, far), b.shape(bare, far);
          ShapeBody body;
          ShapeBody::Wall w;
          body.make(e.shape, e.size), body.wall(e.shape, side, w);
          const vec3 f = yawDir(e.yaw), rr{-f.z, 0, f.x}, u = f * (float)w.ux + rr * (float)w.uz, o = X::where(e, q);
          const vec3 out = cross(u, vec3{0, 1, 0});
          Kit only;  // without its shape
          only.sideFront(e, body, q, far);
          for (const Vtx &v : only.mesh.v) {
            const vec3 p = v.p - o;
            const float x = dot(p, u), z = dot(p, out);
            if (x < -24 || x > 24 || p.y > std::max(e.size.y + 1.5f, q.h / 1000.f + 4.5f) || z < -FRONTS[k].deep / 1000.f - .02f || z > 4.2f || !(p.y > -1))
              return check(false, fmt("%s (%s): a point is at %.2f %.2f %.2f", FRONTS[k].name, FORMS[form].name, x, p.y, z));
          }
          const int n = (int)(a.mesh.i.size() - b.mesh.i.size()) / 3;
          if (far) {
            check(a.sol.size() == b.sol.size() && n < 1500, "from afar it is a picture only");
            continue;
          }
          tris += n, most = std::max(most, n), fronts++;
          const int s = (int)(a.sol.size() - b.sol.size());
          solid = std::max(solid, s);
          check(s <= FRONTS[k].solids, fmt("%s has %d solids", FRONTS[k].name, s));
        }
      }
  if (getenv("TIME")) {  // as many as one tile can have, against tiles of a city: see walls_test.inc
    std::vector<Edit> all;
    for (int i = 0; i * 24 < Level::FRONTS_CELL; i++) {
      Edit e = X::box({i * 50.f, 0, 0}, {40, 8, 40});
      for (int k = 0; k < 24 && i * 24 + k < Level::FRONTS_CELL; k++) {
        WallFront q = X::of(0, k / 6, k % 6 * 6000);
        q.w = 6000, q.look = k, q.art = k * 3, e.shape.fronts.push_back(q);
      }
      if (const char *no = Level::check(e)) check(false, no);
      all.push_back(e);
    }
    float best = 1e9f;
    size_t many = 0;
    for (int i = 0; i < 9; i++) {
      const auto a = std::chrono::steady_clock::now();
      Kit k;
      for (const Edit &e : all) k.shape(e);
      best = std::min(best, std::chrono::duration<float, std::milli>(std::chrono::steady_clock::now() - a).count()), many = k.mesh.i.size() / 3;
    }
    printf("%d shops of 6 m: %d triangles, %.1f ms\n", Level::FRONTS_CELL, (int)many, best);
  }
  printf("%d fronts: %d triangles each, at most %d; at most %d solids\n", fronts, tris / std::max(1, fronts), most, solid);
}
static void testFrontRules(int seed) {
  typedef BuildingTest T;
  typedef FrontsTest X;
  LockTest::begin();
  Rng r((uint32_t)seed);
  Level copy = gLevel, back;
  bool sense = true;
  std::string why;
  Edit a = X::box({900, 60, 900}, {20, 8, 20}), b = X::box({940, 60, 900}, {20, 8, 20});
  const int one = T::change(1, {Building::set(a)}).id, two = T::change(2, {Building::set(b)}).id;
  auto put = [&](int seat, int id, WallFront q) {
    Edit e = *gLevel.find(id);
    e.shape.fronts.push_back(q);
    return T::change(seat, {Building::set(e)}).id == id;
  };
  check(put(1, one, X::of(0)) && put(2, one, X::of(1, 0, 4000)) && gLevel.find(one)->shape.fronts.size() == 2, "ANN and BOB put one each on the same shape");
  check(!put(2, one, X::of(0, 0, 1000)) && gLevel.find(one)->shape.fronts.size() == 2, "a third has no room there");
  const Edit full = *gLevel.find(one);
  check(!T::ask(1, WANT_UNDO).id || gLevel.find(one)->shape.fronts.size() == 2, "hers cannot be taken back over his");
  check(T::ask(2, WANT_UNDO).id && gLevel.find(one)->shape.fronts.size() == 1 && T::ask(2, WANT_REDO).id && *gLevel.find(one) == full,
        "his can, and comes again");
  {  // from one shape to another in one go
    const Edit from = *gLevel.find(one);
    Edit to = *gLevel.find(two);
    to.shape.fronts = {from.shape.fronts[1]}, to.shape.fronts[0].x = 0;
    check(T::change(2, {Building::set(to), Building::set(FrontTool::without(from, 1))}).id && gLevel.find(one)->shape.fronts.size() == 1 &&
              gLevel.find(two)->shape.fronts.size() == 1,
          "a door moves next door");
    check(T::ask(2, WANT_UNDO).id && *gLevel.find(one) == from && gLevel.find(two)->shape.fronts.empty(), "and back");
  }
  Edit n = *gLevel.find(one);
  n.locked = true;
  check(T::change(0, {Building::set(n)}).id && !put(2, one, X::of(1, 1)) && T::ask(0, WANT_UNDO).id && put(2, one, X::of(1, 1)), "a locked shape takes none");
  const Edit loose = *gLevel.find(one);
  const int stand = LockTest::unite(1, "HUT", {one, two}).id;
  check(stand && gLevel.find(one)->shape == loose.shape, "as a part of an object it keeps them");
  Edit s = *gLevel.find(stand);
  s.id = 0, s.p.x += 90, s.yaw = 1;
  const int next = T::change(2, {Building::set(s)}).id;
  check(next && gLevel.find(next)->fronts == (int)loose.shape.fronts.size(), "a copy counts them too");
  check(T::ask(2, WANT_APART, next).id, "a copy is taken apart");
  int same = 0;
  for (const Edit &e : gLevel.list) same += e.kind == ED_SHAPE && !e.of && e.shape == loose.shape;
  check(same == 1, "and its shape has the same fronts");
  ObjectFiles::Kept kept;
  check(ObjectFiles::read(ObjectFiles::write("HUT", {*gLevel.find(one), *gLevel.find(two)}), kept, why) && kept.part[0].shape == loose.shape,
        "the file of the object has them: " + why);
  // No more in one place than there is room for, also by copies, and also in a file.
  LockTest::begin();
  Edit e = X::box({900, 60, 900}, {40, 5, 30});
  for (int i = 0; i < 24; i++) e.shape.fronts.push_back(X::of(0, i / 12 * 2, i % 12 * 3000));
  int stood = 0;
  for (int i = 0; i < 6; i++) {
    e.p.y = 60.f + i * 10;
    stood += T::change(0, {Building::set(e)}).id != 0;
  }
  check(stood == Level::FRONTS_CELL / 24, fmt("%d shapes with 24 each fit in one place", stood));
  check(Level::parse(gLevel.text(), back, why) && back.list == gLevel.list, "that can be read: " + why);
  Level more = gLevel;
  Edit x = gLevel.list.back();
  x.id = more.next++, x.p.y += 10, more.list.push_back(x);
  std::sort(more.list.begin(), more.list.end(), [](const Edit &a, const Edit &b) { return a.id < b.id; });
  check(!Level::parse(more.text(), back, why) && strstr(why.c_str(), "too much"), "one more in the file is refused: " + why);
  // Anything by anybody.
  LockTest::begin();
  copy = gLevel;
  int done = 0, had = 0;
  for (int i = 0; i < 2500; i++) {
    AskS q = T::any(r);
    if (r.i(2) && !gLevel.list.empty()) {
      Edit e = gLevel.list[(size_t)r.i((int)gLevel.list.size())];
      if (e.kind == ED_SHAPE) {
        if (r.i(2)) e.size = {10.f + r.i(30), 5.f + r.i(20), 10.f + r.i(30)};
        had += FrontsTest::wear(r, e, 6), q = AskS(), q.change.push_back(Building::set(e));
      }
    }
    done += building.decide(r.i(3), q).id != 0;
    if (r.i(5) == 0) T::tell(copy, sense);
  }
  T::tell(copy, sense);
  check(sense && copy.list == gLevel.list, "a guest has the same in the end");
  check(done > 500 && had > 200 && Level::parse(gLevel.text(), back, why) && back.list == gLevel.list && back.text() == gLevel.text(),
        fmt("%d changes, %d fronts, and the file is a good one: ", done, had) + why);
}
#ifdef GRIDLOCK_LEVEL_MAPS
// Two brick shapes side by side: also in the coarser levels each has bricks of the right size, although their corners are the same points.
static void testFrontCorners() {
  typedef FrontsTest X;
  Kit k;
  for (int i = 0; i < 12; i++) k.shape(X::box({i * 7.f, 0, 0}, {7, 12, 7}));
  const Cooked c = cook(k.mesh, 0);
  int n = 0, wrong = 0;
  for (const Chunk &h : c.ch)
    for (int l = 1; l < LODS; l++)
      for (uint32_t i = h.first[l]; i + 2 < h.first[l] + h.n[l]; i += 3)
        for (int j = 0; j < 3; j++) {
          const GVtx &a = c.v[c.i[i + j]], &b = c.v[c.i[i + (j + 1) % 3]];
          n++, wrong += fabsf(len(a.uv - b.uv) - len(a.p - b.p)) > 1.2f;
        }
  check(n > 500 && !wrong, fmt("bricks keep their size from a distance: %d of %d edges are stretched", wrong, n));
}
static void testFronts(int seed) {
  testFrontCorners();
  testFrontLines(seed), testFrontRoom(seed);
  typedef FrontsTest X;
  EditTest T;
  if (const char *l = getenv("LOOK")) T.shots = l;
  T.dir = testFolder();
  std::string why;
  saves.dir = T.dir;
  Level first;
  first.id = 0x7e48, first.name = "FRONTS", first.city = OWN_MAP, first.map = MapFiles::create("FRONTS");
  const std::string path = T.dir + "/levels/fronts.txt";
  check(LevelFiles::write(path, first.text()) && levelFiles.begin(path, T.dir + "/maps", why), "the level can be opened: " + why);
  if (!openGL(T.fb)) return check(false, "there is a picture");
  srand((unsigned)seed);
  R.budget = 1e9f;
  saves.open(T.dir);
  game.init();
  front.leave();
  game.mode = Game::PLAY;
  gSeat->in = Input();
  testFrontPicture(seed);
  T.frames(30);
  T.swap();
  editor.scene.use(Setting::NOON), editor.scene.use(Setting::CARS), editor.scene.use(Setting::WALKERS);
  const vec3 spot = onLand({90, 0, 90});
  auto settle = [&] {
    for (int i = 0; i < 3; i++) W.stream(spot, {0, 0, 0}, true), T.frames(2);
  };
  settle();
  Edit e = X::box(spot, {24, 9, 14});
  const int a = workshop.set(e);
  settle();
  // From in front of the side that looks along +z.
  auto at = [&](float x, float y = 1.5f, float away = 16) { T.aim(spot + vec3{x, y, 7}, {0, 3, away}); };
  auto fronts = [&] { return gLevel.find(a)->shape.fronts; };
  T.tool(Editor::SKATE);
  editor.ware[Editor::SKATE] = PC_N + RS_N + SHAPE_LOOK_N, editor.take();
  check(editor.fronts.on && editor.fronts.full, "a shop from the catalogue");
  at(-8);
  check(editor.fronts.hit && editor.fronts.no.empty(), "it would fit there: " + editor.fronts.no);
  T.look("fronts-1-in-hand");
  T.tap(K_FIRE), settle();
  check(fronts().size() == 1 && fronts()[0].x <= 1000 + 350 && editor.fronts.full, "a click puts it there, and the next one is in the hand");
  T.tap(K_FIRE);
  check(fronts().size() == 1 && !editor.fronts.no.empty() && editor.panel().bad, "no two in one place: " + editor.fronts.no);
  const WallFront was = editor.fronts.hand;
  T.tap(K_SHOVE), T.tap(K_IMP), T.tap(K_HARD), T.tap(K_HORN), T.tap(K_METHOD);
  EditTest::stroke(30), T.frames(1), EditTest::stroke(47), T.frames(1);
  const WallFront &h = editor.fronts.hand;
  check(h.art != was.art && h.w == was.w + 250 && h.h == was.h + 100 && h.look == 1 && h.trim != was.trim && h.form == 1, "every key changes what it says");
  T.tap(K_CAM);
  check(editor.fronts.hand.kind == 1, "C is another kind");
  at(1), T.tap(K_FIRE), settle();
  check(fronts().size() == 2, "a door beside the shop: " + editor.fronts.no);
  T.tap(K_AIM);
  check(!editor.fronts.full && editor.fronts.on, "the hand is empty");
  at(-8);
  check(editor.fronts.over == 0 && editor.panel().title == "Shop", "the shop is under the cross");
  T.look("fronts-2-two");
  T.tap(K_FIRE);
  check(editor.fronts.taken() && fronts().size() == 2, "a click takes it; it stays until it is put down");
  T.tap(K_SHOVE), at(8), T.tap(K_FIRE), settle();
  check(fronts().size() == 2 && fronts()[1].kind == 0 && fronts()[1].x > 12000 && !editor.fronts.full, "it has moved to the other side of the door");
  T.tap(K_T);
  check(fronts().size() == 2 && fronts()[0].kind == 0, "T takes the move back"), T.tap(K_RESET);
  settle(), at(8), T.tap(K_ENTER);
  check(editor.fronts.full && !editor.fronts.taken() && editor.fronts.hand.kind == 0, "F: another one like it");
  at(-8), T.tap(K_FIRE), T.tap(K_AIM), settle();
  check(fronts().size() == 3, "three");
  T.tap(K_X);
  check(fronts().size() == 2, "X takes one away"), T.tap(K_T);
  check(fronts().size() == 3, "T brings it back");
  T.aim(spot + vec3{0, 9, 0}, {0, 9, 3});
  check(!editor.fronts.hit, "none on a roof"), T.tap(K_AIM), T.tap(K_FIRE);
  check(fronts().size() == 3 && !editor.fronts.no.empty(), "and he is told: " + editor.fronts.no);
  T.tap(K_AIM);
  editor.ware[Editor::SKATE] = 0, editor.take();
  check(!editor.fronts.on && editor.full, "something else from the catalogue");
  T.tap(K_AIM);

  // The ground floor stops nobody who walks past, and can be walked up to: nothing of it is a hole.
  // All kinds in a row, by day, by night and from afar.
  std::vector<WallFront> row;
  float x = 0;
  std::vector<Edit> more;
  for (int i = 0; i < FRONT_N - 1 + FORM_N - 1; i++) {
    const int kind = i < FORM_N - 1 ? 0 : i - FORM_N + 2;
    const FrontDef &d = FRONTS[kind];
    Edit q = X::box(spot + vec3{0, 0, 40}, {std::min(9.f, d.most / 1000.f), 12, 14});
    if (kind == 7) q.size.x = 14, q.size.y = 15;
    WallFront f = X::of(kind);
    f.form = kind ? 0 : i + 1, f.w = std::min((int)(q.size.x * 1000), std::min(d.most, FORMS[f.form].most)), f.h = std::max(5000, d.high),
    f.art = d.arts ? i * 7 % d.arts : 0, f.look = i;
    q.size.x = f.w / 1000.f;
    ShapeBody b;
    b.make(q.shape, q.size);
    for (int s = 0; s < 4; s++)
      if (ShapeBody::Wall w; b.wall(q.shape, s, w) && w.uz * w.uz < .01 && w.ux > 0) f.side = s;
    q.shape.fronts = {f}, q.shape.wear(i % 3 ? 1 : 0);
    q.p.x = spot.x + x + q.size.x * .5f, x += q.size.x;
    if (const char *no = Level::check(q)) check(false, no);
    more.push_back(q);
    if (i % 11 == 10 || i == FRONT_N - 1 + FORM_N - 2) {
      for (Edit &o : more) o.p.x -= x * .5f, o.p.z += i > 11 ? 60 : 0, check(workshop.set(o), workshop.why ? workshop.why : "");
      more.clear(), x = 0;
    }
  }
  settle();
  for (int hour : {(int)Setting::NOON, (int)Setting::MIDNIGHT}) {
    const std::string when = hour == Setting::NOON ? "day" : "night";
    editor.scene.use(hour);
    for (int rowAt = 0; rowAt < 2; rowAt++)
      for (int k = -1; k < 2; k++) {
        T.aim(spot + vec3{k * 26.f, 3, 47.f + 60 * rowAt}, {-3, 1, 22});
        settle(), T.aim(spot + vec3{k * 26.f, 3, 47.f + 60 * rowAt}, {-3, 1, 22});
        gTime += 3;  // no tile is melting into another any more
        T.look(fmt("fronts-row%d-%d-%s", rowAt, k + 1, when.c_str()).c_str());
      }
  }
  editor.scene.use(Setting::NOON);
  T.tap(K_OK);
  std::string file;
  Level back;
  check(readFile(path, 1 << 20, file) && Level::parse(file, back, why) && back.list == gLevel.list, "it is saved, and comes back: " + why);
  testFrontRules(seed);
}
#endif
