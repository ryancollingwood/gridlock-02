  // ---- what is on offer while nothing is running ----
  CastMember host[DEF_N];
  uint32_t told = 0;
  float callT = 0, awake = -1, bell = 0, rangT = -9, giftT = 0;
  Slot gift;
  bool giftGone = false;
  int bought = 0, garage = VK_SPORT;
  unsigned garageCol = 0xd8201a;
  std::vector<std::pair<int, unsigned>> owns;
  size_t pick = 0;
  bool pitched = false;
  float roll = -1;
  int dawn = 24;
  std::vector<int> wanted;
  long shift = 0;
  int streak = 0, level = 0;
  float best = 0;
  uint32_t beaten = 0, raced = 0;
  std::string where;
  void script(float dt);
  void side(float dt);
  void offers(float dt);
  void idle(float dt);
  void sideBegin(int kind, int n = 0);
  void quit(const std::string &why) {
    clean();
    cur = -1;
    restT = 2;
    if (!why.empty()) gDash.say(why, shift ? "Earned $" + commas(shift) : "", 0xffc020, 3);
    shift = 0;
    streak = 0;
  }
  vec3 kerb(vec3 c, float r0, float r1);
  void taxi(float dt);
  void vigil(float dt);
  void street(float dt);
  void cross(float dt);
  void tricks(float dt);
  void yard();
  void step(float dt);
  void sceneStep(float dt) {
    if (scene.empty()) return;
    if (hero.veh >= 0) cars.v[hero.veh].v *= .96f;
    if (gKeys.ok && beatT > .3f) beatD = 0;
    beatT += dt;
    gKeys.ok = false;
    if (beatD > 0 && beatT < beatD) return;
    if (beatD > 0 || beatT > .02f + beatD) {
      if (beatD > 0 || beat > 0) {
        gDash.line.clear();
        gDash.lineT = 0;
      }
    }
    if (beat >= scene.size()) {
      scene.clear();
      face = true;
      gDash.line.clear();
      if (after) {
        auto f = std::move(after);
        after = nullptr;
        f();
      }
      return;
    }
    const Beat &b = scene[beat++];
    beatT = 0;
    beatD = 1.2f + strlen(b.text) * .048f;
    gDash.talk(CAST_NAME[b.who], b.text, beatD + .1f);
  }
  // After a scene and at the start of a second try he looks down the road he has to take.
  void look(vec3 to) {
    vec3 w = flat(to - hero.p);
    if (len(w) > 60) {
      auto r = gMap.route(hero.p, to);
      float go_ = 24;
      for (size_t i = 1; i < r.size(); i++)
        if ((go_ -= len(r[i] - r[i - 1])) < 0) {
          w = flat(r[i] - hero.p);
          break;
        }
    }
    if (len(w) < 1) return;
    const float y = atan2f(w.z, w.x);
    gViewer.turn(y);
    if (hero.mode == PM_FOOT) player.face(y);
  }
  vec3 headOf(int who, vec3 *f = nullptr) const {
    if (who != C_DEX)
      for (auto &a : act)
        if (a.on && a.who == who) {
          if (f) *f = yawDir(a.yaw);
          return a.p + vec3{0, 1.58f * a.look.scale, 0};
        }
    if (f) *f = yawDir(hero.yaw);
    return game_head();
  }
  static vec3 game_head() {
    return hero.riding() && hero.mode == PM_CAR ? cars.v[hero.veh].at(cars.v[hero.veh].s().seat + vec3{0, .72f, 0})
           : hero.mode == PM_BOARD              ? sk8.sk.j[J_HEAD]
                                                : player.sk.j[J_HEAD];
  }
  // Last word on the camera: talking scenes, the jump camera and the dip to black.
  void film(View &v) const {
    if (!scene.empty() && beat > 0) {
      int who = scene[beat - 1].who;
      vec3 S_ = headOf(who), O = headOf(who == C_DEX ? act[with].who : C_DEX);
      vec3 d = flat(O - S_);
      float D = len(d);
      d = D > .3f ? d / D : yawDir(act[with].yaw);
      vec3 sd{-d.z, 0, d.x};
      int k = (int)beat;
      const Vehicle *in = hero.mode == PM_CAR && hero.veh >= 0 ? &cars.v[hero.veh] : nullptr;
      bool wide = k == 1, over = !wide && !in && k % 3 == 0 && D > 1 && D < 5;
      float push = beatT * .05f;
      vec3 mid = (S_ + O) * .5f, eye, at;
      float fov = .6f, best = -1;
      for (float q : {1.f, -1.f}) {
        if (q < 0 && best > .93f) break;
        vec3 e, a;
        float f;
        if (wide) {
          a = mid - vec3{0, .35f, 0};
          e = mid + sd * (q * (3.4f + D * .5f)) + d * .8f + vec3{0, .5f, 0};
          f = .75f;
        } else if (in && who == C_DEX) {
          a = S_;
          e = in->at({in->s().half.x + 1.1f - push, in->s().seat.y + .95f, in->s().seat.z + q * .7f});
          f = .42f;
        } else if (over) {
          a = S_ + sd * (q * -.12f);
          e = O + d * .75f + sd * (q * .55f) + vec3{0, .12f, 0};
          f = .62f;
        } else {
          a = S_ + vec3{0, -.07f, 0} + sd * (q * .13f);
          e = S_ + (d * .86f + sd * (q * .5f)) * (1.55f - push) + vec3{0, .02f, 0};
          f = .60f;
        }
        vec3 w = e - a;
        float L = len(w), T = W.ray(a, w / L, L + .2f, true) / (L + .2f);
        if (T > best) {
          best = T;
          eye = a + w * std::min(1.f, std::max(.3f, T - .03f));
          at = a;
          fov = f;
        }
      }
      float g = W.ground(eye.x, eye.z, eye.y + .5f).y;
      eye.y = std::max(eye.y, g + .3f);
      v = View();
      v.eye = eye;
      v.at = at;
      v.fov = fov;
      v.dof = wide ? 0 : .5f;
      v.focus = len(S_ - eye);
      v.fade *= 1 - places.dark();
      return;
    }
    places.film(v);
  }
  void draw(MB &b, const Snap &s, const View &v) {
    const std::string *w = gDash.line.empty() ? nullptr : &gDash.line.front().who;
    auto cast = [&](const CastMember &a) {
      if (a.on || gViewer.replaying) a.draw(b, s, v, w && *w == CAST_NAME[a.who]);
    };
    for (auto &a : act) cast(a);
    for (auto &a : host) cast(a);
    places.draw(b, s, v);
  }
};
static Missions missions;
static bool gStory = true;  // gStory: the first call comes by itself
