  // ---- shared assemblies ----
  void side4(const Edge &a, const Edge &b, const Edge &c, const Edge &d_, float xNose, float xTail, Finish rockerF) {  // wings, four doors, arches and sills
    wing(o.body, a(.9f), xNose, a, false);
    wing(o.body, xTail, d_(.9f), d_, true);
    arches(rockerF);
    door(0, b, a, inner, b(.8f) + .16f, sh.sh(sh.uOf(b(.8f))) - .155f);
    if (d_ != nullptr && c != nullptr) door(1, d_, c, inner, d_(.8f) + .15f, sh.sh(sh.uOf(d_(.8f))) - .150f);
    o.pivot[VP_DOOR_FL] = {a(.6f), .6f, -sh.side(a(.6f), .6f).z + .03f};
    o.pivot[VP_DOOR_FR] = o.pivot[VP_DOOR_FL] * vec3{1, 1, -1};
    o.pivot[VP_DOOR_RL] = {c ? c(.6f) : 0, .6f, -sh.side(c ? c(.6f) : 0, .6f).z + .03f};
    o.pivot[VP_DOOR_RR] = o.pivot[VP_DOOR_RL] * vec3{1, 1, -1};
  }
  void arches(Finish rockerF) {
    lipAndWell(o.body, false);
    if (sh.d.axR > -8) lipAndWell(o.body, true);
    rocker(o.body, rockerF);
  }
  void hood(float xCorner, float xBase, float bow) {  // front lid and the cowl behind it
    Pen k(&o.part[VP_HOOD]);
    k.m.st = paint;
    k.hy = 0;
    auto f = lid(false, xCorner, xBase, bow, .004f);
    k.grid(lin(0, 1, std::max(n(8), (int)((xCorner - xBase) / step))), lin(-1, 1, n(14)), f, hi ? 15 : 0);
    if (hi) {
      k.in = true;
      k.m.st = S(paint.col * .3f, M_PLAIN, .8f);
      k.grid(lin(.05f, .95f, 8), lin(-.80f, .80f, 12), [&](float a, float b) {
        vec3 p = f(a, b);
        p.y -= .034f;
        return p;
      });
    }
    o.pivot[VP_HOOD] = {xBase, sh.topY(xBase, 0) - .02f, 0};
    Pen c(&o.body);
    c.hy = 0;
    c.m.st = S(0x101112, M_PLAIN, .8f);
    float zc = lidZ(xBase);
    c.grid({0, .5f, 1}, lin(-1, 1, n(10)), [&](float a, float b) {
      float q_ = 1 - powf(fabsf(b), 2.4f), x0 = xBase + bow * q_, x1 = sh.screen(false, b, 0).x + .012f;
      vec3 p = sh.top(lerp(x0, x1, a), b * zc);
      p.y -= .012f * sinf(a * PI);
      return p;
    });
    wipers(sh.d.A[0].x + sh.d.bowF, .52f, sh.topY(xBase - .03f, 0) + .012f);
  }
  void trunk(float xCorner, float xBase, float bow, float faceT, float faceY) {  // boot lid with its rear face
    const CarDef &c = sh.d;
    Pen k(&o.part[VP_TRUNK]);
    k.m.st = paint;
    k.hy = 0;
    auto f = lid(true, xCorner, xBase, -bow, .004f);
    k.grid(lin(0, 1, n(8)), lin(-1, 1, n(12)), f, hi ? 14 : 0);
    if (hi) {
      k.in = true;
      k.m.st = S(paint.col * .3f, M_PLAIN, .8f);
      k.grid(lin(.05f, .97f, 6), lin(-.92f, .92f, 10), [&](float a, float b) {
        vec3 p = f(a, b);
        p.y -= .024f;
        return p;
      });
    }
    o.pivot[VP_TRUNK] = {xBase, sh.topY(xBase, 0) - .02f, 0};
    if (faceT > 0)
      both(o.part[VP_TRUNK], [&](Pen &h) {
        h.m.st = paint;
        h.grid(
            cuts(0, faceT, step), hi ? Cuts{0, .3f, .6f, .85f, .95f, 1.1f} : Cuts{0, .9f, 1.1f},
            [&](float t, float v) {
              float u = sh.L - t, y1 = sh.sh(u) - c.rs, a = PI / 2 * c.rs;
              float w = v < .85f ? lerp(faceY, y1, v / .85f) : y1 + (v - .85f) / .25f * (a + sh.over(u) - .002f);
              return sh.tub(u, w);
            },
            2 | 4);
      });
    Pen b(&o.body);
    b.hy = 0;
    b.m.st = paint;
    float zd = lidZ(xBase);
    b.grid({0, 1}, lin(-1, 1, n(10)), [&](float a, float t) {
      float q_ = 1 - powf(fabsf(t), 2.4f), x0 = xBase - bow * q_, x1 = sh.screen(true, t, 0).x;
      return sh.top(lerp(x0, x1, a), t * lerp(zd, sh.G(1, 0).z, a));
    });
  }
  // Tailgate: the rear screen with its frame, the panel under it, hinged at the roof.
  void tailgate(float faceT, float faceY, float my0 = .06f) {
    const CarDef &c = sh.d;
    screen(true, o.part[VP_TRUNK], o.pane[VP_GLASS_R], 0, .05f, my0, .06f);
    both(o.part[VP_TRUNK], [&](Pen &h) {
      h.m.st = paint;
      h.grid(
          cuts(0, faceT, step), hi ? Cuts{0, .2f, .4f, .6f, .85f, .95f, 1.1f, 1.25f} : Cuts{0, .9f, 1.1f, 1.25f},
          [&](float t, float v) {
            float u = sh.L - t, y1 = sh.sh(u) - c.rs, a = PI / 2 * c.rs;
            if (v <= 1.1f) return sh.tub(u, v < .85f ? lerp(faceY, y1, v / .85f) : y1 + (v - .85f) / .25f * (a + sh.over(u) - .002f));
            vec3 p = sh.tub(u, y1 + a + sh.over(u) - .002f), q_ = sh.screen(true, clampf(p.z / sh.G(1, 0).z, -1, 1), 0);
            return lerp(p, q_, (v - 1.1f) / .15f);
          },
          2 | 4);
    });
    if (hi) {
      Pen k(&o.part[VP_TRUNK]);
      k.in = true;
      k.m.st = S(0x3a3a3c, M_PLAIN, .9f);
      k.grid(lin(-faceT * .95f, faceT * .95f, 5), {0, 1},
             [&](float t, float v) { return sh.skin(sh.L - t, lerp(faceY + .02f, sh.sh(sh.L) - .06f, v), -.05f); });
    }
    vec3 r = sh.roof(1, 0);
    o.pivot[VP_TRUNK] = {r.x, r.y - .02f, 0};
  }
  void seats(std::initializer_list<vec3> rows, float w) {
    if (hi)
      for (auto &r : rows) {
        if (r.x == s.seat.x)
          for (float z : {s.seat.z, -s.seat.z}) seat(o.body, {r.x, r.y, z}, .235f, seatF);
        else
          bench(o.body, {r.x, r.y, 0}, w, seatF);
      }
  }
  void shelf(float x0, float y, float w) {
    if (!hi) return;
    Pen k(&o.body);
    k.m.st = S(seatF.col * .6f, M_CLOTH, .95f);
    k.grid({0, 1}, lin(-1, 1, 4), [&](float a, float b) {
      vec3 r = sh.screen(true, b * .95f, .02f);
      return vec3{lerp(x0, r.x + .02f, a), y, b * w};
    });
    k.m.bbox({x0 - .04f, .27f, -w}, {x0, y, w});
  }
  void setHelm(float fwd = .46f, float up = .30f) { o.helm = {s.seat.x + fwd, s.seat.y + up, s.seat.z}; }
  void plates(float yF, float yR, int partR, float offF = .018f, float offR = .012f) {
    o.plate[0] = on(0, yF, offF);
    o.plate[1] = on(sh.L, yR, offR);
    o.plateOn[1] = partR;
  }
  void badge(Mesh &d, float u, float w, float W, int i) {
    if (hi) {
      decal(d, u, w, W, W * .21f, CarSigns::badge[i]);
    }
  }

