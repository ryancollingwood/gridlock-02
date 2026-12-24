// ---- every tick ----
void Police::step(float dt) {
  streets.init();
  tick++;
  hear();
  for (Seat &s : seats()) {
    const Turn turn(s);
    his().shooters = his().melee = 0;
    watch(dt);
    dispatch(dt);
  }
  for (int i = 0; i < UNITS; i++)
    if (u[i].on) {
      Squad &m = u[i];
      if ((i + tick) % 30 == 0)
        if (const int k = pick(cars.v[m.car].p, m.prey, m.law || m.task == Squad::CROOK, m.band); k != m.prey) {
          m.prey = k;
          m.pilot.reset();
        }
      const Turn turn(gSeats[m.prey]);
      drive(i, dt);
    }
  for (int k = 0; k < LAW_N; k++)
    if (a[k].on) {
      Actor &n = a[k];
      if (n.unit >= 0 && u[n.unit].on)
        n.prey = u[n.unit].prey;
      else if ((k + tick) % 22 == 0)
        n.prey = pick(n.p, n.prey, n.role != AR_THUG, n.band);
      const Turn turn(gSeats[n.prey]);
      act(k, dt);
    }
  spikes(dt);
  flats.step(dt);  // between the officers and the helicopter: the order decides which noises and sparks come first
  if (heli.on) {
    const Turn turn(gSeats[heli.prey]);
    fly(dt);
  }
  for (auto &m : u)
    if (m.on) m.was = cars.v[m.car].v;
  for (Seat &s : seats()) {
    const Turn turn(s);
    recover(dt);
    blips();
  }
}
void Police::recover(float dt) {  // left in peace he gets his breath back
  his().heroV = gSeat->hero.v;
  if (gSeat->hero.hp < his().hp0 - 1e-4f) his().hurtT = 0;
  his().hurtT += dt;
  his().hp0 = gSeat->hero.hp;
  if (his().hurtT > 9 && gSeat->hero.hp > 0 && gSeat->hero.hp < .5f && !gSeat->hero.dead) {
    gSeat->hero.catchBreath(dt);
    his().hp0 = gSeat->hero.hp;
  }
}
void Police::blips() {
  const bool red = fmodf(gTime, .7f) < .35f;
  if (gSeat->hero.heat > 0) {
    for (auto &m : u)
      if (m.on && m.law && (m.crew > 0 || m.task == Squad::BLOCK) && m.task != Squad::PATROL && len(cars.v[m.car].p - gSeat->hero.p) < 340)
        gSeat->dash.blip(cars.v[m.car].p, red ? 0xff4038 : 0x4a8cff, BI_COP);
    if (heli.on) gSeat->dash.blip(heli.p, red ? 0xffffff : 0x4a8cff, BI_COP);
  }
  for (auto &n : a)
    if (n.on && !n.out && (n.role == AR_THUG ? n.hostile : gSeat->hero.heat > 0 && n.job != Actor::BOARD) && len(n.p - gSeat->hero.p) < 160)
      gSeat->dash.blip(n.p, n.role == AR_THUG ? 0xe03028 : 0x4a8cff, n.role == AR_THUG ? BI_ENEMY : BI_DOT);
}

// ---- pictures ----
void Police::write(Snap &s) const {
  for (int k = 0; k < LAW_N; k++) {
    const Actor &n = a[k];
    NpcS o;
    if (n.on) {
      o.id = (int16_t)n.id;
      o.p = n.p;
      o.yaw = n.yaw;
      o.phase = n.phase;
      o.speed = n.sp;
      o.react = n.react;
      o.gaze = 0;
      const bool drawn = n.role == AR_THUG ? n.hostile || !n.gun()
                                           : n.aim > .05f || (n.role == AR_SWAT) || (gSeats[n.prey].hero.stars() >= 3 && n.job != Actor::BEAT);
      o.item = drawn || n.swing >= 0 ? (int16_t)((n.swing >= 0 && n.blow == 4 ? WP_BAT : n.weapon) | (n.flash > 0 ? 16 : 0)) : (int16_t)0;
      if (n.rag >= 0) {
        o.pose = PK_RAGDOLL;
        o.a = (float)(RAG_N + n.rag);
        s.rag[RAG_N + n.rag].npc = (int16_t)(NPC_N + k);
        s.rag[RAG_N + n.rag].k = rag[n.rag].skel(n.look);
        o.item = 0;
      } else if (n.out) {
        o.pose = PK_FALLEN;
        o.a = n.downT;
        o.item = 0;
      } else if (n.swing >= 0) {
        o.pose = PK_PUNCH;
        o.a = n.swing;
        o.b = (float)n.blow;
      } else if (n.aim > .25f) {
        o.pose = PK_AIM;
        o.a = n.pitch - (1 - smooth(.25f, .85f, n.aim)) * .9f;
        o.b = n.kick;
        o.cheer = n.crouch;
      } else if (n.job == Actor::FLEE) {
        o.pose = PK_RUN;
        o.b = .5f;
      }
    }
    s.npc[NPC_N + k] = o;
  }
  LawS &l = s.law;
  l.heli = heli.on;
  l.p = heli.p;
  l.q = heli.q;
  l.rotor = heli.t * 31;
  l.beam = heli.beam;
  for (int i = 0; i < STRIPS; i++) l.strip[i] = strip[i];
  int n = 0;
  for (auto &m : u)
    if (m.on && m.law && n < 6 && cars.v[m.car].on && cars.v[m.car].gen == m.gen && cars.v[m.car].kind != VK_POLICE) l.armour[n++] = (int16_t)m.car;
}
