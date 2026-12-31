// Headless checks for GRIDLOCK '02. No window opens, no sound plays and the player's save file is never touched.
//
//   harness saves                     save format: round trip, corrupted input, recovery on disk
//   harness looks [write]             New York's ordinary buildings are as looks_new_york.txt has them; write: make that file anew
//   harness looks 1 1 melbourne       Melbourne's have nothing that belongs to New York alone
//   harness looks 1 1 copy            nor have the houses of a map of one's own, and their shops have signs that there are
//   harness play  [seed] [seconds]    random key presses, with a jump to a random place every 15 s
//   harness drive [seed] [seconds]    the game's own driver steers the player round town, in every kind of vehicle
//   harness chase [seed] [seconds]    the same with the police after him, one star more every 12 s
//   harness jobs  [seed] [seconds]    a simple bot plays the twelve jobs in turn, for at most `seconds` each
//   harness audio [seed] [seconds]    random play with the radio and the mixer on threads of their own (for the thread sanitizer)
//   harness party [seed] [seconds] [players]   several players in one city: every second one drives far away, the others press random keys near the first
//   harness jobs [seed] [seconds] [players]    the same with several players in every job
//   harness race [seed] [seconds]              six players and every race: joining, driving, prizes
//   harness crew [seed] [seconds]              six players are asked to join one job
//   harness shops [seed] [seconds]               six players use pickups, tapes, the stall and the paint shops
//   harness dips [seed] [seconds]                six players, and the screen goes dark for several of them at once
//   harness solo [seed] [seconds]                six players and several jobs at once
//   harness early [seed] [seconds]               six players in a new game: jobs before their turn, repeats, and what the story counts
//   harness eyes [seed]                         three players: nobody vanishes, and no car of a job glides, where one of them looks
//   harness share [seed]                        six players: what everybody in a job can do for it, and nobody else
//   harness shifts [seed] [seconds]              the same, and what each does by himself: skate spots, a cab, police work
//   harness around [seed] [seconds] [players]  wreckage and pigeons around players who are far apart, and together
//   harness hunted [seed] [seconds] [players]  the same, and all but one are wanted by the police
//   harness levels [seed]                       level files: round trip, damaged ones, limits, undo
//   harness spot <text> <picture>               the spot of a snapshot (F12) once more: writes a PNG and lists what is there
//   harness sums [seed]                         digests of random maps; with `copy` of Melbourne. For comparing two versions, which have to print the same
//   harness under [seed]                        bridges of every height, and whoever walks or swims against them
//   harness water [seed]                        ponds of every depth and height, falls and puddles, with the keys of the editor
//   harness reshape [seed]                      a map is changed a thousand times while somebody rides across it, and all of it taken back
//   harness networks [seed] [maps] [seconds]    traffic and people on roads drawn at random
//   harness shapekeys [seed]                    land, roads and houses with the keys of the editor
//   harness streets [seed]                      streets of a copy of Melbourne are taken over, with traffic and trams, and decks changed
//   harness homes [seed]                        houses of a copy of Melbourne are changed and put down, with keys and without
//   harness trees [seed]                        the trees of a copy of Melbourne are moved, copied, sized and taken away, with keys and without
//   harness ambient [seed]                      effects, birds, people, cars and sounds that a level puts somewhere; also with `melbourne` and `fresh`
//   harness town [0 to 3] [port]                a host, two guests and somebody from another city make a map together, in real time
//   harness maps [seed] [times]                map files: Melbourne written and read again, and so many damaged ones
//   harness build [seed]                        a level changes round a player, who rides on what is taken away
//   harness placed [seed] [seconds] [empty]     cars and trams with a ramp and boxes in their way, or for comparison without
//   harness houses [seed]                       a level changes buildings: rules, collision, near and far, the keys of the editor
//   harness closed [seed]                       a wall across a street empties it, and it fills again without
//   harness leaps [seed]                        a stunt jump is made, taken into the level in the editor, and made again
//   harness calls                               somebody rings the police: who is sent, and who is not
//   harness repairs [seed]                      small faults that were found once, each looked at by itself
//   harness host [port] [seconds] [guests]     runs a city for others, in real time: see tests/net.sh
//   harness menu [port]                        every way through the page for playing with others
//   harness sizes                              the menus in every size, pages, map and stick with fingers
//   harness chat [port]                        the line that players write to each other with, and its limits
//   harness rubbish [seed] [seconds]           damaged messages are given to host and guest
//   harness guest [number] [port] [seconds]    joins it and presses random keys
//   harness together 0|1|2 [port] [seconds]    a host and two guests: one has his car painted, then all do a job and run a race
//   harness shaping [seed]                      land, roads and blocks of houses of 50 random maps, without the game
//   harness reshape [seed]                      a thousand changes to the map around a player who rides across it, and all of them taken back
//   harness networks [seed] [maps] [seconds]    traffic and walkers on roads drawn at random
//   harness building [seed]                     several people change one level: who may, who holds what, undo for each
//   harness decals [seed]                       what sticks to floors, walls and ceilings: files, limits, letters, the keys of the editor
//   harness own [seed]                          a level on a map that somebody has made: its files, the menu, starting, shifts
//   harness builders 0|1|2 [port]               the same over a network, a host and two guests: 500 changes, and the second guest comes in the middle
//
// A last argument `melbourne` plays there instead of in New York; `jobs` are then the eight quests, twice each.
//
// Seconds are simulated, at 60 pictures a second. The exit code is 0 when every check holds. tests/run.sh builds and runs all of it.
//
// With TRACE=file in the environment, a fingerprint of the world, the sound and the picture is written twice a second. The same program with the same seed
// always writes the same file, so two versions of the game can be compared exactly: see tests/compare.sh. Not for `audio`, whose threads keep no order.
//
// A last argument `fresh` plays on a new, nearly empty map instead (SIZE=metres in the environment, 512 without it), and MAP=small on a very small one.
// MAP=file.map plays on the map in that file. A last argument `copy` plays on a copy of Melbourne, as somebody makes it for a level.
//
// After everything else, --draw-every=600 draws a picture only every 600 ticks while a scene is played, not every 30, and --draw-size=quarter
// draws those pictures with a quarter of the width and height. So do the scenes that build with
// the editor. Every tick is still played, and pictures that a scene looks at are drawn in full.
// These two are for computers without a graphics chip, where a picture takes seconds. The game itself knows nothing of this.
//
// With --steady a scene that is played goes the same way every time: the city is loaded in a fixed order, not as the threads happen to finish. For CI, where a
// failure has to be one that can be repeated. Without it every run is a little different, and that finds more. A race is always steady.
//
// With MAP=1, Melbourne is written to a map file and read again before the scene begins. Everything has to be the same as without.
#include <map>
#include <set>
#define GAME_TEST
#include "../gridlock.cpp"
#ifdef GRIDLOCK_LINUX
#include <EGL/egl.h>
#include <EGL/eglext.h>
#endif

#ifdef GRIDLOCK_CITIES
#define CITY_TWO melbourne()
#else
#define CITY_TWO false
#endif

static int drawEvery = 30;  // ticks from one picture to the next while a scene is played: --draw-every
static float drawSize = 1;  // of such a picture: --draw-size
static bool steadily = false;  // the city is loaded in a fixed order: --steady
static int failures = 0;
static void check(bool ok, const std::string &what) {
  if (ok) return;
  if (++failures <= 20) printf("FAIL: %s\n", what.c_str());
}

// The map may be changed only while no thread builds a tile from it. The game waits for that (MapRoom::step); a test that goes past it has to as well.
static void tilesBuilt() {
  while (!W.still()) std::this_thread::sleep_for(std::chrono::milliseconds(1));
}
static bool replaceMap(CellMap to) {
  tilesBuilt();
  return mapRoom.replace(std::move(to));
}

static std::string testFolder() {
#ifdef _WIN32
  wchar_t temp[32768];
  const DWORD n = GetTempPathW((DWORD)std::size(temp), temp);
  if (!n || n >= std::size(temp)) return "";
  // PIDs are reused, and previous failures leave folders behind. Create exclusively; never reopen somebody else's fixture.
  const std::wstring prefix = std::wstring(temp, n) + L"gridlock-test-" + std::to_wstring(disk::self()) + L"-" +
                              std::to_wstring(std::chrono::steady_clock::now().time_since_epoch().count()) + L"-";
  for (int attempt = 0; attempt < 1024; attempt++) {
    const std::wstring path = prefix + std::to_wstring(attempt);
    if (!CreateDirectoryW(path.c_str(), nullptr)) {
      if (GetLastError() == ERROR_ALREADY_EXISTS) continue;
      return "";
    }
    const int bytes = WideCharToMultiByte(CP_UTF8, 0, path.data(), (int)path.size(), nullptr, 0, nullptr, nullptr);
    if (!bytes) return "";
    std::string out((size_t)bytes, 0);
    if (!WideCharToMultiByte(CP_UTF8, 0, path.data(), (int)path.size(), &out[0], bytes, nullptr, nullptr)) return "";
    for (char &c : out)
      if (c == '\\') c = '/';
    return out;
  }
  return "";
#else
  char temp[] = "/tmp/gridlock-test-XXXXXX";
  return mkdtemp(temp) ? temp : "";
#endif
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
#ifdef GRIDLOCK_LEVELS
// A level has a saved game of its own: nothing gets from there into the normal one, or the other way, apart from the options the first time.
static void testLevelSave(const std::string &dir, SaveData game) {
  game.gain = 4, game.shake = false;
  const std::string normal = Saves::text(game), usual = dir + "/" + Saves::file();
  check(Saves::write(dir, Saves::file(), normal), "the normal game can be written");
  gLevel.on = true, gLevel.id = 0xabc;
  const std::string file = dir + "/" + Saves::file();
  check(file == dir + "/levels/0000000000000abc.save.txt", "it is named after the level: " + file);
  Saves s;
  s.open(dir);
  check(s.held.cash == SaveData().cash && !s.held.begun(), "a level begins like a new game");
  check(s.held.gain == 4 && !s.held.shake, "with the options he has");
  SaveData q = s.held;
  q.jobs = 1, q.cash = 777, q.guns = 7, q.gain = 1, q.own = {1003, 1017};
  check(Saves::write(dir, Saves::file(), Saves::text(q)), "the game in a level can be written");
  Saves again;
  again.open(dir);
  check(again.held.cash == 777 && again.held.own == q.own && again.held.gain == 1, "and goes on where it was");
  SaveData odd;
  check(Saves::parse("jobs 0\ncash 5\nseconds 9\nlevel_tapes 1017 3 1003 1017 -5 1e30 1004.5 x\nend\n", odd) && odd.own == std::vector<int>({1003, 1017}),
        "numbers that no tape can have are left out");
  gLevel.on = false;
  check(slurp(usual) == normal, "the normal game is the same byte for byte");
  check(Saves::text(q).find("level_tapes") == std::string::npos, "and knows nothing of a level");
  Saves back;
  back.open(dir);
  check(back.held.cash == game.cash && slurp(usual) == normal, "also after it has been opened again");
  gLevel = Level();
  disk::drop(file);
  remove((dir + "/levels").c_str());
}
#endif
static void testSaves() {
  SaveData game;
  game.cash = 1234;
#ifdef GRIDLOCK_CITIES
  game.quests[3] = 2;
#endif
  game.jobs = 7;
  game.secs = 99;
  game.rides = {{VK_SPORT, 0xff00ff}};
  game.skated = {"A LEDGE"};
  const std::string good = Saves::text(game);
  SaveData back;
  check(Saves::parse(good, back), "a good save is recognised");
  check(Saves::text(back) == good, "a good save comes back word for word");
  const size_t from = good.find("menu_size"), to = good.find('\n', from);
  check(from != std::string::npos, "the size of the menus is in it");
  for (auto &q : {std::pair<const char *, int>{"menu_size 5", 10}, {"menu_size 999", 300}, {"", 100}}) {  // too small, too large, and a save from before
    SaveData o;
    Saves::parse(good.substr(0, from) + q.first + good.substr(to), o);
    check(o.size == q.second, fmt("'%s' is read as %d", q.first, o.size));
  }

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
        s.insert(p, std::to_string((Big)r.next() * (r.chance(.5f) ? -1 : 1)));
    }
    SaveData a, b;
    Saves::parse(s, a);
    const std::string t = Saves::text(a);
    Saves::parse(t, b);
    check(Saves::text(b) == t, fmt("corrupted save %d settles after one reading", n));
    check(a.cash >= 0 && a.weapon >= 0 && a.weapon < WP_N && a.pick >= 0 && (a.pick == 0 || a.pick < (int)a.rides.size()),
          fmt("corrupted save %d stays in range", n));
  }

  const std::string tmp = testFolder();
#ifdef _WIN32
  const char *const nowhere = "?/nowhere";  // no name may have a question mark in it
#else
  const char *const nowhere = "/dev/null/nowhere";
#endif
  if (tmp.empty()) {
    check(false, "a temporary folder can be made");
    return;
  }
  const std::string other = testFolder();
  check(!other.empty() && other != tmp, "test folders are separate even in the same process");
#ifdef _WIN32
  if (!other.empty() && other != tmp) RemoveDirectoryW(disk::wide(other).c_str());
#else
  if (!other.empty() && other != tmp) rmdir(other.c_str());
#endif
#ifdef GRIDLOCK_CITIES
  const std::string name = Saves::file(), aside = Saves::damaged();
#else
  const std::string name = "save.txt", aside = "save.bad.txt";
#endif
  const std::string dir = tmp, file = dir + "/" + name, bad = dir + "/" + aside;
  auto load = [&](const std::string &text) {
    disk::drop(bad);
    check(Saves::write(dir, name, text), "the save can be written");
    Saves s;
    s.open(dir);
    return s.held;
  };
  check(load(good).cash == 1234 && slurp(bad).empty(), "a good save loads and leaves no backup");
  const std::string half = good.substr(0, good.size() / 2);
  check(load(half).cash == 1234 && slurp(bad) == half, "a truncated save keeps what it can and is backed up");
  check(load("garbage").cash == SaveData().cash && slurp(bad) == "garbage" && slurp(file).empty(), "garbage is put aside");
  check(!Saves::write(nowhere, "save.txt", good), "an impossible folder is reported");
#ifdef GRIDLOCK_LEVELS
  testLevelSave(dir, game);
#endif
  disk::drop(file);
  disk::drop(bad);
#ifdef _WIN32
  RemoveDirectoryW(disk::wide(tmp).c_str());
#else
  rmdir(tmp.c_str());
#endif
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
  o.add(missions.job.cur), o.add(missions.job.st), o.add(missions.done), o.add(missions.job.t);
  for (float n : missions.job.num) o.add(n);
}

// ---- the running game --------------------------------------------------------
static const int PW = 960, PH = 540;
static bool openGL(GLuint &fb) {
#ifdef _WIN32
  SDL_SetMainReady();
  if (!SDL_Init(SDL_INIT_VIDEO)) return false;
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 4);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 1);
  SDL_Window *w = SDL_CreateWindow("harness", 64, 64, SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
  if (!w || !SDL_GL_CreateContext(w) || loadGL()) return false;
#elif defined(GRIDLOCK_LINUX)  // straight from Mesa, without a screen; where there is no graphics chip the processor draws
  const EGLDisplay d = eglGetPlatformDisplay(EGL_PLATFORM_SURFACELESS_MESA, EGL_DEFAULT_DISPLAY, nullptr);
  const EGLint at[] = {EGL_CONTEXT_MAJOR_VERSION, 4, EGL_CONTEXT_MINOR_VERSION, 1,
                       EGL_CONTEXT_OPENGL_PROFILE_MASK, EGL_CONTEXT_OPENGL_CORE_PROFILE_BIT, EGL_NONE};
  if (!eglInitialize(d, nullptr, nullptr) || !eglBindAPI(EGL_OPENGL_API)) return false;
  const EGLContext cx = eglCreateContext(d, EGL_NO_CONFIG_KHR, EGL_NO_CONTEXT, at);
  if (cx == EGL_NO_CONTEXT || !eglMakeCurrent(d, EGL_NO_SURFACE, EGL_NO_SURFACE, cx)) return false;
#else
  const CGLPixelFormatAttribute at[] = {
      kCGLPFAOpenGLProfile, (CGLPixelFormatAttribute)kCGLOGLPVersion_GL4_Core, kCGLPFAAccelerated, kCGLPFAColorSize, (CGLPixelFormatAttribute)24,
      (CGLPixelFormatAttribute)0};
  CGLPixelFormatObj pf = nullptr;
  CGLContextObj cx = nullptr;
  GLint n = 0;
  if (CGLChoosePixelFormat(at, &pf, &n) || !pf || CGLCreateContext(pf, nullptr, &cx)) return false;
  CGLDestroyPixelFormat(pf);
  CGLSetCurrentContext(cx);
#endif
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
      const int old = c ? c->id : -1;
      jumpTo(p, p.y + 1);
      cars.remove(old);  // or he would leave one at every jump, and in the end there is no slot for the next
      for (auto &o : cars.v)
        if (o.on && !o.mission && !isPlayer(o.driver) && len(o.p - p) < 9) cars.remove(o.id);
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
// after a while; LAST is the last stage of each job in Job::script.
struct JobBot {
  int stage = -1;
  float t = 0, total = 0;
  int job = -1;
  uint32_t seen[DEF_N] = {}, skipped[DEF_N] = {};
  void step(int f, float dt) {
    if (game.mode != Game::PLAY || missions.job.cur < 0) return;
    const int m = missions.job.cur;
    seen[m] |= 1u << missions.job.st;
    t = missions.job.st == stage && m == job ? t + dt : 0;
    total = m == job ? total + dt : 0;
    job = m;
    stage = missions.job.st;
    if (f % 30 == 0) gSeat->in.hit[K_OK] = true;
    gSeat->hero.hp = 1;
    if (gSeat->hero.heat > 0 && t > 8) police.clear();
    if (missions.job.talking() || places.busy() || game.mode != Game::PLAY || f % 90 != 45) return;
    const int want = missions.job.pull;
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
      skipped[m] |= 1u << missions.job.st;
      if (missions.job.st < LAST[m] && total < 70)  // one job goes back to its first stage until the stunt works
        missions.job.next();
      else
        missions.job.pass();
    }
  }
};
#ifdef GRIDLOCK_CITIES
// What the seed decides: the same again for the same seed, something else for another, and always places that can be reached.
static void testPlans() {
  int same = 0, all = 0;
  for (int s = 0; s < 12; s++)
    for (int q = 0; q < QUEST_N; q++) {
      missions.seed = 1 + s * 7717;
      const QuestPlan a = missions.questPlan(q, s % 3), b = missions.questPlan(q, s % 3);
      const std::string at = fmt("quest %d (%s), seed %u", q, QUESTS[q].name, missions.seed);
      check(!a.at.empty() && a.at.size() == b.at.size() && a.time == b.time && a.pick == b.pick && a.col == b.col, at + " is drawn alike twice");
      for (size_t i = 0; i < a.at.size() && i < b.at.size(); i++) check(len(a.at[i] - b.at[i]) == 0, at + " has the same places twice");
      missions.seed++;
      const QuestPlan c = missions.questPlan(q, s % 3);
      all++;
      same += len(a.at[0] - c.at[0]) < 1 && a.at.size() == c.at.size();
      vec3 last = missions.post[q];
      for (vec3 p : a.at) {
        check(q == Q_SKATE || gMap.route(last, p).size() > 1, at + " can be driven");
        check(len2(flat(p)) < 1000 * 1000 && waterY(p.x, p.z) < p.y, at + " stays in town and dry");
        last = p;
      }
    }
  check(same * 5 < all, fmt("other seeds, other places (%d of %d alike)", same, all));
  missions.seed = SaveData().seed;
}
// Plays the quests: walks up to whoever has one, listens, gets into the car it needs and steers it with the keys. On foot he appears where he is sent, and
// points on the skateboard are given to him.
struct QuestBot {
  Pilot ai;
  int q = 0, round = 0, stage = -1, lifts[QUEST_N][2] = {}, tries[QUEST_N][2] = {};
  float t = 0, still = 0, total = 0, took[QUEST_N][2] = {};
  uint32_t seen[QUEST_N] = {};
  bool busy = false;
  int flop = 0;
  vec3 was;
  std::vector<vec3> plan;
  bool over() const { return round > 1; }
  static Job &running() {  // with several players it is not always the first one
    for (Job &j : missions.jobs)
      if (j.cur >= 0) return j;
    return missions.job;
  }
  void step(int f, float dt) {
    if (over() || game.mode != Game::PLAY) return;
    for (bool &d : gSeat->in.down) d = false;
    total += dt;
    if (missions.quests[q] > round) {
      took[q][round] = total;
      total = 0;
      if (++q == QUEST_N) q = 0, round++;
      return;
    }
    gSeat->hero.hp = 1;
    if (const bool now = running().cur >= 0; now != busy) {
      if ((busy = now)) tries[q][round]++;
      stage = -1;
    }
    if (running().talking() && f % 20 == 0) gSeat->in.hit[K_OK] = true;
    if (running().talking() || places.busy() || gSeat->hero.dead || gSeat->hero.busted) return;
    if (missions.invitation.m >= 0) return;
    if (running().cur < 0) {
      if (flop == 1) flop = 2;
      if (flop == 2) {  // T starts the one he bungled again, the same as it was
        gSeat->in.hit[K_T] = true;
        flop = 3;
        return;
      }
      if (f % 90 != 45 || missions.my().restT > 0) return;
      check(missions.questOpen(q), fmt("quest %d is on offer in its turn", q));
      const vec3 p = missions.post[q] + yawDir(missions.postYaw[q]) * 1.5f;
      jumpTo(p, p.y + .5f);
      gSeat->hero.v = {0, 0, 0};
      gSeat->in.hit[K_ACT] = round > 0 || gTaken > 1;
      return;
    }
    if (running().st != stage) {
      t = still = 0;
      ai.reset();
    }
    stage = running().st;
    seen[q] |= 1u << stage;
    t += dt;
    if (flop < 2 && stage == 1) {  // the first one is left to go cold on purpose
      if (!flop++) plan = running().plan.at;
      running().num[0] = 0;
      if (running().cur < 0) flop = 2;
      return;
    }
    if (flop == 3) {
      flop = 4;
      const Job &j = running();
      check(j.quest == q && j.plan.at.size() == plan.size() && len(j.plan.at.back() - plan.back()) == 0, "a second try is the same quest again");
    }
    if (gSeat->hero.heat > 0 && t > 8) police.clear();
    Vehicle *c = ride();
    if (!c) {
      if (f % 90 != 45) return;
      const int want = running().pull;
      if (want >= 0 && cars.v[want].on && !cars.v[want].wrecked) {
        W.stream(cars.v[want].p, {0, 0, 0}, true);
        gSeat->player->enter(want);
      } else if (q == Q_SKATE && stage == 2)
        gSeat->sk8->score += 700;
      else if (gSeat->dash.goalOn) {
        jumpTo(gSeat->dash.goal, gSeat->dash.goal.y + 1);
        if (q == Q_SKATE) gSeat->player->toBoard();
      }
      return;
    }
    if (!gSeat->dash.goalOn) return;
    const vec3 g = gSeat->dash.goal;
    const float D = len(flat(g - c->p));
    const bool chase = q == Q_THIEF && stage == 3, race = q == Q_RACE && stage == 3;
    if (race && tries[q][round] > 1)  // he drives no better than they do: after a defeat they are tired
      for (auto &o : running().race.foe) o.top = std::min(o.top, 11.f);
    VehCtl w = ai.drive(*c, g, {0, 0, 0}, chase || race ? 26 : 15, true, dt);
    if (!chase && !race && D < 5) w = VehCtl(), w.hand = true;
    bool *d = gSeat->in.down;
    d[K_UP] = w.thr > .1f, d[K_DOWN] = w.brk > .15f || w.thr < -.1f, d[K_LEFT] = w.steer < -.12f, d[K_RIGHT] = w.steer > .12f, d[K_OLLIE] = w.hand;
    if (chase && f % 60 == 0 && t > 60 && running().veh(1)) running().veh(1)->health -= .03f;  // he gets tired of it
    still = len(c->v) < 1 ? still + dt : 0;
    if (f % 900 == 0) {
      if (len2(c->p - was) < 100) still = 9;  // to and fro, and no further
      was = c->p;
    }
    if (still > 7 || c->wrecked) {  // wedged
      lifts[q][round]++;
      still = 0;
      float yaw = c->yaw();
      vec3 p;
      if (ai.at + 1 < ai.path.size()) {  // A straight jump towards the goal can cross onto the opposing lane and send a bus back into the same jam.
        p = ai.path[ai.at];
        float left = 25;
        for (size_t i = ai.at + 1; i < ai.path.size(); i++) {
          const vec3 e = ai.path[i] - p;
          const float L = len(flat(e));
          if (L < .001f) continue;
          yaw = atan2f(e.z, e.x);
          if (L >= left) {
            p += e * (left / L);
            break;
          }
          p = ai.path[i], left -= L;
        }
      } else p = missions.kerbSide(g, &yaw);
      W.stream(p, {0, 0, 0}, true);
      c->p = {p.x, W.ground(p.x, p.z, p.y + .5f).y + .3f, p.z};
      c->q = qaxis({0, 1, 0}, -yaw);  // A lifted bus cannot turn round in a narrow lane; put it along that lane, upright.
      c->v = c->w = {0, 0, 0};
      was = c->p;
      ai.reset();
    }
  }
};
#endif
// Melbourne without people or traffic would pass every other check.
struct Census {
  int people = 0, cars = 0, moving = 0, looks = 0;
  void look() {
    int p = 0, c = 0, m = 0;
    for (auto &n : life.npc) p += n.on && len2(n.p - gSeat->hero.p) < 150 * 150;
    for (auto &a : traffic.ag)
      if (a.on) c++, m += a.v > 1;
    people += p, cars += c, moving += m, looks++;
  }
};
#ifdef GRIDLOCK_CITIES
// The trams of Melbourne keep going, keep apart and keep to the lights.
struct TramWatch {
  struct Was {
    float s = 0, v = 0, still = 0;
    int run = 0;
  };
  std::vector<Was> was;
  float way = 0, longest = 0;
  int touches = 0, reds = 0, leaps = 0, turns = 0, bad = 0;
  void look(float dt) {
    was.resize(trams.t.size());
    for (size_t i = 0; i < was.size(); i++) {
      const Trams::Tram &q = trams.t[i];
      Was &w = was[i];
      const TramRun &r = tramLines()[q.line].run[q.run];
      if (!Game::fine(q.p) || q.s < TRAM_L - .1f || q.s > r.len - TRAM_L + .1f) bad++;
      for (size_t j = 0; j < i; j++) {
        const Trams::Tram &o = trams.t[j];
        bool hit = false;
        for (float a = -5.7f; a <= 5.7f; a += 1.9f)
          for (float b = -5.7f; b <= 5.7f; b += 1.9f) hit |= len(q.p + q.f * a - o.p - o.f * b) < 2 * TRAM_W;
        touches += hit;
      }
      if (w.run != q.run) {
        turns += w.s > 0;
      } else if (w.s > 0) {
        way += q.s - w.s;
        leaps += q.s < w.s || q.s - w.s > 1;
        for (auto &j : r.node) reds += w.s + TRAM_L <= j.line + .4f && q.s + TRAM_L > j.line + .4f && gMap.light(j.id, j.phase, gTime) == SG_RED;
      }
      // whoever stands on the track holds one up for as long as he likes
      const bool held = q.foe == Traffic::WALKER || (gSeat->hero.veh >= 0 && q.foe == 1000 + gSeat->hero.veh) || !trams.power;
      w.still = q.v > .1f || held ? 0 : w.still + dt;
      longest = std::max(longest, w.still);
      w.s = q.s, w.run = q.run;
    }
  }
  void report(float seconds) const {
    printf("trams: %.0f m each, %d turned round, longest stand %.0f s\n", way / std::max<size_t>(1, was.size()), turns, longest);
    check(was.size() == TRAM_N && !bad, "the trams are on their tracks");
    check(!touches, fmt("trams keep apart (%d)", touches));
    check(!reds, fmt("trams stop at red (%d)", reds));
    check(!leaps, fmt("trams do not jump (%d)", leaps));
    if (seconds >= 60) check(way / was.size() > seconds, "the trams get on");
  }
};
#endif
// The others at the party. The one at this screen drives as well, so that everybody he meets is met by somebody else too.
struct Guests {
  Chauffeur chauffeur[SEATS];
  int loose[SEATS] = {};  // pictures in a row in which he sat in something without driving it: one that has thrown him off keeps him for a tick
  float around[SEATS] = {}, people[SEATS] = {}, hurt = 0;
  int looks = 0, ends = 0, chased[SEATS] = {}, wantedFor[SEATS] = {}, mostCars = 0, mostMen = 0;
  bool hunted = false;  // everybody is wanted, each for a different number of stars, player 1 for nothing
  bool wasOver[SEATS] = {};
  static bool drives(const Seat &s) { return s.no() % 2 == 0; }
  void arrive(int players) {
    for (int i = 0; i < SEATS; i++) chauffeur[i].kind = i * 2;  // so that some of them soon ride a motorbike
    while (gTaken < players) check(sitDown(gSeat->hero.p + turned({1, 0, 0}, (float)gTaken) * 6.f), "there is a seat for everybody");
  }
  void step(int f, Rng &r, float dt) {
    for (Seat &s : seats()) {
      const Turn turn(s);
      const bool over = s.hero.dead || s.hero.busted;
      ends += over && !wasOver[s.no()];
      wasOver[s.no()] = over;
      if (drives(s)) {
        if (!over && s.hero.mode != PM_ENTER) chauffeur[s.no()].step(r, dt);
      } else {
        if (f % 12 == 0) press(r);
        if (f % 1200 == 1199) jumpTo(gSeats[0].hero.p, gSeats[0].hero.p.y + 4);  // back to the first one
      }
      if (hunted) {
        const int stars = s.no() == 1 ? 0 : 1 + s.no() * 3 % 5;
        if (!stars && s.hero.heat > 0) police.clear();
        if (stars && !over && f > 300) police.wantAtLeast((float)stars);
        if (s.hero.hp < .3f && s.no() % 3) s.hero.hp = 1;  // two out of three do not die
      }
      if (!s.front()) s.viewer.look = yawDir(s.hero.yaw) + vec3{0, -.1f, 0};
    }
  }
  void look(int f) {
    int in[VEH_MAX] = {};
    for (const Seat &s : seats()) {
      const std::string who = fmt("frame %d: player %d ", f, s.no());
      check(Game::fine(s.hero.p) && Game::fine(s.hero.v), who + "is somewhere");
      check(tileReady(s.hero.p), who + "has ground under him");
      if (s.hero.riding()) {
        const Vehicle &c = cars.v[s.hero.veh];
        int &n = loose[s.no()];
        n = c.on && c.driver == s.driver() ? 0 : n + 1;
        check(n < 3, who + fmt("drives his own vehicle: slot %d is %s, driver %d", s.hero.veh, c.on ? "on" : "off", c.driver));
        check(!in[s.hero.veh]++, who + "is alone at the wheel");
      } else
        loose[s.no()] = 0;
    }
    if (f % 120 != 119) return;
    looks++;
    int cars_ = 0, men = 0;
    for (auto &u : police.u) cars_ += u.on;
    for (auto &a : police.a) men += a.on;
    mostCars = std::max(mostCars, cars_);
    mostMen = std::max(mostMen, men);
    for (const Seat &s : seats()) {
      if (s.hero.heat <= 0) continue;
      wantedFor[s.no()]++;
      bool any = false;
      for (auto &u : police.u) any |= u.on && u.law && u.prey == s.no() && u.crew > 0 && len(cars.v[u.car].p - s.hero.p) < 200;
      for (auto &a : police.a) any |= a.on && !a.out && a.role != AR_THUG && a.prey == s.no() && len(a.p - s.hero.p) < 100;
      chased[s.no()] += any;
    }
    for (const Seat &s : seats()) {
      for (auto &a : traffic.ag) around[s.no()] += a.on && len(flat(a.p - s.hero.p)) < 150;
      for (int i = 0; i < NPC_N; i++) people[s.no()] += life.npc[i].on && len(flat(life.npc[i].p - s.hero.p)) < 80;
    }
  }
  void report() const {
    for (const Seat &s : seats())
      if (looks >= 25) check(around[s.no()] > 8 * looks && people[s.no()] > 3 * looks, fmt("player %d has people and traffic around him", s.no()));
    for (const Seat &s : seats())
      printf("player %d, %s: on average %.0f cars and %.0f people around him\n", s.no(), drives(s) ? "driving" : "on foot", around[s.no()] / std::max(1, looks),
             people[s.no()] / std::max(1, looks));
    printf("arrested or killed %d times; at most %d police cars and %d officers\n", ends, mostCars, mostMen);
    if (!hunted) return;
    for (const Seat &s : seats()) {
      const int n = s.no();
      printf("player %d: wanted for %d s, somebody after him for %d s\n", n, wantedFor[n] * 2, chased[n] * 2);
      if (n == 1)
        check(!wantedFor[n], "whoever has done nothing is not wanted for what the others do");
      else if (wantedFor[n] > 10)
        check(chased[n] * 2 > wantedFor[n], fmt("the police come for player %d", n));
    }
  }
};
// Six players and one job for all: who may propose it, who gets in, where they are taken, who is paid, and when it fails.
struct CrewTest {
  int stage = 0, m = 0;
  float t = 0;
  long cash[SEATS] = {};
  vec3 was[SEATS];
  static vec3 where(int m) { return melbourne() ? missions.post[m] + yawDir(missions.postYaw[m]) * 1.5f : DEF[m].at + yawDir(DEF[m].yaw) * 1.5f; }
  static void put(int k, vec3 p) {
    const Turn turn(gSeats[k]);
    jumpTo(p, p.y + 1);
    gSeat->hero.v = {0, 0, 0};
  }
  static void press(int k, int key) { gSeats[k].in.hit[key] = true; }
  void next() { stage++, t = 0; }
  Job *his = &missions.job;  // the shared one, or the last there was
  void step(float dt) {
    if (Job *j = missions.shared()) his = j;
    if (game.mode != Game::PLAY) return;
    t += dt;
    for (Seat &s : seats()) s.hero.hp = s.hero.dead ? s.hero.hp : 1;
    const bool asked = missions.invitation.m >= 0;
    switch (stage) {
      case 0:  // player 1 stands beside whoever has the job, and is wanted
        m = melbourne() ? 0 : 1;
        if (!melbourne()) missions.done |= 1, missions.told |= 3;
        put(1, where(m));
        for (auto &w : missions.worker) w.restT = 0;
        next();
        break;
      case 1:
        gSeats[1].hero.heat = 1;
        press(1, K_ACT);
        check(!asked, "whoever is wanted cannot propose a job");
        if (t > 1) next();
        break;
      case 2: {
        const Turn turn(gSeats[1]);
        police.clear();
        put(1, where(m));
        next();
        break;
      }
      case 3:
        if (t > .5f) press(1, K_ACT);
        if (asked) {
          check(missions.invitation.m == m && missions.invitation.yes == 2, "the one who proposes it is in");
          check(his->cur < 0, "it does not begin at once");
          gSeats[3].hero.heat = 1;
          next();
        }
        check(t < 5, "a job can be proposed");
        break;
      case 4:  // 2 and 5 accept, 3 is wanted, 4 says nothing, 0 changes his mind
        if (t - dt <= 0)
          for (int k : {0, 2, 3, 5}) press(k, K_T);
        gSeats[3].hero.heat = t < 6 ? 1 : gSeats[3].hero.heat;
        if (t > 1) {
          check(missions.invitation.yes == 0b100111, "those who accept are in, whoever is wanted is not");
          check(gSeats[4].dash.tip.find("T: join") != std::string::npos &&
                    gSeats[3].dash.tip.find("Lose the police") != std::string::npos, "everybody is told what to do");
          press(0, K_T);
          next();
        }
        break;
      case 5:
        if (t - dt <= 1 && t > 1) gSeats[5].hero.heat = 2;  // too late for 5
        if (t > 6) {
          const Turn turn(gSeats[3]);
          police.clear();
          press(3, K_T);  // 3 has lost them
          next();
        }
        break;
      case 6:
        if (asked) {
          if (t > .2f) check(missions.invitation.yes == 0b001110, "an acceptance is void once he is wanted, and good once he is not");
          check(his->cur < 0, "nothing begins before the countdown ends");
          for (Seat &s : seats()) was[s.no()] = s.hero.p;
          check(t < 31, "the countdown ends");
          break;
        }
        check(his->cur >= 0 && his->crew == 0b001110, "it begins with those who have accepted");
        check(t > 15, "everybody has had time to answer");
        for (Seat &s : seats()) {
          cash[s.no()] = s.hero.cash;
          const float D = len(flat(s.hero.p - where(m)));
          if (his->in(s))
            check(D < 14 && s.hero.mode == PM_FOOT && tileReady(s.hero.p), fmt("player %d is taken to the start (%.0f m)", s.no(), D));
          else
            check(len(s.hero.p - was[s.no()]) < 3, fmt("player %d stays where he is", s.no()));
        }
        next();
        break;
      case 7:  // no second shared job beside it; all of the crew know what to do, and nobody else
        if (t > 3) {
          const Turn turn(gSeats[0]);
          missions.propose(melbourne() ? 1 : 0);
          check(missions.invitation.m < 0, "there is one shared job at a time");
          for (const Seat &s : seats())
            check(s.dash.task.empty() == !his->in(s), fmt("player %d %s", s.no(), his->in(s) ? "is told the task" : "is left alone"));
          next();
        }
        break;
      case 8: {  // 3, who did not propose it, does the work
        const Dash &d = gSeats[3].dash;
        if (melbourne() && his->cur >= 0) {
          if ((int)(t / dt) % 40 == 0 && d.goalOn) put(3, d.goal);
          check(t < 60, "one of the others can finish it");
          break;
        }
        if (his->cur >= 0 && t > 1) {
          if (Vehicle *c = his->veh(0)) {
            const Turn turn(gSeats[3]);
            if (gSeat->hero.veh < 0) gSeat->player->enter(c->id);
          } else if (d.goalOn)
            put(3, d.goal);
          if (his->st < 2) {
            check(t < 30, "one of the others can take the car that the job is about");
            break;
          }
          check(his->boss == 3, "the job follows whoever sits in its car");
          const Turn turn(gSeats[his->boss]);
          his->pass();
        }
        if (his->cur < 0) next();
        break;
      }
      case 9: {
        const long paid = gSeats[1].hero.cash - cash[1];
        for (const Seat &s : seats())
          check(his->in(s) ? s.hero.cash - cash[s.no()] == paid && paid > 0 : s.hero.cash == cash[s.no()],
                fmt("player %d gets what is due to him", s.no()));
        const Turn turn(gSeats[2]);
        for (auto &w : missions.worker) w.restT = 0;
        for (Seat &s : seats()) s.hero.heat = 0;
        missions.propose(melbourne() ? 0 : 1);
        for (int k : {0, 1, 3, 4, 5}) press(k, K_T);
        next();
        break;
      }
      case 10:  // when all have accepted there is nothing to wait for
        check(t < 5, "it begins early when everybody is in");
        if (his->cur < 0) break;
        check(his->crew == 0b111111, "all six are in");
        next();
        break;
      case 11:  // they are lost one by one
        for (Seat &s : seats())
          if (t > 1 + s.no() && !s.hero.dead && his->in(s) && his->cur >= 0) {
            check(his->cur >= 0, "it goes on while one of them stands");
            s.hero.hurt(9);
            break;
          }
        if (his->cur < 0) {
          check(t > 5.9f, fmt("it fails when the last one is down (after %.1f s)", t));
          next();
        }
        check(t < 12, "it fails when nobody is left");
        break;
      default: break;
    }
  }
};
// Six players and every race of the city: who gets a place, when it begins, and who is paid how much.
struct RaceTest {
  enum { FULL, TWO, ALONE, KEPT, WAYS };  // all places taken; two and the clock runs out; nobody else; the one who asked is wanted when the others come
  int n = 0, stage = 0, by = 0, m = 0, turns = 0, wins = 0;
  float t = 0, still[SEATS] = {}, raced = 0, idle[SEATS] = {};  // idle: seconds since he last got away from where he was
  int gate[SEATS] = {}, failed[SEATS] = {}, passed[SEATS] = {};  // failed: the gate he had to be fetched back from, passed: the one he makes for
  std::set<std::pair<int, int>> carried, reached;  // race and gate: where somebody was set down behind a jam, and where somebody drove, a player or the computer
  uint32_t ran = 0;
  long cash[SEATS] = {};
  uint32_t fell = 0;  // killed or arrested since they were asked, or wanted once they had said yes
  uint32_t said = 0;  // who has said yes
  int again = 0, place[SEATS] = {}, lifts = 0, idler = -1, walker = -1, victim = -1;
  bool died = false, walked = false, back = false;
  vec3 from[SEATS], was[SEATS];
  Pilot ai[SEATS];
  Race::Foe rider[SEATS];
  static int count() { return melbourne() ? 5 : 10; }  // these take longer
  static int which(int n) {
    static const int NY[] = {100, 101, 102, 103, 104, 4, 9, 104, 103, 104};
    return melbourne() ? (int)Q_RACE : NY[n];
  }
  bool over() const { return n >= count(); }
  void next() { stage++, t = 0; }
  void drive(Seat &s, float dt) {
    const Turn turn(s);
    const int k = s.no();
    for (bool &d : s.in.down) d = false;
    Vehicle *c = ride();
    const Race::Racer *q = missions.job.racer();
    if (!c || !q || !s.dash.goalOn || k == idler) return;
    if (k == walker && !walked && (q->at > 1 || missions.job.race.t > 30)) {  // he is thrown off and does not go back. Some never reach the first gate
      walked = true;
      c->driver = DR_NONE;
      jumpTo(c->p + c->right() * 25, c->p.y + 2);
      return;
    }
    if (k == victim && !died && (q->at > 1 || missions.job.race.t > 30)) {  // the same goes for him
      died = true;
      s.hero.hurt(9);
      return;
    }
    if (m == PIT) {  // the pilot looks for streets; here the game's own rider holds the bars
      missions.job.dirt(*c, rider[k], 13, dt);
      const VehCtl w = c->in;
      bool *d = s.in.down;
      d[K_UP] = w.thr > .1f, d[K_DOWN] = w.brk > .15f, d[K_LEFT] = w.steer < -.12f, d[K_RIGHT] = w.steer > .12f;
      return;
    }
    const VehCtl w = ai[k].drive(*c, s.dash.goal, {0, 0, 0}, 26, true, dt);
    bool *d = s.in.down;
    d[K_UP] = w.thr > .1f, d[K_DOWN] = w.brk > .15f || w.thr < -.1f, d[K_LEFT] = w.steer < -.12f, d[K_RIGHT] = w.steer > .12f;
    still[k] = len(c->v) < 1 ? still[k] + dt : 0;
    idle[k] += dt;
    if (gate[k] != q->at || len(flat(c->p - was[k])) > 40) gate[k] = q->at, was[k] = c->p, idle[k] = 0;  // not how near the gate is: the road may lead away from it first
    // wedged, or going to and fro in a jam: a person would find a way out
    if (still[k] > 6 || idle[k] > 30) {
      still[k] = idle[k] = 0;
      gate[k] = -1;
      lifts++;
      Race::Racer &me = *missions.job.racer();
      if (failed[k] == me.at && me.at < missions.job.race.last())  // the jam is still there: he goes round it, and starts again from the gate behind it
        carried.insert({m, me.at}), passed[k] = ++me.at;
      else
        failed[k] = me.at;
      const vec3 at = c->p;
      for (const Vehicle &o : cars.v)  // what has hemmed him in would do so again
        if (o.on && !o.mission && !Player::anyone(o.id) && len(o.p - at) < 40) cars.remove(o.id);
      gSeat->player->toFoot(at, c->yaw());  // the game does it only with those on foot, and then takes the old car away
      missions.job.raceAgain(me);
      ai[k].reset();
    }
  }
  void step(float dt) {
    if (over() || game.mode != Game::PLAY) return;
    t += dt;
    const int way = n % WAYS;
    const Missions::Invitation &ask = missions.invitation;
    if (stage) for (Seat &s : seats())
        if (!s.hero.dead && !s.hero.busted) s.hero.hp = 1;
    auto T = [](int k) { gSeats[k].in.hit[K_T] = true; };
    for (const Seat &s : seats())
      if (s.hero.dead || s.hero.busted || (way != KEPT && said >> s.no() & 1 && s.hero.heat > 0)) fell |= 1u << s.no();
    if (stage == 2 && ask.m >= 0) said |= ask.yes;
    if (stage == 2 && missions.job.cur < 0 && (fell || (ask.m < 0 && t > 1))) {  // run over or reported while he waited in the road: once more
      check(fell, "it is called off for a reason only");
      check(++again < 8, "they can be asked in peace");
      missions.invitation = Missions::Invitation();
      stage = 0;
      return;
    }
    switch (stage) {
      case 0: {
        for (const Seat &s : seats())
          if (s.hero.dead || s.hero.busted) return;
        m = which(n);
        by = 1 + n % 4;
        if (!melbourne()) missions.done = m < 100 ? 0xfff & ~(1 << m) : 0xfff, missions.told = 0xfff;
        if (melbourne())
          for (int &q : missions.quests) q = std::max(q, 1);
        const Turn turn(gSeats[by]);
        for (Seat &s : seats()) {
          const Turn his(s);
          police.clear();
        }
        const vec3 p = m >= 100 ? raceDef(m).gate[0] : melbourne() ? missions.post[m] + yawDir(missions.postYaw[m]) * 1.5f : DEF[m].at + yawDir(DEF[m].yaw) * 1.5f;
        jumpTo(p, p.y + 1);
        for (auto &w : missions.worker) w.restT = 0;
        idler = walker = victim = -1;
        died = walked = back = false;
        fell = said = 0;
        next();
        break;
      }
      case 1:
        if (t > .5f) gSeats[by].in.hit[K_ACT] = true;
        if (ask.m >= 0) {
          check(ask.m == m && Missions::placesIn(m) == 4, "a race has four places");
          if (way == KEPT) gSeats[by].hero.heat = 1;
          next();
        } else
          check(t < 6, fmt("race %d can be proposed", m));
        break;
      case 2: {
        std::vector<int> o;
        for (const Seat &s : seats())
          if (s.no() != by) o.push_back(s.no());
        if (way == KEPT) {
          if (t < 5) gSeats[by].hero.heat = 1;
          for (int k = 0; k < 4; k++)
            if (t > 1 + k && t - dt <= 1 + k) T(o[k]);
          if (t > 4.5f && t < 5) {
            check(ask.m >= 0 && __builtin_popcount(ask.yes) == 3 && !(ask.yes >> o[3] & 1) && !(ask.yes >> by & 1), "the place of the one who asked is kept for him");
            check(gSeats[o[3]].dash.tip.find("no place left") != std::string::npos, "whoever comes too late is told so");
          }
          if (t > 5 && t - dt <= 5) {
            const Turn turn(gSeats[by]);
            police.clear();
          }
        } else if (way == FULL) {
          for (int k = 0; k < 4; k++)  // the fourth of them is one too many
            if (t > 1 + k && t - dt <= 1 + k) T(o[k]);
        } else if (way == TWO && t > 1 && t - dt <= 1)
          T(o[2]);
        for (const Seat &s : seats())
          if (missions.job.cur < 0) from[s.no()] = s.hero.p, cash[s.no()] = s.hero.cash;
        if (missions.job.cur < 0) {
          check(t < 31, "it begins");
          break;
        }
        const Race &q = missions.job.race;
        const int want = way == ALONE ? 1 : way == TWO ? 2 : 4;
        // whoever is run over or arrested while he waits has to miss it
        check((int)q.racer.size() == want || (fell && (int)q.racer.size() < want),
              fmt("way %d: %d players start, not %d (fallen: %x)", way, want, (int)q.racer.size(), fell));
        check(way == ALONE || way == TWO ? t > 29 : t < 6, fmt("way %d: it begins when it should (%.1f s)", way, t));
        check(q.racer.size() + q.foe.size() == 4, fmt("race %d: all four places are taken, by %d players and %d computer drivers", m, (int)q.racer.size(), (int)q.foe.size()));
        ran = missions.job.crew;
        for (const Seat &s : seats()) {
          const int k = s.no();
          if (ran >> k & 1) {
            check(s.hero.riding(), fmt("race %d: player %d sits in his car", m, k));
            place[k] = 0;
            ai[k].reset();
            still[k] = idle[k] = 0;
            gate[k] = failed[k] = -1;
            passed[k] = 1;
          } else if (len(from[k] - missions.raceAt(m)) > 30)
            check(len(from[k] - s.hero.p) < 3, "whoever does not race stays where he is");
          from[k] = s.hero.p;
        }
        for (int a = 0; a < 4; a++)
          for (int b = 0; b < a; b++)
            if (const Vehicle *x = missions.job.veh(a), *y = missions.job.veh(b); x && y)
              check(len(x->p - y->p) > 1.9f, fmt("race %d: cars %d and %d have room", m, a, b));
        if (way == FULL) idler = q.racer[2].seat, walker = q.racer[1].seat;
        if (way == KEPT) victim = q.racer[0].seat;
        next();
        break;
      }
      case 3: {
        const Race &q = missions.job.race;
        if (missions.job.cur >= 0) {
          if (q.count > .1f)
            for (const auto &a : q.racer)
              if (const float D = len(flat(gSeats[a.seat].hero.p - from[a.seat])); D >= 1)
                check(false, fmt("race %d, way %d: player %d moves %.1f m before GO, %.2f s left, mode %d", m, way, a.seat, D, q.count, gSeats[a.seat].hero.mode));
          for (const auto &a : q.racer)
            if (a.at > passed[a.seat]) reached.insert({m, passed[a.seat]}), passed[a.seat] = a.at;
          for (const auto &o : q.foe) reached.insert({m, o.at - 1});
          for (Seat &s : seats()) drive(s, dt);
          for (const auto &a : q.racer) {
            if (a.seat == walker && walked && gSeats[walker].hero.riding()) back = true;
          }
          for (const Seat &s : seats())
            if (!(ran >> s.no() & 1)) check(s.dash.task.empty(), "nobody else is told about gates");
          raced = q.t;
          break;
        }
        std::string line;
        int seen = 0;
        for (const Seat &s : seats()) {
          const int k = s.no();
          const long got = missions.job.prize[k];
          check(s.hero.cash - cash[k] >= got || fell >> k & 1, "the prize is in his pocket");  // stunts on the way are paid as well
          place[k] = ran >> k & 1 ? missions.job.came[k] : 0;
          if (k == victim) continue;  // the hospital sends a bill
          if (!(ran >> k & 1)) {
            check(got == 0, "who does not race is not paid");
            continue;
          }
          check(k != idler || !place[k], "whoever stands still does not come in");
          line += fmt("  player %d: %s $%ld", k, place[k] ? fmt("%d.", place[k]).c_str() : "-", got);
          if (place[k]) check(!(seen >> place[k] & 1), "every place is given once"), seen |= 1 << place[k];
          purses(k, got);
          wins += place[k] == 1;
          turns += place[k] > 0;
        }
        if (walker >= 0) check(walked && back, "whoever has lost his car gets another one");
        if (victim >= 0) check(died, "one of them is killed on the way");
        check(raced < 599, "it ends");
        printf("race %3d, %d players, %3.0f s:%s\n", m, __builtin_popcount(ran), raced, line.c_str());
        next();
        break;
      }
      default:
        if (t < 3) break;
        for (const Vehicle &c : cars.v) check(!c.on || c.driver != DR_RACER || len(c.p) < 1e5f, "the cars are left in the city");
        n++;
        stage = 0;
        t = 0;
    }
  }
  void purses(int k, long got) {
    static const float part[] = {0, 1, .5f, .25f, .1f};
    const long p = m >= 100 ? raceDef(m).purse : melbourne() ? QUESTS[m].pay : DEF[m].pay;
    const long full = (long)((float)p * part[place[k]]);
    const bool less = __builtin_popcount(ran) == 1 && got > 0 && got < full;  // alone, and won before
    check(got == full || less, fmt("race %d: place %d of %ld is worth %ld, not %ld", m, place[k], p, full, got));
  }
};
// Six players and the places: what one takes is gone for all, tapes and jumps are everybody's own, and two can have their cars painted at the same time.
struct ShopTest {
  int stage = 0;
  float t = 0;
  int item = 0, plate = -1;
  long cash[SEATS] = {};
  vec3 col[SEATS];
  bool closed = false;
  static int find(int kind, bool sold) {
    int i = 0;
    while (i < (int)finds.pick.size() && !(finds.pick[i].kind == kind && (finds.pick[i].price > 0) == sold)) i++;
    check(i < (int)finds.pick.size(), "there is such a thing");
    return i;
  }
  static void put(int k, vec3 p) {
    const Turn turn(gSeats[k]);
    p = onLand(p);
    W.stream(p, {0, 0, 0}, true);
    gSeat->player->toFoot(p, 0);
    gSeat->hero.v = {0, 0, 0};
  }
  void next() {
    stage++, t = 0;
    for (Seat &s : seats()) cash[s.no()] = s.hero.cash;
  }
  void step(float dt) {
    if (game.mode != Game::PLAY) return;
    t += dt;
    for (Seat &s : seats()) s.hero.hp = 1;
    const vec3 away = gSeats[0].hero.p;
    switch (stage) {
      case 0:
        for (Seat &s : seats()) s.hero.cash = 1000, s.hero.armor = 0;
        next();
        item = find(PU_ARMOR, false);
        put(1, finds.pick[item].p);
        break;
      case 1:
        if (t < .5f) break;
        check(gSeats[1].hero.armor > .9f && gSeats[2].hero.armor < .1f, "a vest goes to whoever walks into it");
        check(finds.pick[item].back > 100, "and is gone");
        put(2, finds.pick[item].p);
        next();
        break;
      case 2:
        if (t < .5f) break;
        check(gSeats[2].hero.armor < .1f, "also for the next one");
        item = find(PU_PISTOL, true);
        put(2, finds.pick[item].p + vec3{0, 0, .05f});
        next();
        break;
      case 3: {
        const Hero &h = gSeats[2].hero;
        if (t > .5f && h.cash == cash[2]) CrewTest::press(2, K_ACT);
        check(t < 3, "he can buy something at the stall");
        if (h.cash == cash[2]) break;
        check(h.cash == cash[2] - finds.pick[item].price && h.has[WP_PISTOL], "he pays and has it");
        check(gSeats[0].hero.cash == cash[0] && gSeats[1].hero.cash == cash[1], "nobody else pays");
        put(2, away);
        put(3, TAPES[7]);
        next();
        break;
      }
      case 4:
        if (t < .5f) break;
        check(places.visitor[3].tape.has(7) && places.visitor[3].tapes() == 1 && gSeats[3].hero.cash == cash[3] + 55, "a tape is found and paid for");
        check(!places.visitor[4].tapes(), "by him and nobody else");
        put(4, TAPES[7]);
        next();
        break;
      case 5:
        if (t < .5f) break;
        check(places.visitor[4].tape.has(7) && places.visitor[4].tapes() == 1, "the next one can find the same tape");
        for (int k : {1, 2, 3}) {  // two into different shops, and one who waits outside
          const Booth &s = SPRAY[k == 2];
          const vec3 p = s.p + yawDir(s.yaw) * (k == 3 ? 14.f : -.2f);
          put(k, p);
          if (k == 3) continue;
          const Turn turn(gSeats[k]);
          for (auto &c : cars.v)
            if (c.on && !isPlayer(c.driver) && len(c.p - p) < 7) cars.remove(c.id);
          const int i = cars.spawn(VK_SEDAN, onLand(p) + vec3{0, .3f, 0}, s.yaw);
          check(i >= 0, "there is a car for him");
          if (i < 0) continue;
          gSeat->player->enter(i);
          col[k] = cars.v[i].col;
        }
        next();
        break;
      case 6:
        for (int k : {1, 2, 3})
          if (const Turn turn(gSeats[k]); t < 1) police.wantAtLeast(2);
        closed |= places.shut[0] > .9f && places.shut[1] > .9f;
        if (t > 1.2f && t < 1.3f) {
          check(places.visitor[1].spray == 0 && places.visitor[2].spray == 1, "both are being painted");
          const Turn turn(gSeats[2]);
          check(missions.keys(Input()), "and cannot drive");
          SelfS a, b;  // what a guest is told about it
          a.take(host.scratch);
          const std::vector<uint8_t> w = packed(a);
          Reader r(w.data(), w.size());
          pass(r, b);
          check(!r.bad && !r.left() && b.tapes == a.tapes && fabsf(b.shut[1] - places.shut[1]) < .01f, "a guest is told all of it");
        }
        if (t < 5) break;
        check(closed, "both shutters were down");
        for (int k : {1, 2}) {
          const Hero &h = gSeats[k].hero;
          check(h.cash == cash[k] - 150, fmt("player %d pays once", k));
          check(h.heat <= 0, fmt("the police forget player %d", k));
          check(h.veh >= 0 && len(cars.v[h.veh].col - col[k]) > .02f, fmt("the car of player %d has another colour", k));
        }
        check(gSeats[3].hero.heat > 0 && gSeats[3].hero.cash == cash[3], "but not whoever stayed outside");
        for (Seat &s : seats())
          if (const Turn turn(s); true) police.clear();
        for (int k = 0; k < (int)W.props.size() && plate < 0; k++)
          if (const Prop &q = W.props[k]; q.kind == PR_METER && !q.broken && len(q.p - gSeats[3].hero.p) < 300) plate = k;
        if (plate < 0)  // no parking meters in this city: any prop will do for the place
          for (int k = 0; k < (int)W.props.size() && plate < 0; k++)
            if (const Prop &q = W.props[k]; (q.kind == PR_PHONE || q.kind == PR_NEWSBOX) && !q.broken) plate = k;
        if (plate < 0) {
          printf("nothing with money in it stands near\n");
          stage = 8;
          break;
        }
        for (int k : {3, 4, 5}) put(k, W.props[plate].p + turned({1, 0, 0}, (float)k * 2) * 5.f);
        next();
        break;
      case 7: {
        const int n = W.props[plate].kind == PR_METER ? 3 : W.props[plate].kind == PR_PHONE ? 4 : 1;
        if (t - dt <= 0) places.coins.clear(), gEvents.push(EV_PROP, W.props[plate].p, 5, plate, gSeats[4].driver());
        if (t < .2f) break;
        if (t - dt < .2f) {
          check((int)places.coins.size() == n, fmt("%zu coins fall out, not %d for each who stands near", places.coins.size(), n));
          check(places.visitor[4].rage == 1 && !places.visitor[3].rage && !places.visitor[5].rage, "and it counts for whoever did it");
        }
        if (t < 2) break;
        if (places.coins.size() && t < 6) {
          put(5, places.coins[0].p);
          break;
        }
        check(places.coins.empty() && gSeats[5].hero.cash > cash[5], "anybody can pick them up");
        next();
        break;
      }
      case 8: {
        {
          const Turn turn(gSeats[2]);
          places.my().fly = 0;
          places.my().flyD = 50;
          places.land();
          places.my().fly = -1;
        }
        check(places.visitor[2].jumps() == 1 && !places.visitor[0].jumps() && !places.visitor[1].jumps(), "a jump is his who made it");
        standUp(gSeats[3]);
        check(!places.visitor[3].tapes(), "whoever leaves takes his tapes along");
        next();
        break;
      }
    }
  }
};
#include "dips_test.inc"
#include "solo_test.inc"
#include "early_test.inc"
#include "shifts_test.inc"
#include "around_test.inc"
#ifdef GRIDLOCK_LEVEL_JOBS
static void moveJobs(int seed);  // in level_test.inc
static void movedJobs();
#endif
static void testGame(const std::string &mode, int seed, float seconds, int players = 1, bool moved = false) {
  (void)moved;
  GLuint fb = 0;
  if (!openGL(fb)) {
    check(false, "OpenGL 4.1 is available");
    return;
  }
  game.init();
  game.warm(fb, PW, PH, 1);
  check(glGetError() == GL_NO_ERROR, "start-up leaves no OpenGL error");
  printf("the sum of this world is %08x\n", (unsigned)worldSum());
  R.budget = 1e9f;  // the game draws coarser when the graphics chip is busy; here every picture is drawn in full
  while (!snd.settled()) std::this_thread::sleep_for(std::chrono::milliseconds(2));  // or which sounds are ready would depend on the day
  FILE *trace = nullptr;
  if (const char *to = getenv("TRACE"); to && !(trace = fopen(to, "w"))) check(false, "the trace can be written");
  const int draws = trace ? 30 : drawEvery;  // a trace needs all of them, and in full
  const float size = trace ? 1 : drawSize;
  const bool racing = mode == "race";
  const bool steady = trace || racing || steadily;  // the same again every time: a comparison needs it, and a race that has failed can be looked at
  if (steady) {  // tiles join the world in the order in which they are finished, and sounds and pictures follow that order: with one loading thread it is fixed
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

#ifdef GRIDLOCK_LEVEL_JOBS
  if (moved) moveJobs(seed);
#endif
  const bool quests = mode == "jobs" && CITY_TWO, jobs = mode == "jobs" && !quests, audio = mode == "audio", chase = mode == "chase", drive = mode == "drive" || chase;
  Chauffeur chauffeur;
  JobBot bot;
  Census census;
#ifdef GRIDLOCK_CITIES
  TramWatch rails;
#endif
#ifdef GRIDLOCK_CITIES
  QuestBot qbot;
  if (quests) {
    if (!moved) testPlans();  // they are not drawn alone if a level fixes a stop
    missions.seed = 3000 + seed;
  }
#endif
  Print world, noise;
  std::vector<uint8_t> px(PW * PH * 4);
  const float F = 1 / 60.f;
  const int per = std::max(1, (int)(seconds * 60));
  // Full race checks must reach every case: each race can take 600 s, plus up to eight 31 s invitations and the steps between them.
  const int raceFrames = racing && seconds > 1000 ? std::max(per, (600 + 8 * 31 + 10) * RaceTest::count() * 60) : per;
  // Retries of an earlier quest must not consume the time for an unrelated one. Keep the old scene limit as each round's watchdog.
  const int questFrames = per * 16;
  const int frames = jobs ? per * DEF_N : quests ? questFrames * 16 : racing ? raceFrames : per;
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

  const bool together = mode == "crew";
  CrewTest crew;
  RaceTest rally;
  const bool shopping = mode == "shops";
  ShopTest shops;
  const bool dipping = mode == "dips";
  DipTest dips;
  const bool alone = mode == "solo";
  SoloTest solo;
  const bool fresh = mode == "early";
  EarlyTest early;
  const bool working = mode == "shifts";
  ShiftTest shift;
  const bool around = mode == "around";
  AroundTest near_(seed);
  if (racing) missions.seed = 3000 + seed;  // other routes in Melbourne
  const bool party = mode == "party" || mode == "hunted" || together || racing || shopping || dipping || alone || fresh || working || around;
  Guests guests;
  const bool hunted = mode == "hunted";
  guests.hunted = hunted;
  if (party || ((jobs || quests) && players > 1)) guests.arrive(together || racing || shopping || dipping || alone || fresh || working ? 6 : players);
  double worst = 0, sum = 0;
  std::vector<float> took;  // one for each picture: some scenes end before their time is up
  for (int f = 0; f < frames; f++) {
    if (!drive && !jobs && !quests && !party && f % 12 == 0) press(r);
    gSeat->in.mx = r.chance(.2f) ? r.r(-40, 40) : 0;
    if (game.mode == Game::PAUSE) game.mode = Game::PLAY;
    if (audio && f % 200 == 0) snd.tune(f / 200 % ST_N);
    if (together) {
      gSeat->in = Input();
      crew.step(F);
    } else if (shopping) {
      gSeat->in = Input();
      shops.step(F);
    } else if (dipping) {
      gSeat->in = Input();
      dips.step(F);
    } else if (alone) {
      gSeat->in = Input();
      solo.step(F);
    } else if (fresh) {
      gSeat->in = Input();
      early.step(F);
    } else if (working) {
      gSeat->in = Input();
      if (shift.over()) break;
      shift.step(F);
    } else if (around) {
      gSeat->in = Input();
      if (near_.over()) break;
      near_.step(F);
    } else if (racing) {
      gSeat->in = Input();
      if (rally.over()) break;
      rally.step(F);
    } else if (party) {
      if (game.mode == Game::PLAY) guests.step(f, r, F);
    } else if (drive) {
      if (f % 300 == 299) snd.tune(1 + f / 300 % (ST_N - 1));
      if (chase) {
        gSeat->hero.heat = std::max(gSeat->hero.heat, std::min(5.f, 1.f + f / 720));
        if (gSeat->hero.hp < .3f) gSeat->hero.hp = 1;
      }
      if (game.mode == Game::PLAY && !gSeat->hero.dead && !gSeat->hero.busted && gSeat->hero.mode != PM_ENTER) chauffeur.step(r, F);
    } else if (jobs) {
      if (f % per == 0) {
        if (game.mode == Game::REPLAY) game.endReplay();
        missions.job.begin(f / per, true);
      }
      if (gTaken > 1 && f % per < 60) missions.job.crew = (1u << gTaken) - 1;  // everybody is in, as after Job::start
      for (Seat &s : seats())
        if (!s.front()) s.hero.hp = 1;  // the bot sees to the first
      const Turn turn(gSeats[missions.job.boss]);
      bot.step(f, F);
#ifdef GRIDLOCK_CITIES
    } else if (quests) {
      if (qbot.over()) break;
      if (qbot.total > questFrames * F) {
        check(false, fmt("quest %d round %d finishes within %.0f s", qbot.q, qbot.round + 1, questFrames * F));
        break;
      }
      for (Seat &s : seats())
        if (!s.front() && missions.invitation.m >= 0 && !(missions.invitation.yes >> s.no() & 1)) s.in.hit[K_T] = f % 4 == 0;
      const Turn turn(gSeats[QuestBot::running().cur >= 0 ? QuestBot::running().boss : 0]);  // the first player asks for the next one
      qbot.step(f, F);
#endif
    } else if (f % 900 == 899 && game.mode == Game::PLAY) {
      gSeat->hero.cash = 5000;
      for (int &a : gSeat->hero.ammo) a = 200;
#ifdef GRIDLOCK_CITIES
      if (melbourne())
        jumpTo({r.r(-560, 290), 0, r.r(-450, 900)}, 60);
#ifdef GRIDLOCK_LEVEL_MAPS
      else if (const Area e = cityEdge(); gCity == OWN_MAP)
        jumpTo({r.r(e.x0, e.x1), 0, r.r(e.z0, e.z1)}, 60);
#endif
      else
#endif
        jumpTo({r.r(-1700, 1800), 0, r.r(-1300, 1000)}, 60);
    }

    const auto t0 = std::chrono::steady_clock::now();
    // or the picture would show how far the loading thread has come
    if (steady) W.stream(W.hold ? game.shown.pos : gSeat->hero.p, W.hold ? vec3() : gSeat->hero.v, true);
    std::vector<bool> had;
    for (auto &t : W.tile) had.push_back(t->state == Tile::LIVE);
    const View v = game.advance(F);
    if (steady) {  // a tile asked for just now fades in from this moment, whether or not the loading thread has already finished it
      W.stream(W.hold ? game.shown.pos : gSeat->hero.p, W.hold ? vec3() : gSeat->hero.v, true);
      for (size_t i = 0; i < W.tile.size(); i++)
        if (W.tile[i]->state == Tile::LIVE && !had[i]) W.tile[i]->swap = gTime;
    }
    game.mix();
    const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
    sum += ms;
    took.push_back((float)ms);
    if (party) guests.look(f);
    if (around) near_.look();
    if (f % 120 == 119) census.look();
#ifdef GRIDLOCK_CITIES
    if (melbourne() && game.mode == Game::PLAY) rails.look(F);
#endif
    worst = std::max(worst, ms);
    if (jobs && missions.job.cur == f / per) started[f / per] = true;
    printWorld(world, v);
    if (steady && chart.job.valid()) chart.job.wait();  // or the line on the radar would show whether another thread had found the way in time
    if (f % draws == 0) game.draw(v, F, fb, PW, PH, size);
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
#ifdef GRIDLOCK_LEVEL_JOBS
  if (moved) movedJobs();
#endif
#ifdef GRIDLOCK_CITIES
  if (quests)
    for (int q = 0; q < QUEST_N; q++) {
      SaveData back;
      check(Saves::parse(Saves::text(saves.take()), back) && back.quests[q] == missions.quests[q] && back.seed == (Big)missions.seed, "quests are saved");
      check(missions.quests[q] >= 2, fmt("quest %d (%s) can be done twice", q, QUESTS[q].name));
      printf("quest %d  %-22s stages %d;  first %3.0f s, %d tries, %d lifts;  again %3.0f s, %d tries, %d lifts\n", q, QUESTS[q].name,
             __builtin_popcount(qbot.seen[q]), qbot.took[q][0], qbot.tries[q][0], qbot.lifts[q][0], qbot.took[q][1], qbot.tries[q][1], qbot.lifts[q][1]);
    }
#endif
#ifdef GRIDLOCK_CITIES
  if (melbourne() && !quests) rails.report((float)took.size() * F);
#endif
  if (census.looks > 10) {
    const float n = (float)census.looks;
    printf("around him on average: %.0f people, %.0f cars in traffic, %.0f of them moving\n", census.people / n, census.cars / n, census.moving / n);
    if (CITY_TWO) check(census.people / n > 10 && census.moving / n > 10, "there are people and traffic in Melbourne");
  }
  if (party) {
    if (together) check(crew.stage == 12, fmt("all steps of the shared job were played, not only %d", crew.stage));
    if (shopping) check(shops.stage == 9, fmt("all steps in the shops were played, not only %d", shops.stage));
    if (dipping) check(dips.stage == 12, fmt("all steps in the dark were played, not only %d", dips.stage));
    if (alone) check(solo.stage > SoloTest::STAGES, fmt("all of it was played, not only %d steps", solo.stage));
    if (fresh) check(early.stage == EarlyTest::STAGES, fmt("all of the new game was played, not only %d steps", early.stage));
    if (working) check(shift.over(), fmt("all of the evening was played, not only %d steps", shift.story.at));
    if (around) check(near_.over(), fmt("all steps with players far apart were played, not only %d", near_.stage));
    if (racing) {
      if (seconds > 1000) check(rally.over(), fmt("all races were run, not only %d", rally.n));
      if (seconds > 1000) check(rally.wins > 0 && rally.turns > 3, "players come in, and win");
      for (auto &q : rally.carried) check(rally.reached.count(q), fmt("race %d: somebody can drive to gate %d", q.first, q.second));
      printf("%d times a player came in, %d of them first; %d wedged, %d gates behind a jam\n", rally.turns, rally.wins, rally.lifts, (int)rally.carried.size());
    }
    if (!around) guests.report();
    std::sort(took.begin(), took.end());
    printf("one picture in a hundred took longer than %.1f ms, one in a thousand longer than %.1f ms\n", took[took.size() * 99 / 100], took[took.size() * 999 / 1000]);
  }
  const int played = (int)took.size();
  printf("%s seed %d: %d frames, update %.2f ms on average, %.1f ms at worst\n", mode.c_str(), seed, played, played ? sum / played : 0, worst);
  snd.stop();
  W.shut();
}

#include "eyes_test.inc"
#include "share_test.inc"
#include "level_test.inc"
#include "net_test.inc"
#include "building_test.inc"
#include "together_test.inc"
#include "made_test.inc"
#include "own_test.inc"
#ifdef GRIDLOCK_MAPS
#include "map_test.inc"
#endif
#include "shaping_test.inc"
#include "reshape_test.inc"
#include "sums_test.inc"
#include "over_test.inc"
#include "under_test.inc"
#include "water_test.inc"
#include "spot_test.inc"
#include "shape_keys_test.inc"
#include "taking_test.inc"
#include "blocks_test.inc"
#include "parts_test.inc"
#include "repair_test.inc"
#include "touch_test.inc"
#include "land_test.inc"
#include "across_test.inc"
#include "props_test.inc"
#include "town_test.inc"
#include "houses_test.inc"
#include "closed_test.inc"
#include "leaps_test.inc"
#include "calls_test.inc"
#include "repairs_test.inc"
#include "sizes_test.inc"
#include "decals_test.inc"
#include "solids_test.inc"
#include "shapes_test.inc"
#include "dome_test.inc"
#include "lock_test.inc"
#include "texture_test.inc"
#include "fronts_test.inc"
#include "walls_test.inc"
#include "mixed_test.inc"
#include "ambient_test.inc"
#include "exemplar_test.inc"
#include "picture_test.inc"
// ---- looks -------------------------------------------------------------------
// The cities share the code of their buildings, so work on one can change the other unnoticed. A line per block: triangles near and far, then sums over
// the corners of where they are, of their colours and of what they are made of. Built without a picture: the shaders are not part of it.
static void testLooks(bool write) {
  gMap.build();
  for (auto *q : {&Kit::tNeon, &Kit::tFascia, &Kit::tLetters, &Kit::tHang, &Kit::tHouse, &Kit::tInn, &Kit::tInnUp, &Kit::tShow, &Kit::tShop})
    if (q->empty()) q->assign(200, {0, 0, .5f, .5f});
  int york = 0, mel = 0, count = 0;  // walls with parts that only one of the two cities may have
  auto look = [&](const CityPlan::Lot &l) {
    const Kit::UpperLook o = Kit::upperLook(l);
    count++;
    york += o.edge == Kit::RE_MANSARD || o.edge == Kit::RE_BRACKETS || Kit::hasEscape(l, 8) || l.use == CityPlan::US_BROWNSTONE;
    mel += o.win >= Kit::UW_ROUND || o.edge == Kit::RE_BALUSTRADE || o.edge == Kit::RE_DATED || l.skin;
  };
  if (cellLand()) {  // Melbourne, or a map of one's own that looks like it
    if (melbourne())
      for (const Houses::House &h : Houses::in(0)) look(h.lot);
    else
      for (const MapHouse &h : cellMap().house) {  // as melHouses does it
        CityPlan::Lot l = CityPlan::melLot(h);
        CityPlan::dealAlone(l, h.b);
        look(l);
        shopsOf(l, h.b, fmt("house %d", h.id));
        for (size_t e = 0; e < l.p.size(); e++)
          for (const CityPlan::Module &m : CityPlan::modules(l, e, h.b)) york += m.kind == CityPlan::MD_OLD;
      }
    printf("%d buildings, %d with parts of Melbourne alone\n", count, mel);
    check(count > 0 || cellMap().house.empty(), "there are buildings");
    check(!york, fmt("%d buildings have parts that belong to New York", york));
    check(mel > 0 || (!melbourne() && count < 100), "Melbourne has parts of its own, and so has a map that looks like it");
    if (!melbourne() && count) {  // and all of it can be drawn
      if (Kit::tDates.empty()) Kit::tDates.assign(9, {0, 0, .5f, .5f});
      for (bool far : {false, true}) {
        Kit k;
        k.farView = far;
        k.melHouses(-1e5f, 1e5f, -1e5f, 1e5f);
        const long tri = (long)(k.mesh.i.size() + k.glass.i.size()) / 3;
        printf("%ld triangles %s\n", tri, far ? "from afar" : "near by");
        check(tri > count * 8L, "every house has walls");
        const auto fine = [](const Vtx &v) { return std::isfinite(v.p.x + v.p.y + v.p.z + v.uv.x + v.uv.y); };
        check(std::all_of(k.mesh.v.begin(), k.mesh.v.end(), fine) && std::all_of(k.glass.v.begin(), k.glass.v.end(), fine), "and no corner that is nowhere");
      }
    }
    return;
  }
  struct Line {
    long id = 0, tri[2] = {};
    double at = 0, col = 0, mat = 0;
  };
  std::vector<Line> now, then;
  for (auto &b : gMap.block) {
    if (b.special != BK_CITY) continue;
    Line o;
    o.id = b.id;
    for (int far = 0; far < 2; far++) {
      Kit k;
      k.farView = far;
      for (auto &l : CityPlan::plan(b)) {
        if (l.tier.empty()) continue;
        k.raise(l, b.id);
        if (!far) look(l);
      }
      o.tri[far] = (long)(k.mesh.i.size() + k.glass.i.size()) / 3;
      const vec2 c = b.pad[0][0];
      for (auto *m : {&k.mesh, &k.glass})
        for (const Vtx &q : m->v) {
          o.at += fabs(q.p.x - c.x) + 3 * q.p.y + 5 * fabs(q.p.z - c.y);
          o.col += q.c[0] + 3 * q.c[1] + 5 * q.c[2];
          o.mat += (q.m[0] + 1) * (1 + q.m[1] + 3 * q.m[2] + 5 * q.m[3]);
        }
    }
    now.push_back(o);
  }
  printf("%d buildings, %d with parts of New York alone\n", count, york);
  check(!mel, fmt("%d buildings in New York have parts that belong to Melbourne", mel));
  const char *path = "looks_new_york.txt";
  if (write) {
    FILE *f = fopen(path, "w");
    check(f, "cannot write the file");
    if (!f) return;
    for (auto &q : now) fprintf(f, "%ld %ld %ld %.0f %.0f %.0f\n", q.id, q.tri[0], q.tri[1], q.at, q.col, q.mat);
    fclose(f);
    printf("%zu blocks written to tests/%s\n", now.size(), path);
    return;
  }
  if (FILE *f = fopen(path, "r")) {
    Line q;
    while (fscanf(f, "%ld %ld %ld %lf %lf %lf", &q.id, &q.tri[0], &q.tri[1], &q.at, &q.col, &q.mat) == 6) then.push_back(q);
    fclose(f);
  }
  check(then.size() == now.size(), fmt("%zu blocks, %zu in tests/%s", now.size(), then.size(), path));
  if (then.size() != now.size()) return;
  int odd = 0;
  for (size_t i = 0; i < now.size(); i++) {
    const Line &a = now[i], &b = then[i];
    auto near = [](double p, double q) { return fabs(p - q) <= 2 + q * 1e-6; };  // compilers round differently
    if (a.id == b.id && a.tri[0] == b.tri[0] && a.tri[1] == b.tri[1] && near(a.at, b.at) && near(a.col, b.col) && near(a.mat, b.mat)) continue;
    if (odd++ < 5) printf("block %ld: %ld near, %ld far, was %ld, %ld\n", a.id, a.tri[0], a.tri[1], b.tri[0], b.tri[1]);
  }
  check(!odd, fmt("%d of %zu blocks of New York look different. If that was the aim: tests/build/harness-release looks write, from tests/", odd, now.size()));
}

int main(int c, char **v) {
  // Workers must stop before function-local static maps and other globals are destroyed.
  struct Loaders {
    ~Loaders() { W.shut(); }
  } loaders;
  for (; c > 1 && !strncmp(v[c - 1], "--", 2); c--) {  // the rest is told apart by its place, so these go first
    const std::string o = v[c - 1];
    if (o.rfind("--draw-every=", 0) == 0 && atoi(o.c_str() + 13) > 0)
      drawEvery = atoi(o.c_str() + 13);
    else if (o == "--draw-size=quarter")
      drawSize = .25f;
    else if (o == "--steady")
      steadily = true;
    else
      return fprintf(stderr, "what is %s?\n", o.c_str()), 2;
  }
  if (const char *d = getenv("PICTURES")) PictureCache::dir = d;  // a folder: painted pictures are kept there, as the game does it
#ifdef _WIN32
  setvbuf(stdout, nullptr, _IONBF, 0);  // it cannot wait for the end of a line only
#else
  setvbuf(stdout, nullptr, _IOLBF, 0);
#endif
  const std::string mode = c > 1 ? v[1] : "";
#ifdef GRIDLOCK_CITIES
  if (c > 4 && !strcmp(v[c - 1], "melbourne")) gCity = MELBOURNE;
#endif
#ifdef GRIDLOCK_MAPS
  if (mode == "maps") {
    testMaps(c > 2 ? atoi(v[2]) : 1, c > 3 ? atoi(v[3]) : 4000);
    printf("%s: %s\n", mode.c_str(), failures ? fmt("%d checks FAILED", failures).c_str() : "ok");
    return failures ? 1 : 0;
  }
  if (const char *m = getenv("MAP"); m && !strcmp(m, "small"))  // is a map of one's own fit to play on? For step 12 of the plan
    useMap(OWN_MAP, std::make_unique<CellMap>(smallMap(cellMap())));
#ifdef GRIDLOCK_LEVEL_MAPS
  else if ((c > 4 && !strcmp(v[c - 1], "fresh")) || (m && !strcmp(m, "fresh")))  // a map as the menu begins it, by way of its file
    freshFromFile();
  else if (c > 4 && !strcmp(v[c - 1], "copy"))
    copyFromFile();
  else if (m && strstr(m, ".map")) {  // any map file, for instance one that tools/minecraft/convert.py has written
    auto o = std::make_unique<CellMap>();
    std::string s, why;
    if (!readFile(m, MapFile::SIZE, s) || !MapFile::read(s, *o, why)) return fprintf(stderr, "%s cannot be read: %s\n", m, why.c_str()), 1;
    useMap(OWN_MAP, std::move(o));
    printf("on the map %s\n", cityDef().name);
  }
#endif
  else if (gCity == MELBOURNE && m)
    useMap(MELBOURNE, writtenAndRead()), printf("Melbourne comes from a file\n");
#endif
  if (mode == "saves")
    testSaves();
  else if (mode == "looks")
    testLooks(c > 2 && !strcmp(v[2], "write"));
  else if (mode == "crew" || mode == "race" || mode == "shops" || mode == "dips" || mode == "solo" || mode == "early" || mode == "shifts" || mode == "around" || mode == "hunted" || mode == "play" || mode == "drive" || mode == "chase" || mode == "jobs" || mode == "audio" || mode == "party")
    testGame(mode, c > 2 ? atoi(v[2]) : 1, c > 3 ? (float)atof(v[3]) : mode == "jobs" ? 90 : 60, c > 4 && atoi(v[4]) ? std::min(SEATS, atoi(v[4])) : mode == "jobs" ? 1 : SEATS);
  else if (mode == "moved")  // the jobs of the city in a level that has moved them
    testGame("jobs", c > 2 ? atoi(v[2]) : 1, c > 3 ? (float)atof(v[3]) : 90, 1, true);
  else if (mode == "made")  // jobs that a level adds
    testMade(c > 2 ? atoi(v[2]) : 1, c > 3 ? std::max(1, std::min(SEATS, atoi(v[3]))) : 1);
  else if (mode == "levels")
    testLevels(c > 2 ? atoi(v[2]) : 1);
  else if (mode == "build")
    testBuild(c > 2 ? atoi(v[2]) : 1);
  else if (mode == "placed")
    testPlaced(c > 2 ? atoi(v[2]) : 1, c > 3 ? (float)atof(v[3]) : 300, c > 4 && !strcmp(v[4], "empty"));
  else if (mode == "houses")  // buildings that a level changes
    testHouses(c > 2 ? atoi(v[2]) : 1);
  else if (mode == "closed")
    testClosed(c > 2 ? atoi(v[2]) : 1, c > 4 && !strcmp(v[c - 1], "fresh"));
  else if (mode == "leaps")
    testLeaps(c > 2 ? atoi(v[2]) : 1);
  else if (mode == "calls")
    testCalls();
  else if (mode == "repairs")
    testRepairs(c > 2 ? atoi(v[2]) : 1);
  else if (mode == "editor")
    testEditor(c > 2 ? atoi(v[2]) : 1);
  else if (mode == "finds")
    testFinds(c > 2 ? atoi(v[2]) : 1);
  else if (mode == "eyes")
    testEyes(c > 2 ? atoi(v[2]) : 1);
  else if (mode == "share")
    testShare(c > 2 ? atoi(v[2]) : 1);
  else if (mode == "host")
    testHost(c > 2 ? atoi(v[2]) : NET_PORT, c > 3 ? atof(v[3]) : 60, c > 4 ? atoi(v[4]) : 1);
  else if (mode == "together" && c > 3 && atoi(v[2]) == 0)
    testTogetherHost(atoi(v[3]), c > 4 ? atof(v[4]) : 90);
  else if (mode == "together" && c > 3)
    testTogetherGuest(atoi(v[2]), atoi(v[3]), c > 4 ? atof(v[4]) : 90);
  else if (mode == "shaping")
    testShaping(c > 2 ? atoi(v[2]) : 1);
  else if (mode == "sums")  // of maps, to compare two versions of the program
    testSums(c > 2 ? atoi(v[2]) : 1);
  else if (mode == "pictures")  // painted signs that are kept on disk
    testPictures(c > 2 ? atoi(v[2]) : 1);
  else if (mode == "exemplar")  // the example level: whether it can still be played, or: write <folder>
    testExemplar(c > 3 ? v[3] : "../examples", c > 3 && !strcmp(v[2], "write"));
  else if (mode == "over")  // one road over another: seed, minutes at each crossing
    testOver(c > 2 ? atoi(v[2]) : 1, c > 3 ? (float)atof(v[3]) : 10);
  else if (mode == "reshape")
    testReshape(c > 2 ? atoi(v[2]) : 1);
  else if (mode == "spot" && c > 3)
    testSpot(v[2], v[3]);
  else if (mode == "water")
    testWater(c > 2 ? atoi(v[2]) : 1);
  else if (mode == "under")
    testUnder(c > 2 ? atoi(v[2]) : 1);
  else if (mode == "props")  // are the things in the street drawn where they stand?
    testProps(c > 2 ? atoi(v[2]) : 1);
  else if (mode == "ambient")  // effects, birds, people, cars and sounds that a level puts somewhere
    testAmbient(c > 2 ? atoi(v[2]) : 1);
  else if (mode == "networks")
    testNetworks(c > 2 ? atoi(v[2]) : 1, c > 3 ? atoi(v[3]) : 10, c > 4 ? (float)atof(v[4]) : 60);
  else if (mode == "shapekeys")
    testShapeKeys(c > 2 ? atoi(v[2]) : 1);
  else if (mode == "building")
    testBuilding(c > 2 ? atoi(v[2]) : 1);
#ifdef GRIDLOCK_LEVEL_MAPS
  else if (mode == "taking")
    testTaking(c > 2 ? atoi(v[2]) : 1);
  else if (mode == "blocks")
    testBlocks(c > 2 ? atoi(v[2]) : 1);
  else if (mode == "parts")  // parts out of blocks: copied, moved, turned, kept
    testParts(c > 2 ? atoi(v[2]) : 1);
  else if (mode == "repair")  // floating blocks and holes
    testRepair(c > 2 ? atoi(v[2]) : 1);
  else if (mode == "streets")
    TouchTest::streets(c > 2 ? atoi(v[2]) : 1);
  else if (mode == "homes")
    TouchTest::homes(c > 2 ? atoi(v[2]) : 1);
  else if (mode == "trees")
    TouchTest::trees(c > 2 ? atoi(v[2]) : 1);
  else if (mode == "land")  // land that is copied, and steps as text
    testLand(c > 2 ? atoi(v[2]) : 1);
  else if (mode == "blend")  // how two paints meet
    testBlend(c > 2 ? atoi(v[2]) : 1);
  else if (mode == "across")  // a tunnel, tools for blocks on land, and the other way round
    testAcross(c > 2 ? atoi(v[2]) : 1);
  else if (mode == "own")
    testOwn(c > 2 ? atoi(v[2]) : 1);
  else if (mode == "decals")
    testDecals(c > 2 ? atoi(v[2]) : 1);
#endif
  else if (mode == "town" && c > 3)
    testTown(atoi(v[2]), atoi(v[3]));
  else if (mode == "builders" && c > 3)
    testBuilders(atoi(v[2]), atoi(v[3]));
  else if (mode == "menu")
    testMenu(c > 2 ? atoi(v[2]) : 27700);
  else if (mode == "shapes")  // outlines and profiles: the file, the facets, and what stands on them
    testShapes(c > 2 ? atoi(v[2]) : 1), testLines(c > 2 ? atoi(v[2]) : 1);
  else if (mode == "dome")  // a dome with keys and clicks, as an object, walked over and skated down
    testDome(c > 2 ? atoi(v[2]) : 1);
  else if (mode == "texture")  // size, place and turn of the texture on a shape
    testTexture(c > 2 ? atoi(v[2]) : 1);
  else if (mode == "fronts")  // shops and doors of the city on the sides of shapes
    testFronts(c > 2 ? atoi(v[2]) : 1);
  else if (mode == "walls")  // rows of windows, and shapes dressed like buildings
    testWalls(c > 2 ? atoi(v[2]) : 1);
  else if (mode == "lock")  // shapes and objects that nobody can change
    testLock(c > 2 ? atoi(v[2]) : 1);
  else if (mode == "mixed")  // the tools of the editor used on what others of them have made
    testMixed(c > 2 ? atoi(v[2]) : 1);
  else if (mode == "solids")  // pieces with a leaning top, against plain geometry
    testSolids(c > 2 ? atoi(v[2]) : 1);
  else if (mode == "sizes")
    testSizes();
  else if (mode == "chat")
    testChat(c > 2 ? atoi(v[2]) : 27800);
  else if (mode == "rubbish")
    testRubbish(c > 2 ? atoi(v[2]) : 1, c > 3 ? atof(v[3]) : 20);
  else if (mode == "guest")
    testGuest(c > 2 ? atoi(v[2]) : 1, c > 3 ? atoi(v[3]) : NET_PORT, c > 4 ? atof(v[4]) : 40);
  else {
    fprintf(stderr, "usage: harness saves | looks | levels|build|placed|closed|houses|own|... | play|drive|chase|jobs|audio|party|hunted|crew|race|shops|dips|solo|shifts|around [seed] [seconds] [players] [melbourne]\n");
    return 2;
  }
  printf("%s: %s\n", mode.c_str(), failures ? fmt("%d checks FAILED", failures).c_str() : "ok");
  return failures ? 1 : 0;
}
