// ---- where people walk -------------------------------------------------------
// Straight stretches of pavement, crosswalks, park paths, the bridge's walkways and the plaza, joined at nodes. Every link exists twice, once for each
// direction. Built once from the map; what stands in the way is seen by the walkers themselves.
struct WalkNet {
  enum Kind { SIDE, CROSS, PATH, DRIVE, PLAZA, DECK, PIER, TOWN };  // DRIVE: the park loop, shared with joggers. DECK: the bridge
  struct Link {
    int a = 0, b = 0, rev = 0;
    vec3 p, d;
    float len = 0, lo = -1, hi = 1;
    int kind = SIDE, nd = -1, ph = 0;
  };  // lo..hi: room to either side, right positive. nd, ph: the signal and the traffic a crosswalk waits for, nd -1 without one
  struct Node {
    vec3 p;
    std::vector<int> out;
  };
  std::vector<Node> node;
  std::vector<Link> link;
  static constexpr float CELL = 40;
  static const int CX = 100, CZ = 66;
  std::vector<std::vector<int>> cell;
  struct Corner {
    int n;
    const Poly *pad;
    int id;
  };
  std::vector<Corner> corner;
  std::deque<Poly> own;

  static vec3 side(vec3 d) { return {-d.z, 0, d.x}; }  // right hand of a heading
  int add(vec3 p) {
    node.push_back({p, {}});
    return (int)node.size() - 1;
  }
  int join(int a, int b, int kind, float lo, float hi) {
    vec3 e = node[b].p - node[a].p;
    float L = len(e);
    if (a == b || L < .1f) return -1;
    int i = (int)link.size();
    Link l;
    l.a = a;
    l.b = b;
    l.rev = i + 1;
    l.p = node[a].p;
    l.d = e / L;
    l.len = L;
    l.lo = lo;
    l.hi = hi;
    l.kind = kind;
    link.push_back(l);
    l.a = b;
    l.b = a;
    l.rev = i;
    l.p = node[b].p;
    l.d = l.d * -1.f;
    l.lo = -hi;
    l.hi = -lo;
    link.push_back(l);
    node[a].out.push_back(i);
    node[b].out.push_back(i + 1);
    return i;
  }
  // Puts a node on a link at the point nearest q, or returns the end that is close by.
  int split(int i, vec3 q) {
    Link A = link[i];
    float s = clampf(dot(q - A.p, A.d), 0, A.len);
    if (s < 2.5f) return A.a;
    if (A.len - s < 2.5f) return A.b;
    int m = add(A.p + A.d * s), r = A.rev, n = (int)link.size();
    Link f = A, g = link[r];
    link[i].b = m;
    link[i].len = s;
    link[r].b = m;
    link[r].len = A.len - s;
    f.a = m;
    f.p = node[m].p;
    f.len = A.len - s;
    f.rev = r;
    g.a = m;
    g.p = node[m].p;
    g.len = s;
    g.rev = i;
    link.push_back(f);
    link.push_back(g);
    link[i].rev = n + 1;
    link[r].rev = n;
    node[m].out = {n, n + 1};
    return m;
  }
  int nearest(vec3 p, float maxD, int skip = 0) const {  // brute force, for building; skip: bit per kind
    int b = -1;
    float bd = maxD;
    for (size_t i = 0; i < link.size(); i++) {
      const Link &l = link[i];
      if (skip >> l.kind & 1) continue;
      float s = clampf(dot(p - l.p, l.d), 0, l.len), d = len(p - l.p - l.d * s);
      if (d < bd) {
        bd = d;
        b = (int)i;
      }
    }
    return b;
  }
  void tie(int n, float maxD, int kind, int skip) {
    int l = nearest(node[n].p, maxD, skip | 1 << CROSS);
    if (l < 0) return;
    int m = split(l, node[n].p);
    if (m != n) join(n, m, kind, -1, 1);
  }
  std::vector<int> strip(std::vector<vec3> p, int kind, float lo, float hi, bool closed = false) {
    std::vector<int> o;
    for (vec3 q : p) o.push_back(add(q));
    for (size_t i = 0; i + 1 < o.size(); i++) join(o[i], o[i + 1], kind, lo, hi);
    if (closed) join(o.back(), o[0], kind, lo, hi);
    return o;
  }
  // A loop of pavement inside a kerb outline.
  void loop(const Poly &pad, float in, float walk, float y, int id, int kind, const std::function<bool(vec3, vec3)> &skip = nullptr) {
    Poly q = insetPoly(pad, [&](vec2) { return in; });
    if (q.size() < 3) return;
    float sg = polyArea(q) > 0 ? 1.f : -1.f;
    own.push_back(pad);
    std::vector<int> n;
    for (vec2 c : q) {
      n.push_back(add({c.x, y, c.y}));
      corner.push_back({n.back(), &own.back(), id});
    }
    for (size_t i = 0; i < n.size(); i++) {
      int a = n[i], b = n[(i + 1) % n.size()];
      vec3 e = node[b].p - node[a].p;
      if (len(e) < .5f || (skip && skip(node[a].p, node[b].p))) continue;
      vec3 r = side(norm(e));
      vec2 inw = vec2{-e.z, e.x} * sg;
      bool in_ = r.x * inw.x + r.z * inw.y > 0;
      float k = in - .75f, w = walk - in - .45f;
      join(a, b, kind, in_ ? -k : -w, in_ ? w : k);
    }
  }
  static bool inside(const Poly &p, float x, float z) {
    float s = polyArea(p) > 0 ? 1.f : -1.f;
    for (size_t i = 0; i < p.size(); i++) {
      vec2 a = p[i], b = p[(i + 1) % p.size()];
      if (((b.x - a.x) * (z - a.y) - (b.y - a.y) * (x - a.x)) * s < 0) return false;
    }
    return true;
  }
  // Crosswalks: from every corner straight ahead to the nearest corner on the far side of the road.
  void crossings() {
    const vec3 D[4] = {{1, 0, 0}, {-1, 0, 0}, {0, 0, 1}, {0, 0, -1}};
    std::vector<std::vector<int>> grid(CX * CZ);
    for (size_t i = 0; i < corner.size(); i++) grid[cellOf(node[corner[i].n].p)].push_back((int)i);
    for (size_t i = 0; i < corner.size(); i++)
      for (int k = 0; k < 4; k++) {
        vec3 c = node[corner[i].n].p;
        if (inside(*corner[i].pad, c.x + D[k].x * 4, c.z + D[k].z * 4)) continue;
        int best = -1;
        float bd = 36;
        int g = cellOf(c);
        for (int dz = -1; dz <= 1; dz++)
          for (int dx = -1; dx <= 1; dx++) {
            int h = g + dz * CX + dx;
            if (h < 0 || h >= CX * CZ) continue;
            for (int j : grid[h])
              if (corner[j].id != corner[i].id) {
                vec3 e = node[corner[j].n].p - c;
                float a = dot(e, D[k]);
                if (a > 9 && a < bd && len(e - D[k] * a) < 4.2f) {
                  bd = a;
                  best = j;
                }
              }
          }
        if (best <= (int)i) continue;
        vec3 m = (c + node[corner[best].n].p) * .5f;
        int nd = -1;
        float nb = 30;
        for (size_t q = 0; q < gMap.node.size(); q++)
          if (gMap.node[q].signal) {
            float d = len(gMap.node[q].p - m);
            if (d < nb) {
              nb = d;
              nd = (int)q;
            }
          }
        int l = join(corner[i].n, corner[best].n, CROSS, -1.5f, 1.5f);
        if (l >= 0)
          for (int q : {l, l + 1}) {
            link[q].nd = nd;
            link[q].ph = k < 2 ? 0 : 1;
            if (nd >= 0 && len(gMap.node[nd].p - vec3{264, 0, -912}) < 1) {
              const bool r = dot(m - gMap.node[nd].p, side(link[q].d)) > 0;
              link[q].lo = r ? -.2f : -2;
              link[q].hi = r ? 2 : .2f;
            }
          }  // at the rotary they keep off the ring
      }
  }
  static int cellOf(vec3 p) {
    int a = std::max(0, std::min(CX - 1, (int)((p.x - MAP_X0) / CELL))), b = std::max(0, std::min(CZ - 1, (int)((p.z - MAP_Z0) / CELL)));
    return b * CX + a;
  }
  // ---- Melbourne: a pavement along either side of every road, joined at the corners, and walks through squares, lanes and gardens ----
  // Is there room for a person whose feet are at p?
  static bool open(vec3 p) {
    const MelLand &l = melLand();
    for (int k = 0; k < 5; k++) {
      const int i = l.cx(p.x + (k == 1 ? .4f : k == 2 ? -.4f : 0)), j = l.cz(p.z + (k == 3 ? .4f : k == 4 ? -.4f : 0));
      if (!l.on(i, j) || l.outsideAt(i, j)) return false;
      const bool deck = l.deckAt(i, j) && fabsf(l.deckY(i, j) - p.y) < 1.5f;
      if (!deck && l.coverAt(i, j) == MC_WET) return false;
      const int c = j * l.GX + i;
      for (const MelLand::Columns *o : {&l.stand, &l.thin})
        for (uint32_t n = o->first[c]; n < o->first[c + 1]; n++)
          if (MEL_Y0 + o->run[n].b * .5f > p.y + .45f && MEL_Y0 + o->run[n].a * .5f < p.y + 1.9f) return false;
    }
    return true;
  }
  static vec3 onto(float x, float z, float h) { return {x, melLand().level(x, z, h) + .02f, z}; }
  static bool way(vec3 a, vec3 b) {
    const vec3 e = b - a;
    const int n = std::max(1, (int)ceilf(len(flat(e))));
    float was = a.y;
    for (int i = 0; i <= n; i++) {
      const vec3 q = a + e * ((float)i / n), g = onto(q.x, q.z, q.y);
      if (fabsf(g.y - q.y) > .7f || fabsf(g.y - was) > .6f || !open(g)) return false;
      was = g.y;
    }
    return true;
  }
  // Joins two places as far as the way between them is free, with the room there is on either side. road: which side the traffic is on, +1 right, 0 none.
  void lane(int a, int b, int kind, float road = 0) {
    const vec3 p = node[a].p, e = node[b].p - p;
    if (a == b || len(e) < .4f || !way(p, node[b].p)) return;
    const vec3 r = side(norm(flat(e)));
    float room[2];
    for (int s = 0; s < 2; s++) {
      float w = 0;
      while (w < (kind == PLAZA ? 3.f : 1.8f)) {
        bool ok = true;
        for (float t : {.1f, .3f, .5f, .7f, .9f}) {
          const vec3 q = p + e * t + r * ((s ? 1 : -1) * (w + .3f));
          ok &= fabsf(melLand().level(q.x, q.z, q.y) - q.y) < .4f && open(onto(q.x, q.z, q.y));
        }
        if (!ok) break;
        w += .3f;
      }
      room[s] = std::max(.15f, w);
    }
    if (road != 0) {
      float &kerb = room[road > 0], &wall = room[road < 0];
      wall = std::max(wall, .3f);
      kerb = std::min({kerb, 1.f, wall - .1f});
    }
    join(a, b, kind, -room[0], room[1]);
  }
  // A walk through the points given, each put where there is room for it. Gives its places in order.
  std::vector<int> walk(const std::vector<vec2> &p, float h, int kind) {
    std::vector<int> o;
    for (size_t i = 0; i + 1 < p.size(); i++) {
      const vec2 e = p[i + 1] - p[i], r = norm(vec2{-e.y, e.x});
      const int n = std::max(1, (int)(len(e) / 9));
      for (int k = i ? 1 : 0; k <= n; k++) {
        const vec2 q = p[i] + e * ((float)k / n);
        for (float s : {0.f, 1.f, -1.f, 2.f, -2.f, 3.f, -3.f, 4.5f, -4.5f}) {
          const vec3 g = onto(q.x + r.x * s, q.y + r.y * s, h);
          if (!open(g)) continue;
          o.push_back(add(g));
          h = g.y;
          break;
        }
      }
    }
    for (size_t i = 0; i + 1 < o.size(); i++) lane(o[i], o[i + 1], kind);
    return o;
  }
  void attach(int n, float r, int kind) {
    const vec3 p = node[n].p;
    int b = -1;
    float bd = r;
    vec3 at;
    for (size_t i = 0; i < link.size(); i++) {
      const Link &l = link[i];
      if (l.kind == CROSS || l.a == n || l.b == n) continue;
      const vec3 q = l.p + l.d * clampf(dot(p - l.p, l.d), 0, l.len);
      const float d = len(p - q);
      if (d < bd && d > .3f && l.kind != kind && way(p, q)) {
        bd = d;
        b = (int)i;
        at = q;
      }
    }
    if (b < 0) return;
    const int m = split(b, at);
    if (m != n) lane(n, m, kind);
  }
  void buildMelbourne() {
    struct End {
      int road, end;
      vec3 d;
      float off, a;
      int right = -1, left = -1;
    };  // seen from the junction, looking out along the road
    std::vector<std::vector<End>> at(gMap.node.size());
    const float IN = 2.1f;  // the walk is this far from the kerb
    for (int i = 0; i < (int)gMap.road.size(); i++) {
      const Road &r = gMap.road[i];
      for (int e = 0; e < 2; e++) {
        const vec3 d = norm(flat(e ? r.p[r.p.size() - 2] - r.p.back() : r.p[1] - r.p[0]));
        at[e ? r.n1 : r.n0].push_back({i, e, d, r.hw + IN, atan2f(d.z, d.x)});
      }
    }
    std::vector<std::array<std::array<int, 2>, 2>> corner_(gMap.road.size());  // [end][0: right of the road's own heading, 1: left]
    for (int n = 0; n < (int)at.size(); n++) {
      auto &v = at[n];
      std::sort(v.begin(), v.end(), [](const End &a, const End &b) { return a.a < b.a; });
      const vec3 c = gMap.node[n].p;
      auto put = [&](vec3 q) { return add(onto(q.x, q.z, c.y)); };
      if (v.size() == 1) {
        v[0].right = put(c + side(v[0].d) * v[0].off + v[0].d * 1.f);
        v[0].left = put(c - side(v[0].d) * v[0].off + v[0].d * 1.f);
      } else
        for (size_t i = 0; i < v.size(); i++) {  // angles grow to the right, so the right side of one meets the left side of the next
          End &a = v[i], &b = v[(i + 1) % v.size()];
          const vec3 pa = side(a.d) * a.off, pb = side(b.d) * -b.off;
          const float k = cross(a.d, b.d).y;
          vec3 q = (pa + pb) * .5f;
          if (fabsf(k) > .3f) {
            const vec3 w = pb - pa;
            q = pa + a.d * (cross(w, b.d).y / k);
          }
          const float far = std::max(a.off, b.off) * 2.2f;
          if (len(q) > far) q = norm(q) * far;
          a.right = b.left = put(c + q);
        }
      for (End &e : v) {
        corner_[e.road][e.end][e.end ? 1 : 0] = e.right;
        corner_[e.road][e.end][e.end ? 0 : 1] = e.left;
        if (v.size() < 3 || e.right == e.left) continue;
        const vec3 p = node[e.right].p, w = node[e.left].p - p;
        bool dry = true;
        for (float t = 0; t <= 1; t += .1f) dry &= fabsf(melLand().level(p.x + w.x * t, p.z + w.z * t, p.y + w.y * t) - p.y - w.y * t) < .8f;
        if (!dry) continue;
        const int l = join(e.right, e.left, CROSS, -1.5f, 1.5f);
        if (l >= 0)
          for (int q : {l, l + 1}) {
            link[q].nd = gMap.node[n].signal ? n : -1;
            link[q].ph = fabsf(e.d.z) >= fabsf(e.d.x) ? 0 : 1;
          }
      }
    }
    for (int i = 0; i < (int)gMap.road.size(); i++) {
      const Road &r = gMap.road[i];
      for (int s = 0; s < 2; s++) {
        const float sg = s ? -1.f : 1.f;
        const int first = corner_[i][0][s], end = corner_[i][1][s];
        std::vector<int> o{first};
        float left_ = 0, total = 0;
        for (size_t k = 1; k < r.p.size(); k++) total += len(r.p[k] - r.p[k - 1]);
        const float a0 = len(flat(node[first].p - r.p[0])) + 3, a1 = total - len(flat(node[end].p - r.p.back())) - 3;
        float next = a0;
        for (size_t k = 1; k < r.p.size(); k++) {
          const vec3 e = r.p[k] - r.p[k - 1], d = norm(flat(e)), rt = side(d) * sg;
          const float L = len(e);
          for (; next < left_ + L && next < a1; next += 9) {
            const vec3 q = r.p[k - 1] + e * ((next - left_) / L);
            for (float w : {IN, 1.5f, 2.8f, 3.5f, 1.f, 4.3f}) {
              const vec3 g = onto(q.x + rt.x * (r.hw + w), q.z + rt.z * (r.hw + w), q.y);
              if (fabsf(g.y - q.y) > 1.4f || !open(g)) continue;
              o.push_back(add(g));
              break;
            }
          }
          left_ += L;
        }
        o.push_back(end);
        for (size_t k = 0; k + 1 < o.size(); k++) lane(o[k], o[k + 1], SIDE, -sg);
      }
    }
    static const struct {
      int kind;
      float h;
      std::vector<vec2> p;
    } W_[] = {
        // along the Yarra, north and south
        {PATH, 0, {{-226, 366}, {-160, 376}, {-98, 386}, {-40, 393}, {-8, 399}, {18, 407}, {46, 418}, {80, 430}, {118, 449}, {160, 464}, {205, 480}, {240, 488}}},
        {PATH, 0, {{-556, 441}, {-500, 428}, {-442, 419}, {-380, 419}, {-321, 422}, {-260, 436}, {-200, 449}, {-150, 460}, {-112, 453}, {-70, 474}, {-40, 482}}},
        {PATH, 0, {{24, 501}, {60, 508}, {95, 517}, {150, 534}, {200, 548}, {250, 566}}},
        // the squares
        {PLAZA, 9, {{20, 262}, {21, 300}, {23, 343}, {45, 335}, {40, 300}, {30, 288}}},
        {PLAZA, 9, {{62, 262}, {60, 290}, {72, 325}, {60, 340}, {40, 335}}},
        {PLAZA, 8, {{14, 24}, {14, 60}, {16, 96}, {30, 92}, {30, 60}}},
        {PLAZA, 8, {{-22, 640}, {-20, 690}, {-26, 722}, {-60, 724}}},
        // lanes between the blocks
        {PATH, 6, {{-74, 14}, {-74, 60}, {-74, 109}}},
        {PATH, 6, {{-35, 52}, {-35, 109}}},
        {PATH, 6, {{-132, 122}, {-132, 160}}},
        {PATH, 4, {{-132, 196}, {-132, 218}}},
        {PATH, 13, {{180, 122}, {180, 170}, {180, 217}}},
        {PATH, 13, {{95, -218}, {95, -170}, {95, -124}}},
        {PATH, 11, {{155, -450}, {155, -400}, {155, -356}}},
        {PATH, 11, {{194, -450}, {194, -400}, {194, -356}}},
        {PATH, 8, {{118, -340}, {118, -282}}},
        // gardens
        {PATH, 6, {{37, 655}, {44, 690}, {48, 735}, {56, 790}, {54, 830}, {48, 870}}},
        {PATH, 6, {{44, 645}, {62, 668}, {90, 690}, {122, 700}, {160, 726}, {190, 748}}},
        {PATH, 6, {{58, 668}, {74, 720}, {100, 766}, {126, 806}}},
        {PATH, 5, {{58, 832}, {90, 822}, {125, 816}}},
        {PATH, 5, {{40, 600}, {70, 628}, {110, 654}, {150, 676}, {190, 702}}},
        {PATH, 2, {{24, 540}, {40, 566}, {66, 584}, {90, 596}, {130, 610}, {180, 624}, {236, 628}, {290, 628}}},
        {PATH, 2, {{204, 700}, {214, 664}, {230, 634}}},
        {PATH, 2, {{96, 520}, {94, 548}, {84, 580}}},
    };
    std::vector<std::vector<int>> all;
    for (auto &w : W_) all.push_back(walk(w.p, w.h, w.kind));
    for (auto &w : all)
      for (size_t i = 0; i < w.size(); i += 4) attach(w[i], 16, PATH);
    for (auto &w : all)
      if (!w.empty()) attach(w.back(), 16, PATH), attach(w[0], 22, WalkNet::DRIVE);
  }
  void build() {
    if (melbourne()) {
      buildMelbourne();
      index();
    } else
      buildNewYork();
  }
  void buildNewYork() {
    // the city's own blocks; the pavements of 57th Street under the bridge approach belong to the viaduct
    for (auto &b : gMap.block) {
      if (b.special == BK_PARK || (b.special == BK_BRYANT && b.n == 40)) continue;
      int k = 0;
      for (auto &p : b.pad)
        if (fabsf(polyArea(p)) > 260)
          loop(p, 2.4f, 5.1f, CURB, b.id * 4 + k++, SIDE,
               [](vec3 a, vec3 c) { return fabsf(a.z - BR_Z) < 14 && fabsf(c.z - BR_Z) < 14 && std::min(a.x, c.x) < avX(A10) - 9; });
    }
    {
      Poly pk = {{272, -1405}, {784, -1405}, {784, -921}, {272, -921}};
      loop(pk, 2.4f, 4.7f, CURB, 9000, SIDE);
      for (int s = 0; s < 2; s++) {
        float z = stZ(60) + 8.4f;
        int l = nearest({s ? 781.6f : 274.4f, CURB, z}, 3);
        if (l >= 0) corner.push_back({split(l, {s ? 781.6f : 274.4f, CURB, z}), corner.back().pad, 9000});
      }
    }
    auto stops = [&](float x, float z0, float z1, float y, int kind, float lo, float hi, std::vector<float> at, float out, int id) {
      std::vector<vec3> p{{x, y, z0}};
      std::sort(at.begin(), at.end());
      for (float z : at)
        if (z > z0 + 3 && z < z1 - 3) p.push_back({x, y, z});
      p.push_back({x, y, z1});
      own.push_back({{x - out, z0}, {x + out, z0}, {x + out, z1}, {x - out, z1}});
      const Poly *pad = &own.back();
      auto n = strip(p, kind, lo, hi);
      for (int q : n) corner.push_back({q, pad, id});
      return n;
    };
    std::vector<float> zs;
    for (int n = ST_LO; n <= ST_HI; n++)
      for (float s : {-1.f, 1.f}) zs.push_back(stZ(n) + s * (stHW(n) + 2.4f));
    const float RZ = RAMP_FOOT.z, G = RAMP_HW + 3;
    for (vec2 z : {vec2{-985, RZ - G}, vec2{RZ + G, 1000}}) {
      stops(-454.9f, z.x, z.y, CURB, SIDE, -.6f, 1.0f, zs, 3, 9001);
      std::vector<vec3> p;
      for (float a = z.x + 4; a < z.y; a += 38) p.push_back({-471.5f, CURB, a});
      auto n = strip(p, PIER, -3.2f, 3.2f);
      for (size_t i = 1; i < n.size(); i += 3) tie(n[i], 20, PIER, 1 << PIER);
    }
    {
      const float x = avX(A1) + 8 + 2.4f;
      float z = stZ(ST_HI);
      for (int s : {59, 42, 34, 32}) {
        float e = s == 32 ? stZ(33) : stZ(s) - stHW(s);
        stops(x, z + 2.4f, e - 2.4f, CURB, SIDE, -1.7f, 1.7f, zs, 3, 9100 + s);
        z = s == 32 ? 0 : stZ(s) + stHW(s);
      }
    }
    // Jersey: two columns of blocks, and one pavement along either edge of town
    std::vector<float> nz;
    for (float q : NJ_ST)
      for (float s : {-1.f, 1.f}) nz.push_back(q + s * (NJ_HW + 1.7f));
    const float NY = NJ_Y + CURB;
    for (int k = 0; k < 9; k++)
      for (int c = 0; c < 2; c++) {
        float a = NJ_ST[k] + NJ_HW, b = NJ_ST[k + 1] - NJ_HW;
        if (!c && k == 2) a = BR_Z + TOLL_HW;
        if (!c && k == 1) b = BR_Z - TOLL_HW;
        Poly q = c ? Poly{{NJ_AV[2] + NJ_HW, a}, {NJ_AV[1] - NJ_HW, a}, {NJ_AV[1] - NJ_HW, b}, {NJ_AV[2] + NJ_HW, b}}
                   : Poly{{NJ_AV[1] + NJ_HW, a}, {NJ_AV[0] - NJ_HW, a}, {NJ_AV[0] - NJ_HW, b}, {NJ_AV[1] + NJ_HW, b}};
        loop(q, 1.8f, 3.5f, NY, 9200 + k * 2 + c, TOWN);
      }
    for (int s = 0; s < 2; s++) {
      float x = s ? NJ_AV[0] + NJ_HW + 2 : NJ_AV[2] - NJ_HW - 1.8f, h = s ? BR_HW + 3 : 11;
      stops(x, NJ_ST[0], BR_Z - h, NY, TOWN, -1.2f, 1.2f, nz, 3, 9300 + s * 4);
      stops(x, BR_Z + h, NJ_ST[9], NY, TOWN, -1.2f, 1.2f, nz, 3, 9301 + s * 4);
    }
    crossings();
    for (int k = 0; k < (int)link.size(); k += 2)
      if (link[k].kind == CROSS && link[k].p.x < NJ_SHORE && link[k].nd >= 0 && len(gMap.node[link[k].nd].p - link[k].p) > 24) link[k].nd = link[k + 1].nd = -1;
    // the bridge, with a gap to look both ways where the ramps join
    for (float s : {-1.f, 1.f}) {
      int last = -1;
      float w0 = s > 0 ? -559 : -566, w1 = s > 0 ? -535 : -550;
      std::vector<float> xs;
      for (float x = -104; x > w1 + 6; x -= 24) xs.push_back(x);
      xs.push_back(w1 + 3);
      xs.push_back(w0 - 3);
      for (float x = w0 - 24; x > BR_X2 + 6; x -= 24) xs.push_back(x);
      xs.push_back(BR_X2 - 1);
      for (float x : xs) {
        int n = add({x, x < BR_X2 ? NY : bridgeY(x) + .17f, BR_Z + s * 11.5f});
        if (last >= 0)
          join(last, n, x == w0 - 3 ? CROSS : DECK, -.75f, .75f);
        else
          tie(n, 16, SIDE, 0);
        last = n;
      }
      tie(last, 45, TOWN, 1 << DECK);
    }
    // Central Park
    const auto &ways = ParkPlan::ways();
    size_t first = node.size();
    for (auto &w : ways) {
      std::vector<vec3> p;
      int n = (int)w.p.size(), k = w.road ? 4 : 3;
      for (int i = 0; i < n; i += k) p.push_back({w.p[i].x, terrainY(w.p[i].x, w.p[i].y) + .02f, w.p[i].y});
      if ((n - 1) % k) p.push_back({w.p[n - 1].x, terrainY(w.p[n - 1].x, w.p[n - 1].y) + .02f, w.p[n - 1].y});
      bool loop_ = &w == &ways[0];
      if (loop_) p.pop_back();
      float h = w.w * .5f - .45f;
      auto o = strip(p, w.road ? DRIVE : PATH, -h, h, loop_);
      if (!loop_)
        for (int e : {o.front(), o.back()}) {
          int b = -1;
          float bd = 12;
          for (size_t i = 0; i < node.size(); i++)
            if (std::find(o.begin(), o.end(), (int)i) == o.end()) {
              float d = len(node[i].p - node[e].p);
              if (d < bd && i >= first) {
                bd = d;
                b = (int)i;
              }
            }
          if (b >= 0)
            join(e, b, PATH, -h, h);
          else
            tie(e, 9, PATH, 1 << PATH | 1 << DRIVE);
        }
    }
    // the skate block: a loop through the plaza, and ways over the closed street
    auto pl = strip({{-.5f, CURB, 10.4f},
                     {.8f, CURB, 14.4f},
                     {-1.f, CURB, 27},
                     {-1, CURB, 36},
                     {6.4f, CURB, 37.2f},
                     {7, CURB, 41},
                     {-7.4f, 1.4f, 41},
                     {-20, 1.4f, 37.4f},
                     {-34.4f, 1.4f, 36},
                     {-34.2f, CURB, 26.6f},
                     {-35.6f, CURB, 21.6f},
                     {-31, CURB, 15},
                     {-22, CURB, 14.1f},
                     {-12, CURB, 14.7f}},
                    PLAZA, -.8f, .8f, true);
    tie(pl[0], 6, PLAZA, 1 << PLAZA);
    tie(pl[12], 9, PLAZA, 1 << PLAZA);
    for (float x : {-37.f, 6.f, 30.f, 47.f}) {
      int a = nearest({x, CURB, -8.4f}, 3, 1 << PLAZA), b = nearest({x, CURB, 8.4f}, 3, 1 << PLAZA);
      if (a < 0 || b < 0) continue;
      a = split(a, {x, CURB, -8.4f});
      b = split(b, {x, CURB, 8.4f});
      join(a, b, PLAZA, -1.4f, 1.4f);
    }
    index();
  }
  void index() {
    cell.assign(CX * CZ, {});
    for (int i = 0; i < (int)link.size(); i++)
      if (link[i].rev > i) {
        int last = -1;
        const Link &l = link[i];
        for (float s = 0;; s += 10) {
          int c = cellOf(l.p + l.d * std::min(s, l.len));
          if (c != last) cell[c].push_back(i);
          last = c;
          if (s >= l.len) break;
        }
      }
    corner.clear();
    own.clear();
  }
  template <class F>
  void near(vec3 p, float r, F &&fn) const {
    int a0 = (int)((p.x - r - MAP_X0) / CELL), a1 = (int)((p.x + r - MAP_X0) / CELL), b0 = (int)((p.z - r - MAP_Z0) / CELL),
        b1 = (int)((p.z + r - MAP_Z0) / CELL);
    for (int b = std::max(0, b0); b <= std::min(CZ - 1, b1); b++)
      for (int a = std::max(0, a0); a <= std::min(CX - 1, a1); a++)
        for (int i : cell[b * CX + a]) fn(i);
  }
  // The stretch of pavement nearest to p, -1 when there is none within r. s: how far along it.
  int find(vec3 p, float r, float *s = nullptr) const {
    int b = -1;
    float bd = r, bs = 0;
    near(p, r, [&](int i) {
      const Link &l = link[i];
      float q = clampf(dot(p - l.p, l.d), 0, l.len), d = len(p - l.p - l.d * q) + (l.kind == CROSS ? 2 : 0);
      if (d < bd) {
        bd = d;
        b = i;
        bs = q;
      }
    });
    if (s) *s = bs;
    return b;
  }
};
