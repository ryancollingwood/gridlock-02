// ---- painted pictures, kept for the next start ----
// Painting all signs, posters and decals takes most of the time of a start, and gives the same pictures every time. So the pages of the atlas are kept in a
// file as soon as they have been painted. It is good for this very program, these fonts and this look of a city; otherwise everything is painted again and
// the file replaced. The layout is worked out at each start all the same, and compared picture by picture: see Atlas::add. The few pictures with the name of
// the city in them are painted every time, so maps of one's own share a file with the city that they look like. There are three files at most, 10 MB each.
// Nothing is lost when somebody deletes them.
//
//   head: Head, then a Spot for each picture, then for each page its packed size and the crc32 of its packed bytes, both 32 bits
//   the pages, packed as in a map file
struct PictureCache {
  static inline std::string dir;  // empty: nothing is read or written, as in tests that do not ask for it
  static inline uint32_t key = 0;
  struct Head {
    char word[8];
    uint32_t key, spots, pages, sum;  // sum: crc32 of the rest of the head
  };
  static constexpr const char *WORD = "GL02PIC1";
  static const int SPOTS = 20000, PAGES = 100, MOST = 1 << 30;

  static std::string file() {
    return dir + (cityDef().look == LOOK_MELBOURNE ? "/pictures-melbourne.bin" : cellLand() ? "/pictures-own.bin" : "/pictures-newyork.bin");
  }
  static bool read(const std::string &f, std::string &s) {
    bool plain = false;
    long long size = 0;
    if (f.empty() || !disk::find(f, plain, size) || !plain || size <= 0 || size > MOST) return false;
    FILE *q = disk::read(f);
    if (!q) return false;
    s.resize((size_t)size);
    const bool all = fread(&s[0], 1, s.size(), q) == s.size();
    fclose(q);
    return all;
  }
  static uint32_t crc(const std::string &s) { return crc32((const uint8_t *)s.data(), s.size()); }
  // Everything that decides how the pictures look, but for the names in some: see Sheet::add. 0: nobody can tell, so nothing is kept.
  static uint32_t print() {
    std::string s;
    if (!read(disk::program(), s)) return 0;
    std::string all = fmt("%08x %d %d ", crc(s), (int)cityDef().look, (int)cellLand());
    for (const char *font : {F_COND, F_HELV, F_MARK, F_IMPACT, F_FUTURA, F_COPPER, F_BRUSH, F_ROCK, F_CHALK, F_VCR}) {  // another one may have been installed
      CFStringRef name = CFStringCreateWithCString(nullptr, font, kCFStringEncodingUTF8);
      CTFontRef f = CTFontCreateWithName(name, 200, nullptr);
      all += fmt("|%.3f", CTFontGetCapHeight(f));
      for (const char *c = "AGMRaegs258&"; *c; c++) {
        const UniChar u = (UniChar)*c;
        CGGlyph g = 0;
        CGRect b;
        CGSize wide;
        CTFontGetGlyphsForCharacters(f, &u, &g, 1);
        CTFontGetBoundingRectsForGlyphs(f, kCTFontOrientationHorizontal, &g, &b, 1);
        CTFontGetAdvancesForGlyphs(f, kCTFontOrientationHorizontal, &g, &wide, 1);
        all += fmt(" %.3f %.3f %.3f", wide.width, b.size.width, b.size.height);
      }
      CFRelease(f), CFRelease(name);
    }
    return std::max(1u, crc(all));
  }
  static void load(Atlas &a) {
    key = dir.empty() ? 0 : print();
    std::string s;
    if (key && read(file(), s)) take(a, s);
  }
  // False, and nothing has changed, if it is not of this start or if anything in it is wrong.
  static bool take(Atlas &a, const std::string &s) {
    Head h;
    if (s.size() < sizeof h) return false;
    memcpy(&h, s.data(), sizeof h);
    if (memcmp(h.word, WORD, 8) || h.key != key || !h.spots || h.spots > SPOTS || !h.pages || h.pages > PAGES) return false;
    const size_t spots = h.spots * sizeof(Atlas::Spot), rest = spots + h.pages * 8;
    if (s.size() < sizeof h + rest || crc32((const uint8_t *)s.data() + sizeof h, rest) != h.sum) return false;
    std::vector<uint32_t> size(h.pages * 2);
    memcpy(size.data(), s.data() + sizeof h + spots, size.size() * 4);
    std::vector<size_t> at{sizeof h + rest};
    for (size_t k = 0; k < h.pages; k++) at.push_back(at.back() + size[k * 2]);
    if (at.back() != s.size()) return false;
    std::vector<uint8_t *> page(h.pages);
    std::atomic<bool> ok{true};
    World::parallel((int)h.pages, [&](int k) {
      const uint8_t *q = (const uint8_t *)s.data() + at[(size_t)k];
      if (crc32(q, size[(size_t)k * 2]) != size[(size_t)k * 2 + 1]) return void(ok = false);
      const Inflate o(q, size[(size_t)k * 2], Atlas::BYTES);
      if (!o.ok) return void(ok = false);
      page[(size_t)k] = (uint8_t *)takePages(Atlas::BYTES);
      memcpy(page[(size_t)k], o.out.data(), Atlas::BYTES);
    });
    if (!ok) {
      for (uint8_t *p : page)
        if (p) givePages(p, Atlas::BYTES);
      return false;
    }
    a.stock = std::move(page);
    a.kept.resize(h.spots);
    memcpy(a.kept.data(), s.data() + sizeof h, spots);
    return true;
  }
  // Before finish(), which gives the pages away.
  static void save(const Atlas &a) {
    if (!key || a.whole()) return;
    std::vector<std::vector<uint8_t>> out(a.page.size());
    World::parallel((int)out.size(), [&](int k) { out[(size_t)k] = Deflate(a.page[(size_t)k], Atlas::BYTES).out; });
    std::string s((const char *)a.spot.data(), a.spot.size() * sizeof(Atlas::Spot));
    for (const auto &o : out) {
      const uint32_t q[2] = {(uint32_t)o.size(), crc32(o.data(), o.size())};
      s.append((const char *)q, sizeof q);
    }
    Head h;
    memcpy(h.word, WORD, 8);
    h.key = key, h.spots = (uint32_t)a.spot.size(), h.pages = (uint32_t)out.size(), h.sum = crc(s);
    s.insert(0, (const char *)&h, sizeof h);
    for (const auto &o : out) s.append((const char *)o.data(), o.size());
    write(file(), s);
  }
  // In one go: a game that starts meanwhile finds the old file or the new one. If the disk is full there is none, and the next start paints again.
  static bool write(const std::string &to, const std::string &s) {
    for (size_t i = 1; i < to.size(); i++)
      if (to[i] == '/') disk::folder(to.substr(0, i));
    const std::string tmp = to + "." + std::to_string(disk::self());
    const int f = disk::create(tmp);
    if (f < 0) return false;
    size_t n = 0;
    while (n < s.size()) {
      const intptr_t k = disk::put(f, s.data() + n, s.size() - n);
      if (k > 0)
        n += (size_t)k;
      else if (k == 0 || errno != EINTR)
        break;
    }
    if (disk::shut(f) && n == s.size() && disk::move(tmp, to)) return true;
    return disk::drop(tmp), false;
  }
};
