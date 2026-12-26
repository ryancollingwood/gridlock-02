// ============================================================================
//  22p. SHOP FRONTS ON SHAPES
//      FrontTool: a front of the city (city/05o_dressing.inc) in somebody's
//      hand: which side of which shape the cross points to, where on it the
//      front lands, what the keys make of it, and how it looks before it is
//      there. The host checks all of it once more: Level::check.
// ============================================================================

struct FrontTool {
  bool on = false, full = false;  // full: a front is in his hand. Otherwise he points to those that are there
  WallFront hand;
  int of = 0, at = -1;  // the front that he has taken: of which shape, and which one of it. It stays there until the hand is put down
  // Where the cross points, since the last look
  bool hit = false;
  Edit e;          // the shape there, as it stands in the city: also a part of a copy
  int over = -1;   // which of its fronts is there
  int side = 0;    // and which side of it
  std::string no;  // why the one in his hand cannot be there

  void take(int kind) {
    if (kind != hand.kind || !on) {
      hand.kind = kind, hand.art = hand.form = 0;
      static const int wide[] = {6000, 2400, 6600, 7000, 6000, 8000, 7000, 12000, 6000, 9000, 6000, 6000, 6400};
      static_assert(sizeof wide / sizeof *wide == FRONT_N, "every front begins with some width");
      hand.w = wide[kind], hand.h = std::max(4300, FRONTS[kind].high);
    }
    on = full = true, of = 0, at = -1;
  }
  void drop() { full = false, of = 0, at = -1; }
  bool taken() const { return full && of && at >= 0; }

  // ---- what the keys do. Each says whether anything has changed ----
  bool widen(int d, bool fine) {
    return within(hand.w, d * (fine ? 50 : 250), std::max(hand.def().least, FORMS[hand.form].least), std::min(hand.def().most, FORMS[hand.form].most));
  }
  bool raise(int d, bool fine) { return within(hand.h, d * (fine ? 20 : 100), std::max(hand.def().high, FORMS[hand.form].high), WallFront::HIGH); }
  bool look(int d) { return hand.look = (hand.look + d + WallFront::LOOKS + 1) % (WallFront::LOOKS + 1), true; }
  bool form(int d) {
    if (hand.def().kind != CityPlan::MD_SHOP) return false;
    hand.form = (hand.form + d + FORM_N) % FORM_N;
    widen(0, false), raise(0, false);  // this one may need more room
    return true;
  }
  int arts() const { return std::min((int)WallFront::ARTS + 1, Kit::frontArts(hand.def())); }
  bool name(int d) {
    if (arts() < 2) return false;
    return hand.art = ((hand.art % arts()) + d + arts()) % arts(), true;
  }
  bool trade(int d) {  // the first name of another trade: they stand together in the list, more or less
    if (hand.def().kind != CityPlan::MD_SHOP) return false;
    const char *T = Kit::TRADES;
    const auto &f = Kit::fascias();
    const int n = (int)strlen(T), was = (int)(strchr(T, f[(size_t)(hand.art % arts())].trade) - T);
    for (int k = 1; k < n; k++)
      for (int i = 0; i < arts(); i++)
        if (f[(size_t)i].trade == T[((was + d * k) % n + n) % n]) return hand.art = i, true;
    return false;
  }
  bool trim(int d) {
    const int n = (int)(sizeof PAINTS / sizeof *PAINTS);
    int i = -1;
    for (int k = 0; k < n; k++)
      if (PAINTS[k] == hand.trim) i = k;
    i = (i + 1 + d + n + 1) % (n + 1) - 1;  // before the first one that which a front has by itself
    return hand.trim = i < 0 ? WallFront().trim : PAINTS[i], true;
  }
  static std::string nameOf(const WallFront &q) {
    const FrontDef &d = q.def();
    const size_t i = (size_t)(q.art % Kit::frontArts(d));
    switch (d.kind) {
      case CityPlan::MD_SHOP:
        return Kit::fascias()[i].name;
      case CityPlan::MD_HOTEL:
        return Kit::inns()[i].name;
      case CityPlan::MD_THEATRE:
        return Kit::shows()[i].title;
      case CityPlan::MD_LOBBY:
        return fmt("Number %d", (int)i + 1);
      case CityPlan::MD_GATE:
        return i ? "Auto body" : "No sign";
      default:
        return "";
    }
  }
  static const char *tradeOf(const WallFront &q) {
    const char *T = Kit::TRADES;
    static const char *const N[] = {
        "Deli",       "Pizza",     "Restaurant", "Bar",      "Coffee",           "Grocery",  "Souvenirs", "Video and games", "Electronics",
        "Fabrics",    "Clothes",   "Shoes",      "Pharmacy", "Paper and travel", "Jeweller", "Laundry",   "Hair and nails",  "Tickets and music",
        "Fine shops", "Odd trades"};
    const char *t = strchr(T, Kit::fascias()[(size_t)(q.art % Kit::frontArts(q.def()))].trade);
    return t && *t ? N[t - T] : "Shop";
  }

  // ---- where it lands ----
  // best: how far away something else is under the cross. What stands before a front, like its steps, does not hide it.
  void look(vec3 eye, vec3 d, float best) {
    hit = false, over = -1, no.clear();
    best += 4.5f;
    float along = 0, up = 0;
    ShapeTool::each(-1, [&](const Edit &q) {
      const vec3 mid = q.p + vec3{0, q.size.y * .5f, 0} - eye;
      const float R = len(vec3{q.reach.x, q.size.y * .5f, q.reach.y}) + 1, along_ = dot(mid, d);
      if (along_ < -R || along_ - R > best || len2(mid - d * along_) > R * R) return;
      const float k = ShapeTool::hit(q, eye, d, best);
      if (k >= best) return;
      best = k, hit = false, e = q;
      ShapeBody b;
      if (b.make(q.shape, q.size, ShapeBody::FAR)) return;
      const vec3 f = yawDir(q.yaw), r{-f.z, 0, f.x}, p = eye + d * k - q.p;
      const double x = dot(p, f), z = dot(p, r);
      double off = .08;
      for (int i = 0; i < q.shape.corners; i++) {
        ShapeBody::Wall w;
        if (!b.wall(q.shape, i, w)) continue;
        const double s = (x - w.ax) * w.ux + (z - w.az) * w.uz, in = (x - w.ax) * w.uz - (z - w.az) * w.ux;
        if (fabs(in) >= off || s < -.05 || s > w.L + .05 || p.y > w.high + .05 || d.x * (f.x * w.uz - r.x * w.ux) + d.z * (f.z * w.uz - r.z * w.ux) < 0)
          continue;
        off = fabs(in), hit = true, side = i, along = (float)s, up = p.y;
      }
    });
    if (!hit) return void(no = "point to a flat upright side of a shape");
    for (int i = 0; i < (int)e.shape.fronts.size(); i++) {
      const WallFront &q = e.shape.fronts[(size_t)i];
      if (q.side == side && along * 1000 >= q.x && along * 1000 <= q.end() && up * 1000 <= q.h) over = i;
    }
    if (!full) return;
    ShapeBody b;
    ShapeBody::Wall w;
    if (b.make(e.shape, e.size, ShapeBody::FAR) || !b.wall(e.shape, side, w)) return;
    hand.side = side;
    // It jumps to the ends of the side and to its neighbours, or to the middle.
    const int L = (int)(w.L * 1000);
    int x = (int)lroundf(along * 1000) - hand.w / 2;
    std::vector<int> to = {0, L - hand.w, (L - hand.w) / 2};
    for (int i = 0; i < (int)e.shape.fronts.size(); i++)
      if (const WallFront &q = e.shape.fronts[(size_t)i]; q.side == side && !(e.id == of && i == at)) to.push_back(q.end()), to.push_back(q.x - hand.w);
    int snap = 350, best_ = (x + (x < 0 ? -50 : 50)) / 100 * 100;
    for (int q : to)
      if (abs(q - x) < snap) snap = abs(q - x), best_ = q;
    hand.x = std::min(std::max(0, best_), std::max(0, L - hand.w));
    Edit o = put();
    if (e.locked)
      no = "it is locked. ; takes the lock off";
    else if (const char *why = Level::check(o))
      no = why;
  }
  // The shape under the cross with the front in it, as the level is to have it.
  Edit put() const {
    const Edit *q = gLevel.find(e.id);
    Edit o = q ? *q : e;
    if (taken() && o.id == of && at < (int)o.shape.fronts.size()) o.shape.fronts.erase(o.shape.fronts.begin() + at);
    o.shape.fronts.push_back(hand);
    return o;
  }
  // Without one of its fronts.
  static Edit without(const Edit &q, int i) {
    Edit o = q;
    if (i >= 0 && i < (int)o.shape.fronts.size()) o.shape.fronts.erase(o.shape.fronts.begin() + i);
    return o;
  }

  // ---- how it looks ----
  GpuMesh ghost;
  Edit cast;
  WallFront castFront;
  bool ready = false;
  void show() {
    if (!full || !hit || !no.empty()) return;
    if (!ready || !(cast == e) || !(castFront == hand)) {
      Kit k;
      ShapeBody b;
      if (!b.make(e.shape, e.size, ShapeBody::FAR)) k.sideFront(e, b, hand, false, .03f);
      ghost.free();
      if (!k.mesh.i.empty()) ghost.upload(k.mesh);
      cast = e, castFront = hand, ready = true;
    }
    if (ghost.n) R.inst(&ghost, mat4());
  }
  template <class F>
  static void outline(const Edit &e, const WallFront &q, F line) {
    ShapeBody b;
    ShapeBody::Wall w;
    if (b.make(e.shape, e.size, ShapeBody::FAR) || !b.wall(e.shape, q.side, w)) return;
    const vec3 f = yawDir(e.yaw), r{-f.z, 0, f.x};
    auto p = [&](int x, int y) { return e.p + f * (float)w.x(x / 1000., -.04) + r * (float)w.z(x / 1000., -.04) + vec3{0, y / 1000.f + .02f, 0}; };
    line(p(q.x, 0), p(q.end(), 0)), line(p(q.end(), 0), p(q.end(), q.h)), line(p(q.end(), q.h), p(q.x, q.h)), line(p(q.x, q.h), p(q.x, 0));
  }

 private:
  static bool within(int &v, int by, int lo, int hi) {
    const int was = v;
    v = std::min(std::max(v + by, lo), hi);
    return v != was;
  }
};

// Rows of windows and the edge of the roof for the sides of shapes, and a whole shape dressed like a building. FrontTool::look says which side is under the
// cross.
struct WallTool {
  bool on = false, whole = false;  // whole: it dresses all of a shape
  WallAbove hand;
  int what = 0, look = 0;  // whole: which building, and which one of its kind
  static int dresses() { return (int)DressUp::all().size(); }

  void take(int k) {  // first come the kinds of walls, then the buildings
    whole = k >= ABOVE_N;
    if (whole)
      what = k - ABOVE_N;
    else if (!on || k != hand.kind) {
      hand.kind = k, hand.first = ABOVES[k].first, hand.floor = ABOVES[k].floor;
      Rng r(k * 17 + 3);
      const int walls[] = {0x7a3c2e, 0x8c5a48, 0x6a4434, 0xa08468, 0xc0b49c, 0x8a5844, 0xd4d0c4, 0xb4a890, 0x9ea09c, 0xb0aca2, 0x6a7478};
      static_assert(sizeof walls / sizeof *walls == ABOVE_N, "every wall begins in some colour");
      hand.wall = walls[k];
    }
    on = true;
  }
  int entry() const { return whole ? ABOVE_N + what : hand.kind; }
  static int turned(int v, int d, int n) { return ((v + d) % n + n) % n; }
  static void paint(int &c, int d) {
    const int n = (int)(sizeof PAINTS / sizeof *PAINTS);
    int i = d > 0 ? -1 : 0;
    for (int k = 0; k < n; k++)
      if (PAINTS[k] == c) i = k;
    c = PAINTS[turned(i, d, n)];
  }
  // What a click makes of the shape: side alone, or all of its flat ones. Says why not, or nullptr.
  const char *put(Edit &e, int side, bool all) const {
    if (whole) return DressUp::on(e, side, what, look);
    ShapeBody b;
    if (const char *no = b.make(e.shape, e.size)) return no;
    for (int i = 0; i < e.shape.sides(); i++) {
      ShapeBody::Wall w;
      if ((i != side && !all) || !b.wall(e.shape, i, w) || (i != side && hand.first > w.high * 1000 - 100)) continue;
      take_(e, i);
      WallAbove q = hand;
      q.side = i;
      e.shape.above.push_back(q);
    }
    return nullptr;
  }
  static void take_(Edit &e, int side) {
    std::vector<WallAbove> &v = e.shape.above;
    v.erase(std::remove_if(v.begin(), v.end(), [&](const WallAbove &q) { return q.side == side; }), v.end());
  }
};
