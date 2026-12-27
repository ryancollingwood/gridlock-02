// ---- the block brush: adding, erasing and painting ------------------------------------------------
#ifdef GRIDLOCK_LEVEL_MAPS
// On a copy of Melbourne. LOOK=<folder>: pictures.
struct BlocksTest {
  EditTest T;
  Rng r;
  std::string why;
  MapStep undo, redo;
  std::vector<std::vector<uint8_t>> sent;  // what the host would tell a second computer, packed as for the network
  explicit BlocksTest(int seed) : r(seed) { undo.what = MapStep::BACK, redo.what = MapStep::AGAIN; }
  static const CellMap &m() { return cellMap(); }
  bool now(const MapStep &s) { return ReshapeTest::now(s, &why); }
  // Every half metre of a rectangle: 0 air, the material + 1, and 100 more for what is thin.
  static std::vector<uint8_t> grid(const CellRect &q) {
    std::vector<uint8_t> v(q.cells() * CellMap::HIGHEST, 0);
    size_t n = 0;
    for (int j = q.j0; j <= q.j1; j++)
      for (int i = q.i0; i <= q.i1; i++, n++)
        for (int s = 0; s < 2; s++) {
          const CellMap::Columns &c = s ? m().thin : m().stand;
          for (uint32_t e = c.first[j * m().GX + i]; e < c.first[j * m().GX + i + 1]; e++)
            for (int h = c.run[e].a; h < c.run[e].b; h++) v[n * CellMap::HIGHEST + h] = (uint8_t)(c.run[e].m + 1 + 100 * s);
        }
    return v;
  }
  // Every column of the map is in order, has no overlap, and is no higher than the map says. Returns how many are wrong.
  static int wrong() {
    int n = 0;
    for (const CellMap::Columns *c : {&m().stand, &m().thin}) {
      if (c->first.size() != m().y.size() + 1 || c->first.back() != c->run.size()) return 1 << 20;
      for (size_t k = 0; k + 1 < c->first.size(); k++)
        for (uint32_t e = c->first[k]; e < c->first[k + 1]; e++)
          n += c->run[e].a >= c->run[e].b || c->run[e].a < 0 || c->run[e].b > m().H2 || (e > c->first[k] && c->run[e].a < c->run[e - 1].b) || c->run[e].m >= MM_COUNT;
    }
    return n;
  }
  static bool same(const CellMap::Columns &a, const CellMap::Columns &b) {
    return a.first == b.first && std::equal(a.run.begin(), a.run.end(), b.run.begin(), b.run.end(),
                                            [](const CellMap::Run &p, const CellMap::Run &q) { return p.a == q.a && p.b == q.b && p.m == q.m; });
  }
  // Somewhere with so much empty ground each way, as near to p as there is.
  static vec3 open(vec3 p, int R) {
    const Shaping k(const_cast<CellMap &>(m()));
    for (int n = 0; n < 60000; n++) {
      const vec3 q = p + yawDir(n * 2.4f) * (sqrtf((float)n) * 2);
      const int i = m().cx(q.x), j = m().cz(q.z);
      bool ok = true;
      for (int b = -R; b <= R && ok; b++)
        for (int a = -R; a <= R && ok; a++) {
          const int c = m().coverAt(i + a, j + b);
          ok = k.bare(i + a, j + b) && (c == MC_GRASS || c == MC_PLAZA) && !m().deckAt(i + a, j + b) && !k.needed(k.mid(i + a), k.mid(j + b, true)) &&
               fabsf(m().y[(j + b) * m().GX + i + a] - m().y[j * m().GX + i]) < .4f;
        }
      if (ok) return {m().X0 + i + .5f, m().y[j * m().GX + i], m().Z0 + j + .5f};
    }
    check(false, fmt("there is an open place of %d m", 2 * R + 1));
    return p;
  }
  int half(float y) const { return (int)floorf((y - m().Y0) * 2 + .02f); }
  Blocks::Region box(vec3 p, float w, float h, float d) const {  // on the ground at p, its middle in that cell
    Blocks::Region q;
    q.at = {p.x, p.z}, q.half = {w * .5f, d * .5f}, q.lo = half(p.y), q.hi = q.lo + (int)lroundf(h * 2);
    return q;
  }
  void wait(vec3 p) {  // until the picture there is that of the map
    for (int i = 0; i < 3; i++) W.stream(p, {0, 0, 0}, true), T.frames(3);
  }
  void settle() {
    for (int i = 0; i < 4000 && !mapRoom.todo.empty(); i++) T.frames(1), std::this_thread::sleep_for(std::chrono::milliseconds(1));
    check(mapRoom.todo.empty(), "the change of the map is done");
    T.frames(2);
  }

  // ---- the rules, by chance ----
  void rules() {
    std::vector<vec3> near;  // places with something on them
    for (int n = 0; n < 40;) {
      const int i = r.i(m().GX), j = r.i(m().GZ), c = j * m().GX + i;
      if (m().outsideAt(i, j) || m().stand.first[c] == m().stand.first[c + 1]) continue;
      near.push_back({m().X0 + i + .5f, m().y[c], m().Z0 + j + .5f}), n++;
    }
    const CellMap start = m();
    std::vector<uint32_t> sums{MapRoom::sum()};  // before the first, and after each one that was done
    int did[3] = {}, refused = 0, spared = 0;
    for (int n = 0; n < 110; n++) {
      const vec3 p = near[(size_t)r.i((int)near.size())] + vec3{r.r(-9, 9), 0, r.r(-9, 9)};
      const bool boxed = r.chance(.6f);
      const int kind = r.i(3), what = kind == 0 ? MapStep::ADD : kind == 1 ? MapStep::RUB : MapStep::TINT, stuff = 1 + r.i(MM_COUNT - 1), foot = half(p.y);
      const bool rub = kind == 1, add = kind == 0;
      MapStep s;
      if (boxed) {
        Blocks::Region q;
        q.round = r.chance(.4f), q.at = {p.x, p.z}, q.half = {r.r(.5f, 12), r.r(.5f, 12)}, q.yaw = r.r(-3, 3);
        q.lo = std::max(0, foot + r.i(30) - 4), q.hi = q.lo + 1 + r.i(24);
        s = MapStep::blocks(what, q, stuff);
      } else {
        std::vector<Blocks::Spot> v;
        for (int k = 1 + r.i(MapStep::SPOTS); k > 0; k--) v.push_back({m().cx(p.x) + r.i(7), m().cz(p.z) + r.i(7), std::max(0, foot + r.i(12) - 2)});
        s = MapStep::blocks(what, v, r.chance(.3f), 100 + n, stuff);
      }
      auto in = [&](int i, int j, int h) {  // as it is meant, worked out once more
        if (boxed) return h >= s.region().lo && h < s.region().hi && s.region().has(m(), i, j);
        const int tall = s.id & 1 ? 1 : 2;
        return std::any_of(s.spot.begin(), s.spot.end(), [&](const Blocks::Spot &q) { return q.i == i && q.j == j && h >= q.lo && h < q.lo + tall; }) && !m().outsideAt(i, j);
      };
      const CellRect all = CellRect{m().cx(p.x), m().cz(p.z), m().cx(p.x), m().cz(p.z)}.wider(20).on(m());
      const std::vector<uint8_t> a = grid(all);
      const uint32_t sum = MapRoom::sum();
      const Blocks::Plan plan = Blocks::plan(Shaping(const_cast<CellMap &>(m())), s.job());
      const bool ok = now(s);
      const std::vector<uint8_t> b = grid(all);
      check(ok == !plan.no, "what is said beforehand comes true: " + why);
      size_t changed = 0, bad = 0, left = 0;
      size_t c = 0;
      for (int j = all.j0; j <= all.j1; j++)
        for (int i = all.i0; i <= all.i1; i++, c++) {
          const float land = m().y[j * m().GX + i];
          const int cover = m().coverAt(i, j);
          for (int h = 0; h < CellMap::HIGHEST; h++) {
            const size_t e = c * CellMap::HIGHEST + h;
            const float up = m().Y0 + h * .5f;
            if (a[e] != b[e]) {
              changed++;
              bad += !in(i, j, h) || (rub ? b[e] != 0 : add ? a[e] != 0 || b[e] != stuff + 1 : !a[e] || b[e] != stuff + 1 + a[e] / 101 * 100);
              if (add) bad += (cover == MC_ROAD || cover == MC_TRACK || cover == MC_WALK) && up + .5f > land && up < land + (cover == MC_WALK ? 3 : 6);
            } else if (ok && in(i, j, h) && (add ? a[e] == 0 : rub ? a[e] != 0 : a[e] && a[e] % 100 != stuff + 1 && !(boxed && a[e] == MM_CORE + 1)))
              left++, bad += !add || (up + .5f > land && !Blocks::free(Shaping(const_cast<CellMap &>(m())), i, j, h, h + 1) && !plan.spared);
          }
        }
      check(!bad, fmt("job %d (%s, %s): %d half metres are not as they should be", n, rub ? "erase" : add ? "add" : "paint", boxed ? "box" : "spots", (int)bad));
      check(changed == (ok ? plan.blocks : 0), fmt("job %d: as many blocks as it was said: %d, %d", n, (int)changed, (int)plan.blocks));
      check(!wrong(), fmt("job %d: every column is in order", n));
      if (!ok) {
        refused++;
        check(MapRoom::sum() == sum, "what is refused changes nothing");
        continue;
      }
      did[kind]++, spared += left > 0 && add;
      const uint32_t then = MapRoom::sum();
      sums.push_back(then);
      if (r.chance(.7f)) {
        check(now(undo) && MapRoom::sum() == sum, fmt("job %d can be taken back: ", n) + why);
        check(now(redo) && MapRoom::sum() == then, fmt("job %d can be done again: ", n) + why);
      }
    }
    printf("%d times added, %d erased, %d painted, %d refused, %d times a part stayed free\n", did[0], did[1], did[2], refused, spared);
    check(did[0] > 15 && did[1] > 10 && did[2] > 10 && refused > 0 && spared > 0, "all of it happened");
    CellMap back;
    check(MapFile::read(MapFile::write(m()), back, why) && back.H2 == m().H2 && same(back.stand, m().stand) && same(back.thin, m().thin),
          "saved and opened it is the same map: " + why);
    int taken = 0;
    while (now(undo)) taken++;
    check(taken == std::min(did[0] + did[1] + did[2], (int)MapRoom::KEEP), fmt("%d of them could be taken back", taken));
    check(MapRoom::sum() == sums[sums.size() - 1 - (size_t)taken], "which gives the map as it was before them");
    if (taken < did[0] + did[1] + did[2]) mapRoom.replace(start);  // it does not keep more
  }

  // Exactly as before, joined to what was there, refused where it must not be.
  void cases(vec3 p) {
    const CellMap was = m();
    const uint32_t sum0 = MapRoom::sum();
    const Blocks::Region q = box(p, 5, 4, 5);
    check(now(MapStep::blocks(MapStep::ADD, q, MM_BRICK)), "a box is added: " + why);
    const uint32_t sum1 = MapRoom::sum();
    check(m().stand.run.size() == was.stand.run.size() + 25, fmt("one run in each of 25 cells, not %d", (int)(m().stand.run.size() - was.stand.run.size())));
    check(!now(MapStep::blocks(MapStep::ADD, q, MM_STONE)) && MapRoom::sum() == sum1, "what is there already stays as it is: " + why);
    Blocks::Region on = q;
    on.lo = q.hi, on.hi = q.hi + 3;
    check(now(MapStep::blocks(MapStep::ADD, on, MM_BRICK)) && m().stand.run.size() == was.stand.run.size() + 25, "more of the same on top joins it");
    check(now(MapStep::blocks(MapStep::RUB, on)) && MapRoom::sum() == sum1, "and is erased again without a trace");
    check(now(MapStep::blocks(MapStep::RUB, q)) && MapRoom::sum() == sum0, "adding and erasing the same box leaves nothing: " + why);
    check(same(m().stand, was.stand) && same(m().thin, was.thin) && m().flag == was.flag && m().y == was.y, "neither in the columns nor on the ground");
    while (now(undo)) {}
    // Against a building, where some of the columns are there already.
    const uint32_t sum2 = MapRoom::sum();
    Blocks::Region high = box(p, 3, 1, 3);
    high.lo = CellMap::HIGHEST - 2, high.hi = CellMap::HIGHEST;
    check(now(MapStep::blocks(MapStep::ADD, high, MM_STONE)) && m().H2 == CellMap::HIGHEST && !wrong(), "as high as a map can be");
    CellMap back;
    check(MapFile::read(MapFile::write(m()), back, why), "which can be read again: " + why);
    check(now(undo) && MapRoom::sum() == sum2, "and the map is as low as before");
    // Streets, places that are needed, the edge of the map.
    int road = -1;
    for (size_t c = 0; c < m().flag.size() && road < 0; c++)
      if (m().flag[c] == MC_ROAD && m().stand.first[c] == m().stand.first[c + 1] && !m().deckAt((int)(c % m().GX), (int)(c / m().GX))) road = (int)c;
    const vec3 way{m().X0 + road % m().GX + .5f, m().y[road], m().Z0 + road / m().GX + .5f}, home = m().place.home;
    check(!now(MapStep::blocks(MapStep::ADD, box(way, 1, 2, 1), MM_BRICK)) && why.find("street") != std::string::npos, "nothing is built into a street: " + why);
    Blocks::Region above = box(way, 1, 2, 1);
    above.lo += 14, above.hi += 14;
    check(now(MapStep::blocks(MapStep::ADD, above, MM_BRICK)) && now(undo), "but above it, such as a bridge between two houses: " + why);
    check(!now(MapStep::blocks(MapStep::ADD, box(home + vec3{3, 0, 3}, 1, 2, 1), MM_BRICK)), "nor where he comes home: " + why);
    check(!now(MapStep::blocks(MapStep::ADD, box({m().X0 + 1.5f, 5, m().Z0 + 1.5f}, 1, 2, 1), MM_BRICK)), "nor at the edge of the map: " + why);
    check(!now(MapStep::blocks(MapStep::ADD, box({m().X0 - 90.f, 5, 0}, 9, 2, 9), MM_BRICK)), "nor outside: " + why);
    check(MapRoom::sum() == sum2, "and nothing has changed");
  }

  // One material for another, everywhere.
  static std::array<size_t, MM_COUNT> amounts() {  // half metres of each, where somebody can get to
    std::array<size_t, MM_COUNT> o{};
    for (const CellMap::Columns *c : {&m().stand, &m().thin})
      for (size_t k = 0; k + 1 < c->first.size(); k++)
        if (!m().outsideAt((int)(k % m().GX), (int)(k / m().GX)))
          for (uint32_t e = c->first[k]; e < c->first[k + 1]; e++) o[c->run[e].m] += (size_t)(c->run[e].b - c->run[e].a);
    return o;
  }
  void everywhere() {
    const uint32_t sum0 = MapRoom::sum();
    const auto a = amounts();
    const CellMap was = m();
    int from = MM_CORE + 1, to = MM_CORE + 1, none = 0;
    for (int i = MM_CORE + 1; i < MM_COUNT; i++) {
      if (a[i] > a[from]) from = i;
      if (a[i] && a[i] < a[to]) to = i;
      if (!a[i]) none = i;
    }
    mapRoom.worst = 0;
    check(now(MapStep::swap(from, to)), "the most common material becomes the rarest: " + why);
    const double t = mapRoom.worst;
    const auto b = amounts();
    check(!b[from] && b[to] == a[from] + a[to] && !wrong(), "all of it has changed");
    for (int i = 0; i < MM_COUNT; i++) check(i == from || i == to || a[i] == b[i], "and nothing else");
    auto filled = [](const CellMap::Columns &c) {
      size_t n = 0;
      for (const CellMap::Run &e : c.run) n += (size_t)(e.b - e.a);
      return n;
    };
    check(filled(m().stand) == filled(was.stand) && filled(m().thin) == filled(was.thin), "no block has come or gone");
    const size_t bytes = mapRoom.done[0].back().kept->bytes();
    mapRoom.worst = 0;
    check(now(undo) && MapRoom::sum() == sum0 && same(m().stand, was.stand), "one step takes it back: " + why);
    printf("  %d blocks of %s everywhere: %.1f ms, taken back in %.1f ms, which needs %.1f MB\n", (int)a[from], Blocks::name(from), t, mapRoom.worst, bytes / 1048576.);
    check(now(redo) && now(undo) && MapRoom::sum() == sum0, "and again: " + why);
    check(!now(MapStep::swap(from, from)) && !now(MapStep::swap(MM_CORE, to)) && !now(MapStep::swap(from, MM_CORE)) && !now(MapStep::swap(-1, 900)), "but not the filling of walls, or what does not exist");
    if (none) check(!now(MapStep::swap(none, to)), "nor what there is none of: " + why);
    check(MapRoom::sum() == sum0, "and nothing has changed");
  }

  // Whoever is there.
  void people(vec3 p) {
    Hero &h = gSeat->hero;
    gSeat->player->toFoot(p + vec3{0, .05f, 0}, 0);
    W.stream(p, {0, 0, 0}, true);
    playOn(1);
    const uint32_t sum0 = MapRoom::sum();
    check(!now(MapStep::blocks(MapStep::ADD, box(h.p, 1, 1, 1), MM_BRICK)) && why == "somebody stands there" && MapRoom::sum() == sum0, "not where he stands: " + why);
    const vec3 q = p + vec3{4, 0, 0};
    Life::Npc *who = nullptr;
    for (auto &n : life.npc)
      if (n.on && !who) who = &n;
    if (who) who->p = q, who->gy = q.y;
    check(now(MapStep::blocks(MapStep::ADD, box(q, 3, 2, 3), MM_BRICK)), "beside him it works: " + why);
    const float top = m().Y0 + (half(q.y) + 4) * .5f;
    check(who && who->p.y > top - .01f, "somebody who was there is on top of it now");
    if (who) who->on = false;
    wait(p);
    check(fabsf(W.ground(q.x, q.z, top + 2).y - top) < .02f, fmt("there is a floor at %.2f, it should be %.2f", W.ground(q.x, q.z, top + 2).y, top));
    gSeat->player->toFoot(vec3{q.x, top + .8f, q.z}, 0);
    playOn(2);
    check(fabsf(h.p.y - top) < .1f && len(flat(h.p - q)) < 1, fmt("he stands on it, %.2f m from its top", h.p.y - top));
    gSeat->player->toFoot(p, 0);
    check(now(undo), "and it goes again: " + why);
    wait(p);
    check(fabsf(W.ground(q.x, q.z, top + 2).y - q.y) < .3f, "with its floor");
  }

  // Whatever is sent: what makes no sense is refused, here and on the way.
  void rubbish(vec3 p) {
    const uint32_t sum0 = MapRoom::sum();
    const MapStep good = MapStep::blocks(MapStep::ADD, box(p, 3, 2, 3), MM_BRICK);
    auto no = [&](const char *what, const std::function<void(MapStep &)> &f) {
      MapStep s = good;
      f(s);
      check(!now(s) && !why.empty() && MapRoom::sum() == sum0, std::string("refused: ") + what);
    };
    no("a box nowhere", [](MapStep &s) { s.p[0].x = NAN; });
    no("a box without an end", [](MapStep &s) { s.p[1] = {1e9f, 1}; });
    no("a box that is too large", [](MapStep &s) { s.p[1] = {41, 1}; });
    no("a box of nothing", [](MapStep &s) { s.p[1] = {0, 0}; });
    no("a box turned by nothing", [](MapStep &s) { s.p[2].x = INFINITY; });
    no("a box without a direction", [](MapStep &s) { s.p.pop_back(); });
    no("a box without a height", [](MapStep &s) { s.id = 40 | 40 << 10; });
    no("a box upside down", [](MapStep &s) { s.id = 90 | 40 << 10; });
    no("a box into the sky", [](MapStep &s) { s.id = 40 | 1000 << 10; });
    no("nothing at all", [](MapStep &s) { s.p.clear(); });
    for (int t : {-1, 0, (int)MM_COUNT, 250}) no("a material that does not exist", [&](MapStep &s) { s.type = t; });
    for (int t : {-1, 0, (int)MM_COUNT}) no("painting with a material that does not exist", [&](MapStep &s) { s.what = MapStep::TINT, s.type = t; });
    no("painting air", [](MapStep &s) { s.what = MapStep::TINT; });
    no("spots outside", [](MapStep &s) { s.p.clear(), s.spot = {{-1, 5, 5}, {5, -9, 5}, {99999, 5, 5}, {200, 200, -3}, {200, 200, CellMap::HIGHEST}}; });
    no("too many spots", [&](MapStep &s) { s.p.clear(), s.spot.assign(MapStep::SPOTS + 1, {m().cx(p.x), m().cz(p.z), half(p.y)}); });
    int read = 0;
    for (int n = 0; n < 20000; n++) {  // damaged on the way: what is still read keeps to the limits
      StepS q;
      q.step = n % 2 ? good : MapStep::blocks(MapStep::RUB, {{200, 210, 30}, {201, 210, 30}}, false, 7);
      Writer w;
      pass(w, q);
      for (int k = 1 + r.i(3); k > 0; k--) w.b[(size_t)r.i((int)w.b.size())] = (uint8_t)r.i(256);
      Reader in(w.b.data(), w.b.size());
      StepS o;
      pass(in, o);
      if (in.bad) continue;
      read++;
      bool ok = o.step.spot.size() <= (size_t)MapStep::SPOTS && o.step.type >= 0 && o.step.type < 32;
      for (const Blocks::Spot &s : o.step.spot) ok &= s.i >= 0 && s.j >= 0 && s.lo >= 0 && s.i < CellMap::MOST && s.j < CellMap::MOST && s.lo < CellMap::HIGHEST;
      check(ok, "what arrives is within its limits");
      if (n % 40 == 0 && o.step.blocky()) now(o.step), check(!wrong(), "and every column stays in order");
    }
    check(read > 1000, fmt("%d damaged steps could be read", read));
    while (now(undo)) {}
    check(MapRoom::sum() == sum0, "all of that can be taken back");
  }

  // Several people, who take back a lot: whoever hears of the steps has the same map.
  void together(vec3 p) {
    const CellMap start = m();
    mapRoom.forget();
    sent.clear();
    mapRoom.told = [&](int seat, const MapStep &s) {
      StepS q;
      q.seat = seat, q.step = s;
      Writer w;
      pass(w, q);
      sent.push_back(w.b);
    };
      for (int n = 0; n < 200; n++) {
      MapStep s;
      if (r.chance(.35f))
        s = r.chance(.7f) ? undo : redo;
      else if (r.chance(.05f))
        s = MapStep::swap(1 + r.i(9), 1 + r.i(9));
      else if (r.chance(.5f))
        s = MapStep::blocks(r.chance(.5f) ? MapStep::ADD : r.chance(.5f) ? MapStep::RUB : MapStep::TINT, box(p + vec3{(float)r.i(20) - 10, 0, (float)r.i(20) - 10}, 1 + r.i(6), 1 + r.i(5), 1 + r.i(6)), 1 + r.i(9));
      else if (r.chance(.2f))
        s = MapStep::cut(box(p + vec3{(float)r.i(20) - 10, 0, (float)r.i(20) - 10}, 1 + r.i(9), 2 + r.i(5), 1 + r.i(9)));
      else {
        std::vector<Blocks::Spot> v;
        for (int k = 1 + r.i(9); k > 0; k--) v.push_back({m().cx(p.x) + r.i(20) - 10, m().cz(p.z) + r.i(20) - 10, half(p.y) + r.i(8)});
        s = MapStep::blocks(r.chance(.6f) ? MapStep::ADD : r.chance(.5f) ? MapStep::RUB : MapStep::TINT, v, r.chance(.5f), 1000 + n / 4, 1 + r.i(9));
      }
      Writer w;  // rounded, as Building::decide does it
      pass(w, s);
      Reader in(w.b.data(), w.b.size());
      MapStep q;
      pass(in, q);
      mapRoom.ask(r.i(3), q, nullptr);
      mapRoom.flush();
      check(!wrong(), "every column is in order while several people build");
    }
    mapRoom.told = nullptr;
    const uint32_t sum = MapRoom::sum();
    const CellMap end = m();
    check(mapRoom.replace(start), "the map can be as it was");
    int failed = 0;
    for (const auto &b : sent) {
      Reader in(b.data(), b.size());
      StepS q;
      pass(in, q);
      check(!in.bad, "the step arrives");
      mapRoom.ask(q.seat, q.step, [&](bool ok, const std::string &) { failed += !ok; });
    }
    mapRoom.flush();
    printf("%d steps repeated on a second map\n", (int)sent.size());
    check(!failed && MapRoom::sum() == sum && same(m().stand, end.stand), fmt("the same steps give the same map: %d of them failed", failed));
    mapRoom.replace(start);
  }

  // How long it takes, on a map as large as Melbourne.
  void times(vec3 p) {
    auto picture = [&] {  // until all tiles nearby show it
      const auto from = std::chrono::steady_clock::now();
      auto old = [&] {
        return std::any_of(W.tile.begin(), W.tile.end(), [&](const auto &t) { return t->kind == TK_MEL && t->state != Tile::EMPTY && t->dist(p) < 150 && W.stale(*t); });
      };
      for (int i = 0; i < 4000 && old(); i++) T.frames(1);
      return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - from).count();
    };
    wait(p);
    auto one = [&](const char *name, const std::function<void(int)> &f, int n) {
      double most = 0, all = 0;
      for (int i = 0; i < n; i++) mapRoom.worst = 0, f(i), most = std::max(most, mapRoom.worst), all += mapRoom.worst;
      const double shown = picture();
      printf("  %-28s %6.1f ms on average, %6.1f ms at worst; in the picture after %5.0f ms\n", name, all / n, most, shown);
      return most;
    };
    const vec3 q = p + vec3{4, 0, 0};
    const double a = one("one block", [&](int) { now(MapStep::blocks(MapStep::ADD, {{m().cx(q.x), m().cz(q.z), half(q.y)}}, false, 1, MM_BRICK)); }, 1);
    one("taken back", [&](int) { now(undo); }, 1);
    one("a pull, ten steps of six", [&](int n) {
      std::vector<Blocks::Spot> v;
      for (int k = 0; k < 6; k++) v.push_back({m().cx(q.x) - 3 + k, m().cz(q.z), half(q.y) + n * 2});
      now(MapStep::blocks(MapStep::ADD, v, false, 2, MM_BRICK));
    }, 10);
    check(mapRoom.done[0].size() == 1, fmt("one pull is one step to take back, not %d", (int)mapRoom.done[0].size()));
    one("taken back", [&](int) { now(undo); }, 1);
    Blocks::Region big = box(p + vec3{70, 0, 0}, 80, 200, 80);
    big.hi = CellMap::HIGHEST;
    const double b = one("the largest box", [&](int) { check(now(MapStep::blocks(MapStep::ADD, big, MM_BRICK)), "the largest box is added: " + why); }, 1);
    one("painted", [&](int) { check(now(MapStep::blocks(MapStep::TINT, big, MM_STONE)), "and painted: " + why); }, 1);
    one("taken back", [&](int) { now(undo); }, 1);
    one("erased", [&](int) { check(now(MapStep::blocks(MapStep::RUB, big)), "and erased: " + why); }, 1);
    one("taken back", [&](int) { now(undo); }, 1);
    one("taken back", [&](int) { now(undo); }, 1);
    printf("  the map has %d and %d runs; a step may take %d of memory\n", (int)m().stand.run.size(), (int)m().thin.run.size(), (int)(MapRoom::BYTES >> 20));
    check(a < 200 && b < 1500, "a step is done soon");
  }
#include "blocks_keys_test.inc"
};
// A level on a copy of Melbourne, and somebody in the middle of it. False if that cannot be.
static bool beginBlocks(BlocksTest &B, const char *name) {
  EditTest &T = B.T;
  if (const char *l = getenv("LOOK")) T.shots = l;
  T.dir = testFolder();
  saves.dir = T.dir;
  const uint64_t id = MapFiles::copy(MELBOURNE, 0, name, B.why);
  check(id, "Melbourne can be copied: " + B.why);
  Level first;
  first.id = 0x7a6f, first.name = name, first.city = OWN_MAP, first.map = id;
  const std::string path = T.dir + "/levels/blocks.txt";
  check(LevelFiles::write(path, first.text()) && levelFiles.begin(path, T.dir + "/maps", B.why), "the level can be opened: " + B.why);
  if (gCity != OWN_MAP) return false;
  if (!openGL(T.fb)) return check(false, "there is a picture"), false;
  R.budget = 1e9f;
  saves.open(T.dir);
  game.init();
  front.leave();
  game.mode = Game::PLAY;
  gSeat->in = Input();
  gEnv.hour = 13;
  T.frames(30);
  B.now(MapStep::blocks(MapStep::ADD, B.box(B.open(gSeat->hero.p, 12), 1, 1, 1), MM_BRICK)), B.now(B.undo);  // the land is kept apart from now on
  return true;
}
static void endBlocks(BlocksTest &B) {
  check(glGetError() == GL_NO_ERROR, "no OpenGL error");
  W.shut();
  for (const char *d : {"/levels", "/maps", "/parts", ""}) {
    for (const std::string &f : disk::list(B.T.dir + d)) disk::drop(B.T.dir + d + "/" + f);
    remove((B.T.dir + d).c_str());
  }
}
static void testBlocks(int seed) {
  BlocksTest B(seed);
  srand((unsigned)seed);
  if (!beginBlocks(B, "BLOCKS")) return;
  const uint32_t sum = MapRoom::sum();
  const vec3 p = B.open(gSeat->hero.p, 12);
  auto end = [&](const char *what) { check(MapRoom::sum() == sum, std::string("after ") + what + " the map is as it was"); };
  B.rules(), end("jobs by chance");
  B.cases(p), end("single cases");
  B.everywhere(), end("a material for another");
  B.people(p), end("whoever stood there");
  B.rubbish(p), end("rubbish");
  B.together(p), end("several people");
  B.times(p), end("the largest box");
  B.keys(p);
  endBlocks(B);
}
#endif
