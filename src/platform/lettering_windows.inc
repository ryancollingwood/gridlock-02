// ---- lettering and drawing on Windows, under the names of Core Graphics and Core Text ----
// The game paints its signs, its icons and its type with some fifty functions of macOS. Here they are again, for just what the game asks of them: DirectWrite
// knows the shapes of the letters, GDI+ fills them. As on a Mac y points up, and 0 is the bottom of the picture, while the first bytes in memory are its top.
#ifdef _WIN32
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
// What stands in for each font of the Mac: the first that is installed. The last of every row comes with Windows 10 and 11, those before it with Office.
// The families are named as DirectWrite does, which has "Segoe UI Black" as weight 900 of "Segoe UI". wide: letters are made so much wider or narrower.
struct WinStandIn {
  const char *mac;
  const wchar_t *family;
  int weight, stretch;
  float wide;
  bool office;
};
static const WinStandIn WIN_FONTS[] = {
    {"HelveticaNeue-CondensedBlack", L"Bahnschrift", 700, 3, 1, false},
    {"HelveticaNeue-CondensedBold", L"Bahnschrift", 600, 3, 1, false},
    {"DINCondensed-Bold", L"Bahnschrift", 700, 3, 1, false},
    {"Helvetica-Bold", L"Arial", 700, 5, 1, false},
    {"MarkerFelt-Wide", L"Segoe Print", 700, 5, .82f, false},
    {"Impact", L"Impact", 400, 5, 1, false},
    {"Futura-CondensedExtraBold", L"Tw Cen MT", 800, 3, 1, true},
    {"Futura-CondensedExtraBold", L"Segoe UI", 900, 5, .72f, false},
    {"Copperplate-Bold", L"Copperplate Gothic", 700, 5, 1, true},
    {"Copperplate-Bold", L"Palatino Linotype", 700, 5, 1.1f, false},
    {"BrushScriptMT", L"Brush Script MT", 400, 5, 1, true},
    {"BrushScriptMT", L"Segoe Script", 700, 5, .8f, false},
    {"Rockwell-Bold", L"Rockwell", 700, 5, 1, true},
    {"Rockwell-Bold", L"Cambria", 700, 5, 1.08f, false},
    {"Chalkduster", L"Segoe Print", 700, 5, 1, false},
    {"Menlo-Bold", L"Consolas", 700, 5, 1.08f, false},
    {"symbols", L"Segoe UI Symbol", 400, 5, 1, false},
};
struct WinFace {
  IDWriteFontFace1 *f = nullptr;  // null when Windows has not even Arial: then nothing is written
  float wide = 1, em = 1, cap = .7f;
};
static IDWriteFactory *winWriter() {
  static IDWriteFactory *const w = [] {
    IDWriteFactory *q = nullptr;
    DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED, __uuidof(IDWriteFactory), (IUnknown **)&q);
    return q;
  }();
  return w;
}
static bool winLoad(WinFace &o, const wchar_t *family, int weight, int stretch, float wide) {
  IDWriteFactory *const w = winWriter();
  IDWriteFontCollection *all = nullptr;
  if (!w || FAILED(w->GetSystemFontCollection(&all, FALSE))) return false;
  UINT32 at = 0;
  BOOL there = FALSE;
  IDWriteFontFamily *fam = nullptr;
  IDWriteFont *font = nullptr;
  IDWriteFontFace *face = nullptr;
  if (SUCCEEDED(all->FindFamilyName(family, &at, &there)) && there && SUCCEEDED(all->GetFontFamily(at, &fam)) &&
      SUCCEEDED(fam->GetFirstMatchingFont((DWRITE_FONT_WEIGHT)weight, (DWRITE_FONT_STRETCH)stretch, DWRITE_FONT_STYLE_NORMAL, &font)) &&
      SUCCEEDED(font->CreateFontFace(&face)))
    face->QueryInterface(__uuidof(IDWriteFontFace1), (void **)&o.f);
  if (face) face->Release();
  if (font) font->Release();
  if (fam) fam->Release();
  all->Release();
  if (!o.f) return false;
  DWRITE_FONT_METRICS1 m;
  o.f->GetMetrics(&m);
  o.em = m.designUnitsPerEm;
  o.cap = m.capHeight / o.em;
  o.wide = wide;
  return true;
}
static const WinFace *winFace(const std::string &mac) {  // they are kept for good
  static std::mutex lock;
  static std::vector<std::pair<std::string, WinFace *>> have;
  std::lock_guard<std::mutex> hold(lock);
  for (auto &h : have)
    if (h.first == mac) return h.second;
  WinFace *n = new WinFace;
  bool ok = false;
  for (const WinStandIn &s : WIN_FONTS) {
#ifdef GRIDLOCK_PLAIN_FONTS  // to see it as somebody without Office does
    if (s.office) continue;
#endif
    if (!ok && mac == s.mac) ok = winLoad(*n, s.family, s.weight, s.stretch, s.wide);
  }
  if (!ok) winLoad(*n, L"Arial", 700, 5, 1);
  have.push_back({mac, n});
  return n;
}
static uint16_t winGlyph(const WinFace *f, UINT32 c) {
  UINT16 g = 0;
  if (f->f) f->f->GetGlyphIndices(&c, 1, &g);
  return g;
}

struct WinString {
  std::string s;
};
struct WinFont {
  const WinFace *face;
  double size;
};
struct WinLine {  // letters in a row, each with its place from the start
  struct Letter {
    const WinFace *face;
    uint16_t glyph;
    float x;
  };
  std::vector<Letter> all;
  double size = 0, width = 0;
};
typedef const WinString *CFStringRef;
typedef const WinFont *CTFontRef;
typedef const struct WinStyle {
  WinFont font;
} *CFDictionaryRef;
typedef const struct WinStyled {
  WinFont font;
  std::string s;
} *CFAttributedStringRef;
typedef const WinLine *CTLineRef;
static void CFRelease(CFStringRef q) { delete q; }
static void CFRelease(CTFontRef q) { delete q; }
static void CFRelease(CFDictionaryRef q) { delete q; }
static void CFRelease(CFAttributedStringRef q) { delete q; }
static void CFRelease(CTLineRef q) { delete q; }

enum { kCFStringEncodingUTF8, kCTFontOrientationHorizontal };
static const void *const kCFBooleanTrue = "yes", *const kCTFontAttributeName = "font", *const kCTForegroundColorFromContextAttributeName = "colour";
static const int kCFTypeDictionaryKeyCallBacks = 0, kCFTypeDictionaryValueCallBacks = 0;
static CFStringRef CFStringCreateWithCString(const void *, const char *s, int) { return new WinString{s}; }
static CFDictionaryRef CFDictionaryCreate(const void *, const void **key, const void **value, long n, const int *, const int *) {
  WinFont f{winFace("Helvetica-Bold"), 12};
  for (long i = 0; i < n; i++)
    if (key[i] == kCTFontAttributeName) f = *(const WinFont *)value[i];
  return new WinStyle{f};
}
static CFAttributedStringRef CFAttributedStringCreate(const void *, CFStringRef s, CFDictionaryRef d) { return new WinStyled{d->font, s->s}; }

static CTFontRef CTFontCreateWithName(CFStringRef name, double size, const void *) { return new WinFont{winFace(name->s), size}; }
static double CTFontGetCapHeight(CTFontRef f) { return f->size * f->face->cap; }
static bool CTFontGetGlyphsForCharacters(CTFontRef f, const UniChar *c, CGGlyph *g, long n) {
  for (long i = 0; i < n; i++) g[i] = winGlyph(f->face, c[i]);
  return true;
}
static DWRITE_GLYPH_METRICS winMetrics(const WinFace *f, uint16_t g) {
  DWRITE_GLYPH_METRICS m = {};
  if (f->f) f->f->GetDesignGlyphMetrics(&g, 1, &m, FALSE);
  return m;
}
static CGRect CTFontGetBoundingRectsForGlyphs(CTFontRef f, int, const CGGlyph *g, CGRect *r, long n) {
  const double k = f->size / f->face->em, wide = k * f->face->wide;
  for (long i = 0; i < n; i++) {
    const DWRITE_GLYPH_METRICS m = winMetrics(f->face, g[i]);
    const double low = m.verticalOriginY - ((double)m.advanceHeight - m.bottomSideBearing), high = (double)m.verticalOriginY - m.topSideBearing;
    r[i] = CGRectMake(m.leftSideBearing * wide, low * k, ((double)m.advanceWidth - m.leftSideBearing - m.rightSideBearing) * wide, (high - low) * k);
  }
  return r[0];
}
static double CTFontGetAdvancesForGlyphs(CTFontRef f, int, const CGGlyph *g, CGSize *s, long n) {
  double sum = 0;
  for (long i = 0; i < n; i++) {
    s[i] = CGSizeMake(winMetrics(f->face, g[i]).advanceWidth * f->size / f->face->em * f->face->wide, 0);
    sum += s[i].width;
  }
  return sum;
}
static CTLineRef CTLineCreateWithAttributedString(CFAttributedStringRef a) {
  WinLine *l = new WinLine;
  l->size = a->font.size;
  std::wstring w((size_t)MultiByteToWideChar(CP_UTF8, 0, a->s.data(), (int)a->s.size(), nullptr, 0), 0);
  MultiByteToWideChar(CP_UTF8, 0, a->s.data(), (int)a->s.size(), &w[0], (int)w.size());
  for (size_t i = 0; i < w.size(); i++) {
    UINT32 c = w[i];
    if (c >= 0xd800 && c < 0xdc00 && i + 1 < w.size()) c = 0x10000 + ((c - 0xd800) << 10) + (w[++i] - 0xdc00);
    const WinFace *f = a->font.face;
    uint16_t g = winGlyph(f, c);
    if (!g) {  // stars and arrows
      const WinFace *const sym = winFace("symbols");
      if (const uint16_t q = winGlyph(sym, c)) f = sym, g = q;
    }
    const double k = l->size / f->em * f->wide;
    if (!l->all.empty() && l->all.back().face == f && f->f) {  // A and V move together
      const UINT16 two[2] = {l->all.back().glyph, g};
      INT32 by[2] = {};
      if (f->f->HasKerningPairs() && SUCCEEDED(f->f->GetKerningPairAdjustments(2, two, by))) l->width += by[0] * k;
    }
    l->all.push_back({f, g, (float)l->width});
    l->width += winMetrics(f, g).advanceWidth * k;
  }
  return l;
}
static double CTLineGetTypographicBounds(CTLineRef l, double *, double *, double *) { return l->width; }

// Takes the outline of a letter from DirectWrite, which counts y downwards.
struct WinOutline final : IDWriteGeometrySink {
  Gdiplus::GraphicsPath &p;
  float ox, oy, wide;
  Gdiplus::PointF at;
  WinOutline(Gdiplus::GraphicsPath &p_, float x, float y, float w) : p(p_), ox(x), oy(y), wide(w) {}
  Gdiplus::PointF to(D2D1_POINT_2F q) const { return {ox + q.x * wide, oy - q.y}; }
  HRESULT STDMETHODCALLTYPE QueryInterface(REFIID, void **o) noexcept override {
    *o = nullptr;
    return E_NOINTERFACE;
  }
  ULONG STDMETHODCALLTYPE AddRef() noexcept override { return 1; }
  ULONG STDMETHODCALLTYPE Release() noexcept override { return 1; }
  void STDMETHODCALLTYPE SetFillMode(D2D1_FILL_MODE) noexcept override {}
  void STDMETHODCALLTYPE SetSegmentFlags(D2D1_PATH_SEGMENT) noexcept override {}
  void STDMETHODCALLTYPE BeginFigure(D2D1_POINT_2F q, D2D1_FIGURE_BEGIN) noexcept override {
    p.StartFigure();
    at = to(q);
  }
  void STDMETHODCALLTYPE AddLines(const D2D1_POINT_2F *q, UINT32 n) noexcept override {
    for (UINT32 i = 0; i < n; i++) {
      const Gdiplus::PointF b = to(q[i]);
      p.AddLine(at, b);
      at = b;
    }
  }
  void STDMETHODCALLTYPE AddBeziers(const D2D1_BEZIER_SEGMENT *q, UINT32 n) noexcept override {
    for (UINT32 i = 0; i < n; i++) {
      const Gdiplus::PointF b = to(q[i].point3);
      p.AddBezier(at, to(q[i].point1), to(q[i].point2), b);
      at = b;
    }
  }
  void STDMETHODCALLTYPE EndFigure(D2D1_FIGURE_END) noexcept override { p.CloseFigure(); }
  HRESULT STDMETHODCALLTYPE Close() noexcept override { return S_OK; }
};
static void winLetter(Gdiplus::GraphicsPath &p, const WinFace *f, uint16_t g, double size, double x, double y) {
  if (!f->f) return;
  WinOutline o(p, (float)x, (float)y, f->wide);
  f->f->GetGlyphRunOutline((float)size, &g, nullptr, nullptr, 1, FALSE, FALSE, &o);
}

// ---- drawing ----
enum { kCGBlendModeClear, kCGImageAlphaNone, kCGImageAlphaPremultipliedLast, kCGLineCapRound, kCGLineJoinRound, kCGTextFill, kCGTextFillStroke };
typedef const struct WinColours {
  bool grey;
} *CGColorSpaceRef;
static CGColorSpaceRef CGColorSpaceCreateDeviceGray() {
  static const WinColours c{true};
  return &c;
}
static CGColorSpaceRef CGColorSpaceCreateDeviceRGB() {
  static const WinColours c{false};
  return &c;
}
static void CGColorSpaceRelease(CGColorSpaceRef) {}

struct WinPath {
  Gdiplus::GraphicsPath p{Gdiplus::FillModeWinding};
};
typedef const WinPath *CGPathRef;
static CGPathRef CGPathCreateWithRoundedRect(CGRect r, double rx, double ry, const void *) {
  WinPath *o = new WinPath;
  const float x = (float)r.origin.x, y = (float)r.origin.y, w = (float)r.size.width, h = (float)r.size.height, a = (float)rx * 2, b = (float)ry * 2;
  o->p.AddArc(x, y, a, b, 180, 90);
  o->p.AddArc(x + w - a, y, a, b, 270, 90);
  o->p.AddArc(x + w - a, y + h - b, a, b, 0, 90);
  o->p.AddArc(x, y + h - b, a, b, 90, 90);
  o->p.CloseFigure();
  return o;
}
static void CGPathRelease(CGPathRef p) { delete p; }

struct WinCanvas {
  struct State {
    Gdiplus::Color fill{255, 0, 0, 0}, line{255, 0, 0, 0};
    float width = 1, dropX = 0, dropY = 0, blur = 0;
    bool roundCap = false, roundJoin = false, stroked = false, clear = false;
    Gdiplus::GraphicsState back = 0;
  } now;
  std::vector<State> saved;
  std::vector<uint8_t> own;  // GDI+ cannot draw in plain grey: it is drawn here, in colour, and taken over at the end
  uint8_t *to;
  int w, h, row;
  bool grey;
  std::unique_ptr<Gdiplus::Bitmap> bits;
  std::unique_ptr<Gdiplus::Graphics> g;
  Gdiplus::GraphicsPath path{Gdiplus::FillModeWinding};
  Gdiplus::PointF at;
  double tx = 0, ty = 0;

  WinCanvas(void *data, int w_, int h_, int row_, bool grey_) : to((uint8_t *)data), w(w_), h(h_), row(row_), grey(grey_) {
    if (grey) own.resize((size_t)w * h * 4);
    bits.reset(new Gdiplus::Bitmap(w, h, grey ? w * 4 : row, PixelFormat32bppPARGB, grey ? own.data() : to));
    g.reset(new Gdiplus::Graphics(bits.get()));
    g->SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias8x8);
    g->SetPixelOffsetMode(Gdiplus::PixelOffsetModeHalf);  // whole numbers are the edges of pixels, not their middles
    const Gdiplus::Matrix up(1, 0, 0, -1, 0, (float)h);
    g->SetTransform(&up);
  }
  ~WinCanvas() {
    g.reset();
    bits.reset();
    if (grey)
      for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++) to[y * row + x] = own[((size_t)y * w + x) * 4];
  }
  // GDI+ keeps blue first and the game wants red first. So they trade places in every colour, and the bytes come out right.
  static Gdiplus::Color colour(double r, double gr, double b, double a) {
    auto q = [](double v) { return (BYTE)(std::max(0., std::min(1., v)) * 255 + .5); };
    return Gdiplus::Color(q(a), q(b), q(gr), q(r));
  }
  void fill(const Gdiplus::GraphicsPath &p) {
    if (now.blur > 0) shade(p);
    const Gdiplus::SolidBrush b(now.clear ? Gdiplus::Color(0, 0, 0, 0) : now.fill);
    g->FillPath(&b, &p);
  }
  void stroke(const Gdiplus::GraphicsPath &p) {
    Gdiplus::Pen q(now.line, now.width);
    if (now.roundCap) q.SetLineCap(Gdiplus::LineCapRound, Gdiplus::LineCapRound, Gdiplus::DashCapRound);
    if (now.roundJoin) q.SetLineJoin(Gdiplus::LineJoinRound);
    g->DrawPath(&q, &p);
  }
  void shade(const Gdiplus::GraphicsPath &p) {  // a soft shadow: many thin rims over each other
    const Gdiplus::GraphicsState s = g->Save();
    g->TranslateTransform(now.dropX, now.dropY);
    for (float r = now.blur; r > 0; r -= 2) {
      Gdiplus::Pen q(Gdiplus::Color(12, 0, 0, 0), r * 2);
      q.SetLineJoin(Gdiplus::LineJoinRound);
      g->DrawPath(&q, &p);
    }
    g->Restore(s);
  }
  void clearing(bool on) {
    now.clear = on;
    g->SetCompositingMode(on ? Gdiplus::CompositingModeSourceCopy : Gdiplus::CompositingModeSourceOver);
  }
};
typedef WinCanvas *CGContextRef;
static Gdiplus::RectF winRect(CGRect r) {
  const double x = std::min(r.origin.x, r.origin.x + r.size.width), y = std::min(r.origin.y, r.origin.y + r.size.height);
  return {(float)x, (float)y, (float)fabs(r.size.width), (float)fabs(r.size.height)};
}

static CGContextRef CGBitmapContextCreate(void *data, size_t w, size_t h, size_t, size_t row, CGColorSpaceRef c, int) {
  static const bool started = [] {
    ULONG_PTR t;
    const Gdiplus::GdiplusStartupInput in;
    return Gdiplus::GdiplusStartup(&t, &in, nullptr) == Gdiplus::Ok;
  }();
  return started && data ? new WinCanvas(data, (int)w, (int)h, (int)row, c->grey) : nullptr;
}
static void CGContextRelease(CGContextRef g) { delete g; }
static void CGContextSaveGState(CGContextRef g) {
  g->now.back = g->g->Save();
  g->saved.push_back(g->now);
}
static void CGContextRestoreGState(CGContextRef g) {
  if (g->saved.empty()) return;
  g->now = g->saved.back();
  g->saved.pop_back();
  g->g->Restore(g->now.back);
}
static void CGContextTranslateCTM(CGContextRef g, double x, double y) { g->g->TranslateTransform((float)x, (float)y); }
static void CGContextScaleCTM(CGContextRef g, double x, double y) { g->g->ScaleTransform((float)x, (float)y); }
static void CGContextRotateCTM(CGContextRef g, double a) { g->g->RotateTransform((float)(a * 57.29577951308232)); }
static void CGContextClipToRect(CGContextRef g, CGRect r) { g->g->SetClip(winRect(r), Gdiplus::CombineModeIntersect); }
static void CGContextClip(CGContextRef g) {
  g->g->SetClip(&g->path, Gdiplus::CombineModeIntersect);
  g->path.Reset();
  g->path.SetFillMode(Gdiplus::FillModeWinding);
}
static void CGContextSetRGBFillColor(CGContextRef g, double r, double gr, double b, double a) { g->now.fill = WinCanvas::colour(r, gr, b, a); }
static void CGContextSetRGBStrokeColor(CGContextRef g, double r, double gr, double b, double a) { g->now.line = WinCanvas::colour(r, gr, b, a); }
static void CGContextSetGrayFillColor(CGContextRef g, double v, double a) { g->now.fill = WinCanvas::colour(v, v, v, a); }
static void CGContextSetLineWidth(CGContextRef g, double w) { g->now.width = (float)w; }
static void CGContextSetLineCap(CGContextRef g, int) { g->now.roundCap = true; }
static void CGContextSetLineJoin(CGContextRef g, int) { g->now.roundJoin = true; }
static void CGContextSetBlendMode(CGContextRef g, int) { g->clearing(true); }  // the only one the game uses; it ends with the saved state
static void CGContextSetShadow(CGContextRef g, CGSize by, double blur) {
  g->now.dropX = (float)by.width;
  g->now.dropY = (float)by.height;
  g->now.blur = (float)blur;
}

static void CGContextFillRect(CGContextRef g, CGRect r) {
  const Gdiplus::SolidBrush b(g->now.clear ? Gdiplus::Color(0, 0, 0, 0) : g->now.fill);
  g->g->FillRectangle(&b, winRect(r));
}
static void CGContextClearRect(CGContextRef g, CGRect r) {
  const bool was = g->now.clear;
  g->clearing(true);
  CGContextFillRect(g, r);
  g->clearing(was);
}
static void CGContextFillEllipseInRect(CGContextRef g, CGRect r) {
  Gdiplus::GraphicsPath p;
  p.AddEllipse(winRect(r));
  g->fill(p);
}
static void CGContextStrokeRect(CGContextRef g, CGRect r) {
  Gdiplus::GraphicsPath p;
  p.AddRectangle(winRect(r));
  g->stroke(p);
}
static void CGContextStrokeEllipseInRect(CGContextRef g, CGRect r) {
  Gdiplus::GraphicsPath p;
  p.AddEllipse(winRect(r));
  g->stroke(p);
}
static void CGContextMoveToPoint(CGContextRef g, double x, double y) {
  g->path.StartFigure();
  g->at = {(float)x, (float)y};
}
static void CGContextAddLineToPoint(CGContextRef g, double x, double y) {
  const Gdiplus::PointF b((float)x, (float)y);
  g->path.AddLine(g->at, b);
  g->at = b;
}
static void CGContextAddQuadCurveToPoint(CGContextRef g, double cx, double cy, double x, double y) {
  const Gdiplus::PointF a = g->at, b((float)x, (float)y), c((float)cx, (float)cy);
  g->path.AddBezier(a, {a.X + (c.X - a.X) * 2 / 3, a.Y + (c.Y - a.Y) * 2 / 3}, {b.X + (c.X - b.X) * 2 / 3, b.Y + (c.Y - b.Y) * 2 / 3}, b);
  g->at = b;
}
static void CGContextClosePath(CGContextRef g) { g->path.CloseFigure(); }
static void CGContextAddPath(CGContextRef g, CGPathRef p) { g->path.AddPath(&p->p, FALSE); }
static void CGContextFillPath(CGContextRef g) {
  g->fill(g->path);
  g->path.Reset();
  g->path.SetFillMode(Gdiplus::FillModeWinding);
}
static void CGContextStrokePath(CGContextRef g) {
  g->stroke(g->path);
  g->path.Reset();
  g->path.SetFillMode(Gdiplus::FillModeWinding);
}

static void CGContextSetTextMatrix(CGContextRef, CGAffineTransform) {}
static void CGContextSetTextDrawingMode(CGContextRef g, int mode) { g->now.stroked = mode == kCGTextFillStroke; }
static void CGContextSetTextPosition(CGContextRef g, double x, double y) {
  g->tx = x;
  g->ty = y;
}
static void CTLineDraw(CTLineRef l, CGContextRef g) {
  Gdiplus::GraphicsPath p(Gdiplus::FillModeWinding);
  for (const WinLine::Letter &q : l->all) winLetter(p, q.face, q.glyph, l->size, g->tx + q.x, g->ty);
  g->fill(p);
  if (g->now.stroked) g->stroke(p);
}
static void CTFontDrawGlyphs(CTFontRef f, const CGGlyph *q, const CGPoint *at, size_t n, CGContextRef g) {
  Gdiplus::GraphicsPath p(Gdiplus::FillModeWinding);
  for (size_t i = 0; i < n; i++) winLetter(p, f->face, q[i], f->size, at[i].x, at[i].y);
  g->fill(p);
}
#endif
