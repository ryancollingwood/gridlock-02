  // ---- iron lace and corner towers of Melbourne ----
  // What the boom years put in front of a house: verandahs on iron posts with a frieze of cast iron, some with a balcony on top, and little towers on the
  // corners of the streets. The plain hanging roof and what decides how deep it may be are in 46b_melbourne_houses.inc.
  enum VerandahKind { VK_HANGING, VK_POSTS, VK_BALCONY };
  inline static vec4 tMelFrieze[3], tMelRailing[2], tMelBracket;  // cast iron in white, to be tinted
  static void melLaceArt(Sheet &A) {
    const unsigned C = 0xffffff;
    auto loop = [](Paint &p, float x, float y, float r, float w, float a0 = 0, float a1 = TAU) {
      const int n = 14;
      for (int i = 0; i < n; i++) {
        const float a = lerp(a0, a1, (float)i / n), b = lerp(a0, a1, (i + 1.f) / n);
        p.line(C, x + cosf(a) * r, y + sinf(a) * r, x + cosf(b) * r, y + sinf(b) * r, w);
      }
    };
    for (int k = 0; k < 3; k++)
      tMelFrieze[k] = A.add(256, 64, [&](Paint &p) {  // one length of it repeats every 32
        p.fill(C, 0, 57, 256, 7);
        p.fill(C, 0, 36, 256, 4);
        for (int i = 0; i < 8; i++) {
          const float x = i * 32.f, c = x + 16;
          if (k == 0) {
            loop(p, c, 48, 7, 4);
            p.disc(C, x, 48, 4);
            p.disc(C, x + 32, 48, 4);
            loop(p, c, 38, 14, 5, PI, TAU);
            loop(p, c, 32, 6, 4);
            p.disc(C, c, 20, 4, 8);
          } else if (k == 1) {
            p.line(C, x, 38, c, 58, 4);
            p.line(C, c, 58, x + 32, 38, 4);
            loop(p, c - 7, 28, 7, 4);
            loop(p, c + 7, 28, 7, 4);
            p.line(C, c, 38, c, 6, 5);
            p.disc(C, c, 8, 6);
          } else {
            for (float q : {x + 8, x + 24}) p.line(C, q, 38, q, 58, 5);
            loop(p, x, 36, 20, 5, -PI * .5f, 0);
            loop(p, x + 32, 36, 20, 5, PI, PI * 1.5f);
            loop(p, c, 24, 7, 4);
            p.disc(C, x, 16, 5);
            p.disc(C, x + 32, 16, 5);
          }
        }
      });
    for (int k = 0; k < 2; k++)
      tMelRailing[k] = A.add(256, 120, [&](Paint &p) {
        p.fill(C, 0, 110, 256, 10);
        p.fill(C, 0, 4, 256, 7);
        p.fill(C, 0, 90, 256, 4);
        for (int i = 0; i < 8; i++) {
          const float x = i * 32.f, c = x + 16;
          p.fill(C, x - 3, 4, 6, 106);
          loop(p, c, 100, 6, 4);
          if (k == 0) {
            loop(p, c, 70, 11, 5);
            loop(p, c, 30, 11, 5);
            p.disc(C, c, 50, 7, 11);
          } else {
            p.line(C, c, 8, c, 90, 5);
            loop(p, c - 7, 60, 7, 4);
            loop(p, c + 7, 60, 7, 4);
            loop(p, c, 32, 12, 4);
            p.disc(C, c, 80, 6);
          }
        }
      });
    tMelBracket = A.add(80, 80, [&](Paint &p) {  // the post is on the left, the frieze above
      p.fill(C, 0, 0, 6, 80);
      p.fill(C, 0, 74, 80, 6);
      loop(p, 80, 0, 76, 7, PI * .5f, PI);
      loop(p, 22, 56, 13, 5);
      loop(p, 12, 32, 6, 4);
      loop(p, 46, 66, 6, 4);
    });
  }
  // Which corner of a house carries a tower: a corner of two streets, or a short wall that cuts it off. at: its middle, in: the way into the house.
  static bool melCorner(const Lot &l, vec2 &at, vec2 &in) {
    if (l.H > 42 || l.floors < 1 || l.mat != M_FACADE || !(l.use == US_TENEMENT || l.use == US_LOFT || l.use == US_OFFICE)) return false;
    const size_t n = l.p.size();
    auto street = [&](size_t i) { return l.face[i] == FC_STREET || l.face[i] == FC_AVENUE; };
    auto wall = [&](size_t i) { return l.p[(i + 1) % n] - l.p[i]; };
    for (size_t i = 0; i < n; i++)
      for (int cut = 0; cut < 2; cut++) {
        const size_t j = (i + 1) % n, k = (i + 1 + cut) % n;
        if (k == i || !street(i) || !street(k) || (cut && (!street(j) || len(wall(j)) > 5))) continue;
        const vec2 a = wall(i), b = wall(k), u = norm(a), v = norm(b);
        if (len(a) < 5 || len(b) < 5 || dot(u, v) > .5f || dot(u, v) < -.6f || dot(vec2{u.y, -u.x}, v) < 0) continue;
        at = cut ? (l.p[j] + l.p[k]) * .5f : l.p[j];
        in = norm(v - u);
        return true;
      }
    return false;
  }
  static bool melHasTurret(const Lot &l) {
    vec2 a, b;
    return melCorner(l, a, b) && Rng(l.seed * 71 + (int)(l.p[0].x * 3) * 13 + 5).chance(.8f);
  }
  static int melVerandahKind(const Lot &l, float depth) {
    if (depth < 1.25f || l.mat != M_FACADE || l.H > 42) return VK_HANGING;
    const bool small = l.use == US_TENEMENT;
    if (!small && !l.skin) return VK_HANGING;
    const float q = Rng(l.seed * 43 + (int)(l.p[0].x * 5) * 7 + (int)(l.p[0].y * 5) * 3).f();
    if (q > (small ? .88f : .7f)) return VK_HANGING;
    return q < .44f && l.floors >= 2 && !upperLook(l).oriel && !melHasTurret(l) ? VK_BALCONY : VK_POSTS;
  }
  // From x0 to x1 along a facade and d deep. foot: where the ground is under the outer edge at x. m: y = 0 at the level of the house. False: no room for it.
  template <class F>
  bool melIronVerandah(MB &m, const Lot &l, int kind, float x0, float x1, float d, F &&foot) {
    const float w = x1 - x0, z = d - .12f;
    const int n = std::max(1, (int)roundf(w / 3.1f));
    for (int i = 0; i <= n; i++) {
      const float y = foot(lerp(x0, x1, (float)i / n), z);
      if (y > .5f || y < -1.6f) return false;
    }
    Rng r(l.seed * 19 + (int)(l.p[0].x * 7));
    static const unsigned IRON[] = {0xf0ead8, 0x2f5a4a, 0xf0ead8, 0x6a2428, 0x2a3440, 0xe4dcc4, 0x3f6a78}, TIN[][2] = {{0x9a3a30, 0xd8ccb0}, {0x3f6a58, 0xd4ccb4}, {0x8e9698, 0x8e9698}, {0x8a4034, 0x8a4034}, {0x9aa0a0, 0x9aa0a0}};
    const vec3 iron = rgb(IRON[r.i(7)]);
    const unsigned *tin = TIN[r.i(5)];
    const int bend = r.i(3);  // of the roof: straight, bulging or hollow
    const vec4 frieze = tMelFrieze[r.i(3)], railing = tMelRailing[r.i(2)];
    const Finish solidIron = S(iron, M_METAL, .5f, 0, .1f);
    const bool two = kind == VK_BALCONY;
    const float floor_ = l.G - .35f, hi = two ? l.G + l.F - .12f : 4.12f, eave = hi - (two ? .55f : .5f);
    auto X = [&](int i) { return clampf(lerp(x0, x1, (float)i / n), x0 + .1f, x1 - .1f); };
    // lengths of lace between y and y + h along the outer edge, and round both ends
    auto lace = [&](vec4 uv, float y, float h, float unit) {
      m.st = S(iron, M_SIGN, .7f);
      for (int i = 0; i < n; i++) {
        const float a = X(i), b = X(i + 1);
        const int k = farView ? 1 : std::max(1, (int)roundf((b - a) / unit));
        for (int j = 0; j < k; j++) m.quadUV({lerp(a, b, (float)j / k), y, z}, {lerp(a, b, (j + 1.f) / k), y, z}, {lerp(a, b, (j + 1.f) / k), y + h, z}, {lerp(a, b, (float)j / k), y + h, z}, uv);
      }
      m.quadUV({x0 + .1f, y, 0}, {x0 + .1f, y, z}, {x0 + .1f, y + h, z}, {x0 + .1f, y + h, 0}, uv);
      m.quadUV({x1 - .1f, y, z}, {x1 - .1f, y, 0}, {x1 - .1f, y + h, 0}, {x1 - .1f, y + h, z}, uv);
    };
    auto brackets = [&](float y) {
      if (farView) return;
      m.st = S(iron, M_SIGN, .7f);
      const float s = .55f;
      for (int i = 0; i <= n; i++) {
        if (i < n) m.quadUV({X(i), y - s, z}, {X(i) + s, y - s, z}, {X(i) + s, y, z}, {X(i), y, z}, tMelBracket);
        if (i > 0) m.quadUV({X(i), y - s, z}, {X(i) - s, y - s, z}, {X(i) - s, y, z}, {X(i), y, z}, tMelBracket);
      }
    };
    // the iron roof: from the wall at hi to the edge at eave
    const int steps = bend && !farView ? 4 : 1, strips = farView || tin[0] == tin[1] ? 1 : std::max(1, (int)roundf(w / .8f));
    auto P = [&](int i) {
      const float t = (float)i / steps;
      return vec2{t * (d + .05f), lerp(hi, eave, bend == 0 || steps == 1 ? t : bend == 1 ? t * t : 1 - (1 - t) * (1 - t))};
    };
    for (int s = 0; s < strips; s++) {
      const float a = lerp(x0, x1, (float)s / strips), b = lerp(x0, x1, (s + 1.f) / strips);
      m.st = S(strips == 1 && tin[0] != tin[1] ? (rgb(tin[0]) + rgb(tin[1])) * .5f : rgb(tin[s & 1]), M_METAL, .6f, 0, .1f);
      for (int i = 0; i < steps; i++) {
        const vec2 p = P(i), q = P(i + 1);
        m.quad({a, q.y, q.x}, {b, q.y, q.x}, {b, p.y, p.x}, {a, p.y, p.x});
      }
    }
    if (!farView) {
      m.st = S(0x8c8474, M_WOOD, .9f);
      m.quad({x0, eave - .02f, 0}, {x1, eave - .02f, 0}, {x1, eave - .02f, d}, {x0, eave - .02f, d});
      m.st = solidIron;
      for (int i = 0; i < steps; i++) {  // the ends, closed with boards
        const vec2 p = P(i), q = P(i + 1);
        m.quad({x0, eave, p.x}, {x0, eave, q.x}, {x0, q.y, q.x}, {x0, p.y, p.x});
        m.quad({x1, eave, q.x}, {x1, eave, p.x}, {x1, p.y, p.x}, {x1, q.y, q.x});
      }
      m.bbox({x0, eave - .1f, d - .04f}, {x1, eave + .03f, d + .07f}, 0);  // the gutter
    }
    lace(frieze, eave - .5f, .48f, 1.9f);
    brackets(eave - .48f);
    if (two) {
      m.st = solidIron;
      m.bbox({x0, floor_, 0}, {x1, floor_ + .16f, d}, 16);
      if (!farView) lace(frieze, floor_ - .48f, .48f, 1.9f);
      brackets(floor_ - .46f);
      lace(railing, floor_ + .16f, .95f, 1.9f);
      if (!farView) {
        m.st = solidIron;
        m.bbox({x0 + .08f, floor_ + 1.1f, z - .04f}, {x1 - .08f, floor_ + 1.16f, z + .04f});
      }
      hold(m, {x0, floor_, 0}, {x1, floor_ + .16f, d}, SF_METAL);
      hold(m, {x0, floor_ + .16f, z - .04f}, {x1, floor_ + 1.16f, z + .04f}, SF_METAL);
    }
    hold(m, {x0, eave, 0}, {x1, eave + .3f, d}, SF_METAL);
    for (int i = 0; i <= n; i++) {
      const float x = X(i), y = foot(x, z) - .1f;
      m.st = solidIron;
      if (farView) {
        flatWall(m, x - .06f, x + .06f, y, eave, z);
        continue;
      }
      m.cyl({x, y, z}, {x, y + .85f, z}, .1f, .085f, 8, false);
      m.cyl({x, y + .85f, z}, {x, y + .95f, z}, .11f, .06f, 8, false);
      m.cyl({x, y + .95f, z}, {x, eave, z}, .055f, .045f, 7, false);
      const float cap = (two ? floor_ : eave) - 1.05f;
      m.cyl({x, cap, z}, {x, cap + .12f, z}, .05f, .1f, 7, false);
      hold(m, {x - .06f, y, z - .06f}, {x + .06f, two ? floor_ : eave, z + .06f}, SF_METAL);
    }
    if (farView) return true;
    m.st = S(0xffe6bc, M_GLOW, .5f, .3f);
    const float lamp = two ? floor_ : eave - .02f;
    for (int i = 0; i < n; i++) m.box({(X(i) + X(i + 1)) * .5f, lamp - .012f, d * .5f}, {.3f, .012f, .07f}, 0);
    return true;
  }
  // The tower on a corner: eight walls that grow out of it above the shops, one storey more than the house, and a roof of copper, slate or zinc.
  void melTurret(const Lot &l) {
    vec2 at, in;
    if (!melHasTurret(l) || !melCorner(l, at, in)) return;
    const UpperLook look = upperLook(l);
    Rng r(l.seed * 29 + (int)(at.x * 3));
    const bool small = l.use == US_TENEMENT;
    const float R = small ? r.r(1.35f, 1.65f) : r.r(1.7f, 2.2f), y0 = l.G + .9f, y1 = l.G + (l.floors + 1) * l.F + .1f, v = 2 * l.F - l.G, u = l.seed * 64.f + 32, turn = atan2f(in.y, in.x) + PI / 8;
    const vec2 c = at + in * (R * .4f);
    MB m = mb();
    m.X = mAt({c.x, CURB, c.y});
    auto V = [&](int i, float rad, float y) { return vec3{cosf(turn - i * PI / 4) * rad, y, sinf(turn - i * PI / 4) * rad}; };  // to the right, seen from outside
    auto ring = [&](float ra, float ya, float rb, float yb) {
      for (int i = 0; i < 8; i++) m.quad(V(i, ra, ya), V(i + 1, ra, ya), V(i + 1, rb, yb), V(i, rb, yb));
    };
    auto ledge = [&](float y, float h, float out) {
      ring(R, y - out * .6f, R + out, y);
      ring(R + out, y, R + out, y + h);
      ring(R + out, y + h, R - .1f, y + h);
    };
    m.st = S(l.wall, l.mat, .9f, 0, facadeParam(l.style, look.win == UW_PAIRS || look.win == UW_ROUNDS ? (int)UW_PLAIN : look.win, l.skin));
    for (int i = 0; i < 8; i++)
      m.quadUV(V(i, R, y0), V(i + 1, R, y0), V(i + 1, R, y1), V(i, R, y1), {u + i * 3.2f, y0 + v, u + i * 3.2f + 3.2f, y1 + v});
    m.st = S(l.trim, M_STONE, .8f, 0, 1);
    ring(R * .35f, l.G + .1f, R * .8f, l.G + .5f);
    ring(R * .8f, l.G + .5f, R + .1f, y0 - .1f);
    ring(R + .1f, y0 - .1f, R + .1f, y0 + .1f);
    ring(R + .1f, y0 + .1f, R, y0 + .1f);
    ledge(y1 - .15f, .3f, .28f);
    if (!farView) {
      for (int f = 1; f <= l.floors; f++) ledge(l.G + f * l.F + .1f, .16f, .09f);
      for (int i = 0; i < 8; i++) {
        const vec3 q = V(i, R, 0);
        m.cyl({q.x, y0, q.z}, {q.x, y1 - .2f, q.z}, .07f, .07f, 5, false);
      }
    }
    static const unsigned ROOF[] = {0x6fa08a, 0x4c535a, 0x8c979a, 0x5c8f80, 0x7a4034};
    m.st = S(ROOF[r.i(5)], M_METAL, .65f, 0, .1f);
    const float y = y1 + .15f, Q = R + .16f;
    float top = y;
    const int form = r.i(4);
    if (form == 0) {  // a dome, a little higher than half a ball
      const int k = farView ? 3 : 6;
      for (int i = 0; i < k; i++) {
        const float a = PI * .5f * i / k, b = PI * .5f * (i + 1) / k;
        ring(Q * cosf(a), y + Q * 1.15f * sinf(a), std::max(.05f, Q * cosf(b)), y + Q * 1.15f * sinf(b));
      }
      top = y + Q * 1.15f;
    } else if (form == 1) {  // a steep point with a flared foot
      ring(Q + .12f, y, Q * .8f, y + .5f);
      ring(Q * .8f, y + .5f, .05f, top = y + Q * 2.5f);
    } else if (form == 2) {  // a bell
      static const float K[][2] = {{1.06f, 0}, {.9f, .22f}, {.84f, .55f}, {.7f, .9f}, {.42f, 1.2f}, {.2f, 1.5f}, {.05f, 2.1f}};
      for (int i = 0; i < 6; i++) ring(Q * K[i][0], y + Q * K[i][1], Q * K[i + 1][0], y + Q * K[i + 1][1]);
      top = y + Q * 2.1f;
    } else {  // cut off, with a crest of iron
      ring(Q + .05f, y, Q * .52f, y + Q * 1.7f);
      ring(Q * .6f, y + Q * 1.7f, Q * .6f, y + Q * 1.7f + .14f);
      ring(Q * .6f, y + Q * 1.7f + .14f, .02f, top = y + Q * 1.7f + .2f);
      if (!farView) {
        const Finish roof_ = m.st;
        m.st = S(0x2c3236, M_SIGN, .7f);
        for (int i = 0; i < 8; i++) {
          vec4 e = tMelRailing[0];
          e.z = lerp(e.x, e.z, .375f);
          m.quadUV(V(i, Q * .58f, top - .06f), V(i + 1, Q * .58f, top - .06f), V(i + 1, Q * .58f, top + .4f), V(i, Q * .58f, top + .4f), e);
        }
        m.st = roof_;
      }
    }
    m.cyl({0, top - .1f, 0}, {0, top + (r.chance(.3f) ? 3.2f : 1.1f), 0}, .06f, .02f, 5, false);
    if (!farView) {
      m.cyl({0, top + .08f, 0}, {0, top + .22f, 0}, .04f, .15f, 8, false);
      m.cyl({0, top + .22f, 0}, {0, top + .36f, 0}, .15f, .04f, 8, false);
      const float q = R * .8f;
      solid(SOL_BOX, {c.x, 0, c.y}, {q, 0, q}, turn, CURB + y0, CURB + y, CURB + y, SF_BRICK);
    }
  }
