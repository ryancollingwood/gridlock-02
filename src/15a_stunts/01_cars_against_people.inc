// ---- cars against people -----------------------------------------------------
// Reads where everybody stood at the end of the last tick and reports who was struck. Whoever owns the person decides what happens to them; the car only feels
// the weight.
inline void Garage::people(float dt) {
  static float quiet[NPC_ALL + 1] = {};
  for (float &q : quiet) q = std::max(0.f, q - dt);
  if (!gPast.count) return;
  const Snap &s = gPast.now;
  bool walking = (gSeat->hero.mode == PM_FOOT || gSeat->hero.mode == PM_BOARD) && !gSeat->hero.dead;
  for (int i : crash.act) {
    Shell &c = crash.sh[i];
    if (len(c.c->v) < .8f || !c.c->on) continue;
    c.pose(*c.c);
    auto test = [&](int slot, int who, vec3 p) {
      if (quiet[slot] > 0 || p.x < c.lo.x - .4f || p.x > c.hi.x + .4f || p.z < c.lo.z - .4f || p.z > c.hi.z + .4f || p.y > c.hi.y || p.y + 1.7f < c.lo.y)
        return;
      vec3 n;
      float d;
      bool in = false;
      for (float h : {.55f, .95f, .25f})
        if ((in = c.inside(c.local(p + vec3{0, h, 0}), c.turnIn(c.vel(p) * -1.f), .24f, n, d, true))) {
          p.y += h;
          break;
        }
      if (!in) return;
      n = c.X * n.x + c.Y * n.y + c.Z * n.z;
      float v = dot(c.vel(p), n);
      if (v < .9f) return;
      quiet[slot] = .7f;
      gEvents.push(EV_PED_HIT, p, v, who, c.c->driver);
      c.push(p, n * (-70 * v * .8f));
      noiseAt(SX_THUD, p, .25f + .6f * sat(v / 14), .85f);
      if (v > 7 && c.c->s().cls == VC_CAR) {
        float full = 0;
        dent(*c.c, -1, c.local(p), c.turnIn(-n), clampf(v * .004f, .02f, .09f), full);
      }
    };
    for (int k = 0; k < NPC_ALL; k++) {
      const NpcS &n = s.npc[k];
      if (n.id < 0 || n.pose == PK_RAGDOLL || n.pose == PK_FALLEN || n.pose == PK_DRIVE || n.pose == PK_ENTER) continue;
      test(k, k, n.p);
    }
    if (walking && gSeat->hero.veh != i) test(NPC_ALL, PED_HERO, gSeat->hero.p);
  }
}
