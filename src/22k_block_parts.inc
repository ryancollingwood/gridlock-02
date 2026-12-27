// ============================================================================
//  22k. PARTS OUT OF BLOCKS IN THE HAND
//      A BlockPart (city/05k_block_parts.inc) that follows the cross until it
//      is put down, the files of those that are kept for other maps, and the
//      way from one leftover of a conversion to the next. MapTool has the
//      tools for it, the editor the keys.
// ============================================================================
// ---- parts for all maps ----
// A small file for each, beside the objects. Anybody may have written it: it is read as strictly as a map, and refused as a whole.
struct PartFiles {
  struct Kept {
    std::string name;
    BlockPart part;
  };
  std::vector<Kept> all;
  int version = 0, bad = 0;  // bad: files that are damaged
  static std::string folder() { return saves.dir.empty() ? "" : saves.dir + "/parts"; }
  static std::string file(const std::string &name) {
    std::string s;
    for (char c : name) s += isalnum((unsigned char)c) ? (char)tolower((unsigned char)c) : '-';
    return s + ".part";
  }
  static bool named(const std::string &s) {
    return !s.empty() && s.size() <= 32 && s[0] != ' ' &&
           std::all_of(s.begin(), s.end(), [](char c) { return isupper((unsigned char)c) || isdigit((unsigned char)c) || strchr(" '-.,!&", c); });
  }
  static std::string write(const std::string &name, const BlockPart &p) {
    const std::string all = "name " + name + "\n" + p.zip();
    return fmt("gridlock-part 1 %08x\n", (unsigned)crc32((const uint8_t *)all.data(), all.size())) + all;
  }
  static bool read(const std::string &s, Kept &to, std::string &why) {
    auto no = [&](const char *t) { return why = t, false; };
    const size_t a = s.find('\n');
    if (a == std::string::npos || s.compare(0, 16, "gridlock-part 1 ")) return no("this is no part");
    if (s.substr(16, a - 16) != fmt("%08x", (unsigned)crc32((const uint8_t *)s.data() + a + 1, s.size() - a - 1))) return no("it is damaged");
    const size_t b = s.find('\n', a + 1);
    if (b == std::string::npos || s.compare(a + 1, 5, "name ")) return no("it has no name");
    Kept k;
    k.name = s.substr(a + 6, b - a - 6);
    if (!named(k.name)) return no("it has no name");
    if (!BlockPart::unzip(s.substr(b + 1), k.part)) return no("the blocks are damaged");
    to = std::move(k);
    return true;
  }
  void look() {
    all.clear(), bad = 0, version++;
    if (folder().empty()) return;
    for (const std::string &f : disk::list(folder())) {
      if (f.size() < 6 || f.compare(f.size() - 5, 5, ".part") || f[0] == '.' || all.size() >= 200) continue;
      std::string s, why;
      Kept k;
      if (readFile(folder() + "/" + f, BlockPart::ZIP + 256, s) && read(s, k, why))
        all.push_back(std::move(k));
      else
        bad++;
    }
    std::sort(all.begin(), all.end(), [](const Kept &a, const Kept &b) { return a.name < b.name; });
  }
  // Returns why it was not kept, or nullptr. What has that file already stays as it is.
  const char *keep(const std::string &name, const BlockPart &p) {
    if (folder().empty()) return "there is no folder for it";
    if (!named(name)) return "it needs a name";
    bool plain = false;
    long long size = 0;
    if (disk::find(folder() + "/" + file(name), plain, size)) return "there is a part of that name already";
    if (all.size() >= 200) return "there are 200 parts already";
    if (p.zip().size() > (size_t)BlockPart::ZIP) return "it is too large to be kept";
    if (!Saves::write(folder(), file(name), write(name, p))) return "it cannot be written to the disk";
    look();
    return nullptr;
  }
  std::string fresh() const {
    for (int n = 1;; n++) {
      const std::string s = fmt("PART %d", n);
      if (std::none_of(all.begin(), all.end(), [&](const Kept &k) { return file(k.name) == file(s); })) return s;
    }
  }
};
static PartFiles partFiles;

// ---- in the hand ----
struct PartHand {
  bool on = false;
  int kept = -1;       // which of partFiles, or -1: it came from this map
  MapStep from;        // where it was taken: what a COPY begins with
  BlockPart part, now;  // as it was taken; and turned
  BlockPart::Origin at{0, 0, 0};
  int sum = 0, turn = 0, times = 1;
  int way = 0, gap = 0, up = 0;  // way: 0 to 3 east, south, west, north, 4 up; gap: metres between two; up: half metres above the cross
  bool mirror = false, pieces = false, set = false;
  BlockPart::Put setAt;
  std::vector<std::pair<vec3, vec3>> edge;  // of `now`, counted from its corner
  int gave = -1;                            // sum of the part that everybody has already

  static const char *wayName(int i) {
    static const char *N[5] = {"East", "South", "West", "North", "Up"};
    return N[i];
  }
  void hold(BlockPart p) {
    on = true, part = std::move(p), sum = part.sum(), turn = 0, times = 1, gap = 0, up = 0, mirror = pieces = set = false;
    turned();
  }
  // The keys. which: 0 how many, 1 how far apart, 2 which way, 3 how high.
  void change(int which, int d, bool much) {
    if (which == 0) times = std::max(1, std::min(times + d, (int)BlockPart::Put::TIMES));
    if (which == 1) gap = std::max(0, std::min(gap + d * (much ? 5 : 1), 100));
    if (which == 2) way = (way + d + 5) % 5;
    if (which == 3) up = std::max(-200, std::min(up + d * (much ? 4 : 1), 400)), setAt.lo += set ? d * (much ? 4 : 1) : 0;
  }
  void spin(int d) {  // it turns about its middle, also when it stays where it is
    const int w = now.w, h = now.d;
    turn = (turn + d + 4) & 3, turned();
    setAt.x += w / 2 - now.w / 2, setAt.z += h / 2 - now.d / 2;
  }
  void flip() { turn = (4 - turn) & 3, mirror = !mirror, turned(); }  // always along x, however it is turned
  void drop() { on = set = false; }
  void turned() {
    now = part.turned(turn, mirror);
    std::vector<int> top((size_t)now.w * now.d, 0), low((size_t)now.w * now.d, 0);
    for (const Structure::Cut &c : now.col) {
      size_t e = 0;
      for (size_t k = 0; k < c.n.size(); k++)
        for (int n = c.n[k]; n > 0; n--, e++) {
          low[k] = top[k] ? std::min(low[k], (int)c.run[e].a) : c.run[e].a;
          top[k] = std::max(top[k], (int)c.run[e].b);
        }
    }
    auto T = [&](int i, int j) { return i < 0 || j < 0 || i >= now.w || j >= now.d ? 0 : top[(size_t)j * now.w + i]; };
    auto L = [&](int i, int j) { return i < 0 || j < 0 || i >= now.w || j >= now.d ? 0 : low[(size_t)j * now.w + i]; };
    // Lines where a cell stands higher than the next by a storey or more, and where it ends. Of what goes on straight ahead one line is enough. Of something
    // large only the higher steps, or there would be too many to be drawn.
    for (int step : {6, 30, 1 << 20}) {
      edge.clear(), outline(step, T, L);
      if (edge.size() < 2500) break;
    }
  }
  template <class F, class G>
  void outline(int step, F &&T, G &&L) {
    for (int z = 0; z < 2; z++)
      for (int line = 0; line <= (z ? now.w : now.d); line++) {
        int from = 0, a = 0, b = 0;
        const int n = z ? now.d : now.w;
        for (int k = 0; k <= n; k++) {
          int hi = 0, lo = 0;
          if (k < n) {
            const int p = z ? T(line - 1, k) : T(k, line - 1), q = z ? T(line, k) : T(k, line);
            if (abs(p - q) >= step || !p != !q) hi = std::max(p, q);
            if (!p != !q) lo = 1 + (p ? z ? L(line - 1, k) : L(k, line - 1) : z ? L(line, k) : L(k, line));
          }
          if (hi == a && lo == b) continue;
          auto put = [&](float y) {
            auto at_ = [&](int along) { return z ? vec3{(float)line, y, (float)along} : vec3{(float)along, y, (float)line}; };
            edge.push_back({at_(from), at_(k)});
          };
          if (a) put(a * .5f);
          if (b) put((b - 1) * .5f);
          from = k, a = hi, b = lo;
        }
      }
  }
  // Where it comes. ground: the cross points to the ground, so that what was below the ground gets below it again; on something else it stands on top.
  BlockPart::Put place(vec3 p, bool ground) const {
    if (set) return with(setAt);
    const CellMap &m = cellMap();
    const int i = m.cx(p.x), j = m.cz(p.z), h = ground && m.on(i, j) ? BlockPart::ground(m, i, j) : (int)floorf((p.y - m.Y0) * 2 + .02f);
    BlockPart::Put q;
    q.x = i - now.w / 2, q.z = j - now.d / 2, q.lo = h - (ground ? now.foot : 0) + up;
    return with(q);
  }
  BlockPart::Put with(BlockPart::Put q) const {
    q.turn = turn, q.mirror = mirror, q.pieces = pieces, q.times = times;
    q.dx = q.dz = q.dy = 0;
    if (times > 1) {
      if (way == 4) q.dy = now.high() + gap * 2;
      else (way & 1 ? q.dz : q.dx) = (way < 2 ? 1 : -1) * ((way & 1 ? now.d : now.w) + gap);
    }
    return q;
  }
  bool moves() const { return kept < 0 && times == 1 && !pieces; }
  static BlockPart::Put alone(BlockPart::Put q) { return q.pieces = false, q.times = 1, q.dx = q.dz = q.dy = 0, q; }
  // The part itself, for a PUT: in pieces that go into a message each.
  std::vector<MapStep> give() const {
    const std::string s = part.zip();
    const int n = (int)((s.size() + MapStep::BYTES - 1) / MapStep::BYTES);
    std::vector<MapStep> o;
    for (int i = 0; i < n; i++) {
      MapStep q;
      q.what = MapStep::GIVE, q.id = i | n << 10, q.bytes = s.substr((size_t)i * MapStep::BYTES, MapStep::BYTES);
      o.push_back(std::move(q));
    }
    return o;
  }
  MapStep step(int what, const BlockPart::Put &q) const {
    MapStep s;
    if (what != MapStep::PUT) s = from;
    s.what = what;
    s.put(sum, q);
    return s;
  }
  // What would come of it, worked out again only when it is somewhere else or the map has changed.
  struct Tally {
    size_t blocks = 0;
    const char *no = nullptr, *spared = nullptr, *stay = nullptr;  // no: why it cannot be copied there; stay: why it cannot be moved there
  };
  mutable Tally tally_;
  mutable BlockPart::Put tallyOf;
  mutable int tallyAt = -1, tallySum = -1;
  const Tally &tally(const BlockPart::Put &q) const {
    if (tallyAt == mapRoom.version && tallySum == sum && tallyOf == q) return tally_;
    tallyAt = mapRoom.version, tallySum = sum, tallyOf = q;
    const Shaping k(const_cast<CellMap &>(cellMap()));
    const Blocks::Plan p = BlockPart::plan(k, now, q, nullptr, {0, 0, 0});
    tally_ = {p.blocks, p.no, p.spared, p.no};
    if (p.no && moves()) tally_.stay = BlockPart::plan(k, now, alone(q), &part, at).no;  // it may be only itself that is in the way
    return tally_;
  }
  template <class F>
  void lines(const BlockPart::Put &q, F &&f) const {
    const CellMap &m = cellMap();
    const float h = now.high() * .5f;
    for (int n = 0; n < q.times; n++) {
      const vec3 o{(float)(m.X0 + q.x + n * q.dx), m.Y0 + (q.lo + n * q.dy) * .5f, (float)(m.Z0 + q.z + n * q.dz)};
      if (!n)
        for (const auto &e : edge) f(o + e.first, o + e.second, false);
      const vec3 c[4] = {{0, 0, 0}, {(float)now.w, 0, 0}, {(float)now.w, 0, (float)now.d}, {0, 0, (float)now.d}};
      const vec3 top{0, h, 0};
      for (int i = 0; i < 4; i++) {
        const vec3 a = o + c[i], b = o + c[(i + 1) % 4];
        f(a, b, true), f(a + top, b + top, true), f(a, a + top, true);
      }
    }
  }
};

// ---- what a conversion leaves ----
struct LooseList {
  std::vector<LooseBlocks> all;  // the nearest first, from where he was when he began
  int version = -1, now = 0;
  vec3 from;
  void begin(vec3 eye) { version = -1, now = 0, from = eye; }
  void look() {
    if (version == mapRoom.version) return;
    version = mapRoom.version;
    all = LooseBlocks::all(cellMap());
    std::stable_sort(all.begin(), all.end(), [&](const LooseBlocks &a, const LooseBlocks &b) { return len2(a.at - from) < len2(b.at - from); });
    now = std::max(0, std::min(now, (int)all.size() - 1));
  }
  bool point(const Blocks::Spot &s) {  // the one that has that block
    const CellMap &m = cellMap();
    for (size_t i = 0; i < all.size(); i++)
      for (const BlockPart::Bit &b : BlockPart::bits(m, all[i].run))
        if (b.i == s.i && b.j == s.j && s.lo >= b.r.a && s.lo < b.r.b) return now = (int)i, true;
    return false;
  }
  void next(int d) {
    if (!all.empty()) now = (now + d + (int)all.size()) % (int)all.size();
  }
  const LooseBlocks *it() const { return all.empty() ? nullptr : &all[(size_t)now]; }
  static MapStep step(const LooseBlocks &q) {
    MapStep s;
    s.what = MapStep::LOOSE, s.id = std::max(0, (int)floorf((q.at.y - cellMap().Y0) * 2)), s.p = {{q.at.x, q.at.z}};
    return s;
  }
  static vec3 middle(const LooseBlocks &q) {
    const CellMap &m = cellMap();
    return {m.X0 + (q.r.i0 + q.r.i1 + 1) * .5f, m.Y0 + (q.a + q.b) * .25f, m.Z0 + (q.r.j0 + q.r.j1 + 1) * .5f};
  }
  // From where it can be seen. The blocks are asked and not the picture, which is not there yet so far away.
  static vec3 seenFrom(const LooseBlocks &q) {
    const CellMap &m = cellMap();
    const vec3 c = middle(q);
    const float far = clampf(std::max({q.r.i1 - q.r.i0, q.r.j1 - q.r.j0, (q.b - q.a) / 2}) * 1.6f + 8, 9, 60);
    vec3 best = c + vec3{-far, far * .5f, 0};
    float most = -1;
    for (int n = 0; n < 24; n++) {
      const vec3 d = norm(yawDir(n * TAU / 12) + vec3{0, n < 12 ? .45f : 1.1f, 0});
      float free = 0;
      for (float t = 1; t <= far; t += .5f) {
        const vec3 p = c + d * t;
        const int i = m.cx(p.x), j = m.cz(p.z);
        const bool own = i >= q.r.i0 && i <= q.r.i1 && j >= q.r.j0 && j <= q.r.j1;
        if (!m.on(i, j) || (!own && BlockHole::at(m, i, j, (int)floorf((p.y - m.Y0) * 2)) >= 0)) break;
        free = t;
      }
      if (free > most) most = free, best = c + d * std::max(3.f, free - .5f);
    }
    return best;
  }
};
