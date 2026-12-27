// ---- a shape dressed like a building, in one go ----
// The ground floor of the side that is to be the front, plain walls with barred windows on the other flat ones, rows of windows and the edge of the roof.
// Colours and heights are those that CityPlan::dress gives a house of that kind. All of it can be changed afterwards: nothing remembers how it came there.
struct DressUp {
  struct Def {
    int use;
    const char *name;
    int front, wide;  // what stands in the middle of the front, of FRONTS, and how wide it likes to be, millimetres; -1: nothing
    bool shops;       // beside it. Otherwise walls with barred windows
  };
  enum { SHOP, DOOR, STEPS, LOBBY, CANOPY, HOTEL, DOCK, THEATRE, GARAGE, BANK, GATE, FIRE, WALL };  // as FRONTS
  static const std::vector<Def> &all() {
    typedef CityPlan P;
    static const std::vector<Def> v = {{P::US_TENEMENT, "Tenement house", DOOR, 2400, true},
                                       {P::US_BROWNSTONE, "Brownstone house", STEPS, 6600, false},
                                       {P::US_LOFT, "Loft building", DOCK, 6000, true},
                                       {P::US_PREWAR, "Old apartment house", CANOPY, 7000, false},
                                       {P::US_POSTWAR, "New apartment house", LOBBY, 7000, true},
                                       {P::US_HOTEL, "Hotel building", HOTEL, 9000, true},
                                       {P::US_OFFICE, "Office building", LOBBY, 9000, true},
                                       {P::US_SLAB, "Glass tower", LOBBY, 14000, true},
                                       {P::US_THEATRE, "Theatre building", THEATRE, 16000, false},
                                       {P::US_GARAGE, "Garage building", GARAGE, 7000, false},
                                       {P::US_BANK, "Bank building", BANK, 14000, false},
                                       {P::US_RETAIL, "Row of shops", -1, 0, true},
                                       {P::US_SHED, "Workshop building", GATE, 6500, false},
                                       {P::US_FIRE, "Fire station", FIRE, 7000, false}};
    return v;
  }
  static int kind(int use, int style, bool glass) {  // of ABOVES, the one that comes closest
    int best = 0, most = -1;
    for (int i = 0; i < ABOVE_N; i++) {
      const AboveDef &d = ABOVES[i];
      // Tenements have fire escapes, and nothing else has.
      const int n = (glass ? d.style < 0 : d.style == style) * 2 + (d.use == use) - (d.use == CityPlan::US_TENEMENT && use != d.use);
      if (n > most) most = n, best = i;
    }
    return best;
  }
  // side: the front. look: which one of its kind. Says why it cannot be done, or nullptr.
  static const char *on(Edit &e, int side, int what, int look) {
    const Def &d = all()[(size_t)what];
    ShapeBody b;
    if (const char *no = b.make(e.shape, e.size)) return no;
    ShapeBody::Wall w;
    if (!b.wall(e.shape, side, w)) return "the front has to be a flat upright side";
    CityPlan::Lot l;
    l.p = {{4000, 4000}, {4020, 4000}, {4020, 3985}, {4000, 3985}}, l.face = {CityPlan::FC_STREET, CityPlan::FC_REAR, CityPlan::FC_REAR, CityPlan::FC_REAR};
    Rng r(look * 71 + d.use * 13 + 5);
    l = CityPlan::dress(l, d.use, r);
    Shape &s = e.shape;
    s.wear(l.mat != M_CURTAIN && (l.style == 0 || l.style >= 6) ? 1 : 0), s.colour = (int)l.wall;
    s.fronts.clear(), s.above.clear();
    const int G = std::max((int)lroundf(l.G * 1000), std::max(d.front < 0 ? 0 : FRONTS[d.front].high, 4000));
    for (int i = 0; i < s.sides(); i++) {
      if (!b.wall(s, i, w)) continue;
      const int L = (int)(w.L * 1000), high = (int)(w.high * 1000);
      if (high < G) {
        if (i == side) return "it is too low for a ground floor of that kind";
        continue;
      }
      WallAbove q;
      q.side = i, q.kind = kind(d.use, l.style, l.mat == M_CURTAIN), q.first = G, q.floor = (int)lroundf(l.F * 1000);
      q.look = l.mat == M_CURTAIN ? l.style + look * 6 % 96 : look, q.wall = (int)l.wall, q.trim = (int)l.trim;
      if (high >= G + 100) s.above.push_back(q);
      auto put = [&](int k, int x, int wide) {
        WallFront f;
        f.side = i, f.kind = k, f.x = x, f.w = wide, f.h = G, f.look = (look * 7 + (int)s.fronts.size() * 3) % (WallFront::LOOKS + 1), f.trim = (int)l.trim;
        if (FRONTS[k].arts) f.art = (look * 17 + (int)s.fronts.size() * 11 + 3) % std::min(60, FRONTS[k].arts);
        if (f.no() || s.fronts.size() >= (size_t)WallFront::MOST) return false;
        // They are kept from left to right, and the one in the middle of a side comes first here.
        const auto at = std::find_if(s.fronts.begin(), s.fronts.end(), [&](const WallFront &o) { return o.side == f.side && o.x > f.x; }) - s.fronts.begin();
        s.fronts.insert(s.fronts.begin() + at, f);
        if (!b.fronts(s)) return true;
        s.fronts.erase(s.fronts.begin() + at);
        return false;
      };
      auto fill = [&](int x0, int x1, bool shops) {  // a row of shops, or a plain wall
        const int k = shops ? SHOP : WALL, len = x1 - x0, n = std::max(1, (len + (shops ? 3300 : 7000)) / (shops ? 6600 : 14000));
        if (len / n >= FRONTS[k].least)
          for (int j = 0; j < n; j++) put(k, x0 + len * j / n, len * (j + 1) / n - len * j / n);
      };
      if (i != side) {
        fill(0, L, false);
        continue;
      }
      int k = d.front, wide = k < 0 ? 0 : std::min(std::min(d.wide, FRONTS[k].most), L), x = (L - wide) / 2;
      if (k == DOOR || k == DOCK) x = look % 2 ? 0 : L - wide;  // at one end, and the shops in one row beside it
      const int beside = shopsLeast(d.shops);
      if (k >= 0 && x > 0 && x < beside) x = 0, wide = L - x > FRONTS[k].most ? wide : L;  // what is left over would be too narrow for anything
      bool done = k >= 0 && put(k, x, wide);
      if (!done && k >= 0 && k != DOOR)
        wide = std::min(2400, L), x = (L - wide) / 2, done = put(DOOR, x, wide);  // too thin a shape for a hall, or too narrow a side
      if (!done) wide = 0, x = 0;
      fill(0, x, d.shops), fill(x + wide, L, d.shops);
    }
    return nullptr;
  }

 private:
  static int shopsLeast(bool shops) { return FRONTS[shops ? SHOP : WALL].least; }
};
