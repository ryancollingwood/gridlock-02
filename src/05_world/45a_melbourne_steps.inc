  // ---- Steps that stand for a slanting line ----
  // An outline made of whole cells, in one flat slice of the model or on the ground. On steps its corners take turns, out, in, out, in, and the line that is
  // meant runs through the middle of every tread and riser. at(a, b): whether that cell is inside; the corner a, b is the one with the lowest numbers of it.
  template <class In> struct MelSteps {
    static constexpr float LONG = 6, SHORT = 1.6f;  // of two sides that meet on steps neither is longer than the first (it is for walls),
                                                    // and one is no longer than the second, in cells
    struct Turn {
      vec2 p;
      int kind = 0;  // cells filled of the four around it: 1 an outer corner, 3 an inner one, 0 none
      float len = 0;  // of the side that leads to it
    };
    const In &at;
    float s, sa, sb;  // the size of a cell; how far corners lie apart along a and b
    float most = LONG;
    int kind(int a, int b) const { return at(a - 1, b - 1) + at(a, b - 1) + at(a - 1, b) + at(a, b); }
    // Whether the outline leaves a corner in direction d (0 +a, 1 +b, 2 -a, 3 -b) with the filled side on the left, or on the right.
    bool edge(int a, int b, int d, bool left) const {
      const bool L = d == 0 ? at(a, b) : d == 1 ? at(a - 1, b) : d == 2 ? at(a - 1, b - 1) : at(a, b - 1),
                 R = d == 0 ? at(a, b - 1) : d == 1 ? at(a, b) : d == 2 ? at(a - 1, b) : at(a - 1, b - 1);
      return left ? L && !R : R && !L;
    }
    // The next three corners of the outline that way.
    void walk(int a, int b, int d, bool left, Turn *t) const {
      for (int n = 0; n < 3; n++) {
        float len = 0;
        for (;;) {
          a += d == 0 ? 1 : d == 2 ? -1 : 0;
          b += d == 1 ? 1 : d == 3 ? -1 : 0;
          len += d & 1 ? sb : sa;
          if (len > most * s) return;
          const int k = kind(a, b);
          if (k & 1) {
            t[n] = {{a * sa, b * sb}, k, len};
            d = edge(a, b, (d + 1) & 3, left) ? (d + 1) & 3 : (d + 3) & 3;
            break;
          }
          if (!edge(a, b, d, left) || !edge(a, b, d ^ 2, !left)) return;  // two outlines touch here
        }
      }
    }
    // How far the corner a, b has to move to lie on the slope. False when it is not on steps.
    bool move(int a, int b, vec2 &o) const {
      const int k = kind(a, b);
      if (k == 0 || k == 4) return false;
      int fwd = -1, back = -1;
      for (int d = 0; d < 4; d++) {
        if (edge(a, b, d, true)) {
          if (fwd >= 0) return false;
          fwd = d;
        }
        if (edge(a, b, d, false)) back = d;
      }
      if (fwd < 0 || back < 0) return false;
      Turn F[4], B[4];  // [1] and on: the corners each way
      walk(a, b, fwd, true, F + 1);
      walk(a, b, back, false, B + 1);
      const vec2 p{a * sa, b * sb};
      auto step = [&](const Turn &x, const Turn &y, const Turn &z) {  // y is a corner of the steps, not their end
        return x.kind && y.kind && z.kind && x.kind != y.kind && y.kind != z.kind && std::min(len(y.p - x.p), len(z.p - y.p)) <= SHORT * s;
      };
      struct Node {
        vec2 p;
        float d;
      };
      // The point of the slope next to corner y: the middle of the side y z, or z itself where the steps end there. d: the way to it from y.
      auto node = [&](const Turn &y, const Turn &z, const Turn &after) {
        const float L = len(z.p - y.p);
        return step(y, z, after) ? Node{(y.p + z.p) * .5f, L * .5f} : Node{z.p, L};
      };
      Node n, q;
      if (k & 1) {
        const Turn me{p, k, 0};
        if (!step(B[1], me, F[1])) return false;
        n = node(me, F[1], F[2]);
        q = node(me, B[1], B[2]);
      } else {
        if (!F[1].kind || !B[1].kind || F[1].kind == B[1].kind || (fwd ^ back) != 2) return false;
        const bool x = step(B[1], F[1], F[2]), y = step(F[1], B[1], B[2]);
        if (!x && !y) return false;
        const float f = F[1].len, b = B[1].len;
        n = {F[1].p, f};
        q = {B[1].p, b};
        if (x && (!y || f <= b)) n = node(F[1], F[2], F[3]), n.d += f;
        if (y && (!x || b < f)) q = node(B[1], B[2], B[3]), q.d += b;
        if (x && y) {
          const Node mid{(F[1].p + B[1].p) * .5f, fabsf(f - b) * .5f};
          (f <= b ? q : n) = mid;
        }
      }
      o = q.p + (n.p - q.p) * (q.d / std::max(1e-3f, q.d + n.d)) - p;
      return true;
    }
  };
  // Where two covers or materials meet in such steps the border is drawn as that line: see melGround and melWalls. Only the picture knows it. Feet and wheels
  // feel the cover of the cell, which is half a metre off at most.
  static constexpr int MEL_STEP = 12;                 // cells: a side of such steps, longer than on walls, because streets run at flat angles
  static constexpr int MEL_BORDER = 3 * MEL_STEP + 1;  // so far away a change can still move a border: three sides, and the corner itself
  static constexpr float MEL_ROOF = 8;                // metres above the land; higher up tops of blocks are roofs
  // How far the corner a, b moves. of: what lies on a cell; 0: nothing, and less than that: never moved, but the outline of others may follow it.
  template <class Of> static vec2 melBorder(const Of &of, int a, int b) {
    const int q[4] = {of(a - 1, b - 1), of(a, b - 1), of(a - 1, b), of(a, b)};
    int other = q[0];
    for (int c : q) {
      if (c <= 0) return {};
      if (c != q[0]) {
        if (other != q[0] && c != other) return {};  // three of them meet
        other = c;
      }
    }
    if (other == q[0]) return {};
    vec2 sum;
    int n = 0;
    for (int c : {q[0], other}) {  // both see the same border, but it may end elsewhere for one of them, at a third
      auto in = [&](int i, int j) { return of(i, j) == c; };
      vec2 o;
      if (MelSteps<decltype(in)>{in, 1, 1, 1, (float)MEL_STEP}.move(a, b, o)) sum = sum + o, n++;
    }
    return n ? sum * (1.f / n) : sum;
  }
  static bool melGlass(int m) { return m >= MM_DARK && m <= MM_GREEN; }
  // What one sees of the top of the blocks that end at height y (in half metres), as material + 1. High up it is a roof, and those stay as they are.
  static int melTop(int i, int j, int y) {
    const CellMap &l = cellMap();
    if (!l.on(i, j)) return 0;
    const int c = j * l.GX + i;
    const float h = l.Y0 + y * .5f;
    if (h > l.y[c] + MEL_ROOF || h < l.y[c] - .02f) return 0;
    for (uint32_t k = l.stand.first[c]; k < l.stand.first[c + 1]; k++) {
      const auto &r = l.stand.run[k];
      if (r.b != y) continue;
      if (k + 1 < l.stand.first[c + 1] && l.stand.run[k + 1].a == y) return 0;
      return r.m <= MM_SHOP || melGlass(r.m) || r.m == MM_LAMP ? -1 - r.m : r.m + 1;
    }
    return 0;
  }
