// ---- buildings that a level changes -------------------------------------------------
using HouseLot = CityPlan::Lot;
// Anything that an edit may ask for, sensible or not.
static Edit anyHouse(Rng &r, const Houses::House &h) {
  Edit e = Houses::asIs(h);
  if (r.chance(.5f)) do e.use = r.i(HOUSE_USES);
    while (!*HOUSE_USE[e.use].key);
  if (r.chance(.6f)) e.floors = r.i(r.chance(.3f) ? 60 : 9);
  if (r.chance(.4f))
    for (float &v : e.in) v = r.chance(.4f) ? 0 : r.r(-6, 4);
  else if (r.chance(.6f))
    e.in[r.i(4)] = r.r(-5, 5);
  if (r.chance(.3f)) e.wall = r.i(0x1000000);
  check(!Level::check(e), "an edit of a building is in range");
  return e;
}
static bool overlap(const Poly &a, const Poly &b, float slack) {
  for (int k = 0; k < 2; k++)
    for (size_t i = 0; i < (k ? b : a).size(); i++) {
      const vec2 d = Houses::along(k ? b : a, i);
      if (Houses::gap(k ? b : a, k ? a : b, {-d.y, d.x}) > -slack) return false;
    }
  return true;
}
static uint64_t kitPrint(const Kit &k) {
  Print o;
  for (const Mesh *m : {&k.mesh, &k.glass}) {
    for (const Vtx &v : m->v) o.add(v.p.x), o.add(v.p.y), o.add(v.p.z), o.add(v.n.x), o.add(v.n.z), o.add(v.uv.x), o.add(v.uv.y);
    for (uint32_t i : m->i) o.add((int)i);
  }
  for (const Solid &s : k.sol) o.add(s.cx), o.add(s.cz), o.add(s.hx), o.add(s.hz), o.add(s.y0), o.add(s.ya), o.add(s.yb), o.add((int)s.t);
  for (const Prop &q : k.props) o.add(q.kind), o.add(q.p.x), o.add(q.p.y), o.add(q.p.z), o.add(q.yaw);
  o.add((int)k.rails.size()), o.add((int)k.emit.size()), o.add((int)k.lights.size());
  return o.h;
}
static Tile *tileOf(const Houses::House &h) {
  for (auto &t : W.tile)
    if (melbourne() ? t->kind == TK_MEL && h.at.x >= t->x0 && h.at.x < t->x1 && h.at.z >= t->z0 && h.at.z < t->z1
                    : t->kind == TK_BLOCK && t->a == h.name / Houses::EACH)
      return t.get();
  return nullptr;
}
// One wall of it a little further out, where there is room for that.
static bool larger(Edit &e, float by) {
  for (int w : {1, 0, 2, 3}) {
    Edit q = e;
    q.in[w] = -by;
    if (!Houses::no(q)) return e = q, true;
  }
  return false;
}
// Every shop has been dealt, and has a sign that there is.
static void shopsOf(const HouseLot &l, int salt, const std::string &what) {
  if (l.tier.empty()) return;
  HouseLot q = l;
  q.p = l.tier[0].p, q.face = l.tier[0].face;
  for (size_t e = 0; e < q.p.size(); e++) {
    if ((q.face[e] != CityPlan::FC_STREET && q.face[e] != CityPlan::FC_AVENUE) || len(q.p[(e + 1) % q.p.size()] - q.p[e]) < .06f) continue;
    size_t n = 0;
    for (const CityPlan::Module &m : CityPlan::modules(q, e, salt)) {
      if (m.kind != CityPlan::MD_SHOP && m.kind != CityPlan::MD_OLD) continue;
      n++;
      check(m.art >= 0 && m.art < (m.kind == CityPlan::MD_OLD ? (int)strlen(CityPlan::OLD_TRADES) : (int)Kit::fascias().size()), what + fmt(": a shop has sign %d", m.art));
    }
    check(e < l.let.size() && l.let[e].size() == n, what + fmt(": %d shops in a wall", (int)n));
  }
}
// All buildings by themselves, without a loaded city: rules, limits, room.
static void testHouseRules(int seed) {
  Rng r(seed);
  int all = 0, kept = 0, tried = 0, done = 0, grown = 0, room = 0;
  std::map<std::string, int> why;
  for (int b = 0; b < (melbourne() ? 1 : (int)gMap.block.size()); b++) {
    const std::vector<Houses::House> in = Houses::in(b);
    std::vector<Edit> list;
    std::set<int> names;
    for (const Houses::House &h : in) {
      all++;
      shopsOf(h.lot, h.salt, fmt("%d as it is", h.name));
      check(names.insert(h.name).second, "every building has a name of its own");
      const Edit e = Houses::asIs(h);
      const char *no = Houses::no(e);
      if (no) {
        kept++;
        why[no]++;
        continue;
      }
      HouseLot l;
      Houses::remake(h, e, l);
      bool same = l.use == h.lot.use && l.H == h.lot.H && l.wall == h.lot.wall && l.seed == h.lot.seed && l.p.size() == h.lot.p.size() &&
                  l.tier.size() == h.lot.tier.size();
      for (size_t i = 0; same && i < l.p.size(); i++) same = len(l.p[i] - h.lot.p[i]) == 0 && l.face[i] == h.lot.face[i];
      check(same, "an edit that asks for nothing changes nothing");
      Edit off = e, more = e;
      room += larger(more, .5f);
      off.p.x += .3f;
      check(Houses::no(off) != nullptr, "a building that stands elsewhere is not the one that was meant");
      for (int k = 0; k < 6; k++) {
        const Edit q = anyHouse(r, h);
        tried++;
        if (Houses::no(q)) continue;
        done++;
        list.push_back(q);
        break;
      }
    }
    const auto ch = Houses::changes(list, b);
    check(ch.size() == list.size(), "each edit that may be done is done");
    std::map<int, Poly> now;
    for (const Houses::House &h : in) now[h.name] = h.lot.p;
    for (const Houses::Change &c : ch) {
      now[c.was.name] = c.lot.p;
      shopsOf(c.lot, c.was.salt, fmt("%d changed", c.was.name));
      const float a = fabsf(polyArea(c.lot.p)), z = fabsf(polyArea(c.was.lot.p));
      grown += a > z + .5f;
      check(c.lot.p.size() == c.was.lot.p.size() && c.lot.face.size() == c.lot.p.size() && a >= 23.9f, "it keeps its corners and some size");
      for (size_t i = 0; i < c.lot.tier.size(); i++) {
        const CityPlan::Tier &t = c.lot.tier[i];
        check(t.y1 > t.y0 && t.face.size() == t.p.size() && t.p.size() > 2, "every step of it has a height and walls");
        for (vec2 q : t.p) check(Houses::within(c.lot.p, q, .06f), "no step reaches over the outline");
        if (i) check(fabsf(t.y0 - c.lot.tier[i - 1].y1) < .01f, "and they stand on each other");
      }
      if (!c.lot.tier.empty()) check(fabsf(c.lot.tier.back().y1 - c.lot.H) < .01f, "the last one is its roof");
    }
    for (const Houses::Change &c : ch)
      for (const Houses::House &h : in) {
        if (h.name == c.was.name || len(h.at - c.was.at) > h.R + c.was.R + 40) continue;
        if (overlap(c.was.lot.p, h.lot.p, .05f)) continue;  // the city was made so
        check(!overlap(c.lot.p, now[h.name], .05f), fmt("%d and %d do not reach into each other", c.was.name, h.name));
      }
  }
  printf("%d buildings, %d are needed, %d have room, %d of %d wishes done, %d grown\n", all, kept, room, done, tried, grown);
  for (const auto &w : why) printf("  %d: %s\n", w.second, w.first.c_str());
  check(done > all / 2 && grown > (melbourne() ? 1 : 50) && room > (melbourne() ? 60 : 3000) && kept < all / 5, "most buildings can be changed");
}
static void testHouseFiles(int seed) {
  Rng r(seed);
  Level l;
  l.on = true, l.id = 0x77, l.name = "HOUSES", l.city = melbourne(), l.next = 1400;
  int id = Level::OWN;
  for (int b = 0; b < 300 && id < 1300; b++) {
    const auto &in = Houses::in(melbourne() ? 0 : b);
    if (in.empty()) continue;
    Edit e = anyHouse(r, in[(size_t)(melbourne() ? b * 2 : r.i((int)in.size()))]);
    e.id = id++;
    l.set(e);
  }
  Level back;
  std::string why;
  check(Level::parse(l.text(), back, why) && back.list == l.list && back.text() == l.text(), "changed buildings come back from a file exactly: " + why);
  for (const Edit &e : l.list) {  // and from other players, one at a time
    Edit q;
    check(Level::one(Level::line(e), q, why) && q == e, "a changed building can be sent: " + why);
  }
  const std::string HEAD = "gridlock-level 1\nid 6f1c09a2b7e4d385\nname A\ncity newyork\nnext 1100\n";
  auto refused = [&](const std::string &s, const char *what) {
    Level q;
    check(!Level::parse(HEAD + s + "\nend\n", q, why) && !why.empty() && q.list.empty(), std::string("refused: ") + what);
  };
  check(Level::parse(HEAD + "house 1001 70 1 2 3\nend\n", back, why), "the shortest line is read: " + why);
  refused("house 1001 -4 1 2 3", "a building before the first");
  refused("house 1001 7e8 1 2 3", "a building after the last");
  refused("house 1001 7.5 1 2 3", "half a building");
  refused("house 1001 office 1 2 3", "a building without a number");
  refused("house 1001 70 1 2", "a building without a place");
  refused("house 1001 70 1 nan 3", "a building that is nowhere");
  refused("house 1001 70 1 2 3 kind castle", "a kind that nobody builds");
  refused("house 1001 70 1 2 3 kind", "a kind without a name");
  refused("house 1001 70 1 2 3 floors -2", "floors below nothing");
  refused("house 1001 70 1 2 3 floors 900", "a tower to the moon");
  refused("house 1001 70 1 2 3 in 1 2 3", "three walls");
  refused("house 1001 70 1 2 3 in 1 2 3 nan", "a wall that is nowhere");
  refused("house 1001 70 1 2 3 in 1 2 3 5000", "a wall in another town");
  refused("house 1001 70 1 2 3 wall red", "a colour in words");
  refused("house 1001 70 1 2 3 wall 1234567", "a colour with too many figures");
  refused("house 1001 70 1 2 3 cellar 2", "a cellar");
  refused("house 1001 70 1 2 3\nhouse 1002 70 1 2 3 floors 2", "one building changed twice");
}
// What the tile of a building is made of, near and far.
struct HouseKits {
  std::unique_ptr<Kit> near_{}, far_{};
  explicit HouseKits(const Tile &t) : near_(assemble(t)), far_(new Kit) { buildFar(t, *far_); }
};
static bool solidFree(const Kit &k, vec2 q, float y0, float y1) {
  for (const Solid &s : k.sol) {
    float u, v;
    if (s.prop < 0 && s.yb > s.y0 && s.local(q.x, q.y, u, v) && s.top(u) > y0 && s.y0 < y1) return false;
  }
  return true;
}
// Crowns of trees, and landmarks next door: from afar those are drawn in blocks that reach a little further.
static bool other(vec2 p) {
  if (!melbourne()) return false;
  const CellMap &l = cellMap();
  for (const auto &t : l.tree)
    if (len(vec2{t.x, t.z} - p) < std::max(t.h, t.r * 2.2f)) return true;
  for (int j = l.cz(p.y) - 4; j <= l.cz(p.y) + 4; j++)
    for (int i = l.cx(p.x) - 4; i <= l.cx(p.x) + 4; i++)
      if (l.on(i, j) && l.stand.first[j * l.GX + i + 1] > l.stand.first[j * l.GX + i]) return true;
  return false;
}
// A building as the loaded city has it, against its plan.
static int wallsMet = 0;
static void lookAt(const Houses::House &h, const HouseLot &l, const HouseKits &k, const std::string &what) {
  const float y = h.at.y;
  vec2 mid{0, 0};
  for (vec2 q : l.p) mid = mid + q * (1.f / l.p.size());
  auto others = [&](vec2 q, float slack) {
    for (const Houses::House &o : Houses::in(h.name / Houses::EACH))
      if (o.name != h.name && Houses::within(o.lot.p, q, slack)) return true;
    return false;
  };
  if (l.tier.empty()) {
    int n = 0;
    for (size_t i = 0; i < h.lot.p.size(); i++)
      for (float s : {.2f, .5f, .8f}) {
        const vec2 q = h.lot.p[i] * s + mid * (1 - s);
        if (others(q, .3f)) continue;
        n++;
        const float g = melbourne() ? cellMap().land(q.x, q.y) : CURB;
        const Ground w = W.ground(q.x, q.y, g + 60);
        if (l.use == CityPlan::US_EMPTY) check(fabsf(w.y - g) < .05f, what + fmt(": the ground is free, not %.2f above", w.y - g));
        if (l.use == CityPlan::US_EMPTY) check(solidFree(*k.near_, q, g + .1f, g + 300), what + ": nothing solid is left");
      }
    check(n > 0, what + ": there is a place to look");
  }
  // Rays from outside meet it where its walls are drawn; above its roof they pass.
  int met = 0;
  for (size_t i = 0; i < l.tier.size(); i++) {
    const CityPlan::Tier &t = l.tier[i];
    for (size_t e = 0; e < t.p.size(); e++) {
      const vec2 a = t.p[e], b = t.p[(e + 1) % t.p.size()], d = norm(b - a), n{-d.y, d.x}, m = (a + b) * .5f, o = m + n * 1.1f;
      if (len(b - a) < 1.5f || others(o, .2f) || l.use == CityPlan::US_GARAGE) continue;
      const float up = y + std::max(t.y0 + 1.2f, std::min(t.y1 - 1, t.y0 + 9));
      if (!solidFree(*k.near_, o, up - .1f, up + .1f)) continue;
      met++;
      const float s = W.ray({o.x, up, o.y}, {-n.x, 0, -n.y}, 8, true);
      check(fabsf(s - 1.1f) < .35f || (s < 1.1f && t.y0 < .1f), what + fmt(": the wall is %.2f away, not 1.1", s));
    }
    const Poly &p = t.p;
    vec2 c{0, 0};
    for (vec2 q : p) c = c + q * (1.f / p.size());
    if (i + 1 == l.tier.size()) check(W.ground(c.x, c.y, y + 500).y > y + t.y1 - .05f, what + ": its roof can be stood on");
  }
  if (!l.tier.empty()) wallsMet += met;
  // The drawn walls: as high as the plan says from near and far, and nothing where it does not stand any more.
  for (const Kit *q : {k.near_.get(), k.far_.get()}) {
    const char *view = q == k.far_.get() ? "far" : "near";
    float top = -1e9f;
    bool roof = false;
    int stray = 0;
    vec3 where;
    for (const Vtx &v : q->mesh.v) {
      const vec2 p{v.p.x, v.p.z};
      if (Houses::within(l.p, p, -.25f)) top = std::max(top, v.p.y);
      roof |= Houses::within(l.p, p, .1f) && fabsf(v.p.y - y - l.H) < .3f;
      const bool gone = Houses::within(h.lot.p, p, -.4f) && !(l.tier.size() && Houses::within(l.p, p, 3.5f));
      if (gone && !others(p, 3.5f) && v.p.y > y + (melbourne() ? 9.f : 5.2f) && l.use != CityPlan::US_POCKET && !other(p)) stray++, where = v.p;
    }
    check(!stray, what + fmt(", %s: %d corners hang where it has gone, one at %.1f %.1f %.1f", view, stray, where.x, where.y, where.z));
    if (!l.tier.empty()) check(roof && top < y + l.H + 32, what + fmt(", %s: it is %.1f high, not %.1f", view, top - y, l.H));
  }
}
struct HouseShots {
  EditTest T;
  // From where most of a building can be seen, beginning at the side of the street.
  static vec3 clear(const Houses::House &h, vec2 n) {
    const vec3 top = h.at + vec3{0, h.lot.H + 2, 0}, mid = h.at + vec3{n.x, 0, n.y} * (h.R + 1) + vec3{0, h.lot.H * .4f, 0};
    vec3 best = top + vec3{n.x, 0, n.y} * (h.R + 25) + vec3{0, 25, 0};
    for (float up : {.5f, .2f, 1.f})
      for (float a : {.5f, -.5f, 0.f, .9f, -.9f})
        for (float d : {24.f, 17.f, 34.f}) {
          const vec2 w{n.x * cosf(a) - n.y * sinf(a), n.x * sinf(a) + n.y * cosf(a)};
          const vec3 eye = h.at + vec3{w.x, 0, w.y} * (h.R + d) + vec3{0, 5 + h.lot.H * up, 0};
          bool free = true;
          for (vec3 q : {top, mid}) free &= W.ray(eye, norm(q - eye), len(q - eye), true) >= len(q - eye) - 1;
          if (free) return eye;
        }
    return best;
  }
  void shot(const std::string &name, vec3 eye, vec3 at) {
    if (T.shots.empty()) return;
    W.stream(eye, {0, 0, 0}, true);
    for (int i = 0; i < 3; i++) W.stream(eye, {0, 0, 0}, true);
    T.v = View();
    T.v.eye = eye, T.v.at = at, T.v.fov = len(eye - at) > 200 ? .28f : 1.05f;
    gTime += 3;  // no tile is melting into another any more
    T.photo(name.c_str());
  }
};
// With the keys, as somebody who builds.
static void testHouseKeys(HouseShots &S, int seed) {
  EditTest &T = S.T;
  Rng r(seed + 5);
  const vec3 home = gSeat->hero.p;
  Houses::House h, needed;
  float best = 1e9f, near_ = 1e9f;
  for (int b = 0; b < (melbourne() ? 1 : (int)gMap.block.size()); b++)
    for (const Houses::House &q : Houses::in(b)) {
      Edit e = Houses::asIs(q);
      const float d = len(q.at - home);
      if (Houses::no(e)) {
        if (d < near_ && !q.lot.tier.empty()) near_ = d, needed = q;
      } else if (d < best && larger(e, 1) && q.lot.H < 40 && q.lot.H > 9 && fabsf(polyArea(q.lot.p)) > 100)
        best = d, h = q;
    }
  check(best < 600 && near_ < 1500, fmt("there is a building %.0f metres away, and one that is needed %.0f away", best, near_));
  T.swap();
  check(game.mode == Game::EDIT, "Y begins to build");
  T.tap(K_1);
  T.tap(K_5);
  check(editor.group == Editor::HOUSES && !editor.full, "5 is the tool for buildings, and puts away what he had");
  auto from = [&](const Houses::House &q) {  // straight down, whatever is there
    W.stream(q.at, {0, 0, 0}, true);
    T.aim(q.at + vec3{0, .1f, 0}, {1.5f, q.lot.H + 70, .5f});
  };
  from(h);
  check(editor.under.on && editor.under.city && editor.under.e.what == h.name, "the cross finds the building");
  const vec2 fd = Houses::along(h.lot.p, (size_t)Houses::front(h.lot)), fn{-fd.y, fd.x};
  const vec3 eye = HouseShots::clear(h, fn), mid = h.at + vec3{0, h.lot.H * .6f, 0};
  T.aim(mid, eye - mid);
  T.look("keys-1-found");
  from(h);
  T.tap(K_FIRE);
  check(editor.full && editor.hand.what == h.name, "a click takes it");
  {  // the catalogue
    const Edit had = editor.hand;
    tabKey(true);
    check(testGoods(T) > 3, "it can become several kinds of building with a click");
    T.photo("tab-houses");
    clickOn(T, Tray::SELECT);
    check(!editor.full && clickOn(T, Tray::GOODS + 2) && !editor.full, "without a building nothing of it can be had");
    tabKey(false);
    T.tap(K_FIRE);
    check(editor.full && editor.hand == had, "and nothing was built");
  }
  auto wait = [&] {  // the workers need their time, however fast the frames follow each other here
    for (int i = 0; i < 2; i++) W.stream(h.at, {0, 0, 0}, true);
    gTime += 3;
    T.frames(20);
  };
  auto see = [&](const char *name) {
    if (T.shots.empty()) return;
    const vec3 was = editor.eye;
    const float yaw = editor.yaw, pitch = editor.pitch;
    T.aim(mid, eye - mid);
    T.look(name);
    editor.eye = was, editor.yaw = yaw, editor.pitch = pitch;
  };
  T.tap(K_HARD), T.tap(K_HARD);
  check(editor.hand.floors == h.lot.floors + 2, "I puts floors on it");
  see("keys-2-higher");
  T.tap(K_HEEL);
  check(editor.hand.floors == h.lot.floors + 1, "K takes one off");
  T.tap(K_FIRE), wait();
  check(!editor.full && gLevel.list.size() == 1 && gLevel.list[0].floors == h.lot.floors + 1, "a click builds it");
  Houses::Change now;
  auto changed = [&] {
    const auto c = Houses::changes(gLevel.list, h.name / Houses::EACH);
    if (c.size() == 1) now = c[0];
    return c.size() == 1;
  };
  check(changed() && W.ground(h.at.x, h.at.z, 500).y >= h.at.y + now.lot.H - .1f, "and it is that high");
  see("keys-3-built");
  from(h);
  check(editor.under.on && !editor.under.city, "the cross finds it as a thing of the level");
  T.tap(K_FIRE);
  check(editor.full && editor.hand.id == gLevel.list[0].id, "and it can be taken again");
  // Every kind that is on the shelf, and every key that moves walls, a while each. What he holds can always be built.
  std::set<int> kinds;
  for (size_t i = 0; i < HouseTool::uses().size(); i++) {
    T.tap(K_CAM);
    kinds.insert(editor.hand.use);
    if (i == 4 || i == 7) see(fmt("keys-4-kind-%d", (int)i).c_str());
    const int use = HouseTool::uses()[(size_t)editor.ware[Editor::HOUSES]];
    check(editor.full && !Houses::no(editor.hand) && use == editor.hand.use, "C takes the next kind that is possible");
  }
  check(kinds.size() > 5 && kinds.count(CityPlan::US_EMPTY) && kinds.count(-1), fmt("%d kinds", (int)kinds.size()));
  while (editor.hand.use != -1) T.tap(K_REPLAY);
  int moved = 0;
  for (Key k : {K_IMP, K_TRE, K_HARD, K_HEEL, K_METHOD, K_INDY, K_HORN, K_BOARD}) {
    const Edit was = editor.hand;
    T.hold(k, 150);
    moved += !(was == editor.hand);
    check(!Houses::no(editor.hand), "the keys stop where there is no more room");
    if (k == K_BOARD) see("keys-5-small");
  }
  check(moved >= 5, fmt("%d of 8 keys change it", moved));
  const int wall = editor.hand.wall;
  T.tap(K_SHOVE);
  check(editor.hand.wall != wall, "L paints it");
  for (int i = 0; i < 60; i++) {
    static const Key K[] = {K_IMP, K_TRE, K_HARD, K_HEEL, K_METHOD, K_INDY, K_HORN, K_BOARD, K_CAM, K_REPLAY, K_SHOVE, K_KICK};
    T.tap(K[r.i(12)]);
    check(editor.full && !Houses::no(editor.hand), "whatever he presses, it can be built");
  }
  T.tap(K_FIRE), wait();
  check(!editor.full && gLevel.list.size() == 1, "and it is still one change");
  // Away, back, and away for good.
  T.tap(K_AIM);
  while (workshop.done.size() > 1) T.tap(K_T);
  from(h);
  T.tap(K_X), wait();
  check(gLevel.list.size() == 1 && gLevel.list[0].use == CityPlan::US_EMPTY, "X takes the building away");
  check(fabsf(W.ground(h.at.x, h.at.z, 500).y - h.at.y) < 2.5f, "and one can walk there");
  see("keys-6-gone");
  T.tap(K_T), wait();
  check(W.ground(h.at.x, h.at.z, 500).y > h.at.y + 5, "T brings it back");
  from(h);
  T.tap(K_X), wait();
  from(h);
  check(editor.under.on && editor.under.e.use == CityPlan::US_EMPTY, "the empty lot can be found");
  T.tap(K_X), wait();
  check(gLevel.list.empty() && W.ground(h.at.x, h.at.z, 500).y > h.at.y + 5, "and X there puts up what the city had");
  // One that something needs.
  from(needed);
  check(editor.under.on && editor.under.e.what == needed.name, "a building that is needed is found as well");
  T.tap(K_FIRE);
  check(!editor.full && editor.say.find("does not work") != std::string::npos, "but cannot be taken: " + editor.say);
  T.look("keys-7-needed");
  T.tap(K_X);
  check(gLevel.list.empty(), "nor taken away");
  // The other shelves do not see buildings.
  from(h);
  T.tap(K_FIRE), T.tap(K_HARD), T.tap(K_FIRE), wait();
  T.tap(K_1), T.tap(K_AIM);
  from(h);
  check(!editor.under.on || editor.under.e.kind != ED_HOUSE, "with another shelf nobody takes a building by mistake");
  while (workshop.undo()) {
  }
  T.aim(home, {-6, 5, 0});
  W.stream(home, {0, 0, 0}, true);
  T.swap();
  check(game.mode == Game::PLAY, "and Y leads back into the street");
  T.frames(20);
}
static void testHouses(int seed) {
  HouseShots S;
  if (const char *l = getenv("LOOK")) S.T.shots = l;
  S.T.dir = testFolder();
  Level first;
  first.id = 0x51ed, first.name = "HOUSES", first.city = melbourne();
  const std::string path = S.T.dir + "/levels/houses.txt";
  std::string why;
  check(LevelFiles::write(path, first.text()) && levelFiles.open(path, why), "the level can be opened: " + why);
  if (!openGL(S.T.fb)) return check(false, "there is a picture");
  R.budget = 1e9f;
  saves.open(S.T.dir);
  gEnv.hour = 14;
  game.init();
  front.leave();
  game.mode = Game::PLAY;
  gSeat->in = Input();
  testHouseRules(seed);
  testHouseFiles(seed);
  S.T.frames(10);
  testHouseKeys(S, seed);
  Rng r(seed);
  const vec3 home = gSeat->hero.p;
  auto fresh = [&] {
    for (auto &t : W.tile)
      if (t->state == Tile::LIVE) W.drop(*t);
    for (int i = 0; i < 3; i++) W.stream(home, {0, 0, 0}, true);
    for (int i = 0; i < 400; i++) W.stream(home, {0, 0, 0});
  };
  fresh();
  soundWorld("before");
  const uint64_t was = cityPrint();
  gLevel.on = true;
  gLevel.city = melbourne();
  // Buildings of several kinds, first near the start and then anywhere.
  std::vector<Houses::House> some;
  for (int n = 0; n < 9000 && some.size() < 14; n++) {
    const auto &in = Houses::in(melbourne() ? 0 : r.i((int)gMap.block.size()));
    if (in.empty()) continue;
    const Houses::House &h = in[(size_t)r.i((int)in.size())];
    Edit more = Houses::asIs(h);
    if (some.size() < 3 && !larger(more, 1)) continue;  // most have no room; some of these have
    int alike = 0;  // two of a kind are enough
    for (const Houses::House &o : some) alike += o.name == h.name ? 2 : o.lot.use == h.lot.use;
    if (Houses::no(Houses::asIs(h)) || h.lot.tier.empty() || alike > 1) continue;
    some.push_back(h);
  }
  static const struct {
    const char *name;
    int use, more;
    float in[4];
  } WISH[] = {{"higher", -1, 3, {}}, {"other", CityPlan::US_LOFT, 0, {}}, {"tower", CityPlan::US_SLAB, 0, {}}, {"smaller", -1, 0, {1, 2, 1, .5f}},
              {"larger", -1, 0, {}}, {"empty", CityPlan::US_EMPTY, 0, {}}};
  int looked[6] = {};
  for (size_t i = 0; i < some.size(); i++) {
    const Houses::House &h = some[i];
    Tile *t = tileOf(h);
    check(t, "it is in a tile");
    if (!t) continue;
    W.stream(h.at, {0, 0, 0}, true);
    const HouseKits before(*t);
    const uint64_t near0 = kitPrint(*before.near_), far0 = kitPrint(*before.far_);
    lookAt(h, h.lot, before, fmt("%d as it is", h.name));
    const vec2 fd = Houses::along(h.lot.p, (size_t)Houses::front(h.lot)), fn{-fd.y, fd.x};
    const vec3 near_ = S.clear(h, fn), far_ = h.at + vec3{fn.x, 0, fn.y} * 260.f + vec3{0, 130, 0},
               at = h.at + vec3{0, 9, 0};
    printf("%d at %.0f %.0f: %s\n", h.name, h.at.x, h.at.z, HouseTool::about(Houses::asIs(h)).c_str());
    if (i < 9) S.shot(fmt("%d-0-near", h.name), near_, at), S.shot(fmt("%d-0-far", h.name), far_, at);
    for (int w = 0; w < 6; w++) {
      Edit e = Houses::asIs(h);
      e.use = WISH[w].use;
      if (WISH[w].more) e.floors = h.lot.floors + WISH[w].more;
      std::copy(WISH[w].in, WISH[w].in + 4, e.in);
      if (e.use == h.lot.use || (w == 4 && !larger(e, 1.5f) && !larger(e, 1))) continue;
      if (!workshop.set(e)) {
        check(workshop.why && *workshop.why, "a refusal has a reason");
        continue;
      }
      looked[w]++;
      const std::string what = fmt("%d %s", h.name, WISH[w].name);
      W.stream(h.at, {0, 0, 0}, true);
      for (int k = 0; k < 2; k++) W.stream(h.at, {0, 0, 0}, true);
      check(!World::dim(*t) && !W.stale(*t), what + ": both looks are new");
      HouseLot l;
      check(!Houses::remake(h, e, l), what + ": it can be done");
      const HouseKits now(*t);
      check(kitPrint(*now.near_) != near0 && kitPrint(*now.far_) != far0, what + ": near and far are different from before");
      lookAt(h, l, now, what);
      // Whatever is not at this building is exactly what it was.
      auto rest = [&](const Kit &k) {
        std::multiset<uint64_t> o;
        for (const Solid &s : k.sol) {
          if (s.prop >= 0 || s.yb - h.at.y < .5f || Houses::within(h.lot.p, {s.cx, s.cz}, 8) || Houses::within(l.p, {s.cx, s.cz}, 8)) continue;
          Print q;
          q.add(s.cx), q.add(s.cz), q.add(s.hx), q.add(s.hz), q.add(s.y0), q.add(s.yb), q.add((int)s.t);
          o.insert(q.h);
        }
        for (const Prop &p : k.props) {
          if (Houses::within(h.lot.p, {p.p.x, p.p.z}, 9)) continue;
          Print q;
          q.add(p.kind), q.add(p.p.x), q.add(p.p.y), q.add(p.p.z), q.add(p.yaw);
          o.insert(q.h);
        }
        return o;
      };
      check(rest(*before.near_) == rest(*now.near_), what + ": everything else is as it was");
      auto walls = [&](const Kit &k) {  // of the other buildings, whichever way the ground beside them is drawn now
        std::multiset<uint64_t> o;
        for (const Houses::House &q : Houses::in(h.name / Houses::EACH)) {
          if (q.name == h.name || len(q.at - h.at) > h.R + q.R + 30) continue;
          for (const Vtx &v : k.mesh.v)
            // (a washing line is tied to a wall next door)
            if (const vec2 at{v.p.x, v.p.z}; v.p.y > q.at.y + 5.5f && Houses::within(q.lot.p, at, v.m[0] == M_PLAIN ? -.15f : .05f) &&
                                             !Houses::within(h.lot.p, at, 1.5f) && !Houses::within(l.p, at, 1.5f)) {
              Print p;
              p.add(v.p.x), p.add(v.p.y), p.add(v.p.z), p.add(v.uv.x), p.add(v.uv.y);
              o.insert(p.h);
            }
        }
        return o;
      };
      check(walls(*before.near_) == walls(*now.near_) && walls(*before.far_) == walls(*now.far_), what + ": the neighbours look as before");
      if (i < 9) S.shot(fmt("%d-%d-%s-near", h.name, w + 1, WISH[w].name), near_, at), S.shot(fmt("%d-%d-%s-far", h.name, w + 1, WISH[w].name), far_, at);
      check(workshop.undo(), "it can be undone");
      for (int k = 0; k < 3; k++) W.stream(h.at, {0, 0, 0}, true);
      const HouseKits again(*t);
      check(kitPrint(*again.near_) == near0 && kitPrint(*again.far_) == far0, what + ": undone, the tile is the same to the last corner");
    }
  }
  check(wallsMet > 100, fmt("%d walls were looked at", wallsMet));
  for (int w = 0; w < 6; w++) check(looked[w] > 0, fmt("%s was tried (%d)", WISH[w].name, looked[w]));
  // Many of them round somebody who walks about.
  W.stream(home, {0, 0, 0}, true);
  gSeat->player->toFoot(Player::freeNear(home, home.y + 1), 0);
  std::vector<Houses::House> close;
  for (int b = 0; b < (melbourne() ? 1 : (int)gMap.block.size()); b++)
    for (const Houses::House &h : Houses::in(b))
      if (len(h.at - home) < 330 && !Houses::no(Houses::asIs(h))) close.push_back(h);
  check(close.size() > 30, "there are buildings round the start");
  int set = 0, taken = 0;
  for (int i = 0; i < 260 && !close.empty(); i++) {
    const Houses::House &h = close[(size_t)r.i((int)close.size())];
    Edit e = anyHouse(r, h);
    for (const Edit &q : gLevel.list)
      if (q.kind == ED_HOUSE && q.what == h.name) e.id = q.id;
    if (e.id && r.chance(.3f))
      taken += workshop.take(e.id);
    else
      set += workshop.set(e) != 0;
    if (r.chance(.1f)) workshop.undo();
    if (i % 5 == 0) press(r);
    playOn(r.i(6));
    if (i % 60 == 59) soundWorld(fmt("after %d changed buildings", i + 1).c_str());
  }
  gSeat->in = Input();
  check(set > 40 && taken > 2, fmt("%d changed, %d taken back", set, taken));
  for (const Edit &e : gLevel.list) check(!Houses::no(e), "all that is in the level holds");
  while (!gLevel.list.empty()) workshop.take(gLevel.list.back().id);
  fresh();
  soundWorld("after all of it has gone");
  check(cityPrint() == was, "the city is the same as before");
  for (auto &t : W.tile) check(!World::dim(*t), "and looks the same from afar");
  gLevel = Level();
  workshop = Workshop();
}
