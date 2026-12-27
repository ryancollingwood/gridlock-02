// ---- painted pictures that are kept for the next start: 47a_picture_cache.inc --------------------------------
// Whatever is in the file, the pages have to come out as if everything had been painted. A few pictures of its own stand for those of the game: each start of
// the game can paint only once. For the real ones see PICTURES in harness.cpp.
struct PictureTest {
  std::string file;
  static const int MANY = 60;
  // other: a picture that has another size this time, or -1.
  static void paint(Atlas &a, int seed, int many = MANY, int other = -1) {
    Rng r(seed);
    a.begin();
    for (int i = 0; i < many; i++) {
      const int w = 200 + r.i(1500), h = 60 + r.i(300);
      const unsigned c = (unsigned)r.i(0xffffff);
      a.add(w + (i == other ? 17 : 0), h, [&](Paint &p) {
        p.fill(c, 0, 0, p.w, p.h, .7f), p.disc(~c & 0xffffff, p.w * .5f, p.h * .5f, p.h * .4f);
        p.text("PICKLES", F_IMPACT, p.h * .6f, p.w * .5f, p.h * .5f, 0xffffff, p.w, 0, c, 5);
      });
    }
    if (!a.kept.empty() && !a.whole()) a.forget();  // as finish() does it
  }
  static void drop(Atlas &a) {
    for (CGContextRef g : a.ctx) CGContextRelease(g);
    for (uint8_t *p : a.page) givePages(p, Atlas::BYTES);
    a = Atlas();
  }
  static std::vector<uint32_t> sums(const Atlas &a) {
    std::vector<uint32_t> o;
    for (const uint8_t *p : a.page) o.push_back(crc32(p, Atlas::BYTES));
    return o;
  }
  // Like a start with that file. It has to look like `good`, with so many pictures painted, or any number for -1.
  void start(const std::string &what, const std::string &in, const std::vector<uint32_t> &good, int painted, int many = MANY, int other = -1) {
    check(PictureCache::write(file, in), what + ": the file is there");
    Atlas a;
    PictureCache::load(a);
    paint(a, 5, many, other);
    check(sums(a) == good, what + ": all pictures are right");
    check(painted < 0 || a.painted == painted, what + fmt(": %d are painted, not %d", a.painted, painted));
    PictureCache::save(a);
    drop(a);
    PictureCache::load(a);
    paint(a, 5, many, other);
    check(a.painted == 0 && sums(a) == good, what + ": and none at the next start");
    drop(a);
  }
};
static void testPictures(int seed) {
  PictureTest T;
  const std::string dir = testFolder();
  PictureCache::dir = dir;
  T.file = PictureCache::file();
  check(!disk::cache().empty() && disk::cache().find(disk::games()) == std::string::npos, "they do not lie among the saved games");
  Atlas a;
  PictureCache::load(a);
  check(PictureCache::key != 0, "the program knows itself");
  check(a.kept.empty(), "at first there is nothing");
  PictureTest::paint(a, 5);
  const std::vector<uint32_t> good = PictureTest::sums(a);
  check(a.painted == PictureTest::MANY && good.size() > 1, "everything is painted, on more than one page");
  PictureCache::save(a);
  PictureTest::drop(a);
  std::string s;
  check(PictureCache::read(T.file, s), "then there is a file");
  printf("%d pages, %d KB\n", (int)good.size(), (int)s.size() / 1024);
  T.start("the same", s, good, 0);

  Rng r(seed);
  const size_t head = sizeof(PictureCache::Head) + PictureTest::MANY * sizeof(Atlas::Spot);
  for (int i = 0; i < 12; i++) {
    std::string bad = s;
    bad[i < 6 ? (size_t)r.i((int)head) : (size_t)r.i((int)s.size())] ^= (char)(1 + r.i(255));
    T.start("a wrong byte", bad, good, PictureTest::MANY);
  }
  for (size_t n : {(size_t)0, (size_t)5, head, s.size() / 2, s.size() - 1}) T.start(fmt("only %d bytes", (int)n), s.substr(0, n), good, PictureTest::MANY);
  T.start("too long", s + "x", good, PictureTest::MANY);
  {
    PictureCache::Head h;
    memcpy(&h, s.data(), sizeof h);
    h.key++;
    std::string old = s;
    old.replace(0, sizeof h, (const char *)&h, sizeof h);
    T.start("from another program", old, good, PictureTest::MANY);
  }
  // Pictures that are not where they were: from there on everything is painted.
  for (int k : {0, 23, PictureTest::MANY - 1}) {
    PictureTest::paint(a, 5, PictureTest::MANY, k);
    const std::vector<uint32_t> want = PictureTest::sums(a);
    PictureTest::drop(a);
    T.start(fmt("picture %d is another", k), s, want, PictureTest::MANY - k, PictureTest::MANY, k);
  }
  for (int n : {1, 30, PictureTest::MANY + 40}) {
    PictureTest::paint(a, 5, n);
    const std::vector<uint32_t> want = PictureTest::sums(a);
    PictureTest::drop(a);
    T.start(fmt("%d pictures", n), s, want, std::max(0, n - PictureTest::MANY), n);
  }
  // The name of the city is in some pictures: another map finds the same file, and everything but the name comes from it.
  auto named = [&](const char *name) {
    a.begin();
    for (int i = 0; i < PictureTest::MANY; i++) {
      auto fn = [&](Paint &p) {
        p.disc(0x3070c0, 250, 110, 90), p.text(i % 20 == 7 ? name : "PICKLES", F_IMPACT, 80, 250, 110, 0xffffff, 480, .1f);
      };
      std::function<void(Paint &)> again;
      if (i % 20 == 7) again = [&](Paint &p) { a.wipe(a.cx, a.cy, 503, 229), fn(p); };
      a.add(503, 229, fn, again);
    }
  };
  std::vector<uint32_t> want[2];
  const char *const name[2] = {"MELBOURNE", "MY MAP"};
  for (int i = 0; i < 2; i++) named(name[i]), want[i] = PictureTest::sums(a), PictureTest::drop(a);
  check(want[0] != want[1], "the name can be seen");
  int start = 0;
  for (int i : {0, 1, 0, 1, 1}) {
    PictureCache::load(a);
    named(name[i]);
    check(PictureTest::sums(a) == want[i], fmt("%s: it has its own name", name[i]));
    check(a.painted == (start++ ? 0 : PictureTest::MANY), fmt("%s: %d are painted", name[i], a.painted));
    PictureCache::save(a);
    PictureTest::drop(a);
  }
  PictureCache::dir = "/dev/null/nowhere";
  PictureCache::load(a);
  PictureTest::paint(a, 5);
  PictureCache::save(a);
  check(PictureTest::sums(a) == good, "without a folder everything is painted");
  PictureTest::drop(a);
  PictureCache::dir.clear();
}
