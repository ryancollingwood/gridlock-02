// ============================================================================
//  22. SAVED PROGRESS
//      What a player would hate to lose, in one small text file a person can
//      read. The text is put together between two pictures, which takes
//      microseconds, and a thread of its own takes it to the disk: first
//      under another name, then moved into place, so that there is always a
//      whole one. Whatever a file says, every number is brought back into its
//      range on the way in, and what makes no sense is left out.
// ============================================================================

struct SaveData {
  uint64_t jobs = 0, guns = 1, tapes = 0, jumps = 0, races = 0, spots = 0, list = 0, known = 0;
  Big cash = 40, earned = 0, score = 0, combo = 0;  // sets of small numbers, a bit for each. list: what Lorraine still wants; known: lessons he needs no more
  int weapon = 0, ammo[WP_N] = {}, pick = 0, bought = 0, stolen = 0, crashes = 0, wrecks = 0, busts = 0, wipes = 0, told[Hud::L_N] = {}, coach[3] = {};
  std::vector<std::pair<int, unsigned>> rides;
  std::vector<std::string>
      skated;  // rides: kind and colour of what is his; skated: rails and ledges that have counted as new; coach: how far the first steps on the board are
  float armor = 0, hour = 17.1f, lap = 0, air = 0, top = 0, pin[2] = {};
  double secs = 0, way[4] = {};
  bool gone = false, asked = false, pinned = false;  // gone: the Vesper at the barricade has been taken; asked: Murray has rung about his cars
  bool music = true, shake = true, invert = false, mute = false;
  int gain = 2, sky = 0, size = 100, view[2] = {};  // the options, which outlive a game. mute: car radios stay off; size: of the menus, in percent; view: the cameras
  int quests[QUEST_N] = {};  // Melbourne: how often each was done
  Big seed = 3000;           // and what the places in them are drawn from
  std::vector<int> made;     // jobs that a level has added and he has done, the same way
  std::vector<int> own;      // tapes that a level has added and he has found, by number, in order
  std::vector<int> leaps;    // its stunt jumps that he has made, likewise
  bool begun() const { return jobs || secs >= 1; }
  // Every line of the file: written, read and compared through this one list, what matters most first.
  template <class V>
  void each(V &v) {
    v.set("jobs", jobs, DEF_N);
    if (cityDef().quests) {
      v.row("quests", quests, QUEST_N, 0, 9999);
      v.num("quest_seed", seed, 1, 999999);
    }
    v.num("cash", cash, 0, 999999999);
    v.num("seconds", secs, 0, 1e9);
    v.cars("rides", rides);
    v.num("ride", pick, 0, 31);
    v.num("murray", bought, 0, STOCK_N);
    v.num("vesper_gone", gone, 0, 1);
    v.num("murray_rang", asked, 0, 1);
    v.set("guns", guns, WP_N);
    v.row("ammo", ammo, WP_N, 0, 999);
    v.num("weapon", weapon, 0, WP_N - 1);
    v.num("armor", armor, 0, 1);
    v.set("tapes", tapes, TAPES.n());
    v.set("jumps", jumps, JUMPS.n());
    if (gLevel.on) v.list("level_tapes", own, Level::OWN, Level::LAST - 1);
    if (gLevel.on) v.list("level_jumps", leaps, Level::OWN, Level::LAST - 1);
    if (gLevel.on) v.list("level_jobs", made, Level::OWN, Level::LAST - 1);
    v.set("races", races, RACE_N);
    v.set("spots", spots, SPOT_N);
    v.num("lap", lap, 0, 3600);
    v.set("wanted", list, VK_N);
    v.num("hour", hour, 0, 23.999);
    v.num("score", score, 0, 1e12);
    v.num("combo", combo, 0, 1e12);
    v.num("earned", earned, 0, 1e12);
    v.row("meters", way, 4, 0, 1e10);
    v.num("air", air, 0, 999);
    v.num("top", top, 0, 999);
    v.num("stolen", stolen, 0, 9999999);
    v.num("crashes", crashes, 0, 9999999);
    v.num("wrecks", wrecks, 0, 9999999);
    v.num("busted", busts, 0, 9999999);
    v.num("wiped_out", wipes, 0, 9999999);
    v.names("skated", skated);
    v.set("lessons", known, Hud::L_N);
    v.row("told", told, Hud::L_N, 0, 9);
    v.row("coach", coach, 3, 0, 99);
    v.num("pinned", pinned, 0, 1);
    v.row("pin", pin, 2, -9999, 9999);
    v.num("music", music, 0, 1);
    v.num("shake", shake, 0, 1);
    v.num("invert", invert, 0, 1);
    v.num("mouse", gain, 0, 4);
    v.num("weather", sky, 0, 3);
    v.num("radio_off", mute, 0, 1);
    v.num("menu_size", size, 10, 300);
    v.row("camera", view, 2, 0, 2);
  }
  void like(const SaveData &o) {  // takes over the options
    music = o.music, shake = o.shake, invert = o.invert, mute = o.mute, gain = o.gain, sky = o.sky, size = o.size;
    std::copy(o.view, o.view + 2, view);
  }
  // What fits by itself but not together.
  void mend() {
    guns |= 1;
    for (int i = 0; i < WP_N; i++)
      if (!(guns >> i & 1)) ammo[i] = 0;
    if (!(guns >> weapon & 1)) weapon = WP_FISTS;
    if (pick >= (int)rides.size()) pick = 0;
  }
};

struct SaveOut {
  std::string s;
  void put(const char *k, const std::string &v) {
    s += k;
    s += v;
    s += '\n';
  }
  static std::string say(double v) { return fmt(v == floor(v) && fabs(v) < 1e15 ? "%.0f" : "%.7g", v); }
  static std::string say(float v) { return fmt("%.6g", v); }
  static std::string say(Big v) { return std::to_string(v); }
  static std::string say(int v) { return std::to_string(v); }
  static std::string say(bool v) { return v ? "1" : "0"; }
  void set(const char *k, uint64_t &v, int n) {
    std::string o;
    for (int i = 0; i < n; i++)
      if (v >> i & 1) o += " " + std::to_string(i);
    put(k, o);
  }
  template <class T>
  void num(const char *k, T &v, double, double) {
    put(k, " " + say(v));
  }
  template <class T>
  void row(const char *k, T *v, int n, double, double) {
    std::string o;
    for (int i = 0; i < n; i++) o += " " + say(v[i]);
    put(k, o);
  }
  void list(const char *k, std::vector<int> &v, int, int) {
    std::string o;
    for (int i : v) o += " " + say(i);
    put(k, o);
  }
  void cars(const char *k, std::vector<std::pair<int, unsigned>> &v) {
    std::string o;
    for (auto &q : v) o += fmt(" %d 0x%06x", q.first, q.second);
    put(k, o);
  }
  void names(const char *k, std::vector<std::string> &v) {
    for (auto &q : v) put(k, " " + q);
  }
};
// One line of the file. Only the field with its name looks at it.
struct SaveIn {
  static const size_t MOST = 5000;  // numbers in a list: also of tapes that have been taken out of the level since
  std::string key;
  const char *p;
  bool hit = false;
  bool mine(const char *k) { return key == k && (hit = true); }
  bool next(double &v) {
    char *e;
    v = strtod(p, &e);
    if (e == p || (*e && !isspace((unsigned char)*e)) || !(fabs(v) < 1e300)) return false;
    p = e;
    return true;
  }
  void set(const char *k, uint64_t &v, int n) {
    if (!mine(k)) return;
    v = 0;
    for (double q; next(q);)
      if (q >= 0 && q < n && q == floor(q)) v |= 1ull << (int)q;
  }
  template <class T>
  void num(const char *k, T &v, double lo, double hi) {
    double q;
    if (mine(k) && next(q)) v = (T)std::max(lo, std::min(hi, q));
  }
  template <class T>
  void row(const char *k, T *v, int n, double lo, double hi) {
    if (!mine(k)) return;
    double q;
    for (int i = 0; i < n && next(q); i++) v[i] = (T)std::max(lo, std::min(hi, q));
  }
  void list(const char *k, std::vector<int> &v, int lo, int hi) {
    if (!mine(k)) return;
    v.clear();
    for (double q; v.size() < MOST && next(q);)
      if (q >= lo && q <= hi && q == floor(q)) v.push_back((int)q);
    std::sort(v.begin(), v.end());
    v.erase(std::unique(v.begin(), v.end()), v.end());
  }
  void cars(const char *k, std::vector<std::pair<int, unsigned>> &v) {
    if (!mine(k)) return;
    v.clear();
    for (double a, b; v.size() < 32 && next(a) && next(b);)
      if (a >= 0 && a < VK_N && b >= 0 && b <= 0xffffff) v.push_back({(int)a, (unsigned)b});
  }
  void names(const char *k, std::vector<std::string> &v) {
    if (!mine(k)) return;
    std::string o;
    while (*p && (*p <= 32 || *p == 127)) p++;
    for (; *p && o.size() < 48; p++)
      if (*p >= 32 && *p < 127) o += *p;
    if (!o.empty() && v.size() < 200 && std::find(v.begin(), v.end(), o) == v.end()) v.push_back(o);
  }
};

struct Saves {
  static const int VERSION = 1;
  bool off = true, on = false, ours = false, lost = false, told = false, loud = false;
  std::string dir, last, lastIdle;
  SaveData held;
  float hour = -1, t = 0, due = -1, markT = 9;
  std::array<long, 11> seen{};  // off: nothing is read or written, as in every test that does not ask for it. on: a game is running. held: the last game that
                                // is safe. ours: that is this one, or there was none. lost: the last try to write has failed
  std::thread pen;
  std::atomic<bool> busy{false};
  std::atomic<int> result{0};
  int writes = 0;
  static inline City base = NEW_YORK;  // the city of the program that he is in, or where a map that somebody has made leads back to
  ~Saves() {
    if (pen.joinable()) pen.join();
  }  // result: 1 written, 2 not

  // Every city has a game of its own, and so has every level: what somebody finds or earns in one stays there.
  static std::string file() { return gLevel.on ? fmt("levels/%016llx.save.txt", (unsigned long long)gLevel.id) : cityDef().save + std::string(".txt"); }
  static std::string damaged() {
    return gLevel.on ? fmt("levels/%016llx.save.bad.txt", (unsigned long long)gLevel.id) : cityDef().save + std::string(".bad.txt");
  }
  static std::string normal() { return (gCity == OWN_MAP ? CITIES[base] : cityDef()).save + std::string(".txt"); }  // the game without a level
  static std::string folder() { return disk::games(); }
  static std::string text(SaveData d) {
    SaveOut o;
    o.s = fmt("GRIDLOCK 02 SAVE %d\n# Written by the game while it runs. Lines it does not know are skipped; without this file it starts from the beginning.\n",
              VERSION);
    d.each(o);
    return o.s + "end\n";
  }
  // False when this is no save at all.
  static bool parse(const std::string &s, SaveData &d) {
    int known = 0;
    bool end = false;
    for (size_t i = s.compare(0, 3, "\xef\xbb\xbf") ? 0 : 3; i < s.size() && !end;) {
      const size_t e = s.find_first_of("\r\n", i);
      const bool cut = e == std::string::npos;
      const std::string l = s.substr(i, cut ? e : e - i);
      i = cut ? s.size() : e + 1;
      const size_t a = l.find_first_not_of(" \t");
      if (a == std::string::npos || l[a] == '#') continue;
      const size_t b = std::min(l.size(), l.find_first_of(" \t", a));
      SaveIn in{l.substr(a, b - a), l.c_str() + b};
      if (in.key == "end")
        end = true;
      else if (!cut) {
        d.each(in);
        known += in.hit;
      }
    }  // a last line without an end may be half a number
    d.mend();
    return known >= 3;
  }
  static bool write(const std::string &dir, const std::string &name, const std::string &s) {
    if (dir.empty()) return false;
    const std::string to = dir + "/" + name, tmp = to + "." + std::to_string(disk::self());
    for (size_t i = 1; i < to.size(); i++)
      if (to[i] == '/') disk::folder(to.substr(0, i));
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
    bool ok = n == s.size() && disk::settle(f);
    ok = disk::shut(f) && ok && disk::move(tmp, to);
    if (!ok) disk::drop(tmp);
    return ok;
  }
  static bool read(const std::string &f, std::string &s) {
    bool plain = false;
    long long size = 0;
    if (!disk::find(f, plain, size) || !plain || size >= 1 << 18) return false;
    FILE *q = disk::read(f);
    if (!q) return false;
    s.resize((size_t)size);
    s.resize(fread(&s[0], 1, s.size(), q));
    fclose(q);
    return true;
  }
  // At the start: looks for a game to go on with and takes over its options. A file that is no save is put aside, and of one that does not come back word for
  // word (damaged, edited, from another version) there is a copy.
  void open(const std::string &d) {
    off = false;
    dir = d;
    held = SaveData();
    const std::string f = dir + "/" + file(), aside = dir + "/" + damaged();
    bool plain = false, found = false;
    long long size = 0;
    if (!dir.empty() && disk::find(f, plain, size)) {
      std::string s;
      const bool ok = read(f, s);
      SaveData q;
      const bool blank = ok && s.find_first_not_of(" \t\r\n") == std::string::npos;
      if (!ok || (!blank && !parse(s, q)))
        disk::move(f, aside);
      else if (!blank) {
        held = q;
        found = true;
        if (text(q) != s) write(dir, damaged(), s);
      }
    }
    if (std::string s; gLevel.on && !found && !dir.empty() && read(dir + "/" + normal(), s))  // the first time in a level: his options, and nothing else
      if (SaveData q; parse(s, q)) held.like(q);
    ours = !held.begun();
    on = lost = told = false;
    due = -1;
    t = 0;
    last = text(held);
    lastIdle.clear();
    options();
  }
  SaveData take() const;
  void keep(SaveData &d) const;
  void options() const;
  void apply(const SaveData &d);
  std::array<long, 11> marks() const;  // in 23_front.inc, once the menus are known
  void resume() {
    apply(held);
    start(true);
  }
  void anew();
  void start(bool o) {
    on = true;
    ours = o;
    seen = marks();
    hour = -1;
    due = -1;
    t = 0;
  }

  // Hands a new text to the pen unless nothing has changed; false while the pen is still busy. Time that passes is no change.
  bool put(bool loud_) {
    if (busy) return false;
    const SaveData d = take();
    SaveData i = d;
    i.secs = 0;
    i.hour = 0;
    const std::string s = text(d), idle = text(i);
    if (s == last || (!loud_ && idle == lastIdle)) return true;
    if (pen.joinable()) pen.join();
    last = s;
    lastIdle = idle;
    loud = loud_;
    held = d;
    ours = busy = true;
    writes++;
    pen = std::thread([this, s, to = dir, name = file()] {
      result = write(to, name, s) ? 1 : 2;
      busy = false;
    });
    return true;
  }
  // Once a picture while he plays: anything worth telling is written half a second later, the rest once a minute.
  void step(float dt) {
    if (off) return;
    if (!on) start(ours);
    markT += dt;
    if (const int r = result.exchange(0)) {
      lost = r == 2;
      if (!lost) {
        if (loud) markT = 0;
      } else {
        last.clear();
        lastIdle.clear();
        if (!told) gSeat->dash.say("NOT SAVED", "Your progress is not being kept.", 0xff5a4a, 6);
        told = true;
      }
    }
    const float h = hour < 0 ? 0 : fabsf(gEnv.hour - hour);
    hour = gEnv.hour;
    if (const auto m = marks(); m != seen || (h > .5f && h < 23.5f)) {
      seen = m;
      due = .5f;
    }
    if (due > 0) {
      if ((due -= dt) <= 0) due = put(true) ? -1 : .05f;
    } else if ((t += gGuest ? dt * 11 : dt) > 60)
      t = put(false) ? 0 : 59;
  }
  // The last word, on every way out. A new game that has hardly begun leaves the old one alone.
  void quit() {
    if (off) return;
    if (pen.joinable()) pen.join();
    if (result.exchange(0) == 2) last.clear();
    SaveData d = held;
    if (on && (ours || take().secs > 60)) d = take();
    keep(d);
    const std::string s = text(d);
    if (s != last && write(dir, file(), s)) last = s;
    off = true;
  }

  // On a phone the game may be ended while nobody looks. If it is not, it goes on.
  void rest() {
    if (off) return;
    quit();
    off = false;
  }

  // The city the player was in last, or the one named on the command line. To be called before anything else.
  static void city(int n, char **arg) {
    std::string s;
    for (int i = 1; i + 1 < n; i++)
      if (!strcmp(arg[i], "--city")) s = arg[i + 1];
    if (s.empty())
      if (FILE *f = disk::read(folder() + "/city.txt")) {
        char b[32] = {};
        s = std::string(b, fread(b, 1, sizeof b - 1, f));
        fclose(f);
      }
    if (s.compare(0, 9, "melbourne") == 0) gCity = MELBOURNE;
    base = gCity;
  }

  // ---- what the player sees of it ----
  static std::string line(const SaveData &d) {
    const int s = (int)d.secs, n = __builtin_popcountll(d.jobs);
    if (gLevel.on) {
      const int mine =
          (int)std::count_if(finds.tape.begin(), finds.tape.end(), [&](const Reel &q) { return std::binary_search(d.own.begin(), d.own.end(), q.id); });
      return gLevel.name + fmt(",  %d of %d tapes,  $", mine, finds.tapes(true)) + commas(d.cash) +
             (s < 3600 ? fmt(",  %d min", std::max(1, s / 60)) : fmt(",  %d h %d min", s / 3600, s / 60 % 60));
    }
    int m = 0;
    while (m < DEF_N && d.jobs >> m & 1) m++;
    if (cityDef().quests)
      return fmt("%d of %d quests,  %d of %d tapes,  $", (int)(QUEST_N - std::count(d.quests, d.quests + QUEST_N, 0)), (int)QUEST_N, __builtin_popcountll(d.tapes), TAPES.n()) + commas(d.cash) +
             (s < 3600 ? fmt(",  %d min", std::max(1, s / 60)) : fmt(",  %d h %d min", s / 3600, s / 60 % 60));
    return (m == DEF_N ? std::string("All jobs done") : fmt("Job %d of %d: ", n + 1, DEF_N) + DEF[m].name) + ",  $" + commas(d.cash) +
           (s < 3600 ? fmt(",  %d min", std::max(1, s / 60)) : fmt(",  %d h %d min", s / 3600, s / 60 % 60));
  }
  void mark() const {  // a small tape under the bars at the upper right
    if (markT > 1.9f || missions.job.talking()) return;
    Ink::Dim d(ink, .85f * sat(markT * 6) * sat((1.9f - markT) * 2.5f));
    const float x = ink.W - 28, y = hud.cornerY + 14, w = ink.width(FN_CAPS, 12.5f, "SAVED", .06f);
    Ink::Fx f = Hud::ol(1.8f);
    f.track = .06f;
    ink.text(FN_CAPS, 12.5f, x, y, Ink::C(Ink::PAPER), "SAVED", 1, f);
    ink.icon(IC_TAPE, x - w - 14, y, 16, Ink::C(Ink::PAPER), Hud::ol(1.6f));
    hud.take(x - w - 24, y - 9, w + 24, 18);
  }
};
static Saves saves;
