// All that belongs to one person at the game: one seat for each player. The rules go through the seats in turn and point gSeat at the one they are working for,
// so code about "the player" uses gSeat, and code about the city must ask which seats it means. Outside a tick gSeat is the one in front of this screen. Today
// there is only that one.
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
  vec3 eye() const { return hero.mode == PM_BOARD ? viewer.onBoard : viewer.offBoard; }
};
static const int SEATS = 1;
static Seat gSeats[SEATS], *gSeat = gSeats;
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
