  // ---- talking scenes ----
  void sceneStep(float dt) {
    if (scene.empty()) return;
    if (gSeat->hero.veh >= 0) cars.v[gSeat->hero.veh].v *= .96f;
    if (gSeat->keys.ok && beatT > .3f) beatD = 0;
    beatT += dt;
    gSeat->keys.ok = false;
    if (beatD > 0 && beatT < beatD) return;
    if (beatD > 0 || beatT > .02f + beatD) {
      if (beatD > 0 || beat > 0) {
        gSeat->dash.line.clear();
        gSeat->dash.lineT = 0;
      }
    }
    if (beat >= scene.size()) {
      scene.clear();
      face = true;
      gSeat->dash.line.clear();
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
    gSeat->dash.talk(CAST_NAME[b.who], b.text, beatD + .1f);
  }
  vec3 headOf(int who, vec3 *f = nullptr) const {
    if (who != C_DEX)
      for (auto &a : act)
        if (a.on && a.who == who) {
          if (f) *f = yawDir(a.yaw);
          return a.p + vec3{0, 1.58f * a.look.scale, 0};
        }
    if (f) *f = yawDir(gSeat->hero.yaw);
    return game_head();
  }
};
