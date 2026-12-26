// ============================================================================
//  4a. WHAT A CITY IS
//      The program knows two cities, and somebody can make more. Whatever is
//      true of one of them only is in its CityDef: which rules hold there, how
//      it looks, and tables of the places in it. The tables of New York and
//      Melbourne are in 01a_cities.inc; those of a map that somebody has made
//      belong to its CellMap. Ask cityDef(), not which city it is.
// ============================================================================

#define GRIDLOCK_CITIES 2
enum City { NEW_YORK, MELBOURNE, OWN_MAP };
static City gCity = NEW_YORK;  // set once, before the map is built
// The choice itself. Only what tells the stories of one of the two may ask: the jobs of New York and the quests of Melbourne.
static inline bool melbourne() { return gCity == MELBOURNE; }

// A table that belongs to somebody else: an array of the program, or a list of a map that has been read.
template <class T>
struct Table {
  const T *at = nullptr;
  int count = 0;
  constexpr Table() = default;
  template <int N>
  constexpr Table(const T (&a)[N]) : at(a), count(N) {}
  Table(const std::vector<T> &v) : at(v.data()), count((int)v.size()) {}
  constexpr const T *begin() const { return at; }
  constexpr const T *end() const { return at + count; }
  constexpr int n() const { return count; }
  const T &operator[](int i) const { return at[i]; }
};
struct Area {
  float x0, x1, z0, z1;
  bool has(float x, float z) const { return x > x0 && x < x1 && z > z0 && z < z1; }
};
static const float ANY = 1e6f;  // for a side of an Area that has no end
static const int DISTRICTS = 12, PAINT = 3;  // see enum District; the most paint shops of a city, because messages have room for so many shutters
struct Booth {
  const char *name;
  vec3 p;
  float yaw;
};  // yaw: the way its front looks
struct Refuge {
  vec3 p;
  float yaw;
  const char *name;
};  // where somebody comes to who was killed or arrested
struct Zone {
  Area in;
  int kind;
  int where = 0;
  enum { ALL, DECK, WATER };
};  // a part of town; kind: a District. where: all of it, only on the deck of a bridge, or only on the water. The first that fits counts
struct Trail {
  bool square;
  float h;
  std::vector<vec2> p;
  bool made = false;
};  // made: drawn in the editor, and paved. Where people walk away from the roads, through these points; square: over open ground, not along a path. h: about how high it begins
struct TramWay {
  std::vector<const char *> road;
};  // the streets that a tram line follows, by name and in order
struct Trades {
  Area in;
  const char *wide, *narrow;
};  // what is sold there, a letter for each kind of shop (see Fascia), in wide streets and in narrow ones. The first that fits counts
struct MapMark {
  enum { PLACE, SMALL, PART, RIVER };
  const char *name;
  vec2 p;
  int tier;
  float turn = 0;
};  // a name on the map
struct Stand {
  const char *car;
  float x, z, y, yaw, step;
};  // a vehicle that is always there to be taken. car: as in CAR_KEY; y: highest ground to stand on; step: spacing of the stalls tried along x when the first
    // is taken
struct Flight {
  vec3 e0, e1, a0, a1;
  float fov, hour, len;
};  // over the city, behind the title: the eye goes from e0 to e1 and looks at a0, later at a1
enum CityLook { LOOK_NEW_YORK, LOOK_MELBOURNE };  // names of shops and hotels, and what is on the walls and roofs

struct CityDef {
  const char *name, *caps, *nick;  // nick: what the news calls it
  const char *slogan, *jumps;      // jumps: said to whoever has done all of them
  const char *save;                // the first part of the name of its saved game
  bool left;                       // they drive on the left
  bool cells;                      // land, roads and houses come from a CellMap; if not, from the rules for New York in 01_map.inc
  bool jobs, quests;               // the twelve jobs with all that belongs to them, or the eight quests
  CityLook look;
  float cabs;  // how many of them, compared with New York
  float mall;  // the main street, where everybody goes, reaches this far to either side of x = 0; 0: there is none
  vec3 home;   // where a new game begins
  float homeYaw;
  Area chart;                   // what the map on the screen shows
  vec2 garden;                  // cells only: birds and leaves are heard to the south-east of here
  Area river;                   // cells only: the water that goes on beyond the edge; nothing if it has no width
  const char *const *district;  // names, one for each District
  Table<Refuge> hospital, police;
  Table<Booth> paint, stall, flat;  // flat: where he lives
  Table<Zone> zone;
  Table<Trades> trades;
  Table<Trail> trail;
  Table<TramWay> tram;
  Table<MapMark> mark;
  Table<Stand> stand;
  Table<Flight> flight;
};
static const CityDef &cityDef();                           // of the city that is loaded: 01a_cities.inc
static inline bool keepLeft() { return cityDef().left; }   // the side of the road they drive on
static inline bool cellLand() { return cityDef().cells; }  // see CityDef::cells
