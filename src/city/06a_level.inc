// ---- levels: what somebody has added to a city, or taken out of it ------------
// A level is a list of edits, sorted by number, and a text file with a line for each. It can come from anybody, so every value has limits and a file that is
// damaged is refused as a whole. The rules for changing one are in 09_level_edits.inc.
#define GRIDLOCK_LEVELS 1  // for a harness that has to fit older versions as well
enum EditKind {
  ED_PIECE,
  ED_PROP,
  ED_PICK,
  ED_TAPE,
  ED_HIDE,
  ED_HIDE_PICK,
  ED_HIDE_TAPE,
  ED_GIVER,
  ED_PLACE,
  ED_JOB,
  ED_CALL,
  ED_MADE,
  ED_STAGE,
  ED_STOP,
  ED_HOUSE,
  ED_JUMP,
  ED_DECAL,
  ED_SHAPE,
  ED_OBJECT,
  ED_STAND,
  ED_AMBIENT,
  ED_HIDE_AMBIENT,
  ED_KINDS
};
// ED_GIVER to ED_CALL change jobs that the city has: where somebody stands who gives one, where it leads, its terms, and what he says when he calls. ED_MADE to
// ED_STOP are jobs that the city does not have: the job, a stage of it, and a further place of a stage.
// ED_HOUSE changes a building that the city has, or takes it away: 06b_houses.inc.
// ED_JUMP is a stunt jump: p and yaw say where and which way one takes off, size.x how far it goes, size.y how much higher it ends, text its name.
// ED_DECAL sticks to a surface: p is its middle there, out where that faces, yaw its turn on it, size.x and size.y width and height: 05i_decals.inc.
// ED_SHAPE is a body out of an outline and a profile: 05f_shapes.inc. ED_OBJECT is a name for several of them: those with its number as `of` are its parts, stand
// nowhere themselves, and count their place from its middle. ED_STAND is a copy of it (of) that stands somewhere, as often as somebody likes.
// ED_AMBIENT makes a place alive: what is an AmbientKind of 05g_ambient.inc, with amount, radius, car, from, to and hue. ED_HIDE_AMBIENT switches off an
// effect that the city has: what it is, and p where exactly.
enum PieceKind { PC_KICKER, PC_QUARTER, PC_BLOCK, PC_RAIL, PC_WALL, PC_DECK, PC_BARRIER, PC_N };
// What can be built, for +x at yaw 0 like all street furniture. size: length along x, height, width along z, each with its smallest and largest value.
struct PieceDef {
  const char *key, *name;
  vec3 size, lo, hi;
};
static const PieceDef PIECES[PC_N] = {
    {"kicker", "Launch ramp", {2.6f, 1, 1.8f}, {1, .2f, .8f}, {12, 5, 10}},     {"quarter", "Quarter pipe", {2.4f, 1.8f, 4}, {1.2f, .8f, 1.5f}, {6, 4.5f, 16}},
    {"block", "Ledge", {4, .5f, 1}, {.4f, .1f, .4f}, {16, 6, 16}},              {"rail", "Handrail", {5, .6f, .08f}, {1, .2f, .08f}, {16, 2, .08f}},
    {"wall", "Wall", {5, 3, .3f}, {.5f, .5f, .2f}, {16, 12, 4}},                {"deck", "Wooden deck", {4, .2f, 4}, {1, .1f, 1}, {16, .6f, 16}},
    {"barrier", "Concrete barrier", {3, .8f, .6f}, {1, .8f, .6f}, {8, .8f, .6f}}};
// Names of props in a file: they must never change. Signals belong to the crossings and a toll arm to its booth; those stay as they are.
static const char *const PROP_KEY[PR_COUNT] = {"lamp",    "",         "hydrant", "mailbox", "newsbox", "trash",    "phone",  "meter",   "cone",  "sawhorse", "bench",
                                               "tree",    "tree2",    "tree3",   "shelter", "dumpster", "jersey",  "bikerack", "hotdog", "aframe", "garbage", "signpost",
                                               "",        "",         "newsbox2", "newsbox3", "newsbox4", "scaffold", "newsstand", "cart", "planter", ""};
static const int PICK_KINDS = 8;  // as in PickKind of 17_places, which has a check for it; a tape has a line of its own
static const char *const PICK_KEY[PICK_KINDS] = {"", "food", "armor", "bat", "pistol", "smg", "bribe", "cash"};

// What a building can be made into, in the order of CityPlan::Use, with its name in a file, which must never change, and how many floors it may have above the
// ground floor; 0: that is not a matter of choice. Without a key nobody can choose it. cities: a bit for each it suits. small: it can stand on a narrow lot.
struct HouseUse {
  const char *key, *name;
  int least, most, cities;
  bool small;
};
static const HouseUse HOUSE_USE[] = {{"tenement", "Tenement", 1, 8, 3, true},     {"brownstone", "Brownstone", 1, 6, 1, true},   {"loft", "Loft building", 1, 24, 3, false},
                                     {"prewar", "Old apartments", 2, 30, 1, false}, {"postwar", "New apartments", 2, 48, 3, false}, {"hotel", "Hotel", 2, 50, 3, false},
                                     {"office", "Offices", 2, 60, 3, false},      {"slab", "Glass tower", 2, 60, 3, false},      {"theatre", "Theatre", 1, 5, 1, false},
                                     {"garage", "Garage", 1, 9, 1, false},        {"bank", "Bank", 1, 6, 1, false},              {"shops", "Shops", 0, 3, 3, true},
                                     {"", "Building site", 0, 0, 0, false},       {"", "Parking lot", 0, 0, 0, false},           {"park", "Pocket park", 0, 0, 1, false},
                                     {"workshop", "Workshop", 0, 4, 1, false},    {"fire", "Firehouse", 1, 4, 1, false},         {"empty", "Empty lot", 0, 0, 3, true}};
static const int HOUSE_USES = sizeof HOUSE_USE / sizeof *HOUSE_USE;
static_assert(HOUSE_USES == CityPlan::US_EMPTY + 1, "every kind of building needs a line");

struct Edit {
  int id = 0;
  EditKind kind = ED_PIECE;
  int what = 0;  // PieceKind, PropKind or PickKind; for ED_HIDE_PICK and ED_HIDE_TAPE the number of the one that is gone; a job or a place as in JobKeys
  vec3 p;        // the ground under its middle; of a hidden prop where it stood
  float yaw = 0;
  vec3 size{};                        // pieces and jumps only
  int price = 0, back = 120, sum = 0;  // pickups: what it costs, seconds until it is there again, what cash is worth
  int pay = -1, needs = -1;  // ED_JOB; -1: as in the city. needs: a bit for each job that must be done before
  bool closed = false;       // it is not offered at all
  std::string text;          // the name of a job, or a call; empty: as in the city
  // ED_MADE uses pay and needs too; after: up to four new jobs that must be done before.
  // ED_STAGE and ED_STOP: whose they are, and in which order. car, who: as in CAR_KEY and CAST_KEY, -1: nobody. time: seconds, 0: as long as he likes
  int after[AFTER] = {}, of = 0, order = 0, car = -1, who = -1, time = 0, amount = 0;
  float radius = 0;
  // ED_HOUSE: what is its name as in Houses, p where it stands in the city as it was made. use: as in CityPlan::Use, floors: above the ground floor, wall: its
  // colour; -1: as in the city. in: metres that its front, back, left and right wall are moved inwards, seen from the street; below 0: outwards
  int use = -1, floors = -1, wall = -1;
  float in[4] = {};
  // ED_DECAL, with text for letters of his own. ink: colour, -1: it has its own. wear, fade: 0 to 100; 100 is all there. edge: as in EDGE_KEY
  vec3 out{};
  int ink = -1, wear = 0, fade = 100, edge = 0;
  // ED_SHAPE. reach and solids are worked out by Level::check, and say nothing of their own: half its length and width where it is widest, and how many pieces
  // it is made of.
  Shape shape;
  vec2 reach;
  int solids = 0, fronts = 0;
  // ED_STAND: worked out from its parts by Level::fit, reach and solids too. low, high: how far below and above p it reaches; things: how many parts there are.
  float low = 0, high = 0;
  int things = 1;
  bool part() const { return kind == ED_SHAPE && of; }  // of an object
  bool locked = false;  // ED_SHAPE that is no part, and ED_STAND: it stays as it is until somebody takes the lock off: Level::shut
  bool placed() const { return kind != ED_OBJECT && !part(); }  // it has a place of its own in the city
  int from = 0, to = 0, hue = 0;  // ED_AMBIENT: hours, the same twice: always; the colour of a light as in HUES
  bool hides() const { return kind >= ED_HIDE && kind <= ED_HIDE_TAPE; }
  bool jobs() const { return kind >= ED_GIVER && kind <= ED_CALL; }
  bool ofCity() const;  // the same, but not the call for a new job
  bool made() const { return kind >= ED_MADE && kind <= ED_STOP; }
  bool ambient() const { return kind == ED_AMBIENT || kind == ED_HIDE_AMBIENT; }
  bool solid() const { return kind == ED_PIECE || kind == ED_PROP || (kind == ED_SHAPE && !of) || kind == ED_STAND; }
  bool operator==(const Edit &o) const {
    auto same = [](vec3 a, vec3 b) { return a.x == b.x && a.y == b.y && a.z == b.z; };
    return id == o.id && kind == o.kind && what == o.what && same(p, o.p) && yaw == o.yaw && locked == o.locked && same(size, o.size) && price == o.price && back == o.back &&
           sum == o.sum && pay == o.pay && needs == o.needs && closed == o.closed && text == o.text && std::equal(after, after + AFTER, o.after) &&
           of == o.of && order == o.order && car == o.car && who == o.who && time == o.time && amount == o.amount && radius == o.radius &&
           use == o.use && floors == o.floors && wall == o.wall && std::equal(in, in + 4, o.in) && shape == o.shape &&
           same(out, o.out) && ink == o.ink && wear == o.wear && fade == o.fade && edge == o.edge && from == o.from && to == o.to && hue == o.hue;
  }
  // Its box: middle on the ground, half length and width, from where to where it reaches. Leaning parts of a prop do not count.
  struct Box {
    vec3 p;
    float hx, hz, y0, y1;
  };
  Box box() const {
    if (kind == ED_PICK || kind == ED_TAPE) return {p, .4f, .4f, p.y, p.y + 1.3f};  // it floats there
    if (kind == ED_GIVER || kind == ED_MADE) return {p, .4f, .4f, p.y, p.y + 1.9f};
    if (kind == ED_SHAPE) return {p, reach.x, reach.y, p.y, p.y + size.y};
    if (kind == ED_STAND) return {p, reach.x, reach.y, p.y + low, p.y + high};
    if (jobs() || made() || kind == ED_JUMP) return {p, 1, 1, p.y, p.y + 1.6f};
    if (kind == ED_DECAL) {
      const vec3 r = DecalFrame(p, out, yaw).reach(size.x, size.y);
      return {p, std::max(r.x, .05f), std::max(r.z, .05f), p.y - r.y, p.y + r.y};
    }
    if (ambient()) return {p, .25f, .25f, p.y, p.y + 1};  // the post that the editor shows for it
    if (kind != ED_PIECE) {
      const PropDef &d = PROPS[kind == ED_PROP || kind == ED_HIDE ? what : PR_CONE];
      return {p, d.r, d.r, p.y, p.y + d.h};
    }
    if (what == PC_QUARTER) return {p + yawDir(yaw) * QUARTER_DECK, size.x * .5f + QUARTER_DECK, size.z * .5f, p.y, p.y + size.y};
    return {p, size.x * .5f, size.z * .5f, p.y, p.y + size.y};
  }
  static constexpr float QUARTER_DECK = .6f;  // half of the platform behind its lip
};

struct Level {
  static const int LINE = 400;  // letters in a line of its file
  static const int BLOCK = 6000;   // of all lines of one shape together, which travel as one: ChangeS
  static const int FRONTS_CELL = 96;  // fronts, and sides with windows, in one tile: as much to draw as one more block of the city
  static const int EXTRAS = 2500;  // lines about the sides of shapes, in all
  static const int MOST = 4000, CELL = 400, FINDS = 200, OWN = 1000, LAST = 1000000000;  // edits in all, solid ones in one tile, pickups and tapes each; numbers start
                                                                                       // at OWN, because lower ones are the city's
  static const int JUMPS_MOST = 60;
  static const int DECALS_MOST = 600, DECALS_CELL = 120;  // in all, and in one tile
  static const int SHAPES = 1500, SOLIDS = 2000;  // shapes in all, and the pieces of those in one tile: whoever walks there asks each of those nearby
  static const int PARTS = 30;      // of one object
  static constexpr float FAR_ = 40;  // so far from its middle a part may be
  // in all, in a tile, per cent of effects in a tile, and of some kinds
  static const int AMBIENT_MOST = 200, AMBIENT_CELL = 16, AMBIENT_SHARE = 1600, LIGHTS_MOST = 40, FLOCKS_MOST = 12, PEOPLE_MOST = 24, CARS_MOST = 40,
      AREAS_MOST = 20;
  static constexpr float TILE = 64;
  bool on = false;
  uint64_t id = 0;  // drawn once: finds are saved under it
  std::string name;
  int city = NEW_YORK, next = OWN;  // city: a City. next: the next free number. One is never used again
  uint64_t map = 0;                 // for OWN_MAP: the id of the map that it lies on
  std::vector<Edit> list;
  std::vector<std::string> other;  // lines of a kind this version does not know, kept as they are
  int version = 0;                 // changes with every edit

  const Edit *find(int id) const {
    const auto i = std::lower_bound(list.begin(), list.end(), id, [](const Edit &e, int k) { return e.id < k; });
    return i != list.end() && i->id == id ? &*i : nullptr;
  }
  void set(const Edit &e) {
    const auto i = std::lower_bound(list.begin(), list.end(), e.id, [](const Edit &q, int k) { return q.id < k; });
    if (i != list.end() && i->id == e.id)
      *i = e;
    else
      list.insert(i, e);
    refit(e);
    version++;
  }
  void unset(int id) {
    const Edit *q = find(id);
    const Edit old = q ? *q : Edit();
    list.erase(std::remove_if(list.begin(), list.end(), [&](const Edit &e) { return e.id == id; }), list.end());
    refit(old);
    version++;
  }

  // ---- objects ----
  std::vector<const Edit *> pieces(int object) const {  // the parts of it
    std::vector<const Edit *> o;
    for (const Edit &q : list)
      if (q.part() && q.of == object) o.push_back(&q);
    return o;
  }
  // A part as it stands with that copy, and back.
  static Edit placed(const Edit &stand, const Edit &part) {
    Edit o = part;
    const vec3 f = yawDir(stand.yaw), r{-f.z, 0, f.x};
    o.p = stand.p + f * part.p.x + r * part.p.z + vec3{0, part.p.y, 0};
    o.yaw = stand.yaw + part.yaw;
    o.of = 0;
    return o;
  }
  static Edit inside(const Edit &stand, const Edit &shape) {
    Edit o = shape;
    const vec3 f = yawDir(stand.yaw), r{-f.z, 0, f.x}, d = shape.p - stand.p;
    o.p = {dot(d, f), d.y, dot(d, r)};
    o.yaw = shape.yaw - stand.yaw;
    o.of = stand.of;
    return o;
  }
  // How large a copy is, and what it counts for.
  void fit(Edit &e) const {
    if (e.kind == ED_STAND) fit(e, pieces(e.of));
  }
  static void fit(Edit &e, const std::vector<const Edit *> &all) {
    e.reach = {0, 0}, e.low = e.high = 0, e.solids = e.fronts = 0, e.things = (int)all.size();
    for (const Edit *q : all) {
      const float c = fabsf(cosf(q->yaw)), s = fabsf(sinf(q->yaw));
      e.reach.x = std::max(e.reach.x, fabsf(q->p.x) + q->reach.x * c + q->reach.y * s);
      e.reach.y = std::max(e.reach.y, fabsf(q->p.z) + q->reach.x * s + q->reach.y * c);
      e.low = q == all[0] ? q->p.y : std::min(e.low, q->p.y), e.high = std::max(e.high, q->p.y + q->size.y);
      e.solids += q->solids, e.fronts += q->fronts;
    }
  }
  // Why nobody may change this as it is now, or nullptr. A copy that is locked protects what it is made of too, or one could reshape it through another copy.
  const char *shut(const Edit &e) const {
    if (e.locked) return "it is locked";
    const int of = e.kind == ED_OBJECT ? e.id : e.part() ? e.of : 0;
    return of && std::any_of(list.begin(), list.end(), [&](const Edit &q) { return q.kind == ED_STAND && q.of == of && q.locked; }) ? "a copy of it is locked" : nullptr;
  }
  static bool alone(Edit a, const Edit &b) {  // whether they differ in nothing but the lock
    a.locked = b.locked;
    return a == b;
  }
  void refit(const Edit &now) {  // that has come, gone or changed
    const int id = now.kind == ED_OBJECT ? now.id : now.part() || now.kind == ED_STAND ? now.of : 0;
    if (!id) return;
    const auto all = pieces(id);
    for (Edit &q : list)
      if (q.kind == ED_STAND && q.of == id) fit(q, all);
  }
  // Every body that stands in the city, a copy of an object as its parts, each with the number of the copy.
  template <class F>
  void bodies(F f) const {
    std::unordered_map<int, std::vector<const Edit *>> part;
    for (const Edit &q : list)
      if (q.part()) part[q.of].push_back(&q);
    for (const Edit &q : list)
      if (q.kind == ED_STAND)
        for (const Edit *k : part[q.of]) {
          Edit o = placed(q, *k);
          o.id = q.id;
          f(o);
        }
      else if (q.solid())
        f(q);
  }
  // What a tile is to be built from: whoever builds it must not ask the level any more.
  std::vector<Edit> unfolded(const std::vector<Edit> &v) const {
    std::vector<Edit> o;
    for (const Edit &e : v)
      if (e.kind == ED_STAND)
        for (const Edit *k : pieces(e.of)) o.push_back(placed(e, *k));
      else
        o.push_back(e);
    return o;
  }
  static int cell(vec3 p) { return (int)floorf((p.z + 1480) / TILE) * 64 + (int)floorf((p.x + 2060) / TILE); }

  // ---- limits ----
  // Brings a value to the thousandths that a file keeps, so that a level reads back exactly as it was.
  static float neat(float v) { return roundf(v * 1000) / 1000 + 0.f; }
  static vec3 neat(vec3 v) { return {neat(v.x), neat(v.y), neat(v.z)}; }
  // Rounds an edit and says what is wrong with it, or nullptr.
  static const char *check(Edit &e) {
    if (!(fabsf(e.p.x) < 1e4f && fabsf(e.p.y) < 1e4f && fabsf(e.p.z) < 1e4f && fabsf(e.yaw) < 1e4f)) return "it is nowhere";
    if (!(fabsf(e.size.x) < 1e4f && fabsf(e.size.y) < 1e4f && fabsf(e.size.z) < 1e4f)) return "it has no size";
    e.p = neat(e.p);
    e.yaw = clampf(neat(e.yaw - TAU * roundf(e.yaw / TAU)), -3.141f, 3.141f);  // half a turn, rounded up, would come back as another number
    e.size = neat(e.size);
    const bool place = e.kind != ED_HIDE_PICK && e.kind != ED_HIDE_TAPE && e.kind != ED_JOB && e.kind != ED_CALL && e.kind != ED_OBJECT;
    if ((e.kind == ED_SHAPE && e.of) || e.kind == ED_STAND)
      if (e.of < OWN || e.of >= LAST || e.of == e.id) return "it belongs to nothing";
    if (e.part() && !(fabsf(e.p.x) <= FAR_ && fabsf(e.p.z) <= FAR_ && fabsf(e.p.y) <= FAR_)) return "it is too far from the rest of it";
    if (place && !(e.p.x > -2040 && e.p.x < 2016 && e.p.z > -1460 && e.p.z < 1220 && e.p.y > -30 && e.p.y < 400)) return "it is outside the city";
    if (e.kind != ED_STAND && (e.kind != ED_SHAPE || e.of)) e.locked = false;
    if (e.ambient()) return checkAmbient(e);
    e.from = e.to = e.hue = 0;
    if (e.kind == ED_PIECE) {
      if (e.what < 0 || e.what >= PC_N) return "there is no such piece";
      const PieceDef &d = PIECES[e.what];
      auto in = [](float v, float a, float b) { return v >= a - .0005f && v <= b + .0005f; };
      if (!in(e.size.x, d.lo.x, d.hi.x) || !in(e.size.y, d.lo.y, d.hi.y) || !in(e.size.z, d.lo.z, d.hi.z)) return "it is too large or too small";
      if (e.what == PC_QUARTER && e.size.y > e.size.x * .95f) return "it is too steep";  // the curve would lean over
    } else if (e.kind == ED_JUMP) {
      if (!(e.size.x >= 3 && e.size.x <= 300 && fabsf(e.size.y) <= 150)) return "nobody jumps like that";
      e.size.z = 0;
    } else if (e.kind == ED_DECAL) {
      e.size.z = 0;  // the rest: checkDecal
    } else if (e.kind != ED_SHAPE)
      e.size = {};
    if ((e.kind == ED_PROP || e.kind == ED_HIDE) && (e.what < 0 || e.what >= PR_COUNT || !*PROP_KEY[e.what])) return "there is no such thing";
    if (e.kind == ED_PICK) {
      if (e.what < 0 || e.what >= PICK_KINDS || !*PICK_KEY[e.what]) return "there is no such pickup";
      if (e.price < 0 || e.price > 100000 || e.back < 5 || e.back > 86400 || e.sum < 0 || e.sum > 100000) return "its numbers are out of range";
    } else {
      const Edit n;
      e.price = n.price, e.back = n.back, e.sum = n.sum;
    }
    if (e.ofCity() && !(e.kind == ED_PLACE ? JobKeys::place(e.what) : JobKeys::job(e.what))) return "there is no such job or place";
    if (e.kind == ED_JOB) {
      const bool mel = JobKeys::melbourne(e.what, false);
      if (e.pay < -1 || e.pay > 1000000) return "its numbers are out of range";
      if (e.needs < -1 || e.needs >= 1 << (mel ? JobKeys::MEL_N : JobKeys::NY_N)) return "it needs a job that does not exist";
      if (e.needs >= 0 && e.needs >> (mel ? e.what - JobKeys::MEL : e.what) & 1) return "it cannot need itself";
      e.text = plain(e.text);
    } else if (e.kind == ED_MADE) {
      if (e.pay < 0 || e.pay > 1000000 || e.needs < 0 || e.needs >= 1 << JobKeys::NY_N) return "its numbers are out of range";
      if (e.who < 1 || e.who >= CAST_KEYS) return "nobody gives it";
      std::sort(e.after, e.after + AFTER);
      for (int i = 0; i < AFTER; i++)
        if (e.after[i] && (e.after[i] < OWN || e.after[i] >= LAST || e.after[i] == e.id || (i && e.after[i] == e.after[i - 1])))
          return "it needs a job that does not exist";
      e.text = plain(e.text);
      if (e.text.empty()) return "it has no name";
    } else {
      e.pay = e.needs = -1, e.closed = false;
      e.text = e.kind == ED_CALL || e.kind == ED_STAGE ? spoken(e.text) : e.kind == ED_JUMP || e.kind == ED_OBJECT ? plain(e.text) :
               e.kind == ED_DECAL ? e.text : "";
      if ((e.kind == ED_JUMP || e.kind == ED_OBJECT) && e.text.empty()) return "it has no name";
      if (e.kind == ED_CALL && e.text.empty()) return "nothing is said";
    }
    if (const char *no = checkStage(e)) return no;
    if (const char *no = checkHouse(e)) return no;
    if (const char *no = checkDecal(e)) return no;
    if (const char *no = checkShape(e)) return no;
    if (!place) {
      if (!e.jobs() && (e.what < 0 || e.what >= 64)) return "there is no such find";
      e.p = {};
    } else if (e.kind == ED_TAPE || e.kind == ED_JUMP || e.kind == ED_SHAPE || e.kind == ED_STAND)
      e.what = 0;
    if (e.kind == ED_OBJECT) e.what = 0;
    if (!e.solid() && !e.part() && e.kind != ED_PICK && e.kind != ED_GIVER && e.kind != ED_MADE && e.kind != ED_STAGE && e.kind != ED_JUMP && e.kind != ED_DECAL)
      e.yaw = 0;
    return nullptr;
  }
  // The rest of it for jobs that a level adds: what a kind of stage has no use for is put back.
  static const char *checkStage(Edit &e) {
    if (e.kind != ED_MADE) std::fill(e.after, e.after + AFTER, 0);
    const Edit n;
    if (e.kind == ED_SHAPE || e.kind == ED_STAND)
      e.order = 0;
    else if (e.kind != ED_STAGE && e.kind != ED_STOP)
      e.of = e.order = 0;
    else if (e.of < OWN || e.of >= LAST || e.order < 1 || e.order > 1000000)
      return "it belongs to nothing";
    if (e.kind != ED_STAGE) {
      if (e.kind != ED_MADE) e.who = n.who;
      if (e.made()) e.what = 0;
      e.car = n.car, e.time = n.time, e.amount = n.amount, e.radius = n.radius;
      return nullptr;
    }
    if (e.what < 0 || e.what >= SG_N) return "there is no such stage";
    const StageDef &d = STAGES[e.what];
    if (e.amount < d.lo || e.amount > d.hi || e.time < 0 || e.time > 3600 || (e.time && e.time < 5)) return "its numbers are out of range";
    if (!(e.radius >= 0 && e.radius <= 200)) return "its numbers are out of range";
    const bool round = e.what == SG_GO || e.what == SG_DRIVE || e.what == SG_TRICKS;
    e.radius = !round ? 0 : e.radius < 1 ? d.radius : neat(e.radius);
    const bool car = e.what == SG_CAR || e.what == SG_CHASE, who = e.what == SG_SAY || e.what == SG_FETCH;
    if (car ? e.car < 0 || e.car >= CAR_KEYS : false) return "there is no such car";
    if (e.what == SG_CHASE && e.car >= 11) return "a chase needs a car";  // they do not lose their riders by being rammed
    if (!car) e.car = n.car;
    if (e.who < -1 || e.who >= CAST_KEYS || (e.what == SG_SAY && e.who < 0) || (e.what == SG_FETCH && !e.who)) return "there is nobody of that name";
    if (!who) e.who = n.who;
    if (e.what == SG_SAY || e.what == SG_CAR) e.time = 0;
    if (e.what == SG_SAY && e.text.empty()) return "nothing is said";
    return nullptr;
  }
  // The jobs that its city has, and whether that has what e changes. A map that somebody has made has no jobs, pickups or tapes of its own, and its houses
  // belong to the map.
  int cityJobs() const { return city == NEW_YORK ? JobKeys::NY_N : city == MELBOURNE ? JobKeys::MEL_N : 0; }
  const char *foreign(const Edit &e) const {
    if (city == OWN_MAP)
      return e.ofCity() || e.kind == ED_HIDE_PICK || e.kind == ED_HIDE_TAPE || e.kind == ED_HOUSE ? "only New York and Melbourne have that" : nullptr;
    return e.ofCity() && JobKeys::melbourne(e.what, e.kind == ED_PLACE) != (city == MELBOURNE) ? "that job is in the other city" : nullptr;
  }
  static const char *checkHouse(Edit &e) {
    if (e.kind != ED_HOUSE) {
      const Edit n;
      e.use = n.use, e.floors = n.floors, e.wall = n.wall;
      std::fill(e.in, e.in + 4, 0.f);
      return nullptr;
    }
    if (e.what < 0 || e.what >= 1000000) return "there is no such building";
    if (e.use < -1 || e.use >= HOUSE_USES || (e.use >= 0 && !*HOUSE_USE[e.use].key)) return "there is no such kind of building";
    if (e.floors < -1 || e.floors > 99 || e.wall < -1 || e.wall > 0xffffff) return "its numbers are out of range";
    for (float &v : e.in) {
      if (!(fabsf(v) <= 100)) return "its numbers are out of range";
      v = neat(v);
    }
    if (e.use >= 0 && !HOUSE_USE[e.use].most) e.floors = e.wall = -1;
    if (e.use == CityPlan::US_EMPTY) std::fill(e.in, e.in + 4, 0.f);
    return nullptr;
  }
  static const char *checkDecal(Edit &e) {
    if (e.kind != ED_DECAL) {
      const Edit n;
      e.out = n.out, e.ink = n.ink, e.wear = n.wear, e.fade = n.fade, e.edge = n.edge;
      return nullptr;
    }
    if (e.what < 0 || e.what >= DECAL_KINDS) return "there is no such decal";
    const DecalDef &d = DECALS[e.what];
    auto in = [](float v) { return v >= Decals::LEAST - .0005f && v <= Decals::LARGEST + .0005f; };
    if (!in(e.size.x) || !in(e.size.y)) return "it is too large or too small";
    if (!(fabsf(e.out.x) < 2 && fabsf(e.out.y) < 2 && fabsf(e.out.z) < 2)) return "it faces nowhere";
    e.out = neat(e.out);
    if (fabsf(len(e.out) - 1) > .01f) return "it faces nowhere";
    if (e.ink < -1 || e.ink > 0xffffff || e.wear < 0 || e.wear > 100 || e.fade < 10 || e.fade > 100 || e.edge < 0 || e.edge >= EDGES)
      return "its numbers are out of range";
    e.ink = d.ink < 0 ? -1 : e.ink < 0 ? d.ink : e.ink;
    if (d.how != DH_TEXT) return e.edge = 0, e.text.clear(), nullptr;
    if (e.text.empty()) return "nothing is written";
    return e.text == Decals::letters(e.text) ? nullptr : "nobody can write that";
  }
  static const char *checkShape(Edit &e) {
    if (e.kind != ED_STAND) e.reach = {}, e.solids = e.fronts = 0, e.low = e.high = 0, e.things = 1;  // of a copy only the level knows them: fit
    if (e.kind != ED_SHAPE) {
      e.shape = Shape();
      return nullptr;
    }
    Shape &s = e.shape;
    if (s.look < 0 || s.look >= SHAPE_LOOK_N || s.colour < 0 || s.colour > 0xffffff) return "there is no such look";
    ShapeBody b;
    if (const char *no = b.make(s, e.size)) return no;
    s.tidy();
    if (plan(s).size() > PLAN) return "it has too many curved corners";  // for a line
    if (const char *no = s.sort()) return no;
    if (const char *no = b.fronts(s)) return no;
    std::vector<Solid> o;
    b.solids({0, 0, 0}, 0, 0, o);
    if (o.size() > ShapeBody::SOLIDS) return "it has too many curved corners";
    e.reach = {neat((float)b.hx), neat((float)b.hz)};
    e.solids = (int)o.size(), e.fronts = (int)(s.fronts.size() + s.above.size());
    for (const WallFront &q : s.fronts) e.solids += q.def().solids;
    return nullptr;
  }
  // Only what counts for its kind is kept.
  static const char *checkAmbient(Edit &e) {
    if (e.what < 0 || e.what >= AM_N) return "there is no such thing";
    const AmbientDef &d = AMBIENTS[e.what];
    Edit o;
    o.id = e.id, o.kind = e.kind, o.what = e.what, o.p = e.p;
    if (e.kind == ED_HIDE_AMBIENT) {
      if (!cityHas(e.what)) return "the city has none of these";
      return e = o, nullptr;
    }
    if (d.hi && (e.amount < d.lo || e.amount > d.hi)) return "its numbers are out of range";
    if (d.most > 0 && !(e.radius >= d.least - .0005f && e.radius <= d.most + .0005f)) return "its numbers are out of range";
    if (e.from < 0 || e.from > 24 || e.to < 0 || e.to > 24) return "there is no such hour";
    if (e.what == AM_LIGHT && (e.hue < 0 || e.hue >= HUE_N)) return "there is no such colour";
    if (e.what == AM_CAR && (e.car < 0 || e.car >= CAR_KEYS)) return "there is no such car";
    if (d.turns) o.yaw = e.yaw;
    if (d.hi) o.amount = e.amount;
    if (d.most > 0) o.radius = clampf(neat(e.radius), d.least, d.most);
    if (e.what == AM_LIGHT) o.hue = e.hue;
    if (e.what == AM_CAR) o.car = e.car;
    o.from = e.from % 24, o.to = e.to % 24;
    if (o.from == o.to) o.from = o.to = 0;
    e = o;
    return nullptr;
  }
  static bool cityHas(int what) { return what == AM_STEAM || what == AM_FOUNTAIN || what == AM_HYDRANT; }  // effects that stand by themselves in a city
  // Everybody shares the particles, people and vehicles, so there is only so much of each. Counts one more and says what there is too much of.
  struct AmbientSum {
    int all = 0, hidden = 0, lights = 0, flocks = 0, people = 0, cars = 0, areas = 0;
    std::unordered_map<int, std::pair<int, int>> cells;  // how many, and per cent of particles
    const char *add(const Edit &e) {
      if (!e.ambient()) return nullptr;
      if (e.kind == ED_HIDE_AMBIENT) return ++hidden > FINDS ? "there are too many of these" : nullptr;
      const AmbientDef &d = AMBIENTS[e.what];
      auto &c = cells[cell(e.p)];
      if (++all > AMBIENT_MOST) return "there are too many of these";
      if (++c.first > AMBIENT_CELL) return "too much of this is here already";
      if (d.group == AG_EFFECT && e.what != AM_LIGHT && (c.second += d.hi ? e.amount : 100) > AMBIENT_SHARE) return "too much of this is here already";
      if (e.what == AM_LIGHT && ++lights > LIGHTS_MOST) return "there are too many lights";
      if (e.what == AM_PIGEONS && ++flocks > FLOCKS_MOST) return "there are too many flocks";
      if (e.what >= AM_TALK && e.what <= AM_DANCE && (people += e.amount) > PEOPLE_MOST) return "there are too many people";
      if (e.what == AM_CAR && ++cars > CARS_MOST) return "there are too many cars";
      if (d.group == AG_AREA && ++areas > AREAS_MOST) return "there are too many of these";
      return nullptr;
    }
  };
  // Whether nobody could say which of two jumps he has made.
  static bool alike(const Edit &a, const Edit &b) {
    return a.kind == ED_JUMP && b.kind == ED_JUMP && len(a.p - b.p) < 3 && dot(yawDir(a.yaw), yawDir(b.yaw)) > .72f;
  }
  // Whether e belongs to something that is there and has room for it, besides itself.
  const char *belongs(const Edit &e) const {
    if (e.kind == ED_CALL && e.what >= OWN) {
      const Edit *j = find(e.what);
      return j && j->kind == ED_MADE ? nullptr : "there is no such job";
    }
    if (e.kind == ED_MADE && std::count_if(list.begin(), list.end(), [&](const Edit &q) { return q.kind == ED_MADE && q.id != e.id; }) >= JOBS_MOST)
      return "there are too many new jobs";
    if (e.kind == ED_STAGE || e.kind == ED_STOP) {
      const Edit *j = find(e.of);
      if (!j || j->kind != (e.kind == ED_STAGE ? ED_MADE : ED_STAGE)) return "it belongs to nothing";
      const int most = e.kind == ED_STAGE ? STAGES_MOST : STAGES[j->what].stops;
      if (std::count_if(list.begin(), list.end(), [&](const Edit &q) { return q.kind == e.kind && q.of == e.of && q.id != e.id; }) >= most)
        return most ? "there are too many of these" : "that stage has one place only";
    }
    if (e.part() || e.kind == ED_STAND) {
      const Edit *j = find(e.of);
      if (!j || j->kind != ED_OBJECT) return "it belongs to nothing";
      const int n = (int)std::count_if(list.begin(), list.end(), [&](const Edit &q) { return q.part() && q.of == e.of && q.id != e.id; });
      if (e.part() && n >= PARTS) return "an object has 30 parts at most";
      if (e.kind == ED_STAND && !n) return "there is nothing in it";
    }
    return nullptr;
  }
  // What goes with e when it goes: the call and the stages of a job, the stops of a stage, the parts and the copies of an object.
  std::vector<int> with(int id) const {
    std::vector<int> o = {id};
    for (size_t i = 0; i < o.size(); i++)
      for (const Edit &q : list)
        if (((q.kind == ED_STAGE || q.kind == ED_STOP || q.kind == ED_STAND || q.part()) && q.of == o[i]) || (q.kind == ED_CALL && q.what == o[i])) o.push_back(q.id);
    return o;
  }
  // The stages of a job, or the stops of a stage, in their order.
  std::vector<const Edit *> parts(int of) const {
    std::vector<const Edit *> o;
    for (const Edit &q : list)
      if ((q.kind == ED_STAGE || q.kind == ED_STOP) && q.of == of) o.push_back(&q);
    std::stable_sort(o.begin(), o.end(), [](const Edit *a, const Edit *b) { return a->order < b->order; });
    return o;
  }
  // Whether e fits in beside the others, one of which it may replace.
  const char *room(const Edit &e_) const {
    Edit e = e_;
    fit(e);
    if (const char *no = foreign(e)) return no;
    if (const char *no = belongs(e)) return no;
    if (const Edit *old = find(e.id); old && (old->kind != e.kind || (e.made() && old->of != e.of) || (e.kind == ED_STAGE && old->what != e.what)))
      return "it is something else";
    if (e.kind == ED_MADE && e.needs >> cityJobs()) return "it needs a job that does not exist";
    int all = 0, near = 0, same = 0, stuck = 0, solids = e.solids, extras = e.shape.extras(), fronts = e.fronts;
    for (const Edit &q : list) {
      if (q.id == e.id) continue;
      if ((e.jobs() || e.kind == ED_HOUSE) && q.kind == e.kind && q.what == e.what) return "the level changes that already";
      if (alike(e, q)) return "there is a jump here already";
      all++;
      same += q.kind == e.kind;
      extras += q.shape.extras();
      if (q.solid() && e.solid() && cell(q.p) == cell(e.p)) near += q.things, solids += q.solids, fronts += q.fronts;
      stuck += q.kind == ED_DECAL && e.kind == ED_DECAL && cell(q.p) == cell(e.p);
    }
    if (all >= MOST) return "the level is full";
    if (near + e.things > CELL || (e.solids && solids > SOLIDS)) return "too much stands here already";
    if (e.fronts && fronts > FRONTS_CELL) return "there are too many shop fronts and rows of windows here already";
    if (e.part()) {  // it counts wherever a copy stands
      const Edit *old = find(e.id);
      const bool had = old && old->part() && old->of == e.of;
      std::unordered_map<int, std::array<int, 4>> in;  // copies, things, solids and fronts of a tile
      for (const Edit &q : list)
        if (q.solid() && q.id != e.id) {
          auto &c = in[cell(q.p)];
          c[0] += q.kind == ED_STAND && q.of == e.of, c[1] += q.things, c[2] += q.solids, c[3] += q.fronts;
        }
      for (const auto &c : in)
        if (c.second[0] && (c.second[1] + c.second[0] * !had > CELL || c.second[2] + c.second[0] * (e.solids - (had ? old->solids : 0)) > SOLIDS ||
                            (e.fronts && c.second[3] + c.second[0] * (e.fronts - (had ? old->fronts : 0)) > FRONTS_CELL)))
          return "too much stands at one of its copies already";
    }
    if (e.kind == ED_OBJECT && std::any_of(list.begin(), list.end(), [&](const Edit &q) { return q.kind == ED_OBJECT && q.id != e.id && q.text == e.text; }))
      return "there is an object of that name already";
    if (e.kind == ED_SHAPE && same >= SHAPES) return "there are too many of these";
    if (e.shape.extras() && extras > EXTRAS) return "too much is on the sides of shapes already";
    if ((e.kind == ED_PICK || e.kind == ED_TAPE) && same >= FINDS) return "there are too many of these";
    if (e.kind == ED_JUMP && same >= JUMPS_MOST) return "there are too many of these";
    if (e.kind == ED_DECAL && same >= DECALS_MOST) return "there are too many of these";
    if (e.kind == ED_DECAL && stuck >= DECALS_CELL) return "too much sticks here already";
    if (e.ambient()) {
      AmbientSum sum;
      for (const Edit &q : list)
        if (q.id != e.id) sum.add(q);
      return sum.add(e);
    }
    return nullptr;
  }
  static std::string plain(const std::string &s) {  // a name that every font and file system can take
    std::string o;
    for (char c : s)
      if (o.size() < 32 && (isalnum((unsigned char)c) || (c && strchr(" '-.,!&", c))) && (c != ' ' || (!o.empty() && o.back() != ' '))) o += c;
    while (!o.empty() && o.back() == ' ') o.pop_back();
    return o;
  }

  static std::string spoken(const std::string &s) {  // what somebody says: plain letters, single spaces, not too long
    std::string o;
    for (char c : s)
      if (o.size() < 160 && c >= 32 && c < 127 && (c != ' ' || (!o.empty() && o.back() != ' '))) o += c;
    while (!o.empty() && o.back() == ' ') o.pop_back();
    return o;
  }

  // ---- the file ----
  static const int PLAN = 270;  // letters for the outline and the profile of a shape: that leaves room for the longest numbers of the rest
  static std::string plan(const Shape &s) {
    std::string o = " plan";
    if (!s.corners) o += " round";
    for (int i = 0; i < s.corners; i++) {
      const Shape::Corner &c = s.corner[i];
      o += c.b ? fmt(" %d,%d,%d", c.x, c.z, c.b) : fmt(" %d,%d", c.x, c.z);
    }
    if (s.rises) o += " rise";
    for (int i = 0; i < s.rises; i++) {
      const Shape::Rise &r = s.rise[i];
      o += r.b ? fmt(" %d,%d,%d", r.w, r.h, r.b) : fmt(" %d,%d", r.w, r.h);
    }
    return s.across ? o + " across" : o;
  }
  // What is on its sides, a line for each entry. They come after the line of the shape and name its number, as an older version keeps them: as lines that it does
  // not know.
  static std::string sideKey(int i) { return i == SIDE_ALL ? "all" : i == SIDE_TOP ? "top" : i == SIDE_UNDER ? "under" : std::to_string(i); }
  static std::string extras(const Edit &e) {
    std::string o;
    for (const TexFit &q : e.shape.skin) {
      o += fmt("\nskin of %d ", e.id) + sideKey(q.side) + fmt(" size %.3f", q.size / 1000.);
      if (q.x || q.y) o += fmt(" shift %.3f %.3f", q.x / 1000., q.y / 1000.);
      if (q.turn) o += fmt(" turn %d", q.turn);
    }
    for (const WallFront &q : e.shape.fronts) {
      o += fmt("\nfront of %d ", e.id) + sideKey(q.side) + fmt(" %s at %.3f wide %.3f high %.3f", FRONTS[q.kind].key, q.x / 1000., q.w / 1000., q.h / 1000.);
      if (q.art) o += fmt(" sign %d", q.art);
      if (q.form) o += std::string(" form ") + FORMS[q.form].key;
      if (q.look) o += fmt(" look %d", q.look);
      o += fmt(" trim %06x", q.trim);
    }
    for (const WallAbove &q : e.shape.above) {
      o += fmt("\nabove of %d ", e.id) + sideKey(q.side) + fmt(" %s from %.3f floor %.3f", ABOVES[q.kind].key, q.first / 1000., q.floor / 1000.);
      if (q.win) o += std::string(" windows ") + WINDOWS[q.win].key;
      o += std::string(" roof ") + ROOFS[q.roof].key;
      if (q.look) o += fmt(" look %d", q.look);
      o += fmt(" wall %06x trim %06x", q.wall, q.trim);
    }
    return o;
  }
  static bool extra(const std::string &k) { return k == "skin" || k == "front" || k == "above"; }  // whether a line that begins like this is one of these
  std::string cityKey() const { return city == OWN_MAP ? fmt("%016llx", (unsigned long long)map) : city == MELBOURNE ? "melbourne" : "newyork"; }
  static std::string line(const Edit &e) {
    const std::string at = fmt(" %.3f %.3f %.3f", e.p.x, e.p.y, e.p.z);
    switch (e.kind) {
      case ED_PIECE:
        return fmt("put %d %s", e.id, PIECES[e.what].key) + at + fmt(" yaw %.3f size %.3f %.3f %.3f", e.yaw, e.size.x, e.size.y, e.size.z);
      case ED_PROP:
        return fmt("put %d prop", e.id) + at + fmt(" yaw %.3f kind %s", e.yaw, PROP_KEY[e.what]);
      case ED_PICK:
        return fmt("pick %d %s", e.id, PICK_KEY[e.what]) + at + fmt(" yaw %.3f price %d back %d sum %d", e.yaw, e.price, e.back, e.sum);
      case ED_TAPE:
        return fmt("tape %d", e.id) + at;
      case ED_HIDE:
        return fmt("hide %d %s", e.id, PROP_KEY[e.what]) + at;
      case ED_HIDE_PICK:
        return fmt("hide %d pick %d", e.id, e.what);
      case ED_HIDE_TAPE:
        return fmt("hide %d tape %d", e.id, e.what);
      case ED_GIVER:
        return fmt("giver %d %s", e.id, JobKeys::key(e.what)) + at + fmt(" yaw %.3f", e.yaw);
      case ED_PLACE:
        return fmt("place %d ", e.id) + JobKeys::placeKey(e.what) + at;
      case ED_JOB: {
        std::string o = fmt("change %d %s", e.id, JobKeys::key(e.what));
        if (e.closed) o += " closed";
        if (e.pay >= 0) o += fmt(" pay %d", e.pay);
        if (e.needs >= 0) {
          std::string n;
          for (int i = 0, first = JobKeys::melbourne(e.what, false) ? JobKeys::MEL : 0; i < 12; i++)
            if (e.needs >> i & 1) n += (n.empty() ? "" : ",") + std::string(JobKeys::key(first + i));
          o += " needs " + (n.empty() ? "nothing" : n);
        }
        return e.text.empty() ? o : o + " name " + e.text;
      }
      case ED_CALL:
        return fmt("call %d %s ", e.id, e.what >= OWN ? std::to_string(e.what).c_str() : JobKeys::key(e.what)) + e.text;
      case ED_MADE: {
        std::string o = fmt("job %d giver %s", e.id, CAST_KEY[e.who]) + at + fmt(" yaw %.3f pay %d", e.yaw, e.pay), n;
        for (int i = 0; i < JobKeys::NY_N; i++)
          if (e.needs >> i & 1) n += fmt("%s%d", n.empty() ? "" : ",", i + 1);  // the jobs of a city by their place in its list
        for (int a : e.after)
          if (a) n += fmt("%s%d", n.empty() ? "" : ",", a);
        return o + (n.empty() ? "" : " needs " + n) + " name " + e.text;
      }
      case ED_STAGE: {
        std::string o = fmt("stage %d of %d at %d %s", e.id, e.of, e.order, STAGES[e.what].key) + at + fmt(" yaw %.3f", e.yaw);
        if (e.who >= 0) o += std::string(" who ") + CAST_KEY[e.who];
        if (e.car >= 0) o += std::string(" car ") + CAR_KEY[e.car];
        if (*AMOUNT[e.what]) o += fmt(" %s %d", AMOUNT[e.what], e.amount);
        if (e.radius > 0) o += fmt(" radius %.3f", e.radius);
        if (e.time) o += fmt(" time %d", e.time);
        return e.text.empty() ? o : o + " text " + e.text;
      }
      case ED_HOUSE: {
        std::string o = fmt("house %d %d", e.id, e.what) + at;
        if (e.use >= 0) o += std::string(" kind ") + HOUSE_USE[e.use].key;
        if (e.floors >= 0) o += fmt(" floors %d", e.floors);
        if (e.in[0] != 0 || e.in[1] != 0 || e.in[2] != 0 || e.in[3] != 0) o += fmt(" in %.3f %.3f %.3f %.3f", e.in[0], e.in[1], e.in[2], e.in[3]);
        return e.wall < 0 ? o : o + fmt(" wall %06x", e.wall);
      }
      case ED_STOP:
        return fmt("stop %d of %d at %d", e.id, e.of, e.order) + at;
      case ED_JUMP:
        return fmt("jump %d", e.id) + at + fmt(" yaw %.3f far %.3f fall %.3f name ", e.yaw, e.size.x, -e.size.y) + e.text;
      case ED_DECAL: {
        std::string o = fmt("decal %d %s", e.id, DECALS[e.what].key) + at;
        o += fmt(" face %.3f %.3f %.3f turn %.3f size %.3f %.3f", e.out.x, e.out.y, e.out.z, e.yaw, e.size.x, e.size.y);
        if (e.ink >= 0) o += fmt(" colour %06x", e.ink);
        if (e.wear) o += fmt(" wear %d", e.wear);
        if (e.fade < 100) o += fmt(" fade %d", e.fade);
        if (e.edge) o += std::string(" edge ") + EDGE_KEY[e.edge];
        return e.text.empty() ? o : o + " text " + e.text;
      }
      case ED_SHAPE:
        return (e.of ? fmt("shape %d of %d", e.id, e.of) : fmt("shape %d", e.id)) + at + fmt(" yaw %.3f size %.3f %.3f %.3f look %s %06x", e.yaw, e.size.x, e.size.y, e.size.z, SHAPE_LOOKS[e.shape.look].key, e.shape.colour) +
               plan(e.shape) + (e.locked ? " locked" : "") + extras(e);
      case ED_OBJECT:
        return fmt("object %d ", e.id) + e.text;
      case ED_STAND:
        return fmt("stand %d %d", e.id, e.of) + at + fmt(" yaw %.3f", e.yaw) + (e.locked ? " locked" : "");
      case ED_AMBIENT: {
        const AmbientDef &d = AMBIENTS[e.what];
        std::string o = fmt("ambient %d %s", e.id, d.key) + at;
        if (d.turns) o += fmt(" yaw %.3f", e.yaw);
        if (d.most > 0) o += fmt(" radius %.3f", e.radius);
        if (d.hi) o += fmt(" amount %d", e.amount);
        if (e.what == AM_LIGHT) o += std::string(" colour ") + HUES[e.hue].key;
        if (e.what == AM_CAR) o += std::string(" kind ") + CAR_KEY[e.car];
        return e.from == e.to ? o : o + fmt(" hours %d %d", e.from, e.to);
      }
      case ED_HIDE_AMBIENT:
        return fmt("hide-ambient %d %s", e.id, AMBIENTS[e.what].key) + at;
      default:
        break;
    }
    return "";
  }
  std::string text() const {
    std::string o = fmt("gridlock-level 1\nid %016llx\n", (unsigned long long)id) + "name " + name + "\ncity " + cityKey() + fmt("\nnext %d\n", next);
    for (const Edit &e : list) o += line(e) + "\n";
    for (const std::string &l : other) o += l + "\n";
    return o + "end\n";
  }
  // The words of a line, and numbers from them.
  struct Words {
    std::vector<std::string> w;
    size_t at = 0;
    bool ok = true;
    explicit Words(const std::string &l, size_t most = 100) {
      for (size_t i = 0; i < l.size() && w.size() < most;) {
        const size_t a = l.find_first_not_of(" \t", i);
        if (a == std::string::npos) break;
        i = std::min(l.size(), l.find_first_of(" \t", a));
        w.push_back(l.substr(a, i - a));
      }
    }
    bool more() const { return at < w.size(); }
    std::string word() { return more() ? w[at++] : (ok = false, std::string()); }
    std::string rest() {
      std::string o;
      while (more()) o += (o.empty() ? "" : " ") + w[at++];
      return o;
    }
    double number() {
      const std::string s = word();
      char *e = nullptr;
      const double v = strtod(s.c_str(), &e);
      if (s.empty() || *e || !(fabs(v) < 1e9 + 1)) return ok = false, 0;
      return v;
    }
    int whole() {
      const double v = number();
      if (v != floor(v)) ok = false;
      return ok ? (int)v : 0;
    }
    vec3 place() {
      const float x = (float)number(), y = (float)number(), z = (float)number();
      return {x, y, z};
    }
  };
  template <size_t N>
  static int index(const char *const (&key)[N], const std::string &s) {
    for (size_t i = 0; i < N; i++)
      if (!s.empty() && s == key[i]) return (int)i;
    return -1;
  }
  static bool verb(const std::string &k) {  // whether a line that begins like this is an edit
    static const char *const V[] = {"put", "pick", "tape", "hide", "giver", "place", "change", "call", "job", "stage", "stop", "house", "jump", "decal", "shape",
                                    "object", "stand", "ambient", "hide-ambient"};
    return std::any_of(std::begin(V), std::end(V), [&](const char *v) { return k == v; });
  }
  // One line alone, as other players send it. Whether it fits into the level is another question: see room.
  // A shape comes with what is on its sides, in lines of their own below it.
  static bool one(const std::string &s, Edit &e, std::string &why) {
    e = Edit();
    const size_t first = std::min(s.size(), s.find('\n'));
    Words w(s.substr(0, first));
    const std::string k = w.more() ? w.word() : "";
    if (first > LINE || s.size() > BLOCK || !verb(k) || !read(w, k, e)) return why = "it makes no sense", false;
    for (size_t i = first + 1; i < s.size();) {
      const size_t to = std::min(s.size(), s.find('\n', i));
      Words q(s.substr(i, to - i));
      const std::string v = q.more() ? q.word() : "";
      if (to - i > LINE || !extra(v) || !readExtra(q, v, e)) return why = "it makes no sense", false;
      i = to + 1;
    }
    if (const char *no = check(e)) return why = no, false;
    if (e.id < OWN || e.id >= LAST) return why = "its number makes no sense", false;
    return true;
  }
  // The numbers of a corner or of a point of the profile: two, and a third one if it is curved.
  static bool triple(const std::string &s, int16_t &a, int16_t &b, int16_t &c) {
    int v[3] = {}, n = 0;
    for (size_t i = 0; i <= s.size(); n++) {
      const size_t e = std::min(s.size(), s.find(',', i));
      Words one(s.substr(i, e - i));
      if (n > 2) return false;
      v[n] = one.whole();
      if (!one.ok || one.more() || abs(v[n]) > Shape::WIDE) return false;
      i = e + 1;
    }
    a = (int16_t)v[0], b = (int16_t)v[1], c = (int16_t)v[2];
    return n >= 2;
  }
  static bool colour(const std::string &h, int &to) {
    if (h.size() != 6 || h.find_first_not_of("0123456789abcdef") != std::string::npos) return false;
    to = (int)strtoul(h.c_str(), nullptr, 16);
    return true;
  }
  // Reads one and adds it to the shape that it is about. check looks at it afterwards.
  static bool readExtra(Words &w, const std::string &verb, Edit &e) {
    if (e.kind != ED_SHAPE || w.word() != "of" || w.whole() != e.id || !w.ok) return false;
    const std::string s = w.word();
    const int side = s == "all" ? SIDE_ALL : s == "top" ? SIDE_TOP : s == "under" ? SIDE_UNDER : s.empty() || s.size() > 2 || !isdigit((unsigned char)s[0]) ? 99 : atoi(s.c_str());
    if (side != SIDE_ALL && sideKey(side) != s) return false;  // 07, 1x and the like
    if (side < SIDE_TOP && side >= Shape::CORNERS) return false;
    if (e.shape.extras() >= EXTRAS) return false;
    auto milli = [&](int most) {  // a number with three places, as a whole one
      const double v = w.number() * 1000;
      if (!(fabs(v) <= most)) w.ok = false;
      return w.ok ? (int)lround(v) : 0;
    };
    if (verb == "above") {
      WallAbove q;
      q.side = side;
      auto among = [&](const auto &all, int n) {
        const std::string k = w.word();
        for (int i = 0; i < n; i++)
          if (k == all[i].key) return i;
        return -1;
      };
      q.kind = among(ABOVES, ABOVE_N);
      if (q.kind < 0 || side < 0 || side >= SIDE_TOP || w.word() != "from") return false;
      q.first = milli(40000);
      if (w.word() != "floor") return false;
      q.floor = milli(WallAbove::HIGHEST);
      std::string f = w.word();
      if (f == "windows") q.win = among(WINDOWS, WINDOW_N), f = w.word();
      if (f != "roof") return false;
      q.roof = among(ROOFS, ROOF_N), f = w.word();
      if (f == "look") q.look = w.whole(), f = w.word();
      if (f != "wall" || !colour(w.word(), q.wall) || w.word() != "trim" || !colour(w.word(), q.trim) || e.shape.above.size() >= (size_t)Shape::CORNERS)
        return false;
      e.shape.above.push_back(q);
      return w.ok && !w.more() && !q.no();
    }
    if (verb == "front") {
      WallFront q;
      q.side = side, q.kind = -1;
      const std::string kind = w.word();
      for (int i = 0; i < FRONT_N; i++)
        if (kind == FRONTS[i].key) q.kind = i;
      if (q.kind < 0 || side < 0 || side >= SIDE_TOP || w.word() != "at") return false;
      q.x = milli(40000);
      if (w.word() != "wide") return false;
      q.w = milli(40000);
      if (w.word() != "high") return false;
      q.h = milli(WallFront::HIGH);
      std::string f = w.word();
      if (f == "sign") q.art = w.whole(), f = w.word();
      if (f == "form") {
        const std::string form = w.word();
        q.form = -1;
        for (int i = 0; i < FORM_N; i++)
          if (form == FORMS[i].key) q.form = i;
        f = w.word();
      }
      if (f == "look") q.look = w.whole(), f = w.word();
      if (f != "trim" || !colour(w.word(), q.trim) || e.shape.fronts.size() >= (size_t)WallFront::MOST) return false;
      e.shape.fronts.push_back(q);
      return w.ok && !w.more() && !q.no();
    }
    if (verb != "skin") return false;
    TexFit q;
    q.side = side;
    if (w.word() != "size") return false;
    q.size = milli(TexFit::MOST);
    std::string f = w.more() ? w.word() : "";
    if (f == "shift") q.x = milli(TexFit::WAY), q.y = milli(TexFit::WAY), f = w.more() ? w.word() : "";
    if (f == "turn") q.turn = w.whole(), f = "";
    e.shape.skin.push_back(q);
    return w.ok && f.empty() && !w.more();
  }
  static bool readShape(Words &w, Edit &e) {  // all of it, in this order
    e.kind = ED_SHAPE;
    if (w.more() && w.w[w.at] == "of") {
      w.word();
      if ((e.of = w.whole()) < OWN) return false;
    }
    e.p = w.place();
    if (w.word() != "yaw") return false;
    e.yaw = (float)w.number();
    if (w.word() != "size") return false;
    e.size = w.place();
    if (w.word() != "look") return false;
    const std::string look = w.word();
    Shape &s = e.shape;
    s.look = -1;
    for (int i = 0; i < SHAPE_LOOK_N; i++)
      if (look == SHAPE_LOOKS[i].key) s.look = i;
    if (s.look < 0 || !colour(w.word(), s.colour) || w.word() != "plan") return false;
    std::string f = w.word();
    if (f == "round")
      f = w.more() ? w.word() : "";
    else {
      for (; w.ok && isdigit((unsigned char)f[f.size() > 1 && f[0] == '-']); f = w.more() ? w.word() : "") {
        if (s.corners == Shape::CORNERS || !triple(f, s.corner[s.corners].x, s.corner[s.corners].z, s.corner[s.corners].b)) return false;
        s.corners++;
      }
      if (s.corners < 3) return false;
    }
    if (f == "rise") {
      for (f = w.word(); w.ok && isdigit((unsigned char)f[0]); f = w.more() ? w.word() : "") {
        if (s.rises == Shape::RISES || !triple(f, s.rise[s.rises].w, s.rise[s.rises].h, s.rise[s.rises].b)) return false;
        s.rises++;
      }
      if (!s.rises) return false;
      if (f == "across") s.across = true, f = w.more() ? w.word() : "";
    }
    if (f == "locked" && !e.of) e.locked = true, f = "";  // a part has no lock of its own
    return w.ok && f.empty() && !w.more();
  }
  static bool read(Words &w, const std::string &verb, Edit &e) {
    e.id = w.whole();
    if (verb == "shape") return readShape(w, e);
    if (verb == "object") {
      e.kind = ED_OBJECT;
      e.text = w.rest();
      return w.ok;
    }
    if (verb == "stand") {
      e.kind = ED_STAND;
      e.of = w.whole();
      e.p = w.place();
      if (w.word() != "yaw") return false;
      e.yaw = (float)w.number();
      if (w.more() && !(e.locked = w.word() == "locked")) return false;
      return w.ok && !w.more();
    }
    if (verb == "tape") {
      e.kind = ED_TAPE;
      e.p = w.place();
      return w.ok && !w.more();
    }
    if (verb == "jump") {  // all of it, in this order
      e.kind = ED_JUMP;
      e.p = w.place();
      if (w.word() != "yaw") return false;
      e.yaw = (float)w.number();
      if (w.word() != "far") return false;
      e.size.x = (float)w.number();
      if (w.word() != "fall") return false;
      e.size.y = 0.f - (float)w.number();
      if (w.word() != "name") return false;
      e.text = w.rest();
      return w.ok;
    }
    const std::string k = w.word();
    if (verb == "decal") {
      e.kind = ED_DECAL;
      if ((e.what = Decals::find(k)) < 0) return false;
      e.p = w.place();
      if (w.word() != "face") return false;
      e.out = w.place();
      if (w.word() != "turn") return false;
      e.yaw = (float)w.number();
      if (w.word() != "size") return false;
      e.size.x = (float)w.number(), e.size.y = (float)w.number();
      while (w.ok && w.more()) {
        const std::string f = w.word();
        if (f == "colour") {
          const std::string h = w.word();
          if (h.size() != 6 || h.find_first_not_of("0123456789abcdef") != std::string::npos || DECALS[e.what].ink < 0) return false;
          e.ink = (int)strtoul(h.c_str(), nullptr, 16);
        } else if (f == "wear")
          e.wear = w.whole();
        else if (f == "fade")
          e.fade = w.whole();
        else if (f == "edge" && Decals::lettering(e.what)) {
          if ((e.edge = index(EDGE_KEY, w.word())) < 0) return false;
        } else if (f == "text" && Decals::lettering(e.what))
          e.text = w.rest();
        else
          return false;
      }
      return w.ok;
    }
    if (verb == "ambient" || verb == "hide-ambient") {
      e.kind = verb == "ambient" ? ED_AMBIENT : ED_HIDE_AMBIENT;
      if ((e.what = ambientFind(k)) < 0) return false;
      const AmbientDef &d = AMBIENTS[e.what];
      e.p = w.place();
      if (e.kind == ED_HIDE_AMBIENT) return w.ok && !w.more();
      e.amount = d.amount, e.radius = d.radius;
      if (e.what == AM_CAR) e.car = 1;
      while (w.ok && w.more()) {
        const std::string f = w.word();
        if (f == "yaw" && d.turns)
          e.yaw = (float)w.number();
        else if (f == "radius" && d.most > 0)
          e.radius = (float)w.number();
        else if (f == "amount" && d.hi)
          e.amount = w.whole();
        else if (f == "hours")
          e.from = w.whole(), e.to = w.whole();
        else if (f == "kind" && e.what == AM_CAR) {
          if ((e.car = index(CAR_KEY, w.word())) < 0) return false;
        } else if (f == "colour" && e.what == AM_LIGHT) {
          const std::string c = w.word();
          e.hue = -1;
          for (int i = 0; i < HUE_N; i++)
            if (c == HUES[i].key) e.hue = i;
        } else
          return false;
      }
      return w.ok;
    }
    if (verb == "stage" || verb == "stop") {
      e.kind = verb == "stage" ? ED_STAGE : ED_STOP;
      e.of = w.whole();
      if (k != "of" || w.word() != "at") return false;
      e.order = w.whole();
      if (e.kind == ED_STAGE) {
        const std::string s = w.word();
        e.what = -1;
        for (int i = 0; i < SG_N; i++)
          if (s == STAGES[i].key) e.what = i;
        if (e.what < 0) return false;
        e.amount = STAGES[e.what].amount;
      }
      e.p = w.place();
      while (w.ok && w.more()) {
        const std::string f = w.word();
        if (e.kind == ED_STOP) return false;
        if (f == "yaw")
          e.yaw = (float)w.number();
        else if (f == "who") {
          if ((e.who = index(CAST_KEY, w.word())) < 0) return false;
        } else if (f == "car") {
          if ((e.car = index(CAR_KEY, w.word())) < 0) return false;
        } else if (f == "radius")
          e.radius = (float)w.number();
        else if (f == "time")
          e.time = w.whole();
        else if (f == AMOUNT[e.what])
          e.amount = w.whole();
        else if (f == "text")
          e.text = w.rest();
        else
          return false;
      }
      return w.ok;
    }
    if (verb == "house") {
      Words one(k);
      e.kind = ED_HOUSE;
      e.what = one.whole();
      e.p = w.place();
      if (!one.ok) return false;
      while (w.ok && w.more()) {
        const std::string f = w.word();
        if (f == "kind") {
          const std::string u = w.word();
          e.use = -1;
          for (int i = 0; i < HOUSE_USES; i++)
            if (!u.empty() && u == HOUSE_USE[i].key) e.use = i;
          if (e.use < 0) return false;
        } else if (f == "floors") {
          if ((e.floors = w.whole()) < 0) return false;
        } else if (f == "in")
          for (float &v : e.in) v = (float)w.number();
        else if (f == "wall") {
          const std::string h = w.word();
          if (h.size() != 6 || h.find_first_not_of("0123456789abcdef") != std::string::npos) return false;
          e.wall = (int)strtoul(h.c_str(), nullptr, 16);
        } else
          return false;
      }
      return w.ok;
    }
    if (verb == "job") {
      e.kind = ED_MADE;
      e.pay = e.needs = 0;
      e.who = index(CAST_KEY, w.word());
      if (k != "giver" || e.who < 0) return false;
      e.p = w.place();
      int n = 0;
      while (w.ok && w.more()) {
        const std::string f = w.word();
        if (f == "yaw")
          e.yaw = (float)w.number();
        else if (f == "pay")
          e.pay = w.whole();
        else if (f == "name")
          e.text = w.rest();
        else if (f == "needs") {
          const std::string all = w.word();
          for (size_t i = 0; i <= all.size();) {
            const size_t c = std::min(all.size(), all.find(',', i));
            Words one(all.substr(i, c - i));
            const int m = one.whole();
            if (!one.ok || m < 1 || (m > JobKeys::NY_N && (m < OWN || n >= AFTER))) return false;
            if (m < OWN)
              e.needs |= 1 << (m - 1);
            else
              e.after[n++] = m;
            i = c + 1;
          }
        } else
          return false;
      }
      return w.ok;
    }
    if (verb == "place") {
      e.kind = ED_PLACE;
      e.what = -1;
      if (const int m = JobKeys::find(k); m >= JobKeys::MEL) {
        const int i = w.whole();
        if (i < 1 || i > JobKeys::STOPS) return false;
        e.what = JobKeys::PLACE_MEL + (m - JobKeys::MEL) * JobKeys::STOPS + i - 1;
      } else
        for (const JobPlaceDef &d : JOB_PLACES)
          if (k == d.key) {
            const int i = d.n > 1 ? w.whole() : 1;
            if (i < 1 || i > d.n) return false;
            e.what = d.first + i - 1;
          }
      e.p = w.place();
      return w.ok && !w.more();
    }
    if (verb == "giver" || verb == "change" || verb == "call") {
      e.what = JobKeys::find(k);
      if (verb == "call" && e.what < 0) {
        Words one(k);
        e.what = one.whole();
        if (!one.ok || e.what < OWN) return false;
      }
      if (e.what < 0) return false;
      if (verb == "call") {
        e.kind = ED_CALL;
        e.text = w.rest();
        return true;
      }
      if (verb == "giver") {
        e.kind = ED_GIVER;
        e.p = w.place();
        if (w.more() && w.word() != "yaw") return false;
        if (w.more()) e.yaw = (float)w.number();
        return w.ok && !w.more();
      }
      e.kind = ED_JOB;
      while (w.ok && w.more()) {
        const std::string f = w.word();
        if (f == "closed")
          e.closed = true;
        else if (f == "pay") {
          if ((e.pay = w.whole()) < 0) return false;
        } else if (f == "name")
          e.text = w.rest();
        else if (f == "needs") {
          const std::string all = w.word();
          e.needs = 0;
          for (size_t i = 0; all != "nothing" && i <= all.size();) {
            const size_t c = std::min(all.size(), all.find(',', i));
            const int m = JobKeys::find(all.substr(i, c - i));
            if (m < 0 || (m >= JobKeys::MEL) != (e.what >= JobKeys::MEL)) return false;
            e.needs |= 1 << (m % JobKeys::MEL);
            i = c + 1;
          }
        } else
          return false;
      }
      return w.ok;
    }
    if (verb == "hide") {
      if (k == "pick" || k == "tape") {
        e.kind = k == "pick" ? ED_HIDE_PICK : ED_HIDE_TAPE;
        e.what = w.whole();
      } else {
        e.kind = ED_HIDE;
        e.what = index(PROP_KEY, k);
        e.p = w.place();
      }
      return w.ok && !w.more();
    }
    if (verb == "pick") {
      e.kind = ED_PICK;
      e.what = index(PICK_KEY, k);
    } else if (k == "prop") {
      e.kind = ED_PROP;
      e.what = -1;
    } else {
      e.kind = ED_PIECE;
      e.what = -1;
      for (int i = 0; i < PC_N; i++)
        if (k == PIECES[i].key) e.what = i;
      if (e.what < 0) return false;
      e.size = PIECES[e.what].size;
    }
    e.p = w.place();
    while (w.ok && w.more()) {
      const std::string f = w.word();
      if (f == "yaw")
        e.yaw = (float)w.number();
      else if (f == "size" && e.kind == ED_PIECE)
        e.size = w.place();
      else if (f == "kind" && e.kind == ED_PROP)
        e.what = index(PROP_KEY, w.word());
      else if (f == "price" && e.kind == ED_PICK)
        e.price = w.whole();
      else if (f == "back" && e.kind == ED_PICK)
        e.back = w.whole();
      else if (f == "sum" && e.kind == ED_PICK)
        e.sum = w.whole();
      else
        return false;
    }
    return w.ok;
  }
  // Reads a file into `to`, which stays as it is when that fails. why: what is wrong with it, for a person.
  static bool parse(const std::string &s, Level &to, std::string &why) {
    Level l;
    bool head = false, end = false, named = false, placed = false, numbered = false;
    int n = 0;
    auto bad = [&](const char *q) {
      why = fmt("line %d: %s", n, q);
      return false;
    };
    if (s.size() > 1 << 20) return why = "the file is too large", false;
    std::unordered_map<int, int> cells, solids, stuck;
    std::unordered_set<int> ids;
    int finds[2] = {}, jumps = 0, shapes = 0, decals = 0;
    AmbientSum ambients;
    std::vector<std::pair<int, std::string>> extras;  // what is on the sides of shapes, with the number of its line: the shape may come later
    for (size_t i = 0; i < s.size() && !end;) {
      const size_t e = std::min(s.size(), s.find('\n', i));
      std::string q = s.substr(i, e - i);
      i = e + 1;
      n++;
      if (!q.empty() && q.back() == '\r') q.pop_back();
      if (q.size() > LINE) return bad("it is too long");
      for (char c : q)
        if ((c < 32 && c != '\t') || c == 127) return bad("it is no text");
      Words w(q);
      if (!w.more() || w.w[0][0] == '#') continue;
      const std::string k = w.word();
      if (!head) {
        if (k != "gridlock-level") return bad("this is no level");
        if (w.whole() != 1 || !w.ok) return bad("it was made by a newer version of the game");
        head = true;
      } else if (k == "end")
        end = true;
      else if (k == "id") {
        const std::string h = w.word();
        if (h.size() != 16 || h.find_first_not_of("0123456789abcdef") != std::string::npos) return bad("the id is damaged");
        l.id = strtoull(h.c_str(), nullptr, 16);
      } else if (k == "name") {
        const size_t a = q.find("name") + 4;
        l.name = plain(q.substr(a));
        named = !l.name.empty();
      } else if (k == "city") {
        const std::string c = w.word();
        l.city = c == "newyork" ? NEW_YORK : c == "melbourne" ? MELBOURNE : OWN_MAP;
        l.map = l.city == OWN_MAP && c.size() == 16 && c.find_first_not_of("0123456789abcdef") == std::string::npos ? strtoull(c.c_str(), nullptr, 16) : 0;
        if (l.city == OWN_MAP && !l.map) return bad("there is no such city");
        placed = true;
      } else if (k == "next") {
        l.next = w.whole();
        if (!w.ok || l.next < OWN || l.next > LAST) return bad("the next number is damaged");
        numbered = true;
      } else if (verb(k)) {
        Edit d;
        if (!read(w, k, d)) return bad("it makes no sense");
        if (const char *no = check(d)) return bad(no);
        // An older version of the game writes the lines that it does not know after its own, so they need not come in order.
        if (d.id < OWN || d.id >= LAST) return bad("its number makes no sense");
        if (!ids.insert(d.id).second) return bad("its number is there twice");
        if (l.list.size() >= (size_t)MOST) return bad("the level is full");
        if (d.solid() && d.kind != ED_STAND && ++cells[cell(d.p)] > CELL) return bad("too much stands here already");
        if (d.solids && (solids[cell(d.p)] += d.solids) > SOLIDS) return bad("too much stands here already");
        if (d.kind == ED_SHAPE && ++shapes > SHAPES) return bad("there are too many of these");
        if ((d.kind == ED_PICK || d.kind == ED_TAPE) && ++finds[d.kind == ED_TAPE] > FINDS) return bad("there are too many of these");
        if (d.kind == ED_JUMP) {
          // Two that were apart can end up on each other when the land under them is shaped. Only the first one counts; the rest is as good as ever.
          if (std::any_of(l.list.begin(), l.list.end(), [&](const Edit &q) { return alike(d, q); })) continue;
          if (++jumps > JUMPS_MOST) return bad("there are too many of these");
        }
        if (d.kind == ED_DECAL && ++decals > DECALS_MOST) return bad("there are too many of these");
        if (d.kind == ED_DECAL && ++stuck[cell(d.p)] > DECALS_CELL) return bad("too much sticks here already");
        if (const char *no = ambients.add(d)) return bad(no);
        l.list.push_back(d);
      } else if (extra(k)) {
        if (extras.size() >= (size_t)EXTRAS) return bad("there are too many of these");
        extras.push_back({n, q});
      } else {
        if (l.other.size() >= (size_t)MOST) return bad("the level is full");
        l.other.push_back(q);
      }
    }
    if (!head) return why = "this is no level", false;
    if (!end) return why = "its end is missing", false;
    std::stable_sort(l.list.begin(), l.list.end(), [](const Edit &a, const Edit &b) { return a.id < b.id; });
    if (!l.id || !named || !placed || !numbered) return why = "its id, name, city or next number is missing", false;
    std::unordered_set<int> dressed;
    for (const auto &q : extras) {
      n = q.first;
      Words w(q.second);
      const std::string k = w.word();
      Words peek = w;
      const int id = peek.word() == "of" ? peek.whole() : 0;
      if (!id || !peek.ok) return bad("it makes no sense");
      const auto e = std::lower_bound(l.list.begin(), l.list.end(), id, [](const Edit &a, int b) { return a.id < b; });
      if (e == l.list.end() || e->id != id || e->kind != ED_SHAPE) continue;  // an older version has taken that shape away, and could not know that this belongs to it
      if (!readExtra(w, k, *e)) return bad("it makes no sense");
      dressed.insert(id);
    }
    std::unordered_map<int, int> fronts;
    for (Edit &e : l.list)
      if (dressed.count(e.id)) {
        const int had = e.solids;  // without what stands before its fronts
        const char *no = check(e);
        if (!no && !e.of && ((solids[cell(e.p)] += e.solids - had) > SOLIDS || (fronts[cell(e.p)] += e.fronts) > FRONTS_CELL))
          no = "too much stands here already";
        if (no) return why = fmt("%d: %s", e.id, no), false;
      }
    std::vector<std::pair<int, int>> changed;
    for (const Edit &e : l.list) {
      if (const char *no = l.foreign(e)) return why = fmt("%d: %s", e.id, no), false;
      if (e.jobs() || e.kind == ED_HOUSE) changed.push_back({e.kind, e.what});
    }
    int jobs = 0;
    std::unordered_map<int, int> parts;
    for (const Edit &e : l.list) {
      const char *no = nullptr;
      if (e.kind == ED_MADE) {
        if (e.needs >> l.cityJobs()) no = "it needs a job that does not exist";
        if (++jobs > JOBS_MOST) no = "there are too many new jobs";
      }
      const Edit *j = e.kind == ED_STAGE || e.kind == ED_STOP ? l.find(e.of) : e.kind == ED_CALL && e.what >= OWN ? l.find(e.what) : &e;
      if (e.part() || e.kind == ED_STAND) {
        const Edit *o = l.find(e.of);
        if (!o || o->kind != ED_OBJECT)
          no = "it belongs to nothing";
        else if (e.part() && ++parts[e.of] > PARTS)
          no = "there are too many of these";
      }
      if (j != &e) {
        if (!j || j->kind != (e.kind == ED_STOP ? ED_STAGE : ED_MADE))
          no = "it belongs to nothing";
        else if (e.kind != ED_CALL && ++parts[e.of] > (e.kind == ED_STAGE ? STAGES_MOST : STAGES[j->what].stops))
          no = "there are too many of these";
      }
      if (no) return why = fmt("%d: %s", e.id, no), false;
    }
    {  // copies count for all that is in them
      std::unordered_map<int, std::vector<const Edit *>> in;
      for (const Edit &e : l.list)
        if (e.part()) in[e.of].push_back(&e);
      for (Edit &e : l.list) {
        if (e.kind != ED_STAND) continue;
        fit(e, in[e.of]);
        const char *no = !e.things ? "there is nothing in it" : nullptr;
        if ((cells[cell(e.p)] += e.things) > CELL || (solids[cell(e.p)] += e.solids) > SOLIDS || (fronts[cell(e.p)] += e.fronts) > FRONTS_CELL)
          no = "too much stands here already";
        if (no) return why = fmt("%d: %s", e.id, no), false;
      }
    }
    std::sort(changed.begin(), changed.end());
    if (std::adjacent_find(changed.begin(), changed.end()) != changed.end()) return why = "it changes the same thing twice", false;
    if (!l.list.empty() && l.next <= l.list.back().id) return why = "its next number is taken", false;
    l.on = true;
    l.version = to.version + 1;
    to = l;
    return true;
  }
};
inline bool Edit::ofCity() const { return jobs() && !(kind == ED_CALL && what >= Level::OWN); }
static Level gLevel;  // the one that is loaded; most of the time none is
