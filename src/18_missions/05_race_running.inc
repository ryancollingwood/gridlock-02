  // ---- races ----
  // Gates of a street race are pulled onto the lane that leads the right way.
  void raceStart(std::vector<vec3> gates, int laps, float R, bool lanes = true) {
    race = Race();
    race.gate = std::move(gates);
    race.laps = laps;
    race.R = R;
    auto &g = race.gate;
    if (lanes)
      for (size_t i = 0; i < g.size(); i++) {
        float s;
        int l = gMap.nearest(g[i], &s, norm(flat(i ? g[i] - g[i - 1] : g[1] - g[0])), false, 9);
        if (l >= 0) g[i] = gMap.at(l, s) + vec3{0, .5f, 0};
      }
  }
  void raceFoe(int slot, float top) {
    Race::Foe f;
    f.slot = slot;
    f.top = top;
    race.foe.push_back(f);
  }
  // Off his wheels for too long, or they lie in the river: back to the last gate with another set of the same.
  void regate() {
    const Vehicle *o = veh(0);
    num[1] = 0;
    if (!o || places.busy()) return;
    places.dip([this, kind = o->kind, col = o->col, hp = std::max(.5f, o->health)] {
      if (!race.at || race.over || gSeat->hero.veh >= 0) return;
      race.trail.clear();
      const vec3 p = race.g(race.at - 1), d = flat(race.g(race.at) - p);
      const float yaw = atan2f(d.z, d.x);
      W.stream(p, {0, 0, 0}, true);
      if (veh(0)) cars.remove(car[0].i);
      car[0] = Slot();
      gSeat->player->toFoot(onLand(p), yaw);
      for (auto &c : cars.v)
        if (c.on && !c.mission && !Player::anyone(c.id) && len2(c.p - p) < 100) cars.remove(c.id);
      if (Vehicle *c = need(0, kind, p, yaw, col)) {
        c->health = hp;
        gSeat->player->enter(c->id);
      }
      gSeat->viewer.turnAll(yaw);
      gSeat->dash.say("LAST GATE", "Somebody fished it out", 0xffc020, 1.6f);
    });
  }
  // 0 on the way, 1 finished; race.place tells how. Rivals wait for a player who falls behind and hurry after one who leads.
  int raceStep(float dt, const char *what) {
    Race &q = race;
    if (q.count > 0) {
      float c = q.count;
      q.count -= dt;
      own = true;
      if (Vehicle *m = mine()) {
        m->v = vec3{0, std::min(0.f, m->v.y), 0};
        m->in = VehCtl();
        m->in.hand = true;
      }
      for (int i = 3; i >= 1; i--)
        if (c > i && q.count <= i) {
          gSeat->dash.say(std::to_string(i), "", 0xffc020, .8f);
          snd.play(SX_BELL, .5f, 0, .8f);
        }
      if (q.count <= 0) {
        own = false;
        gSeat->dash.say("GO!", "", 0x7af08a, .9f);
        snd.play(SX_BELL, .8f, 0, 1.4f);
      }
      for (auto &f : q.foe)
        if (Vehicle *c = veh(f.slot)) {
          c->mode = VM_SIM;
          c->driver = DR_RACER;
          c->engine = true;
          c->in = VehCtl();
          c->in.hand = true;
        }
      gSeat->dash.task = what;
      return 0;
    }
    q.t += dt;
    vec3 G = q.g(q.at);
    goal(G, what, q.R * .55f);
    if (q.at < q.last()) beacons.add(onLand(q.g(q.at + 1)), q.R * .35f, 0x8a7a40, false);
    float me = q.along(q.at, gSeat->hero.p);
    q.liftT -= dt;
    if (const Vehicle *m = mine())
      if (m->up().y > .9f && (q.trail.empty() || len(flat(m->p - q.trail.back().p)) > 8)) {
        q.trail.push_back({m->p, norm(flat(q.trail.empty() ? m->fwd() : m->p - q.trail.back().p)), q.at});
        if (q.trail.size() > 24) q.trail.erase(q.trail.begin());
      }
    if (near2(G, gSeat->hero.p, q.R, 6)) {
      q.at++;
      snd.play(SX_CHECKPOINT, .6f);
      if (q.at > q.last()) q.over = true;
    }
    q.place = 1 + q.home;
    for (auto &f : q.foe) {
      Vehicle *c = veh(f.slot);
      if (!c || c->wrecked || f.in) continue;
      if (c->driver < 0) c->driver = DR_RACER;
      vec3 g = q.g(f.at), nx = q.g(std::min(f.at + 1, q.last()));
      float s = q.along(f.at, c->p);
      if (s > me && !q.over) q.place++;
      // one who got stuck far behind and out of sight turns up again in the mirror: on the player's own trail, 140 meters back
      if (s < me && q.liftT <= 0 && q.trail.size() > 18 && len2(flat(c->p - gSeat->hero.p)) > 260 * 260) {
        const Race::Mark &w = q.trail[q.trail.size() - 18];
        if (dot(flat(w.p - gSeat->hero.p), yawDir(gSeat->viewer.yaw)) < -40 && cars.nearest(w.p, 7) < 0) {
          c->p = w.p + vec3{0, .1f, 0};
          c->q = qaxis({0, 1, 0}, -atan2f(w.d.z, w.d.x));
          c->v = w.d * 18;
          c->w = {0, 0, 0};
          f.at = w.at;
          f.d = Driver();
          g = q.g(f.at);
          nx = q.g(std::min(f.at + 1, q.last()));
          q.liftT = 9;
        }
      }
      float lead = (f.at - q.at) * 250.f + len(flat(G - gSeat->hero.p)) - len(flat(g - c->p)), top = f.top * clampf(1 - lead / 400, .5f, 1.1f);
      f.d.drive(*c, g, norm(flat(nx - g)) * 6, top, true, dt);
      if (near2(g, c->p, std::max(9.f, q.R), 7)) {
        if (++f.at > q.last()) {
          f.in = true;
          f.place = ++q.home;
        }
      }
      gSeat->dash.blip(c->p, 0xff6a3a, BI_ENEMY, true);
    }
    if (!q.foe.empty()) {
      gSeat->dash.countName = "PLACE";
      gSeat->dash.count = q.place;
      gSeat->dash.countMax = (int)q.foe.size() + 1;
    }
    return q.over ? 1 : 0;
  }

