// ---- signals -----------------------------------------------------------------
// Lamps in the housings of CityPlan::signalHeads, as instances of a few small meshes. They depend on the time alone, so a replay shows them as they were.
struct SignalArt {
  enum { LAMP = 0, HAND = 3, MAN = 4 };
  GpuMesh m[5];
  std::vector<std::vector<CityPlan::SignalHead>> head;
  void init() {
    static const unsigned lit[] = {0x2ee68a, 0xffb81c, 0xff2a14};
    for (int i = 0; i < 3; i++) {
      Mesh o;
      MB b(&o);
      b.st = S(lit[i], M_GLOW, .5f, .62f);
      b.cyl({.021f, 0, 0}, {.034f, 0, 0}, .112f, .098f, 14);
      b.st = S(lerp(rgb(lit[i]), vec3{1, 1, 1}, .45f), M_GLOW, .5f, .8f);
      b.cyl({.034f, 0, 0}, {.037f, 0, 0}, .055f, .05f, 10);
      m[i].upload(o);
    }
    auto bar = [](MB &b, float z0, float y0, float z1, float y1, float w) {
      vec3 p{.0395f, y0, z0}, q{.0395f, y1, z1}, d = norm(q - p), n{0, -d.z * w, d.y * w};
      b.quad(p + n, p - n, q - n, q + n);
      b.quad(p - n, p + n, q + n, q - n);
    };
    {
      Mesh o;
      MB b(&o);
      b.st = S(0xff6a1c, M_GLOW, .5f, .62f);
      bar(b, 0, -.10f, 0, .012f, .042f);
      static const float f[4][2] = {{-.032f, .078f}, {-.011f, .10f}, {.011f, .096f}, {.032f, .07f}};
      for (auto &q : f) bar(b, q[0], .0f, q[0], q[1], .0082f);
      bar(b, .034f, -.045f, .073f, .018f, .0095f);
      m[HAND].upload(o);
    }
    {
      Mesh o;
      MB b(&o);
      b.st = S(0xf6f2e6, M_GLOW, .5f, .55f);
      b.cyl({.038f, .088f, .004f}, {.040f, .088f, .004f}, .017f, .017f, 9);
      bar(b, .002f, .066f, -.004f, -.008f, .019f);
      bar(b, -.004f, -.006f, .026f, -.055f, .0095f);
      bar(b, .026f, -.055f, .022f, -.105f, .0085f);
      bar(b, -.006f, -.006f, -.024f, -.06f, .0095f);
      bar(b, -.024f, -.06f, -.052f, -.098f, .0085f);
      bar(b, .006f, .056f, .040f, .018f, .0075f);
      bar(b, .040f, .018f, .060f, .026f, .0065f);
      bar(b, -.004f, .056f, -.034f, .026f, .0075f);
      bar(b, -.034f, .026f, -.040f, -.010f, .0065f);
      m[MAN].upload(o);
    }
    relay();
  }
  void relay() {
    head.assign(gMap.node.size(), {});
    for (size_t i = 0; i < head.size(); i++)
      if (gMap.node[i].signal) CityPlan::signalHeads((int)i, head[i]);
  }
};
static SignalArt signalArt;
static void drawSignals(MB &b, vec3 eye) {
  for (auto &o : gOtherCars)
    if (o.kind >= VK_SPORTBIKE && o.driver >= 0)
      if (float L = len(o.p - eye); L < 150) {
        bool lid = o.kind != VK_BMX;
        Look l = driverLook(o);
        Skel k = riderSkel(o, l, lid ? 0 : .5f);
        if (lid) l.hatT = 0, l.hairT = 3;
        drawPerson(b, k, l, 2);
        if (lid) drawHelmet(k, o.kind == VK_SCOOTER ? rgb(0xeeeae0) : o.kind == VK_CHOPPER ? rgb(0x18181a) : o.col, true);
      }  // riders of the bikes in far traffic
  static const vec3 glow[] = {{.10f, 1, .45f}, {1, .62f, .08f}, {1, .10f, .05f}};
  const float dark = gEnv.night();
  int lights = 0;
  if (signalArt.head.empty()) signalArt.init();
  for (size_t id = 0; id < signalArt.head.size(); id++) {
    const vec3 c = gMap.node[id].p;
    const float D = len(c - eye);
    if (D > 330 || signalArt.head[id].empty()) continue;
    for (auto &h : signalArt.head[id]) {
      const vec3 d = h.p - eye;
      if (dot(d, h.n) > 0) continue;
      const Signal s = gMap.light((int)id, h.phase, gTime);
      const mat4 X = mAt(h.p, atan2f(h.n.z, h.n.x));
      if (h.walk) {
        if (D > 130) continue;
        const bool go = s == SG_GREEN && gMap.light((int)id, h.phase, gTime + 6) == SG_GREEN, wait = s == SG_RED;
        if (go || wait || fmodf(gTime, 1.f) < .55f) R.inst(&signalArt.m[go ? SignalArt::MAN : SignalArt::HAND], X);
        continue;
      }
      R.inst(&signalArt.m[s], X * mTrans({0, (s - 1) * .3f, 0}));
      if (dark > .3f && D < 60 && lights < 14 && h.p.y > 4) {
        lights++;
        R.light(h.p + h.n * .7f + vec3{0, (s - 1) * .3f, 0}, glow[s] * (dark * .8f), 9);
      }
    }
  }
}
