// ---- decals on a tile, and the surfaces that somebody who sticks one can point to ----
// Whatever stands in the street for good, moved to where it stands.
template <class F>
static void eachFixed(const std::vector<Prop> &props, F &&f) {
  for (const Prop &q : props)
    if (Kit::fixed(q.kind)) f(propArt.proto[q.kind].mesh, mAt(q.p, q.yaw));
}
void Kit::stick(const std::vector<Edit> &made, bool far) {
  std::vector<const Edit *> v;
  for (const Edit &e : made)
    if (e.kind == ED_DECAL && (!far || Decals::farSeen(e.size.x, e.size.y))) v.push_back(&e);
  if (v.empty()) return;
  const float more = far ? 1.f : 0.f;  // from afar a wall is where its middle is, without its reveals and ledges
  vec3 lo{1e9f, 1e9f, 1e9f}, hi{-1e9f, -1e9f, -1e9f};
  for (const Edit *e : v) {
    vec3 a, b;
    boxOf(*e, more, a, b);
    lo = {std::min(lo.x, a.x), std::min(lo.y, a.y), std::min(lo.z, a.z)}, hi = {std::max(hi.x, b.x), std::max(hi.y, b.y), std::max(hi.z, b.z)};
  }
  std::vector<Tri> all;
  gather(mesh, nullptr, lo, hi, all);
  if (!far) eachFixed(props, [&](const Mesh &m, const mat4 &X) { gather(m, &X, lo, hi, all); });
  for (const Edit *e : v) {
    vec3 a, b;
    boxOf(*e, more, a, b);
    std::vector<Tri> near;
    for (const Tri &t : all)
      if (std::max({t.a.x, t.b.x, t.c.x}) >= a.x && std::min({t.a.x, t.b.x, t.c.x}) <= b.x && std::max({t.a.z, t.b.z, t.c.z}) >= a.z &&
          std::min({t.a.z, t.b.z, t.c.z}) <= b.z && std::max({t.a.y, t.b.y, t.c.y}) >= a.y && std::min({t.a.y, t.b.y, t.c.y}) <= b.y)
        near.push_back(t);
    const size_t had = stuck.i.size();
    cut(*e, near, stuck, more);
    if (!far && stuck.i.size() > had) hid.push_back(e->id);  // it has found something
  }
}
// All triangles of a tile, sorted into cells. The mesh of a tile is given away when it is on the graphics chip, so a worker builds it once more, aside, when
// somebody looks at it with the tool for decals.
struct Surfaces {
  static constexpr float CELL = 4;
  float x0 = 0, z0 = 0;
  int nx = 0, nz = 0;
  std::vector<Kit::Tri> tri;
  std::vector<std::vector<uint32_t>> cell;
  void build(const Kit &k) {
    const vec3 far{1e9f, 1e9f, 1e9f};
    Kit::gather(k.mesh, nullptr, far * -1.f, far, tri);
    eachFixed(k.props, [&](const Mesh &m, const mat4 &X) { Kit::gather(m, &X, far * -1.f, far, tri); });
    if (tri.empty()) return;
    float x1 = -1e9f, z1 = -1e9f;
    x0 = z0 = 1e9f;
    for (const Kit::Tri &t : tri)
      for (vec3 p : {t.a, t.b, t.c}) x0 = std::min(x0, p.x), z0 = std::min(z0, p.z), x1 = std::max(x1, p.x), z1 = std::max(z1, p.z);
    nx = std::min(400, 1 + (int)((x1 - x0) / CELL)), nz = std::min(400, 1 + (int)((z1 - z0) / CELL));
    cell.resize((size_t)nx * nz);
    for (size_t i = 0; i < tri.size(); i++) {
      const Kit::Tri &t = tri[i];
      const int a0 = at(std::min({t.a.x, t.b.x, t.c.x}) - x0, nx), a1 = at(std::max({t.a.x, t.b.x, t.c.x}) - x0, nx);
      const int b0 = at(std::min({t.a.z, t.b.z, t.c.z}) - z0, nz), b1 = at(std::max({t.a.z, t.b.z, t.c.z}) - z0, nz);
      for (int b = b0; b <= b1; b++)
        for (int a = a0; a <= a1; a++) cell[(size_t)(b * nx + a)].push_back((uint32_t)i);
    }
  }
  static int at(float v, int n) { return std::max(0, std::min(n - 1, (int)floorf(v / CELL))); }
  // The first one that faces somebody at o who looks along d. t: how far away; stays as it is when nothing is nearer.
  bool ray(vec3 o, vec3 d, float &t, vec3 &n) const {
    bool any = false;
    const float L = len(vec2{d.x, d.z}), step = L > 1e-4f ? CELL * .5f / L : t;
    int la = -1, lb = -1;
    for (float s = 0; s <= t + step; s += step) {
      const float x = o.x + d.x * s - x0, z = o.z + d.z * s - z0;
      const int a = (int)floorf(x / CELL), b = (int)floorf(z / CELL);
      if (a == la && b == lb) continue;
      la = a, lb = b;
      for (int j = b - 1; j <= b + 1; j++)  // with its neighbours: two steps can leave out the corner of a cell
        for (int i = a - 1; i <= a + 1; i++)
          if (i >= 0 && j >= 0 && i < nx && j < nz)
            for (uint32_t k : cell[(size_t)(j * nx + i)]) any |= meets(tri[k], o, d, t, n);
    }
    return any;
  }
  static bool meets(const Kit::Tri &q, vec3 o, vec3 d, float &t, vec3 &n) {
    const float f = dot(q.n, d);
    if (f > -1e-5f) return false;
    const float s = dot(q.a - o, q.n) / f;
    if (s < 0 || s >= t) return false;
    const vec3 p = o + d * s;
    if (dot(cross(q.b - q.a, p - q.a), q.n) < -1e-5f || dot(cross(q.c - q.b, p - q.b), q.n) < -1e-5f || dot(cross(q.a - q.c, p - q.c),
        q.n) < -1e-5f) return false;
    t = s, n = q.n;
    return true;
  }
  void near(vec3 lo, vec3 hi, std::vector<Kit::Tri> &o) const {
    if (cell.empty()) return;
    std::vector<uint32_t> v;
    if (hi.x < x0 || hi.z < z0 || lo.x > x0 + nx * CELL || lo.z > z0 + nz * CELL) return;
    for (int b = at(lo.z - z0, nz); b <= at(hi.z - z0, nz); b++)
      for (int a = at(lo.x - x0, nx); a <= at(hi.x - x0, nx); a++) v.insert(v.end(), cell[(size_t)(b * nx + a)].begin(), cell[(size_t)(b * nx + a)].end());
    std::sort(v.begin(), v.end());
    v.erase(std::unique(v.begin(), v.end()), v.end());
    for (uint32_t i : v) o.push_back(tri[i]);
  }
};
static void surfacesOf(Tile &t, const Kit &k) {
  t.art->surfaces = std::make_shared<Surfaces>();
  t.art->surfaces->build(k);
}
// Those of the tiles where somebody is at work.
struct Walls {
  static const size_t MOST = 10;  // tiles, unless more are in use at once: ten megabytes each at worst
  struct Held {
    int tile, skin;
    std::shared_ptr<Surfaces> s;
    long used;
  };
  std::vector<Held> held;
  long now = 0;
  int version = 0;  // goes up whenever there is something new
  void clear() { held.clear(), version++; }
  // Asks for the tiles within R of p. True when all of them are there and up to date.
  bool want(vec3 p, float R) {
    collect();
    now++;
    bool all = true;
    for (auto &t : W.tile) {
      if (t->kind == TK_WATER || t->dist(p) - spread(*t) > R || (t->kind == TK_EDIT && t->plan.empty())) continue;
      const auto h = std::find_if(held.begin(), held.end(), [&](const Held &q) { return q.tile == t->id; });
      if (h != held.end()) h->used = now;
      if (h != held.end() && h->skin == t->skin) continue;
      all = false;
      if (W.hush || std::any_of(W.asides.begin(), W.asides.end(), [&](const auto &a) { return a->id == t->id; })) continue;
      auto n = std::make_unique<Tile>();
      n->id = t->id, n->kind = t->kind, n->a = t->a, n->b = t->b;
      n->x0 = t->x0, n->x1 = t->x1, n->z0 = t->z0, n->z1 = t->z1;
      n->made = gLevel.unfolded(t->plan), n->skin = t->skin, n->aside = true;
      n->state = Tile::QUEUED;
      {
        std::lock_guard<std::mutex> l(W.mx);
        W.jobs.push_back(n.get());
      }
      W.asides.push_back(std::move(n));
      W.cv.notify_one();
    }
    return all;
  }
  void collect() {
    for (size_t i = 0; i < W.asides.size();) {
      Tile &t = *W.asides[i];
      if (t.state != Tile::BUILT) {
        i++;
        continue;
      }
      held.erase(std::remove_if(held.begin(), held.end(), [&](const Held &q) { return q.tile == t.id; }), held.end());
      held.push_back({t.id, t.skin, t.art->surfaces, now});
      W.asides.erase(W.asides.begin() + (long)i);
      version++;
    }
    // Never one that was asked for just now (by the cross or by what is in the hand): it would be built again at once, and so on for ever.
    while (held.size() > MOST) {
      const auto old = std::min_element(held.begin(), held.end(), [](const Held &a, const Held &b) { return a.used < b.used; });
      if (old->used >= now - 1) break;
      held.erase(old);
    }
  }
  bool ray(vec3 o, vec3 d, float &t, vec3 &n) const {
    bool any = false;
    for (const Held &q : held) any |= q.s->ray(o, d, t, n);
    return any;
  }
  std::vector<Kit::Tri> near(const Edit &e) const {
    vec3 lo, hi;
    Kit::boxOf(e, 0, lo, hi);
    std::vector<Kit::Tri> v;
    for (const Held &q : held) q.s->near(lo, hi, v);
    return v;
  }
};
static Walls skins;
