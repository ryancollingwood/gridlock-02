// ---- messages ----
static const int NET_VERSION = 25, NET_PORT = 27202;  // also rejects Windows peers with the old order of street-prop draws
static const uint32_t NET_MAGIC = 0x32304447;        // "GD02"
enum NetMsg : uint8_t {
  MSG_HELLO, MSG_WELCOME, MSG_SORRY, MSG_NAMES, MSG_LOOK, MSG_DENT,
  MSG_SOUNDS, MSG_EFFECTS, MSG_MARKS, MSG_GONE, MSG_SPOUT, MSG_DASH, MSG_BIG, MSG_LINE, MSG_WISH, MSG_LABEL,
  MSG_SPOTS, MSG_TRICKS, MSG_BUBBLE,
  MSG_SAY, MSG_CHAT,  // a guest says something; somebody has said something
  MSG_TAKEN,          // what lies about has been taken, or is there again
  // Building together: a guest wants something, is answered; some things are different now; who may and who holds what. What a guest brings along that he has
  // found and earned in this level before, and what else of it he has found.
  MSG_EDIT, MSG_ANSWER, MSG_EDITED, MSG_SHARED, MSG_MINE, MSG_FOUND,
  // A map that somebody has made: a part of its file, a step that changes it, and what MapRoom::sum has to be now.
  MSG_MAP, MSG_STEP, MSG_LAND
};
enum Sorry { SORRY_VERSION, SORRY_CITY, SORRY_FULL, SORRY_BUSY, SORRY_MAP };
static const int LOOKS = 4096 + 64 + CAST_N;  // clothes by number: the wardrobe of the passers-by, the faces of the police, the cast

struct HelloS {
  uint32_t magic = NET_MAGIC, world = 0;
  int version = NET_VERSION, city = 0;
  std::string name;
  long cash = 0;
  float armor = 0;
  int weapon = 0, guns = 1, ammo[WP_N] = {};
  Big score = 0, best = 0;
  uint64_t tapes = 0, jumps = 0;  // what he owns and has done, from his own saved game
  uint32_t beaten = 0;
  uint64_t map = 0;  // which map he has, if somebody has made it
};
template <class IO>
static void pass(IO &io, HelloS &h) {  // the first fields stay as they are for ever, so that any two versions can tell each other apart
  io.whole(h.magic, 4);
  io.whole(h.version, 2, 0, 32767);
  io.whole(h.city, 1, 0, 100);
  io.whole(h.world, 4);
  io.text(h.name, 16);
  io.whole(h.cash, 8, 0, 999999999);
  io.num(h.armor, 0, 1);
  io.whole(h.weapon, 1, 0, WP_N - 1);
  io.whole(h.guns, 1, 0, (1 << WP_N) - 1);
  for (int &a : h.ammo) io.whole(a, 2, 0, 999);
  io.whole(h.score, 8, 0, 1000000000000);
  io.whole(h.best, 8, 0, 1000000000000);
  io.whole(h.tapes, 8);
  io.whole(h.jumps, 4);
  io.whole(h.beaten, 1, 0, (1 << SPOT_N) - 1);
  io.whole(h.map, 8);
}
struct MapPartS {
  static const int MOST = 60000, PARTS = MapFile::SIZE / MOST + 1;
  uint64_t id = 0;
  int part = 0, parts = 1;
  std::string bytes;
};
template <class IO>
static void pass(IO &io, MapPartS &q) {
  io.whole(q.id, 8);
  io.whole(q.part, 2, 0, MapPartS::PARTS - 1);
  io.whole(q.parts, 2, 1, MapPartS::PARTS);
  io.raw(q.bytes, MapPartS::MOST);
}
struct SayS {
  std::string text;
};
template <class IO>
static void pass(IO &io, SayS &s) {
  io.text(s.text, Chat::LONGEST);
}
struct ChatS {
  int seat = 0;  // the host knows who it was: a guest is not asked
  std::string who, text;
};
template <class IO>
static void pass(IO &io, ChatS &c) {
  io.whole(c.seat, 1, 0, SEATS - 1);
  io.text(c.who, 16);
  io.text(c.text, Chat::LONGEST);
}
// How often somebody may speak: so many times in ten seconds.
struct Pace {
  std::deque<double> at;
  bool may(double now, size_t most) {
    while (!at.empty() && now - at.front() > 10) at.pop_front();
    if (at.size() >= most) return false;
    at.push_back(now);
    return true;
  }
};
struct WelcomeS {
  uint64_t key = 0;
  int seat = 1;
  float t = 0;
  vec3 p;
  uint64_t level = 0;  // the one that this city has, or 0
  std::string name;
};
template <class IO>
static void pass(IO &io, WelcomeS &w) {
  io.whole(w.key, 8);
  io.whole(w.seat, 1, 1, SEATS - 1);
  io.real(w.t);
  place(io, w.p);
  io.whole(w.level, 8);
  io.text(w.name, 32);
}
template <class IO>
static void pass(IO &io, Look &l) {
  for (vec3 *c : {&l.skin, &l.top, &l.pants, &l.shoe, &l.hair, &l.hat, &l.bagC, &l.top2, &l.sole, &l.trim}) colour(io, *c);
  io.whole(l.hatT, 1, 0, 8);  // the last of each kind there is: see Look. The picture looks some of them up in lists
  io.whole(l.topT, 1, 0, 6);
  io.whole(l.hairT, 1, 0, 9);
  io.whole(l.bag, 1, 0, 4);
  io.whole(l.shoeT, 1, 0, 2);
  io.whole(l.beard, 1, 0, 3);
  io.whole(l.hold, 1, 0, 2);
  io.whole(l.wear, 2, 0, 32767);
  for (float *f : {&l.baggy, &l.bulk, &l.belly}) io.num(*f, 0, 4);
  io.num(l.scale, .5f, 1.5f);  // never 0: the length of a step is divided by it
  for (bool *b : {&l.longS, &l.fem, &l.skirt, &l.stripes, &l.open, &l.glasses, &l.phones, &l.capBack, &l.hero}) io.flag(*b);
}
template <class IO>
static void pass(IO &io, Dent &d) {
  for (vec3 &v : d.d) arrow(io, v, 4);
}
template <class IO>
static void pass(IO &io, Audio::Note &q) {
  io.real(q.t);
  place(io, q.p);
  io.num(q.vol, 0, 8);
  io.num(q.pan, -1, 1);
  io.num(q.pitch, 0, 8);
  io.whole(q.sfx, 2, 0, SX_N - 1);
  io.whole(q.where, 1, 0, Audio::AT_SCREEN);
}
template <class IO>
static void pass(IO &io, Fx::Call &q) {
  io.real(q.t);
  io.whole(q.what, 1, 0, Fx::A_WAKE);
  io.whole(q.n, 2, 0, 400);
  io.whole(q.kind, 1, 0, Fx::CRUMBS);
  io.whole(q.seed, 4);
  place(io, q.a);
  arrow(io, q.b, 128);
  colour(io, q.c);
  for (float *f : {&q.x, &q.y, &q.z, &q.w, &q.u}) io.num(*f, -64, 64);
}
template <class IO>
static void pass(IO &io, Fx::Mark &m) {
  io.whole(m.kind, 1, 0, 4);
  io.flag(m.disc);
  place(io, m.a);
  beside(io, m.b, m.a);
  arrow(io, m.sa, 16);
  arrow(io, m.sb, 16);  // of litter it is the colour
  io.num(m.ka, 0, 4);
  io.num(m.kb, 0, 4);
  io.real(m.t);
}
// Something that is no longer where it was: a thing knocked over, a parked car driven away, a hydrant that spouts.
struct GoneS {
  vec3 p;
  float t = 0;
};
template <class IO>
static void pass(IO &io, GoneS &g) {
  place(io, g.p);
  io.real(g.t);
}
struct SpotS {
  int i = 0;
  float t = 0;
};
template <class IO>
static void pass(IO &io, SpotS &g) {
  io.whole(g.i, 3);
  io.real(g.t);
}
struct TakenS {  // one of Finds::pick, by its permanent number
  int id = 0;
  bool there = false;
};
template <class IO>
static void pass(IO &io, TakenS &g) {
  io.whole(g.id, 4, 0, 1 << 30);
  io.flag(g.there);
}
struct LabelS {
  int i = 0;
  std::string s;
};
template <class IO>
static void pass(IO &io, LabelS &l) {
  io.whole(l.i, 2, 0, 4095);
  io.text(l.s, 80);
}
struct LookS {
  int i = 0;
  Look l;
};
template <class IO>
static void pass(IO &io, LookS &l) {
  io.whole(l.i, 2, 0, LOOKS - 1);
  pass(io, l.l);
}
struct DentMsg {
  int i = 0;  // a slot of Snap::veh_, or after those one of Snap::deb
  uint32_t gen = 0;
  Dent d;
};
template <class IO>
static void pass(IO &io, DentMsg &q) {
  io.whole(q.i, 2, 0, VEH_MAX + DEB_N - 1);
  io.whole(q.gen, 4);
  pass(io, q.d);
}
struct BubbleS {
  int i = 0;
  float t = 0;
  std::string s;
};
template <class IO>
static void pass(IO &io, BubbleS &q) {
  io.whole(q.i, 2, 0, NPC_ALL - 1);
  io.num(q.t, 0, 16);
  io.text(q.s, 160);
}
template <class IO>
static void pass(IO &io, Dash::Big &b) {
  io.text(b.a, 80);
  io.text(b.b, 200);
  io.whole(b.col, 3);
  io.num(b.dur, 0, 16);
}
template <class IO>
static void pass(IO &io, Dash::Line &l) {
  io.text(l.who, 40);
  io.text(l.text, 400);
  io.num(l.dur, 0, 32);
}
template <class IO>
static void pass(IO &io, Viewer::Wish &w) {
  io.flag(w.on);
  io.flag(w.off);
  angle(io, w.yawOn);
  angle(io, w.yawOff);
}
// Everything on the HUD that is a state. Names of blips are sent once each and then go by number. The pin on the map is everybody's own.
struct DashS {
  struct B {
    vec3 p;
    unsigned col = 0;
    int icon = 0, name = 0;
    bool edge = false;
  };
  struct L {
    vec3 p, col;
    float r = 0;
    bool arrow = false;
  };
  bool goalOn = false, search = false;
  vec3 goal, searchAt;
  float searchR = 0, searchT = 0, timer = -1, meter = -1, tipT = 0;
  std::string task, countName, meterName, tip;
  int count = 0, countMax = 0;
  std::vector<B> blips;
  std::vector<L> lights;
};
template <class IO, class T>
static void list(IO &io, std::vector<T> &v, size_t most, size_t least) {  // least: bytes that each takes at the very least
  size_t n = std::min(v.size(), most);
  io.whole(n, 2, 0, (int64_t)most);
  if (IO::READS) {
    if (io.bad || n * least > ((Reader &)io).left()) {
      io.bad = true;
      n = 0;
    }
    v.assign(n, T());
  }
  for (size_t i = 0; i < n && !io.bad; i++) pass(io, v[i]);
}
template <class IO>
static void pass(IO &io, DashS::B &b) {
  place(io, b.p);
  io.whole(b.col, 3);
  io.whole(b.icon, 1, 0, BI_SKATE);
  io.whole(b.name, 2, 0, 4095);
  io.flag(b.edge);
}
template <class IO>
static void pass(IO &io, DashS::L &b) {
  place(io, b.p);
  colour(io, b.col);
  io.num(b.r, 0, 64);
  io.flag(b.arrow);
}
template <class IO>
static void pass(IO &io, DashS &d) {
  io.flag(d.goalOn);
  place(io, d.goal);
  io.flag(d.search);
  place(io, d.searchAt);
  io.num(d.searchR, 0, 4000);
  io.num(d.searchT, 0, 1);
  io.num(d.timer, -1, 6000);
  io.num(d.meter, -1, 1);
  io.num(d.tipT, 0, 64);
  for (std::string *s : {&d.task, &d.countName, &d.meterName, &d.tip}) io.text(*s, 300);
  io.whole(d.count, 4);
  io.whole(d.countMax, 4);
  list(io, d.blips, 200, 16);
  list(io, d.lights, 60, 18);
}
// The words about tricks: what floats up, the banner and the names in the combo.
struct TricksS {
  std::vector<Popup> pops;
  std::vector<std::string> names;
  std::string banner;
};
template <class IO>
static void pass(IO &io, std::string &s) {
  io.text(s, 80);
}
template <class IO>
static void pass(IO &io, Popup &p) {
  io.text(p.s, 80);
  io.num(p.t, 0, 16);
  io.num(p.life, 0, 16);
  for (float *f : {&p.col.x, &p.col.y, &p.col.z, &p.col.w}) io.num(*f, 0, 4);
  io.num(p.size, 0, 200);
}
template <class IO>
static void pass(IO &io, TricksS &q) {
  list(io, q.pops, 12, 16);
  list(io, q.names, 64, 2);
  io.text(q.banner, 80);
}
template <class T>
static std::vector<uint8_t> packed(T &x) {
  Writer w;
  pass(w, x);
  return std::move(w.b);
}
// Both sides must have built the same city: lanes, parked cars and paths are named by their numbers.
static uint32_t worldSum() {
  uint32_t h = 2166136261u;
  auto in = [&](uint32_t v) {
    for (int i = 0; i < 4; i++) h = (h ^ (v >> 8 * i & 255)) * 16777619u;
  };
  for (size_t v : {gMap.lane.size(), gMap.node.size(), life.net.link.size(), traffic.spot.size(), (size_t)VK_N, (size_t)SX_N, (size_t)SLOTS}) in((uint32_t)v);
  for (auto &s : traffic.spot) in((uint32_t)s.kind << 16 ^ (uint32_t)(int)floorf(s.p.x * 4) ^ (uint32_t)(int)floorf(s.p.z * 4) << 8);
  return h;
}
