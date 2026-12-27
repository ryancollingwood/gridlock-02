// ---- building and loading the tiles that World keeps ---------------------------
static void paintBikes();
static void paintPlaces();
struct Surfaces;
static void surfacesOf(Tile &t, const Kit &k);
struct TileArt {
  GpuMesh mesh, glass, far, stuck, farStuck;  // stuck: decals
  Kit *kit = nullptr;
  Cooked cm, cg, cf, cs, cfs;  // cf, cfs: the new far look, if there is one
  std::shared_ptr<Surfaces> surfaces;
  std::vector<Light> lights;
  ~TileArt() { delete kit; }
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
  if (cellLand()) {
    const CellMap &l = cellMap();
    const int N = 64;
    for (int j = 0; j < l.GZ; j += N)
      for (int i = 0; i < l.GX; i += N) addTile(TK_MEL, i, j, (float)l.X0 + i, (float)l.X0 + i + N, (float)l.Z0 + j, (float)l.Z0 + j + N);
    addTile(TK_WATER, 0, 0, l.X0 - 1500, l.X0 + l.GX + 1500, l.Z0 - 1500, l.Z0 + l.GZ + 1500);
    const float a = l.X0 + CellMap::EDGE, b = (float)l.X0 + l.GX - CellMap::EDGE, c = l.Z0 + CellMap::EDGE,
                d = (float)l.Z0 + l.GZ - CellMap::EDGE;  // nobody gets past this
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
  k.level = &t.made;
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
    case TK_EDIT:
      for (const Edit &e : t.made) k.piece(e);
      return k.edges();  // everything stays exactly where somebody has put it
    default:
      break;
  }
  k.edges();
  k.settle();
  if (!t.made.empty())
    k.props.erase(std::remove_if(k.props.begin(), k.props.end(),
                                 [&](const Prop &q) {
                                   for (const Edit &e : t.made)
                                     if (e.kind == ED_HIDE && e.what == q.kind && len(e.p - q.p) < World::SAME) return k.hid.push_back(e.id), true;
                                   return false;
                                 }),
                  k.props.end());
}
static void buildFarBare(const Tile &t, Kit &k) {
  k.level = &t.made;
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
    case TK_EDIT:
      for (const Edit &e : t.made)
        if (e.kind == ED_PIECE)
          k.piece(e);
        else if (e.kind == ED_SHAPE)
          k.shape(e, true);
      break;
  }
}
static void buildFar(const Tile &t, Kit &k) {
  buildFarBare(t, k);
  k.stick(t.made, true);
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
  if (t.aside) {
    surfacesOf(t, *k);
    delete k;
    t.state = Tile::BUILT;
    return;
  }
  k->stick(t.made, false);
  t.art->cs = cook(k->stuck, 0, false);
  t.art->cm = cook(k->mesh, 16);
  t.art->cg = cook(k->glass, 32);
  if (t.kind == TK_EDIT || t.housesGot != t.housesFar) {
    Kit f;
    buildFar(t, f);
    t.art->cf = cook(f.mesh, 128);
    t.art->cfs = cook(f.stuck, 0, false);
  }
  k->mesh = Mesh();
  k->glass = Mesh();
  k->stuck = Mesh();
  t.art->kit = k;
  t.state = Tile::BUILT;
}
inline void World::upload(Tile &t) {
  t.art->mesh.commit(t.art->cm);
  t.art->glass.commit(t.art->cg);
  if (!t.art->cs.i.empty()) t.art->stuck.commit(t.art->cs);
  t.art->cs = Cooked();
  t.art->cm = Cooked();
  t.art->cg = Cooked();
  t.bare = false;
}
inline void World::commit(Tile &t) {
  Kit &k = *t.art->kit;
  t.hid = k.hid;
  if (t.kind == TK_EDIT || t.housesGot != t.housesFar) {
    t.art->far.free();
    if (!t.art->cf.i.empty()) t.art->far.commit(t.art->cf);
    t.art->cf = Cooked();
    t.art->farStuck.free();
    if (!t.art->cfs.i.empty()) t.art->farStuck.commit(t.art->cfs);
    t.art->cfs = Cooked();
    t.farGot = t.got;
    t.housesFar = t.housesGot;
  }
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
  t.art->stuck.free();
  t.art->cm = Cooked();
  t.art->cg = Cooked();
  t.art->cs = Cooked();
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
  std::vector<const Edit *> off;  // effects of the city that the level switches off
  for (const Edit &e : gLevel.list)
    if (e.kind == ED_HIDE_AMBIENT) off.push_back(&e);
  for (auto &t : tile)
    if (t->state == Tile::LIVE) emit.insert(emit.end(), t->emit.begin(), t->emit.end());
  if (!off.empty())
    emit.erase(std::remove_if(emit.begin(), emit.end(),
                              [&](const Emitter &q) { return std::any_of(off.begin(), off.end(), [&](const Edit *e) { return hidesEffect(*e, q, SAME); }); }),
               emit.end());
  cityEmits = emit.size();
  std::vector<Edit> now;
  for (const Edit &e : gLevel.list)
    if (e.kind == ED_AMBIENT) now.push_back(e);
  if (!(now == ambient)) {
    ambient.swap(now), ambients++;
    areas.clear();
    for (const Edit &e : ambient)
      if (AMBIENTS[e.what].group == AG_AREA) areas.push_back(e);
  }
  relight();
}
inline void World::relight() {
  emit.resize(cityEmits);
  for (const Edit &e : ambient)
    if (AMBIENTS[e.what].emits >= 0 && !(heldOn && held.id == e.id)) emit.push_back(emitterOf(e));
  if (heldOn && AMBIENTS[held.what].emits >= 0) emit.push_back(emitterOf(held));
}
inline void World::inHand(const Edit *e) {
  if (e ? heldOn && held == *e : !heldOn) return;
  heldOn = e;
  if (e) held = *e;
  relight();
}

// ---- levels --------------------------------------------------------------------
// How far the shapes and objects of a level that stand in that tile can reach out of it.
static float spread(const Tile &t) {
  float r = 0;
  if (t.kind == TK_EDIT)
    for (const Edit &e : t.plan) r = std::max(r, len(e.reach));
  return r;
}
// Whether something of that tile can lie under that decal. What a tile builds sticks out over its edge now and then: a wall of a level is 16 m long.
static bool sticks(const Tile &t, const Edit &e) {
  return e.kind == ED_DECAL && t.kind != TK_WATER && t.dist(e.p) < std::max(12.f, spread(t)) + .5f * len(vec2{e.size.x, e.size.y});
}
static bool planned(const Tile &t, int id) {
  return std::any_of(t.plan.begin(), t.plan.end(), [&](const Edit &e) { return e.id == id; });
}
inline void World::change(const Edit *was, const Edit *now) {
  auto put = [&](Tile &t, const Edit *a, const Edit *b) {
    const int id = a ? a->id : b ? b->id : 0;  // a new tile has found the decals of the level by itself, so b can be there already
    t.plan.erase(std::remove_if(t.plan.begin(), t.plan.end(), [&](const Edit &e) { return e.id == id; }), t.plan.end());
    if (b) t.plan.insert(std::upper_bound(t.plan.begin(), t.plan.end(), *b, [](const Edit &x, const Edit &y) { return x.id < y.id; }), *b);
    t.want++;
    t.skin += !((a && a->kind == ED_DECAL) || (b && b->kind == ED_DECAL));
  };
  auto place = [&](const Edit *e) -> Tile * {
    if (!e || !e->solid()) return nullptr;
    const int c = Level::cell(e->p), i = c % 64, j = c / 64;
    for (auto &t : tile)
      if (t->kind == TK_EDIT && t->a == i && t->b == j) return t.get();
    const float S = Level::TILE;
    addTile(TK_EDIT, i, j, -2060 + S * i, -2060 + S * (i + 1), -1480 + S * j, -1480 + S * (j + 1));
    for (const Edit &q : gLevel.list)  // what was stuck here before can stick to the new thing as well
      if (sticks(*tile.back(), q)) tile.back()->plan.push_back(q);
    return tile.back().get();
  };
  if ((was && was->kind == ED_HOUSE) || (now && now->kind == ED_HOUSE)) {  // the same building before and after
    const Houses::House *h = Houses::find(was ? *was : *now);
    for (auto &t : tile)
      if (h && (melbourne() ? t->kind == TK_MEL && h->at.x >= t->x0 && h->at.x < t->x1 && h->at.z >= t->z0 && h->at.z < t->z1
                            : t->kind == TK_BLOCK && t->a == h->name / Houses::EACH)) {
        put(*t, was, now);
        t->houses++;
        break;
      }
    return;
  }
  if ((was && was->ambient()) || (now && now->ambient())) return relist();  // no tile is built for these
  if ((was && was->kind == ED_DECAL) || (now && now->kind == ED_DECAL)) {
    for (auto &t : tile) {
      // It can be there although it is too far away by now: something large has gone.
      const Edit *a = was && (sticks(*t, *was) || planned(*t, was->id)) ? was : nullptr, *b = now && sticks(*t, *now) ? now : nullptr;
      if (!a && !b) continue;
      put(*t, a, b);
      t->houses += (a && Decals::farSeen(a->size.x, a->size.y)) || (b && Decals::farSeen(b->size.x, b->size.y));
    }
    return;
  }
  Tile *a = place(was), *b = place(now);
  if (a && a == b)
    put(*a, was, now);
  else {
    if (a) put(*a, was, nullptr);
    if (b) put(*b, nullptr, now);
  }
  if (b && len(now->reach) > 12)  // it is so large that what sticks far from here can stick to it
    for (const Edit &q : gLevel.list)
      if (sticks(*b, q) && !planned(*b, q.id)) put(*b, nullptr, &q);
  if ((was && was->kind == ED_HIDE) || (now && now->kind == ED_HIDE))
    for (auto &t : tile) {
      if (t->kind == TK_EDIT || t->kind == TK_WATER) continue;  // a prop belongs to a tile beside it now and then
      const Edit *x = was && was->kind == ED_HIDE && t->dist(was->p) < 8 ? was : nullptr, *y = now && now->kind == ED_HIDE && t->dist(now->p) < 8 ? now : nullptr;
      if (x || y) put(*t, x, y);
    }
}
inline void World::renew(Tile &t) {
  t.next = std::make_unique<Tile>();
  Tile &n = *t.next;
  n.id = t.id;
  n.kind = t.kind;
  n.a = t.a, n.b = t.b;
  n.x0 = t.x0, n.x1 = t.x1, n.z0 = t.z0, n.z1 = t.z1;
  n.made = gLevel.unfolded(t.plan);
  n.got = t.want;
  n.housesGot = t.houses, n.housesFar = t.housesFar;
  n.state = Tile::QUEUED;
}
inline void World::reland(float x0, float x1, float z0, float z1) {
  for (auto &t : tile)
    if (t->kind == TK_MEL && t->x0 <= x1 && t->x1 >= x0 && t->z0 <= z1 && t->z1 >= z0) t->want++, t->houses++, t->skin++;
}
inline void World::exchange(Tile &t) {
  if (leaving) leaving(t);
  std::vector<Prop> down;
  for (int i = t.prop0; i < t.prop0 + t.nprop; i++)
    if (props[i].broken) down.push_back(props[i]);
  drop(t);
  Tile &n = *t.next;
  std::swap(t.art->kit, n.art->kit);
  std::swap(t.art->cm, n.art->cm);
  std::swap(t.art->cg, n.art->cg);
  std::swap(t.art->cf, n.art->cf);
  std::swap(t.art->cs, n.art->cs);
  std::swap(t.art->cfs, n.art->cfs);
  t.made = std::move(n.made);
  t.got = n.got;
  t.housesGot = n.housesGot;
  t.next.reset();
  commit(t);
  for (const Prop &q : down)  // what lay about still does
    for (int i = t.prop0; i < t.prop0 + t.nprop; i++)
      if (!props[i].broken && props[i].kind == q.kind && len(props[i].p - q.p) < SAME) {
        fell(i, q.brokenAt);
        break;
      }
}
inline void World::refar(Tile &t) {
  t.made = gLevel.unfolded(t.plan);
  t.got = t.farGot = t.want;
  t.housesGot = t.housesFar = t.houses;
  Kit k;
  buildFar(t, k);
  t.art->far.free();
  if (Cooked c = cook(k.mesh, 128); !c.i.empty()) t.art->far.commit(c);
  t.art->farStuck.free();
  if (Cooked c = cook(k.stuck, 0, false); !c.i.empty()) t.art->farStuck.commit(c);
}

inline void World::init(const std::function<void(float)> &show) {
  gMap.build();
  layTramLines();
  PictureCache::load(gAtlas);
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
  Kit().paintDecals();  // the last, so that nothing else changes its place
  PictureCache::save(gAtlas);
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
  for (const Edit &e : gLevel.list) change(nullptr, &e);
  for (auto &t : tile) {
    t->made = gLevel.unfolded(t->plan);
    t->got = t->farGot = t->want;
    t->housesGot = t->housesFar = t->houses;
  }
  const int n = (int)tile.size(), PART = 90;  // a part at a time, so that the next one finds the memory of the last
  for (int a = 0; a < n; a += PART) {
    std::vector<Cooked> far(std::min(PART, n - a)), on(far.size());
    parallel((int)far.size(), [&](int i) {
      Kit k;
      buildFar(*tile[a + i], k);
      far[i] = cook(k.mesh, 128);
      on[i] = cook(k.stuck, 0, false);
    });
    for (size_t i = 0; i < far.size(); i++) {
      if (!far[i].i.empty()) tile[a + i]->art->far.commit(far[i]);
      if (!on[i].i.empty()) tile[a + i]->art->farStuck.commit(on[i]);
    }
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
    bool far = false;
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
      if (t->next) {
        busy += t->next->state == Tile::QUEUED;
        if (t->next->state == Tile::BUILT) {
          if (t->state == Tile::LIVE && t->next->got - t->got > 0)
            exchange(*t);
          else
            t->next.reset();  // unloaded meanwhile, and perhaps loaded again as it is now
        }
      }
      if (t->want != t->got && !t->next && t->state == Tile::LIVE) want.push_back(t.get());
      if (t->state == Tile::EMPTY && dim(*t) && t->d >= NEAR_R && !far) {
        refar(*t);
        far = true;  // one at a time
      }
      if (s == Tile::EMPTY && t->d < NEAR_R) want.push_back(t.get());
    }
    std::sort(want.begin(), want.end(), [](Tile *a, Tile *b) { return a->d < b->d; });
    {
      std::lock_guard<std::mutex> l(mx);
      for (Tile *t : want) {
        if (!block && busy >= workers + 1) break;
        if (!block && hush && (t->d >= 1 || t->state == Tile::LIVE)) continue;  // but the ground under a player is waited for below
        if (t->state == Tile::LIVE) {
          renew(*t);
          jobs.push_back(t->next.get());
        } else {
          t->made = gLevel.unfolded(t->plan);
          t->got = t->want;
          t->housesGot = t->houses;
          t->state = Tile::QUEUED;
          jobs.push_back(t);
        }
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
      if (t->state != Tile::LIVE && t->kind != TK_WATER) gap |= block ? t->d < NEAR_R : t->d < 1 && t->kind != TK_EDIT;
      else if (block)
        gap |= stale(*t);
    if (!gap) return;
    std::this_thread::sleep_for(std::chrono::milliseconds(1));  // the ground under the player must exist before the next step
  }
}
World W;
