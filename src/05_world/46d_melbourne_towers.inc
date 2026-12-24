  // ---- the towers of Melbourne ----
  // The model gives them an outline, a height and a colour. Here some of them step back above a podium, and most get something in front of their glass or
  // stone: fins, coloured panels, sunshades, a frame or balconies. Both views draw it, or the skyline would change on the way there.
  enum TowerFront { TF_PLAIN, TF_FINS, TF_PANELS, TF_SHADES, TF_FRAME, TF_BALCONIES };
  static constexpr float TOWER = 42;  // metres: from here on a house is a tower
  // The outline with its walls moved in by d, except where the same building goes on. Empty if there is no room for that.
  static Poly melSetBack(const Poly &p, const std::vector<uint8_t> &face, float d) {
    const size_t n = p.size();
    Poly o;
    for (size_t i = 0; i < n; i++) {  // the corner between the wall before and the wall after
      const size_t j = (i + n - 1) % n;
      const vec2 u = norm(p[i] - p[j]), v = norm(p[(i + 1) % n] - p[i]), a{u.y, -u.x}, b{v.y, -v.x};  // a, b: into the house
      const float da = face[j] == FC_INNER ? 0 : d, db = face[i] == FC_INNER ? 0 : d, D = u.x * v.y - u.y * v.x;
      if (fabsf(D) < .05f) {
        if (da != db || dot(u, v) < 0) return {};
        o.push_back(p[i] + a * da);
        continue;
      }
      const vec2 A = p[i] + a * da, B = p[i] + b * db, w = B - A;
      o.push_back(A + u * ((w.x * v.y - w.y * v.x) / D));
    }
    for (size_t i = 0; i < n; i++) {
      const vec2 was = p[(i + 1) % n] - p[i], now = o[(i + 1) % n] - o[i];
      if (dot(was, now) <= 0 || (len(was) > 4 && len(now) < 3.5f)) return {};
    }
    return fabsf(polyArea(o)) > fabsf(polyArea(p)) * .42f ? o : Poly();
  }
  // Called when the lot is planned: splits its one tier into podium and tower.
  static void melPodium(Lot &l, const MelHouse &h) {
    if (l.H < 48 || l.floors < 9 || fabsf(polyArea(l.p)) < 300) return;
    Rng r(h.b * 389 + 21);
    if (!r.chance(.75f)) return;
    Tier &base = l.tier[0], top = base;
    top.p = melSetBack(l.p, l.face, r.r(2.4f, 4));
    if (top.p.empty()) top.p = melSetBack(l.p, l.face, 1.6f);
    if (top.p.empty()) return;
    top.y0 = base.y1 = l.G + (2 + r.i(4)) * l.F + .15f;
    l.tier.push_back(top);
  }
  // Towers that touch are parts of one building in the model: they get the same number, and with it the same front. -1: not a tower.
  static const std::vector<int> &melTowers() {
    static const std::vector<int> all = [] {
      const auto &L = melLots();
      std::vector<int> o(L.size(), -1);
      auto touch = [&](const Lot &a, const Lot &b) {
        for (const vec2 &q : a.p)
          for (size_t j = 0; j < b.p.size(); j++) {
            const vec2 c = b.p[j], e = b.p[(j + 1) % b.p.size()] - c;
            const float t = clampf(dot(q - c, e) / std::max(1e-4f, dot(e, e)), 0, 1);
            if (len(q - c - e * t) < 1.2f) return true;
          }
        return false;
      };
      for (size_t i = 0; i < L.size(); i++) {
        if (L[i].H <= TOWER || L[i].floors < 6) continue;
        o[i] = (int)i;
        for (size_t j = 0; j < i; j++)
          if (o[j] >= 0 && o[j] != o[i] && (touch(L[i], L[j]) || touch(L[j], L[i]))) {
            const int from = o[i], to = o[j];
            for (int &q : o)
              if (q == from) q = to;
          }
      }
      return o;
    }();
    return all;
  }
  static int melTowerFront(const Lot &l, int group) {
    if (group < 0) return TF_PLAIN;
    //                                   plain fins panels shades frame balconies
    static const Share glass = {.16f, .38f, .56f, .70f, .84f, 1}, stone = {.22f, .36f, .36f, .48f, .58f, 1};
    return (l.mat == M_CURTAIN ? glass : stone).at(Rng(group * 211 + 9).f());
  }
  // One wall of a tower, from y0 to its roof y1. m: its facade.
  void melTowerWall(MB &m, const Lot &l, int kind, int group, float w, float y0, float y1, float room) {
    const bool curtain = l.mat == M_CURTAIN;
    const int nb = baysIn(l, upperLook(l), w), first = std::max(0, (int)ceilf((y0 - l.G) / l.F - .1f)), floors = (int)floorf((y1 - l.G) / l.F + .1f);
    const float bw = w / nb;
    Rng g(group * 97 + 31);  // the same for all walls
    static const unsigned ACCENT[] = {0xd8dad8, 0x2a2c30, 0xb08a4a, 0xb8481c, 0x8aa0a8, 0xe8e4da, 0x5a6a72};
    const unsigned accent = ACCENT[g.i(7)];
    const Finish metal = S(accent, M_METAL, .45f, 0, .35f);
    const bool crown = g.chance(.5f);
    const int hide = farView ? 16 | 12 : 16 | 4;
    switch (kind) {
      case TF_FINS: {
        const int step = curtain ? 2 + g.i(2) : 1;
        const float d = std::min(g.r(.3f, .6f), room * .3f), top = y1 + (crown ? 3.2f : .95f);
        m.st = metal;
        for (int i = 0; i <= nb; i += step) {
          const float x = clampf(i * bw, .07f, w - .07f);
          m.bbox({x - .07f, y0, 0}, {x + .07f, top, d}, hide);
          if (crown && !farView) flatWall(m, x - .07f, x + .07f, y1, top, 0);
        }
        break;
      }
      case TF_PANELS: {
        static const unsigned K[][3] = {{0x6a9a3a, 0xa8c43c, 0x2f6a4a}, {0xd8621c, 0xf0a020, 0xb8301c}, {0xe8e8e4, 0xa8acae, 0x3a3e44}, {0x2f6fb0, 0x6ab0d8, 0xe8ecee}, {0xb08a4a, 0x7a5a30, 0xd8c088}};
        const unsigned *k = K[g.i(5)];
        const int tall = 1 + g.i(3);
        const float share = g.r(.12f, .24f);
        Rng r(l.seed * 131 + (int)(w * 10) + group);
        const int wide = curtain ? 1 : 0;  // on stone they stand between the windows, as narrow strips
        for (int f = first; f < floors; f += tall)
          for (int i = 0; i < nb; i++) {
            const int c = r.i(3);
            if (!r.chance(share)) continue;
            const float a = i * bw + (wide ? .04f : 0), b = wide ? a + bw - .08f : a + .5f, y = l.G + f * l.F, t = std::min(y + tall * l.F - .06f, y1);
            m.st = S(k[c], M_PLAIN, .45f);
            flatWall(m, a, b, std::max(y + .04f, y0), t, .05f);
          }
        break;
      }
      case TF_SHADES: {
        const float d = std::min(g.r(.45f, .9f), room * .3f);
        const int step = farView ? 2 : 1;  // from afar every other one
        m.st = metal;
        for (int f = first + 1; f <= floors; f += step) {
          const float y = l.G + f * l.F - .1f;
          m.bbox({0, y, 0}, {w, y + (farView ? .22f : .12f), d}, 16 | 3 | (farView ? 8 : 0));
        }
        break;
      }
      case TF_FRAME: {
        const int across = std::max(1, (int)roundf(w / 6.4f)), up = 3 + g.i(3);
        const float d = std::min(.5f, room * .3f), t = .26f, top = crown ? y1 + 3.6f : y1 + .95f;
        m.st = S(accent, M_STONE, .7f, 0, 1);
        for (int i = 0; i <= across; i++) {
          const float x = clampf(w * i / across, t, w - t);
          m.bbox({x - t, y0, 0}, {x + t, top, d}, hide);
          if (crown) flatWallBack(m, x - t, x + t, y1, top);
        }
        for (int f = first + up; f < floors; f += up) {
          const float y = l.G + f * l.F;
          m.bbox({0, y - t, 0}, {w, y + t, d - .02f}, 16 | 3);
        }
        m.bbox({0, top - 2 * t, 0}, {w, top + .02f, d + .01f}, 3);
        break;
      }
      case TF_BALCONIES: {
        if (room < 3.2f) return;
        const float D = g.r(1.1f, 1.6f);
        const int wide = std::max(1, (int)roundf(g.r(3.2f, 5.4f) / bw)), skip = 1 + g.i(2), pitch = wide + (curtain ? 2 * skip : skip);
        const bool shift = g.chance(.4f);
        const Finish slab = S(g.chance(.6f) ? 0xdcdad4 : accent, M_STONE, .8f, 0, 1);
        static const unsigned RAIL[] = {0x9ab4b8, 0x7a9a9a, 0x5a6a72, 0xc8d0d0};
        const unsigned rail = RAIL[g.i(4)];
        const int n = std::max(1, (nb + pitch - wide) / pitch), used = n * pitch - (pitch - wide), lead = std::max(0, (nb - used) / 2);
        MB pane(&glass);
        pane.X = m.X;
        for (int f = first + 1; f < floors; f++) {
          const float y = l.G + f * l.F;
          for (int i = 0; i < n; i++) {
            const int at = lead + i * pitch + (shift && f & 1 ? (pitch - wide + 1) / 2 : 0);
            const float a = at * bw + .08f, b = std::min(w, (at + wide) * bw) - .08f;
            if (b - a < 1.6f) continue;
            m.st = slab;
            m.bbox({a, y - .12f, 0}, {b, y + .1f, D}, farView ? 16 | 3 | 8 : 16);
            if (farView) {
              m.st = S(rail, M_PLAIN, .3f);
              flatWall(m, a, b, y + .1f, y + 1.1f, D);
              continue;
            }
            pane.st = S(rail, M_PANE, .08f);
            const float z = D - .05f;
            pane.quad({a, y + .1f, z}, {b, y + .1f, z}, {b, y + 1.1f, z}, {a, y + 1.1f, z});
            pane.quad({a + .03f, y + .1f, 0}, {a + .03f, y + .1f, z}, {a + .03f, y + 1.1f, z}, {a + .03f, y + 1.1f, 0});
            pane.quad({b - .03f, y + .1f, z}, {b - .03f, y + .1f, 0}, {b - .03f, y + 1.1f, 0}, {b - .03f, y + 1.1f, z});
            m.st = S(0x9aa0a2, M_METAL, .35f, 0, .8f);
            m.bbox({a, y + 1.1f, z - .03f}, {b, y + 1.15f, z + .03f}, 3 | 16);
          }
        }
        break;
      }
      default: break;
    }
  }
  // The towers beyond the edge of the map are plain boxes. One in five gets a frame or panels, so that the skyline is of one piece.
  void melBackdropWall(vec3 p, vec3 q, float H, bool glass, int k) {
    const float a = Rng(k * 173 + 77).f(), w = len(q - p);
    if (a > .22f || w < 4) return;
    Lot l;
    l.use = US_SLAB;
    l.seed = k % 60;
    l.style = 0;
    l.mat = glass ? M_CURTAIN : M_FACADE;
    l.G = 0;
    l.F = glass ? 3.9f : 3.4f;
    l.H = H;
    const vec3 u = (q - p) * (1 / w);
    MB m = facade(p, u, cross(u, vec3{0, 1, 0}));
    const bool was = farView;
    farView = true;
    melTowerWall(m, l, glass && a < .1f ? TF_PANELS : TF_FRAME, 1000 + k, w, 0, H, 99);
    farView = was;
  }
  static void flatWallBack(MB &m, float x0, float x1, float y0, float y1) { m.quad({x1, y0, 0}, {x0, y0, 0}, {x0, y1, 0}, {x1, y1, 0}); }
  // What stands in front of the walls of a tower, in the frame of raise: y = 0 at CURB.
  void melTower(const Lot &l, size_t house) {
    const int group = melTowers()[house], kind = melTowerFront(l, group);
    if (kind == TF_PLAIN) return;
    const auto &gaps = melLaneWalls()[house];
    const bool stepped = l.tier.size() > 1;
    const Tier &t = l.tier.back();
    for (size_t i = 0; i < t.p.size(); i++) {
      const vec2 a = t.p[i], b = t.p[(i + 1) % t.p.size()];
      const float w = len(b - a);
      if (w < 3 || t.face[i] == FC_INNER || t.face[i] == FC_PARTY) continue;
      const float room = t.face[i] == FC_REAR ? gaps[i].gap : 99;
      if (room < 1.2f) continue;
      const vec3 u{(b.x - a.x) / w, 0, (b.y - a.y) / w};
      MB m = facade({a.x, CURB, a.y}, u, cross(u, vec3{0, 1, 0}));
      melTowerWall(m, l, kind, group, w, stepped ? t.y0 + .02f : l.G + .16f, t.y1, room);
    }
  }
