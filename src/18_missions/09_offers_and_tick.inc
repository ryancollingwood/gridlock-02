// The other job that the same person has on offer, or -1. Two of him cannot stand there, so one job is shown: the one that somebody asked for, or else the one
// that the story waits for, or else the first that is not done.
int Missions::rival(int m) const {
  for (int n = 0; n < DEF_N; n++)
    if (samePlace(m, n) && offered(n) && !running(n)) return n;
  return -1;
}
// He has nothing to offer any more. With several players he goes when nobody sees it: it may be because somebody else has left the city.
void Missions::noOffer(CastMember &h, float dt) {
  if (gTaken > 1 && h.on && !unseen(h.p))
    h.step(dt);
  else
    h.on = false;
}
// Somebody has work to offer, and may still stand there from the last job. There is only one of him: he goes back to his place from where he is, or, when that is
// far and somebody sees him, stays where he is for now.
void Missions::comesBack(CastMember &h) {
  bool back = false;
  for (Job &j : jobs)
    for (auto &a : j.act) {
      if (j.cur >= 0 || !a.on || a.who != h.who) continue;
      if (gTaken > 1 && !unseen(a.p)) {
        if (back || len(flat(a.p - h.home)) > 60) continue;
        back = true;
        h.p = a.p, h.yaw = h.face = a.yaw;
      }
      a.on = false;
    }
}
// Nothing is running: people who have work stand about, phones ring, and whatever he sits in may be worth a living.
void Missions::offers(float dt) {
  if (melbourne()) {
    questOffers(dt);
    return;
  }
  if (!cityDef().jobs) return;
  const uint32_t idle_ = idlers();
  for (int m = 0; m < DEF_N; m++) {
    if (running(m)) {  // whoever has the work is in it now: see Job::act
      host[m].on = false;
      continue;
    }
    const int other = gTaken > 1 ? rival(m) : -1;
    auto rank = [&](int n) { return n == liked ? 0 : !quarter(n) ? 1 : done >> n & 1 ? 3 : 2; };
    if (!offered(m) || (other >= 0 && (rank(other) < rank(m) || (rank(other) == rank(m) && other < m)))) {
      if (other >= 0)
        host[m].on = false;  // he stands there for the other one
      else
        noOffer(host[m], dt);
      continue;
    }
    const Def &d = DEF[m];
    const bool less = quarter(m);
    if (m && !less && !(told >> m & 1)) {
      if (callT <= 0 && my().restT <= 0 && gSeat->dash.line.empty()) {
        told |= 1u << m;
        phone(m == 1 ? C_MINA : d.who, d.call);
        callT = 14;
      }
      if (!several()) continue;  // several players know the place already
    }
    for (Seat &s : seats())
      if (idle_ >> s.no() & 1) s.dash.blip(d.at, less ? 0xffa050 : 0xffd040, less ? BI_JOB : BI_MISSION, !less, d.name);
    const Turn turn(nearestSeat(d.at));
    float D = len(flat(d.at - gSeat->hero.p));
    if (D > 150) {
      host[m].on = false;
      continue;
    }
    if (!Driver::loaded(d.at)) continue;
    vec3 p = onLand(d.at);
    if (d.phone) {
      beacons.add(p, .9f, less ? 0xff8a4a : 0xffc030, !less);
      if (m && !less && D < 60 && (bell += dt) > 3.2f) {
        bell = 0;
        noiseAt(SX_PHONE, p + vec3{0, 1.4f, 0}, .7f);
      }
    } else {
      if (!host[m].on) {
        host[m].put(d.who, d.at, d.yaw);
        if (gTaken > 1) comesBack(host[m]);
      }
      host[m].step(dt);
      vec3 w = gSeat->hero.p - host[m].p;
      if (D < 9) host[m].face = atan2f(w.z, w.x);
      beacons.add(host[m].p + yawDir(d.yaw) * 1.5f, .9f, less ? 0xff8a4a : 0xffc030, !less);
    }
    Seat *const he = idler(d.at);
    if (!he) continue;
    const Turn his(*he);
    bool free_ = gSeat->hero.mode == PM_FOOT || (gSeat->hero.mode == PM_BOARD && gSeat->sk8->st == SK_GROUND) || gSeat->hero.riding();
    vec3 spot = d.phone ? p : p + yawDir(d.yaw) * 1.5f;
    if (!free_ || my().restT > 0 || invitation.m >= 0) continue;
    if (near2(spot, gSeat->hero.p, gSeat->hero.riding() ? 5.f : 1.7f) && len(gSeat->hero.v) < (gSeat->hero.riding() ? 1.5f : 6.f)) {
      if (gTaken > 1) {
        ask(m, d.name, other);
        continue;
      }
      if (d.phone && m) {
        gSeat->dash.hint("E: answer the phone", .2f);
        if (!gSeat->keys.act || gSeat->hero.veh >= 0) continue;
        gSeat->keys.act = false;
      }
      if (gSeat->hero.heat > 1) {
        gSeat->dash.hint("\"Lose the police first. I'm a respectable criminal.\"", .3f);
        continue;
      }
      job.begin(m, false);
      return;
    }
  }
}
// Somewhere to stand for whoever wants to begin something. True when he does.
bool Missions::spot(vec3 p, unsigned col, int icon, const char *name, const std::string &what, bool ok, const char *need_, float R) {
  gSeat->dash.blip(p, col, icon, false, name);
  if (len2(flat(p - gSeat->hero.p)) > 110 * 110) return false;
  vec3 q = onLand(p);
  beacons.add(q, 1, col, false);
  if (!near2(q, gSeat->hero.p, R, 3) || my().restT > 0) return false;
  if (!ok) {
    gSeat->dash.hint(std::string(name) + ": " + need_, .2f);
    return false;
  }
  gSeat->dash.hint("E: " + what, .2f);
  if (!gSeat->keys.act) return false;
  gSeat->keys.act = false;
  return true;
}
// What one player does alone: skate spots and shifts. He asks nobody, and begins at once.
void Missions::personal(float dt) {
  Vehicle *c = mine();
  const bool several = gTaken > 1, wanted_ = several && gSeat->hero.heat > 0;
  if (several && (invitation.m >= 0 || my().soon >= 0 || gSeat->hero.dead || gSeat->hero.busted)) {  // there is something else for him to decide
    for (int i = 0; i < SPOTS.n(); i++) gSeat->dash.blip(SPOTS[i].p, 0xff8ad0, BI_SKATE, false, SPOTS[i].name);
    return;
  }
  auto his = [](Job &j) -> Job & {
    j.crew = 1u << gSeat->no(), j.boss = gSeat->no(), j.shared = false;
    return j;
  };
  for (int i = 0; i < SPOTS.n(); i++)
    if (spot(SPOTS[i].p, 0xff8ad0, BI_SKATE, SPOTS[i].name, fmt("%s, %s points", SPOTS[i].name, commas(SPOTS[i].score).c_str()),
             !wanted_ && (gSeat->hero.mode == PM_BOARD || (c && c->kind == VK_BMX)), wanted_ ? "lose the police first" : "bring the board (G) or a BMX",
             2.2f)) {
      his(vacant()).sideBegin(TRICKS, i);
      return;
    }
  const bool cab = c && c->kind == VK_CAB;
  if (c && (cab || c->kind == VK_POLICE) && !c->wrecked && my().restT <= 0 && !my().offered) {
    float &giftT = my().giftT;
    if (wanted_) {
      giftT = 0;
      if (gSeat->keys.act) gSeat->dash.hint("Lose the police first, then you can start a shift", 2);
      return;
    }
    giftT = giftT < 0 ? 0 : giftT + dt;
    if (giftT < 7) gSeat->dash.hint(cab ? "E: start a taxi shift" : "E: answer police calls", .2f);
    if (gSeat->keys.act) {
      gSeat->keys.act = false;
      Job &j = his(vacant());
      j.sideBegin(cab ? TAXI : VIGIL);
      if (j.cur == VIGIL) j.level = 0;
      return;
    }
  } else
    my().giftT = -1;
}
void Missions::personalForAll(float dt) {
  const uint32_t idle_ = idlers();
  for (Seat &s : seats()) {
    if (!(idle_ >> s.no() & 1)) continue;
    const Turn turn(s);
    beacons.who = 1u << s.no();
    personal(dt);
  }
  for (Worker &w : worker) w.offered = false;
  beacons.who = idlers();
}
void Missions::idle(float dt) {
  const bool alone = gTaken == 1;
  offers(dt);
  if (!mades.empty() && !(alone && jobOf(*gSeat))) madeOffers(dt);
  if (jobOf(*gSeat)) {  // what follows is for the first player only, apart from the races and what everybody does alone
    if (!alone) raceOffers(), personalForAll(dt);
    return;
  }
  if (alone && cityDef().jobs && gStory && awake > 2.2f && !(done & 1) && !(told & 1) && open(0)) {
    told |= 1;
    job.begin(0, false);
    return;
  }
  yard();
  Vehicle *c = mine();
  if ((done & 2) && alone && cityDef().jobs)
    for (int i = 0; i < RACE_N; i++) {
      const RaceDef &d = RACES[i];
      bool ok = c && (c->kind == d.kind || (d.kind == VK_SPORT && c->kind == VK_MUSCLE) || (d.kind == VK_MUSCLE && c->kind == VK_SPORT) ||
                      (d.kind == VK_SPORTBIKE && c->kind == VK_CHOPPER));
      if (spot(d.gate[0], 0xff6a3a, BI_JOB, d.name, std::string(d.name) + ", purse $" + commas(d.purse), ok,
               (std::string("bring a ") + VEH[d.kind].name).c_str(), 6)) {
        job.sideBegin(STREET, i);
        return;
      }
    }
  if ((done & 2) && cityDef().jobs && bought < STOCK_N) {
    const auto &q = STOCK[bought];
    if (!pitched && !bought && gSeat->hero.cash >= q.price && callT <= 0 && my().restT <= 0 && gSeat->dash.line.empty()) {
      pitched = true;
      callT = 14;
      phone(C_MURRAY, "Kid! You have money! I can hear it! I sell cars now, one at a time. Tenth and 47th, look for the yellow sign.");
    }
    if (spot(MOTORS.p, 0xf5c22a, BI_CAR, MOTORS.name, fmt("buy the %s, $%s", VEH[q.kind].name, commas(q.price).c_str()), gSeat->hero.veh < 0,
             "leave that outside. It lowers the tone", 1.6f) &&
        places.spend(q.price)) {
      park(q.kind, q.col);
      bought++;
      gSeat->dash.say("SOLD", fmt("One %s. No refunds", VEH[q.kind].name), 0xf5c22a, 3);
      say(C_MURRAY, q.line);
      return;
    }
  }
  if (!alone) {
    raceOffers();
    personalForAll(dt);
    return;
  }
  if (cityDef().jobs && spot(LAP_AT, 0xff8a4a, BI_JOB, "THE PIT", best > 0 ? fmt("one lap (best %.2f)", best) : "one lap against the clock", c && c->s().cls != VC_CAR,
           "bring anything with two wheels", 5)) {
    job.sideBegin(CROSS);
    return;
  }
  personal(dt);
}

void Missions::before(float dt) {
  follow();
  beacons.list.clear();
  if (awake >= 0) awake += dt;
  for (const Seat &s : seats()) worker[s.no()].restT = std::max(0.f, worker[s.no()].restT - dt);
  callT = std::max(0.f, callT - dt);
  for (Job &j : jobs)  // it is getting dark for the next step of a job around somebody who is out of it: one of the others takes that over
    if (j.cur >= 0) {
      uint32_t up = 0;
      j.each([&] { up |= (uint32_t)(!gSeat->hero.dead && !gSeat->hero.busted) << gSeat->no(); });
      j.each([&] {
        if (up >> gSeat->no() & 1 || places.my().dipBy != &j) return;
        if (up)
          places.dipLeft(up);
        else
          places.dipOff(&j);
      });
    }
  places.step(dt);
  trams.power = !(melbourne() && running(Q_BUS));  // Norm is right: there is not a tram moving
}
void Missions::pager(float dt) {
  Worker &w = my();
  if (auto &call = w.call; !call.empty()) {
    call.front().t -= dt;
    if (call.front().t <= 0 && gSeat->dash.line.size() < 3) {
      if (fabsf(gTime - w.rangT) > 5) snd.play(SX_PAGER, .5f);
      w.rangT = gTime;
      gSeat->dash.talk(CAST_NAME[call.front().who], call.front().text);
      call.erase(call.begin());
    }
  }
}
void Missions::home(float dt) {
  // something fast at the barricade, with the keys in it: somebody's at first, later whatever he owns
  if (!giftGone && cityDef().jobs) {
    static const vec3 at_{74.5f, 1, -3.4f};
    const float D = len(flat(at_ - gSeat->hero.p));
    Vehicle *g = gift.i >= 0 && cars.v[gift.i].on && cars.v[gift.i].gen == gift.gen ? &cars.v[gift.i] : nullptr;
    if (gift.i >= 0 && (!g || g->driver >= 0 || len(g->p - at_) > 6)) {
      if (g) g->mission = false;
      giftGone = owns.empty();
      if (!owns.empty() && D > 130 && (!mine() || mine()->kind != garage)) gift = Slot();
      g = nullptr;
    } else if (gift.i < 0 && D < 130 && Driver::loaded(at_)) {
      const bool big = garage == VK_BUS || garage == VK_LIMO;
      for (auto &c : cars.v)
        if (c.on && c.driver < 0 && c.id != gSeat->hero.veh && !c.mission && len(c.p - at_) < VEH[garage].half.x + 2.5f) cars.remove(c.id);
      int i = cars.spawn(garage, onLand(at_), big ? PI / 2 : -.35f, VM_PARKED, rgb(garageCol));
      if (i >= 0) {
        cars.v[i].mission = true;
        gift = {i, cars.v[i].gen};
      }
    }
    if (owns.size() > 1 && !jobOf(*gSeat) && gSeat->hero.mode == PM_FOOT && D < 7 && gift.i >= 0) {
      const size_t next = (pick + 1) % owns.size();
      gSeat->dash.hint(fmt("E: swap it for your %s", VEH[owns[next].first].name), .2f);
      if (gSeat->keys.act) {
        gSeat->keys.act = false;
        snd.play(SX_DOOR);
        fetch(next);
        g = nullptr;
      }
    }
    if (g && (!owns.empty() || !(done & 2)))
      gSeat->dash.blip(g->p, garageCol == 0x0c0d10 || garageCol == 0x17181c ? 0xc8ccd4 : garageCol, BI_CAR, false,
                 !owns.empty() ? "Your ride" : "Somebody's Vesper GT");
  }
  if (roll >= 0 && (roll += dt) > 90) roll = -1;
  if (!jobOf(*gSeat) && (done >> 11 & 1)) {
    const int h = (int)gEnv.hour;
    if (h >= 8 && dawn < 8) places.pay(500, "Rent. Four parking spaces, honest work");
    dawn = h;
  }
}
void Missions::step(float dt) {
  if (gTaken > 1) {
    together(dt);
    return;
  }
  before(dt);
  job.sceneStep(dt);
  pager(dt);
  home(dt);
  if (job.cur >= 0 && (gSeat->hero.dead || gSeat->hero.busted)) {
    job.fail(gSeat->hero.dead ? "You got flattened. Clean the sidewalk later." : "You got arrested. The trial took four minutes.");
  }
  if (Worker &w = my(); w.failT > 0 && job.cur < 0 && !gSeat->hero.dead && !gSeat->hero.busted) {
    w.failT -= dt;
    gSeat->dash.hint(job.save.m == w.failed ? "T: try again from the last stop" : "T: try again", .2f);
    if (gSeat->keys.retry) {
      w.failT = 0;
      if (w.failed == QUEST)
        job.questBegin(w.quest, true);
      else if (isMade(w.failed))
        job.madeBegin(w.failed, true, true);
      else
        job.begin(w.failed, true, true);
    }
  }
  job.work(dt);
  for (auto &a : job.act) a.step(dt);
  gSeat->keys = Keys();
}
void Job::work(float dt) {
  police.his().cap = cur < 0 ? 5.f : 0.f;
  police.his().grip = 1;
  traffic.ease = cur == STREET ? .2f : cur == TAXI || cur == VIGIL ? .45f : 1.f;
  fresh = enter;
  enter = false;
  pull = -1;
  if (cur >= 0) gSeat->dash.clearJob();
  if (cur >= 0 && cur < DEF_N)
    script(dt);
  else if (cur == MADE)
    madeStep(dt);
  else if (cur >= TAXI)
    side(dt);
  else
    missions.idle(dt);
  if (police.his().cap <= 0 && gSeat->hero.heat > 0) police.clear();
  if (face && gSeat->dash.goalOn && !talking()) {
    face = false;
    look(gSeat->dash.goal);
  }
  if (!enter) t += dt;
  total += dt;
}
