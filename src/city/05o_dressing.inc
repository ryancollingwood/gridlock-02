// ---- what is on the sides of a shape ------------------------------------------------
// Each entry belongs to one side and is a line of its own in a level, after that of its shape. All of it is whole numbers, so that it reads back as it was.
// The sides have the numbers of the corners where they begin; what is round has only side 0.
enum { SIDE_ALL = -1, SIDE_TOP = 16, SIDE_UNDER = 17 };  // the whole shape; the faces that lie flat

// How the pattern of the material lies there: brick, stone, boards, panes. The entry for the whole shape holds for every side without one.
struct TexFit {
  static const int LEAST = 100, MOST = 10000, WAY = 40000;
  int side = SIDE_ALL, size = 1000, x = 0, y = 0, turn = 0;  // size: thousandths. x, y: millimetres that it goes to the right and up. turn: degrees, against the clock
  bool operator==(const TexFit &o) const { return side == o.side && alike(o); }
  bool alike(const TexFit &o) const { return size == o.size && x == o.x && y == o.y && turn == o.turn; }
  bool sane() const { return size >= LEAST && size <= MOST && abs(x) <= WAY && abs(y) <= WAY && turn >= 0 && turn < 360; }
  // From where a point is on the side, in metres, to the place in the pattern that is seen there.
  vec2 at(vec2 p) const {
    const float a = turn * PI / 180, c = cosf(a), s = sinf(a), u = p.x - x * .001f, v = p.y - y * .001f, k = 1000.f / size;
    return {(u * c + v * s) * k, (v * c - u * s) * k};
  }
};
