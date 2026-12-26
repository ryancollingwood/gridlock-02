// ---- jobs that a level adds: what is on offer, and their stages ----
const MadeJob *Missions::madeJob(int id) const {
  for (const auto &m : mades)
    if (m->id == id) return m.get();
  return nullptr;
}
bool Missions::madeOpen(const MadeJob &m) const {
  uint32_t have = done;
  if (melbourne()) {
    have = 0;
    for (int i = 0; i < QUEST_N; i++) have |= (uint32_t)(quests[i] > 0) << i;
  }
  if (!met(m.needs, have)) return false;
  for (int a : m.after)
    if (a && madeJob(a) && !madeDone(a)) return false;  // one that is not there any more cannot be waited for
  return true;
}
bool Missions::madeOffered(const MadeJob &m) const { return !m.stage.empty() && (several() || (madeOpen(m) && !madeDone(m.id))); }
// The same person may have several at one place. The first one is shown that is not done, or the one that somebody asked for with T.
const MadeJob *Missions::madeRival(const MadeJob &m) const {
  const MadeJob *o = nullptr;
  for (const auto &q : mades)
    if (q->id != m.id && len(q->at - m.at) < 1 && madeOffered(*q) && !doing(q->id) && (!o || q->id == liked)) o = q.get();
  return o;
}
void Missions::madeOffers(float dt) {
  const uint32_t free_ = idlers();
  for (size_t i = 0; i < mades.size(); i++) {
    const std::shared_ptr<const MadeJob> keep = mades[i];
    const MadeJob &m = *keep;
    CastMember &h = host[DEF_N + i];
    if (running(m.id)) {
      h.on = false;
      continue;
    }
    if (!madeOffered(m)) {
      noOffer(h, dt);
      continue;
    }
    const MadeJob *other = madeRival(m);
    auto rank = [&](const MadeJob &q) { return q.id == liked ? 0 : !quarter(q.id) ? 1 : madeDone(q.id) ? 3 : 2; };
    if (other && (rank(*other) < rank(m) || (rank(*other) == rank(m) && other->id < m.id))) {
      h.on = false;
      continue;
    }
    const bool less = quarter(m.id);
    if (m.call && !less && !std::binary_search(madeTold.begin(), madeTold.end(), m.id) && awake > 2.2f && callT <= 0 && my().restT <= 0 &&
        gSeat->dash.line.empty()) {
      madeTold.insert(std::upper_bound(madeTold.begin(), madeTold.end(), m.id), m.id);
      phone(m.who, m.call);
      callT = 14;
    }
    for (Seat &s : seats())
      if (free_ >> s.no() & 1) s.dash.blip(m.at, less ? 0xffa050 : 0xffd040, less ? BI_JOB : BI_MISSION, !less, m.name);
    const Turn turn(nearestSeat(m.at));
    const float D = len(flat(m.at - gSeat->hero.p));
    if (D > 150) {
      h.on = false;
      continue;
    }
    if (!Driver::loaded(m.at)) continue;
    if (!h.on) {
      h.put(m.who, m.at, m.yaw, (uint32_t)m.id);
      if (gTaken > 1) comesBack(h);
    }
    h.step(dt);
    if (D < 9) h.face = atan2f(gSeat->hero.p.z - h.p.z, gSeat->hero.p.x - h.p.x);
    const vec3 spot = h.p + yawDir(m.yaw) * 1.5f;
    beacons.add(spot, .9f, less ? 0xff8a4a : 0xffc030, !less);
    Seat *const he = idler(m.at);
    if (!he) continue;
    const Turn his(*he);
    const bool can = gSeat->hero.mode == PM_FOOT || (gSeat->hero.mode == PM_BOARD && gSeat->sk8->st == SK_GROUND) || gSeat->hero.riding();
    if (!can || my().restT > 0 || invitation.m >= 0 || !near2(spot, gSeat->hero.p, gSeat->hero.riding() ? 5.f : 1.7f) ||
        len(gSeat->hero.v) > (gSeat->hero.riding() ? 1.5f : 6.f)) continue;
    if (gTaken > 1) {
      ask(m.id, m.name, other ? other->id : -1);
      continue;
    }
    if (gSeat->hero.heat > 1) {
      gSeat->dash.hint("\"Lose the police first.\"", .3f);
      continue;
    }
    if (other) {
      gSeat->dash.hint(fmt("E: %s. T: %s instead", m.name, other->name), .2f);
      if (gSeat->keys.retry) liked = other->id;
      gSeat->keys.retry = false;
      if (!gSeat->keys.act) continue;
      gSeat->keys.act = false;
    }
    job.madeBegin(m.id, false);
    return;
  }
}

// from: the stage it begins with, for somebody who tries it in the editor.
void Job::madeBegin(int id, bool place, bool again, int from) {
  std::shared_ptr<const MadeJob> m;
  for (const auto &q : missions.mades)
    if (q->id == id) m = q;
  if (!m || m->stage.empty()) return;
  from = std::max(0, std::min((int)m->stage.size() - 1, from));
  auto go_ = [this, m, again, from] {
    sideBegin(MADE);
    save.m = -1;
    made = m;
    st = from;
    story = true;
    rerun = again;
    early = gTaken > 1 && !missions.madeOpen(*m);
    repeat = missions.madeDone(m->id);
    each([] { missions.my().failed = -1, missions.my().failT = 0; });
    for (size_t i = 0; i < missions.mades.size(); i++)
      if (missions.mades[i]->id == m->id) missions.host[DEF_N + i].on = false;
    if (!from) act[0].put(m->who, m->at, m->yaw, (uint32_t)m->id);
  };
  if (!place) {
    go_();
    return;
  }
  clean();
  dip([this, m, go_, from] {
    if (gSeat->hero.veh >= 0) {
      cars.v[gSeat->hero.veh].driver = DR_NONE;
      cars.v[gSeat->hero.veh].in = VehCtl();
    }
    const vec3 p = from ? m->before((size_t)from) : m->at + yawDir(m->yaw) * 2.f;
    W.stream(p, {0, 0, 0}, true);
    gSeat->player->toFoot(Player::freeNear(onLand(p), p.y + .5f), wrapPi(m->yaw + PI));
    gSeat->player->board = true;
    gSeat->viewer.turnAll(gSeat->hero.yaw);
    gSeat->hero.healAll();
    police.forgive();
    go_();
    face = true;
    if (const MadeJob::Stage *c = m->lastCar((size_t)from); c && m->wantsCar((size_t)from)) {  // he has it already
      float yaw = c->yaw;
      const vec3 q = kerbSide(p, &yaw);
      W.stream(q, {0, 0, 0}, true);
      if (Vehicle *v = need(0, c->car, q, yaw)) gSeat->player->enter(v->id);
    }
  });
}
// Somebody who builds wants to see how a job goes from one of its stages on. He does it alone, whoever else is here.
bool Missions::tryOut(int id, int from, int seat) {
  follow();
  const Turn turn(gSeats[seat]);
  const MadeJob *m = madeJob(id);
  if (!m || m->stage.empty()) return false;
  if (Job *j = jobOf(*gSeat)) j->giveUp();
  gSeat->viewer.builds = false;
  if (gTaken == 1) return job.madeBegin(id, true, true, from), true;
  from = std::max(0, std::min((int)m->stage.size() - 1, from));
  Job &j = vacant();
  if (j.cur >= 0) return false;
  j.start(id, 1u << seat);
  if (j.cur != JobTools::MADE) return false;
  if (!from) return true;
  const std::shared_ptr<const MadeJob> k = j.made;
  j.next(from);
  const vec3 p = k->before((size_t)from);
  W.stream(p, {0, 0, 0}, true);
  gSeat->player->toFoot(Player::freeNear(onLand(p), p.y + .5f), wrapPi(k->yaw + PI));
  if (const MadeJob::Stage *c = k->lastCar((size_t)from); c && k->wantsCar((size_t)from)) {  // he has it already
    float yaw = c->yaw;
    const vec3 q = Job::kerbSide(p, &yaw);
    W.stream(q, {0, 0, 0}, true);
    if (Vehicle *v = j.need(0, c->car, q, yaw)) gSeat->player->enter(v->id);
  }
  return true;
}
void Job::madePass() {
  const std::shared_ptr<const MadeJob> m = made;
  const bool less = early || repeat;
  if (!early && !missions.madeDone(m->id)) missions.madeList.insert(std::upper_bound(missions.madeList.begin(), missions.madeList.end(), m->id), m->id);
  const long p = less ? m->pay / 4 : m->pay;
  if (p) pay(p);
  gSeat->dash.say("JOB DONE", std::string(m->name) + (repeat ? "  (again)  $" : early ? "  (before its turn)  $" : "  $") + commas(p), 0xffc020, 5);
  snd.play(SX_PASSED, .75f);
  clean();
  cur = -1;
  story = false;
  rest(6);
}
// Lets go of a car of the job: it stays where it is and belongs to the street.
void Job::release(int k) {
  if (Vehicle *c = veh(k)) {
    c->mission = false;
    if (isOther(c->driver)) c->driver = DR_NONE, c->in = VehCtl(), c->in.brk = 1;
  }
  car[k] = Slot();
}
void Job::madeStep(float dt) {
  if (!made || st >= (int)made->stage.size()) {
    madePass();
    return;
  }
  const std::shared_ptr<const MadeJob> keep = made;  // passing it lets go of it
  const MadeJob &M = *keep;
  const MadeJob::Stage &S = M.stage[(size_t)st];
  const int n = (int)S.stop.size();
  int cap = 0;
  for (int i = 0; i <= st; i++)
    if (M.stage[(size_t)i].kind == SG_POLICE && (i < st || S.amount)) cap = M.stage[(size_t)i].amount;
  police.his().cap = (float)cap;
  police.his().grip = 3;
  traffic.ease = S.kind == SG_RACE ? .3f : S.kind == SG_CHASE || S.kind == SG_DRIVE ? .5f : 1.f;
  nurse(.45f);
  if (fresh) {
    std::fill(num, num + 8, 0.f);
    num[0] = (float)S.time;
    cnt = 0;
  }
  auto text = [&](const char *or_) { return std::string(*S.text ? S.text : or_); };
  auto late = [&](float grace = 0) {  // num[0] seconds are left
    if (!S.time) return false;
    num[0] -= dt;
    gSeat->dash.timer = std::max(0.f, num[0]);
    if (num[0] > -grace) return false;
    fail("Time is up.");
    return true;
  };
  auto count = [&](const char *what, int k, int of) {
    gSeat->dash.countName = what;
    gSeat->dash.count = k;
    gSeat->dash.countMax = of;
  };
  if (S.kind != SG_CAR && car[0].i >= 0 && dead(0) && M.wantsCar((size_t)st)) {
    fail("There is not much left of that car.");
    return;
  }
  // Whatever he sits in, or the car of the job if it has one.
  auto wheels = [&](const char *what) {
    if (car[0].i >= 0) return atWheel(0, what);
    if (mine() && !mine()->wrecked) return true;
    noGoal("You need something to drive");
    return false;
  };

  switch (S.kind) {
    case SG_SAY: {
      if (!fresh) break;
      if (S.amount == 0 && act[0].on && len(flat(act[0].p - gSeat->hero.p)) < 15) {  // all that is said here, one after the other
        std::vector<Beat> b;
        int e = st;
        for (; e < (int)M.stage.size() && M.stage[(size_t)e].kind == SG_SAY && M.stage[(size_t)e].amount == 0; e++)
          b.push_back({M.stage[(size_t)e].who, M.stage[(size_t)e].text});
        talk(0, std::move(b), [this, e] { next(e); });
        break;
      }
      if (S.amount == 1)
        phone(S.who, S.text, .2f);
      else
        say(S.who, S.text);
      next();
      break;
    }

    case SG_GO:
      if (late()) break;
      goal(S.p, text("Go there"), S.R);
      if (anyone([&] { return at(S.p, S.R); })) next();
      break;

    case SG_CAR: {
      if (fresh && car[0].i >= 0) release(0);
      need(0, S.car, S.p, S.yaw);
      if (dead(0)) {
        fail("There is not much left of that car.");
        break;
      }
      const std::string what = text(fmt("Get into the %s", VEH[S.car].name).c_str());
      if (!veh(0))
        goal(S.p, what, 2);
      else if (atWheel(0, what.c_str()))
        next();
      break;
    }

    case SG_DRIVE: {
      if (late()) break;
      if (!wheels("Get back in")) break;
      Vehicle &c = *mine();
      if (num[1] <= 0) num[1] = c.health, num[2] = (float)c.id;
      if ((int)num[2] != c.id) num[1] = std::min(num[1], c.health), num[2] = (float)c.id;  // another one is no way out
      if (S.amount) {
        const float left = c.health / std::max(.01f, num[1]) * 100;
        gSeat->dash.meter = sat((left - (float)S.amount) / (float)(100 - S.amount));
        gSeat->dash.meterName = "CAR";
        if (left < (float)S.amount) {
          fail("It should have arrived in one piece.");
          break;
        }
      }
      goal(S.p, text("Drive there"), S.R * .6f);
      if (st + 1 < (int)M.stage.size() && (M.stage[(size_t)st + 1].kind == SG_GO || M.stage[(size_t)st + 1].kind == SG_DRIVE))
        nextStop(M.stage[(size_t)st + 1].p);
      if (at(S.p, S.R) && len(gSeat->hero.v) < 1.5f) next();
      break;
    }

    case SG_FETCH: {
      if (fresh)
        for (int i = 1; i < 8; i++) act[i].on = false;
      if (late()) break;
      int found = (int)num[3], near_ = -1;
      float bd = 1e9f;
      for (int i = 0; i < n; i++) {
        if (found >> i & 1) continue;
        const vec3 p = S.stop[(size_t)i];
        CastMember &a = act[1 + i];
        if (S.who >= 0) {
          const Turn turn(nearestIn(p));
          if (!a.on && len2(flat(p - gSeat->hero.p)) < 120 * 120 && Driver::loaded(p)) {
            a.put(S.who, Player::freeNear(onLand(p), p.y + .5f), 0, (uint32_t)(S.id * 8 + i));
            a.face = a.yaw = atan2f(gSeat->hero.p.z - p.z, gSeat->hero.p.x - p.x);
          }
          if (a.on && len2(flat(a.p - gSeat->hero.p)) < 81) a.face = atan2f(gSeat->hero.p.z - a.p.z, gSeat->hero.p.x - a.p.x);
        }
        const vec3 q = a.on ? a.p : p;
        if ((S.who < 0 || a.on) && anyone([&] { return at(q, 2.8f) && (gSeat->hero.mode != PM_CAR || len(gSeat->hero.v) < 2); })) {
          if (a.on) a.walk(a.p + norm(flat(a.p - nearestIn(a.p).hero.p) + vec3{.01f, 0, 0}) * 12, 1.7f, true);
          snd.play(SX_CHECKPOINT, .6f);
          found |= 1 << i;
          num[3] = (float)found;
          continue;
        }
        gSeat->dash.blip(q, 0x7ad0ff, S.who >= 0 ? BI_FRIEND : BI_DOT, true);
        beacons.add(onLand(q), .8f, 0x7ad0ff);
        if (const float D = len2(flat(q - gSeat->hero.p)); D < bd) bd = D, near_ = i;
      }
      count("FOUND", __builtin_popcount((unsigned)found), n);
      if (near_ < 0)
        next();
      else
        goal(act[1 + near_].on ? act[1 + near_].p : S.stop[(size_t)near_], text("Find them all, in any order"), 1.6f);
      break;
    }

    case SG_RACE: {
      if (num[4] == 0) {  // to the start
        if (!wheels("Get back in")) break;
        goal(S.p, text("Drive to the starting line"), 4);
        if (!at(S.p, 9) || len(gSeat->hero.v) > 4 || places.busy() || n < 1) break;
        num[4] = 1;
        dip([this, m = made, s = &S, at_ = st] {
          if (cur != MADE || made != m || st != at_ || !mine()) return;
          float along = 0;
          const int l = gMap.nearest(s->p, &along, norm(flat(s->stop[0] - s->p)), false, 30);
          vec3 f = norm(flat(s->stop[0] - s->p) + vec3{1e-3f, 0, 0});
          auto grid = [&](int k) {  // he is the last one
            if (l < 0) return s->p + f * (8.5f * (float)k);
            return gMap.at(l, clampf(along + (float)k * 8.5f, 0, gMap.lane[l].len), &f) + vec3{0, .5f, 0};
          };
          Vehicle *c = mine();
          c->p = onLand(grid(0));
          const float w = atan2f(f.z, f.x);
          c->q = qaxis({0, 1, 0}, -w);
          c->v = c->w = {0, 0, 0};
          if (gSeat->hero.veh != car[0].i) {
            release(0);
            car[0] = {c->id, c->gen};
            c->mission = true;
          }
          gSeat->viewer.turn(w);
          std::vector<vec3> gates = {s->p};
          gates.insert(gates.end(), s->stop.begin(), s->stop.end());
          raceStart(std::move(gates), 1, 12, true);
          static const unsigned col[] = {0xf5c518, 0x1a9a4a, 0xd8201a};
          for (int i = 1; i <= s->amount; i++) {
            release(i);
            const vec3 p = grid(i);
            if (need(i, c->kind, p, atan2f(f.z, f.x), rgb(col[i - 1]))) raceFoe(i, 16.f + (float)i * .8f);
          }
          num[4] = 2;
        });
        break;
      }
      if (num[4] == 1) {
        if (!places.busy()) num[4] = 0;  // he got out while it was dark
        break;
      }
      if (race.count <= 0 && late()) break;
      if (!mine() && race.count <= 0) {
        if ((num[1] += dt) > 10) regate();
        noGoal("Get back in the race!");
        break;
      }
      num[1] = 0;
      if (!raceStep(dt, M.name)) break;
      const int place_ = race.place;
      race = Race();
      for (int i = 1; i < 4; i++) release(i);
      if (place_ == 1)
        next();
      else
        fail(fmt("Number %d. They only pay the first.", place_));
      break;
    }

    case SG_TRICKS: {
      const bool board = gSeat->hero.mode == PM_BOARD || (mine() && mine()->kind == VK_BMX);
      if (num[4] == 0) {
        goal(S.p, text("Take the board there"), std::min(S.R * .5f, 4.f));
        if (!at(S.p, std::max(2.f, S.R * .5f))) break;
        if (!board) {
          gSeat->dash.hint("G: get on the board", .2f);
          break;
        }
        num[4] = 1;
        num[1] = (float)gSeat->sk8->score;
        countTricks();
        each([] { gSeat->sk8->recent.clear(); });
        gSeat->dash.say(M.name, fmt("%s points", commas(S.amount).c_str()) + (S.time ? fmt(" in %d seconds", S.time) : ""), 0xff8ad0, 2.5f);
      }
      const Big all = tricked(num[1]);
      count("POINTS", (int)std::min<Big>(all, 2000000000), S.amount);
      noGoal(text("Chain tricks for a multiplier, and bank the points"));
      if (all >= S.amount)
        next();
      else if (offSpot(dt))
        fail("You rolled off. It only counts there.");
      else
        late(anyone([&] { return gSeat->sk8->cb.on && onSpot(); }) ? 12.f : 0.f);
      break;
    }

    case SG_CHASE: {
      if (fresh) {
        release(4);
        plan.at = S.stop;
        for (int i = 0; i < 6 && n < 2; i++) {  // nobody has said where he flees to: round and round
          float s = 0;
          if (const int l = gMap.nearest(S.p + yawDir((float)i * TAU / 6) * 260.f, &s, {0, 0, 0}, false, 200); l >= 0) plan.at.push_back(gMap.at(l, s));
        }
      }
      Vehicle *q = [&] {
        const Turn turn(nearestIn(S.p));
        return need(4, S.car, S.p, S.yaw);
      }();
      auto near_ = [&] { return len(q->p - nearestIn(q->p).hero.p); };
      if (num[4] == 0) {
        goal(q ? q->p : S.p, text("Find that car"), 3);
        if (car[4].i >= 0 && !q) {
          fail("It is gone.");
          break;
        }
        if (!q || near_() > 38) break;
        q->driver = DR_GANG;
        q->mode = VM_SIM;
        q->engine = true;
        drv[1] = Driver();
        num[4] = 1;
      }
      if (!q) {
        fail("It got away.");
        break;
      }
      if (late()) break;
      if (const float m = rammed(4)) q->health = std::max(.05f, q->health - m * .025f);
      each([&] {
        if (mine() && len(q->p - gSeat->hero.p) < q->s().half.x + mine()->s().half.x + 1.2f)
          q->health = std::max(.05f, q->health - (len(q->v) < 3 ? .12f : .05f) * dt);
      });
      if (q->wrecked || q->health < .5f) {
        q->in = VehCtl();
        q->in.brk = 1;
        q->driver = DR_NONE;
        release(4);
        next();
        break;
      }
      if (plan.at.empty()) plan.at.push_back(S.p);
      if (near2(plan.at[(size_t)cnt], q->p, 30, 12)) cnt = (cnt + 1) % (int)plan.at.size();
      drv[1].drive(*q, plan.at[(size_t)cnt], {0, 0, 0}, 14.f * (near_() > 110 ? .55f : 1.f), true, dt);
      goal(q->p, text("Ram it, or box it in"), 1.5f);
      gSeat->dash.meter = sat((q->health - .5f) * 2);
      gSeat->dash.meterName = "HIM";
      break;
    }

    case SG_POLICE:
      if (S.amount) {
        each([&] { police.wantAtLeast((float)S.amount); });
        next();
        break;
      }
      if (late()) break;
      noGoal(text("Lose the police"));
      if (!anyone([] { return gSeat->hero.heat > 0; })) next();
      break;
  }
}
