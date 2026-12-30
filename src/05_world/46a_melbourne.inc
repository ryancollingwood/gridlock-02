  // ---- Melbourne ----
  // The model's cells turned into walls, roofs and ground. Cells of one material next to each other become one big quad; glass becomes rooms or curtain wall.
  static Finish melFinish(int m) {
    static const Finish f[MM_COUNT] = {
        S(0x5a5a5a, M_STONE, .9f, 0, .5f),     // core
        S(0xffffff, M_SHOPWIN, .1f),           // shop
        S(0x2a3034, M_CURTAIN, .1f, 0, .375f), S(0x3a5a78, M_CURTAIN, .1f, 0, .625f), S(0x3a6068, M_CURTAIN, .1f, 0, 0), S(0x9ab0b4, M_CURTAIN, .1f, 0, .25f),
        S(0x4a3a26, M_CURTAIN, .1f, 0, .125f), S(0x3a5a4a, M_CURTAIN, .1f, 0, .5f),    // dark, blue, teal, grey, bronze, green glass
        S(0xe6e4de, M_STONE, .8f, 0, .9f),     S(0xd8cba8, M_STONE, .85f, 0, .4f),     S(0xb4b6b6, M_STONE, .8f, 0, .9f),
        S(0x94928c, M_STONE, .9f, 0, .4f),     S(0x5c6064, M_STONE, .8f, 0, .9f),      S(0x2c2e32, M_STONE, .7f, 0, .9f),
        S(0x8a4632, M_BRICK, .9f),             S(0xa8694a, M_BRICK, .9f),              S(0x5e4638, M_BRICK, .9f),
        S(0xb89a74, M_STONE, .9f, 0, .4f),     S(0x9a7650, M_WOOD, .8f),               S(0xd2a02c, M_PLAIN, .6f),
        S(0x2c3c68, M_PLAIN, .6f),             S(0x6f8f78, M_PLAIN, .7f),              S(0x7ab0d0, M_PLAIN, .5f),
        S(0x3a9aa0, M_PLAIN, .5f),             S(0xcc7030, M_PLAIN, .6f),              S(0xa83028, M_PLAIN, .6f),
        S(0xc87890, M_PLAIN, .6f),             S(0x9aa0a4, M_METAL, .45f, 0, .6f),     S(0xffe2a8, M_GLOW, .5f, .35f),
        S(0x47602c, M_GRASS, .95f),            S(0x55585c, M_STONE, .85f, 0, .2f),     S(0xcab888, M_STONE, .95f, 0, .3f)};
    return f[m < MM_COUNT ? m : 0];
  }
  // What covers the ground, as a finish. part: the strip of a footway along the road is its bluestone kerb.
  static Finish melCover(int c, bool kerb = false) {
    if (kerb) return S(0x4c5054, M_STONE, .85f, 0, .1f);
    switch (c) {
      case MC_ROAD:
      case MC_TRACK:
        return S(0x808080, M_ASPHALT, .9f);
      case MC_WALK:
        return S(0x74787c, M_SIDEWALK, .85f);
      case MC_PLAZA:
        return S(0xa89070, M_PAVER, .85f);
      case MC_GRASS:
        return S(0x5a7034, M_GRASS, .95f);
      case MC_DIRT:
        return S(0x8a7a5e, M_ROCK, .95f);
      case MC_WET:
        return S(0x4a463a, M_ROCK, .95f);
      default:
        return S(0x74726c, M_STONE, .9f, 0, .3f);
    }
  }
  // One box of the model as a grid: cells of size s metres on the map and h half metres up, 0 empty, otherwise material + 1, with a border of one cell all round.
  struct MelGrid {
    int nx, nz, ny, s, h;
    float x0, z0, y0;  // y0: height of the lowest cells
    std::vector<uint8_t> v;
    std::vector<float> low;  // ground beside each column
    uint8_t &at(int x, int z, int y) { return v[(size_t)((z + 1) * (nx + 2) + x + 1) * (ny + 2) + y + 1]; }
    float &floor(int x, int z) { return low[(z + 1) * (nx + 2) + x + 1]; }
    MelGrid(int i0, int j0, int n, int step, int up)
        : nx(n / step), nz(n / step), s(step), h(up), x0((float)cellMap().X0 + i0), z0((float)cellMap().Z0 + j0), y0(cellMap().Y0) {
      const CellMap &l = cellMap();
      ny = (l.H2 + h - 1) / h;
      v.assign((size_t)(nx + 2) * (nz + 2) * (ny + 2), 0);
      low.assign((nx + 2) * (nz + 2), 0);
      std::vector<uint8_t> share(ny + 2);
      for (int z = -1; z <= nz; z++)
        for (int x = -1; x <= nx; x++) {
          uint8_t *col = &at(x, z, 0);
          if (s > 1) std::fill(share.begin(), share.end(), (uint8_t)0);
          float g = 1e9f;
          for (int b = 0; b < s; b++)
            for (int a = 0; a < s; a++) {
              const int i = i0 + x * s + a, j = j0 + z * s + b;
              if (!l.on(i, j)) {
                g = std::min(g, 0.f);
                continue;
              }
              const int c = j * l.GX + i;
              g = std::min(g, l.y[c]);
              for (uint32_t k = l.stand.first[c]; k < l.stand.first[c + 1]; k++) {
                const auto &r = l.stand.run[k];
                if (s == 1 && h == 1)
                  std::fill(col + r.a, col + r.b, (uint8_t)(r.m + 1));
                else
                  for (int y = r.a / h; y <= (r.b - 1) / h; y++) {
                    if (r.m != MM_CORE || !col[y]) col[y] = (uint8_t)(r.m + 1);
                    share[y] = (uint8_t)(share[y] + 1);
                  }
              }
            }
          if (s > 1)
            for (int y = 0; y < ny; y++)
              if (share[y] < s * s / 2) col[y] = 0;
          floor(x, z) = g;
        }
    }
  };
  // Finds the slopes and curves that the model could only build as steps, such as domes, spires, arches and walls at an angle, and says where their surface
  // really runs. Nothing is marked by hand. The model is cut into flat slices, and the outline of each is followed from corner to corner. On steps the
  // corners take turns, out, in, out, in; round a window, a pillar or a set-back two of a kind follow each other. Steps are replaced by the line through the
  // middle of every tread and riser, and everything else stays as sharp as it was.
  struct MelRound {
    static const int E = 21;             // cells known all round the tile, so that both sides of its border come to the same answer
    int nx, nz, ny = 0;
    float s, u;
    std::vector<uint8_t> f;
    std::vector<int> seen;
    std::vector<uint8_t> twice;  // corners on steps in more than one direction
    std::vector<vec3> off;
    bool full(int x, int z, int y) const {
      if (y >= ny || x < -E || z < -E || x >= nx + E || z >= nz + E) return false;
      return f[((size_t)(z + E) * (nx + 2 * E) + x + E) * ny + std::max(0, y)];
    }
    MelRound(int i0, int j0, const MelGrid &g) : nx(g.nx), nz(g.nz), s((float)g.s), u(.5f * g.h) {
      const CellMap &l = cellMap();
      auto each = [&](auto &&fn) {
        for (int z = -E; z < nz + E; z++)
          for (int x = -E; x < nx + E; x++) {
            const int i = i0 + x * g.s + g.s / 2, j = j0 + z * g.s + g.s / 2;
            if (l.on(i, j)) fn(((size_t)(z + E) * (nx + 2 * E) + x + E) * ny, j * l.GX + i);
          }
      };
      int top = 0;
      each([&](size_t, int c) {
        if (l.stand.first[c + 1] > l.stand.first[c]) top = std::max(top, (int)l.stand.run[l.stand.first[c + 1] - 1].b);
      });
      if (!top) return;
      ny = top / g.h + 2;
      f.assign((size_t)(nx + 2 * E) * (nz + 2 * E) * ny, 0);
      each([&](size_t at, int c) {
        uint8_t *o = &f[at];
        for (uint32_t k = l.stand.first[c]; k < l.stand.first[c + 1]; k++)
          for (int y = l.stand.run[k].a / g.h; y <= (l.stand.run[k].b - 1) / g.h; y++) o[y] = 1;
        const int land = std::max(0, std::min(ny - 1, (int)ceilf((l.y[c] - l.Y0) / u)));
        std::fill(o, o + land, o[land]);  // walls go on below the ground
      });
      seen.assign((size_t)(nx + 5) * (nz + 5) * (ny + 1), -1);
      twice.assign(seen.size(), 0);
    }
    size_t id(int x, int z, int y) const { return ((size_t)(z + 2) * (nx + 5) + x + 2) * (ny + 1) + y; }
    bool inside(int x, int z, int y) const { return ny && y >= 1 && y <= ny && x >= -2 && z >= -2 && x <= nx + 2 && z <= nz + 2; }
    // How far the corner of a cell has to move. Where the surface slants two ways at once, half of the way is that of its neighbours: slices alone leave dimples.
    vec3 move(int x, int z, int y) {
      const vec3 own = slide(x, z, y);
      if (!inside(x, z, y) || !twice[id(x, z, y)]) return own;
      static const int D[6][3] = {{1, 0, 0}, {-1, 0, 0}, {0, 1, 0}, {0, -1, 0}, {0, 0, 1}, {0, 0, -1}};
      vec3 sum;
      int n = 0;
      for (auto &d : D) {
        int k = 0;  // the edge to that neighbour lies on the surface when the four cells around it differ
        for (int i = 0; i < 4; i++) {
          const int a = i & 1, b = i >> 1;
          k += d[0] ? full(x - (d[0] < 0), z - a, y - b) : d[1] ? full(x - a, z - (d[1] < 0), y - b) : full(x - a, z - b, y - (d[2] < 0));
        }
        if (k == 0 || k == 4) continue;
        sum += slide(x + d[0], z + d[1], y + d[2]) + vec3{d[0] * s, d[2] * u, d[1] * s};
        n++;
      }
      return n ? (own + sum * (1.f / n)) * .5f : own;
    }
    vec3 slide(int x, int z, int y) {
      if (!inside(x, z, y)) return {};
      const size_t at = id(x, z, y);
      int &id = seen[at];
      if (id >= 0) return id ? off[id - 1] : vec3();
      id = 0;
      vec3 sum;
      int planes = 0;
      for (int w = 0; w < 3; w++) {
        vec2 q;
        int n = 0;
        for (int side = 0; side < 2; side++) {
          vec2 o;
          const int c0 = (w == 0 ? x : w == 1 ? y : z) - side;  // one slice, square to the axis w (0 x, 1 y, 2 z), through the cells of layer c0
          auto in = [&](int a, int b) { return w == 0 ? full(c0, a, b) : w == 1 ? full(a, b, c0) : full(a, c0, b); };
          const MelSteps<decltype(in)> c{in, s, s, w == 1 ? s : u};
          if (c.move(w == 0 ? z : x, w == 1 ? z : y, o)) q = q + o, n++;
        }
        if (!n) continue;
        q = q * (1.f / n);
        sum += w == 0 ? vec3{0, q.y, q.x} : w == 1 ? vec3{q.x, 0, q.y} : vec3{q.x, q.y, 0};
        planes++;
      }
      if (!planes) return {};
      twice[at] = planes > 1;
      sum = sum * (1.f / planes);
      const float k = len(sum);
      if (k < .01f) return {};
      off.push_back(k > .8f * s ? sum * (.8f * s / k) : sum);
      id = (int)off.size();
      return off.back();
    }
    // The middle of the directions of the faces that meet at a corner, as they lie after it all has moved.
    vec3 normal(int x, int z, int y, vec3 face) {
      vec3 sum;
      auto P = [&](int a, int b, int c) { return vec3{a * s, c * u, b * s} + move(a, b, c); };
      for (int k = 0; k < 4; k++) {
        const int i = k & 1, j = k >> 1;
        auto add = [&](bool in, bool out, vec3 a, vec3 b, vec3 c, vec3 d, vec3 to) {
          if (in == out) return;
          vec3 n = cross(c - a, d - b);
          if (dot(n, to) < 0) n = n * -1.f;
          n = norm(out ? n * -1.f : n);
          if (dot(n, face) > .55f) sum += n;
        };
        const int X = x - i, Z = z - j, Y = y - j;
        add(full(X, Z, y - 1), full(X, Z, y), P(X, Z, y), P(X + 1, Z, y), P(X + 1, Z + 1, y), P(X, Z + 1, y), {0, 1, 0});
        add(full(x - 1, z - i, Y), full(x, z - i, Y), P(x, z - i, Y), P(x, z - i + 1, Y), P(x, z - i + 1, Y + 1), P(x, z - i, Y + 1), {1, 0, 0});
        add(full(X, z - 1, Y), full(X, z, Y), P(X, z, Y), P(X + 1, z, Y), P(X + 1, z, Y + 1), P(X, z, Y + 1), {0, 0, 1});
      }
      return dot(sum, sum) > 1e-6f ? norm(sum) : face;
    }
  };
  // A lamp in the model is a whole glowing block. One that stands alone is a lantern; rows and panels of them stay as they are.
  static bool melLantern(MelGrid &g, int x, int z, int y) {
    if (g.s != 1 || g.at(x, z, y) != MM_LAMP + 1) return false;
    int a = y, b = y;
    while (a > 0 && g.at(x, z, a - 1) == MM_LAMP + 1) a--;
    while (b + 1 < g.ny && g.at(x, z, b + 1) == MM_LAMP + 1) b++;
    if (b - a > 3) return false;
    for (int h = a; h <= b; h++) {
      int wall = 0;  // set into a wall it is a lit window
      for (int d = 0; d < 4; d++) {
        const int X = x + (d == 0) - (d == 1), Z = z + (d == 2) - (d == 3);
        const int o = X < -1 || Z < -1 || X > g.nx || Z > g.nz ? 0 : g.at(X, Z, h);
        if (o == MM_LAMP + 1) return false;
        wall += o > 0;
      }
      if (wall > 1) return false;
    }
    return true;
  }
  void melLanterns(MelGrid &g) {
    MB m = mb();
    for (int z = 0; z < g.nz; z++)
      for (int x = 0; x < g.nx; x++)
        for (int y = 0; y < g.ny; y++) {
          if (!melLantern(g, x, z, y)) continue;
          int b = y;
          while (b + 1 < g.ny && g.at(x, z, b + 1) == MM_LAMP + 1) b++;
          const float y0 = g.y0 + y * .5f, y1 = g.y0 + (b + 1) * .5f, c = (y0 + y1) * .5f, X = g.x0 + x + .5f, Z = g.z0 + z + .5f;
          m.st = S(0x2c2e32, M_METAL, .5f);
          const bool under = y > 0 && g.at(x, z, y - 1), over = b + 1 < g.ny && g.at(x, z, b + 1);
          m.bbox({X - .04f, under || !over ? y0 : c, Z - .04f}, {X + .04f, over ? y1 : c, Z + .04f}, 0);
          const int dx = g.at(x + 1, z, y) ? 1 : g.at(x - 1, z, y) ? -1 : 0, dz = dx ? 0 : g.at(x, z + 1, y) ? 1 : g.at(x, z - 1, y) ? -1 : 0;
          if (dx || dz)
            m.bbox({X + std::min(0, dx) * .5f - .03f, c + .2f, Z + std::min(0, dz) * .5f - .03f}, {X + std::max(0, dx) * .5f + .03f, c + .26f, Z + std::max(0, dz) * .5f + .03f}, 0);
          m.bbox({X - .2f, c + .2f, Z - .2f}, {X + .2f, c + .27f, Z + .2f}, 0);
          m.st = melFinish(MM_LAMP);
          m.bbox({X - .15f, c - .24f, Z - .15f}, {X + .15f, c + .2f, Z + .15f}, 0);
          y = b;
        }
  }
  // One face of a cell on such a slope.
  static void melSlope(MB &m, MelRound &round, const vec3 *v, const int (*at)[3], int mat, float floor) {
    vec3 n[4], mid, face = cross(v[2] - v[0], v[3] - v[1]);
    if (len(face) < 1e-3f) return;
    face = norm(face);
    for (int i = 0; i < 4; i++) n[i] = round.normal(at[i][0], at[i][1], at[i][2], face), mid += n[i];
    mid = norm(mid);
    m.st = melFinish(mat);
    vec2 uv[4];
    const bool roof = fabsf(mid.y) > .6f, glass = melGlass(mat);
    if (glass && roof) m.st = S(m.st.col, M_PLAIN, .5f);
    if (mat <= MM_SHOP && roof) m.st = S(0x6a7076, M_ROOF, .8f);
    const float yaw = roundf(atan2f(mid.x, mid.z) / (PI / 8)) * (PI / 8);
    for (int i = 0; i < 4; i++)
      uv[i] = roof ? vec2{v[i].x, v[i].z} : vec2{v[i].x * cosf(yaw) - v[i].z * sinf(yaw) + 2048, glass ? v[i].y + 64 : mat == MM_SHOP ? v[i].y - floor : v[i].y};
    const uint32_t a = m.vert(v[0], n[0], uv[0]);
    for (int i = 1; i < 4; i++) m.vert(v[i], n[i], uv[i]);
    if (len(v[2] - v[0]) <= len(v[3] - v[1])) {
      m.tri(a, a + 1, a + 2);
      m.tri(a, a + 2, a + 3);
    } else {
      m.tri(a, a + 1, a + 3);
      m.tri(a + 1, a + 2, a + 3);
    }
  }
  // Every face of the grid that has air in front of it, stepped slopes made smooth, and stepped borders on what one walks on.
  void melWalls(MelGrid &g, bool fine, int i0, int j0) {
    MB m = mb();
    MelRound round(i0, j0, g);
    const float U = .5f * g.h;
    std::vector<uint8_t> mask;
    auto Y = [&](int y) { return g.y0 + y * U; };
    std::vector<MelCorner> seam(fine ? (g.nx + 1) * (g.nz + 1) : 0);
    for (size_t k = 0; k < seam.size(); k++) seam[k] = melCorner(i0 + (int)k % (g.nx + 1), j0 + (int)k / (g.nx + 1));
    // face: 0 -x, 1 +x, 2 -z, 3 +z, 4 down, 5 up; a, b run along the face, c is its layer
    for (int face = 0; face < 6; face++) {
      const int ax = face >> 1, sd = face & 1 ? 1 : -1, nc = ax == 0 ? g.nx : ax == 1 ? g.nz : g.ny, na = ax == 0 ? g.nz : g.nx, nb = ax == 2 ? g.nz : g.ny;
      for (int c = 0; c < nc; c++) {
        mask.assign(na * nb, 0);
        bool any = false;
        for (int q = 0; q < (ax == 2 ? nb : na); q++)
          for (int p = 0; p < (ax == 2 ? na : nb); p++) {
            const int a = ax == 2 ? p : q, b = ax == 2 ? q : p, x = ax == 0 ? c : a, z = ax == 0 ? a : ax == 1 ? c : b, y = ax == 2 ? c : b;
            const uint8_t v = g.at(x, z, y);
            const int X_ = x + (ax == 0 ? sd : 0), Z_ = z + (ax == 1 ? sd : 0), Y_ = y + (ax == 2 ? sd : 0);
            if (!v || (g.at(X_, Z_, Y_) && !melLantern(g, X_, Z_, Y_)) || melLantern(g, x, z, y)) continue;
            if (Y(y + 1) < (ax == 2 ? g.floor(x, z) : g.floor(x + (ax == 0 ? sd : 0), z + (ax == 1 ? sd : 0))) - (fine ? .02f : 2.f)) continue;
            if (face == 4 && Y(y) < g.floor(x, z) + .3f) continue;
            {
              const int k = c + (sd > 0), t = ax == 2 ? face == 5 : face == 0 || face == 3;  // corners in the order of the big faces below
              const float low = g.floor(x, z);
              vec3 P[4];
              int at[4][3];
              bool on = false, border = false;
              for (int i = 0; i < 4; i++) {
                const int e = (i == 1 || i == 2) == (ax == 2 || t), o = ax == 2 ? (i < 2) == t : i > 1;
                const int X = ax == 0 ? k : a + e, Z = ax == 0 ? a + e : ax == 1 ? k : b + o, H = ax == 2 ? k : b + o;
                P[i] = {g.x0 + X * (float)g.s, Y(H), g.z0 + Z * (float)g.s};
                vec3 by = round.move(X, Z, H);
                if (std::max({g.floor(X - 1, Z - 1), g.floor(X, Z - 1), g.floor(X - 1, Z), g.floor(X, Z)}) > P[i].y - 3) by.y = 0;  // what can be walked on stays where the feet expect it
                if (fine && face == 5 && dot(by, by) < 1e-6f) {
                  const vec2 o = melBorder([&](int i, int j) { return melTop(i, j, H); }, i0 + X, j0 + Z);
                  by = {o.x, 0, o.y};
                  border |= dot(o, o) > 1e-6f;
                }
                if (const MelCorner *q = fine ? &seam[Z * (g.nx + 1) + X] : nullptr;
                    q && q->mixed && (H == q->top || H == q->top - 1) && melStays(melBlend(i0 + X, j0 + Z)))
                  by = {};  // it keeps its corners, as the land round it does
                if (fine)  // the upper edge, and the lower one with it, so that the side stays upright
                  if (const MelCorner &q = seam[Z * (g.nx + 1) + X]; dot(q.by, q.by) > 1e-6f && (H == q.top || H == q.top - 1))
                    by = {q.by.x, 0, q.by.y}, border = true;
                on |= dot(by, by) > 1e-6f;
                P[i] += by;
                at[i][0] = X, at[i][1] = Z, at[i][2] = H;
              }
              if (on) {
                int mat = v - 1;
                for (int i = 0; i < 27 && mat == MM_CORE; i++)  // the filling shows between the steps: it takes after what lies on it
                  if (const int o = g.at(std::max(-1, std::min(g.nx, x + i % 3 - 1)), std::max(-1, std::min(g.nz, z + i / 9 - 1)), y + i / 3 % 3 - 1); o > 1) mat = o - 1;
                const size_t had = m.out->v.size();
                melSlope(m, round, P, at, mat, low);
                for (size_t i = had; border && i < m.out->v.size(); i++) m.out->v[i].c[3] = FITTED;
                continue;
              }
            }
            mask[b * na + a] = v;
            any = true;
          }
        if (!any) continue;
        for (int b = 0; b < nb; b++)
          for (int a = 0; a < na; a++) {
            const uint8_t v = mask[b * na + a];
            if (!v) continue;
            int w = 1, h = 1;
            while (a + w < na && mask[b * na + a + w] == v) w++;
            for (; b + h < nb; h++) {
              bool same = true;
              for (int k = 0; k < w && same; k++) same = mask[(b + h) * na + a + k] == v;
              if (!same) break;
            }
            for (int q = 0; q < h; q++) std::fill(&mask[(b + q) * na + a], &mask[(b + q) * na + a] + w, (uint8_t)0);
            const int mat = v - 1;
            m.st = melFinish(mat);
            const float s = (float)g.s, a0 = a * s, a1 = (a + w) * s, k = (c + (sd > 0)) * (ax == 2 ? U : s);
            if (ax == 2) {
              const float y = g.y0 + k, X0 = g.x0 + a0, X1 = g.x0 + a1, Z0 = g.z0 + b * s, Z1 = g.z0 + (b + h) * s;
              if (melGlass(mat) || mat <= MM_SHOP)
                m.st = S(0x6a7076, M_ROOF, .8f);
              else if (sd > 0 && mat != MM_HEDGE && mat != MM_WOOD && w * h * s * s > 30 && y > g.floor(a, b) + MEL_ROOF)
                m.st = S(m.st.col * .82f, M_ROOF, .9f);
              if (sd > 0)
                m.quad({X0, y, Z1}, {X1, y, Z1}, {X1, y, Z0}, {X0, y, Z0});
              else
                m.quad({X0, y, Z0}, {X1, y, Z0}, {X1, y, Z1}, {X0, y, Z1});
              continue;
            }
            const float y0 = Y(b), y1 = Y(b + h);
            vec3 A, B;
            if (face == 0) A = {g.x0 + k, 0, g.z0 + a0}, B = {g.x0 + k, 0, g.z0 + a1};
            if (face == 1) A = {g.x0 + k, 0, g.z0 + a1}, B = {g.x0 + k, 0, g.z0 + a0};
            if (face == 2) A = {g.x0 + a1, 0, g.z0 + k}, B = {g.x0 + a0, 0, g.z0 + k};
            if (face == 3) A = {g.x0 + a0, 0, g.z0 + k}, B = {g.x0 + a1, 0, g.z0 + k};
            const float W = a1 - a0, u = face == 0 || face == 3 ? a0 : -a1;
            const vec3 P0{A.x, y0, A.z}, P1{B.x, y0, B.z}, P2{B.x, y1, B.z}, P3{A.x, y1, A.z};
            if (mat == MM_SHOP) {
              const float f = std::max(y0, g.floor(ax == 0 ? c : a, ax == 0 ? a : c));
              m.quadUV(P0, P1, P2, P3, {u + 64, y0 - f, u + 64 + W, y1 - f});
            } else if (melGlass(mat)) {
              if (fine && (W < 3 || y1 - y0 < 3)) m.st = S(0xffffff, M_WINDOW, .1f);
              m.quadUV(P0, P1, P2, P3, {u + 1024, y0 + 64, u + 1024 + W, y1 + 64});
            } else
              m.quad(P0, P1, P2, P3);
          }
      }
    }
  }
  // The land between the middles of the cells, exactly as the wheels feel it. deck: the upper layer instead.
  void melGround(int i0, int j0, int n, int step, bool deck) {
    const CellMap &l = cellMap();
    MB m = mb();
    auto cls = [&](int i, int j) { return deck ? (l.deckAt(i, j) ? l.deckCover(i, j) : 0) : !l.on(i, j) ? (int)MC_GRASS : l.flag[j * l.GX + i] & 15; };
    auto high = [&](float u, float v) {  // u, v: in cells, .5 is the middle of the first one
      if (deck) return CellMap::tri(l.dy, l.bw, l.bh, u - l.bx - .5f, v - l.bz - .5f);
      const float y = l.landAt(u - .5f, v - .5f);
      // Flat under the start of a bridge (CellMap::shore) the land would shimmer through the deck: draw it lower, but not where it meets the road.
      const int i = (int)floorf(u), j = (int)floorf(v), i_ = (int)ceilf(u) - 1, j_ = (int)ceilf(v) - 1;
      for (int b : {j, j_})
        for (int a : {i, i_})
          if (!l.deckAt(a, b) || l.roofAt(a, b)) return y;
      return y > l.deckY(i, j) - .06f ? std::min(y, l.deckY(i, j) - .06f) : y;
    };
    auto road = [&](int c) { return c == MC_ROAD || c == MC_TRACK; };
    auto put = [&](float u, float v, float d, const Finish &f) {
      m.st = f;
      auto V = [&](float a, float b) {
        const float e = .5f, y = high(a, b);
        const vec3 nn{high(a - e, b) - high(a + e, b), 2 * e, high(a, b - e) - high(a, b + e)};
        return m.vert({l.X0 + a, y, l.Z0 + b}, nn, {l.X0 + a, l.Z0 + b});
      };
      const uint32_t a = V(u, v), b = V(u + d, v), c = V(u, v + d), e = V(u + d, v + d);
      m.tri(a, e, b);
      m.tri(a, c, e);
    };
    auto half = [&](float u, float v, float d, int dx, int dz, bool outer, const Finish &f) {  // the half of that square towards the corner dx, dz, or the other
      m.st = f;
      vec2 q[3] = {{u + (dx > 0) * d, v + (dz < 0) * d}, {u + (dx < 0) * d, v + (dz > 0) * d}, {u + ((dx > 0) == outer) * d, v + ((dz > 0) == outer) * d}};
      if ((q[1].x - q[0].x) * (q[2].y - q[0].y) - (q[1].y - q[0].y) * (q[2].x - q[0].x) > 0) std::swap(q[0], q[1]);
      uint32_t k[3];
      for (int i = 0; i < 3; i++) {
        const float e = .5f, a = q[i].x, b = q[i].y;
        k[i] = m.vert({l.X0 + a, high(a, b), l.Z0 + b}, {high(a - e, b) - high(a + e, b), 2 * e, high(a, b - e) - high(a, b + e)}, {l.X0 + a, l.Z0 + b});
      }
      m.tri(k[0], k[1], k[2]);
    };
    if (step > 1) {
      for (int j = 0; j < n; j += step)
        for (int i = 0; i < n; i += step) {
          const int c = cls(i0 + i + step / 2, j0 + j + step / 2);
          if (c || !deck) put((float)i0 + i, (float)j0 + j, (float)step, melCover(c));
        }
      return;
    }
    auto steep = [&](int i, int j) {
      const float p = high((float)i, (float)j), q = high(i + 1.f, (float)j), r = high((float)i, j + 1.f), t = high(i + 1.f, j + 1.f);
      return std::max({p, q, r, t}) - std::min({p, q, r, t}) > 1.1f;
    };
    auto kind = [&](int i, int j) {  // water is drawn cell by cell, so its bed is, too
      const int c = cls(i, j);
      return c == MC_TRACK ? (int)MC_ROAD : c == MC_WET ? -1 : c;
    };
    const int nc = n + 3;  // corners along one side, with one more all round for the kerbs
    std::vector<vec2> shift(nc * nc);
    auto shifted = [&](int i, int j) -> vec2 & { return shift[(j + 1) * nc + i + 1]; };
    for (int j = -1; j <= n + 1; j++)
      for (int i = -1; i <= n + 1; i++) {
        const int a = i0 + i, b = j0 + j;
        const MelCorner q = melCorner(a, b);
        if (q.mixed) {
          shifted(i, j) = q.by;
          continue;
        }
        const vec2 o = q.layer == (deck ? 2 : 1) ? q.by : melBorder(kind, a, b);
        if (dot(o, o) > 1e-6f && !steep(a - 1, b - 1) && !steep(a, b - 1) && !steep(a - 1, b) && !steep(a, b)) shifted(i, j) = o;
      }
    struct Part {
      vec2 v[32];
      int n = 0;
    };
    auto keep = [](const Part &c, float x, float y, float d) {  // where x * u + y * v >= d
      Part o;
      for (int i = 0; i < c.n; i++) {
        const vec2 a = c.v[i], b = c.v[(i + 1) % c.n];
        const float A = a.x * x + a.y * y - d, B = b.x * x + b.y * y - d;
        if (A >= 0) o.v[o.n++] = a;
        if ((A > 0 && B < 0) || (A < 0 && B > 0)) o.v[o.n++] = a + (b - a) * (A / (A - B));
      }
      return o;
    };
    // A part of a cell with a moved corner. The land bends along lines of its own, so it is cut there: it has to stay exactly as high as the wheels feel it.
    auto lay = [&](const Part &all, bool flat, const Finish &f) {
      if (all.n < 3) return;
      m.st = f;
      auto twice = [](vec2 p, vec2 q, vec2 r) { return (q.x - p.x) * (r.y - p.y) - (q.y - p.y) * (r.x - p.x); };  // the area
      auto fan = [&](const Part &c) {
        Part o;
        for (int i = 0; i < c.n; i++)
          if (len(c.v[i] - c.v[(i + 1) % c.n]) > 1e-3f) o.v[o.n++] = c.v[i];
        float area = 0, across = 0;
        vec2 mid;
        for (int i = 0; i < o.n; i++) {
          if (i > 1) area += fabsf(twice(o.v[0], o.v[i - 1], o.v[i]));
          for (int k = 0; k < i; k++) across = std::max(across, len(o.v[i] - o.v[k]));
          mid = mid + o.v[i] * (1.f / o.n);
        }
        if (area < .002f * across) return;  // slivers of 2 mm sparkle, and what lies next to them covers them: see below
        uint32_t k[32];
        for (int i = 0; i < o.n; i++) {
          const vec2 out = o.v[i] - mid;
          o.v[i] = o.v[i] + out * (.003f / std::max(.003f, len(out)));  // 3 mm over the next: cuts never meet exactly, and light would get through
          const float e = .5f, a = o.v[i].x, b = o.v[i].y;
          k[i] = m.vert({l.X0 + a, high(a, b), l.Z0 + b}, {high(a - e, b) - high(a + e, b), 2 * e, high(a, b - e) - high(a, b + e)}, {l.X0 + a, l.Z0 + b});
          m.out->v[k[i]].c[3] = FITTED;
        }
        for (int i = 2; i < o.n; i++)
          if (fabsf(twice(o.v[0], o.v[i - 1], o.v[i])) > 1e-5f) m.tri(k[0], k[i - 1], k[i]);
      };
      if (flat) return fan(all);
      vec2 lo = all.v[0], hi = lo;
      for (int i = 1; i < all.n; i++) {
        const vec2 q = all.v[i];
        lo = {std::min(lo.x, q.x), std::min(lo.y, q.y)}, hi = {std::max(hi.x, q.x), std::max(hi.y, q.y)};
      }
      for (int j = (int)floorf(lo.y - .5f); j + .5f < hi.y; j++)
        for (int i = (int)floorf(lo.x - .5f); i + .5f < hi.x; i++) {
          const Part c = keep(keep(keep(keep(all, 1, 0, i + .5f), -1, 0, -i - 1.5f), 0, 1, j + .5f), 0, -1, -j - 1.5f);
          fan(keep(c, 1, -1, (float)(i - j)));
          fan(keep(c, -1, 1, (float)(j - i)));
        }
    };
    // Where the border of the road was moved, the kerb is a strip along it and not a row of quarters of cells.
    struct Side {
      vec2 p, d;       // where it begins, its direction
      float from, to;  // how far it reaches along that
    };
    std::vector<Side> side;
    bool bent = false;
    auto walks = [](int c) { return c == MC_WALK || c == MC_PLAZA || c == MC_STONE; };
    auto sides = [&](int i, int j) {  // of the road, within a cell of this one
      side.clear(), bent = false;
      auto add = [&](int x, int z, int dx, int dz) {
        const vec2 s = shifted(x, z), e = shifted(x + dx, z + dz), p = vec2{(float)(i0 + x), (float)(j0 + z)} + s,
                   q = vec2{(float)(i0 + x + dx), (float)(j0 + z + dz)} + e;
        const float L = len(q - p);
        const bool sm = s.x != 0 || s.y != 0, em = e.x != 0 || e.y != 0;
        bent |= sm || em;
        if (L < 1e-3f) return;
        const vec2 d = (q - p) * (1 / L);
        const float lo = sm ? -.15f : 0, hi = L + (em ? .15f : 0);  // a little longer at a bend, so that no wedge stays open
        for (Side &o : side) {  // most of them go on in one line: every cut that is not made is one less seam
          const vec2 w = p - o.p;
          const float t = dot(w, o.d), turn = dot(d, o.d);
          if (fabsf(turn) < .9995f || fabsf(w.x * o.d.y - w.y * o.d.x) > .02f) continue;
          const float a = t + std::min(lo * turn, hi * turn), b = t + std::max(lo * turn, hi * turn);
          if (a > o.to + .01f || b < o.from - .01f) continue;
          o.from = std::min(o.from, a), o.to = std::max(o.to, b);
          return;
        }
        side.push_back({p, d, lo, hi});
      };
      auto kerb = [&](int a, int b) { return (road(a) && walks(b)) || (road(b) && walks(a)); };
      for (int z = j - 1; z <= j + 1; z++)
        for (int x = i - 1; x <= i + 1; x++) {
          const int c = cls(i0 + x, j0 + z);
          if (x <= i && kerb(c, cls(i0 + x + 1, j0 + z))) add(x + 1, z, 0, 1);
          if (z <= j && kerb(c, cls(i0 + x, j0 + z + 1))) add(x, z + 1, 1, 0);
        }
    };
    std::vector<Part> rest, next;
    auto part = [&](const Part &all, bool flat, const Finish &f, int c) {  // c: the footway whose kerb it may have, or 0
      rest.assign(1, all);
      if (c)
        for (const Side &s : side) {
          const float nx = -s.d.y, ny = s.d.x, o = nx * s.p.x + ny * s.p.y, t = s.d.x * s.p.x + s.d.y * s.p.y;
          const float cut[4][3] = {{nx, ny, o + .5f}, {-nx, -ny, .5f - o}, {s.d.x, s.d.y, t + s.to}, {-s.d.x, -s.d.y, -t - s.from}};
          next.clear();
          for (Part x : rest) {
            for (const auto &k : cut) {  // what lies outside the strip goes on to the next one
              const Part out = keep(x, k[0], k[1], k[2]);
              if (out.n > 2) next.push_back(out);
              x = keep(x, -k[0], -k[1], -k[2]);
            }
            lay(x, flat, melCover(c, true));
          }
          rest.swap(next);
        }
      for (const Part &x : rest) lay(x, flat, f);
    };
    auto piece = [&](vec2 p, vec2 q, vec2 r, bool flat, const Finish &f, int c) {
      if ((q.x - p.x) * (r.y - p.y) - (q.y - p.y) * (r.x - p.x) > 0) std::swap(q, r);
      Part o;
      o.n = 3, o.v[0] = p, o.v[1] = q, o.v[2] = r;
      part(o, flat, f, c);
    };
    for (int j = 0; j < n; j++)
      for (int i = 0; i < n; i++) {
        const int a = i0 + i, b = j0 + j, c = cls(a, b);
        if (!c) {
          if (deck || (cls(a - 1, b) == 0 && cls(a + 1, b) == 0 && cls(a, b - 1) == 0 && cls(a, b + 1) == 0)) continue;
        }
        Finish f = melCover(c);
        const float lo = std::min({high(a, b), high(a + 1, b), high(a, b + 1), high(a + 1, b + 1)}),
                    hi = std::max({high(a, b), high(a + 1, b), high(a, b + 1), high(a + 1, b + 1)});
        // Where a bridge begins (CellMap::shore) the half of the first cell of the deck next to the road lies flat just under it. Painted as the wall that
        // the other half is, it would shimmer through the deck.
        const bool brink = !deck && l.on(a, b) && l.deckAt(a, b) && l.shore(a, b) != l.y[(size_t)b * l.GX + a];
        const bool bank = hi - lo > 1.1f && !road(c) && !brink;
        const Finish wall = S(0x6a6a66, M_STONE, .9f, 0, .3f);
        if (bank) f = wall;  // banks as steep as that are walls
        const bool over = l.blendAt(a, b) >= BL_FADE;  // melBlends lies on it, and wants whole cells below
        const bool walk = walks(c) && !over;
        const vec2 *to[2] = {&shifted(i, j), &shifted(i, j + 1)};
        vec2 at[2][2], middle;
        bool moved = false, flat = true;
        for (int k = 0; k < 4; k++) {
          const vec2 o = to[k >> 1][k & 1];
          moved |= o.x != 0 || o.y != 0;
          at[k >> 1][k & 1] = vec2{(float)(a + (k & 1)), (float)(b + (k >> 1))} + o;
          middle = middle + at[k >> 1][k & 1] * .25f;
        }
        if (walk) sides(i, j), moved |= bent;
        if (moved) {
          const float h = high(a + .5f, b + .5f), x = high(a + 1.5f, b + .5f) - h, z = high(a + .5f, b + 1.5f) - h;
          for (int k = 0; k < 9; k++) flat &= fabsf(high(a - .5f + k % 3, b - .5f + k / 3) - h - x * (k % 3 - 1) - z * (k / 3 - 1)) < .003f;
        }
        auto cut = [&](int k) {  // both neighbours at this corner alike: the border runs across it, not round it
          const int dx = k & 1 ? 1 : -1, dz = k & 2 ? 1 : -1, o = cls(a + dx, b);
          return !bank && !melStays(melBlend(a + (k & 1), b + (k >> 1))) && o && c && o != c &&
                 o == cls(a, b + dz) && cls(a + dx, b + dz) == o && !(road(o) && road(c));
        };
        if (moved) {
          Part whole;
          whole.n = 4, whole.v[0] = at[0][0], whole.v[1] = at[1][0], whole.v[2] = at[1][1], whole.v[3] = at[0][1];
          bool one = true;
          for (int k = 0; k < 4; k++) {
            const vec2 p = whole.v[k], q = whole.v[(k + 1) & 3], r = whole.v[(k + 2) & 3], by = to[k >> 1][k & 1];
            one &= (q.x - p.x) * (r.y - p.y) - (q.y - p.y) * (r.x - p.x) <= 0 && !(cut(k) && by.x == 0 && by.y == 0);
          }
          if (one) {
            part(whole, flat, f, walk ? c : 0);
            continue;
          }
        }
        for (int k = 0; k < 4; k++) {
          const int dx = k & 1 ? 1 : -1, dz = k & 2 ? 1 : -1;
          const bool kerb = walk && (road(cls(a + dx, b)) || road(cls(a, b + dz)));
          const float u = a + (k & 1) * .5f, v = b + (k >> 1) * .5f;
          const float q0 = high(u, v), q1 = high(u + .5f, v), q2 = high(u, v + .5f), q3 = high(u + .5f, v + .5f);
          const bool drops = brink && std::max({q0, q1, q2, q3}) - std::min({q0, q1, q2, q3}) > .55f;
          const Finish own = drops ? wall : kerb ? melCover(c, true) : f;
          const int o = cls(a + dx, b);
          if (moved) {
            const vec2 p = at[k >> 1][k & 1], q = (p + at[k >> 1][~k & 1]) * .5f, r = (p + at[~k >> 1 & 1][k & 1]) * .5f, by = to[k >> 1][k & 1];
            if (cut(k) && by.x == 0 && by.y == 0) {
              piece(p, q, r, flat, melCover(o), 0);
              piece(middle, q, r, flat, f, walk ? c : 0);
            } else {
              piece(middle, p, q, flat, f, walk ? c : 0);
              piece(middle, p, r, flat, f, walk ? c : 0);
            }
          } else if (cut(k)) {
            half(u, v, .5f, dx, dz, true, melCover(o));
            half(u, v, .5f, dx, dz, false, own);
          } else
            put(u, v, .5f, own);
        }
      }
  }
  // Edges that fade, or grow into each other: on every cell of such an edge what lies beside it once more.
  // The shader lets it show by how much of it is near.
  // Here c[3] says how much that is at a point, and the emissive how it begins, see P_BLEND. Only on what one walks on, and not below a deck.
  void melBlends(int i0, int j0, int n) {
    const CellMap &l = cellMap();
    if (l.blend.empty()) return;
    static constexpr int R = 2, B = R + 1;  // cells to each side of a corner that count; so many more all round the tile
    const int w = n + 2 * B;
    struct Top {
      int look = 0;  // see melLook
      float y = 0;
      bool block = false;
    };
    std::vector<Top> top;
    auto at = [&](int i, int j) -> const Top & { return top[(size_t)(j - j0 + B) * w + (i - i0 + B)]; };
    MB m = mb();
    for (int j = j0; j < j0 + n; j++)
      for (int i = i0; i < i0 + n; i++) {
        const int how = l.blendAt(i, j);
        if (how < BL_FADE) continue;
        if (top.empty()) {
          top.resize((size_t)w * w);
          for (int b = 0; b < w; b++)
            for (int a = 0; a < w; a++) {
              Top &t = top[(size_t)b * w + a];
              const int c = melLayer(i0 - B + a, j0 - B + b, t.y);
              t.block = abs(c) == 3, t.look = c > 0 ? melLook(i0 - B + a, j0 - B + b, t.y) : -1;
            }
        }
        const Top me = at(i, j);
        if (me.look <= 0) continue;
        const bool deck = !me.block && l.deckAt(i, j);
        auto high = [&](float u, float v) {
          return me.block ? me.y : deck ? CellMap::tri(l.dy, l.bw, l.bh, u - l.bx - .5f, v - l.bz - .5f) : l.landAt(u - .5f, v - .5f);
        };
        const float h[4] = {high((float)i, (float)j), high(i + 1.f, (float)j), high((float)i, j + 1.f), high(i + 1.f, j + 1.f)};
        if (*std::max_element(h, h + 4) - *std::min_element(h, h + 4) > 1.1f) continue;  // a bank of stone, see melGround
        auto counts = [&](int a, int b) {  // a step up or down is an edge of its own
          const Top &t = at(a, b);
          const float lip = MEL_LIP + (me.block || t.block ? 0.f : .5f * std::max(abs(a - i), abs(b - j)));
          return t.look > 0 && fabsf(t.y - me.y) <= lip;
        };
        int look[8], looks = 0;
        for (int b = j - R; b <= j + R; b++)
          for (int a = i - R; a <= i + R; a++)
            if (const int k = at(a, b).look; k != me.look && counts(a, b) && looks < 8 && std::find(look, look + looks, k) == look + looks) look[looks++] = k;
        if (!looks) continue;
        std::sort(look, look + looks);  // the same order on both sides of the edge
        float share[4][8] = {}, own[4] = {};
        for (int k = 0; k < 4; k++) {
          const int a = i + (k & 1), b = j + (k >> 1);
          // Where such cells end, only what lies beyond counts: there the picture has to go on without a break.
          int out = 0;
          for (int q = 0; q < 4; q++) out += l.blendAt(a - (q & 1), b - (q >> 1)) < BL_FADE;
          const int far = out ? 1 : R;
          float all = 0;
          for (int d = b - far; d < b + far; d++)
            for (int c = a - far; c < a + far; c++) {
              if ((out && l.blendAt(c, d) >= BL_FADE) || !counts(c, d)) continue;
              const int q = at(c, d).look;
              all++;
              if (q == me.look) own[k]++;
              else if (const int *e = std::find(look, look + looks, q); e < look + looks) share[k][e - look]++;
            }
          if (all == 0) own[k] = all = 1;
          own[k] /= all;
          for (int q = 0; q < looks; q++) share[k][q] /= all;
        }
        // One layer over the other: each hides so much of those below it that all of them come out with their share.
        float below[4] = {own[0], own[1], own[2], own[3]};
        for (int q = 0; q < looks; q++) {
          float part[4], most = 0;
          for (int k = 0; k < 4; k++) {
            below[k] += share[k][q];
            part[k] = below[k] > 1e-4f ? share[k][q] / below[k] : 0;
            most = std::max(most, part[k]);
          }
          if (most <= 0) continue;
          const bool wins = look[q] > me.look;
          auto layer = [&](Finish f, int code) {
            m.st = f, m.st.emis = 0;
            uint32_t v[9];
            for (int k = 0; k < 9; k++) {
              const float s = (k % 3) * .5f, t = (k / 3) * .5f, a = i + s, b = j + t, e = .5f;
              const vec3 nn = me.block ? vec3{0, 1, 0} : vec3{high(a - e, b) - high(a + e, b), 2 * e, high(a, b - e) - high(a, b + e)};
              v[k] = m.vert({l.X0 + a, high(a, b), l.Z0 + b}, nn, {l.X0 + a, l.Z0 + b});
              const float p = (part[0] * (1 - s) + part[1] * s) * (1 - t) + (part[2] * (1 - s) + part[3] * s) * t;
              m.out->v[v[k]].c[3] = (uint8_t)lroundf(p * BLENT), m.out->v[v[k]].m[2] = (uint8_t)code;
            }
            for (int k = 0; k < 4; k++) {
              const uint32_t a = v[k + (k >> 1)], b = v[k + (k >> 1) + 1], c = v[k + (k >> 1) + 3], e = v[k + (k >> 1) + 4];
              m.tri(a, e, b), m.tri(a, c, e);  // bends where the land bends
            }
          };
          const Finish f = look[q] >= 100 ? melFinish(look[q] - 100) : melCover(look[q]);
          layer(f, how == BL_FADE ? 1 : how == BL_MERGE ? wins ? 2 : 3 : 4);
          if (how == BL_EDGING) layer(melCover(0, true), 5);
        }
      }
  }
  // Sides and underside of the deck.
  void melDeckBody(int i0, int j0, int n) {
    const CellMap &l = cellMap();
    MB m = mb();
    m.st = S(0x7a7872, M_STONE, .9f, 0, .5f);
    const float T = CellMap::DECK;
    const bool tiers = std::any_of(l.road.begin(), l.road.end(), [](const MapRoad &q) { return q.high; });
    for (int j = j0; j < j0 + n; j++)
      for (int i = i0; i < i0 + n; i++) {
        if (!l.deckAt(i, j)) continue;
        const float x = (float)l.X0 + i, z = (float)l.Z0 + j, y = l.deckY(i, j);
        vec3 p[4];  // the corners, round it, moved as melGround moves them
        for (int k = 0; k < 4; k++) {
          const int a = i + (k == 1 || k == 2), b = j + (k > 1);
          const MelCorner c = melCorner(a, b);
          const vec2 o = c.mixed ? c.by : vec2{};
          p[k] = {(float)l.X0 + a + o.x, y, (float)l.Z0 + b + o.y};
        }
        const vec3 down{0, T, 0};
        m.quad(p[0] - down, p[1] - down, p[2] - down, p[3] - down);
        // The top of a side follows the surface, which slopes from cell to cell and bends in the middle of each: flat, it would stand out or leave a slit.
        auto top = [&](vec3 q) { return vec3{q.x, CellMap::tri(l.dy, l.bw, l.bh, q.x - l.X0 - l.bx - .5f, q.z - l.Z0 - l.bz - .5f), q.z}; };
        auto side = [&](int a, int b) {
          const vec3 half = (p[a] + p[b]) * .5f;
          m.quad(p[a] - down, half - down, top(half), top(p[a]));
          m.quad(half - down, p[b] - down, top(p[b]), top(half));
        };
        // No side where the land runs up to the deck (CellMap::shore): it is buried there, and its flat top would stand out of a deck that slopes.
        auto open = [&](int a, int b) { return !l.deckAt(a, b) && !(l.on(a, b) && l.shore(i, j) != l.y[(size_t)j * l.GX + i] && l.y[(size_t)b * l.GX + a] > y - .1f); };
        if (open(i - 1, j)) side(0, 3);
        if (open(i + 1, j)) side(2, 1);
        if (open(i, j - 1)) side(1, 0);
        if (open(i, j + 1)) side(3, 2);
        if (!tiers && !l.roofAt(i, j)) continue;
        // One passes below such a road all the time, and would see the sky through the step at its kerb.
        auto up = [&](int a, int b) { return l.deckAt(a, b) && l.deckY(a, b) > y + .02f ? l.deckY(a, b) - T : -1e9f; };
        if (const float h = up(i - 1, j); h > -100) m.quad({x, y - T, z}, {x, y - T, z + 1}, {x, h, z + 1}, {x, h, z});
        if (const float h = up(i + 1, j); h > -100) m.quad({x + 1, y - T, z + 1}, {x + 1, y - T, z}, {x + 1, h, z}, {x + 1, h, z + 1});
        if (const float h = up(i, j - 1); h > -100) m.quad({x + 1, y - T, z}, {x, y - T, z}, {x, h, z}, {x + 1, h, z});
        if (const float h = up(i, j + 1); h > -100) m.quad({x, y - T, z + 1}, {x + 1, y - T, z + 1}, {x + 1, h, z + 1}, {x, h, z + 1});
      }
  }
  // Fences, bars and posts, joined to whatever stands beside them.
  void melThin(int i0, int j0, int n) {
    const CellMap &l = cellMap();
    MB m = mb();
    auto has = [&](const CellMap::Columns &c, int i, int j, int y0, int y1) {
      if (!l.on(i, j)) return false;
      const int q = j * l.GX + i;
      for (uint32_t k = c.first[q]; k < c.first[q + 1]; k++)
        if (c.run[k].a < y1 && c.run[k].b > y0) return true;
      return false;
    };
    for (int j = j0; j < j0 + n; j++)
      for (int i = i0; i < i0 + n; i++) {
        if (!l.on(i, j)) continue;
        const int q = j * l.GX + i;
        for (uint32_t k = l.thin.first[q]; k < l.thin.first[q + 1]; k++) {
          const auto &r = l.thin.run[k];
          const float x = l.X0 + i + .5f, z = l.Z0 + j + .5f, g = l.level(x, z, l.Y0 + r.a * .5f);
          float y0 = l.Y0 + r.a * .5f, y1 = l.Y0 + r.b * .5f;
          if (fabsf(y0 - g) < 1.2f) y0 = g - .1f, y1 = std::max(y1, g + .9f);  // it follows the ground, whatever the model's steps
          const bool low = y1 - g < 1.6f;
          m.st = melFinish(r.m);
          m.bbox({x - .05f, y0, z - .05f}, {x + .05f, y1, z + .05f}, 4);
          for (int d = 0; d < 4; d++) {
            const int dx = d == 0 ? -1 : d == 1 ? 1 : 0, dz = d == 2 ? -1 : d == 3 ? 1 : 0;
            if (!has(l.thin, i + dx, j + dz, r.a, r.b) && !has(l.stand, i + dx, j + dz, r.a, r.b)) continue;
            const vec3 A{x + std::min(0, dx) * .5f, 0, z + std::min(0, dz) * .5f}, B{x + std::max(0, dx) * .5f, 0, z + std::max(0, dz) * .5f};
            const vec3 e = dx ? vec3{0, 0, .025f} : vec3{.025f, 0, 0};
            if (low) {
              m.bbox({A.x - e.x, y1 - .08f, A.z - e.z}, {B.x + e.x, y1, B.z + e.z});
              m.bbox({A.x - e.x * .5f, y0 + .15f, A.z - e.z * .5f}, {B.x + e.x * .5f, y0 + .2f, B.z + e.z * .5f});
              for (int c = 0; c < 2; c++) {
                const vec3 p = lerp(A, B, .25f + .5f * c);
                m.bbox({p.x - .015f, y0 + .15f, p.z - .015f}, {p.x + .015f, y1 - .05f, p.z + .015f}, 12);
              }
            } else
              m.bbox({A.x - e.x, y0, A.z - e.z}, {B.x + e.x, y1, B.z + e.z});
          }
        }
        // what of it can be bumped into: whole runs, collected from their first cell
        for (uint32_t k = l.thin.first[q]; k < l.thin.first[q + 1]; k++) {
          const auto &r = l.thin.run[k];
          const float x = l.X0 + i + .5f, z = l.Z0 + j + .5f, y = l.Y0 + r.a * .5f, g = l.level(x, z, y);
          if (y > g + 3) continue;
          for (int ax = 0; ax < 2; ax++) {
            const int dx = ax == 0, dz = ax == 1;
            auto same = [&](int s) { return has(l.thin, i + dx * s, j + dz * s, r.a, r.b); };
            const int at = ax == 0 ? i - i0 : j - j0;
            if (at > 0 && same(-1)) continue;
            int len = 1;
            while (at + len < n && same(len)) len++;
            if (len == 1 && (ax == 1 || same(-1) || has(l.thin, i, j + 1, r.a, r.b) || has(l.thin, i, j - 1, r.a, r.b))) continue;
            // follow the slope in pieces
            for (int s = 0; s < len;) {
              int e = s + 1;
              const float gs = l.level(x + dx * s, z + dz * s, y);
              while (e < len && fabsf(l.level(x + dx * e, z + dz * e, y) - gs) < .25f) e++;
              const bool foot = y - gs < 1.2f;
              const float top = std::max(l.Y0 + r.b * .5f, foot ? gs + .9f : -1e9f);
              solidBox({x + dx * (s - .5f) - dz * .06f, foot ? gs - 1 : y, z + dz * (s - .5f) - dx * .06f},
                       {x + dx * (e - .5f) + dz * .06f, top, z + dz * (e - .5f) + dx * .06f}, SF_METAL, true);
              if (e - s >= 3 && top - gs < 1.45f)
                rail({{x + dx * (s - .5f), top, z + dz * (s - .5f)}, {x + dx * (e - .5f), top, z + dz * (e - .5f)}}, SF_METAL, "HANDRAIL");
              s = e;
            }
          }
        }
      }
  }
  // What the columns stop: boxes over as many cells of about the same height as possible.
  void melSolids(int i0, int j0, int n) {
    const CellMap &l = cellMap();
    struct Item {
      int a, b;
      bool done, soft;
    };
    std::vector<std::vector<Item>> it(n * n);
    std::vector<float> g(n * n, 0);
    for (int j = 0; j < n; j++)
      for (int i = 0; i < n; i++) {
        if (!l.on(i0 + i, j0 + j)) continue;
        const int q = (j0 + j) * l.GX + i0 + i;
        g[j * n + i] = l.y[q];
        const int land = (int)floorf((l.y[q] - l.Y0) * 2);
        for (uint32_t k = l.stand.first[q]; k < l.stand.first[q + 1]; k++) {
          const auto &r = l.stand.run[k];
          auto &c = it[j * n + i];
          const int a = r.a <= land + 1 ? -100 : r.a;
          if (!c.empty() && a <= c.back().b + 1)
            c.back().b = r.b, c.back().soft &= r.m == MM_HEDGE;
          else
            c.push_back({a, r.b, false, r.m == MM_HEDGE});
        }
        it[j * n + i].erase(std::remove_if(it[j * n + i].begin(), it[j * n + i].end(), [&](const Item &c) { return c.b <= land; }), it[j * n + i].end());
      }
    for (int j = 0; j < n; j++)
      for (int i = 0; i < n; i++)
        for (Item &s : it[j * n + i]) {
          if (s.done) continue;
          const float base = g[j * n + i], top = l.Y0 + s.b * .5f;
          const int tol = top > base + 5 ? 3 : 0;
          auto fits = [&](int x, int z) -> Item * {
            for (Item &o : it[z * n + x])
              if (!o.done && abs(o.b - s.b) <= tol && (s.a == o.a || (tol && s.a > 0 && abs(o.a - s.a) <= 1)) && o.soft == s.soft) return &o;
            return nullptr;
          };
          int w = 1, h = 1;
          while (i + w < n && fits(i + w, j)) w++;
          for (; j + h < n; h++) {
            bool all = true;
            for (int k = 0; k < w && all; k++) all = fits(i + k, j + h) != nullptr;
            if (!all) break;
          }
          int b = s.b;
          float lo = 1e9f;
          for (int z = j; z < j + h; z++)
            for (int x = i; x < i + w; x++) {
              Item *o = z == j && x == i ? &s : fits(x, z);
              lo = std::min(lo, g[z * n + x]);
              b = std::max(b, o->b);
              if (o != &s) o->done = true;
            }
          s.done = true;
          const float X0 = (float)l.X0 + i0 + i, Z0 = (float)l.Z0 + j0 + j, X1 = X0 + w, Z1 = Z0 + h, y1 = l.Y0 + b * .5f,
                      y0 = s.a < 0 ? lo - 4 : l.Y0 + s.a * .5f;
          solidBox({X0, y0, Z0}, {X1, y1, Z1}, s.soft ? SF_GRASS : SF_CONCRETE, y1 - lo < 1.2f);
          if (s.soft || y1 > base + 1.6f) continue;
          const std::pair<vec3, vec3> e[4] = {{{X0, y1, Z0}, {X1, y1, Z0}}, {{X0, y1, Z1}, {X1, y1, Z1}}, {{X0, y1, Z0}, {X0, y1, Z1}}, {{X1, y1, Z0}, {X1, y1, Z1}}};
          for (int k = 0; k < 4; k++) {
            if ((k < 2 ? w : h) < 3) continue;
            const vec3 mid = (e[k].first + e[k].second) * .5f + (k == 0 ? vec3{0, 0, -.6f} : k == 1 ? vec3{0, 0, .6f} : k == 2 ? vec3{-.6f, 0, 0} : vec3{.6f, 0, 0});
            const int x = l.cx(mid.x) - i0, z = l.cz(mid.z) - j0;
            float out = l.level(mid.x, mid.z, y1);
            if (x >= 0 && z >= 0 && x < n && z < n)
              for (const Item &o : it[z * n + x])
                if (o.a < s.b + 2) out = std::max(out, l.Y0 + o.b * .5f);
            if (y1 - out > .3f && y1 - out < 1.5f) rail({e[k].first, e[k].second}, SF_CONCRETE, "LEDGE");
          }
        }
  }
  static unsigned melLeaf(Rng &r) {
    static const unsigned c[] = {0x4a6a2c, 0x587a34, 0x3f5c2a, 0x64803a, 0x52703a};
    return c[r.i(5)];
  }
  // One of the trees of a map, i its place among them: how it looks depends on that alone.
  void melTree(int i, float x, float y, float z, float high, bool fine) {
    Rng r((i + 1) * 71);
    grove(x, y, z, high, melLeaf(r), (i + 1) * 13 + 5, fine);
  }
  // A tram, 14 m long, in green and cream, its middle on the rails and +x along it: a lamp and a number at each end. lit: lamps on inside. The doors in the
  // middle of both sides are open holes; melTramDoor covers one.
  void melTram(int k, bool lit) {
    MB m = mb();
    const Finish green = S(0x1f4a34, M_CARPAINT, .35f), cream = S(0xd8caa0, M_CARPAINT, .4f), dark = S(0x1c1e20, M_PLAIN, .6f), gold = S(0xb8963c, M_PLAIN, .5f);
    const float L = TRAM_L, W = TRAM_W;
    auto ring = [&](float y0, float y1, float in0, float in1, const Finish &f) {  // a band round the body, with cut corners
      m.st = f;
      const float c = .55f;
      auto at = [&](int i, float in) {
        const vec2 q[8] = {{L - c, W}, {L, W - c}, {L, c - W}, {L - c, -W}, {c - L, -W}, {-L, c - W}, {-L, W - c}, {c - L, W}};
        const vec2 v = q[i & 7];
        return vec2{v.x * (1 - in / L), v.y * (1 - in / W)};
      };
      for (int i = 0; i < 8; i++) {
        const vec2 a = at(i, in0), b = at(i + 1, in0), c1 = at(i + 1, in1), d = at(i, in1);
        m.quad({a.x, y0, a.y}, {b.x, y0, b.y}, {c1.x, y1, c1.y}, {d.x, y1, d.y});
      }
    };
    const Finish pane = lit ? S(0xe0a860, M_GLOW, .5f, .10f) : S(0x20282c, M_CARPAINT, .1f);
    ring(.25f, .55f, .12f, .12f, dark);
    ring(.55f, 1.3f, 0, 0, green);
    ring(1.3f, 1.42f, -.02f, -.02f, gold);
    ring(1.42f, 2.45f, .06f, .06f, pane);
    ring(2.45f, 2.95f, 0, 0, cream);
    ring(2.95f, 3.2f, -.03f, .35f, S(0x8a8e88, M_PLAIN, .7f));
    m.bbox({-L + .85f, 3.2f, -W + .62f}, {L - .85f, 3.24f, W - .62f}, 0);
    const float x1 = L - .35f, x0 = (L - .55f) * (1 - .35f / L), z1 = W - .35f, z0 = (W - .55f) * (1 - .35f / W);
    m.quad({-x0, 3.2f, z1}, {x0, 3.2f, z1}, {x0, 3.2f, -z1}, {-x0, 3.2f, -z1});
    for (float s : {-1.f, 1.f}) m.quad({s * x0, 3.2f, s * z1}, {s * x1, 3.2f, s * z0}, {s * x1, 3.2f, -s * z0}, {s * x0, 3.2f, -s * z1});
    for (float s : {-1.f, 1.f}) {
      m.st = cream;
      for (int i = 0; i <= 10; i++) {
        const float x = lerp(-L + .6f, L - .6f, i / 10.f);
        if (fabsf(x) > 1.9f || fabsf(x) < .3f) m.box({x, 1.93f, s * (W - .03f)}, {.05f, .52f, .035f}, 0);
      }
      for (float x : {-1.23f, 1.23f}) {
        m.st = lit ? S(0xd8a868, M_GLOW, .5f, .07f) : S(0x0e1012, M_PLAIN, .9f);  // what one sees through the open door
        m.box({x, 1.45f, s * (W + .005f)}, {.55f, .97f, .02f}, 0);
        m.st = S(0xd8b040, M_METAL, .4f, 0, .4f);
        m.cyl({x, .55f, s * (W + .035f)}, {x, 2.4f, s * (W + .035f)}, .018f, .018f, 6, false);
      }
      m.st = dark;
      m.box({0, .42f, s * (W + .12f)}, {2.0f, .04f, .16f}, 0);
    }
    for (float s : {-1.f, 1.f}) {
      m.st = S(0xd8d4c4, M_PLAIN, .2f);
      m.ball({s * (L + .02f), 1.0f, 0}, {.05f, .16f, .16f}, 12, 8);
      m.st = dark;
      m.box({s * (L + .01f), 2.68f, 0}, {.03f, .17f, .62f}, 0);
      m.box({s * (L - .1f), .42f, 0}, {.35f, .1f, 1.0f}, 0);
      const vec3 u = vec3{0, 0, -s}, o{s * (L + .045f), 2.54f, s * .55f};
      decal(m, o, u * 1.1f, {0, .28f, 0}, tNumber[k % 6], .1f);
      for (float x : {s * 2.6f, s * 4.4f}) {
        m.st = S(0x3a3c3e, M_METAL, .5f, 0, .5f);
        for (float z : {-.78f, .78f}) m.cyl({x, .33f, z - .06f}, {x, .33f, z + .06f}, .33f, .33f, 14);
      }
    }
    m.st = dark;
    m.box({0, 3.36f, 0}, {1.4f, .12f, .4f}, 0);
  }
  void melTramDoor() {  // shut, on the side of +z, its middle at x = 0
    MB m = mb();
    m.st = S(0x1f4a34, M_CARPAINT, .35f);
    m.box({0, 1.45f, TRAM_W + .055f}, {.57f, .98f, .02f}, 0);
    m.st = S(0x2a363c, M_CARPAINT, .1f);
    m.box({0, 1.8f, TRAM_W + .078f}, {.42f, .52f, .008f}, 0);
  }
  void melTramPole() {  // up to the wire, trailing when the tram goes along +x
    MB m = mb();
    m.st = S(0x1c1e20, M_PLAIN, .6f);
    m.cyl({-.6f, 3.42f, 0}, {-3.2f, 5.68f, 0}, .035f, .025f, 6);
  }
  // Markings, tram tracks, lamps and other things along the roads, as far as they lie in the tile.
  void melRoadside(float x0, float z0, float x1, float z1) {
    const CellMap &l = cellMap();
    auto in = [&](vec3 p) { return p.x >= x0 && p.x < x1 && p.z >= z0 && p.z < z1; };
    MB m = mb();
    const Finish white = S(0xd8d8d0, M_PAINT, .7f), steel = S(0x9aa0a6, M_METAL, .3f, 0, 1);
    auto lay = [&](vec3 a, vec3 b, float w, const Finish &f, float up = .025f) {  // a strip on the road, from a to b
      const vec3 d = norm(flat(b - a)), r = vec3{-d.z, 0, d.x} * (w * .5f);
      auto P = [&](vec3 p) {
        p.y = l.level(p.x, p.z, p.y) + up;
        return p;
      };
      m.st = f;
      m.quad(P(a - r), P(a + r), P(b + r), P(b - r));
    };
    for (const TramLine &t : tramLines()) {  // the rails, and the crossovers at both ends of a line
      auto rails = [&](const std::vector<vec3> &p, size_t i0, size_t i1, float mid) {
        auto way = [&](size_t i) { return norm(flat(p[std::min(i + 1, p.size() - 1)] - p[i ? i - 1 : 0])); };
        for (size_t i = i0; i < i1; i++) {
          if (!in((p[i] + p[i + 1]) * .5f)) continue;
          const vec3 d = way(i), e = way(i + 1);
          for (float o : {mid - .715f, mid + .715f}) lay(p[i] + vec3{-d.z, 0, d.x} * o, p[i + 1] + vec3{-e.z, 0, e.x} * o, .09f, steel, .012f);
        }
      };
      for (float o : {-TramRun::OFF, TramRun::OFF}) rails(t.mid, 0, t.mid.size() - 1, o);
      for (const TramRun &r : t.run) {
        rails(r.p, (size_t)(TramRun::STAND / TramRun::STEP), (size_t)((TramRun::STAND + TramRun::CROSS) / TramRun::STEP), 0);
      }
    }
    const auto &all = cellMap().road;
    const bool tiers = std::any_of(all.begin(), all.end(), [](const MapRoad &q) { return q.high; });
    for (size_t id = 0; id < all.size(); id++) {
      const MapRoad &rd = all[id];
      const Road &g = gMap.road[id];
      float L = 0;
      for (size_t i = 1; i < rd.p.size(); i++) L += len(rd.p[i] - rd.p[i - 1]);
      auto at = [&](float s, vec3 *d) {
        for (size_t i = 1;; i++) {
          const vec3 e = rd.p[i] - rd.p[i - 1];
          const float q = len(e);
          if (s <= q || i + 1 == rd.p.size()) {
            *d = norm(flat(e));
            return rd.p[i - 1] + e * (s / q);
          }
          s -= q;
        }
      };
      auto rim = [&](int n, vec3 d) {
        const Junction &j = gMap.node[n];
        return fabsf(d.x) > fabsf(d.z) ? j.rx : j.rz;
      };
      vec3 d0, d1;
      at(0, &d0);
      at(L, &d1);
      const float s0 = rim(g.n0, d0) + 3.4f, s1 = L - rim(g.n1, d1) - 3.4f;
      if (s1 - s0 > 6) {
        for (float s = s0; s + 2 < s1; s += rd.tram ? 2.f : 6.f) {
          vec3 d, e;
          const vec3 a = at(s, &d), b = at(s + 2, &e);
          if (!in(a)) continue;
          const vec3 r{-d.z, 0, d.x}, q{-e.z, 0, e.x};
          if (rd.tram)
            for (float o : {-3.25f, 3.25f}) lay(a + r * o, b + q * o, .12f, S(0xd8b040, M_PAINT, .7f));
          else if (rd.kind != 2)
            lay(a, b, .12f, white);
        }
        if (rd.hw > 7 && (!rd.tram || rd.hw > 11))
          for (float s = s0; s + 2 < s1; s += 7) {
            vec3 d;
            const vec3 a = at(s, &d), r{-d.z, 0, d.x};
            if (in(a))
              for (float o : {-1.f, 1.f}) lay(a + r * (o * (rd.tram ? 6.65f : 3.7f)), a + d * 2 + r * (o * (rd.tram ? 6.65f : 3.7f)), .12f, white);
          }
      }
      for (int e = 0; e < 2; e++) {  // where people cross, and where traffic waits
        const Junction &j = gMap.node[e ? g.n1 : g.n0];
        if (!j.signal || L < 20) continue;
        vec3 d;
        const float s = e ? L - rim(g.n1, d1) : rim(g.n0, d0), k = e ? -1.f : 1.f;
        const vec3 a = at(s + k * .7f, &d), r{-d.z, 0, d.x};
        if (!in(a)) continue;
        for (float o : {0.f, 2.5f})
          for (float x = -rd.hw + .3f; x < rd.hw - .4f; x += 1.f) lay(a + d * (k * o) + r * x, a + d * (k * o) + r * std::min(x + 1, rd.hw - .3f), .14f, white);
        const float side = (e != 0) == keepLeft() ? -1.f : 1.f;  // on the side of those coming to this end
        const float c = rd.tram ? 3.3f : rd.kind == 2 ? -rd.hw + .4f : .1f;
        if (rd.kind != 2 || e)
          for (float x = c; x < rd.hw - .4f; x += 1.f) lay(a + d * (k * 3.4f) + r * (side * x), a + d * (k * 3.4f) + r * (side * std::min(x + 1, rd.hw - .3f)), .32f, white);
      }
      if (rd.tram) {  // the wires over the tracks, hung from poles on both sides
        vec3 d, e;
        const float y = 5.7f;
        const int n = std::max(1, (int)roundf((s1 - s0) / 28));
        auto up = [&](vec3 p) {
          p.y = l.level(p.x, p.z, p.y);
          return p;
        };
        for (int k = 0; k <= n; k++) {
          const vec3 a = up(at(lerp(s0, s1, (float)k / n), &d)), r{-d.z, 0, d.x};
          const vec3 b = up(at(lerp(s0, s1, (k + 1.f) / n), &e)), q{-e.z, 0, e.x};
          if (!in(a)) continue;
          m.st = S(0x1e2022, M_METAL, .6f);
          for (float o : {-1.63f, 1.63f})
            if (k < n) m.cyl(a + r * o + vec3{0, y, 0}, b + q * o + vec3{0, y, 0}, .014f, .014f, 3, false);
          const float w = rd.hw + .6f;
          m.cyl(a - r * w + vec3{0, y + .9f, 0}, a + r * w + vec3{0, y + .9f, 0}, .012f, .012f, 3, false);
          for (float o : {-1.63f, 1.63f}) m.cyl(a + r * o + vec3{0, y, 0}, a + r * o + vec3{0, y + .9f, 0}, .012f, .012f, 3, false);
          m.st = S(0x2c4a3c, M_METAL, .5f, 0, .3f);
          for (float o : {-w, w}) {
            vec3 p = up(a + r * o);
            m.cyl(p, p + vec3{0, .5f, 0}, .15f, .13f, 10, false);
            m.cyl(p, {p.x, a.y + y + 1.5f, p.z}, .1f, .075f, 8, true);
            solid(SOL_BOX, p, {.1f, 0, .1f}, 0, p.y - 1, p.y + 6, p.y + 6, SF_METAL);
          }
        }
      }
      // lamps and small things on the footway, but none that reaches up into a road that passes over this one
      auto free = [&](vec3 p, float up) {
        const int i = l.cx(p.x), j = l.cz(p.z);
        for (int b = j - 1; b <= j + 1; b++)
          for (int a = i - 1; a <= i + 1; a++) {
            if (!l.on(a, b)) return false;
            const int c = l.coverAt(a, b), q = b * l.GX + a;
            if (tiers && l.deckAt(a, b) && l.deckY(a, b) > p.y + 1.5f && l.deckY(a, b) - CellMap::DECK < p.y + up) return false;
            if (a == i && b == j && !l.deckAt(a, b) && (c == MC_ROAD || c == MC_TRACK || c == MC_WET || c == MC_NONE)) return false;
            for (uint32_t k = l.stand.first[q]; k < l.stand.first[q + 1]; k++)
              if (l.Y0 + l.stand.run[k].b * .5f > p.y + .3f && l.Y0 + l.stand.run[k].a * .5f < p.y + up) return false;
          }
        for (auto &t : l.tree)
          if (fabsf(t.x - p.x) < 1.2f && fabsf(t.z - p.z) < 1.2f) return false;
        return true;
      };
      Rng r(rd.id * 131 + 7);
      int n = 0;
      for (float s = s0 + 5; s < s1 - 3; s += 13, n++) {
        const float q = r.f(), turn = r.f();
        for (int side = -1; side <= 1; side += 2) {
          vec3 d;
          vec3 p = at(s + (side > 0 ? 6 : 0), &d);
          const vec3 u = vec3{-d.z, 0, d.x} * (float)side;
          const float yaw = atan2f(-u.z, -u.x);
          const bool lamp = n % 2 == (side > 0);
          p = p + u * (g.hw + (lamp ? .75f : 1.0f));
          p.y = l.level(p.x, p.z, p.y);
          if (!in(p)) continue;
          if (lamp) {
            if (free(p, 9)) prop(PR_LAMP, p, yaw);
            continue;
          }
          static const int K[] = {PR_BENCH, PR_TRASH, PR_BIKERACK, PR_TRASH, PR_BENCH, PR_NEWSBOX, PR_BIKERACK, PR_PHONE, PR_PLANTER, PR_AFRAME};
          const float v = side > 0 ? q : turn;
          if (rd.hw > 5.5f && v < .75f && free(p, 3)) prop(K[(int)(v / .75f * 9.99f)], p, K[(int)(v / .75f * 9.99f)] == PR_BENCH ? yaw : yaw + PI);
        }
      }
    }
    for (int n = 0; n < (int)gMap.node.size(); n++)
      if (gMap.node[n].signal)
        for (const MelPole &p : melPoles(n))
          if (in(p.p)) prop(PR_SIGPOLE, p.p, atan2f(p.n.z, p.n.x));
  }
  // Ponds, a row at a time. They belong to the tile, so that water that somebody paints is there as soon as the land is.
  void melPonds(int i0, int j0, int n) {
    const CellMap &l = cellMap();
    MB m = mb();
    m.st = S(0x4a4a34, M_RIVER, .05f, 0, .12f);
    const float X0 = (float)l.X0, Z0 = (float)l.Z0;
    const int i1 = std::min(i0 + n, l.GX), j1 = std::min(j0 + n, l.GZ);
    auto wet = [&](int c) { return (l.flag[c] & 15) == MC_WET && l.y[c] >= -3 && !Lying::ours(l, (size_t)c); };  // below that it is the river; melWaters draws the rest
    for (int j = j0; j < j1; j++)
      for (int i = i0, e; i < i1; i = e) {
        const int c = j * l.GX + i;
        e = i + 1;
        if (!wet(c)) continue;
        while (e < i1 && wet(j * l.GX + e) && fabsf(l.y[j * l.GX + e] - l.y[c]) < .02f) e++;
        const float y = l.y[c] + CellMap::POOL;
        m.quad({X0 + i, y, Z0 + j + 1}, {X0 + e, y, Z0 + j + 1}, {X0 + e, y, Z0 + j}, {X0 + i, y, Z0 + j});
      }
  }
  void melNear(int i0, int j0, float x0, float x1, float z0, float z1) {
    const CellMap &l = cellMap();
    const int n = (int)(x1 - x0);
    MelGrid g(i0, j0, n, 1, 1);
    melWalls(g, true, i0, j0);
    melLanterns(g);
    melGround(i0, j0, n, 1, false);
    melGround(i0, j0, n, 1, true);
    melBlends(i0, j0, n);
    melDeckBody(i0, j0, n);
    melPonds(i0, j0, n);
    melWaters(i0, j0, n, true);
    melThin(i0, j0, n);
    melSolids(i0, j0, n);
    melHouses(x0, x1, z0, z1);
    int id = 0;
    for (auto &t : l.tree) {
      id++;
      if (t.gone() || t.x < x0 || t.x >= x1 || t.z < z0 || t.z >= z1 || Lying::drowned(l, t.x, t.z)) continue;
      melTree(id - 1, t.x, l.grows(t.x, t.z), t.z, t.size(), true);
    }
    for (auto &b : l.box)
      if (b.x >= x0 && b.x < x1 && b.z >= z0 && b.z < z1) solid(SOL_BOX, {b.x, 0, b.z}, {b.hx, 0, b.hz}, b.yaw, b.y - 8, b.y + b.h, b.y + b.h, SF_CONCRETE);
    melRoadside(x0, z0, x1, z1);
  }
  void melFar(int i0, int j0, float x0, float x1, float z0, float z1) {
    const CellMap &l = cellMap();
    const int n = (int)(x1 - x0);
    MelGrid g(i0, j0, n, 2, 4);
    melWalls(g, false, i0, j0);
    melGround(i0, j0, n, 4, false);
    melGround(i0, j0, n, 4, true);
    melPonds(i0, j0, n);
    melWaters(i0, j0, n, false);
    farView = true;
    melHouses(x0, x1, z0, z1);
    int id = 0;
    for (auto &t : l.tree) {
      id++;
      if (t.gone() || t.x < x0 || t.x >= x1 || t.z < z0 || t.z >= z1 || Lying::drowned(l, t.x, t.z)) continue;
      melTree(id - 1, t.x, l.grows(t.x, t.z), t.z, t.size(), false);
    }
  }
  // The river, the land around the model and the made-up city on it.
  void melSurroundings() {
    const CellMap &l = cellMap();
    MB m = mb();
    const float X0 = (float)l.X0, X1 = X0 + l.GX, Z0 = (float)l.Z0, Z1 = Z0 + l.GZ, R = 2600;
    m.st = S(0x4a4a34, M_RIVER, .05f, 0, .12f);  // the Yarra is brown
    const Area &river = cityDef().river;
    for (int i = 0; i < 44; i++)
      for (float z = river.z0; z < river.z1; z += 38) {
        const float w = (X1 - X0 + 2 * R) / 44, x = X0 - R + i * w;
        m.quad({x, WATER_Y, z + 38}, {x + w, WATER_Y, z + 38}, {x + w, WATER_Y, z}, {x, WATER_Y, z});
      }
    auto strip = [&](vec3 a, vec3 b, vec3 out) {  // from the edge of the grid to the horizon
      const int c = l.cover((a.x + b.x) * .5f - out.x * .5f, (a.z + b.z) * .5f - out.z * .5f);
      m.st = c == MC_WET ? melCover(c) : S(0x5c6450, M_GRASS, .95f);
      m.quad(a, b, b + out * R, a + out * R);
    };
    const float d = 8;
    auto P = [&](float x, float z) { return vec3{x, l.land(x, z), z}; };
    for (float x = X0; x < X1; x += d) {
      strip(P(x, Z1), P(std::min(x + d, X1), Z1), {0, 0, 1});
      strip(P(std::min(x + d, X1), Z0), P(x, Z0), {0, 0, -1});
    }
    for (float z = Z0; z < Z1; z += d) {
      const float e = std::min(z + d, Z1);
      strip(P(X1, e), P(X1, z), {1, 0, 0});
      strip(P(X0, z), P(X0, e), {-1, 0, 0});
    }
    for (int k = 0; k < 4; k++) {
      const float x = k & 1 ? X1 : X0, z = k & 2 ? Z1 : Z0, a = k & 1 ? R : -R, b = k & 2 ? R : -R, y = l.land(x, z);
      m.st = S(0x5c6450, M_GRASS, .95f);
      const float xa = std::min(x, x + a), xb = std::max(x, x + a), za = std::min(z, z + b), zb = std::max(z, z + b);
      m.quad({xa, y, zb}, {xb, y, zb}, {xb, y, za}, {xa, y, za});
    }
    static const unsigned W[] = {0x8a4a36, 0xa89a80, 0x9a9c9c, 0x6e5a4c, 0xb8aa8c, 0x7a7e82, 0xc0b8a8, 0x5e6266};
    static const unsigned G[] = {0x3a6068, 0x4a3a26, 0x9ab0b4, 0x2a3034, 0x3a5a4a, 0x3a5a78};
    for (auto &b : l.box) {
      const bool glass = b.h > 45 && b.style % 3;
      const int st = glass ? b.style % 6 : b.h < 20 ? (b.style % 2 ? 0 : 6) : 1 + b.style % 5;
      m.st = glass ? S(G[st], M_CURTAIN, .1f, 0, st / 8.f) : S(W[b.style % 8], M_FACADE, .9f, 0, facadeParam(st));
      const float bay = glass ? 1.6f : 3.2f, fl = glass ? 3.9f : 3.4f, H = roundf(b.h / fl) * fl;
      const vec3 c{b.x, b.y - .5f, b.z}, u = yawDir(b.yaw) * b.hx, v = vec3{-sinf(b.yaw), 0, cosf(b.yaw)} * b.hz, up{0, H, 0};
      auto side = [&](vec3 p, vec3 q) {
        const float n = std::max(1.f, roundf(len(q - p) / bay)) * bay, k = (b.style % 89 + 1) * 64.f;
        m.quadUV(p, q, q + up, p + up, {k, 0, k + n, H});
        if (b.h > 45) melBackdropWall(p, q, H, glass, (int)(&b - l.box.data()));
      };
      side(c - u + v, c + u + v);
      side(c + u + v, c + u - v);
      side(c + u - v, c - u - v);
      side(c - u - v, c - u + v);
      m.st = S(0x6a6864, M_ROOF, .9f);
      m.quad(c - u + v + up, c + u + v + up, c + u - v + up, c - u - v + up);
    }
  }
