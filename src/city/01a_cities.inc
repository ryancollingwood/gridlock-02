// ============================================================================
//  4c. THE TWO CITIES OF THE PROGRAM
//      Where everything is in New York and in Melbourne, apart from what there
//      is to find (17_places.inc) and the jobs. y of a place is the ground, or
//      the highest ground it may stand on.
// ============================================================================

// ---- New York ----
static const char *const NY_DISTRICT[] = {"HELL'S KITCHEN", "THEATER DISTRICT",     "GARMENT DISTRICT", "MIDTOWN",
                                          "MIDTOWN EAST",   "TURTLE BAY",           "UPPER SIDE",       "HUDSON PIERS",
                                          "CENTRAL PARK",   "PALISADE HEIGHTS, NJ", "HUDSON BRIDGE",    "HUDSON RIVER"};
static const Refuge NY_HOSPITAL[] = {
    {{-77.6f, .14f, -888}, -PI * .5f, "ST. CLEMENT'S HOSPITAL"},
    {{1836.5f, .14f, 961}, -PI * .5f, "EAST RIVER HOSPITAL"},
    {{977.6f, .14f, 345}, -PI * .5f, "MIDTOWN GENERAL"},
    {{-1549, 40, -180}, 0, "PALISADE HOSPITAL"},
};
static const Refuge NY_POLICE[] = {
    {{176, .14f, -541.4f}, 0, "18TH PRECINCT"},
    {{176, .14f, 902.6f}, 0, "14TH PRECINCT"},
    {{1408, .14f, -313.4f}, 0, "17TH PRECINCT"},
    {{-1729, 40, -180}, 0, "PALISADE HEIGHTS POLICE"},
};
static const Booth NY_PAINT[] = {{"NO QUESTIONS AUTO PAINT", {-298.6f, CURB, -52}, 0},
                                 {"NO QUESTIONS, SOUTH", {312, CURB, 649.5f}, PI / 2},
                                 {"NO QUESTIONS, NEW JERSEY", {-1724.4f, NJ_Y, 177}, 0}};
static const Booth NY_STALL[] = {{"SAL'S SURPLUS", {-78.6f, CURB, 41.6f}, 0}};
static const Booth NY_FLAT[] = {{"HOME", {54.6f, 1, -11.2f}, PI / 2}};
static vec2 midBlock(int i, int k) { return {avX(i) + AV_P * .5f, stZ(k) - ST_P * .5f}; }
static const MapMark NY_MARK[] = {
    {"TIMES SQUARE", {bwayX(150), 150}, MapMark::PLACE},
    {"CENTRAL PARK", {520, -1105}, MapMark::PLACE},
    {"GRAND TERMINAL", midBlock(APARK, 42), MapMark::PLACE},
    {"EMPIRE TOWER", midBlock(A6, 33), MapMark::PLACE},
    {"THE GARDEN", midBlock(A8, 33), MapMark::PLACE},
    {"HUDSON BRIDGE", {-880, BR_Z - 34}, MapMark::PLACE},
    {"MERIDIAN CENTER", midBlock(A6, 49), MapMark::PLACE},
    {"CONVENTION CENTER", {-352, 798}, MapMark::PLACE},
    {"BUS TERMINAL", {176, 456}, MapMark::PLACE},
    {"USS VIGILANCE", {-600, 46}, MapMark::PLACE},
    {"THE SKATE BLOCK", {0, 0}, MapMark::PLACE},
    {"COLUMBUS CIRCLE", {264, -912}, MapMark::SMALL},
    {"PUBLIC LIBRARY", {735, 456}, MapMark::SMALL},
    {"HERALD SQUARE", {bwayX(960), 960}, MapMark::SMALL},
    {"POST OFFICE", midBlock(A9, 33), MapMark::SMALL},
    {"CROWN TOWER", midBlock(ALEX, 42), MapMark::SMALL},
    {"ST. PATRICK'S", midBlock(A5, 50), MapMark::SMALL},
    {"THE CONCERT HALL", midBlock(A7, 56), MapMark::SMALL},
    {"MODERN ART", midBlock(A6, 53), MapMark::SMALL},
    {"GRAND PLAZA", midBlock(A6, 58), MapMark::SMALL},
    {"SHIP TERMINAL", {-596, -273}, MapMark::SMALL},
    {"HELIPORT", {-522, 946}, MapMark::SMALL},
    {"GREEN PIER", {-566, 191}, MapMark::SMALL},
    {"FERRIES", {-510, 495}, MapMark::SMALL},
    {"QUARRY MOTOCROSS", {-1696, 606}, MapMark::PLACE},
    {"EXPORT TERMINAL", {-1208, 585}, MapMark::PLACE},
    {"CLIFF ROAD", {-1352, 110}, MapMark::SMALL},
    {"MARINA", {-1222, -399}, MapMark::SMALL},
    {"COFFEE WORKS", {-1240, -165}, MapMark::SMALL},
    {"TANK FARM", {-1291, 830}, MapMark::SMALL},
    {"SLANT TOWER", midBlock(ALEX, 53), MapMark::SMALL},
};
static const Stand NY_STAND[] = {
    // the last two: in sight of where the game begins
    {"sedan", -1531.5f, -863.3f, NJ_Y + 2, -PI / 2, 3},
    {"chopper", -1513.5f, -863.3f, NJ_Y + 2, -PI / 2, 3},
    {"van", -1451.5f, -796, NJ_Y + 2, 0, 0},
    {"muscle", -1531.6f, -688, NJ_Y + 2, PI / 2, 2.75f},
    {"compact", -1482.1f, -702, NJ_Y + 2, -PI / 2, 2.75f},
    {"sedan", -1700.6f, -849.5f, NJ_Y + 2, PI / 2, 2.75f},
    {"suv", -1651.1f, -819.5f, NJ_Y + 2, -PI / 2, 2.75f},
    {"compact", -1615.4f, -807.5f, NJ_Y + 2, PI / 2, 2.75f},
    {"sport", -1588, 80, NJ_Y + 2, 0, 0},
    {"muscle", -1588, 86, NJ_Y + 2, 0, 0},
    {"sportbike", -1650, 84, NJ_Y + 2, PI / 2, 2},
    {"truck", -1700, 92, NJ_Y + 2, PI / 2, 4},
    {"truck", -1650, 280, NJ_Y + 2, 0, 9},
    {"bmx", -1578, -340, NJ_Y + 2, PI, 1.2f},
    {"bmx", -1602, -339, NJ_Y + 2, 0, 1.2f},
    {"scooter", -1400, -536, NJ_Y + 2, 0, 1.4f},
    {"muscle", -1540, -440, NJ_Y + 2, 0, 0},
    {"sport", -1806, -440, NJ_Y + 2, -PI / 2, 0},
    {"limo", -1238, 612, NJ_LOW + 2, 0, 0},
    {"van", -1190, 584, NJ_LOW + 2, PI / 2, 3.2f},
    {"compact", -1284, -286, NJ_LOW + 2, PI / 2, 0},
    {"sportbike", -1284, -1012, NJ_LOW + 2, .4f, 0},
    {"bmx", -166, -748.4f, 30, PI, 1.4f},
    {"bmx", -600, -748.4f, 60, 0, 1.4f},
    {"sportbike", -486, 8, 2.2f, PI, 0},
    {"compact", -600, -262, 11, PI / 2, 2.8f},
    {"sport", -540, -262, 11, PI / 2, 2.8f},
    {"limo", -488, 946, 2.2f, 0, 0},
    {"sedan", -510, 640, 2.2f, PI / 2, 2.9f},
    {"police", -492, 628, 2.2f, PI / 2, 2.9f},
    {"sportbike", -26.5f, -4.9f, 2.2f, .12f, 1.8f},
    {"bmx", -28.6f, 7.7f, 2.2f, -PI / 2, 1.2f},
};
static const Flight NY_FLIGHT[] = {
    {{-812, 21, 420}, {-742, 33, -150}, {-330, 74, 90}, {-140, 92, -420}, .92f, 18.75f, 13},  // up the Hudson, past the ship and the piers
    {{bwayX(330) + 6, 9, 372}, {bwayX(60), 26, 96}, {bwayX(60) - 2, 32, 60}, {bwayX(-160) - 8, 34, -170}, 1.05f, 21.3f, 12},  // Times Square after dark
    {{-452, 60, -694}, {-905, 80, -728}, {-900, 58, -775}, {-1500, 72, -772}, .95f, 18.95f, 13},                              // the bridge, into the sunset
    {{505, 74, -1290}, {600, 112, -960}, {620, 66, -700}, {700, 84, 100}, .90f, 18.4f, 12},  // the park and the wall of towers behind it
    {{1120, 34, 384}, {700, 11, 381}, {500, 26, 380}, {-300, 34, 376}, .82f, 18.9f, 12},     // 42nd Street, straight into the sun
};

// ---- Melbourne ----
// It uses the same list of districts, each entry for the part of town whose bustle and traffic are most like it.
static const char *const MEL_DISTRICT[] = {"FEDERATION SQUARE", "BOURKE STREET", "CHINATOWN",      "COLLINS STREET", "FLINDERS STREET", "SOUTHBANK",
                                           "ARTS PRECINCT",     "SOUTHGATE",     "DOMAIN GARDENS", "MELBOURNE",      "PRINCES BRIDGE",  "YARRA RIVER"};
static const Zone MEL_ZONE[] = {
    {{-ANY, ANY, -ANY, -290}, DS_GARMENT},
    {{-ANY, ANY, -ANY, -116}, DS_THEATER},
    {{-ANY, ANY, -ANY, 117}, DS_MIDTOWN},
    {{-ANY, ANY, -ANY, 254}, DS_EAST},
    {{-ANY, ANY, -ANY, 520}, DS_BRIDGE, Zone::DECK},
    {{-ANY, ANY, -ANY, ANY}, DS_RIVER, Zone::WATER},
    {{14, ANY, -ANY, 420}, DS_HELLS},
    {{-ANY, -14, -ANY, 420}, DS_PIERS},
    {{24, ANY, -ANY, ANY}, DS_PARK},
    {{-150, ANY, -ANY, ANY}, DS_UPPER},
    {{-480, ANY, -ANY, 575}, DS_PIERS},
    {{-ANY, ANY, -ANY, ANY}, DS_TURTLE},
};
static const Trades MEL_TRADES[] = {
    {{-ANY, ANY, -365, -230}, "ryrgcxe", "rrrgmyr"},  // Chinatown runs along Little Bourke Street
    {{-ANY, ANY, -120, 0}, "qqjcqhoyx", "yyqcrjnh"},  // the smart end of Collins Street, and the lanes behind it
    {{-ANY, ANY, -1, 125}, "yqjcxbo", "yyrfbfnm"},    // Degraves Street and Flinders Lane
    {{-ANY, -120, -ANY, ANY}, "ecdohxsve", "ybrdnmclv"}, {{-ANY, ANY, -ANY, ANY}, "sdyrxcehtvo", "ybrdnmclv"},
};
static const Refuge MEL_HOSPITAL[] = {
    {{104.5f, 16.1f, -452.5f}, PI / 2, "CARLTON GATE HOSPITAL"},
    {{-98.5f, 7, -10.5f}, 0, "COLLINS STREET CLINIC"},
    {{24.5f, 8, 682.5f}, PI / 2, "ST KILDA ROAD HOSPITAL"},
    {{-383.5f, 1.3f, 531.5f}, 0, "SOUTHBANK HOSPITAL"},
};
static const Refuge MEL_POLICE[] = {
    {{-135.5f, 10.2f, -452.5f}, 0, "LONSDALE STREET POLICE"},
    {{223.5f, 23, -37.5f}, PI / 2, "RUSSELL STREET POLICE"},
    {{-130.5f, 3.5f, 245.5f}, 0, "FLINDERS STREET POLICE"},
    {{-210.5f, 2.7f, 640.5f}, 0, "CITY ROAD POLICE"},
};
static const Booth MEL_PAINT[] = {{"NO WORRIES PANEL & PAINT", {20.5f, 8.44f, 47.5f}, PI},
                                  {"NO WORRIES, SOUTHBANK", {-222.5f, 2.5f, 605.5f}, PI / 2},
                                  {"NO WORRIES, FLINDERS ST", {236.5f, 10.09f, 251.5f}, -PI / 2}};
static const Booth MEL_STALL[] = {{"BAZ'S DISPOSALS", {32.5f, 7.09f, 83.5f}, PI}};
static const Booth MEL_FLAT[] = {{"HOME", {52.5f, 8.8f, 253.5f}, -PI / 2}};
static const Trail MEL_TRAIL[] = {
    // along the Yarra, north and south
    {false, 0, {{-226, 366}, {-160, 376}, {-98, 386}, {-40, 393}, {-8, 399}, {18, 407}, {46, 418}, {80, 430}, {118, 449}, {160, 464}, {205, 480}, {240, 488}}},
    {false, 0, {{-556, 441}, {-500, 428}, {-442, 419}, {-380, 419}, {-321, 422}, {-260, 436}, {-200, 449}, {-150, 460}, {-112, 453}, {-70, 474}, {-40, 482}}},
    {false, 0, {{24, 501}, {60, 508}, {95, 517}, {150, 534}, {200, 548}, {250, 566}}},
    // the squares
    {true, 9, {{20, 262}, {21, 300}, {23, 343}, {45, 335}, {40, 300}, {30, 288}}},
    {true, 9, {{62, 262}, {60, 290}, {72, 325}, {60, 340}, {40, 335}}},
    {true, 8, {{14, 24}, {14, 60}, {16, 96}, {30, 92}, {30, 60}}},
    {true, 8, {{-22, 640}, {-20, 690}, {-26, 722}, {-60, 724}}},
    // lanes between the blocks
    {false, 6, {{-74, 14}, {-74, 60}, {-74, 109}}},
    {false, 6, {{-35, 52}, {-35, 109}}},
    {false, 6, {{-132, 122}, {-132, 160}}},
    {false, 4, {{-132, 196}, {-132, 218}}},
    {false, 13, {{180, 122}, {180, 170}, {180, 217}}},
    {false, 13, {{95, -218}, {95, -170}, {95, -124}}},
    {false, 11, {{155, -450}, {155, -400}, {155, -356}}},
    {false, 11, {{194, -450}, {194, -400}, {194, -356}}},
    {false, 8, {{118, -340}, {118, -282}}},
    // gardens
    {false, 6, {{37, 655}, {44, 690}, {48, 735}, {56, 790}, {54, 830}, {48, 870}}},
    {false, 6, {{44, 645}, {62, 668}, {90, 690}, {122, 700}, {160, 726}, {190, 748}}},
    {false, 6, {{58, 668}, {74, 720}, {100, 766}, {126, 806}}},
    {false, 5, {{58, 832}, {90, 822}, {125, 816}}},
    {false, 5, {{40, 600}, {70, 628}, {110, 654}, {150, 676}, {190, 702}}},
    {false, 2, {{24, 540}, {40, 566}, {66, 584}, {90, 596}, {130, 610}, {180, 624}, {236, 628}, {290, 628}}},
    {false, 2, {{204, 700}, {214, 664}, {230, 634}}},
    {false, 2, {{96, 520}, {94, 548}, {84, 580}}},
};
static const TramWay MEL_TRAM[] = {{{"SWANSTON ST", "PRINCES BRIDGE", "ST KILDA RD"}}, {{"BOURKE ST"}}, {{"COLLINS ST"}}, {{"FLINDERS ST"}}};
static const MapMark MEL_MARK[] = {
    {"FEDERATION SQUARE", {36, 312}, MapMark::PLACE},
    {"FLINDERS STREET STATION", {-110, 300}, MapMark::PLACE},
    {"PRINCES BRIDGE", {0, 440}, MapMark::PLACE},
    {"ARTS CENTRE", {-80, 660}, MapMark::PLACE},
    {"TOWN HALL", {24, -62}, MapMark::PLACE},
    {"CITY SQUARE", {24, 66}, MapMark::SMALL},
    {"ST PAUL'S", {46, 165}, MapMark::PLACE},
    {"SOUTHBANK PROMENADE", {-190, 455}, MapMark::SMALL},
    {"HAMER HALL", {-66, 525}, MapMark::SMALL},
    {"BIRRARUNG MARR", {150, 408}, MapMark::SMALL},
    {"ALEXANDRA GARDENS", {120, 560}, MapMark::SMALL},
    {"KINGS DOMAIN", {110, 740}, MapMark::PLACE},
    {"NATIONAL GALLERY", {-90, 830}, MapMark::PLACE},
    {"CHINATOWN", {120, -348}, MapMark::SMALL},
    {"BOURKE STREET MALL", {-110, -232}, MapMark::SMALL},
    {"CHINATOWN", {120, -320}, MapMark::PART},
    {"CITY CENTRE", {-110, -60}, MapMark::PART},
    {"SOUTHBANK", {-330, 600}, MapMark::PART},
    {"DOMAIN GARDENS", {150, 640}, MapMark::PART},
    {"ARTS PRECINCT", {-90, 760}, MapMark::PART},
    {"YARRA RIVER", {-330, 385}, MapMark::RIVER},
    {"YARRA RIVER", {170, 505}, MapMark::RIVER, .3f},
};
static const Stand MEL_STAND[] = {
    {"bmx", 24.5f, 306, 10.2f, PI / 2, 1.4f},
    {"sportbike", 17.5f, 322, 10.2f, -PI / 2, 1.8f},
    {"bmx", 28, 96, 8, 0, 1.4f},
    {"scooter", -30, 398, 1.5f, 0, 1.4f},
    {"bmx", -300, 452, 2.5f, 0, 1.4f},
    {"sport", 60.5f, 193, 9.5f, 0, 0},
    {"compact", 60.5f, 199, 9.5f, 0, 0},
    {"chopper", -145, 640, 5, PI / 2, 1.8f},
    {"sportbike", 60, 556, 4.5f, PI, 1.8f},
    {"muscle", 116.5f, 737, 5.5f, PI / 2, 3},
    {"bmx", 148, 405, 6.5f, PI, 1.4f},
    {"scooter", 133.5f, -415.5f, 16.5f, PI / 2, 0},
};
static const Flight MEL_FLIGHT[] = {
    {{-420, 16, 392}, {-140, 24, 424}, {-120, 12, 414}, {40, 9, 440}, .92f, 18.6f, 13},  // up the Yarra to Princes Bridge
    {{3, 21, -440}, {3, 26, -170}, {0, 16, -200}, {0, 13, 60}, 1.0f, 21.3f, 12},         // Swanston Street after dark
    {{150, 52, 480}, {60, 40, 440}, {10, 14, 290}, {-20, 14, 250}, .95f, 17.6f, 13},     // the square and the station
    {{-330, 74, 720}, {-60, 96, 620}, {-60, 14, 440}, {10, 20, 120}, .90f, 18.9f, 13},   // over Southbank to the city
};

static const CityDef CITIES[] = {
    {"New York", "NEW YORK", "GOTHAM", "MIDTOWN MANHATTAN.  ANY SET OF WHEELS.", "Every jump in two states", "save",
     false, false, true, false, LOOK_NEW_YORK, 1, 0,
     {-33, 0, -1}, 0, {MAP_X0, MAP_X1, MAP_Z0, MAP_Z1}, {}, {},
     NY_DISTRICT, NY_HOSPITAL, NY_POLICE, NY_PAINT, NY_STALL, NY_FLAT, {}, {}, {}, {}, NY_MARK, NY_STAND, NY_FLIGHT},
    {"Melbourne", "MELBOURNE", "MELBOURNE", "MARVELLOUS MELBOURNE.  KEEP LEFT, MATE.", "Every jump in town", "melbourne",
     true, true, false, true, LOOK_MELBOURNE, .3f, 60,
     {21.5f, 9.4f, 316}, -PI / 2, {-760, 520, -560, 1020}, {10, 480}, {-ANY, ANY, 180, 560},
     MEL_DISTRICT, MEL_HOSPITAL, MEL_POLICE, MEL_PAINT, MEL_STALL, MEL_FLAT, MEL_ZONE, MEL_TRADES, MEL_TRAIL, MEL_TRAM, MEL_MARK, MEL_STAND, MEL_FLIGHT},
    // What a map does not say itself. Without one, OWN_MAP is an empty city: see useMap.
    {"A new map", "A NEW MAP", "A NEW MAP", "SOMEWHERE NEW.  ANY SET OF WHEELS.", "Every jump on the map", "map",
     true, true, false, false, LOOK_MELBOURNE, 1, 0,
     {}, 0, {-256, 256, -256, 256}, {ANY, ANY}, {},
     MEL_DISTRICT, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, MEL_FLIGHT},
};
static const CityDef *gMapDef = nullptr;  // of a map from a file, or none
static const CityDef &cityDef() { return gMapDef ? *gMapDef : CITIES[gCity]; }
// Where somebody can be: on a map made of cells inside the walls that turn him back, in New York as far as levels and messages reach.
static Area cityEdge() {
  if (!cellLand()) return {-2030, 2000, -1450, 1210};
  const CellMap &m = cellMap();
  const float e = CellMap::EDGE + 1;
  return {(float)m.X0 + e, (float)(m.X0 + m.GX) - e, (float)m.Z0 + e, (float)(m.Z0 + m.GZ) - e};
}
static const char *cityName(int c) { return c >= 0 && c < GRIDLOCK_CITIES ? CITIES[c].name : "another city"; }
