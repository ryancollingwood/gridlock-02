  // ---- effects that a level adds ----
  // Each has its own account of what it still owes, so that many side by side do not take it from each other, as those of the city may.
  static const size_t LEVEL_ROOM = 3600;  // they leave the rest of the places to crashes, fires and water that somebody falls into
  std::unordered_map<int, vec4> owed;
  static int due(float &q, float perSec, float dt) {
    q += perSec * dt;
    const int n = (int)q;
    q -= (float)n;
    return n;
  }
  void levelEffect(const Emitter &e, float dt) {
    if (ps.size() > LEVEL_ROOM) return;
    const vec3 water{.90f, .95f, 1.f}, steam{1.f, .985f, .965f};
    const float k = e.strength;
    vec4 &q = owed[e.id];
    if (e.kind == 2 || e.kind == EM_SMOKE) {
      const bool dark = e.kind == EM_SMOKE;
      const float big = sqrtf(std::max(1.f, e.radius / .34f));
      for (int i = due(q.x, (dark ? 13 : 15) * k, dt); i > 0; i--) {
        const float a = r.r(0, TAU), o = sqrtf(r.f()) * e.radius, g = dark ? r.r(.16f, .30f) : 1.f;
        add(e.p + vec3{cosf(a) * o, -.05f, sinf(a) * o}, {cosf(a) * r.r(0, .2f) + r.r(.0f, .5f), r.r(.6f, 2.3f), sinf(a) * r.r(0, .2f) + r.r(-.25f, .1f)},
            r.r(1.2f, dark ? 5.2f : 4.2f), r.r(.08f, .16f) * big, r.r(.7f, 1.5f) * big, dark ? vec3{g, g * .98f, g * .95f} : steam, dark ? .34f : .16f, VAPOUR,
            -.05f, .45f);
      }
    } else if (e.kind == 0) {  // like an open hydrant of the city, but turned
      const vec3 f = yawDir(e.yaw), s{-f.z, 0, f.x};
      auto way = [&](float side, float up, float on) { return s * side + vec3{0, up, 0} + f * on; };
      for (int i = due(q.x, 420, dt); i > 0; i--) {
        const vec3 v = way(r.r(-.50f, .50f), r.r(1.2f, 2.6f), r.r(4.4f, 6.1f));
        add(e.p + v * r.r(0, .3f), v, r.r(.7f, 1.05f), r.r(.003f, .010f), .008f, water, .7f, DROP, 9.8f, .2f);
      }
      for (int i = due(q.y, 20, dt); i > 0; i--)
        add(e.p + way(r.r(-.4f, .4f), r.r(-.35f, .0f), r.r(1.8f, 3.6f)), way(r.r(-.4f, .4f), r.r(.2f, .7f), r.r(.4f, 1.3f)), r.r(.6f, 1.3f), .18f, .65f, water,
            .085f, VAPOUR, .2f, 1.2f);
      const vec3 m = e.p + f * 3.05f;
      const float g = std::max(W.ground(m.x, m.z, e.p.y).y, waterY(m.x, m.z)) + .03f;
      if (g > e.p.y - 1.2f)  // else it falls off an edge, and does not splash up here
        for (int i = due(q.z, 420, dt); i > 0; i--) {
          const float a = r.r(0, TAU), o = sqrtf(r.f());
          const vec3 at = m + way(cosf(a) * o * .50f, 0, sinf(a) * o * .75f);
          add({at.x, g, at.z}, way(cosf(a) * r.r(.1f, 1.3f), r.r(.6f, 2.2f), sinf(a) * .7f + r.r(0, 1.1f)), r.r(.2f, .45f), r.r(.003f, .009f), .006f, water,
              .75f,
              DROP, 9.8f);
        }
    } else if (e.kind == 4) {
      for (int i = due(q.x, 70 * k, dt); i > 0; i--) {
        const float a = r.r(0, TAU), o = r.r(.2f, .7f);
        add(e.p + vec3{0, r.r(0, .9f) * k, 0}, vec3{cosf(a) * o, r.r(1.5f, 3.4f), sinf(a) * o} * sqrtf(k), r.r(.4f, .8f) * sqrtf(k), r.r(.005f, .011f), .009f,
            water,
            .75f, DROP, 9.8f);
      }
    } else if (e.kind == EM_LEAVES) {
      static const unsigned lc[] = {0xc98f24, 0xb0651f, 0xa3942c, 0x94401f};
      for (int i = due(q.x, (1.5f + .45f * e.radius) * k, dt); i > 0; i--) {
        const float a = r.r(0, TAU), o = sqrtf(r.f()) * e.radius;
        const size_t had = ps.size();
        add(e.p + vec3{cosf(a) * o, r.r(3.5f, 7.5f), sinf(a) * o}, {r.r(-.6f, .3f), -.5f, r.r(-.4f, .4f)}, 13, .050f, .050f, rgb(lc[r.i(4)]) * r.r(.75f, 1),
            1, LEAF,
            .5f, .9f);  // heavier than those of the city, which hang in the air for as long as they are there
        if (ps.size() > had) ps.back().low = e.p.y + 3;
      }
    }
  }
