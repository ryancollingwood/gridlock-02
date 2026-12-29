// Part of TouchTest: streets and decks that came with the map.
static const MapRoad &roadOf(int id) { return m().road[(size_t)CellMap::find(m().road, id)]; }
static vec3 middleOf(const MapRoad &q, vec3 *dir = nullptr) {
  float s = Shaping::length(q.p) * .5f;
  size_t k = 1;
  while (k + 1 < q.p.size() && s > len(flat(q.p[k] - q.p[k - 1]))) s -= len(flat(q.p[k] - q.p[k - 1])), k++;
  const vec3 e = q.p[k] - q.p[k - 1];
  if (dir) *dir = norm(flat(e));
  return q.p[k - 1] + e * (s / std::max(.01f, len(flat(e))));
}
static bool bridged(const MapRoad &q) {
  return std::any_of(q.p.begin(), q.p.end(), [](vec3 p) { return fabsf(m().deck(p.x, p.z) - p.y) < 1.5f && p.y - m().land(p.x, p.z) > 3; });
}
// The network that traffic, trams and people use, as text.
static std::string network() {
  std::string o;
  auto put = [&](vec3 p) { o += fmt("%.2f %.2f %.2f ", p.x, p.y, p.z); };
  for (const Lane &l : gMap.lane) {
    o += fmt("L%d %d %d %d ", l.road, l.n0, l.n1, l.phase);
    for (vec3 p : l.p) put(p);
  }
  for (const Junction &j : gMap.node) put(j.p), o += fmt("%d ", (int)j.signal);
  for (const TramLine &t : tramLines())
    for (const TramRun &q : t.run) {
      o += "T ";
      for (vec3 p : q.p) p.y = 0, put(p);
    }
  return o;
}
struct Drive {
  int seen = 0, moving = 0, parked = 0;  // over all looks
  int air = 0;                           // of those, not on the ground at all
  float gap = 0, fast = 0, trams = 0;    // how far the others were from the ground at most; metres that the trams went
};
Drive watch(int id, float seconds) {
  Drive o;
  const vec3 p = middleOf(roadOf(id));
  vec3 e;
  middleOf(roadOf(id), &e);
  const vec3 beside = p + vec3{-e.z, 0, e.x} * (roadOf(id).hw + 2);
  mapRoom.relay();  // so that before and after begin alike
  wait(p);
  stand({beside.x, m().level(beside.x, beside.z, p.y), beside.z});
  for (float t = 0; t < seconds; t += .5f) {
    std::vector<vec3> tram;
    for (auto &q : trams.t) tram.push_back(q.p);
    T.frames(30);
    for (size_t i = 0; i < tram.size() && i < trams.t.size(); i++) o.trams += len(trams.t[i].p - tram[i]);
    if (t < 5) continue;
    for (int k = 0; k < VEH_MAX; k++) {
      const Vehicle &c = cars.v[k];
      if (!c.on || c.lane < 0 || k == gSeat->hero.veh) continue;
      const Shaping::On q = Shaping(const_cast<CellMap &>(m())).nearest({c.p.x, c.p.z}, 9);
      if (q.road < 0 || m().road[(size_t)q.road].id != id || fabsf(q.p.y - c.p.y) > 4) continue;
      const float v = fabsf(c.speed());
      float g = fabsf(c.p.y - m().level(c.p.x, c.p.z, c.p.y));
      // Between the last cell of a deck and the bank the city has a gap of half a metre, which wheels go over: a hole is what is wider than that.
      for (vec3 e : {vec3{.6f, 0, 0}, vec3{-.6f, 0, 0}, vec3{0, 0, .6f}, vec3{0, 0, -.6f}})
        if (g > .2f) g = std::min(g, fabsf(c.p.y - m().level(c.p.x + e.x, c.p.z + e.z, c.p.y)));
      o.seen++, o.moving += v > 1, o.fast = std::max(o.fast, v);
      if (g > .5f) o.air++;
      else o.gap = std::max(o.gap, g);
    }
  }
  for (const auto &q : traffic.spot) o.parked += len(flat(q.p - p)) < 60;
  return o;
}
// St Kilda Road and Alexandra Avenue cross without a junction, one over the other, and lamps stand on their footways. A street can lead into them all the same.
void joined() {
  if (game.mode != Game::PLAY) T.swap();
  const std::vector<uint8_t> cells = m().pack();
  const size_t roads = m().road.size();
  int steps = 1;
  const std::vector<vec2> way = {{0, 800}, {60, 801}, {60, 852}, {0, 852}};
  for (size_t n = 1; n < way.size(); n++) {
    const vec2 e = way[n] - way[n - 1];
    Blocks::Region q;
    q.at = (way[n] + way[n - 1]) * .5f, q.half = {len(e) * .5f + 7, 7}, q.yaw = atan2f(e.y, e.x), q.hi = CellMap::HIGHEST;
    steps += now(MapStep::cut(q));
  }
  MapStep s;
  s.what = MapStep::ROAD, s.type = 0, s.p = way;
  check(now(s), "a street leads into one that came with the map, and that has always crossed another: " + why);
  check(m().road.size() == roads + 3, "which is in three parts now");
  for (; steps > 0; steps--) check(now(undo), "it is taken back: " + why);
  check(m().pack() == cells && m().road.size() == roads, "and nothing is left of it");
}
static MapStep adopt(int id) {
  MapStep s;
  s.what = MapStep::ADOPT, s.id = id;
  return s;
}
void streetTraffic() {
  if (game.mode != Game::PLAY) T.swap();
  const std::string net0 = network();
  int plain = -1, tram = -1, bridge = -1;
  for (const MapRoad &q : m().road) {
    if (q.kind == 2 || Shaping::length(q.p) < 90) continue;
    if (bridged(q)) bridge = bridge < 0 || (q.tram && !roadOf(bridge).tram) ? q.id : bridge;
    else if (q.tram) tram = tram < 0 ? q.id : tram;
    else if (q.hw > 5) plain = plain < 0 ? q.id : plain;
  }
  check(plain >= 0 && tram >= 0 && bridge >= 0, "there is a street, one with trams, and a bridge");
  for (int id : {plain, tram, bridge}) {
    if (id < 0) continue;
    const MapRoad q = roadOf(id);
    const uint32_t sum0 = MapRoom::sum();
    printf("%s: %.0f m, %.1f wide to each side%s\n", q.name, Shaping::length(q.p), q.hw, q.tram ? ", trams" : "");
    auto say = [](const char *w, const Drive &d) {
      printf("  %s: %d cars seen, %d moving, up to %.1f m/s, wheels up to %.2f m off the ground, %d not on it, %d places to park, trams went %.0f m\n", w, d.seen, d.moving, d.fast, d.gap, d.air, d.parked, d.trams);
    };
    vec3 d;
    const vec3 p = middleOf(q, &d);
    auto look_ = [&](const char *w) {
      T.swap(), wait(p);
      T.aim(p, d * -24.f + vec3{0, 13, 0} + vec3{-d.z, 0, d.x} * 6.f), T.look(fmt("street-%s-%s", q.tram ? id == bridge ? "bridge" : "trams" : "plain", w).c_str());
      const vec3 end = q.p[0];
      wait(end);
      T.aim(end, d * 20.f + vec3{0, 16, 0}), T.look(fmt("street-%s-%s-end", q.tram ? id == bridge ? "bridge" : "trams" : "plain", w).c_str());
      T.swap();
    };
    look_("before");
    const Drive a = watch(id, 30);
    say("before", a);
    check(now(adopt(id)), "it can be taken over: " + why);
    check(network() == net0, "lanes, junctions, signals and tracks are as they were");
    check(roadOf(id).made && roadOf(id).tram == q.tram && !strcmp(roadOf(id).name, q.name), "it keeps its name and its trams");
    float off = 0;
    for (size_t k = 1; k + 1 < q.p.size(); k++) off = std::max(off, fabsf(m().level(q.p[k].x, q.p[k].z, q.p[k].y) - q.p[k].y));
    check(off < .35f, fmt("the ground is as high as the street: %.2f m off", off));
    look_("taken");
    const Drive b = watch(id, 30);
    say("after", b);
    check(b.moving * 3 > a.moving && b.fast > a.fast * .6f && b.gap < .3f && !b.air, "traffic drives over it as before");
    check(!q.tram || b.trams * 3 > a.trams, "trams go on");
    check(!now(adopt(id)), "not twice");
    const uint32_t sum1 = MapRoom::sum();
    check(now(undo) && MapRoom::sum() == sum0 && now(redo) && MapRoom::sum() == sum1, "it can be taken back and done again: " + why);
  }
  // It is like one that was drawn: the ground beside it follows, and it leaves nothing but ground behind.
  const MapRoad q = roadOf(plain);
  vec3 d;
  const vec3 p = middleOf(q, &d);
  const float y = m().level(p.x, p.z, p.y);
  MapStep s;
  Stroke k;
  k.tool = Stroke::RAISE, k.p = k.q = p, k.R = 14, k.amount = -2, s.what = MapStep::STROKES, s.id = 77, s.dab = {k};
  check(now(s) && fabsf(m().level(p.x, p.z, p.y) - y) < .01f, "the ground below it can be dug away, and it stays where it is: " + why);
  check(Shaping(const_cast<CellMap &>(m())).ground(p.x, p.z) < y - 1, "below it the ground is lower");
  s = MapStep(), s.what = MapStep::RUB_ROAD, s.id = plain;
  if (now(s)) check(m().land(p.x, p.z) < y - 1, "which shows when it goes"), check(now(undo), "and it comes back: " + why);
  else check(false, "it can be taken away: " + why);
  check(now(undo), "and the ground: " + why);
}
void everyStreet() {
  const CellMap start = m();
  const std::string net0 = network();
  record(), worst();
  int ok = 0;
  std::vector<int> all;
  for (const MapRoad &q : m().road)
    if (!q.made) all.push_back(q.id);
  double sum = 0, most = 0;
  for (int id : all) {
    now(adopt(id), r.i(2)) ? ok++ : printf("%s\n", why.c_str());
    const double ms = worst();
    sum += ms, most = std::max(most, ms);
  }
  printf("%d of %d others taken over, %.1f ms on average, %.1f at most\n", ok, (int)all.size(), sum / std::max(1, ok), most);
  check(ok == (int)all.size() && network() == net0, "every street can be taken over, and the network is still as it was");
  file();
  repeat(start);
  mapRoom.replace(start), mapRoom.forget();
}
// ---- decks ----
static std::string deckText() {
  std::string o;
  for (int j = 0; j < m().GZ; j++)
    for (int i = 0; i < m().GX; i++)
      if (m().deckAt(i, j)) o += fmt("%d %d %d %d,", i, j, (int)lroundf(m().deckY(i, j) * 32), m().deckCover(i, j));
  return o;
}
bool atDeck(vec3 &p) {  // a cell of a deck
  for (int n = 0; n < 100000 && m().bw; n++)
    if (const int i = m().bx + r.i(m().bw), j = m().bz + r.i(m().bh); m().deckAt(i, j)) return p = {m().X0 + i + .5f, m().deckY(i, j), m().Z0 + j + .5f}, true;
  return false;
}
void deckRules() {
  const CellMap start = m();
  const std::string d0 = deckText();
  record(), worst();
  int did[3] = {}, refused = 0, pull = 100;
  double all = 0, most = 0;
  for (int n = 0; n < 220; n++) {
    vec3 p;
    if (!atDeck(p)) break;
    const vec2 a{p.x + r.r(-9, 9), p.z + r.r(-9, 9)}, b = a + vec2{r.r(-8, 8), r.r(-8, 8)};
    const int kind = r.i(5);
    pull += r.chance(.6f);
    const MapStep s = kind == 4 ? r.chance(.7f) ? undo : redo : MapStep::deck(a, b, r.r(1, 5), kind == 3 ? p.y : p.y + r.r(-2, 3), kind == 3, pull);
    const std::string net_ = n % 40 ? "" : network();
    const bool ok = now(s, r.i(2));
    const double ms = worst();
    if (!ok) {
      refused++;
      continue;
    }
    check(net_.empty() || network() == net_, "decks leave the network alone");
    did[kind == 4 ? 2 : kind == 3]++, all += ms, most = std::max(most, ms);
  }
  mapRoom.told = nullptr;
  printf("%d decks laid, %d taken away, %d taken back or done again, %d refused; a step takes %.1f ms on average, %.1f at most\n", did[0], did[1], did[2], refused, all / std::max(1, did[0] + did[1] + did[2]), most);
  check(did[0] > 40 && did[1] > 10 && did[2] > 10, "all of it happens");
  for (const MapRoad &q : m().road)
    for (const vec3 &p : q.p) {
      const MapRoad &w = start.road[(size_t)CellMap::find(start.road, q.id)];
      if (&p == &q.p[0]) check(w.p.size() == q.p.size(), "the streets are the same");
      if (fabsf(start.level(p.x, p.z, p.y) - p.y) < .3f) check(fabsf(m().level(p.x, p.z, p.y) - p.y) < .35f, "no street has lost the deck it runs on");
    }
  file();
  repeat(start);
  mapRoom.replace(start), mapRoom.forget();
  check(deckText() == d0, "and they are as they were");
}
// Whether a deck there would be a bridge: the land lies well below it, and no wall or lintel stands in the way.
static bool airy(vec3 p) {
  for (int k = 0; k < 9; k++) {
    const int i = m().cx(p.x) + k % 3 - 1, j = m().cz(p.z) + k / 3 - 1;
    if (!m().on(i, j)) return false;
    const size_t c = (size_t)j * m().GX + i;
    if (p.y - m().y[c] < 4) return false;
    for (uint32_t r = m().stand.first[c]; r < m().stand.first[c + 1]; r++)
      if (m().Y0 + m().stand.run[r].b * .5f > p.y - 2 && m().Y0 + m().stand.run[r].a * .5f < p.y + 4) return false;
  }
  return true;
}
// A place beside a deck, where one more of that height can be laid, and the deck itself.
bool besideDeck(vec3 &p, vec3 *out = nullptr) {  // out: there is room for 8 m more that way
  for (int n = 0; n < 3000; n++) {
    vec3 q;
    if (!atDeck(q) || q.y - m().land(q.x, q.z) < 4) continue;
    const float a = r.r(0, TAU);
    for (float d = 1; d < 14; d += 1) {
      const vec3 k = q + yawDir(a) * d;
      if (m().deckAt(m().cx(k.x), m().cz(k.z))) continue;
      if (!airy(k)) break;
      const vec3 e = k + yawDir(a) * (out ? 8.f : 0.f);
      if (Decks::plan(m(), {k.x, k.z}, {e.x, e.z}, 3, q.y, false).cells.size() > (out ? 68 : 22)) return (out ? *out = yawDir(a) : p), p = {k.x, q.y, k.z}, true;
      break;
    }
  }
  return false;
}
void deckFeet() {
  const std::string d0 = deckText();
  vec3 p;
  check(besideDeck(p), "there is room beside a bridge");
  const vec2 at{p.x, p.z};
  check(now(MapStep::deck(at, at, 3, p.y, false, 1)), "a deck is laid: " + why);
  wait(p), stand(p), T.frames(60);
  check(fabsf(gSeat->hero.p.y - m().level(p.x, p.z, p.y)) < .1f && fabsf(gSeat->hero.p.y - p.y) < .3f, fmt("he stands on it: %.2f, it is at %.2f", gSeat->hero.p.y, p.y));
  check(now(MapStep::deck(at, at, 3, p.y + 1, false, 2)), "it is raised under his feet: " + why);
  wait(p), T.frames(60);
  check(fabsf(gSeat->hero.p.y - p.y - 1) < .3f, fmt("and he with it: %.2f, it is at %.2f", gSeat->hero.p.y, p.y + 1));
  check(now(undo), "and lowered: " + why);
  wait(p), T.frames(60);
  check(fabsf(gSeat->hero.p.y - p.y) < .3f, fmt("he still stands on it: %.2f, it is at %.2f", gSeat->hero.p.y, p.y));
  // It is there for wheels, too.
  const int car = cars.spawn(VK_SEDAN, p + vec3{0, .6f, 0}, 0, VM_SIM);
  stand(p + vec3{0, 0, 2.2f});
  T.frames(120);
  check(car >= 0 && fabsf(cars.v[car].p.y - p.y) < 1, fmt("a car stands on it: %.2f, it is at %.2f", car >= 0 ? cars.v[car].p.y : -1, p.y));
  if (car >= 0) cars.remove(car);
  // Two people.
  const Decks::Change edge = *mapRoom.done[0].back().deck;
  check(now(MapStep::deck(at, at, 1.5f, p.y + .5f, false, 3), 1), "somebody else changes the middle of it: " + why);
  check(now(undo, 0), "the first one takes his back: " + why);
  check(m().deckAt(m().cx(p.x), m().cz(p.z)) && std::any_of(edge.begin(), edge.end(), [](const Decks::Cell &q) { return !q.o0 && !m().deckAt(q.i, q.j); }), "which leaves the part that the other has changed");
  check(now(undo, 1) && now(MapStep::deck(at, at, 4, p.y, true, 4)) && !m().deckAt(m().cx(p.x), m().cz(p.z)), "it can be taken away: " + why);
  mapRoom.forget();
}
void streetRubbish() {
  vec3 p;
  check(besideDeck(p), "there is room beside a bridge");
  const uint32_t sum0 = MapRoom::sum();
  const vec2 at{p.x, p.z};
  auto bad = [&](const char *what, const MapStep &s) { check(!now(s) && !why.empty() && MapRoom::sum() == sum0, std::string("refused: ") + what); };
  bad("a street that is not there", adopt(99999)), bad("one below nothing", adopt(-3));
  bad("a deck nowhere", MapStep::deck({NAN, 0}, at, 3, p.y, false, 1)), bad("too wide", MapStep::deck(at, at, 50, p.y, false, 1));
  bad("no width", MapStep::deck(at, at, NAN, p.y, false, 1)), bad("no height", MapStep::deck(at, at, 3, NAN, false, 1));
  bad("in the sky", MapStep::deck(at, at, 3, 900, false, 1)), bad("far below", MapStep::deck(at, at, 3, CellMap::LOW + 2, false, 1));
  bad("too long", MapStep::deck(at, at + vec2{100, 0}, 3, p.y, false, 1));
  MapStep s = MapStep::deck(at, at, 3, p.y, false, 1);
  s.type = 7, bad("neither one nor the other", s);
  s.type = 0, s.p.pop_back(), bad("without a height", s);
  for (const MapRoad &q : m().road)
    if (!bridged(q)) {
      const vec3 k = middleOf(q);
      bad("nothing to take away", MapStep::deck({k.x, k.z}, {k.x, k.z}, 1, k.y, true, 1));
      bad("too low over a street", MapStep::deck({k.x, k.z}, {k.x, k.z}, 1.5f, k.y + 3, false, 1));
      break;
    }
  const vec3 was = gSeat->hero.p;
  stand({p.x, m().land(p.x, p.z), p.z});
  gSeat->hero.p.y = p.y - 1.2f;
  bad("through somebody", MapStep::deck(at, at, 3, p.y, false, 1));
  stand(was);
}
void streetKeys() {
  if (game.mode != Game::EDIT) T.swap();
  // A street under the cross.
  int id = -1;
  vec3 d, p;
  for (const MapRoad &q : m().road)
    if (!q.made && !bridged(q) && q.hw > 5 && Shaping::length(q.p) > 90) {
      id = q.id, p = middleOf(q, &d);
      break;
    }
  check(id >= 0, "a street is left");
  if (id < 0) return;
  ware(Editor::ROADS, ROAD_TYPES[1].name);
  wait(p);
  T.aim(p, d * -16.f + vec3{0, 16, 0});
  T.look("keys-1-street");
  const uint32_t sum0 = MapRoom::sum();
  T.tap(K_ENTER), settle(), wait(p);
  check(roadOf(id).made, "F takes it over: " + editor.say);
  T.aim(p, d * -16.f + vec3{0, 16, 0}), T.look("keys-2-taken");
  T.tap(K_T), settle();
  check(!roadOf(id).made && MapRoom::sum() == sum0, "T gives it back: " + editor.say);
  // A deck beside a bridge.
  DeckTool &k = editor.deck;
  ware(Editor::ROADS, "Bridge deck");
  const std::string d0 = deckText();
  vec3 e;
  check(besideDeck(p, &e), "there is room beside a bridge");
  wait(p);
  const vec3 from = vec3{-e.z, 0, e.x} * 14.f + vec3{0, 14, 0} - e * 2.f;
  editor.map.locked = false;
  T.aim(p, from);
  editor.map.lock = p.y, editor.map.locked = true, T.frames(2);
  check(k.there && len(k.at - p) < .5f, "the cross is in the plane of the locked height");
  T.look("keys-3-deck");
  gSeat->in.hit[K_FIRE] = gSeat->in.down[K_FIRE] = true;
  T.frames(10);
  for (float d = 1; d <= 8; d++) T.aim(p + e * d, from), T.frames(6);
  gSeat->in.down[K_FIRE] = false;
  T.frames(2), settle(), wait(p);
  check(m().deckAt(m().cx(p.x), m().cz(p.z)), "the button lays a deck: " + editor.say);
  check(editor.say.find("like that already") == std::string::npos || editor.sayT <= 0, "without a word about cells that are laid already");
  check(m().deckAt(m().cx(p.x + e.x * 8), m().cz(p.z + e.z * 8)), "as far as he has pulled it");
  T.look("keys-4-laid");
  const float h = editor.map.lock;
  T.tap(K_HORN);
  check(editor.map.lock > h, "H lifts the height");
  const float R = k.R;
  T.hold(K_IMP, 10);
  check(k.R > R, "O makes it larger");
  tabKey(true), T.frames(2), T.photo("keys-5-catalogue"), tabKey(false), T.frames(1);
  T.tap(K_T), settle();
  check(deckText() == d0, "T takes back all of one pull: " + editor.say);
  T.tap(K_RESET), settle();
  check(deckText() != d0, "R does it again: " + editor.say);
  T.aim(p, from), editor.map.lock = p.y, T.frames(1);
  T.hold(K_X, 20), T.frames(2), settle();
  check(!m().deckAt(m().cx(p.x), m().cz(p.z)), "X takes it away: " + editor.say);
  T.tap(K_OLLIE);
  check(!editor.map.locked, "SPACE lets go of the height");
  T.tap(K_AIM);
}
static void streets(int seed) {
  TouchTest B(seed);
  if (!B.begin(seed, "STREETS")) return;
  B.joined(), B.streetTraffic();
  B.everyStreet();
  B.deckRules();
  B.deckFeet();
  B.streetRubbish();
  B.streetKeys();
  B.end();
}
