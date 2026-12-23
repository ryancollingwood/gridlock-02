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
  // ---- Melbourne ----
  uint32_t seed = 3000;                 // of this saved game
  int quests[QUEST_N] = {}, quest = 0;  // how often each has been done; the one that is running
  vec3 post[QUEST_N];                   // where those who give them stand
  float postYaw[QUEST_N] = {};
  QuestPlan plan;
  uint32_t questSeed(int q, int round) const;
  void questPosts();
  vec3 kerbSide(vec3 p, float *yaw = nullptr) const;
  QuestPlan questPlan(int q, int round) const;
  bool questOpen(int q) const;
  void questBegin(int q, bool again = false);
  void questPass();
  void questOffers(float dt);
  void questStep(float dt);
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
};
static Missions missions;
static bool gStory = true;  // gStory: the first call comes by itself
