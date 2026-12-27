// ---- what is on the sides of a shape ------------------------------------------------
// Each entry belongs to one side and is a line of its own in a level, after that of its shape. All of it is whole numbers, so that it reads back as it was.
// The sides have the numbers of the corners where they begin; what is round has only side 0.
enum { SIDE_ALL = -1, SIDE_TOP = 16, SIDE_UNDER = 17 };  // the whole shape; the faces that lie flat

// How the pattern of the material lies there: brick, stone, boards, panes. The entry for the whole shape holds for every side without one.
struct TexFit {
  static const int LEAST = 100, MOST = 10000, WAY = 40000;
  int side = SIDE_ALL, size = 1000, x = 0, y = 0, turn = 0;  // size: thousandths. x, y: millimetres that it goes to the right and up. turn: degrees, against the clock
  bool operator==(const TexFit &o) const { return side == o.side && alike(o); }
  bool alike(const TexFit &o) const { return size == o.size && x == o.x && y == o.y && turn == o.turn; }
  bool sane() const { return size >= LEAST && size <= MOST && abs(x) <= WAY && abs(y) <= WAY && turn >= 0 && turn < 360; }
  // From where a point is on the side, in metres, to the place in the pattern that is seen there.
  vec2 at(vec2 p) const {
    const float a = turn * PI / 180, c = cosf(a), s = sinf(a), u = p.x - x * .001f, v = p.y - y * .001f, k = 1000.f / size;
    return {(u * c + v * s) * k, (v * c - u * s) * k};
  }
};

// A front of the city's own in a flat upright side: a shop, a door, a lobby. The picture is made by the ground floors of the city,
// 05_world/13_ground_floors.inc. form: names in a file, which must never change, in the order of ShopShape there; the first one leaves it to the look.
struct FrontDef {
  const char *key, *name;
  int kind;                // CityPlan::ModKind
  int least, most, high;   // millimetres: how narrow and how wide it can be, and how high the ground floor has to be
  int deep, solids, arts;  // how far it goes into the wall; how many solid things stand before it at most; how many different ones there are, 0: one only
};
static const FrontDef FRONTS[] = {{"shop", "Shop", CityPlan::MD_SHOP, 3000, 16000, 4000, 850, 8, 1000},
                                  {"door", "House door", CityPlan::MD_DOOR, 1700, 5000, 3000, 400, 0, 0},
                                  {"steps", "Door with steps", CityPlan::MD_STOOP, 6200, 9000, 4000, 450, 8, 0},
                                  {"lobby", "Lobby", CityPlan::MD_LOBBY, 3500, 16000, 3800, 5700, 1, 6},
                                  {"apartments", "Door with a canopy", CityPlan::MD_APT, 4600, 10000, 3800, 5700, 5, 0},
                                  {"hotel", "Hotel", CityPlan::MD_HOTEL, 5000, 14000, 4600, 5700, 1, 1000},
                                  {"dock", "Loading dock", CityPlan::MD_DOCK, 5000, 14000, 4700, 100, 6, 0},
                                  {"theatre", "Theatre", CityPlan::MD_THEATRE, 8000, 18000, 4600, 600, 0, 1000},
                                  {"garage", "Garage", CityPlan::MD_GARAGE, 3600, 9000, 3500, 300, 2, 0},
                                  {"bank", "Bank", CityPlan::MD_BANK, 3600, 20000, 4400, 450, 2, 0},
                                  {"gate", "Gate", CityPlan::MD_GATE, 4000, 9000, 4000, 100, 2, 2},
                                  {"firehouse", "Firehouse", CityPlan::MD_FIRE, 4600, 8000, 4900, 100, 0, 0},
                                  {"windows", "Barred windows", CityPlan::MD_WALL, 2000, 16000, 3900, 100, 0, 0}};
static const int FRONT_N = sizeof FRONTS / sizeof *FRONTS;
struct FormDef {
  const char *key, *name;
  int least, most, high;
};
static const FormDef FORMS[] = {{"any", "As it comes", 0, 99000, 0},
                                {"usual", "Stone piers", 0, 99000, 0},
                                {"glass", "All glass", 0, 99000, 0},
                                {"timber", "Old woodwork", 0, 11000, 0},
                                {"open", "Open, with crates", 0, 99000, 0},
                                {"pub", "Dark panels", 0, 99000, 0},
                                {"hatch", "Counter to the street", 0, 6600, 0},
                                {"tall", "Two levels of glass", 0, 99000, 4900},
                                {"raised", "Up a few steps", 4000, 9000, 0},
                                {"empty", "Closed down", 0, 99000, 0}};
static const int FORM_N = sizeof FORMS / sizeof *FORMS;
struct WallFront {
  static const int MOST = 24, HIGH = 8000, ARTS = 999, LOOKS = 99;  // of one shape; how high a ground floor can be; signs, and looks of the same front
  int side = 0, kind = 0, x = 0, w = 6000,
      h = 4300;  // where it begins, seen from outside from the left end of the side; its width and the height of the ground floor
  int art = 0, form = 0, look = 0, trim = 0xc8b8a0;  // which sign or number; for shops the shape; colours, awning, door and the rest; the stone round it
  bool operator==(const WallFront &o) const {
    return side == o.side && kind == o.kind && x == o.x && w == o.w && h == o.h && art == o.art && form == o.form && look == o.look && trim == o.trim;
  }
  int end() const { return x + w; }
  const FrontDef &def() const { return FRONTS[kind]; }
  // What is wrong with it by itself, or nullptr. Whether its side has room for it is another question: Shape::fits.
  const char *no() const {
    if (kind < 0 || kind >= FRONT_N || form < 0 || form >= FORM_N || (form && def().kind != CityPlan::MD_SHOP)) return "there is no such front";
    if (art < 0 || art > (def().arts ? std::min((int)ARTS, def().arts - 1) : 0) || look < 0 || look > LOOKS || trim < 0 || trim > 0xffffff)
      return "there is no such front";
    if (w < std::max(def().least, FORMS[form].least)) return "it is too narrow for that";
    if (w > std::min(def().most, FORMS[form].most)) return "it is too wide for that";
    if (h < std::max(def().high, FORMS[form].high)) return "its ground floor is too low for that";
    return h > HIGH || x < 0 || x > 40000 ? "it does not fit there" : nullptr;
  }
};

// What is above the ground floor on a side: rows of windows and the edge of the roof, as ordinary houses have them. The shader of the walls draws the windows,
// Kit::sideAbove the rest. style: as M_FACADE counts them, or -1 for a glass wall, whose tint follows from the look.
struct AboveDef {
  const char *key, *name;
  int use, style, first, floor;  // CityPlan::Use; as it usually begins: where the windows do, and the height of a floor, millimetres
};
static const AboveDef ABOVES[] = {{"tenement", "Tenement windows", CityPlan::US_TENEMENT, 0, 4300, 3400},
                                  {"cornices", "Tall tenement windows", CityPlan::US_TENEMENT, 7, 4300, 3400},
                                  {"brownstone", "Brownstone windows", CityPlan::US_BROWNSTONE, 7, 4100, 3400},
                                  {"loft", "Loft windows", CityPlan::US_LOFT, 6, 5000, 3400},
                                  {"stone", "Windows in old stone", CityPlan::US_PREWAR, 1, 4600, 3400},
                                  {"brick", "Windows in old brick", CityPlan::US_PREWAR, 7, 4600, 3400},
                                  {"postwar", "Apartment windows", CityPlan::US_POSTWAR, 2, 4400, 3400},
                                  {"office", "Office windows", CityPlan::US_OFFICE, 3, 5400, 3400},
                                  {"piers", "Office windows and piers", CityPlan::US_OFFICE, 4, 5400, 3400},
                                  {"bands", "Long rows of windows", CityPlan::US_SLAB, 5, 6000, 3400},
                                  {"glass", "Glass wall", CityPlan::US_SLAB, -1, 6000, 3900}};
static const int ABOVE_N = sizeof ABOVES / sizeof *ABOVES;
struct WordDef {
  const char *key, *name;
};
// In the order of UpperWin and RoofEdge in 05_world/13b_upper_fronts.inc, after what leaves it to the look.
static const WordDef WINDOWS[] = {{"any", "As it comes"}, {"plain", "Plain"}, {"arched", "Arched"}, {"hoods", "With hoods"}, {"pairs", "In pairs"}};
static const WordDef ROOFS[] = {{"none", "No edge"},    {"any", "As it comes"}, {"cornice", "Cornice"}, {"brackets", "On brackets"},
                                {"parapet", "Parapet"}, {"gable", "Pediment"},  {"mansard", "Mansard"}};
static const int WINDOW_N = sizeof WINDOWS / sizeof *WINDOWS, ROOF_N = sizeof ROOFS / sizeof *ROOFS;
struct WallAbove {
  static const int LOWEST = 2600, HIGHEST = 6000, LOOKS = 99;  // of a floor
  int side = 0, kind = 0, first = 4300, floor = 3400;          // where the windows begin, above the foot of the shape; the height of a floor
  int win = 0, roof = 1, look = 0, wall = 0x8a4a36, trim = 0xc8b8a0;
  bool operator==(const WallAbove &o) const {
    return side == o.side && kind == o.kind && first == o.first && floor == o.floor && win == o.win && roof == o.roof && look == o.look && wall == o.wall &&
           trim == o.trim;
  }
  const AboveDef &def() const { return ABOVES[kind]; }
  const char *no() const {
    if (kind < 0 || kind >= ABOVE_N || win < 0 || win >= WINDOW_N || roof < 0 || roof >= ROOF_N || look < 0 || look > LOOKS) return "there is no such wall";
    if (wall < 0 || wall > 0xffffff || trim < 0 || trim > 0xffffff) return "there is no such colour";
    return first < 0 || first > 40000 || floor < LOWEST || floor > HIGHEST ? "its floors are too low or too high" : nullptr;
  }
};
