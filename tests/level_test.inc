// ---- levels ------------------------------------------------------------------
static Edit anyEdit(Rng &r, vec3 around, float R) {
  Edit e;
  const float k = r.f();
  e.p = around + vec3{r.r(-R, R), 0, r.r(-R, R)};
  e.p.y = std::max(0.f, terrainY(e.p.x, e.p.z));
  e.yaw = r.r(-9, 9);
  if (k < .55f) {
    e.what = r.i(PC_N);
    const PieceDef &d = PIECES[e.what];
    e.size = {r.r(d.lo.x, d.hi.x), r.r(d.lo.y, d.hi.y), r.r(d.lo.z, d.hi.z)};
    if (e.what == PC_QUARTER) e.size.y = std::min(e.size.y, e.size.x * .9f);
  } else if (k > .92f) {
    e.kind = ED_DECAL, e.what = r.i(DECAL_KINDS), e.out = r.i(2) ? vec3{0, 1, 0} : yawDir(e.yaw), e.wear = r.i(101), e.fade = 10 + r.i(91);
    e.size = {r.r(.2f, 6), r.r(.2f, 4), 0}, e.ink = DECALS[e.what].ink;
    if (Decals::lettering(e.what)) e.text = fmt("%d #", r.i(99)), e.edge = r.i(EDGES);
  } else {
    e.kind = ED_PROP;
    do e.what = r.i(PR_COUNT);
    while (!*PROP_KEY[e.what]);
  }
  return e;
}
static void isHere(Level &l) {  // it lies in the city that is loaded
#ifdef GRIDLOCK_LEVEL_MAPS
  l.city = gCity;
  if (gCity == OWN_MAP) l.map = cellMap().id;
#else
  l.city = melbourne();
#endif
}
// The list, its file and its rules, without a city.
static void testLevels(int seed) {
  static_assert(PICK_KINDS == PU_N && PU_CASH == 7 && PU_FOOD == 1, "names of pickups in a level file");
  Rng r(seed);
  gMap.build();  // the rules of an edit ask where the streets are
  layTramLines();
  gLevel = Level();
  gLevel.on = true;
  gLevel.id = 0x6f1c09a2b7e4d385ull;
  gLevel.name = "ROOFTOP RUN";
  gLevel.other = {"weather 7 rain  20.50"};
  for (int i = 0; i < 600; i++) {
    Edit e = anyEdit(r, {0, 0, 0}, 1000);
    if (const int k = r.i(8); k < 4) {
      e.kind = k == 0 ? ED_PICK : k == 1 ? ED_TAPE : k == 2 ? ED_HIDE : i & 1 ? ED_HIDE_PICK : ED_HIDE_TAPE;
      e.what = k == 0 ? 1 + r.i(7) : k == 2 ? (int)PR_HYDRANT : r.i(60);
      e.price = r.i(5000), e.sum = r.i(900), e.back = 5 + r.i(900);
    }
    const int id = workshop.set(e);
    check(id == Level::OWN + i, fmt("edit %d gets the next number, not %d (%s)", i, id, workshop.why ? workshop.why : ""));
  }
  int taken = 0;
  for (int i = 0; i < 100; i++) taken += workshop.take(Level::OWN + r.i(600));
  check(gLevel.next == Level::OWN + 600, "taking something away gives no number back");
  const std::string good = gLevel.text();
  Level back;
  std::string why;
  check(Level::parse(good, back, why), "a good level is read: " + why);
  check(back.text() == good && back.list == gLevel.list, "a level comes back word for word, and every number exactly");

  for (int i = 0; i < 300; i++) workshop.undo();
  const std::string then = gLevel.text();
  check(then != good, "undo changes it");
  while (workshop.redo()) {
  }
  check(gLevel.text() == good, "redo brings all of it back");
  while (workshop.undo()) {
  }
  check(gLevel.list.size() == 600 + taken - Workshop::KEEP && gLevel.next == Level::OWN + 600, "undo goes back 500 steps, and gives no number back either");

  // What must not get in. The level that was there stays.
  auto refused = [&](const std::string &s, const char *what) {
    Level l;
    l.name = "UNTOUCHED";
    std::string q;
    check(!Level::parse(s, l, q) && !q.empty() && l.name == "UNTOUCHED" && l.list.empty(), std::string("refused: ") + what);
  };
  const std::string head = "gridlock-level 1\nid 6f1c09a2b7e4d385\nname A\ncity newyork\nnext 1100\n";
  auto with = [&](const std::string &l) { return head + l + "\nend\n"; };
  check(Level::parse(with("put 1001 kicker 1 2 3 yaw 1 size 2.6 1 1.8"), back, why), "the shortest level is read: " + why);
  for (float y : {PI, -PI, 3.1416f, 1.5f * TAU, -7.f}) {
    Edit e, f;
    e.id = 1001, e.size = PIECES[PC_KICKER].size, e.yaw = y;
    check(!Level::check(e) && Level::parse(with(Level::line(e)), back, why) && back.list[0] == e, fmt("a ramp turned by %.4f comes back the same", y));
  }
  refused("", "nothing");
  refused("GRIDLOCK 02 SAVE 1\nend\n", "a saved game");
  refused("gridlock-level 2\nend\n", "a newer version");
  refused(good.substr(0, good.size() / 2), "half a file");
  refused(good.substr(0, good.size() - 5), "a file without its end");
  refused(with("put 1001 kicker nan 2 3"), "a place that is no number");
  Level again;
  const std::string jobs = with("giver 1001 murray 1 2 3 yaw 0.500\nplace 1002 drop 3 4 5 6\nplace 1003 pound 4 5 6\n"
                                "change 1004 chrome closed pay 450 needs blockparty,murray name HOT CHROME\nchange 1005 thelot needs nothing\n"
                                "call 1006 murray Kid, 100% of %s is mine.");
  check(Level::parse(jobs, back, why) && back.text().find("call 1006 murray Kid, 100% of %s is mine.\nend\n") != std::string::npos && Level::parse(back.text(), again, why) && again.list == back.list,
        "changes to jobs come back word for word: " + why);
  check(back.list.size() == 6 && back.list[3].closed && back.list[3].pay == 450 && back.list[3].needs == 3 && back.list[4].needs == 0,
        "and mean the same");
  refused(with("giver 1001 nobody 1 2 3"), "a job that nobody knows");
  refused(with("giver 1001 rosa 1 2 3"), "a job of the other city");
  refused(with("place 1001 deckend 1 2 3"), "a place that is fixed");
  refused(with("place 1001 drop 6 1 2 3"), "a sixth envelope");
  refused(with("place 1001 drop 0 1 2 3"), "envelope 0");
  refused(with("change 1001 murray needs murray"), "a job that needs itself");
  refused(with("change 1001 murray needs rosa"), "a need from the other city");
  refused(with("change 1001 murray pay -3"), "pay below nothing");
  refused(with("change 1001 murray pay 1e8"), "far too much pay");
  refused(with("call 1001 murray"), "a call without words");
  const std::string made = with(
      "job 1010 giver gio 1 2 3 yaw 0.500 pay 400 needs 1,2,1020 name ROOF RUSH\nstage 1011 of 1010 at 1 say 1 2 3 yaw 0.000 who gio how 0 text Up there.\n"
      "stage 1012 of 1010 at 2 fetch 1 2 3 yaw 0.000 time 90\nstop 1013 of 1012 at 1 7 8 9\ncall 1014 1010 Come over.\njob 1020 giver mo 4 5 6 name B");
  check(Level::parse(made, back, why) && Level::parse(back.text(), again, why) && again.list == back.list && back.list.size() == 6,
        "a new job comes back word for word: " + why);
  refused(with("stage 1011 of 1010 at 1 go 1 2 3"), "a stage without a job");
  refused(with("job 1010 giver gio 1 2 3 name A\nstop 1011 of 1010 at 1 1 2 3"), "a stop of a job");
  refused(with("job 1010 giver gio 1 2 3 name A\nstage 1011 of 1010 at 1 go 1 2 3\nstop 1012 of 1011 at 1 1 2 3"), "a second place for a stage that has one");
  refused(with("job 1010 giver nobody 1 2 3 name A"), "a job from nobody");
  refused(with("job 1010 giver gio 1 2 3"), "a job without a name");
  refused(with("job 1010 giver gio 1 2 3 needs 1010 name A"), "a job that waits for itself");
  refused(with("job 1010 giver gio 1 2 3 needs 13 name A"), "a job that waits for one that no city has");
  refused(with("call 1001 1010 Hello"), "a call about a job that is not there");
  refused(with("job 1010 giver gio 1 2 3 name A\nstage 1011 of 1010 at 1 dance 1 2 3"), "a stage of a kind that does not exist");
  refused(with("job 1010 giver gio 1 2 3 name A\nstage 1011 of 1010 at 1 chase 1 2 3"), "a chase without a car");
  refused(with("job 1010 giver gio 1 2 3 name A\nstage 1011 of 1010 at 1 go 1 2 3 text " + std::string(400, 'x')), "a text that is too long");
  std::string heap = "job 1010 giver gio 1 2 3 name A";
  for (int i = 0; i < 1000; i++) heap += fmt("\nstage %d of 1010 at %d go 1 2 3", 1011 + i, i + 1);
  std::string big = with(heap);
  if (const size_t k = big.find("next "); k != std::string::npos) big.replace(k, big.find('\n', k) - k, "next 5000");
  refused(big, "a thousand stages");
  refused(with("giver 1001 murray 1 2 3\ngiver 1002 murray 4 5 6"), "two places for one giver");
  refused(with("put 1001 kicker nan 2 3"), "a place that is no number");
  refused(with("put 1001 kicker 1e30 2 3"), "a place outside the city");
  refused(with("put 1001 kicker 1 2 3 size 900 1 1"), "a ramp of 900 m");
  refused(with("put 1001 castle 1 2 3"), "a piece that nobody knows");
  refused(with("put 1001 prop 1 2 3 kind signal"), "a prop that must not be placed");
  refused(with("put 1001 prop 1 2 3"), "a prop without a kind");
  refused(with("put 7 kicker 1 2 3"), "a number of the city's own");
  refused(with("put 1100 kicker 1 2 3"), "a number that is still to be given");
  refused(with("tape 1002 1 2 3\ntape 1002 1 2 3"), "a number twice");
  check(Level::parse(with("tape 1003 1 2 3\ntape 1002 4 2 3"), back, why) && back.list.size() == 2 && back.list[0].id == 1002 && back.list[1].id == 1003,
        "numbers out of order are put in order: an older version writes them like that");
  refused(with("pick 1001 cash 1 2 3 price -5"), "a price below nothing");
  refused(with("tape 1001 1 2 3 4"), "too much in a line");
  const std::string leap = "jump 1001 1.000 2.000 3.000 yaw 0.500 far 12.000 fall 1.500 name THE GAP";
  const std::string other = "\njump 1002 1.000 2.000 3.000 yaw 3.000 far 9.500 fall -0.250 name BACK AGAIN";
  check(Level::parse(with(leap + other), back, why) && Level::line(back.list[0]) == leap &&
            Level::parse(back.text(), again, why) && again.list == back.list && back.list[1].size.y == .25f,
        "two jumps come back word for word: " + why);
  refused(with("jump 1001 1 2 3 yaw 0 far 12 name A"), "a jump without its fall");
  refused(with("jump 1001 1 2 3 yaw 0 far 12 fall 1 name"), "a jump without a name");
  refused(with("jump 1001 1 2 3 yaw 0 far 0.5 fall 1 name A"), "a jump of half a metre");
  refused(with("jump 1001 1 2 3 yaw 0 far 900 fall 1 name A"), "a jump of 900 m");
  refused(with("jump 1001 1 2 3 yaw 0 far 12 fall 1000 name A"), "a jump into the depths");
  refused(with("jump 1001 1 2 3 yaw 0 far nan fall 1 name A"), "a jump whose length is no number");
  refused(with("jump 1001 1 2 9999 yaw 0 far 12 fall 1 name A"), "a jump outside the city");
  refused(with("jump 1001 1 2 yaw 0 far 12 fall 1 name A"), "a jump with a place of two numbers");
  check(Level::parse(with(leap + "\njump 1002 1 2 4 yaw 0.4 far 20 fall 0 name B\ntape 1003 4 5 6"), back, why) && back.list.size() == 2 &&
            Level::line(back.list[0]) == leap && back.list[1].kind == ED_TAPE,
        "of the same jump twice only the first is kept, and all the rest: " + why);
  std::string leaps = head.substr(0, head.size());
  for (int i = 0; i <= Level::JUMPS_MOST; i++) leaps += fmt("jump %d %d 2 3 yaw 0 far 12 fall 1 name A\n", 1001 + i, i * 5);
  refused(leaps + "end\n", "too many jumps");
  refused(with("name " + std::string(500, 'A')), "a line that is too long");
  refused(with(std::string("tape 1001 1 2 3\0", 16)), "a byte that is no text");
  std::string many = head;
  many.replace(many.find("1100"), 4, "99999");
  std::string full = many;
  for (int i = 0; i < Level::CELL + 1; i++) many += fmt("put %d kicker 1 2 3\n", 1001 + i);
  refused(many + "end\n", "too much in one place");
  for (int i = 0; i < Level::MOST + 1; i++) full += fmt("hide %d hydrant 1 2 3\n", 1001 + i);
  refused(full + "end\n", "too many edits");

  for (int n = 0; n < 6000; n++) {
    std::string s = good;
    for (int k = 1 + r.i(4); k > 0; k--) {
      const size_t p = r.next() % s.size();
      const int how = r.i(3);
      if (how == 0)
        s[p] = (char)r.i(256);
      else if (how == 1)
        s.erase(p, 1 + r.i(9));
      else
        s.insert(p, std::to_string((Big)r.next() * (r.chance(.5f) ? -1 : 1)));
    }
    Level a, b;
    if (!Level::parse(s, a, why)) continue;
    check(Level::parse(a.text(), b, why) && a.text() == b.text(), fmt("damaged level %d settles after one reading", n));
    check(a.list.size() <= (size_t)Level::MOST && a.next > (a.list.empty() ? 0 : a.list.back().id), "and stays in range");
  }
  gLevel = Level();
  workshop = Workshop();
}
static bool readyCity() {
  GLuint fb = 0;
  if (!openGL(fb)) return check(false, "OpenGL 4.1 is available"), false;
  game.init();
  front.leave();
  game.mode = Game::PLAY;
  gSeat->in = Input();
  return true;
}
// Every index in the grids belongs to something that is there, and every slot in use to a tile or to a solid that somebody has added by himself.
static void soundWorld(const char *when) {
  std::vector<int> owner(W.sol.size(), -1), rails(W.rails.size(), -1);
  int inTiles = 0, inRails = 0, inProps = 0;
  for (auto &t : W.tile) {
    if (t->state != Tile::LIVE) {
      check(!t->nsol && !t->nrail && !t->nprop, fmt("%s: an unloaded tile holds nothing", when));
      continue;
    }
    for (int i = t->sol0; i < t->sol0 + t->nsol; i++) {
      check(owner[i] < 0, fmt("%s: a solid belongs to one tile", when));
      owner[i] = t->id;
    }
    for (int i = t->rail0; i < t->rail0 + t->nrail; i++) rails[i] = t->id;
    inTiles += t->nsol, inRails += t->nrail, inProps += t->nprop;
  }
  auto used = [](const Slots &s) {
    int n = s.top;
    for (auto &g : s.gap) n -= g.second;
    return n;
  };
  static int loose = -1;  // solids that belong to no tile: trams, shops, the edge of the map
  if (loose < 0) loose = used(W.sSol) - inTiles;
  check(used(W.sSol) == inTiles + loose, fmt("%s: %d slots for solids are used, for %d and %d loose ones", when, used(W.sSol), inTiles, loose));
  check(used(W.sRail) == inRails, fmt("%s: %d slots for rails are used, for %d", when, used(W.sRail), inRails));
  check(used(W.sProp) == inProps, fmt("%s: %d slots for props are used, for %d", when, used(W.sProp), inProps));
  std::set<int> free_;
  for (auto &g : W.sSol.gap)
    for (int i = 0; i < g.second; i++) free_.insert(g.first + i);
  bool ok = true;
  for (auto &c : W.cell)
    for (int i : c) ok &= i < W.sSol.top && !free_.count(i);
  for (auto &c : W.rcell)
    for (int i : c) ok &= i < (int)rails.size() && rails[i] >= 0;
  check(ok, fmt("%s: nothing is left in the grids", when));
}
static void playOn(int n) {
  for (int i = 0; i < n; i++) {
    gSeat->hero.hp = 1;
    game.mode = Game::PLAY;
    game.advance(1 / 60.f);
  }
}
static uint64_t cityPrint() {  // what stands where, whatever its indices are
  Print o;
  for (auto &c : W.cell) {
    std::vector<uint64_t> v;
    for (int i : c) {
      Print q;
      const Solid &s = W.sol[i];
      if (std::any_of(trams.t.begin(), trams.t.end(), [&](auto &q) { return q.sol == i; })) continue;  // it moves
      q.add(s.cx), q.add(s.cz), q.add(s.hx), q.add(s.hz), q.add(s.yb), q.add((int)s.t);
      v.push_back(q.h);
    }
    std::sort(v.begin(), v.end());
    for (uint64_t h : v) o.add(h);
  }
  for (auto &c : W.rcell) o.add(c.size());
  return o.h;
}
// 200 things come, move and go round somebody who walks, skates and falls about.
static void testBuild(int seed) {
  if (!readyCity()) return;
  Rng r(seed);
  soundWorld("before");
  const vec3 home = gSeat->hero.p;
  const uint64_t was = cityPrint();
  gLevel.on = true;
  std::vector<int> mine;
  int moved = 0, hidden = 0;
  for (int i = 0; i < 700; i++) {
    const float k = r.f();
    if (mine.size() < 200 && (i < 200 || k < .4f)) {
      Edit e = anyEdit(r, gSeat->hero.p, 60);
      if (i % 9 == 0) {  // something of the city goes instead
        const Prop *q = nullptr;
        for (int j = 0; j < 400 && !q; j++)
          if (auto &t = W.tile[r.i((int)W.tile.size())]; t->state == Tile::LIVE && t->kind != TK_EDIT && t->nprop)
            if (const Prop &c = W.props[t->prop0 + r.i(t->nprop)]; *PROP_KEY[c.kind] && !c.broken) q = &c;
        if (q) e.kind = ED_HIDE, e.what = q->kind, e.p = q->p, hidden++;
      }
      while (e.solid() && worries(e) & WO_TRACK) e.p.x += 5, e.p.z += 3;  // not on tram tracks: that is forbidden
      const int id = workshop.set(e);
      check(id, std::string("it can be placed: ") + (workshop.why ? workshop.why : ""));
      if (id) mine.push_back(id);
    } else if (k < .8f && !mine.empty()) {
      const int id = mine[r.i((int)mine.size())];
      Edit e = *gLevel.find(id);
      if (!e.solid()) continue;
      e.p += vec3{r.r(-40, 40), 0, r.r(-40, 40)};
      e.yaw += 1;
      moved += workshop.set(e) == id;
    } else if (!mine.empty()) {
      const int at = r.i((int)mine.size());
      check(workshop.take(mine[at]), "it can be taken away");
      mine.erase(mine.begin() + at);
    }
    if (i % 5 == 0) press(r);
    if (i % 50 == 49) {
      const vec3 to = onLand(home + vec3{r.r(-200, 200), 0, r.r(-200, 200)});
      W.stream(to, {0, 0, 0}, true);
      gSeat->player->toFoot(Player::freeNear(to, to.y + 2), 0);
      gSeat->player->board = true;
    }
    playOn(r.i(12));
    if (i % 100 == 99) soundWorld(fmt("after %d changes", i + 1).c_str());
  }
  gSeat->in = Input();
  W.stream(gSeat->hero.p, {0, 0, 0}, true);
  soundWorld("with all of it");
  int seen = 0;
  for (const Edit &e : gLevel.list)
    if (e.kind == ED_PIECE && e.what != PC_RAIL && len(flat(e.p - gSeat->hero.p)) < 100) {
      seen++;
      bool there = false;
      const float top = e.p.y + e.size.y;
      for (int j : W.list(e.p, 1)) there |= fabsf(W.sol[j].yb - top) < .01f && fabsf(W.sol[j].y0 - e.p.y) < .01f;
      check(there, fmt("%s %d stands where it was put", PIECES[e.what].key, e.id));
    }
  for (const Edit &e : gLevel.list)
    if (e.kind == ED_HIDE)
      for (auto &t : W.tile)
        if (t->state == Tile::LIVE && t->kind != TK_EDIT)
          for (int j = t->prop0; j < t->prop0 + t->nprop; j++) check(W.props[j].kind != e.what || len(W.props[j].p - e.p) > .03f, "what was hidden is gone");
  check(moved > 50 && hidden > 5 && seen > 2, fmt("%d moved, %d hidden, %d pieces looked at", moved, hidden, seen));
  while (!gLevel.list.empty()) workshop.take(gLevel.list.back().id);
  W.stream(home, {0, 0, 0}, true);
  for (int i = 0; i < 3; i++) W.stream(home, {0, 0, 0}, true);
  soundWorld("after all of it has gone");
  for (auto &t : W.tile)
    if (t->state == Tile::LIVE && t->d > World::NEAR_R) W.drop(*t);  // those near the start only, as at the start
  // The city must be the one from before, except for what has been knocked over in it.
  for (auto &t : W.tile)
    if (t->state == Tile::LIVE) W.drop(*t);
  W.stream(home, {0, 0, 0}, true);
  soundWorld("loaded again");
  check(cityPrint() == was, "the city is the same as before");

  // Somebody grinds a rail, rides a quarter pipe on a board and on a bike, and it is taken away.
  auto stand = [&](vec3 p) {
    W.stream(p, {0, 0, 0}, true);
    gSeat->player->toFoot(p, 0);
  };
  stand(home);
  Edit e;
  e.what = PC_RAIL;
  e.size = PIECES[PC_RAIL].size;
  e.size.x = 14;
  e.p = home + vec3{0, 0, 3};
  const int rail = workshop.set(e);
  W.stream(home, {0, 0, 0}, true);
  int at = -1;
  W.railsNear(e.p.x, e.p.z, 8, [&](int i, const Rail &q) {
    if (q.name && !strcmp(q.name, "Handrail")) at = i;
  });
  check(at >= 0, "the rail can be found");
  if (at >= 0) {
    Skater &k = *gSeat->sk8;
    k.respawn(W.rails[at].at(1), 0);
    gSeat->hero.mode = PM_BOARD;
    k.pos = W.rails[at].at(1) + vec3{0, .05f, 0};
    k.vel = {6, 0, 0};
    k.toAir(true);
    k.startGrind(at, 1, 0);
    playOn(12);
    check(k.st == SK_GRIND && k.rail == at, "he grinds on it");
    workshop.take(rail);
    W.stream(gSeat->hero.p, {0, 0, 0}, true);
    check(k.rail < 0 && k.st == SK_AIR, "when it goes he is in the air");
    playOn(90);
    check(k.st != SK_GRIND && Game::fine(k.pos) && k.pos.y < home.y + 1, "and lands");
    workshop.undo();
    W.stream(gSeat->hero.p, {0, 0, 0}, true);
  }
  Edit q;
  q.what = PC_QUARTER;
  q.size = PIECES[PC_QUARTER].size;
  q.p = home + vec3{0, 0, 9};
  const int ramp = workshop.set(q);
  W.stream(home, {0, 0, 0}, true);
  for (int i : W.list(q.p, 1))
    if (W.sol[i].t == SOL_QUARTER) at = i;
  Skater &k = *gSeat->sk8;
  k.respawn(q.p + vec3{.8f, 2.5f, 0}, 0);
  gSeat->hero.mode = PM_BOARD;
  k.pos = q.p + vec3{.8f, 2.5f, 0};
  k.toAir(true);
  k.vert = true, k.vertQ = at;
  workshop.take(ramp);
  W.stream(home, {0, 0, 0}, true);
  check(!k.vert && k.vertQ < 0, "whoever is in the air over a quarter pipe forgets it");
  playOn(60);
  const int id = cars.spawn(VK_BMX, home + vec3{0, 1.2f, 3}, 0);
  if (id >= 0) {
    W.railsNear(e.p.x, e.p.z, 8, [&](int i, const Rail &g) {
      if (g.name && !strcmp(g.name, "Handrail")) at = i;
    });
    playOn(1);
    gBikes[id].mode = BM_GRIND, gBikes[id].rail = at, gBikes[id].gs = 5, gBikes[id].gv = 4;
    workshop.take(rail);
    W.stream(home, {0, 0, 0}, true);
    check(gBikes[id].rail < 0 && gBikes[id].mode == BM_AIR, "a bike lets go too");
    playOn(60);
    check(Game::fine(cars.v[id].p), "and is still somewhere");
  }
  soundWorld("at the end");
  snd.stop();
  W.shut();
}
// ---- traffic round what a level has put on the road ----
struct TrafficTest {  // a friend of Traffic
  static const std::vector<Traffic::Thing> &things() { return traffic.fixed; }
  static float density(int lane) { return traffic.density(lane); }
  static bool seen(vec3 p) { return traffic.seen(p); }
  static int before(int lane) {  // the one straight behind it
    const int k = traffic.leadsTo(lane);
    return k < 0 || gMap.lane[(size_t)k].turn != 0 ? -1 : traffic.geo[(size_t)k].from;
  }
  static bool shut(int lane) { return traffic.geo[(size_t)lane].shut; }
  static bool asBefore() {
    for (size_t i = 0; i < traffic.geo.size(); i++)
      if (!traffic.cityShut.empty() && traffic.geo[i].shut != (bool)traffic.cityShut[i]) return false;
    return traffic.bars.empty();
  }
};
static void testPlaced(int seed, float seconds, bool empty) {
  if (!readyCity()) return;
  Rng r(seed);
  gLevel.on = true;
  struct Spot {
    const char *what;
    Edit e;
    vec3 at, along;
    std::map<uint32_t, float> side;  // of the drivers near it: how far they still have to go
    int passed = 0, late = 0;
  };
  std::vector<Spot> spots;
  auto track = [&](vec3 p, float R) {
    vec3 at;
    for (auto &t : tramLines())
      for (auto &q : t.run)
        if (nearWay(q.p, p, R, at)) return true;
    return false;
  };
  // A straight stretch with two lanes, taken by chance, and the nearest junction where no tram has to pass: one would wait there for good.
  const vec3 home = gSeat->hero.p;
  int lane = -1;
  const Junction *j = nullptr;
  for (int k = 0; k < 20000 && lane < 0; k++) {
    const int i = r.i((int)gMap.lane.size());
    const Lane &l = gMap.lane[i];
    if (l.link || l.len < 70 || l.spd > 16 || (l.left < 0) == (l.right < 0) || len(flat(l.p[0] - home)) > 1200) continue;
    if (len(l.p.back() - l.p[0]) < l.len - .5f || fabsf(l.p.back().y - l.p[0].y) > 4) continue;
    if (track(gMap.at(i, l.len * .5f), 4)) continue;
    j = nullptr;
    for (const Junction &q : gMap.node)
      if ((q.signal || melbourne()) && q.in.size() > 1 && !track(q.p, 4) && (!j || len(q.p - l.p.back()) < len(j->p - l.p.back()))) j = &q;
    if (!j || len(j->p - l.p.back()) > 150) continue;
    lane = i;
  }
  if (lane < 0) return check(false, "there is a street for it");
  const Lane &l = gMap.lane[lane];
  const vec3 d = norm(l.p.back() - l.p[0]), rt{-d.z, 0, d.x};
  auto add = [&](const char *what, int piece, vec3 p, vec3 size) {
    Edit e;
    e.what = piece;
    e.p = p;
    e.yaw = atan2f(d.z, d.x);
    e.size = size;
    spots.push_back({what, e, p, d, {}, 0, 0});
    if (empty) return;
    const int id = workshop.set(e);
    check(id, std::string(what) + " can be placed");
  };
  add("ramp in one lane", PC_KICKER, gMap.at(lane, l.len * .5f), {2.6f, 1, 1.8f});
  add("box at the junction", PC_BLOCK, j->p, {1, 1, 1});
  if (melbourne()) {
    vec3 at;
    float R = 2000;
    const std::vector<vec3> *run = nullptr;
    for (auto &t : tramLines())
      for (auto &q : t.run)
        if (nearWay(q.p, l.p[0], R, at)) R = len(flat(at - l.p[0])) + .01f, run = &q.p;
    if (run && nearWay(*run, l.p[0], 2000, at)) {
      size_t i = 30;  // not at a stop
      for (size_t k = i; k + 30 < run->size(); k++)
        if (len((*run)[k] - at) < len((*run)[i] - at)) i = k;
      const vec3 f = norm(flat((*run)[i + 1] - (*run)[i]));
      add("box beside the track", PC_BLOCK, (*run)[i] + vec3{f.z, 0, -f.x} * (TRAM_W + .8f), {1, 1, 1});
    }
    check(spots.size() == 3, "there is a track beside it");
  }
  const vec3 mid = gMap.at(lane, l.len * .7f);
  vec3 stand = onLand(mid + rt * 12.f);
  W.stream(stand, {0, 0, 0}, true);
  stand = Player::freeNear(stand, stand.y + 2);
  gSeat->player->toFoot(stand, 0);
  int hits = 0, worst = 0;
  std::map<int, float> way;
  const int n = (int)(seconds * 60);
  for (int f = 0; f < n; f++) {
    if (len(gSeat->hero.p - stand) > 2) gSeat->player->toFoot(stand, 0);
    gSeat->in = Input();
    gSeat->in.mx = 2;  // he looks round, as people do
    playOn(1);
    if (f < 5) continue;
    int now_ = 0;
    auto touch = [&](const char *who, vec3 p, vec3 q, float hx, float hz) {
      if (!empty)
        for (const Edit &e : gLevel.list) {
          const Edit::Box b = e.box();
          if (fabsf(b.p.y - p.y) < 3 && boxesMeet(p, q, hx, hz, b.p, yawDir(e.yaw), b.hx, b.hz)) {
            now_++;
            const vec3 o = p - b.p, g = yawDir(e.yaw);
            if (hits++ < 5) printf("%.1f s: %s in %s, %.2f %.2f\n", f / 60.f, who, PIECES[e.what].key, dot(o, g), cross(g, o).y);
          }
        }
    };
    for (const Traffic::Agent &a : traffic.ag) {
      if (!a.on || a.st != Traffic::T_DRIVE) continue;
      touch(VEH[a.kind].name, a.p, a.dir, VEH[a.kind].half.x - .05f, VEH[a.kind].half.z - .05f);
      for (Spot &s : spots) {
        const vec3 e = a.p - s.at;
        const float x = dot(e, a.dir);
        if (len(flat(e)) > 14 || fabsf(dot(e, vec3{-a.dir.z, 0, a.dir.x})) > 5 || fabsf(e.y) > 3) continue;
        float &was = s.side.emplace(a.gen, x).first->second;
        if (was < 0 && x >= 0) s.passed++, s.late += f > n / 2;
        was = x;
      }
    }
    for (size_t i = 0; i < trams.t.size(); i++) {
      touch("a tram", trams.t[i].p, trams.t[i].f, TRAM_L - .05f, TRAM_W - .02f);
      way[(int)i] += trams.t[i].v / 60;
    }
    worst = std::max(worst, now_);
  }
  for (Spot &s : spots) {
    printf("%s: %d passed in %.0f s, %d of them in the second half\n", s.what, s.passed, seconds, s.late);
    if (!empty && s.what[4] != 'b') check(s.passed > seconds / 40 && s.late > 0, fmt("cars get past the %s", s.what));
  }
  float least = 1e9f;
  for (auto &w : way) least = std::min(least, w.second);
  if (!way.empty()) printf("the tram that got least far: %.0f m\n", least);
  if (!way.empty() && !empty) check(least > seconds, "no tram is held up by what stands beside the track");
  check(empty || !TrafficTest::things().empty(), "drivers know of the things");
  check(!hits, fmt("no car or tram drives into anything (%d ticks, %d at once)", hits, worst));
  snd.stop();
  W.shut();
}
// ---- the editor, with the keys of a player --------------------------------------
struct EditTest {
  GLuint fb = 0;
  std::string shots;  // a folder for pictures, for somebody who wants to see it: LOOK=folder
  View v;
  std::string dir;
  int since = 0;  // ticks after the last picture
  bool often = false;  // even so at every key: the scene checks what changes only when a picture is drawn
  void frames(int n) {
    for (int i = 0; i < n; i++) {
      v = game.advance(1 / 60.f);
      // Usually at every key, for that is one call or two. With --draw-every the ticks of all calls count, or each key would cost seconds.
      if (drawEvery == 30 || often ? i % 20 == 0 : ++since >= drawEvery) game.draw(v, 1 / 60.f, fb, PW, PH, drawSize), since = 0;
    }
  }
  void tap(Key k) {
    gSeat->in.hit[k] = gSeat->in.down[k] = true;
    frames(1);
    gSeat->in.down[k] = false;
    frames(1);
  }
  void hold(Key k, int n) {
    gSeat->in.hit[k] = gSeat->in.down[k] = true;
    frames(n);
    gSeat->in.down[k] = false;
  }
  void swap() {
    game.swap = true;
    frames(2);
  }
  static bool stroke(int code, const char *text = nullptr, bool down = true) {  // a key that the game itself does not know: see Editor::event
    DeskEvent e;
    e.kind = down ? DeskEvent::KEY_DOWN : DeskEvent::KEY_UP, e.code = code, e.text = text;
    return editor.event(e);
  }
  // Another tool by its key, whichever that is in this city.
  void tool(int t) {
    static const int CODE[] = {26, 28, 25, 27};  // 7 8 9 -
    const int i = Editor::place(t);
    check(i < Editor::tools() && Editor::toolAt(i) == t, "the tool is on the rail");
    if (i < 6) return tap((Key)(K_1 + i));
    check(stroke(CODE[i - 6]), "its key is for the editor");
    frames(1);
  }
  // Puts the eye where it sees p from the side, and the cross on it.
  void aim(vec3 p, vec3 from = {-7, 5, 0}) {
    editor.eye = p + from;
    const vec3 d = norm(p - editor.eye);
    editor.yaw = atan2f(d.z, d.x);
    editor.pitch = -asinf(d.y);
    frames(2);
  }
  void look(const char *name) {
    if (shots.empty()) return;
    frames(30);
    photo(name);
  }
  void photo(const char *name) {
    game.draw(v, 1 / 60.f, fb, PW, PH, 1);
    photoAsIs(name);
  }
  void photoAsIs(const char *name) {
    std::vector<uint8_t> px((size_t)PW * PH * 4), row(PW * 3);
    if (shots.empty()) return;  // drawn all the same: that has to work too
    glBindFramebuffer(GL_FRAMEBUFFER, fb);
    glReadPixels(0, 0, PW, PH, GL_RGBA, GL_UNSIGNED_BYTE, px.data());
    FILE *f = fopen((shots + "/" + name + ".ppm").c_str(), "wb");
    if (!f) return check(false, "the picture can be written");
    fprintf(f, "P6 %d %d 255\n", PW, PH);
    for (int y = PH; y-- > 0;) {
      for (int x = 0; x < PW; x++)
        for (int c = 0; c < 3; c++) row[(size_t)(x * 3 + c)] = px[(size_t)((y * PW + x) * 4 + c)];
      fwrite(row.data(), 1, row.size(), f);
    }
    fclose(f);
  }
};
static std::string testFolder() {
#ifdef _WIN32
  std::string d = std::string(getenv("TEMP")) + "/gridlock-test-" + std::to_string(disk::self());
  for (char &c : d)
    if (c == '\\') c = '/';
  disk::folder(d);
  return d;
#else
  char t[] = "/tmp/gridlock-test-XXXXXX";
  return mkdtemp(t) ? t : "";
#endif
}
// What the panels say about the thing in his hand, and whether the keys that they name do what they say.
static void testPanels(EditTest &T, vec3 spot) {
  static const std::pair<const char *, Key> KEYS_[] = {{"U", K_TRE}, {"O", K_IMP}, {"K", K_HEEL}, {"I", K_HARD}, {"N", K_INDY},
                                                       {"M", K_METHOD}, {"G", K_BOARD}, {"H", K_HORN}, {"J", K_KICK}, {"L", K_SHOVE}};
  auto key = [&](const char *k) {
    for (const auto &q : KEYS_)
      if (!strcmp(q.first, k)) return q.second;
    check(false, std::string("a key called ") + k);
    return K_IMP;
  };
  auto value = [&](int which) {
    for (const PanelRow &q : editor.panel().row)
      if (q.which == which) return q.value;
    return std::string();
  };
  auto apart = [&](const std::string &what) {
    const auto &l = editor.panels.labels;
    for (size_t i = 0; i < l.size(); i++) {
      for (size_t j = 0; j < i; j++) check(!l[i].b.meets(l[j].b), what + ": two sizes lie on each other");
      for (const auto &b : editor.panels.taken) check(!l[i].b.meets(b), what + ": a size lies below a panel");
    }
    for (size_t i = 0; i < editor.panels.taken.size(); i++)
      for (size_t j = 0; j < i; j++) check(!editor.panels.taken[i].meets(editor.panels.taken[j]), what + ": two panels lie on each other");
  };
  check(editor.panel().title.empty() && editor.panels.labels.empty(), "with an empty hand there is no inspector, and no sizes");
  int rows = 0;
  for (int g : {(int)Editor::SKATE, (int)Editor::PROP, (int)Editor::FIND}) {
    T.tap((Key)(K_1 + g));
    const int n = g == Editor::PROP ? 3 : (int)Editor::shelf(g).size();
    for (int i = 0; i < n; i++) {
      if (editor.chosen().kind == ED_JUMP || editor.chosen().kind == ED_KINDS) break;
      const Panel p = editor.panel();
      check(editor.full && p.title == editor.chosenName(), "the inspector is about " + editor.chosenName());
      check(!p.strip.empty() && p.strip.size() <= 4, "the strip has four keys at most");
      for (const PanelRow &q : p.row) {
        if (q.which < 0) continue;
        rows++;
        const std::string was = value(q.which);
        T.tap(key(q.more));
        const std::string up = value(q.which);
        T.tap(key(q.less));
        check(up != was || value(q.which) != was, p.title + ": the keys for " + q.name + " change it");
        check(editor.lit == q.which, p.title + ": and it lights up");
      }
      apart(p.title);
      T.tap(K_CAM);
    }
  }
  check(rows > 40, fmt("%d values in all", rows));
  for (int i = 0; i < PC_N; i++) editor.size[i] = PIECES[i].size;
  for (int k : {(int)PC_KICKER, (int)PC_QUARTER, (int)PC_WALL}) {  // once round it
    T.tap(K_AIM);
    editor.group = Editor::SKATE, editor.ware[Editor::SKATE] = k, editor.take();
    size_t least = 9;
    for (int i = 0; i < 24; i++) {
      T.aim(spot, turned(vec3{-7, 5, 0}, i * TAU / 24));
      game.draw(T.v, 1 / 60.f, T.fb, PW, PH, 1);
      apart(fmt("%s from %d", PIECES[k].name, i));
      least = std::min(least, editor.panels.labels.size());
    }
    check(least >= 3, fmt("%s: at least %d sizes can be read", PIECES[k].name, (int)least));
  }
  auto ask = [&](const char *text) {
    DeskEvent e;
    e.kind = DeskEvent::KEY_DOWN, e.code = 1, e.text = text;
    return editor.event(e);
  };
  check(!editor.help && ask("?") && editor.help, "? shows all keys");
  T.frames(1);
  T.look("all-keys");
  check(ask("?") && !editor.help && !ask("x"), "and hides them, and other letters are left alone");
  T.tap(K_AIM);
  std::fill(editor.ware, editor.ware + Editor::TOOLS, 0);
  editor.group = Editor::SKATE;
  T.aim(spot);
}
// ---- the catalogue, which is open while TAB is held ----
static bool tabKey(bool down, bool again = false) {
  DeskEvent e;
  e.kind = down ? DeskEvent::KEY_DOWN : DeskEvent::KEY_UP, e.code = 48, e.again = again;
  return editor.event(e);
}
// Clicks on this, and rolls until it can be seen.
static bool clickOn(EditTest &T, int id) {
  Tray &t = editor.tray;
  auto draw = [&] { game.draw(T.v, 1 / 60.f, T.fb, PW, PH, 1); };
  for (int i = 0; i < 60; i++) {
    draw();
    for (const Spots::Spot &s : t.spots.all)
      if (s.id == id && s.h > 20) {
        t.point((s.x + s.w * .5f) / t.size.x, (s.y + s.h * .5f) / t.size.y);
        t.press();
        T.frames(2);
        return true;
      }
    if (id < Tray::GOODS || (i && t.roll.at >= t.roll.most)) break;
    t.wheel = -5;
  }
  return false;
}
// Every entry of the tool in use. Those that cannot be had now say so and leave his hand as it was.
static int testGoods(EditTest &T) {
  const int n = (int)editor.goods().size();
  int had = 0;
  std::set<std::string> names;
  for (const Goods &g : editor.goods()) names.insert(g.name);
  check(editor.group == Editor::JOBS || (int)names.size() == n, "no two of them have the same name");
  check(n == (int)Editor::shelf(editor.group).size(), "the catalogue has all of the tool");
  for (int i = 0; i < n; i++) {
    const Goods g = editor.goods()[(size_t)i];
    const Edit was = editor.hand;
    const std::string at = fmt("%s, %s: ", Editor::rail()[(size_t)Editor::place(editor.group)].name, g.name.c_str());
    editor.tray.roll.at = 0, editor.sayNo = false;
    if (!clickOn(T, Tray::GOODS + i)) check(false, at + "it can be found and clicked");
    if (editor.denied) continue;  // the last jump, without one
    if (g.off || editor.sayNo)
      check(editor.hand == was, at + "it cannot be had, and nothing changes");
    else
      check(editor.goods()[(size_t)i].on, at + "a click takes it"), had++;
  }
  return had;
}
static void testCatalogue(EditTest &T) {
  T.tap(K_1);
  const vec3 eye = editor.eye;
  const float yaw = editor.yaw, pitch = editor.pitch;
  const Edit had = editor.hand;
  check(tabKey(true) && editor.tray.open && editor.full && editor.hand.what == had.what, "TAB opens the catalogue, and he keeps what he has");
  gSeat->in.mx = 300, gSeat->in.my = 80, gSeat->in.down[K_UP] = gSeat->in.down[K_FIRE] = gSeat->in.hit[K_FIRE] = true;
  const size_t things = gLevel.list.size();
  T.frames(5);
  gSeat->in.down[K_UP] = gSeat->in.down[K_FIRE] = false;
  check(editor.yaw == yaw && editor.pitch == pitch && len(editor.eye - eye) == 0, "the picture stands still meanwhile");
  check(gLevel.list.size() == things && editor.full, "and nothing is put down");
  check(tabKey(true, true) && editor.tray.open, "holding it changes nothing");
  T.photo("tab-skate");
  check(testGoods(T) == PC_N + RS_N + SHAPE_LOOK_N + FRONT_N + ABOVE_N + WallTool::dresses(), "every piece, shape, material, front and wall can be taken");
  check(clickOn(T, Tray::TOOL + Editor::PROP) && editor.group == Editor::PROP && editor.tray.open, "a click on the rail takes another tool");
  T.frames(1), game.draw(T.v, 1 / 60.f, T.fb, PW, PH, 1);
  T.photo("tab-props");
  testGoods(T);
  check(clickOn(T, Tray::TOOL + Editor::FIND), "the next tool");
  testGoods(T);
  check(clickOn(T, Tray::TOOL + Editor::JOBS), "and the next");
  game.draw(T.v, 1 / 60.f, T.fb, PW, PH, 1);
  T.photo("tab-jobs");
  check(editor.tray.roll.most > 0, "the jobs have to be rolled");
  testGoods(T);
  const std::vector<EditorPanels::Box> &b = editor.panels.taken;
  for (size_t i = 0; i < b.size(); i++)
    for (size_t j = 0; j < i; j++) check(!b[i].meets(b[j]), "with the catalogue open no panel lies on another one");
  check(editor.panel().strip.size() <= 4, "the strip has four keys at most");
  check(clickOn(T, Tray::KEYS) && editor.help && clickOn(T, Tray::KEYS) && !editor.help, "all keys can be clicked");
  check(clickOn(T, Tray::SELECT) && !editor.full, "and Select empties his hand");
  tabKey(false);
  check(!editor.tray.open, "letting go of TAB closes it");
  tabKey(true), editor.calm();
  check(!editor.tray.open, "so does losing the window");
  editor.sheet.open = true;
  check(!tabKey(true) && !editor.tray.open, "with a sheet open TAB is not for the catalogue");
  editor.sheet.open = false;
  std::fill(editor.ware, editor.ware + Editor::TOOLS, 0);
  T.tap(K_1), T.tap(K_AIM);
  editor.yaw = yaw, editor.pitch = pitch, editor.eye = eye;
  T.frames(2);
}
// The scene: another hour, a clear sky and empty streets, in the picture of the editor and nowhere else. map: on a map of somebody's own.
static void testScene(EditTest &T, bool map) {
  Setting &s = editor.scene;
  auto digit = [](int code) {
    DeskEvent e;
    e.kind = DeskEvent::KEY_DOWN, e.code = code;
    return editor.event(e);
  };
  static const int CODE[] = {26, 28, 25, 27};  // 7 8 9 -
  auto itsKey = [&] {  // the last one on the rail; 1 to 6 are keys of the game, the others are not
    const int i = Editor::place(Editor::SCENE);
    i < 6 ? T.tap((Key)(K_1 + i)) : (void)digit(CODE[i - 6]);
  };
  auto light = [&] {  // how bright the picture is, and what stands in it
    game.draw(T.v, 1 / 60.f, T.fb, PW, PH, 1);
    std::vector<uint8_t> px((size_t)PW * PH * 4);
    glBindFramebuffer(GL_FRAMEBUFFER, T.fb);
    glReadPixels(0, 0, PW, PH, GL_RGBA, GL_UNSIGNED_BYTE, px.data());
    double sum = 0;
    for (size_t i = 0; i < px.size(); i++) sum += i % 4 < 3 ? px[i] : 0;
    return sum / (PW * PH * 3);
  };
  const Env sky = gEnv;
  const int before = editor.last;
  for (int i = Editor::tools(); i < 10; i++) check(!digit(CODE[i - 6]), "a key without a tool does nothing");
  itsKey();
  check(editor.group == Editor::SCENE && !editor.full && !editor.mapping() && !editor.under.on, "the last tool is the scene");
  check(editor.last == before && !s.any(), "at first it is as in the game");
  gEnv.hour = 23.5f, gEnv.rain = gEnv.wet = gEnv.fog = 1;
  T.frames(2);
  const double dark = light();
  T.photo(map ? "scene-map-night" : "scene-night");
  T.tap(K_CAM);
  check(s.still && s.hour == Setting::entry(Setting::NOON).hour, "C goes to the next hour of the list");
  T.tap(K_BOARD);
  check(s.clear, "G clears the sky");
  const double day = light();
  T.photo(map ? "scene-map-day" : "scene-day");
  check(day > dark * 1.5, fmt("and it is brighter (%.1f, %.1f)", dark, day));
  check(gEnv.hour > 23.4f && gEnv.rain > .9f, "the clock and the weather of the game are what they were");
  const float h = gEnv.hour;
  T.frames(120);
  check(gEnv.hour != h && s.now() == 13, "that clock goes on, and his stands still");
  T.tap(K_SHOVE);
  check(s.hour == 13.25f, "L is a quarter of an hour later");
  T.tap(K_KICK), T.tap(K_KICK);
  check(s.hour == 12.75f, "J is earlier");
  T.hold(K_SHOVE, 60);
  check(s.hour > 14, "held, it goes on");
  s.hold(23.75f), s.turn(1);
  check(s.hour == 0, "midnight comes after a quarter to twelve"), s.turn(-1);
  check(s.hour == 23.75f, "and before it");
  check(Setting::clock(0) == "12:00 AM" && Setting::clock(13.25f) == "1:15 PM" && Setting::clock(23.999f) == "12:00 AM", "the time can be read");
  T.tap(K_OLLIE);
  check(!s.still, "SPACE lets the clock run"), T.tap(K_OLLIE);
  check(s.still && fabsf(s.hour - gEnv.hour) < .1f, "and stops it where it is");
  // Streets without anybody. They are all still there.
  T.tap(K_IMP), T.tap(K_HARD), T.tap(K_METHOD);
  check(s.gone[Setting::TRAFFIC] && s.gone[Setting::PEOPLE] && s.gone[Setting::SMALL], "a key each for traffic, people and small things");
  Snap &q = game.shown;
  const auto car = q.veh_[0];
  const auto man = q.npc[0];
  const vec3 there = T.v.eye + norm(T.v.at - T.v.eye) * 9.f;
  q.veh_[0] = VehS(), q.veh_[0].kind = VK_COMPACT, q.veh_[0].p = there, q.veh_[0].driver = -1;
  q.npc[0] = NpcS(), q.npc[0].id = 1, q.npc[0].look = 0, q.npc[0].p = there;
  auto drawn = [&] {
    Mesh m;
    MB b(&m);
    R.insts.clear();
    drawCrowd(b, q, T.v, !s.gone[Setting::PEOPLE], false);
    return m.v.size() + R.insts.size();
  };
  const size_t none = drawn();
  const double empty = light();
  T.tap(K_HEEL), T.tap(K_TRE);
  check(!s.gone[Setting::TRAFFIC] && !s.gone[Setting::PEOPLE], "the same keys show them again");
  q.veh_[0] = VehS(), q.veh_[0].kind = VK_COMPACT, q.veh_[0].p = there, q.veh_[0].driver = -1;
  q.npc[0] = NpcS(), q.npc[0].id = 1, q.npc[0].look = 0, q.npc[0].p = there;
  check(!none && drawn() > 0, "somebody on foot is drawn only when he is to be seen");
  check(fabs(light() - empty) > .02, "and so is a car");
  q.veh_[0] = car, q.npc[0] = man;
  // With the mouse.
  tabKey(true);
  s = Setting();
  for (int i = 0; i < Setting::ENTRIES; i++) {
    const bool on = s.on(i);
    check(clickOn(T, Tray::GOODS + i), std::string("a click on ") + Setting::entry(i).name);
    check(i <= Setting::CLOCK ? s.on(i) : s.on(i) != on, "does what it says");
  }
  T.photo(map ? "scene-map-tab" : "scene-tab");
  tabKey(false);
  check(s.any() && !s.about().empty(), "a snapshot tells what is not as in the game");
  T.tap(K_1);
  check(editor.group == Editor::SKATE && s.any(), "with another tool it stays like that");
  T.swap();
  check(game.mode == Game::PLAY && !game.builds(), "he plays");
  T.swap();
  itsKey();
  T.tap(K_FIRE), T.tap(K_ENTER);
  check(!editor.full && editor.group == Editor::SCENE, "a click takes nothing");
  T.tap(K_X);
  check(!s.any() && s.about().empty(), "X: all as in the game");
  T.tap(K_AIM);
  check(editor.group == editor.last && !editor.full, "the right button leads back");
  gEnv = sky;
}
// What he has clicked stays where it is until he presses SPACE. e is selected.
static void testPinned(EditTest &T, const Edit e) {
  auto arrow = [&](int code, int n = 1) {
    DeskEvent q;
    q.code = code;
    for (int i = 0; i < n; i++) {
      q.kind = DeskEvent::KEY_DOWN;
      check(editor.event(q), "the arrows are for what is selected");
      T.frames(1);
      q.kind = DeskEvent::KEY_UP;
      editor.event(q);
      T.frames(1);
    }
  };
  const vec3 eye = editor.eye;
  const float yaw = editor.yaw;
  check(editor.pinned && editor.hand == e, "it is as it was");
  check(!editor.panel().title.empty() && editor.panel().strip.size() <= 4, "the inspector is there");
  gSeat->in.mx = 300, T.frames(1);
  check(editor.yaw != yaw && editor.hand == e, "the mouse turns the picture, but does not move it");
  editor.yaw = 0;  // so ahead is x, and to the right is z
  arrow(126);
  const vec3 by = editor.hand.p - e.p;
  check(len(flat(by) - vec3{.1f, 0, 0}) < .003f && fabsf(by.y) < .1f, fmt("up moves it away from him, along the ground (%.3f %.3f %.3f)", by.x, by.y, by.z));
  arrow(125), arrow(124);
  check(len(editor.hand.p - e.p - vec3{0, 0, .1f}) < .003f, "down and right too");
  gSeat->in.down[K_MANUAL] = true;
  arrow(123);
  gSeat->in.down[K_MANUAL] = false;
  check(len(editor.hand.p - e.p - vec3{0, 0, -.9f}) < .003f, "SHIFT makes the steps larger");
  check(len(editor.eye - eye) < .001f, "and the camera stays where it is");
  T.tap(K_V);
  arrow(124);
  auto line = [](float v) { return fabsf(v * 2 - roundf(v * 2)) < .001f; };
  check(editor.grid && line(editor.hand.p.x) && line(editor.hand.p.z), "with half metres it stands on the lines");
  const vec3 on = editor.hand.p;
  arrow(124);
  check(len(flat(editor.hand.p - on) - vec3{0, 0, .5f}) < .003f, "and goes from one to the next");
  T.tap(K_V);
  const Edit had = editor.hand;
  T.tap(K_IMP), T.tap(K_SHOVE), T.tap(K_HORN);
  check(editor.hand.size.x > had.size.x && editor.hand.yaw != had.yaw && len(editor.hand.p - had.p - vec3{0, .1f, 0}) < .003f,
        "the other keys change it where it is");
  T.look("3-selected");
  const Edit now = editor.hand;
  T.tap(K_FIRE);
  check(!editor.full && gLevel.find(e.id) && len(gLevel.find(e.id)->p - now.p) < .003f && gLevel.find(e.id)->size.x == now.size.x, "a click keeps all that");
  T.tap(K_T);
  check(*gLevel.find(e.id) == e, "as one step to undo");
  DeskEvent q;
  q.kind = DeskEvent::KEY_DOWN, q.code = 126;
  check(!editor.event(q), "with an empty hand the arrows fly again");
  Edit high = e;  // one that stands in the air stays as high as it is
  high.p.y += 2;
  check(workshop.set(high), "it can stand in the air");
  T.frames(2);
  for (int i = 0; i < 2000 && W.ground(high.p.x, high.p.z, high.p.y - .1f).y > e.p.y + .05f; i++)  // a worker builds the tile, and until then the old one stands there
    T.frames(1), std::this_thread::sleep_for(std::chrono::milliseconds(1));
  T.aim(high.p + vec3{0, .1f, 0});
  T.tap(K_FIRE);
  check(editor.pinned && fabsf(editor.lift - 2) < .1f && len(editor.hand.p - high.p) < .003f, fmt("it is not pulled down to the ground (%.2f)", editor.lift));
  T.tap(K_X);
  check(!editor.full && !gLevel.find(e.id), "X takes away what is selected");
  T.tap(K_T), T.tap(K_T);
  check(gLevel.find(e.id) && *gLevel.find(e.id) == e, "and all of it is as before");
}
static int shelf_() { return editor.hand.kind == ED_PICK ? editor.hand.what : -1; }
static vec3 elsewhere(vec3 p, float r0, float r1, bool road, const std::vector<vec3> &apart = {});
static void testEditor(int seed) {
  EditTest T;
  T.often = true;
  if (const char *l = getenv("LOOK")) T.shots = l;
  T.dir = testFolder();
  check(!T.dir.empty(), "a temporary folder can be made");
  // The level is a file, as when somebody opens it.
  Level first;
  first.id = 0x51ed, first.name = "TEST SPOT", isHere(first);
  check(LevelFiles::folder().empty() && LevelFiles::create("no", 0).empty(), "a test cannot write into the folder of a player");
  const std::string path = T.dir + "/levels/spot.txt";
  std::string why;
  check(LevelFiles::write(path, first.text()) && levelFiles.open(path, why), "the level can be opened: " + why);
  if (!openGL(T.fb)) return check(false, "there is a picture");
  srand((unsigned)seed);
  R.budget = 1e9f;
  saves.open(T.dir);
  game.init();
  front.leave();
  game.mode = Game::PLAY;
  gSeat->in = Input();
  T.frames(30);
  check(!Editor::no(), "he may build here");
  check(!Editor::offered() && !hud.build, "but as long as he only plays, nothing about building is shown");
  const long cash = gSeat->hero.cash;

  T.swap();
  check(game.mode == Game::EDIT && editor.used, "Y begins to build");
  const vec3 body = gSeat->hero.p;
  vec3 spot = homePoint() + vec3{4, 0, 3};
  spot.y = W.ground(spot.x, spot.z, spot.y + 1).y;
  T.aim(spot);
  check(editor.hit && len(editor.at - spot) < .4f, fmt("the cross points to the ground (%.2f away)", len(editor.at - spot)));
  T.look("1-empty");
  testPanels(T, spot);
  testCatalogue(T);
  testScene(T, false);
  T.aim(spot);
  T.tap(K_1), T.tap(K_AIM);
  check(!editor.full && gLevel.list.empty(), "and nothing has been put down meanwhile");
  T.tap(K_1);
  check(editor.full && editor.hand.kind == ED_PIECE && editor.hand.what == PC_KICKER, "1 takes a launch ramp");
  const float w0 = editor.hand.size.x, y0 = editor.hand.yaw;
  T.tap(K_IMP), T.tap(K_IMP);
  check(fabsf(editor.hand.size.x - w0 - .2f) < .002f, "O makes it longer");
  T.hold(K_IMP, 600);
  check(fabsf(editor.hand.size.x - PIECES[PC_KICKER].hi.x) < .002f, "but not longer than it may be");
  T.hold(K_TRE, 600);
  check(fabsf(editor.hand.size.x - PIECES[PC_KICKER].lo.x) < .002f, "or shorter");
  T.hold(K_IMP, 90);
  editor.wheel = 1;
  T.frames(1);
  check(fabsf(editor.hand.yaw - y0 - PI / 12) < .002f, "the wheel turns it");
  T.look("2-in-hand");
  T.tap(K_FIRE);
  check(gLevel.list.size() == 1 && editor.full && !editor.hand.id, "a click puts it down, and he has another one");
  T.tap(K_FIRE);
  check(editor.worry & WO_OTHER, "a second one in the same place is a warning");
  T.tap(K_T);
  check(gLevel.list.size() == 1 && !editor.full, "T takes the second one back");
  T.tap(K_X), T.frames(60);
  check(gLevel.list.empty(), "X takes the first one away");
  T.tap(K_T), T.frames(60);
  check(gLevel.list.size() == 1 && workshop.dirty, "and T brings it back");
  T.look("3-put-down");

  // It is moved, and is not in its own way.
  const Edit ramp = gLevel.list[0];
  T.aim(ramp.p + vec3{0, .1f, 0});
  check(editor.under.on && editor.under.e.id == ramp.id, "the cross finds it");
  T.tap(K_FIRE);
  check(editor.full && editor.hand.id == ramp.id, "a click selects it");
  testPinned(T, ramp);
  T.aim(ramp.p + vec3{0, .1f, 0});
  T.tap(K_FIRE), T.tap(K_OLLIE);
  check(editor.full && !editor.pinned, "SPACE lets it follow the cross");
  T.frames(2);
  check(fabsf(editor.at.y - ramp.p.y) < .1f, fmt("where it stands counts as ground, not its top (%.2f)", editor.at.y - ramp.p.y));
  T.aim(ramp.p + vec3{0, 0, 3});
  T.tap(K_FIRE);
  check(gLevel.list.size() == 1 && gLevel.list[0].id == ramp.id && len(gLevel.list[0].p - ramp.p) > 2 && !editor.full, "and another puts it elsewhere");

  // Something of the city is hidden, brought back, and moved.
  Edit city;
  float near_ = 140;
  for (auto &t : W.tile)
    if (t->state == Tile::LIVE && t->kind != TK_EDIT)
      for (int i = t->prop0; i < t->prop0 + t->nprop; i++)
        if (const Prop &q = W.props[i]; !q.broken && *PROP_KEY[q.kind] && q.kind != PR_CONE && len(q.p - spot) < near_)
          near_ = len(q.p - spot), city.what = q.kind, city.p = q.p, city.yaw = q.yaw;
  check(near_ < 140, "there is street furniture");
  auto stands = [&](vec3 p) {
    for (auto &t : W.tile)
      if (t->state == Tile::LIVE)
        for (int i = t->prop0; i < t->prop0 + t->nprop; i++)
          if (W.props[i].kind == city.what && !W.props[i].broken && len(W.props[i].p - p) < .05f) return true;
    return false;
  };
  const vec3 mid = city.p + vec3{0, PROPS[city.what].h * .6f, 0};
  vec3 from{0, 3, 0};
  for (int i = 0; i < 16; i++)
    if (const vec3 o{cosf(i * TAU / 16) * 3, 2, sinf(i * TAU / 16) * 3}; W.clear(mid + o, mid + norm(o) * .8f)) from = o;
  T.aim(mid, from);
  check(editor.under.on && editor.under.city && editor.under.e.what == city.what, "the cross finds a thing of the city");
  T.tap(K_X);
  T.aim(mid, from);
  W.stream(editor.eye, {0, 0, 0}, true);
  check(gLevel.list.size() == 2 && !stands(city.p), "X hides it");
  T.frames(2);
  check(editor.under.on && editor.under.hidden && !Editor::lost(), "the place where it was can still be found");
  T.look("4-hidden");
  T.tap(K_X);
  W.stream(editor.eye, {0, 0, 0}, true);
  check(gLevel.list.size() == 1 && stands(city.p), "and X brings it back");
  T.frames(2);
  T.tap(K_FIRE);
  check(editor.full && editor.city && editor.pinned, "it can be selected");
  T.tap(K_FIRE);
  check(!editor.full && gLevel.list.size() == 1, "and left alone, which changes nothing");
  T.aim(mid, from);
  T.tap(K_FIRE), T.tap(K_OLLIE);
  T.aim(spot + vec3{-3, 0, -2});
  const vec3 to = editor.hand.p;
  T.tap(K_FIRE);
  W.stream(city.p, {0, 0, 0}, true);
  check(gLevel.list.size() == 3 && !stands(city.p) && stands(Level::neat(to)), "and put somewhere else");
  T.tap(K_T);
  W.stream(city.p, {0, 0, 0}, true);
  check(gLevel.list.size() == 1 && stands(city.p) && !stands(Level::neat(to)), "which is one step to undo");
  T.tap(K_RESET);
  Edit none;  // a file from a version of the game that had something there
  none.kind = ED_HIDE, none.what = PR_BENCH, none.p = Level::neat(spot + vec3{0, 9, 0});
  workshop.set(none);
  W.stream(editor.eye, {0, 0, 0}, true);
  check(Editor::lost() == 1, "what is hidden in vain is counted");
  T.tap(K_T);

  // Things to find: from the shelf, and those of the city.
  const size_t had = gLevel.list.size();
  T.aim(spot + vec3{1, 0, 5});
  T.tap(K_3);
  check(editor.hand.kind == ED_TAPE, "3 takes a tape");
  T.tap(K_FIRE);
  check(gLevel.list.size() == had + 1 && finds.tapes(true) == 1 && finds.tapes(false) == TAPES.n(), "which is one of the level");
  T.tap(K_X);
  check(!editor.full && finds.tapes(true) == 1, "X puts away the next one, which he has in his hand");
  T.aim(gLevel.list.back().p + vec3{0, .8f, 0});
  check(editor.under.on && !editor.under.city && editor.under.e.kind == ED_TAPE, "and can be found again by the cross");
  T.tap(K_X);
  check(!finds.tapes(true), "and taken away");
  while (shelf_() != PU_CASH) T.tap(K_CAM);
  T.aim(spot + vec3{1, 0, 5});
  T.tap(K_IMP), T.tap(K_HARD), T.tap(K_METHOD);
  check(editor.hand.price == 10 && editor.hand.back == 130 && editor.hand.sum == 110, "price, time and sum can be changed");
  T.look("8-cash");
  T.tap(K_FIRE);
  check(finds.pick.back().id >= Finds::OWN && finds.pick.back().sum == 110 && finds.pick.back().away == 130, "they are in the list of pickups");
  T.tap(K_T);
  const vec3 reel = onLand(TAPES[0]);
  W.stream(reel, {0, 0, 0}, true);
  T.aim(onLand(TAPES[0]) + vec3{0, .8f, 0}, {0, 4, .5f});
  check(editor.under.on && editor.under.city && editor.under.no == 0 && editor.under.e.kind == ED_TAPE, "the cross finds a tape of the city");
  T.look("9-tape");
  T.tap(K_X);
  check(finds.tapes(false) == TAPES.n() - 1, "it can be hidden");
  T.frames(2);
  check(editor.under.hidden, "its place can be found");
  T.tap(K_X);
  check(finds.tapes(false) == TAPES.n() && gLevel.list.size() == had, "and it comes back");
  W.stream(spot, {0, 0, 0}, true);

  // Rules.
  for (int i = 0; i < (int)gMap.lane.size(); i++) {
    const Lane &l = gMap.lane[(size_t)i];
    if (l.link || l.len < 60) continue;
    Edit e;
    e.what = PC_BLOCK, e.size = {1, 1, 1}, e.p = gMap.at(i, l.len * .5f);
    check(worries(e) & WO_ROAD, "a box on a lane is on the road");
    e.size = {1, 1, 16}, e.yaw = atan2f((gMap.at(i, l.len * .5f + 1) - e.p).z, (gMap.at(i, l.len * .5f + 1) - e.p).x);
    if (l.left < 0 && l.right < 0) check(worries(e) & WO_BLOCKS, "a wall across the only lane blocks the street");
    if (i > 300) break;
  }
  if (melbourne()) {
    const TramRun &r = tramLines()[0].run[0];
    Edit e;
    e.what = PC_BLOCK, e.size = {1, 1, 1}, e.p = r.p[r.p.size() / 2];
    check(!workshop.set(e) && workshop.why, "nothing is put on tram tracks");
  }

  // Jobs: their marks, the sheet and the warnings.
  const std::string plainText_ = gLevel.text();
  const size_t steps = workshop.done.size();
  auto key = [&](int code, const char *text, bool again = false) {
    DeskEvent e;
    e.kind = DeskEvent::KEY_DOWN, e.code = code, e.text = text, e.again = again;
    return editor.sheet.event(e);
  };
  auto person = [] { return melbourne() ? missions.post[1] : DEF[1].at; };
  const vec3 stood = person();
  W.stream(stood, {0, 0, 0}, true);
  vec3 side{0, 4, 0};
  for (int i = 0; i < 16; i++)
    if (const vec3 o{cosf(i * TAU / 16) * 4, 1.5f, sinf(i * TAU / 16) * 4}; W.clear(stood + vec3{0, .8f, 0} + o, stood + vec3{0, .8f, 0} + norm(o) * .8f)) side = o;
  T.aim(stood + vec3{0, .4f, 0}, side);
  T.tap(K_4), T.tap(K_AIM);
  T.frames(2);
  check(!editor.full && editor.under.on && editor.under.e.kind == ED_GIVER && editor.under.e.what % JobKeys::MEL == 1, "4 shows who gives a job");
  T.look("job-mark");
  T.tap(K_X);
  check(gLevel.text() == plainText_, "X does not take away what a job needs");
  T.tap(K_ENTER);
  check(editor.sheet.open && editor.sheet.m % JobKeys::MEL == 1, "F opens the sheet");
  check(key(3, "f", true) && editor.sheet.name == JobSheet::cityName(editor.sheet.m), "the F that opened it writes nothing");
  for (int i = 0; i < 40; i++) key(51, "");
  for (const char *c : {"s", "o", "u", "p"}) key(1, c);
  T.look("job-sheet");
  T.tap(K_DOWN), T.tap(K_DOWN);
  check(editor.sheet.row == 2 && !key(125, ""), "the arrows choose a line");
  for (int i = 0; i < 9; i++) key(51, "");
  for (const char *c : {"4", "x", "5", "0"}) key(1, c);
  T.tap(K_OK);
  const Edit *sheet = JobMarks::edit(ED_JOB, editor.sheet.m);
  check(!editor.sheet.open && sheet && sheet->text == "SOUP" && sheet->pay == 450 && sheet->needs < 0 && !sheet->closed, "ENTER keeps what is written");
  T.frames(3);
  check(std::string(missions.nameOf(1)) == "SOUP", "and the job has another name");
  T.tap(K_ENTER);
  key(1, "x");
  T.tap(K_PAUSE);
  check(!editor.sheet.open && game.mode == Game::EDIT && std::string(missions.nameOf(1)) == "SOUP", "ESC leaves it as it was, and stays in the editor");
  T.tap(K_FIRE);
  check(editor.full && editor.hand.kind == ED_GIVER && !editor.hand.id && !editor.city, "a click selects the mark");
  T.tap(K_OLLIE);
  Edit where;
  T.aim(onLand(stood) + vec3{1.5f, 0, .5f}, side + vec3{0, 3, 0});
  where = editor.hand;
  T.tap(K_FIRE);
  T.frames(2);
  check(!editor.full && JobMarks::edit(ED_GIVER, where.what) && len(flat(person() - where.p)) < .01f && len(person() - stood) > .5f,
        "and another puts it elsewhere");
  T.tap(K_4);
  while (editor.hand.what != where.what) T.hold(K_MANUAL, 1), gSeat->in.down[K_MANUAL] = true, T.tap(K_CAM), gSeat->in.down[K_MANUAL] = false;
  check(editor.hand.id == JobMarks::edit(ED_GIVER, where.what)->id, "from the shelf it is the same one again");
  T.tap(K_AIM);
  check(editor.troubles.empty(), "nothing is spoilt by that" + (editor.troubles.empty() ? "" : ": " + editor.troubles[0].why));
  Edit wall;
  wall.what = PC_WALL, wall.size = {4, 2, .5f}, wall.p = person() - vec3{0, .5f, 0};
  check(workshop.set(wall), "a wall can be built where he stands");
  T.frames(2);
  check(!editor.troubles.empty() && editor.troubles[0].job == 1 && editor.say.find("SOUP") != std::string::npos, "and the editor names the job: " + editor.say);
  T.look("job-warning");
  while (workshop.done.size() > steps && workshop.undo()) {
  }
  T.frames(3);
  check(gLevel.text().find("change") == std::string::npos && len(person() - stood) < .01f && editor.troubles.empty(), "all of it can be undone");
  W.stream(spot, {0, 0, 0}, true);

  // A new job, stage by stage, and trying it from one of them.
  const size_t before = workshop.done.size(), things_ = gLevel.list.size();
  const vec3 lot = elsewhere(spot, 25, 200, false, {spot});
  auto put = [&](vec3 p) {
    W.stream(p, {0, 0, 0}, true);
    T.aim(onLand(p), {-3, 7, 0});
    check(editor.full && editor.hit, "something new is in his hand");
    T.tap(K_FIRE);
  };
  auto ware = [&](EditKind k, int what) {
    for (int i = 0; i < 30 && !(editor.full && editor.hand.kind == k && editor.hand.what == what); i++) T.tap(K_CAM);
  };
  T.tap(K_4);
  bool early = false, city_ = false, new_ = false;
  for (size_t i = 0; i < Editor::shelf(Editor::JOBS).size(); i++) {
    T.tap(K_CAM);
    early |= !editor.full || editor.hand.kind == ED_STAGE || editor.hand.kind == ED_STOP;
    city_ |= editor.hand.kind == ED_GIVER, new_ |= editor.hand.kind == ED_MADE;
  }
  check(!early, "there is no stage without a job");
  check(city_ && new_, "one tool has the jobs of the city and new ones");
  editor.ware[Editor::JOBS] = 0, T.tap(K_AIM), T.tap(K_AIM);
  check(editor.full && editor.hand.jobs(), "one of the city");
  T.tap(K_4);
  check(editor.full && editor.hand.kind == ED_MADE, "4 once more leads to new ones");
  put(lot);
  check(editor.sheet.open && editor.sheet.about == JobSheet::MADE && gLevel.list.size() == things_ + 1, "a new job opens its sheet");
  for (int i = 0; i < 40; i++) key(51, "");
  for (const char *c : {"k", "e", "g"}) key(1, c);
  T.look("new-job");
  T.tap(K_OK);
  const int job = editor.myJob;
  check(!editor.sheet.open && gLevel.find(job)->text == "KEG", "it gets a name");
  T.tap(K_AIM);
  check(editor.full && editor.hand.kind == ED_STAGE && editor.hand.what == SG_GO && editor.hand.of == job, "then come its stages");
  const vec3 there = elsewhere(lot, 18, 200, false, {spot});
  put(there);
  T.tap(K_AIM), ware(ED_STAGE, SG_FETCH);
  const vec3 third = elsewhere(there, 14, 200, false, {spot, lot});
  put(third);
  const int search = editor.myStage;
  check(editor.full && editor.hand.kind == ED_STOP && editor.hand.of == search, "a search asks for its places at once");
  T.frames(2);
  check(!editor.troubles.empty(), "and is reported while it has none");
  put(third + vec3{3, 0, 0}), put(third + vec3{-3, 0, 1});
  T.tap(K_AIM);
  T.frames(2);
  check(gLevel.parts(job).size() == 2 && gLevel.parts(search).size() == 2 && editor.troubles.empty(), "two stages and two places, and nothing is wrong");
  T.aim(gLevel.find(search)->p + vec3{0, .4f, 0}, {-6, 5, 2});
  T.look("new-stages");
  T.tap(K_ENTER);
  check(editor.sheet.open && editor.sheet.about == JobSheet::STAGE, "F opens the sheet of a stage");
  while (editor.sheet.rows()[(size_t)editor.sheet.row].figures == false) T.tap(K_DOWN);
  key(51, "");
  for (const char *c : {"4", "5"}) key(1, c);
  T.tap(K_UP);
  key(124, "");
  T.look("stage-sheet");
  while (editor.sheet.row + 1 < (int)editor.sheet.rows().size()) T.tap(K_DOWN);
  key(123, "");
  T.tap(K_OK);
  check(gLevel.find(search)->time == 45 && gLevel.find(search)->who == C_FARE + 1, "time and people can be chosen");
  check(gLevel.parts(job)[0]->id == search, "and it comes first now");
  T.aim(gLevel.find(search)->p + vec3{0, .4f, 0}, {-6, 5, 2});
  T.tap(K_OLLIE);
  T.frames(120);
  check(game.mode == Game::PLAY && missions.job.cur == JobTools::MADE && missions.job.st == 0 && len(gSeat->hero.p - lot) < 12,
        "SPACE tries the job from there");
  T.look("trying");
  missions.job.giveUp();
  T.frames(60);
  T.swap();
  check(game.mode == Game::EDIT, "and Y leads back");
  T.aim(gLevel.find(job)->p + vec3{0, .4f, 0}, {-6, 5, 2});
  T.tap(K_X);
  check(gLevel.list.size() == things_, "X takes the job with all its stages");
  T.tap(K_T);
  check(gLevel.list.size() == things_ + 5, "and T brings all of it back");
  while (workshop.done.size() > before && workshop.undo()) {
  }
  T.frames(3);
  check(gLevel.text() == plainText_ || gLevel.list.size() == things_, "all of it can be undone");
  gSeat->player->toFoot(body, 0);
  T.swap(), T.swap();
  W.stream(spot, {0, 0, 0}, true);

  // Trying it, and what counts afterwards.
  check(len(gSeat->hero.p - editor.body) < .3f, "his body has stood still");
  T.aim(spot + vec3{2, 0, 6});
  T.swap();
  check(game.mode == Game::PLAY && len(gSeat->hero.p - editor.at) < 4 && gSeat->hero.mode == PM_FOOT, "Y puts him where he was looking");
  check(!workshop.dirty, "and has saved the level");
  T.look("5-playing");
  check(Editor::offered() && hud.build, "the key that leads back is shown");
  // The same with others: the host decides, before he opens it and afterwards.
  gOnline = true;
  building.may = MAY_NOBODY;
  T.frames(1);
  check(!Editor::offered() && !hud.build && Editor::no(), "nobody builds: the key is not shown");
  T.swap();
  check(game.mode == Game::PLAY, "and does nothing");
  building.may = MAY_HOST;
  T.frames(1);
  check(Editor::offered() && hud.build && !strcmp(hud.build, "0"), "only the host: he sees it, and it is 0 now");
  T.swap();
  check(game.mode == Game::EDIT, "and he can build");
  building.may = MAY_NOBODY;
  T.frames(2);
  check(game.mode == Game::PLAY, "when it is switched off he is back in the street");
  gOnline = false;
  building.may = MAY_HOST;
  T.aim(spot + vec3{2, 0, 6});
  gSeat->hero.cash += 500;
  places.my().tape.add(3);
  T.frames(200);
  T.swap();
  game.pause();
  check(game.mode == Game::PAUSE && game.back == Game::EDIT, "the menu can be opened while he builds");
  T.look("6-menu");
  gSeat->in.hit[K_PAUSE] = true;
  T.frames(2);
  check(game.mode == Game::EDIT, "and leads back to it");
  front.levels = LevelFiles::all();
  check(front.levelRows().back().value == "PLAY", "and offers to play it for real, now that he has built");
  check(front.levels.size() == 1 && front.levels[0].name == "TEST SPOT" && front.levels[0].why.empty(), "the menu lists the level");
  game.pause();
  front.go(Front::LEVELS);
  T.look("7-levels");
  front.opt = 0;
  front.type(" two", false);
  gSeat->in.hit[K_PAUSE] = true;
  T.frames(2);
  check(gLevel.name == "TEST SPOT TWO" && !workshop.dirty, "it can be given another name");
  game.pause();
  saves.quit();
  SaveData kept;
  std::string s;
  check(Saves::read(T.dir + "/" + Saves::file(), s) && Saves::parse(s, kept) && kept.cash == cash && !kept.tapes,
        "what he earns while he builds does not count");
  check(!Saves::read(T.dir + "/" + Saves::normal(), s), "and there is no normal game that anything could have got into");
  const std::string text = gLevel.text();
  check(levelFiles.open(path, why) && gLevel.text() == text && gLevel.list.size() == 3, "the next day all of it is there: " + why);
#ifdef GRIDLOCK_LEVEL_MAPS
  const std::string f1 = LevelFiles::create("test spot", (int)gCity, gLevel.map);
#else
  const std::string f1 = LevelFiles::create("test spot", (int)gCity);
#endif
  check(f1 != path && !f1.empty() && LevelFiles::all().size() == 2, "a new level gets a file of its own");
  snd.stop();
  W.shut();
  for (const std::string &f : {f1, path, T.dir + "/" + Saves::file(), T.dir + "/" + Saves::damaged()}) disk::drop(f);
  remove((T.dir + "/levels").c_str());
  remove(T.dir.c_str());
}
// ---- what can be found in a level, and what stays of it ---------------------------
static void testFinds(int seed) {
  const std::string dir = testFolder(), path = dir + "/levels/finds.txt";
  check(!dir.empty(), "a temporary folder can be made");
  SaveData usual;  // the normal game of this player
  usual.jobs = 3, usual.secs = 5000, usual.cash = 4321, usual.tapes = 0x15, usual.gain = 3;
  const std::string normal = Saves::text(usual), file = dir + "/" + Saves::normal();
  check(Saves::write(dir, Saves::normal(), normal), "the normal game can be written");
  Level first;
  first.id = 0xf1d5, first.name = "THREE TAPES", isHere(first);
  std::string why;
  check(LevelFiles::write(path, first.text()) && levelFiles.open(path, why), "the level can be opened: " + why);
  srand((unsigned)seed);
  if (!readyCity()) return;
  saves.open(dir);
  check(!saves.held.begun(), "it begins like a new game");
  saves.anew();
  const vec3 home = gSeat->hero.p;
  std::vector<int> tape;
  auto add = [&](EditKind kind, int what, vec3 at) {
    Edit e;
    e.kind = kind, e.what = what, e.p = Player::freeNear(home + at, home.y + 1);
    if (what == PU_CASH && kind == ED_PICK) e.sum = 250, e.back = 20;
    const int id = workshop.set(e);
    check(id, "it can be put there");
    return id;
  };
  for (int i = 0; i < 3; i++) tape.push_back(add(ED_TAPE, 0, {4.f + 5 * i, 0, 4}));
  const int gun = add(ED_PICK, PU_PISTOL, {4, 0, -5}), cash = add(ED_PICK, PU_CASH, {10, 0, -5});
  check(levelFiles.save(), "the level is saved");
  playOn(2);
  check(finds.tapes(true) == 3 && finds.tapes(false) == TAPES.n(), "three tapes, and those of the city");
  auto told = [&](const char *a) {
    return std::any_of(gSeat->dash.big.begin(), gSeat->dash.big.end(), [&](const auto &b) { return b.a == a; });
  };
  auto go = [&](int id) {
    gSeat->dash.big.clear();
    gSeat->player->toFoot(gLevel.find(id)->p, 0);
    playOn(4);
    for (int i = 0; i < 60; i++) saves.step(1 / 60.f);  // the window does this once a picture
  };
  const Visitor &me = places.my();
  front.tally.secs = 90;  // the harness does not count the time
  go(tape[0]);
  check(me.tapes(true) == 1 && !me.tapes() && told("1 OF 3"), fmt("the first is counted by itself: %d", me.tapes(true)));
  go(tape[1]);
  check(me.tapes(true) == 2 && told("2 OF 3"), "and the second");
  go(gun);
  check(gSeat->hero.has[WP_PISTOL], "the pistol is his");
  const long had = gSeat->hero.cash;
  go(cash);
  check(gSeat->hero.cash == had + 250, "so is the money");
  check(finds.pickOf(cash)->back > 15 && finds.pickOf(cash)->back <= 20, "which stays away as long as the level says");
  const long rich = gSeat->hero.cash;
  saves.quit();
  check(slurp(file) == normal, "the normal game is the same byte for byte");

  // One of the two he has is deleted, and the game starts again.
  check(workshop.take(tape[0]) && levelFiles.save(), "a tape is deleted");
  gLevel = Level(), workshop = Workshop();
  places.my() = Visitor();
  gSeat->hero.has[WP_PISTOL] = false;
  check(levelFiles.open(path, why), "the level is there the next day: " + why);
  saves.open(dir);
  check(saves.held.begun(), "so is his game in it");
  saves.resume();
  game.mode = Game::PLAY;
  playOn(2);
  check(me.tapes(true) == 1 && finds.tapes(true) == 2, fmt("he has %d of %d", me.tapes(true), finds.tapes(true)));
  check(Saves::line(saves.held).find("1 of 2 tapes") != std::string::npos, "the menu says so: " + Saves::line(saves.held));
  check(finds.tapes(false) == TAPES.n() && TAPES.n() == 60 && !me.tapes(), "the 60 of the city have not changed");
  check(gSeat->hero.cash == rich && gSeat->hero.has[WP_PISTOL], "money and pistol are still his here");
  go(tape[2]);
  check(me.tapes(true) == 2 && told("2 OF 2"), "the last one makes two of two");
  saves.quit();

  // Without the level.
  const std::string inLevel = dir + "/" + Saves::file();
  gLevel = Level();
  finds.follow();
  check(finds.tapes(true) == 0 && finds.pick.size() == (size_t)PICKS.n(), "nothing of it is left in the lists");
  check(slurp(file) == normal, "the normal game is still the same");
  saves.open(dir);
  saves.resume();
  check(gSeat->hero.cash == 4321 && !gSeat->hero.has[WP_PISTOL] && places.my().tapes() == 3 && !places.my().tapes(true),
        "and has nothing from the level in it");
  saves.off = true;
  snd.stop();
  W.shut();
  for (const std::string &f : {file, path, inLevel, dir + "/levels/000000000000f1d5.save.bad.txt"}) disk::drop(f);
  remove((dir + "/levels").c_str());
  remove(dir.c_str());
}
// ---- the jobs of the city, moved ------------------------------------------------
#ifdef GRIDLOCK_LEVEL_JOBS
// A place of the same kind some way off: on the pavement, or in a street.
static vec3 elsewhere(vec3 p, float r0, float r1, bool road, const std::vector<vec3> &apart) {
  vec3 best = p;
  float bd = 1e9f;
  auto look = [&](vec3 q) {
    const float D = len(flat(q - p));
    if (D < r0 || D > r1 || D > bd || fabsf(q.y - p.y) > 6) return;
    for (vec3 a : apart)
      if (len2(a - q) < 12 * 12) return;
    Edit e;
    e.kind = ED_GIVER, e.p = q;
    if (worries(e)) return;
    bd = D, best = q;
  };
  if (road) {
    for (const Lane &l : gMap.lane)
      if (!l.link && l.len > 45) look(gMap.at((int)(&l - gMap.lane.data()), l.len * .5f));
  } else
    for (const auto &l : life.net.link)
      if (l.kind == WalkNet::SIDE && l.len > 6)
        for (float s = 3; s < l.len - 3; s += 5) look(l.p + l.d * s);
  return best;
}
static std::vector<vec3> gWent;  // where each job was sent
static void moveJobs(int seed) {
  gLevel = Level();
  gLevel.on = true, gLevel.id = 0x70b5 + seed, gLevel.name = "MOVED", gLevel.city = melbourne();
  auto put = [&](EditKind kind, int what, vec3 p, vec3 was) {
    check(len(flat(p - was)) > 3, fmt("there is another place for %d", what));
    Edit e;
    e.kind = kind, e.what = what, e.p = p;
    if (kind == ED_GIVER) {
      float s;
      if (const int l = gMap.nearest(p, &s); l >= 0) e.yaw = atan2f((gMap.at(l, s) - p).z, (gMap.at(l, s) - p).x);
    }
    check(workshop.set(e), std::string("a job can be moved: ") + (workshop.why ? workshop.why : ""));
  };
  const int N = melbourne() ? (int)QUEST_N : DEF_N;
  std::vector<vec3> all;  // where they stand, before and after
  for (int m = 0; m < N; m++) all.push_back(melbourne() ? missions.post[m] : DEF[m].at);
  for (int m = 0; m < N; m++) {
    const vec3 p = all[(size_t)m];
    vec3 q = elsewhere(p, 13, 160, false, all);
    if (len(q - p) < 1) q = elsewhere(p, 13, 160, true, all);  // no pavement in New Jersey
    put(ED_GIVER, melbourne() ? JobKeys::MEL + m : m, q, p);
    all.push_back(q);
  }
  missions.follow();
  if (melbourne()) {
    for (int q = 0; q < N; q++) {
      const QuestPlan plan = missions.questPlan(q, 0);
      const vec3 p = plan.at[0];
      const vec3 to = q == Q_SKATE ? SPOTS[(plan.pick + 1) % SPOTS.n()].p : elsewhere(p, 30, 200, q != Q_COFFEE && q != Q_LOST && q != Q_ROSA);
      put(ED_PLACE, JobKeys::PLACE_MEL + q * JobKeys::STOPS, to, p);
    }
  } else
    for (const int p : {(int)JP_RAIL, (int)JP_POUND, (int)JP_MURRAY, (int)JP_GT, JP_DROP + 1, JP_BIKES + 3, JP_FLEET + 2, (int)JP_FAY, (int)JP_OFFICE,
                        (int)JP_COINS, JP_CARS + 4, (int)JP_LIMO})
      put(ED_PLACE, p, p == JP_RAIL ? jobAt(p) + vec3{5, -1, 0} : elsewhere(jobAt(p), 15, 220, true), jobAt(p));
  if (!melbourne()) {  // these two begin in front of a ramp, and have to stay there
    put(ED_PLACE, JP_STUNT_BIKE, jobAt(JP_STUNT_BIKE) + vec3{6, -1, 0}, jobAt(JP_STUNT_BIKE));
    put(ED_PLACE, JP_DECK_CAR, jobAt(JP_DECK_CAR) + vec3{5, -1, 0}, jobAt(JP_DECK_CAR));
  }
  Edit e;
  e.kind = ED_JOB, e.what = melbourne() ? JobKeys::MEL + 1 : 1, e.pay = 1234, e.text = "SOMETHING ELSE";
  check(workshop.set(e), "terms can be changed");
  check(!workshop.set(e), "but only once");
  missions.follow();
  for (int m = 0; m < N; m++) gWent.push_back(melbourne() ? missions.post[m] : DEF[m].at);
  for (const auto &t : missions.troubles()) check(false, "nothing is wrong with them: " + t.why);
}
static void movedJobs() {
  const int N = melbourne() ? (int)QUEST_N : DEF_N;
  for (int m = 0; m < N; m++) check(len(gWent[m] - (melbourne() ? missions.post[m] : DEF[m].at)) == 0, "they stayed where the level put them");
  check(std::string(missions.nameOf(1)) == "SOMETHING ELSE" && (melbourne() ? QUESTS[1].pay : DEF[1].pay) == 1234, "with another name and other pay");
  // Closed, and waiting for each other.
  const uint32_t done = missions.done;
  const std::vector<int> quests(missions.quests, missions.quests + QUEST_N);
  missions.done = 0;
  for (int &q : missions.quests) q = 0;
  auto offers = [&](int m) { return melbourne() ? missions.questOpen(m) : missions.offered(m); };
  const int first = melbourne() ? JobKeys::MEL : 0;
  check(offers(0) && !offers(2), "at the beginning there is only the first job");
  Edit e;
  e.kind = ED_JOB, e.what = first + 2, e.needs = 0;
  const int two = workshop.set(e);
  missions.follow();
  check(two && offers(2), "one that needs nothing is there at once");
  e.id = two, e.closed = true;
  workshop.set(e);
  missions.follow();
  check(!offers(2), "one that is closed is not");
  e.closed = false, e.needs = 1 << 3;
  workshop.set(e);
  Edit f;
  f.kind = ED_JOB, f.what = first + 3, f.needs = 1 << 2;
  workshop.set(f);
  missions.follow();
  int stuck = 0;
  for (const auto &t : missions.troubles()) stuck += (t.job == 2 || t.job == 3) && t.why.find("waits") != std::string::npos;
  check(stuck == 2, "two that wait for each other are reported");
  workshop.undo(), workshop.undo(), workshop.undo(), workshop.undo();
  Edit g;
  g.kind = ED_GIVER, g.what = first + 5, g.p = gWent[6] + vec3{2, 0, 0};
  for (const Edit &q : gLevel.list)
    if (q.kind == g.kind && q.what == g.what) g.id = q.id;
  check(workshop.set(g), "somebody can stand beside another one");
  missions.follow();
  int close = 0;
  for (const auto &t : missions.troubles()) close += t.why.find("too close") != std::string::npos;
  check(close == 1, "but that is a warning");
  // A wall.
  while (workshop.undo()) {
  }
  missions.follow();
  check(gLevel.list.empty() && missions.troubles().empty(), "without the changes everything is as in the city");
  for (int m = 0; m < N; m++)
    check(std::string(missions.nameOf(m)) == (melbourne() ? CITY_QUESTS[m].name : CITY_DEF[m].name), "with its name");
  const vec3 a = melbourne() ? missions.post[Q_ROSA] : DEF[1].at, b = melbourne() ? a + vec3{1, 0, 0} : jobAt(JP_MURRAY);
  Edit w;
  w.what = PC_WALL, w.size = {12, 3, 1.5f}, w.p = (a + b) * .5f + vec3{0, -.8f, 0}, w.yaw = atan2f((b - a).z, (b - a).x);
  check(workshop.set(w), std::string("a wall can be built: ") + (workshop.why ? workshop.why : ""));
  bool named[DEF_N] = {};
  int all = 0;
  for (const auto &t : missions.troubles()) named[t.job] = true, all++;
  check(melbourne() ? named[Q_ROSA] : named[1] && named[8], "a wall across the yard names the jobs that it spoils");
  check(all < 6, fmt("and not everything (%d)", all));
  missions.done = done;
  std::copy(quests.begin(), quests.end(), missions.quests);
}
#endif
