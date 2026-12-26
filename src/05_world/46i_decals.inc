  // ---- decals: their pictures, and how one is cut out of what it sticks to (city/05i_decals.inc) ----
  // A decal is no board in front of a wall. The triangles that a tile has already are cut with its box, and what is left of them, a few millimetres further
  // out,
  // is its mesh. So it follows every step and slope, and where there is nothing it is not seen.
  Mesh stuck;  // all decals of a tile, in the order of their numbers: the later one lies on top
  static constexpr float DECAL_OUT = .003f;
  // What the shader wants to know, in the parameter of M_DECAL: how it ages (as in DecalHow), whether it is a letter or its outline, and of which kind that is.
  enum { DF_LETTER = 4, DF_RIM = 8, DF_WHITE = 16 };
  inline static vec4 tDecal[DECAL_KINDS];

  // ---- letters ----
  struct Letter {
    vec4 uv;
    float w, h, ox, oy, adv;  // in sizes of the letters
    bool there;               // the font has it
  };
  struct Hand {  // a style of lettering
    Letter l[95];
    float lo, hi;  // from where to where the line reaches, seen from its foot
  };
  inline static Hand gHand[4];  // in the order of DECALS
  static constexpr float HAND_PX = 84, HAND_RIM = 9;  // size of a letter in the atlas, and the room round it for the outline
  static void hands_(Sheet &A) {
    static const char *const FONT[4] = {F_MARK, F_FUTURA, F_IMPACT, F_HELV};
    for (int k = 0; k < 4; k++) {
      Hand &H = gHand[k];
      const char *const font = FONT[k];
      CFStringRef s = CFStringCreateWithCString(nullptr, font, kCFStringEncodingUTF8);
      CTFontRef ft = CTFontCreateWithName(s, HAND_PX, nullptr);
      CFRelease(s);
      const float cap = (float)CTFontGetCapHeight(ft);
      H.lo = 0, H.hi = cap / HAND_PX;
      for (int i = 0; i < 95; i++) {
        const bool stencil = k == 2;
        const char c = (char)(stencil && i >= 'a' - 32 && i <= 'z' - 32 ? i : i + 32), one[2] = {c, 0};  // a stencil has capitals only
        UniChar u = (UniChar)c;
        CGGlyph gg = 0;
        const bool got = CTFontGetGlyphsForCharacters(ft, &u, &gg, 1);
        CGRect b;
        CGSize ad;
        CTFontGetBoundingRectsForGlyphs(ft, kCTFontOrientationHorizontal, &gg, &b, 1);
        CTFontGetAdvancesForGlyphs(ft, kCTFontOrientationHorizontal, &gg, &ad, 1);
        Letter &o = H.l[i];
        o.there = got && (c == ' ' || b.size.width > 0);
        o.adv = (float)ad.width / HAND_PX;
        if (c == ' ') continue;
        const int w = (int)ceil(b.size.width + 2 * HAND_RIM), h = (int)ceil(b.size.height + 2 * HAND_RIM);
        const float bx = (float)b.origin.x, by = (float)b.origin.y, bw = (float)b.size.width, bh = (float)b.size.height;
        o.w = w / HAND_PX, o.h = h / HAND_PX, o.ox = (bx - HAND_RIM) / HAND_PX, o.oy = (by - HAND_RIM) / HAND_PX;
        H.lo = std::min(H.lo, by / HAND_PX), H.hi = std::max(H.hi, (by + bh) / HAND_PX);
        // Black all round and white inside: red says how much of a pixel is letter, and the alpha how much is letter or outline.
        o.uv = A.add(w, h, [&](Paint &p) {
          p.text(one, font, HAND_PX, HAND_RIM - bx, HAND_RIM - by + cap * .5f, 0xffffff, 1e9f, -1, 0, 2 * HAND_RIM - 4);
          if (stencil) bridges(p, c, HAND_RIM, HAND_RIM, bw, bh);
        });
      }
      CFRelease(ft);
    }
  }
  static void bridges(Paint &p, char c, float x, float y, float w, float h) {  // what holds the inside of a letter in a sheet of card
    struct Cut {
      const char *of;
      float x, y0, y1;
    };
    static const Cut K[] = {{"CGOQ0368S&9@", .5f, -.2f, 1.2f}, {"DBPR", .40f, -.2f, 1.2f}, {"A4", .5f, -.2f, 1.2f}, {"U", .5f, -.2f, .5f}, {"EF", .42f, -.2f,
        1.2f}, {"HN", .5f, .2f, .9f}};
    CGContextSaveGState(p.g);
    CGContextSetBlendMode(p.g, kCGBlendModeClear);
    for (const Cut &k : K)
      if (strchr(k.of, c)) CGContextFillRect(p.g, CGRectMake(x + w * k.x - HAND_PX * .024f, y + h * k.y0, HAND_PX * .048f, h * (k.y1 - k.y0)));
    CGContextRestoreGState(p.g);
  }
  static float handJump(int k, size_t i) { return k ? 0 : (h01((uint32_t)i * 7 + 3) - .5f) * .07f; }  // nobody sprays a tag on a line
  static float h01(uint32_t i) {
    i = (i ^ 61) ^ (i >> 16);
    i *= 9;
    i = (i ^ (i >> 4)) * 0x27d4eb2d;
    return ((i ^ (i >> 15)) & 0xffff) / 65535.f;
  }
  static float textLong(int k, const std::string &s) {  // in sizes of its letters
    float w = 0;
    for (char c : s) w += gHand[k].l[std::max(0, std::min(94, c - 32))].adv;
    return std::max(w, .1f);
  }
  // How much wider than high a text is when nobody stretches it.
  static float textShape(int k, const std::string &s) { return textLong(k, s) / (gHand[k].hi - gHand[k].lo); }

  // ---- pictures ----
  static void smear(Paint &p, Rng &r, float x, float y, float rx, float ry, int n, float a) {  // many thin layers: thick in the middle, ragged at the edge
    for (int i = 0; i < n; i++) {
      const float k = sqrtf(r.r(0, 1)), q = r.r(0, TAU), s = (1 - k * .75f) * r.r(.5f, 1);
      p.disc(0xffffff, x + cosf(q) * rx * k * .8f, y + sinf(q) * ry * k * .8f, rx * s * .62f, ry * s * .62f, a);
    }
  }
  static void rip(Paint &p, Rng &r, float x, float y, float a, float L, float w, int depth) {  // a crack, and those that leave it
    const int n = std::max(3, (int)(L / 9));
    for (int i = 0; i < n; i++) {
      const float t = (float)i / n, q = a + r.r(-.75f, .75f), x1 = x + cosf(q) * L / n, y1 = y + sinf(q) * L / n;
      p.line(0xffffff, x, y, x1, y1, std::max(1.1f, w * (1 - t) * r.r(.6f, 1.25f)));
      x = x1, y = y1;
      a += r.r(-.10f, .10f);
      if (depth && r.chance(.16f)) rip(p, r, x, y, a + (r.chance(.5f) ? 1 : -1) * r.r(.5f, 1.2f), L * (1 - t) * r.r(.35f, .7f), w * (1 - t) * .7f, depth - 1);
    }
  }
  static void drip(Paint &p, Rng &r, int n, float a, float thin) {  // what has run down from the upper edge
    for (int i = 0; i < n; i++) {
      const float x = p.w * (.5f + (r.r(0, 1) + r.r(0, 1) - 1) * .42f), L = p.h * r.r(.25f, .97f) * (1 - fabsf(x / p.w - .5f) * 1.1f), w = r.r(thin, thin * 4);
      const int N = 24;
      for (int k = 0; k < N; k++) {
        const float t = (float)k / N, wk = w * (1 - .6f * t);
        p.fill(0xffffff, x - wk * .5f + sinf(t * 5 + i) * thin, p.h - L * (t + 1.f / N), wk, L / N + .5f, a * (1 - t) * std::min(1.f, .3f + t * 9));
      }
    }
  }
  static void bar(Paint &p, float x0, float y0, float x1, float y1, float w, unsigned c = 0xffffff) {  // with square ends
    const vec2 d = norm(vec2{x1 - x0, y1 - y0}) * (w * .5f);
    p.poly(c, {{x0 - d.y, y0 + d.x}, {x1 - d.y, y1 + d.x}, {x1 + d.y, y1 - d.x}, {x0 + d.y, y0 - d.x}});
  }
  static void ink(Paint &p, const char *s, const char *f, float size, float x, float y, unsigned c, float maxW, float rot = 0) { p.text(s, f, size, x, y, c,
      maxW, 0, 0, 0, rot); }
  static void heart(Paint &p, unsigned c, float x, float y, float s) {
    std::vector<vec2> q;
    for (int i = 0; i < 40; i++) {
      const float a = TAU * i / 40, k = sinf(a);
      q.push_back({x + s * k * k * k, y + s * (13 * cosf(a) - 5 * cosf(2 * a) - 2 * cosf(3 * a) - cosf(4 * a)) / 16});
    }
    p.poly(c, q);
  }
  static void tyre(Paint &p, const std::function<vec2(float)> &at, float w, int seed) {  // a track of rubber along a way
    Rng r(seed);
    const int N = 90;
    for (int lane = -2; lane <= 2; lane++)
      for (int i = 0; i < N; i++) {
        const vec2 a = at((float)i / N), b = at((i + 1.f) / N), d = norm(b - a), o{-d.y * lane * w * .2f, d.x * lane * w * .2f};
        const float ends = std::min(1.f, std::min(i + 1.f, (float)N - i) / 14);
        const vec2 h{-d.y * w * .085f, d.x * w * .085f};
        p.poly(0xffffff, {a + o + h, b + o + h, b + o - h, a + o - h}, ends * r.r(.45f, .85f));
      }
  }
  void decals_(Sheet &A) {
    auto put = [](const char *key, vec4 uv) { tDecal[Decals::find(key)] = uv; };
    auto add = [&](const char *key, int w, int h, const std::function<void(Paint &)> &f) { put(key, A.add(w, h, f)); };
    static const char *tag[] = {"tag-krom", "tag-zeph", "tag-sk8", "tag-ollie", "tag-dusk", "tag-tre", "tag-comply", "tag-rad"};
    for (int i = 0; i < 8; i++) put(tag[i], tTags[i]);
    for (int i = 0; i < 12; i++) put(fmt("poster-%d", i + 1).c_str(), tPosters[i]);
    put("piece-orchard", tGraf), put("mural-party", tMural), put("chalk-hopscotch", tChalk[0]), put("chalk-words", tChalk[1]);
    for (int k = 0; k < 2; k++)
      add(k ? "scrawl-2" : "scrawl-1", 560, 250, [&](Paint &p) {  // years of names on top of each other
        static const char *t[] = {"KROM", "ZEPH", "no comply", "TRE", "DUSK", "OLLIE", "3RD RAIL", "late again", "MOTH", "SLO", "pigeon", "ROOF CLUB",
            "METHOD", "427", "RAD"};
        static const unsigned c[] = {0x3ad0e8, 0xf23c78, 0xf7d02c, 0x7ee04a, 0xb070ff, 0xff7a2a, 0xf0f0f0, 0xe23030, 0x141418, 0x2f6fd0};
        static const char *f[] = {F_MARK, F_BRUSH, F_CHALK, F_FUTURA, F_IMPACT, F_MARK};
        Rng r(k * 11 + 3);
        for (int i = 0; i < 14; i++) p.disc(c[r.i(10)], r.r(70, 490), r.r(60, 190), r.r(24, 56), r.r(18, 44), .85f);
        for (int i = 0; i < 40; i++) {
          const bool big = i > 27;
          const float x = r.r(110, 450), y = r.r(40, 210), size = big ? r.r(64, 100) : r.r(24, 48), rot = r.r(-.2f, .2f);
          const unsigned in = c[r.i(10)];
          p.text(t[r.i(15)], f[r.i(6)], size, x, y, in, big ? 240.f : 170.f, 0, i & 1 ? 0x101014 : 0xf4f0e4, big ? 11 : i % 3 ? 0.f : 5.f, rot);
        }
      });
    add("piece-flow", 1000, 436, [](Paint &p) {
      static const char *L[] = {"F", "L", "O", "W"};
      static const float X[] = {190, 390, 600, 820}, T[] = {.10f, -.05f, .06f, -.09f};
      for (int i = 0; i < 9; i++) p.disc(0x2a1a5e, 120 + i * 96.f, 150 + 60 * sinf(i * 1.9f), 120, 104);
      for (int i = 0; i < 9; i++) p.disc(0x5a3ab8, 126 + i * 94.f, 164 + 56 * sinf(i * 1.9f), 100, 84);
      for (int i = 0; i < 4; i++)
        for (int k = 9; k >= 0; k--) p.text(L[i], F_FUTURA, 340, X[i] + 4 * k, 226 - 4 * k, 0x100c20, 220, 0, 0x100c20, 44, T[i]);
      for (int i = 0; i < 4; i++) p.text(L[i], F_FUTURA, 340, X[i], 226, 0xffffff, 220, 0, 0xffffff, 34, T[i]);
      for (int i = 0; i < 4; i++) p.text(L[i], F_FUTURA, 340, X[i], 226, 0x0a5a6a, 220, 0, 0x0a5a6a, 20, T[i]);
      for (int i = 0; i < 4; i++) {
        banded(p, L[i], F_FUTURA, 340, X[i], 226, 0x18d0b8, 0xe8ff5a, 220, T[i], 14);
        p.disc(0xffffff, X[i] - 44, 312, 17, 10, .9f);
      }
      star(p, 0xfff6a0, 70, 350, 40, 4, .22f), star(p, 0xfff6a0, 940, 92, 34, 4, .22f), star(p, 0xffffff, 495, 396, 24, 4, .22f);
    });
    add("piece-monster", 460, 460, [](Paint &p) {
      for (int pass = 0; pass < 2; pass++) {
        const unsigned c = pass ? 0x6adf3a : 0x121018;
        const float g = pass ? 0.f : 13.f;
        p.disc(c, 230, 215, 160 + g, 165 + g);
        for (float s : {-1.f, 1.f}) {
          p.poly(c, {{230 + s * (70 - g), 350}, {230 + s * (165 + g), 440 + g}, {230 + s * (150 + g), 300 - g}});
          p.disc(c, 230 + s * 96, 58, 56 + g, 34 + g);
        }
      }
      p.disc(0xbdf58a, 230, 160, 104, 96);
      p.disc(0x121018, 230, 285, 78), p.disc(0xffffff, 230, 285, 67), p.disc(0xe5186f, 240, 276, 34), p.disc(0x121018, 243, 274, 18), p.disc(0xffffff, 253,
          288, 8);
      p.poly(0x121018, {{112, 176}, {348, 176}, {318, 108}, {262, 84}, {198, 84}, {142, 108}});
      for (int i = 0; i < 6; i++) p.poly(0xffffff, {{122 + i * 37.f, 176}, {154 + i * 37.f, 176}, {138 + i * 37.f, 146}});
      for (int i = 0; i < 3; i++) p.poly(0xffffff, {{182 + i * 34.f, 88}, {208 + i * 34.f, 88}, {195 + i * 34.f, 114}});
      p.disc(0x4aa82a, 120, 250, 13), p.disc(0x4aa82a, 344, 236, 16), p.disc(0x4aa82a, 326, 274, 9), p.disc(0x4aa82a, 138, 222, 8);
    });
    add("piece-crown", 320, 224, [](Paint &p) {
      static const vec2 q[] = {{30, 40}, {20, 176}, {92, 104}, {160, 196}, {228, 104}, {300, 176}, {290, 40}, {30, 40}};
      for (int i = 0; i + 1 < 8; i++) p.line(0xffffff, q[i].x, q[i].y, q[i + 1].x, q[i + 1].y, 20);
      p.line(0xffffff, 44, 76, 276, 80, 10);
      for (float x : {92.f, 160.f, 228.f}) p.line(0xffffff, x, 38, x, 14, 6);
    });
    add("piece-heart", 256, 256, [](Paint &p) {
      heart(p, 0xffffff, 128, 146, 112);
      Rng r(4);
      for (float x : {70.f, 104.f, 131.f, 172.f}) p.line(0xffffff, x, 90, x, r.r(8, 44), 7);
    });
    add("stencil-pigeon", 300, 300, [](Paint &p) {  // with a slice of cake
      p.poly(0xffffff, {{60, 150}, {20, 96}, {80, 112}, {130, 80}, {190, 88}, {226, 130}, {232, 190}, {196, 176}, {120, 178}});
      p.disc(0xffffff, 220, 220, 30, 28), p.poly(0xffffff, {{244, 228}, {282, 214}, {246, 206}});
      p.line(0xffffff, 150, 82, 146, 30, 7), p.line(0xffffff, 182, 86, 186, 30, 7);
      for (float x : {146.f, 186.f}) p.line(0xffffff, x - 16, 28, x + 18, 28, 6);
      p.poly(0xffffff, {{248, 100}, {292, 100}, {292, 62}, {248, 62}}), p.disc(0xffffff, 270, 114, 9);
      CGContextSaveGState(p.g);
      CGContextSetBlendMode(p.g, kCGBlendModeClear);
      p.disc(0, 228, 226, 6), p.line(0, 72, 140, 178, 118, 6), p.line(0, 92, 156, 190, 138, 6), p.line(0, 198, 186, 238, 198, 7), p.line(0, 246, 82, 294, 82,
          5);
      CGContextRestoreGState(p.g);
    });
    add("mural-river", 1500, 500, [](Paint &p) {
      for (int i = 0; i < 25; i++) p.col(mix3(0xf7c65a, 0x1f5a8a, i / 24.f)), CGContextFillRect(p.g, CGRectMake(0, i * 20.f, 1500, 21));
      p.disc(0xfff0c0, 1130, 250, 96), p.disc(0xffffff, 1130, 250, 74);
      for (int k = 0; k < 3; k++) {
        static const unsigned c[] = {0x5a7a9a, 0x3a5678, 0x203a56};
        std::vector<vec2> q = {{0, 0}};
        for (int i = 0; i <= 30; i++) q.push_back({i * 50.f, 250 - k * 46.f + 40 * sinf(i * (.45f + k * .2f) + k * 2.1f) + 16 * sinf(i * 1.7f + k)});
        q.push_back({1500, 0});
        p.poly(c[k], q);
      }
      for (int i = 0; i < 9; i++) {
        std::vector<vec2> q;
        const float y = 118 - i * 13.f;
        for (int x = 0; x <= 30; x++) q.push_back({x * 50.f, y + 7 * sinf(x * .9f + i * 1.3f)});
        q.push_back({1500, 0}), q.push_back({0, 0});
        p.poly(hex(mix3(0x2fa0a8, 0x0e3a5c, i / 8.f)), q);
      }
      auto fish = [&](float x, float y, float s, unsigned c, unsigned d) {
        p.disc(c, x, y, 90 * s, 34 * s), p.poly(c, {{x - 78 * s, y}, {x - 132 * s, y + 38 * s}, {x - 118 * s, y}, {x - 132 * s, y - 38 * s}});
        for (int i = 0; i < 5; i++) p.ring(d, x - 40 * s + i * 20 * s, y, 13 * s, 3 * s);
        p.disc(0xffffff, x + 62 * s, y + 9 * s, 9 * s), p.disc(0x101018, x + 64 * s, y + 9 * s, 5 * s);
      };
      fish(300, 62, 1.1f, 0xf0703c, 0xffd46a), fish(720, 44, .8f, 0xf23c78, 0xffc0d8), fish(1190, 66, 1, 0xf7d02c, 0xf08a3c);
      for (int i = 0; i < 6; i++) {  // birds that carry a banner
        const float x = 130 + i * 118.f, y = 420 + 22 * sinf(i * 1.4f);
        p.line(0xffffff, x - 26, y + 14, x, y, 7), p.line(0xffffff, x, y, x + 26, y + 14, 7);
      }
      p.text("THE RIVER REMEMBERS", F_ROCK, 104, 560, 330, 0xfff6e0, 1000, 0, 0x14304a, 16, .015f);
    });
    add("poster-rollers", 400, 600, [](Paint &p) {
      for (int i = 0; i < 20; i++) p.col(mix3(0x140f30, 0x7a2a8a, i / 19.f)), CGContextFillRect(p.g, CGRectMake(0, i * 30.f, 400, 31));
      p.disc(0xffe9a8, 200, 330, 118);
      p.fill(0x0c0a1c, 0, 0, 400, 176);
      bar(p, 96, 222, 310, 250, 15, 0x0c0a1c), bar(p, 90, 240, 100, 218, 13, 0x0c0a1c), bar(p, 304, 270, 312, 244, 13, 0x0c0a1c);
      p.disc(0x0c0a1c, 128, 212, 15), p.disc(0x0c0a1c, 282, 232, 15);
      bar(p, 160, 236, 186, 306, 20, 0x0c0a1c), bar(p, 246, 246, 232, 306, 20, 0x0c0a1c), bar(p, 186, 306, 240, 306, 24, 0x0c0a1c), bar(p, 212, 304, 204, 392,
          34, 0x0c0a1c);
      bar(p, 206, 380, 128, 408, 14, 0x0c0a1c), bar(p, 206, 380, 288, 420, 14, 0x0c0a1c), p.disc(0x0c0a1c, 206, 418, 24);
      ink(p, "MIDNIGHT", F_IMPACT, 92, 200, 542, 0xffffff, 360), ink(p, "ROLL", F_FUTURA, 140, 200, 112, 0xff5aa0, 360);
      ink(p, "EVERY FULL MOON * BRING A LAMP", F_COND, 28, 200, 30, 0xffe9a8, 360);
    });
    add("poster-ferry", 400, 600, [](Paint &p) {
      p.all(0xe8dcc0), p.fill(0xb8402c, 20, 176, 360, 300), p.disc(0xf0b84a, 280, 380, 62);
      for (int i = 0; i < 5; i++) p.fill(i & 1 ? 0x1c3a4a : 0x28566a, 20, 176 + i * 16.f, 360, 17);
      p.poly(0x15181c, {{70, 250}, {330, 250}, {300, 214}, {96, 214}}), p.fill(0xe8dcc0, 120, 250, 150, 34), p.fill(0x15181c, 176, 284, 34, 48);
      for (int i = 0; i < 6; i++) p.fill(0xf0b84a, 128 + i * 24.f, 260, 13, 13);
      for (int i = 0; i < 5; i++) p.disc(0xe8dcc0, 200 - i * 26.f, 350 + i * 20.f, 14 + i * 5.f, 10 + i * 4.f, .8f - i * .12f);
      ink(p, "THE LAST", F_ROCK, 66, 200, 548, 0x15181c, 350), ink(p, "FERRY", F_ROCK, 150, 200, 124, 0xb8402c, 350);
      ink(p, "NOBODY ABOARD KNOWS THE WAY", F_COPPER, 24, 200, 56, 0x15181c, 350), ink(p, "NOW SHOWING", F_COND, 30, 200, 26, 0x15181c, 350);
    });
    add("poster-brass", 400, 600, [](Paint &p) {
      p.all(0xf5b81c);
      for (int i = 0; i < 14; i++) {
        const float a = TAU * i / 14;
        p.poly(0xe8862c, {{200, 320}, {200 + cosf(a) * 600, 320 + sinf(a) * 600}, {200 + cosf(a + .22f) * 600, 320 + sinf(a + .22f) * 600}});
      }
      p.poly(0x16325c, {{80, 330}, {250, 344}, {346, 430}, {346, 230}, {250, 316}, {80, 316}}), p.disc(0x16325c, 346, 330, 22, 100), p.disc(0xf5e0a0, 350,
          330, 13, 80);
      p.line(0x16325c, 130, 296, 236, 296, 13), p.line(0x16325c, 130, 296, 130, 326, 13), p.line(0x16325c, 236, 296, 236, 326, 13);
      for (int i = 0; i < 3; i++) p.fill(0x16325c, 150 + i * 28.f, 340, 13, 44), p.disc(0x16325c, 156.5f + i * 28, 390, 12, 7);
      p.fill(0x16325c, 0, 480, 400, 120), p.fill(0x16325c, 0, 0, 400, 150);
      ink(p, "SIDEWALK", F_FUTURA, 82, 200, 556, 0xf5e0a0, 370), ink(p, "BRASS BAND", F_COND, 42, 200, 506, 0xf5b81c, 370);
      ink(p, "SUNDAY AT NOON", F_IMPACT, 54, 200, 104, 0xffffff, 370), ink(p, "FREE * LOUD * COME DANCING", F_COND, 28, 200, 44, 0xf5b81c, 370);
    });
    add("flyer-cat", 210, 294, [](Paint &p) {
      p.all(0xf8f6ee), ink(p, "LOST CAT", F_IMPACT, 52, 105, 262, 0xc21d1d, 190);
      p.fill(0xb8c4c8, 30, 104, 150, 126), p.disc(0x3a3630, 105, 146, 46, 40), p.disc(0x3a3630, 105, 184, 32, 28);
      for (float s : {-1.f, 1.f}) p.poly(0x3a3630, {{105 + s * 8, 206}, {105 + s * 30, 226}, {105 + s * 32, 188}}), p.disc(0xd8e04a, 105 + s * 12, 188, 6, 5),
          p.disc(0x101010, 105 + s * 12, 188, 2, 5);
      ink(p, "answers to Biscuit", F_MARK, 24, 105, 82, 0x141414, 190), ink(p, "or to any fridge", F_MARK, 20, 105, 56, 0x141414, 190), ink(p, "555-0186",
          F_COND, 32, 105, 24, 0x141414, 190);
    });
    add("flyer-room", 210, 294, [](Paint &p) {  // with strips to tear off
      p.all(0xf4e87a), ink(p, "ROOM", F_IMPACT, 60, 105, 252, 0x141414, 180), ink(p, "TO LET", F_IMPACT, 48, 105, 200, 0x141414, 180);
      ink(p, "4th floor, no lift", F_MARK, 21, 105, 160, 0x141414, 190), ink(p, "good view of a wall", F_MARK, 21, 105, 134, 0x141414, 190);
      CGContextSaveGState(p.g);
      CGContextSetBlendMode(p.g, kCGBlendModeClear);
      for (int i = 1; i < 7; i++) p.fill(0, i * 30.f - 1, 0, 2, 92);
      p.fill(0, 60, 0, 30, 80), p.fill(0, 150, 0, 30, 84);
      CGContextRestoreGState(p.g);
      for (int i : {0, 1, 3, 4, 6}) p.text("555-0123", F_COND, 17, i * 30.f + 15, 46, 0x141414, 80, 0, 0, 0, PI / 2);
    });
    add("flyer-lessons", 210, 294, [](Paint &p) {
      p.all(0xa8d8e8), ink(p, "GUITAR", F_FUTURA, 56, 105, 258, 0x1c2a5c, 190), ink(p, "LESSONS", F_FUTURA, 44, 105, 212, 0x1c2a5c, 190);
      p.disc(0x9c5a24, 76, 112, 34), p.disc(0x9c5a24, 104, 134, 25), p.disc(0x1a1008, 86, 120, 11), bar(p, 104, 134, 176, 190, 9, 0x4a2a10);
      ink(p, "you will not need", F_BRUSH, 26, 105, 58, 0x1c2a5c, 190), ink(p, "NEIGHBOURS", F_COND, 32, 105, 24, 0xc21d1d, 190);
    });
    add("notice", 400, 200, [](Paint &p) {
      p.all(0xf2efe4), p.frame(0xb3141b, 10, 7), ink(p, "POST NO BILLS", F_IMPACT, 64, 200, 128, 0xb3141b, 350), ink(p, "NOT EVEN THIS ONE", F_COND, 32, 200,
          58, 0x141414, 340);
    });
    add("sticker-hello", 300, 200, [](Paint &p) {
      p.all(0xd01f2c), p.fill(0xffffff, 10, 26, 280, 104), ink(p, "HELLO", F_HELV, 46, 150, 172, 0xffffff, 270), ink(p, "my name is", F_HELV, 20, 150, 142,
          0xffffff, 270);
      ink(p, "nobody", F_MARK, 78, 150, 78, 0x1a1a4a, 250, .05f);
    });
    add("sticker-smile", 200, 200, [](Paint &p) {
      p.disc(0x111111, 100, 100, 98), p.disc(0xf7d02c, 100, 100, 90), p.disc(0x111111, 68, 126, 10, 17), p.disc(0x111111, 132, 126, 10, 17);
      for (int i = 0; i < 16; i++) {
        const float a = PI * (1.12f + .76f * i / 16), b = PI * (1.12f + .76f * (i + 1) / 16);
        p.line(0x111111, 100 + cosf(a) * 56, 100 + sinf(a) * 56, 100 + cosf(b) * 56, 100 + sinf(b) * 56, 9);
      }
    });
    add("sticker-bolt", 200, 200, [](Paint &p) {
      p.disc(0xffffff, 100, 100, 98), p.disc(0x2a3ad0, 100, 100, 88);
      p.poly(0xf7d02c, {{118, 180}, {52, 92}, {92, 92}, {76, 22}, {150, 118}, {108, 118}});
    });
    add("sticker-eye", 200, 200, [](Paint &p) {
      p.poly(0x111111, {{100, 198}, {198, 100}, {100, 2}, {2, 100}}), p.poly(0x20d08a, {{100, 184}, {184, 100}, {100, 16}, {16, 100}});
      p.disc(0xffffff, 100, 100, 58, 32), p.disc(0x111111, 100, 100, 25), p.disc(0xffffff, 109, 109, 7);
    });
    // On the ground: white, and the colour comes with the decal.
    auto arrow = [](Paint &p, float x, float y, float a, float s) {
      const vec2 d{cosf(a) * s, sinf(a) * s}, q{-d.y, d.x};
      p.poly(0xffffff, {{x + d.x, y + d.y}, {x + q.x * .72f, y + q.y * .72f}, {x - q.x * .72f, y - q.y * .72f}});
    };
    add("arrow-ahead", 160, 544, [](Paint &p) { p.fill(0xffffff, 60, 6, 40, 340), p.poly(0xffffff, {{80, 536}, {8, 330}, {152, 330}}); });
    for (int k = 0; k < 2; k++)
      add(k ? "arrow-right" : "arrow-left", 256, 512, [&](Paint &p) {
        const float s = k ? 1.f : -1.f, x = 128 - s * 56;
        p.fill(0xffffff, x - 20, 6, 40, 330), bar(p, x - s * 20, 356, x + s * 80, 356, 44), arrow(p, x + s * 66, 356, k ? 0 : PI, 110);
      });
    add("mark-line", 512, 20, [](Paint &p) { p.all(0xffffff); });
    add("mark-dashes", 1024, 20, [](Paint &p) {
      for (int i = 0; i < 4; i++) p.fill(0xffffff, 48 + i * 256.f, 0, 160, 20);
    });
    add("mark-hatch", 384, 256, [](Paint &p) {
      for (int i = -2; i < 8; i++) bar(p, i * 64.f - 20, -20, i * 64.f + 276, 276, 15);
      CGContextSetLineWidth(p.g, 15), CGContextStrokeRect(p.g, CGRectMake(8, 8, 368, 240));
    });
    add("mark-cross", 256, 256, [](Paint &p) { bar(p, 24, 24, 232, 232, 34), bar(p, 24, 232, 232, 24, 34); });
    add("mark-ring", 320, 320, [](Paint &p) { p.ring(0xffffff, 160, 160, 144, 22); });
    add("mark-bay", 320, 640, [](Paint &p) { p.fill(0xffffff, 0, 0, 15, 640), p.fill(0xffffff, 305, 0, 15, 640), p.fill(0xffffff, 0, 625, 320, 15); });
    add("mark-cycle", 360, 232, [](Paint &p) {
      p.ring(0xffffff, 74, 74, 58, 14), p.ring(0xffffff, 286, 74, 58, 14);
      bar(p, 74, 74, 130, 164, 13), bar(p, 130, 164, 236, 164, 13), bar(p, 236, 164, 170, 74, 13), bar(p, 74, 74, 170, 74, 13), bar(p, 170, 74, 122, 182, 13);
      bar(p, 286, 74, 230, 190, 13), bar(p, 100, 186, 144, 186, 14), bar(p, 230, 190, 262, 200, 13);
    });
    add("mark-survey", 400, 250, [](Paint &p) {
      bar(p, 20, 120, 330, 128, 14), bar(p, 290, 166, 334, 128, 14), bar(p, 290, 88, 334, 128, 14), bar(p, 20, 80, 24, 164, 14);
      ink(p, "GAS 1.2", F_MARK, 84, 180, 200, 0xffffff, 330, .03f), ink(p, "ASK FIRST", F_MARK, 54, 200, 46, 0xffffff, 330, -.03f);
    });
    add("chalk-sun", 360, 360, [](Paint &p) {
      Rng r(8);
      for (int k = 0; k < 3; k++) p.ring(0xf7d060, 180 + r.r(-3, 3), 180 + r.r(-3, 3), 80 + k * 3.f, 4);
      for (int i = 0; i < 12; i++) {
        const float a = TAU * i / 12 + r.r(-.05f, .05f);
        for (int k = 0; k < 2; k++) p.line(i & 1 ? 0xf7a8c0 : 0xf7d060, 180 + cosf(a) * 104, 180 + sinf(a) * 104, 180 + cosf(a + .03f * k) * r.r(140, 168),
            180 + sinf(a + .03f * k) * 160, 6);
      }
      for (float x : {152.f, 208.f}) p.disc(0x9ad8f0, x, 200, 9);
      for (int i = 0; i < 10; i++) {
        const float a = PI * (1.15f + .7f * i / 10), b = PI * (1.15f + .7f * (i + 1) / 10);
        p.line(0xf7a8c0, 180 + cosf(a) * 44, 186 + sinf(a) * 44, 180 + cosf(b) * 44, 186 + sinf(b) * 44, 6);
      }
    });
    add("tyre-straight", 200, 780, [](Paint &p) {
      for (float x : {26.f, 174.f}) tyre(p, [&](float t) { return vec2{x + 4 * sinf(t * 3), t * 780}; }, 40, (int)x);
    });
    add("tyre-curve", 512, 512, [](Paint &p) {
      for (float R : {330.f, 452.f}) tyre(p, [&](float t) { return vec2{4 + cosf(t * PI / 2) * R, 4 + sinf(t * PI / 2) * (R + 24 * t)}; }, 32, (int)R);
    });
    add("tyre-ring", 512, 512, [](Paint &p) {
      for (int i = 0; i < 4; i++) tyre(p, [&](float t) { const float a = t * TAU * 1.04f + i * 1.7f, R = 150 + i * 22.f;
          return vec2{256 + cosf(a) * R + 14 * sinf(i * 2.f), 256 + sinf(a) * R + 14 * cosf(i * 3.f)}; }, 26, i);
    });
    // Damage and stains: also white where they only darken, and in colours of their own where one looks into something.
    add("crack-long", 640, 192, [](Paint &p) {
      Rng r(12);
      rip(p, r, 6, 92, .02f, 640, 9, 2), rip(p, r, 150, 96, -.5f, 170, 6, 1), rip(p, r, 400, 100, .6f, 150, 6, 1);
    });
    add("crack-web", 448, 448, [](Paint &p) {
      Rng r(5);
      for (int i = 0; i < 9; i++) rip(p, r, 224, 224, TAU * i / 9 + r.r(-.2f, .2f), r.r(170, 226), 8, 1);
      for (int k = 1; k < 4; k++)
        for (int i = 0; i < 9; i++) {
          if (r.chance(.25f)) continue;
          const float a = TAU * i / 9, b = TAU * (i + .8f) / 9, R = k * 42.f + r.r(-10, 10);
          p.line(0xffffff, 224 + cosf(a) * R, 224 + sinf(a) * R, 224 + cosf(b) * R * r.r(.9f, 1.1f), 224 + sinf(b) * R, r.r(1.5f, 4));
        }
      smear(p, r, 224, 224, 40, 40, 14, .12f);
    });
    add("crack-branch", 448, 448, [](Paint &p) {
      Rng r(21);
      rip(p, r, 20, 420, -.8f, 560, 11, 3), rip(p, r, 200, 250, .7f, 260, 7, 2);
    });
    add("pothole", 400, 320, [](Paint &p) {
      Rng r(3);
      auto edge = [&](float k, unsigned c, int seed) {
        Rng q(seed);
        std::vector<vec2> o;
        for (int i = 0; i < 34; i++) {
          const float a = TAU * i / 34, w = 1 + .16f * sinf(a * 3 + 1) + q.r(-.09f, .09f);
          o.push_back({200 + cosf(a) * 158 * k * w, 160 + sinf(a) * 118 * k * w});
        }
        p.poly(c, o);
      };
      edge(1.06f, 0x5a5650, 1), edge(1, 0x24221f, 1), edge(.84f, 0x3e3a34, 2), edge(.62f, 0x4e463a, 3), edge(.40f, 0x3a332a, 4);
      for (int i = 0; i < 190; i++) {
        const float a = r.r(0, TAU), k = sqrtf(r.r(0, 1)), s = r.r(2, 7);
        const unsigned c = r.chance(.5f) ? 0x77706a : r.chance(.5f) ? 0x5c554c : 0x1c1a18;
        p.disc(c, 200 + cosf(a) * 140 * k, 160 + sinf(a) * 100 * k, s, s * .8f);
      }
    });
    add("patch", 480, 320, [](Paint &p) {
      p.poly(0x0c0c0e, {{8, 14}, {470, 6}, {474, 310}, {12, 314}}), p.poly(0x2e2e31, {{22, 28}, {458, 20}, {460, 296}, {26, 300}});
      Rng r(6);
      for (int i = 0; i < 2600; i++) p.disc(r.chance(.5f) ? 0x47464a : 0x1c1c1f, r.r(26, 454), r.r(28, 294), r.r(1, 3), -1, .8f);
      for (int i = 0; i < 5; i++) p.fill(0x18181b, 26, 60 + i * 52.f, 430, 5, .5f);
    });
    add("plaster", 512, 370, [](Paint &p) {  // bricks where the render has come off
      Rng r(10);
      auto rim = [&](float k, unsigned c) {
        Rng q(77);
        std::vector<vec2> o;
        for (int i = 0; i < 46; i++) {
          const float a = TAU * i / 46, w = .86f + .10f * sinf(a * 2 + 2) + .07f * sinf(a * 5) + q.r(-.06f, .06f);
          o.push_back({256 + cosf(a) * 240 * k * w, 185 + sinf(a) * 172 * k * w});
        }
        if (c)
          p.poly(c, o);
        else {
          CGContextMoveToPoint(p.g, o[0].x, o[0].y);
          for (vec2 v : o) CGContextAddLineToPoint(p.g, v.x, v.y);
          CGContextClosePath(p.g), CGContextClip(p.g);
        }
      };
      rim(1.07f, 0xc8c0b0), rim(1.02f, 0x7c7468);
      CGContextSaveGState(p.g);
      rim(1, 0);
      p.all(0x8f867a);
      for (int j = 0; j < 18; j++)
        for (int i = -1; i < 9; i++) p.fill(hex(mix3(0x6a2e20, 0xa85a40, r.r(0, 1))), i * 62.f + (j & 1 ? 31 : 0), j * 21.f, 57, 17);
      p.fill(0x1a1410, 0, 330, 512, 40, .3f);
      CGContextRestoreGState(p.g);
    });
    add("holes", 320, 320, [](Paint &p) {
      Rng r(15);
      static const vec2 at[] = {{70, 230}, {130, 150}, {200, 214}, {250, 120}, {110, 66}, {214, 52}, {270, 260}};
      for (vec2 q : at) {
        for (int i = 0; i < 9; i++) p.poly(0x9a948a, {{q.x + r.r(-5, 5), q.y + r.r(-5, 5)}, {q.x + r.r(-22, 22), q.y + r.r(-22, 22)}, {q.x + r.r(-22, 22),
            q.y + r.r(-22, 22)}}, .8f);
        p.disc(0x4a463f, q.x, q.y, 12), p.disc(0x0a0a0a, q.x - 1, q.y + 1, 8);
      }
    });
    add("oil", 320, 252, [](Paint &p) {
      Rng r(2);
      smear(p, r, 150, 130, 136, 104, 90, .10f), smear(p, r, 170, 120, 60, 46, 40, .16f);
      for (int i = 0; i < 18; i++) p.disc(0xffffff, r.r(20, 300), r.r(16, 236), r.r(2, 8), -1, .5f);
    });
    add("damp", 400, 320, [](Paint &p) {
      Rng r(31);
      smear(p, r, 200, 160, 180, 140, 150, .07f), smear(p, r, 130, 120, 100, 80, 50, .07f);
    });
    add("rust", 300, 240, [](Paint &p) {
      Rng r(41);
      smear(p, r, 150, 120, 130, 100, 90, .10f);
      for (int i = 0; i < 260; i++) p.disc(0xffffff, 150 + (r.r(0, 1) + r.r(0, 1) - 1) * 130, 120 + (r.r(0, 1) + r.r(0, 1) - 1) * 100, r.r(1, 4), -1, .5f);
    });
    add("moss", 400, 225, [](Paint &p) {
      Rng r(51);
      for (int i = 0; i < 900; i++) {
        const float x = r.r(10, 390), k = 1 - fabsf(x / 200 - 1), y = r.r(0, 1) * r.r(0, 1) * 205 * (.35f + .65f * k) + 6, s = r.r(3, 11);
        p.disc(0xffffff, x, y, s, s * .8f, r.r(.2f, .6f));
      }
    });
    add("soot", 360, 360, [](Paint &p) {
      Rng r(61);
      smear(p, r, 180, 150, 160, 140, 130, .07f), smear(p, r, 180, 230, 90, 124, 80, .08f);
    });
    add("gum", 320, 320, [](Paint &p) {
      Rng r(71);
      for (int i = 0; i < 30; i++) {
        const float s = r.r(3, 8);
        p.disc(0xffffff, r.r(12, 308), r.r(12, 308), s, s * r.r(.7f, 1.2f), .8f);
      }
    });
    add("leak-grime", 240, 560, [](Paint &p) {
      Rng r(81);
      drip(p, r, 46, .30f, 3);
    });
    add("leak-rust", 200, 550, [](Paint &p) {
      Rng r(91);
      drip(p, r, 30, .42f, 2.6f), smear(p, r, 100, 520, 70, 26, 30, .15f);
    });
    add("leak-lime", 220, 490, [](Paint &p) {
      Rng r(101);
      drip(p, r, 26, .5f, 2.4f);
    });
    hands_(A);
  }
  void paintDecals() { pack(&Kit::decals_); }

  // ---- cutting ----
  struct Tri {
    vec3 a, b, c, n;
  };
  struct Patch {  // a rectangle of the decal, seen from its middle, and what is painted in it
    float x0, y0, x1, y1;
    vec4 uv;
    int flags;
  };
  static bool takes(uint8_t m) {  // whether something sticks to that material
    switch (m) {
      case M_WATER:
      case M_RIVER:
      case M_LEAF:
      case M_FENCE:
      case M_PANE:
      case M_GLOW:
      case M_SCREEN:
      case M_DECAL:
        return false;
      default:
        return true;
    }
  }
  static bool fixed(int kind) { return PROPS[kind].mass <= 0; }  // a thing in the street that nobody can knock over
  // The triangles of a mesh that touch a box. X: where the mesh stands, nullptr: where it says.
  static void gather(const Mesh &m, const mat4 *X, vec3 lo, vec3 hi, std::vector<Tri> &o) {
    for (size_t i = 0; i + 2 < m.i.size(); i += 3) {
      const Vtx &a = m.v[m.i[i]], &b = m.v[m.i[i + 1]], &c = m.v[m.i[i + 2]];
      if (!takes(a.m[0])) continue;
      Tri t{a.p, b.p, c.p, {}};
      if (X) t.a = xform(*X, t.a), t.b = xform(*X, t.b), t.c = xform(*X, t.c);
      if (std::max({t.a.x, t.b.x, t.c.x}) < lo.x || std::min({t.a.x, t.b.x, t.c.x}) > hi.x || std::max({t.a.z, t.b.z, t.c.z}) < lo.z ||
          std::min({t.a.z, t.b.z, t.c.z}) > hi.z || std::max({t.a.y, t.b.y, t.c.y}) < lo.y || std::min({t.a.y, t.b.y, t.c.y}) > hi.y)
        continue;
      if (a.m[0] == M_SIGN && a.m[3] < 128) {  // printed signs have holes, and over a hole the decal would hang in the air
        const vec2 q = (a.uv + b.uv + c.uv) * (1 / 3.f);
        auto hole = [&](vec2 v) { return !gAtlas.full(v + (q - v) * .1f); };
        if (hole(q) || hole(a.uv) || hole(b.uv) || hole(c.uv)) continue;
      }
      vec3 n = cross(t.b - t.a, t.c - t.a), k = a.n + b.n + c.n;
      const float L = len(n);
      if (L < 1e-8f) continue;
      if (X) k = xdir(*X, k);
      if (dot(n, k) < 0) n = n * -1.f, std::swap(t.b, t.c);
      t.n = n / L;
      o.push_back(t);
    }
  }
  static std::vector<Patch> patches(const Edit &e) {
    const DecalDef &d = DECALS[e.what];
    const float w = e.size.x, h = e.size.y;
    if (d.how != DH_TEXT) return {{-w * .5f, -h * .5f, w * .5f, h * .5f, tDecal[e.what], d.how}};
    std::vector<Patch> o;
    const Hand &H = gHand[e.what];
    const float sx = w / textLong(e.what, e.text), sy = h / (H.hi - H.lo);
    for (int pass = e.edge ? 0 : 1; pass < 2; pass++) {  // all outlines first, for letters that touch
      float x = -w * .5f;
      for (size_t i = 0; i < e.text.size(); i++) {
        const Letter &l = H.l[std::max(0, std::min(94, e.text[i] - 32))];
        const float x0 = x + l.ox * sx, y0 = -h * .5f + (l.oy - H.lo + handJump(e.what, i)) * sy;
        if (l.w > 0) o.push_back({x0, y0, x0 + l.w * sx, y0 + l.h * sy, l.uv, DH_PAINT | DF_LETTER | (pass ? 0 : DF_RIM) | (e.edge == 2 ? DF_WHITE : 0)});
        x += l.adv * sx;
      }
    }
    return o;
  }
  // How far before and behind its middle a decal still finds its surface.
  static float before(const Edit &e) { return std::min(.8f, .12f + .06f * std::max(e.size.x, e.size.y)); }
  static float behind(const Edit &e) { return std::min(1.5f, .12f + .12f * std::max(e.size.x, e.size.y)); }
  static void boxOf(const Edit &e, float more, vec3 &lo, vec3 &hi) {
    const float R = behind(e) + more;
    const vec3 r = DecalFrame(e.p, e.out, e.yaw).reach(e.size.x * 1.15f, e.size.y * 1.15f) + vec3{R, R, R};
    lo = e.p - r, hi = e.p + r;
  }
  static const int COVER = 12;  // points each way at which it is asked whether there is something below
  // Cuts e out of these triangles and adds it to a mesh. more: the surface may lie so much further away than usual, for the coarse walls of a distant look.
  // under: for each of COVER x COVER points whether there is something below it.
  static void cut(const Edit &e, const std::vector<Tri> &from, Mesh &to, float more = 0, std::vector<uint8_t> *under = nullptr) {
    struct Poly3 {
      vec3 v[12];
      int k;
      vec3 n;
    };
    static const int MOST = 6000;  // triangles of one decal: nobody can bring the picture down with a decal on a pile of small things
    const DecalFrame f(e.p, e.out, e.yaw);
    const DecalDef &d = DECALS[e.what];
    const std::vector<Patch> part = patches(e);
    float lo[3] = {-e.size.x * .5f, -e.size.y * .5f, -behind(e) - more}, hi[3] = {e.size.x * .5f, e.size.y * .5f, before(e) + more};
    for (const Patch &q : part) lo[0] = std::min(lo[0], q.x0), lo[1] = std::min(lo[1], q.y0), hi[0] = std::max(hi[0], q.x1), hi[1] = std::max(hi[1], q.y1);
    auto clip = [](Poly3 &p, int axis, float at, float side) {  // keeps what is on that side
      Poly3 o;
      o.k = 0, o.n = p.n;
      auto c = [&](vec3 v) { return ((axis == 0 ? v.x : axis == 1 ? v.y : v.z) - at) * side; };
      for (int i = 0; i < p.k && o.k < 11; i++) {
        const vec3 a = p.v[i], b = p.v[(i + 1) % p.k];
        const float ca = c(a), cb = c(b);
        if (ca >= 0) o.v[o.k++] = a;
        if ((ca >= 0) != (cb >= 0) && o.k < 12) o.v[o.k++] = lerp(a, b, ca / (ca - cb));
      }
      p = o;
    };
    std::vector<Poly3> piece;
    for (const Tri &t : from) {
      if (dot(t.n, f.n) < .35f) continue;
      Poly3 p;
      p.k = 3, p.n = t.n;
      const vec3 w[3] = {t.a, t.b, t.c};
      for (int i = 0; i < 3; i++) p.v[i] = {dot(w[i] - f.p, f.r), dot(w[i] - f.p, f.u), dot(w[i] - f.p, f.n)};
      for (int k = 0; k < 3 && p.k > 2; k++) {
        clip(p, k, lo[k], 1);
        if (p.k > 2) clip(p, k, hi[k], -1);
      }
      if (p.k > 2) piece.push_back(p);
    }
    if (under) {
      under->assign(COVER * COVER, 0);
      for (int j = 0; j < COVER; j++)
        for (int i = 0; i < COVER; i++) {
          const float x = e.size.x * ((i + .5f) / COVER - .5f), y = e.size.y * ((j + .5f) / COVER - .5f);
          for (const Poly3 &p : piece) {
            bool in = true;
            for (int k = 0; k < p.k && in; k++) {
              const vec3 a = p.v[k], b = p.v[(k + 1) % p.k];
              in = (b.x - a.x) * (y - a.y) - (b.y - a.y) * (x - a.x) >= -1e-5f;
            }
            if (in) {
              (*under)[(size_t)(j * COVER + i)] = 1;
              break;
            }
          }
        }
    }
    int n = 0;
    const vec3 ink = d.ink < 0 ? vec3{1, 1, 1} : rgb((unsigned)e.ink);
    for (const Patch &q : part)
      for (const Poly3 &whole : piece) {
        Poly3 p = whole;
        if (d.how == DH_TEXT) {
          clip(p, 0, q.x0, 1);
          if (p.k > 2) clip(p, 0, q.x1, -1);
          if (p.k > 2) clip(p, 1, q.y0, 1);
          if (p.k > 2) clip(p, 1, q.y1, -1);
          if (p.k < 3) continue;
        }
        if ((n += p.k - 2) > MOST) return;
        const uint32_t at = (uint32_t)to.v.size();
        for (int k = 0; k < p.k; k++) {
          const vec3 o = p.v[k];
          Vtx v;
          v.p = f.p + f.r * o.x + f.u * o.y + f.n * o.z + p.n * DECAL_OUT;
          v.n = p.n;
          v.uv = {lerp(q.uv.x, q.uv.z, sat((o.x - q.x0) / (q.x1 - q.x0))), lerp(q.uv.y, q.uv.w, sat((o.y - q.y0) / (q.y1 - q.y0)))};
          v.c[0] = MB::b8(ink.x), v.c[1] = MB::b8(ink.y), v.c[2] = MB::b8(ink.z), v.c[3] = (uint8_t)e.id;  // see Renderer::gone
          v.m[0] = M_DECAL, v.m[1] = MB::b8(e.fade * .01f), v.m[2] = MB::b8(e.wear * .01f), v.m[3] = (uint8_t)q.flags;
          to.v.push_back(v);
        }
        for (int k = 2; k < p.k; k++) to.i.push_back(at), to.i.push_back(at + (uint32_t)k - 1), to.i.push_back(at + (uint32_t)k);
      }
  }
  // All decals of a tile, on what the tile has built. far: on its distant look, only those that can be seen from there.
  void stick(const std::vector<Edit> &made, bool far);
