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
    if (melbourne()) {
      initMelbourne();
      return;
    }
    const float Y = NJ_Y + 2, L = NJ_LOW + 2, q = PI / 2;
    spot = {{VK_SEDAN, -1531.5f, -863.3f, Y, -q, 3},
            {VK_CHOPPER, -1513.5f, -863.3f, Y, -q, 3},
            {VK_VAN, -1451.5f, -796, Y, 0, 0},
            {VK_MUSCLE, -1531.6f, -688, Y, q, 2.75f},
            {VK_COMPACT, -1482.1f, -702, Y, -q, 2.75f},
            {VK_SEDAN, -1700.6f, -849.5f, Y, q, 2.75f},
            {VK_SUV, -1651.1f, -819.5f, Y, -q, 2.75f},
            {VK_COMPACT, -1615.4f, -807.5f, Y, q, 2.75f},
            {VK_SPORT, -1588, 80, Y, 0, 0},
            {VK_MUSCLE, -1588, 86, Y, 0, 0},
            {VK_SPORTBIKE, -1650, 84, Y, q, 2},
            {VK_TRUCK, -1700, 92, Y, q, 4},
            {VK_TRUCK, -1650, 280, Y, 0, 9},
            {VK_BMX, -1578, -340, Y, PI, 1.2f},
            {VK_BMX, -1602, -339, Y, 0, 1.2f},
            {VK_SCOOTER, -1400, -536, Y, 0, 1.4f},
            {VK_MUSCLE, -1540, -440, Y, 0, 0},
            {VK_SPORT, -1806, -440, Y, -q, 0},
            {VK_LIMO, -1238, 612, L, 0, 0},
            {VK_VAN, -1190, 584, L, q, 3.2f},
            {VK_COMPACT, -1284, -286, L, q, 0},
            {VK_SPORTBIKE, -1284, -1012, L, .4f, 0},
            {VK_BMX, -166, -748.4f, 30, PI, 1.4f},
            {VK_BMX, -600, -748.4f, 60, 0, 1.4f},
            {VK_SPORTBIKE, -486, 8, 2.2f, PI, 0},
            {VK_COMPACT, -600, -262, 11, q, 2.8f},
            {VK_SPORT, -540, -262, 11, q, 2.8f},
            {VK_LIMO, -488, 946, 2.2f, 0, 0},
            {VK_SEDAN, -510, 640, 2.2f, q, 2.9f},
            {VK_POLICE, -492, 628, 2.2f, q, 2.9f},
            {VK_SPORTBIKE, -26.5f, -4.9f, 2.2f, .12f, 1.8f},
            {VK_BMX, -28.6f, 7.7f, 2.2f, -q, 1.2f}};  // the last two: in sight of where the game begins
    vec3 g = NJ_TRACK[0], f = norm(flat(NJ_TRACK[1] - g)), r{-f.z, 0, f.x};
    for (int i = 0; i < 4; i++) {
      vec3 p = g - f * 7 + r * ((i - 1.5f) * 1.7f);
      spot.push_back({i == 3 ? VK_BMX : i == 2 ? VK_SCOOTER : VK_SPORTBIKE, p.x, p.z, PIT_Y + 4, atan2f(f.z, f.x), 0});
    }
    held.resize(spot.size());
  }
  void initMelbourne() {
    const float q = PI / 2;
    spot = {{VK_BMX, 24.5f, 306, 10.2f, q, 1.4f},       {VK_SPORTBIKE, 17.5f, 322, 10.2f, -q, 1.8f}, {VK_BMX, 28, 96, 8, 0, 1.4f},
            {VK_SCOOTER, -30, 398, 1.5f, 0, 1.4f},      {VK_BMX, -300, 452, 2.5f, 0, 1.4f},          {VK_SPORT, 60.5f, 193, 9.5f, 0, 0},
            {VK_COMPACT, 60.5f, 199, 9.5f, 0, 0},       {VK_CHOPPER, -145, 640, 5, q, 1.8f},         {VK_SPORTBIKE, 60, 556, 4.5f, PI, 1.8f},
            {VK_MUSCLE, 116.5f, 737, 5.5f, q, 3},       {VK_BMX, 148, 405, 6.5f, PI, 1.4f},          {VK_SCOOTER, 133.5f, -415.5f, 16.5f, PI / 2, 0}};
    held.resize(spot.size());
  }
  // A clear stall for this vehicle near the spot, once its tile is there to stand on.
  bool place(const Spot &s, vec3 &p) const {
    float tx = fabsf(s.z - BR_Z) < 20 ? s.x : s.x < -900 ? std::min(s.x, -1262.f) : std::max(s.x, -566.f);
    if (melbourne()) tx = s.x;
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
  void step(vec3 c) {
    if (spot.empty()) init();
    if (tick++ % 30) return;
    int n = 0;
    for (auto &v : cars.v) n += v.on;
    for (size_t i = 0; i < spot.size(); i++) {
      const Spot &s = spot[i];
      Held &h = held[i];
      float d = len(flat(vec3{s.x, 0, s.z} - c));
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
      } else if (vec3 p; d < 125 && n < VEH_MAX - 12 && place(s, p)) {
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
