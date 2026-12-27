// ---- names that the city, the snapshot and the renderer have in common ----
// What a surface is made of. The city says it, the renderer draws it.
enum Mat : uint8_t {
  M_PLAIN,
  M_BRICK,
  M_ASPHALT,
  M_SIDEWALK,
  M_WINDOW,
  M_SHOPWIN,
  M_SIGN,
  M_METAL,
  M_WOOD,
  M_PLY,
  M_WATER,
  M_CLOTH,
  M_LEAF,
  M_FENCE,
  M_STONE,
  M_PAVER,
  M_GLOW,
  M_CARPAINT,
  M_SKIN,
  M_PAINT,
  M_ROOF,
  M_CORRUGATE,
  M_PANE,
  M_RUBBER,
  M_GRIP,
  M_GRASS,
  M_ROCK,
  M_RIVER,
  M_CURTAIN,
  M_FACADE,
  M_SCREEN,
  M_DECAL  // see the renderer notes: M_FACADE and M_CURTAIN draw a whole wall of windows on one quad, M_SCREEN is a moving video billboard
};

static const int LX = 7, LY = 3, LZ = 4, LN = LX * LY * LZ;  // soft-body lattice: nodes along the length, height and width of a vehicle
