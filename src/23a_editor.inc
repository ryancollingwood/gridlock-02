// ============================================================================
//  23a. THE LEVEL EDITOR
//      Building in the running city: a camera that flies, a cross in the
//      middle of the picture that points, a shelf of things to put down. What
//      is changed goes through the workshop (city/09_level_edits.inc), which
//      knows the rules; here is only what a person at a screen needs.
// ============================================================================

struct Editor {
  enum Act { NOTHING, PLAY, PAUSE };
  static const int SHELVES = 2;
  struct Ware {
    EditKind kind;
    int what;
    const char *name;
  };
  static const char *shelfName(int i) {
    static const char *const N[SHELVES] = {"TO SKATE", "STREET"};
    return N[i];
  }
  static const std::vector<Ware> &shelf(int i) {
    static const std::vector<std::vector<Ware>> all = [] {
      std::vector<std::vector<Ware>> o(SHELVES);
      for (int k = 0; k < PC_N; k++) o[0].push_back({ED_PIECE, k, PIECES[k].name});
      for (int k = 0; k < PR_COUNT; k++)
        if (*PROP_KEY[k]) o[1].push_back({ED_PROP, k, PROPS[k].name});
      return o;
    }();
    return all[i];
  }

  // ---- where he is, and what he holds ----
  vec3 eye, at, body;             // at: what the cross points to; body: where he stands meanwhile
  float yaw = 0, pitch = .35f, wheel = 0;
  bool hit = false, used = false, help = true, grid = false;  // hit: it points to something; used: this program has been building, so nothing he earns counts
  int group = 0, ware[SHELVES] = {};
  bool full = false, city = false;  // full: something is in his hand; city: it stood in the city before
  Edit hand, from;                  // hand has a number if it is in the level already; from: the thing of the city that it was
  float lift = 0;                   // how far above the ground it is to be
  vec3 size[PC_N];                  // as he had each piece last
  int worry = 0;
  Edit told;  // the one that worry is about
  int toldAt = -1;
  std::string say;
  float sayT = 0;
  unsigned sayC = Ink::PAPER;
  Found tape, jump;  // what he had found before he began to build
  struct Under {     // the thing under the cross
    bool on = false, city = false, hidden = false;
    Edit e;
  } under;
  GpuMesh ghost;
  Edit cast;  // what ghost shows
  bool ready = false;
  float held = 0;  // seconds a key for sizes has been down

  Editor() {
    for (int i = 0; i < PC_N; i++) size[i] = PIECES[i].size;
  }
  vec3 dir() const { return {cosf(yaw) * cosf(pitch), -sinf(pitch), sinf(yaw) * cosf(pitch)}; }
  View view() const {
    View v;
    v.eye = eye;
    v.at = eye + dir();
    v.fov = 1.05f;
    return v;
  }
  void tell(const std::string &s, unsigned c = Ink::PAPER) { say = s, sayT = 3.5f, sayC = c; }
  bool save() {
    if (!workshop.dirty) return true;
    if (levelFiles.save()) return true;
    tell("The level cannot be written to the disk.", 0xff8a4a);
    return false;
  }

  // ---- in and out ----
  // Why he cannot build just now, or nullptr.
  static const char *no() {
    return !gLevel.on ? "There is no level here to build on."
           : gOnline ? "Building with others is not possible yet."
           : gSeat->hero.dead || gSeat->hero.busted ? "Not now."
           : gSeat->hero.mode == PM_ENTER ? "Not while you get in."
                                          : nullptr;
  }
  void enter(float look) {
    Player &him = *gSeat->player;
    if (!used) {
      saves.quit();  // what he had is safe, and from now on nothing is added to it
      tape = places.my().tape;
      jump = places.my().jump;
      used = true;
    }
    if (Job *j = missions.jobOf(*gSeat)) j->giveUp();  // the first one begins by itself, and what he does now does not count anyway
    const float y = gSeat->hero.yaw;
    if (gSeat->hero.mode != PM_FOOT) him.toFoot(Player::freeNear(gSeat->hero.p, gSeat->hero.p.y + 1), y);
    body = gSeat->hero.p;
    yaw = look;
    pitch = .4f;
    eye = gSeat->hero.p + vec3{0, 5, 0} - yawDir(yaw) * 6.f;
    full = false;
    wheel = 0;
  }
  // Back into the street, where he was looking: at once, to try a ramp.
  void leave() {
    save();
    full = false;
    vec3 p = hit ? at : eye;
    if (!hit) p.y = W.ground(p.x, p.z, p.y).y;
    W.stream(p, {0, 0, 0}, true);
    Player &him = *gSeat->player;
    him.toFoot(Player::freeNear(p - flat(dir()) * .5f, p.y + 1), yaw);
    him.board = true;
    him.well = gSeat->hero.p;
    gSeat->viewer.turnAll(yaw);
    places.my().tape = tape;  // what he finds while he tries things does not count
    places.my().jump = jump;
    for (Pick &q : finds.pick) q.back = 0;
    recd.forget();  // a replay would show the city as it is now
    const int ids = gSeat->moments->ids;
    *gSeat->moments = Moments();
    gSeat->moments->ids = ids;
  }
  // Nothing happens to him while he builds, and nobody looks for him.
  static void safe() {
    police.forgive();
    gSeat->hero.healAll();
    missions.my().restT = std::max(missions.my().restT, 1.f);  // and nobody offers him a job
  }

  // ---- what the cross points to ----
  // Metres along the ray o + d t to a box, or best.
  static float ray(const Edit &e, vec3 o, vec3 d, float best) {
    const Edit::Box b = e.box();
    const vec3 f = yawDir(e.yaw), r{-f.z, 0, f.x}, q = o - b.p;
    const float O[3] = {dot(q, f), o.y, dot(q, r)}, D[3] = {dot(d, f), d.y, dot(d, r)}, pad = .08f;
    const float lo[3] = {-b.hx - pad, b.y0 - pad, -b.hz - pad}, hi[3] = {b.hx + pad, b.y1 + pad, b.hz + pad};
    float a = 0, z = best;
    for (int i = 0; i < 3; i++) {
      if (fabsf(D[i]) < 1e-6f) {
        if (O[i] < lo[i] || O[i] > hi[i]) return best;
        continue;
      }
      const float u = (lo[i] - O[i]) / D[i], v = (hi[i] - O[i]) / D[i];
      a = std::max(a, std::min(u, v));
      z = std::min(z, std::max(u, v));
    }
    return a <= z ? a : best;
  }
  static bool in(const Edit &e, vec3 p, float pad) {
    const Edit::Box b = e.box();
    const vec3 f = yawDir(e.yaw), q = p - b.p;
    return fabsf(dot(q, f)) < b.hx + pad && fabsf(-q.x * f.z + q.z * f.x) < b.hz + pad && p.y > b.y0 - pad && p.y < b.y1 + pad;
  }
  static constexpr float FAR_ = 140;
  void point() {
    const vec3 d = dir();
    const Edit *mine = full && hand.id ? gLevel.find(hand.id) : nullptr;  // what is being moved is not in its own way
    vec3 o = eye;
    float t = FAR_, gone = 0;
    for (int i = 0; i < 4; i++) {
      t = W.sight(o, d, FAR_ - gone, true);
      if (!mine || t >= FAR_ - gone || !in(*mine, o + d * t, .1f)) break;
      const float step = t + .25f;
      o += d * step;
      gone += step;
    }
    hit = t < FAR_ - gone;
    // The land is looked at in steps: find where the ray goes into it.
    auto under_ = [&](float k) {
      const vec3 p = o + d * k;
      return p.y < floorY(p.x, p.z, p.y);
    };
    if (hit && under_(t)) {
      float a = std::max(0.f, t - 4), b = t;
      if (!under_(a))
        for (int i = 0; i < 14; i++) (under_((a + b) * .5f) ? b : a) = (a + b) * .5f;
      t = b;
    }
    at = o + d * t;
    if (hit) {
      vec3 p = at - d * .04f;  // in front of a wall, not inside it
      if (grid) p.x = roundf(p.x * 2) * .5f, p.z = roundf(p.z * 2) * .5f;
      const float top = mine && in({*mine}, {p.x, mine->p.y, p.z}, .1f) ? mine->p.y + .05f : at.y + .3f;
      p.y = W.ground(p.x, p.z, top).y;
      at = p;
    }
    // The nearest thing that can be taken: of the level, of the city, or the place where something was.
    under = Under();
    float best = gone + t + .3f;
    for (const Edit &e : gLevel.list) {
      if ((!e.solid() && e.kind != ED_HIDE) || len2(e.p - eye) > FAR_ * FAR_) continue;
      if (const float k = ray(e, eye, d, best); k < best) best = k, under.on = true, under.city = false, under.hidden = e.kind == ED_HIDE, under.e = e;
    }
    for (const auto &q : W.tile) {
      if (q->state != Tile::LIVE || q->kind == TK_EDIT || q->dist(eye) > FAR_) continue;
      for (int i = q->prop0; i < q->prop0 + q->nprop; i++) {
        const Prop &k = W.props[i];
        if (k.broken || !*PROP_KEY[k.kind] || len2(k.p - eye) > FAR_ * FAR_) continue;
        Edit e;
        e.kind = ED_PROP;
        e.what = k.kind;
        e.p = k.p;
        e.yaw = k.yaw;
        if (const float r = ray(e, eye, d, best); r < best) best = r, under.on = true, under.city = true, under.hidden = false, under.e = e;
      }
    }
  }
  // Hidden things of the city that are not there any more, in the part of it that is loaded: the file comes from another version of the game.
  static int lost() {
    int n = 0;
    for (const Edit &e : gLevel.list) {
      if (e.kind != ED_HIDE) continue;
      bool known = false, found = false;
      for (const auto &t : W.tile)
        if (t->kind != TK_EDIT && t->kind != TK_WATER && t->dist(e.p) < 8) {
          known = t->state == Tile::LIVE && !t->next;
          if (!known) break;
          found |= std::find(t->hid.begin(), t->hid.end(), e.id) != t->hid.end();
        }
      n += known && !found;
    }
    return n;
  }

  // ---- what he does with it ----
  const Ware &chosen() const { return shelf(group)[(size_t)ware[group]]; }
  void take() {  // from the shelf
    const Ware &w = chosen();
    const float y = full ? hand.yaw : roundf(yaw / (PI / 12)) * (PI / 12);
    hand = Edit();
    hand.kind = w.kind;
    hand.what = w.what;
    hand.yaw = y;
    if (w.kind == ED_PIECE) hand.size = size[w.what];
    full = true;
    city = false;
  }
  void grab(bool copy) {
    if (!under.on || under.hidden) return tell(under.hidden ? "It is hidden. X brings it back." : "There is nothing here to take.");
    hand = under.e;
    if (hand.kind == ED_PIECE) size[hand.what] = hand.size;
    city = under.city && !copy;
    from = under.e;
    if (copy) hand.id = 0;
    lift = 0;
    full = true;
    snd.play(SX_CLICK, .4f, 0, 1.4f);
  }
  void put() {
    if (!hit) return tell("Point to the ground or to something that stands on it.");
    const bool moved = hand.id || city;
    int id;
    if (city) {
      Edit h;
      h.kind = ED_HIDE;
      h.what = from.what;
      h.p = from.p;
      id = workshop.set(h, hand);
    } else
      id = workshop.set(hand);
    if (!id) {
      snd.play(SX_CLICK, .6f, 0, .7f);
      return tell(std::string("That does not work: ") + workshop.why + ".", 0xff8a4a);
    }
    snd.play(SX_LAND, .5f);
    if (moved) full = false;
  }
  void remove() {
    if (full) {
      full = false;
      return;
    }
    if (!under.on) return tell("There is nothing here to take away.");
    bool ok;
    if (under.city) {
      Edit h;
      h.kind = ED_HIDE;
      h.what = under.e.what;
      h.p = under.e.p;
      ok = workshop.set(h);
    } else
      ok = workshop.take(under.e.id);
    if (!ok) return tell(std::string("That does not work: ") + workshop.why + ".", 0xff8a4a);
    snd.play(SX_CLICK, .5f, 0, .8f);
    tell(under.hidden ? "It is back." : "Gone. T brings it back.");
  }
  // Longer, higher, wider; also how far above the ground.
  void shape(const Input &in, float dt) {
    static const struct {
      Key less, more;
    } K[4] = {{K_TRE, K_IMP}, {K_HEEL, K_HARD}, {K_INDY, K_METHOD}, {K_4, K_5}};
    bool any = false;
    for (int i = 0; i < 4; i++) {
      const int d = in.down[K[i].more] - in.down[K[i].less], h = in.hit[K[i].more] - in.hit[K[i].less];
      any |= d != 0;
      if (!d && !h) continue;
      const bool again = held > .35f && fmodf(held, .06f) < dt;
      if (!full || (!h && !again)) continue;
      const float step = (h ? h : d) * .1f;
      if (i == 3) {
        lift = clampf(lift + step, -3, 30);
        continue;
      }
      if (hand.kind != ED_PIECE) continue;
      const PieceDef &p = PIECES[hand.what];
      float &v = i == 0 ? hand.size.x : i == 1 ? hand.size.y : hand.size.z;
      const float lo = i == 0 ? p.lo.x : i == 1 ? p.lo.y : p.lo.z;
      float hi = i == 0 ? p.hi.x : i == 1 ? p.hi.y : p.hi.z;
      if (hand.what == PC_QUARTER && i == 1) hi = std::min(hi, hand.size.x * .95f);
      v = clampf(Level::neat(v + step), lo, hi);
      if (hand.what == PC_QUARTER) hand.size.y = std::min(hand.size.y, hand.size.x * .95f);
      size[hand.what] = hand.size;
    }
    held = any ? held + dt : 0;
  }
  Act step(Input &in, float dt, float mx, float my) {
    auto hit_ = [&](Key k) {
      const bool h = in.hit[k];
      in.hit[k] = false;
      return h;
    };
    sayT = std::max(0.f, sayT - dt);
    yaw += mx * .0024f;
    yaw -= TAU * roundf(yaw / TAU);
    pitch = clampf(pitch + my * .0024f, -1.45f, 1.5f);
    const bool quick = in.down[K_MANUAL];
    const vec3 f = dir(), side{-sinf(yaw), 0, cosf(yaw)};
    const vec3 go = f * (float)(in.down[K_UP] - in.down[K_DOWN]) + side * (float)(in.down[K_RIGHT] - in.down[K_LEFT]) +
                    vec3{0, (float)(in.down[K_ACT] - in.down[K_Q]), 0};
    eye += go * ((quick ? 45.f : 13.f) * dt);
    eye.x = clampf(eye.x, -2030, 2000), eye.z = clampf(eye.z, -1450, 1210);
    eye.y = clampf(eye.y, floorY(eye.x, eye.z, eye.y) + .4f, 390);

    for (int i = 0; i < SHELVES; i++)
      if (hit_((Key)(K_1 + i))) {
        group = i;
        take();
      }
    if (const int d = hit_(K_CAM) - hit_(K_REPLAY)) {
      const int n = (int)shelf(group).size();
      if (full && !hand.id && !city) ware[group] = (ware[group] + d + n) % n;  // the first press only takes what was there last
      take();
      snd.play(SX_CLICK, .3f, 0, 1.6f);
    }
    int turn = hit_(K_SHOVE) - hit_(K_KICK);
    turn += (wheel > 0) - (wheel < 0);
    wheel = 0;
    if (turn && full) hand.yaw += turn * (quick ? PI / 180 : PI / 12);
    shape(in, dt);
    if (hit_(K_V)) {
      grid = !grid;
      tell(grid ? "Half a metre at a time." : "Anywhere.");
    }
    point();
    if (full && hit) {
      hand.p = at + vec3{0, lift, 0};
      Edit e = hand;
      if (Level::check(e) == nullptr) hand.p = e.p;
      if (!(told == hand) || toldAt != gLevel.version) {
        worry = worries(hand);
        told = hand;
        toldAt = gLevel.version;
      }
    }
    if (hit_(K_FIRE)) full ? put() : grab(false);
    if (hit_(K_AIM)) {
      if (full)
        full = false;
      else
        take();
    }
    if (hit_(K_ENTER)) grab(true);
    if (hit_(K_X)) remove();
    if (hit_(K_T)) tell(workshop.undo() ? "Undone." : "There is nothing to undo."), full = false;
    if (hit_(K_RESET)) tell(workshop.redo() ? "Done again." : "There is nothing to do again."), full = false;
    if (hit_(K_HELP)) help = !help;
    if (hit_(K_MUSIC)) snd.button();
    if (hit_(K_OK) && save()) tell("Saved.", 0x7dff9a);
    const bool out = hit_(K_PAUSE);
    memset(in.hit, 0, sizeof in.hit);
    return out ? PAUSE : NOTHING;
  }

  // ---- how it looks ----
  // What is in his hand, half transparent. To be called before the picture is made.
  void show() {
    if (!full || !hit) return;
    R.thin = 2;
    if (hand.kind == ED_PROP) {
      const mat4 X = mAt(hand.p, hand.yaw);
      if (propArt.mesh[hand.what].n) R.inst(&propArt.mesh[hand.what], X);
      if (propArt.glass[hand.what].n) R.inst(&propArt.glass[hand.what], X);
    } else if (hand.kind == ED_PIECE) {
      if (!ready || !(cast == hand)) {
        Kit k;
        k.piece(hand);
        ghost.upload(k.mesh);
        cast = hand;
        ready = true;
      }
      if (ghost.n) R.inst(&ghost, mat4());
    }
    R.thin = 0;
  }
  // From the world to the canvas.
  struct Lens {
    vec3 eye, f, r, u;
    float k;
    explicit Lens(const View &v) : eye(v.eye), f(norm(v.at - v.eye)), r(norm(cross(f, vec3{0, 1, 0}))), u(cross(r, f)), k(ink.H * .5f / tanf(v.fov * .5f)) {}
    float depth(vec3 p) const { return dot(p - eye, f); }
    vec2 at(vec3 p) const {
      const vec3 d = p - eye;
      const float z = std::max(.05f, dot(d, f));
      return {ink.W * .5f + dot(d, r) / z * k, ink.H * .5f - dot(d, u) / z * k};
    }
  };
  static void edge(const Lens &l, vec3 a, vec3 b, float t, vec4 c) {
    static constexpr float NEAR_ = .1f;
    const float x = l.depth(a), y = l.depth(b);
    if (x < NEAR_ && y < NEAR_) return;
    if (x < NEAR_) a = lerp(a, b, (NEAR_ - x) / (y - x));
    if (y < NEAR_) b = lerp(b, a, (NEAR_ - y) / (x - y));
    const vec2 p = l.at(a), q = l.at(b);
    if (len(q - p) > .5f && std::max(fabsf(p.x), fabsf(q.x)) < 9000 && std::max(fabsf(p.y), fabsf(q.y)) < 9000) ink.line(p, q, t, c);
  }
  static void frame(const Lens &l, const Edit &e, float t, vec4 c) {
    const Edit::Box b = e.box();
    const vec3 f = yawDir(e.yaw) * b.hx, r = vec3{-sinf(e.yaw), 0, cosf(e.yaw)} * b.hz, m{b.p.x, 0, b.p.z};
    vec3 q[4] = {m + f + r, m + f - r, m - f - r, m - f + r};
    for (int i = 0; i < 4; i++) {
      const vec3 a = q[i], z = q[(i + 1) % 4], lo{0, b.y0, 0}, hi{0, b.y1, 0};
      edge(l, a + lo, z + lo, t, c);
      edge(l, a + hi, z + hi, t, c);
      edge(l, a + lo, a + hi, t, c);
    }
  }
  static std::string nameOf(const Edit &e) {
    return e.kind == ED_PIECE ? PIECES[e.what].name : PROPS[e.what].name;
  }
  static std::string sizes(const Edit &e) { return fmt("%.1f long, %.1f high, %.1f wide", e.size.x, e.size.y, e.size.z); }
  void paint(const View &v, float, GLuint fb, int pw, int ph) {
    ink.begin(fb, pw, ph);
    const float X = ink.W * .5f, Y = ink.H * .5f;
    const Lens l(v);
    const vec4 night = Ink::C(Ink::NIGHT, .7f);
    for (const Edit &e : gLevel.list)
      if (e.kind == ED_HIDE && len2(e.p - eye) < 60 * 60) frame(l, e, 1.2f, Ink::C(0xff5a4a, .55f));
    if (under.on && !full) frame(l, under.e, 2, Ink::C(under.hidden ? 0xff5a4a : under.city ? Ink::PAPER : Ink::CAB, .95f));
    const bool bad = worry & WO_TRACK;
    if (full && hit) {
      if (hand.id)
        if (const Edit *q = gLevel.find(hand.id)) frame(l, *q, 1.2f, Ink::C(Ink::PAPER, .4f));
      frame(l, hand, 2, Ink::C(bad ? 0xff5a4a : worry ? 0xffa24a : 0x7dff9a, .95f));
      const vec3 f = yawDir(hand.yaw) * (hand.box().hx + .7f);  // which way it looks
      edge(l, hand.p, hand.p + f, 3, Ink::C(Ink::CAB, .9f));
    }
    for (int i = 0; i < 2; i++) {
      const float t = i ? 2.f : 4.f;
      const vec4 c = i ? Ink::C(hit ? Ink::PAPER : Ink::DUST) : night;
      ink.line({X - 11, Y}, {X - 4, Y}, t, c), ink.line({X + 4, Y}, {X + 11, Y}, t, c);
      ink.line({X, Y - 11}, {X, Y - 4}, t, c), ink.line({X, Y + 4}, {X, Y + 11}, t, c);
    }
    // What the cross has, or the hand.
    std::string a, b;
    unsigned c = Ink::PAPER;
    if (full) {
      a = nameOf(hand);
      if (hand.kind == ED_PIECE) a += ",  " + sizes(hand);
      if (lift != 0) a += fmt(",  %.1f above the ground", lift);
      if (hit && worry) b = std::string(worryText(worry)) + ".", c = bad ? 0xff8a7a : 0xffc27a;
    } else if (under.on) {
      a = nameOf(under.e) + (under.hidden ? ", hidden" : under.city ? ", of the city" : "");
      if (under.e.kind == ED_PIECE) a += ",  " + sizes(under.e);
    }
    if (!a.empty()) ink.text(FN_BODY, 18, X, Y + 46, Ink::C(Ink::PAPER), a, 0, Hud::ol(2));
    if (!b.empty()) ink.text(FN_BODY, 18, X, Y + 70, Ink::C(c), b, 0, Hud::ol(2));
    if (sayT > 0) ink.text(FN_BODY, 20, X, Y + 104, Ink::C(sayC, sat(sayT * 2)), say, 0, Hud::ol(2));
    // The level, and the shelf.
    ink.plate(24, 22, 330, 62, .8f);
    ink.fit(FN_STEN, 25, 40, 43, Ink::C(Ink::CAB), gLevel.name, 298);
    const int gone = lost();
    ink.fit(FN_BODY, 15, 40, 67, Ink::C(gone ? 0xffc27a : Ink::PAPER),
            fmt("%d of %d things%s", (int)gLevel.list.size(), (int)Level::MOST, workshop.dirty ? ",  not saved yet" : "") +
                (gone ? fmt(",  %d hidden in vain", gone) : ""),
            298);
    const auto &w = shelf(group);
    const float x0 = X - 330, y0 = ink.H - 74;
    ink.plate(x0, y0, 660, 54, .8f);
    float x = x0 + 16;
    for (int i = 0; i < SHELVES; i++) {
      x += ink.key(x, y0 + 27, std::to_string(i + 1), 13, i == group ? Ink::CAB : Ink::PAPER) + 7;
      ink.text(FN_CAPS, 16, x, y0 + 27, Ink::C(i == group ? Ink::CAB : Ink::PAPER), shelfName(i));
      x += ink.width(FN_CAPS, 16, shelfName(i)) + 18;
    }
    x += ink.keys(x, y0 + 27, "Z C", 13) + 10;
    ink.fit(FN_STEN, 22, x, y0 + 27, Ink::C(Ink::PAPER), std::string(chosen().name) + fmt("  %d/%d", ware[group] + 1, (int)w.size()), x0 + 644 - x);
    if (help) {
      static const KeyRow K[] = {{"W A S D", "Fly"},           {"E Q", "Up, down"},      {"SHIFT", "Faster; turn finely"}, {"CLICK", "Put down, or take"},
                                 {"RIGHT", "Put away"},        {"J L", "Turn (or wheel)"}, {"U O", "Shorter, longer"},     {"K I", "Lower, higher"},
                                 {"N M", "Narrower, wider"},   {"4 5", "Sink, raise"},   {"F", "Copy"},                    {"X", "Take away, bring back"},
                                 {"T R", "Undo, redo"},        {"V", "Half metres"},     {"ENTER", "Save"},                {"Y", "Play here"},
                                 {"ESC", "Menu"},              {"TAB", "Hide this"}};
      const int n = sizeof K / sizeof *K;
      const float px = ink.W - 268, h = 22;
      ink.plate(px, 22, 244, n * h + 18, .72f);
      for (int i = 0; i < n; i++) {
        const float y = 42 + i * h;
        ink.keys(px + 10, y, K[i].k, 10.5f);
        ink.fit(FN_BODY, 14.5f, px + 98, y, Ink::C(Ink::PAPER), K[i].d, 140);
      }
    }
    ink.flush();
  }
};
static Editor editor;
