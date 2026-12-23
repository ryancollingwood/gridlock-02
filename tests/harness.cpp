// Headless checks for GRIDLOCK '02. No window opens, no sound plays and the player's save file is never touched.
//
//   harness saves                     save format: round trip, corrupted input, recovery on disk
//   harness play  [seed] [seconds]    random key presses, with a jump to a random place every 15 s
//   harness drive [seed] [seconds]    the game's own driver steers the player round town, in every kind of vehicle
//   harness chase [seed] [seconds]    the same with the police after him, one star more every 12 s
//   harness jobs  [seed] [seconds]    a simple bot plays the twelve jobs in turn, for at most `seconds` each
//   harness audio [seed] [seconds]    random play with the radio and the mixer on threads of their own (for the thread sanitizer)
//
// Seconds are simulated, at 60 pictures a second. The exit code is 0 when every check holds. tests/run.sh builds and runs all of it.
//
// With TRACE=file in the environment, a fingerprint of the world, the sound and the picture is written twice a second. The same program with the same seed
// always writes the same file, so two versions of the game can be compared exactly: see tests/compare.sh. Not for `audio`, whose threads keep no order.
#define GAME_TEST
#include "../gridlock.cpp"

static int failures = 0;
static void check(bool ok, const std::string &what) {
  if (ok) return;
  if (++failures <= 20) printf("FAIL: %s\n", what.c_str());
}

// ---- saves -------------------------------------------------------------------
static std::string slurp(const std::string &path) {
  std::string s;
  if (FILE *f = fopen(path.c_str(), "rb")) {
    char b[4096];
    for (size_t n; (n = fread(b, 1, sizeof b, f)) > 0;) s.append(b, n);
    fclose(f);
  }
  return s;
}
static void testSaves() {
  SaveData game;
  game.cash = 1234;
  game.jobs = 7;
  game.secs = 99;
  game.rides = {{VK_SPORT, 0xff00ff}};
  game.skated = {"A LEDGE"};
  const std::string good = Saves::text(game);
  SaveData back;
  check(Saves::parse(good, back), "a good save is recognised");
  check(Saves::text(back) == good, "a good save comes back word for word");

  Rng r(5);
  for (int n = 0; n < 20000; n++) {
    std::string s = good;
    for (int k = 1 + r.i(6); k > 0 && !s.empty(); k--) {
      const size_t p = r.next() % s.size();
      const int how = r.i(3);
      if (how == 0)
        s[p] = (char)r.i(256);
      else if (how == 1)
        s.erase(p, 1 + r.i(9));
      else
        s.insert(p, std::to_string((long)r.next() * (r.chance(.5f) ? -1 : 1)));
    }
    SaveData a, b;
    Saves::parse(s, a);
    const std::string t = Saves::text(a);
    Saves::parse(t, b);
    check(Saves::text(b) == t, fmt("corrupted save %d settles after one reading", n));
    check(a.cash >= 0 && a.weapon >= 0 && a.weapon < WP_N && a.pick >= 0 && (a.pick == 0 || a.pick < (int)a.rides.size()),
          fmt("corrupted save %d stays in range", n));
  }

  char tmp[] = "/tmp/gridlock-test-XXXXXX";
  if (!mkdtemp(tmp)) {
    check(false, "a temporary folder can be made");
    return;
  }
  const std::string dir = tmp, file = dir + "/save.txt", bad = dir + "/save.bad.txt";
  auto load = [&](const std::string &text) {
    unlink(bad.c_str());
    check(Saves::write(dir, "save.txt", text), "the save can be written");
    Saves s;
    s.open(dir);
    return s.held;
  };
  check(load(good).cash == 1234 && slurp(bad).empty(), "a good save loads and leaves no backup");
  const std::string half = good.substr(0, good.size() / 2);
  check(load(half).cash == 1234 && slurp(bad) == half, "a truncated save keeps what it can and is backed up");
  check(load("garbage").cash == SaveData().cash && slurp(bad) == "garbage" && slurp(file).empty(), "garbage is put aside");
  check(!Saves::write("/dev/null/nowhere", "save.txt", good), "an impossible folder is reported");
  unlink(file.c_str());
  unlink(bad.c_str());
  rmdir(tmp);
}

// ---- fingerprints ------------------------------------------------------------
struct Print {
  uint64_t h = 1469598103934665603ull;
  void raw(const void *p, size_t n) {
    for (size_t i = 0; i < n; i++) h = (h ^ ((const uint8_t *)p)[i]) * 1099511628211ull;
  }
  // Values only, never whole structs: the bytes between their fields can hold anything.
  template <class T>
  void add(const T &v) {
    static_assert(std::is_arithmetic<T>::value || std::is_enum<T>::value, "one value at a time");
    raw(&v, sizeof v);
  }
  void add(vec3 v) { add(v.x), add(v.y), add(v.z); }
  void add(quat q) { add(q.x), add(q.y), add(q.z), add(q.w); }
};
static void printWorld(Print &o, const View &v) {
  o.add(gTime), o.add(gEnv.hour), o.add(game.mode);
  o.add(gSeat->hero.mode), o.add(gSeat->hero.p), o.add(gSeat->hero.v), o.add(gSeat->hero.yaw), o.add(gSeat->hero.veh), o.add(gSeat->hero.hp),
      o.add(gSeat->hero.armor), o.add(gSeat->hero.heat);
  o.add(gSeat->hero.cash), o.add(gSeat->hero.weapon), o.add(gSeat->hero.dead), o.add(gSeat->hero.busted);
  o.add(gSeat->sk8->st), o.add(gSeat->sk8->pos), o.add(gSeat->sk8->vel), o.add(gSeat->sk8->yaw), o.add(gSeat->sk8->score);
  o.add(v.eye), o.add(v.at), o.add(v.fov);
  for (auto &c : cars.v)
    if (c.on) {
      o.add(c.id), o.add(c.gen), o.add(c.kind), o.add(c.mode), o.add(isPlayer(c.driver) ? c.driver - DR_PLAYER : c.driver), o.add(c.p), o.add(c.v), o.add(c.w), o.add(c.q), o.add(c.health), o.add(c.broken);
      for (vec3 d : c.d) o.add(d);
    }
  for (auto &n : life.npc)
    if (n.on) o.add(n.p), o.add(n.v);
  for (auto &a : police.a)
    if (a.on) o.add(a.p), o.add(a.role), o.add(a.job), o.add(a.hp), o.add(a.out);
  for (auto &u : police.u)
    if (u.on) o.add(u.car), o.add(u.task), o.add(u.crew);
  o.add(police.heli.on), o.add(police.heli.p);
  o.add(missions.cur), o.add(missions.st), o.add(missions.done), o.add(missions.t);
  for (float n : missions.num) o.add(n);
}

// ---- the running game --------------------------------------------------------
static const int PW = 960, PH = 540;
static bool openGL(GLuint &fb) {
  const CGLPixelFormatAttribute at[] = {
      kCGLPFAOpenGLProfile, (CGLPixelFormatAttribute)kCGLOGLPVersion_GL4_Core, kCGLPFAAccelerated, kCGLPFAColorSize, (CGLPixelFormatAttribute)24,
      (CGLPixelFormatAttribute)0};
  CGLPixelFormatObj pf = nullptr;
  CGLContextObj cx = nullptr;
  GLint n = 0;
  if (CGLChoosePixelFormat(at, &pf, &n) || !pf || CGLCreateContext(pf, nullptr, &cx)) return false;
  CGLDestroyPixelFormat(pf);
  CGLSetCurrentContext(cx);
  GLuint tex;
  glGenTextures(1, &tex);
  glBindTexture(GL_TEXTURE_2D, tex);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, PW, PH, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
  glGenFramebuffers(1, &fb);
  glBindFramebuffer(GL_FRAMEBUFFER, fb);
  glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, tex, 0);
  return glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE;
}
static void press(Rng &r) {  // changes one random key; forward and the door are likelier than the rest
  static const int K[] = {K_UP,   K_UP,     K_UP,    K_DOWN,  K_LEFT,  K_RIGHT, K_OLLIE, K_KICK, K_HEEL, K_SHOVE, K_TRE, K_HARD,
                          K_IMP,  K_INDY,   K_MANUAL, K_RESET, K_ENTER, K_ENTER, K_BOARD, K_HORN, K_ACT,  K_Q,     K_X,   K_V,
                          K_1,    K_2,      K_3,     K_4,     K_FIRE,  K_AIM,   K_REPLAY, K_CAM,  K_MUSIC, K_OK};
  const int k = K[r.i(sizeof K / sizeof *K)];
  const bool down = r.chance(.6f);
  if (down && !gSeat->in.down[k]) gSeat->in.hit[k] = true;
  gSeat->in.down[k] = down;
}
static void jumpTo(vec3 p, float top) {
  W.stream(p, {0, 0, 0}, true);
  gSeat->player->toFoot(Player::freeNear(p, top), 0);
  gSeat->player->board = true;
}
static Vehicle *ride() { return gSeat->hero.riding() && gSeat->hero.veh >= 0 ? &cars.v[gSeat->hero.veh] : nullptr; }
// Drives with the keys a player has. The way is found by the Pilot that steers the game's own racers.
struct Chauffeur {
  Pilot ai;
  vec3 to;
  float left = 0, still = 0;
  int kind = 0;
  void keys(const VehCtl &w) {
    bool *d = gSeat->in.down;
    d[K_UP] = w.thr > .1f;
    d[K_DOWN] = w.brk > .15f || w.thr < -.1f;
    d[K_LEFT] = w.steer < -.12f;
    d[K_RIGHT] = w.steer > .12f;
    d[K_OLLIE] = w.hand;
  }
  void step(Rng &r, float dt) {
    Vehicle *c = ride();
    left -= dt;
    still = c && len(c->v) < 1 ? still + dt : 0;
    if (!c || c->wrecked || left <= 0 || still > 6) {  // a new vehicle in another street
      const Lane *l = nullptr;
      while (!l || l->link || l->len < 40) l = &gMap.lane[r.i((int)gMap.lane.size())];
      vec3 d, p = gMap.at((int)(l - &gMap.lane[0]), 15, &d);
      jumpTo(p, p.y + 1);
      for (auto &o : cars.v)
        if (o.on && !o.mission && len(o.p - p) < 9) cars.remove(o.id);
      const int i = cars.spawn(kind++ % VK_N, p + vec3{0, .3f, 0}, atan2f(d.z, d.x));
      if (i < 0) return;
      gSeat->player->enter(i);
      ai.reset();
      to = p;
      left = 12;
      still = 0;
      c = &cars.v[i];
    }
    if (len(flat(to - c->p)) < 20) to = c->p + turned({1, 0, 0}, r.r(-PI, PI)) * r.r(150, 400);
    keys(ai.drive(*c, to, {0, 0, 0}, 24, true, dt));
  }
};
// Plays jobs the short way: agrees to everything, gets into whatever the job wants, and appears where it sends him. A stage that asks for skill is skipped
// after a while; LAST is the last stage of each job in Missions::script.
struct JobBot {
  int stage = -1;
  float t = 0, total = 0;
  int job = -1;
  uint32_t seen[DEF_N] = {}, skipped[DEF_N] = {};
  void step(int f, float dt) {
    if (game.mode != Game::PLAY || missions.cur < 0) return;
    const int m = missions.cur;
    seen[m] |= 1u << missions.st;
    t = missions.st == stage ? t + dt : 0;
    total = m == job ? total + dt : 0;
    job = m;
    stage = missions.st;
    if (f % 30 == 0) gSeat->in.hit[K_OK] = true;
    gSeat->hero.hp = 1;
    if (gSeat->hero.heat > 0 && t > 8) police.clear();
    if (missions.talking() || places.busy() || game.mode != Game::PLAY || f % 90 != 45) return;
    const int want = missions.pull;
    if (!ride() && want >= 0 && cars.v[want].on && cars.v[want].mission && !cars.v[want].wrecked && gSeat->hero.mode == PM_FOOT) {
      W.stream(cars.v[want].p, {0, 0, 0}, true);
      gSeat->player->enter(want);
    } else if (gSeat->dash.goalOn) {
      const vec3 g = gSeat->dash.goal;
      W.stream(g, {0, 0, 0}, true);
      if (Vehicle *c = ride()) {
        c->p = {g.x, W.ground(g.x, g.z, g.y + 3).y + .3f, g.z};
        c->v = c->w = {0, 0, 0};
      } else if (gSeat->hero.mode == PM_FOOT || gSeat->hero.mode == PM_BOARD)
        jumpTo(g, g.y + 3);
    }
    if (t > 14 || total > 75) {
      static const int LAST[DEF_N] = {2, 4, 3, 2, 2, 5, 2, 6, 3, 2, 3, 5};
      skipped[m] |= 1u << missions.st;
      if (missions.st < LAST[m] && total < 70)  // one job goes back to its first stage until the stunt works
        missions.next();
      else
        missions.pass();
    }
  }
};
static void testGame(const std::string &mode, int seed, float seconds) {
  GLuint fb = 0;
  if (!openGL(fb)) {
    check(false, "OpenGL 4.1 is available");
    return;
  }
  game.init();
  game.warm(fb, PW, PH, 1);
  check(glGetError() == GL_NO_ERROR, "start-up leaves no OpenGL error");
  R.budget = 1e9f;  // the game draws coarser when the graphics chip is busy; here every picture is drawn in full
  while (!snd.settled()) std::this_thread::sleep_for(std::chrono::milliseconds(2));  // or which sounds are ready would depend on the day
  FILE *trace = nullptr;
  if (const char *to = getenv("TRACE"); to && !(trace = fopen(to, "w"))) check(false, "the trace can be written");
  if (trace) {  // tiles join the world in the order in which they are finished, and sounds and pictures follow that order: with one loading thread it is fixed
    W.shut();
    for (auto &t : W.tile)
      if (t->state == Tile::LIVE) W.drop(*t);
    W.stop = false;
    W.pool.emplace_back([] { W.run(); });
    W.stream(gSeat->hero.p, {0, 0, 0}, true);
  }
  front.leave();
  game.mode = Game::PLAY;
  gSeat->in = Input();

  const bool jobs = mode == "jobs", audio = mode == "audio", chase = mode == "chase", drive = mode == "drive" || chase;
  Chauffeur chauffeur;
  JobBot bot;
  Print world, noise;
  std::vector<uint8_t> px(PW * PH * 4);
  const float F = 1 / 60.f;
  const int per = std::max(1, (int)(seconds * 60)), frames = jobs ? per * DEF_N : per;
  bool started[DEF_N] = {};
  Rng r(seed);
  std::vector<float> L(4096), Rt(4096);
  auto sound = [](std::vector<float> &a, std::vector<float> &b) {
    snd.Mixer::render(a.data(), b.data(), (int)a.size());
    for (size_t i = 0; i < a.size(); i++)
      if (!(fabsf(a[i]) < 8 && fabsf(b[i]) < 8)) return false;
    return true;
  };
  std::atomic<bool> stop{false}, clean{true};
  std::thread ear;
  if (audio) {
    snd.radio.start(1000);
    ear = std::thread([&] {
      std::vector<float> a(512), b(512);
      while (!stop) {
        if (!sound(a, b)) clean = false;
        std::this_thread::sleep_for(std::chrono::milliseconds(2));
      }
    });
  }

  double worst = 0, sum = 0;
  for (int f = 0; f < frames; f++) {
    if (!drive && !jobs && f % 12 == 0) press(r);
    gSeat->in.mx = r.chance(.2f) ? r.r(-40, 40) : 0;
    if (game.mode == Game::PAUSE) game.mode = Game::PLAY;
    if (audio && f % 200 == 0) snd.tune(f / 200 % ST_N);
    if (drive) {
      if (f % 300 == 299) snd.tune(1 + f / 300 % (ST_N - 1));
      if (chase) {
        gSeat->hero.heat = std::max(gSeat->hero.heat, std::min(5.f, 1.f + f / 720));
        if (gSeat->hero.hp < .3f) gSeat->hero.hp = 1;
      }
      if (game.mode == Game::PLAY && !gSeat->hero.dead && !gSeat->hero.busted && gSeat->hero.mode != PM_ENTER) chauffeur.step(r, F);
    } else if (jobs) {
      if (f % per == 0) {
        if (game.mode == Game::REPLAY) game.endReplay();
        missions.begin(f / per, true);
      }
      bot.step(f, F);
    } else if (f % 900 == 899 && game.mode == Game::PLAY) {
      gSeat->hero.cash = 5000;
      for (int &a : gSeat->hero.ammo) a = 200;
      jumpTo({r.r(-1700, 1800), 0, r.r(-1300, 1000)}, 60);
    }

    const auto t0 = std::chrono::steady_clock::now();
    // or the picture would show how far the loading thread has come
    if (trace) W.stream(W.hold ? game.shown.pos : gSeat->hero.p, W.hold ? vec3() : gSeat->hero.v, true);
    std::vector<bool> had;
    for (auto &t : W.tile) had.push_back(t->state == Tile::LIVE);
    const View v = game.advance(F);
    if (trace) {  // a tile asked for just now fades in from this moment, whether or not the loading thread has already finished it
      W.stream(W.hold ? game.shown.pos : gSeat->hero.p, W.hold ? vec3() : gSeat->hero.v, true);
      for (size_t i = 0; i < W.tile.size(); i++)
        if (W.tile[i]->state == Tile::LIVE && !had[i]) W.tile[i]->swap = gTime;
    }
    game.mix();
    const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
    sum += ms;
    worst = std::max(worst, ms);
    if (jobs && missions.cur == f / per) started[f / per] = true;
    printWorld(world, v);
    if (trace && chart.job.valid()) chart.job.wait();  // or the line on the radar would show whether another thread had found the way in time
    if (f % 30 == 0) game.draw(v, F, fb, PW, PH, 1);
    if (!audio && f % 6 == 0) {
      check(sound(L, Rt), fmt("frame %d: sound is a number and not too loud", f));
      noise.raw(L.data(), L.size() * sizeof(float));
      noise.raw(Rt.data(), Rt.size() * sizeof(float));
    }
    if (trace && f % 30 == 0) {
      Print picture;
      glBindFramebuffer(GL_FRAMEBUFFER, fb);
      glReadPixels(0, 0, PW, PH, GL_RGBA, GL_UNSIGNED_BYTE, px.data());
      picture.raw(px.data(), px.size());
      fprintf(trace, "%d %016llx %016llx %016llx\n", f, (unsigned long long)world.h, (unsigned long long)noise.h, (unsigned long long)picture.h);
    }
    check(Game::fine(gSeat->hero.p) && Game::fine(v.eye) && Game::fine(v.at), fmt("frame %d: player and camera are somewhere", f));
    if (f % 60 == 0) check(glGetError() == GL_NO_ERROR, fmt("frame %d: no OpenGL error", f));
  }
  if (audio) {
    stop = true;
    ear.join();
    check(clean, "sound is a number and not too loud");
  }
  if (trace) fclose(trace);
  if (jobs)
    for (int m = 0; m < DEF_N; m++) {
      if (seconds >= 90) check(missions.done >> m & 1, fmt("job %d (%s) can be finished", m, DEF[m].name));
      check(started[m], fmt("job %d (%s) starts", m, DEF[m].name));
      printf("job %2d  %-26s stages seen %d, skipped %d, %s\n", m, DEF[m].name, __builtin_popcount(bot.seen[m]), __builtin_popcount(bot.skipped[m]),
             missions.done >> m & 1 ? "finished" : "not finished");
    }
  printf("%s seed %d: %d frames, update %.2f ms on average, %.1f ms at worst\n", mode.c_str(), seed, frames, sum / frames, worst);
  snd.stop();
  W.shut();
}

int main(int c, char **v) {
  setvbuf(stdout, nullptr, _IOLBF, 0);
  const std::string mode = c > 1 ? v[1] : "";
  if (mode == "saves")
    testSaves();
  else if (mode == "play" || mode == "drive" || mode == "chase" || mode == "jobs" || mode == "audio")
    testGame(mode, c > 2 ? atoi(v[2]) : 1, c > 3 ? (float)atof(v[3]) : mode == "jobs" ? 90 : 60);
  else {
    fprintf(stderr, "usage: harness saves | play|drive|chase|jobs|audio [seed] [seconds]\n");
    return 2;
  }
  printf("%s: %s\n", mode.c_str(), failures ? fmt("%d checks FAILED", failures).c_str() : "ok");
  return failures ? 1 : 0;
}
