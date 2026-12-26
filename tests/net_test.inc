// ---- playing over a network, all on this computer ----
// One process is the host and others are guests; they run in real time and write down what they know, and tests/net_compare.py looks whether that is the same.
//   NET_LOSS   share of the packets that get lost, 0.05 for five in a hundred
//   NET_DELAY  seconds that everything takes, each way
//   NET_LOG    file to write to
//   NET_GONE   1 for a guest whose host leaves first: he must be told, and sent back to his own city
//   NET_SHOT   a guest writes a picture there every ten seconds, as NET_SHOT-10.bmp; the host one of each guest
struct NetRun {
  GLuint fb = 0;
  FILE *log = nullptr;
  mutable double loading = 0;  // for the places to which the test has moved somebody, since the last picture
  double inGame = 0;
  mutable double moving = 0;  // all of that together. It does not count for how long a test lasts: a sanitizer may need half a minute for it
  bool begin() {
    if (!openGL(fb)) {
      check(false, "OpenGL 4.1 is available");
      return false;
    }
    if (const char *s = getenv("NET_LOSS")) gWeather.loss = (float)atof(s);
    if (const char *s = getenv("NET_DELAY")) gWeather.delay = (float)atof(s);
#if defined(__has_feature)
#if __has_feature(thread_sanitizer) || __has_feature(address_sanitizer)
    gWeather.patience = 30;  // loading a new place takes the host several seconds then, in which he says nothing
#endif
#endif
    if (const char *s = getenv("NET_LOG")) check(log = fopen(s, "w"), "the log can be written");
    game.init();
    game.warm(fb, PW, PH, 1);
    return true;
  }
  // Sixty times a second by the clock, as in a window.
  template <class F>
  void run(double seconds, F &&picture) {
    double last = netNow(), end = last + seconds;
    for (int f = 0; last < end + moving; f++) {
      const double now = netNow();
      if (now - last < 1 / 60.) std::this_thread::sleep_for(std::chrono::duration<double>(1 / 60. - (now - last)));
      const double t = netNow();
      const float dt = (float)std::min(.05, t - last);
      if (const double held = t - last - loading; host.on && log && f && held > .1) {  // the guests hear nothing then, and the game's clock stands still
        fprintf(log, "H %.4f 0 %.4f\n", gTime, held);
        printf("%6.1f s  held up for %.2f s, %.2f s of it in the game\n", gTime, held, inGame);
      }
      loading = 0;
      last = t;
      if (!picture(f, dt)) break;
    }
  }
  double drawn = netNow();
  void draw(const View &v, float dt, const std::string &to = "") {  // not every picture is drawn, but what is written on the screen lasts as long as ever
    dt = std::max(dt, (float)std::min(1., netNow() - drawn));
    drawn = netNow();
    game.draw(v, dt, fb, PW, PH, 1);
    if (!to.empty()) save(read(), to);
  }
  std::vector<uint8_t> read() const {
    std::vector<uint8_t> px(PW * PH * 4);
    glBindFramebuffer(GL_FRAMEBUFFER, fb);
    glReadPixels(0, 0, PW, PH, GL_BGRA, GL_UNSIGNED_BYTE, px.data());
    return px;
  }
  std::vector<uint8_t> pixels(const View &v) {  // the same moment as often as one likes
    game.draw(v, 1e-5f, fb, PW, PH, 1);
    return read();
  }
  static void save(const std::vector<uint8_t> &px, const std::string &to) {
    Writer w;
    w.b = {'B', 'M'};
    for (uint32_t q : {(uint32_t)(54 + px.size()), 0u, 54u, 40u, (uint32_t)PW, (uint32_t)PH, 1u | 32u << 16, 0u, (uint32_t)px.size(), 2835u, 2835u, 0u, 0u}) w.put(q, 4);
    w.b.insert(w.b.end(), px.begin(), px.end());
    if (FILE *f = fopen(to.c_str(), "wb")) {
      fwrite(w.b.data(), 1, w.b.size(), f);
      fclose(f);
    }
  }
  void end() {
    if (log) fclose(log);
    snd.stop();
    W.shut();
  }
  void one(char what, int seat, float t, const Hero &h) const {
    fprintf(log, "%c %.4f %d %.3f %.3f %.3f %ld %.2f %.2f %d\n", what, t, seat, h.p.x, h.p.y, h.p.z, h.cash, h.heat, h.hp, (int)h.mode);
  }
  // The test itself puts somebody somewhere else. Loading that place takes a while, in which the guests hear nothing: net_compare.py must know of both.
  template <class F>
  bool move(const Seat &s, F &&jump) const {
    const vec3 was = s.hero.p;
    const double t0 = netNow();
    jump();
    const bool moved = len(s.hero.p - was) > 4;
    const double took = netNow() - t0;
    moving += took;
    if (moved && log) fprintf(log, "J %.4f %d %.4f\n", gTime, s.no(), took), loading += took;
    return moved;
  }
  void things(const Snap &s, vec3 at, float R) const {
    for (int i = 0; i < VEH_MAX; i++)
      if (const VehS &o = s.veh_[i]; o.kind >= 0 && len(flat(o.p - at)) < R) fprintf(log, "V %.4f %d %u %.3f %.3f %.3f\n", s.t, i, o.gen, o.p.x, o.p.y, o.p.z);
    for (int i = 0; i < NPC_ALL; i++)
      if (const NpcS &o = s.npc[i]; o.id >= 0 && len(flat(o.p - at)) < R) fprintf(log, "N %.4f %d %d %.3f %.3f %.3f\n", s.t, i, (int)o.id, o.p.x, o.p.y, o.p.z);
  }
};
#include "chat_test.inc"
static void testHost(int port, double seconds, int want) {
  NetRun q;
  if (!q.begin()) return;
  front.leave();
  game.mode = Game::PLAY;
  check(host.open("HOST", port), "the port is free");
  Chauffeur chauffeur;
  Rng r(77);
  int most = 0, visit = -1, visits = 0;
  std::vector<float> took;
  ChatWatch words("HOST");
  double all = 0;  // since when everybody is there
  const double begun = netNow();
  double came[SEATS] = {}, seen[SEATS] = {}, before[SEATS] = {};  // of each guest: when he came, was last there, and `moving` when he came
  q.run(seconds, [&](int f, float dt) {
    if (!gSeat->hero.dead && !gSeat->hero.busted && gSeat->hero.mode != PM_ENTER && q.move(*gSeat, [&] { chauffeur.step(r, dt); })) visit = f + 60;
    if (f == visit) {  // the guests come after him soon, not just before he goes on to the next street: or they would hardly see him
      visits++;
      for (Seat &s : seats())
        if (!s.front()) {  // the guests press random keys and would never see much
          const Turn turn(s);
          if (s.hero.mode == PM_ENTER || s.hero.dead || s.hero.busted) continue;
          const vec3 p = gSeats[0].hero.p + turned({1, 0, 0}, r.r(0, TAU)) * r.r(8, 30);
          q.move(s, [&] { jumpTo(p, p.y + 2); });
          s.hero.cash += 100 + s.no();
          if (visits % 2 == 0) police.wantAtLeast(1.f + s.no() % 5);
          else police.clear();
        }
    }
    if (f % 120 == 60)
      for (Seat &s : seats())
        if (!s.front() && !places.visitor[s.no()].tapes() && !s.hero.dead && !s.hero.busted && s.hero.mode != PM_ENTER) {  // a tape, and some money at his feet
          const Turn turn(s);
          finds.pickOf(2)->back = 5;  // somebody has just taken it, and soon it is there again
          places.my().beaten |= 1u << s.no() % SPOTS.n();  // and a skate spot, as if he had just cleared it
          const vec3 p = onLand(TAPES[s.no()]);
          q.move(s, [&] {
            jumpTo(p, p.y + 1);
            gSeat->player->toFoot(p, 0);
          });
          for (int k = 0; k < 3 && places.coins.size() < Places::COINS; k++)
            places.coins.push_back({p + vec3{4 + k * .5f, 1, 0}, {0, 2, 0}, 5, 0, places.freeSlot()});
        }
    const auto t0 = std::chrono::steady_clock::now();
    const View v = game.advance(dt);
    took.push_back(std::chrono::duration<float, std::milli>(std::chrono::steady_clock::now() - t0).count());
    q.inGame = took.back() / 1000;
    game.mix();
    most = std::max(most, playing());
    for (const Seat &s : seats())
      if (const int k = s.no(); !s.front()) {
        if (!came[k]) came[k] = netNow(), before[k] = q.moving;
        seen[k] = netNow();
      }
    words.step(playing() > 1, netNow());
    if (!all && playing() == want + 1) all = netNow();
    if (q.log && gTaken > 1) {
      static bool near[VEH_MAX + NPC_ALL];
      std::fill(std::begin(near), std::end(near), false);
      for (Seat &s : seats()) {
        q.one('S', s.no(), game.cur.t, s.hero);
        if (s.front()) continue;
        for (int i = 0; i < VEH_MAX; i++) near[i] |= game.cur.veh_[i].kind >= 0 && len(flat(game.cur.veh_[i].p - s.hero.p)) < 90;
        for (int i = 0; i < NPC_ALL; i++) near[VEH_MAX + i] |= game.cur.npc[i].id >= 0 && len(flat(game.cur.npc[i].p - s.hero.p)) < 90;
      }
      for (int i = 0; i < VEH_MAX; i++)
        if (const VehS &o = game.cur.veh_[i]; near[i]) fprintf(q.log, "V %.4f %d %u %.3f %.3f %.3f\n", game.cur.t, i, o.gen, o.p.x, o.p.y, o.p.z);
      for (int i = 0; i < NPC_ALL; i++)
        if (const NpcS &o = game.cur.npc[i]; near[VEH_MAX + i]) fprintf(q.log, "N %.4f %d %d %.3f %.3f %.3f\n", game.cur.t, i, (int)o.id, o.p.x, o.p.y, o.p.z);
    }
    if (f % 60 == 0) q.draw(v, dt);
    if (const char *shot = getenv("NET_SHOT"); shot && f % 600 == 60)
      for (Seat &s : seats())
        if (!s.front()) {
          View w = v;
          w.at = s.hero.p + vec3{0, 1.1f, 0};
          w.eye = w.at + yawDir(s.hero.yaw + .5f) * 4.5f + vec3{0, .7f, 0};
          w.fov = .9f;
          q.draw(w, dt, fmt("%s-%d-%d.bmp", shot, f / 60, s.no()));
        }
    if (f % 300 == 299)
      for (auto &p : host.peers)
        if (p->seat)
          printf("%4.0f s  %s: %.0f KB/s, %.0f packets/s, %ld lost\n", f / 60., gSeats[p->seat].name.c_str(), p->teller.bytes / 1024. / (netNow() - p->since),
                 p->teller.packets / (netNow() - p->since), p->teller.drops);
    return true;
  });
  std::sort(took.begin(), took.end());
  printf("one picture of the host: %.2f ms in the middle, %.1f ms for one in a hundred\n", took[took.size() / 2], took[took.size() * 99 / 100]);
  for (int k = 1; k < SEATS; k++)
    if (came[k]) printf("seat %d: came after %.1f s and was there for %.1f s, %.1f s of it at a standstill\n", k, came[k] - begun, seen[k] - came[k], q.moving - before[k]);
  printf("%.1f s in all were spent on moving players about\n", q.moving);
  words.report();
  if (all && netNow() - all > 10)  // under a sanitizer somebody may come at the last moment
    check(words.others() == want, "every guest was heard to say something");
  check(words.heard["HOST"] == words.said, "and all that the host said");
  check(most == want + 1, fmt("%d players were there at once, not %d", most, want + 1));
  host.shut();
  q.end();
}
static void testGuest(int n, int port, double seconds) {
  NetRun q;
  if (!q.begin()) return;
  const char *shot = getenv("NET_SHOT");
  const bool left = getenv("NET_GONE");
  Rng r(100 + (uint32_t)n);
  double in = 0;
  int pictures = 0, coins = 0, items = 0, taken = 0, again = 0;
  std::unique_ptr<ChatWatch> words;
  q.run(seconds + 90, [&](int f, float dt) {
    if (!gGuest) {
      if (in > 0) return false;
      finder.step(port);
      for (auto &g : finder.found)
        if (guest.state != Guest::CALLING && f % 60 == 0 && g.f.name == "HOST") game.join(g.at, n > 2 ? "GUEST" : fmt("GUEST %d", n));
      game.advance(dt);
      if (gGuest) in = netNow();
      return true;
    }
    if (guest.state != Guest::IN || (!left && netNow() - in > seconds)) return false;
    if (f % 12 == 0) press(r);
    if (game.mode != Game::PLAY) game.mode = Game::PLAY;
    const View v = game.advance(dt);
    game.mix();
    pictures++;
    if (!words && !gMen.name[guest.seat].empty()) words.reset(new ChatWatch(gMen.name[guest.seat]));
    if (words) words->step(true, netNow());
    coins += !places.coins.empty();
    if (finds.pickOf(2)->back > 0)
      taken++;
    else
      again += taken > 0;
    items = std::max(items, (int)std::count_if(finds.pick.begin(), finds.pick.end(), [](const Pick &q) { return q.back <= 0; }));
    check(Game::fine(gSeat->hero.p) && Game::fine(v.eye) && Game::fine(v.at), fmt("picture %d: player and camera are somewhere", f));
    if (q.log && netNow() - in > 4 && f % 6 == 0) {
      q.one('S', guest.seat, game.shown.t, gSeat->hero);
      if (gMen.shown[0].on) fprintf(q.log, "M %.4f 0 %.3f %.3f %.3f\n", game.shown.t, gMen.shown[0].pos.x, gMen.shown[0].pos.y, gMen.shown[0].pos.z);
      q.things(game.shown, gSeat->hero.p, 80);
    }
    const int s = (int)(netNow() - in);
    static int last = 0;
    const bool take = shot && s != last && s % 10 == 0;
    last = s;
    if (f % 30 == 0 || take) q.draw(v, dt, take ? fmt("%s-%d.bmp", shot, s) : "");
    if (f % 60 == 0) check(glGetError() == GL_NO_ERROR, fmt("picture %d: no OpenGL error", f));
    return true;
  });
  check(in > 0, "the host lets him in" + (guest.why.empty() ? "" : ": " + guest.why));
  if (in > 0 && !left) check(guest.state == Guest::IN, "he stays until the end: " + guest.why);
  if (in > 0 && left) check(guest.state == Guest::OVER && front.travel && front.toCity == (int)gCity && front.toNote == guest.why, "he is told that the host has gone: " + guest.why);
  if (in > 0) {
    const SaveData d = saves.take();
    check(d.cash == gSeat->hero.cash, "what he has would be saved");
    if (guest.packets > 1000) {  // under a sanitizer he may come so late that the host leaves at once
      check(d.tapes != 0, "and the tape he has found");
      check(d.spots >> guest.seat % SPOTS.n() & 1, "and the skate spot he has cleared");
      check(coins > 0, "he has seen money on the ground");
      check(words && words->last["HOST"] > 0 && words->others() >= 2, "he has heard the host and the other guest");
      check(words && words->said > 2 && words->heard[words->me] >= words->said - 2 && words->refused > 0, "and himself, though not as often as he wanted");
      check(taken > 0 && again > 0, fmt("and that something was taken and came back: %d and %d pictures", taken, again));
      check(items > PICKS.n() / 2, fmt("he sees what lies about, %d things", items));
    } else
      printf("he was not there for long enough to see much\n");
  }
  if (words) words->report();
  check(!guest.nonsense, fmt("%ld times something made no sense", guest.nonsense));
  printf("guest %d: %d pictures, %ld packets, the clock is %.0f ms behind the newest, %zu things still to be taken away\n", n, pictures, guest.packets, guest.clock.back * 1000, guest.gone.size());
  guest.end("");
  q.end();
}
// What if somebody sends rubbish? Real messages are damaged in every way and given to both sides. To be run with the address sanitizer.
static AskS anyAsk(Rng &r);  // building_test.inc
static void testRubbish(int seed, double seconds) {
  NetRun q;
  if (!q.begin()) return;
  Rng r((uint32_t)seed);
  auto harm = [&](std::vector<uint8_t> b) {
    for (int k = r.i(5); k > 0 && !b.empty(); k--) {
      const size_t p = r.next() % b.size();
      switch (r.i(5)) {
        case 0: b[p] = (uint8_t)r.i(256); break;
        case 1: b[p] ^= (uint8_t)(1 << r.i(8)); break;
        case 2: b[p] = r.chance(.5f) ? 255 : 127; break;
        case 3: b.resize(p); break;
        default: b.insert(b.begin() + (long)p, (uint8_t)r.i(256));
      }
    }
    return b;
  };
  // the host's side
  front.leave();
  game.mode = Game::PLAY;
  bool open = false;  // nobody calls here, so any port will do, and somebody else may have one of them
  for (int i = 0; i < 20 && !open; i++) open = host.open("HOST", 27500 + seed + i * 10);
  check(open, "a port is free");
  for (int i = 0; i < 240; i++) game.tick(false);
  {
    Host::Peer p;
    HelloS h;
    h.city = (int)gCity, h.world = worldSum(), h.name = "SOMEBODY", h.beaten = 5;
    host.hello(p, packed(h), true);
    check(p.seat && places.visitor[p.seat].beaten == 5, "the host knows which skate spots a guest has cleared before");
    if (p.seat) standUp(gSeats[p.seat]);
  }
  if (seed % 2) {  // the same in a level that others may change
    gLevel.on = true, gLevel.id = 9, gLevel.name = "RUBBISH", gLevel.city = melbourne();
    for (int i = 0; i < 50; i++) workshop.set(anyEdit(r, gSeat->hero.p, 100));
    building.may = MAY_ALL, building.copies = true;
    workshop.open = true;
  }
  long hellos = 0, in = 0;
  for (int n = 0; n < 3000; n++) {
    Host::Peer p;
    HelloS h;
    h.city = (int)gCity, h.world = worldSum(), h.name = "SOMEBODY", h.beaten = 5;
    host.hello(p, harm(packed(h)), true);
    hellos++;
    if (!p.seat) continue;
    in++;
    for (int k = 0; k < 40; k++) {
      Writer w;
      w.put(p.key, 8), w.put((uint32_t)k + 1, 4), w.put((uint32_t)r.i(3), 4);
      for (int i = 0; i < 32; i++) w.put((uint64_t)r.i(256), 1);
      KeysS keys;
      for (auto &x : keys.hits) x = (uint8_t)r.i(256);
      pass(w, keys);
      host.peers.emplace_back(new Host::Peer);
      host.peers.back()->seat = p.seat, host.peers.back()->key = p.key;
      host.packet(Addr(0, 0), harm(w.b), netNow(), true);
      host.peers.pop_back();
    }
    for (int k = 0; k < 20; k++) {
      SayS s{std::string((size_t)r.i(101), (char)r.i(256))};
      host.listen(p, harm(packed(s)), n + k);
    }
    if (gLevel.on) {
      MineS mine;
      mine.had = h, mine.own = {{1000, true}, {5, true}};
      host.brings(p, harm(packed(mine)));
      p.line.lost = false;
      for (int k = 0; k < 5; k++) {
        AskS ask = anyAsk(r);
        host.wish(p, harm(packed(ask)), n + k);
      }
      if (n % 100 == 0) {
        Level read;
        std::string why;
        check(Level::parse(gLevel.text(), read, why), "whatever is asked for, the level stays a good one: " + why);
      }
    }
    for (auto &l : chat.line)
      check(l.seat < SEATS && !l.text.empty() && l.text.size() <= Chat::LONGEST && plainText(l.text, 100) == l.text, "what is let through can be read");
    const Hero &q_ = gSeats[p.seat].hero;
    check(q_.cash >= 0 && q_.weapon >= 0 && q_.weapon < WP_N && Game::fine(q_.p), "whoever comes in is in one piece");
    if (n % 40 == 0) game.tick(true);
    standUp(gSeats[p.seat]);
  }
  printf("%ld greetings, %ld let in\n", hellos, in);
  // the guest's side: first what a real city looks like in bytes
  sitDown(gSeats[0].hero.p);
  for (int i = 0; i < 600; i++) {
    if (i % 12 == 0) press(r);
    game.tick(true);
  }
  for (int i = 0; i < 5; i++) places.coins.push_back({gSeat->hero.p, {0, 0, 0}, 5, 1, places.freeSlot()});
  castOf(0).put(C_MINA, gSeat->hero.p, 0), castOf(CAST_N - 1).put(C_MURRAY, gSeat->hero.p, 0);  // the first and the last who can be sent
  host.paint(game.cur);
  std::vector<std::vector<uint8_t>> slot;
  for (auto &s : host.world.s) slot.push_back(s.b);
  {
    SelfS me;
    me.take(host.scratch);
    me.beaten = 5;
    slot[0] = packed(me);
  }
  {
    Look l = playerLook(3), z;
    l.scale = 0;
    const std::vector<uint8_t> b = packed(l);
    Reader rd(b.data(), b.size());
    pass(rd, z);
    check(!rd.bad && z.scale >= .5f, "nobody arrives without a size");
  }
  std::vector<std::pair<int, std::vector<uint8_t>>> said;
  NamesS names;
  names.name[1] = "SOMEBODY";
  said.push_back({MSG_NAMES, packed(names)});
  for (int i : {0, 900, 4100, 4165, LOOKS - 1}) {
    LookS l{i, playerLook(3)};
    said.push_back({MSG_LOOK, packed(l)});
  }
  for (int i : {0, 60, VEH_MAX + 3}) {
    DentMsg d{i, i < VEH_MAX ? game.cur.veh_[i].gen : 0, {}};
    said.push_back({MSG_DENT, packed(d)});
  }
  auto many = [&](int type, auto v) {
    Writer w;
    list(w, v, 65535, 0);
    said.push_back({type, w.b});
  };
  many(MSG_SOUNDS, std::vector<Audio::Note>(snd.note.begin(), snd.note.begin() + 40));
  if (!fx.log.empty()) many(MSG_EFFECTS, std::vector<Fx::Call>(fx.log.begin(), fx.log.begin() + 40));
  if (!fx.marks.empty()) many(MSG_MARKS, std::vector<Fx::Mark>(fx.marks.begin(), fx.marks.begin() + 20));
  many(MSG_GONE, std::vector<GoneS>(9, {gSeat->hero.p, gTime}));
  many(MSG_SPOUT, std::vector<GoneS>(3, {gSeat->hero.p, gTime}));
  many(MSG_SPOTS, std::vector<SpotS>(9, {5, gTime}));
  many(MSG_TAKEN, std::vector<TakenS>{{3, false}, {3, true}, {12345, false}});
  DashS dash;
  dash.task = "Do something", dash.blips.resize(5), dash.lights.resize(2);
  for (auto &b : dash.blips) b.p = gSeat->hero.p, b.name = 1;
  for (auto &b : dash.lights) b.p = gSeat->hero.p, b.r = 1;
  said.push_back({MSG_DASH, packed(dash)});
  LabelS label{1, "A place"};
  said.push_back({MSG_LABEL, packed(label)});
  TricksS tricks;
  tricks.pops.resize(2), tricks.names = {"KICKFLIP", "OLLIE"}, tricks.banner = "BIG";
  said.push_back({MSG_TRICKS, packed(tricks)});
  BubbleS bubble{3, 2, "Hey!"};
  said.push_back({MSG_BUBBLE, packed(bubble)});
  Dash::Big big{"BIG", "small", 0xffffff, 3};
  said.push_back({MSG_BIG, packed(big)});
  Dash::Line line{"Dex", "Hello.", 2};
  said.push_back({MSG_LINE, packed(line)});
  ChatS words{2, "SOMEBODY", "Hello, everybody."};
  said.push_back({MSG_CHAT, packed(words)});
  SayS word{"Hello."};  // only a host should get this one
  said.push_back({MSG_SAY, packed(word)});
  Viewer::Wish wish{true, true, 1, 2};
  said.push_back({MSG_WISH, packed(wish)});
  if (gLevel.on) {
    std::vector<int> ids;
    for (const Edit &e : gLevel.list)
      if (ids.size() < 20) ids.push_back(e.id);
    ids.push_back(Level::LAST - 5);
    said.push_back({MSG_EDITED, packed(Building::told(ids, 1)[0])});
    SharedS shared = building.shared();
    said.push_back({MSG_SHARED, packed(shared)});
    AnswerS answer{1, 1000, "It is gone."};
    said.push_back({MSG_ANSWER, packed(answer)});
    many(MSG_FOUND, std::vector<TakenS>{{1000, true}, {3, true}});
  }
  host.shut();
  const Hero safe = gSeat->hero;
  guest.welcome.key = 77, guest.welcome.seat = 1, guest.welcome.t = gTime, guest.welcome.p = safe.p;
  guest.enter();
  Door door;  // a line to nobody, so that he does not take himself for alone
  check(door.open(27600 + seed) && guest.line.call(Addr(INADDR_LOOPBACK, 27600 + seed)), "a line can be laid");
  uint32_t n = 0;
  const double end = netNow() + seconds;
  int pictures = 0;
  while (netNow() < end) {
    guest.heard = netNow();
    const float t = gTime + 1 / 60.f;
    for (int k = 0; k < 40; k++) {  // packets with a true key: whoever has that can say anything
      Writer w;
      w.put(77, 8), w.put(++n, 4), w.real(const_cast<float &>(t));
      for (int i = 0; i < 6; i++) {
        const int id = r.chance(.1f) ? 0 : r.i(SLOTS);
        const std::vector<uint8_t> b = r.chance(.3f) ? slot[(size_t)id] : harm(slot[(size_t)id]);
        w.put((uint64_t)id, 2), w.put(b.size(), 2);
        w.b.insert(w.b.end(), b.begin(), b.end());
      }
      float at;
      if (r.chance(.2f)) {  // not its number: after one from far ahead all others would be too late
        std::vector<uint8_t> tail = harm({w.b.begin() + 12, w.b.end()});
        w.b.resize(12);
        w.b.insert(w.b.end(), tail.begin(), tail.end());
      }
      guest.ear.hear(w.b, 77, at, [&](int id, float a, const uint8_t *p, size_t size) { guest.slot(id, r.chance(.02f) ? r.r(-100, 1e6f) : a, p, size); });
    }
    for (int k = 0; k < 4; k++) {
      const auto &m = said[(size_t)r.i((int)said.size())];
      const std::vector<uint8_t> b = harm(m.second);
      Reader rd(b.data(), b.size());
      guest.message(r.chance(.05f) ? r.i(256) : m.first, rd);
    }
    guest.clock.heard(t, netNow());
    if (game.mode != Game::PLAY) game.mode = Game::PLAY;
    const View v = game.advance(1 / 60.f);
    game.mix();
    check(Game::fine(v.eye) && Game::fine(v.at), "the camera is somewhere");
    if (pictures++ % 5 == 0) q.draw(v, 1 / 60.f);
  }
  printf("%d pictures, %ld times something made no sense\n", pictures, guest.nonsense);
  check(guest.nonsense > 100, "damage is noticed");
  check(guest.state == Guest::IN, "he is still there");
  // and pieces of a stream that is no stream
  for (int k = 0; k < 3000; k++) {
    Tcp a;
    a.lost = false;
    a.most = 2048;
    for (int i = r.i(300); i > 0; i--) a.in.push_back((uint8_t)(r.chance(.5f) ? 0 : r.i(256)));
    int type;
    std::vector<uint8_t> b;
    for (int i = 0; i < 400 && a.hear(type, b); i++) check(b.size() <= 2048, "no message is longer than allowed");
  }
  q.end();
}
// The page for playing with others: every way through it, with pictures as NET_SHOT-name.bmp. Nothing of the player's own files is read or written.
static void testMenu(int port) {
  NetRun q;
  if (!q.begin()) return;
  const char *shot = getenv("NET_SHOT");
  auto show = [&](const char *what) {
    View v;
    for (int i = 0; i < 90; i++) v = game.advance(1 / 60.f);
    q.draw(v, 1 / 60.f, shot ? fmt("%s-%s.bmp", shot, what) : "");
  };
  auto hit = [&](int k) {
    gSeat->in = Input();
    gSeat->in.hit[k] = true;
    game.advance(1 / 60.f);
  };
  auto choose = [&](int id) {
    const auto it = front.items();
    front.sel = 0;
    while (front.sel < (int)it.size() && it[(size_t)front.sel].second != id) front.sel++;
    check(front.sel < (int)it.size(), fmt("entry %d is there", id));
    hit(K_OK);
  };
  show("title");
  choose(9);
  check(front.page == Front::NET, "the page opens");
  front.opt = 0;
  check(front.typing(), "the name can be typed");
  front.type("", true), front.type("", true), front.type("", true);
  front.type(" \x01\xc3\xa9W and a name that is much too long", false);
  check(front.name == "PLA W and a na", "the name is short and plain: " + front.name);
  hit(K_OK);
  check(front.opt == 1 && !front.typing(), "ENTER goes on to the next line");
  check(front.rows()[1].kind == Front::R_MAY, "which says who can build");
  hit(K_OK);
  check(front.notice.find("LEVELS") != std::string::npos, "without a level nobody can, and he is told: " + front.notice);
  hit(K_UP), hit(K_UP);
  check(front.typing() && front.opt == (int)front.rows().size() - 1, "up from the first line is the address");
  front.type("not an address 8.8.8.8", false);
  check(front.address == "8.8.8.8", "only numbers are taken: " + front.address);
  hit(K_OK);
  check(front.notice.find("home network") != std::string::npos, "nobody outside is called: " + front.notice);
  show("lobby");
  for (int i = 0; i < 9; i++) front.type("", true);
  front.type(fmt("127.0.0.1:%d", port), false);
  hit(K_OK);
  // As a rule he is refused at once, but the system may take its time. He is to be told after six seconds at the latest: see Guest::hear.
  const double rang = netNow();
  while (guest.state == Guest::CALLING && netNow() - rang < 8) game.advance(1 / 60.f), std::this_thread::sleep_for(std::chrono::milliseconds(2));
  printf("nobody is there: he was told after %.2f s\n", netNow() - rang);
  check(guest.state == Guest::OVER && !front.notice.empty() && !gOnline, fmt("nobody is there, and he is told, state %d: ", (int)guest.state) + front.notice);
  show("nobody");
  hit(K_PAUSE);
  check(front.page == Front::HOME, "ESC leads back");
  choose(9);
  while (front.rows()[(size_t)front.opt].kind != Front::R_OPEN) front.opt++;
  hit(K_OK);  // the usual port may be taken by a game that is really being played
  if (!host.on) {
    printf("the usual port is taken; opening another\n");
    check(host.open(front.name, port), "the city can be opened");
    front.leave();
    game.mode = Game::PLAY;
  }
  check(gOnline && game.mode == Game::PLAY, "the city is open, and he is in it");
  const float t = gTime;
  hit(K_PAUSE);
  check(game.mode == Game::PAUSE, "the menu opens");
  const vec3 p = gSeat->hero.p;
  gSeat->in.down[K_UP] = true;
  for (int i = 0; i < 60; i++) game.advance(1 / 60.f);
  gSeat->in = Input();
  check(gTime > t + .9f, "and the city does not stop");
  check(len(gSeat->hero.p - p) < 1, "but he does");
  Seat *s = sitDown(gSeat->hero.p);
  check(s, "somebody comes");
  if (s) s->name = "FRIEND";
  show("paused");
  choose(9);
  show("hosting");
  front.opt = 0;
  hit(K_OK);
  check(!gOnline && !host.on, "the city can be closed");
  show("closed");
  q.end();
}
