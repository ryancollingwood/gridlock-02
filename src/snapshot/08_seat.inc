// All that belongs to one person at the game: one seat for each player. The rules go through the seats in turn and point gSeat at the one they are working for,
// so code about "the player" uses gSeat, and code about the city must ask which seats it means: seats() are those with somebody in them. Outside a tick gSeat is
// the one in front of this screen, which is always the first.
// Names that move in here from globals go into tools/seats.py, which rewrites their uses.
struct Keys {
  bool act = false, retry = false, ok = false;
};  // E, T and Return, pressed since the last tick
struct BikeKeys {
  Input in;
  int id = -1;
};  // what was pressed on the bike with this number, for tricks
struct Player;
struct Skater;
struct Moments;
struct Seat {
  Hero hero;
  Dash dash;
  Viewer viewer;
  Keys keys;
  Input in;
  BikeKeys bikeKeys;
  Player *player = nullptr;
  Skater *sk8 = nullptr;
  Moments *moments = nullptr;  // these three belong to the rules, which are defined later: see Seated
  int no() const;                                // 0, 1, 2 ..
  int driver() const { return DR_PLAYER + no(); }  // what vehicles and events call him: Vehicle::driver, Event::by
  int ped() const { return PED_HERO + no(); }      // what Event::who calls him when he is on foot
  bool front() const { return no() == 0; }         // he sits in front of this screen
  vec3 eye() const { return hero.mode == PM_BOARD ? viewer.onBoard : viewer.offBoard; }
};
static const int SEATS = 8;
static Seat gSeats[SEATS], *gSeat = gSeats;
static int gTaken = 1;  // so many seats have somebody in them, from the first on: see Game::join
// The more people play, the fuller the city may be: they are in different places, and each wants streets around him. So many slots of the lists are in use, from
// the first on; the constants are how long the lists are.
static int slotsFor(int one, int more, int most) { return std::min(most, one + more * (gTaken - 1)); }
static int vehicleSlots() { return slotsFor(72, 12, VEH_MAX); }  // of `cars`
static int personSlots() { return slotsFor(72, 12, NPC_N); }     // passers-by in Life::npc
static int figureSlots() { return slotsFor(320, 40, FAR_N); }    // people far away, Life::fig
struct Party {
  Seat *begin() const { return gSeats; }
  Seat *end() const { return gSeats + gTaken; }
};
static Party seats() { return {}; }  // for (Seat &s : seats()) ..
// Metres along the ground from p to the nearest player, and who that is.
static Seat &nearestSeat(vec3 p) {
  Seat *b = gSeats;
  for (Seat &s : seats())
    if (len(flat(p - s.hero.p)) < len(flat(p - b->hero.p))) b = &s;
  return *b;
}
static float fromSeats(vec3 p) { return len(flat(p - nearestSeat(p).hero.p)); }
inline int Seat::no() const { return int(this - gSeats); }
static Seat &seatOf(int driver) { return gSeats[driver - DR_PLAYER]; }  // only if isPlayer(driver)
// It is somebody's turn until the end of the block: { const Turn turn(seatOf(c.driver)); ... }
struct Turn {
  Seat *const before = gSeat;
  explicit Turn(Seat &s) { gSeat = &s; }
  ~Turn() { gSeat = before; }
  Turn(const Turn &) = delete;
};
// One T for each seat, for types that are defined after Seat. Seated<Player> gPlayers(&Seat::player); makes them and tells every seat which one is its own.
template <class T>
struct Seated {
  T all[SEATS];
  explicit Seated(T *Seat::*mine) {
    for (int i = 0; i < SEATS; i++) gSeats[i].*mine = &all[i];
  }
};
