// ============================================================================
//  4. THE MAP
//     Midtown on its real grid: 34th to 60th Street, 12th Avenue to 1st, with
//     Broadway cutting across it, the Hudson, the bridge and the Palisades.
//     x runs east, z runs south, y up, metres. 47th Street is z = 0. This file
//     holds the numbers everything else agrees on: where roads, lanes, signals,
//     blocks, land and water are. No geometry is made here.
// ============================================================================

static const int AV_N = 14, ST_LO = 33, ST_HI = 60;  // avenues 12..1 (index 0..13), streets by their number
static const float AV_P = 176, ST_P = 76, AV_X0 = -440, CURB = .14f, WALK_AV = 5, WALK_ST = 5.5f;
static const float WATER_Y = -2.2f, SHORE_W = -478, SHORE_E = 1908, NJ_SHORE = -1270, NJ_TOP = -1375, NJ_Y = 40, NJ_LOW = 2, RIVERBED = -9;
static const float MAP_X0 = -1860, MAP_X1 = 1990, MAP_Z0 = -1410, MAP_Z1 = 1120;  // the player is turned back here
enum Av { A12, A11, A10, A9, A8, A7, A6, A5, AMAD, APARK, ALEX, A3, A2, A1 };
static const char *AV_NAME[AV_N] = {"12 AV", "11 AV",      "10 AV",   "9 AV",         "8 AV", "7 AV", "AV OF THE AMERICAS",
                                    "5 AV",  "MADISON AV", "PARK AV", "LEXINGTON AV", "3 AV", "2 AV", "1 AV"};

static inline float avX(int i) { return AV_X0 + AV_P * i; }                            // centre line of an avenue
static inline float stZ(int n) { return (47 - n) * ST_P; }                             // centre line of a street
static inline float avHW(int i) { return i == A12 ? 13.f : i == APARK ? 11.f : 8.f; }  // half width of the roadway, kerb to centre
static inline float stHW(int n) { return n == 34 || n == 42 || n == 57 || n == 59 ? 9.f : 6.f; }
static inline int avDir(int i) {
  return i == A12 || i == APARK ? 0 : i == A10 || i == A8 || i == A6 || i == AMAD || i == A3 || i == A1 ? 1 : -1;
}                                                                                                        // 1 uptown (-z), -1 downtown (+z), 0 both
static inline int stDir(int n) { return stHW(n) > 7 || n <= ST_LO || n >= ST_HI ? 0 : n & 1 ? -1 : 1; }  // 1 eastbound (+x), -1 westbound, 0 both

// Broadway: a straight cut from Columbus Circle to Herald Square, one way downtown.
static const vec2 BWAY_A{264, -912}, BWAY_B{616, 988};
static const float BWAY_HW = 7, BWAY_WALK = 4.5f;
static inline float bwayX(float z) { return BWAY_A.x + (BWAY_B.x - BWAY_A.x) * (z - BWAY_A.y) / (BWAY_B.y - BWAY_A.y); }
static const vec2 BWAY_D = norm(BWAY_B - BWAY_A);  // heading downtown

// Central Park (its southern end) and its pond.
static const float PARK_X0 = 277, PARK_X1 = 779, PARK_Z0 = -1420, PARK_Z1 = -926;
static const vec2 POND{655, -1010};
static const float POND_R = 46, POND_Y = -.35f;
static inline bool inPark(float x, float z) { return !melbourne() && x > PARK_X0 && x < PARK_X1 && z < PARK_Z1; }
static inline bool inRiver(float x) { return !melbourne() && ((x < SHORE_W && x > NJ_SHORE) || x > SHORE_E); }

// The bridge: up the 57th Street corridor from 10th Avenue, over 11th and 12th, across the Hudson onto the cliff top.
static const float BR_Z = -760, BR_HW = 10, BR_OUT = 12.8f, BR_X0 = -98, BR_X1 = -470, BR_X2 = NJ_TOP, BR_Y1 = 28, BR_YM = 43, BR_TOWER_E = -590,
                   BR_TOWER_W = -1150, BR_TOWER_H = 118;
static inline float bridgeY(float x) {  // deck height along the crossing
  if (x > BR_X0) return 0;
  if (x < BR_X2) return NJ_Y;
  if (x > BR_X1) {
    float u = (BR_X0 - x) / (BR_X0 - BR_X1);
    float e = .10f;
    float s = 1 / (1 - e);
    return BR_Y1 * (u < e ? s * u * u / (2 * e) : s * (u - e * .5f)) * (1 / (s * (1 - e * .5f)));
  }  // eases off the street, then a steady climb
  float u = (BR_X1 - x) / (BR_X1 - BR_X2), a = BR_Y1, b = NJ_Y, c = BR_YM;
  return lerp(a, b, u) + 4 * u * (1 - u) * (c - (a + b) * .5f);
}
// Would something h metres high standing at p poke into the viaduct above it?
static inline bool underDeck(vec3 p, float h) {
  if (melbourne()) return false;
  float y = bridgeY(p.x);
  return p.x < BR_X0 && p.x > SHORE_W && fabsf(p.z - BR_Z) < BR_OUT + (h > 6.5f ? 3.f : .6f) && p.y < y - .3f && p.y + h > y - 2.4f;
}
// Where the roads of the interchange beside the eastern tower lie: a two-way ramp up from 12th Avenue at 52nd Street, which splits into the way off the bridge
// and the way onto it (under the deck, round a loop and in from the north).
static const vec3 RAMP_FOOT{-440, 0, -380}, RAMP_FORK{-496, 20.4f, -612}, BR_JOIN{-560, 0, BR_Z};
static const float RAMP_HW = 5.4f, SPUR_HW = 3.9f, TOLL_HW = 18, TOLL_X = -1490;
// Points every step metres along straight runs and arcs; pitch(s) gives the slope at each distance, and heights are scaled so the path ends at y1.
struct Tracer {
  std::vector<vec3> p;
  vec2 at;
  float dir;  // dir: heading, 0 = +x, turning right increases it
  Tracer(vec2 o, float d) : at(o), dir(d) { p.push_back({o.x, 0, o.y}); }
  Tracer &run(float L, float step = 4) {
    int n = std::max(1, (int)(L / step));
    for (int i = 0; i < n; i++) {
      at = at + vec2{cosf(dir), sinf(dir)} * (L / n);
      p.push_back({at.x, 0, at.y});
    }
    return *this;
  }
  Tracer &turn(float ang, float r, float step = 3) {
    int n = std::max(2, (int)(fabsf(ang) * r / step));
    for (int i = 0; i < n; i++) {
      float a = ang / n;
      dir += a * .5f;
      at = at + vec2{cosf(dir), sinf(dir)} * (2 * r * sinf(fabsf(a) * .5f));
      dir += a * .5f;
      p.push_back({at.x, 0, at.y});
    }
    return *this;
  }
  std::vector<vec3> climb(float y0, float y1, const std::function<float(vec3, float)> &pitch) {
    std::vector<float> h(p.size(), 0);
    float s = 0;
    for (size_t i = 1; i < p.size(); i++) {
      float L = len(p[i] - p[i - 1]);
      s += L;
      h[i] = h[i - 1] + L * pitch((p[i] + p[i - 1]) * .5f, s);
    }
    for (size_t i = 0; i < p.size(); i++) p[i].y = y0 + (y1 - y0) * h[i] / h.back();
    return p;
  }
};
// The road down the face of the Palisades: out of Pershing Road, a long leg north, two hairpins, and into River Road.
static const std::vector<vec3> &cliffRoad() {
  static const std::vector<vec3> p = [] {
    Tracer t({-1420, 200}, 0);
    t.run(30).turn(-PI / 2, 24).run(124).turn(PI, 12, 2).run(98).turn(-PI, 12, 2).run(172).turn(PI / 2, 18);
    t.p.back() = {-1300, 0, -40};
    return t.climb(NJ_Y, NJ_LOW, [](vec3 q, float) {
      bool hair = q.z < 54 && q.x < -1341, hair2 = q.z > 148 && q.x > -1343 && q.x < -1317;
      return q.x < -1376 ? 0.f : hair || hair2 ? .040f : q.x < -1330 ? .104f * smooth(200, 180, q.z) + .02f : q.z > 10 ? .070f : q.z > -10 ? .03f : 0.f;
    });
  }();
  return p;
}
static const std::vector<vec3> &rampUp() {  // 12th Avenue to the fork
  static const std::vector<vec3> p = [] {
    Tracer t({RAMP_FOOT.x, RAMP_FOOT.z}, PI);
    t.run(30).turn(PI / 2, 26).run(RAMP_FOOT.z - 26 - RAMP_FORK.z);
    return t.climb(0, RAMP_FORK.y, [](vec3 q, float s) { return smooth(26, 50, s) * smooth(RAMP_FORK.z + 12, RAMP_FORK.z + 38, q.z); });
  }();
  return p;
}
static std::vector<vec3> bend(vec2 a, vec2 ta, vec2 tb, vec2 b) {
  std::vector<vec3> o;
  for (int i = 0; i <= 34; i++) {
    float t = i / 34.f, u = 1 - t;
    vec2 q = a * (u * u * u) + ta * (3 * u * u * t) + tb * (3 * u * t * t) + b * (t * t * t);
    o.push_back({q.x, 0, q.y});
  }
  return o;
}  // a smooth curve between two headings
// Gives a ramp its heights: it lies on the deck while within the bridge's width, and climbs evenly from there to height y, which it keeps for the last `level`
// metres.
static std::vector<vec3> hang(std::vector<vec3> v, float y, float level) {
  const float R_ = BR_HW + 4;
  bool front = fabsf(v[0].z - BR_Z) < R_;
  if (!front) std::reverse(v.begin(), v.end());
  std::vector<float> d(v.size(), 0);
  size_t k = 0;
  for (size_t i = 1; i < v.size(); i++) {
    d[i] = d[i - 1] + len(flat(v[i] - v[i - 1]));
    if (!k && fabsf(v[i].z - BR_Z) > R_) k = i;
  }
  float y0 = bridgeY(v[k].x), L = d.back() - d[k] - level;
  for (size_t i = 0; i < v.size(); i++) {
    float t = sat((d[i] - d[k]) / L), e = .10f;
    float s = 1 / (1 - e), c = t < e ? s * t * t / (2 * e) : t > 1 - e ? 1 - s * (1 - t) * (1 - t) / (2 * e) : s * (t - e * .5f);
    v[i].y = i <= k ? bridgeY(v[i].x) : lerp(y0, y, c);
  }
  if (!front) std::reverse(v.begin(), v.end());
  return v;
}
static const std::vector<vec3> &rampOff() {
  static const std::vector<vec3> p = hang(bend({BR_JOIN.x, BR_JOIN.z}, {-532, -735}, {-506, -680}, {-499, RAMP_FORK.z}), RAMP_FORK.y, 24);
  return p;
}                                           // deck to fork: leaves the eastbound side
static const std::vector<vec3> &rampOn() {  // fork to deck: under it, round, and into the westbound side
  static const std::vector<vec3> p = [] {
    std::vector<vec3> v;
    const float r = 30, z = -782;
    v.push_back({-493, 0, -776});
    for (int i = 0; i < 16; i++) {
      float a = PI / 2 * i / 16;
      v.push_back({-493 - r + r * cosf(a), 0, z - r * sinf(a)});
    }
    auto w = bend({-493 - r, z - r}, {-568, z - r}, {-564, -784}, {BR_JOIN.x, BR_JOIN.z});
    v.insert(v.end(), w.begin(), w.end());
    v = hang(v, RAMP_FORK.y, 0);
    std::vector<vec3> o;
    for (int i = 0; i < 28; i++) o.push_back({-493, RAMP_FORK.y, lerp(RAMP_FORK.z, -776, i / 28.f)});
    o.insert(o.end(), v.begin(), v.end());
    return o;
  }();
  return p;
}
static const float NJ_AV[3] = {-1420, -1560, -1740};
static const char *NJ_AV_NAME[3] = {"BOULEVARD EAST", "PALISADE AV", "BERGENLINE AV"};
static const float NJ_ST[10] = {-1060, -900, BR_Z, -600, -440, -280, -120, 40, 200, 400};
static const float NJ_HW = 6.5f, RIVER_RD = -1300;
static const float YARD_X = -1150, YARD_Z0 = 470, YARD_Z1 = 700, PIT_X0 = -1812, PIT_X1 = -1580, PIT_Z0 = 452, PIT_Z1 = 760, PIT_Y = 26, EDR_X = 1895,
                   EDR_HW = 7.4f;               // the export terminal's landfill; the quarry; the drive along the East River
static const vec3 NJ_YARD{-1212, NJ_LOW, 612};  // stolen cars are delivered here
static inline bool onFill(float x, float z) { return x >= NJ_SHORE && x < YARD_X && z > YARD_Z0 && z < YARD_Z1; }
static inline bool inPit(float x, float z) { return x > PIT_X0 && x < PIT_X1 && z > PIT_Z0 && z < PIT_Z1; }

static float landNoise(float x, float z) {  // smooth value noise, one bump per unit, 0..1
  int i = (int)floorf(x), j = (int)floorf(z);
  float u = x - i, v = z - j;
  u = u * u * (3 - 2 * u);
  v = v * v * (3 - 2 * v);
  auto h = [](int a, int b) {
    uint32_t q = (uint32_t)a * 374761393u + (uint32_t)b * 668265263u;
    q = (q ^ (q >> 13)) * 1274126177u;
    return ((q ^ (q >> 16)) & 0xffff) / 65535.f;
  };
  return lerp(lerp(h(i, j), h(i + 1, j), u), lerp(h(i, j + 1), h(i + 1, j + 1), u), v);
}
// The brink of the cliff: x of the edge of the plateau. Straight where the bridge lands and where the road runs below.
static float brink(float z) {
  if (fabsf(z - BR_Z) < 17) return NJ_TOP + 4;
  float k = smooth(215, 250, z) + smooth(25, -10, z) - (1 - smooth(18, 50, fabsf(z - BR_Z)));
  return NJ_TOP + (k > 0 ? sat(k) * (9 * (landNoise(z * .021f, 3.3f) - .5f) + 4 * (landNoise(z * .083f, 7.1f) - .5f)) : 0);
}
static float talusTop(float z) { return 16 + 9 * landNoise(z * .017f, 11.7f); }  // where the bare columns end and the fallen rock begins

// The motocross course on the quarry floor: a closed line with the height of the dirt above the floor at every half metre.
struct Course {
  std::vector<vec3> p;
  std::vector<vec2> gate;
  float len = 0;
};
static const Course &njCourse() {
  static const Course c = [] {
    Course c;
    Tracer t({-1770, 700}, 0);  // start straight along the south wall, then switchbacks north and home down the west side
    t.run(120, .5f)
        .turn(-PI, 17, .5f)
        .run(96, .5f)
        .turn(PI, 16, .5f)
        .run(112, .5f)
        .turn(-PI, 17, .5f)
        .run(92, .5f)
        .turn(PI, 16, .5f)
        .run(96, .5f)
        .turn(-PI / 2, 15, .5f)
        .run(16, .5f)
        .turn(-PI / 2, 15, .5f)
        .run(137, .5f)
        .turn(-PI / 2, 15, .5f);
    float gap = t.at.y;
    t.run(std::max(1.f, 685 - gap), .5f).turn(-PI / 2, 15, .5f);
    c.p = t.p;
    c.len = c.p.size() * .5f;
    auto bump = [&](float s0, float up, float top, float down, float h, float dy = 0) {
      for (size_t i = 0; i < c.p.size(); i++) {
        float s = i * .5f - s0;
        if (s < 0 || s > up + top + down) continue;
        c.p[i].y += (s < up ? h * powf(s / up, 1.35f) : s < up + top ? h : h * (1 - smooth(0, 1, (s - up - top) / down))) + (s > up && s < up + top ? dy : 0);
      }
    };
    bump(34, 11, 9, 13, 2.6f);
    bump(74, 9, .5f, 6, 2.2f);
    bump(92, 6, .5f, 11, 2.0f);                                       // tabletop, then a double
    for (int k = 0; k < 11; k++) bump(196 + k * 6.f, 3, 0, 3, .75f);  // whoops
    bump(322, 12, 14, 14, 3.4f);
    bump(372, 8, .5f, 6, 1.9f);
    for (int k = 0; k < 3; k++) bump(492 + k * 19.f, 7, 1, 8, 1.6f);
    bump(640, 13, 10, 15, 3.8f);
    bump(700, 8, .5f, 7, 1.7f);
    bump(800, 9, .5f, 7, 2.4f);
    bump(819, 7, .5f, 12, 2.2f);
    for (int k = 0; k < 7; k++) bump(852 + k * 6.f, 3, 0, 3, .7f);
    for (float g = 6; g < c.len; g += 62) {
      vec3 q = c.p[(size_t)(g * 2)];
      c.gate.push_back({q.x, q.z});
    }
    return c;
  }();
  return c;
}
static const std::vector<vec3> NJ_TRACK = [] {
  std::vector<vec3> o;
  for (vec2 g : njCourse().gate) {
    float y = 0, d = 1e9f;
    for (auto &q : njCourse().p) {
      float e = len(vec2{q.x, q.z} - g);
      if (e < d) {
        d = e;
        y = q.y;
      }
    }
    o.push_back({g.x, PIT_Y + .1f + y, g.y});
  }
  return o;
}();  // gates of the motocross course, in order, start line first; it is a closed lap
// Jersey land that is not simply flat, on two grids: the cliff strip every 2 m and the quarry every metre. Meshes use the same points and diagonals, so wheels
// meet what the eye sees.
struct NjLand {
  static constexpr float CX0 = -1386, CZ0 = -1500;
  static const int CX = 41, CZ = 1351, PX = 233, PZ = 309;
  std::vector<float> cliff, pit, rut;  // rut: distance from the middle of the dirt track
  static float tri(const std::vector<float> &g, int nx, int nz, float u, float v) {
    int i = std::max(0, std::min(nx - 2, (int)floorf(u))), j = std::max(0, std::min(nz - 2, (int)floorf(v)));
    u = sat(u - i);
    v = sat(v - j);
    float a = g[j * nx + i], b = g[j * nx + i + 1], c = g[(j + 1) * nx + i], d = g[(j + 1) * nx + i + 1];
    return u > v ? a + (b - a) * u + (d - b) * v : a + (d - c) * u + (c - a) * v;
  }
  float cliffY(float x, float z) const { return tri(cliff, CX, CZ, (x - CX0) * .5f, (z - CZ0) * .5f); }
  float pitY(float x, float z) const { return tri(pit, PX, PZ, x - PIT_X0, z - PIT_Z0); }
  static float talus(float x, float z) {
    float t = x - brink(z);
    if (t <= 0) return NJ_Y;
    float T = talusTop(z);
    if (t < 3) return lerp(NJ_Y, T, t / 3);
    float q = sat((t - 3) / (T * 1.35f));
    return NJ_LOW + (T - NJ_LOW) * powf(1 - q, 1.25f) + (1 - q) * sat(q * 8) * 2.2f * (landNoise(x * .22f, z * .22f) - .4f);
  }
  NjLand() {
    const auto &r = cliffRoad();
    size_t n = r.size(), h1 = 0, h2 = 0;
    for (size_t i = 0; i < n; i++) {
      if (r[i].x < -1340 && r[i].z < r[h1].z) h1 = i;
      if (r[i].x > -1343 && r[i].x < -1317 && r[i].z > r[h2].z - (r[h2].x < -1343 ? 1e4f : 0)) h2 = i;
    }
    const float S0 = NJ_HW + 1.7f;  // the level shelf the road needs
    cliff.resize(CX * CZ);
    for (int j = 0; j < CZ; j++)
      for (int i = 0; i < CX; i++) {
        float x = CX0 + i * 2, z = CZ0 + j * 2, y = talus(x, z);
        if (z > -80 && z < 230 && x > brink(z)) {
          float W = 1 / 36.f, H = y * W;
          size_t cut[4] = {0, h1, h2, n - 1};
          for (int k = 0; k < 3; k++) {
            float bd = 1e9f, by = 0;
            for (size_t q = cut[k]; q < cut[k + 1]; q++) {
              vec3 a = r[q], e = r[q + 1] - a;
              float L2 = e.x * e.x + e.z * e.z;
              if (L2 < 1e-6f) continue;
              float t = sat(((x - a.x) * e.x + (z - a.z) * e.z) / L2), dx = x - a.x - e.x * t, dz = z - a.z - e.z * t, d = dx * dx + dz * dz;
              if (d < bd) {
                bd = d;
                by = a.y + e.y * t;
              }
            }
            float d = std::max(0.f, sqrtf(bd) - S0), w = sat(1.4f - d / 40) / (d * d + .0004f);
            W += w;
            H += w * by;
          }
          y = H / W;
        }
        if (x > -1308) y = NJ_LOW;
        cliff[j * CX + i] = y;
      }
    pit.resize(PX * PZ);
    rut.resize(PX * PZ);
    std::vector<float> bd(PX * PZ, 1e9f), by(PX * PZ, 0);
    const auto &c = njCourse();
    for (auto &q : c.p) {
      int a = (int)(q.x - PIT_X0), b = (int)(q.z - PIT_Z0);
      for (int j = std::max(0, b - 9); j <= std::min(PZ - 1, b + 10); j++)
        for (int i = std::max(0, a - 9); i <= std::min(PX - 1, a + 10); i++) {
          float dx = PIT_X0 + i - q.x, dz = PIT_Z0 + j - q.z, d = dx * dx + dz * dz;
          if (d < bd[j * PX + i]) {
            bd[j * PX + i] = d;
            by[j * PX + i] = q.y;
          }
        }
    }
    for (int j = 0; j < PZ; j++)
      for (int i = 0; i < PX; i++) {
        float x = PIT_X0 + i, z = PIT_Z0 + j, w = 5 * landNoise(x * .05f, z * .05f),
              e = std::min(std::min(x - PIT_X0, PIT_X1 - x), std::min(z - PIT_Z0, PIT_Z1 - z)) - w;
        auto face = [](float a) { return smooth(0, 2.2f, a); };  // two benches cut into the rock, then the floor
        float d0 = sqrtf(bd[j * PX + i]);
        rut[j * PX + i] = d0;
        float y = NJ_Y - 7 * face(e - 3) - 7 * face(e - 14);
        float rx = x - (PIT_X0 + 12);
        if (fabsf(rx) < 9 && z < PIT_Z0 + 106)
          y = lerp(NJ_Y - 14 * smooth(4, 104, z - PIT_Z0), y, smooth(6, 9, fabsf(rx)));  // the haul road down from the north
        if (e > 17) y += .8f * (landNoise(x * .09f, z * .09f) - .5f) * sat((e - 17) / 6);
        float d = d0;
        if (d < 9) {
          float t = PIT_Y + .1f + by[j * PX + i];
          y = lerp(t, y, smooth(4.6f, 8.6f, d));
        }
        pit[j * PX + i] = y;
      }
    for (size_t k = 0; k + 12 < c.p.size(); k += 2) {  // banked walls on the outside of the bends
      vec3 a = c.p[k + 6] - c.p[k], b = c.p[k + 12] - c.p[k + 6];
      float t = cross(flat(a), flat(b)).y;
      if (fabsf(t) < .5f) continue;
      vec3 q = c.p[k + 6], o = norm(vec3{-a.z, 0, a.x}) * (t > 0 ? 1.f : -1.f);
      for (float s = 2; s < 8.5f; s += .5f)
        for (float f = -1; f <= 1; f += .5f) {
          vec3 g = q + o * s + norm(flat(a)) * f;
          int i = (int)roundf(g.x - PIT_X0), j = (int)roundf(g.z - PIT_Z0);
          if (i < 0 || j < 0 || i >= PX || j >= PZ) continue;
          float h = PIT_Y + .1f + q.y + 2.3f * powf(sat((s - 1.6f) / 4.4f), 1.7f) * smooth(8.5f, 7, s);
          pit[j * PX + i] = std::max(pit[j * PX + i], h);
        }
    }
  }
};
static const NjLand &njLand() {
  static const NjLand l;
  return l;
}
static float njY(float x, float z) {
  if (x > NJ_SHORE) return onFill(x, z) ? NJ_LOW : RIVERBED;
  if (x > -1308) return NJ_LOW;
  if (x > NjLand::CX0) return njLand().cliffY(x, z);
  return inPit(x, z) ? njLand().pitY(x, z) : NJ_Y;
}

static float parkHill(float x, float z) {
  float e = std::min(std::min(x - PARK_X0, PARK_X1 - x), std::min(PARK_Z1 - z, z - PARK_Z0 + 60));
  if (e <= 0) return 0;
  float f = smooth(0, 42, e), h = 2.3f + 2.0f * sinf(x * .023f + 1.1f) * sinf(z * .027f) + 1.2f * sinf(x * .049f + z * .033f) + .5f * sinf(x * .11f - z * .09f);
  float d = len(vec2{x, z} - POND);
  return lerp(CURB, h, f) * smooth(POND_R * .8f, POND_R + 26, d) - 1.6f * smooth(POND_R + 2, POND_R - 14, d);
}
// Height of the land itself (no kerbs, decks or buildings).
static float terrainY(float x, float z) {
  if (melbourne()) return melLand().land(x, z);
  if (x >= SHORE_W && x <= SHORE_E) return inPark(x, z) ? parkHill(x, z) : 0;
  return x > SHORE_E ? RIVERBED : njY(x, z);
}
static inline bool terrainFlat(float x, float z) { return melbourne() ? false : x >= SHORE_W && x <= SHORE_E ? !inPark(x, z) : x < NjLand::CX0 && !inPit(x, z); }
static vec3 terrainN(float x, float z) {
  if (terrainFlat(x, z)) return {0, 1, 0};
  const float e = .4f;
  return norm(vec3{terrainY(x - e, z) - terrainY(x + e, z), 2 * e, terrainY(x, z - e) - terrainY(x, z + e)});
}
// The land or, in Melbourne, the bridge deck: whichever something at height y rests on.
static inline float floorY(float x, float z, float y) { return melbourne() ? melLand().floor(x, z, y + 1) : terrainY(x, z); }
// Where a new game begins.
static inline vec3 homePoint() { return melbourne() ? vec3{21.5f, 9.4f, 316} : vec3{-33, 0, -1}; }
static inline float waterY(float x, float z) {
  if (melbourne()) return melLand().water(x, z);
  return inRiver(x) ? WATER_Y : len(vec2{x, z} - POND) < POND_R + 6 && inPark(x, z) ? POND_Y : -1e9f;
}  // surface height, or far below when there is none

// ---- blocks ----------------------------------------------------------------
// Block (i, n) lies between avenues i and i+1 and between street n+1 (north) and street n (south).
enum Special {
  BK_CITY,
  BK_SKATE,
  BK_TIMES,
  BK_EMPIRE,
  BK_HERALD,
  BK_GARDEN,
  BK_POST,
  BK_BRYANT,
  BK_ROCK,
  BK_MOMA,
  BK_PATRICK,
  BK_CENTRAL,
  BK_CHRYSLER,
  BK_CITICORP,
  BK_PLAZA,
  BK_CARNEGIE,
  BK_PORTAUTH,
  BK_JAVITS,
  BK_LEVER,
  BK_CIRCLE,
  BK_PARK,
  BK_HELMSLEY
};
enum District { DS_HELLS, DS_THEATER, DS_GARMENT, DS_MIDTOWN, DS_EAST, DS_TURTLE, DS_UPPER, DS_PIERS, DS_PARK, DS_JERSEY, DS_BRIDGE, DS_RIVER };
static const char *DS_NAME[] = {"HELL'S KITCHEN", "THEATER DISTRICT", "GARMENT DISTRICT",     "MIDTOWN",       "MIDTOWN EAST", "TURTLE BAY", "UPPER SIDE",
                                "HUDSON PIERS",   "CENTRAL PARK",     "PALISADE HEIGHTS, NJ", "HUDSON BRIDGE", "HUDSON RIVER"};
// Melbourne uses the same list, each entry for the part of town whose bustle and traffic are most like it.
static const char *MEL_DS_NAME[] = {"FEDERATION SQUARE", "BOURKE STREET", "CHINATOWN",      "COLLINS STREET", "FLINDERS STREET", "SOUTHBANK",
                                    "ARTS PRECINCT",     "SOUTHGATE",     "DOMAIN GARDENS", "MELBOURNE",      "PRINCES BRIDGE",  "YARRA RIVER"};
static inline const char *districtName(int d) { return melbourne() ? MEL_DS_NAME[d] : DS_NAME[d]; }
static int melDistrictAt(vec3 p) {
  const MelLand &l = melLand();
  if (p.z < -290) return DS_GARMENT;
  if (p.z < -116) return DS_THEATER;
  if (p.z < 117) return DS_MIDTOWN;
  if (p.z < 254) return DS_EAST;
  const float d = l.deck(p.x, p.z);
  if (d > -100 && p.y > d - 1 && p.z < 520) return DS_BRIDGE;
  if (p.y < 0 && l.water(p.x, p.z) > -100) return DS_RIVER;
  if (p.x > 14 && p.z < 420) return DS_HELLS;
  if (p.x < -14 && p.z < 420) return DS_PIERS;
  if (p.x > 24) return DS_PARK;
  if (p.x > -150) return DS_UPPER;
  return p.x > -480 && p.z < 575 ? DS_PIERS : DS_TURTLE;
}
typedef std::vector<vec2> Poly;  // convex, counter-clockwise seen from above with x right and z down the page (interior on the left of each edge in x,-z)
struct Block {
  int id, i, n;
  float x0, x1, z0, z1;
  std::vector<Poly> pad;
  int special;
};  // x0..z1: kerb rectangle. pad: its kerb outline, split in two where Broadway passes

static float polyArea(const Poly &p) {
  float a = 0;
  for (size_t k = 0; k < p.size(); k++) {
    vec2 q = p[k], r = p[(k + 1) % p.size()];
    a += q.x * r.y - r.x * q.y;
  }
  return a * .5f;
}
static Poly clipPoly(const Poly &p, vec2 o, vec2 n) {  // keeps the side where dot(q - o, n) >= 0
  Poly r;
  for (size_t k = 0; k < p.size(); k++) {
    vec2 a = p[k], b = p[(k + 1) % p.size()];
    float da = dot(a - o, n), db = dot(b - o, n);
    if (da >= 0) r.push_back(a);
    if (da * db < 0) r.push_back(a + (b - a) * (da / (da - db)));
  }
  return r;
}
// Moves every edge inwards by its own distance d(edge outward normal).
static Poly insetPoly(const Poly &p, const std::function<float(vec2)> &d) {
  float s = polyArea(p) > 0 ? 1.f : -1.f;
  Poly r = p;
  for (size_t k = 0; k < p.size(); k++) {
    vec2 a = p[k], e = norm(p[(k + 1) % p.size()] - a), in{-e.y * s, e.x * s};
    r = clipPoly(r, a + in * d(in * -1.f), in);
    if (r.size() < 3) return {};
  }
  return r;
}
static int specialAt(int i, int n) {
  if (i == A10 && (n == 46 || n == 47)) return BK_SKATE;
  if ((i == A8 || i == A7) && n >= 42 && n <= 46) return BK_TIMES;
  if (i == A6 && n == 33) return BK_EMPIRE;
  if (i == A7 && n == 34) return BK_HERALD;
  if (i == A8 && n == 33) return BK_GARDEN;
  if (i == A9 && n == 33) return BK_POST;
  if (i == A6 && (n == 40 || n == 41)) return BK_BRYANT;
  if (i == A6 && n >= 48 && n <= 50) return BK_ROCK;
  if (i == A6 && n == 53) return BK_MOMA;
  if (i == A5 && n == 50) return BK_PATRICK;
  if (i == APARK && (n == 42 || n == 43)) return BK_CENTRAL;
  if ((i == AMAD || i == APARK) && n == 45) return BK_HELMSLEY;
  if (i == ALEX && n == 42) return BK_CHRYSLER;
  if (i == ALEX && n == 53) return BK_CITICORP;
  if (i == A6 && n == 58) return BK_PLAZA;
  if (i == A7 && n == 56) return BK_CARNEGIE;
  if (i == A9 && (n == 40 || n == 41)) return BK_PORTAUTH;
  if (i == A12 && n >= 34 && n <= 37) return BK_JAVITS;
  if (i == APARK && (n == 52 || n == 53)) return BK_LEVER;
  if (i == A8 && n == 58) return BK_CIRCLE;
  if (i >= A8 && i <= A6 && n >= 59) return BK_PARK;
  return BK_CITY;
}
static int districtAt(vec3 p) {
  if (melbourne()) return melDistrictAt(p);
  if (p.x < NJ_SHORE || onFill(p.x, p.z)) return DS_JERSEY;
  if (fabsf(p.z - BR_Z) < 16 && p.x < BR_X0 && p.y > 4) return DS_BRIDGE;
  if (p.x < SHORE_W || p.x > SHORE_E) return p.x < SHORE_W && p.y > -1 ? DS_PIERS : DS_RIVER;
  if (inPark(p.x, p.z)) return DS_PARK;
  if (p.x < avX(A12) + 14) return DS_PIERS;
  float n = 47 - p.z / ST_P;
  if (n > 59) return DS_UPPER;
  if (p.x < avX(A8)) return n < 41 ? DS_GARMENT : DS_HELLS;
  if (p.x < avX(A6)) return n < 40 ? DS_GARMENT : DS_THEATER;
  if (p.x < avX(APARK)) return DS_MIDTOWN;
  return p.x > avX(A3) && n < 51 && n > 40 ? DS_TURTLE : DS_EAST;
}

// ---- roads, lanes and signals ----------------------------------------------
enum RoadKind { RK_AVENUE, RK_STREET, RK_BROADWAY, RK_BRIDGE, RK_JERSEY };
struct Road {
  const char *name;
  RoadKind kind;
  std::vector<vec3> p;
  float hw;
  std::vector<float> fwd, back;
  float spd;
  int n0, n1;
};  // one stretch between two junctions. fwd/back: lane offsets from the centre line, measured to the right of each lane's own heading, inner lane first
struct Lane {
  std::vector<vec3> p;
  std::vector<float> d;
  float len = 0, spd = 12;
  int road = -1, idx = 0, n0 = -1, n1 = -1, phase = 0, left = -1, right = -1, turn = 0;
  bool link = false;
  std::vector<int> next;
};  // link: a path across a junction. turn: -1 left, 0 straight, 1 right, 2 U
struct Junction {
  vec3 p;
  float rx = 8, rz = 6, off = 0;
  bool signal = false;
  std::vector<int> in, out;
};
enum Signal { SG_GREEN, SG_YELLOW, SG_RED };
// What a level has closed to traffic. Traffic::closeLanes makes a new one after a change and never touches it again, because the way on the radar is looked for
// on another thread.
struct Closures {
  enum { BARRED = 1, DEAD = 2 };  // something stands across it; there is no open way on at its end
  struct Bar {
    int lane;
    float s0, s1;
  };
  struct Wall {
    int road;
    float s;  // along the points of the road
  };
  std::vector<uint8_t> lane;
  std::vector<Bar> bar;
  std::vector<Wall> wall;  // where a road is barred in all its lanes, for those who do not care which side they drive on
  bool ahead(int id, float s) const {  // does whoever is at s of this lane come to a stop on it?
    if (lane[(size_t)id] & DEAD) return true;
    for (const Bar &b : bar)
      if (b.lane == id && b.s1 > s) return true;
    return false;
  }
  bool between(int road, float a, float b) const {
    for (const Wall &w : wall)
      if (w.road == road && w.s > std::min(a, b) && w.s < std::max(a, b)) return true;
    return false;
  }
};

struct RoadMap {
  std::vector<Junction> node;
  std::vector<Road> road;
  std::vector<Lane> lane;
  std::vector<Block> block;
  int grid[AV_N][ST_HI + 1], join = -1;  // join: where the ramps meet the bridge
  std::shared_ptr<const Closures> shut;  // nothing without a level. Other threads than the one that plays ask for it with closures()
  std::shared_ptr<const Closures> closures() const { return std::atomic_load(&shut); }
  std::vector<std::vector<int>> bin;
  static constexpr float BIN = 48;
  static const int BX = 82, BZ = 54;  // lanes hashed by where they pass

  static void seal(Lane &l) {
    l.d.assign(l.p.size(), 0);
    for (size_t k = 1; k < l.p.size(); k++) l.d[k] = l.d[k - 1] + len(l.p[k] - l.p[k - 1]);
    l.len = l.d.back();
  }
  vec3 at(int id, float s, vec3 *dir = nullptr) const {
    const Lane &l = lane[id];
    s = clampf(s, 0, l.len);
    size_t k = 1;
    while (k + 1 < l.p.size() && l.d[k] < s) k++;
    vec3 e = l.p[k] - l.p[k - 1];
    float L = l.d[k] - l.d[k - 1];
    if (dir) *dir = norm(e);
    return l.p[k - 1] + e * (L > 1e-4f ? (s - l.d[k - 1]) / L : 0);
  }
  static int binOf(float x, float z) {
    int a = (int)floorf((x - MAP_X0) / BIN), b = (int)floorf((z - MAP_Z0) / BIN);
    return a < 0 || b < 0 || a >= BX || b >= BZ ? -1 : b * BX + a;
  }
  // Nearest lane to a point; dir (optional) prefers lanes heading that way. Links are skipped unless asked for.
  int nearest(vec3 p, float *s = nullptr, vec3 dir = {0, 0, 0}, bool links = false, float maxD = 30) const {
    int best = -1;
    float bd = maxD, bs = 0;
    for (int dz = -1; dz <= 1; dz++)
      for (int dx = -1; dx <= 1; dx++) {
        int b = binOf(p.x + dx * BIN, p.z + dz * BIN);
        if (b < 0) continue;
        for (int id : bin[b]) {
          const Lane &l = lane[id];
          if (l.link && !links) continue;
          for (size_t k = 1; k < l.p.size(); k++) {
            vec3 e = l.p[k] - l.p[k - 1];
            float L2 = dot(e, e);
            if (L2 < 1e-6f) continue;
            float t = sat(dot(p - l.p[k - 1], e) / L2);
            float d = len(p - (l.p[k - 1] + e * t));
            if (dot(dir, dir) > 0 && dot(norm(e), dir) < .2f) d += 14;
            if (d < bd) {
              bd = d;
              best = id;
              bs = l.d[k - 1] + sqrtf(L2) * t;
            }
          }
        }
      }
    if (s) *s = bs;
    return best;
  }
  // Lanes passing within r of a point.
  void around(vec3 p, float r, std::vector<int> &out, bool links = false) const {
    static std::vector<uint32_t> seen;
    static uint32_t stamp = 0;
    seen.resize(lane.size(), 0);
    stamp++;
    out.clear();
    int a0 = (int)floorf((p.x - r - MAP_X0) / BIN), a1 = (int)floorf((p.x + r - MAP_X0) / BIN), b0 = (int)floorf((p.z - r - MAP_Z0) / BIN),
        b1 = (int)floorf((p.z + r - MAP_Z0) / BIN);
    for (int b = std::max(0, b0); b <= std::min(BZ - 1, b1); b++)
      for (int a = std::max(0, a0); a <= std::min(BX - 1, a1); a++)
        for (int id : bin[b * BX + a])
          if (seen[id] != stamp && (links || !lane[id].link)) {
            seen[id] = stamp;
            out.push_back(id);
          }
  }

  // ---- signals: a 44 s cycle, avenues first, set off along each avenue the way it runs, so a platoon can ride the greens ----
  static constexpr float CYCLE = 44, G_AV = 22, G_ST = 14, YEL = 3, ALLRED = 1;
  Signal light(int nd, int phase, float t) const {
    const Junction &j = node[nd];
    if (!j.signal) return SG_GREEN;
    float q = fmodf(t + j.off, CYCLE);
    if (q < 0) q += CYCLE;
    if (phase == 1) q -= G_AV + YEL + ALLRED;
    if (q < 0) return SG_RED;
    float g = phase ? G_ST : G_AV;
    return q < g ? SG_GREEN : q < g + YEL ? SG_YELLOW : SG_RED;
  }
  // May people cross in front of traffic of this phase, and will they make it? (the other phase has the green)
  bool walk(int nd, int phase, float t, float need = 7) const {
    return light(nd, phase, t) == SG_RED && light(nd, 1 - phase, t) == SG_GREEN && light(nd, 1 - phase, t + need) != SG_RED;
  }

  int addNode(vec3 p, float rx, float rz, bool sig) {
    Junction j;
    j.p = p;
    j.rx = rx;
    j.rz = rz;
    j.signal = sig;
    j.off = p.z / 13.f + (fabsf(p.x) > 1200 ? 9 : 0);
    node.push_back(j);
    return (int)node.size() - 1;
  }
  // Lays a stretch of road between two junctions and its lanes, trimmed back to the stop lines.
  void addRoad(const char *name, RoadKind k, std::vector<vec3> p, float hw, std::vector<float> fwd, std::vector<float> back, float spd, int a, int b) {
    Road r{name, k, std::move(p), hw, std::move(fwd), std::move(back), spd, a, b};
    int id = (int)road.size();
    road.push_back(r);
    const Road &q = road.back();
    auto trim = [&](std::vector<vec3> v, int na, int nb) {
      auto cut = [&](std::vector<vec3> &w, int nd) {
        const Junction &j = node[nd];
        while (w.size() > 2 && fabsf(w[1].x - j.p.x) < j.rx + 4 && fabsf(w[1].z - j.p.z) < j.rz + 4) w.erase(w.begin());
        vec3 d = w[1] - w[0];
        float L = len(d);
        d = d / L;
        float t = std::min(fabsf(d.x) > .01f ? (j.rx + 4.2f) / fabsf(d.x) : 1e9f, fabsf(d.z) > .01f ? (j.rz + 4.2f) / fabsf(d.z) : 1e9f);
        w[0] += d * std::min(t, L * .45f);
      };
      cut(v, na);
      std::reverse(v.begin(), v.end());
      cut(v, nb);
      std::reverse(v.begin(), v.end());
      return v;
    };
    for (int s = 0; s < 2; s++) {
      const auto &of = s ? q.back : q.fwd;
      std::vector<vec3> c = q.p;
      int na = a, nb = b;
      if (s) {
        std::reverse(c.begin(), c.end());
        std::swap(na, nb);
      }
      int first = (int)lane.size();
      for (size_t k2 = 0; k2 < of.size(); k2++) {
        Lane l;
        l.road = id;
        l.idx = (int)k2;
        l.n0 = na;
        l.n1 = nb;
        l.spd = spd;
        std::vector<vec3> v = c;
        for (size_t m = 0; m < c.size(); m++) {
          vec3 d = norm(flat(c[std::min(m + 1, c.size() - 1)] - c[m ? m - 1 : 0]));
          v[m] = c[m] + vec3{-d.z, 0, d.x} * of[k2];
        }
        std::vector<vec3> t = trim(v, na, nb);
        std::vector<vec3> fine;
        for (size_t m = 0; m + 1 < t.size(); m++) {
          vec3 e = t[m + 1] - t[m];
          int n = std::max(1, (int)(len(e) / 24));
          for (int z = 0; z < n; z++) fine.push_back(t[m] + e * ((float)z / n));
        }
        fine.push_back(t.back());
        l.p = fine;
        vec3 d = norm(flat(t.back() - t[t.size() - 2]));
        l.phase = fabsf(d.z) >= fabsf(d.x) ? 0 : 1;
        seal(l);
        if (k2) {  // lanes are counted from the middle of the road: to the right in New York, to the left in Melbourne
          (melbourne() ? l.right : l.left) = first + (int)k2 - 1;
          (melbourne() ? lane[first + k2 - 1].left : lane[first + k2 - 1].right) = first + (int)k2;
        }
        node[na].out.push_back((int)lane.size());
        node[nb].in.push_back((int)lane.size());
        lane.push_back(l);
      }
    }
  }
  // Fastest way by car from a to b as points along the lanes, ends included. A few milliseconds: ask when the goal changes or every second or so, not every
  // tick. Empty when there is none. Through what a level has closed it goes only when there is no other way.
  std::vector<vec3> route(vec3 a, vec3 b, vec3 heading = {0, 0, 0}) const {
    float sa = 0, sb = 0;
    int la = nearest(a, &sa, heading, true, 60), lb = nearest(b, &sb, {0, 0, 0}, false, 60);
    std::vector<vec3> out;
    if (la < 0) la = nearest(a, &sa, {0, 0, 0}, true, 90);
    if (la < 0 || lb < 0) return out;
    const auto no = closures();
    if (no && no->ahead(la, sa)) {  // he has to turn round, if there is a lane for it
      const vec3 e = lane[la].p.back() - lane[la].p[0];
      float s = 0;
      if (const int o = nearest(a, &s, -norm(flat(e)), false, 14); o >= 0 && !no->ahead(o, s)) la = o, sa = s;
    }
    std::vector<float> best(lane.size(), 1e9f);
    std::vector<int> from(lane.size(), -1);
    typedef std::pair<float, int> Q;
    std::vector<Q> h;
    auto push = [&](float c, int id) {
      h.push_back({-c, id});
      std::push_heap(h.begin(), h.end());
    };
    auto cost = [&](int id) {
      const Lane &l = lane[id];
      return l.len / std::max(4.f, l.spd) + (l.link ? 1.f + (l.turn == 2 ? 9 : l.turn != 0) : 0);
    };
    bool direct = la == lb && sb >= sa;
    if (!direct) {
      best[la] = 0;
      push(0, la);
      while (!h.empty()) {
        std::pop_heap(h.begin(), h.end());
        float c = h.back().first;
        int id = h.back().second;
        h.pop_back();
        if (-c > best[id]) continue;
        if (id == lb && id != la) break;
        auto relax = [&](int n, float w) {
          if (n < 0) return;
          float d = -c + w;
          if (no && no->lane[n] && n != lb) d += 300;
          if (d < best[n] || (n == lb && n == la && from[n] < 0 && d > 0)) {
            best[n] = n == la ? best[n] : d;
            from[n] = id;
            if (n != la) push(d, n);
          }
        };
        for (int n : lane[id].next) relax(n, cost(id));
        if (!lane[id].link) {
          relax(lane[id].left, 1.5f);
          relax(lane[id].right, 1.5f);
        }
      }
      if (from[lb] < 0) return out;
    }
    std::vector<int> ids{lb};
    if (!direct)
      for (int id = from[lb]; id >= 0 && ids.size() < 4000; id = from[id]) {
        ids.push_back(id);
        if (id == la) break;
      }
    std::reverse(ids.begin(), ids.end());
    out.push_back(a);
    for (size_t k = 0; k < ids.size(); k++) {
      const Lane &l = lane[ids[k]];
      bool side = k + 1 < ids.size() && (ids[k + 1] == l.left || ids[k + 1] == l.right);
      float s0 = k ? 0 : sa, s1 = ids[k] == lb && k + 1 == ids.size() ? sb : l.len;
      if (side) s1 = std::max(s0, l.len * .4f);
      for (size_t j = 0; j < l.p.size(); j++)
        if (l.d[j] >= s0 && l.d[j] <= s1) out.push_back(l.p[j]);
    }
    out.push_back(b);
    return out;
  }
  void link(int a, int b, int nd, int turn) {
    Lane l;
    l.link = true;
    l.turn = turn;
    l.n0 = l.n1 = nd;
    l.road = lane[b].road;
    l.phase = lane[a].phase;
    l.idx = lane[b].idx;
    l.spd = turn == 0 ? lane[a].spd : turn == 2 ? 4.f : 6.5f;
    vec3 p0 = lane[a].p.back(), p1 = lane[b].p[0], d0 = norm(p0 - lane[a].p[lane[a].p.size() - 2]), d1 = norm(lane[b].p[1] - p1);
    float L = len(p1 - p0), k = turn == 0 ? L * .33f : L * .52f;
    if (turn == 2) {  // the end of a road: swing out to the right, then round in a circle a real car can follow
      vec3 n{-d0.z, 0, d0.x}, mid = (p0 + p1) * .5f;
      if (melbourne()) n = n * -1.f;  // or to the left, where they drive on that side
      float R = std::max(4.9f, L * .5f), F = std::max(6.f, dot(node[nd].p - mid, d0) - 2);
      vec3 c = mid + d0 * F, A = c + n * R, B = c - n * R;
      auto curve = [&](vec3 a, vec3 e, vec3 da, vec3 de, int m, int first) {
        float h = len(e - a) * .4f;
        for (int i = first; i <= m; i++) {
          float t = (float)i / m, u = 1 - t;
          l.p.push_back(a * (u * u * u) + (a + da * h) * (3 * u * u * t) + (e - de * h) * (3 * u * t * t) + e * (t * t * t));
        }
      };
      curve(p0, A, d0, d0, 6, 0);
      for (int i = 1; i < 10; i++) {
        float a = PI * i / 10;
        l.p.push_back(c + n * (cosf(a) * R) + d0 * (sinf(a) * R));
      }
      curve(B, p1, d0 * -1.f, d1, 6, 0);
      seal(l);
      l.next = {b};
      lane[a].next.push_back((int)lane.size());
      lane.push_back(l);
      return;
    }
    const vec3 rc{264, 0, -912};
    if (!melbourne() && len(node[nd].p - rc) < 1) {  // the rotary: everybody goes counter-clockwise round the column
      auto ang = [&](vec3 p) { return atan2f(p.z - rc.z, p.x - rc.x); };
      float a0 = ang(p0), sw = a0 - ang(p1), ring = l.idx == 0 ? 6.3f : 8.9f;  // between the column and the crossings, off both
      while (sw <= 0) sw += TAU;
      l.spd = 6.5f;
      const float in = std::min(.6f, sw * .3f), a1 = a0 - in, a2 = a0 - sw + in;
      auto at = [&](float a) { return rc + vec3{cosf(a), 0, sinf(a)} * ring; };
      auto way = [](float a) { return vec3{sinf(a), 0, -cosf(a)}; };
      auto bend = [&](vec3 p, vec3 q, vec3 dp, vec3 dq) {
        const float h = len(q - p) * .38f;
        for (int i = 0; i < 6; i++) {
          const float t = i / 6.f, u = 1 - t;
          l.p.push_back(p * (u * u * u) + (p + dp * h) * (3 * u * u * t) + (q - dq * h) * (3 * u * t * t) + q * (t * t * t));
        }
      };  // curve in, round, curve out
      bend(p0, at(a1), d0, way(a1));
      for (int i = 0, m = std::max(1, (int)((a1 - a2) / .25f)); i < m; i++) l.p.push_back(at(a1 + (a2 - a1) * i / m));
      bend(at(a2), p1, way(a2), d1);
      l.p.push_back(p1);
      seal(l);
      l.next = {b};
      lane[a].next.push_back((int)lane.size());
      lane.push_back(l);
      return;
    }
    int n = turn == 0 ? 3 : 9;
    for (int i = 0; i <= n; i++) {
      float t = (float)i / n, u = 1 - t;
      l.p.push_back(p0 * (u * u * u) + (p0 + d0 * k) * (3 * u * u * t) + (p1 - d1 * k) * (3 * u * t * t) + p1 * (t * t * t));
      if (nd == join && fabsf(l.p.back().z - BR_Z) < BR_HW + 4) l.p.back().y = bridgeY(l.p.back().x);
    }
    seal(l);
    l.next = {b};
    lane[a].next.push_back((int)lane.size());
    lane.push_back(l);
  }
  void connect() {  // allowed movements across every junction
    for (int nd = 0; nd < (int)node.size(); nd++)
      for (int a : std::vector<int>(node[nd].in)) {
        struct C {
          int b, turn;
        };
        std::vector<C> c;
        vec3 da;
        at(a, lane[a].len, &da);
        int na = (int)(lane[a].right < 0), nl = (int)(lane[a].left < 0);
        for (int b : node[nd].out) {
          vec3 db;
          at(b, 0, &db);
          float ang = atan2f(da.x * db.z - da.z * db.x, dot(flat(da), flat(db)));
          if (road[lane[b].road].n0 == road[lane[a].road].n0 && lane[b].road == lane[a].road) {
            c.push_back({b, 2});
            continue;
          }
          int t = fabsf(ang) < .62f ? 0 : ang > 0 ? 1 : -1;
          if (fabsf(ang) > 2.8f) t = 2;
          if (nd == join && ((t != 0 && t != 1) || road[lane[a].road].hw + road[lane[b].road].hw < BR_HW)) continue;
          c.push_back({b, t});
        }
        for (int pass = 0; pass < 3 && lane[a].next.empty(); pass++)
          for (auto &q : c) {
            const Lane &lb = lane[q.b];
            bool ok = q.turn == 0    ? (lb.idx == lane[a].idx || (lane[a].idx > lb.idx && (melbourne() ? lb.left : lb.right) < 0))
                      : q.turn == 1  ? na && lb.right < 0
                      : q.turn == -1 ? nl && lb.left < 0
                                     : false;
            vec3 pa = lane[a].p.back();
            const RoadKind ka = road[lane[a].road].kind, kb = road[lb.road].kind;
            if (q.turn == 0 && ka != kb && (ka == RK_BROADWAY || kb == RK_BROADWAY)) {
              vec3 dv = da;
              if (kb != RK_BROADWAY) at(q.b, 0, &dv);
              const bool rt = dot(lb.p[0] - pa, vec3{-dv.z, 0, dv.x}) > 0;
              ok = kb == RK_BROADWAY ? (rt ? na : nl) : (rt ? lb.left : lb.right) < 0;
            }
            ok &= dot(lb.p[0] - pa, da) > 1.5f;  // from Broadway to the avenue beside it, or back, by the lanes next to each other, so that nobody cuts across
            const int kerb = melbourne() ? lb.left : lb.right, middle = melbourne() ? lb.right : lb.left;
            if (pass == 1) ok = q.turn != 2 && (q.turn == 1 ? lb.right < 0 : q.turn == -1 ? lb.left < 0 : kerb < 0);
            if (pass == 2) ok = q.turn == 2 && middle < 0;
            if (ok) link(a, q.b, nd, q.turn);
          }
      }
  }
  // Every lane into the squares it passes through.
  void sortLanes() {
    bin.assign(BX * BZ, {});
    for (int id = 0; id < (int)lane.size(); id++) {
      int last = -1;
      const Lane &l = lane[id];
      for (float s = 0; s <= l.len + 6; s += 6) {
        vec3 p = at(id, s);
        int b = binOf(p.x, p.z);
        if (b >= 0 && b != last && std::find(bin[b].begin(), bin[b].end(), id) == bin[b].end()) bin[b].push_back(id);
        last = b;
      }
    }
  }
  // Melbourne: the roads traced over the model. Everybody keeps left, so the lanes lie on the negative side of their heading, and the tram tracks in the
  // middle of the wide streets stay clear.
  void buildMelbourne() {
    const auto &rd = melRoads();
    const int n = (int)(sizeof MEL_NODE / sizeof *MEL_NODE);
    std::vector<float> rx(n, 0), rz(n, 0);
    std::vector<int> ways(n, 0);
    for (auto &r : rd)
      for (int e = 0; e < 2; e++) {
        const int nd = e ? r.b : r.a;
        const vec3 d = norm(e ? r.p[r.p.size() - 2] - r.p.back() : r.p[1] - r.p[0]);
        const float ax = fabsf(d.x), az = fabsf(d.z);
        ways[nd]++;
        rx[nd] = std::max(rx[nd], r.hw * std::min(1.f, az * 1.3f));
        rz[nd] = std::max(rz[nd], r.hw * std::min(1.f, ax * 1.3f));
      }
    for (int i = 0; i < n; i++) {
      const MelNode &q = MEL_NODE[i];
      addNode({q.x, q.y, q.z}, std::max(rx[i], 3.f), std::max(rz[i], 3.f), ways[i] > 2 && (i < 21 || rx[i] > 11));
    }
    for (auto &r : rd) {
      std::vector<float> o = r.kind == 2 ? std::vector<float>{0.f}
                             : r.hw > 11 ? std::vector<float>{-4.9f, -8.4f}
                             : r.tram    ? std::vector<float>{-5.4f}
                             : r.hw > 7  ? std::vector<float>{-2.0f, -5.4f}
                                         : std::vector<float>{r.hw > 5.5f ? -2.1f : -1.9f};
      const float v = r.hw < 3.5f ? 7.f : r.hw > 11 ? 14.f : r.hw < 5.5f ? 9.f : 11.f;
      addRoad(r.name, r.tram ? RK_AVENUE : RK_STREET, r.p, r.hw, o, r.kind == 2 ? std::vector<float>() : o, v, r.a, r.b);
    }
    connect();
    sortLanes();
  }
  void build() {
    for (auto &g : grid)
      for (int &v : g) v = -1;
    if (melbourne()) {
      buildMelbourne();
      return;
    }
    for (int i = 0; i < AV_N; i++)
      for (int n = ST_LO; n <= ST_HI; n++) {
        if (n == ST_HI && i > A8 && i < A5) continue;
        grid[i][n] = addNode({avX(i), 0, stZ(n)}, avHW(i), stHW(n), !(n == 57 && i < A10));
        if (avDir(i) < 0) node[grid[i][n]].off = -stZ(n) / 13.f;
      }
    std::vector<int> bw(ST_HI + 1, -1);
    for (int n = 34; n <= 59; n++) {
      float x = bwayX(stZ(n));
      int near = -1;
      for (int i = 0; i < AV_N; i++)
        if (fabsf(x - avX(i)) < 27) near = i;
      bw[n] = near >= 0 ? grid[near][n] : addNode({x, 0, stZ(n)}, BWAY_HW + 1, stHW(n), true);
      if (near < 0) node[bw[n]].off = -stZ(n) / 13.f;
    }
    const std::vector<float> one3 = {-3.5f, 0, 3.5f}, two2 = {-1.8f, 1.8f};
    for (int i = 0; i < AV_N; i++)
      for (int n = ST_LO; n < ST_HI; n++) {
        int s = grid[i][n], u = grid[i][n + 1];
        if (s < 0 || u < 0) continue;
        vec3 a = node[s].p, b = node[u].p;
        int d = avDir(i);
        float v = i == A12 ? 19.f : 13.5f;
        if (d == 0) {
          std::vector<float> o = i == A12 ? std::vector<float>{3.1f, 6.6f, 10.1f} : std::vector<float>{3.3f, 6.7f};
          addRoad(AV_NAME[i], RK_AVENUE, {a, b}, avHW(i), o, o, v, s, u);
        } else if (d > 0)
          addRoad(AV_NAME[i], RK_AVENUE, {a, b}, avHW(i), one3, {}, v, s, u);
        else
          addRoad(AV_NAME[i], RK_AVENUE, {b, a}, avHW(i), one3, {}, v, u, s);
      }
    static char names[ST_HI + 1][16];
    for (int n = ST_LO; n <= ST_HI; n++) {
      snprintf(names[n], 16, "%d ST", n);
      std::vector<std::pair<float, int>> k;
      for (int i = 0; i < AV_N; i++)
        if (grid[i][n] >= 0) k.push_back({avX(i), grid[i][n]});
      if (n <= 59 && n >= 34 && bw[n] >= 0) {
        bool own = true;
        for (auto &q : k) own &= q.second != bw[n];
        if (own) k.push_back({node[bw[n]].p.x, bw[n]});
      }
      std::sort(k.begin(), k.end());
      for (size_t q = 0; q + 1 < k.size(); q++) {
        float x0 = k[q].first, x1 = k[q + 1].first;
        if ((n == 47 && x0 == avX(A10)) || (n == 41 && x0 == avX(A6))) continue;
        if (n == 57 && x1 <= avX(A10) + 1) continue;
        if (x1 - x0 > AV_P + 1) continue;
        vec3 a = node[k[q].second].p, b = node[k[q + 1].second].p;
        int d = stDir(n);
        float hw = stHW(n), v = hw > 7 ? 13.f : 10.f;
        if (d == 0) {
          std::vector<float> o = hw > 7 ? std::vector<float>{1.9f, 5.2f} : std::vector<float>{1.8f};
          addRoad(names[n], RK_STREET, {a, b}, hw, o, o, v, k[q].second, k[q + 1].second);
        } else if (d > 0)
          addRoad(names[n], RK_STREET, {a, b}, hw, two2, {}, v, k[q].second, k[q + 1].second);
        else
          addRoad(names[n], RK_STREET, {b, a}, hw, two2, {}, v, k[q + 1].second, k[q].second);
      }
    }
    for (int n = 59; n > 34; n--) {
      int a = bw[n], b = bw[n - 1];
      if (a < 0 || b < 0 || a == b) continue;
      vec3 pa = node[a].p, pb = node[b].p;
      auto snap = [&](int nd, float z) {
        return vec3{bwayX(z), 0, z};
        (void)nd;
      };
      addRoad("BROADWAY", RK_BROADWAY, {snap(a, pa.z), snap(b, pb.z)}, BWAY_HW, {-1.9f, 1.9f}, {}, 11.f, a, b);
    }
    // the crossing and New Jersey
    int nj[3][10];
    for (int i = 0; i < 3; i++)
      for (int k = 0; k < 10; k++)
        nj[i][k] = addNode({NJ_AV[i], NJ_Y, NJ_ST[k]}, NJ_HW + 1, i < 2 && k == 2 ? BR_HW + 1 : NJ_HW + 1,
                           (i == 0 && (k == 2 || k == 8)) || (i == 1 && k == 2) || (i == 2 && (k == 2 || k == 5)));
    const std::vector<float> three = {2.1f, 5.2f, 8.3f}, one = {1.9f};
    join = addNode({BR_JOIN.x, bridgeY(BR_JOIN.x), BR_Z}, 13, BR_HW, false);
    std::vector<vec3> dk, dw;
    for (float x = avX(A10); x > BR_JOIN.x + 1; x -= 20) dk.push_back({x, bridgeY(x), BR_Z});
    dk.push_back(node[join].p);
    for (float x = BR_JOIN.x; x > NJ_AV[0]; x -= 20) dw.push_back({x, bridgeY(x), BR_Z});
    dw.push_back({NJ_AV[0], NJ_Y, BR_Z});
    addRoad("HUDSON BRIDGE", RK_BRIDGE, dk, BR_HW, three, three, 24.f, grid[A10][57], join);
    addRoad("HUDSON BRIDGE", RK_BRIDGE, dw, BR_HW, three, three, 24.f, join, nj[0][2]);
    int fork = addNode(RAMP_FORK, 9, 9, false);
    addRoad("WEST SIDE RAMP", RK_BRIDGE, rampUp(), RAMP_HW, one, one, 13.f, grid[A12][52], fork);
    addRoad("WEST SIDE RAMP", RK_BRIDGE, rampOff(), SPUR_HW, {0}, {}, 12.f, join, fork);
    addRoad("BRIDGE RAMP", RK_BRIDGE, rampOn(), SPUR_HW, {0}, {}, 12.f, fork, join);
    for (int i = 0; i < 3; i++)
      for (int k = 0; k + 1 < 10; k++)
        addRoad(NJ_AV_NAME[i], RK_JERSEY, {node[nj[i][k]].p, node[nj[i][k + 1]].p}, NJ_HW, one, one, 13.f, nj[i][k], nj[i][k + 1]);
    static const char *NS[10] = {"PLEASANT AV", "HIGHWOOD AV", "BRIDGE PLAZA", "HIGHPOINT AV", "DUER PL",
                                 "LIBERTY PL",  "OAK ST",      "MAPLE ST",     "PERSHING RD",  "EDGEWATER ST"};
    for (int k = 0; k < 10; k++)
      for (int i = 0; i < 2; i++) {
        bool toll = k == 2 && i == 0;
        std::vector<float> o = toll ? std::vector<float>{8.8f, 14.2f} : one;
        addRoad(NS[k], RK_JERSEY, {node[nj[i][k]].p, node[nj[i + 1][k]].p}, toll ? TOLL_HW : NJ_HW, o, o, 12.f, nj[i][k], nj[i + 1][k]);
      }
    int r0 = addNode({RIVER_RD, NJ_LOW, -1000}, 7, 7, false), r1 = addNode({RIVER_RD, NJ_LOW, -40}, 7, 7, false),
        r2 = addNode({RIVER_RD, NJ_LOW, 560}, 7, 7, false), r3 = addNode({YARD_X - 22, NJ_LOW, 560}, 7, 7, false);
    addRoad("RIVER RD", RK_JERSEY, {node[r0].p, node[r1].p}, NJ_HW, one, one, 14.f, r0, r1);
    addRoad("RIVER RD", RK_JERSEY, {node[r1].p, node[r2].p}, NJ_HW, one, one, 14.f, r1, r2);
    addRoad("TERMINAL RD", RK_JERSEY, {node[r2].p, node[r3].p}, NJ_HW, one, one, 9.f, r2, r3);
    addRoad("PERSHING RD", RK_JERSEY, cliffRoad(), NJ_HW, one, one, 11.f, nj[0][8], r1);
    // the drive along the East River, joined to the city at 59th, 42nd and 34th Streets
    {
      static const int st[3] = {59, 42, 34};
      int e[3], top = addNode({EDR_X, 0, -984}, 7, 7, false), end = addNode({EDR_X, 0, 1060}, 7, 7, false);
      const std::vector<float> two = {2.0f, 5.4f};
      for (int k = 0; k < 3; k++) {
        e[k] = addNode({EDR_X, 0, stZ(st[k])}, EDR_HW, stHW(st[k]), true);
        addRoad(names[st[k]], RK_STREET, {node[grid[A1][st[k]]].p, node[e[k]].p}, stHW(st[k]), one, one, 9.f, grid[A1][st[k]], e[k]);
      }
      int seq[5] = {top, e[0], e[1], e[2], end};
      for (int k = 0; k < 4; k++) addRoad("EAST RIVER DR", RK_STREET, {node[seq[k]].p, node[seq[k + 1]].p}, EDR_HW, two, two, 17.f, seq[k], seq[k + 1]);
    }
    connect();
    sortLanes();
    for (int n = ST_LO; n < ST_HI; n++)
      for (int i = 0; i + 1 < AV_N; i++) {
        Block b;
        b.id = (int)block.size();
        b.i = i;
        b.n = n;
        b.x0 = avX(i) + avHW(i);
        b.x1 = avX(i + 1) - avHW(i + 1);
        b.z0 = stZ(n + 1) + stHW(n + 1);
        b.z1 = stZ(n) - stHW(n);
        b.special = specialAt(i, n);
        if (b.special == BK_BRYANT) {
          b.z0 = stZ(42) + stHW(42);
          b.z1 = stZ(40) - stHW(40);
        }
        Poly r = {{b.x0, b.z0}, {b.x1, b.z0}, {b.x1, b.z1}, {b.x0, b.z1}};
        vec2 nn{-BWAY_D.y, BWAY_D.x};  // nn points west of Broadway
        float xa = bwayX(b.z0), xb = bwayX(b.z1);
        if (n >= 34 && n <= 58 && std::max(xa, xb) + BWAY_HW > b.x0 && std::min(xa, xb) - BWAY_HW < b.x1) {
          for (float s : {1.f, -1.f}) {
            Poly q = clipPoly(r, vec2{xa, b.z0} + nn * (s * BWAY_HW), nn * s);
            if (q.size() >= 3 && fabsf(polyArea(q)) > 30) b.pad.push_back(q);
          }
        } else
          b.pad.push_back(r);
        block.push_back(b);
      }
  }
  const Block *blockAt(float x, float z) const {
    if (melbourne()) return nullptr;
    int i = (int)floorf((x - AV_X0) / AV_P), n = (int)floorf(47 - z / ST_P);
    if (i < 0 || i >= AV_N - 1 || n < ST_LO || n >= ST_HI) return nullptr;
    return &block[(n - ST_LO) * (AV_N - 1) + i];
  }
  // Street name under a point, for the HUD.
  const char *nameAt(vec3 p) const {
    int l = nearest(p, nullptr, {0, 0, 0}, false, 26);
    return l < 0 ? "" : road[lane[l].road].name;
  }
};
static RoadMap gMap;
