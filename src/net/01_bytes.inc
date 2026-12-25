// ---- numbers as bytes ----
// Lowest byte first, whatever the computer does. Both classes have the same functions, so that one list of fields serves to write and to read.
struct Writer {
  static const bool READS = false;
  std::vector<uint8_t> b;
  bool bad = false;
  void put(uint64_t v, int n) {
    for (int i = 0; i < n; i++) b.push_back((uint8_t)(v >> 8 * i));
  }
  template <class T>
  void whole(T &v, int bytes, int64_t = 0, int64_t = 0) {
    put((uint64_t)(int64_t)v, bytes);
  }
  void flag(bool &v) { b.push_back(v); }
  void real(float &v) {
    uint32_t q;
    float f = std::isfinite(v) ? v : 0;
    memcpy(&q, &f, 4);
    put(q, 4);
  }
  static uint32_t steps(float v, float lo, float hi, float top) {  // NaN is lo
    return v > lo ? v < hi ? (uint32_t)((v - lo) / (hi - lo) * top + .5f) : (uint32_t)top : 0;
  }
  void num(float &v, float lo, float hi) { put(steps(v, lo, hi, 65534), 2); }  // an even number of steps: the middle, mostly 0, is exact
  void small(float &v, float lo, float hi) { put(steps(v, lo, hi, 254), 1); }
  void text(std::string &s, size_t most) {
    const size_t n = std::min(s.size(), std::min(most, (size_t)65535));
    put(n, 2);
    b.insert(b.end(), s.begin(), s.begin() + (long)n);
  }
  void raw(std::string &s, size_t most) { text(s, most); }
};
struct Reader {
  static const bool READS = true;
  const uint8_t *p, *e;
  bool bad = false;
  Reader(const void *d, size_t n) : p((const uint8_t *)d), e(p + n) {}
  size_t left() const { return (size_t)(e - p); }
  uint64_t get(int n) {
    if (left() < (size_t)n) {
      bad = true;
      p = e;
      return 0;
    }
    uint64_t v = 0;
    for (int i = 0; i < n; i++) v |= (uint64_t)*p++ << 8 * i;
    return v;
  }
  // Signed or not as T is. With lo < hi everything outside is an error.
  template <class T>
  void whole(T &v, int bytes, int64_t lo = 0, int64_t hi = 0) {
    uint64_t u = get(bytes);
    if (std::is_signed<T>::value && bytes < 8 && u >> (8 * bytes - 1)) u |= ~0ull << 8 * bytes;
    const int64_t q = (int64_t)u;
    if (lo < hi && (q < lo || q > hi)) {
      bad = true;
      v = (T)lo;
    } else
      v = (T)u;
  }
  void flag(bool &v) { v = get(1) & 1; }
  void real(float &v) {
    const uint32_t q = (uint32_t)get(4);
    memcpy(&v, &q, 4);
    if (!(fabsf(v) < 1e7f)) bad = true, v = 0;
  }
  void num(float &v, float lo, float hi) { v = lo + (hi - lo) * (std::min((float)get(2), 65534.f) / 65534); }
  void small(float &v, float lo, float hi) { v = lo + (hi - lo) * (std::min((float)get(1), 254.f) / 254); }
  void raw(std::string &s, size_t most) {  // bytes as they are
    const size_t n = (size_t)get(2);
    if (n > most || n > left()) {
      bad = true;
      p = e;
      s.clear();
      return;
    }
    s.assign((const char *)p, n);
    p += n;
  }
  void text(std::string &s, size_t most) {
    raw(s, most);
    for (char &c : s)
      if ((uint8_t)c < 32 || (uint8_t)c > 126) c = '?';  // the game's lettering has nothing else
  }
};

// ---- what many things have ----
template <class IO>
static void place(IO &io, vec3 &v) {  // to the millimetre, up to eight kilometres off
  for (float *f : {&v.x, &v.y, &v.z}) {
    int32_t q = IO::READS ? 0 : (int32_t)lrintf(clampf(std::isfinite(*f) ? *f : 0, -8191, 8191) * 1024);
    io.whole(q, 3);
    if (IO::READS) *f = q / 1024.f;
  }
}
template <class IO>
static void beside(IO &io, vec3 &v, vec3 o) {  // within 31 m of o
  for (int i = 0; i < 3; i++) {
    float &f = i == 0 ? v.x : i == 1 ? v.y : v.z;
    const float c = i == 0 ? o.x : i == 1 ? o.y : o.z;
    int16_t q = IO::READS ? 0 : (int16_t)lrintf(clampf(std::isfinite(f - c) ? f - c : 0, -31, 31) * 1024);
    io.whole(q, 2);
    if (IO::READS) f = c + q / 1024.f;
  }
}
template <class IO>
static void arrow(IO &io, vec3 &v, float most) {
  io.num(v.x, -most, most);
  io.num(v.y, -most, most);
  io.num(v.z, -most, most);
}
template <class IO>
static void angle(IO &io, float &a) {
  float w = IO::READS ? 0 : std::isfinite(a) ? wrapPi(a) : 0;
  io.num(w, -PI, PI);
  if (IO::READS) a = w;
}
template <class IO>
static void turned(IO &io, quat &q) {
  for (float *f : {&q.x, &q.y, &q.z, &q.w}) io.num(*f, -1, 1);
  if (IO::READS) {
    const float l = sqrtf(q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w);
    if (l < .5f)
      q = quat();
    else
      q.x /= l, q.y /= l, q.z /= l, q.w /= l;
  }
}
template <class IO>
static void colour(IO &io, vec3 &c) {
  for (float *f : {&c.x, &c.y, &c.z}) io.num(*f, 0, 4);
}
// Numbers that are nearly always 0: a bit for each, then those that are not.
template <class IO>
static void rare(IO &io, std::initializer_list<float *> l, float most) {
  uint16_t has = 0;
  int i = 0;
  if (!IO::READS)
    for (const float *f : l) has |= (uint16_t)((*f != 0) << i++);
  io.whole(has, 2);
  i = 0;
  for (float *f : l)
    if (has >> i++ & 1)
      io.num(*f, -most, most);
    else if (IO::READS)
      *f = 0;
}
