// ---- what a level has put in the way -----------------------------------------
// Do two boxes on the map touch? Middle, heading, half length and width of each.
static bool boxesMeet(vec3 p, vec3 f, float hx, float hz, vec3 q, vec3 g, float kx, float kz) {
  const vec3 d = q - p;
  const float c = fabsf(dot(f, g)), s = fabsf(f.x * g.z - f.z * g.x);
  return fabsf(dot(d, f)) < hx + kx * c + kz * s && fabsf(-d.x * f.z + d.z * f.x) < hz + kx * s + kz * c && fabsf(dot(d, g)) < kx + hx * c + hz * s &&
         fabsf(-d.x * g.z + d.z * g.x) < kz + hx * s + hz * c;
}
// The nearest point to p on a way of straight pieces, looked for within R; s: how far along it that is.
static bool nearWay(const std::vector<vec3> &way, vec3 p, float R, vec3 &at, float *s = nullptr) {
  bool found = false;
  float L = 0;
  for (size_t i = 1; i < way.size(); i++) {
    const vec3 a = way[i - 1], e = flat(way[i] - a);
    const float k = dot(e, e) > 0 ? sat(dot(flat(p - a), e) / dot(e, e)) : 0;
    const vec3 q = lerp(a, way[i], k);
    if (const float d = len(flat(p - q)); d < R) {
      R = d, at = q, found = true;
      if (s) *s = L + len(q - a);
    }
    L += len(way[i] - a);
  }
  return found;
}
// Lists what is close enough to a lane or a track to matter, after every change of the level. What a bus fits under and what a wheel rolls over is left out.
inline void Traffic::placed() {
  if (fixedAt != gLevel.version) {
    fixedAt = gLevel.version;
    cityAt = -1;
    fixed.clear();
    narrow.clear();
    barred.assign(spot.size(), 0);
    static constexpr float SIDE = 3.6f, UNDER = 3.6f, OVER = .13f;  // SIDE: from the middle of a lane, as far as anybody steers off it
    std::vector<int> lanes;
    for (const Edit &e : gLevel.list) {
      if (!e.solid()) continue;
      const Edit::Box b = e.box();
      const vec3 f = yawDir(e.yaw), rt{-f.z, 0, f.x};
      const float hx = std::max(b.hx, .1f), hz = std::max(b.hz, .1f), far_ = sqrtf(hx * hx + hz * hz);
      for (size_t i = 0; i < spot.size(); i++)
        if (const Spot &k = spot[i]; k.kind >= 0 && len(flat(k.p - b.p)) < far_ + 6 && b.y0 < k.p.y + 2 && b.y1 > k.p.y + OVER)
          barred[i] |= boxesMeet(b.p, f, hx, hz, k.p, yawDir(k.yaw), VEH[k.kind].half.x + .2f, VEH[k.kind].half.z + .1f);
      gMap.around(b.p, far_ + SIDE + 2, lanes, true);
      // Drivers see a box as a row of circles along it: pieces that are not much longer than wide leave no gaps between them.
      const int nx = std::max(1, (int)ceilf(hx / 1.2f)), nz = std::max(1, (int)ceilf(hz / 1.2f));
      const float ux = hx / nx, uz = hz / nz;
      for (int i = 0; i < nx; i++)
        for (int j = 0; j < nz; j++) {
          vec3 c = b.p + f * (ux * (2 * i + 1) - hx) + rt * (uz * (2 * j + 1) - hz), at;
          bool in = false;
          auto look = [&](const std::vector<vec3> &way) {
            if (in || !nearWay(way, c, sqrtf(ux * ux + uz * uz) + SIDE, at) || b.y0 > at.y + UNDER || b.y1 < at.y + OVER) return;
            in = true;
            c.y = clampf(at.y, b.y0, b.y1);
          };
          for (int id : lanes) {
            const Lane &l = gMap.lane[id];
            look(l.p);
            const float R = std::max(ux, uz);
            if (float s; !l.link && nearWay(l.p, c, R + .8f, at, &s) && b.y0 < at.y + UNDER && b.y1 > at.y + OVER) narrow.push_back({id, s - R, s + R});
          }
          for (const TramLine &l : tramLines())
            for (const TramRun &r : l.run) look(r.p);
          if (!in) continue;
          const bool along = ux >= uz;
          fixed.push_back({{c, along ? f : rt, {0, 0, 0}, along ? ux : uz, along ? uz : ux, FIXED + e.id, -1}, e.p, e.kind == ED_PROP ? e.what : -1, false});
        }
    }
    for (Agent &a : ag)  // whoever is where something stands now, or could not stop before it
      if (a.on && a.st == T_DRIVE) {
        const float stop = a.v * a.v / 12 + a.v * .1f;
        if (blocked(a.p + a.dir * (stop / 2), a.dir, VEH[a.kind].half.x + stop / 2, VEH[a.kind].half.z)) drop(a);
      }
  }
  if (cityAt == W.version && goneAt == W.gone.size()) return;
  cityAt = W.version;
  goneAt = W.gone.size();
  std::vector<const Prop *> down;
  for (auto &t : W.tile)
    if (t->kind == TK_EDIT && t->state == Tile::LIVE)
      for (int i = t->prop0; i < t->prop0 + t->nprop; i++)
        if (W.props[i].broken) down.push_back(&W.props[i]);
  for (Thing &q : fixed)
    q.down = q.prop >= 0 && std::any_of(down.begin(), down.end(), [&](const Prop *k) { return k->kind == q.prop && len(k->p - q.at) < World::SAME; });
}
// Metres from s to where the lane is next too narrow, 0 beside it.
inline float Traffic::narrowIn(int lane, float s) const {
  float d = INF;
  for (const Narrow &n : narrow)
    if (n.lane == lane && n.s1 > s) d = std::min(d, std::max(0.f, n.s0 - s));
  return d;
}
// Does anything placed stand in this box?
inline bool Traffic::blocked(vec3 p, vec3 f, float hx, float hz) const {
  for (const Thing &q : fixed)
    if (!q.down && fabsf(q.o.p.y - p.y) < 3 && boxesMeet(p, f, hx, hz, q.o.p, q.o.f, q.o.hx, q.o.hz)) return true;
  return false;
}
