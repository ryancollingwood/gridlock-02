  // ---- being hit ----
  // A free ragdoll. When all are taken, whoever has been lying still the longest, best out of sight, goes on lying there without one.
  int limp(int i) {
    for (int k = 0; k < RAG_N; k++)
      if (ragOf[k] < 0) {
        ragOf[k] = i;
        return k;
      }
    int b = -1;
    float bs = -1;
    for (int k = 0; k < RAG_N; k++) {
      const Npc &n = npc[ragOf[k]];
      float s = rag[k].t + rag[k].still * 3 + (n.hp <= 0 ? 4 : 0) + (seen(n.p) ? 0 : 30) + len(n.p - me) * .1f;
      if (rag[k].upT >= 0) s += 6;
      if (s > bs) {
        bs = s;
        b = k;
      }
    }
    Npc &o = npc[ragOf[b]];
    vec3 u = flat(rag[b].p[J_NECK] - rag[b].p[J_PELVIS]);
    if (rag[b].upT >= 0) {
      o.p = rag[b].foot;
      o.yaw = rag[b].yaw;
      o.rag = -1;
      o.v = {0, 0, 0};
      resume(o);
    } else {
      o.yaw = toYaw(u) + PI;
      o.rag = -1;
      o.mode = M_DOWN;
      o.downT = 6;
    }
    ragOf[b] = i;
    return b;
  }
  // A blow at a point, dv is the change of speed it gives, dmg how much of him it takes (1 is all). Light ones stagger, harder ones floor him.
  void hit(int i, vec3 at_, vec3 dv, float dmg) {
    if (i >= NPC_N) {
      lawHit(i, at_, dv, dmg);
      return;
    }
    Npc &n = npc[i];
    if (!n.on) return;
    hitT[i] = gTime;
    n.hp -= dmg;
    n.by = gSeat->driver();
    float k = len(dv);
    vec3 from = n.p - norm(flat(dv)) * 1.2f;
    if (n.rag >= 0) {
      if (rag[n.rag].upT >= 0) {
        Skel s = rag[n.rag].skel(n.look);
        rag[n.rag].start(s, {0, 0, 0});
      }
      rag[n.rag].hit(at_, dv);
      return;
    }
    if (n.mode == M_DOWN) return;
    bool sat_ = n.mode == M_SIT;
    if (k < 2.2f && n.hp > 0) {
      if (sat_) unseat(n);
      n.slide = flat(dv) * 1.1f;
      n.stun = .42f;
      n.react = 1;
      speak(n, n.mode == M_FIGHT ? L_ANGRY : L_HURT, true);
      shout(n, .3f);
      if (n.mode != M_FIGHT) provoke(i, from);
      return;
    }
    Skel s = sat_                ? walkSkel(n.p, n.yaw, n.phase, 0, 0, 0, true, n.look, n.id)
             : n.mode == M_DIVE  ? clipSkel(n.p, n.yaw, CL_ROLL, n.a, n.look)
             : n.mode == M_COWER ? clipSkel(n.p, n.yaw, CL_COWER, .3f, n.look)
                                 : walkSkel(n.p, n.yaw, n.phase, n.sp, 1, 0, false, n.look, n.id);
    part(i);
    if (!n.vendor) leave(n);
    int q = limp(i);
    n.rag = q;
    n.mood = n.mode == M_FIGHT || n.guts > .74f;
    n.mode = M_WALK;
    n.act = AC_NONE;
    n.hold = HD_NONE;
    n.kit &= KT_LEFT | KT_DOG;
    n.stun = n.dread = n.downT = 0;
    n.cheer = n.clap = 0;
    n.from = from;
    rag[q].start(s, n.v);
    rag[q].hit(at_, dv);
    shout(n, .45f);
    if (n.hp > 0) speak(n, L_HURT, true);
  }
  // Hit, and still standing: some have had enough of this town.
  void provoke(int i, vec3 from) {
    Npc &n = npc[i];
    if (n.puppet) return;
    bool armed = gSeat->hero.weapon >= WP_PISTOL;
    if (n.guts > (armed ? .97f : .62f) && !(n.kit & (KT_PRAM | KT_DOG)) && gSeat->hero.veh < 0) {
      part(i);
      if (!n.vendor) leave(n);
      n.mode = M_FIGHT;
      n.t = 0;
      n.a = 9;
      n.b = 0;
      n.kit &= ~KT_UMBRELLA;
      n.hold = HD_NONE;
      n.fuss = r.r(12, 26);
      n.next = -1;
      speak(n, L_ANGRY, true);
    } else {
      n.dread = .35f;
      n.from = from;
      n.fuss = 9;
      n.lines = &L_FLEE;
    }
  }
  // What the owner has to say depends on what he has just lost.
  static const Lines &robbed(int car) {
    const int k = car >= 0 ? cars.v[car].kind : 0;
    return k >= VK_SPORTBIKE ? L_JACKBIKE : k == VK_BUS ? L_JACKBUS : k == VK_TRUCK || k == VK_VAN ? L_JACKTRUCK : k == VK_POLICE ? L_JACKCOP : L_JACKED;
  }
  // Puts somebody on the ground here who was somewhere else until now: a driver pulled out of his car. from: his pose this instant; car: what he fell out of.
  int eject(vec3 p, float yaw, const Look &k, const Skel *from = nullptr, vec3 v = {0, 0, 0}, int car = -1) {
    int i = slot();
    if (i < 0) {
      float b = 0;
      for (int q = 0; q < NPC_N; q++)
        if (npc[q].rag < 0 && !npc[q].puppet) {
          float s = len(npc[q].p - p) + (seen(npc[q].p) ? 0 : 80) + (npc[q].want == 0 ? -200 : 0);
          if (s > b) {
            b = s;
            i = q;
          }
        }
      if (i < 0) return -1;
      drop(i);
    }
    Npc &n = npc[i];
    n = Npc();
    n.on = true;
    n.id = ++ids & 0x7fff;
    n.look = k;
    n.look.hold = 0;
    if (n.look.bag == 2 || n.look.bag == 3) n.look.bag = 0;
    n.lk = gWardrobe.put(n.look);
    n.p = p;
    n.yaw = yaw;
    n.dir = yawDir(yaw);
    n.guts = r.f();
    n.want = r.r(1.2f, 1.6f);
    n.stopT = 60;
    n.link = net.find(p, 34);
    hit(i, p + vec3{0, 1.1f, 0}, yawDir(yaw) * 2.6f + vec3{0, .4f, 0}, .05f);
    n.car = car;
    n.mood = false;
    n.sayT = 0;
    speak(n, robbed(car), true);
    if (from && n.rag >= 0) rag[n.rag].start(*from, v, {0, 0, 0}, car);
    return i;
  }
  // A driver gets out of his car by himself and stands at p. mood 0: he is angry and has a word with the player, 1: he runs for it. Returns his slot or -1.
  int stepOut(vec3 p, float yaw, const Look &k, int mood) {
    int i = slot();
    if (i < 0) {
      float b = 0;
      for (int q = 0; q < NPC_N; q++)
        if (npc[q].rag < 0 && !npc[q].puppet) {
          float s = len(npc[q].p - p) + (seen(npc[q].p) ? 0 : 80);
          if (s > b) {
            b = s;
            i = q;
          }
        }
      if (i < 0) return -1;
      drop(i);
    }
    Npc &n = npc[i];
    n = Npc();
    n.on = true;
    n.id = ++ids & 0x7fff;
    n.look = k;
    n.look.hold = 0;
    if (n.look.bag == 2 || n.look.bag == 3) n.look.bag = 0;
    n.lk = gWardrobe.put(n.look);
    n.p = n.was = p;
    n.gy = p.y;
    n.yaw = yaw;
    n.dir = yawDir(yaw);
    n.guts = mood ? .2f : r.r(.5f, 1);
    n.want = r.r(1.2f, 1.6f);
    n.stopT = 60;
    n.link = net.find(p, 34);
    if (mood) {
      n.dread = .15f;
      n.from = me;
      n.fuss = r.r(7, 12);
      n.lines = &L_FLEE;
    } else if (n.guts > .72f && gSeat->hero.veh < 0 && gSeat->hero.weapon < WP_PISTOL) {
      n.mode = M_FIGHT;
      n.a = 9;
      n.fuss = r.r(8, 15);
      speak(n, L_ANGRY, true);
    } else {
      n.mode = M_ACT;
      n.act = AC_REST;
      n.goal = p;
      n.face = yaw;
      n.fuss = r.r(5, 9);
      look(n, me + vec3{0, 1, 0}, 6);
      speak(n, L_ANGRY, true);
      shout(n, .4f);
    }
    return i;
  }
  // For the police and the missions: somebody who does only what the caller says. The caller writes p, v, yaw, pose, a and b each tick; walking, falling over
  // and drawing are done here.
  int hire(const Look &k, vec3 p, float yaw) {
    int i = slot();
    if (i < 0)
      for (int q = 0; q < NPC_N; q++)
        if (npc[q].on && npc[q].rag < 0 && !npc[q].puppet && len(npc[q].p - me) > 25 && !seen(npc[q].p)) {
          drop(q);
          i = q;
          break;
        }
    if (i < 0) return -1;
    Npc &n = npc[i];
    n = Npc();
    n.on = n.puppet = true;
    n.id = ++ids & 0x7fff;
    n.look = k;
    n.lk = gWardrobe.put(k);
    n.p = p;
    n.yaw = yaw;
    n.mode = M_PUPPET;
    return i;
  }
  void release(int i) {
    Npc &n = npc[i];
    n.puppet = false;
    n.link = net.find(n.p, 34);
    n.guts = r.f();
    if (n.mode == M_PUPPET) resume(n);
  }
