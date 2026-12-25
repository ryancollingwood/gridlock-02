// ============================================================================
//  4b. PACKING
//      The raw deflate format of RFC 1951, both ways, and the checksum that
//      goes with it. The land of a map is packed like this, in the program and
//      in a map file, and any zlib can read and write it too.
// ============================================================================

static uint32_t crc32(const uint8_t *p, size_t n) {  // as in zip and zlib
  static const std::array<uint32_t, 256> T = [] {
    std::array<uint32_t, 256> t{};
    for (uint32_t i = 0; i < 256; i++) {
      uint32_t c = i;
      for (int k = 0; k < 8; k++) c = c >> 1 ^ (c & 1 ? 0xedb88320u : 0);
      t[i] = c;
    }
    return t;
  }();
  uint32_t c = ~0u;
  for (size_t i = 0; i < n; i++) c = T[(c ^ p[i]) & 255] ^ c >> 8;
  return ~c;
}

// The base lengths and distances of the format, and how many extra bits follow each.
struct DeflateCodes {
  static constexpr uint16_t LEN[29] = {3, 4, 5, 6, 7, 8, 9, 10, 11, 13, 15, 17, 19, 23, 27, 31, 35, 43, 51, 59, 67, 83, 99, 115, 131, 163, 195, 227, 258};
  static constexpr uint16_t DIST[30] = {1,   2,   3,   4,   5,   7,    9,    13,   17,   25,   33,   49,   65,    97,    129,
                                        193, 257, 385, 513, 769, 1025, 1537, 2049, 3073, 4097, 6145, 8193, 12289, 16385, 24577};
  static constexpr uint8_t LEN_X[29] = {0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2, 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 0};
  static constexpr uint8_t DIST_X[30] = {0, 0, 0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6, 7, 7, 8, 8, 9, 9, 10, 10, 11, 11, 12, 12, 13, 13};
  static constexpr uint8_t ORDER[19] = {16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15};
};

// Unpacks. The data may come from anybody: ok says whether all of it made sense and gave exactly as many bytes as expected. It never makes more than that.
struct Inflate : DeflateCodes {
  std::vector<uint8_t> out;
  bool ok = false;

  Inflate(const uint8_t *q, size_t n, size_t size) : p(q), e(q + n), want(size) {
    out.reserve(std::min(size, n * 1032 + 16));  // nothing can be packed tighter than that
    ok = run() && out.size() == want;
  }

 private:
  const uint8_t *p, *e;
  size_t want;
  uint32_t acc = 0;
  int have = 0;
  bool dry = false;  // it asked for more than there is
  struct Code {
    uint16_t count[16], sym[288];
    // False when the lengths cannot belong to a code: too many short ones, or a gap. A code of a single word is allowed to have one.
    bool make(const uint8_t *len, int n) {
      uint16_t at[16] = {};
      for (uint16_t &c : count) c = 0;
      for (int i = 0; i < n; i++) count[len[i]]++;
      count[0] = 0;
      int left = 1, all = 0;
      for (int i = 1; i < 16; i++) {
        left = left * 2 - count[i];
        if (left < 0) return false;
        all += count[i];
        at[i] = (uint16_t)(at[i - 1] + count[i - 1]);
      }
      for (int i = 0; i < n; i++)
        if (len[i]) sym[at[len[i]]++] = (uint16_t)i;
      return !left || all < 2;
    }
  };
  int bits(int n) {
    while (have < n) {
      if (p == e) dry = true;
      acc |= (uint32_t)(p < e ? *p++ : 0) << have;
      have += 8;
    }
    const int v = (int)(acc & ((1u << n) - 1));
    acc >>= n;
    have -= n;
    return v;
  }
  int next(const Code &c) {  // -1: no such word
    int code = 0, first = 0, at = 0;
    for (int l = 1; l < 16; l++) {
      code |= bits(1);
      const int n = c.count[l];
      if (code - n < first) return c.sym[at + code - first];
      at += n;
      first = (first + n) << 1;
      code <<= 1;
    }
    return -1;
  }
  bool stored() {
    acc = 0;
    have = 0;
    if (e - p < 4) return false;
    const size_t k = p[0] | p[1] << 8;
    if ((k ^ 0xffff) != (size_t)(p[2] | p[3] << 8)) return false;
    p += 4;
    if (k > (size_t)(e - p) || k > want - out.size()) return false;
    out.insert(out.end(), p, p + k);
    p += k;
    return true;
  }
  bool codes(int kind, Code &lit, Code &dist) {
    uint8_t len[320] = {};
    int nl = 288, nd = 30;
    if (kind == 1) {
      for (int i = 0; i < 288; i++) len[i] = i < 144 ? 8 : i < 256 ? 9 : i < 280 ? 7 : 8;
      for (int i = 0; i < 32; i++) len[288 + i] = 5;
      nd = 32;
    } else {
      nl = bits(5) + 257;
      nd = bits(5) + 1;
      if (nl > 286 || nd > 30) return false;
      const int nc = bits(4) + 4;
      uint8_t cl[19] = {};
      for (int i = 0; i < nc; i++) cl[ORDER[i]] = (uint8_t)bits(3);
      Code c;
      if (!c.make(cl, 19)) return false;
      for (int i = 0; i < nl + nd;) {
        const int s = next(c);
        if (s < 0 || dry || (s == 16 && !i)) return false;
        if (s < 16) {
          len[i++] = (uint8_t)s;
          continue;
        }
        const uint8_t v = s == 16 ? len[i - 1] : 0;
        int k = s == 16 ? 3 + bits(2) : s == 17 ? 3 + bits(3) : 11 + bits(7);
        if (k > nl + nd - i) return false;
        while (k--) len[i++] = v;
      }
    }
    return lit.make(len, nl) && dist.make(len + nl, nd);
  }
  bool run() {
    for (bool last = false; !last;) {
      last = bits(1);
      const int kind = bits(2);
      if (dry || kind == 3) return false;
      if (kind == 0) {
        if (!stored()) return false;
        continue;
      }
      Code lit, dist;
      if (!codes(kind, lit, dist)) return false;
      for (;;) {
        const int s = next(lit);
        if (s < 0 || s > 285 || dry) return false;
        if (s == 256) break;
        if (s < 256) {
          if (out.size() == want) return false;
          out.push_back((uint8_t)s);
          continue;
        }
        const int n = LEN[s - 257] + bits(LEN_X[s - 257]), d = next(dist);
        if (d < 0 || d > 29) return false;
        const size_t back = DIST[d] + (size_t)bits(DIST_X[d]);
        if (dry || back > out.size() || (size_t)n > want - out.size()) return false;
        for (int k = 0; k < n; k++) out.push_back(out[out.size() - back]);
      }
    }
    return true;
  }
};

// Packs. What was there before is found through the last places with the same three bytes, and each block has codes of its own.
struct Deflate : DeflateCodes {
  std::vector<uint8_t> out;

  Deflate(const uint8_t *q, size_t n) : p(q), size(n) {
    static const int HASH = 1 << 15, WINDOW = 1 << 15, TRIES = 48;
    std::vector<int64_t> head(HASH, -1), prev(WINDOW, -1);
    auto put = [&](size_t i) {
      if (i + 3 > size) return;
      const uint32_t h = (uint32_t)(p[i] | p[i + 1] << 8 | p[i + 2] << 16) * 2654435761u >> 17;
      prev[i % WINDOW] = head[h];
      head[h] = (int64_t)i;
    };
    auto find = [&](size_t i, int &dist) {
      int best = 2;
      if (i + 3 > size) return best;
      const int most = (int)std::min(size - i, (size_t)258);
      int64_t at = head[(uint32_t)(p[i] | p[i + 1] << 8 | p[i + 2] << 16) * 2654435761u >> 17];
      for (int k = 0; k < TRIES && at >= 0 && (int64_t)i - at <= WINDOW; k++) {
        const uint8_t *a = p + at, *b = p + i;
        if (best == most) break;
        if (a[best] == b[best]) {
          int l = 0;
          while (l < most && a[l] == b[l]) l++;
          if (l > best) best = l, dist = (int)((int64_t)i - at);
        }
        const int64_t was = prev[(size_t)at % WINDOW];
        if (was >= at) break;  // that place has been used again since
        at = was;
      }
      return best;
    };
    std::vector<uint32_t> word;  // a byte, or 1 << 31 | length << 16 | distance - 1
    for (size_t i = 0; i < size;) {
      int d = 0, n = find(i, d);
      put(i);
      if (n > 2 && n < 64 && i + 1 < size) {  // is there a longer one if it begins a byte later?
        int d2 = 0;
        if (find(i + 1, d2) > n) n = 2;
      }
      if (n > 2) {
        word.push_back(1u << 31 | (uint32_t)n << 16 | (uint32_t)(d - 1));
        for (int k = 1; k < n; k++) put(i + (size_t)k);
        i += (size_t)n;
      } else
        word.push_back(p[i++]);
      if (word.size() == 1 << 15) block(word, i == size), word.clear();
    }
    if (!word.empty() || !size) block(word, true);
    if (have) out.push_back((uint8_t)acc);
  }

 private:
  const uint8_t *p;
  size_t size;
  uint32_t acc = 0;
  int have = 0;
  void bits(uint32_t v, int n) {
    acc |= v << have;
    have += n;
    while (have >= 8) {
      out.push_back((uint8_t)acc);
      acc >>= 8;
      have -= 8;
    }
  }
  struct Code {
    std::vector<uint8_t> len;
    std::vector<uint16_t> word;
    Code(std::vector<uint32_t> many, int most) : len(many.size(), 0), word(many.size(), 0) {
      const int n = (int)many.size();
      for (int i = 0, k = (int)(n - std::count(many.begin(), many.end(), 0u)); k < 2; i++)  // two words at least, or the code would have a gap
        if (!many[(size_t)i]) many[(size_t)i] = 1, k++;
      for (;; std::transform(many.begin(), many.end(), many.begin(), [](uint32_t v) { return v ? v / 2 + 1 : 0; })) {  // flatter until none is too long
        std::vector<std::pair<uint64_t, int>> h;
        std::vector<int> up((size_t)n * 2, -1);
        for (int i = 0; i < n; i++)
          if (many[(size_t)i]) h.push_back({many[(size_t)i], i});
        const auto later = std::greater<std::pair<uint64_t, int>>();
        std::make_heap(h.begin(), h.end(), later);
        auto pop = [&] {
          std::pop_heap(h.begin(), h.end(), later);
          const auto q = h.back();
          h.pop_back();
          return q;
        };
        for (int at = n; h.size() > 1; at++) {
          const auto a = pop(), b = pop();
          up[(size_t)a.second] = up[(size_t)b.second] = at;
          h.push_back({a.first + b.first, at});
          std::push_heap(h.begin(), h.end(), later);
        }
        int longest = 0;
        for (int i = 0; i < n; i++) {
          int l = 0;
          if (many[(size_t)i])
            for (int k = up[(size_t)i]; k >= 0; k = up[(size_t)k]) l++;
          longest = std::max(longest, l);
          len[(size_t)i] = (uint8_t)std::min(l, 255);
        }
        if (longest <= most) break;
      }
      uint32_t code = 0;
      for (int l = 1; l <= most; l++, code <<= 1)
        for (int i = 0; i < n; i++)
          if (len[(size_t)i] == l) {
            for (int b = 0; b < l; b++) word[(size_t)i] = (uint16_t)(word[(size_t)i] | (code >> b & 1) << (l - 1 - b));  // sent from its highest bit on
            code++;
          }
    }
  };
  void put(const Code &c, int i) { bits(c.word[(size_t)i], c.len[(size_t)i]); }
  template <size_t N>
  static int step(const uint16_t (&t)[N], int v) { return (int)(std::upper_bound(t, t + N, v) - t) - 1; }
  void block(const std::vector<uint32_t> &w, bool last) {
    std::vector<uint32_t> nl(286, 0), nd(30, 0), nc(19, 0);
    for (uint32_t v : w)
      if (v >> 31)
        nl[(size_t)(257 + step(LEN, (int)(v >> 16 & 511)))]++, nd[(size_t)step(DIST, (int)(v & 0xffff) + 1)]++;
      else
        nl[v]++;
    nl[256]++;
    const Code lit(nl, 15), dist(nd, 15);
    std::vector<uint8_t> all(lit.len);
    all.insert(all.end(), dist.len.begin(), dist.len.end());
    struct Run {
      int sym, extra, n;
    };
    std::vector<Run> run;  // the lengths of both codes, with repeats
    for (size_t i = 0; i < all.size();) {
      size_t n = 1;
      while (i + n < all.size() && all[i + n] == all[i]) n++;
      if (!all[i] && n >= 3) {
        n = std::min(n, (size_t)138);
        run.push_back(n < 11 ? Run{17, (int)n - 3, 3} : Run{18, (int)n - 11, 7});
      } else if (n >= 4) {
        n = std::min(n, (size_t)7);
        run.push_back({all[i], 0, 0});
        run.push_back({16, (int)n - 4, 2});
      } else
        n = 1, run.push_back({all[i], 0, 0});
      i += n;
    }
    for (const Run &r : run) nc[(size_t)r.sym]++;
    const Code c(nc, 7);
    bits(last, 1);
    bits(2, 2);
    bits(286 - 257, 5);
    bits(30 - 1, 5);
    bits(19 - 4, 4);
    for (int i : ORDER) bits(c.len[(size_t)i], 3);
    for (const Run &r : run) put(c, r.sym), bits((uint32_t)r.extra, r.n);
    for (uint32_t v : w)
      if (v >> 31) {
        const int n = (int)(v >> 16 & 511), d = (int)(v & 0xffff) + 1, a = step(LEN, n), b = step(DIST, d);
        put(lit, 257 + a);
        bits((uint32_t)(n - LEN[a]), LEN_X[a]);
        put(dist, b);
        bits((uint32_t)(d - DIST[b]), DIST_X[b]);
      } else
        put(lit, (int)v);
    put(lit, 256);
  }
};
