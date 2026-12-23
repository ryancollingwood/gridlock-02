  // ---- who is about, and how they get around ----
  static vec3 side(vec3 d) { return {-d.z, 0, d.x}; }
  template <class F>
  static bool solidNear(vec3 p, float r, F &&fn) {
    bool o = false;
    W.near(p.x, p.z, r, [&](int, const Solid &s) { return o = fn(s); });
    return o;
  }
  static float toYaw(vec3 d) { return atan2f(d.z, d.x); }
  const WalkNet::Link &at(int i) const { return net.link[i]; }
  static float hourly(float h, float day, float eve, float dead) {
    float n = smooth(20.5f, 23.5f, h) + smooth(6.5f, 4.5f, h) * (h < 12), e = smooth(17, 19.5f, h) * (1 - smooth(21.5f, 24, h)),
          rush = expf(-(h - 8.4f) * (h - 8.4f)) + expf(-(h - 12.7f) * (h - 12.7f)) + expf(-(h - 17.6f) * (h - 17.6f));
    float w = lerp(lerp(day, eve, e), dead, sat(n));
    return w * (1 + .22f * rush * (1 - sat(n)));
  }
  static float melBustle(vec3 p, float h) {
    const float mall = fabsf(p.x) < 60 ? 1.25f : 1.f;  // Swanston Street is where everybody goes
    switch (districtAt(p)) {
      case DS_THEATER:
      case DS_HELLS:
        return mall * hourly(h, .85f, .95f, .30f);
      case DS_GARMENT:
      case DS_MIDTOWN:
      case DS_EAST:
        return mall * hourly(h, .80f, .62f, .16f);
      case DS_PIERS:
      case DS_BRIDGE:
        return hourly(h, .66f, .80f, .18f);
      case DS_PARK:
        return hourly(h, .46f, .30f, .05f);
      default:
        return hourly(h, .42f, .40f, .10f);
    }
  }
  // How busy the pavement is around p, 0..1 of the whole crowd.
  static float bustle(vec3 p) {
    const float h = gEnv.hour;
    float a;
    if (melbourne())
      a = melBustle(p, h);
    else if (p.x > 262 && p.x < 640 && p.z > -10 && p.z < 400)
      a = hourly(h, .97f, 1.1f, .55f);
    else if (p.x > -96 && p.x < 80 && fabsf(p.z) < 75)
      a = hourly(h, .74f, .74f, .40f);
    else
      switch (districtAt(p)) {
        case DS_THEATER:
          a = hourly(h, .85f, 1.f, .38f);
          break;
        case DS_MIDTOWN:
          a = hourly(h, .95f, .75f, .20f);
          break;
        case DS_GARMENT:
          a = hourly(h, .88f, .6f, .16f);
          break;
        case DS_EAST:
          a = hourly(h, .74f, .62f, .16f);
          break;
        case DS_TURTLE:
          a = hourly(h, .52f, .46f, .14f);
          break;
        case DS_UPPER:
          a = hourly(h, .56f, .5f, .14f);
          break;
        case DS_HELLS:
          a = hourly(h, .50f, .56f, .20f);
          break;
        case DS_PARK:
          a = hourly(h, .62f, .4f, .07f);
          break;
        case DS_PIERS:
          a = hourly(h, .22f, .18f, .05f);
          break;
        case DS_BRIDGE:
          a = hourly(h, .20f, .16f, .04f);
          break;
        case DS_JERSEY:
          a = hourly(h, .16f, .14f, .04f);
          break;
        default:
          a = hourly(h, .2f, .15f, .05f);
      }
    return a * (1 - .28f * gEnv.rain);
  }

  void leave(Npc &n) {
    if (n.site >= 0 && n.site < (int)sites.size()) {
      sites[n.site].who = -1;
      sites[n.site].cool = r.r(4, 20);
    }
    n.site = -1;
  }
  void part(int i) {
    Npc &n = npc[i];
    if (n.mate >= 0) {
      npc[n.mate].mate = -1;
      npc[n.mate].lead = true;
    }
    n.mate = -1;
    n.lead = true;
  }
  void drop(int i) {
    Npc &n = npc[i];
    leave(n);
    part(i);
    if (n.rag >= 0) ragOf[n.rag] = -1;
    n = Npc();
  }
  void reset() {
    for (int i = 0; i < NPC_N; i++)
      if (npc[i].on && !((npc[i].want == 0 || npc[i].mode == M_PUPPET) && len(npc[i].p - me) < 60)) drop(i);
    sites.clear();
    seenVer = -1;
    for (Bird &b : bird) b.st = -1;
  }
  bool seen(vec3 p) const {
    if (gTaken == 1) return seenFrom(me, gSeat->hero.look, p);
    for (const Seat &s : seats())
      if (seenFrom(s.hero.p, s.hero.look, p)) return true;
    return false;
  }
  bool others_see(vec3 p) const {  // anybody but him whose circle this is
    for (const Seat &s : seats())
      if (s.no() != whose && seenFrom(s.hero.p, s.hero.look, p)) return true;
    return false;
  }
  static bool seenFrom(vec3 me, vec3 look, vec3 p) {
    vec3 d = p - me;
    float L = len(d);
    if (L > 130) return false;
    if (L > 13 && dot(flat(d) / L, norm(flat(look))) < .05f) return false;
    return W.clear(me + vec3{0, 2.2f, 0}, p + vec3{0, 1.3f, 0});
  }
  bool crowded(vec3 p, float rad, int skip = -1) const {
    for (int i = 0; i < NPC_N; i++)
      if (i != skip && npc[i].on && len(npc[i].p - p) < rad) return true;
    return false;
  }
  int slot() const {
    for (int i = personSlots(); i-- > 0;)
      if (!npc[i].on) return i;
    return -1;
  }

  // The walks near the player, weighted by how many people use them, and from that how far out he meets people and how far out figures.
  void poll() {
    struct Run {
      int link;
      float w, c, off;
    };
    std::vector<Run> v;
    poolAt = me;
    net.near(me, 160, [&](int i) {
      const auto &l = at(i);
      if (l.kind == WalkNet::CROSS) return;
      float q = dot(me - l.p, l.d);
      vec3 c = l.p + l.d * clampf(q, 0, l.len);
      float off = len(flat(me - l.p - l.d * q));
      if (off > 158 || fabsf(c.y - me.y) > 14) return;
      const bool ave = fabsf(l.d.x) < .5f;
      float w = l.kind == WalkNet::SIDE    ? (ave ? 1.25f : .55f)
                : l.kind == WalkNet::PLAZA ? 1.5f
                : l.kind == WalkNet::DRIVE ? .8f
                : l.kind == WalkNet::PIER  ? .6f
                : l.kind == WalkNet::TOWN  ? .7f
                                           : 1.f;
      const int ds = districtAt(c + vec3{0, 5, 0});
      if (l.kind == WalkNet::SIDE && inPark(l.p.x, l.p.z)) w = .6f;
      if (!melbourne() && ds == DS_THEATER && c.x > 264 && c.x < 616 && ave) w = c.z > -90 ? 3.2f : 2.2f;
      if (!melbourne() && c.x < -98 && l.kind == WalkNet::SIDE) w *= .7f;
      v.push_back({i, w * bustle(c), q, off});
    });
    auto span = [&](const Run &u, float R) {
      if (u.off >= R) return 0.f;
      float h = sqrtf(R * R - u.off * u.off);
      return std::max(0.f, std::min(at(u.link).len, u.c + h) - std::max(0.f, u.c - h));
    };
    auto mass = [&](float R) {
      float m = 0;
      for (auto &u : v) m += u.w * span(u, R);
      return m * .18f;
    };
    for (rIn = 74; rIn > 34 && mass(rIn) > 58; rIn -= 4) {
    }
    wantIn = std::min(60.f, mass(rIn));
    for (rOut = 150; rOut > 90 && mass(rOut) - wantIn > 320 - 14; rOut -= 6) {
    }
    wantFar = std::min(320 - 14.f, mass(rOut) - wantIn);
    pool.clear();
    float sum = 0;
    for (auto &u : v)
      if (float m = u.w * span(u, rOut); m > 0) pool.push_back({sum += m, u.link});
  }
  // A place on the pavement between r0 and r1 metres from the player, busy streets first.
  int somewhere(float r0, float r1, float &s, float &lat, vec3 &p) {
    if (pool.empty()) return -1;
    size_t k = std::lower_bound(pool.begin(), pool.end(), std::make_pair(r.f() * pool.back().first, -1)) - pool.begin();
    if (k >= pool.size()) return -1;
    int id = r.chance(.5f) ? pool[k].second : at(pool[k].second).rev;
    const auto &l = at(id);
    float c = dot(me - l.p, l.d), a = std::max(0.f, c - r1), b = std::min(l.len, c + r1);
    if (b <= a) return -1;
    s = r.r(a, b);
    lat = r.r(l.lo, l.hi) * .85f;
    p = l.p + l.d * s + side(l.d) * lat;
    float d = len(p - me);
    return d < r0 || d > r1 ? -1 : id;
  }
  // Puts a new person on the pavement close by. now: at once and anywhere, for a fresh start; otherwise only where the player cannot see it happen.
  int arrive(bool now) {
    int i = slot();
    if (i < 0) return -1;
    float s, lat;
    vec3 p;
    int id = somewhere(now ? 3.5f : 16, rIn, s, lat, p);
    if (id < 0 || crowded(p, .9f) || (now ? others_see(p) : seen(p)) || !stand(p) || carAt(p, .5f) >= 0) return -1;
    const auto &l = at(id);
    Npc &n = npc[i];
    n = Npc();
    n.on = true;
    n.id = ++ids & 0x7fff;
    n.link = id;
    n.lat = lat;
    n.p = p;
    n.dir = l.d;
    n.yaw = toYaw(l.d);
    cast(n);
    n.sp = n.want;
    n.v = l.d * n.want;
    n.gy = p.y;
    if (n.jog || n.kit || n.tourist || !r.chance(.24f)) return i;
    int m = slot();
    vec3 e = p + side(l.d) * (lat > 0 ? -.72f : .72f);
    if (m < 0 || !stand(e)) return i;
    Npc &o = npc[m];
    o = Npc();
    o.on = true;
    o.id = ++ids & 0x7fff;
    o.link = id;
    o.p = e;
    o.gy = e.y;
    o.dir = l.d;
    o.yaw = n.yaw;
    o.look = randomLook(r);
    if (o.look.bag > 1) o.look.bag = 0;
    o.look.hold = 0;
    o.want = n.want = std::min(n.want, 1.25f);
    pair(i, m, lat > 0 ? -.68f : .68f);
    o.v = n.v;
    o.sp = n.sp;
    o.guts = r.f();
    o.lk = gWardrobe.put(o.look);
    if (gEnv.rain > .3f && r.chance(.6f)) shelter(o);
    return i;
  }
  void pair(int i, int m, float lat) {
    npc[m].lead = false;
    npc[m].mate = i;
    npc[i].mate = m;
    npc[m].lat = lat;
  }
  // Room to stand at p? Moves p onto the floor and clear of what is close.
  static bool stand(vec3 &p) {
    Ground g = W.ground(p.x, p.z, p.y + .9f);
    if (g.y < p.y - .9f || (g.y > p.y + .4f && solidNear(p, .1f, [](const Solid &s) { return s.thin; }))) return false;
    vec3 q{p.x, g.y, p.z}, nn;
    W.collide(q, .30f, .34f, 1.7f, nn);
    if (len(flat(q - p)) > .5f) return false;
    p = {q.x, W.ground(q.x, q.z, g.y + .4f).y, q.z};
    return !blocked(p, .2f);
  }
  void shelter(Npc &n) {
    if (n.kit) return;
    n.kit |= KT_UMBRELLA;
    if (n.look.bag == 2 || n.look.bag == 3) {
      n.kit |= KT_LEFT;
      if (n.look.hold) {
        n.look.hold = 0;
        n.lk = gWardrobe.put(n.look);
      }
    }
    n.hold = HD_NONE;
  }
  // Makes somebody of him: clothes, pace, temper and what he carries, by place and hour.
  void cast(Npc &n) {
    const vec3 p = n.p;
    const int ds = districtAt(p), kind = at(n.link).kind;
    const float h = gEnv.hour, u = r.f();
    const bool light = h > 6.2f && h < 20, times = ds == DS_THEATER && p.x > 200;
    n.want = r.r(1.05f, 1.62f);
    n.lat = clampf(n.lat, at(n.link).lo, at(n.link).hi);
    n.look = randomLook(r);
    const bool green = kind == WalkNet::PATH || kind == WalkNet::DRIVE || kind == WalkNet::PIER,
               home = kind == WalkNet::TOWN || ds == DS_HELLS || ds == DS_TURTLE || ds == DS_UPPER;
    if ((times || ds == DS_BRIDGE) && u < .34f) {
      n.look = roleLook(RL_TOURIST, r);
      n.tourist = true;
    } else if (ds == DS_MIDTOWN && light && u < .30f)
      n.look = roleLook(RL_CLERK, r);
    else if (light && u < (kind == WalkNet::DRIVE ? .55f : green ? .20f : home ? .05f : ds == DS_BRIDGE ? .5f : .012f)) {
      Look &l = n.look;
      l = citizenLook(r);
      l.topT = r.chance(.5f) ? 0 : 6;
      l.stripes = l.topT == 6;
      l.longS = l.topT == 6;
      l.open = l.skirt = false;
      l.wear = r.chance(.65f) ? WR_SHORTS : 0;
      l.bag = l.hold = 0;
      l.hatT = r.chance(.25f) ? 2 : 0;
      l.shoeT = 0;
      l.shoe = rgb(0xd8d4ca);
      l.baggy = 1.1f;
      l.phones = !l.hatT && r.chance(.6f);
      l.belly = 0;
      l.bulk = std::min(l.bulk, 1.02f);
      n.jog = true;
      n.want = r.r(2.7f, 3.5f);
    } else if (u > (green || home ? .84f : .965f) && light) {
      n.kit = KT_DOG;
      n.look.bag = n.look.bag > 1 ? 0 : n.look.bag;
      n.look.hold = 0;
      n.pet = n.p + n.dir * .8f;
      n.petYaw = n.yaw;
      n.want = r.r(.95f, 1.2f);
    } else if (u > (green || home ? .74f : .945f) && light) {
      n.kit = KT_PRAM;
      n.look = citizenLook(r);
      n.look.bag = n.look.hold = 0;
      n.want = r.r(.95f, 1.2f);
    }
    n.guts = r.f();
    n.jay = r.chance(.42f);
    n.stopT = r.r(3, 38);
    n.phase = r.r(0, 6);
    if (n.look.bag == 2 || n.look.bag == 3) n.kit |= KT_LEFT;
    if (gEnv.rain > .3f && !n.jog) {
      if (r.chance(.68f))
        shelter(n);
      else
        n.want = std::min(2.05f, n.want * 1.4f);
    }
    if (!n.kit && !n.look.hold && r.chance(.07f)) {
      n.hold = HD_CALL;
      n.phone = 1;
      n.act = AC_CALL;
      n.t = r.r(15, 60);
    } else if (!n.kit && !n.look.hold && r.chance(.03f)) {
      n.hold = HD_SMOKE;
      n.phone = 1;
    }
    n.lk = gWardrobe.put(n.look);
  }

