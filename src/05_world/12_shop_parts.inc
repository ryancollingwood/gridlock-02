  // ---- parts that every shape of shop front draws from: colours, sign, awning, shutter, what hangs out over the pavement ----
  // shopLook decides them all at once, from the lot, the name and the seed, so that near and far agree.
  enum SignKind {
    SG_BOARD,    // the painted fascia, or the same in other colours
    SG_LETTERS,  // single letters on the wall or the woodwork
    SG_LIGHTBOX  // a lit box that stands out
  };
  enum AwningKind { AW_NONE, AW_SLOPE, AW_DOME, AW_CANOPY, AW_FOLDED };
  enum ShutterKind {
    SH_OPEN,
    SH_ROLL,     // grey, with tags
    SH_PAINTED,  // with the name on it
    SH_GRILLE,   // a folding grille; the window shows behind it
    SH_HALF      // just being opened
  };
  enum FriezeKind { FZ_PLAIN, FZ_PANELS, FZ_VENTS, FZ_BANDS };  // the wall between the sign and the floor above
  struct ShopLook {
    Fascia s;  // in the colours of this branch
    bool own;  // the colours that the name was painted in
    int version, sign, awning, shutter, frieze;
    bool stripe, hang;
    float lift;  // how much higher than usual the sign sits, with a row of small panes under it
  };
  struct Shopfront {
    float x0, w, G;
    int k;       // which sign
    float u, a;  // what the window shows: u is its place in M_SHOPWIN at x = a
    unsigned trim;
    int seed;
    unsigned wall;
    ShopLook look;
    float mid() const { return x0 + w * .5f; }
  };
  static float lightness(vec3 c) { return dot(c * c, vec3{.21f, .72f, .07f}); }  // as the eye sees it, near enough
  static bool readable(unsigned a, unsigned b) {
    const float p = lightness(rgb(a)) + .05f, q = lightness(rgb(b)) + .05f;
    return std::max(p, q) > std::min(p, q) * 2.6f;
  }
  // Every name comes in three versions: as it was painted, the other way round, and in colours that go with the trade.
  static Fascia shopColours(int k, int version) {
    Fascia s = fascias()[k];
    if (version == 1) std::swap(s.bg, s.fg);
    if (version == 2) {
      struct Set {
        const char *trades;
        unsigned bg, fg, trim;
      };
      static const Set set[] = {{"dgprm", 0x1a5a34, 0xf6ead0, 0xc8a050}, {"dgps", 0xb8241c, 0xfff2d8, 0xf5c518},  {"dgrpy", 0xe8dcc0, 0x7a1a18, 0x1a5a34},
                                {"rby", 0x2a1a14, 0xe8c878, 0x9a3a20},   {"rbyq", 0x18324a, 0xf0e0b8, 0xc8a050},  {"rynl", 0x9ac0b0, 0x1c2c2a, 0xf4f0e4},
                                {"cqhj", 0x141416, 0xe6e2da, 0x8a8a8a},  {"cqhnt", 0xe8e4da, 0x1a1a1e, 0xa03048}, {"cfhn", 0x6a2048, 0xf4dce8, 0xe0a8c0},
                                {"veotx", 0x1c3c8a, 0xf8f8f8, 0xf0b020}, {"vesmt", 0xf0b81c, 0x1a1a22, 0xc82820}, {"exol", 0xf0f0ec, 0x1a4a9a, 0xd02a28},
                                {"fmjl", 0x3a4a3a, 0xe8dcb8, 0xa88a4a},  {"fmjo", 0x7a4a24, 0xf6e6c4, 0x2a1a10},  {"bjq", 0x3c1016, 0xe0b868, 0xe0b868},
                                {"sxln", 0x2a8a9a, 0xffffff, 0x14404a}};
      const int n = (int)(sizeof set / sizeof *set);
      const vec3 was = rgb(s.bg);
      for (int i = 0, at = k * 5 + 3; i < n; i++, at++) {
        const Set &q = set[at % n];
        if (!strchr(q.trades, s.trade) || len(rgb(q.bg) - was) < .12f) continue;
        s.bg = q.bg;
        s.fg = q.fg;
        s.trim = q.trim;
        break;
      }
    }
    return s;
  }
  static ShopLook shopLook(const Lot &l, int k, int shape, float w, int seed) {
    Rng r(seed * 11 + 5);
    ShopLook o;
    const float v = r.f(), sg = r.f(), aw = r.f(), sh = r.f();
    const bool closed = shape == SP_EMPTY, old = l.use == US_TENEMENT || l.use == US_BROWNSTONE;
    o.version = closed || v < .42f ? 0 : v < .68f ? 1 : 2;
    o.s = shopColours(k, o.version);
    const Fascia &was = fascias()[k];
    o.own = o.s.bg == was.bg && o.s.fg == was.fg;
    const char t = o.s.trade;
    auto is = [&](const char *q) { return strchr(q, t) != nullptr; };
    const bool wood = shape == SP_TIMBER || shape == SP_PUB, iron = shape == SP_TALL;
    if (closed)
      o.sign = SG_BOARD;
    else if (wood || iron)
      o.sign = sg < .5f ? SG_LETTERS : SG_BOARD;
    else {
      const float letters = shape == SP_GLASS ? .45f : is("qcjhnb") ? .4f : .18f, light = is("qjf") ? .06f : is("pdvexsl") ? .36f : old ? .16f : .24f;
      o.sign = sg < letters ? SG_LETTERS : sg < letters + light ? SG_LIGHTBOX : SG_BOARD;
    }
    o.awning = AW_NONE;
    if (shape == SP_OPEN)
      o.awning = aw < .7f ? AW_SLOPE : aw < .85f ? AW_DOME : AW_CANOPY;
    else if (shape == SP_USUAL || shape == SP_TIMBER || shape == SP_GLASS) {
      const float p = shape == SP_GLASS ? .2f : (is("dgrylnc") ? .62f : is("pqhxsj") ? .32f : .1f) * (wood ? .6f : 1);
      if (aw < p) {
        const float q = aw / p;
        o.awning = shape == SP_GLASS ? AW_CANOPY : q < .46f ? AW_SLOPE : q < .68f ? AW_DOME : q < .84f ? AW_CANOPY : AW_FOLDED;
      }
    }
    o.stripe = r.chance(.4f);
    o.shutter = SH_OPEN;
    if (shape == SP_USUAL) {
      const float p = is("fjlmo") ? .34f : is("b") ? .16f : .07f;
      if (sh < p) o.shutter = sh < p * .34f ? SH_ROLL : sh < p * .62f ? SH_PAINTED : sh < p * .82f ? SH_GRILLE : SH_HALF;
    }
    if (o.shutter == SH_ROLL || o.shutter == SH_PAINTED) o.awning = o.awning == AW_NONE ? AW_NONE : AW_FOLDED;
    const float hang = r.f();
    o.hang = (o.awning == AW_NONE || o.awning == AW_FOLDED) &&
             shape != SP_OPEN && shape != SP_HATCH && !closed && hang < (shape == SP_PUB ? .6f : wood ? .45f : .2f);
    o.frieze = r.i(4);
    const float room = l.G - 4.2f;  // the verandahs of Melbourne leave none
    o.lift = !melbourne() && (shape == SP_USUAL || shape == SP_GLASS) && room > .35f && r.chance(.8f) ? std::min(room, 1.1f) : 0;
    return o;
  }

  // The name between y0 and y1. z: the face of a board; wood: what single letters are fixed to, if not the wall itself.
  void shopSign(MB &m, const Shopfront &f, float y0, float y1, float z, const Finish *wood = nullptr, float shade = .82f) {
    const Fascia &s = f.look.s;
    const bool letters = f.look.sign == SG_LETTERS, lit = f.look.sign == SG_LIGHTBOX;
    const float h = y1 - y0 - .06f, sw = std::min(f.w - (lit ? .7f : .5f), h * 8), c = f.mid(), y = y0 + (y1 - y0 - sw / 8) * .5f;
    if (farView) z = .1f;
    auto print = [&](const vec4 &uv, vec3 tint, float at, float glow, float dx = 0, float dy = 0) {
      m.st = S(tint, M_SIGN, .5f, glow, &uv == &tFascia[f.k] ? 1 : 0);
      const float p = c - sw * .5f + dx, q = p + sw, b = y + dy, t = b + sw / 8;
      m.quadUV({p, b, at}, {q, b, at}, {q, t, at}, {p, t, at}, uv);
    };
    if (letters) {
      const vec3 back = wood ? wood->col : rgb(f.trim);
      const float b = lightness(back) + .05f;
      unsigned ink = b > .2f ? 0x1a1a1e : 0xf4ead0;
      for (unsigned q : {s.bg, s.fg}) {
        const float e = lightness(rgb(q)) + .05f;
        if (std::max(b, e) > std::min(b, e) * 2.6f) ink = q;
      }
      if (!wood) z = farView ? .02f : .05f;
      if (!wood) {
        m.st = S(f.trim, M_STONE, .8f, 0, .5f);
        if (farView)
          flatWall(m, f.x0 + .1f, f.x0 + f.w - .1f, y0, y1, z);
        else
          m.bbox({f.x0, y0, -.3f}, {f.x0 + f.w, y1, z}, 16);
      }
      if (!farView) print(tLetters[f.k], back * .3f, z + .008f, 0, .035f, -.03f);  // their shadow
      print(tLetters[f.k], rgb(ink), farView ? .1f : z + .06f, .04f);
      return;
    }
    const float in = lit ? .14f : .05f, x = f.x0 + in, e = f.x0 + f.w - in, at = lit && !farView ? z + .16f : z;
    const vec3 col = rgb(s.bg);
    if (!farView) {
      m.st = lit ? S(0x2a2c2e, M_METAL, .4f, 0, .5f) : S(col * .82f, M_PLAIN, .55f);
      m.bbox({x, y0, lit ? 0 : -.3f}, {e, y1, at}, 16);
      if (lit) {
        m.st = S(col * .9f, M_PLAIN, .4f, .05f);
        flatWall(m, x + .03f, e - .03f, y0 + .03f, y1 - .03f, at + .004f);
      }
    } else if (!f.look.own || lit) {
      m.st = S(col * .82f, M_PLAIN, .55f, lit ? .05f : 0);
      flatWall(m, x, e, y0, y1, .04f);  // well behind the name, or the two would flicker
    }
    if (f.look.own)
      print(tFascia[f.k], {shade, shade, shade}, at + .008f, lit ? .08f : .05f);
    else {
      print(tLetters[f.k], rgb(s.fg) * .95f, at + .008f, lit ? .11f : .05f);
      if (!farView && !lit && s.look && s.look != 4) {
        m.st = S(rgb(s.trim) * .85f, M_PLAIN, .5f);
        for (float q : {y0 + .02f, y1 - .06f}) m.bbox({x + .02f, q, at}, {e - .02f, q + .04f, at + .012f}, 16);
      }
    }
  }

  // Between the sign and the floor above.
  void shopFrieze(MB &m, const Shopfront &f, float y) {
    const float x0 = f.x0, x1 = f.x0 + f.w, h = f.G - y;
    const Finish stone = S(f.trim, M_STONE, .8f, 0, .5f);
    m.st = stone;
    flatWall(m, x0, x1, y, f.G);
    if (h < .5f || f.look.frieze == FZ_PLAIN) return;
    const int n = std::max(2, (int)roundf(f.w / 1.7f));
    const float e = f.w / n, a = y + h * .18f, b = f.G - h * .2f;
    if (f.look.frieze == FZ_BANDS) {
      for (float q : {.22f, .5f, .78f}) m.bbox({x0, y + h * q - .03f, 0}, {x1, y + h * q + .03f, .05f}, 16 | 3);
      return;
    }
    for (int i = 0; i < n; i++) {
      const float p = x0 + e * i + .14f, q = x0 + e * (i + 1) - .14f;
      if (f.look.frieze == FZ_PANELS) {
        m.st = stone;
        m.bbox({p, a, 0}, {q, b, .05f}, 16);
        m.st = S(rgb(f.trim) * .8f, M_STONE, .8f, 0, .5f);
        flatWall(m, p + .08f, q - .08f, a + .07f, b - .07f, .054f);
      } else if (i & 1 || n == 2) {
        m.st = S(0x24282a, M_METAL, .6f);
        flatWall(m, p, q, a, b, .012f);
        m.st = S(0x5a6064, M_METAL, .5f, 0, .3f);
        for (float t = a + .04f; t < b - .04f; t += .11f) m.quad({p, t, .05f}, {q, t, .05f}, {q, t + .07f, .015f}, {p, t + .07f, .015f});
      }
    }
  }

  // y: where it is fixed, d: how far out it reaches. Its edge is always more than 2.2 m up.
  void shopAwning(MB &m, const Shopfront &f, float a, float b, float y) {
    const ShopLook &o = f.look;
    if (o.awning == AW_NONE) return;
    const Fascia &s = o.s;
    Rng r(f.seed + 5);
    const float d = r.r(.95f, 1.35f) + (o.awning == AW_CANOPY ? -.1f : 0), low = y - .56f;
    const vec3 cloth = rgb(s.trade == 'r' || s.look == 5 ? s.trim : s.bg) * .9f, pale = rgb(0xd8d2c4);
    const Finish met = S(0xa8acae, M_METAL, .35f, 0, .8f);
    if (farView) {
      if (o.awning == AW_FOLDED) return;
      m.st = S(o.awning == AW_CANOPY ? rgb(0x3a3e40) : cloth, o.awning == AW_CANOPY ? M_METAL : M_CLOTH, .9f);
      if (o.awning == AW_CANOPY)
        flatWall(m, a, b, y - .16f, y, d);
      else
        m.quad({a, low, d}, {b, low, d}, {b, y, .1f}, {a, y, .1f});
      return;
    }
    if (o.awning == AW_CANOPY) {  // a flat roof of sheet metal with lamps under it
      m.st = S(s.look & 1 ? 0x2c3032 : 0x8a8e90, M_METAL, .4f, 0, .6f);
      m.bbox({a, y - .14f, .02f}, {b, y, d}, 16);
      m.st = S(rgb(s.trim) * .85f, M_PAINT, .5f);
      m.bbox({a, y - .05f, d}, {b, y - .02f, d + .015f}, 16);
      m.st = met;
      for (float q : {a + .2f, b - .2f}) m.cyl({q, y, d - .15f}, {q, y + .62f, .03f}, .014f, .014f, 4, false);
      m.st = S(0xffe2b4, M_GLOW, .5f, .25f);
      const int n = std::max(2, (int)((b - a) / 1.5f));
      for (int i = 0; i < n; i++) m.box({lerp(a, b, (i + .5f) / n), y - .145f, d * .55f}, {.07f, .012f, .07f}, 8);
      return;
    }
    if (o.awning == AW_FOLDED) {
      m.st = S(cloth, M_CLOTH, .9f);
      m.cyl({a, y - .12f, .17f}, {b, y - .12f, .17f}, .085f, .085f, 7);
      m.quad({a, y - .34f, .24f}, {b, y - .34f, .24f}, {b, y - .16f, .25f}, {a, y - .16f, .25f});
      m.st = met;
      m.bbox({a - .02f, y - .05f, 0}, {b + .02f, y, .28f}, 16);
      return;
    }
    const int n = o.stripe ? std::max(5, (int)(f.w / .55f)) : std::max(3, (int)(f.w / 1.6f)), k = o.awning == AW_DOME ? 5 : 1;
    auto at = [&](int j) {  // from the edge up to the wall
      const float t = (float)j / k;
      return k == 1 ? vec2{lerp(d, .1f, t), lerp(low, y, t)} : vec2{lerp(.1f, d, cosf(t * PI * .5f)), lerp(low, y, sinf(t * PI * .5f))};
    };
    for (int i = 0; i < n; i++) {
      const float p = lerp(a, b, (float)i / n), q = lerp(a, b, (i + 1.f) / n);
      m.st = S(o.stripe && !(i & 1) ? pale : cloth, M_CLOTH, .9f);
      for (int j = 0; j < k; j++) {
        const vec2 c = at(j), e = at(j + 1);
        m.quad({p, c.y, c.x}, {q, c.y, c.x}, {q, e.y, e.x}, {p, e.y, e.x});
      }
      m.quad({p, low - .16f, d}, {q, low - .16f, d}, {q, low, d}, {p, low, d});
    }
    if (k > 1) {  // its cheeks
      m.st = S(cloth * .9f, M_CLOTH, .9f);
      for (int j = 0; j < k; j++) {
        const vec2 c = at(j), e = at(j + 1);
        m.quad({a, low, .1f}, {a, c.y, c.x}, {a, e.y, e.x}, {a, low, .1f});
        m.quad({b, low, .1f}, {b, e.y, e.x}, {b, c.y, c.x}, {b, low, .1f});
      }
    }
    m.st = met;
    for (float q : {a + .08f, b - .08f}) m.cyl({q, low - .02f, d - .02f}, {q, y - .25f, .02f}, .013f, .013f, 4, false);
  }

  // In front of the window a..b, up to y. Returns true if nothing can be seen behind it.
  bool shopShutter(MB &m, const Shopfront &f, float a, float b, float y) {
    const int kind = f.look.shutter;
    if (kind == SH_OPEN) return false;
    const Fascia &s = f.look.s;
    if (farView) {
      if (kind == SH_GRILLE || kind == SH_HALF) return false;
      m.st = S(kind == SH_ROLL ? rgb(0x7a7e80) : rgb(s.bg) * .75f, M_METAL, .6f);
      flatWall(m, a, b, 0, y, .02f);
      return true;
    }
    Rng r(f.seed + 9);
    if (kind == SH_ROLL) {
      rollGate(m, a, 0, b - a, y - .3f, tGate, r.chance(.7f) ? r.i(8) : -1);
      return true;
    }
    if (kind == SH_PAINTED) {
      rollGate(m, a, 0, b - a, y - .3f, tGate);
      decal(m, {a, 0, .052f}, {b - a, 0, 0}, {0, y - .3f, 0}, tGate, 0, rgb(s.bg) * 1.6f + vec3{.05f, .05f, .05f});
      const float w = std::min(b - a - .3f, 6.f), p = (a + b - w) * .5f, q = p + w, y0 = 1.25f, y1 = y0 + w / 8;
      m.st = S(rgb(s.fg), M_SIGN, .7f);
      m.quadUV({p, y0, .058f}, {q, y0, .058f}, {q, y1, .058f}, {p, y1, .058f}, tLetters[f.k]);
      return true;
    }
    if (kind == SH_HALF) {
      const float from = 1.55f, top = y - .3f;
      vec4 uv = tGate;
      uv.y = lerp(uv.y, uv.w, from / top);
      rollGate(m, a, from, b - a, top - from, uv);
      return false;
    }
    m.st = S(0x3a3e40, M_METAL, .5f, 0, .3f);
    const int n = std::max(4, (int)((b - a) / .3f));
    const float e = (b - a) / n, top = y - .05f;
    for (int i = 0; i <= n; i++) flatWall(m, a + e * i - .011f, a + e * i + .011f, .03f, top, .04f);
    for (int i = 0; i < n; i++)
      for (int j = 0; j < 4; j++) {
        const float p = a + e * i, h = (top - .03f) / 4, q = .03f + h * j, up = (i + j) & 1 ? h : 0, dn = h - up;
        m.quad({p, q + up - .012f, .036f}, {p + e, q + dn - .012f, .036f}, {p + e, q + dn + .012f, .036f}, {p, q + up + .012f, .036f});
      }
    for (float q : {.03f, top}) m.bbox({a, q - .025f, 0}, {b, q + .025f, .06f}, 16);
    return false;
  }

  // A small board across the pavement, with a word for the trade on both sides.
  void shopHang(MB &m, const Shopfront &f, float x, float y) {
    if (!f.look.hang || farView) return;
    const Fascia &s = f.look.s;
    const float R = .34f, z = .62f;
    const bool round = f.seed % 3 != 0;
    unsigned ink = s.fg;
    if (!readable(s.bg, ink)) ink = lightness(rgb(s.bg)) > .2f ? 0x1a1a1e : 0xf4ead0;
    m.st = S(0x1c1f20, M_METAL, .5f);
    m.bbox({x - .018f, y + R + .05f, 0}, {x + .018f, y + R + .085f, z + R}, 16);
    for (float q : {z - .2f, z + .2f}) m.bbox({x - .008f, y + (round ? R * .75f : R), q - .008f}, {x + .008f, y + R + .05f, q + .008f}, 12);
    m.st = S(rgb(s.bg) * .82f, M_PAINT, .5f);
    if (round)
      m.cyl({x - .025f, y, z}, {x + .025f, y, z}, R, R, 16);
    else
      m.bbox({x - .025f, y - R, z - R}, {x + .025f, y + R, z + R});
    const vec4 &uv = tHang[(int)(strchr(TRADES, s.trade) - TRADES)];
    decal(m, {x - .03f, y - R, z - R}, {0, 0, 2 * R}, {0, 2 * R, 0}, uv, .05f, rgb(ink));
    decal(m, {x + .03f, y - R, z + R}, {0, 0, -2 * R}, {0, 2 * R, 0}, uv, .05f, rgb(ink));
  }
