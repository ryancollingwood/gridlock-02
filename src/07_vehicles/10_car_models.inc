  // ---- one after the other ----
  void bigSedan(Finish bump, Finish frame, bool cage) {
    const CarDef &c = sh.d;
    bool lm = kind == VK_LIMO;
    float f = lm ? 1.41f : 0, r = lm ? -1.41f : 0;
    setHelm();
    hood(2.44f + f, 1.13f + (lm ? 1.50f : 0), c.bowF * .8f);
    trunk(-2.42f + r, -1.90f + (lm ? -1.37f : 0), c.bowR * .9f, .44f, c.yR + .012f);
    float yt = c.sh.back().y - .035f, w0 = .585f, w1 = yt, g1 = .40f, l0 = .425f, l1 = sh.uOf(2.30f + f), tE = sh.uOf(2.24f + f);
    fascia(o.body, false, 0, tE, c.yF + .006f, {{0, g1, w0, w1}, {l0, l1, w0, w1}}, paint);
    grille(0, g1, w0, w1, lm ? 0 : 2, lm ? 7 : 11, chrome);
    surround(o.body, false, 0, g1, w0, w1, lm ? .022f : .014f, chrome, lm ? .012f : .006f);
    headlamp(l0, l1, w0, w1, .085f, {{.50f, .655f, .060f}, {.64f, .655f, .060f}}, sh.uOf(2.47f + f), l1);
    float r0 = .46f, r1 = sh.L - sh.uOf(-2.40f + r), v0 = .62f, v1 = sh.sh(sh.L) - .065f, a = lerp(r0, r1, .34f), b = lerp(r0, r1, .62f);
    fascia(o.body, true, .445f, sh.L - sh.uOf(-2.30f + r), c.yR + .006f, {{r0, r1, v0, v1}}, paint);
    taillamp(r0, a, v0, v1, 2, 50);
    float va = lerp(v0, v1, .30f);
    taillamp(a, r1, va, v1, 0, 60);
    taillamp(a, b, v0, va, 0, 60);
    taillamp(b, r1, v0, va, 1, 60);
    bumper(false, .262f, c.yF, .40f, .285f, .355f, bump);
    bumper(true, .275f, c.yR, 0, 0, 0, bump);
    chin(false, .19f, .266f, trim);
    chin(true, .21f, .279f, trim);
    bumperStrip(false, .468f, lm ? .030f : .045f, .010f, lm ? chrome : trim);
    bumperStrip(true, .478f, lm ? .030f : .045f, .010f, lm ? chrome : trim);
    if (lm) return;
    side4(line(.955f, .965f), line(-.17f, -.19f), line(-.18f, -.20f), line(-.985f, -1.17f, .3f, .95f, .02f), 2.24f, -2.30f, paint);
    glasshouse({{{0, .055f, 0}, {2, -.145f, -.215f}, 0}, {{2, -.235f, -.285f}, {1, .30f, 0}, 1}}, .865f, .925f, frame, trim);
    seats({s.seat, {-.82f, .60f, 0}}, .62f);
    shelf(-1.12f, .925f, .80f);
    cockpit(1.02f, -1.14f, .985f, .84f, inner);
    underside(.20f, 2.4f, -2.45f, .80f);
    exhaust(-2.60f, .23f, .42f, .032f);
    engineBay(1.05f, 2.36f, .72f, .34f, .86f, 8, 0x1c4a86);
    boot(-2.40f, -1.70f, .70f, .42f, .93f);
    plates(.425f, .735f, VP_TRUNK, .026f);
    if (cage && hi) {
      MB m(&o.body);
      m.st = S(0x3a3c3e, M_METAL, .5f, 0, .4f);
      for (float z : {-.66f, 0.f, .66f}) m.cyl({-.36f, .5f, z}, {-.38f, 1.34f, z * .9f}, .012f, .012f, 6);
      m.cyl({-.36f, .96f, -.72f}, {-.36f, .96f, .72f}, .012f, .012f, 6);
      MB g(&o.pane[VP_GLASS_L]);
      g.st = pane;
      g.quad({-.37f, .98f, -.68f}, {-.37f, .98f, .68f}, {-.385f, 1.34f, .58f}, {-.385f, 1.34f, -.58f});
    }
  }
  void doorStrips(float y, float h, float x0, float x1, float x2, float x3, Finish f) {
    pair(o.part[VP_DOOR_FL], o.part[VP_DOOR_FR], [&](Pen &k) { strip(k, x1 + .03f, x0 - .03f, y, h, .014f, f); });
    pair(o.part[VP_DOOR_RL], o.part[VP_DOOR_RR], [&](Pen &k) {
      if (x3 < x2) strip(k, x3 + .03f, x2 - .03f, y, h, .014f, f);
    });
  }
  void cab() {
    seatF = S(0x1e2226, M_PLAIN, .45f);
    bigSedan(paint, trim, true);
    moulding(o.body, .99f, 1.15f, .50f, .045f, .014f, trim);
    doorStrips(.50f, .045f, .955f, -.17f, -.18f, -.985f, trim);
    mirrors(.80f, 1.02f, trim);
    antenna({1.35f, .945f, .78f}, .75f, {-.25f, 1, .05f});
    for (int q_ : {1, -1}) {
      decal(o.part[q_ > 0 ? VP_DOOR_FR : VP_DOOR_FL], sh.uOf(.42f), .665f, .56f, .235f, CarSigns::cabDoor, q_);
      if (hi) decal(o.part[q_ > 0 ? VP_DOOR_RR : VP_DOOR_RL], sh.uOf(-.55f), .69f, .26f, .12f, CarSigns::cabMedal, q_);
    }
    if (hi) {
      MB g(&o.part[VP_TRUNK]);
      flag(g, on(sh.L, .845f, .004f), .20f, .042f, CarSigns::badge[0]);
    }
    roofLamp(sh.roof(.16f, 0));
  }
  void roofLamp(vec3 p) {
    MB m(&o.body);
    m.st = trim;
    m.box(p + vec3{0, .008f, 0}, {.07f, .016f, .22f});
    m.st = S(0xf4f0e0, M_PLAIN, .4f);
    m.roundBox(p + vec3{0, .085f, 0}, {.055f, .068f, .19f}, .02f);
    for (int q_ : {1, -1})
      for (int e = 0; e < 2; e++) {
        mat4 X = mTrans(p + vec3{q_ * (e ? .0585f : .0565f), .085f, 0}) * mQuat(qbasis({0, 0, (float)-q_}, {0, 1, 0}));
        if (e) {
          MB l(&o.lit[LT_ROOF]);
          flag(l, X, .36f, .115f, CarSigns::cabRoof[0], .32f);
        } else
          flag(m, X, .36f, .115f, CarSigns::cabRoof[0], .02f);
      }
  }
  void police() {
    seatF = S(0x22262e, M_CLOTH, .7f);
    bigSedan(paint, trim, true);
    mirrors(.80f, 1.02f, trim);
    antenna({-1.98f, 1.01f, .30f}, .55f, {-.1f, 1, 0});
    antenna({-1.98f, 1.01f, -.35f}, .30f, {0, 1, 0});
    Finish blue = S(0x173a8a, M_METAL, .28f, 0, .0f);
    const float y = .535f;
    auto band = [&](Pen &k, float a, float b, float yy, float h) {
      k.m.st = blue;
      k.grid(cuts(a, b, .2f), {yy - h, yy + h}, [&](float x, float w) { return sh.side(x, w, .003f); });
    };
    for (float e : {0.f, 1.f}) {
      float yy = y - .055f * e, h = e > 0 ? .012f : .032f;
      pair(o.part[VP_DOOR_FL], o.part[VP_DOOR_FR], [&](Pen &k) { band(k, -.16f, .945f, yy, h); });
      pair(o.part[VP_DOOR_RL], o.part[VP_DOOR_RR], [&](Pen &k) { band(k, -1.0f, -.185f, yy, h); });
    }
    for (int q_ : {1, -1}) {
      decal(o.part[q_ > 0 ? VP_DOOR_FR : VP_DOOR_FL], sh.uOf(.40f), .725f, .84f, .30f, CarSigns::copDoor, q_);
      if (hi) decal(o.body, sh.L - (sh.L - sh.uOf(-1.95f)), .74f, .30f, .055f, CarSigns::copRear, q_);
    }
    {
      MB m(&o.part[VP_TRUNK]);
      flag(m, on(sh.L, .855f, .005f), .42f, .075f, CarSigns::copRear);
      MB h(&o.body);
      vec3 p = sh.roof(.82f, 0);
      if (hi) {
        mat4 X = mTrans(p + vec3{0, .005f, 0}) * mQuat(qmul(qbasis({0, 0, 1}, {1, .02f, 0}), qaxis({1, 0, 0}, 0)));
        flag(h, X, .52f, .22f, CarSigns::copRoof);
      }
    }
    {
      MB m(&o.body);
      vec3 p = sh.roof(.34f, 0) + vec3{0, .055f, 0};
      m.st = trim;
      for (float z : {-.42f, .42f}) m.box(p + vec3{0, -.045f, z}, {.05f, .035f, .03f});
      m.st = S(0x1c1e22, M_PLAIN, .4f);
      m.roundBox(p + vec3{0, .0f, 0}, {.115f, .022f, .56f}, .015f);
      for (float q_ : {-1.f, 1.f}) {
        m.st = S(q_ < 0 ? 0xb0141c : 0x1838b0, M_PLAIN, .08f);
        m.roundBox(p + vec3{0, .062f, q_ * .335f}, {.105f, .045f, .225f}, .02f);
        MB l(&o.lit[q_ < 0 ? LT_RED : LT_BLUE]);
        l.st = S(q_ < 0 ? 0xff1c14 : 0x2850ff, M_GLOW, .4f, .55f);
        l.roundBox(p + vec3{0, .062f, q_ * .335f}, {.108f, .048f, .228f}, .02f);
      }
      m.st = S(0xd8dce0, M_PLAIN, .1f);
      m.roundBox(p + vec3{0, .058f, 0}, {.10f, .038f, .10f}, .015f);
    }
    if (!hi) {
      MB m(&o.part[VP_BUMP_F]);
      m.st = S(0x101113, M_PLAIN, .5f);
      for (float z : {-.30f, .30f}) m.box({2.70f, .50f, z}, {.022f, .24f, .035f});
    }
    if (hi) {
      Pen k(&o.part[VP_BUMP_F]);
      k.m.st = S(0x101113, M_PLAIN, .5f);
      for (float z : {-.30f, .30f}) {
        k.m.roundBox({2.70f, .50f, z}, {.022f, .24f, .035f}, .012f);
        k.m.st = rubber;
        k.m.roundBox({2.724f, .52f, z}, {.012f, .19f, .025f}, .008f);
        k.m.st = S(0x101113, M_PLAIN, .5f);
      }
      k.m.tube({{2.70f, .66f, -.30f}, {2.70f, .66f, .30f}}, .022f, 8);
      k.m.tube({{2.70f, .40f, -.30f}, {2.70f, .40f, .30f}}, .022f, 8);
      Pen d(&o.body);
      d.m.st = chrome;
      vec3 p = sh.G(.035f, .30f) * vec3{1, 1, -1} + vec3{.03f, .02f, -.03f};
      d.m.cyl(p, p + vec3{0, .03f, -.09f}, .012f, .012f, 8);
      d.turn(p + vec3{-.03f, .06f, -.12f}, {1, 0, 0}, {{.02f, 0}, {.05f, .03f}, {.062f, .075f}, {.066f, .08f}, {.055f, .082f}, {.001f, .06f}}, 16);
    }
  }
  void limo() {
    seatF = S(0x4a4038, M_PLAIN, .5f);
    inner = S(0x5a4c40, M_CLOTH, .85f);
    bigSedan(paint, trim, false);
    const Edge a = line(2.475f, 2.485f), b = line(1.30f, 1.28f), c = line(-1.46f, -1.48f), d = line(-2.315f, -2.52f, .3f, .95f, .02f);
    side4(a, b, c, d, 3.65f, -3.71f, paint);
    both(o.body, [&](Pen &k) {
      k.m.st = paint;
      k.grid(
          cuts(-1.455f, 1.285f, step), rows(),
          [&](float x, float v) {
            float u = sh.uOf(x);
            return sh.tub(u, row(u, sh.d.yb, v));
          },
          3 | 8);
    });
    Finish keep = pane;
    if (hi) pane = S(0x141618, M_PANE, .06f, 0, .62f);
    glasshouse({{{0, .055f, 0}, {2, 1.325f, 1.225f}, 0},
                {{2, 1.20f, 1.13f}, {2, .02f, .01f}, -1},
                {{2, -.05f, -.06f}, {2, -1.42f, -1.40f}, -1},
                {{2, -1.52f, -1.50f}, {1, .30f, 0}, 1}},
               .865f, .925f, chrome, trim);
    pane = keep;
    seats({s.seat, {-2.16f, .60f, 0}}, .62f);
    shelf(-2.46f, .925f, .80f);
    cockpit(2.54f, -2.48f, .985f, .84f, inner);
    underside(.20f, 3.8f, -3.85f, .80f);
    exhaust(-4.01f, .23f, .42f, .032f, .22f, true);
    engineBay(2.60f, 3.76f, .72f, .34f, .86f, 8, 0x8a8c90);
    boot(-3.80f, -3.10f, .70f, .42f, .93f);
    plates(.425f, .735f, VP_TRUNK, .026f);
    mirrors(2.32f, 1.02f, paint);
    moulding(o.body, -1.44f, 1.27f, .47f, .03f, .012f, chrome);
    doorStrips(.47f, .03f, 2.475f, 1.30f, -1.46f, -2.31f, chrome);
    if (!hi) return;
    for (float x : {-.4f, .3f}) bench(o.body, {x, .56f, x < 0 ? .52f : -.52f}, .24f, seatF);
    MB m(&o.body);
    m.st = S(0x3a2416, M_WOOD, .4f);
    m.roundBox({.10f, .52f, .62f}, {.62f, .20f, .13f}, .03f);
    m.st = S(0x9ac0ff, M_GLOW, .4f, .02f);
    m.box({.10f, .735f, .55f}, {.60f, .006f, .006f});
    m.st = trim;
    m.bbox({1.05f, .27f, -.80f}, {1.10f, 1.02f, .80f});
    m.st = S(0x23262c, M_METAL, .1f, 0, .6f);
    for (float z = -.42f; z < .5f; z += .28f) m.cyl({-4.07f, .30f, z}, {-4.06f, .30f, z}, .001f, .001f, 3);
    {
      mat4 X = mTrans({-3.40f, 1.075f, 0});
      m.X = X;
      m.st = rubber;
      m.tube({{.14f, 0, 0}, {-.02f, .13f, 0}, {-.12f, .15f, 0}, {-.10f, .02f, 0}}, .006f, 6);
      m.X = mat4();
    }
  }
  void sedan() {
    const CarDef &c = sh.d;
    seatF = S(0x7a7062, M_CLOTH, .85f);
    inner = S(0x8a8070, M_CLOTH, .9f);
    handleF = S(0xffffff, M_CARPAINT, .32f);
    setHelm();
    hood(2.40f, 1.24f, c.bowF * .8f);
    trunk(-2.40f, -2.02f, c.bowR * .9f, .46f, c.yR + .012f);
    float w0 = .578f, w1 = .652f, l0 = .36f, l1 = sh.uOf(2.30f);
    fascia(o.body, false, 0, sh.uOf(2.22f), c.yF + .006f, {{0, .25f, w0 + .004f, w1 - .004f}, {l0, l1, w0, w1}}, paint);
    grille(0, .25f, w0 + .004f, w1 - .004f, 0, 3, S(0x4a4d50, M_PLAIN, .4f));
    surround(o.body, false, 0, .25f, w0 + .004f, w1 - .004f, .010f, chrome);
    headlamp(l0, l1, w0, w1, .085f, {{.45f, .615f, .040f}, {.57f, .615f, .040f}}, sh.uOf(2.44f), l1);
    float r0 = .42f, r1 = sh.L - sh.uOf(-2.34f), v0 = .655f, v1 = sh.sh(sh.L) - .075f, a = lerp(r0, r1, .42f);
    fascia(o.body, true, .40f, sh.L - sh.uOf(-2.26f), c.yR + .006f, {{r0, r1, v0, v1}}, paint);
    taillamp(r0, a, v0, lerp(v0, v1, .42f), 2, 0);
    taillamp(r0, a, lerp(v0, v1, .44f), v1, 0, 40);
    taillamp(a + .004f, r1, v0, v1, 0, 40);
    taillamp(a + .014f, r1 - .012f, v0 + .008f, lerp(v0, v1, .30f), 1, 0);
    bumper(false, .255f, c.yF, .56f, .275f, .36f, paint);
    bumper(true, .27f, c.yR, 0, 0, 0, paint);
    chin(false, .185f, .259f, trim);
    chin(true, .205f, .274f, trim);
    bumperStrip(false, .462f, .034f, .008f, paint);
    bumperStrip(true, .478f, .034f, .008f, paint);
    side4(line(1.03f, 1.045f), line(-.12f, -.15f), line(-.13f, -.16f), line(-.985f, -1.19f, .3f, .95f, .03f), 2.22f, -2.26f, paint);
    glasshouse({{{0, .055f, 0}, {2, -.105f, -.175f}, 0}, {{2, -.195f, -.245f}, {1, .34f, 0}, 1}}, .865f, .925f, trim, trim);
    seats({s.seat, {-.82f, .60f, 0}}, .62f);
    shelf(-1.14f, .955f, .80f);
    cockpit(1.12f, -1.16f, .965f, .84f, inner);
    underside(.20f, 2.4f, -2.45f, .80f);
    exhaust(-2.60f, .23f, .42f, .030f);
    engineBay(1.16f, 2.32f, .72f, .34f, .82f, 6, 0x8a8c90);
    boot(-2.40f, -1.80f, .70f, .42f, .95f);
    plates(.44f, .765f, VP_TRUNK);
    mirrors(.90f, 1.005f, paint);
    doorStrips(.49f, .05f, 1.03f, -.12f, -.13f, -.985f, paint);
    moulding(o.body, 1.06f, 1.15f, .49f, .05f, .014f, paint);
    antenna({-2.0f, 1.02f, .62f}, .6f, {-.3f, 1, 0});
    if (hi) {
      MB g(&o.part[VP_TRUNK]);
      flag(g, on(sh.L - .30f, .87f, .006f), .24f, .050f, CarSigns::badge[1]);
    }
  }
  void compact() {
    const CarDef &c = sh.d;
    hasLid[1] = false;
    seatF = S(0x3a4450, M_CLOTH, .85f);
    inner = S(0x5a5f66, M_CLOTH, .9f);
    setHelm(.44f, .30f);
    hood(1.74f, 1.03f, c.bowF * .8f);
    float w0 = .548f, w1 = .655f, l0 = .33f, l1 = sh.uOf(1.64f);
    fascia(o.body, false, 0, sh.uOf(1.57f), c.yF + .006f, {{0, .24f, w0 + .035f, w1 - .02f}, {l0, l1, w0, w1}}, paint);
    grille(0, .24f, w0 + .035f, w1 - .02f, 0, 2, trim);
    headlamp(l0, l1, w0, w1, .08f, {{.44f, .60f, .050f}}, sh.uOf(1.765f), l1);
    float r1 = sh.L - sh.uOf(-1.66f), r0 = .50f, v0 = .60f, v1 = sh.sh(sh.L) - .05f;
    fascia(o.body, true, .485f, sh.L - sh.uOf(-1.58f), c.yR + .006f, {{r0, r1, v0, v1}}, paint);
    taillamp(r0, r1, lerp(v0, v1, .60f), v1, 0, 40);
    taillamp(r0, r1, lerp(v0, v1, .34f), lerp(v0, v1, .58f), 1, 40);
    taillamp(r0, lerp(r0, r1, .5f), v0, lerp(v0, v1, .32f), 2, 0);
    taillamp(lerp(r0, r1, .5f), r1, v0, lerp(v0, v1, .32f), 0, 0);
    Finish b = S(0x2a2c2f, M_PLAIN, .7f);
    bumper(false, .225f, c.yF, .50f, .25f, .33f, b);
    bumper(true, .235f, c.yR, 0, 0, 0, b);
    chin(false, .165f, .229f, trim);
    chin(true, .18f, .239f, trim);
    bumperStrip(false, .445f, .030f, .008f, b);
    bumperStrip(true, .465f, .030f, .008f, b);
    const Edge a = line(.865f, .875f), d = line(-.40f, -.42f);
    wing(o.body, .87f, 1.57f, a, false);
    wing(o.body, -1.58f, -.415f, d, true);
    arches(paint);
    door(0, d, a, inner, -.24f, .775f);
    o.pivot[VP_DOOR_FL] = {.87f, .6f, -.80f};
    o.pivot[VP_DOOR_FR] = {.87f, .6f, .80f};
    glasshouse({{{0, .05f, 0}, {2, -.38f, -.43f}, 0}, {{2, -.455f, -.49f}, {1, .17f, 0}, -1}}, .865f, .925f, trim, trim, false);
    tailgate(.485f, c.yR + .012f);
    seats({s.seat, {-.78f, .58f, 0}}, .54f);
    if (hi) {
      MB m(&o.body);
      m.st = S(0x26282c, M_CLOTH, .95f);
      m.bbox({-1.70f, .82f, -.68f}, {-1.08f, .835f, .68f});
      m.bbox({-1.12f, .25f, -.68f}, {-1.08f, .82f, .68f});
    }
    cockpit(.96f, -1.12f, .955f, .73f, inner, .24f);
    underside(.18f, 1.75f, -1.75f, .68f);
    exhaust(-1.92f, .21f, .40f, .024f);
    engineBay(.98f, 1.66f, .60f, .32f, .80f, 4, 0x2a2c2e);
    plates(.425f, .70f, VP_TRUNK);
    mirrors(.74f, .985f, trim, {.05f, .055f, .085f});
    doorStrips(.47f, .04f, .865f, -.40f, 0, 0, trim);
    moulding(o.body, -.84f, -.43f, .47f, .04f, .014f, trim);
    antenna(sh.roof(.10f, 0), .45f, {-1.2f, 1, 0});
    if (hi) {
      MB g(&o.part[VP_TRUNK]);
      flag(g, on(sh.L - .30f, .86f, .006f), .20f, .042f, CarSigns::badge[2]);
      Pen k(&o.part[VP_TRUNK]);
      vec3 p = sh.screen(true, .05f, .02f), q_ = sh.screen(true, .55f, .14f);
      k.m.st = rubber;
      k.bar(p + vec3{-.02f, .01f, 0}, q_ + vec3{-.018f, .01f, 0}, .005f, .006f);
    }
  }
  void sport() {
    const CarDef &c = sh.d;
    seatF = S(0xa8875c, M_PLAIN, .5f);
    inner = S(0x3a3430, M_PLAIN, .6f);
    handleF = S(0x101113, M_PLAIN, .4f);
    setHelm(.50f, .27f);
    o.helmTilt = .36f;
    o.helmR = .172f;
    hood(1.86f, 1.165f, c.bowF * .9f);
    float w0 = .372f, w1 = .432f, l0 = .50f, l1 = sh.uOf(1.72f);
    fascia(o.body, false, 0, sh.uOf(1.60f), c.yF + .005f, {{l0, l1, w0, w1}}, paint);
    headlamp(l0, l1, w0, w1, .07f, {{.58f, .402f, .026f}, {.67f, .404f, .026f}, {.76f, .406f, .024f}}, sh.uOf(1.80f), l1, S(0x1a1c1f, M_PLAIN, .3f));
    bumper(false, .125f, c.yF, .62f, .165f, .285f, paint, .008f);
    if (hi)
      both(o.part[VP_BUMP_F], [&](Pen &k) {
        k.m.st = S(0x101113, M_PLAIN, .45f);
        k.grid(cuts(0, sh.uOf(1.80f), step), {0, 1, 2}, [&](float t, float v) {
          vec3 p = F(t, .13f, -.012f), n_ = F(t, .13f, -.05f) - p;
          return v < 1 ? p + n_ * v + vec3{0, -.012f, 0} : p + n_ * (2 - v) + vec3{0, -.022f, 0};
        });
      });
    const Edge a = line(.90f, .985f), d = line(-.52f, -.50f);
    wing(o.body, .96f, 1.60f, a, false);
    wing(o.body, -1.75f, -.505f, d, true);
    arches(S(0x141517, M_PLAIN, .5f));
    door(0, d, a, inner, -.36f, .625f);
    o.pivot[VP_DOOR_FL] = {.95f, .5f, -.87f};
    o.pivot[VP_DOOR_FR] = {.95f, .5f, .87f};
    glasshouse({{{0, .05f, 0}, {2, -.44f, -.40f}, 0}}, .84f, .90f, trim, trim);
    trunk(-1.92f, -1.62f, c.bowR * .9f, 0, 0);
    // black tail panel with round lamps, spoiler on posts, diffuser and four pipes
    fascia(o.body, true, 0, sh.L - sh.uOf(-1.75f), c.yR + .005f, {}, paint);
    both(o.body, [&](Pen &k) {
      k.m.st = S(0x0c0d0f, M_PLAIN, .3f);
      k.grid(cuts(0, .80f, step), {.575f, .735f}, [&](float t, float w) { return B(t, w, -.003f); });
    });
    for (float t : {.46f, .66f}) roundTail(t, .655f, .066f, t < .5f);
    o.tail = B(.6f, .655f);
    bumper(true, .19f, c.yR, .56f, .22f, .36f, paint, .008f);
    if (hi)
      both(o.part[VP_BUMP_R], [&](Pen &k) {
        k.m.st = trim;
        for (float t : {.12f, .30f, .48f}) k.m.bbox({-2.20f, .20f, t - .004f}, {-2.02f, .37f, t + .004f});
      });
    if (hi)
      for (float z : {-.13f, -.045f, .045f, .13f}) exhaust(-2.225f, .30f, z, .036f, .16f);
    {
      Pen k(&o.part[VP_TRUNK]);
      k.m.st = paint;
      k.hy = .9f;
      float x = -1.98f, y = 1.045f;
      k.grid(lin(-.86f, .86f, n(12)), {0, 1, 2, 3, 4, 5, 6}, [&](float z, float v) {
        static const vec2 pr[] = {{.17f, -.004f}, {.14f, .022f}, {0, .040f}, {-.17f, .058f}, {-.175f, .040f}, {0, .002f}, {.17f, -.004f}};
        float a_ = clampf(v, 0, 6);
        int i = std::min(5, (int)a_);
        vec2 p = pr[i] + (pr[i + 1] - pr[i]) * (a_ - i);
        return vec3{x + p.x - .06f * (z * z), y + p.y - .02f * z * z, z};
      });
      for (float q_ : {-1.f, 1.f}) {
        k.m.st = paint;
        Ring r[] = {{{x + .05f, y - .20f, q_ * .60f}, {.15f, 0, 0}, {0, 0, .022f}, k.m.st.col, k.m.st.mat, k.m.st.rough},
                    {{x + .02f, y - .08f, q_ * .585f}, {.10f, 0, 0}, {0, 0, .015f}, k.m.st.col, k.m.st.mat, k.m.st.rough},
                    {{x - .01f, y + .025f, q_ * .575f}, {.10f, 0, 0}, {0, 0, .015f}, k.m.st.col, k.m.st.mat, k.m.st.rough}};
        k.m.loft(r, 3, 12, true, .8f);
        k.m.roundBox({x - .055f, y + .008f, q_ * .865f}, {.175f, .048f, .010f}, .008f);
      }
    }
    // louvres over the engine and the big side intakes
    {
      Pen k(&o.body);
      k.m.st = S(0x0d0e10, M_PLAIN, .4f);
      if (hi)
        for (int i = 0; i < 7; i++) {
          float h = .12f + i * .115f;
          k.grid(lin(-.86f, .86f, 6), {0, 1}, [&](float b, float v) {
            vec3 p = sh.screen(true, b, h + v * .085f), q_ = sh.screen(true, b, h + .1f);
            vec3 up = norm(vec3{-(q_.y - p.y), 0, 0} + vec3{0, .9f, 0});
            return p + up * (.012f + (1 - v) * .035f);
          });
        }
    }
    both(o.body, [&](Pen &k) {
      auto P = [&](float x, float w, float dp) {
        vec3 p = sh.side(x, w);
        p.z -= dp;
        return p;
      };
      k.m.st = S(0x0a0b0c, M_PLAIN, .7f);
      k.grid(lin(-.80f, -.555f, 3), lin(0, 1, 3), [&](float x, float v) {
        float t = (x + .80f) / .245f;
        return P(x, lerp(.36f + .06f * (1 - t), .60f - .03f * (1 - t), v), -.004f);
      });
      if (!hi) return;
      k.m.st = paint;
      for (float w : {.42f, .48f, .54f})
        k.grid(lin(-.80f, -.555f, 3), {0, 1}, [&](float x, float v) {
          vec3 p = P(x, w + .012f * v, 0);
          p.z += v > .5f ? .016f : .004f;
          return p;
        });
      k.m.st = trim;
      k.grid(cuts(-1.1f, .86f, .25f), {0, 1, 2}, [&](float x, float v) { return P(x, .285f + .014f * v, v == 1 ? -.009f : -.001f); });
    });
    if (hi)
      for (float z : {s.seat.z, -s.seat.z}) seat(o.body, {s.seat.x, s.seat.y - .10f, z}, .235f, seatF, .42f, .29f);
    if (hi) {
      MB m(&o.body);
      m.st = S(0x1a1a1c, M_CLOTH, .9f);
      m.bbox({-.58f, .2f, -.74f}, {-.53f, .76f, .74f});
      m.bbox({-.60f, .76f, -.50f}, {-.55f, .96f, .50f});
      m.st = S(0x3a3c3e, M_METAL, .4f, 0, .5f);
      m.roundBox({-1.05f, .62f, 0}, {.36f, .16f, .30f}, .04f);
      m.st = S(0xb8201c, M_PLAIN, .35f);
      for (float z : {-.2f, .2f}) m.roundBox({-1.05f, .79f, z}, {.32f, .035f, .07f}, .02f);
    }
    cockpit(1.12f, -.55f, .735f, .74f, inner, .20f);
    underside(.135f, 1.95f, -1.95f, .74f);
    engineBay(1.05f, 1.80f, .52f, .22f, .52f, 0, 0x2a2c2e);
    plates(.31f, .45f, VP_BUMP_R, .016f, .016f);
    mirrors(.74f, .835f, paint, {.055f, .05f, .10f});
    if (hi) {
      MB g(&o.body);
      flag(g, on(sh.L, .765f, .006f), .26f, .055f, CarSigns::badge[3]);
    }
  }
  void roundTail(float t, float w, float r, bool rev) {  // round lamp in a dark ring
    both(o.body, [&](Pen &k) {
      vec3 p = B(t, w, -.004f);
      if (!hi) {
        k.m.st = S(0x9a1016, M_PLAIN, .12f);
        k.turn(p, {-1, 0, 0}, {{r, 0}, {.001f, .012f}}, 8);
        return;
      }
      k.m.st = S(0x2a2c30, M_METAL, .3f, 0, .7f);
      k.turn(p, {-1, 0, 0}, {{r * 1.14f, -.004f}, {r * 1.12f, .010f}, {r, .010f}, {r, 0}}, 20);
      k.m.st = S(0x9a1016, M_PLAIN, .10f);
      k.turn(p, {-1, 0, 0}, {{r, .003f}, {r * .7f, .014f}, {r * .42f, .018f}}, 20);
      k.m.st = rev ? S(0xc9ced0, M_PLAIN, .10f) : S(0xc46a12, M_PLAIN, .10f);
      k.turn(p, {-1, 0, 0}, {{r * .42f, .018f}, {.001f, .022f}}, 14);
    });
    auto lit = [&](Mesh &a, Mesh &b, unsigned c, float e, float r0, float r1) {
      pair(a, b, [&](Pen &k) {
        k.m.st = S(c, M_GLOW, .5f, e);
        k.turn(B(t, w, -.024f), {-1, 0, 0}, {{r0, 0}, {r1, .004f}}, 16);
      });
    };
    lit(o.lit[LT_TAIL], o.lit[LT_TAIL], 0xa80f12, 0, r * .95f, r * .44f);
    lit(o.lit[LT_BRAKE], o.lit[LT_BRAKE], 0xff2214, .28f, r * .95f, r * .44f);
    if (rev)
      lit(o.lit[LT_REV], o.lit[LT_REV], 0xf4f8ff, .25f, r * .42f, .001f);
    else
      lit(o.lit[LT_IND_L], o.lit[LT_IND_R], 0xff9a1e, .3f, r * .42f, .001f);
  }
  void muscle() {
    const CarDef &c = sh.d;
    seatF = S(0x17181a, M_PLAIN, .5f);
    inner = S(0x1c1d20, M_PLAIN, .6f);
    handleF = chrome;
    setHelm(.50f, .28f);
    hood(2.36f, .74f, c.bowF * .8f);
    trunk(-2.36f, -2.12f, c.bowR * .5f, .0f, 0);
    float w0 = .575f, w1 = .725f;
    fascia(o.body, false, 0, sh.uOf(2.20f), c.yF + .004f, {{0, .80f, w0, w1}}, paint);
    grille(0, .80f, w0, w1, 0, 9, S(0x2c2e31, M_METAL, .4f, 0, .4f), .07f);
    surround(o.body, false, 0, .80f, w0, w1, .012f, chrome);
    pair(o.part[VP_LAMP_L], o.part[VP_LAMP_R], [&](Pen &k) {
      for (float t : {.52f, .69f}) {
        vec3 p = F(t, .65f, .012f);
        k.m.st = chrome;
        k.turn(p, {1, 0, 0}, {{.078f, -.05f}, {.080f, .012f}, {.070f, .014f}, {.066f, .0f}}, 20);
        k.m.st = S(0xf2f4f6, M_METAL, .14f, 0, .55f);
        if (hi) {
          k.turn(p, {1, 0, 0}, {{.012f, -.06f}, {.045f, -.045f}, {.066f, .0f}}, 16);
          k.m.st = S(0xffffff, M_PLAIN, .1f);
          k.m.ball(p - vec3{.04f, 0, 0}, {.014f, .012f, .012f}, 8, 5);
        } else
          k.turn(p, {1, 0, 0}, {{.066f, 0}, {.001f, .004f}}, 10);
      }
    });
    if (hi)
      pair(o.pane[VP_LAMP_L], o.pane[VP_LAMP_R], [&](Pen &k) {
        k.m.st = S(0xc8d2d6, M_PANE, .05f, 0, .02f);
        for (float t : {.52f, .69f}) k.turn(F(t, .65f, .012f), {1, 0, 0}, {{.066f, .004f}, {.045f, .013f}, {.001f, .018f}}, 16);
      });
    pair(o.lit[LT_HEAD_L], o.lit[LT_HEAD_R], [&](Pen &k) {
      k.m.st = S(0xfff0d0, M_GLOW, .5f, .5f);
      for (float t : {.52f, .69f}) k.turn(F(t, .65f, .0f), {1, 0, 0}, {{.062f, .010f}, {.001f, .012f}}, 14);
    });
    o.head = F(.60f, .65f);
    pair(o.lit[LT_IND_L], o.lit[LT_IND_R], [&](Pen &k) {
      k.m.st = S(0xff9a1e, M_GLOW, .5f, .3f);
      k.grid({.50f, .66f}, {.315f, .355f}, [&](float t, float w) { return F(t, w, -.014f); });
    });
    if (hi)
      both(o.body, [&](Pen &k) {
        k.m.st = S(0xb86a18, M_PLAIN, .15f);
        k.grid({.50f, .58f, .66f}, {.315f, .355f}, [&](float t, float w) { return F(t, w, -.008f); });
        k.m.st = S(0xa02a1c, M_PLAIN, .15f);
        k.grid({-2.18f, -2.10f}, {.60f, .635f}, [&](float x, float w) { return sh.side(x, w, .006f); });
      });
    both(o.body, [&](Pen &k) {
      float te = sh.uOf(c.axF + c.ra);
      k.m.st = paint;
      k.grid(cuts(0, te, step), {.20f, .29f, .375f}, [&](float t, float w) { return F(t, w); });
      float tr = sh.L - sh.uOf(c.axR - c.ra);
      k.grid(cuts(0, tr, step), {.22f, .30f, .385f}, [&](float t, float w) { return B(t, w); });
    });
    bumper(false, .37f, c.yF, 0, 0, 0, chrome, .030f);
    bumper(true, .38f, c.yR, 0, 0, 0, chrome, .030f);
    fascia(o.body, true, 0, sh.L - sh.uOf(-2.20f), c.yR + .004f, {{0, .84f, .59f, .77f}}, paint);
    both(o.body, [&](Pen &k) {
      k.m.st = S(0x111214, M_PLAIN, .4f);
      k.grid(cuts(0, .84f, step), {.59f, .77f}, [&](float t, float w) { return B(t, w, .012f); });
    });
    for (int i = 0; i < 3; i++) taillamp(.30f + i * .17f, .455f + i * .17f, .62f, .745f, i == 0 ? 0 : i == 1 ? 0 : 0, 50);
    taillamp(.655f, .78f, .625f, .650f, 1, 0);
    taillamp(.21f, .275f, .64f, .72f, 2, 0);
    surround(o.body, true, 0, .84f, .59f, .77f, .010f, chrome);
    const Edge a = line(.60f, .605f), d = line(-.70f, -.74f);
    wing(o.body, .60f, 2.20f, a, false);
    wing(o.body, -2.20f, -.735f, d, true);
    arches(paint);
    door(0, d, a, inner, -.55f, .735f);
    o.pivot[VP_DOOR_FL] = {.60f, .55f, -.90f};
    o.pivot[VP_DOOR_FR] = {.60f, .55f, .90f};
    glasshouse({{{0, .045f, 0}, {2, -.71f, -.68f}, 0}, {{2, -.75f, -.71f}, {2, -1.40f, -.90f}, -1}}, .87f, .92f, chrome, trim);
    {
      Pen k(&o.part[VP_HOOD]);
      k.m.st = paint;
      k.hy = .8f;
      k.grid(lin(1.05f, 1.72f, n(7)), lin(-1, 1, n(12)), [&](float x, float b) {
        vec3 p = sh.top(x, b * .24f);
        p.y += scoopY(x, p.z) + .001f;
        return p;
      });
      k.m.st = dark;
      k.grid(lin(-1, 1, n(8)), {0, 1}, [&](float b, float v) {
        float z = b * .24f;
        vec3 p = sh.top(1.715f, z);
        p.y += v * .072f * powf(std::max(0.f, 1 - powf(fabsf(b), 4)), .5f);
        return p;
      });
    }
    {
      Pen k(&o.part[VP_TRUNK]);
      k.m.st = paint;
      k.hy = .85f;
      k.grid(lin(-.86f, .86f, n(12)), {0, 1, 2, 3}, [&](float z, float v) {
        static const vec2 pr[] = {{.12f, .001f}, {.02f, .035f}, {-.05f, .060f}, {-.055f, .0f}};
        int i = std::min(2, (int)v);
        vec2 p = pr[i] + (pr[i + 1] - pr[i]) * (v - i);
        vec3 q_ = sh.top(-2.33f + .02f * z * z + std::max(-.02f, p.x), z);
        return vec3{-2.33f + p.x + .10f * powf(fabsf(z), 3), q_.y + p.y, z};
      });
    }
    seats({s.seat, {-.95f, .54f, 0}}, .56f);
    shelf(-1.22f, .86f, .74f);
    cockpit(.66f, -1.24f, .895f, .80f, inner, .25f);
    underside(.195f, 2.2f, -2.25f, .78f);
    exhaust(-2.45f, .245f, .46f, .034f, .3f, true);
    engineBay(.72f, 2.22f, .70f, .32f, .80f, 8, 0xe06a1a);
    boot(-2.30f, -2.05f, .68f, .40f, .86f);
    plates(.455f, .465f, VP_BUMP_R, .036f, .036f);
    mirrors(.42f, .945f, chrome, {.045f, .045f, .07f});
    if (hi) {
      MB g(&o.body);
      flag(g, on(sh.L, .815f, .006f), .24f, .05f, CarSigns::badge[4]);
    }
  }
  void suv() {
    const CarDef &c = sh.d;
    hasLid[1] = false;
    seatF = S(0x8a7a62, M_PLAIN, .55f);
    inner = S(0x7a6e5e, M_PLAIN, .7f);
    setHelm(.46f, .32f);
    hood(2.36f, 1.17f, c.bowF * .8f);
    Finish clad = S(0x4a4d50, M_PLAIN, .6f);
    float w0 = .735f, w1 = .915f, l0 = .54f, l1 = sh.uOf(2.24f);
    fascia(o.body, false, 0, sh.uOf(2.16f), c.yF + .006f, {{0, .50f, w0, w1 + .01f}, {l0, l1, w0 + .02f, w1}}, paint);
    grille(0, .50f, w0, w1 + .01f, 0, 4, chrome, .07f);
    surround(o.body, false, 0, .50f, w0, w1 + .01f, .022f, chrome, .012f);
    headlamp(l0, l1, w0 + .02f, w1, .09f, {{.65f, .835f, .066f}}, sh.uOf(2.40f), l1);
    float r0 = .80f, r1 = sh.L - sh.uOf(-2.27f), v0 = .74f, v1 = 1.07f;
    fascia(o.body, true, .785f, sh.L - sh.uOf(-2.18f), c.yR + .006f, {{r0, r1, v0, v1}}, paint);
    taillamp(r0, r1, .86f, v1, 0, 40);
    taillamp(r0, r1, .80f, .855f, 1, 0);
    taillamp(r0, r1, v0, .795f, 2, 0);
    bumper(false, .38f, c.yF, .55f, .45f, .55f, clad, .014f);
    bumper(true, .40f, c.yR, 0, 0, 0, clad, .014f);
    side4(line(.985f, .995f), line(-.07f, -.08f), line(-.08f, -.09f), line(-.985f, -1.10f, .5f, 1.1f, .01f), 2.16f, -2.18f, clad);
    glasshouse({{{0, .06f, 0}, {2, -.035f, -.095f}, 0}, {{2, -.125f, -.165f}, {2, -1.06f, -1.02f}, 1}, {{2, -1.16f, -1.12f}, {1, .13f, 0}, -1}}, .86f, .92f,
               trim, trim, false);
    tailgate(.785f, c.yR + .012f, .08f);
    seats({s.seat, {-.72f, .90f, 0}, {-1.62f, .92f, 0}}, .64f);
    cockpit(1.08f, -2.30f, 1.17f, .88f, inner, .48f);
    underside(.36f, 2.25f, -2.3f, .84f);
    exhaust(-2.40f, .40f, .55f, .034f);
    engineBay(1.12f, 2.28f, .74f, .48f, 1.08f, 8, 0x3a3c40);
    plates(.585f, .585f, VP_BUMP_R, .022f, .022f);
    mirrors(.80f, 1.24f, trim, {.06f, .085f, .11f});
    doorStrips(.62f, .10f, .985f, -.07f, -.08f, -.985f, clad);
    moulding(o.body, -2.17f, -1.98f, .62f, .10f, .014f, clad);
    antenna({1.30f, 1.13f, .86f}, .70f, {-.3f, 1, 0});
    if (!hi) {
      MB m(&o.body);
      m.st = trim;
      for (float q_ : {-1.f, 1.f}) {
        vec3 a = sh.roof(.12f, q_ * .86f), b = sh.roof(.9f, q_ * .86f);
        m.box((a + b) * .5f + vec3{0, .05f, 0}, {(a.x - b.x) * .5f, .015f, .015f});
      }
      return;
    }
    Pen k(&o.body);
    k.m.st = trim;
    for (float q_ : {-1.f, 1.f}) {
      std::vector<vec3> r;
      for (int i = 0; i <= 6; i++) {
        vec3 p = sh.roof(.10f + i * .135f, q_ * .86f);
        p.y += i == 0 || i == 6 ? .0f : .055f;
        r.push_back(p);
      }
      k.m.tube(r, .014f, 6);
    }
    for (float a : {.35f, .68f}) {
      vec3 p = sh.roof(a, .86f), m_ = sh.roof(a, 0);
      k.bar({p.x, m_.y + .035f, -p.z}, {p.x, m_.y + .035f, p.z}, .025f, .010f, {0, 1, 0});
    }
    MB g(&o.part[VP_TRUNK]);
    flag(g, on(sh.L - .45f, .94f, .006f), .36f, .075f, CarSigns::badge[5]);
    MB st(&o.body);
    st.st = S(0x1a1c1e, M_PLAIN, .7f);
    for (float q_ : {-1.f, 1.f}) st.roundBox({.0f, .38f, q_ * 1.0f}, {.92f, .018f, .06f}, .012f);
  }
