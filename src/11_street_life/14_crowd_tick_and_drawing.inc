  // One tick of everybody. Returns the slot of someone the player ran into, or -1.
  int step(float dt, vec3 sp, vec3 sv, bool bailed) {
    tick++;
    float jump = len(sp - me);
    me = sp;
    mv = sv;
    spd = len(flat(sv));
    bool fresh = jump > 30;
    if (fresh) reset();
    if (fresh || ((W.version != seenVer || len(flat(me - seenAt)) > 28) && tick % 12 == 0)) survey();
    if (fresh || len(flat(me - poolAt)) > 14) poll();
    hear(dt, bailed);
    if (tick % 3 == 0) threats(dt * 3);
    if (fresh)
      fill();
    else
      populate(dt);
    hushT -= dt;
    fightT -= dt;
    chatter();
    int hit = -1;
    for (int i = 0; i < NPC_N; i++)
      if (npc[i].on && person(i, dt, bailed)) hit = i;
    apart(dt);
    flock(dt);
    return hit;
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
  // Everybody in view, from a snapshot. The nearest get every detail; how near counts by their size on the screen.
  void draw(MB &b, const Snap &s, const View &v) {
    const vec3 f = norm(v.at - v.eye), rt = norm(cross(f, vec3{0, 1, 0})), up = cross(rt, f);
    const float ty = tanf(v.fov * .5f), tx = ty * R.W / std::max(1, R.H), zoom = ty / tanf(.5f);
    struct D {
      float d;
      int i;
    };
    D q[NPC_N];
    int n = 0;
    for (int i = 0; i < NPC_N; i++) {
      const NpcS &o = s.npc[i];
      if (o.id < 0) continue;
      vec3 d = o.p + vec3{0, .9f, 0} - v.eye;
      float L = len(d), z = dot(d, f), m = L < 25 ? 3.2f : 1.4f;
      if (L > 135 || z < -m || fabsf(dot(d, rt)) > std::max(z, 0.f) * tx * 1.03f + m || fabsf(dot(d, up)) > std::max(z, 0.f) * ty * 1.03f + m + 1) continue;
      q[n++] = {L * zoom, i};
    }
    std::sort(q, q + n, [](const D &a, const D &c) { return a.d < c.d; });
    for (int k = 0; k < n; k++) {
      const NpcS &o = s.npc[q[k].i];
      const Look &l = gWardrobe[o.look];
      int lod = q[k].d < 8.5f && k < 7 ? 0 : q[k].d < 25 && k < 30 ? 1 : 2;
      Skel sk = personSkel(o, l, s);
      drawPerson(b, sk, l, lod);
      fx.feet(sk, len(o.p - v.eye));
      if (q[k].d < 60 && (o.hold || o.kit)) carry(b, o, l, sk, s, lod == 0);
    }
    for (const FarS &o : s.far) {
      if (o.link < 0) continue;
      const auto &l = net.link[o.link];
      NpcS k;
      k.p = spot(l, o.s, o.lat / 16.f);
      vec3 d = k.p + vec3{0, .9f, 0} - v.eye;
      float L = len(d), z = dot(d, f);
      if (z < 0 || fabsf(dot(d, rt)) > z * tx + 1.5f || fabsf(dot(d, up)) > z * ty + 2) continue;
      k.yaw = toYaw(l.d);
      k.id = o.id;
      k.kit = o.kit & 15;
      const Look &w = gWardrobe[o.look];
      k.phase = figPhase(o.kit, o.s, w.scale);
      k.speed = o.kit & FG_STILL ? 0 : o.kit & FG_RUN ? 4.5f : o.kit & FG_JOG ? 3.1f : 1.4f;
      k.pet = k.p + l.d * .9f - side(l.d) * .5f;
      k.petYaw = k.yaw;
      k.petPh = o.s * 7.6f;
      Skel sk = personSkel(k, w, s);
      if (L * zoom < 58)
        drawPerson(b, sk, w, 2), fx.feet(sk, L);
      else
        drawFar(b, sk, w);
      if (k.kit && L * zoom < 80) carry(b, k, w, sk, s, false);
    }
    for (int i = 0; i < BIRD_N; i++) {
      const BirdS &o = s.bird[i];
      vec3 d = o.p - v.eye;
      float L = len(d);
      if (L < 55 && dot(d, f) > -1) pigeon(b, o, i, L * zoom < 12);
    }
  }
};
static Life life;
