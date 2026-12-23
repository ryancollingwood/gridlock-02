// All that belongs to one person at the game: one seat for each player. The rules go through the seats in turn and point gSeat at the one they are working for,
// so code about "the player" uses gSeat, and code about the city must ask which seats it means. Outside a tick gSeat is the one in front of this screen. Today
// there is only that one.
// Names that move in here from globals go into tools/seats.py, which rewrites their uses.
struct Keys {
  bool act = false, retry = false, ok = false;
};  // E, T and Return, pressed since the last tick
struct Seat {
  Hero hero;
  Dash dash;
  Viewer viewer;
  Keys keys;
  vec3 eye() const { return hero.mode == PM_BOARD ? viewer.onBoard : viewer.offBoard; }
};
static const int SEATS = 1;
static Seat gSeats[SEATS], *gSeat = gSeats;
