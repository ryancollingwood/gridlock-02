// ============================================================================
//  22f. THE PANELS OF THE LEVEL EDITOR
//      What stands round the picture while somebody builds: the level, a rail
//      of tools, an inspector for what is in his hand, a strip with the few
//      keys that matter now, and sizes at the thing itself. What to show is
//      worked out by Editor::panel; here it is only drawn.
// ============================================================================

enum PanelKey { PK_LONG, PK_HIGH, PK_WIDE, PK_LIFT, PK_TURN };  // which pair of keys changes a value: U O, K I, N M, G H, J L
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
struct EditorPanels {
  static constexpr float RIM = 20, TOP = 18, RAIL = 80, INSPECT = 292, CELL = 58;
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
  void rail(float y, const std::vector<Tool> &tools, int now, bool full) {
    const Box b{RIM, y, RAIL, (tools.size() + 1) * CELL + 38};
    plate(b);
    for (int i = -1; i < (int)tools.size(); i++) {
      const float t = y + 4 + (i + 1) * CELL, x = RIM + RAIL * .5f;
      const bool on = i < 0 ? !full : full && i == now;
      const vec4 c = Ink::C(on ? Ink::NIGHT : Ink::PAPER);
      if (on) ink.box(RIM + 5, t, RAIL - 10, CELL - 2, 6, Ink::C(Ink::CAB));
      if (!on && i == now) ink.box(RIM + 5, t, RAIL - 10, CELL - 2, 6, Ink::C(0x34313b), {0, 0, 0, -1}, 1.6f, Ink::C(Ink::CAB));  // what he goes back to
      ink.icon(i < 0 ? (int)IC_SELECT : tools[(size_t)i].icon, x, t + 15, 21, c);
      ink.text(FN_BODY, 15, x, t + 33, c, i < 0 ? "Select" : tools[(size_t)i].name, 0);
      ink.text(FN_CAPS, 11, x, t + 48, Ink::C(on ? Ink::NIGHT : Ink::PAPER, on ? 1 : .6f), i < 0 ? "RMB" : std::to_string(i + 1), 0);
    }
    const float t = y + b.h - 17, w = ink.keyW("?", 11);
    ink.key(RIM + 12, t, "?", 11);
    ink.text(FN_BODY, 14, RIM + 12 + w + 7, t + .5f, Ink::C(Ink::PAPER), "Keys");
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
