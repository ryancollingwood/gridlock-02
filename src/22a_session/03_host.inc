// ---- a guest's keys ----
// Sent with every picture. A key that was pressed is counted, so that one lost packet loses no press.
struct KeysS {
  bool down[K_COUNT] = {}, mouse = false, builds = false;
  uint8_t hits[K_COUNT] = {};
  vec3 eye, look{1, 0, 0};
};
template <class IO>
static void pass(IO &io, KeysS &k) {
  for (bool &b : k.down) io.flag(b);
  for (uint8_t &h : k.hits) io.whole(h, 1);
  io.flag(k.mouse);
  io.flag(k.builds);
  place(io, k.eye);
  arrow(io, k.look, 1);
}
// Somebody asks who is playing, and what he is told.
struct FoundS {
  uint32_t magic = NET_MAGIC, id = 0;  // id: a number for this host, who may be reached at two addresses
  int version = NET_VERSION, city = 0, players = 1, most = SEATS;
  std::string name, level;
};
template <class IO>
static void pass(IO &io, FoundS &f) {
  io.whole(f.magic, 4);
  io.whole(f.version, 2, 0, 32767);
  io.whole(f.id, 4);
  io.whole(f.city, 1, 0, 100);
  io.whole(f.players, 1, 0, SEATS);
  io.whole(f.most, 1, 0, SEATS);
  io.text(f.name, 16);
  io.text(f.level, 32);
}
struct SorryS {
  int why = 0, city = 0;
};
template <class IO>
static void pass(IO &io, SorryS &s) {
  io.whole(s.why, 1, 0, SORRY_MAP);
  io.whole(s.city, 1, 0, 100);
}
struct NamesS {
  std::string name[SEATS];  // empty: nobody sits there
};
template <class IO>
static void pass(IO &io, NamesS &n) {
  for (auto &s : n.name) io.text(s, 16);
}
static std::string plainName(const std::string &s) {  // what the game's lettering can show, and never empty
  const std::string o = plainText(s, 14);
  return o.empty() ? "PLAYER" : o;
}

static const size_t ASK_SIZE = 96;  // bytes in the question who is playing: not less than in the answer

// ---- the host ----
// hear() before the ticks of a picture, tell() after them.
struct Host {
  static constexpr double EVERY = 1 / 75.;  // seconds between two tellings
  struct Peer {
    Tcp line;
    Addr addr;
    int seat = 0;  // 0: he has not said yet who he is
    uint64_t key = 0;
    double since = 0, heard = 0, dashT = -9;
    uint32_t last = 0;
    KeysS keys;
    bool first = true;
    Teller teller;
    SlotNow self;
    std::vector<uint32_t> look = std::vector<uint32_t>(LOOKS);
    struct Bent {
      uint32_t gen = 0;
      int dent = -1;
      double at = -9;
    } bent[VEH_MAX + DEB_N];
    long notes = 0, asked = 0, marked = 0, said = 0, talked = 0;
    size_t gone = 0, spots = 0, labels = 0;
    std::vector<int> taken;  // what lies about but is gone, as far as he has been told
    float spout = -1e9f;
    std::vector<uint8_t> dash, names;
    std::string tricks;
    const char *bubble[NPC_ALL] = {};
    Pace pace, edits;
    double mapAt = -9;  // when he was sent all of the map
    bool ready = true;            // false: he comes into a level, and has not said yet what he has there
    bool stays = false;           // he has done with building, but keys from before may still arrive
    std::vector<int> own;         // what he has found of the level, as far as he has been told
    std::vector<uint8_t> shared;  // and what he knows of who holds what
  };
  bool on = false;
  std::string name = "PLAYER";
  uint32_t id = 0;
  Udp udp;
  Door door;
  std::vector<std::unique_ptr<Peer>> peers;
  Pictures world;
  double toldAt = -9;
  std::vector<std::string> label;  // names of blips, by the number they are sent as
  std::vector<SpotS> spots;        // parked cars that have been taken, in order
  std::vector<float> spotWas;
  std::vector<uint32_t> faceVer = std::vector<uint32_t>(64 + CAST_N);
  std::vector<uint8_t> face[64 + CAST_N];
  Snap scratch;

  bool open(const std::string &who, int port = NET_PORT) {
    shut();
    if (tooLarge()) return false;
    name = plainName(who);
    if (!door.open(port)) return false;
    if (!udp.open(port)) {
      door.shut();
      return false;
    }
    id = arc4random();
    on = gOnline = true;
    mapRoom.told = [this](int seat, const MapStep &s) { step(seat, s); };
    mapRoom.laid = [this] {  // parked cars have other numbers now
      spots.clear(), spotWas.clear();
      for (auto &p : peers) p->spots = 0;
    };
    workshop.open = gLevel.on;
    workshop.news.clear();
    gSeats[0].name = name;
    return true;
  }
  void shut() {
    for (auto &p : peers)
      if (p->seat) standUp(gSeats[p->seat]);
    for (int i = 1; i < SEATS; i++) building.left(i);
    workshop.open = false;
    mapRoom.told = nullptr, mapRoom.laid = nullptr;
    peers.clear();
    door.shut();
    udp.shut();
    if (on) gOnline = false;
    on = false;
  }
  int port = NET_PORT;

  // ---- a map that somebody has made ----
  static const size_t MAP_MOST = 6 << 20;  // less than what may wait to go out to somebody
  double stepAt = 0;                       // when it was changed last, until the others have been told what it has to be like
  static std::string mapFile() { return MapFile::write(cellMap()); }
  static bool tooLarge() { return gCity == OWN_MAP && mapFile().size() > MAP_MOST; }
  static void sendMap(Peer &p) {
    const std::string s = mapFile();
    if (s.size() > MAP_MOST) return p.line.shut();
    MapPartS q;
    q.id = cellMap().id, q.parts = (int)((s.size() + MapPartS::MOST - 1) / MapPartS::MOST);
    for (; q.part < q.parts; q.part++) {
      q.bytes = s.substr((size_t)q.part * MapPartS::MOST, MapPartS::MOST);
      p.line.say(MSG_MAP, packed(q));
    }
  }
  void step(int seat, const MapStep &s) {  // it has been done here: everybody does the same, in the same order
    stepAt = netNow();
    StepS q{seat, s};
    for (auto &p : peers)
      if (p->seat) p->line.say(MSG_STEP, packed(q));
  }
  // Whoever gets the whole map cannot know what others may take back: so from now on nobody can.
  void whole(Peer &p) {
    if (mapRoom.walkT > 0) mapRoom.layOut();  // he lays out all of it when he gets it
    mapRoom.forget();
    p.spots = 0;  // which parked cars are gone he has to hear again
    MapStep s;
    s.what = MapStep::FORGET;
    step(0, s);
    sendMap(p);
  }
  void landed() {  // after a while without a step they are told how it has to look
    if (!stepAt || netNow() - stepAt < 1.5) return;
    stepAt = 0;
    LandS q{MapRoom::sum()};
    for (auto &p : peers)
      if (p->seat) p->line.say(MSG_LAND, packed(q));
  }

  // ---- what comes in ----
  void hear(bool playing_) {
    if (!on) return;
    const double now = netNow();
    Addr from;
    for (int f; (f = door.knock(from)) >= 0;) {
      if (!from.home() || peers.size() >= SEATS + 4) {  // only people in the same house
        hangUp(f);
        continue;
      }
      peers.emplace_back(new Peer);
      Peer &p = *peers.back();
      p.line.take(f, from);
      p.line.most = 2048;
      p.since = p.heard = now;
    }
    std::vector<uint8_t> b;
    for (int n = 0; n < 2000 && udp.recv(from, b); n++) packet(from, b, now, playing_);
    for (size_t i = 0; i < peers.size();) {
      Peer &p = *peers[i];
      p.line.fill();
      int type;
      while (p.line.hear(type, b))
        if (type == MSG_HELLO && !p.seat)
          hello(p, b, playing_);
        else if (type == MSG_SAY && p.seat)
          listen(p, b, now);
        else if (type == MSG_EDIT && p.seat)
          wish(p, b, now);
        else if (type == MSG_MINE && p.seat && !p.ready)
          brings(p, b);
      p.line.flush();
      if (p.line.lost || now - (p.seat ? p.heard : p.since) > gWeather.patience) {
        farewell(p);
        peers.erase(peers.begin() + (long)i);
      } else
        i++;
    }
  }
  void farewell(Peer &p) {
    if (!p.seat) return;
    Seat &s = gSeats[p.seat];
    const std::string who = s.name;
    building.left(p.seat);
    standUp(s);
    for (Seat &q : seats()) q.dash.say(who + " HAS LEFT", "", MAN_COL[p.seat], 3);
  }
  // A guest has said something. His own game lets him do so four times in ten seconds; twice that, because what he said may have been held up and come at once.
  void listen(Peer &p, const std::vector<uint8_t> &b, double now) {
    if (!p.pace.may(now, 8)) return;
    SayS q;
    Reader r(b.data(), b.size());
    pass(r, q);
    if (!r.bad && !r.left()) spread(p.seat, q.text);
  }
  void spread(int seat, const std::string &text) {  // to everybody, and back to him who said it
    ChatS q{seat, gSeats[seat].name, plainText(text, Chat::LONGEST)};
    if (q.text.empty()) return;
    chat.add(seat, q.who, q.text);
    for (auto &p : peers)
      if (p->seat) p->line.say(MSG_CHAT, packed(q));
  }
  // He wants to change the level. Everybody hears of the change before he gets his answer, so that he finds the thing when he looks for it.
  void wish(Peer &p, const std::vector<uint8_t> &b, double now) {
    if (!p.edits.may(now, 200)) return;
    AskS q;
    Reader r(b.data(), b.size());
    pass(r, q);
    if (r.bad || r.left()) return;
    if (q.what == WANT_LAND) {
      if (MapRoom::can() && now - p.mapAt > 5) p.mapAt = now, whole(p);
      return;
    }
    AnswerS a = building.decide(p.seat, q, [this, key = p.key, no = q.no](int id, const std::string &why) {
      AnswerS a;
      a.no = no, a.id = id, a.why = why;
      spread();
      for (auto &k : peers)  // if he is still here
        if (k->seat && k->key == key) k->line.say(MSG_ANSWER, packed(a));
    });
    if (q.what == WANT_ARRIVE && a.id) p.stays = true;
    spread();
    if (!a.later) p.line.say(MSG_ANSWER, packed(a));
  }
  void spread() {  // what has changed in the level
    while (!workshop.news.empty()) {
      auto &n = workshop.news;
      const int seat = n[0].second;
      std::vector<int> ids;
      size_t k = 0;
      for (; k < n.size() && n[k].second == seat; k++) ids.push_back(n[k].first);
      n.erase(n.begin(), n.begin() + (long)k);
      std::sort(ids.begin(), ids.end());
      ids.erase(std::unique(ids.begin(), ids.end()), ids.end());
      for (EditedS &q : Building::told(ids, seat)) {
        const auto s = packed(q);
        for (auto &p : peers)
          if (p->seat) p->line.say(MSG_EDITED, s);
      }
    }
  }
  static void furnish(int seat, const HelloS &h) {
    Seat &s = gSeats[seat];
    s.hero.restore(h.cash, h.armor, h.guns >> h.weapon & 1 ? h.weapon : (int)WP_FISTS, (uint64_t)h.guns | 1, h.ammo);
    s.sk8->score = h.score;
    s.sk8->best = h.best;
    places.visitor[seat] = Visitor();
    places.visitor[seat].found(h.tapes, h.jumps);
    places.visitor[seat].beaten = h.beaten & ((1u << SPOTS.n()) - 1);
  }
  void brings(Peer &p, const std::vector<uint8_t> &b) {
    MineS m;
    Reader r(b.data(), b.size());
    pass(r, m);
    if (r.bad || r.left()) return p.line.shut();
    furnish(p.seat, m.had);
    for (const TakenS &q : m.own)
      if (q.id >= Level::OWN) places.visitor[p.seat].found(q.id);
    p.own = places.visitor[p.seat].ofLevel();
    p.ready = true;
  }
  void sorry(Peer &p, int why) {
    SorryS s{why, (int)gCity};
    p.line.say(MSG_SORRY, packed(s));
    p.since = std::min(p.since, netNow() - gWeather.patience + 1);  // long enough to read it
  }
  void hello(Peer &p, const std::vector<uint8_t> &b, bool playing_) {
    HelloS h;
    Reader r(b.data(), b.size());
    r.whole(h.magic, 4);
    r.whole(h.version, 2, 0, 32767);
    if (r.bad || h.magic != NET_MAGIC) return p.line.shut();
    if (h.version != NET_VERSION) return sorry(p, SORRY_VERSION);
    r = Reader(b.data(), b.size());
    pass(r, h);
    if (r.bad || r.left()) return p.line.shut();
    if (gCity == OWN_MAP && !playing_) return sorry(p, SORRY_BUSY);
    if (gCity == OWN_MAP && (h.city != OWN_MAP || h.map != cellMap().id)) {  // he starts again with it
      sendMap(p);
      sorry(p, SORRY_MAP);
      p.since = netNow();
      return;
    }
    if (h.city != (int)gCity) return sorry(p, SORRY_CITY);
    if (gCity != OWN_MAP && h.world != worldSum()) return sorry(p, SORRY_VERSION);  // that of a map changes all the time: he gets it below
    if (!playing_) return sorry(p, SORRY_BUSY);
    Seat *s = sitDown(gSeats[0].player->well);
    if (!s) return sorry(p, SORRY_FULL);
    std::string who = plainName(h.name);
    auto taken = [&] { return std::any_of(gSeats, gSeats + SEATS, [&](const Seat &q) { return (&q == gSeats || q.here) && &q != s && q.name == who; }); };
    for (int n = 2; n <= SEATS && taken(); n++) who = plainName(h.name).substr(0, 12) + fmt(" %d", n);
    s->name = who;
    s->viewer.away = true;
    furnish(s->no(), gLevel.on ? HelloS() : h);  // money and weapons of his normal game stay there: he says later what he has in this level
    s->viewer.builds = false;
    p.seat = s->no();
    p.ready = !gLevel.on;
    p.line.most = 16384;  // a change of many things at once
    do arc4random_buf(&p.key, sizeof p.key);
    while (!p.key);
    p.heard = p.teller.heard = netNow();
    p.notes = snd.notes;
    p.asked = fx.asked;
    p.marked = std::max(0L, fx.marked - 1500);
    WelcomeS w{p.key, p.seat, gTime, s->hero.p, gLevel.on ? gLevel.id : 0, gLevel.on ? gLevel.name : ""};
    p.line.say(MSG_WELCOME, packed(w));
    if (gCity == OWN_MAP) p.mapAt = netNow(), whole(p);
    if (gLevel.on) {
      SharedS now = building.shared();
      p.line.say(MSG_SHARED, p.shared = packed(now));
      std::vector<int> ids;
      for (const Edit &e : gLevel.list) ids.push_back(e.id);
      auto parts = Building::told(ids, 0);
      parts.back().all = true;
      for (EditedS &q : parts) p.line.say(MSG_EDITED, packed(q));
    }
    for (Seat &q : seats())
      if (&q != s) q.dash.say(s->name + " IS HERE", "", MAN_COL[p.seat], 3);
  }
  static void begins(Seat &s) {  // his body stands still while he builds
    const Turn turn(s);
    if (Job *j = missions.jobOf(s)) j->giveUp();
    if (s.hero.mode != PM_FOOT) s.player->toFoot(Player::freeNear(s.hero.p, s.hero.p.y + 1), s.hero.yaw);
  }
  void packet(const Addr &from, const std::vector<uint8_t> &b, double now, bool playing_) {
    Reader r(b.data(), b.size());
    const uint64_t key = r.get(8);
    if (r.bad) return;
    if (!key) {  // who is playing here? The question is as long as the answer, so that nobody can use this to shout at others
      if (b.size() < ASK_SIZE || !from.home() || (uint32_t)r.get(4) != NET_MAGIC || !playing_) return;
      FoundS f;
      f.city = (int)gCity;
      f.players = playing();
      f.name = name;
      f.id = id;
      if (gLevel.on) f.level = gLevel.name;
      Writer w;
      w.put(0, 8);
      pass(w, f);
      return udp.send(from, w.b);
    }
    for (auto &q : peers) {
      Peer &p = *q;
      if (!p.seat || p.key != key || from.ip() != p.line.peer.ip()) continue;
      const uint32_t n = (uint32_t)r.get(4), top = (uint32_t)r.get(4);
      if (r.left() < 32) return;
      uint8_t mask[32];
      for (uint8_t &m : mask) m = (uint8_t)r.get(1);
      KeysS k;
      pass(r, k);
      if (r.bad || r.left()) return;
      if (n <= p.last) return;
      p.last = n;
      p.addr = from;
      p.heard = now;
      p.teller.acked(top, mask, now);
      Seat &s = gSeats[p.seat];
      for (int i = 0; i < K_COUNT; i++) {
        s.in.down[i] = k.down[i];
        if (!p.first && k.hits[i] != p.keys.hits[i]) s.in.hit[i] = true;
      }
      s.in.mx = k.mouse;
      if (!k.builds) p.stays = false;
      const bool builds = k.builds && !p.stays && gLevel.on && building.may != MAY_WATCH;
      if (builds && !s.viewer.builds) begins(s);
      s.viewer.builds = builds;
      s.viewer.from = k.eye;
      if (builds) s.viewer.built = now;
      if (const float l = len(k.look); l > .5f) s.viewer.look = k.look / l;
      const vec3 behind = s.hero.p + vec3{0, 2.2f, 0} - norm(flat(s.viewer.look) + vec3{1e-4f, 0, 0}) * 4.f;
      s.viewer.onBoard = s.viewer.offBoard = len(k.eye - s.hero.p) < 60 ? k.eye : behind;
      p.keys = k;
      p.first = false;
      return;
    }
  }

  // ---- what goes out ----
  void paint(const Snap &s) {
    Writer w;
    auto put = [&](int kind, int i, bool there, auto &q, vec3 p, bool wide = false) {
      w.b.clear();
      if (there) pass(w, const_cast<typename std::remove_const<typename std::remove_reference<decltype(q)>::type>::type &>(q));
      world.put(slotId(kind, i), w.b, p, wide);
    };
    for (int i = 0; i < SEATS; i++) put(ST_MAN, i, gMen.now[i].on, gMen.now[i], gMen.now[i].pos);
    for (int i = 0; i < NPC_ALL; i++) put(ST_NPC, i, s.npc[i].id >= 0, s.npc[i], s.npc[i].p);
    for (int i = 0; i < BIRD_N; i++) put(ST_BIRD, i, true, s.bird[i], s.bird[i].p);
    for (int i = 0; i < VEH_MAX; i++) put(ST_VEH, i, s.veh_[i].kind >= 0, s.veh_[i], s.veh_[i].p);
    for (int i = 0; i < DEB_N; i++) put(ST_DEB, i, s.deb[i].mesh >= 0, s.deb[i], s.deb[i].p);
    for (int i = 0; i < RAG_ALL; i++) put(ST_RAG, i, s.rag[i].npc >= 0, s.rag[i], s.rag[i].k.j[0]);
    for (int i = 0; i < FAR_N; i++) put(ST_FAR, i, s.far[i].link >= 0, s.far[i], {0, 0, 0}, true);
    put(ST_LAW, 0, true, s.law, {0, 0, 0}, true);
    for (int i = 0; i < TRAM_N; i++) put(ST_TRAM, i, s.tram[i].on, s.tram[i], s.tram[i].p, true);
    for (int i = 0; i < SLOT_N[ST_ROAD]; i++) {
      RoadS q;
      if (i < (int)traffic.ag.size() && traffic.ag[i].on && traffic.ag[i].car < 0) q = {true, traffic.farOff(traffic.ag[i])};
      put(ST_ROAD, i, q.on, q, q.f.p);
    }
    for (int i = 0; i < ACTS + HOSTS; i++) {
      const CastMember &m = castOf(i);
      CastS q{m.on, m.who, m.p, m.yaw, m.sp, m.ph};
      put(ST_CAST, i, m.on, q, m.p);
    }
    CoinS coin[Places::COINS];
    for (const auto &c : places.coins) coin[c.slot] = {true, c.p, c.t};
    for (int i = 0; i < Places::COINS; i++) put(ST_COIN, i, coin[i].on, coin[i], coin[i].p);
    for (int i = 0; i < 64 + ACTS + HOSTS; i++) {  // clothes that are not numbered by the wardrobe
      if (i >= 64 && !castOf(i - 64).on) continue;
      std::vector<uint8_t> l = packed(const_cast<Look &>(i < 64 ? police.faces[i] : castOf(i - 64).look));
      if (l == face[i]) continue;
      face[i].swap(l);
      faceVer[i]++;
    }
    if (spotWas.empty()) spotWas.assign(traffic.spot.size(), -Traffic::INF);
    for (int i : traffic.near_)
      if (const float g = traffic.spot[i].gone; g != spotWas[i]) spotWas[i] = g, spots.push_back({i, g});
  }
  int nameNo(const char *s) {
    if (!s) return 0;
    for (size_t i = 0; i < label.size(); i++)
      if (label[i] == s) return (int)i + 1;
    if (label.size() >= 4095) return 0;
    label.push_back(s);
    return (int)label.size();
  }
  template <class T>
  static void some(Peer &p, int type, std::vector<T> &v) {
    if (v.empty()) return;
    Writer w;
    list(w, v, 65535, 0);
    if (w.b.size() > Tcp::LONGEST && v.size() > 1) {  // in two halves, then
      std::vector<T> rest(v.begin() + (long)v.size() / 2, v.end());
      v.resize(v.size() / 2);
      some(p, type, v);
      some(p, type, rest);
      return;
    }
    p.line.say(type, w.b);
    v.clear();
  }
  void events(Peer &p, vec3 at, double now, const Snap &s) {
    const int me = p.seat;
    // clothes, for all that he may see
    auto dress = [&](int i, uint32_t ver, const Look &l) {
      if (p.look[i] == ver) return;
      p.look[i] = ver;
      LookS q{i, l};
      p.line.say(MSG_LOOK, packed(q));
    };
    for (auto &n : s.npc)
      if (n.id >= 0 && n.look >= 0) dress(n.look & 4095, gWardrobe.ver[n.look & 4095], gWardrobe[n.look]);
    for (auto &f : s.far)
      if (f.link >= 0) dress(f.look & 4095, gWardrobe.ver[f.look & 4095], gWardrobe[f.look]);
    for (int i = 0; i < 64 + ACTS + HOSTS; i++)
      if (faceVer[i]) dress(4096 + i, faceVer[i], i < 64 ? police.faces[i] : castOf(i - 64).look);
    // bent metal
    for (int i = 0; i < VEH_MAX + DEB_N; i++) {
      const bool car = i < VEH_MAX;
      const int dent = car ? (s.veh_[i].kind >= 0 ? s.veh_[i].dent : -1) : s.deb[i - VEH_MAX].mesh >= 0 ? s.deb[i - VEH_MAX].dent : -1;
      if (dent < 0) continue;
      const uint32_t gen = car ? s.veh_[i].gen : (uint32_t)s.deb[i - VEH_MAX].mesh;
      auto &k = p.bent[i];
      if (k.gen == gen && (k.dent == dent || (k.dent >= 0 && now - k.at < .08))) continue;
      if (len(flat((car ? s.veh_[i].p : s.deb[i - VEH_MAX].p) - at)) > 220) continue;
      k = {gen, dent, now};
      DentMsg q{i, gen, gDents.d[dent]};
      p.line.say(MSG_DENT, packed(q));
    }
    // what can be heard
    std::vector<Audio::Note> notes;
    for (long i = std::max(p.notes, snd.notes - Audio::NOTES); i < snd.notes; i++) {
      Audio::Note n = snd.note[i % Audio::NOTES];
      if (n.where != Audio::AT_PLACE && n.who != me) {
        if (n.where == Audio::AT_SCREEN) continue;
        n.where = Audio::AT_PLACE;
      }
      if (n.where == Audio::AT_PLACE && len(n.p - at) > 500) continue;
      notes.push_back(n);
    }
    p.notes = snd.notes;
    some(p, MSG_SOUNDS, notes);
    std::vector<Fx::Call> calls;
    for (long i = std::max(p.asked, fx.asked - Fx::LOG); i < fx.asked; i++) {
      const Fx::Call &q = fx.log[i % Fx::LOG];
      const bool small = q.what == Fx::A_EXHAUST || q.what == Fx::A_TYRE || q.what == Fx::A_DUST;
      if (len(q.a - at) < (small ? 90 : 260) && calls.size() < 1200) calls.push_back(q);
    }
    p.asked = fx.asked;
    some(p, MSG_EFFECTS, calls);
    std::vector<Fx::Mark> marks;
    for (long i = std::max(p.marked, fx.marked - Fx::MARKS); i < fx.marked; i++)
      if (const Fx::Mark &q = fx.marks[i % Fx::MARKS]; len(q.a - at) < 300 && marks.size() < 1500) marks.push_back(q);
    p.marked = fx.marked;
    some(p, MSG_MARKS, marks);
    std::vector<GoneS> gone;
    float last = p.spout;
    for (auto &q : fx.spout)
      if (q.t > p.spout) gone.push_back({q.p, q.t}), last = std::max(last, q.t);
    p.spout = last;
    some(p, MSG_SPOUT, gone);
    // what is no longer where it was
    for (; p.gone < W.gone.size() && gone.size() < 3000; p.gone++)
      if (gTime - W.gone[p.gone].t < 600) gone.push_back({W.gone[p.gone].p, W.gone[p.gone].t});  // what fell longer ago has been put up again with its tile
    some(p, MSG_GONE, gone);
    std::vector<SpotS> sp;
    for (; p.spots < spots.size() && sp.size() < 3000; p.spots++)
      if (gTime - spots[p.spots].t < 900) sp.push_back(spots[p.spots]);
    some(p, MSG_SPOTS, sp);
    std::vector<int> taken;
    for (const Pick &q : finds.pick)
      if (q.back > 0) taken.push_back(q.id);
    std::sort(taken.begin(), taken.end());
    if (taken != p.taken) {
      std::vector<TakenS> say;
      for (int i : taken)
        if (!std::binary_search(p.taken.begin(), p.taken.end(), i)) say.push_back({i, false});
      for (int i : p.taken)
        if (!std::binary_search(taken.begin(), taken.end(), i)) say.push_back({i, true});
      some(p, MSG_TAKEN, say);
      p.taken.swap(taken);
    }
    if (std::vector<int> own = gLevel.on ? places.visitor[me].ofLevel() : p.own; own != p.own) {
      std::vector<TakenS> say;
      for (int i : own)
        if (!std::binary_search(p.own.begin(), p.own.end(), i)) say.push_back({i, true});
      some(p, MSG_FOUND, say);
      p.own.swap(own);
    }
    for (int i = 0; i < NPC_ALL; i++) {  // what people say, when he is near enough to read it
      const auto &n = life.npc[i];
      const char *t = n.on && n.sayT > 0 ? n.say : nullptr;
      if (t && len(n.p - at) > 22) continue;
      if (t && t != p.bubble[i]) {
        BubbleS q{i, n.sayT, t};
        p.line.say(MSG_BUBBLE, packed(q));
      }
      p.bubble[i] = t;
    }
  }
  // What is written on his screen, and what his camera is asked for. In his turn.
  void screen(Peer &p, double now) {
    Dash &d = gSeat->dash;
    for (long n = std::min(d.said - p.said, (long)d.big.size()); n > 0; n--) p.line.say(MSG_BIG, packed(d.big[d.big.size() - (size_t)n]));
    for (long n = std::min(d.talked - p.talked, (long)d.line.size()); n > 0; n--) p.line.say(MSG_LINE, packed(d.line[d.line.size() - (size_t)n]));
    p.said = d.said;
    p.talked = d.talked;
    for (auto &w : gSeat->viewer.wishes) p.line.say(MSG_WISH, packed(w));
    gSeat->viewer.wishes.clear();
    NamesS names;
    for (Seat &s : seats()) names.name[s.no()] = s.name.empty() ? "PLAYER" : s.name;
    if (auto b = packed(names); b != p.names) p.line.say(MSG_NAMES, b), p.names.swap(b);
    TricksS t;
    const Skater &k = *gSeat->sk8;
    std::string sign = k.banner;
    for (auto &q : k.pops) t.pops.push_back(q), sign += "|" + q.s + fmt("%.0f", (gTime - q.t) * 2);
    t.names = k.cb.names;
    for (auto &q : k.cb.names) sign += "+" + q;
    t.banner = k.banner;
    if (sign != p.tricks) p.tricks = sign, p.line.say(MSG_TRICKS, packed(t));
    if (now - p.dashT < .1) return;
    DashS q;
    q.goalOn = d.goalOn, q.goal = d.goal, q.search = d.search, q.searchAt = d.searchAt, q.searchR = d.searchR, q.searchT = d.searchT;
    q.timer = d.timer, q.meter = d.meter, q.tipT = d.tipT, q.task = d.task, q.countName = d.countName, q.meterName = d.meterName, q.tip = d.tip;
    q.count = d.count, q.countMax = d.countMax;
    for (auto &b : d.blips) q.blips.push_back({b.p, b.col & 0xffffff, b.icon, nameNo(b.name), b.edge});
    for (auto &b : beacons.list)
      if (b.who >> gSeat->no() & 1) q.lights.push_back({b.p, b.col, b.r, b.arrow});
    for (; p.labels < label.size(); p.labels++) {
      LabelS l{(int)p.labels + 1, label[p.labels]};
      p.line.say(MSG_LABEL, packed(l));
    }
    auto b = packed(q);
    if (b == p.dash && d.tipT <= 0) return;  // a tip that is given again and again looks the same each time, but at his screen it runs out
    p.line.say(MSG_DASH, b);
    p.dash.swap(b);
    p.dashT = now;
  }
  void tell(const Snap &s) {
    const double now = netNow();
    if (!on || now - toldAt < EVERY) return;
    toldAt = now;
    bool any = false;
    for (auto &q : peers) any |= q->seat != 0;
    if (gLevel.on) {
      building.step();
      any ? spread() : workshop.news.clear();
    }
    landed();
    if (!any) return;
    paint(s);
    SharedS who = building.shared();
    const auto shared = gLevel.on ? packed(who) : std::vector<uint8_t>();
    for (auto &q : peers) {
      Peer &p = *q;
      if (!p.seat || p.line.lost) continue;
      if (!p.ready) {
        p.line.flush();
        continue;
      }
      if (shared != p.shared) p.line.say(MSG_SHARED, p.shared = shared);
      const Turn turn(gSeats[p.seat]);
      static SelfS self;
      self.take(scratch);
      Writer w;
      pass(w, self);
      if (w.b != p.self.b) p.self.b.swap(w.b), p.self.rev++;
      const vec3 at = gSeat->viewer.builds ? gSeat->viewer.from : gSeat->hero.p;
      p.self.p = at;
      events(p, at, now, s);
      screen(p, now);
      p.line.flush();
      if (p.addr.port())
        p.teller.tell(world, p.self, at, p.key, s.t, now, [&](const std::vector<uint8_t> &b) { udp.send(p.addr, b); });
    }
  }
};
static Host host;
