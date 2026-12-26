  // ---- the crowd beyond ----
  // Past a few dozen metres people are only figures: they follow the pavement and the lights and nothing else. One who comes close becomes somebody, and
  // somebody who wanders off becomes a figure again.
  enum FarBits { FG_JOG = 16, FG_STILL = 32, FG_TOUR = 64, FG_RUN = 128 };
  struct Fig {
    int link = -1, next = -1, look = 0, id = 0, kit = 0, mate = -1;
    float s = 0, lat = 0, want = 1.3f, v = 0, wait = 0, to = 0;
  };  // mate: the figure he walks behind. to: where he would rather walk, to pass a lamp post
  Fig fig[FAR_N];
  vec3 spot(const WalkNet::Link &l, float s, float lat) const { return l.p + l.d * s + side(l.d) * lat; }
  static float figPhase(int kit, float s, float scale) { return kit & (FG_JOG | FG_RUN) ? s * TAU / strideOf(kit & FG_RUN ? 4.5f : 3.1f) : s * 4.75f / scale; }
  int blank() const {
    for (int i = 0; i < figureSlots(); i++)
      if (fig[i].link < 0) return i;
    return -1;
  }
  void lose(int i) {
    for (Fig &o : fig)
      if (o.mate == i) o.mate = -1;
    fig[i].link = -1;
  }

  void newcomer(bool now) {
    int i = blank();
    float s, lat;
    vec3 p;
    if (i < 0) return;
    int id = somewhere(now ? rIn : spd > 6 ? rIn + 25 : rIn, rOut, s, lat, p);
    if (id < 0 || (now && others_see(p)) || (!now && len(p - me) < rOut - 9 && (seen(p) || (spd > 8 && len(p - me) < 80)))) return;
    Npc n;
    n.link = id;
    n.p = p;
    n.dir = at(id).d;
    n.yaw = toYaw(n.dir);
    n.lat = lat;
    cast(n);
    Fig &f = fig[i];
    f = Fig();
    f.link = id;
    f.s = s;
    f.lat = f.to = n.lat;
    f.want = n.jog ? 3.1f : n.want;
    f.look = n.lk;
    f.kit = n.kit | (n.jog ? FG_JOG : 0) | (n.tourist ? FG_TOUR : 0);
    f.id = ++ids & 0x7fff;
    figs++;
    if (n.jog || n.kit || n.tourist || !r.chance(.24f)) return;
    int m = blank();
    if (m < 0) return;
    Look k = randomLook(r);
    if (k.bag > 1) k.bag = 0;
    k.hold = 0;
    f.want = std::min(f.want, 1.25f);
    Fig &o = fig[m];
    o = f;
    o.look = gWardrobe.put(k);
    o.id = ++ids & 0x7fff;
    o.mate = i;
    o.lat = o.to = f.lat + (f.lat > 0 ? -.68f : .68f);
    if (gEnv.rain > .3f) o.kit |= KT_UMBRELLA;
    figs++;
  }
  // A figure is close enough to be looked at: gives him a body. The two of a pair come together.
  bool promote(int i) {
    Fig &f = fig[i];
    if (f.mate >= 0 && fig[f.mate].link >= 0) return promote(f.mate);
    int m = -1;
    for (int k = 0; k < FAR_N; k++)
      if (fig[k].link >= 0 && fig[k].mate == i) m = k;
    int a[2] = {i, m}, who[2] = {-1, -1};
    for (int k = 0; k < 2; k++) {
      if (a[k] < 0) continue;
      Fig &g = fig[a[k]];
      int q = slot();
      if (q < 0) break;
      const auto &l = at(g.link);
      vec3 p = spot(l, g.s, g.lat);
      if (!stand(p)) {
        p = spot(l, g.s, 0);
        if (!stand(p)) break;
      }
      if (carAt(p, .3f) >= 0 || crowded(p, .45f)) break;
      Npc &n = npc[q];
      n = Npc();
      n.on = true;
      n.id = g.id;
      n.lk = g.look;
      n.look = gWardrobe[g.look];
      n.link = g.link;
      n.lat = g.lat;
      n.p = p;
      n.gy = p.y;
      n.dir = l.d;
      n.yaw = n.face = toYaw(l.d);
      n.want = g.want;
      n.v = l.d * g.v;
      n.sp = g.v;
      n.phase = figPhase(g.kit, g.s, n.look.scale);
      n.kit = g.kit & 15;
      n.jog = g.kit & FG_JOG;
      n.tourist = g.kit & FG_TOUR;
      n.guts = r.f();
      n.jay = r.chance(.42f);
      n.stopT = r.r(2, 30);
      if (n.kit & KT_DOG) {
        n.pet = p + l.d * .8f;
        n.petYaw = n.yaw;
      }
      if (g.kit & FG_RUN) {
        n.dread = .05f;
        n.from = p - l.d * 9;
        n.fuss = 5;
      }
      who[k] = q;
    }
    if (who[0] < 0) return false;
    if (who[1] >= 0) pair(who[0], who[1], fig[m].lat - f.lat);
    if (who[1] >= 0) fig[m].link = -1, figs--;
    lose(i);
    figs--;
    return true;
  }
  // And back again. Only somebody who is simply walking along.
  bool demote(int i) {
    Npc &n = npc[i];
    if (n.mode != M_WALK || n.link < 0 || n.rag >= 0 || n.dread > 0 || n.stun > 0 || n.limp > 0 || n.puppet || n.vendor || n.post >= 0 || n.car >= 0 ||
        n.want == 0 || n.hp < .7f || n.cheer > .1f)
      return false;
    if (n.mate >= 0 && !n.lead) return demote(n.mate);
    int m = n.mate, a = blank();
    if (a < 0) return false;
    if (m >= 0 && (npc[m].mode != M_WALK || npc[m].rag >= 0)) return false;
    auto put = [&](int k, const Npc &q) {
      Fig &f = fig[k];
      const auto &l = at(n.link);
      f = Fig();
      f.link = n.link;
      f.s = clampf(dot(q.p - l.p, l.d), 0, l.len);
      f.lat = clampf(dot(q.p - l.p, side(l.d)), l.lo - 1, l.hi + 1);
      f.want = q.want;
      f.to = f.lat;
      f.v = q.sp;
      f.look = q.lk;
      f.id = q.id;
      f.kit = q.kit | (q.jog ? FG_JOG : 0) | (q.tourist ? FG_TOUR : 0);
      figs++;
    };
    put(a, n);
    if (m >= 0) {
      int b = blank();
      if (b >= 0) {
        put(b, npc[m]);
        fig[b].mate = a;
      }
      drop(m);
    }
    drop(i);
    return true;
  }
  void figures(float dt) {
    const float rain = gEnv.rain;
    for (int i = (int)(tick & 1); i < FAR_N; i += 2) {
      Fig &f = fig[i];
      if (f.link < 0) continue;
      const auto *l = &at(f.link);
      const float h = dt * 2;
      if (f.mate >= 0) {
        const Fig &o = fig[f.mate];
        if (o.link < 0)
          f.mate = -1;
        else {
          f.link = o.link;
          f.s = o.s;
          f.v = o.v;
          f.kit = (f.kit & ~(FG_STILL | FG_RUN)) | (o.kit & (FG_STILL | FG_RUN));
        }
      } else {
        float want = f.kit & FG_RUN ? 4.5f : f.want;
        if (l->kind == WalkNet::CROSS) want = std::max(want, 1.5f);
        if (f.s > l->len - .1f) {
          if (f.next < 0) {
            f.next = choose(f.kit & FG_JOG, f.link);
            if (at(f.next).kind == WalkNet::CROSS && at(f.next).nd < 0 && l->kind == WalkNet::CROSS) f.next = l->rev;
            f.wait = 0;
          }
          const auto &x = at(f.next);
          bool go = x.kind != WalkNet::CROSS || x.nd < 0 || f.kit & FG_RUN || gMap.walk(x.nd, x.ph, gTime, clampf(x.len / 1.6f - 2, 4, 8));
          if (go) {
            f.link = f.next;
            f.next = -1;
            f.s = 0;
            l = &x;
            f.to = clampf(f.to, x.lo, x.hi);
          } else {
            want = 0;
            if ((f.wait += h) > 50) f.next = -1;
          }
        }
        if (want == 0) f.v = 0;
        f.v = damp(f.v, want, 5, h);
        f.s += f.v * h;
        f.lat += clampf(f.to - f.lat, -.6f * h, .6f * h);
        f.kit = f.v < .1f ? f.kit | FG_STILL : f.kit & ~FG_STILL;
        if (f.kit & FG_RUN && (f.wait += h) > 9) f.kit &= ~FG_RUN, f.wait = 0;
      }
      if ((tick / 2 + i) % 16 == 0) {
        const auto &q = at(f.link);
        if (f.v > .5f && f.mate < 0 && q.kind != WalkNet::CROSS && blocked(spot(q, std::min(q.len, f.s + 2), f.to), .3f))
          for (float o : {.7f, -.7f, 1.4f, -1.4f, 2.1f, -2.1f})
            if (f.to + o > q.lo && f.to + o < q.hi && !blocked(spot(q, std::min(q.len, f.s + 2), f.to + o), .3f)) {
              f.to += o;
              break;
            }
        if (gTaken > 1) turnTo(nearestSeat(spot(at(f.link), f.s, f.lat)).no());
        float d = len(flat(spot(at(f.link), f.s, f.lat) - me));
        if (rain > .3f && !(f.kit & (15 | FG_JOG)) && f.id % 3) f.kit |= KT_UMBRELLA;
        if (rain < .1f) f.kit &= ~KT_UMBRELLA;
        if (d > rOut + 7 || fabsf(at(f.link).p.y - me.y) > 30) {
          lose(i);
          figs--;
        } else if (d < rIn && f.mate < 0 && !promote(i) && d < rIn - 9 && f.s > 1 && at(f.link).kind != WalkNet::CROSS && !makeRoom()) {
          f.link = at(f.link).rev;
          f.s = at(f.link).len - f.s;
          f.lat = -f.lat;
          f.to = -f.to;
          f.next = -1;
        }
      }
    }
  }
  // All bodies are taken and one more is needed: somebody strolling at the edge gives his up.
  bool makeRoom() {
    int b = -1;
    float bd = rIn - 12;
    for (int i = 0; i < NPC_N; i++)
      if (npc[i].on && npc[i].mode == M_WALK) {
        float d = len(npc[i].p - me) + (seen(npc[i].p) ? 0 : 20);
        if (d > bd) {
          bd = d;
          b = i;
        }
      }
    return b >= 0 && slot() < 0 && demote(b);
  }
  int tally() {
    count = 0;
    for (auto &n : folk()) count += n.on;
    return count;
  }
  void fill() {
    for (Fig &f : fig) f.link = -1;
    figs = 0;
    staff(true);
    for (int k = 0; k < 900 && tally() < wantIn; k++) arrive(true);
    for (Npc &n : folk())
      if (n.on && n.mode == M_WALK) n.stopT *= r.f();
    for (int k = 0; k < 2400 && figs < wantFar; k++) newcomer(true);
  }
  void populate(float dt) {
    if (tick % 60 == 0) {
      tally();
      staff(false);
      keepClothes();
    }
    review((int)(tick % personSlots()));
    invite();
    figures(dt);
  }
  void keepClothes() {
    for (auto &q : folk())
      if (q.on && q.lk >= 0) gWardrobe.worn[q.lk] = gTime;
    for (auto &q : fig)
      if (q.link >= 0) gWardrobe.worn[q.look] = gTime;
  }
  // Does this one still belong here?
  void review(int i) {
    Npc &n = npc[i];
    if (n.on && !n.puppet) {
      vec3 d = n.p - me;
      float L = len(flat(d));
      const bool hid = L > 24 && !seen(n.p);
      if (n.edit) {  // he stays as long as he can be seen, however full the streets are
        // No way back, and nobody looks, neither at him nor at his place: groups() puts him there.
        const bool lost = hid && n.mode == M_STAND && len(flat(n.home - n.p)) > 3 && !seen(n.home);
        if (L > 110 || fabsf(d.y) > 40 || lost) drop(i), count--;
      } else if (L > rIn + 5 && demote(i))
        count--;
      else if (L > rIn + 45 || fabsf(d.y) > 40 || (hid && (L > rIn + 8 || (spd > 7 && L > 45) || count > wantIn * share + 14 || n.downT > 40))) {
        drop(i);
        count--;
      } else if (n.on && gEnv.rain > .3f && !n.kit && !n.jog && n.mode == M_WALK && !n.look.hold && r.chance(.08f))
        shelter(n);
      else if (gEnv.rain < .1f)
        n.kit &= ~KT_UMBRELLA;
    }
  }
  void invite() {
    if (count < wantIn * share * .7f && count < personSlots() - 4 && arrive(false) >= 0) count++;
    if (figs < wantFar * share)
      for (int k = 0; k < (spd > 8 ? 4 : 2); k++) newcomer(false);
  }

  // ---- several players ----
  // Everybody is there for whoever is nearest, but counts for all he is close to: players who stand together share one crowd.
  void recount() {
    count = figs = 0;
    for (auto &n : folk()) count += n.on && len(flat(n.p - me)) < rIn + 5;
    for (auto &f : fig) figs += f.link >= 0 && len(flat(spot(at(f.link), f.s, f.lat) - me)) < rOut + 7;
  }
  // There are only so many bodies and figures. Every group of players gets the same part of what it wants.
  void deal() {
    float in = 0, far = 0;
    for (const Seat &s : seats()) {
      int near = 0;
      for (const Seat &o : seats()) near += len(flat(s.hero.p - o.hero.p)) < 60;
      turnTo(s.no());
      in += wantIn / near;
      far += wantFar / near;
    }
    const float f = std::min({1.f, (personSlots() - 6) / std::max(1.f, in), (figureSlots() - 14) / std::max(1.f, far)});
    for (const Seat &s : seats()) {
      turnTo(s.no());
      share = f;
    }
  }
  // He has just been put here: people at once, but not before the eyes of the others.
  void fillHere() {
    recount();
    staff(true);
    for (int k = 0; k < 400 && count < wantIn * share && slot() >= 0; k++) count += arrive(true) >= 0;
    for (int k = 0; k < 900 && figs < wantFar * share && blank() >= 0; k++) newcomer(true);
  }
  // Those whom nobody is near any more, all at once.
  void clearOut() {
    for (int i = 0; i < NPC_N; i++)
      if (npc[i].on && !npc[i].puppet && npc[i].want != 0 && beyond(npc[i].p, 119)) drop(i);
    for (int i = 0; i < FAR_N; i++)
      if (fig[i].link >= 0 && beyond(spot(at(fig[i].link), fig[i].s, fig[i].lat), 157)) lose(i);
  }
  void stepAll(float dt) {
    tick++;
    uint32_t fresh = 0;
    bool moved = false;
    const bool anew = areasAnew();
    for (const Seat &s : seats()) {
      turnTo(s.no());
      if (len(s.hero.p - me) > 30) fresh |= 1u << s.no();
      me = s.hero.p;
      mv = s.hero.v;
      spd = len(flat(mv));
      moved |= len(flat(me - seenAt)) > 28;
      if (fresh >> s.no() & 1 || len(flat(me - poolAt)) > 14 || anew) poll();
    }
    if (fresh) clearOut();
    if (fresh || ((W.version != seenVer || moved) && tick % 12 == 0)) {
      survey();
      for (const Seat &s : seats()) {
        turnTo(s.no());
        seenAt = me;
      }
    }
    if (fresh || tick % 30 == 0) deal();
    for (const Seat &s : seats()) {
      turnTo(s.no());
      if (fell[s.no()] && !wasBailed) gasp(me, L_GASP);
      wasBailed = fell[s.no()];
    }
    turnTo(0);
    news(dt);
    if (tick % 3 == 0) threats(dt * 3);
    if (tick % 60 == 0) keepClothes();
    for (Seat &s : seats()) {
      const Turn turn(s);
      turnTo(s.no());
      if (fresh >> s.no() & 1) {
        fillHere();
        continue;
      }
      if ((tick + s.no() * 7) % 30 == 0) recount();
      if ((tick + s.no() * 7) % 60 == 0) staff(false);
      invite();
    }
    {
      const int i = (int)(tick % personSlots());
      turnTo(nearestSeat(npc[i].p).no());
      review(i);
    }
    figures(dt);
    if (placedFor != W.ambients || (!newly.empty() && tick % 15 == 0))
      for (const Seat &s : seats()) {
        turnTo(s.no());
        groups(false);
      }
    turnTo(0);
    hushT -= dt;
    fightT -= dt;
    chatter();
    for (int i = 0; i < NPC_N; i++) {
      if (!npc[i].on) continue;
      Seat &s = nearestSeat(npc[i].p);
      const Turn turn(s);
      turnTo(s.no());
      if (person(i, dt, fell[s.no()])) ranInto[s.no()] = i;
    }
    turnTo(0);
    apart(dt);
    flock(dt);
  }

