// ---- a stunt jump: made while trying the level, taken from the shelf, and made again ----
static void testLeaps(int seed) {
  const std::string dir = testFolder(), path = dir + "/levels/leaps.txt";
  check(!dir.empty(), "a temporary folder can be made");
  Level first;
  first.id = 0x1ea95, first.name = "LEAPS", first.city = melbourne();
  std::string why;
  check(LevelFiles::write(path, first.text()) && levelFiles.open(path, why), "the level can be opened: " + why);
  srand((unsigned)seed);
  EditTest T;
  if (const char *l = getenv("LOOK")) T.shots = l;
  if (!openGL(T.fb)) return check(false, "there is a picture");
  R.budget = 1e9f;
  game.init();
  front.leave();
  game.mode = Game::PLAY;
  gSeat->in = Input();
  saves.open(dir);
  saves.anew();
  front.tally.secs = 90;  // the harness does not count the time
  // A straight street without anything on it, and a ramp in its middle.
  Rng r(seed);
  vec3 ramp, d;
  int id = 0;
  for (int k = 0; k < 4000 && !id; k++) {
    const int i = r.i((int)gMap.lane.size());
    const Lane &l = gMap.lane[(size_t)i];
    if (l.link || l.len < 130 || l.spd > 16 || len(flat(l.p[0] - gSeat->hero.p)) > 900) continue;
    if (len(l.p.back() - l.p[0]) < l.len - .2f || fabsf(l.p.back().y - l.p[0].y) > 1.5f) continue;
    ramp = gMap.at(i, 62, &d);
    Edit e;
    e.what = PC_KICKER, e.p = ramp, e.yaw = atan2f(d.z, d.x), e.size = {6, 1.3f, 4};
    if (worries(e) & ~(WO_BLOCKS | WO_ROAD)) continue;
    id = workshop.set(e);
  }
  check(id, "there is room for a ramp");
  if (!id) return;
  const int stood = (int)gLevel.list.size();
  const Visitor &me = places.my();
  auto fly = [&](float speed) {  // over the ramp with a car, and until it has come down
    gSeat->dash.big.clear();
    const vec3 at = ramp - d * 45.f;
    W.stream(at, {0, 0, 0}, true);
    gSeat->player->toFoot(at, 0);
    for (auto &q : cars.v)
      if (q.on && len(flat(q.p - ramp)) < 170) cars.remove(q.id);
    const int c = cars.spawn(VK_SPORT, at + vec3{0, .3f, 0}, atan2f(d.z, d.x), VM_PARKED);
    check(c >= 0, "there is a car");
    if (c < 0) return;
    gSeat->player->enter(c);
    playOn(150);
    check(gSeat->hero.mode == PM_CAR, "he sits in it");
    float top = 0;
    for (int f = 0; f < 330; f++) {
      for (auto &q : cars.v)  // nobody drives into his way
        if (q.on && q.id != c && len(flat(q.p - ramp)) < 60) cars.remove(q.id);
      gSeat->in = Input();
      if (dot(cars.v[c].p - ramp, d) < -4) cars.v[c].v.x = d.x * speed, cars.v[c].v.z = d.z * speed;
      gSeat->in.down[K_DOWN] = f > 230 && dot(cars.v[c].v, d) > 1;
      if (gSeat->hero.heat > 0) police.clear();
      playOn(1);
      top = std::max(top, gSeat->hero.p.y - ramp.y);
    }
    gSeat->in = Input();
    printf("at %.0f m/s: %.1f m high, last flight %.1f m in %.1f s\n", speed, top, me.last.far, me.last.t);
  };
  auto told = [&](const std::string &a) {
    return std::any_of(gSeat->dash.big.begin(), gSeat->dash.big.end(), [&](const auto &b) { return b.a == a; });
  };
  auto build = [&] {
    T.swap();
    check(game.mode == Game::EDIT, "he can build");
  };
  auto ware = [&] {  // the last thing on the shelf of what can be found
    T.tap(K_3);
    for (int i = 0; i < 40 && !(editor.chosen().kind == ED_JUMP); i++) T.tap(K_CAM);
  };
  build();
  ware();
  check(editor.chosen().kind == ED_JUMP && !editor.full && editor.say.find("make a jump") != std::string::npos,
        "without a jump there is none on the shelf, and he is told how to get one");
  T.swap();
  const long before = gSeat->hero.cash;
  fly(17);
  check(me.last.t > .4f && me.last.far > 6, "he flies, and that is remembered");
  check(len(flat(me.last.p - ramp)) < 8 && dot(yawDir(me.last.yaw), d) > .95f, "from the ramp, along the street");
  check(gSeat->hero.cash == before && !me.jumps(true), "it is not one that counts yet");
  const Visitor::Flight made = me.last;
  build();
  ware();
  check(editor.full && editor.stays && editor.hand.kind == ED_JUMP && len(editor.hand.p - made.p) < .01f, "now it is on the shelf, and has its place already");
  T.look("leap-hand");
  T.tap(K_FIRE);
  check((int)gLevel.list.size() == stood + 1 && gLevel.list.back().kind == ED_JUMP && gLevel.list.back().text == "JUMP 1" && finds.leap.size() == 1,
        std::string("a click makes it one of the level: ") + (workshop.why ? workshop.why : ""));
  const int leap = gLevel.list.back().id;
  ware();
  T.tap(K_FIRE);
  check((int)gLevel.list.size() == stood + 1, "but not twice");
  T.tap(K_AIM);
  editor.full = false;
  T.tap(K_T);
  check(!gLevel.find(leap) && finds.leap.empty(), "it can be undone");
  T.tap(K_RESET);
  check(gLevel.find(leap) && finds.leap.size() == 1, "and done again");
  const Edit was = *gLevel.find(leap);
  T.aim(was.p + vec3{0, .8f, 0});
  T.look("leap-stands");
  check(editor.under.on && editor.under.e.id == leap, "the cross finds it");
  T.tap(K_FIRE);
  check(editor.full && editor.hand.id == leap && !editor.stays && editor.pinned && len(editor.hand.p - was.p) < .001f, "it can be selected");
  T.tap(K_OLLIE);
  T.aim(ramp - d * 20.f + vec3{0, .1f, 0});
  T.tap(K_IMP), T.tap(K_SHOVE);
  T.tap(K_FIRE);
  const Edit now = *gLevel.find(leap);
  check(len(flat(now.p - was.p)) > 5 && fabsf(now.size.x - was.size.x - .5f) < .01f && now.yaw != was.yaw && now.text == was.text,
        "put elsewhere, turned, and made longer");
  T.tap(K_T);
  check(*gLevel.find(leap) == was, "and undone");
  T.aim(was.p + vec3{0, .8f, 0});
  T.tap(K_X);
  check(!gLevel.find(leap), "and taken away");
  T.tap(K_T);
  check(gLevel.find(leap), "and brought back");
  T.tap(K_1);
  T.tap(K_AIM);
  editor.full = false;
  T.aim(was.p + vec3{0, .8f, 0});
  check(!(editor.under.on && editor.under.e.id == leap), "on the other shelves it is not in the way");
  T.swap();
  check(!me.jumps(true), "it still waits to be made");
  fly(17);
  check(me.jumps(true) == 1 && !me.jumps() && told("JUMP 1  1/1"),
        fmt("made again it counts for the level (%d), and not for the city (%d)", me.jumps(true), me.jumps()));
  check(levelFiles.save(), "the level is saved");

  // The next day, as somebody who plays it.
  const std::string text = gLevel.text();
  editor = Editor();
  gLevel = Level(), workshop = Workshop();
  places.my() = Visitor();
  check(levelFiles.open(path, why) && gLevel.text() == text, "the level is there the next day: " + why);
  saves.open(dir);
  saves.anew();
  front.tally.secs = 90;
  playOn(2);
  check(!me.jumps(true), "what he did while building does not count");
  long cash = gSeat->hero.cash;
  fly(10);
  check(!me.jumps(true) && gSeat->hero.cash == cash, "a shorter one does not do");
  fly(17);
  check(me.jumps(true) == 1 && !me.jumps() && told("JUMP 1  1/1"), "the real one does");
  check(gSeat->hero.cash >= cash + 1250, fmt("it pays, and so does having made all of them: %ld", gSeat->hero.cash - cash));
  cash = gSeat->hero.cash;
  fly(17);
  check(gSeat->hero.cash == cash && me.jumps(true) == 1, "but only once");
  for (int i = 0; i < 60; i++) saves.step(1 / 60.f);
  saves.quit();
  places.my() = Visitor();
  check(slurp(dir + "/" + Saves::file()).find(fmt("level_jumps %d", leap)) != std::string::npos, "it is in his game");
  saves.open(dir);
  saves.resume();
  game.mode = Game::PLAY;
  playOn(2);
  check(me.jumps(true) == 1 && !me.jumps(), "and there when he goes on");
  Visitor guest;  // as the host learns what a guest has found
  for (int i : me.ofLevel()) guest.found(i);
  check(guest.jumps(true) == 1 && !guest.tapes(true) && guest.tape.id.empty(), "somebody who brings it to another city still has it");
  saves.quit();
  const std::string inLevel = dir + "/" + Saves::file();
  gLevel = Level();
  finds.follow();
  check(finds.leap.empty() && finds.jump.size() == (size_t)JUMPS.n() && !me.jumps(true), "without the level only those of the city are left");
  saves.off = true;
  snd.stop();
  W.shut();
  for (const std::string &f : {path, inLevel, dir + "/" + Saves::normal(), dir + "/levels/00000000001ea95.save.bad.txt"}) disk::drop(f);
  remove((dir + "/levels").c_str());
  remove(dir.c_str());
}
