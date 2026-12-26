  // ---- fronts of the city on the sides of shapes ----
  // A lot that is there only for one front, so that the ground floors of the city can draw it. What the city takes from the place comes from the front itself:
  // it looks the same wherever its shape is carried.
  static Lot frontLot(const Shape &s, const WallFront &q, float high) {
    Lot l{};
    l.p = {{4000, 4000}};  // nowhere: upperLook asks
    l.use = US_RETAIL, l.floors = 0, l.seed = q.look, l.style = 0;
    l.G = q.h / 1000.f, l.F = 3.4f, l.H = high;
    l.wall = (unsigned)s.colour, l.trim = (unsigned)q.trim, l.mat = M_FACADE;
    return l;
  }
  // How many different ones there are of what a front shows: names of shops, hotels, shows, or numbers.
  static int frontArts(const FrontDef &d) {
    return d.kind == MD_SHOP      ? (int)fascias().size()
           : d.kind == MD_HOTEL   ? (int)inns().size()
           : d.kind == MD_THEATRE ? (int)shows().size()
                                  : std::max(1, d.arts);
  }
  // out: how far before the wall, for a picture of one that is not there yet.
  void sideFront(const Edit &e, const ShapeBody &b, const WallFront &q, bool far, float out = 0) {
    ShapeBody::Wall w;
    if (!b.wall(e.shape, q.side, w)) return;
    const vec3 f = yawDir(e.yaw), r{-f.z, 0, f.x}, u = f * (float)w.ux + r * (float)w.uz, n = cross(u, vec3{0, 1, 0});
    const double x = q.x / 1000.;
    MB m = facade(e.p + f * (float)w.x(x, -out) + r * (float)w.z(x, -out), u, n);
    const Lot l = frontLot(e.shape, q, (float)w.high);
    const float W_ = q.w / 1000.f;
    const bool was = farView;
    farView = far, signTop = (float)w.high, askedShape = q.form - 1;
    int seed = 1000 + q.look * 7919 + q.art * 131;
    if (q.def().kind == MD_GATE)
      while (!Rng(seed).chance(.7f)) seed++;  // with its shutter down: the yard behind an open one is deeper than most shapes
    const size_t first = mesh.v.size();
    module(m, l, {q.def().kind, 0, W_, q.art % frontArts(q.def())}, seed, 3.9f);
    if (!far && q.def().kind != MD_BANK && l.G + .16f <= l.H) {  // the ledge over the ground floor, as Kit::raise puts it there
      m.st = S(l.trim, M_STONE, .7f, 0, 1);
      m.bbox({0, l.G - .08f, 0}, {W_, l.G + .16f, .2f});
    }
    farView = was, signTop = 1e9f, askedShape = -1;
    if (far) return;
    // What is bare wall in it goes on as the wall of the shape: the same finish, and the same pattern without a break.
    const Finish of = wallOf(l), to = shapeFinish(e.shape);
    const uint8_t c[4] = {MB::b8(of.col.x), MB::b8(of.col.y), MB::b8(of.col.z), 255},
                  k[4] = {(uint8_t)of.mat, MB::b8(of.rough), MB::b8(of.emis), MB::b8(of.param)};
    const TexFit *skin = e.shape.skinOf(q.side);
    const vec3 t = norm(cross(vec3{0, 1, 0}, n));
    for (size_t i = first; i < mesh.v.size(); i++) {
      Vtx &v = mesh.v[i];
      if (memcmp(v.c, c, 4) || memcmp(v.m, k, 4)) continue;
      v.m[0] = (uint8_t)to.mat, v.m[1] = MB::b8(to.rough), v.m[2] = MB::b8(to.emis), v.m[3] = MB::b8(to.param);
      const vec2 on{dot(v.p - e.p, t), v.p.y - e.p.y};
      if (dot(v.n, n) > .99f) v.uv = skin ? skin->at(on) : on, v.c[3] = OWN_PATTERN;
    }
  }

  // ---- what is above them: rows of windows, and the edge of the roof. As Kit::raise and Kit::roof do it for a house ----
  static Finish aboveTar(const WallAbove &q) {
    static const unsigned tar[] = {0x3c3a38, 0x4a4744, 0x5e5850, 0x8a8a86, 0x55504a};
    return S(tar[q.look % 5], M_ROOF, .9f);
  }
  static Lot aboveLot(const WallAbove &q, float high) {
    Lot l{};
    l.p = {{4000, 4000}};  // nowhere: the look follows from the seed alone
    l.use = q.def().use, l.seed = q.look, l.mat = q.def().style < 0 ? M_CURTAIN : M_FACADE, l.style = q.def().style < 0 ? q.look % 6 : q.def().style;
    l.G = q.first / 1000.f, l.F = q.floor / 1000.f, l.H = high, l.floors = (int)((high - l.G) / l.F + .05f);
    l.wall = (unsigned)q.wall, l.trim = (unsigned)q.trim;
    return l;
  }
  void sideAbove(const Edit &e, const ShapeBody &b, const WallAbove &q, bool far) {
    ShapeBody::Wall wall;
    if (!b.wall(e.shape, q.side, wall)) return;
    const vec3 f = yawDir(e.yaw), r{-f.z, 0, f.x}, u = f * (float)wall.ux + r * (float)wall.uz, n = cross(u, vec3{0, 1, 0});
    const vec3 foot = e.p + f * (float)wall.ax + r * (float)wall.az;
    MB m = facade(foot, u, n);
    const float w = (float)wall.L, H = (float)wall.high;
    const Lot l = aboveLot(q, H);
    UpperLook o = upperLook(l);
    if (q.win && l.mat == M_FACADE) o.win = q.win - 1;
    if (q.roof > 1) o.edge = q.roof - 2;
    const bool was = farView, small = smallHouse(l);
    farView = far;
    float y0 = l.G;
    if (!far && small && w > 3 && y0 + l.F < H - .1f) {
      upperFloor(m, l, o, w, y0, l.seed + q.side);
      y0 += l.F;
    }
    if (!l.floors) {  // no room for one: a wall with the edge of a roof, as over shops with nothing above them
      m.st = wallOf(l);
      flatWall(m, 0, w, y0, H);
    } else {
      if (y0 < H - .1f) windows(m, l, w, 0, w, y0, H, 0, &o);
      upperDress(m, l, o, w, l.G, H, true);
    }
    if (hasEscape(l, w) && l.G > 3.2f && l.floors) {  // its ladder hangs down 3 m
      const float ew = std::min(w * .55f, 4.2f);
      escapeLite(m, (w - ew) * .5f, ew, l.G, l.floors, l.F, l.seed);
    }
    if (!far && l.G > .3f) {
      m.st = S(l.trim, M_STONE, .7f, 0, 1);
      m.bbox({0, l.G - .08f, 0}, {w, l.G + .16f, .2f});
    }
    if (q.roof && H > e.size.y - .001f) {  // the side goes up to the roof
      const float ph = l.H < 9 ? .6f : .85f;
      MB t = facade(foot + vec3{0, H, 0}, u, n);
      if (o.edge == RE_MANSARD)
        mansard(t, l, w, o);
      else {
        t.st = S(rgb(small ? l.wall : l.trim) * .95f, small ? M_BRICK : M_STONE, .9f, 0, .5f);
        flatWall(t, 0, w, 0, ph);
        if (!far) {
          t.quad({w, 0, -.28f}, {0, 0, -.28f}, {0, ph, -.28f}, {w, ph, -.28f});
          t.st = S(rgb(l.trim) * .9f, M_STONE, .8f, 0, 1);
          t.bbox({0, ph, -.32f}, {w, ph + .08f, .04f}, 3);
        }
        roofEdge(t, l, o, w, ph);
      }
    }
    farView = was;
  }
