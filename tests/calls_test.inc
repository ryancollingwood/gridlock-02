// ---- somebody rings the police ----
// Which car goes, when a cruiser on its rounds is near and others stand about: gangsters, a wreck, one that hunts another player. Nothing moves meanwhile.
static void testCalls() {
  GLuint fb = 0;
  if (!openGL(fb)) return check(false, "there is a picture");
  game.init();
  front.leave();
  game.mode = Game::PLAY;
  const vec3 here = gSeat->hero.p;
  auto empty = [] {
    for (auto &q : police.u) q = Squad();
    for (auto &c : cars.v)
      if (c.on) cars.remove(c.id);
  };
  auto cruiser = [&](float x) {  // one that drives in traffic
    const int c = cars.spawn(VK_POLICE, here + vec3{x, 0, 20}, 0, VM_RAIL);
    check(c >= 0, "there is a cruiser");
    return c;
  };
  auto squad = [&](int i, bool law, int task) {  // in a place of the list behind that of the cruiser, where it was once taken for it
    const int c = cars.spawn(VK_POLICE, here + vec3{-30, 0, 5.f * (float)i}, 0, VM_SIM);
    check(c >= 0, "there is another car");
    Squad n;
    n.on = true, n.law = law, n.task = task, n.car = c, n.gen = cars.v[c].gen;
    police.u[i] = n;
    return c;
  };
  auto sent = [] {  // the car that is on its way, -1 if none
    int c = -1, n = 0;
    for (auto &q : police.u)
      if (q.on && q.task == Squad::ANSWER && police.runs(q)) c = q.car, n++;
    check(n < 2, "no more than one is sent");
    return c;
  };
  const vec3 there = here + vec3{40, 0, 0};

  empty();
  int c = cruiser(20);
  police.answer(there);
  check(sent() == c && cars.v[c].siren, "the cruiser nearby answers");

  empty();
  c = cruiser(20), squad(5, false, Squad::CHASE);
  police.answer(there);
  check(sent() == c && police.u[5].task == Squad::CHASE, "gangsters do not answer for the police");

  empty();
  c = cruiser(20);
  cars.v[squad(5, true, Squad::CHASE)].wrecked = true;
  police.answer(there);
  check(sent() == c, "nor does a wreck");

  empty();
  c = cruiser(20), squad(5, true, Squad::CHASE);
  police.u[5].prey = 1;
  police.answer(there);
  check(sent() == c && police.u[5].task == Squad::CHASE, "whoever hunts another player goes on with it");

  for (int how = 0; how < 3; how++) {  // the one on its way does not get there
    empty();
    const int old = squad(0, true, Squad::ANSWER);
    c = cruiser(20);
    police.answer(there);
    check(sent() == old && cars.v[c].mode == VM_RAIL, "while one is on its way no other is sent");
    if (how == 0) cars.v[old].wrecked = true;
    if (how == 1) cars.v[old].health = .05f;
    if (how == 2) cars.v[old].gen++;
    police.answer(there);
    check(sent() == c, fmt("when it cannot go on, another one is (%d)", how));
  }

  empty();
  const int bad = cruiser(20);
  cars.v[bad].health = .05f;
  c = cruiser(25);
  police.answer(there);
  check(sent() == c && cars.v[bad].mode == VM_RAIL, "a cruiser about to burn is left where it is");
  empty();
}
