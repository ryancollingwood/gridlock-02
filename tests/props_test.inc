// ---- what stands in the street: is it drawn where it is? ---------------------
// A prop is drawn as a prototype, moved to where it stands. If that does not begin at y = 0, everything of its kind floats, and its solid and its box in the
// editor are somewhere else than what is seen. LOOK=<folder>: pictures.
struct PropsTest {
  EditTest T;
  struct Kind {
    float lo = 1e9f, hi = -1e9f;    // what is drawn
    float y0 = 1e9f, top = -1e9f;   // what is solid
    vec3 mid{};                     // the middle of what is drawn, without the lowest and highest parts
    int n = 0, bad = 0;             // how many stand in the city, and not on the ground
    float worst = 0;
    vec3 at{};
  } kind[PR_COUNT];
  static constexpr float OFF = .32f;  // two lamps on a ramp in New Jersey stand .3 m deep in it

  void shapes() {
    printf("%-3s %-12s %8s %8s %8s %8s %8s\n", "", "kind", "drawn", "to", "solid", "to", "box to");
    for (int i = 0; i < PR_COUNT; i++) {
      Kind &q = kind[i];
      const Kit &k = propArt.proto[i];
      vec3 a{1e9f, 1e9f, 1e9f}, b = a * -1.f;
      for (const Mesh *m : {&k.mesh, &k.glass})
        for (const Vtx &v : m->v) {
          a = {std::min(a.x, v.p.x), std::min(a.y, v.p.y), std::min(a.z, v.p.z)};
          b = {std::max(b.x, v.p.x), std::max(b.y, v.p.y), std::max(b.z, v.p.z)};
        }
      q.lo = a.y, q.hi = b.y, q.mid = (a + b) * .5f;
      for (const Solid &s : k.sol) q.y0 = std::min(q.y0, s.y0), q.top = std::max(q.top, std::max(s.ya, s.yb));
      printf("%-3d %-12s %8.2f %8.2f %8.2f %8.2f %8.2f\n", i, PROPS[i].name, q.lo, q.hi, q.y0, q.top, PROPS[i].h);
      const std::string what = fmt("%s (%d)", PROPS[i].name, i);
      if (i != PR_TOLLARM) check(fabsf(q.lo) < .1f, fmt("%s is drawn from the ground on, not from %.2f m", what.c_str(), q.lo));  // that one hangs on a post
      if (k.sol.empty()) continue;
      check(q.y0 < .1f && q.y0 > -.2f, fmt("%s is solid from the ground on, not from %.2f m", what.c_str(), q.y0));  // some reach as deep as a kerb is high
      check(q.top < q.hi + .3f, fmt("%s is not solid up to %.2f m when it is drawn up to %.2f m", what.c_str(), q.top, q.hi));
      for (const Rail &r : k.rails)
        for (vec3 p : r.p) check(p.y > q.lo - .1f && p.y < q.hi + .1f, fmt("an edge of %s is where it is drawn", what.c_str()));
    }
  }
  // Everything that the city itself puts down, all over the map: how far is its foot from what is under it?
  void stands() {
    int all = 0, bad = 0;
    std::vector<std::pair<Prop, float>> odd;
    std::vector<Solid> others;
    for (const auto &t : W.tile) {
      if (t->kind == TK_WATER || t->kind == TK_EDIT) continue;
      std::unique_ptr<Kit> k(assemble(*t));
      Kit bare;  // without what is itself a prop
      for (const Solid &s : k->sol)
        if (s.prop < 0) bare.sol.push_back(s);
      others.insert(others.end(), bare.sol.begin(), bare.sol.end());
      for (const Prop &p : k->props) {
        Kind &q = kind[p.kind];
        const float gap = p.p.y + q.lo - bare.ground(p.p.x, p.p.z, p.p.y + .35f).y;
        all++, q.n++;
        if (fabsf(gap) > OFF)
          odd.push_back({p, gap});
        else if (fabsf(gap) > fabsf(q.worst))
          q.worst = gap, q.at = p.p;
      }
    }
    for (const auto &o : odd) {  // a few stand on something that belongs to the tile beside theirs
      const vec3 p = o.first.p;
      Kind &q = kind[o.first.kind];
      float gap = o.second, u, v;
      for (const Solid &s : others)
        if (s.local(p.x, p.z, u, v) && s.top(u) < p.y + .35f) gap = std::min(gap, p.y + q.lo - s.top(u));
      if (fabsf(gap) > OFF && o.first.kind != PR_TOLLARM) q.bad++, bad++;  // that one hangs on a post
      if (fabsf(gap) > fabsf(q.worst)) q.worst = gap, q.at = p;
    }
    for (int i = 0; i < PR_COUNT; i++)
      if (const Kind &q = kind[i]; q.n)
        printf("%-3d %-12s %5d stand there, %4d not on the ground; the worst by %.2f m, at %.1f %.2f %.1f\n", i, PROPS[i].name, q.n, q.bad, q.worst, q.at.x,
               q.at.y, q.at.z);
    printf("%d in all, %d not on the ground\n", all, bad);
    check(all > 400 && !bad, fmt("%d of %d things in the streets do not stand on the ground", bad, all));
  }
  void wait(vec3 p) {
    for (int i = 0; i < 4; i++) W.stream(p, {0, 0, 0}, true), T.frames(3);
  }
  // Somebody who builds points to what he sees of a thing, and has it. One of every kind, put down by a level.
  void pointed() {
    T.swap();
    check(game.mode == Game::EDIT, "he builds");
    T.tap(K_2);
    T.tap(K_AIM);  // with an empty hand
    vec3 spot = homePoint() + vec3{4, 0, 3};
    spot.y = W.ground(spot.x, spot.z, spot.y + 1).y;
    editor.eye = spot + vec3{-12, 5, 0};
    wait(spot);
    for (int i = 0; i < PR_COUNT; i++) {
      if (!*PROP_KEY[i]) continue;
      Edit e;
      e.kind = ED_PROP, e.what = i, e.p = spot;
      const std::string what = fmt("%s (%d)", PROPS[i].name, i);
      const int id = workshop.set(e);
      check(id, what + " can be put down: " + (workshop.why ? workshop.why : ""));
      if (!id) continue;
      wait(spot);
      T.aim(spot + vec3{0, kind[i].mid.y, 0}, {0, 1.5f, 4});  // from its long side
      check(!editor.full && editor.under.on && editor.under.e.id == id, what + " is under the cross where it is seen");
      if (kind[i].lo > .1f || i == PR_BENCH || i == PR_TREE_A || i == PR_CONE || i == PR_DUMPSTER || i == PR_GARBAGE) {
        T.aim(spot + vec3{0, 4, 0}, {-15, 3, 0});
        T.look(fmt("props-%d", i).c_str());
      }
      check(workshop.take(id), "and it can be taken away");
      wait(spot);
    }
  }
  // Those that stand in the city, for whoever wants to see them.
  void pictures() {
    if (T.shots.empty()) return;
    for (int i : {(int)PR_BENCH, (int)PR_CONE, (int)PR_GARBAGE, (int)PR_LAMP}) {
      if (!kind[i].n) continue;
      const vec3 h = homePoint();
      wait(h);
      const Prop *best = nullptr;
      for (const auto &t : W.tile)
        for (int k = t->prop0; t->state == Tile::LIVE && k < t->prop0 + t->nprop; k++)
          if (const Prop &p = W.props[k]; p.kind == i && (!best || len2(p.p - h) < len2(best->p - h))) best = &p;
      if (!best) continue;
      const vec3 p = best->p, d = yawDir(best->yaw), r{-d.z, 0, d.x};
      editor.eye = p + vec3{0, 5, 0};
      wait(p);
      T.aim(p + vec3{0, 4, 0}, (i == PR_BENCH ? r * -14.f : d * 14.f) + vec3{0, 2.5f, 0});
      T.look(fmt("city-%d", i).c_str());
    }
  }
};
static void testProps(int seed) {
  PropsTest P;
  EditTest &T = P.T;
  if (const char *l = getenv("LOOK")) T.shots = l;
  T.dir = testFolder();
  Level first;
  first.id = 0x9709, first.name = "PROPS", isHere(first);
  const std::string path = T.dir + "/levels/props.txt";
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
  P.shapes();
  P.stands();
  P.pointed();
  P.pictures();
  check(glGetError() == GL_NO_ERROR, "no OpenGL error");
  W.shut();
  for (const char *d : {"/levels", ""}) {
    for (const std::string &f : disk::list(T.dir + d)) disk::drop(T.dir + d + "/" + f);
    remove((T.dir + d).c_str());
  }
}
