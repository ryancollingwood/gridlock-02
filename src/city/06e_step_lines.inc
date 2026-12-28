// ============================================================================
//  6e. STEPS AS TEXT
//      A MapStep as a line that somebody, or a script, can write, with words as
//      in the file of a level. What travels between players is another form of
//      the same, which changes with NET_VERSION; this one is to be kept.
//      docs/MAP_STEPS.md lists the lines.
//
//      Places are in metres, as in the game. Everything has its limits here,
//      as in pass(), and the map refuses what makes no sense to it.
// ============================================================================
struct StepLines {
  static const int WORDS = 1200;  // of a line: as many strokes, spots or points as a step can have, and a few more
  static std::string key(const char *name) {  // "Lane, one way" is lane-one-way
    std::string o;
    for (; *name; name++)
      if (isalnum((unsigned char)*name)) o += (char)tolower((unsigned char)*name);
      else if (!o.empty() && o.back() != '-') o += '-';
    return o;
  }
  static const char *const *tools() {
    static const char *const T[Stroke::TOOLS] = {"raise", "level", "smooth", "ramp", "paint", "puddle", "blend"};
    return T;
  }
  static const char *cover(int c) {
    static const char *const C[MC_COUNT] = {"none", "road", "walk", "paving", "grass", "earth", "water", "track", "stone"};
    return c >= 0 && c < MC_COUNT ? C[c] : "none";
  }
  static float high(const CellMap &m, int half) { return m.Y0 + half * .5f; }
  static int half(const CellMap &m, float y) { return (int)floorf((y - m.Y0) * 2 + .02f); }

  // ---- reading ----
  struct Line {
    const CellMap &m;
    Level::Words w;
    std::string no;
    Line(const CellMap &map, const std::string &l) : m(map), w(l, WORDS + 1) {
      if (w.w.size() > (size_t)WORDS) no = "the line is too long";
    }
    bool fail(const std::string &s) {
      if (no.empty()) no = s;
      return false;
    }
    bool is(const char *k) const { return w.more() && w.w[w.at] == k; }
    bool take(const char *k) { return is(k) && (w.at++, true); }
    bool need(const char *k) { return take(k) || fail(fmt("\"%s\" is missing", k)); }
    double exact(double lo, double hi) {
      if (!w.more()) return fail("a number is missing"), lo;
      const std::string s = w.w[w.at];
      const double v = w.number();
      if (!w.ok) return fail("\"" + s + "\" is no number"), lo;
      if (!(v >= lo && v <= hi)) return fail(fmt("%s is not between %g and %g", s.c_str(), lo, hi)), lo;
      return v;
    }
    float number(float lo, float hi) { return (float)exact(lo, hi); }
    int whole(int lo, int hi) {
      const double v = exact(lo, hi);
      if (v != floor(v)) fail("that has to be a whole number");
      return no.empty() ? (int)v : lo;
    }
    vec2 flat() {
      const float x = number(-3999, 3999), z = number(-3999, 3999);
      return {x, z};
    }
    vec3 place() {
      const float x = number(-3999, 3999), y = number(CellMap::LOW, CellMap::HIGH), z = number(-3999, 3999);
      return {x, y, z};
    }
    template <class F>
    int one(const char *what, int n, F &&name) {  // of the names of 0 to n - 1
      const std::string s = w.word();
      for (int i = 0; i < n; i++)
        if (!s.empty() && s == key(name(i))) return i;
      return fail(fmt("\"%s\" is no %s", s.c_str(), what)), 0;
    }
    int material() { return one("material", MM_COUNT, Blocks::name); }
    void points(std::vector<vec2> &p, size_t most) {
      while (w.more() && no.empty()) {
        if (p.size() >= most) fail("those are too many points");
        p.push_back(flat());
      }
    }
    int height() { return half(m, number(CellMap::LOW, CellMap::HIGH + CellMap::HIGHEST)); }
    // box|round X Z wide W D from Y to Y [yaw A]
    Blocks::Region region() {
      Blocks::Region q;
      q.round = is("round");
      if (!take("round") && !take("box")) return fail("\"box\" or \"round\" is missing"), q;
      q.at = flat(), need("wide");
      q.half.x = number(0, 2000) * .5f, q.half.y = number(0, 2000) * .5f;
      need("from"), q.lo = height(), need("to"), q.hi = height();
      if (take("yaw")) q.yaw = number(-7, 7);
      if (q.lo < 0 || q.hi > CellMap::HIGHEST) fail("that is higher or deeper than a map can be");
      return q;
    }
    // The same shape on land, where heights are exact and may lie below the lowest block.
    void shape(Earth::Job &t, bool high) {
      t.q.round = is("round");
      if (!take("round") && !take("box")) return void(fail("\"box\" or \"round\" is missing"));
      t.q.at = flat(), need("wide"), t.q.lo = 0, t.q.hi = 1;
      t.q.half.x = number(0, 2000) * .5f, t.q.half.y = number(0, 2000) * .5f;
      if (high) need("from"), t.lo = number(-400, 400), need("to"), t.hi = number(-400, 400);
      if (take("yaw")) t.q.yaw = number(-7, 7);
    }
    int ground() {
      const int c = one("kind of ground", MC_COUNT, StepLines::cover);
      return Earth::ground(c) || !no.empty() ? c : (fail("that kind of ground cannot be laid"), 0);
    }
    // at X Y Z [turn N] [mirror]: the first cell of a part, and its height
    void put(BlockPart::Put &q) {
      need("at");
      q.x = m.cx(number(-3999, 3999)), q.lo = height(), q.z = m.cz(number(-3999, 3999));
      for (bool more = true; more && no.empty();) {
        if (take("turn")) q.turn = whole(0, 3);
        else if (take("mirror")) q.mirror = true;
        else if (take("pieces")) q.pieces = true;
        else if (take("times")) {
          q.times = whole(1, BlockPart::Put::TIMES), need("by");
          q.dx = whole(-BlockPart::Put::FAR, BlockPart::Put::FAR), q.dz = whole(-BlockPart::Put::FAR, BlockPart::Put::FAR);
          q.dy = (int)floorf(number(-CellMap::HIGHEST * .5f, CellMap::HIGHEST * .5f) * 2);
        } else
          more = false;
      }
    }
  };
  // What a line says. The parts that PUT and LAY speak of are given before; sum is what the line says of it, or -1, and then whoever runs it has to know.
  static bool read(const CellMap &m, const std::string &line, MapStep &to, int &sum, std::string &why) {
    Line l(m, line);
    MapStep s;
    sum = -1;
    const std::string v = l.w.word();
    auto pull = [&](int &id) {
      if (l.take("pull")) id = l.whole(0, 0xffffff);
    };
    auto point = [&] {  // of something that stands there
      const vec3 p = l.place();
      s.p = {{p.x, p.z}}, s.id = std::max(0, std::min((int)CellMap::HIGHEST, half(m, p.y)));
    };
    auto spots = [&] {  // half|whole [pull N] at X Y Z X Y Z ...
      const bool small = l.is("half");
      if (!l.take("half") && !l.take("whole")) return void(l.fail("\"box\", \"round\", \"half\" or \"whole\" is missing"));
      int n = 0;
      pull(n), l.need("at");
      while (l.w.more() && l.no.empty()) {
        const vec3 p = l.place();
        const Blocks::Spot q{m.cx(p.x), m.cz(p.z), half(m, p.y)};
        if (q.i < 0 || q.j < 0 || q.i >= CellMap::MOST || q.j >= CellMap::MOST || q.lo < 0 || q.lo >= CellMap::HIGHEST) l.fail("that is outside the map");
        if (s.spot.size() >= (size_t)MapStep::SPOTS) l.fail("those are too many places");
        s.spot.push_back(q);
      }
      if (s.spot.empty()) l.fail("it has no place");
      s.id = n << 1 | (int)small;
    };
    auto boxed = [&] { return l.is("box") || l.is("round"); };
    auto stroke = [&] {  // TOOL X Y Z [to X Y Z] wide W and what else there is to say
      Stroke q;
      q.tool = l.one("brush", Stroke::TOOLS, [](int i) { return tools()[i]; });
      q.p = q.q = l.place();
      if (l.take("to")) q.q = l.place();
      l.need("wide"), q.R = l.number(Stroke::LEAST * 2, Stroke::MOST * 2) * .5f;
      bool edge = false;
      for (bool more = true; more && l.no.empty();) {
        if (l.take("by")) q.amount = l.number(-5, 5);
        else if (l.take("cover")) q.cover = l.one("cover", MC_COUNT, cover);
        else if (l.take("edge")) q.cover = l.one("kind of edge", BLENDS, [](int i) { return BLEND_KEYS[i]; }), edge = true;
        else if (l.take("till")) q.till = l.number(-Stroke::FREE, Stroke::FREE);
        else if (l.take("depth")) q.depth = l.number(Stroke::SHALLOW, Stroke::DEEP);
        else if (l.take("walks")) q.walks = true;
        else if (l.take("fixed")) q.fixed = true;
        else more = false;
      }
      if (l.no.empty() && edge != (q.tool == Stroke::BLEND)) l.fail(edge ? "only \"blend\" has an edge" : "\"edge\" is missing");
      if (l.no.empty() && !Shaping::sane(q)) l.fail("that is no stroke of a brush");
      if (s.dab.size() >= (size_t)MapStep::DABS) l.fail("those are too many strokes");
      s.dab.push_back(q);
    };
    if (v == "stroke" && l.take("blocks")) {  // MATERIAL and one stroke
      const int k = l.material();
      stroke(), s.what = MapStep::MOULD, s.type = k;
      if (l.no.empty() && !BlockStrokes::can(s.dab[0].tool)) l.fail("that brush has no meaning for blocks");
      pull(s.id);
    } else if ((v == "cut" || v == "add" || v == "tint" || v == "swap" || v == "dye") && l.take("land")) {
      Earth::Job t;
      if (v == "swap") t.work = Earth::SWAP, t.from = l.ground(), t.cover = l.ground();
      else if (v == "dye") t.work = Earth::TOUCH, t.cover = l.ground(), t.at = l.flat();
      else {
        t.work = v == "cut" ? Earth::CUT : v == "add" ? Earth::FILL : Earth::PAINT;
        if (v == "tint") t.cover = l.ground();
        l.shape(t, v != "tint");
        if (v != "tint" && l.take("cover")) t.cover = l.ground();
      }
      s = MapStep::earth(t);
    } else if (v == "fill-pit") {  // X Z [cover K]
      Earth::Job t;
      t.work = Earth::HOLE, t.at = l.flat();
      if (l.take("cover")) t.cover = l.ground();
      s = MapStep::earth(t);
    } else if (v == "cells") {  // by N [cover K] [pull N] at X Z X Z ...
      Earth::Job t;
      t.work = Earth::CELLS;
      l.need("by"), t.lift = l.number(-5, 5);
      if (l.take("cover")) t.cover = l.ground();
      int n = 0;
      if (l.take("pull")) n = l.whole(0, 0xfffff);
      l.need("at"), l.points(t.cell, MapStep::POINTS - 1);
      if (t.cell.empty()) l.fail("it has no place");
      s = MapStep::earth(t, n);
    } else if (v == "tunnel") {  // X Y Z to X Y Z wide W [cover K]
      const vec3 a = l.place();
      l.need("to");
      const vec3 b = l.place();
      l.need("wide");
      const float R = l.number(0, 200) * .5f;
      s = MapStep::tunnel(a, b, R, l.take("cover") ? l.ground() : (int)MC_PLAZA);
    } else if (v == "stroke") {
      s.what = MapStep::STROKES, stroke();
      while (l.no.empty() && l.take("and")) stroke();
      pull(s.id);
    } else if (v == "road") {
      s.what = MapStep::ROAD, s.type = l.one("kind of road", ROAD_TYPE_N, [](int i) { return ROAD_TYPES[i].name; });
      l.points(s.p, MapStep::POINTS);
    } else if (v == "high-road") {  // X Y Z set|land ...
      const int type = l.one("kind of road", ROAD_TYPE_N, [](int i) { return ROAD_TYPES[i].name; });
      std::vector<vec3> p;
      std::vector<uint8_t> set;
      while (l.w.more() && l.no.empty()) {
        if (p.size() >= (size_t)MapStep::POINTS / 2) l.fail("those are too many points");
        p.push_back(l.place()), set.push_back(l.is("set"));
        if (!l.take("set") && !l.take("land")) l.fail("\"set\" or \"land\" is missing");
      }
      s = MapStep::high(type, p, set);
    } else if (v == "rub-road" || v == "adopt") {
      s.what = v == "adopt" ? MapStep::ADOPT : MapStep::RUB_ROAD, s.id = l.whole(0, 0xffffff);
    } else if (v == "path") {
      s.what = MapStep::PATH, l.points(s.p, MapStep::POINTS);
    } else if (v == "rub-path" || v == "clear" || v == "drain") {
      s.what = v == "clear" ? MapStep::CLEAR : v == "drain" ? MapStep::DRAIN : MapStep::RUB_PATH, s.p = {l.flat()};
    } else if (v == "fill") {
      s.what = MapStep::FILL, s.type = l.one("kind of houses", CH_N, [](int i) { return CHARACTERS[i]; }), s.p = {l.flat()};
      s.id = l.take("chance") ? l.whole(0, 1 << 30) : 1;
    } else if (v == "surface") {
      s.what = MapStep::SURFACE, s.p = {l.flat()};
      s.id = (int)lroundf(l.number(-20, CellMap::WET_HIGH / (float)CellMap::WET) * CellMap::WET) - CellMap::WET_LOW;
    } else if (v == "take" || v == "loose") {
      point(), s.what = v == "take" ? MapStep::TAKE : MapStep::LOOSE;
    } else if (v == "dye") {
      const int k = l.material();
      point(), s.what = MapStep::DYE, s.type = k;
    } else if (v == "cut") {
      s = MapStep::cut(l.region());
    } else if (v == "add" || v == "tint" || v == "rub") {
      const int what = v == "add" ? MapStep::ADD : v == "tint" ? MapStep::TINT : MapStep::RUB, k = what == MapStep::RUB ? 0 : l.material();
      if (boxed()) s = MapStep::blocks(what, l.region(), k);
      else spots(), s.what = what, s.type = k;
    } else if (v == "swap") {
      const int a = l.material(), b = l.material();
      s = MapStep::swap(a, b);
    } else if (v == "copy" || v == "move" || v == "put") {
      if (v != "put") {
        if (boxed()) s = MapStep::blocks(MapStep::ADD, l.region());
        else point();
        s.type = 0;
      }
      BlockPart::Put q;
      l.put(q);
      if (l.take("sum")) sum = l.whole(0, 0x3fffff);
      s.what = v == "copy" ? MapStep::COPY : v == "move" ? MapStep::MOVE : MapStep::PUT, s.put(std::max(0, sum), q);
    } else if (v == "lay") {  // at X Y Z [soft N] [turn N] [mirror] [bare]
      LandPart::Put q;
      l.need("at");
      q.x = m.cx(l.number(-3999, 3999)), q.y = LandPart::fine(l.number(-20, 200)), q.z = m.cz(l.number(-3999, 3999));
      for (bool more = true; more && l.no.empty();) {
        if (l.take("soft")) q.soft = l.whole(0, LandPart::SOFT);
        else if (l.take("turn")) q.turn = l.whole(0, 3);
        else if (l.take("mirror")) q.mirror = true;
        else if (l.take("bare")) q.cover = false;
        else more = false;
      }
      if (l.take("sum")) sum = l.whole(0, 0x3fffff);
      s = MapStep::lay(std::max(0, sum), q);
    } else if (v == "tree") {  // N X Z to X Z high H wide R [gone]
      s.what = MapStep::TREE, s.id = l.whole(0, 0xffffff);
      const vec2 a = l.flat();
      l.need("to");
      const vec2 b = l.flat();
      l.need("high");
      const float h = l.number(0, 1000);
      l.need("wide"), s.p = {a, b, {h, l.number(0, 1000)}}, s.type = l.take("gone");
    } else if (v == "house") {  // N X Z wide W D [high H] [glass N] [tint N] [wall COLOUR]
      const int n = l.whole(0, 1 << 30);
      const vec2 at = l.flat();
      Homes::Look k;
      l.need("wide");
      const float a = l.number(-3999, 3999), b = l.number(-3999, 3999);
      for (bool more = true; more && l.no.empty();) {
        if (l.take("high")) k.high = (int)lroundf(l.number(0, 400) * 10);
        else if (l.take("glass")) k.glass = l.whole(0, 100);
        else if (l.take("tint")) k.tint = l.whole(0, 5);
        else if (l.take("wall")) k.wall = l.whole(0, (int)(MapHouse::PAINTED | 0xffffff));
        else more = false;
      }
      s = MapStep::home(n, at, {a, b}, k);
    } else if (v == "deck" || v == "rub-deck") {  // X Z X Z wide W high Y
      const vec2 a = l.flat(), b = l.flat();
      l.need("wide");
      const float R = l.number(0, 200) * .5f;
      l.need("high");
      const float y = l.number(CellMap::LOW, CellMap::HIGH);
      int n = 0;
      pull(n), s = MapStep::deck(a, b, R, y, v == "rub-deck", n);
    } else if (v == "back" || v == "again") {
      s.what = v == "back" ? MapStep::BACK : MapStep::AGAIN;
    } else
      l.fail(v.empty() ? "it is empty" : "\"" + v + "\" is no step");
    if (l.w.more()) l.fail("\"" + l.w.w[l.w.at] + "\" does not belong there");
    if (!l.no.empty()) return why = l.no, false;
    to = std::move(s);
    return true;
  }

  // ---- writing ----
  // A line for a step. Empty if a step has none: GIVE, and what only the host of a game says.
  static std::string text(const CellMap &m, const MapStep &s) {
    std::string o;
    auto put = [&](std::initializer_list<float> l) {
      for (float v : l) o += MapFile::number(v);
    };
    auto word = [&](const std::string &k) { o += (o.empty() ? "" : " ") + k; };
    auto whole = [&](long v) { o += " " + std::to_string(v); };
    auto pull = [&](int n) {
      if (n) word("pull"), whole(n);
    };
    auto points = [&] {
      for (vec2 p : s.p) put({p.x, p.y});
    };
    auto point = [&] { put({s.p.empty() ? 0 : s.p[0].x, high(m, s.id), s.p.empty() ? 0 : s.p[0].y}); };
    auto region = [&](const Blocks::Region &q) {
      word(q.round ? "round" : "box"), put({q.at.x, q.at.y}), word("wide"), put({q.half.x * 2, q.half.y * 2});
      word("from"), put({high(m, q.lo)}), word("to"), put({high(m, q.hi)});
      if (q.yaw != 0) word("yaw"), put({q.yaw});
    };
    auto material = [&](int k) { word(key(Blocks::name(k))); };
    switch (s.what) {
      case MapStep::TUNNEL:
        if (s.p.size() != 4) return "";
        word("tunnel"), put({s.p[0].x, s.p[2].x, s.p[0].y}), word("to"), put({s.p[1].x, s.p[2].y, s.p[1].y}), word("wide"), put({s.p[3].x * 2});
        word("cover"), word(cover(s.type));
        break;
      case MapStep::EARTH: {
        Earth::Job t;
        if (!s.earthly(t)) return "";
        static const char *const W[Earth::WORKS] = {"cut land", "add land", "tint land", "cells", "swap land", "dye land", "fill-pit"};
        word(W[t.work]);
        if (t.work == Earth::CELLS) word("by"), put({t.lift});
        if (t.work == Earth::SWAP) word(cover(t.from));
        if (t.work == Earth::SWAP || t.work == Earth::TOUCH || t.work == Earth::PAINT) word(cover(t.cover));
        if (t.work == Earth::TOUCH || t.work == Earth::HOLE) put({t.at.x, t.at.y});
        if (t.work <= Earth::PAINT) {
          word(t.q.round ? "round" : "box"), put({t.q.at.x, t.q.at.y}), word("wide"), put({t.q.half.x * 2, t.q.half.y * 2});
          if (t.work != Earth::PAINT) word("from"), put({t.lo}), word("to"), put({t.hi});
          if (t.q.yaw != 0) word("yaw"), put({t.q.yaw});
        }
        if (t.cover && (t.work == Earth::CUT || t.work == Earth::FILL || t.work == Earth::CELLS || t.work == Earth::HOLE)) word("cover"), word(cover(t.cover));
        if (t.work != Earth::CELLS) break;
        pull(s.id >> 8), word("at");
        for (vec2 q : t.cell) put({q.x, q.y});
        break;
      }
      case MapStep::MOULD:
      case MapStep::STROKES:
        if (s.dab.empty() || (s.what == MapStep::MOULD && s.dab.size() != 1)) return "";
        for (const Stroke &q : s.dab) {
          static const Stroke NONE;
          word(o.empty() ? "stroke" : "and");
          if (s.what == MapStep::MOULD) word("blocks"), material(s.type);
          word(tools()[q.tool]), put({q.p.x, q.p.y, q.p.z});
          if (q.q.x != q.p.x || q.q.y != q.p.y || q.q.z != q.p.z) word("to"), put({q.q.x, q.q.y, q.q.z});
          word("wide"), put({q.R * 2});
          if (q.tool != Stroke::BLEND || q.amount != NONE.amount) word("by"), put({q.amount});
          if (q.tool == Stroke::BLEND) word("edge"), word(BLEND_KEYS[q.cover]);
          else if (q.cover != NONE.cover) word("cover"), word(cover(q.cover));
          if (q.till != NONE.till) word("till"), put({q.till});
          if (q.depth != NONE.depth) word("depth"), put({q.depth});
          if (q.walks) word("walks");
          if (q.fixed) word("fixed");
        }
        pull(s.id);
        break;
      case MapStep::ROAD: word("road"), word(key(ROAD_TYPES[s.type].name)), points(); break;
      case MapStep::HIGH_ROAD:
        word("high-road"), word(key(ROAD_TYPES[s.type].name));
        for (size_t i = 0, n = s.p.size() / 2; i < n; i++) put({s.p[i].x, s.p[n + i].x, s.p[i].y}), word(s.p[n + i].y != 0 ? "set" : "land");
        break;
      case MapStep::RUB_ROAD: word("rub-road"), whole(s.id); break;
      case MapStep::ADOPT: word("adopt"), whole(s.id); break;
      case MapStep::PATH: word("path"), points(); break;
      case MapStep::RUB_PATH: word("rub-path"), points(); break;
      case MapStep::CLEAR: word("clear"), points(); break;
      case MapStep::DRAIN: word("drain"), points(); break;
      case MapStep::FILL: word("fill"), word(key(CHARACTERS[s.type])), points(), word("chance"), whole(s.id); break;
      case MapStep::SURFACE: word("surface"), points(), put({(s.id + CellMap::WET_LOW) / (float)CellMap::WET}); break;
      case MapStep::TAKE: word("take"), point(); break;
      case MapStep::LOOSE: word("loose"), point(); break;
      case MapStep::DYE: word("dye"), material(s.type), point(); break;
      case MapStep::CUT: word("cut"), region(s.region()); break;
      case MapStep::ADD:
      case MapStep::TINT:
      case MapStep::RUB:
        word(s.what == MapStep::ADD ? "add" : s.what == MapStep::TINT ? "tint" : "rub");
        if (s.what != MapStep::RUB) material(s.type);
        if (s.spot.empty()) {
          region(s.region());
          break;
        }
        word(s.id & 1 ? "half" : "whole"), pull(s.id >> 1), word("at");
        for (const Blocks::Spot &q : s.spot) put({m.X0 + q.i + .5f, high(m, q.lo), m.Z0 + q.j + .5f});
        break;
      case MapStep::SWAP: word("swap"), material(s.id), material(s.type); break;
      case MapStep::COPY:
      case MapStep::MOVE:
      case MapStep::PUT: {
        int sum = 0;
        BlockPart::Put q;
        if (!s.putting(sum, q)) return "";
        word(s.what == MapStep::COPY ? "copy" : s.what == MapStep::MOVE ? "move" : "put");
        if (s.what != MapStep::PUT) s.p.size() == 8 ? region(s.region()) : point();
        word("at"), put({(float)(m.X0 + q.x), high(m, q.lo), (float)(m.Z0 + q.z)});
        if (q.turn) word("turn"), whole(q.turn);
        if (q.mirror) word("mirror");
        if (q.pieces) word("pieces");
        if (q.times > 1) word("times"), whole(q.times), word("by"), whole(q.dx), whole(q.dz), put({q.dy * .5f});
        word("sum"), whole(sum);
        break;
      }
      case MapStep::LAY: {
        LandPart::Put q;
        if (!s.laying(q)) return "";
        word("lay"), word("at"), put({(float)(m.X0 + q.x), q.y / 32.f, (float)(m.Z0 + q.z)}), word("soft"), whole(q.soft);
        if (q.turn) word("turn"), whole(q.turn);
        if (q.mirror) word("mirror");
        if (!q.cover) word("bare");
        word("sum"), whole(s.id);
        break;
      }
      case MapStep::TREE:
        if (s.p.size() != 3) return "";
        word("tree"), whole(s.id), put({s.p[0].x, s.p[0].y}), word("to"), put({s.p[1].x, s.p[1].y});
        word("high"), put({s.p[2].x}), word("wide"), put({s.p[2].y});
        if (s.type) word("gone");
        break;
      case MapStep::HOUSE:
        if (s.p.size() != 2) return "";
        word("house"), whole(s.id), put({s.p[0].x, s.p[0].y}), word("wide"), put({s.p[1].x, s.p[1].y});
        if (s.look.high) word("high"), put({s.look.high * .1f});
        if (s.look.glass >= 0) word("glass"), whole(s.look.glass);
        if (s.look.tint >= 0) word("tint"), whole(s.look.tint);
        if (s.look.wall >= 0) word("wall"), whole(s.look.wall);
        break;
      case MapStep::DECK:
        if (s.p.size() != 3) return "";
        word(s.type ? "rub-deck" : "deck"), put({s.p[0].x, s.p[0].y, s.p[1].x, s.p[1].y}), word("wide"), put({s.p[2].x * 2});
        word("high"), put({s.p[2].y}), pull(s.id);
        break;
      case MapStep::BACK: word("back"); break;
      case MapStep::AGAIN: word("again"); break;
      default: return "";
    }
    return o + "\n";
  }
};

// ---- a list of them ----
// Carries out one line after the other on a map, as one builder in the game does. Lines that are empty or begin with # say nothing. `hold FILE` takes a part
// into the hand, which `put` and `lay` put down; whoever runs the list knows how to read a file.
struct MapScript {
  typedef std::function<bool(const std::string &file, std::string &bytes, std::string &why)> Open;
  MapEdit edit;
  int done = 0, line = 0;  // steps so far; the line that it is at, from 1
  long at = 0;
  bool step(CellMap &m, const MapStep &s, std::string &why) {
    MapEdit::Done d;
    if (!edit.change(m, 0, s, ++at, d, why)) return false;
    done += s.what != MapStep::GIVE;
    return true;
  }
  bool hold(CellMap &m, const std::string &file, const Open &open, std::string &why) {
    std::string s, name;
    if (!open(file, s, why)) return false;
    BlockPart b;
    LandPart l;
    const bool land = !s.compare(0, 14, "gridlock-land ");
    if (land ? !KeptFile::read(s, name, l, why) : !KeptFile::read(s, name, b, why)) return why = file + ": " + why, false;
    for (const MapStep &q : MapStep::give(land ? l.zip() : b.zip(), land))
      if (!step(m, q, why)) return false;
    return true;
  }
  bool one(CellMap &m, const std::string &l, const Open &open, std::string &why) {
    Level::Words w(l);
    if (!w.more() || w.w[0][0] == '#') return true;
    if (w.w[0] == "hold") return w.word(), w.more() ? hold(m, w.rest(), open, why) : (why = "a file is missing", false);
    MapStep s;
    int sum = -1;
    if (!StepLines::read(m, l, s, sum, why)) return false;
    if (sum < 0 && (s.what == MapStep::PUT || s.what == MapStep::LAY)) {
      const MapEdit::Given &g = edit.given[0];
      if (g.sum < 0 || g.ground != (s.what == MapStep::LAY)) return why = s.what == MapStep::LAY ? "no land is held" : "no part is held", false;
      s.id = g.sum;
    } else if (sum < 0 && s.carries()) {
      BlockPart b;
      BlockPart::Origin o{0, 0, 0};
      if (const char *no = MapEdit::source(m, s, b, o)) return why = no, false;
      s.p[s.p.size() - 5] = {(float)(b.sum() & 2047), (float)(b.sum() >> 11)};
    }
    return step(m, s, why);
  }
  bool run(CellMap &m, const std::string &text, const Open &open, std::string &why) {
    line = 0;
    for (size_t i = 0; i < text.size();) {
      const size_t e = std::min(text.size(), text.find('\n', i));
      std::string l = text.substr(i, e - i);
      i = e + 1, line++;
      if (!l.empty() && l.back() == '\r') l.pop_back();
      if (!one(m, l, open, why)) return false;
    }
    return true;
  }
};
