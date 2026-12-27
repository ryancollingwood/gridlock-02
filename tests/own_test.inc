// ---- a level on a map that somebody has made ----
#ifdef GRIDLOCK_LEVEL_MAPS
// Its files, the menu, and starting with it, in a folder that is made for this and goes again.
static void ownFiles(const std::string &dir) {
  std::string why;
  check(MapFiles::folder().empty() && !MapFiles::create("no") && MapFiles::all().empty(), "a test cannot write into the folder of a player");
  saves.dir = dir;
  const uint64_t a = MapFiles::create("NEW TOWN"), b = MapFiles::copy(OWN_MAP, a, "A SECOND ONE", why);
  check(a && b && a != b, "a map can be made and copied: " + why);
  const auto t0 = std::chrono::steady_clock::now();
  const uint64_t m = MapFiles::copy(MELBOURNE, 0, "MARVELLOUS", why);
  printf("copying Melbourne takes %.1f s\n", std::chrono::duration<float>(std::chrono::steady_clock::now() - t0).count());
  check(m, "so can Melbourne: " + why);
  check(!MapFiles::copy(NEW_YORK, 0, "Gotham", why) && why.find("New York cannot be copied") == 0, "New York cannot, and it says so: " + why);
  const auto all = MapFiles::all();
  check(all.size() == 3 && all[0].id == b && all[0].name == "A SECOND ONE" && all[1].id == m && all[2].id == a, "all of them are in the list, by name");
  CellMap one, two;
  check(MapFiles::open(MapFiles::folder(), a, one, why) && MapFiles::open(MapFiles::folder(), b, two, why), "they can be opened: " + why);
  {  // a guest keeps a copy of the map of his host, and starts again with the one that he was sent
    CellMap copy, sent;
    const uint64_t c = MapFiles::another(one);
    check(c && c != a && MapFiles::open(MapFiles::folder(), c, copy, why) && copy.y == one.y && copy.road.size() == one.road.size(), "a guest can keep a copy: " + why);
    const std::string to = MapFiles::visit(MapFile::write(one));
    std::string file;
    check(!to.empty() && readFile(to, MapFile::SIZE, file) && MapFile::read(file, sent, why) && sent.id == a && MapFiles::all().size() == 4,
          "the one he was sent does not lie among his own: " + why);
    remove((MapFiles::folder() + "/" + MapFiles::name(c)).c_str());
  }
  one.id = two.id, one.name = two.name;
  check(MapFile::write(one) == MapFile::write(two), "a copy has all that the first one has");

  // A level names its map.
  const std::string f = LevelFiles::create("first steps", OWN_MAP, a), g = LevelFiles::create("lost", OWN_MAP, 0xdead);
  const std::string h = LevelFiles::create("usual", MELBOURNE);
  std::string s;
  check(LevelFiles::read(f, s) && s.find("city " + MapFiles::name(a).substr(0, 16) + "\n") != std::string::npos, "by its number");
  Level l;
  check(Level::parse(s, l, why) && l.city == OWN_MAP && l.map == a && l.text() == s, "which comes back: " + why);
  auto refused = [&](const std::string &line, const char *what) {
    std::string q = s;
    q.insert(q.rfind("end\n"), line + "\n");
    Level o;
    check(!Level::parse(q, o, why), std::string("there is no ") + what + " on it: " + why);
  };
  refused("giver 1001 murray 1 2 3", "Murray"), refused("change 1001 murray pay 10", "job of New York"), refused("place 1001 drop 3 4 5 6", "place of a job");
  refused("job 1010 giver gio 1 2 3 needs 1 name A", "job to wait for");
  for (const char *c : {"0000000000000000", "123", "000000000000000g", "00000000000000123", "Melbourne"}) {
    std::string q = s;
    q.replace(q.find("city ") + 5, 16, c);
    check(!Level::parse(q, l, why), std::string("no city is called ") + c);
  }
  const auto levels = LevelFiles::all();
  check(levels.size() == 3, "the menu has three levels");
  for (const auto &e : levels)
    check(e.path == f ? e.where == "NEW TOWN" && e.why.empty() : e.path == g ? !e.why.empty() : e.path == h && e.where == "Melbourne" && e.why.empty(),
          "and says where each of them lies: " + e.name + ", " + e.where + ", " + e.why);

  // Starting. When it does not work, nothing of it is left.
  auto fails = [&](const std::string &path, const char *what) {
    gCity = MELBOURNE;
    check(!levelFiles.begin(path, MapFiles::folder(), why) && !why.empty() && gCity == MELBOURNE && !gLevel.on && levelFiles.path.empty() && !gMapDef,
          std::string("a level ") + what + " is not begun: " + why);
  };
  fails(g, "without its map");
  const std::string map = MapFiles::folder() + "/" + MapFiles::name(a);
  std::string good;
  check(readFile(map, MapFile::SIZE, good), "the map is a file");
  std::string bad = good;
  bad[bad.size() / 2] ^= 1;
  check(Saves::write(MapFiles::folder(), MapFiles::name(a), bad), "it is damaged");
  fails(f, "on a damaged map");
  check(MapFiles::all().size() == 2 && !MapFiles::copy(OWN_MAP, a, "x", why), "which is not in the list either, and cannot be copied: " + why);
  check(Saves::write(MapFiles::folder(), MapFiles::name(a), slurp(MapFiles::folder() + "/" + MapFiles::name(b))), "another map takes its place");
  fails(f, "on another map");
  check(Saves::write(MapFiles::folder(), MapFiles::name(a), good), "it is mended");
  check(levelFiles.begin(h, MapFiles::folder(), why) && gCity == MELBOURNE && !gMapDef, "a level in Melbourne begins there");
  gCity = Saves::base = MELBOURNE;
  check(levelFiles.begin(f, MapFiles::folder(), why) && gCity == OWN_MAP && gLevel.on && cellMap().id == a && !strcmp(cityDef().name, "NEW TOWN"),
        "and a level on a map on its map: " + why);
  check(Front::here() == MELBOURNE && Saves::normal() == "melbourne.txt", "from which the way leads back to where he was");
}
// Every row of the page that begins something.
static void ownMenu() {
  auto press = [&](int kind, int i, const char *what) {
    front.go(Front::LEVELS);
    front.quit = front.travel = front.toEdit = false;
    front.toLevel.clear(), front.toCity = -1;
    const auto r = front.levelRows();
    for (front.opt = 0; front.opt < (int)r.size() && (r[(size_t)front.opt].kind != kind || r[(size_t)front.opt].i != i);) front.opt++;
    check(front.opt < (int)r.size(), std::string("there is a row for ") + what);
    if (front.opt < (int)r.size()) front.levelSteer(0, true, false, false, false, -1);
    Level l;
    std::string s, why;
    if (front.travel && LevelFiles::read(front.toLevel, s)) Level::parse(s, l, why);
    front.quit = false;
    return l;
  };
  const uint64_t here = gLevel.map;
  const size_t maps = MapFiles::all().size();
  front.fresh = "ONE MORE";
  Level l = press(Front::L_NEW, 0, "one in the city");
  check(front.toEdit && l.city == MELBOURNE && !l.map && front.toCity == MELBOURNE, "a new level in the city that he came from");
  l = press(Front::L_NEWMAP, 0, "a new map");
  check(front.toEdit && l.city == OWN_MAP && l.map && l.map != here && MapFiles::all().size() == maps + 1, "a new level on a new map");
  l = press(Front::L_COPY, MELBOURNE, "a copy of Melbourne");
  check(l.city == OWN_MAP && l.map && MapFiles::all().size() == maps + 2, "one on a copy of Melbourne");
  l = press(Front::L_COPY, OWN_MAP, "a copy of this map");
  check(l.city == OWN_MAP && l.map && l.map != here && MapFiles::all().size() == maps + 3, "one on a copy of this map");
  front.go(Front::LEVELS);
  for (int i = 0; i < (int)front.maps.size(); i++)
    if (front.maps[(size_t)i].id == here) l = press(Front::L_MAP, i, "this map");
  check(l.city == OWN_MAP && l.map == here && MapFiles::all().size() == maps + 3, "and another level on this one");
  front.travel = front.toEdit = false;
  front.toLevel.clear(), front.toCity = -1;

  check(host.open("SOMEBODY", 27999) && gOnline, "it can be opened to others");
  host.shut();
  check(!gOnline && !mapRoom.told, "and closed again");
  front.notice.clear();
}
// A minute of driving a cab, and a minute with the police: he drives himself, and is lifted to where he wants to go when that takes him too long.
static void ownShift(int kind, Rng &r) {
  const bool cab = kind == VK_CAB;
  Seat &he = *gSeat;
  if (Job *j = missions.jobOf(he)) j->giveUp();
  ShiftTest::seat(kind, gMap.at(gMap.nearest(he.hero.p), 20));
  playOn(30);
  he.in.hit[K_ACT] = true;
  playOn(5);
  Job *j = missions.jobOf(he);
  check(j && j->cur == (cab ? JobTools::TAXI : JobTools::VIGIL), "a shift begins: " + he.dash.tip);
  Pilot ai;
  Chauffeur hands;
  int most = 0;
  float slow = 0, least = 1e9f;
  vec3 was;
  for (int f = 0; f < 90 * 60 && (j = missions.jobOf(he)); f++) {
    Vehicle *c = ride();
    if (!c) break;
    he.in = Input();
    c->health = 1, he.dash.age(1 / 60.f);
    const vec3 g = he.dash.goalOn ? he.dash.goal : c->p + turned({1, 0, 0}, r.r(-PI, PI)) * 60;
    if (cab ? len(g - was) > 5 : !he.dash.goalOn) {  // a suspect moves all the time
      if (cab && he.dash.goalOn && j->st == 1) least = std::min(least, len(flat(g - c->p)));
      slow = 0, was = g;
    }
    const float D = len(flat(g - c->p));
    if (he.dash.goalOn && cab && D < 6)
      he.in.down[K_DOWN] = len(c->v) > 1, he.in.down[K_OLLIE] = true;
    else
      hands.keys(ai.drive(*c, g, {0, 0, 0}, cab ? 12 : 24, true, 1 / 60.f));
    if ((slow += 1 / 60.f) > 14 && he.dash.goalOn) {
      ShiftTest::drive(g);
      if (Vehicle *q = cab ? nullptr : j->veh(0)) q->health = .45f;
      slow = 0;
    }
    most = std::max(most, j->streak);
    if (cab && j->st == 1) check(Game::fine(j->mark[0]), "the fare goes somewhere");
    playOn(1);
  }
  printf("%s: %d in 90 s\n", cab ? "fares" : "arrests", most);
  check(most >= 2, "it can be done on this map");
  if (cab) check(least > 40, fmt("a fare does not want to go where he is already (%.0f m)", least));
  if ((j = missions.jobOf(he))) j->giveUp();
  if (he.hero.veh >= 0) he.player->toFoot(he.hero.p, 0);
  police.clear();
}
// The police find somebody here, and he is brought to a place on this map when they have him.
static void ownPolice() {
  Seat &he = *gSeat;
  int cars_ = 0, after = 0;
  for (int f = 0; f < 60 * 60; f++) {
    he.hero.heat = 3;
    playOn(1);
    int n = 0;
    for (const auto &u : police.u) n += u.on;
    cars_ = std::max(cars_, n), after += n > 0;
  }
  printf("police: at most %d after him, for %d s of 60\n", cars_, after / 60);
  check(after > 30 * 60, "the police come");
  police.clear();
  he.in = Input();
  he.hero.hp = 0, he.hero.dead = true;
  bool up = false;
  for (int i = 0; i < 1200 && !up; i++) game.mode = Game::PLAY, game.advance(1 / 60.f), up = !he.hero.dead;
  float d = 1e9f;
  for (const Refuge &q : cityDef().hospital) d = std::min(d, len(flat(q.p - he.hero.p)));
  check(up && d < 12, fmt("somebody who dies wakes up in front of the hospital (%.0f m)", d));
}
static void testOwn(int seed) {
  EditTest T;
  if (const char *l = getenv("LOOK")) T.shots = l;
  T.dir = testFolder();
  check(!T.dir.empty(), "a temporary folder can be made");
  ownFiles(T.dir);
  if (gCity != OWN_MAP) return;
  if (!openGL(T.fb)) return check(false, "there is a picture");
  srand((unsigned)seed);
  Rng r(seed);
  R.budget = 1e9f;
  saves.open(T.dir);
  game.init();
  T.frames(100);
  T.look("own-1-title");
  ownMenu();
  front.go(Front::LEVELS);
  T.look("own-2-levels");
  front.leave();
  game.mode = Game::PLAY;
  gSeat->in = Input();
  T.frames(60);
  T.look("own-3-street");
  check(!missions.jobOf(*gSeat) && TAPES.n() == 0 && PICKS.n() == 0 && cityWork() == 0, "nothing of the two cities is here");
  for (const auto &h : missions.host) check(!h.on, "nobody of them stands here");
  T.swap();
  check(game.mode == Game::EDIT, "he can build here");
  T.tap(K_4);
  check(!Editor::newJobs() && editor.full && editor.hand.kind == ED_MADE, "there are no jobs of a city, but he can make new ones");
  T.tap(K_4);
  check(editor.full && editor.hand.kind == ED_MADE, "and 4 once more changes nothing");
  T.tap(K_OK);
  T.look("own-4-building");
  T.swap();
  front.direct = true;
  game.pause();
  front.go(Front::CHART);
  T.look("own-5-map");
  front.direct = false;
  front.leave();
  game.mode = Game::PLAY;
  ownShift(VK_CAB, r);
  ownShift(VK_POLICE, r);
  ownPolice();
  W.shut();
  // Only what was made here goes away: the files by name, then the folders if they are empty.
  for (const char *d : {"/levels", "/maps", ""}) {
    for (const std::string &f : disk::list(T.dir + d)) disk::drop(T.dir + d + "/" + f);
    remove((T.dir + d).c_str());
  }
}
#endif
