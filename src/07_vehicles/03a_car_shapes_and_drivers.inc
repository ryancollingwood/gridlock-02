// What the rules need to know about the shape of a car. CarArt::init measures it from the finished models.
struct CarShapes {
  vec3 pivot[VK_N][VP_N], mid[VK_N][VP_N],
      size[VK_N][VP_N];  // hinge, middle and half size of every part, in body axes. A flying piece (DebS) is drawn around its middle
  struct Info {
    vec3 helm, head, tail;
    float helmR, helmTilt, floorY, roofY;
    mat4 plate[2];
    int plateOn[2];
  } info[VK_N];
  // Joints of someone sitting in a car, in body axes. steer: angle of the steering wheel; ride: a passenger, hands in the lap.
  static Skel sit(const Info &f, vec3 hip, float steer, bool ride) {
    float rec = .30f;
    while (rec < .54f && hip.y + .36f * cosf(rec) + .45f > f.roofY) rec += .04f;
    hip.y = std::min(hip.y, f.roofY - .36f * cosf(rec) - .45f);
    BodyIn b;
    b.up = norm(vec3{-.25f, 1, 0});
    b.hipR = b.shR = {0, 0, 1};
    b.spine = {-sinf(rec), cosf(rec), 0};
    if (!ride)
      for (int i = 0; i < 4; i++) {
        const vec3 rim = f.helm + vec3{sinf(f.helmTilt) * .32f * f.helmR - .03f, cosf(f.helmTilt) * .32f * f.helmR, f.helmR},
                   sh = hip + b.spine * .36f + norm(b.spine + b.up * .5f) * .085f + vec3{0, 0, .185f};
        hip.x += clampf(len(rim - sh) - .49f, 0, .08f);
      }
    b.pelvis = hip;  // near enough to hold the wheel
    b.look = norm(vec3{1, -.06f, ride ? .3f : 0});
    float fx = ride ? hip.x + .52f : f.helm.x + .20f, fy = ride ? hip.y - .30f : f.floorY + ANKLE + .02f;
    vec3 e1{sinf(f.helmTilt), cosf(f.helmTilt), 0}, ax{cosf(f.helmTilt), -sinf(f.helmTilt), 0};
    for (int q = 0; q < 2; q++) {
      float o = q ? 1.f : -1.f;
      vec3 an{fx - (q ? 0 : .04f), fy, hip.z + o * .12f};
      (q ? b.anR : b.anL) = an;
      (q ? b.toeR : b.toeL) = an + norm(vec3{1, .25f, o * .15f}) * .15f;
      (q ? b.upR : b.upL) = norm(vec3{-.25f, 1, 0});
      (q ? b.kneeR : b.kneeL) = {.35f, 1, o * .22f};
      float a = o * 1.25f + clampf(steer, -.7f, .7f);
      vec3 h = ride ? hip + vec3{.26f, .11f, o * .08f} : f.helm + (e1 * cosf(a) + vec3{0, 0, sinf(a)}) * f.helmR - ax * .035f;
      (q ? b.haR : b.haL) = h;
      (q ? b.pmR : b.pmL) = ride ? vec3{0, -.07f, 0} : ax * .108f;
      (q ? b.elbR : b.elbL) = {-.3f, -1, o * .7f};
    }
    return solveBody(b);
  }
};
static CarShapes carShapes;
// Joints of a car's driver in the world, from the snapshot alone.
static Skel driverSkel(const VehS &o) {
  Skel k = CarShapes::sit(carShapes.info[o.kind], VEH[o.kind].seat, o.steer * 3, false);
  vec3 push{0, 0, 0};
  if (o.dent >= 0) push = latticeAt(VEH[o.kind], gDents.d[o.dent].d, VEH[o.kind].seat);
  for (auto &j : k.j) j = o.p + qrot(o.q, j + push);
  return k;
}
static Look crewLook(uint32_t gen, int driver) {  // who drives this one: nothing that would not fit under a roof
  Rng r(gen * 7 + 3);
  Look l = randomLook(r);
  l.bag = l.hold = 0;
  l.skirt = false;
  if (l.topT == 3) l.topT = 2;
  if (l.hatT > 2) l.hatT = 0;
  if (isPlayer(driver)) return playerLook(driver - DR_PLAYER);
  if (driver == DR_COP) {
    l.fem = false;
    l.topT = 0;
    l.longS = true;
    l.top = l.top2 = rgb(0x16203a);
    l.pants = rgb(0x12182c);
    l.hatT = 2;
    l.hat = rgb(0x10182e);
    l.phones = l.open = l.stripes = l.capBack = false;
    l.hairT = 0;
    l.baggy = 1.1f;
    l.belly *= .5f;
    l.shoe = rgb(0x121214);
    l.shoeT = 1;
  } else if (driver == DR_GANG) {
    l.topT = 1;
    l.top = rgb(0x1a1a1e);
    l.hatT = 1;
    l.hat = rgb(0x121214);
    l.glasses = true;
  }
  return l;
}
