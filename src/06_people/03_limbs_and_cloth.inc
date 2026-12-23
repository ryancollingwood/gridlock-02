// ---- skinning ----
struct Sec {
  vec3 c, a, b;
  float f = 1, k = 1;
  vec3 col;
  Mat mat = M_CLOTH;
  float sq = 0;
};             // cross-section: a = half width, b = half depth, f and k scale the front and back halves, sq squares off the front
struct Skin {  // lofted cloth and limbs, plus trim laid on the last tube
  MB *mb = nullptr;
  int n = 0, sg = 0, lap = 0;
  vec3 P[34 * 33], N[34 * 33], la[2], ld[2];
  float lr = 0, ll = 0;  // the first lap rows of a tube are kept off the thighs: start, direction, radius and length of each
  static const vec2 *circle(int seg, bool box) {
    static vec2 T[2][33][33];
    vec2 *t = T[box][seg];
    if (t[0].x == 0)
      for (int i = 0; i <= seg; i++) {
        float a = TAU * (i % seg) / seg, c = cosf(a), s = sinf(a), p = box ? .58f : 1;
        t[i] = {sgn(c) * powf(fabsf(c), p) + 1e-6f, sgn(s) * powf(fabsf(s), p)};
      }
    return t;
  }
  uint32_t put(vec3 p, vec3 nn, vec2 uv, vec3 c, Mat mt) {
    mb->out->v.push_back({p, nn, uv, {MB::b8(c.x), MB::b8(c.y), MB::b8(c.z), 255}, {mt, mt == M_SKIN ? (uint8_t)140 : (uint8_t)235, 0, 0}});
    return (uint32_t)mb->out->v.size() - 1;
  }
  void tube(const Sec *s, int n_, int seg, int c0 = 1, int c1 = 1) {  // caps: 0 open, 1 flat, 2 hollow and dark like a sleeve end
    n = n_;
    sg = seg;
    const vec2 *t = circle(seg, false), *t2 = circle(seg, true);
    int w = seg + 1;
    for (int j = 0; j < n; j++)
      for (int i = 0; i <= seg; i++) {
        float q = t[i].y > 0 ? s[j].sq : 0, x = lerp(t[i].x, t2[i].x, q), y = lerp(t[i].y, t2[i].y, q);
        P[j * w + i] = s[j].c + s[j].a * x + s[j].b * (y * (y > 0 ? s[j].f : s[j].k));
      }
    for (int k = 0; k < lap * w; k++) {
      const Sec &c = s[k / w];
      vec3 o = P[k] - c.c, u = norm(cross(c.b, c.a));
      for (int q = 0; q < 2; q++) {
        vec3 d = P[k] - la[q];
        float t = clampf(dot(d, ld[q]), 0, ll), e;
        d -= ld[q] * t;
        e = len(d);
        if (e < lr)
          P[k] = la[q] + ld[q] * t + norm(projPlane(d + norm(o) * .05f - u * (.10f * std::max(0.f, dot(ld[q], c.b) / (len(c.b) + 1e-6f))), ld[q])) * lr;
      }
    }
    uint32_t base = (uint32_t)mb->out->v.size();
    for (int j = 0; j < n; j++)
      for (int i = 0; i <= seg; i++) {
        int jp = std::min(j + 1, n - 1), jm = std::max(j - 1, 0);
        vec3 q = P[j * w + i], nn = cross(P[j * w + (i + 1) % seg] - P[j * w + (i + seg - 1) % seg], P[jp * w + i] - P[jm * w + i]), rad = q - s[j].c;
        if (dot(nn, nn) < 1e-16f) nn = rad;
        if (dot(nn, rad) < 0) nn = -nn;
        N[j * w + i] = nn = norm(nn);
        put(q, nn, {.9f * i / seg, .35f * j}, s[j].col, s[j].mat);
      }
    for (int j = 0; j + 1 < n; j++)
      for (int i = 0; i < seg; i++) {
        uint32_t k = base + j * w + i;
        mb->tri(k, k + w, k + w + 1);
        mb->tri(k, k + w + 1, k + 1);
      }
    for (int e = 0; e < 2; e++)
      if (int c = e ? c1 : c0) {
        int j = e ? n - 1 : 0;
        vec3 nn = norm(s[j].c - s[e ? n - 2 : 1].c), col = c == 2 ? s[j].col * .34f : s[j].col;
        uint32_t k = put(s[j].c - nn * (c == 2 ? .03f : -.004f), nn, {0, 0}, col, s[j].mat);
        for (int i = 0; i <= seg; i++) put(P[j * w + i], nn, {0, 0}, col, s[j].mat);
        for (int i = 0; i < seg; i++) mb->tri(k, k + 1 + i, k + 2 + i);
      }
  }
  vec3 at(int j, float u, vec3 &nn) const {
    float x = (u - floorf(u)) * sg;
    int i = std::min(sg - 1, (int)x), k = j * (sg + 1) + i;
    x -= i;
    nn = norm(lerp(N[k], N[k + 1], x));
    return lerp(P[k], P[k + 1], x);
  }
  void ribbon(int j0, int j1, float u0, float u1, float w0, float w1, vec3 col, float lift = .004f,
              Mat mt = M_CLOTH) {  // strip along the tube; u 0 right, .25 front, .5 left, .75 back
    uint32_t b = 0;
    for (int j = j0; j <= j1; j++) {
      float t = (float)(j - j0) / std::max(1, j1 - j0), u = lerp(u0, u1, t);
      vec3 nn, x, p = at(j, u, nn), q = at(std::min(j + 1, n - 1), u, x) - at(std::max(j - 1, 0), u, x), sd = norm(cross(nn, q)) * lerp(w0, w1, t);
      uint32_t k = put(p + sd + nn * lift, nn, {.1f, t}, col, mt);
      put(p - sd + nn * lift, nn, {.2f, t}, col, mt);
      if (j == j0) b = k;
    }
    for (int j = 0; j < j1 - j0; j++) {
      uint32_t k = b + j * 2;
      mb->tri(k, k + 1, k + 3);
      mb->tri(k, k + 3, k + 2);
    }
  }
  void apron(int top, const Sec *low, int nl, vec3 col) {  // bib laid on rows top..0 of the shirt, then down over the lap along the sections low
    const int K = 8, m = top + 1 + nl;
    vec3 q[12][K + 1];
    for (int j = 0; j < m; j++)
      for (int i = 0; i <= K; i++) {
        float x = 2.f * i / K - 1;
        if (j <= top) {
          vec3 nn;
          q[j][i] = at(top - j, .25f - x * lerp(.075f, .20f, smooth(0, .55f, (float)j / top)), nn);
          q[j][i] += nn * (.012f + (j == top) * .016f);
        } else {
          const Sec &c = low[j - top - 1];
          float a = x * 1.2f;
          q[j][i] = c.c + c.a * sinf(a) + c.b * (c.f * cosf(a));
        }
      }
    uint32_t b = (uint32_t)mb->out->v.size();
    for (int j = 0; j < m; j++)
      for (int i = 0; i <= K; i++)
        put(q[j][i], norm(cross(q[j][std::min(i + 1, K)] - q[j][std::max(i - 1, 0)], q[std::max(j - 1, 0)][i] - q[std::min(j + 1, m - 1)][i])),
            {.5f * i / K, .12f * j}, col, M_CLOTH);
    for (int j = 0; j + 1 < m; j++)
      for (int i = 0; i < K; i++) {
        uint32_t k = b + j * (K + 1) + i;
        mb->tri(k, k + K + 1, k + K + 2);
        mb->tri(k, k + K + 2, k + 1);
      }
  }
  void print(int j0, int j1, float u0, float u1, vec4 uv) {  // picture from the sign atlas wrapped onto the cloth
    const int K = 8;
    uint32_t b = 0;
    for (int j = j0; j <= j1; j++)
      for (int i = 0; i <= K; i++) {
        vec3 nn, p = at(j, lerp(u0, u1, (float)i / K), nn);
        uint32_t k = put(p + nn * .004f, nn, {lerp(uv.x, uv.z, (float)i / K), lerp(uv.y, uv.w, (float)(j - j0) / (j1 - j0))}, {.92f, .92f, .92f}, M_SIGN);
        if (j == j0 && !i) b = k;
      }
    for (int j = 0; j < j1 - j0; j++)
      for (int i = 0; i < K; i++) {
        uint32_t k = b + j * (K + 1) + i;
        mb->tri(k, k + 1, k + K + 2);
        mb->tri(k, k + K + 2, k + K + 1);
      }
  }
};
static vec3 limbAt(vec3 a, vec3 k, vec3 c, float t, vec3 &d) {  // t 0..1 along the first bone, 1..2 along the second, rounded at the joint
  const float w = .30f;
  if (t < 1 - w) {
    d = norm(k - a);
    return lerp(a, k, t);
  }
  if (t > 1 + w) {
    d = norm(c - k);
    return lerp(k, c, t - 1);
  }
  vec3 k0 = lerp(a, k, 1 - w), k1 = lerp(k, c, w);
  float q = (t - 1 + w) / (2 * w);
  d = norm(lerp(k - k0, k1 - k, q));
  return lerp(lerp(k0, k, q), lerp(k, k1, q), q);
}
struct LSec {
  float t, r, f, k;
  vec3 col;
  Mat mat;
};  // limb section: position along the limb, radius, front and back bulge
static void limb(Skin &sk, vec3 a, vec3 k, vec3 c, vec3 s0, vec3 s1, const LSec *q, int n, int seg, int c0, int c1) {
  Sec g[34];
  vec3 prev = s0;
  for (int i = 0; i < n; i++) {
    vec3 d, p = limbAt(a, k, c, q[i].t, d);
    vec3 s = norm(projPlane(q[i].t > 1.2f ? lerp(prev, s1, .35f) : prev, d));
    prev = s;
    g[i] = {p, s * q[i].r, cross(s, d) * q[i].r, q[i].f, q[i].k, q[i].col, q[i].mat};
  }
  sk.tube(g, n, seg, c0, c1);
}
static mat4 frame(vec3 x, vec3 y, vec3 z, vec3 p, float s = 1) {
  mat4 r;
  r.m[0] = x.x * s;
  r.m[1] = x.y * s;
  r.m[2] = x.z * s;
  r.m[4] = y.x * s;
  r.m[5] = y.y * s;
  r.m[6] = y.z * s;
  r.m[8] = z.x * s;
  r.m[9] = z.y * s;
  r.m[10] = z.z * s;
  r.m[12] = p.x;
  r.m[13] = p.y;
  r.m[14] = p.z;
  return r;
}

