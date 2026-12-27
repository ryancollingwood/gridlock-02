// ---- the tools of the editor used on what other tools have made ---------------------
// Decals on shapes and on objects, also far out on a wing, on ground with a puddle; and that all of them survive the file and undoing. LOOK=<folder>: pictures.
#ifdef GRIDLOCK_LEVEL_MAPS
static void testMixed(int seed) {
  EditTest T;
  if (const char *l = getenv("LOOK")) T.shots = l;
  T.dir = testFolder();
  std::string why;
  saves.dir = T.dir;
  const uint64_t id = MapFiles::create("MIXED");
  Level first;
  first.id = 0x70e7, first.name = "MIXED", first.city = OWN_MAP, first.map = id;
  const std::string path = T.dir + "/levels/mixed.txt";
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
  // The middle of a tile, so that a wing of 38 m ends well inside the next one.
  const vec3 spot = onLand({(floorf((90 + 2060) / 64.f) + .5f) * 64 - 2060, 0, (floorf((90 + 1480) / 64.f) + .5f) * 64 - 1480});
  auto settle = [&](vec3 p) {
    for (int i = 0; i < 3; i++) W.stream(p, {0, 0, 0}, true), T.frames(2);
  };
  settle(spot);
  auto put = [&](const Edit &e, const char *what) {
    const int n = workshop.set(e);
    check(n, std::string(what) + ": " + (workshop.why ? workshop.why : ""));
    return n;
  };
  auto count = [&](int k) { return (int)std::count_if(gLevel.list.begin(), gLevel.list.end(), [&](const Edit &e) { return e.kind == k; }); };
  auto lost = [&] { return DecalTest::ready(T), Editor::lost(); };

  // An object: a tower, and a wing that reaches far out of its tile.
  Edit tower = shapeAt(RS_BOX, spot);
  tower.size = {8, 6, 8};
  Edit wing = shapeAt(RS_BOX, spot + vec3{0, 0, 22});
  wing.size = {4, 4, 38};
  const int a = put(tower, "a tower"), b = put(wing, "a wing");
  if (!a || !b) return;
  settle(spot);
  auto stick = [&](const char *key, vec3 p, vec3 n, vec3 from) {  // with the tool, as a player does
    T.tool(Editor::DECALS);
    editor.ware[Editor::DECALS] = Decals::find(key), editor.take();
    T.aim(p, from), DecalTest::ready(T);
    check(editor.aims() && dot(editor.hand.out, n) > .99f && len(editor.hand.p - p) < .1f, fmt("%s lies where the cross is: %.2f off", key, len(editor.hand.p - p)));
    const int had = count(ED_DECAL);
    T.tap(K_FIRE), T.tap(K_AIM);
    check(count(ED_DECAL) == had + 1, std::string("and sticks there: ") + key);
  };
  const vec3 end = spot + vec3{-2, 2, 40};  // on the wing, 8 m into the next tile
  stick("poster-ferry", spot + vec3{-4, 3, 0}, {-1, 0, 0}, {-7, 1, 0});
  stick("poster-brass", end, {-1, 0, 0}, {-7, 1, 0});
  check(!lost(), "both have a wall");

  // The two shapes become an object: what sticks to them stays.
  T.tool(Editor::SKATE), T.tap(K_AIM);
  auto shift = [&](vec3 p) { T.aim(p, {-14, 3, 0}), gSeat->in.down[K_MANUAL] = true, T.tap(K_FIRE), gSeat->in.down[K_MANUAL] = false; };
  shift(spot + vec3{-4, 5, -3}), shift(spot + vec3{-2, 3, 20});
  check(editor.some.size() == 2, fmt("two are chosen: %d", (int)editor.some.size()));
  T.tap(K_ENTER), T.tap(K_OK);
  check(count(ED_OBJECT) == 1 && count(ED_STAND) == 1, "it is an object: " + editor.say);
  settle(spot);
  T.tool(Editor::DECALS), T.tap(K_AIM), T.aim(end, {-7, 1, 0});
  check(!lost(), "decals stick to objects as well");
  T.aim(end, {-7, 1, 0});
  check(editor.under.on && editor.under.e.kind == ED_DECAL, "and the cross finds one far out on the wing");
  T.look("mixed-1-wing");
  stick("crack-long", spot + vec3{-2, 1, 34}, {-1, 0, 0}, {-7, 1, 0});
  check(!lost(), "a new one sticks to an object too");

  // One of its parts changes, and all that sticks to it hears of that.
  Edit part;
  for (const Edit &e : gLevel.list)
    if (e.part() && e.size.z > 30) part = e;
  check(part.id, "the wing is a part of it");
  Edit thin = part;
  thin.size.x = 1;
  put(thin, "a thinner wing"), settle(spot);
  check(lost() == 2, fmt("what was on the wing hangs in the air: %d", Editor::lost()));
  workshop.undo(), settle(spot);
  check(!lost(), "and has its wall again");

  // A puddle before the wall, with paint on the ground there.
  vec3 ground = onLand(spot + vec3{-9, 0, 0});
  T.tool(Editor::LAND);
  tabKey(true), T.frames(1);
  const auto all = editor.goods();
  int i = 0;
  while (i < (int)all.size() && all[(size_t)i].name != "Puddle") i++;
  check(i < (int)all.size() && clickOn(T, Tray::GOODS + i), "there are puddles");
  tabKey(false), T.frames(1);
  T.aim(ground, {-9, 8, 0}), T.hold(K_FIRE, 14), T.frames(3), settle(spot);
  check(puddleAt(ground), "a puddle lies there");
  stick("arrow-ahead", ground, {0, 1, 0}, {-5, 5, 0});
  check(!lost(), "paint on wet ground sticks");
  Edit light;
  light.kind = ED_AMBIENT, light.what = AM_LIGHT, light.p = ground + vec3{0, 3, 0}, light.amount = 100, light.radius = 9, light.hue = 1;
  put(light, "a light"), T.frames(3);
  T.aim(spot + vec3{-4, 1.5f, 3}, {-15, 5, -6});
  T.look("mixed-2-puddle");

  // The file, and all of it back to the beginning and forth again.
  const std::string text = gLevel.text();
  Level back;
  check(Level::parse(text, back, why) && back.text() == text, "the file has all of them: " + why);
  while (!gLevel.list.empty()) {
    const size_t had = gLevel.list.size();
    const std::string was = gLevel.text();
    workshop.undo(), T.frames(1);
    if (gLevel.text() == was) break;
    check(gLevel.list.size() <= had + 2, "undoing takes away");
  }
  check(gLevel.list.empty(), fmt("everything can be taken back: %d are left", (int)gLevel.list.size()));
  settle(spot);
  size_t left = 0;
  for (const auto &t : W.tile) left += t->plan.size();
  check(!left, fmt("and no tile remembers anything: %d", (int)left));
}
#endif
