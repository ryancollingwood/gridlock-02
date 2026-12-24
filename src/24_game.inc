// ============================================================================
//  24. GAME LOOP + WINDOW
// ============================================================================

struct Game {
  enum Mode { TITLE, PLAY, REPLAY, PAUSE } mode = TITLE;
  double acc = 0;
  Snap prev, cur, shown;
  float liveTime = 0;
  int variant = 0;
  Moment clip;
  float hour0 = 0, rain0 = 0, wet0 = 0, fog0 = 0;
  bool again = false;  // the weather to come back to; again: the same moment is shown once more
  // show is called between the stages with the share of the work that is done, so that the window can say something meanwhile.
  void init(const std::function<void(float)> &show = [](float) {}) {
    ink.init();
    R.makeNoise();
    show(.1f);
    R.init(show);
    ui.init();
    show(.55f);
    W.init(show);
    chart.init();
    if (!melbourne()) Kit().puddles();
    {
      Mesh m;
      MB b(&m);
      buildBoard(b, Kit::tBoard);
      gBoardMesh.upload(m);
    }
    W.stream(homePoint(), {0, 0, 0}, true);
    show(.75f);
    cars.init();
    carArt.init();
    show(.85f);
    bikeArt.init();
    helmetArt.init();
    show(.9f);
    life.init();
    traffic.init();
    police.init();
    missions.init();
    placesArt.init();
    show(.95f);
    snd.prepare();
    gSeat->player->well = homePoint();
    gSeat->sk8->respawn(homePoint(), melbourne() ? -PI / 2 : 0);
    gSeat->sk8->fade = 1;
    gSeat->sk8->animate();
    for (int i = 0; i < 4; i++) tick(false);
    prev = cur;
    cam.snapTo(cur);
  }
  // One small thing of every kind in daylight, at night and in the rain, drawn behind the loading picture: the graphics driver finishes a shader when something
  // is first drawn with it, and nobody should meet that pause in the street.
  void warm(GLuint fb, int pw, int ph, float scale, const std::function<void(float)> &show = [](float) {}) {
    const Env sky = gEnv;
    const Puddle at = gPuddles.empty() ? Puddle{homePoint().x, homePoint().z, 1, 1} : gPuddles[0];
    View v;
    v.eye = {at.x - 5, 1.6f, at.z};
    v.at = {at.x, 1.4f, at.z};
    static const Mat mat[FM_N] = {M_METAL, M_ASPHALT, M_BRICK, M_SHOPWIN, M_SIGN, M_PANE};
    GpuMesh one[FM_N];
    for (int k = 0; k < 2 * FM_N; k++) {
      const int f = k % FM_N;
      Mesh m;
      MB b(&m);
      b.st = S(0x808080, mat[f]);
      b.quad({at.x, .3f, at.z - 1}, {at.x, .3f, at.z + 1}, {at.x, 2, at.z + 1}, {at.x, 2, at.z - 1});
      if (!one[f].vb) one[f].upload(m);
      show((k + 1.f) / (2 * FM_N));
      R.resize(std::max(64, (int)(pw * scale)), std::max(64, (int)(ph * scale)));
      gEnv.hour = k < FM_N ? 16 : 21.5f;
      gEnv.rain = gEnv.wet = k < FM_N ? 0 : 1;
      R.insts.clear();
      R.lights.clear();
      R.statics.assign(1, &one[f]);
      R.glassy = R.statics;
      R.fades.assign(1, {&one[f], .25f + k % 4 * .25f, false});
      R.fades.push_back({&one[f], k % 4 * .25f, true});
      R.inst(&one[f], mat4());
      for (R.thin = 1; R.thin < 4; R.thin++) R.inst(&one[f], mat4());
      R.thin = 0;
      R.light(v.at, {1, 1, 1}, 30);
      R.parts.assign(3, PartV());
      R.dyn.upload(m, true);
      R.render(v, v.at, fb, pw, ph);
    }
    ui.begin(pw, ph);
    ui.rect(0, 0, 1, 1, {0, 0, 0, 1});
    ui.flush(fb, pw, ph);
    ink.begin(fb, pw, ph);
    ink.box(0, 0, 1, 1, 0, {0, 0, 0, 1});
    chart.render(Chart::Eye(), 9);
    for (auto &q : one) q.free();
    R.statics.clear();
    R.glassy.clear();
    R.fades.clear();
    R.insts.clear();
    R.parts.clear();
    gEnv = sky;
    for (auto &c : R.cs) c = Renderer::Casc();
    R.roofAt = {1e9f, 0, 0};
    R.lastEye = {1e9f, 0, 0};
    for (bool &q : R.tqOn) q = false;
    R.gpuMs = 0;
    R.calm = 0;
    R.scale = 1;
    R.lite = false;  // as if nothing had happened
  }
  // A number that is none spreads to everything it touches. A car or a passer-by who has caught one is gone; the player is put back where he was well a moment
  // ago.
  static bool fine(vec3 p) { return fabsf(p.x) + fabsf(p.y) + fabsf(p.z) < 2e4f; }  // false for NaN as well
  void sane() {
    uint32_t lost = 0;  // a bit for each seat
    for (auto &c : cars.v)
      if (c.on && !(fine(c.p) && fine(c.v) && fine(c.w) && fabsf(c.q.x) + fabsf(c.q.y) + fabsf(c.q.z) + fabsf(c.q.w) < 9)) {
        for (Seat &s : seats()) lost |= (uint32_t)(s.hero.veh == c.id) << s.no();
        cars.remove(c.id);
      }
    for (auto &q : life.npc)
      if (q.on && !(fine(q.p) && fine(q.v))) q.on = false;
    for (Seat &s : seats()) {
      const Turn turn(s);
      putRight(lost >> s.no() & 1);
    }
  }
  static void putRight(bool lost) {
    Player &him = *gSeat->player;
    if (lost || !(fine(gSeat->hero.p) && fine(gSeat->hero.v) && fabsf(gSeat->hero.yaw) < 1e4f) ||
        (gSeat->hero.mode == PM_BOARD && !(fine(gSeat->sk8->pos) && fine(gSeat->sk8->vel) && fabsf(gSeat->sk8->yaw) < 1e4f))) {
      him.toFoot(Player::freeNear(him.well, him.well.y + 1), 0);
      him.board = true;
    } else if (++him.wellT % 60 == 0 && gSeat->hero.mode != PM_RAGDOLL)
      him.well = gSeat->hero.p;
  }
  // Cars that were the traffic's, a job's, a lot's or a police unit's and are nobody's now. The traffic takes them away once they are out of sight; else every
  // one would stand about for ever in the place of another, and after hours of play the streets are empty.
  void nobodys() {
    static uint32_t had[VEH_MAX];
    static int n = 0;
    if (++n % 120) return;
    for (auto &c : cars.v) {
      if (!c.on) continue;
      if (traffic.slot[c.id]) had[c.id] = c.gen;
      if (traffic.slot[c.id] || Player::anyone(c.id)) continue;
      bool own = missions.gift.i == c.id && missions.gift.gen == c.gen;
      auto is = [&](int car, uint32_t gen) { own |= car == c.id && gen == c.gen; };
      for (auto &q : police.u)
        if (q.on) is(q.car, q.gen);
      for (auto &q : missions.car) is(q.i, q.gen);
      for (auto &q : lots.held) is(q.car, q.gen);
      if (own) {
        had[c.id] = c.gen;
        continue;
      }
      if (had[c.id] != c.gen) continue;
      c.mission = false;
      if (isPlayer(c.driver)) c.driver = DR_NONE;
      if (isOther(c.driver)) {
        c.driver = DR_CIVIL;
        if (traffic.adopt(c.id, true)) continue;
        c.in = VehCtl();
        c.in.brk = 1;
      }
      for (auto &q : traffic.stray) is(q.car, q.gen);
      if (!own) traffic.stray.push_back({c.id, c.gen, gTime});
    }
  }
  // What pickups and jobs asked of the cameras. After every tick, and before the mouse has its say for wishes from outside a tick.
  void turnCameras() {
    if (gSeat->viewer.turnOn) cam.yaw = gSeat->viewer.wantOn;
    if (gSeat->viewer.turnOff) mcam.yaw = gSeat->viewer.wantOff;
    gSeat->viewer.turnOn = gSeat->viewer.turnOff = false;
  }
  // The others have no camera here: their own computer says where they look, and they are taken to see from behind their shoulders.
  static void tellOther() {
    const vec3 f = flat(gSeat->viewer.look);
    if (!gSeat->viewer.away) gSeat->viewer.onBoard = gSeat->viewer.offBoard = gSeat->hero.p + vec3{0, 2.2f, 0} - norm(f) * 4.f;
    gSeat->viewer.yaw = atan2f(f.z, f.x);
    if (gSeat->viewer.away && (gSeat->viewer.turnOn || gSeat->viewer.turnOff) && gSeat->viewer.wishes.size() < 100)
      gSeat->viewer.wishes.push_back({gSeat->viewer.turnOn, gSeat->viewer.turnOff, gSeat->viewer.wantOn, gSeat->viewer.wantOff});
    gSeat->viewer.turnOn = gSeat->viewer.turnOff = false;
  }
  // Everybody finds the others on his radar, and sees them.
  static void company() {
    if (gTaken == 1) return;
    std::copy(gMen.now, gMen.now + SEATS, gMen.was);
    for (ManS &m : gMen.now) m.on = false;
    static Snap s;
    for (Seat &a : seats()) {
      const Turn turn(a);
      portrait(s);
      gMen.now[a.no()] = {s.sk, s.pos, s.boardP, s.aim, s.boardQ, s.flags, s.mode, s.veh, s.item, true};
      if (a.name.empty()) a.name = fmt("PLAYER %d", a.no() + 1);
      gMen.name[a.no()] = a.name;
      for (const Seat &b : seats())
        if (&a != &b) a.dash.blip(b.hero.p, MAN_COL[b.no()], BI_FRIEND, true, b.name.c_str());
    }
  }
  void tellViewer() {
    gSeat->viewer.onBoard = cam.eye;
    gSeat->viewer.offBoard = mcam.eye;
    gSeat->viewer.yaw = cam.yaw;
    gSeat->viewer.replaying = replay.on;
    gSeat->viewer.replays = replay.started;
  }
  // The tick of the player whose turn it is.
  static void act(const Input &k, vec3 look) {
    gSeat->dash.blips.clear();
    gSeat->player->lookAlong(look);
    stuntStep(DT);
    gSeat->player->step(k, DT);
    if (gSeat->hero.mode == PM_BOARD) {
      gSeat->sk8->step(k);
      gSeat->player->followBoard();
      if (gSeat->sk8->towCan >= 0)
        gSeat->dash.hint("[E] Grab the bumper", .25f);
      else if (gSeat->sk8->tow >= 0 && gSeat->sk8->towT < 4)
        gSeat->dash.hint("[A] [D] Swing, [SPACE] jump, [E] let go", .25f);
    }
  }
  // One 120 Hz step of the whole world.
  void tick(bool control) {
    Input none;
    const Input &k = control && !missions.keys(gSeat->in) ? gSeat->in : none;
    static double clock = 0;
    if ((float)clock != gTime) clock = gTime;
    clock += DT;
    gTime = (float)clock;
    gEnv.hour = fmodf(gEnv.hour + gEnv.rate * DT / 60, 24.f);
    gEvents.flip();
    whereabouts();
    tellViewer();
    act(k, norm(gSeat->hero.mode == PM_BOARD ? yawDir(cam.yaw) : yawDir(mcam.yaw) + vec3{0, -sinf(mcam.pitch), 0}));
    for (Seat &s : seats())
      if (!s.front()) {
        const Turn turn(s);
        tellOther();
        s.dash.age(DT);
        act(missions.keys(s.in) ? none : s.in, norm(s.viewer.look));
        memset(s.in.hit, 0, sizeof s.in.hit);
      }
    vec3 home = gSeat->hero.p;
    if (mode == TITLE) gSeat->player->pretendAt(front.focus);  // on the title the city lives where the camera flies
    traffic.step(DT);
    trams.step(DT);
    lots.step();
    police.step(DT);
    cars.step(DT);
    for (const Seat &s : seats()) life.fell[s.no()] = s.hero.mode == PM_BOARD && s.sk8->st == SK_BAIL;
    life.step(DT);
    for (Seat &s : seats())
      if (const int h = life.ranInto[s.no()]; h >= 0 && s.hero.mode == PM_BOARD) {
        const Turn turn(s);
        s.sk8->bump(flat(life.npc[h].p - s.sk8->pos));
      }
    if (mode == TITLE)
      gSeat->player->pretendAt(home);
    else
      front.tally.step(DT);
    missions.step(DT);
    nobodys();
    sane();
    prev = cur;
    cur = Snap();
    cur.t = gTime;
    cur.hour = gEnv.hour;
    if (gSeat->hero.mode == PM_BOARD) gSeat->sk8->write(cur);
    gSeat->player->write(cur);
    cars.write(cur);
    life.write(cur);
    police.write(cur);
    trams.write(cur);
    flats.write(cur);
    company();
    gPast.keep(cur);
    recd.push(cur);
    gPast.oldest = recd.oldest();
    turnCameras();
    fx.step(cur, DT);
  }
  // Hands the audio thread everything that can be heard from the camera at this moment (Ears in 08_audio/14_ears.inc).
  void mix() {
    const bool rp = mode == REPLAY && replay.on, brd = shown.mode == PM_BOARD;
    const vec3 eye = rp ? replay.eye : brd ? cam.eye : mcam.oldEye;
    ears.title = mode == TITLE;
    ears.hear(shown, eye,
              rp    ? replay.at - eye
              : brd ? yawDir(cam.yaw)
                    : mcam.oldAt - eye,
              rp, mode == PAUSE, rp && replay.cur < replay.shots.size() ? replay.shots[replay.cur].speed : 1, [](int i) { return life.npc[i].look.fem; });
  }
  float wantRep = 0;
  void startReplay() {
    if (gOnline) return;  // the others do not stop
    if (mode != REPLAY && gSeat->hero.mode == PM_BOARD && gSeat->sk8->st != SK_GROUND && gSeat->sk8->st != SK_BAIL) return;
    if (mode != REPLAY) {
      const Moment *b = gSeat->moments->best();
      again = b && b->id == clip.id;
      clip = b ? *b : lastSeconds();
    } else
      again = true;
    if (clip.beat.empty() && !clip.trick) return;
    variant = again ? variant + 1 : (int)replay.started + 1;
    W.hold = true;
    W.stream(recd.head(clip.trick ? clip.rec.t0 : clip.beat[0].t).pos, {0, 0, 0}, true);  // the place may have been left behind
    if (!replay.start(clip, variant)) {
      if (mode == REPLAY) endReplay();
      W.hold = false;
      return;
    }
    if (mode != REPLAY) {
      liveTime = gTime;
      hour0 = gEnv.hour;
      rain0 = gEnv.rain;
      wet0 = gEnv.wet;
      fog0 = gEnv.fog;
    }
    mode = REPLAY;
    snd.play(SX_TAPE, .8f);
  }
  void endReplay() {
    replay.on = false;
    mode = PLAY;
    W.hold = false;
    gTime = liveTime;
    gEnv.hour = hour0;
    gEnv.rain = rain0;
    gEnv.wet = wet0;
    gEnv.fog = fog0;
    for (auto &q : fx.rip) q.w = 0;
    fx.step(cur, 1e-4f);
    snd.play(SX_TAPE, .5f, 0, 1.2f);
    acc = 0;
    hud.t = 0;
  }
  // Keys that act on the game itself. Returns false when nothing below should see this frame's presses.
  void menu(float dt) {
    auto pressed = [&](Key k) {
      bool h = gSeat->in.hit[k];
      gSeat->in.hit[k] = false;
      return h;
    };  // consumed here, so a frame without a sim tick cannot toggle twice
    front.apply(dt);
    if (mode == TITLE || mode == PAUSE) {
      const Front::Act a = front.steer(gSeat->in, dt);
      if (a == Front::JOIN && !join(front.dest, front.name)) front.notice = guest.why;
      if (a == Front::RESUME) {
        if (mode == TITLE) {
          front.leave();
          acc = DT;
        }
        mode = PLAY;
      }
      memset(gSeat->in.hit, 0, sizeof gSeat->in.hit);
      return;
    }  // the title, the pause menu and the big map
    const bool stunt = gSeat->in.down[K_OLLIE] || (gSeat->hero.mode == PM_BOARD ? gSeat->sk8->st != SK_GROUND || gSeat->sk8->charging
                                                                  : gSeat->hero.mode == PM_BIKE && gSeat->hero.veh >= 0 &&
                                                                      gBikes[gSeat->hero.veh].mode != BM_ROLL);
    if (mode == PLAY && gSeat->in.hit[K_METHOD] && !stunt && !gSeat->hero.dead && !gSeat->hero.busted) {
      gSeat->in.hit[K_METHOD] = false;
      mode = PAUSE;
      front.openMap(true);
      return;
    }  // M is a grab in the air and the map everywhere else
    if (pressed(K_MUSIC)) snd.button();
    if (pressed(K_HELP)) hud.help = !hud.help;
    pressed(K_FULL);
    bool cam_ = pressed(K_CAM), pause = pressed(K_PAUSE), rep = pressed(K_REPLAY);
    if (mode == REPLAY) {
      if (pause || gSeat->in.hit[K_OLLIE] || gSeat->in.hit[K_OK] || gSeat->in.hit[K_ENTER]) {
        endReplay();
        gSeat->in.down[K_OLLIE] = false;
        memset(gSeat->in.hit, 0, sizeof gSeat->in.hit);
      } else if (cam_ || rep)
        startReplay();
    } else if (pause && mode == PLAY) {
      mode = PAUSE;
      front.openPause();
    } else if (mode == PLAY && rep) {
      startReplay();
      if (mode != REPLAY) wantRep = 1.8f;
    } else if (cam_ && mode == PLAY) {
      cam.mode = (cam.mode + 1) % 3;
      mcam.mode = (mcam.mode + 1) % 3;
    }
    if (mode == PLAY && wantRep > 0) {
      wantRep -= dt;
      if (gSeat->hero.mode != PM_BOARD || (gSeat->sk8->st == SK_GROUND && gSeat->sk8->landT > .35f)) {
        wantRep = 0;
        startReplay();
      }
    }  // Z in the air is kept until the landing
  }
  // Advances the replay or the world by dt and returns the camera for this frame. The test harness calls this too.
  View advance(float dt, bool fixed = false) {
    View v;
    bool was = mode == REPLAY;
    menu(dt);
    if (mode == TITLE) knock();
    if (gGuest) return lookOn(dt);
    host.hear(mode == PLAY || mode == PAUSE);
    if (mode == REPLAY) {
      float sdt = 0;
      if (!replay.step(dt, sdt))
        endReplay();
      else {
        shown = replay.snap;
        gTime = shown.t;
        gEnv.hour = shown.hour;
        const auto &x = recd.extra((long)replay.t);
        gEnv.rain = x.rain;
        gEnv.wet = x.wet;
        gEnv.fog = x.fog;
        W.stream(shown.pos, {0, 0, 0});
        fx.step(shown, sdt);
        v = replay.view();
      }
    }
    if (mode != REPLAY) {
      turnCameras();
      if (mode == PLAY) {
        float g = Front::gainOf(front.gain);
        mcam.look(gSeat->in.mx * g, gSeat->in.my * (front.invert ? -g : g));
      }
      if ((mode != PAUSE || gOnline) && !was) acc += dt;
      int n = 0;
      while (acc >= DT * .999 && n < 8) {
        tick(mode == PLAY);
        acc -= DT;
        n++;
        memset(gSeat->in.hit, 0, sizeof gSeat->in.hit);
      }
      if (n == 8 || fixed) acc = 0;
      host.tell(cur);
      mixSnap(shown, prev, cur, fixed ? 1.f : (float)(acc / DT));
      if (gTaken > 1)
        for (int i = 0; i < SEATS; i++) {
          gMen.shown[i] = gMen.now[i];
          if (gMen.was[i].on && gMen.now[i].on) mixIn(gMen.shown[i], gMen.was[i], gMen.now[i], fixed ? 1.f : (float)(acc / DT));
        }
      if (!front.shake) shown.shake = gSeat->sk8->shake = 0;
      float cd = mode == PAUSE && !gOnline ? 0 : dt;
      if (shown.mode == PM_BOARD) {
        v = cam.update(shown, *gSeat->sk8, cd, mode == TITLE);
        mcam.yaw = cam.yaw;
        mcam.init = true;
      } else {
        v = mcam.update(shown, cd);
        cam.yaw = mcam.yaw;
      }
      if (mode == TITLE) v = front.fly(dt);
      if (mode == PLAY) {
        film(v);
        saves.step(dt);
      }
    }
    if (!(fine(v.eye) && fine(v.at) && fabsf(v.fov) < 4)) {
      cam = ChaseCam();
      mcam = ModeCam();
      cam.snapTo(cur);
      mcam.yaw = cam.yaw;
      v = View();
      v.at = gSeat->hero.p + vec3{0, 1.2f, 0};
      v.eye = v.at + vec3{-3, 1, 0};
    }
    if (mode == REPLAY || mode == PAUSE) memset(gSeat->in.hit, 0, sizeof gSeat->in.hit);
    gSeat->in.any = false;
    gSeat->in.mx = gSeat->in.my = 0;
    if (mode != REPLAY) W.stream(mode == TITLE ? front.focus : gSeat->hero.p, gSeat->hero.v);
    return v;
  }
  // ---- going to somebody else's city, from the title ----
  bool join(const Addr &a, const std::string &name) {
    if (gOnline || mode != TITLE || !guest.call(a)) return false;
    guest.introduce(name, saves.held);
    return true;
  }
  void knock() {
    if (guest.state != Guest::CALLING) return;
    guest.hear([] {
      if (saves.held.begun())
        saves.resume();
      else
        saves.anew();
    });
    if (!gGuest) {
      if (guest.state != Guest::OVER) return;
      front.notice = guest.why;
      if (guest.wrongCity >= 0 && guest.wrongCity != (int)gCity && guest.wrongCity <= (int)MELBOURNE && !front.sent)
        front.again(guest.wrongCity, guest.addr.text() + fmt(":%d", guest.addr.port()), "");
      return;
    }
    finder.shut();
    front.leave();
    W.stream(gSeat->hero.p, {0, 0, 0}, true);
    shown = Snap();
    shown.pos = gSeat->hero.p;
    shown.mode = PM_FOOT;
    shown.t = gTime;
    mode = PLAY;
  }
  // A picture for somebody whose city is on another computer: no rules, only what he is told.
  View lookOn(float dt) {
    turnCameras();
    const bool play = mode == PLAY;
    if (play) {
      const float g = Front::gainOf(front.gain);
      mcam.look(gSeat->in.mx * g, gSeat->in.my * (front.invert ? -g : g));
    }
    const vec3 along = norm(gSeat->hero.mode == PM_BOARD ? yawDir(cam.yaw) : yawDir(mcam.yaw) + vec3{0, -sinf(mcam.pitch), 0});
    guest.press(gSeat->in, play, gSeat->hero.mode == PM_BOARD ? cam.eye : mcam.eye, along);
    guest.send(netNow());
    memset(gSeat->in.hit, 0, sizeof gSeat->in.hit);
    gSeat->in.any = false;
    gSeat->in.mx = gSeat->in.my = 0;
    guest.hear([] {});
    if (guest.state == Guest::OVER && !front.quit) front.again((int)gCity, "", guest.why);  // his own city is gone: the program starts afresh
    guest.show(shown, dt);
    if (!front.shake) shown.shake = gSeat->sk8->shake = 0;
    Hero me = gSeat->hero;
    me.look = along;
    gSeat->player->mirror(me);
    View v;
    if (shown.mode == PM_BOARD) {
      v = cam.update(shown, *gSeat->sk8, dt, false);
      mcam.yaw = cam.yaw;
      mcam.init = true;
    } else {
      v = mcam.update(shown, dt);
      cam.yaw = mcam.yaw;
    }
    film(v);
    front.tally.step(dt);
    saves.step(dt);
    if (!(fine(v.eye) && fine(v.at) && fabsf(v.fov) < 4)) {
      cam = ChaseCam();
      mcam = ModeCam();
      cam.snapTo(shown);
      mcam.yaw = cam.yaw;
      v = View();
      v.at = gSeat->hero.p + vec3{0, 1.2f, 0};
      v.eye = v.at + vec3{-3, 1, 0};
    }
    W.stream(gSeat->hero.p, gSeat->hero.v);
    fx.live = std::min(fx.live, shown.t);
    fx.step(shown, dt);
    return v;
  }
  void frame(float dt, GLuint fb, int pw, int ph, float scale) {
    dt = std::min(dt, .05f);
    View v = advance(dt);
    mix();
    draw(v, dt, fb, pw, ph, scale);
  }
  void draw(const View &v, float dt, GLuint fb, int pw, int ph, float scale) {
    R.resize(std::max(64, (int)(pw * scale)), std::max(64, (int)(ph * scale)));
    R.insts.clear();
    R.lights.clear();
    tellViewer();
    drawCity(v.eye, norm(v.at - v.eye));
    lanternLights(v.eye);
    static Mesh m;
    m.clear();
    MB b(&m);
    const Snap &s = shown;
    Kit::westLive(b, v.eye);
    drawPlayer(b, s, v);
    if (!gSeat->viewer.replaying) drawMen(b, v);
    if ((s.flags & SNF_BOARD) && (s.mode == PM_BOARD || (len(s.boardP - v.eye) > .62f && len(v.eye - s.sk.j[J_HEAD]) > .42f)))
      R.inst(&gBoardMesh, mTrans(s.boardP) * mQuat(s.boardQ));
    drawCrowd(b, s, v);
    drawPolice(b, s, v);
    drawRiders(b, s, v);
    drawVehicles(s, v);
    drawSignals(b, v.eye);
    if (!melbourne())
      harbor.draw(b, v);
    else
      tramArt.draw(b, s, v);
    drawMissions(b, s, v);
    R.dyn.upload(m, true);
    fxArt.emitQuads(v);
    std::copy(fx.rip, fx.rip + 8, R.rip);
    R.render(v, s.pos + vec3{0, .8f, 0}, fb, pw, ph);
    front.paint(mode == PLAY, mode == REPLAY, s, v, dt, fb, pw, ph);
  }
};
static Game game;

// ---- what the window needs besides Cocoa, kept apart so that it can be tried without one ----
// Everything that can be held down: key codes 0-127, then shift, control and the two mouse buttons.
enum { SRC_SHIFT = 128, SRC_CTRL, SRC_LEFT, SRC_RIGHT, SRC_N };
static int mapKey(int code) {
  static const std::pair<int, int> k[] = {
      {13, K_UP},         {126, K_UP},        {1, K_DOWN},       {125, K_DOWN}, {0, K_LEFT},   {123, K_LEFT}, {2, K_RIGHT},  {124, K_RIGHT},
      {49, K_OLLIE},      {38, K_KICK},       {40, K_HEEL},      {37, K_SHOVE}, {32, K_TRE},   {34, K_HARD},  {31, K_IMP},   {45, K_INDY},
      {46, K_METHOD},     {6, K_REPLAY},      {8, K_CAM},        {15, K_RESET}, {11, K_MUSIC}, {35, K_PAUSE}, {53, K_PAUSE}, {48, K_HELP},
      {3, K_ENTER},       {5, K_BOARD},       {4, K_HORN},       {14, K_ACT},   {12, K_Q},     {7, K_X},      {9, K_V},      {17, K_T},
      {18, K_1},          {19, K_2},          {20, K_3},         {21, K_4},     {23, K_5},     {36, K_OK},    {76, K_OK},    {SRC_SHIFT, K_MANUAL},
      {SRC_CTRL, K_FIRE}, {SRC_LEFT, K_FIRE}, {SRC_RIGHT, K_AIM}};
  for (auto &q : k)
    if (q.first == code) return q.second;
  return -1;
}
struct Held {
  bool on[SRC_N] = {};
  // An action stays down as long as one of its sources is: letting go of the mouse does not stop the fire that CTRL holds.
  void set(int src, bool d, Input &in) {
    if (src < 0 || src >= SRC_N || on[src] == d) return;
    on[src] = d;
    const int k = mapKey(src);
    if (d) in.any = true;
    if (k < 0) return;
    bool any = false;
    for (int i = 0; i < SRC_N && !any; i++) any = on[i] && mapKey(i) == k;
    if (any && !in.down[k]) in.hit[k] = true;
    in.down[k] = any;
  }
  void none(Input &in) {
    memset(on, 0, sizeof on);
    memset(in.down, 0, sizeof in.down);
    memset(in.hit, 0, sizeof in.hit);
    in.mx = in.my = 0;
  }
};
// The time between two pictures as the game should see it, and how often to show one. The clock is read at odd moments, but pictures appear on the beat of the
// screen, so a step close to a whole number of beats becomes one; what was cut off is paid back little by little, so the game never runs fast or slow. A screen
// with more than 90 beats a second gets a picture on every beat only while the work fits with room to spare: an even 60 looks better than a 120 that stumbles.
struct Pacer {
  double hz = 60, last = 0, owe = 0, flip = 0, off = 0, due = 0;
  int each = 1, good = 0, bad = 0, rest = 0, slip = 0;
  bool loose = false;
  void screen(double h) {
    if (!(h >= 24 && h <= 500)) h = 60;
    if (fabs(h - hz) < .5) return;
    hz = h;
    each = h > 90 ? 2 : 1;
    good = bad = rest = 0;
    owe = 0;
  }
  float step(double t) {
    double dt = last > 0 ? std::max(0., t - last) : 1 / hz;
    last = t;
    if (dt > .05) {
      owe = 0;
      return .05f;
    }
    const double P = 1 / hz, n = std::max(1., floor(dt / P + .5));
    off += (fabs(dt - n * P) / P - off) * .03;
    if (off > .22) return (float)dt;  // off: how far from the beat it usually is; a machine that keeps no beat gets the plain time
    owe += dt - n * P;
    if (fabs(owe) > 2 * P) {
      owe -= dt - n * P;
      return (float)dt;
    }
    const double fix = clampf((float)(owe * .05), (float)(-.05 * P), (float)(.05 * P));
    owe -= fix;
    return (float)(n * P + fix);
  }
  // ms: what the slower of processor and graphics needed for the picture.
  void cost(float ms) {
    if (hz <= 90) return;
    if (rest > 0) rest--;
    const double P = 1000 / hz;
    if (each == 1) {
      bad = ms > .95 * P ? bad + 3 : std::max(0, bad - 1);
      if (bad > 60) {
        each = 2;
        bad = good = 0;
        rest = 1800;
      }
    } else {
      good = ms < .7 * P ? good + 1 : 0;
      if (good > 120 && rest <= 0) {
        each = 1;
        good = bad = 0;
      }
    }
  }
  // Seconds to hold a finished picture back so that it goes out on the right beat. Whether handing it over waits for the screen differs from system to system:
  // if it does, flip tells where the beat is, and if not, an even distance to the last one has to do; the hair less lets a delay that crept in wear off.
  double wait(double t) {
    double e = (each > 1 || loose) && flip > 0 ? std::max(flip + (each - .45) / hz, due + (each - .002) / hz) : t;
    if (e < t || e - t > .1) e = t;
    due = e;
    return e - t;
  }
  // The picture was handed over from a to b. For a window that nobody sees, and on some systems always, the program is not held up then: it would draw hundreds
  // a second and empty the battery. Half a second of that and the clock keeps the beat, until the screen does again.
  void shown(double a, double b) {
    if (loose) {
      slip = b - a > .0015 ? slip + 1 : 0;
      if (slip > 10) {
        loose = false;
        slip = 0;
      }
    } else {
      slip = b - flip < .7 / hz ? slip + 1 : std::max(0, slip - 1);
      if (slip > 30) {
        loose = true;
        slip = 0;
      }
    }
    flip = b;
  }
};

#ifndef GAME_TEST
// ---- Cocoa, spoken through the Objective-C runtime --------------------------
template <class Ret, class... A>
static Ret msg(id o, const char *s, A... a) {
  return ((Ret(*)(id, SEL, A...))objc_msgSend)(o, sel_registerName(s), a...);
}
static id cls(const char *n) { return (id)objc_getClass(n); }
static id nsstr(const char *s) { return msg<id>(cls("NSString"), "stringWithUTF8String:", s); }
static bool can(id o, const char *s) { return o && msg<signed char>(o, "respondsToSelector:", sel_registerName(s)); }
static CGRect msgRect(id o, const char *s) {
#if defined(__x86_64__)
  CGRect r;
  ((void (*)(CGRect *, id, SEL))objc_msgSend_stret)(&r, o, sel_registerName(s));
  return r;
#else
  return msg<CGRect>(o, s);
#endif
}
static CGRect toBacking(id v, CGRect a) {
#if defined(__x86_64__)
  CGRect r;
  ((void (*)(CGRect *, id, SEL, CGRect))objc_msgSend_stret)(&r, v, sel_registerName("convertRectToBacking:"), a);
  return r;
#else
  return msg<CGRect>(v, "convertRectToBacking:", a);
#endif
}
// What a program in a folder of its own keeps in a file: its name for the menu bar and the Dock, and that it is a game.
__attribute__((used, section("__TEXT,__info_plist"))) static const char INFO[] =
    R"(<?xml version="1.0" encoding="UTF-8"?><plist version="1.0"><dict><key>CFBundleName</key><string>Gridlock '02</string><key>CFBundleDisplayName</key><string>Gridlock '02</string><key>LSApplicationCategoryType</key><string>public.app-category.games</string><key>NSHighResolutionCapable</key><true/></dict></plist>)";
static double now() {
  static mach_timebase_info_data_t tb;
  if (!tb.denom) mach_timebase_info(&tb);
  return (double)mach_absolute_time() * tb.numer / tb.denom * 1e-9;
}

struct Window {
  id app = nullptr, win = nullptr, view = nullptr, ctx = nullptr;
  Held held;
  Pacer pace;
  bool quit = false, ready = false, fresh = true, grabbed = false, busy = false, menus = true, turning = false;
  int pw = 1, ph = 1;
  float scale = 1;
  double hidden = 0, touched = 0;  // fresh: the picture's place on the screen has changed; busy: a picture is being made; turning: on the way to or from full
                                   // screen, when the system may take the keys away for a moment
  // Looking around with the mouse holds the pointer still and hides it. Both calls count, so each is made once.
  void grab(bool on) {
    if (on == grabbed) return;
    grabbed = on;
    CGAssociateMouseAndMouseCursorPosition(!on);
    if (on)
      CGDisplayHideCursor(kCGDirectMainDisplay);
    else
      CGDisplayShowCursor(kCGDirectMainDisplay);
  }
  bool full() const { return msg<unsigned long>(win, "styleMask") & (1UL << 14); }
  bool seen() const { return msg<unsigned long>(win, "occlusionState") & 2; }
  bool inside(CGPoint q, float edge) const {
    const CGSize b = msgRect(view, "bounds").size;
    return q.x >= edge && q.y >= edge && q.x < b.width - edge && q.y < b.height;
  }
  // The player has gone elsewhere: nothing stays pressed, the pointer is free and the street waits.
  void away() {
    held.none(gSeat->in);
    front.press = false;
    if (turning) return;
    grab(false);
    if (ready && game.mode == Game::PLAY) {
      game.mode = Game::PAUSE;
      front.openPause();
    }
  }
  // The gas is W and CMD lies next to the handbrake: a shortcut that would end the game in the middle of it is asked for twice. The mouse, the Dock and a
  // logout are taken at their word.
  bool sure() {
    const id ev = msg<id>(app, "currentEvent");
    if (!ready || (game.mode != Game::PLAY && game.mode != Game::REPLAY) || !ev || msg<unsigned long>(ev, "type") != 10 ||
        now() - msg<double>(ev, "timestamp") > 1)
      return true;
    if (game.mode == Game::REPLAY) game.endReplay();
    away();
    front.sel = (int)front.items().size() - 1;
    front.asked = true;
    return false;
  }
  bool active() const { return msg<signed char>(app, "isActive"); }
  void come() {
    if (can(app, "activateIgnoringOtherApps:")) msg<void>(app, "activateIgnoringOtherApps:", (signed char)1);
  }
  void leave() {
    static bool done = false;
    if (done) return;
    done = true;
    saves.quit();
    grab(false);
    msg<void>(win, "orderOut:", (id) nullptr);
    snd.stop();
    W.shut();
  }  // may come from the end of main or from the menu, a logout, the Dock

  void open() {
    app = msg<id>(cls("NSApplication"), "sharedApplication");
    msg<signed char>(app, "setActivationPolicy:", (long)0);
    msg<void>(cls("NSWindow"), "setAllowsAutomaticWindowTabbing:", (signed char)0);
    menuBar();
    Class dc = objc_allocateClassPair(objc_getClass("NSObject"), "GridlockDelegate", 0);
    auto add = [&](const char *s, IMP f, const char *t) { class_addMethod(dc, sel_registerName(s), f, t); };
    add("windowShouldClose:", (IMP)onClose, "c@:@");
    add("windowDidResignKey:", (IMP)onAway, "v@:@");
    add("applicationDidResignActive:", (IMP)onAway, "v@:@");
    for (const char *s : {"windowDidResize:", "windowDidMove:", "windowDidChangeScreen:", "windowDidChangeBackingProperties:", "windowDidEnterFullScreen:",
                          "windowDidExitFullScreen:", "windowDidFailToEnterFullScreen:", "windowDidFailToExitFullScreen:", "windowDidDeminiaturize:",
                          "applicationDidChangeScreenParameters:"})
      add(s, (IMP)onPlace, "v@:@");
    add("windowWillEnterFullScreen:", (IMP)onTurn, "v@:@");
    add("windowWillExitFullScreen:", (IMP)onTurn, "v@:@");
    add("applicationShouldTerminate:", (IMP)onTerminate, "Q@:@");
    add("applicationSupportsSecureRestorableState:", (IMP)onYes, "c@:@");
    objc_registerClassPair(dc);
    id del = msg<id>((id)dc, "new");
    msg<void>(app, "setDelegate:", del);
    id main = msg<id>(cls("NSScreen"), "mainScreen");
    CGRect scr = main ? msgRect(main, "visibleFrame") : CGRectMake(0, 0, 1280, 800);
    double w = std::min(1440.0, scr.size.width * .92), h = std::min(w * .5625, scr.size.height * .9);
    w = h / .5625;
    win = msg<id>(msg<id>(cls("NSWindow"), "alloc"), "initWithContentRect:styleMask:backing:defer:", CGRectMake(0, 0, w, h), (unsigned long)(1 | 2 | 4 | 8),
                  (unsigned long)2, (signed char)0);
    msg<void>(win, "setTitle:", nsstr("Gridlock '02"));
    msg<void>(win, "center");
    msg<void>(win, "setReleasedWhenClosed:", (signed char)0);
    msg<void>(win, "setCollectionBehavior:", (unsigned long)(1 << 7));
    msg<void>(win, "setAcceptsMouseMovedEvents:", (signed char)1);
    msg<void>(win, "setContentMinSize:", CGSizeMake(640, 360));
    msg<void>(win, "setColorSpace:", msg<id>(cls("NSColorSpace"), "sRGBColorSpace"));
    msg<void>(win, "setBackgroundColor:", msg<id>(cls("NSColor"), "blackColor"));
    msg<void>(win, "setDelegate:", del);
    const uint32_t attr[] = {99 /*profile*/, 0x4100 /*4.1 core*/, 73 /*accelerated*/, 5 /*double buffer*/, 8 /*colour*/, 24, 0};
    id pf = msg<id>(msg<id>(cls("NSOpenGLPixelFormat"), "alloc"), "initWithAttributes:", attr);
    if (!pf) {
      fprintf(stderr, "OpenGL 4.1 is not available on this Mac.\n");
      exit(1);
    }
    ctx = msg<id>(msg<id>(cls("NSOpenGLContext"), "alloc"), "initWithFormat:shareContext:", pf, (id) nullptr);
    view = msg<id>(win, "contentView");
    msg<void>(view, "setWantsBestResolutionOpenGLSurface:", (signed char)1);
    msg<void>(ctx, "setView:", view);
    msg<void>(ctx, "makeCurrentContext");
    int one = 1;
    msg<void>(ctx, "setValues:forParameter:", &one, (long)222 /*swap interval*/);
    msg<void>(app, "finishLaunching");
    msg<void>(win, "makeKeyAndOrderFront:", (id) nullptr);
    come();
    icon();
    labels();
  }
  // Keys are taken by their place, so W A S D lie under the same fingers on every keyboard. What is printed on them differs: the system is asked, and the
  // keycaps on the screen say Z Q S D in Paris. Letters the game has no type for stay as they are.
  static void labels(const void *layout = nullptr) {
    typedef CFTypeRef (*Current)();
    typedef CFTypeRef (*Property)(CFTypeRef, CFTypeRef);
    typedef OSStatus (*Translate)(const void *, uint16_t, uint16_t, uint32_t, uint32_t, uint32_t, uint32_t *, unsigned long, unsigned long *, UniChar *);
    static const Current current = (Current)dlsym(RTLD_DEFAULT, "TISCopyCurrentKeyboardLayoutInputSource");
    static const Property property = (Property)dlsym(RTLD_DEFAULT, "TISGetInputSourceProperty");
    static const Translate translate = (Translate)dlsym(RTLD_DEFAULT, "UCKeyTranslate");
    static const uint8_t CODE[] = {0, 11, 8, 2, 14, 3, 5, 4, 34, 38, 40, 37, 46, 45, 31, 35, 12, 15, 1, 17, 32, 9, 13, 7, 16, 6};
    if (!current || !property || !translate) return;
    const CFTypeRef src = layout ? nullptr : current();
    if (src)
      if (const CFTypeRef d = property(src, CFSTR("TISPropertyUnicodeKeyLayoutData"))) layout = CFDataGetBytePtr((CFDataRef)d);
    for (int i = 0; i < 26; i++) {
      uint32_t dead = 0;
      unsigned long n = 0;
      UniChar c[4] = {};
      ink.label[i] = (char)('A' + i);
      if (layout && !translate(layout, CODE[i], 3, 0, 40, 1, &dead, 4, &n, c) && n == 1 && c[0] > 32 && c[0] < 127) ink.label[i] = (char)toupper(c[0]);
    }
    if (src) CFRelease(src);
  }
  // The picture in the Dock: a cab-yellow plate with the name on it.
  void icon() {
    const int N = 512;
    CGColorSpaceRef cs = CGColorSpaceCreateDeviceRGB();
    CGContextRef g = CGBitmapContextCreate(nullptr, N, N, 8, N * 4, cs, kCGImageAlphaPremultipliedLast);
    CGColorSpaceRelease(cs);
    if (!g) return;
    Paint p{g, (float)N, (float)N};
    const CGRect r = CGRectMake(50, 50, 412, 412);
    CGPathRef edge = CGPathCreateWithRoundedRect(r, 92, 92, nullptr);
    CGContextSaveGState(g);
    CGContextSetShadow(g, CGSizeMake(0, -8), 14);
    p.col(rgb(0xfbb51c));
    CGContextAddPath(g, edge);
    CGContextFillPath(g);
    CGContextRestoreGState(g);
    CGContextAddPath(g, edge);
    CGContextClip(g);
    for (int i = 0; i < 18; i++)
      for (int j = 0; j < 2; j++) p.fill((i + j) % 2 ? 0xf7f0de : 0x14131a, 50 + i * 23.f, 92 + j * 23.f, 23.5f, 23.5f);
    p.text("GRID", F_IMPACT, 196, 256, 366, 0x14131a, 344);
    p.text("LOCK", F_IMPACT, 196, 256, 218, 0x14131a, 344);
    p.disc(0xe5361f, 386, 122, 84, 76);
    p.text("'02", F_MARK, 134, 382, 124, 0xffffff, 136, 0, 0x14131a, 13, .12f);
    CGImageRef im = CGBitmapContextCreateImage(g);
    id ns = msg<id>(msg<id>(cls("NSImage"), "alloc"), "initWithCGImage:size:", im, CGSizeMake(N, N));
    msg<void>(app, "setApplicationIconImage:", ns);
    msg<void>(ns, "release");
    CGImageRelease(im);
    CGContextRelease(g);
    CGPathRelease(edge);
  }
  void menuBar() {
    id bar = msg<id>(cls("NSMenu"), "new");
    auto entry = [&](id m, const char *t, const char *act, const char *key, unsigned long mods) {
      id i = msg<id>(msg<id>(cls("NSMenuItem"), "alloc"), "initWithTitle:action:keyEquivalent:", nsstr(t), act ? sel_registerName(act) : (SEL) nullptr,
                     nsstr(key));
      msg<void>(i, "setKeyEquivalentModifierMask:", mods);
      msg<void>(m, "addItem:", i);
      return i;
    };
    auto column = [&](const char *t) {
      id m = msg<id>(msg<id>(cls("NSMenu"), "alloc"), "initWithTitle:", nsstr(t));
      msg<void>(entry(bar, t, nullptr, "", 0), "setSubmenu:", m);
      return m;
    };
    const unsigned long CMD = 1UL << 20, OPT = 1UL << 19;
    auto line = [](id m) { msg<void>(m, "addItem:", msg<id>(cls("NSMenuItem"), "separatorItem")); };
    id m = column("Gridlock '02");
    entry(m, "Hide Gridlock '02", "hide:", "h", CMD);
    entry(m, "Hide Others", "hideOtherApplications:", "h", CMD | OPT);
    entry(m, "Show All", "unhideAllApplications:", "", 0);
    line(m);
    entry(m, "Quit Gridlock '02", "terminate:", "q", CMD);
    m = column("Window");
    entry(m, "Minimize", "performMiniaturize:", "m", CMD);
    entry(m, "Zoom", "performZoom:", "", 0);
    entry(m, "Enter Full Screen", "toggleFullScreen:", "f", CMD);
    line(m);
    entry(m, "Close", "performClose:", "w", CMD);
    msg<void>(app, "setMainMenu:", bar);
  }
  // Hands everything that has happened since the last picture to the game or to the system.
  void pump() {
    const id mode = nsstr("kCFRunLoopDefaultMode");
    while (id ev = msg<id>(app, "nextEventMatchingMask:untilDate:inMode:dequeue:", ~0UL, (id) nullptr, mode, (signed char)1))
      if (!event(ev)) msg<void>(app, "sendEvent:", ev);
  }
  // One event; true when nobody else needs to see it. Types: 1-4 buttons down and up, left and right, 5 6 7 pointer moves, 10 11 key down and up, 12 shift and
  // its friends, 22 wheel.
  bool event(id ev) {
    const unsigned long ty = msg<unsigned long>(ev, "type"), mods = msg<unsigned long>(ev, "modifierFlags");
    const bool cmd = mods & (1UL << 20);
    touched = now();
    if (!ready) return ty == 10 && !cmd;
    Input &in = gSeat->in;
    if (ty == 10 && !cmd && (game.mode == Game::TITLE || game.mode == Game::PAUSE) && front.typing()) {
      const int c = msg<unsigned short>(ev, "keyCode");
      if (c == 51 || c == 117) return front.type("", true), true;
      if (c != 36 && c != 76 && c != 53 && c != 125 && c != 126) {
        const id s = msg<id>(ev, "characters");
        const char *u = s ? msg<const char *>(s, "UTF8String") : nullptr;
        return front.type(u ? u : "", false), true;
      }
    }
    if (ty == 10) {
      const int c = msg<unsigned short>(ev, "keyCode");
      const bool again = msg<signed char>(ev, "isARepeat") || (c < SRC_SHIFT && held.on[c]);
      if (cmd && !again) return false;
      if (!again && c < SRC_SHIFT) held.set(c, true, in);
      return true;
    }  // kept from the system, which would beep. A key that is held when CMD goes down is no shortcut
    if (ty == 11) {
      if (const int c = msg<unsigned short>(ev, "keyCode"); c < SRC_SHIFT) held.set(c, false, in);
      return !cmd;
    }
    if (ty == 12) {
      held.set(SRC_SHIFT, mods & (1UL << 17), in);
      held.set(SRC_CTRL, mods & (1UL << 18), in);
      return false;
    }
    const bool move = ty == 5 || ty == 6 || ty == 7 || ty == 27;
    if (!move && ty != 22 && !(ty >= 1 && ty <= 4)) return false;
    if (ty == 2) held.set(SRC_LEFT, false, in);
    if (ty == 4) held.set(SRC_RIGHT, false, in);
    if (move && grabbed) {
      in.mx += (float)msg<double>(ev, "deltaX");
      in.my += (float)msg<double>(ev, "deltaY");
      return false;
    }
    if (msg<id>(ev, "window") != win || !msg<signed char>(app, "isActive")) return false;
    const CGPoint q = msg<CGPoint>(ev, "locationInWindow");
    const CGSize b = msgRect(view, "bounds").size;  // a click that only brings the window back does nothing else
    if (game.mode == Game::TITLE || game.mode == Game::PAUSE) {
      if (ty == 22)
        front.wheel += (float)msg<double>(ev, "deltaY");
      else
        front.point((float)(q.x / b.width), (float)(1 - q.y / b.height));
      if (ty == 1) front.press = inside(q, 0);
      if (ty == 2) {
        front.click = front.press;
        front.press = false;
      }
      return false;
    }  // the menus and the map follow the pointer
    if (ty == 1 && !grabbed) {
      if (game.mode == Game::PLAY && inside(q, full() ? 0 : 6)) grab(true);
    } else if (ty == 1)
      held.set(SRC_LEFT, true, in);
    if (ty == 3 && grabbed) held.set(SRC_RIGHT, true, in);
    return ty <= 4 && grabbed;  // the first click only takes hold of the mouse; the rim is for changing the window's size
  }
  // Follows the size of the window, the sharpness of its screen and the screen's beat.
  void place() {
    const CGRect b = toBacking(view, msgRect(view, "bounds"));
    const int w = std::max(1, (int)b.size.width), h = std::max(1, (int)b.size.height);
    if (!fresh && w == pw && h == ph) return;
    fresh = false;
    pw = w;
    ph = h;
    msg<void>(ctx, "update");
    scale = std::min(1.f, 1700.f / pw);
    id s = msg<id>(win, "screen");
    double hz = 0;
    if (can(s, "maximumFramesPerSecond")) hz = (double)msg<long>(s, "maximumFramesPerSecond");
    if (s && hz < 24) {
      id n = msg<id>(msg<id>(s, "deviceDescription"), "objectForKey:", nsstr("NSScreenNumber"));
      if (CGDisplayModeRef m = n ? CGDisplayCopyDisplayMode(msg<unsigned int>(n, "unsignedIntValue")) : nullptr) {
        hz = CGDisplayModeGetRefreshRate(m);
        CGDisplayModeRelease(m);
      }
    }
    pace.screen(hz);
    R.budget = (float)std::min(13.5, 1000 / pace.hz * (pace.hz > 90 ? 1.62 : .82));
  }
  void show() {
    double t = now();
    const double due = t + pace.wait(t);
    if (due > t) {
      glFlush();
      if (t = now(); t < due) usleep((useconds_t)((due - t) * 1e6));
      t = now();
    }
    msg<void>(ctx, "flushBuffer");
    pace.shown(t, now());
  }  // the graphics chip gets its work before the wait, so that the picture is finished when its turn comes
  void picture() {
    if (busy) return;
    busy = true;
    id fp = msg<id>(cls("NSAutoreleasePool"), "new");
    const double t0 = now();
    const float dt = pace.step(t0);
    place();
    game.frame(dt, 0, pw, ph, scale * R.scale);
    pace.cost(std::max((float)(now() - t0) * 1000, R.gpuMs));
    show();
    msg<void>(fp, "drain");
    busy = false;
  }
  // Nobody can see the window, but others are in this city, or he is in theirs: everything goes on, only no picture is made.
  void unseen() {
    const double t = now();
    game.advance((float)std::min(.05, std::max(0., t - pace.last)));
    pace.last = t;
    if (const double left = 1 / 70. - (now() - t); left > 0) usleep((useconds_t)(left * 1e6));
  }
  // The system slows programs down that nobody looks at. Not while others depend on this one.
  void nap(bool may) {
    static id busy_ = nullptr;
    if (may == !busy_) return;
    const id info = msg<id>(cls("NSProcessInfo"), "processInfo");
    if (may) {
      msg<void>(info, "endActivity:", busy_);
      msg<void>(busy_, "release");
      busy_ = nullptr;
    } else
      busy_ = msg<id>(msg<id>(info, "beginActivityWithOptions:reason:", (uint64_t)0xff00ffffffULL, nsstr("Others are playing in this city")), "retain");
  }
  void loading(float k) {
    id fp = msg<id>(cls("NSAutoreleasePool"), "new");
    pump();
    static bool on = false;
    if (!on && !(on = active())) come();
    place();
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    front.loading(k, 0, pw, ph);
    msg<void>(ctx, "flushBuffer");
    msg<void>(fp, "drain");
    if (quit) {
      leave();
      exit(0);
    }
  }
  void run() {
    open();
    saves.open(Saves::folder());
    game.init([this](float k) { loading(k); });
    game.warm(0, pw, ph, scale, [this](float k) { loading(.95f + .05f * k); });
    gSeat->in = Input();
    held.none(gSeat->in);
    ready = true;
    if (!front.toHost.empty()) {  // started again to get here
      Addr a;
      front.sent = true;
      front.go(Front::NET);
      if (Addr::parse(front.toHost, NET_PORT, a) && !game.join(a, front.name)) front.notice = guest.why;
      front.toHost.clear();
    }
    picture();
    snd.start();
    CFRunLoopTimerRef tick = CFRunLoopTimerCreate(nullptr, 0, 1 / 60., 0, 0, [](CFRunLoopTimerRef, void *w) { ((Window *)w)->picture(); }, &timer);
    CFRunLoopAddTimer(
        CFRunLoopGetMain(), tick,
        CFSTR("NSEventTrackingRunLoopMode"));  // while the window is being resized or a menu is open the system does not come back to the loop below
    while (!quit && !front.quit) {
      id fp = msg<id>(cls("NSAutoreleasePool"), "new");
      pump();
      const bool m0 = menus;
      menus = game.mode == Game::TITLE || game.mode == Game::PAUSE;
      if (menus)
        grab(false);
      else if (m0) {
        front.press = false;
        if (active() && inside(msg<CGPoint>(win, "mouseLocationOutsideOfEventStream"), 0)) grab(true);
      }
      if (menus != m0) labels();  // back in the street the mouse looks around again
      const bool here = active(), see = seen();
      ears.away = !here || (hidden > 0 && now() - hidden > 1);
      if (!here) away();
      nap(!gOnline);
      R.dozing = !see || (!here && !gOnline) ||
                 (!gOnline && game.mode == Game::PAUSE &&
                  now() - touched >
                      15);  // in the background and behind a locked screen there is no sound, and a menu that nobody touches needs no sixty pictures a second
      if (see) {
        hidden = 0;
        if (R.dozing) usleep(40000);
        picture();
      } else {
        const double t = now();
        if (hidden == 0) hidden = t;
        if (t - hidden > 1) away();
        static int n = 0;
        if (gOnline)
          unseen();
        else {
          usleep(50000);
          if (++n % 10 == 0) picture();
        }
      }  // nobody can see the window: two pictures a second keep the title in step
      msg<void>(fp, "drain");
    }
    CFRunLoopTimerInvalidate(tick);
    CFRelease(tick);
    leave();
  }
  CFRunLoopTimerContext timer = {0, this, nullptr, nullptr, nullptr};
  static signed char onClose(id, SEL, id);
  static void onAway(id, SEL, id);
  static void onPlace(id, SEL, id);
  static void onTurn(id, SEL, id);
  static unsigned long onTerminate(id, SEL, id);
  static signed char onYes(id, SEL, id) { return 1; }
};
static Window window;
signed char Window::onClose(id, SEL, id) {
  window.quit |= window.sure();
  return 0;
}
void Window::onAway(id, SEL what, id) {
  if (strstr(sel_getName(what), "application")) window.turning = false;
  window.away();
}
void Window::onPlace(id, SEL what, id) {
  window.fresh = true;
  if (strstr(sel_getName(what), "FullScreen")) window.turning = false;
}
void Window::onTurn(id, SEL, id) { window.turning = true; }
unsigned long Window::onTerminate(id, SEL, id) {
  if (!window.sure()) return 0;
  window.leave();
  return 1;
}

int main(int n, char **arg) {
  Saves::city(n, arg);
  for (int i = 1; i + 1 < n; i++) {
    if (!strcmp(arg[i], "--join")) front.toHost = arg[i + 1];
    if (!strcmp(arg[i], "--note")) front.notice = std::string(arg[i + 1]).substr(0, 100);
  }
  id pool = msg<id>(cls("NSAutoreleasePool"), "new");
  window.run();
  if (front.travel) {
    const std::string to = (front.toCity < 0 ? !melbourne() : front.toCity == (int)MELBOURNE) ? "melbourne" : "newyork";
    if (front.toCity < 0) Saves::write(Saves::folder(), "city.txt", to + "\n");
    char path[4096];
    uint32_t size = sizeof path;
    if (!_NSGetExecutablePath(path, &size)) {
      const std::string &h = front.toHost, &say = front.toNote;
      const char *const what = !h.empty() ? "--join" : !say.empty() ? "--note" : nullptr;
      execl(path, path, "--city", to.c_str(), what, h.empty() ? say.c_str() : h.c_str(), (char *)nullptr);
    }
  }
  msg<void>(pool, "drain");
  return 0;
}
#endif
