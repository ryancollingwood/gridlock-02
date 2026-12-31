  // ---- one person, one tick ----
  static float kerbSide(const WalkNet::Link &l) { return l.hi > -l.lo ? -1.f : 1.f; }  // which hand the road is on: 1 right, -1 left
  void unseat(Npc &n) {
    vec3 f = yawDir(n.yaw) * (n.b < 0 ? -.55f : .55f);
    n.p += f;
    n.p.y = W.ground(n.p.x, n.p.z, n.p.y + .2f).y;
    n.a = n.b = 0;
  }
  void sit(Npc &n, const Site &s) {
    n.mode = M_SIT;
    n.p = s.p;
    n.yaw = n.face = s.yaw;
    n.a = 0;
    n.b = s.kind == ST_PICNIC ? -1.f : 0.f;
    n.v = n.slide = {0, 0, 0};
    n.sp = 0;
  }
  bool aimedAt(const Npc &n) const {
    if (gSeat->hero.aim < .6f || gSeat->hero.weapon < WP_PISTOL || gSeat->hero.veh >= 0) return false;
    vec3 d = n.p + vec3{0, 1.1f, 0} - (me + vec3{0, 1.5f, 0});
    float L = len(d);
    return L < 13 && dot(d / std::max(L, .1f), norm(gSeat->hero.look)) > cosf(std::min(.5f, .45f / std::max(L, .8f) + .05f));
  }

  // Cars that are about to go through somebody: he throws himself aside at the last moment, or steps back in time.
  void threats(float dt) {
    for (auto &c : cars.v) {
      float v = len(flat(c.v));
      if (!c.on || v < 2.4f || beyond(c.p, 95)) continue;
      vec3 f = flat(c.v) / v, rt = side(f);
      const float hx = c.s().half.x, w = c.s().half.z + .38f;
      const bool wild = isPlayer(c.driver) || c.driver == DR_NONE || c.driver == DR_RACER || c.driver == DR_COP;
      for (int i = 0; i < NPC_N; i++) {
        Npc &n = npc[i];
        if (!up(n) || fabsf(n.p.y - c.p.y) > 2.5f) continue;
        vec3 d = flat(n.p - c.p);
        float ah = dot(d, f) - hx, o = dot(d, rt);
        if (ah < -.6f || ah > v * 1.5f + 2 || fabsf(o) > w + 2.2f) continue;
        float t = std::max(0.f, ah) / v;
        const bool on = fabsf(o) < w;
        if (!wild && (!on || t > .45f)) continue;
        if (n.mode == M_SIT && t > .5f) {
          startle(n, c.p, .8f);
          continue;
        }
        if (on && t < .62f + .18f * n.guts && v > 3.6f && !(n.kit & KT_PRAM)) {
          if (n.stun > 0 || (n.id * 7 + (int)c.gen) % 11 == 0) continue;
          float s = fabsf(o) > .1f ? sgn(o) : n.id & 1 ? 1.f : -1.f;
          vec3 a = n.p + vec3{0, .8f, 0};
          if (W.ray(a, rt * s, 2.4f, true) < 2.2f && W.ray(a, rt * -s, 2.6f, true) > 2.5f && fabsf(o) < .6f) s = -s;
          if (n.mode == M_SIT) unseat(n);
          part(i);
          if (!n.vendor) leave(n);
          n.mode = M_DIVE;
          n.a = 0;
          n.t = 0;
          n.dir = norm(rt * s + f * .25f);
          n.yaw = toYaw(n.dir);
          n.from = c.p;
          n.hold = HD_NONE;
          n.kit &= KT_LEFT | KT_DOG;
          n.act = AC_NONE;
          n.slide = n.dir * 1.2f;
          speak(n, L_DODGE, true);
          shout(n, .4f);
          if (isPlayer(c.driver)) gEvents.push(EV_PED_SCARED, n.p, v, i, c.driver);
        } else if (wild && t < 1.5f && n.cool <= 0 && len(c.v) > 4) {
          vec3 out = rt * (fabsf(o) > .1f ? sgn(o) : 1.f);
          n.cool = 1.6f;
          n.react = std::max(n.react, .9f);
          look(n, c.p, 2);
          if (n.mode == M_SIT) continue;
          if (W.ray(n.p + vec3{0, .8f, 0}, out, 1.6f, true) > 1.3f && W.ground(n.p.x + out.x, n.p.z + out.z, n.p.y + .4f).y > n.p.y - .4f)
            n.slide = out * clampf((w + .9f - fabsf(o)) * 3.4f, 1.f, 5.5f);
          if (r.chance(.5f)) speak(n, L_DODGE);
          if (r.chance(.4f)) shout(n, .3f);
          if (c.p.y > n.p.y - .05f && r.chance(.6f)) {
            n.dread = .5f;
            n.from = c.p;
            n.fuss = 5;
            n.lines = &L_DODGE;
          }
        }
      }
    }
    (void)dt;
  }
  // Now and then somebody near the player says something that fits what he is doing.
  void chatter() {
    if (hushT > 0) return;
    hushT = r.r(1.6f, 4.2f);
    for (int k = 0, i0 = r.i(personSlots()); k < personSlots(); k++) {
      Npc &n = npc[(i0 + k) % personSlots()];
      if (!up(n) || upset(n) || n.sayT > 0 || n.puppet) continue;
      float d = len(n.p - me);
      if (d > 17) continue;
      if (d < 1.5f && spd < .3f && gSeat->hero.veh < 0 && n.sp < .3f) {
        speak(n, L_STARE);
        return;
      }
      if (d < 1.8f && spd > .5f && n.sp > .5f && gSeat->hero.mode == PM_FOOT) {
        speak(n, L_THANKS);
        return;
      }
      const Lines *l = &L_WALK;
      const int kind = n.link >= 0 ? at(n.link).kind : WalkNet::SIDE, ds = districtAt(n.p);
      if (n.act == AC_COPS)
        l = &L_COPS;
      else if (n.hold == HD_CALL || n.hold == HD_BOOTH)
        l = &L_PHONE;
      else if (n.vendor)
        l = &L_VEND;
      else if (n.hold == HD_HAIL)
        l = &L_HAIL;
      else if (n.act == AC_BUY || n.hold == HD_EAT)
        l = &L_BUY;
      else if (n.hold == HD_PAPER)
        l = &L_PAPER;
      else if (n.act == AC_PHOTO)
        l = n.mode == M_GAWK ? &L_LOOK : &L_PIC;
      else if (n.act == AC_DANCE || n.act == AC_NOD)
        l = &L_DANCE;
      else if (n.fan && gSeat->hero.mode == PM_BOARD)
        l = &L_WATCH;
      else if (n.mode == M_GAWK)
        l = &L_LOOK;
      else if ((n.mate >= 0 || (n.mode == M_SIT && n.pal >= 0)) && r.chance(.75f))
        l = &L_CHAT;
      else if (n.kit & KT_DOG)
        l = &L_DOG;
      else if (n.jog)
        l = &L_JOG;
      else if (n.tourist)
        l = kind == WalkNet::DECK ? &L_BRIDGE : &L_TOURIST;
      else if (gEnv.rain > .3f && r.chance(.5f))
        l = &L_RAIN;
      else if (n.slow == 0 && n.next >= 0 && at(n.next).kind == WalkNet::CROSS)
        l = &L_ROAD;
      else if (kind == WalkNet::DECK)
        l = &L_BRIDGE;
      else if (kind == WalkNet::TOWN)
        l = &L_JERSEY;
      else if (kind == WalkNet::PATH || kind == WalkNet::DRIVE)
        l = &L_PARK;
      else if (gEnv.night() > .6f && r.chance(.4f))
        l = &L_NIGHT;
      else if (ds == DS_MIDTOWN && n.look.bag == 3)
        l = &L_BIZ;
      speak(n, *l);
      return;
    }
  }
  // Something to stop for: whatever is near on this pavement, or just a moment to himself.
  void pause(int i) {
    Npc &n = npc[i];
    n.stopT = r.r(7, 26);
    const auto &l = at(n.link);
    if (l.kind == WalkNet::CROSS || l.kind == WalkNet::DRIVE || n.jog || n.limp > 0 || (n.mate >= 0 && !n.lead)) return;
    float s = dot(n.p - l.p, l.d);
    if (l.kind != WalkNet::PATH && l.kind != WalkNet::PLAZA && (s < 5 || s > l.len - 5)) return;
    auto go = [&](vec3 g, float yaw, int act, float t) {
      n.mode = M_GO;
      n.goal = g;
      n.goal.y = n.p.y;
      n.face = yaw;
      n.act = act;
      n.fuss = t;
      n.t = 0;
      n.think = 0;
    };
    const bool alone = n.mate < 0, hands = !n.kit && !n.look.hold;
    const vec3 rt = side(l.d);
    if (alone && !(n.kit & (KT_PRAM | KT_DOG)))
      for (size_t k = 0; k < sites.size(); k++) {
        Site &q = sites[k];
        vec3 d = q.p - n.p;
        if (q.who >= 0 || q.cool > 0 || q.kind == ST_VEND || fabsf(d.x) > 8 || fabsf(d.z) > 8 || fabsf(d.y) > 1.2f || dot(d, l.d) < -1 || crowded(q.p, .5f, i))
          continue;
        float w = q.kind == ST_COUNTER  ? .5f
                  : q.kind == ST_BOOTH  ? .3f
                  : q.kind == ST_NEWS   ? .3f
                  : q.kind == ST_BUS    ? .25f
                  : q.kind == ST_PICNIC ? 0.f
                  : gEnv.rain > .3f     ? 0.f
                                        : .22f;
        if (n.kit && q.kind != ST_BUS) w = 0;
        if (!r.chance(w)) continue;
        if (q.kind == ST_COUNTER) {
          bool open = false;
          for (auto &m : folk()) open |= m.on && m.vendor && m.mode == M_STAND && len(m.p - q.p) < 3.2f;
          if (!open) continue;
        }
        n.site = (int)k;
        q.who = i;
        bool seat = q.kind == ST_SEAT || q.kind == ST_BUSSEAT || q.kind == ST_LEDGE;
        const int action = q.kind == ST_COUNTER         ? AC_BUY
                           : q.kind == ST_BOOTH        ? AC_BOOTH
                           : q.kind == ST_NEWS         ? AC_SHOP
                           : q.kind == ST_BUS          ? AC_BUS
                           : r.chance(.4f) && !n.look.hold ? AC_PAPER
                                                         : AC_REST;
        const float duration = seat                    ? r.r(25, 90)
                               : q.kind == ST_BUS      ? r.r(20, 60)
                               : q.kind == ST_BOOTH    ? r.r(14, 40)
                               : q.kind == ST_COUNTER  ? r.r(7, 12)
                                                       : r.r(5, 12);
        go(seat ? q.p + yawDir(q.yaw) * .55f : q.p, q.yaw, action, duration);
        return;
      }
    const bool street = l.kind == WalkNet::SIDE || l.kind == WalkNet::TOWN;
    const float ks = kerbSide(l), u = r.f();
    if (gSeat->hero.mode == PM_BOARD && len(n.p - me) < 17 && r.chance(.6f)) {
      go(n.p + l.d * .8f, toYaw(me - n.p), AC_WATCH, r.r(5, 14));
      return;
    }
    if (street && alone && hands && u < .10f && districtAt(n.p) != DS_JERSEY) {
      vec3 g = l.p + l.d * (s + 2) + rt * (ks * 1.75f);
      if (!blocked(g, .3f) && !crowded(g, 1, i)) {
        go(g, toYaw(rt * ks), AC_HAIL, r.r(7, 18));
        return;
      }
    }
    if (street && u < .62f && l.p.y < 1) {  // a shop window, or the wall between two of them to lean and wait at
      vec3 o = l.p + l.d * (s + r.r(1.5f, 3)) + vec3{0, 1.2f, 0};
      float w = W.ray(o, rt * -ks, 5.2f);
      if (w > .9f && w < 5) {
        vec3 g = o + rt * (-ks * (w - (u < .40f ? .75f : .42f))) - vec3{0, 1.2f, 0};
        if (!crowded(g, .8f, i) && !blocked(g, .22f)) {
          bool shop = u < .40f || !alone;
          const float yaw = toYaw(rt * (shop ? -ks : ks)) + r.r(-.15f, .15f);
          const int action = shop    ? AC_SHOP
                             : hands ? (r.chance(.5f)   ? AC_SMOKE
                                        : r.chance(.5f) ? AC_PAPER
                                                        : AC_CALL)
                                     : AC_REST;
          const float duration = shop ? r.r(4, 11) : r.r(12, 40);
          go(g, yaw, action, duration);
          return;
        }
      }
    }
    vec3 g = n.p + l.d * 1.1f + rt * ((street ? -ks : n.id & 1 ? 1.f : -1.f) * .7f);
    if (blocked(g, .3f) || crowded(g, .9f, i)) return;
    const float in = toYaw(rt * (street ? ks : -1.f)) + r.r(-.6f, .6f);
    if (!alone) {
      go(g, toYaw(l.d), AC_CHAT, r.r(6, 18));
      return;
    }
    if (!hands) return;
    if (n.tourist) {
      const float yaw = r.r(0, TAU);
      const int action = r.chance(.7f) ? AC_PHOTO : AC_MAP;
      const float duration = r.r(5, 13);
      go(g, yaw, action, duration);
      return;
    }
    const int action = r.chance(.4f) ? AC_TEXT : r.chance(.5f) ? AC_CALL : AC_SMOKE;
    const float duration = r.r(6, 18);
    go(g, in, action, duration);
  }
  static bool blocked(vec3 p, float rad) {
    return solidNear(p, rad, [&](const Solid &s) {
      float u, v;
      return std::max(s.ya, s.yb) > p.y + .3f && s.y0 < p.y + 1.7f && s.local(p.x, p.z, u, v, rad) && s.over(u, v) > p.y + .3f;
    });
  }

  // Lying about, then getting up.
  void ragged(Npc &n, int i, float dt) {
    Ragdoll &q = rag[n.rag];
    const bool out = n.hp <= 0;
    if (out && q.settled()) {
      n.downT += dt;
      q.t += dt;
    } else
      q.step(dt);
    vec3 b = q.p[J_PELVIS];
    if (q.upT >= 0) {
      n.p = q.foot;
      n.yaw = q.yaw;
    } else
      n.p = {b.x, std::min(b.y, W.ground(b.x, b.z, b.y + .3f).y), b.z};
    n.v = n.slide = {0, 0, 0};
    n.sp = 0;
    n.react = 0;
    if (q.upT < 0) {
      if (!out && q.settled() && q.t > .9f) q.rise();
      return;
    }
    if (!q.standing()) return;
    n.p = q.foot;
    n.yaw = n.face = q.yaw;
    n.dir = yawDir(n.yaw);
    ragOf[n.rag] = -1;
    n.rag = -1;
    n.kit &= ~KT_UMBRELLA;
    n.a = n.b = 0;
    if (q.slam > 5 || n.hp < .55f) n.limp = r.r(9, 24);
    n.stun = .3f;
    n.gy = n.p.y;
    if (n.puppet) {
      n.mode = M_PUPPET;
      return;
    }
    if (n.car >= 0) {
      const Vehicle &c = cars.v[n.car];
      if (c.on && len(c.p - n.p) < 45 && n.guts > .3f) {
        n.mode = M_CHASE;
        n.t = 0;
        n.limp = 0;
        n.fuss = 6 + 12 * n.guts;
        speak(n, robbed(n.car), true);
        shout(n, .5f);
        return;
      }
      n.car = -1;
      report(n.p, 40, 1);
      resume(n);
      n.dread = .25f;
      n.from = c.p;
      n.fuss = 6;
      n.lines = &L_FLEE;
      n.limp = 0;
      return;
    }
    if (n.mood && isPlayer(n.by)) {
      provoke(i, n.from);
      if (n.mode == M_FIGHT) return;
    }
    speak(n, L_RISE, true);
    resume(n);
    if (n.mode == M_WALK && isPlayer(n.by) && len(n.p - me) < 12 && n.limp <= 0) {
      n.dread = .2f;
      n.from = me;
      n.fuss = 7;
    }
    n.stopT = 30;
  }
  // The phase that keeps the feet where they are while the body moves on.
  static void stride(Npc &n, float dt) {
    float v = n.sp;
    n.phase += v < 2.1f && (n.mode != M_FLEE || v < 2) ? v * dt * 4.75f / n.look.scale : v * dt * TAU / strideOf(v);
    if (n.phase > 1000 * TAU) n.phase -= 1000 * TAU;
  }
  void heel(Npc &n, float dt) {  // the dog: keeps to his left on a slack leash and stops to sniff
    vec3 g = n.p + yawDir(n.yaw) * (n.sp > .3f ? .95f : .5f) - side(yawDir(n.yaw)) * .55f, d = flat(g - n.pet);
    float L = len(d);
    if (len(n.pet - n.p) > 4) {
      n.pet = g;
      n.petV = 0;
    }
    float v = n.sp < .3f && L < .7f ? 0 : clampf(L * 2.6f, 0, std::max(1.6f, n.sp * 1.5f));
    n.petV = damp(n.petV, v, 6, dt);
    if (L > .02f) n.pet += d * (std::min(n.petV * dt, L) / L);
    if (L > .15f && n.petV > .1f) n.petYaw += wrapPi(toYaw(d) - n.petYaw) * (1 - expf(-6 * dt));
    vec3 nn;
    if ((tick + n.id) % 4 == 0) {
      W.collide(n.pet, .17f, .3f, .6f, nn);
      n.pet.y = damp(n.pet.y, W.ground(n.pet.x, n.pet.z, n.p.y + .5f).y, 14, dt * 4);
    }
    n.petPh += n.petV * dt * 7.6f / petSize(n.id);
    if (n.petV < .05f) n.petPh += dt * .4f;
  }

