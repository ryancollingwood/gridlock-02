// ---- chat ----
// Host and guests of tests/net.sh write to each other, more often than a guest may, and look whether what they hear is what was said, by whom it was said.
struct ChatWatch {
  const std::string me;
  double next = 0;
  int said = 0, refused = 0;
  std::map<std::string, int> last, heard;  // by name: the number of the newest message, and how many
  std::string seen;
  explicit ChatWatch(const std::string &name) : me(name) {}
  void step(bool may, double now) {
    if (may && now > next) {
      next = now + 1.2;
      if (speak(fmt("message %d", said + 1)))
        said++;
      else
        refused++;
    }
    for (auto &l : chat.line) {
      if (l.t < 0) continue;
      l.t = -1e6f;  // read. Nobody looks at it here, so it may as well never fade in
      int n = 0;
      check(sscanf(l.text.c_str(), "message %d", &n) == 1 && n > last[l.who], "messages arrive whole and in order: " + l.who + ": " + l.text);
      check(l.who == gMen.name[l.seat] || gMen.name[l.seat].empty(), "with the name of whoever sits there: " + l.who);
      last[l.who] = n;
      heard[l.who]++;
    }
  }
  int others() const {
    int n = 0;
    for (auto &h : heard) n += h.first != me;
    return n;
  }
  void report() const {
    printf("chat: %s said %d and had to wait %d times;", me.c_str(), said, refused);
    for (auto &h : heard) printf(" heard %d of %s,", h.second, h.first.c_str());
    printf(" the last %d\n", heard.count(me) ? last.at(me) : 0);
  }
};

// One host and guests made by hand, in one program: the keys, the limits, and what is let through.
static void testChat(int port) {
  NetRun q;
  if (!q.begin()) return;
  front.leave();
  game.mode = Game::PLAY;
  check(host.open("HOST", port), "the port is free");
  Held held;
  Input &in = gSeat->in;
  auto key = [&](int code, const char *text, bool again = false) {
    DeskEvent e;
    e.kind = DeskEvent::KEY_DOWN, e.code = code, e.text = text, e.again = again;
    if (talk(e, held, in)) return true;
    if (!again) held.set(code, true, in);
    return false;
  };
  auto up = [&](int code) {
    DeskEvent e;
    e.kind = DeskEvent::KEY_UP, e.code = code;
    check(!talk(e, held, in), "letting go is for everybody");
    held.set(code, false, in);
  };
  auto letters = [&](const char *s) {  // as SDL sends them
    DeskEvent e;
    e.kind = DeskEvent::TEXT, e.text = s;
    return talk(e, held, in);
  };
  auto wait = [&](float s) {
    for (int i = 0; i < s * 60; i++) game.advance(1 / 60.f, true);
  };
  auto still = [&] {
    auto any = [](const bool *k) { return std::any_of(k, k + K_COUNT, [](bool b) { return b; }); };
    return !any(in.down) && !any(in.hit);
  };

  // the keys
  check(mapKey(Chat::KEY) < 0, "the key has no other use");
  gSeat->player->toFoot(gSeat->hero.p, 0);
  wait(1);
  vec3 p = gSeat->hero.p;
  key(13, "w");
  wait(1);
  check(len(gSeat->hero.p - p) > .5f, "W walks");
  check(key(Chat::KEY, "y") && chat.open, "Y opens the line");
  check(still(), "and what was held down is let go");
  wait(1);  // to come to a stand
  p = gSeat->hero.p;
  key(Chat::KEY, "y", true), letters("y"), key(13, "w", true), letters("w");
  check(chat.draft.empty(), "a key that was down before types nothing: " + chat.draft);
  up(Chat::KEY), up(13);
  const std::pair<int, const char *> WASD[] = {{13, "w"}, {0, "a"}, {1, "s"}, {2, "d"}};
  for (auto &k : WASD) {
    check(key(k.first, k.second), "letters are for the line");
    check(still(), "and move nobody");
    wait(.5f);
    up(k.first);
  }
  check(chat.draft == "wasd", "what is typed can be read: " + chat.draft);
  check(len(gSeat->hero.p - p) < .05f, "he stands where he stood");
  DeskEvent shift;
  shift.kind = DeskEvent::SHIFTS, shift.shift = shift.ctrl = true;
  check(talk(shift, held, in) && still(), "SHIFT is for capitals, and CTRL does not fire");
  key(51, "\x7f");
  check(chat.draft == "was", "the last letter can be taken back");
  key(6, nullptr), letters("Z"), key(6, nullptr, true), letters("Z");
  check(chat.draft == "wasZZ", "a key that is held repeats, as SDL tells it: " + chat.draft);
  key(123, "\xef\x9c\x82"), key(31, "\xc3\xb6"), key(48, "\t");
  check(chat.draft == "wasZZ", "arrows and foreign letters leave nothing");
  for (int i = 0; i < 200; i++) key(7, "x");
  check(chat.draft.size() == Chat::LONGEST, "there is an end to it");
  key(53, "\x1b");
  check(!chat.open && chat.draft.empty() && chat.line.empty() && still() && game.mode == Game::PLAY, "ESC closes the line, and nothing is said");
  key(53, "\x1b", true);
  wait(.1f);
  check(game.mode == Game::PLAY, "ESC does not open the menu as well");
  key(Chat::KEY, "y"), key(36, "\r");
  check(!chat.open && chat.line.empty(), "an empty line says nothing");
  int went = 0;
  for (int i = 0; i < 6; i++) {
    key(Chat::KEY, "y"), key(4, "h"), key(34, "i");
    key(36, "\r");
    went += !chat.open;
    if (chat.open) check(chat.hurry > 0 && chat.draft == "hi", "too fast: what he has written stays"), key(53, "");
  }
  check(went == 4 && chat.line.size() == 4 && still(), fmt("four times in ten seconds, not %d", went));
  check(chat.line[0].who == "HOST" && chat.line[0].seat == 0, "with his name");
  wait(.1f);
  check(!gSeat->keys.ok, "ENTER is not RETURN for the city");

  // what guests may do
  auto guests = [&](const char *name) {
    host.peers.emplace_back(new Host::Peer);
    Host::Peer &g = *host.peers.back();
    g.line.lost = false;
    HelloS h;
    h.city = (int)gCity, h.world = worldSum(), h.name = name;
    host.hello(g, packed(h), true);
    check(g.seat > 0, "he comes in");
    g.line.out.clear();
    return &g;
  };
  Host::Peer *a = guests("ANNA"), *b = guests("ANNA");
  auto says = [&](Host::Peer *g, const std::string &s, double now) {
    Writer w;
    std::string t = s;
    w.text(t, 60000);
    host.listen(*g, w.b, now);
  };
  auto told = [&](Host::Peer *g) {  // everything he has been told by chat
    std::vector<ChatS> all;
    Tcp t;
    t.lost = false;
    t.in.swap(g->line.out);
    int type;
    std::vector<uint8_t> m;
    while (t.hear(type, m))
      if (type == MSG_CHAT) {
        ChatS c;
        Reader r(m.data(), m.size());
        pass(r, c);
        check(!r.bad && !r.left(), "what he is told makes sense");
        all.push_back(c);
      }
    return all;
  };
  chat.line.clear();
  says(a, "  hello %s %n  ", 100);
  for (Host::Peer *g : {a, b}) {
    const auto t = told(g);
    check(t.size() == 1 && t[0].seat == a->seat && t[0].who == "ANNA" && t[0].text == "hello %s %n", "everybody hears it once, and he too");
  }
  check(chat.line.size() == 1 && chat.line[0].seat == a->seat, "the host reads it");
  says(b, "me too", 100);
  check(told(a).back().who == "ANNA 2" && told(b).size() == 1, "two of the same name are told apart");
  says(b, std::string(101, 'x'), 100), says(b, "", 100), says(b, "    ", 100);
  check(told(a).empty(), "nothing that is too long, and nothing empty");
  says(b, "a\nb\x01\xff", 100);
  check(told(a).back().text == "a?b??", "only plain letters");
  told(b);
  for (int i = 0; i < 100000; i++) says(a, "spam", 101 + i * 1e-5);
  check(told(b).size() == 7, "eight in ten seconds, and no more");
  says(b, "still here", 101);
  check(told(a).back().text == "still here", "others may speak meanwhile");
  says(a, "sorry", 112);
  check(told(b).back().text == "sorry", "and he again when he has calmed down");
  check(chat.line.size() == Chat::KEPT, "few are kept");
  {  // through the door: whoever has not said who he is has nothing to say
    const size_t n = host.peers.size();
    host.peers.emplace_back(new Host::Peer);
    Host::Peer &g = *host.peers.back();
    g.line.lost = false, g.since = netNow();
    SayS s{"let me in"};
    std::vector<uint8_t> m = packed(s);
    g.line.in = {(uint8_t)m.size(), 0, 0, MSG_SAY};
    g.line.in.insert(g.line.in.end(), m.begin(), m.end());
    host.hear(true);
    check(host.peers.size() <= n + 1 && chat.line.back().text == "sorry", "strangers are not heard");
  }

  // pictures
  chat.line.clear();
  chat.add(1, "ANNA", "Meet me at the bridge!");
  chat.add(2, "ANNA 2", "On my way. " + std::string(60, 'W') + " and then some more words");
  chat.add(0, "HOST", "ok");
  const char *shot = getenv("NET_SHOT");
  View v;
  for (int i = 0; i < 40; i++) v = game.advance(1 / 60.f, true);
  q.draw(v, .5f);
  q.draw(v, 1 / 60.f, shot ? fmt("%s-chat.bmp", shot) : "");
  key(Chat::KEY, "y");
  for (const char *c = "Has anybody seen my skateboard? I left it by the fountain, next to the hot dog stand."; *c; c++) key(7, std::string(1, *c).c_str());
  q.draw(v, 1 / 60.f, shot ? fmt("%s-typing.bmp", shot) : "");
  key(53, "");
  hud.help = true;
  for (int i = 0; i < 60; i++) game.draw(v, 1 / 60.f, q.fb, PW, PH, 1);
  q.draw(v, 1 / 60.f, shot ? fmt("%s-keys.bmp", shot) : "");
  hud.help = false;
  check(glGetError() == GL_NO_ERROR, "no OpenGL error");
  for (int i = 0; i < 60; i++) chat.draw(.5f);
  check(chat.line.front().t > chat.line.front().dur(), "after some seconds they are gone");
  host.shut();
  q.end();
}
