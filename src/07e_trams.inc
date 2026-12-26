// ---- trams -------------------------------------------------------------------
// The trams of Melbourne. They run all over the city all the time, whoever is near. Each is a solid of the World that moves, so everything that stops at a wall
// stops at a tram; this file says how fast that wall moves. They look out for people and vehicles themselves. The code is in 16_traffic/09_trams.inc.
struct Trams {
  static constexpr float TOP = 10.5f, GO = 1.05f, SLOW = 1.3f, HARD = 3.2f, ROOF = 3.24f;  // speed, acceleration, usual braking, emergency
  struct Tram {
    int line = 0, run = 0, sol = -1;
    float s = 0, v = 0, dwell = 0, door = 0, blocked = 0, bell = 0, joint = 0;  // s: middle of the tram along its run. dwell: seconds left at a stop
    size_t stop = 0;                                                            // the next one
    vec3 p, f{1, 0, 0};                                                         // f: the way it goes
    float yaw = 0, pitch = 0;                                                   // of the body, which does not turn round at the end of the line
    bool back = false, go = false, brake = false;  // back: it runs with its other end in front. go: it has made up its mind to cross the junction ahead
    int foe = -1;                                  // what is in the way, see Traffic::Ob
    float quiet[NPC_ALL + SEATS] = {};
  };
  std::vector<Tram> t;
  // Where the track lies under the path of a car across a junction.
  struct Meet {
    int line, run;
    float s0, s1, a0;
  };  // stretch of the run, and how far along the path the track begins
  std::vector<std::vector<Meet>> meet;  // for every lane of gMap
  bool power = true;                    // off: they come to rest where they block no junction
  bool ready = false;

  void step(float dt);
  void relay() { ready = false; }  // the tracks are others now
  void write(Snap &s) const;
  vec3 velocity(int solid) const {  // of the tram that this solid of the World is; 0 for anything else
    for (auto &q : t)
      if (q.sol == solid) return q.f * q.v;
    return {0, 0, 0};
  }
  const Tram *under(vec3 p) const {  // the one on whose roof p is
    for (auto &q : t) {
      const vec3 d = p - q.p;
      if (fabsf(d.y - ROOF) < .4f && fabsf(dot(d, q.f)) < TRAM_L && fabsf(-d.x * q.f.z + d.z * q.f.x) < TRAM_W + .2f) return &q;
    }
    return nullptr;
  }
  const Tram *of(int solid) const {
    for (auto &q : t)
      if (q.sol == solid) return &q;
    return nullptr;
  }
  // Will a tram be on the track under this path within the next seconds? s: how far along it he is, before it if negative.
  // in: only one that is there already. how: metres until the path meets the track
  bool comes(int lane, float s, bool in, float *how) const {
    if (lane >= (int)meet.size()) return false;
    for (const Meet &m : meet[lane]) {
      if (s > m.a0) continue;  // already on the track: out of the way with him
      for (auto &q : t) {
        if (q.line != m.line || q.run != m.run || q.s - TRAM_L > m.s1 + 1) continue;
        const float d = m.s0 - q.s - TRAM_L;
        if (d < 1.5f || (!in && q.v > .6f && d < 5 + q.v * 4.5f)) {
          *how = m.a0 - s;
          return true;
        }
      }
    }
    return false;
  }
  // Will one be at p, or pass it, within so many seconds?
  bool near(vec3 p, float secs) const {
    for (auto &q : t) {
      const vec3 d = p - q.p;
      const float x = dot(d, q.f);
      if (fabsf(d.y) < 4 && fabsf(-d.x * q.f.z + d.z * q.f.x) < TRAM_W + .7f && x > -TRAM_L - .5f && x < TRAM_L + .8f + q.v * secs) return true;
    }
    return false;
  }

 private:
  void init();
  void place(Tram &q);
  float ahead(Tram &q, float reach, float &vl) const;
  void strike(Tram &q, float dt);
};
static Trams trams;
