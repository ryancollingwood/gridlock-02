// ============================================================================
//  14f. PARKED CARS OF A LEVEL
//       Real vehicles that a level has left somewhere, for anybody to take:
//       ED_AMBIENT of kind AM_CAR. They come and go like those of the lots
//       (14c). Whoever sits in one keeps it, whatever becomes of the edit.
// ============================================================================

struct PlacedCars {
  struct Held {
    Edit e;  // as it was when the car was put there
    int car = -1;
    uint32_t gen = 0;
    bool gone = false, fresh = true;  // gone: somebody has taken it; another comes once he is far away. fresh: somebody has just put it down
  };
  std::vector<Held> held;
  int seen = 0;  // World::ambients when that was last looked at
  int tick = 0;
  static bool untouched(const Held &h) {
    if (h.car < 0) return false;
    const Vehicle &v = cars.v[h.car];
    return v.on && v.gen == h.gen && !v.stolen && v.mode == VM_PARKED && v.driver < 0 && !Player::anyone(h.car);
  }
  void look() {
    if (seen == W.ambients) return;
    seen = W.ambients;
    std::vector<Held> now;
    for (const Edit &e : W.ambient) {
      if (e.what != AM_CAR) continue;
      const auto was = std::find_if(held.begin(), held.end(), [&](const Held &h) { return h.e == e; });
      Held h;
      h.e = e;
      if (was != held.end()) {
        h = *was;
        was->car = -1;
      }
      now.push_back(h);
    }
    for (const Held &h : held)
      if (untouched(h)) cars.remove(h.car);  // else it is nobody's now: Game::nobodys
    held.swap(now);
  }
  static bool room(const Edit &e, vec3 &p) {
    bool live = false;
    for (auto &t : W.tile) live |= t->state == Tile::LIVE && t->kind != TK_EDIT && t->dist(e.p) <= 0;
    if (!live) return false;
    const vec3 half = VEH[e.car].half, f = yawDir(e.yaw);
    p = e.p;
    p.y = W.ground(p.x, p.z, e.p.y + 1).y;
    if (fabsf(p.y - e.p.y) > 1.5f) return false;
    for (float o = -half.x; o <= half.x + .01f; o += half.x * .5f) {
      const vec3 q = p + f * o;
      bool ok = cars.nearest(q + vec3{0, .7f, 0}, .5f) < 0;
      W.near(q.x, q.z, 2, [&](int, const Solid &s) {
        float u, v;
        ok &= !(s.yb > p.y + .5f && s.y0 < p.y + 1.3f && s.local(q.x, q.z, u, v, half.z));
        return !ok;
      });
      if (!ok) return false;
    }
    return true;
  }
  void step() {
    const bool changed = seen != W.ambients;
    look();
    if (held.empty() || (tick++ % 30 && !changed)) return;
    int n = 0;
    for (auto &v : cars.v) n += v.on;
    for (Held &h : held) {
      const float d = fromSeats(h.e.p);
      const bool open = openAt(h.e.from, h.e.to, gEnv.hour);
      if (h.car >= 0) {
        if (!untouched(h)) {
          const Vehicle &v = cars.v[h.car];
          if (v.on && v.gen == h.gen && !v.stolen && v.mode == VM_PARKED && v.driver < 0) continue;  // somebody is only walking up to it
          h.car = -1, h.gone = true;
        } else if (d > 190 || (!open && d > 60)) {
          cars.remove(h.car);
          h.car = -1;
        }
      } else if (h.gone) {
        if (d > 320) h.gone = false;
      } else if (vec3 p; open && d < 125 && n < vehicleSlots() - 12 && room(h.e, p) && (h.fresh || d > 60 || !life.seen(p))) {
        h.car = cars.spawn(h.e.car, p, h.e.yaw);
        if (h.car < 0) continue;
        h.gen = cars.v[h.car].gen;
        h.fresh = false;
        n++;
      } else if (d >= 125)
        h.fresh = false;
    }
  }
};
static PlacedCars placedCars;
