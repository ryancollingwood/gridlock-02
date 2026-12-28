// ============================================================================
//  4h. MAP FILES
//      A map that somebody has made, as a file: first text, a line for each
//      thing, then the cells, packed. It can come from anybody, so every number
//      has limits, and a file with anything wrong in it is refused as a whole.
//
//        gridlock-map 1 <crc32 of all that follows this line, 8 hex digits>
//        id <16 hex digits>
//        name MY TOWN
//        ...
//        base <bytes unpacked> <bytes packed>    only if somebody has drawn roads
//        water <bytes unpacked> <bytes packed>   only if some water has a height of its own
//        blend <bytes unpacked> <bytes packed>   only if somebody has chosen how an edge looks
//        cells <bytes unpacked> <bytes packed>
//        <raw deflate of the cells; what is in it: CellMap::unpack>
//        <the same for base: CellMap::unpackBase>
//        <the same for water: CellMap::unpackPool>
//        <the same for the edges: CellMap::unpackBlend>
//
//      The lines in between are in MapFile::text, in the order in which they are
//      written. A name always comes last and goes on to the end of its line.
//      Roads, houses and trails that were made in the editor are called
//      drawn-road, drawn-house and drawn-trail: they follow the ground. A
//      high-road is a drawn one with heights of its own, which passes over others.
// ============================================================================
#define GRIDLOCK_MAPS 1  // for a harness that has to fit older versions as well

struct MapFile {
  static const int VERSION = 1, SIZE = 8 << 20, RAW = 32 << 20;                       // the most bytes of a file, and of its cells when unpacked
  static const int NODES = 2000, ROADS = 4000, HOUSES = 20000, POINTS = 500, PLACES = 200;  // the most of each; POINTS of one line, PLACES of each kind

  // ---- writing ----
  static std::string number(float v) {
    char b[32];
    snprintf(b, sizeof b, " %.9g", v);  // so many digits give the same number back
    return b;
  }
  static std::string text(const CellMap &m) {
    std::string o;
    const MapPlaces &q = m.place;
    auto word = [&](const char *s) { o += s; };
    auto put = [&](std::initializer_list<float> l) {
      for (float v : l) o += number(v);
    };
    auto whole = [&](std::initializer_list<int> l) {
      for (int v : l) o += " " + std::to_string(v);
    };
    auto end = [&](const std::string &name = "") { o += (name.empty() ? "" : " " + name) + "\n"; };
    auto area = [&](const Area &a) { put({a.x0, a.x1, a.z0, a.z1}); };
    char id[24];
    snprintf(id, sizeof id, "id %016llx", (unsigned long long)m.id);
    word(id), end();
    word("name"), end(m.name);
    if (!q.slogan.empty()) word("slogan"), end(q.slogan);
    if (m.made) word("made"), end();
    word("drive"), end(q.left ? "left" : "right");
    word("look"), end(LOOKS[q.look]);
    word("cabs"), put({q.cabs}), end();
    word("mall"), put({q.mall}), end();
    word("garden"), put({q.garden.x, q.garden.y}), end();
    word("river"), area(q.river), end();
    word("chart"), area(q.chart), end();
    word("home"), put({q.home.x, q.home.y, q.home.z, q.homeYaw}), end();
    for (const Refuge &r : q.hospital) word("hospital"), put({r.p.x, r.p.y, r.p.z, r.yaw}), end(r.name);
    for (const Refuge &r : q.police) word("police"), put({r.p.x, r.p.y, r.p.z, r.yaw}), end(r.name);
    for (const Booth &r : q.paint) word("paint"), put({r.p.x, r.p.y, r.p.z, r.yaw}), end(r.name);
    for (const Booth &r : q.stall) word("stall"), put({r.p.x, r.p.y, r.p.z, r.yaw}), end(r.name);
    for (const Booth &r : q.flat) word("flat"), put({r.p.x, r.p.y, r.p.z, r.yaw}), end(r.name);
    for (int i = 0; i < DISTRICTS; i++)
      if (q.district[(size_t)i]) word("district"), whole({i}), end(q.district[(size_t)i]);
    for (const Zone &z : q.zone) word("zone"), whole({z.kind, z.where}), area(z.in), end();
    for (const Trades &t : q.trades) word("trades"), area(t.in), end(std::string(t.wide) + " " + t.narrow);
    for (const Trail &t : q.trail) {
      word(t.made ? "drawn-trail" : "trail"), whole({t.square}), put({t.h}), whole({(int)t.p.size()});
      for (vec2 p : t.p) put({p.x, p.y});
      end();
    }
    for (const MapMark &r : q.mark) word("mark"), whole({r.tier}), put({r.p.x, r.p.y, r.turn}), end(r.name);
    for (const Stand &r : q.stand) word("stand"), put({r.x, r.z, r.y, r.yaw, r.step}), end(r.car);
    for (const Flight &f : q.flight) {
      word("flight");
      for (const vec3 &p : {f.e0, f.e1, f.a0, f.a1}) put({p.x, p.y, p.z});
      put({f.fov, f.hour, f.len}), end();
    }
    word("next"), whole({m.next}), end();
    for (const MapNode &n : m.node) word("node"), whole({n.id}), put({n.x, n.y, n.z}), whole({n.lights}), end();
    for (const MapRoad &r : m.road) {
      word(r.high ? "high-road" : r.made ? "drawn-road" : "road"), whole({r.id, r.a, r.b, r.kind, r.tram}), put({r.hw}), whole({(int)r.p.size()});
      for (vec3 p : r.p) put({p.x, p.y, p.z});
      end(r.name);
    }
    for (const TramWay &t : q.tram) {  // after the roads, which have to be known by then
      std::string s;
      for (const char *n : t.road) s += (s.empty() ? "" : "|") + std::string(n);
      word("tram"), end(s);
    }
    for (const MapHouse &h : m.house) {
      word(h.made ? "drawn-house" : "house"), whole({h.id}), put({h.y, h.h}), whole({h.glass, h.tint, (int)h.wall, h.b, (int)h.corner.size()});
      for (const MapCorner &c : h.corner) put({c.x, c.z}), whole({c.face});
      end();
    }
    word("grid"), whole({m.X0, m.Z0}), put({m.Y0}), end();
    return o;
  }
  static std::string sealed(const std::string &all) {  // with its first line
    char b[40];
    snprintf(b, sizeof b, "gridlock-map %d %08x\n", VERSION, (unsigned)crc32((const uint8_t *)all.data(), all.size()));
    return b + all;
  }
  static std::string write(const CellMap &m) {
    const std::vector<uint8_t> raw = m.pack(), zip = Deflate(raw.data(), raw.size()).out;
    std::string o = text(m);
    std::vector<uint8_t> base;
    if (!m.base.empty()) {
      const std::vector<uint8_t> b = m.packBase();
      base = Deflate(b.data(), b.size()).out;
      o += "base " + std::to_string(b.size()) + " " + std::to_string(base.size()) + "\n";
    }
    std::vector<uint8_t> water;
    if (const std::vector<uint8_t> w = m.packPool(); !w.empty()) {
      water = Deflate(w.data(), w.size()).out;
      o += "water " + std::to_string(w.size()) + " " + std::to_string(water.size()) + "\n";
    }
    std::vector<uint8_t> edges;
    if (const std::vector<uint8_t> w = m.packBlend(); !w.empty()) {
      edges = Deflate(w.data(), w.size()).out;
      o += "blend " + std::to_string(w.size()) + " " + std::to_string(edges.size()) + "\n";
    }
    o += "cells " + std::to_string(raw.size()) + " " + std::to_string(zip.size()) + "\n";
    o.append((const char *)zip.data(), zip.size());
    o.append((const char *)base.data(), base.size());
    o.append((const char *)water.data(), water.size());
    o.append((const char *)edges.data(), edges.size());
    return sealed(o);
  }

  // ---- reading ----
  // Whether the file is whole, by its first line only; at: where that ends.
  static bool intact(const std::string &s, size_t &at, std::string &why) {
    auto no = [&](const char *t) { return why = t, false; };
    at = s.find('\n');
    if (s.size() > (size_t)SIZE) return no("the file is too large");
    if (s.compare(0, 13, "gridlock-map ") || at == std::string::npos || at > 64) return no("this is not a map");
    if (atoi(s.c_str() + 13) != VERSION) return no("another version of the game has made this map");
    char sum[16];
    snprintf(sum, sizeof sum, " %08x", (unsigned)crc32((const uint8_t *)s.data() + at + 1, s.size() - at - 1));
    if (s.compare(0, at, "gridlock-map " + std::to_string(VERSION) + sum)) return no("the file is damaged");
    return true;
  }
  // For a list of maps: only what it is called, which is far quicker than reading all of it.
  static bool head(const std::string &s, uint64_t &id, std::string &name, std::string &why) {
    size_t at;
    if (!intact(s, at, why)) return false;
    CellMap m;
    Reader r(m);
    for (int i = 0; i < 2; i++) {
      const size_t from = ++at;
      if (from > s.size()) return why = "its name is damaged", false;
      at = std::min(s.size(), s.find('\n', from));
      Words w(s.substr(from, std::min<size_t>(at - from, 100)));
      const std::string verb = w.word();
      if (verb != (i ? "name" : "id") || r.line(verb, w)) return why = "its name is damaged", false;
    }
    return id = m.id, name = m.name, true;
  }
  // Puts the map of a file into to. When it fails, why says what is wrong, and to is as it was.
  static bool read(const std::string &s, CellMap &to, std::string &why) {
    auto no = [&](const std::string &t) { return why = t, false; };
    size_t at;
    if (!intact(s, at, why)) return false;
    CellMap m;
    Reader r(m);
    size_t raw = 0, zip = 0, raw2 = 0, zip2 = 0, raw3 = 0, zip3 = 0, raw4 = 0, zip4 = 0;
    for (int line = 2; !zip; line++) {
      const size_t from = ++at;
      at = s.find('\n', from);
      if (at == std::string::npos) return no("the end of the file is missing");
      Words w(s.substr(from, at - from));
      const std::string verb = w.word();
      if (verb == "base" && !zip2) {
        raw2 = (size_t)w.whole(1, RAW);
        zip2 = (size_t)w.whole(1, SIZE);
        if (!w.done()) return no("line " + std::to_string(line) + ": the size of the land below the roads is damaged");
      } else if (verb == "water" && zip2 && !zip3) {
        raw3 = (size_t)w.whole(1, RAW);
        zip3 = (size_t)w.whole(1, SIZE);
        if (!w.done()) return no("line " + std::to_string(line) + ": the size of the water is damaged");
      } else if (verb == "blend" && !zip4) {
        raw4 = (size_t)w.whole(1, RAW);
        zip4 = (size_t)w.whole(1, SIZE);
        if (!w.done()) return no("line " + std::to_string(line) + ": the size of its edges is damaged");
      } else if (verb == "cells") {
        raw = (size_t)w.whole(1, RAW);
        zip = (size_t)w.whole(1, SIZE);
        if (!w.done()) return no("line " + std::to_string(line) + ": the size of the land is damaged");
      } else if (const char *what = r.line(verb, w))
        return no("line " + std::to_string(line) + " (" + shown(verb) + "): " + what);
    }
    if (s.size() - at - 1 != zip + zip2 + zip3 + zip4) return no("the land is not complete");
    {
      const Inflate i((const uint8_t *)s.data() + at + 1, zip, raw);
      if (!i.ok) return no("the land is damaged");
      if (!m.unpack(i.out, why)) return false;
    }
    if (zip2) {
      const Inflate i((const uint8_t *)s.data() + at + 1 + zip, zip2, raw2);
      if (!i.ok) return no("the land below the roads is damaged");
      if (!m.unpackBase(i.out, why)) return false;
    }
    if (zip3) {
      const Inflate i((const uint8_t *)s.data() + at + 1 + zip + zip2, zip3, raw3);
      if (!i.ok) return no("the water is damaged");
      if (!m.unpackPool(i.out, why)) return false;
    }
    if (zip4) {
      const Inflate i((const uint8_t *)s.data() + at + 1 + zip + zip2 + zip3, zip4, raw4);
      if (!i.ok) return no("how its edges look is damaged");
      if (!m.unpackBlend(i.out, why)) return false;
    }
    if (const char *what = r.whole()) return no(what);
    to = std::move(m);
    return true;
  }
  // What a name can be made of. The line between two names of a tram line is none of it, nor is anything that could mean something to a printer.
  static bool plain(const std::string &s, size_t most) {
    if (s.empty() || s.size() > most || s[0] == ' ' || s.back() == ' ') return false;
    return std::all_of(s.begin(), s.end(), [](char c) { return c >= ' ' && c <= 'z' && !strchr("%\\\"|`", c); });
  }

 private:
  static constexpr const char *LOOKS[] = {"newyork", "melbourne"};
  static std::string shown(const std::string &s) { return plain(s, 12) ? s : "?"; }
  struct Words {
    std::string l;
    size_t at = 0;
    bool ok = true;
    explicit Words(std::string s) : l(std::move(s)) {}
    std::string word() {
      const size_t from = at, e = std::min(l.size(), l.find(' ', from));
      if (from >= l.size() || e == from) return ok = false, std::string();
      at = e + 1;
      return l.substr(from, e - from);
    }
    float num(float lo, float hi) {
      const std::string s = word();
      char *e = nullptr;
      const float v = strtof(s.c_str(), &e);
      if (s.empty() || *e || !(v >= lo && v <= hi)) return ok = false, lo;  // nor is nan between the two
      return v;
    }
    int whole(int lo, int hi) {
      const std::string s = word();
      if (s.empty() || s.size() > 10 || s.find_first_not_of("-0123456789") != std::string::npos) return ok = false, lo;
      const long long v = atoll(s.c_str());
      return v >= lo && v <= hi ? (int)v : (ok = false, lo);
    }
    std::string rest(size_t most) {
      std::string s = at < l.size() ? l.substr(at) : "";
      at = l.size() + 1;
      if (!plain(s, most)) ok = false, s.clear();
      return s;
    }
    bool done() const { return ok && at >= l.size(); }
  };
  // Lines come before the land does, so what they say about places is compared with its size at the end.
  struct Reader {
    CellMap &m;
    bool id = false, home = false, chart = false, grid = false, next = false;
    std::set<std::string> tracked;  // streets with tram tracks
    explicit Reader(CellMap &to) : m(to) {}

    static constexpr float FAR = 4000;  // from the middle of the world
    static vec3 point(Words &w) {
      const float x = w.num(-FAR, FAR), y = w.num(CellMap::LOW, CellMap::HIGH), z = w.num(-FAR, FAR);
      return {x, y, z};
    }
    static Area area(Words &w, float most) {
      const float a = w.num(-ANY, ANY), b = w.num(-ANY, ANY), c = w.num(-most, most), d = w.num(-most, most);
      if (a > b || c > d) w.ok = false;
      return {a, b, c, d};
    }
    template <class T>
    static const char *room(const std::vector<T> &v, int most) { return (int)v.size() < most ? nullptr : "there are too many of these"; }
    static float yaw(Words &w) { return w.num(-7, 7); }
    const char *booth(Words &w, std::vector<Booth> &to, int most) {
      const vec3 p = point(w);
      const float a = yaw(w);
      const std::string n = w.rest(40);
      if (!w.ok) return DAMAGED;
      if (const char *e = room(to, most)) return e;
      to.push_back({kept(n), p, a});
      return nullptr;
    }
    static constexpr const char *DAMAGED = "it is damaged, or a number is out of range";
    // Returns what is wrong, or nullptr.
    const char *line(const std::string &verb, Words &w) {
      MapPlaces &q = m.place;
      const bool drawn = verb.compare(0, 6, "drawn-") == 0;
      auto is = [&](const char *s) { return verb == s; };
      auto is_ = [&](const char *s) { return verb.compare(drawn ? 6 : 0, std::string::npos, s) == 0; };  // or one that was drawn
      if (is("id")) {
        const std::string s = w.word();
        if (s.size() != 16 || s.find_first_not_of("0123456789abcdef") != std::string::npos) return DAMAGED;
        m.id = strtoull(s.c_str(), nullptr, 16);
        id = true;
      } else if (is("name"))
        m.name = w.rest(32);
      else if (is("slogan"))
        q.slogan = w.rest(60);
      else if (is("made"))
        m.made = true;
      else if (is("drive")) {
        const std::string s = w.word();
        if (s != "left" && s != "right") return DAMAGED;
        q.left = s == "left";
      } else if (is("look")) {
        const std::string s = w.word();
        const auto i = std::find(std::begin(LOOKS), std::end(LOOKS), s);
        if (i == std::end(LOOKS)) return DAMAGED;
        q.look = (CityLook)(i - std::begin(LOOKS));
      } else if (is("cabs"))
        q.cabs = w.num(0, 10);
      else if (is("mall"))
        q.mall = w.num(0, FAR);
      else if (is("garden"))
        q.garden.x = w.num(-ANY, ANY), q.garden.y = w.num(-ANY, ANY);
      else if (is("river"))
        q.river = area(w, FAR);
      else if (is("chart")) {
        q.chart = area(w, FAR);
        if (!(q.chart.x0 >= -FAR && q.chart.x1 <= FAR && q.chart.x1 - q.chart.x0 >= 50 && q.chart.z1 - q.chart.z0 >= 50)) return DAMAGED;
        chart = true;
      } else if (is("home")) {
        q.home = point(w);
        q.homeYaw = yaw(w);
        home = true;
      } else if (is("hospital") || is("police")) {
        auto &to = is("police") ? q.police : q.hospital;
        const vec3 p = point(w);
        const float a = yaw(w);
        const std::string n = w.rest(40);
        if (!w.ok) return DAMAGED;
        if (const char *e = room(to, 20)) return e;
        to.push_back({p, a, kept(n)});
      } else if (is("paint"))
        return booth(w, q.paint, PAINT);
      else if (is("stall"))
        return booth(w, q.stall, 20);
      else if (is("flat"))
        return booth(w, q.flat, 1);
      else if (is("district")) {
        const int i = w.whole(0, DISTRICTS - 1);
        const std::string n = w.rest(32);
        if (!w.ok) return DAMAGED;
        q.district[(size_t)i] = kept(n);
      } else if (is("zone")) {
        const int k = w.whole(0, DISTRICTS - 1), where = w.whole(0, Zone::WATER);
        q.zone.push_back({area(w, ANY), k, where});
        return !w.done() ? DAMAGED : q.zone.size() > PLACES ? "there are too many of these" : nullptr;
      } else if (is("trades")) {
        const Area a = area(w, ANY);
        const std::string wide = w.word(), narrow = w.word();
        for (const std::string *s : {&wide, &narrow})
          if (s->empty() || s->size() > 40 || !std::all_of(s->begin(), s->end(), [](char c) { return c >= 'a' && c <= 'z'; })) return DAMAGED;
        if (const char *e = room(q.trades, PLACES)) return e;
        q.trades.push_back({a, kept(wide), kept(narrow)});
      } else if (is_("trail")) {
        Trail t;
        t.made = drawn;
        t.square = w.whole(0, 1);
        t.h = w.num(CellMap::LOW, CellMap::HIGH);
        for (int n = w.whole(2, 100); n > 0 && w.ok; n--) {
          const float x = w.num(-FAR, FAR), z = w.num(-FAR, FAR);
          if (!t.p.empty() && !(len(vec2{x, z} - t.p.back()) >= .1f)) return "two of its points are in the same place";
          t.p.push_back({x, z});
        }
        if (const char *e = room(q.trail, PLACES)) return e;
        q.trail.push_back(std::move(t));
      } else if (is("mark")) {
        MapMark k{nullptr, {}, 0};
        k.tier = w.whole(0, MapMark::RIVER);
        k.p.x = w.num(-FAR, FAR);
        k.p.y = w.num(-FAR, FAR);
        k.turn = yaw(w);
        const std::string n = w.rest(40);
        if (!w.ok) return DAMAGED;
        if (const char *e = room(q.mark, PLACES)) return e;
        k.name = kept(n);
        q.mark.push_back(k);
      } else if (is("stand")) {
        Stand k{};
        k.x = w.num(-FAR, FAR);
        k.z = w.num(-FAR, FAR);
        k.y = w.num(CellMap::LOW, CellMap::HIGH);
        k.yaw = yaw(w);
        k.step = w.num(0, 50);
        const std::string n = w.word();
        for (const char *c : CAR_KEY)
          if (n == c) k.car = c;
        if (!k.car) return "there is no such vehicle";
        if (const char *e = room(q.stand, PLACES)) return e;
        q.stand.push_back(k);
      } else if (is("flight")) {
        Flight f{};
        for (vec3 *p : {&f.e0, &f.e1, &f.a0, &f.a1}) *p = point(w);
        f.fov = w.num(.2f, 2);
        f.hour = w.num(0, 24);
        f.len = w.num(3, 120);
        if (const char *e = room(q.flight, 40)) return e;
        q.flight.push_back(f);
      } else if (is("next"))
        m.next = w.whole(0, 1000000000), next = true;
      else if (is("node")) {
        MapNode n{};
        n.id = w.whole(0, 999999999);
        n.x = w.num(-FAR, FAR);
        n.y = w.num(CellMap::LOW, CellMap::HIGH);
        n.z = w.num(-FAR, FAR);
        n.lights = w.whole(0, 1);
        if (!m.node.empty() && w.ok && n.id <= m.node.back().id) return "the numbers are not in order";
        if (const char *e = room(m.node, NODES)) return e;
        m.node.push_back(n);
      } else if (is_("road"))
        return road(w, drawn);
      else if (is("high-road"))
        return road(w, true, true);
      else if (is("tram")) {
        const std::string l = w.at < w.l.size() ? w.l.substr(w.at) : "";
        w.at = w.l.size() + 1;
        TramWay t;
        for (size_t i = 0; i <= l.size();) {
          const size_t e = std::min(l.size(), l.find('|', i));
          const std::string n = l.substr(i, e - i);
          if (!tracked.count(n) || t.road.size() == 20) return "it follows a street that has no tracks, or too many streets";
          t.road.push_back(kept(n));
          i = e + 1;
        }
        if (const char *e = room(q.tram, 20)) return e;
        q.tram.push_back(std::move(t));
      } else if (is_("house"))
        return house(w, drawn);
      else if (is("grid")) {
        // no further than the squares that lanes are sorted into, and tiles
        m.X0 = w.whole((int)MAP_X0, (int)MAP_X0 + RoadMap::BX * (int)RoadMap::BIN);
        m.Z0 = w.whole((int)MAP_Z0, (int)MAP_Z0 + RoadMap::BZ * (int)RoadMap::BIN);
        m.Y0 = w.num(CellMap::LOW, CellMap::HIGH);
        grid = true;
      } else
        return "nobody knows what this is";
      return w.done() ? nullptr : DAMAGED;
    }
    const char *road(Words &w, bool made, bool high = false) {
      MapRoad r{};
      r.made = made, r.high = high;
      r.id = w.whole(0, 999999999);
      r.a = w.whole(0, 999999999);
      r.b = w.whole(0, 999999999);
      r.kind = w.whole(0, 2);
      r.tram = w.whole(0, 1);
      r.hw = w.num(2, 20);
      const int n = w.whole(2, POINTS);
      for (int i = 0; i < n && w.ok; i++) r.p.push_back(point(w));
      const std::string name = w.rest(32);
      if (!w.ok) return DAMAGED;
      if (!m.road.empty() && r.id <= m.road.back().id) return "the numbers are not in order";
      const int a = CellMap::find(m.node, r.a), b = CellMap::find(m.node, r.b);
      if (a < 0 || b < 0) return "it leads to a junction that does not exist";
      if (a == b) return "both ends are the same junction";
      auto far = [&](const MapNode &q, vec3 p) { return fabsf(q.x - p.x) > 1 || fabsf(q.y - p.y) > 3 || fabsf(q.z - p.z) > 1; };
      if (far(m.node[(size_t)a], r.p[0]) || far(m.node[(size_t)b], r.p.back())) return "it does not reach its junctions";
      for (size_t i = 1; i < r.p.size(); i++)
        if (!(len(flat(r.p[i] - r.p[i - 1])) >= .1f)) return "two of its points are in the same place";
      if (const char *e = room(m.road, ROADS)) return e;
      r.name = kept(name);
      if (r.tram) tracked.insert(name);
      m.road.push_back(std::move(r));
      return nullptr;
    }
    const char *house(Words &w, bool made) {
      MapHouse h{};
      h.made = made;
      h.id = w.whole(0, 999999999);
      h.y = w.num(CellMap::LOW, CellMap::HIGH);
      h.h = w.num(1, 400);
      h.glass = (uint8_t)w.whole(0, 100);
      h.tint = (uint8_t)w.whole(0, 5);
      h.wall = (unsigned)w.whole(0, MapHouse::PAINTED | 0xffffff);
      h.b = w.whole(0, 10000000);
      const int n = w.whole(3, 64);
      Poly p;
      for (int i = 0; i < n && w.ok; i++) {
        const float x = w.num(-FAR, FAR), z = w.num(-FAR, FAR);
        h.corner.push_back({x, z, (uint8_t)w.whole(0, 4)});
        p.push_back({x, z});
      }
      if (!w.done()) return DAMAGED;
      if (!m.house.empty() && h.id <= m.house.back().id) return "the numbers are not in order";
      for (size_t i = 0; i < p.size(); i++)
        if (!(len(p[(i + 1) % p.size()] - p[i]) >= .1f)) return "two of its corners are in the same place";
      if (!(polyArea(p) <= -4)) return "its corners go round the wrong way, or it is too small";
      if (const char *e = room(m.house, HOUSES)) return e;
      m.house.push_back(std::move(h));
      return nullptr;
    }
    // What can only be said when everything is there.
    const char *whole() {
      MapPlaces &q = m.place;
      if (!id || !m.id || m.name.empty() || !home || !chart || !grid || !next) return "something that every map has is missing";
      if (q.hospital.empty() || q.police.empty() || q.paint.empty() || q.flat.empty()) return "it has no hospital, police station, paint shop or home";
      if (m.road.empty()) return "it has no roads";
      const float x1 = (float)(m.X0 + m.GX), z1 = (float)(m.Z0 + m.GZ);
      if (x1 > MAP_X0 + RoadMap::BX * RoadMap::BIN || z1 > MAP_Z0 + RoadMap::BZ * RoadMap::BIN) return "the land reaches out of the world";
      auto in = [&](float x, float z) { return x >= m.X0 && z >= m.Z0 && x <= x1 && z <= z1; };
      auto places = [&](const auto &v) { return std::all_of(v.begin(), v.end(), [&](const auto &s) { return in(s.p.x, s.p.z); }); };
      bool ok = in(q.home.x, q.home.z) && places(q.hospital) && places(q.police) && places(q.paint) && places(q.stall) && places(q.flat);
      for (const Stand &s : q.stand) ok &= in(s.x, s.z);
      for (const Trail &t : q.trail)
        for (vec2 p : t.p) ok &= in(p.x, p.y);
      for (const MapNode &n : m.node) ok &= in(n.x, n.z);
      for (const MapRoad &r : m.road)
        for (vec3 p : r.p) ok &= in(p.x, p.z);
      for (const MapHouse &h : m.house)
        for (const MapCorner &c : h.corner) ok &= in(c.x, c.z);
      if (!ok) return "something lies outside the land";
      if (m.water(q.home.x, q.home.z) > -1e8f && m.deck(q.home.x, q.home.z) < -1e8f) return "home is under water";
      const int last = std::max({m.node.back().id, m.road.back().id, m.house.empty() ? 0 : m.house.back().id});
      if (m.next <= last) return "the next free number is not free";
      const auto t = std::make_unique<RoadMap>();
      t->lay(m);
      if (!t->sound()) return "a road is too short, or turns back on itself";
      for (const char *&d : q.district)
        if (!d) d = kept(m.name);
      return nullptr;
    }
  };
};

// ---- the map that is loaded ----
// What a CityDef says, as the map's own.
static MapPlaces placesOf(const CityDef &d) {
  MapPlaces o;
  auto list = [](auto &to, const auto &from) { to.assign(from.begin(), from.end()); };
  o.left = d.left, o.look = d.look, o.slogan = d.slogan, o.cabs = d.cabs, o.mall = d.mall;
  o.home = d.home, o.homeYaw = d.homeYaw, o.chart = d.chart, o.river = d.river, o.garden = d.garden;
  std::copy(d.district, d.district + DISTRICTS, o.district.begin());
  list(o.hospital, d.hospital), list(o.police, d.police), list(o.paint, d.paint), list(o.stall, d.stall), list(o.flat, d.flat);
  list(o.zone, d.zone), list(o.trades, d.trades), list(o.trail, d.trail), list(o.tram, d.tram);
  list(o.mark, d.mark), list(o.stand, d.stand), list(o.flight, d.flight);
  return o;
}
// Melbourne as a map, whichever city is loaded. Without its quests, pickups and tapes, which are not part of a map.
static inline CellMap copyOfMelbourne() {
  CellMap m = melbourneCells();
  m.place = placesOf(CITIES[MELBOURNE]);
  return m;
}
// The city that is loaded as a map that can be changed or written: only for one that is made of cells. Give it an id and a name before writing it.
static inline CellMap copyOfMap() {
  CellMap m = cellMap();
  m.place = placesOf(cityDef());
  return m;
}
static struct MapInUse {
  std::unique_ptr<CellMap> cells;
  CityDef def;
  std::string caps;
  Flight flight[2];
} gMapInUse;
// What is behind the title when a map does not say it: around the place where the game begins, by day and in the evening.
static void flightsAround(const CellMap &m, vec3 home, Flight (&f)[2]) {
  auto at = [&](float x, float z, float up) {
    x = clampf(home.x + x, (float)m.X0 + 2, (float)(m.X0 + m.GX) - 2), z = clampf(home.z + z, (float)m.Z0 + 2, (float)(m.Z0 + m.GZ) - 2);
    return vec3{x, std::max(m.land(x, z), home.y) + up, z};
  };
  f[0] = {at(-150, 130, 55), at(110, 120, 38), at(-20, 0, 4), at(20, -20, 4), .92f, 17.6f, 13};
  f[1] = {at(120, -110, 30), at(-60, -120, 46), at(0, 0, 4), at(0, 30, 4), .95f, 19.3f, 13};
}
// To be called whenever the places or the name of the map in use have changed: cityDef() has only pointers to them.
static void mapChanged() {
  MapInUse &u = gMapInUse;
  gCells = u.cells.get();
  gMapDef = nullptr;
  gLying.renew(u.cells.get());
  if (!u.cells) return;
  const CellMap &m = *u.cells;
  const MapPlaces &q = m.place;
  CityDef d = CITIES[gCity];
  if (gCity == OWN_MAP) {
    u.caps = m.name;
    for (char &c : u.caps) c = (char)toupper((unsigned char)c);
    char b[32];
    snprintf(b, sizeof b, "map-%016llx", (unsigned long long)m.id);
    d.name = m.name.c_str();
    d.caps = d.nick = u.caps.c_str();
    d.save = kept(b);
  }
  if (!q.slogan.empty()) d.slogan = q.slogan.c_str();
  d.left = q.left, d.look = q.look, d.cabs = q.cabs, d.mall = q.mall, d.home = q.home, d.homeYaw = q.homeYaw;
  d.chart = q.chart, d.river = q.river, d.garden = q.garden, d.district = q.district.data();
  d.hospital = q.hospital, d.police = q.police, d.paint = q.paint, d.stall = q.stall, d.flat = q.flat;
  d.zone = q.zone, d.trades = q.trades, d.trail = q.trail, d.tram = q.tram, d.mark = q.mark, d.stand = q.stand;
  if (!q.flight.empty())
    d.flight = q.flight;
  else {
    flightsAround(m, q.home, u.flight);
    d.flight = u.flight;
  }
  u.def = d;
  gMapDef = &u.def;
}
// Takes a map into use, or with nullptr goes back to what the program has, and returns the one that was used before. c: OWN_MAP, or MELBOURNE for a map that
// is Melbourne, with its quests and finds. On the main thread, before the city is built: nobody else may be reading the cells or cityDef() at that moment.
static inline std::unique_ptr<CellMap> useMap(City c, std::unique_ptr<CellMap> m) {
  std::swap(gMapInUse.cells, m);
  gCity = c;
  mapChanged();
  return m;
}
