// ---- a job that a level has added ----
// As it is while somebody does it: a change to the level counts from the next time. Texts stay where they are while the game runs.
static_assert(CAR_KEYS == VK_N && CAST_KEYS == C_ROLES && CAST_FARE == C_FARE, "every vehicle and everybody in the cast needs a name in level files");
struct MadeJob {
  struct Stage {
    int id = 0, kind = SG_GO, car = -1, who = -1, time = 0, amount = 0;
    vec3 p;
    float yaw = 0, R = 3;
    const char *text = "";
    std::vector<vec3> stop;
  };
  int id = 0, who = C_MINA, needs = 0, after[AFTER] = {};
  const char *name = "", *call = nullptr;
  vec3 at;
  float yaw = 0;
  long pay = 0;
  std::vector<Stage> stage;
  // Whether the job car is still wanted from stage i on.
  bool wantsCar(size_t i) const {
    for (; i < stage.size() && stage[i].kind != SG_CAR; i++)
      if (stage[i].kind == SG_DRIVE || stage[i].kind == SG_RACE) return true;
    return false;
  }
  // Where somebody stands who has just done everything before stage i.
  vec3 before(size_t i) const {
    while (i-- > 0)
      if (const Stage &s = stage[i]; s.kind != SG_SAY && s.kind != SG_POLICE) return s.stop.empty() ? s.p : s.stop.back();
    return at;
  }
  const Stage *lastCar(size_t i) const {
    while (i-- > 0)
      if (stage[i].kind == SG_CAR) return &stage[i];
    return nullptr;
  }
};
