// ---- who is playing in this house ----
struct Finder {
  struct Game_ {
    Addr at;
    FoundS f;
    double seen = 0;
  };
  Udp udp;
  double asked = -9;
  std::vector<Game_> found;
  void step(int port = NET_PORT) {
    const double now = netNow();
    if (udp.fd < 0 && (now - asked < 1 || !udp.open(0, true))) return;
    if (now - asked > 1) {
      asked = now;
      Writer w;
      w.put(0, 8);
      w.put(NET_MAGIC, 4);
      w.b.resize(ASK_SIZE);
      udp.send(Addr(INADDR_BROADCAST, port), w.b);
      udp.send(Addr(INADDR_LOOPBACK, port), w.b);
    }
    Addr from;
    std::vector<uint8_t> b;
    for (int n = 0; n < 200 && udp.recv(from, b); n++) {
      Reader r(b.data(), b.size());
      Game_ g{from, {}, now};
      if (!from.home() || r.get(8) || (pass(r, g.f), r.bad) || g.f.magic != NET_MAGIC) continue;
      size_t i = 0;
      while (i < found.size() && !(found[i].at == from || found[i].f.id == g.f.id)) i++;  // one computer may answer from two addresses
      if (i < found.size())
        found[i].f = g.f, found[i].seen = now;
      else if (found.size() < 6)
        found.push_back(g);
    }
    found.erase(std::remove_if(found.begin(), found.end(), [&](const Game_ &g) { return now - g.seen > 4; }), found.end());
  }
  void shut() {
    udp.shut();
    found.clear();
  }
};
static Finder finder;

// ---- the guest ----
struct Guest {
  enum State { IDLE, CALLING, IN, OVER } state = IDLE;
  Tcp line;
  Udp udp;
  Addr addr;
  uint64_t key = 0;
  int seat = 1, wrongCity = -1;
  uint32_t seq = 0;
  double since = 0, heard = 0, sentAt = -9;
  std::string land;      // the file of a map, as far as it has come
  int landPart = 0;
  bool newMap = false;   // it is all here, and he has another one: the program starts again with it
  std::string why;  // it is over, or did not begin, because of this
  WelcomeS welcome;
  Listener ear;
  Clock clock;
  KeysS keys;
  long packets = 0, nonsense = 0;
  // everything that has been heard of
  Hist<SelfS> self;
  Hist<ManS> man[SEATS];
  Hist<NpcS> npc[NPC_ALL];
  Hist<BirdS> bird[BIRD_N];
  Hist<VehS> veh[VEH_MAX];
  Hist<DebS> deb[DEB_N];
  Hist<RagS> rag[RAG_ALL];
  Hist<FarS> far[FAR_N];
  Hist<LawS> law;
  Hist<TramS> tram[TRAM_N];
  Hist<RoadS> road[1000];
  Hist<CastS> cast[CAST_N];
  Hist<CoinS> coin[Places::COINS];
  std::vector<float> lag = std::vector<float>(SLOTS);
  uint32_t bentGen[VEH_MAX + DEB_N] = {};
  bool bent[VEH_MAX + DEB_N] = {};
  std::deque<std::string> label;
  std::deque<Audio::Note> notes;
  std::deque<Fx::Call> calls;
  std::vector<GoneS> gone;
  size_t goneAt = 0;
  std::string bubble[NPC_ALL];

  std::unique_ptr<Snap> snap{new Snap};

  // ---- coming and going ----
  bool call(const Addr &a) {
    state = OVER;
    why = "This " HERE " could not reach the network.";
    wrongCity = -1;
    newMap = false, land.clear(), landPart = 0;
    line.shut();
    line.in.clear();
    line.out.clear();
    line.late.clear();
    line.inAt = line.outAt = 0;
    line.most = Tcp::LONGEST;
    if (!a.home()) return why = "That is not an address in your home network.", false;
    if (!udp.open(0) || !line.call(a)) return false;
    addr = a;
    since = heard = netNow();
    state = CALLING;
    return true;
  }
  void introduce(const std::string &name, const SaveData &d) {
    HelloS h = about(name, d);
    line.say(MSG_HELLO, packed(h));
  }
  static HelloS about(const std::string &name, const SaveData &d) {
    HelloS h;
    h.version = NET_VERSION;
    h.city = (int)gCity;
    h.world = worldSum();
    h.name = plainName(name);
    h.cash = d.cash;
    h.armor = d.armor;
    h.weapon = d.weapon;
    h.guns = (int)d.guns;
    std::copy(d.ammo, d.ammo + WP_N, h.ammo);
    h.score = d.score;
    h.best = d.combo;
    h.tapes = (uint64_t)d.tapes;
    h.jumps = (uint64_t)d.jumps;
    h.beaten = (uint32_t)d.spots;
    if (gCity == OWN_MAP) h.map = cellMap().id;
    return h;
  }
  void end(const std::string &because) {
    if (state == OVER) return;
    state = OVER;
    why = because;
    line.shut();
    udp.shut();
  }
  // The city of this computer goes away, and that of the host takes its place.
  void enter() {
    gGuest = gOnline = true;
    seat = welcome.seat;
    key = welcome.key;
    clock = Clock();
    clock.heard(welcome.t, netNow());
    gTime = clock.t;
    for (auto &c : cars.v) c.on = false;
    for (auto &n : life.npc) n.on = false, n.say = nullptr;
    for (auto &j : missions.jobs)
      for (auto &m : j.act) m.on = false;
    for (auto &m : missions.host) m.on = false;
    for (auto &k : traffic.spot) k.gone = -Traffic::INF, k.car = -1;
    traffic.rec[0].clear();
    traffic.recT[0] = -1e9f;
    traffic.recN = 1;
    fx.ps.clear();
    fx.glow.clear();
    fx.spout.clear();
    fx.marked = 0;
    fx.live = -1;
    beacons.list.clear();
    places.coins.clear();
    for (Pick &q : finds.pick) q.back = 0;  // the host tells what is gone
    label.assign(1, "");
    gSeat->dash.blips.clear();
    gSeat->dash.clearJob();
    gSeat->player->look = playerLook(seat);
    gMen.me = seat;
    mapRoom.laid = [this] {  // whoever is far away was on a walk that has another number now, and nobody is known to have parked
      for (auto &q : far) q = Hist<FarS>();
      for (auto &k : traffic.spot) k.gone = -Traffic::INF, k.car = -1;
    };
    Hero h = gSeat->hero;
    h.p = welcome.p;
    h.v = {0, 0, 0};
    h.veh = -1;
    h.mode = PM_FOOT;
    gSeat->player->mirror(h);
    state = IN;
  }

  // The host's city has a level. He has it too from now on, and plays with what he has in his own saved game of it.
  void level() {
    if (!welcome.level) return;
    gLevel = Level();
    gLevel.on = true, gLevel.id = welcome.level, gLevel.city = (int)gCity;
    if (gCity == OWN_MAP) gLevel.map = cellMap().id;
    gLevel.name = Level::plain(welcome.name);
    if (gLevel.name.empty()) gLevel.name = "LEVEL";
    building = Building();
    if (!saves.off) saves.open(saves.dir);
  }
  void bring() {
    if (!gLevel.on) return;
    const SaveData &d = saves.held;
    MineS m;
    m.had = about("", d);
    for (int i : d.own) m.own.push_back({i, true});
    for (int i : d.leaps) m.own.push_back({i, true});
    line.say(MSG_MINE, packed(m));
  }

  // ---- what he does ----
  void press(const Input &in, bool playing_, vec3 eye, vec3 look, bool builds = false) {
    static const uint8_t mine[] = {K_REPLAY, K_CAM, K_MUSIC, K_PAUSE, K_FULL, K_HELP};
    for (int i = 0; i < K_COUNT; i++) {
      const bool own = std::find(mine, mine + sizeof mine, i) != mine + sizeof mine;
      keys.down[i] = playing_ && !own && in.down[i];
      keys.hits[i] += playing_ && !own && in.hit[i];
    }
    keys.mouse = playing_ && (in.mx != 0 || in.my != 0);
    keys.eye = eye;
    keys.builds = builds;
    keys.look = look;
  }
  void say(const std::string &text) {
    SayS q{text};
    if (state == IN) line.say(MSG_SAY, packed(q));
  }
  void send(double now) {
    if (state == IN && !building.out.empty()) {
      for (AskS &q : building.out) line.say(MSG_EDIT, packed(q));
      building.out.clear();
      line.flush();
    }
    if (state != IN || now - sentAt < 1 / 130.) return;
    sentAt = now;
    Writer w;
    w.put(key, 8);
    w.put(++seq, 4);
    w.put(ear.top, 4);
    for (uint8_t m : ear.mask) w.put(m, 1);
    pass(w, keys);
    udp.send(addr, w.b);
  }

  // ---- what he is told ----
  // welcomed: called once, when the host has let him in and before anything else is looked at.
  template <class F>
  void hear(F &&welcomed) {
    if (state != CALLING && state != IN) return;
    const double now = netNow();
    line.fill();
    line.flush();
    int type;
    std::vector<uint8_t> b;
    while (line.hear(type, b)) {
      heard = now;
      Reader r(b.data(), b.size());
      if (state == CALLING) {
        if (type == MSG_MAP) {
          newMap = part(r);
          continue;
        }
        if (type == MSG_SORRY) {
          SorryS s;
          pass(r, s);
          newMap &= s.why == SORRY_MAP;
          if (s.why == SORRY_CITY) wrongCity = s.city;
          end(s.why == SORRY_CITY   ? "They are in the other city."
              : s.why == SORRY_MAP  ? newMap ? "They are on another map." : "Their map did not arrive in one piece."
              : s.why == SORRY_FULL ? "All eight places are taken."
              : s.why == SORRY_BUSY ? "The host has not started playing yet."
                                    : "The two games are different versions.");
          return;
        }
        if (type != MSG_WELCOME) continue;
        pass(r, welcome);
        if (r.bad || !fineP(welcome.p)) return end("The host said something that makes no sense.");
        level();
        welcomed();
        enter();
        bring();
        continue;
      }
      message(type, r);
      if (r.bad) nonsense++;
    }
    Addr from;
    for (int n = 0; n < 4000 && udp.recv(from, b); n++) {
      if (state != IN || !(from.ip() == addr.ip())) continue;
      float t;
      const bool ok = ear.hear(b, key, t, [&](int id, float at, const uint8_t *p, size_t size) { slot(id, at, p, size); });
      if (!ok) {
        nonsense++;
        continue;
      }
      packets++;
      heard = now;
      clock.heard(t, now);
    }
    if (line.lost)
      end(state == CALLING ? "Nobody answers there." : "The host has left.");
    else if (now - heard > (state == CALLING ? 6 : gWeather.patience))
      end(state == CALLING ? "Nobody answers there." : "The connection to the host was lost.");
  }
  // One more part of the file of a map. True when that was the last one.
  bool part(Reader &r) {
    MapPartS q;
    pass(r, q);
    if (q.part == 0) land.clear(), landPart = 0;
    if (r.bad || q.part != landPart || q.part >= q.parts || land.size() + q.bytes.size() > (size_t)MapFile::SIZE) return land.clear(), landPart = 0, false;
    land += q.bytes;
    if (++landPart < q.parts) return false;
    landPart = 0;
    return true;
  }
  // The land here is not that of the host.
  void other(const char *what) {
    printf("map: %s, asking for all of it\n", what);
    AskS q;
    q.what = WANT_LAND;
    building.ask(q);
    strays++;
  }
  int strays = 0;
  static bool fineP(vec3 p) { return fabsf(p.x) + fabsf(p.y) + fabsf(p.z) < 2e4f; }
  template <class T, class F>
  void hold(Hist<T> &h, float t, const uint8_t *p, size_t size, F &&right) {
    T x{};
    if (size) {
      Reader r(p, size);
      pass(r, x);
      if (r.bad || r.left() || !right(x)) {
        nonsense++;
        return;
      }
    }
    h.put(t, x);
  }
  void slot(int id, float t, const uint8_t *p, size_t n) {
    int i;
    auto any = [](auto &) { return true; };
    switch (slotKind(id, &i)) {
      case ST_SELF:
        if (n) hold(self, t, p, n, [](SelfS &q) { return !q.him.riding() || q.him.veh >= 0; });
        break;
      case ST_MAN: return hold(man[i], t, p, n, any);
      case ST_NPC: return hold(npc[i], t, p, n, any);
      case ST_BIRD: return hold(bird[i], t, p, n, any);
      case ST_VEH: return hold(veh[i], t, p, n, any);
      case ST_DEB: return hold(deb[i], t, p, n, any);
      case ST_RAG: return hold(rag[i], t, p, n, any);
      case ST_FAR:
        return hold(far[i], t, p, n, [](FarS &q) {
          const bool there = q.link < (int)life.net.link.size();
          if (!there && MapRoom::can()) q = FarS();  // the host has other walks already, and the step that lays them out here is still to come
          return there || MapRoom::can();
        });
      case ST_LAW: return hold(law, t, p, n, any);
      case ST_TRAM: return hold(tram[i], t, p, n, any);
      case ST_ROAD: return hold(road[i], t, p, n, [](RoadS &q) { return q.on = true; });
      case ST_CAST:
        if (i < ACTS + HOSTS) hold(cast[i], t, p, n, [](CastS &q) { return q.on = true; });
        break;
      case ST_COIN: return hold(coin[i], t, p, n, [](CoinS &q) { return q.on = true; });
    }
  }
  template <class T>
  static std::vector<T> many(Reader &r) {
    std::vector<T> v;
    list(r, v, 65535, 4);
    if (r.bad) v.clear();
    return v;
  }
  void message(int type, Reader &r) {
    Dash &d = gSeat->dash;
    switch (type) {
      case MSG_MAP: {
        if (!part(r)) break;
        auto m = std::make_shared<CellMap>();
        std::string no;
        const bool ok = MapFile::read(land, *m, no);
        land.clear();
        if (!ok) return end("The map of the host is damaged (" + no + ").");
        mapRoom.after([this, m] {
          if (!mapRoom.replace(std::move(*m))) end("The host has changed to another map.");
        });
        break;
      }
      case MSG_STEP: {
        StepS q;
        pass(r, q);
        if (r.bad || !MapRoom::can()) break;
        mapRoom.ask(q.seat, q.step, [this](bool ok, const std::string &) {
          if (!ok) other("a step did not work here");
        });
        break;
      }
      case MSG_LAND: {
        LandS q;
        pass(r, q);
        if (r.bad || !MapRoom::can()) break;
        mapRoom.after([this, sum = q.sum] {
          if (MapRoom::sum() != sum) other("it is not the same as that of the host");
        });
        break;
      }
      case MSG_NAMES: {
        NamesS n;
        pass(r, n);
        if (!r.bad) std::copy(n.name, n.name + SEATS, gMen.name);
        break;
      }
      case MSG_LOOK: {
        LookS q;
        pass(r, q);
        if (r.bad) break;
        if (q.i < 4096)
          gWardrobe.l[q.i] = q.l;
        else if (q.i < 4096 + 64)
          police.faces[q.i - 4096] = q.l;
        else if (q.i - 4096 - 64 < ACTS + HOSTS)
          castOf(q.i - 4096 - 64).look = q.l;
        break;
      }
      case MSG_DENT: {
        DentMsg q;
        pass(r, q);
        if (r.bad) break;
        gDents.d[q.i] = q.d;  // every slot has a shape of its own: there are no replays here that need old ones
        bentGen[q.i] = q.gen;
        bent[q.i] = true;
        break;
      }
      case MSG_SOUNDS:
        for (auto &q : many<Audio::Note>(r))
          if (notes.size() < 4000) notes.push_back(q);
        break;
      case MSG_EFFECTS:
        for (auto &q : many<Fx::Call>(r))
          if (calls.size() < 20000) calls.push_back(q);
        break;
      case MSG_MARKS:
        if (fx.marks.empty()) fx.marks.resize(Fx::MARKS);
        for (auto &q : many<Fx::Mark>(r)) fx.marks[fx.marked++ % Fx::MARKS] = q;
        break;
      case MSG_SPOUT:
        for (auto &q : many<GoneS>(r)) {
          fx.spout.push_back({q.p, q.t});
          if (fx.spout.size() > 12) fx.spout.erase(fx.spout.begin());
        }
        break;
      case MSG_GONE:
        for (auto &q : many<GoneS>(r))
          if (gone.size() < 20000) gone.push_back(q);
        break;
      case MSG_SPOTS:
        {
          const auto mark = [list = many<SpotS>(r)] {
            for (auto &q : list)
              if (q.i >= 0 && q.i < (int)traffic.spot.size()) traffic.spot[q.i].gone = q.t;
          };
          mapRoom.todo.empty() ? mark() : mapRoom.after(mark);  // the numbers are those after the steps that he has been told of
        }
        break;
      case MSG_TAKEN:
        for (auto &q : many<TakenS>(r))
          if (Pick *k = finds.pickOf(q.id)) k->back = q.there ? 0 : 1;  // nothing counts down here
        break;
      case MSG_FOUND:
        for (auto &q : many<TakenS>(r))
          if (q.id >= Level::OWN && places.my().tape.id.size() < 1000) places.my().found(q.id);
        break;
      case MSG_ANSWER: {
        AnswerS q;
        pass(r, q);
        if (!r.bad) building.answered(q);
        break;
      }
      case MSG_EDITED: {
        EditedS q;
        pass(r, q);
        if (r.bad) break;
        if (!gLevel.on || !building.heard(q)) r.bad = true;
        finds.follow();
        missions.follow();
        break;
      }
      case MSG_SHARED: {
        SharedS q;
        pass(r, q);
        if (r.bad) break;
        building.may = q.may, building.copies = q.copies;
        std::copy(q.held, q.held + SEATS, building.held);
        if (const std::string n = Level::plain(q.name); gLevel.on && !n.empty()) gLevel.name = n;
        break;
      }
      case MSG_BUBBLE: {
        BubbleS q;
        pass(r, q);
        if (r.bad) break;
        bubble[q.i] = q.s;
        life.npc[q.i].say = bubble[q.i].c_str();
        life.npc[q.i].sayT = q.t;
        break;
      }
      case MSG_BIG: {
        Dash::Big q{};
        pass(r, q);
        if (!r.bad) d.say(q.a, q.b, q.col, q.dur);
        break;
      }
      case MSG_LINE: {
        Dash::Line q{};
        pass(r, q);
        if (!r.bad) d.talk(q.who, q.text, q.dur);
        break;
      }
      case MSG_CHAT: {
        ChatS q;
        pass(r, q);
        if (!r.bad) chat.add(q.seat, q.who, q.text);
        break;
      }
      case MSG_WISH: {
        Viewer::Wish q{};
        pass(r, q);
        if (r.bad) break;
        if (q.on) gSeat->viewer.wantOn = q.yawOn, gSeat->viewer.turnOn = true;
        if (q.off) gSeat->viewer.wantOff = q.yawOff, gSeat->viewer.turnOff = true;
        break;
      }
      case MSG_LABEL: {
        LabelS q;
        pass(r, q);
        if (!r.bad && q.i == (int)label.size()) label.push_back(q.s);  // they come in order, and stay where they are
        break;
      }
      case MSG_TRICKS: {
        TricksS q;
        pass(r, q);
        if (r.bad) break;
        gSeat->sk8->pops = q.pops;
        gSeat->sk8->cb.names = q.names;
        gSeat->sk8->banner = q.banner;
        break;
      }
      case MSG_DASH: {
        DashS q;
        pass(r, q);
        if (r.bad) break;
        d.goalOn = q.goalOn, d.goal = q.goal, d.search = q.search, d.searchAt = q.searchAt, d.searchR = q.searchR, d.searchT = q.searchT;
        d.timer = q.timer, d.meter = q.meter, d.tipT = q.tipT, d.task = q.task, d.countName = q.countName, d.meterName = q.meterName, d.tip = q.tip;
        d.count = q.count, d.countMax = q.countMax;
        d.blips.clear();
        for (auto &b : q.blips) d.blip(b.p, b.col, b.icon, b.edge, b.name > 0 && b.name < (int)label.size() ? label[b.name].c_str() : nullptr);
        beacons.list.clear();
        for (auto &l : q.lights) beacons.list.push_back({l.p, l.r, l.col, l.arrow, ~0u});
        break;
      }
      default:
        r.bad = true;
    }
  }

  // ---- what he sees ----
  // Everything at the moment the clock shows. What is told of less often is shown a little later, so that there is always a next time to go towards.
  void show(Snap &s, float dt) {
    const double now = netNow();
    const float t = clock.step(dt, now);
    static SelfS me;
    if (!self.n) {
      gTime = t;
      s.t = t;
      return;
    }
    self.at(t, me, [](SelfS &z, const SelfS &x, const SelfS &y, float k) { mixIn(z, x, y, k); });
    gTime = t;
    me.head.to(s);
    s.t = t;
    gEnv.hour = s.hour;
    me.give();
    const vec3 eye = keys.builds ? keys.eye : me.him.p;
    auto see = [&](int kind, int i, auto &h, auto &o, auto &&where) {
      float &l = lag[slotId(kind, i)];
      const float p = h.n ? Teller::pace(kind, len(flat(where(h.v[h.n - 1]) - eye))) : 0, to = std::max(0.f, (p < 0 ? .09f : p) - .02f);
      l += clampf(to - l, -.1f * dt, .1f * dt);
      h.at(t - l, o, [](auto &z, const auto &x, const auto &y, float k) { mixIn(z, x, y, k); });
    };
    for (int i = 0; i < SEATS; i++) see(ST_MAN, i, man[i], gMen.shown[i], [](const ManS &q) { return q.pos; });
    for (int i = 0; i < NPC_ALL; i++) see(ST_NPC, i, npc[i], s.npc[i], [](const NpcS &q) { return q.p; });
    for (int i = 0; i < BIRD_N; i++) see(ST_BIRD, i, bird[i], s.bird[i], [](const BirdS &q) { return q.p; });
    for (int i = 0; i < VEH_MAX; i++) see(ST_VEH, i, veh[i], s.veh_[i], [](const VehS &q) { return q.p; });
    for (int i = 0; i < DEB_N; i++) see(ST_DEB, i, deb[i], s.deb[i], [](const DebS &q) { return q.p; });
    for (int i = 0; i < RAG_ALL; i++) see(ST_RAG, i, rag[i], s.rag[i], [](const RagS &q) { return q.k.j[0]; });
    for (int i = 0; i < FAR_N; i++) {
      see(ST_FAR, i, far[i], s.far[i], [&](const FarS &) { return eye; });
      if (s.far[i].link >= (int)life.net.link.size()) s.far[i] = FarS();  // of a map that has changed since
    }
    see(ST_LAW, 0, law, s.law, [&](const LawS &) { return eye; });
    for (int i = 0; i < TRAM_N; i++) see(ST_TRAM, i, tram[i], s.tram[i], [](const TramS &q) { return q.p; });
    auto &rec = traffic.rec[0];
    rec.clear();
    traffic.recT[0] = t;
    for (int i = 0; i < SLOT_N[ST_ROAD]; i++)
      if (road[i].n) {
        RoadS q;
        see(ST_ROAD, i, road[i], q, [](const RoadS &x) { return x.f.p; });
        if (q.on) rec.push_back(q.f);
      }
    for (int i = 0; i < ACTS + HOSTS; i++) {
      CastS q;
      see(ST_CAST, i, cast[i], q, [](const CastS &x) { return x.p; });
      CastMember &m = castOf(i);
      m.on = q.on, m.who = q.who, m.p = q.p, m.yaw = q.yaw, m.sp = q.sp, m.ph = q.ph;
    }
    places.coins.clear();
    for (int i = 0; i < Places::COINS; i++) {
      CoinS q;
      see(ST_COIN, i, coin[i], q, [](const CoinS &x) { return x.p; });
      if (q.on) places.coins.push_back({q.p, {0, 0, 0}, 0, q.t, i});
    }
    lists(s, me, dt);
    happen(t);
  }
  // The lists of the rules that cameras, HUD and ears look into.
  void lists(Snap &s, const SelfS &me, float dt) {
    auto shape = [&](int k, auto &dent, uint32_t gen) {
      if (dent >= 0) dent = (int16_t)(bent[k] && bentGen[k] == gen ? k : -1);
    };
    for (int i = 0; i < VEH_MAX; i++) {
      VehS &o = s.veh_[i];
      Vehicle &c = cars.v[i];
      if (o.kind < 0) {
        c.on = false;
        continue;
      }
      shape(i, o.dent, o.gen);
      if (!c.on || c.gen != o.gen) c = Vehicle();
      c.on = true;
      c.id = i, c.gen = o.gen, c.kind = o.kind, c.p = o.p, c.q = o.q, c.col = o.col;
      c.steer = o.steer, c.rpm = o.rpm, c.thr = o.thr, c.gear = o.gear, c.lean = o.lean, c.burn = o.burn, c.door = o.door;
      c.broken = o.broken, c.loose = o.loose, c.lights = o.lights, c.engine = o.engine, c.dent = o.dent;
      for (int k = 0; k < 4; k++) c.susp[k] = o.susp[k], c.contact[k] = true;
      c.mode = o.driver < 0 ? VM_PARKED : VM_SIM;
      c.driver = o.driver;
      if (isPlayer(o.driver)) {  // here he has the first seat himself
        const int n = o.driver - DR_PLAYER;
        c.driver = DR_PLAYER + (n == seat ? 0 : n == 0 ? seat : n);
      }
      if (i == me.him.veh) {
        c.v = me.v, c.health = me.health, c.hitT = me.hitT, c.wrecked = me.wrecked, c.siren = me.siren;
        if (o.dent >= 0)
          std::copy(gDents.d[o.dent].d, gDents.d[o.dent].d + LN, c.d);
        else
          std::fill(c.d, c.d + LN, vec3{0, 0, 0});
      }
    }
    for (int i = 0; i < DEB_N; i++) shape(VEH_MAX + i, s.deb[i].dent, (uint32_t)s.deb[i].mesh);
    for (int i = 0; i < NPC_ALL; i++) {
      auto &n = life.npc[i];
      const NpcS &o = s.npc[i];
      n.on = o.id >= 0;
      if (n.say && (n.sayT -= dt) <= 0) n.say = nullptr;
      if (!n.on) continue;
      n.p = o.p;
      if (o.look >= 0) n.look.fem = gWardrobe[o.look].fem;
    }
    for (auto &p : gSeat->sk8->pops) p.t += dt;
    auto &pops = gSeat->sk8->pops;
    pops.erase(std::remove_if(pops.begin(), pops.end(), [](const Popup &p) { return p.t > p.life; }), pops.end());
    if (gLevel.on) traffic.placed();
    traffic.nearby();
  }
  // What was to be heard and seen at a moment that has now come.
  void happen(float t) {
    while (!notes.empty() && (notes.front().t <= t || notes.front().t > t + 5)) snd.jot(notes.front()), notes.pop_front();
    while (!calls.empty() && (calls.front().t <= t || calls.front().t > t + 5)) fx.run(calls.front()), calls.pop_front();
    for (int n = 0; n < 60 && !gone.empty(); n++) {  // a few in every picture. What stands in a part of the city that is not there yet has to wait
      if (goneAt >= gone.size()) goneAt = 0;
      const GoneS q = gone[goneAt];
      if (q.t > t && q.t < t + 5) {
        goneAt++;
        continue;
      }
      if (len(flat(q.p - gSeat->hero.p)) > 400 || !tileReady(q.p)) {
        goneAt++;
        continue;
      }
      W.breakAt(q.p);
      gone[goneAt] = gone.back();
      gone.pop_back();
    }
  }
};
static Guest guest;

// The player in front of this screen says something to all the others. False: he has just said so much that this has to wait.
static bool speak(const std::string &s) {
  static Pace pace;
  const std::string text = plainText(s, Chat::LONGEST);
  if (text.empty()) return true;
  if (!pace.may(netNow(), 4)) return false;
  if (gGuest)
    guest.say(text);
  else if (host.on)
    host.spread(0, text);
  return true;
}
