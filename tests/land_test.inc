// ---- land: copied, turned, kept, put down; and steps as text ----------------------------------------------------------
#ifdef GRIDLOCK_LEVEL_MAPS
// On a copy of Melbourne. LOOK=<folder>: pictures.
struct LandTest : TouchTest {
  explicit LandTest(int seed) : TouchTest(seed) {}
  typedef LandPart::Put Put;
  static size_t cell(int i, int j) { return (size_t)j * m().GX + i; }
  bool lay(const LandPart &l, const Put &q, int seat = 0) {
    for (const MapStep &s : MapStep::give(l.zip(), true))
      if (!now(s, seat)) return false;
    return now(MapStep::lay(l.sum(), q), seat);
  }
  // Places with land that rises and falls: w by d cells, all of them on the map.
  std::vector<CellRect> hilly(int n, int w, int d) {
    std::vector<std::pair<float, CellRect>> v;
    for (int k = 0; k < 4000; k++) {
      const int i = r.i(m().GX - w), j = r.i(m().GZ - d);
      float lo = 1e9f, hi = -1e9f;
      bool ok = true;
      for (int b = 0; b < d && ok; b += 4)
        for (int a = 0; a < w; a += 4) ok &= !m().outsideAt(i + a, j + b) && (m().under[cell(i + a, j + b)] & 15) != MC_WET, lo = std::min(lo, m().base[cell(i + a, j + b)]), hi = std::max(hi, m().base[cell(i + a, j + b)]);
      if (ok) v.push_back({lo - hi, {i, j, i + w - 1, j + d - 1}});
    }
    std::sort(v.begin(), v.end(), [](const auto &a, const auto &b) { return a.first < b.first; });
    std::vector<CellRect> o;
    for (int k = 0; k < n && k < (int)v.size(); k++) o.push_back(v[(size_t)k].second);
    return o;
  }
  static LandPart hill(int w, int d, float high) {  // without any symmetry
    LandPart l;
    l.w = w, l.d = d;
    for (int j = 0; j < d; j++)
      for (int i = 0; i < w; i++) {
        const float x = sinf(PI * i / (w - 1)), z = sinf(PI * j / (d - 1));
        l.h.push_back((int16_t)lroundf(high * 32 * x * z * (.5f + .5f * i / w) * (.7f + .3f * j / d)));
        l.c.push_back((uint8_t)(i * 3 < w ? MC_GRASS : j * 2 < d ? MC_DIRT : MC_STONE));
      }
    return l;
  }

  void turns() {
    int at = 0;
    LandPart l, u;
    for (const CellRect &q : hilly(6, 37, 22)) {
      check(!LandPart::take(m(), q, l, at), "land is taken");
      check(l.w == 37 && l.d == 22 && !l.level(), "as large as it was, and counted from its edge");
      LandPart t = l;
      for (int k = 0; k < 4; k++) t = t.turned(1, false);
      check(t == l && l.turned(2, false).turned(2, false) == l && l.turned(0, true).turned(0, true) == l && l.turned(3, true) == l.turned(0, true).turned(3, false), "four quarters are none");
      const LandPart s = l.turned(1, false);
      check(s.w == l.d && s.d == l.w && s.h[0] == l.h[(size_t)(l.d - 1) * l.w] && !s.level(), "a quarter goes clockwise, as with blocks");
      check(LandPart::unzip(l.zip(), u) && u == l && u.sum() == l.sum(), "packed and unpacked it is the same");
      // Put back where it was it changes nothing.
      const uint32_t sum = MapRoom::sum();
      Put p;
      p.x = q.i0, p.z = q.j0, p.y = at, p.soft = r.i(9), p.cover = false;
      check(lay(l, p), "it is put where it was: " + why);
      check(MapRoom::sum() == sum || !now(undo) || MapRoom::sum() == sum, "which changes nothing, or can be taken back");
      mapRoom.forget();
    }
    check(LandPart::take(m(), {0, 0, 0, 0}, l, at) && LandPart::take(m(), {-3, 0, 9, 9}, l, at) && LandPart::take(m(), {0, 0, 300, 20}, l, at), "too small, too large and outside are refused");
  }
  // A hill on flat ground: its heights, its edge, and what is left alone.
  void rules(vec3 p) {
    const LandPart l = hill(24, 20, 6);
    check(!l.level(), "the hill begins at its edge");
    Put q;
    q.x = m().cx(p.x) - 12, q.z = m().cz(p.z) - 10, q.y = LandPart::fine(m().base[cell(m().cx(p.x), m().cz(p.z))]), q.soft = 0;
    const CellMap was = m();
    const uint32_t sum = MapRoom::sum();
    stand(p);
    check(lay(l, q), "a hill is put down: " + why);
    int bad = 0, covers = 0;
    for (int j = 0; j < l.d; j++)
      for (int i = 0; i < l.w; i++) {
        const size_t c = cell(q.x + i, q.z + j), n = (size_t)j * l.w + i;
        bad += m().base[c] != (q.y + l.h[n]) / 32.f, covers += (m().under[c] & 15) != l.c[n];
      }
    check(!bad && !covers, fmt("every cell is as high as in the part, and has its cover: %d, %d", bad, covers));
    check(gSeat->hero.p.y > m().land(gSeat->hero.p.x, gSeat->hero.p.z) - .3f, "whoever stands there is lifted");
    int out = 0;
    for (size_t c = 0; c < m().base.size(); c++) {
      const int i = (int)(c % (size_t)m().GX) - q.x, j = (int)(c / (size_t)m().GX) - q.z;
      if (i < 0 || j < 0 || i >= l.w || j >= l.d) out += m().base[c] != was.base[c] || m().under[c] != was.under[c];
    }
    check(!out, "and nothing else has changed");
    check(now(undo) && MapRoom::sum() == sum && m().base == was.base && m().under == was.under, "it can be taken back, every cell of it: " + why);
    check(now(redo) && MapRoom::sum() != sum && now(undo) && MapRoom::sum() == sum, "and done again");
    // Soft: no step at the edge.
    q.soft = 7, q.y += 5 * 32;
    check(lay(l, q), "with a soft edge: " + why);
    float step = 0;
    for (int j = -1; j <= l.d; j++) step = std::max(step, fabsf(m().base[cell(q.x, q.z + j)] - m().base[cell(q.x - 1, q.z + j)]));
    check(step < .6f, fmt("which has no step: %.2f m", step));
    now(undo);
    q.cover = false, check(lay(l, q), "the heights alone"), covers = 0;
    for (size_t c = 0; c < m().under.size(); c++) covers += m().under[c] != was.under[c];
    check(!covers && now(undo) && MapRoom::sum() == sum, "leave grass and paving as they are");
    // Blocks, streets of the city, water and what every map needs.
    vec3 water = p;
    for (int n = 0; n < 200000; n++)
      if (const int i = r.i(m().GX), j = r.i(m().GZ); (m().under[cell(i, j)] & 15) == MC_WET && !m().outsideAt(i, j)) {
        water = {m().X0 + i + .5f, 0, m().Z0 + j + .5f};
        break;
      }
    int kinds[4] = {0, 0, 0, 0}, moved = 0, laid = 0;
    for (int n = 0; n < 240; n++) {
      vec3 a = n % 8 == 0 ? vec3{m().place.home.x, 0, m().place.home.z} : vec3{m().X0 + r.f() * m().GX, 0, m().Z0 + r.f() * m().GZ};
      if (n % 8 == 1) a = water;
      q.x = m().cx(a.x) - r.i(24), q.z = m().cz(a.z) - r.i(20), q.y = r.i(20 * 32), q.soft = r.i(20), q.turn = r.i(4), q.mirror = r.chance(.5f), q.cover = r.chance(.5f);
      const Shaping k(const_cast<CellMap &>(was));
      if (!lay(l, q)) {
        check(MapRoom::sum() == sum, "what is refused changes nothing: " + why);
        continue;
      }
      laid++;
      for (size_t c = 0; c < m().base.size(); c++) {
        const int i = (int)(c % (size_t)m().GX), j = (int)(c / (size_t)m().GX), u = was.under[c] & 15;
        const bool near = i >= q.x && j >= q.z && i < q.x + 24 && j < q.z + 24;
        if (!near) continue;
        const bool fixed[4] = {!k.bare(i, j), u == MC_ROAD || u == MC_WALK || u == MC_TRACK, u == MC_WET, k.needed(k.mid(i), k.mid(j, true))};
        for (int f = 0; f < 4; f++) kinds[f] += fixed[f];
        if (fixed[0] || fixed[1] || fixed[2] || fixed[3]) moved += m().base[c] != was.base[c] || m().under[c] != was.under[c] || m().y[c] != was.y[c];
      }
      check(now(undo) && MapRoom::sum() == sum, "taken back");
    }
    printf("%d of 240 laid; beside %d cells with blocks, %d of streets, %d of water, %d of places\n", laid, kinds[0], kinds[1], kinds[2], kinds[3]);
    check(laid > 30 && kinds[0] && kinds[1] && kinds[2] && kinds[3], "there were some of each");
    check(!moved, fmt("none of these has changed: %d", moved));
    mapRoom.forget();
  }
  // A street that somebody has drawn goes over the new land.
  void street() {
    const uint32_t sum = MapRoom::sum();
    MapStep s;
    vec3 p;
    bool drawn = false;
    for (int n = 0; n < 3000 && !drawn; n++) {  // where nothing is in the way, and the hill has room
      p = {r.r(m().X0 + 60.f, m().X0 + m().GX - 60.f), 0, r.r(m().Z0 + 60.f, m().Z0 + m().GZ - 60.f)};
      const Shaping k(*gMapInUse.cells);
      bool free = true;
      for (int j = -10; j <= 10 && free; j++)
        for (int i = -12; i <= 12 && free; i++) free = LandPart::open(k, m().cx(p.x) + i, m().cz(p.z) + j);
      s.what = MapStep::ROAD, s.type = 0, s.p = {{p.x - 30, p.z}, {p.x + 30, p.z}};
      drawn = free && now(s);
    }
    check(drawn, "a street: " + why);
    const int id = m().road.back().id;
    const std::vector<vec3> way = m().road.back().p;
    LandPart l = hill(24, 20, 2.5f);
    Put q;
    q.x = m().cx(p.x) - 12, q.z = m().cz(p.z) - 10, q.y = LandPart::fine(m().base[cell(m().cx(p.x), m().cz(p.z))]), q.soft = 4;
    check(lay(l, q), "a hill below it: " + why);
    const MapRoad &w = m().road[(size_t)CellMap::find(m().road, id)];
    check(w.p.size() == way.size(), "the street is still there");
    int off = 0;
    for (float x = p.x - 11; x < p.x + 11; x += 1) {
      const Shaping k(const_cast<CellMap &>(m()));
      const Shaping::On o = k.nearest({x, p.z}, 3);
      off += o.road < 0 || fabsf(o.p.y - m().land(x, p.z)) > .3f;
      off += (m().coverAt(m().cx(x), m().cz(p.z)) != MC_ROAD);
    }
    check(!off, fmt("and lies on the land that was worked out for it: %d places do not", off));
    file();  // which makes everybody forget his steps
    mapRoom.replace(startMap), mapRoom.forget();
    check(MapRoom::sum() == sum, "the map is as it was");
  }
  CellMap startMap;

  void rubbish(vec3 p) {
    const uint32_t sum = MapRoom::sum();
    const LandPart l = hill(9, 7, 3);
    LandPart u;
    const std::vector<uint8_t> raw = l.pack();
    int took = 0;
    for (int n = 0; n < 60000; n++) {
      std::vector<uint8_t> v = raw;
      for (int k = 1 + r.i(3); k > 0; k--) {
        const int how = r.i(5);
        if (how == 0) v.resize((size_t)r.i((int)v.size() + 1));
        else if (how == 1) v.push_back((uint8_t)r.i(256));
        else if (!v.empty()) v[(size_t)r.i((int)v.size())] = (uint8_t)(how == 2 ? r.i(256) : how == 3 ? r.i(9) : 255 - r.i(3));
      }
      if (!LandPart::unpack(v, u)) continue;
      took++;
      check(u.pack() == v && !u.level() && !u.none() && u.turned(4, false) == u, "what is taken has only one way to be written");
    }
    printf("%d of 60000 damaged pieces of land still make sense\n", took);
    auto refuse = [&](const char *what, const std::function<void(LandPart &)> &f) {
      LandPart v = l;
      f(v), check(!LandPart::unpack(v.pack(), u), std::string("refused: ") + what);
    };
    refuse("not counted from its edge", [](LandPart &v) { for (int16_t &h : v.h) h += 40; });
    refuse("streets in it", [](LandPart &v) { v.c[5] = MC_ROAD; });
    refuse("an unknown cover", [](LandPart &v) { v.c[5] = MC_COUNT; });
    refuse("only water", [](LandPart &v) { v.h.assign(v.h.size(), 0), v.c.assign(v.c.size(), MC_WET); });
    refuse("water with a height", [](LandPart &v) { v.c[(size_t)v.w * 3 + 4] = MC_WET, v.h[(size_t)v.w * 3 + 4] = 9; });
    refuse("higher than a map", [](LandPart &v) { v.h[(size_t)v.w * 3 + 4] = LandPart::HIGH + 1; });
    refuse("too wide", [](LandPart &v) { v.w = 201, v.d = 2, v.h.assign(402, 0), v.c.assign(402, MC_GRASS); });
    std::string bomb = l.zip();
    bomb[0] = bomb[1] = bomb[2] = (char)255, bomb[3] = 127;
    check(!LandPart::unzip(bomb, u) && !LandPart::unzip("", u) && !LandPart::unzip(std::string((size_t)LandPart::ZIP + 1, 'x'), u), "too large is refused before any memory is taken");
    // Blocks are no land, and neither can be put down as the other.
    Put q;
    q.x = m().cx(p.x), q.z = m().cz(p.z), q.y = 160;
    mapRoom.forget();
    check(!now(MapStep::lay(l.sum(), q)) && why == MapRoom::RESEND, "land that nobody has sent cannot be put down: " + why);
    const BlockPart &b = ReshapeTest::kept();
    MapStep put;
    put.what = MapStep::PUT, put.put(l.sum(), BlockPart::Put());
    check(now(MapStep::give(l.zip(), true)[0]) && !now(put) && why == MapRoom::RESEND, "land is not put down as blocks: " + why);
    check(now(MapStep::give(b.zip())[0]) && !now(MapStep::lay(b.sum(), q)) && why == MapRoom::RESEND, "nor blocks as land: " + why);
    check(!now(MapStep::give(b.zip(), true)[0]) && !now(MapStep::give(l.zip())[0]), "nor given as such: " + why);
    static const float ODD[] = {0, -1, 1, 3999, -3999, 4001, 1e9f, NAN, INFINITY, .5f, 200, 201, 60, 61};
    int did = 0;
    for (int n = 0; n < 4000; n++) {
      MapStep s = r.chance(.2f) ? MapStep::give(l.zip(), true)[0] : MapStep::lay(r.chance(.8f) ? l.sum() : r.i(1 << 22), q);
      if (r.chance(.5f)) s.type = r.i(32);
      if (r.chance(.2f)) s.p.resize((size_t)r.i(5));
      for (vec2 &v : s.p) {
        if (r.chance(.4f)) v.x = ODD[r.i(14)];
        if (r.chance(.4f)) v.y = ODD[r.i(14)];
      }
      did += now(s) && s.what == MapStep::LAY;
      Writer w;
      pass(w, s);
      if (r.chance(.5f) && !w.b.empty()) w.b[(size_t)r.i((int)w.b.size())] = (uint8_t)r.i(256);
      Reader in(w.b.data(), w.b.size());
      MapStep back;
      pass(in, back);
      if (!in.bad && back.what < MapStep::BACK) did += now(back) && back.what != MapStep::GIVE;
      if (n % 50 == 49) {  // before the first of them is forgotten
        while (now(undo)) {}
        check(MapRoom::sum() == sum, "all of it can be taken back");
      }
    }
    while (now(undo)) {}
    check(did > 50 && MapRoom::sum() == sum, fmt("%d steps with anything in them were done and taken back", did));
    // The folder.
    const std::string dir = LandFiles::folder();
    check(dir == T.dir + "/land", "the land of a test is not that of the player");
    LandFiles f;
    f.look();
    check(f.all.empty() && !f.bad && !f.keep("MY HILL", l) && f.all.size() == 1 && f.all[0].part == l && f.all[0].name == "MY HILL", "one is kept");
    check(f.keep("my-hill", l) && f.keep("MY HILL", l) && f.keep("", l) && f.keep("../X", l) && f.fresh() == "LAND 1", "not twice, and not under any name");
    std::string s, w;
    check(readFile(dir + "/my-hill.land", 1 << 20, s), "it has a file of its own");
    LandFiles::Kept k;
    int good = 0;
    for (int n = 0; n < 4000; n++) {
      std::string v = s;
      if (r.chance(.3f)) v.resize((size_t)r.i((int)v.size()));
      else v[(size_t)r.i((int)v.size())] ^= (char)(1 << r.i(8));
      good += LandFiles::read(v, k, w);
    }
    PartFiles::Kept no;
    check(!good && !PartFiles::read(s, no, w), fmt("a damaged file is never taken, nor land for blocks: %d", good));
    Saves::write(dir, "broken.land", s.substr(0, s.size() - 3)), Saves::write(dir, "note.txt", "hello"), f.look();
    check(f.all.size() == 1 && f.bad == 1, "the damaged one is left out and counted");
    for (const std::string &o : disk::list(dir)) disk::drop(dir + "/" + o);
    mapRoom.forget();
  }

  // ---- a second computer, and a list of the same steps as text ----
  MapStep any(int n, int kind = -1) {  // rounded, as Building::decide does it
    Writer w;
    MapStep s = chance(n, kind), q;
    pass(w, s);
    Reader in(w.b.data(), w.b.size());
    return pass(in, q), check(!in.bad, "the step arrives"), q;
  }
  MapStep chance(int n, int kind) {
    const vec2 p{r.r(-300, 300), r.r(-300, 300)}, q = p + vec2{r.r(-90, 90), r.r(-90, 90)};
    const int h = BlockPart::ground(m(), std::max(0, std::min(m().GX - 1, m().cx(p.x))), std::max(0, std::min(m().GZ - 1, m().cz(p.y))));
    MapStep s;
    s.p = {p};
    switch (kind < 0 ? r.i(24) : kind) {
      case 0:
      case 1:
      case 2: {
        s.p.clear(), s.what = MapStep::STROKES, s.id = n / 3;
        for (int k = 1 + r.i(3); k > 0; k--) {
          Stroke d;
          static const int COVER[] = {MC_GRASS, MC_DIRT, MC_WET, MC_PLAZA, MC_STONE};
          d.tool = r.i(Stroke::TOOLS), d.p = {p.x + k, m().Y0 + h * .5f + r.r(-1, 3), p.y}, d.q = {q.x, d.p.y + 1, q.y}, d.R = r.r(2, 14), d.amount = r.r(-2, 2);
          d.cover = d.tool == Stroke::BLEND ? r.i(BLENDS) : COVER[r.i(5)], d.walks = r.chance(.3f), d.fixed = r.chance(.3f), d.depth = r.r(.4f, 4);
          if (r.chance(.3f)) d.till = d.p.y;
          s.dab.push_back(d);
        }
        return s;
      }
      case 3: return s.what = MapStep::ROAD, s.type = r.i(ROAD_TYPE_N), s.p = {p, q, q + vec2{r.r(-90, 90), r.r(-90, 90)}}, s;
      case 4: return MapStep::high(r.i(ROAD_TYPE_N), {{p.x, m().Y0 + h * .5f + 5, p.y}, {q.x, m().land(q.x, q.y), q.y}}, {1, (uint8_t)r.i(2)});
      case 5: return s.what = MapStep::PATH, s.p = {p, q}, s;
      case 6: return s.what = r.chance(.5f) ? MapStep::RUB_ROAD : MapStep::ADOPT, s.p.clear(), s.id = m().road[(size_t)r.i((int)m().road.size())].id, s;
      case 7: return s.what = MapStep::FILL, s.type = r.i(CH_N), s.id = r.i(900), s;
      case 8: return s.what = r.chance(.5f) ? MapStep::CLEAR : MapStep::RUB_PATH, s;
      case 9: return s.what = r.chance(.5f) ? MapStep::TAKE : MapStep::DYE, s.type = s.what == MapStep::DYE ? 1 + r.i(MM_COUNT - 1) : 0, s.id = std::max(0, h + r.i(8)), s;
      case 10: {
        const int i = r.i((int)m().tree.size());
        const CellMap::Tree was = m().tree[(size_t)i];
        CellMap::Tree to = was;
        to.x += r.r(-4, 4), to.z += r.r(-4, 4);
        return MapStep::tree(i + 1, was, r.chance(.7f) ? &to : nullptr);
      }
      case 11: {
        const MapHouse &k = m().house[(size_t)r.i((int)m().house.size())];
        Homes::Look l;
        l.high = 60 + r.i(300);
        if (r.chance(.5f)) l.wall = r.i(1 << 24), l.glass = r.i(60);
        return MapStep::home(k.id + 1, Shaping::front(k), {0, 0}, l);
      }
      case 12: return MapStep::deck(p, q, r.r(1.5f, 6), m().Y0 + h * .5f + 6, r.chance(.2f), n / 2);
      case 13: return s.what = MapStep::SURFACE, s.id = (int)lroundf((m().Y0 + h * .5f + r.r(-1, 1)) * CellMap::WET) - CellMap::WET_LOW, s;
      case 14:
      case 15: {
        LandPart l;
        int at = 0;
        const int i = r.i(m().GX - 60), j = r.i(m().GZ - 60);
        if (LandPart::take(m(), {i, j, i + 5 + r.i(50), j + 5 + r.i(50)}, l, at)) return s.what = MapStep::DRAIN, s;
        for (const MapStep &g : MapStep::give(l.zip(), true)) check(now(g, 1), "given: " + why);
        land_ = KeptFile::write("ANY", l);
        Put t;
        t.x = m().cx(p.x), t.z = m().cz(p.y), t.y = LandPart::fine(m().Y0 + h * .5f + r.r(-1, 1)), t.soft = r.i(20), t.turn = r.i(4), t.mirror = r.chance(.5f), t.cover = r.chance(.5f);
        return MapStep::lay(l.sum(), t);
      }
      case 16:  // through whatever hill is there, so most of them are refused
      case 17: {
        const vec2 a = p + norm(q - p) * std::min(150.f, len(q - p));
        const float y = floorf(std::min(m().land(p.x, p.y), m().land(a.x, a.y)) * 4) / 4 - r.r(0, 7);
        return MapStep::tunnel({p.x, y, p.y}, {a.x, y + r.r(-1, 1), a.y}, r.r(1.5f, 12), r.chance(.5f) ? MC_PLAZA : MC_STONE);
      }
      case 18:
      case 19: {
        static const int COVER[] = {MC_GRASS, MC_DIRT, MC_PLAZA, MC_STONE};
        Earth::Job t;
        const float y = m().land(p.x, p.y);
        t.work = r.i(Earth::WORKS), t.cover = COVER[r.i(4)], t.from = COVER[r.i(4)], t.lift = r.r(-2, 2), t.at = p;
        if (t.work < Earth::PAINT && r.chance(.5f)) t.cover = 0;
        t.q.round = r.chance(.5f), t.q.at = p, t.q.half = {r.r(1, 20), r.r(1, 20)}, t.q.yaw = r.chance(.5f) ? 0 : r.r(-3, 3), t.q.hi = 1;
        t.lo = y - r.r(0, 5), t.hi = y + r.r(.5f, 6);
        for (int k = 1 + r.i(MapStep::POINTS - 1); k > 0; k--) t.cell.push_back(p + vec2{(float)r.i(20), (float)r.i(20)});
        return MapStep::earth(t, t.work == Earth::CELLS ? n / 3 : 0);
      }
      case 20:
      case 21: {
        static const int TOOL[] = {Stroke::RAISE, Stroke::LEVEL, Stroke::SMOOTH, Stroke::RAMP};
        Stroke d;
        const int up = BlockStrokes::top(m(), std::max(0, std::min(m().GX - 1, m().cx(p.x))), std::max(0, std::min(m().GZ - 1, m().cz(p.y))));
        d.tool = TOOL[r.i(4)], d.p = {p.x, m().Y0 + (up >= 0 ? up : h) * .5f, p.y}, d.q = {p.x + r.r(3, 12), d.p.y + r.r(-3, 6), p.y + r.r(-9, 9)},
            d.R = r.r(1.5f, 9);
        d.amount = .5f * (1 + r.i(3)) * (r.chance(.4f) ? -1.f : 1.f);
        if (r.chance(.3f)) d.till = d.p.y + 1;
        return MapStep::mould(d, 1 + r.i(MM_COUNT - 1), n / 3);
      }
      default: return ReshapeTest::anyBlocks(r, n);
    }
  }
  std::string land_;  // the last land that was given, as a file
  void together() {
    const CellMap start = m();
    record();
    int laid = 0;
    for (int n = 0; n < 300; n++) {
      MapStep s = any(n);
      if (r.chance(.2f)) s = r.chance(.7f) ? undo : redo;
      const int what = s.what;
      laid += now(s, what == MapStep::LAY ? 1 : r.i(3)) && what == MapStep::LAY;
    }
    check(laid > 4, fmt("%d pieces of land among them", laid));
    repeat(start);
    mapRoom.replace(start), mapRoom.forget();
  }
  // One builder, and MapScript with the text of his steps on a map of its own, without the game: tools/mapedit.cpp runs the same.
  void text() {
    CellMap other = m();
    const CellMap start = m();
    MapScript script;
    std::map<int, int> done;
    int no = 0;
    auto open = [&](const std::string &, std::string &s, std::string &) { return s = land_, true; };
    auto both = [&](const MapStep &s) {
      if (s.what == MapStep::GIVE || s.what == MapStep::PUT) return false;
      if (s.what == MapStep::LAY) {
        for (const MapStep &g : MapStep::give(landOf().zip(), true)) check(now(g), "given: " + why);
        check(script.one(other, "hold any.land", open, why), "held: " + why);
      }
      const std::string t = StepLines::text(m(), s);
      check(!t.empty(), fmt("step %d has a text", s.what));
      const bool ok = now(s);
      std::string also;
      check(script.run(other, t, open, also) == ok, "both do it or neither: " + t + why + " / " + also);
      if (!ok) no++;
      else done[s.what]++;
      return ok;
    };
    for (int n = 0; n < 500; n++) {
      both(r.chance(.12f) ? r.chance(.7f) ? undo : redo : any(n));
      if (n % 40 == 39)  // most places have no room for a road, or no water, so it takes many
        for (int kind : {3, 4, 6, 13})
          for (int k = 0; k < 150 && !both(any(n, kind)); k++) {}
      if (n % 100 == 99) check(MapFile::write(m()) == MapFile::write(other), fmt("the same file after %d steps", n + 1));
    }
    std::string kinds;
    for (const auto &k : done) kinds += fmt(" %d:%d", k.first, k.second);
    printf("as text: %d kinds of steps done, %d refused;%s\n", (int)done.size(), no, kinds.c_str());
    check(done.size() >= 12, "of many kinds");
    check(MapFile::write(m()) == MapFile::write(other), "the same steps as text give the same file as in the game");
    check(script.done > 100, "and it counts them");
    // Anything as a line: it only has to end, and what is taken has to have a text that says the same.
    std::vector<std::string> good;
    for (int n = 0; n < 200; n++)
      if (const std::string t = StepLines::text(m(), any(n)); !t.empty()) good.push_back(t.substr(0, t.find('\n')));
    static const char *const W[] = {"stroke", "raise", "ramp", "road", "street", "high-road", "set", "land", "fill", "old-town", "add", "brick", "box", "round", "wide", "from", "to", "at", "whole",
                                    "half", "pull", "copy", "put", "lay", "soft", "turn", "tree", "house", "high", "deck",
                                    "tunnel", "blocks", "earth", "cells", "fill-pit", "dye", "cut", "swap", "1", "2", "-3", "0.5", "7", "4000", "1e9", "nan", "", "#", "sum"};
    int took = 0;
    for (int n = 0; n < 40000; n++) {
      Level::Words w(good[(size_t)r.i((int)good.size())], StepLines::WORDS);
      for (int k = r.i(4); k > 0; k--) {
        const size_t at = (size_t)r.i((int)w.w.size());
        if (r.chance(.6f)) w.w[at] = W[r.i((int)(sizeof W / sizeof *W))];
        else if (r.chance(.5f)) w.w.insert(w.w.begin() + (long)at, W[r.i((int)(sizeof W / sizeof *W))]);
        else if (w.w.size() > 1) w.w.erase(w.w.begin() + (long)at);
      }
      const std::string l = w.rest();
      MapStep s, u;
      int sum = 0;
      if (!StepLines::read(m(), l, s, sum, why)) continue;
      took++;
      std::string t = StepLines::text(m(), s);
      check(!t.empty() && t.back() == '\n', "it has a text"), t.pop_back();
      check(StepLines::read(m(), t, u, sum, why) && StepLines::text(m(), u) == t + "\n", "a line that is written again says the same: " + l + " / " + t);
    }
    printf("%d of 40000 lines of rubbish make sense\n", took);
    check(took > 1000 && took < 39000, "some of them are steps");
    mapRoom.replace(start), mapRoom.forget();
  }
  LandPart landOf() {
    std::string name, no;
    LandPart l;
    check(KeptFile::read(land_, name, l, no), "the file can be read: " + no);
    return l;
  }

  void times() {
    LandPart l = hill(200, 200, 30);
    double worst = 0;
    const auto a = std::chrono::steady_clock::now();
    const size_t bytes = l.zip().size();
    LandHand h;
    h.hold(l);
    Put q;
    q.x = 300, q.z = 500, q.y = 300;
    h.tally(q);
    const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - a).count();
    mapRoom.worst = 0;
    check(lay(l, q), "the largest one: " + why), worst = mapRoom.worst;
    mapRoom.worst = 0;
    check(now(undo), "and back");
    printf("200 x 200 cells: %d bytes packed, %d in the hand, into the hand and shown in %.1f ms, put down in %.1f, taken back in %.1f\n", (int)bytes, (int)sizeof l, ms, worst, mapRoom.worst);
    mapRoom.forget();
  }

  // ---- with the keys ----
  std::string value(const char *name) {
    for (const PanelRow &q : editor.panel().row)
      if (q.name == name) return q.value;
    return "-";
  }
  void key(int code, const char *text = "") {
    DeskEvent e;
    e.kind = DeskEvent::KEY_DOWN, e.code = code, e.text = text;
    if (!(editor.naming.open && editor.naming.event(e))) editor.event(e);
    T.frames(1);
  }
  void keys(vec3 p) {
    LandHand &h = editor.map.land_;
    MapStep s;
    s.what = MapStep::STROKES, s.id = 9001;
    for (int n = 0; n < 5; n++) {
      Stroke d;
      d.p = d.q = {p.x - 14 + n, p.y, p.z - 10}, d.R = 9, d.amount = 1.2f, s.dab.push_back(d);
    }
    check(now(s), "a hill to be copied: " + why), mapRoom.forget();
    const uint32_t sum = MapRoom::sum();
    stand(p), wait(p);
    T.swap();
    ware(Editor::LAND, "Copy land");
    check(!h.on && value("Along x") == "40.0 m", "a square is to be chosen first: " + value("Along x"));
    for (int n = 0; n < 16; n++) T.tap(K_TRE), T.tap(K_INDY);
    check(h.size.x == 24 && h.size.y == 24, "U and N make it smaller");
    const vec3 from{p.x - 12, p.y + 4, p.z - 10}, to{p.x + 12, p.y, p.z + 8};
    T.aim(from, {-14, 16, 12});
    T.look("land-1-square");
    T.tap(K_FIRE);
    check(h.on && h.kept < 0 && h.part.w == 24 && MapRoom::sum() == sum, "a click takes it into the hand: " + editor.say);
    T.tap(K_SHOVE), T.tap(K_V);
    check(h.turn == 3 && h.mirror && value("Turned") == "270 deg, mirrored", "L turns it and V mirrors it: " + value("Turned"));
    T.tap(K_V), T.tap(K_KICK);
    check(h.now == h.part, "and back");
    T.tap(K_HEEL), T.tap(K_HEEL), T.tap(K_HORN);
    check(h.soft == 6 && value("Soft edge") == "6 m" && h.up == .125f, "K makes the edge harder, H lifts it");
    T.tap(K_BOARD);
    T.aim(to, {-14, 16, 12});
    T.look("land-2-in-hand");
    T.tap(K_OLLIE);
    const Put q = h.place(editor.at);
    T.aim(to + vec3{5, 0, 5}, {-14, 16, 12});
    check(h.set && h.place(editor.at) == q, "SPACE keeps it where it is");
    T.tap(K_FIRE), settle();
    check(MapRoom::sum() != sum && mapRoom.done[0].size() == 1 && h.on && !h.set, "a click puts it there, in one step: " + editor.say);
    const size_t top = (size_t)(std::max_element(h.now.h.begin(), h.now.h.end()) - h.now.h.begin());
    check(fabsf(m().base[cell(q.x + (int)top % h.now.w, q.z + (int)top / h.now.w)] - (q.y + h.now.h[top]) / 32.f) < .1f, "as high as it was shown");
    wait(p);
    T.look("land-3-put");
    T.tap(K_T), settle();
    check(MapRoom::sum() == sum, "T takes it back");
    key(41);
    check(editor.naming.open && editor.naming.text == "LAND 1", "; asks for a name");
    T.tap(K_OK);
    check(!editor.naming.open && landFiles.all.size() == 1 && landFiles.all[0].part == h.part, "it is kept: " + editor.say);
    T.tap(K_AIM);
    check(!h.on && editor.mapping(), "the right button puts it away");
    ware(Editor::LAND, "Kept land");
    check(h.on && !h.kept && editor.panel().title == "LAND 1", "the kept ones come into the hand by themselves: " + editor.panel().title);
    key(33);
    check(!h.cover && value("Grass and paving") == "Stay as they are", "[ leaves the cover away");
    T.aim(to, {-14, 16, 12});
    T.tap(K_FIRE), settle();
    check(MapRoom::sum() != sum && mapRoom.done[0].size() == 1, "a click puts it down: " + editor.say);
    // As when somebody new has come: it is sent once more.
    now(undo), mapRoom.forget();
    T.aim(to, {-14, 16, 12});
    T.tap(K_FIRE), settle(), settle();
    check(MapRoom::sum() != sum, "also when nobody knows it any more: " + editor.say);
    now(undo);
    T.tap(K_AIM), T.swap();
    const std::string dir = LandFiles::folder();
    for (const std::string &o : disk::list(dir)) disk::drop(dir + "/" + o);
    remove(dir.c_str());
  }
  // Steps between two covers or materials are drawn as the line they stand for. No gap opens, the land stays as high as it is, and patterns stay sharp.
  struct Seen {  // the picture of 32 x 32 cells from above, drawn as four tiles
    static constexpr int N = 32;
    std::vector<Mesh> tile;
    float x0, z0;
    bool blocks;
    float y = 0;  // of the tops of the blocks
    Seen(int i, int j, bool on, float top) : x0((float)m().X0 + i), z0((float)m().Z0 + j), blocks(on), y(top) {
      for (int k = 0; k < 4; k++) {
        Kit kit;
        const int a = i + (k & 1) * N / 2, b = j + (k >> 1) * N / 2;
        if (on) {
          Kit::MelGrid g(a, b, N / 2, 1, 1);
          kit.melWalls(g, true, a, b);
        } else
          kit.melGround(a, b, N / 2, 1, false);
        tile.push_back(kit.mesh);
      }
    }
    // The colour at a point, counted in cells from the corner; -1: a hole.
    int at(float u, float v) const {
      const int own = (u >= N / 2) + 2 * (v >= N / 2);
      int c = -1;
      for (int k = 0; k < 4 && c < 0; k++) c = in(tile[(size_t)(own ^ k)], x0 + u, z0 + v);  // a cell with a moved corner reaches into the next tile
      return c;
    }
    int in(const Mesh &q, float x, float z) const {
      for (size_t t = 0; t + 2 < q.i.size(); t += 3) {
        const Vtx &a = q.v[q.i[t]], &b = q.v[q.i[t + 1]], &c = q.v[q.i[t + 2]];
        if (blocks && (fabsf(a.p.y - y) > .01f || fabsf(b.p.y - y) > .01f || fabsf(c.p.y - y) > .01f)) continue;
        auto side = [&](const Vtx &p, const Vtx &o) { return (o.p.x - p.p.x) * (z - p.p.z) - (o.p.z - p.p.z) * (x - p.p.x); };
        const float A = side(a, b), B = side(b, c), C = side(c, a);
        if ((A >= 0 && B >= 0 && C >= 0) || (A <= 0 && B <= 0 && C <= 0)) return a.c[0] << 16 | a.c[1] << 8 | a.c[2];
      }
      return -1;
    }
  };
  static int ink(const Finish &f) { return MB::b8(f.col.x) << 16 | MB::b8(f.col.y) << 8 | MB::b8(f.col.z); }
  void borders(vec3 p) {
    typedef std::function<bool(int, int)> Fn;
    CellMap &map = *gMapInUse.cells;
    const int i0 = m().cx(p.x) - 16, j0 = m().cz(p.z) - 16, R = 28;  // R: painted all round, so that nothing else has a say
    const Fn stairs[] = {[](int i, int j) { return j * 3 > i; }, [](int i, int j) { return j * 2 < 40 - i; }, [](int i, int j) { return j > i; },
                         [](int i, int j) { return i * 5 > j + 40; }};
    const Fn sharp[] = {[](int i, int j) { return ((i ^ j) & 1) != 0; }, [](int i, int j) { return (((i >> 1) ^ (j >> 1)) & 1) != 0; },
                        [](int i, int) { return i % 5 == 0; }};
    // where the line runs, as its distance from a point: through the middle of the treads of those steps
    const std::function<float(float, float)> line[] = {[](float u, float v) { return (v - u / 3 - .5f) / 1.054f; }, nullptr,
                                                       [](float u, float v) { return (v - u - .5f) / 1.414f; }, nullptr};
    auto look = [&](const auto &s, const Fn &f, int yes, int no, bool steps, const std::function<float(float, float)> &way, const std::string &what,
                    float rim = 1) {  // rim: so much at the edge is not looked at
      int hole = 0, odd = 0, off = 0, moved = 0;
      for (int n = 0; n < 6000; n++) {
        const float u = r.r(rim, Seen::N - rim), v = r.r(rim > 1 ? 0 : 1, Seen::N - 1);
        const int c = s.at(u, v), i = (int)u, j = (int)v;
        if (fabsf(u - roundf(u)) < .004f || fabsf(v - roundf(v)) < .004f) continue;  // cut cells lie 3 mm over the next ones
        hole += c == -1, odd += c != -1 && c != yes && c != no;
        const bool own = (c == yes) == f(i, j);
        moved += !own;
        if (!own) {  // half a cell at most
          bool near = false;
          for (int k = 0; k < 9; k++) near |= f((int)floorf(u + (k % 3 - 1) * .51f), (int)floorf(v + (k / 3 - 1) * .51f)) != f(i, j);
          off += !near;
        }
        if (way) {
          const float d = way(u, v);
          if (fabsf(d) > .12f) off += (c == yes) != (d > 0);
        }
      }
      check(!hole && !odd, what + fmt(": %d holes and %d other colours in 6000 points", hole, odd));
      check(!off, what + fmt(": %d points are on the wrong side", off));
      check(steps ? moved > 25 : !moved, what + fmt(": the border has moved over %d points", moved));
    };
    const std::vector<uint8_t> flag = map.flag;
    auto paint = [&](const Fn &f, int yes, int no) {
      for (int j = -R; j < Seen::N + R; j++)
        for (int i = -R; i < Seen::N + R; i++)
          if (uint8_t &c = map.flag[cell(i0 + i, j0 + j)]; true) c = (uint8_t)((c & ~15) | (f(i, j) ? yes : no));
    };
    for (int k = 0; k < 4; k++) {
      paint(stairs[k], MC_DIRT, MC_GRASS);
      const Seen s(i0, j0, false, 0);
      look(s, stairs[k], ink(Kit::melCover(MC_DIRT)), ink(Kit::melCover(MC_GRASS)), true, line[k], fmt("steps %d on land", k));
      float worst = 0;
      for (const Mesh &q : s.tile)
        for (const Vtx &v : q.v) worst = std::max(worst, fabsf(v.p.y - m().land(v.p.x, v.p.z)));
      check(worst < .002f, fmt("the land is drawn as high as it is: %.4f", worst));
    }
    for (int k = 0; k < 3; k++) {
      paint(sharp[k], MC_DIRT, MC_GRASS);
      look(Seen(i0, j0, false, 0), sharp[k], ink(Kit::melCover(MC_DIRT)), ink(Kit::melCover(MC_GRASS)), false, nullptr, fmt("pattern %d on land", k));
    }
    // Along a road the kerb follows the line, as wide as anywhere else.
    paint(stairs[0], MC_WALK, MC_ROAD);
    {
      const Seen s(i0, j0, false, 0);
      const int kerb = ink(Kit::melCover(MC_WALK, true));
      int in = 0, wrong = 0;
      for (int n = 0; n < 6000; n++) {
        const float u = r.r(1, Seen::N - 1), d = r.r(-.8f, 1.3f), v = u / 3 + .5f + d * 1.054f;
        if (v < 1 || v > Seen::N - 1 || fabsf(d) < .08f || fabsf(d - .5f) < .08f) continue;
        in++, wrong += (s.at(u, v) == kerb) != (d > 0 && d < .5f);
      }
      check(in > 1000 && !wrong, fmt("the kerb is a strip along the line: %d of %d points are wrong", wrong, in));
    }
    map.flag = flag;
    // The tops of blocks.
    Blocks::Region q;
    q.at = {m().X0 + i0 + 16.f, m().Z0 + j0 + 16.f}, q.half = {16, 16}, q.lo = (int)floorf((p.y - m().Y0) * 2), q.hi = q.lo + 6;
    check(now(MapStep::blocks(MapStep::ADD, q, MM_BRICK)), "a platform: " + why);
    for (int k = 0; k < 4; k++) {
      const Fn &f = k < 3 ? stairs[k] : sharp[0];
      std::vector<Blocks::Spot> v;
      for (int j = 0; j < 32; j++)
        for (int i = 0; i < 32; i++)
          if (f(i, j)) v.push_back({i0 + i, j0 + j, q.hi - 1});
      int steps = 0;
      for (size_t a = 0; a < v.size(); a += MapStep::SPOTS, steps++) {
        const std::vector<Blocks::Spot> part(v.begin() + (long)a, v.begin() + (long)std::min(v.size(), a + MapStep::SPOTS));
        check(now(MapStep::blocks(MapStep::TINT, part, true, 900 + k * 40 + steps, MM_CREAM)), "painted: " + why);
      }
      look(Seen(i0, j0, true, m().Y0 + q.hi * .5f), f, ink(Kit::melFinish(MM_CREAM)), ink(Kit::melFinish(MM_BRICK)), k < 3, nullptr,
           fmt("steps %d on blocks", k));
      for (; steps; steps--) now(undo);
    }
    now(undo);
    // A seam: blocks that lie a little higher than the land around them. Both follow the line, and the land goes on below.
    struct Both {
      const Seen &on, &below;
      int at(float u, float v) const {
        const int c = on.at(u, v), g = below.at(u, v);
        return g == -1 || c == -1 ? g : c;
      }
    };
    const std::vector<float> high = map.y;
    const int lo = (int)floorf((p.y - m().Y0) * 2);
    for (const float lip : {.1f, .45f}) {  // the second one is a step, and the land does not follow
      for (int j = 0; j < Seen::N; j++)
        for (int i = 0; i < Seen::N; i++) {
          const size_t c = cell(i0 + i, j0 + j);
          map.y[c] = m().Y0 + (lo + 1) * .5f - lip, map.flag[c] = (uint8_t)((map.flag[c] & ~15) | MC_DIRT);
        }
      const Fn &f = stairs[0];
      std::vector<Blocks::Spot> v;
      for (int j = 0; j < Seen::N; j++)
        for (int i = 0; i < Seen::N; i++)
          if (f(i, j)) v.push_back({i0 + i, j0 + j, lo});
      int steps = 0;
      bool ok = true;
      for (size_t a = 0; a < v.size() && ok; a += MapStep::SPOTS, steps += ok) {
        const std::vector<Blocks::Spot> part(v.begin() + (long)a, v.begin() + (long)std::min(v.size(), a + MapStep::SPOTS));
        ok = now(MapStep::blocks(MapStep::ADD, part, true, 1900 + steps + (lip > .3f ? 400 : 0), MM_CREAM));
      }
      check(ok, "a floor of blocks: " + why);
      const Seen on(i0, j0, true, m().Y0 + (lo + 1) * .5f), below(i0, j0, false, 0);
      if (lip < .3f)
        look(Both{on, below}, f, ink(Kit::melFinish(MM_CREAM)), ink(Kit::melCover(MC_DIRT)), true, line[0], "a seam", 8);
      int moved = 0;
      for (int b = 0; b <= Seen::N; b++)
        for (int a = 0; a <= Seen::N; a++) moved += Kit::melCorner(i0 + a, j0 + b).mixed;
      check(lip < .3f ? moved > 20 : !moved, fmt("%d corners on a seam with a lip of %.2f", moved, lip));
      for (; steps; steps--) now(undo);
      map.y = high, map.flag = flag;
    }
  }
};
// ---- how two things meet: BlendKind ----
struct BlendTest : LandTest {
  using LandTest::LandTest;
  static MapStep edge(vec3 at, float R, int kind, int pull) {
    MapStep s;
    Stroke q;
    q.tool = Stroke::BLEND, q.p = q.q = at, q.R = R, q.cover = kind;
    return s.what = MapStep::STROKES, s.id = pull, s.dab = {q}, s;
  }
  static int count(int kind) { return (int)std::count(m().blend.begin(), m().blend.end(), (uint8_t)kind); }
  void cells(vec3 p) {
    const uint32_t sum = MapRoom::sum();
    const CellMap was = m();
    for (int k = 1; k < BLENDS; k++) {
      check(now(edge(p, 5, k, 700 + k)), "a brush for edges: " + why);
      check(count(k) > 60 && m().y == was.y && m().flag == was.flag && m().base == was.base && m().under == was.under,
            "it changes how edges look, and nothing else");
      check(MapRoom::sum() != sum, "two computers would notice");
      CellMap back;
      const std::string file = MapFile::write(m());
      check(MapFile::read(file, back, why) && back.blend == m().blend && MapFile::write(back) == file, "the file has it: " + why);
      std::string line = StepLines::text(m(), edge(p, 5, k, 700 + k));
      if (!line.empty()) line.pop_back();  // the end of the line
      MapStep s;
      int part = 0;
      check(line.find(std::string("edge ") + BLEND_KEYS[k]) != std::string::npos && StepLines::read(m(), line, s, part, why) &&
                StepLines::text(m(), s) == line + "\n" && s.dab[0].cover == k,
            "and so has a line of text: " + line + " " + why);
      check(now(undo) && MapRoom::sum() == sum, "taken back: " + why);
      check(now(redo) && count(k) > 60 && now(undo) && MapRoom::sum() == sum, "and done again");
    }
    check(now(edge(p, 5, BL_FADE, 720)) && now(edge(p + vec3{3, 0, 0}, 5, BL_MERGE, 720)) && now(undo) && MapRoom::sum() == sum,
          "one pull is taken back as one");
    // Somebody paints there meanwhile: only what he has not touched goes back.
    check(now(edge(p, 5, BL_FADE, 721)) && now(edge(p, 5, BL_ANGULAR, 722)) && MapRoom::sum() == sum && now(undo) && now(undo) && MapRoom::sum() == sum,
          "angular is as it always was");
    std::vector<uint8_t> raw(m().y.size(), BL_FADE);
    CellMap o = m();
    raw.back() = BLENDS;
    check(!o.unpackBlend(raw, why) && (raw.pop_back(), !o.unpackBlend(raw, why)) && o.blend == m().blend, "a damaged one is refused");
    for (int bad : {-1, (int)BLENDS}) check(!Shaping::sane(edge(p, 5, bad, 1).dab[0]), "there is no such edge");
    MapStep s;
    int part = 0;
    for (const char *t : {"stroke blend 0 4 0 wide 6", "stroke paint 0 4 0 wide 6 edge fade", "stroke blend 0 4 0 wide 6 edge soft"})
      check(!StepLines::read(m(), t, s, part, why), t);
  }
  // What edges look like comes along when land and blocks are copied, moved, turned and kept.
  void carried(vec3 p) {
    typedef PartsTest Parts;
    const CellMap start = m();
    mapRoom.forget();
    const int i0 = m().cx(p.x) - 14, j0 = m().cz(p.z) - 6;
    const CellRect from{i0, j0, i0 + 9, j0 + 6};
    LandPart l, u;
    int at = 0;
    check(!LandPart::take(m(), from, l, at) && l.blend.empty(), "land without such edges has none");
    const size_t plain = l.pack().size();
    CellMap &map = *gMapInUse.cells;
    auto paint = [&](int i, int j, int w, int d) {  // without any symmetry
      for (int k = 0; k < w * d; k++) map.setBlend(cell(i + k % w, j + k / w), (uint8_t)((k * 7 + k / 5) % BLENDS));
    };
    paint(i0, j0, 10, 7);
    check(!LandPart::take(m(), from, l, at) && l.blend.size() == 70 && l.pack().size() == plain + 70, "land takes the looks of its edges along");
    check(LandPart::unzip(l.zip(), u) && u == l && u.sum() == l.sum(), "also as bytes");
    LandPart t = l;
    for (int k = 0; k < 4; k++) t = t.turned(1, false);
    check(t == l && !(l.turned(1, false) == l) && l.turned(0, true).turned(0, true) == l && l.turned(1, false).blend[0] == l.blend[60], "and turned");
    std::string name, why_;
    check(KeptFile::read(KeptFile::write("EDGES", l), name, u, why_) && u == l, "and in a file");
    std::vector<uint8_t> raw = l.pack();
    raw.back() = BLENDS;
    check(!LandPart::unpack(raw, u), "one that there is not is refused");
    std::fill(raw.end() - 70, raw.end(), (uint8_t)0);
    check(!LandPart::unpack(raw, u), "and so are bytes that say nothing");
    raw = l.pack(), raw.pop_back();
    check(!LandPart::unpack(raw, u), "and too few");
    const uint32_t sum = MapRoom::sum();
    for (int k = 0; k < 8; k++) {
      Put q;
      q.x = i0 + 14, q.z = j0, q.y = at, q.soft = 0, q.turn = k & 3, q.mirror = k > 3;
      check(lay(l, q), "it is put down: " + why);
      const LandPart w = l.turned(q.turn, q.mirror);
      int bad = 0;
      for (int c = 0; c < w.w * w.d; c++) bad += m().blendAt(q.x + c % w.w, q.z + c / w.w) != w.blend[(size_t)c];
      check(!bad, fmt("with its edges, turned by %d: %d are wrong", k, bad));
      const uint32_t put = MapRoom::sum();
      check(now(undo) && MapRoom::sum() == sum && now(redo) && MapRoom::sum() == put && now(undo) && MapRoom::sum() == sum, "taken back, done again, taken back");
      q.cover = false;
      check(lay(l, q) && m().blendAt(q.x + 1, q.z) == start.blendAt(q.x + 1, q.z) && now(undo) && MapRoom::sum() == sum, "the heights alone leave edges as they are");
    }
    // Blocks: a platform with a tower in one corner.
    check(mapRoom.replace(start), "the map as it was"), mapRoom.forget();
    const int h = BlockPart::ground(m(), i0, j0);
    std::vector<Blocks::Spot> v;
    for (int k = 0; k < 15; k++) v.push_back({i0 + k % 5, j0 + k / 5, h});
    for (int k = 1; k < 4; k++) v.push_back({i0, j0, h + 2 * k});
    check(now(MapStep::blocks(MapStep::ADD, v, false, 9100, MM_BRICK)), "a platform: " + why);
    const vec3 in{m().X0 + i0 + 2.5f, m().Y0 + h * .5f + .4f, m().Z0 + j0 + 1.5f};
    BlockPart b, o;
    BlockPart::Origin org{0, 0, 0};
    const MapStep copy = Parts::source(MapStep::COPY, in), move = Parts::source(MapStep::MOVE, in);
    check(!Parts::part(copy, b, org) && b.blend.empty(), "blocks without such edges have none");
    const size_t bare = b.pack().size();
    paint(i0, j0, 5, 3), map.setBlend(cell(i0, j0), BL_FADE);
    check(!Parts::part(copy, b, org) && b.w == 5 && b.d == 3 && b.blend.size() == 15 && b.blend[0] == BL_FADE && b.pack().size() == bare + 19, "blocks take them along");
    check(BlockPart::unzip(b.zip(), o) && o == b && o.sum() == b.sum(), "also as bytes");
    check(KeptFile::read(KeptFile::write("EDGES", b), name, o, why_) && o == b, "and in a file");
    raw = b.pack(), raw.back() = BLENDS;
    check(!BlockPart::unpack(raw, o), "one that there is not is refused");
    std::fill(raw.end() - 15, raw.end(), (uint8_t)0);
    check(!BlockPart::unpack(raw, o), "and so are bytes that say nothing");
    raw = b.pack(), raw.pop_back();
    check(!BlockPart::unpack(raw, o), "and too few");
    {  // the lowest metre: below the tower one sees nothing of it
      Blocks::Region q;
      q.at = {(float)(m().X0 + i0) + 2.5f, (float)(m().Z0 + j0) + 1.5f}, q.half = {2.5f, 1.5f}, q.lo = h, q.hi = h + 2;
      check(!BlockPart::take(m(), q, o, org) && o.blend.size() == 15 && !o.blend[0] && o.blend[1] == b.blend[1], "but only what one sees from above");
    }
    check(!Parts::part(copy, b, org), "taken again");
    const uint32_t built = MapRoom::sum();
    auto has = [&](const BlockPart &w, int x, int z) {
      int bad = 0;
      for (int c = 0; c < w.w * w.d; c++) bad += m().blendAt(x + c % w.w, z + c / w.w) != w.blend[(size_t)c];
      return !bad;
    };
    for (int k = 0; k < 8; k++) {
      const BlockPart w = b.turned(k & 3, k > 3);
      const BlockPart::Put q = Parts::to(i0 + 9, j0 + 1, h, k & 3, k > 3);
      check(now(Parts::with(copy, q)) && has(w, q.x, q.z) && has(b, i0, j0), fmt("a copy has them too, turned by %d: ", k) + why);
      const uint32_t put = MapRoom::sum();
      check(now(undo) && MapRoom::sum() == built && now(redo) && MapRoom::sum() == put && now(undo) && MapRoom::sum() == built, "taken back, done again, taken back");
      check(now(Parts::with(move, q)) && has(w, q.x, q.z), "and so has what is moved: " + why);
      int left = 0;
      for (int c = 0; c < 15; c++) left += m().blendAt(i0 + c % 5, j0 + c / 5) != BL_ANGULAR;
      check(!left && now(undo) && MapRoom::sum() == built, "which leaves none behind");
    }
    BlockPart::Put row = Parts::to(i0, j0, h + 8);
    row.times = 2, row.dy = 8;
    check(now(Parts::with(copy, row)) && has(b, i0, j0) && now(undo) && MapRoom::sum() == built, "on top of each other: " + why);
    // Somebody has painted an edge since: that stays.
    check(now(Parts::with(copy, Parts::to(i0 + 9, j0 + 1, h))), "a copy: " + why);
    const int mine = b.blend[1] == BL_MERGE ? BL_EDGING : BL_MERGE;
    map.setBlend(cell(i0 + 10, j0 + 1), (uint8_t)mine);
    check(now(undo) && m().blendAt(i0 + 10, j0 + 1) == mine && m().blendAt(i0 + 11, j0 + 1) == BL_ANGULAR, "what somebody has painted since stays");
    check(mapRoom.replace(start), "the map as it was"), mapRoom.forget();
  }
  // Earth in a square of 12 cells, on level ground.
  void drawn(vec3 p) {
    CellMap &map = *gMapInUse.cells;
    const std::vector<uint8_t> flag = map.flag;
    const std::vector<float> high = map.y;
    const int i0 = m().cx(p.x) - 16, j0 = m().cz(p.z) - 16, R = 12;
    auto in = [](int i, int j) { return i >= 10 && i < 22 && j >= 10 && j < 22; };
    for (int j = -R; j < 32 + R; j++)
      for (int i = -R; i < 32 + R; i++) {
        const size_t c = cell(i0 + i, j0 + j);
        map.y[c] = p.y, map.flag[c] = (uint8_t)((map.flag[c] & ~15) | (in(i, j) ? MC_DIRT : MC_GRASS));
      }
    auto of = [](int i, int j) {
      float y = 0;
      return Kit::melLayer(i, j, y) == 1 ? m().flag[cell(i, j)] & 15 : 0;
    };
    auto layers = [&](int a, int b, int n) {
      Kit kit;
      kit.melBlends(i0 + a, j0 + b, n);
      return kit.mesh;
    };
    check(layers(0, 0, 32).v.empty(), "without such an edge nothing is added");
    auto all = [&](int kind) {
      map.blend.clear();
      for (int j = 0; j < 32; j++)
        for (int i = 0; i < 32; i++) map.setBlend(cell(i0 + i, j0 + j), (uint8_t)kind);
    };
    all(BL_CURVED);
    const vec2 c = Kit::melBorder(of, i0 + 10, j0 + 10), side = Kit::melBorder(of, i0 + 16, j0 + 10), next = Kit::melBorder(of, i0 + 11, j0 + 10);
    check(fabsf(c.x - .8f) < .01f && fabsf(c.y - .8f) < .01f && len(side) < .001f,
          fmt("a corner becomes round: %.2f %.2f, and the side stays: %.3f", c.x, c.y, len(side)));
    check(next.y > .3f && next.y < .5f, fmt("so does what is beside it: %.2f", next.y));
    check(layers(0, 0, 32).v.empty(), "that needs no layer");
    {
      const Seen s(i0, j0, false, 0);
      int hole = 0;
      for (int n = 0; n < 6000; n++) hole += s.at(r.r(1, 31), r.r(1, 31)) == -1;
      check(!hole && s.at(10.5f, 10.5f) == ink(Kit::melCover(MC_GRASS)) && s.at(16, 10.4f) == ink(Kit::melCover(MC_DIRT)),
            fmt("the picture has a round corner and %d holes", hole));
    }
    // Steps stay steps.
    auto slant = [&](int i, int j) { return j * 3 > i; };
    for (int j = -R; j < 32 + R; j++)
      for (int i = -R; i < 32 + R; i++)
        if (uint8_t &f = map.flag[cell(i0 + i, j0 + j)]; true) f = (uint8_t)((f & ~15) | (slant(i, j) ? MC_DIRT : MC_GRASS));
    auto wrong = [&] {
      const Seen s(i0, j0, false, 0);
      int n = 0;
      for (int k = 0; k < 4000; k++) {
        const float u = r.r(4, 28), v = r.r(4, 28);
        if (fabsf(u - roundf(u)) > .01f && fabsf(v - roundf(v)) > .01f) n += (s.at(u, v) == ink(Kit::melCover(MC_DIRT))) != slant((int)u, (int)v);
      }
      return n;
    };
    all(BL_STEPS);
    const int steps = wrong();
    map.blend.clear();
    check(!steps && wrong() > 10, fmt("steps stay steps if somebody wants them: %d points", steps));
    // One layer on each side of the edge. What one shows there, the other does not, and at the end of the layers there is nothing left of them.
    for (int kind : {BL_FADE, BL_MERGE, BL_EDGING}) {
      all(kind);
      check(!wrong(), "below the layers cells are whole");
      const Mesh a = layers(0, 0, 16), b = layers(16, 0, 16), w = layers(0, 0, 32);
      check(!w.v.empty(), "there are layers");
      std::map<std::pair<int, int>, std::array<int, 2>> share;  // at every half metre: how much of the one and of the other
      int far = 0, code = 0;
      auto take = [&](const Mesh &q) {
        for (const Vtx &v : q.v) {
          if (v.m[2] == 5) continue;  // the row of stone
          const bool dirt = (v.c[0] << 16 | v.c[1] << 8 | v.c[2]) == ink(Kit::melCover(MC_DIRT));
          const std::pair<int, int> at{(int)lroundf((v.p.x - m().X0 - i0) * 2), (int)lroundf((v.p.z - m().Z0 - j0) * 2)};
          auto [e, fresh] = share.insert({at, {-1, -1}});
          int &to = e->second[dirt];
          far += to >= 0 && abs(to - v.c[3]) > 1, to = v.c[3], code |= 1 << v.m[2];
          far += fabsf(v.p.y - p.y) > .002f || v.c[3] > BLENT;
        }
      };
      take(a), take(b), take(w);
      int pairs = 0, off = 0;
      for (const auto &[at, s] : share)
        if (s[0] >= 0 && s[1] >= 0) pairs++, off += abs(s[0] + s[1] - BLENT) > 1;
      check(pairs > 60 && !off && !far, fmt("both sides of the edge show the same: %d points, %d do not, %d differ between tiles", pairs, off, far));
      check(code == (kind == BL_FADE ? 1 << 1 : kind == BL_MERGE ? 1 << 2 | 1 << 3 : 1 << 4), fmt("each begins in its own way: %x", code));
    }
    // Where the brush ends, so do the layers.
    map.blend.clear();
    for (int j = 1; j < 9; j++)
      for (int i = 8; i < 16; i++) map.setBlend(cell(i0 + i, j0 + j), BL_FADE);
    int open = 0, points = 0;
    for (const Vtx &v : layers(0, 0, 32).v) {
      const float u = v.p.x - m().X0 - i0, w = v.p.z - m().Z0 - j0;
      if (u > 8 && u < 16 && w > 1 && w < 9) continue;
      const int i = (int)roundf(u), j = (int)roundf(w);
      if (fabsf(u - i) > .1f || fabsf(w - j) > .1f) continue;
      bool same = true;  // away from the edge itself, which goes on beyond the brush
      for (int k = 0; k < 9; k++) same &= slant(i - 2 + k % 3, j - 2 + k / 3) == slant(i, j) && slant(i - 1 + k % 3, j - 1 + k / 3) == slant(i, j);
      points += same, open += same && v.c[3] != 0 && v.c[3] != BLENT;
    }
    check(points > 2 && !open, fmt("at its end the picture goes on without a break: %d of %d points", open, points));
    map.blend.clear(), map.flag = flag, map.y = high;
  }
  // With the brush in the hand of a player, and what it looks like.
  void keys(vec3 p) {
    mapRoom.forget();
    const uint32_t sum = MapRoom::sum();
    stand(p), wait(p);
    T.swap();
    ware(Editor::LAND, "Paving");
    const vec3 at{p.x, p.y, p.z};
    T.aim(at, {-9, 11, 4}), T.hold(K_FIRE, 14), settle();
    const uint32_t bare = MapRoom::sum();
    check(bare != sum, "a round of paving");
    wait(p), T.look("blend-angular");
    static const struct {
      const char *name;
      int kind;
    } KINDS[] = {{"Curved edge", BL_CURVED}, {"Fade", BL_FADE}, {"Merge", BL_MERGE}, {"Edging", BL_EDGING}, {"Stepped edge", BL_STEPS}};
    for (const auto &k : KINDS) {
      ware(Editor::LAND, k.name);
      check(editor.map.edges() && !editor.map.footways(), std::string("there is a brush: ") + k.name);
      const float had = editor.map.R;
      editor.map.R = 14;
      T.aim(at, {-9, 11, 4}), T.hold(K_FIRE, 14), settle();
      check(count(k.kind) > 300 && MapRoom::sum() != bare, fmt("%s paints %d cells", k.name, count(k.kind)));
      wait(p), T.look((std::string("blend-") + BLEND_KEYS[k.kind]).c_str());
      editor.map.R = 20;
      T.aim(at, {-9, 11, 4}), T.hold(K_X, 14), settle();
      check(MapRoom::sum() == bare, std::string("X makes it angular again: ") + k.name);
      editor.map.R = had;
    }
    check(glGetError() == GL_NO_ERROR, "no OpenGL error");
    T.tap(K_T), settle(), T.tap(K_T), settle();
    check(count(BL_STEPS) > 300 || MapRoom::sum() == bare, "T takes back a stroke");
    while (now(undo)) {}
    check(MapRoom::sum() == sum, "all of it is taken back");
  }
};
static void testBlend(int seed) {
  BlendTest B(seed);
  if (!B.begin(seed, "BLEND")) return;
  const uint32_t sum = MapRoom::sum();
  B.startMap = cellMap();
  const vec3 p = BlocksTest::open(gSeat->hero.p, 16);
  B.cells(p), check(MapRoom::sum() == sum, "the map is as it was");
  B.carried(p), check(MapRoom::sum() == sum, "and after copying");
  B.drawn(p), check(MapRoom::sum() == sum, "and after drawing");
  B.keys(p);
  B.end();
}
static void testLand(int seed) {
  LandTest B(seed);
  if (!B.begin(seed, "LAND")) return;
  const uint32_t sum = MapRoom::sum();
  B.startMap = cellMap();
  const vec3 p = BlocksTest::open(gSeat->hero.p, 16);
  auto end = [&](const char *what) { check(MapRoom::sum() == sum, std::string("after ") + what + " the map is as it was"); };
  B.borders(p), end("steps in borders");
  B.turns(), end("turning");
  B.rules(p), end("the rules");
  B.street(), end("a street");
  B.rubbish(p), end("rubbish");
  B.together(), end("several people");
  B.text(), end("steps as text");
  B.times(), end("a large one");
  B.keys(p);
  B.end();
}
#endif
