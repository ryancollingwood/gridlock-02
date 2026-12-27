// ============================================================================
//  4r. STREETS AND DECKS THAT CAME WITH A MAP
//      A street that came with the map becomes one that was drawn here: it
//      keeps its number, its name, its line, its junctions and its tracks, so
//      that cars, trams and people find the same network as before. Only the
//      ground is worked out from it from then on, like that of any other.
//
//      And the decks of bridges: one height and one cover for each cell, above
//      the land. Taking back is by the cell, and spares what somebody else has
//      changed since.
// ============================================================================
struct Decks {
  static constexpr float LEAST = 1, MOST = 12, FAR = 60, ROOM = 4.5f;  // radius of the brush; length of one pull; what has to stay free above a street
  struct Cell {
    int i, j;
    float y0, y1;
    uint8_t o0, o1;  // cover, 0: no deck
  };
  typedef std::vector<Cell> Change;
  struct Plan {
    Change cells;
    const char *no = nullptr;  // why nothing changes
  };

  static bool in(const CellMap::Decks &d, int i, int j) { return i >= d.bx && j >= d.bz && i < d.bx + d.bw && j < d.bz + d.bh; }
  static void get(const CellMap &m, int i, int j, float &y, uint8_t &over) {  // of the map without its drawn roads
    y = 0, over = 0;
    const bool own = !m.base.empty();
    if (own ? !in(m.deckBase, i, j) : !m.deckAt(i, j)) return;
    const size_t c = own ? (size_t)(j - m.deckBase.bz) * m.deckBase.bw + (i - m.deckBase.bx) : (size_t)(j - m.bz) * m.bw + (i - m.bx);
    over = (own ? m.deckBase.over : m.over)[c];
    if (over) y = (own ? m.deckBase.dy : m.dy)[c];
  }
  // from, to: where the brush went; y: how high the deck is to be; away: it goes. Cells where that cannot be stay as they are.
  static Plan plan(const CellMap &m, vec2 from, vec2 to, float R, float y, bool away) {
    Plan o;
    auto fine = [](vec2 p) { return fabsf(p.x) < 4000 && fabsf(p.y) < 4000; };
    if (!fine(from) || !fine(to) || !(R >= LEAST && R <= MOST) || !(len(to - from) <= FAR) || !(y >= CellMap::LOW + 1 && y <= 200)) return o.no = "that is no deck", o;
    const Shaping k(const_cast<CellMap &>(m));
    y = Shaping::grain(y);
    CellRect r;
    for (vec2 p : {from, to}) r.add(m.cx(p.x - R), m.cz(p.y - R)), r.add(m.cx(p.x + R), m.cz(p.y + R));
    r = r.on(m);
    if (r.none()) return o.no = "that is outside the map", o;
    std::vector<const MapRoad *> road;
    for (const MapRoad &q : m.road)
      if (const CellRect b = k.box(q, q.hw + 7); b.i0 <= r.i1 && b.i1 >= r.i0 && b.j0 <= r.j1 && b.j1 >= r.j0) road.push_back(&q);
    std::vector<const MapHouse *> house;
    for (const MapHouse &h : m.house)
      if (!away && y > h.y - 4 && y - CellMap::DECK < h.y + h.h) {
        CellRect b;
        for (const MapCorner &c : h.corner) b.add(m.cx(c.x), m.cz(c.z));
        if (b.i0 <= r.i1 && b.i1 >= r.i0 && b.j0 <= r.j1 && b.j1 >= r.j0) house.push_back(&h);
      }
    // Does a street or a path run over a deck of that height there?
    auto carries = [&](vec2 p, float h) {
      for (const MapRoad *q : road)
        for (size_t n = 1; n < q->p.size(); n++) {
          const vec3 a = q->p[n - 1], e = q->p[n] - a;
          const float L2 = e.x * e.x + e.z * e.z, t = L2 > 0 ? sat(((p.x - a.x) * e.x + (p.y - a.z) * e.z) / L2) : 0;
          if (len(vec2{a.x + e.x * t - p.x, a.z + e.z * t - p.y}) < q->hw + Shaping::walkOf(*q) && fabsf(a.y + e.y * t - h) < 1.5f) return true;
        }
      for (const Trail &t : m.place.trail)
        for (size_t n = 1; n < t.p.size(); n++)
          if (Shaping::apart(p, t.p[n - 1], t.p[n]) < 1.5f && fabsf(t.h - h) < 3) return true;
      return false;
    };
    const bool tiers = k.tiered();
    const char *no = away ? "there is no deck" : "it is like that already";
    for (int j = r.j0; j <= r.j1; j++)
      for (int i = r.i0; i <= r.i1; i++) {
        const vec2 p{k.mid(i), k.mid(j, true)};
        const size_t c = (size_t)j * m.GX + i;
        if (Shaping::apart(p, from, to) > R) continue;
        Cell q{i, j, 0, away ? 0 : y, 0, 0};
        get(m, i, j, q.y0, q.o0);
        if (away ? !q.o0 : q.o0 && q.y0 == y) continue;
        auto spare = [&](const char *why) { no = why; };
        if (m.outsideAt(i, j)) {
          spare("that is outside the map");
          continue;
        }
        if ((q.o0 && carries(p, q.y0)) || (!away && carries(p, y))) {
          spare("a street or a path runs there");
          continue;
        }
        if (!away && tiers && m.deckAt(i, j) && carries(p, m.deckY(i, j))) {  // there is room for one deck only
          spare("a road passes over there: two bridges would lie over each other");
          continue;
        }
        if (k.needed(p.x, p.y)) {
          spare("a place that every map needs is there");
          continue;
        }
        if (!away) {
          const int land = m.flag[c] & 15;
          const float up = land == MC_WET ? m.water(p.x, p.y) : m.y[c];
          if (y < up) {
            spare("it would lie below the ground");
            continue;
          }
          if ((land == MC_ROAD || land == MC_TRACK || land == MC_WALK) && y - CellMap::DECK < up + ROOM) {
            spare("it would lie too low over a street");
            continue;
          }
          bool full = false;
          for (const CellMap::Columns *v : {&m.stand, &m.thin})
            for (uint32_t n = v->first[c]; n < v->first[c + 1]; n++)
              full |= m.Y0 + v->run[n].b * .5f > y + .01f && m.Y0 + v->run[n].a * .5f < y + 2;  // a pillar below it may stay
          if (full) {
            spare("blocks are in the way");
            continue;
          }
          if (std::any_of(house.begin(), house.end(), [&](const MapHouse *h) { return Shaping::inside(*h, p); })) {
            spare("a house is in the way");
            continue;
          }
          q.o1 = q.o0 ? q.o0 : cover(m, i, j);
        }
        o.cells.push_back(q);
      }
    if (o.cells.empty()) o.no = no;
    return o;
  }
  static uint8_t cover(const CellMap &m, int i, int j) {  // that of the deck beside it, or paving
    for (int d = 1; d < 3; d++)
      for (int b = j - d; b <= j + d; b++)
        for (int a = i - d; a <= i + d; a++) {
          float y;
          uint8_t o;
          get(m, a, b, y, o);
          if (o && o != MC_ROAD && o != MC_TRACK) return o;
        }
    return MC_PLAZA;
  }
  static void set(Shaping &k, const Change &c, bool back) {
    CellMap::Decks &d = k.m.deckBase;
    CellRect all, r;
    if (d.bw) all.add(d.bx, d.bz), all.add(d.bx + d.bw - 1, d.bz + d.bh - 1);
    for (const Cell &q : c) r.add(q.i, q.j);
    CellRect to = r.wider(3).on(k.m);
    to.add(all);
    if (to.i0 != all.i0 || to.j0 != all.j0 || to.i1 != all.i1 || to.j1 != all.j1) {
      CellMap::Decks o;
      o.bx = to.i0, o.bz = to.j0, o.bw = to.i1 - to.i0 + 1, o.bh = to.j1 - to.j0 + 1;
      o.dy.assign((size_t)o.bw * o.bh, 0.f), o.over.assign((size_t)o.bw * o.bh, 0);
      for (int j = 0; j < d.bh; j++)
        for (int i = 0; i < d.bw; i++) {
          const size_t a = (size_t)j * d.bw + i, b = (size_t)(d.bz + j - o.bz) * o.bw + (d.bx + i - o.bx);
          o.dy[b] = d.dy[a], o.over[b] = d.over[a];
        }
      d = std::move(o);
    }
    for (const Cell &q : c) {
      const size_t n = (size_t)(q.j - d.bz) * d.bw + (q.i - d.bx);
      d.dy[n] = back ? q.y0 : q.y1, d.over[n] = back ? q.o0 : q.o1;
    }
    CellMap::rimDeck(d.dy, d.over, d.bw, d.bh);  // as it is when it is read from a file
    k.derive(r);
  }
  static bool run(Shaping &k, vec2 from, vec2 to, float R, float y, bool away, Change &done) {
    k.own();
    Plan p = plan(k.m, from, to, R, y, away);
    if (p.no) return k.no(p.no);
    set(k, p.cells, false);
    return done = std::move(p.cells), true;
  }
  static bool back(Shaping &k, const Change &c, bool again) {
    Change now;
    for (const Cell &q : c) {
      float y;
      uint8_t o;
      get(k.m, q.i, q.j, y, o);
      if (o == (again ? q.o0 : q.o1) && y == (again ? q.y0 : q.y1)) now.push_back(q);
    }
    if (now.empty()) return k.no("somebody has changed it since");
    set(k, now, !again);
    return true;
  }
  static Change merge(const Change &a, const Change &b) {  // b came right after a, by the same hand
    Change o = a;
    std::unordered_map<int64_t, size_t> at;
    auto key = [](const Cell &q) { return (int64_t)q.j << 32 | (uint32_t)q.i; };
    for (size_t n = 0; n < o.size(); n++) at[key(o[n])] = n;
    for (const Cell &q : b)
      if (const auto n = at.find(key(q)); n != at.end()) o[n->second].y1 = q.y1, o[n->second].o1 = q.o1;
      else o.push_back(q);
    return o;
  }
};

struct Adopt {
  // Of the streets of the map, which one is at p?
  static int at(const CellMap &m, vec3 q) {
    const vec2 p{q.x, q.z};
    const Shaping::On o = Shaping(const_cast<CellMap &>(m)).nearest(p, 14, &q.y);
    if (o.road < 0 || m.road[(size_t)o.road].made || o.d > m.road[(size_t)o.road].hw + 2) return -1;
    return m.road[(size_t)o.road].id;
  }
  static bool street(Shaping &k, int id) {
    CellMap &m = k.m;
    const int i = CellMap::find(m.road, id);
    if (i < 0) return k.no("it is gone");
    if (m.road[(size_t)i].made) return k.no("it is one of yours already");
    k.own();
    k.dig(m.road[(size_t)i], true);
    MapRoad &r = m.road[(size_t)i];
    r.made = true;
    k.derive(k.box(r, Shaping::REACH + r.hw));
    return true;
  }
};
