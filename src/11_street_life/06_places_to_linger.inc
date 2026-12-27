  // ---- places to do something: benches, telephones, food carts, bus stops ----
  // Low walls, fountain rims and steps that people like to sit on. Tells where along a rail there is a face to dangle the legs from and room in front of it.
  void perches(const Rail &q, const Rail *twin) {
    if (twin) {
      vec3 a = (q.p[0] + twin->p[0]) * .5f, b = (q.p[1] + twin->p[1]) * .5f;
      if (a.y > b.y) std::swap(a, b);
      vec3 u = norm(flat(b - a)), s = side(u);
      const float base = W.ground(a.x - u.x * .6f, a.z - u.z * .6f, a.y + .1f).y;
      for (float o : {-.32f, .32f})
        for (float t = -.3f; t < 1.4f; t += .07f) {
          vec3 p = a + u * t + s * o;
          p.y = W.ground(p.x, p.z, base + .7f).y;
          if (p.y < base + .40f || p.y > base + .66f) continue;
          sites.push_back({ST_SEAT, p + u * .10f, toYaw(-u)});
          break;
        }
      return;
    }
    for (size_t i = 0; i + 1 < q.p.size(); i++) {
      vec3 a = q.p[i], e = q.p[i + 1] - a;
      float L = len(e);
      if (L < .5f || fabsf(e.y) > .1f * L) continue;
      e = e / L;
      for (float t = std::min(.8f, L * .5f); t < L - .2f; t += 1.9f) {
        vec3 m = a + e * t;
        if (((int)floorf(m.x * 3) * 7 + (int)floorf(m.z * 3) * 13) % 3 == 0 || beyond(m, 70) || sites.size() > 90u * gTaken) continue;
        bool tight = false;
        for (auto &s : sites) tight |= len(s.p - m) < 1.1f;
        if (tight) continue;
        for (float o : {1.f, -1.f}) {
          if (o * q.side > 0) continue;
          vec3 d = flat(side(e)) * o, f = m + d * .75f;
          float g = W.ground(f.x, f.z, m.y - .1f).y, h = m.y - g;
          if (h < .34f || h > .68f || g < waterY(f.x, f.z)) continue;
          f.y = g;
          if (blocked(f, .2f)) continue;
          float r_ = W.ray({m.x + d.x * .8f, m.y - .12f, m.z + d.z * .8f}, -d, .95f, true);
          if (r_ > .9f) continue;
          vec3 p = m + d * (.8f - r_ - .15f);
          if (fabsf(W.ground(p.x, p.z, m.y + .2f).y - m.y) > .12f || W.ray(p + vec3{0, .5f, 0}, -d, .35f) < .3f) continue;
          p.y = m.y;
          if (net.find(p, 13) >= 0) sites.push_back({ST_LEDGE, p, toYaw(d)});
          break;
        }
      }
    }
  }
  bool about(const Tile &t, float R) const {
    if (gTaken == 1) return t.dist(me) < R;
    for (const Seat &s : seats())
      if (t.dist(s.hero.p) < R) return true;
    return false;
  }
  void survey() {
    std::vector<Site> old;
    old.swap(sites);
    seenAt = me;
    seenVer = W.version;
    auto put = [&](int k, vec3 p, float yaw) { sites.push_back({k, p, yaw}); };
    const float R = 92;
    for (auto &t : W.tile)
      if (t->state == Tile::LIVE && about(*t, R)) {
        for (int i = t->rail0; i < t->rail0 + t->nrail; i++) {
          const Rail &q = W.rails[i];
          if (!q.name || q.p.size() < 2 || q.p[0].y < -100) continue;
          if (strstr(q.name, "Fountain") || (strstr(q.name, "Ledge") && strcmp(q.name, "Stoop Ledge") && strcmp(q.name, "Hubba Ledge")) ||
              !strcmp(q.name, "Circle Bench") || !strcmp(q.name, "Park Wall") || !strcmp(q.name, "Monument Ring") || !strcmp(q.name, "Square Stage")) {
            perches(q, nullptr);
            continue;
          }
          if (q.p.size() != 2) continue;
          vec3 f = norm(q.p[1] - q.p[0]), m = (q.p[0] + q.p[1]) * .5f;
          if (beyond(m, R)) continue;
          if (!strcmp(q.name, "Park Bench") || !strcmp(q.name, "Dugout Bench")) {
            vec3 b = m + side(f) * .20f;
            for (float o : {-.55f, .45f}) put(ST_SEAT, b + f * o, toYaw(side(f) * -1.f));
          } else if (!strcmp(q.name, "Picnic Table") && i + 1 < t->rail0 + t->nrail && W.rails[i + 1].name == q.name) {
            vec3 m2 = (W.rails[i + 1].p[0] + W.rails[i + 1].p[1]) * .5f;
            if (len(m2 - m) > .9f || len(m2 - m) < .5f) continue;
            vec3 u = norm(m2 - m), c = (m + m2) * .5f;
            c.y -= .305f;
            put(ST_PICNIC, c - u * .74f + f * .3f, toYaw(u));
            put(ST_PICNIC, c + u * .74f - f * .1f, toYaw(u * -1.f));
          } else if (!strcmp(q.name, "Stoop Ledge")) {
            if (i + 3 < t->rail0 + t->nrail && !strcmp(W.rails[i + 3].name ? W.rails[i + 3].name : "", "Stoop Ledge") &&
                len(W.rails[i + 3].p[0] - q.p[0]) < 4) {
              perches(W.rails[i + 1], &W.rails[i + 2]);
              i += 3;
            }
          }
        }
        for (int i = t->prop0; i < t->prop0 + t->nprop; i++) {
          const Prop &q = W.props[i];
          if (q.broken || beyond(q.p, R)) continue;
          vec3 f = yawDir(q.yaw), s = side(f);
          if (q.kind == PR_PHONE)
            put(ST_BOOTH, q.p + f * .74f, wrapPi(q.yaw + PI));
          else if (q.kind == PR_HOTDOG) {
            put(ST_VEND, q.p + f * .1f - s * .86f, wrapPi(q.yaw + PI / 2));
            for (float x : {-.35f, .45f}) put(ST_COUNTER, q.p + f * x + s * 1.02f, wrapPi(q.yaw - PI / 2));
          } else if (q.kind == PR_CART) {
            put(ST_VEND, q.p + f * .1f + s * .10f, wrapPi(q.yaw - PI / 2));
            for (float x : {-.4f, .45f}) put(ST_COUNTER, q.p + f * x - s * 1.42f, wrapPi(q.yaw + PI / 2));
          } else if (q.kind == PR_NEWSSTAND)
            for (float z : {-1.f, .2f, 1.2f}) put(ST_NEWS, q.p + f * 1.15f + s * z, wrapPi(q.yaw + PI));
          else if (q.kind == PR_SHELTER) {
            for (float x : {-.6f, .5f}) put(ST_BUSSEAT, q.p + f * x + s * .33f + vec3{0, .53f, 0}, wrapPi(q.yaw - PI / 2));
            for (float x : {-1.5f, 1.3f}) put(ST_BUS, q.p + f * x - s * .15f, wrapPi(q.yaw - PI / 2));
          }
        }
      }
    std::vector<int> to(old.size(), -1);
    for (size_t i = 0; i < old.size(); i++)
      if (old[i].who >= 0 || old[i].cool > 0)
        for (size_t k = 0; k < sites.size(); k++)
          if (sites[k].kind == old[i].kind && len(sites[k].p - old[i].p) < .05f) {
            sites[k].who = old[i].who;
            sites[k].cool = old[i].cool;
            to[i] = (int)k;
            break;
          }
    for (auto &n : folk())
      if (n.on && n.site >= 0) {
        n.site = n.site < (int)to.size() ? to[n.site] : -1;
        if (n.site < 0 && n.mode != M_WALK) resume(n);
      }
  }
  // The regulars of the skate block, who are always there.
  struct Post {
    vec3 p;
    float yaw;
    int act, mode;
    bool fan;
  };
  static const std::vector<Post> &posts() {
    static const std::vector<Post> o = {{{-9.3f, CURB, 21.0f}, 2.3f, AC_NOD, M_STAND, true},      {{-8.0f, CURB, 22.4f}, 2.8f, AC_DANCE, M_STAND, true},
                                        {{-8.6f, CURB, 24.3f}, -2.4f, AC_NOD, M_STAND, true},     {{-11.9f, CURB, 20.6f}, .9f, AC_DANCE, M_STAND, true},
                                        {{11.0f, CURB, 19.5f}, .7f, AC_WATCH, M_STAND, true},     {{13.0f, CURB, 34.6f}, -.6f, AC_WATCH, M_STAND, true},
                                        {{-22.5f, CURB, 15.2f}, 1.2f, AC_WATCH, M_STAND, true},   {{-24.6f, CURB, 24.6f}, -.5f, AC_PHOTO, M_STAND, true},
                                        {{31.4f, CURB, 20.2f}, 2.6f, AC_WATCH, M_STAND, true},    {{32.3f, CURB, 21.1f}, 2.9f, AC_WATCH, M_STAND, true},
                                        {{-30.4f, CURB, 9.8f}, -PI / 2, AC_WATCH, M_STAND, true}, {{4.4f, CURB, -8.0f}, PI / 2, AC_WATCH, M_STAND, true}},
                                   none;
    return gCity == OWN_MAP ? none : o;  // Melbourne has always had them too, though nobody skates there
  }
  int settle(vec3 p, float yaw, int mode, int act) {
    int i = slot();
    if (i < 0) return -1;
    Npc &n = npc[i];
    n = Npc();
    n.on = true;
    n.id = ++ids & 0x7fff;
    n.look = randomLook(r);
    if (n.look.bag == 2 || n.look.bag == 3) n.look.bag = 0;
    n.p = n.home = n.goal = p;
    n.yaw = n.face = yaw;
    n.dir = yawDir(yaw);
    n.mode = mode;
    n.act = act;
    n.guts = r.f();
    n.phase = r.r(0, 6);
    n.link = net.find(p, 14);
    n.a = mode == M_SIT ? 1 : 0;
    return i;
  }
  // Fills the fixed places: vendors at their carts, the skate block's regulars, some of the seats.
  void staff(bool now) {
    groups(now);
    auto free_ = [&](vec3 p) {
      float d = len(p - me);
      return d < 85 && !crowded(p, .6f) && (now || d > 60 || !seen(p));
    };
    const auto &ps = posts();
    if (len(me - vec3{-10, 0, 10}) < 110)
      for (size_t k = 0; k < ps.size(); k++) {
        bool has = false;
        for (auto &n : folk()) has |= n.on && n.post == (int)k;
        if (has || !free_(ps[k].p)) continue;
        int i = settle(ps[k].p, ps[k].yaw, ps[k].mode, ps[k].act);
        if (i < 0) return;
        Npc &n = npc[i];
        n.post = (int)k;
        n.fan = ps[k].fan;
        n.look.hold = 0;
        n.b = (float)(k % 3);
        n.lk = gWardrobe.put(n.look);
      }
    const float busy = sat(bustle(me)), h = gEnv.hour;
    int sat_ = 0;
    for (auto &n : folk()) sat_ += n.on && n.site >= 0 && n.mode == M_SIT;
    for (size_t k = 0; k < sites.size(); k++) {
      Site &s = sites[k];
      if (s.who >= 0 || (s.cool > 0 && (s.cool -= 1.f / gTaken) > 0) || !free_(s.p)) continue;
      if (s.kind == ST_VEND) {
        if (h < 6 || (h > 23 && busy < .5f)) continue;
        int i = settle(s.p, s.yaw, M_STAND, AC_VEND);
        if (i < 0) return;
        Npc &n = npc[i];
        Look &l = n.look;
        l = roleLook(RL_COOK, r);
        l.top = rgb(r.chance(.5f) ? 0xf0ede4 : 0x3a5a8a);
        l.topT = 0;
        l.longS = r.chance(.5f);
        l.hatT = 2;
        l.hat = rgb(r.chance(.5f) ? 0xc21d1d : 0xe0b020);
        l.wear = WR_APRON;
        n.vendor = true;
        n.hold = HD_TONGS;
        n.phone = 1;
        n.site = (int)k;
        s.who = i;
        n.lk = gWardrobe.put(l);
      } else if ((s.kind == ST_SEAT || s.kind == ST_LEDGE || s.kind == ST_PICNIC || s.kind == ST_BUSSEAT) && sat_ < 16 && gEnv.rain < .4f &&
                 r.chance((now ? .55f : .03f) * busy * (s.kind == ST_LEDGE ? .45f : 1.f))) {
        int i = settle(s.p, s.yaw, M_SIT, r.chance(.25f) ? AC_PAPER : r.chance(.2f) ? AC_BUY : AC_REST);
        if (i < 0) return;
        Npc &n = npc[i];
        n.look.bag = n.look.bag == 1 ? 0 : n.look.bag;
        n.site = (int)k;
        s.who = i;
        n.t = r.r(30, 160);
        n.fan = s.p.x > -48 && s.p.x < 46 && s.p.z > 6 && s.p.z < 46;
        n.lk = gWardrobe.put(n.look);
        sat_++;
        if (n.act == AC_PAPER) n.look.hold = 0, n.hold = HD_PAPER, n.lk = gWardrobe.put(n.look);
      }
    }
  }

