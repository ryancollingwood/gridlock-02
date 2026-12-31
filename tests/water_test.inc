// ---- water of any height and depth, and puddles --------------------------------------
struct WaterTest {
  // What a file may hold: water with a bed below it, not too little and not too much, and a height of its own only where it is another than the usual one.
  static int wrong(const CellMap &m) {
    int n = 0;
    for (size_t c = 0; c < m.pool.size(); c++) {
      if (m.pool[c] == CellMap::AS_BEFORE) continue;
      n += (m.under[c] & 15) != MC_WET || !CellMap::holds(m.base[c], m.pool[c]) || m.pool[c] == CellMap::usual(m.base[c]);
    }
    return n;
  }
  static CellMap round(const CellMap &m, const std::string &what) {  // written and read again
    CellMap o;
    std::string why;
    check(MapFile::read(MapFile::write(m), o, why), what + " can be read again: " + why);
    sameMap(m, o, what);
    return o;
  }
};
// The heights of water in a map file: read and written back, and refused when anything is wrong with them.
static void testWaterFile(Rng &r) {
  typedef WaterTest T;
  CellMap m = freshMap(5, "WATER TOWN", 256);
  const std::string dry = MapFile::write(m);
  check(dry.find("\nwater ") == std::string::npos, "a map without such water has no line for it");
  Shaping(m).own();
  int n = 0;
  for (int j = 20; j < 60; j++)
    for (int i = 20; i < 60; i++) {
      const size_t c = (size_t)j * m.GX + i;
      m.y[c] = m.base[c] = i < 30 ? -4 : 4 - (i % 7) / 32.f, m.flag[c] = m.under[c] = MC_WET;
      if (i >= 30) m.setSurface(c, (int)lroundf(m.base[c] * CellMap::WET) + 48 + r.i(4753)), n++;
    }
  check(m.water(m.X0 + 25.5f, m.Z0 + 25.5f) == -2.2f, "the river is as high as ever");
  check(!T::wrong(m) && n, "that is water as it may be");
  const CellMap back = T::round(m, "a map with water of its own height");
  check(back.pool == m.pool, "every height of it is the same");
  const std::string good = MapFile::write(m);
  const size_t line = good.find("\nwater ") + 1, end = good.find('\n', line);
  check(line, "there is a line for the water");
  const std::vector<uint8_t> raw = m.packPool(), zip = Deflate(raw.data(), raw.size()).out;
  auto with = [&](const std::vector<uint8_t> &v) {
    const std::vector<uint8_t> z = Deflate(v.data(), v.size()).out;
    return MapFile::sealed(good.substr(good.find('\n') + 1, line - good.find('\n') - 1) + "water " + std::to_string(v.size()) + " " + std::to_string(z.size()) +
                           good.substr(end, good.size() - zip.size() - end) + std::string(z.begin(), z.end()));
  };
  check(with(raw) == good, "the water packed again is the same file");
  int refused = 0, read = 0;
  auto offer = [&](const std::string &s, bool must, const std::string &what) {
    CellMap o;
    std::string why;
    if (!MapFile::read(s, o, why)) return void((refused++, check(!why.empty() && o.y.empty(), what + ": there is a reason")));
    read++;
    check(!must, what + " is refused");
    check(!T::wrong(o), what + ": what was read is water as it may be");
    check(MapFile::read(MapFile::write(o), o, why), what + ": and can be read again: " + why);
  };
  offer(with({}), true, "no water at all");
  offer(with(std::vector<uint8_t>(raw.size(), 0)), true, "a line for water that has no height of its own");
  std::vector<uint8_t> more = raw;
  more.push_back(0);
  offer(with(more), true, "more water than there is");
  more = raw, more.pop_back();
  offer(with(more), true, "less water than there is");
  for (const std::vector<uint8_t> &q : {std::vector<uint8_t>{255, 255, 255, 255, 15}, std::vector<uint8_t>{255, 255, 255, 255, 255, 1}, std::vector<uint8_t>{1}}) {
    more = raw;
    more.erase(more.begin() + 10), more.insert(more.begin() + 10, q.begin(), q.end());
    offer(with(more), true, fmt("a height out of all bounds (%d bytes)", (int)q.size()));
  }
  {  // without the land below it
    const size_t base = good.find("\nbase ") + 1;
    std::string s = good;
    s.erase(base, good.find('\n', base) + 1 - base);
    offer(MapFile::sealed(s.substr(s.find('\n') + 1)), true, "water without the land below the roads");
  }
  {
    std::string s = good;
    s.insert(line, good.substr(line, end + 1 - line));
    offer(MapFile::sealed(s.substr(s.find('\n') + 1)), true, "two lines for water");
  }
  for (int k = 0; k < 400; k++) {
    std::vector<uint8_t> d = raw;
    for (int i = 1 + r.i(3); i > 0; i--) d[(size_t)r.i((int)d.size())] = (uint8_t)r.i(256);
    offer(with(d), false, "other bytes in the water");
  }
  printf("water: %d damaged files refused, %d still made sense\n", refused, read);
  check(refused > 100, "most of them are refused");
}
// Maps as they could be made before water had a height of its own: with ponds, a river, roads across both. Everything in them has to come out as it did
// then, cell by cell. The sums come from the version before (a90cd1b), with this same function.
static uint32_t oldMap(int n) {
  Rng r((uint32_t)(4000 + n));
  CellMap m = freshMap(900 + n, "OLD TOWN", 512);
  Shaping s(m);
  s.own();
  const int river = 60 + n * 3;  // cells from the edge, far from the streets of a new map
  for (int j = river; j < river + 30; j++)
    for (int i = 0; i < m.GX; i++) {
      const size_t c = (size_t)j * m.GX + i;
      m.y[c] = m.base[c] = n % 3 ? -5 - (i % 11) / 32.f : -2.5f, m.flag[c] = m.under[c] = (uint8_t)((m.under[c] & ~15) | MC_WET);
    }
  for (size_t c = 0; c < m.y.size(); c += 1 + c % 13) m.flag[c] |= 32, m.under[c] |= 32;  // as tools/minecraft marks the land below a deck
  auto place = [&](float R) {
    const float x = r.r(m.X0 + 40.f, m.X0 + m.GX - 40.f), z = r.r(m.Z0 + river + 34 + R, m.Z0 + m.GZ - 40.f);
    return vec3{x, m.land(x, z), z};
  };
  for (int k = 0; k < 25; k++) {
    Stroke q;
    q.tool = r.i(4), q.R = r.r(3, 22), q.p = place(q.R), q.amount = q.tool ? r.r(.2f, 1) : r.r(-2, 2);
    q.p.y += q.tool == Stroke::LEVEL ? r.r(-3, 3) : 0;
    q.q = q.p + vec3{r.r(5, 20), r.r(-3, 3), 0};
    s.stroke(q);
  }
  for (int k = 0; k < 22; k++) {
    static const int C[] = {MC_WET, MC_WET, MC_WET, MC_GRASS, MC_DIRT, MC_PLAZA};
    Stroke q;
    q.tool = Stroke::PAINT, q.R = r.r(3, 20), q.p = q.q = place(q.R), q.cover = C[r.i(6)], q.amount = 1;
    s.stroke(q);
  }
  const float x = m.X0 + 130.f + 17 * (n % 9), z = (float)m.Z0 + river;
  s.draw({{x, z - 20}, {x + 8, z + 60}}, n % ROAD_TYPE_N);
  for (int k = 0; k < 12; k++) {
    const auto line = ShapingTest::anyLine(r, m);
    const int type = r.i(ROAD_TYPE_N);
    s.draw(line, type);
  }
  while (m.road.size() > 14 && r.i(3)) s.erase(m.road.back().id);
  for (auto *v : {&m.under, &m.flag})
    for (uint8_t &c : *v) c &= 63;  // which water is clear was not known then
  uint32_t sum = 0;
  auto add = [&](const auto &v) { sum = sum * 31 + crc32((const uint8_t *)v.data(), v.size() * sizeof v[0]); };
  add(m.y), add(m.flag), add(m.base), add(m.under), add(m.dy), add(m.over), add(MapFile::text(m));
  return sum;
}
static const uint32_t OLD_MAPS[] = {0x7bc8ece5, 0xf3a664d3, 0xc145d8ab, 0xf8725e4c, 0x796396a3, 0x8f897de1, 0x9c7bfadc, 0xf82444cb,
                                     0xaae0b002, 0x014e5643, 0x6b0ec5e3, 0x0f63cd2e, 0xab981b92, 0x844704fe, 0x727139cc, 0xf56c1419,
                                     0xdf405e62, 0x99b5e774, 0x4fd0c006, 0x3fd51602, 0x294274e8, 0x98fcf629, 0x93e6a634, 0x82816a13};
static void testOldMaps() {
  const int N = (int)std::size(OLD_MAPS);
  int other = 0;
  for (int n = 0; n < N; n++) {
    const uint32_t s = oldMap(n);
    if (getenv("OLD_MAPS")) printf("0x%08x, ", s);
    uint32_t was = OLD_MAPS[n];
#ifdef GRIDLOCK_LINUX  // the sums are from a Mac. The sine and cosine of glibc are off by a last digit once; with exactly rounded ones it is the same there
    if (n == 7) was = 0x9dac8a3a;
#endif
    other += s != was;
  }
  check(!other, fmt("%d of %d maps with water and roads are not what they were before", other, N));
  // Nobody has painted anything in Melbourne: not in the city, and not in a copy of it.
  const CellMap m = copyOfMelbourne();
  Lying l;
  l.renew(&m);
  int wet = 0, ours = 0;
  for (size_t c = 0; c < m.flag.size(); c++) wet += (m.flag[c] & 15) == MC_WET, ours += Lying::ours(m, c);
  check(wet > 9999 && !ours && !l.w, fmt("%d of %d cells of water in Melbourne are not as the city made them, puddles %d x %d", ours, wet, l.w, l.h));
}
// The brush in water, roads across it, ponds as a whole: on the map alone, without the game.
static void testWaterShape(Rng &r) {
  typedef WaterTest T;
  CellMap m = freshMap(6, "WATER TOWN", 512);
  Shaping s(m);
  const vec3 at{150, 4, 150};
  const auto cell = [&](vec3 p) { return (size_t)m.cz(p.z) * m.GX + m.cx(p.x); };
  const auto depth = [&](vec3 p) { return m.water(p.x, p.z) - m.land(p.x, p.z); };
  Stroke w;
  w.tool = Stroke::PAINT, w.cover = MC_WET, w.p = w.q = at, w.R = 16, w.amount = 1;
  check(s.stroke(w) && m.packPool().empty(), "water as it always was needs no height of its own");
  check(fabsf(depth(at) - .8f) < .001f && fabsf(m.water(at.x, at.z) - 4) < .02f, fmt("it is 0.8 m deep and as high as the land: %.3f, %.3f", depth(at), m.water(at.x, at.z)));
  check(m.under[cell(at)] & CellMap::CLEAR, "new water is clear");
  const float up = m.water(at.x, at.z);
  Stroke d;
  d.p = d.q = at, d.R = 14, d.amount = -.5f;
  for (int k = 0; k < 20; k++) check(s.stroke(d), "he digs in it");
  check(depth(at) > 4 && m.water(at.x, at.z) == up, fmt("digging makes it deeper, and it stays as high: %.2f m deep", depth(at)));
  check(!T::wrong(m), "that is water as it may be");
  d.amount = 1;
  for (int k = 0; k < 40; k++) s.stroke(d);
  check(fabsf(depth(at) - .3f) < .04f && m.cover(at.x, at.z) == MC_WET && m.water(at.x, at.z) == up, fmt("Raise stops below the surface: %.3f", depth(at)));
  w.depth = 6;
  check(s.stroke(w) && fabsf(depth(at) - 6) < .04f && m.water(at.x, at.z) == up, fmt("water over water gives it the depth: %.2f", depth(at)));
  w.p = w.q = {at.x, 5.3f, at.z}, w.fixed = true, w.depth = 2;
  check(s.stroke(w) && fabsf(m.water(at.x, at.z) - 5.3f) < .004f && fabsf(depth(at) - 2) < .04f, fmt("locked, it stands at that height: %.3f", m.water(at.x, at.z)));
  check(!T::wrong(m), "and is water as it may be");
  T::round(m, "a lake above its land");
  // a stroke beside it goes on at its height, unless it is locked
  Stroke n;
  n.tool = Stroke::PAINT, n.cover = MC_WET, n.p = n.q = at + vec3{19, 0, 0}, n.R = 6, n.amount = 1, n.depth = 1;
  s.stroke(n);
  check(fabsf(m.water(n.p.x, n.p.z) - 5.3f) < .004f, "water beside water stands as high");
  // the pond as a whole
  const Pond all = Pond::at(m, {at.x, at.z});
  check(all.cell.size() > 700 && !all.large && all.surface == 848, fmt("all of it hangs together: %d cells at %d", (int)all.cell.size(), all.surface));
  check(Pond::stand(s, {at.x, at.z}, 3 * CellMap::WET) && m.water(at.x, at.z) == 3 && !T::wrong(m), "it can stand lower: " + s.why);
  check(depth(at) >= .3f - .001f, "and it is water still");
  check(!Pond::stand(s, {at.x, at.z}, 3 * CellMap::WET) && !Pond::stand(s, {at.x, at.z}, 40 * CellMap::WET) && !Pond::stand(s, {0, 0}, 480), "not at the same height, not 30 m deep, and not on land");
  check(Pond::drain(s, {at.x, at.z}) && m.cover(at.x, at.z) == MC_GRASS && fabsf(m.land(at.x, at.z) - 3) < .02f, fmt("it can go, and leaves grass as high as it was: %.2f", m.land(at.x, at.z)));
  check(std::none_of(all.cell.begin(), all.cell.end(), [&](uint32_t c) { return (m.under[c] & 15) == MC_WET; }) && m.packPool().empty(), "nothing of it is left");
  {  // more than one can take away at once
    CellMap sea = freshMap(8, "SEA", 512);
    Shaping q(sea);
    Stroke o = w;
    o.fixed = false, o.R = 40, o.depth = 3;
    for (int k = 0; k < 40; k++) o.p = o.q = {-216 + 48.f * (k % 10), 4, 130.f + 26 * (k / 10)}, q.stroke(o);
    check(Pond::at(sea, {150, 170}).large && !Pond::drain(q, {150, 170}) && q.why.find("too large") != std::string::npos, "a sea stays: " + q.why);
  }
  // Puddles: nothing changes its height, and streets of the city can have them too.
  {
    const std::vector<float> y = m.y;
    Stroke p;
    p.tool = Stroke::PUDDLE, p.p = p.q = {0, 4, 40}, p.R = 9, p.amount = 1;
    m.under[cell(p.p)] = m.flag[cell(p.p)] = MC_ROAD;  // as a street of the city
    check(s.stroke(p) && m.y == y && (m.flag[cell(p.p)] & CellMap::PUDDLE), "a puddle on a street");
    Lying l;
    l.renew(&m);
    check(l.at({0, m.land(0, 40), 40}) > .9f && l.at({0, m.land(0, 40) + 3, 40}) == 0 && l.at({30, 4, 40}) == 0, "it is found there, not above it and not beside it");
    check(l.near({40, 4, 40}, 60) && !l.near({200, 4, 200}, 60), "and is near, or not");
    T::round(m, "a map with puddles");
    Stroke g;
    g.tool = Stroke::PAINT, g.cover = MC_DIRT, g.p = g.q = {4, 4, 44}, g.R = 4, g.amount = 1;
    s.stroke(g);
    check((m.flag[cell(g.p)] & CellMap::PUDDLE), "another cover keeps the puddle");
    g.cover = MC_WET, s.stroke(g);
    g.cover = MC_DIRT, s.stroke(g);
    check(!(m.flag[cell(g.p)] & CellMap::PUDDLE), "water over it takes it away");
    p.amount = -1;
    s.stroke(p);
    check(std::none_of(m.flag.begin(), m.flag.end(), [](uint8_t c) { return (c & 15) != MC_WET && (c & CellMap::PUDDLE); }) && m.y.size() == y.size(), "and all of it can be wiped away");
  }
  // Roads over deep water: above the surface there is a bridge, and at the surface the road fills it.
  for (int k = 0; k < 2; k++) {
    CellMap b = freshMap(9, "BRIDGE TOWN", 512);
    Shaping q(b);
    Stroke o;
    o.tool = Stroke::PAINT, o.cover = MC_WET, o.p = o.q = {160, 4, 160}, o.R = 22, o.amount = 1, o.depth = 5;
    q.stroke(o);
    const float top = b.water(160, 160);
    const bool ok = k ? q.draw({{160, 160}, {160, 225}}, 1) : q.draw({{110, 160}, {215, 160}}, 1);
    check(ok, "a road into the lake: " + q.why);
    if (!ok) continue;
    if (!k) {
      const float deck = b.deck(160, 160);
      check(deck > top + .5f && deck < top + 2, fmt("a bridge over the lake: %.2f above the water", deck - top));
      check(b.water(160, 160) == top && b.land(160, 160) < top - 4.5f, "below it the lake is as deep as before");
    } else
      check(b.cover(160, 160) == MC_ROAD && fabsf(b.land(160, 160) - top) < .1f, fmt("a road that ends in the lake lies on a dam as high as the water: %.2f", b.land(160, 160) - top));
    check(!ShapingTest::buried(b), "no road lies below its land");
    CellMap whole = b;
    Shaping(whole).derive({0, 0, b.GX - 1, b.GZ - 1});
    std::string what;
    check(ShapingTest::same(b, whole, what), "part by part or all at once, the same: " + what);
    while (b.road.size() > 12) q.erase(b.road.back().id);
    check(b.water(160, 160) == top && fabsf(top - b.land(160, 160) - 5) < .04f, "without the road the lake is as it was");
  }
  // Anything at random: always water as it may be, and the file gives it back.
  int waters = 0;
  for (int k = 0; k < 12; k++) {
    CellMap q = freshMap(20 + k, "ANY TOWN", 256);
    Shaping t(q);
    for (int i = 0; i < 90; i++) {
      Stroke o = ShapingTest::anyStroke(r, q);
      if (o.tool == Stroke::PAINT && r.chance(.6f)) o.cover = MC_WET;
      o.depth = r.r(Stroke::SHALLOW, Stroke::DEEP), o.fixed = r.chance(.4f), o.p.y += o.fixed ? r.r(-9, 9) : 0;
      if (r.chance(.05f)) o.p.y = r.r(-100, 500);
      t.stroke(o);
      const vec2 p{r.r(-120, 120), r.r(-120, 120)};
      if (r.chance(.1f)) Pond::stand(t, p, CellMap::WET_LOW + r.i(CellMap::WET_HIGH - CellMap::WET_LOW + 1));
      if (r.chance(.1f)) Pond::stand(t, p, r.i(1600));
      if (r.chance(.05f)) Pond::drain(t, p);
      if (r.chance(.05f)) t.draw(ShapingTest::anyLine(r, q), r.i(ROAD_TYPE_N));
      if (const int n = T::wrong(q)) return check(false, fmt("map %d, step %d: %d cells of water as it may not be", k, i, n));
    }
    waters += !q.packPool().empty();
    CellMap whole = q;
    Shaping(whole).derive({0, 0, q.GX - 1, q.GZ - 1});
    std::string what;
    check(ShapingTest::same(q, whole, what), "part by part or all at once, the same: " + what);
    T::round(q, fmt("random map %d", k));
  }
  check(waters == 12, "each of them had water of its own height");
  for (const Stroke &bad : [] {
         std::vector<Stroke> v(5);
         v[0].depth = .1f, v[1].depth = 11, v[2].depth = NAN, v[3].tool = Stroke::TOOLS, v[4].p.y = 501;
         return v;
       }())
    check(!s.stroke(bad), "a stroke with a wrong number is refused");
}
// A lake and puddles with the keys of a player. LOOK=<folder>: pictures.
static void testWaterKeys(int seed) {
  typedef WaterTest W_;
  EditTest T;
  if (const char *l = getenv("LOOK")) T.shots = l;
  T.dir = testFolder();
  std::string why;
  Level first;
  first.id = 0x5a9f, first.name = "WATER TOWN", first.city = OWN_MAP, first.map = 78;
  const CellMap before = freshMap(78, "WATER TOWN", 512);
  check(Saves::write(T.dir + "/maps", MapFiles::name(78), MapFile::write(before)), "there is a map");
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
  gEnv.hour = 13;
  T.frames(30);
  T.swap();
  check(game.mode == Game::EDIT, "he builds");
  MapTool &k = editor.map;
  const CellMap &m = cellMap();
  // What the host would tell a second computer, packed as for the network. It does the same steps at the end.
  std::vector<std::vector<uint8_t>> sent;
  const CellMap start = m;
  mapRoom.told = [&](int seat, const MapStep &s) {
    StepS q;
    q.seat = seat, q.step = s;
    Writer w;
    pass(w, q);
    sent.push_back(w.b);
  };
  auto settle = [&] {
    const auto from = std::chrono::steady_clock::now();
    while (!mapRoom.todo.empty()) {
      if (std::chrono::duration<float>(std::chrono::steady_clock::now() - from).count() > 60) return check(false, "the change of the map is done within a minute");
      T.frames(1);
      if (!mapRoom.todo.empty()) std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
    T.frames(3);
  };
  auto tool = [&](const char *name) {
    for (int n = 0; n < 9 && editor.group != Editor::LAND; n++) T.tap(K_5);
    for (size_t i = 0; i < Editor::shelf(Editor::LAND).size() && strcmp(k.now().name, name); i++) T.tap(K_CAM);
    check(!strcmp(k.now().name, name), std::string("there is a tool called ") + name);
  };
  auto top = [&](vec3 p) { return vec3{p.x, std::max(m.land(p.x, p.z), m.water(p.x, p.z)), p.z}; };
  auto depth = [&](vec3 p) { return m.water(p.x, p.z) - m.land(p.x, p.z); };
  auto shown = [&](int which) {
    for (const PanelRow &q : editor.panel().row)
      if (q.which == which) return q.name + " " + q.value;
    return std::string();
  };
  auto surfaces = [&](vec3 p, bool far) {  // is there a surface at that height in the tile, as it is drawn now?
    for (const auto &t : W.tile) {
      if (t->kind != TK_MEL || p.x < t->x0 || p.x >= t->x1 || p.z < t->z0 || p.z >= t->z1) continue;
      Kit q;
      far ? buildFar(*t, q) : buildNear(*t, q);
      return std::any_of(q.mesh.v.begin(), q.mesh.v.end(), [&](const Vtx &o) { return o.m[0] == M_RIVER && len(flat(o.p - p)) < 40 && fabsf(o.p.y - m.water(p.x, p.z)) < .01f; });
    }
    return false;
  };
  T.tap(K_5);
  k.R = 8;
  const vec3 lake{155, 4, 150};
  tool("Water");
  T.aim(lake, {-30, 24, 0});
  check(shown(PK_HIGH) == "Depth 0.8 m" && shown(PK_LIFT) == "Surface 4.00 m", "the panel says how deep and how high: " + shown(PK_HIGH) + ", " + shown(PK_LIFT));
  while (k.R < 15) T.hold(K_IMP, 1);
  // ---- a lake ----
  T.hold(K_FIRE, 20), settle();
  for (const vec3 o : {vec3{14, 0, 4}, vec3{-13, 0, 6}, vec3{4, 0, -10}}) T.aim(top(lake + o), {-30, 24, 0}), T.hold(K_FIRE, 14), settle();
  check(m.cover(lake.x, lake.z) == MC_WET && fabsf(depth(lake) - .8f) < .01f, fmt("he paints a lake, %.2f m deep", depth(lake)));
  check(surfaces(lake, false) && surfaces(lake, true), "and one sees it at once, near and far");
  int grown = 0;
  for (const auto &t : m.tree) grown += Lying::drowned(m, t.x, t.z);
  check(grown > 0, "there were trees where the lake is, or nothing is seen of them here");
  T.aim(top(lake), {-30, 24, 0});
  check(fabsf(editor.at.y - m.water(lake.x, lake.z)) < .05f && len(flat(editor.at - lake)) < 1, "the cross lies on the water, not on its bed");
  T.look("water-1-painted");
  const float up = m.water(lake.x, lake.z);
  tool("Dig");
  k.power = 6;
  for (int i = 0; i < 9 && depth(lake) < 4; i++) {
    T.aim(top(lake), {-30, 24, 0}), T.hold(K_FIRE, 40), settle();
    if (i % 3 == 0)
      for (const vec3 o : {vec3{12, 0, 3}, vec3{-12, 0, 4}}) T.aim(top(lake + o), {-30, 24, 0}), T.hold(K_FIRE, 40), settle();
  }
  check(depth(lake) >= 4 && m.water(lake.x, lake.z) == up, fmt("he digs it to %.1f m, and it stays as high", depth(lake)));
  T.aim(top(lake), {-30, 24, 0});
  T.look("water-2-dug");
  T.aim(top(lake), {-26, 7, 14});
  T.look("water-3-low");
  // ---- across it ----
  auto across = [&](vec3 from, vec3 to, float seconds, bool &swam) {
    gSeat->player->toFoot({from.x, m.land(from.x, from.z), from.z}, atan2f(to.z - from.z, to.x - from.x));
    swam = false;
    float low = 99;
    for (int n = 0; n < seconds * 60 && len(flat(gSeat->hero.p - to)) > 2; n++) {
      const vec3 w = norm(flat(to - gSeat->hero.p));
      mcam.yaw = cam.yaw = atan2f(w.z, w.x), gSeat->hero.look = w;
      gSeat->in.down[K_UP] = true;
      T.frames(1);
      swam |= gSeat->hero.mode == PM_SWIM;
      low = std::min(low, gSeat->hero.p.y);
    }
    gSeat->in = Input();
    printf("  from %.0f %.0f to %.0f %.0f: ends at %.1f %.2f %.1f, lowest %.2f, %s\n", from.x, from.z, to.x, to.z, gSeat->hero.p.x, gSeat->hero.p.y, gSeat->hero.p.z,
           low, swam ? "swam" : "did not swim");
    return len(flat(gSeat->hero.p - to)) <= 2;
  };
  bool swam = false;
  T.swap();
  check(game.mode == Game::PLAY, "he plays");
  check(across(lake + vec3{-40, 0, 5}, lake + vec3{42, 0, 5}, 70, swam) && swam, "he swims across, and gets out on the other side");
  T.swap();
  // ---- a bridge over it ----
  const size_t roads = m.road.size();
  T.tap(K_6);
  for (size_t i = 0; i < 8 && strcmp(k.now().name, "Street"); i++) T.tap(K_CAM);
  for (const vec3 o : {vec3{0, 0, -58}, vec3{0, 0, 58}}) T.aim(top(lake + o), {-24, 30, 0}), T.tap(K_FIRE);
  T.tap(K_ENTER), settle();
  check(m.road.size() > roads, "he builds a street across: " + editor.say);
  check(m.deck(lake.x, lake.z) > up + .5f && m.water(lake.x, lake.z) == up, fmt("it is a bridge, %.2f m over the water", m.deck(lake.x, lake.z) - up));
  T.aim(top(lake), {-34, 12, 16});
  T.look("water-4-bridge");
  // ---- lower ----
  tool("Water");
  T.aim(top(lake + vec3{12, 0, 0}), {-10, 24, 0});
  T.tap(K_ENTER);
  check(editor.say.find("Lock a height") == 0, "F asks for a height: " + editor.say);
  T.tap(K_OLLIE);
  check(k.locked && fabsf(k.lock - up) < .001f, "SPACE locks the height of the water");
  for (int i = 0; i < 10; i++) T.tap(K_BOARD);
  check(shown(PK_LIFT) == fmt("Locked surface %.2f m", k.lock) && k.lock < up - .8f, "G lowers it: " + shown(PK_LIFT));
  T.tap(K_ENTER), settle();
  const float low = m.water(lake.x, lake.z);
  check(fabsf(low - k.lock) < .004f && depth(lake) > 2.5f, fmt("F lowers the whole lake to %.2f", low));
  check(surfaces(lake, false), "and one sees it there");
  T.aim(top(lake), {-34, 12, 16});
  T.look("water-5-lower");
  for (int i = 0; i < 25; i++) T.tap(K_HORN);
  T.aim(top(lake + vec3{-60, 0, 20}), {-24, 18, 0});
  check(editor.panel().worry.find("The water stands higher") == 0, "a locked height above the land is a warning: " + editor.panel().worry);
  T.tap(K_OLLIE);
  // ---- away ----
  T.aim(top(lake + vec3{12, 0, 0}), {-10, 24, 0});
  T.tap(K_X), settle();
  check(m.cover(lake.x + 12, lake.z) == MC_GRASS && m.cover(lake.x, lake.z) != MC_WET, "X takes the lake away: " + editor.say);
  T.tap(K_T), settle();
  check(m.water(lake.x, lake.z) == low, "T brings it back");
  // ---- two pools and a fall ----
  tool("Raise");
  const vec3 hill{-160, 4, 150};
  k.R = 14, k.power = 10;
  for (int i = 0; i < 6 && m.land(hill.x, hill.z) < 9; i++) T.aim(top(hill), {-34, 26, 0}), T.hold(K_FIRE, 40), settle();
  tool("Water");
  k.R = 5, k.deep = 2;
  T.aim(top(hill), {-30, 24, 0});
  T.tap(K_OLLIE);
  for (int i = 0; i < 30; i++) T.tap(K_BOARD);
  T.hold(K_FIRE, 12), settle();
  const float high = m.water(hill.x, hill.z);
  for (int i = 0; i < 40; i++) T.tap(K_BOARD);
  k.R = 9;
  const vec3 pool = hill + vec3{0, 0, 13};
  T.aim(top(pool), {-30, 24, 0});
  T.hold(K_FIRE, 12), settle();
  // the locked height counts for old water too, so the upper pool is painted once more
  for (int i = 0; i < 40; i++) T.tap(K_HORN);
  k.R = 5;
  T.aim(top(hill), {-30, 24, 0});
  T.hold(K_FIRE, 8), settle();
  T.tap(K_OLLIE);
  printf("  pools at %.2f and %.2f\n", m.water(hill.x, hill.z), m.water(pool.x, pool.z));
  check(high > 0 && m.water(hill.x, hill.z) > m.water(pool.x, pool.z) + 2, "two pools, one above the other");
  int sheets = 0, feet = 0;
  for (const auto &t : W.tile) {
    if (t->kind != TK_MEL || t->dist(hill) > 20) continue;
    Kit q;
    buildNear(*t, q);
    for (const Vtx &o : q.mesh.v) sheets += o.m[0] == M_RIVER && fabsf(o.n.y) < .5f;
    for (const Emitter &e : q.emit) feet += e.kind == 7;
  }
  check(sheets > 20 && feet > 1, fmt("water falls from one to the other: %d corners, %d places where it lands", sheets, feet));
  T.aim(top(pool) + vec3{0, 1, -4}, {5, 3.5f, 15});
  T.look("water-6-fall");
  T.aim(top(pool) + vec3{0, 1, -4}, {3, 1.6f, 9});
  T.look("water-7-fall-close");
  T.aim(top(pool), {-26, 18, 22});
  T.look("water-8-fall-above");
  // He swims over the edge and falls, and does not swim up again.
  T.swap();
  across(hill, pool + vec3{0, 0, 3}, 12, swam);
  check(gSeat->hero.p.y < m.water(pool.x, pool.z) + .5f && swam, fmt("over the edge he falls: %.2f", gSeat->hero.p.y));
  gSeat->player->toFoot(pool, -PI / 2);
  gSeat->hero.p = {pool.x, m.water(pool.x, pool.z) - 1.3f, pool.z};
  float most = -99;
  for (int n = 0; n < 60 * 8; n++) {
    mcam.yaw = cam.yaw = -PI / 2, gSeat->hero.look = {0, 0, -1};
    gSeat->in.down[K_UP] = true;
    T.frames(1);
    if (gSeat->hero.mode == PM_SWIM) most = std::max(most, gSeat->hero.p.y);
  }
  gSeat->in = Input();
  check(most < m.water(pool.x, pool.z) + .3f && most > -90, fmt("nobody swims up a fall: %.2f", most));
  T.swap();
  // ---- a ford ----
  const vec3 ford{-150, 4, -150};
  tool("Water");
  k.R = 12, k.deep = .3f;
  T.aim(top(ford), {-30, 24, 0});
  T.hold(K_FIRE, 12), settle();
  check(fordAt(top(ford)) && fabsf(depth(ford) - .3f) < .04f, fmt("shallow water: %.2f m", depth(ford)));
  k.deep = 3;
  T.aim(top(ford + vec3{0, 0, 40}), {-30, 24, 0});
  T.hold(K_FIRE, 12), settle();
  for (const int kind : {(int)VK_SEDAN, (int)VK_SPORTBIKE})
    for (int deep = 0; deep < 2; deep++) {
      vec3 from = ford + vec3{-30, 0, deep * 40.f};
      while (std::any_of(m.tree.begin(), m.tree.end(), [&](const CellMap::Tree &t) { return fabsf(t.z - from.z) < 3 && t.x > from.x - 4 && t.x < from.x + 64; })) from.z += 1;
      T.swap();
      gSeat->player->toFoot({from.x, m.land(from.x, from.z - 3), from.z - 3}, 0);
      const int id = cars.spawn(kind, {from.x, m.land(from.x, from.z) + (kind == VK_SEDAN ? .3f : .05f), from.z}, 0);
      Vehicle *c = id < 0 ? nullptr : &cars.v[id];
      if (!c) {
        check(false, "there is a vehicle");
        T.swap();
        continue;
      }
      c->engine = true;
      gSeat->player->enter(id);
      float slow = 99;
      for (int n = 0; n < 60 * 9 && c->p.x < ford.x + 26; n++) {
        gSeat->in.down[K_UP] = true;
        T.frames(1);
        if (n > 60 && fabsf(c->p.x - ford.x) < 8) slow = std::min(slow, len(c->v));
      }
      gSeat->in = Input();
      const std::string what = fmt("%s, %s", kind == VK_SEDAN ? "a car" : "a motorbike", deep ? "deep" : "shallow");
      printf("  %s: at %.1f %.2f, slowest %.1f m/s, wet for %.1f s, in it: %d\n", what.c_str(), c->p.x - ford.x, c->p.y, slow, c->wetT, gSeat->hero.veh == c->id);
      if (deep)
        check(c->p.x < ford.x + 20 || gSeat->hero.veh != c->id, what + ": it does not get through");
      else
        check(c->p.x > ford.x + 14 && gSeat->hero.veh == c->id && c->engine && c->wetT == 0, what + ": he drives through it");
      if (gSeat->hero.veh >= 0) gSeat->player->toFoot({from.x, m.land(from.x, from.z), from.z}, 0);
      cars.remove(id);
      T.frames(2);
      T.swap();
    }
  // ---- puddles ----
  const MapRoad &street = m.road[0];
  const vec3 mid = street.p[street.p.size() / 2], along = norm(flat(street.p.back() - street.p[0]));
  const vec3 on{mid.x, m.land(mid.x, mid.z), mid.z};
  gEnv.hour = 13;
  T.aim(on, along * -9 + vec3{0, 2.2f, 0});
  T.look("puddle-0-none");
  const std::vector<float> dry = m.y;
  tool("Puddle");
  k.R = 3;
  T.aim(on, {-14, 12, 0}), T.hold(K_FIRE, 10), settle();
  T.aim(top(on + along * 8.f + vec3{-along.z, 0, along.x} * 3.f), {-14, 12, 0}), T.hold(K_FIRE, 10), settle();
  T.aim(top(on + along * 5.f + vec3{-along.z, 0, along.x} * 16.f), {-14, 12, 0}), T.hold(K_FIRE, 10), settle();
  check(puddleAt(on) && m.y == dry && m.cover(on.x, on.z) == MC_ROAD, "a puddle lies on the street, and the street is as high as before");
  check(!puddleAt(on + vec3{0, 3, 0}) && !puddleAt(on - along * 12.f), "not above it, and not beside it");
  static const struct {
    const char *name;
    float hour, wet, rain;
  } SKY_[] = {{"day", 13, 0, 0}, {"evening", 18.6f, 0, 0}, {"night", 23, 0, 0}, {"rain", 15, 1, 1}};
  for (const auto &q : SKY_) {
    gEnv.hour = q.hour, gEnv.wet = q.wet, gEnv.rain = q.rain;
    T.aim(on, along * -9 + vec3{0, 2.2f, 0});
    gEnv.hour = q.hour, gEnv.wet = q.wet, gEnv.rain = q.rain;
    T.look((std::string("puddle-1-") + q.name).c_str());
    T.aim(top(on + along * 5.f + vec3{-along.z, 0, along.x} * 16.f), along * -7 + vec3{0, 2.4f, 0});
    T.look((std::string("puddle-2-grass-") + q.name).c_str());
    T.aim(top(lake), {-26, 7, 14});
    T.look((std::string("water-9-") + q.name).c_str());
  }
  gEnv.hour = 13, gEnv.wet = gEnv.rain = 0;
  {  // his board gets wet wheels in it, and nowhere else
    T.swap();
    auto &b = *gSeat->sk8;
    auto wheels = [&](vec3 p) {
      gSeat->player->toFoot(p, 0);
      gSeat->player->toBoard();
      T.frames(3);
      return b.wet > .5f;
    };
    const bool in = wheels(on), out = wheels(on - along * 20.f);
    check(in && !out, fmt("the wheels of a board are wet in it: %d, and beside it: %d", in, out));
    gSeat->player->toFoot(on - along * 20.f, 0);
    T.frames(2);
    T.swap();
  }
  tool("Puddle");
  k.R = 8;
  T.aim(on, {-14, 12, 0}), T.hold(K_X, 12), settle();
  T.aim(top(on + along * 8.f), {-14, 12, 0}), T.hold(K_X, 12), settle();
  T.aim(top(on + along * 5.f + vec3{-along.z, 0, along.x} * 16.f), {-14, 12, 0}), T.hold(K_X, 12), settle();
  check(!puddleAt(on) && std::none_of(m.flag.begin(), m.flag.end(), [](uint8_t c) { return (c & 15) != MC_WET && (c & CellMap::PUDDLE); }), "X held wipes them away");
  // ---- kept, and all of it taken back ----
  check(!W_::wrong(m), "all of the water is as it may be");
  T.tap(K_OK);
  CellMap there;
  check(MapFiles::open(T.dir + "/maps", 78, there, why) && MapFile::write(there) == MapFile::write(m), "ENTER writes the water to the file " + why);
  const uint32_t sum1 = MapRoom::sum();
  {
    const auto mine = std::make_unique<CellMap>(m);
    CellMap o;
    check(MapFile::read(MapFile::write(m), o, why), "it can be read: " + why);
    tilesBuilt(), *gMapInUse.cells = o, mapChanged();
    check(MapRoom::sum() == sum1, "whoever reads the file has the same map");
    tilesBuilt(), *gMapInUse.cells = *mine, mapChanged();
  }
  int n = 0;
  for (; n < 200 && !mapRoom.done[0].empty(); n++) T.tap(K_T), settle();
  CellMap back_ = m;
  back_.next = start.next;  // a number of a road is never used twice, not even after it has been taken back
  // Not the bytes of the file: the box round all bridges stays as large as it once was, with nothing in it.
  std::string differs;
  const bool as = ShapingTest::same(back_, start, differs) && MapFile::text(back_) == MapFile::text(start) && back_.base == start.base && back_.under == start.under &&
                  back_.packPool() == start.packPool();
  check(n < 60 && n > 10 && as, fmt("%d times T, and the map is as it was in the beginning: ", n) + differs);
  for (int i = 0; i < n; i++) T.tap(K_RESET), settle();
  check(MapRoom::sum() == sum1, "and R makes all of it again");
  // ---- the second computer ----
  mapRoom.told = nullptr;
  check(replaceMap(start), "another computer has the map as it was");
  int failed = 0;
  for (const auto &b : sent) {
    Reader r(b.data(), b.size());
    StepS q;
    pass(r, q);
    if (r.bad || r.left()) failed++;
    mapRoom.ask(q.seat, q.step, [&](bool ok, const std::string &) { failed += !ok; });
    mapRoom.flush();
  }
  check(!failed && MapRoom::sum() == sum1, fmt("a second computer that hears of the %d steps has the same water: %d failed", (int)sent.size(), failed));
  check(glGetError() == GL_NO_ERROR, "no OpenGL error");
  W.shut();
  for (const char *d : {"/levels", "/maps", "/snapshots", ""}) {
    for (const std::string &f : disk::list(T.dir + d)) disk::drop(T.dir + d + "/" + f);
    remove((T.dir + d).c_str());
  }
}
static void testWater(int seed) {
  Rng r(seed);
  testOldMaps();
  testWaterFile(r);
  testWaterShape(r);
  testWaterKeys(seed);
}
