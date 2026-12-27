// ============================================================================
//  22d. CHANGING A BUILDING
//      What the editor does with the buildings of the city: which one the cross
//      points to, what the keys make of it, how that looks before it is done.
//      The rules are in city/06b_houses.inc.
// ============================================================================

struct HouseTool {
  // ---- what there is to choose ----
  static const std::vector<int> &uses() {  // -1: as it was; an empty lot comes last
    static const std::vector<int> all = [] {
      std::vector<int> o = {-1};
      for (int i = 0; i < HOUSE_USES; i++)
        if (HOUSE_USE[i].cities >> (int)melbourne() & 1) o.push_back(i);
      return o;
    }();
    return all;
  }
  static const char *name(int use) { return use < 0 ? "As it was" : HOUSE_USE[use].name; }
  static bool plain(const Edit &e) {
    Edit n;
    n.id = e.id, n.kind = e.kind, n.what = e.what, n.p = e.p;
    return e == n;
  }

  // ---- which one ----
  std::vector<Houses::Change> now;  // what the level makes of the block that was looked at last
  int nowAt = -1, nowOf = -1;
  const std::vector<Houses::Change> &changes(int block) {
    if (nowAt != gLevel.version || nowOf != block) nowAt = gLevel.version, nowOf = block, now = Houses::changes(gLevel.list, block);
    return now;
  }
  // The building at p as an edit: that of the level, if it changes it already. Nothing if nobody can change what is there.
  bool at(vec3 p, Edit &e) {
    const Block *b = gMap.blockAt(p.x, p.z);
    if (!melbourne() && !b) return false;
    const int k = b ? b->id : 0;
    const Houses::House *h = Houses::at(p, k, changes(k));
    if (!h) return false;
    e = Houses::asIs(*h);
    for (const Edit &q : gLevel.list)
      if (q.kind == ED_HOUSE && q.what == h->name) e = q;
    return true;
  }
  // Changed buildings that this version of the city does not have, or cannot change so.
  static int lost() {
    static int n = 0, at = -1;
    if (at == gLevel.version) return n;
    at = gLevel.version, n = 0;
    for (const Edit &e : gLevel.list) n += e.kind == ED_HOUSE && Houses::no(e);
    return n;
  }

  // ---- the keys. Each says why it cannot be done, or nullptr ----
  static constexpr float STEP = .5f;
  static const char *take(Edit &hand, const Edit &to) {
    Edit e = to;
    if (const char *no = Level::check(e)) return no;
    if (const char *no = Houses::no(e)) return no;
    hand = e;
    return nullptr;
  }
  // which: 0 depth, 1 floors, 2 width, 3 how far its front stands forward; d: a step less or more
  static const char *shape(Edit &hand, int which, int d) {
    Edit e = hand;
    if (which == 1) {
      const Houses::House *h = Houses::find(hand);
      CityPlan::Lot l;
      if (!h || Houses::remake(*h, hand, l)) return "it is gone";
      if (l.tier.empty()) return "there is no building";
      e.floors = std::max(0, l.floors + d);
      return take(hand, e);
    }
    if (which != 2) {
      e.in[which ? 0 : 1] -= STEP * d;
      return take(hand, e);
    }
    e.in[2] -= STEP * .5f * d, e.in[3] -= STEP * .5f * d;
    if (!take(hand, e)) return nullptr;
    for (int side : {2, 3}) {  // perhaps there is room on one side
      e = hand;
      e.in[side] -= STEP * d;
      if (!take(hand, e)) return nullptr;
    }
    return take(hand, e);
  }
  static const std::vector<int> &colours() {  // -1: as it was
    static const std::vector<int> K = {-1,       0x7a3c2e, 0x9a5a40, 0xa8765a, 0xb89a78, 0xc0ae94, 0xd4d0c4, 0xf0ece0, 0x9ea09c, 0x5c6064, 0x2c2e32,
                            0x3a5a78, 0x4a7a8a, 0x3a5a4a, 0x7a9a6a, 0xc8a84a, 0xc87038, 0xa83028, 0xc88a90, 0x5a3a5a};
    return K;
  }
  static const char *colour(Edit &hand, int d) {
    const std::vector<int> &K = colours();
    const int n = (int)K.size();
    int i = 0;
    while (i < n - 1 && K[(size_t)i] != hand.wall) i++;
    Edit e = hand;
    e.wall = K[(size_t)((i + d + n) % n)];
    return take(hand, e);
  }
  static const char *become(Edit &hand, int use) {
    Edit e = hand;
    e.use = use, e.floors = -1;
    if (!take(hand, e)) return nullptr;
    std::fill(e.in, e.in + 4, 0.f);  // not in the size that he has given it
    return take(hand, e);
  }
  // The next kind that is possible here.
  static void kind(Edit &hand, int d) {
    const auto &u = uses();
    const int n = (int)u.size();
    int i = (int)(std::find(u.begin(), u.end(), hand.use) - u.begin());
    for (int k = 0; k < n; k++) {
      i = (i + d + n) % n;
      if (!become(hand, u[(size_t)i])) return;
    }
  }

  // ---- how it looks ----
  struct Size {
    const char *name = nullptr;  // what it is; nullptr: it is not here
    int floors = 0;              // with the ground floor; 0: an empty lot
    float high = 0, wide = 0, deep = 0;
    vec3 at;  // the middle of its lot
  };
  static Size measure(const Edit &e) {
    const Houses::House *h = Houses::find(e);
    CityPlan::Lot l;
    Size o;
    if (!h) return o;
    if (Houses::remake(*h, e, l)) l = h->lot;
    o.name = HOUSE_USE[l.use].name, o.at = h->at;
    if (l.tier.empty()) return o;
    const vec2 f = Houses::along(l.p, (size_t)Houses::front(l));
    o.floors = l.floors + 1, o.high = l.H;
    o.wide = -Houses::gap(l.p, l.p, f), o.deep = -Houses::gap(l.p, l.p, {-f.y, f.x});
    return o;
  }
  static std::string floors(int n) { return fmt("%d floor%s", n, n == 1 ? "" : "s"); }
  static std::string about(const Edit &e) {
    const Size s = measure(e);
    if (!s.name) return "A building that is not here";
    return s.name + (s.floors ? ",  " + floors(s.floors) + fmt(",  %.1f high,  %.1f wide,  %.1f deep", s.high, s.wide, s.deep) : "");
  }
  // Every edge of the walls of a building, as the level has it or as an edit would.
  template <class F>
  static void edges(const Edit &e, F f) {
    const Houses::House *h = Houses::find(e);
    CityPlan::Lot l;
    if (!h) return;
    if (Houses::remake(*h, e, l)) l = h->lot;
    auto prism = [&](const Poly &p, float y0, float y1) {
      for (size_t i = 0; i < p.size(); i++) {
        const vec2 a = p[i], b = p[(i + 1) % p.size()];
        f(vec3{a.x, y0, a.y}, vec3{b.x, y0, b.y});
        if (y1 <= y0) continue;
        f(vec3{a.x, y1, a.y}, vec3{b.x, y1, b.y});
        f(vec3{a.x, y0, a.y}, vec3{a.x, y1, a.y});
      }
    };
    for (const auto &t : l.tier) prism(t.p, h->at.y + t.y0, h->at.y + t.y1);
    if (l.tier.empty()) prism(l.p, h->at.y + .1f, 0);
  }
  // Whether something of the level itself is in the way of it.
  static bool onOwn(const Edit &e) {
    const Houses::House *h = Houses::find(e);
    CityPlan::Lot l;
    if (!h || Houses::remake(*h, e, l)) return false;
    for (const Edit &q : gLevel.list) {
      if (q.kind == ED_HOUSE || q.hides() || q.kind == ED_JOB || q.kind == ED_CALL) continue;
      const vec2 p{q.p.x, q.p.z};
      if (Houses::within(h->lot.p, p, .3f) || Houses::within(l.p, p, .3f)) return true;
    }
    return false;
  }
  GpuMesh ghost;
  Edit cast;
  bool ready = false;
  void show(const Edit &hand) {  // what it will be, a little larger than the building that still stands there
    if (!ready || !(cast == hand)) {
      Kit k;
      k.farView = true;
      const Houses::House *h = Houses::find(hand);
      CityPlan::Lot l;
      if (h && !Houses::remake(*h, hand, l) && !l.tier.empty()) {
        if (melbourne())
          k.melHouse(l, h->salt, h->at.y, h->no);
        else
          k.raise(l, h->salt);
        for (Vtx &v : k.mesh.v) v.p += v.n * .06f;  // not the outline: windows, shops and roof are drawn from where its corners are
      }
      ghost.free();
      if (!k.mesh.i.empty()) ghost.upload(k.mesh);
      cast = hand;
      ready = true;
    }
    if (ghost.n) R.inst(&ghost, mat4());
  }
};
