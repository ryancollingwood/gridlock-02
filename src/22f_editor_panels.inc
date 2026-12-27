// ============================================================================
//  22f. THE PANELS OF THE LEVEL EDITOR
//      What stands round the picture while somebody builds: the level, a rail
//      of tools, an inspector for what is in his hand, a strip with the few
//      keys that matter now, and sizes at the thing itself. What to show is
//      worked out by Editor::panel; here it is only drawn.
// ============================================================================

enum PanelKey { PK_LONG, PK_HIGH, PK_WIDE, PK_LIFT, PK_TURN, PK_INK, PK_FADE, PK_EDGE };  // which pair of keys changes a value: U O, K I, N M, G H, J L, [ ], , . and ;
struct PanelRow {
  std::string name, value;
  float share = -1;                             // where the value lies between its least and its most; -1: there is no such thing
  const char *less = nullptr, *more = nullptr;  // its keys. less alone: one key goes through all it can be; none: it is only told
  int which = -1;                               // a PanelKey
  int paint = -1;                               // a colour to be shown instead of words
};
struct Panel {
  std::string title, about, worry;  // without a title there is no inspector
  bool bad = false;                 // worry: it cannot be done, and not only a warning
  std::vector<PanelRow> row;
  std::vector<KeyRow> strip;  // most important first
};
// One entry of the catalogue: all that a tool has.
struct Goods {
  std::string head, name;  // head: what stands above it, if it begins a new part of the list
  int piece = -1;          // a picture of it, by a number of its own: a PieceKind,
  std::function<void(Kit &)> model;  // or what this builds
  Edit decal;                    // or this one, if it is a decal
  int paint = -1;                // a colour beside its name
  bool pictured() const { return piece >= 0 || decal.kind == ED_DECAL; }
  bool on = false, off = false;  // on: it is in his hand. off: it cannot be had now
};
// The catalogue and the pointer over it. It is open as long as TAB is held; what has been clicked is dealt with in Editor::step.
struct Tray {
  enum { NOWHERE = -1, SELECT = 100, TOOL = 101, KEYS = 900, GOODS = 1000 };  // what lies where: TOOL and GOODS are the first of several
  bool open = false;
  Spots spots;
  Roll roll;
  vec2 share{-1, -1};  // where the pointer is, as a share of the picture
  vec2 size{1, 1};     // of the canvas that the spots were drawn on
  float wheel = 0;
  int click = NOWHERE;
  int shown = -1;  // the entry that was last rolled into sight, and the tool
  int tool = -1;
  vec2 mouse() const { return {share.x * size.x, share.y * size.y}; }
  int over() const { return spots.at(mouse()); }
  void show() {
    if (open) return;
    *this = Tray();
    open = true;
  }
  void point(float x, float y) { share = {x, y}; }
  void press() {
    if (const int i = over(); i >= 0) click = i;
  }
  int clicked() {
    const int i = click;
    click = NOWHERE;
    return i;
  }
};
struct EditorPanels {
  static constexpr float RIM = 20, TOP = 18, RAIL = 80, INSPECT = 292, CELL = 58, SHELF = 334;
  struct Box {
    float x, y, w, h;
    bool meets(const Box &o, float gap = 0) const { return x < o.x + o.w + gap && o.x < x + w + gap && y < o.y + o.h + gap && o.y < y + h + gap; }
  };
  struct Label {  // a size at the thing
    int which;
    std::string text;
    Box b;
  };
  struct Tool {
    const char *name;
    int icon;
  };
  std::vector<Box> taken;     // where the panels lie in this picture
  std::vector<Label> labels;  // and the sizes
  float foot = 0;             // where the strip begins; what is said stands above it

  void begin() { taken.clear(), labels.clear(), foot = ink.H - 18; }
  void plate(const Box &b, float a = .84f) {
    ink.plate(b.x, b.y, b.w, b.h, a);
    taken.push_back(b);
  }
  // The name of the level, whether it is saved, and what is wrong with it. Returns how far down it reaches.
  float level(const std::string &name, bool unsaved, const std::string &wrong, const char *key) {
    const float n = std::min(210.f, ink.width(FN_STEN, 22, name)), most = 330;
    const float w = std::max(n + (unsaved ? 136 + ink.keyW("ENTER", 10.5f) : 0) + 28, wrong.empty() ? 0.f : std::min(most, ink.width(FN_BODY, 15, wrong) + 28));
    const float h = wrong.empty() ? 36 : 58;
    plate({RIM, TOP, w, h});
    ink.fit(FN_STEN, 22, RIM + 14, TOP + 19, Ink::C(Ink::CAB), name, 210);
    if (unsaved) {
      const float x = RIM + 14 + n + 16;
      ink.text(FN_BODY, 15, x, TOP + 19, Ink::C(Ink::PAPER), "Not saved yet");
      ink.key(x + 110, TOP + 18, "ENTER", 10.5f);
    }
    if (!wrong.empty()) ink.fit(FN_BODY, 15, RIM + 14, TOP + 43, Ink::C(0xffc27a), wrong, w - 28);
    const float s = modeSwitchW(key);
    taken.push_back({RIM + w + 10, TOP, s, 36});
    modeSwitch(RIM + w + 10, TOP, true, key);
    return TOP + h;
  }
  // now: the tool in use. full: it is in his hand; otherwise the hand is empty, and he selects.
  void rail(float y, const std::vector<Tool> &tools, int now, bool full, Tray &tray) {
    const float cell = std::min((float)CELL, (ink.H - 14 - y - 60) / (tools.size() + 1)), k = cell / CELL;  // ten tools are more than fit at their full size
    const Box b{RIM, y, RAIL, (tools.size() + 1) * cell + 60};
    plate(b);
    const int over = tray.open ? tray.over() : -1;
    for (int i = -1; i < (int)tools.size(); i++) {
      const float t = y + 4 + (i + 1) * cell, x = RIM + RAIL * .5f;
      const bool on = i < 0 ? !full : full && i == now;
      const int id = i < 0 ? (int)Tray::SELECT : Tray::TOOL + i;
      const vec4 c = Ink::C(on ? Ink::NIGHT : Ink::PAPER);
      if (tray.open) tray.spots.add(RIM + 5, t, RAIL - 10, cell - 2, id);
      if (!on && over == id) ink.box(RIM + 5, t, RAIL - 10, cell - 2, 6, Ink::C(0x4a4752));
      if (on) ink.box(RIM + 5, t, RAIL - 10, cell - 2, 6, Ink::C(Ink::CAB));
      if (!on && i == now) ink.box(RIM + 5, t, RAIL - 10, cell - 2, 6, Ink::C(0x34313b), {0, 0, 0, -1}, 1.6f, Ink::C(Ink::CAB));  // what he goes back to
      ink.icon(i < 0 ? (int)IC_SELECT : tools[(size_t)i].icon, x, t + 15 * k, 21 * k, c);
      ink.text(FN_BODY, 15 * sqrtf(k), x, t + 33 * k, c, i < 0 ? "Select" : tools[(size_t)i].name, 0);
      ink.text(FN_CAPS, 11, x, t + 48 * k, Ink::C(on ? Ink::NIGHT : Ink::PAPER, on ? 1 : .6f), i < 0 ? "RMB" : i == 9 ? "-" : std::to_string(i + 1), 0);
    }
    auto foot_ = [&](float t, const char *k, const char *s, bool lit) {
      ink.key(RIM + 9, t, k, 10.5f);
      ink.text(FN_BODY, 14, RIM + 9 + ink.keyW(k, 10.5f) + 5, t + .5f, Ink::C(lit ? Ink::CAB : Ink::PAPER), s);
    };
    foot_(y + b.h - 40, "TAB", "All", tray.open);
    foot_(y + b.h - 17, "?", "Keys", over == Tray::KEYS);
    if (tray.open) tray.spots.add(RIM + 5, y + b.h - 28, RAIL - 10, 23, Tray::KEYS);
  }
  // A piece as it is built, seen from the side and above.
  struct Face3 {
    vec2 p[3];
    vec3 col;
    float far;
  };
  std::unordered_map<int, std::vector<Face3>> art;
  void piece(int what, const std::function<void(Kit &)> &model, const Box &b) {
    std::vector<Face3> &all = art[what];
    if (all.empty()) {
      Kit k;
      if (model)
        model(k);
      else {
        Edit e;
        e.kind = ED_PIECE, e.what = what, e.size = PIECES[what].size;
        k.piece(e);
      }
      const vec3 to = norm(vec3{-.62f, .55f, .75f}), r = norm(cross(vec3{0, 1, 0}, to)), u = cross(to, r), sun = norm(vec3{-.2f, 1, .6f});  // to: to the eye
      vec2 lo{1e9f, 1e9f}, hi{-1e9f, -1e9f};
      for (size_t i = 0; i + 2 < k.mesh.i.size(); i += 3) {
        const Vtx *v[3] = {&k.mesh.v[k.mesh.i[i]], &k.mesh.v[k.mesh.i[i + 1]], &k.mesh.v[k.mesh.i[i + 2]]};
        const vec3 n = norm(v[0]->n + v[1]->n + v[2]->n);
        if (dot(n, to) <= .01f) continue;
        Face3 f;
        f.far = 0;
        for (int j = 0; j < 3; j++) {
          f.p[j] = {dot(v[j]->p, r), -dot(v[j]->p, u)}, f.far += dot(v[j]->p, to);
          lo = {std::min(lo.x, f.p[j].x), std::min(lo.y, f.p[j].y)}, hi = {std::max(hi.x, f.p[j].x), std::max(hi.y, f.p[j].y)};
        }
        const float s = (.45f + .6f * sat(dot(n, sun))) / 255;
        f.col = vec3{(float)v[0]->c[0], (float)v[0]->c[1], (float)v[0]->c[2]} * s;
        all.push_back(f);
      }
      const float z = 1 / std::max(.01f, std::max(hi.x - lo.x, (hi.y - lo.y) * 2.2f));  // in a frame one wide and as high as the one below
      for (Face3 &f : all)
        for (vec2 &p : f.p) p = (p - (lo + hi) * .5f) * z;
      std::sort(all.begin(), all.end(), [](const Face3 &a, const Face3 &c) { return a.far < c.far; });
    }
    const float z = std::min(b.w, b.h * 2.2f);
    const vec2 m{b.x + b.w * .5f, b.y + b.h * .5f};
    for (const Face3 &f : all) ink.tri(m + f.p[0] * z, m + f.p[1] * z, m + f.p[2] * z, {sat(f.col.x), sat(f.col.y), sat(f.col.z), 1});
  }
  // A decal as somebody sees it who stands before it, new, on a wall that is dark or light, so that it can be seen whatever its colour is.
  void decal(const Edit &e, const Box &b) {
    const vec3 c = rgb((unsigned)e.ink);
    const bool own = DECALS[e.what].ink < 0, dark = own ? DECALS[e.what].how == DH_STAIN : c.x * .3f + c.y * .59f + c.z * .11f < .36f;
    ink.box(b.x, b.y, b.w, b.h, 3, Ink::C(dark ? 0xb4aea2 : own ? 0x77736e : 0x4c4a50));
    const float w = b.w - 8, h = b.h - 6, k = std::min(w / e.size.x, h / e.size.y);
    const float kx = std::max(k, 4 / e.size.x), ky = std::max(k, 4 / e.size.y);  // a line of eight metres would be thinner than a hair
    const vec2 m{b.x + b.w * .5f, b.y + b.h * .5f};
    for (const Kit::Patch &q : Kit::patches(e)) {
      const bool letter = q.flags & Kit::DF_LETTER, rim_ = q.flags & Kit::DF_RIM;
      const vec4 in = Ink::C(rim_ ? q.flags & Kit::DF_WHITE ? 0xf4f2ec : 0x15131a : own ? 0xffffff : (unsigned)e.ink, e.fade * .01f);
      ink.print(m.x + q.x0 * kx, m.y - q.y1 * ky, (q.x1 - q.x0) * kx, (q.y1 - q.y0) * ky, q.uv, in, !letter ? Ink::COLOURS : rim_ ? Ink::WHOLE : Ink::INSIDE);
    }
  }
  // Everything that the tool has, beside the rail. note: what to do first, if nothing of it can be had.
  void catalogue(float y, const std::string &title, const std::vector<Goods> &all, const std::string &note, bool wide, int tool, Tray &tray) {
    const float x = RIM + RAIL + 10, in = x + 10, room = SHELF - 28, gap = 6, w = wide ? room : (room - gap) * .5f, HEAD = 30;
    const std::vector<std::string> say_ = note.empty() ? std::vector<std::string>() : ink.wrap(FN_BODY, 15.5f, note, SHELF - 30);
    const float top = y + 42 + 20 * say_.size();
    std::vector<Box> at(all.size());  // where each lies, from the top of the list
    float yy = 0, tall_ = 0;
    int col = 0, on = -1;
    for (size_t i = 0; i < all.size(); i++) {
      const float h = all[i].pictured() ? 88 : 32;
      if (!all[i].head.empty()) yy += tall_ + HEAD, tall_ = 0, col = 0;
      if (col == (wide ? 1 : 2)) yy += tall_, tall_ = 0, col = 0;
      at[i] = {in + col * (w + gap), yy, w, h};
      tall_ = h + 4, col++;
      if (all[i].on) on = (int)i;
    }
    Roll &r = tray.roll;
    r.x0 = x, r.x1 = x + SHELF, r.y0 = top, r.y1 = std::min(ink.H - 116, top + yy + tall_);
    r.fit(yy + tall_);
    if (tray.tool != tool) r.at = 0, tray.tool = tool, tray.shown = -1;
    if (on >= 0 && on != tray.shown) {
      const float up = all[(size_t)on].head.empty() ? 0 : HEAD;
      r.show(at[(size_t)on].y - up - 36, at[(size_t)on].y + at[(size_t)on].h + 36);
      tray.shown = on;
    }
    r.at = clampf(r.at - tray.wheel * 36, 0, r.most), tray.wheel = 0;
    plate({x, y, SHELF, r.y1 - y + 8}, .92f);
    ink.fit(FN_STEN, 22, in + 4, y + 22, Ink::C(Ink::CAB), title, SHELF - 30);
    for (size_t i = 0; i < say_.size(); i++) ink.text(FN_BODY, 15.5f, in + 4, y + 46 + i * 20, Ink::C(0xffc27a), say_[i]);
    {
      Spots::Clip clip(tray.spots, r);
      for (size_t i = 0; i < all.size(); i++) {
        const Goods &g = all[i];
        const Box b{at[i].x, top + at[i].y - r.at, at[i].w, at[i].h};
        if (!g.head.empty()) ink.fit(FN_CAPS, 13, in + 4, b.y - 12, Ink::C(Ink::PAPER, .6f), g.head, room - 8);
        if (b.y > r.y1 || b.y + b.h < r.y0) continue;
        const int id = Tray::GOODS + (int)i;
        tray.spots.add(b.x, b.y, b.w, b.h, id);
        ink.box(b.x, b.y, b.w, b.h, 5, Ink::C(g.on ? Ink::CAB : tray.over() == id && !g.off ? 0x4a4752 : 0x2a2730));
        if (g.piece >= 0) piece(g.piece, g.model, {b.x + 14, b.y + 6, b.w - 28, b.h - 34});
        if (g.decal.kind == ED_DECAL) decal(g.decal, {b.x + 6, b.y + 6, b.w - 12, b.h - 36});
        if (g.paint >= 0) ink.box(b.x + b.w - 32, b.y + 7, 24, 18, 4, Ink::C((unsigned)g.paint), {0, 0, 0, -1}, 1, Ink::C(Ink::NIGHT));
        ink.fit(FN_BODY, 16, b.x + 9, b.y + b.h - 16, Ink::C(g.on ? Ink::NIGHT : Ink::PAPER, g.off ? .4f : 1), g.name, b.w - (g.paint >= 0 ? 44 : 18));
      }
    }
    r.more();
  }
  static float tall(const PanelRow &r) { return r.share >= 0 ? 48 : 30; }
  // lit: the PanelKey whose value has just been changed, or -1
  void inspector(const Panel &p, int lit) {
    if (p.title.empty()) return;
    const float x = ink.W - RIM - INSPECT, in = x + 16, end = x + INSPECT - 16;
    const std::vector<std::string> worry = p.worry.empty() ? std::vector<std::string>() : ink.wrap(FN_BODY, 16, p.worry, INSPECT - 44);
    float h = 62;
    for (const PanelRow &r : p.row) h += tall(r);
    if (!worry.empty()) h += 20 * worry.size() + 14;
    plate({x, TOP, INSPECT, h + 4});
    ink.fit(FN_STEN, 22, in, TOP + 21, Ink::C(Ink::CAB), p.title, INSPECT - 32);
    ink.fit(FN_BODY, 14.5f, in, TOP + 43, Ink::C(Ink::PAPER, .65f), p.about, INSPECT - 32);
    float y = TOP + 58;
    for (const PanelRow &r : p.row) {
      const bool on = r.which >= 0 && r.which == lit;
      const vec4 c = Ink::C(on ? Ink::CAB : Ink::PAPER);
      const float m = y + 14, k = 12;
      const float name = ink.fit(FN_BODY, 16.5f, in, m, Ink::C(Ink::PAPER), r.name, 130);
      if (r.share >= 0) {
        ink.text(FN_CAPS, 16, end, m, c, r.value, 1);
        const float a = in + ink.keyW(r.less, k) + 9, b = end - ink.keyW(r.more, k) - 9, s = m + 20, at = lerp(a + 5, b - 5, sat(r.share));
        ink.key(in, s, r.less, k), ink.key(end - ink.keyW(r.more, k), s, r.more, k);
        ink.box(a, s - 2, b - a, 4, 2, Ink::C(0x4a4752));
        ink.box(a, s - 2, at - a, 4, 2, Ink::C(Ink::CAB));
        ink.disc(at, s, 6, Ink::C(Ink::PAPER));
      } else {
        float e = end;
        if (r.more) e -= ink.keyW(r.more, k), ink.key(e, m, r.more, k), e -= 8;
        const float first = r.less ? ink.keyW(r.less, k) + 8 : 0, w = r.paint >= 0 ? 34 : ink.width(FN_CAPS, 15, r.value);
        const float room = std::max(20.f, e - first - in - name - 14);
        if (r.paint >= 0)
          ink.box(e - w, m - 9, w, 18, 4, Ink::C((unsigned)r.paint), {0, 0, 0, -1}, 1.2f, Ink::C(Ink::PAPER));
        else
          ink.fit(FN_CAPS, 15, e, m, c, r.value, room, 1);
        e -= std::min(w, room);
        if (r.less) ink.key(e - first, m, r.less, k);
      }
      y += tall(r);
    }
    for (size_t i = 0; i < worry.size(); i++) ink.text(FN_BODY, 16, in + 12, y + 16 + i * 20, Ink::C(p.bad ? 0xff8a7a : 0xffc27a), worry[i]);
    if (!worry.empty()) ink.box(in, y + 7, 4, 20 * worry.size() - 2, 2, Ink::C(p.bad ? 0xff5a4a : 0xffa24a));
  }
  void strip(const std::vector<KeyRow> &row) {
    if (row.empty()) return;
    const float k = 12, z = 17, gap = 22;
    float w = 28 - gap;
    for (const KeyRow &r : row) w += ink.keysW(r.k, k) + 8 + ink.width(FN_BODY, z, r.d) + gap;
    const Box b{(ink.W - w) * .5f, ink.H - 18 - 36, w, 36};
    plate(b);
    float x = b.x + 14;
    for (const KeyRow &r : row) {
      x += ink.keys(x, b.y + 18, r.k, k) + 8;
      ink.text(FN_BODY, z, x, b.y + 18.5f, Ink::C(Ink::PAPER), r.d);
      x += ink.width(FN_BODY, z, r.d) + gap;
    }
    foot = b.y;
  }
  void say(const std::string &s, unsigned c, float a) {
    const std::vector<std::string> v = ink.wrap(FN_BODY, 18, s, std::min(560.f, ink.W - 2 * RIM - 60));
    float w = 0;
    for (const std::string &q : v) w = std::max(w, ink.width(FN_BODY, 18, q));
    const Box b{(ink.W - w) * .5f - 16, foot - 10 - 24 * v.size() - 10, w + 32, 24 * v.size() + 10.f};
    Ink::Dim d(ink, a);
    plate(b);
    for (size_t i = 0; i < v.size(); i++) ink.text(FN_BODY, 18, ink.W * .5f, b.y + 17 + i * 24, Ink::C(c), v[i], 0);
  }
  // Every key of the tool in use, for whoever asks for it.
  void keys(float y, const std::vector<KeyRow> &row, const std::string &note) {
    const float x = RIM + RAIL + 10, h = 22;
    plate({x, y, 264, row.size() * h + 44}, .9f);
    for (size_t i = 0; i < row.size(); i++) {
      ink.keys(x + 12, y + 20 + i * h, row[i].k, 10.5f);
      ink.fit(FN_BODY, 14.5f, x + 100, y + 20 + i * h, Ink::C(Ink::PAPER), row[i].d, 154);
    }
    ink.fit(FN_BODY, 14, x + 12, y + 24 + row.size() * h, Ink::C(Ink::PAPER, .65f), note, 240);
  }
  // A size at the first of these places where it can be read: in the picture, not at the cross, not below a panel, not on another one. from: the middle of the
  // thing in the picture; the size stands on the far side of its edge, seen from there.
  void label(int which, const std::string &text, const std::vector<vec2> &at, vec2 from) {
    const float w = ink.width(FN_CAPS, 15, text) + 16, h = 24;
    for (float off : {8.f, 30.f})
      for (vec2 p : at) {
        const vec2 q = p - from;
        const float L = len(q);
        const vec2 d = L > 1 ? q * (1 / L) : vec2{0, 1}, m = p + d * (fabsf(d.x) * w * .5f + fabsf(d.y) * h * .5f + off);
        const Box b{m.x - w * .5f, m.y - h * .5f, w, h};
        if (b.x < 6 || b.y < 6 || b.x + w > ink.W - 6 || b.y + h > ink.H - 6 || b.meets({ink.W * .5f - 12, ink.H * .5f - 12, 24, 24})) continue;
        if (std::any_of(taken.begin(), taken.end(), [&](const Box &o) { return b.meets(o, 4); })) continue;
        if (std::any_of(labels.begin(), labels.end(), [&](const Label &o) { return b.meets(o.b, 3); })) continue;
        labels.push_back({which, text, b});
        return;
      }
  }
  void sizes(int lit) {
    for (const Label &l : labels) {
      const bool on = l.which == lit;
      ink.box(l.b.x, l.b.y, l.b.w, l.b.h, 5, Ink::C(on ? Ink::CAB : Ink::NIGHT, on ? 1 : .84f));
      ink.text(FN_CAPS, 15, l.b.x + l.b.w * .5f, l.b.y + l.b.h * .5f + .5f, Ink::C(on ? Ink::NIGHT : Ink::PAPER), l.text, 0);
    }
  }
};
