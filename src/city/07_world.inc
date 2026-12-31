// ---- the loaded city ---------------------------------------------------------
struct TileArt;
enum TileKind { TK_BLOCK, TK_SHORE, TK_EAST, TK_PARK, TK_EDGE_N, TK_EDGE_S, TK_BRIDGE, TK_JERSEY, TK_WATER, TK_MEL, TK_EDIT };
struct Tile {
  enum State { EMPTY, QUEUED, BUILT, LIVE };
  int id = 0;
  TileKind kind = TK_BLOCK;
  int a = 0, b = 0;
  float x0 = 0, x1 = 0, z0 = 0, z1 = 0;
  std::atomic<int> state{EMPTY};  // a, b: which block, street or cell of its kind
  std::unique_ptr<TileArt> art;  // how it looks
  int sol0 = 0, nsol = 0, rail0 = 0, nrail = 0, prop0 = 0, nprop = 0;
  // What a level changes here. For TK_EDIT, a square of Level::TILE metres, all that it adds; for other tiles the props that are to be left out, and changed
  // buildings. Only the main
  // thread touches plan; made is what the tile is built from, and stays as it is meanwhile. want and got count their changes: when they differ, a new one is
  // built aside as `next` and exchanged for this one.
  std::vector<Edit> plan, made;
  int want = 0, got = 0, farGot = 0;
  int houses = 0, housesGot = 0, housesFar = 0;  // the same count for changed buildings alone, which can be seen from afar: a new distant look for them as well
  int skin = 0;        // the same count without decals: they lie on the surfaces of a tile and are none
  bool aside = false;  // it is built only for its surfaces: see Walls
  std::vector<int> hid;  // those of made that have found what they are to hide, or to stick to
  std::unique_ptr<Tile> next;
  std::vector<Emitter> emit;
  vec4 fountain{0, 0, 0, 0};
  float d = 0, show = 0, swap = -9;
  bool bare = false;  // d: metres to the nearest player, show: to the one at this screen; bare: solid, but its picture is not on the graphics chip
  bool going = false;  // swap: when its near and far looks last changed places; going: on the way back to the far one
  Tile();
  ~Tile();
  float dist(vec3 p) const {
    float dx = std::max({x0 - p.x, 0.f, p.x - x1}), dz = std::max({z0 - p.z, 0.f, p.z - z1});
    return sqrtf(dx * dx + dz * dz);
  }
};
// Hands out runs of consecutive slots, so indices into the shared arrays stay valid while a tile is loaded.
struct Slots {
  std::vector<std::pair<int, int>> gap;
  int top = 0;
  int take(int n) {
    if (n <= 0) return 0;
    for (auto &g : gap)
      if (g.second >= n) {
        int a = g.first;
        g.first += n;
        g.second -= n;
        return a;
      }
    int a = top;
    top += n;
    return a;
  }
  void give(int a, int n) {
    if (n <= 0) return;
    gap.push_back({a, n});
    std::sort(gap.begin(), gap.end());
    std::vector<std::pair<int, int>> o;
    for (auto &g : gap) {
      if (!g.second) continue;
      if (!o.empty() && o.back().first + o.back().second == g.first)
        o.back().second += g.second;
      else
        o.push_back(g);
    }
    if (!o.empty() && o.back().first + o.back().second == top) {
      top = o.back().first;
      o.pop_back();
    }
    gap.swap(o);
  }
};

struct World {
  static constexpr float GC = 8, PAD = 1.3f, NEAR_R = 150, DROP_R = 230, SWAP = .7f, SAME = .03f;
  static const int GX = 512, GZ = 340;  // collision cells; NEAR_R: tiles closer than this are built in full, and dropped beyond DROP_R; SWAP: seconds in which
                                        // one look melts into the other; SAME: things of one kind closer than this are the same one
  std::vector<Solid> sol;
  std::vector<Rail> rails;
  std::vector<Prop> props;
  std::vector<Emitter> emit;
  Slots sSol, sRail, sProp;
  std::vector<std::vector<int>> cell, rcell;
  mutable std::vector<uint32_t> mark;
  mutable uint32_t stamp = 0;
  std::vector<std::unique_ptr<Tile>> tile;
  vec3 fountain{-17, 0, 18.5f};
  float fountainR = 3.7f, fountainY = .42f;
  size_t cityEmits = 0;       // so many of emit are the city's; those of the level come after them
  std::vector<Edit> ambient;  // every ED_AMBIENT of the level, for whoever runs what is no effect
  int ambients = 0;           // changes whenever that does
  std::vector<Edit> areas;    // those of them that make the streets around them busier or quieter
  // How busy the streets are at p because of the level, 1: as always. A place in several areas has all of them.
  float busy(vec3 p) const {
    float k = 1;
    for (const Edit &e : areas)
      if (const float d = len(flat(e.p - p)); d < e.radius && fabsf(e.p.y - p.y) < 25 && openAt(e.from, e.to, gEnv.hour))
        k *= lerp(1.f, (float)e.amount * .01f, smooth(e.radius, e.radius * .7f, d));
    return std::min(k, 4.f);
  }
  Edit held;                  // the effect that somebody at this screen has in his hand shows, too: heldOn. The one that it is in the level does not meanwhile
  bool heldOn = false;
  int version = 0;
  int live = 0;  // version changes whenever the loaded set does

  // ---- queries. Indices into sol, rails and props stay valid while their tile is loaded ----
  static int cx(float x) { return std::max(0, std::min(GX - 1, (int)floorf((x + 2060) / GC))); }
  static int cz(float z) { return std::max(0, std::min(GZ - 1, (int)floorf((z + 1480) / GC))); }
  // Calls fn(index, solid) for every solid whose footprint may come within r of (x, z); fn returns true to stop.
  template <class F>
  void near(float x, float z, float r, F &&fn) const {
    if (r <= PAD) {
      for (int i : cell[cz(z) * GX + cx(x)])
        if (fn(i, sol[i])) return;
      return;
    }
    stamp++;
    int a0 = cx(x - r), a1 = cx(x + r), b0 = cz(z - r), b1 = cz(z + r);
    for (int b = b0; b <= b1; b++)
      for (int a = a0; a <= a1; a++)
        for (int i : cell[b * GX + a])
          if (mark[i] != stamp) {
            mark[i] = stamp;
            if (fn(i, sol[i])) return;
          }
  }
  template <class F>
  void railsNear(float x, float z, float r, F &&fn) const {  // fn(index, rail)
    std::vector<int> seen;
    int a0 = cx(x - r), a1 = cx(x + r), b0 = cz(z - r), b1 = cz(z + r);
    for (int b = b0; b <= b1; b++)
      for (int a = a0; a <= a1; a++)
        for (int i : rcell[b * GX + a])
          if (std::find(seen.begin(), seen.end(), i) == seen.end()) {
            seen.push_back(i);
            fn(i, rails[i]);
          }
  }
  std::vector<int> list(vec3 p, float r) const {
    std::vector<int> o;
    near(p.x, p.z, r, [&](int i, const Solid &) {
      o.push_back(i);
      return false;
    });
    return o;
  }
  std::vector<int> railList(vec3 p, float r) const {
    std::vector<int> o;
    railsNear(p.x, p.z, r, [&](int i, const Rail &) { o.push_back(i); });
    return o;
  }
  // The highest surface at (x, z) that is not above yMax; the land itself when nothing stands there.
  Ground ground(float x, float z, float yMax) const {
    if (cellLand()) return groundMel(x, z, yMax);
    Ground g{terrainY(x, z), terrainN(x, z), inPark(x, z) ? ParkPlan::surface(x, z) : terrainFlat(x, z) ? SF_ASPHALT : SF_DIRT, -1};
    for (int i : cell[cz(z) * GX + cx(x)]) {
      const Solid &s = sol[i];
      float u, v;
      if (!s.local(x, z, u, v)) continue;
      float sl, y = s.top(u, v, &sl);
      if (y <= yMax && y > g.y && !cone(s)) {
        g.y = y;
        g.surf = s.surf;
        g.id = i;
        g.n = s.normal(sl);
      }
    }
    return g;
  }
  Ground groundMel(float x, float z, float yMax) const {  // the same for Melbourne, whose bridge deck is a second layer of land
    const CellMap &l = cellMap();
    const float d = l.deck(x, z);
    const bool up = d > -100 && d <= yMax;
    auto h = [&](float a, float b) {
      const float q = up ? l.deck(a, b) : -1e9f;
      return q > -100 ? q : up ? d : l.land(a, b);
    };
    const float e = .4f;
    Ground g{up ? d : l.land(x, z), norm(vec3{h(x - e, z) - h(x + e, z), 2 * e, h(x, z - e) - h(x, z + e)}), SF_ASPHALT, -1};
    const bool roof = up && l.roofAt(l.cx(x), l.cz(z));
    if (!up || roof) {
      static const uint8_t S[] = {SF_CONCRETE, SF_ASPHALT, SF_CONCRETE, SF_CONCRETE, SF_GRASS, SF_DIRT, SF_DIRT, SF_ASPHALT, SF_CONCRETE};
      g.surf = S[roof ? l.deckCover(l.cx(x), l.cz(z)) : l.cover(x, z)];
    } else if (l.deckCover(l.cx(x), l.cz(z)) == MC_WALK)
      g.surf = SF_CONCRETE;
    for (int i : cell[cz(z) * GX + cx(x)]) {
      const Solid &s = sol[i];
      float u, v, sl, y;
      if (!s.local(x, z, u, v) || (y = s.top(u, v, &sl)) > yMax || y <= g.y || cone(s)) continue;
      g.y = y;
      g.surf = s.surf;
      g.id = i;
      g.n = s.normal(sl);
    }
    return g;
  }
  // Whether the deck of a bridge is in the way of a body at p: too high to step on and too low to pass under. It is no solid, so collide() does not know it.
  bool lowDeck(vec3 p, float step, float height) const {
    if (!cellLand()) return false;
    const float d = cellMap().deck(p.x, p.z);
    return d > p.y + step && d - CellMap::DECK < p.y + height;
  }
  bool cone(const Solid &s) const {
    return s.prop >= 0 && props[s.prop].kind == PR_CONE;
  }  // only cars feel traffic cones; whoever walks or rolls into one kicks it over
  // Push a vertical capsule out of anything taller than a step. Returns the summed push direction. r up to 1.3 m.
  bool collide(vec3 &p, float r, float step, float height, vec3 &nOut, int ignore = -1, int *who = nullptr) const {
    bool hit = false;
    nOut = {0, 0, 0};
    for (int i : cell[cz(p.z) * GX + cx(p.x)]) {
      const Solid &s = sol[i];
      if (i == ignore || s.y0 > p.y + height || cone(s)) continue;
      float u, v;
      if (!s.local(p.x, p.z, u, v, r) || s.over(u, v) <= p.y + step) continue;
      vec2 w;
      if (!(s.t == SOL_ROOF ? s.out(p, r, w) : s.push(p.x, p.z, r, w))) continue;
      vec3 q{w.x, 0, w.y};
      p += q;
      nOut += q;
      hit = true;
      if (who) *who = i;
    }
    if (hit) nOut = norm(nOut);
    return hit;
  }
  float ray(vec3 o, vec3 d, float maxT, bool all = false,
            int *who = nullptr) const {  // distance to the first solid along a ray; thin things only when all is set. The land is not included
    float best = maxT;
    stamp++;
    float hx = fabsf(d.x) > 1e-6f ? GC / fabsf(d.x) : 1e9f, hz = fabsf(d.z) > 1e-6f ? GC / fabsf(d.z) : 1e9f;
    int a = cx(o.x), b = cz(o.z);
    float gx = (o.x + 2060) / GC, gz = (o.z + 1480) / GC, tx = d.x > 0 ? (floorf(gx) + 1 - gx) * hx : (gx - floorf(gx)) * hx,
          tz = d.z > 0 ? (floorf(gz) + 1 - gz) * hz : (gz - floorf(gz)) * hz, t = 0;
    for (int guard = 0; guard < 1200; guard++) {
      for (int i : cell[b * GX + a])
        if (mark[i] != stamp) {
          mark[i] = stamp;
          const Solid &s = sol[i];
          if ((s.thin && !all) || s.yb < s.y0) continue;
          float h = s.hit(o, d, best);
          if (h < best) {
            best = h;
            if (who) *who = i;
          }
        }
      t = std::min(tx, tz);
      if (t > best) break;
      if (tx < tz) {
        a += d.x > 0 ? 1 : -1;
        tx += hx;
      } else {
        b += d.z > 0 ? 1 : -1;
        tz += hz;
      }
      if (a < 0 || b < 0 || a >= GX || b >= GZ) break;
    }
    return best;
  }
  // As ray, but the land counts too.
  float sight(vec3 o, vec3 d, float maxT, bool all = false) const {
    float t = ray(o, d, maxT, all);
    if (d.y > -.02f && terrainFlat(o.x, o.z) && terrainFlat(o.x + d.x * t, o.z + d.z * t)) return t;
    const float step = std::max(.5f, t / 40);
    for (float s = 0; s < t; s += step) {
      vec3 p = o + d * s;
      // The roof of a tunnel is thinner than such a step. Bridges are only met by chance, as ever: everybody who looks for somebody depends on it.
      if (cellLand() && s > 0)
        for (float k = s - step; k < s; k += .4f) {
          const vec3 q = o + d * k;
          if (const CellMap &l = cellMap(); l.roofAt(l.cx(q.x), l.cz(q.z)))
            if (const float y = l.deck(q.x, q.z); q.y < y && q.y > y - 1) return k;
        }
      if (p.y < terrainY(p.x, p.z)) return s;
      if (cellLand())
        if (const float q = cellMap().deck(p.x, p.z); p.y < q && p.y > q - 1) return s;
    }
    return t;
  }
  bool clear(vec3 a, vec3 b) const {
    vec3 e = b - a;
    float L = len(e);
    return L < .01f || ray(a, e / L, L) >= L - .02f;
  }

  // ---- props ----
  struct Gone {
    vec3 p;
    float t;
  };
  std::vector<Gone> gone;  // everything that has been knocked over, for guests
  // Takes a broken prop out of the world; whoever knocked it down spawns the flying piece.
  void breakProp(int i) {
    if (props[i].broken) return;
    if (gone.size() < 100000) gone.push_back({props[i].p, gTime});
    fell(i, gTime);
  }
  void fell(int i, float at) {
    Prop &q = props[i];
    q.broken = true;
    q.brokenAt = at;
    for (int k = 0; k < q.nsol; k++) {
      Solid &s = sol[q.sol0 + k];
      s.y0 = 1e6f;
      s.ya = s.yb = -1e6f;
    }
    for (int k = 0; k < q.nrail; k++)
      for (auto &p : rails[q.rail0 + k].p) p.y = -1e6f;
  }
  // The same for whatever stands at p, for guests, who know it by its place.
  void breakAt(vec3 p) {
    for (int i = 0; i < (int)props.size(); i++)
      if (!props[i].broken && len(props[i].p - p) < .02f) return breakProp(i);
  }
  // Puts a solid of its own into the world, for good: it belongs to no tile. Returns its index.
  int add(const Solid &s) {
    int i = sSol.take(1);
    if (sSol.top > (int)sol.size()) sol.resize(sSol.top);
    mark.resize(sol.size(), 0);
    sol[i] = s;
    vec2 q = s.reach();
    for (int b = cz(s.cz - q.y - PAD); b <= cz(s.cz + q.y + PAD); b++)
      for (int a = cx(s.cx - q.x - PAD); a <= cx(s.cx + q.x + PAD); a++) cell[b * GX + a].push_back(i);
    return i;
  }
  void remove(int i) {  // one that add() has put there
    const vec2 q = sol[i].reach();
    for (int b = cz(sol[i].cz - q.y - PAD); b <= cz(sol[i].cz + q.y + PAD); b++)
      for (int a = cx(sol[i].cx - q.x - PAD); a <= cx(sol[i].cx + q.x + PAD); a++) {
        auto &c = cell[b * GX + a];
        c.erase(std::remove(c.begin(), c.end(), i), c.end());
      }
    sSol.give(i, 1);
  }
  // Moves a solid that add() has put there.
  void shift(int i, const Solid &s) {
    struct Span {
      int a0, a1, b0, b1;
    };
    auto span = [](const Solid &o) {
      const vec2 q = o.reach();
      return Span{cx(o.cx - q.x - PAD), cx(o.cx + q.x + PAD), cz(o.cz - q.y - PAD), cz(o.cz + q.y + PAD)};
    };
    const Span o = span(sol[i]), n = span(s);
    sol[i] = s;
    if (o.a0 == n.a0 && o.a1 == n.a1 && o.b0 == n.b0 && o.b1 == n.b1) return;
    for (int b = o.b0; b <= o.b1; b++)
      for (int a = o.a0; a <= o.a1; a++) {
        auto &c = cell[b * GX + a];
        c.erase(std::remove(c.begin(), c.end(), i), c.end());
      }
    for (int b = n.b0; b <= n.b1; b++)
      for (int a = n.a0; a <= n.a1; a++) cell[b * GX + a].push_back(i);
  }
  template <class F>
  static void eachCellOf(const Rail &r, std::vector<std::vector<int>> &g, F &&f) {
    int last = -1;
    for (float s = 0;; s += GC * .45f) {
      vec3 p = r.at(std::min(s, r.total));
      int c = cz(p.z) * GX + cx(p.x);
      if (c != last) f(g[c]);
      last = c;
      if (s >= r.total) break;
    }
  }
  template <class F>
  void eachCell(const Rail &r, F &&f) {
    eachCellOf(r, rcell, f);
  }

  // ---- loading. The code is in 05_world/48_world_streaming.inc, where tiles are built ----
  // Builds the map and everything that is needed from the start. show: told now and then how far it has come.
  void init(const std::function<void(float)> &show);
  // Keeps the right tiles loaded around p; v lets it look ahead. Call once per frame. With block set it finishes everything in range before returning.
  void stream(vec3 p, vec3 v, bool block = false);
  struct Place {
    vec3 p, v;
  };
  // Where the players are and soon will be, the one at this screen first; empty while he is alone.
  std::vector<Place> all;  // stream() keeps the tiles around all of them
  void upload(Tile &t);
  void prepare(Tile &t) const;  // everything a worker can do for a tile without touching the World
  void commit(Tile &t);
  void drop(Tile &t);
  // ---- levels ----
  void (*leaving)(const Tile &t) = nullptr;  // told before a tile is exchanged: whoever keeps an index into it has to let go
  void change(const Edit *was, const Edit *now);  // an edit has come, gone or become another one
  void renew(Tile &t);     // starts to build the tile again, aside
  void exchange(Tile &t);  // the new one is ready
  void refar(Tile &t);     // its distant look, on this thread
  // The land is only changed while no worker reads it: hush is set, the tiles that are being built are waited for, and then still() says so.
  bool hush = false;  // no new tiles for the workers just now
  bool still() const {
    auto busy = [](const auto &t) { return t->state == Tile::QUEUED || (t->next && t->next->state == Tile::QUEUED); };
    return std::none_of(tile.begin(), tile.end(), busy) && std::none_of(asides.begin(), asides.end(), busy);
  }
  void reland(float x0, float x1, float z0, float z1);  // the map has changed there
  static bool dim(const Tile &t) { return t.kind == TK_EDIT ? t.farGot != t.want : t.houses != t.housesFar; }  // it looks different from afar by now
  bool stale(const Tile &t) const { return t.want != t.got || t.next; }
  void relist();
  void relight();             // the effects of the level alone
  void inHand(const Edit *e);  // an effect in somebody's hand; nullptr: none
  void addTile(TileKind k, int a, int b, float x0, float x1, float z0, float z1);
  void listTiles();

  // ---- workers ----
  bool hold = false;
  std::vector<std::thread> pool;
  std::mutex mx;
  std::condition_variable cv;
  std::deque<Tile *> jobs;
  std::vector<std::unique_ptr<Tile>> asides;  // tiles that are built once more for their surfaces alone; here, so that they outlive the workers
  bool stop = false;
  int workers = 1;
  void run() {
    for (;;) {
      Tile *t;
      {
        std::unique_lock<std::mutex> l(mx);
        cv.wait(l, [&] { return stop || !jobs.empty(); });
        if (stop) return;
        t = jobs.front();
        jobs.pop_front();
      }
      prepare(*t);
    }
  }
  void shut() {
    {
      std::lock_guard<std::mutex> l(mx);
      stop = true;
    }
    cv.notify_all();
    for (auto &t : pool) t.join();
    pool.clear();
  }
  ~World() { shut(); }  // the last resort, and late: what the threads read can be gone by then. So call shut() before main ends
  template <class F>
  static void parallel(int n, F &&f) {
    int k = std::max(1, (int)std::thread::hardware_concurrency());
    std::atomic<int> at{0};
    std::vector<std::thread> v;
    for (int i = 0; i < k; i++)
      v.emplace_back([&] {
        for (int j; (j = at++) < n;) f(j);
      });
    for (auto &t : v) t.join();
  }
};
extern World W;
