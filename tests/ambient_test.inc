// ---- what makes a place alive: effects, birds, people, cars and sounds of a level ----
// LOOK=<folder>: pictures.
struct AmbientTest {
  EditTest T;
  vec3 spot;

  // ---- the file and its limits, without a city ----
  static Edit some(Rng &r, int what) {
    const AmbientDef &d = AMBIENTS[what];
    Edit e;
    e.kind = ED_AMBIENT, e.what = what;
    e.p = {r.r(-900, 900), r.r(0, 9), r.r(-900, 900)};
    e.yaw = r.r(-9, 9), e.amount = d.hi ? d.lo + r.i(d.hi - d.lo + 1) : 0, e.radius = r.r(d.least, d.most);
    e.from = r.i(24), e.to = r.i(25), e.hue = r.i(HUE_N), e.car = r.i(CAR_KEYS);
    if (what >= AM_TALK && what <= AM_DANCE) e.amount = 1;  // or there would soon be too many
    return e;
  }
  static void file(int seed) {
    Rng r(seed);
    gMap.build();
    gLevel = Level();
    gLevel.on = true, gLevel.id = 0xa3b1e27, gLevel.name = "ALIVE";
    isHere(gLevel);
    std::set<std::string> keys;
    for (const AmbientDef &d : AMBIENTS) {
      check(keys.insert(d.key).second && !strchr(d.key, ' '), std::string("a word of its own: ") + d.key);
      check(d.hi ? d.lo >= 0 && d.lo < d.hi && d.amount >= d.lo && d.amount <= d.hi && d.step > 0 : !d.amount, std::string("its amounts make sense: ") + d.key);
      check(d.most > 0 ? d.least < d.most && d.radius >= d.least && d.radius <= d.most : d.radius == 0, std::string("and its radius: ") + d.key);
    }
    for (int i = 0; i < 4 * AM_N; i++) {
      const Edit e = some(r, i % AM_N);
      check(workshop.set(e), fmt("%s can be put down: %s", AMBIENTS[e.what].key, workshop.why ? workshop.why : ""));
    }
    for (int what = 0; what < AM_N; what++) {
      if (!Level::cityHas(what)) continue;
      Edit e;
      e.kind = ED_HIDE_AMBIENT, e.what = what, e.p = {r.r(-900, 900), 1.234f, 7};
      check(workshop.set(e), "one of the city can be switched off");
    }
    const std::string good = gLevel.text();
    Level back;
    std::string why;
    check(Level::parse(good, back, why) && back.text() == good && back.list == gLevel.list, "all of it comes back word for word: " + why);
    for (const Edit &e : gLevel.list) {
      Edit f;
      check(Level::one(Level::line(e), f, why) && f == e, "and so does each line alone, as it is sent: " + Level::line(e));
      check(Level::line(e).size() < Level::LINE, "it fits in a line");
    }
    while (workshop.undo()) {
    }
    check(gLevel.list.empty(), "undo takes all of them away");

    const std::string head = "gridlock-level 1\nid 6f1c09a2b7e4d385\nname A\ncity " + gLevel.cityKey() + "\nnext 9000\n";
    auto reads = [&](const std::string &l) {
      Level q;
      return Level::parse(head + l + "\nend\n", q, why);
    };
    check(reads("ambient 1001 steam 1 0 3"), "the shortest line is read: " + why);
    check(reads("ambient 1001 steam 1 0 3 yaw 1") == false, "but nothing that it has no use for");
    static const char *const BAD[] = {
        "ambient 1001 dragon 1 0 3",           "ambient 1001 steam nan 0 3",           "ambient 1001 steam 1 0",
        "ambient 1001 steam 1 0 90000",        "ambient 7 steam 1 0 3",                "ambient 1001 steam 1 0 3 radius nan",
        "ambient 1001 steam 1 0 3 radius 90",  "ambient 1001 steam 1 0 3 radius -1",   "ambient 1001 steam 1 0 3 amount 401",
        "ambient 1001 steam 1 0 3 amount 0",   "ambient 1001 steam 1 0 3 amount 1.5",  "ambient 1001 steam 1 0 3 amount 1e9",
        "ambient 1001 steam 1 0 3 hours 18",   "ambient 1001 steam 1 0 3 hours -1 6",  "ambient 1001 steam 1 0 3 hours 3 25",
        "ambient 1001 steam 1 0 3 hours x y",  "ambient 1001 light 1 0 3 colour mauve", "ambient 1001 light 1 0 3 colour",
        "ambient 1001 steam 1 0 3 colour red", "ambient 1001 hydrant 1 0 3 yaw inf",   "ambient 1001 hydrant 1 0 3 amount 100",
        "ambient 1001 steam 1 0 3 more",       "hide-ambient 1001 leaves 1 0 3",       "hide-ambient 1001 steam 1 0 3 amount 100",
        "hide-ambient 1001 steam 1 0",         "hide-ambient 1001 fire 1 0 3",         "ambient",
        "ambient 1001",                         "ambient 1001 car 1 0 3 kind tank",     "ambient 1001 car 1 0 3 kind",
        "ambient 1001 steam 1 0 3 kind cab",   "ambient 1001 talk 1 0 3 amount 7",     "ambient 1001 talk 1 0 3 amount 0",
        "ambient 1001 pigeons 1 0 3 amount 11", "ambient 1001 busy 1 0 3 amount 401",   "ambient 1001 quiet 1 0 3 amount -1",
        "ambient 1001 busy 1 0 3 amount 90",   "ambient 1001 busy 1 0 3 radius 201",   "hide-ambient 1001 pigeons 1 0 3"};
    for (const char *l : BAD) check(!reads(l), std::string("refused: ") + l);
    check(reads("ambient 1001 steam 1 0 3 hours 24 0"), "24 is midnight, too");
    // How much there may be. Both ways: from a file, and one after another.
    auto many = [&](int n, const std::string &what, float apart) {
      std::string l;
      for (int i = 0; i < n; i++) l += fmt("%sambient %d ", i ? "\n" : "", 1001 + i) + what.substr(0, what.find(' ')) + fmt(" %.3f 0 %.3f",
          -1000 + (i % 20) * apart, -500 + (float)(i / 20) * apart) + what.substr(std::min(what.size(), what.find(' ')));
      return l;
    };
    auto most = [&](int n, const std::string &what, float apart, const char *s) {
      check(reads(many(n, what, apart)), fmt("%d of these fit: %s, %s", n, what.c_str(), why.c_str()));
      check(!reads(many(n + 1, what, apart)), fmt("%d do not: %s", n + 1, s));
      Edit e;
      std::string line = many(1, what, apart);
      check(Level::one(line, e, why), why);
      gLevel.list.clear(), gLevel.next = Level::OWN;
      e.id = 0;
      int put = 0;
      for (int i = 0; i <= n; i++) {
        e.p = {-1000 + (i % 20) * apart, 0, -500 + (float)(i / 20) * apart};
        put += workshop.set(e) != 0;
      }
      check(put == n, fmt("and by hand it is the same: %d of %d, %s", put, n, s));
    };
    most(Level::AMBIENT_MOST, "steam amount 25", 65, "in a level");
    most(Level::AMBIENT_CELL, "steam amount 25", .5f, "in one place");
    most(4, "steam amount 400", .5f, "in one place, when they are strong");
    most(Level::LIGHTS_MOST, "light", 65, "lights");
    most(Level::FLOCKS_MOST, "pigeons", 65, "flocks");
    most(Level::PEOPLE_MOST / 6, "talk amount 6", 65, "groups of six");
    most(Level::PEOPLE_MOST, "wait amount 1", 65, "people");
    most(Level::CARS_MOST, "car", 65, "cars");
    most(Level::AREAS_MOST, "busy", 65, "areas");
    gLevel = Level();
    workshop = Workshop();
    // Hours.
    check(openAt(0, 0, 13) && openAt(7, 7, 3) && openAt(18, 6, 23) && openAt(18, 6, 2) && !openAt(18, 6, 12) && openAt(9, 17, 9) && !openAt(9, 17, 17),
        "hours, also past midnight");
  }

  // ---- with the keys of a player ----
  static void tool() {
    const int i = Editor::place(Editor::AMBIENT);
    static const int CODE[] = {26, 28, 25, 29};
    if (i < 6) return void(gSeat->in.hit[K_1 + i] = true);
    DeskEvent e;
    e.kind = DeskEvent::KEY_DOWN, e.code = CODE[i - 6];
    check(editor.event(e), "its key is for the editor");
  }
  bool begin(int seed) {
    T.often = true;
    if (const char *l = getenv("LOOK")) T.shots = l;
    T.dir = testFolder();
    std::string why;
    Level first;
    first.id = 0xa3b1e27, first.name = "ALIVE", isHere(first);
    for (int what : {AM_STEAM, AM_TALK, AM_CAR}) {  // it has some already
      Edit e = AmbientTool().had[what];
      e.id = first.next++, e.p = homePoint() + vec3{(float)what - 4, 0, 9}, e.p.y = 1;
      first.list.push_back(e);
    }
    const std::string path = T.dir + "/levels/alive.txt";
    check(LevelFiles::write(path, first.text()) && levelFiles.open(path, why), "the level can be opened: " + why);
    if (!openGL(T.fb)) return check(false, "there is a picture"), false;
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
    check(W.ambient.size() == 3 && W.emit.size() == W.cityEmits + 1, "what the file has is there from the start");
    while (!gLevel.list.empty()) workshop.take(gLevel.list.back().id);
    T.frames(5);
    check(W.ambient.empty(), "and can be taken away");
    workshop.done.clear();
    spot = homePoint() + vec3{4, 0, 3};
    spot.y = W.ground(spot.x, spot.z, spot.y + 1).y;
    return true;
  }
  void wait(vec3 p) {
    for (int i = 0; i < 4; i++) W.stream(p, {0, 0, 0}, true), T.frames(3);
  }
  void choose(int what) {
    if (editor.group != Editor::AMBIENT || !editor.full) tool(), T.frames(2);
    for (int i = 0; i < AM_N && (!editor.full || editor.hand.what != what); i++) T.tap(K_CAM);
    check(editor.full && editor.hand.kind == ED_AMBIENT && editor.hand.what == what, std::string("Z and C lead to ") + AMBIENTS[what].name);
  }
  static std::string row(int which, const char *name = nullptr) {
    for (const PanelRow &q : editor.panel().row)
      if (name ? q.name == name : q.which == which) return q.value;
    return "";
  }
  // Puts one down, changes it, copies it, takes back and away.
  void each(int what) {
    const AmbientDef &d = AMBIENTS[what];
    const std::string n = std::string(d.name) + ": ";
    choose(what);
    T.aim(spot);
    if (editor.lift != 0 && what != AM_LIGHT) check(false, n + "it stands on the ground");
    const size_t emits = W.emit.size();
    check(d.emits < 0 || (W.heldOn && W.emit.size() == W.cityEmits + W.ambient.size() + 1), n + "in his hand it can be seen already");
    if (d.most > 0) {
      const float was = editor.hand.radius;
      T.tap(K_IMP);
      check(editor.hand.radius > was, n + "O makes it larger");
      T.tap(K_TRE);
      check(fabsf(editor.hand.radius - was) < .001f, n + "U smaller");
    } else
      check(row(PK_LONG).empty(), n + "no row for a radius that it has not");
    if (what == AM_CAR) {
      T.tap(K_HARD);
      check(editor.hand.car == VK_COMPACT && row(PK_HIGH) == VEH[VK_COMPACT].name, n + "I takes the next kind");
      T.tap(K_HEEL), T.tap(K_HEEL);
      check(editor.hand.car == VK_CAB, n + "and K the one before");
      T.tap(K_HARD);
    }
    if (d.hi) {
      const int was = editor.hand.amount;
      T.tap(K_HARD);
      check(editor.hand.amount == was + d.step, n + "I adds to it");
      T.tap(K_HEEL), T.tap(K_HEEL);
      check(editor.hand.amount == std::max(d.lo, was - d.step), n + "K takes from it");
      T.tap(K_HARD);
    }
    const Edit was = editor.hand;
    T.tap(K_SHOVE);
    check(d.turns ? editor.hand.yaw != was.yaw : what == AM_LIGHT ? editor.hand.hue == was.hue + 1 : editor.hand == was,
        n + "L turns what has a direction, and goes through the colours of a light");
    check(editor.hand.from == 0 && editor.hand.to == 0 && row(PK_WIDE) == "Always on", n + "at first at any hour");
    for (int i = 0; i < 6; i++) T.tap(K_INDY);  // six hours back from midnight
    check(editor.hand.from == 18 && editor.hand.to == 0 && row(PK_WIDE) == "6:00 PM", n + "N changes when it begins");
    gSeat->in.down[K_MANUAL] = true;
    for (int i = 0; i < 5; i++) T.tap(K_METHOD);
    gSeat->in.down[K_MANUAL] = false;
    check(editor.hand.from == 18 && editor.hand.to == 5 && row(0, "Ends: SHIFT and") == "5:00 AM", n + "with SHIFT when it ends");
    T.tap(K_FIRE);
    check(W.ambient.size() == 1 && editor.full && !editor.hand.id, n + "a click puts it down, and he has another one");
    if (W.ambient.empty()) return;
    const Edit made = W.ambient[0];
    check(made.what == what && made.from == 18 && made.to == 5 && len(flat(made.p - spot)) < .5f, n + "it is where the cross was, with all that he set");
    T.tap(K_AIM);
    check(!editor.full && W.emit.size() == W.cityEmits + (d.emits >= 0) && (d.emits < 0 || W.emit.back().id == made.id), n + "with an empty hand there is one");
    // Selected, changed, and back.
    T.aim(made.p + vec3{0, .5f, 0});
    check(editor.under.on && editor.under.e.id == made.id, n + "its mark is under the cross");
    T.photo(fmt("ambient-mark-%s", d.key).c_str());
    T.tap(K_FIRE);
    check(editor.pinned && editor.hand == made, n + "a click selects it as it is");
    T.tap(K_METHOD);
    if (d.hi) T.tap(K_HARD);
    T.tap(K_FIRE);
    const Edit *now = gLevel.find(made.id);
    check(now && now->from == 19 && now->amount == made.amount + (d.hi ? d.step : 0) && len(now->p - made.p) < .003f, n + "it can be changed where it is");
    T.tap(K_T);
    check(gLevel.find(made.id) && *gLevel.find(made.id) == made, n + "T takes that back");
    // A copy beside it.
    T.aim(made.p + vec3{0, .5f, 0});
    T.tap(K_ENTER);
    check(editor.full && !editor.hand.id && editor.hand.what == what && editor.hand.from == 18, n + "F copies it");
    T.aim(spot + vec3{2.5f, 0, 0});
    T.tap(K_FIRE);
    check(W.ambient.size() == 2, n + "the copy can be put down");
    T.tap(K_AIM);
    // Saved and read again.
    T.tap(K_OK);
    Level back;
    std::string why;
    check(Level::parse(gLevel.text(), back, why) && back.list == gLevel.list, n + "it is in the file as it is here");
    T.aim(made.p + vec3{0, .5f, 0});
    T.tap(K_X);
    check(W.ambient.size() == 1 && !gLevel.find(made.id), n + "X takes it away");
    T.tap(K_T);
    check(W.ambient.size() == 2 && gLevel.find(made.id), n + "and T brings it back");
    T.tap(K_T), T.tap(K_T);
    check(W.ambient.empty() && W.emit.size() == W.cityEmits, n + "until there is nothing of it left");
    (void)emits;
    editor.alive = AmbientTool();
  }
  // Another tool neither shows nor catches them.
  void others() {
    Edit e = editor.alive.had[AM_STEAM];
    e.p = spot;
    check(workshop.set(e), "steam");
    T.tap(K_2), T.tap(K_AIM);
    T.aim(spot + vec3{0, .5f, 0});
    check(!editor.under.on || editor.under.e.kind != ED_AMBIENT, "another tool does not catch it");
    // Hours: on his screen all of them while the tool is in hand, else what the clock says.
    e.id = W.ambient[0].id, e.from = 1, e.to = 2;
    check(workshop.set(e), "from one to two");
    gEnv.hour = 13;
    T.frames(2);
    check(!W.emit.back().now(), "at noon it is off");
    editor.scene.hold(1.5f), T.frames(21);
    check(W.emit.back().now(), "with the clock of the scene at half past one it is on");
    editor.scene = Setting();
    tool(), T.frames(21);
    check(W.emit.back().now(), "and with its tool in hand always");
    T.tap(K_AIM), T.tap(K_2), T.tap(K_AIM), T.frames(21);
    T.swap(), T.frames(21);
    check(game.mode == Game::PLAY && !W.emit.back().now() && !W.heldOn, "who plays sees what the clock says");
    gEnv.hour = 1.5f;
    T.frames(1);
    check(W.emit.back().now(), "and that is steam in the night");
    T.swap();
    while (workshop.undo()) {
    }
    gEnv.hour = 13;
  }
  // Particles really come out of each, near where it is, and there is an end to it.
  int near(vec3 p, float R) const {
    int n = 0;
    for (const Particle &q : fx.ps) n += len(q.p - p) < R;
    return n;
  }
  void effects() {
    for (int what = 0; what < AM_N; what++) {
      if (AMBIENTS[what].emits < 0) continue;
      Edit e = editor.alive.had[what];
      e.p = spot, e.yaw = 1;
      editor.eye = spot + vec3{-9, 5, 0};
      T.frames(1);
      fx.ps.clear();
      T.frames(180);
      const int before = near(spot, 9);
      fx.ps.clear();
      const int id = workshop.set(e);
      T.frames(180);
      const int after = near(spot, 9);
      printf("%-10s %4d particles near it, %d without it\n", AMBIENTS[what].key, after, before);
      if (what != AM_LIGHT) check(after > before + 4, std::string("particles come out of it: ") + AMBIENTS[what].name);
      if (what == AM_HYDRANT) {
        const vec3 f = yawDir(1);
        int ahead = 0, behind = 0;
        for (const Particle &q : fx.ps)
          if (len(q.p - spot) < 6) (dot(q.p - spot, f) > 0 ? ahead : behind)++;
        check(ahead > 20 * std::max(1, behind), fmt("it sprays where it looks: %d and %d", ahead, behind));
      }
      if (what == AM_LEAVES) {
        T.frames(900);
        int lie = 0;
        for (const Particle &q : fx.ps)
          if (q.kind == Fx::LEAF && q.rot >= 100 && len(q.p - spot) < 14) lie += fabsf(q.p.y - W.ground(q.p.x, q.p.z, q.p.y + .1f).y) < .05f;
        check(lie > 3, fmt("%d leaves lie on the ground", lie));
      }
      workshop.take(id);
    }
    {  // far from where his skater stands, too
      Edit e = editor.alive.had[AM_STEAM];
      e.p = spot + vec3{130, 0, 0}, e.p.y = W.ground(e.p.x, e.p.z, 60).y;
      const int id = workshop.set(e);
      T.aim(e.p), T.frames(180);
      check(near(e.p, 9) > 8, fmt("whoever builds sees what is where he looks: %d", near(e.p, 9)));
      workshop.take(id);
      T.aim(spot), T.frames(180);
    }
    // The strongest that may stand together, and a crash in it.
    Edit e = editor.alive.had[AM_STEAM];
    e.amount = 400;
    std::vector<int> ids;
    for (int i = 0; i < 4; i++) e.p = spot + vec3{(float)i, 0, 0}, ids.push_back(workshop.set(e));
    e.what = AM_LEAVES, e.radius = 40, e.amount = 100;
    for (const vec3 by : {vec3{70, 0, 0}, vec3{-70, 0, 0}, vec3{0, 0, 70}, vec3{0, 0, -70}})
      for (int i = 0; i < 16; i++) e.p = spot + by, ids.push_back(workshop.set(e));
    T.frames(600);
    const size_t full = fx.ps.size();
    check(full < 5200 - 600, fmt("there is room left for a crash: %d of 5200 in use", (int)full));
    fx.explode(spot + vec3{0, 1, 0}, 1);
    check(fx.ps.size() > full + 250, "and it is all there");
    for (int id : ids)
      if (id) workshop.take(id);
    T.frames(2);
  }
  // One of the city: switched off, on again, and changed.
  void ofCity() {
    if (editor.group != Editor::AMBIENT) tool(), T.frames(2);
    if (editor.full) T.tap(K_AIM);
    int tried = 0;
    for (int kind : {2, 0, 4, 1}) {
      const Emitter *best = nullptr;
      const vec3 h = homePoint();
      for (size_t i = 0; i < W.cityEmits; i++)
        if (const Emitter &q = W.emit[i]; q.kind == kind && (!best || len2(q.p - h) < len2(best->p - h))) best = &q;
      if (!best) continue;
      const Emitter q = *best;
      Edit e;
      check(cityEffect(q, e), "it can be pointed at");
      const std::string n = AMBIENTS[e.what].name + std::string(" of the city: ");
      editor.eye = e.p + vec3{-4, 6, 0};
      wait(e.p);
      T.aim(e.p + vec3{0, .5f, 0}, {-2.5f, 4, 1});
      if (!editor.under.on || !editor.under.city || len(editor.under.e.p - e.p) > .01f) {
        printf("%s at %.1f %.1f %.1f cannot be seen from there\n", n.c_str(), e.p.x, e.p.y, e.p.z);
        continue;
      }
      tried++;
      auto there = [&] {
        int c = 0;
        for (size_t i = 0; i < W.cityEmits; i++) c += len(W.emit[i].p - q.p) < .001f && W.emit[i].kind == kind;
        return c;
      };
      const int all = there();  // now and then two tiles have the same one
      check(all > 0, n + "it is there");
      T.photo(fmt("ambient-city-%d", kind).c_str());
      T.tap(K_X);
      check(!there() && gLevel.list.size() == 1 && gLevel.list[0].kind == ED_HIDE_AMBIENT, n + "X switches it off");
      check(!Editor::lost(), n + "and that is not in vain");
      T.frames(2);
      check(editor.under.on && editor.under.hidden, n + "its place can still be pointed at");
      Level back;
      std::string why;
      check(Level::parse(gLevel.text(), back, why) && back.list == gLevel.list, n + "it is in the file");
      // Away and back: the tile is built anew.
      const int ver = W.version;
      T.aim(e.p + vec3{900, 40, 500}), wait(e.p + vec3{900, 40, 500}), T.frames(60);
      T.aim(e.p + vec3{0, .5f, 0}, {-2.5f, 4, 1}), wait(e.p), T.frames(4);
      check(W.version != ver && !there(), n + "it stays off when its tile is loaded again");
      T.tap(K_X);
      check(there() == all && gLevel.list.empty(), n + "X again brings it back");
      T.frames(2);
      T.tap(K_FIRE);
      check(editor.full && editor.pinned && editor.city && editor.hand.kind == ED_AMBIENT, n + "a click selects it");
      if (AMBIENTS[e.what].hi) T.tap(K_HARD);
      T.tap(K_METHOD);
      T.tap(K_FIRE);
      check(!there() && gLevel.list.size() == 2 && W.ambient.size() == 1 && len(W.ambient[0].p - e.p) < .01f && W.ambient[0].from == 1,
          n + "changed, it is one of the level in its place");
      T.tap(K_T);
      check(there() == all && gLevel.list.empty(), n + "and T takes back both at once");
    }
    check(tried >= (gCity == NEW_YORK ? 3 : 0), fmt("%d kinds of the city's own were tried", tried));
  }
  // Puts one down with the keys of a player and gives what the level has got.
  Edit put(int what, vec3 p) {
    choose(what);
    T.aim(p);
    T.tap(K_FIRE);
    T.tap(K_AIM);
    if (W.ambient.empty()) return check(false, std::string("he has put it down: ") + AMBIENTS[what].name), Edit();
    return W.ambient.back();
  }
  void clean() {
    while (!W.ambient.empty()) workshop.take(W.ambient.back().id);
    T.frames(3);
  }
  static int birds(const Edit &e, bool ground = true) {
    int n = 0;
    for (const Life::Bird &b : life.bird) n += b.flock == e.id && b.st >= 0 && (!ground || (b.st == 0 && len(flat(b.p - e.p)) < e.radius + 2.5f));
    return n;
  }
  void flocks() {
    gEnv.hour = 13, gEnv.rain = 0;
    clean();
    editor.alive = AmbientTool();
    const vec3 at = spot + vec3{3, 0, 2};
    const Edit e = put(AM_PIGEONS, at);
    T.frames(60 * 25);
    int most = 0;
    for (int i = 0; i < 40; i++) T.frames(30), most = std::max(most, birds(e));  // now and then somebody walks through and they fly up
    check(birds(e, false) == e.amount && most >= e.amount - 1, fmt("%d of %d pigeons came to where they were put, and %d were on the ground there", birds(e,
        false), e.amount, most));
    Edit to = e;
    to.p = spot + vec3{-9, 0, -1}, to.p.y = W.ground(to.p.x, to.p.z, spot.y + 1).y, to.amount = 9;
    check(workshop.set(to), "it can be moved");
    T.frames(60 * 20);
    most = 0;
    for (int i = 0; i < 40; i++) T.frames(30), most = std::max(most, birds(to));
    check(birds(to, false) == 9 && most >= 7, fmt("then they are there: %d, on the ground %d", birds(to, false), most));
    to.from = 14, to.to = 15;
    workshop.set(to);
    T.frames(60 * 4);
    check(!birds(to, false), "outside their hours they belong to no flock");
    workshop.set((to.from = to.to = 0, to));
    T.frames(60);
    check(birds(to, false) == 9, "and in them they do again");
    gEnv.hour = 1;
    T.aim(spot + vec3{400, 30, 0}), T.frames(130), T.aim(spot), T.frames(130);
    check(!birds(to, false), "nor is there one at night");
    gEnv.hour = 13;
    clean();
    T.frames(60);
    int left = 0;
    for (const Life::Bird &b : life.bird) left += b.flock != 0;
    check(!left, fmt("taken away: %d birds still think that they belong there", left));
  }
  static std::vector<int> group(int id) {
    std::vector<int> o;
    for (int i = 0; i < NPC_N; i++)
      if (life.npc[i].on && life.npc[i].edit == id) o.push_back(i);
    return o;
  }
  void people() {
    for (int what = AM_TALK; what <= AM_DANCE; what++) {
      const std::string n = AMBIENTS[what].name + std::string(": ");
      const Edit e = put(what, spot);
      T.frames(20);
      std::vector<int> g = group(e.id);
      check((int)g.size() == e.amount, n + fmt("%d of %d are there at once", (int)g.size(), e.amount));
      T.frames(300);
      g = group(e.id);
      int near_ = 0, dances = 0, photos = 0;
      for (int i : g) {
        const Life::Npc &q = life.npc[i];
        near_ += len(flat(q.p - e.p)) < std::max(e.radius, 1.1f) + 1 && fabsf(q.p.y - e.p.y) < .6f;
        dances += q.hold == HD_DANCE, photos += q.hold == HD_CAMERA;
        for (int k : g) check(k == i || len(flat(q.p - life.npc[k].p)) > .3f, n + "nobody stands in another");
      }
      check(near_ == e.amount, n + fmt("%d of them stand where they belong", near_));
      check(what != AM_DANCE || dances == 1, n + "one dances");
      check(what != AM_PHOTO || photos >= 1, n + "one takes pictures");
      if (what == AM_WATCH && !g.empty()) {
        const int i = g[0];
        life.flee(i, life.npc[i].p + vec3{1, 0, 0}, 3);
        check(life.npc[i].mode != Life::M_STAND, "somebody is frightened");
        T.frames(60 * 12);  // he is on his way back. Whoever is held up there does not settle where he stands
        if (const Life::Npc &q = life.npc[i]; q.on && q.edit == e.id && q.mode == Life::M_STAND) {
          const vec3 home = q.home;
          life.unstick(life.npc[i], i);
          check(len(q.home - home) < .01f, n + "whoever is held up keeps his place");
        }
        T.frames(60 * 40);
        g = group(e.id);
        near_ = 0;
        for (int k : g) near_ += life.npc[k].mode == Life::M_STAND && len(flat(life.npc[k].p - e.p)) < e.radius + 1;
        if (near_ != e.amount) {
          const Life::Npc &q = life.npc[i];
          printf("  %d are left. He who was frightened: there %d, mode %d, of group %d, "
                 "%.1f m from his place, that %.1f m from the group\n", (int)g.size(), (int)q.on, (int)q.mode,
                 q.edit, len(flat(q.p - q.home)), len(flat(q.home - e.p)));
        }
        check(near_ == e.amount, n + fmt("and after a while all %d are back: %d", e.amount, near_));
        // Taken away while one of them runs: he goes on running, the others go.
        life.flee(g[0], life.npc[g[0]].p + vec3{1, 0, 0}, 5);
        T.frames(30);
        const int who = life.npc[g[0]].id;
        workshop.take(e.id);
        T.frames(3);
        check(group(e.id).empty() && life.npc[g[0]].on && life.npc[g[0]].id == who, n + "who is running stays when the group is taken away");
        continue;
      }
      if (what == AM_WAIT) {  // by the clock
        Edit h = e;
        h.from = 14, h.to = 15;
        workshop.set(h);
        T.frames(130);
        check(group(e.id).empty(), n + "nobody before the hour");
        T.aim(spot + vec3{0, 0, 60}, {-4, 3, 40});
        gEnv.hour = 14.1f;
        T.frames(130);
        T.aim(spot);
        T.frames(10);
        check((int)group(e.id).size() == e.amount, n + fmt("in it they are there, %d", (int)group(e.id).size()));
        gEnv.hour = 15.1f;
        T.frames(130);
        check(group(e.id).empty(), n + "and later they go");
        gEnv.hour = 13;
      }
      workshop.take(e.id);
      T.frames(3);
      check(group(e.id).empty(), n + "taken away they are gone");
    }
    // All that a level may have, in one place.
    T.frames(130);
    int before = 0;
    for (int i = 0; i < personSlots(); i++) before += !life.npc[i].on;
    Edit e = editor.alive.had[AM_TALK];
    e.amount = 6;
    for (int i = 0; i < 4; i++) e.p = spot + vec3{i * 4.f - 12, 0, 0}, e.p.y = W.ground(e.p.x, e.p.z, spot.y + 1).y, check(workshop.set(e), "24 people");
    auto all = [&] {
      size_t n = 0;
      for (const Edit &q : W.ambient) n += group(q.id).size();
      return (int)n;
    };
    for (int i = 0; i < 19 && all() < 24; i++) T.frames(60);
    int vacant = 0;
    for (int i = 0; i < personSlots(); i++) vacant += !life.npc[i].on;
    const int there = all();
    printf("%d people of a level in one place, and room for %d more; without them %d\n", there, vacant, before);
    check(there == 24, fmt("they are all there: %d", there));
    clean();
  }
  static int carOf(int id) {
    for (const PlacedCars::Held &h : placedCars.held)
      if (h.e.id == id) return h.car;
    return -1;
  }
  void parked() {
    vec3 at = spot;  // somewhere with room for it
    for (int i = 0; i < 400; i++) {
      Edit e = editor.alive.had[AM_CAR];
      vec3 p;
      e.p = spot + yawDir(i * 2.4f) * (3 + i * .05f), e.p.y = W.ground(e.p.x, e.p.z, spot.y + 1).y;
      if (PlacedCars::room(e, p)) {
        at = e.p;
        break;
      }
    }
    editor.alive.had[AM_CAR].yaw = 0;
    choose(AM_CAR);
    while (editor.hand.car != VK_COMPACT) T.tap(K_HARD);
    editor.hand.yaw = 0;
    T.aim(at);
    T.tap(K_FIRE), T.tap(K_AIM);
    if (W.ambient.empty()) return check(false, "a car can be put down");
    const Edit e = W.ambient.back();
    T.frames(60);
    const int car = carOf(e.id);
    if (car < 0) return check(false, "it stands there");
    check(cars.v[car].kind == VK_COMPACT && len(flat(cars.v[car].p - e.p)) < .4f && fabsf(cars.v[car].p.y - e.p.y) < 1.2f, "it is that car, and it is there");
    T.photo("ambient-car");
    // Changed: the other one goes.
    Edit to = e;
    to.car = VK_SCOOTER;
    workshop.set(to);
    T.frames(5);
    const int second = carOf(e.id);
    check(second >= 0 && cars.v[second].kind == VK_SCOOTER, "changed, it is a scooter");
    int there = 0;
    for (const Vehicle &v : cars.v) there += v.on && len(flat(v.p - e.p)) < 1;
    check(there == 1, fmt("and only that: %d", there));
    workshop.set(e);
    T.frames(5);
    // Somebody takes it, and it is moved and taken away meanwhile.
    T.swap();
    gSeat->player->toFoot(e.p + vec3{0, 0, 2.5f}, 0);
    T.frames(10);
    const int mine = carOf(e.id);
    if (mine < 0) return check(false, "it is there to be taken");
    gSeat->player->target = mine;
    gSeat->player->takeWheel();
    T.frames(60);
    check(gSeat->hero.veh == mine && carOf(e.id) < 0, "he sits in it, and it is the level's no more");
    const vec3 was = cars.v[mine].p;
    to = e, to.p += vec3{0, 0, 9};
    workshop.set(to);
    T.frames(60);
    check(gSeat->hero.veh == mine && cars.v[mine].on && len(cars.v[mine].p - was) < 1, "the edit is moved, and he stays where he is");
    workshop.take(e.id);
    T.frames(150);
    check(gSeat->hero.veh == mine && cars.v[mine].on, "taken away, and he still sits in it");
    check(placedCars.held.empty(), "nothing is left of it");
    gSeat->player->exit();
    T.frames(120);
    if (gSeat->hero.veh >= 0) gSeat->player->toFoot(spot, 0);
    cars.remove(mine);
    T.swap();
    T.frames(20);
    check(game.mode == Game::EDIT, "he builds again");
    clean();
  }
  void heard() {
    gAmbientHour = -1;
    for (int what = AM_BIRDSONG; what <= AM_WORKS; what++) {
      const Edit e = put(what, spot);
      T.tap(K_2), T.tap(K_AIM);
      auto at = [&](float d) {
        Scene o;
        o.birds = o.crowd = o.gulls = o.water = o.crickets = o.works = 0;
        ears.placed(o, spot + vec3{d, 0, 0}, 1);
        return what == AM_BIRDSONG ? o.birds : what == AM_VOICES ? o.crowd : what == AM_GULLS ? o.gulls : what == AM_WAVES ? o.water : what == AM_CRICKETS ?
            o.crickets : o.works;
      };
      check(at(2) > .15f && at(e.radius * .6f) < at(2) && at(e.radius * .6f) > 0 && at(e.radius + 1) == 0,
          std::string(AMBIENTS[what].name) + " is heard near it, less further off, and not at all outside");
      Edit h = e;
      h.from = 1, h.to = 2;
      workshop.set(h);
      T.frames(21);
      check(at(2) == 0, std::string(AMBIENTS[what].name) + " is silent outside its hours");
      workshop.take(e.id);
    }
    std::vector<float> L(735), Rt(735);
    auto sound = [&] {
      snd.Mixer::render(L.data(), Rt.data(), (int)L.size());
      for (size_t i = 0; i < L.size(); i++)
        if (!(fabsf(L[i]) < 8 && fabsf(Rt[i]) < 8)) return false;
      return true;
    };
    Edit e = editor.alive.had[AM_WORKS];
    for (int what = AM_BIRDSONG; what <= AM_WORKS; what++) e.what = what, e.amount = 200, e.p = spot, check(workshop.set(e), "all of them at once");
    for (int i = 0; i < 120; i++) {
      T.frames(1);
      game.mix();
      check(sound(), "all of them together are a number and not too loud");
    }
    clean();
  }
  void streets() {
    const vec3 far_ = spot;
    gEnv.hour = 13;
    T.aim(spot);
    T.frames(30);
    gEnv.hour = 13, life.poolAt = {1e6f, 0, 1e6f};  // the streets are weighed now, and at the same hour again below
    T.frames(2);
    const float was = Life::bustle(far_), want = life.wantIn;
    choose(AM_BUSY);
    for (int i = 0; i < 40; i++) T.tap(K_HARD);
    T.aim(spot), T.tap(K_FIRE), T.tap(K_AIM);
    T.frames(5);
    check(fabsf(W.busy(spot) - 4) < .01f && fabsf(Life::bustle(far_) / was - 4) < .05f && W.busy(spot + vec3{70, 0, 0}) == 1,
        "four times as busy there, and as always outside");
    const float more = life.wantIn;
    clean();
    choose(AM_QUIET);
    for (int i = 0; i < 12; i++) T.tap(K_HEEL);
    gSeat->in.down[K_IMP] = true;
    T.frames(400);
    gSeat->in.down[K_IMP] = false;
    check(editor.hand.radius == 200 && editor.hand.amount == 0, "as quiet as it gets, and as wide");
    T.aim(spot), T.tap(K_FIRE), T.tap(K_AIM);
    T.frames(5);
    const float none = life.wantIn;
    printf("around him: %.1f people, in a busy street %.1f, in an empty one %.1f\n", want, more, none);
    check(want == 0 ? none == 0 : more > want + .5f || want > 55, "more people are wanted");
    check(none < .5f * want || want == 0, "and hardly any");
    float cars_ = 0;
    std::vector<int> ln;
    gMap.around(spot, 60, ln);
    for (int id : ln) cars_ += traffic.density(id);
    gEnv.hour = 13;
    clean();
    float before = 0;
    for (int id : ln) before += traffic.density(id);
    check(ln.empty() || before == 0 || cars_ < before * .6f, fmt("nor cars: %.4f, else %.4f", cars_, before));
    T.frames(5);
    check(W.areas.empty() && fabsf(life.wantIn - want) < .03f * want + .01f, fmt("without them it is as before: %.2f and %.2f", life.wantIn, want));
  }
  // Several build: whoever hears of every change ends up with the same.
  void together() {
    Level copy = gLevel;
    workshop.open = true;
    gSeats[1].name = "ANN", gSeats[1].here = true;
    const auto may = building.may;
    building.may = MAY_ALL;
    workshop.news.clear();
    Rng r(9);
    bool sense = true;
    int done = 0;
    for (int i = 0; i < 200; i++) {
      Edit e = some(r, r.i(AM_N));
      if (!W.ambient.empty() && r.i(3) == 0) e.id = W.ambient[(size_t)r.i((int)W.ambient.size())].id;
      if (e.id && r.i(2))
        done += BuildingTest::change(1, {Building::take(e.id)}).id != 0;
      else
        done += BuildingTest::change(1, {Building::set(e)}).id != 0;
      BuildingTest::tell(copy, sense);
    }
    check(done > 100 && sense && copy.list == gLevel.list, fmt("%d changes of a guest, and everybody has the same", done));
    building.may = may;
    gSeats[1].here = false;
    workshop.open = false;
    while (!gLevel.list.empty()) workshop.take(gLevel.list.back().id);
    T.frames(3);
  }
  void pictures() {
    if (T.shots.empty()) return;
    auto add = [&](int what, vec3 p, int amount = 0, float radius = 0, float yaw = 0, int hue = 0) {
      Edit e = editor.alive.had[what];
      e.p = p, e.p.y = W.ground(p.x, p.z, p.y + 1).y, e.yaw = yaw, e.hue = hue;
      if (amount) e.amount = amount;
      if (radius > 0) e.radius = radius;
      if (what == AM_LIGHT) e.p.y += 2.6f;
      check(workshop.set(e), fmt("for a picture: %s", workshop.why ? workshop.why : ""));
    };
    editor.alive = AmbientTool();
    const vec3 q = spot;
    add(AM_PIGEONS, q + vec3{2, 0, 2}, 9), add(AM_TALK, q + vec3{5, 0, -1}, 4), add(AM_DANCE, q + vec3{9, 0, 3}, 6, 2), add(AM_PHOTO, q + vec3{6, 0, 6}, 2,
        .6f, -.4f);
    add(AM_LEAVES, q + vec3{6, 0, 2}, 200, 9), add(AM_CAR, q + vec3{13, 0, -4}, 0, 0, .3f), add(AM_FOUNTAIN, q + vec3{12, 0, 6}), add(AM_WAIT, q + vec3{1, 0,
        -5}, 3);
    if (editor.group != Editor::AMBIENT) tool(), T.frames(2);
    if (editor.full) T.tap(K_AIM);
    T.aim(q + vec3{6, 1, 1}, {-11, 5, 2});
    T.frames(60 * 14);
    T.photo("ambient-square-marks");
    T.aim(q + vec3{9, W.ambient[2].p.y - q.y + .5f, 3}, {-6, 3.5f, 1});
    T.tap(K_FIRE);
    T.photo("ambient-square-selected");
    T.tap(K_AIM);
    T.tap(K_2), T.tap(K_AIM);
    T.aim(q + vec3{6, .8f, 1}, {-9, 2.5f, 2});
    T.photo("ambient-square");
    clean();
    // By night.
    gEnv.hour = 23.5f;
    add(AM_STEAM, q + vec3{3, 0, 0}, 300, .8f), add(AM_STEAM, q + vec3{9, 0, 2}, 200, .4f), add(AM_LIGHT, q + vec3{5, 0, 3}, 150, 9, 0, 7), add(AM_SMOKE,
        q + vec3{14, 0, -2}, 150);
    add(AM_LIGHT, q + vec3{1, 0, -3}, 150, 9, 0, 8), add(AM_LIGHT, q + vec3{12, 0, 0}, 150, 12, 0, 3), add(AM_HYDRANT, q + vec3{8, 0, -4}, 0, 0, 1.2f);
    T.frames(60 * 8);
    T.aim(q + vec3{7, 1, 0}, {-10, 2.2f, 1});
    T.frames(60);
    T.photo("ambient-night");
    tool(), T.frames(4), T.tap(K_AIM);
    DeskEvent tab;
    tab.kind = DeskEvent::KEY_DOWN, tab.code = 48;
    editor.event(tab);
    T.frames(30);
    T.photo("ambient-catalogue");
    tab.kind = DeskEvent::KEY_UP;
    editor.event(tab);
    clean();
    if (cellLand() && gCity != OWN_MAP) alley();
    gEnv.hour = 13;
  }
  // A lane between two walls, by night.
  void alley() {
    const vec3 mid{145, 12, 90};
    T.aim(mid, {-7, 9, 0}), wait(mid);
    for (float x = 70; x < 225; x += 1.5f)
      for (float z = 5; z < 175; z += 1.5f) {
        const vec3 p{x, terrainY(x, z), z}, at = p + vec3{0, 2, 0};
        if (fabsf(W.ground(x, z, p.y + 1).y - p.y) > .3f) continue;
        for (const vec3 f : {vec3{1, 0, 0}, vec3{0, 0, 1}}) {
          const vec3 s{-f.z, 0, f.x};
          const float a = W.ray(at, s, 9), b = W.ray(at, s * -1.f, 9);
          if (a + b > 7 || a < 1.8f || b < 1.8f || W.ray(at, f, 30) < 29 || W.ray(at, f * -1.f, 12) < 11) continue;
          auto add = [&](int what, float on, float up, int amount, float radius, int hue) {
            Edit e = editor.alive.had[what];
            e.p = p + f * on + s * ((a - b) * .5f) + vec3{0, up, 0}, e.p.y = W.ground(e.p.x, e.p.z, p.y + 1).y + up, e.amount = amount, e.radius = radius,
                e.hue = hue;
            workshop.set(e);
          };
          add(AM_STEAM, 5, 0, 200, .4f, 0), add(AM_STEAM, 14, 0, 300, .8f, 0), add(AM_LIGHT, 4, 3, 100, 9, 6), add(AM_LIGHT, 15, 3, 120, 11, 2), add(AM_TALK,
              9, 0, 3, .7f, 0);
          T.aim(p + f * 8.f + vec3{0, 1.6f, 0}, f * -10.f + vec3{0, .8f, 0});
          wait(p);
          T.frames(60 * 8);
          T.photo("ambient-alley");
          return clean();
        }
      }
    printf("no lane was found for a picture\n");
  }
  // Somebody else is here, far from whoever builds: he has the birds and people of the level about him too. The last test: the rules for several stay.
  void others_() {
    gEnv.hour = 13, gEnv.rain = 0;
    T.aim(spot);
    vec3 at = spot;
    auto road = [](vec3 p) {  // a car may stand there, and then nobody else does
      std::vector<int> lanes;
      vec3 q;
      gMap.around(p, 12, lanes);
      return std::any_of(lanes.begin(), lanes.end(), [&](int id) { return nearWay(gMap.lane[id].p, p, 6, q); });
    };
    for (int i = 0; i < 400; i++) {  // a free place, 125 m away or more, beside the roads
      const vec3 p = spot + yawDir((float)i * 2.4f) * (125 + (float)i * .1f), q{p.x, W.ground(p.x, p.z, spot.y + 6).y, p.z};
      if (fabsf(q.y - spot.y) < 6 && q.y > waterY(q.x, q.z) + .2f && !Life::blocked(q, 3) && !road(q)) {
        at = q;
        break;
      }
    }
    if (len(at - spot) < 100) return check(false, "there is a place for somebody else");
    Seat *s = sitDown(at);
    if (!s) return check(false, "there is a seat for him");
    T.frames(60);
    at = s->hero.p;
    Edit e = editor.alive.had[AM_TALK], b = editor.alive.had[AM_PIGEONS];
    e.p = at + vec3{2, 0, 0}, e.p.y = W.ground(e.p.x, e.p.z, at.y + 1).y, e.amount = 3, e.radius = .8f, e.from = e.to = 0;
    b.p = at + vec3{-4, 0, 1}, b.p.y = W.ground(b.p.x, b.p.z, at.y + 1).y, b.amount = 5, b.radius = 3, b.from = b.to = 0;
    e.id = workshop.set(e), b.id = workshop.set(b);
    check(e.id && b.id, "both are put down");
    T.frames(60 * 30);
    check((int)group(e.id).size() == 3, fmt("the people of the level are about him: %d", (int)group(e.id).size()));
    check(birds(b, false) == 5, fmt("and so are the birds: %d", birds(b, false)));
    int seen_ = 0;
    for (int i : group(e.id)) seen_ += game.shown.npc[i].id >= 0 && len(game.shown.npc[i].p - e.p) < 4;
    check(seen_ == 3, fmt("they are in what is sent to guests: %d", seen_));
    clean();
    check(group(e.id).empty(), "and they go when they are taken away");
    standUp(*s);
    T.frames(30);
  }
  void end() {
    check(glGetError() == GL_NO_ERROR, "no OpenGL error");
    W.shut();
    for (const char *d : {"/levels", "/maps", ""}) {
      for (const std::string &f : disk::list(T.dir + d)) disk::drop(T.dir + d + "/" + f);
      remove((T.dir + d).c_str());
    }
  }
};
static void testAmbient(int seed) {
  AmbientTest A;
  AmbientTest::file(seed);
  if (!A.begin(seed)) return;
  for (int i = 0; i < AM_N; i++) A.each(i);
  A.others();
  A.effects();
  A.ofCity();
  A.flocks();
  A.people();
  A.parked();
  A.heard();
  A.streets();
  A.together();
  A.pictures();
  A.others_();
  A.end();
}
