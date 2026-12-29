// ---- shaping a map with the keys of a player --------------------------------------
#ifdef GRIDLOCK_LEVEL_MAPS
// F12: the text says where the camera is, and the picture is a PNG that has every point of what was seen.
static void testPostcard(EditTest &T) {
  const int w = 41, h = 23;  // no multiple of anything
  auto shot = [](int W_, int H_) {
    std::vector<uint8_t> px((size_t)W_ * H_ * 4);
    for (size_t i = 0; i < px.size(); i++) px[i] = (uint8_t)(i * 7 + i / 90);
    return px;
  };
  const std::vector<uint8_t> px = shot(w, h);
  std::string path, again, file;
  const std::string s = Postcard::make(T.v, "building", px, w, h, path), t = Postcard::make(T.v, "playing", shot(4000, 30), 4000, 30, again);
  printf("%s", s.c_str());
  const bool absolute = !path.empty() && (path[0] == '/' || (path.size() >= 3 && isalpha((unsigned char)path[0]) && path[1] == ':' && path[2] == '/'));
  check(absolute && path != again && s.find("Screenshot: " + path + "\n") != std::string::npos, "the text has the whole path: " + path);
  check(s.find("Camera: " + Postcard::at(T.v.eye)) != std::string::npos && s.find(MapFiles::name(77)) != std::string::npos, "and the camera and the map");
  Spot back;  // what `harness spot` makes of it
  back.text = s;
  vec3 eye;
  check(back.at("Camera", eye) && len(eye - T.v.eye) < .02f && back.file("Map") == MapFiles::folder() + "/" + MapFiles::name(77) && back.file("Level") == levelFiles.path,
        "and it can be read again");
  auto num = [&](size_t i) {
    uint32_t v = 0;
    for (int k = 0; k < 4; k++) v = v << 8 | (uint8_t)file[i + k];
    return v;
  };
  check(readFile(again, 1 << 24, file) && num(16) == 1333 && num(20) == 10, "a wide picture is made smaller");
  if (!readFile(path, 1 << 24, file) || file.size() < 60) return check(false, "the picture is there");
  const size_t n = num(33);  // of the packed data, after the 8 bytes of every PNG and the 25 of its head
  check(!file.compare(0, 8, "\x89PNG\r\n\x1a\n") && num(16) == (uint32_t)w && num(20) == (uint32_t)h, "it is a PNG of that size");
  if (file.size() != 33 + 12 + n + 12) return check(false, "of nothing but the picture");
  check(num(41 + n) == crc32((const uint8_t *)file.data() + 37, n + 4), "with the right sum");
  const Inflate in((const uint8_t *)file.data() + 43, n - 6, (size_t)h * (w * 3 + 1));
  int wrong = 0;
  for (int y = 0; y < h && in.ok; y++)
    for (int x = 0, left[3] = {}; x < w; x++)
      for (int c = 0; c < 3; c++) {
        left[c] = (left[c] + in.out[(size_t)y * (w * 3 + 1) + 1 + x * 3 + c]) & 255;
        wrong += left[c] != px[((size_t)(h - 1 - y) * w + x) * 4 + c];
      }
  check(in.ok && !wrong, fmt("it unpacks, and %d colours are wrong", wrong));
}
// LOOK=<folder>: pictures.
static void testShapeKeys(int seed) {
  EditTest T;
  if (const char *l = getenv("LOOK")) T.shots = l;
  T.dir = testFolder();
  std::string why;
  Level first;
  first.id = 0x5a9e, first.name = "TEST TOWN", first.city = OWN_MAP, first.map = 77;
  check(Saves::write(T.dir + "/maps", MapFiles::name(77), MapFile::write(freshMap(77, "TEST TOWN", 512))), "there is a map");
  const std::string path = T.dir + "/levels/town.txt";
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
  T.swap();
  check(game.mode == Game::EDIT, "he builds");
  MapTool &k = editor.map;
  const CellMap &m = cellMap();
  auto seven = [] {  // 7 is no Key: see Editor::event
    DeskEvent e;
    e.kind = DeskEvent::KEY_DOWN, e.code = 26;
    check(editor.event(e), "7 is for the editor");
  };
  auto tool = [&](const char *name) {
    for (int g = Editor::LAND; g <= Editor::BLOCKS && strcmp(k.now().name, name); g++) {
      g == Editor::BLOCKS ? seven() : T.tap(g == Editor::LAND ? K_5 : K_6);
      for (size_t i = 0; i < Editor::shelf(g).size() && strcmp(k.now().name, name); i++) T.tap(K_CAM);
    }
    check(!strcmp(k.now().name, name), std::string("there is a tool called ") + name);
  };
  float patience = 60;  // seconds
  auto settle = [&] {  // a change waits until no worker reads the map, and on a busy computer that takes more pictures than usual
    const auto from = std::chrono::steady_clock::now();
    while (!mapRoom.todo.empty()) {
      if (std::chrono::duration<float>(std::chrono::steady_clock::now() - from).count() > patience) {
        check(false, fmt("the change of the map is done within %.0f s", patience));
        patience = 1;  // it will not get better
        return;
      }
      T.frames(1);
      if (!mapRoom.todo.empty()) std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
    T.frames(3);
  };
  auto ground = [&](vec3 p) { return vec3{p.x, m.land(p.x, p.z), p.z}; };
  // An open place: grass, nothing within thirty metres of it.
  auto open = [&](vec3 from) {
    for (int i = 0; i < 4000; i++) {
      const vec3 p = from + turned(vec3{1, 0, 0}, i * 2.4f) * (sqrtf((float)i) * 3);
      bool ok = true;
      for (int a = -30; a <= 30 && ok; a += 5)
        for (int b = -30; b <= 30 && ok; b += 5) ok = m.cover(p.x + a, p.z + b) == MC_GRASS && !m.outsideAt(m.cx(p.x + a), m.cz(p.z + b));
      if (ok) return ground(p);
    }
    check(false, "there is an open place");
    return from;
  };
  T.tap(K_5);
  check(editor.mapping() && !editor.full, "5 is about the land");
  T.tap(K_AIM);
  check(!editor.mapping() && !editor.full, "the right button leads back to an empty hand");
  testScene(T, true);
  T.tap(K_5);
  size_t all = 0;
  for (int g = Editor::LAND; g <= Editor::BLOCKS; g++) all += Editor::shelf(g).size();
  tabKey(true);
  for (int g = Editor::LAND; g <= Editor::BLOCKS; g++) {
    if (g != editor.group) check(clickOn(T, Tray::TOOL + g) && editor.group == g, "the rail leads to it");
    check(testGoods(T) == (int)Editor::shelf(g).size(), "all of it can be clicked");
    T.photo(fmt("tab-map-%d", g).c_str());
  }
  tabKey(false);
  std::fill(editor.ware, editor.ware + Editor::TOOLS, 0);
  T.tap(K_5);
  check(all == MapTool::tools().size(), "every tool for the map is on one of three shelves");
  const std::vector<float> y0 = m.y;
  const std::vector<uint8_t> f0 = m.flag;
  const vec3 spot = open(gSeat->hero.p);

  tool("Raise");
  T.aim(spot, {-30, 24, 0});
  T.hold(K_FIRE, 60);
  settle();
  const float up = m.land(spot.x, spot.z) - spot.y;
  check(up > 1 && up < 6, fmt("the land rises while he holds the button (%.1f m)", up));
  check(mapRoom.done[0].size() == 1, fmt("one pull is one step to take back, not %d", (int)mapRoom.done[0].size()));
  T.look("map-1-hill");
  // Something is put on the hill, and the hill grows with it.
  T.tap(K_1);
  T.aim(ground(spot));
  T.tap(K_FIRE);
  check(gLevel.list.size() == 1, "a ramp stands on it");
  const int id = gLevel.list.empty() ? 0 : gLevel.list[0].id;
  auto high = [&] { return gLevel.find(id) ? gLevel.find(id)->p.y - m.land(gLevel.find(id)->p.x, gLevel.find(id)->p.z) : 99; };
  const float stood = high();
  T.tap(K_AIM);
  T.tap(K_5);
  T.aim(ground(spot + vec3{8, 0, 0}), {-30, 24, 0});
  T.hold(K_FIRE, 40);
  settle();
  check(fabsf(high() - stood) < .12f, fmt("it stands on the ground still (%.2f, it was %.2f)", high(), stood));
  // T takes back what came last, whatever that was.
  T.tap(K_T), settle();
  check(gLevel.list.size() == 1 && mapRoom.done[0].size() == 1 && fabsf(high() - stood) < .12f, "T: first the second pull");
  T.tap(K_T), settle();
  check(gLevel.list.empty() && mapRoom.done[0].size() == 1, "then the ramp: " + editor.say);
  T.tap(K_T), settle();
  check(mapRoom.done[0].empty() && m.y == y0 && m.flag == f0, "then the first pull, and the land is as it was");
  T.tap(K_RESET), settle();
  T.tap(K_RESET), settle();
  check(gLevel.list.size() == 1 && fabsf(high() - stood) < .12f, "R does the hill again, and the ramp: " + editor.say);
  T.tap(K_X), settle();
  T.tap(K_T), settle();
  T.tap(K_T), settle();
  check(gLevel.list.empty() && m.y == y0, "and all of it is gone again");

  // The height: shown, locked with SPACE, changed with G and H.
  auto shown = [&] {
    for (const PanelRow &q : editor.panel().row)
      if (q.which == PK_LIFT) return q.name + " " + q.value;
    return std::string();
  };
  const float flat_ = m.land(spot.x, spot.z);
  tool("Level");
  T.aim(spot, {-30, 24, 0});
  check(shown() == fmt("Height %.2f m", flat_), "the height under the cross is shown: " + shown());
  T.tap(K_OLLIE);
  check(k.locked && fabsf(k.lock - flat_) < .001f && shown() == fmt("Locked height %.2f m", flat_), "SPACE locks it: " + shown());
  for (int i = 0; i < 12; i++) T.tap(K_HORN);
  T.tap(K_BOARD), T.tap(K_BOARD);
  const float want = k.lock;
  check(fabsf(want - flat_ - 1) < .11f && fabsf(want * 10 - roundf(want * 10)) < .01f, fmt("H and G go by tenths of a metre: %.2f, it was %.2f", want, flat_));
  const vec3 beside = ground(spot + vec3{12, 0, 0});
  T.aim(beside, {-30, 24, 0});
  check(k.lock == want && k.gap(beside).find("below") != std::string::npos, "the mouse does not change it: " + k.gap(beside));
  T.look("map-2-locked");
  for (const vec3 p : {spot, beside}) {
    T.aim(ground(p), {-30, 24, 0});
    T.hold(K_FIRE, 150), settle();
    check(fabsf(m.land(p.x, p.z) - want) < .06f, fmt("Level makes it %.2f high, locked at %.2f", m.land(p.x, p.z), want));
  }
  check(k.gap(ground(spot)) == "At the locked height", "and says so: " + k.gap(ground(spot)));
  tool("Raise");
  T.aim(ground(spot), {-30, 24, 0});
  check(k.toLock() && k.lock == want, "another brush keeps the lock");
  T.tap(K_FIRE), settle();
  check(editor.say.find("The ground is as high") == 0 && fabsf(m.land(spot.x, spot.z) - want) < .06f, "Raise does nothing there, and says why: " + editor.say);
  for (int i = 0; i < 10; i++) T.tap(K_HORN);
  const float top = k.lock;
  T.hold(K_FIRE, 150), settle();
  check(fabsf(m.land(spot.x, spot.z) - top) < .06f, fmt("Raise stops at %.2f, locked at %.2f", m.land(spot.x, spot.z), top));
  tool("Dig");
  T.aim(ground(spot), {-30, 24, 0});
  for (int i = 0; i < 25; i++) T.tap(K_BOARD);
  const float low = k.lock;
  T.hold(K_FIRE, 200), settle();
  check(fabsf(m.land(spot.x, spot.z) - low) < .06f, fmt("Dig stops at %.2f, locked at %.2f", m.land(spot.x, spot.z), low));
  tool("Smooth");
  T.tap(K_OLLIE);
  check(k.locked && editor.say.find("Level, Raise and Dig") == 0, "SPACE explains itself with another brush: " + editor.say);
  tool("Raise");
  T.tap(K_OLLIE);
  check(!k.locked && shown().find("Height") == 0, "SPACE lets go of it");
  T.aim(ground(spot), {-30, 24, 0});
  T.hold(K_FIRE, 60), settle();
  check(m.land(spot.x, spot.z) > low + 1, "then there is no limit");
  for (int i = 0; i < 20 && m.y != y0; i++) T.tap(K_T), settle();
  check(m.y == y0, "T takes all of it back");

  tool("Water");
  T.aim(spot, {-30, 24, 0});
  T.hold(K_FIRE, 20), settle();
  check(m.water(spot.x, spot.z) > -100, "a pond");
  // Its surface has to be in the tile, near and far: what belongs to the whole map is not built again.
  int seen = 0;
  for (const auto &t : W.tile) {
    if (t->kind != TK_MEL || spot.x < t->x0 || spot.x >= t->x1 || spot.z < t->z0 || spot.z >= t->z1) continue;
    for (int far = 0; far < 2; far++) {
      Kit q;
      far ? buildFar(*t, q) : buildNear(*t, q);
      seen += std::any_of(q.mesh.v.begin(), q.mesh.v.end(), [&](const Vtx &o) { return o.m[0] == M_RIVER && fabsf(o.p.y - m.water(spot.x, spot.z)) < .05f; });
    }
  }
  check(seen == 2, "and one sees water in it at once");
  T.look("map-2-pond");
  T.tap(K_T), settle();

  // A street from the middle of one that is there out into the open, a lane off it, houses along both, a path.
  auto click = [&](vec3 p) {
    T.aim(ground(p), {-24, 30, 0});
    T.tap(K_FIRE);
  };
  const size_t roads = m.road.size();
  int built = 0;
  vec3 a, b;
  tool("Street");
  for (const MapRoad &r : std::vector<MapRoad>(m.road)) {
    const vec3 q = lerp(r.p[r.p.size() / 2 - 1], r.p[r.p.size() / 2], .5f), d = norm(flat(r.p.back() - r.p[0])), n{-d.z, 0, d.x};
    for (float s : {1.f, -1.f}) {
      if (built) break;
      a = q, b = q + n * (s * 110);
      if (fabsf(b.x) > 215 || fabsf(b.z) > 215) continue;
      click(a), click(b);
      T.look("map-3-drawing");
      T.tap(K_ENTER), settle();
      built = m.road.size() > roads;
      if (!built) printf("no street there: %s\n", editor.say.c_str());
      if (!built) T.tap(K_X);
    }
  }
  check(built && k.p.empty(), "F builds the street");
  const int street = m.road.back().id;
  T.aim(ground(lerp(a, b, .6f)), {-50, 45, 10});
  T.look("map-4-street");
  tool("Old town");
  const vec3 side = lerp(a, b, .5f) + norm(vec3{-(b - a).z, 0, (b - a).x}) * 16.f;
  T.tap(K_SHOVE);
  T.aim(ground(side), {-30, 40, 0});
  T.frames(3);
  T.look("map-5-block");
  T.tap(K_FIRE), settle();
  check(m.house.size() > 3, fmt("%d houses stand in the block (%s)", (int)m.house.size(), editor.say.c_str()));
  T.aim(ground(lerp(a, b, .6f)), {-60, 40, 20});
  T.look("map-6-houses");
  T.aim(ground(lerp(a, b, .8f)), norm(b - a) * 22 + vec3{0, 2.2f, 0});
  T.look("map-7-in-the-street");
  T.aim(ground(b), norm(a - b) * 26 + vec3{0, 12, 0});
  T.look("map-8-dead-end");
  T.aim(ground(side), {-30, 40, 0});
  T.tap(K_X), settle();
  check(m.house.empty(), "X takes the houses of the block away");
  T.tap(K_T), settle();
  check(m.house.size() > 3, "T brings them back");
  // It is kept.
  T.tap(K_OK);
  CellMap there;
  check(!mapRoom.dirty && !workshop.dirty && MapFiles::open(T.dir + "/maps", 77, there, why) && MapFile::write(there) == MapFile::write(m), "ENTER writes the map to its file " + why);
  tool("Street");
  T.aim(ground(lerp(a, b, .5f)), {-24, 30, 0});
  T.tap(K_X), settle();
  check(CellMap::find(m.road, street) < 0, "X takes the street away: " + editor.say);
  T.tap(K_X), settle();
  check(m.road.size() >= roads - 1, "and not more than that");
  for (int i = 0; i < 60 && !mapRoom.done[0].empty(); i++) T.tap(K_T), settle();
  check(m.y == y0 && m.flag == f0 && m.road.size() == roads && m.house.empty(), "everything can be taken back");
  // Back in the street of a map that has changed.
  T.aim(spot);
  T.swap();
  check(game.mode == Game::PLAY, "he plays again");
  T.frames(120);
  // Somebody rubs out a street while people far away are in the picture. It still has the numbers of the walks as they were.
  const int walks = (int)life.net.link.size();
  for (auto &f : game.shown.far) f = FarS(), f.link = (int16_t)(walks - 1), f.look = 0;
  MapStep rub;
  rub.what = MapStep::RUB_ROAD, rub.id = m.road.back().id;
  check(ReshapeTest::now(rub) && (int)life.net.link.size() < walks, "there are fewer walks without a street");
  game.draw(T.v, 1 / 60.f, T.fb, PW, PH, 1);
  rub = MapStep(), rub.what = MapStep::BACK;
  check(ReshapeTest::now(rub) && (int)life.net.link.size() == walks, "and as many as before when it is back");
  T.frames(2);
  // A stroke waits for the workers, and meanwhile he puts something there. That came last, so it goes first.
  for (int late = 0; late < 2; late++) {  // late: the stroke still waits when he takes the thing back
    const size_t before = mapRoom.done[0].size();
    Stroke pull;
    pull.p = pull.q = ground(spot), pull.R = 6, pull.amount = 1;
    MapStep s;
    s.id = 9000 + late, s.dab = {pull};
    mapRoom.ask(0, s);
    Edit ramp;
    ramp.kind = ED_PIECE, ramp.size = PIECES[0].size, ramp.p = ground(spot);
    check(workshop.set(ramp) && gLevel.list.size() == 1, "a ramp, while the land waits");
    if (!late) mapRoom.flush();
    building.want(WANT_UNDO);
    mapRoom.flush();
    check(gLevel.list.empty() && mapRoom.done[0].size() == before + 1, "what he did last is taken back first");
    building.want(WANT_REDO);
    check(gLevel.list.size() == 1, "and can be done again");
    building.want(WANT_UNDO);
    building.want(WANT_UNDO);
    mapRoom.flush();
    check(gLevel.list.empty() && mapRoom.done[0].size() == before, "and then the land");
    // land, ramp, land; and three times back before a worker is ready
    s.id += 10;
    mapRoom.ask(0, s), mapRoom.flush();
    ramp.id = 0;
    check(workshop.set(ramp), "a ramp again");
    s.id += 10;
    mapRoom.ask(0, s);
    if (!late) mapRoom.flush();
    building.want(WANT_UNDO), building.want(WANT_UNDO);
    mapRoom.flush();
    check(gLevel.list.empty() && mapRoom.done[0].size() == before + 1, "twice back: the land, then the ramp");
    building.want(WANT_UNDO);
    mapRoom.flush();
    check(mapRoom.done[0].size() == before, "three times: all of it");
    building.want(WANT_REDO), building.want(WANT_REDO);
    mapRoom.flush();
    check(gLevel.list.size() == 1 && mapRoom.done[0].size() == before + 1, "twice again: the land, then the ramp");
    building.want(WANT_UNDO), building.want(WANT_UNDO);
    mapRoom.flush();
    check(gLevel.list.empty() && mapRoom.done[0].size() == before, "and both back");
    // land, ramp, land; twice back, and then another ramp, before a worker is ready
    s.id += 10;
    mapRoom.ask(0, s), mapRoom.flush();
    const int first = workshop.set(ramp);
    s.id += 10;
    mapRoom.ask(0, s);
    building.want(WANT_UNDO), building.want(WANT_UNDO);
    const int second = workshop.set(ramp);
    mapRoom.flush();
    check(gLevel.find(first) && gLevel.find(second) && mapRoom.done[0].size() == before + 1, "what lies below the new ramp is not taken from under it");
    for (int i = 0; i < 3; i++) building.want(WANT_UNDO), mapRoom.flush();
    check(gLevel.list.empty() && mapRoom.done[0].size() == before, "one after the other all of it goes");
  }
  T.frames(2);
  // While others shape the land and he plays, it is written once they pause; and he is told when that cannot be done.
  bool open_ = false;
  for (int i = 0; i < 20 && !open_; i++) open_ = host.open("HOST", 27900 + i);
  check(open_, "the city can be opened");
  auto others = [&](int n) {  // for so many seconds, a stroke in each
    for (int i = 0; i < n; i++) {
      Stroke q;
      q.p = q.q = ground(spot + vec3{(float)(i % 5) * 4, 0, 0}), q.R = 6, q.amount = .05f;
      MapStep s;
      s.dab = {q};
      mapRoom.ask(1, s);
      T.frames(60);
    }
  };
  auto there_ = [&] { return MapFiles::open(T.dir + "/maps", 77, there, why) && MapFile::write(there) == MapFile::write(m); };
  editor.save();
  const std::vector<float> start = m.y;
  others(15);
  check(MapFiles::open(T.dir + "/maps", 77, there, why) && there.y == start && m.y != start, "the picture does not stop while they are at it " + why);
  settle();  // first: the land has to rest for four seconds, and on a busy computer the last strokes come late
  T.frames(5 * 60);
  check(!mapRoom.dirty && there_(), "the land is in its file soon after: " + why);
  const std::vector<float> then = there.y;
  others(63);
  check(MapFiles::open(T.dir + "/maps", 77, there, why) && there.y != then, "and after a minute also when they never pause");
  T.frames(20 * 60);
  check(!mapRoom.dirty && there_(), "all of it in the end");
  check(!rename((T.dir + "/maps").c_str(), (T.dir + "/away").c_str()) && LevelFiles::write(T.dir + "/maps", "in the way"), "the folder of the maps is gone");
  others(1);
  Edit e;
  e.kind = ED_PIECE, e.size = PIECES[0].size, e.p = ground(spot);
  check(workshop.set(e), "somebody has put a ramp there");
  T.frames(12 * 60);
  check(mapRoom.dirty && !workshop.dirty, "the map cannot be written, and still the level is");
  check(std::any_of(gSeat->dash.big.begin(), gSeat->dash.big.end(), [](const auto &b) { return b.a == "NOT SAVED"; }),
        "he is told, although he does not build");
  disk::drop(T.dir + "/maps");
  check(!rename((T.dir + "/away").c_str(), (T.dir + "/maps").c_str()), "the folder is back");
  check(editor.save() && there_(), "and now it can be written: " + why);
  host.shut();
  testPostcard(T);
  check(glGetError() == GL_NO_ERROR, "no OpenGL error");
  W.shut();
  for (const char *d : {"/levels", "/maps", "/snapshots", ""}) {
    for (const std::string &f : disk::list(T.dir + d)) disk::drop(T.dir + d + "/" + f);
    remove((T.dir + d).c_str());
  }
}
#endif
