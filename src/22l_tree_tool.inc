// ============================================================================
//  22l. THE TREES OF A MAP, FOR THE EDITOR
//      With the tool for props the trees that came with a map can be pointed
//      to like anything else that stands in the street. Which one the cross
//      meets, the one in his hand, how that looks before it stands there. What
//      becomes of the map is in city/05l_trees.inc.
// ============================================================================
struct TreeTool {
  typedef CellMap::Tree Tree;
  bool on = false;          // one is in his hand
  int i = -1;               // its place in the list, or -1: a new one
  Tree was{0, 0, 0, 0}, hand{0, 0, 7, 2.8f};  // as it stood when he chose it; and as he would have it now
  float high = 7, held = 0;  // how high he wants it; seconds the key for that has been down
  int over = -1;            // the one under the cross
  GpuMesh ghost;
  int castOf = -1;     // what ghost shows
  float castHigh = 0;

  static const std::vector<Tree> &all() { return cellMap().tree; }
  bool there() const { return over >= 0 && over < (int)all().size() && !all()[(size_t)over].gone(); }
  static float land(const Tree &t) { return cellMap().grows(t.x, t.z); }
  // The nearest tree along a look, closer than best. The trunk comes before everything else; the crown, through which one sees, only counts if crown is set.
  void look(vec3 o, vec3 d, float best, bool crown) {
    const CellMap &m = cellMap();
    over = -1;
    for (size_t n = 0; n < all().size(); n++) {
      const Tree &t = all()[n];
      const vec3 q{t.x - o.x, 0, t.z - o.z};
      const float side = q.x * d.z - q.z * d.x, S = t.size();
      if (t.gone() || fabsf(side) > S * .3f + .3f || len2(q) > best * best * 1.2f + 100 || Lying::drowned(m, t.x, t.z)) continue;
      const float g = land(t);
      if (!crown) {
        const float a = d.x * d.x + d.z * d.z, R = .28f + S * .01f;  // easier to meet than it is thick
        if (a < 1e-6f) continue;
        const float k = (q.x * d.x + q.z * d.z) / a, y = o.y + d.y * k;
        if (k > 0 && k < best && len(vec2{d.x * k - q.x, d.z * k - q.z}) < R && y > g - .2f && y < g + S * .5f) best = k, over = (int)n;
        continue;
      }
      const vec3 r{S * .27f, S * .34f, S * .27f}, c{-q.x / r.x, (o.y - g - S * .66f) / r.y, -q.z / r.z}, e{d.x / r.x, d.y / r.y, d.z / r.z};
      const float a = dot(e, e), b = dot(c, e), h = b * b - a * (dot(c, c) - 1);
      if (h < 0) continue;
      if (const float k = (-b - sqrtf(h)) / a; k > 0 && k < best) best = k, over = (int)n;
    }
  }
  void take(int n, bool copy) {
    was = hand = all()[(size_t)n], high = hand.size(), i = copy ? -1 : n, on = true, held = 0;
  }
  void fresh() { on = true, i = -1, held = 0, hand.h = high, hand.r = high * .4f; }
  void drop() { on = false, over = -1; }
  void follow(vec3 at) { hand = Trees::neat(cellMap(), {at.x, at.z, hand.h, hand.r}); }
  bool grow(int d, bool quick, float dt) {  // a tenth of a metre at once, and more while the key is held
    if (!d) return held = 0, false;
    const bool first = held == 0;
    held += dt;
    if (!first && (held < .35f || fmodf(held, .06f) >= dt)) return true;
    high = clampf(roundf(high * 10 + d * (quick ? 10 : 1)) * .1f, Trees::LEAST, Trees::HIGHEST);
    const Tree k = Trees::sized(cellMap(), i < 0 && !(was.size() > 0) ? Tree{hand.x, hand.z, 7, 2.8f} : Tree{hand.x, hand.z, was.h, was.r}, high);
    return hand.h = k.h, hand.r = k.r, true;
  }
  const char *no() const { return Trees::no(cellMap(), {hand.x, hand.z}, i); }
  bool same() const { return i >= 0 && hand == was; }
  MapStep step() const { return MapStep::tree(i + 1, i < 0 ? hand : was, &hand); }
  MapStep away(int n) const { return MapStep::tree(n + 1, all()[(size_t)n], nullptr); }
  // Its leaves are those that it will have: a new one comes to the end of the list.
  void show() {
    const int of = i < 0 ? (int)all().size() : i;
    if (castOf != of || castHigh != hand.size() || !ghost.n) {
      Kit k;
      k.melTree(of, 0, 0, 0, hand.size(), true);
      ghost.upload(k.mesh);
      castOf = of, castHigh = hand.size();
    }
    if (ghost.n) R.inst(&ghost, mTrans({hand.x, land(hand), hand.z}));
  }
  // Two rings, on the ground and around its crown, and a line between them.
  template <class F>
  static void lines(const Tree &t, F &&f) {
    const float g = land(t), S = t.size();
    const vec3 p{t.x, 0, t.z};
    auto ring = [&](float y, float R) {
      for (int n = 0; n < 20; n++) f(p + yawDir(TAU * n / 20) * R + vec3{0, y, 0}, p + yawDir(TAU * (n + 1) / 20) * R + vec3{0, y, 0});
    };
    ring(g + .1f, .5f), ring(g + S * .66f, S * .29f);
    f(p + vec3{0, g + .1f, 0}, p + vec3{0, g + S, 0});
  }
};
