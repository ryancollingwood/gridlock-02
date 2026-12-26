// ============================================================================
//  18a. DRAWING
//     Everything that moves, drawn from a Snap and from what the simulation
//     holds. Nothing here changes the course of the game.
// ============================================================================

struct EffectsArt {
  struct Quad {
    float d;
    PartV v[4];
  };
  std::vector<Quad> qs;
  std::vector<std::pair<float, int>> ord;
  // ---- contact shadows: the dark right under a thing that stands on the ground, whatever the light. Filled while people and vehicles are drawn, emptied by
  // emitQuads ----
  struct Shade {
    vec3 c, a, b;
    float rim, k;
  };
  std::vector<Shade> shades;
  void shade(vec3 c, vec3 a, vec3 b, float rim, float k) {
    if (k > .02f) shades.push_back({c, a, b, rim, k});
  }                                    // c: middle on the ground; a, b: half sizes along and across; rim: how far it fades out beyond them, metres; k: 0..1
  void feet(const Skel &s, float d) {  // under a person: standing, in the air or lying down. d: distance to the eye
    if (d > 70) return;
    const vec3 l = s.j[J_SOL], r_ = s.j[J_SOR], m = (l + r_) * .5f, ch = s.j[J_CHEST];
    const float far = smooth(70, 45, d);
    float y = std::min(std::min(l.y, r_.y), s.j[J_PELVIS].y - .12f);
    Ground g = W.ground(m.x, m.z, y + .35f);
    const float h = std::max(0.f, y - g.y), k = far * expf(-2.2f * h);
    if (h > 2.5f) return;
    y = g.y + .012f;
    if (ch.y - g.y < .62f) {
      vec3 a = flat(s.j[J_HEAD] - m) * .5f;
      float L = len(a);
      if (L < .2f) a = {.2f, 0, 0}, L = .2f;
      const vec3 u = a / L;
      shade({(s.j[J_HEAD].x + m.x) * .5f, y, (s.j[J_HEAD].z + m.z) * .5f}, a, vec3{-u.z, 0, u.x} * .16f, .28f, .62f * k);
      return;
    }
    vec3 w = flat(r_ - l);
    const float W_ = len(w);
    const vec3 u = W_ > .02f ? w / W_ : vec3{1, 0, 0};
    shade({m.x, y, m.z}, u * (W_ * .5f + .06f), vec3{-u.z, 0, u.x} * .10f, .42f + .3f * h, .50f * k);
    if (d > 16) return;
    for (int q = 0; q < 2; q++) {
      const vec3 f = q ? r_ : l, t = flat(s.j[q ? J_TOER : J_TOEL] - f), n = len(t) > .02f ? norm(t) : vec3{1, 0, 0};
      shade({f.x + n.x * .05f, y + .002f, f.z + n.z * .05f}, n * .13f, vec3{-n.z, 0, n.x} * .035f, .075f, .55f * k * expf(-9 * std::max(0.f, f.y - g.y)));
    }
  }
  void under(const VehS &o, float d) {  // under a vehicle: a dark box as wide as its body, which loosens as it leaves the ground
    if (d > 150) return;
    const VehSpec &s = VEH[o.kind];
    const vec3 f = qrot(o.q, {1, 0, 0}), up = qrot(o.q, {0, 1, 0});
    vec3 c = o.p, n = up;
    float h = 0;
    const bool bike = s.cls != VC_CAR;
    if (d < 60) {
      const Ground g = W.ground(o.p.x, o.p.z, o.p.y + .6f);
      h = std::max(0.f, o.p.y - g.y);
      if (h > .10f || up.y < .85f || fabsf(o.p.y - g.y) < .10f) {
        c.y = g.y;
        n = h > .10f || up.y < .85f ? g.n : up;
        if (up.y < .5f) h = 0;
      }
    }
    if (h > 6 || n.y < .3f) return;
    const vec3 a = norm(projPlane(f, n)), b = cross(a, n);
    const float lie = 1 - fabsf(up.y), hx = s.half.x * (bike ? .80f : .95f), hz = bike ? lerp(.10f, .42f, lie) : lerp(s.half.z * .93f, s.half.y, lie);
    shade(c + n * .014f, a * hx, b * hz, (bike ? .40f : .55f + .25f * s.half.y) + .5f * h, (bike ? .60f : .86f) * expf(-.75f * h) * smooth(150, 100, d));
  }

  void quad(float d, const vec3 *k, const float (*q)[2], vec3 c, float a, int kind, float seed, float size) {
    Quad o;
    o.d = d;
    uint8_t col[4] = {MB::b8(c.x), MB::b8(c.y), MB::b8(c.z), MB::b8(a)};
    for (int i = 0; i < 4; i++) o.v[i] = {k[i].x, k[i].y, k[i].z, size, {col[0], col[1], col[2], col[3]}, q[i][0], q[i][1], (float)kind, seed};
    qs.push_back(o);
  }
  // A coherent stream: camera-facing strip along a ballistic arc. The shader scrolls streaks along it and breaks it up.
  void jet(const View &v, vec3 f, vec3 p0, vec3 v0, float T, float w0, float w1, float a, float seed, int seg) {
    vec3 pa, sa;
    float ta = 0;
    for (int i = 0; i <= seg; i++) {
      float t = T * i / seg;
      vec3 p = p0 + v0 * t + vec3{0, -4.9f * t * t, 0}, sd = norm(cross(v0 + vec3{0, -9.8f * t, 0}, p - v.eye)) * lerp(w0, w1, t / T);
      if (i) {
        vec3 k[4] = {pa - sa, pa + sa, p + sd, p - sd};
        float q[4][2] = {{-1, ta}, {1, ta}, {1, t}, {-1, t}};
        float d = dot((pa + p) * .5f - v.eye, f);
        if (d > .2f) quad(d, k, q, {.90f, .95f, 1.f}, a, Fx::JET, seed, w0);
      }
      pa = p;
      sa = sd;
      ta = t;
    }
  }
#include "01a_level_jets.inc"  // inside struct EffectsArt: jets that a level has put somewhere
  void streams(const View &v, vec3 f) {
    for (auto &e : W.emit) {
      vec3 d = e.p - v.eye;
      float L = len(d);
      if (L > 110 || dot(d, f) < -5) continue;
      int hi = L < 30 ? 2 : 1;
      if (e.id) {
        if (e.now()) levelStream(v, f, e, hi);
        continue;
      }
      float T = gTime;
      if (e.kind == 0)
        for (int i = 0; i < 12; i++) {
          float q = (i - 5.5f) / 5.5f, h = sinf(i * 2.4f);
          vec3 u{q * .34f + sinf(T * 7 + i) * .03f, 1.95f + h * .34f + sinf(T * 9 + i * 1.7f) * .05f, 5.3f + cosf(i * 1.9f) * .40f};
          float t1 = (u.y + sqrtf(u.y * u.y + 19.6f * (e.p.y - .02f))) / 9.8f;
          jet(v, f, e.p, u, t1, .045f, .19f, .55f, i * .173f, 7 * hi);
        }
      if (e.kind == 4)
        for (int i = 0; i < 7; i++) {
          float a = TAU * i / 7, q = .16f + .12f * sinf(i * 2.7f);
          jet(v, f, e.p, {cosf(a) * q, 4.3f + .5f * sinf(i * 1.9f + T * 2.5f), sinf(a) * q}, .92f, .018f, .06f, .5f, i * .137f, 5 * hi);
        }
      if (e.kind == 1) {
        for (int i = 0; i < 13; i++) {
          float a = TAU * i / 13 + sinf(i * 5.f) * .2f, q = .80f + .32f * sinf(i * 2.7f);
          jet(v, f, e.p, {cosf(a) * q, 2.75f + .3f * sinf(i * 1.9f + T * 3), sinf(a) * q}, .70f, .020f, .050f, .62f, i * .137f, 6 * hi);
        }
        for (int i = 0; i < 10; i++) {
          float a = TAU * i / 10;
          vec3 q{cosf(a), 0, sinf(a)};
          jet(v, f, vec3{e.p.x, .47f, e.p.z} + q * 3.02f, q * -1.42f + vec3{0, 4.15f + .05f * sinf(T * 5 + i * 2.f), 0}, .85f, .016f, .040f, .72f,
              .5f + i * .091f, 7 * hi);
        }
        const int N = 20 * hi, V = 4;
        for (int i = 0; i < N; i++)
          for (int j = 0; j < V; j++) {  // the bowl overflowing
            vec3 k[4];
            float q[4][2];
            for (int c = 0; c < 4; c++) {
              float a = TAU * (i + (c == 1 || c == 2)) / N, t = .44f * (j + (c > 1)) / V, r2 = 1.27f + .34f * t;
              k[c] = {e.p.x + cosf(a) * r2, 1.355f - 4.9f * t * t, e.p.z + sinf(a) * r2};
              q[c][0] = a * 1.27f;
              q[c][1] = t;
            }
            vec3 m = (k[0] + k[2]) * .5f - v.eye;
            float dd = dot(m, f);
            if (dd > .2f) quad(dd, k, q, {.90f, .95f, 1.f}, .50f, Fx::SHEET, 0, .1f);
          }
      }
    }
    for (const Fx::Spout &q : fx.spout) {
      float t = gTime - q.t;
      if (t < 0 || t > 45 || len(q.p - v.eye) > 100) continue;
      float k = smooth(45, 38, t);
      for (int i = 0; i < 11; i++) {
        float a = i * 2.4f + sinf(gTime * 3 + i), o = .25f + .55f * fabsf(sinf(i * 1.9f));
        jet(v, f, q.p + vec3{0, .05f, 0}, {cosf(a) * o, (10.5f + 1.6f * sinf(i * 1.3f + gTime * 6)) * sqrtf(k), sinf(a) * o}, .82f, .07f, .30f, .6f, i * .173f,
            10);
      }
    }
  }
  void emitQuads(const View &v, bool small = true) {  // everything translucent, sorted back to front
    R.parts.clear();
    qs.clear();
    vec3 f = norm(v.at - v.eye), rt = norm(cross(f, {0, 1, 0})), up = cross(rt, f);
    for (const Fx::Glow &g : fx.glow) {
      float k = 1 - g.t / g.life;
      R.light(g.p, g.c * (k * (.85f + .15f * sinf(gTime * 31 + g.p.x))), g.r);
    }
    for (const Shade &q : shades) {
      const vec3 e = q.c - v.eye;
      const float L = len(e), A = len(q.a), B = len(q.b), ma = 1 + q.rim / A, mb = 1 + q.rim / B;
      if (dot(e, f) < -(A + B + q.rim)) continue;
      const vec3 a = q.a * ma, b = q.b * mb, m = q.c + vec3{0, L * .0006f, 0}, k[4] = {m - a - b, m + a - b, m + a + b, m - a + b};
      const float x = A * ma, z = B * mb, u[4][2] = {{-x, -z}, {x, -z}, {x, z}, {-x, z}};
      quad(0, k, u, {std::min(1.f, q.rim), 0, 0}, q.k, Fx::SHADE, B, A);
      for (int i : {0, 1, 2, 0, 2, 3}) R.parts.push_back(qs.back().v[i]);
    }
    shades.clear();
    for (long i = std::max(0L, fx.marked - Fx::MARKS); i < fx.marked; i++) {  // marks lie under everything else, so they go first
      const Fx::Mark &m = fx.marks[i % Fx::MARKS];
      float age = gTime - m.t, last = m.kind == 2 ? 5.f : 150.f;
      vec3 c = (m.a + m.b) * .5f - v.eye;
      if (age < 0 || age > last || dot(c, c) > 95 * 95 || dot(c, f) < -4) continue;
      float k = std::min(1.f, 1.6f * (1 - age / last)), d = m.disc;
      static const vec3 col[4] = {{.030f, .030f, .034f}, {.15f, .11f, .07f}, {.9f, .95f, 1}, {.022f, .020f, .018f}};
      const bool bits = m.kind == 4;
      if (bits && dot(c, c) > 45 * 45) continue;
      float lift = len(c) * .0006f;
      const vec3 sb = bits ? m.sa : m.sb;
      vec3 q[4] = {m.a - m.sa, m.b - sb, m.b + sb, m.a + m.sa};
      for (vec3 &p : q) p.y += lift;
      const float u[4][2] = {{-1, d ? -1.f : 0.f}, {-1, d ? 1.f : 0.f}, {1, d ? 1.f : 0.f}, {1, d ? -1.f : 0.f}};
      quad(0, q, u, bits ? m.sb : col[m.kind], 1, bits ? Fx::CRUMBS : Fx::MARK, (float)(i % 97), 0);
      float ka = m.ka * k * (bits ? 1 : d ? .82f : .74f), kb = m.kb * k * (bits ? 1 : d ? .82f : .74f);
      Quad &o = qs.back();
      o.v[0].c[3] = o.v[3].c[3] = MB::b8(ka);
      o.v[1].c[3] = o.v[2].c[3] = MB::b8(kb);
      for (int n : {0, 1, 2, 0, 2, 3}) R.parts.push_back(o.v[n]);
    }
    qs.clear();
    if (small) streams(v, f);
    for (const Particle &p : fx.ps) {
      if (!small) break;
      float d = dot(p.p - v.eye, f);
      if (d < .15f || d > 120) continue;
      float t = 1 - p.life / p.max, s = lerp(p.s0, p.s1, sqrtf(t));
      vec3 a, b;
      float al = p.a * (p.kind == Fx::VAPOUR ? smooth(0, .12f, t) * (1 - t) * sat(d * .45f - .4f) : p.kind == Fx::LEAF ? sat(p.life) : 1 - t * t);
      if (p.kind == Fx::DROP || p.kind == Fx::SPARK) {  // stretched along its motion on screen, never thinner than about a pixel
        float mn = d * (p.kind == Fx::SPARK ? .0011f : .0008f);
        if (s < mn) {
          al *= std::max(.35f, s / mn);
          s = mn;
        }
        vec3 q = projPlane(p.v, f);
        float l = len(q);
        if (l > .3f) {
          vec3 u = q / l;
          a = u * (s + l * (p.kind == Fx::SPARK ? .020f : .0065f));
          b = cross(f, u) * s;
        } else {
          a = rt * s;
          b = up * s;
        }
      } else if (p.kind == Fx::LEAF) {
        bool lie = p.rot >= 100;
        float r1 = lie ? p.rot * 7 : p.rot + p.life * 2.2f;
        if (lie) {
          a = vec3{cosf(r1), 0, sinf(r1)} * s;
          b = vec3{-sinf(r1), .25f, cosf(r1)} * s;
        } else {
          a = (rt * cosf(r1) + vec3{0, sinf(r1), 0}) * s;
          b = norm(cross(a, f) + f * sinf(r1 * 1.3f)) * s;
        }
      } else if (p.kind == Fx::FLAME) {
        al = p.a * sat(t * 12) * (1 - t) * (1 + .4f * t);
        a = rt * s;
        b = up * (s * 1.3f);
      } else {
        float r1 = p.rot + t * .5f;
        a = (rt * cosf(r1) + up * sinf(r1)) * s;
        b = (up * cosf(r1) - rt * sinf(r1)) * s;
      }
      vec3 k[4] = {p.p - a - b, p.p + a - b, p.p + a + b, p.p - a + b};
      static const float q[4][2] = {{-1, -1}, {1, -1}, {1, 1}, {-1, 1}};
      quad(d, k, q,
           p.kind == Fx::SPARK   ? lerp(p.c, {6, 1.5f, .3f}, t) * .1f
           : p.kind == Fx::FLAME ? p.c * lerp(vec3{1, 1, 1}, {.42f, .20f, .12f}, t)
                                 : p.c,
           al, p.kind, p.rot, s);
    }
    ord.clear();
    for (int i = 0; i < (int)qs.size(); i++) ord.push_back({-qs[i].d, i});
    std::sort(ord.begin(), ord.end());
    for (auto &o : ord)
      for (int i : {0, 1, 2, 0, 2, 3}) R.parts.push_back(qs[o.second].v[i]);
  }
};
static EffectsArt fxArt;
