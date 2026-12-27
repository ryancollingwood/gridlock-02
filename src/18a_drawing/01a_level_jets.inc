  // The jets of a fountain or an open hydrant that a level has put there: as those of the city, but turned, and higher or lower.
  void levelStream(const View &v, vec3 f, const Emitter &e, int hi) {
    const float T = gTime;
    if (e.kind == 0) {
      const vec3 on = yawDir(e.yaw), s{-on.z, 0, on.x}, m = e.p + on * 3.05f;
      const float drop = clampf(e.p.y - W.ground(m.x, m.z, e.p.y).y - .02f, .05f, 3);
      for (int i = 0; i < 12; i++) {
        const float q = (i - 5.5f) / 5.5f, h = sinf(i * 2.4f), up = 1.95f + h * .34f + sinf(T * 9 + i * 1.7f) * .05f;
        const vec3 u = s * (q * .34f + sinf(T * 7 + i) * .03f) + vec3{0, up, 0} + on * (5.3f + cosf(i * 1.9f) * .40f);
        jet(v, f, e.p, u, (up + sqrtf(up * up + 19.6f * drop)) / 9.8f, .045f, .19f, .55f, i * .173f, 7 * hi);
      }
    }
    if (e.kind == 4)
      for (int i = 0; i < 7; i++) {
        const float a = TAU * i / 7, q = .16f + .12f * sinf(i * 2.7f), k = sqrtf(e.strength);
        jet(v, f, e.p, vec3{cosf(a) * q, 4.3f + .5f * sinf(i * 1.9f + T * 2.5f), sinf(a) * q} * k, .92f * k, .018f * k, .06f * k, .5f, i * .137f, 5 * hi);
      }
  }
