// ============================================================================
//  15. REPLAY + CAMERA
//     Every simulation tick is recorded. Z turns the last trick into a short
//     edit: the run is split into beats, each beat gets the clearest of many
//     planned camera moves, and time ramps in and out of slow motion.
// ============================================================================

static vec3 rightOf(vec3 d) { return {-d.z, 0, d.x}; }

// ---- something worth seeing again ----
enum BeatKind { BT_LEAP, BT_HIT, BT_MISS, BT_SLIDE, BT_BOOM, BT_THROWN, BT_FALL, BT_SPLASH, BT_RIDE };
struct Beat {
  int kind;
  long a, t, b;
  float mag = 0;
  vec3 p;
  int veh = -1, with = -1;
};  // a..b: recorded ticks it lasts, t: the instant that matters; p: where; veh: the vehicle it is about, -1 the player with whatever he rides; with: the other
    // vehicle
struct Moment {
  int id = 0;
  float worth = 0;
  std::string title, tag;
  bool bad = false, trick = false;
  TrickRec rec;
  std::vector<Beat> beat;
  long t1 = 0;
};  // trick: scored by the skateboard's combo, rec says when; tag: what it was worth, in words

// With nothing special on tape, the last few seconds will do, if he went anywhere.
static Moment lastSeconds() {
  Moment m;
  const long b = recd.count - 2, a = std::max(recd.oldest() + 40, b - 780);
  if (b - a < 200 || len(recd.head(b).pos - recd.head(a).pos) < 9) return m;
  m.id = -(int)(b / 240) - 2;
  m.title = hero.riding() ? VEH[cars.v[hero.veh].kind].name : hero.mode == PM_BOARD ? "ROLLING" : "ON FOOT";
  m.tag = "LAST 6 SECONDS";
  m.t1 = b;
  m.beat.push_back({BT_RIDE, a, (a + b) / 2, b, 0, hero.p, -1, -1});
  return m;
}

// Values planned every few ticks and read back through a cubic B-spline, so camera moves never show a corner.
struct Curve {
  static const int STEP = 6;
  double t0 = 0;
  std::vector<vec3> v;
  vec3 k(int i) const { return v[std::max(0, std::min(i, (int)v.size() - 1))]; }
  vec3 at(double t) const {
    double x = (t - t0) / STEP;
    int i = (int)floor(x);
    float f = (float)(x - i), g = 1 - f;
    return (k(i - 1) * (g * g * g) + k(i) * (3 * f * f * f - 6 * f * f + 4) + k(i + 1) * (3 * g * g * g - 6 * g * g + 4) + k(i + 2) * (f * f * f)) / 6.f;
  }
  void soften(int r, int passes) {
    while (passes--) {
      std::vector<vec3> o = v;
      for (int i = 0; i < (int)v.size(); i++) {
        vec3 s;
        for (int j = -r; j <= r; j++) s += o[std::max(0, std::min(i + j, (int)o.size() - 1))];
        v[i] = s / (2.f * r + 1);
      }
    }
  }
};

// Whom the cameras follow: the player and whatever he rides, one vehicle, or a place.
struct Star {
  int veh = -1;
  vec3 at, dir{1, 0, 0};
  float k = 1;
  int sub = -3;
};  // veh: -1 the player, -2 a place; sub: whoever draws the eye away from that place
struct Body {
  vec3 c, v;
  float k, rest;
  int veh;
};  // middle, speed, size (1: a man on a board), height of the middle above the ground at rest, vehicle slot or -1
static Body bodyAt(const Star &w, long i) {
  if (w.veh == -2) {
    vec3 c = w.at;
    if (w.sub > -2) {
      vec3 d = bodyAt({w.sub, w.at}, i).c - w.at;
      float L = len(d);
      if (L < 25) c += d * (std::min(L, 4.5f) / (L + .01f) * .6f);
    }
    return {c, w.dir, w.k, 1, -1};
  }
  const Snap &s = recd.head(i);
  int id = w.veh >= 0 ? w.veh : s.mode == PM_CAR || s.mode == PM_BIKE ? s.veh : -1;
  if (id >= 0 && recd.veh(i, id).kind >= 0) {
    const VehS &o = recd.veh(i, id), &p = recd.veh(i - 4, id), &n = recd.veh(i + 4, id);
    const VehSpec &q = VEH[o.kind];
    bool car = q.cls == VC_CAR;
    float h = car ? q.cy : .80f;
    vec3 v;
    if (p.gen == o.gen && n.gen == o.gen && p.kind >= 0 && n.kind >= 0) v = (n.p - p.p) * 15.f;
    vec3 m = o.p + qrot(o.q, {0, h, 0});
    m.y = std::max(m.y, waterY(m.x, m.z) + .35f);
    return {m, v, car ? .75f + q.half.x * .62f : q.cls == VC_MOTO ? 1.4f : 1.2f, h, id};
  }
  if (w.veh >= 0) return {w.at, {0, 0, 0}, 2.2f, .8f, -1};
  bool rides = s.mode == PM_BOARD && !(s.flags & SNF_BAIL);
  return {rides ? (s.sk.j[J_HEAD] + vec3{0, .1f, 0} + s.boardP) * .5f : s.sk.j[J_PELVIS] + vec3{0, .1f, 0}, s.flags & SNF_BAIL ? s.vel * .05f : s.vel, 1, .9f,
          -1};
}
// Somebody's recorded path, smoothed: middle of the body, direction of travel, ground below and size.
struct Motion {
  Star who;
  Curve body, dir, floor, size, calm;
  double a = 0, b = 0;  // calm: the path as a helicopter would fly it
  void build(double a_, double b_, const Star &w) {
    who = w;
    a = a_;
    b = b_;
    body.t0 = dir.t0 = floor.t0 = size.t0 = a;
    body.v.clear();
    dir.v.clear();
    floor.v.clear();
    size.v.clear();
    vec3 l = w.veh == -2 ? norm(flat(w.dir)) : yawDir(recd.head((long)a).heading), d = l;
    float big = 1;
    bool found = false;
    for (double t = a; t <= b + Curve::STEP; t += Curve::STEP) {
      Body p = bodyAt(w, (long)std::min(t, b));
      vec3 f = flat(p.v);
      body.v.push_back(p.c);
      if (len(f) > .8f)
        d = f;
      else
        d = norm(d) * .05f;
      if (!found && len(f) > .8f) {
        found = true;
        l = norm(f);
      }
      dir.v.push_back(d);
      floor.v.push_back({0, W.ground(p.c.x, p.c.z, p.c.y).y, 0});
      size.v.push_back({p.k, p.rest, 0});
      big = std::max(big, p.k);
    }
    body.soften(big > 1.1f ? 1 : 2, big > 1.1f ? 1 : 2);
    dir.soften(6, 2);
    floor.soften(3, 2);
    size.soften(3, 1);
    calm = body;
    calm.soften(9, 3);
    for (auto &q : dir.v) {
      if (len(q) > .02f) l = norm(q);
      q = l;
    }
  }
  vec3 dirAt(double t) const { return norm(dir.at(t)); }
  float k(double t) const { return size.at(t).x; }
};

