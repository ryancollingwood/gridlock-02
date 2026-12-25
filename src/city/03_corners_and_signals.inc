// ---- the plan of the city ----------------------------------------------------
// Which building stands on which lot, what stands along the kerbs, where the signals hang. All of it follows from the map and the block's number, so nothing
// has to be loaded to ask. Kit builds from the same plan, which is why the answers are right. Every function is static: ask CityPlan::plan(block).
struct CityPlan {
  static int clampi(int v, int a, int b) { return v < a ? a : v > b ? b : v; }

  // The outline of a pad with its corners named, wound so that walking along it keeps the block on the left hand and the road on the right (normal n points at
  // the road).
  struct Side {
    vec2 a, b, d, n;
    float L, walk;
    int av, st;
    bool bway;
  };  // av or st: which avenue or street it faces, -1 if none
  static Poly wound(Poly p) {
    if (polyArea(p) > 0) std::reverse(p.begin(), p.end());
    return p;
  }
  static Poly tidy(const Poly &p) {
    Poly r;
    for (vec2 q : p)
      if (r.empty() || len(q - r.back()) > .05f) r.push_back(q);
    while (r.size() > 1 && len(r[0] - r.back()) < .05f) r.pop_back();
    return r;
  }
  static std::vector<Side> sides(const Poly &pad) {
    std::vector<Side> o;
    Poly p = wound(tidy(pad));
    for (size_t i = 0; i < p.size(); i++) {
      Side s;
      s.a = p[i];
      s.b = p[(i + 1) % p.size()];
      s.L = len(s.b - s.a);
      s.d = norm(s.b - s.a);
      s.n = {-s.d.y, s.d.x};
      s.av = s.st = -1;
      s.bway = false;
      vec2 m = (s.a + s.b) * .5f + s.n * 12.f;
      if (fabsf(s.n.x) > .995f) {
        s.walk = WALK_AV;
        s.av = (int)clampf(roundf((m.x - AV_X0) / AV_P), 0, AV_N - 1);
      } else if (fabsf(s.n.y) > .995f) {
        s.walk = WALK_ST;
        s.st = (int)clampf(roundf(47 - m.y / ST_P), ST_LO, ST_HI);
      } else {
        s.walk = BWAY_WALK;
        s.bway = true;
      }
      o.push_back(s);
    }
    return o;
  }
  static float walkDepth(vec2 n) { return fabsf(n.x) > .995f ? WALK_AV : fabsf(n.y) > .995f ? WALK_ST : BWAY_WALK; }

  // ---- corner posts and signals ----
  // Every signalled junction gets a mast arm on the far right corner for its avenue and street traffic, and one on the opposite corner when either road is
  // two-way. Otherwise two short poles repeat the signal.
  struct SignalHead {
    vec3 p, n;
    int phase;
    bool walk;
    vec3 post;
  };  // p: middle of the housing (red .3 above it, green .3 below), n: the way it faces, phase: whose light it shows, walk: a WALK sign, for people going the
      // same way as that phase, post: foot of its pole
  struct Corner {
    int node;
    vec2 v, e0, e1;
    vec3 p;
    int sx, sz, kind;
    float yaw;
  };  // v: kerb corner, e0 e1: the ways along its two kerbs. kind: 0 plain, 1 mast arm, 2 mast arm mirrored, 3 short pole, 4 lamp with street names
  static std::vector<Corner> corners(const Block &b) {
    std::vector<Corner> o;
    for (auto &pad : b.pad) {
      auto s = sides(pad);
      for (size_t i = 0; i < s.size(); i++) {
        const Side &q = s[(i + s.size() - 1) % s.size()], &r = s[i];
        Corner c;
        c.v = r.a;
        c.e0 = q.d * -1.f;
        c.e1 = r.d;
        c.node = -1;
        float bd = 34;
        for (int k = 0; k < (int)gMap.node.size(); k++) {
          const Junction &j = gMap.node[k];
          if (j.p.x < SHORE_W) continue;
          float d = len(vec2{j.p.x, j.p.z} - c.v);
          if (d < bd) {
            bd = d;
            c.node = k;
          }
        }
        if (c.node < 0) continue;
        const Junction &j = gMap.node[c.node];
        c.sx = c.v.x > j.p.x ? 1 : -1;
        c.sz = c.v.y > j.p.z ? 1 : -1;
        float ang = dot(c.e0, c.e1), k = 1.35f * (ang > .3f ? 1.8f : 1);
        vec2 m = c.v + (c.e0 + c.e1) * k;
        c.p = {m.x, CURB, m.y};
        c.kind = 0;
        c.yaw = 0;
        bool dup = false;
        for (auto &a : o)
          if (a.node == c.node && a.sx == c.sx && a.sz == c.sz) {
            dup = true;
            if (bd < len(vec2{j.p.x, j.p.z} - a.v)) a = c;
          }
        if (!dup) o.push_back(c);
      }
    }
    for (auto &c : o) {
      const Junction &j = gMap.node[c.node];
      if (!j.signal) continue;
      int ax = 0, az = 0;
      bool two[2] = {false, false};
      for (int l : j.in) {
        vec3 d;
        gMap.at(l, gMap.lane[l].len, &d);
        if (gMap.lane[l].phase == 0) {
          int k = d.z > 0 ? 1 : -1;
          if (az && az != k) two[0] = true;
          if (!az) az = k;
        } else {
          int k = d.x > 0 ? 1 : -1;
          if (ax && ax != k) two[1] = true;
          if (!ax) ax = k;
        }
      }
      if (two[0]) az = -1;
      if (two[1]) ax = 1;
      if (!ax) ax = 1;
      if (!az) az = 1;
      bool far0 = c.sx == ax && c.sz == az, opp = c.sx == -ax && c.sz == -az;
      float arm = c.sx > 0 ? PI : 0;  // the arm reaches out over the avenue
      if (far0 || (opp && (two[0] || two[1]))) {
        c.yaw = arm;
        c.kind = (c.sx > 0) == (c.sz > 0) ? 1 : 2;
      } else if (opp)
        c.kind = 4;
      else if (!two[0] && !two[1]) {
        c.kind = 3;
        c.yaw = c.sx == ax ? (ax > 0 ? PI : 0) : (az > 0 ? -PI / 2 : PI / 2);
      } else
        c.kind = c.sx == ax ? 4 : 0;
    }
    return o;
  }
  // On a map made of cells: a pole on the left of every way in, and another across the junction. n: the way it faces.
  struct MelPole {
    vec3 p, n;
    int phase;
  };
  static std::vector<MelPole> melPoles(int node) {
    std::vector<MelPole> o;
    const Junction &j = gMap.node[node];
    const CellMap &g = cellMap();
    std::vector<int> seen;
    for (int id : j.in) {
      const Lane &q = gMap.lane[id];
      const Road &rd = gMap.road[q.road];
      vec3 d;
      gMap.at(id, q.len, &d);
      d = norm(flat(d));
      const vec3 left = keepLeft() ? vec3{d.z, 0, -d.x} : vec3{-d.z, 0, d.x};  // or on the right, where they drive on that side
      if (std::find(seen.begin(), seen.end(), q.road) != seen.end()) continue;
      seen.push_back(q.road);
      const float r = fabsf(d.x) > fabsf(d.z) ? j.rx : j.rz;
      for (float s : {-(r + 3.6f), r + 1.2f}) {
        vec3 p = j.p + d * s + left * (rd.hw + .55f);
        p.y = g.level(p.x, p.z, j.p.y);
        o.push_back({p, d * -1.f, q.phase});
      }
    }
    return o;
  }
  // Lamp housings on the corner posts of a junction. The traffic system lights them.
  static void signalHeads(int node, std::vector<SignalHead> &out) {
    out.clear();
    if (cellLand()) {
      for (const MelPole &p : melPoles(node)) {
        const vec3 at = p.p + p.n * .2f;
        out.push_back({at + vec3{0, 3.0f, 0}, p.n, p.phase, false, p.p});
        out.push_back({at + vec3{0, 2.2f, 0}, p.n, p.phase, true, p.p});
      }
      return;
    }
    const Junction &j = gMap.node[node];
    bool in[4] = {false, false, false, false};
    for (int l : j.in) {
      vec3 d;
      gMap.at(l, gMap.lane[l].len, &d);
      if (gMap.lane[l].phase == 0)
        in[d.z > 0] = true;
      else
        in[2 + (d.x > 0)] = true;
    }  // traffic heading -z, +z, -x, +x
    auto add = [&](const Corner &c, vec3 at, float face, bool walk, bool arm = false) {
      mat4 X = mAt(c.p, c.yaw);
      vec3 n = norm(flat(xdir(X, yawDir(face))));
      int ph = fabsf(n.z) > .7f ? 0 : 1;
      bool live = ph == 0 ? in[n.z < 0] : in[2 + (n.x < 0)];
      if (live || walk || arm) out.push_back({xform(X, at), n, ph, walk, c.p});
    };
    std::vector<int> seen;
    for (int dz = -1; dz <= 0; dz++)
      for (int dx = -1; dx <= 0; dx++) {
        const Block *b = gMap.blockAt(j.p.x + 20 + dx * 40, j.p.z + 20 + dz * 40);
        if (!b) continue;
        if (std::find(seen.begin(), seen.end(), b->id) != seen.end()) continue;
        seen.push_back(b->id);
        for (auto &c : corners(*b)) {
          if (c.node != node) continue;
          if (c.kind == 1 || c.kind == 2) {
            float s = c.kind == 1 ? PI / 2 : -PI / 2, z = c.kind == 1 ? .2f : -.2f;
            add(c, {6.1f, 5.05f, z}, s, false, true);
            add(c, {3.3f, 5.05f, z}, s, false, true);
            add(c, {.24f, 3.55f, 0}, 0, false);
            add(c, {0, 2.55f, z}, s, true);
          }
          if (c.kind == 3) {
            add(c, {.2f, 3.0f, 0}, 0, false);
            add(c, {.2f, 2.2f, 0}, 0, true);
          }
        }
      }
  }
