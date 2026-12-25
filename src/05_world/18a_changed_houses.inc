  // ---- buildings that a level has changed ----
  // How much of the tile there is so far, to take away again what has been built since.
  struct Mark {
    size_t v, i, gv, gi, sol, rails, emit, lights, props;
  };
  Mark mark() const {
    return {mesh.v.size(), mesh.i.size(), glass.v.size(), glass.i.size(), sol.size(), rails.size(), emit.size(), lights.size(), props.size()};
  }
  void back(const Mark &m) {
    mesh.v.resize(m.v), mesh.i.resize(m.i), glass.v.resize(m.gv), glass.i.resize(m.gi);
    sol.resize(m.sol), rails.resize(m.rails), emit.resize(m.emit), lights.resize(m.lights), props.resize(m.props);
  }
  std::vector<Houses::Change> changes(int block) const { return level ? Houses::changes(*level, block) : std::vector<Houses::Change>(); }
  static const Houses::Change *changed(const std::vector<Houses::Change> &ch, size_t lot) {
    for (const Houses::Change &c : ch)
      if (c.was.no == (int)lot) return &c;
    return nullptr;
  }
  // What stands along the kerbs was laid out for the buildings that the city had, and stays where it is. Only what belongs to a changed one goes with it, and
  // whatever would now stand in its doors and driveways.
  static void refit(Street &st, const Block &b, std::vector<Lot> lots, const std::vector<Houses::Change> &ch) {
    if (ch.empty()) return;
    for (const Houses::Change &c : ch) lots[c.was.no] = c.lot;
    const Street now = furnish(b, lots);
    st.cut = now.cut;
    auto own = [](const Item &i) { return i.kind == PR_SHED || i.kind == PR_AFRAME; };
    auto at = [&](const Item &i) {
      return std::any_of(ch.begin(), ch.end(), [&](const Houses::Change &c) { return Houses::within(c.was.lot.p, {i.p.x, i.p.z}, 1.2f); });
    };
    st.item.erase(std::remove_if(st.item.begin(), st.item.end(), [&](const Item &i) { return own(i) && at(i); }), st.item.end());
    for (const Item &i : now.item)
      if (own(i) && at(i)) st.item.push_back(i);
    auto inWay = [&](const Item &i) {
      if (own(i) || i.kind >= PR_COUNT) return false;
      for (const Houses::Change &c : ch)
        for (size_t e = 0; e < c.lot.p.size(); e++) {
          if (c.lot.tier.empty() || c.lot.face[e] < FC_STREET || c.lot.face[e] == FC_INNER) continue;
          const vec2 a = c.lot.p[e], d = Houses::along(c.lot.p, e), q = vec2{i.p.x, i.p.z} - a;
          const float x = dot(q, d), out = dot(q, {-d.y, d.x});
          if (out < -.5f || out > WALK_ST + 1.5f) continue;
          for (const Module &m : modules(c.lot, e, b.id)) {
            const float half = drives(m.kind) ? 3.2f : m.kind == MD_APT ? 2.2f : m.kind == MD_HOTEL || m.kind == MD_THEATRE || m.kind == MD_DOCK ? 4.f : 0;
            if (half > 0 && fabsf(x - m.x - m.w * .5f) < half + .4f) return true;
          }
        }
      return false;
    };
    st.item.erase(std::remove_if(st.item.begin(), st.item.end(), inWay), st.item.end());
  }
  // The ground where a building has stood, for what is left free of it. The same from near and far.
  void cleared(const Houses::Change &c) {
    if (!c.moved || (c.lot.tier.empty() && c.lot.use != US_EMPTY)) return;
    padPoly(c.was.lot.p, CURB + .009f, S(0x8f877b, M_PAVER, .85f), Finish(), 0);
  }
  // Something in the yards goes with the building whose wall it hangs on, or gives way to one that has grown.
  static bool inYardOf(const std::vector<Houses::Change> &ch, size_t lot, vec2 a, vec2 b) {
    if (const Houses::Change *c = changed(ch, lot); c && (c->moved || c->lot.H < 11)) return true;
    for (const Houses::Change &c : ch)
      if (c.moved && !c.lot.tier.empty())
        for (int k = 0; k <= 12; k++)
          if (Houses::within(c.lot.p, a + (b - a) * (k / 12.f), .1f)) return true;
    return false;
  }
  // Melbourne: the land under a building is not drawn, because nobody can see it. Here it is, as uneven as it is, so that it meets the footway everywhere.
  void melCleared(const Houses::Change &c) {
    if (!c.moved) return;
    const Poly &p = c.was.lot.p;
    const float y = c.was.at.y;
    MB m = mb();
    if (!farView) {
      const MelLand &l = melLand();
      vec2 lo{1e9f, 1e9f}, hi{-1e9f, -1e9f};
      for (vec2 q : p) lo = {std::min(lo.x, q.x), std::min(lo.y, q.y)}, hi = {std::max(hi.x, q.x), std::max(hi.y, q.y)};
      auto none = [&](int i, int j) { return l.on(i, j) && !(l.flag[j * l.GX + i] & 15); };
      auto V = [&](int i, int j) {
        const float x = (float)MEL_X0 + i, z = (float)MEL_Z0 + j, e = .5f;
        return m.vert({x, l.land(x, z), z}, {l.land(x - e, z) - l.land(x + e, z), 2 * e, l.land(x, z - e) - l.land(x, z + e)}, {x, z});
      };
      for (int j = l.cz(lo.y) - 1; j <= l.cz(hi.y) + 1; j++)
        for (int i = l.cx(lo.x) - 1; i <= l.cx(hi.x) + 1; i++) {
          const vec2 q{MEL_X0 + i + .5f, MEL_Z0 + j + .5f};
          if (!none(i, j) || !Houses::within(p, q, .75f) || (!c.lot.tier.empty() && Houses::within(c.lot.p, q, -1))) continue;
          if (!none(i - 1, j) || !none(i + 1, j) || !none(i, j - 1) || !none(i, j + 1)) continue;  // melGround draws those along the edge
          m.st = melCover(MC_NONE);
          const uint32_t a = V(i, j), b = V(i + 1, j), d = V(i, j + 1), e = V(i + 1, j + 1);
          m.tri(a, e, b);
          m.tri(a, d, e);
        }
    }
    for (size_t i = 0; i < p.size(); i++) {  // the foot of the part of the same building that stands behind
      if (c.was.lot.face[i] != FC_INNER) continue;
      const vec2 a = p[(i + 1) % p.size()], b = p[i], d = norm(b - a);
      const vec3 r{d.x, 0, d.y};
      MB w = facade({a.x, y, a.y}, r, cross(r, vec3{0, 1, 0}));
      w.st = S(rgb(c.was.lot.trim) * .5f, M_STONE, .9f, 0, 1);
      flatWall(w, 0, len(b - a), -4, .02f);
    }
  }
