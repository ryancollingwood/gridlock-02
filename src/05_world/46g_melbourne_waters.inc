  // ---- water with a height of its own ----
  // Lakes, pools and falls that somebody has made. Ponds and rivers as the city had them are in melPonds and melSurroundings, and look as they always did.
  void melWaters(int i0, int j0, int n, bool near) {
    const CellMap &l = cellMap();
    const int i1 = std::min(i0 + n, l.GX), j1 = std::min(j0 + n, l.GZ);
    const float X0 = (float)l.X0, Z0 = (float)l.Z0;
    const Area &yarra = cityDef().river;
    auto wet = [&](int i, int j) { return l.on(i, j) && l.coverAt(i, j) == MC_WET; };
    auto mine = [&](int i, int j) {
      const size_t c = (size_t)j * l.GX + i;
      if (!wet(i, j) || !Lying::ours(l, c)) return false;
      return (l.flag[c] & CellMap::CLEAR) || l.surface(c) != CellMap::usual(-9) || Z0 + j < yarra.z0 || Z0 + j >= yarra.z1;  // else that river is drawn there
    };
    auto up = [&](int i, int j) { return l.surface((size_t)j * l.GX + i) / (float)CellMap::WET; };
    bool any = false;
    for (int j = j0 - 1; j <= j1 && !any; j++)
      for (int i = i0 - 1; i <= i1 && !any; i++) any = mine(i, j);
    if (!any) return;
    MB m = mb();
    // The colour goes with the depth, in the corners of the cells: light at the bank, dark in the middle. As few steps as one does not see.
    auto tone = [&](float t, bool clear) {
      static const vec3 LIGHT = rgb(0x7fb8a8), DARK = rgb(0x2f6470);
      return clear ? S(lerp(LIGHT, DARK, t), M_RIVER, .05f, 0, .10f) : S(0x4a4a34, M_RIVER, .05f, 0, .12f);
    };
    auto deep = [&](int i, int j) {  // at a corner of the grid
      float d = 0;
      for (int b = j - 1; b <= j; b++)
        for (int a = i - 1; a <= i; a++)
          if (wet(a, b)) d += up(a, b) - l.y[(size_t)b * l.GX + a];
      return roundf((1 - expf(-d * .25f / 1.6f)) * 16) / 16;
    };
    auto clear = [&](int i, int j) { return (l.flag[(size_t)j * l.GX + i] & CellMap::CLEAR) != 0; };
    auto put = [&](float x, float z, float y, const Finish &f, vec2 uv = {0, 0}) {
      m.st = f;
      return m.vert({X0 + x, y, Z0 + z}, {0, 1, 0}, uv);
    };
    auto flat4 = [&](uint32_t a, uint32_t b, uint32_t c, uint32_t d) { m.tri(a, b, c), m.tri(a, c, d); };
    for (int j = j0; j < j1; j++)
      for (int i = i0, e; i < i1; i = e) {
        e = i + 1;
        if (!mine(i, j)) continue;
        const float y = up(i, j), a = deep(i, j), b = deep(i, j + 1);
        const bool c = clear(i, j);
        if (deep(e, j) == a && deep(e, j + 1) == b)
          while (e < i1 && mine(e, j) && up(e, j) == y && clear(e, j) == c && deep(e + 1, j) == a && deep(e + 1, j + 1) == b) e++;
        const float A = deep(e, j), B = deep(e, j + 1);
        flat4(put((float)i, j + 1.f, y, tone(b, c)), put((float)e, j + 1.f, y, tone(B, c)), put((float)e, (float)j, y, tone(A, c)),
              put((float)i, (float)j, y, tone(a, c)));
      }
    // The ground rises from the middle of the last cell of water to the middle of the first one beside it: so far the surface goes on, or one sees a dry edge.
    for (int j = j0; j < j1; j++)
      for (int i = i0; i < i1; i++) {
        if (wet(i, j)) continue;
        const float g = l.y[(size_t)j * l.GX + i];
        for (int k = 0; k < 4; k++) {
          const int dx = k & 1 ? 1 : -1, dz = k & 2 ? 1 : -1;
          float y = -1e9f;
          bool c = false;
          for (const auto &q : {std::pair<int, int>{dx, 0}, {0, dz}, {dx, dz}})
            if (mine(i + q.first, j + q.second) && up(i + q.first, j + q.second) > y) y = up(i + q.first, j + q.second), c = clear(i + q.first, j + q.second);
          if (y < -1e8f || g < y - .05f) continue;
          const float x = i + (dx > 0) * .5f, z = j + (dz > 0) * .5f;
          auto at = [&](int a, int b) {  // a corner of this quarter: the one of the cell, the middles of its sides, or its own middle
            const int u = 2 * i + (dx > 0) + a, v = 2 * j + (dz > 0) + b;
            const float t = (u & 1) && (v & 1) ? 0
                            : u & 1            ? (deep(u / 2, v / 2) + deep(u / 2 + 1, v / 2)) / 2
                            : v & 1            ? (deep(u / 2, v / 2) + deep(u / 2, v / 2 + 1)) / 2
                                               : deep(u / 2, v / 2);
            return put(x + a * .5f, z + b * .5f, y, tone(t, c));
          };
          const uint32_t p = at(0, 1), q = at(1, 1), r = at(1, 0), s = at(0, 0);
          flat4(p, q, r, s);
        }
      }
    // Falls: from one surface down to a lower one, or to dry land that is lower.
    static const int D[4][2] = {{1, 0}, {0, 1}, {-1, 0}, {0, -1}};
    auto drop = [&](int i, int j, int k, float &low, bool &dry) {
      const int a = i + D[k][0], b = j + D[k][1];
      if (!wet(i, j) || !l.on(a, b)) return false;
      dry = !wet(a, b);
      if (!mine(i, j) && (dry || !mine(a, b))) return false;
      low = dry ? l.y[(size_t)b * l.GX + a] : up(a, b);
      return up(i, j) - low > (dry ? .1f : .05f);
    };
    for (int j = j0; j < j1; j++)
      for (int i = i0; i < i1; i++)
        for (int k = 0; k < 4; k++) {
          float low = 0, other;
          bool dry = false, dry2;
          if (!drop(i, j, k, low, dry)) continue;
          const float y = up(i, j), H = y - low, lip = std::min(.22f, H * .4f), out = dry ? .5f : lip + .06f;
          const vec3 o{(float)D[k][0], 0, (float)D[k][1]}, s{o.z, 0, -o.x};  // out over the edge, and along it
          const vec3 c{X0 + i + .5f + o.x * .5f, 0, Z0 + j + .5f + o.z * .5f};
          // At a corner that sticks out the sheets of both sides meet.
          const float l0 = drop(i, j, (k + 1) % 4, other, dry2) ? 1 : 0, l1 = drop(i, j, (k + 3) % 4, other, dry2) ? 1 : 0;
          auto P = [&](int e, float away, float h) { return c + s * (e ? .5f + l1 * away : -.5f - l0 * away) + o * away + vec3{0, h, 0}; };
          const float u = (k & 1 ? (float)i : (float)j), sag = y - lip * .45f;
          float foot = low - .04f;
          for (int b = -1; dry && b <= 1; b++)  // the land slopes: down into the ground, or one sees below it
            for (int a = 1; a <= 2; a++)
              if (const int e = i + D[k][0] * a + D[k][1] * b, f = j + D[k][1] * a + D[k][0] * b; l.on(e, f)) foot = std::min(foot, std::max(low - 3, l.y[(size_t)f * l.GX + e]));
          m.st = tone(.35f, clear(i, j));
          m.quadUV(P(0, lip, sag), P(1, lip, sag), P(1, 0, y), P(0, 0, y), {u, sag - low, u + 1, y - low});
          m.quadUV(P(0, out, foot), P(1, out, foot), P(1, lip, sag), P(0, lip, sag), {u, foot - low, u + 1, sag - low});
          if (!near) continue;
          const int a = i + D[k][0], b = j + D[k][1];
          if (!dry && mine(a, b)) {  // white water where it lands. uv: along the edge, and how far from it
            Finish f = tone((deep(a, b) + deep(a + 1, b + 1)) / 2, clear(a, b));
            f.emis = 1;
            m.st = f;
            const vec3 h{0, low + .02f, 0};
            m.quadUV(c - s * .5f + o + h, c + s * .5f + o + h, c + s * .5f + h, c - s * .5f + h, {u, 1, u + 1, 0});
          }
          float was = 0;
          bool d2 = false;
          const bool first = k & 1 ? !drop(i - 1, j, k, was, d2) : !drop(i, j - 1, k, was, d2);
          if (H > .3f && (first || (k & 1 ? i : j) % 3 == 0)) emit.push_back({EM_FALL, c + o * out + vec3{0, low, 0}});
        }
  }
