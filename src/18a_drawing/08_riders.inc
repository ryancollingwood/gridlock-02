// ---- helmets, and the riders of traffic --------------------------------------
struct HelmetArt {
  GpuMesh shell[2];
  void init() {
    for (int q = 0; q < 2; q++) {
      Mesh o;
      BikeKit k(&o, q ? 1 : 2);
      k.paint();
      k.m.st.rough = .15f;
      auto dome = [&](float u, float v) {
        float a = (u - .5f) * TAU * .998f, y = lerp(-.115f, .150f, v), fl = sqrtf(std::max(0.f, 1 - powf((y - .015f) / .137f, 2))),
              r = std::max(.004f, .130f * powf(fl, .8f));
        if (y < -.02f) r = std::max(r, lerp(.094f, .128f, sat((y + .115f) / .095f)));
        float c = cosf(a), chin = smooth(.55f, 1, c) * smooth(.02f, -.05f, y) * .026f;
        return vec3{(r * 1.10f + chin) * c + .004f, y + .015f, -r * .97f * sinf(a)};
      };
      k.skin(34, 20, dome, true);
      k.m.st = S(0x1a2026, M_PLAIN, .05f);
      k.skin(
          16, 8,
          [&](float u, float v) {
            vec3 p = dome(.5f + (u - .5f) * .52f, lerp(.36f, .72f, v));
            vec3 n = norm(vec3{p.x, 0, p.z});
            return p + n * .0045f;
          },
          false);
      if (!q) {
        k.dark();
        for (float z : {-1.f, 1.f}) k.m.cyl({.012f, .055f, z * .124f}, {.012f, .055f, z * .134f}, .017f, .015f, 12);
      }
      shell[q].upload(o);
    }
  }
};
static HelmetArt helmetArt;
static void drawHelmet(const Skel &s, vec3 col, bool far) {
  vec3 up = norm(s.j[J_HEAD] - s.j[J_NECK]), f = norm(s.j[J_LOOK] - s.j[J_HEAD]);
  R.inst(&helmetArt.shell[far], mTrans(s.j[J_HEAD] + up * .010f) * mQuat(qbasis(norm(projPlane(f, up) + up * .02f), up)), {col.x, col.y, col.z, 1});
}
// Draws everybody on two wheels except the player. b is the frame's dynamic mesh.
static void drawRiders(MB &b, const Snap &s, const View &v) {
  vec3 f = norm(v.at - v.eye);
  for (int i = 0; i < VEH_MAX; i++) {
    const VehS &o = s.veh_[i];
    if (o.kind < 0 || o.driver < 0 || i == s.veh || VEH[o.kind].cls == VC_CAR) continue;
    vec3 d = o.p - v.eye;
    float L = len(d);
    if (L > 110 * std::min(2.f, 1.05f / v.fov) || (L > 5 && dot(d, f) < -2)) continue;
    const bool man = isPlayer(o.driver), lid = o.kind != VK_BMX && !man;
    Look l = man ? playerLook(o.driver - DR_PLAYER) : driverLook(o);
    Skel k = riderSkel(o, l, lid || man ? 0 : .5f);
    if (lid) {
      l.hatT = 0;
      l.hairT = 3;
    }
    drawPerson(b, k, l, lodFor(L));
    if (lid && !(o.gen % 5 == 0 && o.kind == VK_CHOPPER))
      drawHelmet(k, o.kind == VK_SCOOTER ? rgb(o.gen & 1 ? 0xeeeae0 : 0xc8362a) : o.kind == VK_CHOPPER ? rgb(0x18181a) : o.col, L > 14);
  }
}
