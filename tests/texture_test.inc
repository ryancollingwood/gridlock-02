// ---- how the texture lies on a shape --------------------------------------------------
// Its lines in a file, damaged ones too, several players, what comes of a side when corners come and go, the picture near and far, and then the keys of a player.
// LOOK=<folder>: pictures.
struct TextureTest {
  static TexFit any(Rng &r, int side) {
    TexFit s;
    s.side = side, s.size = r.i(4) ? TexFit::LEAST + r.i(TexFit::MOST - TexFit::LEAST + 1) : 1000;
    if (r.i(3)) s.x = r.i(2 * TexFit::WAY + 1) - TexFit::WAY, s.y = r.i(2 * TexFit::WAY + 1) - TexFit::WAY;
    if (r.i(3)) s.turn = r.i(360);
    return s;
  }
  static void wear(Rng &r, Shape &s) {  // on some of its sides, in any order
    s.skin.clear();
    for (int i : {(int)SIDE_ALL, (int)SIDE_TOP, (int)SIDE_UNDER})
      if (r.i(2)) s.skin.push_back(any(r, i));
    for (int i = 0; i < s.sides(); i++)
      if (r.i(2)) s.skin.insert(s.skin.begin() + r.i((int)s.skin.size() + 1), any(r, i));
  }
  static bool same(vec2 a, vec2 b) { return fabsf(a.x - b.x) < 2e-3f && fabsf(a.y - b.y) < 2e-3f; }
  static Mesh drawn(const Edit &e, bool far) {
    Kit k;
    k.shape(e, far);
    return std::move(k.mesh);
  }
};
static void testTextureLines(int seed) {
  typedef TextureTest X;
  Rng r((uint32_t)seed);
  std::string why;
  size_t line = 0, block = 0;
  int n = 0;
  for (int i = 0; i < 6000; i++) {
    Edit e = anyShape(r, {-1900, 300, -1300}, 90), d;
    e.id = Level::LAST - 1 - i % 2, e.locked = i % 3 == 0;
    if (Level::check(e)) continue;
    check(Level::line(e).find('\n') == std::string::npos, "a shape without any of it is one line, as before");
    X::wear(r, e.shape);
    if (const char *no = Level::check(e)) return check(false, no);
    const std::string s = Level::line(e);
    block = std::max(block, s.size()), n += e.shape.extras();
    for (size_t a = 0, b; a < s.size(); a = b + 1) b = std::min(s.size(), s.find('\n', a)), line = std::max(line, b - a);
    check(Level::one(s, d, why) && d == e, "it comes back: " + s + ": " + why);
  }
  printf("%d textures; the longest line has %d letters, the longest shape %d\n", n, (int)line, (int)block);
  check(line <= (size_t)Level::LINE && block <= (size_t)Level::BLOCK && n > 5000, "all of it fits");

  // A file. The lines may come in any order: an older version writes those that it does not know at the end, and keeps them when their shape has gone.
  const std::string box = "shape 1000 1 2 3 yaw 0 size 4 4 4 look stone c8c0b0 plan -1000,-1000 1000,-1000 1000,1000 -1000,1000", part = "shape 1002 of 1001 1 2 3 yaw 0 size 4 4 4 look brick c8c0b0 plan round";
  const std::string rest = "object 1001 HUT\n" + part + "\nstand 1003 1001 60 2 3 yaw 0\n";
  Level a, b, plain;
  check(Level::parse(levelWith("skin of 1002 0 size 2.500\n" + box + "\nskin of 1000 all size 0.500 shift 0.250 -1.000 turn 45\n" + rest + "skin of 1000 2 size 1.000\nskin of 1700 all size 2.000\nskin of 1003 all size 2.000"), a, why),
        "it is read: " + why);
  check(a.find(1000)->shape.skin.size() == 2 && a.find(1002)->shape.skin.size() == 1 && a.other.empty(), "each belongs to its shape, and what belongs to none is gone");
  const TexFit *all = a.find(1000)->shape.skinOf(0), *two = a.find(1000)->shape.skinOf(2);
  check(all && all->side == SIDE_ALL && all->size == 500 && all->x == 250 && all->y == -1000 && all->turn == 45 && two && two->size == 1000 && !two->turn, "with the numbers that were written");
  check(Level::parse(a.text(), b, why) && b.list == a.list && b.text() == a.text(), "and is written the same again");
  check(Level::parse(levelWith(box + "\n" + rest), plain, why) && plain.text().find("skin") == std::string::npos, "nothing is said about a shape without any");
  const std::vector<Edit> out = a.unfolded({*a.find(1003)});
  check(out.size() == 1 && out[0].shape.skin == a.find(1002)->shape.skin, "a copy wears what its part wears");
  for (const char *no : {"skin", "skin of", "skin of 1000", "skin of x all size 2.000", "skin of 1000 all", "skin of 1000 all size", "skin of 1000 all size 0", "skin of 1000 all size 0.099", "skin of 1000 all size 10.001",
                         "skin of 1000 all size nan", "skin of 1000 all size 1e9", "skin of 1000 4 size 2.000", "skin of 1000 -1 size 2.000", "skin of 1000 16 size 2.000", "skin of 1000 00 size 2.000", "skin of 1000 1x size 2.000",
                         "skin of 1000 left size 2.000", "skin of 1000 all size 2.000 shift 1", "skin of 1000 all size 2.000 shift 41 0", "skin of 1000 all size 2.000 shift 0 -40.1", "skin of 1000 all size 2.000 turn 360",
                         "skin of 1000 all size 2.000 turn -1", "skin of 1000 all size 2.000 turn 1.5", "skin of 1000 all turn 4 size 2.000", "skin of 1000 all size 2.000 locked", "skin of 1002 1 size 2.000",
                         "skin of 1000 all size 2.000\nskin of 1000 all size 3.000"}) {
    check(!Level::parse(levelWith(box + "\n" + rest + no), b, why) && !why.empty(), std::string("this makes no sense: ") + no);
    Edit d;
    if (!strstr(no, "1002")) check(!Level::one(box + "\n" + no, d, why), std::string("nor from another player: ") + no);
  }
  Edit d;
  check(!Level::one("put 1000 block 1 2 3 yaw 0 size 4 1 1\nskin of 1000 all size 2.000", d, why) && !Level::one(box + "\nskin of 1001 all size 2.000", d, why) && !Level::one(box + "\n\n", d, why) &&
            !Level::one(box + "\n" + box, d, why),
        "only of the shape above it");
  const std::string good = box + "\nskin of 1000 all size 0.500 shift 0.250 -1.000 turn 45\nskin of 1000 2 size 1.000";
  int taken = 0;
  for (int i = 0; i < 6000; i++) {  // damaged anywhere
    std::string s = good;
    for (int k = 1 + r.i(3); k > 0; k--) s[(size_t)r.i((int)s.size())] = (char)(r.i(20) ? 32 + r.i(95) : 10);
    if (!Level::one(s, d, why)) continue;
    taken++;
    Edit q;
    check(!Level::check(d) && Level::one(Level::line(d), q, why) && q == d, "what is taken is as good as any other: " + s);
  }
  check(taken > 20, fmt("some of it is still a shape: %d", taken));
}
// No more than there is room for.
static void testTextureFull() {
  std::string why;
  Level b;
  std::string many;
  for (int i = 0; i < 200; i++) {
    many += fmt("shape %d %d 2 %d yaw 0 size 4 4 4 look stone c8c0b0 plan -1000,-1000 0,-1000 1000,-1000 1000,0 1000,1000 0,1000 -1000,1000 -1000,0\n", 1000 + i, i % 40 * 20 - 400, i / 40 * 64);
    for (const char *k : {"all", "0", "1", "2", "3", "4", "5", "6", "7", "top", "under"}) many += fmt("skin of %d %s size 2.%03d\n", 1000 + i, k, 1 + (int)strlen(k) * 100 + k[0]);
  }
  std::string file = levelWith(many);
  file.replace(file.find("next 1100"), 9, "next 5000");
  check(Level::parse(file, b, why), "a level with many: " + why);
  int sum = 0;
  for (const Edit &e : b.list) sum += e.shape.extras();
  LockTest::begin();
  gLevel = b;
  Edit e = b.list[0];
  e.id = 0, e.p.z += 900;
  while (sum + e.shape.extras() <= Level::EXTRAS) check(workshop.set(e), "one more"), sum += e.shape.extras(), e.p.x += 30;
  check(!workshop.set(e) && workshop.why && strstr(workshop.why, "sides"), fmt("%d are enough", sum));
  e.shape.skin.clear();
  check(workshop.set(e), "but a plain shape still fits");
  const std::string full = gLevel.text();
  check(Level::parse(full, b, why) && b.list == gLevel.list, "the full level can be read: " + why);
}
// Several players, undo, objects.
static void testTextureRules(int seed) {
  typedef BuildingTest T;
  LockTest::begin();
  Rng r((uint32_t)seed);
  Level copy = gLevel, back;
  bool sense = true;
  std::string why;
  Edit a = shapeAt(RS_BOX, {900, 60, 900}), b = shapeAt(RS_ROUND, {900, 63, 900});
  const int one = T::change(1, {Building::set(a)}).id, two = T::change(2, {Building::set(b)}).id;
  const Edit was = *gLevel.find(one);
  Edit n = was;
  n.shape.skin = {{2, 3000, 100, -200, 30}, {SIDE_ALL, 500, 0, 0, 0}, {1, 500, 0, 0, 0}};
  check(T::change(1, {Building::set(n)}).id == one && gLevel.find(one)->shape.skin.size() == 2 && gLevel.find(one)->shape.skin[0].side == SIDE_ALL, "ANN changes the texture; what says nothing of its own is left out");
  const Edit is = *gLevel.find(one);
  ChangeS late = Building::set(is);
  n = is, n.shape.skin[0].size = 700;
  check(T::change(2, {Building::set(n)}).id == one, "BOB too");
  check(!T::change(1, {late}).id, "ANN has not seen that yet: hers is refused");
  check(!T::ask(1, WANT_UNDO).id && gLevel.find(one)->shape.skin[0].size == 700, "nor does her undo take his away");
  check(T::ask(2, WANT_UNDO).id && *gLevel.find(one) == is && T::ask(2, WANT_REDO).id && gLevel.find(one)->shape.skin[0].size == 700, "he takes it back, and does it again");
  n = *gLevel.find(one), n.shape.skin[0].size = 99;
  check(!T::change(2, {Building::set(n)}).id, "there are limits");
  n = *gLevel.find(one), n.locked = true;
  check(T::change(0, {Building::set(n)}).id == one, "locked");
  n = *gLevel.find(one), n.shape.skin.clear();
  check(!T::change(2, {Building::set(n)}).id && T::ask(0, WANT_UNDO).id, "then its texture stays");
  // An object, another copy, and taken apart.
  const Edit loose = *gLevel.find(one);
  const int stand = LockTest::unite(1, "HUT", {one, two}).id;
  check(stand && gLevel.find(one)->shape == loose.shape, "as a part of an object it keeps it");
  Edit s = *gLevel.find(stand);
  s.id = 0, s.p.x += 60, s.yaw = 1;
  const int next = T::change(2, {Building::set(s)}).id;
  check(next && T::ask(2, WANT_APART, next).id, "a copy is taken apart");
  int same = 0;
  for (const Edit &e : gLevel.list) same += e.kind == ED_SHAPE && !e.of && e.shape == loose.shape;
  check(same == 1, "and its shape has the same texture");
  const std::string file = ObjectFiles::write("HUT", {*gLevel.find(one), *gLevel.find(two)});
  ObjectFiles::Kept kept;
  check(ObjectFiles::read(file, kept, why) && kept.part.size() == 2 && kept.part[0].shape == loose.shape, "the file of the object has it: " + why);
  for (int i = 0; i < 2000; i++) {
    std::string d = file;
    d[(size_t)r.i((int)d.size())] = (char)(r.i(9) ? 32 + r.i(95) : 10);
    if (ObjectFiles::read(d, kept, why))
      for (Edit &e : kept.part) check(!Level::check(e), "a damaged file gives good shapes or none");
  }
  // Anything by anybody: the guest has the same, and the file is a good one.
  int done = 0;
  for (int i = 0; i < 3000; i++) {
    AskS q = T::any(r);
    if (r.i(2) && !gLevel.list.empty()) {
      Edit e = gLevel.list[(size_t)r.i((int)gLevel.list.size())];
      if (e.kind == ED_SHAPE) TextureTest::wear(r, e.shape), q = AskS(), q.change.push_back(Building::set(e));
    }
    done += building.decide(r.i(3), q).id != 0;
    if (r.i(5) == 0) T::tell(copy, sense);
  }
  T::tell(copy, sense);
  check(sense && copy.list == gLevel.list, "a guest has the same in the end");
  check(done > 1000 && Level::parse(gLevel.text(), back, why) && back.list == gLevel.list && back.text() == gLevel.text(), fmt("%d changes, and the file is a good one: ", done) + why);
  // Whoever comes in is told everything at once, in messages that are not too long.
  gLevel = Level();
  gLevel.on = true, gLevel.id = 7, gLevel.name = "MANY", gLevel.city = NEW_YORK;
  for (int i = 0; i < 125; i++) {
    Edit e = anyShape(r, {(float)(i % 25) * 70 - 800, 60, (float)(i / 25) * 70}, 1);
    TextureTest::wear(r, e.shape);
    workshop.set(e);
  }
  std::vector<int> ids;
  for (const Edit &e : gLevel.list) ids.push_back(e.id);
  size_t most = 0;
  int told = 0;
  for (EditedS &q : Building::told(ids, 0)) most = std::max(most, packed(q).size()), told += (int)q.change.size();
  check(told == (int)ids.size() && most < Tcp::LONGEST, fmt("%d of them, at most %d bytes in a message", told, (int)most));
}
// The sides keep what they have when others come and go, and the picture has the pattern where the numbers say.
static void testTextureSides(int seed) {
  Rng r((uint32_t)seed);
  typedef ShapeLines L;
  Edit e = shapeAt(RS_BOX, {0, 0, 0});
  auto mark = [&] {
    e.shape.skin.clear();
    for (int i = 0; i < e.shape.sides(); i++) e.shape.skin.push_back({i, 2000 + i * 100, 0, 0, 0});
    check(!Level::check(e), "each side has another size");
  };
  auto size = [&](int side) { return e.shape.skinOf(side) ? e.shape.skinOf(side)->size : 1000; };
  auto facing = [&](float x, float z) {  // the size on the outermost side that faces there
    ShapeBody b;
    b.make(e.shape, e.size);
    double best = -1e9;
    int s = 0;
    for (int j = 0; j < b.sides(); j++) {
      const vec3 p = b.at(j, 0), q = b.at(j + 1, 0), n = norm(vec3{q.z - p.z, 0, p.x - q.x});
      if (dot(n, vec3{x, 0, z}) > .99f && p.x * x + p.z * z > best) best = p.x * x + p.z * z, s = b.out[(size_t)j].from;
    }
    return size(s);
  };
  mark();
  const int E = facing(1, 0), S = facing(0, 1), W_ = facing(-1, 0), N = facing(0, -1);
  L l;
  l.open(e), l.now = {L::SIDE, 1};
  check(!l.split(e) && e.shape.corners == 6 && facing(1, 0) == E, "a side that is cut in three keeps it on all of them");
  check(!l.pull(e, 1) && facing(1, 0) == E && facing(0, 1) == S && facing(-1, 0) == W_ && facing(0, -1) == N, "and so does the piece that is pulled out, and all others");
  int bare = 0;
  for (int i = 0; i < e.shape.sides(); i++) bare += !e.shape.skinOf(i);
  check(bare == 2, fmt("the two new walls have none: %d", bare));
  check(!l.pull(e, -1) && facing(1, 0) == E && e.shape.corners == 6, "back again the walls are gone");
  for (int i = 0; i < 2; i++) {
    l.now = {L::CORNER, l.now.i};
    check(!l.drop(e), "a corner goes");
  }
  check(e.shape.corners == 4 && facing(1, 0) == E && facing(0, 1) == S && facing(-1, 0) == W_ && facing(0, -1) == N, "the box is as it was");
  e = shapeAt(RS_ROUND, {0, 0, 0}), mark();
  const int all = size(0);
  l.open(e), l.now = {L::SIDE, 0};
  check(!l.split(e) && e.shape.corners == 8, "what is round gets corners");
  for (int i = 0; i < 8; i++) check(size(i) == all, "and its texture is on all of its sides");
  // The keys: size, turn, place, and as it was.
  e = shapeAt(RS_BOX, {0, 0, 0});
  l.open(e), l.now = {L::ALL, 0};
  for (int i = 0; i < 200; i++) l.grow(e, 1);
  check(size(0) == TexFit::MOST && size(SIDE_TOP) == TexFit::MOST, "ten times is the largest");
  for (int i = 0; i < 300; i++) l.grow(e, -1);
  check(size(0) == TexFit::LEAST, "a tenth the smallest");
  while (size(0) < 1000) l.grow(e, 1);
  check(e.shape.skin.empty(), "on the way back it is as it was, and nothing is left of it");
  l.now = {L::SIDE, 2};
  l.spin(e, -15), l.slide(e, 20, -40), l.grow(e, 1);
  check(e.shape.skin.size() == 1 && e.shape.skin[0] == TexFit{2, 1100, 20, -40, 345}, "one side alone");
  check(l.slide(e, 41000, 0) && e.shape.skin[0].x == 20, "but not kilometres away");
  l.now = {L::CORNER, 0};
  check(l.slide(e, 20, 0) && l.plain(e), "a corner has no texture");
  l.now = {L::ALL, 0};
  l.spin(e, 90);
  check(size(2) == 1100 && e.shape.skinOf(1)->turn == 90, "a side keeps its own when all others are changed");
  l.now = {L::SIDE, 2};
  check(!l.plain(e) && e.shape.skin.size() == 1 && e.shape.skinOf(2)->turn == 90, "until it is put back: then it is like the others");
  l.now = {L::ALL, 0};
  check(!l.plain(e) && e.shape.skin.empty(), "and all together");
  for (L::Kind k : {L::UNDER, L::ALL}) {
    l.now = {k, 0};
    const Edit was = e;
    check(l.pull(e, 1) && l.widen(e, 1) && l.bend(e, 50) && l.split(e) && l.drop(e) && e == was, "the keys for its form need a side, a corner or the top");
  }
  e.shape.wear(8);
  check(l.grow(e, 1) && e.shape.skin.empty(), "paint has no pattern");
  e.shape.wear(7), l.now = {L::TOP, 0};
  check(l.grow(e, 1) != nullptr, "nor has the top of glass one that can be moved");

  // The picture: every point is where it was, and its place in the pattern is what TexFit::at makes of the old one, near and far.
  int points = 0, both = 0;
  for (int i = 0; i < 400; i++) {
    Edit e = anyShape(r, {0, 0, 0}, 1);
    e.yaw = 0;
    if (Level::check(e)) continue;
    Edit w = e;
    TextureTest::wear(r, w.shape);
    if (Level::check(w)) continue;
    std::map<std::array<float, 6>, std::vector<vec2>> seen;  // several: two sides in one line share a point, and each has its own pattern
    for (bool far : {false, true}) {
      const Mesh p = TextureTest::drawn(e, far), q = TextureTest::drawn(w, far);
      if (p.v.size() != q.v.size() || p.i != q.i) return check(false, "a texture changes nothing else");
      for (size_t k = 0; k < p.v.size(); k++) {
        if (len(p.v[k].p - q.v[k].p) > 0 || len(p.v[k].n - q.v[k].n) > 0) return check(false, "a texture moves nothing");
        bool found = TextureTest::same(q.v[k].uv, p.v[k].uv);
        for (const TexFit &s : w.shape.skin) found |= TextureTest::same(q.v[k].uv, s.at(p.v[k].uv));
        if (!found) return check(false, fmt("a point of the pattern is somewhere else: %.3f %.3f", q.v[k].uv.x, q.v[k].uv.y));
        points++;
        // What is flat has the same points near and far, and they have to agree.
        const std::array<float, 6> at{q.v[k].p.x, q.v[k].p.y, q.v[k].p.z, q.v[k].n.x, q.v[k].n.y, q.v[k].n.z};
        const bool curved = !e.shape.corners || e.shape.rises || std::any_of(e.shape.corner, e.shape.corner + e.shape.corners, [](const Shape::Corner &c) { return c.b; });
        if (!far)
          seen[at].push_back(q.v[k].uv);
        else if (const auto had = seen.find(at); !curved && had != seen.end())
          both++, check(std::any_of(had->second.begin(), had->second.end(), [&](vec2 o) { return TextureTest::same(o, q.v[k].uv); }), "near and far agree");
      }
    }
  }
  check(points > 20000 && both > 200, fmt("%d points, %d of them near and far", points, both));
  // One example by hand: a wall that looks along +z, with the pattern twice as large, half a metre to the right.
  e = shapeAt(RS_BOX, {0, 0, 0});
  e.shape.skin = {{SIDE_ALL, 2000, 500, 0, 0}};
  int hit = 0;
  for (const Vtx &q : TextureTest::drawn(e, false).v)
    if (q.n.z > .9f) hit++, check(fabsf(q.uv.x - (q.p.x - .5f) / 2) < 1e-4f && fabsf(q.uv.y - q.p.y / 2) < 1e-4f, "the pattern is where the numbers say");
  check(hit == 4, "four points");
}
#ifdef GRIDLOCK_LEVEL_MAPS
static void testTexture(int seed) {
  testTextureLines(seed), testTextureSides(seed);
  EditTest T;
  if (const char *l = getenv("LOOK")) T.shots = l;
  T.dir = testFolder();
  std::string why;
  saves.dir = T.dir;
  Level first;
  first.id = 0x7e47, first.name = "TEXTURES", first.city = OWN_MAP, first.map = MapFiles::create("TEXTURES");
  const std::string path = T.dir + "/levels/textures.txt";
  check(LevelFiles::write(path, first.text()) && levelFiles.begin(path, T.dir + "/maps", why), "the level can be opened: " + why);
  if (!openGL(T.fb)) return check(false, "there is a picture");
  srand((unsigned)seed);
  R.budget = 1e9f;
  saves.open(T.dir);
  game.init();
  front.leave();
  game.mode = Game::PLAY;
  gSeat->in = Input();
  T.frames(30);
  T.swap();
  editor.scene.use(Setting::NOON), editor.scene.use(Setting::CARS), editor.scene.use(Setting::WALKERS);
  const vec3 spot = onLand({90, 0, 90});
  auto settle = [&] {
    for (int i = 0; i < 3; i++) W.stream(spot, {0, 0, 0}, true), T.frames(2);
  };
  settle();
  Edit e = shapeAt(RS_BOX, spot);
  e.size = {4, 3, 4}, e.shape.wear(1);
  const int a = workshop.set(e);
  settle();
  const vec3 from{-7, 3, 2}, on = spot + vec3{-2, 1.5f, 0};
  T.tool(Editor::SKATE), T.tap(K_AIM), T.aim(on, from), T.tap(K_FIRE), T.tap(K_ENTER);
  check(editor.lines.on, "the shape is open");
  const Edit was = *gLevel.find(a);
  auto part = [&](ShapeLines::Kind k, int i = 0) {
    for (int n = 0; n < 40 && !(editor.lines.now == ShapeLines::Part{k, i}); n++) T.tap(K_CAM);
    check(editor.lines.now == ShapeLines::Part{k, i}, "Z and C reach every part");
  };
  auto shown = [&](const char *name) {
    const Panel p = editor.panel();
    return std::any_of(p.row.begin(), p.row.end(), [&](const auto &q) { return q.name == std::string(name); });
  };
  part(ShapeLines::ALL);
  check(editor.panel().title == "All sides" && shown("Texture size"), "all of it can be chosen, and the inspector shows the texture");
  T.look("texture-1-as-it-was");
  static const int LESS = 33, MORE = 30, LEFT_ = 43, RIGHT_ = 47;
  for (int i = 0; i < 8; i++) check(EditTest::stroke(MORE), "] is for the editor"), T.frames(1);
  check(editor.hand.shape.skin.size() == 1 && editor.hand.shape.skin[0].size == 1800, "it gets larger");
  T.look("texture-2-larger");
  part(ShapeLines::SIDE, 3);
  for (int i = 0; i < 3; i++) EditTest::stroke(RIGHT_), T.frames(1);
  for (int i = 0; i < 3; i++) EditTest::stroke(LESS), T.frames(1);
  auto arrow = [&](int code) { EditTest::stroke(code), T.frames(1), EditTest::stroke(code, nullptr, false), T.frames(1); };
  arrow(124), arrow(126), arrow(126);
  const TexFit s = editor.lines.skin(editor.hand);
  check(s == TexFit{3, 1500, 20, 40, 315}, fmt("one side: %d, %d %d, %d", s.size, s.x, s.y, s.turn));
  EditTest::stroke(LEFT_), T.frames(1);
  check(editor.lines.skin(editor.hand).turn == 330, "back a little");
  T.look("texture-3-one-side");
  T.tap(K_OLLIE);
  check(editor.lines.skin(editor.hand).side == SIDE_ALL && editor.lines.on, "SPACE gives it back what the others have");
  EditTest::stroke(RIGHT_), T.frames(1);
  check(*gLevel.find(a) == was, "nothing of the level has changed yet");
  T.tap(K_AIM), T.tap(K_FIRE), settle();
  const Edit now = *gLevel.find(a);
  check(now.shape.skin.size() == 2 && now.shape.skin[0].size == 1800 && now.shape.skin[1].turn == 345, "a click keeps it: " + Level::line(now));
  T.look("texture-4-kept");
  T.tap(K_AIM), T.tap(K_T);
  check(*gLevel.find(a) == was, "T takes it back");
  T.tap(K_RESET);
  check(*gLevel.find(a) == now, "and does it again");
  T.aim(on, from), T.tap(K_ENTER);
  check(!editor.hand.id && editor.hand.shape == now.shape, "a copy looks the same");
  T.tap(K_AIM);
  // All materials beside each other, as they are and larger and turned.
  for (int i = 0; i < SHAPE_LOOK_N; i++)
    for (int k = 0; k < 2; k++) {
      Edit q = shapeAt(k ? RS_ROUND : RS_BOX, spot + vec3{8.f + 5 * k, 0, 5.f * (float)i - 20});
      q.size = {4, 3, 4}, q.shape.wear(i);
      q.shape.skin = {{SIDE_ALL, 2500, 0, 0, 30}};
      workshop.set(q);
    }
  settle();
  T.aim(spot + vec3{8, 1, 0}, {-16, 9, 0});
  T.look("texture-5-materials");
  T.tap(K_OK);
  std::string file;
  Level back;
  check(readFile(path, 1 << 20, file) && Level::parse(file, back, why) && back.list == gLevel.list, "it is saved, and comes back: " + why);
  testTextureFull(), testTextureRules(seed);
}
#endif
