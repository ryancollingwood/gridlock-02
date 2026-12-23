// Headless checks for GRIDLOCK '02. No window opens, no sound plays and the player's save file is never touched.
//
//   harness saves                     save format: round trip, corrupted input, recovery on disk
//   harness play  [seed] [seconds]    random key presses, with a jump to a random place every 15 s
//   harness jobs  [seed] [seconds]    starts each of the twelve jobs in turn, for `seconds` each
//   harness audio [seed] [seconds]    random play with the radio and the mixer on threads of their own (for the thread sanitizer)
//
// Seconds are simulated, at 60 pictures a second. The exit code is 0 when every check holds. tests/run.sh builds and runs all of it.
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
  if (down && !game.in.down[k]) game.in.hit[k] = true;
  game.in.down[k] = down;
}
static void jumpTo(vec3 p, float top) {
  W.stream(p, {0, 0, 0}, true);
  player.toFoot(Player::freeNear(p, top), 0);
  player.board = true;
}
static void testGame(const std::string &mode, int seed, float seconds) {
  GLuint fb = 0;
  if (!openGL(fb)) {
    check(false, "OpenGL 4.1 is available");
    return;
  }
  game.init();
  game.warm(fb, PW, PH, 1);
  check(glGetError() == GL_NO_ERROR, "start-up leaves no OpenGL error");
  front.leave();
  game.mode = Game::PLAY;
  game.in = Input();

  const bool jobs = mode == "jobs", audio = mode == "audio";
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
    if (f % 12 == 0) press(r);
    game.in.mx = r.chance(.2f) ? r.r(-40, 40) : 0;
    if (game.mode == Game::PAUSE) game.mode = Game::PLAY;
    if (audio && f % 200 == 0) snd.tune(f / 200 % ST_N);
    if (jobs) {
      if (f % per == 0) {
        if (game.mode == Game::REPLAY) game.endReplay();
        missions.begin(f / per, true);
      }
      if (f % 120 == 60 && gDash.goalOn && game.mode == Game::PLAY) {  // straight to the next goal, so that a job gets past its first stage
        const vec3 g = gDash.goal;
        if (hero.riding() && hero.veh >= 0) {
          W.stream(g, {0, 0, 0}, true);
          cars.v[hero.veh].p = g + vec3{0, 1.5f, 0};
          cars.v[hero.veh].v = {0, 0, 0};
        } else
          jumpTo(g, g.y + 3);
      }
    } else if (f % 900 == 899 && game.mode == Game::PLAY) {
      hero.cash = 5000;
      for (int &a : hero.ammo) a = 200;
      jumpTo({r.r(-1700, 1800), 0, r.r(-1300, 1000)}, 60);
    }

    const auto t0 = std::chrono::steady_clock::now();
    const View v = game.advance(F);
    game.mix();
    const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
    sum += ms;
    worst = std::max(worst, ms);
    if (jobs && missions.cur == f / per) started[f / per] = true;
    if (f % 30 == 0) game.draw(v, F, fb, PW, PH, 1);
    if (!audio && f % 6 == 0) check(sound(L, Rt), fmt("frame %d: sound is a number and not too loud", f));
    check(Game::fine(hero.p) && Game::fine(v.eye) && Game::fine(v.at), fmt("frame %d: player and camera are somewhere", f));
    if (f % 60 == 0) check(glGetError() == GL_NO_ERROR, fmt("frame %d: no OpenGL error", f));
  }
  if (audio) {
    stop = true;
    ear.join();
    check(clean, "sound is a number and not too loud");
  }
  if (jobs)
    for (int m = 0; m < DEF_N; m++) check(started[m], fmt("job %d (%s) starts", m, DEF[m].name));
  printf("%s seed %d: %d frames, update %.2f ms on average, %.1f ms at worst\n", mode.c_str(), seed, frames, sum / frames, worst);
  snd.stop();
  W.shut();
}

int main(int c, char **v) {
  setvbuf(stdout, nullptr, _IOLBF, 0);
  const std::string mode = c > 1 ? v[1] : "";
  if (mode == "saves")
    testSaves();
  else if (mode == "play" || mode == "jobs" || mode == "audio")
    testGame(mode, c > 2 ? atoi(v[2]) : 1, c > 3 ? (float)atof(v[3]) : mode == "jobs" ? 10 : 60);
  else {
    fprintf(stderr, "usage: harness saves | play [seed] [seconds] | jobs [seed] [seconds] | audio [seed] [seconds]\n");
    return 2;
  }
  printf("%s: %s\n", mode.c_str(), failures ? fmt("%d checks FAILED", failures).c_str() : "ok");
  return failures ? 1 : 0;
}
