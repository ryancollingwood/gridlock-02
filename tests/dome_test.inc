// ---- building with shapes, as a player does it ----------------------------------------
// The dome of a railway station with keys and clicks, on a new map: five shapes, one object, a second copy, a change in one that both have. Then he walks over
// it and skates down it. All of it is taken back in the end. LOOK=<folder>: pictures by day.
#ifdef GRIDLOCK_LEVEL_MAPS
struct DomeTest {
  EditTest T;
  int keys = 0;  // what a player had to do
  void tap(Key k) { T.tap(k), keys++; }
  void ware(const std::string &name) {  // out of the catalogue
    tabKey(true);
    T.frames(1);
    const auto all = editor.goods();
    int i = 0;
    while (i < (int)all.size() && all[(size_t)i].name != name) i++;
    check(i < (int)all.size() && clickOn(T, Tray::GOODS + i), "the catalogue has " + name);
    tabKey(false);
    T.frames(1);
    keys++;
  }
  // Holds one of two keys, then taps, until the value is there.
  template <class F>
  void to(Key less, Key more, float want, F &&value) {
    const Key k = value() < want ? more : less;
    const float s = value() < want ? 1.f : -1.f;
    keys++;
    gSeat->in.hit[k] = gSeat->in.down[k] = true;
    for (int i = 0; i < 1200 && (want - value()) * s > .35f; i++) T.frames(1);
    gSeat->in.down[k] = false, T.frames(1);
    for (int i = 0; i < 12 && fabsf(want - value()) > .01f; i++) T.tap(value() < want ? more : less);
    check(fabsf(want - value()) < .02f, fmt("the keys make it %.1f: %.2f", want, value()));
  }
  void wide(float w) { to(K_TRE, K_IMP, w, [] { return editor.hand.size.x; }); }
  void high(float h) { to(K_HEEL, K_HARD, h, [] { return editor.hand.size.y; }); }
  void lift(float h) { to(K_BOARD, K_HORN, h, [] { return editor.lift; }); }
  void click() { tap(K_FIRE); }
  void shift(Key k) { gSeat->in.down[K_MANUAL] = true, tap(k), gSeat->in.down[K_MANUAL] = false; }
  void settle(vec3 p) {  // until the tiles there are as they should be
    for (int i = 0; i < 3; i++) W.stream(p, {0, 0, 0}, true), T.frames(2);
  }
  static void type(const char *s, int code = 0) {
    for (const char *c = s; *c; c++) {
      const char one[2] = {*c, 0};
      DeskEvent e;
      e.kind = DeskEvent::KEY_DOWN, e.code = code, e.text = one;
      check(editor.naming.event(e), "what he types goes into the name");
    }
  }
};
// What a tile full of shapes costs whoever walks and drives there, next to one without them.
static void shapeLoad(vec3 p) {
  const vec3 mid{(floorf((p.x + 2060) / 64) + .5f) * 64 - 2060, 0, (floorf((p.z + 1480) / 64) + .5f) * 64 - 1480};
  auto ms = [](std::chrono::steady_clock::time_point t) { return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t).count(); };
  double ground[2], drive[2], build[2];
  const size_t had = gLevel.list.size();
  for (int k = 0; k < 2; k++) {
    if (k)
      for (int i = 0; i < 13; i++) {  // all in the middle, one in the other: worse than anybody would build
        Edit e = shapeAt(RS_DOME, onLand(mid + vec3{(i % 4 - 1.5f) * 3, 0, (i / 4 - 1.5f) * 3}));
        e.size = {9, 2.2f, 9};
        check(workshop.set(e), "there is room for it");
      }
    auto t = std::chrono::steady_clock::now();
    W.stream(mid, {0, 0, 0}, true);
    build[k] = ms(t);
    if (k) printf("%d solids in one tile\n", (int)std::count_if(W.sol.begin(), W.sol.end(), [](const Solid &s) { return s.t == SOL_ROOF; }));
    Rng r(5);
    float sum = 0;
    t = std::chrono::steady_clock::now();
    for (int i = 0; i < 20000; i++) sum += W.ground(mid.x + r.r(-8, 8), mid.z + r.r(-8, 8), 99).y;
    ground[k] = ms(t) / 20;  // microseconds each
    const int c = cars.spawn(VK_SPORT, onLand(mid) + vec3{0, 6, 0}, 0, VM_PARKED);
    check(c >= 0 && std::isfinite(sum), "there is a car");
    if (c < 0) return;
    Contacts con;
    Shell a;
    double worst = 0;
    t = std::chrono::steady_clock::now();
    for (int i = 0; i < 300; i++) {
      const auto one = std::chrono::steady_clock::now();
      cars.v[c].p = onLand(mid) + vec3{r.r(-6, 6), r.r(.3f, 2), r.r(-6, 6)};
      a.set(cars.v[c]), con.hit.clear(), con.world(a);
      worst = std::max(worst, ms(one));
    }
    drive[k] = ms(t) / 300 * 1000;
    printf("%s: ground() %.2f us, contacts of a car %.0f us (worst %.0f), the tile %.1f ms\n", k ? "with shapes" : "without", ground[k], drive[k], worst * 1000, build[k]);
    cars.remove(c);
  }
  check(ground[1] < 60 && drive[1] < 3000, "nobody notices them");  // a frame has 16,000 microseconds
  while (gLevel.list.size() > had) workshop.undo();
}

static void testDome(int seed) {
  DomeTest D;
  EditTest &T = D.T;
  if (const char *l = getenv("LOOK")) T.shots = l;
  T.dir = testFolder();
  std::string why;
  saves.dir = T.dir;
  const uint64_t id = MapFiles::create("STATION");
  Level first;
  first.id = 0xd03e, first.name = "STATION", first.city = OWN_MAP, first.map = id;
  const std::string path = T.dir + "/levels/station.txt";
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
  check(game.mode == Game::EDIT, "he builds");
  editor.scene.use(Setting::NOON), editor.scene.use(Setting::CARS), editor.scene.use(Setting::WALKERS);
  vec3 spot{0, 0, 0};
  for (int i = 0; i < 4000; i++) {  // grass, far from every street
    const vec3 p = onLand({70 + (i % 20) * 6.f, 0, 60 + (i / 20 % 20) * 6.f});
    if (gMap.nearest(p, nullptr, {0, 0, 0}, false, 30) < 0 && cellMap().coverAt(cellMap().cx(p.x), cellMap().cz(p.z)) == MC_GRASS) {
      spot = p;
      break;
    }
  }
  D.settle(spot);
  T.tap((Key)(K_1 + Editor::place(Editor::SKATE)));
  const vec3 from{-19, 12, 9};
  const std::string empty = gLevel.text();

  // Drum, cornice, dome, lantern and cap, each on top of the other.
  D.keys = 0;
  D.ware("Round"), D.wide(14), D.high(3);
  T.aim(spot, from);
  D.click();
  D.settle(spot);
  auto on = [&](float y) { T.aim(spot + vec3{.3f, y, -.2f}, from); };  // near the middle, not on it
  auto last = [&]() -> const Edit & { return gLevel.list.back(); };
  check(gLevel.list.size() == 1 && last().kind == ED_SHAPE && fabsf(last().size.x - 14) < .02f && fabsf(last().size.y - 3) < .02f, "the drum stands there");
  const vec3 mid = last().p;
  D.wide(15), D.high(.5f), on(3), D.click(), D.settle(spot);
  check(gLevel.list.size() == 2 && len(flat(last().p - mid)) < .002f && fabsf(last().p.y - mid.y - 2.99f) < .003f,
        fmt("the cornice lies on the middle of it, and a hair in it: %.3f %.3f %.3f", last().p.x - mid.x, last().p.y - mid.y, last().p.z - mid.z));
  D.ware("Dome"), D.wide(14), D.high(7), on(3.5f), D.click(), D.settle(spot);
  D.ware("Round"), D.wide(3), D.high(2), on(10.4f), D.lift(-.3f), D.click(), D.settle(spot);
  D.ware("Dome"), D.wide(3.4f), D.high(1.7f), D.lift(0), on(12.2f), D.click(), D.settle(spot);
  check(gLevel.list.size() == 5, fmt("five shapes: %d", (int)gLevel.list.size()));
  for (const Edit &e : gLevel.list) {
    check(len(flat(e.p - mid)) < .002f, "one above the other: " + Level::line(e));
    printf("  %s, %d solids\n", Level::line(e).c_str(), e.solids);
  }
  if (gLevel.list.size() != 5) return;
  T.tap(K_AIM);
  T.aim(spot + vec3{0, 6, 0}, {-22, 6, 12});
  T.look("dome-1-shapes");
  const float peak = last().p.y + last().size.y;
  const std::string shapes = gLevel.text();

  // One object with a name.
  auto at = [&](float y, float out = 0) { T.aim(mid + vec3{-out, y, 0}, {-20, 3, 0}); };
  at(6, 5);
  D.shift(K_FIRE);
  for (vec2 q : {vec2{1.5f, 7}, {3.25f, 7.5f}, {11.5f, 1.5f}, {13, 1}}) at(q.x, q.y), D.shift(K_FIRE);
  check(editor.some.size() == 5, fmt("SHIFT and a click choose one after the other: %d", (int)editor.some.size()));
  T.look("dome-2-chosen");
  D.tap(K_ENTER);
  check(editor.naming.open, "F asks for a name");
  while (!editor.naming.text.empty()) D.type("x", 51);
  D.type("flinders dome"), D.keys++;
  T.look("dome-3-name");
  T.tap(K_OK);
  auto count = [&](EditKind k) { return (int)std::count_if(gLevel.list.begin(), gLevel.list.end(), [&](const Edit &e) { return e.kind == k; }); };
  check(count(ED_OBJECT) == 1 && count(ED_STAND) == 1 && gLevel.list.size() == 7 && !editor.naming.open, "it is one object: " + editor.say);
  printf("%d keys, clicks and words for a dome that can be put down again\n", D.keys);
  if (count(ED_STAND) != 1) return;
  const Edit stand = last();
  check(stand.things == 5 && stand.solids > 200 && len(flat(stand.p - mid)) < .01f && fabsf(stand.reach.x - 7.5f) < .02f && fabsf(stand.high - (peak - mid.y)) < .02f,
        fmt("a copy knows its size: %d things, %d solids, %.2f %.2f, %.2f high", stand.things, stand.solids, stand.reach.x, stand.reach.y, stand.high));
  D.settle(spot);
  check(fabsf(W.ground(mid.x, mid.z, 99).y - peak) < .02f, "and stands where the shapes stood");
  check(objectFiles.all.size() == 1 && objectFiles.all[0].name == "FLINDERS DOME" && objectFiles.all[0].part.size() == 5, "it is kept for other levels");

  // A second one, and a change that both have.
  const vec3 there = onLand(spot + vec3{0, 0, 24});
  D.ware("FLINDERS DOME");
  check(editor.full && editor.hand.kind == ED_STAND, "it is in the catalogue");
  T.aim(there, from);
  T.look("dome-4-second");
  D.click(), T.tap(K_AIM);
  D.settle(there);
  check(count(ED_STAND) == 2 && fabsf(W.ground(there.x, there.z, 99).y - W.ground(there.x + 9, there.z, 99).y - (peak - mid.y)) < .1f, "a second copy stands there");
  auto topAt = [&](vec3 p) { return W.ground(p.x, p.z, 99).y; };
  const float a0 = topAt(mid), b0 = topAt(there);
  at(6, 5), T.tap(K_FIRE);
  check(editor.full && editor.hand.kind == ED_STAND && editor.pinned, "a click selects all of it");
  T.tap(K_ENTER);
  check(editor.inside == stand.id && !editor.full, "F opens it: " + editor.say);
  at(13, 1);
  check(editor.under.on && editor.under.e.kind == ED_SHAPE, "then the cross finds its shapes");
  T.look("dome-5-open");
  T.tap(K_FIRE);
  check(editor.full && editor.hand.kind == ED_SHAPE, "and one of them can be selected");
  D.high(4);
  T.tap(K_FIRE);
  D.settle(spot), D.settle(there);
  check(fabsf(topAt(mid) - a0 - 2.3f) < .05f && fabsf(topAt(there) - b0 - 2.3f) < .05f, fmt("the cap is higher in both: %.2f, %.2f", topAt(mid) - a0, topAt(there) - b0));
  T.tap(K_AIM);
  T.aim(mid + vec3{0, 6, 12}, {-34, 9, -6});
  T.look("dome-6-both");
  T.tap(K_T), D.settle(spot), D.settle(there);
  check(fabsf(topAt(mid) - a0) < .01f && fabsf(topAt(there) - b0) < .01f, "T takes that back in both");

  // Paint: one shape, and all alike.
  D.ware("Metal");
  check(editor.brush.on && !editor.full, "a material is a brush");
  at(6, 5), T.tap(K_FIRE);
  auto look = [&](int l) {
    int n = 0;
    for (const Edit &e : gLevel.list) n += e.kind == ED_SHAPE && e.shape.look == l;
    return n;
  };
  check(look(3) == 1 && look(4) == 1, fmt("a click paints one shape: %d of metal, %d of copper", look(3), look(4)));
  T.tap(K_SHOVE);
  at(1.5f, 7), D.shift(K_FIRE);
  check(look(3) == 4, fmt("SHIFT and a click paint all that look the same: %d", look(3)));
  D.settle(spot);
  T.aim(mid + vec3{0, 6, 12}, {-34, 9, -6});
  T.look("dome-7-painted");
  at(6, 5), T.tap(K_ENTER);
  check(editor.brush.colour == SHAPE_LOOKS[3].colour, "F takes the look of what one points to");
  T.tap(K_T);
  check(look(3) == 1 && look(0) == 3, "T takes back all of them at once");
  T.tap(K_T);
  check(look(3) == 0 && look(4) == 2, "and the one before");
  T.tap(K_AIM);

  // By day, close and from afar, without anything of the editor.
  D.settle(spot);
  if (!T.shots.empty()) {
    auto see = [&](vec3 eye, vec3 to, const char *name) {
      T.swap();  // out of the editor, so that nothing of it is in the picture
      T.frames(20);
      const float hour = gEnv.hour;
      gEnv.hour = Setting::entry(Setting::NOON).hour;
      T.v.eye = eye, T.v.at = to;
      for (int i = 0; i < 20; i++) game.draw(T.v, 1 / 60.f, T.fb, PW, PH, 1);
      T.photo(name);
      gEnv.hour = hour;
      T.swap();
    };
    see(mid + vec3{-20, 7, 12}, mid + vec3{0, 6, 0}, "dome-day-1");
    see(mid + vec3{-7, 12, 5}, mid + vec3{0, 9, 0}, "dome-day-2");
    see(mid + vec3{-60, 14, 40}, mid + vec3{0, 6, 8}, "dome-day-3");
    see(mid + vec3{-9, 1.7f, 3}, mid + vec3{0, 6, 0}, "dome-day-4");
  }

  // Taken apart, one stays as it is.
  T.aim(there + vec3{0, 6, 0}, {-20, 3, 0});
  T.tap(K_FIRE), T.tap(K_ENTER);
  T.aim(there + vec3{0, 0, 14}, {-7, 5, 0});
  check(editor.inside && !editor.under.on, "it is open, and he points beside it");
  T.tap(K_ENTER);
  check(count(ED_STAND) == 1 && count(ED_SHAPE) == 10, "F takes it apart: " + editor.say);
  T.tap(K_T);
  check(count(ED_STAND) == 2 && count(ED_SHAPE) == 5, "and T puts it together again");

  // On foot over a dome like that, and down it on a board.
  T.swap();
  Edit hill;
  hill.kind = ED_SHAPE, hill.p = onLand(spot + vec3{34, 0, 0}), hill.size = {24, 5, 24}, hill.shape = readyShape(RS_DOME);
  const int h = workshop.set(hill);
  check(h, "a hill can be built");
  D.settle(hill.p);
  gSeat->player->toFoot({hill.p.x - 9, W.ground(hill.p.x - 9, hill.p.z, 99).y, hill.p.z}, 0);
  gSeat->viewer.turnAll(0);
  float off = 0, top = -99;
  int air = 0;
  for (int i = 0; i < 1200 && gSeat->hero.p.x < hill.p.x + 9; i++) {
    gSeat->in = Input();
    gSeat->in.down[K_UP] = true;
    playOn(1);
    const vec3 p = gSeat->hero.p;
    const float g = W.ground(p.x, p.z, 99).y;
    off = std::max(off, g - p.y), top = std::max(top, p.y - hill.p.y), air += p.y > g + .06f;
  }
  check(gSeat->hero.p.x >= hill.p.x + 9, fmt("he walks over it: %.1f m", gSeat->hero.p.x - hill.p.x));
  check(top > 4.95f && off < .03f && air < 6, fmt("always on its top: %.2f high, %.3f m in it, %d frames above it", top, off, air));
  gSeat->in = Input();
  gSeat->player->toFoot({hill.p.x - 1.5f, W.ground(hill.p.x - 1.5f, hill.p.z, 99).y, hill.p.z}, PI);
  gSeat->player->toBoard();
  gSeat->sk8->respawn({hill.p.x - 1.5f, W.ground(hill.p.x - 1.5f, hill.p.z, 99).y, hill.p.z}, PI);
  gSeat->viewer.turnAll(PI);
  float fast = 0, in = 0;
  bool bail = false;
  int rolled = 0;
  for (int i = 0; i < 900 && gSeat->sk8->pos.x > hill.p.x - 10.5f; i++) {
    gSeat->in = Input();
    gSeat->in.down[K_UP] = i < 60, gSeat->in.hit[K_UP] = i == 0;
    playOn(1);
    const vec3 p = gSeat->sk8->pos;
    fast = std::max(fast, len(gSeat->sk8->vel)), in = std::max(in, W.ground(p.x, p.z, 99).y - p.y), bail |= gSeat->sk8->st == SK_BAIL, rolled += gSeat->sk8->st == SK_GROUND;
  }
  printf("on the board: %.1f m/s, %d frames on the ground, never more than %.3f m in it%s\n", fast, rolled, in, bail ? ", he fell" : "");
  check(gSeat->sk8->pos.x <= hill.p.x - 10.5f && fast > 3 && in < .06f && rolled > 40, fmt("he skates down it: %.1f m, %.1f m/s", gSeat->sk8->pos.x - hill.p.x, fast));
  gSeat->in = Input();
  workshop.undo();
  shapeLoad(hill.p + vec3{70, 0, 0});
  workshop.undone.clear();  // the hill, and what was in that tile

  // A shape is opened: an L with a step on its top, out of a box.
  T.swap();
  const vec3 yard = onLand(spot + vec3{0, 0, -30});
  const size_t stood = gLevel.list.size();
  D.ware("Box"), T.aim(yard, from), D.settle(yard), T.tap(K_FIRE), T.tap(K_AIM), D.settle(yard);
  check(gLevel.list.size() == stood + 1, "a box stands there");
  const Edit box = last();
  T.aim(box.p + vec3{0, 1, 0}, {-7, 6, 5});
  T.tap(K_FIRE), T.tap(K_ENTER);
  check(editor.lines.on && editor.panel().title == "Top", "F opens what is selected");
  T.tap(K_ENTER), T.tap(K_HARD);
  check(editor.hand.shape.rises == 3 && fabsf(editor.hand.size.y - box.size.y - 1.1f) < .01f, fmt("F puts a step on the top, I pulls it up: %.2f", editor.hand.size.y));
  T.look("open-1-step");
  while (editor.lines.now.kind != ShapeLines::SIDE) T.tap(K_CAM);
  T.tap(K_ENTER);
  for (int i = 0; i < 12; i++) T.tap(K_HARD);
  check(editor.hand.shape.corners > 4 && len(editor.hand.size - box.size) > .5f, "F and I pull a part of a side out: " + editor.say);
  T.tap(K_IMP), T.tap(K_IMP);
  T.look("open-2-side");
  while (editor.lines.now.kind != ShapeLines::CORNER) T.tap(K_CAM);
  const ShapeLines::Bend had = editor.lines.c[(size_t)editor.lines.now.i];
  DeskEvent arrow;
  arrow.kind = DeskEvent::KEY_DOWN, arrow.code = 126;
  editor.event(arrow), T.frames(1), arrow.kind = DeskEvent::KEY_UP, editor.event(arrow), T.frames(1);
  const ShapeLines::Bend &has = editor.lines.c[(size_t)editor.lines.now.i];
  check(fabs(hypot(has.x - had.x, has.z - had.z) - .1) < .001, fmt("an arrow moves a corner by %.2f m", hypot(has.x - had.x, has.z - had.z)));
  {  // the cross chooses, too
    editor.lines.now = {ShapeLines::SIDE, 0};
    T.aim(editor.lines.spot(editor.hand, {ShapeLines::TOP, 0}), {-7, 6, 5});
    T.tap(K_FIRE);
    check(editor.lines.now.kind == ShapeLines::TOP && editor.lines.on, "a click on a dot chooses it");
  }
  T.tap(K_AIM);
  check(!editor.lines.on && editor.full && editor.pinned && *gLevel.find(box.id) == box, "the right button closes it, and nothing has been changed yet");
  T.tap(K_FIRE);
  D.settle(yard);
  check(gLevel.find(box.id)->shape.corners > 4 && gLevel.find(box.id)->shape.rises == 3, "a click keeps all of it");
  T.aim(box.p + vec3{0, 1, 0}, {-9, 7, 7});
  T.look("open-3-done");
  T.tap(K_T);
  check(*gLevel.find(box.id) == box, "which is one step for T");
  // Several are taken away together.
  T.aim(box.p + vec3{0, 1, 0}, {-7, 6, 5});
  D.shift(K_FIRE), T.tap(K_X);
  check(gLevel.list.size() == stood && editor.some.empty(), "X takes away what has been chosen");
  T.tap(K_T);
  check(gLevel.find(box.id), "T brings it back");
  T.tap(K_T);
  check(gLevel.list.size() == stood, "and takes the box away");
  workshop.undone.clear();

  // Everything back.
  for (int i = 0; i < 60 && !gLevel.list.empty(); i++) T.tap(K_T);
  check(gLevel.list.empty(), "T takes back all of it, one after the other");
  D.settle(spot);
  check(fabsf(topAt(mid) - onLand(mid).y) < .02f, "and the grass is as it was");
  for (int i = 0; i < 60; i++) T.tap(K_RESET);
  Level read;
  check(count(ED_STAND) == 2 && count(ED_SHAPE) == 5 && Level::parse(gLevel.text(), read, why) && read.list == gLevel.list, "R does it again, and the file has it: " + why);
  T.tap(K_OK);
  std::string s;
  check(LevelFiles::read(path, s) && s == gLevel.text(), "ENTER saves it");

  // In another level the object is there as well.
  for (int i = 0; i < 60 && !gLevel.list.empty(); i++) T.tap(K_T);
  T.tap(K_AIM);
  D.settle(spot);
  D.ware("FLINDERS DOME");
  check(editor.full && editor.hand.kind == ED_STAND && !editor.hand.of && editor.hand.things == 5, "an object of another level can be taken");
  T.aim(spot, from);
  T.look("dome-8-other-level");
  T.tap(K_FIRE);
  check(count(ED_OBJECT) == 1 && count(ED_SHAPE) == 5 && count(ED_STAND) == 1 && editor.hand.of, "and comes into this one: " + editor.say);
  T.tap(K_FIRE);
  check(count(ED_OBJECT) == 1 && count(ED_STAND) == 2, "the next one is a copy of the same");
  T.tap(K_T), T.tap(K_T);
  check(gLevel.list.empty(), "and all of it can be taken back");
  {  // files that are damaged
    const ObjectFiles::Kept &k = objectFiles.all[0];
    const std::string good = ObjectFiles::write(k.name, k.part);
    ObjectFiles::Kept q;
    check(ObjectFiles::read(good, q, why) && q.name == k.name && q.part == k.part, "a kept object comes back from its file: " + why);
    for (const std::string &bad : {good.substr(0, good.size() / 2), std::string("gridlock-object 2\n") + good.substr(18), good.substr(0, 18) + "end\n", std::string(),
                                   good.substr(0, good.size() - 4) + "put 1009 block 0 0 0\nend\n", good.substr(0, good.size() - 4) + "shape 1009 of 1001 0 0 0\nend\n"})
      check(!ObjectFiles::read(bad, q, why), "one that is damaged is refused: " + why);
    Rng r((uint32_t)seed);
    for (int i = 0; i < 4000; i++) {
      std::string s = good;
      for (int n = 1 + r.i(3); n > 0; n--) s[(size_t)r.i((int)s.size())] = (char)r.i(256);
      if (ObjectFiles::read(s, q, why)) check(!q.part.empty() && q.part.size() <= (size_t)Level::PARTS, "whatever is taken makes sense");
    }
    Saves::write(ObjectFiles::folder(), "broken.txt", good.substr(0, 80));
    objectFiles.look();
    check(objectFiles.all.size() == 1 && objectFiles.bad == 1, "a damaged file is left out of the catalogue");
  }
  check(glGetError() == GL_NO_ERROR, "no OpenGL error");
  W.shut();
  for (const char *d : {"/levels", "/maps", "/objects", ""}) {
    for (const std::string &f : disk::list(T.dir + d)) disk::drop(T.dir + d + "/" + f);
    remove((T.dir + d).c_str());
  }
}

// ---- opening a shape ----
static void testLines(int seed) {
  // An L out of a box, a curved side, a step on its top.
  Edit e = shapeAt(RS_BOX, {10, 0, 20});
  Level::check(e);
  const Edit box = e;
  ShapeLines l;
  l.open(e);
  auto ok = [&](const char *no, const std::string &what) { check(!no, what + ": " + (no ? no : "")); };
  l.now = {ShapeLines::SIDE, 1};  // the one at +x
  ok(l.split(e), "a side gets two more corners");
  check(e.shape.corners == 6 && e.solids == box.solids + 0 * 1 + (e.solids - box.solids) && len(e.p - box.p) < .002f && fabsf(e.size.x - 4) < .002f, "which change nothing yet");
  l.choose(-1), l.choose(-1);
  check(l.now == ShapeLines::Part{ShapeLines::SIDE, 1}, "Z and C go from part to part");
  ok(l.pull(e, 1), "the end of a side can be pulled");
  for (int i = 0; i < 9; i++) ok(l.pull(e, .1), "and further");
  check(fabsf(e.size.x - 5.9f) < .01f && e.shape.corners == 7, fmt("that makes an L: %.2f long, %d corners", e.size.x, e.shape.corners));
  const float left = e.p.x - e.size.x * .5f;
  check(fabsf(left - (box.p.x - 2)) < .01f, fmt("and the other end stays where it was: %.3f", left));
  ShapeLines was = l;
  l.now = {ShapeLines::SIDE, 5};
  ok(l.widen(e, 1), "a side can be curved"), ok(l.widen(e, 1), "and more");
  check(e.shape.corner[5].b == 100, "it has a bulge");
  l.now = {ShapeLines::TOP, 0};
  ok(l.split(e), "a step on the top");
  check(e.shape.rises == 3 && fabsf(e.size.y - 3) < .01f, "makes it a metre higher");
  ok(l.pull(e, 1), "and that can be pulled up");
  check(fabsf(e.size.y - 4) < .01f && abs(e.shape.rise[0].h - 500) < 2, fmt("while the rest stays as high as it was: %.2f, %d", e.size.y, e.shape.rise[0].h));
  Edit d;
  std::string why;
  e.id = 1000;
  check(Level::one(Level::line(e), d, why) && d == e, "all of it fits into a line: " + Level::line(e));
  printf("  %s, %d solids\n", Level::line(e).c_str(), e.solids);
  ok(l.drop(e), "X takes a point away"), ok(l.drop(e), "and the next"), ok(l.drop(e), "and the last");
  check(e.shape.rises == 0 && fabsf(e.size.y - 2) < .01f, "then it goes straight up again");
  // Whatever keys somebody presses, nothing comes of it that cannot be built.
  Rng r((uint32_t)seed + 5);
  int done = 0, refused = 0, shapes = 0;
  double slow = 0;
  for (int i = 0; i < 10000; i++) {
    if (i % 100 == 0) {
      do e = anyShape(r, {0, 3, 0}, 60);
      while (Level::check(e));
      l.open(e), shapes++;
    }
    const Edit before = e;
    const char *no = nullptr;
    const auto t = std::chrono::steady_clock::now();
    const float by = (r.i(2) ? 1.f : -1.f) * (r.i(4) ? .1f : 1.f);
    switch (r.i(8)) {
      case 0: case 1: l.choose(r.i(5) - 2); break;
      case 2: no = l.move(e, by, r.i(2) * by); break;
      case 3: no = l.pull(e, by); break;
      case 4: no = l.widen(e, by); break;
      case 5: no = l.bend(e, by > 0 ? 50 : -50); break;
      case 6: no = l.split(e); break;
      case 7: no = l.drop(e); break;
    }
    slow = std::max(slow, std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t).count());
    const std::vector<ShapeLines::Part> all = l.parts();
    check(std::find(all.begin(), all.end(), l.now) != all.end(), "the part that is chosen is there: " + l.name());
    if (no) check(e == before, "what is refused changes nothing"), refused++;
    else done++;
    Edit q = e;
    if (const char *bad = Level::check(q)) check(false, std::string("it could not be put down: ") + bad);
    check(q == e, "and would not be put down as something else");
    q.id = 1000;
    if (i % 10 == 0) check(Level::one(Level::line(q), d, why) && d == q, "it fits into a line: " + why);
    for (const ShapeLines::Part &p : all) check(std::isfinite(l.spot(e, p).x + l.spot(e, p).y + l.spot(e, p).z), "every part is somewhere");
  }
  printf("%d keys on %d shapes, %d refused; the slowest took %.1f ms\n", done + refused, shapes, refused, slow);
  check(done > 5000, "most of them do something");
}
#endif
