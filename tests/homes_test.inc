// Part of TouchTest: the ordinary houses of the map.
static const MapHouse &houseOf(int id) { return m().house[(size_t)CellMap::find(m().house, id)]; }
// A place beside a street where a new house of that size can stand, y as the land. False after many tries.
bool beside(float wide, float deep, vec3 &at) {
  for (int n = 0; n < 4000; n++) {
    const MapRoad &q = m().road[(size_t)r.i((int)m().road.size())];
    const size_t k = 1 + (size_t)r.i((int)q.p.size() - 1);
    const vec3 p = lerp(q.p[k - 1], q.p[k], r.f()), d = norm(flat(q.p[k] - q.p[k - 1])), o = p + vec3{-d.z, 0, d.x} * ((r.chance(.5f) ? 1.f : -1.f) * (q.hw + 5));
    if (Homes::place(m(), {o.x, o.z}, wide, deep).no) continue;
    return at = {o.x, m().land(o.x, o.z), o.z}, true;
  }
  return false;
}
static Homes::Look look(float high, int glass = -1, int tint = -1, int wall = -1) { return {(int)lroundf(high * 10), glass, tint, wall}; }
void homeRules() {
  const CellMap start = m();
  const uint32_t sum0 = MapRoom::sum();
  record();
  worst();
  int did[5] = {}, refused = 0;
  double all[5] = {}, most[5] = {};
  for (int n = 0; n < 160; n++) {
    const int seat = r.i(2), kind = n % 5;
    const MapHouse h = m().house[(size_t)r.i((int)m().house.size())];
    MapStep s;
    if (kind >= 3) s = r.chance(.6f) ? undo : redo;
    else if (kind == 2) {
      vec3 at;
      const float w = r.r(6, 14), d = r.r(8, 16);
      if (!beside(w, d, at)) continue;
      s = MapStep::home(0, {at.x, at.z}, {w, d}, look(r.r(4, 40), r.i(50), r.i(6), r.i(1 << 25)));
    } else
      s = MapStep::home(h.id + 1, {h.corner[0].x, h.corner[0].z}, {0, 0}, {r.chance(.6f) ? 30 + r.i(900) : 0, r.i(100) - 1, r.i(7) - 1, r.chance(.5f) ? -1 : r.i(1 << 25)});
    const bool ok = now(s, seat);
    const double ms = worst();
    if (!ok) {
      refused++;
      continue;
    }
    did[kind]++, all[kind] += ms, most[kind] = std::max(most[kind], ms);
    if (kind != 2) continue;
    const MapHouse &q = m().house.back();
    const vec2 f = Shaping::front(q);
    bool walk = false;
    const vec2 a{q.corner[0].x, q.corner[0].z}, b{q.corner[1].x, q.corner[1].z}, u = norm(b - a), out{-u.y, u.x};
    for (float d = 0; d < 9; d += .5f) walk |= m().cover(f.x + out.x * d, f.y + out.y * d) == MC_WALK;
    check(q.made && walk && fabsf(q.y - m().land(f.x, f.y)) < .01f, "a new house has its door on a footway");
  }
  mapRoom.told = nullptr;
  printf("%d houses changed, %d put down, %d taken back or done again, %d refused\n", did[0] + did[1], did[2], did[3] + did[4], refused);
  auto times = [&](const char *what, int a, int b) { printf("  %s: %.1f ms on average, %.1f at most\n", what, (all[a] + all[b]) / std::max(1, did[a] + did[b]), std::max(most[a], most[b])); };
  times("a change", 0, 1), times("taken back or done again", 3, 4);
  printf("  a new house: %.1f ms on average, %.1f at most\n", all[2] / std::max(1, did[2]), most[2]);
  check(did[0] + did[1] > 40 && did[2] > 15 && did[3] + did[4] > 15, "all of it happens");
  file();
  repeat(start);
  mapRoom.replace(start), mapRoom.forget();
  check(MapRoom::sum() == sum0, "and it is as it was");
}
void homeLooks() {
  // One that a converted map has cut into parts, and one alone.
  int many = -1, one = -1;
  for (const MapHouse &h : m().house) {
    const size_t n = Homes::plan(m(), h.id, {}).size();
    if (h.h > 12 && h.h < 30 && n > 1 && n < 9 && many < 0) many = h.id;
    if (h.h > 12 && h.h < 30 && n == 1 && !HomeTool::glassy(h) && one < 0) one = h.id;
  }
  check(many >= 0 && one >= 0, "there are both");
  const Homes::Change was = Homes::plan(m(), many, {});
  check(now(MapStep::home(many + 1, {0, 0}, {0, 0}, look(houseOf(many).h + 7, 60, 2, 0x336699 | (int)MapHouse::PAINTED))), "all parts of a building change: " + why);
  for (const auto &q : was) {
    const MapHouse &h = houseOf(q.first.id);
    check(fabsf(h.h - q.first.h - 7) < .11f && h.glass == 60 && h.tint == 2, "together, and by the same height");
  }
  check(now(undo), "and back: " + why);
  for (const auto &q : was) check(houseOf(q.first.id).alike(q.first), "every part is as it was");
  const MapHouse h = houseOf(one);
  const CityPlan::Lot l0 = CityPlan::melLot(h);
  check(now(MapStep::home(one + 1, {0, 0}, {0, 0}, {0, -1, -1, 0x3a5a78 | (int)MapHouse::PAINTED})), "it is painted: " + why);
  const CityPlan::Lot l1 = CityPlan::melLot(houseOf(one));
  check(l1.wall == 0x3a5a78 && l1.H == l0.H && l1.use == l0.use, fmt("in exactly that colour, and is the same house otherwise: %06x", l1.wall));
  check(now(MapStep::home(one + 1, {0, 0}, {0, 0}, {0, Homes::GLASS, 5, -1})) && CityPlan::melLot(houseOf(one)).use == CityPlan::US_SLAB && CityPlan::melLot(houseOf(one)).style == 5, "walls of blue glass: " + why);
  check(now(undo) && now(undo) && houseOf(one).alike(h), "and as it was");
  // Whoever stands on a roof goes up with it.
  bool stood = false;
  for (size_t n = 0; n < m().house.size() && !stood; n += 7) {
    const MapHouse q = m().house[n];
    vec2 mid{0, 0};
    for (const MapCorner &c : q.corner) mid = mid + vec2{c.x, c.z} * (1.f / (int)q.corner.size());
    const float top = q.y + CityPlan::melLot(q).H;
    if (q.h < 9 || q.h > 25 || HomeTool::glassy(q) || !Shaping::inside(q, mid) || Homes::plan(m(), q.id, {}).size() > 1) continue;
    wait({mid.x, top, mid.y});
    if (fabsf(W.ground(mid.x, mid.y, top + 1).y - top) > .3f) continue;  // something else stands on it, or it slopes
    const vec3 back = gSeat->hero.p;
    stand({mid.x, top, mid.y});
    check(now(MapStep::home(q.id + 1, {0, 0}, {0, 0}, look(q.h + 7))), "it becomes higher under his feet: " + why);
    const float now_ = q.y + CityPlan::melLot(houseOf(q.id)).H;
    check(now_ > top + 4 && fabsf(gSeat->hero.p.y - now_) < .01f, "and he stays on it");
    wait(gSeat->hero.p);
    check(fabsf(gSeat->hero.p.y - now_) < .3f, fmt("also a moment later: the roof is at %.1f, he is at %.1f", now_, gSeat->hero.p.y));
    check(now(undo), "back: " + why);
    wait(gSeat->hero.p);
    check(fabsf(gSeat->hero.p.y - top) < .3f, fmt("and down again: %.1f, he is at %.1f", top, gSeat->hero.p.y));
    stand(back);
    stood = true;
  }
  check(stood, "there is a flat roof to stand on");
  // Two people: the looks of houses and everything else can be taken back one by one.
  check(now(MapStep::home(one + 1, {0, 0}, {0, 0}, look(h.h + 5)), 0), "one makes it higher: " + why);
  vec3 at;
  check(beside(9, 12, at) && now(MapStep::home(0, {at.x, at.z}, {9, 12}, look(12, 9, 0, 0xb87a5c)), 0), "and puts one down: " + why);
  const int fresh = m().house.back().id;
  check(now(MapStep::home(one + 1, {0, 0}, {0, 0}, look(h.h + 9)), 1), "the other one goes on with the first: " + why);
  check(now(undo, 0) && CellMap::find(m().house, fresh) < 0 && houseOf(one).h > h.h + 8, "the new one goes, and the other keeps its new height: " + why);
  check(!now(undo, 0), "what somebody has changed since does not go back: " + why);
  check(now(undo, 1) && fabsf(houseOf(one).h - h.h - 5) < .11f, "but his own does: " + why);
  mapRoom.replace(m()), mapRoom.forget();
  now(MapStep::home(one + 1, {0, 0}, {0, 0}, look(h.h)));
  mapRoom.forget();
}
void homeRubbish() {
  const uint32_t sum0 = MapRoom::sum();
  vec3 at;
  check(beside(9, 12, at), "there is a place");
  const int id = m().house[20].id;
  const Homes::Look good = look(12, 9, 0, 0xb87a5c);
  auto bad = [&](const char *what, MapStep s) { check(!now(s) && !why.empty() && MapRoom::sum() == sum0, std::string("refused: ") + what); };
  auto put = [&](vec2 p, vec2 size, Homes::Look l) { return MapStep::home(0, p, size, l); };
  const vec2 p{at.x, at.z};
  bad("nowhere", put({NAN, 0}, {9, 12}, good));
  bad("far from any street", put({(float)m().X0 + 3, (float)m().Z0 + 3}, {9, 12}, good));
  bad("too wide", put(p, {600, 12}, good));
  bad("no width", put(p, {0, 12}, good));
  bad("a width that is no number", put(p, {NAN, 12}, good));
  bad("no height", put(p, {9, 12}, {0, 9, 0, 0}));
  bad("no colour", put(p, {9, 12}, {120, 9, 0, -1}));
  bad("too high", put(p, {9, 12}, look(390, 9, 0, 0)));
  bad("too much glass", put(p, {9, 12}, look(12, 120, 0, 0)));
  bad("glass of no kind", put(p, {9, 12}, look(12, 9, 6, 0)));
  bad("a colour that is none", put(p, {9, 12}, look(12, 9, 0, 1 << 26)));
  MapStep s = put(p, {9, 12}, good);
  s.p.pop_back(), bad("without a size", s);
  bad("no change", MapStep::home(id + 1, p, {0, 0}, {}));
  bad("the same colour", MapStep::home(id + 1, p, {0, 0}, {0, -1, -1, (int)m().house[20].wall}));
  bad("too low", MapStep::home(id + 1, p, {0, 0}, look(1)));
  bad("a house that is not there", MapStep::home(999999, p, {0, 0}, good));
  const MapHouse &q = m().house[20];
  bad("inside another house", put({(q.corner[0].x + q.corner[2].x) * .5f, (q.corner[0].z + q.corner[2].z) * .5f}, {60, 60}, good));
  const vec3 back = gSeat->hero.p;
  MapHouse h{};
  const char *no = nullptr;
  check(Homes::fresh(m(), p, 9, 12, good, h, no), "it could stand there");
  gSeat->hero.p = {(h.corner[0].x + h.corner[2].x) * .5f, h.y, (h.corner[0].z + h.corner[2].z) * .5f};
  bad("on somebody", put(p, {9, 12}, good));
  gSeat->hero.p = back;
}
void homeKeys_() {
  auto stroke = [&](int code) { check(EditTest::stroke(code), "the key is for the editor"), T.frames(1); };
  if (game.mode != Game::EDIT) T.swap();
  ware(Editor::BLOCKS, "House, old town");
  const uint32_t sum0 = MapRoom::sum();
  HomeTool &k = editor.home;
  // One that can be seen from the street before it.
  int id = -1;
  vec3 at, from;
  for (size_t n = 0; n < m().house.size() && id < 0; n++) {
    const MapHouse &h = m().house[n];
    if (h.h < 12 || h.h > 20 || HomeTool::glassy(h) || Homes::plan(m(), h.id, {}).size() > 1 || h.corner[0].face == CityPlan::FC_INNER) continue;
    const vec2 a{h.corner[0].x, h.corner[0].z}, b{h.corner[1].x, h.corner[1].z}, u = norm(b - a), out{-u.y, u.x}, c = (a + b) * .5f;
    if (len(b - a) < 8 || len(b - a) > 25 || (h.corner[0].face != CityPlan::FC_STREET && h.corner[0].face != CityPlan::FC_AVENUE)) continue;
    bool ok = true;
    for (float d = 1; d < 13 && ok; d += 1) ok = Shaping(const_cast<CellMap &>(m())).bare(m().cx(c.x + out.x * d), m().cz(c.y + out.y * d));
    if (!ok) continue;
    at = {c.x, h.y + 6, c.y}, from = vec3{out.x, 0, out.y} * 14.f + vec3{u.x, 0, u.y} * 5.f + vec3{0, 6, 0};
    wait(at);
    T.aim(at, from);
    if (editor.map.over.kind == Structure::HOUSE && editor.map.over.house == h.id) id = h.id;
  }
  check(id >= 0, "a house can be pointed to");
  if (id < 0) return;
  const MapHouse h = houseOf(id);
  T.look("home-1-before");
  T.tap(K_FIRE);
  check(k.chosen() && k.id == id, "a click chooses it: " + editor.say);
  const int floors = HomeTool::lot(h).floors;
  for (int i = 0; i < 3; i++) T.tap(K_HARD);
  check(k.main() && HomeTool::lot(*k.main()).floors == floors + 3, fmt("I three times: %d floors, it had %d", k.main() ? HomeTool::lot(*k.main()).floors : -1, floors));
  for (int i = 0; i < 3; i++) T.tap(K_SHOVE);
  T.look("home-2-in-hand");
  check(MapRoom::sum() == sum0, "nothing has changed yet");
  T.tap(K_FIRE), settle(), wait(at);
  check(!k.chosen() && CityPlan::melLot(houseOf(id)).floors == floors + 3 && (houseOf(id).wall & MapHouse::PAINTED), "a click builds it: " + editor.say);
  T.look("home-3-higher");
  T.aim(at, from), T.tap(K_FIRE);
  for (int i = 0; i < 6; i++) stroke(30);
  T.look("home-4-glass-in-hand");
  T.tap(K_FIRE), settle(), wait(at);
  check(HomeTool::glassy(houseOf(id)) && houseOf(id).tint == 5, "walls of glass: " + editor.say);
  T.look("home-5-glass");
  T.aim(at, from), T.tap(K_FIRE), T.tap(K_HARD), T.tap(K_AIM);
  check(!k.chosen() && editor.group == Editor::BLOCKS, "RMB leaves it as it was");
  T.tap(K_T), settle(), T.tap(K_T), settle();
  check(MapRoom::sum() == sum0 && houseOf(id).alike(h), "T brings the old one back: " + editor.say);
  // A new one.
  vec3 p;
  for (int n = 0; n < 60; n++) {
    check(beside(k.wide, k.deep, p), "there is room for a house");
    const Homes::Place q = Homes::place(m(), {p.x, p.z}, k.wide, k.deep);
    from = vec3{-q.back.x, 0, -q.back.y} * 12.f + vec3{0, 11, 0};
    wait(p);
    T.aim(p, from);
    if (editor.hit && !editor.map.over.kind && !k.no && len(editor.at - p) < 2 && !k.parts.empty()) break;
  }
  const size_t had = m().house.size();
  T.look("home-6-new-in-hand");
  T.tap(K_FIRE), settle(), wait(p);
  check(m().house.size() == had + 1, "a click puts it down: " + editor.say);
  if (m().house.size() == had + 1) {  // at its front, half way up: it can stand well behind p, on a quay above the street
    const MapHouse &q = m().house.back();
    const vec2 a{q.corner[0].x, q.corner[0].z}, b{q.corner[1].x, q.corner[1].z}, d{q.corner[2].x, q.corner[2].z}, out = norm(b - d);
    const vec2 mid = (a + b) * .5f;
    T.aim({mid.x, q.y + q.h * .5f, mid.y}, {out.x * 12, 9, out.y * 12});
  }
  T.look("home-7-new");
  const int mine = m().house.back().id;
  check(m().house.size() == had + 1 && editor.map.over.kind == Structure::HOUSE && editor.map.over.house == mine, "the cross points to it");
  T.tap(K_ENTER);
  check(k.fresh.high == (int)lroundf(m().house.back().h * 10), "F takes its look");
  tabKey(true), T.frames(2), T.photo("home-8-catalogue"), tabKey(false), T.frames(1);
  T.tap(K_X), settle(), wait(p);
  check(m().house.size() == had, "X takes it away: " + editor.say);
  T.tap(K_T), settle();
  check(m().house.size() == had + 1 && m().house.back().id == mine, "T brings it back: " + editor.say);
  T.tap(K_T), settle();
  check(m().house.size() == had, "and once more: it has never been there: " + editor.say);
  T.tap(K_AIM);
}
static void homes(int seed) {
  TouchTest B(seed);
  if (!B.begin(seed, "HOMES")) return;
  B.homeRules();
  B.homeLooks();
  B.homeRubbish();
  B.homeKeys_();
  B.end();
}
