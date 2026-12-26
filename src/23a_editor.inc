// ============================================================================
//  23a. THE LEVEL EDITOR
//      Building in the running city: a camera that flies, a cross in the
//      middle of the picture that points, a shelf of things to put down. What
//      is changed goes through the workshop (city/09_level_edits.inc), which
//      knows the rules; here is only what a person at a screen needs.
// ============================================================================

struct Editor {
  enum Act { NOTHING, PLAY, PAUSE };
  static const int SHELVES = 6, JOBS = 3, NEWJOB = 4, HOUSES = 5;  // the last: buildings of a city, or everything about a map that somebody has made
  struct Ware {
    EditKind kind;
    int what;
    std::string name;
  };
  static const char *shelfName(int i) {
    static const char *const N[SHELVES] = {"TO SKATE", "STREET", "TO FIND", "JOBS", "NEW", "HOUSES"};
    return i == HOUSES && MapRoom::can() ? "MAP" : N[i];
  }
  static const std::vector<Ware> &shelf(int i) {
    static const std::vector<std::vector<Ware>> all = [] {
      std::vector<std::vector<Ware>> o(SHELVES);
      for (int k = 0; k < PC_N; k++) o[0].push_back({ED_PIECE, k, PIECES[k].name});
      for (int k = 0; k < PR_COUNT; k++)
        if (*PROP_KEY[k]) o[1].push_back({ED_PROP, k, PROPS[k].name});
      o[2].push_back({ED_TAPE, 0, "Tape"});
      for (int k = 0; k < PICK_KINDS; k++)
        if (*PICK_KEY[k]) o[2].push_back({ED_PICK, k, Places::label(k)});
      o[2].push_back({ED_JUMP, 0, "The last jump"});
      for (int m = JobMarks::first(); m < JobMarks::first() + JobMarks::count(); m++) {
        o[JOBS].push_back({ED_GIVER, m, ""});  // their names can change
        for (int p = melbourne() ? JobKeys::PLACE_MEL : 0; p < (melbourne() ? JobKeys::PLACE_MEL + JobKeys::MEL_N * JobKeys::STOPS : (int)JP_N); p++)
          if (JobKeys::place(p) && JobKeys::jobOf(p) == m) o[JOBS].push_back({ED_PLACE, p, ""});
      }
      o[NEWJOB].push_back({ED_MADE, 0, "A new job"});
      for (int k = 0; k < SG_N; k++) o[NEWJOB].push_back({ED_STAGE, k, STAGES[k].name});
      o[NEWJOB].push_back({ED_STOP, 0, "Another place"});
      if (MapRoom::can())
        for (const MapTool::Tool &t : MapTool::tools()) o[HOUSES].push_back({ED_HOUSE, 0, t.name});
      else
        for (int u : HouseTool::uses()) o[HOUSES].push_back({ED_HOUSE, u, HouseTool::name(u)});
      return o;
    }();
    return all[i];
  }

  // ---- where he is, and what he holds ----
  vec3 eye, at, body;             // at: what the cross points to; body: where he stands meanwhile
  float yaw = 0, pitch = .35f, wheel = 0;
  bool hit = false, used = false, help = true, grid = false;  // hit: it points to something; used: this program has been building, so nothing he earns counts
  int group = 0, ware[SHELVES] = {};
  bool stays = false;               // what is in his hand has its place already: the jump that he has made last
  bool full = false, city = false;  // full: something is in his hand; city: it stood in the city before
  Edit hand;                        // has a number if it is in the level already
  Edit hide;                        // what takes the thing of the city away that it was
  float lift = 0;                   // how far above the ground it is to be
  vec3 size[PC_N];                  // as he had each piece last
  int worry = 0;
  Edit told;  // the one that worry is about
  int toldAt = -1;
  std::string say;
  float sayT = 0;
  unsigned sayC = Ink::PAPER;
  Found tape, jump;  // what he had found before he began to build
  std::vector<int> made;  // and the new jobs that he had done
  struct Under {     // the thing under the cross
    bool on = false, city = false, hidden = false;
    Edit e;       // as if it were in the level. Of a hidden one what is missing, but with the number of the edit that hides it
    int no = -1;  // of the pickups and tapes of the city: which one
  } under;
  JobSheet sheet;
  HouseTool houses;
  MapTool map;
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
  void tell(const std::string &s, unsigned c = Ink::PAPER) { say = s, sayT = 3.5f, sayC = c; }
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
           : gGuest && building.may == MAY_WATCH ? "The host lets nobody else build here."
           : gGuest && !building.whole ? "The level is still on its way."
           : gSeat->hero.dead || gSeat->hero.busted ? "Not now."
           : gSeat->hero.mode == PM_ENTER ? "Not while you get in."
                                          : nullptr;
  }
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
    yaw = look;
    pitch = .4f;
    eye = gSeat->hero.p + vec3{0, 5, 0} - yawDir(yaw) * 6.f;
    full = false;
    holding = 0;
    wheel = 0;
    sheet.open = false;
    looked = houses.nowAt = -1;
    places.showAll = true;
  }
  // Back into the street, where he was looking: at once, to try a ramp.
  void leave() {
    save();
    drop();
    sheet.open = false;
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
  bool mapping() const { return group == HOUSES && MapRoom::can(); }
  void point() {
    const vec3 d = dir();
    const Edit *mine = full && hand.id ? gLevel.find(hand.id) : nullptr;  // what is being moved is not in its own way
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
    at = o + d * t;
    if (group == HOUSES) {  // buildings alone
      under = Under();
      if (mapping()) return;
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
    }
    // The nearest thing that can be taken: of the level, of the city, or the place where something was.
    under = Under();
    float best = gone + t + .3f;
    auto look = [&](const Edit &e, bool ofCity, bool hidden, int no) {
      if (len2(e.p - eye) > FAR_ * FAR_) return;
      const float k = ray(e, eye, d, best);
      if (k >= best) return;
      best = k;
      under.on = true, under.city = ofCity, under.hidden = hidden, under.e = e, under.no = no;
    };
    for (const Edit &e : gLevel.list)
      if (!e.hides() && !e.jobs() && e.kind != ED_HOUSE && (!e.made() || group == NEWJOB) && (e.kind != ED_JUMP || group == 2)) look(e, false, false, -1);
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
    Edit h;
    h.kind = under.e.kind == ED_PICK ? ED_HIDE_PICK : under.e.kind == ED_TAPE ? ED_HIDE_TAPE : ED_HIDE;
    h.what = under.no >= 0 ? under.no : under.e.what;
    if (h.kind == ED_HIDE) h.p = under.e.p;
    return h;
  }
  // Hidden things of the city that are not there any more, in the part of it that is loaded: the file comes from another version of the game.
  static int lost() {
    int n = HouseTool::lost();
    for (const Edit &e : gLevel.list) {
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
  const Ware &chosen() const { return shelf(group)[(size_t)ware[group]]; }
  std::string chosenName() const {
    Edit e;
    e.kind = chosen().kind, e.what = chosen().what;
    return e.jobs() ? JobMarks::name(e) : chosen().name;
  }
  void drop() {  // whatever he has in his hand; the others may have it now
    full = false;
    if (holding) building.want(WANT_FREE);
    holding = 0;
  }
  void refuse(const std::string &why) {
    snd.play(SX_CLICK, .6f, 0, .7f);
    tell("That does not work: " + why + ".", 0xff8a4a);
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
    if (in.any || mx != 0 || my != 0 || std::find(in.down, in.down + K_COUNT, true) != in.down + K_COUNT) touched = now;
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
  void take() {  // from the shelf
    if (mapping()) return drop();
    if (group == HOUSES) return drop(), tell("Point to a building and click. Then Z and C change what it is.");
    const Ware &w = chosen();
    if (holding) building.want(WANT_FREE), holding = 0;
    if (group == NEWJOB && !work()) return;
    const float y = full ? hand.yaw : roundf(yaw / (PI / 12)) * (PI / 12);
    hand = Edit();
    hand.kind = w.kind;
    hand.what = w.what;
    hand.yaw = y;
    if (hand.jobs())
      if (const Edit *q = JobMarks::edit(w.kind, w.what)) hand = *q;  // there is one of each: it is moved
    if (w.kind == ED_PIECE) hand.size = size[w.what];
    if (w.kind == ED_PICK && w.what == PU_CASH) hand.sum = 100;
    if ((stays = w.kind == ED_JUMP) && !flown()) return;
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
    full = true;
    city = false;
    if (hand.jobs()) lift = 0;
  }
  // The jump that he has made last, while he tried the level: where he took off, which way and how far. Nobody could guess that by looking at a ramp.
  bool flown() {
    const Visitor::Flight &q = places.my().last;
    if (q.t <= 0) {
      full = stays = false;
      tell(gGuest ? "Only the host can record a jump." : "Play here (Y), make a jump and land it, then take it from this shelf.");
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
  bool aims() const { return full && (hit || stays); }
  // Whether there is something that a stage or a stop from the shelf can belong to.
  bool work() {
    const Edit *j = gLevel.find(myJob), *s = gLevel.find(myStage);
    if (!j || j->kind != ED_MADE) j = nullptr;
    if (!s || s->kind != ED_STAGE || !STAGES[s->what].stops) s = nullptr;
    const EditKind k = chosen().kind;
    if (k == ED_STAGE && !j) return full = false, tell("Put down a new job first, or point to one and click."), false;
    if (k == ED_STOP && !s) return full = false, tell("Only a search, a race and a chase have more places. Point to one and click."), false;
    return true;
  }
  void mine(const Edit &e) {  // from now on he works on this
    const Edit *s = e.kind == ED_STOP ? gLevel.find(e.of) : &e;
    if (!s) return;
    myJob = s->kind == ED_MADE ? s->id : s->of;
    myStage = s->kind == ED_STAGE ? s->id : 0;
  }
  void grab(bool copy) {
    if (!under.on || under.hidden) return tell(under.hidden ? "It is hidden. X brings it back." : "There is nothing here to take.");
    const Edit e = under.e;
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
      const Edit *now = e.id && !copy ? gLevel.find(e.id) : nullptr;
      hand = now ? *now : e;
      if (hand.kind == ED_PIECE) size[hand.what] = hand.size;
      city = new_;
      if (city) hide = away;
      if (copy) hand.id = 0;
      lift = 0;
      if (hand.kind == ED_JUMP) lift = clampf(hand.p.y - W.ground(hand.p.x, hand.p.z, hand.p.y).y, 0, 30);  // one takes off in the air
      stays = false;
      full = true;
      snd.play(SX_CLICK, .4f, 0, 1.4f);
    });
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
    if (!hit && !stays) return tell("Point to the ground or to something that stands on it.");
    const bool moved = hand.id || city || hand.jobs();
    std::vector<ChangeS> c;
    if (city) c.push_back(Building::set(hide));
    c.push_back(Building::set(hand));
    building.change(std::move(c), [this, moved, fresh = stays, made = hand.made()](int id, const std::string &why) {
      if (!id) return refuse(why);
      snd.play(SX_LAND, .5f);
      if (moved || fresh) full = false, holding = 0;
      if (fresh) tell("From now on this is a jump of the level.", 0x7dff9a);
      const Edit *q = made && !moved ? gLevel.find(id) : nullptr;
      if (!q) return;
      const Edit e = *q;
      mine(e);
      full = false;
      if (e.kind == ED_STOP || (e.kind == ED_STAGE && STAGES[e.what].stops)) {  // and the next place at once
        ware[NEWJOB] = (int)shelf(NEWJOB).size() - 1;
        if (const Edit *of = gLevel.find(myStage); of && (int)gLevel.parts(myStage).size() < STAGES[of->what].stops) take();
      } else if (e.kind == ED_MADE || e.what == SG_SAY)
        hold(id, [this, e] { sheet.show(e); });
      if (e.kind == ED_MADE) ware[NEWJOB] = 1 + SG_GO;  // what comes next is a stage
    });
  }
  void remove() {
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
    building.ask(std::move(q), [this, quiet, line = s.what == MapStep::ROAD || s.what == MapStep::PATH](int id, const std::string &why) {
      if (!id) return refuse(why);
      if (quiet) return;
      snd.play(SX_LAND, .5f);
      sayT = 0;
      if (line) map.p.clear();
    });
  }
  void mapKeys(Input &in, float dt) {
    auto ask = [this](const MapStep &s) { shapeMap(s, s.what == MapStep::STROKES && s.dab.size() && s.dab[0].tool != Stroke::RAMP); };
    auto hit_ = [&](Key k) {
      const bool h = in.hit[k];
      in.hit[k] = false;
      return h;
    };
    const int wide = in.down[K_IMP] - in.down[K_TRE] + 4 * ((wheel > 0) - (wheel < 0)), strong = in.down[K_HARD] - in.down[K_HEEL];
    wheel = 0;
    map.shape(0, wide * dt * 14), map.shape(1, strong * dt * 14);
    if (const int d = hit_(K_SHOVE) - hit_(K_KICK)) map.seed = 1 + (map.seed - 1 + d + 999) % 999;
    map.brush(in.down[K_FIRE], hit, at, dt, ask);
    const char *no = nullptr;
    if (hit_(K_FIRE) && (map.line() || map.now().kind == MapTool::BLOCK))
      no = hit ? map.click(at, ask) : "Point to the ground.";
    if (hit_(K_ENTER)) no = map.finish(ask);
    if (hit_(K_AIM) && !map.p.empty()) map.p.pop_back();
    if (hit_(K_X)) {
      MapStep s;
      if (!map.p.empty())
        map.p.clear();
      else if (hit && map.rub(at, s))
        shapeMap(s, false);
      else
        no = map.now().kind == MapTool::LINE ? "There is no road here that can go." : "T takes back what you did to the land.";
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
  void write() {  // what is on the sheet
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
  // Longer, higher, wider; also how far above the ground.
  void shape(const Input &in, float dt) {
    static const struct {
      Key less, more;
    } K[4] = {{K_TRE, K_IMP}, {K_HEEL, K_HARD}, {K_INDY, K_METHOD}, {K_BOARD, K_HORN}};
    bool any = false;
    for (int i = 0; i < 4; i++) {
      const int d = in.down[K[i].more] - in.down[K[i].less], h = in.hit[K[i].more] - in.hit[K[i].less];
      any |= d != 0;
      if (!d && !h) continue;
      const bool again = held > .35f && fmodf(held, .06f) < dt;
      if (!full || (!h && !again)) continue;
      if (hand.kind == ED_HOUSE) {
        if (const char *no = HouseTool::shape(hand, i, h ? h : d); no && h) refuse(no);
        continue;
      }
      const float step = (h ? h : d) * .1f;
      if (i == 3) {
        if (stays) continue;
        lift = clampf(lift + step, -3, 30);
        continue;
      }
      if (hand.kind == ED_PICK) {  // the same keys: what it costs, how long it stays away, what cash is worth
        const int s = (held > 2 ? 100 : 10) * (h ? h : d);
        if (i == 0) hand.price = std::max(0, std::min(100000, hand.price + s));
        if (i == 1) hand.back = std::max(10, std::min(86400, hand.back + s));
        if (i == 2 && hand.what == PU_CASH) hand.sum = std::max(10, std::min(100000, hand.sum + s));
      }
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
  }
  Act step(Input &in, float dt, float mx, float my) {
    auto hit_ = [&](Key k) {
      const bool h = in.hit[k];
      in.hit[k] = false;
      return h;
    };
    sayT = std::max(0.f, sayT - dt);
    building.busy();  // somebody who gets no answer is told so
    keep(in, mx, my);
    spoilt();
    if (sheet.open) {
      switch (sheet.step(in)) {
        case JobSheet::KEEP: write(); break;
        case JobSheet::LEFT: drop(); break;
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

    for (int i = 0; i < SHELVES; i++)
      if (hit_((Key)(K_1 + i))) {
        if (shelf(i).empty()) {  // on a map that somebody has made
          tell("This map has no jobs of its own. 5 makes new ones.");
          continue;
        }
        group = i;
        take();
      }
    if (const int d = hit_(K_CAM) - hit_(K_REPLAY)) {
      const int n = (int)shelf(group).size();
      if (mapping())
        map.choose(d), ware[HOUSES] = map.tool;
      else if (group == HOUSES && full)
        HouseTool::kind(hand, d);
      else if (full && ((!hand.id && !city) || group == JOBS)) {  // the first press only takes what was there last
        do
          ware[group] = (ware[group] + d + n) % n;
        while (quick && group == JOBS && chosen().kind != ED_GIVER);  // from job to job
      }
      if (group != HOUSES || !full) take();
      snd.play(SX_CLICK, .3f, 0, 1.6f);
    }
    if (mapping()) {
      point();
      mapKeys(in, dt);
    }
    int turn = hit_(K_SHOVE) - hit_(K_KICK);
    turn += (wheel > 0) - (wheel < 0);
    wheel = 0;
    if (turn && full && hand.kind == ED_HOUSE) {
      if (const char *no = HouseTool::colour(hand, turn)) refuse(no);
    } else if (turn && full && !stays)
      hand.yaw += turn * (quick ? PI / 180 : PI / 12);
    shape(in, dt);
    if (hit_(K_V)) {
      grid = !grid;
      tell(grid ? "Half a metre at a time." : "Anywhere.");
    }
    point();
    if (hit_(K_OLLIE) && group == NEWJOB) {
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
    } else if (aims()) {
      if (!stays) hand.p = at + vec3{0, lift, 0};
      Edit e = hand;
      if (Level::check(e) == nullptr) hand.p = e.p;
      if (!(told == hand) || toldAt != gLevel.version) {
        worry = worries(hand);
        told = hand;
        toldAt = gLevel.version;
      }
    }
    if (hit_(K_FIRE)) full ? put() : grab(false);
    if (hit_(K_AIM)) {
      if (full)
        drop();
      else
        take();
    }
    if (hit_(K_ENTER)) grab(true);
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

  // The keys for sizes, for whatever he holds.
  static const KeyRow *shapeKeys(bool find, bool house) {
    static const KeyRow A[3] = {{"U O", "Shorter, longer"}, {"K I", "Lower, higher"}, {"N M", "Narrower, wider"}},
                        B[3] = {{"U O", "Cheaper, dearer"}, {"K I", "Back sooner, later"}, {"N M", "Less, more cash"}},
                        C[4] = {{"U O", "Less, more deep"}, {"K I", "Fewer, more floors"}, {"N M", "Narrower, wider"}, {"G H", "Front back, forward"}};
    return house ? C : find ? B : A;
  }

  // ---- how it looks ----
  // What is in his hand, half transparent. To be called before the picture is made.
  void show() {
    if (!full || (!hit && hand.kind != ED_HOUSE)) return;
    R.thin = 2;
    if (hand.kind == ED_HOUSE) houses.show(hand);
    if (hand.kind == ED_PROP) {
      const mat4 X = mAt(hand.p, hand.yaw);
      if (propArt.mesh[hand.what].n) R.inst(&propArt.mesh[hand.what], X);
      if (propArt.glass[hand.what].n) R.inst(&propArt.glass[hand.what], X);
    } else if (hand.kind == ED_TAPE || hand.kind == ED_PICK) {  // weapons show their outline only
      const GpuMesh &m = placesArt.mesh[hand.kind == ED_TAPE ? (int)PU_TAPE : hand.what];
      if (m.n) R.inst(&m, mTrans(hand.p + vec3{0, .85f, 0}) * mScale(1.3f));
    } else if (hand.kind == ED_PIECE) {
      if (!ready || !(cast == hand)) {
        Kit k;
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
    if (e.jobs() || (e.made() && e.id)) return JobMarks::name(e);
    if (e.made()) return e.kind == ED_MADE ? "A new job" : e.kind == ED_STAGE ? STAGES[e.what].name : "Another place";
    return e.kind == ED_PIECE ? PIECES[e.what].name : e.kind == ED_TAPE ? "Tape" : e.kind == ED_PICK ? Places::label(e.what) : PROPS[e.what].name;
  }
  static std::string sizes(const Edit &e) {
    if (e.kind == ED_PIECE) return fmt(",  %.1f long, %.1f high, %.1f wide", e.size.x, e.size.y, e.size.z);
    if (e.kind == ED_JUMP) return fmt(",  %.1f m far, %.1f m %s", e.size.x, fabsf(e.size.y), e.size.y > 0 ? "up" : "down");
    if (e.kind != ED_PICK) return "";
    return (e.what == PU_CASH ? fmt(" of $%d", e.sum) : "") + (e.price ? fmt(",  costs $%d", e.price) : ",  free") + fmt(",  back after %d s", e.back);
  }
  template <class F>
  void eachMark(F f) const {
    if (group == JOBS) JobMarks::each(f);
    if (group == NEWJOB)
      for (const Edit &e : gLevel.list)
        if (e.made()) f(e);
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
      if (const Edit *e = i != gMen.me && building.held[i] ? gLevel.find(building.held[i]) : nullptr; e && !e->hides() && len(e->p - eye) < 150) {
        e->kind == ED_HOUSE ? walls(*e, 2.4f, Ink::C(MAN_COL[i], .95f)) : frame(l, *e, 2.4f, Ink::C(MAN_COL[i], .95f));
        const vec3 top = e->p + vec3{0, e->box().y1 - e->p.y + .4f, 0};
        if (l.depth(top) > .5f) ink.text(FN_CAPS, 15, l.at(top).x, l.at(top).y, Ink::C(MAN_COL[i]), Building::nameOf(i), 0, Hud::ol(2));
      }
    if (group == HOUSES)
      for (const Edit &e : gLevel.list)
        if (e.kind == ED_HOUSE && len2(e.p - eye) < 200 * 200 && !(full && e.id == hand.id)) walls(e, 1.2f, Ink::C(Ink::CAB, .5f));
    if (group == 2)
      for (const Edit &e : gLevel.list)
        if (e.kind == ED_JUMP && len(e.p - eye) < 250 && !(full && hand.id == e.id))
          frame(l, e, 1.6f, Ink::C(0xffd040, .8f)), flight(l, e, 1.6f, Ink::C(0xffd040, .8f));
    std::vector<vec2> tags;
    if (group == NEWJOB)  // the way from stage to stage of the one he works on
      if (const Edit *last = gLevel.find(myJob))
        for (const Edit *e : gLevel.parts(myJob)) {
          edge(l, last->p + vec3{0, .8f, 0}, e->p + vec3{0, .8f, 0}, 1.4f, Ink::C(Ink::CAB, .55f));
          last = e;
          for (const Edit *o : gLevel.parts(e->id)) edge(l, last->p + vec3{0, .8f, 0}, o->p + vec3{0, .8f, 0}, 1.2f, Ink::C(0x6ac8ff, .55f)), last = o;
        }
    if (group == JOBS || group == NEWJOB)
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
    else if (under.on && !full)
      frame(l, under.e, 2, Ink::C(under.hidden ? 0xff5a4a : under.city ? Ink::PAPER : Ink::CAB, .95f));
    if (mapping())
      map.lines(hit, at, [&](vec3 a, vec3 b, bool faint) { edge(l, a, b, faint ? 1.2f : 2, Ink::C(faint ? Ink::PAPER : 0x7dff9a, faint ? .5f : .95f)); });
    const bool bad = worry & WO_TRACK;
    if (aims() && !house) {
      if (hand.kind == ED_JUMP) flight(l, hand, 3, Ink::C(0x7dff9a, .95f));
      if (hand.id)
        if (const Edit *q = gLevel.find(hand.id)) frame(l, *q, 1.2f, Ink::C(Ink::PAPER, .4f));
      frame(l, hand, 2, Ink::C(bad ? 0xff5a4a : worry ? 0xffa24a : 0x7dff9a, .95f));
      const vec3 f = yawDir(hand.yaw) * (hand.box().hx + .7f);  // which way it looks
      edge(l, hand.p, hand.p + f, 3, Ink::C(Ink::CAB, .9f));
    }
    for (int i = 0; i < 2; i++) {
      const float t = i ? 2.f : 4.f;
      const vec4 c = i ? Ink::C(hit ? Ink::PAPER : Ink::DUST) : night;
      ink.line({X - 11, Y}, {X - 4, Y}, t, c), ink.line({X + 4, Y}, {X + 11, Y}, t, c);
      ink.line({X, Y - 11}, {X, Y - 4}, t, c), ink.line({X, Y + 4}, {X, Y + 11}, t, c);
    }
    // What the cross has, or the hand.
    std::string a, b;
    unsigned c = Ink::PAPER;
    if (mapping()) {
      a = map.about();
    } else if (full) {
      a = nameOf(hand) + sizes(hand);
      if (house && own) b = "Something of this level stands here.", c = 0xffc27a;
      if (lift != 0 && !house) a += fmt(",  %.1f above the ground", lift);
      if (hit && worry && !house) b = std::string(worryText(worry)) + ".", c = bad ? 0xff8a7a : 0xffc27a;
    } else if (under.on) {
      a = nameOf(under.e) + (under.hidden ? ", hidden" : under.city ? ", of the city" : "");
      if (!under.hidden) a += sizes(under.e);
    }
    if (!a.empty()) ink.text(FN_BODY, 18, X, Y + 46, Ink::C(Ink::PAPER), a, 0, Hud::ol(2));
    if (!b.empty()) ink.text(FN_BODY, 18, X, Y + 70, Ink::C(c), b, 0, Hud::ol(2));
    if (sayT > 0) ink.text(FN_BODY, 20, X, Y + 104, Ink::C(sayC, sat(sayT * 2)), say, 0, Hud::ol(2));
    // The level, and the shelf.
    ink.plate(24, 22, 330, 62 + 22 * !troubles.empty(), .8f);
    ink.fit(FN_STEN, 25, 40, 43, Ink::C(Ink::CAB), gLevel.name, 298);
    const int gone = lost();
    ink.fit(FN_BODY, 15, 40, 67, Ink::C(gone ? 0xffc27a : Ink::PAPER),
            fmt("%d of %d things,  %d tapes%s", (int)gLevel.list.size(), (int)Level::MOST, finds.tapes(true),
                workshop.dirty || mapRoom.dirty ? ",  not saved yet" : "") +
                (gone ? fmt(",  %d in vain", gone) : ""),
            298);
    if (!troubles.empty()) {
      std::vector<int> jobs;
      for (const auto &t : troubles)
        if (std::find(jobs.begin(), jobs.end(), t.job) == jobs.end()) jobs.push_back(t.job);
      ink.fit(FN_BODY, 15, 40, 89, Ink::C(0xffc27a), jobs.size() > 1 ? fmt("%d jobs may be impossible", (int)jobs.size()) : "Spoilt: " + troubles[0].why, 298);
    }
    const auto &w = shelf(group);
    const float x0 = X - 430, y0 = ink.H - 74;
    ink.plate(x0, y0, 860, 54, .8f);
    float x = x0 + 16;
    for (int i = 0; i < SHELVES; i++) {
      x += ink.key(x, y0 + 27, std::to_string(i + 1), 13, i == group ? Ink::CAB : Ink::PAPER) + 7;
      ink.text(FN_CAPS, 16, x, y0 + 27, Ink::C(i == group ? Ink::CAB : Ink::PAPER), shelfName(i));
      x += ink.width(FN_CAPS, 16, shelfName(i)) + 18;
    }
    x += ink.keys(x, y0 + 27, "Z C", 13) + 10;
    ink.fit(FN_STEN, 22, x, y0 + 27, Ink::C(Ink::PAPER), chosenName() + fmt("  %d/%d", ware[group] + 1, (int)w.size()), x0 + 844 - x);
    if (help) {
      const KeyRow K[] = {{"W A S D", "Fly"},
                          {"E Q", "Up, down"},
                          {"SHIFT", "Faster; turn finely"},
                          {"CLICK", "Put down, or take"},
                          {"RIGHT", "Put away"},
                          {"J L", group == HOUSES ? "Colour (or wheel)" : "Turn (or wheel)"},
                          {"U O", "Shorter, longer"},
                          {"K I", "Lower, higher"},
                          {"N M", "Narrower, wider"},
                          {"G H", "Sink, raise"},
                          {"F", "Copy; sheet of a job"},
                          {"X", "Take away, bring back"},
                          {"T R", "Undo, redo"},
                          {"V", "Half metres"},
                          {"SPACE", "Try a new job from here"},
                          {"ENTER", "Save"},
                          {gOnline ? "0" : "Y", "Play here"},
                          {"ESC", "Menu"},
                          {"TAB", "Hide this"}};
      static const KeyRow M[] = {{"W A S D", "Fly"},
                                 {"E Q", "Up, down"},
                                 {"SHIFT", "Faster"},
                                 {"Z C", "Another tool"},
                                 {"CLICK", "Hold to shape; set a point"},
                                 {"U O", "Smaller, larger (or wheel)"},
                                 {"K I", "Weaker, stronger"},
                                 {"RIGHT", "Take back a point"},
                                 {"F", "Build the road"},
                                 {"J L", "Other houses"},
                                 {"X", "Road or houses away"},
                                 {"T R", "Undo, redo"},
                                 {"ENTER", "Save"},
                                 {gOnline ? "0" : "Y", "Play here"},
                                 {"ESC", "Menu"},
                                 {"TAB", "Hide this"}};
      const bool land = mapping();
      const int n = land ? sizeof M / sizeof *M : sizeof K / sizeof *K;
      const float px = ink.W - 268, h = 22;
      ink.plate(px, 22, 244, n * h + 18, .72f);
      for (int i = 0; i < n; i++) {
        const float y = 42 + i * h;
        const KeyRow &q = land                                  ? M[i]
                          : i >= 6 && i < 9 + (group == HOUSES) ? shapeKeys(full ? hand.kind == ED_PICK : group == 2, group == HOUSES)[i - 6]
                                                                : K[i];
        ink.keys(px + 10, y, q.k, 10.5f);
        ink.fit(FN_BODY, 14.5f, px + 98, y, Ink::C(Ink::PAPER), q.d, 140);
      }
    }
    if (sheet.open) sheet.paint();
    if (gOnline) chat.draw(dt);
    ink.flush();
  }
};
static Editor editor;
