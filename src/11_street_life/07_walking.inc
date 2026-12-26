  // ---- walking ----
  int carAt(vec3 p, float pad) const {
    for (auto &c : cars.v)
      if (c.on && fabsf(c.p.x - p.x) < 8 && fabsf(c.p.z - p.z) < 8) {
        vec3 q = c.local(p);
        const vec3 h = c.s().half;
        if (fabsf(q.x) < h.x + pad && fabsf(q.z) < h.z + pad && q.y > -1.6f && q.y < 2.6f) return c.id;
      }
    return -1;
  }
  // Is the stretch of road under a crosswalk free of cars that would get there before him?
  bool roadClear(const WalkNet::Link &l, float need) const {
    vec3 rt = side(l.d);
    if (!trams.t.empty())
      for (float s = 1; s < l.len; s += 1.5f)
        if (trams.near(l.p + l.d * s, need + s / 1.6f)) return false;
    for (auto &c : cars.v) {
      if (!c.on || fabsf(c.p.x - l.p.x) > 60 || fabsf(c.p.z - l.p.z) > 60 || fabsf(c.p.y - l.p.y) > 4) continue;
      vec3 q = c.p - l.p;
      float s = dot(q, l.d), o = dot(q, rt);
      if (s < -1 || s > l.len + 1) continue;
      float v = -dot(c.v, rt) * sgn(o), gap = fabsf(o) - c.s().half.x - 1.8f;
      if (gap < 0 && len(c.v) > .6f) return false;
      if (l.nd >= 0 && c.mode == VM_RAIL && c.lane >= 0 && gap > -2 * c.s().half.x &&
          gMap.light(l.nd, l.ph, gTime - 10) != SG_RED) {  // whom the lights have caught in the middle is let out first, for ten seconds
        const Lane &q = gMap.lane[c.lane];
        const vec3 e = q.p.back() - l.p;
        if (q.link && q.n0 == l.nd && gMap.light(q.n0, q.phase, gTime) != SG_GREEN &&
            (gap < 0 || (fabsf(dot(e, rt)) < 5 && dot(e, l.d) > 0 && dot(e, l.d) < l.len && o * dot(gMap.node[l.nd].p - l.p, rt) > 0)))
          return false;
      }
      if (gap < 0 && gap > -2 * c.s().half.x) continue;
      if (v > .8f && gap / v < need) return false;
    }
    return true;
  }
  bool mayCross(const Npc &n, const WalkNet::Link &l) const {
    float T = l.len / 1.9f;
    if (l.nd >= 0) {
      if (gMap.walk(l.nd, l.ph, gTime, clampf(T - 2, 4, 8)) && roadClear(l, 2.2f)) return true;
      return n.jay && len(l.p - me) < 70 && gMap.light(l.nd, l.ph, gTime) != SG_GREEN && roadClear(l, T + 1.5f);
    }
    return roadClear(l, T * .8f);
  }
  // Which way at the next corner: seldom back, gladly over the road when the light allows it. away: the danger he runs from.
  int choose(bool jog, int from, const vec3 *away = nullptr) {
    const auto &l = at(from);
    const auto &out = net.node[l.b].out;
    int best = l.rev;
    float bw = -1;
    for (int o : out) {
      if (o == l.rev && out.size() > 1) continue;
      const auto &q = at(o);
      float w = r.f() + .25f * std::max(0.f, dot(q.d, l.d));
      if (away)
        w = dot(q.d, norm(flat(q.p - *away))) + .2f * r.f() - (q.kind == WalkNet::CROSS && !roadClear(q, 3) ? 2.f : 0.f);
      else {
        if (q.kind == WalkNet::CROSS) {
          w *= q.nd < 0 ? .6f : .45f;
          if (q.nd >= 0 && gMap.walk(q.nd, q.ph, gTime, 6)) w += .55f;
          if (len(q.p + q.d * q.len - me) > 100) w *= .5f;
        }
        if (jog && (q.kind == WalkNet::DRIVE || q.kind == WalkNet::PIER || q.kind == WalkNet::DECK)) w += .8f;
        if (jog && q.kind == WalkNet::CROSS) w -= .5f;
        if (l.kind == WalkNet::DRIVE && q.kind != WalkNet::DRIVE && !jog) w += .2f;
        if (l.kind == WalkNet::PLAZA && q.kind == WalkNet::PLAZA) w += .5f;
      }
      if (w > bw) {
        bw = w;
        best = o;
      }
    }
    return best;
  }
  // Moves n's goal along his link and over to the next one. Returns false while he has to wait at the kerb.
  bool follow(Npc &n, float ahead, bool panic) {
    const auto *l = &at(n.link);
    float s = dot(n.p - l->p, l->d);
    if (n.next < 0 || at(n.next).a != l->b) n.next = choose(n.jog, n.link, panic ? &n.from : nullptr);
    const auto *x = &at(n.next);
    bool cross = x->kind == WalkNet::CROSS && l->kind != WalkNet::CROSS,
         go = !cross || panic || (n.lead || n.mate < 0 ? s < l->len - 2.6f || mayCross(n, *x) : true);
    if (cross && go && !panic && s > l->len - 2.6f && n.bite <= 0) n.bite = 3;  // he has made up his mind and does not turn back for a few seconds
    if (cross && !go && n.bite > 0) go = true;
    float turn = x->a == l->b && dot(x->d, l->d) < .5f && !cross ? 1.5f : .8f;
    if (s > l->len - turn && go) {
      n.link = n.next;
      n.next = -1;
      l = &at(n.link);
      n.next = choose(n.jog, n.link, panic ? &n.from : nullptr);
      x = &at(n.next);
      s = dot(n.p - l->p, l->d);
      n.lat = clampf(n.lat, l->lo, l->hi);
      if (l->kind != WalkNet::CROSS && !panic) n.lat = damp(n.lat, r.r(l->lo, l->hi) * .8f, 1, .7f);
    }
    float t = s + ahead;
    vec3 rt = side(l->d);
    if (t <= l->len || (cross && !go)) {
      n.goal = l->p + l->d * std::min(t, l->len + (cross && !go ? 0.f : 9.f)) + rt * n.lat;
      if (cross && !go && s > l->len - 2.6f) {
        n.goal = l->p + l->d * l->len + x->d * 1.25f + side(x->d) * clampf(n.lat, -1.5f, 1.5f);
        return false;
      }
    } else
      n.goal = x->p + x->d * (t - l->len) + side(x->d) * clampf(n.lat, x->lo, x->hi);
    return true;
  }
  // Picks a heading towards the goal that is free of walls, things, cars and people, and slows him behind others. Called a few times a second for each person.
  void steer(Npc &n, int i, float speed, bool keep) {
    vec3 g = flat(n.goal - n.p);
    float D = len(g);
    if (D < .04f) {
      n.slow = 0;
      return;
    }
    g = g / D;
    const float base = toYaw(g), was = toYaw(n.dir);
    static const float off[] = {0, .3f, -.3f, .6f, -.6f, .95f, -.95f, 1.35f, -1.35f, 1.9f, -1.9f}, T[] = {.35f, .7f, 1.1f, 1.6f, 2.2f};
    const Solid *sol[64];
    int ns = 0;
    const float y = n.p.y, pad = n.kit & KT_PRAM ? .42f : .30f;
    W.near(n.p.x, n.p.z, 2.6f, [&](int, const Solid &s) {
      float u, v;
      if (ns < 64 && std::max(s.ya, s.yb) > y + .30f && s.y0 < y + 1.75f && s.local(n.p.x, n.p.z, u, v, 2.6f)) sol[ns++] = &s;
      return false;
    });
    const Vehicle *car[8];
    int nc = 0;
    for (auto &c : cars.v)
      if (nc < 8 && c.on && fabsf(c.p.x - n.p.x) < 9 && fabsf(c.p.z - n.p.z) < 9 && fabsf(c.p.y - y) < 3) car[nc++] = &c;
    const Npc *per[12];
    int np = 0;
    bool me_ = false;
    for (int k = 0; k < NPC_N && np < 12; k++)
      if (k != i && npc[k].on && k != n.mate && fabsf(npc[k].p.x - n.p.x) < 3.6f && fabsf(npc[k].p.z - n.p.z) < 3.6f && fabsf(npc[k].p.y - y) < 1.4f)
        per[np++] = &npc[k];
    me_ = len(me - n.p) < 4 && spd < 3 && gSeat->hero.veh < 0;
    const auto *l = n.link >= 0 && keep ? &at(n.link) : nullptr;
    const bool edge = !l || l->kind == WalkNet::PLAZA || l->kind == WalkNet::PIER || l->kind == WalkNet::DECK || l->kind == WalkNet::PATH;
    float bc = 1e9f, bf = 0;
    vec3 bd = g;
    for (float o : off) {
      vec3 d = yawDir(base + o);
      float c = fabsf(o) * .60f - .05f * o + .14f * fabsf(wrapPi(base + o - was)), fr = 2.4f;
      for (float t : T) {
        if (t > D + .3f) break;
        vec3 q = n.p + d * t;
        bool hit = false;
        for (int k = 0; k < ns && !hit; k++) {
          float u, v;
          hit = sol[k]->local(q.x, q.z, u, v, pad) && sol[k]->over(u, v) > y + .36f;
        }
        for (int k = 0; k < nc && !hit; k++) {
          vec3 w = car[k]->local(q);
          const vec3 h = car[k]->s().half;
          hit = fabsf(w.x) < h.x + pad && fabsf(w.z) < h.z + pad;
        }
        if (!hit && !edge && t > .3f && t < 1.7f) hit = brink(n.p, q);
        if (!hit && edge && t > .6f && t < 1.7f) hit = W.ground(q.x, q.z, y + .6f).y < y - .55f;
        if (hit) {
          fr = t - .2f;
          break;
        }
      }
      if (fr < 2.3f) c += 9 * (1 - fr / 2.4f) + (fr < .3f ? 25 : 0);
      if (l) {
        vec3 q = n.p + d * std::min(1.7f, D) - l->p;
        float e = dot(q, side(l->d)), over = std::max(l->lo - .2f - e, e - l->hi - .2f), was_ = dot(n.p - l->p, side(l->d));
        if (over > 0 && dot(q, l->d) > 1 && dot(q, l->d) < l->len - 1) c += std::min(over, 2.f) * 4 + (was_ > l->lo - .3f && was_ < l->hi + .3f ? 1.f : 0.f);
      }
      for (int k = -1; k < np; k++) {
        if (k < 0 && !me_) continue;
        vec3 a = flat((k < 0 ? me : per[k]->p) - n.p), rel = d * speed - (k < 0 ? flat(mv) : per[k]->v);
        float ww = dot(rel, rel), t = ww > 1e-3f ? clampf(dot(a, rel) / ww, 0, 2.4f) : 0, md = len(a - rel * t),
              R = k < 0 ? .8f : .66f + (per[k]->kit & (KT_PRAM | KT_DOG) ? .3f : 0) + (n.kit & KT_PRAM ? .2f : 0);
        if (md < R) c += (R - md) / R * 2.4f / (.35f + t);
      }
      if (c < bc) {
        bc = c;
        bd = d;
        bf = fr;
      }
    }
    n.dir = bd;
    float sl = bf < .32f ? 0 : sat(bf / .8f);
    for (int k = 0; k < np; k++) {
      vec3 a = flat(per[k]->p - n.p);
      float ah = dot(a, bd);
      if (ah > .1f && ah < 1.25f && fabsf(dot(a, side(bd))) < .42f) {
        float vf = std::max(0.f, dot(per[k]->v, bd));
        sl = std::min(sl, clampf((vf + (ah - .72f) * 1.5f) / std::max(.3f, speed), .0f, 1.f));
      }
    }
    if (l && l->kind == WalkNet::CROSS && l->nd >= 0 && gMap.light(l->nd, l->ph, gTime - 6) != SG_RED)
      for (int k = 0; k < nc; k++) {  // he stops for a car the lights have caught in the junction
        const Vehicle &c = *car[k];
        if (c.mode != VM_RAIL || c.lane < 0 || len(c.v) > 2.5f || !gMap.lane[c.lane].link || gMap.lane[c.lane].n0 != l->nd ||
            gMap.light(l->nd, gMap.lane[c.lane].phase, gTime) == SG_GREEN)
          continue;
        const vec3 w = c.local(n.p), t = c.local(n.p + bd * 1.3f), h = c.s().half;
        if (!(w.x > 0 && fabsf(w.z) < h.z + .9f) && (fabsf(t.z) < h.z + .9f || w.z * t.z < 0) && t.x > h.x && t.x < h.x + 6) sl = 0;
      }
    n.slow = sl;
  }
  // Would he step off a bridge that somebody has drawn over a road? It has no railing.
  static bool brink(vec3 from, vec3 to) {
    if (!cellLand()) return false;
    const CellMap &m = cellMap();
    const float d = m.deck(from.x, from.z);
    if (d < -100 || fabsf(d - from.y) > 1 || m.floor(to.x, to.z, from.y + .6f) > from.y - 1) return false;
    return Shaping(const_cast<CellMap &>(m)).tiered() && W.ground(to.x, to.z, from.y + .6f).y < from.y - 1;
  }
  // Keeps people out of each other. Soft, so a crowd squeezes past.
  void apart(float dt) {
    static int id[NPC_N];
    int n = 0;
    for (int i = 0; i < NPC_N; i++)
      if (npc[i].on && npc[i].rag < 0 && npc[i].mode != M_DOWN) id[n++] = i;
    for (int a = 0; a < n; a++) {
      Npc &p = npc[id[a]];
      for (int b = a + 1; b < n; b++) {
        Npc &q = npc[id[b]];
        float dx = q.p.x - p.p.x, dz = q.p.z - p.p.z, m = dx * dx + dz * dz;
        if (m > .3f || fabsf(p.p.y - q.p.y) > 1.2f) continue;
        float L = sqrtf(m), R = p.mate == id[b] ? .46f : .54f;
        if (L >= R) continue;
        vec3 u = L > .01f ? vec3{dx / L, 0, dz / L} : yawDir((float)id[a]);
        bool fa = p.mode == M_SIT || p.mode == M_STAND || p.mode == M_PUPPET, fb = q.mode == M_SIT || q.mode == M_STAND || q.mode == M_PUPPET;
        if (fa && fb) continue;
        float k = (R - L) * std::min(1.f, 9 * dt);
        const vec3 p0 = p.p, q0 = q.p;
        if (!fa) p.p -= u * (fb ? k : k * .5f);
        if (!fb) q.p += u * (fa ? k : k * .5f);
        if (brink(p0, p.p)) p.p = p0;
        if (brink(q0, q.p)) q.p = q0;
      }
    }
  }
