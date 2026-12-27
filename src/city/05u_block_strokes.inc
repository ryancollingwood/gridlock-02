// ============================================================================
//  4u. LAND TOOLS ON BLOCKS
//      A Stroke that means blocks: raise and dig by layers, a flat top, a ramp
//      out of steps, and rocks that are evened out. Only the highest surface
//      of each cell counts, so that none of them reaches into a room. It
//      becomes a job of the block brush, with the same rules.
// ============================================================================
struct BlockStrokes {
  static bool can(int tool) { return tool == Stroke::RAISE || tool == Stroke::LEVEL || tool == Stroke::SMOOTH || tool == Stroke::RAMP; }
  // The highest block of a cell that can be seen: how high its top is, in half metres above CellMap::Y0, or -1; and its material, or 0 for the filling of
  // walls.
  static int top(const CellMap &m, int i, int j, int *what = nullptr) {
    const size_t c = (size_t)j * m.GX + i;
    int up = -1;
    if (what) *what = 0;
    for (const CellMap::Columns *v : {&m.stand, &m.thin})
      for (uint32_t n = v->first[c]; n < v->first[c + 1]; n++)
        if (v->run[n].b > up) {
          up = v->run[n].b;
          if (what) *what = v->run[n].m > MM_CORE ? v->run[n].m : 0;
        }
    return m.Y0 + up * .5f > m.y[c] ? up : -1;
  }
  static int half(const CellMap &m, float y) { return std::max(0, std::min((int)CellMap::HIGHEST, (int)floorf((y - m.Y0) * 2 + .5f))); }
  // stuff: the material of what is built where there is none to go on with.
  // RAISE: s.amount says how many metres, in halves, and s.till where it ends. LEVEL: to the height of s.p. SMOOTH: half a metre at most, whatever the amount.
  // RAMP: from s.p to s.q, exactly as wide and as long as it says, also over open ground.
  static Blocks::Plan plan(const Shaping &k, const Stroke &s, int stuff) {
    const CellMap &m = k.m;
    Blocks::Plan o;
    if (!Shaping::sane(s) || !can(s.tool)) return o.no = "that is no stroke of a brush", o;
    if (stuff <= MM_CORE || stuff >= MM_COUNT) return o.no = "there is no such material", o;
    Blocks::Job t;
    t.work = Blocks::Job::MOULD, t.to = stuff;
    const CellRect r = Shaping::reach(m, s);
    const vec3 way = flat(s.q - s.p);
    const float L = len(way);
    const int step = (int)lroundf(s.amount * 2), to = half(m, s.p.y), till = s.till == Stroke::FREE ? 0 : half(m, clampf(s.till, m.Y0,
        m.Y0 + CellMap::HIGHEST * .5f));
    bool any = false;
    for (int j = r.j0; j <= r.j1; j++)
      for (int i = r.i0; i <= r.i1; i++) {
        if (m.outsideAt(i, j)) continue;
        const vec3 at{k.mid(i) - s.p.x, 0, k.mid(j, true) - s.p.z};
        int what = 0;
        const int up = top(m, i, j, &what);
        if (!what) what = stuff;
        any |= up >= 0;
        auto fill = [&](int a, int b) { t.shift.push_back({i, j, a, std::min(b, (int)CellMap::HIGHEST), what}); };
        auto clear = [&](int a) { t.shift.push_back({i, j, a, CellMap::HIGHEST, 0}); };
        auto set = [&](int a) {
          if (a > up) fill(up, a);
          else if (a < up) clear(a);
        };
        if (s.tool == Stroke::RAMP) {
          const float a = dot(at, way) / L;
          if (a < 0 || a > L || len(at - way * (a / L)) > s.R) continue;
          const int h = half(m, s.p.y + (s.q.y - s.p.y) * (a / L));
          if (up >= 0) set(h);
          // on a tunnel, not in it
          else if (const int land = (int)floorf(((m.roofAt(i, j) ? m.deckY(i, j) : m.y[(size_t)j * m.GX + i]) - m.Y0) * 2 + .02f); h > land)
            fill(std::max(0, land), h);
          continue;
        }
        if (up < 0 || len(at) > s.R) continue;
        if (s.tool == Stroke::LEVEL) set(to);
        if (s.tool == Stroke::RAISE) {
          int h = up + step;
          if (s.till != Stroke::FREE) h = step > 0 ? std::max(up, std::min(h, till)) : std::min(up, std::max(h, till));
          set(std::max(0, h));
        }
        if (s.tool == Stroke::SMOOTH) {
          int sum = 0, n = 0;
          for (int d = 0; d < 9; d++)
            if (const int x = i + d % 3 - 1, z = j + d / 3 - 1; m.on(x, z) && !m.outsideAt(x, z))
              if (const int q = top(m, x, z); q >= 0) sum += q, n++;
          const int gap = sum - up * n;  // n times how far it is from the middle of those beside it
          set(gap * 2 >= n + 1 ? up + 1 : gap * 2 <= -n - 1 ? up - 1 : up);
        }
      }
    if (t.shift.empty()) return o.no = any || s.tool == Stroke::RAMP ? "it is like that already" : "there are no blocks", o;
    return Blocks::plan(k, t);
  }
};
