// ---- who sits where ----
static void whereabouts() {  // tells the city whom to load for
  W.all.clear();
  if (gTaken == 1) return;
  for (Seat &s : seats()) W.all.push_back({s.hero.p, s.hero.v});
  for (Seat &s : seats())  // where he will wake up: loaded while he lies there, or everybody would have to wait for it
    if (s.hero.dead || s.hero.busted) W.all.push_back({Player::refuge(s.hero.p, s.hero.busted).p, {0, 0, 0}});
  if (missions.invitation.m >= 0) W.all.push_back({missions.invitation.at, {0, 0, 0}});  // where the next job starts
  for (const Seat &s : seats())
    if (const int m = missions.worker[s.no()].soon; m >= 0) W.all.push_back({missions.whereIs(m), {0, 0, 0}});
}
// Lets one more person in, on foot near p. Returns the seat, or nullptr when all are taken.
static Seat *sitDown(vec3 p) {
  int i = 1;
  while (i < SEATS && gSeats[i].here) i++;
  if (i == SEATS) return nullptr;
  Seat &s = gSeats[i];
  const Turn turn(s);
  s.here = true;
  s.player->pretendAt(p);
  if (gTaken == 1 && missions.job.cur >= 0) missions.job.crew = 1, missions.job.boss = 0;  // whoever was alone goes on with his job by himself
  gTaken = std::max(gTaken, i + 1);
  whereabouts();
  if (!tileReady(p)) W.stream(p, {0, 0, 0}, true);
  s.player->look = playerLook(i);
  s.player->well = p;
  s.player->toFoot(Player::freeNear(p, p.y + 1), 0);
  s.player->board = true;
  return &s;
}
// He leaves the city. His car stays, and a job goes on without him.
static void standUp(Seat &s) {
  if (s.front() || !s.here) return;
  const uint32_t bit = 1u << s.no();
  {
    const Turn turn(s);
    const Job *j = missions.jobOf(s);
    places.dipLeft(j ? j->crew : 0);  // first: it may put him into another car
    if (s.hero.mode == PM_ENTER) s.player->stopEnter();
    if (s.hero.veh >= 0) {
      Vehicle &c = cars.v[s.hero.veh];
      if (c.driver == s.driver()) c.driver = DR_NONE, c.in = VehCtl();
    }
    police.clear();
    *s.player = Player();
    *s.sk8 = Skater();
    *s.moments = Moments();
  }
  places.visitor[s.no()] = Visitor();
  places.freebie &= ~bit;
  for (Job &j : missions.jobs) {
    j.crew &= ~bit;
    for (auto &q : j.race.racer) q.gone |= q.seat == s.no();
  }
  missions.worker[s.no()] = Missions::Worker();
  missions.invitation.yes &= ~bit;
  if (missions.invitation.by == s.no()) missions.invitation.off = true;
  Seat blank;
  std::swap(blank.player, s.player);
  std::swap(blank.sk8, s.sk8);
  std::swap(blank.moments, s.moments);
  s = blank;
}

// ---- what is read live and is not in a Snap ----
// The front of a Snap: everything about the player who looks on.
struct HeadS {
  alignas(Snap) uint8_t b[offsetof(Snap, npc)];
  HeadS() {
    static const Snap none;
    from(none);
  }
  void from(const Snap &s) { memcpy(b, (const void *)&s, sizeof b); }
  void to(Snap &s) const { memcpy((void *)&s, b, sizeof b); }
};
// The player whose turn it is, as Game::tick writes him into a Snap. The rest of s is left alone.
static void portrait(Snap &s) {
  static const HeadS none;
  none.to(s);
  s.t = gTime;
  s.hour = gEnv.hour;
  if (gSeat->hero.mode == PM_BOARD) gSeat->sk8->write(s);
  gSeat->player->write(s);
}
// The rest of what one player's cameras and HUD need to know about him.
struct SelfS {
  HeadS head;
  Hero him;
  float rain = 0, wet = 0, fog = 0;
  // Player
  int act = 0, target = -1, nearVeh = -1;
  bool lockN = false, lockC = false, aiming = false, lookBack = false;
  float aimW = 0, kick = 0, fadeT = 0, turn = 0;
  vec3 aimAt;
  // Skater
  int st = 0, stance = 1, tow = -1, towCan = -1, mult = 0, bannerKind = 0;
  Big score = 0, best = 0;
  bool vert = false, manual = false, charging = false, popped = false, combo = false;
  float fade = 1, shake = 0, bal = 0, mBal = 0, crouch = 0, bannerT = 9, base = 0, timer = 0;
  // his vehicle
  vec3 v;
  float health = 1, hitT = 9;
  bool wrecked = false, siren = false;
  // Places
  uint32_t there = 0;  // what lies about and has not been taken, a bit for each of PICKS
  uint64_t tapes = 0, jumps = 0;
  uint32_t beaten = 0;
  float shut[SPRAY_N] = {}, dip = -1;
  bool filmed = false;
  vec3 film;

  // The player whose turn it is. s: scratch
  void take(Snap &s) {
    portrait(s);
    head.from(s);
    him = gSeat->hero;
    rain = gEnv.rain, wet = gEnv.wet, fog = gEnv.fog;
    const Player &p = *gSeat->player;
    act = p.act, target = p.target, nearVeh = missions.reach(missions.wantedCar()) ? missions.wantedCar() : p.nearVeh;
    lockN = p.lockNpc >= 0, lockC = p.lockCar >= 0, aiming = p.aiming, lookBack = p.lookBack;
    aimW = p.aimW, kick = p.kick, fadeT = p.black(), turn = p.turn, aimAt = p.aimAt;
    const Skater &k = *gSeat->sk8;
    st = k.st, stance = k.stance, tow = k.tow, towCan = k.towCan, mult = k.cb.mult, bannerKind = k.bannerKind;
    score = k.score, best = k.best;
    vert = k.vert, manual = k.manual, charging = k.charging, popped = k.popped, combo = k.cb.on;
    fade = k.fade, shake = k.shake, bal = k.bal, mBal = k.mBal, crouch = k.crouch, bannerT = k.bannerT, base = k.cb.base, timer = k.cb.timer;
    if (him.veh >= 0) {
      const Vehicle &c = cars.v[him.veh];
      v = c.v, health = c.health, hitT = c.hitT, wrecked = c.wrecked, siren = c.siren;
    }
    const Visitor &m = places.my();
    there = 0;
    for (int i = 0; i < PICK_N; i++) there |= (uint32_t)(places.back[i] <= 0) << i;
    tapes = m.tapeBits(), jumps = m.jumpBits(), beaten = m.beaten;
    std::copy(places.shut, places.shut + SPRAY_N, shut);
    dip = m.dipT;
    filmed = m.camOn, film = m.camOn ? m.camAt : him.p;
  }
  void give() const {
    gEnv.rain = rain, gEnv.wet = wet, gEnv.fog = fog;
    Player &p = *gSeat->player;
    p.mirror(him);
    p.act = (Player::Act)act, p.target = target, p.nearVeh = nearVeh;
    p.lockNpc = lockN ? 0 : -1, p.lockCar = lockC ? 0 : -1, p.aiming = aiming, p.lookBack = lookBack;
    p.aimW = aimW, p.kick = kick, p.fadeT = fadeT, p.turn = turn, p.aimAt = aimAt;
    Skater &k = *gSeat->sk8;
    k.st = (SkState)st, k.stance = stance, k.tow = tow, k.towCan = towCan, k.cb.mult = mult, k.bannerKind = bannerKind;
    k.score = score, k.best = best;
    k.vert = vert, k.manual = manual, k.charging = charging, k.popped = popped, k.cb.on = combo;
    k.fade = fade, k.shake = shake, k.bal = bal, k.mBal = mBal, k.crouch = crouch, k.bannerT = bannerT, k.cb.base = base, k.cb.timer = timer;
    k.pos = him.p, k.vel = him.v, k.yaw = him.yaw;
    Visitor &m = places.my();
    for (int i = 0; i < PICK_N; i++) places.back[i] = there >> i & 1 ? 0 : 1;
    if ((tapes & ~m.tapeBits()) || (jumps & ~m.jumpBits())) m.found(tapes | m.tapeBits(), jumps | m.jumpBits());  // what he has found nobody can take away
    m.beaten |= beaten;
    std::copy(shut, shut + SPRAY_N, places.shut);
    m.dipT = dip;
    m.camOn = filmed, m.camAt = film;
  }
};
template <class IO>
static void pass(IO &io, SelfS &q) {
  static Snap s;
  if (!IO::READS) q.head.to(s);
  passHead(io, s);
  if (IO::READS) q.head.from(s);
  pass(io, q.him);
  io.num(q.rain, 0, 1);
  io.num(q.wet, 0, 1);
  io.num(q.fog, 0, 1);
  io.whole(q.act, 1, 0, Player::A_HIT);
  io.whole(q.target, 2, -1, VEH_MAX - 1);
  io.whole(q.nearVeh, 2, -1, VEH_MAX - 1);
  for (bool *b : {&q.lockN, &q.lockC, &q.aiming, &q.lookBack, &q.vert, &q.manual, &q.charging, &q.popped, &q.combo, &q.wrecked, &q.siren}) io.flag(*b);
  for (float *f : {&q.aimW, &q.kick, &q.fadeT}) io.num(*f, 0, 1);
  io.num(q.turn, -4, 4);
  place(io, q.aimAt);
  io.whole(q.st, 1, 0, SK_BAIL);
  io.whole(q.stance, 1, -1, 1);
  io.whole(q.tow, 2, -1, VEH_MAX - 1);
  io.whole(q.towCan, 2, -1, VEH_MAX - 1);
  io.whole(q.mult, 4, 0, 1000000);
  io.whole(q.bannerKind, 1, 0, 15);
  io.whole(q.score, 8);
  io.whole(q.best, 8);
  io.num(q.fade, 0, 1);
  io.num(q.shake, 0, 8);
  io.num(q.bal, -4, 4);
  io.num(q.mBal, -4, 4);
  io.num(q.crouch, -4, 4);
  io.num(q.bannerT, 0, 64);
  io.real(q.base);
  io.num(q.timer, 0, 16);
  arrow(io, q.v, 200);
  io.num(q.health, 0, 1);
  io.num(q.hitT, 0, 16);
  io.whole(q.there, 4);
  io.whole(q.tapes, 8);
  io.whole(q.jumps, 4);
  io.whole(q.beaten, 1, 0, (1 << SPOTS.n()) - 1);
  for (float &f : q.shut) io.small(f, 0, 1);
  io.num(q.dip, -1, 2);
  io.flag(q.filmed);
  place(io, q.film);
}
static void mixIn(SelfS &z, const SelfS &x, const SelfS &y, float t) {
  static Snap o, a, b;
  z = y;
  x.head.to(a);
  y.head.to(b);
  mixHead(o, a, b, t);
  z.head.from(o);
  z.him.p = len(x.him.p - y.him.p) > 6 ? y.him.p : lerp(x.him.p, y.him.p, t);
  z.him.yaw = lerpAng(x.him.yaw, y.him.yaw, t);
  z.aimAt = lerp(x.aimAt, y.aimAt, t);
  z.v = lerp(x.v, y.v, t);
  for (int i = 0; i < SPRAY_N; i++) z.shut[i] = lerp(x.shut[i], y.shut[i], t);
}
// Money on the ground.
struct CoinS {
  bool on = false;
  vec3 p;
  float t = 0;
};
static_assert(Places::COINS == 60 && PICK_N <= 32 && TAPE_N <= 64 && JUMP_N <= 32, "make room for them in SlotMap and SelfS");
template <class IO>
static void pass(IO &io, CoinS &q) {
  place(io, q.p);
  io.num(q.t, 0, 64);
}
static void mixIn(CoinS &z, const CoinS &x, const CoinS &y, float t) {
  z = y;
  if (!x.on || !y.on || y.t < x.t) return;
  z.p = lerp(x.p, y.p, t);
  z.t = lerp(x.t, y.t, t);
}
// Traffic too far off for a slot in `cars`.
struct RoadS {
  bool on = false;
  Traffic::FarS f{};
};
template <class IO>
static void pass(IO &io, RoadS &q) {
  place(io, q.f.p);
  io.num(q.f.v, -64, 64);
  angle(io, q.f.yaw);
  io.num(q.f.pitch, -2, 2);
  io.real(q.f.odo);
  io.whole(q.f.gen, 4);
  io.whole(q.f.lights, 2, 0, 1023);
  io.whole(q.f.kind, 1, 0, VK_N - 1);
  for (uint8_t *c : {&q.f.r, &q.f.g, &q.f.b}) io.whole(*c, 1);
}
static void mixIn(RoadS &z, const RoadS &x, const RoadS &y, float t) {
  z = y;
  if (!x.on || !y.on || x.f.gen != y.f.gen || len(x.f.p - y.f.p) > 12) return;
  z.f.p = lerp(x.f.p, y.f.p, t);
  z.f.yaw = lerpAng(x.f.yaw, y.f.yaw, t);
  z.f.pitch = lerp(x.f.pitch, y.f.pitch, t);
  z.f.odo = lerp(x.f.odo, y.f.odo, t);
}
// People of the story.
struct CastS {
  bool on = false;
  int who = 0;
  vec3 p;
  float yaw = 0, sp = 0, ph = 0;
};
static const int ACT_N = sizeof(Job::act) / sizeof(CastMember), ACTS = SEATS * ACT_N, HOSTS = sizeof(Missions::host) / sizeof(CastMember);
static_assert(ACTS + HOSTS == CAST_N, "make room for them: see CAST_N");
static CastMember &castOf(int i) { return i < ACTS ? missions.jobs[i / ACT_N].act[i % ACT_N] : missions.host[i - ACTS]; }
template <class IO>
static void pass(IO &io, CastS &q) {
  io.whole(q.who, 1, 0, (int)(sizeof CAST_NAME / sizeof *CAST_NAME) - 1);
  place(io, q.p);
  angle(io, q.yaw);
  io.num(q.sp, -32, 32);
  io.real(q.ph);
}
static void mixIn(CastS &z, const CastS &x, const CastS &y, float t) {
  z = y;
  if (!x.on || !y.on || x.who != y.who || len(x.p - y.p) > 3) return;
  z.p = lerp(x.p, y.p, t);
  z.yaw = lerpAng(x.yaw, y.yaw, t);
  z.ph = lerp(x.ph, y.ph, t);
}
