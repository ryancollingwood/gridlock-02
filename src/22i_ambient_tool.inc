// ============================================================================
//  22i. THE TOOL FOR WHAT MAKES A PLACE ALIVE
//      Effects, birds, people, cars and sounds (city/05g_ambient.inc) cannot
//      be seen as such, so each has a mark while this tool is in hand: a post
//      with a sign, a ring for how far it reaches, an arrow for its direction.
//      Here is what the keys do to one, what the inspector says about it, and
//      its mark. Putting down and taking away is as for everything else.
// ============================================================================

struct AmbientTool {
  static constexpr float SIGHT = 150;  // metres within which marks are shown
  Edit had[AM_N];  // each kind as he had it last
  AmbientTool() {
    for (int i = 0; i < AM_N; i++) {
      had[i].kind = ED_AMBIENT, had[i].what = i;
      had[i].amount = AMBIENTS[i].amount, had[i].radius = AMBIENTS[i].radius;
      if (i == AM_CAR) had[i].car = VK_SEDAN;
    }
  }
  static const AmbientDef &def(const Edit &e) { return AMBIENTS[e.what]; }
  // One of this kind for his hand. Returns how far above the ground it belongs.
  float usual(Edit &hand, int what, float yaw) const {
    hand = had[what];
    hand.id = 0;
    hand.yaw = def(hand).turns ? yaw : 0;
    return what == AM_LIGHT ? 3 : 0;
  }
  void keep(const Edit &e) { had[e.what] = e; }

  // ---- its values ----
  // which: a PanelKey. d: one step down or up. later: SHIFT is held, so it is the hour when it ends that changes. fast: the key has been down for a while.
  void shape(Edit &e, int which, int d, bool later, bool fast) {
    const AmbientDef &q = def(e);
    if (which == PK_LONG && q.most > 0) {
      const float step = q.most <= 6 ? .1f : e.radius + (float)d * .01f < 10 ? .5f : fast ? 5.f : 1.f;
      e.radius = clampf(Level::neat(e.radius + (float)d * step), q.least, q.most);
    }
    if (which == PK_HIGH && q.hi) e.amount = std::max(q.lo, std::min(q.hi, e.amount + d * q.step));
    if (which == PK_HIGH && e.what == AM_CAR) e.car = (e.car + d + CAR_KEYS) % CAR_KEYS;
    if (which == PK_WIDE) {
      int &h = later ? e.to : e.from;
      h = (h + d + 24) % 24;
    }
    keep(e);
  }
  // J and L, or the wheel. True if that is his to do and not the usual turning.
  bool turn(Edit &e, int d) {
    if (e.what == AM_LIGHT) e.hue = (e.hue + d + HUE_N) % HUE_N, keep(e);
    return !def(e).turns;
  }
  static std::string hour(int h) { return Setting::clock((float)h); }
  static std::string hours(const Edit &e) { return e.from == e.to ? "at any hour" : hour(e.from) + " to " + hour(e.to); }
  static std::string amount(const Edit &e) { return def(e).step >= 5 ? fmt("%d %%", e.amount) : fmt("%d", e.amount); }
  static const char *amountName(int what) {
    if (what == AM_PIGEONS) return "Birds";
    if (AMBIENTS[what].group == AG_LIFE) return "People";
    return what >= AM_BUSY ? "Of the usual" : what > AM_CAR ? "Loudness" : "Strength";
  }
  static const char *radiusName(int what) { return what == AM_LIGHT || AMBIENTS[what].group == AG_SOUND ? "Reaches" : "Radius"; }
  static std::string sizes(const Edit &e) {
    std::string s;
    if (def(e).hi) s += ",  " + amount(e);
    if (def(e).most > 0) s += fmt(",  radius %.1f m", e.radius);
    if (e.what == AM_LIGHT) s += std::string(",  ") + HUES[e.hue].name;
    if (e.what == AM_CAR) s += std::string(",  ") + VEH[e.car].name;
    return s + ",  " + hours(e);
  }
  template <class R>
  static void rows(const Edit &e, const R &row) {
    const AmbientDef &q = def(e);
    auto part = [](float v, float lo, float hi) { return sat((v - lo) / (hi - lo)); };
    if (q.most > 0) row(PK_LONG, radiusName(e.what), fmt("%.1f m", e.radius), part(e.radius, q.least, q.most), "U", "O");
    if (q.hi) row(PK_HIGH, amountName(e.what), amount(e), part((float)e.amount, (float)q.lo, (float)q.hi), "K", "I");
    if (e.what == AM_CAR) row(PK_HIGH, "Kind", VEH[e.car].name, -1, "K", "I");
    if (e.what == AM_LIGHT) row(PK_TURN, "Colour", HUES[e.hue].name, -1, "J", "L");
    row(PK_WIDE, "Begins", e.from == e.to ? "Always on" : hour(e.from), -1, "N", "M");
    row(-1, "Ends: SHIFT and", e.from == e.to ? "Never" : hour(e.to), -1, "N", "M");
  }
  // What the catalogue puts above this one, if it begins a new part of the list.
  static const char *head(int what) { return !what || AMBIENTS[what].group != AMBIENTS[what - 1].group ? AMBIENT_GROUP[AMBIENTS[what].group] : ""; }

  // ---- those of the city ----
  template <class F>
  static void eachCity(vec3 eye, F f) {
    std::vector<Edit> all;
    Edit e;
    for (size_t i = 0; i < W.cityEmits; i++)
      if (len2(W.emit[i].p - eye) < SIGHT * SIGHT && cityEffect(W.emit[i], e) && std::find(all.begin(), all.end(), e) == all.end()) all.push_back(e);
    for (const Edit &q : all) f(q);  // two tiles can have the same one
  }
  // What switches off the one that eachCity has shown.
  static Edit off(const Edit &e) {
    Edit h;
    h.kind = ED_HIDE_AMBIENT, h.what = e.what, h.p = Level::neat(emitterOf(e).p);
    return h;
  }
  // The other way round: what such an edit has switched off, as if it were there.
  static Edit shown(const Edit &e) {
    Emitter q{AMBIENTS[e.what].emits, e.p};
    Edit o;
    cityEffect(q, o);
    o.id = e.id;
    return o;
  }
  // How many of those that switch something off find nothing, where the city is loaded.
  static int lost() {
    int n = 0;
    for (const Edit &e : gLevel.list) {
      if (e.kind != ED_HIDE_AMBIENT) continue;
      bool known = false, found = false;
      for (const auto &t : W.tile)
        if (t->kind != TK_EDIT && t->kind != TK_WATER && t->dist(e.p) < 8) {
          known = t->state == Tile::LIVE && !t->next;
          if (!known) break;
          for (const Emitter &q : t->emit) found |= hidesEffect(e, q, World::SAME);
        }
      n += known && !found;
    }
    return n;
  }

  // ---- its mark ----
  // line(a, b, width, colour) draws from the city to the picture.
  template <class L>
  static void mark(const Edit &e, float t, vec4 c, const L &line) {
    const AmbientDef &q = def(e);
    const vec3 up{0, 1, 0};
    line(e.p, e.p + up, t, c);
    const vec3 m = e.p + up * .82f;  // the sign: a diamond, seen from everywhere
    for (int k = 0; k < 2; k++) {
      const vec3 s = (k ? vec3{0, 0, 1} : vec3{1, 0, 0}) * .18f, h = up * .18f;
      line(m - s, m + h, t, c), line(m + h, m + s, t, c), line(m + s, m - h, t, c), line(m - h, m - s, t, c);
    }
    if (q.most > 0) {
      const int n = e.radius > 60 ? 80 : e.radius > 6 ? 40 : 20;
      auto at = [&](int i) { return e.p + vec3{cosf(TAU * (float)i / (float)n), 0, sinf(TAU * (float)i / (float)n)} * e.radius + up * .06f; };
      for (int i = 0; i < n; i++) line(at(i), at(i + 1), t, c);
    }
    if (e.what == AM_CAR) {  // the room that it needs
      const vec3 h = VEH[e.car].half, f = yawDir(e.yaw) * h.x, s = vec3{-f.z, 0, f.x} * (h.z / h.x), o = e.p + up * .06f;
      line(o + f + s, o + f - s, t, c), line(o + f - s, o - f - s, t, c), line(o - f - s, o - f + s, t, c), line(o - f + s, o + f + s, t, c);
    }
    if (q.turns) {
      const vec3 f = yawDir(e.yaw), s{-f.z, 0, f.x}, a = e.p + f * 1.3f + up * .06f;
      line(e.p + up * .06f, a, t, c), line(a, a - f * .35f + s * .2f, t, c), line(a, a - f * .35f - s * .2f, t, c);
    }
  }
  static unsigned colour(const Edit &e, bool ofCity) {
    static const unsigned C[] = {0x7ad0ff, 0xffc27a, 0xc7a2ff, 0x8affc0, 0xff9ac0};
    return ofCity ? Ink::PAPER : C[def(e).group % 5];
  }
};
