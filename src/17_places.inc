// ============================================================================
//  17. THINGS TO FIND, PLACES TO GO
//      Pick-ups, lost tapes, stunt jumps, the spray shops, the surplus stall
//      and the safehouse, and the light that marks a spot in the street.
// ============================================================================

static float len2(vec3 a) { return dot(a, a); }
static bool near2(vec3 a, vec3 b, float r, float h = 3) { return len2(flat(a - b)) < r * r && fabsf(a.y - b.y) < h; }
static vec3 onLand(vec3 p) {
  p.y = W.ground(p.x, p.z, p.y + .02f).y;
  return p;
}  // p.y comes in as the highest ground to stand on

// ---- a column of light over a ring on the ground, and an arrow that can be seen from far away ----
struct Beacon {
  vec3 p;
  float r;
  vec3 col;
  bool arrow;
  uint32_t who;  // which players see it, a bit for each seat
};
struct Beacons {
  std::vector<Beacon> list;
  uint32_t who = ~0u;
  void add(vec3 p, float r, unsigned col, bool arrow = true) { list.push_back({p, r, rgb(col), arrow, who}); }  // emptied before every tick
};
static Beacons beacons;

// ---- what lies about ----
enum PickKind { PU_TAPE, PU_FOOD, PU_ARMOR, PU_BAT, PU_PISTOL, PU_SMG, PU_BRIBE, PU_CASH, PU_N };
static const unsigned PICK_COL[PU_N] = {0xff5fa2, 0x5fe07a, 0x4aa8ff, 0xffa24a, 0xffa24a, 0xff6a3a, 0xffd84a, 0x7af08a};
static const unsigned OWN_TAPE_COL = 0x4ae0f0;  // of the tapes that a level has added
struct Pick {
  int kind;
  vec3 p;
  long price;
  int id = 0;      // its permanent number: see Finds
  float back = 0;  // seconds until it is there again
  float away = 0;  // how long it stays away; 0: as usual for its kind
  long sum = 0;    // what cash is worth
};  // price 0: free, comes back after a while. p.y: highest ground
// Two lists of places, one for each city; the one of the city he is in is used like an array.
template <class T>
struct Both {
  const T *a;
  int na;
  const T *b;
  int nb;
  template <int N, int M>
  constexpr Both(const T (&x)[N], const T (&y)[M]) : a(x), na(N), b(y), nb(M) {}
  const T *begin() const { return melbourne() ? b : a; }
  const T *end() const { return begin() + n(); }
  int n() const { return melbourne() ? nb : na; }
  const T &operator[](int i) const { return begin()[i]; }
};
// ---- where everything is ----
// y is always the highest ground a thing may stand on: it is put down on whatever lies below that. `placescheck` walks to every one of these.
static const Pick PICKS_NY[] = {
    {PU_FOOD, {30, 1, 40}, 0},
    {PU_ARMOR, {-291, 1, -62}, 0},
    {PU_BRIBE, {-43.4f, 1, 272.4f}, 0},
    {PU_BAT, {-62, 1, 7.6f}, 0},
    {PU_BRIBE, {-172, 1, 126}, 0},
    {PU_PISTOL, {-600, 10, -262}, 0},
    {PU_BRIBE, {-650, 10, -284}, 0},
    {PU_ARMOR, {-1212, 3, 580}, 0},
    {PU_SMG, {-1262, 3, 690}, 0},
    {PU_FOOD, {-1392, 41, -556}, 0},
    {PU_BRIBE, {-1700, 41, -800}, 0},
    {PU_BRIBE, {-1690, 41, 82}, 0},
    {PU_BAT, {-1588, 41, -330}, 0},
    {PU_ARMOR, {-1222, 3, -878}, 0},
    {PU_BRIBE, {-1293, 3, -1006}, 0},
    {PU_FOOD, {532, 1, -1040}, 0},
    {PU_PISTOL, {500, 2, -985}, 0},
    {PU_BRIBE, {556, 3, -1180}, 0},
    {PU_ARMOR, {319, 1, 655}, 0},
    {PU_BRIBE, {6, 1, 116}, 0},
    {PU_BRIBE, {-20, 1, -178}, 0},
    {PU_BRIBE, {978, 1, 392}, 0},
    {PU_BRIBE, {1861, 1, 30}, 0},
    {PU_FOOD, {1868, 1, 380}, 0},
    {PU_SMG, {1900, 1, -1000}, 0},
    {PU_BRIBE, {-870, 43, -748.6f}, 0},
    {PU_BRIBE, {440, 1, 200}, 0},
    // on the tables of the surplus stalls
    {PU_SMG, {-78.6f, 1, 40.4f}, 1500},
    {PU_BAT, {-78.6f, 1, 41.2f}, 40},
    {PU_PISTOL, {-78.6f, 1, 42}, 220},
    {PU_ARMOR, {-78.6f, 1, 42.8f}, 250},
};
static const Pick PICKS_MEL[] = {
    {PU_FOOD, {20.5f, 9.8f, 336}, 0},
    {PU_ARMOR, {-164.5f, 8.7f, -218.5f}, 0},
    {PU_BRIBE, {-220.5f, 6.5f, -18.5f}, 0},
    {PU_BAT, {221.5f, 21.8f, 51.5f}, 0},
    {PU_BRIBE, {55.5f, 12.8f, 342.5f}, 0},
    {PU_FOOD, {-176.5f, 2.1f, 798.5f}, 0},
    {PU_ARMOR, {-112.5f, -.1f, 453.5f}, 0},
    {PU_BRIBE, {-35.5f, 7.8f, 55.5f}, 0},
    {PU_BRIBE, {95.5f, -.1f, 511.5f}, 0},
    {PU_BAT, {-226.5f, 3.8f, 345.5f}, 0},
    {PU_BRIBE, {-154.5f, 9.2f, -351.5f}, 0},
    {PU_PISTOL, {-139.5f, 4.9f, 671.5f}, 0},
    {PU_BRIBE, {188.5f, 4.7f, 408.5f}, 0},
    {PU_FOOD, {-13.5f, 8.9f, 753.5f}, 0},
    {PU_FOOD, {8.5f, 10, -173.5f}, 0},
    {PU_BRIBE, {-105.5f, 3.5f, 532.5f}, 0},
    {PU_PISTOL, {159.5f, 19.5f, -111.5f}, 0},
    {PU_BRIBE, {18.5f, 1, 407.5f}, 0},
    {PU_BRIBE, {75.5f, 8.8f, 170.5f}, 0},
    {PU_SMG, {-448.5f, 1.7f, 497.5f}, 0},
    {PU_BRIBE, {-10.5f, 11.3f, -301.5f}, 0},
    {PU_FOOD, {-11.5f, 10, -25.5f}, 0},
    {PU_BRIBE, {-363.5f, 1.2f, 710.5f}, 0},
    {PU_BRIBE, {133.5f, 6.6f, 809.5f}, 0},
    {PU_FOOD, {-382.5f, 1.9f, 459.5f}, 0},
    {PU_ARMOR, {223.5f, 16.2f, -380.5f}, 0},
    {PU_BRIBE, {-221.5f, 7.3f, -177.5f}, 0},
    // on the table of the surplus stall
    {PU_SMG, {32.5f, 8.2f, 82.3f}, 1500},
    {PU_BAT, {32.5f, 8.2f, 83.1f}, 40},
    {PU_PISTOL, {32.5f, 8.2f, 83.9f}, 220},
    {PU_ARMOR, {32.5f, 8.2f, 84.7f}, 250},
};
static const Both<Pick> PICKS(PICKS_NY, PICKS_MEL);

struct Booth {
  const char *name;
  vec3 p;
  float yaw;
};  // yaw: the way its front looks
static const Booth SPRAY_NY[] = {{"NO QUESTIONS AUTO PAINT", {-298.6f, CURB, -52}, 0},
                              {"NO QUESTIONS, SOUTH", {312, CURB, 649.5f}, PI / 2},
                              {"NO QUESTIONS, NEW JERSEY", {-1724.4f, NJ_Y, 177}, 0}};
static const Booth SPRAY_MEL[] = {{"NO WORRIES PANEL & PAINT", {20.5f, 8.44f, 47.5f}, PI},
                                  {"NO WORRIES, SOUTHBANK", {-222.5f, 2.5f, 605.5f}, PI / 2},
                                  {"NO WORRIES, FLINDERS ST", {236.5f, 10.09f, 251.5f}, -PI / 2}};
static const Both<Booth> SPRAY(SPRAY_NY, SPRAY_MEL);
static const int SPRAY_N = 3;
static const Booth STALL_NY[] = {{"SAL'S SURPLUS", {-78.6f, CURB, 41.6f}, 0}};
static const Booth STALL_MEL[] = {{"BAZ'S DISPOSALS", {32.5f, 7.09f, 83.5f}, PI}};
static const Both<Booth> STALL(STALL_NY, STALL_MEL);
static const Booth SAFE_NY[] = {{"HOME", {54.6f, 1, -11.2f}, PI / 2}}, SAFE_MEL[] = {{"HOME", {52.5f, 8.8f, 253.5f}, -PI / 2}};
static const Booth &safeHouse() { return melbourne() ? *SAFE_MEL : *SAFE_NY; }
static const Booth WANTED{"ADOPTION LIST", {-1221, NJ_LOW, 604}, 0}, MOTORS{"MURRAY'S MOTORS", {-77, 1, 31.5f}, PI};

// Sixty tapes of the skate video Mina shot all summer.
static const vec3 TAPES_NY[] = {
    {-17, 1, 25},
    {60, 1, 7},
    {-39, 3, 40},
    {42, 1.6f, 25},
    {6, 1, 90},
    {-291, 1, -42},
    {-172, 1, 120},
    {-20, 1, -170},
    {-517.3f, 1, 22.5f},
    {-600, 9.6f, -262},
    {-650, 15.6f, 50},
    {-692, 1, 14},
    {-531.8f, 1, -899.2f},
    {-544.7f, 1, -130.2f},
    {-599.7f, 1, 633.6f},
    {-552.7f, 1, 828.6f},
    {-596.6f, 1, 1037.6f},
    {-349, 7, 960.9f},
    {-225.5f, 9.2f, -751},
    {-224.6f, 1, 720},
    {-162.7f, 1, 947.7f},
    {-231, 1, -1054.7f},
    {20.3f, 1, -487.5f},
    {-44.5f, 1, -643.1f},
    {47.8f, 1, 264.4f},
    {200, 14, 500},
    {184, 13, 430},
    {211.5f, 4, 1028.1f},
    {126.7f, 1, -335.2f},
    {176.8f, 1, 568},
    {401, 1, 141},
    {355.8f, 1, -857.5f},
    {398.8f, 5.8f, -988.9f},
    {524, 6.2f, -1169.9f},
    {578, 1.5f, -962},
    {685.5f, 0.8f, -1019.6f},
    {550.4f, 1, 41.7f},
    {573.2f, 1, 338.7f},
    {528.3f, 1, 824},
    {719.4f, 2.7f, -193.2f},
    {764, 3.1f, 420.9f},
    {702.8f, 1, -491.9f},
    {821, 2, -265.2f},
    {980.3f, 3.8f, 792.8f},
    {1021.5f, 1.2f, -650.9f},
    {1055.6f, 1, 129.2f},
    {1132.5f, 1, -955.1f},
    {1160, 7, 300},
    {1303.4f, 4.8f, 276.4f},
    {1391, 1.7f, -492.7f},
    {1431.7f, 1.6f, 491.7f},
    {1583.2f, 1, -427.8f},
    {1836.3f, 3.8f, -1027.2f},
    {1903.1f, 1, -295},
    {1883.7f, 1, 759.7f},
    {-1802.3f, 52.3f, -611},
    {-1697.8f, 26.6f, 550.4f},
    {-1583, 41, -345},
    {-1215.3f, 0, -396.3f},
    {-1277.4f, 3.6f, 106.2f},
};
static const vec3 TAPES_MEL[] = {
{-199.5f, 1.9f, 452.5f},
    {220.5f, 18, -452.5f},
    {-220.5f, 7, -107.5f},
    {302.5f, 1.8f, 655.5f},
    {238.5f, 17.3f, 138.5f},
    {-431.5f, 2.2f, 735.5f},
    {-561.5f, 0.9f, 441.5f},
    {94.5f, 14.6f, -158.5f},
    {-74.5f, 6.8f, 167.5f},
    {107.5f, 2.8f, 417.5f},
    {42.5f, 12.6f, -354.5f},
    {67.5f, 9.8f, 869.5f},
    {-221.5f, 9.1f, -290.5f},
    {-219.5f, 5.8f, 70.5f},
    {223.5f, 16, -277.5f},
    {83.5f, 8.8f, 245.5f},
    {-227.5f, 3.1f, 245.5f},
    {-65.5f, 9.4f, -219.5f},
    {239.5f, 15.9f, 309.5f},
    {-38.5f, 9.1f, 498.5f},
    {148.5f, 1.8f, 576.5f},
    {171.5f, 3.6f, 747.5f},
    {-33.5f, 9, 344.5f},
    {-151.5f, 5.6f, 591.5f},
    {242.5f, 1.4f, 467.5f},
    {-244.5f, 2.4f, 854.5f},
    {-487.5f, 1.1f, 614.5f},
    {-279.5f, 2.6f, 607.5f},
    {-91.5f, 7.4f, 736.5f},
    {-321.5f, -0.1f, 422.5f},
    {-12.5f, 10.1f, -98.5f},
    {-442.5f, -1.1f, 419.5f},
    {218.5f, 19.9f, -157.5f},
    {121.5f, 15.3f, 112.5f},
    {-74.5f, 10.1f, -337.5f},
    {-19.5f, 14.8f, -452.5f},
    {-322.5f, 1.6f, 770.5f},
    {-143.5f, 3.8f, 356.5f},
    {-34.5f, 8.8f, 830.5f},
    {39.5f, 7.6f, 574.5f},
    {-381.5f, 2.2f, 640.5f},
    {155.5f, 14.4f, -359.5f},
    {-223.5f, 9.8f, -395.5f},
    {36.5f, 11.2f, -245.5f},
    {-103.5f, 7.9f, -111.5f},
    {19.5f, 8.2f, 122.5f},
    {250.5f, 1.5f, 568.5f},
    {182.5f, 10.2f, 222.5f},
    {73.5f, 6.4f, 769.5f},
    {-176.5f, 4.8f, 160.5f},
    {142.5f, 15.8f, 325.5f},
    {-17.5f, 7.4f, 248.5f},
    {205.5f, 1.9f, 656.5f},
    {139.5f, 18.3f, 10.5f},
    {-289.5f, 2.1f, 512.5f},
    {133.5f, 14.1f, -245.5f},
    {-125.5f, 4.8f, 80.5f},
    {-516.5f, 1, 524.5f},
    {-22.5f, 7.2f, 924.5f},
    {-52.5f, 10.8f, 593.5f},
};
static const Both<vec3> TAPES(TAPES_NY, TAPES_MEL);
static_assert(sizeof TAPES_NY / sizeof *TAPES_NY <= 64 && sizeof TAPES_MEL / sizeof *TAPES_MEL <= 64, "saves and messages keep them as a bit each");

// Plywood ramps somebody left where the ground ends, all of one size: p on the ground under the middle, yaw the way up.
static const vec3 RAMP_SIZE{5.5f, 2.3f, 3};  // half length, height at the lip, half width
struct Plywood {
  vec3 p;
  float yaw;
};
static const Plywood RAMPS_NY[] = {{{-1277, 2, -984}, 0},      {{-1384, 40, -548}, 0}, {{1908, CURB, 380}, 0},  {{-694, CURB, 8}, PI},
             {{-1738, 40, 441}, PI / 2}, {{606, .9f, -1020}, 0}, {{-1263.6f, 2, 590}, 0}, {{-1182, 2, 694.4f}, PI / 2}};
static const Plywood RAMPS_MEL[] = {{{53.5f, 2.78f, 552.5f}, PI},      {{-393.5f, .88f, 493.5f}, PI / 2}, {{-299.5f, .88f, 443.5f}, 0},      {{133.5f, 1.31f, 616.5f}, PI},
                                    {{181.5f, .91f, 654.5f}, PI / 2}, {{116.5f, 3.81f, 751.5f}, PI / 2}, {{51.5f, 6.19f, 768.5f}, -PI / 2}, {{138.5f, 5, 405.5f}, PI}};
static const Both<Plywood> RAMPS(RAMPS_NY, RAMPS_MEL);

// Unique jumps: take-off within r of p while heading along yaw; d: metres to fly. wet: coming down in the river counts.
struct Jump {
  const char *name;
  vec3 p;
  float r, yaw, d;
  bool wet;
  int id = 0;
};
static const Jump JUMPS_NY[] = {
    {"34TH ST GAP", {-352, 9, 961}, 14, PI, 40, false},
    {"ROOF TO ROOF", {184, 14, 466}, 12, -PI / 2, 20, false},
    {"THE MAIL RUN", {241, 5, 1027.5f}, 14, 0, 14, false},
    {"UNFINISHED BUSINESS", {1153.4f, 10, 369}, 10, 1.905f, 14, false},
    {"TERRACE LEAP", {546, 6, -1174}, 13, -PI / 2, 15, false},
    {"WHALE ROCK", {513, 4, -958}, 9, 0, 12, false},
    {"CATAPULT", {-698, 20, 45}, 16, PI, 40, true},
    {"TERMINAL SPEED", {-690, 13, -273}, 10, PI, 22, true},
    {"DEAD END FLYOVER", {-1806, 54, -622}, 10, -PI / 2, 30, false},
    {"DUER DILIGENCE", {-1384, 44, -440}, 14, 0, 45, true},
    {"EXPORT QUALITY", {-1182, 5, 700}, 8, PI / 2, 14, true},
    {"END OF THE ROAD", {-1271, 5, -984}, 8, 0, 14, true},
    {"LOOKOUT BELOW", {-1378, 43, -548}, 8, 0, 40, true},
    {"FORTY-SECOND AND OUT", {1913, 3, 380}, 9, 0, 14, true},
    {"SHORT PIER, LONG DRIVE", {-700, 3, 8}, 8, PI, 14, true},
    {"QUARRY LEAP", {-1738, 43, 447}, 8, PI / 2, 40, false},
    {"DUCK, DUCK, DEX", {612, 4, -1020}, 8, 0, 14, true},
    {"PICNIC TABLE", {-47, 1, .8f}, 3, 0, 4.5f, false},
    {"HEIGHTS FUNBOX", {-1510.5f, 42, 170.5f}, 3, 0, 5, false},
    {"EIGHT CARS, ONE DEX", {-1258, 5, 590}, 8, 0, 19, false},
};
static const Jump JUMPS_MEL[] = {
    {"GARDEN PARTY", {48, 5, 552.5f}, 8, PI, 13, false},        {"THE LONG LUNCH", {-393.5f, 3, 499}, 8, PI / 2, 13, false},
    {"PROMENADE DECK", {-294, 3, 443.5f}, 8, 0, 13, false},     {"FLORAL CLOCK-OFF", {128, 4, 616.5f}, 8, PI, 13, false},
    {"KINGS DOMAIN HOP", {181.5f, 3, 660}, 8, PI / 2, 13, false}, {"DOWN UNDERPASS", {116.5f, 6, 757}, 8, PI / 2, 13, false},
    {"ST KILDA OR BUST", {51.5f, 8, 763}, 8, -PI / 2, 13, false}, {"BIRRARUNG BIG AIR", {133, 7, 405.5f}, 8, PI, 13, false},
};
static const Both<Jump> JUMPS(JUMPS_NY, JUMPS_MEL);
static_assert(sizeof JUMPS_NY / sizeof *JUMPS_NY <= 32 && sizeof JUMPS_MEL / sizeof *JUMPS_MEL <= 32, "saves and messages keep them as a bit each");

// What can be found in this city. Each thing has a number that is never given to another one, and saves, players and messages know it by that number only: things
// may come and go without moving the others. Those of the city have their place in the tables above; what somebody adds starts at OWN.
struct Reel {
  vec3 p;
  int id;
};
struct Finds {
  static const int OWN = Level::OWN;
  std::vector<Pick> pick;
  std::vector<Reel> tape;
  std::vector<Jump> jump, leap;  // of the city; of the level. The second ones are counted by themselves
  int at = -1;  // the version of the level that these lists were made from
  // Things of a level come and go while somebody builds; what has been taken stays away as long as it would have.
  void follow() {
    if (at == gLevel.version) return;
    const std::vector<Pick> was = pick;
    fill();
    for (Pick &q : pick)
      for (const Pick &o : was)
        if (o.id == q.id) q.back = o.back;
  }
  void fill() {
    at = gLevel.version;
    pick.assign(PICKS.begin(), PICKS.end());
    jump.assign(JUMPS.begin(), JUMPS.end());
    leap.clear();
    tape.clear();
    for (const vec3 &p : TAPES) tape.push_back({p, (int)tape.size()});
    for (size_t i = 0; i < pick.size(); i++) pick[i].id = (int)i;
    for (size_t i = 0; i < jump.size(); i++) jump[i].id = (int)i;
    for (const Edit &e : gLevel.list) {
      if (e.kind == ED_HIDE_PICK) pick.erase(std::remove_if(pick.begin(), pick.end(), [&](const Pick &q) { return q.id == e.what; }), pick.end());
      if (e.kind == ED_HIDE_TAPE) tape.erase(std::remove_if(tape.begin(), tape.end(), [&](const Reel &q) { return q.id == e.what; }), tape.end());
      if (e.kind == ED_PICK) pick.push_back({e.what, e.p, e.price, e.id, 0, (float)e.back, e.sum});
      if (e.kind == ED_TAPE) tape.push_back({e.p, e.id});
      if (e.kind == ED_JUMP) {
        static std::unordered_set<std::string> names;  // they stay where they are, as those of the city do
        const vec3 end = e.p + yawDir(e.yaw) * e.size.x + vec3{0, e.size.y, 0};
        leap.push_back({names.insert(e.text).first->c_str(), e.p, clampf(e.size.x * .6f, 3, 12), e.yaw, e.size.x * .9f,
                        waterY(end.x, end.z) > end.y - 1, e.id});
      }
    }
  }
  int jumps() const { return (int)(jump.size() + leap.size()); }
  const Jump &jumpAt(int i) const { return i < (int)jump.size() ? jump[(size_t)i] : leap[(size_t)i - jump.size()]; }  // those of the city come first
  int tapes(bool own) const {  // how many there are: of what somebody has added, or else of the city's
    return (int)std::count_if(tape.begin(), tape.end(), [&](const Reel &q) { return (q.id >= OWN) == own; });
  }
  Pick *pickOf(int id) {
    for (Pick &q : pick)
      if (q.id == id) return &q;
    return nullptr;
  }
};
static Finds finds;
// Numbers of things that somebody has found, in order.
struct Found {
  std::vector<int> id;
  bool has(int i) const { return std::binary_search(id.begin(), id.end(), i); }
  void add(int i) {
    const auto at = std::lower_bound(id.begin(), id.end(), i);
    if (at == id.end() || *at != i) id.insert(at, i);
  }
  uint64_t bits() const {  // those of the city
    uint64_t k = 0;
    for (int i : id)
      if (i < 64) k |= 1ull << i;
    return k;
  }
  void add(uint64_t bits, int n) {
    for (int i = 0; i < n; i++)
      if (bits >> i & 1) add(i);
  }
};

// What the places know about one player. The tapes and jumps he has found are his own: he brings them along and takes them home.
struct Visitor {
  // the dip to black that hides what must not be seen. Only his own screen goes dark
  float dipT = -1;
  std::function<void()> dipDo;  // done in his turn when it is darkest
  const void *dipBy = nullptr;  // the job whose next step that is
  Found tape, jump;
  uint32_t beaten = 0;  // the skate spots he has cleared, a bit for each
  // the spray shop at work
  int spray = -1;
  float sprayT = 0;
  uint32_t sprayed = 0;
  int hues = 0;
  long spent = 0, earned = 0;
  // the jump he is in the middle of
  int fly = -1, flyOf = -1;  // flyOf: the version of the level that it was found in
  float airT = 0, landT = -1;
  vec3 from, camAt;
  bool camOn = false;
  float flyD = 0, flyTop = 0;
  long fly0 = 0;
  bool wasUp = false;
  int flyVeh = -1;
  // Where he has flown while there is a level: the editor offers the last one that was worth it, see Places::note.
  struct Flight {
    vec3 p;
    float yaw = 0, far = 0, up = 0, t = 0;  // far, up: from there to where he came down
  } now, last;                              // t: seconds, 0: none
  // breaking things for money
  float rageT = 0;
  int rage = 0;
  long rageSum = 0;

  // How many he has of those that are there to be found. own: of what somebody has added, or else of the city's
  int tapes(bool own = false) const {
    return (int)std::count_if(finds.tape.begin(), finds.tape.end(), [&](const Reel &q) { return (q.id >= Finds::OWN) == own && tape.has(q.id); });
  }
  int jumps(bool own = false) const {
    const std::vector<Jump> &of = own ? finds.leap : finds.jump;
    return (int)std::count_if(of.begin(), of.end(), [&](const Jump &q) { return jump.has(q.id); });
  }
  std::vector<int> ofLevel() const {  // the numbers of all that he has found of the level, in order
    std::vector<int> o;
    for (const Found *f : {&tape, &jump})
      for (int i : f->id)
        if (i >= Finds::OWN) o.push_back(i);
    std::sort(o.begin(), o.end());
    return o;
  }
  void found(int id) {  // one of the level
    const Edit *e = gLevel.find(id);
    (e && e->kind == ED_JUMP ? jump : tape).add(id);
  }
  void found(uint64_t t, uint64_t j) {  // these as well
    tape.add(t, TAPES.n());
    jump.add(j, JUMPS.n());
  }
};
struct Places {
  static const int COINS = 60;
  // for everybody: what somebody has taken is gone for the others too, see Pick::back
  struct Coin {
    vec3 p, v;
    long amt;
    float t;
    int slot;  // 0 .. COINS-1, a different one for each
  };
  std::vector<Coin> coins;
  bool showAll = false;      // while somebody builds: also what has been taken or found
  float shut[SPRAY_N] = {};  // the shutter of each spray shop, 1: closed
  Rng r{1977};
  uint32_t freebie = 0;  // whose next paint is paid for, a bit for each seat
  Visitor visitor[SEATS];
  Visitor &my() { return visitor[gSeat->no()]; }  // of the player whose turn it is
  const Visitor &my() const { return visitor[gSeat->no()]; }

  static void solid(vec3 c, vec3 h, float yaw, bool ramp = false) {
    W.add(ramp ? makeSolid(SOL_WEDGE, c, h, yaw, c.y - 1.5f, c.y, c.y + h.y, SF_WOOD)
               : makeSolid(SOL_BOX, c, h, yaw, c.y - h.y, c.y + h.y, c.y + h.y, SF_CONCRETE));
  }

  void init() {
    finds.fill();
    for (auto &s : SPRAY) {
      quat q = qaxis({0, 1, 0}, -s.yaw);
      auto wall = [&](vec3 c, vec3 h) { solid(s.p + qrot(q, c), h, s.yaw); };
      wall({0, 1.7f, -2.75f}, {4.4f, 1.7f, .12f});
      wall({0, 1.7f, 2.75f}, {4.4f, 1.7f, .12f});
      wall({-4.4f, 1.7f, 0}, {.12f, 1.7f, 2.87f});
      wall({0, 3.5f, 0}, {4.6f, .10f, 3});
    }
    for (auto &s : STALL) solid(s.p + vec3{0, .45f, 0}, {1.5f, .45f, .4f}, s.yaw - PI / 2);
    if (!melbourne()) solid(WANTED.p + vec3{0, 1.1f, 0}, {.08f, 1.1f, .9f}, WANTED.yaw);
    for (auto &q : RAMPS) solid(q.p, RAMP_SIZE, q.yaw, true);
  }
  // ---- money, and what it says about it ----
  void pay(long d, const char *why = nullptr) {
    gSeat->hero.earn(d);
    my().earned += d;
    gEvents.push(EV_CASH, gSeat->hero.p, (float)d, -1, gSeat->driver());
    snd.play(SX_CASH, .7f);
    if (why) gSeat->dash.say("$" + commas(d), why, 0x7af08a, 2.4f);
  }
  bool spend(long d) {
    if (gSeat->hero.cash < d) {
      gSeat->dash.hint(fmt("That is $%s. You have $%s.", commas(d).c_str(), commas(gSeat->hero.cash).c_str()), 2.5f);
      snd.play(SX_CLICK, .6f, 0, .7f);
      return false;
    }
    gSeat->hero.spend(d);
    my().spent += d;
    snd.play(SX_CASH, .6f);
    return true;
  }
  // For the player whose turn it is. While one of his own is still running, until there is light again, another one is not accepted.
  void dip(std::function<void()> f, const void *by = nullptr) {
    Visitor &m = my();
    if (m.dipT < 0) {
      m.dipT = 0;
      m.dipDo = std::move(f);
      m.dipBy = by;
    }
  }
  void dipStep(float dt) {
    Visitor &m = my();
    if (m.dipT < 0) return;
    float a = m.dipT;
    m.dipT += dt;
    if (a < .45f && m.dipT >= .45f && m.dipDo) {
      auto f = std::move(m.dipDo);
      m.dipDo = nullptr;
      f();
    }
    if (m.dipT > 1.1f) m.dipT = -1;
  }
  // A job is over: whatever it had still to do in the dark is not done any more. There will be light again all the same.
  void dipOff(const void *by) {
    for (Visitor &v : visitor)
      if (v.dipBy == by) v.dipDo = nullptr;
  }
  // He leaves the city or his job while it gets dark around him. What was to happen then is a step of the job he is in: one of `others` in that job takes it
  // over, or it would never go on. Without any others it is done at once.
  void dipLeft(uint32_t others) {
    auto f = std::move(my().dipDo);
    my().dipDo = nullptr;
    if (!f) return;
    Seat *now = gSeat;
    for (Seat &s : seats()) {
      if (&s == gSeat || !(others >> s.no() & 1)) continue;
      Visitor &v = visitor[s.no()];
      now = &s;
      if (v.dipDo) continue;  // he has something of his own to do in the dark
      v.dipT = 0;
      v.dipDo = std::move(f);
      v.dipBy = my().dipBy;
      return;
    }
    const Turn turn(*now);
    f();
  }
  float dark() const {
    const float d = my().dipT;
    return d < 0 ? 0 : d < .5f ? smooth(0, .4f, d) : 1 - smooth(.55f, 1.05f, d);
  }
  bool busy() const { return my().spray >= 0 || (my().dipT >= 0 && my().dipT < .6f); }  // he does not drive just now

  static void mend(Vehicle &c) {
    c.health = 1;
    c.burn = c.fireT = c.crushT = 0;
    c.broken = c.loose = 0;
    c.dent = -1;
    c.soft = false;
    c.hitT = 9;
    c.lights &= ~VL_FIRE;
    memset(c.d, 0, sizeof c.d);
    memset(c.dv, 0, sizeof c.dv);
    memset(c.set, 0, sizeof c.set);
    memset(c.toe, 0, sizeof c.toe);
  }
  // Whether c has just been painted: by whoever drives it now, or by somebody who still stands there.
  bool paintedHere(const Vehicle &c, const Booth &s) const {
    if (my().sprayed == c.gen) return true;
    for (const Seat &o : seats())
      if (visitor[o.no()].sprayed == c.gen && len(flat(s.p - o.hero.p)) < 9) return true;
    return false;
  }
  void sprayStep(float dt) {
    Visitor &m = my();
    static const struct {
      const char *n;
      unsigned c;
    } hue[] = {{"SALMON REGRET", 0xf08a80}, {"MUSTARD ALIBI", 0xd8a21a},    {"MINT CONDITION", 0x7ad8b0}, {"PLAUSIBLE BLUE", 0x3a6ad0},
               {"GETAWAY GRAY", 0x8a9096},  {"PURPLE TESTIMONY", 0x7a4ab8}, {"HEARING ORANGE", 0xe8641a}, {"BACHELOR BEIGE", 0xc8b48a},
               {"ROOT BEER", 0x5a2e1c},     {"LAWYER GREEN", 0x1f6a48}};
    if (m.spray < 0) {
      for (int i = 0; i < SPRAY_N; i++) {
        const Booth &s = SPRAY[i];
        if (len2(flat(s.p - gSeat->hero.p)) > 900) continue;
        vec3 l = qrot(qaxis({0, 1, 0}, s.yaw), gSeat->hero.p - s.p);
        if (len(flat(s.p - gSeat->hero.p)) > 9) m.sprayed = 0;
        if (gSeat->hero.veh < 0) {
          if (fabsf(l.x) < 5.5f && fabsf(l.z) < 3) gSeat->dash.hint("Bring a car in. New color, new plates, no questions: $150", .2f);
          continue;
        }
        Vehicle &c = cars.v[gSeat->hero.veh];
        bool in = l.x < 2.6f && l.x > -4.2f && fabsf(l.z) < 2.3f && fabsf(l.y) < 2;
        if (!in || paintedHere(c, s) || c.s().cls == VC_BICYCLE || c.wrecked) {
          if (in && c.s().cls == VC_BICYCLE) gSeat->dash.hint("\"We don't do bicycles. Buy it some stickers.\"", .2f);
          continue;
        }
        if (len(c.v) > 1.2f) {
          c.v *= .985f;
          continue;
        }
        if (c.s().half.x > 3) {
          gSeat->dash.hint("\"That does not fit in here, pal. Something smaller.\"", .2f);
          continue;
        }
        bool taken = false;
        for (const Visitor &v : visitor) taken |= v.spray == i;
        if (taken) {
          gSeat->dash.hint("Somebody is in there. Wait your turn.", .2f);
          continue;
        }
        if (!(freebie >> gSeat->no() & 1)) {
          const long price = std::min(150L, gSeat->hero.cash);
          if (price < 150)
            gSeat->dash.talk("NO QUESTIONS", price > 0 ? "A hundred and fifty. You have that much? Fine. I'll take that much." : "No money? No questions.");
          spend(price);
        }
        m.spray = i;
        m.sprayT = 0;
        snd.play(SX_SHUTTER, .6f);
      }
      return;
    }
    Vehicle &c = cars.v[std::max(0, gSeat->hero.veh)];
    const Booth &s = SPRAY[m.spray];
    vec3 f = yawDir(s.yaw);
    float t0 = m.sprayT;
    m.sprayT += dt;
    if (gSeat->hero.veh >= 0) c.v *= .9f;
    if (t0 < .8f && m.sprayT >= .8f) {
      snd.play(SX_SPRAY, .55f);
      snd.play(SX_BLOWER, .30f);
    }
    if (t0 < 2.55f && m.sprayT >= 2.55f) snd.play(SX_SHUTTER, .55f, 0, 1.12f);
    if (m.sprayT > .8f && m.sprayT < 2.6f && fmodf(m.sprayT, .24f) < dt) {
      fx.burst(s.p + f * 4.7f + vec3{0, r.r(.1f, .5f), r.r(-1.8f, 1.8f)}, f * .8f, 2, .6f, rgb(hue[(m.hues + 1) % 10].c) * .8f, .30f, .5f, Fx::VAPOUR, -.2f,
               1.6f);
    }
    if (t0 < 1.5f && m.sprayT >= 1.5f && gSeat->hero.veh >= 0) {
      m.hues = (m.hues + 1) % 10;
      if (freebie >> gSeat->no() & 1) m.hues = 0;
      mend(c);
      c.col = rgb(hue[m.hues].c);
      c.p = s.p + f * -.2f;
      c.p.y = W.ground(c.p.x, c.p.z, c.p.y + .5f).y;
      c.q = qaxis({0, 1, 0}, -s.yaw);
      c.v = c.w = {0, 0, 0};
      c.stolen = false;
      police.forgive();
      gSeat->viewer.turn(s.yaw);
    }
    if (m.sprayT > 3.1f) {
      gSeat->dash.say(hue[m.hues].n, "New paint. New plates. Nobody saw anything.", hue[m.hues].c, 3);
      snd.play(SX_BELL, .5f);
      m.sprayed = c.gen;
      m.spray = -1;
      freebie &= ~(1u << gSeat->no());
    }
  }
  float shutter() const { return my().spray < 0 ? 0 : smooth(0, .7f, my().sprayT) - smooth(2.6f, 3.1f, my().sprayT); }

  // ---- everything that is walked into ----
  void take(int kind, long sum = 0) {
    switch (kind) {
      case PU_CASH:
        pay(sum, "Somebody left it here");
        break;
      case PU_FOOD:
        gSeat->hero.heal(.4f);
        snd.play(SX_CATCH, .6f, 0, 1.3f);
        break;
      case PU_ARMOR:
        gSeat->hero.wearArmor();
        snd.play(SX_RELOAD, .6f, 0, .8f);
        break;
      case PU_BRIBE:
        police.forgiveStar();
        snd.play(SX_STAR, .7f, 0, .8f);
        gSeat->dash.say("LOOK, SQUIRREL!", "One star forgets you", 0xffd84a, 2);
        break;
      default:
        break;
    }
    int w = kind == PU_BAT ? WP_BAT : kind == PU_PISTOL ? WP_PISTOL : kind == PU_SMG ? WP_SMG : 0;
    if (w) {
      gSeat->hero.arm(w, w == WP_BAT ? 1 : w == WP_PISTOL ? 34 : 90);
      snd.play(SX_RELOAD, .7f);
    }
  }
  static const char *label(int kind) {
    static const char *n[] = {"Tape", "Hot dog", "Vest", "Bat", "Pistol", "Submachine gun", "Bribe", "Cash"};
    return n[kind];
  }
  bool full(int kind) const { return kind == PU_FOOD ? gSeat->hero.hp > .99f : kind == PU_ARMOR ? gSeat->hero.armor > .99f
      : kind == PU_BRIBE ? gSeat->hero.heat <= 0 : false; }
  void step(float dt) {
    finds.follow();
    each([&] { dipStep(dt); });
    each([&] { sprayStep(dt); });
    for (float &q : shut) q = 0;
    each([&] {
      if (my().spray >= 0) shut[my().spray] = shutter();
    });
    for (Pick &q : finds.pick) q.back = std::max(0.f, q.back - dt);
    each([&] { find(); });
    coinStep(dt);
    each([&] {
      visit();
      breakage(dt);
      flying(dt);
    });
  }
  template <class F>
  static void each(F &&f) {  // everybody in turn
    for (Seat &s : seats()) {
      const Turn turn(s);
      f();
    }
  }
  static bool up() { return !gSeat->hero.dead && !gSeat->hero.busted && gSeat->hero.mode != PM_RAGDOLL; }
  static float reach() { return gSeat->hero.riding() ? 2.6f : 1.5f; }
  // What lies about, and the tapes.
  void find() {
    const bool up = Places::up();
    const float reach = Places::reach();
    const Pick *buy = nullptr;
    for (const Pick &q : finds.pick)
      if (q.price && near2(onLand(q.p), gSeat->hero.p, reach, 2.4f) && (!buy || len2(q.p - gSeat->hero.p) < len2(buy->p - gSeat->hero.p)))
        buy = &q;  // of the goods on a table only the nearest is offered
    for (Pick &q : finds.pick) {
      if (q.back > 0 || len2(flat(q.p - gSeat->hero.p)) > 60 * 60) continue;
      if (q.kind != PU_BRIBE || gSeat->hero.heat > 0) gSeat->dash.blip(q.p, PICK_COL[q.kind], q.kind >= PU_BAT && q.kind <= PU_SMG ? BI_GUN : BI_DOT);
      if (!up || !near2(onLand(q.p), gSeat->hero.p, reach, 2.4f)) continue;
      if (q.price) {
        if (&q == buy && (gSeat->dash.tipT <= 0 || gSeat->dash.tip.compare(0, 7, "That is")))
          gSeat->dash.hint(full(q.kind) ? std::string(label(q.kind)) + (q.kind == PU_FOOD ? ": you are not hungry" : ": you are wearing one")
                                  : fmt("E: %s, $%ld", label(q.kind), q.price),
                     .2f);
        if (&q == buy && gSeat->keys.act && !full(q.kind) && spend(q.price)) {
          gSeat->keys.act = false;
          take(q.kind, q.sum);
          q.back = q.away > 0 ? q.away : 4;
        }
      } else if (!full(q.kind)) {
        take(q.kind, q.sum);
        q.back = q.away > 0 ? q.away : q.kind == PU_BRIBE ? 180 : 120;
      }
    }
    for (const Reel &q : finds.tape)
      if (!my().tape.has(q.id) && len2(flat(q.p - gSeat->hero.p)) < 45 * 45) {
        vec3 p = onLand(q.p);
        const bool own = q.id >= Finds::OWN;
        if (fabsf(p.y - gSeat->hero.p.y) < 25) gSeat->dash.blip(p, own ? OWN_TAPE_COL : PICK_COL[PU_TAPE], BI_DOT);
        if (up && near2(p, gSeat->hero.p, reach + .2f, 2.6f)) {
          my().tape.add(q.id);
          if (own) {  // those of a level count by themselves
            const int n = my().tapes(true), all = finds.tapes(true);
            pay(100);
            snd.play(SX_TAPE, .7f, 0, 1.3f);
            gSeat->dash.say(fmt("%d OF %d", n, all), n == all ? "That is every tape of " + gLevel.name + "." : "A tape of " + gLevel.name, OWN_TAPE_COL, 3);
            if (n == all) pay(1000, "Every tape of this level");
            continue;
          }
          const int n = my().tapes(), all = finds.tapes(false);
          pay(50 + 5 * n);
          snd.play(SX_TAPE, .7f, 0, 1.3f);
          gSeat->dash.say(fmt("TAPE %d OF %d", n, all),
                    n == all ? "That is the whole video. Mina is crying. In a good way."
                    : n == 1   ? "Somebody lost the summer's skate video. All sixty reels of it."
                                    : "",
                    0xff5fa2, 3);
          if (n % 10 == 0) {
            pay(1000 * (n / 10), "Ten more tapes back");
            if (n == all) pay(20000, "The world premiere");
          }
        }
      }
  }
  void coinStep(float dt) {
    for (size_t i = 0; i < coins.size();) {
      Coin &c = coins[i];
      c.t += dt;
      c.v.y -= 9.8f * dt;
      c.p += c.v * dt;
      float g = W.ground(c.p.x, c.p.z, c.p.y + .4f).y + .12f;
      if (c.p.y < g) {
        c.p.y = g;
        c.v = {c.v.x * .4f, c.v.y < -1.5f ? -c.v.y * .35f : 0, c.v.z * .4f};
      }
      bool got = false;
      each([&] {
        if (got || !up() || c.t <= .35f || !near2(c.p, gSeat->hero.p, reach() + .3f, 2)) return;
        got = true;
        gSeat->hero.earn(c.amt);
        my().earned += c.amt;
        snd.play(SX_CASH, .35f, 0, 1.4f);
      });
      if (got || c.t > 45) {
        coins[i] = coins.back();
        coins.pop_back();
      } else
        i++;
    }
  }
  // Places he may go to.
  void visit() {
    const bool up = Places::up();
    for (int i = 0; i < SPRAY_N; i++) gSeat->dash.blip(SPRAY[i].p, 0x4aa8ff, BI_SPRAY, false, SPRAY[i].name);
    for (auto &s : STALL) gSeat->dash.blip(s.p, 0xffa24a, BI_GUN, false, s.name);
    const Booth &home = safeHouse();
    gSeat->dash.blip(home.p, 0x5fe07a, BI_FRIEND, false, home.name);
    if (len2(flat(home.p - gSeat->hero.p)) < 90 * 90) {
      vec3 p = onLand(home.p);
      beacons.who = 1u << gSeat->no();
      beacons.add(p, .7f, 0x5fe07a, false);
      beacons.who = ~0u;
      if (up && gSeat->hero.veh < 0 && near2(p, gSeat->hero.p, 1.5f)) {
        if (gSeat->hero.heat > 0)
          gSeat->dash.hint("Not with the police behind you. Your landlady has rules.", .2f);
        else {
          const bool alone = !gOnline && playing() == 1;
          if (alone) gSeat->dash.hint("E: go upstairs, sleep six hours", .2f);  // the clock is everybody's
          if (gSeat->keys.act && alone) {
            gSeat->keys.act = false;
            dip([] {
              gEnv.hour = fmodf(gEnv.hour + 6, 24.f);
              gSeat->hero.healAll();
              gSeat->dash.say(fmt("%d:%02d", (int)gEnv.hour % 12 ? (int)gEnv.hour % 12 : 12, (int)(fmodf(gEnv.hour,
                  1) * 60)) + (gEnv.hour < 12 ? " AM" : " PM"),
                        "You slept. The city did not.", 0x5fe07a, 3);
            });
          }
        }
      }
    }
    if (up && gSeat->hero.veh < 0 && (gSeat->hero.hp < .99f || len(flat(gSeat->hero.v)) < 1)) {
      int near_ = -1;
      for (auto &tl : W.tile)
        if (tl->state == Tile::LIVE && tl->dist(gSeat->hero.p) < 3)
          for (int i = 0; i < tl->nprop; i++) {
            const Prop &q = W.props[tl->prop0 + i];
            if ((q.kind == PR_HOTDOG || q.kind == PR_CART) && !q.broken && near2(q.p, gSeat->hero.p, 2.3f, 1.5f)) near_ = i;
          }
      if (near_ >= 0) {
        gSeat->dash.hint(full(PU_FOOD) ? "Hot dog: you are not hungry" : "E: hot dog, $3. Breakfast, lunch, first aid.", .2f);
        if (gSeat->keys.act && !full(PU_FOOD) && spend(3)) {
          gSeat->keys.act = false;
          take(PU_FOOD);
        }
      }
    }
  }
  // Who has done this: whoever is known to have, or else the nearest player within ten metres. Coins must not fall out once for each.
  static const Seat *culprit(const Event &e) {
    if (isPlayer(e.by)) return &seatOf(e.by);
    const Seat *b = nullptr;
    for (const Seat &s : seats())
      if (len2(flat(e.p - s.hero.p)) < (b ? len2(flat(e.p - b->hero.p)) : 100)) b = &s;
    return b;
  }
  int freeSlot() const {  // for one more coin
    bool used[COINS] = {};
    for (const Coin &c : coins) used[c.slot] = true;
    return int(std::find(used, used + COINS, false) - used);
  }
  // Parking meters and pay phones are full of quarters. Breaking a lot in a short time is an art form.
  void breakage(float dt) {
    Visitor &m = my();
    m.rageT = std::max(0.f, m.rageT - dt);
    if (m.rageT <= 0 && m.rage) {
      if (m.rageSum >= 400) {
        long d = m.rageSum / 2;
        pay(d, fmt("Property damage, %d pieces", m.rage).c_str());
      }
      m.rage = 0;
      m.rageSum = 0;
    }
    for (auto &e : gEvents.last) {
      if (e.type == EV_PROP && e.who >= 0 && e.who < (int)W.props.size()) {
        const Prop &q = W.props[e.who];
        int k = q.kind;
        if (culprit(e) != gSeat) continue;
        int n = k == PR_METER                                                        ? 3
                : k == PR_PHONE                                                      ? 4
                : k == PR_NEWSBOX || k == PR_NEWS2 || k == PR_NEWS3 || k == PR_NEWS4 ? 1
                : k == PR_TOLLARM                                                    ? 2
                : k == PR_HOTDOG || k == PR_CART                                     ? 3
                                                                                     : 0;
        for (int i = 0; i < n && coins.size() < COINS; i++)
          coins.push_back({q.p + vec3{0, .9f, 0}, vec3{r.r(-1.6f, 1.6f), r.r(2, 4), r.r(-1.6f, 1.6f)}, (long)r.i(6) + (k == PR_PHONE ? 4 : 2), 0, freeSlot()});
        m.rage++;
        m.rageSum += 15 + 5 * std::min(m.rage, 20);
        m.rageT = 6;
      } else if (e.type == EV_WRECKED && e.by == gSeat->driver()) {
        m.rage++;
        m.rageSum += 200;
        m.rageT = 8;
      }
    }
  }
  // ---- the unique jumps ----
  static bool airborne() {
    if (gSeat->hero.mode == PM_BOARD) return gSeat->sk8->st == SK_AIR;
    if (!gSeat->hero.riding() || gSeat->hero.veh < 0) return false;
    const Vehicle &c = cars.v[gSeat->hero.veh];
    for (int w = 0; w < 4; w++)
      if (c.contact[w]) return false;
    return gSeat->hero.p.y > W.ground(gSeat->hero.p.x, gSeat->hero.p.z, gSeat->hero.p.y + .5f).y + .25f;
  }
  // Remembers his last real flight from which he came down well, for whoever builds. Hops and the bouncing afterwards are none.
  void note(bool up, float dt) {
    Visitor &m = my();
    if (up && m.now.t <= 0) m.now.p = gSeat->hero.p, m.now.far = len(flat(gSeat->hero.v));
    if (up) return void(m.now.t += dt);
    if (m.now.t <= 0) return;
    Visitor::Flight q = m.now;
    m.now = Visitor::Flight();
    const vec3 d = gSeat->hero.p - q.p;
    const bool rides = gSeat->hero.riding() && gSeat->hero.veh >= 0 && cars.v[gSeat->hero.veh].up().y > .3f;
    const bool well = !gSeat->hero.dead && (gSeat->hero.mode == PM_BOARD ? gSeat->sk8->st != SK_BAIL : rides);
    if (!well || q.far <= 4.5f || q.t < .4f || q.t > 20 || len(flat(d)) < 4) return;
    q.yaw = atan2f(d.z, d.x);
    q.far = len(flat(d)), q.up = d.y;
    m.last = q;
  }
  void flying(float dt) {
    Visitor &m = my();
    bool a = airborne();
    if (gLevel.on) note(a, dt);
    if (m.fly >= (int)finds.jump.size() && m.flyOf != finds.at) m.fly = -1, m.landT = -1, m.camOn = false;  // somebody has changed it meanwhile
    if (a && !m.wasUp && m.landT < 0) {
      m.from = gSeat->hero.p;
      m.airT = m.flyTop = 0;
      m.fly = -1;
      m.flyVeh = gSeat->hero.veh;
      m.fly0 = gPast.count;
      vec3 h = flat(gSeat->hero.v);
      if (len(h) > 4.5f)
        for (int i = 0; i < (int)finds.jump.size(); i++)
          if (const Jump &j = finds.jump[i]; near2(j.p, gSeat->hero.p, j.r, 6) && dot(norm(h), yawDir(j.yaw)) > .72f) m.fly = i;
      if (len(h) > 4.5f && !finds.leap.empty() && (m.fly < 0 || m.jump.has(finds.jump[m.fly].id))) {  // where the city has one too, that one goes first
        float best = 1e9f;
        for (const Jump &j : finds.leap)
          if (const float D = len(j.p - gSeat->hero.p) + (m.jump.has(j.id) ? 100 : 0);
              D < best && near2(j.p, gSeat->hero.p, j.r, 6) && dot(norm(h), yawDir(j.yaw)) > .72f)
            best = D, m.fly = (int)(finds.jump.size() + (size_t)(&j - &finds.leap[0])), m.flyOf = finds.at;
      }
    }
    m.wasUp = a;
    if (a) {
      m.airT += dt;
      float g = W.ground(gSeat->hero.p.x, gSeat->hero.p.z, gSeat->hero.p.y).y;
      m.flyTop = std::max(m.flyTop, gSeat->hero.p.y - g);
    }
    if (m.landT >= 0) {
      m.landT += dt;
      bool ok = !gSeat->hero.dead && (finds.jumpAt(m.fly).wet          ? true
                               : gSeat->hero.mode == PM_BOARD ? gSeat->sk8->st != SK_BAIL
                                                       : gSeat->hero.riding() && !cars.v[gSeat->hero.veh].wrecked && cars.v[gSeat->hero.veh].up().y > .3f);
      if (!ok) {
        m.landT = -1;
        m.camOn = false;
        gSeat->dash.say("SO CLOSE", std::string(finds.jumpAt(m.fly).name) + ": land it on your wheels", 0xff8a4a, 2.5f);
        m.fly = -1;
        return;
      }
      if (m.landT > .7f) {
        m.landT = -1;
        m.camOn = false;
        land();
        m.fly = -1;
      }
      return;
    }
    if (m.fly < 0) return;
    const Jump &j = finds.jumpAt(m.fly);
    if (a) {
      if (m.airT > .28f && !m.camOn) {
        m.camOn = true;
        vec3 d = yawDir(j.yaw), sd{-d.z, 0, d.x};
        float best = -1;
        for (float q : {1.f, -1.f})
          for (float up_ : {2.5f, 7.f}) {
            vec3 e = m.from + d * (j.d * .7f + 6) + sd * (q * 13) + vec3{0, up_, 0}, o = m.from + d * (j.d * .4f) + vec3{0, 2, 0}, w = e - o;
            float L = len(w), t = W.ray(o, w / L, L);
            if (t > best) {
              best = t;
              m.camAt = o + w * ((std::max(1.f, t - .5f)) / L);
            }
          }
        float g = W.ground(m.camAt.x, m.camAt.z, m.camAt.y + 2).y;
        m.camAt.y = std::max(m.camAt.y, g + 1);
      }
      return;
    }
    m.flyD = len(flat(gSeat->hero.p - m.from));
    if (m.flyD > j.d * .9f || (j.wet && gSeat->hero.mode != PM_BOARD && waterY(gSeat->hero.p.x, gSeat->hero.p.z) > gSeat->hero.p.y - 3))
      m.landT = 0;
    else {
      if (m.airT > .5f && m.flyD > j.d * .4f) gSeat->dash.say(fmt("%.0f FT", m.flyD * 3.28f), fmt("%s wants %.0f", j.name, j.d * 3.28f), 0xff8a4a, 2);
      m.fly = -1;
      m.camOn = false;
    }
  }
  void land() {
    Visitor &m = my();
    const Jump &j = finds.jumpAt(m.fly);
    gSeat->sk8->last = TrickRec();
    gSeat->sk8->last.valid = true;
    gSeat->sk8->last.t0 = std::max(gPast.oldest, m.fly0 - 90);
    gSeat->sk8->last.t1 = gPast.count - 40;
    gSeat->sk8->last.title = j.name;
    gSeat->sk8->last.pts = (long)(m.flyD * 40);
    gSeat->sk8->last.ev = {{m.fly0, 0}, {gPast.count - 84, 3}};
    if (j.id >= Finds::OWN && !m.jump.has(j.id)) {
      m.jump.add(j.id);
      const int n = m.jumps(true), all = (int)finds.leap.size();
      gSeat->hero.earn(250);
      m.earned += 250;
      snd.play(SX_CASH, .7f);
      snd.play(SX_CHEER, .8f);
      gSeat->dash.say(fmt("%s  %d/%d", j.name, n, all), fmt("%.0f ft, %.1f s in the air. $250.", m.flyD * 3.28f, m.airT), 0xffd84a, 4.5f);
      if (n == all) pay(1000, "Every jump of this level");
    } else if (!m.jump.has(j.id)) {
      m.jump.add(j.id);
      const int n = m.jumps(), all = (int)finds.jump.size();
      long d = 500 + 100 * n;
      gSeat->hero.earn(d);
      m.earned += d;
      snd.play(SX_CASH, .7f);
      snd.play(SX_CHEER, .8f);
      gSeat->dash.say(fmt("%s  %d/%d", j.name, n, all), fmt("%.0f ft, %.1f s in the air. $%s.%s", m.flyD * 3.28f, m.airT,
          commas(d).c_str(), gOnline ? "" : " Z: watch it again"),
                0xffd84a, 4.5f);
      if (n == all) pay(15000, melbourne() ? "Every jump in town" : "Every jump in two states");
    } else
      gSeat->dash.say(j.name, fmt("%.0f ft, %.1f s", m.flyD * 3.28f, m.airT), 0xffd84a, 2);
  }

};
static Places places;
