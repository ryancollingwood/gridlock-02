// ---- one job for everybody ----
// With several players a job is not begun by walking up to somebody. Whoever does so proposes it, and everybody is asked. A countdown runs, and at its end, or
// when all places are taken, those who have accepted are taken to where it starts. There is one job at a time. Whoever is wanted has to lose the police first:
// he can neither propose nor accept, and an acceptance is void once he is wanted.
void Missions::ask(int m, const char *name) {
  if (gSeat->hero.heat > 0) {
    gSeat->dash.hint("Lose the police first. Nobody works with that behind him", .3f);
    return;
  }
  gSeat->dash.hint(std::string("E: ask everybody to join ") + name, .2f);
  if (!gSeat->keys.act) return;
  gSeat->keys.act = false;
  propose(m);
}
void Missions::propose(int m) {
  if (job.cur >= 0 || invitation.m >= 0) return;
  invitation = {m, NOTICE, 1u << gSeat->no(), isRace(m) ? raceAt(m) : melbourne() ? post[m] : DEF[m].at, gSeat->no()};
  failT = 0;
  for (Seat &s : seats())
    if (&s != gSeat) s.dash.say(nameOf(m), "Everybody is asked to join", 0xffc020, 3);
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
    const std::string when = fmt("%s starts in %d, %d of %d places taken. ", nameOf(q.m), std::max(1, (int)ceilf(q.left)), count(q.yes), places_);
    const bool yes = q.yes & me, full = !yes && count(q.yes | (q.off || asked ? 0 : his)) >= places_;
    const char *what = yes ? "You are in. T: stay out" : full ? "There is no place left" : wanted_ ? "Lose the police to join" : "T: join, and be taken there";
    s.dash.hint(when + what, .2f);
  }
  if (count(q.yes) >= places_) q.left = 0;  // nobody else can come
  if (q.left > 0) return;
  const Invitation z = q;
  q = Invitation();
  if (z.yes) {  // that may be the one who asked and nobody else: then he does it by himself
    job.start(z.m, z.yes);
    return;
  }
  restT = 3;
  for (Seat &s : seats()) s.dash.say("CALLED OFF", std::string(nameOf(z.m)) + ": nobody was free", 0xff5a4a, 3);
}
void Job::start(int m, uint32_t who) {
  if (isRace(m)) {
    raceBegin(m, who);
    return;
  }
  crew = who;
  boss = __builtin_ctz(who);
  const Turn turn(gSeats[boss]);
  if (melbourne())
    questBegin(m);
  else
    begin(m, false);
  const float yaw = melbourne() ? missions.postYaw[m] : DEF[m].yaw;
  const vec3 f = yawDir(yaw), p = (melbourne() ? missions.post[m] : DEF[m].at) + f * (!melbourne() && DEF[m].phone ? .9f : 2.f);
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
    s.dash.say(missions.nameOf(m), k > 1 || (who & (who - 1)) ? "You are all in this together" : "You are on your own", 0xffc020, 3);
  }
}
// Whom the scripts mean by "the player": whoever sits in the car that the job is about, or else whoever is clearly nearest to where it goes on. What counts
// for one person only (a race, points for tricks) stays with him.
void Job::chooseBoss() {
  if (!(crew >> boss & 1)) boss = __builtin_ctz(crew);
  const bool his = own || places.visitor[boss].dipT >= 0 || (race.gate.size() && !race.over) || (cur == 0) || (cur == QUEST && quest == Q_SKATE && st > 1);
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
void Missions::together(float dt) {
  const uint32_t everybody = ::everybody();
  before(dt);
  home(dt);
  for (const Seat &s : seats()) {
    const Turn turn(gSeats[s.no()]);
    police.his().cap = 5;
    police.his().grip = 1;
  }
  if (job.cur >= 0) {
    const uint32_t were = job.crew;
    for (Seat &s : seats())
      if (job.in(s) && (s.hero.dead || s.hero.busted)) {
        const Turn turn(s);
        const bool there = job.race.racer.size() && !job.racer();  // he has his place already
        job.crew &= ~(1u << s.no());
        s.dash.clearJob();
        if (job.crew && places.my().dipBy == &job) places.dipLeft(job.crew);  // what was to be done to him in the dark is done to one of the others
        if (job.crew && !there) s.dash.say("OUT OF THE JOB", "The others carry on", 0xff5a4a, 3);
      }
    if (!job.crew && job.race.racer.size())
      job.raceOver();
    else if (!job.crew) {
      job.crew = were;  // they are the ones to be told
      tellAll(job.boss, job.crew, [&] { job.fail("Nobody is left standing."); });
    }
  }
  if (job.cur >= 0 && job.race.racer.size()) {
    job.raceTogether(dt);
    for (Seat &s : seats())
      if (const Turn turn(s); job.cur >= 0 && job.in(s) && s.hero.heat > 0) police.clear();
    police.marked = job.crew;
  } else if (job.cur >= 0) {
    job.chooseBoss();
    const uint32_t they = job.crew;
    tellAll(job.boss, they, [&] {
      if (job.after) {
        auto f = std::move(job.after);
        job.after = nullptr;
        f();
      }
      pager(dt);
      if (job.cur >= 0) job.work(dt);
      for (const Seat &s : seats())
        if (they >> s.no() & 1) police.hunt[s.no()].cap = police.his().cap, police.hunt[s.no()].grip = police.his().grip;
    });
    for (Seat &s : seats())
      if (const Turn turn(s); job.cur >= 0 && job.in(s) && police.his().cap <= 0 && s.hero.heat > 0) police.clear();
    police.marked = job.cur >= 0 ? job.crew : everybody;
  } else {
    job.boss = 0;
    police.marked = everybody;
    failT = std::max(0.f, failT - dt);
    for (Seat &s : seats())
      if (failT > 0 && failed >= 0 && invitation.m < 0 && job.in(s) && !s.hero.dead && !s.hero.busted) {
        const Turn turn(s);
        s.dash.hint(s.hero.heat > 0 ? "Lose the police to try again" : "T: ask everybody to try again", .2f);
        if (!s.keys.retry || s.hero.heat > 0) continue;
        s.keys.retry = false;
        propose(failed == QUEST ? job.quest : failed);
      }
    tellAll(job.boss, everybody, [&] { pager(dt); });
    job.work(dt);  // what is on offer
    invite(dt);
  }
  for (auto &a : job.act) a.step(dt);
  for (Seat &s : seats()) s.keys = Keys();
}
