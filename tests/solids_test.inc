// ---- pieces with a leaning top ----------------------------------------------------
// The same prism worked out in the plainest way, in double and by walking over its corners: what Solid says has to agree with that.
struct PlainRoof {
  int n;
  double x[6], z[6], ya, gx, gz, y0;  // the corners round the origin
  explicit PlainRoof(const Solid &s) : n(s.np), ya(s.ya), gx(s.gx), gz(s.gz), y0(s.y0) {
    for (int i = 0; i < n; i++) x[i] = s.pt[i].x, z[i] = s.pt[i].y;
  }
  double top(double u, double v) const { return ya + gx * u + gz * v; }
  bool in(double u, double v) const {  // by counting crossings
    bool o = false;
    for (int i = 0, j = n - 1; i < n; j = i++)
      if ((z[i] > v) != (z[j] > v) && u < (x[j] - x[i]) * (v - z[i]) / (z[j] - z[i]) + x[i]) o = !o;
    return o;
  }
  double away(double u, double v) const {  // how far it is to the outline
    double d = 1e18;
    for (int i = 0; i < n; i++)
      for (int k = 0; k <= 400; k++) {
        const int j = (i + 1) % n;
        d = std::min(d, hypot(u - (x[i] + (x[j] - x[i]) * k / 400), v - (z[i] + (z[j] - z[i]) * k / 400)));
      }
    return d;
  }
  double ray(vec3 o, vec3 d, double best) const {  // against every triangle of it
    auto tri = [&](std::array<double, 3> a, std::array<double, 3> b, std::array<double, 3> c) {
      double e[3], f[3], p[3], t[3], q[3];
      const double D[3] = {d.x, d.y, d.z}, O[3] = {o.x, o.y, o.z};
      for (int i = 0; i < 3; i++) e[i] = b[i] - a[i], f[i] = c[i] - a[i], t[i] = O[i] - a[i];
      auto cross = [](const double *g, const double *h, double *r) { r[0] = g[1] * h[2] - g[2] * h[1], r[1] = g[2] * h[0] - g[0] * h[2], r[2] = g[0] * h[1] - g[1] * h[0]; };
      auto dot = [](const double *g, const double *h) { return g[0] * h[0] + g[1] * h[1] + g[2] * h[2]; };
      cross(D, f, p);
      const double k = dot(e, p);
      if (fabs(k) < 1e-12) return;
      const double u = dot(t, p) / k;
      cross(t, e, q);
      const double v = dot(D, q) / k, w = dot(f, q) / k;
      if (u >= 0 && v >= 0 && u + v <= 1 && w >= 0) best = std::min(best, w);
    };
    for (int i = 0; i < n; i++) {
      const int j = (i + 1) % n;
      const std::array<double, 3> a{x[i], y0, z[i]}, b{x[j], y0, z[j]}, c{x[j], top(x[j], z[j]), z[j]}, e{x[i], top(x[i], z[i]), z[i]};
      tri(a, b, c), tri(a, c, e);
      tri({x[0], top(x[0], z[0]), z[0]}, e, c), tri({x[0], y0, z[0]}, a, b);
    }
    return best;
  }
};
static Solid anyRoof(Rng &r, vec3 at) {
  Solid s = makeSolid(SOL_ROOF, at, {0, 0, 0}, 0, 0, 0, 0, SF_BRICK);
  s.np = 3 + r.i(4);
  const float R = r.r(.4f, 9), a0 = r.r(0, TAU), sx = r.r(.3f, 1);
  vec2 lo{1e9f, 1e9f}, hi{-1e9f, -1e9f};
  for (int i = 0; i < s.np; i++) {  // on an ellipse, so it bulges everywhere
    const float a = a0 + (i + r.r(-.35f, .35f)) * TAU / s.np;
    s.pt[i] = {cosf(a) * R * sx, sinf(a) * R};
    lo = {std::min(lo.x, s.pt[i].x), std::min(lo.y, s.pt[i].y)}, hi = {std::max(hi.x, s.pt[i].x), std::max(hi.y, s.pt[i].y)};
  }
  const vec2 c = (lo + hi) * .5f;
  for (int i = 0; i < s.np; i++) s.pt[i] = s.pt[i] - c;
  s.cx += c.x, s.cz += c.y, s.hx = (hi.x - lo.x) * .5f, s.hz = (hi.y - lo.y) * .5f;
  s.gx = r.r(-1.5f, 1.5f), s.gz = r.i(5) ? r.r(-1.5f, 1.5f) : 0;
  float least = 1e9f, most = -1e9f;
  for (int i = 0; i < s.np; i++) {
    const float h = s.gx * s.pt[i].x + s.gz * s.pt[i].y;
    least = std::min(least, h), most = std::max(most, h);
  }
  s.y0 = at.y;
  s.ya = at.y - least + r.r(.05f, 4);
  s.yb = s.ya + most;
  return s;
}
static void testSolids(int seed) {
  Rng r((uint32_t)seed);
  int seen = 0, inside = 0, pushed = 0;
  double tall = 0, wide = 0, far = 0, tilt = 0;
  for (int n = 0; n < 10000; n++) {
    const Solid s = anyRoof(r, {r.r(-900, 900), r.r(0, 20), r.r(-900, 900)});
    const PlainRoof q(s);
    check(s.reach().x == s.hx && s.reach().y == s.hz, "it reaches as far as its corners");
    for (int k = 0; k < 6; k++) {
      const float x = s.cx + r.r(-1.3f, 1.3f) * s.hx, z = s.cz + r.r(-1.3f, 1.3f) * s.hz;
      const double X = (double)x - s.cx, Z = (double)z - s.cz, away = q.away(X, Z);
      float u, v, sl;
      const bool in = s.local(x, z, u, v);
      if (away > .02) check(in == q.in(X, Z), "a point is inside when it is");
      if (!in) {
        float a, b;
        s.local(x, z, a, b);
        // The nearest point is measured in steps, so it is a little further away than it is.
        int side;
        const vec2 p = s.nearest(a, b, side);
        wide = std::max(wide, fabs(len(vec2{a - p.x, b - p.y}) - away));
        check(fabs(s.over(a, b) - q.top(p.x, p.y)) < .002, "beside it counts the height of its edge");
        const float rad = r.r(.1f, 1);
        vec2 w;
        const bool hit = s.out({x, s.y0, z}, rad, w);
        if (fabs(away - rad) > .03 && away > .002) check(hit == (away < rad), "it pushes who touches it");
        if (hit) pushed++, check(q.away(X + w.x, Z + w.y) > rad - .03 && !q.in(X + w.x, Z + w.y), "until he does no longer");
        continue;
      }
      inside++;
      const float y = s.top(u, v, &sl);
      tall = std::max(tall, fabs(y - q.top(X, Z)));
      const double g = sqrt(1 + (double)s.gx * s.gx + (double)s.gz * s.gz);
      const vec3 m = s.normal(sl);
      tilt = std::max(tilt, fabs(m.x + s.gx / g) + fabs(m.y - 1 / g) + fabs(m.z + s.gz / g));
      vec2 w;
      const float foot = r.r(s.y0, y);
      check(s.out({x, foot, z}, .3f, w), "whoever is in it is pushed");
      const double X1 = X + w.x, Z1 = Z + w.y;
      check(!q.in(X1, Z1) || q.top(X1, Z1) < foot + .01, "out of it, or down to where it is no higher than he");
    }
    for (int k = 0; k < 4; k++) {  // from outside to somewhere in it or beside it
      const vec3 o{s.cx + r.r(-20, 20), r.r(s.y0 - 3, s.yb + 9), s.cz + r.r(-20, 20)};
      const vec3 at{s.cx + r.r(-1, 1) * s.hx, r.r(s.y0, s.yb), s.cz + r.r(-1, 1) * s.hz}, d = norm(at - o);
      float u, v;
      if (len(at - o) < .1f || (s.local(o.x, o.z, u, v, .01f) && o.y > s.y0 - .01f && o.y < s.top(u, v, nullptr) + .01f)) continue;
      const float most = r.i(4) ? 100 : len(at - o) * .5f, t = s.hit(o, d, most);
      const double p = q.ray({o.x - s.cx, o.y, o.z - s.cz}, d, most);
      if (p < most) seen++;
      if (fabs(t - p) > .03) {  // one that only touches an edge may do or not
        const vec3 a = o + d * std::min(t, (float)p);
        float e, f;
        s.local(a.x, a.z, e, f);
        const bool edge = fabs(s.edge(e, f)) < .01f || fabs(a.y - s.y0) < .01f || fabs(a.y - s.top(e, f, nullptr)) < .02f;
        check(edge, fmt("a ray meets it where it is: %.3f, %.3f", t, p));
      } else
        far = std::max(far, fabs(t - p));
    }
  }
  printf("10000 leaning tops: %d points, height %.5f m, normal %.6f, distance %.4f m; %d pushed; %d rays, %.4f m\n", inside, tall, tilt, wide, pushed, seen, far);
  check(tall < .002 && tilt < 1e-3 && inside > 5000 && seen > 5000 && pushed > 1000, "it agrees with plain geometry");

  // Two halves of one body: nobody bumps into the seam, nothing falls through it.
  Solid a = makeSolid(SOL_ROOF, {2, 0, 0}, {2, 0, 2}, 0, 0, 1, 1, SF_BRICK), b = a;
  a.np = b.np = 4;
  const vec2 c[4] = {{-2, -2}, {2, -2}, {2, 2}, {-2, 2}};
  for (int i = 0; i < 4; i++) a.pt[i] = b.pt[i] = c[i];
  check(a.edge(0, 0) < 0, "the corners go round the way of a poly");
  b.cx = -2;
  a.inner = 1 << 3, b.inner = 1 << 1;
  a.gx = -.5f, a.yb = 2, b.gx = .5f, b.yb = 2;  // a ridge at x = 0
  vec2 w;
  check(a.over(-.1f - a.cx, 0) == 2 && !a.out({-.1f, 0, 0}, .3f, w), "beside an inner side he is left alone");
  check(a.out({4.1f, 0, 0}, .3f, w) && fabsf(w.x - .2f) < 1e-4f && w.y == 0, "beside an outer one he is not");
  check(b.out({-.1f, 1, 0}, .3f, w) && fabsf(w.x + 1.9f) < 1e-4f && w.y == 0, "in the other half he goes down its own slope");
  int gaps = 0;
  for (int i = 0; i < 20000; i++) {
    const float x = r.r(-1e-4f, 1e-4f), z = r.r(-1.9f, 1.9f);
    float u, v;
    gaps += !a.local(x, z, u, v) && !b.local(x, z, u, v);
    const vec3 o{r.r(-3, 3), 5, z}, d = norm(vec3{x, 1.9f, r.r(-1.9f, 1.9f)} - o);
    gaps += a.hit(o, d, 50) >= 50 && b.hit(o, d, 50) >= 50;
  }
  check(!gaps, fmt("%d points and rays fell through the seam", gaps));
}
