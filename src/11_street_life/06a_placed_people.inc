  // ---- people that a level puts somewhere ----
  // Groups who talk, wait, watch, take pictures or dance. They are ordinary passers-by with a place of their own, like the regulars of the skate block: hurt or
  // frightened they do what everybody does, and come back afterwards. Without a level nothing here does anything.
  static const int PLACED = 1000;  // Npc::post of all of them: they are no regulars
  std::vector<Edit> placed;        // the groups as they were when last looked at
  int placedFor = 0;               // World::ambients then
  std::unordered_map<int, long> newly;  // groups just put down or changed, and until which tick they may appear before somebody's eyes
  int areasFor = 0;  // World::ambients when the streets were last weighed
  // Whether areas of the level that are busier or quieter have changed, or perhaps opened or closed by the clock.
  bool areasAnew() {
    const bool o = areasFor != W.ambients || (!W.areas.empty() && tick % 120 == 0);
    areasFor = W.ambients;
    return o;
  }
  static bool isGroup(const Edit &e) { return e.what >= AM_TALK && e.what <= AM_DANCE; }
  // Where the nth of a group stands, which way he looks and what he does.
  static void part(const Edit &e, int nth, vec3 &p, float &yaw, int &act) {
    const int n = e.amount;
    const uint32_t h = ((uint32_t)e.id * 2654435761u + (uint32_t)nth * 40503u) >> 8;  // the same for everybody who looks
    act = AC_NONE;
    if (e.what == AM_TALK) {
      const float a = (float)(e.id % 7) + TAU * (float)nth / (float)n, R = n > 1 ? std::max(e.radius, .13f * (float)n + .16f) : 0;
      p = e.p + yawDir(a) * R, yaw = wrapPi(a + PI), act = AC_CHAT;
    } else if (e.what == AM_DANCE) {
      const float a = e.yaw + TAU * (float)(nth - 1) / (float)std::max(1, n - 1);
      p = nth ? e.p + yawDir(a) * std::max(e.radius, 1.1f) : e.p, yaw = nth ? wrapPi(a + PI) : e.yaw;
      act = !nth ? AC_DANCE : nth % 3 == 1 ? AC_NOD : nth % 3 == 2 ? AC_PHOTO : AC_NONE;
    } else {
      const float R = n > 1 ? std::max(e.radius, .42f * sqrtf((float)n)) : 0;
      // like the seeds of a sunflower, so nobody stands on another
      p = e.p + yawDir(e.yaw + PI / 2 + (float)nth * 2.4f) * (R * sqrtf(((float)nth + .5f) / (float)n));
      yaw = wrapPi(e.yaw + ((float)(h % 100) * .01f - .5f) * (e.what == AM_WAIT ? 1.6f : .5f));
      static const int WAIT[] = {AC_NONE, AC_TEXT, AC_PAPER, AC_SMOKE, AC_NONE};
      act = e.what == AM_PHOTO ? nth % 2 ? AC_MAP : AC_PHOTO : e.what == AM_WAIT ? WAIT[h % 5] : AC_WATCH;
    }
  }
  const Edit *groupOf(const Npc &n) const {
    for (const Edit &e : placed)
      if (e.id == n.edit) return &e;
    return nullptr;
  }
  // He belongs to no group any more and goes his way.
  void release(Npc &n) {
    n.edit = 0, n.post = -1;
    if (n.mode == M_STAND) resume(n);
  }
  // What the level says now. Who stands in a group that has been changed or taken away goes at once, as a prop does; who is running or lies there
  // stays a passer-by.
  void regroup() {
    if (placedFor == W.ambients) return;
    placedFor = W.ambients;
    std::vector<Edit> now;
    for (const Edit &e : W.ambient)
      if (isGroup(e)) now.push_back(e);
    for (int i = 0; i < NPC_N; i++) {
      Npc &n = npc[i];
      if (!n.on || !n.edit || std::any_of(now.begin(), now.end(), [&](const Edit &e) {
            return e.id == n.edit && std::find(placed.begin(), placed.end(), e) != placed.end();
          }))
        continue;
      if (n.mode == M_STAND && !n.puppet)
        drop(i), count--;
      else
        n.edit = 0, n.post = -1;
    }
    newly.clear();
    for (const Edit &e : now)
      if (std::find(placed.begin(), placed.end(), e) == placed.end()) newly[e.id] = tick + 1200;  // somebody may be walking through just now
    placed.swap(now);
  }
  // All bodies are taken: the stroller whom one would miss least gives his up.
  bool vacate() {
    int b = -1;
    float bd = 0;
    for (int i = 0; i < NPC_N; i++) {
      const Npc &n = npc[i];
      if (!n.on || n.mode != M_WALK || n.edit || n.puppet || n.vendor || n.post >= 0 || n.car >= 0 || n.mate >= 0) continue;
      const float d = len(n.p - me) + (seen(n.p) ? 0.f : 80.f);
      if (d > bd) bd = d, b = i;
    }
    if (b < 0) return false;
    if (seen(npc[b].p) && bd < 30) return false;  // nobody vanishes right before his eyes
    drop(b), count--;
    return true;
  }
  // Lets those appear who are missing near the player whose turn it is. all: he has just come here, so nobody has seen that the place was empty.
  void groups(bool all) {
    regroup();
    for (auto it = newly.begin(); it != newly.end();) it = tick < it->second ? std::next(it) : newly.erase(it);
    if (placed.empty()) return;
    for (int i = 0; i < NPC_N; i++) {  // the hour is over
      Npc &n = npc[i];
      if (!n.on || !n.edit || n.mode != M_STAND) continue;
      const Edit *e = groupOf(n);
      if (e && openAt(e->from, e->to, gEnv.hour)) continue;
      if (seen(n.p))
        release(n);
      else
        drop(i), count--;
    }
    for (const Edit &e : placed) {
      if (!openAt(e.from, e.to, gEnv.hour) || len(e.p - me) > 85) continue;
      const auto it = newly.find(e.id);
      const bool now = all || it != newly.end();
      uint32_t has = 0;
      for (const Npc &n : folk())
        if (n.on && n.edit == e.id) has |= 1u << n.nth;
      for (int k = 0; k < e.amount; k++) {
        if (has >> k & 1) continue;
        vec3 p;
        float yaw;
        int act;
        part(e, k, p, yaw, act);
        bool room = false;
        for (float t : {1.f, .6f, .3f, 0.f}) {  // where a wall is he stands nearer to the middle
          vec3 q = lerp(e.p, p, t);
          const float y = W.ground(q.x, q.z, e.p.y + .8f).y;
          q.y = y;
          if (fabsf(y - e.p.y) > 1.2f || y < waterY(q.x, q.z) || blocked(q, .22f) || carAt(q, .3f) >= 0 || crowded(q, .34f)) continue;
          p = q, room = true;
          break;
        }
        if (!room || !(now || len(p - me) > 60 || !seen(p))) continue;
        if (slot() < 0 && !makeRoom() && !vacate()) return;
        const int i = settle(p, yaw, M_STAND, act);
        if (i < 0) return;
        Npc &n = npc[i];
        n.post = PLACED, n.edit = e.id, n.nth = k;
        n.gy = p.y;
        n.b = (float)(k % 3);
        if (act != AC_NONE) n.look.hold = 0;  // his hands are busy
        n.lk = gWardrobe.put(n.look);
        count++;
      }
    }
  }
