  // ---- upper floors, roofs and lots without a building ----
  // Fire escape with cut-out railings and gratings: cheap enough for every tenement.
  void escapeLite(MB &m, float x, float w, float base, int floors, float F, int seed) {
    const float D = 1.0f;
    Rng r(seed);
    auto iron = [&] { m.st = S(0xffffff, M_SIGN, .6f); };
    auto grate = [&](vec3 a, vec3 b, vec3 c, vec3 d, float len2) {
      iron();
      vec4 u = tGrate;
      u.z = lerp(u.x, u.z, std::min(1.f, len2 / 3.2f));
      m.quadUV(a, b, c, d, u);
    };
    for (int f = 0; f < floors; f++) {
      float y = base + f * F + .62f;
      if (farView) {
        iron();
        m.quadUV({x, y, D}, {x + w, y, D}, {x + w, y + .95f, D}, {x, y + .95f, D}, tRail);
        continue;
      }
      grate({x, y, D}, {x + w, y, D}, {x + w, y, .02f}, {x, y, .02f}, w);
      iron();
      vec4 e = tRail;
      e.z = lerp(e.x, e.z, .42f);
      m.quadUV({x, y, D}, {x + w, y, D}, {x + w, y + .95f, D}, {x, y + .95f, D}, tRail);
      m.quadUV({x, y, 0}, {x, y, D}, {x, y + .95f, D}, {x, y + .95f, 0}, e);
      m.quadUV({x + w, y, D}, {x + w, y, 0}, {x + w, y + .95f, 0}, {x + w, y + .95f, D}, e);
      m.st = S(0x1d2322, M_METAL, .6f, 0, .15f);
      m.bbox({x, y - .09f, D - .02f}, {x + w, y, D + .03f}, 16 | 3);
      for (float s : {x + .05f, x + w - .05f}) {
        m.cyl({s, y - .05f, D}, {s, y - .85f, .02f}, .018f, .018f, 4, false);
        m.bbox({s - .02f, y - .08f, 0}, {s + .02f, y - .01f, D}, 48);
      }
      if (f + 1 < floors) {
        bool fl = f & 1;
        vec3 a{fl ? x + w - .3f : x + .3f, y, .55f}, b{fl ? x + .7f : x + w - .7f, y + F, .55f};
        for (float s : {-.24f, .24f}) m.cyl(a + vec3{0, 0, s}, b + vec3{0, 0, s}, .028f, .028f, 4, false);
        vec3 k{0, 0, .22f};
        grate(a - k, a + k, b + k, b - k, 1.0f);
      } else {
        for (float s : {.25f, .6f}) m.cyl({x + w * .5f + s, y, .1f}, {x + w * .5f + s, y + F + .8f, .1f}, .018f, .018f, 4, false);
        for (int i = 1; i < 11; i++) m.cyl({x + w * .5f + .25f, y + i * .37f, .1f}, {x + w * .5f + .6f, y + i * .37f, .1f}, .012f, .012f, 3, false);
      }
      if (r.chance(.25f)) {
        m.st = S(0xa8583a, M_PLAIN, .8f);
        float p = x + r.r(.4f, w - .6f);
        m.cyl({p, y, .8f}, {p, y + .22f, .8f}, .08f, .11f, 7);
        foliage(m, {p, y + .4f, .8f}, {.16f, .2f, .14f}, 9, r, .12f, .2f);
      }
    }
    if (farView) return;
    m.st = S(0x1d2322, M_METAL, .6f, 0, .15f);
    float y = base + .62f;
    for (float s : {.3f, .7f}) m.cyl({x + s, y - 1.7f, D - .1f}, {x + s, y + .9f, D - .1f}, .02f, .02f, 4, false);
    for (int i = 0; i < 7; i++) m.cyl({x + .3f, y - 1.6f + i * .36f, D - .1f}, {x + .7f, y - 1.6f + i * .36f, D - .1f}, .013f, .013f, 3, false);
  }
  void waterTankFar(vec3 p, float s) {
    MB m = mb();
    m.X = mAt(p);
    m.st = S(0x2a2c2c, M_METAL, .7f);
    for (float x : {-1.2f, 1.2f})
      for (float z : {-1.2f, 1.2f})
        m.quad({x * s - .13f, 0, z * s - x * .1f}, {x * s + .13f, 0, z * s + x * .1f}, {x * s + .1f, 3.5f * s, z * s + x * .1f},
               {x * s - .1f, 3.5f * s, z * s - x * .1f});
    m.quad({-1.3f * s, 3.2f * s, 1.3f * s}, {1.3f * s, 3.2f * s, 1.3f * s}, {1.3f * s, 3.2f * s, -1.3f * s}, {-1.3f * s, 3.2f * s, -1.3f * s});
    m.st = S(0x6a4a34, M_WOOD, .9f);
    m.cyl({0, 3.5f * s, 0}, {0, 6.6f * s, 0}, 1.65f * s, 1.55f * s, 6, false);
    m.st = S(0x3c3834, M_ROOF);
    m.cyl({0, 6.6f * s, 0}, {0, 7.9f * s, 0}, 1.75f * s, .05f, 6, false);
  }
  // Tar, parapet and what stands on it. top: the last tier, which carries the machinery.
  void roof(const Lot &l, const Tier &t, bool top) {
    Rng r(l.seed * 7 + (int)(t.y1 * 3));
    static const unsigned tar[] = {0x3c3a38, 0x4a4744, 0x5e5850, 0x8a8a86, 0x55504a};
    unsigned rc = tar[(l.seed + (int)t.y0) % 5];
    float y = CURB + t.y1, ph = l.use == US_GARAGE ? 1.1f : l.H < 9 ? .6f : .85f;
    padPoly(t.p, y, S(rc, M_ROOF, .9f), Finish(), 0);
    size_t n = t.p.size();
    bool corn = l.use == US_TENEMENT || l.use == US_BROWNSTONE;
    for (size_t i = 0; i < n; i++) {  // parapet; tenements carry a pressed-metal cornice on the street side
      vec2 a = t.p[i], b = t.p[(i + 1) % n];
      float w = len(b - a);
      if (w < .2f) continue;
      vec3 rr{(b.x - a.x) / w, 0, (b.y - a.y) / w}, nn = cross(rr, vec3{0, 1, 0});
      MB m = facade({a.x, y, a.y}, rr, nn);
      bool front = t.face[i] >= FC_STREET && t.face[i] != FC_INNER;
      if (t.face[i] == FC_INNER || (farView && t.face[i] == FC_PARTY)) continue;
      m.st = front ? S(rgb(corn ? l.wall : l.trim) * .95f, corn ? M_BRICK : M_STONE, .9f, 0, .5f) : wallOf(l, .86f);
      flatWall(m, 0, w, 0, ph);
      if (farView) {
        if (corn && front) {
          m.st = S(l.trim, M_PLAIN, .7f);
          m.quad({0, -.1f, .02f}, {w, -.1f, .02f}, {w, .45f, .6f}, {0, .45f, .6f});
        }
        continue;
      }
      m.quad({w, 0, -.28f}, {0, 0, -.28f}, {0, ph, -.28f}, {w, ph, -.28f});
      m.st = S(rgb(l.trim) * .9f, M_STONE, .8f, 0, 1);
      m.bbox({0, ph, -.32f}, {w, ph + .08f, .04f}, 3);
      if (!front) continue;
      if (corn) {
        m.st = S(l.trim, M_PLAIN, .7f);
        m.bbox({-.03f, -.25f, 0}, {w + .03f, .1f, .22f}, 16);
        m.bbox({-.08f, .1f, 0}, {w + .08f, .36f, .5f}, 16);
        m.bbox({-.1f, .36f, -.05f}, {w + .1f, .46f, .64f});
        int nd = std::max(3, (int)(w / .8f));
        for (int k = 0; k <= nd; k++) {
          float x = lerp(.12f, w - .12f, (float)k / nd);
          m.bbox({x - .08f, -.2f, .22f}, {x + .08f, .1f, .44f}, 16 | 8);
        }
      } else if (l.mat == M_FACADE && l.style != 4 && l.style != 2) {
        m.bbox({-.05f, -.3f, 0}, {w + .05f, .05f, .3f}, 16);
        m.bbox({-.1f, .05f, 0}, {w + .1f, .22f, .45f}, 16);
      }
    }
    // room for a stair head, tanks and machines
    vec2 lo{1e9f, 1e9f}, hi{-1e9f, -1e9f}, c{0, 0};
    for (vec2 q : t.p) {
      lo = {std::min(lo.x, q.x), std::min(lo.y, q.y)};
      hi = {std::max(hi.x, q.x), std::max(hi.y, q.y)};
      c = c + q * (1.f / n);
    }
    float sx = hi.x - lo.x, sz = hi.y - lo.y;
    if (!top || sx < 5 || sz < 5) return;
    MB m = mb();
    auto on = [&](vec2 q, float pad) {
      for (float a : {-pad, pad})
        for (float b : {-pad, pad})
          if (!inside(t.p, q + vec2{a, b})) return false;
      return true;
    };
    auto box = [&](vec2 q, float hx, float hz, float h, Finish f) {
      m.st = f;
      m.bbox({q.x - hx, y, q.y - hz}, {q.x + hx, y + h, q.y + hz}, 4);
    };
    bool high = l.H > 38;
    float bx = high ? std::min(sx * .28f, 9.f) : 1.5f, bz = high ? std::min(sz * .28f, 7.f) : 1.3f, bh = high ? r.r(4, 7) : 2.6f;
    vec2 bp = high ? c : c + vec2{r.r(-.2f, .2f) * sx, r.r(-.2f, .2f) * sz};
    if (on(bp, std::max(bx, bz) * .8f)) {
      box(bp, bx, bz, bh, l.mat == M_CURTAIN ? S(l.wall, M_CORRUGATE, .7f) : wallOf(l, .92f));
      if (!farView) {
        m.st = S(0x4a4846, M_ROOF, .9f);
        m.quad({bp.x - bx - .1f, y + bh + .02f, bp.y + bz + .1f}, {bp.x + bx + .1f, y + bh + .02f, bp.y + bz + .1f},
               {bp.x + bx + .1f, y + bh + .02f, bp.y - bz - .1f}, {bp.x - bx - .1f, y + bh + .02f, bp.y - bz - .1f});
        m.st = S(0x3a4a48, M_METAL, .6f);
        m.bbox({bp.x - .45f, y, bp.y + bz}, {bp.x + .45f, y + 2.05f, bp.y + bz + .04f}, 16);
        solidBox({bp.x - bx, y, bp.y - bz}, {bp.x + bx, y + bh, bp.y + bz}, SF_BRICK);
      }
    }
    bool tank = cityDef().look == LOOK_NEW_YORK && l.mat != M_CURTAIN && l.use != US_GARAGE && l.use != US_SHED && l.floors >= 4 &&
                r.chance(l.floors > 7 ? .8f : .42f);
    if (tank) {
      float s = l.floors > 12 ? 1.25f : 1.f;
      vec3 p = high ? vec3{bp.x + bx * .3f, y + bh, bp.y} : vec3{lerp(lo.x, hi.x, r.chance(.5f) ? .27f : .73f), y, lerp(lo.y, hi.y, r.r(.3f, .7f))};
      if (on({p.x, p.z}, 1.7f)) {
        if (farView)
          waterTankFar(p, s);
        else
          waterTower(p, s);
      }
    }
    int nu = farView ? (high ? 2 : sx * sz > 350 ? 3 : 0) : clampi((int)(sx * sz / 90), 1, 7);
    for (int i = 0; i < nu; i++) {
      vec2 q{r.r(lo.x + 2, hi.x - 2), r.r(lo.y + 2, hi.y - 2)};
      float hx = r.r(.6f, high ? 2.6f : 1.2f), hz = r.r(.6f, 1.5f), h = r.r(.7f, high ? 2.6f : 1.4f);
      if (!on(q, std::max(hx, hz)) || (fabsf(q.x - bp.x) < bx + hx + .3f && fabsf(q.y - bp.y) < bz + hz + .3f)) continue;
      box(q, hx, hz, h, S(rgb(0x8c8f90) * r.r(.8f, 1.1f), M_METAL, .6f, 0, .3f));
      if (!farView && hx > .8f) {
        m.st = S(0x2a2c2e, M_METAL, .6f);
        m.cyl({q.x, y + h, q.y}, {q.x, y + h + .18f, q.y}, std::min(hx, hz) * .7f, std::min(hx, hz) * .7f, 12);
      }
    }
    if (farView) return;
    if (l.H < 34) {
      for (int i = 0; i < 2; i++) {
        vec2 q{r.r(lo.x + 1.5f, hi.x - 1.5f), r.r(lo.y + 1.5f, hi.y - 1.5f)};
        if (!on(q, 1.1f) || fabsf(q.x - bp.x) < bx + 1.3f) continue;
        box(q, .9f, .6f, .35f, S(0x9aa0a0, M_METAL, .5f, 0, .5f));
        m.st = S(0x6a8086, M_PLAIN, .08f);
        m.quad({q.x - .8f, y + .36f, q.y + .5f}, {q.x + .8f, y + .36f, q.y + .5f}, {q.x + .8f, y + .55f, q.y}, {q.x - .8f, y + .55f, q.y});
        m.quad({q.x + .8f, y + .36f, q.y - .5f}, {q.x - .8f, y + .36f, q.y - .5f}, {q.x - .8f, y + .55f, q.y}, {q.x + .8f, y + .55f, q.y});
      }
    }
    for (int i = 0; i < 3; i++) {
      vec2 q{r.r(lo.x + 1, hi.x - 1), r.r(lo.y + 1, hi.y - 1)};
      if (!on(q, .4f)) continue;
      m.st = S(i ? 0x8a8e90 : 0x6a3426, i ? M_METAL : M_BRICK, .7f, 0, .3f);
      if (i) {
        m.cyl({q.x, y, q.y}, {q.x, y + 1.1f, q.y}, .13f, .13f, 8, false);
        m.cyl({q.x, y + 1.1f, q.y}, {q.x, y + 1.4f, q.y}, .24f, .08f, 8);
      } else
        m.bbox({q.x - .35f, y, q.y - .35f}, {q.x + .35f, y + 1.9f, q.y + .35f}, 4);
    }
    if (r.chance(.5f)) {
      vec2 q{r.r(lo.x + 1, hi.x - 1), r.r(lo.y + 1, hi.y - 1)};
      if (on(q, .5f)) {
        m.st = S(0x44484a, M_METAL, .5f);
        m.cyl({q.x, y, q.y}, {q.x, y + 3, q.y}, .02f, .015f, 4, false);
        for (int i = 0; i < 4; i++)
          m.cyl({q.x - .5f + i * .06f, y + 2.9f - i * .22f, q.y}, {q.x + .5f - i * .06f, y + 2.9f - i * .22f, q.y}, .01f, .01f, 3, false);
      }
    }
  }
  // The one garage door of a building that leads somewhere: the edge it is in and its x range there. -1: none, or the plot is too shallow.
  static int garageBay(const Lot &q, int salt, float &a, float &b) {
    for (size_t i = 0; i < q.p.size(); i++)
      if (q.face[i] >= FC_STREET)
        for (auto &m : modules(q, i, salt))
          if (m.kind == MD_GARAGE) {
            vec2 A = q.p[i], r = norm(q.p[(i + 1) % q.p.size()] - A), n{-r.y, r.x};
            a = m.x + .8f;
            b = m.x + m.w - .8f;
            if (inside(q.p, A + r * a - n * (BAY_D + 1)) && inside(q.p, A + r * b - n * (BAY_D + 1))) return (int)i;
          }
    return -1;
  }
  // The solids of a building with a drive-in bay: everything but the bay, and the ramp in it.
  void carveBay(const Poly &p, int e, float a, float b, float top) {
    vec2 A = p[e], r = norm(p[(e + 1) % p.size()] - A), n{-r.y, r.x}, in = n * -1.f, l = r * -1.f, D = A - n * BAY_D,
         c = A + r * ((a + b) * .5f) - n * (BAY_D * .5f);
    Poly strip = clipPoly(p, D, n), mid = clipPoly(clipPoly(strip, A + r * a, r), A + r * b, l);
    auto put = [&](const Poly &q, float y0) {
      if (q.size() > 2 && fabsf(polyArea(q)) > .05f) solidPoly(q, y0, top, SF_BRICK);
    };
    put(clipPoly(p, D, in), 0);
    put(clipPoly(strip, A + r * a, l), 0);
    put(clipPoly(strip, A + r * b, r), 0);
    put(mid, CURB + BAY_H);
    put(clipPoly(mid, A - n * .3f, n), CURB + 3.1f);
    solid(SOL_WEDGE, {c.x, 0, c.y}, {BAY_D * .5f, 0, (b - a) * .5f}, atan2f(in.y, in.x), 0, CURB, CURB + BAY_UP, SF_CONCRETE);
  }
  static Poly bare(const Poly &p) {  // the outline without the points along its straight sides: a solid has room for six
    Poly o;
    for (size_t i = 0, n = p.size(); i < n; i++)
      if (dot(norm(p[i] - p[(i + n - 1) % n]), norm(p[(i + 1) % n] - p[i])) < .999f) o.push_back(p[i]);
    return o;
  }
  void raise(const Lot &l, int salt) {  // one building
    for (size_t ti = 0; ti < l.tier.size(); ti++) {
      const Tier &t = l.tier[ti];
      size_t n = t.p.size();
      bool ground0 = t.y0 < .1f, set = ground0 && fabsf(polyArea(t.p)) < fabsf(polyArea(l.p)) * .98f;
      Lot q = l;
      q.p = t.p;
      q.face = t.face;
      float by = CURB + t.y0, ba = 0, bb = 0;
      int bay = l.use == US_GARAGE && ground0 && !farView ? garageBay(q, salt, ba, bb) : -1;
      for (size_t i = 0; i < n; i++) {
        vec2 a = t.p[i], b = t.p[(i + 1) % n];
        float w = len(b - a);
        if (w < .06f) continue;
        vec3 r{(b.x - a.x) / w, 0, (b.y - a.y) / w}, nn = cross(r, vec3{0, 1, 0});
        MB m = facade({a.x, CURB, a.y}, r, nn);
        int f = t.face[i];
        bool front = f >= FC_STREET && f != FC_INNER && ground0, small = l.use == US_TENEMENT || l.use == US_BROWNSTONE;
        if (front) {
          if (farView) {
            m.st = wallOf(l);
            flatWall(m, 0, w, 0, l.G);
          }
          auto mods = modules(q, i, salt);
          for (size_t k = 0; k < mods.size(); k++)
            bayOpen = bay == (int)i, module(m, l, mods[k], l.seed * 97 + (int)(i * 13 + k) + salt * 5, set ? 3.f : f == FC_STREET ? WALK_ST : WALK_AV);
          if (l.floors < 1) {
            m.st = wallOf(l);
            flatWall(m, 0, w, l.G, t.y1);
            continue;
          }
          if (!farView) {
            m.st = S(l.trim, M_STONE, .7f, 0, 1);
            m.bbox({0, l.G - .08f, 0}, {w, l.G + .16f, .2f}, 16);
          }
          float y0 = l.G;
          if (!farView && small && w > 3) {  // the floor above the shops is modelled
            int nb = std::max(1, (int)roundf(w / 2.1f));
            float bw = w / nb;
            std::vector<Op> ops;
            for (int k = 0; k < nb; k++) ops.push_back({(k + .5f) * bw - .56f, 1.12f, 0});
            m.st = wallOf(l);
            Rng rg(l.seed + (int)i);
            band(m, 0, w, y0, l.F, .85f, 1.85f, ops, l.trim, 0, rg, l.seed + (int)i);
            y0 += l.F;
          }
          if (y0 < t.y1 - .1f) windows(m, l, small ? w * 3.2f / (w / std::max(1.f, roundf(w / 2.1f))) : w, 0, w, y0, t.y1);
          if (cityDef().look == LOOK_NEW_YORK && l.use == US_TENEMENT && l.floors >= 3 && w > 5 && (l.seed % 5)) {
            float ew = std::min(w * .55f, 4.2f);
            escapeLite(m, (w - ew) * .5f, ew, l.G, l.floors, l.F, l.seed);
          }
          continue;
        }
        if (f == FC_PARTY && ground0 && (small || l.use == US_LOFT || l.use == US_SHED || l.use == US_RETAIL || l.use == US_FIRE || l.floors < 9)) {
          m.st = wallOf(l, .84f);
          flatWall(m, 0, w, 0, t.y1);
          if (l.use == US_LOFT && w > 12 && l.H > 26) {
            float gw = std::min(w - 2, 17.f);
            decal(m, {(w - gw) * .5f, t.y1 - gw * .42f - 1.2f, .03f}, {gw, 0, 0}, {0, gw * .418f, 0}, tGhost[l.seed % 3]);
          }
          continue;
        }
        windows(m, l, w, 0, w, t.y0, t.y1);
        if (!farView && f == FC_REAR && small && ground0) {
          if (cityDef().look == LOOK_NEW_YORK && l.seed & 1) escapeLite(m, w * .25f, std::min(3.f, w * .5f), l.G, l.floors, l.F, l.seed + 9);
          downpipe(m, .3f, 0, t.y1);
        }
      }
      roof(l, t, ti + 1 == l.tier.size());
      if (bay >= 0)
        carveBay(t.p, bay, ba, bb, CURB + t.y1);
      else if (!farView && cellLand()) {
        const Poly o = bare(t.p);
        const size_t half = o.size() > 6 ? o.size() / 2 : o.size() - 1;
        solidPoly(Poly(o.begin(), o.begin() + half + 1), by - (ground0 ? CURB : 0), CURB + t.y1, SF_BRICK);
        if (o.size() > 6) {
          Poly rest(o.begin() + half, o.end());
          rest.push_back(o[0]);
          solidPoly(rest, by - (ground0 ? CURB : 0), CURB + t.y1, SF_BRICK);
        }
      } else if (!farView)
        solidPoly(t.p, by - (ground0 ? CURB : 0), CURB + t.y1, SF_BRICK);
      if (set) {
        padPoly(l.p, CURB + .012f, S(0x9a9288, M_PAVER, .8f), Finish(), 0);
        if (!farView) plazaFurniture(l, t);
      }
    }
    if (l.use == US_GARAGE && l.H > 14 && !farView) return;
    if ((l.use == US_LOFT || l.use == US_TENEMENT || l.use == US_RETAIL || l.use == US_SHED) && l.main && l.seed % 7 == 0 && l.H < 45)
      for (size_t i = 0; i < l.p.size(); i++)
        if (l.face[i] == FC_AVENUE && len(l.p[(i + 1) % l.p.size()] - l.p[i]) > 7.5f) {
          vec2 a = l.p[i], b = l.p[(i + 1) % l.p.size()];
          float w = std::min(len(b - a) - 1, 13.f);
          hoarding(a, b, CURB + l.H + .2f, w, l.seed % 6);
          break;
        }
  }
  void hoarding(vec2 a, vec2 b, float y, float w, int k) {  // rooftop billboard over the front of a building
    float L = len(b - a);
    vec3 r{(b.x - a.x) / L, 0, (b.y - a.y) / L}, n = cross(r, vec3{0, 1, 0});
    MB m = facade(vec3{a.x, y, a.y} - n * 1.2f, r, n);
    float x = (L - w) * .5f, h = w * .4545f, leg = 2.2f;
    decal(m, {x, leg, .02f}, {w, 0, 0}, {0, h, 0}, tBoards[k], .05f);
    m.st = S(0x2b3032, M_METAL, .6f);
    m.quad({x + w, leg, -.06f}, {x, leg, -.06f}, {x, leg + h, -.06f}, {x + w, leg + h, -.06f});
    if (farView) return;
    m.bbox({x - .12f, leg - .12f, -.05f}, {x + w + .12f, leg, .06f});
    m.bbox({x - .12f, leg + h, -.05f}, {x + w + .12f, leg + h + .12f, .06f});
    for (float q : {x - .12f, x + w}) m.bbox({q, leg, -.05f}, {q + .12f, leg + h, .06f});
    for (int i = 0; i < 4; i++) {
      float q = lerp(x + .5f, x + w - .5f, i / 3.f);
      m.cyl({q, 0, -.12f}, {q, leg + h, -.12f}, .07f, .07f, 5, false);
      m.cyl({q, 0, -2.4f}, {q, leg + h * .7f, -.12f}, .05f, .05f, 4, false);
      m.st = S(0xffe2b0, M_GLOW, .5f, .2f);
      m.box({q, leg - .3f, 1.0f}, {.16f, .04f, .06f});
      m.st = S(0x2b3032, M_METAL, .6f);
      m.cyl({q, leg - .1f, 0}, {q, leg - .35f, 1.0f}, .018f, .018f, 4, false);
    }
  }

