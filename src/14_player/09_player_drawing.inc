  // ---- drawing, from the snapshot only ----
  void makeGuns() {
    Mesh m;
    MB b(&m);
    b.st = S(0xb98a4e, M_WOOD, .45f);
    Ring w[] = {{{0, 0, -.13f}, {.017f, 0, 0}, {0, .017f, 0}, rgb(0x3a2a1c)}, {{0, 0, -.115f}, {.014f, 0, 0}, {0, .014f, 0}, rgb(0x2a2422)},
                {{0, 0, .12f}, {.014f, 0, 0}, {0, .014f, 0}, rgb(0x2a2422)},  {{0, 0, .13f}, {.0145f, 0, 0}, {0, .0145f, 0}, rgb(0xc09a5e)},
                {{0, 0, .40f}, {.024f, 0, 0}, {0, .024f, 0}, rgb(0xc8a468)},  {{0, 0, .62f}, {.032f, 0, 0}, {0, .032f, 0}, rgb(0xcfae72)},
                {{0, 0, .70f}, {.030f, 0, 0}, {0, .030f, 0}, rgb(0xcfae72)},  {{0, 0, .715f}, {.012f, 0, 0}, {0, .012f, 0}, rgb(0xcfae72)}};
    for (auto &r_ : w) {
      r_.mat = M_PLAIN;
      r_.rough = .45f;
    }
    b.loft(w, 8, 12);
    gun[WP_BAT].upload(m);
    m.clear();  // built along z, the thumb side of the fist
    b.st = S(0x23252a, M_METAL, .38f, 0, .5f);
    b.roundBox({.055f, 0, .062f}, {.095f, .012f, .017f}, .004f);
    b.st = S(0x3a3d44, M_METAL, .30f, 0, .7f);
    b.roundBox({.052f, 0, .078f}, {.100f, .0115f, .011f}, .003f);
    b.cyl({.14f, 0, .070f}, {.158f, 0, .070f}, .006f, .006f, 8);
    b.st = S(0x17181b, M_PLAIN, .7f);
    b.X = mTrans({-.012f, 0, .0f}) * mQuat(qaxis({0, 1, 0}, .22f));
    b.roundBox({0, 0, -.008f}, {.021f, .0135f, .058f}, .005f);
    b.X = mat4();
    b.st = S(0x23252a, M_METAL, .4f, 0, .5f);
    b.box({.045f, 0, .025f}, {.022f, .003f, .003f});
    b.box({.066f, 0, .036f}, {.003f, .003f, .013f});
    b.box({.142f, 0, .092f}, {.004f, .002f, .004f});
    gun[WP_PISTOL].upload(m);
    m.clear();
    b.st = S(0x1f2125, M_METAL, .45f, 0, .5f);
    b.roundBox({.09f, 0, .075f}, {.155f, .018f, .030f}, .006f);
    b.st = S(0x2c2f35, M_METAL, .35f, 0, .6f);
    b.cyl({.24f, 0, .080f}, {.36f, 0, .080f}, .010f, .010f, 10);
    b.cyl({.31f, 0, .080f}, {.365f, 0, .080f}, .014f, .014f, 10);
    b.st = S(0x141518, M_PLAIN, .7f);
    b.roundBox({0, 0, -.005f}, {.021f, .014f, .058f}, .005f);
    b.roundBox({.165f, 0, .030f}, {.034f, .017f, .022f}, .006f);
    b.st = S(0x2a2c31, M_METAL, .4f, 0, .5f);
    b.X = mTrans({.085f, 0, .0f}) * mQuat(qaxis({0, 1, 0}, -.14f));
    b.roundBox({0, 0, -.045f}, {.017f, .011f, .095f}, .003f);
    b.X = mat4();
    b.st = S(0x1b1d21, M_METAL, .5f, 0, .4f);
    b.box({-.13f, 0, .088f}, {.070f, .006f, .006f});
    b.box({-.13f, 0, .050f}, {.070f, .005f, .005f});
    b.roundBox({-.205f, 0, .055f}, {.008f, .014f, .050f}, .004f);
    b.box({.20f, 0, .112f}, {.004f, .003f, .008f});
    b.box({-.02f, 0, .112f}, {.008f, .008f, .007f});
    gun[WP_SMG].upload(m);
  }
  void drawItem(const Skel &k, int item, vec3 aim = {0, 0, 0}) {  // whatever anyone holds in the right fist: Weapon in the low bits, 16 for the muzzle flash.
                                                                  // aim: where a gun points, else along the forearm. Police use it too
    int w = item & 15;
    if (w <= 0 || w >= WP_N) return;
    if (!gun[w].n) makeGuns();
    vec3 h = k.j[J_HAR], fd = norm(h - k.j[J_ELR]), pm = k.j[J_PMR] - h;
    if (len(pm) < .05f) pm = restPalm(fd, cross(norm(k.j[J_CHEST] - k.j[J_PELVIS]), norm(k.j[J_SHR] - k.j[J_SHL])), {0, 1, 0}, 1);
    pm = norm(pm);
    vec3 x = projPlane(fd, pm);
    if (len(x) < .1f) return;
    x = norm(x);
    vec3 z = cross(-pm, x), o = h + x * .075f + pm * .028f;
    if (w >= WP_PISTOL && len(aim) > .1f) {
      x = norm(lerp(x, norm(aim), sat(len(aim))));
      z = norm(projPlane({0, 1, 0}, x));
      o = h + fd * .06f + pm * .028f;
    }
    mat4 X = frame(x, cross(z, x), z, o);
    R.inst(&gun[w], X);
    if (item & 16) {
      vec3 m = xform(X, {w == WP_SMG ? .40f : .20f, 0, .075f});
      R.light(m, vec3{1, .72f, .35f} * 4.f, 3.6f);
    }
  }
  void draw(MB &b, const Snap &s, const View &v) {
    if (s.flags & SNF_HIDE) return;
    bool hide = false;
    if (hide || len(v.eye - s.sk.j[J_HEAD]) < .42f) return;
    drawPerson(b, s.sk, look, 0);
    drawItem(s.sk, s.item, s.aim);
    if (s.mode != PM_CAR && s.mode != PM_BIKE && s.mode != PM_SWIM) fx.feet(s.sk, len(s.pos - v.eye));
  }
  // Cross hairs, or brackets round whoever is locked on. Drawn over the finished picture.
  void sight(const View &v, float a = 1) const {
    if (aimW < .3f || hero.mode != PM_FOOT) return;
    vec3 f = norm(v.at - v.eye), rt = norm(cross(f, vec3{0, 1, 0})), up = cross(rt, f), d = aimAt - v.eye;
    float z = dot(d, f), k = ui.H * .5f / tanf(v.fov * .5f);
    if (z < .3f) return;
    float x = ui.W * .5f + dot(d, rt) / z * k, y = ui.H * .5f - dot(d, up) / z * k;
    a *= smooth(.3f, .9f, aimW);
    bool lock = lockNpc >= 0 || lockCar >= 0;
    vec4 c = lock ? vec4{1, .30f, .22f, .95f * a} : vec4{1, 1, 1, .9f * a}, sh{0, 0, 0, .45f * a};
    float g = lock ? clampf(k * (lockCar >= 0 ? 1.1f : .42f) / z, 11, 70) : 6 + 9 * kick, L = lock ? 9 : 8;
    for (int i = 0; i < 4; i++) {
      float sx = i & 1 ? 1.f : -1.f, sy = i & 2 ? 1.f : -1.f;
      for (int p = 0; p < 2; p++) {
        vec4 q = p ? c : sh;
        float o = p ? 0 : 1;
        if (lock) {
          ui.rect(x + sx * g - (sx > 0 ? L : 0) - o, y + sy * g - 1 - o, L + 2 * o, 2 + 2 * o, q);
          ui.rect(x + sx * g - 1 - o, y + sy * g - (sy > 0 ? L : 0) - o, 2 + 2 * o, L + 2 * o, q);
        } else if (i & 1)
          ui.rect(x + (sy * (g + L * .5f)) - L * .5f - o, y - 1 - o, L + 2 * o, 2 + 2 * o, q);
        else
          ui.rect(x - 1 - o, y + (sy * (g + L * .5f)) - L * .5f - o, 2 + 2 * o, L + 2 * o, q);
      }
    }
  }
  void write(Snap &s) const {
    s.mode = hero.mode;
    s.veh = hero.veh;
    s.shake = shake;
    if (hero.mode == PM_BOARD) {
      s.flags |= SNF_BOARD;
      return;
    }
    s.sk = sk;
    s.pos = hero.mode == PM_FOOT ? base() : hero.p;
    s.vel = hero.v;
    s.up = {0, 1, 0};
    s.heading = hero.yaw;
    s.flags = hero.mode == PM_FOOT && ground ? SNF_GROUND : 0;
    if (hero.mode == PM_RAGDOLL && rag.upT < 0) s.flags |= SNF_BAIL;
    s.item = hero.mode == PM_FOOT && act != A_CLIMB && act != A_VAULT && act != A_FENCE ? hero.weapon | (flashT > 0 ? 16 : 0) : 0;
    s.aim = hero.mode == PM_FOOT && gunOut() ? aimDir * aimW : vec3{0, 0, 0};
    s.boardP = hero.p;
    if (carried(s.boardP, s.boardQ)) s.flags |= SNF_BOARD;
    if (hero.mode == PM_CAR && hero.veh >= 0) s.sk = seated(cars.v[hero.veh], look);
    if (hero.mode == PM_BIKE) {
      const Vehicle &c = cars.v[hero.veh];
      s.sk = riderSkel(bikeSnap(c), look, 0);
      s.flags |= bikeFlags(c);
    }
  }
};
static Player player;
