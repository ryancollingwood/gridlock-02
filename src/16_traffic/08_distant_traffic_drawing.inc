// ---- what is drawn -----------------------------------------------------------
// The drivers without a slot in `cars` are written down thirty times a second for as long as a replay can reach back.
inline void Traffic::record() {
  const int k = (int)(recN++ % FAR_N);
  recT[k] = gTime;
  auto &o = rec[k];
  o.clear();
  for (auto &a : ag)
    if (a.on && a.car < 0) {
      const float late = (tick - a.at) * DT;
      o.push_back({a.p + a.dir * (a.v * late), a.v, atan2f(a.dir.z, a.dir.x), asinf(clampf(a.dir.y, -1, 1)), fmodf(a.odo, 500.f), a.gen, a.lights, a.kind,
                   b8(a.col.x), b8(a.col.y), b8(a.col.z)});
    }
}
// Vehicles for the renderer beyond those in the snapshot: far traffic as it was at that moment, and the cars at the kerbs.
inline void Traffic::gather(const Snap &s, const View &v) {
  extra.clear();
  if (!ready || !recN) return;
  uint32_t here[VEH_MAX];
  int nh = 0;
  for (auto &o : s.veh_)
    if (o.kind >= 0) here[nh++] = o.gen;
  std::sort(here, here + nh);
  auto real = [&](uint32_t g) { return std::binary_search(here, here + nh, g); };
  const vec3 look = norm(v.at - v.eye);
  const float side = 1 / sqrtf(1 + powf(tanf(std::min(v.fov, 2.4f) * .5f) * 2.05f, 2));
  auto inView = [&](vec3 p, float R) {
    const vec3 d = p - v.eye;
    const float x = dot(d, look), L = len(d);
    return L < 14 || x > L * side - R * 1.6f;
  };
  long a = std::max(0L, recN - FAR_N), b = recN - 1;
  while (a < b) {
    const long m = (a + b + 1) / 2;
    if (recT[m % FAR_N] <= s.t + 1e-3f)
      a = m;
    else
      b = m - 1;
  }
  const float dt = clampf(s.t - recT[a % FAR_N], 0, .05f);
  for (auto &f : rec[a % FAR_N]) {
    const vec3 d{cosf(f.yaw) * cosf(f.pitch), sinf(f.pitch), sinf(f.yaw) * cosf(f.pitch)}, p = f.p + d * (f.v * dt);
    if (!inView(p, 6) || real(f.gen)) continue;
    VehS o;
    o.p = p;
    o.q = qbasis(d, {0, 1, 0});
    o.col = {f.r / 255.f, f.g / 255.f, f.b / 255.f};
    o.kind = f.kind;
    o.gen = f.gen;
    o.lights = f.lights;
    o.driver = f.kind == VK_POLICE ? DR_COP : DR_CIVIL;
    o.spinF = o.spinR = fmodf((f.odo + f.v * dt) / VEH[f.kind].wheelR, TAU * 40);
    for (float &q : o.susp) q = VEH[f.kind].cls == VC_CAR ? SUSP_REST : BIKE_SAG;
    if (VEH[f.kind].cls != VC_CAR) o.ex[BX_KICK] = -sat(1.2f - f.v);
    extra.push_back(o);
  }
  for (int i : near_) {
    const Spot &k = spot[i];
    if ((s.t - k.gone < 900 && s.t > k.gone) || !inView(k.p, 4) || len(k.p - v.eye) > 250 || real(PARKED + i)) continue;
    VehS o;
    o.p = k.p;
    o.q = qaxis({0, 1, 0}, -k.yaw);
    o.col = k.col;
    o.kind = k.kind;
    o.gen = PARKED + i;
    for (float &q : o.susp) q = VEH[k.kind].cls == VC_CAR ? SUSP_REST : BIKE_SAG;
    if (VEH[k.kind].cls != VC_CAR) o.ex[BX_KICK] = 1, o.steer = .30f;
    extra.push_back(o);
  }
}
static const std::vector<VehS> &farTraffic(const Snap &s, const View &v) {
  traffic.gather(s, v);
  return traffic.extra;
}

