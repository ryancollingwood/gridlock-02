// ============================================================================
//  22n. DECKS OF BRIDGES, FOR THE EDITOR
//      A brush that works in the air: it adds cells to a deck or takes them
//      away, at one height for as long as the button is held. What becomes of
//      the map is in city/05n_streets.inc.
// ============================================================================
struct DeckTool {
  static constexpr float SEND = .1f;  // seconds between two steps
  float R = 2.5f, high = 0, t = 0, high_ = 0;  // high: of this pull; high_: where the cross would begin
  bool on = false, away = false, there = false, held = false;  // there: at has a place; held: this button has been dealt with
  int pull = 0;
  vec3 at;         // under the cross, at the height that counts
  vec2 last{0, 0};  // where the brush was when a step was last sent
  const char *no = nullptr;

  void leave() { on = held = false; }
  // The deck under the cross, or at the edge that it points to: its height.
  static bool edge(vec3 p, float &y) {
    const CellMap &m = cellMap();
    float best = 3;
    for (int b = m.cz(p.z) - 2; b <= m.cz(p.z) + 2; b++)
      for (int a = m.cx(p.x) - 2; a <= m.cx(p.x) + 2; a++)
        if (m.deckAt(a, b) && fabsf(m.deckY(a, b) - p.y) < best) best = fabsf(m.deckY(a, b) - p.y), y = m.deckY(a, b);
    return best < 3;
  }
  // hit, p: what he points to; eye, way: from where. locked, lock: the height that he has chosen.
  void look(bool hit, vec3 p, vec3 eye, vec3 way, bool locked, float lock) {
    float y = lock;
    there = false, no = nullptr;
    const bool begins = hit && edge(p, y);
    if (locked) y = lock;
    if (on) y = high;
    high_ = y;
    if (!on && !locked) {
      if (!begins) return void(no = "Begin at the deck of a bridge, or lock a height with SPACE.");
      at = {p.x, y, p.z}, there = true;
      return;
    }
    const float k = fabsf(way.y) < 1e-4f ? -1 : (y - eye.y) / way.y;  // in the plane of that height, not on the ground far below it
    if (k > 0 && k < 200) at = eye + way * k, there = true;
    else no = "Look down to that height.";
  }
  void size(float d) { R = clampf(R * (1 + .08f * d), Decks::LEAST, Decks::MOST); }
  // add, rub: that button is down. Returns what he should be told, or nullptr.
  template <class F>
  const char *step(bool add, bool rub, float dt, F &&ask) {
    if (!add && !rub) return leave(), nullptr;
    if (held) return nullptr;
    if (!on) {
      if (!there) return held = true, no;
      on = true, away = rub, high = high_, pull++, t = 0, last = {at.x, at.z};
      if (const char *why = Decks::plan(cellMap(), last, last, R, high, away).no) return leave(), held = true, why;
    }
    if (!there || (t -= dt) > 0) return nullptr;
    vec2 to{at.x, at.z};
    if (const float L = len(to - last); L > Decks::FAR) to = last + (to - last) * (Decks::FAR * .99f / L);
    t = SEND;
    if (!Decks::plan(cellMap(), last, to, R, high, away).no) ask(MapStep::deck(last, to, R, high, away, pull));
    last = to;
    return nullptr;
  }
  template <class F>
  void lines(F &&f) const {
    if (!there) return;
    const int n = 32;
    for (int i = 0; i < n; i++) f(at + yawDir(TAU * i / n) * R, at + yawDir(TAU * (i + 1) / n) * R, false);
    f({at.x, cellMap().land(at.x, at.z), at.z}, at, true);
  }
};
