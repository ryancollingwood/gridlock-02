// ---- the menus in every size, and what a finger does in them, on the map and on the stick ----
// With NET_SHOT=name in the environment there are pictures, as name-what.bmp.
struct SizesTest {
  NetRun q;
  int w = 960, h = 432;  // of the picture: a phone lying on its side
  Held held;
  int pictures = 0;
  void draw(const std::string &shot = "") {
    ink.glass = touch.on;
    ink.pw = w, ink.ph = h;
    const View v = game.advance(1 / 60.f);
    const char *to = getenv("NET_SHOT");
    const bool all = to && !shot.empty();
    if (all)
      game.draw(v, 1 / 60.f, q.fb, w, h, 1);
    else  // the city behind the menus takes most of the time, and does not matter
      front.paint(false, false, game.shown, v, 1 / 60.f, q.fb, w, h);
    touch.paint(q.fb, w, h);
    pictures++;
    if (all) NetRun::save(q.read(), fmt("%s-%s.bmp", to, shot.c_str()));
  }
  void still(int n = 1) {
    for (int i = 0; i < n; i++) game.advance(1 / 60.f);
  }
  const Front::Spot *spot(int id) const {
    for (auto &s : front.spots)
      if (s.id == id) return &s;
    return nullptr;
  }
  vec2 share(vec2 p) const { return {p.x / (front.tall() * w / h), p.y / front.tall()}; }
  // Down at one place and up at another, as shares of the picture, as Window::event passes it on.
  void drag(vec2 a, vec2 b, int steps = 6) {
    front.point(a.x, a.y);
    front.press = true;
    still();
    for (int i = 1; i <= steps && !(a.x == b.x && a.y == b.y); i++) front.point(lerp(a.x, b.x, i / (float)steps), lerp(a.y, b.y, i / (float)steps)), still();
    front.press = false;
    front.click = true;
    still();
  }
  bool tap(int id) {
    const Front::Spot *s = spot(id);
    if (!s) return false;
    const vec2 p = share({s->x + s->w * .5f, s->y + s->h * .5f});
    drag(p, p);
    return true;
  }
  int entry(int what) const {
    const auto it = front.items();
    for (int i = 0; i < (int)it.size(); i++)
      if (it[(size_t)i].second == what) return i;
    return -1;
  }
  void key(int k) {
    gSeat->in = Input();
    gSeat->in.hit[k] = true;
    still();
    gSeat->in = Input();
  }
  void whole(int id, float tall_, const std::string &what) {  // it can be seen and pressed
    const Front::Spot *s = spot(id);
    const float H = front.tall(), W_ = H * w / h;
    check(s && s->h > tall_ * .75f && s->y >= -.5f && s->y + s->h <= H + .5f && s->x < W_ - 20, what + (s ? fmt(": at %.0f, %.0f, %.0f high", s->x, s->y, s->h) : ": nowhere"));
  }
  void ends(const std::string &what) {  // rolled to its end, the page shows the last line that is drawn
    Hud::lowest = 0;
    draw();
    const Front::Roll &r = front.roll[1];
    check(Hud::lowest > r.y0 && Hud::lowest + 6 <= r.y1, what + fmt(": the last line is at %.0f, and %.0f to %.0f can be seen", Hud::lowest, r.y0, r.y1));
  }
  void sizes() {
    static const int S[] = {10, 50, 100, 140, 200, 300}, PIC[][2] = {{960, 432}, {960, 540}, {720, 540}};
    for (auto &p : PIC)
      for (const bool glass : {true, false})
        for (int size : S) {
          w = p[0], h = p[1], touch.on = glass, front.size = size;
          const std::string at = fmt("%d x %d, %d%%, %s", w, h, size, glass ? "fingers" : "keys");
          const bool shot = (w == 960 && h == 432 && glass) || (size == 100 && !glass);
          const std::string pic = fmt("%dx%d-%d-", w, h, size);
          front.go(Front::HOME), front.pageT = 9;
          for (int i = 0; i < (int)front.items().size(); i++) {
            front.sel = i, front.follow = true;
            draw(), whole(i, 38, at + fmt(", entry %d", i));
            draw(i ? "" : shot ? pic + (front.title ? "title" : "pause") : "");
          }
          front.sel = entry(4), front.go(Front::OPTIONS), front.pageT = 9;
          for (int i = 0; i < Front::OPT_N; i++) {
            front.opt = i, front.follow = true;
            draw(), draw(shot && (!i || i == 6) ? pic + fmt("options%d", i) : ""), whole(200 + i, 46, at + fmt(", option %d", i));
          }
          whole(99, 36, at + ", back");
          check((spot(Front::NORMAL) != nullptr) == (size < 60 || size > 200), at + ": the button for the normal size is there when it is needed");
          front.go(Front::KEYS), front.pageT = 9;
          for (int g = 0; g < GU_N; g++) {
            front.tab = g, draw();
            front.roll[1].at = 1e6f;
            draw(), draw(shot && g == GU_BOARD ? pic + "keysend" : "");
            ends(at + fmt(", keys %d", g));
            whole(100 + g, 46, at + fmt(", tab %d", g));
          }
          front.tab = GU_FOOT, front.roll[1].at = 0;
          draw(), draw(shot ? pic + "keys" : "");
          if (!front.title) {
            front.go(Front::STATS), front.pageT = 9, draw(), draw(shot ? pic + "stats" : "");
            front.roll[1].at = 1e6f, draw();
            ends(at + ", stats");
          }
          for (const Front::Page p : {Front::NET, Front::LEVELS}) {
            if (entry(p == Front::NET ? 9 : 11) < 0) continue;
            front.go(p), front.pageT = 9;
            for (int i = 0; i < (int)(p == Front::NET ? front.rows() : front.levelRows()).size(); i++) {
              front.opt = i, front.follow = true;
              draw(), draw(shot && !i ? pic + (p == Front::NET ? "net" : "levels") : "");
              whole(300 + i, p == Front::NET ? 46 : 42, at + fmt(", %s, row %d", p == Front::NET ? "multiplayer" : "levels", i));
            }
            front.opt = 0, front.follow = true, draw(), draw();
            front.notice = "The level cannot be written to the disk.", draw(), draw(shot ? pic + (p == Front::NET ? "netsay" : "levelsay") : "");
            check(front.strip || front.roll[1].at > front.roll[1].most - 1, at + ": an answer can be seen");
            front.notice.clear();
          }
          finder.shut();
          front.go(Front::HOME);
        }
    w = 960, h = 432, front.size = 100;
  }
  void title() {  // all entries are there without rolling, also those of a game that has begun
    const SaveData was = saves.held;
    front.size = 100;
    for (const bool begun : {false, true})
      for (auto &p : {std::pair<int, int>{960, 432}, {960, 540}, {720, 540}, {1280, 1024}})
        for (const bool glass : {true, false}) {
          w = p.first, h = p.second, touch.on = glass;
          if (begun) saves.held.secs = 100, saves.held.jobs = 1;
          front.go(Front::HOME), front.sel = 0;
          draw(), draw(fmt("%s-%dx%d-%s", begun ? "begun" : "new", w, h, glass ? "glass" : "keys"));
          check(front.roll[0].most == 0, fmt("the title at %d x %d needs no rolling: %.0f too high", w, h, front.roll[0].most));
          for (int i = 0; i < (int)front.items().size(); i++) whole(i, 38, fmt("title at %d x %d, entry %d", w, h, i));
          front.go(Front::OPTIONS), front.sel = entry(4), draw(), draw(begun ? "" : fmt("sub-%dx%d-%s", w, h, glass ? "glass" : "keys"));
          front.go(Front::HOME);
          saves.held = was;
        }
    w = 960, h = 432, touch.on = false;
  }
  void hover() {  // what the mouse is on lights up, also beside an open page
    touch.on = false, w = 960, h = 540;
    front.go(Front::HOME), front.pageT = 9, front.roll[0].at = 0, draw(), draw();
    auto to = [&](int id) {
      const Front::Spot *s = spot(id);
      check(s, "there is such an entry");
      if (!s) return;
      const vec2 p = share({s->x + s->w * .5f, s->y + s->h * .5f});
      front.point(p.x, p.y), still();
    };
    if (const Front::Spot *s = spot(entry(4))) {  // on the word: the strip that can be pressed is longer while no page is open
      const vec2 p = share({s->x + 60, s->y + s->h * .5f});
      drag(p, p), draw(), still();
    }
    check(front.page == Front::OPTIONS && front.hot == entry(4), "the entry that was pressed stays lit under the mouse");
    to(entry(2)), draw("hover");
    check(front.page == Front::OPTIONS && front.hot == entry(2) && front.sel == entry(4), "the next one lights up, and the page stays");
    to(201);
    check(front.hot == -1, "nothing on the left is lit when the mouse is on the page");
    to(entry(3)), key(K_DOWN);
    check(front.hot == -1, "nor when the keys are used");
    touch.on = true, to(entry(2)), draw(), still();
    check(front.hot == -1, "nor by a finger that is gone");
    touch.on = false, front.go(Front::HOME), w = 960, h = 432;
  }
  void pages() {  // from one page straight to the next
    touch.on = true, front.go(Front::HOME), front.roll[0].at = 0, front.pageT = 9, draw();
    static const std::pair<int, Front::Page> P[] = {{2, Front::KEYS}, {4, Front::OPTIONS}, {3, Front::STATS}, {2, Front::KEYS}, {9, Front::NET}, {11, Front::LEVELS}, {4, Front::OPTIONS}, {1, Front::CHART}};
    for (auto &p : P) {
      front.sel = std::max(0, front.sel);
      if (!spot(entry(p.first))) front.roll[0].at = entry(p.first) * 46.f, draw();
      check(tap(entry(p.first)) && front.page == p.second, fmt("entry %d opens its page at once, page is %d", p.first, (int)front.page));
      draw();
    }
    key(K_PAUSE);
    check(front.page == Front::HOME && game.mode == Game::PAUSE, "the map leads back to the menu");
    front.roll[0].at = 0;
    draw(), tap(entry(2)), front.roll[0].at = 1e6f, draw();
    tap(entry(5));
    check(!front.quit && front.asked && front.page == Front::HOME, "QUIT from a page asks first");
    front.go(Front::KEYS), front.sel = entry(2), front.roll[0].at = 0, draw(), tap(entry(0));
    check(game.mode == Game::PLAY, "RESUME works from a page");
    game.pause();
    // a finger that slides rolls the page and presses nothing
    front.size = 200, front.go(Front::OPTIONS), front.pageT = 9, front.sel = entry(4), draw(), draw();
    const int was = front.size;
    drag({.6f, .8f}, {.6f, .4f});
    check(front.roll[1].at > 20 && front.size == was && front.page == Front::OPTIONS, fmt("a page is rolled by %.0f", front.roll[1].at));
    front.size = 100, front.go(Front::OPTIONS), draw(), draw();
    const Front::Spot s = *spot(200);
    const vec2 more = share({s.x + s.w - 40, s.y + s.h * .5f});
    drag(more, more);
    check(front.size == 110, fmt("the size goes up: %d", front.size));
    const bool music = snd.music;
    for (int i = 0; i < 5; i++) draw(), drag(more, more);
    check(front.size == 160 && snd.music == music, fmt("and goes on as long as the mouse stays where it is: %d", front.size));
    draw(), front.wheel = -2, still(), draw(), drag(more, more);
    check(front.size == 160, "but not when the page has been rolled under it");
    snd.music = music;
    front.size = 10, front.go(Front::OPTIONS), draw(), draw();
    for (const float right : {0.f, 1.f}) {
      const Front::Spot o = *spot(200);
      const vec2 p = share({front.valueX + (right ? 60 : -60), o.y + o.h * .5f});
      drag(p, p), draw();
      check(front.size == (right ? 20 : 10), fmt("at the smallest size the other arrow works: %d", front.size));
    }
    // another canvas: the mouse is still where it was in the picture
    front.size = 300, front.go(Front::OPTIONS), front.sel = entry(4), touch.on = false, draw(), draw();
    tap(Front::NORMAL), draw(), still();
    check(front.size == 100 && front.hot == -1 && front.mouse.x > front.tall() * w / h * .7f, "nothing on the left lights up for a mouse at the lower right");
    // the line under QUIT
    front.size = 200, front.go(Front::HOME), front.sel = entry(5), front.follow = true, draw(), draw();
    tap(entry(5)), draw(), draw();
    check(front.asked && !front.quit && front.roll[0].at > front.roll[0].most - 1, "what QUIT says about it can be seen");
    front.asked = false, touch.on = true, front.size = 110;
    front.at(9);
    check(front.sel == entry(9), "a page that was opened in another way has its entry");
    front.go(Front::OPTIONS);
    for (int i = 0; i < 40; i++) front.option(0, 1);
    check(front.size == 300, "and ends at 300");
    for (int i = 0; i < 40; i++) front.option(0, -1);
    check(front.size == 10, "and at 10");
    draw(), tap(Front::NORMAL);
    check(front.size == 100, "and comes back to normal");
  }
  void map() {
    w = 960, h = 432, touch.on = true;
    front.size = 100, front.go(Front::HOME), draw();
    front.openMap(false);
    check(fabsf(chart.cur.x - 360.f * w / h) < 1 && fabsf(chart.cur.y - 360) < 1, "the cross begins in the middle of the map");
    draw();
    still(40);
    Input &in = gSeat->in;
    in = Input();
    auto put = [&](float ax, float bx) { touch.move(1, ax, .5f, held, in), touch.move(2, bx, .5f, held, in), still(); };
    gSeat->dash.pinOn = false;
    for (int k = 0; k < 9; k++) {
      front.point(.45f, .5f), front.press = true;  // the first finger does for the mouse as well
      touch.down(1, .45f, .5f, held, in), touch.down(2, .55f, .5f, held, in), still();
      for (int i = 1; i <= 10; i++) front.point(.45f - .025f * i, .5f), put(.45f - .025f * i, .55f + .025f * i);
      if (k & 1) touch.up(2, held, in), still(), touch.up(1, held, in);
      else touch.up(1, held, in), touch.up(2, held, in);
      front.press = false, front.click = true, still(30);
    }
    check(!gSeat->dash.pinOn, "two fingers set no pin");
    // the thumb stays, the other finger comes back elsewhere
    chart.magTo = chart.mag = 1, chart.look = {gSeat->hero.p.x, gSeat->hero.p.z};
    front.point(.3f, .5f), front.press = true;
    touch.down(1, .3f, .5f, held, in), touch.down(2, .7f, .5f, held, in), still();
    put(.3f, .71f), put(.3f, .7f), touch.up(2, held, in), still();
    touch.down(2, .4f, .5f, held, in), still();
    const vec2 look = chart.look;
    put(.3f, .401f);
    check(len(chart.look - look) < 8, fmt("a second pinch does not move the map: %.1f m", len(chart.look - look)));
    touch.up(1, held, in), touch.up(2, held, in), front.press = false, front.click = true, still(3);
    // and two that only touch
    front.point(.4f, .5f), front.press = true;
    touch.down(1, .4f, .5f, held, in), still(), touch.down(2, .6f, .5f, held, in), touch.up(2, held, in), touch.up(1, held, in);
    front.press = false, front.click = true, still(3);
    check(!gSeat->dash.pinOn, "two fingers that do not move set no pin");
    chart.magTo = 99, still(120);
    check(fabsf(ink.W / chart.mag * 3.28084f - 300) < 3, fmt("as close as it goes, %.0f feet fill the width", ink.W / chart.mag * 3.28084f));
    draw("map-close");
    drag({.4f, .5f}, {.4f, .5f}), draw("map-pin");
    check(gSeat->dash.pinOn, "a tap sets a pin");
    touch.layout();
    const auto p = std::find_if(touch.pads.begin(), touch.pads.end(), [](const Touch::Pad &a) { return a.key == K_X; });
    check(p != touch.pads.end(), "there is a button to clear it");
    if (p != touch.pads.end()) touch.down(3, p->x / ink.W, p->y / ink.H, held, in), still(), touch.up(3, held, in), still();
    check(!gSeat->dash.pinOn, "and it does");
    touch.layout();
    check(touch.pads.size() == 1, "then the button is gone");
    const vec2 l{(chart.panel.x + 20) / ink.W, (chart.panel.y + 20) / ink.H};
    drag(l, l);
    check(!gSeat->dash.pinOn, "a tap on the legend sets no pin");
    for (int size : {10, 100, 300}) {
      front.size = size, chart.open(gSeat->hero.p), chart.openT = 1, draw(), draw(fmt("map-%d", size));
      check(chart.panel.w <= ink.W * .46f && chart.panel.y + chart.panel.h < ink.H - 140, fmt("at %d%% the legend leaves room", size));
    }
    front.size = 100, touch.on = false, w = 720, h = 540, front.go(Front::CHART), drag({.4f, .5f}, {.4f, .5f}), chart.magTo = chart.mag = 1.1f, draw("map-narrow"), draw("map-narrow"), key(K_X), w = 960;
    drag({.4f, .5f}, {.4f, .5f}), draw("map-keys");
    check(gSeat->dash.pinOn && chart.clear.w > 0, "with a mouse there is a button too");
    const vec2 c{(chart.clear.x + 9) / ink.W, (chart.clear.y + 9) / ink.H};
    drag(c, c);
    check(!gSeat->dash.pinOn, "which works");
    drag({.4f, .5f}, {.4f, .5f});
    key(K_X);
    check(!gSeat->dash.pinOn, "and so does X");
    h = 432, key(K_PAUSE);
  }
  void kept() {  // the size is in the saved game
    const SaveData was = saves.held;
    SaveData d, back;
    front.size = 170;
    saves.keep(d);
    check(Saves::parse(Saves::text(d), back) && back.size == 170, fmt("the size is saved: %d", back.size));
    saves.held.size = 170, front.size = 100, saves.options();
    check(front.size == 170, "and comes back");
    saves.held = was, saves.options(), front.size = 100;
  }
  void mouse() {  // sideways it steers the board, and nothing else
    game.mode = Game::PLAY;
    touch.on = ink.glass = false;
    Input &in = gSeat->in;
    in = Input();
    const PMode mode = gSeat->hero.mode;
    check(mode == PM_BOARD, "he is on the board");
    auto swipe = [&](float by, int n = 1) {
      for (int i = 0; i < n; i++) game.mouseSteer.push += by, in.mx += by, still();
    };
    swipe(16);
    const float little = in.lean;
    check(little > .05f && little < .2f, fmt("a little mouse is a little lean: %.2f", little));
    const float yaw = gSeat->sk8->yaw;
    swipe(6, 20);
    const float slow = fabsf(wrapPi(gSeat->sk8->yaw - yaw)), far = in.lean;
    check(slow > .02f && far > little && far <= 1, fmt("going on leans him to %.2f and turns him by %.2f", far, slow));
    swipe(400);
    check(in.lean > .9f && in.lean <= 1, "a long way is as much as a key");
    swipe(-800);
    check(in.lean < 0, "and the other way");
    still(90);
    check(in.lean == 0, "the mouse at rest steers nothing");
    in.down[K_LEFT] = true, swipe(100);
    check(in.lean == 0, "keys go first");
    in.down[K_LEFT] = false, still();
    check(in.lean == 0, "and nothing is left over from before");
    game.pause(), swipe(100);
    check(in.lean == 0, "nor does it steer in the menu");
    game.mode = Game::PLAY, gSeat->hero.mode = PM_FOOT, in = Input();
    const float look = mcam.yaw;
    swipe(100);
    check(in.lean == 0 && fabsf(wrapPi(mcam.yaw - look)) > .1f, "on foot it looks around as before");
    gSeat->hero.mode = mode, in = Input();
    swipe(100);
    touch.down(5, .7f, .4f, held, in), still();
    check(in.lean == 0, "a finger on the glass ends the steering of the mouse");
    touch.up(5, held, in), touch.on = ink.glass = false, still();
  }
  void stick() {
    game.mode = Game::PLAY;
    touch.on = true, ink.glass = true;
    touch.none(), touch.fingers.clear(), held = Held();
    Input &in = gSeat->in;
    in = Input();
    const vec2 at{.16f, .7f};
    auto push = [&](float x, float y) { touch.move(7, at.x + x * Touch::R0 / Touch::canvas(1, 0).x, at.y + y * Touch::R0 / Touch::tall(), held, in); };
    touch.down(7, at.x, at.y, held, in);
    float was = 0;
    bool grows = true;
    for (float x = .1f; x < 1.01f; x += .1f) push(x, 0), grows &= in.lean > was, was = in.lean;
    check(grows && was > .97f, fmt("the further the thumb, the more he leans, up to %.2f", was));
    push(.3f, 0);
    check(in.lean > .02f && in.lean < .25f, fmt("a little is little: %.2f", in.lean));
    push(-.5f, -.5f);
    check(in.lean < -.1f && in.down[K_UP], "to the left while he pushes");
    // the board turns by as much
    float turn[3] = {};
    for (int k = 0; k < 3; k++) {
      Skater s = *gSeat->sk8;
      s.st = SK_GROUND, s.steer = 0, s.manual = false, s.tow = -1;
      Input i;
      if (k == 2) i.down[K_RIGHT] = true;
      i.lean = k == 0 ? .3f : k == 1 ? 1.f : 0.f;
      const float y0 = s.yaw;
      for (int n = 0; n < 30; n++) s.steer = damp(s.steer, 0, 0, DT), s.step(i);
      turn[k] = wrapPi(s.yaw - y0);
    }
    printf("a quarter of a second of lean .3, 1 and of a key turn the board by %.3f, %.3f and %.3f\n", turn[0], turn[1], turn[2]);
    check(turn[0] > .02f && turn[0] < turn[1] * .45f && fabsf(turn[1] - turn[2]) < 1e-4f, "a third of the way turns by a third, all the way by as much as a key");
    // at the wheel
    const PMode mode = gSeat->hero.mode;
    gSeat->hero.mode = PM_CAR;
    push(0, -.7f);
    check(in.down[K_UP] && !in.down[K_DOWN], "forwards is gas");
    push(.6f, -.15f);
    check(!in.down[K_UP] && !in.down[K_DOWN] && in.down[K_RIGHT], "to the side is only steering");
    push(.5f, .6f);
    check(!in.down[K_UP] && in.down[K_DOWN] && in.down[K_RIGHT], "backwards is the brake, and he can steer");
    push(0, -.7f);
    touch.fingers.push_back({8, Touch::Finger::PRESS, K_UP, {0, 0}, {0, 0}});
    touch.up(8, held, in);
    check(in.down[K_UP], "the stick keeps the gas when the button is let go");
    touch.layout();
    const auto brake = std::find_if(touch.pads.begin(), touch.pads.end(), [](const Touch::Pad &a) { return a.key == K_DOWN; });
    check(brake != touch.pads.end(), "there is a button to brake");
    if (brake != touch.pads.end()) {
      const vec2 c = Touch::canvas(1, 1);
      touch.down(9, brake->x / c.x, brake->y / c.y, held, in);
      check(in.down[K_DOWN] && !in.down[K_UP], "the button brakes, whatever the stick says");
      touch.up(9, held, in);
      check(!in.down[K_DOWN] && in.down[K_UP], "and then the stick has the gas again");
    }
    touch.up(7, held, in);
    check(!in.down[K_UP] && in.lean == 0, "and lets go of it");
    gSeat->hero.mode = mode;
    in = Input();
    touch.on = false;
  }
};
static void testSizes() {
  SizesTest T;
  if (!T.q.begin()) return;
  T.sizes();  // the title
  T.title();
  front.leave();
  game.mode = Game::PLAY;
  game.pause();
  T.sizes();
  T.hover();
  T.pages();
  T.map();
  T.mouse();
  T.stick();
  T.kept();
  check(!glGetError(), "OpenGL has nothing to complain about");
  printf("%d pictures\n", T.pictures);
  T.q.end();
}
