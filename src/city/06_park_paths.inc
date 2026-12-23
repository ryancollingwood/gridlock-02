// ---- the paths of Central Park ----
// Every path is a smoothed centre line with a width. A one-metre map made from them tells the ground what it is paved with and the trees where not to stand.
struct ParkPlan {
  static vec2 mid(vec2 a, vec2 b, float t) { return a + (b - a) * t; }
  struct Way {
    float w;
    bool road;
    std::vector<vec2> p;
  };
  static std::vector<Way> plan() {
    std::vector<Way> o = {{7.4f, true, {{440, -946},  {530, -948},  {600, -945},  {680, -944},  {722, -954},  {744, -984},  {738, -1020},
                                        {718, -1060}, {711, -1110}, {712, -1160}, {715, -1225}, {713, -1290}, {702, -1345}, {670, -1380},
                                        {610, -1393}, {540, -1391}, {470, -1392}, {400, -1386}, {346, -1364}, {318, -1318}, {309, -1260},
                                        {313, -1190}, {311, -1120}, {315, -1060}, {318, -1010}, {332, -972},  {370, -951},  {440, -946}}},
                          {6.4f, true, {{440, -922}, {440, -946}}},
                          {6.4f, true, {{616, -922}, {613, -936}, {606, -945}}},
                          {6.4f, true, {{275, -975}, {296, -978}, {322, -992}}},
                          {6.4f, true, {{781, -975}, {762, -977}, {744, -984}}},
                          {6.2f,
                           true,
                           {{275, -1190},
                            {313, -1187},
                            {380, -1180},
                            {450, -1172},
                            {502, -1161},
                            {544, -1161},
                            {584, -1161},
                            {640, -1165},
                            {712, -1160},
                            {742, -1160},
                            {781, -1160}}},
                          {10.5f, false, {{544, -1062}, {544, -1100}, {544, -1134}}},  // the mall
                          {3.4f, false, {{616, -945}, {606, -962}, {598, -990}, {600, -1022}, {612, -1050}, {634, -1066}, {649, -1059}}},
                          {3.4f, false, {{704, -1004}, {708, -985}, {702, -962}, {726, -946}, {760, -938}}},
                          {3.2f, false, {{612, -1050}, {585, -1052}, {544, -1062}}},
                          {3.2f, false, {{318, -968}, {345, -1002}, {398, -1026}, {470, -1044}, {520, -1056}, {544, -1062}}},
                          {3.0f, false, {{345, -1002}, {338, -1050}, {338, -1108}, {378, -1138}, {440, -1138}, {478, -1112}, {480, -1072}, {470, -1044}}},
                          {3.0f, false, {{440, -946}, {432, -985}, {398, -1026}}},
                          {3.0f, false, {{532, -1246}, {532, -1274}, {516, -1318}, {470, -1348}, {420, -1360}, {400, -1386}}},
                          {3.0f, false, {{556, -1246}, {596, -1256}, {626, -1286}, {640, -1316}, {666, -1332}, {704, -1343}}},
                          {3.0f, false, {{275, -1232}, {309, -1230}, {334, -1223.6f}, {390, -1226}, {440, -1240}, {500, -1250}, {532, -1254}, {556, -1250}}},
                          {3.0f, false, {{550, -1086}, {600, -1088}, {624, -1102}}},
                          {3.0f, false, {{656, -1112}, {690, -1114}, {742, -1115}}},
                          {3.0f, false, {{540, -948}, {528, -968}, {530, -986}}},
                          {3.0f, false, {{598, -990}, {576, -1000}, {552, -1005}}},
                          {2.8f, false, {{458, -1172}, {458, -1203}}},
                          {3.2f, false, {{640, -1122}, {640, -1165}}}};
    for (auto &w : o) {
      std::vector<vec2> c = w.p, q;
      int n = (int)c.size();
      for (int i = 0; i + 1 < n; i++) {
        vec2 a = c[std::max(0, i - 1)], b = c[i], d = c[i + 1], e = c[std::min(n - 1, i + 2)];
        if (w.road && n > 20 && !i) a = c[n - 2];
        if (w.road && n > 20 && i == n - 2) e = c[1];
        int m = std::max(1, (int)(len(d - b) / 2.8f));
        for (int j = 0; j < m; j++) {
          float t = (float)j / m, t2 = t * t, t3 = t2 * t;
          q.push_back((b * 2 + (d - a) * t + (a * 2 - b * 5 + d * 4 - e) * t2 + (b * 3 - a - d * 3 + e) * t3) * .5f);
        }
      }
      q.push_back(c.back());
      w.p = q;
    }
    return o;
  }
  static const std::vector<Way> &ways() {
    static const std::vector<Way> w = plan();
    return w;
  }
  enum { PATH = 1, ROAD = 2, KEEP = 4 };  // KEEP: no trees
  struct Raster {
    static constexpr int NX = 508, NZ = 500;
    std::vector<uint8_t> c;
    Raster() : c(NX * NZ, 0) {
      auto disc = [&](vec2 p, float r, int f) {
        for (int j = (int)(p.y - r - PARK_Z0) - 1; j <= p.y + r - PARK_Z0; j++)
          for (int i = (int)(p.x - r - PARK_X0) - 1; i <= p.x + r - PARK_X0; i++)
            if (i >= 0 && j >= 0 && i < NX && j < NZ && len(vec2{PARK_X0 + i + .5f, PARK_Z0 + j + .5f} - p) <= r) c[j * NX + i] |= f;
      };
      for (auto &w : ways())
        for (size_t i = 0; i + 1 < w.p.size(); i++)
          for (float t : {0.f, .33f, .67f}) {
            vec2 p = mid(w.p[i], w.p[i + 1], t);
            disc(p, w.w * .5f, w.road ? ROAD : PATH);
            disc(p, w.w * .5f + (w.road ? 2.6f : 1.9f), KEEP);
          }
      for (vec3 q : {vec3{532, -1005, 23}, {640, -1110, 14}, {650, -1302, 9},  {510, -1082, 13}, {458, -1213, 13}, {768, -937, 14},
                     {287, -936, 13},      {334, -1216, 7},  {594, -1005, 9},  {676, -1032, 30}, {535, -1185, 12}, {544, -1160, 28},
                     {544, -1186, 24},     {544, -1212, 24}, {544, -1232, 18}, {759, -1115, 28}, {506, -958, 9},   {470, -958, 5},
                     {479, -958, 5},       {488, -958, 5},   {522, -958, 6},   {531, -957, 6},   {540, -956, 6},   {430, -1288, 26}})
        disc({q.x, q.y}, q.z, KEEP);
    }
    int at(float x, float z) const {
      int i = (int)floorf(x - PARK_X0), j = (int)floorf(z - PARK_Z0);
      return i < 0 || j < 0 || i >= NX || j >= NZ ? 0 : c[j * NX + i];
    }
  };
  static const Raster &raster() {
    static const Raster r;
    return r;
  }
  // What the park is paved with at a point: roads asphalt, paths concrete, the rest grass.
  static int surface(float x, float z) {
    int f = raster().at(x, z);
    return f & ROAD ? SF_ASPHALT : f & PATH ? SF_CONCRETE : SF_GRASS;
  }
};
