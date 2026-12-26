// Bridges of every height: whoever walks or swims against one that is too low stays outside, on top of it or beside it, and goes through under a high one.
static void testUnder(int seed) {
  static const struct {
    float h;     // of the deck over the ground, or over the water
    bool water, through;
  } ROW[] = {{.3f, false, true}, {.74f, false, false}, {1.2f, false, false}, {2.3f, false, false}, {2.7f, false, true}, {4, false, true},
             {.5f, true, false}, {1, true, false},     {3, true, true}};
  const int N = (int)std::size(ROW), WIDE = 10, FROM = 140, TO = 160;  // row k lies at z from 10 + k * 14, all of them between these x: far from the streets
  CellMap m = freshMap(177, "BRIDGES", 512);
  m.tree.clear();
  m.bx = FROM - 4 - m.X0, m.bz = 6 - m.Z0, m.bw = TO - FROM + 8, m.bh = N * 14 + 8;
  m.dy.assign((size_t)m.bw * m.bh, 0), m.over.assign((size_t)m.bw * m.bh, 0);
  for (int k = 0; k < N; k++)
    for (int z = 10 + k * 14 - 2; z < 10 + k * 14 + WIDE + 2; z++)
      for (int x = FROM - 20; x < TO + 20; x++) {
        const int i = x - m.X0, j = z - m.Z0, c = j * m.GX + i;
        if (ROW[k].water) m.y[c] = -3.6f, m.flag[c] = MC_WET;
        if (x < FROM || x >= TO || z < 10 + k * 14 || z >= 10 + k * 14 + WIDE) continue;
        const size_t d = (size_t)(j - m.bz) * m.bw + i - m.bx;
        m.dy[d] = (ROW[k].water ? -2.2f : m.y[c]) + ROW[k].h, m.over[d] = MC_ROAD;
      }
  m.rimDeck();
  useMap(OWN_MAP, std::make_unique<CellMap>(m));
  if (!readyCity()) return;
  Rng r(seed);
  auto go = [&](vec3 at, float yaw, float seconds, const std::string &what, bool inside) {  // straight on; true if he never was where there is no room
    gSeat->player->toFoot({at.x, cellMap().land(at.x, at.z), at.z}, yaw);
    gSeat->in = Input();
    int bad = 0;
    for (int n = 0; n < seconds * 60; n++) {
      mcam.yaw = cam.yaw = yaw;
      gSeat->hero.look = yawDir(yaw);
      gSeat->in.down[K_UP] = true;
      playOn(1);
      const vec3 p = gSeat->hero.p;
      if (!inside && W.lowDeck(p, .43f + .03f, 1.5f) && !bad++) check(false, fmt("%s: at %.2f %.2f %.2f he is under the deck", what.c_str(), p.x, p.y, p.z));
      if (inside && !W.lowDeck(p, .43f, 1.5f)) inside = false;
    }
    gSeat->in = Input();
    return !bad;
  };
  for (int k = 0; k < N; k++) {
    const float z = 10 + k * 14 + WIDE * .5f;
    const std::string what = fmt("%s %.2f m high", ROW[k].water ? "over water," : "over land,", ROW[k].h);
    go({(float)FROM - 5, 0, z}, 0, 16, what, false);
    const vec3 p = gSeat->hero.p;
    const float top = cellMap().deck(p.x, p.z);
    printf("%s: ends at %.1f %.2f %.1f%s\n", what.c_str(), p.x, p.y, p.z, top > -100 && p.y > top - .1f ? ", on top" : "");
    if (ROW[k].through)
      check(p.x > TO, what + ": he gets to the other side");
    else
      check(p.x < FROM + .1f || p.x > TO || p.y > top - .1f, what + ": he does not get under it");
    if (ROW[k].water || ROW[k].through) continue;
    go({FROM - .6f, 0, z - 3}, .9f, 2, what + ", askew", false);  // along its side, not stuck to it
    check(gSeat->hero.p.z > z - 1, what + ": he goes on along the side");
    go({FROM + 2.f, 0, z}, PI, 5, what + ", from below", true);
    check(gSeat->hero.p.x < FROM, what + ": whoever is under it gets out");
    for (int i = 0; i < 6; i++) go({FROM - r.r(1, 4), 0, z + r.r(-6, 6)}, r.r(-1.2f, 1.2f), 4, what + ", anyhow", false);
  }
  W.shut();
}
