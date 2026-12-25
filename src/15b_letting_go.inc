// ---- letting go of a tile that is about to be exchanged -------------------------
// Whoever rides or climbs on something keeps its index into the loaded city. A tile that is built again gets other indices, so everybody lets go of it first and
// falls, or finds the new thing in the next tick. This is not needed when a tile is unloaded: nobody is near it then.
static void letGo(const Tile &t) {
  auto sol = [&](int i) { return i >= t.sol0 && i < t.sol0 + t.nsol; };
  auto rail = [&](int i) { return i >= t.rail0 && i < t.rail0 + t.nrail; };
  for (Seat &s : seats()) {
    const Turn turn(s);
    Skater &k = *s.sk8;
    if (rail(k.rail)) {
      k.leaveRail(0, 0);
      k.noGrind = .1f;
    }
    if (rail(k.lastRail)) k.lastRail = -1;
    if (sol(k.vertQ)) k.vert = false, k.vertQ = -1;
  }
  for (Vehicle &c : cars.v) {
    Bike &b = gBikes[c.id];
    if (rail(b.rail)) {
      if (c.on && b.mode == BM_GRIND)
        BikeSim(c, b, DT).offRail(0, {0, 0, 0}, false);
      else
        b.rail = -1;
    }
    if (rail(b.lastRail)) b.lastRail = -1;
    if (sol(b.vq)) {
      if (b.vert || b.mode == BM_QUARTER) BikeSim(c, b, DT).toAir(false);
      b.vq = -1;
    }
  }
}
