// Opt-in automated test hook for Android (compiled only with -DGRIDLOCK_TEST_HOOK, via gradle -PtestHook=1).
// Reads touch commands from files/test_cmd.txt and writes state telemetry to files/test_state.txt.
// Every command is routed through Window::event() so Touch, Front and gameplay see normal finger events.

struct TestHook {
  struct FingerCmd {
    long long id;
    float x0, y0, x1, y1;
    double start, moveEnd, end;
    bool slide;
  };
  std::vector<FingerCmd> active;
  long long frame = 0, nextId = 9000;
  int glErr = 0, fpsFrames = 0;
  float fps = 0;
  double fpsAt = 0, wroteAt = 0;
  bool dirty = true;

  static const char *modeName(Game::Mode m) {
    switch (m) {
      case Game::TITLE: return "TITLE";
      case Game::PLAY: return "PLAY";
      case Game::REPLAY: return "REPLAY";
      case Game::PAUSE: return "PAUSE";
      case Game::EDIT: return "EDIT";
    }
    return "?";
  }
  static const char *pageName(Front::Page p) {
    switch (p) {
      case Front::HOME: return "HOME";
      case Front::KEYS: return "KEYS";
      case Front::OPTIONS: return "OPTIONS";
      case Front::STATS: return "STATS";
      case Front::CHART: return "CHART";
      case Front::NET: return "NET";
      case Front::LEVELS: return "LEVELS";
      case Front::MOVE: return "MOVE";
    }
    return "?";
  }
  static const char *heroModeName(PMode m) {
    switch (m) {
      case PM_FOOT: return "FOOT";
      case PM_BOARD: return "BOARD";
      case PM_CAR: return "CAR";
      case PM_BIKE: return "BIKE";
      case PM_RAGDOLL: return "RAGDOLL";
      case PM_SWIM: return "SWIM";
      case PM_ENTER: return "ENTER";
    }
    return "?";
  }
  static const char *cityStr() { return gCity == MELBOURNE ? "melbourne" : gCity == NEW_YORK ? "newyork" : "own"; }

  static void sendFinger(Window &win, DeskEvent::Kind kind, long long id, float nx, float ny) {
    float w = 1, h = 1;
    win.desk.points(w, h);
    DeskEvent e;
    e.kind = kind;
    e.finger = id;
    e.x = clampf(nx, 0.f, 1.f) * w;
    e.y = clampf(ny, 0.f, 1.f) * h;
    e.glass = true;
    e.ours = true;
    win.event(e);
  }

  void clear(Window &win) {
    for (const auto &f : active) sendFinger(win, DeskEvent::FINGER_UP, f.id, f.x1, f.y1);
    active.clear();
  }

  void readCmds(Window &win, double t) {
    const std::string dir = disk::games();
    if (dir.empty()) return;
    const std::string path = dir + "/test_cmd.txt";
    FILE *fp = disk::read(path);
    if (!fp) return;
    char buf[4096];
    const size_t n = fread(buf, 1, sizeof buf - 1, fp);
    buf[n] = 0;
    fclose(fp);
    disk::drop(path);
    dirty = true;
    char *line = buf;
    while (line && *line) {
      char *nl = strchr(line, '\n');
      if (nl) *nl++ = 0;
      char op[32] = {};
      if (sscanf(line, "%31s", op) == 1) {
        if (!strcmp(op, "clear")) {
          clear(win);
        } else if (!strcmp(op, "tap")) {
          float x = 0, y = 0;
          if (sscanf(line, "%*s %f %f", &x, &y) == 2) {
            const long long id = ++nextId;
            sendFinger(win, DeskEvent::FINGER_DOWN, id, x, y);
            active.push_back({id, x, y, x, y, t, t + .04, t + .08, false});
          }
        } else if (!strcmp(op, "hold") || !strcmp(op, "slide")) {
          int rawId = 0, ms = 100;
          float x0 = 0, y0 = 0, x1 = 0, y1 = 0;
          if (sscanf(line, "%*s %d %f %f %f %f %d", &rawId, &x0, &y0, &x1, &y1, &ms) == 6) {
            const long long id = 9000 + (rawId & 0xfff);
            for (size_t i = 0; i < active.size(); i++)
              if (active[i].id == id) {
                sendFinger(win, DeskEvent::FINGER_UP, id, active[i].x1, active[i].y1);
                active.erase(active.begin() + (long)i);
                break;
              }
            const double dur = std::max(.02, ms * .001);
            const bool slide = !strcmp(op, "slide");
            const double moveEnd = slide ? t + dur : t + std::min(.1, dur * .5);
            sendFinger(win, DeskEvent::FINGER_DOWN, id, x0, y0);
            active.push_back({id, x0, y0, x1, y1, t, moveEnd, t + dur, slide});
          }
        }
      }
      line = nl;
    }
  }

  void pumpFingers(Window &win, double t) {
    for (size_t i = 0; i < active.size();) {
      const FingerCmd f = active[i];
      const double span = std::max(1e-4, f.moveEnd - f.start);
      const float u = clampf((float)((t - f.start) / span), 0.f, 1.f);
      const float x = lerp(f.x0, f.x1, u), y = lerp(f.y0, f.y1, u);
      if (t >= f.end) {
        sendFinger(win, DeskEvent::FINGER_UP, f.id, f.x1, f.y1);
        active.erase(active.begin() + (long)i);
        dirty = true;
      } else {
        sendFinger(win, DeskEvent::FINGER_MOVE, f.id, x, y);
        i++;
      }
    }
  }

  void writeState(const Window &win) const {
    const std::string dir = disk::games();
    if (dir.empty()) return;
    std::string out;
    out.reserve(4096);
    out += fmt("ready=%d\n", win.ready ? 1 : 0);
    out += fmt("frame=%lld\n", frame);
    out += fmt("fps=%.1f\n", fps);
    out += fmt("gl_err=%d\n", glErr);
    out += fmt("sane_count=%d\n", gTestSane);
    out += fmt("city=%s\n", cityStr());
    out += fmt("mode=%s\n", modeName(game.mode));
    out += fmt("page=%s\n", pageName(front.page));
    out += fmt("menu_size=%d\n", front.size);
    out += fmt("pin=%d\n", gSeat->dash.pinOn ? 1 : 0);
    out += fmt("board_yaw=%.4f\n", gSeat->sk8->yaw);
    out += fmt("chart_mag=%.4f\n", chart.mag);
    out += fmt("chart_mag_to=%.4f\n", chart.magTo);
    out += fmt("hero_mode=%s\n", heroModeName(gSeat->hero.mode));
    out += fmt("pos=%.3f %.3f %.3f\n", gSeat->hero.p.x, gSeat->hero.p.y, gSeat->hero.p.z);
    out += fmt("speed=%.3f\n", len(gSeat->hero.v));
    out += fmt("yaw=%.4f\n", gSeat->hero.yaw);
    out += fmt("cam_yaw=%.4f\n", game.shown.mode == PM_BOARD ? cam.yaw : mcam.yaw);
    out += fmt("hp=%.3f\n", gSeat->hero.hp);
    out += fmt("armor=%.3f\n", gSeat->hero.armor);
    out += fmt("cash=%ld\n", gSeat->hero.cash);
    out += fmt("veh=%d\n", gSeat->hero.veh);
    out += fmt("weapon=%d\n", gSeat->hero.weapon);
    out += fmt("heat=%.3f\n", gSeat->hero.heat);
    out += fmt("dead=%d\n", gSeat->hero.dead ? 1 : 0);
    out += fmt("busted=%d\n", gSeat->hero.busted ? 1 : 0);
    out += fmt("ride_ready=%d\n", hud.rideA > .3f ? 1 : 0);
    out += fmt("sk8_st=%d\n", (int)gSeat->sk8->st);
    out += fmt("sk8_score=%lld\n", (long long)gSeat->sk8->score);
    out += fmt("sk8_best=%lld\n", (long long)gSeat->sk8->best);
    out += fmt("way=%.2f %.2f %.2f %.2f\n", front.tally.way[0], front.tally.way[1], front.tally.way[2], front.tally.way[3]);
    out += fmt("stolen=%d\n", front.tally.stolen);
    out += fmt("secs=%.2f\n", front.tally.secs);
    out += fmt("win=%d %d %d %d\n", win.pw, win.ph, R.W, R.H);
    out += fmt("touch_on=%d\n", touch.on ? 1 : 0);
    out += fmt("active_fingers=%zu\n", active.size());

    float bestD = 1e9f, bestDx = 0, bestDz = 0;
    int bestK = -1;
    for (const Vehicle &c : cars.v) {
      if (!c.on || c.wrecked || c.id == gSeat->hero.veh || c.s().cls != VC_CAR) continue;
      const float dx = c.p.x - gSeat->hero.p.x, dz = c.p.z - gSeat->hero.p.z;
      const float d = sqrtf(dx * dx + dz * dz);
      if (d < bestD) bestD = d, bestDx = dx, bestDz = dz, bestK = c.kind;
    }
    if (bestK >= 0) out += fmt("near_car=%.2f %.2f %.2f %d\n", bestD, bestDx, bestDz, bestK);

    // Front spots use the canvas of the menus.
    const float fH = front.tall(), fW = fH * std::max(1, win.pw) / std::max(1, win.ph);
    const auto items = front.items();
    for (const auto &s : front.spots.all) {
      std::string label;
      if (front.page != Front::CHART && s.id >= 0 && s.id < (int)items.size())
        label = items[(size_t)s.id].first;
      else if (s.id == 99)
        label = "BACK";
      else if (front.page == Front::OPTIONS && s.id >= 200 && front.what(s.id - 200) == Front::TOUCH_)
        label = "TOUCH CONTROLS";
      else if (s.id == Front::NORMAL)
        label = "NORMAL SIZE";
      else
        label = fmt("%d", s.id);
      out += fmt("spot=%.4f %.4f|%s\n", (s.x + s.w * .5f) / fW, (s.y + s.h * .5f) / fH, label.c_str());
    }

    // Touch pads use Touch::tall() canvas coordinates.
    touch.layout();
    const float tH = Touch::tall(), tW = tH * std::max(1, win.pw) / std::max(1, win.ph);
    if (Touch::inGame() || Touch::moving())  // the canvas of the other pages has another size
      out += fmt("stick=%.4f %.4f\n", touch.stick().x / tW, touch.stick().y / tH);
    for (const auto &p : touch.pads) {
      const char *label = p.word && p.word[0] ? p.word : p.key == K_METHOD ? "MAP" : p.key == Touch::NEXT_WEAPON ? "WEAPON" : "?";
      out += fmt("pad=%.4f %.4f|%s\n", p.x / tW, p.y / tH, label);
    }

    const std::string tmp = dir + "/test_state.tmp";
    const int fd = disk::create(tmp);
    if (fd >= 0) {
      disk::put(fd, out.data(), out.size());
      disk::shut(fd);
      disk::move(tmp, dir + "/test_state.txt");
    }
  }

  void step(Window &win, bool force = false) {
    const double t = now();
    while (GLenum e = glGetError()) {
      (void)e;
      glErr++;
    }
    frame++;
    fpsFrames++;
    if (fpsAt == 0) fpsAt = t;
    if (t - fpsAt >= 1.0) {
      fps = (float)(fpsFrames / (t - fpsAt));
      fpsFrames = 0;
      fpsAt = t;
    }
    readCmds(win, t);
    pumpFingers(win, t);
    if (force || dirty || t - wroteAt >= .15) {
      writeState(win);
      wroteAt = t;
      dirty = false;
    }
  }
};
static TestHook testHook;
static void testHookStep(Window &win, bool force) { testHook.step(win, force); }
