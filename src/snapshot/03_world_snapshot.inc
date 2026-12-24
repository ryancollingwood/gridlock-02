// ---- one instant of the world ------------------------------------------------
// Everything that moves is written into a Snap each tick. The live view and the replay both draw from interpolated Snaps, so a replay shows exactly what
// happened.

static const int NPC_N = 156, NPC_ALL = NPC_N + 48, BIRD_N = 20,
                 FAR_N = 608;  // people from NPC_N to NPC_ALL belong to the police module: officers and gangsters
enum SnapFlag {
  SNF_GROUND = 1,
  SNF_GRIND = 2,
  SNF_METAL = 4,
  SNF_WET = 8,
  SNF_BAIL = 16,
  SNF_MANUAL = 32,
  SNF_LAND = 64,
  SNF_BRAKE = 128,
  SNF_BOARD = 256,
  SNF_HIDE = 512
};  // BOARD: draw the skateboard. HIDE: the player is inside something closed
enum PMode {
  PM_FOOT,
  PM_BOARD,
  PM_CAR,
  PM_BIKE,
  PM_RAGDOLL,
  PM_SWIM,
  PM_ENTER
};  // PM_BIKE: motorcycles and bicycles. PM_ENTER: climbing in or out, nobody steers
struct NpcS {
  vec3 p;
  float yaw = 0, phase = 0, speed = 0, react = 0, cheer = 0, phone = 0, talk = 0, clap = 0, gaze = 0;
  int16_t id = -1, pose = 0;
  float a = 0, b = 0;
  int16_t look = -1;
  int8_t hold = 0, kit = 0;
  vec3 pet;
  float petYaw = 0, petPh = 0;
  int16_t item = 0;
};  // id: which person (stable while they exist), -1 empty. pose: PoseKind, a and b its parameters. look: index into gWardrobe. hold, kit: what the hands do
    // and carry (HD_ and KT_ in 11_street_life/03_gestures_and_wardrobe.inc). pet: the dog on the leash
struct FarS {
  int16_t link = -1, look = 0, id = 0;
  int8_t lat = 0;
  uint8_t kit = 0;
  float s = 0;
};  // somebody too far off to matter: s metres along a link of life.net, lat sixteenths of a metre to the right. kit: KT_ bits, and FG_ in 11_street_life/13_distant_crowd.inc
struct BirdS {
  vec3 p;
  float yaw = 0, flap = 0, fly = 0, peck = 0;
};
struct RagS {
  int16_t npc = -1;
  Skel k;
};                                                 // a limp body: npc is the slot in Snap::npc it belongs to
static const int RAG_N = 10, RAG_ALL = RAG_N + 6;  // the last ones are the police module's too
struct LawS {
  vec3 p, beam;
  quat q;
  float rotor = 0;
  bool heli = false;
  int16_t armour[6] = {-1, -1, -1, -1, -1, -1};
  struct Strip {
    vec3 p;
    float yaw = 0, half = 0;
  } strip[4];
};  // the police helicopter and where its light falls, vehicles with police livery bolted on, and spike strips (half 0: none)
static const int TRAM_N = 10;
struct TramS {
  vec3 p;
  float yaw = 0, pitch = 0, v = 0, door = 0;
  int8_t line = 0;
  bool on = false, back = false, brake = false, dark = false;
};  // a tram: yaw and pitch of its body, door: 1 open, back: it runs with its other end in front, dark: the power is off
enum PoseKind {
  PK_NONE,
  PK_RAGDOLL,
  PK_COWER,
  PK_RUN,
  PK_AIM,
  PK_PUNCH,
  PK_SIT,
  PK_DRIVE,
  PK_HANDSUP,
  PK_FALLEN,
  PK_ENTER
};  // NpcS::pose. RAGDOLL: a = index into Snap::rag
// A player as the others see him. Only filled while there are several: see gMen in 08_seat.inc.
struct ManS {
  Skel sk;
  vec3 pos, boardP, aim;
  quat boardQ;
  int flags = 0, mode = PM_BOARD, veh = -1, item = 0;  // as in Snap
  bool on = false;
};
struct Snap {
  float t = 0, hour = 17;
  Skel sk;
  vec3 boardP;
  quat boardQ;
  vec3 pos, vel, up{0, 1, 0};
  float heading = 0, shake = 0;
  int flags = 0, mode = PM_BOARD, veh = -1, item = 0;
  vec3 aim;  // item: what is in the player's hand (a Weapon), + 16 while the muzzle flashes; aim: where he points a gun, 0 when he does not
  NpcS npc[NPC_ALL];
  BirdS bird[BIRD_N];
  VehS veh_[VEH_MAX];
  DebS deb[DEB_N];
  RagS rag[RAG_ALL];
  FarS far[FAR_N];
  LawS law;
  TramS tram[TRAM_N];
};
static float lerpAng(float a, float b, float t) { return a + wrapPi(b - a) * t; }
// One thing between two moments. mixSnap uses these, and so does a guest, who hears of each thing at its own times.
static void mixIn(NpcS &z, const NpcS &x, const NpcS &y, float t) {
  float k = x.id != y.id || len(x.p - y.p) > 2 ? 1 : t;
  z = y;
  if (k < 1) {
    z.p = lerp(x.p, y.p, k);
    z.yaw = lerpAng(x.yaw, y.yaw, k);
    z.phase = lerp(x.phase, y.phase, k);
    z.speed = lerp(x.speed, y.speed, k);
    z.react = lerp(x.react, y.react, k);
    z.cheer = lerp(x.cheer, y.cheer, k);
    z.phone = lerp(x.phone, y.phone, k);
    z.talk = lerp(x.talk, y.talk, k);
    z.clap = lerp(x.clap, y.clap, k);
    z.gaze = lerp(x.gaze, y.gaze, k);
    z.a = lerp(x.a, y.a, k);
    z.b = lerp(x.b, y.b, k);
    z.pet = lerp(x.pet, y.pet, k);
    z.petYaw = lerpAng(x.petYaw, y.petYaw, k);
    z.petPh = lerp(x.petPh, y.petPh, k);
  }
}
static void mixIn(FarS &z, const FarS &x, const FarS &y, float t) {
  z = y;
  if (x.link == y.link && x.id == y.id && fabsf(x.s - y.s) < 2) z.s = lerp(x.s, y.s, t);
}
static void mixIn(BirdS &z, const BirdS &x, const BirdS &y, float t) {
  float k = len(x.p - y.p) > 3 ? 1 : t;
  z = {lerp(x.p, y.p, k), lerpAng(x.yaw, y.yaw, k), lerp(x.flap, y.flap, k), lerp(x.fly, y.fly, k), lerp(x.peck, y.peck, k)};
}
static void mixIn(VehS &z, const VehS &x, const VehS &y, float t) {
  z = t < .5f && x.kind >= 0 ? x : y;
  if (x.kind < 0 || y.kind < 0 || x.gen != y.gen || len(x.p - y.p) > 4) return;
  z.p = lerp(x.p, y.p, t);
  z.q = qlerp(x.q, y.q, t);
  z.steer = lerp(x.steer, y.steer, t);
  z.spinF = lerp(x.spinF, y.spinF, t);
  z.spinR = lerp(x.spinR, y.spinR, t);
  for (int k = 0; k < 4; k++) z.susp[k] = lerp(x.susp[k], y.susp[k], t);
  z.lean = lerp(x.lean, y.lean, t);
  for (int k = 0; k < 10; k++) z.ex[k] = lerp(x.ex[k], y.ex[k], t);
  z.rpm = lerp(x.rpm, y.rpm, t);
  z.burn = lerp(x.burn, y.burn, t);
}
static void mixIn(DebS &z, const DebS &x, const DebS &y, float t) {
  z = y;
  if (x.mesh == y.mesh && len(x.p - y.p) < 3) {
    z.p = lerp(x.p, y.p, t);
    z.q = qlerp(x.q, y.q, t);
  }
}
static void mixIn(LawS &z, const LawS &x, const LawS &y, float t) {
  z = y;
  if (x.heli && y.heli && len(x.p - y.p) < 4) {
    z.p = lerp(x.p, y.p, t);
    z.beam = lerp(x.beam, y.beam, t);
    z.q = qlerp(x.q, y.q, t);
    z.rotor = lerp(x.rotor, y.rotor, t);
  }
}
static void mixIn(TramS &z, const TramS &x, const TramS &y, float t) {
  z = y;
  if (!x.on || !y.on || len(x.p - y.p) > 3) return;
  z.p = lerp(x.p, y.p, t);
  z.yaw = lerpAng(x.yaw, y.yaw, t);
  z.pitch = lerp(x.pitch, y.pitch, t);
  z.v = lerp(x.v, y.v, t);
  z.door = lerp(x.door, y.door, t);
}
static void mixIn(RagS &z, const RagS &x, const RagS &y, float t) {
  z = y;
  if (x.npc == y.npc && y.npc >= 0 && len(x.k.j[0] - y.k.j[0]) < 3)
    for (int j = 0; j < J_N; j++) z.k.j[j] = lerp(x.k.j[j], y.k.j[j], t);
}
static void mixIn(ManS &z, const ManS &x, const ManS &y, float t) {
  z = t < .5f ? x : y;
  const float k = len(x.pos - y.pos) > 6 ? 1.f : t;
  for (int i = 0; i < J_N; i++) z.sk.j[i] = lerp(x.sk.j[i], y.sk.j[i], k);
  z.boardP = lerp(x.boardP, y.boardP, k);
  z.boardQ = qlerp(x.boardQ, y.boardQ, k);
  z.pos = lerp(x.pos, y.pos, k);
  z.aim = lerp(x.aim, y.aim, k);
}
static void mixHead(Snap &o, const Snap &a, const Snap &b, float t) {
  const Snap &n = t < .5f ? a : b;
  float jump = len(a.pos - b.pos) > 6 ? 1.f : t;
  o.t = lerp(a.t, b.t, t);
  o.hour = n.hour;
  for (int i = 0; i < J_N; i++) o.sk.j[i] = lerp(a.sk.j[i], b.sk.j[i], jump);
  o.boardP = lerp(a.boardP, b.boardP, jump);
  o.boardQ = qlerp(a.boardQ, b.boardQ, t);
  o.pos = lerp(a.pos, b.pos, jump);
  o.vel = lerp(a.vel, b.vel, t);
  o.up = norm(lerp(a.up, b.up, t));
  o.heading = lerpAng(a.heading, b.heading, t);
  o.shake = lerp(a.shake, b.shake, t);
  o.flags = n.flags;
  o.mode = n.mode;
  o.veh = n.veh;
  o.item = n.item;
  o.aim = lerp(a.aim, b.aim, t);
}
static void mixSnap(Snap &o, const Snap &a, const Snap &b, float t) {
  mixHead(o, a, b, t);
  for (int i = 0; i < NPC_ALL; i++) {
    const NpcS &x = a.npc[i], &y = b.npc[i];
    NpcS &z = o.npc[i];
    mixIn(z, x, y, t);
  }
  for (int i = 0; i < FAR_N; i++) {
    const FarS &x = a.far[i], &y = b.far[i];
    mixIn(o.far[i], x, y, t);
  }
  for (int i = 0; i < BIRD_N; i++) {
    const BirdS &x = a.bird[i], &y = b.bird[i];
    mixIn(o.bird[i], x, y, t);
  }
  for (int i = 0; i < VEH_MAX; i++) {
    const VehS &x = a.veh_[i], &y = b.veh_[i];
    VehS &z = o.veh_[i];
    mixIn(z, x, y, t);
  }
  for (int i = 0; i < DEB_N; i++) {
    const DebS &x = a.deb[i], &y = b.deb[i];
    mixIn(o.deb[i], x, y, t);
  }
  {
    const LawS &x = a.law, &y = b.law;
    mixIn(o.law, x, y, t);
  }
  for (int i = 0; i < TRAM_N; i++) {
    const TramS &x = a.tram[i], &y = b.tram[i];
    TramS &z = o.tram[i];
    mixIn(z, x, y, t);
  }
  for (int i = 0; i < RAG_ALL; i++) {
    const RagS &x = a.rag[i], &y = b.rag[i];
    mixIn(o.rag[i], x, y, t);
  }
}

