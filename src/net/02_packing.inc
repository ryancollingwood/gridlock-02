// ---- everything in a Snap, field by field ----
// A new field in one of these structs needs a line here, or guests do not see it.
template <class IO>
static void pass(IO &io, Skel &k) {
  place(io, k.j[0]);
  for (int i = 1; i < J_N; i++) beside(io, k.j[i], k.j[0]);
}
template <class IO>
static void pass(IO &io, NpcS &n) {
  io.whole(n.id, 2, -1, 32767);
  place(io, n.p);
  angle(io, n.yaw);
  io.real(n.phase);
  io.num(n.speed, -32, 32);
  io.whole(n.pose, 1, 0, PK_ENTER);
  io.whole(n.look, 2, -1, 4095);
  io.whole(n.hold, 1, 0, 127);
  io.whole(n.kit, 1, 0, 127);
  io.whole(n.item, 1, 0, 31);
  if (IO::READS && (n.item & 15) >= WP_N) io.bad = true;
  rare(io, {&n.react, &n.cheer, &n.phone, &n.talk, &n.clap, &n.gaze, &n.a, &n.b}, 64);
  bool dog = n.pet.x != 0 || n.pet.z != 0;
  io.flag(dog);
  if (!dog) return;
  place(io, n.pet);
  angle(io, n.petYaw);
  io.real(n.petPh);
}
template <class IO>
static void pass(IO &io, BirdS &b) {
  place(io, b.p);
  angle(io, b.yaw);
  io.real(b.flap);
  io.num(b.fly, -4, 4);
  io.num(b.peck, -4, 4);
}
// dent: only whether there is one. Which shape it has comes in a message of its own.
template <class IO>
static void pass(IO &io, VehS &c) {
  io.whole(c.kind, 1, 0, VK_N - 1);
  io.whole(c.gen, 4);
  place(io, c.p);
  turned(io, c.q);
  colour(io, c.col);
  io.num(c.steer, -4, 4);
  io.real(c.spinF);
  io.real(c.spinR);
  for (float &s : c.susp) io.small(s, -1, 1);
  io.num(c.lean, -4, 4);
  io.num(c.rpm, 0, 20000);
  for (float *f : {&c.burn, &c.slide, &c.door, &c.thr}) io.small(*f, -1, 1);
  rare(io, {&c.ex[0], &c.ex[1], &c.ex[2], &c.ex[3], &c.ex[4], &c.ex[5], &c.ex[6], &c.ex[7], &c.ex[8], &c.ex[9]}, 32);
  io.whole(c.gear, 1, -1, 6);
  io.flag(c.engine);
  io.whole(c.pose, 2, 0, 32767);
  bool dent = c.dent >= 0;
  io.flag(dent);
  if (IO::READS) c.dent = dent ? 0 : -1;
  io.whole(c.broken, 3);
  io.whole(c.loose, 3);
  io.whole(c.lights, 2, 0, 1023);
  io.whole(c.driver, 1, DR_NONE, DR_PLAYER + SEATS - 1);
}
template <class IO>
static void pass(IO &io, DebS &d) {
  io.whole(d.mesh, 2, 0, 100 + VK_N * VP_N - 1);
  place(io, d.p);
  turned(io, d.q);
  colour(io, d.col);
  bool dent = d.dent >= 0;
  io.flag(dent);
  if (IO::READS) d.dent = dent ? 0 : -1;
}
template <class IO>
static void pass(IO &io, RagS &r) {
  io.whole(r.npc, 2, 0, NPC_ALL - 1);
  pass(io, r.k);
}
template <class IO>
static void pass(IO &io, FarS &f) {
  io.whole(f.link, 2, 0, 32767);
  io.whole(f.look, 2, 0, 4095);
  io.whole(f.id, 2, -1, 32767);
  io.whole(f.lat, 1);
  io.whole(f.kit, 1);
  io.num(f.s, 0, 4096);
}
template <class IO>
static void pass(IO &io, LawS &l) {
  io.flag(l.heli);
  if (l.heli) {
    place(io, l.p);
    place(io, l.beam);
    turned(io, l.q);
    io.real(l.rotor);
  }
  for (int16_t &a : l.armour) io.whole(a, 2, -1, VEH_MAX - 1);
  for (auto &s : l.strip) {
    bool on = s.half > 0;
    io.flag(on);
    if (!on) continue;
    place(io, s.p);
    angle(io, s.yaw);
    io.num(s.half, 0, 32);
  }
}
template <class IO>
static void pass(IO &io, TramS &t) {
  place(io, t.p);
  angle(io, t.yaw);
  io.num(t.pitch, -2, 2);
  io.num(t.v, -64, 64);
  io.small(t.door, 0, 1);
  io.whole(t.line, 1, 0, 3);
  t.on = true;
  io.flag(t.back);
  io.flag(t.brake);
  io.flag(t.dark);
}
template <class IO>
static void pass(IO &io, ManS &m) {
  pass(io, m.sk);
  place(io, m.pos);
  beside(io, m.boardP, m.pos);
  turned(io, m.boardQ);
  io.whole(m.flags, 2, 0, 1023);
  io.whole(m.mode, 1, 0, PM_ENTER);
  io.whole(m.veh, 2, -1, VEH_MAX - 1);
  io.whole(m.item, 1, 0, 31);
  if (IO::READS && (m.item & 15) >= WP_N) io.bad = true;
  arrow(io, m.aim, 2);
  if (IO::READS) m.on = true;
}
// The part of a Snap that belongs to the player who looks at it.
template <class IO>
static void passHead(IO &io, Snap &s) {
  io.num(s.hour, 0, 24);
  pass(io, s.sk);
  place(io, s.pos);
  beside(io, s.boardP, s.pos);
  turned(io, s.boardQ);
  arrow(io, s.vel, 200);
  arrow(io, s.up, 1);
  angle(io, s.heading);
  io.num(s.shake, 0, 8);
  io.whole(s.flags, 2, 0, 1023);
  io.whole(s.mode, 1, 0, PM_ENTER);
  io.whole(s.veh, 2, -1, VEH_MAX - 1);
  io.whole(s.item, 1, 0, 31);
  if (IO::READS && (s.item & 15) >= WP_N) io.bad = true;
  arrow(io, s.aim, 2);
}
template <class IO>
static void pass(IO &io, Hero &h) {
  io.whole(h.mode, 1, 0, PM_ENTER);
  place(io, h.p);
  arrow(io, h.v, 200);
  angle(io, h.yaw);
  io.whole(h.veh, 2, -1, VEH_MAX - 1);
  io.num(h.hp, 0, 1);
  io.num(h.armor, 0, 1);
  io.num(h.stamina, 0, 1);
  io.whole(h.cash, 8, 0, 999999999);
  io.num(h.heat, 0, 6);
  io.whole(h.weapon, 1, 0, WP_N - 1);
  for (int &a : h.ammo) io.whole(a, 2, 0, 999);
  for (bool &b : h.has) io.flag(b);
  io.flag(h.dead);
  io.flag(h.busted);
  io.num(h.deadT, 0, 64);
  io.num(h.aim, 0, 1);
}

// ---- slots: a number for everything that is sent as a picture of itself ----
enum SlotKind { ST_SELF, ST_MAN, ST_NPC, ST_BIRD, ST_VEH, ST_DEB, ST_RAG, ST_FAR, ST_LAW, ST_TRAM, ST_ROAD, ST_CAST, ST_COIN, ST_KINDS };
// ROAD: traffic far away, CAST: people of the story, COIN: money on the ground
static const int CAST_N = SEATS * 8 + 12 + 32;  // eight in each job that can be running, twelve who have work to give, and those of a level
static const int SLOT_N[ST_KINDS] = {1, SEATS, NPC_ALL, BIRD_N, VEH_MAX, DEB_N, RAG_ALL, FAR_N, 1, TRAM_N, 1000, CAST_N, 60};
struct SlotMap {
  int from[ST_KINDS + 1] = {};
  constexpr SlotMap() {
    const int n[] = {1, SEATS, NPC_ALL, BIRD_N, VEH_MAX, DEB_N, RAG_ALL, FAR_N, 1, TRAM_N, 1000, CAST_N, 60};
    for (int k = 0; k < ST_KINDS; k++) from[k + 1] = from[k] + n[k];
  }
};
static constexpr SlotMap SLOTS_;
static const int SLOTS = SLOTS_.from[ST_KINDS];
static int slotId(int kind, int i) { return SLOTS_.from[kind] + i; }
static int slotKind(int id, int *i) {
  int k = 0;
  while (id >= SLOTS_.from[k + 1]) k++;
  *i = id - SLOTS_.from[k];
  return k;
}
