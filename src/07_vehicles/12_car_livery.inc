  void extras(Mesh &d) {  // what else the outline shows from far away
    MB m(&d);
    if (kind == VK_CAB) {
      m.st = S(0xf4f0e0, M_PLAIN, .4f);
      vec3 p = sh.roof(.16f, 0);
      m.box(p + vec3{0, .08f, 0}, {.055f, .07f, .19f}, 4);
    }
    if (kind == VK_POLICE) {
      vec3 p = sh.roof(.34f, 0);
      m.st = S(0xb0141c, M_PLAIN, .1f);
      m.box(p + vec3{0, .1f, -.3f}, {.1f, .06f, .26f}, 4);
      m.st = S(0x1838b0, M_PLAIN, .1f);
      m.box(p + vec3{0, .1f, .3f}, {.1f, .06f, .26f}, 4);
    }
    if (kind == VK_TRUCK) {
      m.st = S(0xf6f4ee, M_CARPAINT, .5f);
      m.bbox({-3.72f, 1.02f, -1.13f}, {1.12f, 3.16f, 1.13f});
      m.st = S(0x1a1b1d, M_PLAIN, .8f);
      m.bbox({-3.6f, .7f, -.45f}, {1.4f, 1.02f, .45f});
      for (float z : {-.95f, .95f}) m.box({s.axR, .44f, z}, {.38f, .4f, .2f});
    }
  }
  // What sets two of a kind apart: signwriting, adverts, stripes. Drawn over the body, one of up to four per vehicle.
  void sheetSign(Mesh &d, float x0, float x1, float h0, float h1, vec4 uv, int lr) {  // a print on the upper side of a van
    MB m(&d);
    m.st = S(0xffffff, M_SIGN, .4f);
    auto P = [&](float a, float b) {
      float x = lerp(x0, x1, lr > 0 ? a : 1 - a), h = lerp(h0, h1, b);
      vec3 p = sh.G(sh.sX(x, x, h), h);
      return vec3{p.x, p.y, (p.z + .005f) * lr};
    };
    for (int j = 0; j < 4; j++)
      for (int i = 0; i < 6; i++) {
        float a = i / 6.f, b = j / 4.f;
        m.quadUV(P(a, b), P(a + 1 / 6.f, b), P(a + 1 / 6.f, b + .25f), P(a, b + .25f),
                 {lerp(uv.x, uv.z, a), lerp(uv.y, uv.w, b), lerp(uv.x, uv.z, a + 1 / 6.f), lerp(uv.y, uv.w, b + .25f)});
      }
  }
  float scoopY(float x, float z) const { return .075f * smooth(1.05f, 1.25f, x) * sqrtf(std::max(0.f, 1 - powf(fabsf(z / .24f), 4))); }
  void livery(int i) {
    Mesh &d = o.livery[i];
    if (kind == VK_VAN)
      for (int q_ : {1, -1}) sheetSign(d, -2.35f, .20f, .10f, .86f, CarSigns::van[i], q_);
    if (kind == VK_TRUCK)
      for (int q_ : {1, -1}) {
        MB m(&d);
        m.st = S(0xffffff, M_SIGN, .45f);
        const Cuts X = cuts(-3.67f, 1.07f, .25f), Y = lin(1.08f, 3.10f, 6);
        vec4 u = CarSigns::truck[i];
        auto T = [&](float x) {
          float a = (x + 3.67f) / 4.74f;
          return lerp(u.x, u.z, q_ > 0 ? a : 1 - a);
        };
        auto V = [&](float y) { return lerp(u.y, u.w, (y - 1.08f) / 2.02f); };
        for (size_t a = 0; a + 1 < X.size(); a++)
          for (int b = 0; b < 6; b++) {
            float x0 = q_ > 0 ? X[a] : X[a + 1], x1 = q_ > 0 ? X[a + 1] : X[a];
            m.quadUV({x0, Y[b], 1.124f * q_}, {x1, Y[b], 1.124f * q_}, {x1, Y[b + 1], 1.124f * q_}, {x0, Y[b + 1], 1.124f * q_},
                     {T(x0), V(Y[b]), T(x1), V(Y[b + 1])});
          }
      }  // same grid as the panel under it, so that both bend alike
    if (kind == VK_BUS) {
      decal(d, sh.uOf(-.35f), .82f, 2.9f, .60f, CarSigns::busAd[i], -1, 0, {1, 1, 1}, .008f, 8);
      decal(d, sh.uOf(2.08f), .82f, 2.6f, .56f, CarSigns::busAd[(i + 1) % 4], 1, 0, {1, 1, 1}, .008f, 8);
      for (int q_ : {1, -1}) decal(d, sh.uOf(-4.35f), 1.06f, .95f, .20f, CarSigns::busNum, q_, 0, {1, 1, 1}, .008f);
    }
    if (kind == VK_CAB && i < 3) {
      MB m(&d);
      vec3 p = sh.roof(.68f, 0);
      m.st = trim;
      for (float x : {-.34f, .34f}) m.box(p + vec3{x, .02f, 0}, {.03f, .03f, .30f});
      m.st = S(0xb8bcc0, M_METAL, .35f, 0, .7f);
      for (int q_ : {1, -1}) {
        auto P = [&](float x, float y) { return p + vec3{x, .035f + y, (.17f - .32f * y) * q_}; };
        if (q_ > 0)
          m.quad(P(-.50f, 0), P(.50f, 0), P(.50f, .31f), P(-.50f, .31f));
        else
          m.quad(P(.50f, 0), P(-.50f, 0), P(-.50f, .31f), P(.50f, .31f));
        for (float x : {-.50f, .50f}) m.quad(p + vec3{x, .035f, 0}, P(x, 0), P(x, .31f), p + vec3{x, .345f, 0});
      }
      m.box(p + vec3{0, .35f, 0}, {.50f, .006f, .075f});
      for (int q_ : {1, -1})
        flag(m, mTrans(p + vec3{0, .19f, .1225f * q_}) * mQuat(qbasis({(float)q_, 0, 0}, norm(vec3{0, 1, -.32f * q_}))), .93f, .27f, CarSigns::cabAd[i], .06f);
    }
    if (kind == VK_MUSCLE && i < 2)
      both(d, [&](Pen &k) {
        k.m.st = S(0xffffff, M_CARPAINT, .32f);
        const Cuts Z{.045f, .13f, .215f};
        k.hy = 0;
        k.grid(
            cuts(.93f, 2.40f, .08f), Z,
            [&](float x, float z) {
              vec3 p = sh.top(x, z);
              p.y += .0035f + (x > 1.045f && x < 1.715f ? scoopY(x, z) + .001f : 0);
              return p;
            },
            0,
            [&](int a, int) {
              float x = .93f + a * (1.47f / 18);
              return x < 1.715f && x + 1.47f / 18 > 1.715f;
            });
        k.grid(cuts(0, 1, .12f), Z, [&](float s_, float z) {
          vec3 p = sh.roof(s_, z / sh.G(s_, 1).z);
          p.y += .004f;
          return p;
        });
      });
  }
  void build() {
    switch (kind) {
      case VK_CAB:
        cab();
        break;
      case VK_SEDAN:
        sedan();
        break;
      case VK_COMPACT:
        compact();
        break;
      case VK_SPORT:
        sport();
        break;
      case VK_MUSCLE:
        muscle();
        break;
      case VK_SUV:
        suv();
        break;
      case VK_LIMO:
        limo();
        break;
      case VK_POLICE:
        police();
        break;
      case VK_VAN:
        van();
        break;
      case VK_TRUCK:
        truck();
        break;
      default:
        bus();
    }
    if (hi)
      for (int i = 0; i < 4; i++) livery(i);
  }
};

