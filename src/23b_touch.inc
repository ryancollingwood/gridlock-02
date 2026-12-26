// ============================================================================
//  23b. TOUCH
//      A stick and buttons on the glass. They press the same keys as a
//      keyboard does, so the rules know nothing of them. The left thumb steers
//      wherever it lands, the right one looks around or presses. What there is
//      to press depends on what the player is doing.
// ============================================================================

struct Touch {
  enum { NEXT_WEAPON = -2, NONE = -1 };
  struct Pad {
    int key;
    float x, y, r;
    const char *word;
    unsigned face;
  };
  struct Finger {
    long long id;
    enum Role { STICK, LOOK, PRESS, IDLE } role;
    int key;
    vec2 from, at;
  };
#ifdef __ANDROID__
  bool on = true;
#else
  bool on = false;  // from the first finger until the next key
#endif
  std::vector<Pad> pads;
  std::vector<Finger> fingers;
  vec2 rest{0, 0};  // where the stick is shown when nobody holds it; 0: not chosen yet
  float spread = 0;
  static constexpr float R0 = 78;

  static const Hero &me() { return gSeat->hero; }
  static int source(int key) {
    for (int c = 0; c < SRC_N; c++)
      if (mapKey(c) == key) return c;
    return -1;
  }
  static float tall() { return inGame() ? ink.tallNow(ink.pw, ink.ph) : game.mode == Game::EDIT ? 720.f : front.tall(); }
  static vec2 canvas(float x, float y) { return {x * tall() * ink.pw / std::max(1, ink.ph), y * tall()}; }  // x and y as shares of the picture
  static bool inGame() { return game.mode == Game::PLAY || game.mode == Game::REPLAY; }
  static bool chartOpen() { return !inGame() && front.page == Front::CHART; }

  // The buttons under the right thumb for one way of getting about. x and y: from the right and the lower edge.
  static std::vector<Pad> thumb(int g) {
    const Hero &h = me();
    std::vector<Pad> o;
    auto big = [&](int key, float dx, float dy, float r, const char *word, unsigned face = Ink::NIGHT) { o.push_back({key, dx, dy, r, word, face}); };
    switch (g) {
      case GU_FOOT:
        big(K_OLLIE, 82, 84, 52, "JUMP");
        big(K_KICK, 196, 72, 46, h.weapon >= WP_PISTOL ? "FIRE" : h.weapon ? "SWING" : "PUNCH");
        big(K_ENTER, 84, 200, 46, "RIDE", Ink::CAB);
        big(K_BOARD, 186, 178, 42, "BOARD");
        big(K_ACT, 296, 74, 38, "USE", Ink::GO);
        big(K_Q, 282, 168, 38, "AIM");
        break;
      case GU_BOARD:
        big(K_OLLIE, 82, 84, 54, "OLLIE", Ink::CAB);
        big(K_KICK, 194, 64, 40, "KICK");
        big(K_HEEL, 186, 158, 40, "HEEL");
        big(K_SHOVE, 92, 200, 40, "SHOVE");
        big(K_TRE, 282, 62, 34, "360");
        big(K_INDY, 272, 146, 34, "GRAB");
        big(K_MANUAL, 182, 246, 36, "MANUAL");
        big(K_BOARD, 86, 290, 34, "OFF");
        big(K_ACT, 362, 62, 32, "HANG", Ink::GO);
        big(K_ENTER, 354, 142, 34, "RIDE", Ink::CAB);
        break;
      case GU_BMX:
        big(K_OLLIE, 82, 84, 54, "HOP", Ink::CAB);
        big(K_KICK, 194, 64, 40, "BAR");
        big(K_HEEL, 186, 158, 40, "WHIP");
        big(K_SHOVE, 92, 200, 40, "TABLE");
        big(K_TRE, 282, 62, 34, "SUPER");
        big(K_MANUAL, 272, 146, 36, "MANUAL");
        big(K_ENTER, 182, 246, 34, "OFF");
        break;
      case GU_MOTO:
      case GU_CAR:
        big(K_UP, 82, 190, 54, "GAS", Ink::GO);
        big(K_DOWN, 82, 70, 48, "BRAKE", Ink::STOP);
        big(K_OLLIE, 190, 126, 44, "SLIDE");
        big(K_ENTER, 280, 62, 38, "OUT", Ink::CAB);
        if (g == GU_MOTO) {
          big(K_MANUAL, 196, 226, 38, "WHEELIE");
          big(K_KICK, 282, 156, 36, "HEELS");
          big(K_TRE, 366, 100, 34, "SUPER");
        } else {
          big(K_HORN, 282, 152, 34, "HORN");
          big(K_RESET, 366, 100, 36, "FLIP", Ink::CAB);
        }
        break;
      case GU_SWIM: big(K_OLLIE, 82, 84, 54, "CLIMB", Ink::CAB); break;
      default: break;
    }
    return o;
  }
  // Whether there is something for a button to do.
  static bool useful(int g, int key) {
    const Hero &h = me();
    if (key == K_Q) return h.weapon != WP_FISTS;
    if (key == K_RESET) return h.veh >= 0 && cars.v[h.veh].up().y < .7f;
    if (key == K_ENTER && (g == GU_FOOT || g == GU_BOARD)) return hud.rideA > .3f;
    return true;
  }
  void layout() {
    pads.clear();
    const float H = tall(), W = H * ink.pw / std::max(1, ink.ph), xr = W - ink.inR * W;
    if (chartOpen()) {
      pads.push_back({K_PAUSE, xr - 74, H - 104, 44, "CLOSE", Ink::CAB});
      if (gSeat->dash.pinOn) pads.push_back({K_X, xr - 184, H - 104, 50, "CLEAR PIN", Ink::NIGHT});
      return;
    }
    if (game.mode == Game::REPLAY) {
      pads.push_back({K_REPLAY, xr - 190, H - 190, 46, "ANGLE", Ink::NIGHT});
      pads.push_back({K_OLLIE, xr - 82, H - 190, 50, "BACK", Ink::CAB});
      return;
    }
    if (game.mode != Game::PLAY || missions.job.talking()) return;
    const Hero &h = me();
    const int g = Hud::guide(h.mode, h.veh);
    if (!h.dead && !h.busted)
      for (Pad p : thumb(g))
        if (useful(g, p.key)) {
          p.x = xr - p.x;
          p.y = H - p.y;
          pads.push_back(p);
        }
    // under the corner with the money
    float x = xr - 28 - 23;
    auto small = [&](int key, const char *word, unsigned face = Ink::NIGHT) {
      pads.push_back({key, x, hud.cornerY + 32, 24, word, face});
      x -= 56;
    };
    small(K_PAUSE, "PAUSE");
    small(K_CAM, "VIEW");
    small(K_REPLAY, "TAPE");
    if (g == GU_CAR || g == GU_MOTO) small(K_MUSIC, "RADIO");
    if (!gSeat->dash.tip.compare(0, 2, "T:") && gSeat->dash.tipT > 0) small(K_T, "RETRY", Ink::CAB);
    // the weapon and the round map are buttons too, but have a look of their own
    if (!h.riding()) pads.push_back({NEXT_WEAPON, xr - 28 - 32, 56, 36, "", 0});
    const vec2 m = mapAt(W);
    if (g != GU_BOARD && g != GU_BMX) pads.push_back({K_METHOD, m.x, m.y, 62, "", 0});  // in the air the same key is a grab
  }
  static vec2 mapAt(float W) { return {28 + ink.inL * W + 60, 28 + 60}; }
  int over(vec2 p) const {  // the nearest pad under a finger, with a margin for thumbs
    int best = -1;
    float d = 1e9f;
    for (size_t i = 0; i < pads.size(); i++) {
      const float q = len(p - vec2{pads[i].x, pads[i].y}) - pads[i].r;
      if (q < 9 && q < d) d = q, best = (int)i;
    }
    return best;
  }
  // The words on the buttons take the place of keys in what the game says: "Press RIDE to get in".
  static std::string say(const std::string &key);

  // How far to lean for a thumb so many rings from the middle: gently at first, all the way at the ring.
  static float leanOf(float x) {
    const float q = sat((fabsf(x) - .08f) / .92f);
    return sgn(x) * powf(q, 1.6f);
  }
  void steer(Held &held, Input &in) {
    bool k[5] = {};
    in.lean = 0;
    for (auto &f : fingers) {
      if (f.role != Finger::STICK) continue;
      const vec2 d = f.at - f.from;
      const float l = len(d) / R0;
      const bool wheel = gSeat->hero.mode == PM_CAR || (gSeat->hero.mode == PM_BIKE && Hud::guide(PM_BIKE, gSeat->hero.veh) == GU_MOTO);
      in.lean = leanOf(d.x / R0);
      if (l < .22f) continue;
      const float x = d.x / R0, y = d.y / R0, e = std::max(.22f, .38f * std::min(1.f, l));
      const float go = wheel ? .35f : e;  // forwards is gas and backwards the brake, beside the pads; steering alone should not touch them
      k[0] = y < -go, k[1] = y > go, k[2] = x < -(wheel ? .24f : e), k[3] = x > (wheel ? .24f : e);
      k[4] = l > 1.25f && (gSeat->hero.mode == PM_FOOT || gSeat->hero.mode == PM_SWIM);  // pushed beyond the ring: run
    }
    for (auto &f : fingers)  // GAS and BRAKE as buttons win over the opposite on the stick, or neither would do anything
      if (f.role == Finger::PRESS) k[0] &= f.key != K_DOWN, k[1] &= f.key != K_UP;
    for (int i = 0; i < 5; i++) {
      bool other = false;
      for (auto &f : fingers) other |= f.role == Finger::PRESS && f.key == K[i];
      if (k[i] != was[i] && !other) held.set(source(K[i]), k[i], in);
      was[i] = k[i];
    }
  }
  static constexpr int K[5] = {K_UP, K_DOWN, K_LEFT, K_RIGHT, K_MANUAL};
  bool was[5] = {};  // which of them the stick holds
  void none() {
    for (auto &f : fingers) f.role = Finger::IDLE;
    memset(was, 0, sizeof was);
  }
  void tap(int key, Held &held, Input &in) {
    held.set(source(key), true, in);
    held.set(source(key), false, in);
  }

  void down(long long id, float x, float y, Held &held, Input &in) {
    if (!on) in.lean = 0;  // the mouse lets go when the fingers take over
    on = true;
    ink.glass = true;
    up(id, held, in);
    layout();
    const vec2 p = canvas(x, y);
    Finger f{id, Finger::IDLE, NONE, p, p};
    const int i = over(p);
    if (game.mode == Game::PLAY && missions.job.talking())
      tap(K_OLLIE, held, in);  // on with the talk
    else if (i >= 0) {
      if (pads[i].key == NEXT_WEAPON) {
        int w = gSeat->hero.weapon;
        do w = (w + 1) % WP_N;
        while (!gSeat->hero.has[w]);
        tap(K_1 + w, held, in);
      } else {
        f.role = Finger::PRESS;
        f.key = pads[i].key;
        held.set(source(f.key), true, in);
      }
    } else if (game.mode == Game::PLAY) {
      bool steering = false;
      for (auto &o : fingers) steering |= o.role == Finger::STICK;
      if (p.x < canvas(1, 0).x * .40f && p.y > 190 && !steering) {
        f.role = Finger::STICK;
        rest = p;
      } else
        f.role = Finger::LOOK;
    }
    fingers.push_back(f);
    if (f.role == Finger::PRESS) steer(held, in);
    if (chartOpen() && fingers.size() > 1) chart.pinched = true;  // two fingers set no pin, even if they never move
    spread = 0;
  }
  void move(long long id, float x, float y, Held &held, Input &in) {
    const vec2 p = canvas(x, y);
    for (auto &f : fingers)
      if (f.id == id) {
        if (f.role == Finger::LOOK && game.mode == Game::PLAY) {
          in.mx += (p.x - f.at.x) * 1.25f;
          in.my += (p.y - f.at.y) * 1.25f;
        }
        f.at = p;
        if (f.role == Finger::STICK) {  // the ring follows a thumb that wanders off
          const vec2 d = p - f.from;
          if (const float l = len(d), far = R0 * 1.6f; l > far) f.from = p - d * (far / l);
          rest = f.from;
          steer(held, in);
        }
      }
    if (chartOpen() && fingers.size() == 2) {
      const float s = std::max(20.f, len(fingers[0].at - fingers[1].at));
      if (spread > 0) front.wheel += logf(s / spread) / .12f;
      spread = s;
      chart.between = (fingers[0].at + fingers[1].at) * .5f;
      if (!chart.pinch) chart.betweenWas = chart.between;  // each pinch begins at its own middle
      chart.pinch = true;
    }
  }
  void up(long long id, Held &held, Input &in) {
    for (size_t i = 0; i < fingers.size(); i++)
      if (fingers[i].id == id) {
        const Finger f = fingers[i];
        fingers.erase(fingers.begin() + (long)i);
        if (f.role == Finger::STICK || f.role == Finger::PRESS) steer(held, in);
        if (f.role == Finger::PRESS) {
          bool more = false;
          for (auto &o : fingers) more |= o.role == Finger::PRESS && o.key == f.key;
          for (int k = 0; k < 5; k++) more |= was[k] && K[k] == f.key;
          if (!more) held.set(source(f.key), false, in);
        }
        break;
      }
    spread = 0;
    chart.pinch = false;
  }

  void paint(GLuint fb, int pw, int ph) {
    if (!on) return;
    ink.begin(fb, pw, ph, tall());
    layout();
    const vec4 paper = Ink::C(Ink::PAPER);
    if (game.mode == Game::PLAY && !missions.job.talking()) {
      if (rest.x <= 0 || rest.y > ink.H || rest.x > ink.W) rest = {Hud::left() + 130, ink.H - 150};
      const Finger *s = nullptr;
      for (auto &f : fingers)
        if (f.role == Finger::STICK) s = &f;
      const vec2 c = s ? s->from : rest;
      Ink::Dim d(ink, s ? .8f : .35f);
      ink.disc(c.x, c.y, R0, Ink::C(Ink::NIGHT, .35f));
      ink.ring(c.x, c.y, R0, 2.4f, paper);
      vec2 k = s ? s->at - s->from : vec2{0, 0};
      if (const float l = len(k); l > R0) k = k * (R0 / l);
      ink.disc(c.x + k.x, c.y + k.y, 32, Ink::C(Ink::PAPER, .75f));
    }
    for (auto &p : pads) {
      if (!p.face) continue;
      bool held = false;
      for (auto &f : fingers) held |= f.role == Finger::PRESS && f.key == p.key;
      const bool dark = p.face == Ink::NIGHT;
      ink.disc(p.x, p.y, p.r, Ink::C(held ? Ink::PAPER : p.face, held ? .85f : dark ? .5f : .62f));
      ink.ring(p.x, p.y, p.r, 2, Ink::C(Ink::PAPER, .7f));
      ink.fit(FN_CAPS, p.r * .52f, p.x, p.y, Ink::C(held || !dark ? Ink::NIGHT : Ink::PAPER), p.word, p.r * 1.65f, 0);
    }
    ink.flush();
  }
};
static Touch touch;
inline std::string Touch::say(const std::string &key) {
  if (!touch.on) return "";
  const int g = ink.guide >= 0 ? ink.guide : Hud::guide(gSeat->hero.mode, gSeat->hero.veh);
  const bool wheel = g == GU_CAR || g == GU_MOTO;
  if (key == "ESC") return "X";
  if (key == "WASD" || key == "A" || key == "D") return "STICK";
  if (key == "W" || key == "S") return wheel ? key == "W" ? "GAS" : "BRAKE" : "STICK";
  if (key == "MOUSE") return g == GU_BOARD ? "" : "DRAG";  // on the board the stick does that
  if (key == "SHIFT" && (g == GU_FOOT || g == GU_SWIM)) return "STICK FAR";
  if (key == "M" && (ink.guide < 0 || (g != GU_BOARD && g != GU_BMX && !wheel))) return "MAP";
  if (key == "C") return "VIEW";
  if (key == "P") return "PAUSE";
  if (key == "Z") return g == GU_TAPE ? "ANGLE" : "TAPE";
  if (key == "T") return "RETRY";
  if (key == "B") return wheel ? "RADIO" : "";
  if (key == "SPACE" && g == GU_TAPE) return "BACK";
  if (key.size() == 1 && isdigit((unsigned char)key[0])) return g == GU_FOOT ? "BADGE" : "";
  static const std::pair<const char *, int> KEY[] = {{"SPACE", K_OLLIE}, {"SHIFT", K_MANUAL}, {"F", K_ENTER}, {"G", K_BOARD}, {"H", K_HORN}, {"E", K_ACT}, {"Q", K_Q},
                                                     {"R", K_RESET},     {"J", K_KICK},       {"K", K_HEEL},  {"L", K_SHOVE}, {"U", K_TRE},  {"N", K_INDY}};
  for (auto &k : KEY)
    if (key == k.first)
      for (auto &p : thumb(g))
        if (p.key == k.second) return p.word;
  if (ink.guide < 0)  // something he can do only when he has got off again
    for (auto &k : KEY)
      if (key == k.first)
        for (auto &p : thumb(GU_FOOT))
          if (p.key == k.second) return p.word;
  return "";
}
