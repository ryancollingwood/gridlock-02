  // One tick of everybody.
  void step(float dt) {
    for (int &i : ranInto) i = -1;
    if (gTaken > 1) {
      stepAll(dt);
      return;
    }
    const vec3 sp = gSeat->hero.p, sv = gSeat->hero.v;
    const bool bailed = fell[0];
    tick++;
    float jump = len(sp - me);
    me = sp;
    mv = sv;
    spd = len(flat(sv));
    bool fresh = jump > 30;
    if (fresh) reset();
    if (fresh || ((W.version != seenVer || len(flat(me - seenAt)) > 28) && tick % 12 == 0)) survey();
    if (fresh || len(flat(me - poolAt)) > 14 || areasAnew()) poll();
    hear(dt, bailed);
    if (tick % 3 == 0) threats(dt * 3);
    if (fresh)
      fill();
    else
      populate(dt);
    if (placedFor != W.ambients || (!newly.empty() && tick % 15 == 0)) groups(false);  // whoever builds sees at once what he has put down
    hushT -= dt;
    fightT -= dt;
    chatter();
    for (int i = 0; i < NPC_N; i++)
      if (npc[i].on && person(i, dt, bailed)) ranInto[0] = i;
    apart(dt);
    flock(dt);
  }
  void write(Snap &s) const {
    for (int i = 0; i < NPC_N; i++) {
      const Npc &n = npc[i];
      NpcS o;
      if (!n.on) {
        s.npc[i] = o;
        continue;
      }
      o.id = (int16_t)n.id;
      o.look = (int16_t)n.lk;
      o.p = n.p;
      o.yaw = n.yaw;
      o.phase = n.phase;
      o.speed = n.sp;
      o.react = n.react;
      o.cheer = n.cheer;
      o.phone = n.phone;
      o.talk = n.talk;
      o.clap = n.clap;
      o.gaze = n.gaze;
      o.hold = (int8_t)n.hold;
      o.kit = (int8_t)n.kit;
      o.pet = n.pet;
      o.petYaw = n.petYaw;
      o.petPh = n.petPh;
      o.a = n.a;
      o.b = n.b;
      if (n.rag >= 0) {
        o.pose = PK_RAGDOLL;
        o.a = (float)n.rag;
        s.rag[n.rag].npc = (int16_t)i;
        s.rag[n.rag].k = rag[n.rag].skel(n.look);
        s.npc[i] = o;
        continue;
      }
      switch (n.mode) {
        case M_FLEE:
        case M_CHASE:
          o.pose = PK_RUN;
          o.b = n.mode == M_FLEE && n.limp <= 0 ? .85f * sat(n.t) * (n.id % 3 ? 1.f : 0.f) : 0;
          if (n.limp > 0 || n.sp < 2) o.pose = PK_NONE;
          break;
        case M_COWER:
          o.pose = PK_COWER;
          break;
        case M_HANDS:
          o.pose = PK_HANDSUP;
          break;
        case M_SIT:
          o.pose = PK_SIT;
          break;
        case M_DOWN:
          o.pose = PK_FALLEN;
          o.a = .5f;
          break;
        case M_FIGHT:
          o.pose = n.sp > 1.2f ? PK_RUN : PK_PUNCH;
          if (n.sp > 1.2f) o.b = 0;
          break;
        case M_DIVE:
          o.hold = HD_DIVE;
          break;
        case M_PUPPET:
          o.pose = (int16_t)n.pose;
          break;
        default:
          if (n.sp > 2.1f) {
            o.pose = PK_RUN;
            o.b = 0;
          }
      }
      s.npc[i] = o;
    }
    for (int i = 0; i < FAR_N; i++) {
      const Fig &f = fig[i];
      FarS &o = s.far[i];
      if (f.link < 0) continue;
      o.link = (int16_t)f.link;
      o.look = (int16_t)f.look;
      o.id = (int16_t)f.id;
      o.lat = (int8_t)clampf(f.lat * 16, -127, 127);
      o.kit = (uint8_t)f.kit;
      o.s = f.s;
    }
    for (int i = 0; i < BIRD_N; i++) {
      const Bird &b = bird[i];
      s.bird[i] = {b.st < 0 ? vec3{0, -50, 0} : b.p, b.yaw, b.flap, b.fly, b.peck};
    }
  }
};
static Life life;
