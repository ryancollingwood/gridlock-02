// ---- the buildings that a level can change ------------------------------------
// One building at a time, by its name: in New York its block and its place in the plan of that block, in Melbourne its number in the model and which part of it
// this is. The plan is always made first as if there were no level, so changing one building changes no other. What an edit asks for is looked at by itself,
// never beside other edits: it comes to the same whatever order they are made in, on every computer and in every thread.
struct Houses {
  using Lot = CityPlan::Lot;
  static const int EACH = 64, PARTS = 8;  // more than there are lots in any block, and parts of any building
  struct House {
    int name = -1, no = -1;  // no: which lot of the block, or which house of the map
    int salt = 0;            // the number that its ground floor is drawn from
    vec3 at;                 // middle of its lot, on the footway
    float R = 0;             // no corner is further away
    bool bears = false;      // something else of the model of Melbourne stands in it: a landmark, a tower with its podium
    Lot lot;
  };
  struct Change {
    House was;
    Lot lot;     // what it has become
    bool moved;  // its walls, or it is gone
  };
  // Whether something needs the building as it is: said by the rules (18_missions/06d_needed_houses.inc), which know what stands where. Two outlines: as it is
  // and as it would be.
  inline static const char *(*needed)(const Poly &, const Poly &) = nullptr;

  static House make(const Lot &l, int name, int no, int salt, float y) {
    House h;
    h.name = name, h.no = no, h.salt = salt, h.lot = l;
    vec2 c{0, 0};
    for (vec2 q : l.p) c = c + q * (1.f / l.p.size());
    for (vec2 q : l.p) h.R = std::max(h.R, len(q - c));
    h.at = Level::neat(vec3{c.x, y, c.y});
    return h;
  }
  static bool deep(const Poly &a, const Poly &b) {
    for (int k = 0; k < 2; k++)
      for (size_t i = 0; i < (k ? b : a).size(); i++) {
        const vec2 d = along(k ? b : a, i);
        if (gap(k ? b : a, k ? a : b, {-d.y, d.x}) > -2.5f) return false;
      }
    return true;
  }
  static bool melBears(const House &h) {
    const CellMap &l = cellMap();
    for (int j = l.cz(h.at.z - h.R); j <= l.cz(h.at.z + h.R); j++)
      for (int i = l.cx(h.at.x - h.R); i <= l.cx(h.at.x + h.R); i++) {
        if (!l.on(i, j) || !within(h.lot.p, {l.X0 + i + .5f, l.Z0 + j + .5f}, -.1f)) continue;
        const int k = j * l.GX + i;
        if (l.stand.first[k + 1] > l.stand.first[k] || l.thin.first[k + 1] > l.thin.first[k]) return true;
      }
    return false;
  }
  // Those of a block as the city was made; in Melbourne all of them. Stays valid until the same thread asks for another block.
  static const std::vector<House> &in(int block) {
    if (melbourne()) {
      static const std::vector<House> all = [] {
        std::vector<House> o;
        std::unordered_map<int, int> parts;
        int i = 0;
        for (const MapHouse &h : cellMap().house) {
          o.push_back(make(CityPlan::melLot(h), h.b * PARTS + parts[h.b]++, i++, h.b, h.y));
          o.back().bears = melBears(o.back());
        }
        std::vector<std::pair<Lot *, int>> q;
        for (House &h : o) q.push_back({&h.lot, h.salt});
        CityPlan::deal(q);  // the shops, along whole streets
        for (House &h : o)
          for (const House &q : o)  // some towers of the model stand in their own podium
            h.bears |= h.name != q.name && len(h.at - q.at) < h.R + q.R && deep(h.lot.p, q.lot.p);
        return o;
      }();
      return all;
    }
    static thread_local std::vector<House> o;
    static thread_local int had = -1;
    if (had == block) return o;
    had = block;
    o.clear();
    if (block >= 0 && block < (int)gMap.block.size() && gMap.block[block].special == BK_CITY) {
      const std::vector<Lot> l = CityPlan::plan(gMap.block[block]);
      for (int i = 0; i < (int)l.size() && i < EACH; i++) o.push_back(make(l[i], block * EACH + i, i, gMap.block[block].id, CURB));
    }
    return o;
  }
  static int blockOf(const Edit &e) { return e.what / EACH; }
  // The building that an edit means, or nullptr: there is none of that name, or it stands elsewhere, in another version of the city.
  static const House *find(const Edit &e) {
    for (const House &h : in(blockOf(e)))
      if (h.name == e.what) return len(h.at - e.p) < .05f ? &h : nullptr;
    return nullptr;
  }

  // ---- outlines ----
  // The wall that a building shows to the street: the longest one on an avenue, else on a street, else anywhere.
  static int front(const Lot &l) {
    int best = 0;
    float most = -1;
    for (size_t i = 0; i < l.p.size(); i++) {
      const int f = l.face[i];
      const float w = len(l.p[(i + 1) % l.p.size()] - l.p[i]) + (f == CityPlan::FC_AVENUE ? 2000 : f == CityPlan::FC_STREET ? 1000 : 0);
      if (w > most) most = w, best = (int)i;
    }
    return best;
  }
  static vec2 along(const Poly &p, size_t i) { return norm(p[(i + 1) % p.size()] - p[i]); }
  // Which of the four walls of an edit one is that looks to n, for a building whose front runs along d.
  static int wall(vec2 d, vec2 n) {
    const float f = dot(n, {-d.y, d.x}), s = dot(n, d);
    return fabsf(f) >= fabsf(s) ? f > 0 ? 0 : 1 : s > 0 ? 3 : 2;
  }
  // Every wall moved inwards by in[wall], with as many corners as before. Nothing if they pass each other.
  static Poly moved(const Poly &p, vec2 front, const float *in) {
    const size_t n = p.size();
    Poly o;
    for (size_t i = 0; i < n; i++) {
      const vec2 d = along(p, (i + n - 1) % n), e = along(p, i), dn{-d.y, d.x}, en{-e.y, e.x};
      const vec2 a = p[i] - dn * in[wall(front, dn)], b = p[i] - en * in[wall(front, en)];
      const float c = d.x * e.y - d.y * e.x;
      o.push_back(fabsf(c) < .02f ? b : a + d * (((b.x - a.x) * e.y - (b.y - a.y) * e.x) / c));
    }
    for (size_t i = 0; i < n; i++)
      if (dot(o[(i + 1) % n] - o[i], along(p, i)) < .2f) return {};
    return o;
  }
  static bool within(const Poly &p, vec2 q, float slack) {
    for (size_t i = 0; i < p.size(); i++) {
      const vec2 d = along(p, i);
      if (dot(q - p[i], {-d.y, d.x}) > slack) return false;
    }
    return p.size() > 2;
  }
  // How far b lies beyond a in direction n.
  static float gap(const Poly &a, const Poly &b, vec2 n) {
    float lo = 1e9f, hi = -1e9f;
    for (vec2 q : b) lo = std::min(lo, dot(q, n));
    for (vec2 q : a) hi = std::max(hi, dot(q, n));
    return lo - hi;
  }
  // Two buildings share the ground between them half and half, whether anybody builds on it or not. So both may grow without asking for the other.
  static bool apart(const House &h, const Poly &now, const House &q) {
    if (len(vec2{h.at.x - q.at.x, h.at.z - q.at.z}) > h.R + q.R + 200) return true;
    const bool first = h.name < q.name;
    const Poly &a = first ? h.lot.p : q.lot.p, &b = first ? q.lot.p : h.lot.p;
    vec2 n{1, 0};
    float best = -1e9f;
    for (int k = 0; k < 2; k++)
      for (size_t i = 0; i < (k ? b : a).size(); i++) {
        const vec2 d = along(k ? b : a, i), w = vec2{-d.y, d.x} * (k ? -1.f : 1.f);
        if (const float g = gap(a, b, w); g > best + .01f) best = g, n = w;
      }
    return gap(now, q.lot.p, first ? n : n * -1.f) > std::min(best, best * .5f) - .01f;
  }
  // The land of Melbourne where a building may grow: no street, footway or water, nothing that stands there, and about as high as its floor.
  static bool melRoom(const House &h, const Poly &now) {
    const CellMap &l = cellMap();
    vec2 lo{1e9f, 1e9f}, hi{-1e9f, -1e9f};
    for (vec2 q : now) lo = {std::min(lo.x, q.x), std::min(lo.y, q.y)}, hi = {std::max(hi.x, q.x), std::max(hi.y, q.y)};
    for (float z = lo.y; z < hi.y + .5f; z += .5f)
      for (float x = lo.x; x < hi.x + .5f; x += .5f) {
        const vec2 q{std::min(x, hi.x), std::min(z, hi.y)};
        if (!within(now, q, .02f) || within(h.lot.p, q, .3f)) continue;
        const int i = l.cx(q.x), j = l.cz(q.y), c = l.coverAt(i, j);
        if (!l.on(i, j) || l.outsideAt(i, j) || l.deckAt(i, j) || (c != MC_NONE && c != MC_STONE && c != MC_GRASS && c != MC_DIRT)) return false;
        const int k = j * l.GX + i;
        if (l.stand.first[k + 1] > l.stand.first[k] || fabsf(l.land(q.x, q.y) - h.at.y) > 2.5f) return false;
      }
    for (const auto &t : l.tree)
      if (within(now, {t.x, t.z}, t.r * .5f + .5f) && !within(h.lot.p, {t.x, t.z}, 0)) return false;
    for (const auto &b : l.box)
      if (within(now, {b.x, b.z}, sqrtf(b.hx * b.hx + b.hz * b.hz))) return false;
    return true;
  }
  static const char *room(const House &h, const Poly &now) {
    static const char *const full = "there is no room for it that way";
    if (melbourne()) {
      if (!melRoom(h, now)) return full;
    } else {
      bool in = false;
      for (const Poly &pad : gMap.block[h.name / EACH].pad) {
        const Poly line = CityPlan::wound(CityPlan::tidy(insetPoly(pad, CityPlan::walkDepth)));
        in |= within(line, {h.at.x, h.at.z}, 0) && std::all_of(now.begin(), now.end(), [&](vec2 q) { return within(line, q, .02f); });
      }
      if (!in) return full;
    }
    for (const House &q : Houses::in(h.name / EACH))
      if (q.name != h.name && !apart(h, now, q)) return full;
    return nullptr;
  }

  // ---- what an edit makes of a building ----
  static void stack(Lot &l, int floors) {  // its top is put on or taken off; the steps below stay where they are
    l.floors = floors;
    l.H = l.G + floors * l.F + (!floors && l.use == CityPlan::US_RETAIL ? .6f : l.mat == M_CURTAIN ? .3f : .15f);
    while (l.tier.size() > 1 && l.tier.back().y0 > l.H - l.F * 1.5f) l.tier.pop_back();
    l.tier.back().y1 = l.H;
  }
  // Says why it cannot be done, or nullptr.
  static const char *remake(const House &h, const Edit &e, Lot &to) {
    using P = CityPlan;
    Lot o = h.lot;
    const int use = e.use < 0 ? o.use : e.use;
    const HouseUse &u = HOUSE_USE[use];
    const bool other = use != o.use, shifted = std::any_of(e.in, e.in + 4, [](float v) { return v != 0; });
    if (h.bears) return "another building stands in it";
    if (other && !(u.cities >> (int)melbourne() & 1)) return "nobody builds that in this city";
    if (other && melbourne() && (use == P::US_POSTWAR || use == P::US_HOTEL) && !o.main) return "the street is too narrow for that";
    const vec2 d = along(o.p, (size_t)front(o));
    if (shifted && !u.most) return "open ground keeps its size";
    if (shifted) {
      o.p = moved(o.p, d, e.in);
      if (o.p.empty()) return "it is too small";
      const float a = gap(o.p, o.p, d) * -1, b = gap(o.p, o.p, {-d.y, d.x}) * -1;
      if (a < 4 || b < 4 || fabsf(polyArea(o.p)) < 24) return "it is too small";
      for (size_t i = 0; i < o.p.size(); i++) {
        const vec2 q = along(o.p, i);
        if (e.in[wall(d, {-q.y, q.x})] != 0 && (o.face[i] == P::FC_PARTY || o.face[i] == P::FC_INNER)) o.face[i] = P::FC_REAR;  // now it looks out on something
      }
      if (std::any_of(e.in, e.in + 4, [](float v) { return v < 0; }))
        if (const char *no = room(h, o.p)) return no;
    }
    if (needed)
      if (const char *no = needed(h.lot.p, o.p)) return no;
    if ((other || shifted) && !u.small && fabsf(polyArea(o.p)) < 90) return "it is too small for that";
    if (use == P::US_EMPTY) {
      o.use = use, o.floors = 0, o.G = o.H = 0;
      o.tier.clear();
    } else if (other) {
      Lot n;
      n.p = o.p, n.face = o.face;
      Rng r(h.name * 71 + use * 13 + 5);
      o = P::dress(n, use, r);
      if (melbourne() && o.tier.size() && fabsf(polyArea(o.tier[0].p)) < fabsf(polyArea(o.p)) * .98f) {  // no plaza: the land there is seldom level
        P::Tier t;
        t.p = o.p, t.face = o.face, t.y0 = 0, t.y1 = o.H;
        o.tier = {t};
      }
    } else if (shifted) {
      const Poly was = h.lot.p;
      std::vector<P::Tier> t;
      for (P::Tier q : o.tier) {
        const bool whole = q.p.size() == was.size() && fabsf(polyArea(q.p)) > fabsf(polyArea(was)) * .999f;
        q.p = whole ? o.p : moved(q.p, d, e.in);
        if (q.p.empty() || (!t.empty() && fabsf(polyArea(q.p)) < 80)) break;  // the steps above it have no room any more
        for (size_t i = 0; i < q.p.size(); i++) {
          const vec2 w = along(q.p, i);
          if (e.in[wall(d, {-w.y, w.x})] != 0 && (q.face[i] == P::FC_PARTY || q.face[i] == P::FC_INNER)) q.face[i] = P::FC_REAR;
        }
        t.push_back(q);
      }
      if (!o.tier.empty() && t.empty()) return "it is too small";
      o.tier = t;
      if (!t.empty()) o.H = t.back().y1;
    }
    if (e.floors >= 0 && !o.tier.empty()) {
      if (e.floors > std::max(u.most, h.lot.use == use ? h.lot.floors : 0)) return "that is too high for this kind of building";
      if (e.floors < u.least) return "that is too low for this kind of building";
      stack(o, e.floors);
    }
    if (e.wall >= 0) o.wall = (unsigned)e.wall;
    if (other || shifted) P::dealAlone(o, h.salt);  // its front is cut up in another way now. The shops next door stay what they are
    to = o;
    return nullptr;
  }
  static const char *no(const Edit &e) {
    Lot l;
    const House *h = find(e);
    return h ? remake(*h, e, l) : "it is another building in this version of the city";
  }
  // What the edits of a list make of a block, or of all Melbourne. One that cannot be done changes nothing.
  static std::vector<Change> changes(const std::vector<Edit> &list, int block) {
    std::vector<Change> o;
    for (const Edit &e : list) {
      if (e.kind != ED_HOUSE || (!melbourne() && blockOf(e) != block)) continue;
      const House *h = find(e);
      Change c;
      if (!h || remake(*h, e, c.lot)) continue;
      c.was = *h;
      c.moved = c.lot.use == CityPlan::US_EMPTY || std::any_of(e.in, e.in + 4, [](float v) { return v != 0; });
      o.push_back(c);
    }
    return o;
  }
  // The building at a place in a block, with what has been changed there, or nullptr. An empty lot is found as well.
  static const House *at(vec3 p, int block, const std::vector<Change> &ch) {
    const std::vector<House> &all = in(block);
    for (const Change &c : ch)
      if (within(c.lot.p, {p.x, p.z}, 0))
        for (const House &h : all)
          if (h.name == c.was.name) return &h;
    for (const House &h : all)
      if (within(h.lot.p, {p.x, p.z}, .02f)) return &h;
    return nullptr;
  }
  static Edit asIs(const House &h) {
    Edit e;
    e.kind = ED_HOUSE;
    e.what = h.name;
    e.p = h.at;
    return e;
  }
};
