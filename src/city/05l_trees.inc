// ============================================================================
//  4p. THE TREES OF A MAP
//      A tree that came with a map is one entry of CellMap::tree. Here is what
//      somebody can do to a single one: move it, make it larger or smaller,
//      put down another one, take it away. Which leaves and branches a tree has
//      depends on its place in that list, so nothing in the list ever moves up:
//      a tree that goes leaves a hole (Tree::gone), and a new one comes to the
//      end. Drawing a road leaves such holes as well, see Shaping::fell.
// ============================================================================
struct Trees {
  typedef CellMap::Tree Tree;
  static constexpr float LEAST = 1, HIGHEST = 40;  // metres that somebody can make one high. Those that came with a map may be anything that its file allows
  static constexpr float APART = .8f;              // from the middle of one to the next
  static const int MOST = 30000;                   // Melbourne has under a thousand
  struct Change {
    int i;  // its place in the list
    Tree was, now;
    const char *odd = nullptr;  // what no() said about its old place: a converted map has trees in streets and in walls, and they can go back there
  };
  // As it comes back from the file, where everything about a tree is in tenths of a metre: so all computers have the same one from the start.
  static Tree neat(const CellMap &m, const Tree &t) {
    auto tenths = [](float v, int most) { return (float)std::max(0, std::min(most, (int)lroundf(v * 10))); };
    return {m.X0 + tenths(t.x - m.X0, m.GX * 10) * .1f, m.Z0 + tenths(t.z - m.Z0, m.GZ * 10) * .1f, tenths(t.h, 800) * .1f, tenths(t.r, 400) * .1f};
  }
  // The same tree, but that high.
  static Tree sized(const CellMap &m, Tree t, float high) {
    const float k = high / std::max(.1f, t.size());
    return t.h *= k, t.r *= k, neat(m, t);
  }
  static Tree at(const CellMap &m, int i) { return i >= 0 && i < (int)m.tree.size() ? m.tree[(size_t)i] : m.felled(); }
  // Why none can stand there, or nullptr. i: the tree that it is about, which is not in its own way.
  static const char *no(const CellMap &m, vec2 p, int i) {
    const Shaping k(const_cast<CellMap &>(m));
    const int a = m.cx(p.x), b = m.cz(p.y);
    if (!m.on(a, b) || m.outsideAt(a, b)) return "that is outside the map";
    const int c = m.coverAt(a, b);
    if (c == MC_ROAD || c == MC_TRACK) return "a street is there";
    if (c == MC_WET || Lying::drowned(m, p.x, p.y)) return "there is water";
    if (m.deckAt(a, b)) return "a bridge is there";
    if (!k.bare(a, b)) return "something is built there";
    for (const MapHouse &h : m.house)
      if (Shaping::inside(h, p)) return "a house is there";
    auto by = [&](vec3 q) { return fabsf(q.x - p.x) < 2 && fabsf(q.z - p.y) < 2; };
    auto any = [&](const auto &v) { return std::any_of(v.begin(), v.end(), [&](const auto &q) { return by(q.p); }); };
    const MapPlaces &q = m.place;
    if (by(q.home) || any(q.hospital) || any(q.police) || any(q.paint) || any(q.stall) || any(q.flat)) return "a place that the map needs is there";
    for (size_t n = 0; n < m.tree.size(); n++)
      if (const Tree &t = m.tree[n]; (int)n != i && !t.gone() && len(vec2{t.x, t.z} - p) < APART) return "another tree is there";
    return nullptr;
  }
  // number: of the tree, from 1, or 0 for a new one. from: where it stood when he chose it, so that nobody changes one that is not there any more, or another
  // one that has taken its place. to, size (height, crown) as it is to be; away: it goes. done: what that has changed.
  static bool change(Shaping &k, int number, vec2 from, Tree to, bool away, Change &done) {
    CellMap &m = k.m;
    const int i = number ? number - 1 : (int)m.tree.size();
    const Tree was = at(m, i);
    if (number && (was.gone() || fabsf(was.x - from.x) > .06f || fabsf(was.z - from.y) > .06f)) return k.no("somebody has changed that tree");
    if (!number && (away || m.tree.size() >= (size_t)MOST)) return k.no(away ? "there is no tree" : "the map has too many trees");
    if (!away) {
      if (!(to.h >= 0 && to.h <= 80 && to.r >= 0 && to.r <= 40)) return k.no("a tree cannot have that size");
      to = neat(m, to);
      if (!(to.h == was.h && to.r == was.r) && !(to.size() >= LEAST - .05f && to.size() <= HIGHEST + .15f)) return k.no("a tree cannot have that size");
      if (const char *why = to.x == was.x && to.z == was.z && number ? nullptr : no(m, {to.x, to.z}, i)) return k.no(why);
      if (to == was) return k.no("it is like that already");
    }
    done = {i, was, away ? m.felled() : to, number ? no(m, {was.x, was.z}, i) : nullptr};
    put(k, i, done.now);
    k.trim();
    return true;
  }
  static void put(Shaping &k, int i, const Tree &t) {
    CellMap &m = k.m;
    if (i >= (int)m.tree.size()) m.tree.resize((size_t)i + 1, m.felled());
    for (const Tree &q : {m.tree[(size_t)i], t})  // what the picture has there; verandahs and lamps make room for a tree as well
      if (!q.gone()) k.changed.add(m.cx(q.x - 5), m.cz(q.z - 5)), k.changed.add(m.cx(q.x + 5), m.cz(q.z + 5));
    k.changed = k.changed.on(m);
    m.tree[(size_t)i] = t;
  }
  // From one side of a change to the other, if the tree is still as that change has left it, and nothing has come to stand where it goes.
  static bool back(Shaping &k, const Change &c, bool again) {
    const Tree &has = again ? c.was : c.now, &to = again ? c.now : c.was;
    if (!(at(k.m, c.i) == has)) return k.no("somebody has changed that tree since");
    const char *why = to.gone() || (to.x == has.x && to.z == has.z) ? nullptr : no(k.m, {to.x, to.z}, c.i);
    if (why && (again || !c.odd || strcmp(why, c.odd))) return k.no(why);
    put(k, c.i, to);
    k.trim();
    return true;
  }
};
