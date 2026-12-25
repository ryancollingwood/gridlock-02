// Real, stealable vehicles left standing in the lots, yards and stunt spots across the river and along the piers; the traffic system only parks at kerbs.
struct Lots {
  struct Spot {
    int kind;
    float x, z, y, yaw, step;
  };  // y: highest ground to stand on. step: spacing of the stalls tried along x when the first is taken
  struct Held {
    int car = -1;
    uint32_t gen = 0;
    bool gone = false;
  };
  std::vector<Spot> spot;
  std::vector<Held> held;
  int tick = 0;
  void init() {
    for (const Stand &q : cityDef().stand) {
      const int kind = (int)(std::find_if(CAR_KEY, CAR_KEY + CAR_KEYS, [&](const char *k) { return !strcmp(k, q.car); }) - CAR_KEY);
      spot.push_back({kind, q.x, q.z, q.y, q.yaw, q.step});
    }
    if (!cellLand()) {
      vec3 g = NJ_TRACK[0], f = norm(flat(NJ_TRACK[1] - g)), r{-f.z, 0, f.x};
      for (int i = 0; i < 4; i++) {
        vec3 p = g - f * 7 + r * ((i - 1.5f) * 1.7f);
        spot.push_back({i == 3 ? VK_BMX : i == 2 ? VK_SCOOTER : VK_SPORTBIKE, p.x, p.z, PIT_Y + 4, atan2f(f.z, f.x), 0});
      }
    }
    held.resize(spot.size());
  }
  // A clear stall for this vehicle near the spot, once its tile is there to stand on.
  bool place(const Spot &s, vec3 &p) const {
    float tx = fabsf(s.z - BR_Z) < 20 ? s.x : s.x < -900 ? std::min(s.x, -1262.f) : std::max(s.x, -566.f);
    if (cellLand()) tx = s.x;
    bool live = false;
    for (auto &t : W.tile) live |= t->state == Tile::LIVE && t->dist({tx, 0, s.z}) <= 0;
    if (!live) return false;
    vec3 f = yawDir(s.yaw);
    float h = VEH[s.kind].half.x;
    for (int k = 0; k < (s.step > 0 ? 7 : 1); k++) {
      p = {s.x + k * s.step, 0, s.z};
      p.y = W.ground(p.x, p.z, s.y).y;
      bool ok = cars.nearest(p + vec3{0, .7f, 0}, .5f) < 0;
      for (float o : {-h, 0.f, h})
        W.near(p.x + f.x * o, p.z + f.z * o, 2, [&](int, const Solid &q) {
          float u, v;
          ok &= !(q.yb > p.y + .35f && q.y0 < p.y + 1.3f && q.local(p.x + f.x * o, p.z + f.z * o, u, v, VEH[s.kind].half.z));
          return !ok;
        });
      if (ok) return true;
    }
    return false;
  }
  void step() {
    if (spot.empty()) init();
    if (tick++ % 30) return;
    int n = 0;
    for (auto &v : cars.v) n += v.on;
    for (size_t i = 0; i < spot.size(); i++) {
      const Spot &s = spot[i];
      Held &h = held[i];
      float d = fromSeats({s.x, 0, s.z});
      if (h.car >= 0) {
        Vehicle &v = cars.v[h.car];
        if (!v.on || v.gen != h.gen)
          h = {-1, 0, true};
        else if (v.stolen || v.mode != VM_PARKED || v.driver >= 0)
          h = {-1, 0, true};
        else if (d > 190) {
          cars.remove(h.car);
          h.car = -1;
        }
      } else if (h.gone) {
        if (d > 320) h.gone = false;
      } else if (vec3 p; d < 125 && n < vehicleSlots() - 12 && place(s, p)) {
        h.car = cars.spawn(s.kind, p, s.yaw);
        if (h.car >= 0) {
          h.gen = cars.v[h.car].gen;
          n++;
        }
      }
    }
  }
};
static Lots lots;
