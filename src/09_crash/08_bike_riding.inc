// ---- two wheels --------------------------------------------------------------
// Motorcycles and the BMX. On the ground a bike is a sprung body on two rolling wheels that steers by leaning; in the air it is heading, pitch and lean about
// its centre of mass; quarter pipes, rails and walls have their own ways of moving; once it has thrown its rider it is a rigid body like any other.

// Scoring lives with the other tricks in the stunts module, which comes later in the file.
static void bikeTrick(const std::string &name, float pts, bool fresh = true);  // adds a trick to the running combo; one that is not fresh adds no multiplier
static bool bikeAgain(int rail);
static void bikeDown();
static void bikeHold(float ptsPerSec, float dt);  // keeps the combo alive and growing: wheelies, grinds, burnouts
static void bikeCue(int ev);                      // marks the replay: 0 take-off, 1 trick, 2 grind or wheelie, 3 landing, 5 end of a grind. See TrickRec
static void bikeLand(bool clean);
static void bikeBail(const char *why);
static void bikeNote(const char *s);  // a small message that scores nothing

static const float BG = 11.2f;  // gravity, the same as the skateboard's
enum BikeMode { BM_ROLL, BM_QUARTER, BM_AIR, BM_GRIND, BM_WALL, BM_TUMBLE };
enum BikePose { BZ_NONE, BZ_SUPERMAN, BZ_CANCAN, BZ_NOHAND, BZ_NOFOOT, BZ_XUP, BZ_HEEL, BZ_NACNAC, BZ_CLIFF, BZ_LAZY, BZ_TABLE, BZ_BARSPIN, BZ_WHIP };
struct BikeTune {
  float lean, leanK, steer, accel, turn, balance, spin, flip, wall, drop;
};  // steepest lean, how fast it leans, steering lock, best acceleration, cornering bonus, wheelie angle, air spin and flip speed, wall and landing speeds that
    // throw the rider
static const BikeTune BTUNE[4] = {{.98f, 7.5f, .50f, 8.8f, 1.45f, .74f, 2.4f, 5.4f, 9.0f, 14.5f},
                                  {.72f, 5.5f, .46f, 5.6f, 1.30f, .60f, 1.4f, 4.0f, 9.0f, 12.0f},
                                  {.78f, 8.0f, .62f, 3.8f, 1.35f, .66f, 1.9f, 4.8f, 8.0f, 11.5f},
                                  {.60f, 10.0f, .72f, 3.6f, 1.25f, .62f, 7.4f, 8.4f, 6.8f, 13.0f}};

struct Bike {
  uint32_t gen = 0;
  int mode = BM_ROLL, man = 0;
  float yaw = 0, th = 0, ln = 0, yawV = 0, thV = 0, lnV = 0, bank = 0, s = 0, vl = 0, vy = 0, comp[2] = {}, off = 0,
        crouch = 0;  // man: 1 wheelie or manual, -1 stoppie or nose manual. th nose up, ln right side down; s forward and vl rightward speed over the ground
  float mBal = 0, mBalV = 0, mT = 0, dist = 0, airT = 0, tl = .5f, slope = 0, th0 = 0, turn = 0, rev = 0, slip = 0, skidT = 0, burn = 0, scrape = 0, rest = 0,
        restill = 0, landT = 9, slideD = 0;
  bool wOld = false, sOld = false, manKey = false, popped = false,
       slid = false;  // tl: seconds until touchdown; slope: pitch of the ground there; rev: rest of a half turn out of a backward landing
  bool railNear = false, vert = false;
  int vq = -1;
  vec3 vp;
  float psi = 0, psiV = 0, chi = 0, vu = 0;
  quat q0;
  float blend = 1;  // over a quarter pipe: path point, turn about the ramp's normal, flip. q0, blend: eases out of the last pose
  int rail = -1, gType = 0, lastRail = -1;
  float gs = 0, gv = 0, gT = 0, bal = 0, balV = 0, gSide = 1, noGrind = 0;
  vec3 snap;  // on a rail
  vec3 wn;
  float wallT = 0;
  float barGo = 0, whipGo = 0, barAsk = 0, whipAsk = 0, still = 0;
  int barN = 0, whipN = 0, hold = 0;
  float holdT = 0;
  bool named = false;
  float ex[BX_N] = {}, crank = 0;
  int pose = 0;
  vec3 lastP, lastV, lastW, fling;
  int over = -1;
  quat lastQ;  // fling: how fast the rider leaves the bike when he is thrown; he keeps most of his speed when it stops dead. over: the car he goes over, or -1
  float railYaw = 0, railLean = 0, sleep = 0, cam = 0;
};
static Bike gBikes[VEH_MAX];

// Turns the player's keys into controls. Call once per tick for the bike being ridden.
static VehCtl bikeCtl(const Input &in, const Vehicle &c) {
  VehCtl k;
  bool w = in.down[K_UP], s = in.down[K_DOWN];
  float sp = c.speed();
  k.thr = w ? 1.f : 0;
  if (s) {
    if (sp > .8f || w)
      k.brk = c.s().cls == VC_BICYCLE && gBikes[c.id].man > 0 ? 0 : 1;
    else
      k.thr = -.6f;
  }
  k.steer = (in.down[K_RIGHT] ? 1.f : 0) - (in.down[K_LEFT] ? 1.f : 0);
  k.horn = in.down[K_HORN];
  k.lean = in.down[K_MANUAL] || in.down[K_X] ? 1.f : 0;
  if (c.s().cls == VC_BICYCLE)
    k.jump = in.down[K_OLLIE];
  else
    k.hand = in.down[K_OLLIE];
  gSeat->bikeKeys.in = in;
  gSeat->bikeKeys.id = c.id;
  return k;
}

struct WheelHit {
  float lift;
  vec3 n;
  int id, surf;
};                                                       // lift: how far the wheel has to rise to clear the ground, negative in the air
static WheelHit wheelProbe(vec3 hub, vec3 f, float R) {  // a wheel is round, so kerbs and stairs lift it before the axle gets there
  static const float A[] = {0, .45f, -.45f, .9f, -.9f, 1.25f, -1.25f};
  WheelHit o{-1e9f, {0, 1, 0}, -1, 0};
  for (float a : A) {
    vec3 p = hub + f * (R * sinf(a));
    Ground g = W.ground(p.x, p.z, hub.y + .04f);
    float l = g.y - (hub.y - R * cosf(a));
    if (l > o.lift) o = {l, g.n, g.id, g.surf};
  }
  return o;
}
static float bikeGrip(int surf) {
  float k = surf == SF_GRASS ? .62f : surf == SF_DIRT ? .72f : surf == SF_METAL ? .85f : 1.f;
  return k * (1 - .28f * gEnv.wet * (surf == SF_WOOD ? 1.3f : 1));
}
static bool bikeNear(const Vehicle &c) { return len(c.p - gSeat->hero.p) < 70; }  // close enough to hear and to see smoke
static void bikeSfx(const Vehicle &c, int s, float vol, float pitch = 1) { snd.at(s, c.p, vol, pitch); }
static float trackYaw(const Bike &b, vec3 v) { return len(flat(v)) > .6f ? atan2f(v.z, v.x) : b.yaw; }

// True when a change of speed this large takes the rider off. Whoever hits a bike only has to change its v; the next tick throws the rider and raises EV_BAIL.
static bool bikeThrows(const Vehicle &c, vec3 dv) { return len(dv) > (c.s().cls == VC_BICYCLE ? 3.2f : 4.5f); }
struct RailAt {
  int i;
  float s;
  vec3 p, d;
};                // a place on a rail: which one, how far along, where, and which way it runs
struct BikeSim {  // one tick of one bike
  Vehicle &c;
  Bike &b;
  const VehSpec &s;
  const BikeGeo &g;
  const BikeTune &t;
  const int k;
  const bool bmx, me;
  const float dt;
  float lost = 0;
  int over = -1;  // lost: speed that knocking things over cost this tick; over: the vehicle it hit hardest
  BikeSim(Vehicle &v, Bike &bb, float d)
      : c(v), b(bb), s(v.s()), g(BIKE[bikeIdx(v.kind)]), t(BTUNE[bikeIdx(v.kind)]), k(bikeIdx(v.kind)), bmx(k == 3), me(isPlayer(v.driver)), dt(d) {}
  bool hit(int key) const { return me && gSeat->bikeKeys.id == c.id && gSeat->bikeKeys.in.hit[key]; }
  bool down(int key) const { return me && gSeat->bikeKeys.id == c.id && gSeat->bikeKeys.in.down[key]; }
  vec3 F() const { return yawDir(b.yaw); }
  vec3 Rt() const { return {-sinf(b.yaw), 0, cosf(b.yaw)}; }
  float L() const { return s.axF - s.axR; }
  quat rot(float roll) const { return qmul(qmul(qaxis({0, 1, 0}, -b.yaw), qaxis({0, 0, 1}, b.th)), qaxis({1, 0, 0}, roll)); }
  void pose() {
    quat q = rot(b.ln + b.bank);
    b.blend = std::min(1.f, b.blend + dt * 4.5f);
    c.q = b.blend < 1 ? qlerp(b.q0, q, smooth(0, 1, b.blend)) : q;
  }
  void ease() {
    b.q0 = c.q;
    b.blend = 0;
  }

  // Falls and bumps wear a bike down but never set it on fire. One that burns already goes on burning.
  void wear(float x) {
    if (c.health > 0) c.health = std::max(.05f, c.health - x);
  }

  // ---- the rider comes off ----
  void thrown(float mag, const char *why, vec3 kick, vec3 spin) {
    if (c.driver >= 0) {
      gEvents.push(EV_BAIL, c.p + vec3{0, .8f, 0}, mag, c.id, c.driver);
      if (me) bikeBail(why);
      if (dot(b.fling, b.fling) == 0) b.fling = c.v;
    }
    c.driver = DR_NONE;
    c.in = VehCtl();
    b.mode = BM_TUMBLE;
    b.sleep = 0;
    b.man = 0;
    b.vert = false;
    b.rail = -1;
    c.v += kick;
    c.w = spin;
    for (float &e : b.ex) e = 0;
    b.pose = 0;
    b.crank = 0;
    wear(mag * .012f);
    bikeSfx(c, mag > 7 ? SX_CRASH : SX_BAIL, sat(mag / 14) * .7f + .25f);
    if (mag > 9 && k == 0) c.broken |= 1u << VP_LAMP_L;
  }
  void fall(float mag, const char *why) {
    vec3 f = F(), r = Rt();
    float sd = b.ln != 0 ? sgn(b.ln) : 1;
    thrown(mag, why, {0, .8f, 0}, f * (sd * 3.2f) + r * (sgn(b.thV) * std::min(3.f, fabsf(b.thV))) + vec3{0, -b.yawV * .4f, 0});
  }

  // Pushes the bike out of walls and other vehicles. Returns the speed it met them with, and the way out in n.
  float walls(vec3 &n, bool &jam) {
    float worst = 0;
    int met = 0;
    over = -1;
    vec3 f = F() * cosf(b.th);
    const float rad = bmx ? .22f : .28f, step = b.mode == BM_AIR ? .40f : bmx ? .24f : .37f;
    n = {0, 0, 0};
    vec3 vel = c.v;
    if (b.mode == BM_AIR && (fabsf(cosf(b.th)) < .5f || b.vert)) f = f * .3f;
    for (float x : {s.axF + s.wheelR - rad, 0.f, s.axR - s.wheelR + rad}) {
      vec3 q = c.p + f * x, q0 = q, w;
      q.y = c.p.y + x * sinf(b.th);
      if (b.mode == BM_AIR)
        q.y = std::max(q.y, c.p.y - .3f);
      else if (x != 0)
        for (float y = c.p.y, u = .16f;; u += .16f) {
          u = std::min(u, fabsf(x));
          Ground gr = W.ground(c.p.x + f.x * sgn(x) * u, c.p.z + f.z * sgn(x) * u, y + step);
          y = std::max(y - .16f, gr.y);
          if (u >= fabsf(x)) {
            q.y = std::max(q.y, y);
            break;
          }
        }  // stairs are climbed one at a time
      vec3 q1 = q;
      int who = -1;
      if (b.mode != BM_QUARTER && W.collide(q, rad, step, 1.35f, w, -1, &who)) {
        float vn = -dot(vel, w);
        int pi = W.sol[who].prop;
        if (pi >= 0 && gives(W.props[pi].kind, vn, s.mass)) {
          topple(pi, q + w * -rad + vec3{0, .5f, 0}, w, vn, vel, c.driver);
          float m = PROPS[W.props[pi].kind].mass;
          lost += vn * m / (m + s.mass);
        } else {
          vec3 d = flat(q - q1);
          c.p += d;
          if (vn > worst) {
            worst = vn;
            over = -1;
          }
          n += w;
          met++;
        }
      }
      for (auto &o : cars.v) {
        if (!o.on || o.id == c.id || fabsf(o.p.x - q0.x) > 7 || fabsf(o.p.z - q0.z) > 7) continue;
        const VehSpec &e = o.s();
        vec3 l = o.local(c.p + f * x + vec3{0, .4f, 0});
        if (l.y > e.cy + e.half.y * (o.s().cls == VC_CAR ? .85f : 1.f) || l.y < -1) continue;
        float dx = e.half.x + rad - fabsf(l.x), dz = e.half.z + rad - fabsf(l.z);
        if (dx <= 0 || dz <= 0) continue;
        vec3 w2 = dx < dz ? o.dir({sgn(l.x), 0, 0}) : o.dir({0, 0, sgn(l.z)});
        c.p += flat(w2) * std::min(dx, dz);
        float vn = -dot(vel - o.v, w2);
        if (vn > 0) {
          if (vn > worst) {
            worst = vn;
            over = o.id;
          }
          if (vn > 3 && c.driver >= 0) gEvents.push(EV_CRASH, q0, vn, o.id, c.driver);
          if (vn > 4 && e.cls == VC_CAR) {
            if (o.mode == VM_RAIL) {
              o.lane = -1;
              o.in = VehCtl();
              o.in.brk = 1;
            }
            o.mode = VM_SIM;
            o.idle = 0;
            vec3 at = q0 + vec3{0, .6f, 0} - w2 * rad;
            cars.hurt(o.id, at, -w2, std::min(.36f, vn * .0155f * std::min(1.f, .35f + s.mass / 260)), c.driver);
            o.w.y += dot(cross(at - o.p, w2 * -vn), vec3{0, 1, 0}) * s.mass / (e.mass * e.half.x * e.half.x * .6f);
          }
          if (o.mode == VM_SIM) o.v -= w2 * (vn * std::min(.6f, s.mass / e.mass));
        }
        n += w2;
      }
    }
    jam = met > 1 && len(n) < .7f;
    if (len(n) > .01f) n = norm(flat(n));
    return worst;  // jam: pushed from both ends at once
  }
  // A glancing blow is steered along, and he holds on through a harder one of those; a square one stops the bike or throws the rider.
  bool bump(vec3 &vel) {
    kickCones(c.p, c.v, c.driver);
    vec3 n;
    bool jam = false;
    lost = 0;
    float hit = walls(n, jam);
    if (lost > 0) {
      float v = len(vel);
      vel *= std::max(0.f, 1 - lost * 1.2f / std::max(v, 1.f));
      wear(lost * .006f);
      if (lost > t.wall * .6f && c.driver >= 0) {
        c.v = vel;
        thrown(lost, "Slammed!", {0, 2.4f, 0}, Rt() * -3.f);
        return true;
      }
    }
    if (jam) vel *= expf(-14 * dt);
    if (len(n) < .5f) return false;
    float vn = dot(vel, n);
    if (vn < 0) vel -= n * (vn * 1.12f);
    if (hit <= 1.2f) return false;
    bikeSfx(c, hit > 4 ? SX_CRASH : SX_THUD, sat(hit / 12) * .8f + .1f);
    if (hit > 2.5f) {
      fx.sparks(c.p + n * -.4f + vec3{0, .5f, 0}, vel, (int)hit);
      if (c.driver >= 0) gEvents.push(EV_CRASH, c.p, hit, c.id, c.driver);
      wear(hit * .006f);
    }
    if (hit > t.wall * (1 + .55f * sat(1 - hit / (len(b.lastV) * .6f + .1f))) && c.driver >= 0) {
      c.v = vel;
      b.fling = b.lastV * .72f + n * .6f;
      b.over = over;
      vec3 up{0, 2.2f + hit * .10f, 0};
      thrown(hit, "Slammed!", up, cross(vec3{0, 1, 0}, n) * -(hit * .35f) + vec3{0, sgn(cross(n, vel).y) * 2, 0});
      return true;
    }
    float a = atan2f(vel.z, vel.x), d = wrapPi(a - b.yaw);
    if (len(flat(vel)) > 1.5f && fabsf(d) < 1.2f) b.yaw += d * .5f;
    return false;
  }

  // ---- taking off ----
  void toAir(bool pop) {
    b.mode = BM_AIR;
    b.airT = 0;
    b.vert = false;
    b.popped = pop;
    b.th0 = b.th;
    b.turn = 0;
    b.wOld = down(K_UP);
    b.sOld = down(K_DOWN);
    b.man = 0;
    b.barN = b.whipN = 0;
    b.yawV *= pop ? .3f : .15f;
    b.off = 0;
    b.rev = 0;
    b.ex[BX_BACK] *= .5f;
    if (me && (pop || c.v.y > 1.6f)) bikeCue(0);
    predict();
  }
  void hop(float ch) {
    float up = 2.9f + 2.4f * ch;
    c.v = F() * b.s + Rt() * b.vl + vec3{0, std::max(b.vy, 0.f) * .55f + up, 0};
    b.thV = 1.7f;
    toAir(true);
    b.crouch = 0;
    bikeSfx(c, SX_POP, .4f + .3f * ch, .8f);
  }
  void predict() {  // where and when the wheels come down
    vec3 p = c.p, v = c.v;
    const float h = .05f;
    b.tl = 3;
    b.slope = 0;
    b.railNear = false;
    RailAt ra;
    for (int i = 0; i < 60; i++) {
      vec3 q = p + v * h;
      if (me && bmx && v.y < 1 && i < 16 && !b.railNear) b.railNear = findRail(p, .9f, -.3f, .35f, ra);
      v.y -= BG * h;
      Ground gr = W.ground(q.x, q.z, std::max(p.y, q.y) + .3f);
      if (q.y <= gr.y && v.y < 0) {
        b.tl = i * h;
        vec3 f = F();
        b.slope = clampf(atan2f(-dot(gr.n, f), gr.n.y), -.8f, .8f);
        return;
      }
      p = q;
    }
  }

  // ---- both wheels (or one) on the road ----
  void roll() {
    const float ax[2] = {s.axF, s.axR}, tr[2] = {g.susF, g.susR}, R = s.wheelR, k2 = -s.axF * s.axR * (bmx ? 1.15f : 1.f), h = s.cgY;
    float ct = cosf(b.th), st = sinf(b.th), sumN = 0, tq = 0, push = 0;
    vec3 f = F(), r = Rt();
    WheelHit w[2];
    bool on[2];
    float mu = 0;
    for (int i = 0; i < 2; i++) {
      float hy = R - BIKE_SAG * tr[i], X = ax[i] * ct - hy * st;
      vec3 hub = c.p + f * X;
      hub.y = c.p.y + ax[i] * st + hy * ct;
      w[i] = wheelProbe(hub, f, R);
      float comp = std::max(0.f, w[i].lift), share = (i ? s.axF : -s.axR) / L(), sag = BIKE_SAG * tr[i], cv = clampf((comp - b.comp[i]) / dt, -5, 5);
      on[i] = comp > 0;
      float N = on[i] ? std::max(0.f, share * (BG / sag * comp + (cv < 0 ? 2.0f : 1.0f) * sqrtf(BG / sag) * cv) +
                                          std::max(0.f, comp - tr[i]) * (cv < 0 ? 300 : 1500) * share)
                      : 0;
      b.comp[i] = comp;
      // the rider shifts his weight, so a bump alone never tips the bike over
      float arm = X + h * st;
      if (!b.man && c.driver >= 0) arm = i ? std::min(arm, -.10f) : std::max(arm, .10f);
      float rn = 1 + arm * arm / k2;
      if (comp > tr[i] + .03f) {
        float e = comp - tr[i] - .03f;
        c.p.y += e / rn;
        b.th += e * arm / k2 / rn;
        float vn = b.vy + b.thV * arm;
        if (vn < 0) {
          float dv = -vn / rn;
          b.vy += dv;
          b.thV += dv * arm / k2;
        }
        b.comp[i] = tr[i] + .03f;
      }
      sumN += N;
      tq += N * arm / k2;
      float nf = dot(w[i].n, f) * w[i].n.y, lo = std::min(N, BG * share * 1.2f);
      push += (lo + (N - lo) * .4f) * nf;
      mu = std::max(mu, bikeGrip(w[i].surf));
      c.contact[i ? 2 : 0] = on[i];
    }
    bool gr = on[0] || on[1];
    if (!gr) mu = 0;
    b.vy = std::min(b.vy + (sumN - BG) * dt, .5f * fabsf(b.s) + 1.2f);
    if ((b.landT += dt) < .22f && w[0].n.y > .97f && w[1].n.y > .97f && gr) b.vy = std::min(b.vy, .7f);  // the rider soaks up a landing
    // engine, brakes and drag
    const VehCtl &in = c.in;
    float sp = b.s, asp = fabsf(sp), a = 0, dec = 0;
    bool drive = on[1] && c.driver >= 0;
    if (drive && in.thr > 0) {
      a = std::min(s.power * 1000 / s.mass / std::max(asp, bmx ? 3.f : 5.f), t.accel) * in.thr * std::min(1.f, mu * 1.1f);
      if (sp > s.vmax) a = 0;
      if (b.man > 0) a *= .45f;
    } else if (drive && in.thr < 0 && sp > -1.6f)
      a = sp > .3f ? 0 : -2.5f;
    bool burn = !bmx && c.driver >= 0 && in.thr > .5f && (in.brk > .3f || in.hand) && asp < 2.2f && on[1];
    if (burn) {
      a = 0;
      sp = damp(sp, .4f, 6, dt);
    }
    dec += (bmx ? .18f : in.thr > 0 ? .1f : .9f) + (s.power * 1000 / s.mass / (s.vmax * s.vmax * s.vmax)) * asp * asp;
    if (!burn)
      dec += (in.thr < 0 && sp > .3f ? .5f * s.brake * BG : 0) +
             in.brk * s.brake * BG * mu *
                 (b.man < 0   ? .55f
                  : b.man > 0 ? .30f
                              : .92f) +
             (in.hand ? .42f * BG * mu : 0);
    if (c.driver < 0) dec += 2.5f;
    if (!gr) dec = 0;
    sp += (a + push) * dt;
    float cut = std::min(fabsf(sp), dec * dt);
    if (!(burn && fabsf(sp) < .5f)) sp -= sgn(sp) * cut;
    if (gr) b.slope = 0;
    bool still = fabsf(sp) < .30f && in.thr == 0 && fabsf(push) < 5;
    if (still) sp = 0, b.vl *= .8f;
    // lean first, then the turn follows
    float dir = sgn(sp), lock = tanf(t.steer), gl = BG * t.turn, lim = std::min(t.lean * std::min(1.f, .45f + .55f * mu), atanf(sp * sp * lock / (L() * gl)));
    float want = in.steer * lim * dir;
    if (in.hand && asp > 4) want *= .8f;
    if (c.driver < 0) want = 0;
    if (b.man) want *= .55f;
    want -= b.slip * .25f;
    b.lnV += (t.leanK * t.leanK * (want - b.ln) - 1.7f * t.leanK * b.lnV) * dt;
    b.ln += b.lnV * dt;
    float om = gl * tanf(b.ln) / std::max(asp, .6f) * dir, cap = asp * lock / L() * 1.1f;
    om = clampf(om, -cap, cap) * (1 + .22f * in.brk * sat(asp / 8 - .3f));
    if (!on[0] && !b.man) om *= .3f;
    if (!gr) om = b.yawV;
    // tyres: enough grip for any lean, unless the rear is locked or spinning; a slide settles at an angle that can be held
    bool lock2 = gr && asp > 3 && in.hand && !b.man;
    b.slid = lock2;
    if (lock2) {
      float k3 = in.steer * b.slip < 0 ? 1 - sat((fabsf(b.slip) - .45f) / .45f) : 1.f;
      om = om * k3 + (in.steer * 1.5f * sat(asp / 9) + b.ln * .4f) * k3;
    }
    if (burn) {
      om += in.steer * 2.3f;
      b.burn += dt;
    } else
      b.burn = 0;
    if (b.rev != 0) {
      float d = sgn(b.rev) * std::min(fabsf(b.rev), 8.5f * dt);
      b.rev -= d;
      om = d / dt;
    }
    b.yaw += om * dt;
    b.yawV = om;
    f = F();
    r = Rt();
    {
      float ca = cosf(om * dt), sa = sinf(om * dt), s2 = sp * ca + b.vl * sa, l2 = b.vl * ca - sp * sa;
      sp = s2;
      b.vl = l2;
    }
    b.slip = asp > 1.5f ? atan2f(b.vl, std::max(fabsf(sp), .1f)) : 0;
    if (gr) {
      float grip = b.rev != 0 ? .06f : lock2 ? .62f : fabsf(b.slip) > .25f ? .95f : 3.2f;
      float d = std::min(fabsf(b.vl), grip * s.grip * mu * BG * dt);
      b.vl -= sgn(b.vl) * d;
      if (!lock2 && b.rev == 0 && fabsf(b.slip) > .06f) {
        float al = b.slip * 3.4f * dt;
        b.yaw += al;
      }
    }
    if (gr && b.rev == 0 && c.driver >= 0 && fabsf(b.slip) > (bmx ? 1.0f : .72f) && len(vec2{sp, b.vl}) > (bmx ? 5.f : 9.f)) {
      c.v = f * sp + r * b.vl + vec3{0, b.vy, 0};
      float sl = b.slip;
      if (!lock2 && fabsf(sl) < 1.15f && !bmx && fabsf(sl) > .86f && len(c.v) > 14) {
        thrown(len(c.v), "High side!", {0, 3.4f, 0}, f * (sgn(sl) * -6.5f) + vec3{0, -sgn(sl) * 2, 0});
        return;
      }
      if (fabsf(sl) > 1.1f) {
        thrown(len(c.v) * .7f, "Low side!", {0, .3f, 0}, f * (sgn(sl) * 4.f));
        return;
      }
    }
    // wheelies and stoppies are a balancing act, like manuals on the board
    balance(sp, on);
    if (b.mode != BM_ROLL) return;
    if (!b.man) {
      float ac = (a - (gr && !still ? dec : 0) * dir);
      b.thV += (tq + ac * h / k2 * (bmx ? .10f : .16f)) * dt;
      if (on[1] && !on[0] && b.th > b.slope + .10f) b.thV -= (bmx ? 13.f : 8.f) * dt;
      if (on[0] && !on[1] && b.th < -.10f) b.thV += (bmx ? 13.f : 8.f) * dt;
    }
    if (!b.man && b.th > .8f) {
      b.thV -= (b.th - .8f) * 90 * dt;
      b.thV *= expf(-9 * dt);
    }
    b.thV *= expf(-(gr ? 1.6f : .1f) * dt);
    // the body moves about its centre of mass
    float cy = c.p.y + h * cosf(b.th) + b.vy * dt, st0 = sinf(b.th);
    b.th += clampf(b.thV, -12, 12) * dt;
    c.p.y = cy - h * cosf(b.th);
    c.p += f * (h * (sinf(b.th) - st0));
    b.th = clampf(b.th, -1.5f, 1.6f);
    b.s = sp;
    c.v = f * sp + r * b.vl + vec3{0, b.vy, 0};
    c.p += flat(c.v) * dt;
    b.bank = damp(b.bank, clampf(-dot((w[0].n + w[1].n) * .5f, r), -.6f, .6f) * -.55f * (gr ? 1.f : 0.f), 8, dt);
    if (bump(c.v)) return;
    b.s = dot(c.v, F());
    b.vl = dot(c.v, Rt());
    if (c.driver >= 0 && fabsf(b.th) > 1.45f) {
      fall(5, b.th > 0 ? "Looped it!" : "Over the bars!");
      return;
    }
    if (gr) {
      b.off = 0;
      Ground deep = W.ground(c.p.x, c.p.z, c.p.y + .5f);
      if (deep.y > c.p.y + .20f && !b.man) c.p.y = deep.y - .02f;
    } else if ((b.off += dt) > (b.vy > 1 ? .02f : .05f)) {
      toAir(false);
      return;
    }
    rollExtras(burn, lock2, w[1].surf, on);
    if (b.mode == BM_ROLL) quarterEntry(w);
  }
  void balance(float &sp, const bool *on) {
    bool key = c.in.lean > .5f && c.driver >= 0;
    if (!key) b.manKey = false;
    float asp = fabsf(sp);
    if (key && !b.manKey && !b.man && on[1] && sp > (bmx ? 1.5f : 2.5f) && b.rev == 0) {
      b.manKey = true;
      b.man = c.in.brk > .5f ? -1 : 1;
      b.mT = b.dist = 0;
      b.mBal = 0;
      b.mBalV = 0;
      b.wOld = down(K_UP);
      b.sOld = down(K_DOWN);
      if (me) {
        bikeCue(2);
        bikeTrick(bmx ? (b.man > 0 ? "Manual" : "Nose Manual") : b.man > 0 ? "Wheelie" : "Stoppie", bmx ? 80 : 100);
      }
    }
    if (!b.man) return;
    b.mT += dt;
    b.dist += asp * dt;
    b.wOld = b.wOld && down(K_UP);
    b.sOld = b.sOld && down(K_DOWN);
    float in_ = me ? (down(K_UP) && !b.wOld ? 1.f : 0) - (down(K_DOWN) && !b.sOld ? 1.f : 0) : -b.mBal * 2;
    if (bmx && me) in_ = -in_;
    if (b.man < 0)
      in_ = down(K_UP)                ? -1.f
            : down(K_DOWN) && !b.sOld ? 1.f
                                      : 0;  // gas lifts a motorcycle's front wheel and the brake drops it; on the BMX the rider leans back and forward
    float hard = .9f + b.mT * .16f, drift = sinf(b.mT * 2.1f + c.gen) * .5f + sinf(b.mT * 3.7f + 1) * .35f;
    b.mBalV = damp(b.mBalV, (b.mBal * 1.5f + drift * .55f) * hard, 6, dt);
    b.mBal += (b.mBalV + in_ * 2.2f) * dt;
    if (b.mT < .35f) b.mBal *= .97f;
    float target = b.man > 0 ? t.balance + b.mBal * .36f : -(bmx ? .48f : .56f) - b.mBal * .34f;
    b.thV += (62 * (target - b.th) - 14.5f * b.thV) * dt;
    if (b.man < 0 && !bmx) sp -= std::min(sp, 2.6f * dt);
    if (me) bikeHold(bmx ? 110 : 60 + asp * 7, dt);
    bool lost = b.mBal < -1, over = b.mBal > 1;
    if (over) {
      b.thV = b.man > 0 ? 3.5f : -3.5f;
      c.v = F() * sp + vec3{0, 1, 0};
      b.s = sp;
      thrown(3 + asp * .5f, b.man > 0 ? "Looped it!" : "Over the bars!", F() * (b.man > 0 ? -.5f : 1.f), Rt() * b.thV * 1.2f);
      return;
    }
    if (!key || lost || asp < (b.man < 0 ? .8f : bmx ? .8f : 1.8f) || (b.man > 0 ? !on[1] : !on[0])) {
      if (b.man > 0 && !on[1] && b.mT < .3f) return;
      if (me && !bmx && b.dist > 12) bikeTrick(fmt("%s %d ft", b.man > 0 ? "Wheelie" : "Stoppie", (int)(b.dist * 3.28f)), b.dist * 4);
      if (me && lost) bikeNote("Lost it");
      b.man = 0;
    }
  }
  void rollExtras(bool burn, bool lock2, int surf, const bool *on) {
    float asp = fabsf(b.s);
    if (bmx) {
      bool h = c.in.jump && c.driver >= 0;
      if (h)
        b.crouch = std::min(1.f, b.crouch + dt / .32f);
      else if (b.crouch > 0) {
        if (on[0] || on[1]) {
          hop(b.crouch);
          return;
        }
        b.crouch = 0;
      }
    }
    b.skidT += dt;
    vec3 rear = c.p + F() * s.axR + vec3{0, .06f, 0};
    bool skid = (lock2 && asp > 3) || (fabsf(b.slip) > .22f && asp > 3) || (c.in.brk > .9f && asp > 9 && !b.man);
    if (skid && b.skidT > .34f) {
      b.skidT = 0;
      bikeSfx(c, SX_SKID, bmx ? .12f : .30f, bmx ? 1.5f : 1.1f);
    }
    if (!bmx && bikeNear(c) && (burn || (skid && surf != SF_GRASS)))
      for (int n = fx.rate(6, burn ? 55 : 34, dt); n > 0; n--)
        fx.smoke(rear, F() * (burn ? -1.6f : b.s * .2f) + vec3{0, .7f, 0}, burn ? 1.1f : .7f, .12f, burn ? 1.8f : 1.1f);
    if (surf == SF_GRASS || surf == SF_DIRT) {
      if (asp > 4 && bikeNear(c))
        for (int n = fx.rate(7, asp * 1.2f, dt); n > 0; n--) fx.burst(rear, F() * -1.f + vec3{0, 1.2f, 0}, 1, .8f, {.30f, .22f, .14f}, .7f, .035f, 2, 9, .7f);
    }
    if (burn) {
      if (b.skidT > .3f) {
        b.skidT = 0;
        bikeSfx(c, SX_SKID, .28f, 1.25f);
      }
      if (me && b.burn > .5f) {
        if (b.burn - dt <= .5f) {
          bikeCue(2);
          bikeTrick("Burnout", 100);
        }
        bikeHold(90, dt);
      }
    }
    if (lock2 && fabsf(b.slip) > .18f) {
      b.slideD += len(vec2{b.s, b.vl}) * dt;
      if (me && b.slideD > 6) {
        if (!b.named) {
          b.named = true;
          bikeCue(2);
          bikeTrick("Powerslide", 80);
        }
        bikeHold(70, dt);
      }
    } else {
      if (me && b.named && b.slideD > 14) bikeTrick(fmt("Powerslide %d ft", (int)(b.slideD * 3.28f)), b.slideD * 5);
      b.slideD = 0;
      b.named = false;
    }
    if (!bmx && asp > 7 && fabsf(b.ln) > t.lean * .93f && bikeNear(c)) {
      for (int n = fx.rate(8, 40, dt); n > 0; n--) fx.sparks(c.at({-.25f, .1f, sgn(b.ln) * .3f}), c.v, 1);
      if ((b.scrape += dt) > .25f) {
        b.scrape = 0;
        bikeSfx(c, SX_SCRAPE, .10f, 1.3f);
      }
    }  // pegs touch down
  }

