// ---- several people make a map together, over a network --------------------------------
// Land, roads and houses change, and things stand on them. Each does his share of 240 steps. The first guest has
// the map as it was in the beginning, the second comes in the middle, and a third has another city: he only gets the map. All write down what they have.
static void testTown(int n, int port) {
  typedef ReshapeTest T;
  static const int SHARE = 80;
  NetRun q;
  if (n < 3) useMap(OWN_MAP, std::make_unique<CellMap>(T::withBlocks(freshMap(4711, "OUR TOWN", 512))));
  if (!q.begin()) return;
  FILE *const to = q.log;
  q.log = nullptr;
  Rng r(90 + (uint32_t)n);
  int done = 0, refused = 0, asked = 0, was = -1, pull = 0, mapWas = -1;
  double in = 0, quiet = 0, next = 0;
  bool built = false, broken = false;
  auto work = [&](double now) {
    if (asked >= SHARE || now < next || building.busy()) return;
    next = now + .15;
    asked++;
    const auto told = [&](int id, const std::string &) { id ? done++ : refused++; };
    const float k = r.f();
    if (k < .35f) return building.change({Building::set(anyEdit(r, homePoint(), 150))}, told);
    if (k < .5f) return building.want(r.chance(.7f) ? WANT_UNDO : WANT_REDO, 0, told);
    AskS a;
    a.what = WANT_MAP, a.step = T::any(r, ++pull);
    building.ask(a, told);
  };
  auto keep = [&] {
    if (!to) return;
    fprintf(to, "map %08x, %d roads, %d houses\n", MapRoom::sum(), (int)cellMap().road.size(), (int)cellMap().house.size());
    fprintf(to, "world %08x\n", worldSum());
    for (const Edit &e : gLevel.list) fprintf(to, "%s\n", Level::line(e).c_str());
    fclose(to);
  };
  if (!n) {
    gLevel = Level();
    gLevel.on = true, gLevel.id = 0x7043, gLevel.name = "TOWN", gLevel.city = OWN_MAP, gLevel.map = 4711;
    front.leave();
    game.mode = Game::PLAY;
    building.may = MAY_ALL;
    saves.dir = testFolder();
    levelFiles.path = saves.dir + "/levels/town.txt";
    check(host.open("HOST", port), "the port is free");
    int most = 0;
    double alone = 0;
    q.run(240, [&](int f, float dt) {
      gSeat->hero.hp = 1;
      const View v = game.advance(dt);
      most = std::max(most, playing());
      if (playing() > 1) work(netNow());
      if (f % 60 == 0) q.draw(v, dt);
      alone = most == 3 && playing() == 1 ? alone + dt : 0;
      return alone < 11;  // until what the guests did last is in the files too
    });
    check(most == 3, "both guests were here");
    check(asked == SHARE && done > SHARE / 3, fmt("%d steps of his own, %d refused", done, refused));
    const size_t stood = T::withBlocks(freshMap(4711, "OUR TOWN", 512)).stand.run.size(), stands = cellMap().stand.run.size();
    check(stands < stood, fmt("structures were taken away: %d of %d columns are left", (int)stands, (int)stood));
    printf("%d roads, %d houses, %d things in the end\n", (int)cellMap().road.size(), (int)cellMap().house.size(), (int)gLevel.list.size());
    CellMap kept;
    std::string why;
    check(!editor.used && MapFiles::open(MapFiles::folder(), cellMap().id, kept, why) && MapFile::write(kept) == MapFile::write(cellMap()),
          "he never built himself, and still the map is in its file as his guests have left it: " + why);
    keep();
    host.shut();
    return q.end();
  }
  const double begun = netNow();
  q.run(240, [&](int f, float dt) {
    if (!gGuest) {
      if (in > 0 || guest.newMap) return false;
      finder.step(port);
      for (auto &g : finder.found)
        if (guest.state != Guest::CALLING && f % 60 == 0 && g.f.name == "HOST" && netNow() - begun > (n - 1) * 7) game.join(g.at, fmt("GUEST %d", n));
      game.advance(dt);
      if (gGuest) in = netNow();
      return true;
    }
    if (guest.state != Guest::IN) return false;
    const double now = netNow();
    if (building.whole && !built && guest.self.n) game.build(), built = game.mode == Game::EDIT;
    if (built) work(now);
    if (n == 2 && asked == SHARE / 2 && !broken) {  // something goes wrong with his land: he notices, and gets all of it once more
      broken = true;
      CellMap &m = T::map();
      m.y[m.y.size() / 3] += 1, m.base.empty() ? 0 : m.base[m.y.size() / 3] += 1;
    }
    if (gLevel.version != was || mapRoom.version != mapWas) was = gLevel.version, mapWas = mapRoom.version, quiet = now;
    if (f % 40 == 0) editor.eye += vec3{r.r(-5, 5), 0, r.r(-5, 5)};
    const View v = game.advance(dt);
    if (f % 60 == 0) q.draw(v, dt);
    return !(asked >= SHARE && now - quiet > 8);
  });
  if (n == 3) {
    CellMap m;
    std::string why;
    check(guest.newMap && MapFile::read(guest.land, m, why) && m.id == 4711, "somebody from another city is sent the map: " + guest.why + " " + why);
    return q.end();
  }
  check(in > 0 && guest.state == Guest::IN, "he comes in, and stays: " + guest.why);
  check(built && mapRoom.version > 20, "he builds, and the map changes");
  check(asked == SHARE && done > SHARE / 3, fmt("%d steps, %d refused", done, refused));
  check(!guest.nonsense, fmt("%ld times something made no sense", guest.nonsense));
  check(guest.strays ? n == 2 : n != 2, fmt("%d times his map was not that of the host", guest.strays));
  editor.leave();
  for (int i = 0; i < 60; i++) game.lookOn(1 / 60.f), std::this_thread::sleep_for(std::chrono::milliseconds(5));
  keep();
  guest.end("");
  q.end();
}
