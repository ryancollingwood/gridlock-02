// ---- tyres ----
void Police::puncture(int car, int w) {
  Vehicle &c = cars.v[car];
  if (holesGen[car] != c.gen) {
    holesGen[car] = c.gen;
    holes[car] = 0;
  }
  if (holes[car] >> w & 1) return;
  holes[car] |= 1 << w;
  c.health = std::min(c.health, .97f);
  vec3 p = c.at(wheelHub(c.kind, w, .4f, nullptr));
  noiseAt(SX_BLOWOUT, p, .8f, r.r(.92f, 1.08f));
  fx.burst(p, {0, 1, 0}, 8, 2, {.3f, .3f, .3f}, .5f, .09f, Fx::VAPOUR, .2f, .7f);
  if (car == hero.veh) {
    player.shake = std::max(player.shake, .2f);
    gDash.hint("You have a flat tire");
  }
}
void Police::tyres(float dt) {
  for (int i = 0; i < STRIPS; i++)
    if (strip[i].half > 0) {
      LawS::Strip &s = strip[i];
      if ((stripT[i] -= dt) < 0 && ::unseen(s.p, 40)) {
        s.half = 0;
        continue;
      }
      vec3 u = yawDir(s.yaw), n{-u.z, 0, u.x};
      for (auto &c : cars.v)
        if (c.on && c.mode == VM_SIM && c.driver != DR_COP && fabsf(c.p.x - s.p.x) < 9 && fabsf(c.p.z - s.p.z) < 9 && fabsf(c.p.y - s.p.y) < 1.5f)
          for (int w = 0; w < 4; w++) {
            vec3 d = c.at(wheelHub(c.kind, w, .4f, nullptr)) - s.p;
            if (fabsf(dot(d, u)) < s.half && fabsf(dot(d, n)) < .25f + len(c.v) * dt) puncture(c.id, w);
          }
    }
  for (auto &c : cars.v)
    if (c.on && holes[c.id]) {
      if (holesGen[c.id] != c.gen || c.health > .999f) {
        holes[c.id] = 0;
        continue;
      }
      if (c.mode != VM_SIM) continue;
      int n = 0;
      float pull = 0;
      for (int w = 0; w < 4; w++)
        if (holes[c.id] >> w & 1) {
          n++;
          pull += w & 1 ? 1.f : -1.f;
        }
      const float v = len(c.v);
      if (v < .5f) continue;
      c.in.steer = clampf(c.in.steer + pull * .07f + .05f * n * sinf(gTime * 11 + c.id), -1, 1);
      if (v > 28 - 3.f * n) {
        c.in.thr = std::min(c.in.thr, 0.f);
        c.v -= c.v * (dt * 1.1f * n / v);
      } else
        c.in.thr *= 1 - .08f * n;
      if (v > 4 && fmodf(gTime + c.id * .01f, .07f) < dt)
        for (int w = 0; w < 4; w++)
          if (holes[c.id] >> w & 1) {
            vec3 p = c.at(wheelHub(c.kind, w, .4f, nullptr));
            p.y = c.p.y + .05f;
            fx.sparks(p, c.v * -.25f + vec3{0, 1, 0}, 2);
          }
      if (fmodf(gTime + c.id * .03f, .33f) < dt) noiseAt(SX_SCRAPE_CAR, c.p, .25f, .7f);
    }
}

