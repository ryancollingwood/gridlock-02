// ---- jobs in a city with several players ----
// With several players a job is not begun by walking up to somebody. Whoever does so proposes it, and everybody is asked. A countdown runs, and at its end, or
// when all places are taken, those who have accepted are taken to where it starts. Whoever is wanted has to lose the police first: he can neither propose nor
// accept, and an acceptance is void once he is wanted.
// One job at a time is shared by several. Beside it everybody else may have one to himself: because nobody else has accepted, or because the others in it were
// killed, were arrested or have left the city. Those who are alone in theirs are asked to join the next one, too, and give up their own if they do. While
// a shared job runs nobody is asked: whoever has nothing to do begins the next one by himself, at once.
void Missions::ask(int m, const char *name, int other) {
  my().offered = true;
  if (gSeat->hero.heat > 0) {
    gSeat->dash.hint("Lose the police first. Nobody works with that behind him", .3f);
    return;
  }
  const bool alone = shared();
  std::string tip = alone ? fmt("E: do %s by yourself", name) : std::string("E: ask everybody to join ") + name;
  if (quarter(m)) tip += again(m) ? " again, for a quarter of the pay" : " before its turn, for a quarter of the pay";
  if (other >= 0 && my().failT <= 0) {  // the same person has something else, too. T may still be for the job that has failed
    tip += std::string(". T: ") + nameOf(other) + " instead";
    if (gSeat->keys.retry) liked = other;
    gSeat->keys.retry = false;
  }
  gSeat->dash.hint(tip, .2f);
  if (!gSeat->keys.act) return;
  gSeat->keys.act = false;
  if (alone)
    byHimself(m);
  else
    propose(m);
}
void Missions::byHimself(int m) {
  if (running(m) || jobOf(*gSeat)) return;
  Worker &w = my();
  w.soon = m, w.soonT = 0;
}
// Whoever begins one by himself does so as soon as the streets are there: he may be far from them, and the others must not have to wait for that.
void Missions::beginAlone(float dt) {
  for (Seat &s : seats()) {
    Worker &w = worker[s.no()];
    const int m = w.soon;
    if (m < 0) continue;
    if (s.hero.dead || s.hero.busted || s.hero.heat > 0 || jobOf(s) || doing(m)) {
      w.soon = -1;
      continue;
    }
    if (!tileReady(whereIs(m)) && (w.soonT += dt) < 10) {  // see whereabouts()
      s.dash.hint(fmt("On your way to %s", nameOf(m)), .2f);
      continue;
    }
    w.soon = -1;
    vacant().start(m, 1u << s.no());
  }
}
void Missions::propose(int m) {
  if (invitation.m >= 0 || shared() || running(m) || jobOf(*gSeat)) return;
  invitation = {m, NOTICE, 1u << gSeat->no(), whereIs(m), gSeat->no()};
  for (Worker &w : worker)
    if ((w.failed == QUEST ? w.quest : w.failed) == m) w.failT = 0;
  for (Seat &s : seats())
    if (&s != gSeat) s.dash.say(nameOf(m), quarter(m) ? "Everybody is asked to join, for a quarter of the pay" : "Everybody is asked to join", 0xffc020, 3);
  snd.play(SX_PAGER, .5f);
}
void Missions::invite(float dt) {
  Invitation &q = invitation;
  if (q.m < 0) return;
  q.left -= dt;
  const int places_ = placesIn(q.m);
  const uint32_t his = 1u << q.by;
  auto count = [](uint32_t bits) { return __builtin_popcount(bits); };
  for (Seat &s : seats()) {
    const uint32_t me = 1u << s.no();
    const bool well = !s.hero.dead && !s.hero.busted, wanted_ = s.hero.heat > 0, asked = me == his;
    const bool room = count(q.yes | (q.off || asked ? 0 : his)) < places_;
    if (wanted_ || !well)
      q.yes &= ~me;
    else if (s.keys.retry && (q.yes & me || room)) {
      q.yes ^= me;
      if (asked) q.off = !(q.yes & me);
    } else if (asked && !q.off)
      q.yes |= me;  // he has lost the police again
    s.keys.retry = false;
    if (!well) continue;
    const std::string when = nameOf(q.m) + std::string(quarter(q.m) ? " (a quarter of the pay)" : "") +
                             fmt(" starts in %d, %d of %d places taken. ", std::max(1, (int)ceilf(q.left)), count(q.yes), places_);
    const bool yes = q.yes & me, full = !yes && count(q.yes | (q.off || asked ? 0 : his)) >= places_;
    const Job *j = jobOf(s);
    const char *what = yes       ? "You are in. T: stay out"
                       : full    ? "There is no place left"
                       : wanted_ ? "Lose the police to join"
                       : !j      ? "T: join, and be taken there"
                       : j->cur == TAXI || j->cur == VIGIL ? "T: join, and end your shift" : "T: join, and give up what you are doing";
    s.dash.hint(when + what, .2f);
  }
  if (count(q.yes) >= places_) q.left = 0;  // nobody else can come
  if (q.left > 0) return;
  const Invitation z = q;
  q = Invitation();
  if (z.yes) {  // that may be the one who asked and nobody else: then he does it by himself
    for (Seat &s : seats())
      if (Job *j = z.yes >> s.no() & 1 ? jobOf(s) : nullptr) {
        const Turn turn(s);
        j->giveUp();
      }
    vacant().start(z.m, z.yes);
    return;
  }
  for (Worker &w : worker) w.restT = std::max(w.restT, 3.f);
  for (Seat &s : seats()) s.dash.say("CALLED OFF", std::string(nameOf(z.m)) + ": nobody was free", 0xff5a4a, 3);
}
void Job::start(int m, uint32_t who) {
  if (isRace(m)) {
    raceBegin(m, who);
    return;
  }
  crew = who;
  shared = who & (who - 1);
  boss = __builtin_ctz(who);
  const Turn turn(gSeats[boss]);
  if (isMade(m))
    madeBegin(m, false);
  else if (melbourne())
    questBegin(m);
  else
    begin(m, false);
  if (cur < 0) return;  // the level has just lost it
  const float yaw = missions.yawOf(m);
  const vec3 f = yawDir(yaw), p = missions.whereIs(m) + f * (!isMade(m) && !melbourne() && DEF[m].phone ? .9f : 2.f);
  if (!tileReady(p)) W.stream(p, {0, 0, 0}, true);  // it was loaded while they were asked: see Game::whereabouts
  int k = 0;
  for (Seat &s : seats()) {
    if (!in(s)) continue;
    const Turn his(s);
    const float side = (k + 1) / 2 * (k & 1 ? 1.2f : -1.2f);  // next to each other along the pavement
    k++;
    s.player->toFoot(Player::freeNear(onLand(p + vec3{-f.z, 0, f.x} * side), p.y + .5f), wrapPi(yaw + PI));
    s.player->board = true;
    s.viewer.turnAll(s.hero.yaw);
    s.viewer.look = yawDir(s.hero.yaw);
    s.hero.healAll();
    s.dash.tipT = 0;
    s.dash.say(missions.nameOf(m), shared ? "You are all in this together" : "You are on your own", 0xffc020, 3);
  }
}
// Where tricks count in the jobs that are about them, for everybody in the job.
bool Job::trickSpot(vec3 &p, float &R) const {
  if (cur == 0) {
    p = DEF[0].at - CITY_DEF[0].at, R = 170;  // the block, or as much of the city around Mina if a level has moved her
    return true;
  }
  if (cur == MADE) {
    const MadeJob::Stage *s = st < (int)made->stage.size() ? &made->stage[(size_t)st] : nullptr;
    if (!s || s->kind != SG_TRICKS || num[4] == 0) return false;
    p = s->p, R = s->R;
    return true;
  }
  if (cur != QUEST || quest != Q_SKATE || st < 2) return false;
  p = SPOTS[plan.pick].p, R = SPOTS[plan.pick].r;
  return true;
}
bool Job::onSpot() const {
  vec3 p;
  float R = 0;
  return !trickSpot(p, R) || len(flat(gSeat->hero.p - p)) <= R;
}
// Alone it is over as soon as he rolls away. With several players one of them has to be there. When the only one was killed the others need a moment to come.
bool Job::offSpot(float dt) {
  offT = anyone([&] { return onSpot(); }) ? 0 : offT + dt;
  return offT > (gTaken > 1 ? 15.f : 0.f);
}
void Job::countTricks() {  // from now on
  std::fill(got, got + SEATS, 0);
  each([&] { scoreWas[gSeat->no()] = gSeat->sk8->score; });
}
// What all of them have scored there. Whoever is killed or leaves scores no more, but what he has done stays. start: the score at the beginning, for somebody
// who has been alone all the time, as it has always been counted.
Big Job::tricked(float start) {
  Big all = 0;
  each([&] {
    const int k = gSeat->no();
    if (onSpot()) got[k] += gSeat->sk8->score - scoreWas[k];
    scoreWas[k] = gSeat->sk8->score;
  });
  for (const Big &g : got) all += g;
  return gTaken > 1 ? all : gSeat->sk8->score - (Big)start;
}
// Whom the scripts mean by "the player": whoever sits in the car that the job is about, or else whoever is clearly nearest to where it goes on. A race that
// somebody runs alone stays with him.
void Job::chooseBoss() {
  if (!(crew >> boss & 1)) boss = __builtin_ctz(crew);
  const bool his = own || places.visitor[boss].dipT >= 0 || (race.gate.size() && !race.over);
  if (his) return;
  auto works = [&](const Seat &s) {
    if (!s.hero.riding() || s.hero.veh < 0) return false;
    for (int k = 0; k < 12; k++)
      if (veh(k) && s.hero.veh == car[k].i) return true;
    return false;
  };
  if (works(gSeats[boss])) return;
  const Dash &d = gSeats[boss].dash;
  float best = d.goalOn ? len(d.goal - gSeats[boss].hero.p) * .6f : 0;
  int b = boss;
  for (const Seat &s : seats()) {
    if (!in(s)) continue;
    if (works(s)) {
      boss = s.no();
      return;
    }
    if (const float l = len(d.goal - s.hero.p); d.goalOn && l < best) best = l, b = s.no();
  }
  boss = b;
}
template <class F>
void JobTools::tellAll(int from, uint32_t whom, F &&f) {
  const Turn turn(gSeats[from]);
  Dash &d = gSeat->dash;
  const size_t blips = d.blips.size(), lines = d.line.size(), bigs = d.big.size();
  const std::string tip = d.tip;
  const float tipT = d.tipT;
  f();
  for (Seat &s : seats()) {
    if (&s == gSeat || !(whom >> s.no() & 1)) continue;
    Dash &o = s.dash;
    o.goalOn = d.goalOn;
    o.goal = d.goal;
    o.task = d.task;
    o.timer = d.timer;
    o.countName = d.countName;
    o.count = d.count;
    o.countMax = d.countMax;
    o.meter = d.meter;
    o.meterName = d.meterName;
    for (size_t i = blips; i < d.blips.size(); i++) o.blip(d.blips[i].p, d.blips[i].col, d.blips[i].icon, d.blips[i].edge, d.blips[i].name);
    for (size_t i = lines; i < d.line.size(); i++) o.talk(d.line[i].who, d.line[i].text, d.line[i].dur);
    for (size_t i = bigs; i < d.big.size(); i++) o.say(d.big[i].a, d.big[i].b, d.big[i].col, d.big[i].dur);
    if (d.tipT != tipT || d.tip != tip) o.hint(d.tip, d.tipT);
  }
}
// One tick of a job in a city with several players.
void Job::together(float dt) {
  if (talking()) {  // somebody has come to town in the middle of a scene: the rest of it is heard on the way
    for (; beat < scene.size(); beat++) gSeats[boss].dash.talk(CAST_NAME[scene[beat].who], scene[beat].text);
    scene.clear();
  }
  const uint32_t were = crew;
  if (!were && race.racer.empty()) {  // whoever had it to himself has left the city
    const Turn turn(gSeats[0]);
    clean();
    cur = -1;
    story = false;
    return;
  }
  each([&] {
    Seat &s = *gSeat;
    if (!s.hero.dead && !s.hero.busted) return;
    const bool there = race.racer.size() && !racer();  // he has his place already
    crew &= ~(1u << s.no());
    s.dash.clearJob();
    places.freebie &= ~(1u << s.no());
    if (crew && !there) s.dash.say("OUT OF THE JOB", "The others carry on", 0xff5a4a, 3);
  });
  if (!crew && race.racer.size()) {
    raceOver();
    return;
  }
  if (!crew) {
    crew = were;  // they are the ones to be told
    if (!(were >> boss & 1)) boss = __builtin_ctz(were);
    const bool one = !(were & (were - 1));
    const char *why = !one ? "Nobody is left standing." : gSeats[boss].hero.dead ? "You got flattened. Clean the sidewalk later." : "You got arrested. The trial took four minutes.";
    tellAll(boss, crew, [&] { fail(why); });
    return;
  }
  if (shared && !(crew & (crew - 1))) {
    shared = false;
    each([&] {
      if (race.racer.empty() || racer()) gSeat->dash.say("ON YOUR OWN", "The others are out. The job is all yours", 0xffc020, 3);
    });
  }
  if (race.racer.size()) {
    raceTogether(dt);
    each([&] {
      if (cur >= 0 && gSeat->hero.heat > 0) police.clear();
    });
    return;
  }
  chooseBoss();
  const uint32_t they = crew;
  tellAll(boss, they, [&] {
    if (after) {
      auto f = std::move(after);
      after = nullptr;
      f();
    }
    if (cur >= 0) work(dt);
    for (const Seat &s : seats())
      if (they >> s.no() & 1) police.hunt[s.no()].cap = police.his().cap, police.hunt[s.no()].grip = police.his().grip;
  });
  each([&] {  // tricks count in one place only, and not everybody has to be there
    vec3 p;
    float R = 0;
    if (cur < 0 || onSpot() || !trickSpot(p, R)) return;
    gSeat->dash.goalOn = true;
    gSeat->dash.goal = p;
    gSeat->dash.hint(std::string("Tricks count only ") + (cur == MADE ? "where the job says" : cur ? std::string("at ") + SPOTS[plan.pick].name : "around the block"), .2f);
  });
  each([&] {
    if (cur >= 0 && police.his().cap <= 0 && gSeat->hero.heat > 0) police.clear();
  });
}
void Missions::together(float dt) {
  before(dt);
  home(dt);
  for (Seat &s : seats()) {
    const Turn turn(s);
    police.his().cap = 5;
    police.his().grip = 1;
    pager(dt);
  }
  // what jobs share: the streets are as empty as the one that wants them emptiest asks for. Each has its own lights, and its own gangsters
  float ease = 1;
  traffic.thin = 0;
  for (Job &j : jobs) {
    if (j.cur >= 0) {
      traffic.ease = 1;
      beacons.who = j.crew;
      j.together(dt);
      ease = std::min(ease, traffic.ease);
    }
    police.marked[j.no] = j.cur >= 0 ? j.crew : everybody();
    for (auto &a : j.act) {
      if (j.cur < 0 && a.on && a.tick % 20 == 0 && fromSeats(a.p) > 60 && unseen(a.p)) a.on = false;  // nobody sees him go
      const Turn turn(nearestSeat(a.p));
      a.step(dt);
    }
  }
  traffic.ease = ease;
  for (Seat &s : seats()) {
    const Turn turn(s);
    Worker &w = my();
    w.failT = std::max(0.f, w.failT - dt);
    const int m = w.failed == QUEST ? w.quest : w.failed;
    if (w.failT <= 0 || m < 0 || invitation.m >= 0 || w.soon >= 0 || jobOf(s) || running(m) || s.hero.dead || s.hero.busted) continue;
    if (!onOffer(m)) continue;  // it was before its turn, and the others have gone home
    s.dash.hint(s.hero.heat > 0 ? "Lose the police to try again" : shared() ? "T: try again by yourself" : "T: ask everybody to try again", .2f);
    if (!s.keys.retry || s.hero.heat > 0) continue;
    s.keys.retry = false;
    if (shared())
      byHimself(m);
    else
      propose(m);
  }
  beacons.who = idlers();
  idle(dt);  // what is on offer
  beacons.who = ~0u;
  beginAlone(dt);
  invite(dt);
  for (Seat &s : seats()) s.keys = Keys();
}
