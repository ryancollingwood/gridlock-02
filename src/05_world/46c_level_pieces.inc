  // ---- what a level can add ----
  // One edge after another round the top of a box, those that are long enough for a board.
  void topEdges(const Edit &e, int surf, const char *name) {
    const vec3 f = yawDir(e.yaw), r{-f.z, 0, f.x}, c = e.p + vec3{0, e.size.y, 0}, a = f * (e.size.x * .5f), b = r * (e.size.z * .5f);
    if (e.size.x >= 1)
      for (float s : {-1.f, 1.f}) rail({c + b * s - a, c + b * s + a}, surf, name);
    if (e.size.z >= 1)
      for (float s : {-1.f, 1.f}) rail({c + a * s - b, c + a * s + b}, surf, name);
  }
  void piece(const Edit &e) {
    if (e.kind == ED_PROP) return prop(e.what, e.p, e.yaw);
    if (e.kind != ED_PIECE) return;
    const vec3 h = e.size * .5f, mid{0, h.y, 0};
    const float y = e.p.y;
    MB m = mb();
    m.X = mAt(e.p, e.yaw);
    auto box = [&](int surf, bool thin) { solid(SOL_BOX, e.p, h, e.yaw, y, y + e.size.y, y + e.size.y, surf, thin); };
    switch (e.what) {
      case PC_KICKER:
        return kicker(e.p.x, e.p.z, e.yaw, h.x, h.z, e.size.y, y);
      case PC_QUARTER:
        return quarter(e.p.x, e.p.z, e.yaw, h.x, h.z, e.size.y, Edit::QUARTER_DECK, "Coping", y);
      case PC_BARRIER:
        return jersey(e.p.x, e.p.z, e.yaw, e.size.x, 0xb5b0a6, -1, y);
      case PC_BLOCK: {
        const float cap = std::min(.06f, h.y);
        m.st = S(0x9a938a, M_STONE, .8f, 0, .1f);
        m.box({0, h.y - cap * .5f, 0}, {h.x, h.y - cap * .5f, h.z});
        m.st = S(0xb8bcc0, M_METAL, .35f, 0, .9f);
        m.box({0, e.size.y - cap * .5f, 0}, {h.x + .02f, cap * .5f, h.z + .02f});
        box(SF_CONCRETE, e.size.y < 1.2f);
        return topEdges(e, SF_METAL, "Ledge");
      }
      case PC_WALL:
        m.st = S(0x9c5b45, M_BRICK, .85f);
        m.box(mid, h);
        box(SF_BRICK, false);
        return topEdges(e, SF_BRICK, "Wall");
      case PC_DECK:
        m.st = S(0xa27e50, M_WOOD, .7f);
        m.box(mid, h);
        box(SF_WOOD, true);
        return topEdges(e, SF_WOOD, "Deck");
      case PC_RAIL: {
        const float R = e.size.z * .5f, top = e.size.y - R;
        m.st = S(0xc8ccd0, M_METAL, .28f, 0, .95f);
        m.cyl({-h.x, top, 0}, {h.x, top, 0}, R, R, 10);
        for (float s : {-1.f, 1.f}) m.ball({h.x * s, top, 0}, {R, R, R}, 10, 6);
        const int n = std::max(1, (int)(e.size.x / 1.8f));
        for (int i = 0; i <= n; i++) {
          const float x = lerp(-h.x + .15f, h.x - .15f, (float)i / n);
          m.cyl({x, 0, 0}, {x, top, 0}, R * .85f, R * .85f, 8, false);
          m.cyl({x, 0, 0}, {x, .015f, 0}, R * 2.4f, R * 2.4f, 10);
        }
        const vec3 f = yawDir(e.yaw) * h.x, c = e.p + vec3{0, e.size.y, 0};
        rail({c - f, c + f}, SF_METAL, "Handrail");
        return;
      }
    }
  }
