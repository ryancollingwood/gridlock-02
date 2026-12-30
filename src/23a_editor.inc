// ============================================================================
//  23a. THE LEVEL EDITOR
//      Building in the running city: a camera that flies, a cross in the
//      middle of the picture that points, tools with things to put down. What
//      is changed goes through the workshop (city/09_level_edits.inc), which
//      knows the rules; here is only what a person at a screen needs.
// ============================================================================

struct Editor {
  enum Act { NOTHING, PLAY, PAUSE };
  // The tools, by their keys from 1. A city has buildings to change; a map that somebody has made has land, roads and blocks instead.
  // What follows them is in both, so its place on the rail is not always its number.
  enum { SKATE, PROP, FIND, JOBS, HOUSES, LAND = HOUSES, ROADS, BLOCKS, DECALS, AMBIENT, SCENE, TOOLS };
  static int tools() { return (int)rail().size(); }
  static int place(int tool) { return tool <= HOUSES || MapRoom::can() ? tool : tool <= BLOCKS ? tools() : tool - 2; }  // tools(): it is not there
  static int toolAt(int place) { return place <= HOUSES || MapRoom::can() ? place : place + 2; }
  struct Ware {
    EditKind kind;
    int what;
    std::string name;
  };
  static const std::vector<EditorPanels::Tool> &rail() {
    static const std::vector<EditorPanels::Tool> all = [] {
      std::vector<EditorPanels::Tool> o = {{"Build", IC_RAMP}, {"Props", IC_CONE}, {"Find", IC_TAPE}, {"Jobs", IC_JOB}};
      if (MapRoom::can())
        o.push_back({"Land", IC_LAND}), o.push_back({"Roads", IC_ROAD}), o.push_back({"Blocks", IC_BLOCK});
      else
        o.push_back({"Houses", IC_HOUSE});
      o.push_back({"Decals", IC_SPRAY});
      o.push_back({"Ambient", IC_AMBIENT});
      o.push_back({"Scene", IC_SCENE});
      return o;
    }();
    return all;
  }
  static const std::vector<Ware> &shelf(int i) {
    static const std::vector<std::vector<Ware>> all = [] {
      std::vector<std::vector<Ware>> o(TOOLS);
      for (int k = 0; k < PC_N; k++) o[SKATE].push_back({ED_PIECE, k, PIECES[k].name});
      for (int k = 0; k < RS_N; k++) o[SKATE].push_back({ED_SHAPE, k, READY[k].name});
      for (int k = 0; k < PR_COUNT; k++)
        if (*PROP_KEY[k]) o[PROP].push_back({ED_PROP, k, PROPS[k].name});
      if (MapRoom::can()) o[PROP].push_back({ED_KINDS, 0, "Tree of the map"});  // no thing of the level, see TreeTool
      o[FIND].push_back({ED_TAPE, 0, "Tape"});
      for (int k = 0; k < PICK_KINDS; k++)
        if (*PICK_KEY[k]) o[FIND].push_back({ED_PICK, k, Places::label(k)});
      o[FIND].push_back({ED_JUMP, 0, "The last jump"});
      for (int m = JobMarks::first(); m < JobMarks::first() + JobMarks::count(); m++) {
        o[JOBS].push_back({ED_GIVER, m, ""});  // their names can change
        for (int p = melbourne() ? JobKeys::PLACE_MEL : 0; p < (melbourne() ? JobKeys::PLACE_MEL + JobKeys::MEL_N * JobKeys::STOPS : (int)JP_N); p++)
          if (JobKeys::place(p) && JobKeys::jobOf(p) == m) o[JOBS].push_back({ED_PLACE, p, ""});
      }
      o[JOBS].push_back({ED_MADE, 0, "A new job"});
      for (int k = 0; k < SG_N; k++) o[JOBS].push_back({ED_STAGE, k, STAGES[k].name});
      o[JOBS].push_back({ED_STOP, 0, "Another place"});
      if (MapRoom::can())
        for (int k = 0; k < (int)MapTool::tools().size(); k++) {
          const MapTool::Tool &t = MapTool::tools()[(size_t)k];
          o[t.kind == MapTool::LINE || t.kind == MapTool::DECK ? ROADS : t.kind >= MapTool::BLOCK && t.kind != MapTool::GROUND && t.kind != MapTool::TUNNEL
              ? BLOCKS : LAND].push_back({ED_HOUSE, k, t.name});
        }
      else
        for (int u : HouseTool::uses()) o[HOUSES].push_back({ED_HOUSE, u, HouseTool::name(u)});
      for (int k = 0; k < DECAL_KINDS; k++) o[DECALS].push_back({ED_DECAL, k, ::DECALS[k].name});
      for (int k = 0; k < AM_N; k++) o[AMBIENT].push_back({ED_AMBIENT, k, AMBIENTS[k].name});
      for (int k = 0; k < Setting::ENTRIES; k++) o[SCENE].push_back({ED_HOUSE, k, Setting::entry(k).name});
      return o;
    }();
    return i == SKATE ? stock(all[SKATE]) : all[(size_t)i];
  }
  // The first tool also has materials to paint with, fronts for the sides of shapes, the objects of this level, and those that are kept for all levels:
  // ED_KINDS, ED_STAND, ED_OBJECT.
  static const std::vector<Ware> &stock(const std::vector<Ware> &first) {
    static std::vector<Ware> v;
    static int at = -1, kept = -1;
    if (at == gLevel.version && kept == objectFiles.version && !v.empty()) return v;
    at = gLevel.version, kept = objectFiles.version;
    std::vector<Ware> o = first;
    for (int k = 0; k < SHAPE_LOOK_N; k++) o.push_back({ED_KINDS, k, SHAPE_LOOKS[k].name});
    for (int k = 0; k < FRONT_N; k++) o.push_back({ED_KINDS, SHAPE_LOOK_N + k, FRONTS[k].name});
    for (int k = 0; k < ABOVE_N; k++) o.push_back({ED_KINDS, SHAPE_LOOK_N + FRONT_N + k, ABOVES[k].name});
    for (int k = 0; k < WallTool::dresses(); k++) o.push_back({ED_KINDS, SHAPE_LOOK_N + FRONT_N + ABOVE_N + k, DressUp::all()[(size_t)k].name});
    for (const Edit &e : gLevel.list)
      if (e.kind == ED_OBJECT) o.push_back({ED_STAND, e.id, e.text});
    for (int k = 0; k < (int)objectFiles.all.size(); k++) {
      const std::string &s = objectFiles.all[(size_t)k].name;
      if (std::none_of(gLevel.list.begin(), gLevel.list.end(), [&](const Edit &e) { return e.kind == ED_OBJECT && e.text == s; })) o.push_back({ED_OBJECT, k, s});
    }
    auto same = [](const Ware &a, const Ware &b) { return a.kind == b.kind && a.what == b.what && a.name == b.name; };
    if (o.size() != v.size() || !std::equal(o.begin(), o.end(), v.begin(), same)) v = std::move(o);
    return v;
  }
  static int newJobs() {  // where the new jobs begin among all of them; before that come those of the city
    const auto &v = shelf(JOBS);
    return (int)(std::find_if(v.begin(), v.end(), [](const Ware &w) { return w.kind == ED_MADE; }) - v.begin());
  }

  // ---- where he is, and what he holds ----
  vec3 eye, at, body;             // at: what the cross points to; body: where he stands meanwhile
  float yaw = 0, pitch = .35f, wheel = 0;
  bool hit = false, used = false, help = false, grid = false;  // hit: it points to something; used: this program has been building, so nothing he earns counts
  int group = 0, last = 0, ware[TOOLS] = {};  // last: the tool for things, to which he goes back from the land
  bool denied = false;              // what he chose from the shelf cannot be had now
  bool stays = false;               // what is in his hand has its place already: the jump that he has made last
  bool full = false, city = false;  // full: something is in his hand; city: it stood in the city before
  Edit hand;                        // has a number if it is in the level already
  Edit hide;                        // what takes the thing of the city away that it was
  bool pinned = false;              // what he has clicked stays where it is: the arrows move it, and SPACE lets it follow the cross
  Edit was;                         // pinned: as it was then
  bool arrow[4] = {};               // left, right, down, up are held: while something is pinned they are not for flying
  int arrowed[4] = {};              // and how often they have been pressed since the last step
  float arrowT = 0;
  float lift = 0;                   // how far above the ground it is to be
  vec3 size[PC_N];                  // as he had each piece last
  int worry = 0;
  Edit told;  // the one that worry is about
  int toldAt = -1;
  std::string say;
  float sayT = 0;
  unsigned sayC = Ink::PAPER;
  bool sayNo = false;  // it is why something was refused
  EditorPanels panels;
  int lit = -1;  // the PanelKey that has just changed something, for a second
  float litT = 0;
  Found tape, jump;  // what he had found before he began to build
  std::vector<int> made;  // and the new jobs that he had done
  struct Under {     // the thing under the cross
    bool on = false, city = false, hidden = false;
    Edit e;       // as if it were in the level. Of a hidden one what is missing, but with the number of the edit that hides it
    int no = -1;  // of the pickups and tapes of the city: which one
    int part = 0;  // of a copy: which part of the object is there
  } under;
  JobSheet sheet;
  Tray tray;  // the catalogue
  HouseTool houses;
  ShapeTool shapes;
  ShapeLines lines;       // the shape in his hand is open
  Brush brush;            // he paints
  FrontTool fronts;       // he puts shops and doors on the sides of shapes
  WallTool above;         // or rows of windows above them, or all of it at once
  std::vector<int> some;  // shapes and copies that he has chosen together, by number
  int inside = 0;         // the copy of an object that is open: only its parts can be chosen, and what is put down becomes one of them
  int keptNow = 0;        // in his hand is a copy of this one of objectFiles, which the level does not have yet
  Naming naming;
  MapTool map;
  DecalTool decals;
  HomeTool home;   // one house of the map
  DeckTool deck;   // and the decks of its bridges
  TreeTool trees;  // those of the map: with the tool for props, in his hand instead of something of the level
  AmbientTool alive;  // effects, animals, people and sounds
  Setting scene;  // how he sees it while he builds. It stays with him whatever tool he takes
  float hourT = 0;  // until the clock goes on by itself
  bool own = false;  // something of the level stands at the building in his hand
  int myJob = 0, myStage = 0;  // of the new jobs: the ones he is working on
  int tryJob = 0, tryFrom = 0;  // PLAY: which one he wants to try, and from which stage
  int holding = 0;                          // the thing that nobody else may change now
  double heldAt = 0, touched = 0;           // when that was last said, and when he last did something
  std::vector<Missions::Trouble> troubles;  // jobs that the level has spoilt
  int looked = -1;                          // the version of the level that they were looked for in
  GpuMesh ghost;
  Edit cast;  // what ghost shows
  bool ready = false;
  int castAt = -1, castOf = 0;
  float held = 0;  // seconds a key for sizes has been down

  Editor() {
    for (int i = 0; i < PC_N; i++) size[i] = PIECES[i].size;
  }
  vec3 dir() const { return {cosf(yaw) * cosf(pitch), -sinf(pitch), sinf(yaw) * cosf(pitch)}; }
  View view() const {
    View v;
    v.eye = eye;
    v.at = eye + dir();
    v.fov = 1.05f;
    return v;
  }
  void tell(const std::string &s, unsigned c = Ink::PAPER) { say = s, sayT = 3.5f, sayC = c, sayNo = false; }
  bool save() {
    if (gGuest) return true;  // the host keeps it
    if (mapRoom.dirty) {      // first the land, then what stands on it
      mapRoom.flush();
      mapRoom.dirty = !MapFiles::save(*gMapInUse.cells);
    }
    if (workshop.dirty) levelFiles.save();  // also when there is no room for the map, which is far larger
    if (!mapRoom.dirty && !workshop.dirty) return true;
    tell(unsaved(), 0xff8a4a);
    return false;
  }
  static std::string unsaved() {
    return std::string(!mapRoom.dirty ? "The level" : !workshop.dirty ? "The map" : "The map and the level") + " cannot be written to the disk.";
  }

  // ---- in and out ----
  // Why he cannot build just now, or nullptr.
  static const char *no() {
    return !gLevel.on ? "There is no level here to build on."
           : !building.lets(gMen.me) ? building.may == MAY_NOBODY ? "Building is switched off in this game." : "Only the host can build here."
           : gGuest && !building.whole ? "The level is still on its way."
           : gSeat->hero.dead || gSeat->hero.busted ? "Not now."
           : gSeat->hero.mode == PM_ENTER ? "Not while you get in."
                                          : nullptr;
  }
  // Whether the game shows how to get here: when the others are let in, by what the host allows; alone, once he has begun to build.
  static bool offered();
  void enter(float look) {
    Player &him = *gSeat->player;
    if (!used) {
      saves.quit();  // what he had is safe, and from now on nothing is added to it
      tape = places.my().tape;
      jump = places.my().jump;
      made = missions.madeList;
      used = true;
    }
    if (!gGuest)
      if (Job *j = missions.jobOf(*gSeat)) j->giveUp();  // the first one begins by itself, and what he does now does not count anyway
    gSeat->dash.line.clear();
    const float y = gSeat->hero.yaw;
    if (!gGuest && gSeat->hero.mode != PM_FOOT) him.toFoot(Player::freeNear(gSeat->hero.p, gSeat->hero.p.y + 1), y);
    body = gSeat->hero.p;
    mapRoom.away = true;
    yaw = look;
    pitch = .4f;
    eye = gSeat->hero.p + vec3{0, 5, 0} - yawDir(yaw) * 6.f;
    full = pinned = false;
    holding = 0;
    wheel = 0;
    calm();
    sheet.open = naming.open = false;
    away();
    objectFiles.look();
    if (objectFiles.bad) tell(fmt("%d kept objects are damaged and were left out.", objectFiles.bad), 0xffc27a);
    looked = houses.nowAt = -1;
    places.showAll = true;
  }
  // Back into the street, where he was looking: at once, to try a ramp.
  void leave() {
    mapRoom.away = false;
    save();
    drop();
    calm();
    skins.clear();
    away();
    sheet.open = naming.open = false;
    vec3 p = hit ? at : eye;
    if (!hit) p.y = W.ground(p.x, p.z, p.y).y;
    p -= flat(dir()) * .5f;
    if (gGuest) {
      AskS q;
      q.what = WANT_ARRIVE, q.p = p, q.yaw = yaw;
      building.ask(q);
    } else
      Building::arrive(p, yaw);
    places.showAll = false;
    places.my().tape = tape;  // what he finds while he tries things does not count
    places.my().jump = jump;
    missions.madeList = made;
    for (Pick &q : finds.pick) q.back = 0;
    recd.forget();  // a replay would show the city as it is now
    const int ids = gSeat->moments->ids;
    *gSeat->moments = Moments();
    gSeat->dash.hint("Just trying: nothing you find is kept. LEVELS in the menu plays it for real.", 6);
    gSeat->moments->ids = ids;
  }
  // Nothing happens to him while he builds, and nobody looks for him.
  static void safe() {
    police.forgive();
    gSeat->hero.healAll();
    missions.my().restT = std::max(missions.my().restT, 1.f);  // and nobody offers him a job
  }

  // ---- what the cross points to ----
  // Metres along the ray o + d t to a box, or best.
  static float ray(const Edit &e, vec3 o, vec3 d, float best) {
    const Edit::Box b = e.box();
    const vec3 f = yawDir(e.yaw), r{-f.z, 0, f.x}, q = o - b.p;
    const float O[3] = {dot(q, f), o.y, dot(q, r)}, D[3] = {dot(d, f), d.y, dot(d, r)}, pad = .08f;
    const float lo[3] = {-b.hx - pad, b.y0 - pad, -b.hz - pad}, hi[3] = {b.hx + pad, b.y1 + pad, b.hz + pad};
    float a = 0, z = best;
    for (int i = 0; i < 3; i++) {
      if (fabsf(D[i]) < 1e-6f) {
        if (O[i] < lo[i] || O[i] > hi[i]) return best;
        continue;
      }
      const float u = (lo[i] - O[i]) / D[i], v = (hi[i] - O[i]) / D[i];
      a = std::max(a, std::min(u, v));
      z = std::min(z, std::max(u, v));
    }
    return a <= z ? a : best;
  }
  static bool in(const Edit &e, vec3 p, float pad) {
    const Edit::Box b = e.box();
    const vec3 f = yawDir(e.yaw), q = p - b.p;
    return fabsf(dot(q, f)) < b.hx + pad && fabsf(-q.x * f.z + q.z * f.x) < b.hz + pad && p.y > b.y0 - pad && p.y < b.y1 + pad;
  }
  static constexpr float FAR_ = 140;
  bool mapping() const { return group >= LAND && group <= BLOCKS && MapRoom::can(); }
  void point() {
    const vec3 d = dir();
    trees.over = -1;
    const Edit *mine = self();  // what is being moved is not in its own way
    vec3 o = eye;
    float t = FAR_, gone = 0;
    for (int i = 0; i < 4; i++) {
      t = W.sight(o, d, FAR_ - gone, true);
      if (!mine || t >= FAR_ - gone || !in(*mine, o + d * t, .1f)) break;
      const float step = t + .25f;
      o += d * step;
      gone += step;
    }
    hit = t < FAR_ - gone;
    // The land is looked at in steps: find where the ray goes into it.
    auto under_ = [&](float k) {
      const vec3 p = o + d * k;
      return p.y < floorY(p.x, p.z, p.y);
    };
    if (hit && under_(t)) {
      float a = std::max(0.f, t - 4), b = t;
      if (!under_(a))
        for (int i = 0; i < 14; i++) (under_((a + b) * .5f) ? b : a) = (a + b) * .5f;
      t = b;
    }
    if (float w = t; mapping() && MapTool::afloat(o, d, w)) t = w, hit = true;
    at = o + d * t;
    if (group == SCENE) return void(under = Under());
    if (group == DECALS) {  // decals alone. With other tools one sees them, and clicks through them
      under = Under();
      decals.look(eye, d, hit, at, gone + t);
      if ((hit = decals.on)) at = decals.p;
      const Edit *e = decals.under(eye, d, hit ? len(at - eye) : FAR_);
      if ((under.on = e)) under.e = *e;
      return;
    }
    if (group >= HOUSES && group != AMBIENT) {  // buildings alone
      under = Under();
      if (mapping()) return map.look(hit, at, d, eye);
      under.on = hit && houses.at(at + flat(d) * .15f, under.e);
      under.city = !under.e.id;
      return;
    }
    if (hit) {
      vec3 p = at - d * .04f;  // in front of a wall, not inside it
      if (grid) p.x = roundf(p.x * 2) * .5f, p.z = roundf(p.z * 2) * .5f;
      const float top = mine && in({*mine}, {p.x, mine->p.y, p.z}, .1f) ? mine->p.y + .05f : at.y + .3f;
      p.y = W.ground(p.x, p.z, top).y;
      at = p;
      if (full && !pinned && hand.kind == ED_SHAPE) ShapeTool::seat(at, hand.id ? hand.id : -1);
    }
    // The nearest thing that can be taken: of the level, of the city, or the place where something was.
    under = Under();
    if (trees.on) return hit ? trees.follow(at) : void();
    float best = gone + t + .3f;
    auto look = [&](const Edit &e, bool ofCity, bool hidden, int no) {
      if (len2(e.p - eye) > FAR_ * FAR_) return;
      float k = ray(e, eye, d, best);
      int part = 0;
      if (k < best && e.kind == ED_SHAPE) k = ShapeTool::hit(e, eye, d, best);
      if (k < best && e.kind == ED_STAND) {
        k = best;
        for (const Edit *q : gLevel.pieces(e.of)) {
          const Edit o = Level::placed(e, *q);
          if (ray(o, eye, d, k) >= k) continue;
          if (const float now = ShapeTool::hit(o, eye, d, k); now < k) k = now, part = q->id;
        }
      }
      if (k >= best) return;
      best = k;
      under.on = true, under.city = ofCity, under.hidden = hidden, under.e = e, under.no = no, under.part = part;
    };
    if (const Edit *s = inside ? gLevel.find(inside) : nullptr) {
      for (const Edit *q : gLevel.pieces(s->of)) look(Level::placed(*s, *q), false, false, -1);
      return;
    }
    if (group == AMBIENT) {  // marks alone, and nobody else sees those
      for (const Edit &e : W.ambient) look(e, false, false, -1);
      AmbientTool::eachCity(eye, [&](const Edit &e) { look(e, true, false, -1); });
      if (!under.on)
        for (const Edit &e : gLevel.list)
          if (e.kind == ED_HIDE_AMBIENT) look(AmbientTool::shown(e), false, true, -1);
      return;
    }
    for (const Edit &e : gLevel.list)
      if (!e.hides() && !e.jobs() && e.placed() && e.kind != ED_HOUSE && e.kind != ED_DECAL && !e.ambient() && (!e.made() || group == JOBS) &&
          (e.kind != ED_JUMP || group == FIND))
        look(e, false, false, -1);
    for (const Pick &q : finds.pick)
      if (q.id < Finds::OWN) look(ofPick(q), true, false, q.id);
    for (const Reel &q : finds.tape)
      if (q.id < Finds::OWN) look(ofTape(q.p), true, false, q.id);
    if (group == JOBS) JobMarks::each([&](const Edit &e) { look(e, !e.id, false, -1); });
    for (const auto &q : W.tile) {
      if (q->state != Tile::LIVE || q->kind == TK_EDIT || q->dist(eye) > FAR_) continue;
      for (int i = q->prop0; i < q->prop0 + q->nprop; i++) {
        const Prop &k = W.props[i];
        if (k.broken || !*PROP_KEY[k.kind]) continue;
        Edit e;
        e.kind = ED_PROP;
        e.what = k.kind;
        e.p = k.p;
        e.yaw = k.yaw;
        look(e, true, false, -1);
      }
    }
    if (group == PROP && MapRoom::can() && !full) {  // the trunk of a tree is as good as any prop, but its crown hides none
      if (trees.look(eye, d, best, false); trees.over >= 0) return void(under = Under());
      if (!under.on) trees.look(eye, d, gone + t + .3f, true);
      if (trees.over >= 0) return;
    }
    if (!under.on)  // what is there comes before what was there
      for (const Edit &e : gLevel.list)
        if (e.hides()) look(shown(e), false, true, -1);
  }
  static Edit ofPick(const Pick &q) {
    Edit e;
    e.kind = ED_PICK;
    e.what = q.kind;
    e.p = onLand(q.p);
    e.price = (int)q.price;
    e.sum = (int)q.sum;
    e.back = q.away > 0 ? (int)q.away : q.price ? 5 : q.kind == PU_BRIBE ? 180 : 120;
    return e;
  }
  static Edit ofTape(vec3 p) {
    Edit e;
    e.kind = ED_TAPE;
    e.p = onLand(p);
    return e;
  }
  // An edit as something that has a place: of one that hides, what it hides.
  static Edit shown(const Edit &e) {
    Edit o = e;
    if (e.kind == ED_HIDE) o.kind = ED_PROP;
    if (e.kind == ED_HIDE_PICK && e.what < PICKS.n()) o = ofPick(PICKS[e.what]);
    if (e.kind == ED_HIDE_TAPE && e.what < TAPES.n()) o = ofTape(TAPES[e.what]);
    o.id = e.id;
    return o;
  }
  // The edit that hides the thing of the city under the cross.
  Edit hides() const {
    if (under.e.kind == ED_AMBIENT) return AmbientTool::off(under.e);
    Edit h;
    h.kind = under.e.kind == ED_PICK ? ED_HIDE_PICK : under.e.kind == ED_TAPE ? ED_HIDE_TAPE : ED_HIDE;
    h.what = under.no >= 0 ? under.no : under.e.what;
    if (h.kind == ED_HIDE) h.p = under.e.p;
    return h;
  }
  // Hidden things of the city that are not there any more, in the part of it that is loaded: the file comes from another version of the game.
  static int lost() {
    int n = HouseTool::lost() + AmbientTool::lost();
    for (const Edit &e : gLevel.list) {
      if (e.kind == ED_DECAL) n += DecalTool::lost(e);
      if (e.kind != ED_HIDE) continue;
      bool known = false, found = false;
      for (const auto &t : W.tile)
        if (t->kind != TK_EDIT && t->kind != TK_WATER && t->dist(e.p) < 8) {
          known = t->state == Tile::LIVE && !t->next;
          if (!known) break;
          found |= std::find(t->hid.begin(), t->hid.end(), e.id) != t->hid.end();
        }
      n += known && !found;
    }
    return n;
  }

  // ---- what he does with it ----
  const Ware &chosen() const {
    const auto &v = shelf(group);
    return v[(size_t)std::min(ware[group], (int)v.size() - 1)];  // an object may have gone
  }
  bool objects() const { return group == SKATE && !brush.on && !fronts.on && !above.on; }
  std::string chosenName() const {
    Edit e;
    e.kind = chosen().kind, e.what = chosen().what;
    return e.jobs() ? JobMarks::name(e) : chosen().name;
  }
  // The thing of the level that is in his hand, as it stands there now, or nullptr.
  const Edit *self() const {
    const Edit *q = full && hand.id ? gLevel.find(hand.id) : nullptr, *s = q && q->part() ? gLevel.find(inside) : nullptr;
    if (q && q->part()) return s ? &(self_ = Level::placed(*s, *q)) : nullptr;
    return q;
  }
  mutable Edit self_;
  void away() { inside = 0, some.clear(), brush.on = fronts.on = above.on = false, lines.on = false, trees.drop(); }  // whatever he has open or chosen
  bool resting() const { return pinned && hand == was && (hand.id || city); }  // it stands there as it did
  void drop() {  // whatever he has in his hand; the others may have it now
    full = pinned = lines.on = brush.on = fronts.on = above.on = trees.on = false;
    home.leave(), deck.leave();
    if (holding) building.want(WANT_FREE);
    holding = 0;
  }
  void refuse(const std::string &why) {
    snd.play(SX_CLICK, .6f, 0, .7f);
    tell("That does not work: " + why + ".", 0xff8a4a);
    sayNo = true;
  }
  // Asks for a thing of the level, so that nobody else changes it meanwhile, and goes on when he has it.
  template <class F>
  void hold(int id, F &&then) {
    if (!id) return then();
    building.want(WANT_HOLD, id, [this, then](int got, const std::string &why) {
      if (!got) return refuse(why);
      holding = got, heldAt = netNow();
      then();
    });
  }
  // While he is at it he keeps it; when he goes away from the keyboard for a minute, the host takes it from him.
  void keep(const Input &in, float mx, float my) {
    const double now = netNow();
    const bool held_ = std::find(in.down, in.down + K_COUNT, true) != in.down + K_COUNT || std::find(arrow, arrow + 4, true) != arrow + 4;
    if (in.any || mx != 0 || my != 0 || held_) touched = now;
    if (!holding) return;
    if (building.held[gMen.me] != holding && now - heldAt > 2) {
      holding = 0;
      full = sheet.open = false;
      return tell("You have let go of it: nothing was done with it for a minute.");
    }
    if (now - heldAt < 10 || touched < heldAt) return;
    heldAt = now;
    building.want(WANT_HOLD, holding);
  }
  // Another tool, with what he had of it last.
  void pick(int i) {
    if (place(i) >= tools()) return;
    if (i == JOBS && group == JOBS && full && newJobs())  // once more: from the jobs of the city to new ones, and back
      ware[JOBS] = ware[JOBS] < newJobs() ? newJobs() : 0;
    group = i;
    if (!mapping() && i != SCENE) last = i;
    take();
  }
  // A stage needs a job that he works on, and another place needs a stage that has several.
  bool usable(const Ware &w) const {
    const Edit *j = gLevel.find(myJob), *q = gLevel.find(myStage);
    if (w.kind == ED_STAGE) return j && j->kind == ED_MADE;
    if (w.kind == ED_STOP) return q && q->kind == ED_STAGE && STAGES[q->what].stops;
    return true;
  }
  void take() {  // from the shelf
    denied = false;
    lines.on = brush.on = fronts.on = above.on = trees.on = false, some.clear();
    if (group != SKATE) inside = 0;
    if (group == SCENE) return drop();
    if (mapping()) {
      sayT = 0;  // it was about the tool before
      map.choose(chosen().what);
      if (map.now().kind == MapTool::HOME && (home.character != map.now().type || !home.fresh.high)) home.usual(map.now().type);
      if (map.now().kind == MapTool::PART && map.now().type == 3) {
        if (partFiles.bad) tell(fmt("%d kept parts are damaged and were left out.", partFiles.bad), 0xffc27a);
        else if (partFiles.all.empty()) tell("Nothing is kept yet. Copy something, then ; keeps it.");
      }
      if (map.now().kind == MapTool::GROUND && map.now().type) {
        if (landFiles.bad) tell(fmt("%d kept pieces of land are damaged and were left out.", landFiles.bad), 0xffc27a);
        else if (landFiles.all.empty()) tell("No land is kept yet. Copy some, then ; keeps it.");
      }
      return drop();
    }
    if (group == HOUSES) return drop(), tell("Point to a building and click. Then Z and C change what it is.");
    const Ware &w = chosen();
    if (holding) building.want(WANT_FREE), holding = 0;
    if (!usable(w)) {
      ware[JOBS] = newJobs() + (w.kind == ED_STOP && usable({ED_STAGE, 0, ""}) ? 1 + SG_GO : 0);
      return take();
    }
    pinned = false;
    if (w.kind == ED_DECAL) return hand = decals.fresh(w.what), full = true, stays = city = false, void(lift = 0);
    const float y = full ? hand.yaw : roundf(yaw / (PI / 12)) * (PI / 12);
    hand = Edit();
    hand.kind = w.kind;
    hand.what = w.what;
    hand.yaw = y;
    if (hand.jobs())
      if (const Edit *q = JobMarks::edit(w.kind, w.what)) hand = *q;  // there is one of each: it is moved
    if (w.kind == ED_PIECE) hand.size = size[w.what];
    if (w.kind == ED_KINDS)
      return drop(), group == PROP                     ? trees.fresh()
                     : w.what < SHAPE_LOOK_N           ? brush.take(w.what)
                     : w.what < SHAPE_LOOK_N + FRONT_N ? fronts.take(w.what - SHAPE_LOOK_N)
                                                       : above.take(w.what - SHAPE_LOOK_N - FRONT_N);
    if (w.kind != ED_SHAPE) inside = 0;
    if (w.kind == ED_SHAPE) shapes.take(hand, w.what);
    if (w.kind == ED_STAND || w.kind == ED_OBJECT) {
      hand.kind = ED_STAND, hand.what = 0, hand.of = w.kind == ED_STAND ? w.what : 0, keptNow = w.kind == ED_OBJECT ? w.what : 0;
      Level::fit(hand, partsOf(hand));
    }
    if (w.kind == ED_PICK && w.what == PU_CASH) hand.sum = 100;
    if ((stays = w.kind == ED_JUMP) && !flown()) return void(denied = true);
    if (w.kind == ED_MADE) hand.who = melbourne() ? C_GIO : C_MINA, hand.pay = 500, hand.needs = 0, hand.text = "NEW JOB";
    if (w.kind == ED_STAGE || w.kind == ED_STOP) {
      hand.of = w.kind == ED_STAGE ? myJob : myStage;
      const auto parts = gLevel.parts(hand.of);
      hand.order = parts.empty() ? 1000 : std::min(1000000, parts.back()->order + 1000);
    }
    if (w.kind == ED_STAGE) {
      const StageDef &d = STAGES[w.what];
      hand.amount = d.amount, hand.radius = d.radius;
      if (w.what == SG_CAR || w.what == SG_CHASE) hand.car = VK_COMPACT;
      if (w.what == SG_SAY) hand.who = gLevel.find(myJob)->who, hand.text = "...";
      if (w.what == SG_FETCH) hand.who = C_FARE;
    } else if (w.kind == ED_STOP)
      hand.what = 0;
    if (w.kind == ED_AMBIENT) lift = alive.usual(hand, w.what, y);
    full = true;
    city = false;
    if (hand.jobs()) lift = 0;
  }
  // The jump that he has made last, while he tried the level: where he took off, which way and how far. Nobody could guess that by looking at a ramp.
  bool flown() {
    const Visitor::Flight &q = places.my().last;
    if (q.t <= 0) {
      full = stays = false;
      tell(gGuest ? "Only the host can record a jump." : fmt("Play here (%s), make a jump and land it, then come back for it.", swapKey()));
      sayT = 6;
      return false;
    }
    hand.p = q.p, hand.yaw = q.yaw, hand.size = {q.far, q.up, 0};
    for (int n = 1; hand.text.empty(); n++) {
      const std::string s = fmt("JUMP %d", n);
      if (std::none_of(gLevel.list.begin(), gLevel.list.end(), [&](const Edit &e) { return e.kind == ED_JUMP && e.text == s; })) hand.text = s;
    }
    if (const char *no = Level::check(hand)) return full = stays = false, tell(std::string("That does not work: ") + no + ".", 0xff8a4a), false;
    lift = 0, city = false;
    return full = true;
  }
  // The parts of the copy in his hand, whose object may be in a file only.
  std::vector<const Edit *> partsOf(const Edit &e) const {
    if (e.of) return gLevel.pieces(e.of);
    std::vector<const Edit *> o;
    if (keptNow < (int)objectFiles.all.size())
      for (const Edit &q : objectFiles.all[(size_t)keptNow].part) o.push_back(&q);
    return o;
  }
  bool cycles() const { return full && ((!hand.id && !city) || (group == JOBS && !hand.made())); }  // Z and C lead from what is in his hand to the next
  bool aims() const { return full && (hit || stays || pinned); }
  void mine(const Edit &e) {  // from now on he works on this
    const Edit *s = e.kind == ED_STOP ? gLevel.find(e.of) : &e;
    if (!s) return;
    myJob = s->kind == ED_MADE ? s->id : s->of;
    myStage = s->kind == ED_STAGE ? s->id : 0;
  }
  void grab(bool copy) {
    if (!under.on || under.hidden) return tell(under.hidden ? "It is hidden. X brings it back." : "There is nothing here to take.");
    Edit e = under.e;
    if (e.locked && !copy) return tell("It is locked. ; takes the lock off.");
    e.locked = false;  // a copy of it is free
    if (e.kind == ED_HOUSE) {
      copy = false;
      if (const char *no = Houses::no(e)) return refuse(no);
    }
    if (copy && e.jobs()) return sheet.show(e.kind == ED_PLACE ? JobKeys::jobOf(e.what) : e.what);
    if (e.made()) mine(e);
    const bool new_ = under.city && !copy && !e.jobs() && e.kind != ED_HOUSE;  // a mark of the city is not hidden: the edit says where it is now
    const Edit away = new_ ? hides() : Edit();
    if (copy && e.made()) {
      const Edit *q = gLevel.find(e.kind == ED_STOP ? e.of : e.id);
      const int id = q ? q->id : 0;
      return hold(id, [this, id] {
        if (const Edit *now = gLevel.find(id)) sheet.show(*now);
      });
    }
    hold(under.city || copy ? 0 : e.id, [this, e, copy, new_, away] {
      const Edit *now = e.id && !copy ? gLevel.find(e.id) : nullptr, *s = gLevel.find(inside);
      hand = now ? now->part() && s ? Level::placed(*s, *now) : *now : e;
      hand.of = hand.kind == ED_SHAPE ? 0 : hand.of;
      if (hand.kind == ED_PIECE) size[hand.what] = hand.size;
      if (hand.kind == ED_DECAL) decals.took(hand);
      shapes.ready = -1;
      if (hand.kind == ED_AMBIENT) alive.keep(hand);
      city = new_;
      if (city) hide = away;
      if (copy) hand.id = 0;
      lift = 0;
      // one takes off in the air
      if (hand.kind == ED_JUMP || hand.kind == ED_AMBIENT) lift = clampf(hand.p.y - W.ground(hand.p.x, hand.p.z, hand.p.y).y, 0, 30);
      stays = false;
      full = true;
      pinned = !copy && hand.kind != ED_HOUSE;
      if (pinned) pin();
      snd.play(SX_CLICK, .4f, 0, 1.4f);
    });
  }
  // It stays where it is, as high above the ground as it stands there.
  void pin() {
    still();
    Level::check(hand);  // rounds it, or it would look changed
    was = hand;
    if (hand.kind == ED_DECAL) return;
    lift = Level::neat(hand.p.y - W.ground(hand.p.x, hand.p.z, hand.p.y + .05f).y);
    if (fabsf(lift) < .06f) lift = 0;
    lift = clampf(lift, -3, 30);
    base = hand.p.y - lift;
  }
  float base = 0;  // pinned: how high the ground is there
  void still() { std::fill(arrow, arrow + 4, false), std::fill(arrowed, arrowed + 4, 0), arrowT = 0; }
  void calm() { still(), tray.open = false; }  // nothing is held any more
  // The arrows: along the axis of the city that is nearest to where he looks. A tenth of a metre, or half a metre from line to line; more with SHIFT.
  void nudge(bool quick, float dt) {
    int go[4];
    const bool any = std::find(arrow, arrow + 4, true) != arrow + 4;
    arrowT = any ? arrowT + dt : 0;
    const bool again = arrowT > .35f && fmodf(arrowT, .06f) < dt;
    for (int i = 0; i < 4; i++) go[i] = arrowed[i] + (again && arrow[i]), arrowed[i] = 0;
    const int side = go[1] - go[0], ahead = go[3] - go[2];
    if (!pinned || (!side && !ahead)) return;
    if (hand.kind == ED_DECAL) return decals.slide(hand, side, ahead, grid ? quick ? 2.f : .5f : quick ? 1.f : .1f, dir(), grid);
    const int q = (int)roundf(yaw / (PI / 2));
    const float step = grid ? quick ? 2.f : .5f : quick ? 1.f : .1f;
    const vec3 f{(float)((q & 1) ? 0 : (q & 2) ? -1 : 1), 0, (float)((q & 1) ? (q & 2) ? -1 : 1 : 0)}, r{-f.z, 0, f.x};
    vec3 p = hand.p + (f * (float)ahead + r * (float)side) * step;
    if (grid) p.x = roundf(p.x * 2) * .5f, p.z = roundf(p.z * 2) * .5f;
    const Edit *mine = self();  // it does not climb on itself
    p.y = mine && in(*mine, {p.x, mine->p.y, p.z}, .1f) ? mine->p.y + .05f : base + .5f;
    base = W.ground(p.x, p.z, p.y).y;
    hand.p = {p.x, base + lift, p.z};
  }
  // The building in his hand becomes what he has made of it, wherever he looks.
  void build() {
    const bool same = HouseTool::plain(hand);
    if (same && !hand.id) return drop();
    building.change({same ? Building::take(hand.id) : Building::set(hand)}, [this](int id, const std::string &why) {
      if (!id) return refuse(why);
      snd.play(SX_LAND, .5f);
      full = false, holding = 0;
    });
  }
  // The building under the cross goes, or comes back.
  void raze() {
    Edit e = under.e;
    const bool gone = e.use == CityPlan::US_EMPTY;
    e.use = CityPlan::US_EMPTY, e.floors = -1;
    building.change({gone ? Building::take(e.id) : Building::set(e)}, [this, gone](int id, const std::string &why) {
      if (!id) return refuse(why);
      snd.play(SX_CLICK, .5f, 0, .8f);
      tell(gone ? "It is back." : "Gone. T brings it back.");
    });
  }
  void put() {
    if (hand.kind == ED_HOUSE) return build();
    if (resting()) return drop();  // nothing has changed
    if (!hit && !stays && !pinned) return tell("Point to the ground or to something that stands on it.");
    if (bool none; hand.kind == ED_DECAL && !pinned && (decals.worry(none), none)) return tell("There is nothing here that it could stick to.");
    const bool moved = hand.id || city || hand.jobs();
    if (hand.kind == ED_STAND && !hand.of) return bring();
    std::vector<ChangeS> c;
    if (city) c.push_back(Building::set(hide));
    const Edit *open = hand.kind == ED_SHAPE ? gLevel.find(inside) : nullptr;
    c.push_back(Building::set(open ? Level::inside(*open, hand) : hand));
    building.change(std::move(c), [this, moved, fresh = stays, made = hand.made()](int id, const std::string &why) {
      if (!id) return refuse(why);
      snd.play(SX_LAND, .5f);
      decals.lay(id);
      if (moved || fresh) full = false, holding = 0;
      lines.on = false;
      if (!moved) pinned = false;  // the next one follows the cross again
      if (fresh) tell("From now on this is a jump of the level.", 0x7dff9a);
      const Edit *q = made && !moved ? gLevel.find(id) : nullptr;
      if (!q) return;
      const Edit e = *q;
      mine(e);
      full = false;
      if (e.kind == ED_STOP || (e.kind == ED_STAGE && STAGES[e.what].stops)) {  // and the next place at once
        ware[JOBS] = (int)shelf(JOBS).size() - 1;
        if (const Edit *of = gLevel.find(myStage); of && (int)gLevel.parts(myStage).size() < STAGES[of->what].stops) take();
      } else if (e.kind == ED_MADE || e.what == SG_SAY)
        hold(id, [this, e] { sheet.show(e); });
      if (e.kind == ED_MADE) ware[JOBS] = newJobs() + 1 + SG_GO;  // what comes next is a stage
    });
  }
  // An object out of a file comes into the level, and the first copy of it stands there.
  void bring() {
    const ObjectFiles::Kept &k = objectFiles.all[(size_t)std::min(keptNow, (int)objectFiles.all.size() - 1)];
    AskS q;
    q.what = WANT_OBJECT;
    Edit o, s = hand;
    o.kind = ED_OBJECT, o.id = s.of = Level::OWN, o.text = k.name;
    q.change.push_back(Building::set(o));
    q.change.back().id = 0;
    int id = Level::OWN + 1;
    for (Edit e : k.part) e.id = id++, q.change.push_back({0, true, 0, Level::line(e)});
    s.id = id, q.change.push_back({0, true, 0, Level::line(s)});
    building.ask(std::move(q), [this, name = k.name](int id, const std::string &why) {
      if (!id) return refuse(why);
      snd.play(SX_LAND, .5f);
      const Edit *e = gLevel.find(id);
      if (full && !hand.id && hand.kind == ED_STAND && !hand.of && e) hand.of = e->of;  // from now on it is one of the level
      const auto &v = shelf(SKATE);
      for (size_t i = 0; e && i < v.size(); i++)
        if (v[i].kind == ED_STAND && v[i].what == e->of) ware[SKATE] = (int)i;
    });
  }
  // The lock of what is under the cross, of what is selected, or of all that he has chosen: on if one of those has none, and else off.
  void lock() {
    std::vector<int> ids = some;
    if (ids.empty()) {
      if (inside) return tell("It is open. A lock is for a whole object: close it first.");
      if (full && !(resting() && hand.id)) return tell("Put it down first. Then it can be locked.");
      const Edit &e = full ? hand : under.e;
      if (!full && (!under.on || under.city)) return tell("Point to a shape or an object to lock it.");
      if (e.kind != ED_SHAPE && e.kind != ED_STAND) return tell("Only shapes and objects have a lock.");
      ids = {e.id};
    }
    if (full) drop();
    bool on = false;
    std::vector<ChangeS> c;
    for (int id : ids)
      if (const Edit *e = gLevel.find(id)) on |= !e->locked;
    for (int id : ids)
      if (const Edit *q = gLevel.find(id); q && q->locked != on) {
        Edit e = *q;
        e.locked = on, c.push_back(Building::set(e));
      }
    building.change(std::move(c), [this, on, n = (int)ids.size()](int id, const std::string &why) {
      if (!id) return refuse(why);
      snd.play(SX_CLICK, .5f, 0, on ? .7f : 1.2f);
      tell(on ? fmt("Locked. Nobody can change %s now. ; takes the lock off.", n > 1 ? "them" : "it") : "Not locked any more.", 0x7dff9a);
    });
  }
  // SHIFT and a click: one more, or one less, of those that he has chosen together.
  void choose() {
    if (resting() && hand.kind != ED_PROP && hand.id && (hand.kind == ED_SHAPE || hand.kind == ED_STAND)) some = {hand.id};
    drop();
    if (!under.on || under.city || (under.e.kind != ED_SHAPE && under.e.kind != ED_STAND)) return tell("Point to a shape or an object.");
    const auto i = std::find(some.begin(), some.end(), under.e.id);
    if (i != some.end())
      some.erase(i);
    else if (some.size() >= (size_t)Level::PARTS)
      return tell("An object has 30 parts at most.");
    else
      some.push_back(under.e.id);
    snd.play(SX_CLICK, .4f, 0, 1.4f);
  }
  static std::string freshName() {
    for (int n = 1;; n++) {
      const std::string s = fmt("OBJECT %d", n);
      auto same = [&](const std::string &q) { return q == s; };
      if (std::none_of(gLevel.list.begin(), gLevel.list.end(), [&](const Edit &e) { return e.kind == ED_OBJECT && same(e.text); }) &&
          std::none_of(objectFiles.all.begin(), objectFiles.all.end(), [&](const ObjectFiles::Kept &k) { return same(k.name); }))
        return s;
    }
  }
  // Those that he has chosen become one object, under the name that he has typed.
  void unite() {
    AskS q;
    q.what = WANT_OBJECT;
    Edit o;
    o.kind = ED_OBJECT, o.id = Level::OWN, o.text = naming.text;
    if (const char *no = Level::check(o)) return refuse(no);
    q.change.push_back({0, true, 0, Level::line(o)});
    for (int id : some) q.change.push_back({id, true, Building::sum(id), ""});
    building.ask(std::move(q), [this](int id, const std::string &why) {
      if (!id) return refuse(why);
      naming.open = false, some.clear();
      snd.play(SX_LAND, .5f);
      const Edit *e = gLevel.find(id);
      const bool kept = e && keep(e->of, false);
      tell(kept ? "One object now. It is under \"My objects\", in every level." : "One object now. It is under \"My objects\".", 0x7dff9a);
    });
  }
  static bool keep(int object, bool again) {
    const Edit *o = gLevel.find(object);
    return o && objectFiles.keep(o->text, gLevel.pieces(object), again);
  }
  void apart() {
    building.want(WANT_APART, inside, [this](int id, const std::string &why) {
      if (!id) return refuse(why);
      inside = 0;
      snd.play(SX_CLICK, .5f, 0, .8f);
      tell("Taken apart. The other copies stay as they are.");
    });
  }
  // The shape under the cross gets the look of the brush. alike: and every part of the same object that looks the same.
  void dab(bool alike) {
    if (!under.on || under.city || (under.e.kind != ED_SHAPE && under.e.kind != ED_STAND)) return tell("Point to a shape. Everything else keeps its colours.");
    const int id = under.e.kind == ED_STAND ? under.part : under.e.id;
    const Edit *e = gLevel.find(id);
    if (!e) return;
    std::vector<ChangeS> c;
    auto wear = [&](Edit k) {
      if (k.shape.look == brush.look && k.shape.colour == brush.colour) return;
      k.shape.look = brush.look, k.shape.colour = brush.colour;
      c.push_back(Building::set(k));
    };
    if (alike && e->part())
      for (const Edit *q : gLevel.pieces(e->of)) {
        if (q->shape.look == e->shape.look && q->shape.colour == e->shape.colour) wear(*q);
      }
    else
      wear(*e);
    if (c.empty()) return tell("It looks like that already.");
    building.change(std::move(c), [this](int id, const std::string &why) { id ? snd.play(SX_LAND, .4f, 0, 1.3f) : refuse(why); });
  }
  // ---- fronts on the sides of shapes ----
  void lookFronts() { fronts.look(eye, dir(), hit ? len(at - eye) : FAR_); }
  void frontKeys(Input &in, float dt) {
    auto hit_ = [&](Key k) {
      const bool h = in.hit[k];
      in.hit[k] = false;
      return h;
    };
    const bool quick = in.down[K_MANUAL];
    lookFronts();
    if (const int d = hit_(K_CAM) - hit_(K_REPLAY)) {
      const bool taken = fronts.taken();
      const int of = fronts.of, at_ = fronts.at;
      fronts.take(((fronts.full ? fronts.hand.kind + d : fronts.hand.kind) + FRONT_N) % FRONT_N);
      if (taken) fronts.of = of, fronts.at = at_;  // another kind in its place
      ware[SKATE] = PC_N + RS_N + SHAPE_LOOK_N + fronts.hand.kind, snd.play(SX_CLICK, .3f, 0, 1.6f);
    }
    if (fronts.full) {
      static const Key K[2][2] = {{K_TRE, K_IMP}, {K_HEEL, K_HARD}};
      bool first = false;
      int d[2];
      for (int i = 0; i < 2; i++) {
        const int h = hit_(K[i][1]) - hit_(K[i][0]);
        d[i] = h ? h : in.down[K[i][1]] - in.down[K[i][0]];
        first |= h != 0;
      }
      if (first)
        linesT = .35f;
      else if (d[0] || d[1])
        linesT -= dt;
      if (first || linesT <= 0) {
        if (!first) linesT += .08f;
        if (d[0] && fronts.widen(d[0], quick)) light(PK_LONG);
        if (d[1] && fronts.raise(d[1], quick)) light(PK_HIGH);
      }
      if (const int n = hit_(K_SHOVE) - hit_(K_KICK) + (wheel > 0) - (wheel < 0))
        if (fronts.name(n)) light(PK_TURN);
      if (const int n = hit_(K_HORN) - hit_(K_BOARD)) fronts.look(n), light(PK_LIFT);
      if (const int n = hit_(K_METHOD) - hit_(K_INDY)) fronts.trim(n), light(PK_WIDE);
    }
    wheel = 0;
    const Edit *e = fronts.hit ? gLevel.find(fronts.e.id) : nullptr;
    const bool on = e && fronts.over >= 0 && fronts.over < (int)e->shape.fronts.size();
    if (hit_(K_FIRE)) {
      if (fronts.full) {
        if (!fronts.no.empty()) return refuse(fronts.no);
        const Edit o = fronts.put();
        const bool taken = fronts.taken();
        if (e && *e == o) return fronts.drop();  // it is where it was
        std::vector<ChangeS> c = {Building::set(o)};
        if (const Edit *q = taken && fronts.of != o.id ? gLevel.find(fronts.of) : nullptr) c.push_back(Building::set(FrontTool::without(*q, fronts.at)));
        return building.change(std::move(c), [this, taken](int id, const std::string &why) {
          if (!id) return refuse(why);
          if (taken) fronts.drop();
          snd.play(SX_LAND, .5f, 0, 1.1f);
        });
      }
      if (!on) return tell("Point to a front to take it, or press Z or C for a new one.");
      if (e->locked) return tell("It is locked. ; takes the lock off.");
      fronts.hand = e->shape.fronts[(size_t)fronts.over], fronts.full = true, fronts.of = e->id, fronts.at = fronts.over;
      ware[SKATE] = PC_N + RS_N + SHAPE_LOOK_N + fronts.hand.kind, snd.play(SX_CLICK, .4f, 0, 1.4f);
    }
    if (hit_(K_ENTER)) {
      if (!on) return tell("Point to a front to have another one like it.");
      fronts.hand = e->shape.fronts[(size_t)fronts.over], fronts.full = true, fronts.of = 0, fronts.at = -1;
      ware[SKATE] = PC_N + RS_N + SHAPE_LOOK_N + fronts.hand.kind, snd.play(SX_CLICK, .4f, 0, 1.4f);
    }
    if (hit_(K_X)) {
      const Edit *q = fronts.taken() ? gLevel.find(fronts.of) : on ? e : nullptr;
      if (!q) return fronts.full ? fronts.drop() : tell("There is no front here to take away.");
      building.change({Building::set(FrontTool::without(*q, fronts.taken() ? fronts.at : fronts.over))}, [this](int id, const std::string &why) {
        if (!id) return refuse(why);
        fronts.drop();
        snd.play(SX_CLICK, .5f, 0, .8f);
        tell("Gone. T brings it back.");
      });
    }
    if (hit_(K_AIM)) fronts.full ? fronts.drop() : fronts.take(fronts.hand.kind);
    hit_(K_OLLIE);
  }
  // What a click with a wall or a whole building makes of the shape under the cross, in p. Says why not, or nullptr.
  const char *dressed(Edit &p, bool all) const {
    if (!fronts.hit) return "point to a flat upright side of a shape";
    const Edit *e = gLevel.find(fronts.e.id);
    if (!e) return "it is gone";
    if (e->locked || fronts.e.locked) return "it is locked. ; takes the lock off";
    p = *e;
    if (const char *no = above.put(p, fronts.side, all)) return no;
    return Level::check(p);
  }
  void wallKeys(Input &in, float dt) {
    auto hit_ = [&](Key k) {
      const bool h = in.hit[k];
      in.hit[k] = false;
      return h;
    };
    const bool quick = in.down[K_MANUAL];
    fronts.full = false;
    lookFronts();
    if (const int d = hit_(K_CAM) - hit_(K_REPLAY))
      above.take(WallTool::turned(above.entry(), d, ABOVE_N + WallTool::dresses())), ware[SKATE] = PC_N + RS_N + SHAPE_LOOK_N + FRONT_N + above.entry(),
                                                                                     snd.play(SX_CLICK, .3f, 0, 1.6f);
    WallAbove &h = above.hand;
    const int look = hit_(K_HORN) - hit_(K_BOARD), wall = hit_(K_SHOVE) - hit_(K_KICK) + (wheel > 0) - (wheel < 0), trim = hit_(K_METHOD) - hit_(K_INDY);
    static const Key K[2][2] = {{K_TRE, K_IMP}, {K_HEEL, K_HARD}};
    int d[2];
    bool first = false;
    for (int i = 0; i < 2; i++) {
      const int n = hit_(K[i][1]) - hit_(K[i][0]);
      d[i] = n ? n : in.down[K[i][1]] - in.down[K[i][0]];
      first |= n != 0;
    }
    wheel = 0;
    if (look) (above.whole ? above.look : h.look) = WallTool::turned(above.whole ? above.look : h.look, look, WallAbove::LOOKS + 1), light(PK_LIFT);
    if (!above.whole) {
      if (wall) WallTool::paint(h.wall, wall), light(PK_TURN);
      if (trim) WallTool::paint(h.trim, trim), light(PK_WIDE);
      if (first)
        linesT = .35f;
      else if (d[0] || d[1])
        linesT -= dt;
      if (first || linesT <= 0) {
        if (!first) linesT += .08f;
        const int by = quick ? 20 : 100;
        if (d[0]) h.first = std::min(std::max(h.first + d[0] * by, 0), 39000), light(PK_LONG);
        if (d[1]) h.floor = std::min(std::max(h.floor + d[1] * by, (int)WallAbove::LOWEST), (int)WallAbove::HIGHEST), light(PK_HIGH);
      }
    }
    const Edit *e = fronts.hit ? gLevel.find(fronts.e.id) : nullptr;
    if (hit_(K_FIRE)) {
      Edit p;
      if (const char *no = dressed(p, quick)) return refuse(no);
      if (*e == p) return tell("It looks like that already.");
      building.change({Building::set(p)}, [this](int id, const std::string &why) { id ? snd.play(SX_LAND, .5f, 0, 1.1f) : refuse(why); });
    }
    if (hit_(K_ENTER)) {
      const WallAbove *q = e ? e->shape.aboveOf(fronts.side) : nullptr;
      if (!q) return tell("Point to a side with windows to take them from there.");
      above.whole = false, h = *q, ware[SKATE] = PC_N + RS_N + SHAPE_LOOK_N + FRONT_N + above.entry(), snd.play(SX_CLICK, .4f, 0, 1.4f);
    }
    if (hit_(K_X)) {
      if (!e) return tell("There is nothing here to take away.");
      Edit p = *e;
      if (above.whole)
        p.shape.above.clear(), p.shape.fronts.clear();
      else if (quick)
        p.shape.above.clear();
      else
        WallTool::take_(p, fronts.side);
      if (p == *e) return tell("There is nothing here to take away.");
      building.change({Building::set(p)}, [this](int id, const std::string &why) {
        if (!id) return refuse(why);
        snd.play(SX_CLICK, .5f, 0, .8f);
        tell("Gone. T brings it back.");
      });
    }
    if (hit_(K_AIM)) above.on = false;
    hit_(K_OLLIE);
  }
  // The keys while he paints, while a shape is open, and while several things are chosen. All others go on as always.
  void shapeKeys(Input &in, float dt) {
    auto hit_ = [&](Key k) {
      const bool h = in.hit[k];
      in.hit[k] = false;
      return h;
    };
    if (inside && !gLevel.find(inside)) inside = 0;
    if (group == SKATE && (in.hit[K_FIRE] || in.hit[K_ENTER])) point();
    some.erase(std::remove_if(some.begin(), some.end(), [](int id) { return !gLevel.find(id); }), some.end());
    if (brush.on) {
      if (const int d = hit_(K_CAM) - hit_(K_REPLAY)) brush.take((brush.look + d + SHAPE_LOOK_N) % SHAPE_LOOK_N), ware[SKATE] = PC_N + RS_N + brush.look;
      if (const int d = hit_(K_SHOVE) - hit_(K_KICK) + (wheel > 0) - (wheel < 0)) brush.turn(d), light(PK_TURN);
      wheel = 0;
      if (hit_(K_FIRE)) dab(in.down[K_MANUAL]);
      if (hit_(K_ENTER)) {
        const Edit *e = !under.on || under.city ? nullptr : gLevel.find(under.e.kind == ED_STAND ? under.part : under.e.id);
        if (e && e->kind == ED_SHAPE)
          brush.look = e->shape.look, brush.colour = e->shape.colour, ware[SKATE] = PC_N + RS_N + brush.look, light(PK_TURN), snd.play(SX_CLICK, .4f, 0, 1.4f);
        else
          tell("Point to a shape to take its look.");
      }
      if (hit_(K_AIM)) brush.on = false;
      hit_(K_X), hit_(K_OLLIE);
      return;
    }
    if (fronts.on) {
      if (group != SKATE) return void(fronts.on = false);
      return frontKeys(in, dt);
    }
    if (above.on) {
      if (group != SKATE) return void(above.on = false);
      return wallKeys(in, dt);
    }
    if (lines.on) {
      if (!full || hand.kind != ED_SHAPE) return void(lines.on = false);
      if (const int d = hit_(K_CAM) - hit_(K_REPLAY)) lines.choose(d), snd.play(SX_CLICK, .3f, 0, 1.6f);
      const bool quick = in.down[K_MANUAL];
      const char *no = nullptr;
      static const Key K[3][2] = {{K_TRE, K_IMP}, {K_HEEL, K_HARD}, {K_KICK, K_SHOVE}};
      int d[3], first = 0;
      for (int i = 0; i < 3; i++) {
        const int h = hit_(K[i][1]) - hit_(K[i][0]);
        d[i] = in.down[K[i][1]] - in.down[K[i][0]];
        if (h) d[i] = h, first = 1;
      }
      int side = arrow[1] - arrow[0], ahead = arrow[3] - arrow[2];
      if (arrowed[0] || arrowed[1] || arrowed[2] || arrowed[3]) first = 1, side = arrowed[1] - arrowed[0], ahead = arrowed[3] - arrowed[2];
      std::fill(arrowed, arrowed + 4, 0);
      if (first)
        linesT = .35f;
      else if (d[0] || d[1] || d[2] || side || ahead)
        linesT -= dt;
      if (first || linesT <= 0) {
        if (!first) linesT += quick ? .15f : .06f;
        const float by = quick ? 1.f : .1f;
        if (d[0]) no = lines.widen(hand, d[0] * by), light(PK_LONG);
        if (d[1]) no = lines.pull(hand, d[1] * by), light(PK_HIGH);
        if (d[2]) no = lines.bend(hand, d[2] * 50), light(PK_TURN);
        if (side || ahead) {  // along the axis of the shape that is nearest to where he looks
          const int q = (int)roundf((yaw - lines.yaw) / (PI / 2)) & 3;
          static const int C[4] = {1, 0, -1, 0}, S[4] = {0, 1, 0, -1};
          const int x = C[q] * ahead - S[q] * side, z = S[q] * ahead + C[q] * side, far = quick ? 200 : 20;
          const bool lies = lines.now.kind == ShapeLines::TOP || lines.now.kind == ShapeLines::UNDER;  // there the texture goes where he looks, too
          no = lines.now.kind == ShapeLines::CORNER ? lines.move(hand, x * by, z * by) : lines.slide(hand, (lies ? x : side) * far, (lies ? z : ahead) * far);
        }
        if (no && !first) no = nullptr;  // held at a limit: he has been told
      }
      if (hit_(K_ENTER)) no = lines.split(hand), snd.play(SX_CLICK, .4f, 0, 1.4f);
      if (hit_(K_X)) no = lines.drop(hand), snd.play(SX_CLICK, .5f, 0, .8f);
      if (no) refuse(no);
      if (hit_(K_FIRE)) aimLine();
      if (hit_(K_AIM)) lines.on = false;
      if (hit_(K_OLLIE)) {
        const char *none = lines.plain(hand);
        none ? refuse(none) : snd.play(SX_CLICK, .5f, 0, 1.2f);
      }
      return;
    }
    if (group != SKATE) return;
    if (!some.empty() && !full) {
      if (hit_(K_ENTER)) naming.ask(freshName());
      if (hit_(K_AIM)) some.clear();
      if (hit_(K_X)) {
        std::vector<ChangeS> c;
        for (int id : some) c.push_back(Building::take(id));
        building.change(std::move(c), [this](int id, const std::string &why) {
          if (!id) return refuse(why);
          some.clear();
          snd.play(SX_CLICK, .5f, 0, .8f);
          tell("Gone. T brings them back.");
        });
      }
    }
    if (in.hit[K_FIRE] && in.down[K_MANUAL] && !inside && (!full || resting())) return hit_(K_FIRE), choose();
    if (in.hit[K_FIRE]) some.clear();
    if (full && in.hit[K_ENTER] && hand.kind == ED_SHAPE) {
      hit_(K_ENTER);
      if (!aims()) return tell("Point to where it is to stand.");
      if (!pinned) pinned = true, pin();
      lines.open(hand);
      return;
    }
    if (full && in.hit[K_ENTER] && hand.kind == ED_STAND) {
      hit_(K_ENTER);
      if (!resting()) return tell(hand.id ? "Click first, to keep it there." : "Put it down first, then select it.");
      const int id = hand.id;
      drop();
      inside = id;
      return tell("It is open. What you change here changes all its copies.");
    }
    if (inside && !full) {
      if (hit_(K_AIM)) return void(inside = 0);
      if (hit_(K_OLLIE)) {
        const Edit *e = gLevel.find(inside);
        tell(e && keep(e->of, true) ? "Kept as it is now, for other levels." : "It cannot be written to the disk.");
      }
      if (!under.on && hit_(K_ENTER)) apart();
    }
    if (full && !pinned && !hand.id && hand.kind == ED_STAND && hand.of && in.hit[K_X]) {
      const int n = copies(hand.of);
      hit_(K_X);
      if (n) return tell(fmt("%d of it stand in this level. Take those away first.", n));
      building.change({Building::take(hand.of)}, [this](int id, const std::string &why) {
        if (!id) return refuse(why);
        drop();
        tell("This level does not have it any more. T brings it back.");
      });
    }
  }
  float linesT = 0;
  static int copies(int object) {
    return (int)std::count_if(gLevel.list.begin(), gLevel.list.end(), [&](const Edit &e) { return e.kind == ED_STAND && e.of == object; });
  }
  // The part of the open shape that the cross is closest to.
  void aimLine() {
    const vec3 d = dir();
    float best = .06f;  // of the distance
    bool any = false;
    for (const ShapeLines::Part &p : lines.parts()) {
      const vec3 to = lines.spot(hand, p) - eye;
      const float k = len(norm(to) - d);
      if (dot(to, d) > 0 && k < best) best = k, lines.now = p, any = true;
    }
    any ? snd.play(SX_CLICK, .3f, 0, 1.6f) : tell("Point to one of the dots, or use Z and C.");
  }
  void remove() {
    if (full && pinned) {
      if (hand.jobs()) return tell("A job needs this. F opens its sheet, where it can be closed.");
      return building.change({city ? Building::set(hide) : Building::take(hand.id)}, [this](int id, const std::string &why) {
        if (!id) return refuse(why);
        full = pinned = false, holding = 0;
        snd.play(SX_CLICK, .5f, 0, .8f);
        tell("Gone. T brings it back.");
      });
    }
    if (full) return drop();
    if (!under.on) return tell("There is nothing here to take away.");
    if (under.e.kind == ED_HOUSE) return raze();
    if (under.city && under.e.jobs()) return tell("A job needs this. F opens its sheet, where it can be closed.");
    building.change({under.city ? Building::set(hides()) : Building::take(under.e.id)}, [this, back = under.hidden](int id, const std::string &why) {
      if (!id) return refuse(why);
      snd.play(SX_CLICK, .5f, 0, .8f);
      tell(back ? "It is back." : "Gone. T brings it back.");
    });
  }
  // Something about the map: the host does it as soon as nobody is reading the land. quiet: a brush, which says nothing as long as it works.
  void shapeMap(const MapStep &s, bool quiet) {
    AskS q;
    q.what = WANT_MAP, q.step = s;
    if (quiet && gGuest) return building.ask(std::move(q));  // he sees what comes of it
    building.ask(std::move(q), [this, quiet, line = s.what == MapStep::ROAD || s.what == MapStep::HIGH_ROAD || s.what == MapStep::PATH || map.slope()
        || map.bores()](int id,
        const std::string &why) {
      if (!id) return refuse(why);
      if (quiet) return;
      snd.play(SX_LAND, .5f);
      sayT = 0;
      if (line) map.p.clear();
    });
  }
  // ---- a part out of blocks in the hand ----
  void keepPart() {
    if (map.now().kind == MapTool::GROUND) {
      if (const char *no = landFiles.keep(naming.text, map.land_.part)) return refuse(no);
      naming.open = false;
      snd.play(SX_LAND, .5f);
      return tell("Kept. It is under \"Kept land\", for every map of your own.", 0x7dff9a);
    }
    if (const char *no = partFiles.keep(naming.text, map.hand.part)) return refuse(no);
    naming.open = false;
    snd.play(SX_LAND, .5f);
    tell("Kept. It is under \"Kept parts\", for every map of your own.", 0x7dff9a);
  }
  // what: COPY, MOVE or PUT. A copy whose original has changed since, perhaps by the copy before, is sent as what it is in his hand.
  void layPart(int what, const BlockPart::Put &q, bool again = false) {
    PartHand &h = map.hand;
    if (what == MapStep::PUT && h.gave != h.sum) {
      for (MapStep &s : h.give()) shapeMap(s, true);
      h.gave = h.sum, map.land_.gave = -1;  // everybody keeps one part of his, of either kind
    }
    AskS a;
    a.what = WANT_MAP, a.step = h.step(what, q);
    building.ask(std::move(a), [this, what, q, again](int id, const std::string &why) {
      if (!id && !again && map.hand.on && what == MapStep::PUT && why == MapRoom::RESEND) return map.hand.gave = -1, layPart(what, q, true);
      if (!id && !again && map.hand.on && what == MapStep::COPY && why == MapRoom::CHANGED) return layPart(MapStep::PUT, q);
      if (!id) return refuse(why);
      snd.play(SX_LAND, .5f);
      sayT = 0;
      map.hand.set = false;
      if (what == MapStep::MOVE) map.hand.drop();
    });
  }
  void partKeys(Input &in, float dt) {
    PartHand &h = map.hand;
    auto hit_ = [&](Key k) {
      const bool v = in.hit[k];
      in.hit[k] = false;
      return v;
    };
    if (const int d = hit_(K_SHOVE) - hit_(K_KICK) + (wheel > 0) - (wheel < 0)) h.spin(d), sayT = 0, light(PK_TURN), snd.play(SX_CLICK, .3f, 0, 1.6f);
    wheel = 0;
    if (hit_(K_V)) h.flip(), snd.play(SX_CLICK, .3f, 0, 1.4f);
    // By single steps, and more while a key is held.
    static const struct {
      Key less, more;
      int light;
    } K[4] = {{K_TRE, K_IMP, PK_LONG}, {K_HEEL, K_HARD, PK_HIGH}, {K_INDY, K_METHOD, PK_WIDE}, {K_BOARD, K_HORN, PK_LIFT}};
    int d = 0, which = -1;
    for (int i = 0; i < 4; i++)
      if (const int e = in.down[K[i].more] - in.down[K[i].less]) d = e, which = i;
    bool now = false;
    for (int i = 0; i < 4; i++)
      if (const int e = hit_(K[i].more) - hit_(K[i].less)) d = e, which = i, now = true;
    if (now) partT = .4f;
    else if (which >= 0 && which != 2 && (partT -= dt) <= 0) partT += .08f, now = true;
    if (now) h.change(which, d, in.down[K_MANUAL]), sayT = 0, light(K[which].light);
    const bool there = hit || h.set;
    if (hit_(K_OLLIE)) {
      if (h.set) h.set = false;
      else if (hit) h.setAt = map.put(at), h.set = true;
      else tell("Point to where it is to be.");
    }
    if (hit_(K_FIRE)) there ? layPart(h.kept < 0 ? MapStep::COPY : MapStep::PUT, map.put(at)) : tell("Point to where it is to be.");
    if (hit_(K_ENTER)) {
      if (!there) tell("Point to where it is to be.");
      else if (h.kept >= 0) tell("A kept part can only be copied. A click puts it down.");
      else if (h.times > 1) tell("Only one can be moved. U takes back the row.");
      else layPart(MapStep::MOVE, PartHand::alone(map.put(at)));
    }
    hit_(K_X);
    if (hit_(K_AIM)) h.set ? h.set = false : h.on = false;
  }
  // ---- land in the hand ----
  void layLand(const LandPart::Put &q, bool again = false) {
    LandHand &h = map.land_;
    if (h.gave != h.sum) {
      for (MapStep &s : MapStep::give(h.part.zip(), true)) shapeMap(s, true);
      h.gave = h.sum, map.hand.gave = -1;  // everybody keeps one part of his, of either kind
    }
    AskS a;
    a.what = WANT_MAP, a.step = MapStep::lay(h.sum, q);
    building.ask(std::move(a), [this, q, again](int id, const std::string &why) {
      if (!id && !again && map.land_.on && why == MapRoom::RESEND) return map.land_.gave = -1, layLand(q, true);
      if (!id) return refuse(why);
      snd.play(SX_LAND, .5f);
      sayT = 0;
      map.land_.set = false;
    });
  }
  void landKeys(Input &in, float dt) {
    LandHand &h = map.land_;
    auto hit_ = [&](Key k) {
      const bool v = in.hit[k];
      in.hit[k] = false;
      return v;
    };
    const int spin = hit_(K_SHOVE) - hit_(K_KICK) + (wheel > 0) - (wheel < 0);
    wheel = 0;
    // By single steps, and more while a key is held.
    static const struct {
      Key less, more;
      int light;
    } K[4] = {{K_TRE, K_IMP, PK_LONG}, {K_INDY, K_METHOD, PK_WIDE}, {K_HEEL, K_HARD, PK_HIGH}, {K_BOARD, K_HORN, PK_LIFT}};
    int d = 0, which = -1;
    for (int i = 0; i < 4; i++)
      if (const int e = in.down[K[i].more] - in.down[K[i].less]) d = e, which = i;
    bool now = false;
    for (int i = 0; i < 4; i++)
      if (const int e = hit_(K[i].more) - hit_(K[i].less)) d = e, which = i, now = true;
    if (now) partT = .4f;
    else if (which >= 0 && (partT -= dt) <= 0) partT += .05f, now = true;
    if (now && (which >= 2) == h.on) {
      const bool much = in.down[K_MANUAL];
      if (which < 2) h.grow(which, d * (much ? 10 : 1));
      if (which == 2) h.soft = std::max(0, std::min((int)LandPart::SOFT, h.soft + d));
      if (which == 3) h.lift(d * (much ? 1.f : .125f));
      sayT = 0, light(K[which].light);
    }
    const bool there = hit || h.set;
    if (!h.on) {
      hit_(K_OLLIE), hit_(K_V), hit_(K_ENTER), hit_(K_X);
      if (hit_(K_FIRE)) {
        const char *no = map.now().type ? h.holdKept(h.kept) : hit ? h.grab(at) : "Point to the land that you want.";
        if (no) tell(no);
        else snd.play(SX_CLICK, .4f, 0, 1.4f);
      }
      if (hit_(K_AIM)) group = last, drop();
      return;
    }
    if (spin) h.spin(spin), sayT = 0, light(PK_TURN), snd.play(SX_CLICK, .3f, 0, 1.6f);
    if (hit_(K_V)) h.flip(), snd.play(SX_CLICK, .3f, 0, 1.4f);
    if (hit_(K_OLLIE)) {
      if (h.set) h.set = false;
      else if (hit) h.setAt = h.place(at), h.set = true;
      else tell("Point to where it is to be.");
    }
    if (hit_(K_FIRE)) {
      if (!there) tell("Point to where it is to be.");
      else if (const LandPart::Put q = h.place(at); h.tally(q).no) refuse(h.tally(q).no);
      else layLand(q);
    }
    hit_(K_X), hit_(K_ENTER);
    if (hit_(K_AIM)) h.set ? h.set = false : h.on = false;
  }
  bool landEvent(int code) {  // [ ] , . ;
    LandHand &h = map.land_;
    sayT = 0;
    if (code == 33 || code == 30) return h.cover = code == 30, light(PK_INK), true;
    if (code == 41) return naming.ask(landFiles.fresh(), true), true;
    if (code != 43 && code != 47) return false;
    if (h.kept < 0) return tell("\"Kept land\" in the catalogue has the others."), true;
    return h.holdKept(h.kept + (code == 43 ? -1 : 1)), true;
  }
  // From one floating piece to the next. X takes away the one that is shown, wherever the cross is.
  void lookAt(const LooseBlocks &q) {
    eye = LooseList::seenFrom(q);
    const vec3 d = norm(LooseList::middle(q) - eye);
    yaw = atan2f(d.z, d.x), pitch = clampf(-asinf(d.y), -1.45f, 1.5f);
    point();
  }
  void looseKeys(Input &in) {
    if (const int d = (int)in.hit[K_SHOVE] - (int)in.hit[K_KICK] + (wheel > 0) - (wheel < 0)) {
      map.loose.next(d), light(PK_TURN);
      if (map.loose.it()) lookAt(*map.loose.it());
      else tell("Nothing hangs in the air on this map.");
    }
    wheel = 0;
    if (in.hit[K_X]) {
      if (const LooseBlocks *q = map.loose.it()) shapeMap(LooseList::step(*q), false);
      else tell("Nothing hangs in the air on this map.");
    }
    in.hit[K_SHOVE] = in.hit[K_KICK] = in.hit[K_X] = false;
  }
  bool partEvent(int code) {  // [ ] , . ;
    PartHand &h = map.hand;
    sayT = 0;  // what he was told about it is over
    if (code == 33 || code == 30) return h.pieces = code == 30, light(PK_INK), true;
    if (code == 41) return naming.ask(partFiles.fresh(), true), true;
    if (code != 43 && code != 47) return false;
    if (h.kept < 0) return tell("\"Kept parts\" in the catalogue has the others."), true;
    return map.holdKept(h.kept + (code == 43 ? -1 : 1)), true;
  }
  // A tree of the map stands where he has it, or goes.
  void plant(const MapStep &s) {
    AskS q;
    q.what = WANT_MAP, q.step = s;
    building.ask(std::move(q), [this, away = s.type == 1, moved = s.id > 0](int id, const std::string &why) {
      if (!id) return refuse(why);
      snd.play(away ? SX_CLICK : SX_LAND, .5f, 0, away ? .8f : 1.f);
      if (moved) trees.on = false;  // of new ones he puts down one after the other
      if (away) tell("Gone. T brings it back.");
    });
  }
  // The keys while a tree is in his hand, or under the cross. All others go on as always.
  void treeKeys(Input &in, float dt) {
    auto hit_ = [&](Key k) {
      const bool h = in.hit[k];
      in.hit[k] = false;
      return h;
    };
    if (!trees.on) {
      if (group != PROP || full || !trees.there()) return;
      const int n = trees.over;
      if (hit_(K_FIRE)) trees.take(n, false), snd.play(SX_CLICK, .4f, 0, 1.4f);
      else if (hit_(K_ENTER)) trees.take(n, true), snd.play(SX_CLICK, .4f, 0, 1.4f);
      else if (hit_(K_X)) plant(trees.away(n));
      return;
    }
    if (trees.i >= 0 && !(Trees::at(cellMap(), trees.i) == trees.was)) {
      trees.on = false;
      return tell("Somebody has changed that tree.");
    }
    if (trees.grow(in.down[K_IMP] - in.down[K_TRE], in.down[K_MANUAL], dt)) light(PK_LONG);
    if (hit_(K_FIRE)) {
      if (trees.same()) trees.on = false;
      else if (!hit) tell("Point to the ground.");
      else if (const char *no = trees.no()) refuse(no);
      else plant(trees.step());
    }
    if (hit_(K_AIM)) trees.on = false;
    if (hit_(K_X)) trees.i >= 0 ? plant(trees.away(trees.i)) : void(trees.on = false);
    hit_(K_ENTER), hit_(K_OLLIE);
  }
  // The keys of the scene. All others that would build something do nothing meanwhile.
  void sceneKeys(Input &in, float dt) {
    auto hit_ = [&](Key k) {
      const bool h = in.hit[k];
      in.hit[k] = false;
      return h;
    };
    const int first = in.hit[K_SHOVE] - in.hit[K_KICK] + (wheel > 0) - (wheel < 0), d = first ? first : in.down[K_SHOVE] - in.down[K_KICK];
    wheel = 0;
    if (first) hourT = .4f, scene.turn(first), light(PK_TURN);
    else if (d && (hourT -= dt) <= 0) hourT += .07f, scene.turn(d), light(PK_TURN);
    hit_(K_SHOVE), hit_(K_KICK);
    if (hit_(K_OLLIE)) scene.still ? scene.use(Setting::CLOCK) : scene.hold(gEnv.hour), light(PK_TURN);
    static const struct {
      Key a, b;
      int entry;
    } K[] = {{K_TRE, K_IMP, Setting::CARS}, {K_HEEL, K_HARD, Setting::WALKERS}, {K_INDY, K_METHOD, Setting::BIRDS}, {K_BOARD, K_HORN, Setting::SKY}};
    for (int i = 0; i < 4; i++) {
      const bool a = hit_(K[i].a), b = hit_(K[i].b);
      if (a || b) scene.use(K[i].entry), light(i), snd.play(SX_CLICK, .3f, 0, 1.6f);
    }
    if (hit_(K_X)) scene = Setting(), tell("Everything is as in the game.");
    if (hit_(K_AIM)) group = last, drop();
    for (Key k : {K_FIRE, K_ENTER, K_V}) in.hit[k] = false;
  }
  float partT = 0;  // the same for a part in the hand
  // One house: the keys are about the one that he has chosen, or else about a new one at the cross.
  float homeT = 0;  // until a size goes on by itself
  void homeKeys(Input &in, float dt) {
    auto hit_ = [&](Key k) {
      const bool h = in.hit[k];
      in.hit[k] = false;
      return h;
    };
    if (!home.follow(hit && !map.over.kind, at)) tell("That house is another one now.");
    static const Key K[3][2] = {{K_HEEL, K_HARD}, {K_TRE, K_IMP}, {K_INDY, K_METHOD}};
    int d[3], any = 0;
    for (int i = 0; i < 3; i++) d[i] = i && home.chosen() ? 0 : in.down[K[i][1]] - in.down[K[i][0]], any |= d[i];
    if (!any) homeT = 0;
    else if (homeT == 0 || (homeT -= dt) <= 0) {
      homeT = homeT == 0 ? .35f : .08f;
      if (d[0]) home.grow(d[0]), light(PK_HIGH);
      if (d[1]) home.size(0, d[1]), light(PK_LONG);
      if (d[2]) home.size(1, d[2]), light(PK_WIDE);
    }
    const char *no = nullptr;
    if (const int t = hit_(K_SHOVE) - hit_(K_KICK) + (wheel > 0) - (wheel < 0)) no = home.colour(t > 0 ? 1 : -1), light(PK_TURN);
    wheel = 0;
    const bool house = map.over.kind == Structure::HOUSE;
    if (hit_(K_ENTER)) {
      if (const MapHouse *h = house ? Homes::find(cellMap(), map.over.house) : nullptr) home.copy(*h), light(PK_INK), snd.play(SX_CLICK, .4f, 0, 1.4f);
      else no = "Point to a house to take its look.";
    }
    if (hit_(K_FIRE)) {
      if (home.chosen() && home.look.none()) home.leave();
      else if (!home.chosen() && house) map.over.large ? no = "That is too large to be changed." : (home.take(map.over.house), snd.play(SX_CLICK, .4f, 0, 1.4f), nullptr);
      else if (!home.chosen() && (!hit || map.over.kind)) no = hit ? "These are blocks. Point to a house, or to the ground beside a street." : "Point to a house, or to the ground beside a street.";
      else if (home.no) refuse(home.no);
      else {
        AskS q;
        q.what = WANT_MAP, q.step = home.step(at);
        building.ask(std::move(q), [this](int id, const std::string &why) {
          if (!id) return refuse(why);
          snd.play(SX_LAND, .5f), sayT = 0;
          home.leave();
        });
      }
    }
    if (hit_(K_AIM)) {
      if (!home.chosen()) return group = last, drop();
      home.leave();
    }
    if (hit_(K_X)) {
      MapStep s;
      if (hit && map.rub(at, s)) shapeMap(s, false);
      else no = map.over.large ? "That is too large to be taken away at once." : "There is nothing here to take away.";
    }
    hit_(K_OLLIE);
    if (no) tell(no);
  }
  float liftT = 0;  // until the locked height goes on by itself
  void liftKeys(const Input &in, float dt) {
    if (const int d = in.down[K_HORN] - in.down[K_BOARD]; d && map.toLock()) {  // a step at once, and more while it is held
      if (in.hit[K_HORN] || in.hit[K_BOARD]) liftT = .4f, map.lift(d, in.down[K_MANUAL]);
      else if ((liftT -= dt) <= 0) liftT += .07f, map.lift(d, in.down[K_MANUAL]);
      light(PK_LIFT);
    }
  }
  void deckKeys(Input &in, float dt) {
    deck.look(hit, at, map.from, map.way, map.locked, map.lock);
    if (const int d = in.down[K_IMP] - in.down[K_TRE] + 4 * ((wheel > 0) - (wheel < 0))) deck.size(d * dt * 14), light(PK_LONG);
    wheel = 0;
    if (std::exchange(in.hit[K_OLLIE], false)) {
      if (map.locked) map.locked = false, light(PK_LIFT);
      else if (hit) map.lock = deck.there ? deck.high_ : Shaping::grain(at.y), map.locked = true, light(PK_LIFT);
      else tell("Point to something that has the height.");
    }
    liftKeys(in, dt);
    auto lay = [this](const MapStep &s) {
      AskS q;
      q.what = WANT_MAP, q.step = s;
      if (gGuest) return building.ask(std::move(q));
      building.ask(std::move(q), [this](int id, const std::string &why) {  // two steps of a pull overlap: that the second one finds nothing to do is no trouble
        if (!id && why != "it is like that already" && why != "there is no deck") refuse(why);
      });
    };
    const int was = deck.pull;
    if (const char *no = deck.step(in.down[K_FIRE], in.down[K_X], dt, lay)) no[0] < 'a' ? tell(no) : refuse(no);
    else if (deck.pull != was) snd.play(SX_LAND, .3f);
    in.hit[K_FIRE] = in.hit[K_X] = false;
    if (std::exchange(in.hit[K_AIM], false)) group = last, drop();
  }
  void mapKeys(Input &in, float dt) {
    if (map.now().kind == MapTool::HOME) return homeKeys(in, dt);
    if (map.now().kind == MapTool::DECK) return deckKeys(in, dt);
    if (map.now().kind == MapTool::GROUND) return landKeys(in, dt);
    auto ask = [this](const MapStep &s) { shapeMap(s, !s.spot.empty() || (s.what == MapStep::EARTH && s.type == Earth::CELLS) || (s.what == MapStep::MOULD
        && s.dab[0].tool != Stroke::RAMP) || (s.what == MapStep::STROKES && s.dab.size() && s.dab[0].tool != Stroke::RAMP)); };
    auto hit_ = [&](Key k) {
      const bool h = in.hit[k];
      in.hit[k] = false;
      return h;
    };
    if (map.hand.on) return partKeys(in, dt);
    if (map.now().kind == MapTool::FLOAT) looseKeys(in);
    if (map.single() && map.earthy()) {
      if (!map.rowOn) map.half = in.down[K_MANUAL];
      const int was = map.pull;
      const char *no = map.cells(in.down[K_FIRE], in.down[K_X] && !map.paints(), hit, at, dt, ask);
      if (map.pull != was && !no) snd.play(SX_LAND, .3f);
      if (no) no[0] < 'a' ? tell(no) : refuse(no);
      in.hit[K_FIRE] = false;
      if (!map.paints()) in.hit[K_X] = false;
    } else if (map.single()) {
      map.half = map.pullOf.on ? map.pullOf.tall == 1 : in.down[K_MANUAL];
      const int was = map.pull;
      const char *no = map.lay(in.down[K_FIRE], in.down[K_X] && !map.paints(), dt, ask);
      if (map.pull != was && !no) snd.play(SX_LAND, .3f);
      if (no) refuse(no);
      in.hit[K_FIRE] = false;
      if (!map.paints()) in.hit[K_X] = false;
    }
    map.count();
    if (map.boxy()) {
      const int d[4] = {in.down[K_IMP] - in.down[K_TRE], in.down[K_HARD] - in.down[K_HEEL], in.down[K_METHOD] - in.down[K_INDY], in.down[K_HORN] - in.down[K_BOARD]};
      if (const int i = map.resize(d, in.down[K_MANUAL], dt); i >= 0) light(i == 3 ? (int)PK_LIFT : i);
      if (const int t = hit_(K_SHOVE) - hit_(K_KICK) + (wheel > 0) - (wheel < 0))
        map.cutYaw += t * (in.down[K_MANUAL] ? PI / 180 : PI / 12), map.cutYaw -= TAU * roundf(map.cutYaw / TAU), light(PK_TURN);
      wheel = 0;
      if (hit_(K_OLLIE)) {
        if (map.set || hit) map.set = !map.set, map.setAt = at;
        else tell("Point to where it is to be.");
      }
    }
    const int wide = in.down[K_IMP] - in.down[K_TRE] + 4 * ((wheel > 0) - (wheel < 0)), strong = in.down[K_HARD] - in.down[K_HEEL];
    wheel = 0;
    map.shape(0, wide * dt * 14), map.shape(1, strong * dt * 14);
    if (wide || strong) light(wide ? PK_LONG : PK_HIGH);
    if (hit_(K_OLLIE)) {
      if (!map.locks())
        tell("Level, Raise and Dig can be locked to a height, and Water, tunnels and roads.");
      else if (!hit && !map.locked)
        tell("Point to the ground that has the height.");
      else
        map.hold(at), light(PK_LIFT);
    }
    liftKeys(in, dt);
    if (hit_(K_V) && map.footways()) {
      map.walks = !map.walks;
      tell(map.walks ? "The brushes change footways, too." : "Footways stay as they are.");
    }
    if (const int d = hit_(K_SHOVE) - hit_(K_KICK)) map.seed = 1 + (map.seed - 1 + d + 999) % 999;
    map.wiping = in.down[K_X] && (map.edges() || (map.puddles() && !map.over.kind));
    if (map.wiping) in.hit[K_X] = false;
    map.brush(in.down[K_FIRE] || map.wiping, hit, at, dt, ask);
    if (map.molds() && !map.slope()) {
      if (hit && in.hit[K_FIRE] && !map.target.block) tell("Point to blocks. ; goes back to the land.");
      map.mold(in.down[K_FIRE], hit, at, dt, ask);
    }
    const char *no = hit && in.hit[K_FIRE] ? map.spared(at) : nullptr;
    if (hit_(K_FIRE) && (map.line() || map.now().kind >= MapTool::BLOCK))
      no = hit || (map.roads() && map.locked) || (map.set && map.boxy()) || map.swapping || !map.hole.none() ? map.click(at, ask) : "Point to the ground.";
    if (map.earthy() && hit_(K_ENTER)) {
      const int c = hit ? MapTool::groundAt(at) : 0;
      if (!c) no = "Point to grass, earth, paving or stone.";
      else while (map.cover() != c) map.nextSoil(1);
      light(PK_INK);
    } else if ((map.stuffed() || map.molds()) && hit_(K_ENTER)) no = map.pick(), light(PK_INK);
    else if (const int id = map.city(hit, at); id >= 0 && hit_(K_ENTER)) {
      MapStep s;
      s.what = MapStep::ADOPT, s.id = id, s.p = {{at.x, at.z}};
      shapeMap(s, false);
    } else if (hit_(K_ENTER)) no = map.pours() ? map.stand(hit, at, ask) : map.finish(ask);
    if (hit_(K_AIM)) {
      if (map.set || map.swapping) return void((map.set = false, map.swapping = 0));
      if (map.p.empty()) return group = last, drop();
      map.p.pop_back();
    }
    if (hit_(K_X)) {
      MapStep s;
      if (!map.p.empty())
        map.p.clear();
      else if ((hit || map.set) && map.rub(at, s))
        shapeMap(s, false);
      else
        no = map.over.large ? "That is too large to be taken away at once."
             : map.now().kind == MapTool::LINE ? "There is no road here that can go." : map.paints() ? "This tool only paints. T takes it back." : "T takes back what you did to the land.";
    }
    if (no) tell(no);
  }
  void again(bool redo) {
    full = false;
    holding = 0;
    building.want(redo ? WANT_REDO : WANT_UNDO, 0, [this, redo](int id, const std::string &why) {
      if (!id && !why.empty()) return tell("That stays as it is: " + why + ".");
      tell(id ? redo ? "Done again." : "Undone." : redo ? "There is nothing to do again." : "There is nothing to undo.");
    });
  }
  // What is written, and its colour.
  void letter() {
    const std::string s = Decals::letters(sheet.words), &c = sheet.name;
    const bool text = Decals::lettering(hand.what);
    if (text && s.empty()) return refuse("nothing is written");
    if (c.size() != 6 || c.find_first_not_of("0123456789ABCDEF") != std::string::npos) return refuse("a colour is six of 0 to 9 and A to F, like FF3DA0");
    hand.ink = (int)strtoul(c.c_str(), nullptr, 16);
    if (text) hand.edge = sheet.how, decals.write(hand, s);
    decals.keep(hand);
    sheet.open = false;
  }
  void write() {  // what is on the sheet
    if (sheet.about == JobSheet::DECAL) return letter();
    std::vector<ChangeS> c;
    std::string no_;
    auto done = [this] { sheet.open = false, holding = 0, tell("It is on the sheet now."); };
    if (!sheet.write(c, no_)) return refuse(no_);
    if (c.empty()) return done();
    building.change(std::move(c), [this, done](int id, const std::string &why) { id ? done() : refuse(why); });
  }
  // After every change: which jobs has it spoilt? He is told about new ones; how many there are stands beside the name of the level.
  void spoilt() {
    if (looked == gLevel.version) return;
    const bool first = looked < 0;
    looked = gLevel.version;
    missions.follow();
    std::vector<Missions::Trouble> now = missions.troubles();
    std::string names, why;
    std::vector<int> jobs;
    for (const auto &t : now) {
      if (std::any_of(troubles.begin(), troubles.end(), [&](const Missions::Trouble &q) { return q.job == t.job && q.why == t.why; })) continue;
      if (why.empty()) why = t.why;
      if (std::find(jobs.begin(), jobs.end(), t.job) != jobs.end()) continue;
      jobs.push_back(t.job);
      names += (names.empty() ? "" : ", ") + std::string(missions.nameOf(t.job));
    }
    if (now.empty() && !troubles.empty() && say.compare(0, 8, "Careful.") == 0) sayT = 0;  // it has been put right
    troubles = std::move(now);
    if (jobs.empty() || first) return;
    tell("Careful. " + why + "." + (jobs.size() > 1 ? "  Spoilt: " + names + "." : ""), 0xffc27a);
    sayT = 7;
  }
  void light(int which) { lit = which, litT = 1; }
  // Longer, higher, wider; also how far above the ground.
  void shape(const Input &in, float dt) {
    const Edit was = hand;
    const float from = lift;
    static const struct {
      Key less, more;
    } K[4] = {{K_TRE, K_IMP}, {K_HEEL, K_HARD}, {K_INDY, K_METHOD}, {K_BOARD, K_HORN}};
    bool any = false;
    int which = -1;  // as in PanelKey
    for (int i = 0; i < 4; i++) {
      const int d = in.down[K[i].more] - in.down[K[i].less], h = in.hit[K[i].more] - in.hit[K[i].less];
      any |= d != 0;
      if (!d && !h) continue;
      if (full) which = i;
      const bool whole = hand.kind == ED_SHAPE && in.down[K_MANUAL];  // metres, which go by more slowly
      const bool again = held > .35f && fmodf(held, whole ? .15f : .06f) < dt;
      if (!full || (!h && !again)) continue;
      if (hand.kind == ED_HOUSE) {
        if (const char *no = HouseTool::shape(hand, i, h ? h : d); no && h) refuse(no);
        continue;
      }
      if (hand.kind == ED_DECAL) {
        decals.shape(hand, i, h ? h : d);
        continue;
      }
      const float step = (h ? h : d) * .1f;
      if (i == 3) {
        if (stays) continue;
        lift = clampf(lift + step, -3, 30);
        continue;
      }
      if (hand.kind == ED_AMBIENT) {
        alive.shape(hand, i, h ? h : d, in.down[K_MANUAL], held > 1.5f);
        continue;
      }
      if (hand.kind == ED_PICK) {  // the same keys: what it costs, how long it stays away, what cash is worth
        const int s = (held > 2 ? 100 : 10) * (h ? h : d);
        if (i == 0) hand.price = std::max(0, std::min(100000, hand.price + s));
        if (i == 1) hand.back = std::max(10, std::min(86400, hand.back + s));
        if (i == 2 && hand.what == PU_CASH) hand.sum = std::max(10, std::min(100000, hand.sum + s));
      }
      if (hand.kind == ED_SHAPE) shapes.grow(hand, i, h ? h : d, whole);
      if (hand.kind == ED_JUMP && i == 0 && !stays) hand.size.x = clampf(Level::neat(hand.size.x + step * 5), 3, 300);
      if (hand.kind != ED_PIECE) continue;
      const PieceDef &p = PIECES[hand.what];
      float &v = i == 0 ? hand.size.x : i == 1 ? hand.size.y : hand.size.z;
      const float lo = i == 0 ? p.lo.x : i == 1 ? p.lo.y : p.lo.z;
      float hi = i == 0 ? p.hi.x : i == 1 ? p.hi.y : p.hi.z;
      if (hand.what == PC_QUARTER && i == 1) hi = std::min(hi, hand.size.x * .95f);
      v = clampf(Level::neat(v + step), lo, hi);
      if (hand.what == PC_QUARTER) hand.size.y = std::min(hand.size.y, hand.size.x * .95f);
      size[hand.what] = hand.size;
    }
    held = any ? held + dt : 0;
    if (which >= 0 && (lift != from || !(hand == was))) light(which);
  }
  // While the catalogue is open the camera stands still, and of the keys only those count that choose something.
  Act step(Input &in, float dt, float mx, float my) {
    if (naming.open) {
      if (in.hit[K_OK]) naming.part ? keepPart() : unite();
      if (in.hit[K_PAUSE]) naming.open = false;
      Input none;
      memset(in.hit, 0, sizeof in.hit);
      wheel = 0;
      work(none, dt, 0, 0);
      return NOTHING;
    }
    if (sheet.open || naming.open) tray.open = false;  // it was on its way when he pressed TAB
    if (!tray.open) return work(in, dt, mx, my);
    Input few;
    for (Key k : {K_1, K_2, K_3, K_4, K_5, K_6, K_CAM, K_REPLAY, K_PAUSE}) few.hit[k] = in.hit[k];
    memset(in.hit, 0, sizeof in.hit);
    wheel = 0;
    if (const int i = tray.clicked(); i >= 0) few.any = true, clicked(i);
    const Act a = work(few, dt, 0, 0);
    if (a != NOTHING) calm();
    return a;
  }
  // Something of the catalogue or the rail.
  void clicked(int i) {
    if (i == Tray::KEYS) {
      if ((help = !help)) tell("All keys show when you let go of TAB.");
      return;
    }
    if (i == Tray::SELECT) {
      snd.play(SX_CLICK, .3f, 0, 1.6f);
      if (mapping()) map.p.clear();
      if (mapping() || group == SCENE) group = last;
      some.clear();
      return drop();
    }
    if (i < Tray::GOODS) {
      if (toolAt(i - Tray::TOOL) == group) return;
      snd.play(SX_CLICK, .3f, 0, 1.6f);
      return pick(toolAt(i - Tray::TOOL));
    }
    i -= Tray::GOODS;
    if (i >= (int)shelf(group).size()) return;
    const Ware &w = shelf(group)[(size_t)i];
    if (group == SCENE) {
      scene.use(i);
    } else if (group == HOUSES && !mapping()) {
      if (!full) return tell("Point to a building and click it first.");
      if (const char *no = HouseTool::become(hand, w.what)) return refuse(no);
    } else {
      if (!usable(w))
        return tell(w.kind == ED_STOP ? "Another place needs a stage that has several." : "A stage needs a job: put down a new one, or select it.");
      ware[group] = i;
      take();
    }
    snd.play(SX_CLICK, .4f, 0, 1.4f);
  }
  // What the catalogue shows of the tool in use, in the order of its shelf.
  std::vector<Goods> goods() const {
    std::vector<Goods> o;
    int job = -1;
    for (const Ware &w : shelf(group)) {
      Goods g;
      const int i = (int)o.size();
      g.name = w.name;
      if (w.kind == ED_PIECE) g.piece = w.what;
      if (w.kind == ED_PIECE && !i) g.head = "To skate";
      if (w.kind == ED_SHAPE) {
        if (!w.what) g.head = "Shapes";
        g.piece = PC_N + w.what;
        g.model = [k = w.what](Kit &to) {
          Edit e;
          e.kind = ED_SHAPE, e.size = READY[k].size, e.shape = readyShape(k);
          to.shape(e);
        };
      }
      if (w.kind == ED_PROP) {  // written in capitals, and several share a name
        for (size_t k = 1; k < g.name.size(); k++) g.name[k] = (char)tolower(g.name[k]);
        auto same = [&](const Ware &q) { return q.name == w.name; };
        const auto &v = shelf(group);
        if (std::count_if(v.begin(), v.end(), same) > 1) g.name += fmt(" %d", (int)std::count_if(v.begin(), v.begin() + i + 1, same));
      }
      if (w.kind == ED_GIVER || w.kind == ED_PLACE) {  // the name of the job once, above all that belongs to it
        Edit e;
        e.kind = w.kind, e.what = w.what;
        const int m = w.kind == ED_GIVER ? w.what : JobKeys::jobOf(w.what);
        const std::string of = JobMarks::job(m);
        if (m != job) g.head = of, job = m;
        g.name = JobMarks::name(e).substr(of.size() + 2);
        g.name[0] = (char)toupper(g.name[0]);
      }
      if (w.kind == ED_MADE) g.head = "Jobs of your own";
      if (w.kind == ED_DECAL) g.decal = decals.last(w.what);
      if (w.kind == ED_DECAL && (!i || strcmp(::DECALS[w.what].group, ::DECALS[w.what - 1].group))) g.head = ::DECALS[w.what].group;
      if (mapping() && group == LAND) {
        auto head = [&](int n) {
          const MapTool::Tool &t = MapTool::tools()[(size_t)shelf(group)[(size_t)n].what];
          return MapTool::atEdge(t) ? "Where two meet" : t.kind == MapTool::PAINT ? "Paint" : t.kind == MapTool::GROUND ? "Copy" : "Shape";
        };
        if (!i || strcmp(head(i), head(i - 1)) ||
            MapTool::tools()[(size_t)w.what].kind != MapTool::tools()[(size_t)shelf(group)[(size_t)i - 1].what].kind) g.head = head(i);
      }
      if (mapping() && group == BLOCKS && (!i || MapTool::tools()[(size_t)w.what].kind != MapTool::tools()[(size_t)shelf(group)[(size_t)i - 1].what].kind) &&
          MapTool::tools()[(size_t)w.what].kind != MapTool::SWAP && MapTool::tools()[(size_t)w.what].kind != MapTool::HOLE) {
        const int k = MapTool::tools()[(size_t)w.what].kind;
        g.head = k == MapTool::BLOCK ? "Houses for a block" : k == MapTool::PART ? "Copy and move" : k == MapTool::FLOAT ? "Repair" : k == MapTool::HOME ? "One house"
                 : k == MapTool::ADD ? "Add" : k == MapTool::TINT || k == MapTool::SWAP ? "Paint" : k == MapTool::CUT ? "Take away" : "Paint all blocks that touch";
      }
      if (group == AMBIENT) g.head = AmbientTool::head(i);
      if (group == SCENE && (!i || i == Setting::CARS)) g.head = i ? "In the picture" : "Time of day";
      g.off = mapping() || group == SCENE ? false : group == HOUSES ? !full : !usable(w);
      g.on = group == SCENE ? scene.on(i) : mapping() ? i == ware[group] : full && w.kind == hand.kind && w.what == (group == HOUSES ? hand.use : w.kind == ED_SHAPE ? shapes.ready : hand.what);
      if (w.kind == ED_KINDS && group == PROP) {
        g.head = "Of the map, not of the level", g.on = trees.on && trees.i < 0, g.piece = PC_N + RS_N;
        g.model = [](Kit &to) { to.melTree(4, 0, 0, 0, 7, false); };
      } else if (w.kind == ED_KINDS) {
        if (!w.what) g.head = "Paint";
        if (w.what == SHAPE_LOOK_N) g.head = "Shop fronts and doors, for the sides of shapes";
        if (w.what < SHAPE_LOOK_N)
          g.paint = SHAPE_LOOKS[w.what].colour, g.on = brush.on && brush.look == w.what;
        else if (w.what < SHAPE_LOOK_N + FRONT_N)
          g.on = fronts.on && fronts.hand.kind == w.what - SHAPE_LOOK_N;
        else
          g.on = above.on && above.entry() == w.what - SHAPE_LOOK_N - FRONT_N;
        if (w.what == SHAPE_LOOK_N + FRONT_N) g.head = "Windows and roofs, above the ground floor";
        if (w.what == SHAPE_LOOK_N + FRONT_N + ABOVE_N) g.head = "Dress all of a shape like a building";
      }
      if (w.kind == ED_STAND || w.kind == ED_OBJECT) {
        if (shelf(group)[(size_t)i - 1].kind != w.kind) g.head = w.kind == ED_STAND ? "My objects" : "My objects, from other levels";
        g.on = full && hand.kind == ED_STAND && (w.kind == ED_STAND ? hand.of == w.what : !hand.of && keptNow == w.what);
        std::vector<Edit> part;
        uint32_t sum = 7;
        if (w.kind == ED_STAND)
          for (const Edit *q : gLevel.pieces(w.what)) part.push_back(*q);
        else
          part = objectFiles.all[(size_t)w.what].part;
        for (Edit &e : part) e.id = e.of = Level::OWN, sum = sum * 31 + lineSum(Level::line(e));
        g.piece = 1000 + (int)(sum & 0xffffff);  // it is drawn again when it has changed
        g.model = [part](Kit &to) {
          for (const Edit &e : part) to.shape(e);
        };
      }
      o.push_back(g);
    }
    return o;
  }
  Act work(Input &in, float dt, float mx, float my) {
    auto hit_ = [&](Key k) {
      const bool h = in.hit[k];
      in.hit[k] = false;
      return h;
    };
    sayT = std::max(0.f, sayT - dt);
    if ((litT -= dt) <= 0) lit = -1;
    building.busy();  // somebody who gets no answer is told so
    keep(in, mx, my);
    spoilt();
    if (sheet.open) {
      switch (sheet.step(in)) {
        case JobSheet::KEEP: write(); break;
        case JobSheet::LEFT:
          if (sheet.about != JobSheet::DECAL) drop();
          break;
        default: break;
      }
      memset(in.hit, 0, sizeof in.hit);
      return NOTHING;
    }
    yaw += mx * .0024f;
    yaw -= TAU * roundf(yaw / TAU);
    pitch = clampf(pitch + my * .0024f, -1.45f, 1.5f);
    const bool quick = in.down[K_MANUAL];
    const vec3 f = dir(), side{-sinf(yaw), 0, cosf(yaw)};
    const vec3 go = f * (float)(in.down[K_UP] - in.down[K_DOWN]) + side * (float)(in.down[K_RIGHT] - in.down[K_LEFT]) +
                    vec3{0, (float)(in.down[K_ACT] - in.down[K_Q]), 0};
    eye += go * ((quick ? 45.f : 13.f) * dt);
    const Area all = cityEdge();
    eye.x = clampf(eye.x, all.x0, all.x1), eye.z = clampf(eye.z, all.z0, all.z1);
    eye.y = clampf(eye.y, floorY(eye.x, eye.z, eye.y) + .4f, 390);

    shapeKeys(in, dt);
    for (int i = 0; i < 6; i++)  // 7 and more come as a DeskEvent
      if (hit_((Key)(K_1 + i)) && i < tools()) pick(toolAt(i));
    if (const int d = hit_(K_CAM) - hit_(K_REPLAY)) {
      const int n = group == SCENE ? (int)Setting::CLOCK : (int)shelf(group).size();
      if (group == HOUSES && !mapping() && full)
        HouseTool::kind(hand, d);
      else if (group == SCENE)
        scene.use(ware[SCENE] = (ware[SCENE] + d + n) % n), light(PK_TURN);
      else {
        if (mapping() || cycles() || (trees.on && trees.i < 0) || (!full && denied)) do  // otherwise the first press only takes what was there last
            ware[group] = (ware[group] + d + n) % n;
          while (!usable(chosen()) || (quick && group == JOBS && chosen().kind != ED_GIVER && chosen().kind != ED_MADE));  // from job to job
        take();
      }
      snd.play(SX_CLICK, .3f, 0, 1.6f);
    }
    if (!mapping()) map.turned = false;
    if (mapping()) {
      point();
      mapKeys(in, dt);
    }
    if (group == SCENE) sceneKeys(in, dt);
    int turn = hit_(K_SHOVE) - hit_(K_KICK);
    turn += (wheel > 0) - (wheel < 0);
    wheel = 0;
    if (turn && full && hand.kind == ED_HOUSE) {
      if (const char *no = HouseTool::colour(hand, turn)) refuse(no);
      light(PK_TURN);
    } else if (turn && full && hand.kind == ED_DECAL) {
      const float a = turn * (quick ? PI / 180 : PI / 12);  // L turns it with the clock, for him
      decals.turn -= a, hand.yaw = wrapPi(hand.yaw - a), light(PK_TURN);
    } else if (turn && full && hand.kind == ED_AMBIENT && alive.turn(hand, turn))
      light(PK_TURN);
    else if (turn && full && !stays)
      hand.yaw += turn * (quick ? PI / 180 : PI / 12), light(PK_TURN);
    if (!lines.on && !brush.on && !fronts.on && !above.on) {
      shape(in, dt);
      nudge(quick, dt);
    }
    if (hit_(K_V)) {
      grid = !grid;
      tell(grid ? "Half a metre at a time." : "Anywhere.");
    }
    point();
    if (fronts.on || above.on) lookFronts();
    if (pinned && hit_(K_OLLIE)) {
      pinned = false;
      still();
    }
    if (hit_(K_OLLIE) && group == JOBS) {
      if (full || !under.on || !under.e.made())
        tell("Point to a stage to try the job from there.");
      else {
        const Edit e = under.e.kind == ED_STOP ? *gLevel.find(under.e.of) : under.e;
        mine(e);
        const MadeJob *j = missions.madeJob(myJob);
        tryJob = myJob, tryFrom = 0;
        for (size_t i = 0; j && i < j->stage.size(); i++)
          if (j->stage[i].id == e.id) tryFrom = (int)i;
        if (j && !j->stage.empty()) {
          memset(in.hit, 0, sizeof in.hit);
          return PLAY;
        }
        tell("The job has no stages yet.");
      }
    }
    if (full && hand.kind == ED_HOUSE) {
      const auto &u = HouseTool::uses();
      ware[HOUSES] = std::max(0, (int)(std::find(u.begin(), u.end(), hand.use) - u.begin()) % (int)u.size());
      if (!(told == hand) || toldAt != gLevel.version) own = HouseTool::onOwn(hand), told = hand, toldAt = gLevel.version;
    } else if (aims() && hand.kind == ED_DECAL) {
      if (!pinned) decals.follow(hand, f, grid);
      Level::check(hand);
      decals.see(hand);
      worry = 0;
    } else if (aims()) {
      if (pinned)
        hand.p.y = base + lift;
      else if (!stays)
        hand.p = at + vec3{0, lift - (hand.kind == ED_SHAPE && lift == 0 && ShapeTool::onShape(at, hand.id ? hand.id : -1) ? ShapeTool::SINK : 0), 0};
      Edit e = hand;
      if (Level::check(e) == nullptr) hand.p = e.p;
      if (!(told == hand) || toldAt != gLevel.version) {
        worry = worries(hand);
        told = hand;
        toldAt = gLevel.version;
      }
    }
    treeKeys(in, dt);
    if (hit_(K_FIRE)) full ? put() : grab(false);
    if (hit_(K_AIM)) {
      if (full)
        drop();
      else
        take();
    }
    if (hit_(K_ENTER)) {
      if (!full || hand.kind != ED_DECAL) grab(true);
      else if (hand.ink >= 0) sheet.show(hand);
      else tell("It has its own colours, and nothing to write.");
    }
    if (hit_(K_X)) remove();
    if (hit_(K_T)) again(false);
    if (hit_(K_RESET)) again(true);
    if (hit_(K_HELP)) help = !help;
    if (hit_(K_MUSIC)) snd.button();
    if (hit_(K_OK) && save()) tell(gGuest ? "The host keeps the level." : "Saved.", 0x7dff9a);
    const bool out = hit_(K_PAUSE);
    memset(in.hit, 0, sizeof in.hit);
    return out ? PAUSE : NOTHING;
  }

  // Keys that the game itself does not know, so that they need not be sent to a host: 7, 8, 9, - for the tenth tool, and ? for the list of all keys.
  bool event(const DeskEvent &e) {
    if (e.code == 48) {  // TAB
      if (e.kind == DeskEvent::KEY_UP) return tray.open = false;
      if (e.kind != DeskEvent::KEY_DOWN || e.cmd || sheet.open) return false;
      if (!e.again) still(), tray.show();
      return true;
    }
    if (e.code >= 123 && e.code <= 126) {  // the arrows, which otherwise do the same as W A S D
      const int i = e.code - 123;
      if (e.kind == DeskEvent::KEY_UP) return arrow[i] = false;
      if (!pinned || !full || sheet.open || tray.open || e.kind != DeskEvent::KEY_DOWN || e.cmd) return false;
      if (!e.again) arrow[i] = true, arrowed[i]++;
      return true;
    }
    if (full && hand.kind == ED_DECAL && !sheet.open && !tray.open && e.kind == DeskEvent::KEY_DOWN && !e.cmd) {
      const int which = e.code == 33 || e.code == 30 ? PK_INK : e.code == 43 || e.code == 47 ? PK_FADE : e.code == 41 ? PK_EDGE : -1;  // [ ] , . ;
      if (which >= 0) return decals.shape(hand, which, e.code == 33 || e.code == 43 ? -1 : 1), light(which), true;
    }
    if (full && lines.on && !sheet.open && !tray.open && e.kind == DeskEvent::KEY_DOWN && !e.cmd && (e.code == 33 || e.code == 30 || e.code == 43 || e.code == 47)) {  // [ ] , .
      const bool size = e.code == 33 || e.code == 30;
      const int d = e.code == 33 || e.code == 43 ? -1 : 1;
      if (const char *no = size ? lines.grow(hand, d) : lines.spin(hand, -d * (e.shift ? 1 : 15)); no && !e.again) refuse(no);
      return light(size ? PK_INK : PK_FADE), true;
    }
    if (above.on && !above.whole && !sheet.open && !tray.open && e.kind == DeskEvent::KEY_DOWN && !e.cmd && !e.again &&
        (e.code == 33 || e.code == 30 || e.code == 43 || e.code == 47)) {
      const bool win = e.code == 33 || e.code == 30;
      const int d = e.code == 33 || e.code == 43 ? -1 : 1;
      if (win)
        above.hand.win = WallTool::turned(above.hand.win, d, WINDOW_N);
      else
        above.hand.roof = WallTool::turned(above.hand.roof, d, ROOF_N);
      return light(win ? PK_INK : PK_FADE), true;
    }
    if (fronts.on && fronts.full && !sheet.open && !tray.open && e.kind == DeskEvent::KEY_DOWN && !e.cmd && !e.again &&
        (e.code == 33 || e.code == 30 || e.code == 43 || e.code == 47)) {
      const bool form = e.code == 33 || e.code == 30;
      const int d = e.code == 33 || e.code == 43 ? -1 : 1;
      if (form ? fronts.form(d) : fronts.trade(d)) light(form ? PK_INK : PK_FADE);
      return true;
    }
    if (mapping() && !sheet.open && !tray.open && !naming.open && e.kind == DeskEvent::KEY_DOWN && !e.cmd) {
      if (map.lays() && (e.code == 33 || e.code == 30)) return map.nextSoil(e.code == 33 ? -1 : 1), light(PK_INK), true;
      if (map.molds() && (e.code == 33 || e.code == 30)) return map.nextStuff(e.code == 33 ? -1 : 1), light(PK_INK), true;
      if (e.code == 41 && !e.again && !map.hand.on && !map.land_.on) {  // ;
        if (const char *no = map.turnRound()) return tell(no), true;
        snd.play(SX_CLICK, .4f, 0, map.turned ? 1.4f : 1.f);
        return light(PK_EDGE), true;
      }
    }
    if (mapping() && group == BLOCKS && map.stuffed() && !sheet.open && !tray.open && e.kind == DeskEvent::KEY_DOWN && !e.cmd && (e.code == 33 || e.code == 30))
      return map.nextStuff(e.code == 33 ? -1 : 1), light(PK_INK), true;
    if (mapping() && map.now().kind == MapTool::HOME && !sheet.open && !tray.open && e.kind == DeskEvent::KEY_DOWN && !e.cmd && (e.code == 33 || e.code == 30))
      return home.nextWall(e.code == 33 ? -1 : 1), light(PK_INK), true;
    if (sheet.open || e.kind != DeskEvent::KEY_DOWN || e.cmd || e.again) return false;
    if (e.code == 41 && group == SKATE && !brush.on && !fronts.on && !above.on && !lines.on && !naming.open && !tray.open) return lock(), true;  // ;
    if (mapping() && map.hand.on && !tray.open && partEvent(e.code)) return true;
    if (mapping() && map.land_.on && !tray.open && landEvent(e.code)) return true;
    if (const int i = e.code == 26 ? 6 : e.code == 28 ? 7 : e.code == 25 ? 8 : e.code == 27 ? 9 : tools(); i < tools()) return pick(toolAt(i)), true;
    if (e.code == 44 || (e.text && !strcmp(e.text, "?"))) return help = !help, true;
    return false;
  }

  // ---- what he is told about what he is doing ----
  static int degrees(float yaw) { return ((int)roundf(yaw * 180 / PI) % 360 + 360) % 360; }
  // Everything that the inspector and the strip show, for what he is doing now.
  Panel panel() const {
    Panel o;
    auto row = [&](int which, const char *name, const std::string &value, float share, const char *less, const char *more) {
      PanelRow q;
      q.which = which, q.name = name, q.value = value, q.share = share, q.less = less, q.more = more;
      o.row.push_back(q);
    };
    auto metres = [](float v) { return fmt("%.1f m", fabsf(v) < .05f ? 0 : v); };
    auto part = [](float v, float lo, float hi) { return sat((v - lo) / (hi - lo)); };
    auto across = [](float v) { return v < 9.95f ? fmt("%.1f m", v) : fmt("%.0f m", v); };  // the width of a brush
    auto key = [&](const char *k, const char *d) {
      if (!tray.open) o.strip.push_back({k, d});
    };
    if (tray.open) {
      o.strip.push_back({"CLICK", mapping() || group == SCENE ? "Use it" : group == HOUSES ? "Change it" : "Take it"});
      if (tray.roll.most > 0) o.strip.push_back({"WHEEL", "Roll"});
      o.strip.push_back({"TAB", "Let go to build"});
    }
    if (group == SCENE) {
      o.title = "Scene", o.about = "Only your picture, only while you build";
      const float h = scene.now();
      row(PK_TURN, "Time of day", Setting::clock(h), fmodf(h + 24, 24.f) / 24, "J", "L");
      row(-1, "Clock", scene.still ? "Stands still" : "Runs", -1, nullptr, "SPACE");
      static const struct {
        const char *name, *key;
      } K[Setting::PARTS] = {{"Traffic", "U"}, {"People", "K"}, {"Birds, ships, smoke", "N"}};
      for (int i = 0; i < Setting::PARTS; i++) row(i, K[i].name, scene.gone[i] ? "Hidden" : "Shown", -1, nullptr, K[i].key);
      row(PK_LIFT, "Sky", scene.clear ? "Clear" : "As it is", -1, nullptr, "G");
      key("J L", "Time"), key("SPACE", scene.still ? "Let the clock run" : "Stop the clock"), key("RMB", "Back to building");
      if (scene.any()) key("X", "All as in the game");
    } else if (mapping()) {
      const MapTool::Tool &t = map.now();
      o.title = t.name;
      auto stuff = [&] {
        row(PK_INK, "Material", Blocks::name(map.stuff), -1, "[", "]");
        row(-1, "It looks like", "", -1, nullptr, nullptr), o.row.back().paint = colourOf(map.stuff);
      };
      auto soil = [&](const char *name) { row(PK_INK, name, MapTool::soilName(map.cover()), -1, "[", "]"); };
      auto area = [&](const Earth::Plan &q, const char *name) {  // how much of the land that is, or why nothing can be done
        if (!q.no) row(-1, name, fmt("%d m2", (int)q.cells.size()), -1, nullptr, nullptr);
        o.bad = q.no;
        if (q.no) o.worry = std::string("Nothing: ") + q.no + ".";
        else if (q.left) o.worry = fmt("%d m2 stay as they are: water, blocks, streets, tunnels.", (int)q.left);
      };
      if (map.crosses()) row(PK_EDGE, "Works on", map.earthy() || (t.kind == MapTool::BRUSH && !map.turned) ? "Land" : "Blocks", -1, nullptr, ";");
      const float wide = part(logf(map.R), logf(Stroke::LEAST), logf(Stroke::MOST));
      if (map.line()) {
        o.about = map.p.empty() ? "Click where it begins" : map.slope() || map.bores() ? "Click where it ends" : "Click where it goes on";
        if (map.bores()) {
          const float most = Tunnel::MOST, R = clampf(map.R, Tunnel::LEAST, most);
          if (map.p.empty()) o.about = "Click where its floor begins";
          row(PK_LONG, "Width", fmt("%.0f m", R * 2), part(logf(R), logf(Tunnel::LEAST), logf(most)), "U", "O"), soil("Floor");
          if (hit || map.locked) row(PK_LIFT, map.locked ? "Locked height" : "Height", fmt("%.2f m", map.end(at).y), -1, map.locked ? "G" : nullptr,
              map.locked ? "H" : nullptr);
          if (!map.p.empty() && hit) {
            const Tunnel::Plan &q = map.boring(at);
            o.bad = q.no;
            if (q.no) o.worry = std::string("Not like that: ") + q.no + ".";
            else row(-1, "Below the ground", fmt("%.0f m", q.length), -1, nullptr, nullptr);
          }
          key("SPACE", map.locked ? "Follow the ground" : "Lock the height");
        }
        if (map.slope() && map.molds()) stuff();
        if (map.slope()) row(PK_LONG, "Width", across(map.R * 2), wide, "U", "O");
        if (map.footways()) row(-1, "Footways", map.walks ? "Unlocked" : "Locked", -1, nullptr, "V");
        if (!map.p.empty()) row(-1, "Points", fmt("%d", (int)map.p.size()), -1, nullptr, nullptr);
        if (map.p.size() > 1) row(-1, "Length", fmt("%.0f m", map.length()), -1, nullptr, nullptr);
        if (map.roads()) {
          const MapTool::Way w = map.route(hit, at);
          if (map.locked) row(PK_LIFT, "Locked height", fmt("%.2f m", map.lock), -1, "G", "H");
          if (map.locked && !w.p.empty()) row(-1, "Above the ground", fmt("%.1f m", w.p.back().y - cellMap().land(w.p.back().x, w.p.back().z)), -1, nullptr,
              nullptr);
          float most = 0;
          for (size_t i = 1; i < w.p.size(); i++) most = std::max(most, MapTool::steep(w, i));
          if (most > 0) row(-1, "Steepest", most > 9.99f ? "far too steep" : fmt("%.0f%%", most * 100), -1, nullptr, nullptr);
          if (most > Shaping::SLOPE + .001f) o.worry = "Too steep where it is red: 10% is the most";
          key("SPACE", map.locked ? "Follow the ground" : "Lock the height");
        }
        key("CLICK", "Set a point");
        if (map.p.size() > 1) key("F", "Build it");
        if (!map.p.empty()) key("RMB", "Take back a point");
        if (map.city(hit, at) >= 0) row(-1, "Under the cross", "Street of the map", -1, nullptr, nullptr), key("F", "Take this street over");
      } else if (t.kind == MapTool::DECK) {
        o.about = "Hold the button to lay it";
        row(PK_LONG, "Size", metres(deck.R * 2), part(logf(deck.R), logf(Decks::LEAST), logf(Decks::MOST)), "U", "O");
        if (map.locked) row(PK_LIFT, "Locked height", fmt("%.2f m", map.lock), -1, "G", "H");
        else if (deck.there) row(PK_LIFT, "Height", fmt("%.2f m", deck.high_), -1, nullptr, nullptr);
        if (deck.there) row(-1, "Above the ground", fmt("%.1f m", deck.high_ - cellMap().land(deck.at.x, deck.at.z)), -1, nullptr, nullptr);
        if (deck.no) o.worry = deck.no;
        key("CLICK", "Hold to lay it"), key("X", "Hold to take it away"), key("SPACE", map.locked ? "Unlock the height" : "Lock the height");
      } else if (t.kind == MapTool::BLOCK) {
        o.about = "Fills the block with houses";
        row(PK_TURN, "Houses", fmt("no. %d", map.seed), -1, "J", "L");
        key("CLICK", "Fill the block");
      } else if (map.earthy() && !map.boxy()) {
        const bool one = map.single(), pit = t.kind == MapTool::HOLE;
        o.about = one ? map.paints() ? "One metre of ground at a time" : map.half ? "Half a metre up or down" : "1 m up or down, with SHIFT half of it"
                  : pit ? "A pit is filled up to its rim" : t.kind == MapTool::SWAP ? "One kind of ground for another" : "All ground of one kind that touches";
        soil(pit || (one && !map.paints()) ? "Ground" : "New ground");
        if (map.swapping) {
          row(-1, "Instead of", MapTool::soilName(map.swapping), -1, nullptr, nullptr);
          o.worry = fmt("All %s on the map becomes %s. Click again to do it.", MapTool::soilName(map.swapping), MapTool::soilName(map.cover()));
        } else if (hit)
          row(-1, "At the cross", MapTool::groundAt(at) ? MapTool::soilName(MapTool::groundAt(at)) : "None of these", -1, nullptr, nullptr);
        if (pit && hit) {
          area(map.bed(at), "To fill");
          if (!map.bed(at).no) row(-1, "Up to", fmt("%.2f m", map.bed(at).up), -1, nullptr, nullptr);
        }
        if (one && map.rowOn) row(-1, "Changed", fmt("%d", (int)map.row.size()), -1, nullptr, nullptr);
        key("CLICK", one ? map.paints() ? "Hold to paint" : "Hold to raise" : pit ? "Fill it" : t.kind == MapTool::SWAP ? map.swapping ? "Do it"
            : "Change this ground" : "Paint all of it");
        if (one && !map.paints()) key("X", "Hold to lower");
        key(map.swapping ? "RMB" : "F", map.swapping ? "Leave it" : "This ground");
      } else if (map.single()) {
        o.about = map.half ? "Half a metre high" : "1 m high, with SHIFT half of it";
        stuff();
        if (map.pullOf.on) row(-1, map.pullOf.paint ? "Painted" : map.pullOf.erase ? "Erased" : "Added", fmt("%d", (int)map.pullOf.all.size()), -1, nullptr, nullptr);
        else if (map.target.block) row(-1, "At the cross", Blocks::name(map.target.m), -1, nullptr, nullptr);
        key("CLICK", map.paints() ? "Hold to paint" : "Hold to build");
        if (!map.paints()) key("X", "Hold to erase");
        key("F", "This material");
      } else if (t.kind == MapTool::SWAP) {
        o.about = "One material for another";
        stuff();
        if (map.swapping) {
          row(-1, "Instead of", Blocks::name(map.swapping), -1, nullptr, nullptr), row(-1, "Blocks (0.5 m)", fmt("%d", (int)map.swapN), -1, nullptr, nullptr);
          o.worry = fmt("All %s on the map becomes %s. Click again to do it.", Blocks::name(map.swapping), Blocks::name(map.stuff));
        } else if (map.target.block)
          row(-1, "At the cross", Blocks::name(map.target.m), -1, nullptr, nullptr);
        key("CLICK", map.swapping ? "Do it" : "Change this material"), key(map.swapping ? "RMB" : "F", map.swapping ? "Leave it" : "This material");
      } else if (t.kind == MapTool::PART && map.hand.on) {
        const PartHand &h = map.hand;
        o.title = h.kept >= 0 ? partFiles.all[(size_t)h.kept].name : "A part in your hand";
        o.about = h.set ? "Stays here" : "At the cross";
        row(-1, "Size", fmt("%d x %d x %.1f m", h.now.w, h.now.d, h.now.high() * .5f), -1, nullptr, nullptr);
        row(PK_TURN, "Turned", fmt("%d deg", h.turn * 90) + (h.mirror ? ", mirrored" : ""), -1, "J", "L");
        row(PK_LIFT, "Above the cross", metres(h.up * .5f), -1, "G", "H");
        row(PK_LONG, "How many", fmt("%d", h.times), (float)(h.times - 1) / (BlockPart::Put::TIMES - 1), "U", "O");
        if (h.times > 1) {
          row(PK_WIDE, "In a row to the", PartHand::wayName(h.way), -1, "N", "M");
          row(PK_HIGH, "Space between", fmt("%d m", h.gap), -1, "K", "I");
        }
        row(PK_INK, "If it does not fit", h.pieces ? "What fits" : "Nothing", -1, "[", "]");
        if (hit || h.set) {
          const PartHand::Tally &q = h.tally(map.put(at));
          if (!q.no) row(-1, "Blocks (0.5 m)", fmt("%d", (int)q.blocks), -1, nullptr, nullptr);
          o.bad = h.moves() ? q.stay : q.no;
          if (q.no && h.moves() && !q.stay) o.worry = std::string("It can be moved here, but not copied: ") + q.no + ".";
          else if (q.no || q.spared) o.worry = q.no ? std::string("It does not fit: ") + q.no + "." : std::string("A part is left out: ") + q.spared + ".";
        }
        key("CLICK", h.times > 1 ? "Copy them here" : "Copy it here");
        if (h.moves()) key("F", "Move it here");
        key("V", "Mirror it"), key("SPACE", h.set ? "Move it with the mouse" : "Keep it here"), key(";", "Keep it for other maps");
        if (h.kept >= 0 && partFiles.all.size() > 1) key(", .", "Another part");
        key("RMB", h.set ? "Let go of it" : "Put it away");
      } else if (t.kind == MapTool::GROUND && map.land_.on) {
        const LandHand &h = map.land_;
        const auto low = std::minmax_element(h.now.h.begin(), h.now.h.end());
        o.title = h.kept >= 0 ? landFiles.all[(size_t)h.kept].name : "Land in your hand";
        o.about = h.set ? "Stays here" : "At the cross";
        row(-1, "Size", fmt("%d x %d m", h.now.w, h.now.d), -1, nullptr, nullptr);
        row(-1, "Lowest to highest", metres((*low.second - *low.first) / 32.f), -1, nullptr, nullptr);
        row(PK_TURN, "Turned", fmt("%d deg", h.turn * 90) + (h.mirror ? ", mirrored" : ""), -1, "J", "L");
        row(PK_LIFT, "Higher than here", fmt("%.2f m", h.up), -1, "G", "H");
        row(PK_HIGH, "Soft edge", fmt("%d m", h.soft), part((float)h.soft, 0, LandPart::SOFT), "K", "I");
        row(PK_INK, "Grass and paving", h.cover ? "Come along" : "Stay as they are", -1, "[", "]");
        if (hit || h.set) {
          const LandHand::Tally &q = h.tally(h.place(at));
          o.bad = q.no;
          if (q.no) o.worry = std::string("It cannot come here: ") + q.no + ".";
          else if (q.left) o.worry = fmt("%d m2 stay as they are: water, blocks, streets of the city, and the edge of the map.", (int)q.left);
        }
        key("CLICK", "Put it here"), key("V", "Mirror it"), key("SPACE", h.set ? "Move it with the mouse" : "Keep it here"), key(";", "Keep it for other maps");
        if (h.kept >= 0 && landFiles.all.size() > 1) key(", .", "Another piece");
        key("RMB", h.set ? "Let go of it" : "Put it away");
      } else if (t.kind == MapTool::GROUND) {
        o.about = t.type ? "For every map of your own" : "It comes into your hand";
        if (t.type) row(-1, "Pieces of land", fmt("%d", (int)landFiles.all.size()), -1, nullptr, nullptr);
        else {
          row(PK_LONG, "Along x", metres(map.land_.size.x), part(map.land_.size.x, 4, LandPart::SIDE), "U", "O");
          row(PK_WIDE, "Along z", metres(map.land_.size.y), part(map.land_.size.y, 4, LandPart::SIDE), "N", "M");
        }
        key("CLICK", t.type ? "Take one" : "Take a copy of this land"), key("RMB", "Select");
      } else if (t.kind == MapTool::FLOAT) {
        const LooseBlocks *q = map.loose.it();
        o.about = q ? "It touches neither ground nor bridge" : "Nothing hangs in the air on this map";
        if (q) {
          const vec3 c = LooseList::middle(*q);
          row(PK_TURN, "Which one", fmt("%d of %d", map.loose.now + 1, (int)map.loose.all.size()), -1, "J", "L");
          row(-1, "Size", fmt("%d x %d x %.1f m", q->r.i1 - q->r.i0 + 1, q->r.j1 - q->r.j0 + 1, (q->b - q->a) * .5f), -1, nullptr, nullptr);
          row(-1, "Blocks (0.5 m)", fmt("%d", (int)q->blocks), -1, nullptr, nullptr);
          row(-1, "Most of it is", Blocks::name(q->m), -1, nullptr, nullptr);
          row(-1, "Above the ground", metres(cellMap().Y0 + q->a * .5f - cellMap().land(c.x, c.z)), -1, nullptr, nullptr);
          key("J L", "Go to the next one"), key("CLICK", "The one under the cross"), key("X", "Take this one away");
        }
      } else if (t.kind == MapTool::HOLE) {
        o.about = map.hole.none() ? "Point into a hole" : "It can be closed";
        if (!map.hole.none()) {
          row(-1, "Blocks (0.5 m)", fmt("%d", (int)map.hole.spot.size()), -1, nullptr, nullptr);
          row(-1, "Material", Blocks::name(map.hole.m), -1, nullptr, nullptr);
          row(-1, "It looks like", "", -1, nullptr, nullptr), o.row.back().paint = colourOf(map.hole.m);
          key("CLICK", "Close it");
        }
      } else if (t.kind == MapTool::PART && !map.boxy()) {
        o.about = t.type == 3 ? "For every map of your own" : "It comes into your hand";
        if (t.type == 3) row(-1, "Parts", fmt("%d", (int)partFiles.all.size()), -1, nullptr, nullptr);
        key("CLICK", t.type == 3 ? "Take one" : "Take what is under the cross");
      } else if (map.boxy()) {
        const bool cut = t.kind == MapTool::CUT, takes = t.kind == MapTool::PART;
        o.about = map.set ? "Stays here" : "At the cross";
        if (map.earthy()) soil(map.paints() ? "New ground" : "Ground");
        else if (map.stuffed()) stuff();
        const bool even = fabsf(map.cut.x - map.cut.z) < .01f;
        const float most = Blocks::Region::MOST * 2;
        row(PK_LONG, even ? "Across" : "Length and width", metres(map.cut.x), sqrtf(part(map.cut.x, 1, most)), "U", "O");
        row(PK_HIGH, map.earthy() && cut ? "Depth" : "Height", metres(map.cut.y), sqrtf(part(map.cut.y, .5f, 200)), "K", "I");
        row(PK_WIDE, "Width alone", metres(map.cut.z), sqrtf(part(map.cut.z, 1, most)), "N", "M");
        row(PK_LIFT, "Begins above the cross", metres(map.cutLift), part(map.cutLift, -100, 60), "G", "H");
        row(PK_TURN, "Direction", fmt("%d deg", degrees(map.cutYaw)), degrees(map.cutYaw) / 360.f, "J", "L");
        if (map.earthy() && (hit || map.set)) area(map.bed(at), map.paints() ? "To paint" : cut ? "To dig" : "To fill");
        else if (map.stuffed() && (hit || map.set)) {
          const MapTool::Tally &q = map.tally(at);
          row(-1, map.paints() ? "To paint (0.5 m)" : "New blocks (0.5 m)", fmt("%d", (int)q.blocks), -1, nullptr, nullptr);
          o.bad = q.no;
          if (q.no || q.spared) o.worry = q.no ? std::string("Nothing: ") + q.no + "." : std::string("A part stays free: ") + q.spared + ".";
        }
        key("CLICK", map.earthy() ? cut ? "Dig it out" : map.paints() ? "Paint the ground in it" : "Fill it up" : cut ? "Cut it out" : takes
            ? "Take a copy of it" : map.paints() ? "Paint what is in it" : "Fill the air in it");
        key("SPACE", map.set ? "Move it with the mouse" : "Keep it here");
      } else if (t.kind == MapTool::HOME) {
        const bool old = home.chosen(), house = map.over.kind == Structure::HOUSE;
        const MapHouse *h = home.main();
        o.about = old ? "Of the map" : "Changes a house, or puts one down";
        if (old) o.title = "House";
        const CityPlan::Lot l = h ? HomeTool::lot(*h) : CityPlan::Lot();
        row(PK_HIGH, h ? "Floors" : "Height", h ? fmt("%d, %.0f m", l.floors + 1, l.H) : fmt("%.0f m", home.fresh.high * .1f), -1, "K", "I");
        if (!old) row(PK_LONG, "Width", metres(home.wide), part(home.wide, Homes::NARROW, Homes::WIDE), "U", "O");
        if (!old) row(PK_WIDE, "Depth", metres(home.deep), part(home.deep, Homes::SHORT, Homes::DEEP), "N", "M");
        row(PK_INK, "Walls", HomeTool::wallName(home.walls()), -1, "[", "]");
        if (!home.walls()) row(PK_TURN, "Colour", old && home.look.wall < 0 ? "As it was" : "", -1, "J", "L"), o.row.back().paint = (int)((old && h ? h->wall : (unsigned)home.fresh.wall) & 0xffffff);
        if (old && home.was.size() > 1) row(-1, "Parts of it", fmt("%d", (int)home.was.size()), -1, nullptr, nullptr);
        if (home.no && (old || (hit && !map.over.kind))) o.worry = home.no, o.worry[0] = (char)toupper(o.worry[0]), o.worry += ".", o.bad = true;
        key("CLICK", old ? "Build it like that" : house ? "Change this one" : "Put it here");
        if (house) key("F", "Take its look");
        if (old) key("RMB", "Leave it as it was");
      } else if (t.kind == MapTool::DYE) {
        o.about = "Another material for blocks";
        key("CLICK", "Paint all that touch");
      } else {
        o.about = t.kind == MapTool::PAINT ? "Hold the button to paint" : "Hold the button to shape";
        row(PK_LONG, "Width", across(map.R * 2), wide, "U", "O");
        if (map.molds()) o.about = "Half a metre at a time", stuff();
        if (t.kind == MapTool::BRUSH && !(map.molds() && t.type == Stroke::LEVEL)) row(PK_HIGH, "Strength", fmt("%.1f", map.power), part(logf(map.power),
            logf(.25f), logf(40)), "K", "I");
        if (t.kind == MapTool::BRUSH && (hit || map.toLock()))
          map.toLock() ? row(PK_LIFT, "Locked height", fmt("%.2f m", map.height(at)), -1, "G", "H")
                       : row(PK_LIFT, "Height", fmt("%.2f m", map.height(at)), -1, nullptr, nullptr);
        if (map.pours()) {
          row(PK_HIGH, "Depth", fmt("%.1f m", map.depth()), part(logf(map.depth()), logf(Stroke::SHALLOW), logf(Stroke::DEEP)), "K", "I");
          if (hit || map.locked)
            map.locked ? row(PK_LIFT, "Locked surface", fmt("%.2f m", map.lock), -1, "G", "H")
                       : row(PK_LIFT, "Surface", fmt("%.2f m", map.height(at)), -1, nullptr, nullptr);
          if (hit && map.spills(at)) o.worry = "The water stands higher than the land beside it.";
        } else if (hit && MapTool::wet(at))
          row(-1, "Water above it", fmt("%.1f m", waterY(at.x, at.z) - MapTool::land(at).y), -1, nullptr, nullptr);
        if (map.footways()) row(-1, "Footways", map.walks ? "Unlocked" : "Locked", -1, nullptr, "V");
        key("CLICK", t.kind == MapTool::PAINT ? "Hold to paint" : "Hold to shape");
        if (map.edges()) {
          static const char *const SAYS[BLENDS] = {"Steps are drawn as straight lines, as everywhere", "Every cell keeps its corners", "Lines with round corners",
                                                   "One fades into the other", "They grow into each other in patches", "A row of stone runs between them"};
          o.about = SAYS[t.type - MapTool::EDGES];
        }
        if (map.puddles()) key("X", "Hold to wipe away");
        if (map.edges() && t.type != MapTool::EDGES + BL_ANGULAR) key("X", "Hold for an angular edge");
        if (map.pours() && map.locked && hit && MapTool::wet(at)) key("F", "This pond to that height");
        if (map.locks()) key("SPACE", map.locked ? "Unlock the height" : "Lock the height");
      }
      MapStep s;
      if (map.p.empty() && (hit || map.set) && map.rub(at, s))
        key("X", s.what == MapStep::TAKE ? "Take it away"
                 : s.what == MapStep::RUB ? "Erase what is in it"
                 : s.what == MapStep::DRAIN ? "This water away"
                 : t.kind == MapTool::BLOCK ? "Houses away"
                 : t.type < 0               ? "This path away"
                                            : "This road away");
      key("Z C", map.hand.on || map.land_.on ? "Another tool" : "Another one");
    } else if (brush.on) {
      o.title = "Paint", o.about = "A click gives a shape this look";
      row(-1, "Material", SHAPE_LOOKS[brush.look].name, -1, "Z", "C");
      row(PK_TURN, "Colour", "", -1, "J", "L");
      o.row.back().paint = brush.colour;
      key("CLICK", "Paint it"), key("SHIFT CLICK", "All alike in its object"), key("F", "Take the look from there"), key("RMB", "Done");
    } else if (above.on && above.whole) {
      const DressUp::Def &d = DressUp::all()[(size_t)above.what];
      o.title = d.name, o.about = "The side under the cross is its front";
      row(PK_LIFT, "Look", fmt("%d", above.look + 1), -1, "G", "H");
      Edit p;
      if (const char *no = dressed(p, false)) o.worry = no, o.worry[0] = (char)toupper(o.worry[0]), o.worry += ".", o.bad = true;
      key("CLICK", "Dress it"), key("Z C", "Another kind"), key("X", "All of it away"), key("RMB", "Done");
    } else if (above.on) {
      const WallAbove &q = above.hand;
      o.title = q.def().name, o.about = "Windows for the side of a shape";
      if (q.def().style >= 0) row(PK_INK, "Windows", WINDOWS[q.win].name, -1, "[", "]");
      row(PK_FADE, "Roof", ROOFS[q.roof].name, -1, ",", ".");
      row(PK_LIFT, "Look", fmt("%d", q.look + 1), -1, "G", "H");
      row(PK_LONG, "They begin at", fmt("%.2f m", q.first / 1000.f), part((float)q.first, 0, 40000), "U", "O");
      row(PK_HIGH, "Height of a floor", fmt("%.2f m", q.floor / 1000.f), part((float)q.floor, WallAbove::LOWEST, WallAbove::HIGHEST), "K", "I");
      row(PK_TURN, "Wall", "", -1, "J", "L"), o.row.back().paint = q.wall;
      row(PK_WIDE, "Stone", "", -1, "N", "M"), o.row.back().paint = q.trim;
      Edit p;
      if (const char *no = dressed(p, false)) o.worry = no, o.worry[0] = (char)toupper(o.worry[0]), o.worry += ".", o.bad = true;
      key("CLICK", "On this side"), key("SHIFT CLICK", "On all flat sides"), key("F", "Take them from there"), key("X", "Take them away"), key("RMB", "Done");
    } else if (fronts.on) {
      const WallFront *q = fronts.full                                                           ? &fronts.hand
                           : fronts.over >= 0 && fronts.over < (int)fronts.e.shape.fronts.size() ? &fronts.e.shape.fronts[(size_t)fronts.over]
                                                                                                 : nullptr;
      o.title = q ? q->def().name : "Shop fronts", o.about = !fronts.full     ? q ? "On this shape" : "Click one to take it"
                                                             : fronts.taken() ? "Taken from its place"
                                                                              : "For the side of a shape";
      if (q) {
        const FrontDef &d = q->def();
        const FormDef &s = FORMS[q->form];
        const bool shop = d.kind == CityPlan::MD_SHOP;
        if (shop) row(PK_FADE, "Trade", FrontTool::tradeOf(*q), -1, ",", ".");
        if (const std::string n = FrontTool::nameOf(*q); !n.empty()) row(PK_TURN, shop || d.arts > 10 ? "Name" : "Sign", n, -1, "J", "L");
        if (shop) row(PK_INK, "Shape", s.name, -1, "[", "]");
        row(PK_LIFT, "Look", fmt("%d", q->look + 1), -1, "G", "H");
        row(PK_LONG, "Width", fmt("%.2f m", q->w / 1000.f), part((float)q->w, (float)std::max(d.least, s.least), (float)std::min(d.most, s.most)), "U", "O");
        row(PK_HIGH, "Ground floor", fmt("%.2f m", q->h / 1000.f), part((float)q->h, (float)std::max(d.high, s.high), (float)WallFront::HIGH), "K", "I");
        row(PK_WIDE, "Stone", "", -1, "N", "M");
        o.row.back().paint = q->trim;
      }
      if (fronts.full && !fronts.no.empty()) o.worry = fronts.no + ".", o.worry[0] = (char)toupper(o.worry[0]), o.bad = true;
      if (fronts.full)
        key("CLICK", "Put it there"), key("Z C", "Another kind"), key("RMB", "Put away"), key("X", fronts.taken() ? "Take it away" : "Put away");
      else
        key("CLICK", "Take it"), key("F", "Another one like it"), key("X", "Take it away"), key("RMB", "A new one");
    } else if (trees.on) {
      o.title = "Tree", o.about = trees.i < 0 ? "A new one of the map" : "Of the map";
      const float S = trees.hand.size();
      row(PK_LONG, "Height", metres(S), sqrtf(part(S, Trees::LEAST, Trees::HIGHEST)), "U", "O");
      row(-1, "Crown", metres(S * .54f), -1, nullptr, nullptr);
      if (hit && !trees.same())
        if (const char *no = trees.no()) o.worry = no, o.worry[0] = (char)toupper(o.worry[0]), o.worry += ".", o.bad = true;
      key("CLICK", trees.i < 0 ? "Plant it" : "It stands here"), key("U O", "Smaller, larger"), key("RMB", trees.i < 0 ? "Put away" : "Leave as it was");
      trees.i < 0 ? key("Z C", "Another one") : key("X", "Take it away");
    } else if (full && lines.on) {
      typedef ShapeLines L;
      const L::Part &p = lines.now;
      o.title = lines.name(), o.about = "The shape is open";
      const float wide = hand.shape.across ? hand.size.z : std::max(hand.size.x, hand.size.z);
      if (p.kind == L::CORNER) {
        row(-1, "Along", metres((float)lines.c[(size_t)p.i].x), -1, nullptr, nullptr), row(-1, "Across", metres((float)lines.c[(size_t)p.i].z), -1, nullptr, nullptr);
        key("^ v < >", "Move the corner"), key("X", "Take the corner away");
      } else if (p.kind == L::SIDE) {
        if (lines.c.empty())
          row(PK_HIGH, "Pull out, push in", metres(hand.size.x), -1, "K", "I");
        else {
          const L::Bend &a = lines.at(p.i), &b = lines.at(p.i + 1);
          row(PK_HIGH, "Pull out, push in", metres((float)hypot(b.x - a.x, b.z - a.z)), -1, "K", "I");
          row(PK_LONG, "Curve", fmt("%d %%", a.b / 10), (a.b + 1000) / 2000.f, "U", "O");
        }
        key("K I", "Pull this side"), key("F", lines.c.empty() ? "Make corners" : "Two more corners");
      } else if (p.kind < L::UNDER) {
        const L::Rise q = lines.r.empty() ? L::Rise{1, lines.H, 0} : p.kind == L::TOP ? lines.r.back() : lines.r[(size_t)p.i];
        row(PK_HIGH, "Height", metres((float)q.h), -1, "K", "I");
        row(PK_LONG, "Width there", metres((float)q.w * wide), -1, "U", "O");
        row(PK_TURN, "Curve up to it", fmt("%d %%", q.b / 10), (q.b + 1000) / 2000.f, "J", "L");
        key("F", p.kind == L::TOP ? "A step on it" : "One more point");
        if (!lines.r.empty()) key("X", "Take the point away");
      }
      if (lines.face() != 99 && hand.shape.patterned(lines.face())) {
        const TexFit s = lines.skin(hand);
        row(PK_INK, "Texture size", fmt("%d %%", s.size / 10), sqrtf(part((float)s.size, TexFit::LEAST, TexFit::MOST)), "[", "]");
        row(PK_FADE, "Texture turned", fmt("%d deg", s.turn > 180 ? s.turn - 360 : s.turn), -1, ",", ".");
        row(-1, "Texture moved", fmt("%.2f, %.2f m", s.x / 1000., s.y / 1000.), -1, nullptr, nullptr);
        key("^ v < >", "Move the texture"), key("SPACE", p.kind == L::ALL ? "All textures as they were" : "The texture as it was");
      } else if (lines.face() != 99)
        row(-1, "Texture", strcmp(SHAPE_LOOKS[hand.shape.look].key, "plain") ? "Cannot be moved here" : "Paint has none", -1, nullptr, nullptr);
      key("Z C", "Another part"), key("RMB", "Close it");
    } else if (!some.empty() && !full) {
      o.title = fmt("%d chosen", (int)some.size()), o.about = "To be one object";
      key("SHIFT CLICK", "One more, or less"), key("F", "Make one object"), key(";", "Lock them, or not"), key("X", "Take them away"), key("RMB", "Let go");
    } else if (full && hand.kind == ED_HOUSE) {
      const HouseTool::Size z = HouseTool::measure(hand);
      o.title = z.name ? z.name : "Building", o.about = hand.id ? "Changed by this level" : "Of the city";
      if (z.floors) {
        row(PK_HIGH, "Floors", fmt("%d", z.floors), -1, "K", "I");
        row(PK_LONG, "Depth", metres(z.deep), -1, "U", "O");
        row(PK_WIDE, "Width", metres(z.wide), -1, "N", "M");
        row(PK_LIFT, "Front moved by", metres(hand.in[0] == 0 ? 0 : -hand.in[0]), -1, "G", "H");
        row(PK_TURN, "Colour", "As it was", -1, "J", "L");
        o.row.back().paint = hand.wall;
      }
      if (own) o.worry = "Something of this level stands here.";
      key("CLICK", "Build it"), key("RMB", "Leave it"), key("Z C", "Another kind");
    } else if (full && hand.kind == ED_DECAL) {
      const bool text = Decals::lettering(hand.what);
      const float turn_ = (float)degrees(-decals.turn);  // from how it was upright for him
      o.title = ::DECALS[hand.what].name;
      o.about = (text ? "\"" + hand.text + "\", " : "") + (decals.side(hand.out) > 0 ? "on the ground" : decals.side(hand.out) < 0 ? "below a ceiling" : "on a wall");
      if (!aims()) o.about = "In your hand";
      row(PK_LONG, "Size", fmt("%.1f x %.1f m", hand.size.x, hand.size.y), part(logf(std::max(hand.size.x, hand.size.y)), logf(.1f), logf(24)), "U", "O");
      row(PK_HIGH, "Height alone", fmt("%.2f m", hand.size.y), -1, "K", "I");
      row(PK_WIDE, "Width alone", fmt("%.2f m", hand.size.x), -1, "N", "M");
      row(PK_TURN, "Turned", fmt("%.0f deg", turn_), -1, "J", "L");
      if (hand.ink >= 0) row(PK_INK, "Colour", "", -1, "[", "]"), o.row.back().paint = hand.ink;
      if (text) row(PK_EDGE, "Outline", decals.edgeName(hand.edge), -1, nullptr, ";");
      row(PK_LIFT, "Wear", fmt("%d%%", hand.wear), hand.wear / 100.f, "G", "H");
      row(PK_FADE, "Opacity", fmt("%d%%", hand.fade), part((float)hand.fade, 10, 100), ",", ".");
      row(-1, "Half metres", grid ? "On" : "Off", -1, nullptr, "V");
      if (aims()) o.worry = decals.worry(o.bad);
      if (hand.ink >= 0) key("F", text ? "Write" : "Colour");
      if (pinned)
        key("^ v < >", "Move"), key("SPACE", "Move with the mouse"), key("CLICK", "Done");
      else {
        if (aims()) key("CLICK", "Stick it on");
        key("RMB", hand.id ? "Leave as it was" : "Put away");
      }
      if (cycles()) key("Z C", "Another one");
    } else if (full) {
      o.title = nameOf(hand);
      o.about = pinned ? "Selected" : hand.id || city ? "You are moving it" : stays ? "Made by you just now" : "In your hand";
      if (hand.kind == ED_PIECE) {
        const PieceDef &p = PIECES[hand.what];
        const float top = hand.what == PC_QUARTER ? std::min(p.hi.y, hand.size.x * .95f) : p.hi.y;
        if (p.hi.x > p.lo.x) row(PK_LONG, "Length", metres(hand.size.x), part(hand.size.x, p.lo.x, p.hi.x), "U", "O");
        if (p.hi.y > p.lo.y) row(PK_HIGH, "Height", metres(hand.size.y), part(hand.size.y, p.lo.y, top), "K", "I");
        if (p.hi.z > p.lo.z) row(PK_WIDE, "Width", metres(hand.size.z), part(hand.size.z, p.lo.z, p.hi.z), "N", "M");
      } else if (hand.kind == ED_SHAPE) {
        const bool even = fabsf(hand.size.x - hand.size.z) < .001f;
        auto size_ = [&](int which, const char *name, float v, int i, const char *less, const char *more) {
          const float lo = ShapeTool::least(i), hi = ShapeTool::most(hand, i);
          row(which, name, metres(v), sqrtf(part(v, lo, hi)), less, more);  // most are small: the bar moves faster there
        };
        size_(PK_LONG, even ? "Across" : "Length and width", hand.size.x, 0, "U", "O");
        size_(PK_HIGH, "Height", hand.size.y, 1, "K", "I");
        size_(PK_WIDE, "Width alone", hand.size.z, 2, "N", "M");
      } else if (hand.kind == ED_PICK) {
        row(PK_LONG, "Price", hand.price ? fmt("$%d", hand.price) : "Free", -1, "U", "O");
        row(PK_HIGH, "Back after", fmt("%d s", hand.back), -1, "K", "I");
        if (hand.what == PU_CASH) row(PK_WIDE, "Cash", fmt("$%d", hand.sum), -1, "N", "M");
      } else if (hand.kind == ED_JUMP) {
        row(PK_LONG, "Length", metres(hand.size.x), stays ? -1 : part(hand.size.x, 3, 300), stays ? nullptr : "U", stays ? nullptr : "O");
        row(-1, hand.size.y > 0 ? "Up" : "Down", metres(fabsf(hand.size.y)), -1, nullptr, nullptr);
      } else if (hand.kind == ED_AMBIENT)
        AmbientTool::rows(hand, row);
      if (hand.kind == ED_STAND) {
        if (!hand.of) o.title = objectFiles.all[(size_t)std::min(keptNow, (int)objectFiles.all.size() - 1)].name;
        row(-1, "Shapes in it", fmt("%d", hand.things), -1, nullptr, nullptr);
        row(-1, "Copies in this level", fmt("%d", hand.of ? copies(hand.of) : 0), -1, nullptr, nullptr);
      }
      if (!stays) {
        const int turn = degrees(hand.yaw);
        if (hand.kind == ED_AMBIENT ? AMBIENTS[hand.what].turns : hand.kind != ED_PICK && hand.kind != ED_TAPE)
          row(PK_TURN, "Direction", fmt("%d deg", turn), turn / 360.f, "J", "L");
        row(PK_LIFT, "Above ground", metres(lift), part(lift, -3, 30), "G", "H");
        row(-1, "Half metres", grid ? "On" : "Off", -1, nullptr, "V");
      }
      if (aims() && worry) o.worry = std::string(worryText(worry)) + ".", o.bad = worry & WO_TRACK;
      if (pinned && hand.kind == ED_SHAPE) key("F", "Open its corners");
      if (pinned && hand.kind == ED_STAND && hand.id) key("F", "Open the object");
      if (resting() && hand.id && group == SKATE && (hand.kind == ED_SHAPE || hand.kind == ED_STAND)) key(";", "Lock it");
      if (pinned)
        key("^ v < >", "Move"), key("SPACE", "Move with the mouse"), key("CLICK", "Done"), key("RMB", "Leave as it was");
      else {
        if (aims()) key("CLICK", stays ? "Keep this jump" : "Put down");
        key("RMB", hand.id || city ? "Leave as it was" : "Put away");
      }
      if (cycles() && !pinned) key("Z C", "Another one");
      if (group == JOBS && cycles() && !pinned && newJobs()) key("4", ware[JOBS] < newJobs() ? "New jobs" : "Jobs of the city");
    } else {
      if (const Edit *s = gLevel.find(inside)) {
        o.title = nameOf(*s), o.about = "Open: only its shapes can be chosen";
        row(-1, "Shapes in it", fmt("%d", s->things), -1, nullptr, nullptr);
        row(-1, "Copies that change with it", fmt("%d", copies(s->of)), -1, nullptr, nullptr);
        const int shut = (int)std::count_if(gLevel.list.begin(), gLevel.list.end(), [&](const Edit &e) { return e.kind == ED_STAND && e.of == s->of && e.locked; });
        if (shut) row(-1, "Copies that are locked", fmt("%d", shut), -1, nullptr, nullptr), o.worry = "Its shapes stay as they are as long as a copy is locked.", o.bad = true;
        if (!under.on) key("F", "Take it apart"), key("SPACE", "Keep it for other levels");
        key("RMB", "Close it");
      }
      if (trees.over >= 0)
        key("CLICK", "Select it"), key("F", "Copy it"), key("X", "Take it away");
      else if (under.on && under.hidden)
        key("X", "Bring it back");
      else if (under.on && under.e.kind == ED_HOUSE)
        key("CLICK", "Change it"), key("X", under.e.use == CityPlan::US_EMPTY ? "Bring it back" : "Take it away");
      else if (under.on && under.e.locked) {
        if (!inside) o.title = nameOf(under.e), o.about = "Locked: nobody can change it";
        key(";", "Take the lock off"), key("F", "Copy it");
      } else if (under.on) {
        const bool job = under.e.jobs(), made_ = under.e.made();
        key("CLICK", "Select it"), key("F", job || made_ ? "Its sheet" : "Copy it");
        if (made_) key("SPACE", "Try the job from here");
        if (!(under.city && job)) key("X", "Take it away");
        if (group == SKATE && !inside && !under.city && (under.e.kind == ED_SHAPE || under.e.kind == ED_STAND)) key(";", "Lock it");
      } else {
        key("W A S D", "Fly"), key("E Q", "Up, down");
        if (group != HOUSES && !inside) take_ = "Take: " + chosenName(), key("RMB", take_.c_str());
      }
    }
    if (sayNo && sayT > 0 && !o.title.empty()) o.worry = say, o.bad = true;
    return o;
  }
  mutable std::string take_;  // a KeyRow only points to its words
  static int colourOf(int material) {
    const vec3 c = Kit::melFinish(material).col;
    return (int)lroundf(c.x * 255) << 16 | (int)lroundf(c.y * 255) << 8 | (int)lroundf(c.z * 255);
  }
  // Every key of the tool in use.
  std::vector<KeyRow> keys() const {
    std::vector<KeyRow> o = {{"W A S D", "Fly"}, {"E Q", "Up, down"}, {"SHIFT", "Faster; turn finely"}, {"Z C", "Another one of this tool"}};
    auto add = [&](std::initializer_list<KeyRow> v) { o.insert(o.end(), v); };
    if (group == SCENE)
      add({{"J L", "Earlier, later (or wheel)"}, {"SPACE", "Stop the clock, or not"}, {"U", "Traffic"}, {"K", "People"}, {"N", "Birds, ships, smoke"},
           {"G", "Clear sky"}, {"X", "All as in the game"}, {"RMB", "Back to building"}});
    const bool lands = group == LAND && mapping() && map.now().kind == MapTool::GROUND;
    if (lands && map.land_.on)
      add({{"CLICK", "Put it here"}, {"J L", "Turn (or wheel)"}, {"V", "Mirror"}, {"G H", "Lower, higher"}, {"K I", "Edge harder, softer"},
           {"[ ]", "Heights alone; grass and paving too"}, {"SPACE", "Keep it in its place"}, {";", "Keep it for other maps"}, {", .", "Another kept piece"}, {"RMB", "Put it away"}});
    else if (lands)
      add({{"CLICK", "Take a copy of this land"}, {"U O", "Smaller, larger along x"}, {"N M", "Smaller, larger along z"}, {"SHIFT", "By ten metres"}, {"RMB", "Select"}});
    else if (group == LAND && mapping())
      add({{"CLICK", "Hold to shape or paint"}, {"U O", "Smaller, larger (or wheel)"}, {"K I", "Weaker, stronger"},
           {"SPACE", "Lock the height"}, {"G H", "Locked height"}, {"RMB", "Point back; select"},
           {"X", "Water away; wipe puddles"}, {"F", "Water: pond to that height"}});
    if (group == LAND && mapping() && map.footways()) add({{"V", "Lock, unlock footways"}});
    if (group == ROADS && map.now().kind == MapTool::DECK)
      add({{"CLICK", "Hold to lay a deck"}, {"X", "Hold to take it away"}, {"U O", "Smaller, larger (or wheel)"}, {"SPACE", "Lock the height"}, {"G H", "Locked height"}, {"RMB", "Select"}});
    else if (group == ROADS)
      add({{"CLICK", "Set a point"}, {"SPACE", "Lock the height of points"}, {"G H", "Locked height"}, {"F", "Build; take a street over"},
          {"RMB", "Point back; select"}, {"X", "Road away"}});
    if (group == BLOCKS && map.now().kind == MapTool::BLOCK) add({{"CLICK", "Fill the block"}, {"J L", "Other houses"}, {"RMB", "Select"}, {"X", "Houses away"}});
    if (group == BLOCKS && map.now().kind == MapTool::HOME)
      add({{"CLICK", "Choose a house; build it"}, {"K I", "Fewer, more floors"}, {"[ ]", "Windows or glass"}, {"J L", "Colour (or wheel)"}, {"U O", "New: narrower, wider"},
           {"N M", "New: less, more deep"}, {"F", "Look of the house at the cross"}, {"RMB", "Leave it; select"}, {"X", "House away"}});
    if (group == BLOCKS && map.now().kind == MapTool::SWAP)
      add({{"CLICK", "Change this material"}, {"[ ]", "New material"}, {"F", "Material at the cross"}, {"RMB", "Leave it; select"}});
    if (group == BLOCKS && map.now().kind == MapTool::TINT)
      add({{"CLICK", map.single() ? "Paint; hold and draw" : "Paint what is in it"}, {"[ ]", "Material"}, {"F", "Material at the cross"}});
    if (group == BLOCKS && map.now().kind == MapTool::TINT && map.single()) add({{"SHIFT", "Half a metre high"}, {"RMB", "Select"}});
    if (group == BLOCKS && map.now().kind == MapTool::ADD && map.single())
      add({{"CLICK", "Build; hold and draw"}, {"X", "Erase; hold and draw"}, {"SHIFT", "Half a metre high"}, {"[ ]", "Material"}, {"F", "Material at the cross"},
           {"RMB", "Select"}});
    if (group == BLOCKS && map.now().kind == MapTool::ADD && map.boxy())
      add({{"CLICK", "Fill the air in it"}, {"X", "Erase what is in it"}, {"[ ]", "Material"}, {"F", "Material at the cross"}});
    if (group == BLOCKS && map.now().kind == MapTool::CUT) add({{"CLICK", "Cut it out"}});
    if (group == BLOCKS && map.now().kind == MapTool::PART && !map.hand.on) add({{"CLICK", "Take it into your hand"}, {"RMB", "Select"}});
    if (group == BLOCKS && map.now().kind == MapTool::FLOAT) add({{"J L", "To the next one (or wheel)"}, {"CLICK", "The one under the cross"}, {"X", "Take it away"}, {"RMB", "Select"}});
    if (group == BLOCKS && map.now().kind == MapTool::HOLE) add({{"CLICK", "Close the hole"}, {"RMB", "Select"}});
    if (group == BLOCKS && map.hand.on)
      add({{"CLICK", "Copy it here"}, {"F", "Move it here"}, {"J L", "Turn (or wheel)"}, {"V", "Mirror"}, {"G H", "Lower, higher"}, {"U O", "Fewer, more in a row"},
           {"N M", "Where the row goes"}, {"K I", "Closer, wider apart"}, {"SPACE", "Keep it in its place"}, {"[ ]", "All or nothing; what fits"},
           {";", "Keep it for other maps"}, {", .", "Another kept part"}, {"RMB", "Put it away"}});
    if (group == BLOCKS && map.boxy())
      add({{"U O", "Smaller, larger"}, {"K I", "Lower, higher"}, {"N M", "Narrower, wider"}, {"G H", "Begin lower, higher"},
           {"J L", "Turn (or wheel)"}, {"SPACE", "Keep it in its place"}, {"RMB", "Select"}});
    if (group == BLOCKS && map.now().kind == MapTool::DYE) add({{"CLICK", "Paint blocks that touch"}, {"RMB", "Select"}, {"X", "Structure away"}});
    if (group == HOUSES && !mapping())
      add({{"CLICK", "Change; build"}, {"RMB", "Leave it"}, {"K I", "Fewer, more floors"}, {"U O", "Less, more deep"}, {"N M", "Narrower, wider"},
           {"G H", "Front back, forward"}, {"J L", "Colour (or wheel)"}, {"X", "Take away, bring back"}});
    if (group == DECALS)
      add({{"CLICK", "Stick it on, or select"}, {"^ v < >", "Along the surface"}, {"SPACE", "Move it with the mouse"}, {"RMB", "Put away; take again"},
           {"F", "Write; copy at the cross"}, {"U O", "Smaller, larger"}, {"K I", "Lower, higher"}, {"N M", "Narrower, wider"}, {"J L", "Turn (or wheel)"},
           {"[ ]", "Colour"}, {";", "Outline of letters"}, {"G H", "Less, more worn"}, {", .", "Fainter, stronger"}, {"V", "Half metres"}, {"X", "Take away"}});
    if (group == AMBIENT)
      add({{"CLICK", "Put down, or select"}, {"^ v < >", "Move what is selected"}, {"SPACE", "Move it with the mouse"}, {"RMB", "Put away; take again"},
           {"U O", "Smaller, larger"}, {"K I", "Less, more"}, {"J L", "Turn; colour (or wheel)"}, {"N M", "When it begins"}, {"SHIFT N M", "When it ends"},
           {"G H", "Sink, raise"}, {"V", "Half metres"}, {"F", "Copy"}, {"X", "Off, on again"}});
    if (group < HOUSES) {
      add({{"CLICK", "Put down, or select"}, {"^ v < >", "Move what is selected"}, {"SPACE", "Move it with the mouse"}});
      add({{"RMB", "Put away; take again"}, {"J L", "Turn (or wheel)"}});
      if (group == SKATE) add({{"U O", "Shorter, longer; a shape: smaller, larger"}, {"K I", "Lower, higher"}, {"N M", "Narrower, wider"}, {"SHIFT CLICK", "Choose several shapes"}, {"F", "Open what is selected"}, {";", "Lock a shape or an object, or not"}});
      if (group == PROP && MapRoom::can()) add({{"U O", "Trees: smaller, larger"}});
      if (group == FIND) add({{"U O", "Cheaper, dearer"}, {"K I", "Back sooner, later"}, {"N M", "Less, more cash"}});
      add({{"G H", "Sink, raise"}, {"V", "Half metres"}, {"F", group == JOBS ? "Sheet of a job" : "Copy"}, {"X", "Take away, bring back"}});
      if (group == JOBS) add({{"SPACE", "Try a new job from here"}});
      if (group == JOBS && newJobs()) add({{"4", "Jobs of the city, new ones"}});
    }
    add({{"T R", "Undo, redo"}, {"ENTER", "Save"}, {swapKey(), "Play here"}, {"TAB", "Hold: all of this tool"}, {"ESC", "Menu"}, {"?", "Hide this"}});
    return o;
  }
  static const char *swapKey() { return gOnline ? "0" : "Y"; }

  // ---- how it looks ----
  // What he sees of the effects of the level, with the one in his hand. To be called before anything is drawn. builds: he does.
  void ambience(bool builds) {
    gAmbientHour = !builds ? -1 : group == AMBIENT ? ANY_HOUR : scene.still ? scene.hour : -1;
    W.inHand(builds && full && hand.kind == ED_AMBIENT && aims() ? &hand : nullptr);
  }
  // What is in his hand, half transparent. To be called before the picture is made.
  void show() {
    decals.draw(aims() && hand.kind == ED_DECAL ? &hand : nullptr);
    if (mapping() && map.now().kind == MapTool::HOME && (home.chosen() ? !home.look.none() : hit && !map.over.kind)) R.thin = 2, home.show(), R.thin = 0;
    if (trees.on && hit) R.thin = 2, trees.show(), R.thin = 0;
    if (fronts.on) R.thin = 2, fronts.show(), R.thin = 0;
    if (hand.kind == ED_DECAL) return;
    if (!full || (!aims() && hand.kind != ED_HOUSE) || resting()) return;  // it stands there already
    R.thin = 2;
    if (hand.kind == ED_HOUSE) houses.show(hand);
    if (hand.kind == ED_PROP) {
      const mat4 X = mAt(hand.p, hand.yaw);
      if (propArt.mesh[hand.what].n) R.inst(&propArt.mesh[hand.what], X);
      if (propArt.glass[hand.what].n) R.inst(&propArt.glass[hand.what], X);
    } else if (hand.kind == ED_TAPE || hand.kind == ED_PICK) {  // weapons show their outline only
      const GpuMesh &m = placesArt.mesh[hand.kind == ED_TAPE ? (int)PU_TAPE : hand.what];
      if (m.n) R.inst(&m, mTrans(hand.p + vec3{0, .85f, 0}) * mScale(1.3f));
    } else if (hand.kind == ED_PIECE || hand.kind == ED_SHAPE || hand.kind == ED_STAND) {
      if (!ready || !(cast == hand) || (hand.kind == ED_STAND && (castAt != gLevel.version || castOf != keptNow))) {
        Kit k;
        if (hand.kind == ED_STAND) {
          for (const Edit *q : partsOf(hand)) k.shape(Level::placed(hand, *q));
          castAt = gLevel.version, castOf = keptNow;
        } else
          k.piece(hand);
        ghost.upload(k.mesh);
        cast = hand;
        ready = true;
      }
      if (ghost.n) R.inst(&ghost, mat4());
    }
    R.thin = 0;
  }
  // From the world to the canvas.
  struct Lens {
    vec3 eye, f, r, u;
    float k;
    explicit Lens(const View &v) : eye(v.eye), f(norm(v.at - v.eye)), r(norm(cross(f, vec3{0, 1, 0}))), u(cross(r, f)), k(ink.H * .5f / tanf(v.fov * .5f)) {}
    float depth(vec3 p) const { return dot(p - eye, f); }
    vec2 at(vec3 p) const {
      const vec3 d = p - eye;
      const float z = std::max(.05f, dot(d, f));
      return {ink.W * .5f + dot(d, r) / z * k, ink.H * .5f - dot(d, u) / z * k};
    }
  };
  static void edge(const Lens &l, vec3 a, vec3 b, float t, vec4 c) {
    static constexpr float NEAR_ = .1f;
    const float x = l.depth(a), y = l.depth(b);
    if (x < NEAR_ && y < NEAR_) return;
    if (x < NEAR_) a = lerp(a, b, (NEAR_ - x) / (y - x));
    if (y < NEAR_) b = lerp(b, a, (NEAR_ - y) / (x - y));
    const vec2 p = l.at(a), q = l.at(b);
    if (len(q - p) > .5f && std::max(fabsf(p.x), fabsf(q.x)) < 9000 && std::max(fabsf(p.y), fabsf(q.y)) < 9000) ink.line(p, q, t, c);
  }
  static void frame(const Lens &l, const Edit &e, float t, vec4 c) {
    if (e.kind == ED_DECAL) {
      const DecalFrame f(e.p, e.out, e.yaw);
      const vec3 m = e.p + f.n * .02f, r = f.r * (e.size.x * .5f), u = f.u * (e.size.y * .5f), q[4] = {m - r - u, m + r - u, m + r + u, m - r + u};
      for (int i = 0; i < 4; i++) edge(l, q[i], q[(i + 1) % 4], t, c);
      return;
    }
    const Edit::Box b = e.box();
    const vec3 f = yawDir(e.yaw) * b.hx, r = vec3{-sinf(e.yaw), 0, cosf(e.yaw)} * b.hz, m{b.p.x, 0, b.p.z};
    vec3 q[4] = {m + f + r, m + f - r, m - f - r, m - f + r};
    for (int i = 0; i < 4; i++) {
      const vec3 a = q[i], z = q[(i + 1) % 4], lo{0, b.y0, 0}, hi{0, b.y1, 0};
      edge(l, a + lo, z + lo, t, c);
      edge(l, a + hi, z + hi, t, c);
      edge(l, a + lo, a + hi, t, c);
    }
  }
  // The way through the air of a jump, about as it was flown: only its ends are known.
  static void flight(const Lens &l, const Edit &e, float t, vec4 c) {
    const vec3 way = yawDir(e.yaw) * e.size.x + vec3{0, e.size.y, 0};
    auto at_ = [&](float k) { return e.p + way * k + vec3{0, std::min(6.f, e.size.x * .12f) * 4 * k * (1 - k), 0}; };
    for (int i = 0; i < 16; i++) edge(l, at_(i / 16.f), at_((i + 1) / 16.f), t, c);
  }
  static std::string nameOf(const Edit &e) {
    if (e.kind == ED_HOUSE) return HouseTool::about(e);
    if (e.kind == ED_JUMP) return e.text;
    if (e.kind == ED_DECAL) return ::DECALS[e.what].name + (e.text.empty() ? "" : ": " + e.text);
    if (e.kind == ED_AMBIENT) return AMBIENTS[e.what].name;
    if (e.jobs() || (e.made() && e.id)) return JobMarks::name(e);
    if (e.made()) return e.kind == ED_MADE ? "A new job" : e.kind == ED_STAGE ? STAGES[e.what].name : "Another place";
    if (e.kind == ED_SHAPE) return ShapeTool::name(e);
    if (e.kind == ED_STAND) {
      const Edit *o = gLevel.find(e.of);
      return o ? o->text : "Object";
    }
    return e.kind == ED_PIECE ? PIECES[e.what].name : e.kind == ED_TAPE ? "Tape" : e.kind == ED_PICK ? Places::label(e.what) : PROPS[e.what].name;
  }
  static std::string sizes(const Edit &e) {
    if (e.kind == ED_PIECE || e.kind == ED_SHAPE) return fmt(",  %.1f long, %.1f high, %.1f wide", e.size.x, e.size.y, e.size.z);
    if (e.kind == ED_STAND) return fmt(",  %d shapes", e.things);
    if (e.kind == ED_JUMP) return fmt(",  %.1f m far, %.1f m %s", e.size.x, fabsf(e.size.y), e.size.y > 0 ? "up" : "down");
    if (e.kind == ED_DECAL) return fmt(",  %.1f by %.1f m", e.size.x, e.size.y);
    if (e.kind == ED_AMBIENT) return AmbientTool::sizes(e);
    if (e.kind != ED_PICK) return "";
    return (e.what == PU_CASH ? fmt(" of $%d", e.sum) : "") + (e.price ? fmt(",  costs $%d", e.price) : ",  free") + fmt(",  back after %d s", e.back);
  }
  template <class F>
  void eachMark(F f) const {
    if (group != JOBS) return;
    JobMarks::each(f);
    for (const Edit &e : gLevel.list)
      if (e.made()) f(e);
  }
  // The sizes of what is in his hand, each at an edge that it belongs to: of the nearer half of those the one that lies furthest out in the picture.
  void measure(const Lens &l) {
    auto put = [&](int which, const std::string &text, std::vector<vec3> at_, vec3 mid) {
      std::sort(at_.begin(), at_.end(), [&](vec3 a, vec3 b) { return len2(a - eye) < len2(b - eye); });
      std::vector<vec2> q;
      for (vec3 a : at_)
        if (l.depth(a) > .3f) q.push_back(l.at(a));
      if (l.depth(mid) < .3f) return;
      const vec2 m = l.at(mid);
      std::sort(q.begin(), q.begin() + (long)(q.size() + 1) / 2, [&](vec2 a, vec2 b) { return len(a - m) > len(b - m); });
      panels.label(which, text, q, m);
    };
    if (full && hand.kind == ED_HOUSE) {
      const HouseTool::Size z = HouseTool::measure(hand);
      if (!z.floors) return;
      std::vector<vec3> up;
      HouseTool::edges(hand, [&](vec3 a, vec3 b) {
        if (fabsf(a.x - b.x) + fabsf(a.z - b.z) < .01f)
          for (float k : {.9f, .6f, .3f}) up.push_back(lerp(a, b, k));
      });
      return put(PK_HIGH, HouseTool::floors(z.floors), up, z.at + vec3{0, z.high * .5f, 0});
    }
    if (aims() && hand.kind == ED_DECAL) {
      const DecalFrame f(hand.p, hand.out, hand.yaw);
      const vec3 r = f.r * (hand.size.x * .5f), u = f.u * (hand.size.y * .5f);
      put(PK_WIDE, fmt("%.1f m", hand.size.x), {hand.p - u, hand.p + u}, hand.p);
      put(PK_HIGH, fmt("%.1f m", hand.size.y), {hand.p + r, hand.p - r}, hand.p);
      return;
    }
    if (mapping() || lines.on || !aims() || (hand.kind != ED_PIECE && hand.kind != ED_SHAPE && hand.kind != ED_STAND && hand.kind != ED_PROP && hand.kind != ED_JUMP))
      return;
    const Edit::Box b = hand.box();
    const vec3 f = yawDir(hand.yaw), a = f * b.hx, r = vec3{-f.z, 0, f.x} * b.hz, g{b.p.x, b.y0, b.p.z}, up{0, b.y1 - b.y0, 0}, mid = g + up * .5f;
    if (hand.kind == ED_SHAPE) {
      put(PK_LONG, fmt("%.1f m", hand.size.x), {g + r, g - r, g + r + up, g - r + up}, mid);
      put(PK_HIGH, fmt("%.1f m", hand.size.y), {mid + a + r, mid + a - r, mid - a + r, mid - a - r}, mid);
      put(PK_WIDE, fmt("%.1f m", hand.size.z), {g + a, g - a, g + a + up, g - a + up}, mid);
    }
    if (hand.kind == ED_PIECE) {
      const PieceDef &p = PIECES[hand.what];
      if (p.hi.x > p.lo.x) put(PK_LONG, fmt("%.1f m", hand.size.x), {g + r, g - r, g + r + up, g - r + up}, mid);
      if (p.hi.y > p.lo.y) put(PK_HIGH, fmt("%.1f m", hand.size.y), {mid + a + r, mid + a - r, mid - a + r, mid - a - r}, mid);
      if (p.hi.z > p.lo.z) put(PK_WIDE, fmt("%.1f m", hand.size.z), {g + a, g - a, g + a + up, g - a + up}, mid);
    }
    if (!stays) put(PK_TURN, fmt("%d deg", degrees(hand.yaw)), {hand.p + f * (b.hx + .7f)}, hand.p);
  }
  static constexpr unsigned LOCKED = 0xb49aff;  // the colour of what nobody can change
  static void padlock(vec2 p) {
    const vec4 c = Ink::C(LOCKED), dark = Ink::C(Ink::NIGHT);
    for (int i = 0; i < 2; i++)
      for (int k = 0; k < 8; k++) {
        const float a = PI + PI * k / 8, b = PI + PI * (k + 1) / 8;
        ink.line({p.x + cosf(a) * 5, p.y - 2 + sinf(a) * 6}, {p.x + cosf(b) * 5, p.y - 2 + sinf(b) * 6}, i ? 2.2f : 4.6f, i ? c : dark);
      }
    ink.box(p.x - 9, p.y - 3, 18, 14, 3, dark), ink.box(p.x - 7.5f, p.y - 1.5f, 15, 11, 2, c), ink.disc(p.x, p.y + 4, 2, dark);
  }
  void paint(const View &v, float dt, GLuint fb, int pw, int ph) {
    ink.begin(fb, pw, ph);
    const float X = ink.W * .5f, Y = ink.H * .5f;
    const Lens l(v);
    const vec4 night = Ink::C(Ink::NIGHT, .7f);
    auto walls = [&](const Edit &e, float t, vec4 c) { HouseTool::edges(e, [&](vec3 a, vec3 b) { edge(l, a, b, t, c); }); };
    for (const Edit &e : gLevel.list)
      if (e.hides())
        if (const Edit o = shown(e); len2(o.p - eye) < 60 * 60) frame(l, o, 1.2f, Ink::C(0xff5a4a, .55f));
    for (int i = 0; i < SEATS; i++)  // what the others have in hand
      if (const Edit *e = i != gMen.me && building.held[i] ? gLevel.find(building.held[i]) : nullptr; e && !e->hides() && e->placed() && len(e->p - eye) < 150) {
        e->kind == ED_HOUSE ? walls(*e, 2.4f, Ink::C(MAN_COL[i], .95f)) : frame(l, *e, 2.4f, Ink::C(MAN_COL[i], .95f));
        const vec3 top = e->p + vec3{0, e->box().y1 - e->p.y + .4f, 0};
        if (l.depth(top) > .5f) ink.text(FN_CAPS, 15, l.at(top).x, l.at(top).y, Ink::C(MAN_COL[i]), Building::nameOf(i), 0, Hud::ol(2));
      }
    if (group == HOUSES && !mapping())
      for (const Edit &e : gLevel.list)
        if (e.kind == ED_HOUSE && len2(e.p - eye) < 200 * 200 && !(full && e.id == hand.id)) walls(e, 1.2f, Ink::C(Ink::CAB, .5f));
    if (group == FIND)
      for (const Edit &e : gLevel.list)
        if (e.kind == ED_JUMP && len(e.p - eye) < 250 && !(full && hand.id == e.id))
          frame(l, e, 1.6f, Ink::C(0xffd040, .8f)), flight(l, e, 1.6f, Ink::C(0xffd040, .8f));
    if (group == DECALS)  // those that nobody sees, because what they stuck to is gone
      for (const Edit &e : gLevel.list)
        if (e.kind == ED_DECAL && len2(e.p - eye) < 90 * 90 && !(full && hand.id == e.id) && DecalTool::lost(e)) frame(l, e, 1.6f, Ink::C(0xffa24a, .8f));
    std::vector<vec2> tags;
    if (group == AMBIENT) {
      auto line = [&](vec3 a, vec3 b, float t, vec4 c) { edge(l, a, b, t, c); };
      auto mark = [&](const Edit &e, bool ofCity, bool off) {
        const float D = len(e.p - eye);
        if (D > AmbientTool::SIGHT || (full && hand.id == e.id && !ofCity)) return;
        const bool on = under.on && !full && under.e.kind == ED_AMBIENT && len(under.e.p - e.p) < .01f && under.e.what == e.what;
        const unsigned c = off ? 0xff5a4a : AmbientTool::colour(e, ofCity);
        AmbientTool::mark(e, on ? 2.4f : 1.4f, Ink::C(c, on ? .95f : openAt(e.from, e.to, scene.now()) ? ofCity ? .6f : .85f : .3f), line);
        const vec3 top = e.p + vec3{0, 1.3f, 0};
        if (D > 40 || on || l.depth(top) < .5f) return;
        vec2 q = l.at(top);
        for (const vec2 &o : tags)
          if (fabsf(o.x - q.x) < 160 && fabsf(o.y - q.y) < 16) q.y = o.y - 16;
        tags.push_back(q);
        ink.text(FN_BODY, 14, q.x, q.y, Ink::C(off ? 0xff8a7a : Ink::PAPER, sat((40 - D) * .1f)), nameOf(e), 0, Hud::ol(2));
      };
      for (const Edit &e : W.ambient) mark(e, false, false);
      AmbientTool::eachCity(eye, [&](const Edit &e) { mark(e, true, false); });
      for (const Edit &e : gLevel.list)
        if (e.kind == ED_HIDE_AMBIENT) mark(AmbientTool::shown(e), false, true);
      if (aims()) AmbientTool::mark(hand, 2.4f, Ink::C(worry ? 0xffa24a : 0x7dff9a, .95f), line);
    }
    if (group == JOBS)  // the way from stage to stage of the one he works on
      if (const Edit *last = gLevel.find(myJob))
        for (const Edit *e : gLevel.parts(myJob)) {
          edge(l, last->p + vec3{0, .8f, 0}, e->p + vec3{0, .8f, 0}, 1.4f, Ink::C(Ink::CAB, .55f));
          last = e;
          for (const Edit *o : gLevel.parts(e->id)) edge(l, last->p + vec3{0, .8f, 0}, o->p + vec3{0, .8f, 0}, 1.2f, Ink::C(0x6ac8ff, .55f)), last = o;
        }
    if (group == JOBS)
      eachMark([&](const Edit &e) {
        const float D = len(e.p - eye);
        const bool giver = e.kind == ED_GIVER || e.kind == ED_MADE;
        if (D > 90 || (full && hand.kind == e.kind && hand.what == e.what && hand.id == e.id)) return;
        frame(l, e, 1.6f, Ink::C(giver ? 0xffd040 : 0x6ac8ff, !e.id ? .6f : e.made() && e.id != myJob && e.of != myJob && e.of != myStage ? .5f : .95f));
        const vec3 top = e.p + vec3{0, giver ? 2.2f : 1.9f, 0};
        if (D > 45 || l.depth(top) < .5f || (under.on && under.e.kind == e.kind && under.e.what == e.what && under.e.id == e.id)) return;
        vec2 q = l.at(top);
        for (const vec2 &o : tags)  // two may stand side by side
          if (fabsf(o.x - q.x) < 260 && fabsf(o.y - q.y) < 16) q.y = o.y - 16;
        tags.push_back(q);
        ink.text(FN_BODY, 14, q.x, q.y, Ink::C(Ink::PAPER, sat((45 - D) * .1f)), JobMarks::name(e), 0, Hud::ol(2));
      });
    const bool house = full && hand.kind == ED_HOUSE;
    if (house) {
      Edit was = Edit();
      was.kind = ED_HOUSE, was.what = hand.what, was.p = hand.p;
      const Edit *q = hand.id ? gLevel.find(hand.id) : nullptr;
      walls(q ? *q : was, 1.2f, Ink::C(Ink::PAPER, .4f));
      walls(hand, 2.4f, Ink::C(own ? 0xffa24a : 0x7dff9a, .95f));
    } else if (under.on && !full && under.e.kind == ED_HOUSE)
      walls(under.e, 2, Ink::C(under.e.use == CityPlan::US_EMPTY ? 0xff5a4a : under.city ? Ink::PAPER : Ink::CAB, .95f));
    else if (fronts.on) {
      auto line = [&](float t, vec4 c) { return [&l, t, c](vec3 a, vec3 b) { edge(l, a, b, t, c); }; };
      if (fronts.over >= 0 && !fronts.full) FrontTool::outline(fronts.e, fronts.e.shape.fronts[(size_t)fronts.over], line(2.4f, Ink::C(Ink::CAB, .95f)));
      if (fronts.full && fronts.hit) FrontTool::outline(fronts.e, fronts.hand, line(2.4f, Ink::C(fronts.no.empty() ? 0x7dff9a : 0xff5a4a, .95f)));
    } else if (above.on) {
      ShapeBody b;
      ShapeBody::Wall w;
      if (fronts.hit && !b.make(fronts.e.shape, fronts.e.size, ShapeBody::FAR) && b.wall(fronts.e.shape, fronts.side, w)) {
        WallFront q;  // the whole side
        q.side = fronts.side, q.x = 0, q.w = (int)(w.L * 1000), q.h = (int)(w.high * 1000);
        FrontTool::outline(fronts.e, q, [&](vec3 a, vec3 b) { edge(l, a, b, 2.4f, Ink::C(0x7dff9a, .95f)); });
      }
    } else if (under.on && !full && under.e.kind != ED_AMBIENT)  // those have marks
      frame(l, under.e, 2, Ink::C(under.hidden ? 0xff5a4a : under.e.locked ? LOCKED : under.city ? Ink::PAPER : Ink::CAB, .95f));
    if (mapping() && map.hand.on && (hit || map.hand.set)) {
      const PartHand::Tally &q = map.hand.tally(map.put(at));
      const int c = !q.no ? 0x7dff9a : map.hand.moves() && !q.stay ? 0xffa24a : 0xff5a4a;
      map.lines(hit, at, [&](vec3 a, vec3 b, bool faint) { edge(l, a, b, faint ? 1.2f : 1.8f, Ink::C(c, faint ? .6f : .95f)); });
    } else if (mapping() && map.land_.on && (hit || map.land_.set)) {
      const bool no = map.land_.tally(map.land_.place(at)).no;
      map.lines(hit, at, [&](vec3 a, vec3 b, bool) { edge(l, a, b, 1.6f, Ink::C(no ? 0xff5a4a : 0x7dff9a, .9f)); });
    } else if (mapping())  // blue: a tool that works on the other one
      map.lines(hit, at, [&](vec3 a, vec3 b, bool faint) { edge(l, a, b, faint ? 1.2f : 2, Ink::C(faint ? Ink::PAPER : map.turned ? 0x6ac8ff : 0x7dff9a,
          faint ? .5f : .95f)); });
    if (mapping() && map.roads()) {
      const MapTool::Way w = map.route(hit, at);
      for (size_t i = 1; i < w.p.size(); i++)
        if (MapTool::steep(w, i) > Shaping::SLOPE + .001f) edge(l, w.p[i - 1], w.p[i], 4, Ink::C(0xff5a4a, .95f));
    }
    if (mapping() && map.now().kind == MapTool::DECK) deck.lines([&](vec3 a, vec3 b, bool faint) { edge(l, a, b, faint ? 1.2f : 2, Ink::C(faint ? Ink::PAPER : 0x7dff9a, faint ? .5f : .95f)); });
    if (mapping() && map.now().kind == MapTool::HOME) home.lines([&](vec3 a, vec3 b) { edge(l, a, b, 2, Ink::C(home.no ? 0xff5a4a : 0x7dff9a, .95f)); });
    if (trees.on || trees.there()) {
      auto line = [&](const CellMap::Tree &t, float w, vec4 c) { TreeTool::lines(t, [&](vec3 a, vec3 b) { edge(l, a, b, w, c); }); };
      if (trees.on && trees.i >= 0) line(trees.was, 1.2f, Ink::C(Ink::PAPER, .4f));
      if (trees.on && hit) line(trees.hand, 2, Ink::C(!trees.same() && trees.no() ? 0xff5a4a : 0x7dff9a, .95f));
      if (!trees.on) line(TreeTool::all()[(size_t)trees.over], 2, Ink::C(Ink::PAPER, .95f));
    }
    const bool bad = worry & WO_TRACK;
    if (aims() && !house && hand.kind != ED_AMBIENT) {
      if (hand.kind == ED_JUMP) flight(l, hand, 3, Ink::C(0x7dff9a, .95f));
      if (hand.id)
        if (const Edit *q = self()) frame(l, *q, 1.2f, Ink::C(Ink::PAPER, .4f));
      bool none = false;
      const bool over = hand.kind == ED_DECAL && !decals.worry(none).empty();
      if (!lines.on) frame(l, hand, 2, Ink::C(bad || none ? 0xff5a4a : worry || over ? 0xffa24a : 0x7dff9a, .95f));
      const vec3 f = yawDir(hand.yaw) * (hand.box().hx + .7f);  // which way it looks
      if (hand.kind != ED_DECAL) edge(l, hand.p, hand.p + f, 3, Ink::C(Ink::CAB, .9f));
    }
    if (full && lines.on) {
      lines.lines(hand, [&](vec3 a, vec3 b, bool mine) { edge(l, a, b, mine ? 3.2f : 1.4f, Ink::C(mine ? Ink::CAB : Ink::PAPER, mine ? 1 : .75f)); });
      for (const ShapeLines::Part &p : lines.parts()) {
        const vec3 q = lines.spot(hand, p);
        if (l.depth(q) < .3f) continue;
        const vec2 c = l.at(q);
        const bool mine = p == lines.now, side = p.kind == ShapeLines::SIDE;
        ink.disc(c.x, c.y, mine ? 8 : side ? 3.5f : 5, Ink::C(mine ? Ink::CAB : side ? Ink::DUST : Ink::PAPER), 1.4f, Ink::C(Ink::NIGHT));
      }
    }
    for (int id : some)
      if (const Edit *e = gLevel.find(id)) {
        frame(l, *e, 2.4f, Ink::C(e->locked ? LOCKED : Ink::CAB, .95f));
        const Edit::Box b = e->box();
        if (const vec3 top{b.p.x, b.y1 + .3f, b.p.z}; e->locked && l.depth(top) > .5f) padlock(l.at(top));
      }
    if (const Edit *e = gLevel.find(inside)) frame(l, *e, 1.4f, Ink::C(0x6ac8ff, .8f));
    for (int i = 0; i < 2; i++) {
      const float t = i ? 2.f : 4.f;
      const vec4 c = i ? Ink::C(hit ? Ink::PAPER : Ink::DUST) : night;
      ink.line({X - 11, Y}, {X - 4, Y}, t, c), ink.line({X + 4, Y}, {X + 11, Y}, t, c);
      ink.line({X, Y - 11}, {X, Y - 4}, t, c), ink.line({X, Y + 4}, {X, Y + 11}, t, c);
    }
    if (!full && !mapping() && under.on && !fronts.on && !above.on) {
      const std::string a = nameOf(under.e) + (under.hidden ? ", hidden" : (under.city ? ", of the city" : under.e.locked ? ", locked" : "") + sizes(under.e));
      if (under.e.locked) padlock({X, Y + 74});
      ink.text(FN_BODY, 18, X, Y + 46, Ink::C(Ink::PAPER), a, 0, Hud::ol(2));
    }
    if (trees.there() && !trees.on)
      ink.text(FN_BODY, 18, X, Y + 46, Ink::C(Ink::PAPER), fmt("Tree of the map,  %.1f m high", TreeTool::all()[(size_t)trees.over].size()), 0, Hud::ol(2));
    if (mapping() && map.over.kind && map.p.empty() && !tray.open) {
      for (const auto &q : map.edge) edge(l, q.first, q.second, 2, Ink::C(0xffa24a, .9f));
      ink.text(FN_BODY, 18, X, Y + 46, Ink::C(Ink::PAPER), map.over.large ? "Too large to be taken away at once" : map.about(), 0, Hud::ol(2));
    }
    if (mapping() && hit && map.toLock() && map.now().kind != MapTool::DECK && !map.over.kind && !tray.open) ink.text(FN_BODY, 18, X, Y + 46, Ink::C(Ink::PAPER), map.gap(at), 0, Hud::ol(2));
    // Round the picture. The sizes come last: they keep clear of the panels.
    const Panel p = panel();
    const int gone = lost();
    std::string wrong = gone ? fmt("%d changes are in vain", gone) : "";
    if (!troubles.empty()) {
      std::vector<int> jobs;
      for (const auto &t : troubles)
        if (std::find(jobs.begin(), jobs.end(), t.job) == jobs.end()) jobs.push_back(t.job);
      wrong = (jobs.size() > 1 ? fmt("%d jobs may be impossible", (int)jobs.size()) : "Spoilt: " + troubles[0].why) + (gone ? ",  " + wrong : "");
    }
    panels.begin();
    const float top = panels.level(gLevel.name, workshop.dirty || mapRoom.dirty, wrong, swapKey()) + 12;
    tray.spots.all.clear(), tray.size = {ink.W, ink.H};
    panels.rail(top, rail(), place(group), full || brush.on || fronts.on || above.on || mapping() || group == SCENE, tray);
    const char *first = group == HOUSES && !mapping() && !full ? "Click a building first, then choose what it becomes."
                        : group == AMBIENT ? "Food carts, news stands, benches and bus stops are props. People come to them by themselves." : "";
    if (tray.open)
      panels.catalogue(top, rail()[(size_t)place(group)].name, goods(), first, group == JOBS, group, tray);
    else if (help && !chat.open) panels.keys(top, keys(), fmt("%d of %d things,  %d tapes", (int)gLevel.list.size(), (int)Level::MOST, finds.tapes(true)));
    if (!sheet.open) {
      panels.inspector(p, lit);
      panels.strip(p.strip);
    }
    const bool there = !sheet.open && !p.title.empty();  // then the inspector says why not
    if (sayT > 0 && !(sayNo && there)) panels.say(say, sayC, sat(sayT * 2));
    if (!sheet.open) measure(l), panels.sizes(lit);
    if (sheet.open) sheet.paint();
    if (naming.open) {
      const float w = 460, x = (ink.W - w) * .5f, y = ink.H * .5f - 70;
      ink.plate(x, y, w, 118, .93f);
      ink.text(FN_STEN, 22, x + 20, y + 26, Ink::C(Ink::CAB), naming.part ? "A name for the part" : "A name for the object");
      ink.box(x + 20, y + 44, w - 40, 30, 5, Ink::C(0x2a2730));
      ink.fit(FN_BODY, 19, x + 30, y + 59, Ink::C(Ink::PAPER), naming.text + "|", w - 60);
      ink.key(x + 20, y + 96, "ENTER", 12), ink.text(FN_BODY, 16, x + 28 + ink.keyW("ENTER", 12), y + 96.5f, Ink::C(Ink::PAPER), naming.part ? "Keep it" : "Make one object");
      ink.key(x + 240, y + 96, "ESC", 12), ink.text(FN_BODY, 16, x + 248 + ink.keyW("ESC", 12), y + 96.5f, Ink::C(Ink::PAPER), "Not now");
    }
    if (gOnline && !tray.open && (!help || chat.open)) chat.draw(dt, EditorPanels::RIM + EditorPanels::RAIL + 22, 90);
    ink.flush();
  }
};
static Editor editor;
bool Editor::offered() { return gLevel.on && building.lets(gMen.me) && (gOnline || editor.used); }
