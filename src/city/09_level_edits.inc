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
  if (e.kind == ED_STAND) {  // what spans a street does not block it: each part counts for itself
    int w = 0;
    for (const Edit *q : gLevel.pieces(e.of)) {
      Edit o = Level::placed(e, *q);
      o.id = e.id;
      w |= worries(o);
    }
    return w;
  }
  if (e.kind == ED_HIDE_AMBIENT || (e.kind == ED_AMBIENT && AMBIENTS[e.what].group >= AG_SOUND)) return 0;  // nothing stands there
  if (!e.solid()) {
    bool in = false;
    W.near(e.p.x, e.p.z, .1f, [&](int, const Solid &s) {
      float u, v;
      return in |= s.y0 < e.p.y + .9f && s.local(e.p.x, e.p.z, u, v) && s.top(u, v, nullptr) > e.p.y + .3f;
    });
    bool road = false;
    if (e.kind == ED_AMBIENT && e.what == AM_CAR) {
      std::vector<int> lanes;
      vec3 at;
      gMap.around(e.p, 4, lanes);
      for (int id : lanes) road |= nearWay(gMap.lane[id].p, e.p, 1.7f, at) && fabsf(at.y - e.p.y) < 2;
    }
    return (road ? WO_ROAD : 0) | (in ? WO_WALL : 0) | (waterY(e.p.x, e.p.z) > e.p.y + .3f ? WO_WATER : 0);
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
        if (s->local(p.x, p.z, u, v) && s->top(u, v, nullptr) > b.y0 + .15f) w |= WO_WALL;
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
  gLevel.bodies([&](const Edit &q) {
    if (q.id == e.id || (q.kind == ED_SHAPE && e.kind == ED_SHAPE)) return;  // shapes in each other are how one builds
    const Edit::Box o = q.box();
    if (o.y0 < b.y1 - .05f && o.y1 > b.y0 + .05f && boxesMeet(b.p, f, hx - .03f, hz - .03f, o.p, yawDir(q.yaw), o.hx - .03f, o.hz - .03f)) w |= WO_OTHER;
  });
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
    const Edit *is = to.second ? gLevel.find(id) : nullptr;  // as the level has it: a copy knows its size only there
    W.change(had ? &old : nullptr, is);
    for (int of : {had && old.part() ? old.of : 0, is && is->part() && !(had && old.of == is->of) ? is->of : 0})
      for (const Edit &q : gLevel.list)
        if (of && q.kind == ED_STAND && q.of == of) W.change(&q, &q);  // all its copies look different now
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
    if (old ? old->locked != e.locked : e.locked) {  // a lock is put on or taken off alone. That works anywhere: what else is wrong with the thing was so before
      if (!old || !Level::alone(e, *old)) return why = old && old->locked ? "it is locked" : "it has to stand there before it can be locked", 0;
      Step s;
      s.was.push_back({*old, true}), s.now.push_back({e, true});
      now(e.id, s.now[0]);
      add(std::move(s));
      return e.id;
    }
    if ((old && (why = gLevel.shut(*old))) || (why = gLevel.shut(e))) return 0;
    if (e.solid() && worries(e) & WO_TRACK) return why = worryText(WO_TRACK), 0;  // the one thing that is forbidden
    if (e.part())  // nor may one of its copies come to stand there
      for (const Edit &q : gLevel.list)
        if (q.kind == ED_STAND && q.of == e.of && worries(Level::placed(q, e)) & WO_TRACK) return why = "one of its copies would stand on the tracks", 0;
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
    const Edit *e = gLevel.find(id);
    if (!e) return why = "it is gone", false;
    if ((why = gLevel.shut(*e))) return false;
    if (e->part() && gLevel.pieces(e->of).size() < 2) return why = "an object needs a part", false;
    if (e->kind == ED_OBJECT && std::any_of(gLevel.list.begin(), gLevel.list.end(), [&](const Edit &q) { return q.kind == ED_STAND && q.of == id; }))
      return why = "copies of it still stand in this level", false;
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
  // Several shapes and copies become one object with that name, and a copy of it stands where they were. fresh: shapes that are not in the level yet, already
  // counted from the middle of the object; then stand is where the copy is to be. One step. Returns the number of the copy, or 0 and why.
  int gather(const std::string &name, const std::vector<int> &ids, const std::vector<Edit> &fresh, Edit stand) {
    Step s;
    group = &s;
    why = nullptr;
    auto all = [&]() -> int {
      std::vector<std::pair<Edit, int>> part;  // as they stand in the city, and the number of the shape that it was, or 0
      std::vector<int> away;
      for (int id : ids) {
        const Edit *q = gLevel.find(id);
        if (!q || !(q->kind == ED_STAND || (q->kind == ED_SHAPE && !q->of))) return why = "only shapes can become an object", 0;
        if (q->kind == ED_SHAPE)
          part.push_back({*q, id});
        else {
          for (const Edit *k : gLevel.pieces(q->of)) part.push_back({Level::placed(*q, *k), 0});
          away.push_back(id);
        }
      }
      if (part.size() + fresh.size() > (size_t)Level::PARTS) return why = "an object has 30 parts at most", 0;
      if (part.empty() && fresh.empty()) return why = "there is nothing in it", 0;
      if (!part.empty()) {  // its middle: on the ground below the middle of all
        vec3 lo{1e9f, 1e9f, 1e9f}, hi = -lo;
        for (const auto &q : part) {
          const Edit::Box b = q.first.box();
          const float c = fabsf(cosf(q.first.yaw)), k = fabsf(sinf(q.first.yaw)), x = b.hx * c + b.hz * k, z = b.hx * k + b.hz * c;
          lo = {std::min(lo.x, b.p.x - x), std::min(lo.y, b.y0), std::min(lo.z, b.p.z - z)}, hi = {std::max(hi.x, b.p.x + x), 0, std::max(hi.z, b.p.z + z)};
        }
        stand = Edit();
        stand.p = Level::neat(vec3{(lo.x + hi.x) * .5f, lo.y, (lo.z + hi.z) * .5f});
      }
      stand.kind = ED_STAND, stand.id = 0;
      Edit o;
      o.kind = ED_OBJECT, o.text = name;
      if (!(stand.of = set(o))) return 0;
      for (int id : away)
        if (!take(id)) return 0;
      for (const auto &q : part) {
        Edit k = Level::inside(stand, q.first);
        k.id = q.second;
        if (!set(k)) return 0;
      }
      for (Edit k : fresh) {
        k.id = 0, k.of = stand.of;
        if (!set(k)) return 0;
      }
      return set(stand);
    };
    const int id = all();
    group = nullptr;
    if (!id)
      restore(s.was);
    else
      add(std::move(s));
    return id;
  }
  // A copy becomes the shapes that it is made of. The object stays, for others. Returns the number of the last one.
  int scatter(int id) {
    const Edit *q = gLevel.find(id);
    if (!q || q->kind != ED_STAND) return why = "it is gone", 0;
    std::vector<Change> c{{*q, false}};
    for (const Edit *k : gLevel.pieces(q->of)) {
      c.push_back({Level::placed(*q, *k), true});
      c.back().e.id = 0;
    }
    return set(c);
  }
  bool undo() { return back(done, undone, false); }
  bool redo() { return back(undone, done, true); }
  void restore(const std::vector<std::pair<Edit, bool>> &was) {
    for (size_t i = was.size(); i-- > 0;) now(was[i].first.id, was[i]);
  }
  // Whether taking back or repeating that step would change something that is locked now. The lock itself may go and come: that is a step like any other.
  const char *shut(const std::unordered_map<int, const std::pair<Edit, bool> *> &left, const Step &s, bool again) const {
    std::unordered_map<int, const std::pair<Edit, bool> *> to;  // as each would be then
    if (again)
      for (const auto &q : s.now) to[q.first.id] = &q;
    else
      for (size_t i = s.was.size(); i-- > 0;) to[s.was[i].first.id] = &s.was[i];
    for (const auto &q : left) {
      const std::pair<Edit, bool> &is = *q.second, &will = *to.at(q.first);
      if (is.second == will.second && (!is.second || Level::alone(is.first, will.first))) continue;
      const char *no = is.second ? gLevel.shut(is.first) : nullptr;
      if (!no && will.second && will.first.part()) no = gLevel.shut(will.first);
      if (no) return no;
    }
    return nullptr;
  }
  // Takes back the last step, or does it again. Somebody else may have changed the same things meanwhile, built on them or locked them: then the step is
  // forgotten, or it would stand in the way of all that he did before.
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
    if ((why = shut(left, s, again))) return false;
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
