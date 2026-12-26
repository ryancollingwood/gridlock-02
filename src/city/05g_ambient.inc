// ---- what makes a place alive ---------------------------------------------------
// Steam, water, leaves, light, birds, people, parked cars and sounds that a level puts somewhere: ED_AMBIENT of 06a_level.inc. Here is what each can be. A
// new one
// is a row in the table and the code that runs it. Effects are places in W.emit, like those that the city has, and every computer shows them for itself; what
// lives or drives is run by the host alone, out of the birds, people and vehicles that there are.
enum AmbientKind { AM_STEAM, AM_SMOKE, AM_FOUNTAIN, AM_HYDRANT, AM_LEAVES, AM_LIGHT, AM_PIGEONS, AM_TALK, AM_WAIT, AM_WATCH, AM_PHOTO, AM_DANCE, AM_CAR,
    AM_BIRDSONG, AM_VOICES, AM_GULLS, AM_WAVES, AM_CRICKETS, AM_WORKS, AM_BUSY, AM_QUIET, AM_N };
enum AmbientGroup { AG_EFFECT, AG_LIFE, AG_CAR, AG_SOUND, AG_AREA, AG_GROUPS };
static const char *const AMBIENT_GROUP[AG_GROUPS] = {"Effects", "Living things", "Vehicles", "Sounds", "How busy it is"};
struct AmbientDef {
  const char *key, *name;  // the key is its name in a file and must never change
  AmbientGroup group;
  int emits;                // which Emitter it leaves; -1: none
  int lo, hi, amount, step;  // how much or how many: least, most, usual, and what a key adds; most 0: that is no matter of choice
  float least, most, radius;  // metres; most 0: it has none
  bool turns;
  float above, ahead;  // where its emitter is, from the place on the ground that belongs to it
};
static const AmbientDef AMBIENTS[AM_N] = {
    {"steam", "Steam", AG_EFFECT, 2, 25, 400, 100, 25, .3f, 3, .4f, false, .02f, 0},
    {"smoke", "Smoke", AG_EFFECT, EM_SMOKE, 25, 400, 100, 25, .3f, 3, .4f, false, .05f, 0},
    {"fountain", "Fountain", AG_EFFECT, 4, 50, 200, 100, 25, 0, 0, 0, false, .05f, 0},
    {"hydrant", "Open hydrant", AG_EFFECT, 0, 0, 0, 0, 0, 0, 0, 0, true, .4f, .22f},
    {"leaves", "Falling leaves", AG_EFFECT, EM_LEAVES, 25, 400, 100, 25, 3, 40, 10, false, 0, 0},
    {"light", "Light", AG_EFFECT, EM_LIGHT, 25, 200, 100, 25, 3, 20, 10, false, 0, 0},
    {"pigeons", "Pigeons", AG_LIFE, -1, 1, 10, 6, 1, 1, 6, 2.5f, false, 0, 0},
    {"talk", "People talking", AG_LIFE, -1, 1, 6, 3, 1, .5f, 6, .7f, false, 0, 0},
    {"wait", "People waiting", AG_LIFE, -1, 1, 6, 3, 1, .5f, 6, 1.5f, true, 0, 0},
    {"watch", "People watching", AG_LIFE, -1, 1, 6, 3, 1, .5f, 6, 1.2f, true, 0, 0},
    {"photo", "People taking pictures", AG_LIFE, -1, 1, 6, 2, 1, .5f, 6, 1.f, true, 0, 0},
    {"dance", "Dancer with an audience", AG_LIFE, -1, 1, 6, 5, 1, .5f, 6, 2.f, true, 0, 0},
    {"car", "Parked car", AG_CAR, -1, 0, 0, 0, 0, 0, 0, 0, true, 0, 0},
    {"birdsong", "Birdsong", AG_SOUND, -1, 25, 200, 100, 25, 10, 120, 30, false, 0, 0},
    {"voices", "Many voices", AG_SOUND, -1, 25, 200, 100, 25, 10, 120, 30, false, 0, 0},
    {"gulls", "Gulls", AG_SOUND, -1, 25, 200, 100, 25, 10, 120, 40, false, 0, 0},
    {"waves", "Waves", AG_SOUND, -1, 25, 200, 100, 25, 10, 120, 40, false, 0, 0},
    {"crickets", "Crickets", AG_SOUND, -1, 25, 200, 100, 25, 10, 120, 30, false, 0, 0},
    {"works", "Building site", AG_SOUND, -1, 25, 200, 100, 25, 10, 120, 40, false, 0, 0},
    {"busy", "Busier streets", AG_AREA, -1, 110, 400, 200, 10, 20, 200, 60, false, 0, 0},
    {"quiet", "Quieter streets", AG_AREA, -1, 0, 90, 30, 10, 20, 200, 60, false, 0, 0},
};
// The colours of a light. Their names stand in a file as well.
struct Hue {
  const char *key, *name;
  vec3 c;
};
static const Hue HUES[] = {{"warm", "Warm white", {1.f, .80f, .52f}}, {"white", "White", {.95f, .97f, 1.f}},     {"sodium", "Street lamp", {1.f, .57f, .24f}},
                           {"red", "Red", {1.f, .13f, .09f}},         {"green", "Green", {.16f, 1.f, .30f}},     {"blue", "Blue", {.16f, .34f, 1.f}},
                           {"pink", "Pink", {1.f, .20f, .62f}},       {"violet", "Violet", {.52f, .20f, 1.f}},   {"teal", "Teal", {.12f, .85f, .85f}}};
static const int HUE_N = sizeof HUES / sizeof *HUES;
static int ambientFind(const std::string &key) {
  for (int i = 0; i < AM_N; i++)
    if (key == AMBIENTS[i].key) return i;
  return -1;
}
// Whether the clock is between two full hours. They may lie on both sides of midnight; the same twice means always.
static bool openAt(int from, int to, float h) { return from == to || (from < to ? h >= from && h < to : h >= from || h < to); }
// What the clock says for effects at this screen: below 0 as in the game. Somebody who builds has perhaps stopped it at another hour, and with the tool for
// these in
// hand he sees all of them (ANY_HOUR), or he could not work by day on what begins at night.
static constexpr float ANY_HOUR = 99;
static float gAmbientHour = -1;
static bool shownAt(int from, int to) { return gAmbientHour == ANY_HOUR || openAt(from, to, gAmbientHour < 0 ? gEnv.hour : gAmbientHour); }
inline bool Emitter::now() const { return !id || shownAt(from, to); }
