// ---- the lock of shapes and objects --------------------------------------------------
// The rules with several players, the file, damaged lines, and then the keys of a player. LOOK=<folder>: pictures.
struct LockTest {
  typedef BuildingTest T;
  static AnswerS unite(int seat, const char *name, std::vector<int> ids) {
    AskS q;
    q.what = WANT_OBJECT;
    Edit o;
    o.kind = ED_OBJECT, o.id = Level::OWN, o.text = name;
    q.change.push_back({0, true, 0, Level::line(o)});
    for (int id : ids) q.change.push_back({id, true, Building::sum(id), ""});
    return building.decide(seat, q);
  }
  static AnswerS lock(int seat, int id, bool on) {
    Edit e = *gLevel.find(id);
    e.locked = on;
    return T::change(seat, {Building::set(e)});
  }
  static std::string all() {  // everything in the level. What is refused may use up a number: that is not a change
    std::string s;
    for (const Edit &e : gLevel.list) s += Level::line(e) + "\n";
    return s;
  }
  // Somebody asks for it, and nothing at all changes.
  static void no(AnswerS a, const std::string &was, const char *what) {
    check(!a.id && a.why.find("locked") != std::string::npos && all() == was, std::string(what) + ": " + a.why);
  }
  static void begin() {
    gLevel = Level();
    gLevel.on = true, gLevel.id = 7, gLevel.name = "LOCKS", gLevel.city = NEW_YORK;
    workshop = Workshop();
    workshop.open = true;
    building = Building();
    building.may = MAY_ALL;
    gSeats[1].name = "ANN", gSeats[2].name = "BOB";
    gSeats[1].here = gSeats[2].here = true;
  }
};
static void testLockRules(int seed) {
  typedef BuildingTest T;
  typedef LockTest K;
  K::begin();
  Level copy = gLevel;
  bool sense = true;
  Edit a = shapeAt(RS_BOX, {900, 60, 900}), b = shapeAt(RS_ROUND, {900, 63, 900});
  const int one = T::change(1, {Building::set(a)}).id, two = T::change(2, {Building::set(b)}).id;
  const std::string open = K::all();
  check(one && two && open.find("locked") == std::string::npos, "nothing is locked to begin with, and nothing is said about it");
  Edit n = shapeAt(RS_BOX, {800, 60, 900});
  n.locked = true;
  check(!T::change(1, {Building::set(n)}).id && K::all() == open, "nothing new comes with a lock");
  n = *gLevel.find(one), n.locked = true, n.p.x += 1;
  check(!T::change(1, {Building::set(n)}).id && K::all() == open, "nor does a lock hide another change");
  T::ask(2, WANT_HOLD, one);
  check(!K::lock(1, one, true).id && K::all() == open, "what somebody has in hand cannot be locked");
  T::ask(2, WANT_FREE);
  check(K::lock(1, one, true).id == one && gLevel.find(one)->locked, "ANN locks it");
  std::string was = K::all();
  for (int seat : {0, 1, 2}) {
    const Edit e = *gLevel.find(one);
    auto with = [&](const char *what, std::function<void(Edit &)> f) {
      Edit q = e;
      f(q), K::no(T::change(seat, {Building::set(q)}), was, what);
      q.locked = false, K::no(T::change(seat, {Building::set(q)}), was, "not together with the lock either");
    };
    with("nobody moves it", [](Edit &q) { q.p.x += 1; });
    with("nobody turns it", [](Edit &q) { q.yaw += 1; });
    with("nobody makes it larger", [](Edit &q) { q.size.y += 1; });
    with("nobody reshapes it", [](Edit &q) { q.shape = readyShape(RS_DOME); });
    with("nobody paints it", [](Edit &q) { q.shape.colour = 0x123456; });
    K::no(T::change(seat, {Building::take(one)}), was, "nobody takes it away");
    K::no(T::ask(seat, WANT_HOLD, one), was, "nobody takes it into his hand");
    K::no(K::unite(seat, "HUT", {one, two}), was, "it does not become part of an object");
  }
  check(!T::ask(1, WANT_REDO).id && K::all() == was, "there is nothing to do again");
  // Undo: the lock is a step like any other; what was done before it comes after it.
  check(T::ask(1, WANT_UNDO).id && K::all() == open && T::ask(1, WANT_REDO).id && K::all() == was, "the lock is taken back, and put on again");
  check(K::lock(2, one, false).id && !gLevel.find(one)->locked, "BOB takes off what ANN has locked");
  check(!T::ask(1, WANT_UNDO).id && !gLevel.find(one)->locked, "and hers does not go off once more");
  check(T::ask(2, WANT_UNDO).id && gLevel.find(one)->locked && T::ask(2, WANT_REDO).id && !gLevel.find(one)->locked, "BOB takes back that he took it off");
  n = *gLevel.find(one), n.p.x += 5;
  check(T::change(1, {Building::set(n)}).id && K::lock(2, one, true).id, "ANN moves it, BOB locks it there");
  was = K::all();
  check(!T::ask(1, WANT_UNDO).id && K::all() == was, "her undo does not move what is locked now");
  check(K::lock(0, one, false).id, "whoever may build may take it off");

  // An object and its copies.
  const int stand = K::unite(1, "HUT", {one, two}).id, object = gLevel.find(stand)->of;
  Edit s = *gLevel.find(stand);
  s.id = 0, s.p.x += 60;
  const int next = T::change(2, {Building::set(s)}).id;
  n = *gLevel.find(one), n.shape.colour = 0x336699;
  check(stand && next && T::change(1, {Building::set(n)}).id == one, "ANN paints a part of a hut that stands there twice");
  check(K::lock(2, next, true).id && gLevel.find(next)->locked && !gLevel.find(stand)->locked, "BOB locks one of the copies");
  was = K::all();
  const Edit part = *gLevel.find(one);
  n = part, n.shape.colour = 0x123456, K::no(T::change(0, {Building::set(n)}), was, "a part of it cannot be painted");
  n = part, n.p.x += 1, K::no(T::change(0, {Building::set(n)}), was, "or moved");
  n = part, n.id = 0, K::no(T::change(0, {Building::set(n)}), was, "one more cannot be added");
  K::no(T::change(0, {Building::take(two)}), was, "or one be taken out");
  K::no(T::ask(0, WANT_APART, next), was, "and the copy is not taken apart");
  n = *gLevel.find(next), n.p.x += 1, K::no(T::change(1, {Building::set(n)}), was, "nor moved");
  n = part, n.locked = true;
  T::change(0, {Building::set(n)});
  check(K::all() == was, "a part has no lock of its own");
  K::no(T::ask(1, WANT_UNDO), was, "ANN cannot take back her paint while it is locked");
  check(!T::ask(1, WANT_REDO).id && K::all() == was, "or do it again");
  Edit moved = *gLevel.find(stand);
  moved.p.z += 9;
  check(T::change(1, {Building::set(moved)}).id == stand, "the copy that is not locked can still be moved");
  Edit more = *gLevel.find(next);
  more.id = 0, more.locked = false, more.p.z += 60;
  const int third = T::change(1, {Building::set(more)}).id;
  check(third && !gLevel.find(third)->locked, "a copy of a locked one is free");
  check(T::ask(1, WANT_APART, third).id && !gLevel.find(third), "and can be taken apart: the object is left as it is");
  for (const Edit &e : gLevel.list) check(e.kind != ED_SHAPE || !e.locked, "what comes of it is not locked");
  check(!T::change(0, {Building::take(object)}).id, "the object stays");
  Edit d;
  d.kind = ED_DECAL, d.what = 0, d.text = "HI", d.p = gLevel.find(next)->p + vec3{2, 1, 0}, d.out = {1, 0, 0}, d.size = {1, 1, 0};
  const char *no = Level::check(d);
  check(!no && T::change(2, {Building::set(d)}).id, std::string("a decal can be stuck on it: ") + (no ? no : ""));
  // Several at once.
  std::vector<ChangeS> both;
  std::vector<int> ids;
  for (const Edit &e : gLevel.list)
    if (e.kind == ED_SHAPE && !e.of) ids.push_back(e.id);
  check(ids.size() == 2, "two loose shapes");
  for (int id : ids) {
    Edit e = *gLevel.find(id);
    e.locked = true, both.push_back(Building::set(e));
  }
  was = K::all();
  check(T::change(0, both).id && gLevel.find(ids[0])->locked && gLevel.find(ids[1])->locked, "a selection is locked in one go");
  const std::string shut = K::all();
  n = *gLevel.find(stand), n.p.x += 3;
  Edit m = *gLevel.find(ids[1]);
  m.p.x += 3;
  K::no(T::change(0, {Building::set(n), Building::set(m)}), shut, "of several changes none is made if one of them is locked");
  check(T::ask(0, WANT_UNDO).id && K::all() == was && T::ask(0, WANT_REDO).id && K::all() == shut, "undone and done again in one go");
  T::tell(copy, sense);
  check(sense && copy.list == gLevel.list, "a guest has the same");
  Level back;
  std::string why;
  check(Level::parse(gLevel.text(), back, why) && back.list == gLevel.list && back.text() == gLevel.text(), "the file keeps the locks: " + why);

  // Any number of changes by three people: nothing that is locked ever changes, whoever asks and however.
  Rng r((uint32_t)seed);
  int done = 0, refused = 0, locks = 0;
  for (int i = 0; i < 5000; i++) {
    AskS q = T::any(r);
    if (r.i(4) == 0 && !gLevel.list.empty()) {
      Edit e = gLevel.list[(size_t)r.i((int)gLevel.list.size())];
      if (e.kind == ED_SHAPE || e.kind == ED_STAND) e.locked = r.i(3) || !e.locked, q = AskS(), q.change.push_back(Building::set(e));
    }
    std::vector<Edit> held;
    for (const Edit &e : gLevel.list)
      if (gLevel.shut(e)) held.push_back(e);
    const bool ok = building.decide(r.i(3), q).id;
    ok ? done++ : refused++, locks += !held.empty();
    for (const Edit &e : held) {
      const Edit *is = gLevel.find(e.id);
      if (!is || !Level::alone(*is, e)) check(false, fmt("%d has changed although it was locked, by %d", e.id, q.what)), i = 5000;
    }
    if (r.i(5) == 0) T::tell(copy, sense);
  }
  T::tell(copy, sense);
  check(sense && copy.list == gLevel.list && copy.next == gLevel.next, "and a guest has the same in the end");
  check(done > 1200 && refused > 100 && locks > 1000, fmt("%d changes, %d refused, %d times something was locked", done, refused, locks));
  check(Level::parse(gLevel.text(), back, why) && back.text() == gLevel.text(), "the file is a good one: " + why);
}
static void testLockLines(int seed) {
  Rng r((uint32_t)seed);
  std::string why;
  size_t longest = 0;
  for (int i = 0; i < 6000; i++) {
    Edit e = anyShape(r, {-1900, 300, -1300}, 90), d;
    e.id = Level::LAST - 1, e.locked = true;
    if (Level::check(e)) continue;
    const std::string s = Level::line(e);
    longest = std::max(longest, s.size());
    check(Level::one(s, d, why) && d == e && d.locked, "a locked shape comes back: " + s + ": " + why);
  }
  printf("the longest line of a locked shape: %d letters\n", (int)longest);
  check(longest <= (size_t)Level::LINE, "it fits");
  Edit d;
  const std::string box = "shape 1000 1 2 3 yaw 0 size 4 4 4 look stone c8c0b0 plan -1000,-1000 1000,-1000 1000,1000 -1000,1000";
  const std::string part = "shape 1000 of 1001 1 2 3 yaw 0 size 4 4 4 look stone c8c0b0 plan round";
  check(Level::one(box + " locked", d, why) && d.locked && Level::one(box, d, why) && !d.locked && Level::one(part, d, why), "these can be read: " + why);
  for (const std::string &s : {box + " locked locked", box + " LOCKED", box + " locked 1", box + " lock", box + " locked rise 1000,1000", part + " locked",
                               std::string("stand 1000 1001 1 2 3 yaw 0 locked locked"), std::string("stand 1000 1001 1 2 3 yaw 0 open"),
                               std::string("stand 1000 1001 1 2 3 locked yaw 0"), std::string("put 1000 block 1 2 3 locked"), std::string("object 1000 HUT\nlocked")})
    if (s[0] == 'o') {  // a line of its own is one that no version knows: kept, and it locks nothing
      Level l;
      check(Level::parse(levelWith(s + "\nshape 1001 of 1000 0 0 0 yaw 0 size 4 4 4 look stone c8c0b0 plan round"), l, why) && l.other.size() == 1, "an unknown line: " + why);
    } else
      check(!Level::one(s, d, why), "this makes no sense: " + s);
  for (int i = 0; i < 4000; i++) {  // damaged anywhere
    std::string s = r.i(2) ? box + " locked" : "stand 1000 1001 1 2 3 yaw 0 locked";
    for (int k = 1 + r.i(3); k > 0; k--) s[(size_t)r.i((int)s.size())] = (char)(32 + r.i(95));
    if (Level::one(s, d, why)) check(!d.locked || d.kind == ED_SHAPE || d.kind == ED_STAND, "only what can have a lock has one: " + s);
  }
}
#ifdef GRIDLOCK_LEVEL_MAPS
static const int SEMICOLON = 41;
static void testLock(int seed) {
  testLockLines(seed);
  EditTest T;
  if (const char *l = getenv("LOOK")) T.shots = l;
  T.dir = testFolder();
  std::string why;
  saves.dir = T.dir;
  Level first;
  first.id = 0x10c4, first.name = "LOCKS", first.city = OWN_MAP, first.map = MapFiles::create("LOCKS");
  const std::string path = T.dir + "/levels/locks.txt";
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
  e.size = {4, 3, 4};
  const int a = workshop.set(e);
  e.p.z += 8;
  const int b = workshop.set(e);
  check(a && b, "two boxes");
  settle();
  const vec3 from{-9, 5, 2}, on = spot + vec3{-2, 1.5f, 0}, other = on + vec3{0, 0, 8};
  auto semi = [&] { check(EditTest::stroke(SEMICOLON), "the key is for the editor"), T.frames(2); };
  auto is = [&](int id) { return gLevel.find(id)->locked; };
  auto shown = [&](const char *k) {
    const Panel p = editor.panel();
    return std::any_of(p.strip.begin(), p.strip.end(), [&](const auto &q) { return !strcmp(q.k, k); });
  };
  T.tool(Editor::SKATE), T.tap(K_AIM), T.aim(on, from);
  check(editor.under.on && editor.under.e.id == a && shown(";"), "the key is shown for a shape under the cross");
  semi();
  check(is(a) && !is(b), "it is locked: " + editor.say);
  T.aim(on, from);
  check(editor.panel().title == "Box" && editor.panel().about.find("Locked") == 0 && !shown("X"), "the inspector says so");
  T.look("lock-1-under-the-cross");
  const std::string shut = gLevel.text();
  T.tap(K_FIRE);
  check(!editor.full && gLevel.text() == shut && editor.say.find("locked") != std::string::npos, "a click does not take it: " + editor.say);
  T.tap(K_X);
  check(gLevel.text() == shut && editor.say.find("locked") != std::string::npos, "nor X away: " + editor.say);
  T.tap(K_ENTER);
  check(editor.full && !editor.hand.id && !editor.hand.locked, "F takes a copy, which is free");
  T.tap(K_AIM);
  editor.brush.take(2), T.frames(1), T.aim(on, from), T.tap(K_FIRE);
  check(gLevel.text() == shut && editor.say.find("locked") != std::string::npos, "paint does not stick: " + editor.say);
  T.tap(K_AIM);
  T.aim(on, from), semi();
  check(!is(a), "the same key takes it off");
  T.tap(K_T);
  check(is(a), "undo puts it on again");
  T.tap(K_RESET);
  check(!is(a), "redo off");
  // Of what is selected, and of several.
  T.aim(on, from), T.tap(K_FIRE);
  check(editor.full && editor.pinned && shown(";"), "it is selected");
  semi();
  check(is(a) && !editor.full, "it is locked, and he lets go of it");
  auto shift = [&](vec3 p) { T.aim(p, from), gSeat->in.down[K_MANUAL] = true, T.tap(K_FIRE), gSeat->in.down[K_MANUAL] = false; };
  shift(on), shift(other);
  check(editor.some.size() == 2, "a locked one can be chosen too");
  T.look("lock-2-two-chosen");
  semi();
  check(is(a) && is(b), "both are locked, for one was not");
  T.tap(K_ENTER);
  check(editor.naming.open, "it asks for a name");
  T.tap(K_OK);
  check(gLevel.pieces(1002).empty() && editor.naming.open && editor.say.find("locked") != std::string::npos, "but no object comes of them: " + editor.say);
  T.tap(K_PAUSE);
  semi();
  check(!is(a) && !is(b), "none of them is any more");
  T.tap(K_ENTER), T.tap(K_OK);
  const Edit *s = nullptr;
  for (const Edit &q : gLevel.list)
    if (q.kind == ED_STAND) s = &q;
  check(s, "now they are an object: " + editor.say);
  if (!s) return;
  const int hut = s->id;
  Edit far_ = *s;
  far_.id = 0, far_.p.x += 14;
  const int second = workshop.set(far_);
  settle();
  T.aim(on, from), semi();
  check(is(hut) && !is(second), "one copy is locked");
  T.aim(on + vec3{14, 0, 0}, from), T.tap(K_FIRE), T.tap(K_ENTER);
  check(editor.inside == second && editor.panel().bad && editor.panel().worry.find("locked") != std::string::npos, "the other one opens, and says that its shapes stay");
  const std::string two = gLevel.text();
  T.aim(on + vec3{14, 0, 0}, from), T.tap(K_X);
  check(gLevel.text() == two, "none of them goes: " + editor.say);
  T.look("lock-3-a-copy-is-locked");
  semi();
  check(gLevel.text() == two, "a part has no lock: " + editor.say);
  // Saved, and back.
  T.tap(K_AIM), T.tap(K_OK);
  std::string s2;
  Level back;
  check(readFile(path, 1 << 20, s2) && Level::parse(s2, back, why) && back.find(hut) && back.find(hut)->locked && !back.find(second)->locked, "the file has it: " + why);
  testLockRules(seed);
}
#endif
