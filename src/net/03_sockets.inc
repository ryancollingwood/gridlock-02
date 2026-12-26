// ---- sockets that never wait ----
// Loss and delay on purpose, so that tests on one computer meet what a bad connection does. Nothing by default.
struct Weather {
  float loss = 0, delay = 0;  // share of the packets, seconds each way
  double patience = 8;        // seconds without a word until a guest or the host is taken for lost. Longer only in tests under a sanitizer
  Rng r{4711};
};
static Weather gWeather;
static double netNow() { return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count(); }

struct Addr {
  sockaddr_in a{};
  Addr() { a.sin_family = AF_INET; }
  Addr(uint32_t ip, int port) : Addr() {
    a.sin_addr.s_addr = htonl(ip);
    a.sin_port = htons((uint16_t)port);
  }
  uint32_t ip() const { return ntohl(a.sin_addr.s_addr); }
  int port() const { return ntohs(a.sin_port); }
  bool operator==(const Addr &o) const { return ip() == o.ip() && port() == o.port(); }
  std::string text() const { return fmt("%u.%u.%u.%u", ip() >> 24, ip() >> 16 & 255, ip() >> 8 & 255, ip() & 255); }
  // Somebody in the same house: the ranges that are never used on the internet.
  bool home() const { return ip() >> 24 == 127 || ip() >> 24 == 10 || ip() >> 20 == 0xac1 || ip() >> 16 == 0xc0a8 || ip() >> 16 == 0xa9fe; }
  static bool parse(const std::string &s, int port, Addr &o) {  // 192.168.1.5 or 192.168.1.5:27202
    const size_t c = s.find(':');
    if (c != std::string::npos) {
      port = 0;
      if (s.size() == c + 1 || s.size() > c + 6) return false;
      for (size_t i = c + 1; i < s.size(); i++) {
        if (s[i] < '0' || s[i] > '9') return false;
        port = port * 10 + s[i] - '0';
      }
    }
    o = Addr(0, port);
    return port > 0 && port < 65536 && inet_pton(AF_INET, s.substr(0, c).c_str(), &o.a.sin_addr) == 1;
  }
};
#ifdef _WIN32
static void hangUp(int fd) { closesocket((SOCKET)fd); }
static bool quietly(int fd) {
  u_long on = 1;
  SetHandleInformation((HANDLE)(uintptr_t)(unsigned)fd, HANDLE_FLAG_INHERIT, 0);  // the game starts itself again to change cities
  return !ioctlsocket((SOCKET)fd, FIONBIO, &on);
}
// This computer's addresses, for the host to read out.
static std::vector<Addr> myAddrs() {
  std::vector<Addr> o;
  std::vector<uint64_t> room(2048);
  auto *l = (IP_ADAPTER_ADDRESSES *)room.data();
  ULONG n = (ULONG)(room.size() * 8);
  const ULONG skip = GAA_FLAG_SKIP_ANYCAST | GAA_FLAG_SKIP_MULTICAST | GAA_FLAG_SKIP_DNS_SERVER;
  ULONG e = GetAdaptersAddresses(AF_INET, skip, nullptr, l, &n);
  if (e == ERROR_BUFFER_OVERFLOW) {
    room.resize(n / 8 + 1);
    l = (IP_ADAPTER_ADDRESSES *)room.data();
    e = GetAdaptersAddresses(AF_INET, skip, nullptr, l, &n);
  }
  if (e != NO_ERROR) return o;
  for (; l; l = l->Next)
    if (l->OperStatus == IfOperStatusUp && l->IfType != IF_TYPE_SOFTWARE_LOOPBACK)
      for (auto *q = l->FirstUnicastAddress; q; q = q->Next) {
        Addr a;
        a.a = *(const sockaddr_in *)q->Address.lpSockaddr;
        if (a.ip() >> 16 != 0xa9fe) o.push_back(a);
      }
  return o;
}
#else
static void hangUp(int fd) { ::close(fd); }
static bool quietly(int fd) {
#ifdef SO_NOSIGPIPE
  const int on = 1;
  setsockopt(fd, SOL_SOCKET, SO_NOSIGPIPE, &on, sizeof on);
#endif
  fcntl(fd, F_SETFD, FD_CLOEXEC);  // the game starts itself again to change cities
  return !fcntl(fd, F_SETFL, fcntl(fd, F_GETFL) | O_NONBLOCK);
}
// This computer's addresses, for the host to read out.
static std::vector<Addr> myAddrs() {
  std::vector<Addr> o;
  ifaddrs *l = nullptr;
  if (getifaddrs(&l)) return o;
  for (ifaddrs *q = l; q; q = q->ifa_next)
    if (q->ifa_addr && q->ifa_addr->sa_family == AF_INET && !(q->ifa_flags & IFF_LOOPBACK) && q->ifa_flags & IFF_UP) {
      Addr a;
      a.a = *(const sockaddr_in *)q->ifa_addr;
      if (a.ip() >> 16 != 0xa9fe) o.push_back(a);
    }
  freeifaddrs(l);
  return o;
}
#endif

struct Udp {
  static const int MOST = 1200;  // bytes in a packet: more would be cut into pieces on the way
  int fd = -1;
  struct Late {
    double due;
    Addr from;
    std::vector<uint8_t> b;
  };
  std::deque<Late> late;
  ~Udp() { shut(); }
  bool open(int port, bool everyone = false) {  // port 0: any that is free. everyone: may call out to the whole network
    shut();
    fd = socket(AF_INET, SOCK_DGRAM, 0);
    if (fd < 0) return false;
    const int on = 1, room = 1 << 20;
    if (everyone) setsockopt(fd, SOL_SOCKET, SO_BROADCAST, &on, sizeof on);
    setsockopt(fd, SOL_SOCKET, SO_RCVBUF, &room, sizeof room);
    setsockopt(fd, SOL_SOCKET, SO_SNDBUF, &room, sizeof room);
#ifdef _WIN32
    BOOL tell = FALSE;  // else a guest who has gone makes the next recvfrom fail, whoever that is from
    DWORD none = 0;
    WSAIoctl((SOCKET)fd, SIO_UDP_CONNRESET, &tell, sizeof tell, nullptr, 0, &none, nullptr, nullptr);
#endif
    const Addr a(INADDR_ANY, port);
    if (quietly(fd) && !bind(fd, (const sockaddr *)&a.a, sizeof a.a)) return true;
    shut();
    return false;
  }
  void shut() {
    if (fd >= 0) hangUp(fd);
    fd = -1;
    late.clear();
  }
  void send(const Addr &to, const std::vector<uint8_t> &b) {
    if (fd >= 0 && b.size() <= MOST) sendto(fd, b.data(), b.size(), 0, (const sockaddr *)&to.a, sizeof to.a);
  }
  bool recv(Addr &from, std::vector<uint8_t> &b) {
    if (fd < 0) return false;
    uint8_t q[2048];
    for (int i = 0; i < 4096; i++) {
      socklen_t n = sizeof from.a;
      const ssize_t k = recvfrom(fd, q, sizeof q, 0, (sockaddr *)&from.a, &n);
      if (k < 0) break;
      if (gWeather.loss > 0 && gWeather.r.chance(gWeather.loss)) continue;
      if (gWeather.delay <= 0) {
        b.assign(q, q + k);
        return true;
      }
      late.push_back({netNow() + gWeather.delay * gWeather.r.r(.8f, 1.2f), from, {q, q + k}});
    }
    if (late.empty() || late.front().due > netNow()) return false;
    from = late.front().from;
    b = std::move(late.front().b);
    late.pop_front();
    return true;
  }
};

// Messages in order and without loss: a length of three bytes, a type, and what it says.
struct Tcp {
  static const size_t LONGEST = 1 << 16, HOARD = 8 << 20;  // of one message; of what waits to go out before the other side is given up
#ifdef MSG_NOSIGNAL
  static const int HUSH = MSG_NOSIGNAL;  // where a socket cannot be told once for all, as in quietly: else a side that has gone ends the program
#else
  static const int HUSH = 0;
#endif
  int fd = -1;
  bool lost = false, calling = false;
  Addr peer;
  size_t most = LONGEST;  // the longest message taken from the other side
  std::vector<uint8_t> in, out;
  size_t inAt = 0, outAt = 0;
  std::deque<std::pair<double, std::vector<uint8_t>>> late;
  Tcp() = default;
  Tcp(const Tcp &) = delete;
  ~Tcp() { shut(); }
  void shut() {
    if (fd >= 0) hangUp(fd);
    fd = -1;
    lost = true;
  }
  void take(int f, const Addr &a) {
    fd = f;
    peer = a;
    lost = false;
    const int on = 1;
    setsockopt(fd, IPPROTO_TCP, TCP_NODELAY, &on, sizeof on);
    if (!quietly(fd)) shut();
  }
  bool call(const Addr &a) {
    const int f = socket(AF_INET, SOCK_STREAM, 0);
    if (f < 0) return false;
    take(f, a);
    if (lost) return false;
    calling = connect(fd, (const sockaddr *)&a.a, sizeof a.a) != 0;
    if (calling && errno != EINPROGRESS) shut();
    return !lost;
  }
  void say(int type, const std::vector<uint8_t> &b) {
    if (lost || b.size() > LONGEST) return;
    const size_t n = b.size();
    for (int i = 0; i < 3; i++) out.push_back((uint8_t)(n >> 8 * i));
    out.push_back((uint8_t)type);
    out.insert(out.end(), b.begin(), b.end());
    if (out.size() - outAt > HOARD) shut();  // he has not listened for a long time
  }
  void flush() {
    if (lost) return;
    if (calling) {
      sockaddr_in a;
      socklen_t n = sizeof a;
      int err = 0;
      socklen_t m = sizeof err;
      if (getsockopt(fd, SOL_SOCKET, SO_ERROR, &err, &m) || err) return shut();
      if (getpeername(fd, (sockaddr *)&a, &n)) return;  // still ringing
      calling = false;
    }
    while (outAt < out.size()) {
      const ssize_t k = ::send(fd, &out[outAt], out.size() - outAt, HUSH);
      if (k > 0)
        outAt += (size_t)k;
      else if (k < 0 && (errno == EAGAIN || errno == EWOULDBLOCK || errno == EINTR))
        break;
      else
        return shut();
    }
    if (outAt == out.size())
      out.clear(), outAt = 0;
    else if (outAt > 1 << 16)
      out.erase(out.begin(), out.begin() + (long)outAt), outAt = 0;
  }
  void fill() {
    uint8_t q[16384];
    while (!lost && !calling && in.size() - inAt < 4 * LONGEST) {
      const ssize_t k = ::recv(fd, q, sizeof q, 0);
      if (k > 0) {
        if (gWeather.delay > 0)
          late.push_back({netNow() + gWeather.delay, {q, q + k}});
        else
          in.insert(in.end(), q, q + k);
      } else if (k < 0 && (errno == EAGAIN || errno == EWOULDBLOCK || errno == EINTR))
        break;
      else
        shut();  // what has arrived before can still be read
    }
    while (!late.empty() && late.front().first <= netNow()) {
      in.insert(in.end(), late.front().second.begin(), late.front().second.end());
      late.pop_front();
    }
  }
  // The next whole message.
  bool hear(int &type, std::vector<uint8_t> &b) {
    if (in.size() - inAt < 4) return false;
    const size_t n = in[inAt] | in[inAt + 1] << 8 | (size_t)in[inAt + 2] << 16;
    if (n > most) {
      in.clear();
      inAt = 0;
      shut();
      return false;
    }
    if (in.size() - inAt < 4 + n) return false;
    type = in[inAt + 3];
    b.assign(in.begin() + (long)inAt + 4, in.begin() + (long)(inAt + 4 + n));
    inAt += 4 + n;
    if (inAt == in.size())
      in.clear(), inAt = 0;
    else if (inAt > 1 << 16)
      in.erase(in.begin(), in.begin() + (long)inAt), inAt = 0;
    return true;
  }
};
struct Door {
  int fd = -1;
  ~Door() { shut(); }
  void shut() {
    if (fd >= 0) hangUp(fd);
    fd = -1;
  }
  bool open(int port) {
    shut();
    fd = socket(AF_INET, SOCK_STREAM, 0);
    if (fd < 0) return false;
    const int on = 1;
#ifdef _WIN32
    setsockopt(fd, SOL_SOCKET, SO_EXCLUSIVEADDRUSE, &on, sizeof on);  // there the other word would let a second game in at the same door
#else
    setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &on, sizeof on);
#endif
    const Addr a(INADDR_ANY, port);
    if (quietly(fd) && !bind(fd, (const sockaddr *)&a.a, sizeof a.a) && !listen(fd, 8)) return true;
    shut();
    return false;
  }
  int knock(Addr &from) {
    socklen_t n = sizeof from.a;
    return fd < 0 ? -1 : accept(fd, (sockaddr *)&from.a, &n);
  }
};
