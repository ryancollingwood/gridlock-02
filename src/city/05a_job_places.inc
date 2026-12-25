// ---- places that the jobs of New York use -------------------------------------
// The scripts ask for them by name (18_missions/07_job_scripts.inc). Those that depend on the shape of the city, such as the end of the flight deck, are fixed;
// a level may move the others. Keys are names in a level file: they must never change. Who gives a job, and where, is in DEF.
enum JobPlace {
  JP_RAIL, JP_POUND, JP_MURRAY, JP_GT, JP_DROP, JP_BIKES = JP_DROP + 5, JP_STUNT_BIKE = JP_BIKES + 15, JP_STUNT_RAMP, JP_BUS, JP_FLEET,
  JP_FAY = JP_FLEET + 6, JP_OFFICE, JP_BINGO, JP_VAN, JP_VAN_WAY, JP_COINS = JP_VAN_WAY + 7, JP_CARS, JP_DECK_CAR = JP_CARS + 14, JP_DECK_RAMP, JP_DECK_TURN,
  JP_DECK_TOP, JP_DECK_END, JP_LIMO, JP_CHASE_CAR, JP_CHASE_VAN, JP_BRIDGE, JP_WALL, JP_TANK = JP_WALL + 4, JP_BRIDGE_END, JP_TURN, JP_CLIFF, JP_RIVER, JP_N
};
struct JobPlaceDef {
  int first, n, job;
  const char *key, *name;  // with a number behind it if there are several
  bool fixed;
  vec3 at[15];
};
static const JobPlaceDef JOB_PLACES[] = {
    {JP_RAIL, 1, 0, "rail", "The rail to grind", false, {{-23.5f, 1, 1.2f}}},
    {JP_POUND, 1, 1, "pound", "Murray's towed cab", false, {{-184, 1, 121}}},
    {JP_MURRAY, 1, 1, "murray", "Where the cab goes", false, {{-82.6f, 1, 26}}},
    {JP_GT, 1, 2, "gt", "The parked Vesper GT", false, {{301, 1, -299.3f}}},
    {JP_DROP, 5, 3, "drop", "Envelope", false, {{626.5f, 1, 40}, {781.5f, 1, -114}, {978.4f, 1, -118}, {1157, 1, -566}, {870, 1, -771}}},
    {JP_BIKES, 15, 4, "bikes", "Gate of the motorcycle race", false,
     {{440, 1, 166}, {440, 1, 330}, {352, 1, 375}, {0, 1, 375}, {-350, 1, 375}, {-434, 1, 260}, {-434, 1, -38}, {-434, 1, -330}, {-499, 22, -600},
      {-640, 36, -766}, {-960, 44, -766}, {-1290, 43, -766}, {-1385, 41, -766}, {-1425, 41, -690}, {-1425, 41, -590}}},
    {JP_STUNT_BIKE, 1, 5, "stuntbike", "The red motorcycle", false, {{-279, 1, 961}}},
    {JP_STUNT_RAMP, 1, 5, "stuntramp", "The ramp over the lot", true, {{-300, 2, 961}}},
    {JP_BUS, 1, 6, "bus", "The borrowed bus", false, {{-1651, 41, 172}}},
    {JP_FLEET, 6, 6, "fleet", "One of Lott's fleet", false,
     {{-1676, 41, 128}, {-1692, 41, 128}, {-1708, 41, 128}, {-1676, 41, 157}, {-1692, 41, 157}, {-1716, 41, 143}}},
    {JP_FAY, 1, 7, "fay", "Fay's car", false, {{87, 1, -548}}},
    {JP_OFFICE, 1, 7, "office", "Lott's office", false, {{1131, 1, -90}}},
    {JP_BINGO, 1, 7, "bingo", "Bingo", false, {{-101.5f, 1, -300}}},
    {JP_VAN, 1, 8, "van", "Where the coin van appears", false, {{268, CURB, 330}}},
    {JP_VAN_WAY, 7, 8, "vanway", "Corner on the coin van's round", false,
     {{264, 1, 380}, {264, 1, 0}, {264, 1, -380}, {440, 1, -456}, {440, 1, 0}, {440, 1, 456}, {264, 1, 456}}},
    {JP_COINS, 1, 8, "coins", "Murray's lot", false, {{-174.5f, 1, 124}}},
    {JP_CARS, 14, 9, "cars", "Gate of the crosstown race", false,
     {{1804, 1, -763}, {1584, 1, -765}, {1232, 1, -765}, {880, 1, -765}, {792, 1, -646}, {792, 1, -266}, {792, 1, 38}, {792, 1, 330}, {704, 1, 375}, {352, 1, 375},
      {0, 1, 375}, {-350, 1, 375}, {-434, 1, 260}, {-434, 1, 86}}},
    {JP_DECK_CAR, 1, 10, "deckcar", "The orange Vesper GT", false, {{-484, 1, 17}}},
    {JP_DECK_RAMP, 1, 10, "deckramp", "Up to the flight deck", true, {{-606, 14, 17}}},
    {JP_DECK_TURN, 1, 10, "deckturn", "Between the jets", true, {{-604, 16, 34}}},
    {JP_DECK_TOP, 1, 10, "decktop", "Back to one", true, {{-625, 15.3f, 44}}},
    {JP_DECK_END, 1, 10, "deckend", "End of the flight deck", true, {{-698, 19, 46}}},
    {JP_LIMO, 1, 11, "limo", "Lott's limousine", false, {{136, 1, 117}}},
    {JP_CHASE_CAR, 1, 11, "chasecar", "The car that hunts him", false, {{88, 1, 60}}},
    {JP_CHASE_VAN, 1, 11, "chasevan", "The van that hunts him", false, {{80, 1, 74}}},
    {JP_BRIDGE, 1, 11, "bridge", "Start of the bridge", true, {{-150, 6, -757}}},
    {JP_WALL, 4, 11, "wall", "Police on the bridge", true, {{-640, 46, -769}, {-643, 46, -763}, {-1180, 46, -769}, {-1184, 46, -758}}},
    {JP_TANK, 1, 11, "tank", "The smoking truck", true, {{-900, 46, -764}}},
    {JP_BRIDGE_END, 1, 11, "bridgeend", "End of the bridge", true, {{-1400, 42, -757}}},
    {JP_TURN, 1, 11, "turn", "Corner of Duer Place", true, {{-1560, 41, -440}}},
    {JP_CLIFF, 1, 11, "cliff", "The cliff", true, {{-1384, 44, -440}}},
    {JP_RIVER, 1, 11, "river", "The Hudson", true, {{-1250, 3, -440}}},
};
// Where they are now.
struct JobPlaces {
  vec3 at[JP_N];
  JobPlaces() { reset(); }
  void reset() {
    for (const JobPlaceDef &d : JOB_PLACES)
      for (int i = 0; i < d.n; i++) at[d.first + i] = d.at[i];
  }
  static const JobPlaceDef &def(int p) {
    const JobPlaceDef *o = JOB_PLACES;
    for (const JobPlaceDef &d : JOB_PLACES)
      if (p >= d.first) o = &d;
    return *o;
  }
};
static JobPlaces gJobPlaces;
static const vec3 &jobAt(int p) { return gJobPlaces.at[p]; }
static std::vector<vec3> jobWay(int first) {  // all of a kind, in order: the gates of a race
  const int n = JobPlaces::def(first).n;
  return std::vector<vec3>(gJobPlaces.at + first, gJobPlaces.at + first + n);
}
#define GRIDLOCK_LEVEL_JOBS 1  // for a harness that has to fit older versions as well
// ---- names of jobs and places in a level file ---------------------------------
// Jobs of Melbourne count from MEL on, and their stops are q * STOPS + i behind that, so that a number means the same in every level.
struct JobKeys {
  static const int MEL = 100, STOPS = 16, NY_N = 12, MEL_N = 8, PLACE_MEL = 1000;
  static inline const char *const NY[NY_N] = {"blockparty", "murray",     "chrome",   "zoomzoom",  "noparking",    "thunder",
                                              "bumpercrop", "bridgeclub", "quarters", "crosstown", "waterlanding", "thelot"};
  static inline const char *const IN_MEL[MEL_N] = {"flatwhite", "lostproperty", "rosa", "ute", "hookturn", "council", "thief", "lasttram"};
  static inline const int STOP_N[MEL_N] = {5, 6, 3, 1, 8, 1, 7, 5};  // the most that a round can have; one that has fewer leaves out the last ones
  static bool job(int m) { return (m >= 0 && m < NY_N) || (m >= MEL && m < MEL + MEL_N); }
  static bool place(int p) {
    if (p < PLACE_MEL) return p >= 0 && p < JP_N && !JobPlaces::def(p).fixed;
    const int q = (p - PLACE_MEL) / STOPS;
    return q < MEL_N && (p - PLACE_MEL) % STOPS < STOP_N[q];
  }
  static bool melbourne(int what, bool isPlace) { return what >= (isPlace ? PLACE_MEL : MEL); }
  static int jobOf(int p) { return p < PLACE_MEL ? JobPlaces::def(p).job : MEL + (p - PLACE_MEL) / STOPS; }
  static const char *key(int m) { return m < MEL ? NY[m] : IN_MEL[m - MEL]; }
  static int find(const std::string &s) {
    for (int m = 0; m < MEL + MEL_N; m++)
      if (job(m) && s == key(m)) return m;
    return -1;
  }
  static std::string placeKey(int p) {
    if (p >= PLACE_MEL) return std::string(IN_MEL[(p - PLACE_MEL) / STOPS]) + fmt(" %d", (p - PLACE_MEL) % STOPS + 1);
    const JobPlaceDef &d = JobPlaces::def(p);
    return d.n > 1 ? d.key + fmt(" %d", p - d.first + 1) : std::string(d.key);
  }
};
