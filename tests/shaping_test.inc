// ---- shaping a map: the land, roads and blocks alone, without the game ----
struct ShapingTest {
  static int buried(const CellMap &m) {  // cells of a bridge that lie below the land
    int n = 0;
    for (int j = m.bz; j < m.bz + m.bh; j++)
      for (int i = m.bx; i < m.bx + m.bw; i++) n += m.deckAt(i, j) && m.deckY(i, j) < m.y[(size_t)j * m.GX + i] - .1f;
    return n;
  }
  static bool same(const CellMap &a, const CellMap &b, std::string &why) {
    if (a.y != b.y) return why = "the land", false;
    if (a.flag != b.flag) return why = "its cover", false;
    for (int j = 0; j < a.GZ; j++)
      for (int i = 0; i < a.GX; i++)
        if (a.deckAt(i, j) != b.deckAt(i, j) || (a.deckAt(i, j) && (a.deckY(i, j) != b.deckY(i, j) || a.deckCover(i, j) != b.deckCover(i, j))))
          return why = "a bridge", false;
    return true;
  }
  static Stroke anyStroke(Rng &r, const CellMap &m) {
    Stroke s;
    s.tool = r.i(Stroke::BLEND);
    s.R = r.r(2, 24);
    const float x = r.r(m.X0 + 5.f, m.X0 + m.GX - 5.f), z = r.r(m.Z0 + 5.f, m.Z0 + m.GZ - 5.f);
    s.p = {x, m.land(x, z) + (s.tool == Stroke::LEVEL ? r.r(-3, 3) : 0), z};
    s.amount = s.tool == Stroke::RAISE ? r.r(-1.5f, 1.5f) : r.r(.2f, 1);
    const float a = r.r(-PI, PI), l = r.r(5, 60);
    s.q = s.p + vec3{cosf(a) * l, r.r(-4, 4), sinf(a) * l};
    static const int C[] = {MC_GRASS, MC_DIRT, MC_WET, MC_PLAZA, MC_STONE};
    s.cover = C[r.i(5)];
    if (s.tool == Stroke::RAISE && s.R < 9) s.till = s.p.y + s.amount * 2;  // no number of its own: every scene goes on as it was
    s.walks = s.R > 16;                                                    // nor here
    return s;
  }
  static std::vector<vec2> anyLine(Rng &r, const CellMap &m) {
    std::vector<vec2> p;
    const float H = m.GX * .5f - 34;
    vec2 at{r.r(-H, H), r.r(-H, H)};
    if (r.i(3) && !m.road.empty()) {
      const auto &q = m.road[(size_t)r.i((int)m.road.size())].p;
      const vec3 c = q[(size_t)r.i((int)q.size())];
      at = {c.x, c.z};
    }
    float a = r.i(2) ? r.i(4) * PI / 2 : r.r(-PI, PI);
    p.push_back(at);
    for (int k = 1 + r.i(3); k > 0; k--) {
      const float l = r.r(35, 130);
      at = at + vec2{cosf(a) * l, sinf(a) * l};
      at = {clampf(at.x, -H, H), clampf(at.y, -H, H)};
      p.push_back(at);
      a += r.r(-1.2f, 1.2f);
    }
    return p;
  }
  // Two houses have no point in common, but for walls that touch.
  static bool apart(const MapHouse &a, const MapHouse &b) {
    for (const MapHouse *h : {&a, &b}) {
      const MapHouse &o = h == &a ? b : a;
      for (size_t i = 0; i < h->corner.size(); i++) {
        const vec2 p{h->corner[i].x, h->corner[i].z}, q{h->corner[(i + 1) % h->corner.size()].x, h->corner[(i + 1) % h->corner.size()].z}, u = norm(q - p),
                                                                                                                                           n{-u.y, u.x};
        bool out = true;
        for (const MapCorner &c : o.corner) out &= (c.x - p.x) * n.x + (c.z - p.y) * n.y > -.05f;
        if (out) return true;  // n points away from the house
      }
    }
    return false;
  }
  static void houses(const CellMap &m) {
    int bad = 0, overlap = 0, shut = 0;
    for (size_t i = 0; i < m.house.size(); i++) {
      const MapHouse &h = m.house[i];
      CellRect r;
      for (const MapCorner &c : h.corner) r.add(m.cx(c.x), m.cz(c.z));
      for (int b = r.j0; b <= r.j1; b++)
        for (int a = r.i0; a <= r.i1; a++) {
          const int c = m.coverAt(a, b);
          bad += (c == MC_ROAD || c == MC_WALK || c == MC_WET) && Shaping::inside(h, {m.X0 + a + .5f, m.Z0 + b + .5f});
        }
      const vec2 f = Shaping::front(h), out = (f - vec2{(h.corner[0].x + h.corner[1].x) / 2, (h.corner[0].z + h.corner[1].z) / 2}) * 1.f;
      bool street = false;
      for (float d = 0; d < 9; d += .5f) street |= m.cover(f.x + out.x * d, f.y + out.y * d) == MC_WALK;
      shut += !street || h.corner[0].face < CityPlan::FC_STREET;
      for (size_t k = 0; k < i; k++)
        if (fabsf(m.house[k].corner[0].x - h.corner[0].x) < 90 && fabsf(m.house[k].corner[0].z - h.corner[0].z) < 90) overlap += !apart(h, m.house[k]);
    }
    check(!bad, fmt("%d cells of a road or of water are in a house", bad));
    check(!overlap, fmt("%d houses stand in another", overlap));
    check(!shut, fmt("%d houses have no door on a street", shut));
  }
};
// Water painted from higher ground, right across a street: the water gives way, and the street does not run below it as a bridge.
static void testPond() {
  typedef ShapingTest T;
  CellMap m = freshMap(5, "TEST TOWN", 512);
  Shaping s(m);
  const MapRoad &q = m.road[0];
  Stroke k;
  k.p = (q.p[0] + q.p.back()) * .5f + vec3{0, 3, 0}, k.R = 14, k.tool = Stroke::PAINT, k.cover = MC_WET;
  check(s.stroke(k), "a pond reaches from a hill across a street");
  check(!T::buried(m), fmt("the street is not below the pond: %d cells", T::buried(m)));
}
#ifdef GRIDLOCK_CITIES
// Footways of a copied city: every tool leaves them alone unless they are unlocked, and roads and tracks even then. A puddle
// lies on all of them, and changes nothing else.
static void testFootways() {
  const CellMap city = copyOfMelbourne();
  // The middle of the brush: a footway, with a road and other land near it.
  int at = -1;
  auto count = [&](int c, int what) {
    int n = 0;
    for (int b = -5; b <= 5; b++)
      for (int a = -5; a <= 5; a++) n += city.coverAt(c % city.GX + a, c / city.GX + b) == what;
    return n;
  };
  const Shaping look(const_cast<CellMap &>(city));
  for (int c = 0; c < city.GX * city.GZ && at < 0; c++)
    if ((city.flag[c] & 15) == MC_WALK && look.bare(c % city.GX, c / city.GX) && count(c, MC_ROAD) > 9 && count(c, MC_WALK) > 20 &&
        count(c, MC_PLAZA) + count(c, MC_NONE) > 9)
      at = c;
  if (at < 0) return check(false, "there is a footway beside a road");
  for (int tool = 0; tool < Stroke::BLEND; tool++)
    for (bool walks : {false, true}) {
      CellMap m = city;
      Shaping s(m);
      Stroke q;
      const float x = look.mid(at % city.GX), z = look.mid(at / city.GX, true);
      q.tool = tool, q.p = q.q = {x, city.y[at], z}, q.R = 8, q.amount = 1, q.cover = MC_GRASS, q.walks = walks;
      if (tool == Stroke::LEVEL || tool == Stroke::RAMP) q.p.y += 2, q.q.y += 2;
      if (tool == Stroke::RAMP) q.q.x += 6;
      check(s.stroke(q), "the stroke works: " + s.why);
      int walk = 0, road = 0, wet = 0;
      for (int c = 0; c < city.GX * city.GZ; c++) {
        const int was = city.flag[c] & 15;
        wet += was == MC_ROAD && (m.flag[c] & CellMap::PUDDLE) && !(city.flag[c] & CellMap::PUDDLE);
        if (m.y[c] == city.y[c] && !((m.flag[c] ^ city.flag[c]) & ~CellMap::PUDDLE)) continue;
        walk += was == MC_WALK, road += was == MC_ROAD || was == MC_TRACK;
      }
      check(!road, fmt("tool %d changes %d cells of a road", tool, road));
      if (tool == Stroke::PUDDLE)
        check(wet > 0 && !walk, fmt("puddles lie on %d cells of a road, and %d of a footway are something else now", wet, walk));
      else
        check(walks ? walk > 0 : !walk, fmt("tool %d changes %d cells of a footway that is %s", tool, walk, walks ? "unlocked" : "locked"));
    }
  // A bit of footway that is left over in land that has been raised: the pit goes once it is unlocked.
  CellMap m = city;
  Shaping s(m);
  const float want = city.y[at] + 2;
  auto level = [&](bool walks) {
    Stroke q;
    q.tool = Stroke::LEVEL, q.p = q.q = {look.mid(at % city.GX), want, look.mid(at / city.GX, true)}, q.R = 5, q.amount = 1, q.walks = walks;
    for (int i = 0; i < 80; i++) s.stroke(q);
    return m.y[at];
  };
  check(level(false) == city.y[at], "a locked footway stays a pit");
  check(fabsf(level(true) - want) < .05f, fmt("an unlocked one is levelled: %.2f of %.2f", m.y[at], want));
}
#endif
static void testShaping(int seed) {
  typedef ShapingTest T;
  testPond();
#ifdef GRIDLOCK_CITIES
  testFootways();
#endif
  std::map<std::string, int> refused;
  int drawn = 0, asked = 0, built = 0, bridges = 0, gone = 0;
  double slow = 0, fill = 0;
  for (int n = 0; n < 50; n++) {
    Rng r((uint32_t)(seed * 1000 + n));
    CellMap m = freshMap(7 + n, "TEST TOWN", 512);
    if (!n) {
      check(m.road.size() == 12 && m.node.size() == 9, fmt("a new map has a ring and a cross: %d roads, %d junctions", (int)m.road.size(), (int)m.node.size()));
      std::string why;
      CellMap back;
      check(MapFile::read(MapFile::write(m), back, why), "a new map is a good one: " + why);
      check(back.y == m.y && back.flag == m.flag && back.road.size() == m.road.size(), "and comes back as it was");
    }
    Shaping s(m);
    const CellMap fresh = m;
    for (int k = 0; k < 40; k++) check(s.stroke(T::anyStroke(r, m)), "a stroke works: " + s.why);
    std::vector<int> mine;
    for (int k = 0; k < 14; k++) {
      const size_t was = m.road.size();
      const Shaping::Net net = s.net();
      const CellMap before = n < 8 ? m : CellMap();
      const double t = netNow();
      asked++;
      s.why.clear();
      const bool ok = s.draw(T::anyLine(r, m), r.i(ROAD_TYPE_N));
      slow = std::max(slow, netNow() - t);
      std::string what;
      if (!ok) {
        refused[s.why]++;
        check(m.road.size() == was && m.next == net.next, "a road that is refused leaves the network alone");
        if (n < 8) check(T::same(m, before, what), "and the rest: " + what);
      } else
        drawn++, mine.push_back(m.next - 1);
    }
    for (int k = 0; k < 10; k++) s.stroke(T::anyStroke(r, m));  // a road stays a road, whatever the land does
    for (const MapRoad &q : m.road)
      for (vec3 p : q.p) {
        const int c = m.deck(p.x, p.z) > -100 && fabsf(m.deck(p.x, p.z) - p.y) < 1 ? m.deckCover(m.cx(p.x), m.cz(p.z)) : m.cover(p.x, p.z);
        check(c == MC_ROAD, fmt("the middle of a road is road, not %d", c));
        check(fabsf(m.level(p.x, p.z, p.y) - p.y) < .5f, fmt("and as high as it: %.2f", m.level(p.x, p.z, p.y) - p.y));
      }
    const int under = T::buried(m);
    check(!under, fmt("the land is under a bridge, not above it: %d cells", under));
    bridges += m.bw > 0;
    CellMap whole = m;  // what was worked out piece by piece is what comes out at once
    Shaping(whole).derive({0, 0, m.GX - 1, m.GZ - 1});
    std::string what;
    check(T::same(m, whole, what), "part by part or all at once, the same: " + what);
    CellMap twin = m;
    const double t = netNow();
    for (int k = 0; k < 12; k++) {
      const vec2 p{r.r(-230, 230), r.r(-230, 230)};
      const int c = r.i(CH_N);
      const int a = s.fill(p, c, k), b = Shaping(twin).fill(p, c, k);
      built += a;
      check(a == b, "the same seed gives as many houses");
    }
    fill = std::max(fill, (netNow() - t) / 24);
    bool equal = m.house.size() == twin.house.size();
    for (size_t i = 0; i < m.house.size() && equal; i++)
      for (size_t k = 0; k < 4; k++)
        equal &= m.house[i].corner[k].x == twin.house[i].corner[k].x && m.house[i].h == twin.house[i].h && m.house[i].wall == twin.house[i].wall;
    check(equal, "and the same ones");
    T::houses(m);
    std::string why;
    CellMap back;
    check(MapFile::read(MapFile::write(m), back, why), "the map can be saved and read: " + why);
    if (n % 5) continue;
    m.house.clear();
    while (!m.road.empty()) {
      bool any = false;
      for (size_t i = m.road.size(); i-- > 0;)
        if (i < m.road.size() && s.erase(m.road[i].id)) any = true, gone++;
      if (!any) break;
    }
    check(s.loops() == 1, "the last ring stays");
    m.made = false;
    while (!m.road.empty()) s.erase(m.road.back().id);
    check(m.y == m.base && m.flag == m.under && m.node.empty(), "without roads the land is as the brush left it");
  }
  printf("%d of %d roads drawn, %d taken away, %d maps with bridges, %d houses; the slowest road %.0f ms, blocks %.0f ms\n", drawn, asked, gone, bridges, built,
         slow * 1000, fill * 1000);
  for (auto &q : refused) printf("  %4d %s\n", q.second, q.first.c_str());
  check(drawn > 100, "many roads can be drawn");
  check(built > 2000, "many houses");
}
