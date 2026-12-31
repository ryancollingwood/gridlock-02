// ---- decals: files, limits, how one is cut out of its surface, and the keys of a player ----
#ifdef GRIDLOCK_LEVEL_MAPS
struct DecalTest {
  static Edit make(const char *key, vec3 p, vec3 out, float turn = 0) {
    Edit e;
    e.kind = ED_DECAL, e.what = Decals::find(key), e.p = p, e.out = out, e.yaw = turn;
    const DecalDef &d = DECALS[e.what];
    e.size = {d.w, d.h, 0}, e.ink = d.ink;
    if (d.how == DH_TEXT) e.text = "HELLO";
    return e;
  }
  static void files() {
    Level l;
    l.on = true, l.id = 0xdeca1, l.name = "DECALS", isHere(l);
    std::set<std::string> keys;
    Rng r(4);
    const vec3 home = homePoint();
    for (int i = 0; i < DECAL_KINDS; i++) {
      keys.insert(DECALS[i].key);
      Edit e = make(DECALS[i].key, home + vec3{(float)i, 1, 0}, norm(vec3{r.r(-1, 1), r.r(-1, 1), r.r(-1, 1)}), r.r(-3, 3));
      e.wear = r.i(101), e.fade = 10 + r.i(91), e.size.x = r.r(.1f, 24);
      if (DECALS[i].how == DH_TEXT) e.text = "a#B  c\"d", e.edge = r.i(3), e.text = Decals::letters(e.text), e.ink = r.i(0x1000000);
      e.id = l.next++;
      const char *no = Level::check(e);
      check(!no, std::string(DECALS[i].key) + ": " + (no ? no : ""));
      const Edit once = e;
      check(!Level::check(e) && e == once, std::string(DECALS[i].key) + ": checked twice it is the same");
      l.set(e);
      check(Kit::tDecal[i].z > Kit::tDecal[i].x || DECALS[i].how == DH_TEXT, std::string(DECALS[i].key) + ": there is a picture");
    }
    check((int)keys.size() == DECAL_KINDS, "every decal has a name of its own");
    Level back;
    std::string why;
    check(Level::parse(l.text(), back, why) && back.list == l.list && back.text() == l.text(), "a file with all of them comes back as it was: " + why);
    const std::string good = "decal 1000 text-tag 10 2 10 face 0 0 1 turn 0 size 3 1 colour ff00aa wear 5 fade 90 edge white text HI THERE";
    Edit e;
    check(Level::one(good, e, why) && e.text == "HI THERE" && e.edge == 2 && e.ink == 0xff00aa, "a line can be written by hand");
    static const char *const BAD[] = {
        "decal 1000", "decal 1000 nothing 10 2 10 face 0 0 1 turn 0 size 3 1", "decal 1000 oil 10 2 10 face 0 0 0 turn 0 size 3 1",
            "decal 1000 oil 10 2 10 face 0 0 5 turn 0 size 3 1",
        "decal 1000 oil 10 2 10 face nan 0 1 turn 0 size 3 1", "decal 1000 oil 10 2 10 face 0 0 1 turn 0 size 0 1",
            "decal 1000 oil 10 2 10 face 0 0 1 turn 0 size 3 25",
        "decal 1000 oil 10 2 10 face 0 0 1 turn 0 size 3 -1", "decal 1000 oil 10 2 10 face 0 0 1 turn 0 size 3 1 wear 101",
            "decal 1000 oil 10 2 10 face 0 0 1 turn 0 size 3 1 wear -1",
        "decal 1000 oil 10 2 10 face 0 0 1 turn 0 size 3 1 fade 0", "decal 1000 oil 10 2 10 face 0 0 1 turn 0 size 3 1 wear 1.5",
            "decal 1000 oil 10 2 10 face 0 0 1 turn 0 size 3 1 colour 12",
        "decal 1000 oil 10 2 10 face 0 0 1 turn 0 size 3 1 colour gggggg", "decal 1000 oil 10 2 10 face 0 0 1 turn 0 size 3 1 text HI",
            "decal 1000 oil 10 2 10 face 0 0 1 turn 0 size 3 1 edge dark",
        "decal 1000 tag-rad 10 2 10 face 0 0 1 turn 0 size 3 1 colour ff0000", "decal 1000 text-tag 10 2 10 face 0 0 1 turn 0 size 3 1",
            "decal 1000 text-tag 10 2 10 face 0 0 1 turn 0 size 3 1 text",
        "decal 1000 text-tag 10 2 10 face 0 0 1 turn 0 size 3 1 edge pink text HI",
            "decal 1000 text-tag 10 2 10 face 0 0 1 turn 0 size 3 1 text ABCDEFGHIJKLMNOPQRSTUVWXYZABC",
        "decal 1000 text-tag 10 2 10 face 0 0 1 turn 0 size 3 1 text caf\xc3\xa9", "decal 1000 text-tag 10 2 10 face 0 0 1 turn 0 size 3 1 text \xff\xfe",
            "decal 1000 oil 1e9 2 10 face 0 0 1 turn 0 size 3 1",
        "decal 1000 oil 10 2 10 face 0 0 1 size 3 1", "decal 1000 oil 10 2 10 face 0 0 1 turn 0 size 3 1 more",
            "decal 5 oil 10 2 10 face 0 0 1 turn 0 size 3 1"};
    for (const char *s : BAD) check(!Level::one(s, e, why) && !why.empty(), std::string("refused: ") + s);
    // How many there may be.
    Level full = l;
    full.list.clear(), full.next = 1000;
    auto fill = [&](int n, float step) {
      for (int i = 0; i < n; i++) {
        Edit q = make("oil", home + vec3{step * (i % 20), 0, step * (i / 20)}, {0, 1, 0});
        q.id = full.next++;
        if (Level::check(q) || full.room(q)) return i;
        full.set(q);
      }
      return n;
    };
    check(fill(200, .1f) <= Level::DECALS_CELL * 4 && fill(1, 0) == 0, "a place gets full of them");
    std::string t = full.text();
    check(Level::parse(t, back, why), "as many as there may be can be read: " + why);
    Edit q = full.list[0];
    q.id = full.next++, full.set(q);
    check(!Level::parse(full.text(), back, why), "one more cannot");
    full.list.clear();
    check(fill(700, 26) == Level::DECALS_MOST, "and so does a level");
  }
  // No picture is ever mirrored or upside down, whichever way its surface faces.
  static void frames() {
    Rng r(9);
    int wrong = 0, down = 0;
    float off = 0;
    for (int i = 0; i < 4000; i++) {
      vec3 n = norm(vec3{r.r(-1, 1), r.r(-1, 1), r.r(-1, 1)});
      if (i < 6) n = {(float)(i == 0) - (i == 1), (float)(i == 2) - (i == 3), (float)(i == 4) - (i == 5)};
      const DecalFrame f({0, 0, 0}, n, i < 6 ? 0 : r.r(-3, 3)), g({0, 0, 0}, n, 0);
      wrong += dot(cross(f.r, f.u), f.n) < .999f;  // right, up and towards him: so he reads from left to right
      if (fabsf(n.y) < .7f) down += g.u.y < 0 || fabsf(g.r.y) > .01f;
      const vec3 up = norm(vec3{r.r(-1, 1), r.r(-1, 1), r.r(-1, 1)});
      if (fabsf(dot(up, n)) < .9f) {
        const DecalFrame h({0, 0, 0}, n, DecalFrame::turnFor(n, up));
        off = std::max(off, len(h.u - norm(up - n * dot(up, n))));
      }
    }
    check(!wrong, fmt("%d of 4000 are mirrored", wrong));
    check(!down, fmt("%d are upside down on a wall", down));
    check(off < .01f, fmt("the turn for a given direction is right (%.4f)", off));
  }
  static void letters() {
    for (int k = 0; k < 4; k++) {
      std::string missing;
      for (int c = 33; c < 127; c++)
        if (const Kit::Letter &l = Kit::gHand[k].l[c - 32]; !l.there || l.w <= 0 || l.adv <= 0) missing += (char)c;
      check(missing.empty(), std::string(DECALS[k].name) + " has all letters, without: " + missing);
    }
  }
  // All of them at once, on a wall and on the ground, for somebody who looks at pictures.
  static void gallery(EditTest &T) {
    if (T.shots.empty()) return;
    vec3 at = homePoint() + vec3{40, 0, 40};
    at.y = W.ground(at.x, at.z, at.y + 30).y;
    auto piece = [&](int what, vec3 p, vec3 size, float yaw = 0) {
      Edit e;
      e.kind = ED_PIECE, e.what = what, e.p = p, e.size = size, e.yaw = yaw;
      check(workshop.set(e), std::string("a piece for the gallery ") + (workshop.why ? workshop.why : ""));
    };
    for (int j = 0; j < 2; j++)
      for (int k = 0; k < 3; k++) piece(PC_WALL, at + vec3{16.f * k, 0, 34.f * j}, {16, 12, .3f});
    float x = -7.5f, y = 11.6f, high = 0;
    int bank = 0;
    for (int i = 0; i < DECAL_KINDS; i++) {
      const DecalDef &d = DECALS[i];
      if (x + d.w > 39.5f) x = -7.5f, y -= high + .25f, high = 0;
      if (y - d.h < .1f && !bank) bank = 1, x = -7.5f, y = 11.6f, high = 0;
      Edit e = make(d.key, at + vec3{x + d.w * .5f, y - d.h * .5f, .15f + 34 * bank}, {0, 0, 1});
      if (d.how == DH_TEXT) e.text = "Rail & 3rd", e.edge = i % 3;
      x += d.w + .25f, high = std::max(high, d.h);
      check(y - d.h >= .1f && workshop.set(e), std::string(d.key) + (workshop.why ? workshop.why : ""));
    }
    for (int i = 0; i < 12; i++) {  // new, half and altogether worn, and half there
      static const char *const K[] = {"text-block", "poster-rollers", "crack-web"};
      Edit e = make(K[i % 3], at + vec3{-6 + (i % 3) * 3.2f + (i / 3 % 2) * 11, i / 6 ? 1.2f : 3.6f, .15f + 34}, {0, 0, 1});
      e.size = {2.6f, i % 3 ? 2.2f : 1, 0}, e.wear = i / 3 == 3 ? 0 : 35 + 32 * (i / 3), e.fade = i / 3 == 3 ? 45 : 100;
      if (!(i % 3)) e.text = fmt("WEAR %d", e.wear), e.edge = 1;
      check(workshop.set(e), "worn");
    }
    playOn(2);
    W.stream(at, {0, 0, 0}, true);
    for (int k = 0; k < 3; k++) {
      T.v = View();
      T.v.at = at + vec3{16.f * k, 6, 0}, T.v.eye = T.v.at + vec3{0, 0, 15}, T.v.fov = 50 * PI / 180;
      T.photo(fmt("gallery-%d", k).c_str());
    }
    for (int k = 0; k < 3; k++) {  // nearer: there are trees
      T.v.at = at + vec3{-1 + 11.f * k, 8.6f, 34}, T.v.eye = T.v.at + vec3{0, 0, 6.5f};
      T.photo(fmt("gallery-%d", 3 + k).c_str());
    }
    for (int k = 0; k < 2; k++) {
      T.v.at = at + vec3{-3 + 11.f * k, 2.4f, 34}, T.v.eye = T.v.at + vec3{0, 0, 6};
      T.photo(fmt("gallery-worn-%d", k).c_str());
    }
    T.v.at = at + vec3{-5, 11.2f, 0}, T.v.eye = T.v.at + vec3{.4f, -.2f, 1.6f};
    T.photo("gallery-near");
  }
  // ---- the keys of a player ----
  static void ready(EditTest &T) {  // until the exact surfaces and all tiles are there
    const auto from = std::chrono::steady_clock::now();
    for (int calm = 0; calm < 3 && std::chrono::steady_clock::now() - from < std::chrono::seconds(60);) {
      T.frames(2);
      // A finished tile can still be fading between its near and far meshes; pixel checks need its full coverage.
      const bool busy = std::any_of(W.tile.begin(), W.tile.end(), [&](const auto &t) {
        return t->dist(editor.eye) < 60 && (t->next || t->got != t->want || (t->state == Tile::LIVE && gTime - t->swap < World::SWAP));
      });
      calm = editor.decals.sure && !busy && W.still() ? calm + 1 : 0;
      if (!calm) std::this_thread::sleep_for(std::chrono::milliseconds(4));
    }
    check(editor.decals.sure, "the surfaces are there");
  }
  static vec3 pixel(EditTest &T, vec3 p) {  // what the picture shows at p
    const Editor::Lens l(T.v);
    const vec2 q = l.at(p);
    const int x = (int)(q.x / ink.W * PW), y = PH - 1 - (int)(q.y / ink.H * PH);
    if (x < 1 || y < 1 || x >= PW - 1 || y >= PH - 1) return {};
    uint8_t c[4];
    glBindFramebuffer(GL_FRAMEBUFFER, T.fb);
    glReadPixels(x, y, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, c);
    return {(float)c[0], (float)c[1], (float)c[2]};
  }
  static void type(const char *s) {
    for (const char *c = s; *c; c++) {
      const char one[2] = {*c, 0};
      DeskEvent e;
      e.kind = DeskEvent::KEY_DOWN, e.code = 0, e.text = one;
      check(editor.sheet.event(e), "a letter is for the sheet");
    }
  }
  static void erase(int n) {
    DeskEvent e;
    e.kind = DeskEvent::KEY_DOWN, e.code = 51;
    for (int i = 0; i < n; i++) editor.sheet.event(e);
  }
  static int count() {
    return (int)std::count_if(gLevel.list.begin(), gLevel.list.end(), [](const Edit &e) { return e.kind == ED_DECAL; });
  }
  // Everything that can be done with one, on one surface that faces n at p, seen from there.
  static void surface(EditTest &T, const char *where, vec3 p, vec3 n, vec3 from) {
    const std::string at = std::string(where) + ": ";
    auto ok = [&](bool good, const std::string &what) { check(good, at + what); };
    Editor &d = editor;
    d.decals.had.clear();
    T.tool(Editor::DECALS);
    ok(d.group == Editor::DECALS && d.full && d.hand.kind == ED_DECAL, "the tool has something in his hand");
    tabKey(true);
    ok(clickOn(T, Tray::GOODS + Decals::find("text-block")), "the catalogue has block letters");
    tabKey(false);
    T.aim(p, from), ready(T);
    ok(d.full && d.aims() && d.hand.what == Decals::find("text-block") && dot(d.hand.out, n) > .999f && len(d.hand.p - p) < .1f,
       fmt("it lies where the cross is: %.2f off, facing %.2f %.2f %.2f", len(d.hand.p - p), d.hand.out.x, d.hand.out.y, d.hand.out.z));
    bool bad = false;
    ok(d.decals.worry(bad).empty(), "all of it has something below it: " + d.decals.worry(bad));
    // Another text.
    T.tap(K_ENTER);
    ok(d.sheet.open && d.sheet.words == "HELLO", "F opens a sheet with the text");
    erase(9), type("L"), T.tap(K_OK);
    ok(!d.sheet.open && d.full && d.hand.text == "L", "ENTER keeps what he has typed");
    ok(d.hand.size.x < d.hand.size.y * 1.2f, "and it is no wider than that");
    while (d.hand.edge) T.stroke(41);
    for (int i = 0; i < 40 && d.hand.ink != 0xff3da0; i++) T.stroke(30);
    ok(d.hand.ink == 0xff3da0, "] goes through the colours");
    T.frames(2);
    const Editor::Lens l(d.view());
    const DecalFrame f(d.hand.p, d.hand.out, d.hand.yaw);
    const vec2 m = l.at(f.p), r = l.at(f.p + f.r * .4f) - m, u = l.at(f.p + f.u * .4f) - m;
    ok(r.x > fabsf(r.y) && u.y < -fabsf(u.x), fmt("he sees it upright: right %.0f %.0f, up %.0f %.0f", r.x, r.y, u.x, u.y));
    const int had = count(), wasNext = gLevel.next;
    T.tap(K_FIRE);
    ok(count() == had + 1 && d.full && !d.hand.id, "a click puts it down, and he can go on with the next");
    T.tap(K_AIM);
    const int id = wasNext;
    ok(!d.full && gLevel.find(id), "the right button empties his hand");
    if (!gLevel.find(id)) return;
    ready(T), T.frames(3);
    const Edit first = *gLevel.find(id);
    // An L has something at its left and at its foot, and nothing up on the right: it must neither be mirrored nor stand on its head.
    game.draw(T.v, 1 / 60.f, T.fb, PW, PH, 1);
    T.photo((std::string("decal-L-") + where).c_str());
    auto pink = [&](float x, float y) {
      const DecalFrame g(first.p, first.out, first.yaw);
      const vec3 c = pixel(T, g.p + g.r * (first.size.x * x) + g.u * (first.size.y * y));
      return std::min(c.x, c.z) > c.y * 1.25f + 6;
    };
    const bool samples[] = {pink(-.3f, .25f), pink(-.3f, -.1f), pink(.25f, -.16f), pink(.25f, .25f), pink(.25f, .05f)};
    const bool readable = samples[0] && samples[1] && samples[2] && !samples[3] && !samples[4];
    if (!readable) {
      const std::string shots = T.shots;
      T.shots = T.dir;
      T.photoAsIs((std::string("decal-L-failed-") + where).c_str());
      printf("%s: L samples %d %d %d %d %d, picture in %s\n", where, samples[0], samples[1], samples[2], samples[3], samples[4], T.dir.c_str());
      T.shots = shots;
    }
    ok(readable, "the picture shows an L as one reads it");
    // Selected, moved along its surface, and changed.
    T.frames(2);
    ok(d.under.on && d.under.e.id == id, "the cross finds it again");
    T.tap(K_FIRE);
    ok(d.full && d.pinned && d.hand.id == id && d.hand == first, "a click selects it");
    const vec3 r0 = DecalFrame(first.p, first.out, 0).r;
    T.stroke(124), T.frames(1), T.stroke(124, nullptr, false), T.stroke(126), T.frames(1), T.stroke(126, nullptr, false), T.frames(1);
    const vec3 go = d.hand.p - first.p;
    ok(fabsf(len(go) - .1414f) < .01f && fabsf(dot(go, n)) < .01f, fmt("the arrows move it along the surface (%.3f %.3f %.3f)", go.x, go.y, go.z));
    if (!DecalTool::side(n)) ok(dot(go, r0) > .09f && go.y > .09f, "right is right and up is up");
    const float size = d.hand.size.y, turned = d.hand.yaw;
    T.tap(K_IMP), T.tap(K_IMP);
    ok(d.hand.size.y > size + .05f && fabsf(d.hand.size.x / d.hand.size.y - first.size.x / first.size.y) < .06f, "O makes it larger and keeps its shape");
    T.tap(K_METHOD);
    ok(d.hand.size.x / d.hand.size.y > first.size.x / first.size.y + .04f, "M makes it wider");
    T.tap(K_SHOVE);
    ok(fabsf(wrapPi(turned - d.hand.yaw) - PI / 12) < .002f, "L turns it");
    T.tap(K_HORN), T.stroke(43), T.stroke(43), T.stroke(41), T.stroke(33), T.frames(2);
    ok(d.hand.wear == 5 && d.hand.fade == 90 && d.hand.edge == 1 && d.hand.ink != first.ink,
        "H wears it, comma makes it fainter, ; gives it an outline, [ another colour");
    if (!T.shots.empty()) T.photo((std::string("decal-edit-") + where).c_str());
    T.tap(K_ENTER), erase(3), type("02"), T.tap(K_OK);
    const Edit want = d.hand;
    T.tap(K_FIRE);
    ok(!d.full && *gLevel.find(id) == want && want.text == "02" && count() == had + 1, "a click keeps all that");
    T.tap(K_T);
    ok(*gLevel.find(id) == first, "T takes it back");
    T.tap(K_RESET);
    ok(*gLevel.find(id) == want, "R does it again");
    // Left as it was.
    ready(T), T.aim(want.p, from), T.tap(K_FIRE), T.tap(K_IMP), T.tap(K_AIM);
    ok(!d.full && *gLevel.find(id) == want, "the right button leaves it as it was");
    // SPACE: with the cross again.
    T.tap(K_FIRE), T.tap(K_OLLIE);
    ok(d.full && !d.pinned && d.hand.id == id, "SPACE lets it follow the cross");
    const vec3 aside = p + r0 * .7f;
    T.aim(aside, from), ready(T), T.tap(K_FIRE);
    ok(!d.full && len(gLevel.find(id)->p - aside) < .1f, "and a click puts it there");
    // A copy.
    ready(T), T.tap(K_ENTER);
    ok(d.full && !d.hand.id && d.hand.text == want.text && d.hand.wear == 5, "F copies it");
    T.aim(p - r0 * .7f, from), ready(T), T.tap(K_FIRE), T.tap(K_AIM);
    ok(count() == had + 2, "and the copy sticks as well");
    // Other tools do not see it.
    T.tool(Editor::PROP), T.tap(K_AIM), T.aim(aside, from);
    ok(!d.under.on || d.under.e.kind != ED_DECAL, "with another tool one clicks through it");
    T.tool(Editor::DECALS), T.tap(K_AIM), T.aim(aside, from), ready(T);
    T.tap(K_X);
    ok(count() == had + 1 && !gLevel.find(id), "X takes it away");
    T.tap(K_T);
    ok(count() == had + 2 && gLevel.find(id), "and T brings it back");
  }
  static Edit piece(int what, vec3 p, vec3 size, float yaw = 0) {
    Edit e;
    e.kind = ED_PIECE, e.what = what, e.p = p, e.size = size, e.yaw = yaw;
    const int id = workshop.set(e);
    check(id != 0, std::string("something to stick to: ") + (workshop.why ? workshop.why : ""));
    const Edit *q = gLevel.find(id);
    return q ? *q : e;
  }
  static void editor_(EditTest &T, const std::string &path) {
    T.swap();
    check(game.mode == Game::EDIT, "he builds");
    vec3 at = homePoint() + vec3{14, 0, 14};
    for (int i = 0; i < 400; i++) {  // an open place
      const vec3 q = homePoint() + vec3{14.f + 3 * (i % 20), 0, 14.f + 3 * (i / 20)};
      float t = 1e9f;
      for (int k = 0; k < 16; k++) t = std::min(t, W.sight({q.x, W.ground(q.x, q.z, q.y + 30).y + 1.2f, q.z}, yawDir(k * TAU / 16), 9, true));
      if (t >= 9) {
        at = q;
        break;
      }
    }
    at.y = W.ground(at.x, at.z, at.y + 30).y;
    const Edit wall = piece(PC_WALL, at + vec3{0, 0, -3}, {8, 4, .3f}), deck = piece(PC_DECK, at + vec3{0, 3.6f, 1}, {6, .3f, 5});
    T.frames(5);
    const vec3 on = {at.x + 6, 0, at.z + 1};
    surface(T, "wall", at + vec3{0, 2, -2.85f}, {0, 0, 1}, {.6f, -.2f, 4});
    surface(T, "ceiling", at + vec3{.5f, 3.6f, 1}, {0, -1, 0}, {.4f, -2.6f, 1.2f});
    vec3 g = {on.x, W.ground(on.x, on.z, at.y + 3).y, on.z}, up{0, 1, 0};
    float t = 3;
    if (skins.ray(g + vec3{0, 1, 0}, {0, -1, 0}, t, up)) g.y += 1 - t;
    surface(T, "floor", g, up, {-3, 3.2f, .4f});
    // Over the edge of the wall it warns him, and beside it there is nothing.
    T.tool(Editor::DECALS);
    editor.ware[Editor::DECALS] = Decals::find("poster-ferry"), editor.take();
    T.aim(at + vec3{3.9f, 2, -2.85f}, {.4f, 0, 4}), ready(T);
    const Panel p = editor.panel();
    check(editor.aims() && p.worry.find("edge") != std::string::npos && !p.bad, "over an edge he is warned: " + p.worry);
    T.look("decal-edge");
    T.tap(K_AIM);
    // What it sticks to goes away, and comes back.
    T.frames(5), ready(T);
    check(!Editor::lost(), "nothing is in vain");
    building.change({Building::take(wall.id)}, [](int, const std::string &) {});
    T.frames(5), ready(T);
    check(Editor::lost() == 2 && count() == 6, fmt("without the wall its two decals are in vain, but still there (%d)", Editor::lost()));
    T.aim(at + vec3{.7f, 2, -2.85f}, {.4f, 0, 4});
    check(editor.under.on && editor.under.e.kind == ED_DECAL, "and he can find them");
    T.look("decal-lost");
    T.tap(K_T);
    T.frames(5), ready(T);
    check(!Editor::lost(), "with the wall they are back");
    // The file.
    const std::string text = gLevel.text();
    T.tap(K_OK);
    std::string s, why;
    Level back;
    check(readFile(path, 1 << 20, s) && Level::parse(s, back, why) && back.text() == text && back.list == gLevel.list, "the file has all of them: " + why);
    (void)deck;
  }
  // Where many tiles meet, more are in use than are kept otherwise. They must not push each other out for ever.
  static void crowd(EditTest &T) {
    const vec3 at = gSeat->hero.p;
    float R = 10;
    size_t n = 0;
    for (; n <= Walls::MOST + 1 && R < 400; R += 10) {
      n = 0;
      for (const auto &t : W.tile) n += t->kind != TK_WATER && t->dist(at) <= R && (t->kind != TK_EDIT || !t->plan.empty());
    }
    check(n > Walls::MOST, "many tiles are near");
    const auto from = std::chrono::steady_clock::now();
    bool all = false;
    while (!(all = skins.want(at, R - 10)) && std::chrono::steady_clock::now() - from < std::chrono::seconds(60)) T.frames(1);
    check(all, fmt("the surfaces of %d tiles are there together", (int)n));
    for (int i = 0; i < 3; i++) skins.want(at, 1);
    skins.collect();
    check(skins.held.size() <= Walls::MOST, "and they are let go when nobody needs them");
  }
  // A large one is seen from afar too, where the tile is only its distant look. On an open map, where nothing stands in between.
  static void afar(EditTest &T) {
    if (gCity != OWN_MAP) return;
    vec3 at = homePoint() + vec3{60, 0, 10};
    at.y = W.ground(at.x, at.z, at.y + 30).y;
    piece(PC_WALL, at, {16, 12, .3f});
    Edit e = make("text-block", at + vec3{0, 6, .15f}, {0, 0, 1});
    e.text = "L", e.size = {9, 11, 0}, e.ink = 0xff3da0;
    check(workshop.set(e) != 0, "a large L");
    T.v = View();
    T.v.at = e.p, T.v.eye = e.p + vec3{20, 30, World::DROP_R + 90}, T.v.fov = 4 * PI / 180;
    for (int i = 0; i < 40; i++) gTime += .2f, W.stream(T.v.eye, {0, 0, 0}, true);
    for (const auto &t : W.tile)
      if (sticks(*t, e) && !t->plan.empty()) check(t->state != Tile::LIVE, "its tiles are not loaded");
    T.photo("decal-afar");
    auto pink = [&](float x, float y) {
      const vec3 c = pixel(T, e.p + vec3{e.size.x * x, e.size.y * y, 0});
      return std::min(c.x, c.z) > c.y * 1.2f + 6;
    };
    check(pink(-.3f, .25f) && pink(-.3f, -.1f) && pink(.25f, -.17f) && !pink(.25f, .25f), "a large one is seen from afar, and as one reads it");
    W.stream(gSeat->hero.p, {0, 0, 0}, true);
  }
  // The catalogue shows each of them: something else than the empty wall that its picture stands on, in the colour that he has chosen last.
  static void pictures(EditTest &T) {
    editor.decals.had.clear();
    std::vector<uint8_t> px((size_t)PW * PH * 4);
    auto grab = [&] {
      game.draw(T.v, 1 / 60.f, T.fb, PW, PH, 1);
      glBindFramebuffer(GL_FRAMEBUFFER, T.fb);
      glReadPixels(0, 0, PW, PH, GL_RGBA, GL_UNSIGNED_BYTE, px.data());
    };
    std::vector<uint8_t> seen((size_t)DECAL_KINDS, 0);
    tabKey(true), grab();
    editor.tray.shown = editor.ware[Editor::DECALS], editor.tray.roll.at = 0;  // from the top
    for (int page = 0; page < 60; page++) {
      grab();
      if (!T.shots.empty()) T.photoAsIs(fmt("decal-catalogue-%02d", page).c_str());
      const float s = PH / ink.H;
      for (const Spots::Spot &q : editor.tray.spots.all) {
        const int i = q.id - Tray::GOODS;
        if (i < 0 || i >= DECAL_KINDS || q.h < 87) continue;
        const int x0 = (int)((q.x + 10) * s), x1 = (int)((q.x + q.w - 10) * s), y0 = PH - (int)((q.y + 58 - 3) * s), y1 = PH - (int)((q.y + 9) * s);
        const uint8_t *const bare = &px[((size_t)(PH - (int)((q.y + 8) * s)) * PW + (size_t)((q.x + 9) * s)) * 4];  // a corner, where no decal reaches
        int other = 0;
        for (int y = y0; y < y1; y++)
          for (int x = x0; x < x1; x++) {
            const uint8_t *const c = &px[((size_t)y * PW + (size_t)x) * 4];
            other += abs(c[0] - bare[0]) + abs(c[1] - bare[1]) + abs(c[2] - bare[2]) > 60;
          }
        if (other > 40) seen[(size_t)i] = 1;
      }
      if (editor.tray.roll.at >= editor.tray.roll.most) break;
      editor.tray.wheel = -5;
      grab();
    }
    tabKey(false);
    for (int i = 0; i < DECAL_KINDS; i++) check(seen[(size_t)i], std::string(DECALS[i].key) + " has a picture in the catalogue");
    Edit e = editor.decals.fresh(1);
    e.text = "MINE", e.ink = 0xe23030, editor.decals.keep(e);
    const Edit g = editor.goods()[1].decal;
    check(g.text == "MINE" && g.ink == 0xe23030, "and it shows what he had last");
    editor.decals.had.clear();
  }
  static void rail(EditTest &T) {  // every tool has its place and its key, however many there are
    game.draw(T.v, 1 / 60.f, T.fb, PW, PH, 1);
    for (const auto &b : editor.panels.taken) check(b.y + b.h <= ink.H && b.y >= 0, fmt("a panel is in the picture (%.0f to %.0f of %.0f)", b.y, b.y + b.h,
        ink.H));
    std::vector<EditorPanels::Tool> ten(10, {"Decals", IC_SPRAY});
    ink.begin(T.fb, PW, PH);
    editor.panels.begin();
    Tray tray;
    editor.panels.rail(88, ten, 9, true, tray);
    const EditorPanels::Box b = editor.panels.taken.back();
    check(b.y + b.h <= ink.H - 8, fmt("ten tools fit: %.0f of %.0f", b.y + b.h, ink.H));
    ink.flush();
    if (!T.shots.empty()) T.photoAsIs("rail-ten");
    for (int t = 0; t < Editor::TOOLS; t++)
      if (Editor::place(t) < Editor::tools()) T.tool(t), check(editor.group == t, fmt("tool %d has a key", t));
    T.tool(Editor::DECALS);
    game.draw(T.v, 1 / 60.f, T.fb, PW, PH, 1);
    pictures(T);
    if (!T.shots.empty()) editor.help = true, T.photo("decal-keys"), editor.help = false;
  }
  // Pictures for somebody who looks at them: in the city as it is, by day, at night, and in rain.
  static void scenes(EditTest &T) {
    if (T.shots.empty()) return;
    vec3 home = homePoint();
    home.y = W.ground(home.x, home.z, home.y + 30).y;
    auto stick_ = [&](const char *key, vec3 eye, vec3 dir, float w = 0, const char *text = nullptr, int ink_ = -1, int wear = 0) {
      skins.want(eye, 60);
      editor.eye = eye;
      const auto from = std::chrono::steady_clock::now();
      while (!skins.want(eye, 60) && std::chrono::steady_clock::now() - from < std::chrono::seconds(30)) T.frames(1);
      float t = 60;
      vec3 n;
      if (!skins.ray(eye, dir, t, n)) return printf("nothing to stick %s to\n", key), vec3{};
      Edit e = make(key, eye + dir * t, n);
      if (DecalTool::side(n)) e.yaw = DecalFrame::turnFor(n, DecalTool::upOf(dir));
      if (w > 0) e.size.y *= w / e.size.x, e.size.x = w;
      if (text) e.text = text, e.size.x = e.size.y * Kit::textShape(e.what, e.text), e.edge = 1;
      if (ink_ >= 0) e.ink = ink_;
      e.wear = wear;
      const vec3 p = e.p;
      if (!workshop.set(e)) printf("%s: %s\n", key, workshop.why ? workshop.why : "");
      return p;
    };
    float far = 60;
    vec3 way{1, 0, 0};
    for (int i = 0; i < 64; i++)  // the nearest wall
      if (const float t = W.sight(home + vec3{0, 2.2f, 0}, yawDir(i * TAU / 64), 60, true); t > 4 && t < far) far = t, way = yawDir(i * TAU / 64);
    const vec3 eye = home + vec3{0, 2.2f, 0};
    const vec3 q = stick_("text-block", eye, way, 0, "RAIL 427");
    vec3 n = way * -1.f;
    if (len(q) > 0) {
      float t = 80;
      skins.ray(eye, way, t, n);
    }
    const DecalFrame f(q, n, 0);
    auto to = [&](float x, float y) { return norm(q + f.r * x + f.u * y - (q + n * 5.f)); };
    const vec3 e2 = q + n * 5.f;
    stick_("piece-monster", e2, to(-3.4f, 0));
    stick_("poster-rollers", e2, to(2.9f, -.3f)), stick_("poster-brass", e2, to(4.3f, -.2f), 0, nullptr, -1, 35);
    stick_("text-tag", e2, to(.2f, -1.1f), 0, "moth was here", 0xf7d02c), stick_("leak-grime", e2, to(-1.7f, .7f));
    stick_("sticker-smile", e2, to(2.f, -.9f), .3f);
    const vec3 down = norm(vec3{0, -1, 0} - n * .2f);
    stick_("crack-branch", e2 + f.r * 1.f, down), stick_("arrow-ahead", e2 + f.r * -2.f, down), stick_("oil", e2 + f.r * 3.f + n * .8f, down);
    stick_("text-stencil", e2 + n * .9f, down, 0, "MIND THE GAP", 0xf4f0e4);
    T.frames(40);
    W.stream(e2, {0, 0, 0}, true);
    const Env sky = gEnv;
    for (int k = 0; k < 4; k++) {
      gEnv.hour = k == 1 ? 23.3f : k == 3 ? 18.6f : 13.5f, gEnv.rain = gEnv.wet = k >= 2 ? 1.f : 0.f;
      T.frames(4);
      T.v = View();
      T.v.at = q + vec3{0, k == 3 ? 0.f : -.6f, 0}, T.v.eye = q + n * (k == 3 ? 30.f : 9.f) + vec3{0, 1.4f, 0} + f.r * 1.5f, T.v.fov = 60 * PI / 180;
      T.photo(fmt("city-%d", k).c_str());
      if (k == 0) T.v.at = e2 + vec3{0, -2.2f, 0}, T.v.eye = e2 + n * 4.f + vec3{0, 1.8f, 0}, T.photo("city-ground");
    }
    gEnv = sky;
  }
};
static void testDecals(int seed) {
  EditTest T;
  if (const char *l = getenv("LOOK")) T.shots = l;
  T.dir = testFolder();
  DecalTest::frames();
  Level first;
  first.id = 0xdeca, first.name = "TEST DECALS", isHere(first);
  const std::string path = T.dir + "/levels/decals.txt";
  std::string why;
  check(LevelFiles::write(path, first.text()) && levelFiles.open(path, why), "the level can be opened: " + why);
  if (!openGL(T.fb)) return check(false, "there is a picture");
  srand((unsigned)seed);
  R.budget = 1e9f;
  saves.open(T.dir);
  game.init();
  front.leave();
  game.mode = Game::PLAY;
  gSeat->in = Input();
  T.frames(30);
  DecalTest::letters();
  DecalTest::files();
  T.swap(), DecalTest::rail(T), T.tap(K_AIM), T.swap();
  DecalTest::editor_(T, path);
  T.swap();
  DecalTest::afar(T);
  DecalTest::crowd(T);
  DecalTest::scenes(T);
  DecalTest::gallery(T);
}
#endif
