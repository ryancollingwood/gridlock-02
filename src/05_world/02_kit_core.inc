// ============================================================================
//  5. THE WORLD
//     The city is cut into tiles. Worker threads build a tile's mesh, solids,
//     grindable edges and props with a Kit; the World keeps the tiles around
//     the player loaded and answers every question about the ground and walls.
// ============================================================================

struct Kit : CityPlan {
  Mesh mesh, glass;
  std::vector<Solid> sol;
  std::vector<Rail> rails;
  std::vector<Emitter> emit;
  std::vector<Light> lights;
  std::vector<Prop> props;
  const std::vector<Edit> *level = nullptr;  // what the level changes here; buildings are looked up in it
  std::vector<int> hid;  // edits of the level that have taken a prop away here
  bool apart = false;    // a prototype is built round the origin and stands on y = 0, however high the land of the city is there
  vec3 fountain{-17, 0, 18.5f};
  float fountainR = 3.7f, fountainY = .42f;

  // ---- collision ----
  int solid(SolidType t, vec3 c, vec3 h, float yaw, float y0, float ya, float yb, int surf, bool thin = false) {
    sol.push_back(makeSolid(t, c, h, yaw, y0, ya, yb, surf, thin));
    return (int)sol.size() - 1;
  }
  int solidBox(vec3 lo, vec3 hi, int surf, bool thin = false) {
    vec3 c = (lo + hi) * .5f;
    return solid(SOL_BOX, c, (hi - lo) * .5f, 0, lo.y, hi.y, hi.y, surf, thin);
  }
  // Prism over a convex outline on the map (x, z), any winding, up to six corners.
  int solidPoly(const Poly &p, float y0, float y1, int surf, bool thin = false) {
    vec2 lo{1e9f, 1e9f}, hi{-1e9f, -1e9f};
    for (vec2 q : p) {
      lo = {std::min(lo.x, q.x), std::min(lo.y, q.y)};
      hi = {std::max(hi.x, q.x), std::max(hi.y, q.y)};
    }
    vec2 c = (lo + hi) * .5f;
    int i = solid(SOL_POLY, {c.x, 0, c.y}, {(hi.x - lo.x) * .5f, 0, (hi.y - lo.y) * .5f}, 0, y0, y1, y1, surf, thin);
    Solid &s = sol[i];
    s.np = std::min(6, (int)p.size());
    bool rev = polyArea(p) < 0;
    for (int k = 0; k < s.np; k++) s.pt[k] = p[rev ? s.np - 1 - k : k] - c;
    return i;
  }
  // While a tile is being built only its own solids and the land exist, and for a prototype not even the land.
  Ground ground(float x, float z, float yMax) const {
    return ground(x, z, yMax, sol.size(), [](size_t i) { return i; });
  }
  template <class F>
  Ground ground(float x, float z, float yMax, size_t n, F &&which) const {  // only which(0) to which(n - 1) of the solids are looked at
    Ground g{apart ? 0 : floorY(x, z, yMax - 1), {0, 1, 0}, SF_ASPHALT, -1};
    for (size_t k = 0; k < n; k++) {
      const size_t i = which(k);
      const Solid &s = sol[i];
      float u, v;
      if (!s.local(x, z, u, v)) continue;
      float y = s.top(u, v, nullptr);
      if (y <= yMax && y > g.y) {
        g.y = y;
        g.surf = s.surf;
        g.id = (int)i;
      }
    }
    return g;
  }
  Rail &rail(std::vector<vec3> p, int surf, const char *name, bool closed = false) {
    Rail r;
    r.p = std::move(p);
    r.surf = surf;
    r.name = name;
    r.closed = closed;
    r.finish();
    rails.push_back(r);
    return rails.back();
  }

  void edges() {  // work out which rails are the edge of a ledge, and how wide its top is
    for (Rail &q : rails) {
      vec3 d, c = q.at(q.total * .45f, &d), s = norm(cross(d, vec3{0, 1, 0}));
      float w[2] = {0, 0};
      std::vector<size_t> by;  // there can be thousands of solids in a tile, and only those close by matter
      for (size_t i = 0; i < sol.size(); i++)
        if (const vec2 r = sol[i].reach(); fabsf(sol[i].cx - c.x) < r.x + 3.1f && fabsf(sol[i].cz - c.z) < r.y + 3.1f) by.push_back(i);
      for (int k = 0; k < 2; k++)
        for (float x = .06f; x < 3; x += .06f) {
          vec3 p = c + s * (k ? -x : x);
          if (fabsf(ground(p.x, p.z, c.y + .08f, by.size(), [&](size_t i) { return by[i]; }).y - c.y) > .09f) break;
          w[k] = x;
        }
      q.side = w[0] < .05f && w[1] < .05f ? 0 : w[0] > w[1] ? 1 : -1;
      float t = std::max(w[0], w[1]);
      q.in = t < 1.15f ? std::max(.3f, t * .5f + .06f) : .3f;
    }
  }
  // Lifts fixtures out of the pavement and drops the ones that ended up inside a wall, under a low deck or on top of their double.
  void settle() {
    std::vector<Prop> keep;
    for (Prop &q : props) {
      const float h = PROPS[q.kind].h;
      const bool tree = q.kind >= PR_TREE_A && q.kind <= PR_TREE_C, tall = tree || q.kind == PR_LAMP;
      bool bad = false;
      float u, v, y = floorY(q.p.x, q.p.z, q.p.y);
      if (q.kind != PR_SHED && q.kind != PR_TOLLARM) {
        for (const Solid &s : sol) {
          if (!s.local(q.p.x, q.p.z, u, v)) continue;
          float t = s.top(u, v, nullptr);
          if (t < q.p.y + .35f)
            y = std::max(y, t);
          else if (s.y0 < q.p.y + .6f && t > q.p.y + .7f)
            bad = true;
          else if (tall && s.y0 > q.p.y + .8f && s.y0 < q.p.y + h - .3f)
            bad = true;
        }
        if (y > q.p.y + .02f && !tree) q.p.y = y;
      }
      for (const Prop &o : keep)
        if (o.kind == q.kind && len(o.p - q.p) < .4f) bad = true;
      if (!bad) keep.push_back(q);
    }
    props.swap(keep);
  }

  // ---- small building blocks ----
  MB mb() { return MB(&mesh); }
  void slab(vec3 lo, vec3 hi, Finish s, int surf, bool thin = false) {
    MB m = mb();
    m.st = s;
    m.bbox(lo, hi);
    solidBox(lo, hi, surf, thin);
  }
  // Axis-aligned ledge: chamfered block whose long top edges can be ground.
  void ledge(vec3 lo, vec3 hi, Finish s, int surf, const char *name, Finish cap, bool capMetal = true) {
    MB m = mb();
    m.st = s;
    m.bbox(lo, {hi.x, hi.y - .06f, hi.z});
    m.st = cap;
    m.bbox({lo.x - .03f, hi.y - .06f, lo.z - .03f}, {hi.x + .03f, hi.y, hi.z + .03f});
    solidBox(lo, hi, surf, hi.y - lo.y < 1.2f);
    int e = capMetal ? SF_METAL : SF_CONCRETE;
    float y = hi.y;
    if (hi.x - lo.x >= hi.z - lo.z) {
      rail({{lo.x, y, lo.z}, {hi.x, y, lo.z}}, e, name);
      rail({{lo.x, y, hi.z}, {hi.x, y, hi.z}}, e, name);
    } else {
      rail({{lo.x, y, lo.z}, {lo.x, y, hi.z}}, e, name);
      rail({{hi.x, y, lo.z}, {hi.x, y, hi.z}}, e, name);
    }
  }
  void pipeRail(vec3 a, vec3 b, float r, Finish s, const char *name, float postEvery, bool square = false) {
    MB m = mb();
    m.st = s;
    vec3 d = norm(b - a);
    if (square) {
      mat4 X = mTrans((a + b) * .5f - vec3{0, r, 0}) * mQuat(qbasis(d, {0, 1, 0}));
      m.X = X;
      m.box({0, 0, 0}, {len(b - a) * .5f, r, r * 1.2f});
      m.X = mat4();
    } else {
      m.cyl(a - vec3{0, r, 0}, b - vec3{0, r, 0}, r, r, 10);
      m.ball(a - vec3{0, r, 0}, {r, r, r}, 10, 6);
      m.ball(b - vec3{0, r, 0}, {r, r, r}, 10, 6);
    }
    int n = std::max(1, (int)(len(b - a) / postEvery));
    for (int i = 0; i <= n; i++) {
      vec3 q = lerp(a + d * .15f, b - d * .15f, (float)i / n);
      float gy = ground(q.x, q.z, q.y - .1f).y;
      m.cyl({q.x, gy, q.z}, {q.x, q.y - r, q.z}, r * .85f, r * .85f, 8, false);
      m.cyl({q.x, gy, q.z}, {q.x, gy + .015f, q.z}, r * 2.4f, r * 2.4f, 10);
    }
    rail({a, b}, SF_METAL, name);
  }
  void sign(vec3 a, vec3 r, vec3 u, vec4 uv, float emis = 0, vec3 tint = {1, 1, 1}, bool opaque = false) {
    MB m = mb();
    m.st = S(tint, M_SIGN, .55f, emis, opaque ? 1 : 0);
    m.quadUV(a, a + r, a + r + u, a + u, uv);
  }

  // A fixture that can be hit: drawn as an instance of its prototype. y is the ground it stands on.
  void prop(int kind, vec3 p, float yaw = 0) {
    if (underDeck(p, PROPS[kind].h)) return;
    Prop q;
    q.kind = kind;
    q.p = p;
    q.yaw = yaw;
    props.push_back(q);
  }

  // ---- street furniture (local frame: +x forward, +z right, y up) ----
  // ---- shape helpers ----
  using Fuv = std::function<vec3(float, float)>;
  // Smooth surface sampled from f(u,v) over the unit square, normals from finite differences; r maps u,v to texture space.
  static void patch(MB &m, int nu, int nv, const Fuv &f, vec4 r = {0, 0, 1, 1}) {
    const float e = .01f;
    uint32_t b = (uint32_t)m.out->v.size();
    for (int j = 0; j <= nv; j++)
      for (int i = 0; i <= nu; i++) {
        float u = (float)i / nu, v = (float)j / nv;
        vec3 du = f(std::min(1.f, u + e), v) - f(std::max(0.f, u - e), v), dv = f(u, std::min(1.f, v + e)) - f(u, std::max(0.f, v - e));
        m.vert(f(u, v), cross(du * 50.f, dv * 50.f), {lerp(r.x, r.z, u), lerp(r.y, r.w, v)});
      }
    for (int j = 0; j < nv; j++)
      for (int i = 0; i < nu; i++) {
        uint32_t k = b + j * (nu + 1) + i;
        m.tri(k, k + 1, k + nu + 2);
        m.tri(k, k + nu + 2, k + nu + 1);
      }
  }
  // Revolved profile: p = (radius, height along d). Repeat a point to keep an edge hard.
  static void lathe(MB &m, vec3 c, vec3 d, const std::vector<vec2> &p, int seg) {
    vec3 u = fabsf(d.y) < .9f ? norm(cross(d, vec3{0, 1, 0})) : vec3{1, 0, 0}, w = cross(d, u);
    int n = (int)p.size();
    for (int j = 0; j + 1 < n; j++) {
      vec2 t = p[j + 1] - p[j];
      if (len(t) < 1e-5f) continue;
      auto nr = [&](int a, int b) {
        vec2 q = p[std::min(b, n - 1)] - p[std::max(a, 0)];
        if (len(q) < 1e-5f) q = t;
        return norm(vec2{q.y, -q.x});
      };
      bool h0 = j > 0 && len(p[j] - p[j - 1]) < 1e-5f, h1 = j + 2 < n && len(p[j + 2] - p[j + 1]) < 1e-5f;
      vec2 n0 = h0 ? norm(vec2{t.y, -t.x}) : nr(j - 1, j + 1), n1 = h1 ? norm(vec2{t.y, -t.x}) : nr(j, j + 2);
      uint32_t b = (uint32_t)m.out->v.size();
      for (int i = 0; i <= seg; i++) {
        float a = TAU * i / seg;
        vec3 q = u * cosf(a) + w * sinf(a);
        m.vert(c + q * p[j].x + d * p[j].y, q * n0.x + d * n0.y, {a * p[j].x, p[j].y});
        m.vert(c + q * p[j + 1].x + d * p[j + 1].y, q * n1.x + d * n1.y, {a * p[j].x, p[j + 1].y});
      }
      for (int i = 0; i < seg; i++) {
        uint32_t k = b + i * 2;
        m.tri(k, k + 1, k + 3);
        m.tri(k, k + 3, k + 2);
      }
    }
  }
  static void decal(MB &m, vec3 a, vec3 r, vec3 u, vec4 uv, float emis = 0, vec3 tint = {1, 1, 1}) {
    m.st = S(tint, M_SIGN, .55f, emis);
    m.quadUV(a, a + r, a + r + u, a + u, uv);
  }
  static float tab(const std::vector<vec2> &t, float x) {
    if (x <= t[0].x) return t[0].y;
    for (size_t i = 1; i < t.size(); i++)
      if (x <= t[i].x) return lerp(t[i - 1].y, t[i].y, (x - t[i - 1].x) / (t[i].x - t[i - 1].x));
    return t.back().y;
  }

  inline static vec4 tPolice, tTaxi, tPlate, tMail, tNews[4], tPay, tOneWay, tMetro, tBus, tAds[8], tTags[8], tPosters[12], tMural, tGraf, tGhost[3], tBoard,
      tHot, tWork, tMenu, tCabDoor, tPoliceDoor, tVan, tTruck, tBlade[8], tPole[2], tBanner, tBanner2, tDock, tSteel, tFlag, tDJ, tShuttle, tChalk[2], tCrown,
      tFresh, tMeter, tCD, tHydro;
  static vec3 mix3(unsigned a, unsigned b, float t) { return lerp(rgb(a), rgb(b), t); }
  static unsigned hex(vec3 c) { return (unsigned)(sat(c.x) * 255) << 16 | (unsigned)(sat(c.y) * 255) << 8 | (unsigned)(sat(c.z) * 255); }
  static void banded(Paint &p, const char *s, const char *font, float size, float x, float y, unsigned lo, unsigned hi, float maxW, float rot,
                     int n = 14) {  // lettering with a vertical colour fade
    for (int i = 0; i < n; i++) {
      float h = size * .95f, a = y - h * .5f + h * i / n;
      CGContextSaveGState(p.g);
      CGContextClipToRect(p.g, CGRectMake(0, i ? a : 0, p.w, i + 1 < n ? h / n + 1 : p.h));
      p.text(s, font, size, x, y, hex(mix3(lo, hi, (float)i / (n - 1))), maxW, 0, 0, 0, rot);
      CGContextRestoreGState(p.g);
    }
  }
  static void star(Paint &p, unsigned c, float x, float y, float r, int n = 5, float in = .42f, float rot = PI / 2) {
    std::vector<vec2> q;
    for (int i = 0; i < n * 2; i++) {
      float a = rot + PI * i / n, k = i & 1 ? r * in : r;
      q.push_back({x + cosf(a) * k, y + sinf(a) * k});
    }
    p.poly(c, q);
  }
  // Old wall paint: mortar lines show through and whole bricks have shed their colour. nx, ny = bricks across, courses up.
  static void weather(Paint &p, int nx, int ny, int seed, float amt) {
    Rng r(seed);
    float bw = p.w / nx, bh = p.h / ny;
    std::vector<vec4> sp;
    for (int i = 0; i < 26; i++) sp.push_back({r.r(0, (float)nx), r.r(0, (float)ny), r.r(3, 15), r.r(.3f, 1)});
    CGContextSaveGState(p.g);
    CGContextSetBlendMode(p.g, kCGBlendModeClear);
    for (int j = 0; j < ny; j++) {
      CGContextFillRect(p.g, CGRectMake(0, j * bh, p.w, 1.0f));
      float o = j & 1 ? .5f : 0;
      for (int i = -1; i < nx; i++) {
        float k = amt * .10f;
        for (auto &q : sp) {
          float dx = (i - q.x) * .55f, dy = (j - q.y) * .30f, d = sqrtf(dx * dx + dy * dy);
          if (d < q.z * .45f) k += amt * q.w * (1 - d / (q.z * .45f));
        }
        if (j < 5) k += .35f * amt;
        if (r.chance(k)) CGContextFillRect(p.g, CGRectMake((i + o) * bw, j * bh, bw * (r.chance(.3f) ? .5f : 1.f), bh));
      }
    }
    CGContextRestoreGState(p.g);
  }
  // Signs collected and packed tightly, tallest first, into whole sheets of the atlas. A painting function runs once to measure, once per sheet to paint, and
  // once more to hand out the UVs.
  struct Sheet {
    struct Item {
      int w, h, page, x, y;
      bool named;
    };
    static const int W = 2040;
    std::vector<Item> it;
    std::vector<int> high;
    std::vector<vec4> uv;
    size_t k = 0;
    int pass = -1;
    Paint *to = nullptr;
    bool again = false;  // the sheet is there from an earlier start, and only the named ones are to be painted
    // named: the name of the city is in it. Maps with other names share what is kept, so it is painted at every start.
    vec4 add(int w, int h, const std::function<void(Paint &)> &fn, bool named = false) {
      if (pass < 0) {
        it.push_back({w, h, 0, 0, 0, named});
        return {};
      }
      const Item &i = it[k++];
      const float n = 1.f / Atlas::N;
      if (pass == (int)high.size()) {
        vec4 u = uv[i.page];
        return {u.x + i.x * n, u.y - i.y * n, u.x + (i.x + w - 1) * n, u.y - (i.y + h - 1) * n};
      }
      if (i.page == pass && (named || !again)) {
        if (again) gAtlas.wipe(gAtlas.spot.back().x + i.x, gAtlas.spot.back().y + i.y, w, h);
        CGContextSaveGState(to->g);
        CGContextTranslateCTM(to->g, i.x, i.y);
        CGContextClipToRect(to->g, CGRectMake(0, 0, w, h));
        Paint p{to->g, (float)w, (float)h};
        fn(p);
        CGContextRestoreGState(to->g);
      }
      return {};
    }
    void layout(int first) {  // first: rows left on the atlas page in use
      std::vector<int> o(it.size());
      for (size_t i = 0; i < o.size(); i++) o[i] = (int)i;
      std::stable_sort(o.begin(), o.end(), [&](int a, int b) { return it[a].h > it[b].h; });
      std::vector<Item> shelf;
      high = {0};
      for (int i : o) {
        Item &q = it[i];
        Item *f = nullptr;
        for (auto &s : shelf)
          if (s.x + q.w <= W) {
            f = &s;
            break;
          }
        if (!f) {
          size_t p = 0;
          while (p < high.size() && high[p] + q.h > (p ? W : first)) p++;
          if (p == high.size()) high.push_back(0);
          shelf.push_back({0, q.h, (int)p, 0, high[p]});
          high[p] += q.h + 8;
          f = &shelf.back();
        }
        q.page = f->page;
        q.x = f->x;
        q.y = f->y;
        f->x += q.w + 8;
      }
    }
  };
