static void lawHit(int i, vec3 at, vec3 dv, float dmg);  // an officer or gangster is struck: see the police module
// What the crowd knows about one player and keeps for him.
struct Circle {
  vec3 me{1e6f, 0, 1e6f}, mv, seenAt{1e6f, 0, 1e6f}, poolAt{1e6f, 0, 1e6f};  // where he is and how he moves; where the sites and the walks were last listed
  float spd = 0, rIn = 60, rOut = 130, wantIn = 30, wantFar = 100, share = 1;  // rIn: people live within, rOut: figures within. share: so much of what he
                                                                               // wants he gets, because there are others
  std::vector<std::pair<float, int>> pool;                                     // running length of the walks near him
  int count = 0, figs = 0;
  bool wasBailed = false;
  vec3 nestAt{1e6f, 0, 1e6f};  // where he was when places were last chosen for his pigeons
  uint32_t nestFor = 0;         // and for which flocks of the level: flockSum()
};
// The members of Circle are those of the player whom the crowd is dealing with at the moment: turnTo() changes that. Outside step() it is the first.
struct Life : Circle {
  enum Mode {
    M_WALK,
    M_GO,
    M_ACT,
    M_SIT,
    M_STAND,
    M_FLEE,
    M_COWER,
    M_GAWK,
    M_FIGHT,
    M_DIVE,
    M_DOWN,
    M_CHASE,
    M_HANDS,
    M_PUPPET
  };  // GO: heading for a spot to do something; ACT: doing it. STAND: has a place of his own. CHASE: after the car that was taken from him. PUPPET: another
      // module moves this one
  enum Act {
    AC_NONE,
    AC_SHOP,
    AC_TEXT,
    AC_CALL,
    AC_BOOTH,
    AC_SMOKE,
    AC_PAPER,
    AC_PHOTO,
    AC_CHAT,
    AC_HAIL,
    AC_BUY,
    AC_VEND,
    AC_BUS,
    AC_NOD,
    AC_DANCE,
    AC_WATCH,
    AC_COPS,
    AC_MAP,
    AC_REST
  };
  struct Npc {
    bool on = false;
    int id = 0;
    vec3 p, v;
    float yaw = 0, want = 1.3f, sp = 0, phase = 0, react = 0, sayT = 0;
    const char *say = nullptr;
    Look look;
    int rag = -1;
    int pal = -1, mode = M_WALK, act = AC_NONE, lk = -1, link = -1, next = -1, mate = -1, site = -1, post = -1, edit = 0, nth = 0, car = -1, hold = HD_NONE, kit = 0, by = DR_PLAYER,
        pose = PK_NONE;
    bool lead = true, jog = false, fan = false, tourist = false, vendor = false, jay = false, puppet = false, mood = false;
    const Lines *lines = nullptr;  // lk: his clothes in gWardrobe. lead: of a pair, the one who picks the way. pal: who sits next to him. edit, nth: the group of a level that he belongs to, 0: none. by: who floored him.
                                   // mood: gets up angry. lines: what he will say when it sinks in. pose: for a puppet
    float lat = 0, t = 0, think = 0, stopT = 20, stun = 0, cool = 0, hp = 1, cheer = 0, clap = 0, phone = 0, talk = 0, gaze = 0, hype = 0, hypeT = 0,
          guts = .5f, stuck = 0, limp = 0, a = 0, b = 0, face = 0, bite = 0, eyeT = 0, dread = 0, downT = 0, fuss = 0, slow = 1, petYaw = 0, petPh = 0,
          petV = 0, gy = 0;
    vec3 dir{1, 0, 0}, goal, home, slide, from, eye, pet,
        was;  // t: seconds left, or since it began. dread: until fear takes over, fuss: how long it then lasts, from: of what. eye: what he looks at for eyeT
              // seconds. guts: 0 timid .. 1 brave. was: where he stood when last checked for progress. gy: the floor under him
  };
  struct Site {
    int kind;
    vec3 p;
    float yaw;
    int who = -1;
    float cool = 0;
  };  // a place to do something: see survey()
  enum SiteKind {
    ST_SEAT,
    ST_PICNIC,
    ST_BOOTH,
    ST_VEND,
    ST_COUNTER,
    ST_NEWS,
    ST_BUS,
    ST_BUSSEAT,
    ST_LEDGE
  };  // LEDGE: a wall or a rim that skaters use as well
  struct Bird {
    vec3 p, v, home, tgt;
    float yaw = 0, flap = 0, t = 0, fly = 0, peck = 0, pt = 0, scare = -1, top = 0, low = 0;
    int st = 0, of = 0, next = -1, flock = 0;
  };  // st: -1 none, 0 on the ground, 1 in the air. of: whose flock it belongs to, by seat. next: whom it will go to as soon as nobody sees it. flock: the edit of the level that put it here, 0: none
  Ragdoll rag[RAG_N];
  int ragOf[RAG_N];
  Npc npc[NPC_ALL];
  Bird bird[BIRD_N];
  Rng r{4242};
  WalkNet net;
  std::vector<Site> sites;
  Circle others[SEATS];
  int whose = 0;
  bool fell[SEATS] = {};  // who has come off his board and lies there: set by the game loop before step()
  int ranInto[SEATS];      // step() writes here whom each player ran into, or -1
  int ids = 0;
  long tick = 0;
  uint32_t keepers = 1;  // the players who have a flock, a bit for each: those who stand together share one
  float hitT[NPC_N] = {}, hushT = 0, fightT = 0, gawkT = 0, calling = 0, wingT = -9;
  int seenVer = -1;
  const char *heard[32] = {};
  int heardAt = 0;
  struct Call {
    vec3 p;
    float t;
  };
  std::vector<Call> calls;  // people who got through to the police: where the trouble was, and when (gTime). The police module empties it

  template <class T>
  struct Span {
    T *b, *e;
    T *begin() const { return b; }
    T *end() const { return e; }
  };
  Span<Npc> folk() { return {npc, npc + NPC_N}; }
  Span<const Npc> folk() const { return {npc, npc + NPC_N}; }  // passers-by only: the slots behind them mirror the police module's people
  void turnTo(int k) {
    if (k == whose) return;
    others[whose] = std::move(static_cast<Circle &>(*this));
    static_cast<Circle &>(*this) = std::move(others[k]);
    whose = k;
  }
  bool beyond(vec3 p, float R) const {  // further than R from every player
    if (gTaken == 1) return len(p - me) > R;
    for (const Seat &s : seats())
      if (len(p - s.hero.p) <= R) return false;
    return true;
  }
  // The walks are others now. Those who play a part in a job stay, and everybody does if only the ground has moved; else the streets fill anew.
  // False if the walks have the numbers they had.
  bool relay() {
    const WalkNet was = std::move(net);
    net = WalkNet();
    net.build();
    bool same = was.link.size() == net.link.size();
    for (size_t i = 0; i < net.link.size() && same; i++) same = was.link[i].a == net.link[i].a && was.link[i].b == net.link[i].b;
    seenVer = -1;
    if (same) return false;
    for (int i = 0; i < NPC_N; i++) {
      if (!npc[i].on) continue;
      if (npc[i].mode != M_PUPPET) drop(i);
      npc[i].link = npc[i].next = npc[i].site = -1;
    }
    for (Fig &f : fig) f = Fig();
    sites.clear();
    for (Circle &c : others) c = Circle();
    static_cast<Circle &>(*this) = Circle();  // he has come from far away, so to speak
    return true;
  }
  void init() {
    for (int &i : ragOf) i = -1;
    net.build();
    nestAt = me;
    for (Bird &b : bird) b.st = -1;
  }

