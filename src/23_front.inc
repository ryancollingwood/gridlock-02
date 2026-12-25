// ============================================================================
//  23. FRONT END
//      The title over a flight through the city, the pause menu with its
//      pages, the options and the count of what the player has been up to.
//      Everything works from the keyboard and with the mouse.
// ============================================================================

struct Tally {  // since the game was started
  double way[4] = {};
  int stolen = 0, crashes = 0, wrecks = 0, busts = 0, wipes = 0;
  float air = 0, top = 0;
  Big earned = 0, cashWas = 40;
  double secs = 0;
  float airT = 0;
  vec3 last;
  bool seeded = false;
  float hitT = 9;
  int takenVeh = -1;
  uint32_t takenGen = 0;  // way: metres on foot, on the board, at the wheel, on two wheels
  void step(float dt) {
    secs += dt;
    hitT += dt;
    float d = len(flat(gSeat->hero.p - last));
    if (seeded && d < 3) way[gSeat->hero.mode == PM_BOARD ? 1 : gSeat->hero.mode == PM_CAR ? 2 : gSeat->hero.mode == PM_BIKE ? 3 : 0] += d;
    last = gSeat->hero.p;
    seeded = true;
    if (gSeat->hero.cash > cashWas) earned += gSeat->hero.cash - cashWas;
    cashWas = gSeat->hero.cash;
    if (gSeat->hero.riding()) top = std::max(top, len(gSeat->hero.v) * 2.237f);
    for (auto &e : gEvents.last) {
      if (e.type == EV_ENTER && e.by == gSeat->driver() && e.who >= 0 && (e.who != takenVeh || cars.v[e.who].gen != takenGen)) {
        stolen++;
        takenVeh = e.who;
        takenGen = cars.v[e.who].gen;
      }
      if (e.type == EV_CRASH && gSeat->hero.riding() && e.who == gSeat->hero.veh && e.mag > 4 && hitT > .8f) {
        crashes++;
        hitT = 0;
      }
      if (e.type == EV_WRECKED && e.by == gSeat->driver()) wrecks++;
      if (e.type == EV_WASTED) wipes++;
      if (e.type == EV_BUSTED) busts++;
    }
    bool up = false;
    if (gSeat->hero.mode == PM_BOARD)
      up = gSeat->sk8->st == SK_AIR;
    else if (gSeat->hero.riding() && gSeat->hero.veh >= 0) {
      const Vehicle &c = cars.v[gSeat->hero.veh];
      up = !(c.contact[0] || c.contact[1] || c.contact[2] || c.contact[3]) && len(c.v) > 3;
    }
    if (up) {
      airT += dt;
      if (airT > .35f) air = std::max(air, airT);
    } else
      airT = 0;
  }
};

struct Front {
  enum Page { HOME, KEYS, OPTIONS, STATS, CHART, NET, LEVELS } page = HOME;
  int sel = 0, opt = 0, tab = GU_FOOT;
  float t = 0, pageT = 0;
  bool travel = false;  // to the other city: the program starts again there
  // ---- playing with others ----
  std::string name = "PLAYER", address, notice;  // who he is, whom he called last, and what the title has to tell him
  Addr dest;                                     // whom to call when steer() says JOIN
  int toCity = -1;                               // where to start again: -1 for the other city, which is then remembered
  std::string toHost, toNote;                    // and there: call this address, say this
  std::string toMap;                             // the file of the map that the host is on
  bool sent = false, netRead = false;            // sent: this program was started to join somebody, and is not sent on once more
  void again(int city, const std::string &host_, const std::string &say) {
    toCity = city;
    toHost = host_;
    toNote = say;
    quit = travel = true;
  }
  // The city of the program that he is in. A map that somebody has made leads back to the one that he came from.
  static City here() { return gCity == OWN_MAP ? Saves::base : gCity; }
  // ---- levels ----
  std::string toLevel;                         // start again with this one
  bool toEdit = false;                         // and build there
  std::string fresh = "NEW LEVEL";             // the name of the next new one
  std::vector<LevelFiles::Entry> levels;       // as they were when the page was opened
  std::vector<MapFiles::Entry> maps;
  void open(const std::string &path, bool edit) {  // the level says where it lies
    toLevel = path;
    toEdit = edit;
    again(here(), "", "");
  }
  bool quit = false, title = true, direct = false, asked = false;
  Tally tally;  // asked: QUIT in the middle of a game wants a second press. direct: the map was opened from the game and closes back into it
  bool shake = true, invert = false;
  int gain = 2, sky = 0;
  float startHour = 17.1f;  // options
  vec2 mouse{-1, -1};
  bool moved = false, press = false, click = false;
  float wheel = 0;  // from the window, in canvas units
  static float gainOf(int i) {
    static const float g[] = {.5f, .75f, 1, 1.4f, 2};
    return g[i];
  }
  void tick_(float p = 1.6f) { snd.play(SX_CLICK, .30f, 0, p); }
  void point(float x, float y) {
    vec2 q{x * ink.H * ink.pw / std::max(1, ink.ph), y * ink.H};
    if (len(q - mouse) > .3f) {
      mouse = q;
      moved = true;
    }
  }  // x and y as shares of the picture

  // ---- a flight over the city ----
  int leg = -1;
  float legT = 0;
  vec3 focus = homePoint();
  // Called once per frame on the title. Cuts happen in the dark, where a moment's wait for the new surroundings does not show.
  View fly(float dt) {
    const auto &L = cityDef().flight;
    legT += dt;
    if (leg < 0 || legT >= L[leg].len) {
      leg = (leg + 1) % L.n();
      legT = 0;
      const Flight &l = L[leg];
      focus = {(l.e0.x + l.a0.x) * .5f, 0, (l.e0.z + l.a0.z) * .5f};
      gEnv.hour = l.hour;
      W.stream(focus, {0, 0, 0}, true);
    }
    const Flight &l = L[leg];
    float u = legT / l.len, w = u + .06f * sinf(u * TAU);
    View v;
    v.eye = lerp(l.e0, l.e1, w);
    v.at = lerp(l.a0, l.a1, w) + vec3{0, 1.2f * sinf(t * .5f), 0};
    v.fov = l.fov;
    v.roll = .012f * sinf(t * .37f);
    v.fade = sat(legT * 1.5f) * sat((l.len - legT) * 1.8f);
    vec3 d = norm(flat(v.at - v.eye));
    focus = flat(v.eye) + d * std::min(70.f, len(flat(v.at - v.eye)) * .5f);
    gEnv.hour = l.hour;
    return v;
  }
  void leave() {
    title = false;
    leg = -1;
    gEnv.hour = startHour;
    W.stream(gSeat->hero.p, {0, 0, 0}, true);
    hud.t = hud.playT = 0;
    hud.guideWas = -1;
  }  // from the title into the game

  // ---- what the options do ----
  void apply(float dt) {
    t += dt;
    if (!sky || gGuest) return;  // the sky over a guest is the host's
    auto to = [&](float &v, float w, float k) { v = v < w ? std::min(w, v + k * dt) : std::max(w, v - k * dt); };
    to(gEnv.rain, sky == 2 ? .85f : 0, .25f);
    to(gEnv.wet, sky == 2 ? 1.f : 0, sky == 2 ? .10f : .03f);
    to(gEnv.fog, sky == 3 ? .75f : 0, .15f);
  }
  static int dayPart(float h) {
    h = fmodf(h + 24, 24.f);
    return h < 5 ? 6 : h < 7.5f ? 0 : h < 11 ? 1 : h < 14 ? 2 : h < 17.6f ? 3 : h < 19.6f ? 4 : h < 23 ? 5 : 6;
  }
  void option(int i, int d) {
    static const float H[] = {6.2f, 9, 12.5f, 16, 18.4f, 21.3f, .5f};
    if (gGuest && i > 3) return;
    if (!d) d = 1;
    tick_(d > 0 ? 1.8f : 1.5f);
    switch (i) {
      case 0:
        snd.music = !snd.music;
        break;
      case 1:
        shake = !shake;
        break;
      case 2:
        invert = !invert;
        break;
      case 3:
        gain = (gain + d + 5) % 5;
        break;
      case 4: {
        float &h = title ? startHour : gEnv.hour;
        h = H[(dayPart(h) + d + 7) % 7];
      } break;
      case 5:
        sky = (sky + d + 4) % 4;
        break;
    }
  }
  static const int OPT_N = 6;
  std::string optValue(int i) const {
    static const char *D[] = {"DAWN", "MORNING", "NOON", "AFTERNOON", "GOLDEN HOUR", "NIGHT", "MIDNIGHT"}, *S[] = {"AS IT COMES", "CLEAR", "RAIN", "FOG"},
                      *G[] = {"SLOW", "EASY", "NORMAL", "QUICK", "FAST"};
    if (gGuest && i > 3) return "UP TO THE HOST";
    return i == 0   ? snd.music ? "ON" : "OFF"
           : i == 1 ? shake ? "ON" : "OFF"
           : i == 2 ? invert ? "ON" : "OFF"
           : i == 3 ? G[gain]
           : i == 4 ? D[dayPart(title ? startHour : gEnv.hour)]
                    : S[sky];
  }

  // ---- handling. Returns what the game should do ----
  enum Act { NOTHING, RESUME, JOIN, BUILD };
  struct Spot {
    float x, y, w, h;
    int id;
  };
  std::vector<Spot> spots;  // spots: what the mouse can hit, as drawn last
  std::vector<std::pair<const char *, int>> items() const {
    auto o = everyItem();
#ifdef __ANDROID__  // not for playing with others: the app does not ask for the network. Nor for levels: the editor has no keys for fingers
    o.erase(std::remove_if(o.begin(), o.end(), [](const auto &q) { return q.second == 9 || q.second == 11; }), o.end());
#endif
    return o;
  }
  std::vector<std::pair<const char *, int>> everyItem() const {
    const char *const TO = here() == NEW_YORK ? "FLY TO MELBOURNE" : "FLY TO NEW YORK";
    if (!title)
      return {{"RESUME", 0},   {"MAP", 1},   {"MULTIPLAYER", 9}, {"LEVELS", 11},
              {"CONTROLS", 2}, {"STATS", 3}, {"OPTIONS", 4},
              {gGuest       ? asked ? "SAVE AND LEAVE?" : "LEAVE"
               : !asked     ? "QUIT"
               : saves.lost ? "QUIT AND LOSE IT?"
                            : "SAVE AND QUIT?",
               gGuest ? 10 : 5}};
    if (saves.held.begun())
      return {{"CONTINUE", 6}, {asked ? "START OVER?" : "NEW GAME", 7}, {"MULTIPLAYER", 9}, {"LEVELS", 11}, {"CONTROLS", 2}, {"OPTIONS", 4}, {TO, 8}, {"QUIT", 5}};
    return {{"PLAY", 0}, {"MULTIPLAYER", 9}, {"LEVELS", 11}, {"CONTROLS", 2}, {"OPTIONS", 4}, {TO, 8}, {"QUIT", 5}};
  }
  // The small print under an entry of the column.
  std::string note(int id) const {
    if (page != HOME) return "";
    if (id == 6) return Saves::line(saves.held);
    if (!asked) return "";
    if (id == 7) return "The new game takes the place of the saved one.";
    if (id == 10) return "What you have earned here is yours to keep.";
    if (id == 5 && !title)
      return host.on && playing() > 1 ? "The others have to go home when you quit."
             : built()          ? "What you did while building is not kept. The level is."
             : saves.lost          ? "The save file cannot be written on this " HERE "."
             : missions.jobOf(*gSeat) ? "The job you are on starts over next time."
                                 : "Next time you start at home, with all you have.";
    return "";
  }
  // ---- the page for playing with others ----
  enum { R_NAME, R_OPEN, R_SHUT, R_GAME, R_ADDR, R_MAY, R_KEEP };
  struct Row_ {
    int kind, i;
    std::string label, value;
  };
  std::vector<Row_> rows() const {
    static const char *const MAY[MAY_N] = {"ONLY PLAY", "BUILD TOO", "BUILD, KEEP A COPY"};
    if (gGuest) {
      if (gLevel.on && building.may == MAY_KEEP) return {{R_KEEP, 0, "Keep a copy of this level", "KEEP"}};
      return {};
    }
    if (host.on) {
      std::vector<Row_> r = {{R_SHUT, 0, "Close this city to others", "CLOSE"}};
      if (gLevel.on) r.push_back({R_MAY, 0, "In this level the others may", MAY[building.may]});
      return r;
    }
    std::vector<Row_> r = {{R_NAME, 0, "Your name", name}, {R_OPEN, 0, fmt("Open your %s to others", cityDef().name), "HOST"}};
    if (!title) return r;
    for (int i = 0; i < (int)finder.found.size(); i++) {
      const FoundS &f = finder.found[(size_t)i].f;
      const bool full = f.players >= f.most, old = f.version != NET_VERSION;
      const char *const city = cityName(f.city);
      r.push_back({R_GAME, i, f.name + fmt("'s %s,  %d of %d players", f.level.empty() ? city : f.level.c_str(), f.players, f.most), old ? "OTHER VERSION" : full ? "FULL" : "JOIN"});
    }
    r.push_back({R_ADDR, 0, "Or join by address", address});
    return r;
  }
  bool typing() const {  // letters are letters now, and steer nothing
    if (page == LEVELS) {
      const auto r = levelRows();
      return opt < (int)r.size() && r[(size_t)opt].kind <= L_FRESH;
    }
    if (page != NET || gOnline || guest.state == Guest::CALLING) return false;
    const auto r = rows();
    return opt < (int)r.size() && (r[(size_t)opt].kind == R_NAME || r[(size_t)opt].kind == R_ADDR);
  }
  void type(const std::string &s, bool erase) {
    if (!typing()) return;
    if (page == LEVELS) {
      std::string &to = levelRows()[(size_t)opt].kind == L_NAME ? gLevel.name : fresh;
      const std::string was = to;
      if (erase && !to.empty()) to.pop_back();
      for (char c : s)
        if (to.size() < 32 && (isalnum((unsigned char)c) || (c && strchr(" '-.,!&", c)))) to += (char)toupper((unsigned char)c);
      if (&to == &gLevel.name && to != was) workshop.dirty = true;
      return;
    }
    const bool who = rows()[(size_t)opt].kind == R_NAME;
    std::string &to = who ? name : address;
    if (erase && !to.empty()) to.pop_back();
    for (char c : s)
      if (who ? c >= 32 && c < 127 && to.size() < 14 : ((c >= '0' && c <= '9') || c == '.' || c == ':') && to.size() < 21) to += c;
  }
  // ---- the page for levels ----
  enum { L_NAME, L_FRESH, L_NEW, L_NEWMAP, L_COPY, L_MAP, L_BUILD, L_LEAVE, L_FILE };
  static bool built() { return gLevel.on && saves.off; }  // he has built here, so nothing is kept until the game starts again
  std::vector<Row_> levelRows() const {
    if (gOnline) return {};
    std::vector<Row_> r;
    if (gLevel.on) r = {{L_NAME, 0, "The name of this level", gLevel.name}, {L_BUILD, 0, "Build here (Y or 0 in the street)", "BUILD"}, {L_LEAVE, 0, "Back to the city as it was", "LEAVE"}};
    r.push_back({L_FRESH, 0, "The name of a new one", fresh});
    r.push_back({L_NEW, 0, fmt("Begin it in %s", CITIES[here()].name), "BEGIN"});
    r.push_back({L_NEWMAP, 0, "Begin it on a new, empty map", "NEW MAP"});
    r.push_back({L_COPY, MELBOURNE, "Begin it on a copy of Melbourne", "COPY"});
    if (gCity == OWN_MAP) r.push_back({L_COPY, OWN_MAP, fmt("Begin it on a copy of %s", cityDef().name), "COPY"});
    for (int i = 0; i < (int)maps.size(); i++) r.push_back({L_MAP, i, "Begin it on " + maps[(size_t)i].name, "BEGIN"});
    for (int i = 0; i < (int)levels.size(); i++) {
      const LevelFiles::Entry &e = levels[(size_t)i];
      const bool here = gLevel.on && e.path == levelFiles.path;
      r.push_back({L_FILE, i, e.name + (e.why.empty() ? fmt(",  %s,  %d things", e.where.c_str(), e.size) : ""),
                   !e.why.empty() ? "DAMAGED" : here && !built() ? "YOU ARE HERE" : "PLAY"});
    }
    return r;
  }
  void levelName() {  // when he has finished typing
    gLevel.name = Level::plain(gLevel.name);
    if (gLevel.name.empty()) gLevel.name = "NEW LEVEL";
    if (gLevel.on && workshop.dirty && !levelFiles.save()) notice = "The level cannot be written to the disk.";
  }
  // An empty level on the map with that id, or in a city if there is none. fresh_: the map was made for it, and goes if the level cannot be written.
  void begin(City city, uint64_t map, bool fresh_ = false) {
    const std::string f = LevelFiles::create(fresh, city, map);
    if (!f.empty()) {
      if (gLevel.on) levelName();
      return open(f, true);
    }
    notice = "The level cannot be written to the disk.";
    if (fresh_) disk::drop(MapFiles::folder() + "/" + MapFiles::name(map));
  }
  Act levelSteer(int dy, bool ok, bool esc, bool mv, bool ck, int at) {
    const auto r = levelRows();
    const int n = (int)r.size();
    if (esc || (ck && at == 99)) {
      if (gLevel.on) levelName();
      go(HOME);
      tick_(1.3f);
      return NOTHING;
    }
    if (!n) return NOTHING;
    opt = std::min(opt, n - 1);
    if (dy) {
      opt = (opt + dy + n) % n;
      tick_();
    }
    if (at >= 300 && at < 300 + n && (mv || ck)) opt = at - 300;
    if (ck) ok = at >= 300 && at < 300 + n && r[(size_t)opt].kind > L_FRESH;  // a click into a field is for typing
    if (!ok) return NOTHING;
    snd.play(SX_TAPE, .35f, 0, 1.5f);
    notice.clear();
    const Row_ &q = r[(size_t)opt];
    switch (q.kind) {
      case L_NAME:
        levelName();
        break;
      case L_FRESH:
        opt++;
        break;
      case L_NEW:
        begin(here(), 0);
        break;
      case L_NEWMAP:
        if (const uint64_t id = MapFiles::create(fresh))
          begin(OWN_MAP, id, true);
        else
          notice = "The map cannot be written to the disk.";
        break;
      case L_COPY: {
        std::string why;
        if (const uint64_t id = MapFiles::copy(q.i, cellMap().id, fresh, why))
          begin(OWN_MAP, id, true);
        else
          notice = "There is no copy: " + why + ".";
      } break;
      case L_MAP:
        begin(OWN_MAP, maps[(size_t)q.i].id);
        break;
      case L_BUILD:
        levelName();
        if (title) {
          open(levelFiles.path, true);
          break;
        }
        return BUILD;
      case L_LEAVE:
        levelName();
        again(here(), "", "");
        break;
      case L_FILE: {
        const LevelFiles::Entry &e = levels[(size_t)q.i];
        if (!e.why.empty())
          notice = "It cannot be opened: " + e.why + ".";
        else if (!gLevel.on || e.path != levelFiles.path || built()) {
          if (gLevel.on) levelName();
          open(e.path, false);
        }
      }
    }
    return NOTHING;
  }
  int levelsShown() const { return title ? 6 : 8; }  // so many rows fit; the others come when he goes there
  void levelPage(float x, float y, float w) {
    const auto r = levelRows();
    ink.text(FN_STEN, 25, x + 28, y + 32, C(Ink::CAB), "CITIES OF YOUR OWN");
    ink.checkRow(x + 22, y + 56, w - 44, 3.6f, .85f);
    const float vw = 260, vx = x + w - vw - 30;
    const int n = (int)r.size(), shown = levelsShown(), first = std::max(0, std::min(opt - shown / 2, n - shown));
    if (n > shown) ink.text(FN_CAPS, 15, x + 44 + ink.width(FN_STEN, 25, "CITIES OF YOUR OWN"), y + 33, C(Ink::PAPER, .8f), fmt("%d / %d", opt + 1, n));
    float yy = y + 92;
    for (int i = first; i < n && i < first + shown; i++, yy += 42) {
      const Row_ &q = r[(size_t)i];
      const bool on = i == opt, field = q.kind <= L_FRESH;
      if (on) ink.box(x + 18, yy - 19, w - 36, 38, 8, C(0x34313b));
      ink.fit(FN_BODY, 20, x + 30, yy, C(Ink::PAPER), q.label, vx - x - 44);
      ink.box(vx, yy - 14, vw, 28, 6, C(on && !field ? Ink::CAB : field ? 0xf4efe2 : 0x24222a));
      ink.fit(FN_CAPS, 16, vx + vw * .5f, yy + .5f, C((on || field) ? Ink::NIGHT : Ink::PAPER), q.value + (on && field && fmodf(t, 1) < .55f ? "|" : ""), vw - 16, 0);
      spots.push_back({x + 18, yy - 21, w - 36, 42, 300 + i});
    }
    const std::string say = !notice.empty() ? notice
                            : gOnline       ? "To load another level, close the city to others first."
                                            : "Every level has a saved game of its own. The game starts again to load one.";
    ink.fit(FN_BODY, 17, x + 30, yy + 4, C(notice.empty() ? Ink::PAPER : Ink::CAB), say, w - 60);
  }
  void netFile(bool write) {
    if (saves.dir.empty()) return;
    if (write) {
      Saves::write(saves.dir, "multiplayer.txt", name + "\n" + address + "\n");
      return;
    }
    if (netRead) return;
    netRead = true;
    if (FILE *f = disk::read(saves.dir + "/multiplayer.txt")) {
      char b[128] = {};
      const std::string s(b, fread(b, 1, sizeof b - 1, f));
      fclose(f);
      const size_t e = s.find('\n');
      name = plainName(s.substr(0, e));
      if (e != std::string::npos)
        for (char c : s.substr(e + 1, 21))
          if ((c >= '0' && c <= '9') || c == '.' || c == ':') address += c;
    }
  }
  Act join(const Addr &a) {
    dest = a;
    notice.clear();
    name = plainName(name);
    netFile(true);
    if (gLevel.on) {  // he leaves the level behind: his things in the normal game are another matter
      again(here(), a.text() + fmt(":%d", a.port()), "");
      return NOTHING;
    }
    return JOIN;
  }
  Act netSteer(int dy, bool ok, bool esc, bool mv, bool ck, int at) {
    if (title && !gOnline) finder.step();
    const auto r = rows();
    const int n = (int)r.size();
    if (esc || (ck && at == 99)) {
      if (guest.state == Guest::CALLING) {
        guest.end("");
        return NOTHING;
      }
      name = plainName(name);
      netFile(true);
      finder.shut();
      go(HOME);
      tick_(1.3f);
      return NOTHING;
    }
    if (!n || guest.state == Guest::CALLING) return NOTHING;
    opt = std::min(opt, n - 1);
    if (dy) {
      opt = (opt + dy + n) % n;
      tick_();
    }
    if (mv && at >= 300 && at < 300 + n) opt = at - 300;
    if (ck && at >= 300 && at < 300 + n) {
      opt = at - 300;
      ok = r[(size_t)opt].kind != R_NAME && r[(size_t)opt].kind != R_ADDR;  // a click into a field is for typing
    }
    if (!ok) return NOTHING;
    snd.play(SX_TAPE, .35f, 0, 1.5f);
    switch (r[(size_t)opt].kind) {
      case R_NAME:
        name = plainName(name);
        netFile(true);
        opt++;
        break;
      case R_OPEN:
        name = plainName(name);
        netFile(true);
        if (!host.open(name)) {
          notice = Host::tooLarge() ? "This map is too large to be sent to others." : "The network cannot be used. Is another GRIDLOCK '02 open on this " HERE "?";
          break;
        }
        notice.clear();
        finder.shut();
        if (title && saves.held.begun()) saves.resume();
        gSeat->dash.say("OPEN TO OTHERS", "Join at " + where(), 0x7dff9a, 6);
        return RESUME;
      case R_SHUT:
        host.shut();
        break;
      case R_MAY:
        building.may = (building.may + 1) % MAY_N;
        break;
      case R_KEEP: {
        Level mine = gLevel;
        if (gCity == OWN_MAP) mine.map = MapFiles::another(cellMap());  // with the map as it is now
        const std::string f = gCity == OWN_MAP && !mine.map ? "" : LevelFiles::fresh(mine);
        notice = f.empty() ? "The copy cannot be written." : "You have a copy now. LEVELS in the menu shows it when you are at home.";
        break;
      }
      case R_GAME: {
        const Finder::Game_ g = finder.found[(size_t)r[(size_t)opt].i];
        if (g.f.version != NET_VERSION) {
          notice = "Both players need the same version of the game.";
          break;
        }
        if (g.f.city != (int)gCity && g.f.city != OWN_MAP) {  // a map comes from the host when he is called
          name = plainName(name);
          netFile(true);
          again(g.f.city, g.at.text() + fmt(":%d", g.at.port()), "");
          break;
        }
        return join(g.at);
      }
      case R_ADDR: {
        Addr a;
        if (Addr::parse(address, NET_PORT, a)) return join(a);
        notice = "An address looks like 192.168.1.20. The host finds theirs on this page.";
      }
    }
    return NOTHING;
  }
  static std::string where() {
    const auto l = myAddrs();
    std::string s;
    for (size_t i = 0; i < l.size() && i < 3; i++) s += (i ? "  or  " : "") + l[i].text();
    return s.empty() ? "no address: this " HERE " is not in a network" : s;
  }
  void net(float x, float y, float w) {
    const auto r = rows();
    ink.text(FN_STEN, 25, x + 28, y + 32, C(Ink::CAB), gGuest ? "IN SOMEBODY ELSE'S CITY" : host.on ? "YOUR CITY IS OPEN" : "ONE CITY FOR ALL OF YOU");
    ink.checkRow(x + 22, y + 56, w - 44, 3.6f, .85f);
    const float vw = 236, vx = x + w - vw - 30;
    float yy = y + 98;
    for (int i = 0; i < (int)r.size(); i++, yy += 48) {
      const bool on = i == opt, field = r[(size_t)i].kind == R_NAME || r[(size_t)i].kind == R_ADDR;
      if (on) ink.box(x + 18, yy - 21, w - 36, 42, 8, C(0x34313b));
      ink.fit(FN_BODY, 21, x + 30, yy, C(Ink::PAPER), r[(size_t)i].label, vx - x - 44);
      ink.box(vx, yy - 15, vw, 30, 6, C(on && !field ? Ink::CAB : field ? 0xf4efe2 : 0x24222a));
      const std::string v = r[(size_t)i].value + (on && field && fmodf(t, 1) < .55f ? "|" : "");
      ink.fit(FN_CAPS, 17, vx + vw * .5f, yy + .5f, C((on || field) ? Ink::NIGHT : Ink::PAPER), v, vw - 16, 0);
      spots.push_back({x + 18, yy - 23, w - 36, 46, 300 + i});
    }
    std::string say = guest.state == Guest::CALLING ? "Calling " + guest.addr.text() + " ..." : !notice.empty() ? notice : "";
    if (say.empty())
      say = gGuest     ? "The host decides about time and weather. What you earn is saved on this " HERE "."
            : host.on  ? "Others join at  " + where()
            : !title   ? "Up to eight can play, all in the same home network."
            : r.size() == 3 ? "Looking for open cities in your home network ..."
                       : "Anybody in your home network can join an open city.";
    ink.fit(FN_BODY, 17, x + 30, yy + 2, C(notice.empty() || guest.state == Guest::CALLING ? Ink::PAPER : Ink::CAB), say, w - 60);
    yy += 40;
    if (!gOnline) return;
    int k = 0;
    for (int i = 0; i < SEATS; i++) {
      const bool here = gGuest ? !gMen.name[i].empty() : !i || gSeats[i].here;
      if (!here) continue;
      const float px = x + 30 + (k % 2) * (w - 60) * .5f, py = yy + (k / 2) * 34;
      ink.box(px, py - 9, 18, 18, 9, C(MAN_COL[i]));
      const std::string who = (gGuest ? gMen.name[i] : gSeats[i].name) + (i == gMen.me ? "  (you)" : i == 0 ? "  (host)" : "");
      ink.fit(FN_CAPS, 18, px + 30, py, C(Ink::PAPER), who, (w - 60) * .5f - 40);
      k++;
    }
  }
  void go(Page p) {
    if (p == NET) {
      netFile(false);
      notice.clear();
    }
    if (p == LEVELS) {
      notice.clear();
      levels = LevelFiles::all();
      maps = MapFiles::all();
    }
    page = p;
    pageT = 0;
    opt = 0;
    asked = false;
    if (p == KEYS) tab = title ? GU_FOOT : hud.guide(gSeat->hero.mode, gSeat->hero.veh) % GU_N;
  }
  void openPause() {
    title = false;
    direct = false;
    sel = 0;
    go(HOME);
    hud.help = false;
  }
  void openMap(bool fromGame) {
    hud.book[Hud::L_MAP].done = true;
    title = false;
    direct = fromGame;
    go(CHART);
    chart.open(gSeat->hero.p);
    mouse = {-1, -1};
  }
  int over() const {
    for (auto &s : spots)
      if (mouse.x >= s.x && mouse.x < s.x + s.w && mouse.y >= s.y && mouse.y < s.y + s.h) return s.id;
    return -1;
  }
  Act steer(Input &in, float dt) {
    pageT += dt;
    const bool mv = moved, ck = click;
    const float wh = wheel;
    moved = click = false;
    wheel = 0;
    bool ok = in.hit[K_OK] || (in.hit[K_OLLIE] && page != CHART) || in.hit[K_ACT] * (page != CHART),
         esc = in.hit[K_PAUSE] || (page != HOME && page != CHART && in.hit[K_HELP]);
    int dy = in.hit[K_DOWN] - in.hit[K_UP], dx = in.hit[K_RIGHT] - in.hit[K_LEFT];
    Act act = NOTHING;
    int at = over();
    if (page == NET) {
      if (in.hit[K_OK] || !typing()) return netSteer(dy, ok, in.hit[K_PAUSE], mv, ck, at);
      return netSteer(dy, false, in.hit[K_PAUSE], mv, ck, at);
    }
    if (page == LEVELS) return levelSteer(dy, in.hit[K_OK] || (!typing() && ok), in.hit[K_PAUSE] || (!typing() && esc), mv, ck, at);
    if (in.hit[K_MUSIC]) option(0, 1);
    if (page == CHART) {
      if (esc || in.hit[K_METHOD] || in.hit[K_HELP]) {
        tick_(1.3f);
        if (direct) return RESUME;
        go(HOME);
        return NOTHING;
      }
      if (in.hit[K_RESET]) {
        chart.look = {gSeat->hero.p.x, gSeat->hero.p.z};
        chart.cur = {ink.W * .5f, ink.H * .5f};
      }
      vec2 m{(float)(in.down[K_RIGHT] - in.down[K_LEFT]), (float)(in.down[K_DOWN] - in.down[K_UP])};
      int s = chart.steer(dt, m, (float)(in.down[K_ACT] - in.down[K_Q]), wh, mouse, mv, press, ck, in.hit[K_OK] || in.hit[K_OLLIE]);
      if (s) snd.play(SX_CLICK, .5f, 0, s == 1 ? 1.2f : .8f);
      return NOTHING;
    }
    if (page == HOME) {
      auto it = items();
      int n = (int)it.size();
      if (dy) {
        sel = (sel + dy + n) % n;
        asked = false;
        tick_();
      }
      if (mv && at >= 0 && at < n && at != sel) {
        sel = at;
        asked = false;
        tick_();
      }
      sel = std::min(sel, n - 1);
      if (ck && at >= 0 && at < n) {
        asked = asked && at == sel;
        sel = at;
        ok = true;
      }
      if (esc && !title) return RESUME;
      if (esc) asked = false;
      if (ok) {
        in.down[K_OLLIE] = false;
        snd.play(SX_TAPE, .35f, 0, 1.5f);
        switch (it[sel].second) {
          case 0:
            act = RESUME;
            break;
          case 1:
            openMap(false);
            break;
          case 2:
            go(KEYS);
            break;
          case 3:
            go(STATS);
            break;
          case 4:
            go(OPTIONS);
            break;
          case 6:
            saves.resume();
            act = RESUME;
            break;
          case 7:
            if (asked) {
              saves.anew();
              act = RESUME;
            }
            asked = true;
            break;
          case 9:
            go(NET);
            if (!gOnline) opt = 1;
            break;
          case 11:
            go(LEVELS);
            if (gLevel.on) opt = 1;
            break;
          case 10:
            if (asked) again(here(), "", "");
            asked = true;
            break;
          case 8:
            quit = travel = true;
            break;
          default:
            quit = title || asked;
            asked = true;
        }
      }
      return act;
    }
    if (page == KEYS) {
      if (dx) {
        tab = (tab + dx + GU_N) % GU_N;
        tick_();
      }
      if (ck && at >= 100 && at < 100 + GU_N) {
        tab = at - 100;
        tick_();
      }
    }
    if (page == OPTIONS) {
      if (dy) {
        opt = (opt + dy + OPT_N) % OPT_N;
        tick_();
      }
      if (mv && at >= 200 && at < 200 + OPT_N) opt = at - 200;
      if (dx)
        option(opt, dx);
      else if (ok)
        option(opt, 1);
      else if (ck && at >= 200 && at < 200 + OPT_N) {
        opt = at - 200;
        option(opt, mouse.x < valueX ? -1 : 1);
      }
    }
    if (esc || (ck && at == 99) || (page != OPTIONS && ok)) {
      go(HOME);
      tick_(1.3f);
    }
    return NOTHING;
  }
  float valueX = 0;

  // ---- how it looks ----
  static vec4 C(unsigned h, float a = 1) { return Ink::C(h, a); }
  static void foot(const std::vector<KeyRow> &r) {
    if (ink.glass) return;  // fingers need no list of keys
    float x = 60, y = ink.H - 36;
    for (auto &e : r) {
      x += ink.keys(x, y, e.k, 13) + 8;
      ink.text(FN_BODY, 16, x, y, C(Ink::PAPER), e.d, -1, Hud::ol(1.6f));
      x += ink.width(FN_BODY, 16, e.d) + 22;
    }
  }
  void logo(float x, float y, float z, float in) {  // the name of the game
    Ink::Turn r(ink, x, y, -.045f);
    const float w = ink.width(FN_STEN, z, "GRIDLOCK"), a = sat(in * 2);
    ink.spray(x + w + z * .72f, y - z * .02f, z * 1.30f, C(Ink::STOP, a), .35f);
    ink.spray(x + w + z * 1.5f, y + z * .34f, z * .62f, C(Ink::STOP, .9f * a), .8f);
    ink.brush(x - z * .28f, y - z * .60f, w + z * .62f, z * 1.16f, C(Ink::NIGHT, .88f * a), .58f, .99f * smooth(0, .45f, in));
    Ink::Fx f;
    f.ol = z * .052f;
    f.oc = C(Ink::NIGHT);
    f.drop = z * .055f;
    f.wear = z * .011f;
    f.low = C(0xf08c12);
    ink.text(FN_STEN, z, x, y, C(0xffd23e, smooth(.12f, .5f, in)), "GRIDLOCK", -1, f);
    {
      Ink::Turn q(ink, x + w, y, -.09f, lerp(1.5f, 1, smooth(.4f, .7f, in)));
      Ink::Fx g;
      g.ol = z * .055f;
      g.oc = C(Ink::NIGHT);
      g.drop = z * .05f;
      ink.text(FN_MARK, z * .90f, x + w * 1.03f, y + z * .10f, C(0xffffff, smooth(.4f, .6f, in)), "'02", -1, g);
    }
    float cw = (w + z * .1f) * smooth(.3f, .9f, in);
    ink.checkRow(x - 2, y + z * .60f, std::max(2.f, cw), z * .058f, a);
  }
  void column(float x, float y, float a) {
    Ink::Dim d(ink, a);
    auto it = items();
    float yy = y;
    for (int i = 0; i < (int)it.size(); i++) {
      const std::string small = note(it[i].second);
      bool on = i == sel && page == HOME, here = i == sel && page != HOME;
      float w = ink.width(FN_STEN, 36, it[i].first), in = smooth(.03f * i, .18f + .03f * i, title ? t - .7f : pageT + (page == HOME ? 0 : 9)),
            xx = x - 36 * (1 - in);
      Ink::Dim q(ink, in);
      if (on) {
        ink.brush(xx - 88, yy - 28, w + 186, 56, C(Ink::CAB), .13f + i * .17f, .98f);
        ink.text(FN_STEN, 38, xx, yy, C(Ink::NIGHT), it[i].first);
      } else
        ink.text(FN_STEN, 36, xx, yy, C(here ? Ink::CAB : Ink::PAPER, page == HOME || here ? 1 : .55f), it[i].first, -1, Hud::ol(2.6f, Ink::NIGHT, 2));
      if (page == HOME) spots.push_back({x - 26, yy - 25 - (ink.glass ? 5 : 0), 320, ink.glass ? 60.f : 50.f, i});
      if (!small.empty()) {
        ink.fit(FN_BODY, 17, xx, yy + 38, C(Ink::PAPER, .92f), small, ink.W - x - 20, -1, Hud::ol(2));
        yy += 26;
      }
      yy += ink.glass ? (title && it.size() > 6 ? 52 : 60) : title ? (it.size() > 6 ? 40 : 46) : 50;
    }
  }
  void header(const char *s, float x, float y) {
    Ink::Turn r(ink, x, y, -.03f);
    float w = ink.width(FN_STEN, 58, s);
    ink.brush(x - 96, y - 43, w + 226, 86, C(Ink::CAB), .37f, .98f * smooth(0, .16f, pageT + .06f));
    ink.text(FN_STEN, 58, x, y, C(Ink::NIGHT), s);
  }
  void draw(const Snap &s, float dt) {
    const float W_ = ink.W, H = ink.H;
    spots.clear();
    if (page == CHART) {
      chart.big(s, dt);
      return;
    }
    if (title) {
      float a = smooth(0, .8f, t);
      ink.side(0, 0, W_ * .62f, H, C(Ink::NIGHT, .66f * a), C(Ink::NIGHT, 0));
      ink.grad(0, H - 150, W_, 150, C(Ink::NIGHT, 0), C(Ink::NIGHT, .7f * a));
    } else {
      ink.box(0, 0, W_, H, 0, C(Ink::NIGHT, .40f));
      ink.side(0, 0, W_ * .75f, H, C(Ink::NIGHT, .72f), C(Ink::NIGHT, 0));
    }
    const float bx = 392, bw = std::min(W_ - bx - 44, 900.f), by = title ? 262 : 160,
                bh = std::min(H - by - 74, page == OPTIONS ? 98 + OPT_N * 48 - 14.f
                                           : page == STATS ? 404.f
                                           : page == LEVELS ? 92 + std::min(levelsShown(), (int)levelRows().size()) * 42 + 30.f
                                           : page == NET ? 98 + rows().size() * 48 + 40 + (gOnline ? (playing() + 1) / 2 * 34 + (gGuest ? 34 : 0) : 0) + 4.f
                                                           : 999.f);
    if (title) {
      float z = std::min(142.f, W_ * .105f);
      if (page == HOME) {
        logo(66, 152, z, t * .8f);
        Hud::Fx f = Hud::ol(2);
        f.track = .06f;
        if (!notice.empty())
          ink.text(FN_BODY, 21, 70, 152 + z * .60f + 42, C(Ink::CAB), notice, -1, Hud::ol(2));
        else
          ink.text(FN_CAPS, 19, 70, 152 + z * .60f + 42, C(Ink::PAPER, smooth(.9f, 1.3f, t)),
                   cityDef().slogan, -1, f);
      } else
        logo(66, 104, z * .72f, 9);
      column(74, page == HOME ? 336 : 300, 1);
    } else {
      header(page == HOME ? "PAUSED" : page == KEYS ? "CONTROLS" : page == STATS ? "STATS" : page == NET ? "MULTIPLAYER" : page == LEVELS ? "LEVELS" : "OPTIONS", 66, 88);
      column(74, 200, 1);
    }
    if (page == HOME) {
      foot({{"W S", "Choose"}, {"ENTER", "Select"}, title ? KeyRow{"MOUSE", "Works too"} : KeyRow{"ESC", "Back to the street"}});
      if (W_ < 660) return;
      if (!title)
        summary(W_ - 340, 200, 296);
      else {
        Hud::Fx f = Hud::ol(2, 0x101010, 1);
        ink.text(FN_TAPE, 19, W_ - 44, H - 36, C(0xf4f4ee, .8f * smooth(1, 1.5f, t)), "OCT 12 2002", 1, f);
      }
      return;
    }
    Ink::Dim in(ink, smooth(0, .12f, pageT));
    ink.plate(bx, by, bw, bh, .88f, 12);
    if (page == KEYS) keys(bx, by, bw, bh);
    if (page == OPTIONS) options(bx, by, bw);
    if (page == STATS) stats(bx, by, bw);
    if (page == NET) net(bx, by, bw);
    if (page == LEVELS) levelPage(bx, by, bw);
    const float ex = bx + bw - 96;
    ink.text(FN_BODY, 15, ex + 40, by + 24, C(Ink::PAPER, .8f), "Back");
    ink.key(ex, by + 24, "ESC", 11.5f);
    spots.push_back({ex - 8, by + 6, 84, 36, 99});
    if (page == KEYS)
      foot({{"A D", "Other vehicles"}, {"ESC", "Back"}});
    else if (page == NET || page == LEVELS)
      foot({{"^ v", "Choose"}, {"ENTER", "Select"}, {"ESC", "Back"}});
    else if (page == OPTIONS)
      foot({{"W S", "Choose"}, {"A D", "Change"}, {"ESC", "Back"}});
    else
      foot({{"ESC", "Back"}});
  }
  void keys(float x, float y, float w, float h) {
    const KeySheet &k = keySheet(tab);
    float q = x + 22;
    for (int i = 0; i < GU_N; i++) {
      bool on = i == tab;
      ink.box(q, y + 12, 46, 40, 8, C(on ? Ink::CAB : 0x34313b));
      ink.icon(keySheet(i).icon, q + 23, y + 32, 27, C(on ? Ink::NIGHT : Ink::PAPER));
      spots.push_back({q, y + 10, 50, 44, 100 + i});
      q += 52;
    }
    ink.fit(FN_STEN, 25, q + 14, y + 33, C(Ink::PAPER), k.name, x + w - 100 - q);
    ink.checkRow(x + 22, y + 62, w - 44, 3.6f, .85f);
    float z = ink.glass ? 23.f : 16.5f;  // a phone is held closer, but it is small
    while (z > 11 && Hud::list(tab, 0, 0, w - 50, h - 92, z, false) > h - 92) z -= .5f;
    Hud::list(tab, x + 26, y + 84, w - 50, h - 92, z);
  }
  void options(float x, float y, float w) {
    static const char *N[OPT_N] = {"Music", "Camera shake", "Invert look", "Mouse speed", "Time of day", "Weather"};
    static const int I[OPT_N] = {IC_RADIO, IC_TAPE, IC_CHEV, IC_ARROW, IC_SUN, IC_RAIN};
    ink.text(FN_STEN, 25, x + 28, y + 32, C(Ink::CAB), "HOW YOU LIKE IT");
    ink.checkRow(x + 22, y + 56, w - 44, 3.6f, .85f);
    const float vw = 236, vx = x + w - vw - 30;
    valueX = vx + vw * .5f;
    for (int i = 0; i < OPT_N; i++) {
      float yy = y + 98 + i * 48;
      bool on = i == opt;
      if (on) ink.box(x + 18, yy - 21, w - 36, 42, 8, C(0x34313b));
      ink.icon(I[i], x + 46, yy, 23, C(on ? Ink::CAB : Ink::PAPER));
      ink.text(FN_BODY, 21, x + 74, yy, C(Ink::PAPER), N[i]);
      ink.box(vx, yy - 15, vw, 30, 6, C(on ? Ink::CAB : 0x24222a));
      ink.text(FN_CAPS, 17, vx + vw * .5f, yy + .5f, C(on ? Ink::NIGHT : Ink::PAPER), optValue(i), 0);
      for (float s : {-1.f, 1.f}) ink.icon(IC_CHEV, vx + vw * .5f + s * (vw * .5f - 15), yy, 12, C(on ? Ink::NIGHT : Ink::DUST), Ink::Fx(), s * PI / 2);
      spots.push_back({x + 18, yy - 23, w - 36, 46, 200 + i});
    }
  }
  static std::string miles(double m) { return m * 6.2137e-4 < 10 ? fmt("%.2f mi", m * 6.2137e-4) : fmt("%.1f mi", m * 6.2137e-4); }
  std::vector<std::pair<const char *, std::string>> figures() const {
    const Tally &q = tally;
    int sec = (int)q.secs;
    return {{"Time on the street", sec >= 3600 ? fmt("%d:%02d:%02d", sec / 3600, sec / 60 % 60, sec % 60) : fmt("%d:%02d", sec / 60, sec % 60)},
            {"Cash", "$" + commas(gSeat->hero.cash)},
            {"Money made", "$" + commas(q.earned)},
            {"Best combo", commas(gSeat->sk8->best)},
            {"Biggest jump", fmt("%.1f s", q.air)},
            {"Top speed", fmt("%.0f mph", q.top)},
            {"Rides taken", fmt("%d", q.stolen)},
            {"Crashes", fmt("%d", q.crashes)},
            {"Wrecks", fmt("%d", q.wrecks)},
            {"Busted", fmt("%d", q.busts)},
            {"Wiped out", fmt("%d", q.wipes)},
            {"Trick score", commas(gSeat->sk8->score)}};
  }
  void summary(float x, float y, float w) {
    auto f = figures();
    const int pick[] = {0, 1, 3, 4, 6, 7};
    float h = 58 + 6 * 29.f;
    ink.plate(x, y - 28, w, h, .80f, 10);
    ink.text(FN_STEN, 20, x + 18, y - 6, C(Ink::CAB), "SO FAR");
    ink.checkRow(x + 16, y + 10, w - 32, 3, .8f);
    for (int i = 0; i < 6; i++) {
      float yy = y + 34 + i * 29;
      ink.text(FN_BODY, 17, x + 18, yy, C(Ink::PAPER), f[pick[i]].first);
      ink.text(FN_STEN, 20, x + w - 18, yy, C(0xffffff), f[pick[i]].second, 1);
    }
    if (!gSeat->dash.task.empty()) {
      auto l = ink.wrap(FN_BODY, 18, gSeat->dash.task, w - 60);
      float yy = y - 28 + h + 12, hh = 16 + (ink.glass ? Hud::set(18, gSeat->dash.task, w - 40).size() : l.size()) * 22.f;
      ink.plate(x, yy, w, hh, .80f, 7);
      ink.stripes(x, yy, 9, hh, 0, 11, C(Ink::CAB), C(Ink::NIGHT));
      if (ink.glass) {  // with the names of the buttons
        const auto k = Hud::set(18, gSeat->dash.task, w - 40);
        for (size_t i = 0; i < k.size(); i++) Hud::lay(k[i], x + 24, yy + 19 + i * 22, 18, C(Ink::PAPER));
      } else
        for (size_t i = 0; i < l.size(); i++) ink.text(FN_BODY, 18, x + 24, yy + 19 + i * 22, C(Ink::PAPER), l[i]);
    }
  }
  void stats(float x, float y, float w) {
    auto f = figures();
    ink.text(FN_STEN, 25, x + 28, y + 32, C(Ink::CAB), "THE STORY SO FAR");
    ink.checkRow(x + 22, y + 56, w - 44, 3.6f, .85f);
    float cw = (w - 56) / 2;
    for (size_t i = 0; i < f.size(); i++) {
      float xx = x + 28 + (i % 2) * cw, yy = y + 92 + (i / 2) * 37;
      ink.fit(FN_BODY, 18, xx, yy, C(Ink::PAPER), f[i].first, cw * .56f);
      ink.text(FN_STEN, 24, xx + cw - 26, yy, C(0xffffff), f[i].second, 1);
      ink.box(xx, yy + 17, cw - 26, 1.2f, 0, C(Ink::DUST, .35f));
    }
    float yy = y + 92 + 6 * 37 + 18;
    double all = 1;
    for (double q : tally.way) all += q;
    static const char *N[4] = {"On foot", "On the board", "At the wheel", "On two wheels"};
    static const unsigned K[4] = {0x86c8ff, Ink::GO, Ink::CAB, 0xff7a4a};
    static const int I[4] = {IC_WALK, IC_BOARD, IC_CAR, IC_MOTO};
    float xx = x + 28, bw = w - 56;
    ink.box(xx, yy, bw, 12, 6, C(0x34313b));
    for (int i = 0; i < 4; i++) {
      float q = (float)(tally.way[i] / all) * bw;
      if (q > 1) ink.box(xx, yy, q, 12, 3, C(K[i]));
      xx += q;
    }
    float qw = bw / 4;
    for (int i = 0; i < 4; i++) {
      float px = x + 28 + i * qw;
      ink.icon(I[i], px + 11, yy + 40, 22, C(K[i]));
      ink.fit(FN_BODY, 15, px + 28, yy + 32, C(Ink::PAPER, .85f), N[i], qw - 34);
      ink.text(FN_STEN, 18, px + 28, yy + 50, C(0xffffff), miles(tally.way[i]));
    }
  }

  // ---- the end of the story: names, numbers and what is left, rolling past on the right while the game goes on ----
  void credits(float t) {
    struct Row {
      int kind;
      std::string a, b;
    };
    std::vector<Row> l;
    auto big = [&](const char *s) { l.push_back({0, s, ""}); };
    auto row = [&](const std::string &a, const std::string &b) { l.push_back({1, a, b}); };
    auto one = [&](const char *s) { l.push_back({2, s, ""}); };
    auto gap = [&] { l.push_back({3, "", ""}); };
    big("THE BLOCK STAYS");
    one("Four parking spaces. One half pipe.");
    one("No bulldozers.");
    gap();
    big("WITH");
    row("Dex", "as the driver");
    row("Mina", "was right");
    row("Murray", "cried nine times");
    row("Mo", "still short two guys");
    row("Lorraine", "adopted a ferry");
    row("Vic Lazlo", "is editing. Do not call");
    row("Bea, Dot & Fay", "banned from bridge");
    row("Chip", "is learning to push");
    row("Preston Lott", "is looking for a space");
    gap();
    big("THE BILL");
    auto f = figures();
    for (int i : {0, 2, 4, 5, 6, 7, 8, 9, 10, 3}) row(f[i].first, f[i].second);
    gap();
    big("STILL OUT THERE");
    auto left = [&](const char *n, int a, int b) { row(n, a >= b ? "all of them!" : fmt("%d of %d", a, b)); };
    left("Lost tapes", places.my().tapes(), finds.tapes(false));
    if (gLevel.on && finds.tapes(true)) left("Tapes of this level", places.my().tapes(true), finds.tapes(true));
    left("Stunt jumps", places.my().jumps(), (int)finds.jump.size());
    if (gLevel.on && !finds.leap.empty()) left("Jumps of this level", places.my().jumps(true), (int)finds.leap.size());
    left("Skate spots", __builtin_popcount(places.my().beaten), SPOTS.n());
    left("Street races", __builtin_popcount(missions.raced), RACE_N);
    left("Murray's Motors", missions.bought, STOCK_N);
    if (!missions.wanted.empty()) left("Adoption list", LIST_N - (int)missions.wanted.size(), LIST_N);
    gap();
    one("No quarters were harmed.");
    one("Several were spent.");
    gap();
    big("THANK YOU FOR PLAYING");
    one("The city is yours now.");
    one("Somebody has to skate it.");
    const float w = 390, x = ink.W - w - 26, y0 = 168, y1 = ink.H - 250;
    float y = y1 + 20 - t * 40, a = sat(t * .8f), end = y;
    for (auto &r : l) end += r.kind == 0 ? 46 : r.kind == 3 ? 34 : 28;
    a *= sat((end - y0) / 60);
    if (a <= 0) {
      missions.roll = -1;
      return;
    }
    ink.plate(x, y0 - 10, w, y1 - y0 + 20, .62f * a, 9);
    for (auto &r : l) {
      float h = r.kind == 0 ? 46 : r.kind == 3 ? 34 : 28, m = y + h * .5f, k = a * sat((m - y0 - 8) / 34) * sat((y1 - 8 - m) / 34);
      y += h;
      if (k <= .01f || r.kind == 3) continue;
      if (r.kind == 0)
        ink.fit(FN_STEN, 29, x + w * .5f, m, C(Ink::CAB, k), r.a, w - 40, 0);
      else if (r.kind == 2)
        ink.fit(FN_BODY, 18, x + w * .5f, m, C(Ink::PAPER, k), r.a, w - 40, 0);
      else {
        ink.text(FN_BODY, 17, x + 22, m, C(Ink::PAPER, .8f * k), r.a);
        ink.fit(FN_STEN, 18, x + w - 22, m, C(0xffffff, k), r.b, w - 60 - ink.width(FN_BODY, 17, r.a), 1);
      }
    }
  }

  // The picture that stands while the city is being put up; k: how much of it is done. The name is where the title will have it.
  void loading(float k, GLuint fb, int pw, int ph) {
    Renderer::tex(TU_NOISE, GL_TEXTURE_2D, R.noise);
    ink.begin(fb, pw, ph);
    const float z = std::min(142.f, ink.W * .105f);
    ink.box(0, 0, ink.W, ink.H, 0, C(0x14131a), C(0x2a2430));
    ink.box(0, ink.H - 86, ink.W, 86, 0, C(0x0d0c11));
    logo(66, 152, z, 1);
    Hud::Fx f;
    f.track = .06f;
    ink.text(FN_CAPS, 19, 70, ink.H - 112, C(Ink::PAPER),
             k < .55f   ? "MIXING PAINT"
             : k < .76f ? "POURING ASPHALT"
             : k < .92f ? "WAXING CARS"
                        : "WAKING EVERYBODY UP",
             -1, f);
    const int n = 24;
    const float w = (ink.W - 140) / n;
    for (int i = 0; i < n; i++) {
      const float a = sat(k * n - i);
      ink.box(70 + i * w, ink.H - 50, w * .56f, 14, 2, C(Ink::CAB, .16f + .84f * a));
    }
    ink.flush();  // the dashes of a road
  }

  // ---- everything flat, once per frame ----
  void paint(bool play, bool tape, const Snap &s, const View &v, float dt, GLuint fb, int pw, int ph) {
    ink.begin(fb, pw, ph, play || tape ? ink.tallNow(pw, ph) : 720.f);
    if (play) {
      ui.begin(pw, ph);
      drawSight(v);
      ui.flush(fb, pw, ph);
      hud.live(*gSeat->sk8, s, v, dt);
      const vec2 m = Hud::mapAt();
      const float mr = Hud::mapR();
      hud.take(m.x - mr - 8, m.y - mr - 10, 2 * mr + 16, 2 * mr + 38);
      Ink::Dim d(ink, (gSeat->hero.dead || gSeat->hero.busted ? sat(1 - gSeat->hero.deadT * 2.5f) : 1.f) * (1 - hud.sceneA));
      chart.radar(s, v, dt, m.x, m.y, mr, ink.dim);
    }
    if (play && places.dark() > 0) ink.box(0, 0, ink.W, ink.H, 0, Ink::C(0x000000, places.dark()));
    if (play && missions.roll > 5 && !missions.job.talking()) credits(missions.roll - 5);
    if (play) {
      saves.mark();
      hud.ending();
      chat.draw(dt);
    }
    if (tape) hud.tape(replay, dt);
    if (!play && !tape) draw(s, dt);
    ink.flush();
  }
};
static Front front;
// ---- between the running game and the file ------------------------------------
// take() reads everything SaveData knows out of the modules, apply() puts it back: he stands outside home, healthy and unknown to the police, and the phone is
// about to ring. What a job was in the middle of is not kept.
void Saves::keep(SaveData &d) const {
  d.music = snd.music;
  d.shake = front.shake;
  d.invert = front.invert;
  d.gain = front.gain;
  d.sky = front.sky;
  d.mute = ears.mute;
  d.view[0] = cam.mode;
  d.view[1] = mcam.mode;
}
void Saves::options() const {
  const SaveData &d = held;
  snd.music = d.music;
  front.shake = d.shake;
  front.invert = d.invert;
  front.gain = d.gain;
  front.sky = d.sky;
  ears.mute = d.mute;
  cam.mode = d.view[0];
  mcam.mode = d.view[1];
  front.startHour = d.hour;
  hud.seeded = false;
}
void Saves::anew() {
  if (front.startHour == held.hour) front.startHour = SaveData().hour;
  if (cityDef().quests) missions.seed = 1 + arc4random_uniform(999999);  // another game, other errands
  start(false);
}
std::array<long, 11> Saves::marks() const {
  long w = 0;
  for (int k : missions.wanted) w |= 1L << k;
  long rounds = 0;
  for (int q : missions.quests) rounds += q;
  return {(long)missions.done + rounds,
          missions.bought,
          (long)missions.owns.size(),
          (long)places.my().beaten,
          (long)missions.raced,
          (long)(missions.best * 100),
          w,
          (long)places.my().tape.id.size(),
          (long)places.my().jump.id.size(),
          places.my().spent,
          (long)missions.madeList.size()};
}
SaveData Saves::take() const {
  SaveData d;
  keep(d);
  const Missions &M = missions;
  const Tally &q = front.tally;
  d.jobs = M.done;
  std::copy(M.quests, M.quests + QUEST_N, d.quests);
  d.seed = M.seed;
  d.cash = gSeat->hero.cash;
  d.weapon = gSeat->hero.weapon;
  d.armor = gSeat->hero.armor;
  d.guns = 0;
  for (int i = 0; i < WP_N; i++) {
    d.guns |= (uint64_t)gSeat->hero.has[i] << i;
    d.ammo[i] = gSeat->hero.ammo[i];
  }
  d.rides = M.owns;
  d.pick = (int)M.pick;
  d.bought = M.bought;
  d.gone = M.giftGone;
  d.asked = M.pitched;
  for (int k : M.wanted) d.list |= 1ull << k;
  d.races = M.raced;
  d.spots = places.my().beaten;
  d.lap = M.best;
  d.tapes = places.my().tape.bits();
  d.jumps = places.my().jump.bits();
  for (int i : places.my().tape.id)
    if (i >= Finds::OWN) d.own.push_back(i);
  for (int i : places.my().jump.id)
    if (i >= Finds::OWN) d.leaps.push_back(i);
  d.made = M.madeList;
  d.score = gSeat->sk8->score;
  d.combo = gSeat->sk8->best;
  d.skated = gSeat->sk8->spots;
  d.hour = gGuest ? held.hour : replay.on && hour >= 0 ? hour : gEnv.hour;  // a guest keeps the time of his own city
  d.secs = q.secs;
  std::copy(q.way, q.way + 4, d.way);
  d.earned = q.earned;
  d.stolen = q.stolen;
  d.crashes = q.crashes;
  d.wrecks = q.wrecks;
  d.busts = q.busts;
  d.wipes = q.wipes;
  d.air = q.air;
  d.top = q.top;
  for (int i = 0; i < Hud::L_N; i++) {
    d.known |= (uint64_t)hud.book[i].done << i;
    d.told[i] = hud.book[i].told;
  }
  d.coach[0] = hud.hint;
  d.coach[1] = (int)hud.did;
  d.coach[2] = (int)std::min(99.f, hud.prompts);
  d.pinned = gSeat->dash.pinOn;
  d.pin[0] = gSeat->dash.pin.x;
  d.pin[1] = gSeat->dash.pin.z;
  d.mend();
  return d;
}
void Saves::apply(const SaveData &d) {
  Missions &M = missions;
  if (gSeat->hero.mode == PM_ENTER) gSeat->player->stopEnter();
  if (gSeat->hero.veh >= 0) {
    cars.v[gSeat->hero.veh].driver = DR_NONE;
    cars.v[gSeat->hero.veh].in = VehCtl();
  }
  for (Job &j : M.jobs) {
    j.clean();
    j.cur = j.save.m = -1;
    j.story = j.rerun = j.face = j.fresh = j.enter = j.shared = false;
    for (auto &a : j.act) a.on = false;
    j.race = Race();
  }
  for (auto &w : M.worker) {
    w.call.clear();
    w.failed = -1;
    w.failT = w.restT = 0;
    w.soon = -1;
  }
  M.callT = 2.5f;
  M.awake = 0;
  M.roll = -1;
  M.dawn = 24;
  for (auto &a : M.host) a.on = false;
  M.done = M.told = (uint32_t)d.jobs;
  std::copy(d.quests, d.quests + QUEST_N, M.quests);
  M.seed = (uint32_t)d.seed;
  M.madeList = M.madeTold = d.made;
  M.bought = d.bought;
  M.pitched = d.asked;
  M.raced = (uint32_t)d.races;
  M.best = d.lap;
  M.wanted.clear();
  for (auto &q : LIST)
    if (d.list >> q.kind & 1) M.wanted.push_back(q.kind);
  if (M.gift.i >= 0 && cars.v[M.gift.i].on && cars.v[M.gift.i].gen == M.gift.gen) cars.remove(M.gift.i);
  M.gift = Missions::Slot();
  M.owns = d.rides;
  M.pick = d.rides.empty() ? 0 : (size_t)d.pick;
  M.garage = d.rides.empty() ? (int)VK_SPORT : d.rides[M.pick].first;
  M.garageCol = d.rides.empty() ? 0xd8201a : d.rides[M.pick].second;
  M.giftGone = d.gone && d.rides.empty();
  {
    Visitor v;
    v.found(d.tapes, d.jumps);
    for (int i : d.own) v.tape.add(i);
    for (int i : d.leaps) v.jump.add(i);
    v.beaten = (uint32_t)d.spots;
    v.hues = places.my().hues;
    v.spent = places.my().spent;
    v.earned = places.my().earned;
    v.sprayed = places.my().sprayed;
    places.my() = v;
  }
  for (Pick &q : finds.pick) q.back = 0;
  places.coins.clear();
  for (float &q : places.shut) q = 0;
  for (Visitor &v : places.visitor) v.dipT = -1, v.dipDo = nullptr;
  places.freebie = 0;
  police.clear();
  gSeat->hero.restore(d.cash, d.armor, d.weapon, d.guns, d.ammo);
  gSeat->sk8->cb = Combo();
  gSeat->sk8->score = d.score;
  gSeat->sk8->best = d.combo;
  gSeat->sk8->spots = d.skated;
  gSeat->sk8->recent.clear();
  gEnv.hour = d.hour;
  Tally &q = front.tally;
  q = Tally();
  q.secs = d.secs;
  std::copy(d.way, d.way + 4, q.way);
  q.earned = d.earned;
  q.cashWas = d.cash;
  q.stolen = d.stolen;
  q.crashes = d.crashes;
  q.wrecks = d.wrecks;
  q.busts = d.busts;
  q.wipes = d.wipes;
  q.air = d.air;
  q.top = d.top;
  gSeat->dash.big.clear();
  gSeat->dash.line.clear();
  gSeat->dash.bigT = gSeat->dash.lineT = gSeat->dash.tipT = 0;
  gSeat->dash.pinOn = d.pinned;
  gSeat->dash.pin = {d.pin[0], 0, d.pin[1]};
  for (int i = 0; i < Hud::L_N; i++) {
    hud.book[i].done = d.known >> i & 1;
    hud.book[i].told = d.told[i];
    hud.book[i].at = -999;
  }
  hud.lesson = -1;
  hud.hint = d.coach[0];
  hud.did = (unsigned)d.coach[1];
  hud.prompts = d.coach[2];
  hud.hintT = hud.hintDone = 0;
  hud.cash = hud.cashFrom = (double)d.cash;
  hud.gain = 0;
  hud.shown = (double)d.score;
  hud.weapWas = d.weapon;
  hud.starsWas = 0;
  hud.seeded = false;
  const vec3 p = safeHouse().p + yawDir(safeHouse().yaw) * 2.6f;
  W.stream(p, {0, 0, 0}, true);
  gSeat->player->fadeT = 0;
  gSeat->player->toFoot(Player::freeNear(onLand(p), p.y + .5f), 0);
  gSeat->player->board = true;
  mcam.yaw = cam.yaw = gSeat->hero.yaw;
  gSeat->viewer.turnOn = gSeat->viewer.turnOff = false;
}
