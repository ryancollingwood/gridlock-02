// ============================================================================
//  22j. STICKING THINGS TO SURFACES
//      What the editor does with decals: what exactly the cross points to,
//      which way up a picture comes to lie there, how it is moved along its
//      surface, how it looks before it is put down, and whether it hangs over
//      an edge. What a decal is stands in city/05i_decals.inc, how it is cut
//      out of its surface in 05_world/46i_decals.inc, and the exact surfaces
//      come from Walls in 05_world/48a_surfaces.inc.
// ============================================================================

struct DecalTool {
  std::vector<Edit> had;  // each kind as he had it last
  bool on = false, sure = false;  // the cross points to something; and that is known exactly
  vec3 p, n{0, 1, 0};             // where, and which way that faces
  float turn = 0, base = 0;       // turn: what he has turned it by. base: with it a picture on a floor or ceiling is upright for him
  int lies = 0;                   // 1: on a floor, -1: below a ceiling, 0: on a wall
  GpuMesh ghost;
  Edit cast;  // what ghost shows
  int castAt = -1;
  float covered = 1;  // how much of cast has something below it

  static const std::vector<int> &inks() {
    static const std::vector<int> all = {0xf4f0e4, 0xb0aca4, 0x6a6870, 0x1c1c20, 0x8a1c1c, 0xe23030, 0xff7a2a, 0xf5b81c, 0xf7d02c, 0xa8e04a, 0x3aa84a, 0x1f5a2e,
                                         0x18b0a0, 0x3ad0e8, 0x2f6fd0, 0x1c2a6a, 0x8050d8, 0xc03ad0, 0xff3da0, 0xffb0c8, 0xdedacb, 0x8a5a30, 0x8a4418,
                                             0x2e2c28};
    return all;
  }
  static const char *edgeName(int e) { return e == 1 ? "Dark" : e ? "White" : "None"; }
  static int side(vec3 out) { return out.y > .8f ? 1 : out.y < -.8f ? -1 : 0; }
  static vec3 upOf(vec3 d) { return vec3{0, 1, 0} - d * d.y; }  // what is up in the picture of a camera that looks along d

  // ---- what is in his hand ----
  static Edit usual(int what) {
    Edit e;
    e.kind = ED_DECAL, e.what = what, e.ink = DECALS[what].ink, e.out = {0, 1, 0}, e.size = {DECALS[what].w, DECALS[what].h, 0};
    if (DECALS[what].how == DH_TEXT) e.text = "HELLO", e.edge = what == 1, e.size.x = Level::neat(e.size.y * Kit::textShape(what, e.text));
    return e;
  }
  Edit last(int what) const { return had.empty() ? usual(what) : had[(size_t)what]; }  // what he gets when he takes this one
  Edit fresh(int what) {
    if (had.empty())
      for (int i = 0; i < DECAL_KINDS; i++) had.push_back(usual(i));
    turn = 0, lies = 2;
    return had[(size_t)what];
  }
  void keep(const Edit &e) {
    if (!had.empty()) had[(size_t)e.what] = e, had[(size_t)e.what].id = 0;
  }
  void took(const Edit &e) {  // it can go on from there, as it is turned now
    if (had.empty()) fresh(e.what);
    lies = side(e.out), base = lies ? e.yaw : 0, turn = e.yaw - base;
    keep(e);
  }

  // ---- the surface ----
  // hit, at, t: what W.sight says, which knows only solids. It has to do until the surfaces of the tile are there.
  void look(vec3 eye, vec3 d, bool hit, vec3 at, float t) {
    sure = skins.want(hit ? at : eye + d * 15.f, 10);
    float s = hit ? t + 6 : 60;
    if ((on = skins.ray(eye, d, s, n))) return void(p = eye + d * s);
    if (sure || !(on = hit)) return;
    p = at;
    const vec3 r = norm(cross(d, fabsf(d.y) < .9f ? vec3{0, 1, 0} : vec3{1, 0, 0})), a = norm(d + r * .01f), b = norm(d + cross(r, d) * .01f);
    n = cross(eye + a * W.sight(eye, a, 140, true) - p, eye + b * W.sight(eye, b, 140, true) - p);
    n = len(n) < 1e-6f ? vec3{0, 1, 0} : norm(n);
    if (dot(n, d) > 0) n = n * -1.f;
  }
  // Which way a surface faces round q, by the most of nine places: one of them can lie on a ledge or in a joint.
  static vec3 steady(vec3 q, vec3 face, float s) {
    const DecalFrame f({0, 0, 0}, face, 0);
    std::vector<vec3> v;
    for (int i = 0; i < 9; i++) {
      float t = .6f;
      vec3 m;
      if (skins.ray(q + f.r * ((i % 3 - 1) * s) + f.u * ((i / 3 - 1) * s) + f.n * .25f, f.n * -1.f, t, m)) v.push_back(m);
    }
    size_t most = 0;
    vec3 best = f.n;
    for (vec3 a : v) {
      vec3 sum;
      size_t k = 0;
      for (vec3 b : v)
        if (dot(a, b) > .95f) sum += b, k++;
      if (k > most) most = k, best = norm(sum);
    }
    return best;
  }
  static float reach(const Edit &e) { return clampf(.3f * std::min(e.size.x, e.size.y), .05f, .6f); }
  // It lies where the cross is.
  void follow(Edit &e, vec3 d, bool grid) {
    if (!on) return;
    vec3 q = p, m = steady(p, n, reach(e));
    if (grid) {  // every half metre along the surface
      const DecalFrame f({0, 0, 0}, m, 0);
      auto off = [](float v) { return roundf(v * 2) * .5f - v; };
      q += f.r * off(dot(q, f.r)) + f.u * off(dot(q, f.u));
      settle(q, m);
    }
    if (const int s = side(m); s != lies) lies = s, base = s ? roundf(DecalFrame::turnFor(m, upOf(d)) / (PI / 12)) * (PI / 12) : 0;
    e.p = q, e.out = m, e.yaw = wrapPi(base + turn);
  }
  // The surface at q or not far before or behind it. False: there is none.
  static bool settle(vec3 &q, vec3 &m) {
    float t = 1.5f;
    vec3 k;
    const vec3 o = q + m * .5f;
    if (!skins.ray(o, m * -1.f, t, k)) return false;
    q = o - m * t;
    return true;
  }
  // Along the surface, as he sees it: on a wall up is up, on the ground it is the axis of the city that is nearest to where he looks.
  void slide(Edit &e, int across, int ahead, float step, vec3 d, bool grid) {
    const DecalFrame f(e.p, e.out, 0);
    vec3 u = f.u;
    if (side(e.out)) {
      const vec3 up = upOf(d);
      for (vec3 k : {f.r, f.r * -1.f, f.u * -1.f})
        if (dot(k, up) > dot(u, up) + 1e-4f) u = k;
    }
    const vec3 r = cross(u, f.n);
    vec3 q = e.p + (u * (float)ahead + r * (float)across) * step;
    if (grid) {
      auto off = [](float v) { return roundf(v * 2) * .5f - v; };
      q += f.r * off(dot(q, f.r)) + f.u * off(dot(q, f.u));
    }
    vec3 m = f.n;
    if (settle(q, m)) m = steady(q, m, reach(e));
    if (dot(m, f.n) < .9999f) e.yaw = DecalFrame::turnFor(m, DecalFrame(e.p, e.out, e.yaw).u), e.out = m;  // the ground goes up here: it stays as it was turned
    e.p = q;
  }
  // The decal at the cross: the one on top. One that sticks to nothing any more is found where it was.
  const Edit *under(vec3 eye, vec3 d, float far) const {
    const Edit *o = nullptr, *bare = nullptr;
    for (const Edit &e : gLevel.list) {
      if (e.kind != ED_DECAL) continue;
      const DecalFrame f(e.p, e.out, e.yaw);
      auto in = [&](vec3 q) { return fabsf(dot(q - e.p, f.r)) <= e.size.x * .5f && fabsf(dot(q - e.p, f.u)) <= e.size.y * .5f; };
      const float z = dot(p - e.p, f.n), k = dot(d, f.n);
      if (on && dot(n, f.n) > .35f && z > -Kit::behind(e) && z < Kit::before(e) && in(p)) o = &e;
      if (k > -.02f) continue;
      const float t = dot(e.p - eye, f.n) / k;
      if (t > 0 && t < far + .3f && in(eye + d * t) && lost(e)) bare = &e;
    }
    return o ? o : bare;
  }
  // Whether there is nothing below a decal any more, as far as the city is loaded: then nobody sees it. It comes back with its surface.
  static bool lost(const Edit &e) {
    bool any = false;
    for (const auto &t : W.tile) {
      if (!sticks(*t, e) || (t->kind == TK_EDIT && t->plan.empty())) continue;
      if (t->state != Tile::LIVE || t->next || t->got != t->want) return false;
      if (std::find(t->hid.begin(), t->hid.end(), e.id) != t->hid.end()) return false;
      any = true;
    }
    return any;
  }

  // ---- the keys ----
  static float size(float v) { return clampf(Level::neat(v), Decals::LEAST, Decals::LARGEST); }
  // which: as in PanelKey. d: how many steps
  void shape(Edit &e, int which, int d) {
    const float step = std::max(e.size.x, e.size.y) > 5 ? .2f : std::max(e.size.x, e.size.y) > 1 ? .1f : .05f;
    if (which == PK_LONG) {
      const float now = std::max(e.size.x, e.size.y), least = std::min(e.size.x, e.size.y);
      const float k = clampf((now + d * step) / now, Decals::LEAST / least, Decals::LARGEST / now);
      e.size.x = size(e.size.x * k), e.size.y = size(e.size.y * k);
    }
    if (which == PK_HIGH) e.size.y = size(e.size.y + d * step);
    if (which == PK_WIDE) e.size.x = size(e.size.x + d * step);
    if (which == PK_LIFT) e.wear = std::max(0, std::min(100, e.wear + 5 * d));
    if (which == PK_FADE) e.fade = std::max(10, std::min(100, e.fade + 5 * d));
    if (which == PK_EDGE && Decals::lettering(e.what)) e.edge = (e.edge + d + EDGES) % EDGES;
    if (which == PK_INK && DECALS[e.what].ink >= 0) {
      const std::vector<int> &v = inks();
      int best = 0;
      auto far = [&](int i) { return len2(rgb((unsigned)v[(size_t)i]) - rgb((unsigned)e.ink)); };
      for (int i = 1; i < (int)v.size(); i++)
        if (far(i) < far(best)) best = i;
      const int m = (int)v.size();
      e.ink = v[(size_t)((best + d + m) % m)];
    }
    keep(e);
  }
  // Another text: the letters stay as large as they are, and as much stretched.
  void write(Edit &e, const std::string &s) {
    const float k = e.size.x / (e.size.y * Kit::textShape(e.what, e.text));
    e.text = s;
    e.size.x = e.size.y * k * Kit::textShape(e.what, s);
    if (const float over = e.size.x / Decals::LARGEST; over > 1) e.size.x /= over, e.size.y /= over;
    if (e.size.x < Decals::LEAST) e.size.x = Decals::LEAST;
    e.size = {size(e.size.x), size(e.size.y), 0};
    keep(e);
  }

  // ---- how it looks before it is put down ----
  static float shape(Edit e, GpuMesh &to) {  // returns how much of it has something below it
    Mesh m;
    std::vector<uint8_t> under_;
    e.id++;  // or it would be left out like the one in the level: see Renderer::gone
    Kit::cut(e, skins.near(e), m, 0, &under_);
    to.free();
    if (const Cooked c = cook(m, 0, false); !c.i.empty()) to.commit(c);
    return (float)std::count(under_.begin(), under_.end(), 1) / (float)under_.size();
  }
  void see(const Edit &e) {
    sure = skins.want(e.p, 8 + .5f * len(vec2{e.size.x, e.size.y}));
    if (castAt == skins.version && cast == e) return;
    castAt = skins.version, cast = e;
    covered = shape(e, ghost);
  }
  // It takes a moment until its tiles are built again. Until then it is drawn like this, and as it was before it is not seen.
  GpuMesh fresh_;
  Edit laid;
  void lay(int id) {
    if (const Edit *e = gLevel.find(id); e && e->kind == ED_DECAL) laid = *e, shape(laid, fresh_);
  }
  void draw(const Edit *hand) {  // before the picture is made. hand: what he is changing, or nullptr
    auto hide = [](const Edit &e) { R.gone = {e.p.x, e.p.y, e.p.z, len(e.size) + 2}, R.goneId = e.id & 255; };
    R.gone = {};
    if (laid.id) {
      auto old = [&](const auto &t) { return t->state == Tile::LIVE && t->got != t->want && sticks(*t, laid); };
      if (!gLevel.find(laid.id) || std::none_of(W.tile.begin(), W.tile.end(), old)) laid.id = 0;
    }
    if (laid.id) {
      hide(laid), R.gone.w += 30;  // it may have been moved so far
      if (fresh_.n) R.stuck.push_back(&fresh_);
    }
    if (!hand) return;
    if (const Edit *q = hand->id ? gLevel.find(hand->id) : nullptr) hide(*q);
    if (ghost.n) R.stuck.push_back(&ghost);
  }
  std::string worry(bool &bad) const {
    bad = false;
    if (!sure || covered > .96f) return "";
    if ((bad = covered <= 0)) return "There is nothing here that it could stick to.";
    return fmt("It reaches over an edge: %d%% of it has nothing to stick to.", std::max(1, (int)roundf((1 - covered) * 100)));
  }
};
