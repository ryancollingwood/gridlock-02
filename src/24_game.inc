// ============================================================================
//  24. GAME LOOP + WINDOW
// ============================================================================

#ifdef GRIDLOCK_TEST_HOOK
static int gTestSane = 0;
#endif

struct Game {
  enum Mode { TITLE, PLAY, REPLAY, PAUSE, EDIT } mode = TITLE;
  Mode back = PLAY;   // where the pause menu leads back to: PLAY or EDIT
  float kept = 0, calm = 0;  // seconds since level and map were last written for changes of others, and since the land has changed
  int landWas = 0;           // MapRoom::version at that moment
  bool unkept = false;       // he knows that they cannot be written
  bool swap = false;  // the key that changes between building and playing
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
    W.leaving = letGo;
    W.init(show);
    chart.init();
    if (!cellLand()) Kit().puddles();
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
    gSeat->sk8->respawn(homePoint(), cityDef().homeYaw);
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
    const bool lite = R.lite;
    const Puddle at = gPuddles.empty() ? Puddle{homePoint().x, homePoint().z, 1, 1} : gPuddles[0];
    View v;
    v.eye = {at.x - 5, 1.6f, at.z};
    v.at = {at.x, 1.4f, at.z};
    static const Mat mat[FM_N] = {M_METAL, M_ASPHALT, M_BRICK, M_SHOPWIN, M_SIGN, M_PANE, M_DECAL, M_GRASS};
    GpuMesh one[FM_N];
    for (int k = 0; k < 2 * FM_N; k++) {
      const int f = k % FM_N;
      Mesh m;
      MB b(&m);
      b.st = S(0x808080, mat[f]);
      b.quad({at.x, .3f, at.z - 1}, {at.x, .3f, at.z + 1}, {at.x, 2, at.z + 1}, {at.x, 2, at.z - 1});
      for (Vtx &q : m.v)
        if (f == FM_BLEND) q.c[3] = BLENT / 2, q.m[2] = 1;
      if (!one[f].vb) one[f].upload(m);
      show((k + 1.f) / (2 * FM_N));
      R.resize(std::max(64, (int)(pw * scale)), std::max(64, (int)(ph * scale)));
      gEnv.hour = k < FM_N ? 16 : 21.5f;
      gEnv.rain = gEnv.wet = k < FM_N ? 0 : 1;
      R.insts.clear();
      R.lights.clear();
      R.statics.assign(1, &one[f]);
      R.glassy = R.stuck = R.statics;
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
    R.stuck.clear();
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
    R.lite = lite;  // as if nothing had happened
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
#ifdef GRIDLOCK_TEST_HOOK
        gTestSane++;
#endif
      }
    for (auto &q : life.npc)
      if (q.on && !(fine(q.p) && fine(q.v))) {
        q.on = false;
#ifdef GRIDLOCK_TEST_HOOK
        gTestSane++;
#endif
      }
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
#ifdef GRIDLOCK_TEST_HOOK
      gTestSane++;
#endif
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
      for (auto &j : missions.jobs)
        for (auto &q : j.car) is(q.i, q.gen);
      for (auto &q : lots.held) is(q.car, q.gen);
      for (auto &q : placedCars.held) is(q.car, q.gen);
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
    if (mode == EDIT) gSeat->player->pretendAt(editor.eye + vec3{0, 6, 0});  // and here too, but nobody drives round a camera
    vec3 body[SEATS];  // of the others who build
    for (Seat &s : seats()) {
      body[s.no()] = s.hero.p;
      if (s.viewer.builds) s.player->pretendAt(s.viewer.from + vec3{0, 6, 0});
    }
    traffic.step(DT);
    trams.step(DT);
    lots.step();
    placedCars.step();
    police.step(DT);
    cars.step(DT);
    for (const Seat &s : seats()) life.fell[s.no()] = s.hero.mode == PM_BOARD && s.sk8->st == SK_BAIL;
    life.step(DT);
    for (Seat &s : seats())
      if (const int h = life.ranInto[s.no()]; h >= 0 && s.hero.mode == PM_BOARD) {
        const Turn turn(s);
        s.sk8->bump(flat(life.npc[h].p - s.sk8->pos));
      }
    if (mode == TITLE || mode == EDIT) gSeat->player->pretendAt(mode == EDIT ? editor.body : home);  // nobody pushes him about while he builds
    for (Seat &s : seats())
      if (s.viewer.builds) {
        const Turn turn(s);
        s.player->pretendAt(body[s.no()]);
        Editor::safe();
      }
    if (mode == EDIT)
      Editor::safe();
    else if (mode != TITLE)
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
    const bool fly = mode == EDIT || (mode == PAUSE && back == EDIT);
    const vec3 eye = rp ? replay.eye : fly ? editor.eye : brd ? cam.eye : mcam.oldEye;
    ears.title = mode == TITLE;
    ears.hear(shown, eye,
              rp    ? replay.at - eye
              : fly ? editor.dir()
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
    mouseSteer = MouseSteer();  // or he would go on turning after the tape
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
  // ---- building ----
  void build() {
    if (const char *no = Editor::no()) {
      if (gLevel.on) gSeat->dash.hint(no, 2.5f);
      return;
    }
    editor.enter(gSeat->hero.mode == PM_BOARD ? cam.yaw : mcam.yaw);
    mode = EDIT;
  }
  void pause() {
    if (mode != PLAY && mode != EDIT) return;
    if (mode == EDIT) editor.save();
    back = mode;
    mode = PAUSE;
    front.openPause();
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
      if (a == Front::BUILD) mode = back, swap = back != EDIT, back = PLAY;
      if (a == Front::RESUME) {
        if (mode == TITLE) {
          front.leave();
          acc = DT;
        }
        mode = back;
        back = PLAY;
        swap = false;
      }
      memset(gSeat->in.hit, 0, sizeof gSeat->in.hit);
      return;
    }  // the title, the pause menu and the big map
    if (swap) {
      swap = false;
      if (mode == EDIT) {
        editor.leave();
        mode = PLAY;
      } else if (mode == PLAY)
        build();
    }
    if (mode == EDIT && !building.lets(gMen.me)) {  // the host has changed his mind
      editor.leave();
      mode = PLAY;
      gSeat->dash.hint(Editor::no() ? Editor::no() : "", 4);
    }
    if (mode == EDIT) {
      const float g = Front::gainOf(front.gain);
      const Editor::Act a = editor.step(gSeat->in, dt, gSeat->in.mx * g, gSeat->in.my * (front.invert ? -g : g));
      if (a == Editor::PAUSE) pause();
      if (a == Editor::PLAY) {
        editor.leave();
        mode = PLAY;
        AskS q;
        q.what = WANT_TRY, q.id = editor.tryJob, q.from = editor.tryFrom;
        building.ask(q, [](int id, const std::string &why) {
          if (!id) gSeat->dash.hint("That does not work: " + why + ".", 4);
        });
      }
      return;
    }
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
      this->pause();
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
  // Others may change level and map while he does not look. Both are written after ten seconds. Packing a map as large as Melbourne stops the picture for
  // about 0.15 s, so while the land is being shaped both wait until that has rested for a moment, but not for more than a minute.
  // The level waits as well: what stands on the land belongs to the heights in the map's file.
  void keep(float dt) {
    calm = landWas == mapRoom.version ? calm + dt : 0;
    landWas = mapRoom.version;
    if (!workshop.dirty && !mapRoom.dirty) return;
    kept += dt;
    if (kept < 10 || (mapRoom.dirty && kept < 60 && (calm < 4 || !mapRoom.todo.empty()))) return;
    const bool ok = editor.save();
    kept = ok ? 0 : -50;  // it takes as long when it fails
    if (!ok && !unkept && mode != EDIT) gSeat->dash.say("NOT SAVED", Editor::unsaved(), 0xff5a4a, 6);
    unkept = !ok;
  }
  // Advances the replay or the world by dt and returns the camera for this frame. The test harness calls this too.
  View advance(float dt, bool fixed = false) {
    View v;
    bool was = mode == REPLAY;
    menu(dt);
    fx.flies = mode == EDIT || (mode == PAUSE && back == EDIT), fx.from = editor.eye;
    if (mode == TITLE) knock();
    if (gGuest) return lookOn(dt);
    host.hear(mode == PLAY || mode == PAUSE || mode == EDIT);
    if (host.on) keep(dt);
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
      steerByMouse(dt);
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
      if (mode == EDIT || (mode == PAUSE && back == EDIT)) v = editor.view();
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
    mapRoom.step(dt);
    if (mode != REPLAY)
      W.stream(mode == TITLE ? front.focus : mode == EDIT || (mode == PAUSE && back == EDIT) ? editor.eye : gSeat->hero.p, gSeat->hero.v);
    return v;
  }
  // ---- going to somebody else's city, from the title ----
  bool join(const Addr &a, const std::string &name) {
    if (gOnline || mode != TITLE || gLevel.on || !guest.call(a)) return false;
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
      if (guest.newMap && !front.sent) {
        front.toMap = MapFiles::visit(guest.land);
        if (front.toMap.empty())
          front.notice = "Their map cannot be written to the disk.";
        else
          front.again(Front::here(), guest.addr.text() + fmt(":%d", guest.addr.port()), "");
        return;
      }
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
    if (gLevel.on) gSeat->dash.say(gLevel.name, "0 builds here, if the host lets you", 0x7dff9a, 6);
  }
  // On the board the mouse steers. It works like a stick that goes back to its middle: a swipe leans him over, and going on keeps him there.
  struct MouseSteer {
    static constexpr float FULL = 160;  // so many points lean him all the way
    float push = 0, at = 0;             // travel since the last picture, and where the stick is
    void step(Input &in, bool on, float gain, float dt) {
      if (ink.glass || !on || in.down[K_LEFT] || in.down[K_RIGHT]) {  // fingers have a stick of their own, and keys go first
        if (!ink.glass) in.lean = 0;
        push = at = 0;
        return;
      }
      at = damp(clampf(at + push * gain / FULL, -1, 1), 0, 3, dt);
      push = 0;
      in.lean = fabsf(at) < .02f ? 0 : at;
    }
  } mouseSteer;
  void steerByMouse(float dt) { mouseSteer.step(gSeat->in, mode == PLAY && gSeat->hero.mode == PM_BOARD, Front::gainOf(front.gain), dt); }
  // A picture for somebody whose city is on another computer: no rules, only what he is told.
  View lookOn(float dt) {
    turnCameras();
    steerByMouse(dt);
    const bool play = mode == PLAY, build = mode == EDIT || (mode == PAUSE && back == EDIT);
    if (play) {
      const float g = Front::gainOf(front.gain);
      mcam.look(gSeat->in.mx * g, gSeat->in.my * (front.invert ? -g : g));
    }
    const vec3 along = norm(gSeat->hero.mode == PM_BOARD ? yawDir(cam.yaw) : yawDir(mcam.yaw) + vec3{0, -sinf(mcam.pitch), 0});
    Input keys = gSeat->in;  // the host knows only keys, so a good lean goes to him as one
    if (fabsf(keys.lean) > .35f) keys.down[keys.lean < 0 ? K_LEFT : K_RIGHT] = true;
    guest.press(keys, play, build ? editor.eye : gSeat->hero.mode == PM_BOARD ? cam.eye : mcam.eye, along, build);
    guest.send(netNow());
    memset(gSeat->in.hit, 0, sizeof gSeat->in.hit);
    gSeat->in.any = false;
    gSeat->in.mx = gSeat->in.my = 0;
    guest.hear([] {});
    if (guest.state == Guest::OVER && !front.quit) front.again(Front::here(), "", guest.why);  // his own city is gone: the program starts afresh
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
    if (build)
      v = editor.view();
    else {
      film(v);
      front.tally.step(dt);
    }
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
    mapRoom.step(dt);
    W.stream(build ? editor.eye : gSeat->hero.p, gSeat->hero.v);
    fx.live = std::min(fx.live, shown.t);
    fx.step(shown, dt);
    return v;
  }
  View seen;  // the last picture
  const char *doing() const { return mode == EDIT ? "building" : mode == PLAY ? "playing" : mode == REPLAY ? "watching a replay" : "in the menu"; }
  void frame(float dt, GLuint fb, int pw, int ph, float scale) {
    dt = std::min(dt, .05f);
    const View v = seen = advance(dt);
    mix();
    draw(v, dt, fb, pw, ph, scale);
  }
  bool builds() const { return mode == EDIT || (mode == PAUSE && back == EDIT); }
  void draw(const View &v, float dt, GLuint fb, int pw, int ph, float scale) {
    const bool own = builds();  // the picture of the editor, with a scene of its own
    const Setting::Sky sky(editor.scene, own);
    auto here = [&](int part) { return !own || !editor.scene.gone[part]; };
    R.resize(std::max(64, (int)(pw * scale)), std::max(64, (int)(ph * scale)));
    R.insts.clear();
    R.lights.clear();
    tellViewer();
    editor.ambience(own);
    drawCity(v.eye, norm(v.at - v.eye));
    lanternLights(v.eye);
    levelLights(v.eye);
    static Mesh m;
    m.clear();
    MB b(&m);
    const Snap &s = shown;
    Kit::westLive(b, v.eye);
    drawPlayer(b, s, v);
    if (!gSeat->viewer.replaying) drawMen(b, v);
    if ((s.flags & SNF_BOARD) && (s.mode == PM_BOARD || (len(s.boardP - v.eye) > .62f && len(v.eye - s.sk.j[J_HEAD]) > .42f)))
      R.inst(&gBoardMesh, mTrans(s.boardP) * mQuat(s.boardQ));
    drawCrowd(b, s, v, here(Setting::PEOPLE), here(Setting::SMALL));
    if (here(Setting::PEOPLE)) drawPolice(b, s, v);
    if (here(Setting::TRAFFIC)) drawRiders(b, s, v), drawVehicles(s, v);
    drawSignals(b, v.eye);
    if (!cellLand())
      harbor.draw(b, v, here(Setting::SMALL));
    else if (here(Setting::TRAFFIC))
      tramArt.draw(b, s, v);
    drawMissions(b, s, v);
    if (mode == EDIT) editor.show();
    else R.gone = {};
    R.dyn.upload(m, true);
    fxArt.emitQuads(v, here(Setting::SMALL));
    std::copy(fx.rip, fx.rip + 8, R.rip);
    R.render(v, own ? editor.eye + editor.dir() * 12.f : s.pos + vec3{0, .8f, 0}, fb, pw, ph);
    if (mode == EDIT)
      editor.paint(v, dt, fb, pw, ph);
    else
      hud.build = Editor::offered() ? Editor::swapKey() : nullptr, front.paint(mode == PLAY, mode == REPLAY, s, v, dt, fb, pw, ph);
  }
};
static Game game;

// ---- what the window needs besides the system, kept apart so that it can be tried without one ----
// Everything that can be held down: the places of keys 0-127 as in DeskEvent, then shift, control and the two mouse buttons.
enum { SRC_SHIFT = 128, SRC_CTRL, SRC_LEFT, SRC_RIGHT, SRC_N };
static const int BUILD_KEY = 29;  // 0
static const int CARD_KEY = 111;  // F12: see Postcard
static int mapKey(int code) {  // 16, Y, is Chat::KEY
  static const std::pair<int, int> k[] = {
      {13, K_UP},         {126, K_UP},        {1, K_DOWN},       {125, K_DOWN}, {0, K_LEFT},   {123, K_LEFT}, {2, K_RIGHT},  {124, K_RIGHT},
      {49, K_OLLIE},      {38, K_KICK},       {40, K_HEEL},      {37, K_SHOVE}, {32, K_TRE},   {34, K_HARD},  {31, K_IMP},   {45, K_INDY},
      {46, K_METHOD},     {6, K_REPLAY},      {8, K_CAM},        {15, K_RESET}, {11, K_MUSIC}, {35, K_PAUSE}, {53, K_PAUSE}, {48, K_HELP},
      {3, K_ENTER},       {5, K_BOARD},       {4, K_HORN},       {14, K_ACT},   {12, K_Q},     {7, K_X},      {9, K_V},      {17, K_T},
      {18, K_1},          {19, K_2},          {20, K_3},         {21, K_4},     {23, K_5},     {22, K_6},     {36, K_OK},    {76, K_OK},
      {SRC_SHIFT, K_MANUAL}, {SRC_CTRL, K_FIRE}, {SRC_LEFT, K_FIRE}, {SRC_RIGHT, K_AIM}};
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
    in.mx = in.my = in.lean = 0;
  }
};
// Writing to the others; true when the event belongs to that. Whatever is held down when the line opens is let go.
static bool talk(const DeskEvent &e, Held &held, Input &in) {
  const bool was = chat.open;
  const Chat::Took q = chat.event(e);
  if (chat.open && !was) held.none(in), editor.calm(), game.mouseSteer = Game::MouseSteer();
  if (q == Chat::ENTER) speak(chat.draft) ? chat.shut() : void(chat.hurry = 2);
  return q != Chat::NOT_MINE;
}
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

#include "23b_touch.inc"

#ifndef GAME_TEST
// ---- the window, whatever the system: see platform.h ----
static double now() { return Desk::now(); }
static void rest(double s) { std::this_thread::sleep_for(std::chrono::duration<double>(s)); }

#ifdef GRIDLOCK_TEST_HOOK
struct Window;
static void testHookStep(Window &win, bool force = false);
#endif

struct Window final : DeskOwner {
  Desk desk;
  Held held;
  Pacer pace;
  bool quit = false, ready = false, fresh = true, grabbed = false, busy = false, menus = true, loose = true, turning = false;
  bool card = false;  // a Postcard is wanted of the picture that comes next
  int pw = 1, ph = 1;
  float scale = 1;
  double hidden = 0, touched = 0;  // fresh: the picture's place on the screen has changed; busy: a picture is being made; turning: on the way to or from full
                                   // screen, when the system may take the keys away for a moment
  // Looking around with the mouse holds the pointer still and hides it.
  void grab(bool on) {
    if (on == grabbed) return;
    grabbed = on;
    desk.grab(on);
  }
  bool browsing() const { return game.mode == Game::EDIT && editor.tray.open; }  // the pointer belongs to the catalogue
  bool inside(float x, float y, float edge) const {  // the upper rim is the title bar's
    float w, h;
    desk.points(w, h);
    return x >= edge && x < w - edge && y > 0 && y <= h - edge;
  }
  // The player has gone elsewhere: nothing stays pressed, the pointer is free and the street waits.
  void away() override {
    held.none(gSeat->in);
    editor.calm();
    touch.none();
    front.press = false;
    if (turning) return;
    chat.shut();
    grab(false);
    if (ready) game.pause();
  }
  // The gas is W and CMD lies next to the handbrake: a shortcut that would end the game in the middle of it is asked for twice. The mouse, the Dock and a
  // logout are taken at their word.
  bool sure(bool byKey) override {
    if (!ready || (game.mode != Game::PLAY && game.mode != Game::EDIT && game.mode != Game::REPLAY) || !byKey) return true;
    if (game.mode == Game::REPLAY) game.endReplay();
    away();
    front.sel = (int)front.items().size() - 1;
    front.asked = true;
    return false;
  }
  void close(bool byKey) override { quit |= sure(byKey); }
  void turn(bool begins) override { turning = begins; }
  void placed() override { fresh = true; }
  void redraw() override { picture(); }
  void sleep() override {
    away();
    if (ready) saves.rest();
  }
  void leave() override {
    static bool done = false;
    if (done) return;
    done = true;
    if (editor.used || workshop.dirty || mapRoom.dirty) editor.save();  // perhaps only his guests have built
    saves.quit();
    grab(false);
    desk.hide();
    snd.stop();
    W.shut();
  }  // may come from the end of main or from the menu, a logout, the Dock

  // Keys are taken by their place, so W A S D lie under the same fingers on every keyboard. What is printed on them differs: the system is asked, and the
  // keycaps on the screen say Z Q S D in Paris. Letters the game has no type for stay as they are.
  void labels() {
    char c[26];
    desk.labels(c);
    for (int i = 0; i < 26; i++) ink.label[i] = c[i] ? c[i] : (char)('A' + i);
  }
  // The picture in the Dock: a cab-yellow plate with the name on it.
  void icon() {
    const int N = 512;
    CGColorSpaceRef cs = CGColorSpaceCreateDeviceRGB();
    std::vector<uint8_t> px((size_t)N * N * 4);
    CGContextRef g = CGBitmapContextCreate(px.data(), N, N, 8, N * 4, cs, kCGImageAlphaPremultipliedLast);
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
    CGContextRelease(g);
    CGPathRelease(edge);
    desk.icon(px.data(), N);
  }
  // One event; true when nobody else needs to see it.
  bool event(const DeskEvent &e) override {
    typedef DeskEvent E;
    touched = now();
    if (!ready) return e.kind == E::KEY_DOWN && !e.cmd;
    if (e.kind == E::KEY_DOWN && e.code == CARD_KEY) return card |= !e.again, true;  // everywhere, also while he writes
    Input &in = gSeat->in;
    const bool menu = game.mode == Game::TITLE || game.mode == Game::PAUSE;
    const int c = e.code;
    if (e.kind == E::FINGER_DOWN || e.kind == E::FINGER_MOVE || e.kind == E::FINGER_UP) {
      float w, h;
      desk.points(w, h);
      if (e.kind == E::FINGER_DOWN)
        touch.down(e.finger, e.x / w, e.y / h, held, in);
      else if (e.kind == E::FINGER_MOVE)
        touch.move(e.finger, e.x / w, e.y / h, held, in);
      else
        touch.up(e.finger, held, in);
      return true;
    }
    if (e.glass && e.kind != E::KEY_DOWN && e.kind != E::KEY_UP) {  // in the menus one finger does for the mouse
      if (!menu) return true;
      float w, h;
      desk.points(w, h);
      touch.on = true;
      touch.layout();
      if (const vec2 p = Touch::canvas(e.x / w, e.y / h); e.kind == E::LEFT_DOWN && (touch.over(p) >= 0 || (Touch::moving() && touch.onStick(p)))) return true;
    } else if (e.kind == E::KEY_DOWN || e.kind == E::LOOK || e.kind == E::LEFT_DOWN)
      touch.on = touch.on && (e.glass || front.typing());
    if (e.kind == E::LOOK) {
      if (!menu) in.mx += e.dx, in.my += e.dy;
      return true;
    }
    if (e.kind == E::KEY_DOWN && !e.cmd && menu && front.typing()) {
      if (c == 51 || c == 117) return front.type("", true), true;
      if (c != 36 && c != 76 && c != 53 && c != 125 && c != 126) return front.type(e.text ? e.text : "", false), true;
    }
    if (game.mode == Game::EDIT && (editor.sheet.event(e) || editor.naming.event(e))) return true;
    if (gOnline && (game.mode == Game::PLAY || game.mode == Game::EDIT) && talk(e, held, in)) return e.kind != E::SHIFTS;
    if (game.mode == Game::EDIT && editor.event(e)) {
      if (browsing()) held.set(SRC_LEFT, false, in), held.set(SRC_RIGHT, false, in);  // whoever let go of a button meanwhile would paint on
      return true;
    }
    if (e.kind == E::TEXT) {
      if (menu && !e.cmd) front.type(e.text ? e.text : "", false);
      return true;
    }
    if (e.kind == E::KEY_DOWN) {
      const bool again = e.again || (c < SRC_SHIFT && held.on[c]);
      if (e.cmd && !again) return false;
      if ((c == BUILD_KEY || (c == Chat::KEY && !gOnline)) && !again && gLevel.on) game.swap = !menu;  // alone he writes to nobody, and Y is easier to find
      if (!again && c < SRC_SHIFT) held.set(c, true, in);
      return true;
    }  // kept from the system, which would beep. A key that is held when CMD goes down is no shortcut
    if (e.kind == E::KEY_UP) {
      if (c < SRC_SHIFT) held.set(c, false, in);
      return !e.cmd;
    }
    if (e.kind == E::SHIFTS) {
      held.set(SRC_SHIFT, e.shift, in);
      held.set(SRC_CTRL, e.ctrl, in);
      return false;
    }
    if (e.kind == E::OTHER) return false;
    if (e.kind == E::LEFT_UP) held.set(SRC_LEFT, false, in);
    if (e.kind == E::RIGHT_UP) held.set(SRC_RIGHT, false, in);
    if (e.kind == E::MOVE && grabbed) {
      if (game.mode == Game::PLAY) game.mouseSteer.push += e.dx;
      in.mx += e.dx;
      in.my += e.dy;
      return false;
    }
    if (!e.ours) return false;  // a click that only brings the window back does nothing else
    if (browsing()) {
      float w, h;
      desk.points(w, h);
      if (e.kind == E::WHEEL)
        editor.tray.wheel += e.dy;
      else
        editor.tray.point(e.x / w, e.y / h);
      if (e.kind == E::LEFT_DOWN && inside(e.x, e.y, 0)) editor.tray.press();
      return false;
    }
    if (menu) {
      float w, h;
      desk.points(w, h);
      if (e.kind == E::WHEEL)
        front.wheel += e.dy;
      else
        front.point(e.x / w, e.y / h);
      if (e.kind == E::LEFT_DOWN) front.press = inside(e.x, e.y, 0);
      if (e.kind == E::LEFT_UP) {
        front.click = front.press;
        front.press = false;
      }
      return false;
    }  // the menus and the map follow the pointer
    if (e.kind == E::LEFT_DOWN && !grabbed) {
      if ((game.mode == Game::PLAY || game.mode == Game::EDIT) && inside(e.x, e.y, desk.full() ? 0 : 6)) grab(true);
    } else if (e.kind == E::LEFT_DOWN)
      held.set(SRC_LEFT, true, in);
    if (e.kind == E::RIGHT_DOWN && grabbed) held.set(SRC_RIGHT, true, in);
    if (e.kind == E::WHEEL && game.mode == Game::EDIT) editor.wheel += e.dy;
    return e.kind != E::MOVE && e.kind != E::WHEEL && grabbed;  // the first click only takes hold of the mouse; the rim is for changing the window's size
  }
  // Follows the size of the window, the sharpness of its screen and the screen's beat.
  void place() {
    int w = 1, h = 1;
    desk.pixels(w, h);
    w = std::max(1, w);
    h = std::max(1, h);
    if (!fresh && w == pw && h == ph) return;
    fresh = false;
    pw = w;
    ph = h;
    desk.moved();
#ifdef GRIDLOCK_SMALL
    scale = std::min(1.f, 1280.f / pw);
#else
    scale = std::min(1.f, 1700.f / pw);
#endif
    pace.screen(desk.hz());
    R.budget = (float)std::min(13.5, 1000 / pace.hz * (pace.hz > 90 ? 1.62 : .82));
  }
  void show() {
    double t = now();
    const double due = t + pace.wait(t);
    if (due > t) {
      glFlush();
      if (t = now(); t < due) rest(due - t);
      t = now();
    }
    desk.flip();
    pace.shown(t, now());
  }  // the graphics chip gets its work before the wait, so that the picture is finished when its turn comes
  void postcard() {  // of the picture that is finished and not shown yet
    card = false;
    std::vector<uint8_t> px((size_t)pw * ph * 4);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glReadPixels(0, 0, pw, ph, GL_RGBA, GL_UNSIGNED_BYTE, px.data());
    std::string path;
    const bool copied = desk.copy(Postcard::make(game.seen, game.doing(), px, pw, ph, path));
    const char *s = !copied ? "The clipboard cannot be used." : path.empty() ? "Copied, but the picture cannot be written." : "Snapshot: copied, ready to paste.";
    if (game.mode == Game::EDIT)
      editor.tell(s, copied && !path.empty() ? 0x7dff9a : Ink::CAB);
    else
      gSeat->dash.hint(s, 4);
  }
  void picture() {
    if (busy) return;
    busy = true;
    Desk::Pool pool;
    const double t0 = now();
    const float dt = pace.step(t0);
    place();
    ink.glass = touch.on;
    if (touch.on) {
      float w, h;
      desk.points(w, h);
      desk.inset(ink.inL, ink.inR);
      ink.inL /= std::max(1.f, w);
      ink.inR /= std::max(1.f, w);
    } else
      ink.inL = ink.inR = 0;
    game.frame(dt, 0, pw, ph, scale * R.scale);
    touch.paint(0, pw, ph);
    if (card) postcard();
#ifdef GRIDLOCK_GL_TALK
    static double from = now();
    static int many = 0;
    if (many++, now() - from > 5) {
      SDL_Log("%.0f pictures a second, %d x %d of %d x %d", many / (now() - from), R.W, R.H, pw, ph);
      from = now();
      many = 0;
    }
#endif
    pace.cost(std::max((float)(now() - t0) * 1000, R.gpuMs));
    R.guess(dt * 1000, (float)(1000 * pace.each / pace.hz));
    show();
    busy = false;
  }
  // Nobody can see the window, but others are in this city, or he is in theirs: everything goes on, only no picture is made.
  void unseen() {
    const double t = now();
    game.advance((float)std::min(.05, std::max(0., t - pace.last)));
    pace.last = t;
    if (const double left = 1 / 70. - (now() - t); left > 0) rest(left);
  }
  void loading(float k) {
    Desk::Pool pool;
    desk.pump();
    static bool on = false;
    if (!on && !(on = desk.active())) desk.come();
    place();
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    front.loading(k, 0, pw, ph);
    desk.flip();
    if (quit) {
      leave();
      exit(0);
    }
  }
  void run() {
    desk.open(this, "Gridlock '02");
#ifndef __ANDROID__  // there the app has one
    icon();
#endif
    ink.say = Touch::say;
    labels();
    saves.open(Saves::folder());
    touch.load();
    game.init([this](float k) { loading(k); });
    game.warm(0, pw, ph, scale, [this](float k) { loading(.95f + .05f * k); });
    gSeat->in = Input();
    held.none(gSeat->in);
    editor.calm();
    ready = true;
    if (!front.toHost.empty()) {  // started again to get here
      Addr a;
      front.sent = true;
      front.go(Front::NET);
      front.at(9);
      if (Addr::parse(front.toHost, NET_PORT, a) && !game.join(a, front.name)) front.notice = guest.why;
      front.toHost.clear();
    }
    if (front.toEdit && gLevel.on) {  // started again to build
      front.leave();
      game.mode = Game::PLAY;
      game.build();
    }
    picture();
#ifdef GRIDLOCK_TEST_HOOK
    testHookStep(*this, true);
#endif
    snd.start();
    desk.live(true);
    while (!quit && !front.quit) {
      Desk::Pool pool;
      desk.typing((game.mode == Game::TITLE || game.mode == Game::PAUSE) ? front.typing() : chat.open || (game.mode == Game::EDIT && (editor.sheet.open || editor.naming.open)));
      desk.pump();
      const bool m0 = menus, free0 = loose;
      menus = game.mode == Game::TITLE || game.mode == Game::PAUSE;
      loose = menus || browsing();
      if (loose)
        grab(false);
      else if (free0) {
        front.press = false;
        float x, y;
        desk.pointer(x, y);
        if (!touch.on && desk.active() && inside(x, y, 0)) grab(true);
      }
      if (menus != m0) labels();  // back in the street the mouse looks around again
      const bool here = desk.active(), see = desk.seen();
      ears.away = !here || (hidden > 0 && now() - hidden > 1);
      if (!here) away();
      desk.nap(!gOnline);  // the system slows programs down that nobody looks at. Not while others depend on this one
      R.dozing = !see || (!here && !gOnline) ||
                 (!gOnline && game.mode == Game::PAUSE &&
                  now() - touched >
                      15);  // in the background and behind a locked screen there is no sound, and a menu that nobody touches needs no sixty pictures a second
      if (see) {
        hidden = 0;
        if (R.dozing) rest(.04);
        picture();
#ifdef GRIDLOCK_TEST_HOOK
        testHookStep(*this);
#endif
      } else {
        const double t = now();
        if (hidden == 0) hidden = t;
        if (t - hidden > 1) away();
        static int n = 0;
        if (gOnline)
          unseen();
        else {
          rest(.05);
          if (++n % 10 == 0) picture();
        }
      }  // nobody can see the window: two pictures a second keep the title in step
    }
    desk.live(false);
    leave();
  }
};
static Window window;
#ifdef GRIDLOCK_TEST_HOOK
#include "24_test_hook.inc"
#endif

int main(int n, char *arg[]) {
#ifdef __ANDROID__
  freopen((disk::games() + "/log.txt").c_str(), "w", stderr);  // nobody sees it otherwise
  std::vector<std::string> note = noteLeft();
  std::vector<char *> with{arg[0]};
  for (auto &q : note) with.push_back(&q[0]);
  n = (int)with.size();
  with.push_back(nullptr);
  arg = with.data();
#elif defined(_WIN32)
  std::vector<std::string> said = wordsSaid();
  std::vector<char *> with;
  for (auto &q : said) with.push_back(&q[0]);
  if (!with.empty()) {
    n = (int)with.size();
    with.push_back(nullptr);
    arg = with.data();
  }
#endif
  Saves::city(n, arg);
  PictureCache::dir = disk::cache();
  for (int i = 1; i + 1 < n; i++) {
    if (!strcmp(arg[i], "--join")) front.toHost = arg[i + 1];
    if (!strcmp(arg[i], "--note")) front.notice = std::string(arg[i + 1]).substr(0, 100);
    front.toEdit |= !strcmp(arg[i], "--edit");  // like --level, but he begins by building
  }
  for (int i = 1; i + 1 < n && front.toHost.empty(); i++)  // whoever goes to somebody else's city leaves his level behind
    if (std::string why; !strcmp(arg[i], "--level") || !strcmp(arg[i], "--edit")) {
      if (!levelFiles.begin(arg[i + 1], Saves::folder() + "/maps", why)) front.notice = "That level cannot be opened: " + why + ".";
    }
  for (int i = 1; i + 1 < n && !front.toHost.empty(); i++)
    if (std::string why; !strcmp(arg[i], "--map") && !MapFiles::visited(arg[i + 1], why)) front.notice = "Their map cannot be opened: " + why + ".";
  Desk::Pool pool;
  window.run();
  if (front.travel) {
    const std::string to = (front.toCity < 0 ? Front::here() == NEW_YORK : front.toCity == (int)MELBOURNE) ? "melbourne" : "newyork";
    if (front.toCity < 0) Saves::write(Saves::folder(), "city.txt", to + "\n");
    std::vector<std::string> args = {"--city", to};
    if (!front.toLevel.empty())
      args.insert(args.end(), {front.toEdit ? "--edit" : "--level", front.toLevel});
    else if (!front.toHost.empty()) {
      args.insert(args.end(), {"--join", front.toHost});
      if (!front.toMap.empty()) args.insert(args.end(), {"--map", front.toMap});
    } else if (!front.toNote.empty())
      args.insert(args.end(), {"--note", front.toNote});
    Desk::again(args);
  }
  return 0;
}
#endif
