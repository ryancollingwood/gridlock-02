// ---- small faults that were found once and must not come back ----
struct RepairsTest {
  GLuint fb = 0;
  // Graphics that begin with the light picture, as on a phone, still have it after the pictures behind the loading page.
  void light() {
    R.lite = true;
    game.warm(fb, PW, PH, 1);
    check(R.lite, "a light start stays one");
    R.lite = false;
    game.warm(fb, PW, PH, 1);
    check(!R.lite, "and a full one too");
  }
  // Nothing solid is inside out: its box has a width and a depth that are above nothing.
  void solids() {
    int bad = 0, all = 0, ledges = 0;
    for (const auto &t : W.tile) {
      Kit k;
      buildNear(*t, k);
      for (const Solid &s : k.sol) {
        all++;
        if (s.t == SOL_POLY || (s.hx >= 0 && s.hz >= 0 && std::max(s.ya, s.yb) >= s.y0)) continue;
        if (bad++ < 5) printf("inside out: %.1f %.1f, %.2f x %.2f, %.2f to %.2f\n", s.cx, s.cz, s.hx, s.hz, s.y0, std::max(s.ya, s.yb));
      }
      for (const Rail &q : k.rails)
        if (q.name && !strcmp(q.name, "Gravel Ledge")) {
          ledges++;
          const vec3 a = q.p[0], d = q.p.back() - a;
          check(len(d) > 10, "the Gravel Ledge is ground along its long sides");
          bool free = true;
          for (int i = 0; i <= 40; i++) {
            const vec3 p = a + d * (i / 40.f);
            for (const Solid &s : k.sol)
              free &= s.t != SOL_BOX || fabsf(p.x - s.cx) > s.hx + .05f || fabsf(p.z - s.cz) > s.hz + .05f || s.yb < p.y + .3f || s.y0 > p.y + 1.5f;
          }
          check(free, "and nothing stands in the way there");
        }
    }
    printf("%d solids\n", all);
    if (!cellLand()) check(ledges >= 4, "both Gravel Ledges are there");
    check(all > 100 && !bad, fmt("%d of %d solids are inside out", bad, all));
  }
  static int parked(int kind) {
    const vec3 p = gSeat->hero.p + vec3{0, 30, 0};
    const int i = cars.spawn(kind, p, 0, VM_PARKED);
    check(i >= 0, "there is room for a vehicle");
    return i;
  }
  // The paint shop leaves nothing of a crash: no horn that goes on, and a radiator that can burst another time.
  void paint() {
    const int i = parked(VK_SEDAN);
    if (i < 0) return;
    Vehicle &c = cars.v[i];
    c.stuck = 8, c.boil = -1, c.lights |= VL_HORN | VL_HEAD;
    Places::mend(c);
    check(c.stuck == 0 && !(c.lights & VL_HORN), "a new coat of paint ends a horn that is stuck");
    check(c.lights & VL_HEAD, "but does not put out the lamps");
    check(c.boil == 0, "the radiator is whole again");
    cars.remove(i);
  }
  // A motorcycle on fire is not healed by falling over.
  void fire() {
    for (const bool burns : {true, false}) {
      const int i = parked(VK_SPORTBIKE);
      if (i < 0) return;
      Vehicle &c = cars.v[i];
      const uint32_t gen = c.gen;
      c.health = burns ? 0 : .06f;
      BikeSim(c, gBikes[i], DT).thrown(9, "", {0, 1, 0}, {0, 0, 0});
      check(burns ? c.health == 0 : c.health > 0, burns ? "a fall does not put out a burning motorcycle" : "and one that is whole is not set on fire by it");
      for (int k = 0; k < 9 * 120 && !c.wrecked && c.gen == gen; k++) upkeep(c, DT);
      check(c.wrecked == burns, burns ? "it explodes" : "nor does it explode");
      cars.remove(i);
    }
  }
  // What burns glows and crackles, also while it moves.
  void glow() {
    for (const int kind : {VK_SEDAN, VK_SPORTBIKE}) {
      const int i = parked(kind);
      if (i < 0) return;
      Vehicle &c = cars.v[i];
      c.mode = VM_SIM;
      c.health = 0;
      for (int k = 0; k < 5; k++) cars.step(DT);
      check(c.on && c.mode == VM_SIM && c.lights & VL_FIRE, std::string(kind == VK_SEDAN ? "a car" : "a motorcycle") + " that burns shows it while it moves");
      cars.remove(i);
    }
  }
  // The dial is on the tape before the tape is there. The sanitizer sees what this would read.
  void tape() {
    snd.songUp = false;
    snd.station = ST_TAPE;
    std::vector<float> a(4096), b(4096);
    bool quiet = true;
    for (int k = 0; k < 8; k++) {
      Scene &s = snd.post.put();
      s = Scene();
      s.radio = 1;
      snd.post.send();
      snd.Mixer::render(a.data(), b.data(), (int)a.size());
      for (size_t i = 0; i < a.size(); i++) quiet &= fabsf(a[i]) < 8 && fabsf(b[i]) < 8;
    }
    check(quiet, "a tape that is not there yet makes no noise");
    snd.songUp = true;
    snd.station = ST_OFF;
  }
  // E, just after the last line of the talk has gone.
  void talk() {
    missions.job.start(2, 1);
    for (int k = 0; k < 200 && !(missions.job.st == 0 && missions.job.t > .6f); k++) playOn(1);
    check(missions.job.cur == 2 && missions.job.st == 0, "Lorraine is talking");
    gSeat->dash.line.clear();
    gSeat->keys.ok = true;
    {
      const Turn turn(*gSeat);
      missions.job.script(DT);
    }
    check(gSeat->dash.line.size() <= 24 && missions.job.st == 1, "a talk that is over can be waved on");
    missions.job.fail("");
  }
  // One of the two guards of the limousine did not come, because the street was full.
  void guards() {
    missions.job.start(11, 1);
    for (int k = 0; k < 200 && missions.job.cur != 11; k++) playOn(1);
    Job &j = missions.job;
    const vec3 p = jobAt(JP_LIMO);
    jumpTo(p, p.y + 1);
    const Turn turn(*gSeat);
    j.st = 1, j.t = 1, j.enter = false;
    check(j.cur == 11 && j.goon(p + vec3{4, 0, 10}, 0) >= 0 && j.goons.size() == 1, "one guard stands there");
    gSeat->hero.p = p;
    j.script(DT);
    check(j.num[6] == 1, "he alone wakes up");
    j.fail("");
  }
};
static void testRepairs(int seed) {
  srand((unsigned)seed);
  RepairsTest T;
  if (!openGL(T.fb)) return check(false, "there is a picture");
  game.init();
  while (!snd.settled()) std::this_thread::sleep_for(std::chrono::milliseconds(2));
  T.light();
  T.solids();
  front.leave();
  game.mode = Game::PLAY;
  gSeat->in = Input();
  T.paint();
  T.fire();
  T.glow();
  T.tape();
  if (!cellLand()) T.talk(), T.guards();
}
