// ============================================================================
//  22g. THE SCENE WHILE SOMEBODY BUILDS
//      The time of day that stands still, a clear sky, and streets without
//      traffic or people. All of it is only how the picture is drawn for the
//      one who builds: the clock, the cars and the people of the game go on as
//      if nothing was, so nobody else notices and no rule depends on it.
// ============================================================================

struct Setting {
  // What the catalogue has of it: hours that show a place in another light, and what can be left out.
  enum { DAWN, NOON, DUSK, MIDNIGHT, CLOCK, CARS, WALKERS, BIRDS, SKY, ENTRIES };
  struct Entry {
    const char *name;
    float hour;
  };
  static const Entry &entry(int i) {
    static const Entry all[ENTRIES] = {{"Morning", 8},         {"Midday", 13},    {"Evening", 19.25f}, {"Night", 23},      {"Clock of the game", -1},
                                       {"Traffic", -1}, {"People", -1}, {"Birds, ships, smoke", -1}, {"Clear sky", -1}};
    return all[i];
  }
  enum { TRAFFIC, PEOPLE, SMALL, PARTS };  // SMALL: birds, ships, smoke
  static constexpr float STEP = .25f;      // hours
  bool still = false, clear = false;       // still: hour counts, and not the clock. clear: no rain, no fog, dry streets
  float hour = 13;
  bool gone[PARTS] = {};

  bool any() const { return still || clear || std::find(gone, gone + PARTS, true) != gone + PARTS; }
  float now() const { return still ? hour : gEnv.hour; }
  void hold(float h) { still = true, hour = fmodf(h + 24, 24.f); }
  void turn(int d) {  // the clock, from quarter to quarter
    const float q = now() / STEP;
    hold((d > 0 ? floorf(q + 1.001f) : ceilf(q - 1.001f)) * STEP);
  }
  static std::string clock(float h) {
    const int m = (int)(fmodf(h + 24, 24.f) * 60 + .5f) % 1440;
    return fmt("%d:%02d %s", m / 60 % 12 ? m / 60 % 12 : 12, m % 60, m < 720 ? "AM" : "PM");
  }
  bool on(int i) const {
    if (i < CLOCK) return still && fabsf(hour - entry(i).hour) < .01f;
    return i == CLOCK ? !still : i == SKY ? clear : !gone[i - CARS];
  }
  void use(int i) {
    if (i < CLOCK) hold(entry(i).hour);
    if (i == CLOCK) still = false;
    if (i == SKY) clear = !clear;
    if (i > CLOCK && i < SKY) gone[i - CARS] = !gone[i - CARS];
  }
  // What a snapshot has to say about it.
  std::string about() const {
    if (!any()) return "";
    std::string s = still ? "clock at " + clock(hour) : "";
    static const char *const WHAT[PARTS] = {"no traffic", "no people", "no birds, ships or smoke"};
    if (clear) s += std::string(s.empty() ? "" : ", ") + "clear sky";
    for (int i = 0; i < PARTS; i++)
      if (gone[i]) s += std::string(s.empty() ? "" : ", ") + WHAT[i];
    return s;
  }
  // Around the drawing of a picture: the sky of the scene, and afterwards that of the game again.
  struct Sky {
    const Env was = gEnv;
    Sky(const Setting &s, bool on) {
      if (on && s.still) gEnv.hour = s.hour;
      if (on && s.clear) gEnv.rain = gEnv.wet = gEnv.fog = 0;
    }
    ~Sky() { gEnv = was; }
    Sky(const Sky &) = delete;
    Sky &operator=(const Sky &) = delete;
  };
};
