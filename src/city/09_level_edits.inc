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
  if (e.kind == ED_JUMP) return 0;  // somebody has made it: he was there
  if (e.kind == ED_DECAL) return 0;  // it is as thin as paint; what is wrong with it the tool for decals says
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
    long at = 0;                                  // Workshop::steps when it was done or taken back: steps of the map have their place between these
  };
  static const size_t KEEP = 500;
  struct Change {
    Edit e;             // without a number: a new one
    bool there = true;  // false: the one with that number goes
  };
  std::vector<Step> done, undone;  // of the player whose turn it is
  struct Past {
    std::vector<Step> done, undone;
  };
  std::unordered_map<int, Past> past;  // and of the others, by seat: everybody takes back only what he has done himself
  inline static long steps = 0;
  int who = 0;
  bool open = false;                       // others see the level too:
  std::vector<std::pair<int, int>> news;  // which numbers have changed, and by whom, since they were told
  Step *group = nullptr;                   // several changes that are to be one step
  const char *why = nullptr;  // why the last change was refused
  bool dirty = false;         // something is not in the file yet

  void as(int seat) {
    if (seat == who) return;
    past[who] = {std::move(done), std::move(undone)};
    who = seat;
    done = std::move(past[seat].done), undone = std::move(past[seat].undone);
    past.erase(seat);
  }
  // All that is remembered, of everybody: for what lies on ground that has moved.
  template <class F>
  void eachPast(F f) {
    auto all = [&](std::vector<Step> &v) {
      for (Step &s : v)
        for (auto *l : {&s.was, &s.now})
          for (auto &q : *l) f(q.first);
    };
    all(done), all(undone);
    for (auto &q : past) all(q.second.done), all(q.second.undone);
  }
  void now(int id, const std::pair<Edit, bool> &to) {
    put(id, to);
    if (open) news.push_back({id, who});
  }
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
    if (group) {
      group->was.insert(group->was.end(), s.was.begin(), s.was.end());
      group->now.insert(group->now.end(), s.now.begin(), s.now.end());
      return;
    }
    s.at = ++steps;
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
    if (e.kind == ED_HOUSE && (why = Houses::no(e))) return 0;
    Step s;
    if (!e.id) e.id = gLevel.next++;
    s.was.push_back({old ? *old : e, old != nullptr});
    s.now.push_back({e, true});
    now(e.id, s.now[0]);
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
    for (const auto &q : s.now) now(q.first.id, q);
    add(std::move(s));
    return true;
  }
  // All of them or none, as one step. Returns the number of the last one, or 0 and why.
  int set(const std::vector<Change> &all) {
    Step s;
    group = &s;
    int id = 0;
    why = all.empty() ? "there is nothing to do" : nullptr;
    for (const Change &c : all) {
      id = c.there ? set(c.e) : take(c.e.id) ? c.e.id : 0;
      if (!id) break;
    }
    group = nullptr;
    if (!id)
      restore(s.was);
    else if (!s.was.empty())
      add(std::move(s));
    return id;
  }
  // Something of the city is moved by hiding it and putting the same thing elsewhere. Returns the number of the second.
  int set(const Edit &a, const Edit &b) { return set(std::vector<Change>{{a, true}, {b, true}}); }
  bool undo() { return back(done, undone, false); }
  bool redo() { return back(undone, done, true); }
  void restore(const std::vector<std::pair<Edit, bool>> &was) {
    for (size_t i = was.size(); i-- > 0;) now(was[i].first.id, was[i]);
  }
  // Takes back the last step, or does it again. Somebody else may have changed the same things meanwhile, or built on them: then the step is forgotten.
  bool back(std::vector<Step> &from, std::vector<Step> &to, bool again) {
    why = nullptr;
    if (from.empty()) return false;
    Step s = std::move(from.back());
    from.pop_back();
    std::unordered_map<int, const std::pair<Edit, bool> *> left;  // how each was when the step had been done, or taken back
    if (again)
      for (size_t i = s.was.size(); i-- > 0;) left[s.was[i].first.id] = &s.was[i];
    else
      for (const auto &q : s.now) left[q.first.id] = &q;
    for (const auto &q : left) {
      const Edit *e = gLevel.find(q.first);
      if ((e != nullptr) != q.second->second || (e && !(*e == q.second->first))) return why = "somebody has changed it since", false;
    }
    if (again)
      for (auto &q : s.now) now(q.first.id, q);
    else
      restore(s.was);
    for (const auto &q : left) {
      const Edit *e = gLevel.find(q.first);
      if (e ? gLevel.room(*e) == nullptr : gLevel.with(q.first).size() == 1) continue;
      if (again)
        restore(s.was);
      else
        for (auto &k : s.now) now(k.first.id, k);
      return why = "somebody has built on it since", false;
    }
    s.at = ++steps;
    to.push_back(std::move(s));
    return dirty = true;
  }
};
static Workshop workshop;
