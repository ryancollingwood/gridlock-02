// ---- for the replay -----------------------------------------------------------
// The drivers without a slot in `cars` are written down thirty times a second for as long as a replay can reach back.
inline void Traffic::record() {
  const int k = (int)(recN++ % FAR_N);
  recT[k] = gTime;
  auto &o = rec[k];
  o.clear();
  for (auto &a : ag)
    if (a.on && a.car < 0) o.push_back(farOff(a));
}
inline Traffic::FarS Traffic::farOff(const Agent &a) const {
  const float late = (tick - a.at) * DT;
  return {a.p + a.dir * (a.v * late), a.v, atan2f(a.dir.z, a.dir.x), asinf(clampf(a.dir.y, -1, 1)), fmodf(a.odo, 500.f), a.gen, a.lights, a.kind,
          b8(a.col.x), b8(a.col.y), b8(a.col.z)};
}
