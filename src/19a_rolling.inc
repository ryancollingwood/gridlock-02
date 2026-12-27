// ============================================================================
//  19a. ROLLING AND HITTING
//      For pages that are used with a mouse or a finger: what lies where, and a
//      part of the picture in which something longer is rolled up and down.
// ============================================================================

struct Roll {
  float at = 0, most = 0, tall = 0, x0 = 0, x1 = 0, y0 = 0, y1 = 0;  // how far it is rolled, how far it can be, how high all of it is, and where it shows
  void fit(float tall_) {  // so much there is to show
    tall = tall_;
    most = std::max(0.f, tall - (y1 - y0));
    at = clampf(at, 0, most);
  }
  void show(float a, float b) { at = std::max(std::min(at, a), b - (y1 - y0)); }  // this part of it has to be seen
  bool has(vec2 p) const { return p.x >= x0 && p.x < x1 && p.y >= y0 && p.y < y1; }
  // A small mark at the edge that there is more above or below.
  void more() const {
    if (most < 1) return;
    const float h = y1 - y0, k = h / (h + most);
    ink.box(x1 - 5, y0, 3, h, 1.5f, Ink::C(Ink::PAPER, .15f));
    ink.box(x1 - 5, y0 + h * (1 - k) * at / most, 3, h * k, 1.5f, Ink::C(Ink::CAB, .9f));
  }
};
// What the mouse can hit, as drawn last.
struct Spots {
  struct Spot {
    float x, y, w, h;
    int id;
  };
  std::vector<Spot> all;
  const Roll *cut = nullptr;  // nothing shows outside of this one now
  void add(float x, float y, float w, float h, int id) {
    float a = y, b = y + h;
    if (cut) a = std::max(a, cut->y0), b = std::min(b, cut->y1);
    if (b > a) all.push_back({x, a, w, b - a, id});
  }
  int at(vec2 p) const {
    for (const Spot &s : all)
      if (p.x >= s.x && p.x < s.x + s.w && p.y >= s.y && p.y < s.y + s.h) return s.id;
    return -1;
  }
  // While it lives, only what lies in r is drawn and can be hit.
  struct Clip {
    Spots &s;
    Clip(Spots &q, const Roll &r) : s(q) {
      ink.flush();
      s.cut = &r;
      const float u = 1 / ink.px;
      glEnable(GL_SCISSOR_TEST);
      glScissor((int)(r.x0 * u), (int)(ink.ph - r.y1 * u), std::max(1, (int)((r.x1 - r.x0) * u)), std::max(1, (int)((r.y1 - r.y0) * u)));
    }
    ~Clip() {
      ink.flush();
      glDisable(GL_SCISSOR_TEST);
      s.cut = nullptr;
    }
  };
};
