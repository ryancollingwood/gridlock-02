// ---- the soft body: LX x LY x LZ nodes spread over the body box; d is how far each has moved, in the body frame ----
struct Dent {
  vec3 d[LN];
};  // stored in a ring so that replays show the exact shape at any moment
struct DentPool {
  static const int N = 6000;
  std::vector<Dent> d;
  int at = 0;
  long puts = 0;
  void init() { d.resize(N); }
  int put(const vec3 *s) {
    int i = at;
    at = (at + 1) % N;
    puts++;
    memcpy(d[i].d, s, sizeof(Dent));
    return i;
  }
};
static DentPool gDents;
static vec3 latticeRest(const VehSpec &s, int i, int j, int k) {
  return {lerp(-s.half.x, s.half.x, (float)i / (LX - 1)), s.cy + lerp(-s.half.y, s.half.y, (float)j / (LY - 1)),
          lerp(-s.half.z, s.half.z, (float)k / (LZ - 1))};
}
static vec3 latticeAt(const VehSpec &s, const vec3 *d, vec3 p) {  // displacement at a point of the undeformed body; the vertex shader does the same
  float x = clampf((p.x / s.half.x * .5f + .5f) * (LX - 1), 0, LX - 1.001f), y = clampf(((p.y - s.cy) / s.half.y * .5f + .5f) * (LY - 1), 0, LY - 1.001f),
        z = clampf((p.z / s.half.z * .5f + .5f) * (LZ - 1), 0, LZ - 1.001f);
  int i = (int)x, j = (int)y, k = (int)z;
  x -= i;
  y -= j;
  z -= k;
  vec3 o{0, 0, 0};
  for (int c = 0; c < 8; c++) {
    int a = c & 1, b = c >> 1 & 1, e = c >> 2;
    o += d[((i + a) * LY + j + b) * LZ + k + e] * ((a ? x : 1 - x) * (b ? y : 1 - y) * (e ? z : 1 - z));
  }
  return o;
}

// Where a wheel sits. susp is 0 with the wheel hanging, SUSP_REST standing still and 1 at the bump stop; d is the lattice (or null). Physics and drawing both
// use this, so a bent axle looks and steers alike.
static const float SUSP_REST = .42f;
static float suspTravel(int kind) {
  static const float t[VK_N] = {.25f, .23f, .20f, .13f, .20f, .29f, .27f, .20f, .27f, .29f, .30f, .13f, .13f, .11f, .06f};
  return t[kind];
}
static vec3 wheelHub(int kind, int w, float susp, const vec3 *d) {
  const VehSpec &s = VEH[kind];
  vec3 h{w < 2 ? s.axF : s.axR, s.wheelR, w & 1 ? s.track : -s.track};
  if (d) {
    vec3 b = latticeAt(s, d, h);
    h += vec3{b.x * .8f, b.y * .3f, b.z * .8f};
  }
  h.y += (susp - SUSP_REST) * suspTravel(kind);
  return h;
}
static void wheelBend(int kind, int w, const vec3 *d, float &toe,
                      float &camber) {  // toe turns the wheel about its upright (positive to the right), camber leans its top towards +z
  const VehSpec &s = VEH[kind];
  vec3 h{w < 2 ? s.axF : s.axR, s.wheelR, w & 1 ? s.track : -s.track};
  auto z = [&](float x, float y) { return latticeAt(s, d, {h.x + x, h.y + y, h.z}).z; };
  toe = clampf((z(.5f, 0) - z(-.5f, 0)) * .9f, -.32f, .32f);
  camber = clampf((z(0, .5f) - z(0, 0)) * 1.1f, -.42f, .42f);
}

