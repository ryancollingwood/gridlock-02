// ---- what a builder should know about a thing before he puts it down ----
// Do two boxes on the map touch? Middle, heading, half length and width of each.
static bool boxesMeet(vec3 p, vec3 f, float hx, float hz, vec3 q, vec3 g, float kx, float kz) {
  const vec3 d = q - p;
  const float c = fabsf(dot(f, g)), s = fabsf(f.x * g.z - f.z * g.x);
  return fabsf(dot(d, f)) < hx + kx * c + kz * s && fabsf(-d.x * f.z + d.z * f.x) < hz + kx * s + kz * c && fabsf(dot(d, g)) < kx + hx * c + hz * s &&
         fabsf(-d.x * g.z + d.z * g.x) < kz + hx * s + hz * c;
}
// The nearest point to p on a way of straight pieces, looked for within R; s: how far along it that is.
static bool nearWay(const std::vector<vec3> &way, vec3 p, float R, vec3 &at, float *s = nullptr) {
  bool found = false;
  float L = 0;
  for (size_t i = 1; i < way.size(); i++) {
    const vec3 a = way[i - 1], e = flat(way[i] - a);
    const float k = dot(e, e) > 0 ? sat(dot(flat(p - a), e) / dot(e, e)) : 0;
    const vec3 q = lerp(a, way[i], k);
    if (const float d = len(flat(p - q)); d < R) {
      R = d, at = q, found = true;
      if (s) *s = L + len(q - a);
    }
    L += len(way[i] - a);
  }
  return found;
}
enum Worry { WO_TRACK = 1, WO_BLOCKS = 2, WO_ROAD = 4, WO_WALL = 8, WO_WATER = 16, WO_OTHER = 32 };
static const char *worryText(int w) {  // the worst of them
  return w & WO_TRACK    ? "It stands on the tracks, and a tram cannot go round it"
         : w & WO_WALL   ? "It is inside something"
         : w & WO_WATER  ? "It is under water"
         : w & WO_OTHER  ? "It is inside something else of this level"
         : w & WO_BLOCKS ? "This blocks the street"
         : w & WO_ROAD   ? "It is on the road: traffic has to go round it"
                         : "";
}
// Only what can be seen from the plan and the loaded city: whether a player can get there, nobody knows. A tile that is not loaded has no walls.
static int worries(const Edit &e) {
  if (!e.solid()) {
    bool in = false;
    W.near(e.p.x, e.p.z, .1f, [&](int, const Solid &s) {
      float u, v;
      return in |= s.y0 < e.p.y + .9f && s.local(e.p.x, e.p.z, u, v) && s.top(u) > e.p.y + .3f;
    });
    return (in ? WO_WALL : 0) | (waterY(e.p.x, e.p.z) > e.p.y + .3f ? WO_WATER : 0);
  }
  static const float UNDER = 3.6f, OVER = .13f, TRACK = TRAM_W + .1f;  // what everybody fits under, what a wheel rolls over
  const Edit::Box b = e.box();
  const vec3 f = yawDir(e.yaw), rt{-f.z, 0, f.x};
  const float hx = std::max(b.hx, .05f), hz = std::max(b.hz, .05f), R = sqrtf(hx * hx + hz * hz);
  int w = waterY(b.p.x, b.p.z) > b.y1 - .05f ? WO_WATER : 0;
  auto inWay = [&](vec3 at) { return b.y0 < at.y + UNDER && b.y1 > at.y + OVER; };
  // A grid of points over it, close enough together for a wall to be hit.
  const int nx = std::min(40, 1 + (int)ceilf(2 * hx / .4f)), nz = std::min(40, 1 + (int)ceilf(2 * hz / .4f));
  std::vector<int> lanes, shut;
  gMap.around(b.p, R + 3, lanes);
  std::vector<const Solid *> walls;
  for (const auto &t : W.tile)
    if (t->state == Tile::LIVE && t->kind != TK_EDIT && t->dist(b.p) < R + 2)  // what the level has added is looked at below
      for (int i = t->sol0; i < t->sol0 + t->nsol; i++)
        if (const Solid &s = W.sol[i]; s.y0 < b.y1 - .05f && std::max(s.ya, s.yb) > b.y0 + .15f && len(vec2{s.cx - b.p.x, s.cz - b.p.z}) < s.R + R + .1f)
          walls.push_back(&s);
  for (int i = 0; i < nx; i++)
    for (int j = 0; j < nz; j++) {
      const vec3 p = b.p + f * (hx * .96f * (2.f * i / (nx - 1) - 1)) + rt * (hz * .96f * (2.f * j / (nz - 1) - 1));
      vec3 at;
      float u, v;
      for (const Solid *s : walls)
        if (s->local(p.x, p.z, u, v) && s->top(u) > b.y0 + .15f) w |= WO_WALL;
      for (int id : lanes)
        if (nearWay(gMap.lane[id].p, p, 1.7f, at) && inWay(at) && std::find(shut.begin(), shut.end(), id) == shut.end()) shut.push_back(id);
    }
  if (!shut.empty()) w |= WO_ROAD;
  // Every lane of one direction: nobody gets round it. The other things of the level do not count together with it yet.
  for (int id : shut) {
    auto free = [&](int side) {
      for (int k = side, n = 0; k >= 0 && n < 8; k = side == gMap.lane[id].left ? gMap.lane[k].left : gMap.lane[k].right, n++)
        if (std::find(shut.begin(), shut.end(), k) == shut.end()) return true;
      return false;
    };
    if (!free(gMap.lane[id].left) && !free(gMap.lane[id].right)) w |= WO_BLOCKS;
  }
  for (const TramLine &l : tramLines())
    for (const TramRun &r : l.run)
      for (size_t i = 1; i < r.p.size(); i++) {
        const vec3 a = r.p[i - 1], d = flat(r.p[i] - a), m = (a + r.p[i]) * .5f;
        const float L = len(d);
        if (L > .01f && len(flat(m - b.p)) < R + L + 3 && inWay(m) && boxesMeet(b.p, f, hx, hz, m, d / L, L * .5f, TRACK)) w |= WO_TRACK;
      }
  for (const Edit &q : gLevel.list)
    if (q.id != e.id && q.solid()) {
      const Edit::Box o = q.box();
      if (o.y0 < b.y1 - .05f && o.y1 > b.y0 + .05f && boxesMeet(b.p, f, hx - .03f, hz - .03f, o.p, yawDir(q.yaw), o.hx - .03f, o.hz - .03f)) w |= WO_OTHER;
    }
  return w;
}
// ---- changing a level ---------------------------------------------------------
// The rules, without a screen: the editor, the tests and one day a host use the same. Every change goes through here, reaches the loaded city at once and can
// be undone.
struct Workshop {
  struct Step {
    std::vector<std::pair<Edit, bool>> was, now;  // each edit it touched, before and after; false: it was not there
  };
  static const size_t KEEP = 500;
  std::vector<Step> done, undone;
  const char *why = nullptr;  // why the last change was refused
  bool dirty = false;         // something is not in the file yet

  static void put(int id, const std::pair<Edit, bool> &to) {
    const Edit *q = gLevel.find(id);
    const Edit old = q ? *q : Edit();
    const bool had = q;
    if (to.second)
      gLevel.set(to.first);
    else if (had)
      gLevel.unset(id);
    W.change(had ? &old : nullptr, to.second ? &to.first : nullptr);
  }
  void add(Step s) {
    done.push_back(std::move(s));
    if (done.size() > KEEP) done.erase(done.begin());
    undone.clear();
    dirty = true;
  }
  // Puts e into the level: a new one if it has no number yet, and else in the place of the one with that number. Returns its number, or 0 and why.
  int set(Edit e) {
    if ((why = Level::check(e)) || (why = gLevel.room(e))) return 0;
    const Edit *old = e.id ? gLevel.find(e.id) : nullptr;
    if (e.id && !old) return why = "it is gone", 0;
    if (!e.id && gLevel.next >= Level::LAST) return why = "the level is full", 0;
    if (old && *old == e) return e.id;
    if (e.solid() && worries(e) & WO_TRACK) return why = worryText(WO_TRACK), 0;  // the one thing that is forbidden
    Step s;
    if (!e.id) e.id = gLevel.next++;
    s.was.push_back({old ? *old : e, old != nullptr});
    s.now.push_back({e, true});
    put(e.id, s.now[0]);
    add(std::move(s));
    return e.id;
  }
  bool take(int id) {
    if (!gLevel.find(id)) return why = "it is gone", false;
    Step s;
    for (int k : gLevel.with(id)) {  // a job takes its stages along
      const Edit old = *gLevel.find(k);
      s.was.push_back({old, true});
      s.now.push_back({old, false});
    }
    for (const auto &q : s.now) put(q.first.id, q);
    add(std::move(s));
    return true;
  }
  // Both or neither, as one step: something of the city is moved by hiding it and putting the same thing elsewhere. Returns the number of the second.
  int set(const Edit &a, const Edit &b) {
    if (!set(a)) return 0;
    const int id = set(b);
    if (!id) {
      undo();
      undone.pop_back();
      return 0;
    }
    Step s = std::move(done.back());
    done.pop_back();
    done.back().was.push_back(s.was[0]);
    done.back().now.push_back(s.now[0]);
    return id;
  }
  bool undo() { return back(done, undone, false); }
  bool redo() { return back(undone, done, true); }
  bool back(std::vector<Step> &from, std::vector<Step> &to, bool again) {
    if (from.empty()) return false;
    Step s = std::move(from.back());
    from.pop_back();
    if (again)
      for (auto &q : s.now) put(q.first.id, q);
    else
      for (size_t i = s.was.size(); i-- > 0;) put(s.was[i].first.id, s.was[i]);
    to.push_back(std::move(s));
    return dirty = true;
  }
};
static Workshop workshop;
