// ---- lettering and drawing without a system, under the names of Core Graphics and Core Text ----
// For Android, which offers C++ no lettering, and on a Mac with -DGRIDLOCK_PLAIN_TYPE to look at the result. The game paints its signs, its icons and its type
// with some fifty functions of macOS. Here they are for just what the game asks of them: stb_truetype knows the shapes of the letters, and the painter below
// fills them. The fonts are the free ones in fonts/. As on a Mac y points up, and 0 is the bottom of the picture, while the first bytes in memory are its top.
#ifdef GRIDLOCK_PLAIN_TYPE
#define STB_TRUETYPE_IMPLEMENTATION
#define STBTT_STATIC
#if defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wunused-function"
#endif
#include "../../third_party/stb_truetype.h"
#if defined(__clang__)
#pragma clang diagnostic pop
#endif

typedef double CGFloat;
typedef unsigned short CGGlyph, UniChar;
struct CGPoint {
  CGFloat x, y;
};
struct CGSize {
  CGFloat width, height;
};
struct CGRect {
  CGPoint origin;
  CGSize size;
};
struct CGAffineTransform {};
static const CGAffineTransform CGAffineTransformIdentity{};
static CGRect CGRectMake(double x, double y, double w, double h) { return {{x, y}, {w, h}}; }
static CGSize CGSizeMake(double w, double h) { return {w, h}; }

// ---- fonts ----
// What stands in for each font of the Mac. tall, wide: how much the letters are stretched, so that a sign fills the same space; measured with capitals and
// figures by tools/fonts.cpp.
struct PlainStandIn {
  const char *mac, *file;
  float tall, wide;
};
static const PlainStandIn PLAIN_FONTS[] = {
    {"Helvetica-Bold", "FiraSans-Bold.ttf", 1.04f, 1.07f},
    {"HelveticaNeue-CondensedBlack", "FiraSansCondensed-Black.ttf", 1.03f, 0.96f},
    {"HelveticaNeue-CondensedBold", "BarlowCondensed-Bold.ttf", 1.02f, 1.10f},
    {"DINCondensed-Bold", "BarlowCondensed-Bold.ttf", 1.02f, 0.85f},
    {"MarkerFelt-Wide", "PermanentMarker-Regular.ttf", 1.12f, 0.80f},
    {"Impact", "Anton-Regular.ttf", 0.92f, 1.15f},
    {"Futura-CondensedExtraBold", "BarlowCondensed-Black.ttf", 1.08f, 1.11f},
    {"Copperplate-Bold", "MarcellusSC-Regular.ttf", 0.75f, 1.49f},
    {"BrushScriptMT", "KaushanScript-Regular.ttf", 0.88f, 0.98f},
    {"Rockwell-Bold", "Arvo-Bold.ttf", 0.99f, 1.06f},
    {"Chalkduster", "CabinSketch-Bold.ttf", 1.18f, 1.05f},
    {"Menlo-Bold", "IBMPlexMono-Bold.ttf", 1.04f, 0.96f},
};
struct PlainFace {
  std::vector<unsigned char> file;
  stbtt_fontinfo f;
  bool ok = false;
  float kx = 0, ky = 0, cap = .7f;  // from the units of the font to ems; height of the capitals in ems
};
static std::vector<unsigned char> plainFile(const std::string &name) {
  std::vector<unsigned char> o;
#ifdef GRIDLOCK_LINUX  // beside the program or in a folder above it, wherever it was started from
  const std::string p = disk::program();
  for (size_t i = p.rfind('/'), k = 0; o.empty() && k < 3 && i != std::string::npos && i > 0; i = p.rfind('/', i - 1), k++)
    if (FILE *q = fopen((p.substr(0, i) + "/fonts/" + name).c_str(), "rb")) {
      char b[4096];
      for (size_t n; (n = fread(b, 1, sizeof b, q)) > 0;) o.insert(o.end(), b, b + n);
      fclose(q);
    }
#elif defined(GRIDLOCK_SDL)
  size_t n = 0;
  if (void *p = SDL_LoadFile(("fonts/" + name).c_str(), &n)) {  // on Android this looks into the app itself
    o.assign((unsigned char *)p, (unsigned char *)p + n);
    SDL_free(p);
  }
#else
  if (FILE *q = fopen(("fonts/" + name).c_str(), "rb")) {
    char b[4096];
    for (size_t n; (n = fread(b, 1, sizeof b, q)) > 0;) o.insert(o.end(), b, b + n);
    fclose(q);
  }
#endif
  return o;
}
static bool plainLoad(PlainFace &o, const PlainStandIn &s) {
  o.file = plainFile(s.file);
  if (o.file.empty() || !stbtt_InitFont(&o.f, o.file.data(), 0)) {
    fprintf(stderr, "font missing: fonts/%s\n", s.file);
    return false;
  }
  o.ky = stbtt_ScaleForMappingEmToPixels(&o.f, 1) * s.tall;
  o.kx = o.ky * s.wide;
  int a, b, c, top = 0;
  stbtt_GetCodepointBox(&o.f, 'H', &a, &b, &c, &top);
  if (top > 0) o.cap = (float)top * o.ky;
  return o.ok = true;
}
static const PlainFace *plainFace(const std::string &mac) {  // they are kept for good
  static std::mutex lock;
  static std::vector<std::pair<std::string, PlainFace *>> have;
  std::lock_guard<std::mutex> hold(lock);
  for (auto &h : have)
    if (h.first == mac) return h.second;
  PlainFace *n = new PlainFace;
  for (const PlainStandIn &s : PLAIN_FONTS)
    if (!n->ok && mac == s.mac) plainLoad(*n, s);
  if (!n->ok) plainLoad(*n, PLAIN_FONTS[0]);
  have.push_back({mac, n});
  return n;
}

struct PlainString {
  std::string s;
};
struct PlainFont {
  const PlainFace *face;
  double size;
};
struct PlainStyle {
  PlainFont font;
};
struct PlainStyled {
  PlainFont font;
  std::string s;
};
struct PlainLine {  // letters in a row, each with its place from the start
  std::vector<std::pair<int, float>> all;
  PlainFont font{nullptr, 0};
  double width = 0;
};
typedef const PlainString *CFStringRef;
typedef const PlainFont *CTFontRef;
typedef const PlainStyle *CFDictionaryRef;
typedef const PlainStyled *CFAttributedStringRef;
typedef const PlainLine *CTLineRef;
static void CFRelease(CFStringRef q) { delete q; }
static void CFRelease(CTFontRef q) { delete q; }
static void CFRelease(CFDictionaryRef q) { delete q; }
static void CFRelease(CFAttributedStringRef q) { delete q; }
static void CFRelease(CTLineRef q) { delete q; }

enum { kCFStringEncodingUTF8, kCTFontOrientationHorizontal };
static const void *const kCFBooleanTrue = "yes", *const kCTFontAttributeName = "font", *const kCTForegroundColorFromContextAttributeName = "colour";
static const int kCFTypeDictionaryKeyCallBacks = 0, kCFTypeDictionaryValueCallBacks = 0;
static CFStringRef CFStringCreateWithCString(const void *, const char *s, int) { return new PlainString{s}; }
static CFDictionaryRef CFDictionaryCreate(const void *, const void **key, const void **value, long n, const int *, const int *) {
  PlainFont f{nullptr, 12};
  for (long i = 0; i < n; i++)
    if (key[i] == kCTFontAttributeName) f = *(const PlainFont *)value[i];
  return new PlainStyle{f};
}
static CFAttributedStringRef CFAttributedStringCreate(const void *, CFStringRef s, CFDictionaryRef d) { return new PlainStyled{d->font, s->s}; }

static CTFontRef CTFontCreateWithName(CFStringRef name, double size, const void *) { return new PlainFont{plainFace(name->s), size}; }
static double CTFontGetCapHeight(CTFontRef f) { return f->size * f->face->cap; }
static bool CTFontGetGlyphsForCharacters(CTFontRef f, const UniChar *c, CGGlyph *g, long n) {
  for (long i = 0; i < n; i++) g[i] = f->face->ok ? (CGGlyph)stbtt_FindGlyphIndex(&f->face->f, c[i]) : 0;
  return true;
}
static CGRect CTFontGetBoundingRectsForGlyphs(CTFontRef f, int, const CGGlyph *g, CGRect *r, long n) {
  const double kx = f->size * f->face->kx, ky = f->size * f->face->ky;
  for (long i = 0; i < n; i++) {
    int x0 = 0, y0 = 0, x1 = 0, y1 = 0;
    if (!f->face->ok || !stbtt_GetGlyphBox(&f->face->f, g[i], &x0, &y0, &x1, &y1)) x0 = y0 = x1 = y1 = 0;
    r[i] = CGRectMake(x0 * kx, y0 * ky, (x1 - x0) * kx, (y1 - y0) * ky);
  }
  return r[0];
}
static double plainAdvance(const PlainFace *f, int glyph) {  // in ems
  int a = 0, l = 0;
  if (f->ok) stbtt_GetGlyphHMetrics(&f->f, glyph, &a, &l);
  return a * f->kx;
}
static double CTFontGetAdvancesForGlyphs(CTFontRef f, int, const CGGlyph *g, CGSize *s, long n) {
  double sum = 0;
  for (long i = 0; i < n; i++) {
    s[i] = CGSizeMake(plainAdvance(f->face, g[i]) * f->size, 0);
    sum += s[i].width;
  }
  return sum;
}
static CTLineRef CTLineCreateWithAttributedString(CFAttributedStringRef a) {
  PlainLine *l = new PlainLine;
  l->font = a->font;
  const PlainFace *const f = a->font.face;
  if (!f->ok) return l;
  int before = -1;
  for (size_t i = 0; i < a->s.size();) {
    unsigned c = (unsigned char)a->s[i++];
    for (int more = c >= 0xf0 ? 3 : c >= 0xe0 ? 2 : c >= 0xc0 ? 1 : 0, k = c >= 0xc0 ? (int)(c &= 0x3f >> more, more) : 0; k > 0 && i < a->s.size(); k--)
      c = c << 6 | ((unsigned char)a->s[i++] & 0x3f);
    const int g = stbtt_FindGlyphIndex(&f->f, (int)c);
    if (before >= 0) l->width += stbtt_GetGlyphKernAdvance(&f->f, before, g) * f->kx * a->font.size;  // A and V move together
    l->all.push_back({g, (float)l->width});
    l->width += plainAdvance(f, g) * a->font.size;
    before = g;
  }
  return l;
}
static double CTLineGetTypographicBounds(CTLineRef l, double *, double *, double *) { return l->width; }

// ---- drawing ----
enum { kCGBlendModeClear, kCGImageAlphaNone, kCGImageAlphaPremultipliedLast, kCGLineCapRound, kCGLineJoinRound, kCGTextFill, kCGTextFillStroke };
typedef const struct PlainColours {
  bool grey;
} *CGColorSpaceRef;
static CGColorSpaceRef CGColorSpaceCreateDeviceGray() {
  static const PlainColours c{true};
  return &c;
}
static CGColorSpaceRef CGColorSpaceCreateDeviceRGB() {
  static const PlainColours c{false};
  return &c;
}
static void CGColorSpaceRelease(CGColorSpaceRef) {}

struct PlainPoint {
  float x, y;
};
struct PlainPath {  // outlines made of straight pieces; closed: ends where it began
  struct Part {
    std::vector<PlainPoint> p;
    bool closed = false;
  };
  std::vector<Part> part;
  void start(double x, double y) {
    part.push_back({});
    part.back().p.push_back({(float)x, (float)y});
  }
  void line(double x, double y) {
    if (part.empty()) start(x, y);
    part.back().p.push_back({(float)x, (float)y});
  }
  PlainPoint at() const { return part.empty() || part.back().p.empty() ? PlainPoint{0, 0} : part.back().p.back(); }
  void quad(double cx, double cy, double x, double y, int n = 8) {
    const PlainPoint a = at();
    for (int i = 1; i <= n; i++) {
      const double t = (double)i / n, u = 1 - t;
      line(a.x * u * u + 2 * cx * u * t + x * t * t, a.y * u * u + 2 * cy * u * t + y * t * t);
    }
  }
  void cubic(double bx, double by, double cx, double cy, double x, double y, int n = 10) {
    const PlainPoint a = at();
    for (int i = 1; i <= n; i++) {
      const double t = (double)i / n, u = 1 - t, p = u * u * u, q = 3 * u * u * t, r = 3 * u * t * t, s = t * t * t;
      line(a.x * p + bx * q + cx * r + x * s, a.y * p + by * q + cy * r + y * s);
    }
  }
  void close() {
    if (!part.empty()) part.back().closed = true;
  }
  void rect(CGRect r, bool back = false) {
    const double x = r.origin.x, y = r.origin.y, w = r.size.width, h = r.size.height;
    start(x, y);
    if (back)
      line(x, y + h), line(x + w, y + h), line(x + w, y);
    else
      line(x + w, y), line(x + w, y + h), line(x, y + h);
    close();
  }
  void oval(double cx, double cy, double rx, double ry, int n, bool back = false) {
    for (int i = 0; i < n; i++) {
      const double a = (back ? -1 : 1) * 6.283185307179586 * i / n;
      if (i)
        line(cx + cos(a) * rx, cy + sin(a) * ry);
      else
        start(cx + rx, cy);
    }
    close();
  }
};
typedef const PlainPath *CGPathRef;
static CGPathRef CGPathCreateWithRoundedRect(CGRect r, double rx, double ry, const void *) {
  PlainPath *o = new PlainPath;
  const double x = r.origin.x, y = r.origin.y, w = r.size.width, h = r.size.height;
  for (int c = 0; c < 4; c++)
    for (int i = 0; i <= 16; i++) {
      const double a = 1.5707963267948966 * (c + i / 16.), px = (c == 0 || c == 3 ? x + w - rx : x + rx) + cos(a) * rx, py = (c < 2 ? y + h - ry : y + ry) + sin(a) * ry;
      if (c || i)
        o->line(px, py);
      else
        o->start(px, py);
    }
  o->close();
  return o;
}
static void CGPathRelease(CGPathRef p) { delete p; }

struct PlainCanvas {
  struct State {
    float fill[4] = {0, 0, 0, 1}, line[4] = {0, 0, 0, 1};
    double m[6] = {1, 0, 0, 1, 0, 0};       // x' = m0 x + m2 y + m4, y' = m1 x + m3 y + m5
    float x0 = 0, y0 = 0, x1 = 0, y1 = 0;  // where may be drawn, in pixels from the top
    float width = 1;
    bool roundCap = false, stroked = false, clear = false;
    std::shared_ptr<std::vector<float>> only;  // share of each pixel that may be drawn on; none: all
  } now;
  std::vector<State> saved;
  uint8_t *to;
  int w, h, row;
  bool grey;
  PlainPath path;
  double tx = 0, ty = 0;
  std::vector<float> sum;  // of one shape: how much of it begins at each pixel, going to the right

  PlainCanvas(void *data, int w_, int h_, int row_, bool grey_) : to((uint8_t *)data), w(w_), h(h_), row(row_), grey(grey_) {
    now.x1 = (float)w;
    now.y1 = (float)h;
  }
  PlainPoint place(double x, double y) const {
    const double *m = now.m;
    return {(float)(m[0] * x + m[2] * y + m[4]), (float)(h - (m[1] * x + m[3] * y + m[5]))};
  }
  void by(double a, double b, double c, double d, double e, double f) {  // the new step comes before what is there
    double *m = now.m;
    const double n[6] = {m[0] * a + m[2] * b, m[1] * a + m[3] * b, m[0] * c + m[2] * d, m[1] * c + m[3] * d, m[0] * e + m[2] * f + m[4], m[1] * e + m[3] * f + m[5]};
    memcpy(m, n, sizeof n);
  }

  // Mixes the colour c into pixel (x, y), of which the share k is covered.
  void dot(int x, int y, float k, const float *c) {
    if (now.only) k *= (*now.only)[(size_t)y * w + x];
    if (k <= 0) return;
    uint8_t *const p = to + (size_t)y * row + (size_t)x * (grey ? 1 : 4);
    const float a = now.clear ? 0 : c[3] * k, stay = now.clear ? 1 - k : 1 - a;
    for (int i = 0; i < (grey ? 1 : 4); i++) p[i] = (uint8_t)(std::min(255.f, p[i] * stay + (i < 3 ? c[i] : 1) * a * 255) + .5f);
  }

  // One side of a shape within the box, which begins at (0, 0): adds what it covers of each pixel, as font-rs does.
  void side(PlainPoint a, PlainPoint b, int bw, int bh) {
    if (a.y == b.y) return;
    float dir = 1;
    if (a.y > b.y) std::swap(a, b), dir = -1;
    const float slope = (b.x - a.x) / (b.y - a.y), end = std::min(b.y, (float)bh);
    float x = a.x, y = a.y;
    if (y < 0) x -= y * slope, y = 0;
    for (int j = (int)y; j < bh && y < end; j++) {
      const float dy = std::min((float)(j + 1), end) - y, next = x + slope * dy, d = dy * dir, X = (float)bw;
      const float l = std::min(X, std::max(0.f, std::min(x, next))), r = std::min(X, std::max(0.f, std::max(x, next)));
      float *const s = &sum[(size_t)j * (bw + 2)];
      const int i = (int)l, e = (int)ceilf(r);
      if (e <= i + 1) {
        const float m = .5f * (l + r) - i;
        s[i] += d * (1 - m);
        s[i + 1] += d * m;
      } else {
        const float q = 1 / (r - l), f = 1 - (l - i), a0 = .5f * q * f * f, g = r - (e - 1), am = .5f * q * g * g;
        s[i] += d * a0;
        if (e == i + 2)
          s[i + 1] += d * (1 - a0 - am);
        else {
          const float a1 = q * (f + .5f);
          s[i + 1] += d * (a1 - a0);
          for (int k = i + 2; k < e - 1; k++) s[k] += d * q;
          const float a2 = a1 + (float)(e - i - 3) * q;
          s[e - 1] += d * (1 - a2 - am);
        }
        s[e] += d * am;
      }
      x = next;
      y += dy;
    }
  }
  // Covers everything that the outlines go round, in the coordinates of the picture. Calls out(x, y, share).
  template <class F>
  void cover(const PlainPath &p, const F &out) {
    float lx = 1e9f, ly = 1e9f, hx = -1e9f, hy = -1e9f;
    std::vector<std::vector<PlainPoint>> q;
    for (auto &s : p.part) {
      if (s.p.size() < 3) continue;
      q.push_back({});
      for (PlainPoint a : s.p) {
        const PlainPoint b = place(a.x, a.y);
        q.back().push_back(b);
        lx = std::min(lx, b.x), hx = std::max(hx, b.x), ly = std::min(ly, b.y), hy = std::max(hy, b.y);
      }
    }
    const int x0 = std::max(0, (int)floorf(std::max(lx, now.x0))), y0 = std::max(0, (int)floorf(std::max(ly, now.y0))),
              x1 = std::min(w, (int)ceilf(std::min(hx, now.x1))), y1 = std::min(h, (int)ceilf(std::min(hy, now.y1)));
    if (x0 >= x1 || y0 >= y1) return;
    const int bw = x1 - x0, bh = y1 - y0;
    sum.assign((size_t)(bw + 2) * bh, 0.f);
    for (auto &s : q)
      for (size_t i = 0; i < s.size(); i++) {
        const PlainPoint a = s[i], b = s[(i + 1) % s.size()];
        side({a.x - x0, a.y - y0}, {b.x - x0, b.y - y0}, bw, bh);
      }
    for (int y = 0; y < bh; y++) {
      float run = 0;
      const float *const s = &sum[(size_t)y * (bw + 2)];
      const float ky = std::min(now.y1, (float)(y0 + y + 1)) - std::max(now.y0, (float)(y0 + y));
      for (int x = 0; x < bw; x++) {
        run += s[x];
        const float k = std::min(1.f, fabsf(run)) * ky;
        if (k < .002f) continue;
        out(x0 + x, y0 + y, k * (std::min(now.x1, (float)(x0 + x + 1)) - std::max(now.x0, (float)(x0 + x))));
      }
    }
  }
  void fill(const PlainPath &p) {
    cover(p, [this](int x, int y, float k) { dot(x, y, k, now.fill); });
  }
  void paintLine(const PlainPath &p) {
    cover(p, [this](int x, int y, float k) { dot(x, y, k, now.line); });
  }
  // A pen of the present width along the outlines. Corners are round.
  void stroke(const PlainPath &p) {
    PlainPath o;
    const float r = now.width * .5f;
    const double size = r * sqrt(fabs(now.m[0] * now.m[3] - now.m[1] * now.m[2]));
    const int n = std::max(8, std::min(40, (int)(size * 2.5) + 6));
    for (auto &s : p.part) {
      const size_t m = s.p.size(), sides = s.closed ? m : m - 1;
      for (size_t i = 0; i < sides; i++) {
        const PlainPoint a = s.p[i], b = s.p[(i + 1) % m];
        const float dx = b.x - a.x, dy = b.y - a.y, l = sqrtf(dx * dx + dy * dy);
        if (l < 1e-6f) continue;
        const float nx = -dy / l * r, ny = dx / l * r;
        o.start(a.x - nx, a.y - ny);
        o.line(b.x - nx, b.y - ny);
        o.line(b.x + nx, b.y + ny);
        o.line(a.x + nx, a.y + ny);
      }
      for (size_t i = 0; i < m; i++)
        if (s.closed || now.roundCap || (i && i + 1 < m)) o.oval(s.p[i].x, s.p[i].y, r, r, n);
    }
    paintLine(o);
  }
};
typedef PlainCanvas *CGContextRef;

static CGContextRef CGBitmapContextCreate(void *data, size_t w, size_t h, size_t, size_t row, CGColorSpaceRef c, int) {
  return data ? new PlainCanvas(data, (int)w, (int)h, (int)row, c->grey) : nullptr;
}
static void CGContextRelease(CGContextRef g) { delete g; }
static void CGContextSaveGState(CGContextRef g) { g->saved.push_back(g->now); }
static void CGContextRestoreGState(CGContextRef g) {
  if (g->saved.empty()) return;
  g->now = g->saved.back();
  g->saved.pop_back();
}
static void CGContextTranslateCTM(CGContextRef g, double x, double y) { g->by(1, 0, 0, 1, x, y); }
static void CGContextScaleCTM(CGContextRef g, double x, double y) { g->by(x, 0, 0, y, 0, 0); }
static void CGContextRotateCTM(CGContextRef g, double a) { g->by(cos(a), sin(a), -sin(a), cos(a), 0, 0); }
static void CGContextClipToRect(CGContextRef g, CGRect r) {  // upright, as the game always has it
  const PlainPoint a = g->place(r.origin.x, r.origin.y), b = g->place(r.origin.x + r.size.width, r.origin.y + r.size.height);
  PlainCanvas::State &s = g->now;
  s.x0 = std::max(s.x0, std::min(a.x, b.x)), s.x1 = std::min(s.x1, std::max(a.x, b.x));
  s.y0 = std::max(s.y0, std::min(a.y, b.y)), s.y1 = std::min(s.y1, std::max(a.y, b.y));
}
static void CGContextClip(CGContextRef g) {
  auto only = std::make_shared<std::vector<float>>((size_t)g->w * g->h, 0.f);
  g->cover(g->path, [&](int x, int y, float k) { (*only)[(size_t)y * g->w + x] = k * (g->now.only ? (*g->now.only)[(size_t)y * g->w + x] : 1); });
  g->now.only = only;
  g->path.part.clear();
}
static void plainColour(float *o, double r, double gr, double b, double a) {
  o[0] = (float)std::max(0., std::min(1., r)), o[1] = (float)std::max(0., std::min(1., gr)), o[2] = (float)std::max(0., std::min(1., b));
  o[3] = (float)std::max(0., std::min(1., a));
}
static void CGContextSetRGBFillColor(CGContextRef g, double r, double gr, double b, double a) { plainColour(g->now.fill, r, gr, b, a); }
static void CGContextSetRGBStrokeColor(CGContextRef g, double r, double gr, double b, double a) { plainColour(g->now.line, r, gr, b, a); }
static void CGContextSetGrayFillColor(CGContextRef g, double v, double a) { plainColour(g->now.fill, v, v, v, a); }
static void CGContextSetLineWidth(CGContextRef g, double w) { g->now.width = (float)w; }
static void CGContextSetLineCap(CGContextRef g, int) { g->now.roundCap = true; }
static void CGContextSetLineJoin(CGContextRef, int) {}
static void CGContextSetBlendMode(CGContextRef g, int) { g->now.clear = true; }  // the only one the game uses; it ends with the saved state
static void CGContextSetShadow(CGContextRef, CGSize, double) {}                  // only the picture in the Dock has one

static void CGContextFillRect(CGContextRef g, CGRect r) {
  const double *const m = g->now.m;
  if (m[1] != 0 || m[2] != 0) {
    PlainPath p;
    p.rect(r);
    g->fill(p);
    return;
  }
  const PlainPoint a = g->place(r.origin.x, r.origin.y), b = g->place(r.origin.x + r.size.width, r.origin.y + r.size.height);
  const PlainCanvas::State &s = g->now;
  const float x0 = std::max(s.x0, std::min(a.x, b.x)), x1 = std::min(s.x1, std::max(a.x, b.x)), y0 = std::max(s.y0, std::min(a.y, b.y)),
              y1 = std::min(s.y1, std::max(a.y, b.y));
  if (x0 >= x1 || y0 >= y1) return;
  for (int y = std::max(0, (int)floorf(y0)); y < std::min(g->h, (int)ceilf(y1)); y++) {
    const float ky = std::min(y1, (float)(y + 1)) - std::max(y0, (float)y);
    for (int x = std::max(0, (int)floorf(x0)); x < std::min(g->w, (int)ceilf(x1)); x++) g->dot(x, y, ky * (std::min(x1, (float)(x + 1)) - std::max(x0, (float)x)), s.fill);
  }
}
static void CGContextClearRect(CGContextRef g, CGRect r) {
  const bool was = g->now.clear;
  g->now.clear = true;
  CGContextFillRect(g, r);
  g->now.clear = was;
}
static void plainOval(PlainPath &p, CGRect r, double more, bool back) {
  const double rx = r.size.width * .5 + more, ry = r.size.height * .5 + more;
  if (rx > 0 && ry > 0) p.oval(r.origin.x + r.size.width * .5, r.origin.y + r.size.height * .5, rx, ry, 64, back);
}
static void CGContextFillEllipseInRect(CGContextRef g, CGRect r) {
  PlainPath p;
  plainOval(p, r, 0, false);
  g->fill(p);
}
static void CGContextStrokeEllipseInRect(CGContextRef g, CGRect r) {
  PlainPath p;
  plainOval(p, r, g->now.width * .5, false);
  plainOval(p, r, g->now.width * -.5, true);
  g->paintLine(p);
}
static void CGContextStrokeRect(CGContextRef g, CGRect r) {
  const double k = g->now.width * .5;
  PlainPath p;
  p.rect(CGRectMake(r.origin.x - k, r.origin.y - k, r.size.width + 2 * k, r.size.height + 2 * k));
  if (r.size.width > 2 * k && r.size.height > 2 * k) p.rect(CGRectMake(r.origin.x + k, r.origin.y + k, r.size.width - 2 * k, r.size.height - 2 * k), true);
  g->paintLine(p);
}
static void CGContextMoveToPoint(CGContextRef g, double x, double y) { g->path.start(x, y); }
static void CGContextAddLineToPoint(CGContextRef g, double x, double y) { g->path.line(x, y); }
static void CGContextAddQuadCurveToPoint(CGContextRef g, double cx, double cy, double x, double y) { g->path.quad(cx, cy, x, y, 16); }
static void CGContextClosePath(CGContextRef g) { g->path.close(); }
static void CGContextAddPath(CGContextRef g, CGPathRef p) { g->path.part.insert(g->path.part.end(), p->part.begin(), p->part.end()); }
static void CGContextFillPath(CGContextRef g) {
  g->fill(g->path);
  g->path.part.clear();
}
static void CGContextStrokePath(CGContextRef g) {
  g->stroke(g->path);
  g->path.part.clear();
}

static void CGContextSetTextMatrix(CGContextRef, CGAffineTransform) {}
static void CGContextSetTextDrawingMode(CGContextRef g, int mode) { g->now.stroked = mode == kCGTextFillStroke; }
static void CGContextSetTextPosition(CGContextRef g, double x, double y) {
  g->tx = x;
  g->ty = y;
}
static void plainLetter(PlainPath &p, const PlainFont &f, int glyph, double x, double y) {
  if (!f.face->ok) return;
  stbtt_vertex *v = nullptr;
  const int n = stbtt_GetGlyphShape(&f.face->f, glyph, &v);
  const double kx = f.size * f.face->kx, ky = f.size * f.face->ky;
  const int fine = f.size > 200 ? 12 : f.size > 60 ? 7 : 4;
  for (int i = 0; i < n; i++) {
    const double X = x + v[i].x * kx, Y = y + v[i].y * ky;
    if (v[i].type == STBTT_vmove) {
      p.close();
      p.start(X, Y);
    } else if (v[i].type == STBTT_vline)
      p.line(X, Y);
    else if (v[i].type == STBTT_vcurve)
      p.quad(x + v[i].cx * kx, y + v[i].cy * ky, X, Y, fine);
    else
      p.cubic(x + v[i].cx * kx, y + v[i].cy * ky, x + v[i].cx1 * kx, y + v[i].cy1 * ky, X, Y, fine + 2);
  }
  p.close();
  stbtt_FreeShape(&f.face->f, v);
}
static void CTLineDraw(CTLineRef l, CGContextRef g) {
  PlainPath p;
  for (auto &q : l->all) plainLetter(p, l->font, q.first, g->tx + q.second, g->ty);
  g->fill(p);
  if (g->now.stroked) g->stroke(p);
}
static void CTFontDrawGlyphs(CTFontRef f, const CGGlyph *q, const CGPoint *at, size_t n, CGContextRef g) {
  PlainPath p;
  for (size_t i = 0; i < n; i++) plainLetter(p, *f, q[i], at[i].x, at[i].y);
  g->fill(p);
}
#endif
