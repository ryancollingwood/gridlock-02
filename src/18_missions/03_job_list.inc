struct Def {
  const char *name;
  int who;
  vec3 at;
  float yaw;
  int need[3];
  long pay;
  bool phone;
  const char *call;
};
// ---- the jobs: who gives them, where he stands, what must be done before ----
static const Def DEF[] = {
    {"BLOCK PARTY", C_MINA, {-38, 1, 8.4f}, -PI / 2, {-1, -1, -1}, 100, true, nullptr},
    {"MURRAY'S BIG YELLOW HEART",
     C_MURRAY,
     {-77.2f, 1, 20},
     PI,
     {0, -1, -1},
     400,
     false,
     "Dex, a cabbie named Murray is crying on Tenth Avenue. It is scaring the pigeons. Go see what he wants."},
    {"TENDER LOVING CHROME",
     C_LORRAINE,
     {-78.1f, 1, -27.7f},
     0,
     {1, -1, -1},
     2500,
     true,
     "This is a friend of Murray's. Do not talk. There is a pay phone on Tenth by 48th Street. Be next to it, hon."},
    {"ZOOM ZOOM",
     C_MO,
     {253.5f, 1, 200},
     0,
     {1, -1, -1},
     700,
     false,
     "Yo, Dex? Mo, Zoom Zoom Couriers. Six guys called in sick, and I have four guys. Eighth Avenue and 44th. Bring legs."},
    {"NO PARKING ANY TIME",
     C_MO,
     {429.5f, 1, 126},
     0,
     {3, -1, -1},
     2000,
     false,
     "It's Mo. The Boot Boys clamped my bikes. My BICYCLES, Dex. Meet me in Times Square. We settle this on the road."},
    {"THUNDER AVENUE 3",
     C_VIC,
     {-280.5f, 1, 953.4f},
     0,
     {2, -1, -1},
     3000,
     false,
     "Dex? Vic Lazlo. Director. I saw you drive and I wept. 34th and Eleventh. Bring insurance, or do not mention insurance."},
    {"BUMPER CROP",
     C_LORRAINE,
     {-1646, 41, 161},
     PI,
     {2, -1, -1},
     4000,
     false,
     "Lorraine again, hon. That parking man, Lott, moved in next to my mother in Palisade Heights. Come see. I borrowed a bus."},
    {"THE WEDNESDAY BRIDGE CLUB",
     C_BEA,
     {98.6f, 1, -560},
     PI,
     {6, -1, -1},
     5000,
     false,
     "Hello dear, is this the driver? Three ladies need a lift to the bank and, a little later, very quickly, from it. Ninth and 54th."},
    {"NINE TONS OF QUARTERS",
     C_MURRAY,
     {-77.2f, 1, 20},
     PI,
     {4, 7, -1},
     8000,
     false,
     "Kid, it's Murray. Every quarter from every meter in Manhattan is driving around in ONE van. I need you to sit down before I say the rest."},
    {"CROSSTOWN",
     C_CHIP,
     {1800, 1, -771.6f},
     PI / 2,
     {4, -1, -1},
     5000,
     false,
     "This is Chip. Of the Boot Boys. Rematch. Real cars, First Avenue to the river. Loser writes the other guy's tickets."},
    {"WATER LANDING",
     C_VIC,
     {-480, 1, 21.6f},
     -PI / 2,
     {5, -1, -1},
     6000,
     false,
     "Vic here. The studio wants a bigger ending. I have a sports car, an aircraft carrier, and a permit for a picnic. Pier 86."},
    {"THE LOT",
     C_MINA,
     {-38, 1, 8.4f},
     -PI / 2,
     {8, 9, 10},
     25000,
     false,
     "Dex, it's Mina. Lott has papers. Bulldozers on Monday: our block is a nine-floor garage. Everyone is here. Come home."},
};
static const int DEF_N = sizeof DEF / sizeof *DEF;
// Places the jobs use.
static const vec3 AT_POUND{-184, 1, 121}, AT_MURRAY{-82.6f, 1, 26}, AT_GT{301, 1, -299.3f}, AT_COINS{-174.5f, 1, 124}, AT_OFFICE{1131, 1, -90},
    AT_BINGO{-101.5f, 1, -300}, AT_LIMO{136, 1, 117}, AT_BUS{-1651, 41, 172}, DECK_END{-698, 19, 46}, AT_TURN{-1560, 41, -440}, AT_CLIFF{-1384, 44, -440},
    AT_RIVER{-1250, 3, -440};
static const vec3 DROPS[] = {{626.5f, 1, 40}, {781.5f, 1, -114}, {978.4f, 1, -118}, {1157, 1, -566}, {870, 1, -771}};
static const float DROP_T[] = {145, 110, 85, 150, 135};
// What Murray sells, one thing at a time. It waits at the barricade outside home, and there is another one whenever he comes back without it.
static const struct {
  int kind;
  long price;
  unsigned col;
  const char *line;
} STOCK[] = {
    {VK_SPORTBIKE, 3000, 0x1c5ad8, "Never raced. It says so on the trophy. It's outside your place."},
    {VK_MUSCLE, 7000, 0xe8641a, "It gets nine miles to the gallon. Downhill. It's outside your place."},
    {VK_SPORT, 14000, 0x17181c, "Black, quiet, and the radio only plays the police. It's outside your place."},
    {VK_BUS, 40000, 0xf5b52a, "A bus. You bought a BUS. Kid, I have never been so proud. It's outside your place."},
};
static const int STOCK_N = sizeof STOCK / sizeof *STOCK;
static const vec3 FLEET[] = {{-1676, 41, 128}, {-1692, 41, 128}, {-1708, 41, 128}, {-1676, 41, 157}, {-1692, 41, 157}, {-1716, 41, 143}};
static const std::vector<vec3> RUN_BIKES = {{440, 1, 166},    {440, 1, 330},     {352, 1, 375},     {0, 1, 375},       {-350, 1, 375},
                                            {-434, 1, 260},   {-434, 1, -38},    {-434, 1, -330},   {-499, 22, -600},  {-640, 36, -766},
                                            {-960, 44, -766}, {-1290, 43, -766}, {-1385, 41, -766}, {-1425, 41, -690}, {-1425, 41, -590}};
static const std::vector<vec3> RUN_CARS = {{1804, 1, -763}, {1584, 1, -765}, {1232, 1, -765}, {880, 1, -765}, {792, 1, -646}, {792, 1, -266}, {792, 1, 38},
                                           {792, 1, 330},   {704, 1, 375},   {352, 1, 375},   {0, 1, 375},    {-350, 1, 375}, {-434, 1, 260}, {-434, 1, 86}};

