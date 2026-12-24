// ---- the world, thing by thing ----
// Every packet stands for itself: a list of slots, each with all that is known of it now. Nothing refers to an earlier packet, so a lost one costs only what was
// in it, and that is sent again as it is by then. A slot without content is empty.
//
//     to a guest   key, number, time, then for each slot: number, length, content
//     to the host  key, number, the newest packet that came and which of the 256 before it did, then the keys he holds down
struct SlotNow {
  std::vector<uint8_t> b;
  uint32_t rev = 0;  // goes up whenever b changes
  vec3 p;
  bool wide = false;  // seen from everywhere
};
struct Pictures {
  std::vector<SlotNow> s = std::vector<SlotNow>(SLOTS);
  uint32_t revs = 0;
  void put(int id, const std::vector<uint8_t> &b, vec3 p, bool wide = false) {
    SlotNow &q = s[id];
    q.p = p;
    q.wide = wide;
    if (q.b == b) return;
    q.b = b;
    q.rev = b.empty() ? 0 : ++revs;
  }
};
struct Teller {
  static const int KEPT = 2048, PER_TURN = 28;  // packets remembered; the most in one go
  struct Told {
    uint32_t rev = 0, seq = 0;
    float at = -9;
    bool lost = false, again = false;  // again: it has just changed, so once more, that the other side sees it come to rest
  };
  struct Sent {
    uint32_t seq = 0;
    double at = 0;
    bool open = false;
    std::vector<uint16_t> id;
  };
  std::vector<Told> told = std::vector<Told>(SLOTS);
  std::vector<Sent> sent = std::vector<Sent>(KEPT);
  uint32_t seq = 0, checked = 1;
  int cursor = 0;
  long bytes = 0, packets = 0, drops = 0;
  double heard = 0;
  // Which packets have come: the newest, and a bit for each of the 256 before it.
  void acked(uint32_t top, const uint8_t *mask, double now) {
    heard = now;
    if (top > seq) return;
    auto got = [&](uint32_t n) {
      if (Sent &q = sent[n % KEPT]; q.seq == n) q.open = false;
    };
    got(top);
    for (uint32_t i = 0; i < 256 && i + 1 < top; i++)
      if (mask[i / 8] >> (i % 8) & 1) got(top - 1 - i);
    const uint32_t safe = top > 40 ? top - 40 : 0;  // later ones may still be on their way
    for (; checked <= safe; checked++) gone(checked);
  }
  void gone(uint32_t n) {
    Sent &q = sent[n % KEPT];
    if (q.seq != n || !q.open) return;
    q.open = false;
    drops++;
    for (uint16_t id : q.id)
      if (told[id].seq == n) told[id].lost = true;
  }
  void overdue(double now) {
    for (; checked <= seq && now - sent[checked % KEPT].at > .5; checked++) gone(checked);
  }
  // Seconds between two pictures of something at this distance; below 0: he need not know about it.
  static float pace(int kind, float d) {
    switch (kind) {
      case ST_SELF:
        return 0;
      case ST_NPC:
      case ST_RAG:
        return d < 14 ? 0 : d < 45 ? .03f : d < 150 ? .09f : -1;
      case ST_BIRD:
        return d < 60 ? .03f : -1;
      case ST_MAN:
        return d < 30 ? 0 : d < 90 ? .03f : .09f;  // like the vehicle he may sit in
      case ST_VEH:
        return d < 30 ? 0 : d < 90 ? .03f : d < 500 ? .09f : -1;
      case ST_DEB:
        return d < 25 ? 0 : d < 150 ? .06f : -1;
      case ST_FAR:
        return .3f;
      case ST_ROAD:
        return d < 420 ? .09f : -1;  // like a vehicle, which it may become
      case ST_CAST:
        return d < 160 ? .06f : -1;
      case ST_COIN:
        return d < 25 ? 0 : d < 70 ? .03f : -1;
      default:
        return .03f;
    }
  }
  // self: what only he is told, in the place of slot 0. to(packet) sends it.
  template <class F>
  void tell(const Pictures &now, const SlotNow &self, vec3 eye, uint64_t key, float t, double clock, F &&to) {
    overdue(clock);
    if (clock - heard > 1.5 && seq > 400 && packets % 8) {  // he does not answer: no use in shouting
      packets++;
      return;
    }
    Writer w;
    Sent *box = nullptr;
    int used = 0;
    auto close = [&] {
      if (!box) return;
      bytes += (long)w.b.size();
      packets++;
      to(w.b);
      box = nullptr;
    };
    auto one = [&](int id) {
      const SlotNow &q = id ? now.s[id] : self;
      Told &o = told[id];
      int i;
      const int kind = slotKind(id, &i);
      const float every = q.rev && !q.wide ? pace(kind, len(flat(q.p - eye))) : .03f;
      const uint32_t rev = every < 0 ? 0 : q.rev;
      if (rev == o.rev && !o.lost && !(o.again && t - o.at > every)) return true;
      if (rev && o.rev && !o.lost && t - o.at < every - .004f && t >= o.at) return true;
      const size_t need = 4 + (rev ? q.b.size() : 0);
      if (need + 20 > Udp::MOST) return true;
      if (box && w.b.size() + need > Udp::MOST) close();
      if (!box) {
        if (used++ >= PER_TURN) return false;
        w.b.clear();
        w.put(key, 8);
        w.put(++seq, 4);
        w.real(t);
        box = &sent[seq % KEPT];
        if (box->open) gone(box->seq);
        box->seq = seq;
        box->at = clock;
        box->open = true;
        box->id.clear();
      }
      w.put((uint64_t)id, 2);
      w.put(rev ? q.b.size() : 0, 2);
      if (rev) w.b.insert(w.b.end(), q.b.begin(), q.b.end());
      box->id.push_back((uint16_t)id);
      o = {rev, seq, t, false, rev != o.rev};
      return true;
    };
    const int always = slotId(ST_NPC, 0);  // himself and the other players first, the rest in turn when there is not room for all
    for (int id = 0; id < always; id++) one(id);
    for (int n = 0; n < SLOTS - always; n++) {
      if (!one(always + cursor)) break;
      cursor = (cursor + 1) % (SLOTS - always);
    }
    close();
  }
};
struct Listener {
  uint32_t top = 0;
  uint8_t mask[32] = {};
  std::vector<uint32_t> last = std::vector<uint32_t>(SLOTS);
  bool note(uint32_t n) {  // false: it has come before, or far too late
    if (n > top) {
      const uint32_t ahead = n - top;
      uint8_t o[32] = {};
      for (uint32_t i = 0; ahead <= 256 && i + ahead < 256; i++)
        if (mask[i / 8] >> (i % 8) & 1) o[(i + ahead) / 8] |= (uint8_t)(1u << (i + ahead) % 8);
      if (top && ahead <= 256) o[(ahead - 1) / 8] |= (uint8_t)(1u << (ahead - 1) % 8);
      memcpy(mask, o, sizeof mask);
      top = n;
      return true;
    }
    const uint32_t i = top - n;
    if (i == 0 || i > 256) return false;
    uint8_t &b = mask[(i - 1) / 8];
    const uint8_t bit = (uint8_t)(1u << (i - 1) % 8);
    if (b & bit) return false;
    b |= bit;
    return true;
  }
  // Calls got(slot, time, content, length) for all in it that is news. False when the packet makes no sense.
  template <class F>
  bool hear(const std::vector<uint8_t> &b, uint64_t key, float &t, F &&got) {
    Reader r(b.data(), b.size());
    if (r.get(8) != key || r.bad) return false;
    const uint32_t n = (uint32_t)r.get(4);
    r.real(t);
    if (r.bad || !n || n > top + 1000000 || !note(n)) return false;
    while (r.left()) {
      const size_t id = (size_t)r.get(2), size = (size_t)r.get(2);
      if (r.bad || id >= (size_t)SLOTS || size > r.left()) return false;
      if (n > last[id]) {
        last[id] = n;
        got((int)id, t, r.p, size);
      }
      r.p += size;
    }
    return true;
  }
};
// The last few times something was heard of. at() gives it for any moment: between two of them, or a little beyond the last one.
template <class T>
struct Hist {
  static const int N = 5;
  float t[N] = {};
  T v[N];
  int n = 0;
  void put(float at, const T &x) {
    if (n && at <= t[n - 1]) {
      if (at < t[n - 1] - 5) n = 0;  // the host's clock was put back
      else return;
    }
    if (n == N) {
      for (int i = 1; i < N; i++) t[i - 1] = t[i], v[i - 1] = v[i];
      n--;
    }
    t[n] = at;
    v[n++] = x;
  }
  template <class M>
  void at(float when, T &o, M &&mix) const {
    if (!n) {
      o = T();
      return;
    }
    int i = n - 1;
    while (i > 0 && t[i - 1] >= when) i--;  // the first one not before that moment, or the newest
    if (!i || n == 1) {
      o = v[i];
      return;
    }
    const float gap = std::min(t[i] - t[i - 1], .15f);  // it had been still for longer than that: it has only just set out
    const float u = 1 - (t[i] - when) / gap;
    mix(o, v[i - 1], v[i], u < 0 ? 0 : u <= 1 ? u : std::min(u, 1 + .07f / gap));
  }
};
// The host's time as it is on this computer: a little behind, so that what is needed has arrived.
struct Clock {
  double base = 0, lowest = 0, since = 0;
  float jitter = .01f, t = 0, back = 0;  // back: so far behind the newest that could be known
  bool set = false;
  void heard(float hostT, double now) {
    const double lag = now - hostT;
    if (!set || fabs(lag - base) > 2) {
      base = lowest = lag;
      since = now;
      if (!set) t = hostT - .1f;
      set = true;
    }
    if (lag < base) base = lag;
    lowest = std::min(lowest, lag);
    if (now - since > 2) base = lowest, lowest = lag, since = now;
    const float late = (float)(lag - base);
    jitter += (late - jitter) * (late > jitter ? .2f : .004f);
  }
  float step(float dt, double now) {
    if (!set) return t;
    back = clampf(.022f + jitter * 1.1f, .025f, .3f);
    const float to = (float)(now - base) - back, off = to - t;
    if (fabsf(off) > .6f)
      t = to;
    else
      t += dt * (1 + clampf(off * 3, -.15f, .15f));
    return t;
  }
};
