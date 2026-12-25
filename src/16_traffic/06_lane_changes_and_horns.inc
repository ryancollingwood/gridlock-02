// ---- decisions ---------------------------------------------------------------
inline void Traffic::blow(Agent &a, float loud) {
  if (a.honk > 0) return;
  a.honk = r.r(.35f, .75f);
  if (clock_ < gTime - .001f || (gTime - hornAt < .16f && gTime >= hornAt)) return;
  hornAt = gTime;
  static const float P[VK_N] = {1, .94f, 1.22f, 1.05f, .86f, .9f, .92f, 1, .97f, .72f, .66f, 1.3f, 1.05f, 1.55f, 1};
  noiseAt(a.kind == VK_BMX ? SX_BELL : SX_HORN, a.p + vec3{0, 1, 0}, loud, P[a.kind] * lerp(.96f, 1.04f, (a.gen & 31) / 31.f));
  if (a.kind != VK_BMX) gEvents.push(EV_HORN, a.p, 1, a.car, a.drv);
}
// Moves over to lane `to` when that is worth `gain` m/s2 and nobody is in the way.
inline bool Traffic::change(int i, int to, float gain) {
  if (geo[to].shut) return false;
  Agent &a = ag[i];
  const VehSpec &sp = VEH[a.kind];
  const Lane &l = gMap.lane[to];
  float s = a.s;
  vec3 p, d;
  for (int k = 0; k < 2; k++) {
    eval(to, clampf(s, 0, l.len), p, d);
    s += dot(a.F - p, d);
  }
  const float nose = noseOf(a), rear = rearOf(a);
  if (s < rear + 1 || s > l.len - 8) return false;
  const float mine = narrowIn(a.plan[0], a.s), theirs = narrowIn(to, s - rear);  // a lane with something in it is left early, and nobody moves into it
  if (theirs < 60 && theirs < mine + 20) return false;
  eval(to, s, p, d);
  const float side = dot(a.F - p, vec3{-d.z, 0, d.x});
  if (fabsf(side) > 5) return false;
  float ahead = INF, va = 0;
  for (int e = lo[to]; e < hi[to]; e++) {
    const Agent &o = ag[ord[e]];
    const float f = o.s - rearOf(o) - s - nose, b = s - rear - o.s - noseOf(o);
    if (o.s <= s && b > .2f && mine < 20 && a.wait > 3 && o.wait > 3 && o.v < .1f) continue;  // he waits for this one to go, half in the lane already
    if (f < 1.2f && b < 1.2f) return false;
    if (o.s > s && f < ahead) ahead = f, va = o.v;
    if (o.s <= s && b < 2 + o.v * .5f + std::max(0.f, o.v - a.v) * (a.wait > 5 ? .8f : 1.7f)) return false;
  }
  for (int id : geo[to].over)
    for (int e = lo[id]; e < hi[id]; e++) {
      const Agent &o = ag[ord[e]];
      const vec3 q = o.F - p;
      const float x = dot(q, d), z = dot(q, vec3{-d.z, 0, d.x});
      if (&o != &a && fabsf(z) < sp.half.z + VEH[o.kind].half.z + .7f && x < nose + rearOf(o) + 1.5f && x > -rear - noseOf(o) - 1.5f - o.v * .6f) return false;
    }
  const float now_ =
                  a.foe >= 0 ? std::min(follow(std::max(.1f, std::min(a.cd[0], a.cd[2])), a.foe < 1000 ? ag[a.foe].v : 0, a.v, a.A, a.head, a.s0), a.A) : a.A,
              then = ahead < INF ? std::min(a.A, follow(ahead, va, a.v, a.A, a.head, a.s0)) : a.A;
  const bool longer = a.v < 1 && ahead > a.cd[0] + 9;
  if (then - now_ < gain && !longer && mine > 70) return false;
  if (then < -1.5f) return false;
  const float st = 2.3f;
  pn = 0;
  px_[1] = st;
  for (float x = 0; x < 26 && pn < 14; x += st) along(a, x, pp[pn], pd[pn]), pn++;
  gather_(a, 26);
  Hit h = probe(a, -side, .15f);
  if (h.d < 6 + a.v * .8f && h.who >= 1000) return false;
  for (int e : cand)
    if (ob[e].who >= 1000) {
      const Ob &o = ob[e];
      vec3 q = o.p - p;
      const float x = dot(q, d), z = dot(q, vec3{-d.z, 0, d.x});
      if (fabsf(z) < sp.half.z + o.hz + .2f && x > -rear - o.hx - 1.5f - std::max(0.f, dot(o.v, d) - a.v) * 1.5f && x < nose + o.hx + 1) return false;
    }
  const bool right = to == gMap.lane[a.plan[0]].right;
  a.plan[0] = to;
  a.askLane = -1;
  a.asked = 0;
  a.s = s;
  a.lat = side;
  a.latT = 0;
  a.back[0] = a.back[1] = -1;
  extend(a, 0);
  a.sig = right ? VL_RIGHT : VL_LEFT;
  a.sigT = a.rude > .8f ? 0 : 2.2f;
  a.mindT = r.r(3, 7) * (1.3f - a.rude);
  a.run = false;
  sort();
  return true;
}
// Is what stands in the way a player, or the vehicle of one?
inline bool Traffic::his(int foe) { return isWalker(foe) || (isCar(foe) && Player::rides(foe - 1000)); }
inline void Traffic::ponder(int i, float dt) {
  Agent &a = ag[i];
  const Lane &l = gMap.lane[a.plan[0]];
  const bool car = VEH[a.kind].cls == VC_CAR, real = clock_ >= gTime - .001f;
  const float end = l.len - a.s, near = len(a.p - nearestSeat(a.p).hero.p);
  const bool behind = a.v < .3f && (isCar(a.foe) || isFixed(a.foe));  // stands behind a parked car: he has to get past it first
  if (!l.link && a.halt == H_NONE && end > 26 && a.panic <= 0 && a.way <= 0 && !behind) {  // reasons to stop at the kerb
    if (a.kind == VK_BUS) {
      for (float s : stops[a.plan[0]])
        if (s > a.s + 6 && s - a.s < 45 && r.chance(.55f)) {
          a.halt = H_BUS;
          a.haltLane = a.plan[0];
          a.haltS = std::min(s + VEH[a.kind].axF * .6f, l.len - 7);
          a.haltT = r.r(7, 13);
          a.haltLat = toKerb(std::max(0.f, gMap.road[l.road].hw - fabsf(gMap.road[l.road].fwd[l.idx]) - 1.27f - .45f));
          break;
        }
    } else if (a.kind == VK_CAB && kerbLane(l) && a.s > 8 && end > 34 && a.age > 6 &&
               r.chance(.035f * dt / .27f * (gMap.road[l.road].kind == RK_BRIDGE || l.spd > 16 ? 0 : 1))) {
      a.halt = H_FARE;
      a.haltLane = a.plan[0];
      a.haltS = a.s + a.v * a.v / 3.5f + r.r(5, 14);
      if (a.haltS > l.len - 15)
        a.halt = H_NONE, a.haltLane = -1;
      else
        a.haltT = r.r(4, 9), a.haltLat = toKerb(l.phase == 1 ? .32f : .9f), a.vacant = !a.vacant;
    } else if ((a.kind == VK_VAN || a.kind == VK_TRUCK) && kerbLane(l) && (l.left >= 0 || l.right >= 0) && l.spd < 16 && a.age > 5 && gEnv.hour > 6 && gEnv.hour < 21 &&
               r.chance(.028f * dt / .27f)) {
      int n = 0;
      for (auto &o : ag)
        if (o.on && o.halt == H_GOODS) n += len(o.p - a.p) < 90 ? 9 : 1;
      a.haltS = a.s + a.v * a.v / 3.5f + r.r(4, 20);
      if (n < 6 && a.haltS < l.len - 20) {
        a.halt = H_GOODS;
        a.haltLane = a.plan[0];
        a.haltT = r.r(25, 80);
        a.haltLat = toKerb(a.kind == VK_TRUCK ? l.phase == 1 ? .05f : .75f : l.phase == 1 ? .3f : .85f);
      }
    }
  }
  bool tight = false;  // something stands in the road here: nobody stops beside it, and who is behind it wants to be let out
  if (!narrow.empty() && !l.link)
    for (int k : {a.plan[0], l.left, l.right}) tight |= k >= 0 && narrowIn(k, a.s - 25) < 85;
  if (tight && a.halt != H_NONE) a.halt = H_NONE, a.haltLane = -1, a.latT = 0;
  // lanes: past somebody slow, out of a stuck queue, or simply where there is more room
  if (!l.link && a.mindT <= 0 && a.halt == H_NONE && end > 15 && a.s > 6 && a.way <= 0 && (l.left >= 0 || l.right >= 0) && fabsf(a.lat - a.latT) < .5f) {
    const bool stuck = (a.foe >= 0 && (a.foe >= 1000 || ag[a.foe].halt != H_NONE)) || (tight && narrowIn(a.plan[0], a.s) < 70);
    float g = stuck || a.wait > 4 ? .12f : a.kind == VK_BUS ? 3.f : lerp(1.5f, .5f, a.rude);
    int x = r.chance(.5f) ? l.left : l.right, y = x == l.left ? l.right : l.left;
    if (a.kind == VK_BUS && !kerbLane(l)) x = keepLeft() ? l.left : l.right, y = -1, g = -.6f;
    if (!car && a.kind == VK_BMX) g = 9;
    if ((x < 0 || !change(i, x, g)) && (y < 0 || !change(i, y, g)) && a.wait > 3 && stuck && car && a.v < 1) {
      a.asked = a.asked > 14 ? -8 : a.asked + dt;
      const int to = x >= 0 ? x : y;
      if (a.asked > 0)
        a.askLane = to, a.sig = to == l.right ? VL_RIGHT : VL_LEFT, a.sigT = 1;
      else
        a.askLane = -1;
    }
  }
  if (!real) return;
  const bool hot = a.foe >= 0 && !isWalker(a.foe) && !isFixed(a.foe) ? a.foe >= 1000 || ag[a.foe].halt != H_NONE : !isFixed(a.foe),
             him = his(a.foe);  // hot: it does some good
  if (a.v < 1 && near < 130 && a.honk < -(him ? 1.6f : 11.f) * (1.5f - a.rude) && (him || gTime - hornAt > 1.2f || gTime < hornAt) &&
      ((a.wait > (him ? 1.f : 7.f - 3 * a.rude) && r.chance(him   ? .5f
                                                            : hot ? .10f
                                                                  : .035f)) ||
       (a.quiet > 0 && a.foe >= 0 && a.foe < 1000 && ag[a.foe].quiet <= 0 && ag[a.foe].v < .3f && a.rude > .5f && r.chance(.06f)))) {
    blow(a, him ? .55f : .42f);
    if (him && near < 16 && car && r.chance(.3f)) noiseAt(SX_SHOUT, a.p + vec3{0, 1, 0}, .5f, a.gen & 1 ? 1.6f : 1);
  }
  if (a.want < -5 && a.v > 4 && a.honk < -1 && r.chance(.1f)) {
    blow(a, .5f);
    if (a.v > 8 && near < 60 && car) noiseAt(SX_SKID, a.p, .25f, 1.1f);
  }
  if (!l.link && a.wait > 9 && end > 8 && l.next.size() > 1 && r.chance(.2f)) extend(a, 0);
  // no way round from here: back up a little, and so does the queue behind if it has to
  a.push -= dt;
  const bool front = a.push > 0, around = gLevel.on && a.wait > 5 + (float)(i % 4) && circle(i, a.foe),
             ring = around || (a.wait > 5 && a.foe >= 0 && a.foe < 1000 && ag[a.foe].foe == i && a.gen > ag[a.foe].gen);
  const bool stands = isFixed(a.foe) || (front && !fixed.empty());  // it will never move by itself: bicycles make room too, and every bit counts
  if (a.v < .05f && (car || stands || around) && a.back_ <= 0 && (!l.link || fabsf(a.lat) < 2.5f) &&
      ((a.wait > 3 && a.age - a.lastBack > 3 && std::min(a.cd[0], a.cd[2]) < swing(a) - 1 && a.foe >= 0 &&
        ((a.foe >= 1000 && !isTram(a.foe) && !(a.foe >= 2000 && a.foe - 2000 < NPC_ALL && life.npc[a.foe - 2000].sp > .3f)) || (a.foe < 1000 && ag[a.foe].halt == H_GOODS) ||
         ring)) ||
       front)) {  // people who walk past are waited for
    int who = -1;
    const float room = std::min(l.link || a.back[0] >= 0 ? 12 : a.s - 5, space(a, i, -1, &who)) - .6f,
                need = front ? 3.f : swing(a) - std::min(a.cd[0], a.cd[2]);
    if (room < need && who >= 0 && who < 1000) ag[who].push = .8f;
    if (room > std::min(need, stands ? .3f : 1.f)) a.back_ = std::min(need, room), a.lastBack = a.age, a.push = 0;
  }
}

