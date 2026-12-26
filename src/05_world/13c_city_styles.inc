  // ---- the look of each city: what its ordinary buildings may have, and how often ----
  // The code that decides and draws knows only the table of the city that is loaded. A part whose share is nothing in a table cannot turn up in that
  // city, so whatever belongs to one of them alone needs no test for the city anywhere else. Melbourne's table is in 46b_melbourne_houses.inc.
  struct Share {  // of the choices of an enum, in its order; each number is where the share of that choice ends, the last is 1
    float to[8] = {1, 1, 1, 1, 1, 1, 1, 1};
    Share() {}
    Share(std::initializer_list<float> l) { std::copy(l.begin(), l.end(), to); }
    int at(float q) const {
      int i = 0;
      while (i < 7 && q >= to[i]) i++;
      return i;
    }
  };
  enum HouseKind { HK_BROWNSTONE, HK_TENEMENT, HK_REST, HK_TOWER, HK_N };
  static int houseKind(const Lot &l) { return l.use == US_BROWNSTONE ? HK_BROWNSTONE : l.use == US_TENEMENT ? HK_TENEMENT : l.H > 42 ? HK_TOWER : HK_REST; }
  struct CityStyle {
    float shape[SP_N];             // ShopShape: times its usual weight
    bool highSigns;                // shop signs may sit higher in high ground floors
    bool lanes = false;            // walls marked FC_REAR stand on lanes: no windows on the ground floor, melLane dresses it
    bool escapes, tanks, coolers;  // iron stairs on tenements, water tanks on roofs, air conditioners in windows (higher up the shader tests MELB)
    Share win[HK_N][8];            // UpperWin, by M_FACADE style
    Share edge[HK_N], trim[HK_N];  // RoofEdge, WallTrim
    float oriel[HK_N], balcony;    // chance of bay windows, and of balconies on a post-war block
  };
  static const CityStyle &newYorkStyle() {
    static const CityStyle s = [] {
      CityStyle c;
      for (float &q : c.shape) q = 1;
      c.highSigns = c.escapes = c.tanks = c.coolers = true;
      //                                             plain arched hoods pairs
      for (Share *w : c.win) {
        w[0] = w[7] = {.34f, .56f, .78f, 1};
        w[1] = w[6] = {.4f, .6f, .8f, 1};
        w[2] = {.6f, .6f, .6f, 1};
        w[4] = w[5] = {.5f, .5f, .75f, 1};
      }
      //                       usual brackets parapet gable mansard
      c.edge[HK_BROWNSTONE] = {.3f, .65f, .65f, .65f, 1};
      c.edge[HK_TENEMENT] = {.3f, .56f, .8f, 1};
      c.edge[HK_REST] = c.edge[HK_TOWER] = {.35f, .6f, .8f, 1};
      //                                                none quoins belts piers
      c.trim[HK_BROWNSTONE] = c.trim[HK_TENEMENT] = {.3f, .55f, .8f, 1};
      c.trim[HK_REST] = c.trim[HK_TOWER] = {.5f, .5f, .7f, 1};
      c.oriel[HK_BROWNSTONE] = .4f;
      c.oriel[HK_TENEMENT] = .5f;
      c.oriel[HK_REST] = c.oriel[HK_TOWER] = 0;
      c.balcony = .55f;
      return c;
    }();
    return s;
  }
  // The lanes of a map of one's own are not dressed, so the walls there have their windows down to the ground: see melHouse.
  static const CityStyle &cityStyle() {
    static const CityStyle own = [] {
      CityStyle c = melbourneStyle();
      c.lanes = false;
      return c;
    }();
    return cityDef().look == LOOK_NEW_YORK ? newYorkStyle() : melbourne() ? melbourneStyle() : own;
  }
