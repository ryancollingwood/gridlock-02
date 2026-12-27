// ---- particles, tyre marks and everything else that glows, smokes or splashes ----
struct Particle {
  vec3 p, v;
  float life, max, s0, s1;
  vec3 c;
  float a;
  int kind;
  float grav, drag, rot;
  float low = 2;  // a leaf looks for the ground below this height
};
struct Fx {
  enum { DROP, VAPOUR, SPARK, LEAF, JET, SHEET, FLAME, MARK, SHADE, CRUMBS };  // matches the particle shader
  std::vector<Particle> ps;
  Rng r{321};
  float acc[16] = {};
  vec4 rip[8] = {};
  int ripI = 0;  // rip: rings in the puddles: place, age, strength
  float trail = 0;
  void add(vec3 p, vec3 v, float life, float s0, float s1, vec3 c, float a, int kind, float grav, float drag = 0) {
    if (ps.size() < 5200) ps.push_back({p, v, life, life, s0, s1, c, a, kind, grav, drag, r.r(0, 6)});
  }
  void spray(vec3 p, vec3 dir, int n, float sp, vec3 c, float a, float s, int kind, float grav, float life) {
    for (int i = 0; i < n; i++)
      add(p + r.dir() * .05f, dir + r.dir() * sp * r.r(.3f, 1), life * r.r(.5f, 1), s * r.r(.6f, 1.2f), s * 1.8f, c, a, kind, grav, .8f);
  }
  void ripple(float x, float z) {
    rip[ripI & 7] = {x, z, 0, 1};
    ripI++;
  }

  // ---- effects other systems ask for ----
  // Each request goes into a log with its moment and its own random seed, so that the cinematic replay shows the same sparks again.
  enum Ask { A_BURST, A_SMOKE, A_FIRE, A_SPARKS, A_SHARDS, A_SPLASH, A_BOOM, A_FLASH, A_TYRE, A_DUST, A_EXHAUST, A_WAKE };
  struct Call {
    float t;
    int what, n, kind;
    uint32_t seed;
    vec3 a, b, c;
    float x, y, z, w, u;
  };
  static const int LOG = 16384;
  std::vector<Call> log;
  long asked = 0;
  float live = -1, shown = -1, at = 0;
  bool past = false;
  std::vector<Particle> kept;  // live: newest moment simulated; at: the moment being simulated; past: a replay is running and the live particles are kept aside
  struct Glow {
    vec3 p, c;
    float r, t, life;
  };
  std::vector<Glow> glow;  // light thrown by fire
  void ask(Ask what, vec3 a, vec3 b, float x = 0, float y = 0, float z = 0, int n = 0, vec3 c = {0, 0, 0}, float w = 0, float u = 0, int kind = 0) {
    if (past) return;
    if (log.empty()) log.resize(LOG);
    Call q{gTime, what, n, kind, (uint32_t)asked * 7919u + 17u, a, b, c, x, y, z, w, u};
    log[asked++ % LOG] = q;
    run(q);
  }
  void burst(vec3 p, vec3 dir, int n, float sp, vec3 c, float a, float s, int kind, float grav, float life) {
    ask(A_BURST, p, dir, sp, a, s, n, c, life, grav, kind);
  }
  void smoke(vec3 p, vec3 v, float size, float dark, float life) { ask(A_SMOKE, p, v, size, dark, life); }  // one puff. dark: 0 steam .. 1 burning oil
  void fire(vec3 p, vec3 v, float size, float life) { ask(A_FIRE, p, v, size, life); }                      // one tongue of flame
  void sparks(vec3 p, vec3 v, int n) { ask(A_SPARKS, p, v, 0, 0, 0, n); }
  void shards(vec3 p, vec3 v, int n) { ask(A_SHARDS, p, v, 0, 0, 0, n); }  // broken glass
  void splash(vec3 p, float power, vec3 v = {0, 0, 0}) {
    ask(A_SPLASH, p, v, power);
    for (int i = 0; i < (int)(7 * power); i++) foam(p + vec3{r.r(-1, 1), 0, r.r(-1, 1)} * (.4f + .8f * power), r.r(.3f, .7f) * (.5f + .5f * power), .30f);
  }  // v: how fast it came in
  void explode(vec3 p, float power) {
    ask(A_BOOM, p, {0, 0, 0}, power);
    mark(p, {0, 0, 0}, 0, .9f, SF_ASPHALT, 2.4f * power);
  }
  void flash(vec3 p, vec3 d) { ask(A_FLASH, p, d); }  // gun muzzle
  void tyre(vec3 p, vec3 v, float k, int surf) {
    ask(A_TYRE, p, v, k, surf == SF_GRASS || surf == SF_DIRT ? 1 : 0);
  }  // smoke off a sliding tyre, or dirt thrown up
  void dust(vec3 p, vec3 v, float k) { ask(A_DUST, p, v, k); }
  void exhaust(vec3 p, vec3 v, float k) { ask(A_EXHAUST, p, v, k); }
  void wake(vec3 p, vec3 v, float half) {
    ask(A_WAKE, p, v, half);
    vec3 d = norm(v), s{-d.z, 0, d.x};
    for (float q : {-1.f, 1.f}) foam(p + s * (q * half * r.r(.9f, 1.5f)) - d * r.r(0, 1.4f), r.r(.25f, .6f), .17f);
    foam(p - d * r.r(.6f, 2.2f) + s * (half * r.r(-.8f, .8f)), r.r(.4f, .9f), .11f);
  }                                                                                              // something ploughing through water at the surface
  void foam(vec3 p, float rad, float k) { mark(p + vec3{0, .02f, 0}, p, 0, k, SF_WATER, rad); }  // a patch of white water, gone after a few seconds
  void litter(vec3 p, float rad, float k, vec3 col) {
    if (past) return;
    mark(p, col, 0, k, SF_ASPHALT, rad);
    Mark &m = marks[(marked - 1) % MARKS];
    m.kind = 4;
    m.sb = col;
  }  // glass and bits of trim left lying where something was hit; col: its paint
  void geyser(vec3 p) {
    spout.push_back({p, gTime});
    if (spout.size() > 12) spout.erase(spout.begin());
  }  // a broken hydrant
  void run(const Call &q) {
    Rng keep = r;
    r = Rng(q.seed);
    vec3 p = q.a, v = q.b;
    float k = q.x;
    switch (q.what) {
      case A_BURST:
        spray(p, v, q.n, q.x, q.c, q.y, q.z, q.kind, q.u, q.w);
        break;
      case A_SMOKE: {
        float g = 1 - q.y * .93f;
        add(p, v, q.z, q.x * .34f, q.x, vec3{g, g * .985f, g * .96f}, lerp(.26f, .60f, q.y), VAPOUR, -.35f, .75f);
        break;
      }
      case A_FIRE:
        add(p, v, q.y, q.x * .7f, q.x * .28f, {1, .62f, .22f}, .9f, FLAME, -2.2f, .9f);
        shine(p + vec3{0, .3f, 0}, vec3{3.4f, 1.5f, .45f} * std::min(1.6f, q.x + .3f), 5 + 5 * q.x, .22f);
        break;
      case A_SPARKS: {
        float l = len(v);
        for (int i = 0; i < q.n; i++)
          add(p + r.dir() * .04f, v * r.r(.15f, .75f) + r.dir() * r.r(.6f, 2.2f + l * .22f) + vec3{0, r.r(.2f, 1.6f + l * .05f), 0}, r.r(.12f, .62f),
              r.r(.003f, .007f), .002f, {9, 5.2f, 2}, 1, SPARK, 9, .7f);
        break;
      }
      case A_SHARDS:
        for (int i = 0; i < q.n; i++)
          add(p + r.dir() * r.r(0, .25f), v * r.r(.3f, .8f) + r.dir() * r.r(.5f, 3.4f) + vec3{0, r.r(0, 1.6f), 0}, r.r(.7f, 1.6f), r.r(.006f, .017f),
              r.r(.006f, .014f), {.74f, .92f, .95f}, .92f, DROP, 9.8f, .25f);
        break;
      case A_SPLASH: {  // a crown of heavy drops, a column behind it, and mist
        const vec3 w{.88f, .94f, 1};
        float u = sqrtf(k);
        for (int i = 0; i < (int)(120 * k); i++) {
          float a = r.r(0, TAU), o = r.r(.2f, 1);
          add(p + vec3{cosf(a), 0, sinf(a)} * (o * (.5f + .6f * k)),
              vec3{cosf(a) * o * (1 + 1.5f * k), r.r(2, 6.5f) * u * (1.25f - .5f * o), sinf(a) * o * (1 + 1.5f * k)} + v * r.r(.1f, .5f), r.r(.7f, 1.6f),
              r.r(.012f, .05f), .03f, w, .75f, DROP, 9.8f, .3f);
        }
        for (int i = 0; i < (int)(26 * k); i++) {
          float a = r.r(0, TAU), o = r.r(0, 1);
          add(p + vec3{cosf(a) * o, .1f, sinf(a) * o} * (.3f + .5f * k),
              vec3{cosf(a) * o * k * 1.5f, r.r(2, 6.2f) * u, sinf(a) * o * k * 1.5f} + v * r.r(.1f, .4f), r.r(.6f, 1.3f), .22f + .10f * k, .7f + .5f * k, w,
              .34f, VAPOUR, 7, .8f);
        }
        break;
      }
      case A_BOOM: {
        for (int i = 0; i < 54; i++) {
          vec3 d = r.dir();
          d.y = fabsf(d.y) * .8f + .1f;
          add(p + d * .4f, d * (r.r(2, 11) * k), r.r(.35f, 1.05f), r.r(.6f, 1.2f) * k, r.r(1.2f, 2.4f) * k, {1, r.r(.5f, .72f), r.r(.16f, .34f)}, 1, FLAME, -2,
              2.6f);
        }
        for (int i = 0; i < 64; i++) {
          vec3 d = r.dir();
          d.y = fabsf(d.y);
          float g = r.r(.035f, .12f);
          add(p + d * .7f, d * (r.r(1, 4.6f) * k) + vec3{0, r.r(1.5f, 5.5f), 0}, r.r(2.2f, 6.0f), 1.0f * k, r.r(2.2f, 3.8f) * k, {g * 1.06f, g, g * .92f}, 1,
              VAPOUR, -.7f, 1.3f);
        }
        for (int i = 0; i < 30; i++) {
          float a = r.r(0, TAU);
          add({p.x + cosf(a), p.y - .5f, p.z + sinf(a)}, {cosf(a) * r.r(5, 12) * k, r.r(.2f, 1.2f), sinf(a) * r.r(5, 12) * k}, r.r(.8f, 1.9f), .5f,
              r.r(1.4f, 2.6f), {.60f, .56f, .50f}, .30f, VAPOUR, -.1f, 2.4f);
        }
        for (int i = 0; i < 130; i++) {
          vec3 d = r.dir();
          d.y = fabsf(d.y);
          add(p, d * r.r(4, 19) * k, r.r(.4f, 1.7f), r.r(.006f, .016f), .003f, {9, 4.6f, 1.6f}, 1, SPARK, 9, .5f);
        }
        shine(p + vec3{0, 1.6f, 0}, vec3{13, 6.2f, 2.2f} * k, 32 * k, .7f);
        break;
      }
      case A_FLASH:
        add(p + v * .07f, v * 2.5f, .055f, .10f, .17f, {1, .78f, .4f}, 1, FLAME, 0);
        add(p + v * .2f, v * 5.f, .045f, .05f, .10f, {1, .7f, .3f}, 1, FLAME, 0);
        add(p + v * .1f, v * 1.4f + vec3{0, .3f, 0}, .7f, .04f, .30f, {.75f, .74f, .72f}, .16f, VAPOUR, -.3f, 2);
        shine(p + v * .2f, {2.4f, 1.5f, .6f}, 5, .06f);
        break;
      case A_TYRE:
        if (q.y > .5f) {
          add(p + vec3{0, .1f, 0}, v + vec3{r.r(-.7f, .7f), r.r(.5f, 1.8f), r.r(-.7f, .7f)}, r.r(.7f, 1.6f), .16f, r.r(.7f, 1.5f), {.50f, .42f, .30f},
              .16f + .18f * k, VAPOUR, .2f, 1.6f);
          if (k > .4f) spray(p, v * 1.4f + vec3{0, 2, 0}, 3, 1.6f, {.16f, .12f, .07f}, 1, .018f, DROP, 9.8f, .8f);
        } else
          add(p + vec3{0, .10f, 0}, v + vec3{r.r(-.6f, .6f), r.r(.25f, .9f), r.r(-.6f, .6f)}, r.r(.8f, 1.9f), .20f, r.r(.9f, 1.8f), {.86f, .87f, .89f},
              .10f + .20f * k, VAPOUR, -.22f, 1.5f);
        break;
      case A_DUST:
        for (int i = 0; i < 5 + (int)(16 * k); i++)
          add(p + r.dir() * .3f, v + r.dir() * r.r(.4f, 2.4f) + vec3{0, .5f, 0}, r.r(.6f, 1.6f), .16f, r.r(.5f, 1.3f), {.66f, .62f, .56f}, .14f + .12f * k,
              VAPOUR, 0, 2.2f);
        break;
      case A_EXHAUST:
        add(p, v + r.dir() * (.2f + .35f * k), r.r(.5f, 1.1f), .05f, .25f + .55f * k, {.50f, .50f, .53f}, .040f - .010f * k, VAPOUR, -.35f, 1.4f);
        break;
      case A_WAKE: {
        float l = len(v);
        vec3 d = v / std::max(l, .1f), s{-d.z, 0, d.x};
        for (int i = 0; i < 6; i++) {
          float o = r.chance(.5f) ? 1.f : -1.f;
          add(p + d * r.r(-.2f, .5f) + s * (o * q.x), s * (o * r.r(.4f, 1.6f)) + d * l * .3f + vec3{0, r.r(.6f, 1.7f), 0}, r.r(.3f, .7f), r.r(.01f, .03f), .02f,
              {.9f, .95f, 1}, .7f, DROP, 9.8f);
        }
        break;
      }
    }
    r = keep;
  }
  void shine(vec3 p, vec3 c, float rad, float life) {
    for (Glow &g : glow)
      if (len(g.p - p) < 1.6f && g.r <= rad * 1.6f) {
        g = {lerp(g.p, p, .2f), lerp(g.c, c, .3f), std::max(g.r, rad), 0, life};
        return;
      }
    if (glow.size() < 24) glow.push_back({p, c, rad, 0, life});
  }

  // ---- marks on the ground: tyre rubber, ruts, scorched road and foam. They carry their time, so a replay of the past does not show marks made later ----
  struct Mark {
    vec3 a, b, sa, sb;
    float ka, kb, t;
    int kind;
    bool disc;
  };
  static const int MARKS = 5000;
  std::vector<Mark> marks;
  long marked = 0;
  struct Spout {
    vec3 p;
    float t;
  };
  std::vector<Spout> spout;
  void mark(vec3 a, vec3 b, float w, float k, int surf, float disc) {
    if (past) return;
    if (marks.empty()) marks.resize(MARKS);
    Mark m;
    m.a = a;
    m.b = b;
    m.ka = m.kb = k;
    m.t = gTime;
    m.kind = surf == SF_WATER ? 2 : surf == SF_GRASS || surf == SF_DIRT ? 1 : 0;
    m.disc = disc > 0;
    if (m.disc) {
      float y = m.kind == 2 ? a.y : W.ground(a.x, a.z, a.y + .3f).y + .02f;
      m.a = {a.x - disc, y, a.z};
      m.b = {a.x + disc, y, a.z};
      m.sa = m.sb = {0, 0, disc};
      if (m.kind != 2) m.kind = 3;
    } else {
      vec3 d = norm(b - a), s = norm(cross(d, vec3{0, 1, 0})) * (w * .5f);
      m.sa = m.sb = s;
      for (long i = marked - 1; i >= 0 && i > marked - 14; i--) {
        const Mark &o = marks[i % MARKS];
        if (len(o.b - a) < .004f && dot(o.sb, s) > 0) {
          m.sa = o.sb;
          m.ka = o.kb;
          break;
        }
      }
    }
    marks[marked++ % MARKS] = m;
  }
  void skid(vec3 a, vec3 b, float w, float k, int surf = SF_ASPHALT) {
    mark(a, b, w, k, surf, 0);
  }  // tyre mark from a to b on the ground, k 0..1 darkness; joins onto the one that ended at a

  int rate(int k, float perSec, float dt) {
    acc[k] += perSec * dt;
    int n = (int)acc[k];
    acc[k] -= n;
    return n;
  }

#include "07a_level_effects.inc"  // inside struct Fx: levelEffect(), one that a level has put somewhere

  bool flies = false;  // whoever looks builds a level, and from is where his camera is: what comes out of the ground does so there, not where his skater stands
  vec3 from;
  // Advances everything to the moment of s. During a replay s comes from the past: the requests logged for the time in between are played back.
  void step(const Snap &s, float dt) {
    if (dt <= 0) return;
    bool old = s.t < live - .004f;
    if (old != past) {
      past = old;
      ps.swap(kept);
      if (past) ps.clear();
      glow.clear();
      shown = 1e9f;
    }
    if (!past) {
      live = s.t;
      sim(s, dt);
      return;
    }
    if (s.t < shown || s.t > shown + .15f) {
      ps.clear();
      glow.clear();
      static Snap z;
      z = s;
      z.flags = 0;
      z.vel = {0, 0, 0};
      for (int i = 0; i < 75; i++) {
        z.t = s.t - (74 - i) / 30.f;
        again(z.t - 1 / 30.f, z.t);
        sim(z, 1 / 30.f);
      }
    } else {
      again(shown, s.t);
      sim(s, dt);
    }
    shown = s.t;  // after a cut, two and a half seconds of smoke are caught up with first
  }
  void again(float a, float b) {
    for (long i = std::max(0L, asked - LOG); i < asked; i++) {
      const Call &q = log[i % LOG];
      if (q.t > a && q.t <= b) run(q);
    }
  }
  void sim(const Snap &s, float dt) {
    for (auto &q : rip)
      if (q.w > 0) {
        q.z += dt;
        q.w -= dt * .55f;
      }
    size_t ng = 0;
    for (Glow &g : glow) {
      g.t += dt;
      if (g.t < g.life) glow[ng++] = g;
    }
    glow.resize(ng);
    for (const Spout &q : spout)
      if (s.t > q.t && s.t < q.t + 45 && len(q.p - s.pos) < 110) {  // the main under a broken hydrant blows for a while
        float k = smooth(45, 38, s.t - q.t);
        for (int i = rate(13, 330 * k, dt); i > 0; i--) {
          float a = r.r(0, TAU), o = r.r(0, 1.5f);
          add(q.p + vec3{0, r.r(.2f, 2.5f), 0}, {cosf(a) * o, r.r(6, 11.5f) * sqrtf(k), sinf(a) * o}, r.r(1.2f, 2.1f), r.r(.008f, .026f), .016f,
              {.90f, .95f, 1}, .75f, DROP, 9.8f, .35f);
        }
        for (int i = rate(14, 26 * k, dt); i > 0; i--) {
          float a = r.r(0, TAU);
          add(q.p + vec3{r.r(-.3f, .3f), r.r(1.5f, 5), r.r(-.3f, .3f)}, {cosf(a) * .8f, r.r(.5f, 2), sinf(a) * .8f}, r.r(.8f, 1.7f), .4f, 1.6f, {.92f, .96f, 1},
              .10f, VAPOUR, 1.6f, .8f);
        }
      }
    const vec3 water{.90f, .95f, 1.f}, steam{1.f, .985f, .965f}, me = flies ? from : s.pos;
    for (auto &e : W.emit) {
      if (len(e.p - me) > 95) continue;
      if (e.id) {
        if (e.now()) levelEffect(e, dt);
        continue;
      }
      if (e.kind == 0) {  // open hydrant: loose drops around the jet, mist, and the splash on the road
        for (int i = rate(0, 420, dt); i > 0; i--) {
          vec3 v{r.r(-.50f, .50f), r.r(1.2f, 2.6f), r.r(4.4f, 6.1f)};
          add(e.p + v * r.r(0, .3f), v, r.r(.7f, 1.05f), r.r(.003f, .010f), .008f, water, .7f, DROP, 9.8f, .2f);
        }
        for (int i = rate(13, 20, dt); i > 0; i--) {
          vec3 v{r.r(-.4f, .4f), r.r(.2f, .7f), r.r(.4f, 1.3f)};
          add(e.p + vec3{r.r(-.4f, .4f), r.r(-.35f, .0f), r.r(1.8f, 3.6f)}, v, r.r(.6f, 1.3f), .18f, .65f, water, .085f, VAPOUR, .2f, 1.2f);
        }
        for (int i = rate(14, 420, dt); i > 0; i--) {
          float a = r.r(0, TAU), q = sqrtf(r.f());
          add({e.p.x + cosf(a) * q * .50f, .03f, e.p.z + 3.05f + sinf(a) * q * .75f}, {cosf(a) * r.r(.1f, 1.3f), r.r(.6f, 2.2f), sinf(a) * .7f + r.r(0, 1.1f)},
              r.r(.2f, .45f), r.r(.003f, .009f), .006f, water, .75f, DROP, 9.8f);
        }
      }
      if (e.kind == 1) {  // fountain: spray off the plume, drops shaken from the rim jets, splashes in the pool
        for (int i = rate(1, 170, dt); i > 0; i--) {
          float a = r.r(0, TAU), q = r.r(.5f, 1.3f);
          add(e.p, {cosf(a) * q, r.r(2.5f, 3.4f), sinf(a) * q}, .95f, r.r(.006f, .012f), .010f, water, .8f, DROP, 9.8f);
        }
        for (int i = rate(3, 190, dt); i > 0; i--) {
          float a = TAU * r.i(10) / 10 + r.r(-.04f, .04f);
          vec3 q{cosf(a), 0, sinf(a)};
          add(vec3{e.p.x, .5f, e.p.z} + q * 3.0f, q * -r.r(1.2f, 1.6f) + vec3{0, r.r(3.9f, 4.4f), 0}, .9f, r.r(.005f, .011f), .010f, water, .8f, DROP, 9.8f);
        }
        for (int i = rate(2, 330, dt); i > 0; i--) {
          bool rim = r.chance(.6f);
          float a = rim ? TAU * r.i(10) / 10 + r.r(-.07f, .07f) : r.r(0, TAU), q = rim ? r.r(1.65f, 1.95f) : r.r(1.36f, 1.5f);
          add({e.p.x + cosf(a) * q, .44f, e.p.z + sinf(a) * q}, {r.r(-.5f, .5f), r.r(.6f, 1.7f), r.r(-.5f, .5f)}, r.r(.15f, .35f), r.r(.005f, .010f), .007f,
              water, .75f, DROP, 9.8f);
        }
        for (int i = rate(15, 5, dt); i > 0; i--) {
          float a = r.r(0, TAU);
          add({e.p.x + cosf(a) * 1.6f, .7f, e.p.z + sinf(a) * 1.6f}, {r.r(-.1f, .3f), .15f, r.r(-.2f, .2f)}, r.r(1, 2), .3f, .8f, water, .05f, VAPOUR, 0, .6f);
        }
      }
      if (e.kind == 2) {
        int k = 4 + (int)(&e - &W.emit[0]) % 4;
        for (int i = rate(k, 15, dt); i > 0; i--) {
          float a = r.r(0, TAU), q = sqrtf(r.f()) * .34f;
          add(e.p + vec3{cosf(a) * q, -.05f, sinf(a) * q}, {cosf(a) * q * .6f + r.r(.0f, .5f), r.r(.6f, 2.3f), sinf(a) * q * .6f + r.r(-.25f, .1f)},
              r.r(1.2f, 4.2f), r.r(.08f, .16f), r.r(.7f, 1.5f), steam, .16f, VAPOUR, -.05f, .45f);
        }
      }
      if (e.kind == 4 && len(e.p - me) < 60)
        for (int i = (int)(70 * dt + r.f()); i > 0; i--) {
          float a = r.r(0, TAU), q = r.r(.2f, .7f);
          add(e.p + vec3{0, r.r(0, .9f), 0}, {cosf(a) * q, r.r(1.5f, 3.4f), sinf(a) * q}, r.r(.4f, .8f), r.r(.005f, .011f), .009f, water, .75f, DROP, 9.8f);
        }  // plain fountain plume
      if (e.kind == EM_FALL && len(e.p - me) < 60) {  // where a fall lands: drops that jump up, and a little mist
        for (int i = (int)(60 * dt + r.f()); i > 0; i--)
          add(e.p + vec3{r.r(-1.4f, 1.4f), .03f, r.r(-1.4f, 1.4f)} * .5f, {r.r(-.7f, .7f), r.r(.6f, 2.f), r.r(-.7f, .7f)}, r.r(.2f, .45f), r.r(.004f, .010f), .008f,
              water, .75f, DROP, 9.8f);
        for (int i = (int)(4 * dt + r.f()); i > 0; i--)
          add(e.p + vec3{r.r(-.7f, .7f), .15f, r.r(-.7f, .7f)}, {r.r(-.2f, .3f), r.r(.15f, .4f), r.r(-.2f, .2f)}, r.r(.8f, 1.6f), .2f, .8f, water, .06f, VAPOUR, .1f, .8f);
      }
      if (e.kind == 3)
        for (int i = rate(8, 6, dt); i > 0; i--)
          add(e.p, {r.r(-.05f, .25f), r.r(.45f, .85f), r.r(-.1f, .1f)}, 2.0f, .06f, .50f, steam, .20f, VAPOUR, -.1f, .4f);
    }
    for (int i = rate(9, 5, dt); i > 0; i--) {
      vec3 p{r.r(-45, 45), r.r(5, 8), r.r(8, 44)};
      static const unsigned lc[] = {0xc98f24, 0xb0651f, 0xa3942c, 0x94401f};
      add(p, {r.r(-.8f, .1f), -.5f, r.r(-.4f, .3f)}, 11, .050f, .050f, rgb(lc[r.i(4)]) * r.r(.75f, 1), 1, LEAF, .1f, .9f);
    }
    float sp = len(s.vel);
    if (s.flags & SNF_GRIND) {
      bool mt = s.flags & SNF_METAL;
      for (int i = rate(10, mt ? 260 : 60, dt); i > 0; i--) {
        vec3 v = s.vel * r.r(-.15f, .55f) + r.dir() * r.r(.4f, 1.9f) + vec3{0, r.r(.3f, 1.7f), 0};
        if (mt)
          add(s.boardP + vec3{0, .01f, 0} + r.dir() * .05f, v, r.r(.10f, .55f), r.r(.003f, .006f), .002f, {9.f, 5.2f, 2.0f}, 1, SPARK, 7.5f, .6f);
        else
          add(s.boardP, v * .4f, .7f, .03f, .20f, {.78f, .74f, .68f}, .24f, VAPOUR, .5f, 2);
      }
    }
    if ((s.flags & SNF_WET) && sp > 1) {  // rooster tail off the wheels, and rings in the puddle
      vec3 side = norm(cross(norm(s.vel), {0, 1, 0}));
      for (int i = rate(11, 60 * sp, dt); i > 0; i--) {
        float q = r.chance(.5f) ? 1.f : -1.f;
        add(s.boardP + side * q * .08f - norm(s.vel) * r.r(-.2f, .3f) + vec3{0, -.03f, 0},
            s.vel * r.r(.05f, .55f) + side * q * r.r(.1f, 1.5f) + vec3{0, r.r(.5f, 2.0f), 0}, r.r(.25f, .55f), r.r(.005f, .012f), .008f, water, .8f, DROP,
            9.8f);
      }
      trail += sp * dt;
      if (trail > .55f) {
        trail = 0;
        ripple(s.boardP.x, s.boardP.z);
      }
    }
    if ((s.flags & SNF_BRAKE) && sp > 2)
      for (int i = rate(12, 30, dt); i > 0; i--) add(s.boardP, s.vel * .2f + r.dir() * .3f, .6f, .05f, .32f, {.72f, .68f, .62f}, .18f, VAPOUR, -.1f, 2);
    size_t n = 0;
    for (auto &p : ps) {
      p.life -= dt;
      if (p.life <= 0) continue;
      p.v.y -= p.grav * dt;
      p.v *= expf(-p.drag * dt);
      if (p.kind == LEAF) {
        if (p.rot >= 100) {
          ps[n++] = p;
          continue;
        }
        p.v.x += sinf(p.life * 3 + p.rot) * dt * 1.2f;
        p.v.z += cosf(p.life * 2.6f + p.rot) * dt * 1.2f;
        p.v.y = std::max(p.v.y, -.9f);
      }
      p.p += p.v * dt;
      if (p.kind == LEAF && p.p.y < p.low) {
        float g = W.ground(p.p.x, p.p.z, p.p.y + .1f).y + .012f;
        if (p.p.y < g) {
          p.p.y = g;
          p.v = {0, 0, 0};
          p.rot += 100;
          p.life = std::min(p.life, 6.f);
        }
      }  // settled leaves lie flat
      if (p.kind != VAPOUR && p.kind != LEAF && p.kind != FLAME) {
        float g = floorY(p.p.x, p.p.z, p.p.y + .5f) + .02f;
        if (p.p.y < g || p.p.y < waterY(p.p.x, p.p.z)) {
          if (p.kind != SPARK) continue;
          p.v.y = fabsf(p.v.y) * .4f;
          p.p.y = std::max(p.p.y, g);
        }
      }
      ps[n++] = p;
    }
    ps.resize(n);
  }
};
static Fx fx;
