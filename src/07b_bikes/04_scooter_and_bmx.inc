  // An Italian-style step-through: steel legshield, round headset lamp, bulbous engine cowls, long saddle and a chrome rack.
  static void scooter(BikeKit *k) {
    const VehSpec &s = VEH[VK_SCOOTER];
    const BikeGeo &g = BIKE[2];
    const vec3 af{s.axF, s.wheelR, 0}, ar{s.axR, s.wheelR, 0}, ax{-sinf(g.rake), cosf(g.rake), 0};
    const int q = k[0].q;
    for (int f = 0; f < 2; f++) {
      BikeKit &w = k[f ? BP_WHEEL_F : BP_WHEEL_R];
      vec3 c = f ? af : ar;
      w.tyre(c, s.wheelR, .055f, .140f, false);
      w.st(0xc9cdd0, M_METAL, .32f, .7f);
      w.rimRing(c, .138f, .046f);
      w.rev(c, {{0, .030f}, {.030f, .030f}, {.045f, .016f}, {.085f, .020f}, {.128f, .030f}, {.130f, .022f}, {.085f, .010f}, {0, .008f}}, w.n(28));
      w.rev(c, {{0, -.008f}, {.085f, -.010f}, {.130f, -.022f}, {.128f, -.030f}, {.085f, -.020f}, {.045f, -.016f}, {.030f, -.030f}, {0, -.030f}}, w.n(28));
      if (q) {
        w.dark();
        for (int i = 0; i < 5; i++) {
          float a = TAU * i / 5;
          vec3 o = c + vec3{cosf(a) * .100f, sinf(a) * .100f, 0};
          w.m.cyl(o - vec3{0, 0, .0285f}, o + vec3{0, 0, .0285f}, .013f, .013f, w.n(10));
          w.bolt(c + vec3{cosf(a + .6f) * .062f, sinf(a + .6f) * .062f, .020f}, 1);
          w.bolt(c + vec3{cosf(a + .6f) * .062f, sinf(a + .6f) * .062f, -.020f}, -1);
        }
      }
    }
    {
      BikeKit &f = k[BP_LEGS];
      f.steel();
      f.pipe({af + vec3{-.02f, .0f, .085f}, af + vec3{-.05f, .09f, .095f}, af + vec3{-.115f, .24f, .060f}, af + vec3{-.150f, .32f, 0}}, .018f, .022f, f.n(12),
             5);
      f.dark();
      f.bar(af - vec3{0, 0, .040f}, af + vec3{0, 0, .100f}, .012f, 8);
      f.paint();
      f.skin(18, 14, [&](float u, float v) {
        float a = lerp(.12f, 2.75f, u), t = (v - .5f) * 2, w = .112f * powf(smooth(-.06f, .30f, u) * smooth(1.14f, .72f, u), .6f),
              r = .268f + .012f * sinf(u * PI) - .075f * powf(fabsf(t), 2.8f);
        return af + vec3{cosf(a) * r - .012f, sinf(a) * r, t * w};
      });
      if (q) {
        f.chrome();
        f.hull({{.735f, .425f, .004f, .006f}, {.700f, .465f, .008f, .010f}, {.640f, .500f, .009f, .010f}, {.570f, .512f, .006f, .008f}}, 8);
      }
    }
    {
      BikeKit &f = k[BP_BARS];
      f.steel();
      f.bar(af + vec3{-.150f, .32f, 0}, g.head + ax * .09f, .021f, 12);
      f.paint();
      f.hull({{.205f, .985f, .050f, .024f},
              {.235f, .980f, .092f, .046f},
              {.290f, .975f, .104f, .062f},
              {.340f, .972f, .090f, .068f},
              {.368f, .970f, .074f, .064f}},
             20, .85f);
      f.pipe({{.27f, .965f, -.02f}, {.262f, .978f, -.10f}, {.245f, .985f, -.18f}, {.228f, .985f, -.232f}}, .034f, .020f, f.n(12), 4);
      f.pipe({{.27f, .965f, .02f}, {.262f, .978f, .10f}, {.245f, .985f, .18f}, {.228f, .985f, .232f}}, .034f, .020f, f.n(12), 4);
      f.chrome();
      f.m.X = mTrans({.372f, .970f, 0}) * mQuat(qaxis({0, 1, 0}, PI / 2));
      f.rev({0, 0, 0}, {{.062f, .016f}, {.070f, .012f}, {.074f, 0}, {.072f, -.012f}}, f.n(26));
      f.m.st = S(0xdfe8ee, M_PLAIN, .05f, .05f);
      f.rev({0, 0, 0}, {{0, .028f}, {.036f, .024f}, {.063f, .014f}}, f.n(24));
      f.m.X = mat4();
      for (float z : {-1.f, 1.f}) {
        vec3 gp{g.grip.x, g.grip.y, z * g.grip.z}, d = norm(vec3{-.10f, 0, z});
        f.rubber();
        f.m.cyl(gp - d * .055f, gp + d * .055f, .0175f, .0175f, f.n(12));
        f.chrome();
        f.m.cyl(gp + d * .055f, gp + d * .066f, .0185f, .015f, f.n(10));
        f.lever(gp, z, .016f);
        f.chrome();
        f.mirror({.265f, 1.010f, z * .120f}, {.262f, 1.165f, z * .270f}, .052f, .034f, true);
      }
      if (q) {
        f.m.st = S(0xefeadb, M_PLAIN, .3f, .08f);
        mat4 X = f.m.X;
        f.m.X = X * mTrans({.238f, 1.022f, 0}) * mQuat(qaxis({0, 0, 1}, .55f));
        f.m.cyl({0, 0, 0}, {0, .010f, 0}, .036f, .036f, f.n(18));
        f.st(0x202024);
        f.m.box({0, .0115f, .010f}, {.002f, .001f, .018f});
        f.m.X = X;
      }
    }
    BikeKit &b = k[BP_BODY];
    // legshield: a curved sheet from the headset down to the floor
    b.paint();
    auto shield = [&](float u, float v) {
      float t = (u - .5f) * 2, w = lerp(lerp(.105f, .205f, smooth(0, .55f, v)), .188f, smooth(.6f, 1.f, v));
      float x = lerp(.318f, .352f, sinf(v * PI) * .9f) + .040f * smooth(.75f, 1, v) - .055f * t * t;
      return vec3{x, lerp(.925f, .250f, v), -t * w};
    };
    b.skin(18, 16, shield, false);
    b.paint(.92f);
    b.skin(
        18, 16,
        [&](float u, float v) {
          vec3 p = shield(1 - u, v);
          p.x -= .012f;
          return p;
        },
        false);
    if (q) {
      b.chrome();
      std::vector<vec3> e;
      for (float z : {0.f, 1.f}) {
        e.clear();
        for (int i = 0; i <= 8; i++) {
          vec3 p = shield(z, i / 8.f);
          p.x -= .006f;
          e.push_back(p);
        }
        b.pipe(e, .0055f, .0055f, 6, 3);
      }
      e.clear();
      for (int i = 0; i <= 8; i++) {
        vec3 p = shield(i / 8.f, 0);
        p.x -= .006f;
        e.push_back(p);
      }
      b.pipe(e, .0055f, .0055f, 6, 3);
    }
    {
      b.paint();
      Ring c[6];
      const float t[] = {.075f, .02f, -.08f, -.19f, -.30f, -.345f}, w[] = {.050f, .058f, .066f, .070f, .056f, .030f},
                  d[] = {.034f, .042f, .050f, .054f, .046f, .026f};
      for (int i = 0; i < 6; i++) c[i] = {g.head + ax * t[i], {0, 0, w[i]}, norm(vec3{ax.y, -ax.x, 0}) * d[i], b.m.st.col, M_CARPAINT, .28f};
      b.m.loft(c, 6, b.n(20), true, .8f);
      if (q) {
        b.chrome();
        vec3 o = g.head - ax * .235f + vec3{ax.y, -ax.x, 0} * .054f;
        b.rbox(o, {.006f, .030f, .024f}, .004f, g.rake);
        b.dark();
        for (int i = -2; i < 3; i++) {
          b.m.X = mTrans(o + ax * (i * .010f)) * mQuat(qaxis({0, 0, 1}, g.rake));
          b.m.box({.0055f, 0, 0}, {.002f, .003f, .018f});
        }
        b.m.X = mat4();
        vec3 e = g.head - ax * .115f + vec3{ax.y, -ax.x, 0} * .0535f;
        b.sticker(e + vec3{.002f, 0, .052f} - ax * .024f, {0, 0, -.104f}, ax * .050f, BikeKit::tCiao);
      };
    }
    // floor with rubber runners, tunnel, and the body behind it
    b.paint();
    b.rbox({.140f, .236f, 0}, {.225f, .016f, .178f}, .010f);
    b.rubber();
    if (q)
      for (float z : {-.150f, -.110f, -.070f, .070f, .110f, .150f}) b.rbox({.140f, .256f, z}, {.200f, .005f, .009f}, .003f);
    b.paint();
    b.hull({{-.080f, .275f, .055f, .050f}, {.100f, .262f, .040f, .030f}, {.300f, .270f, .040f, .034f}}, 10, .7f);
    b.hull({{-.030f, .415f, .020f, .050f},
            {-.040f, .420f, .070f, .160f},
            {-.080f, .470f, .120f, .200f},
            {-.160f, .510f, .140f, .190f},
            {-.300f, .545f, .140f, .165f},
            {-.480f, .560f, .132f, .140f},
            {-.640f, .550f, .112f, .120f},
            {-.780f, .510f, .078f, .100f},
            {-.850f, .470f, .036f, .060f}},
           26, .82f);
    for (float z : {-1.f, 1.f}) {
      b.paint();
      b.hull({{-.140f, .430f, .020f, .050f},
              {-.180f, .432f, .054f, .100f},
              {-.280f, .440f, .082f, .128f},
              {-.420f, .446f, .094f, .134f},
              {-.560f, .444f, .090f, .124f},
              {-.700f, .432f, .066f, .096f},
              {-.790f, .418f, .026f, .046f}},
             26, .90f, z * .125f);
      if (q) {
        b.chrome();
        b.pipe({{-.170f, .335f, z * .165f}, {-.300f, .305f, z * .195f}, {-.480f, .305f, z * .202f}, {-.660f, .335f, z * .180f}}, .0055f, .0055f, 6, 5);
        b.dark();
        for (int i = 0; i < 6; i++) b.m.box({-.640f + i * .018f, .470f, z * .2125f - z * .004f * fabsf(i - 5.f)}, {.004f, .034f, .003f});
      }
    }
    b.st(0x5a3420, M_CLOTH, .6f);
    b.hull({{-.700f, .742f, .060f, .016f},
            {-.670f, .742f, .110f, .034f},
            {-.560f, .748f, .136f, .042f},
            {-.420f, .744f, .140f, .042f},
            {-.300f, .732f, .138f, .042f},
            {-.170f, .728f, .122f, .040f},
            {-.070f, .722f, .086f, .032f},
            {-.030f, .712f, .040f, .018f}},
           24, .72f);
    if (q) {
      b.chrome();
      b.pipe({{-.050f, .700f, .085f},
              {-.20f, .698f, .130f},
              {-.42f, .706f, .146f},
              {-.62f, .708f, .126f},
              {-.705f, .712f, .060f},
              {-.715f, .712f, 0},
              {-.705f, .712f, -.060f},
              {-.62f, .708f, -.126f},
              {-.42f, .706f, -.146f},
              {-.20f, .698f, -.130f},
              {-.050f, .700f, -.085f}},
             .006f, .006f, 6, 4);
    }
    // chrome rack, lamp, plate, engine and silencer
    b.chrome();
    if (q) {
      for (float z : {-1.f, 1.f})
        b.pipe({{-.640f, .640f, z * .080f}, {-.760f, .720f, z * .095f}, {-.880f, .735f, z * .090f}, {-.905f, .735f, z * .040f}}, .0065f, .0065f, 7, 4);
      for (float x : {-.780f, -.830f, -.880f}) b.bar({x, .735f, -.090f}, {x, .735f, .090f}, .005f, 6);
      b.bar({-.905f, .735f, -.042f}, {-.905f, .735f, .042f}, .0065f, 7);
    }
    b.m.st = S(0x9c1010, M_PLAIN, .15f, .10f);
    b.m.ball({-.850f, .560f, 0}, {.024f, .034f, .050f}, b.n(14), b.n(9));
    b.chrome();
    if (q) b.m.ball({-.838f, .560f, 0}, {.026f, .042f, .058f}, b.n(14), b.n(9));
    b.plate({-.885f, .440f, 0}, -.20f);
    for (float z : {-1.f, 1.f}) {
      b.blinker({-.700f, .555f, z * .10f}, {-.780f, .540f, z * .150f});
      b.blinker({.33f, .800f, z * .13f}, {.350f, .805f, z * .150f});
    }
    {
      BikeKit &a = k[BP_ARM];
      a.dark();
      a.rbox({-.380f, .270f, -.020f}, {.170f, .060f, .070f}, .030f);
      a.rbox(ar + vec3{.030f, 0, .085f}, {.080f, .050f, .030f}, .020f);
      a.steel();
      if (q) a.rev({-.340f, .275f, .055f}, {{0, .040f}, {.055f, .038f}, {.072f, .020f}, {.074f, 0}}, a.n(22));
      a.pipe({{-.330f, .230f, .060f}, {-.380f, .170f, .090f}, {-.440f, .160f, .105f}}, .014f, .016f, a.n(8), 4);
      a.st(0x3a3c40, M_METAL, .4f, .5f);
      {
        std::vector<vec4> r = {{-.420f, .165f, .030f, .030f}, {-.460f, .165f, .044f, .044f}, {-.660f, .175f, .046f, .046f}, {-.710f, .178f, .032f, .032f}};
        a.hull(r, 14, 1, .125f);
      }
      a.chrome();
      a.bar({-.700f, .172f, .125f}, {-.790f, .160f, .125f}, .011f, 8);
      if (q) {
        a.pipe({{-.300f, .270f, .100f}, {-.330f, .330f, .150f}, {-.400f, .350f, .195f}}, .007f, .006f, 6, 3);
        a.rubber();
        a.bar({-.400f, .350f, .190f}, {-.400f, .350f, .230f}, .009f, 7);
      }
    }
    {
      BikeKit &t = k[BP_STAND];
      t.steel();
      for (float z : {-1.f, 1.f}) t.pipe({{-.080f, .215f, z * .080f}, {-.090f, .110f, z * .120f}, {-.080f, .014f, z * .165f}}, .010f, .009f, t.n(8), 3);
      t.bar({-.088f, .130f, -.110f}, {-.088f, .130f, .110f}, .008f, 6);
    }
    {
      BikeKit &t = k[BP_HEADLAMP];
      t.m.st = S(0xfff2d8, M_GLOW, .5f, .55f);
      t.m.X = mTrans({.374f, .970f, 0}) * mQuat(qaxis({0, 1, 0}, PI / 2));
      t.rev({0, 0, 0}, {{0, .029f}, {.036f, .026f}, {.062f, .016f}}, t.n(24));
      t.m.X = mat4();
    }
    {
      BikeKit &t = k[BP_TAILLAMP];
      t.m.st = S(0xff2010, M_GLOW, .5f, .35f);
      t.m.ball({-.853f, .560f, 0}, {.024f, .035f, .051f}, t.n(14), t.n(9));
    }
  }

  // Twenty-inch freestyle bike: chromoly tubes, high-rise bars, rotor and brakes, four pegs, 48-spoke wheels.
  static void bmx(BikeKit *k) {
    const VehSpec &s = VEH[VK_BMX];
    const BikeGeo &g = BIKE[3];
    const vec3 af{s.axF, s.wheelR, 0}, ar{s.axR, s.wheelR, 0}, ax{-sinf(g.rake), cosf(g.rake), 0}, bb = g.bb;
    const int q = k[0].q;
    for (int f = 0; f < 2; f++) {
      BikeKit &w = k[f ? BP_WHEEL_F : BP_WHEEL_R];
      vec3 c = f ? af : ar;
      w.tyre(c, s.wheelR, .0245f, .205f, true);
      w.wire(c, .203f, .019f, 48, .026f, .032f);
      if (q == 2) {
        w.rubber();
        for (int i = 0; i < 40; i++) {
          float a = TAU * i / 40;
          vec3 d{cosf(a), sinf(a), 0};
          mat4 X = w.m.X;
          w.m.X = X * mTrans(c + d * (s.wheelR - .001f)) * mQuat(qaxis({0, 0, 1}, a));
          w.m.box({0, 0, (i & 1 ? .008f : -.008f)}, {.0028f, .011f, .0065f});
          w.m.X = X;
        }
        w.steel();
        vec3 v = c + vec3{.196f, 0, 0};
        w.m.cyl(v, v - vec3{.028f, 0, 0}, .0025f, .002f, 5);
      }
      if (!f) {
        w.sprocket(c + vec3{0, 0, .040f}, .034f, 16, 0x8a8e92);
      }
    }
    {
      BikeKit &f = k[BP_BARS];
      vec3 cr = g.head - ax * .085f + vec3{.004f, 0, 0};
      f.paint();
      f.bar(g.head - ax * .080f, g.head - ax * .110f, .019f, 12);
      for (float z : {-1.f, 1.f}) {
        f.pipe({cr + vec3{0, -.004f, z * .012f}, cr + vec3{.012f, -.022f, z * .052f}, af + vec3{-.006f, .10f, z * .058f}, af + vec3{0, 0, z * .056f}}, .0145f,
               .0100f, f.n(10), 5);
        f.dark();
        f.rbox(af + vec3{0, 0, z * .056f}, {.014f, .018f, .004f}, .003f);
        f.steel();
        f.bar(af + vec3{0, 0, z * .058f}, af + vec3{0, 0, z * .070f}, .010f, 6);
        f.st(0xc4c8cc, M_METAL, .3f, .9f);
        f.m.cyl(af + vec3{0, 0, z * .068f}, af + vec3{0, 0, z * .172f}, .0185f, .0185f, f.n(12));
        if (q == 2) {
          f.dark();
          for (int i = 0; i < 5; i++) f.m.cyl(af + vec3{0, 0, z * (.088f + i * .016f)}, af + vec3{0, 0, z * (.091f + i * .016f)}, .0192f, .0192f, 12, false);
        }
        f.paint();
      }
      vec3 st = g.head + ax * .085f, cl = st + vec3{.050f, .010f, 0};
      f.dark();
      f.bar(g.head + ax * .070f, st + ax * .022f, .021f, 12);
      f.rbox(lerp(st, cl, .55f), {.034f, .019f, .024f}, .007f, .1f);
      f.rbox(cl + vec3{.012f, 0, 0}, {.010f, .024f, .026f}, .005f, .1f);
      if (q == 2)
        for (float y : {-.013f, .013f})
          for (float z : {-.015f, .015f}) {
            f.steel();
            f.m.cyl(cl + vec3{.020f, y, z}, cl + vec3{.027f, y, z}, .004f, .004f, 6);
          }
      f.chrome();
      const vec3 gr = g.grip;
      for (float z : {-1.f, 1.f}) {
        f.pipe({cl,
                cl + vec3{0, .000f, z * .040f},
                cl + vec3{-.004f, .012f, z * .062f},
                cl + vec3{-.018f, .110f, z * .115f},
                {gr.x + .038f, gr.y - .035f, z * .172f},
                {gr.x + .030f, gr.y - .006f, z * .198f},
                {gr.x + .012f, gr.y, z * .245f},
                {gr.x - .010f, gr.y - .004f, z * .375f}},
               .0112f, .0112f, f.n(10), 5);
        vec3 d = norm(vec3{-.09f, -.012f, z}), gp{gr.x, gr.y, z * gr.z};
        f.st(0x1a1a1c, M_RUBBER, .8f);
        f.m.cyl(gp - d * .066f, gp + d * .066f, .0165f, .0165f, f.n(12));
        if (q == 2)
          for (int i = 0; i < 9; i++) f.m.cyl(gp + d * (-.060f + i * .0145f), gp + d * (-.055f + i * .0145f), .0185f, .0185f, 12, false);
        f.m.cyl(gp - d * .070f, gp - d * .066f, .024f, .024f, f.n(12));
        f.chrome();
      }
      f.pipe({cl + vec3{-.014f, .085f, -.103f}, cl + vec3{-.016f, .088f, 0}, cl + vec3{-.014f, .085f, .103f}}, .0085f, .0085f, f.n(8), 3);
      f.lever({gr.x, gr.y - .004f, gr.z - .010f}, 1, .012f);
      if (q) {
        f.plastic();
        f.pipe({{gr.x + .045f, gr.y - .012f, .225f}, {gr.x + .11f, gr.y - .03f, .14f}, {gr.x + .10f, gr.y - .20f, .05f}, st + vec3{.02f, -.02f, .025f}}, .0032f,
               .0032f, 5, 5, false);
        f.steel();
        mat4 X = f.m.X;
        f.m.X = X * mTrans(g.head + ax * .062f) * mQuat(qmul(qaxis({0, 0, 1}, g.rake), qaxis({1, 0, 0}, PI / 2)));
        f.rev({0, 0, 0}, {{.020f, .004f}, {.036f, .004f}, {.036f, -.004f}, {.020f, -.004f}}, f.n(20));
        f.m.X = X;
      }
      if (q) {
        mat4 X = f.m.X;
        f.m.X = X * mTrans(cl + vec3{.030f, .075f, 0}) * mQuat(qaxis({0, 0, 1}, .16f));
        f.plastic();
        f.m.box({-.002f, 0, 0}, {.002f, .088f, .082f});
        f.m.st = S(0xffffff, M_SIGN, .4f);
        f.m.quadUV({.001f, -.084f, .078f}, {.001f, -.084f, -.078f}, {.001f, .084f, -.078f}, {.001f, .084f, .078f}, BikeKit::tRace);
        f.m.X = X;
      }
    }
    BikeKit &b = k[BP_BODY];
    const vec3 sc{-.205f, .555f, 0}, ht = g.head + ax * .055f, hb = g.head - ax * .055f;
    b.paint();
    b.bar(g.head - ax * .075f, g.head + ax * .062f, .0225f, 16);
    b.pipe({ht, sc + vec3{.01f, -.020f, 0}}, .0165f, .0165f, b.n(12));
    b.pipe({hb, bb + vec3{.012f, .012f, 0}}, .0190f, .0190f, b.n(12));
    b.pipe({sc + vec3{-.004f, .015f, 0}, bb}, .0155f, .0155f, b.n(12));
    for (float z : {-1.f, 1.f}) {
      b.pipe({sc + vec3{.0f, -.018f, z * .012f}, sc + vec3{-.075f, -.090f, z * .046f}, ar + vec3{.012f, .010f, z * .058f}}, .0085f, .0080f, b.n(8), 4);
      b.pipe({bb + vec3{-.018f, 0, z * .020f}, bb + vec3{-.090f, -.006f, z * .042f}, ar + vec3{.014f, 0, z * .058f}}, .0100f, .0085f, b.n(8), 4);
      b.rbox(ar + vec3{.004f, .003f, z * .058f}, {.028f, .016f, .0035f}, .003f, .05f);
      b.steel();
      b.bar(ar + vec3{0, 0, z * .060f}, ar + vec3{0, 0, z * .072f}, .010f, 6);
      b.st(0xc4c8cc, M_METAL, .3f, .9f);
      b.m.cyl(ar + vec3{0, 0, z * .070f}, ar + vec3{0, 0, z * .174f}, .0185f, .0185f, b.n(12));
      if (q == 2) {
        b.dark();
        for (int i = 0; i < 5; i++) b.m.cyl(ar + vec3{0, 0, z * (.090f + i * .016f)}, ar + vec3{0, 0, z * (.093f + i * .016f)}, .0192f, .0192f, 12, false);
      }
      b.paint();
      if (q) {
        b.pipe({ht + vec3{-.02f, -.03f, z * .018f}, hb + vec3{-.03f, .005f, z * .018f}, ht + vec3{-.09f, -.055f, z * .016f}}, .003f, .003f, 4, 1);
      }
    }
    b.m.cyl(bb - vec3{0, 0, .036f}, bb + vec3{0, 0, .036f}, .0245f, .0245f, b.n(16));
    b.bar(ar + vec3{.300f, -.004f, -.040f}, ar + vec3{.300f, -.004f, .040f}, .008f, 6);
    b.chrome();
    b.pipe({sc + vec3{0, .010f, 0}, sc + vec3{-.022f, .088f, 0}}, .0135f, .0135f, b.n(10));
    b.dark();
    b.bar(sc + vec3{-.002f, .004f, 0}, sc + vec3{-.006f, .020f, 0}, .0195f, 10);
    b.st(0x1c1c1f, M_CLOTH, .6f);
    {
      vec3 o = sc + vec3{-.030f, .105f, 0};
      b.hull({{o.x - .125f, o.y + .008f, .040f, .010f},
              {o.x - .105f, o.y + .009f, .062f, .017f},
              {o.x - .050f, o.y + .005f, .060f, .018f},
              {o.x + .020f, o.y + .004f, .036f, .016f},
              {o.x + .090f, o.y + .008f, .021f, .013f},
              {o.x + .115f, o.y + .008f, .008f, .006f}},
             18, .8f);
      b.st(0xc42a1c, M_CLOTH, .6f);
      if (q) b.hull({{o.x - .060f, o.y + .021f, .020f, .003f}, {o.x + .030f, o.y + .019f, .012f, .003f}}, 8);
    }
    if (q) {
      b.dark();
      vec3 ub = lerp(sc, ar, .60f) + vec3{.012f, .030f, 0};
      for (float z : {-1.f, 1.f}) {
        b.pipe({ub + vec3{.0f, -.010f, z * .056f}, ub + vec3{-.004f, .030f, z * .050f}, ub + vec3{.012f, .055f, 0}}, .0065f, .006f, 6, 4);
        b.rubber();
        b.rbox(ub + vec3{-.012f, -.016f, z * .030f}, {.020f, .006f, .008f}, .002f, .8f);
        b.dark();
      }
      b.plastic();
      b.pipe({g.head + ax * .062f + vec3{-.03f, 0, .012f}, ht + vec3{-.10f, .010f, .016f}, sc + vec3{.08f, .012f, .016f}, sc + vec3{-.01f, -.010f, .022f},
              ub + vec3{.02f, .075f, 0}},
             .0030f, .0030f, 5, 5, false);
      vec3 d0 = hb, d1 = bb, dd = norm(d1 - d0);
      for (float z : {-1.f, 1.f}) {
        vec3 a = lerp(d0, d1, z > 0 ? .82f : .24f) + vec3{0, 0, z * .0196f}, r = dd * (z > 0 ? -.25f : .25f), u = norm(vec3{-dd.y, dd.x, 0}) * .024f;
        if (u.y < 0) u = -u;
        b.sticker(a - u, r, u * 2.f, BikeKit::tBmx);
      }
    }
    b.chain(bb, .072f, ar, .034f, .040f);
    {
      BikeKit &c = k[BP_CRANK];
      c.sprocket(bb + vec3{0, 0, .040f}, .072f, 40, 0xc42a1c);
      c.st(0xb9bdc1, M_METAL, .25f, .95f);
      for (float z : {-1.f, 1.f}) {
        vec3 a = bb + vec3{0, 0, z * .056f}, e = bb + vec3{z * g.crankR, 0, z * .070f};
        c.pipe({a, lerp(a, e, .5f), e}, .0125f, .0095f, c.n(10), 2);
        c.m.cyl(a - vec3{0, 0, .010f}, a + vec3{0, 0, .010f}, .019f, .019f, c.n(14));
        c.m.cyl(e - vec3{0, 0, .008f}, e + vec3{0, 0, .008f}, .0145f, .0145f, c.n(12));
      }
      c.dark();
      c.bar(bb - vec3{0, 0, .062f}, bb + vec3{0, 0, .062f}, .010f, 8);
    }
    {
      BikeKit &p = k[BP_PEDAL];
      p.st(0x9ea3a7, M_METAL, .35f, .8f);
      for (float x : {-.043f, .043f}) p.rbox({x, 0, 0}, {.0055f, .010f, .046f}, .003f);
      for (float z : {-.040f, .040f}) p.rbox({0, 0, z}, {.043f, .010f, .0055f}, .003f);
      p.dark();
      p.bar({0, 0, -.052f}, {0, 0, .052f}, .010f, 8);
      if (q == 2)
        for (float x : {-.043f, .043f})
          for (float z : {-.034f, 0.f, .034f}) p.m.box({x, .012f, z}, {.002f, .003f, .002f});
    }
    {
      BikeKit &t = k[BP_STAND];
      t.steel();
      t.pipe({bb + vec3{-.045f, -.010f, -.030f}, bb + vec3{-.030f, -.140f, -.095f}, {bb.x - .010f, .012f, -.165f}}, .0065f, .006f, t.n(8), 3);
    }
  }

  void draw(const VehS &o, const View &v, float dist) {
    int b = bikeIdx(o.kind), q = dist < 11 * std::min(1.f, 1.05f / v.fov) ? 2 : dist < 55 ? 1 : 0;
    BikeRig g(o);
    const vec4 tint{o.col.x, o.col.y, o.col.z, 1};
    auto put = [&](int part_, const mat4 &X) {
      const GpuMesh &m = part[b][part_][q];
      if (m.n) R.inst(&m, X, tint);
    };
    put(BP_BODY, g.body.mat());
    put(BP_BARS, g.bars.mat());
    put(BP_LEGS, g.legs.mat());
    put(BP_ARM, g.arm.mat());
    put(BP_WHEEL_F, g.wheelF.mat());
    put(BP_WHEEL_R, g.wheelR.mat());
    if (b == 3) {
      put(BP_CRANK, g.crank.mat());
      for (int s = 0; s < 2 && q; s++)
        put(BP_PEDAL, mTrans(g.crank.at(g.g->bb + vec3{s ? g.g->crankR : -g.g->crankR, 0, s ? .128f : -.128f})) * mQuat(g.body.q));
    }
    if (q) {
      float up = 1 - o.ex[BX_KICK];
      BikeFrame st = g.body.turn(b == 0   ? vec3{0, .30f, -.11f}
                                 : b == 1 ? vec3{.12f, .21f, -.125f}
                                 : b == 2 ? vec3{-.08f, .215f, 0}
                                          : vec3{-.14f, .275f, -.03f},
                                 qaxis({0, 0, 1}, -1.45f * up));
      put(BP_STAND, st.mat());
    }
    if ((o.lights & VL_HEAD) && part[b][BP_HEADLAMP][q].n) {
      put(BP_HEADLAMP, (b ? g.bars : g.body).mat());
      vec3 h = b == 1 ? vec3{.78f, .80f, 0} : b == 2 ? vec3{.42f, .97f, 0} : vec3{.74f, .80f, 0};
      const BikeFrame &f = b ? g.bars : g.body;
      if (dist < 90 && gEnv.night() > .15f && !(o.broken & 1u << VP_LAMP_L))
        R.light(f.at(h), vec3{5.0f, 4.35f, 3.2f} * gEnv.night(), 26, norm(f.dir({1, -.10f, 0})), .86f);
    }
    if ((o.lights & VL_BRAKE) && part[b][BP_TAILLAMP][q].n) put(BP_TAILLAMP, g.body.mat());
    if (o.lights & VL_BRAKE && part[b][BP_TAILLAMP][q].n && dist < 40) R.light(g.body.at({b == 1 ? -1.18f : -1.05f, .6f, 0}), {1.4f, .12f, .06f}, 3.2f);
  }
};
static BikeArt bikeArt;
static void drawBike(const VehS &o, const View &v, float dist) { bikeArt.draw(o, v, dist); }
