// ---- net -------------------------------------------------------------------------
template <class T>
static std::vector<uint8_t> packed(T v) {
  Writer w;
  pass(w, v);
  return w.b;
}
// Whatever arrives: cut off anywhere it has to be refused, and noise must neither crash nor hang nor leave a value outside its limits.
template <class T, class Fine>
static void hostile(Rng &r, const std::vector<uint8_t> &good, const char *what, Fine &&fine) {
  for (size_t n = 0; n < good.size(); n++) {
    Reader io(good.data(), n);
    T v;
    pass(io, v);
    check(io.bad, fmt("%s of %d bytes that ends after %d is refused", what, (int)good.size(), (int)n));
  }
  int passed = 0;
  for (int k = 0; k < 20000; k++) {
    std::vector<uint8_t> b = good;
    if (k & 1)
      for (uint8_t &q : b) q = (uint8_t)r.i(256);
    else
      for (int n = 1 + r.i(3); n > 0; n--) b[(size_t)r.i((int)b.size())] = (uint8_t)r.i(256);
    Reader io(b.data(), b.size());
    T v;
    pass(io, v);
    if (io.bad) continue;
    passed++;
    check(fine(v), fmt("%s that was accepted is within its limits", what));
  }
  check(passed > 0, fmt("some damaged %s still make sense", what));
}
static bool isPlace(vec3 v) { return std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z); }
static void testBytes(Rng &r) {
  Writer w;
  int a = -5, big = 70000;
  uint32_t u = 0xdeadbeef;
  float f = 1.25f, nan_ = NAN, mid = 0, over = 99;
  bool yes = true;
  std::string s = "HELLO", odd = "A\n\x80";
  w.whole(a, 1), w.whole(u, 4), w.real(f), w.real(nan_), w.num(mid, -3, 3), w.num(over, -3, 3), w.flag(yes), w.text(s, 3), w.text(odd, 9), w.whole(big, 3);
  check(w.b[1] == 0xef && w.b[4] == 0xde, "the lowest byte goes first");
  Reader o(w.b.data(), w.b.size());
  int a2 = 0, big2 = 0;
  uint32_t u2 = 0;
  float f2 = 0, n2 = 1, mid2 = 1, over2 = 0;
  bool yes2 = false;
  std::string s2, odd2;
  o.whole(a2, 1, -9, 9), o.whole(u2, 4), o.real(f2), o.real(n2), o.num(mid2, -3, 3), o.num(over2, -3, 3), o.flag(yes2), o.text(s2, 3), o.text(odd2, 9),
      o.whole(big2, 3);
  check(!o.bad && !o.left(), "all of it is read, and no more");
  check(a2 == a && u2 == u && f2 == f && yes2 && big2 == big, "numbers come back");
  check(n2 == 0 && mid2 == 0 && over2 == 3, "no number becomes 0, the middle stays exact, and too much is cut to the limit");
  check(s2 == "HEL" && odd2 == "A??", "a text is no longer than it may be, and has only letters that can be drawn");
  const uint8_t far_[] = {200};
  Reader q(far_, 1);
  q.whole(a2, 1, 0, 9);
  check(q.bad && a2 == 0, "a number outside its limits is refused, and does no harm");
  q.get(4);
  check(q.bad && !q.left(), "nothing is read past the end");
  const uint8_t inf[] = {0, 0, 0x80, 0x7f};
  Reader i(inf, 4);
  i.real(f2);
  check(i.bad && f2 == 0, "infinity is refused");
  const uint8_t liar[] = {255, 255, 'A'};
  Reader l(liar, 3);
  l.text(s2, 65535);
  check(l.bad && s2.empty(), "a text that says it is longer than it is, is refused");

  for (int k = 0; k < 500; k++) {
    VehS c;
    c.kind = (int16_t)r.i(VK_N), c.gen = r.next(), c.p = {r.r(-4000, 4000), r.r(-50, 200), r.r(-4000, 4000)}, c.q = qaxis(r.dir(), r.r(-3, 3)),
    c.col = {r.f(), r.f(), r.f()};
    c.steer = r.r(-1, 1), c.rpm = r.r(0, 9000), c.gear = (int8_t)(r.i(8) - 1), c.engine = r.i(2), c.ex[r.i(10)] = r.r(-9, 9);
    c.broken = r.next() & 0xffffff, c.lights = r.i(1024), c.driver = (int8_t)(DR_PLAYER + r.i(SEATS)), c.dent = (int16_t)(r.i(2) ? 77 : -1);
    const std::vector<uint8_t> b = packed(c);
    Reader io(b.data(), b.size());
    VehS d;
    pass(io, d);
    check(!io.bad && !io.left(), "a vehicle is read to its end");
    check(
        d.kind == c.kind && d.gen == c.gen && d.gear == c.gear && d.engine == c.engine && d.broken == c.broken && d.lights == c.lights && d.driver == c.driver,
        "with the same numbers");
    check(near(d.p, c.p, .002f) && near(qrot(d.q, {1, 2, 3}), qrot(c.q, {1, 2, 3}), .002f) && near(d.col, c.col, 1e-3f),
          "in the same place, turned the same way, in the same colour");
    check(near(d.steer, c.steer, 1e-3f) && near(d.rpm, c.rpm, .5f) && (d.dent >= 0) == (c.dent >= 0), "and in the same state");
    for (int n = 0; n < 10; n++) check(near(d.ex[n], c.ex[n], 2e-3f), "with every exhaust and prop where it was");
  }
  VehS car;
  car.kind = VK_CAB, car.ex[3] = 1;
  hostile<VehS>(r, packed(car), "a vehicle", [](const VehS &c) {
    return c.kind >= 0 && c.kind < VK_N && c.driver >= DR_NONE && c.driver < DR_PLAYER + SEATS && c.gear >= -1 && c.gear <= 6 && isPlace(c.p) &&
           near(len(qrot(c.q, {1, 0, 0})), 1, 1e-2f);
  });
  NpcS man;
  man.pet = {1, 0, 1}, man.look = 3;
  hostile<NpcS>(r, packed(man), "a person", [](const NpcS &n) {
    return n.id >= -1 && n.pose >= 0 && n.pose <= PK_ENTER && n.look >= -1 && n.look < 4096 && (n.item & 15) < WP_N && isPlace(n.p) && isPlace(n.pet);
  });
  hostile<Hero>(r, packed(Hero()), "a player", [](const Hero &h) {
    return h.mode >= 0 && h.mode <= PM_ENTER && h.weapon >= 0 && h.weapon < WP_N && h.veh >= -1 && h.veh < VEH_MAX && h.hp >= 0 && h.hp <= 1 && h.cash >= 0 &&
           h.heat <= 6 && isPlace(h.p);
  });
  ManS other;
  hostile<ManS>(r, packed(other), "another player",
                [](const ManS &m) { return m.veh >= -1 && m.veh < VEH_MAX && (m.item & 15) < WP_N && isPlace(m.pos) && isPlace(m.boardP); });
  LawS law;
  law.heli = true, law.strip[1].half = 2;
  hostile<LawS>(r, packed(law), "the police", [](const LawS &l) {
    return std::all_of(std::begin(l.armour), std::end(l.armour), [](int a) { return a >= -1 && a < VEH_MAX; }) && isPlace(l.p) && isPlace(l.beam);
  });
  RagS rag;
  rag.npc = 3;
  hostile<RagS>(r, packed(rag), "a limp body",
                [](const RagS &q) { return q.npc >= 0 && q.npc < NPC_ALL && std::all_of(std::begin(q.k.j), std::end(q.k.j), isPlace); });

  for (int id = 0; id < SLOTS; id++) {
    int n = -1;
    const int kind = slotKind(id, &n);
    check(kind >= 0 && kind < ST_KINDS && n >= 0 && n < SLOT_N[kind] && slotId(kind, n) == id, fmt("slot %d is one thing only", id));
  }
}
// A host tells a guest about a world that changes, over a connection that loses, doubles and mixes up packets. In the end both must have the same.
static void testStream(Rng &r) {
  for (float loss : {0.f, .3f}) {
    const uint64_t key = 0x1122334455667788ull;
    Pictures world;
    Teller host;
    Listener guest;
    SlotNow self;
    std::vector<std::vector<uint8_t>> has((size_t)SLOTS);
    std::vector<std::vector<uint8_t>> air;
    int twice = 0;
    double now = 0;
    for (int tick = 0; tick < 1200; tick++) {
      now += 1 / 60.;
      if (tick < 900) {  // then it is quiet, and what was lost has to come again
        for (int n = 0; n < 12; n++) {
          const int id = slotId(ST_VEH, r.i(60));
          std::vector<uint8_t> b((size_t)(r.i(6) ? 10 + r.i(90) : 0));
          for (uint8_t &q : b) q = (uint8_t)r.i(256);
          world.put(id, b, {r.r(-20, 20), 0, r.r(-20, 20)});
        }
        self.b.assign(20, (uint8_t)tick), self.rev++;
      }
      std::vector<std::vector<uint8_t>> out;
      host.tell(world, self, {0, 0, 0}, key, (float)now, now, [&](const std::vector<uint8_t> &b) { out.push_back(b); });
      for (auto &b : out) {
        check(b.size() <= (size_t)Udp::MOST, "no packet is too large to travel whole");
        if (r.chance(loss)) continue;
        air.push_back(b);
        if (r.chance(.1f)) air.push_back(b);
      }
      if (loss > 0 && air.size() > 1 && r.i(2)) std::swap(air.front(), air.back());
      while (!air.empty()) {
        if (loss > 0 && tick < 1100 && r.i(8) == 0) break;  // the rest is late
        float t = 0;
        twice += !guest.hear(air.back(), key, t, [&](int id, float, const uint8_t *p, size_t n) { has[(size_t)id].assign(p, p + n); });
        air.pop_back();
      }
      if (!r.chance(loss)) host.acked(guest.top, guest.mask, now);
    }
    int wrong = 0;
    for (int id = 1; id < SLOTS; id++) wrong += has[(size_t)id] != world.s[(size_t)id].b;
    check(!wrong && has[0] == self.b, fmt("with %.0f%% lost the guest ends with what the host has: %d things differ", loss * 100, wrong));
    check(twice > 0, "a packet that comes twice counts once");
    check(loss == 0 ? host.drops == 0 : host.drops > 100, fmt("the host notices what was lost: %ld", host.drops));
    // the same guest, and somebody who means harm
    const uint32_t before = guest.top;
    float t = 0;
    auto never = [&](int, float, const uint8_t *, size_t) { check(false, "nothing is taken from a stranger"); };
    Writer w;
    w.put(key + 1, 8), w.put(before + 1, 4), w.real(t), w.put(5, 2), w.put(0, 2);
    check(!guest.hear(w.b, key, t, never) && guest.top == before, "another key is refused");
    for (int k = 0; k < 20000; k++) {
      Writer q;
      q.put(key, 8), q.put(guest.top + (uint32_t)r.i(5), 4), q.real(t);
      for (int n = r.i(60); n > 0; n--) q.put((uint64_t)r.i(r.i(2) ? 256 : 3), 1);
      if (r.i(4) == 0) q.b.resize((size_t)r.i((int)q.b.size()));
      const uint8_t *const from = q.b.data(), *const to = from + q.b.size();
      guest.hear(q.b, key, t, [&](int id, float, const uint8_t *p, size_t n) {
        check(id >= 0 && id < SLOTS && p >= from && p + n <= to, "noise names no slot and no byte that is not there");
      });
    }
  }
  Listener l;
  check(l.note(10) && !l.note(10) && l.note(9) && !l.note(9) && l.note(300) && l.note(299) && !l.note(20),
        "every packet counts once, and not when it is far too late");
}
static void testTiming(Rng &r) {
  Hist<float> h;
  float o = 5;
  auto mix = [](float &z, float x, float y, float t) { z = lerp(x, y, t); };
  h.at(1, o, mix);
  check(o == 0, "nothing heard, nothing known");
  for (int i = 0; i < 20; i++) h.put(i * .1f, i * 10.f), h.put(i * .1f, 999);
  h.at(1.75f, o, mix);
  check(near(o, 175, .1f), fmt("between two times it is in between: %f", o));
  h.at(9, o, mix);
  check(o > 190 && o < 200, fmt("beyond the last time it goes on only a little: %f", o));
  Clock c;
  float last = -1e9f;
  for (int i = 0; i < 3600; i++) {  // a minute, 40 ms away and up to 20 ms uneven
    const double now = 100 + i / 60.;
    c.heard((float)(i / 60.), now + .04 + r.f() * .02);
    const float t = c.step(1 / 60.f, now + .06), behind = (float)(i / 60. + .06) - t;
    check(t >= last, "the clock of a guest never runs backwards");
    if (i > 300) check(behind > .02f && behind < .4f, fmt("it is a little behind the host: %f", behind));
    last = t;
  }
}
static void testSockets() {
  Addr a;
  check(Addr::parse("192.168.1.5", 27202, a) && a.port() == 27202 && a.home() && a.text() == "192.168.1.5", "an address without a port");
  check(Addr::parse("8.8.4.4:80", 1, a) && a.port() == 80 && !a.home(), "an address with one");
  for (const char *no :
       {"", ":", "1.2.3", "1.2.3.4:", "1.2.3.4:0", "1.2.3.4:65536", "1.2.3.4:999999", "1.2.3.4:-1", "1.2.3.4:8x", "1.2.3.4.5", "256.1.1.1", "localhost"})
    check(!Addr::parse(no, 1, a), fmt("'%s' is no address", no));

  auto portOf = [](int fd) {
    sockaddr_in s{};
    socklen_t n = sizeof s;
    return getsockname(fd, (sockaddr *)&s, &n) ? 0 : (int)ntohs(s.sin_port);
  };
  auto wait = [](auto &&done) {  // for what the system does by itself, however slow the computer
    for (const double end = netNow() + 20; netNow() < end; std::this_thread::sleep_for(std::chrono::milliseconds(1)))
      if (done()) return true;
    return false;
  };
  const uint32_t here = 0x7f000001;
  Udp u, v;
  std::vector<uint8_t> b;
  check(u.open(0) && v.open(0), "two sockets can be opened");
  check(!u.recv(a, b), "nothing has come, and nobody waits for it");
  v.send(Addr(here, portOf(u.fd)), std::vector<uint8_t>(Udp::MOST + 1, 7));  // too large: it stays here
  v.send(Addr(here, portOf(u.fd)), {1, 2, 3});
  check(wait([&] { return u.recv(a, b); }) && b == std::vector<uint8_t>({1, 2, 3}) && a.port() == portOf(v.fd), "a packet comes, and says from where");

  Door door;
  check(door.open(0), "a door can be opened");
  Tcp guest, host;
  check(guest.call(Addr(here, portOf(door.fd))), "it can be called");
  int f = -1;
  check(wait([&] { return (f = door.knock(a)) >= 0; }), "somebody knocks");
  if (f < 0) return;
  host.take(f, a);
  std::vector<std::vector<uint8_t>> said, heard;
  for (int i = 0; i < 40; i++) said.push_back(std::vector<uint8_t>((size_t)(i % 4 ? i * 7 : i * 1600), (uint8_t)i)), guest.say(i, said.back());
  bool order = true;
  check(wait([&] {
          guest.flush(), host.fill();
          int type;
          while (host.hear(type, b)) order &= type == (int)heard.size(), heard.push_back(b);
          return heard.size() >= said.size();
        }) &&
            order && heard == said,
        "long and short messages come whole and in order");
  host.most = 100;
  guest.say(1, std::vector<uint8_t>(101));
  int type;
  check(wait([&] { return guest.flush(), host.fill(), host.hear(type, b) || host.lost; }) && host.lost, "whoever sends more than he may is hung up on");
  check(wait([&] { return guest.fill(), guest.lost; }), "and notices");
}
static void testNet(int seed) {
  Rng r((uint32_t)seed);
  testBytes(r);
  testStream(r);
  testTiming(r);
  testSockets();
}
