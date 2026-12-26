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
