// ---- what came with a map is touched up, one thing at a time: trees, houses, streets, decks ----------------------------
#ifdef GRIDLOCK_LEVEL_MAPS
// On a copy of Melbourne. LOOK=<folder>: pictures.
struct TouchTest {
  EditTest T;
  Rng r;
  std::string why;
  MapStep undo, redo;
  std::vector<std::vector<uint8_t>> sent;  // what the host would tell a second computer, packed as for the network
  explicit TouchTest(int seed) : r(seed) { undo.what = MapStep::BACK, redo.what = MapStep::AGAIN; }
  static const CellMap &m() { return cellMap(); }
  bool now(const MapStep &s, int seat = 0) {
    bool done = false;
    mapRoom.ask(seat, s, [&](bool ok, const std::string &w) { done = ok, why = w; });
    mapRoom.flush();
    return done;
  }
  bool begin(int seed, const char *name, bool fresh = false) {
    if (const char *l = getenv("LOOK")) T.shots = l;
    T.dir = testFolder();
    saves.dir = T.dir;
    const uint64_t id = fresh ? MapFiles::create(name) : MapFiles::copy(MELBOURNE, 0, name, why);
    check(id, "there is a map of its own: " + why);
    Level first;
    first.id = 0x7a71, first.name = name, first.city = OWN_MAP, first.map = id;
    const std::string path = T.dir + "/levels/touch.txt";
    check(LevelFiles::write(path, first.text()) && levelFiles.begin(path, T.dir + "/maps", why), "the level can be opened: " + why);
    if (gCity != OWN_MAP) return false;
    if (!openGL(T.fb)) return check(false, "there is a picture"), false;
    srand((unsigned)seed);
    R.budget = 1e9f;
    saves.open(T.dir);
    game.init();
    front.leave();
    game.mode = Game::PLAY;
    gSeat->in = Input();
    gEnv.hour = 13;
    T.frames(30);
    Shaping(*gMapInUse.cells).own();  // as after the first change of any kind
    return true;
  }
  void end() {
    mapRoom.told = nullptr;
    check(glGetError() == GL_NO_ERROR, "no OpenGL error");
    W.shut();
    for (const char *d : {"/levels", "/maps", ""}) {
      for (const std::string &f : disk::list(T.dir + d)) disk::drop(T.dir + d + "/" + f);
      remove((T.dir + d).c_str());
    }
  }
  void wait(vec3 p) {
    for (int i = 0; i < 3; i++) W.stream(p, {0, 0, 0}, true), T.frames(3);
  }
  void stand(vec3 p) {  // the player, on his feet
    gSeat->hero.mode = PM_FOOT;
    gSeat->player->place(p, 0);
  }
  void settle() { mapRoom.flush(), T.frames(3); }
  // From here on everything that is done is written down as it would be sent.
  void record() {
    sent.clear();
    mapRoom.told = [this](int seat, const MapStep &s) {
      StepS q;
      q.seat = seat, q.step = s;
      Writer w;
      pass(w, q);
      sent.push_back(w.b);
    };
  }
  // Somebody else has the map as it was then, and hears of all of it: he has to end up with the same one.
  void repeat(const CellMap &start) {
    mapRoom.told = nullptr;
    const uint32_t sum = MapRoom::sum();
    const CellMap end = m();
    check(mapRoom.replace(start), "the map can be as it was");
    int failed = 0;
    for (const auto &b : sent) {
      Reader in(b.data(), b.size());
      StepS q;
      pass(in, q);
      check(!in.bad, "the step arrives");
      mapRoom.ask(q.seat, q.step, [&](bool ok, const std::string &no) {
        if (!ok && !failed++) printf("refused: %s: %s\n", StepLines::text(m(), q.step).c_str(), no.c_str());
      });
      if (failed == 1) mapRoom.flush();
    }
    mapRoom.flush();
    printf("%d steps repeated on a second map\n", (int)sent.size());
    check(!failed && MapRoom::sum() == sum, fmt("the same steps give the same map: %d of them failed", failed));
    mapRoom.replace(end), mapRoom.forget();
  }
  // It is the same map after it has been written and read.
  void file() {
    const uint32_t sum = MapRoom::sum();
    CellMap back;
    std::string no;
    check(MapFile::read(MapFile::write(m()), back, no), "the map can be written and read: " + no);
    check(MapFile::text(back) == MapFile::text(m()) && back.pack() == m().pack() && back.packBase() == m().packBase(), "and is the same");
    back.id = m().id;
    const CellMap was = m();
    check(mapRoom.replace(back) && MapRoom::sum() == sum, "also when it is in use");
    mapRoom.replace(was), mapRoom.forget();
  }
  void ware(int group, const std::string &name) {
    T.tool(group);
    tabKey(true), T.frames(1);
    const auto goods = editor.goods();
    for (size_t i = 0; i < goods.size(); i++)
      if (goods[i].name == name) check(clickOn(T, Tray::GOODS + (int)i), "a click on " + name);
    tabKey(false), T.frames(1);
    check(editor.chosenName() == name, "the catalogue has " + name);
  }
  double worst() { return std::exchange(mapRoom.worst, 0); }
#include "trees_test.inc"
#include "homes_test.inc"
#include "streets_test.inc"
};
#endif
