// ============================================================================
//  14. THE PLAYER
//     On foot, in the water, climbing, fighting, getting into and out of
//     things, being knocked over. Owns every mode except skating itself, and
//     every change from one mode to another.
// ============================================================================

static Look crewOf(const Vehicle &c) {
  if (c.s().cls == VC_CAR) return crewLook(c.gen, c.driver);
  VehS o;
  o.gen = c.gen;
  o.kind = (int16_t)c.kind;
  o.driver = (int8_t)c.driver;
  o.col = c.col;
  return driverLook(o);
}  // the person seen at the controls, for when he is pulled out
struct Player {
  // ---- state ----
  enum Act { A_MOVE, A_AIR, A_LAND, A_ROLL, A_CLIMB, A_VAULT, A_FENCE, A_HIT };
  enum Stage { S_WALK, S_SMASH, S_OPEN, S_PULL, S_IN, S_OUT };
  struct Ledge {
    vec3 edge, n, land;
    float h = 0;
    int car = -1;
    bool over = false;
  };
  Look look = skaterLook();
  Skel sk, loc, from;
  float mixT = 1, mixD = 0;
  Rng r{5150};  // sk: this tick's body; loc: the same in the frame of the player; from: what we are blending away from
  Act act = A_MOVE;
  const Clip *clip = nullptr;
  float clock = 0, actT = 0, actD = 0, sinceMode = 0, deckBuf = 0, shake = 0, phase = 0, vy = 0, visY = 0, lean = 0, acc = 0, idleT = 0, footL = 0, footR = 0,
        airT = 0, airTop = 0, windedT = 0, aimW = 0, kick = 0, fireT = 0, holdT = 0, flashT = 0, fadeT = 0, dip = 0, heldT = 0, poleT = 0, poleS = 0;
  vec3 hv, heldP;
  bool ground = true, queued = false, struck = false, board = true, sneaking = false;
  int combo = 0, idleClip = -1, plat = -1;
  uint32_t platGen = 0;
  vec3 platP, slope{0, 1, 0};
  Ledge lg;
  vec3 climb0;
  Ragdoll rag;
  int ignoreCar = -1;
  float ignoreT = 0;
  Stage stage = S_WALK;
  int target = -1;
  float stT = 0, side = 1, wire = 0, sitD = .48f;
  vec3 st0;
  bool jacked = false;
  VehMode oldMode = VM_PARKED;
  struct Alarm {
    int id = -1;
    uint32_t gen = 0;
    float t = 0;
  } alarm;
  vec3 well{-33, 0, -1};
  int wellT = 0;  // where nothing was wrong with him a moment ago, and a counter: see Game::sane
  int nearVeh = -1;  // nearVeh: something he could get into from here, for the HUD. sitD: how long climbing in takes
  int lockNpc = -1, lockCar = -1;
  vec3 aimDir{1, 0, 0}, aimAt, camEye;
  bool aiming = false, lookBack = false;
  float turn = 0,
        mouseT = 0;  // aimAt: the point being aimed at; camEye: written by the camera; turn: aiming with the keys alone, left and right turn the camera

  static float axis(const Input &in, Key a, Key b) { return (in.down[a] ? 1.f : 0) - (in.down[b] ? 1.f : 0); }
  vec3 base() const { return gSeat->hero.p + vec3{0, visY, 0}; }
  Skel world(const Skel &l) const { return moved(l, {0, 0, 0}, 0, base() + slide, gSeat->hero.yaw); }
  void blend(float d) {
    from = loc;
    mixT = 0;
    mixD = d;
  }
  vec3 slide;  // where the body is still seen, relative to where he is
  void shift(vec3 p) {
    slide += gSeat->hero.p - p;
    gSeat->hero.p = p;
  }  // elsewhere at once, but the body is seen to slide there
  void go(Act a, float d = 0, float b = .12f) {
    act = a;
    actT = 0;
    actD = d;
    blend(b);
  }
  void mode(PMode m) {
    gSeat->hero.mode = m;
    sinceMode = 0;
    deckBuf = 0;
  }

  // ---- changing over from one way of getting about to another ----
  void place(vec3 p, float yaw) {
    gSeat->hero.p = p;
    gSeat->hero.p.y = floorAt(p, p.y + .5f);
    gSeat->hero.v = hv = {0, 0, 0};
    gSeat->hero.yaw = yaw;
    vy = visY = 0;
    ground = true;
    plat = -1;
    phase = 0;
    footL = footR = 0;
    lean = acc = 0;
  }
  void face(float yaw) { gSeat->hero.yaw = yaw; }
  void lookAlong(vec3 d) { gSeat->hero.look = d; }  // where the camera points, once a tick
  void followBoard() {
    gSeat->hero.p = gSeat->sk8->pos;
    gSeat->hero.v = gSeat->sk8->vel;
    gSeat->hero.yaw = gSeat->sk8->yaw;
  }  // while he skates, Skater knows where he is
  // Is anybody in this vehicle or on his way into it?
  static bool anyone(int car) { return rides(car) || wanted(car); }
  static bool rides(int car) {
    for (const Seat &s : seats())
      if (s.hero.veh == car) return true;
    return false;
  }
  static bool wanted(int car) {
    for (const Seat &s : seats())
      if (s.player->target == car) return true;
    return false;
  }
  void pretendAt(vec3 p) { gSeat->hero.p = p; }  // for everything that keeps to his surroundings; nothing else about him changes
  // On a guest's computer: everything as the host has it.
  void mirror(const Hero &h) { gSeat->hero = h; }
  void toFoot(vec3 p, float yaw) {
    mode(PM_FOOT);
    slide = {0, 0, 0};
    if (gSeat->hero.veh >= 0 && cars.v[gSeat->hero.veh].driver == gSeat->driver()) {  // taken out of it by a job, say: nobody sits there any more
      cars.v[gSeat->hero.veh].driver = DR_NONE;
      cars.v[gSeat->hero.veh].in = VehCtl();
    }
    gSeat->hero.veh = -1;
    place(p, yaw);
    act = A_MOVE;
    actT = 0;
    clip = nullptr;
    aiming = false;
    aimW = 0;
    mixD = 0;
    loc = solveBody(moveBody({0, 0, 0}, 0, Move(), look, clock));
    sk = world(loc);
  }
  void toBoard() {
    float v = std::min(len(flat(gSeat->hero.v)), 7.f);
    mode(PM_BOARD);
    board = true;
    aiming = false;
    aimW = 0;
    gSeat->sk8->respawn(gSeat->hero.p, gSeat->hero.yaw);
    gSeat->sk8->vel = yawDir(gSeat->hero.yaw) * std::max(v, 1.2f);
    gSeat->sk8->fade = 1;
    gSeat->sk8->pushT = .10f;
    gSeat->sk8->manDead = true;
    snd.play(SX_LAND, .4f);
  }  // SHIFT still held from the sprint is no manual
  void leaveBoard() {
    vec3 v = flat(gSeat->sk8->vel);
    float y = gSeat->sk8->yaw;
    Skel k = gSeat->sk8->sk;
    gSeat->hero.v = v;
    toFoot(gSeat->sk8->pos, y);
    hv = v;
    board = true;
    loc = moved(k, gSeat->hero.p, y, {0, 0, 0}, 0);
    blend(.28f);
    snd.play(SX_CATCH, .6f);
  }
  // Straight into the seat; the harness and missions use it.
  void enter(int i) {
    Vehicle &c = cars.v[i];
    if (isOther(c.driver)) gEvents.push(EV_JACK, c.p, 0, i, gSeat->driver());
    target = i;
    takeWheel();
    wire = 0;
  }
  void takeWheel() {
    Vehicle &c = cars.v[target];
    c.stolen = true;
    c.driver = gSeat->driver();
    c.mode = VM_SIM;
    c.lane = -1;
    c.locked = false;
    c.in = VehCtl();
    gSeat->hero.veh = target;
    mode(c.s().cls == VC_CAR ? PM_CAR : PM_BIKE);
    wire = c.engine || c.s().cls == VC_BICYCLE ? 0 : .5f;
    c.engine = c.s().cls != VC_BICYCLE;
    if (wire > 0) snd.play(SX_START, .7f);
    act = A_MOVE;
    aiming = false;
    aimW = 0;
    gEvents.push(EV_ENTER, c.p, jacked, target, gSeat->driver());
    jacked = false;
    target = -1;
  }
  void exit() {
    if (gSeat->hero.veh >= 0) beginExit();
  }
  // Knocked off his feet, or off whatever he was riding. v: speed of the body in the world.
  void thrown(vec3 v, vec3 spin = {0, 0, 0}, int skip = -1) {
    if (gSeat->hero.mode == PM_RAGDOLL && rag.upT < 0) {
      rag.hit(rag.p[J_CHEST], v - rag.vel());
      return;
    }
    if (gSeat->hero.veh >= 0) {
      Vehicle &c = cars.v[gSeat->hero.veh];
      c.driver = DR_NONE;
      c.in = VehCtl();
      skip = gSeat->hero.veh;
      gSeat->hero.veh = -1;
    }
    if (gSeat->hero.mode == PM_ENTER) stopEnter();
    if (gSeat->hero.mode == PM_BOARD) {
      sk = gSeat->sk8->sk;
      gSeat->sk8->cb = Combo();
      board = true;
    }
    rag.start(sk, v, spin, skip);
    mode(PM_RAGDOLL);
    aiming = false;
    aimW = 0;
    plat = -1;
    snd.play(SX_THUD, .6f);
    if (len(v) > 5) snd.play(SX_SHOUT, .5f);
  }

