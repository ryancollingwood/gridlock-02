// ============================================================================
//  22q. LAND IN THE HAND
//      A LandPart (city/05r_land_parts.inc) that follows the cross until it is
//      put down, and the files of those that are kept for other maps. What
//      PartHand is for blocks. MapTool has the tools for it, the editor the
//      keys.
// ============================================================================
struct LandFiles : MapPartFiles<LandFiles, LandPart> {
  static constexpr const char *FOLDER = "/land", *END = ".land", *FRESH = "LAND";
};
static LandFiles landFiles;

struct LandHand {
  bool on = false;
  int kept = -1;        // which of landFiles, or -1: it came from this map
  vec2 size{40, 40};    // of what the tool takes, in metres: whole ones
  LandPart part, now;   // as it was taken; and turned
  int sum = 0, gave = -1;  // gave: sum of the part that everybody has already
  int turn = 0, soft = 8;
  float up = 0;            // metres above where it would lie
  bool mirror = false, cover = true, set = false;
  LandPart::Put setAt;

  void hold(LandPart p) {
    on = true, part = std::move(p), sum = part.sum(), turn = 0, up = 0, mirror = set = false;
    turned();
  }
  void drop() { on = set = false; }
  void turned() { now = part.turned(turn, mirror), linesAt = -1; }
  void spin(int d) {  // about its middle, also when it stays where it is
    const int w = now.w, h = now.d;
    turn = (turn + d + 4) & 3, turned();
    setAt.x += w / 2 - now.w / 2, setAt.z += h / 2 - now.d / 2;
  }
  void flip() { turn = (4 - turn) & 3, mirror = !mirror, turned(); }  // along x, however it is turned
  void lift(float d) {
    const float was = up;
    up = clampf(up + d, -60, 60);
    if (set) setAt.y += (int)lroundf((up - was) * 32);
  }
  void grow(int along, int d) { (along ? size.y : size.x) = clampf((along ? size.y : size.x) + (float)d, 4, (float)LandPart::SIDE); }
  // The cells that the tool would take: the cross is in their middle.
  CellRect box(vec3 p) const {
    const CellMap &m = cellMap();
    const int w = (int)size.x, d = (int)size.y, i = m.cx(p.x) - w / 2, j = m.cz(p.z) - d / 2;
    return {i, j, i + w - 1, j + d - 1};
  }
  const char *grab(vec3 p) {
    LandPart t;
    int high = 0;
    if (const char *no = LandPart::take(cellMap(), box(p).on(cellMap()), t, high)) return no;
    kept = -1, hold(std::move(t));
    return nullptr;
  }
  const char *holdKept(int i) {
    const int n = (int)landFiles.all.size();
    if (!n) return drop(), "No land is kept yet. ; keeps what is in your hand.";
    kept = ((i % n) + n) % n;
    hold(landFiles.all[(size_t)kept].part);
    return nullptr;
  }
  // Where it comes: its middle under the cross, and its edge as high as the land is there without its roads.
  LandPart::Put place(vec3 p) const {
    LandPart::Put q = setAt;
    if (!set) {
      const CellMap &m = cellMap();
      const Shaping k(const_cast<CellMap &>(m));
      q.x = m.cx(p.x) - now.w / 2, q.z = m.cz(p.z) - now.d / 2;
      q.y = LandPart::fine(k.ground(p.x, p.z) + up);
    }
    q.y = std::max(-20 * 32, std::min(200 * 32, q.y));
    q.turn = turn, q.mirror = mirror, q.soft = soft, q.cover = cover;
    return q;
  }
  // What would come of it, worked out again only when it is somewhere else or the map has changed.
  struct Tally {
    size_t cells = 0, left = 0;
    const char *no = nullptr;
    std::vector<std::pair<vec3, vec3>> line;  // the land as it will be
  };
  mutable Tally tally_;
  mutable LandPart::Put linesOf;
  mutable int linesAt = -1;
  const Tally &tally(const LandPart::Put &q) const {
    if (linesAt == mapRoom.version && linesOf == q) return tally_;
    linesAt = mapRoom.version, linesOf = q;
    tally_ = Tally();
    if ((tally_.no = q.no())) return tally_;
    const CellMap &m = cellMap();
    const Shaping k(const_cast<CellMap &>(m));
    std::vector<float> y((size_t)now.w * now.d, -1e9f);
    tally_.left = now.each(k, q, [&](int i, int j, float to, int) { y[(size_t)(j - q.z) * now.w + (i - q.x)] = to, tally_.cells++; });
    if (!tally_.cells) tally_.no = "there is no land that could change";
    // A net over it, with about twenty lines each way. Where a cell stays as it is there is a gap.
    for (int z = 0; z < 2; z++) {
      const int lines = z ? now.w : now.d, along = z ? now.d : now.w, step = std::max(1, lines / 20), hop = std::max(1, along / 40);
      for (int a = 0; a < lines; a = a + 1 < lines ? std::min(a + step, lines - 1) : lines) {
        auto at = [&](int b) {
          const int i = z ? a : b, j = z ? b : a;
          return vec3{k.mid(q.x + i), y[(size_t)j * now.w + i] + .1f, k.mid(q.z + j, true)};
        };
        for (int b = 0; b + 1 < along; b += hop) {
          const vec3 p = at(b), e = at(std::min(along - 1, b + hop));
          if (p.y > -1e8f && e.y > -1e8f) tally_.line.push_back({p, e});
        }
      }
    }
    return tally_;
  }
  template <class F>
  void lines(const LandPart::Put &q, F &&f) const {
    for (const auto &e : tally(q).line) f(e.first, e.second, false);
  }
  // Round what the tool would take, on the ground.
  template <class F>
  void frame(vec3 p, F &&f) const {
    const CellMap &m = cellMap();
    const CellRect r = box(p).on(m);
    if (r.none()) return;
    const float x0 = (float)(m.X0 + r.i0), x1 = (float)(m.X0 + r.i1 + 1), z0 = (float)(m.Z0 + r.j0), z1 = (float)(m.Z0 + r.j1 + 1);
    const vec2 c[4] = {{x0, z0}, {x1, z0}, {x1, z1}, {x0, z1}};
    for (int i = 0; i < 4; i++) {
      const vec2 a = c[i], b = c[(i + 1) % 4];
      const int n = std::max(1, (int)(len(b - a) / 3));
      auto at = [&](int k) {
        const vec2 v = a + (b - a) * ((float)k / n);
        return vec3{v.x, std::max(m.land(v.x, v.y), waterY(v.x, v.y)) + .15f, v.y};
      };
      for (int k = 0; k < n; k++) f(at(k), at(k + 1), false);
    }
  }
};
