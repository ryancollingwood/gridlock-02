// ---- traffic -----------------------------------------------------------------
// Everybody who drives in the neighbourhood is an Agent that follows the lanes of gMap. The ones close to the player also hold a slot in `cars`, on rails, so
// that they can be hit, stolen and heard; the rest exist only here and are handed to the vehicle renderer as extra VehS, so a car looks the same on both sides
// of that border and the streets stay full as far as one can see. Parked cars work the same way: every legal space has its car for good, and only the nearest
// ones are real. The code is in 16_traffic.
struct Traffic {
  static const int AG = 980,
                   FAR_N = 30 * 29;  // agents, fewer than 1000 because of Ob::who; far records kept, 30 a second for as long as a replay can reach back
  static const int WALKER = 3000, TRAM = 4000, FIXED = 5000;  // where the numbers of Ob::who begin
  // What the number in Ob::who, Hit::who and Agent::foe stands for.
  static bool isCar(int who) { return who >= 1000 && who < 2000; }          // in `cars`, on nobody's rails
  static bool isPerson(int who) { return who >= 2000 && who < TRAM; }       // passers-by and players on foot
  static bool isWalker(int who) { return who >= WALKER && who < TRAM; }     // players on foot
  static bool isTram(int who) { return who >= TRAM && who < FIXED; }
  static bool isFixed(int who) { return who >= FIXED; }                     // what a level has put there
  static int agents() { return slotsFor(560, 60, AG); }  // so many of them are in use
  static int keep() { return 14 + 2 * (gTaken - 1); }  // slots of `cars` left to others
  static constexpr float SIGHT = 300, GONE = 330, INF = 1e9f;
  static const uint32_t PARKED = 0x40000000;               // agents appear in the open no nearer than SIGHT; PARKED + index is the gen of a parked car
  enum Stage : uint8_t { T_DRIVE, T_HIT, T_BACK, T_LEAVE };  // on the lane; knocked off it, physics has the car; steering back to it; turning round or
                                                             // backing out of a street that a level has closed
  enum Halt : uint8_t { H_NONE, H_BUS, H_FARE, H_GOODS };  // bus stop; a cab letting somebody in or out; a van double-parked with its hazards on
  struct Agent {
    bool on = false;
    uint8_t kind = 0;
    Stage st = T_DRIVE;
    Halt halt = H_NONE;
    int8_t drv = DR_CIVIL;
    uint32_t gen = 0;
    vec3 col;
    int car = -1;  // car: slot in cars, or -1
    int plan[4] = {-1, -1, -1, -1}, back[2] = {-1, -1};
    float s = 0, v = 0, acc = 0, want = 0;  // plan: this lane and the next three pieces of the way. s: front axle along plan[0]. want: acceleration asked for
    vec3 F, T, p, dir{1, 0, 0};
    float lat = 0, latV = 0, latT = 0, steer = 0, odo = 0;  // front and rear axle on the road, middle of the body, heading. lat: how far the front axle is
                                                            // right of the lane's middle, latT: where it should be
    float pace = 1, head = 1.2f, s0 = 2, A = 2, off = 1,
          rude = 0;  // share of the speed limit, headway, standing gap, acceleration, distance kept from the stop line, 0 polite .. 1 cab driver on a bad day
    float wait = 0, slow = 0, clear = 0, give = 0, honk = 0, panic = 0, way = 0, haltT = 0, haltS = 0, haltLat = 0, mindT = 0, sigT = 0, dive = 0, diveV = 0,
          roll = 0, tm = 0, age = 0, quiet = 0, back_ = 0, lastBack = 0, push = 0, asked = 0;
    int askLane = -1, haltLane = -1, sig = 0,
        foe = -1;  // wait: seconds held up by something other than a light; slow: seconds in this queue, red lights included; clear: a siren is behind him and
                   // he makes room by going on over the crossing, give: he stops short of it because one is coming from the side; way: seconds left of making
                   // way; back_: metres still to reverse; push: somebody in front needs him to back up, or behind him, when he backs out, to roll forward;
                   // askLane: stuck and asking to be let into that lane; shut: somebody is in the way of moving over; foe: what is in front, see Ob
    uint32_t ticket = 0;
    long at = 0;
    int lights = 0;
    bool shut = false, run = false, limp = false, late = false, vacant = false;
    vec3 fear;  // at: tick of the last move    // ticket: order of entering the junction; run: going through on this yellow; late: the brakes are on
    float cd[3] = {};
    int turnTo = -1;             // T_LEAVE: the lane he turns round into, -1: he backs out
    int8_t gear = 1;             // and which way he goes just now
    bool tried = false;          // there was no room to turn round
    uint8_t hid = 0;             // for how many looks nobody has seen him: somebody behind a lamp post is not gone yet
    char why = 0;  // why: what the junction in front makes him wait for: l the light, x no room beyond it, c somebody crossing, y right of way (for tests).
                   // held: distance to the car ahead, the junction, anything else (for tests)
  };
  struct Ob {
    vec3 p, f, v;
    float hx, hz;
    int who, next;
  };  // something solid on or near the road, as a box. who: agent index, 1000 + slot in cars, 2000 + pedestrian, WALKER + seat a player on foot, TRAM + tram,
      // FIXED + number of an edit
  struct Geo {
    bool line = true, level = true;
    vec3 d;
    std::vector<vec3> t;
    std::vector<float> lim;
    float vmin = 99, pr = 0, early = 0, ease = 1;
    int from = -1;
    bool shut = false;
    std::vector<int> over;
  };  // per lane: straight, flat, its direction, tangents and speed limits at its points, lowest limit, right of way, and for links the lane they leave. shut:
      // nobody drives there: it lies over another road's lane, or is a turn that would only hold others up; ease: how well the traffic gets away at the end of
      // it, 1 as usual; early: how much sooner than at its end one has to stop because a path across the junction cuts the corner; over: lanes of another road
      // that this one crosses at a flat angle without a junction
  struct Clash {
    int o;
    float a0, a1, b0, b1;
    bool merge;
  };  // where another path across the junction comes too close: stretch of this one, stretch of the other. merge: side by side for a while, not across
  struct Spot {
    vec3 p;
    float yaw = 0;
    int8_t kind = -1;
    bool locked = false;
    vec3 col;
    int car = -1;
    float gone = -INF;
  };  // a parking space and the car in it; gone: when that car was taken away
  struct FarS {
    vec3 p;
    float v, yaw, pitch, odo;
    uint32_t gen;
    int lights;
    uint8_t kind, r, g, b;
  };
  struct Ask {
    int lane, who;
    float s;
  };
  struct Act {
    int lane;
    float want;
  };
  struct Hit {
    float d = INF, v = 0;
    int who = -1;
  };
  std::vector<Agent> ag;
  std::vector<Geo> geo;
  std::vector<std::vector<Clash>> clash;
  std::vector<std::vector<float>> stops;
  std::vector<Spot> spot;
  std::vector<std::vector<int>> spotBin;
  std::vector<Act> act;
  std::vector<Ask> asks;
  std::vector<int> ord, near_;
  std::vector<int> lo, hi, touched;  // ord: agents by lane and distance; lo..hi: the part of it on each lane
  std::vector<Ob> ob;
  // What a level has put on or beside the lanes and tracks, cut into pieces that a driver can judge. down: it has been knocked over.
  struct Thing {
    Ob o;
    vec3 at;
    int prop;  // PropKind, or -1
    bool down;
  };
  std::vector<Thing> fixed;
  struct Narrow {
    int lane;
    float s0, s1;
  };
  std::vector<Narrow> narrow;  // stretches of lanes where a car does not get past without leaving the lane
  std::vector<char> barred;  // for each parking space: something stands in it
  std::vector<Thing> fixedWas;     // as it was when lanes were last closed
  std::vector<Closures::Bar> bars;  // where things of the level leave no way past
  std::vector<char> cityShut;       // Geo::shut without a level
  int fixedAt = 0, cityAt = -1;
  size_t goneAt = 0;
  std::vector<int> cell;
  std::vector<std::vector<FarS>> rec;
  std::vector<float> recT;
  long recN = 0;
  struct Stray {
    int car;
    uint32_t gen;
    float t;
  };
  std::vector<Stray> stray;
  uint32_t slot[VEH_MAX] = {};  // gen of the car this module put in each slot of `cars`, 0 for other people's
  Rng r{313};
  long tick = 0;
  uint32_t tickets = 0;
  struct Round {
    vec3 last{1e6f, 0, 0}, mid{1e6f, 0, 0}, spotMid{1e6f, 0, 0};
  } round[SEATS];  // for each player: where he was a tick ago, when the lanes in reach were last listed, and when the parking spaces were
  float actT = 0, jam = 0, hum = 0, hornAt = 0, clock_ = 0, ease = 1;
  uint32_t thin = 0;  // the players in a race, a bit for each seat: there is little traffic around them
  bool ready = false;
  int kerb = 0;  // ease: share of the usual traffic, set by a running job every tick. clock_: the time the drivers live in; behind gTime while the streets are
                 // being filled. kerb: parked cars close enough to want a slot
  float px_[32] = {};
  vec3 pp[32], pd[32];
  int pn = 0;
  std::vector<int> cand;

  void init();
  void step(float dt);  // around all players
  void relay();  // the roads are others now: everybody who was on them has gone, and the streets fill anew
  bool respot();  // the land beside the roads is another now: relay() if there are other places to park, for they are known by their numbers
  void heed() {  // closes and opens lanes at once after a change of the level, for whoever asks before the next tick
    if (ready && (gLevel.on || !fixed.empty())) placed();
  }
  void restart() { round[0].last.x += 1e6f; }  // the streets are laid out anew
  // For the police and the missions: take a car out of traffic for good (it keeps its driver and becomes VM_SIM), or give a VM_SIM car with a driver back to
  // it. The second returns false when it does not stand on a lane.
  void release(int car);
  bool adopt(int car, bool steer = false);
  bool fetch(int car);
  void sweep(vec3 p, float R);  // adopt: takes over a car with its driver, steer: also one that stands askew; fetch: somebody on foot takes what stands about;
                                // sweep: nobody within R of p any more, for places nobody can see
  FarS farOff(const Agent &a) const;  // as the distant traffic is written down
  void placed();
  void nearby();                       // lists the parking spaces around the players anew if they have moved
  int count(int *moving = nullptr) const {
    int n = 0, m = 0;
    for (auto &a : ag)
      if (a.on) {
        n++;
        m += a.v > 1;
      }
    if (moving) *moving = m;
    return n;
  }

 private:
  friend struct TrafficTest;
  friend struct AmbientTest;
  void reset();
  void settle(const Seat &s);
  static float ahead(vec3 p, float t);
  static bool his(int foe);
  void survey();
  void melKerbs();
  static bool tramStreet(const Lane &l) { return cellLand() && !l.link && gMap.road[l.road].kind == RK_AVENUE; }  // see RoadMap::lay
  static bool carFree(const Road &q);
  static bool kerbLane(const Lane &l) { return (keepLeft() ? l.left : l.right) < 0; }
  static float toKerb(float d) { return keepLeft() ? -d : d; }  // metres towards the kerb, as an offset to the right
  void coverage(bool now = false);
  void eval(int id, float s, vec3 &p, vec3 &d) const;
  void along(const Agent &a, float ds, vec3 &p, vec3 &d) const;
  void sort();
  void obstacles();
  float narrowIn(int lane, float s) const;
  void closeLanes();
  void barsOf(int lane);
  bool trapped(const Agent &a) const;
  bool clean(const Agent &a) const { return a.car < 0 || (!cars.v[a.car].mission && !cars.v[a.car].stolen); }
  bool circle(int i, int foe) const;
  bool fits(int i, vec3 c, vec3 f, float pad) const;
  bool bumps(int i, vec3 from, vec3 was) const;
  void backStep(Agent &a, float ds) const;
  int wayBack(const Agent &a, bool &free) const;
  bool leave(int i);
  void leaving(int i, float dt);
  void turnRound(int i, float dt);
  void backOut(int i, float dt);
  void setOff(Agent &a, int lane, float s);
  int leadsTo(int lane) const;
  bool quiet(int link, int bold) const;
  bool blocked(vec3 p, vec3 f, float hx, float hz) const;
  void refill();
  float density(int lane) const;
  int kindFor(int lane);
  bool put(int lane, float s, bool open);
  void drop(Agent &a);
  int pick(const Agent &a, int lane);
  void extend(Agent &a, int from);
  void think(int i);
  void ponder(int i, float dt);
  void move(int i, float dt);
  void stand(Agent &a);
  bool beside(const Agent &a, float lat, bool fast = false);
  float space(const Agent &a, int me, float way, int *who = nullptr, float side = .25f) const;  // side: how far he keeps from what he passes
  Hit probe(const Agent &a, float lat, float margin);
  float junction(Agent &a, float &hold);
  void gather_(const Agent &a, float reach);
  bool change(int i, int to, float gain);
  void promote();
  void sync(int i, float dt);
  void crashed(int i, float dt);
  bool rejoin(Agent &a);
  void getOut(Agent &a, int mood);
  void parked();
  void hear();
  void blow(Agent &a, float loud);
  void record();
  float rearOf(const Agent &a) const { return VEH[a.kind].axF + VEH[a.kind].half.x; }
  float noseOf(const Agent &a) const { return VEH[a.kind].half.x - VEH[a.kind].axF; }
  static bool seen(vec3 p, float reach = INF);
  static bool seenBy(const Seat &s, vec3 p, float reach);
  static uint8_t b8(float x) { return (uint8_t)clampf(x * 255 + .5f, 0, 255); }
};
static Traffic traffic;
