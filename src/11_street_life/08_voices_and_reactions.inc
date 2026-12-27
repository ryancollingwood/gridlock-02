  // ---- voices ----
  static bool up(const Npc &n) { return n.on && n.rag < 0 && n.mode != M_DOWN && n.mode != M_DIVE; }  // on his feet and able to react
  static bool upset(const Npc &n) {
    return n.mode == M_FLEE || n.mode == M_COWER || n.mode == M_FIGHT || n.mode == M_CHASE || n.mode == M_HANDS || n.mode == M_DIVE;
  }
  // One voice at a time in a huddle, and nothing that was heard a moment ago. loud: he speaks over whatever is being said.
  void speak(Npc &n, const Lines &l, bool loud = false) {
    if ((n.sayT > 0 && !loud) || len(n.p - me) > 24) return;
    int near = 0;
    for (auto &m : folk())
      if (&m != &n && m.on && m.sayT > .3f && m.say) {
        near += len(m.p - me) < 22;
        if (!loud && len(m.p - n.p) < 4.5f) return;
      }
    if (near >= (loud ? 6 : 4)) return;
    const char *w = nullptr;
    for (int k = 0; k < 9; k++) {
      const char *q = l.v[r.i(l.n)];
      bool old = false;
      for (const char *h : heard) old |= h == q;
      if (!old) {
        w = q;
        break;
      }
    }
    if (!w) return;
    heard[heardAt++ & 31] = w;
    n.say = w;
    n.sayT = 1.5f + .034f * (float)strlen(w);
  }
  void shout(const Npc &n, float vol) { noiseAt(SX_SHOUT, n.p, vol, n.look.fem ? r.r(1.45f, 1.7f) : r.r(.85f, 1.05f)); }
  void look(Npc &n, vec3 at, float t) {
    n.eye = at;
    n.eyeT = std::max(n.eyeT, t);
  }
  // A big combo was banked, or somebody flew over a taxi: whoever saw it goes off.
  void cheer(vec3 at, float amt) { applaud(at, amt, 24, L_CHEER); }
  // A small trick: whoever is close looks up, and one or two like it.
  void admire(vec3 at) {
    int c = 0;
    for (auto &n : folk())
      if (up(n) && !upset(n) && len(n.p - at) < 12) {
        look(n, at, 1.8f);
        if (c < 3 && n.hypeT <= 0 && r.chance(.3f)) n.hype = r.r(.25f, .45f), n.hypeT = r.r(.2f, .8f), n.lines = &L_CHEER, c++;
      }
  }
  void applaud(vec3 at, float amt, float R, const Lines &l) {
    int c = 0;
    for (auto &n : folk())
      if (up(n) && !upset(n) && len(n.p - at) < R) {
        n.hype = amt * r.r(.6f, 1);
        n.hypeT = r.r(.05f, .5f);
        n.lines = &l;
        look(n, at, 2.5f);
        c++;
      }
    if (c) noiseAt(SX_CHEER, at, (.30f * amt + .12f) * sat(.5f + c * .1f), r.r(.95f, 1.08f));
  }
  void gasp(vec3 at, const Lines &l) {
    int c = 0;
    for (auto &n : folk())
      if (up(n) && !upset(n) && len(n.p - at) < 15) {
        n.react = std::max(n.react, .55f);
        look(n, at, 2.5f);
        if (r.chance(.4f)) speak(n, l);
        c++;
      }
    if (c) noiseAt(SX_OOH, at, .16f + .02f * std::min(c, 8), r.r(.95f, 1.05f));
  }

  // ---- changes of heart ----
  // Back to the ordinary business of the day.
  void resume(Npc &n) {
    if (!n.vendor) leave(n);
    n.act = AC_NONE;
    n.hold = HD_NONE;
    n.t = n.a = n.b = 0;
    n.next = -1;
    n.stopT = r.r(12, 50);
    n.dread = 0;
    if (n.puppet) {
      n.mode = M_PUPPET;
      return;
    }
    if (n.vendor) {
      n.mode = M_STAND;
      n.act = AC_VEND;
      return;
    }
    if (n.edit) {
      vec3 p;
      if (const Edit *e = groupOf(n)) part(*e, n.nth, p, n.face, n.act);
      n.mode = M_STAND;
      n.b = (float)(n.nth % 3);
      return;
    }
    if (n.post >= 0) {
      n.mode = M_STAND;
      n.act = posts()[n.post].act;
      n.b = (float)(n.post % 3);
      return;
    }
    int l = n.link >= 0 && len(at(n.link).p + at(n.link).d * clampf(dot(n.p - at(n.link).p, at(n.link).d), 0, at(n.link).len) - n.p) < 6 ? n.link
                                                                                                                                         : net.find(n.p, 34);
    if (l < 0) {
      n.mode = M_STAND;
      n.home = n.goal = n.p;
      n.face = n.yaw;
      return;
    }
    if (dot(at(l).d, yawDir(n.yaw)) < 0) l = at(l).rev;
    n.link = l;
    n.mode = M_WALK;
    n.lat = clampf(dot(n.p - at(l).p, side(at(l).d)), at(l).lo, at(l).hi);
  }
  void startle(Npc &n, vec3 at, float k) {
    n.react = std::max(n.react, k);
    look(n, at, 1.8f);
  }
  // Runs from a place for t seconds; the timid duck where they are when it is close.
  void flee(int i, vec3 from, float t) {
    Npc &n = npc[i];
    if (!up(n) || n.puppet) return;
    n.dread = 0;
    n.from = from;
    if (n.mode == M_FLEE || n.mode == M_COWER) {
      n.fuss = std::max(n.fuss, n.t + t * .7f);
      return;
    }
    bool sat_ = n.mode == M_SIT;
    part(i);
    if (!n.vendor) leave(n);
    if (sat_) unseat(n);
    n.act = AC_NONE;
    n.hold = HD_NONE;
    n.kit &= ~KT_UMBRELLA;
    n.t = n.a = 0;
    n.fuss = t * r.r(.8f, 1.3f);
    n.next = -1;
    n.think = 0;
    if (len(n.p - from) < 13 && n.guts < .26f && !(n.kit & KT_PRAM)) {
      n.mode = M_COWER;
      n.fuss = t * r.r(.5f, .9f);
      return;
    }
    n.mode = M_FLEE;
    int l = net.find(n.p, 30);
    if (l >= 0) n.link = l;
    if (n.link >= 0) {
      const auto &q = at(n.link);
      if (dot(q.d, n.p - from) < 0) n.link = q.rev;
      n.lat = clampf(dot(n.p - at(n.link).p, side(at(n.link).d)), at(n.link).lo, at(n.link).hi);
    }
  }
  // Something frightening at `at`: everybody within R hears it and most of them run, the nearest first.
  void alarm(vec3 at, float R, const Lines &l, float t) {
    float best = 1e9f;
    int who = -1;
    for (int i = 0; i < NPC_N; i++) {
      Npc &n = npc[i];
      if (!up(n) || n.puppet) continue;
      float d = len(n.p - at);
      if (d > R) continue;
      if (n.mode == M_FLEE || n.mode == M_COWER) {
        n.from = at;
        n.fuss = std::max(n.fuss, n.t + t * .5f);
        continue;
      }
      startle(n, at, d < R * .5f ? .9f : .5f);
      if (n.mode == M_FIGHT && r.chance(.5f)) continue;
      if (n.dread <= 0 && r.chance(1.1f - .7f * d / R)) {
        n.dread = r.r(.06f, .35f) + d * .012f;
        n.from = at;
        n.fuss = t;
        n.lines = &l;
        if (d < best) {
          best = d;
          who = i;
        }
      }
    }
    if (who >= 0 && fightT <= 0) {
      fightT = .8f;
      noiseAt(SX_SCREAM, npc[who].p, .5f, r.r(.92f, 1.12f));
    }
  }
  // Curious people come over, keep to their own pavement, and stand around it.
  void gather(vec3 at_, float R, float share, const Lines &l) {
    int c = 0;
    for (auto &n : folk()) c += n.on && n.mode == M_GAWK && len(n.eye - at_) < 6;
    for (int i = 0; i < NPC_N && c < 11; i++) {
      Npc &n = npc[i];
      if (!up(n) || upset(n) || n.mode == M_GAWK || n.vendor || n.post >= 0 || n.jog || n.puppet || n.link < 0 || n.want == 0 ||
          (n.mode == M_SIT && !r.chance(.3f)))
        continue;
      float d = len(n.p - at_);
      if (d > R || !r.chance(share)) continue;
      if (at(n.link).kind == WalkNet::CROSS) continue;
      const auto &q = at(n.link);
      float s = dot(at_ - q.p, q.d) + r.r(-3.2f, 3.2f), o = dot(at_ - q.p, side(q.d)), e = clampf(o, q.lo, q.hi);
      if (s < -9 || s > q.len + 9) continue;
      s = clampf(s, .5f, q.len - .5f);
      e = clampf(e - sgn(e) * r.r(0, 1.3f), q.lo, q.hi);
      vec3 g = q.p + q.d * s + side(q.d) * e, u = flat(g - at_);
      float m = len(u);
      if (m < 2.6f) g += (m > .1f ? u / m : q.d) * (2.6f - m);
      if (crowded(g, .55f, i)) continue;
      if (n.mode == M_SIT) unseat(n);
      part(i);
      leave(n);
      n.mode = M_GAWK;
      n.goal = g;
      n.goal.y = n.p.y;
      n.t = 0;
      n.fuss = r.r(9, 24);
      n.act = r.chance(.22f) ? AC_PHOTO : r.chance(.18f) ? AC_COPS : AC_NONE;
      n.hold = HD_NONE;
      n.lines = &l;
      look(n, at_, n.fuss);
      c++;
    }
  }
  // How many people within r metres of p can see what goes on there.
  int witness(vec3 p, float r_) const {
    int c = 0;
    for (auto &n : folk())
      if (up(n) && !n.puppet && n.mode != M_COWER && len(n.p - p) < r_ && W.clear(n.p + vec3{0, 1.6f, 0}, p + vec3{0, 1.2f, 0})) c++;
    return c;
  }
  // Somebody saw it, and somebody has a telephone.
  void report(vec3 at, float R, float share) {
    if (calling > 0) return;
    for (int k = 0, i0 = r.i(personSlots()); k < personSlots(); k++) {
      int i = (i0 + k) % personSlots();
      Npc &n = npc[i];
      if (!up(n) || n.puppet || n.vendor || n.mode == M_COWER || n.mode == M_FIGHT || n.mode == M_SIT || n.look.hold || n.kit) continue;
      float d = len(n.p - at);
      if (d > R || d < 5 || !r.chance(share) || !W.clear(n.p + vec3{0, 1.6f, 0}, at + vec3{0, 1.2f, 0})) continue;
      part(i);
      leave(n);
      n.mode = M_ACT;
      n.act = AC_COPS;
      n.t = r.r(6, 9);
      n.face = toYaw(at - n.p);
      n.eye = at;
      n.eyeT = n.t;
      n.goal = n.p;
      n.from = at;
      calling = 12;
      return;
    }
  }

  // ---- what just happened ----
  void hear(float dt, bool bailed) {
    if (bailed && !wasBailed) gasp(me, L_GASP);
    wasBailed = bailed;
    news(dt);
  }
  void news(float dt) {  // the same for everybody
    calling -= dt;
    for (const Event &e : gEvents.last) switch (e.type) {
        case EV_SHOT:
          alarm(e.p, 44, L_GUN, 11);
          if (isPlayer(e.by)) report(e.p, 60, .3f);
          break;
        case EV_EXPLODE:
          for (int i = 0; i < NPC_N; i++)
            if (npc[i].on) {
              vec3 d = npc[i].p + vec3{0, .9f, 0} - e.p;
              float l = len(d);
              if (l < 9) {
                float k = 1 - l / 9;
                hit(i, npc[i].p + vec3{0, .8f, 0}, norm(d) * (3 + 11 * k) + vec3{0, 2 + 4 * k, 0}, k * 1.2f);
              }
            }
          alarm(e.p, 62, L_BOOM, 14);
          report(e.p, 90, .5f);
          break;
        case EV_WRECKED:
          gather(e.p, 30, .3f, L_LOOK);
          break;
        case EV_PUNCH:
          if (e.who >= 0 && e.who < PED_HERO) {
            brawl(e.p, e.who);
          }
          break;
        case EV_JACK:
          if (isPlayer(e.by)) {
            for (auto &n : folk())
              if (up(n) && len(n.p - e.p) < 16) startle(n, e.p, .5f);
            report(e.p, 45, .5f);
          }
          break;
        case EV_CRASH:
          if (e.mag > 4.5f) {
            bool first = true;
            for (auto &n : folk())
              if (up(n) && !upset(n)) {
                float d = len(n.p - e.p);
                if (d > 12 + e.mag * 1.4f) continue;
                startle(n, e.p, d < 9 ? .8f : .35f);
                if (first && d < 22 && r.chance(.3f)) {
                  speak(n, L_CRASH);
                  first = false;
                }
              }
            if (e.mag > 8 && gawkT <= 0) {
              gawkT = 5;
              gather(e.p, 26, .4f, L_LOOK);
              if (isPlayer(e.by)) report(e.p, 40, .25f);
            }
          }
          break;
        case EV_PED_HIT:
          struck(e);
          break;
        case EV_HORN: {
          int c = 0;
          for (auto &n : folk())
            if (up(n) && !upset(n) && len(n.p - e.p) < 9 && ++c < 5) {
              startle(n, e.p, len(n.p - e.p) < 5 ? .6f : .2f);
              if (n.link >= 0 && at(n.link).kind == WalkNet::CROSS && r.chance(.3f)) speak(n, L_HORN);
            }
          break;
        }
        case EV_TRICK:
          applaud(e.p, sat(e.mag / 4000.f + .35f), 30, L_STUNT);
          break;
        case EV_AIR:
          if (isPlayer(e.by) && e.mag > .8f) applaud(e.p, sat(e.mag * .45f), 34, L_STUNT);
          break;
        case EV_BAIL:
          if (isPlayer(e.by)) gasp(e.p, L_GASP);
          break;
        case EV_SPLASH:
          gasp(e.p, L_SPLASH);
          if (e.mag > 3) gather(e.p, 30, .3f, L_SPLASH);
          break;
        case EV_WASTED:
          gather(e.p, 24, .4f, L_LOOK);
          break;
        default:
          break;
      }
    gawkT -= dt;
  }
  // A fight breaks out: some leave, some watch, somebody always knows better.
  void brawl(vec3 at, int victim) {
    for (int i = 0; i < NPC_N; i++) {
      Npc &n = npc[i];
      if (i == victim || !up(n) || upset(n) || n.puppet) continue;
      float d = len(n.p - at);
      if (d > 13) continue;
      startle(n, at, d < 5 ? .7f : .3f);
      if (fightT > 0) continue;
      if (n.guts < .34f && d < 9) {
        n.dread = r.r(.1f, .6f);
        n.from = at;
        n.fuss = 7;
        n.lines = &L_FLEE;
      } else if (r.chance(.25f))
        speak(n, L_FIGHT);
    }
    if (fightT <= 0) {
      fightT = 3;
      gather(at, 14, .45f, L_FIGHT);
      report(at, 40, .4f);
      noiseAt(SX_OOH, at, .22f, r.r(.95f, 1.05f));
    }
  }
  // A vehicle ran into somebody.
  void struck(const Event &e) {
    if (e.who < 0 || e.who >= NPC_N) {
      if (!isPlayer(e.by)) gather(e.p, 22, .4f, L_LOOK);
      return;
    }
    Npc &n = npc[e.who];
    if (!n.on || gTime - hitT[e.who] < .03f) return;
    const Vehicle *c = nullptr;
    float bd = 6;
    for (auto &q : cars.v)
      if (q.on && len(q.v) > .7f) {
        vec3 l = q.local(n.p);
        float d = len(vec3{std::max(0.f, fabsf(l.x) - q.s().half.x), 0, std::max(0.f, fabsf(l.z) - q.s().half.z)});
        if (d < bd) {
          bd = d;
          c = &q;
        }
      }
    if (!c || n.rag >= 0) return;
    vec3 cv = flat(c->v), out = flat(n.p - c->p);
    out = norm(out - norm(cv) * dot(out, norm(cv)) * .4f);
    if (e.mag < 2.4f) {
      n.slide = out * (1.2f + e.mag * .5f);
      n.stun = .5f;
      n.react = 1;
      speak(n, L_DODGE);
      shout(n, .3f);
      if (!upset(n)) {
        n.dread = .4f;
        n.from = c->p;
        n.fuss = 4;
      }
      return;
    }
    float v = std::min(len(cv), 24.f);
    hit(e.who, n.p + vec3{0, .7f + r.r(-.2f, .2f), 0}, cv * .85f + out * (1 + v * .10f) + vec3{0, 1.2f + v * .13f, 0}, sat((v - 4) / 13) * r.r(.8f, 1.2f));
    n.by = c->driver;
    for (auto &m : folk())
      if (up(m) && !upset(m) && len(m.p - n.p) < 20) startle(m, n.p, .8f);
    noiseAt(SX_OOH, n.p, .3f, r.r(.9f, 1.05f));
    gather(n.p, 26, .5f, L_LOOK);
    if (isPlayer(c->driver)) report(n.p, 60, .7f);
  }

