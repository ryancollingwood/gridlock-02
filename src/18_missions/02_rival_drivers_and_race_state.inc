// Somebody at the wheel of a mission car. Far from every player, where the streets are not loaded, the car glides along its route instead of being simulated, and
// one that is stuck out of sight gets free the same way. With several players somebody may be watching from farther than one player would be: then a stuck car
// waits until nobody sees it, but not for ever, because a job may depend on it.
struct Driver {
  Pilot ai;
  std::vector<vec3> way;
  size_t k = 0;
  bool ghost = false;
  float v = 0, ghostT = 0, still = 0;
  int tick = 0;
  bool land = true;
  static constexpr float PATIENCE = 15;
  static bool loaded(vec3 p) {
    for (auto &t : W.tile)
      if (t->state == Tile::LIVE && t->dist(p) <= 0) return true;
    return false;
  }
  void drive(Vehicle &c, vec3 goal, vec3 goalV, float top, bool rude, float dt) {
    if (c.wrecked) {
      c.in = VehCtl();
      return;
    }
    float d = awayFromSeats(c.p);  // nobody may see him glide
    if (tick++ % 20 == 0) land = loaded(c.p) && loaded(c.p + c.fwd() * 12);
    if (c.health < .15f) c.health = .15f;
    if (!ghost) {
      if (c.mode != VM_SIM) c.mode = VM_SIM;
      c.engine = true;
      c.in = ai.drive(c, goal, goalV, top, rude, dt);
      still = fabsf(c.speed()) < 1.2f && top > 3 ? still + dt : 0;
      bool flipped = c.up().y < .3f;
      bool stuck = (still > 5 && d > 40) || (flipped && d > 30 && still > 2);
      if (stuck && gTaken > 1 && still < PATIENCE) stuck = tick % 10 == 0 && unseen(c.p);
      if (d > 175 || !land || stuck) {
        ghost = true;
        ghostT = still > 2 ? 2.5f : 0;
        way = gMap.route(c.p, goal, c.fwd());
        k = 0;
        v = std::max(6.f, std::min(top, len(c.v)));
        still = 0;
      }
      return;
    }
    ghostT -= dt;
    c.mode = VM_PARKED;
    c.in = VehCtl();
    if (way.size() < 2 || k + 1 >= way.size()) {
      if (len(flat(goal - c.p)) > 25 && tick % 60 == 0) {
        way = gMap.route(c.p, goal, c.fwd());
        k = 0;
      }
      if (way.size() < 2) {
        ghost = false;
        return;
      }
    }
    v = damp(v, std::min(top, 17.f) * .85f, 1, dt);
    float go_ = v * dt;
    while (k + 1 < way.size()) {
      vec3 e = way[k + 1] - c.p;
      float L = len(e);
      if (L > go_) {
        c.p += e * (go_ / L);
        c.q = qlerp(c.q, qbasis(norm(e), {0, 1, 0}), 1 - expf(-8 * dt));
        c.v = norm(e) * v;
        break;
      }
      c.p = way[k + 1];
      go_ -= L;
      k++;
    }
    c.w = {0, 0, 0};
    if (tick % 20 == 0 && d < 160 && ghostT <= 0 && land) {
      bool room = true;
      for (auto &o : cars.v)
        if (o.on && o.id != c.id && len(o.p - c.p) < 5.5f) room = false;
      if (room) {
        ghost = false;
        c.p.y = W.ground(c.p.x, c.p.z, c.p.y + 1).y + .05f;
        c.mode = VM_SIM;
        ai.reset();
      }
    }
    if (tick % 400 == 0) {
      way = gMap.route(c.p, goal, c.fwd());
      k = 0;
    }
  }
};

struct Race {
  struct Foe {
    int slot, at = 1, place = 0;
    float top, idle = 0;  // idle: for so long he has not moved
    Driver d;
    bool in = false;
  };
  std::vector<vec3> gate;
  std::vector<Foe> foe;
  int at = 1, laps = 1, home = 0, place = 1;
  float t = 0, count = 3.6f, R = 10, liftT = 8;
  bool over = false;
  struct Mark {
    vec3 p, d;
    int at;
  };
  // With several players: see 11_races_together.inc. Each of them has his own of what is above.
  struct Racer {
    int seat, slot, at = 1, place = 0, veh = -1;
    float t = 0, off = 0, roof = 0, hp = 0;  // t: his time at the line. off, roof: for so long he has been without wheels, or on his roof
    bool in = false, out = false;            // over the line; killed or arrested on the way
    bool gone = false;                       // has left the city: somebody else may sit in his seat
    std::vector<Mark> trail;
  };
  std::vector<Racer> racer;
  int contest = -1;   // what they race for, numbered as in Missions::Invitation
  float left = 600;   // seconds until it ends without those who are still on the way
  std::vector<Mark> trail;  // where the player drove, every eight meters, and the gate he was heading for
  vec3 g(int i) const { return gate[i % gate.size()]; }
  int last() const { return laps > 1 ? (int)gate.size() * laps : (int)gate.size() - 1; }
  float along(int i, vec3 p) const { return i * 1000.f - std::min(999.f, len(flat(g(i) - p))); }  // how far somebody is who makes for gate i
};

