struct BikeArt {
  GpuMesh part[4][BP_N][3];
  int verts[4][3] = {};
  void init() {
    for (int b = 0; b < 4; b++)
      for (int q = 0; q < 3; q++) {
        Mesh m[BP_N];
        std::vector<BikeKit> k;
        for (auto &x : m) k.emplace_back(&x, q);
        if (b == 0)
          sport(k.data());
        else if (b == 1)
          chopper(k.data());
        else if (b == 2)
          scooter(k.data());
        else
          bmx(k.data());
        for (int i = 0; i < BP_N; i++)
          if (!m[i].i.empty()) {
            part[b][i][q].upload(m[i]);
            verts[b][q] += (int)m[i].v.size() * (i == BP_PEDAL ? 2 : 1);
          }
      }
  }

  // A 900 cc sports machine: alloy twin-spar frame, full fairing, upside-down fork, underslung four-into-one with a can on the right.
  static void sport(BikeKit *k) {
    const VehSpec &s = VEH[VK_SPORTBIKE];
    const BikeGeo &g = BIKE[0];
    const vec3 af{s.axF, s.wheelR, 0}, ar{s.axR, s.wheelR, 0}, ax{-sinf(g.rake), cosf(g.rake), 0};
    const int q = k[0].q;
    {
      BikeKit &w = k[BP_WHEEL_F];
      w.tyre(af, s.wheelR, .060f, .222f);
      w.cast(af, .218f, .050f, 0xd9a83a, 5);
      for (float z : {-.072f, .072f}) w.disc(af + vec3{0, 0, z}, .155f, .105f, 0xc9a24a);
    }
    {
      BikeKit &w = k[BP_WHEEL_R];
      w.tyre(ar, s.wheelR, .092f, .222f);
      w.cast(ar, .218f, .078f, 0xd9a83a, 5);
      w.disc(ar + vec3{0, 0, .098f}, .110f, .072f, 0x9a9ea2);
      w.sprocket(ar + vec3{0, 0, -.108f}, .098f, 42, 0xb8a05a);
    }
    {
      BikeKit &f = k[BP_LEGS];
      for (float z : {-.098f, .098f}) {
        vec3 b = af + vec3{-.012f, .02f, z}, t = b + ax * .36f;
        f.chrome();
        f.bar(b, t, .021f, 12);
        f.dark();
        f.rbox(af + vec3{0, .0f, z}, {.030f, .042f, .017f}, .010f, g.rake);
        vec3 c = af + vec3{-.110f, .085f, z * .92f};
        f.st(0xc9a24a, M_METAL, .3f, .8f);
        f.rbox(c, {.024f, .050f, .022f}, .010f, .5f);
        f.bolt(c + vec3{0, .02f, z > 0 ? .022f : -.022f}, sgn(z));
        f.bolt(c + vec3{0, -.02f, z > 0 ? .022f : -.022f}, sgn(z));
      }
      f.dark();
      f.bar(af - vec3{0, 0, .115f}, af + vec3{0, 0, .115f}, .012f);
      f.paint();
      f.skin(16, 10, [&](float u, float v) {
        float a = lerp(.10f, 2.35f, u), t = (v - .5f) * 2, w = .074f * smooth(-.02f, .16f, std::min(u, 1.05f - u));
        float r = .326f - .030f * powf(fabsf(t), 2.6f);
        return af + vec3{cosf(a) * r, sinf(a) * r, t * w};
      });
      f.plastic();
      for (float z : {-.082f, .082f}) f.bar(af + vec3{.02f, .10f, z}, af + vec3{.04f, .31f, z * .85f}, .008f, 6);
    }
    {
      BikeKit &f = k[BP_BARS];
      for (float z : {-.098f, .098f}) {
        vec3 b = af + vec3{-.012f, .02f, z};
        f.st(0xd6a53a, M_METAL, .26f, .85f);
        f.bar(b + ax * .30f, b + ax * .635f, .027f, 14);
        f.chrome();
        f.bar(b + ax * .635f, b + ax * .650f, .020f, 10);
      }
      f.dark();
      f.rbox(g.head + ax * -.10f + vec3{.045f, 0, 0}, {.050f, .016f, .128f}, .008f, g.rake);
      f.rbox(g.head + ax * .055f + vec3{.045f, 0, 0}, {.045f, .011f, .126f}, .006f, g.rake);
      f.steel();
      f.bar(g.head - ax * .13f, g.head + ax * .075f, .020f, 10);
      for (float z : {-1.f, 1.f}) {
        vec3 gp{g.grip.x, g.grip.y, g.grip.z * z}, in = gp + vec3{.055f, .012f, -z * .165f}, d = norm(gp - in);
        f.dark();
        f.bar(in, gp + d * .05f, .011f, 8);
        f.rubber();
        f.m.cyl(gp - d * .062f, gp + d * .062f, .0165f, .0165f, f.n(12));
        f.steel();
        f.m.cyl(gp + d * .062f, gp + d * .080f, .0165f, .013f, f.n(10));
        f.lever(gp, z, .013f);
        if (q) {
          f.st(0x5a4a20, M_PLAIN, .3f);
          if (z > 0) f.m.cyl(in + vec3{.03f, .03f, 0}, in + vec3{.03f, .07f, 0}, .018f, .018f, f.n(10));
          f.plastic();
          f.rbox(gp - d * .088f + vec3{0, .006f, 0}, {.016f, .020f, .018f}, .005f);
          f.pipe(
              {gp - d * .09f + vec3{.02f, 0, 0}, gp + vec3{.12f, -.02f, -z * .10f}, g.head + vec3{.10f, -.10f, z * .06f}, g.head + vec3{.02f, -.26f, z * .06f}},
              .0036f, .0036f, 5, 5, false);
        }
      }
    }
    {
      BikeKit &a = k[BP_ARM];
      a.st(0xb2b7bb, M_METAL, .34f, .7f);
      for (float z : {-1.f, 1.f}) {
        Ring gg[4];
        vec3 P[] = {g.pivot + vec3{0, 0, z * .070f}, g.pivot + vec3{-.12f, .0f, z * .105f}, ar + vec3{.13f, .012f, z * .128f}, ar + vec3{-.055f, 0, z * .126f}};
        float h[] = {.030f, .040f, .032f, .024f};
        for (int i = 0; i < 4; i++) gg[i] = {P[i], {0, h[i], 0}, {0, 0, .016f}, a.m.st.col, M_METAL, .34f};
        a.m.loft(gg, 4, a.n(12), true, .45f);
        a.m.st.param = .7f;
        if (q) {
          a.dark();
          a.rbox(ar + vec3{-.02f, 0, z * .144f}, {.030f, .014f, .004f}, .003f);
          a.steel();
          a.m.cyl(ar + vec3{0, 0, z * .142f}, ar + vec3{0, 0, z * .156f}, .015f, .013f, 6);
          a.st(0xb2b7bb, M_METAL, .34f, .7f);
        }
      }
      a.rbox(g.pivot + vec3{-.115f, 0, 0}, {.030f, .032f, .100f}, .010f);
      a.chain({.0f + g.pivot.x + .10f, g.pivot.y - .005f, 0}, .036f, ar, .098f, -.108f);
      a.plastic();
      a.skin(9, 6, [&](float u, float v) {
        float t = lerp(.55f, 2.0f, u), z = (v - .5f) * .196f;
        return ar + vec3{cosf(t) * .328f, sinf(t) * .328f - .012f * fabsf(z) * 8, z};
      });
      a.rbox({(g.pivot.x + ar.x) * .5f + .03f, g.pivot.y + .068f, -.112f}, {.20f, .010f, .014f}, .006f, .17f);
      if (q) {
        a.dark();
        a.rbox(ar + vec3{.10f, .105f, .095f}, {.034f, .026f, .020f}, .008f, .4f);
      }
    }
    BikeKit &b = k[BP_BODY];
    // frame, engine and plumbing
    b.st(0xc3c7ca, M_METAL, .32f, .75f);
    for (float z : {-1.f, 1.f}) {
      Ring r[5];
      vec3 P[] = {{.375f, .845f, z * .055f}, {.250f, .775f, z * .125f}, {.040f, .640f, z * .150f}, {-.150f, .520f, z * .140f}, {-.235f, .385f, z * .118f}};
      float h[] = {.050f, .046f, .044f, .046f, .060f};
      for (int i = 0; i < 5; i++) {
        vec3 d = norm(P[std::min(4, i + 1)] - P[std::max(0, i - 1)]);
        r[i] = {P[i], norm(vec3{-d.y, d.x, 0}) * h[i], {0, 0, .016f}, b.m.st.col, M_METAL, .32f};
      }
      b.m.loft(r, 5, b.n(12), true, .40f);
      b.m.st.param = .75f;
      b.bolt({-.235f, .425f, z * .134f}, z, .017f);
    }
    b.dark();
    b.rbox({-.02f, .400f, 0}, {.215f, .105f, .115f}, .035f);
    b.rbox({.105f, .565f, 0}, {.095f, .125f, .145f}, .020f, -.38f);
    b.rbox({.150f, .680f, 0}, {.080f, .030f, .150f}, .015f, -.38f);
    b.rbox({.04f, .262f, 0}, {.150f, .050f, .078f}, .025f);
    if (q) {
      b.steel();
      for (float z : {-1.f, 1.f}) {
        b.rev({z > 0 ? -.085f : .070f, .405f, z * .118f},
              z > 0 ? std::vector<vec2>{{0, .040f}, {.060f, .038f}, {.085f, .022f}, {.092f, 0}}
                    : std::vector<vec2>{{.074f, 0}, {.068f, -.020f}, {.048f, -.032f}, {0, -.034f}},
              b.n(24));
        for (int i = 0; i < 7; i++) {
          float t = TAU * i / 7;
          b.bolt({(z > 0 ? -.085f : .070f) + cosf(t) * .078f, .405f + sinf(t) * .078f, z * .130f}, z, .006f);
        }
      }
    }
    if (q) {
      b.st(0x1a1b1e, M_METAL, .6f, .2f);
      for (int i = 0; i < 7; i++) b.rbox({.100f + .012f * i - .010f, .500f + .030f * i, 0}, {.092f, .005f, .152f}, .003f, -.38f);
    }
    b.st(0x232428, M_PLAIN, .7f);
    b.rbox({.325f, .570f, 0}, {.022f, .150f, .104f}, .008f, -.12f);
    if (q == 2) {
      b.st(0x3a3c40, M_METAL, .5f, .4f);
      for (int i = 0; i < 14; i++) b.m.box({.350f - .012f * (i - 7) * .1f, .430f + i * .021f, 0}, {.0035f, .003f, .098f});
    }
    b.st(0x9a8c74, M_METAL, .30f, .85f);
    if (q)
      for (float z : {-.108f, -.036f, .036f, .108f})
        b.pipe({{.190f, .610f, z}, {.265f, .565f, z}, {.290f, .420f, z * .9f}, {.250f, .270f, z * .6f}, {.130f, .200f, z * .35f + .02f}, {.0f, .192f, .030f}},
               .019f, .020f, b.n(10), 4, false);
    b.pipe({{.02f, .192f, .030f}, {-.16f, .200f, .060f}, {-.330f, .285f, .118f}, {-.450f, .375f, .150f}}, .026f, .026f, b.n(12), 5);
    {
      vec3 a{-.440f, .368f, .150f}, e{-.880f, .600f, .178f};
      b.st(0x34363a, M_METAL, .28f, .6f);
      Ring r[5];
      vec3 d = norm(e - a), v = norm(vec3{-d.y, d.x, 0});
      float t[] = {0, .06f, .10f, .92f, 1}, w[] = {.028f, .040f, .056f, .056f, .046f};
      for (int i = 0; i < 5; i++)
        r[i] = {lerp(a, e, t[i]), v * w[i] * 1.12f, {0, 0, w[i] * .92f}, i < 2 || i > 3 ? rgb(0xb0b4b8) : rgb(0x26282c), M_METAL, .3f};
      b.m.loft(r, 5, b.n(18));
      b.m.st = S(0x08080a, M_PLAIN, .9f);
      b.m.cyl(e + d * .001f, e + d * .004f, .030f, .030f, b.n(12));
      if (q) {
        b.steel();
        vec3 c = lerp(a, e, .62f);
        b.m.cyl(c - d * .012f, c + d * .012f, .0605f, .0605f, b.n(18), false);
        b.bar(c + v * .05f, {-.42f, .70f, .125f}, .008f, 6);
      }
    }
    // tank, seat and tail
    b.paint();
    b.hull({{-.150f, .800f, .070f, .040f},
            {-.120f, .822f, .098f, .066f},
            {-.040f, .848f, .128f, .092f},
            {.060f, .868f, .150f, .106f},
            {.160f, .872f, .156f, .104f},
            {.250f, .862f, .138f, .090f},
            {.320f, .846f, .100f, .066f},
            {.360f, .832f, .050f, .040f}},
           24, .78f);
    if (q) {
      b.steel();
      mat4 X = b.m.X;
      b.m.X = X * mTrans({.130f, .977f, 0}) * mQuat(qaxis({1, 0, 0}, PI / 2));
      b.rev({0, 0, 0}, {{0, .0f}, {.030f, .0f}, {.036f, .008f}}, b.n(20));
      b.dark();
      b.rev({0, 0, 0}, {{.036f, .008f}, {.040f, .012f}}, b.n(20));
      b.m.X = X;
    }
    b.st(0x1b1b1e, M_CLOTH, .7f);
    b.hull({{-.460f, .842f, .110f, .020f},
            {-.420f, .822f, .128f, .030f},
            {-.330f, .804f, .134f, .032f},
            {-.220f, .798f, .120f, .032f},
            {-.130f, .806f, .080f, .030f}},
           18, .7f);
    b.hull({{-.790f, .952f, .060f, .016f},
            {-.740f, .950f, .086f, .026f},
            {-.600f, .922f, .098f, .030f},
            {-.500f, .896f, .096f, .028f},
            {-.465f, .880f, .080f, .018f}},
           16, .7f);
    b.paint();
    {
      const std::vector<vec4> tail = {{-1.000f, .925f, .030f, .020f}, {-.960f, .918f, .066f, .034f}, {-.860f, .895f, .098f, .054f},
                                      {-.700f, .855f, .122f, .066f},  {-.520f, .800f, .132f, .066f}, {-.360f, .748f, .126f, .054f},
                                      {-.220f, .712f, .105f, .040f}};
      b.hull(tail, 20, .72f);
      b.decal(tail, .72f, {-.80f, .880f}, {-.56f, .812f}, .034f, BikeKit::t900);
    }
    b.plastic();
    b.hull({{-.90f, .815f, .040f, .020f}, {-.70f, .770f, .080f, .034f}, {-.45f, .715f, .090f, .040f}, {-.30f, .670f, .090f, .040f}}, 10, .6f);
    b.pipe({{-.86f, .820f, 0}, {-.94f, .770f, 0}, {-1.000f, .690f, 0}}, .018f, .012f, b.n(6), 3);
    b.plate({-1.012f, .665f, 0}, -.30f);
    for (float z : {-1.f, 1.f}) b.blinker({-.93f, .800f, 0}, {-.95f, .790f, z * .115f});
    b.m.st = S(0x9c1010, M_PLAIN, .15f, .10f);
    b.hull({{-1.008f, .922f, .034f, .013f}, {-.985f, .921f, .060f, .017f}, {-.955f, .919f, .072f, .012f}}, 12, .6f);
    // fairing: nose, windscreen, side panels with a dark vent, belly pan
    b.paint();
    b.hull({{.300f, .850f, .150f, .060f},
            {.400f, .858f, .182f, .082f},
            {.500f, .852f, .184f, .098f},
            {.600f, .826f, .156f, .096f},
            {.690f, .792f, .104f, .072f},
            {.745f, .768f, .048f, .038f},
            {.758f, .762f, .012f, .012f}},
           26, .80f);
    b.plastic();
    b.hull({{.290f, .850f, .138f, .050f}, {.302f, .850f, .149f, .059f}}, 26, .80f);
    b.hull({{.22f, .790f, .120f, .040f}, {.44f, .800f, .150f, .050f}}, 14, .7f);
    b.m.st = S(0x1d242b, M_PLAIN, .04f);
    b.skin(
        10, 12,
        [&](float u, float v) {
          float a = (u - .5f) * 2.5f, w = lerp(.150f, .098f, v * v), x = lerp(.610f, .350f, v), y = lerp(.918f, 1.082f, sinf(v * 1.45f));
          return vec3{x - .085f * (1 - cosf(a)) * lerp(1.2f, .8f, v), y - .02f * (1 - cosf(a)), w * sinf(a) * 1.02f};
        },
        false);
    for (float z : {-1.f, 1.f}) {
      b.m.st = S(0xdfe8ee, M_PLAIN, .06f, .05f);
      mat4 X = b.m.X;
      b.m.X = X * mTrans({.700f, .812f, z * .068f}) * mQuat(qmul(qaxis({0, 1, 0}, -z * .62f), qaxis({0, 0, 1}, .52f)));
      b.m.ball({0, 0, 0}, {.022f, .026f, .050f}, b.n(14), b.n(8));
      if (q) {
        b.plastic();
        b.m.ball({-.007f, 0, 0}, {.022f, .034f, .060f}, b.n(14), b.n(8));
      }
      b.m.X = X;
      auto side = [&](float u, float v) {
        static const vec2 zp[] = {{0, .146f}, {.14f, .176f}, {.42f, .200f}, {.60f, .176f}, {.85f, .166f}, {1, .136f}};
        int k = 0;
        while (k < 4 && v > zp[k + 1].x) k++;
        float w = lerp(zp[k].y, zp[k + 1].y, sat((v - zp[k].x) / (zp[k + 1].x - zp[k].x))), xf = .672f - .52f * v + .205f * v * v,
              xr = .075f - .09f * v - .25f * v * v + .030f * sinf(v * PI * 3) * v;
        return vec3{lerp(xf, xr, u), .812f - .555f * v + .018f * sinf(u * PI) * v, z * w * (1 - .34f * (1 - u) * (1 - u)) - z * .012f * u * u};
      };
      b.paint();
      if (z > 0)
        b.skin(16, 14, side);
      else
        b.skin(16, 14, [&](float u, float v) { return side(1 - u, v); });
      if (q) {
        auto on = [&](float u, float v, float h) {
          vec3 p = side(u, v);
          p.z += z * h;
          return p;
        };
        auto patch = [&](float u0, float u1, float v0, float v1, float sk, float h) {
          b.skin(
              8, 4,
              [&](float u, float v) {
                float uu = z > 0 ? u : 1 - u, vv = lerp(v0, v1, v);
                return on(lerp(u0, u1, uu) + sk * (vv - v0), vv, h);
              },
              false);
        };
        b.st(0x101013, M_PLAIN, .6f);
        for (int i = 0; i < 3; i++) patch(.50f + .13f * i, .585f + .13f * i, .44f, .62f - .03f * i, .55f, .004f);
        b.m.st = S(0xf4f4f0, M_PLAIN, .22f);
        patch(.0f, 1.f, .70f, .735f, 0, .0030f);
        b.st(0x141416, M_PLAIN, .22f);
        patch(.0f, 1.f, .735f, 1.f, 0, .0030f);
        b.m.st = S(0xffffff, M_SIGN, .4f);
        uint32_t base = (uint32_t)b.m.out->v.size();
        const int N = 8;
        for (int i = 0; i <= N; i++)
          for (int j = 0; j < 2; j++) {
            float f = (float)i / N, u = z > 0 ? lerp(.88f, .24f, f) : lerp(.24f, .88f, f), v = j ? .165f : .315f;
            vec4 t = BikeKit::tShuriken;
            b.m.vert(on(u + .12f * (v - .2f), v, .005f), {0, 0, z}, {lerp(t.x, t.z, f), j ? t.w : t.y});
          }
        for (int i = 0; i < N; i++) {
          uint32_t v = base + i * 2;
          b.m.tri(v, v + 2, v + 3);
          b.m.tri(v, v + 3, v + 1);
        }
      }
      b.mirror({.500f, .930f, z * .150f}, {.440f, 1.010f, z * .300f}, .066f, .034f, false);
      b.blinker({.56f, .800f, z * .165f}, {.555f, .800f, z * .205f});
      // rear-set peg, heel plate and pedal
      b.steel();
      b.rbox({-.285f, .450f, z * .140f}, {.030f, .055f, .005f}, .004f, .5f);
      b.rubber();
      b.bar({-.300f, .400f, z * .140f}, {-.300f, .400f, z * .225f}, .010f, 8);
      if (q) {
        b.steel();
        b.pipe({{-.29f, .43f, z * .15f}, {-.22f, .405f, z * .155f}, {-.165f, .400f, z * .165f}}, .006f, .005f, 6, 3);
        b.rubber();
        b.bar({-.165f, .400f, z * .150f}, {-.165f, .400f, z * .195f}, .008f, 6);
      }
    }
    b.paint(.12f);
    b.hull(
        {{-.200f, .235f, .115f, .040f}, {-.02f, .190f, .125f, .055f}, {.180f, .195f, .110f, .060f}, {.300f, .245f, .070f, .045f}, {.360f, .280f, .030f, .020f}},
        14, .7f);
    if (q) {
      b.plastic();
      b.rbox({.420f, .945f, 0}, {.022f, .035f, .085f}, .010f, .55f);
      b.m.st = S(0xe9ede6, M_PLAIN, .3f, .12f);
      mat4 X = b.m.X;
      b.m.X = X * mTrans({.408f, .962f, 0}) * mQuat(qaxis({0, 0, 1}, .55f + PI));
      for (float z : {-.038f, .038f}) b.m.cyl({.010f, 0, z}, {.012f, 0, z}, .028f, .028f, b.n(16));
      b.m.X = X;
      b.steel();
      b.bar({-.10f, .52f, 0}, {-.32f, .66f, 0}, .012f, 8);
      b.st(0xd8b01a, M_METAL, .3f, .5f);
      if (q == 2)
        for (int i = 0; i < 9; i++) {
          vec3 a = lerp(vec3{-.13f, .54f, 0}, vec3{-.29f, .642f, 0}, i / 9.f);
          b.m.cyl(a, a + vec3{-.010f, .0065f, 0}, .026f, .026f, 12);
        }
    }
    {
      BikeKit &t = k[BP_STAND];
      t.dark();
      t.pipe({{0, .30f, -.110f}, {.02f, .15f, -.150f}, {.035f, .020f, -.215f}}, .010f, .009f, t.n(8), 3);
      t.rbox({.05f, .010f, -.222f}, {.030f, .007f, .016f}, .003f);
    }
    {
      BikeKit &t = k[BP_HEADLAMP];
      t.m.st = S(0xfff2d8, M_GLOW, .5f, .55f);
      for (float z : {-1.f, 1.f}) {
        t.m.X = mTrans({.705f, .813f, z * .069f}) * mQuat(qmul(qaxis({0, 1, 0}, -z * .62f), qaxis({0, 0, 1}, .52f)));
        t.m.ball({0, 0, 0}, {.021f, .024f, .046f}, t.n(12), t.n(8));
      }
      t.m.X = mat4();
    }
    {
      BikeKit &t = k[BP_TAILLAMP];
      t.m.st = S(0xff2010, M_GLOW, .5f, .35f);
      t.hull({{-1.012f, .922f, .036f, .014f}, {-.985f, .921f, .062f, .018f}, {-.955f, .919f, .073f, .013f}}, 12, .6f);
    }
  }

  // A long, low custom: raked fork, wire wheels, finned V-twin, shotgun pipes and a sissy bar.
  static void chopper(BikeKit *k) {
    const VehSpec &s = VEH[VK_CHOPPER];
    const BikeGeo &g = BIKE[1];
    const vec3 af{s.axF, s.wheelR, 0}, ar{s.axR, s.wheelR, 0}, ax{-sinf(g.rake), cosf(g.rake), 0};
    const int q = k[0].q;
    {
      BikeKit &w = k[BP_WHEEL_F];
      w.tyre(af, s.wheelR, .046f, .262f);
      w.wire(af, .258f, .038f, 40, .040f, .045f);
      w.disc(af + vec3{0, 0, -.062f}, .130f, .085f, 0xc8ccd0);
    }
    {
      BikeKit &w = k[BP_WHEEL_R];
      w.tyre(ar, s.wheelR, .094f, .235f);
      w.wire(ar, .231f, .082f, 40, .055f, .070f);
      w.disc(ar + vec3{0, 0, .090f}, .130f, .085f, 0xc8ccd0);
      w.sprocket(ar + vec3{0, 0, -.104f}, .130f, 60, 0x2a2c30);
    }
    {
      BikeKit &f = k[BP_LEGS];
      for (float z : {-.090f, .090f}) {
        vec3 b = af + vec3{-.030f, -.005f, z};
        f.chrome();
        f.bar(b, b + ax * .34f, .029f, 14);
        f.m.ball(b, {.029f, .029f, .029f}, f.n(12), f.n(8));
        f.bar(b + ax * .34f, b + ax * .355f, .032f, 14);
      }
      f.steel();
      f.bar(af - vec3{0, 0, .110f}, af + vec3{0, 0, .110f}, .011f);
      f.chrome();
      if (q) f.rbox(af + vec3{-.105f, .088f, -.066f}, {.024f, .045f, .024f}, .010f, .7f);
      f.paint();
      f.skin(14, 8, [&](float u, float v) {
        float a = lerp(.55f, 2.45f, u), t = (v - .5f) * 2;
        return af + vec3{cosf(a) * (.350f - .024f * t * t), sinf(a) * (.350f - .024f * t * t), t * .066f * smooth(-.04f, .12f, std::min(u, 1.02f - u))};
      });
      f.chrome();
      if (q)
        for (float z : {-.068f, .068f}) f.bar(af + vec3{-.02f, .10f, z * 1.15f}, af + vec3{-.05f, .335f, z * .9f}, .006f, 6);
    }
    {
      BikeKit &f = k[BP_BARS];
      for (float z : {-.090f, .090f}) {
        vec3 b = af + vec3{-.030f, -.005f, z};
        f.chrome();
        f.bar(b + ax * .30f, b + ax * .735f, .0215f, 14);
      }
      for (float t : {-.075f, .070f}) {
        f.chrome();
        f.rbox(g.head + ax * t + vec3{.032f, 0, 0}, {.050f, .013f, .118f}, .010f, g.rake);
      }
      f.steel();
      f.bar(g.head - ax * .10f, g.head + ax * .09f, .022f, 12);
      vec3 rs = g.head + ax * .085f + vec3{.030f, 0, 0};
      f.chrome();
      for (float z : {-.045f, .045f}) f.pipe({rs + vec3{0, 0, z}, rs + vec3{-.030f, .060f, z}, rs + vec3{-.070f, .105f, z}}, .013f, .013f, f.n(10), 3);
      vec3 c = rs + vec3{-.070f, .108f, 0}, gr = g.grip;
      for (float z : {-1.f, 1.f}) {
        std::vector<vec3> a = {c,
                               c + vec3{.006f, .004f, z * .10f},
                               c + vec3{-.02f, .060f, z * .215f},
                               {gr.x + .115f, gr.y + .012f, z * (gr.z - .075f)},
                               {gr.x + .045f, gr.y + .004f, z * (gr.z - .020f)},
                               {gr.x - .045f, gr.y - .012f, z * (gr.z + .018f)}};
        f.chrome();
        f.pipe(a, .0125f, .0125f, f.n(12), 5);
        vec3 e = a[5], d = norm(a[5] - a[4]);
        f.rubber();
        f.m.cyl(vec3{gr.x, gr.y, z * gr.z} - d * .062f, vec3{gr.x, gr.y, z * gr.z} + d * .066f, .0185f, .0185f, f.n(14));
        f.chrome();
        f.m.cyl(e + d * .010f, e + d * .022f, .020f, .017f, f.n(12));
        if (q) {
          vec3 gp{gr.x, gr.y, z * gr.z}, o = norm(cross(vec3{0, 1, 0}, d)) * -z;
          if (dot(o, vec3{1, 0, 0}) < 0) o = -o;
          f.pipe({gp - d * .085f + o * .02f, gp - d * .05f + o * .058f, gp + d * .03f + o * .060f, gp + d * .07f + o * .052f}, .006f, .0045f, 6, 4);
          f.m.cyl(gp - d * .100f, gp - d * .068f, .024f, .024f, f.n(12));
          f.plastic();
          f.pipe({gp - d * .09f + vec3{.01f, -.015f, 0}, c + vec3{.05f, .02f, z * .12f}, g.head + vec3{.07f, -.06f, z * .05f},
                  g.head + vec3{-.04f, -.20f, z * .05f}},
                 .0045f, .0045f, 5, 5, false);
          f.mirror(gp - d * .08f + vec3{0, .02f, 0}, gp + vec3{.035f, .125f, z * .035f}, .050f, .034f, true);
        }
      }
      f.chrome();
      vec3 L{.690f, .800f, 0};
      f.m.X = mTrans(L) * mQuat(qaxis({0, 1, 0}, PI / 2));
      f.rev({0, 0, 0}, {{.080f, .055f}, {.086f, .045f}, {.082f, .010f}, {.060f, -.040f}, {.025f, -.068f}, {0, -.074f}}, f.n(26));
      f.m.st = S(0xdfe8ee, M_PLAIN, .05f, .05f);
      f.rev({0, 0, 0}, {{0, .070f}, {.045f, .066f}, {.080f, .054f}}, f.n(26));
      f.m.X = mat4();
      f.chrome();
      f.bar({.640f, .800f, 0}, g.head + vec3{.07f, -.03f, 0}, .012f, 8);
      if (q)
        for (float z : {-1.f, 1.f}) f.blinker({.615f, .800f, z * .07f}, {.615f, .800f, z * .155f});
    }
    {
      BikeKit &a = k[BP_ARM];
      a.st(0x141416, M_PLAIN, .22f);
      for (float z : {-1.f, 1.f}) {
        a.pipe({g.pivot + vec3{.02f, .0f, z * .090f}, g.pivot + vec3{-.14f, .01f, z * .118f}, ar + vec3{.02f, 0, z * .126f}}, .019f, .017f, a.n(10), 4);
        a.pipe({g.pivot + vec3{.0f, .235f, z * .080f}, g.pivot + vec3{-.13f, .190f, z * .116f}, ar + vec3{.02f, .02f, z * .126f}}, .016f, .015f, a.n(10), 4);
        a.chrome();
        a.m.cyl(ar + vec3{0, 0, z * .118f}, ar + vec3{0, 0, z * .150f}, .022f, .018f, a.n(12));
        a.st(0x141416, M_PLAIN, .22f);
      }
      a.st(0x18181a, M_RUBBER, .7f);
      vec3 c0{-.10f, .335f, -.104f};
      a.chain(c0, .072f, ar, .132f, -.104f);
    }
    BikeKit &b = k[BP_BODY];
    b.st(0x141416, M_PLAIN, .22f);
    b.pipe({{.500f, .800f, 0}, {.300f, .800f, 0}, {.020f, .735f, 0}, {-.200f, .600f, 0}, {-.290f, .500f, 0}}, .021f, .021f, b.n(12), 5);
    for (float z : {-1.f, 1.f}) {
      b.pipe({{.512f, .755f, z * .012f},
              {.440f, .560f, z * .070f},
              {.370f, .280f, z * .110f},
              {.300f, .205f, z * .118f},
              {.0f, .200f, z * .118f},
              {-.240f, .205f, z * .112f},
              {-.300f, .270f, z * .100f},
              {-.290f, .500f, z * .060f}},
             .0165f, .0165f, b.n(10), 5);
    }
    // the engine: cases, two finned barrels, covers and a round air cleaner
    const vec3 cc{.080f, .345f, 0};
    b.m.st = S(0x9ea3a7, M_METAL, .30f, 0, .8f);
    b.rev(cc, {{0, .098f}, {.090f, .098f}, {.112f, .082f}, {.118f, .060f}, {.118f, -.060f}, {.112f, -.082f}, {.090f, -.098f}, {0, -.098f}}, b.n(26));
    b.rbox({-.150f, .360f, 0}, {.090f, .085f, .085f}, .030f);
    for (float t : {-.42f, .40f}) {
      vec3 d{sinf(t), cosf(t), 0}, o = cc + d * .095f;
      b.dark();
      b.m.cyl(o, o + d * .185f, .055f, .055f, b.n(16));
      if (q) {
        b.st(0x55595d, M_METAL, .34f, .7f);
        int N = q == 2 ? 11 : 6;
        for (int i = 0; i < N; i++) {
          vec3 p = o + d * (.012f + .185f * i / N);
          mat4 X = b.m.X;
          b.m.X = X * mTrans(p) * mQuat(qaxis({0, 0, 1}, -t));
          b.m.st.col = rgb(i & 1 ? 0x55595d : 0x7c8084);
          float w = .082f + (i > N * 2 / 3 ? .006f : 0);
          Ring r[] = {{{0, 0, 0}, {w, 0, 0}, {0, 0, w * .95f}, b.m.st.col, M_METAL, .34f},
                      {{0, .0068f * 11 / N, 0}, {w, 0, 0}, {0, 0, w * .95f}, b.m.st.col, M_METAL, .34f}};
          b.m.loft(r, 2, b.n(20), true, .72f);
          b.m.X = X;
          b.m.st.param = .7f;
        }
      }
      b.chrome();
      mat4 X = b.m.X;
      b.m.X = X * mTrans(o + d * .215f) * mQuat(qaxis({0, 0, 1}, -t));
      if (q == 2)
        b.m.roundBox({0, 0, 0}, {.074f, .026f, .066f}, .018f);
      else
        b.m.box({0, 0, 0}, {.074f, .026f, .066f});
      b.m.X = X;
      if (q) {
        for (float x : {-.016f, .016f}) b.bar(cc + vec3{sinf(t * .4f) * .06f + x, .07f, .088f}, o + d * .20f + vec3{x * .6f, 0, .070f}, .0075f, 8);
      }
    }
    if (q) {
      b.chrome();
      b.rev({.075f, .560f, .100f}, {{0, .062f}, {.052f, .062f}, {.074f, .050f}, {.078f, .020f}, {.066f, 0}}, b.n(28));
      b.paint();
      b.rev({.075f, .560f, .100f}, {{0, .064f}, {.040f, .064f}, {.046f, .062f}}, b.n(20));
      b.chrome();
      b.rev(cc + vec3{.010f, -.02f, .096f}, {{0, .022f}, {.048f, .020f}, {.064f, .008f}, {.066f, 0}}, b.n(22));
      for (int i = 0; i < 5; i++) {
        float t = TAU * i / 5;
        b.bolt(cc + vec3{.010f + cosf(t) * .054f, -.02f + sinf(t) * .054f, .108f}, 1, .005f);
      }
    }
    b.chrome();
    {
      b.hull({{-.215f, .338f, .020f, .040f},
              {-.190f, .338f, .034f, .068f},
              {-.100f, .338f, .037f, .082f},
              {.060f, .342f, .037f, .072f},
              {.150f, .345f, .034f, .058f},
              {.180f, .345f, .018f, .036f}},
             20, .72f, -.128f);
      b.m.st.param = 1;
      for (float x : {-.10f, .09f}) b.rev({x, .340f, -.162f}, {{.050f, 0}, {.046f, -.007f}, {0, -.009f}}, b.n(20));
    }
    // shotgun pipes on the right
    b.chrome();
    b.pipe({{.200f, .530f, .060f},
            {.270f, .520f, .110f},
            {.300f, .420f, .140f},
            {.210f, .300f, .160f},
            {.020f, .255f, .166f},
            {-.450f, .250f, .172f},
            {-.940f, .262f, .178f}},
           .0225f, .0265f, b.n(14), 6);
    b.pipe({{-.040f, .530f, .060f}, {.010f, .500f, .120f}, {-.030f, .400f, .152f}, {-.170f, .335f, .168f}, {-.480f, .325f, .174f}, {-.860f, .338f, .180f}},
           .0225f, .0265f, b.n(14), 6);
    b.m.st = S(0x0a0a0c, M_PLAIN, .9f);
    b.m.cyl({-.9405f, .262f, .178f}, {-.9415f, .262f, .178f}, .021f, .021f, b.n(12));
    b.m.cyl({-.8605f, .338f, .180f}, {-.8615f, .338f, .180f}, .021f, .021f, b.n(12));
    if (q) {
      b.st(0xc4c8cc, M_METAL, .2f, 1);
      for (int i = 0; i < 6; i++) {
        b.m.box({-.16f - i * .026f, .256f, .196f}, {.008f, .010f, .003f});
        b.m.box({-.27f - i * .026f, .332f, .200f}, {.008f, .010f, .003f});
      }
    }
    // tank, seat, fender, sissy bar
    b.paint();
    {
      const std::vector<vec4> tank = {{-.060f, .790f, .030f, .024f}, {-.030f, .800f, .058f, .044f}, {.050f, .824f, .096f, .070f}, {.160f, .846f, .126f, .084f},
                                      {.270f, .856f, .132f, .084f},  {.370f, .850f, .108f, .072f},  {.440f, .838f, .068f, .050f}, {.480f, .828f, .026f, .024f}};
      b.hull(tank, 26, .92f);
      b.decal(tank, .92f, {.060f, .826f}, {.445f, .840f}, .052f, BikeKit::tFlame, true);
    }
    b.chrome();
    b.hull(
        {{.020f, .884f, .016f, .012f}, {.100f, .918f, .026f, .012f}, {.250f, .936f, .032f, .012f}, {.360f, .922f, .024f, .012f}, {.410f, .905f, .012f, .010f}},
        10, .8f);
    if (q) {
      mat4 X = b.m.X;
      b.m.X = X * mTrans({.250f, .946f, 0}) * mQuat(qaxis({1, 0, 0}, -PI / 2));
      b.chrome();
      b.rev({0, 0, 0}, {{.030f, .012f}, {.040f, .008f}, {.042f, 0}}, b.n(20));
      b.m.st = S(0xece6d2, M_PLAIN, .3f, .06f);
      b.rev({0, 0, 0}, {{0, .010f}, {.032f, .010f}}, b.n(20));
      b.m.X = X;
    }
    b.st(0x241712, M_CLOTH, .6f);
    b.hull({{-.500f, .668f, .090f, .020f},
            {-.470f, .672f, .140f, .034f},
            {-.380f, .654f, .162f, .036f},
            {-.270f, .642f, .150f, .034f},
            {-.170f, .654f, .110f, .032f},
            {-.070f, .690f, .058f, .026f},
            {-.030f, .706f, .024f, .014f}},
           22, .75f);
    b.hull({{-.790f, .728f, .070f, .012f},
            {-.760f, .730f, .100f, .026f},
            {-.650f, .726f, .112f, .030f},
            {-.550f, .712f, .100f, .026f},
            {-.520f, .704f, .070f, .014f}},
           16, .7f);
    if (q == 2) {
      b.chrome();
      for (int i = 0; i < 12; i++)
        for (float z : {-1.f, 1.f}) {
          float x = lerp(-.460f, -.180f, i / 11.f), w = .158f - fabsf(x + .37f) * .22f;
          b.m.ball({x, .660f, z * w}, {.005f, .005f, .005f}, 6, 4);
        }
    }
    b.paint();
    b.skin(22, 10, [&](float u, float v) {
      float a = lerp(.62f, 3.02f, u), t = (v - .5f) * 2, w = .122f * smooth(-.03f, .10f, std::min(u, 1.02f - u)), r = .388f - .036f * powf(fabsf(t), 3.f);
      return ar + vec3{cosf(a) * r, sinf(a) * r, t * w};
    });
    b.chrome();
    for (float z : {-1.f, 1.f}) b.bar({-.42f, .52f, z * .118f}, {-.78f, .60f, z * .128f}, .010f, 8);
    b.pipe({{-.700f, .470f, -.135f},
            {-.780f, .800f, -.115f},
            {-.850f, 1.050f, -.080f},
            {-.868f, 1.110f, 0},
            {-.850f, 1.050f, .080f},
            {-.780f, .800f, .115f},
            {-.700f, .470f, .135f}},
           .0085f, .0085f, b.n(8), 5);
    b.st(0x241712, M_CLOTH, .6f);
    b.rbox({-.812f, .930f, 0}, {.016f, .078f, .072f}, .012f, .26f);
    b.m.st = S(0x9c1010, M_PLAIN, .15f, .10f);
    b.m.ball({-1.095f, .455f, 0}, {.018f, .022f, .044f}, b.n(12), b.n(8));
    b.chrome();
    if (q) b.m.ball({-1.082f, .456f, 0}, {.020f, .030f, .052f}, b.n(12), b.n(8));
    b.plate({-1.120f, .375f, 0}, -.18f);
    for (float z : {-1.f, 1.f}) b.blinker({-1.00f, .56f, z * .10f}, {-1.00f, .56f, z * .175f});
    // forward controls, oil tank, coils
    for (float z : {-1.f, 1.f}) {
      b.chrome();
      b.bar({.385f, .300f, z * .105f}, {.420f, .322f, z * .180f}, .009f, 8);
      b.rubber();
      b.bar({.420f, .322f, z * .180f}, {.420f, .322f, z * .285f}, .015f, 10);
      if (q) {
        b.chrome();
        b.pipe({{.40f, .31f, z * .15f}, {.455f, .365f, z * .165f}, {.505f, .425f, z * .185f}}, .007f, .006f, 6, 3);
        b.rubber();
        b.bar({.505f, .425f, z * .170f}, {.505f, .425f, z * .240f}, .009f, 8);
        b.steel();
        b.rbox({.375f, .300f, z * .112f}, {.022f, .028f, .006f}, .004f);
      }
    }
    b.paint();
    {
      const std::vector<vec4> oil = {{-.300f, .500f, .060f, .040f},
                                     {-.270f, .500f, .112f, .072f},
                                     {-.180f, .500f, .118f, .078f},
                                     {-.110f, .500f, .108f, .066f},
                                     {-.090f, .500f, .060f, .036f}};
      b.hull(oil, 18, .6f);
      b.decal(oil, .6f, {-.275f, .500f}, {-.105f, .500f}, .028f, BikeKit::tNight);
    }
    if (q) {
      b.dark();
      b.rbox({.170f, .710f, 0}, {.030f, .050f, .040f}, .010f);
    }
    {
      BikeKit &t = k[BP_STAND];
      t.chrome();
      t.pipe({{.120f, .210f, -.125f}, {.150f, .110f, -.175f}, {.165f, .018f, -.245f}}, .010f, .009f, t.n(8), 3);
      t.rbox({.180f, .010f, -.252f}, {.030f, .007f, .015f}, .003f);
    }
    {
      BikeKit &t = k[BP_HEADLAMP];
      t.m.st = S(0xfff2d8, M_GLOW, .5f, .55f);
      t.m.X = mTrans({.690f, .800f, 0}) * mQuat(qaxis({0, 1, 0}, PI / 2));
      t.rev({0, 0, 0}, {{0, .072f}, {.045f, .068f}, {.078f, .056f}}, t.n(24));
      t.m.X = mat4();
    }
    {
      BikeKit &t = k[BP_TAILLAMP];
      t.m.st = S(0xff2010, M_GLOW, .5f, .35f);
      t.m.ball({-1.098f, .455f, 0}, {.018f, .023f, .045f}, t.n(12), t.n(8));
    }
  }

