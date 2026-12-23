// ---- flat tyres ----
// Holes in the tyres of any vehicle, whoever made them. A flat pulls to its side, slows the car down and grinds on its rim until the car is repaired.
struct FlatTyres {
  uint8_t holes[VEH_MAX] = {};  // one bit a wheel
  uint32_t holesGen[VEH_MAX] = {};
  void puncture(int car, int w, Rng &r);  // in 14d_puncture.inc, once the player is known
  void step(float dt) {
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
  void write(Snap &s) const {
    for (auto &c : cars.v)
      if (c.on && holes[c.id] && holesGen[c.id] == c.gen && !c.wrecked && c.up().y > .8f) {
        VehS &o = s.veh_[c.id];
        float roll = 0, nose = 0;
        for (int w = 0; w < 4; w++)
          if (holes[c.id] >> w & 1) o.p.y -= .018f, roll += w & 1 ? 1 : -1, nose += w < 2 ? -1 : 1;
        const VehSpec &q = c.s();
        o.q = qmul(o.q, qmul(qaxis({1, 0, 0}, roll * .018f / q.track), qaxis({0, 0, 1}, nose * .036f / (q.axF - q.axR))));
      }  // a corner that sits on its rim
  }
};
static FlatTyres flats;
