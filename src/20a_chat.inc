// ============================================================================
//  20a. CHAT
//      What the players write to each other: the line that is being typed, and
//      the last few that were said. The words come and go through 22a_session.
// ============================================================================

// What the game's lettering can show of s, without spaces at the ends.
static std::string plainText(const std::string &s, size_t most) {
  std::string o;
  for (char c : s)
    if (c >= 32 && c < 127 && o.size() < most) o += c;
  while (!o.empty() && o.back() == ' ') o.pop_back();
  while (!o.empty() && o[0] == ' ') o.erase(0, 1);
  return o;
}

struct Chat {
  static const size_t LONGEST = 100, KEPT = 6;  // letters in a message; messages that are remembered
  static const int KEY = 16;                    // Y, which mapKey leaves free. Numbers as in DeskEvent
  enum Took { NOT_MINE, TAKEN, ENTER };
  struct Line {
    int seat;
    std::string who, text;
    float t;  // seconds it has been on the screen
    float dur() const { return 7 + text.size() * .06f; }
  };
  std::deque<Line> line;
  std::string draft;
  bool open = false;  // letters are letters now, and steer nothing
  float hurry = 0;    // seconds for which he still reads that he is too fast
  bool keyed[128] = {}, stale = false;

  void add(int seat, const std::string &who, const std::string &text) {
    if (seat < 0 || seat >= SEATS || text.empty()) return;
    line.push_back({seat, who, text, 0});
    if (line.size() > KEPT) line.pop_front();
  }
  void shut() {
    open = false;
    draft.clear();
    hurry = 0;
  }
  void type(const char *s) {
    for (; s && *s; s++)
      if (*s >= 32 && *s < 127 && draft.size() < LONGEST) draft += *s;
  }
  // While somebody plays with others. A key that was down before the line opened, like the one that opens it, types nothing until it is pressed anew: stale is
  // for SDL, which sends the letters of a key by themselves, after it.
  Took event(const DeskEvent &e) {
    typedef DeskEvent E;
    const bool key = e.kind == E::KEY_DOWN && !e.cmd;
    if (!open) {
      if (!key || e.again || e.code != KEY) return NOT_MINE;
      shut();
      std::fill(keyed, keyed + 128, false);
      hud.help = false;  // the list of keys would lie under it
      return open = stale = true, TAKEN;
    }
    if (e.kind == E::SHIFTS) return TAKEN;
    if (e.kind == E::TEXT) {
      if (!stale && !e.cmd) type(e.text);
      return TAKEN;
    }
    if (!key) return NOT_MINE;
    bool &now = keyed[e.code & 127];
    now |= !e.again;
    stale = !now;
    if (stale) return TAKEN;
    if ((e.code == 36 || e.code == 76) && !e.again) return ENTER;
    if (e.code == 53)
      shut();
    else if (e.code == 51 || e.code == 117) {
      if (!draft.empty()) draft.pop_back();
    } else if (e.code != 36 && e.code != 76)
      type(e.text);
    return TAKEN;
  }

  // Lines that fit into room. A word that is too long for one is cut.
  static std::vector<std::string> fold(const std::string &s, float z, float room) {
    std::string o;
    float w = 0;
    for (char c : s) {
      const float k = ink.width(FN_BODY, z, std::string(1, c));
      if (c == ' ')
        w = 0;
      else if ((w += k) > room * .95f)
        o += ' ', w = k;
      o += c;
    }
    return ink.wrap(FN_BODY, z, o, room);
  }
  // Above the radar and the names of places, the newest at the bottom.
  void draw(float dt, float x = 30, float up = 292) {  // up: how far above the foot of the picture it ends
    hurry = std::max(0.f, hurry - dt);
    for (Line &l : line) l.t += dt;
    const float z = 18, step = 23, room = std::min(ink.W * .3f, 350.f);
    float y = ink.H - up;
    const Ink::Fx rim = Hud::ol(2);
    auto put = [&](const std::string &who, unsigned col, const std::string &text, float a, bool caret) {
      const float ww = ink.width(FN_CAPS, z * .92f, who) + 8;
      std::vector<std::string> v = fold(text, z, room - ww);
      if (v.empty()) v.push_back("");
      const float h = (float)v.size() * step;
      y -= h;
      ink.shade(x - 10, y - 1, room + 20, h + 2, 8, 9, Ink::C(Ink::NIGHT, .5f * a));
      hud.take(x, y, room, h);
      ink.text(FN_CAPS, z * .92f, x, y + step * .5f, Ink::C(col, a), who, -1, rim);
      for (size_t i = 0; i < v.size(); i++) ink.text(FN_BODY, z, x + ww, y + (i + .5f) * step, Ink::C(0xffffff, a), v[i], -1, rim);
      if (caret) ink.box(x + ww + ink.width(FN_BODY, z, v.back()) + 2, y + h - step + 3, 2, step - 6, 0, Ink::C(Ink::CAB, a));
      y -= 4;
    };
    if (open) {
      const float w = 12 + ink.keyW("ENTER", 12) + 50 + ink.keyW("ESC", 12);
      if (hurry > 0)
        ink.text(FN_BODY, 15, x, y - 11, Ink::C(Ink::CAB), "Not so fast. Try again in a moment.", -1, rim);
      else {
        ink.key(x, y - 11, "ENTER", 12);
        ink.text(FN_BODY, 15, x + ink.keyW("ENTER", 12) + 7, y - 11, Ink::C(Ink::PAPER), "Send", -1, rim);
        ink.key(x + w - ink.keyW("ESC", 12), y - 11, "ESC", 12);
        ink.text(FN_BODY, 15, x + w + 7, y - 11, Ink::C(Ink::PAPER), "Close", -1, rim);
        ink.text(FN_BODY, 15, x + room, y - 11, Ink::C(Ink::PAPER, .7f), fmt("%d", (int)(LONGEST - draft.size())), 1, rim);
      }
      y -= 28;
      put("SAY:", Ink::CAB, draft, 1, fmodf(hud.t, 1) < .6f);
    }
    for (size_t i = line.size(); i-- > 0;) {
      const Line &l = line[i];
      const float a = open ? 1 : sat(l.t * 6) * sat((l.dur() - l.t) * 2) * (1 - hud.helpA);
      if (a > .01f) put(l.who + ":", MAN_COL[l.seat], l.text, a, false);
    }
  }
};
static Chat chat;
