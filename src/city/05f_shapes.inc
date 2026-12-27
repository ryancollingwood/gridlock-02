// ---- shapes: an outline on the ground, and a profile that goes up ------------------
// A box is a rectangle that goes straight up, a dome a circle whose profile is a quarter of a circle. All six ready-made ones and whatever somebody makes of them
// are the same few whole numbers, so every computer makes exactly the same facets of them. Drawing, standing on it, bumping into it and pointing at it all use the
// facets that are made here: what one sees is what one stands on.
//
// Every number is in thousandths. A corner is that part of half the length and half the width away from the middle. A bulge says how far a side curves out: it is
// the tangent of a quarter of the angle that the arc covers, so 0 is straight, 414 a quarter of a circle and 1000 half of one; below 0 it curves in.

// What it is made of: the name in a file, which must never change, the one on the screen, the colour that it begins with, and how it sounds and rolls.
struct LookDef {
  const char *key, *name;
  int colour, surf;
};
static const LookDef SHAPE_LOOKS[] = {{"stone", "Stone", 0xd8cba8, SF_CONCRETE},  {"brick", "Brick", 0x8a4632, SF_BRICK},     {"render", "Render", 0xe6e4de, SF_CONCRETE},
                                {"metal", "Metal", 0x9aa0a4, SF_METAL},     {"copper", "Copper", 0x6f9a86, SF_METAL},   {"wood", "Wood", 0x9a7650, SF_WOOD},
                                {"roofing", "Roofing", 0x4a4e54, SF_CONCRETE}, {"glass", "Glass", 0x3a6068, SF_CONCRETE}, {"plain", "Paint", 0xa83028, SF_CONCRETE}};
static const int SHAPE_LOOK_N = sizeof SHAPE_LOOKS / sizeof *SHAPE_LOOKS;

struct Shape {
  static const int CORNERS = 16, RISES = 6, UNIT = 1000, WIDE = 2000;
  struct Corner {
    int16_t x = 0, z = 0, b = 0;  // b belongs to the side that begins here
    bool operator==(const Corner &o) const { return x == o.x && z == o.z && b == o.b; }
  };
  struct Rise {
    int16_t w = 0, h = 0, b = 0;  // how wide the outline is there, how high that is, and the bulge of the way up to it
    bool operator==(const Rise &o) const { return w == o.w && h == o.h && b == o.b; }
  };
  int corners = 0, rises = 0;  // no corners: round. No rises: straight up
  Corner corner[CORNERS];      // the way round that has the inside on its left in (x, z), as Solid has it
  Rise rise[RISES];
  bool across = false;  // the profile makes it narrower only, not shorter: a gable
  int look = 0, colour = SHAPE_LOOKS[0].colour;
  std::vector<TexFit> skin;  // by side, and only where the texture does not lie as it does by itself: sort
  std::vector<WallFront> fronts;  // by side, and from left to right
  std::vector<WallAbove> above;   // by side, one for each at most
  bool operator==(const Shape &o) const {
    return corners == o.corners && rises == o.rises && std::equal(corner, corner + CORNERS, o.corner) && std::equal(rise, rise + RISES, o.rise) &&
           across == o.across && look == o.look && colour == o.colour && skin == o.skin && fronts == o.fronts && above == o.above;
  }
  void box() {
    corners = 4;
    corner[0] = {-UNIT, -UNIT, 0}, corner[1] = {UNIT, -UNIT, 0}, corner[2] = {UNIT, UNIT, 0}, corner[3] = {-UNIT, UNIT, 0};
  }
  void wear(int l) { look = l, colour = SHAPE_LOOKS[l].colour; }
  void tidy() {  // what is not used is 0, so that two that are the same compare as the same
    for (int i = std::max(0, corners); i < CORNERS; i++) corner[i] = Corner();
    for (int i = std::max(0, rises); i < RISES; i++) rise[i] = Rise();
    if (!rises) across = false;
  }

  // ---- what is on its sides (05o_dressing.inc) ----
  int sides() const { return std::max(1, corners); }
  bool side(int i) const { return i >= 0 && i < sides(); }
  bool fronted(int side) const {
    return std::any_of(fronts.begin(), fronts.end(), [&](const WallFront &q) { return q.side == side; });
  }
  const WallAbove *aboveOf(int side) const {
    for (const WallAbove &q : above)
      if (q.side == side) return &q;
    return nullptr;
  }
  int extras() const { return (int)(skin.size() + fronts.size() + above.size()); }  // lines that this takes in a level
  // How the texture lies on a side, or nullptr: as it does by itself.
  const TexFit *skinOf(int side) const {
    const TexFit *all = nullptr;
    for (const TexFit &q : skin) {
      if (q.side == side) return &q;
      if (q.side == SIDE_ALL) all = &q;
    }
    return all;
  }
  // Puts that in order, and leaves out what says nothing. Returns what is wrong with it, or nullptr.
  const char *sort() {
    for (const TexFit &q : skin)
      if (!q.sane() || !(q.side == SIDE_ALL || q.side == SIDE_TOP || q.side == SIDE_UNDER || side(q.side))) return "its texture makes no sense";
    std::sort(skin.begin(), skin.end(), [](const TexFit &a, const TexFit &b) { return a.side < b.side; });
    if (std::adjacent_find(skin.begin(), skin.end(), [](const TexFit &a, const TexFit &b) { return a.side == b.side; }) != skin.end()) return "one side has two textures";
    if (fronts.size() > (size_t)WallFront::MOST) return "it has too many fronts";
    for (const WallFront &q : fronts)
      if (const char *no = !side(q.side) ? "there is no such side" : q.no()) return no;
    for (const WallAbove &q : above)
      if (const char *no = !side(q.side) ? "there is no such side" : q.no()) return no;
    std::sort(above.begin(), above.end(), [](const WallAbove &a, const WallAbove &b) { return a.side < b.side; });
    for (size_t i = 1; i < above.size(); i++)
      if (above[i - 1].side == above[i].side) return "a side has two walls";
    std::sort(fronts.begin(), fronts.end(), [](const WallFront &a, const WallFront &b) { return a.side != b.side ? a.side < b.side : a.x < b.x; });
    const TexFit all = !skin.empty() && skin[0].side == SIDE_ALL ? skin[0] : TexFit();
    skin.erase(std::remove_if(skin.begin(), skin.end(), [&](const TexFit &q) { return q.alike(q.side == SIDE_ALL ? TexFit() : all); }), skin.end());
    return nullptr;
  }
  // Whether its material has a pattern there that can be moved. Paint has none, and what lies flat in glass is a pattern of the place in the city.
  bool patterned(int side) const { return strcmp(SHAPE_LOOKS[look].key, "plain") && (strcmp(SHAPE_LOOKS[look].key, "glass") || side < SIDE_TOP); }
};
struct ReadyShape {
  const char *name;
  vec3 size;
  bool round, across;
  int rises;
  Shape::Rise rise;
  int look;
};
enum { RS_BOX, RS_ROUND, RS_DOME, RS_SPIRE, RS_GABLE, RS_VAULT, RS_N };
static const ReadyShape READY[RS_N] = {{"Box", {4, 2, 4}, false, false, 0, {}, 0},
                                       {"Round", {4, 3, 4}, true, false, 0, {}, 0},
                                       {"Dome", {6, 3, 6}, true, false, 1, {0, 1000, 414}, 4},
                                       {"Spire", {3, 6, 3}, true, false, 1, {0, 1000, 0}, 6},
                                       {"Gable", {6, 2, 4}, false, true, 1, {0, 1000, 0}, 6},
                                       {"Vault", {6, 2, 4}, false, true, 1, {0, 1000, 414}, 3}};
static Shape readyShape(int i) {
  Shape s;
  if (!READY[i].round) s.box();
  s.rises = READY[i].rises, s.rise[0] = READY[i].rise, s.across = READY[i].across;
  s.wear(READY[i].look);
  return s;
}

// A shape with its size, its curves cut into straight pieces: rings of points, one above the other.
struct ShapeBody {
  static constexpr double FINE = .05, FAR = .3;  // so far, in metres, a piece may be away from the curve that it stands for: nearby, and seen from afar
  static const int SIDES = 64, SOLIDS = 512;     // of one shape. More would be a shape that nobody can afford to put down twice
  static constexpr float LEAST = .2f, LOW = .1f, MOST = 40;
  struct Point {
    double x, z;
    bool soft;  // it lies in a curve: the light goes round it without an edge
    int from;   // the corner whose side it begins or goes on with
  };
  struct Ring {
    double w, h;
    bool soft;
    int from;  // the point of the profile that the way up to it leads to: 0 for the first, and for the foot
  };
  std::vector<Point> out;
  std::vector<Ring> up;
  bool across = false;
  double H = 1, hx = 0, hz = 0;  // hx, hz: how far it reaches where it is widest

  // ---- curves ----
  static int turn(double R, double fine) {  // pieces for a full circle
    if (R <= fine) return 8;
    return std::min(32, std::max(8, 8 * (int)ceil(PI / acos(1 - fine / R) / 8 - 1e-9)));
  }
  // The points between a and b, without these two. big: metres that one unit is at most.
  template <class F>
  static void arc(double ax, double ay, double bx, double by, int bulge, double big, double fine, F &&point) {
    if (!bulge) return;
    const double t = bulge / 1000., ex = bx - ax, ey = by - ay, L = sqrt(ex * ex + ey * ey), all = 4 * atan(t);
    if (L < 1e-9) return;
    const double R = L * (1 + t * t) / (4 * t), k = t * L / 2 - R, cx = (ax + bx) / 2 + ey / L * k, cy = (ay + by) / 2 - ex / L * k;
    const int n = std::max(1, (int)ceil(turn(fabs(R) * big, fine) * fabs(all) / TAU - 1e-6));
    for (int i = 1; i < n; i++) {
      const double c = cos(all * i / n), s = sin(all * i / n), x = ax - cx, y = ay - cy;
      point(cx + x * c - y * s, cy + x * s + y * c);
    }
  }
  static double cross(double ax, double ay, double bx, double by) { return ax * by - ay * bx; }
  bool narrows() const {
    return std::any_of(up.begin(), up.end(), [](const Ring &r) { return r.w != 1; });
  }
  // Works it all out. Returns what is wrong with it, or nullptr.
  const char *make(const Shape &s, vec3 size, double fine = FINE) {
    out.clear(), up.clear();
    if (s.corners && (s.corners < 3 || s.corners > Shape::CORNERS)) return "an outline has 3 to 16 corners";
    if (s.rises < 0 || s.rises > Shape::RISES) return "a profile has 6 points at most";
    if (!(size.x >= LEAST - .0005f && size.z >= LEAST - .0005f && size.y >= LOW - .0005f && size.x <= MOST + .0005f && size.y <= MOST + .0005f &&
          size.z <= MOST + .0005f))
      return "it is too large or too small";
    auto unit = [](int v) { return v >= -Shape::UNIT && v <= Shape::UNIT; };
    across = s.across;
    H = size.y;
    const double sx = size.x / 2., sz = size.z / 2.;
    double wide = 1;
    int last = 0;
    for (int i = 0; i < s.rises; i++) {
      const Shape::Rise &r = s.rise[i];
      if (r.w < 0 || r.w > Shape::WIDE || r.h < last || r.h > Shape::UNIT || !unit(r.b)) return "its profile makes no sense";
      last = r.h;
      wide = std::max(wide, r.w / 1000.);
    }
    if (s.rises && last != Shape::UNIT) return "its profile does not reach the top";
    // The profile.
    const double big = std::max(across ? sz : std::max(sx, sz), H);
    up.push_back({1, 0, false, 0});
    for (int i = 0; i < s.rises; i++) {
      const Ring a = up.back();
      const double w = s.rise[i].w / 1000., h = s.rise[i].h / 1000.;
      double low = a.h;
      arc(a.w, a.h, w, h, s.rise[i].b, big, fine, [&](double x, double y) {
        low = std::min(h, std::max(low, y));  // a curve that leans over the other way is flattened: nothing goes down again on the way up
        up.push_back({std::min(2., std::max(0., x)), low, true, i});
      });
      up.push_back({w, h, false, i});
    }
    if (!s.rises) up.push_back({1, 1, false, 0});
    for (const Ring &r : up) wide = std::max(wide, r.w);
    int way = 0;  // out and back again at the same height, or out at the very top, would be a sheet without any thickness: drawn, but nobody could stand on it
    for (size_t k = 1; k < up.size(); k++) {
      const double d = up[k].w - up[k - 1].w;
      if (up[k].h - up[k - 1].h > 1e-6) {
        way = 0;
        continue;
      }
      const int now = d > 1e-9 ? 1 : d < -1e-9 ? -1 : 0;
      if ((now && way && now != way) || (now > 0 && up[k].h > 1 - 1e-6)) return "a part of it would be as thin as paper";
      if (now) way = now;
    }
    // The outline.
    if (!s.corners) {
      const int n = turn(std::max(sx, sz) * wide, fine);
      for (int i = 0; i < n; i++) {
        double c = cos(TAU * (double)i / n), d = sin(TAU * (double)i / n);
        if (i % (n / 4) == 0) c = i == 0 ? 1 : i * 2 == n ? -1 : 0, d = i * 4 == n ? 1 : i * 4 == 3 * n ? -1 : 0;
        out.push_back({c * sx, d * sz, true, 0});
      }
    }
    for (int i = 0; i < s.corners; i++) {
      const Shape::Corner &a = s.corner[i], &b = s.corner[(i + 1) % s.corners];
      if (!unit(a.x) || !unit(a.z) || !unit(a.b)) return "a corner lies outside of it";
      out.push_back({a.x / 1000. * sx, a.z / 1000. * sz, false, i});
      arc(a.x / 1000., a.z / 1000., b.x / 1000., b.z / 1000., a.b, std::max(sx, sz) * wide, fine, [&](double x, double z) { out.push_back({x * sx, z * sz, true, i}); });
    }
    const bool slim = narrows();
    if (across && slim)  // the ridge lies over z = 0
      for (size_t j = 0; j < out.size(); j++) {
        const Point a = out[j], b = out[(j + 1) % out.size()];
        if ((a.z < -1e-7 && b.z > 1e-7) || (a.z > 1e-7 && b.z < -1e-7)) out.insert(out.begin() + (long)j + 1, {a.x + (b.x - a.x) * a.z / (a.z - b.z), 0, true, a.from});
      }
    const int n = (int)out.size();
    if (n > SIDES) return "it has too many curved corners";
    // Is it an outline?
    double area = 0;
    hx = hz = 0;
    for (int j = 0; j < n; j++) {
      const Point &a = out[(size_t)j], &b = out[(size_t)((j + 1) % n)];
      if (hypot(b.x - a.x, b.z - a.z) < .01) return "two of its corners are in the same place";
      area += cross(a.x, a.z, b.x, b.z) / 2;
      const Point &next = out[(size_t)((j + 2) % n)];
      if (fabs(cross(b.x - a.x, b.z - a.z, next.x - b.x, next.z - b.z)) < 1e-9 && (b.x - a.x) * (next.x - b.x) + (b.z - a.z) * (next.z - b.z) < 0)
        return "its outline crosses itself";
      hx = std::max(hx, fabs(a.x) * (across ? 1 : wide)), hz = std::max(hz, fabs(a.z) * wide);
      for (int i = 0; i < j - 1; i++) {
        if (!j || (i == 0 && j == n - 1)) continue;
        const Point &c = out[(size_t)i], &d = out[(size_t)i + 1];
        const double p = cross(b.x - a.x, b.z - a.z, c.x - a.x, c.z - a.z), q = cross(b.x - a.x, b.z - a.z, d.x - a.x, d.z - a.z),
                     u = cross(d.x - c.x, d.z - c.z, a.x - c.x, a.z - c.z), v = cross(d.x - c.x, d.z - c.z, b.x - c.x, b.z - c.z);
        if (std::max(p, q) >= -1e-9 && std::min(p, q) <= 1e-9 && std::max(u, v) >= -1e-9 && std::min(u, v) <= 1e-9 &&
            std::max(a.x, b.x) >= std::min(c.x, d.x) - 1e-9 && std::max(c.x, d.x) >= std::min(a.x, b.x) - 1e-9 && std::max(a.z, b.z) >= std::min(c.z, d.z) - 1e-9 &&
            std::max(c.z, d.z) >= std::min(a.z, b.z) - 1e-9)
          return "its outline crosses itself";
      }
    }
    if (area < 0) return "its outline goes round the wrong way";
    if (area < .01) return "it is too large or too small";
    if (hx > MOST / 2 + .0005 || hz > MOST / 2 + .0005) return "it is too large or too small";
    if (!slim) return nullptr;
    // Every side has to be seen from the middle, or, for a gable, from the line below the ridge: then a side stays parallel to itself, and its facets are flat.
    for (int j = 0; j < n; j++) {
      const Point &a = out[(size_t)j], &b = out[(size_t)((j + 1) % n)];
      const double L = hypot(b.x - a.x, b.z - a.z);
      const bool fine_ = across ? fabs(b.x - a.x) < 1e-7 || (fabs(a.z + b.z) > .01 && (a.z + b.z > 0) == (b.x < a.x)) : cross(a.x, a.z, b.x, b.z) > .01 * L;
      if (!fine_) return "it cannot get narrower in this form";
    }
    if (across) {  // facets that are not flat are cut in two, and both the picture and the solids have to cut them at the same places
      const std::vector<double> w = widths();
      for (size_t k = 0; k + 1 < up.size(); k++) {
        const Ring a = up[k], b = up[k + 1];
        std::vector<Ring> in;
        for (double q : w)
          if (q > std::min(a.w, b.w) + SLIM && q < std::max(a.w, b.w) - SLIM) in.push_back({q, a.h + (b.h - a.h) * (q - a.w) / (b.w - a.w), true, b.from});
        if (a.w > b.w) std::reverse(in.begin(), in.end());
        up.insert(up.begin() + (long)k + 1, in.begin(), in.end());
        k += in.size();
      }
    }
    return nullptr;
  }

  // ---- where its points are ----
  int sides() const { return (int)out.size(); }
  int rings() const { return (int)up.size(); }
  vec3 at(int j, int k) const {
    const Point &p = out[(size_t)(j % sides())];
    const Ring &r = up[(size_t)k];
    return {(float)(p.x * (across ? 1 : r.w)), (float)(r.h * H), (float)(p.z * r.w)};
  }
  static constexpr double SLIM = 2e-4;  // widths that are closer than this are the same one
  std::vector<double> widths() const {
    std::vector<double> w, o;
    for (const Ring &r : up) w.push_back(r.w);
    std::sort(w.begin(), w.end());
    for (double v : w)
      if (o.empty() || v - o.back() > SLIM) o.push_back(v);
    return o;
  }

  // ---- its flat upright sides, to build on ----
  // A side as somebody sees it who stands before it: from its left end, a, to the right, as far as it goes and as high as it is upright.
  struct Wall {
    double ax = 0, az = 0, ux = 1, uz = 0, L = 0, high = 0;
    double x(double along, double in) const { return ax + ux * along + uz * in; }  // in: metres behind it
    double z(double along, double in) const { return az + uz * along - ux * in; }
  };
  // False for a side that is curved, or leans from the ground on.
  bool wall(const Shape &s, int side, Wall &w) const {
    if (!s.corners || !s.side(side) || s.corner[side].b) return false;
    int a = -1, b = -1;
    for (int j = 0; j < sides(); j++) {
      if (out[(size_t)j].from == side && a < 0) a = j;
      if (out[(size_t)j].from == (side + 1) % s.corners && b < 0) b = j;
    }
    if (a < 0 || b < 0) return false;
    const Point &p = out[(size_t)a], &q = out[(size_t)b];
    w.L = hypot(p.x - q.x, p.z - q.z);
    if (w.L < 1e-6) return false;
    w.ax = q.x, w.az = q.z, w.ux = (p.x - q.x) / w.L, w.uz = (p.z - q.z) / w.L;
    w.high = 0;
    for (size_t k = 0; k + 1 < up.size() && fabs(up[k + 1].w - 1) < 1e-9; k++) w.high = up[k + 1].h * H;
    return w.high > 1e-6;
  }
  // How far one can go in behind a stretch of it before the shape ends, at most `far`.
  bool deep(const Wall &w, int side, double x0, double x1, double far) const {
    x0 += .02, x1 -= .02;
    const double lo[2] = {x0, .02}, hi[2] = {x1, far};
    for (int j = 0; j < sides(); j++) {
      if (out[(size_t)j].from == side) continue;
      const Point &p = out[(size_t)j], &q = out[(size_t)((j + 1) % sides())];
      auto in = [&](const Point &c) { return std::array<double, 2>{(c.x - w.ax) * w.ux + (c.z - w.az) * w.uz, (c.x - w.ax) * w.uz - (c.z - w.az) * w.ux}; };
      const std::array<double, 2> a = in(p), b = in(q);
      double from = 0, to = 1;
      for (int i = 0; i < 2 && from <= to; i++) {
        const double d = b[(size_t)i] - a[(size_t)i];
        if (fabs(d) < 1e-12) {
          if (a[(size_t)i] < lo[i] || a[(size_t)i] > hi[i]) from = 2;
          continue;
        }
        const double u = (lo[i] - a[(size_t)i]) / d, v = (hi[i] - a[(size_t)i]) / d;
        from = std::max(from, std::min(u, v)), to = std::min(to, std::max(u, v));
      }
      if (from <= to) return false;
    }
    return true;
  }
  // Why one of the fronts does not fit where it is, or nullptr. They are in order already: Shape::sort.
  const char *fronts(const Shape &s) const {
    static thread_local std::string why;
    for (size_t i = 0; i < s.fronts.size(); i++) {
      const WallFront &f = s.fronts[i];
      Wall w;
      const char *no = !wall(s, f.side, w)                                                    ? "needs a flat upright side"
                       : f.h > w.high * 1000 + 1                                              ? "is higher than its side"
                       : f.end() > w.L * 1000 + 1                                             ? "does not fit on its side"
                       : i && s.fronts[i - 1].side == f.side && s.fronts[i - 1].end() > f.x   ? "would stand in another one"
                       : !deep(w, f.side, f.x / 1000., f.end() / 1000., f.def().deep / 1000.) ? "needs a thicker shape behind it"
                                                                                              : nullptr;
      if (!no) continue;
      std::string name = f.def().name;
      name[0] = (char)tolower(name[0]);
      return (why = "the " + name + " on side " + std::to_string(f.side + 1) + " " + no).c_str();
    }
    for (const WallAbove &q : s.above) {
      Wall w;
      const bool flat = wall(s, q.side, w);
      const char *no = !flat ? "need a flat upright side" : q.first > w.high * 1000 - 100 ? "begin above its top" : nullptr;
      for (const WallFront &f : s.fronts)
        if (!no && f.side == q.side && f.h > q.first) no = "begin lower than a front is high";
      if (no) return (why = "the windows on side " + std::to_string(q.side + 1) + " " + no).c_str();
    }
    return nullptr;
  }

  // ---- an outline as convex pieces of up to six corners ----
  typedef std::vector<int> Piece;  // numbers of its corners
  static bool bulges(const std::vector<Point> &p, const Piece &q, double least) {
    for (size_t i = 0; i < q.size(); i++) {
      const Point &a = p[(size_t)q[i]], &b = p[(size_t)q[(i + 1) % q.size()]], &c = p[(size_t)q[(i + 2) % q.size()]];
      if (cross(b.x - a.x, b.z - a.z, c.x - b.x, c.z - b.z) < least) return false;
    }
    return true;
  }
  static std::vector<Piece> pieces(const std::vector<Point> &p) {
    std::vector<Piece> o;
    Piece all;
    for (int i = 0; i < (int)p.size(); i++) all.push_back(i);
    if (bulges(p, all, -1e-9)) {
      for (int i = 1; i + 1 < (int)p.size(); i += 4) {
        Piece q{0};
        for (int k = i; k <= i + 4 && k < (int)p.size(); k++) q.push_back(k);
        o.push_back(q);
      }
      return o;
    }
    while (all.size() >= 3) {  // cut off one ear after another
      const size_t n = all.size();
      size_t ear = n;
      for (size_t i = 0; i < n && ear == n; i++) {
        const Point &a = p[(size_t)all[(i + n - 1) % n]], &b = p[(size_t)all[i]], &c = p[(size_t)all[(i + 1) % n]];
        if (cross(b.x - a.x, b.z - a.z, c.x - b.x, c.z - b.z) < 1e-9) continue;
        bool empty = true;
        for (size_t k = 0; k < n && empty; k++) {
          if (k == i || k == (i + 1) % n || k == (i + n - 1) % n) continue;
          const Point &q = p[(size_t)all[k]];
          empty = cross(b.x - a.x, b.z - a.z, q.x - a.x, q.z - a.z) < -1e-9 || cross(c.x - b.x, c.z - b.z, q.x - b.x, q.z - b.z) < -1e-9 ||
                  cross(a.x - c.x, a.z - c.z, q.x - c.x, q.z - c.z) < -1e-9;
        }
        if (empty) ear = i;
      }
      if (ear == n) {  // only corners that lie on a line are left, or something as thin as one: the flattest goes
        double least = 1e18;
        for (size_t i = 0; i < n; i++) {
          const Point &a = p[(size_t)all[(i + n - 1) % n]], &b = p[(size_t)all[i]], &c = p[(size_t)all[(i + 1) % n]];
          if (const double k = fabs(cross(b.x - a.x, b.z - a.z, c.x - b.x, c.z - b.z)); k < least) least = k, ear = i;
        }
      } else
        o.push_back({all[(ear + n - 1) % n], all[ear], all[(ear + 1) % n]});
      all.erase(all.begin() + (long)ear);
    }
    for (bool more = true; more;) {  // and put together again what stays convex. !more comes first: o[j] may be gone by then
      more = false;
      for (size_t i = 0; i < o.size() && !more; i++)
        for (size_t j = i + 1; j < o.size() && !more; j++)
          for (size_t a = 0; !more && a < o[i].size(); a++)
            for (size_t b = 0; !more && b < o[j].size(); b++) {
              const Piece &x = o[i], &y = o[j];
              if (x[a] != y[(b + 1) % y.size()] || x[(a + 1) % x.size()] != y[b] || x.size() + y.size() - 2 > 6) continue;
              Piece q;
              for (size_t k = 1; k <= x.size(); k++) q.push_back(x[(a + k) % x.size()]);
              for (size_t k = 2; k < y.size(); k++) q.push_back(y[(b + k) % y.size()]);
              if (!bulges(p, q, -1e-9)) continue;
              o[i] = q;
              o.erase(o.begin() + (long)j);
              more = true;
            }
    }
    return o;
  }
  std::vector<Point> ring(double w) const {
    std::vector<Point> o = out;
    for (Point &p : o) p.x *= across ? 1 : w, p.z *= w;
    return o;
  }

  // ---- what can be stood on ----
  // Between two widths the body is one or more storeys, each with a floor and a top that rises evenly from the outer width to the inner one.
  struct Storey {
    double lowI, lowO, topI, topO;
  };
  std::vector<Storey> storeys(double wi, double wo) const {
    const double mid = (wi + wo) / 2;
    std::vector<std::pair<double, double>> b;
    if (mid < 1) b.push_back({0, 0});
    for (size_t k = 0; k + 1 < up.size(); k++) {
      const Ring &p = up[k], &q = up[k + 1];
      if (mid <= std::min(p.w, q.w) || mid >= std::max(p.w, q.w)) continue;
      auto h = [&](double w) { return p.h + (q.h - p.h) * std::min(1., std::max(0., (w - p.w) / (q.w - p.w))); };
      b.push_back({h(wi), h(wo)});
    }
    if (mid < up.back().w) b.push_back({1, 1});
    std::vector<Storey> o;
    for (size_t i = 0; i + 1 < b.size(); i += 2)
      if (b[i + 1].first - b[i].first > 1e-6 || b[i + 1].second - b[i].second > 1e-6) o.push_back({b[i].first, b[i].second, b[i + 1].first, b[i + 1].second});
    return o;
  }
  struct P3 {
    double x, z, h;  // h: how high the top is there, in metres
  };
  // Puts one convex piece into the world: its corners with the height of its top there, its underside, and the sides behind which it goes on.
  static void add(std::vector<Solid> &o, std::vector<P3> c, double low, uint8_t inner, vec3 p, float yaw, int surf, bool thin) {
    for (size_t i = 0; i < c.size() && c.size() > 2;)  // a side without a length goes, with whatever was said about it
      if (const P3 &a = c[i], &b = c[(i + 1) % c.size()]; hypot(b.x - a.x, b.z - a.z) < 1e-6) {
        c.erase(c.begin() + (long)i);
        inner = (uint8_t)((inner & ((1 << i) - 1)) | ((inner >> (i + 1)) << i));
      } else
        i++;
    double area = 0;
    for (size_t i = 0; i < c.size(); i++) area += cross(c[i].x, c[i].z, c[(i + 1) % c.size()].x, c[(i + 1) % c.size()].z) / 2;
    if (c.size() < 3 || c.size() > 6 || area < 1e-7) return;
    // The plane through its top: from the three corners that lie furthest apart.
    double best = 0, gx = 0, gz = 0;
    for (size_t i = 1; i + 1 < c.size(); i++) {
      const double ax = c[i].x - c[0].x, az = c[i].z - c[0].z, bx = c[i + 1].x - c[0].x, bz = c[i + 1].z - c[0].z, k = cross(ax, az, bx, bz);
      const double da = c[i].h - c[0].h, db = c[i + 1].h - c[0].h;
      if (k > best) best = k, gx = (da * bz - db * az) / k, gz = (db * ax - da * bx) / k;
    }
    const double cs = cos((double)yaw), sn = sin((double)yaw);
    double x0 = 1e18, x1 = -1e18, z0 = 1e18, z1 = -1e18, high = -1e18;
    for (P3 &q : c) {
      const double x = q.x * cs - q.z * sn, z = q.x * sn + q.z * cs;
      q.x = x, q.z = z;
      x0 = std::min(x0, x), x1 = std::max(x1, x), z0 = std::min(z0, z), z1 = std::max(z1, z), high = std::max(high, q.h);
    }
    Solid s;
    s.t = SOL_ROOF;
    s.cs = 1, s.sn = 0, s.R = 0;
    // The middle is rounded to what a float can say so far out, and the corners are measured from what came out: so two pieces that meet do meet.
    s.cx = (float)(p.x + (x0 + x1) / 2), s.cz = (float)(p.z + (z0 + z1) / 2);
    s.hx = s.hz = 0;
    s.np = (int)c.size();
    const double mx = (double)s.cx - p.x, mz = (double)s.cz - p.z;
    for (int i = 0; i < s.np; i++) {
      s.pt[i] = {(float)(c[(size_t)i].x - mx), (float)(c[(size_t)i].z - mz)};
      s.hx = std::max(s.hx, fabsf(s.pt[i].x)), s.hz = std::max(s.hz, fabsf(s.pt[i].y));
    }
    s.gx = (float)(gx * cs - gz * sn), s.gz = (float)(gx * sn + gz * cs);
    if (fabsf(s.gx) < 1e-5f && fabsf(s.gz) < 1e-5f) s.gx = s.gz = 0;
    s.y0 = (float)(p.y + low);
    s.ya = (float)(p.y + c[0].h + (gx * cs - gz * sn) * (mx - c[0].x) + (gx * sn + gz * cs) * (mz - c[0].z));
    s.yb = (float)(p.y + high);
    s.inner = inner;
    s.surf = surf, s.thin = thin;
    o.push_back(s);
  }
  // All of it, standing at p. Pieces that touch know it, so nobody is held up by a seam.
  void solids(vec3 p, float yaw, int surf, std::vector<Solid> &o) const {
    const bool thin = H < 1.2;
    if (!narrows() && sides() == 4 && !across) {  // an upright box is what every other part of the game knows best
      const Point &a = out[0], &b = out[1], &c = out[2], &d = out[3];
      if (a.z == b.z && b.x == c.x && c.z == d.z && d.x == a.x) {
        const vec3 mid{(float)((a.x + b.x) / 2), 0, (float)((a.z + c.z) / 2)}, f = yawDir(yaw), r{-f.z, 0, f.x};
        o.push_back(makeSolid(SOL_BOX, p + f * mid.x + r * mid.z, {(float)((b.x - a.x) / 2), 0, (float)((c.z - a.z) / 2)}, yaw, p.y, p.y + (float)H, p.y + (float)H, surf, thin));
        return;
      }
    }
    const std::vector<double> w = widths();
    const int n = sides(), m = (int)w.size() - 1;
    // The next storey further out that has its top at the same height, or none.
    auto beyond = [&](int i, double top) {
      if (i < m)
        for (const Storey &s : storeys(w[(size_t)i], w[(size_t)i + 1]))
          if (s.topI > top - 1e-6 && s.lowI < top - 1e-6) return s.lowI;
      return -1.;
    };
    // The body goes on outside only above `from`: below that there is a wall, so it becomes two pieces.
    auto stack = [&](std::vector<P3> c, double low, double from, uint8_t inner, uint8_t rim) {
      if (from < 0) return add(o, c, low * H, inner, p, yaw, surf, thin);
      if (from > low + 1e-6) {
        std::vector<P3> under = c;
        for (P3 &q : under) q.h = from * H;
        add(o, under, low * H, inner, p, yaw, surf, thin);
        low = from;
      }
      add(o, c, low * H, inner | rim, p, yaw, surf, thin);
    };
    if (w[0] > SLIM) {  // the middle goes from the ground to the top
      const std::vector<Point> r = ring(w[0]);
      const double from = beyond(0, 1);
      for (const Piece &q : pieces(r)) {
        std::vector<P3> c;
        uint8_t in = 0, rim = 0;
        for (size_t i = 0; i < q.size(); i++) {
          const int a = q[i], b = q[(i + 1) % q.size()];
          c.push_back({r[(size_t)a].x, r[(size_t)a].z, H});
          if (b != (a + 1) % n)
            in |= (uint8_t)(1 << i);
          else if (!across || fabs(r[(size_t)a].x - r[(size_t)b].x) > 1e-7)
            rim |= (uint8_t)(1 << i);
        }
        stack(c, 0, from, in, rim);
      }
    }
    for (int i = 0; i < m; i++) {
      const double wi = w[(size_t)i], wo = w[(size_t)i + 1];
      const std::vector<Point> in = ring(wi), ex = ring(wo);
      for (const Storey &s : storeys(wi, wo)) {
        const double from = beyond(i + 1, s.topO), low = std::min(s.lowI, s.lowO);
        for (int j = 0; j < n; j++) {
          const size_t a = (size_t)j, b = (size_t)((j + 1) % n);
          if (across && fabs(ex[a].x - ex[b].x) < 1e-7) continue;  // the upright end of a gable
          auto goes = [&](int k) {  // whether the side k is a slope on this side of the ridge as well
            const Point &e = out[(size_t)((k + n) % n)], &f = out[(size_t)((k + 1) % n)];
            return !across || (fabs(e.x - f.x) > 1e-7 && (e.z + f.z > 0) == (out[a].z + out[b].z > 0));
          };
          const P3 A{ex[a].x, ex[a].z, s.topO * H}, B{ex[b].x, ex[b].z, s.topO * H}, C{in[b].x, in[b].z, s.topI * H}, D{in[a].x, in[a].z, s.topI * H};
          const uint8_t next = goes(j + 1) ? 2 : 0, back = goes(j - 1) ? 8 : 0;  // the sides are A B, B C, C D, D A
          if (!across || fabs(out[a].z - out[b].z) < 1e-7 || fabs(s.topO - s.topI) < 1e-9) {
            stack({A, B, C, D}, low, from, 4 | next | back, 1);
            continue;
          }
          if (hypot(B.x - C.x, B.z - C.z) < 1e-6 || hypot(A.x - D.x, A.z - D.z) < 1e-6) {  // it ends in a point there
            const bool end = hypot(B.x - C.x, B.z - C.z) < 1e-6;
            stack({A, B, end ? D : C}, low, from, end ? (uint8_t)(2 | (back ? 4 : 0)) : (uint8_t)(4 | next), 1);
            continue;
          }
          stack({A, B, C}, low, from, 4 | next, 1);
          stack({A, C, D}, low, from, (uint8_t)(1 | 2 | (back ? 4 : 0)), 0);
        }
      }
    }
  }
  // ---- edges to grind: round every level top that has a wall below it ----
  struct Rim {
    std::vector<vec3> p;
    bool closed;
  };
  std::vector<Rim> rims() const {
    std::vector<Rim> o;
    const int n = sides(), m = rings();
    for (int k = 1; k < m; k++) {
      if (up[(size_t)k].w < SLIM || !(k + 1 == m || (up[(size_t)k + 1].h - up[(size_t)k].h < 1e-6 && up[(size_t)k + 1].w < up[(size_t)k].w - SLIM))) continue;
      const Ring &a = up[(size_t)k - 1], &b = up[(size_t)k];
      const double rise = (b.h - a.h) * H, back = std::max(0., a.w - b.w) * std::min(across ? 1e9 : hx, hz);
      if (rise < .05 || back > rise) continue;  // no wall, but a slope
      auto bends = [&](int j) {  // is there a corner at j that no board gets round?
        if (out[(size_t)j].soft) return false;
        const vec3 e = norm(at(j, k) - at(j + n - 1, k)), f = norm(at(j + 1, k) - at(j, k));
        return dot(e, f) < .86f;
      };
      int first = -1;
      for (int j = 0; j < n && first < 0; j++)
        if (bends(j)) first = j;
      Rim r{{}, first < 0};
      auto finish = [&] {
        float L = 0;
        for (size_t i = 1; i < r.p.size(); i++) L += len(r.p[i] - r.p[i - 1]);
        if (L >= 1) o.push_back(r);
        r.p.clear();
      };
      for (int j = 0; j < n; j++) {
        const int q = (std::max(0, first) + j) % n;
        if (first >= 0 && j && bends(q)) r.p.push_back(at(q, k)), finish();
        r.p.push_back(at(q, k));
      }
      if (first >= 0) r.p.push_back(at(first, k));
      finish();
    }
    return o;
  }
};
