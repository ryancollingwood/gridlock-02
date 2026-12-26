  void protoProp(int k) {  // prototypes stand on y = 0 and face +x
    const float y0 = CURB;
    bool shift = true;
    apart = true;
    switch (k) {  // the old block's fixtures were drawn standing on its sidewalk
      case PR_LAMP:
        lamp(0, 0, 0);
        break;
      case PR_HYDRANT:
        hydrant(0, 0, 0);
        break;
      case PR_MAILBOX:
        mailbox(0, 0, 0);
        break;
      case PR_NEWSBOX:
        newsbox(0, 0, 0, 1);
        break;
      case PR_NEWS2:
      case PR_NEWS3:
      case PR_NEWS4:
        newsbox(0, 0, 0, k == PR_NEWS2 ? 0 : k - PR_NEWS2 + 1);
        break;
      case PR_TRASH:
        trash(0, 0);
        break;
      case PR_PHONE:
        payphone(0, 0, 0);
        break;
      case PR_METER:
        meter(0, 0, 0);
        break;
      case PR_SHELTER:
        busShelter(0, 0, 0);
        break;
      case PR_BIKERACK:
        bikeRack(0, 0, 0, 2);
        break;
      case PR_HOTDOG:
        hotdog(0, 0, 0);
        break;
      case PR_AFRAME:
        aFrame(0, 0, 0, tPosters[5]);
        break;
      default:
        shift = false;
        break;
    }
    if (shift) {
      for (auto &v : mesh.v) v.p.y -= y0;
      for (auto &v : glass.v) v.p.y -= y0;
      for (auto &s : sol) {
        s.y0 -= y0;
        s.ya -= y0;
        s.yb -= y0;
      }
      for (auto &r : rails)
        for (auto &p : r.p) p.y -= y0;
      for (auto &e : emit) e.p.y -= y0;
      return;
    }
    switch (k) {
      case PR_SIGNAL:
        mastArm(false);
        break;
      case PR_SIGNAL_B:
        mastArm(true);
        break;
      case PR_SIGPOLE:
        shortSignal();
        break;
      case PR_CONE:
        cone(0, 0);
        solid(SOL_CYL, {0, 0, 0}, {.13f, 0, .13f}, 0, 0, .62f, .62f, SF_WOOD, true);
        break;
      case PR_SAWHORSE:
        sawhorse(0, 0, 0);
        break;
      case PR_BENCH:
        bench(0, 0, 0);
        break;
      case PR_TREE_A:
        tree(0, 0, 7.5f, 0xb7a52a, 31, true, 430);
        break;
      case PR_TREE_B:
        tree(0, 0, 7, 0xd99a1e, 32, true, 430);
        break;
      case PR_TREE_C:
        tree(0, 0, 8.2f, 0xc8761c, 33, true, 430);
        break;
      case PR_DUMPSTER:
        dumpster(0, 0, 0, 0x24553a, 1);
        break;
      case PR_JERSEY:
        jersey(0, 0, 0, 4, 0xb8b2a6, 0);
        break;
      case PR_GARBAGE:
        garbage(0, 0, 8, 4);
        break;
      case PR_SIGNPOST:
        signPost();
        break;
      case PR_SHED:
        shedBay();
        break;
      case PR_NEWSSTAND:
        newsstand();
        break;
      case PR_CART:
        foodCart();
        break;
      case PR_PLANTER:
        roundPlanter();
        break;
      case PR_TOLLARM:
        tollArm();
        break;
      default:
        break;
    }
  }
  void farTree(vec3 p, unsigned leaf) {
    MB m = mb();
    m.st = S(0x4a3a2c, M_WOOD, .9f, 0, 1);
    m.cyl(p, p + vec3{0, 4.6f, 0}, .13f, .08f, 3, false);
    m.crown(p + vec3{0, 5.4f, 0}, {1.75f, 2.0f, 1.75f}, rgb(leaf), p.x + p.z);
  }
  // Posts, props and people magnets along the kerbs of a block; from afar only the trees.
  void sidewalkLife(const Block &b, const std::vector<Lot> &lots, const std::vector<Houses::Change> &ch = {}) {
    Street st = furnish(b, lots);
    refit(st, b, lots, ch);
    static const unsigned lf[] = {0xb7a52a, 0xd99a1e, 0xc8761c};
    if (farView) {
      for (auto &i : st.item)
        if (i.kind >= PR_TREE_A && i.kind <= PR_TREE_C) farTree(i.p, lf[i.kind - PR_TREE_A]);
      return;
    }
    if (b.special == BK_CITY) {
      size_t k = 0;
      for (auto &p : b.pad) {
        pavement(p, st.cut, k, true);
        k += sides(p).size();
      }
    }
    for (auto &i : st.item) {
      if (i.kind < PR_COUNT)
        prop(i.kind, i.p, i.yaw);
      else if (i.kind == IT_SUBWAY)
        station(i.p, i.yaw);
      else if (i.kind == IT_VENT)
        vent(i.p, i.yaw);
      else if (i.kind == IT_STEAM)
        steamStack(i.p.x, i.p.z);
    }
    posts(b);
  }
  void posts(const Block &b) {
    for (auto &c : corners(b)) {
      if (b.special == BK_BRYANT && (c.p.z < stZ(b.n + 1) || c.p.z > stZ(b.n))) continue; /* its other half does that corner */
      if (c.kind >= 1 && c.kind <= 3)
        prop(c.kind == 1 ? PR_SIGNAL : c.kind == 2 ? PR_SIGNAL_B : PR_SIGPOLE, c.p, c.yaw);
      else if (c.kind == 4)
        cornerLamp(c);
    }
  }
  void openGround(const Lot &l, int salt) {
    if (l.use == US_PARKING)
      parkingLot(l, salt);
    else if (l.use == US_POCKET)
      pocket(l);
    else if (l.use == US_SITE)
      site(l);
  }
  void cityBlock(const Block &b) {
    roads(avX(b.i), avX(b.i + 1), stZ(b.n + 1), stZ(b.n));
    const auto lots = plan(b);
    const auto ch = changes(b.id);
    if (farView)
      for (auto &p : b.pad) pavement(p, {}, 0, false);
    sidewalkLife(b, lots, ch);
    for (size_t i = 0; i < lots.size(); i++) {
      const Houses::Change *c = changed(ch, i);
      if (c) cleared(*c);
      const Lot &l = c ? c->lot : lots[i];
      if (l.tier.empty())
        openGround(l, b.id);
      else
        raise(l, b.id);
    }
    if (!farView) yards(b, lots, ch);
  }
  // Courtyards between the rows: board fences, a tree, laundry lines.
  void yards(const Block &b, const std::vector<Lot> &lots, const std::vector<Houses::Change> &ch) {
    Rng r(b.id + 7);
    for (auto &p : b.pad) {
      Poly in = insetPoly(p, [](vec2 n) { return walkDepth(n) + .5f; });
      if (in.size() >= 3) padPoly(in, CURB + .006f, S(0x7c766c, M_STONE, .95f, 0, .5f), Finish(), 0);
    }
    int hung = 0;
    for (auto &l : lots)
      for (size_t i = 0; i < l.p.size(); i++)
        if (l.face[i] == FC_REAR && (l.use == US_TENEMENT || l.use == US_BROWNSTONE) && r.chance(.8f)) {
          vec2 a = l.p[i], e = l.p[(i + 1) % l.p.size()], d = norm(e - a), n{-d.y, d.x};
          vec2 q = a + n * 6.f;
          bool hit = false;
          for (auto &o : lots)
            if (inside(o.p, q) || inside(o.p, a + n * 3.f)) hit = true;
          if (hit || fabsf(d.x) < .9f) continue;
          const Mark before = mark();  // chance goes on as if nothing had changed
          MB m = mb();
          m.st = S(0x6a5a46, M_WOOD, .9f);
          vec3 A{a.x, CURB, a.y}, B{q.x, CURB, q.y};
          float yf = atan2f(B.z - A.z, B.x - A.x);
          m.X = mAt((A + B) * .5f, yf);
          m.box({0, .95f, 0}, {len(B - A) * .5f, .95f, .03f}, 4);
          m.X = mat4();
          solid(SOL_BOX, (A + B) * .5f, {len(B - A) * .5f, 0, .05f}, yf, 0, CURB + 1.9f, CURB + 1.9f, SF_WOOD, true);
          if (r.chance(.25f)) {
            vec2 t = (a + e) * .5f + n * 4.f;
            prop(PR_TREE_A + r.i(3), {t.x, CURB, t.y}, r.r(0, 6));
          }
          if (hung < 3 && len(e - a) > 6 && r.chance(.3f)) {
            hung++;
            vec2 f = e - d * .5f, g = f + n * 7.f;
            laundry({f.x, 9, f.y}, {g.x, 9.2f, g.y}, r.i(99));
          }
          const size_t own = (size_t)(&l - lots.data());
          const vec2 half = (a + e) * .5f;
          if (inYardOf(ch, own, a + n * .3f, q) || inYardOf(ch, own, half + n * .3f, half + n * 7.f)) back(before);
        }
  }
  void blockNear(const Block &b) {
    if (b.special == BK_SKATE) {
      skateNear(b);
      return;
    }
    if (specialNear(b)) {
      posts(b);
      return;
    }
    cityBlock(b);
  }
  void blockFar(const Block &b) {
    farView = true;
    if (b.special == BK_SKATE) {
      skateFar(b);
      return;
    }
    if (specialFar(b)) return;
    cityBlock(b);
  }

  // ---- where the map ends: one more row of blocks beyond 33rd and 60th Street, then the skyline ----
  static Block beyond(bool north, int i) {
    Block b;
    b.id = 900 + (north ? 40 : 0) + i;
    b.i = i;
    b.n = north ? ST_HI : ST_LO - 1;
    b.special = BK_CITY;
    b.x0 = avX(i) + avHW(i);
    b.x1 = avX(i + 1) - avHW(i + 1);
    b.z0 = stZ(b.n + 1) + 6;
    b.z1 = stZ(b.n) - 6;
    b.pad = {{{b.x0, b.z0}, {b.x1, b.z0}, {b.x1, b.z1}, {b.x0, b.z1}}};
    return b;
  }
  // Between the last avenue and the water at both ends of the map: a strip of park with a path and a railing on the quay.
  void riverEnd(bool west, float x0, float x1, float z0, float z1) {
    const float a = west ? x0 : avX(A1) + 8, b = west ? avX(A12) - 13 : x1, q = west ? x0 : x1, s = west ? 1.f : -1.f;
    MB m = mb();
    Rng r((int)(x0 + z0));
    padPoly({{a, z0}, {b, z0}, {b, z1}, {a, z1}}, CURB, S(0xb4aca0, M_SIDEWALK, .9f), S(0xa09a92, M_STONE, .8f, 0, 1), CURB);
    if (!farView) solidBox({a, -.5f, z0}, {b, CURB, z1}, SF_CONCRETE);
    lawn(std::min(q + s * 5, west ? b - 3.4f : a + 3.4f), std::max(q + s * 5, west ? b - 3.4f : a + 3.4f), z0, z1, CURB + .02f);
    m.st = S(0x7c766a, M_STONE, .95f, 0, .6f);
    if (west)
      m.quad({q, RIVERBED, z0}, {q, RIVERBED, z1}, {q, CURB, z1}, {q, CURB, z0});
    else
      m.quad({q, RIVERBED, z1}, {q, RIVERBED, z0}, {q, CURB, z0}, {q, CURB, z1});
    for (float z = z0 + 6; z < z1 - 4; z += 9)
      grove(r.r(std::min(q + s * 8, west ? b - 6 : a + 6), std::max(q + s * 8, west ? b - 6 : a + 6)), CURB, z + r.r(-2, 2), r.r(7, 11), fall(r),
            (int)(z + x0) & 1023, !farView);
    const float x = q + s * .4f;
    m.st = S(0x3c4a4a, M_METAL, .5f, 0, .3f);
    for (float y : {.4f, .72f, 1.03f}) strut(m, {x, CURB + y, z0}, {x, CURB + y, z1}, .08f, .06f);
    if (farView) return;
    for (float z = z0; z < z1; z += 2.5f) m.box({x, CURB + .5f, z}, {.04f, .5f, .04f}, 12);
    solidBox({x - .05f, 0, z0}, {x + .05f, CURB + 1.06f, z1}, SF_METAL, true);
    for (float z = z0 + 12; z < z1 - 24; z += 26) {
      prop(PR_LAMP, {q + s * 4.4f, CURB, z}, west ? PI : 0);
      prop(PR_BENCH, {q + s * 1.7f, CURB, z + 8}, west ? -PI / 2 : PI / 2);
    }
  }
  void edge(bool north, int i, float x0, float x1, float z0, float z1) {
    roads(x0, x1, z0, z1);
    const float road = north ? stZ(ST_HI) : stZ(ST_LO);
    MB m = mb();
    Block b = beyond(north, i);
    if (i < 0 || i + 1 >= AV_N)
      riverEnd(i < 0, x0, x1, z0, z1);
    else {
      auto lots = plan(b);
      if (farView) pavement(b.pad[0], {}, 0, false);
      sidewalkLife(b, lots);
      for (auto &l : lots) {
        if (l.tier.empty())
          openGround(l, b.id);
        else
          raise(l, b.id);
      }
    }
    Rng r(b.id * 3);
    float zb = north ? z0 : z1 - 22;
    const float sw = (x1 - x0) / roundf((x1 - x0) / 22), bw = sw - 1;
    for (float x = x0; x < x1 - 1; x += sw) {
      float h = 14 + r.r(0, 24) + centre(x, road) * 70;
      m.st = S(rgb(0x8a7c6a) * r.r(.7f, 1.2f), M_FACADE, .9f, 0, r.i(5) / 8.f);
      for (float q : {zb, zb + 22}) {
        MB w = facade({q > zb ? x : x + bw, 0, q}, {q > zb ? 1.f : -1.f, 0, 0}, {0, 0, q > zb ? 1.f : -1.f});
        w.st = m.st;
        float u = r.i(60) * 64.f;
        w.quadUV({0, 0, 0}, {bw, 0, 0}, {bw, h, 0}, {0, h, 0}, {u, 3.4f, u + bw + 1.4f, h + 3.4f});
      }
      m.bbox({x, 0, zb}, {x + bw, h, zb + 22}, 48 | 4 | 8);
      m.st = S(0x5e5850, M_ROOF, .95f);
      m.quad({x, h, zb + 22}, {x + bw, h, zb + 22}, {x + bw, h, zb}, {x, h, zb});
    }
    if (!farView) solidBox({x0, 0, north ? z0 : z1 - 22}, {x1, 60, north ? z0 + 22 : z1}, SF_CONCRETE);
  }
  void edgeNear(bool north, int i, float x0, float x1, float z0, float z1) { edge(north, i, x0, x1, z0, z1); }
  void edgeFar(bool north, int i, float x0, float x1, float z0, float z1) {
    farView = true;
    edge(north, i, x0, x1, z0, z1);
  }
