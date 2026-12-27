  // ---- what a level can add ----
  // One edge after another round the top of a box, those that are long enough for a board.
  void topEdges(const Edit &e, int surf, const char *name) {
    const vec3 f = yawDir(e.yaw), r{-f.z, 0, f.x}, c = e.p + vec3{0, e.size.y, 0}, a = f * (e.size.x * .5f), b = r * (e.size.z * .5f);
    if (e.size.x >= 1)
      for (float s : {-1.f, 1.f}) rail({c + b * s - a, c + b * s + a}, surf, name);
    if (e.size.z >= 1)
      for (float s : {-1.f, 1.f}) rail({c + a * s - b, c + a * s + b}, surf, name);
  }
  static Finish shapeFinish(const Shape &s) {
    static const Finish f[] = {S(0, M_STONE, .85f, 0, .4f), S(0, M_BRICK, .9f),          S(0, M_STONE, .8f, 0, .9f), S(0, M_METAL, .45f, 0, .6f), S(0, M_METAL, .62f, 0, .25f),
                               S(0, M_WOOD, .8f),           S(0, M_ROOF, .9f),           S(0, M_CURTAIN, .1f),      S(0, M_PLAIN, .6f)};
    static_assert(sizeof f / sizeof *f == SHAPE_LOOK_N, "every look needs a finish");
    Finish o = f[s.look];
    o.col = rgb((unsigned)s.colour);
    return o;
  }
  // A shape, out of the same rings of points as its solids. far: with fewer of them, and nothing to stand on.
  void shape(const Edit &e, bool far = false) {
    ShapeBody b;
    if (b.make(e.shape, e.size, far ? ShapeBody::FAR : ShapeBody::FINE)) return;
    const size_t first = mesh.v.size();
    MB m = mb();
    m.X = mAt(e.p, e.yaw);
    m.st = shapeFinish(e.shape);
    const int n = b.sides(), top = b.rings() - 1;
    // Which way each piece faces. Where a curve goes on, or two meet so flatly that one would hardly see it, the light goes round them without an edge.
    std::vector<vec3> face((size_t)(n * top));
    auto at = [&](int j, int k) -> vec3 & { return face[(size_t)(k * n + (j + n) % n)]; };
    for (int k = 0; k < top; k++)
      for (int j = 0; j < n; j++) {
        const vec3 u = b.at(j + 1, k + 1) - b.at(j, k), v = b.at(j, k + 1) - b.at(j + 1, k), q = cross(v, u);
        at(j, k) = len(q) > 1e-7f ? norm(q) : vec3{0, 0, 0};
      }
    std::vector<float> round_((size_t)n + 1, 0.f), high((size_t)top + 1, 0.f);  // metres round it and up it, for what is printed on it
    for (int j = 0; j < n; j++) round_[(size_t)j + 1] = round_[(size_t)j] + len(b.at(j + 1, 0) - b.at(j, 0));
    for (int k = 0; k < top; k++) high[(size_t)k + 1] = high[(size_t)k] + len(b.at(0, k + 1) - b.at(0, k));
    auto normal = [&](int j, int k, int dj, int dk) {  // of the corner of piece j, k that lies towards dj, dk
      const vec3 own = at(j, k);
      vec3 sum = own;
      const bool bent = b.out[(size_t)((dj > 0 ? j + 1 : j) % n)].soft;
      const int k1 = k + dk;
      const bool up = k1 >= 0 && k1 < top, curved = up && b.up[(size_t)(dk > 0 ? k + 1 : k)].soft;
      auto join = [&](vec3 o, bool soft) {
        if (dot(o, o) > 0 && (soft ? dot(o, own) > .2f : dot(o, own) > .88f)) sum += o;
      };
      join(at(j + dj, k), bent);
      if (up) join(at(j, k1), curved), join(at(j + dj, k1), bent && curved);
      return norm(sum);
    };
    for (int k = 0; k < top; k++)
      for (int j = 0; j < n; j++) {
        const vec3 own = at(j, k);
        if (dot(own, own) == 0) continue;
        const bool curve = b.out[(size_t)j].soft || b.out[(size_t)((j + 1) % n)].soft;
        vec3 t, w;
        if (fabsf(own.y) > .75f) {  // as MB::quad does it
          t = norm(vec3{1, 0, 0} - own * own.x);
          w = cross(t, own);
        } else {
          t = norm(cross(vec3{0, 1, 0}, own));
          w = cross(own, t);
        }
        const int from = b.out[(size_t)j].from;
        const TexFit *skin = e.shape.skinOf(from);
        const WallAbove *above = e.shape.aboveOf(from);
        if (!curve && b.up[(size_t)k].w > 1 - 1e-6 && b.up[(size_t)k + 1].w > 1 - 1e-6 && (above || (!far && e.shape.fronted(from)))) {
          // Open where windows begin, and close up also where fronts are, which bring their own walls: seen from outside from left to right, and each stretch
          // from the ground or from above the front.
          const vec3 l0 = b.at(j + 1, k), l1 = b.at(j + 1, k + 1), r0 = b.at(j, k), r1 = b.at(j, k + 1);
          const float L = len(r0 - l0);
          float x = 0;
          auto wall = [&](float x1, float open) {
            const float y0 = std::max(l0.y, open), y1 = above ? std::min(l1.y, above->first / 1000.f) : l1.y;
            if (x1 - x > 1e-4f && y1 - y0 > 1e-4f) {
              auto corner = [&](float X, float y, int dk) {
                const float s = X / L, h = (y - l0.y) / (l1.y - l0.y);
                const vec3 p = lerp(lerp(l0, r0, s), lerp(l1, r1, s), h);
                const vec2 on{dot(p, t), dot(p, w)};
                return m.vert(p, X <= 0 ? normal(j, k, 1, dk) : X >= L ? normal(j, k, -1, dk) : own, skin ? skin->at(on) : on);
              };
              const uint32_t a = corner(x1, y0, -1), d = corner(x1, y1, 1), c = corner(x, y1, 1), q = corner(x, y0, -1);
              m.tri(a, d, c), m.tri(a, c, q);
            }
            x = x1;
          };
          for (const WallFront &q : e.shape.fronts)
            if (q.side == from && !far) wall(std::min(L, q.x / 1000.f), 0), wall(std::min(L, q.end() / 1000.f), q.h / 1000.f);
          wall(L, 0);
          continue;
        }
        auto put = [&](int dj, int dk) {
          const vec3 p = b.at(j + dj, k + dk);
          const vec2 on = curve ? vec2{-round_[(size_t)(j + dj)], high[(size_t)(k + dk)]} : vec2{dot(p, t), dot(p, w)};
          return m.vert(p, normal(j, k, dj ? 1 : -1, dk ? 1 : -1), skin ? skin->at(on) : on);
        };
        const uint32_t a = put(0, 0), d = put(0, 1), c = put(1, 1), q = put(1, 0);
        if (b.across || b.up[(size_t)k + 1].w > 1e-6) m.tri(a, d, c);  // a gable ends in a line, all others in a point
        if (b.across || b.up[(size_t)k].w > 1e-6) m.tri(a, c, q);
      }
    for (int side = 0; side < 2; side++) {  // the top, if it does not end in a point, and the underside, which can be seen when it hangs in the air
      const int k = side ? 0 : top;
      if (b.up[(size_t)k].w < 1e-6 || (far && side)) continue;
      const TexFit *skin = e.shape.skinOf(side ? SIDE_UNDER : SIDE_TOP);
      const Finish own = m.st;
      if (!side)  // behind the edge of a roof lies tar
        for (const WallAbove &q : e.shape.above)
          if (q.roof) m.st = aboveTar(q);
      for (const ShapeBody::Piece &q : ShapeBody::pieces(b.ring(b.up[(size_t)k].w))) {
        std::vector<uint32_t> v;
        for (int j : q) {
          const vec3 p = b.at(j, k);
          v.push_back(m.vert(p, {0, side ? -1.f : 1.f, 0}, skin ? skin->at({p.x, p.z}) : vec2{p.x, p.z}));
        }
        for (size_t i = 1; i + 1 < v.size(); i++) side ? m.tri(v[0], v[i], v[i + 1]) : m.tri(v[0], v[i + 1], v[i]);
      }
      m.st = own;
    }
    for (size_t i = first; i < mesh.v.size(); i++) mesh.v[i].c[3] = OWN_PATTERN;  // the next shape can have the same bricks, but they begin somewhere else
    for (const WallFront &q : e.shape.fronts) sideFront(e, b, q, far);
    for (const WallAbove &q : e.shape.above) sideAbove(e, b, q, far);
    if (far) return;
    const int surf = SHAPE_LOOKS[e.shape.look].surf;
    b.solids(e.p, e.yaw, surf, sol);
    const vec3 f = yawDir(e.yaw), r{-f.z, 0, f.x};
    for (const ShapeBody::Rim &q : b.rims()) {
      std::vector<vec3> p;
      for (vec3 o : q.p) p.push_back(e.p + f * o.x + r * o.z + vec3{0, o.y, 0});
      rail(p, surf, surf == SF_METAL ? "Metal edge" : surf == SF_WOOD ? "Wooden edge" : "Ledge", q.closed);
    }
  }
  void piece(const Edit &e) {
    if (e.kind == ED_PROP) return prop(e.what, e.p, e.yaw);
    if (e.kind == ED_SHAPE) return shape(e);
    if (e.kind != ED_PIECE) return;
    const vec3 h = e.size * .5f, mid{0, h.y, 0};
    const float y = e.p.y;
    MB m = mb();
    m.X = mAt(e.p, e.yaw);
    auto box = [&](int surf, bool thin) { solid(SOL_BOX, e.p, h, e.yaw, y, y + e.size.y, y + e.size.y, surf, thin); };
    switch (e.what) {
      case PC_KICKER:
        return kicker(e.p.x, e.p.z, e.yaw, h.x, h.z, e.size.y, y);
      case PC_QUARTER:
        return quarter(e.p.x, e.p.z, e.yaw, h.x, h.z, e.size.y, Edit::QUARTER_DECK, "Coping", y);
      case PC_BARRIER:
        return jersey(e.p.x, e.p.z, e.yaw, e.size.x, 0xb5b0a6, -1, y);
      case PC_BLOCK: {
        const float cap = std::min(.06f, h.y);
        m.st = S(0x9a938a, M_STONE, .8f, 0, .1f);
        m.box({0, h.y - cap * .5f, 0}, {h.x, h.y - cap * .5f, h.z});
        m.st = S(0xb8bcc0, M_METAL, .35f, 0, .9f);
        m.box({0, e.size.y - cap * .5f, 0}, {h.x + .02f, cap * .5f, h.z + .02f});
        box(SF_CONCRETE, e.size.y < 1.2f);
        return topEdges(e, SF_METAL, "Ledge");
      }
      case PC_WALL:
        m.st = S(0x9c5b45, M_BRICK, .85f);
        m.box(mid, h);
        box(SF_BRICK, false);
        return topEdges(e, SF_BRICK, "Wall");
      case PC_DECK:
        m.st = S(0xa27e50, M_WOOD, .7f);
        m.box(mid, h);
        box(SF_WOOD, true);
        return topEdges(e, SF_WOOD, "Deck");
      case PC_RAIL: {
        const float R = e.size.z * .5f, top = e.size.y - R;
        m.st = S(0xc8ccd0, M_METAL, .28f, 0, .95f);
        m.cyl({-h.x, top, 0}, {h.x, top, 0}, R, R, 10);
        for (float s : {-1.f, 1.f}) m.ball({h.x * s, top, 0}, {R, R, R}, 10, 6);
        const int n = std::max(1, (int)(e.size.x / 1.8f));
        for (int i = 0; i <= n; i++) {
          const float x = lerp(-h.x + .15f, h.x - .15f, (float)i / n);
          m.cyl({x, 0, 0}, {x, top, 0}, R * .85f, R * .85f, 8, false);
          m.cyl({x, 0, 0}, {x, .015f, 0}, R * 2.4f, R * 2.4f, 10);
        }
        const vec3 f = yawDir(e.yaw) * h.x, c = e.p + vec3{0, e.size.y, 0};
        rail({c - f, c + f}, SF_METAL, "Handrail");
        return;
      }
    }
  }
