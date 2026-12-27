// ---- several people change one level ----
// The rules alone, without a network: who may, who holds what, undo for each, and whether a guest who hears of every change ends with the same level.
struct BuildingTest {
  static AnswerS ask(int seat, int what, int id = 0) {
    AskS q;
    q.what = what, q.id = id;
    return building.decide(seat, q);
  }
  static AnswerS change(int seat, std::vector<ChangeS> c) {
    AskS q;
    q.change = std::move(c);
    return building.decide(seat, q);
  }
  static Edit block(float x, float h = 1) {
    Edit e;
    e.what = PC_BLOCK, e.size = {1, h, 1}, e.p = {x, 0, 0};
    return e;
  }
  static Edit shape(Rng &r) {
    Edit e;
    e.kind = ED_SHAPE, e.shape = readyShape(r.i(RS_N)), e.size = {r.r(1, 6), r.r(1, 6), r.r(1, 6)}, e.p = {r.r(-9, 9), r.r(0, 3), r.r(-9, 9)};
    return e;
  }
  // Something that a player might do: mostly sensible, now and then not.
  static AskS any(Rng &r) {
    AskS q;
    const int n = (int)gLevel.list.size(), k = r.i(20);
    const Edit *some = n ? &gLevel.list[(size_t)r.i(n)] : nullptr;
    if (k == 0) q.what = WANT_UNDO;
    if (k == 1) q.what = WANT_REDO;
    if (k == 2) q.what = WANT_FREE;
    if (k == 5) {  // an object out of what is there, or out of a file
      q.what = WANT_OBJECT;
      Edit o;
      o.kind = ED_OBJECT, o.id = Level::OWN, o.text = fmt("THING %d", r.i(400));
      q.change.push_back({0, true, 0, Level::line(o)});
      if (r.i(3)) {
        for (int i = 0; i < 40 && q.change.size() < 5 && n; i++)
          if (const Edit &e = gLevel.list[(size_t)r.i(n)]; (e.kind == ED_SHAPE && !e.of) || e.kind == ED_STAND || r.i(40) == 0) q.change.push_back({e.id, true, Building::sum(e.id), ""});
      } else {
        for (int i = 1 + r.i(3); i > 0; i--) {
          Edit e = shape(r);
          e.id = Level::OWN + i, e.of = Level::OWN, q.change.push_back({0, true, 0, Level::line(e)});
        }
        Edit s;
        s.kind = ED_STAND, s.id = Level::OWN + 9, s.of = Level::OWN, s.p = {r.r(-900, 900), 0, r.r(-900, 900)};
        q.change.push_back({0, true, 0, Level::line(s)});
      }
      return q;
    }
    if (k == 6) {
      q.what = WANT_APART;
      for (int i = 0; i < 40 && n; i++)
        if (q.id = gLevel.list[(size_t)r.i(n)].id; gLevel.find(q.id)->kind == ED_STAND) break;
      return q;
    }
    if (k == 3 || k == 4) q.what = WANT_HOLD, q.id = some ? some->id : 1234;
    if (q.what != WANT_CHANGE) return q;
    for (int i = 1 + (r.i(4) == 0) * r.i(4); i > 0; i--) {
      const Edit *e = n && r.i(3) ? &gLevel.list[(size_t)r.i(n)] : nullptr;
      if (e && r.i(3) == 0) {
        q.change.push_back(Building::take(e->id));
        continue;
      }
      Edit to = e ? *e : anyEdit(r, {0, 0, 0}, 900);
      if (!e && r.i(3) == 0) to = shape(r), to.p += {r.r(-800, 800), 0, r.r(-800, 800)};
      if (e && e->kind == ED_OBJECT && r.i(2)) {  // one more copy of it, or one more part
        to = r.i(2) ? shape(r) : Edit();
        if (to.kind != ED_SHAPE) to.kind = ED_STAND, to.p = {r.r(-900, 900), 0, r.r(-900, 900)};
        to.of = e->id, e = nullptr;
      } else if (!e && r.i(4) == 0) to = Edit(), to.kind = ED_MADE, to.who = C_GIO, to.pay = 5, to.needs = 0, to.text = "JOB", to.p = {r.r(-900, 900), 0, 0};
      if (e && e->kind == ED_MADE && r.i(2)) {
        to = Edit();
        to.kind = ED_STAGE, to.of = e->id, to.order = 1 + r.i(9000), to.what = SG_FETCH, to.who = C_FARE;
      } else if (e && e->kind == ED_STAGE && r.i(2)) {
        to = Edit();
        to.kind = ED_STOP, to.of = e->id, to.order = 1 + r.i(9000);
      } else if (e)
        to.p += vec3{r.r(-9, 9), 0, r.r(-9, 9)};
      q.change.push_back(Building::set(to));
    }
    return q;
  }
  // What somebody has heard who was told everything.
  static void tell(Level &copy, bool &sense) {
    std::vector<int> ids;
    for (const auto &q : workshop.news) ids.push_back(q.first);
    workshop.news.clear();
    std::sort(ids.begin(), ids.end());
    ids.erase(std::unique(ids.begin(), ids.end()), ids.end());
    std::vector<std::vector<uint8_t>> said;
    for (EditedS &q : Building::told(ids, 0)) said.push_back(packed(q));
    std::swap(gLevel, copy);
    for (auto &b : said) {
      EditedS q;
      Reader r(b.data(), b.size());
      pass(r, q);
      sense &= !r.bad && !r.left() && b.size() < Tcp::LONGEST && building.heard(q);
    }
    std::swap(gLevel, copy);
  }
};
static AskS anyAsk(Rng &r) { return BuildingTest::any(r); }
static void testBuilding(int seed) {
  typedef BuildingTest T;
  Rng r((uint32_t)seed);
  gMap.build();
  layTramLines();
  gLevel = Level();
  gLevel.on = true, gLevel.id = 5, gLevel.name = "TOGETHER", gLevel.city = melbourne();
  Level copy = gLevel;
  bool sense = true;
  workshop.open = true;
  gSeats[1].name = "ANN", gSeats[2].name = "BOB";
  gSeats[1].here = gSeats[2].here = true;

  check(!T::change(1, {Building::set(T::block(0))}).id && gLevel.list.empty(), "a guest changes nothing unless the host allows it");
  building.may = MAY_NOBODY;
  check(building.lets(0) && !building.lets(1), "alone one can always build");
  gOnline = true;
  check(!building.lets(0) && !T::change(0, {Building::set(T::block(0))}).id && gLevel.list.empty(), "with others not even the host, when it is switched off");
  building.may = MAY_HOST;
  check(building.lets(0) && !building.lets(1), "or only the host");
  gOnline = false;
  for (int k = 0; k < 2; k++) {  // before it is opened to others there are two rows for it
    const auto r = front.rows();
    check(r.size() >= 4 && r[1].kind == Front::R_MAY && r[1].value == (k ? "EVERYONE" : "HOST ONLY") && r[2].kind == Front::R_COPIES, "the menu asks who can build");
    building.may = MAY_ALL;
  }
  building.may = MAY_ALL;
  const int a = T::change(1, {Building::set(T::block(0))}).id;
  check(a, "then he can build");
  check(T::ask(2, WANT_HOLD, a).id == a && !T::ask(1, WANT_HOLD, a).id, "two reach for the same thing, and one gets it");
  const std::string why = T::change(1, {Building::take(a)}).why;
  check(why.find("BOB") != std::string::npos && gLevel.find(a), "the other is told who has it: " + why);
  check(!T::ask(1, WANT_UNDO).id && gLevel.find(a), "nor can he take it back by undo");
  Edit e = *gLevel.find(a);
  const ChangeS late = Building::take(a);
  e.p.x = 5;
  check(T::change(2, {Building::set(e)}).id == a && !building.held[2], "who puts it down lets go of it");
  check(!T::change(1, {late}).id, "a change of something that has changed meanwhile is refused");
  check(T::ask(1, WANT_UNDO).why.find("changed") != std::string::npos && gLevel.find(a)->p.x == 5, "undo leaves alone what somebody has changed since");
  check(!T::ask(0, WANT_UNDO).id, "nobody takes back what others have done");
  check(T::ask(2, WANT_UNDO).id && gLevel.find(a)->p.x == 0, "everybody takes back his own");
  check(T::ask(2, WANT_REDO).id && gLevel.find(a)->p.x == 5, "and does it again");

  Edit j;
  j.kind = ED_MADE, j.who = C_GIO, j.pay = 5, j.needs = 0, j.text = "JOB";
  const int job = T::change(1, {Building::set(j)}).id;
  Edit s;
  s.kind = ED_STAGE, s.what = SG_GO, s.of = job, s.order = 5;
  const int stage = T::change(2, {Building::set(s)}).id;
  check(job && stage, "two people write one job");
  check(T::ask(1, WANT_UNDO).why.find("built on") != std::string::npos && gLevel.find(job), "a job that others have added to is not undone");
  T::ask(2, WANT_HOLD, stage);
  check(!T::change(1, {Building::take(job)}).id, "nor taken away while somebody has a part of it in hand");
  building.since[2] -= Building::IDLE + 1;
  building.step();
  check(!building.held[2] && T::change(1, {Building::take(job)}).id && !gLevel.find(stage), "after a minute without a move he has let go");
  T::ask(2, WANT_HOLD, a);
  gSeats[2].here = false;
  building.step();
  check(!building.held[2], "and so has whoever is gone");
  gSeats[2].here = true;

  {  // Two people and one object.
    Edit u = T::shape(r), v = T::shape(r);
    v.p = u.p + vec3{0, 3, 0};
    const int one = T::change(1, {Building::set(u)}).id, two = T::change(2, {Building::set(v)}).id;
    auto unite = [&](int seat, const char *name, std::vector<int> ids) {
      AskS q;
      q.what = WANT_OBJECT;
      Edit o;
      o.kind = ED_OBJECT, o.id = Level::OWN, o.text = name;
      q.change.push_back({0, true, 0, Level::line(o)});
      for (int id : ids) q.change.push_back({id, true, Building::sum(id), ""});
      return building.decide(seat, q);
    };
    check(one && two, "each of them builds a shape");
    T::ask(2, WANT_HOLD, two);
    const size_t before = gLevel.list.size();
    check(!unite(1, "HUT", {one, two}).id && gLevel.list.size() == before && gLevel.find(one)->of == 0, "what somebody has in his hand does not become part of an object");
    T::ask(2, WANT_FREE);
    const int stand = unite(1, "HUT", {one, two}).id;
    check(stand && gLevel.find(stand)->kind == ED_STAND && gLevel.find(one)->part() && gLevel.find(two)->part(), "then both become one");
    check(!unite(2, "HUT", {stand}).id && gLevel.find(stand), "a name can be given once only, and nothing is left half done");
    check(!T::ask(2, WANT_UNDO).id && gLevel.find(two), "his shape is part of it now, so he cannot take it back");
    Edit away = *gLevel.find(one);
    const int object = away.of;
    away.of = 0;
    check(!T::change(2, {Building::set(away)}).id, "a part does not leave its object by a change");
    away.of = object, away.p.x += 1;
    T::ask(1, WANT_HOLD, one);
    check(!T::change(2, {Building::set(away)}).id, "a part that somebody has in his hand is his");
    T::ask(1, WANT_FREE);
    check(T::change(2, {Building::set(away)}).id == one, "and then it can be moved");
    Edit s = *gLevel.find(stand);
    s.id = 0, s.p.x += 60;
    const int next = T::change(2, {Building::set(s)}).id;
    check(next, "a second copy");
    check(!T::change(1, {Building::take(object)}).id && gLevel.find(object), "an object with copies stays");
    check(T::ask(1, WANT_APART, next).id && !gLevel.find(next) && gLevel.find(stand) && gLevel.pieces(object).size() == 2, "a copy is taken apart, the object is left");
    check(!T::ask(1, WANT_APART, one).id, "a shape cannot be");
    check(T::change(1, {Building::take(two)}).id && !T::change(1, {Building::take(one)}).id, "the last part stays");
    T::tell(copy, sense);
    check(copy.list == gLevel.list, "a guest has the same");
  }

  const size_t had = gLevel.list.size();
  ChangeS bad = Building::set(T::block(20));
  bad.line = "put 1000 block 1 2 nan";
  check(!T::change(1, {Building::set(T::block(20)), bad}).id && gLevel.list.size() == had, "of several changes all are made or none");
  Edit wide = T::block(20);
  bad = Building::set(wide), bad.id = a + 1000;
  check(!T::change(1, {bad}).id, "a number that nobody has given out is refused");
  check(!T::change(1, {}).id, "nothing is no change");
  check(!T::ask(1, WANT_TRY, a).id, "a wall is no job");
  check(!T::ask(1, WANT_ARRIVE).id, "somebody who does not build is not put elsewhere");
  if (melbourne()) {
    const TramRun &run = tramLines()[0].run[0];
    Edit t = T::block(0);
    t.p = run.p[run.p.size() / 2];
    check(!T::change(1, {Building::set(t)}).id, "nothing is put on tram tracks");
  }
  T::tell(copy, sense);
  int done = 0, refused = 0;
  for (int i = 0; i < 6000; i++) {
    AskS q = T::any(r);
    if (r.i(10) == 0) {  // damaged on its way
      auto b = packed(q);
      for (int k = 1 + r.i(4); k > 0; k--) b[(size_t)r.i((int)b.size())] = (uint8_t)r.i(256);
      AskS d;
      Reader in(b.data(), b.size());
      pass(in, d);
      if (in.bad || in.left() || d.what == WANT_TRY || d.what == WANT_ARRIVE) continue;
      q = d;
    }
    building.decide(r.i(3), q).id ? done++ : refused++;
    if (r.i(3) == 0) T::tell(copy, sense);
  }
  T::tell(copy, sense);
  check(done > 1500 && refused > 100, fmt("%d changes, %d refused", done, refused));
  check(sense, "a guest understands all that he is told");
  check(copy.list == gLevel.list && copy.next == gLevel.next, "and has the same level in the end");
  std::string no;
  Level read;
  check(Level::parse(gLevel.text(), read, no), "which is still a good one: " + no);
}

// Over a network, in real time: a host and two guests, one of whom comes in the middle. Each makes his share of 500 changes, and writes down the level that he
// has when nobody changes it any more. tests/net.sh looks whether these are the same.
static void testBuilders(int n, int port) {
  static const int SHARE = 170;
  NetRun q;
  if (!q.begin()) return;
  FILE *const to = q.log;  // for the level alone
  q.log = nullptr;
  Rng r(40 + (uint32_t)n);
  int done = 0, refused = 0, asked = 0, was = -1;
  double in = 0, quiet = 0, next = 0;
  size_t came = 0;
  bool built = false, stood = false;
  auto work = [&](double now) {
    if (asked >= SHARE || now < next || building.busy()) return;
    next = now + .09;
    asked++;
    building.ask(BuildingTest::any(r), [&](int id, const std::string &) { id ? done++ : refused++; });
  };
  auto keep = [&] {
    if (!to) return;
    for (const Edit &e : gLevel.list) fprintf(to, "%s\n", Level::line(e).c_str());
    fclose(to);
  };
  if (!n) {
    gLevel = Level();
    gLevel.on = true, gLevel.id = 0xb1d5, gLevel.name = "TOGETHER", gLevel.city = melbourne();
    for (int i = 0; i < 300; i++) workshop.set(anyEdit(r, gSeat->hero.p, 200));
    front.leave();
    game.mode = Game::PLAY;
    building.may = MAY_ALL;
    check(host.open("HOST", port), "the port is free");
    int most = 0;
    double alone = 0;
    q.run(200, [&](int f, float dt) {
      const View v = game.advance(dt);
      most = std::max(most, playing());
      if (playing() > 1) work(netNow());
      for (const Seat &s : seats()) stood |= s.viewer.builds;
      if (f % 60 == 0) q.draw(v, dt);
      alone = most == 3 && playing() == 1 ? alone + dt : 0;
      return alone < 1;
    });
    check(most == 3, "both guests were here");
    check(stood, "the host knows who builds");
    check(asked == SHARE && done > SHARE / 2, fmt("%d changes of his own, %d refused", done, refused));
    printf("%d things in the end\n", (int)gLevel.list.size());
    keep();
    host.shut();
    return q.end();
  }
  const double begun = netNow();
  q.run(200, [&](int f, float dt) {
    if (!gGuest) {
      if (in > 0) return false;
      finder.step(port);
      for (auto &g : finder.found)
        if (guest.state != Guest::CALLING && f % 60 == 0 && g.f.name == "HOST" && netNow() - begun > (n - 1) * 8) {
          check(g.f.level == "TOGETHER", "the title says which level it is");
          game.join(g.at, fmt("GUEST %d", n));
        }
      game.advance(dt);
      if (gGuest) in = netNow();
      return true;
    }
    if (guest.state != Guest::IN) return false;
    const double now = netNow();
    if (building.whole && !came) came = gLevel.list.size();
    if (building.whole && !built && guest.self.n) {
      check(gLevel.on && gLevel.name == "TOGETHER" && !Editor::no(), std::string("he has the level, and may build: ") + (Editor::no() ? Editor::no() : ""));
      game.build();
      built = game.mode == Game::EDIT;
    }
    if (built) work(now);
    if (gLevel.version != was) was = gLevel.version, quiet = now;
    if (f % 40 == 0) editor.eye += vec3{r.r(-5, 5), 0, r.r(-5, 5)};
    const View v = game.advance(dt);
    if (built && asked == 60) stood |= len(v.eye - editor.eye) < .1f;
    if (f % 60 == 0) q.draw(v, dt);
    if (const char *to = getenv("NET_SHOT"); to && built && f % 300 == 0) q.draw(v, dt, fmt("%s-%d.bmp", to, f / 300));
    return !(asked >= SHARE && now - quiet > 8);
  });
  check(in > 0 && guest.state == Guest::IN, "he comes in, and stays: " + guest.why);
  check(came >= 200, fmt("he had %d things at once", (int)came));
  check(built && stood, "he flies over the city");
  check(asked == SHARE && done > SHARE / 2, fmt("%d changes, %d refused", done, refused));
  check(!guest.nonsense, fmt("%ld times something made no sense", guest.nonsense));
  int solids = 0, live = 0;  // what he sees is what the level says
  for (const Edit &e : gLevel.list) solids += e.kind == ED_PIECE && len(flat(e.p - editor.eye)) < 60;
  for (const auto &t : W.tile) live += t->kind == TK_EDIT && t->state == Tile::LIVE;
  check(!solids || live, fmt("%d pieces of it stand around him", solids));
  editor.leave();
  for (int i = 0; i < 60; i++) game.lookOn(1 / 60.f), std::this_thread::sleep_for(std::chrono::milliseconds(5));
  keep();
  guest.end("");
  q.end();
}
