  // Returns true when the player ran into him.
  bool person(int i, float dt, bool bailed) {
    Npc &n = npc[i];
    if (n.lk < 0) {
      n.lk = gWardrobe.put(n.look);
      n.home = n.goal = n.p;
      n.face = n.yaw;
      n.gy = n.p.y;
      if (n.want == 0) n.mode = M_STAND;
    }
    n.sayT -= dt;
    n.stun -= dt;
    n.cool -= dt;
    n.eyeT -= dt;
    n.bite -= dt;
    n.limp -= dt;
    n.cheer = std::max(0.f, n.cheer - dt * .42f);
    n.clap = std::max(0.f, n.clap - dt * .3f);
    if (n.rag >= 0) {
      ragged(n, i, dt);
      return false;
    }
    if (n.mode == M_DOWN) {
      n.downT += dt;
      if (n.hp > 0 && n.downT > 14) {
        n.limp = 15;
        resume(n);
      }
      return false;
    }
    if (n.puppet) {
      n.sp = len(flat(n.v));
      stride(n, dt);
      return false;
    }
    const vec3 to = flat(n.p - me), at0 = n.p;
    const float d = len(to), dy = me.y - n.p.y;
    const bool near = d < 38, slot_ = (tick + i) % 4 == 0;
    bool hit_ = false;
    if (n.hypeT > 0 && (n.hypeT -= dt) <= 0) {
      if (n.fan || r.chance(.55f))
        n.cheer = std::max(n.cheer, n.hype);
      else
        n.clap = 1;
      if (r.chance(.4f)) speak(n, n.lines ? *n.lines : L_CHEER);
    }
    if (n.dread > 0 && (n.dread -= dt) <= 0 && up(n) && !upset(n)) {
      const Lines *l = n.lines;
      flee(i, n.from, n.fuss);
      if (r.chance(.5f)) speak(n, l ? *l : L_FLEE);
      if (r.chance(.3f)) shout(n, .35f);
    }
    if (slot_ && (tick + i) % 12 == 0 && d < 14 && gSeat->hero.aim > .3f && up(n) && !upset(n) && gSeat->hero.weapon >= WP_PISTOL && !gSeat->hero.dead &&
        W.clear(n.p + vec3{0, 1.5f, 0}, me + vec3{0, 1.3f, 0})) {
      if (aimedAt(n) && n.guts > .24f && d < 11) {
        if (n.mode == M_SIT) unseat(n);
        part(i);
        if (!n.vendor) leave(n);
        n.mode = M_HANDS;
        n.t = 0;
        n.a = 0;
        n.hold = HD_NONE;
        n.kit &= ~KT_UMBRELLA;
        n.fuss = r.r(1.6f, 4);
        speak(n, L_AIMED, true);
      } else if (d < 11) {
        startle(n, me, .8f);
        n.dread = r.r(.1f, .7f);
        n.from = me;
        n.fuss = 9;
        n.lines = &L_GUN;
      }
    }

    // ---- what he is about: where to, how fast, and what his hands do
    float speed = 0, face = n.face, arm = 0, talk = 0;
    bool keep = false, turnTo = false, collide = true;
    const bool excited = n.cheer > .22f && d < 24;
    const Npc *m = n.mate >= 0 ? &npc[n.mate] : nullptr;
    n.t += dt;
    switch (n.mode) {
      case M_WALK: {
        if (n.link < 0) {
          n.link = net.find(n.p, 34);
          if (n.link < 0) {
            n.mode = M_STAND;
            n.home = n.goal = n.p;
            n.face = n.yaw;
            break;
          }
        }
        keep = true;
        arm = n.hold ? 1.f : 0.f;
        if (n.hold == HD_CALL && n.act == AC_CALL && n.t > 45) {
          n.hold = HD_NONE;
          n.act = AC_NONE;
        }
        if (n.hold == HD_EAT && n.t > 28) n.hold = HD_NONE;
        if (n.limp > 0 && n.hold == HD_NONE) n.hold = HD_LIMP;
        if (n.hold == HD_LIMP && n.limp <= 0) n.hold = HD_NONE;
        if (m && !n.lead) {
          n.link = m->link;
          n.next = m->next;
          keep = false;
          if (m->mode == M_WALK) {
            vec3 u = len(m->v) > .2f ? norm(m->v) : yawDir(m->yaw);
            n.goal = m->p + u * .9f + side(u) * n.lat;
            float a = dot(m->p - n.p, u);
            speed = clampf(m->sp + a * 1.3f, 0, 2);
            if (m->sp < .1f && len(m->p - n.p) < 1.3f) speed = 0;
            turnTo = speed < .05f;
            face = m->yaw;
          } else {
            n.goal = m->goal + yawDir(m->face) * .85f;
            speed = std::min(n.want, len(flat(n.goal - n.p)) * 2);
            turnTo = true;
            face = m->act == AC_CHAT ? m->face + PI : m->face;
            if (speed < .25f) speed = 0;
          }
          if (len(m->p - n.p) > 9) part(i);
          break;
        }
        bool go = n.slow > 0 || slot_ ? follow(n, 2.6f, false) : true;
        const auto &l = at(n.link);
        speed = n.want * (n.limp > 0 ? .56f : 1.f);
        if (l.kind == WalkNet::CROSS) {
          bool late = l.nd < 0 || !gMap.walk(l.nd, l.ph, gTime, 2.5f);
          speed = std::max(speed, late ? 2.05f : 1.35f);
          if (n.limp > 0) speed = 1;
        }
        if (!go) {
          float D = len(flat(n.goal - n.p));
          speed = D < .35f ? 0 : std::min(speed, D * 1.8f);
          turnTo = speed == 0;
          face = toYaw(at(n.next).d);
          if (speed == 0) n.slow = 0;
        }
        if (excited && l.kind != WalkNet::CROSS) {
          speed = 0;
          turnTo = true;
          face = toYaw(-to);
        } else if (l.kind != WalkNet::CROSS && go && (n.stopT -= dt) < 0)
          pause(i);
        break;
      }
      case M_GO: {
        float D = len(flat(n.goal - n.p));
        speed = std::min(n.want, D * 2.4f + .1f);
        if (D < .10f || (n.t > 5 && D < .4f)) {
          n.t = 0;
          n.p.x = D < .1f ? n.goal.x : n.p.x;
          n.p.z = D < .1f ? n.goal.z : n.p.z;
          if (n.site >= 0 && n.site < (int)sites.size() &&
              (sites[n.site].kind == ST_SEAT || sites[n.site].kind == ST_BUSSEAT || sites[n.site].kind == ST_LEDGE))
            sit(n, sites[n.site]);
          else
            n.mode = M_ACT;
        } else if (n.t > 9)
          resume(n);
        break;
      }
      case M_ACT:
      case M_STAND: {
        const bool stand = n.mode == M_STAND;
        vec3 h = stand ? n.home : n.goal;
        float D = len(flat(h - n.p));
        if (D > (stand ? .14f : .35f) && n.stun <= 0 && n.cool < .3f && n.want > 0) {
          n.goal = h;
          speed = std::min(1.3f, D * 1.9f);
        }
        turnTo = speed < .3f;
        arm = 1;
        if (n.fan && d < 26 && gSeat->hero.veh < 0 && (spd > 1 || d < 7)) face = toYaw(-to);
        if (excited) {
          face = toYaw(-to);
          arm = 0;
        }
        switch (n.act) {
          case AC_TEXT:
            n.hold = HD_TEXT;
            break;
          case AC_CALL:
            n.hold = HD_CALL;
            break;
          case AC_BOOTH:
            n.hold = HD_BOOTH;
            break;
          case AC_SMOKE:
            n.hold = HD_SMOKE;
            if (near && (tick + i * 5) % 300 == 0)
              fx.add(n.p + vec3{0, 1.55f, 0} + yawDir(n.yaw) * .2f, yawDir(n.yaw) * .35f + vec3{0, .25f, 0}, 1.6f, .03f, .16f, {.8f, .8f, .8f}, .22f,
                     Fx::VAPOUR, -.1f);
            break;
          case AC_PAPER:
            n.hold = HD_PAPER;
            break;
          case AC_PHOTO:
            n.hold = HD_CAMERA;
            break;
          case AC_MAP:
            n.hold = HD_MAP;
            break;
          case AC_HAIL:
            n.hold = HD_HAIL;
            arm = sinf(gTime * .8f + i) > -.45f ? 1.f : 0.f;
            break;
          case AC_BUY:
            n.hold = n.t > n.fuss * .55f ? HD_EAT : HD_NONE;
            if (n.t < n.fuss * .5f) talk = 1;
            break;
          case AC_VEND:
            n.hold = HD_TONGS;
            if (d < 3 && gSeat->hero.veh < 0) look(n, me, .3f);
            break;
          case AC_NOD:
            n.hold = HD_NOD;
            break;
          case AC_DANCE:
            n.hold = HD_DANCE;
            break;
          case AC_COPS:
            n.hold = HD_CALL;
            talk = .5f;
            if (n.t > n.fuss) {
              calls.push_back({n.from, gTime});
              if (calls.size() > 8) calls.erase(calls.begin());
            }
            break;
          case AC_CHAT:
            talk = 1;
            break;
          case AC_WATCH:
            if (n.fan || gSeat->hero.mode == PM_BOARD) {
              n.hold = n.guts > .5f ? HD_FOLD : HD_NONE;
              if (d < 30) look(n, me + vec3{0, 1, 0}, .3f);
            }
            break;
          case AC_BUS:
            if (n.link >= 0) look(n, n.p + yawDir(n.face - .9f) * 9, .2f);
            break;
          default:
            break;
        }
        if (!stand && n.t > n.fuss && !excited) {
          int eat = n.act == AC_BUY ? HD_EAT : HD_NONE;
          if (m) {
            npc[n.mate].stopT = 30;
            npc[n.mate].mode = M_WALK;
          }
          resume(n);
          n.hold = eat;
          if (n.site >= 0) leave(n);
        }
        break;
      }
      case M_SIT: {
        const bool leaving = n.t > n.fuss && !n.vendor && n.fuss > 0;
        n.a = clampf(n.a + (leaving ? -dt : dt) * 1.5f, 0, 1);
        collide = false;
        turnTo = true;
        arm = n.act == AC_PAPER && n.a > .95f ? 1.f : 0.f;
        if (n.act == AC_PAPER) n.hold = HD_PAPER;
        if (n.site < 0 && !leaving) n.fuss = .01f;
        if ((tick + i) % 90 == 0) {
          n.pal = -1;
          for (int k = 0; k < NPC_N; k++)
            if (k != i && npc[k].on && npc[k].mode == M_SIT && len(npc[k].p - n.p) < 1.5f) n.pal = k;
        }
        if (n.pal >= 0 && npc[n.pal].mode != M_SIT) n.pal = -1;
        if (n.act == AC_BUY) n.hold = HD_EAT, arm = n.a > .95f ? 1.f : 0.f;
        if (leaving && n.a <= 0) {
          unseat(n);
          resume(n);
        }
        break;
      }
      case M_FLEE: {
        if (n.link >= 0) {
          follow(n, 3.2f, true);
          speed = n.limp > 0 ? 1.4f : n.kit & KT_PRAM ? 3 : lerp(3.6f, 5.3f, fmodf(n.id * .377f, 1.f)) * lerp(1.f, .72f, smooth(6, 14, n.t));
          keep = n.t > 1.2f;
        } else {
          n.goal = n.p + norm(flat(n.p - n.from)) * 5;
          speed = 4;
        }
        if (n.t > n.fuss && len(n.p - n.from) > 13) {
          n.v = n.v * .6f;
          resume(n);
          n.react = .5f;
        } else if (n.t > n.fuss + 6)
          resume(n);
        break;
      }
      case M_COWER:
        n.a = clampf(n.a + (n.t > n.fuss ? -dt * 2 : dt * 4), 0, 1);
        if (n.t > n.fuss && n.a <= 0) {
          vec3 f = n.from;
          resume(n);
          if (len(f - n.p) < 15) n.guts = std::max(n.guts, .26f), flee(i, f, 6);
        }
        break;  // now he runs: whoever only ducks again never gets up
      case M_HANDS: {
        turnTo = true;
        face = toYaw(-to);
        look(n, me + vec3{0, 1.4f, 0}, .3f);
        bool still = aimedAt(n) && !gSeat->hero.dead;
        if (still) n.fuss = std::max(n.fuss, n.t + .7f);
        if (n.t > n.fuss) flee(i, me, 10);
        break;
      }
      case M_GAWK: {
        float D = len(flat(n.goal - n.p));
        speed = D > .15f && n.t < 9 ? std::min(n.want * 1.35f, D * 2) : 0;
        turnTo = speed < .3f;
        face = toYaw(n.eye - n.p);
        if (turnTo) {
          arm = 1;
          n.hold = n.act == AC_PHOTO                       ? HD_CAMERA
                   : n.act == AC_COPS                      ? HD_CALL
                   : n.id % 5 == 0 && fmodf(n.t, 6) < 2.5f ? HD_POINT
                   : n.id % 3 == 0                         ? HD_FOLD
                                                           : HD_NONE;
          if (r.chance(.05f * dt)) speak(n, *n.lines);
          talk = n.id % 4 == 1 ? .8f : 0;
        }
        n.eyeT = .3f;
        if (n.t > n.fuss) resume(n);
        break;
      }
      case M_DIVE:
        n.a += dt;
        n.sp = 0;
        speed = 0;
        n.v = n.dir * (4.4f * smooth(.02f, .12f, n.a) * smooth(.75f, .42f, n.a));
        if (n.a > .78f) {
          n.v = {0, 0, 0};
          n.a = 0;
          n.stun = .25f;
          vec3 f = n.from;
          if (n.guts > .55f) {
            resume(n);
            n.stopT = 20;
            look(n, f, 3);
            n.react = .4f;
          } else {
            n.mode = M_WALK;
            flee(i, f, 6);
          }
        }
        break;
      case M_CHASE: {
        const Vehicle &c = cars.v[std::max(0, n.car)];
        bool mine = c.on && gSeat->hero.veh == n.car;
        vec3 g = c.p - c.right() * (c.s().half.z + .45f) * sgn(-dot(n.p - c.p, c.right()));
        n.goal = g;
        float D = len(flat(g - n.p));
        speed = D < .3f ? 0 : 5.4f;
        look(n, c.p + vec3{0, 1, 0}, .3f);
        if (fmodf(n.t, 2.6f) < dt) {
          speak(n, robbed(n.car));
          shout(n, .35f);
        }
        if (mine && D < .75f && len(c.v) < 2.2f && gSeat->hero.mode == PM_CAR && n.t > .6f) {
          gEvents.push(EV_JACK, n.p, 0, n.car, DR_CIVIL);
          speak(n, L_YANK, true);
          shout(n, .5f);
          n.car = -1;
          n.mode = M_FIGHT;
          n.t = 0;
          n.a = 9;
          n.fuss = 14;
          n.cool = 1.2f;
          break;
        }
        if (n.t > n.fuss || !mine || D > 60) {
          n.car = -1;
          resume(n);
          if (n.mode == M_WALK) {
            n.mode = M_ACT;
            n.act = AC_COPS;
            n.goal = n.p;
            n.face = toYaw(c.p - n.p);
            n.from = c.p;
            n.t = 0;
            n.fuss = 7;
          }
        }
        break;
      }
      case M_FIGHT: {  // his turn: circle in, and swing when there is somebody to hit
        static const float LEN[] = {.42f, .5f, .6f, .7f}, AT[] = {.10f, .15f, .21f, .24f};
        bool on = gSeat->hero.mode == PM_FOOT || gSeat->hero.mode == PM_BOARD;
        n.goal = me;
        look(n, me + vec3{0, 1.5f, 0}, .3f);
        int k = (int)n.b;
        turnTo = true;
        face = toYaw(-to);
        if (n.a < 9) {
          float a0 = n.a;
          n.a += dt;
          if (a0 < AT[k] && n.a >= AT[k] && on && d < 1.25f && fabsf(dy) < 1) {
            float f = k == 3 ? 4.2f : k == 2 ? 3 : 1.4f;
            gEvents.push(EV_PUNCH, me + vec3{0, 1.35f, 0} + norm(to) * .15f, f, gSeat->ped(), DR_CIVIL);
            noiseAt(SX_PUNCH, me, .6f, r.r(.9f, 1.1f));
          }
          if (n.a > LEN[k] + .1f) {
            n.a = 9;
            n.cool = r.r(.25f, .9f);
          }
        } else if (d > .98f)
          speed = d > 2 ? 4.6f : 1.5f;
        else if (n.cool <= 0 && on && n.stun <= 0) {
          n.a = 0;
          n.b = (float)(r.chance(.12f) ? 3 : r.i(3));
        }
        if (n.t > n.fuss || d > 24 || gSeat->hero.dead || (gSeat->hero.veh >= 0 && d > 3)) {
          speak(n, L_ANGRY);
          resume(n);
        }
        break;
      }
      default:
        break;
    }

    // ---- the player close by: a near miss gets a sidestep, contact a stumble
    const vec3 sd = spd > .1f ? flat(mv) / spd : vec3{1, 0, 0};
    const bool level = fabsf(dy) < 1.35f && gSeat->hero.veh < 0 && gSeat->hero.mode != PM_RAGDOLL &&
        !gSeat->hero.dead, fast = gSeat->hero.mode == PM_BOARD || spd > 4;
    if (n.mode == M_SIT && gSeat->hero.mode == PM_BOARD && spd > 2.4f && d < 13 && n.site >= 0 &&
        (sites[n.site].kind == ST_LEDGE || sites[n.site].kind == ST_SEAT)) {
      float ah = dot(to, sd);
      if (ah > 0 && ah < spd * 1.25f + 1 && len(to - sd * ah) < 1.1f) {
        n.slide = yawDir(n.yaw) * 3.6f;
        unseat(n);
        resume(n);
        n.cool = 1.7f;
        look(n, me, 3);
        speak(n, L_NEAR);
        shout(n, .2f);
      }
    }  // hops off the ledge before the board arrives
    if (!bailed && level && fast && n.stun <= 0 && n.mode != M_SIT && n.mode != M_DIVE && n.mode != M_FIGHT && spd > 2.4f && d < 9) {
      float ah = dot(to, sd);
      vec3 off = to - sd * ah;
      float w = len(off);
      if (n.cool > 0 && ah > -.3f && ah < 6) n.cool = std::max(n.cool, .7f);
      if (ah > 0 && ah < spd * .80f + .4f && w < .85f && (n.cool < .55f || (w < .6f && len(n.slide) < 1))) {
        vec3 away = w > .06f ? off / w : side(sd) * (i & 1 ? 1.f : -1.f);
        auto free = [&](vec3 u) { return !blocked(n.p + u * .55f, .22f) && !blocked(n.p + u, .22f); };
        if (!free(away)) {
          if (free(-away))
            away = -away;
          else
            away = sd;
        }
        float need = std::max(.35f, 1.f - w * (dot(away, off) > 0 ? 1.f : -1.f));
        n.slide = away * (need * 5.2f);
        n.cool = 1.5f;
        look(n, me, 2.5f);
        if (n.mode == M_GO || n.mode == M_ACT) resume(n);
        if (r.chance(.65f)) {
          speak(n, L_NEAR);
          shout(n, .22f);
        }
      }
    }
    if (!bailed && level && n.stun <= 0 && d < .47f && spd > (gSeat->hero.mode == PM_BOARD ? 1.1f : 3.4f) && n.mode != M_FIGHT && dy > -1.2f &&
        (n.mode != M_SIT || gSeat->hero.mode == PM_BOARD)) {
      hit_ = true;
      n.stun = 1.4f;
      n.cool = 2.2f;
      look(n, me, 3);
      if (n.mode != M_SIT) n.slide = norm(sd + norm(to + sd * .01f) * .7f) * std::min(4.8f, 2.6f + spd * .28f);
      if (n.mode == M_GO || n.mode == M_ACT) resume(n);
      speak(n, L_BUMP, true);
      shout(n, .34f);
    }

    // ---- move
    if (n.stun > 0 || (n.cool > .6f && n.mode != M_FIGHT && n.mode != M_FLEE && n.mode != M_CHASE)) speed = 0;
    if (n.mode != M_DIVE) {
      if (speed > .05f && (n.think -= dt) <= 0) {
        n.think = (near ? .10f : .22f) + .04f * (i & 3) * .5f;
        steer(n, i, speed, keep);
      }
      vec3 want = n.dir * (speed * (speed > 0 && n.next >= 0 && n.slow == 0 && n.mode == M_WALK ? 0.f : n.slow));
      if (speed <= .05f) want = {0, 0, 0};
      n.v = damp(n.v, want, n.stun > 0 ? 5 : n.mode == M_FLEE ? 4 : 6.5f, dt);
    }
    n.slide = damp(n.slide, {0, 0, 0}, 5.2f, dt);
    if (n.mode != M_SIT) {
      const vec3 from = n.p;
      n.p += (n.v + n.slide) * dt;
      const bool moves = dot(n.v, n.v) + dot(n.slide, n.slide) > .01f;
      if (moves && collide && (near || slot_)) {
        vec3 nn;
        W.collide(n.p, .23f, .34f, 1.7f, nn);
      }
      if (slot_ && moves) {
        for (auto &c : cars.v)
          if (carNear(c, n.p, .5f))
            for (float h : {.5f, 1.1f}) {
              vec3 nn;
              float dp = carBall(c, n.p + vec3{0, h, 0}, .26f, nn);
              if (dp > 0) n.p += norm(flat(nn)) * std::min(dp, .12f);
            }
      }
      if (n.rag < 0 && brink(from, n.p)) n.p.x = from.x, n.p.z = from.z;
      if (near || slot_) n.gy = W.ground(n.p.x, n.p.z, n.p.y + .45f).y;
      n.p.y = n.p.y < n.gy ? damp(n.p.y, n.gy, 16, dt) : std::max(n.gy, n.p.y - std::max(.4f, (n.p.y - n.gy) * 9) * dt);
    }
    float sp = len(flat(n.p - at0 - n.slide * dt)) / dt;
    n.sp = n.mode == M_SIT || n.mode == M_DIVE ? 0 : damp(n.sp, sp > 12 ? 0 : sp, 14, dt);
    if (n.sp < .04f) n.sp = 0;
    stride(n, dt);
    if (n.kit & KT_DOG) heel(n, dt);
    if (speed > .5f && n.mode != M_FIGHT) {
      n.stuck += dt;
      if (n.stuck > 2.2f) {
        if (len(flat(n.p - n.was)) < .45f) unstick(n, i);
        n.stuck = 0;
        n.was = n.p;
      }
    } else {
      n.stuck = 0;
      n.was = n.p;
    }
    const vec3 mvd = n.v;
    if (n.mode != M_SIT && n.mode != M_DIVE) {
      if (dot(flat(mvd), flat(mvd)) > .06f && !turnTo)
        face = toYaw(mvd);
      else if (n.cool > .1f && n.mode != M_FLEE)
        face = toYaw(-to);
      else if (!turnTo)
        face = n.yaw;
      float cap = n.mode == M_FLEE || n.mode == M_FIGHT ? 9.f : 4.5f;
      n.yaw = wrapPi(n.yaw + clampf(wrapPi(face - n.yaw) * (1 - expf(-(cap + 2.5f) * dt)), -cap * dt, cap * dt));
    }

    // ---- the finer points of his pose
    if (n.mode == M_SIT && n.pal >= 0 && n.act != AC_PAPER) m = &npc[n.pal];
    const int other = m ? (int)(m - npc) : -1;
    const bool pals = m && len(m->p - n.p) < 2 && n.cool <= 0 && n.cheer < .05f && n.mode != M_FLEE;
    if (pals) {
      bool first = std::min(i, other) == i;
      talk = (sinf(gTime * .55f + std::min(i, other) * 1.7f) > 0) == first ? 1.f : 0.f;
    }
    float tr = n.stun > 0 ? .9f * smooth(.1f, 1.f, n.stun) : n.cool > .75f && n.cool < 1.6f ? .8f : 0;
    n.react = damp(n.react, tr, tr > n.react ? 12 : 2.2f, dt);
    n.talk = damp(n.talk, talk, 4, dt);
    if (n.cool > 0 || n.cheer > .1f) arm = 0;
    n.phone = damp(n.phone, n.hold ? arm : 0, 5, dt);
    float gz = 0;
    vec3 look_ = n.eye;
    bool eye = n.eyeT > 0;
    if (!eye && d < (n.fan ? 26.f : 7.f) && fabsf(dy) < 6 && ((gSeat->hero.mode == PM_BOARD && spd > 2) || n.fan || bailed || n.cool > 0)) {
      eye = true;
      look_ = me;
    }
    if (!eye && pals) {
      eye = true;
      look_ = m->p;
    }
    if (eye)
      gz = wrapPi(toYaw(look_ - n.p) - n.yaw);
    else if (n.mode == M_WALK && !n.jog)
      gz = .35f * sinf(gTime * .31f + n.id) * smooth(.4f, .9f, sinf(gTime * .17f + n.id * 2.3f));
    if (fabsf(gz) > 2.0f || (n.phone > .5f && n.hold != HD_CALL && n.hold != HD_SMOKE && n.hold != HD_FOLD && n.hold != HD_POINT && n.hold != HD_TONGS)) gz = 0;
    n.gaze = damp(n.gaze, clampf(gz, -1.15f, 1.15f), 5, dt);
    return hit_;
  }
  // No progress for a while: turn round, or give up on what he was heading for.
  void unstick(Npc &n, int i) {
    if (n.mode == M_WALK && n.link >= 0 && (n.lead || n.mate < 0)) {
      n.lat = -n.lat;
      n.think = 0;
      if (++n.b >= 2) {
        n.b = 0;
        n.link = at(n.link).rev;
        n.next = -1;
        n.dir = at(n.link).d;
      }
    } else if (n.mode == M_WALK)
      part(i);
    else if (n.mode == M_FLEE) {
      if (n.link >= 0) {
        n.link = at(n.link).rev;
        n.next = -1;
      }
      if (n.guts < .5f) {
        n.mode = M_COWER;
        n.t = n.a = 0;
        n.fuss = 4;
      }
    } else if (n.mode == M_STAND && n.edit) {  // his place is where the level says: he tries another way for a moment
      n.dir = yawDir(r.r(0, TAU));
      n.slow = 1, n.think = .9f;
    } else if (n.mode == M_STAND)
      n.home = n.p;
    else if (n.mode == M_GAWK)
      n.goal = n.p;
    else if (n.mode != M_FIGHT)
      resume(n);
  }
