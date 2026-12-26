// ---- the beginning and the end of a job ----
void Job::phone(int who, const char *s, float in) {
  each([&] { missions.my().call.push_back({in, who, s, this}); });
}
void Job::rest(float t) {
  each([&] { missions.my().restT = t; });
}
void Job::begin(int m, bool place, bool again) {
  if (!place || save.m != m) save.m = -1;
  rerun = again;
  auto go_ = [this, m] {
    cur = m;
    early = gTaken > 1 && !missions.open(m);
    repeat = missions.done >> m & 1;
    story = true;
    st = 0;
    t = total = 0;
    enter = true;
    cnt = 0;
    shift = 0;
    streak = 0;
    offT = 0;
    each([] { missions.my().failed = -1, missions.my().failT = 0; });  // or T would still offer a job that is no longer there
    for (auto &n : num) n = 0;
    for (int i = 1; i < 8; i++) act[i].on = false;
    for (auto &c : car) c = Slot();
    race = Race();
    for (auto &d : drv) d = Driver();
    gSeat->dash.clearJob();
    if (DEF[m].phone)
      act[0].on = false;
    else
      act[0].put(DEF[m].who, DEF[m].at, DEF[m].yaw);
  };
  clean();
  if (!place) {
    go_();
    return;
  }
  dip([this, m, go_] {
    const Def &d = DEF[m];
    vec3 p = d.at + yawDir(d.yaw) * (d.phone ? .9f : 2.f);
    if (gSeat->hero.veh >= 0) {
      cars.v[gSeat->hero.veh].driver = DR_NONE;
      cars.v[gSeat->hero.veh].in = VehCtl();
    }
    W.stream(p, {0, 0, 0}, true);
    if (m == 0) {
      gSeat->player->toFoot({-33, 0, -1}, 0);
      gSeat->player->toBoard();
      gSeat->sk8->respawn(gSeat->hero.p, 0);
    } else
      gSeat->player->toFoot(Player::freeNear(onLand(p), p.y + .5f), wrapPi(d.yaw + PI));
    gSeat->viewer.turnAll(gSeat->hero.yaw);
    gSeat->hero.healAll();
    police.forgive();
    go_();
    if (save.m == m) resume();
  });
}
void Job::pass(const char *last) {
  save.m = -1;
  const Def &d = DEF[cur];
  int m = cur;
  const bool again = repeat, less = early || repeat;
  if (!early) missions.done |= 1u << m;
  pay(less ? d.pay / 4 : d.pay);
  const char *how = again ? "  (again)  $" : early ? "  (before its turn)  $" : "  $";
  gSeat->dash.say("JOB DONE", std::string(d.name) + how + commas(less ? d.pay / 4 : d.pay), 0xffc020, 5);
  snd.play(SX_PASSED, .75f);
  if (last) say(d.who, last);
  if (m == 11 && !less) missions.finale();
  clean();
  cur = -1;
  story = false;
  rest(6);
}
void Job::fail(const std::string &why) {
  int m = cur == MADE ? made->id : cur;
  bool s = story;
  clean();
  cur = -1;
  story = false;
  rest(5);
  gSeat->dash.say(s ? "JOB BUNGLED" : "OVER", why, 0xff5a4a, 4);
  snd.play(SX_FAILED, .65f);
  if (s)
    each([&] {
      Missions::Worker &w = missions.my();
      w.failed = m;
      w.quest = quest;
      w.failT = 25;
    });
}
void Job::quit(const std::string &why) {
  clean();
  cur = -1;
  rest(2);
  if (!why.empty()) gSeat->dash.say(why, shift ? "Earned $" + commas(shift) : "", 0xffc020, 3);
  shift = 0;
  streak = 0;
}
// Somebody who is alone in it goes elsewhere. What a shift has earned stays his.
void Job::giveUp() {
  auto &call = missions.my().call;  // what somebody still had to say about it does not matter any more
  call.erase(std::remove_if(call.begin(), call.end(), [&](const Missions::Call &c) { return c.of == this; }), call.end());
  places.freebie &= ~crew;
  quit(shift ? "SHIFT OVER" : "");
  race = Race();
  story = false;
}
void Job::sideBegin(int kind, int n) {
  clean();
  cur = kind;
  story = false;
  early = repeat = false;
  st = 0;
  t = total = 0;
  enter = true;
  cnt = n;
  shift = 0;
  streak = 0;
  offT = 0;
  for (auto &q : num) q = 0;
  for (auto &a : act) a.on = false;
  race = Race();
  for (auto &d : drv) d = Driver();
}
