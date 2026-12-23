// All that belongs to one person at the game: one seat for each player. The rules go through the seats in turn and point gSeat at the one they are working for,
// so code about "the player" uses gSeat, and code about the city must ask which seats it means. Today there is one.
// Names that move in here from globals go into tools/seats.py, which rewrites their uses.
struct Seat {
  Hero hero;
};
static const int SEATS = 1;
static Seat gSeats[SEATS], *gSeat = gSeats;
