// ============================================================================
//  4c. A MAP MADE OF CELLS
//      Land as a grid of one-metre cells, and the roads, houses and places on
//      it. Melbourne is one, out of the program (00c_melbourne.inc); others
//      come from files (05c_map_file.inc). A CellMap owns all it holds and can
//      be copied, moved and exchanged as a whole. cellMap() is the one that is
//      loaded. Nothing here is touched in New York.
// ============================================================================

enum LandCover : uint8_t { MC_NONE, MC_ROAD, MC_WALK, MC_PLAZA, MC_GRASS, MC_DIRT, MC_WET, MC_TRACK, MC_STONE, MC_COUNT };  // what lies on a cell of land
struct MapNode {
  int id;
  float x, y, z;
  bool lights;  // it has signals where more than two roads meet, however narrow they are
};
struct MapRoad {
  int id;
  const char *name;
  int a, b;  // the ids of the nodes at its ends, not their places in the list: see find()
  int kind;  // 0 a wide street, 1 a street, 2 a lane, which goes one way only: from a to b
  int tram;
  float hw;  // half its width between the kerbs
  std::vector<vec3> p;
  bool made = false;  // drawn in the editor: the ground follows it, see 05d_shaping.inc
  bool high = false;  // and with heights of its own: where it is far enough above or below another road they pass each other, without a junction
};
struct MapCorner {
  float x, z;
  uint8_t face;  // what the wall from here to the next looks at: CityPlan::Face
};
struct MapHouse {
  int id;
  float y, h;  // the footway in front of it, and its height above that
  uint8_t glass, tint;  // percent of the walls, and the style of the glass
  static const unsigned PAINTED = 1u << 24;
  unsigned wall;  // with PAINTED: somebody wants exactly this colour. Otherwise CityPlan::melLot may choose another one like it
  int b;  // decides how it looks; parts of one building share it
  std::vector<MapCorner> corner;
  bool made = false;  // in the editor: it stands on the ground, whatever that does
  bool alike(const MapHouse &o) const { return h == o.h && glass == o.glass && tint == o.tint && wall == o.wall; }
  void wear(const MapHouse &o) { h = o.h, glass = o.glass, tint = o.tint, wall = o.wall; }
};
// What a CityDef says, held by the map itself. Only the names of places are kept elsewhere: see kept().
struct MapPlaces {
  bool left = true;
  CityLook look = LOOK_MELBOURNE;
  std::string slogan;
  float cabs = 1, mall = 0, homeYaw = 0;
  vec3 home;
  Area chart{}, river{};
  vec2 garden{ANY, ANY};
  std::array<const char *, DISTRICTS> district{};
  std::vector<Refuge> hospital, police;
  std::vector<Booth> paint, stall, flat;
  std::vector<Zone> zone;
  std::vector<Trades> trades;
  std::vector<Trail> trail;
  std::vector<TramWay> tram;
  std::vector<MapMark> mark;
  std::vector<Stand> stand;
  std::vector<Flight> flight;
};
// Names are passed about as plain pointers, and may outlive the map they came with, so every different one is kept until the program ends. Main thread only.
static const char *kept(const std::string &s) {
  static std::set<std::string> all;
  return all.insert(s).first->c_str();
}

// How the picture draws the edge where what lies on a cell meets something else beside it. Nobody walks or drives any differently for it.
// ANGULAR: steps become straight lines, which is what everybody gets who has not asked for anything else. STEPS: cells stay cells. CURVED: as ANGULAR, with
// round corners. From FADE on the two lie over each other: they fade, they grow into each other in patches, or a row of stone runs between them.
enum BlendKind : uint8_t { BL_ANGULAR, BL_STEPS, BL_CURVED, BL_FADE, BL_MERGE, BL_EDGING, BLENDS };
static const char *const BLEND_KEYS[BLENDS] = {"angular", "steps", "curved", "fade", "merge", "edging"};
struct CellMap {
  static const int LEAST = 64, MOST = 2048, HIGHEST = 512;  // cells along a side; half metres that something may reach above Y0
  static constexpr float LOW = -100, HIGH = 500;            // where land can be, in metres
  static constexpr float EDGE = 24;                         // so far from the edge the player is turned back
  struct Run {
    int16_t a, b;
    uint8_t m;
  };  // from a up to b, in half metres above Y0, of material m
  struct Columns {
    std::vector<uint32_t> first;
    std::vector<Run> run;
  };  // first[c] .. first[c + 1]: what stands on cell c, from the ground up
  struct Tree {
    float x, z, h, r;
    bool gone() const { return h <= 0 && r <= 0; }
    float size() const { return std::max(h, r * 2.2f); }  // how high it looks: the picture knows only one size
    bool operator==(const Tree &o) const { return x == o.x && z == o.z && h == o.h && r == o.r; }
  };
  struct Box {
    float x, z, hx, hz, yaw, y, h;
    int style, row;
  };  // the made-up houses around the model; row 0 stands next to it
  uint64_t id = 0;  // drawn once, as that of a level; 0 for the city of the program
  std::string name;
  int X0 = 0, Z0 = 0;  // where the grid begins, in metres
  float Y0 = 0;        // what stands on it is counted from here
  int GX = 0, GZ = 0, H2 = 0, bx = 0, bz = 0, bw = 0, bh = 0;
  std::vector<float> y, dy;  // height at the middle of every cell; dy, over: the same for the decks of the bridge and of the road over the underpass
  std::vector<uint8_t> flag, over;
  Columns stand, thin;
  std::vector<Tree> tree;  // how one looks depends on its place in the list, so whoever takes one away leaves a hole there: see felled()
  std::vector<Box> box;
  std::vector<MapNode> node;  // these three by number, which is theirs for good: nothing else ever gets it, so that edits and other players can name them
  std::vector<MapRoad> road;
  std::vector<MapHouse> house;
  int next = 0;  // the next free number, for any of the three
  bool made = false;  // begun in the editor, not a copy of a city
  struct Decks {
    int bx = 0, bz = 0, bw = 0, bh = 0;
    std::vector<float> dy;
    std::vector<uint8_t> over;
  };
  std::vector<float> base;  // land, cover and decks without the roads that were drawn in the editor. Empty until somebody shapes the map
  std::vector<uint8_t> under;
  Decks deckBase;
  std::vector<int16_t> pool;  // how high the water of a cell stands, as AS_BEFORE or in steps of 1 / WET m. Empty until somebody gives water a height of its own
  std::vector<uint8_t> blend;  // BlendKind of every cell: of the land, a deck and blocks there alike. Empty until somebody has chosen one
  MapPlaces place;

  template <class T>
  static int find(const std::vector<T> &v, int id) {  // where number id is in the list, or -1
    const auto i = std::lower_bound(v.begin(), v.end(), id, [](const T &a, int k) { return a.id < k; });
    return i != v.end() && i->id == id ? (int)(i - v.begin()) : -1;
  }

  Tree felled() const { return {(float)X0, (float)Z0, 0, 0}; }

  template <class At>
  static float between(int nx, int nz, float u, float v, At at) {  // between the middles of the cells around a point, on the same two triangles everywhere
    const int i = std::max(0, std::min(nx - 2, (int)floorf(u))), j = std::max(0, std::min(nz - 2, (int)floorf(v)));
    u = sat(u - i);
    v = sat(v - j);
    const float a = at(i, j), b = at(i + 1, j), c = at(i, j + 1), d = at(i + 1, j + 1);
    return u > v ? a + (b - a) * u + (d - b) * v : a + (d - c) * u + (c - a) * v;
  }
  static float tri(const std::vector<float> &g, int nx, int nz, float u, float v) {
    return between(nx, nz, u, v, [&](int i, int j) { return g[j * nx + i]; });
  }
  bool on(int i, int j) const { return i >= 0 && j >= 0 && i < GX && j < GZ; }
  int cx(float x) const { return (int)floorf(x - X0); }
  int cz(float z) const { return (int)floorf(z - Z0); }
  // The height of the land that counts for a cell. Where a bridge begins, the next cell is under its deck, with the river bed or the lower road for land:
  // blended with that, the last half metre of the road would dip towards it. So the first cell of the deck counts as level with the road, at most a
  // centimetre below the deck: enough that the two do not flicker, too little to show as a step. A road whose end has been raised or dug is followed, as
  // long as it is nearer to the deck than to what lies hidden under it. Not under a roof: that is the side of a tunnel.
  float shore(int i, int j) const {
    const float own = y[j * GX + i];
    if (!deckAt(i, j) || roofAt(i, j) || deckY(i, j) - own < 1.5f) return own;
    const float deck = deckY(i, j);
    float sum = 0;
    int n = 0;
    for (int k = 0; k < 4; k++) {
      const int a = i + (k == 0) - (k == 1), b = j + (k == 2) - (k == 3);
      if (on(a, b) && !deckAt(a, b) && y[b * GX + a] > (own + deck) * .5f) sum += y[b * GX + a], n++;
    }
    return n ? std::min(sum / n, deck) - .01f : own;
  }
  float landAt(float u, float v) const {  // u, v: in cells, 0 is the middle of the first one
    return between(GX, GZ, u, v, [&](int i, int j) { return shore(i, j); });
  }
  float land(float x, float z) const { return landAt(x - X0 - .5f, z - Z0 - .5f); }
  int coverAt(int i, int j) const { return on(i, j) ? flag[j * GX + i] & 15 : (int)MC_GRASS; }
  int cover(float x, float z) const { return coverAt(cx(x), cz(z)); }
  bool outsideAt(int i, int j) const { return !on(i, j) || flag[j * GX + i] >> 4 & 1; }
  bool deckAt(int i, int j) const { return i >= bx && j >= bz && i < bx + bw && j < bz + bh && over[(j - bz) * bw + i - bx]; }
  float deckY(int i, int j) const { return dy[(j - bz) * bw + i - bx]; }
  int deckCover(int i, int j) const { return over[(j - bz) * bw + i - bx]; }
  // A deck out of grass, earth or stone is no bridge but the roof of a tunnel: it belongs to the land, and trees grow on it. The converter in
  // tools/minecraft makes such roofs, too. Melbourne has only streets, tracks and footways on its decks.
  static bool soil(int c) { return c == MC_GRASS || c == MC_DIRT || c == MC_STONE; }
  bool roofAt(int i, int j) const { return deckAt(i, j) && soil(deckCover(i, j)); }
  float grows(float x, float z) const { return roofAt(cx(x), cz(z)) ? deck(x, z) : land(x, z); }  // where a tree stands
  // Height of the deck at a point, or far below when there is none.
  float deck(float x, float z) const { return deckAt(cx(x), cz(z)) ? tri(dy, bw, bh, x - X0 - bx - .5f, z - Z0 - bz - .5f) : -1e9f; }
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
  static constexpr float DECK = .9f;   // how thick the deck of a bridge is
  static constexpr float POOL = .8f;  // depth of the ponds
  // Water stands POOL above its bed, or is the river, unless it has a height of its own. That is kept in steps that hold a bed (1/32 m), POOL, the river and
  // tenths of a metre exactly.
  static constexpr int WET = 160, SHALLOW = 48, DEEP = 4800;  // the least and the most above the bed: 0.3 and 30 m
  static constexpr int WET_LOW = -20 * WET, WET_HIGH = 204 * WET;
  static constexpr int16_t AS_BEFORE = INT16_MIN;
  // The spare bit of a cover. On dry land: a puddle lies there. In water: it is clear, not brown like the rivers and ponds of the city.
  // Not 32: the converter in tools/minecraft sets that where a deck lies above the land.
  static constexpr int PUDDLE = 64, CLEAR = 64;
  static int usual(float bed) { return bed < -3 ? -352 : (int)lroundf(bed * WET) + 128; }
  static int above(float bed, int surface) { return surface - (int)lroundf(bed * WET); }
  static bool holds(float bed, int surface) {
    return surface >= WET_LOW && surface <= WET_HIGH && above(bed, surface) >= SHALLOW && above(bed, surface) <= DEEP;
  }
  // The bed at height h, or as near to it as the water above allows.
  static float bed(int surface, float h) {
    const int most = std::min(200 * 32, (int)floorf((surface - SHALLOW) / 5.f)), least = std::max(-20 * 32, (int)ceilf((surface - DEEP) / 5.f));
    return (float)std::min(most, std::max(least, (int)floorf(clampf(h, -20, 204) * 32 + .5f))) / 32;
  }
  bool own(size_t c) const { return !pool.empty() && pool[c] != AS_BEFORE; }  // a height of its own
  int surface(size_t c) const {  // of a cell of water, on the land without roads
    return pool.empty() || pool[c] == AS_BEFORE ? usual((base.empty() ? y : base)[c]) : pool[c];
  }
  int blendAt(int i, int j) const { return blend.empty() || !on(i, j) ? (int)BL_ANGULAR : blend[(size_t)j * GX + i]; }
  static bool angular(const std::vector<uint8_t> &v) { return std::all_of(v.begin(), v.end(), [](uint8_t b) { return b == BL_ANGULAR; }); }
  void setBlend(size_t c, uint8_t v) {
    if (blend.empty() && v != BL_ANGULAR) blend.assign(y.size(), BL_ANGULAR);
    if (!blend.empty()) blend[c] = v;
  }
  void setPool(size_t c, int16_t v) {
    if (pool.empty() && v != AS_BEFORE) pool.assign(y.size(), AS_BEFORE);
    if (!pool.empty()) pool[c] = v;
  }
  void setSurface(size_t c, int surface) { setPool(c, surface == usual(base[c]) ? AS_BEFORE : (int16_t)surface); }  // the bed has to be there already
  float water(float x, float z) const {
    const int i = cx(x), j = cz(z);
    if (!on(i, j) || (flag[j * GX + i] & 15) != MC_WET) return -1e9f;
    if (!pool.empty() && pool[j * GX + i] != AS_BEFORE) return pool[j * GX + i] / (float)WET;
    const float h = y[j * GX + i];
    return h < -3 ? -2.2f : h + POOL;
  }

  // The surface next to a deck is taken to be as high as its edge, three cells far, so that it stays level right up to it. After every change of dy or over.
  void rimDeck() { rimDeck(dy, over, bw, bh); }
  static void rimDeck(std::vector<float> &dy, const std::vector<uint8_t> &over, int bw, int bh) {
    for (size_t i = 0; i < over.size(); i++)
      if (!over[i]) dy[i] = 0;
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

  // ---- the packed form ----
  // Parts one after another, each behind its length: sizes; heights and cover of the land; heights and cover of the decks; what stands and what is thin, as
  // columns; trees; the houses around it. tools/minecraft/pack.py writes the same. Heights are kept in steps of 1/32 m, trees and houses in tenths of a metre.
  struct Bytes {
    const uint8_t *p, *e;
    bool ok = true;
    size_t left() const { return (size_t)(e - p); }
    uint8_t byte() { return p < e ? *p++ : (ok = false, (uint8_t)0); }
    uint32_t var() {
      uint32_t v = 0;
      for (int s = 0; s < 35; s += 7) {
        const uint8_t b = byte();
        v |= (uint32_t)(b & 127) << s;
        if (b < 128) return v;
      }
      ok = false;
      return 0;
    }
    int16_t half() {
      const uint8_t a = byte(), b = byte();
      return (int16_t)(a | b << 8);
    }
    int32_t whole() {
      uint32_t v = 0;
      for (int s = 0; s < 32; s += 8) v |= (uint32_t)byte() << s;
      return (int32_t)v;
    }
    Bytes part() {
      const uint32_t n = (uint32_t)whole();
      if (!ok || n > left()) return ok = false, Bytes{p, p, false};
      p += n;
      return {p - n, p};
    }
    bool done() const { return ok && p == e; }
  };
  static bool heights(Bytes p, std::vector<float> &o, int nx, int nz) {
    if ((size_t)nx * nz > p.left()) return false;  // before any memory is taken
    std::vector<int> v((size_t)nx * nz);
    o.resize(v.size());
    for (int j = 0; j < nz; j++)
      for (int i = 0; i < nx; i++) {
        const uint32_t c = p.var();
        const int l = i ? v[j * nx + i - 1] : 0, u = j ? v[(j - 1) * nx + i] : 0, d = i && j ? v[(j - 1) * nx + i - 1] : 0;
        const int64_t h = (int64_t)(c >> 1) * (c & 1 ? -1 : 1) - (int)(c & 1) + l + u - d;
        if (!p.ok || h < (int)LOW * 32 || h > (int)HIGH * 32) return false;
        v[j * nx + i] = (int)h;
        o[j * nx + i] = (int)h / 32.f;
      }
    return p.done();
  }
  static bool covers(Bytes p, std::vector<uint8_t> &o, size_t n, int most, int bits) {  // the lowest bits hold a kind of cover
    if (p.left() != n) return false;
    o.assign(p.p, p.e);
    return std::all_of(o.begin(), o.end(), [&](uint8_t v) { return v < most && (v & bits) < MC_COUNT; });
  }
  // Fills the grid, the trees and the houses around it. X0, Z0 and Y0 have to be there already. The bytes may come from anybody: false says why they are
  // refused, and then the map is good for nothing.
  bool unpack(const std::vector<uint8_t> &raw, std::string &why) {
    Bytes in{raw.data(), raw.data() + raw.size()};
    auto no = [&](const char *s) { return why = s, false; };
    Bytes q = in.part();
    int32_t head[9];
    for (int32_t &v : head) v = q.whole();
    if (!q.done()) return no("the size of the land is missing");
    GX = head[0], GZ = head[1], H2 = head[2], bx = head[3], bz = head[4], bw = head[5], bh = head[6];
    const int nt = head[7], nb = head[8];
    if (GX < LEAST || GZ < LEAST || GX > MOST || GZ > MOST || H2 < 1 || H2 > HIGHEST) return no("the land is too large or too small");
    if (bx < 0 || bz < 0 || bw < 0 || bh < 0 || bw > GX - bx || bh > GZ - bz || !bw != !bh || bw == 1 || bh == 1) return no("the decks lie outside the land");
    if (!heights(in.part(), y, GX, GZ)) return no("the heights of the land are damaged");
    if (!covers(in.part(), flag, (size_t)GX * GZ, 128, 15)) return no("the cover of the land is damaged");
    if (!heights(in.part(), dy, bw, bh)) return no("the heights of the decks are damaged");
    if (!covers(in.part(), over, (size_t)bw * bh, 256, 255)) return no("the cover of the decks is damaged");
    rimDeck();
    auto columns = [&](Columns &o) {
      Bytes n = in.part(), gap = in.part(), len = in.part(), m = in.part();
      if (!in.ok) return false;
      o.run.clear();
      o.run.reserve(m.left());
      o.first.assign((size_t)GX * GZ + 1, 0);
      for (size_t c = 0; c < (size_t)GX * GZ; c++) {
        o.first[c] = (uint32_t)o.run.size();
        uint32_t h = 0;
        for (uint32_t k = n.var(); k > 0; k--) {
          const uint32_t a = gap.var(), l = len.var();
          const uint8_t what = m.byte();
          const uint32_t top = (uint32_t)H2;
          if (!n.ok || !gap.ok || !len.ok || !m.ok || a > top || !l || l > top || h + a + l > top || what >= MM_COUNT) return false;
          h += a;
          o.run.push_back({(int16_t)h, (int16_t)(h + l), what});
          h += l;
        }
      }
      o.first.back() = (uint32_t)o.run.size();
      return n.done() && gap.done() && len.done() && m.done();
    };
    if (!columns(stand) || !columns(thin)) return no("what stands on the land is damaged");
    auto shorts = [&](std::vector<int16_t> &v, int n, int fields) {
      Bytes p = in.part();
      if (n < 0 || p.left() != (size_t)n * fields * 2) return false;
      v.resize((size_t)n * fields);
      for (int16_t &s : v) s = p.half();
      return true;
    };
    std::vector<int16_t> t, b;
    if (!shorts(t, nt, 4) || !shorts(b, nb, 9) || !in.done()) return no("the trees or the houses around the land are damaged");
    tree.clear();
    box.clear();
    for (int i = 0; i < nt; i++) {
      tree.push_back({X0 + t[i] * .1f, Z0 + t[nt + i] * .1f, t[2 * nt + i] * .1f, t[3 * nt + i] * .1f});
      if (t[i] < 0 || t[i] > GX * 10 || t[nt + i] < 0 || t[nt + i] > GZ * 10 || t[2 * nt + i] < 0 || t[2 * nt + i] > 800 || t[3 * nt + i] < 0 ||
          t[3 * nt + i] > 400)
        return no("a tree is outside the land, or too large");
    }
    for (int i = 0; i < nb; i++) {
      box.push_back({b[i] * .1f, b[nb + i] * .1f, b[2 * nb + i] * .1f, b[3 * nb + i] * .1f, b[4 * nb + i] * .001f, b[5 * nb + i] / 32.f, b[6 * nb + i] * .1f,
                     b[7 * nb + i], b[8 * nb + i]});
      const Box &q = box.back();
      if (!(q.hx > .4f && q.hz > .4f && q.hx < 200 && q.hz < 200 && q.y > LOW && q.y < HIGH && q.h > .9f && q.h < 600 && q.style >= 0 && q.row >= 0))
        return no("a house around the land is too large or too small");
    }
    return true;
  }
  // The land without the roads of the editor (base, under, deckBase), once the land itself is there: whether there are decks and where they lie; its heights,
  // as what has to be added to those of the land; its cover; heights and cover of its decks.
  bool unpackBase(const std::vector<uint8_t> &raw, std::string &why) {
    auto no = [&](const char *s) { return why = s, false; };
    Bytes in{raw.data(), raw.data() + raw.size()};
    Bytes q = in.part(), h = in.part();
    Decks &d = deckBase;
    for (int *v : {&d.bx, &d.bz, &d.bw, &d.bh}) *v = q.whole();
    if (!q.done() || d.bx < 0 || d.bz < 0 || d.bw < 0 || d.bh < 0 || d.bw > GX - d.bx || d.bh > GZ - d.bz || !d.bw != !d.bh || d.bw == 1 || d.bh == 1)
      return no("the decks below the roads lie outside the land");
    if (d.bw && (d.bx < bx || d.bz < bz || d.bx + d.bw > bx + bw || d.bz + d.bh > bz + bh)) return no("the decks below the roads lie outside the others");
    if (h.left() < y.size()) return no("the land below the roads is damaged");
    base.resize(y.size());
    for (size_t i = 0; i < y.size(); i++) {
      const uint32_t c = h.var();
      const int64_t v = (int64_t)(c >> 1) * (c & 1 ? -1 : 1) - (int)(c & 1) + (int)lroundf(y[i] * 32);
      if (!h.ok || v < (int)LOW * 32 || v > (int)HIGH * 32) return no("the land below the roads is damaged");
      base[i] = (float)(int)v / 32.f;
    }
    if (!h.done() || !covers(in.part(), under, y.size(), 128, 15)) return no("the land below the roads is damaged");
    if (!heights(in.part(), d.dy, d.bw, d.bh) || !covers(in.part(), d.over, (size_t)d.bw * d.bh, 256, 255) || !in.done())
      return no("the decks below the roads are damaged");
    rimDeck(d.dy, d.over, d.bw, d.bh);
    return true;
  }
  // The heights of water, once base and under are there: for every cell of water 0 if it has none of its own, else what has to be added to the last one, and 1.
  bool unpackPool(const std::vector<uint8_t> &raw, std::string &why) {
    auto no = [&](const char *s) { return pool.clear(), why = s, false; };
    if (base.size() != y.size() || under.size() != y.size()) return no("there is water, but no land below the roads");
    Bytes p{raw.data(), raw.data() + raw.size()};
    pool.assign(y.size(), AS_BEFORE);
    int64_t last = 0;
    bool any = false;
    for (size_t i = 0; i < y.size(); i++) {
      if ((under[i] & 15) != MC_WET) continue;
      const uint32_t c = p.var();
      if (!p.ok) return no("the water is damaged");
      if (!c) continue;
      last += (int64_t)((c - 1) >> 1) * ((c - 1) & 1 ? -1 : 1) - (int)((c - 1) & 1);
      if (last < WET_LOW || last > WET_HIGH || !holds(base[i], (int)last) || last == usual(base[i])) return no("the water is damaged");
      pool[i] = (int16_t)last, any = true;
    }
    return (p.done() && any) || no("the water is damaged");
  }
  // One byte for every cell, once the land is there.
  bool unpackBlend(const std::vector<uint8_t> &raw, std::string &why) {
    if (raw.size() != y.size() || std::any_of(raw.begin(), raw.end(), [](uint8_t v) { return v >= BLENDS; }))
      return why = "how its edges look is damaged", false;
    return blend = raw, true;
  }
  static void u32(std::vector<uint8_t> &to, uint32_t v) {
    for (int s = 0; s < 32; s += 8) to.push_back((uint8_t)(v >> s));
  }
  static void var(std::vector<uint8_t> &to, uint32_t v) {
    for (; v > 127; v >>= 7) to.push_back((uint8_t)(v | 128));
    to.push_back((uint8_t)v);
  }
  static void signedVar(std::vector<uint8_t> &to, int c) { var(to, c < 0 ? (uint32_t)-c * 2 - 1 : (uint32_t)c * 2); }
  static void part(std::vector<uint8_t> &to, const std::vector<uint8_t> &v) {
    u32(to, (uint32_t)v.size());
    to.insert(to.end(), v.begin(), v.end());
  }
  static std::vector<uint8_t> packed(const std::vector<float> &h, int nx, int nz, const std::vector<uint8_t> *only) {  // what heights reads
    std::vector<int> v((size_t)nx * nz);
    for (size_t i = 0; i < v.size(); i++) v[i] = only && !(*only)[i] ? 0 : (int)lroundf(h[i] * 32);
    std::vector<uint8_t> z;
    for (int j = 0; j < nz; j++)
      for (int i = 0; i < nx; i++) {
        const int l = i ? v[j * nx + i - 1] : 0, u = j ? v[(j - 1) * nx + i] : 0, d = i && j ? v[(j - 1) * nx + i - 1] : 0;
        signedVar(z, v[j * nx + i] - l - u + d);
      }
    return z;
  }
  // The same bytes that unpackBase and unpack read.
  std::vector<uint8_t> packBase() const {
    std::vector<uint8_t> o, head, h;
    const Decks &d = deckBase;
    for (int v : {d.bx, d.bz, d.bw, d.bh}) u32(head, (uint32_t)v);
    for (size_t i = 0; i < y.size(); i++) signedVar(h, (int)lroundf(base[i] * 32) - (int)lroundf(y[i] * 32));
    for (const auto &v : {head, h, under, packed(d.dy, d.bw, d.bh, &d.over), d.over}) part(o, v);
    return o;
  }
  std::vector<uint8_t> packPool() const {  // nothing if no water has a height of its own
    std::vector<uint8_t> o;
    int last = 0;
    bool any = false;
    for (size_t i = 0; i < pool.size(); i++) {
      if ((under[i] & 15) != MC_WET) continue;
      const int d = pool[i] - last;
      if (pool[i] == AS_BEFORE)
        o.push_back(0);
      else
        var(o, (d < 0 ? (uint32_t)-d * 2 - 1 : (uint32_t)d * 2) + 1), last = pool[i], any = true;
    }
    return any ? o : std::vector<uint8_t>();
  }
  std::vector<uint8_t> packBlend() const {  // nothing if every edge looks as it always did
    return angular(blend) ? std::vector<uint8_t>() : blend;
  }
  std::vector<uint8_t> pack() const {
    std::vector<uint8_t> o;
    std::vector<uint8_t> head;
    for (int v : {GX, GZ, H2, bx, bz, bw, bh, (int)tree.size(), (int)box.size()}) u32(head, (uint32_t)v);
    part(o, head);
    part(o, packed(y, GX, GZ, nullptr));
    part(o, flag);
    part(o, packed(dy, bw, bh, &over));
    part(o, over);
    for (const Columns *c : {&stand, &thin}) {
      std::vector<uint8_t> n, gap, l, m;
      for (size_t i = 0; i + 1 < c->first.size(); i++) {
        var(n, c->first[i + 1] - c->first[i]);
        int h = 0;
        for (uint32_t k = c->first[i]; k < c->first[i + 1]; k++) {
          const Run &r = c->run[k];
          var(gap, (uint32_t)(r.a - h));
          var(l, (uint32_t)(r.b - r.a));
          m.push_back(r.m);
          h = r.b;
        }
      }
      for (const auto *v : {&n, &gap, &l, &m}) part(o, *v);
    }
    std::vector<uint8_t> t, b;
    auto field = [](std::vector<uint8_t> &to, float v) {
      const int k = (int)lroundf(v);
      to.push_back((uint8_t)k);
      to.push_back((uint8_t)(k >> 8));
    };
    for (int f = 0; f < 4; f++)
      for (const Tree &q : tree) field(t, (f == 0 ? q.x - X0 : f == 1 ? q.z - Z0 : f == 2 ? q.h : q.r) * 10);
    for (int f = 0; f < 9; f++)
      for (const Box &q : box)
        field(b, f == 0   ? q.x * 10
                 : f == 1 ? q.z * 10
                 : f == 2 ? q.hx * 10
                 : f == 3 ? q.hz * 10
                 : f == 4 ? q.yaw * 1000
                 : f == 5 ? q.y * 32
                 : f == 6 ? q.h * 10
                 : f == 7 ? q.style
                          : q.row);
    part(o, t);
    part(o, b);
    return o;
  }
};
static const CellMap &cellMap();  // the one that is loaded: 00c_melbourne.inc
