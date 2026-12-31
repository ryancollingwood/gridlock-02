// A tunnel, and the tools for blocks on land and for land on blocks, with the keys of a player: see docs/BLOCKS_AND_LAND.md.
struct AcrossTest : TouchTest {
  using TouchTest::TouchTest;
  MapTool &k = editor.map;
  vec3 p;     // the middle of an open place
  float y0 = 0;
  static float land(vec3 q) { return m().land(q.x, q.z); }
  static int cover(vec3 q) { return Tunnel::cover(m(), (size_t)m().cz(q.z) * m().GX + m().cx(q.x)) & 15; }
  static int top(vec3 q) { return BlockStrokes::top(m(), m().cx(q.x), m().cz(q.z)); }
  vec3 at(float x, float z, float up = 0) const { return {p.x + x, y0 + up, p.z + z}; }
  void click(vec3 q, vec3 from) { T.aim(q, from), T.tap(K_FIRE), settle(); }
  void turn(bool on) {
    check(T.stroke(41) && k.turned == on, std::string("; turns the tool round: ") + editor.chosenName());
    T.frames(1);
  }
  // Everything that one can see or walk on. MapRoom::sum also counts how much room there is for decks, which stays when they go.
  static uint32_t all() {
    uint32_t h = 2166136261u;
    auto add = [&](float v) { h = (h ^ (uint32_t)(int)lroundf(v * 64)) * 16777619u; };
    for (int j = 0; j < m().GZ; j++)
      for (int i = 0; i < m().GX; i++) {
        const size_t c = (size_t)j * m().GX + i;
        float y;
        uint8_t o;
        Decks::get(m(), i, j, y, o);
        for (float v : {m().y[c], (float)m().flag[c], m().base[c], (float)m().under[c], y, (float)o, m().deckAt(i, j) ? m().deckY(i, j) : -99.f}) add(v);
        for (const CellMap::Columns *v : {&m().stand, &m().thin})
          for (uint32_t n = v->first[c]; n < v->first[c + 1]; n++) add(v->run[n].a), add(v->run[n].b), add(v->run[n].m);
      }
    return h;
  }
  // Something is done, and taken back: the map is what it was. And done again: it is what it became.
  template <class F>
  void both(const char *what, F &&f) {
    const uint32_t a = all();
    f();
    const uint32_t b = all();
    check(a != b, std::string(what) + " changes the map: " + editor.say);
    check(now(undo) && all() == a, std::string(what) + " can be taken back: " + why);
    check(now(redo) && all() == b, std::string(what) + " can be done again: " + why);
    settle();
  }
  void hill() {
    Stroke q;
    q.tool = Stroke::LEVEL, q.p = q.q = at(0, 0, 12), q.R = 26, q.amount = 1;
    MapStep s;
    s.what = MapStep::STROKES, s.id = 1, s.dab.assign(30, q);  // so often, so that its top is flat nearly to the edge
    check(now(s), "there can be a hill: " + why), settle();
  }
  // Straight on for so many seconds; the lowest and the highest that he was.
  vec2 walk(vec3 from, float yaw, float seconds, bool jumps = false) {
    gSeat->player->toFoot(from, yaw);
    gSeat->in = Input();
    vec2 o{1e9f, -1e9f};
    for (int n = 0; n < seconds * 60; n++) {
      mcam.yaw = cam.yaw = yaw, gSeat->hero.look = yawDir(yaw);
      gSeat->in.down[K_UP] = true;
      gSeat->in.hit[K_OLLIE] = jumps && n % 40 == 0, gSeat->in.down[K_OLLIE] = jumps && n % 40 < 5;
      playOn(1);
      o.x = std::min(o.x, gSeat->hero.p.y), o.y = std::max(o.y, gSeat->hero.p.y);
    }
    gSeat->in = Input();
    return o;
  }
  void tunnel() {
    ware(Editor::LAND, "Tunnel");
    check(!k.turned && T.stroke(41) && !k.turned, "a tunnel has nothing to turn round");
    k.R = 5;
    T.aim(at(-29, 0), {-6, 5, 1}), T.tap(K_OLLIE);
    check(k.locked, "SPACE locks the height of its floor");
    k.lock = y0;
    both("a tunnel", [&] {
      T.tap(K_FIRE);
      check(k.p.size() == 1, "the first click says where it begins");
      T.aim(at(29, 0), {6, 5, 1});
      check(k.boring(at(29, 0)).no == nullptr, std::string("the second one can end it: ") + (k.boring(at(29, 0)).no ? k.boring(at(29, 0)).no : ""));
      T.look("across-plan");
      T.tap(K_FIRE), settle();
    });
    int roof = 0;
    for (int x = -29; x <= 29; x++) {
      const vec3 q = at((float)x, 0);
      check(fabsf(land(q) - y0) < .6f, fmt("its floor is level at %d: %.2f", x, land(q) - y0));
      if (const float d = m().deck(q.x, q.z); d > -99) roof++, check(d - CellMap::DECK - land(q) >= Tunnel::ROOM - .01f && m().roofAt(m().cx(q.x),
          m().cz(q.z)), "one can stand under its roof");
    }
    check(roof > 25, fmt("%d m of it lie under the hill", roof));
    wait(p);
    T.aim(at(-24, 0, 2), {-12, 2, 3}), T.look("across-portal");
    T.aim(at(10, 0, 2), {-12, 0, 0}), T.look("across-inside");
    T.aim(at(0, 0, 12), {-22, 10, 14}), T.look("across-hill");
    T.swap();
    const vec2 in = walk(at(-29, 0), 0, 16);
    check(gSeat->hero.p.x > p.x + 24 && in.y < y0 + 1.5f, fmt("he walks through: to %.1f, never higher than %.1f", gSeat->hero.p.x - p.x, in.y - y0));
    const vec2 over = walk(at(-12, 0, 12), 0, 5);
    check(over.x > y0 + 11, fmt("and over it: never lower than %.1f", over.x - y0));
    walk(at(0, 0), PI / 2, 4);  // against its wall
    check(gSeat->hero.p.z < p.z + 5.6f && gSeat->hero.p.y < y0 + 1.5f, fmt("its wall holds him: %.1f, %.1f up", gSeat->hero.p.z - p.z, gSeat->hero.p.y - y0));
    T.swap();
    MapStep s = MapStep::tunnel(at(0, -20), at(0, 20), 3, MC_STONE);
    check(now(s), "another one can cross it: " + why);
    check(now(undo), "and go again: " + why);
    s.what = MapStep::ROAD, s.id = 0, s.type = 1, s.p = {{p.x - 45, p.z}, {p.x + 45, p.z}};
    check(!now(s), "a street does not fit in: " + why);
    streets();
    s = MapStep::tunnel(at(0, -20), at(0, 20), 3, MC_STONE);
    s.p[2] = {y0 + 9, y0 + 9};
    check(!now(s), "but not close above it: " + why);
    // Somebody builds in it: it stays, whole.
    s = MapStep::tunnel(at(0, -20, -1), at(0, 20, -1), 3, MC_STONE);
    check(now(s, 1), "somebody else digs through it, a metre deeper: " + why);
    const uint32_t sum = MapRoom::sum();
    check(!now(undo) && MapRoom::sum() == sum, "then it does not go in part: " + why);
    check(now(undo, 1), "he takes his own back: " + why);
  }
  // A wide tunnel somewhere else, with one street in it and one over it.
  void streets() {
    const float x = -170, z = 150;
    const uint32_t sum = all();
    std::string no;
    int n = 0, any = 0;
    for (const std::string &t : {fmt("stroke level %.0f 11 %.0f wide 80 by 1", x, z), fmt("stroke ramp %.0f 4 %.0f to %.0f 11 %.0f wide 60 by 1", x,
        z - 50 - 40, x, z - 25),
                                 fmt("stroke level %.0f 11 %.0f wide 70 by 1", x, z), fmt("tunnel %.0f 4 %.0f to %.0f 4 %.0f wide 24", x - 44, z, x + 44, z),
                                 fmt("high-road street %.0f 11 %.0f set %.0f 11 %.0f set", x, z - 28, x, z + 28), fmt("road street %.0f %.0f %.0f %.0f",
                                     x - 55, z, x + 55, z)}) {
      MapStep s;
      check(StepLines::read(m(), t, s, any, no) && now(s), t + ": " + no + why), n++;
    }
    int roof = 0;
    for (int i = -25; i <= 25; i++)
      for (int k = -9; k <= 9; k++) {
        const float a = m().land(x + i, z + k), b = m().deck(x + i, z + k);
        if (b < -99) continue;
        roof++;
        check(fabsf(a - 4) < .4f && b > 10.5f, fmt("the floor lies at 4 m and the roof at 11 at %d %d: %.2f %.2f", i, k, a, b));
      }
    check(roof > 500, "both of them are there");
    wait({x, 4, z});
    T.aim({x - 40, 6, z}, {-14, 5, 6}), T.look("across-streets");
    for (; n; n--) check(now(undo), "all of it can go again: " + why);
    check(all() == sum, "and nothing is left of it");
    settle(), wait(p);
  }
  void blocksOnLand() {
    ware(Editor::BLOCKS, "Cut a box");
    turn(true);
    check(k.earthy() && !k.molds(), "it works on land");
    k.locked = false, k.cut = {6, 2, 6}, k.cutLift = 0;
    both("a box cut out of land", [&] { click(at(-12, -14, 12), {-5, 6, 1}); });
    check(land(at(-12, -14)) <= y0 + 10.6f && land(at(-12, -14)) >= y0 + 9.4f, fmt("it is 2 m deep: %.2f", land(at(-12, -14)) - y0));
    T.aim(at(-12, -14, 10), {-9, 9, 3}), T.look("across-cut");
    ware(Editor::BLOCKS, "Close a hole");
    check(k.turned, "the other tools of this kind stay turned round");
    both("closing the pit", [&] { click(at(-12, -14, 10), {-1, 9, 0}); });
    check(land(at(-12, -14)) > y0 + 11.5f, fmt("the pit is full: %.2f", land(at(-12, -14)) - y0));
    click(at(-12, 14, 12), {-5, 6, 1});
    check(!editor.say.empty(), "where there is none he hears it");
    ware(Editor::BLOCKS, "Add a box");
    k.cut = {4, 3, 4};
    both("a box of land", [&] { click(at(10, 14, 12), {-5, 6, 1}); });
    check(fabsf(land(at(10, 14)) - y0 - 15) < .6f, fmt("it is 3 m high: %.2f", land(at(10, 14)) - y0));
    ware(Editor::BLOCKS, "Paint a box");
    for (int n = 0; n < 9 && k.cover() != MC_DIRT; n++) T.stroke(30);
    check(k.cover() == MC_DIRT, "] goes through the kinds of ground");
    both("painting land in a box", [&] { click(at(-6, 12, 12), {-5, 6, 1}); });
    check(cover(at(-6, 12)) == MC_DIRT, "it is earth now");
    ware(Editor::BLOCKS, "Single blocks");
    const float was = land(at(4, -16));
    k.soil = -1;
    both("a cell of land", [&] { click(at(4, -16, 12), {-5, 6, 1}); });
    check(fabsf(land(at(4, -16)) - was - 1) < .05f, fmt("one cell is a metre higher: %.2f", land(at(4, -16)) - was));
    T.aim(at(6, 6, 12), {-5, 6, 1});
    k.soil = 3;
    T.aim(at(-6, 12, 12), {-5, 6, 1}), T.tap(K_ENTER);
    check(k.cover() == MC_DIRT, "F takes the ground under the cross");
    check(!k.turnRound() && !k.turned, "and it can be turned back");
  }
  void landOnBlocks() {
    MapStep s;
    const vec3 b = at(14, -12, 12);
    // A wall of blocks on the hill, by the same text that anybody can write.
    std::string no;
    int sum = 0;
    const std::string text = fmt("add brick box %.1f %.1f wide 8 8 from %.1f to %.1f", b.x, b.z, y0 + 12, y0 + 16);
    check(StepLines::read(m(), text, s, sum, no) && now(s), "there can be blocks: " + no + why), settle();
    wait(b);  // Picking uses tile solids: the map change alone does not mean their rebuilt surfaces are ready.
    const int up = top(b);
    check(up > 0, "they stand there");
    ware(Editor::LAND, "Raise");
    turn(true);
    check(k.molds() && !k.earthy(), "it works on blocks");
    k.R = 2, k.power = 4, k.locked = false;
    for (int n = 0; n < 40 && k.stuff != MM_BRICK; n++) T.stroke(30);
    const vec3 high{b.x, m().Y0 + up * .5f, b.z};
    both("raising blocks", [&] {
      T.aim(high, {-6, 5, 1});
      T.hold(K_FIRE, 30), T.frames(2), settle();
    });
    wait(b);
    check(top(b) > up && top(b - vec3{3.5f, 0, 0}) == up, fmt("they are %d halves higher there, and only there", top(b) - up));
    T.aim({b.x, m().Y0 + top(b) * .5f, b.z}, {-9, 6, 5}), T.look("across-raised");
    ware(Editor::LAND, "Level");
    k.R = 5;
    both("levelling blocks", [&] {
      T.aim({b.x - 3, m().Y0 + top(b - vec3{3, 0, 0}) * .5f, b.z}, {-6, 5, 1});
      T.hold(K_FIRE, 20), T.frames(2), settle();
    });
    check(top(b) == up && top(b + vec3{3, 0, 0}) == up, fmt("they are level: %d and %d", top(b) - up, top(b + vec3{3, 0, 0}) - up));
    ware(Editor::LAND, "Slope");
    k.R = 1.5f;
    both("a slope of blocks", [&] {
      T.aim(at(14, 2, 12), {-5, 5, 1}), T.tap(K_FIRE);
      check(k.p.size() == 1, "it begins on the ground: " + editor.say);
      check(fabsf(k.p[0].y - y0 - 12) < .3f, fmt("on the roof of the tunnel, not on its floor: %.2f", k.p[0].y - y0));
      T.aim({b.x, m().Y0 + up * .5f, b.z + 3.5f}, {-4, 7, 1}), T.tap(K_FIRE), settle();
    });
    T.aim(at(14, -4, 14), {-9, 6, 6}), T.look("across-slope");
    int last = -1;
    for (float z = 1.5f; z > -7; z -= 1) {
      const int h = top(at(14, z));
      check(h >= last && (h > 0 || z > .6f), fmt("it rises all the way at %.1f", z));
      last = h;
    }
    check(last > 0 && abs(last - up) <= 3, fmt("up to the blocks: %d of %d", last, up));
    T.swap();
    walk(at(14, 3.5f, 12), -PI / 2, 6);
    printf("walking up the slope of blocks: %.1f m\n", gSeat->hero.p.y - y0 - 12);  // stairs of half a metre are too high for a step
    walk(at(14, 3.5f, 12), -PI / 2, 8, true);
    check(gSeat->hero.p.y > y0 + 15.5f, fmt("he gets up it by jumping: %.1f m", gSeat->hero.p.y - y0 - 12));
    T.swap();
    }
  // Each step as text, and read again: it has to be the same one.
  void text() {
    int kinds[MapStep::WHATS] = {};
    for (const auto &b : sent) {
      Reader in(b.data(), b.size());
      StepS q, o;
      pass(in, q);
      const std::string t = StepLines::text(m(), q.step);
      if (t.empty() && q.step.what > MapStep::AGAIN) continue;  // only computers say that to each other
      int sum = 0;
      std::string no;
      check(StepLines::read(m(), t.substr(0, t.find('\n')), o.step, sum, no), "it can be read: " + t + no);
      o.seat = q.seat;
      Writer w;
      pass(w, o);
      check(w.b == b, "and is the same: " + t + StepLines::text(m(), o.step));
      kinds[q.step.what]++;
    }
    check(kinds[MapStep::TUNNEL] && kinds[MapStep::EARTH] && kinds[MapStep::MOULD], "all three new kinds were done");
  }
  void run(int seed) {
    if (!begin(seed, "ACROSS", true)) return;
    p = {-169.5f, 0, .5f}, p.y = y0 = land(p);  // west of its streets: nothing but grass
    const CellMap start = m();
    record();
    hill(), wait(p);
    T.swap();
    check(game.mode == Game::EDIT, "he builds");
    tunnel();
    blocksOnLand();
    landOnBlocks();
    T.swap();
    file();
    text();
    gSeat->player->place(at(-60, 0), 0);  // on a second map nobody may stand where the roof comes
    repeat(start);
    end();
  }
};
static void testAcross(int seed) { AcrossTest(seed).run(seed); }
