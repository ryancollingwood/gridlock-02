// Compares the fonts in fonts/ with those of the Mac whose place they take, and prints how much to stretch them: the numbers in PLAIN_FONTS in
// src/platform/lettering_plain.inc. For a Mac, from the project folder:
//   clang++ -std=c++17 tools/fonts.cpp -o build/fonts -framework CoreText -framework CoreGraphics -framework CoreFoundation && build/fonts
#include <CoreText/CoreText.h>
#include <cstdio>
#include <string>
#include <vector>
#define STB_TRUETYPE_IMPLEMENTATION
#include "../third_party/stb_truetype.h"

int main() {
  static const char *const PAIR[][2] = {
      {"Helvetica-Bold", "FiraSans-Bold.ttf"},       {"HelveticaNeue-CondensedBlack", "FiraSansCondensed-Black.ttf"}, {"HelveticaNeue-CondensedBold", "BarlowCondensed-Bold.ttf"},
      {"DINCondensed-Bold", "BarlowCondensed-Bold.ttf"}, {"MarkerFelt-Wide", "PermanentMarker-Regular.ttf"},          {"Impact", "Anton-Regular.ttf"},
      {"Futura-CondensedExtraBold", "BarlowCondensed-Black.ttf"}, {"Copperplate-Bold", "MarcellusSC-Regular.ttf"},    {"BrushScriptMT", "KaushanScript-Regular.ttf"},
      {"Rockwell-Bold", "Arvo-Bold.ttf"},            {"Chalkduster", "CabinSketch-Bold.ttf"},                         {"Menlo-Bold", "IBMPlexMono-Bold.ttf"}};
  const std::string all = "ABCDEFGHIJKLMNOPQRSTUVWXYZABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789abcdefghijklmnopqrstuvwxyz";
  for (auto &p : PAIR) {
    CFStringRef name = CFStringCreateWithCString(nullptr, p[0], kCFStringEncodingUTF8);
    CTFontRef f = CTFontCreateWithName(name, 1000, nullptr);
    CFStringRef real = CTFontCopyPostScriptName(f);
    char got[200] = "";
    CFStringGetCString(real, got, sizeof got, kCFStringEncodingUTF8);
    double macWide = 0;
    UniChar h = 'H';
    CGGlyph g;
    CTFontGetGlyphsForCharacters(f, &h, &g, 1);
    const CGRect box = CTFontGetBoundingRectsForGlyphs(f, kCTFontOrientationHorizontal, &g, nullptr, 1);
    const double macTall = box.origin.y + box.size.height;
    for (char c : all) {
      UniChar u = (UniChar)c;
      CGSize s;
      CTFontGetGlyphsForCharacters(f, &u, &g, 1);
      CTFontGetAdvancesForGlyphs(f, kCTFontOrientationHorizontal, &g, &s, 1);
      macWide += s.width;
    }
    std::vector<unsigned char> d;
    if (FILE *q = fopen((std::string("fonts/") + p[1]).c_str(), "rb")) {
      for (int c; (c = fgetc(q)) != EOF;) d.push_back((unsigned char)c);
      fclose(q);
    }
    stbtt_fontinfo o;
    if (d.empty() || !stbtt_InitFont(&o, d.data(), 0)) {
      printf("%s: missing\n", p[1]);
      continue;
    }
    const double k = stbtt_ScaleForMappingEmToPixels(&o, 1000);
    int x0, y0, x1, y1, a, l;
    stbtt_GetCodepointBox(&o, 'H', &x0, &y0, &x1, &y1);
    double wide = 0;
    for (char c : all) {
      stbtt_GetCodepointHMetrics(&o, c, &a, &l);
      wide += a * k;
    }
    const double tall = macTall / (y1 * k);
    printf("    {\"%s\", \"%s\", %.2ff, %.2ff},%s\n", p[0], p[1], tall, macWide / (wide * tall), std::string(got) == p[0] ? "" : (std::string("  // this Mac took ") + got).c_str());
  }
}
