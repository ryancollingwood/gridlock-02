// ---- vehicle bodies ----------------------------------------------------------
// A car is cut out of a few smooth master surfaces: a tub (plan outline swept by a height profile), the lid over it (hood and deck)
// and a glasshouse (side sheets, screens, roof). Every panel is a patch of one of them, so neighbours always meet, shut lines are real
// gaps, and the metal has a vertex every 10-15 cm for the soft body to bend.

typedef std::vector<float> Cuts;
typedef std::vector<vec2> Tab;

static float spl(const Tab &t, float x) {  // smooth lookup in a table sorted by x; never overshoots its points
  int n = (int)t.size();
  if (x <= t[0].x) return t[0].y;
  if (x >= t[n - 1].x) return t[n - 1].y;
  int i = 1;
  while (t[i].x < x) i++;
  auto sl = [&](int k) { return (t[k + 1].y - t[k].y) / (t[k + 1].x - t[k].x); };
  auto tan = [&](int k) {
    if (k == 0) return sl(0);
    if (k == n - 1) return sl(n - 2);
    float a = sl(k - 1), b = sl(k);
    return a * b <= 0 ? 0.f : 2 * a * b / (a + b);
  };
  float h = t[i].x - t[i - 1].x, u = (x - t[i - 1].x) / h, u2 = u * u, u3 = u2 * u;
  return t[i - 1].y * (2 * u3 - 3 * u2 + 1) + tan(i - 1) * h * (u3 - 2 * u2 + u) + t[i].y * (3 * u2 - 2 * u3) + tan(i) * h * (u3 - u2);
}
static vec2 bez(const vec2 *p, float t) { return p[0] * ((1 - t) * (1 - t)) + p[1] * (2 * t * (1 - t)) + p[2] * (t * t); }
static Cuts lin(float a, float b, int n) {
  Cuts c;
  for (int i = 0; i <= n; i++) c.push_back(lerp(a, b, (float)i / n));
  return c;
}
static Cuts cuts(float a, float b, float step,
                 std::initializer_list<float> ex = {}) {  // evenly spaced from a to b, passing exactly through every extra value inside
  Cuts k{a};
  for (float e : ex)
    if ((e - a) * (e - b) < 0) k.push_back(e);
  k.push_back(b);
  std::sort(k.begin(), k.end());
  if (a > b) std::reverse(k.begin(), k.end());
  Cuts o;
  for (size_t i = 0; i + 1 < k.size(); i++) {
    float d = k[i + 1] - k[i];
    if (fabsf(d) < 1e-4f) continue;
    int n = std::max(1, (int)(fabsf(d) / step + .5f));
    for (int j = 0; j < n; j++) o.push_back(k[i] + d * j / n);
  }
  o.push_back(b);
  return o;
}

struct CarDef {
  Tab plan;                             // half outline (x, z) from the middle of the nose round to the middle of the tail
  Tab sh, ctr;                          // height of the shoulder and of the centre line of hood and deck, along x
  Tab side, nose, tail;                 // how far the skin lies inside the outline at each height
  Tab over;                             // how far the flanks wrap over the top before the lid starts, along x
  float y0, yb, yF, yR, rs, ra, flare;  // underside, top of the rocker, tops of the bumpers, shoulder radius, wheel arch radius, lip of the arch
  float overF, overR;                   // the same at nose and tail
  vec2 A[3], C[3];                      // front and rear edge of the side glass sheet, seen from the side: bottom, control point, top
  float roofUp, crown, roofW, bulge, bowF, bowR, bowT,
      edge;  // arch of the roof along and across, its half width, belly of the side glass, bow of the screens and of the roof edges, rounding of the gutters
  float axF, axR, wy;
};

struct BodySkin {
  CarDef d;
  static const int N = 320;
  vec2 p[N + 1], n[N + 1], rim[N + 1];
  float L = 0;
  explicit BodySkin(const CarDef &c) : d(c) {
    const Tab &q = d.plan;
    int m = (int)q.size();
    auto P = [&](int i) { return i < 0 ? vec2{q[-i].x, -q[-i].y} : i >= m ? vec2{q[2 * m - 2 - i].x, -q[2 * m - 2 - i].y} : q[i]; };
    auto T = [&](int i) {
      vec2 a = P(i) - P(i - 1), b = P(i + 1) - P(i);
      float la = len(a), lb = len(b);
      return (a * (lb / la) + b * (la / lb)) * (1 / (la + lb));
    };
    std::vector<vec2> f;
    for (int i = 0; i + 1 < m; i++) {
      vec2 a = P(i), b = P(i + 1);
      float h = len(b - a);
      vec2 ta = T(i) * h, tb = T(i + 1) * h;
      for (int k = 0; k < 24; k++) {
        float u = k / 24.f, u2 = u * u, u3 = u2 * u;
        f.push_back(a * (2 * u3 - 3 * u2 + 1) + ta * (u3 - 2 * u2 + u) + b * (3 * u2 - 2 * u3) + tb * (u3 - u2));
      }
    }
    f.push_back(P(m - 1));
    std::vector<float> s{0};
    for (size_t i = 1; i < f.size(); i++) s.push_back(s.back() + len(f[i] - f[i - 1]));
    L = s.back();
    size_t j = 1;
    for (int i = 0; i <= N; i++) {
      float u = L * i / N;
      while (j + 1 < f.size() && s[j] < u) j++;
      p[i] = f[j - 1] + (f[j] - f[j - 1]) * sat((u - s[j - 1]) / (s[j] - s[j - 1]));
    }
    for (int i = 0; i <= N; i++) {
      vec2 a = i ? p[i - 1] : vec2{p[1].x, -p[1].y}, b = i < N ? p[i + 1] : vec2{p[N - 1].x, -p[N - 1].y}, t = norm(b - a);
      n[i] = {t.y, -t.x};
    }
    for (int i = 0; i <= N; i++) rim[i] = lip(L * i / N, 0);
  }
  vec2 at(const vec2 *a, float u) const {
    if (u < 0 || u > L) {
      vec2 q = at(a, clampf(u < 0 ? -u : 2 * L - u, 0, L));
      return {q.x, -q.y};
    }
    float f = u / L * N;
    int i = std::min(N - 1, (int)f);
    f -= i;
    return a[i] * (1 - f) + a[i + 1] * f;
  }
  float ins(float u, float y) const {
    vec2 o = at(p, u);
    float nx = at(n, u).x, f = smooth(.20f, .92f, nx), r = smooth(.20f, .92f, -nx),
          i = spl(d.side, y) * (1 - f - r) + (f > 0 ? spl(d.nose, y) * f : 0) + (r > 0 ? spl(d.tail, y) * r : 0);
    for (float ax : {d.axF, d.axR}) {
      float e = len(vec2{o.x - ax, y - d.wy}) - d.ra;
      if (e < .2f && f + r < .5f && y > d.wy - .1f) i -= d.flare * expf(-std::max(e, 0.f) * std::max(e, 0.f) / .0045f) * smooth(d.wy - .1f, d.wy + .05f, y);
    }
    return i;
  }
  float sh(float u) const { return spl(d.sh, at(p, u).x); }
  float over(float u) const {
    float nx = at(n, u).x, f = smooth(.3f, .8f, nx), r = smooth(.3f, .8f, -nx);
    return spl(d.over, at(p, u).x) * (1 - f - r) + d.overF * f + d.overR * r;
  }
  float wTop(float u) const { return sh(u) - d.rs + d.rs * PI / 2 + over(u); }  // the end of the skin, in the running coordinate of tub()
  vec2 lip(float u, float k) const {
    vec2 o = at(p, u), m = at(n, u);
    return o - m * (ins(u, sh(u) - d.rs) + d.rs + k);
  }
  float uOf(float x) const {
    int a = 0, b = N;
    while (b - a > 1) {
      int c = (a + b) / 2;
      (p[c].x > x ? a : b) = c;
    }
    return L * (a + sat((p[a].x - x) / std::max(1e-5f, p[a].x - p[b].x))) / N;
  }
  float rimZ(float x) const {
    int a = 0, b = N;
    while (b - a > 1) {
      int c = (a + b) / 2;
      (rim[c].x > x ? a : b) = c;
    }
    return lerp(rim[a].y, rim[b].y, sat((rim[a].x - x) / std::max(1e-5f, rim[a].x - rim[b].x)));
  }
  float topY(float x, float z) const {
    float b = std::min(1.f, fabsf(z) / std::max(.02f, rimZ(x)));
    return lerp(spl(d.ctr, x), spl(d.sh, x), powf(b, 2.6f));
  }
  vec3 top(float x, float z) const { return {x, topY(x, z), z}; }
  // The skin. u runs round the outline; w is the height up to the shoulder, then the way over it and inwards along the top. off lifts the point off the metal.
  vec3 tub(float u, float w) const {
    vec2 o = at(p, u), m = at(n, u);
    float ys = sh(u), y1 = ys - d.rs;
    if (w <= y1) {
      vec2 q = o - m * ins(u, w);
      return {q.x, w, q.y};
    }
    float i1 = ins(u, y1), th = (w - y1) / d.rs;
    if (th < PI / 2) {
      vec2 q = o - m * (i1 + d.rs * (1 - cosf(th)));
      return {q.x, y1 + d.rs * sinf(th), q.y};
    }
    vec2 q = o - m * (i1 + d.rs + (w - y1 - d.rs * PI / 2));
    return {q.x, topY(q.x, q.y), q.y};
  }
  vec3 nrm(float u, float w) const {
    const float e = .006f;
    vec3 a = tub(u + e, w) - tub(u - e, w), b = tub(u, w + e) - tub(u, w - e);
    return norm(cross(b, a));
  }
  vec3 skin(float u, float w, float off) const { return tub(u, w) + nrm(u, w) * off; }
  vec3 side(float x, float w, float off = 0) const {
    float u = uOf(x);
    return off ? skin(u, w, off) : tub(u, w);
  }
  // Side sheet of the glasshouse: s from the front to the rear pillar edge, h from belt to gutter.
  float len0(float h) const { return bez(d.A, h).x - bez(d.C, h).x; }
  vec3 G(float s, float h) const {
    vec2 a = bez(d.A, h), c = bez(d.C, h);
    float x = lerp(a.x, c.x, s), x0 = lerp(d.A[0].x, d.C[0].x, s), u0 = uOf(x0);
    vec2 b = lip(u0, over(u0));
    float yb = spl(d.sh, x0), yt = lerp(d.A[2].y, d.C[2].y, s) + d.roofUp * 4 * s * (1 - s),
          k = lerp((a.y - d.A[0].y) / (d.A[2].y - d.A[0].y), (c.y - d.C[0].y) / (d.C[2].y - d.C[0].y), s), y = lerp(yb, yt, k),
          z = lerp(b.y, d.roofW - .03f * (2 * s - 1) * (2 * s - 1), k) + d.bulge * 4 * k * (1 - k);
    float H = d.A[2].y - d.A[0].y, e = std::min(std::min((1 - h) * H, s * len0(h) * .75f), (1 - s) * len0(h) * .75f);
    e = sat(1 - e / d.edge);
    z -= d.edge * .8f * (1 - sqrtf(std::max(0.f, 1 - e * e)));
    return {x, y, z};
  }
  vec3 roof(float s, float b) const {
    vec3 e = G(s, 1);
    float q = 1 - powf(fabsf(b), 2.5f);
    return {e.x + lerp(d.bowT, -d.bowT, s) * q, e.y + d.crown * q, e.z * b};
  }
  vec3 screen(bool rear, float b, float h) const {  // windshield or rear window
    float s = rear ? 1.f : 0.f;
    vec3 e = G(s, h), e0 = G(s, 0);
    float bow = rear ? -d.bowR : d.bowF, q = 1 - powf(fabsf(b), 2.4f), xb = e0.x + bow * q;
    float k = (e.y - e0.y) / (G(s, 1).y - e0.y);
    return {e.x + lerp(bow, rear ? -d.bowT : d.bowT, k) * q, e.y + lerp(topY(xb, b * e0.z) - topY(e0.x, e0.z), d.crown * q, k), e.z * b};
  }
  float sX(float x0, float x1, float h) const {
    vec2 a = bez(d.A, h), c = bez(d.C, h);
    return (a.x - lerp(x0, x1, h)) / (a.x - c.x);
  }  // a pillar line leaning from x0 at the belt to x1 at the gutter
  float sA(float w, float h) const { return w / len0(h); }
  float sC(float w, float h) const { return 1 - w / len0(h); }
};

// Writes patches of a surface into a mesh, with normals taken from the surface itself so that panels shade as one.
struct Pen {
  MB m;
  float hy = .7f;
  bool in = false;
  explicit Pen(Mesh *o) : m(o) {}
  // f(u, v) over a grid of cuts. rim: edges that turn inwards as a dark flange (1 first u, 2 last u, 4 first v, 8 last v). skip(i, j) leaves holes.
  template <class F>
  void grid(const Cuts &U, const Cuts &V, F f, int rim = 0, const std::function<bool(int, int)> &skip = nullptr, float depth = .022f) {
    int nu = (int)U.size() - 1, nv = (int)V.size() - 1;
    if (nu < 1 || nv < 1) return;
    Mesh &o = *m.out;
    uint32_t b = (uint32_t)o.v.size();
    float eu = std::max(1e-4f, fabsf(U[nu] - U[0]) * .004f) * sgn(U[nu] - U[0]), ev = std::max(1e-4f, fabsf(V[nv] - V[0]) * .004f) * sgn(V[nv] - V[0]);
    std::vector<vec3> P, Nn;
    float vote = 0;
    for (int j = 0; j <= nv; j++)
      for (int i = 0; i <= nu; i++) {
        vec3 q = f(U[i], V[j]), a = f(U[i] + eu, V[j]) - f(U[i] - eu, V[j]), c = f(U[i], V[j] + ev) - f(U[i], V[j] - ev), n = cross(a, c);
        if (len(n) < 1e-12f) {
          float mu = lerp(U[i], (U[0] + U[nu]) * .5f, .05f), mv = lerp(V[j], (V[0] + V[nv]) * .5f, .05f);
          n = cross(f(mu + eu, mv) - f(mu - eu, mv), f(mu, mv + ev) - f(mu, mv - ev));
        }
        n = norm(n);
        P.push_back(q);
        Nn.push_back(n);
        vote += dot(n, q - vec3{q.x * .8f, hy, 0});
      }
    bool fl = (vote < 0) != in;
    float su = 0;
    for (int j = 0; j <= nv; j++) {
      su = 0;
      for (int i = 0; i <= nu; i++) {
        int k = j * (nu + 1) + i;
        if (i) su += len(P[k] - P[k - 1]);
        m.vert(P[k], fl ? -Nn[k] : Nn[k], {su, P[k].y});
      }
    }
    for (int j = 0; j < nv; j++)
      for (int i = 0; i < nu; i++)
        if (!skip || !skip(i, j)) {
          uint32_t k = b + j * (nu + 1) + i;
          if (fl) {
            m.tri(k, k + nu + 2, k + 1);
            m.tri(k, k + nu + 1, k + nu + 2);
          } else {
            m.tri(k, k + 1, k + nu + 2);
            m.tri(k, k + nu + 2, k + nu + 1);
          }
        }
    if (rim) {
      Finish keep = m.st;
      m.st = S(keep.col * .16f, keep.mat == M_CARPAINT ? M_CARPAINT : M_PLAIN, .8f);
      for (int e = 0; e < 4; e++) {
        if (!(rim >> e & 1)) continue;
        int c = e < 2 ? nv : nu;
        auto id = [&](int k) { return e == 0 ? k * (nu + 1) : e == 1 ? k * (nu + 1) + nu : e == 2 ? k : nv * (nu + 1) + k; };
        uint32_t r = (uint32_t)o.v.size();
        vec3 ctr = P[(nv / 2) * (nu + 1) + nu / 2];
        for (int k = 0; k <= c; k++) {
          vec3 q = P[id(k)], n = fl ? -Nn[id(k)] : Nn[id(k)], w = norm(q - ctr);
          m.vert(q, w, {0, 0});
          m.vert(q - n * depth, w, {0, 0});
        }
        for (int k = 0; k < c; k++) {
          m.tri(r + k * 2, r + k * 2 + 2, r + k * 2 + 3);
          m.tri(r + k * 2, r + k * 2 + 3, r + k * 2 + 1);
        }
      }
      m.st = keep;
    }
  }
  template <class F>
  void patch(int nu, int nv, F f, int rim = 0) {
    grid(lin(0, 1, nu), lin(0, 1, nv), f, rim);
  }
  // Four walls and a floor sunk into a surface; f(u, v, depth) with depth in metres below the skin.
  template <class F>
  void recess(float u0, float u1, float v0, float v1, float dep, F f, int nu = 3, bool floor = true) {
    bool k = in;
    in = !in;
    for (int e = 0; e < 4; e++) {
      bool h = e < 2;
      grid(lin(0, 1, h ? nu : 1), lin(0, 1, 1),
           [&](float a, float t) { return h ? f(lerp(u0, u1, a), e ? v1 : v0, t * dep) : f(e == 3 ? u1 : u0, lerp(v0, v1, a), t * dep); });
    }
    in = k;
    if (floor) grid(lin(u0, u1, nu), lin(v0, v1, 1), [&](float u, float v) { return f(u, v, dep); });
  }
  // Turned shape: profile of (radius, distance along the axis).
  void turn(vec3 o, vec3 ax, const Tab &pr, int seg, float a0 = 0, float a1 = TAU) {
    vec3 u = fabsf(ax.y) < .9f ? norm(cross(ax, vec3{0, 1, 0})) : vec3{1, 0, 0}, w = cross(ax, u);
    int n = (int)pr.size();
    uint32_t b = (uint32_t)m.out->v.size();
    for (int j = 0; j < n; j++) {
      vec2 t = pr[std::min(j + 1, n - 1)] - pr[std::max(j - 1, 0)];
      if (len(t) < 1e-6f) t = {0, 1};
      vec2 q = norm(vec2{t.y, -t.x});
      for (int i = 0; i <= seg; i++) {
        float a = lerp(a0, a1, (float)i / seg);
        vec3 r = u * cosf(a) + w * sinf(a);
        m.vert(o + r * pr[j].x + ax * pr[j].y, r * q.x + ax * q.y, {a * pr[j].x, pr[j].y});
      }
    }
    for (int j = 0; j + 1 < n; j++)
      for (int i = 0; i < seg; i++) {
        uint32_t k = b + j * (seg + 1) + i;
        m.tri(k, k + 1, k + seg + 2);
        m.tri(k, k + seg + 2, k + seg + 1);
      }
  }
  void turnFlat(vec3 c, vec3 a, vec3 b, int seg = 16) {
    vec3 n = norm(cross(a, b));
    uint32_t k = m.vert(c, n, {0, 0});
    for (int i = 0; i <= seg; i++) {
      float t = TAU * i / seg, x = cosf(t), y = sinf(t);
      m.vert(c + a * (sgn(x) * powf(fabsf(x), .72f)) + b * (sgn(y) * powf(fabsf(y), .72f)), n, {x, y});
    }
    for (int i = 0; i < seg; i++) m.tri(k, k + 1 + i, k + 2 + i);
  }  // flat disc with squarish corners
  void bar(vec3 a, vec3 b, float w, float h, vec3 up = {0, 1, 0}) {
    vec3 d = b - a;
    mat4 k = m.X;
    m.X = k * mTrans((a + b) * .5f) * mQuat(qbasis(d, up));
    m.box({0, 0, 0}, {len(d) * .5f, h, w});
    m.X = k;
  }
};
static void addMesh(Mesh &o, const Mesh &a, bool mirror = false) {  // append, reflected left to right when asked
  uint32_t b = (uint32_t)o.v.size();
  for (Vtx v : a.v) {
    if (mirror) {
      v.p.z = -v.p.z;
      v.n.z = -v.n.z;
    }
    o.v.push_back(v);
  }
  for (size_t i = 0; i < a.i.size(); i += 3) {
    o.i.push_back(b + a.i[i]);
    o.i.push_back(b + a.i[i + (mirror ? 2 : 1)]);
    o.i.push_back(b + a.i[i + (mirror ? 1 : 2)]);
  }
}

