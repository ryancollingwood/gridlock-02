// ---- building and loading the tiles that World keeps ---------------------------
static void paintBikes();
static void paintPlaces();
struct TileArt {
  GpuMesh mesh, glass, far;
  Kit *kit = nullptr;
  Cooked cm, cg;
  std::vector<Light> lights;
};
Tile::Tile() : art(new TileArt) {}
Tile::~Tile() = default;
struct PropArt {
  Kit proto[PR_COUNT];
  GpuMesh mesh[PR_COUNT], glass[PR_COUNT];
};  // one of each prop, built once
static PropArt propArt;

static void place(const Kit &k, const Prop &q, std::vector<Solid> &so, std::vector<Rail> &ra,
                  std::vector<Emitter> *em) {  // a prototype's solids and edges, moved into place
  float c = cosf(q.yaw), s = sinf(q.yaw);
  for (Solid o : k.sol) {
    float x = o.cx * c - o.cz * s, z = o.cx * s + o.cz * c, cs = o.cs * c - o.sn * s, sn = o.sn * c + o.cs * s;
    o.cx = x + q.p.x;
    o.cz = z + q.p.z;
    o.cs = cs;
    o.sn = sn;
    o.y0 += q.p.y;
    o.ya += q.p.y;
    o.yb += q.p.y;
    so.push_back(o);
  }
  for (Rail r : k.rails) {
    for (auto &p : r.p) p = q.p + vec3{p.x * c - p.z * s, p.y, p.x * s + p.z * c};
    ra.push_back(r);
  }
  if (em)
    for (Emitter e : k.emit) {
      e.p = q.p + vec3{e.p.x * c - e.p.z * s, e.p.y, e.p.x * s + e.p.z * c};
      em->push_back(e);
    }
}

inline void World::addTile(TileKind k, int a, int b, float x0, float x1, float z0, float z1) {
  auto t = std::make_unique<Tile>();
  t->id = (int)tile.size();
  t->kind = k;
  t->a = a;
  t->b = b;
  t->x0 = x0;
  t->x1 = x1;
  t->z0 = z0;
  t->z1 = z1;
  tile.push_back(std::move(t));
}
inline void World::listTiles() {
  if (melbourne()) {
    const MelLand &l = melLand();
    const int N = 64;
    for (int j = 0; j < l.GZ; j += N)
      for (int i = 0; i < l.GX; i += N) addTile(TK_MEL, i, j, (float)MEL_X0 + i, (float)MEL_X0 + i + N, (float)MEL_Z0 + j, (float)MEL_Z0 + j + N);
    addTile(TK_WATER, 0, 0, MEL_X0 - 1500, MEL_X0 + l.GX + 1500, MEL_Z0 - 1500, MEL_Z0 + l.GZ + 1500);
    const float a = MEL_X0 + MEL_EDGE, b = (float)MEL_X0 + l.GX - MEL_EDGE, c = MEL_Z0 + MEL_EDGE, d = (float)MEL_Z0 + l.GZ - MEL_EDGE;  // nobody gets past this
    for (int k = 0; k < 4; k++) {
      const bool v = k < 2;
      const vec3 m = v ? vec3{k ? b + 4 : a - 4, 0, (c + d) * .5f} : vec3{(a + b) * .5f, 0, k == 3 ? d + 4 : c - 4};
      add(makeSolid(SOL_BOX, m, v ? vec3{4, 0, (d - c) * .5f + 8} : vec3{(b - a) * .5f + 8, 0, 4}, 0, -40, 400, 400, SF_CONCRETE));
    }
    return;
  }
  for (auto &b : gMap.block)
    if (b.special != BK_PARK) addTile(TK_BLOCK, b.id, 0, avX(b.i), avX(b.i + 1), stZ(b.n + 1), stZ(b.n));
  for (int n = ST_LO; n < ST_HI; n++) {
    addTile(TK_SHORE, n, 0, SHORE_W - (n == 46 || n == 51 || n == 36 ? 240 : 90), avX(A12), stZ(n + 1), stZ(n));
    addTile(TK_EAST, n, 0, avX(A1), SHORE_E, stZ(n + 1), stZ(n));
  }
  for (int j = 0; j < 4; j++)
    for (int i = 0; i < 4; i++) addTile(TK_PARK, i, j, avX(A8) + 132 * i, avX(A8) + 132 * (i + 1), -912 - 127.f * (4 - j), -912 - 127.f * (3 - j));
  for (int i = -1; i < AV_N; i++) {
    float x0 = i < 0 ? SHORE_W : avX(i), x1 = i + 1 < AV_N ? avX(i + 1) : SHORE_E;
    if (i < A8 || i >= A5) addTile(TK_EDGE_N, i, 0, x0, x1, stZ(ST_HI) - 110, stZ(ST_HI));
    addTile(TK_EDGE_S, i, 0, x0, x1, stZ(ST_LO), stZ(ST_LO) + 110);
  }
  for (int i = 0; i < 13; i++) {
    float x1 = BR_X0 - i * 100.f;
    addTile(TK_BRIDGE, i, 0, std::max(x1 - 100, BR_X2), x1, BR_Z - 40, BR_Z + 40);
  }
  for (int j = 0; j < 20; j++)
    for (int i = 0; i < 4; i++) addTile(TK_JERSEY, i, j, -1960 + 175.f * i, -1960 + 175.f * (i + 1), -1500 + 135.f * j, -1500 + 135.f * (j + 1));
  addTile(TK_WATER, 0, 0, MAP_X0 - 1500, MAP_X1 + 1500, MAP_Z0 - 1500, MAP_Z1 + 1500);
}
static void buildNear(const Tile &t, Kit &k) {
  switch (t.kind) {
    case TK_BLOCK:
      k.blockNear(gMap.block[t.a]);
      break;
    case TK_SHORE:
      k.shoreNear(t.a);
      break;
    case TK_EAST:
      k.eastNear(t.a);
      break;
    case TK_PARK:
      k.parkNear(t.x0, t.x1, t.z0, t.z1);
      break;
    case TK_EDGE_N:
    case TK_EDGE_S:
      k.edgeNear(t.kind == TK_EDGE_N, t.a, t.x0, t.x1, t.z0, t.z1);
      break;
    case TK_BRIDGE:
      k.bridgeNear(t.x0, t.x1);
      break;
    case TK_JERSEY:
      k.jerseyNear(t.x0, t.x1, t.z0, t.z1);
      break;
    case TK_MEL:
      k.melNear(t.a, t.b, t.x0, t.x1, t.z0, t.z1);
      break;
    default:
      break;
  }
  k.edges();
  k.settle();
}
static void buildFar(const Tile &t, Kit &k) {
  switch (t.kind) {
    case TK_BLOCK:
      k.blockFar(gMap.block[t.a]);
      break;
    case TK_SHORE:
      k.shoreFar(t.a);
      break;
    case TK_EAST:
      k.eastFar(t.a);
      break;
    case TK_PARK:
      k.parkFar(t.x0, t.x1, t.z0, t.z1);
      break;
    case TK_EDGE_N:
    case TK_EDGE_S:
      k.edgeFar(t.kind == TK_EDGE_N, t.a, t.x0, t.x1, t.z0, t.z1);
      break;
    case TK_BRIDGE:
      k.bridgeFar(t.x0, t.x1);
      break;
    case TK_JERSEY:
      k.jerseyFar(t.x0, t.x1, t.z0, t.z1);
      break;
    case TK_MEL:
      k.melFar(t.a, t.b, t.x0, t.x1, t.z0, t.z1);
      break;
    case TK_WATER:
      k.waterFar();
      break;
  }
}
// A finished tile with the solids and edges of its props.
static Kit *assemble(const Tile &t) {
  Kit *k = new Kit;
  buildNear(t, *k);
  for (auto &q : k->props) {
    q.sol0 = (int)k->sol.size();
    q.rail0 = (int)k->rails.size();
    place(propArt.proto[q.kind], q, k->sol, k->rails, &k->emit);
    q.nsol = (int)k->sol.size() - q.sol0;
    q.nrail = (int)k->rails.size() - q.rail0;
    for (int i = 0; i < q.nrail; i++) k->rails[q.rail0 + i].finish();
    int id = (int)(&q - k->props.data());
    for (int i = 0; i < q.nsol; i++) k->sol[q.sol0 + i].prop = id;
  }
  return k;
}
// Everything a worker can do for a tile without touching the World.
inline void World::prepare(Tile &t) const {
  Kit *k = assemble(t);
  t.art->cm = cook(k->mesh, 16);
  t.art->cg = cook(k->glass, 32);
  k->mesh = Mesh();
  k->glass = Mesh();
  t.art->kit = k;
  t.state = Tile::BUILT;
}
inline void World::upload(Tile &t) {
  t.art->mesh.commit(t.art->cm);
  t.art->glass.commit(t.art->cg);
  t.art->cm = Cooked();
  t.art->cg = Cooked();
  t.bare = false;
}
inline void World::commit(Tile &t) {
  Kit &k = *t.art->kit;
  t.nsol = (int)k.sol.size();
  t.sol0 = sSol.take(t.nsol);
  if (sSol.top > (int)sol.size()) sol.resize(sSol.top);
  mark.resize(sol.size(), 0);
  t.nrail = (int)k.rails.size();
  t.rail0 = sRail.take(t.nrail);
  if (sRail.top > (int)rails.size()) rails.resize(sRail.top);
  t.nprop = (int)k.props.size();
  t.prop0 = sProp.take(t.nprop);
  if (sProp.top > (int)props.size()) props.resize(sProp.top);
  for (int i = 0; i < t.nsol; i++) {
    Solid &s = sol[t.sol0 + i] = k.sol[i];
    if (s.prop >= 0) s.prop += t.prop0;
    vec2 r = s.reach();
    int a0 = cx(s.cx - r.x - PAD), a1 = cx(s.cx + r.x + PAD), b0 = cz(s.cz - r.y - PAD), b1 = cz(s.cz + r.y + PAD);
    for (int b = b0; b <= b1; b++)
      for (int a = a0; a <= a1; a++) cell[b * GX + a].push_back(t.sol0 + i);
  }
  for (int i = 0; i < t.nrail; i++) {
    Rail &r = rails[t.rail0 + i] = k.rails[i];
    eachCell(r, [&](std::vector<int> &c) {
      if (c.empty() || c.back() != t.rail0 + i) c.push_back(t.rail0 + i);
    });
  }
  for (int i = 0; i < t.nprop; i++) {
    Prop &q = props[t.prop0 + i] = k.props[i];
    q.sol0 += t.sol0;
    q.rail0 += t.rail0;
  }
  t.emit = k.emit;
  t.art->lights = k.lights;
  t.bare = true;
  if (t.show < NEAR_R) upload(t);
  delete t.art->kit;
  t.art->kit = nullptr;
  t.state = Tile::LIVE;
  t.going = false;
  t.swap = -9;
  live++;
  relist();
  version++;
}
inline void World::drop(Tile &t) {
  for (int i = t.sol0; i < t.sol0 + t.nsol; i++) {
    Solid &s = sol[i];
    vec2 r = s.reach();
    int a0 = cx(s.cx - r.x - PAD), a1 = cx(s.cx + r.x + PAD), b0 = cz(s.cz - r.y - PAD), b1 = cz(s.cz + r.y + PAD);
    for (int b = b0; b <= b1; b++)
      for (int a = a0; a <= a1; a++) {
        auto &c = cell[b * GX + a];
        c.erase(std::remove_if(c.begin(), c.end(), [&](int q) { return q >= t.sol0 && q < t.sol0 + t.nsol; }), c.end());
      }
  }
  for (int i = t.rail0; i < t.rail0 + t.nrail; i++) {
    eachCell(rails[i], [&](std::vector<int> &c) { c.erase(std::remove(c.begin(), c.end(), i), c.end()); });
    rails[i] = Rail();
  }
  sSol.give(t.sol0, t.nsol);
  sRail.give(t.rail0, t.nrail);
  sProp.give(t.prop0, t.nprop);
  t.nsol = t.nrail = t.nprop = 0;
  t.art->mesh.free();
  t.art->glass.free();
  t.art->cm = Cooked();
  t.art->cg = Cooked();
  t.bare = false;
  t.emit.clear();
  t.art->lights.clear();
  t.state = Tile::EMPTY;
  live--;
  relist();
  version++;
}
inline void World::relist() {
  emit.clear();
  for (auto &t : tile)
    if (t->state == Tile::LIVE) emit.insert(emit.end(), t->emit.begin(), t->emit.end());
}

inline void World::init(const std::function<void(float)> &show) {
  gMap.build();
  gAtlas.begin();
  {
    Kit k;
    k.paintProps();
    k.paintShops();
    k.paintCity();
    k.paintWest();
    k.paintEast();
    k.paintJersey();
  }
  CarSigns::paint();
  LawSigns::paint();
  paintBikes();
  paintPlaces();
  gAtlas.finish();
  show(.56f);
  cell.resize(GX * GZ);
  rcell.resize(GX * GZ);
  for (int i = 0; i < PR_COUNT; i++) {
    propArt.proto[i].protoProp(i);
    propArt.proto[i].edges();
    if (!propArt.proto[i].mesh.i.empty()) propArt.mesh[i].upload(propArt.proto[i].mesh);
    if (!propArt.proto[i].glass.i.empty()) propArt.glass[i].upload(propArt.proto[i].glass);
  }
  listTiles();
  const int n = (int)tile.size(), PART = 90;  // a part at a time, so that the next one finds the memory of the last
  for (int a = 0; a < n; a += PART) {
    std::vector<Cooked> far(std::min(PART, n - a));
    parallel((int)far.size(), [&](int i) {
      Kit k;
      buildFar(*tile[a + i], k);
      far[i] = cook(k.mesh, 128);
    });
    for (size_t i = 0; i < far.size(); i++)
      if (!far[i].i.empty()) tile[a + i]->art->far.commit(far[i]);
    show(.56f + .16f * std::min(n, a + PART) / n);
  }
  workers = std::max(2, std::min(6, (int)std::thread::hardware_concurrency() - 3));
  for (int i = 0; i < workers; i++) pool.emplace_back([this] { run(); });
}
inline void World::stream(vec3 p, vec3 v, bool block) {
  // Somebody is about to be put there. `all` knows only where he was, and the next call in this frame would drop the place again under his feet.
  if (block && !all.empty()) all.push_back({p, {0, 0, 0}});
  for (;;) {
    std::vector<Tile *> want;
    int busy = 0;
    vec3 q = p + v * 1.6f;
    for (auto &t : tile) {
      if (t->kind == TK_WATER) continue;
      t->d = t->show = std::min(t->dist(p), t->dist(q));
      if (!all.empty()) {
        t->show = std::min({t->show, t->dist(all[0].p), t->dist(all[0].p + all[0].v * 1.6f)});
        for (auto &o : all) t->d = std::min({t->d, t->dist(o.p), t->dist(o.p + o.v * 1.6f)});
      }
      int s = t->state;
      if (s == Tile::QUEUED) busy++;
      if (s == Tile::LIVE) {
        const bool out = t->d > DROP_R && !hold;
        if (out != t->going) {
          t->going = out;
          t->swap = gTime - std::max(0.f, SWAP - (gTime - t->swap));
        }
        if (out && (block || gTime - t->swap >= SWAP)) drop(*t);
      }
      if (s == Tile::EMPTY && t->d < NEAR_R) want.push_back(t.get());
    }
    std::sort(want.begin(), want.end(), [](Tile *a, Tile *b) { return a->d < b->d; });
    {
      std::lock_guard<std::mutex> l(mx);
      for (Tile *t : want) {
        if (!block && busy >= workers + 1) break;
        t->state = Tile::QUEUED;
        jobs.push_back(t);
        busy++;
      }
    }
    cv.notify_all();
    int done = 0;
    bool gap = false;
    std::vector<Tile *> ready;
    for (auto &t : tile)
      if (t->state == Tile::BUILT) ready.push_back(t.get());
    std::sort(ready.begin(), ready.end(), [](Tile *a, Tile *b) { return a->d < b->d; });
    for (Tile *t : ready) {
      if (!block && done && t->d > 12) break;
      commit(*t);
      if (!block) t->swap = gTime;
      done++;
    }
    Tile *see = nullptr;  // solid already, and now the one at this screen comes near
    for (auto &t : tile)
      if (t->state == Tile::LIVE && t->bare && t->show < NEAR_R) {
        if (block)
          upload(*t);
        else if (!see || t->show < see->show)
          see = t.get();
      }
    if (see && (!done || see->show < 12)) {
      upload(*see);
      see->swap = gTime;
    }
    for (auto &t : tile)
      if (t->state != Tile::LIVE && t->kind != TK_WATER) gap |= block ? t->d < NEAR_R : t->d < 1;
    if (!gap) return;
    std::this_thread::sleep_for(std::chrono::milliseconds(1));  // the ground under the player must exist before the next step
  }
}
World W;
