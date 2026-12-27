// ============================================================================
//  22h. SHAPES IN THE EDITOR
//      ShapeTool: what the keys make of a shape (city/05f_shapes.inc) that
//      somebody has in hand. Brush: painting. ShapeLines: a shape that is open,
//      with its corners, sides and profile. Naming and ObjectFiles: objects out
//      of shapes, their names, and those that are kept for all levels.
// ============================================================================

struct ShapeTool {
  vec3 size[RS_N];  // as he had each ready-made one last
  int ready = -1;   // which of them is in his hand; -1: one that stood there already

  ShapeTool() {
    for (int i = 0; i < RS_N; i++) size[i] = READY[i].size;
  }
  void take(Edit &hand, int what) {
    ready = what;
    hand.what = 0, hand.size = size[what], hand.shape = readyShape(what);
  }
  static std::string name(const Edit &e) {
    for (int i = 0; i < RS_N; i++) {
      const Shape s = readyShape(i);
      if (s.corners == e.shape.corners && s.rises == e.shape.rises && s.across == e.shape.across && std::equal(s.corner, s.corner + Shape::CORNERS, e.shape.corner) &&
          std::equal(s.rise, s.rise + Shape::RISES, e.shape.rise))
        return READY[i].name;
    }
    return "Shape";
  }
  // How large it can be, and how small: also where it is widest it has to keep to its limits.
  static float least(int i) { return i == 1 ? ShapeBody::LOW : ShapeBody::LEAST; }
  static float most(const Edit &e, int i) {
    if (i == 1) return ShapeBody::MOST;
    Edit q = e;
    Level::check(q);
    const float now = i ? e.size.z : e.size.x, wide = 2 * (i ? q.reach.y : q.reach.x);
    return wide > now + .001f ? std::min(ShapeBody::MOST, floorf(ShapeBody::MOST * now / wide * 1000) / 1000) : ShapeBody::MOST;
  }
  // One press of a pair of keys. 0: length and width together, so that what is round stays round; 1: height; 2: width alone. whole: from metre to metre.
  void grow(Edit &hand, int i, int d, bool whole) {
    auto next = [&](float v, int axis) {
      const float to = !whole ? Level::neat(v + d * .1f) : d > 0 ? floorf(v + 1.001f) : ceilf(v - 1.001f);
      return clampf(to, least(axis), most(hand, axis));
    };
    vec3 &s = hand.size;
    if (i == 0) {
      const float x = next(s.x, 0), by = x - s.x, z = Level::neat(s.z + by);
      if (z < least(2) - .0005f || z > most(hand, 2) + .0005f) return;
      s.x = x, s.z = z;
    } else if (i == 1)
      s.y = next(s.y, 1);
    else
      s.z = next(s.z, 2);
    if (ready >= 0) size[ready] = s;
  }
  // Metres along a ray to what one sees of it, or best. Its box is not enough: beside a dome there is room.
  static float hit(const Edit &e, vec3 o, vec3 d, float best) {
    ShapeBody b;
    if (b.make(e.shape, e.size)) return best;
    std::vector<Solid> s;
    b.solids(e.p, e.yaw, 0, s);
    for (const Solid &q : s) best = q.hit(o, d, best);
    return best;
  }
  // Every shape that stands in the city, also the parts of copies, but not the one with that number.
  template <class F>
  static void each(int but, F f) {
    for (const Edit &e : gLevel.list) {
      if (e.id == but) continue;
      if (e.kind == ED_SHAPE && !e.of) f(e);
      if (e.kind == ED_STAND)
        for (const Edit *q : gLevel.pieces(e.of))
          if (q->id != but) f(Level::placed(e, *q));
    }
  }
  // What is put on another shape jumps to the middle of that when it is close to it. at: what the cross points to.
  static constexpr float NEAR_ = .5f, SINK = .01f;
  static bool seat(vec3 &at, int but) {
    float best = NEAR_;
    vec3 to;
    each(but, [&](const Edit &e) {
      if (const float d = len(flat(e.p - at)); d < best && at.y > e.p.y + .05f && at.y < e.p.y + e.size.y + .05f) best = d, to = e.p;
    });
    if (best == NEAR_) return false;
    at = {to.x, W.ground(to.x, to.z, at.y + .8f).y, to.z};
    return true;
  }
  // Whether the ground there is the top of a shape. Then whatever is put on it sinks in by a hair, or two faces would lie in the same place and flicker.
  static bool onShape(vec3 at, int but) {
    bool on = false;
    each(but, [&](const Edit &e) { on |= len(flat(e.p - at)) < len(e.reach) + .1f && fabsf(e.p.y + e.size.y - at.y) < .02f; });
    return on;
  }
};

// Colours to paint with: from light to dark stone, then round the circle, dull and bright.
static const int PAINTS[] = {0xf4f1e8, 0xe6e4de, 0xd8cba8, 0xc8b48a, 0xb0aca4, 0x8a8a88, 0x5c6064, 0x2c2e32, 0x8a4632, 0xa8694a, 0xb23a2e, 0xd8553a, 0xe08a3a, 0xe0b23a,
                             0xf0d878, 0x9a9a44, 0x6f8a3c, 0x3f6a3a, 0x6f9a86, 0x3a9a8a, 0x7ab0d0, 0x3f78b0, 0x2c3c68, 0x5a4a88, 0x9a5a90, 0xd08aa0, 0x6a4a34, 0xa27e50};
struct Brush {
  bool on = false;
  int look = 0, colour = 0;
  void take(int l) { on = true, look = l, colour = SHAPE_LOOKS[l].colour; }
  void turn(int d) {  // the colours, with that of the material itself before the first one
    const int n = (int)(sizeof PAINTS / sizeof *PAINTS);
    int i = -1;
    for (int k = 0; k < n && colour != SHAPE_LOOKS[look].colour; k++)
      if (PAINTS[k] == colour) i = k;
    i = (i + 1 + d + n + 1) % (n + 1) - 1;
    colour = i < 0 ? SHAPE_LOOKS[look].colour : PAINTS[i];
  }
};

// A shape that is open: its corners, its sides and the points of its profile, one of which has been chosen. While it is open they are kept in metres, so that
// nothing creeps from being rounded again and again. Whatever cannot be built is refused, and all stays as it was.
struct ShapeLines {
  enum Kind { CORNER, SIDE, POINT, TOP, UNDER, ALL };  // UNDER, ALL: only for the texture
  struct Part {
    Kind kind = TOP;
    int i = 0;
    bool operator==(const Part &o) const { return kind == o.kind && i == o.i; }
  };
  struct Bend {
    double x, z;
    int b;  // of the side that begins here
    int from = -1;  // which side of the shape as it is now that is, or -1: a new one
  };
  struct Rise {
    double w, h;  // of the outline; metres
    int b;
  };
  bool on = false;
  Part now;
  std::vector<Bend> c;  // counted from home along and across the shape; none: it is round
  std::vector<Rise> r;  // the last one is the top; none: straight up
  std::vector<Bend> old;  // the corners as the shape in his hand has them
  double H = 1, rx = 1, rz = 1;
  vec3 home;
  float yaw = 0;

  void open(const Edit &e) {
    *this = ShapeLines();
    on = true, home = e.p, yaw = e.yaw, H = e.size.y, rx = e.size.x / 2., rz = e.size.z / 2.;
    for (int i = 0; i < e.shape.corners; i++) c.push_back({e.shape.corner[i].x / 1000. * rx, e.shape.corner[i].z / 1000. * rz, e.shape.corner[i].b, i});
    for (int i = 0; i < e.shape.rises; i++) r.push_back({e.shape.rise[i].w / 1000., e.shape.rise[i].h / 1000. * H, e.shape.rise[i].b});
    old = c;
  }
  int n() const { return (int)c.size(); }
  std::vector<Part> parts() const {
    std::vector<Part> o;
    for (int i = 0; i < n(); i++) o.push_back({CORNER, i}), o.push_back({SIDE, i});
    if (c.empty()) o.push_back({SIDE, 0});
    for (int i = 0; i + 1 < (int)r.size(); i++) o.push_back({POINT, i});
    o.push_back({TOP, 0}), o.push_back({UNDER, 0}), o.push_back({ALL, 0});
    return o;
  }
  void choose(int d) {
    const std::vector<Part> all = parts();
    const int k = (int)(std::find(all.begin(), all.end(), now) - all.begin()), m = (int)all.size();
    now = all[(size_t)((k % m + d + m) % m)];
  }
  std::string name() const {
    switch (now.kind) {
      case CORNER: return fmt("Corner %d of %d", now.i + 1, n());
      case SIDE: return c.empty() ? "Its round side" : fmt("Side %d of %d", now.i + 1, n());
      case POINT: return fmt("Profile %d of %d", now.i + 1, (int)r.size());
      case UNDER: return "Underside";
      case ALL: return "All sides";
      default: return "Top";
    }
  }

  // ---- back into a shape ----
  // The fronts stay where they are in the city when the corners of their side move, or it is cut into several. One that does not fit any more goes with its
  // side all the same: then the check refuses the change, and says which one it is.
  void follow(Shape &s) const {
    std::vector<WallAbove> up;
    for (int i = 0; i < n(); i++)
      if (const WallAbove *q = c[(size_t)i].from < 0 ? nullptr : s.aboveOf(c[(size_t)i].from)) up.push_back(*q), up.back().side = i;
    s.above = up;
    std::vector<WallFront> on;
    for (const WallFront &q : s.fronts) {
      if (q.side + 1 > (int)old.size()) continue;
      const Bend &a = old[(size_t)((q.side + 1) % (int)old.size())], &b = old[(size_t)q.side];  // from left to right, as WallFront::x
      const double L = hypot(b.x - a.x, b.z - a.z), ux = (b.x - a.x) / L, uz = (b.z - a.z) / L, X = q.x / 1000., W_ = q.w / 1000.;
      WallFront best = q;
      double off = 1e9;
      best.side = -1;
      for (int i = 0; i < n(); i++) {
        if (c[(size_t)i].from != q.side) continue;
        const Bend &p = at(i + 1), &r_ = at(i);
        const double M = hypot(r_.x - p.x, r_.z - p.z);
        if (M < 1e-6) continue;
        const double x = ((a.x + ux * X - p.x) * (r_.x - p.x) + (a.z + uz * X - p.z) * (r_.z - p.z)) / M, to = std::min(std::max(0., x), std::max(0., M - W_));
        if (fabs(x - to) >= off) continue;
        off = fabs(x - to), best.side = i, best.x = (int)lround(to * 1000);
      }
      if (best.side < 0) best.side = Shape::CORNERS;  // its side has gone, and nothing may go with it unseen
      on.push_back(best);
    }
    s.fronts = on;
  }
  void fill(Edit &e, double ox, double oz, double hx, double hz) const {
    Shape &s = e.shape;
    s.corners = n(), s.rises = (int)r.size();
    e.size = {(float)(2 * hx), (float)H, (float)(2 * hz)};
    for (int i = 0; i < n(); i++)
      s.corner[i] = {(int16_t)lround((c[(size_t)i].x - ox) / hx * 1000), (int16_t)lround((c[(size_t)i].z - oz) / hz * 1000), (int16_t)c[(size_t)i].b};
    for (int i = 0; i < s.rises; i++) s.rise[i] = {(int16_t)lround(r[(size_t)i].w * 1000), (int16_t)lround(r[(size_t)i].h / H * 1000), (int16_t)r[(size_t)i].b};
    s.tidy();
    if (n()) {  // what is on a side goes with it, whatever its number is now
      std::vector<TexFit> on;
      for (const TexFit &q : s.skin)
        if (q.side < 0 || q.side >= SIDE_TOP) on.push_back(q);
      for (int i = 0; i < n(); i++)
        for (TexFit q : s.skin)
          if (q.side >= 0 && q.side < SIDE_TOP && q.side == c[(size_t)i].from) q.side = i, on.push_back(q);
      s.skin = on;
      follow(s);
    }
    const vec3 f = yawDir(yaw), q{-f.z, 0, f.x};
    const float y = e.p.y;
    e.p = home + f * (float)ox + q * (float)oz, e.p.y = y;
  }
  // A place inside it from which all of its sides can be seen, so that it can get narrower towards that. body: with its middle at ox, oz, which are changed.
  static bool middle(const ShapeBody &body, double &ox, double &oz) {
    typedef ShapeBody::Point P;
    std::vector<P> in{{-99, -99, false, 0}, {99, -99, false, 0}, {99, 99, false, 0}, {-99, 99, false, 0}};
    for (int j = 0; j < body.sides() && !in.empty(); j++) {
      const P &a = body.out[(size_t)j], &b = body.out[(size_t)((j + 1) % body.sides())];
      const double L = hypot(b.x - a.x, b.z - a.z);
      auto d = [&](const P &p) { return ShapeBody::cross(b.x - a.x, b.z - a.z, p.x - a.x, p.z - a.z) / L - .03; };  // how far inside of that side
      std::vector<P> o;
      for (size_t i = 0; i < in.size(); i++) {
        const P &p = in[i], &q = in[(i + 1) % in.size()];
        const double u = d(p), v = d(q);
        if (u >= 0) o.push_back(p);
        if ((u < 0) != (v < 0)) o.push_back({p.x + (q.x - p.x) * u / (u - v), p.z + (q.z - p.z) * u / (u - v), false, 0});
      }
      in = o;
    }
    if (in.size() < 3) return false;
    double x = 0, z = 0;
    for (const P &p : in) x += p.x / (double)in.size(), z += p.z / (double)in.size();
    ox += x, oz += z;
    return true;
  }
  const char *write(Edit &hand) const {
    if (n() > Shape::CORNERS) return "it cannot have more corners";
    if (r.size() > (size_t)Shape::RISES) return "its profile cannot have more points";
    if (!(H >= ShapeBody::LOW && H <= ShapeBody::MOST)) return "it is too large or too small";
    double x0 = -rx, x1 = rx, z0 = -rz, z1 = rz;
    if (n()) {
      x0 = z0 = 1e9, x1 = z1 = -1e9;
      for (const Bend &q : c) x0 = std::min(x0, q.x), x1 = std::max(x1, q.x), z0 = std::min(z0, q.z), z1 = std::max(z1, q.z);
    }
    double ox = (x0 + x1) / 2, oz = (z0 + z1) / 2;
    const double hx = (x1 - x0) / 2, hz = (z1 - z0) / 2;
    if (!(hx * 2 >= ShapeBody::LEAST && hz * 2 >= ShapeBody::LEAST && hx * 2 <= ShapeBody::MOST && hz * 2 <= ShapeBody::MOST)) return "it is too large or too small";
    Edit e = hand;
    fill(e, ox, oz, hx, hz);
    const char *no = Level::check(e);
    if (no && n() && !e.shape.across) {  // an L gets narrower towards its corner, not towards the middle
      Edit k = hand;
      fill(k, ox, oz, hx, hz);
      ShapeBody b;
      const char *why = b.make(k.shape, k.size);
      if (why && b.narrows() && b.sides() && middle(b, ox, oz)) {
        fill(k, ox, oz, std::max(x1 - ox, ox - x0), std::max(z1 - oz, oz - z0));
        if (!Level::check(k)) e = k, no = nullptr;
      }
    }
    if (!no) hand = e;
    return no;
  }
  // Does something to it, if what comes of it can be built. Returns why not, or nullptr.
  template <class F>
  const char *change(Edit &hand, F &&f) {
    ShapeLines was = *this;
    const char *no = f();
    if (!no) no = write(hand);
    if (no)
      *this = std::move(was);
    else {
      for (int i = 0; i < n(); i++) c[(size_t)i].from = i;
      old = c;
    }
    return no;
  }

  // ---- what the keys do to the part that is chosen ----
  const char *move(Edit &hand, double x, double z) {  // a corner
    if (now.kind != CORNER) return "choose a corner to move";
    return change(hand, [&]() -> const char * { return c[(size_t)now.i].x += x, c[(size_t)now.i].z += z, nullptr; });
  }
  Bend &at(int i) { return c[(size_t)((i % n() + n()) % n())]; }
  const Bend &at(int i) const { return c[(size_t)((i % n() + n()) % n())]; }
  // A side goes outwards by d metres, the top up. Where a side goes on straight beside it a wall comes between them.
  static constexpr const char *FLAT = "choose a side, a corner or the top for that";
  const char *pull(Edit &hand, double d) {
    if (now.kind == CORNER) return "the arrows move a corner";
    if (now.kind >= UNDER) return FLAT;
    return change(hand, [&]() -> const char * {
      if (now.kind == TOP) {
        const double least = r.size() > 1 ? r[r.size() - 2].h : 0;
        H = std::max(least, H + d);
        if (!r.empty()) r.back().h = H;
        return nullptr;
      }
      if (now.kind == POINT) {
        Rise &q = r[(size_t)now.i];
        q.h = std::min(r[(size_t)now.i + 1].h, std::max(now.i ? r[(size_t)now.i - 1].h : 0., q.h + d));
        return nullptr;
      }
      if (c.empty()) return rx += d, rz += d, nullptr;
      const Bend a = at(now.i), b = at(now.i + 1);
      const double L = hypot(b.x - a.x, b.z - a.z), ux = (b.x - a.x) / L, uz = (b.z - a.z) / L;
      auto on_ = [&](const Bend &p, const Bend &q) {  // p to q goes the same way, straight
        const double M = hypot(q.x - p.x, q.z - p.z), vx = (q.x - p.x) / M, vz = (q.z - p.z) / M;
        return !p.b && !a.b && fabs(ux * vz - uz * vx) < .02 && ux * vx + uz * vz > 0;
      };
      if (on_(b, at(now.i + 2))) c.insert(c.begin() + now.i + 1, {b.x, b.z, 0});
      if (on_(at(now.i - 1), a)) c.insert(c.begin() + now.i + 1, {a.x, a.z, a.b, a.from}), c[(size_t)now.i].b = 0, c[(size_t)now.i].from = -1, now.i++;
      for (int k = 0; k < 2; k++) at(now.i + k).x += uz * d, at(now.i + k).z -= ux * d;
      auto same = [&](int i) { return hypot(at(i).x - at(i + 1).x, at(i).z - at(i + 1).z) < .005; };
      if (n() > 3 && same(now.i + 1)) {  // back where it came from: the wall between them is gone
        const int k = (now.i + 1) % n();
        c.erase(c.begin() + k);
        if (k < now.i) now.i--;
      }
      if (n() > 3 && same(now.i - 1)) {
        const int k = (now.i - 1 + n()) % n();
        c.erase(c.begin() + k);
        if (k < now.i) now.i--;
      }
      return nullptr;
    });
  }
  const char *widen(Edit &hand, double d) {  // a point of the profile, d metres; a side is curved
    if (now.kind == CORNER) return "the arrows move a corner";
    if (now.kind >= UNDER) return FLAT;
    if (now.kind == SIDE) return bend(hand, d > 0 ? 50 : -50);
    const double wide = hand.shape.across ? hand.size.z : std::max(hand.size.x, hand.size.z);
    return change(hand, [&]() -> const char * {
      if (r.empty()) r.push_back({1, H, 0});
      Rise &q = now.kind == TOP ? r.back() : r[(size_t)now.i];
      q.w = std::min(Shape::WIDE / 1000., std::max(0., q.w + d / wide));
      return nullptr;
    });
  }
  const char *bend(Edit &hand, int d) {
    if (now.kind >= UNDER) return FLAT;
    if (now.kind == CORNER || (now.kind == SIDE && c.empty())) return now.kind == CORNER ? "the arrows move a corner" : "it is round already";
    return change(hand, [&]() -> const char * {
      if (now.kind != SIDE && r.empty()) r.push_back({1, H, 0});
      int &b = now.kind == SIDE ? c[(size_t)now.i].b : now.kind == TOP ? r.back().b : r[(size_t)now.i].b;
      b = std::max(-Shape::UNIT, std::min((int)Shape::UNIT, b + d));
      return nullptr;
    });
  }
  // A new part: two more corners in a side, a step on the top, a point between two of the profile.
  const char *split(Edit &hand) {
    if (now.kind == CORNER || now.kind >= UNDER) return "choose a side, or the top";
    return change(hand, [&]() -> const char * {
      if (now.kind == POINT) {
        const Rise a = r[(size_t)now.i], b = r[(size_t)now.i + 1];
        r.insert(r.begin() + now.i + 1, {(a.w + b.w) / 2, (a.h + b.h) / 2, 0});
        r[(size_t)now.i + 2].b = 0;
        now.i++;
      } else if (now.kind == TOP) {
        if (r.empty()) r.push_back({1, H, 0});
        const double w = r.back().w * .8;
        if (w < .02) return "it ends in a point";
        r.push_back({w, H, 0}), H += 1, r.push_back({w, H, 0});
      } else if (c.empty()) {  // round: eight corners, as many as it takes to change its form anywhere
        for (int i = 0; i < 8; i++) c.push_back({cos(TAU * i / 8) * rx, sin(TAU * i / 8) * rz, 199, 0});
      } else {
        const Bend a = at(now.i), b = at(now.i + 1);
        const double t = a.b / 1000., third = tan(atan(t) / 3);
        std::vector<Bend> in;
        for (int k = 1; k < 3; k++) {
          double x = a.x + (b.x - a.x) * k / 3, z = a.z + (b.z - a.z) * k / 3;
          if (a.b) {
            const double ex = b.x - a.x, ez = b.z - a.z, L = hypot(ex, ez), R = L * (1 + t * t) / (4 * t), h = t * L / 2 - R, cx = (a.x + b.x) / 2 + ez / L * h,
                         cz = (a.z + b.z) / 2 - ex / L * h, q = 4 * atan(t) * k / 3, u = a.x - cx, v = a.z - cz;
            x = cx + u * cos(q) - v * sin(q), z = cz + u * sin(q) + v * cos(q);
          }
          in.push_back({x, z, (int)lround(third * 1000), a.from});
        }
        c[(size_t)now.i].b = (int)lround(third * 1000);
        c.insert(c.begin() + now.i + 1, in.begin(), in.end());
        now.i++;
      }
      return nullptr;
    });
  }
  const char *drop(Edit &hand) {
    if (now.kind >= UNDER) return "choose a corner or a point";
    return change(hand, [&]() -> const char * {
      if (now.kind == CORNER) {
        if (n() <= 3) return "an outline has three corners at least";
        c.erase(c.begin() + now.i);
        now.i = std::min(now.i, n() - 1);
      } else if (now.kind == SIDE) {
        if (c.empty() || !c[(size_t)now.i].b) return "choose a corner or a point";
        c[(size_t)now.i].b = 0;
      } else if (now.kind == POINT) {
        r.erase(r.begin() + now.i);
        now = {TOP, 0};
      } else if (r.size() > 1)
        r.pop_back(), H = r.back().h;
      else if (r.size() == 1)
        r.clear();
      else
        return "there is no point here that can go";
      return nullptr;
    });
  }

  // ---- how the texture lies on the part that is chosen ----
  int face() const { return now.kind == SIDE ? now.i : now.kind == TOP ? (int)SIDE_TOP : now.kind == UNDER ? (int)SIDE_UNDER : now.kind == ALL ? (int)SIDE_ALL : 99; }  // 99: none
  TexFit skin(const Edit &hand) const {
    const TexFit *s = hand.shape.skinOf(face());
    return s ? *s : TexFit();
  }
  // f changes it. A side that had none of its own begins with that of the whole shape.
  template <class F>
  const char *skin(Edit &hand, F &&f) const {
    if (face() == 99) return "choose a side, the top or all sides for the texture";
    if (!hand.shape.patterned(face())) return "this material has no pattern there";
    Edit e = hand;
    TexFit s = skin(hand);
    s.side = face();
    f(s);
    if (!s.sane()) return "it cannot go any further";
    auto &all = e.shape.skin;
    all.erase(std::remove_if(all.begin(), all.end(), [&](const TexFit &q) { return q.side == s.side; }), all.end());
    all.push_back(s);
    const char *no = Level::check(e);
    if (!no) hand = e;
    return no;
  }
  const char *grow(Edit &hand, int d) const {  // by a twentieth below 1, a tenth up to 3, and a half above that
    return skin(hand, [&](TexFit &s) {
      const int by = s.size + (d < 0 ? -1 : 0) < 1000 ? 50 : s.size + (d < 0 ? -1 : 0) < 3000 ? 100 : 500;
      s.size = std::max((int)TexFit::LEAST, std::min((int)TexFit::MOST, d > 0 ? (s.size / by + 1) * by : ((s.size + by - 1) / by - 1) * by));
    });
  }
  const char *spin(Edit &hand, int d) const {
    return skin(hand, [&](TexFit &s) { s.turn = ((s.turn + d) % 360 + 360) % 360; });
  }
  const char *slide(Edit &hand, int x, int y) const {  // millimetres
    return skin(hand, [&](TexFit &s) { s.x += x, s.y += y; });
  }
  // As it was by itself. A side gets that of the whole shape; for the whole shape everything goes, also what its sides have of their own.
  const char *plain(Edit &hand) const {
    if (face() == 99) return "choose a side, the top or all sides for the texture";
    auto &all = hand.shape.skin;
    if (now.kind == ALL) return all.clear(), nullptr;
    all.erase(std::remove_if(all.begin(), all.end(), [&](const TexFit &q) { return q.side == face(); }), all.end());
    return nullptr;
  }

  // ---- where its parts are in the city ----
  vec3 world(const Edit &hand, double x, double y, double z) const {
    const vec3 f = yawDir(yaw), q{-f.z, 0, f.x};
    vec3 p = home + f * (float)x + q * (float)z;
    p.y = hand.p.y + (float)y;
    return p;
  }
  vec3 rim(const Edit &hand, double w, double h) const {  // where the outline line of the profile runs
    const vec3 f = yawDir(yaw), q{-f.z, 0, f.x};
    return hand.p + (hand.shape.across ? q * (hand.size.z * .5f) : f * (hand.size.x * .5f)) * (float)w + vec3{0, (float)h, 0};
  }
  vec3 spot(const Edit &hand, const Part &p) const {
    if (p.kind == TOP) return hand.p + vec3{0, (float)H, 0};
    if (p.kind == UNDER) return hand.p;
    if (p.kind == ALL) return hand.p + vec3{0, (float)H + .7f, 0};  // a dot of its own above it
    if (p.kind == POINT) return rim(hand, r[(size_t)p.i].w, r[(size_t)p.i].h);
    if (c.empty()) return rim(hand, 1, 0);
    const Bend &a = at(p.i), &b = at(p.i + 1);
    if (p.kind == CORNER) return world(hand, a.x, 0, a.z);
    const double t = a.b / 2000.;  // the middle of the curve
    return world(hand, (a.x + b.x) / 2 + (b.z - a.z) * t, 0, (a.z + b.z) / 2 - (b.x - a.x) * t);
  }
  // Every line of it: from, to, and whether it belongs to the part that is chosen.
  template <class F>
  void lines(const Edit &hand, F &&f) const {
    ShapeBody b;
    if (b.make(hand.shape, hand.size)) return;
    const vec3 x = yawDir(hand.yaw), z{-x.z, 0, x.x};
    auto P = [&](vec3 q) { return hand.p + x * q.x + z * q.z + vec3{0, q.y, 0}; };
    const int m = b.rings() - 1;
    for (int j = 0; j < b.sides(); j++) {
      f(P(b.at(j, 0)), P(b.at(j + 1, 0)), now.kind >= UNDER || (now.kind == SIDE && (c.empty() || b.out[(size_t)j].from == now.i)));
      if (b.up[(size_t)m].w > .001) f(P(b.at(j, m)), P(b.at(j + 1, m)), now.kind == TOP || now.kind == ALL);
    }
    for (int k = 0; k < m; k++) f(rim(hand, b.up[(size_t)k].w, b.up[(size_t)k].h * H), rim(hand, b.up[(size_t)k + 1].w, b.up[(size_t)k + 1].h * H), false);
  }
};

// The name of an object, while somebody types it.
struct Naming {
  bool open = false, part = false;  // part: for a BlockPart, not for an object
  std::string text;
  void ask(const std::string &s, bool part_ = false) { open = true, text = s, part = part_; }
  bool event(const DeskEvent &e) {
    typedef DeskEvent E;
    if (!open || e.cmd) return false;
    if (e.kind == E::TEXT || e.kind == E::KEY_DOWN) {
      if (e.code == 36 || e.code == 76 || e.code == 53) return false;  // ENTER and ESC, as keys of the game
      if (e.kind == E::KEY_DOWN && (e.code == 51 || e.code == 117)) return text.empty() ? void() : text.pop_back(), true;
      if (e.kind == E::KEY_DOWN && e.again) return true;  // the key that has opened it is still down
      for (const char *c = e.text ? e.text : ""; *c; c++)
        if (text.size() < 32 && (isalnum((unsigned char)*c) || strchr(" '-.,!&", *c))) text += (char)toupper((unsigned char)*c);
      return true;
    }
    return e.kind == E::KEY_UP;
  }
};

// ---- objects for all levels ----
// A small file for each, with the same lines as in a level. Putting one down copies it into the level, so a level never needs another file.
struct ObjectFiles {
  struct Kept {
    std::string name;
    std::vector<Edit> part;  // counted from its middle, all of object 1000
  };
  static const int LARGEST = 1 << 18;  // of one file: 30 parts with all that can be on their sides
  std::vector<Kept> all;
  int version = 0, bad = 0;  // bad: files that are damaged
  static std::string folder() { return saves.dir.empty() ? "" : saves.dir + "/objects"; }
  static std::string file(const std::string &name) {
    std::string s;
    for (char c : name) s += isalnum((unsigned char)c) ? (char)tolower((unsigned char)c) : '-';
    return s + ".txt";
  }
  static std::string write(const std::string &name, const std::vector<Edit> &part) {
    std::string o = "gridlock-object 1\nobject 1000 " + name + "\n";
    int id = Level::OWN + 1;
    for (Edit e : part) e.id = id++, e.of = Level::OWN, o += Level::line(e) + "\n";
    return o + "end\n";
  }
  // Somebody else may have written it: everything is looked at as in a level, and refused as a whole.
  static bool read(const std::string &s, Kept &to, std::string &why) {
    Kept k;
    int n = 0;
    bool end = false;
    for (size_t i = 0; i < s.size() && !end; n++) {
      const size_t e = std::min(s.size(), s.find('\n', i));
      std::string q = s.substr(i, e - i);
      i = e + 1;
      if (!q.empty() && q.back() == '\r') q.pop_back();
      for (char c : q)
        if (c < 32 || c == 127) return why = "it is no text", false;
      Edit d;
      if (n == 0) {
        if (q != "gridlock-object 1") return why = "this is no object", false;
      } else if (q == "end")
        end = true;
      else if (Level::Words w(q); w.more() && Level::extra(w.w[0])) {  // about the sides of the part before it
        const std::string v = w.word();
        if (k.part.empty() || q.size() > Level::LINE || !Level::readExtra(w, v, k.part.back())) return why = "it makes no sense", false;
      }
      else if (!Level::one(q, d, why))
        return false;
      else if (n == 1) {
        if (d.kind != ED_OBJECT || d.id != Level::OWN) return why = "it has no name", false;
        k.name = d.text;
      } else if (!d.part() || d.of != Level::OWN)
        return why = "only shapes can be in it", false;
      else if (k.part.size() >= (size_t)Level::PARTS)
        return why = "it has too many parts", false;
      else
        k.part.push_back(d);
    }
    if (!end || k.part.empty()) return why = "its end is missing", false;
    for (Edit &e : k.part)
      if (const char *no = Level::check(e)) return why = no, false;
    to = std::move(k);
    return true;
  }
  void look() {
    all.clear(), bad = 0, version++;
    if (folder().empty()) return;
    for (const std::string &f : disk::list(folder())) {
      if (f.size() < 5 || f.compare(f.size() - 4, 4, ".txt") || f[0] == '.' || all.size() >= 200) continue;
      std::string s, why;
      Kept k;
      if (readFile(folder() + "/" + f, LARGEST, s) && read(s, k, why))
        all.push_back(std::move(k));
      else
        bad++;
    }
    std::sort(all.begin(), all.end(), [](const Kept &a, const Kept &b) { return a.name < b.name; });
  }
  // again: whatever there is of that name is replaced. Another object that would get the same file stays as it is.
  bool keep(const std::string &name, const std::vector<const Edit *> &part, bool again) {
    if (folder().empty() || part.empty()) return false;
    const std::string f = file(name);
    std::string s, why;
    if (readFile(folder() + "/" + f, LARGEST, s)) {
      Kept k;
      if (!again || (read(s, k, why) && k.name != name)) return false;
    }
    std::vector<Edit> v;
    for (const Edit *e : part) v.push_back(*e);
    if (!Saves::write(folder(), f, write(name, v))) return false;
    look();
    return true;
  }
};
static ObjectFiles objectFiles;
