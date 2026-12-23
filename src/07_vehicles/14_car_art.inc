struct CarArt {
  static const int CREW = 7;  // seated stand-ins: six civilians and a police officer
  struct Lod {
    GpuMesh whole, glass, body, part[VP_N], pane[VP_N], dpane[4];
  };  // whole and glass: everything in one piece, for cars that are still in one piece
  struct Husk {
    GpuMesh body, guts, wheel, part[VP_N];
  } husk[VK_N];  // burnt out: bare, rusting metal and ash
  Lod lod[VK_N][2];
  GpuMesh far[VK_N], mids[VK_N], guts[VK_N], lit[VK_N][LT_N], wheel[VK_N][3][3], helm, plate[CarSigns::PLATES], livery[VK_N][4], crack[VK_N][8], shard[VK_N][8],
      sitter[2][CREW], crew;
  Mesh shape[VK_N];  // mids: the middle version with glass and wheels baked in, one draw per car. sitter[0] holds a steering wheel, [1] rides along; crack,
                     // shard: windscreen, rear, left, right, then the four door windows
  int wheels[VK_N] = {};  // wheels: how many designs a kind comes with
  static void wheelsFor(int k, std::vector<int> &w) {
    static const std::vector<int> t[] = {{WS_COVER, WS_POLICE},
                                         {WS_FIVE, WS_AERO, WS_MULTI},
                                         {WS_AERO, WS_FIVE, WS_MULTI},
                                         {WS_EXOTIC, WS_FIVE},
                                         {WS_MUSCLE, WS_FIVE},
                                         {WS_SIX, WS_FIVE},
                                         {WS_LIMO},
                                         {WS_POLICE},
                                         {WS_POLICE, WS_COVER},
                                         {WS_TRUCK},
                                         {WS_BUS}};
    w = t[k];
  }
  void init() {
    struct Out {
      Mesh far;
      CarModel m[2];
      Mesh w[3][3];
    };
    std::vector<Out> out(VK_SPORTBIKE);
    World::parallel(VK_SPORTBIKE, [&](int k) {
      Out &q = out[k];
      CarDef d = CarBuild::defOf(k);
      for (int l = 0; l < 2; l++) {
        CarBuild b(k, l, d, q.m[l]);
        b.build();
      }
      CarModel f;
      CarBuild(k, 1, d, f).silhouette(q.far);
      std::vector<int> ws;
      wheelsFor(k, ws);
      for (size_t i = 0; i < ws.size(); i++)
        for (int l = 0; l < 3; l++) buildWheel(q.w[i][l], VEH[k].wheelR, VEH[k].wheelW, ws[i], l);
    });
    for (int k = 0; k < VK_SPORTBIKE; k++) {
      Out &q = out[k];
      for (int l = 0; l < 2; l++) {
        CarModel &m = q.m[l];
        m.body = road(m.body, VEH[k].wheelR);
        for (auto &a : m.part) a = road(a, VEH[k].wheelR);
        Lod &g = lod[k][l];
        Mesh w = m.body, p;
        g.body.upload(m.body);
        for (int i = 0; i < VP_N; i++) {
          if (!m.part[i].i.empty()) {
            g.part[i].upload(m.part[i]);
            addMesh(w, m.part[i]);
          }
          if (!m.pane[i].i.empty()) {
            g.pane[i].upload(m.pane[i]);
            addMesh(p, m.pane[i]);
          }
        }
        for (int i = 0; i < 4; i++)
          if (!m.dpane[i].i.empty()) {
            g.dpane[i].upload(m.dpane[i]);
            addMesh(p, m.dpane[i]);
          }
        g.whole.upload(w);
        if (!p.i.empty()) g.glass.upload(p);
        if (l) {
          addMesh(w, p);
          for (int i = 0; i < 4; i++) {
            Mesh t = q.w[0][1];
            vec3 h = hub(k, i, SUSP_REST);
            for (auto &v : t.v) {
              if (!(i & 1)) {
                v.p.x = -v.p.x;
                v.p.z = -v.p.z;
                v.n.x = -v.n.x;
                v.n.z = -v.n.z;
              }
              v.p += h;
            }
            addMesh(w, t);
          }
          mids[k].upload(w);
        }
      }
      CarModel &m = q.m[0];
      husk[k].body.upload(burnt(m.body));
      husk[k].wheel.upload(burnt(q.w[0][1]));
      if (!m.guts.i.empty()) husk[k].guts.upload(burnt(m.guts));
      for (int i = 0; i < VP_N; i++)
        if (!m.part[i].i.empty()) husk[k].part[i].upload(burnt(m.part[i]));
      for (int i = 0; i < LT_N; i++)
        if (!m.lit[i].i.empty()) lit[k][i].upload(m.lit[i]);
      if (!m.guts.i.empty()) guts[k].upload(m.guts);
      far[k].upload(q.far);
      shape[k] = q.far;
      std::vector<int> ws;
      wheelsFor(k, ws);
      wheels[k] = (int)ws.size();
      for (size_t i = 0; i < ws.size(); i++)
        for (int l = 0; l < 3; l++) wheel[k][i][l].upload(q.w[i][l]);
      for (int i = 0; i < VP_N; i++) {
        const Mesh &a = m.part[i].v.empty() ? m.pane[i] : m.part[i];
        vec3 lo{1e9f, 1e9f, 1e9f}, hi{-1e9f, -1e9f, -1e9f};
        for (auto &v : a.v) {
          lo = {std::min(lo.x, v.p.x), std::min(lo.y, v.p.y), std::min(lo.z, v.p.z)};
          hi = {std::max(hi.x, v.p.x), std::max(hi.y, v.p.y), std::max(hi.z, v.p.z)};
        }
        if (i >= VP_WHEEL_FL && i <= VP_WHEEL_RR) {
          const VehSpec &s = VEH[k];
          int c = i - VP_WHEEL_FL;
          vec3 h{c < 2 ? s.axF : s.axR, s.wheelR, c & 1 ? s.track : -s.track};
          lo = h - vec3{s.wheelR, s.wheelR, s.wheelW * .5f};
          hi = h + vec3{s.wheelR, s.wheelR, s.wheelW * .5f};
        }
        if (lo.x > hi.x) lo = hi = {0, VEH[k].cy, 0};
        carShapes.mid[k][i] = (lo + hi) * .5f;
        carShapes.size[k][i] = (hi - lo) * .5f;
        carShapes.pivot[k][i] = len(m.pivot[i]) > 0 ? m.pivot[i] : carShapes.mid[k][i];
      }
      for (int i = 0; i < 4; i++)
        if (!m.livery[i].i.empty()) livery[k][i].upload(m.livery[i]);
      for (int i = 0; i < 8; i++) {
        const Mesh &a = i < 4 ? m.pane[VP_GLASS_F + i] : m.dpane[i - 4];
        if (!a.i.empty()) {
          crack[k][i].upload(printed(a, i < 2, CarSigns::crack));
          shard[k][i].upload(printed(a, i < 2, CarSigns::shard));
        }
      }
      carShapes.info[k] = {m.helm, m.head, m.tail, m.helmR, m.helmTilt, m.floorY, m.roofY, {m.plate[0], m.plate[1]}, {m.plateOn[0], m.plateOn[1]}};
    }
    {
      Mesh m;
      MB b(&m);
      b.st = S(0x131415, M_PLAIN, .55f);
      std::vector<vec3> r;
      const int N = 26;
      uint32_t v0 = 0;
      for (int i = 0; i <= N; i++)
        for (int j = 0; j <= 7; j++) {
          float a = TAU * i / N, c = TAU * j / 7;
          vec3 e{0, cosf(a), sinf(a)}, n = e * cosf(c) + vec3{sinf(c), 0, 0};
          uint32_t k = b.vert(e + n * .075f, n, {0, 0});
          if (!i && !j) v0 = k;
        }
      for (int i = 0; i < N; i++)
        for (int j = 0; j < 7; j++) {
          uint32_t k = v0 + i * 8 + j;
          b.tri(k, k + 1, k + 9);
          b.tri(k, k + 9, k + 8);
        }
      b.roundBox({.10f, 0, 0}, {.10f, .30f, .36f}, .08f);
      for (float a : {.25f, PI - .25f, -PI / 2}) {
        vec3 e{0, sinf(a), cosf(a)};
        b.cyl(vec3{.06f, 0, 0} + e * .25f, e * .98f, .09f, .06f, 7, false);
      }
      helm.upload(m);
    }
    for (int c = 0; c < CREW; c++)
      for (int e = 0; e < 2; e++) {
        Mesh m;
        MB b(&m);
        drawPerson(b, CarShapes::sit(carShapes.info[VK_CAB], VEH[VK_CAB].seat, 0, e), crewLook(c * 31 + 5, c == CREW - 1 ? DR_COP : DR_CIVIL), 2);
        for (auto &v : m.v) v.p -= VEH[VK_CAB].seat;
        sitter[e][c].upload(m);
      }
    for (int i = 0; i < CarSigns::PLATES; i++) {
      Mesh m;
      MB b(&m);
      b.st = S(0x8a8e92, M_METAL, .4f, 0, .7f);
      b.box({0, 0, -.002f}, {.156f, .079f, .002f});
      CarBuild::flag(b, mTrans({0, 0, .0015f}), .305f, .152f, CarSigns::plate[i], .01f);
      plate[i].upload(m);
    }
  }
  static Mesh printed(Mesh a, bool across, vec4 uv) {  // a pane as a carrier for printed cracks
    vec3 lo = a.v[0].p, hi = lo;
    for (auto &v : a.v) {
      lo = {std::min(lo.x, v.p.x), std::min(lo.y, v.p.y), std::min(lo.z, v.p.z)};
      hi = {std::max(hi.x, v.p.x), std::max(hi.y, v.p.y), std::max(hi.z, v.p.z)};
    }
    for (auto &v : a.v) {
      float u = across ? (v.p.z - lo.z) / (hi.z - lo.z) : (v.p.x - lo.x) / (hi.x - lo.x);
      v.uv = {lerp(uv.x, uv.z, clampf(u, .004f, .996f)), lerp(uv.y, uv.w, clampf((v.p.y - lo.y) / (hi.y - lo.y), .004f, .996f))};
      v.p += v.n * .003f;
      v.m[0] = M_SIGN;
      v.m[1] = MB::b8(.2f);
      v.m[2] = v.m[3] = 0;
      v.c[0] = v.c[1] = v.c[2] = 255;
    }
    return a;
  }
  static Mesh burnt(Mesh a) {
    for (auto &v : a.v) {
      vec3 q = v.p * 2.3f;
      float f = sat(.5f + .5f * sinf(q.x * 1.7f + sinf(q.y * 3.1f + q.z)) * sinf(q.z * 2.3f + q.y * 1.3f));
      vec3 c = lerp(vec3{.045f, .040f, .038f}, v.m[0] == M_CARPAINT ? vec3{.27f, .16f, .10f} : vec3{.10f, .085f, .075f}, f * f);
      v.c[0] = MB::b8(c.x);
      v.c[1] = MB::b8(c.y);
      v.c[2] = MB::b8(c.z);
      v.m[0] = M_PLAIN;
      v.m[1] = MB::b8(.92f);
      v.m[2] = v.m[3] = 0;
    }
    return a;
  }
  static Mesh road(Mesh a, float r) {
    for (auto &v : a.v)
      if (v.m[0] == M_CARPAINT) {
        float k = smooth(r * 1.7f, r * .5f, v.p.y);
        for (int i = 0; i < 3; i++) v.c[i] = MB::b8(v.c[i] / 255.f * lerp(1.f, i == 0 ? .74f : i == 1 ? .69f : .62f, k));
      }
    return a;
  }  // grime thrown up along the sills
  // Where a wheel hangs: its hub in body axes.
  static vec3 hub(int k, int i, float susp) { return wheelHub(k, i, susp, nullptr); }
};
static CarArt carArt;
