// ============================================================================
//  4a. WHICH CITY, AND THE LAND OF MELBOURNE
//      The game knows two cities. New York is laid out by rule in 01_map.inc;
//      Melbourne is a model made of one-metre cells, packed into
//      00_melbourne_data.inc by tools/minecraft. This file unpacks it once and
//      answers questions about it. Nothing here is touched in New York.
// ============================================================================

#define GRIDLOCK_CITIES 2
enum City { NEW_YORK, MELBOURNE };
static City gCity = NEW_YORK;  // set once, before the map is built
static inline bool melbourne() { return gCity == MELBOURNE; }
// What the rest of the game should ask instead of the name of the city.
static inline bool keepLeft() { return melbourne(); }  // the side of the road they drive on
static inline bool cellLand() { return melbourne(); }  // land, roads and houses come from a map of one-metre cells; if not, from the rules for New York

// Undoes the raw deflate format of RFC 1951. The data is our own, so a broken stream just ends early.
struct Inflate {
  const uint8_t *p, *e;
  uint32_t acc = 0;
  int have = 0;
  std::vector<uint8_t> out;
  struct Code {
    uint16_t count[16] = {}, sym[288] = {};
    void make(const uint8_t *len, int n) {
      uint16_t at[16] = {};
      for (uint16_t &c : count) c = 0;
      for (int i = 0; i < n; i++) count[len[i]]++;
      count[0] = 0;
      for (int i = 1; i < 16; i++) at[i] = (uint16_t)(at[i - 1] + count[i - 1]);
      for (int i = 0; i < n; i++)
        if (len[i]) sym[at[len[i]]++] = (uint16_t)i;
    }
  };
  int bits(int n) {
    while (have < n) {
      acc |= (uint32_t)(p < e ? *p++ : 0) << have;
      have += 8;
    }
    const int v = (int)(acc & ((1u << n) - 1));
    acc >>= n;
    have -= n;
    return v;
  }
  int next(const Code &c) {
    int code = 0, first = 0, at = 0;
    for (int l = 1; l < 16; l++) {
      code |= bits(1);
      const int n = c.count[l];
      if (code - n < first) return c.sym[at + code - first];
      at += n;
      first = (first + n) << 1;
      code <<= 1;
    }
    return 256;
  }
  Inflate(const uint8_t *q, size_t n, size_t size) : p(q), e(q + n) {
    static const uint16_t LB[] = {3, 4, 5, 6, 7, 8, 9, 10, 11, 13, 15, 17, 19, 23, 27, 31, 35, 43, 51, 59, 67, 83, 99, 115, 131, 163, 195, 227, 258, 0, 0},
                          DB[] = {1,   2,   3,   4,   5,   7,    9,    13,   17,   25,   33,   49,   65,    97,    129,  193,
                                  257, 385, 513, 769, 1025, 1537, 2049, 3073, 4097, 6145, 8193, 12289, 16385, 24577, 0, 0};
    static const uint8_t LX_[] = {0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2, 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 0, 0, 0},
                         DX[] = {0, 0, 0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6, 7, 7, 8, 8, 9, 9, 10, 10, 11, 11, 12, 12, 13, 13, 0, 0},
                         ORD[] = {16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15};
    out.reserve(size);
    for (bool last = false; !last && out.size() < size;) {
      last = bits(1);
      const int kind = bits(2);
      if (kind == 0) {
        acc = 0;
        have = 0;
        if (e - p < 4) return;
        size_t k = p[0] | p[1] << 8;
        p += 4;
        k = std::min(k, (size_t)(e - p));
        out.insert(out.end(), p, p + k);
        p += k;
        continue;
      }
      uint8_t len[320] = {};
      Code lit, dist;
      int nl = 288, nd = 30;
      if (kind == 1) {
        for (int i = 0; i < 288; i++) len[i] = i < 144 ? 8 : i < 256 ? 9 : i < 280 ? 7 : 8;
        for (int i = 0; i < 30; i++) len[288 + i] = 5;
      } else {
        nl = bits(5) + 257;
        nd = bits(5) + 1;
        const int nc = bits(4) + 4;
        uint8_t cl[19] = {};
        for (int i = 0; i < nc; i++) cl[ORD[i]] = (uint8_t)bits(3);
        Code c;
        c.make(cl, 19);
        for (int i = 0; i < nl + nd;) {
          const int s = next(c);
          if (s > 18) return;
          if (s < 16) {
            len[i++] = (uint8_t)s;
            continue;
          }
          const uint8_t v = s == 16 && i ? len[i - 1] : 0;
          for (int k = s == 16 ? 3 + bits(2) : s == 17 ? 3 + bits(3) : 11 + bits(7); k > 0 && i < nl + nd; k--) len[i++] = v;
        }
      }
      lit.make(len, nl);
      dist.make(len + nl, nd);
      while (out.size() < size) {
        const int s = next(lit);
        if (s < 256) {
          out.push_back((uint8_t)s);
          continue;
        }
        if (s == 256 || s > 285) break;
        const int n = LB[s - 257] + bits(LX_[s - 257]), d = next(dist);
        if (d > 29) return;
        const size_t back = DB[d] + (size_t)bits(DX[d]);
        if (back > out.size()) return;
        for (int k = 0; k < n; k++) out.push_back(out[out.size() - back]);
      }
    }
  }
};

enum MelCover : uint8_t { MC_NONE, MC_ROAD, MC_WALK, MC_PLAZA, MC_GRASS, MC_DIRT, MC_WET, MC_TRACK, MC_STONE };  // what lies on a cell of land
struct MelLand {
  struct Run {
    int16_t a, b;
    uint8_t m;
  };  // from a up to b, in half metres above MEL_Y0, of material m
  struct Columns {
    std::vector<uint32_t> first;
    std::vector<Run> run;
  };  // first[c] .. first[c + 1]: what stands on cell c, from the ground up
  struct Tree {
    float x, z, h, r;
  };
  struct Box {
    float x, z, hx, hz, yaw, y, h;
    int style, row;
  };  // the made-up houses around the model; row 0 stands next to it
  int GX = 0, GZ = 0, H2 = 0, bx = 0, bz = 0, bw = 0, bh = 0;
  std::vector<float> y, dy;  // height at the middle of every cell; dy, over: the same for the decks of the bridge and of the road over the underpass
  std::vector<uint8_t> flag, over;
  Columns stand, thin;
  std::vector<Tree> tree;
  std::vector<Box> box;

  static float tri(const std::vector<float> &g, int nx, int nz, float u, float v) {
    const int i = std::max(0, std::min(nx - 2, (int)floorf(u))), j = std::max(0, std::min(nz - 2, (int)floorf(v)));
    u = sat(u - i);
    v = sat(v - j);
    const float a = g[j * nx + i], b = g[j * nx + i + 1], c = g[(j + 1) * nx + i], d = g[(j + 1) * nx + i + 1];
    return u > v ? a + (b - a) * u + (d - b) * v : a + (d - c) * u + (c - a) * v;
  }
  bool on(int i, int j) const { return i >= 0 && j >= 0 && i < GX && j < GZ; }
  int cx(float x) const { return (int)floorf(x - MEL_X0); }
  int cz(float z) const { return (int)floorf(z - MEL_Z0); }
  float land(float x, float z) const { return tri(y, GX, GZ, x - MEL_X0 - .5f, z - MEL_Z0 - .5f); }
  int coverAt(int i, int j) const { return on(i, j) ? flag[j * GX + i] & 15 : (int)MC_GRASS; }
  int cover(float x, float z) const { return coverAt(cx(x), cz(z)); }
  bool outsideAt(int i, int j) const { return !on(i, j) || flag[j * GX + i] >> 4 & 1; }
  bool deckAt(int i, int j) const { return i >= bx && j >= bz && i < bx + bw && j < bz + bh && over[(j - bz) * bw + i - bx]; }
  float deckY(int i, int j) const { return dy[(j - bz) * bw + i - bx]; }
  int deckCover(int i, int j) const { return over[(j - bz) * bw + i - bx]; }
  // Height of the deck at a point, or far below when there is none.
  float deck(float x, float z) const { return deckAt(cx(x), cz(z)) ? tri(dy, bw, bh, x - MEL_X0 - bx - .5f, z - MEL_Z0 - bz - .5f) : -1e9f; }
  // The surface a road or a path at height h runs on: the deck where it is about that high, the land below it otherwise.
  float level(float x, float z, float h) const {
    const float d = deck(x, z);
    return d > -100 && fabsf(d - h) < fabsf(land(x, z) - h) ? d : land(x, z);
  }
  // What somebody or something at height h would come down on: the deck, unless they are under it.
  float floor(float x, float z, float h) const {
    const float d = deck(x, z);
    return d <= h ? std::max(d, land(x, z)) : land(x, z);
  }
  static constexpr float POOL = .8f;  // depth of the ponds
  float water(float x, float z) const {
    const int i = cx(x), j = cz(z);
    if (!on(i, j) || (flag[j * GX + i] & 15) != MC_WET) return -1e9f;
    const float h = y[j * GX + i];
    return h < -3 ? -2.2f : h + POOL;
  }

  MelLand() {
    std::vector<uint8_t> z;
    z.reserve(MEL_ZIP + 160);
    uint32_t w = 0;
    int k = 0;
    for (const char *s : MEL_DATA)
      for (; *s; s++) {
        w = w * 85 + (uint32_t)(*s - 35 - (*s > '\\'));
        if (++k < 5) continue;
        for (int b = 24; b >= 0; b -= 8) z.push_back((uint8_t)(w >> b));
        w = 0;
        k = 0;
      }
    const std::vector<uint8_t> raw = Inflate(z.data(), std::min(z.size(), (size_t)MEL_ZIP), MEL_RAW).out;
    if (raw.size() != (size_t)MEL_RAW) {
      fprintf(stderr, "the Melbourne map is damaged\n");
      exit(1);
    }
    const uint8_t *at = raw.data();
    auto part = [&] {
      uint32_t n;
      memcpy(&n, at, 4);
      const uint8_t *p = at + 4;
      at = p + n;
      return p;
    };
    auto var = [](const uint8_t *&p) {
      uint32_t v = 0;
      for (int s = 0;; s += 7) {
        const uint8_t b = *p++;
        v |= (uint32_t)(b & 127) << s;
        if (b < 128) return v;
      }
    };
    int32_t head[9];
    memcpy(head, part(), sizeof head);
    GX = head[0], GZ = head[1], H2 = head[2], bx = head[3], bz = head[4], bw = head[5], bh = head[6];
    auto heights = [&](std::vector<float> &o, int nx, int nz) {
      const uint8_t *p = part();
      std::vector<int> q(nx * nz);
      o.resize(nx * nz);
      for (int j = 0; j < nz; j++)
        for (int i = 0; i < nx; i++) {
          const uint32_t v = var(p);
          const int l = i ? q[j * nx + i - 1] : 0, u = j ? q[(j - 1) * nx + i] : 0, d = i && j ? q[(j - 1) * nx + i - 1] : 0;
          q[j * nx + i] = (int)(v >> 1) * (v & 1 ? -1 : 1) - (int)(v & 1) + l + u - d;
          o[j * nx + i] = q[j * nx + i] / 32.f;
        }
    };
    heights(y, GX, GZ);
    const uint8_t *f = part();
    flag.assign(f, f + GX * GZ);
    heights(dy, bw, bh);
    f = part();
    over.assign(f, f + bw * bh);
    {  // heights a few cells past the edge of the deck, so that it stays level right up to it
      std::vector<uint8_t> has(over);
      for (int n = 0; n < 3; n++) {
        const auto was = has;
        for (int j = 0; j < bh; j++)
          for (int i = 0; i < bw; i++)
            if (!was[j * bw + i]) {
              float sum = 0;
              int k = 0;
              for (int b = std::max(0, j - 1); b <= std::min(bh - 1, j + 1); b++)
                for (int a = std::max(0, i - 1); a <= std::min(bw - 1, i + 1); a++)
                  if (was[b * bw + a]) sum += dy[b * bw + a], k++;
              if (k) dy[j * bw + i] = sum / k, has[j * bw + i] = 1;
            }
      }
    }
    auto columns = [&](Columns &o) {
      const uint8_t *n = part(), *gap = part(), *len = part(), *m = part();
      o.first.resize(GX * GZ + 1);
      for (int c = 0; c < GX * GZ; c++) {
        o.first[c] = (uint32_t)o.run.size();
        int h = 0;
        for (uint32_t k = var(n); k > 0; k--) {
          const int a = h + (int)var(gap);
          h = a + (int)var(len);
          o.run.push_back({(int16_t)a, (int16_t)h, *m++});
        }
      }
      o.first[GX * GZ] = (uint32_t)o.run.size();
    };
    columns(stand);
    columns(thin);
    auto shorts = [&](int n, int fields) {
      std::vector<int16_t> v(n * fields);
      memcpy(v.data(), part(), v.size() * 2);
      return v;
    };
    const int nt = head[7], nb = head[8];
    const auto t = shorts(nt, 4), b = shorts(nb, 9);
    for (int i = 0; i < nt; i++) tree.push_back({MEL_X0 + t[i] * .1f, MEL_Z0 + t[nt + i] * .1f, t[2 * nt + i] * .1f, t[3 * nt + i] * .1f});
    for (int i = 0; i < nb; i++)
      box.push_back({b[i] * .1f, b[nb + i] * .1f, b[2 * nb + i] * .1f, b[3 * nb + i] * .1f, b[4 * nb + i] * .001f, b[5 * nb + i] / 32.f, b[6 * nb + i] * .1f,
                     b[7 * nb + i], b[8 * nb + i]});
  }
};
static const MelLand &melLand() {
  static const MelLand l;
  return l;
}
// Where the player is turned back.
static constexpr float MEL_EDGE = 24;
