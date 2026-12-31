  // ---- the layout of every sidewalk: driveways, stops, posts, trees, parking ----
  enum { IT_SUBWAY = PR_COUNT, IT_VENT, IT_STEAM };
  struct Street {
    std::vector<Item> item;
    std::vector<Spot> spot;
    std::vector<std::vector<Cut>> cut;
  };                                                                                      // cut: one list per side, pads in order
  static float yawTo(vec2 f) { return atan2f(f.y, f.x); }                                 // yaw whose +x looks along f
  static float faceTo(vec2 f) { return atan2f(f.x, -f.y); }                               // yaw whose -z looks along f: benches and shelters
  static bool ramp57(const Side &s, float x) { return s.st == 57 && x < avX(A10) + 12; }  // the bridge approach runs over this stretch
  static Street furnish(const Block &b, const std::vector<Lot> &lots) {
    Street o;
    Rng r(b.id * 53 + 29);
    const bool city = b.special == BK_CITY || b.special == BK_SKATE;
    int ds = districtAt({(b.x0 + b.x1) * .5f, 0, (b.z0 + b.z1) * .5f});
    bool green = ds == DS_HELLS || ds == DS_TURTLE || ds == DS_UPPER || ds == DS_EAST;
    int steam = 0;
    for (auto &pad : b.pad) {
      auto ss = sides(pad);
      for (auto &s : ss) {
        const bool own = city && !(b.special == BK_SKATE && s.st == 47);
        std::vector<Cut> cut;
        std::vector<vec2> busy, kerb, roof;
        const float L = s.L;
        auto at = [&](float d, float in) {
          vec2 p = s.a + s.d * d - s.n * in;
          return vec3{p.x, CURB, p.y};
        };
        auto open = [&](const std::vector<vec2> &v, float a, float e) {
          for (vec2 q : v)
            if (a < q.y && e > q.x) return false;
          return true;
        };
        auto tall = [](int k) { return (k >= PR_TREE_A && k <= PR_TREE_C) || k == PR_SHELTER || k == PR_NEWSSTAND || k == PR_CART || k == PR_HOTDOG; };
        auto put = [&](int k, float d, float in, float yaw, float half) {
          if (d - half < 2.2f || d + half > L - 2.2f || !open(busy, d - half, d + half) || (tall(k) && !open(roof, d - half - .8f, d + half + .8f)))
            return false;
          o.item.push_back({k, at(d, in), yaw});
          busy.push_back({d - half, d + half});
          return true;
        };
        if (L > 9)
          for (float d : {2.9f, L - 2.9f}) cut.push_back({d - .8f, d + .8f});
        bool shut = ramp57(s, (s.a.x + s.b.x) * .5f) || (b.i == A10 && b.special == BK_SKATE && s.st == 47);
        busy.push_back({0, 4.2f});
        busy.push_back({L - 4.2f, L});
        kerb.push_back({0, 6.5f});
        kerb.push_back({L - 6.5f, L});
        const bool ave = s.av >= 0 || s.bway;
        float ny = yawTo(s.n), in = yawTo(s.n * -1.f);
        if (own)
          for (auto &l : lots)
            for (size_t e = 0; e < l.p.size(); e++)
              if (l.face[e] >= FC_STREET) {  // what the buildings need at the kerb
                vec2 a = l.p[e], c = l.p[(e + 1) % l.p.size()];
                if (dot(norm(c - a), s.d) < .999f || fabsf(dot(a - s.a, s.n) + s.walk) > .2f) continue;
                float s0 = dot(a - s.a, s.d);
                auto need = [&](float m, float half) {
                  if (m - half > 5 && m + half < L - 5 && !shut) {
                    cut.push_back({m - half, m + half});
                    busy.push_back({m - half - .5f, m + half + .5f});
                    kerb.push_back({m - half - 1, m + half + 1});
                  }
                };
                if (l.use == US_PARKING) {
                  need(s0 + len(c - a) * .5f, 3);
                  continue;
                }
                if (l.use == US_POCKET) continue;
                auto shed = [&] {
                  float w = len(c - a);
                  int n = (int)(w / 3);
                  roof.push_back({s0, s0 + w});
                  for (int k = 0; k < n; k++) o.item.push_back({PR_SHED, at(s0 + (w - n * 3) * .5f + 1.5f + k * 3, s.walk), ny});
                };
                if (l.use == US_SITE) {
                  shed();
                  continue;
                }
                if (l.tier.empty() || fabsf(polyArea(l.tier[0].p)) < fabsf(polyArea(l.p)) * .98f) continue;
                for (auto &m : modules(l, e, b.id)) {
                  float c0 = s0 + m.x + m.w * .5f;
                  if (drives(m.kind))
                    need(m.kind == MD_GATE ? s0 + m.x + (m.w - std::min(m.w - 1.4f, 4.2f)) * .4f + std::min(m.w - 1.4f, 4.2f) * .5f : c0,
                         m.kind == MD_GARAGE ? 3.2f : 2.3f);
                  if (m.kind == MD_APT) busy.push_back({c0 - 2.2f, c0 + 2.2f});
                  if (m.kind == MD_HOTEL || m.kind == MD_THEATRE) {
                    busy.push_back({c0 - 4, c0 + 4});
                    if (!shut && c0 > 12 && c0 < L - 12) {
                      vec2 p = s.a + s.d * c0 + s.n * 1.15f;
                      o.spot.push_back({{p.x, 0, p.y}, 0, 1});
                      kerb.push_back({c0 - 6, c0 + 6});
                      busy.push_back({c0 - 5, c0 + 5});
                    }
                  }
                  if (m.kind == MD_DOCK && c0 > 12 && c0 < L - 12 && !shut) {
                    vec2 p = s.a + s.d * c0 + s.n * 1.3f;
                    o.spot.push_back({{p.x, 0, p.y}, 0, 2});
                    kerb.push_back({c0 - 5, c0 + 5});
                    busy.push_back({c0 - 4.5f, c0 + 4.5f});
                  }
                }
                if (l.floors > 4 && len(c - a) > 11 && l.seed % 11 == 0 && l.use != US_THEATRE && l.use != US_HOTEL && l.use != US_SLAB) {
                  auto ms = modules(l, e, b.id);
                  if (std::none_of(ms.begin(), ms.end(), [&](auto &m) { return drives(m.kind); })) shed();
                }  // a sidewalk shed, but never with its posts in a driveway
              }
        if (s.st == 57 && shut) {
          o.cut.push_back(cut);
          continue;
        }
        bool right = s.av >= 0 && avDir(s.av) != 0 ? (avDir(s.av) > 0) == (s.n.x < 0) : true;
        float first = s.av >= 0 && avDir(s.av) > 0 ? 1 : 0;  // on the right of one-way traffic; buses stop just past the corner
        if (own && L > 40) {
          for (int e = 0; e < 2 && s.av >= 0; e++) {
            int n = (e == 0) == (s.d.y > 0) ? b.n + 1 : b.n;
            if (stationAt(s.av, n) && (s.n.x < 0) == (n & 1)) {
              float d = e ? L - 9.4f : 9.4f;
              o.item.push_back({IT_SUBWAY, at(d, .55f), yawTo(s.d) + (e ? 0 : PI)});
              busy.push_back({d - 3.4f, d + 3.4f});
              for (int k = 0; k < 3; k++) {
                float v = e ? L - 18.f - k * 3.4f : 18.f + k * 3.4f;
                o.item.push_back({IT_VENT, at(v, 1.7f), yawTo(s.d)});
              }
            }
          }
          if (s.av >= 0 && s.av != A12 && s.av != A11 && s.av != APARK && right && (b.n % 2 == 0 || s.av == A5)) {
            float d = first > 0 ? L - 13.5f : 13.5f;
            if (s.av >= 0 && put(PR_SHELTER, d, 1.35f, faceTo(s.n), 3)) kerb.push_back({d - 11, d + 11});
          }
          float h = L * (r.chance(.5f) ? .36f : .63f);
          for (int k = 0; k < 6; k++)
            if (put(PR_HYDRANT, h, .55f, ny, .7f)) {
              kerb.push_back({h - 3.6f, h + 3.6f});
              break;
            } else
              h += 1.7f;
          for (float d = 15; d < L - 9; d += ave ? 26 : 31)
            for (int k = 0; k < 5; k++)
              if (put(PR_LAMP, d + k * 1.3f, .5f, ny, .5f)) break;
          for (int k = 0; k < 2; k++)
            if (r.chance(ave ? .8f : .45f)) put(PR_TRASH, k ? L - 5.2f : 5.2f, .7f, 0, .5f);
          if (ave) {
            float d = r.chance(.5f) ? 6.6f : L - 9.2f;
            int n = 3 + r.i(3);
            if (open(busy, d - .4f, d + n * .56f))
              for (int k = 0; k < n; k++) put(newsKind(r.i(4)), d + k * .56f, .55f, in, .27f);
            if (r.chance(.4f)) put(PR_MAILBOX, L * .5f - 8 + r.r(-4, 4), .6f, in, .5f);
            if (r.chance(.7f)) {
              float p = L * r.r(.3f, .7f);
              if (put(PR_PHONE, p, .7f, in, .45f) && r.chance(.5f)) put(PR_PHONE, p + .95f, .7f, in, .45f);
            }
          }
          bool mid = ds == DS_MIDTOWN || ds == DS_THEATER || ds == DS_EAST || ds == DS_GARMENT;
          if (mid && s.av >= A8 && s.av <= ALEX) {
            if (r.chance(.30f)) put(PR_NEWSSTAND, r.chance(.5f) ? 12.f : L - 12.f, 1.15f, in, 2.2f);
            for (int k = 0; k < 2; k++)
              if (r.chance(.32f)) put(r.chance(.5f) ? PR_HOTDOG : PR_CART, k ? L - 7.6f : 7.6f, 1.0f, faceTo(s.n), 1.3f);
          }
          if ((s.av == A9 || s.av == A2 || ds == DS_TURTLE) && r.chance(.3f)) put(PR_BIKERACK, L * r.r(.25f, .75f), .9f, ny + PI / 2, 1.4f);
          if (mid && ave && r.chance(.35f))
            for (int k = 0; k < 4; k++) put(PR_PLANTER, L * .5f + (k - 1.5f) * 2.6f, .75f, r.r(0, 6), .6f);
          float td = green ? 9.5f : ds == DS_MIDTOWN ? 13.f : 17.f;
          if (s.av == A7 || s.av == A8 || s.bway || (ds == DS_GARMENT && !ave)) td = 26;
          for (float d = r.r(6, 10); d < L - 6; d += td * r.r(.85f, 1.2f))
            if (r.chance(.88f)) {
              const int kind = PR_TREE_A + r.i(3);
              const float yaw = r.r(0, 6);
              put(kind, d, 1.0f, yaw, .85f);
            }
          if (!ave && !shut)
            for (int k = 0; k < 4; k++)
              if (r.chance(green ? .55f : .4f)) {
                const float at = r.r(8, L - 8), yaw = yawTo(s.d) + (r.chance(.5f) ? PI : 0);
                put(PR_GARBAGE, at, .75f, yaw, 1.0f);
              }
          for (float d = r.r(9, 14); d < L - 8; d += ave ? 38 : 24) put(PR_SIGNPOST, d, .45f, yawTo(s.d), .25f);
          if (own && s.st != 57)
            for (auto &l : lots)
              if (l.tier.size() && l.seed % 4 == 1 && (l.use == US_TENEMENT || l.use == US_RETAIL))
                for (size_t e = 0; e < l.p.size(); e++) {
                  vec2 a = l.p[e], c = l.p[(e + 1) % l.p.size()];
                  if (dot(norm(c - a), s.d) < .999f || fabsf(dot(a - s.a, s.n) + s.walk) > .2f) continue;
                  auto ms = modules(l, e, b.id);
                  for (auto &q : ms)
                    if (q.kind == MD_SHOP || q.kind == MD_OLD) {
                      float d = dot(a - s.a, s.d) + q.x + q.w - .7f;
                      if (d > 5 && d < L - 5) o.item.push_back({PR_AFRAME, at(d, s.walk - .95f), yawTo(s.d) + r.r(-.2f, .2f)});
                      break;
                    }
                }
        }
        // parking: a car every 6.2 m where nothing forbids it
        float hw = s.av >= 0 ? avHW(s.av) : s.bway ? BWAY_HW : stHW(clampi(s.st, ST_LO, ST_HI));
        bool park = !shut && s.av != A12 && (ave || hw < 8) && L > 24 && (s.st < 0 || (s.st > ST_LO && s.st < ST_HI));
        vec2 way = s.d * -1.f;
        if (s.av >= 0 && avDir(s.av)) way = {0, (float)-avDir(s.av)};
        if (s.st >= 0 && stDir(s.st)) way = {(float)stDir(s.st), 0};
        if (s.bway) way = BWAY_D;
        float wy = yawTo(way);
        for (auto &q : o.spot)
          if (q.yaw == 0 && q.want) q.yaw = wy != 0 ? wy : 1e-5f;
        if (park && own && !ave && !steam && r.chance(.12f)) {
          float d = L * r.r(.3f, .7f);
          if (open(kerb, d - 1, d + 1)) {
            steam = 1;
            o.item.push_back({IT_STEAM, at(d, -1.1f), 0});
            kerb.push_back({d - .6f, d + .6f});
          }
        }
        if (park) {
          int n = 0;
          for (float d = 9.6f; d < L - 9.4f; d += 6.1f) {
            if (!open(kerb, d - 2.6f, d + 2.6f)) continue;
            vec2 p = s.a + s.d * d + s.n * 1.15f;
            o.spot.push_back({{p.x, 0, p.y}, wy, 0});
            if (own && ave && !(n++ & 1)) put(PR_METER, d + 2.9f, .4f, wy, .15f);
          }
        }

        o.cut.push_back(cut);
      }
    }
    for (auto &l : lots)
      if (l.use == US_PARKING)
        for (auto &q : stalls(l)) o.spot.push_back(q);
    return o;
  }
  static int newsKind(int k) { return k & 3 ? PR_NEWS2 + (k & 3) - 1 : PR_NEWSBOX; }
  // Legal parking spaces of a block, clear of hydrants, crossings, bus stops and driveways. Position is the middle of the car at road level.
  static void kerbSpots(const Block &b, std::vector<Spot> &out) {
    out = furnish(b, plan(b)).spot;
    out.erase(std::remove_if(out.begin(), out.end(), [](const Spot &q) { return inPark(q.p.x, q.p.z); }), out.end());
    if (b.special == BK_SKATE)
      for (auto &q : skateCars())
        if ((q.p.z < 0) == (b.n == 47)) out.push_back(q);
    out.erase(std::remove_if(out.begin(), out.end(), [](const Spot &q) { return q.p.x > 246 && q.p.x < 266 && fabsf(q.p.z - 1027.5f) < 11; }), out.end());
  }  // nobody parks at the foot of the post office steps: somebody might come down them
  static std::vector<Spot> skateCars() {
    std::vector<Spot> o;
    for (float x : {-60.f, -50.f, -39.f, -32.5f, 27.f, 35.f, 56.f}) o.push_back({{x, 0, -4.85f}, PI, x == -50 || x == 35 ? 2 : 0});
    for (float x : {-64.f, -54.f, 49.f, 57.f, 64.f}) o.push_back({{x, 0, 4.85f}, 0, x == -64 ? 2 : 0});
    return o;
  }  // both kerbs of the closed street
  static std::vector<Spot> stalls(const Lot &l) {  // two rows of cars nose to the side walls
    std::vector<Spot> o;
    int e = -1;
    for (size_t i = 0; i < l.p.size(); i++)
      if (l.face[i] >= FC_STREET && e < 0) e = (int)i;
    if (e < 0) return o;
    vec2 a = l.p[e], b = l.p[(e + 1) % l.p.size()], d = norm(b - a), n{-d.y, d.x};
    float w = len(b - a), D = 0;
    for (vec2 q : l.p) D = std::max(D, dot(a - q, n));
    for (int s = 0; s < (w < 14 ? 1 : 2); s++)
      for (float z = 6; z < D - 2; z += 2.75f) {
        vec2 q = a + d * (s ? w - 3 : 3) - n * z;
        if (!inside(l.p, q + d * 2.f) || !inside(l.p, q - d * 2.f)) continue;
        float yaw = atan2f(d.y, d.x) + (s ? 0 : PI);
        o.push_back({{q.x, CURB, q.y}, yaw, 3});
      }
    return o;
  }
};
