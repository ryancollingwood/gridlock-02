// ---- digests of maps ----
// Land, roads and bridges after many random steps of every kind that existed before roads had a height of their own. The numbers are printed, not judged:
// two versions of the program have to print the same ones, or maps that somebody has already would come out differently.
static uint32_t digest(const CellMap &m) {
  const std::string t = MapFile::text(m);
  const std::vector<uint8_t> c = m.pack(), b = m.base.empty() ? std::vector<uint8_t>() : m.packBase(), w = m.packPool();
  return crc32((const uint8_t *)t.data(), t.size()) ^ crc32(c.data(), c.size()) * 3 ^ crc32(b.data(), b.size()) * 5 ^ crc32(w.data(), w.size()) * 7;
}
static void testSums(int seed) {
  typedef ShapingTest T;
  const bool city = !cellMap().road.empty() && gCity == OWN_MAP;  // a copy of Melbourne; otherwise new maps
  uint32_t all = 0;
  int drawn = 0, taken = 0, decks = 0;
  for (int n = 0; n < (city ? 6 : 30); n++) {
    Rng r((uint32_t)(seed * 1000 + n));
    CellMap m = city ? cellMap() : freshMap(7 + n, "TEST TOWN", 512);
    Shaping s(m);
    std::vector<Decks::Change> had;
    auto deck = [&] {
      vec2 a{r.r(-150, 150), r.r(-150, 150)};
      float y = 6 + r.f() * 6;
      if (m.bw && r.chance(.8f)) {
        const int i = m.bx + r.i(m.bw), j = m.bz + r.i(m.bh);
        a = {m.X0 + i + .5f, m.Z0 + j + .5f};
        if (m.deckAt(i, j)) y = m.deckY(i, j);
      }
      Decks::Change c;
      if (Decks::run(s, a, a + vec2{r.r(-9, 9), r.r(-9, 9)}, 1 + r.f() * 5, y, r.chance(.3f), c)) had.push_back(c), decks++;
      if (!had.empty() && r.chance(.3f)) Decks::back(s, had.back(), false), had.pop_back();
    };
    for (int k = 0; k < 25; k++) s.stroke(T::anyStroke(r, m));
    for (int k = 0; k < 24; k++) {
      const Shaping::Net was = s.net();
      if (city && k % 2) taken += Adopt::street(s, m.road[(size_t)r.i((int)m.road.size())].id);
      if (s.draw(T::anyLine(r, m), r.i(ROAD_TYPE_N))) {
        drawn++;
        if (r.chance(.2f)) {
          const Shaping::Net now = s.net();
          s.restore(was, now), s.differ(now);
        }
      }
      if (k % 3 == 0) s.stroke(T::anyStroke(r, m));
      if (k % 4 == 0) deck();
      if (k % 7 == 6) s.erase(m.road[(size_t)r.i((int)m.road.size())].id);
      if (k % 9 == 8) s.fill({r.r(-200, 200), r.r(-200, 200)}, r.i(CH_N), k);
      if (k % 11 == 10) s.path(T::anyLine(r, m));
    }
    const uint32_t d = digest(m);
    printf("map %d: %08x\n", n, d);
    all = all * 31 + d;
  }
  printf("%d roads drawn, %d streets taken over, %d decks; all together %08x\n", drawn, taken, decks, all);
  check((city ? taken : drawn) > 20 && decks > 5, "there was something to add up");
}
