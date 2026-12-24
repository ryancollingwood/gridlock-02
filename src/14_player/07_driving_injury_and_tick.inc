  // ---- at the wheel ----
  void driving(const Input &in, float dt) {
    Vehicle &c = cars.v[gSeat->hero.veh];
    if (!c.on) {
      toFoot(freeNear(gSeat->hero.p, gSeat->hero.p.y + 1), gSeat->hero.yaw);
      return;
    }
    if (in.hit[K_ENTER] && sinceMode > .3f) {
      exit();
      return;
    }
    wire = std::max(0.f, wire - dt);
    if (c.door != 0) c.door = sgn(c.door) * std::max(0.f, fabsf(c.door) - dt * 3.6f);
    const bool two = c.s().cls != VC_CAR, air = !(c.contact[0] || c.contact[1] || c.contact[2] || c.contact[3]);
    VehCtl k;
    float v = c.speed(), go_ = axis(in, K_UP, K_DOWN);
    if (wire <= 0 && !gSeat->hero.dead) {
      if (go_ > 0) {
        if (v < -1.5f)
          k.brk = 1;
        else
          k.thr = 1;
      } else if (go_ < 0) {
        if (v > 1.2f)
          k.brk = 1;
        else
          k.thr = -1;
      }
    } else
      k.hand = true;
    k.steer = axis(in, K_RIGHT, K_LEFT);
    k.hand |= in.down[K_OLLIE];
    k.jump = in.down[K_OLLIE];
    k.horn = in.down[K_HORN] && c.kind != VK_POLICE;
    if (in.hit[K_HORN] && c.kind == VK_POLICE) c.siren = !c.siren;
    if (k.horn && in.hit[K_HORN]) gEvents.push(EV_HORN, c.p, 1, c.id, gSeat->driver());
    k.lean = two ? (in.down[K_MANUAL] || in.down[K_X] ? 1.f : air ? -go_ : 0) : 0;
    if (in.hit[K_RESET] && len(c.v) < 3 && c.up().y < .7f) {
      vec3 f = flat(c.fwd());
      if (len(f) < .1f) f = {1, 0, 0};
      c.q = qbasis(norm(f), {0, 1, 0});
      c.p.y = floorAt(c.p, c.p.y + 1.5f) + .35f;
      c.v = c.w = {0, 0, 0};
    }
    c.in = two ? bikeCtl(in, c) : k;
    gSeat->hero.p = two ? bikePos(c) : c.p;
    gSeat->hero.v = c.v;
    gSeat->hero.yaw = two ? bikeHeading(c) : c.yaw();
    if (two && waterY(c.p.x, c.p.z) > c.p.y + .4f)
      thrown(c.v * .6f);
    else if (waterY(c.p.x, c.p.z) > c.p.y + c.s().cy + c.s().half.y * .9f) {
      vec3 p = c.p;
      p.y = waterY(p.x, p.z) - 1.3f;
      c.driver = DR_NONE;
      c.in = VehCtl();
      int i = gSeat->hero.veh;
      gSeat->hero.veh = -1;
      gSeat->hero.p = p;
      vy = 0;
      swim0();
      ignoreCar = i;
      ignoreT = 3;
    }
  }

  // ---- knocked about ----
  void limp(const Input &in, float dt) {
    rag.slam = 0;
    rag.step(dt);
    rag.slam = std::min(rag.slam, 2 + 1.25f * fabsf(gSeat->hero.v.y) + .4f * len(flat(gSeat->hero.v)));
    if (rag.upT < 0) {
      gSeat->hero.p = rag.p[J_PELVIS] - vec3{0, .13f, 0};
      gSeat->hero.v = rag.vel();
      if (rag.slam > 9 && shake < .3f && !gSeat->hero.dead) {
        gSeat->hero.hurt((rag.slam - 9) * .035f);
        rag.slam = 0;
        shake = std::max(shake, .5f);
        snd.play(SX_BAIL, .7f);
      }
      vec3 up = rag.p[J_CHEST] - rag.p[J_PELVIS];
      if (len(flat(up)) > .1f) gSeat->hero.yaw = lerpAng(gSeat->hero.yaw, atan2f(up.z, up.x), 1 - expf(-3 * dt));
      if (gSeat->hero.dead) return;
      bool hurry = false;
      for (int k = K_UP; k <= K_MANUAL; k++) hurry |= in.hit[k];
      float wy = waterY(gSeat->hero.p.x, gSeat->hero.p.z);
      if (rag.wet && rag.t > 1 && wy - W.ground(gSeat->hero.p.x, gSeat->hero.p.z, gSeat->hero.p.y + .5f).y > 1.1f) {
        gSeat->hero.p.y = wy - 1.3f;
        loc = moved(rag.raw(), gSeat->hero.p, gSeat->hero.yaw, {0, 0, 0}, 0);
        vy = 0;
        swim0();
        return;
      }
      if (rag.settled() || (hurry && rag.t > .9f && len(gSeat->hero.v) < 1.2f)) {
        rag.rise();
        gSeat->hero.yaw = rag.yaw;
        if (!roomAt(rag.foot)) rag.foot = freeNear(rag.foot, rag.foot.y + .8f);
      }
      return;
    }
    gSeat->hero.v = {0, 0, 0};
    gSeat->hero.p = damp(gSeat->hero.p, rag.foot, 6, dt);
    gSeat->hero.yaw = rag.yaw;
    bool go_ = len(wish(in)) > .1f;
    if (rag.standing() || (go_ && rag.upT > 1.02f)) {
      vec3 f = rag.foot;
      float y = rag.yaw;
      Skel k = moved(rag.skel(look), f, y, {0, 0, 0}, 0);
      toFoot(f, y);
      loc = k;
      blend(.2f);
      if (!roomAt(gSeat->hero.p)) shift(freeNear(gSeat->hero.p, gSeat->hero.p.y + 1));
    }
  }
  // The end of the road: hospital or police station.
  struct Refuge {
    vec3 p;
    float yaw;
    const char *name;
  };
  static const Refuge &refuge(vec3 p, bool law) {
    static const Refuge H[] = {{{-77.6f, .14f, -888}, -PI * .5f, "ST. CLEMENT'S HOSPITAL"},
                               {{1836.5f, .14f, 961}, -PI * .5f, "EAST RIVER HOSPITAL"},
                               {{977.6f, .14f, 345}, -PI * .5f, "MIDTOWN GENERAL"},
                               {{-1549, 40, -180}, 0, "PALISADE HOSPITAL"}},
                        P[] = {{{176, .14f, -541.4f}, 0, "18TH PRECINCT"},
                               {{176, .14f, 902.6f}, 0, "14TH PRECINCT"},
                               {{1408, .14f, -313.4f}, 0, "17TH PRECINCT"},
                               {{-1729, 40, -180}, 0, "PALISADE HEIGHTS POLICE"}};
    static const Refuge MH[] = {{{104.5f, 16.1f, -452.5f}, PI / 2, "CARLTON GATE HOSPITAL"},
                                {{-98.5f, 7, -10.5f}, 0, "COLLINS STREET CLINIC"},
                                {{24.5f, 8, 682.5f}, PI / 2, "ST KILDA ROAD HOSPITAL"},
                                {{-383.5f, 1.3f, 531.5f}, 0, "SOUTHBANK HOSPITAL"}},
                        MP[] = {{{-135.5f, 10.2f, -452.5f}, 0, "LONSDALE STREET POLICE"},
                                {{223.5f, 23, -37.5f}, PI / 2, "RUSSELL STREET POLICE"},
                                {{-130.5f, 3.5f, 245.5f}, 0, "FLINDERS STREET POLICE"},
                                {{-210.5f, 2.7f, 640.5f}, 0, "CITY ROAD POLICE"}};
    const Refuge *t = melbourne() ? law ? MP : MH : law ? P : H;
    int b = 0;
    for (int i = 1; i < 4; i++)
      if (len(t[i].p - p) < len(t[b].p - p)) b = i;
    return t[b];
  }
  float black() const { return fadeT; }  // 0 clear .. 1 black, for the camera
  void ending(float dt) {
    gSeat->hero.deadT += dt;
    if (gSeat->hero.dead && gSeat->hero.mode != PM_RAGDOLL && gSeat->hero.mode != PM_CAR) thrown(gSeat->hero.v * .6f);
    if (gSeat->hero.mode == PM_CAR) {
      cars.v[gSeat->hero.veh].in = VehCtl();
      cars.v[gSeat->hero.veh].in.brk = .6f;
    }
    fadeT = smooth(2.9f, 3.7f, gSeat->hero.deadT);
    if (gSeat->hero.deadT < 3.9f) return;
    bool law = gSeat->hero.busted;
    const Refuge &q = refuge(gSeat->hero.p, law);
    if (gSeat->hero.veh >= 0) {
      Vehicle &c = cars.v[gSeat->hero.veh];
      c.driver = DR_NONE;
      c.in = VehCtl();
      c.in.hand = true;
    }
    if (gSeat->hero.mode == PM_ENTER) stopEnter();
    gSeat->hero.dead = gSeat->hero.busted = false;
    gSeat->hero.deadT = 0;
    gSeat->hero.hp = 1;
    gSeat->hero.armor = 0;
    police.forgive();
    gSeat->hero.stamina = 1;
    gSeat->hero.cash -= std::min(gSeat->hero.cash / 2, std::max(100L, std::min(500L, gSeat->hero.cash / 10)));
    for (int i = 1; i < WP_N; i++) {
      gSeat->hero.has[i] = false;
      gSeat->hero.ammo[i] = 0;
    }
    gSeat->hero.weapon = WP_FISTS;
    if (gTaken == 1 || !tileReady(q.p)) W.stream(q.p, {0, 0, 0}, true);  // with several players it is there already: see Game::whereabouts
    vec3 p = freeNear(q.p, q.p.y + 1.2f);
    toFoot(p, q.yaw);
    board = true;
  }
  void events() {
    for (auto &e : gEvents.last) {
      if (e.type == EV_BAIL && gSeat->hero.veh >= 0 && e.who == gSeat->hero.veh) {
        vec3 u = gBikes[gSeat->hero.veh].fling * .95f;
        const int car = gBikes[gSeat->hero.veh].over;
        thrown(u + vec3{0, (car < 0 ? 1.5f : 3.4f) + std::min(3.f, e.mag * .08f), 0},
               cross(vec3{0, 1, 0}, norm(flat(u) + yawDir(gSeat->hero.yaw) * .01f)) * std::min(6.f, e.mag * .35f));
        rag.over = car;
      } else if (e.type == EV_CRASH && gSeat->hero.veh >= 0 && e.who == gSeat->hero.veh) {
        Vehicle &c = cars.v[gSeat->hero.veh];
        const float jolt = e.mag * (c.s().mass > 4000 ? .55f : 1);
        shake = std::max(shake, sat(jolt / 16));
        if (jolt > 8) gSeat->hero.hurt((jolt - 8) * .008f);
        if (gSeat->hero.mode == PM_CAR && jolt > 27 && dot(c.local(e.p), vec3{1, 0, 0}) > 0) {
          c.broken |= 1u << VP_GLASS_F;
          sk = headFirst(seated(c, look), c.right());
          fx.shards(c.at({c.s().half.x * .3f, c.s().cy + c.s().half.y * .6f, 0}), c.fwd() * 6, 40);
          thrown(c.fwd() * (e.mag * .62f) + vec3{0, 3.6f, 0}, c.right() * -2.5f);
        }
      } else if (e.type == EV_PUNCH && e.who == gSeat->ped() && !gSeat->hero.dead) {
        gSeat->hero.hurt(e.mag * .02f);
        shake = std::max(shake, sat(e.mag * .12f));
        if (e.mag > 4 && gSeat->hero.veh < 0) thrown(norm(flat(gSeat->hero.p - e.p)) * (e.mag * .9f) + vec3{0, .8f, 0});
      } else if (e.type == EV_JACK && isOther(e.by) && e.who == gSeat->hero.veh && gSeat->hero.mode == PM_CAR) {
        Vehicle &c = cars.v[gSeat->hero.veh];
        float s = sgn(dot(e.p - c.p, c.right()));
        thrown(c.v + c.right() * (3.2f * s) + vec3{0, .9f, 0});
      } else if (e.type == EV_EXPLODE) {
        vec3 d = gSeat->hero.p + vec3{0, .8f, 0} - e.p;
        float l = len(d);
        bool in_ = gSeat->hero.veh >= 0 && e.who == gSeat->hero.veh;
        if (in_) {
          gSeat->hero.hurt(3);
          thrown(vec3{r.r(-2, 2), 6, r.r(-2, 2)}, r.dir() * 4);
        } else if (l < 9 && gSeat->hero.mode != PM_CAR) {
          float k = 1 - l / 9;
          gSeat->hero.hurt(k * 1.1f);
          shake = std::max(shake, k);
          if (k > .2f) thrown(norm(d) * (4 + 9 * k) + vec3{0, 3 * k, 0}, r.dir() * 5);
        }
      }
    }
  }
  void aboard(const Input &in) {  // while skating: watch for the keys that end it, and for traffic
    if (in.hit[K_ENTER] && sinceMode > .25f && (gSeat->sk8->st == SK_GROUND || gSeat->sk8->st == SK_BAIL)) {
      gSeat->hero.p = gSeat->sk8->pos;
      int i = canEnter();
      if (i >= 0) {
        if (gSeat->sk8->st == SK_BAIL) {
          offBail();
          return;
        }
        leaveBoard();
        beginEnter(i);
        return;
      }
    }
    deckBuf = in.hit[K_BOARD] && sinceMode > .05f ? .9f : deckBuf - DT;
    if (deckBuf > 0 && sinceMode > .25f) {
      if (gSeat->sk8->st == SK_GROUND) {
        leaveBoard();
        return;
      }
      if (gSeat->sk8->st == SK_BAIL) {
        offBail();
        return;
      }
    }
    if (gSeat->sk8->st == SK_BAIL || gSeat->sk8->fade < .5f) return;
    for (auto &c : cars.v) {
      if (c.id == gSeat->sk8->tow || !carNear(c, gSeat->sk8->pos, .5f)) continue;
      for (float h : {.35f, 1.f}) {
        vec3 at = gSeat->sk8->pos + vec3{0, h, 0}, n;
        float d = carBall(c, at, .26f, n);
        if (d <= 0) continue;
        vec3 f = flat(n);
        if (len(f) < .3f) f = flat(gSeat->sk8->pos - c.p);
        f = norm(f);
        vec3 cv = carVel(c, at);
        if (gSeat->sk8->st == SK_AIR) {
          vec3 l = c.local(gSeat->sk8->pos);
          const float top = c.at({clampf(l.x, -c.s().half.x, c.s().half.x), bodyTop(c.kind, clampf(l.x + .3f, -c.s().half.x, c.s().half.x)), l.z}).y;
          if (c.up().y > .7f && ((n.y > .55f && gSeat->sk8->vel.y < cv.y + .5f) || top - gSeat->sk8->pos.y < .34f)) {
            gSeat->sk8->pos.y = std::max(gSeat->sk8->pos.y, std::min(top, gSeat->sk8->pos.y + .34f));
            gSeat->sk8->hop(c, cv);
            break;
          }
        }
        float close = dot(cv - gSeat->sk8->vel, f), own = dot(cv, f);
        if (close > 4 && own > 2.6f) {
          gSeat->hero.hurt(std::max(0.f, close - 5) * .03f);
          gEvents.push(EV_PED_HIT, at, close, gSeat->ped(), c.driver);
          snd.play(SX_CRASH, .4f, 0, 1.2f);
          thrown(f * (own * 1.05f) + vec3{0, 1.4f + own * .15f, 0}, cross(f, vec3{0, 1, 0}) * -(1 + own * .2f));
          return;
        }
        gSeat->sk8->pos += f * std::min(d, .15f);
        float vn = dot(gSeat->sk8->vel - cv, f);
        if (vn < -SLAM) {
          gSeat->sk8->bail(c.s().cls == VC_CAR ? "Hit a car!" : "Hit a bike!");
          return;
        }
        if (vn < 0) gSeat->sk8->vel -= f * (vn * 1.15f);
        if (gSeat->sk8->st != SK_GROUND) continue;
        const float d1 = wrapPi(atan2f(gSeat->sk8->vel.z, gSeat->sk8->vel.x) - gSeat->sk8->yaw), v1 = len(flat(gSeat->sk8->vel));
        if (vn < -.3f && v1 > .5f && fabsf(d1) < 1.4f)
          gSeat->sk8->yaw += d1 * .25f;
        else if (in.down[K_UP] && v1 < .8f) {
          float a = wrapPi(atan2f(f.z, f.x) - gSeat->sk8->yaw);
          a -= sgn(a) * std::min(fabsf(a), .95f);
          gSeat->sk8->yaw += clampf(a * 3, -3.2f, 3.2f) * DT;
        }
      }  // the body turns the board along its side, as a wall does
      if (gSeat->sk8->st == SK_AIR) {
        vec3 l = c.local(gSeat->sk8->pos);
        if (fabsf(l.x) < c.s().half.x && fabsf(l.z) < c.s().half.z && l.y > bodyTop(c.kind, l.x)) gSeat->sk8->over = c.kind;
      }
    }
  }
  void offBail() {
    Skel k = gSeat->sk8->sk;
    vec3 v = (gSeat->sk8->rp[0] - gSeat->sk8->rq[0]) / DT;
    sk = k;
    for (int i = J_SOL; i < J_N; i++) sk.j[i] = sk.j[PARENT[i]];
    gSeat->sk8->cb = Combo();
    rag.start(sk, v);
    rag.t = 1;
    mode(PM_RAGDOLL);
    board = true;
  }

  void step(const Input &in, float dt) {
    clock += dt;
    sinceMode += dt;
    shake = damp(shake, 0, 5, dt);
    ignoreT = std::max(0.f, ignoreT - dt);
    visY = damp(visY, 0, 15, dt);
    dip = damp(dip, 0, 7, dt);
    slide = damp(slide, {0, 0, 0}, 9, dt);
    fadeT = std::max(0.f, fadeT - dt * 1.4f);
    lookBack = in.down[K_V];
    if (closing >= 0 && (closeT -= dt) < 0) {
      Vehicle &c = cars.v[closing];
      if (gSeat->hero.veh == closing || target == closing || !c.on || fabsf(c.door) < .01f)
        closing = -1;
      else {
        c.door = sgn(c.door) * std::max(0.f, fabsf(c.door) - dt * 4);
        if (fabsf(c.door) < .02f) {
          c.door = 0;
          snd.play(SX_DOOR, .35f);
        }
      }
    }
    if (alarm.t > 0 && alarm.id >= 0) {
      Vehicle &c = cars.v[alarm.id];
      alarm.t -= dt;
      bool on = fmodf(alarm.t, .8f) < .4f && alarm.t > 0 && c.driver < 0;
      if (c.gen == alarm.gen && c.driver < 0)
        c.lights = on ? VL_LEFT | VL_RIGHT | VL_HORN : 0;
      else
        alarm.id = -1;
    }
    events();
    static const Input none;
    const bool over = gSeat->hero.dead || gSeat->hero.busted;
    const Input &k = over ? none : in;
    if (over) {
      ending(dt);
    }
    if (gSeat->hero.mode == PM_BOARD) {
      nearVeh = -1;
      aboard(k);
      if (gSeat->hero.mode == PM_BOARD) return;
    }
    if (gSeat->hero.mode == PM_FOOT)
      onFoot(k, dt);
    else if (gSeat->hero.mode == PM_SWIM)
      swimming(k, dt);
    else if (gSeat->hero.mode == PM_ENTER)
      entering(k, dt);
    else if (gSeat->hero.riding())
      driving(k, dt);
    else if (gSeat->hero.mode == PM_RAGDOLL)
      limp(k, dt);
    if (gSeat->hero.mode != PM_BOARD) pose(dt);
  }

