// ---- the example level: one of everything that the level editor can do --------------------------------
// It is made here step by step, with the same steps as in the editor, so that nothing in it is against the rules, and written with
//   harness exemplar write <folder>
// into two files: a copy of Melbourne with changes to the land, streets and houses, and the level that lies on it. They are kept in examples/, and
//   harness exemplar
// looks whether those can still be opened and played. LOOK=<folder>: pictures. TIME=1: what the tiles cost.
#ifdef GRIDLOCK_LEVEL_MAPS
struct Exemplar {
  static constexpr uint64_t MAP = 0x6578616d706c6501, LEVEL = 0x6578616d706c6502;
  EditTest T;
  std::string why;
  int pull = 0, steps = 0;
  static CellMap &m() { return *gMapInUse.cells; }

  // ---- how it is made ----
  bool now(const char *what, const MapStep &s) {
    const bool ok = ReshapeTest::now(s, &why);
    steps += ok;
    return check(ok, std::string("map, ") + what + ": " + why), ok;
  }
  static vec3 at(float x, float z) { return {x, m().land(x, z), z}; }
  Stroke dab(int tool, vec3 p, float R, float amount = 1) {
    Stroke q;
    return q.tool = tool, q.p = q.q = p, q.R = R, q.amount = amount, q;
  }
  void stroke(const char *what, const std::vector<Stroke> &v) {
    MapStep s;
    s.what = MapStep::STROKES, s.id = ++pull, s.dab = v;
    now(what, s);
  }
  void cover(const char *what, vec3 p, float R, int cover) {
    Stroke q = dab(Stroke::PAINT, p, R);
    q.cover = cover;
    stroke(what, {q});
  }
  void flat_(float x, float z, float R, float y) {
    const Stroke q = dab(Stroke::LEVEL, {x, y, z}, R);
    stroke("level ground", {q, q, q});
  }
  void water(const char *what, float x, float z, float R, float surface, float depth) {
    Stroke q = dab(Stroke::PAINT, {x, surface, z}, R);
    q.cover = MC_WET, q.depth = depth, q.fixed = true;
    stroke(what, {q});
  }
  MapStep point(int what, vec2 p, int type = 0, int id = 0) {
    MapStep s;
    return s.what = what, s.p = {p}, s.type = type, s.id = id, s;
  }
  void fell(float x, float z, float R) {  // room for something
    for (int i = 0; i < (int)m().tree.size(); i++)
      if (const CellMap::Tree t = m().tree[(size_t)i]; !t.gone() && len(vec2{t.x - x, t.z - z}) < R) now("a tree goes", MapStep::tree(i + 1, t, nullptr));
  }
  void plant(float x, float z, float high) {
    const CellMap::Tree t = Trees::sized(m(), {x, z, 8, 3}, high);
    now("a tree is planted", MapStep::tree(0, t, &t));
  }
  static Blocks::Region box(vec3 p, float w, float h, float d) {
    Blocks::Region q;
    return q.at = {p.x, p.z}, q.half = {w * .5f, d * .5f}, q.lo = (int)floorf((p.y - m().Y0) * 2 + .5f), q.hi = q.lo + (int)lroundf(h * 2), q;
  }
  int put(Edit e) {
    const int id = workshop.set(e);
    check(id, fmt("level, kind %d of %d: ", (int)e.kind, e.what) + (workshop.why ? workshop.why : ""));
    return id;
  }
  void lock(int id) {  // only what stands there already can be locked
    Edit e = *gLevel.find(id);
    e.locked = true, put(e);
  }
  static Edit thing(EditKind k, int what, vec3 p, float yaw = 0) {
    Edit e;
    return e.kind = k, e.what = what, e.p = p, e.yaw = yaw, e;
  }
  static Edit shape(int ready, vec3 p, vec3 size, int look, int colour, float yaw = 0) {
    Edit e = thing(ED_SHAPE, 0, p, yaw);
    e.size = size, e.shape = readyShape(ready), e.shape.look = look, e.shape.colour = colour;
    return e;
  }
  static Edit decal(const char *key, vec3 p, vec3 out, vec2 size, const char *text = "", int ink = -1) {
    Edit e = thing(ED_DECAL, 0, p);
    while (e.what < DECAL_KINDS && strcmp(DECALS[e.what].key, key)) e.what++;
    return e.out = out, e.size = {size.x, size.y, 0}, e.text = text, e.ink = ink, e;
  }
  int alive(int what, vec3 p, float yaw = 0, int from = 0, int to = 0) {
    const AmbientDef &d = AMBIENTS[what];
    Edit e = thing(ED_AMBIENT, what, p, yaw);
    e.amount = d.amount, e.radius = d.radius, e.from = from, e.to = to, e.car = 0;
    return put(e);
  }

  // ---- the map ----
  void land() {
    // The park between St Kilda Road and Alexandra Avenue. First the ground, then what stands on it.
    for (vec3 q : {vec3{45, 13, 668}, vec3{45, 13, 688}, vec3{62, 15, 716}, vec3{190, 20, 672},
                   vec3{98, 26, 794}, vec3{58, 14, 776}, vec3{40, 13, 774}}) fell(q.x, q.z, q.y);
    for (float z = 660; z < 704; z += 8) flat_(46, z, 11, 5.8f);
    flat_(62, 716, 10, 5), flat_(190, 672, 20, 1.75f), flat_(40, 774, 9, 6.6f);
    cover("a square for skaters", at(190, 672), 18, MC_PLAZA);
    Stroke hill = dab(Stroke::RAISE, at(58, 776), 12, 4);
    hill.till = 10.5f;
    stroke("a hill with a flat top", {hill, hill});
    Stroke ramp = dab(Stroke::RAMP, {74, at(74, 776).y, 776}, 2.5f);
    ramp.q = {60, at(60, 776).y, 776};
    stroke("a ramp up to it", {ramp});
    stroke("its edges are smoothed", {dab(Stroke::SMOOTH, at(58, 788), 6)});
    cover("a dirt track", at(58, 776), 4, MC_DIRT);
    // Water: a pond on a mound falls into a lower one, that is crossed by a ford, and puddles.
    stroke("a mound", {dab(Stroke::RAISE, at(110, 803), 13, 3.5f)});
    water("the lower pond", 95, 790, 10, 4.5f, 1.6f);
    water("the upper pond", 107.5f, 800.5f, 6.5f, 7.2f, 1);
    water("a ford", 80, 780, 6, 4.5f, .35f);
    stroke("puddles", {dab(Stroke::PUDDLE, at(47, 713), 2), dab(Stroke::PUDDLE, at(29, 722), 2.5f)});
    now("a deck over the pond", MapStep::deck({95, 777}, {95, 803}, 1.5f, 5.6f, false, ++pull));
    // Between St Kilda Road and the park there is a low wall. A ramp leads through it at each of the two ways in.
    for (float z : {712.f, 787.f}) {
      Stroke in = dab(Stroke::RAMP, {28, 7.85f, z}, 3.5f);
      in.q = {40, at(40, z).y, z};
      stroke("a way in", {in});
    }
    // The footway of a street of the city, which only changes with the switch for that.
    Stroke walk = dab(Stroke::PAINT, at(27, 712), 4);
    walk.cover = MC_STONE, walk.walks = true;
    stroke("paving on a footway of the city", {walk});
    MapStep path;
    path.what = MapStep::PATH, path.p = {{33, 712}, {50, 709}, {70, 722}, {84, 738}, {86, 762}, {74, 789}, {60, 791}, {33, 787}};
    now("a path", path);
  }
  int road(const char *name) const {
    for (const MapRoad &r : cellMap().road)
      if (!strcmp(r.name, name)) return r.id;
    return -1;
  }
  // Lamps, posts and hedges out of blocks stand in the way of a street. A box as wide as it cuts them out, and leaves whatever is beside it.
  void clear(const std::vector<vec2> &p, float wide) {
    for (size_t n = 1; n < p.size(); n++) {
      const vec2 e = p[n] - p[n - 1];
      Blocks::Region q;
      q.at = (p[n] + p[n - 1]) * .5f, q.half = {len(e) * .5f + wide, wide}, q.yaw = atan2f(e.y, e.x), q.lo = 0, q.hi = CellMap::HIGHEST;
      if (!ReshapeTest::now(MapStep::cut(q), &why)) check(why.find("nothing") != std::string::npos, "what is in the way of a street goes: " + why);
    }
  }
  void streets() {
    now("a street of the city is taken over", point(MapStep::ADOPT, {0, 0}, 0, road("STURT ST")));
    // From St Kilda Road over Alexandra Avenue and round to its end.
    const float over = 8.6f;
    const std::vector<vec3> p = {{0, 6.3f, 742}, {50, 6, 745}, {95, 6, 728}, {120, over, 700}, {148, over, 665},
                                 {176, 5.4f, 636}, {214, 2, 648}, {227, 2, 686}, {216, 2, 716}, {201, 2, 738}};
    std::vector<vec2> way;
    for (vec3 q : p) way.push_back({q.x, q.z});
    clear(way, 11);
    now("a road that passes over another", MapStep::high(1, p, {0, 0, 1, 1, 1, 1, 1, 0, 0, 0}));
    clear({{0, 800}, {60, 801}, {60, 852}, {0, 852}}, 7);
    now("a street on the ground", [&] {
      MapStep s;
      return s.what = MapStep::ROAD, s.type = 0, s.p = {{0, 800}, {60, 801}, {60, 852}, {0, 852}}, s;
    }());
    now("houses along it", point(MapStep::FILL, {40, 826}, CH_OLD, 5));
  }
  void blocks() {
    vec3 p = at(34, 774);
    const Blocks::Region one = box(p, 2, 5, 2);
    now("a pillar out of blocks", MapStep::blocks(MapStep::ADD, one, MM_BRICK));
    now("its top is painted", MapStep::blocks(MapStep::TINT, box(p + vec3{0, 4, 0}, 2, 1, 2), MM_STONE));
    MapStep s = PartsTest::source(MapStep::COPY, one);
    BlockPart part;
    BlockPart::Origin from{0, 0, 0};
    check(!PartsTest::part(s, part, from), "the pillar can be copied");
    BlockPart::Put q = PartsTest::to(from.x + 4, from.z, from.lo);
    q.times = 3, q.dx = 4;
    now("and stands there three times more", PartsTest::with(s, q));
    now("a beam on top", MapStep::blocks(MapStep::ADD, box(p + vec3{6, 5, 0}, 14, 1, 2), MM_STONE));
    now("with a gap", MapStep::cut(box(p + vec3{6, 5, 0}, 1, 1, 2)));
  }
  void taken() {  // a structure of the city goes
    vec3 best{};
    for (float x = 40; x < 130; x++)
      for (float z = 660; z < 820; z++) {
        const size_t c = (size_t)m().cz(z) * m().GX + m().cx(x);
        const uint32_t e = m().stand.first[c];
        if (e == m().stand.first[c + 1] || len(vec2{x - 80, z - 740}) >= len(vec2{best.x - 80, best.z - 740})) continue;
        best = {x, (float)m().stand.run[e].a, z};
      }
    printf("taken away at %.0f %.0f\n", best.x, best.z);
    now("a structure of the city goes", point(MapStep::TAKE, {best.x, best.z}, 0, (int)best.y));
  }
  void houses() {
    Homes::Look own;
    own.high = 95, own.glass = 20, own.tint = 2, own.wall = 0x6a7a4a | (int)MapHouse::PAINTED;
    now("a house of one's own", MapStep::home(0, {72, 813}, {10, 8}, own));
    int best = -1;  // one that stands near St Kilda Road
    auto off = [](const MapHouse &h) { return len(vec2{h.corner[0].x + 60, h.corner[0].z - 700}); };
    for (const MapHouse &h : m().house)
      if (best < 0 || off(h) < off(m().house[(size_t)best]))
        best = (int)(&h - m().house.data());
    const MapHouse h = m().house[(size_t)best];
    printf("house %d at %.0f %.0f\n", h.id, h.corner[0].x, h.corner[0].z);
    now("a house of the city is painted, and higher",
        MapStep::home(h.id + 1, {0, 0}, {0, 0}, {(int)(h.h * 10) + 70, -1, -1, 0x3a5a78 | (int)MapHouse::PAINTED}));
  }
  // What the editor cannot change: names, parts of town, places. In the file all of it is there already.
  void places_() {
    CellMap &c = m();
    MapPlaces &q = c.place;
    c.name = "EXPO MELBOURNE";
    q.slogan = "ONE OF EVERYTHING.  KEEP LEFT, MATE.";
    q.home = {27, at(27, 712).y, 712}, q.homeYaw = 0;
    q.district[DS_PARK] = kept("EXPO PARK");
    // Streets in a park have no traffic. So this says first that the land around the new road is another part of town.
    q.zone.insert(q.zone.begin(), Zone{{14, 260, 622, 800}, DS_MIDTOWN});
    q.mark.push_back({kept("EXPO PARK"), {78, 716}, MapMark::PLACE});
    q.mark.push_back({kept("SKATE SQUARE"), {190, 672}, MapMark::SMALL});
    q.mark.push_back({kept("THE FALLS"), {102, 794}, MapMark::SMALL});
    for (MapRoad &r : c.road)
      if (r.made && r.id >= 54 && strcmp(r.name, "ALEXANDRA AV")) r.name = kept(r.high ? "EXPO DRIVE" : "EXPO LANE");
    mapChanged();
  }

  // ---- the level ----
  void buildings() {
    // Dressed in one go: the front looks at St Kilda Road.
    int what[] = {0, 5, 8}, n = 0;
    for (int w : what) {
      Edit e = shape(RS_BOX, {46, 5.8f, 662.f + n * 17}, {13, 13.f + 4 * (n % 2), w == 8 ? 17.f : 14.f}, 1, 0x8a4632);
      const char *no = DressUp::on(e, 3, w, 4 + n * 3);
      check(!no, std::string("it is dressed: ") + (no ? no : ""));
      const int id = put(e);
      if (!n++) lock(id);
    }
    // And one by hand: a shop, a door and windows, each chosen.
    Edit e = shape(RS_BOX, at(62, 713), {8, 8, 9}, 1, 0xa86848);
    WallFront f;
    f.side = 3, f.kind = 0, f.x = 300, f.w = 5200, f.h = 4300, f.art = 7, f.form = 3, f.look = 5;
    e.shape.fronts.push_back(f);
    f = WallFront(), f.side = 3, f.kind = 1, f.x = 5900, f.w = 2400, f.look = 9;
    e.shape.fronts.push_back(f);
    WallAbove a;
    a.side = 3, a.kind = 5, a.win = 2, a.roof = 5, a.wall = 0xa86848;
    e.shape.above.push_back(a);
    TexFit t;
    t.side = 1, t.size = 2500, t.turn = 30;
    e.shape.skin.push_back(t);
    put(e);
    put(decal("text-block", {58, at(62, 713).y + .4f, 713}, {-1, 0, 0}, {4, .5f}, "EXPO", 0x3ad0e8));
    put(decal("mural-party", {66.01f, at(62, 713).y + 3, 713}, {1, 0, 0}, {8, 2.4f}));
    put(decal("tag-krom", {60, at(62, 713).y + 1.6f, 708.49f}, {0, 0, -1}, {1.9f, .8f}));
  }
  void shapes() {
    static const int LOOK[RS_N] = {7, 0, 4, 6, 5, 3};
    for (int i = 0; i < RS_N; i++) put(shape(i, at(76 + 6.f * (i % 3), 700 + 6.f * (i / 3)), {3.4f, 3, 3.4f}, LOOK[i], SHAPE_LOOKS[LOOK[i]].colour, .3f * i));
    // An arch at the way in: two piers and a vault, as an object that stands there twice.
    Edit o = thing(ED_OBJECT, 0, {});
    o.text = "ARCH";
    const int arch = put(o);
    for (int i = 0; i < 3; i++) {
      Edit e = i < 2 ? shape(RS_BOX, {0, 0, i ? 3.f : -3.f}, {1, 4, 1}, 0, 0xd8cba8) : shape(RS_VAULT, {0, 4, 0}, {7, 1.6f, 1}, 4, 0x6f9a86, PI / 2);
      e.of = arch;
      put(e);
    }
    for (int i = 0; i < 2; i++) {
      Edit e = thing(ED_STAND, 0, i ? at(35, 787.5f) : at(35, 711.7f));
      e.of = arch;
      const int id = put(e);
      if (!i) lock(id);
    }
  }
  void skating() {
    const float X[] = {178, 201, 190, 190, 184, 199, 192}, Z[] = {672, 672, 672, 664, 684, 684, 658}, YAW[] = {0, 0, 0, 0, .4f, 0, 0};
    for (int i = 0; i < PC_N; i++) {
      Edit e = thing(ED_PIECE, i, at(X[i], Z[i]), YAW[i]);
      e.size = PIECES[i].size;
      put(e);
    }
    Edit e = thing(ED_JUMP, 0, at(180, 672), 0);
    e.size = {8, 0, 0}, e.text = "OVER THE LEDGE";
    put(e);
    put(decal("arrow-ahead", at(172, 672) + vec3{0, .01f, 0}, {0, 1, 0}, {1, 3.4f}));
    put(decal("chalk-hopscotch", at(200, 664) + vec3{0, .01f, 0}, {0, 1, 0}, {4.2f, 2}));
  }
  void finds() {
    float x = 36;
    for (int k = 1; k < PICK_KINDS; k++, x += 3) {
      Edit e = thing(ED_PICK, k, at(x, 722));
      e.sum = k == PICK_KINDS - 1 ? 250 : 0;
      put(e);
    }
    put(thing(ED_TAPE, 0, {95, 5.6f, 790}));
    x = 34;
    for (int k : {(int)PR_BENCH, (int)PR_HOTDOG, (int)PR_NEWSSTAND, (int)PR_PLANTER, (int)PR_BIKERACK}) put(thing(ED_PROP, k, at(x += 5, 731)));
  }
  void life_() {
    int i = 0;
    for (int k : {(int)AM_TALK, (int)AM_WAIT, (int)AM_WATCH, (int)AM_PHOTO, (int)AM_DANCE, (int)AM_PIGEONS})
      alive(k, at(100 + 5.f * (i % 3), 758 + 6.f * (i / 3))), i++;
    alive(AM_FOUNTAIN, {190, at(190, 680).y, 680}), alive(AM_HYDRANT, at(31, 740)), alive(AM_STEAM, at(29, 690)), alive(AM_SMOKE, at(74, 846));
    alive(AM_LEAVES, at(82, 725)), alive(AM_LIGHT, at(190, 668), 0, 18, 6), alive(AM_CAR, at(56, 700));
    alive(AM_BIRDSONG, at(84, 760)), alive(AM_VOICES, at(103, 761)), alive(AM_GULLS, at(94, 800)), alive(AM_WAVES, at(103, 797));
    alive(AM_CRICKETS, at(80, 806), 0, 19, 5);
    alive(AM_WORKS, at(72, 840)), alive(AM_BUSY, at(120, 712)), alive(AM_QUIET, at(120, 830));
  }
  void job() {  // every kind of stage once
    Edit j = thing(ED_MADE, 0, at(40, 716), PI);
    j.who = 17, j.pay = 1500, j.needs = 0, j.text = "THE GRAND TOUR";
    const int id = put(j);
    Edit c = thing(ED_CALL, id, {});
    c.text = "I'm at the arch in Expo Park. Come and see one of everything.";
    put(c);
    int n = 0;
    auto stage = [&](int what, vec3 p, int amount, const char *text, std::vector<vec3> stops = {}) {
      Edit e = thing(ED_STAGE, what, p);
      e.of = id, e.order = ++n, e.amount = amount, e.text = text, e.radius = STAGES[what].radius;
      e.who = what == SG_SAY ? 17 : -1;
      if (what == SG_CAR || what == SG_CHASE) e.car = 3;
      const int of = put(e);
      int k = 0;
      for (vec3 q : stops) {
        Edit s = thing(ED_STOP, 0, q);
        s.of = of, s.order = ++k;
        put(s);
      }
    };
    auto by = [&](float x, float z) { return vec3{x, floorY(x, z, 20), z}; };
    stage(SG_SAY, at(40, 716), 0, "Walk with me. It is all here.");
    stage(SG_GO, at(84, 738), 0, "Follow the path.");
    stage(SG_FETCH, at(80, 703), 0, "Three things are lying about.", {at(74, 727), at(62, 790.5f)});
    stage(SG_TRICKS, at(184, 678), 1000, "Show me something on the square.");
    stage(SG_CAR, by(60, 744), 0, "Take the red one.");
    stage(SG_DRIVE, by(134, 682), 0, "Up on the bridge.");
    stage(SG_RACE, by(176, 636), 1, "Round the park.", {by(227, 686), by(190, 728), by(100, 660)});
    stage(SG_CHASE, by(100, 660), 0, "Stop that car.");
    stage(SG_POLICE, at(40, 716), 0, "And lose them.");
  }
  // Something that the city has put there goes. That is known only when the tile is there.
  void hide() {
    const vec3 near_ = at(30, 712);
    for (int i = 0; i < 4; i++) W.stream(near_, {0, 0, 0}, true), T.frames(3);
    const Prop *q = nullptr;
    for (const auto &t : W.tile)
      if (t->state == Tile::LIVE && t->kind != TK_EDIT)
        for (int i = 0; i < t->nprop; i++)
          if (const Prop &c = W.props[(size_t)(t->prop0 + i)]; *PROP_KEY[c.kind] && !c.broken && (!q || len(c.p - near_) < len(q->p - near_))) q = &c;
    if (check(q, "the city has put something there"), q) put(thing(ED_HIDE, q->kind, q->p));
  }

  bool begin(std::unique_ptr<CellMap> map) {
    useMap(OWN_MAP, std::move(map));
    T.dir = testFolder(), saves.dir = T.dir;
    if (const char *l = getenv("LOOK")) T.shots = l;
    if (!openGL(T.fb)) return check(false, "OpenGL 4.1 is available"), false;
    R.budget = 1e9f;
    game.init(), front.leave();
    game.mode = Game::PLAY, gSeat->in = Input();
    return true;
  }
  bool make() {
    auto map = std::make_unique<CellMap>(copyOfMelbourne());
    map->id = MAP, map->name = "EXPO MELBOURNE";
    gLevel = Level();
    gLevel.on = true, gLevel.id = LEVEL, gLevel.name = "ONE OF EVERYTHING", gLevel.city = OWN_MAP, gLevel.map = MAP;
    if (!begin(std::move(map))) return false;
    gSeat->player->toFoot(onLand({-40, 0, 720}), 0);  // out of the way
    Shaping(m()).own();
    taken(), land(), streets(), blocks(), houses(), places_();
    buildings(), shapes(), skating(), finds(), life_(), job(), hide();
    return true;
  }
};
static void exemplarLooks(Exemplar &E) {
  if (E.T.shots.empty()) return;
  struct Look {
    const char *name;
    vec3 eye, at;
  };
  gEnv.hour = 14;
  E.T.swap();
  for (const Look &q : std::initializer_list<Look>{{"1_overview", {10, 75, 640}, {110, 0, 740}}, {"2_shops", {20, 13, 700}, {48, 9, 678}},
                                                  {"3_shapes", {70, 12, 688}, {82, 5, 704}}, {"4_square", {176, 12, 645}, {191, 2, 674}},
                                                  {"5_falls", {84, 13, 780}, {103, 5, 796}}, {"6_bridge", {112, 16, 684}, {134, 6, 682}},
                                                  {"7_hill", {80, 16, 790}, {50, 7, 774}}, {"8_lane", {80, 30, 860}, {40, 7, 826}},
                                                  {"9_hut", {50, 10, 700}, {62, 7, 713}}, {"a_people", {92, 9, 750}, {106, 4, 762}},
                                                  {"b_arch", {20, 11, 708}, {40, 7, 713}}, {"c_pillars", {28, 12, 762}, {40, 8, 774}}}) {
    for (int i = 0; i < 6; i++) editor.eye = q.eye, W.stream(q.eye, {0, 0, 0}, true), E.T.frames(4);
    E.T.aim(q.at, q.eye - q.at), E.T.look(q.name);
  }
}
static void exemplarCosts() {  // each tile of the map alone, as a worker builds it
  struct Sum {
    int n = 0;
    double ms = 0, far = 0, worst = 0;
    long tri = 0;
  } all, park, own;
  std::vector<std::pair<double, const Tile *>> slow;
  size_t baked = 0;
  for (const auto &t : W.tile) {
    if (t->state == Tile::EMPTY) t->made = t->plan;
    double best[2] = {1e9, 1e9};
    long tri = 0;
    for (int i = 0; i < 2; i++) {
      const auto a = std::chrono::steady_clock::now();
      const std::unique_ptr<Kit> k(assemble(*t));
      const auto b = std::chrono::steady_clock::now();
      Kit f;
      buildFar(*t, f);
      const auto c = std::chrono::steady_clock::now();
      tri = (long)k->mesh.i.size() / 3;
      best[0] = std::min(best[0], std::chrono::duration<double, std::milli>(b - a).count());
      best[1] = std::min(best[1], std::chrono::duration<double, std::milli>(c - b).count());
    }
    {
      const std::unique_ptr<Kit> k(assemble(*t));
      const Cooked c = cook(k->mesh, 0, false), g = cook(k->glass, 0, false);
      baked += c.v.size() * sizeof c.v[0] + c.i.size() * sizeof c.i[0] + g.v.size() * sizeof g.v[0] + g.i.size() * sizeof g.i[0];
    }
    slow.push_back({best[0], t.get()});
    const vec3 p{(t->x0 + t->x1) * .5f, 0, (t->z0 + t->z1) * .5f};
    for (Sum *q : {&all, t->kind == TK_EDIT ? &own : p.x > 20 && p.x < 250 && p.z > 620 && p.z < 870 ? &park : nullptr})
      if (q) q->n++, q->ms += best[0], q->far += best[1], q->worst = std::max(q->worst, best[0]), q->tri += tri;
  }
  const char *name[] = {"all tiles", "of the map, in the park", "of the level"};
  int i = 0;
  for (const Sum *q : {&all, &park, &own})
    printf("%-24s %4d tiles, near %7.1f ms in all, worst %5.2f ms, far %6.1f ms, %ld triangles\n", name[i++], q->n, q->ms, q->worst, q->far, q->tri);
  std::sort(slow.begin(), slow.end(), [](const auto &a, const auto &b) { return a.first > b.first; });
  printf("half of the tiles take less than %.1f ms, nine of ten less than %.1f ms; all of them finished: %d MB\n", slow[slow.size() / 2].first,
         slow[slow.size() / 10].first, (int)(baked >> 20));
  for (size_t n = 0; n < 5; n++) printf("  slow: %.0f ms at %.0f %.0f\n", slow[n].first, slow[n].second->x0, slow[n].second->z0);
}
// What the start of the game does with a map, piece by piece.
static void exemplarStart() {
  auto took = [](const char *what, const std::function<void()> &f) {
    double best = 1e9;
    for (int i = 0; i < 3; i++) {
      const auto a = std::chrono::steady_clock::now();
      f();
      best = std::min(best, std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - a).count());
    }
    printf("%-28s %7.1f ms\n", what, best);
  };
  std::string s, why;
  took("write the map", [&] { s = MapFile::write(cellMap()); });
  took("read the map", [&] {
    CellMap m;
    check(MapFile::read(s, m, why), why);
  });
  took("copy it", [&] { CellMap m = cellMap(); });
  took("write and read the level", [&] {
    Level l;
    check(Level::parse(gLevel.text(), l, why), why);
  });
  took("streets and footways", [&] { mapChanged(); });
}
static void testExemplar(const char *folder, bool write) {
  Exemplar E;
  if (write) {
    if (!E.make()) return;
    const std::string map = MapFile::write(cellMap()), level = gLevel.text();
    printf("%d edits, map %d KB, level %d KB, %d steps in the map\n", (int)gLevel.list.size(), (int)map.size() / 1024, (int)level.size() / 1024, E.steps);
    check(Saves::write(folder, "one-of-everything.txt", level) && Saves::write(folder, MapFiles::name(Exemplar::MAP).c_str(), map), "both files are written");
    exemplarLooks(E);
    return W.shut();
  }
  // As the game does it when somebody opens the level where it lies. Its map is not among his own, so the one beside it is taken.
  std::string why, s;
  const std::string f = std::string(folder) + "/one-of-everything.txt";
  auto since = [t = std::chrono::steady_clock::now()]() mutable {
    const auto was = t;
    return t = std::chrono::steady_clock::now(), std::chrono::duration<double, std::milli>(t - was).count();
  };
  check(levelFiles.begin(f, "no-such-folder", why), "the example can be opened: " + why);
  if (!gLevel.on) return;
  const double open = since();
  auto map = std::make_unique<CellMap>(cellMap());
  since();
  useMap(OWN_MAP, std::make_unique<CellMap>(*map));
  const double use = since();
  if (!E.begin(std::move(map))) return;
  printf("open and unpack %.0f ms, put in use %.0f ms, start of the game %.0f ms\n", open, use, since());
  // One of everything: whoever adds a kind of thing to the editor is reminded of the example here.
  std::set<int> kinds, pieces, alive, stages, finds;
  for (const Edit &e : gLevel.list) {
    kinds.insert(e.kind);
    if (e.kind == ED_PIECE) pieces.insert(e.what);
    if (e.kind == ED_AMBIENT) alive.insert(e.what);
    if (e.kind == ED_STAGE) stages.insert(e.what);
    if (e.kind == ED_PICK) finds.insert(e.what);
  }
  for (int k = 0; k < ED_KINDS; k++) {
    // what only a city has
    const bool city = k == ED_HIDE_PICK || k == ED_HIDE_TAPE || k == ED_GIVER || k == ED_PLACE || k == ED_JOB || k == ED_HOUSE ||
                      k == ED_HIDE_AMBIENT;
    check(kinds.count(k) == !city, fmt("kind %d of edit is %s the example", k, city ? "not in" : "in"));
  }
  check(pieces.size() == PC_N && alive.size() == AM_N && stages.size() == SG_N && finds.size() == PICK_KINDS - 1,
        "every piece, effect, stage and find is in it");
  check(LevelFiles::read(f, s) && gLevel.text() == s, "it is written as it was read");
  const auto &road = cellMap().road;
  check(std::any_of(road.begin(), road.end(), [](const MapRoad &r) { return r.high; }) && cityDef().tram.count > 0, "its map has a high road and trams");
  gSeat->player->toFoot(onLand(cellMap().place.home), 0);
  for (int i = 0; i < 8; i++) W.stream(cellMap().place.home, {0, 0, 0}, true), E.T.frames(8);
  E.T.frames(600);  // ten seconds in it
  for (const auto &t : missions.troubles()) check(false, "its job is spoilt: " + t.why);
  check(!editor.lost(), "nothing in it is in vain");
  exemplarLooks(E);
  if (getenv("TIME")) exemplarCosts(), exemplarStart();
  W.shut();
}
#endif
