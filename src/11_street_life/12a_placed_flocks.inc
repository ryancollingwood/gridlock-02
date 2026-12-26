  // ---- flocks that a level puts somewhere ----
  // They are the birds that there are: whoever comes near gets as many of his twenty as the level says, the nearest flock first. The rest settle as always.
  static constexpr float FLOCK_IN = 60;
  // The flocks near the player whose turn it is that are open at this hour. Without a level there are none, and nothing here changes anything.
  std::vector<const Edit *> flocks() const {
    std::vector<const Edit *> o;
    for (const Edit &e : W.ambient)
      if (e.what == AM_PIGEONS && openAt(e.from, e.to, gEnv.hour) && len(e.p - me) < FLOCK_IN) o.push_back(&e);
    std::sort(o.begin(), o.end(), [&](const Edit *a, const Edit *b) { return len(a->p - me) < len(b->p - me); });
    return o;
  }
  // A number that changes when those are others, or not where or as many as they were. 0: none.
  uint32_t flockSum() const {
    uint32_t h = 0;
    for (const Edit &e : W.ambient)
      if (e.what == AM_PIGEONS && openAt(e.from, e.to, gEnv.hour) && len(e.p - me) < FLOCK_IN)
        h += ((uint32_t)e.id * 2654435761u) ^ ((uint32_t)e.amount * 97u + (uint32_t)(int)(e.radius * 100) * 7919u + (uint32_t)(int)(e.p.x * 50 + 1e6f) * 31u +
                                               (uint32_t)(int)(e.p.z * 50 + 1e6f) * 1009u);
    return h;
  }
  // Whose place the nth bird of a player has: an edit, or none.
  static const Edit *flockOf(const std::vector<const Edit *> &all, int nth) {
    for (const Edit *e : all) {
      if (nth < e->amount) return e;
      nth -= e->amount;
    }
    return nullptr;
  }
  vec3 roostIn(const Edit &e) {
    for (int k = 0; k < 14; k++) {
      vec3 p = e.p + yawDir(r.r(0, TAU)) * (sqrtf(r.f()) * e.radius);
      const Ground g = W.ground(p.x, p.z, e.p.y + .6f);
      p.y = g.y;
      if (fabsf(p.y - e.p.y) < .8f && g.n.y > .9f && openGround(p)) return p;
    }
    return e.p;
  }
  // Where a bird that has flown up comes down again.
  vec3 back(const Bird &b) {
    if (b.flock)
      for (const Edit &e : W.ambient)
        if (e.id == b.flock) return roostIn(e);
    return roost(b.home);
  }
