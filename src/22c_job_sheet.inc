// ============================================================================
//  22c. JOBS IN THE LEVEL EDITOR
//      The marks where people stand who give a job and where it leads, and the
//      sheet on which its name, pay, call and conditions are written.
// ============================================================================

// ---- marks ----
struct JobMarks {
  static int first() { return melbourne() ? JobKeys::MEL : 0; }
  static int count() { return cityWork(); }
  static const char *job(int m) { return m >= JobKeys::MEL ? QUESTS[m - JobKeys::MEL].name : DEF[m].name; }
  // The edit of the level that changes this already, or nullptr.
  static const Edit *edit(EditKind kind, int what) {
    for (const Edit &e : gLevel.list)
      if (e.kind == kind && e.what == what) return &e;
    return nullptr;
  }
  static int numberOf(const Edit &e) {  // of a stage in its job, or of a stop in its stage
    int k = 1;
    for (const Edit *q : gLevel.parts(e.of)) {
      if (q->id == e.id) break;
      k++;
    }
    return k;
  }
  static std::string name(const Edit &e) {
    if (e.kind == ED_MADE) return e.text + ": who gives it";
    if (e.kind == ED_STOP) {
      const Edit *s = gLevel.find(e.of);
      return s ? name(*s) + fmt(", place %d", numberOf(e)) : "";
    }
    if (e.kind == ED_STAGE) {
      const Edit *j = gLevel.find(e.of);
      return (j ? j->text : std::string()) + fmt(" %d: ", numberOf(e)) + STAGES[e.what].name;
    }
    if (e.kind != ED_PLACE) return std::string(job(e.what)) + ": who gives it";
    const std::string of = std::string(job(JobKeys::jobOf(e.what))) + ": ";
    if (e.what >= JobKeys::PLACE_MEL) return of + fmt("stop %d", (e.what - JobKeys::PLACE_MEL) % JobKeys::STOPS + 1);
    const JobPlaceDef &d = JobPlaces::def(e.what);
    return of + d.name + (d.n > 1 ? fmt(" %d", e.what - d.first + 1) : "");
  }
  // All of them, those that the level has moved with their number. Stops of a quest come from a seed: only those that a level has fixed have a place.
  template <class F>
  static void each(F f) {
    auto show = [&](EditKind kind, int what, vec3 p, float yaw) {
      Edit e;
      e.kind = kind, e.what = what, e.p = p, e.yaw = yaw;
      if (const Edit *q = edit(kind, what)) e = *q;
      f(e);
    };
    for (int i = 0; i < count(); i++) {
      const vec3 p = melbourne() ? missions.post[i] : DEF[i].at;
      show(ED_GIVER, first() + i, p - vec3{0, .5f, 0}, melbourne() ? missions.postYaw[i] : DEF[i].yaw);
    }
    if (melbourne()) {
      for (const Edit &e : gLevel.list)
        if (e.kind == ED_PLACE) f(e);
    } else if (cityDef().jobs)
      for (int p = 0; p < JP_N; p++)
        if (JobKeys::place(p)) show(ED_PLACE, p, jobAt(p) - vec3{0, .5f, 0}, 0);
  }
};

// ---- the sheet ----
// While it is open letters are letters, up and down choose a line, left and right what is in it. Nothing is changed before it is closed with ENTER.
struct JobSheet {
  enum About { CITY, MADE, STAGE, DECAL };  // DECAL: no job, but what is written on a wall, and in which colour
  struct Row {
    std::string what;
    std::string *text = nullptr;  // a line to type in: letters, or figures only
    size_t most = 0;
    bool figures = false, caps = false;
    int *pick = nullptr;  // or one of several
    std::vector<std::string> names;
    int id = -1;  // the job that he may have to wait for: see other
  };
  bool open = false;
  About about = CITY;
  int m = 0, row = 0;  // m: a job as in JobKeys, or the number of the edit
  std::string name, call, pay, words, time, amount, radius;
  int offered = 1, who = 0, how = 0, car = 0, place = 0, stars = 0, rivals = 0;
  std::vector<int> need;   // for each job that it could wait for: 0 or 1
  std::vector<int> other;  // which these are: numbers as in JobKeys, or those of new jobs
  bool keyed[128] = {}, stale = true;  // as in Chat: a key that was down before, like the one that opens it, types nothing until it is pressed anew

  static uint32_t cityNeeds(int m) {
    if (m >= JobKeys::MEL) return m - JobKeys::MEL == Q_COFFEE ? 0 : m - JobKeys::MEL == Q_BUS ? (1u << Q_BUS) - 1 : 1u << Q_COFFEE;
    uint32_t o = m ? 1 : 0;
    for (int n : CITY_DEF[m].need)
      if (n >= 0) o |= 1u << n;
    return o;
  }
  static std::string cityName(int m) { return m >= JobKeys::MEL ? CITY_QUESTS[m - JobKeys::MEL].name : CITY_DEF[m].name; }
  static std::string cityCall(int m) {
    const char *c = m >= JobKeys::MEL ? CITY_QUESTS[m - JobKeys::MEL].call : CITY_DEF[m].call;
    return c ? c : "";
  }
  static int cityPay(int m) { return (int)(m >= JobKeys::MEL ? CITY_QUESTS[m - JobKeys::MEL].pay : CITY_DEF[m].pay); }
  int kind() const {  // of the stage
    const Edit *e = about == STAGE ? gLevel.find(m) : nullptr;
    return e ? e->what : -1;
  }

  void begin(About a, int job) {
    about = a, m = job, row = 0, open = stale = true;
    std::fill(keyed, keyed + 128, false);
    need.clear(), other.clear();
  }
  void could(int id, bool on) { other.push_back(id), need.push_back(on); }
  void show(int job) {  // one of the city
    begin(CITY, job);
    const Edit *t = JobMarks::edit(ED_JOB, m), *c = JobMarks::edit(ED_CALL, m);
    name = t && !t->text.empty() ? t->text : cityName(m);
    call = c ? c->text : cityCall(m);
    pay = std::to_string(t && t->pay >= 0 ? t->pay : cityPay(m));
    offered = !(t && t->closed);
    const uint32_t bits = t && t->needs >= 0 ? (uint32_t)t->needs : cityNeeds(m);
    for (int i = 0; i < JobMarks::count(); i++)
      if (JobMarks::first() + i != m) could(JobMarks::first() + i, bits >> i & 1);
  }
  void show(const Edit &e) {  // something that the level has added
    if (e.kind == ED_DECAL) return begin(DECAL, e.what), words = e.text, how = e.edge, void(name = fmt("%06X", std::max(0, e.ink)));
    if (e.kind == ED_STOP) {
      if (const Edit *s = gLevel.find(e.of)) show(*s);
      return;
    }
    begin(e.kind == ED_MADE ? MADE : STAGE, e.id);
    who = e.who;
    if (about == MADE) {
      const Edit *c = JobMarks::edit(ED_CALL, m);
      name = e.text, call = c ? c->text : "", pay = std::to_string(e.pay);
      who--;  // Dex gives nothing
      for (int i = 0; i < JobMarks::count(); i++) could(JobMarks::first() + i, e.needs >> i & 1);
      for (const Edit &q : gLevel.list)
        if (q.kind == ED_MADE && q.id != m) could(q.id, std::find(e.after, e.after + AFTER, q.id) != e.after + AFTER);
      return;
    }
    words = e.text, time = std::to_string(e.time), amount = std::to_string(e.amount), radius = fmt("%.0f", e.radius);
    how = stars = e.amount, rivals = e.amount - 1, car = std::max(0, e.car);
    if (e.what == SG_FETCH) who++;  // -1: things
    place = JobMarks::numberOf(e) - 1;
  }
  std::vector<Row> rows() {
    std::vector<Row> r;
    auto text = [&](const char *what, std::string &to, size_t most, bool caps = false) { r.push_back({what, &to, most, false, caps, nullptr, {}, -1}); };
    auto figures = [&](const char *what, std::string &to, size_t most) { r.push_back({what, &to, most, true, false, nullptr, {}, -1}); };
    auto pick = [&](const std::string &what, int &to, std::vector<std::string> names, int id = -1) {
      r.push_back({what, nullptr, 0, false, false, &to, std::move(names), id});
    };
    if (about == DECAL) {
      if (Decals::lettering(m)) text("Text", words, Decals::LETTERS);
      text("Colour, six figures", name, 6, true);
      if (Decals::lettering(m)) pick("Outline", how, {"none", "dark", "white"});
      return r;
    }
    const std::vector<std::string> people(CAST_NAME, CAST_NAME + C_ROLES);
    if (about != STAGE) {
      text("Name", name, 32, true);
      text(about == MADE ? "A call before, if any" : "The call", call, 160);
      figures("Pay in dollars", pay, 6);
      if (about == CITY) pick("Offered", offered, {"no", "yes"});
      if (about == MADE) pick("Who gives it", who, std::vector<std::string>(people.begin() + 1, people.end()));
      for (size_t i = 0; i < other.size(); i++) {
        const Edit *e = other[i] >= Level::OWN ? gLevel.find(other[i]) : nullptr;
        pick(e ? e->text : other[i] >= Level::OWN ? "" : JobMarks::job(other[i]), need[i], {"no", "yes"}, other[i]);
      }
      return r;
    }
    const int k = kind();
    if (k < 0) return r;
    text(k == SG_SAY ? "What is said" : "What he is told to do", words, 160);
    if (k == SG_SAY) pick("Who says it", who, people), pick("How", how, {"where he stands", "by phone", "on the way"});
    if (k == SG_FETCH) {
      std::vector<std::string> any = people;
      any.insert(any.begin(), "THINGS");
      pick("Whom he looks for", who, any);
    }
    if (k == SG_CAR || k == SG_CHASE) {
      std::vector<std::string> cars_;
      for (int i = 0; i < (k == SG_CHASE ? 11 : CAR_KEYS); i++) cars_.push_back(VEH[i].name);
      pick("Which one", car, cars_);
    }
    if (k == SG_DRIVE) figures("How much of it must be left, %", amount, 2);
    if (k == SG_RACE) pick("Drivers against him", rivals, {"1", "2", "3"});
    if (k == SG_TRICKS) figures("Points", amount, 7);
    if (k == SG_POLICE) pick("Stars", stars, {"he has to lose them", "1", "2", "3", "4", "5"});
    if (STAGES[k].radius > 0 && k != SG_FETCH && k != SG_RACE) figures("How near, in metres", radius, 3);
    if (k != SG_SAY && k != SG_CAR && !(k == SG_POLICE && stars)) figures("Seconds, 0 for no limit", time, 4);
    std::vector<std::string> at;
    if (const Edit *e = gLevel.find(m))
      for (size_t i = 0; i < gLevel.parts(e->of).size(); i++) at.push_back(fmt("%d", (int)i + 1));
    pick("Its place in the job", place, at);
    return r;
  }
  void type(const char *s, bool erase) {
    const std::vector<Row> all = rows();
    if (row >= (int)all.size()) return;
    const Row &r = all[(size_t)row];
    if (!r.text) {
      if (s && *s == ' ') turn(1);
      return;
    }
    if (erase && !r.text->empty()) r.text->pop_back();
    for (; s && *s; s++)
      if (r.text->size() < r.most && (r.figures ? *s >= '0' && *s <= '9' : *s >= 32 && *s < 127)) *r.text += r.caps ? (char)toupper((unsigned char)*s) : *s;
  }
  void turn(int d) {
    const std::vector<Row> all = rows();
    if (row >= (int)all.size() || !all[(size_t)row].pick || all[(size_t)row].names.empty()) return;
    const int n = (int)all[(size_t)row].names.size();
    int &v = *all[(size_t)row].pick;
    v = ((v + d) % n + n) % n;
  }
  // Puts one edit in the level, or takes it out if it says nothing that the city does not say.
  static void put(std::vector<ChangeS> &o, EditKind kind, int what, Edit e, bool nothing) {
    const Edit *q = JobMarks::edit(kind, what);
    e.kind = kind, e.what = what, e.id = q ? q->id : 0;
    if (!nothing)
      o.push_back(Building::set(e));
    else if (q)
      o.push_back(Building::take(q->id));
  }
  // What has to change in the level for all that is written here, or false and why.
  bool write(std::vector<ChangeS> &o, std::string &why) const {
    const std::string n = Level::plain(name), said = Level::spoken(call);
    Edit c;
    c.text = said;
    if (about == CITY) {
      Edit t;
      uint32_t bits = 0;
      for (size_t i = 0; i < other.size(); i++) bits |= (uint32_t)need[i] << (other[i] - JobMarks::first());
      if (!n.empty() && n != Level::plain(cityName(m))) t.text = n;
      if (!pay.empty() && atoi(pay.c_str()) != cityPay(m)) t.pay = atoi(pay.c_str());
      if (bits != cityNeeds(m)) t.needs = (int)bits;
      t.closed = !offered;
      put(o, ED_JOB, m, t, t.text.empty() && t.pay < 0 && t.needs < 0 && !t.closed);
      put(o, ED_CALL, m, c, said.empty() || said == Level::spoken(cityCall(m)));
      return true;
    }
    const Edit *old = gLevel.find(m);
    if (!old) return why = "it is gone", false;
    Edit e = *old;
    if (about == MADE) {
      e.text = n, e.pay = atoi(pay.c_str()), e.who = who + 1, e.needs = 0;
      std::fill(e.after, e.after + AFTER, 0);
      int k = 0;
      for (size_t i = 0; i < other.size(); i++) {
        if (!need[i]) continue;
        if (other[i] < Level::OWN)
          e.needs |= 1 << (other[i] - JobMarks::first());
        else if (k < AFTER)
          e.after[k++] = other[i];
        else
          return why = "it can wait for four new jobs only", false;
      }
      o.push_back(Building::set(e));
      put(o, ED_CALL, m, c, said.empty());
      return true;
    }
    e.text = words;
    e.time = atoi(time.c_str());
    e.radius = (float)atoi(radius.c_str());
    if (e.what == SG_SAY || e.what == SG_FETCH) e.who = who - (e.what == SG_FETCH);
    if (e.what == SG_CAR || e.what == SG_CHASE) e.car = car;
    e.amount = e.what == SG_SAY ? how : e.what == SG_POLICE ? stars : e.what == SG_RACE ? rivals + 1 : atoi(amount.c_str());
    if (e.what == SG_POLICE && stars) e.time = 0;
    if (place != JobMarks::numberOf(e) - 1) {  // between two others, or, when there is no number left between them, all of them anew
      std::vector<const Edit *> all = gLevel.parts(e.of);
      all.erase(std::remove(all.begin(), all.end(), old), all.end());
      const size_t k = std::min((size_t)place, all.size());
      const int a = k ? all[k - 1]->order : 0, b = k < all.size() ? all[k]->order : a + 2000;
      if (b - a > 1)
        e.order = (a + b) / 2;
      else {
        std::vector<Edit> anew;
        for (size_t i = 0; i < all.size(); i++) anew.push_back(*all[i]), anew.back().order = 1000 * (int)(i + 1 + (i >= k));
        for (const Edit &q : anew) o.push_back(Building::set(q));
        e.order = 1000 * (int)(k + 1);
      }
    }
    o.push_back(Building::set(e));
    return true;
  }
  // From the keyboard; true when it is not for the game.
  bool event(const DeskEvent &e) {
    typedef DeskEvent E;
    if (!open) return false;
    if (e.kind == E::TEXT) {
      if (!stale && !e.cmd) type(e.text, false);
      return true;
    }
    if (e.kind != E::KEY_DOWN || e.cmd) return false;
    const int c = e.code;
    bool &now = keyed[c & 127];
    now |= !e.again;
    stale = !now;
    if (stale) return true;
    if (c == 36 || c == 76 || c == 53 || c == 125 || c == 126 || c == 48) return false;  // ENTER, ESC, up, down, TAB: as keys of the game
    if (c == 123 || c == 124)
      turn(c == 124 ? 1 : -1);
    else
      type(c == 51 || c == 117 ? "" : e.text, c == 51 || c == 117);
    return true;
  }
  enum End { STAYS, KEEP, LEFT };
  End step(Input &in) {
    const int n = std::max(1, (int)rows().size());
    row = (row + in.hit[K_DOWN] - in.hit[K_UP] + n) % n;
    End o = STAYS;
    if (in.hit[K_OK]) o = KEEP;
    if (in.hit[K_PAUSE]) o = LEFT;
    if (o == LEFT) open = false;
    return o;
  }
  void paint() {
    const std::vector<Row> all = rows();
    static const int SHOWN = 15;
    const int n = (int)all.size(), top = std::max(0, std::min(row - SHOWN / 2, n - SHOWN)), end = std::min(n, top + SHOWN);
    const float w = 660, x = (ink.W - w) * .5f, step = 25, left = 220, room = w - left - 24;
    std::vector<std::vector<std::string>> said((size_t)n);
    float h = 100;
    for (int i = top; i < end; i++) {
      const Row &r = all[(size_t)i];
      if (r.text && r.most > 40) said[(size_t)i] = ink.wrap(FN_BODY, 16, *r.text + (i == row ? "|" : ""), room);
      h += step + 19 * (float)(std::max<size_t>(1, said[(size_t)i].size()) - 1);
    }
    float y = std::max(16.f, (ink.H - h) * .5f);
    ink.plate(x, y, w, h, .93f);
    const Edit *e = about == CITY || about == DECAL ? nullptr : gLevel.find(m);
    ink.fit(FN_STEN, 25, x + 22, y + 28, Ink::C(Ink::CAB),
            about == CITY    ? std::string(JobMarks::job(m))
            : about == DECAL ? DECALS[m].name
            : e           ? (about == MADE ? e->text : JobMarks::name(*e))
                          : "It is gone",
            w - 44);
    y += 62;
    for (int i = top; i < end; i++) {
      const Row &r = all[(size_t)i];
      const bool on = i == row, job = r.id >= 0;
      if (on) ink.box(x + 12, y - 11, w - 24, 22, 4, Ink::C(Ink::CAB, .16f));
      const float dim = job && !*r.pick ? .6f : 1;
      if (job) ink.fit(FN_BODY, 15, x + 22, y, Ink::C(Ink::DUST), i && all[(size_t)i - 1].id < 0 ? "Only after" : "", left - 40);
      const std::string value = r.text                             ? *r.text + (on ? "|" : "")
                                : job                              ? (*r.pick ? "yes   " : "no    ") + r.what
                                : (size_t)*r.pick < r.names.size() ? r.names[(size_t)*r.pick]
                                                                   : "";
      if (!job) ink.fit(FN_BODY, 16, x + 22, y, Ink::C(on ? Ink::CAB : Ink::PAPER), r.what, left - 40);
      if (said[(size_t)i].empty())
        ink.fit(FN_BODY, 16, x + left, y, Ink::C(Ink::PAPER, dim), value, room);
      else
        for (const std::string &l : said[(size_t)i]) ink.text(FN_BODY, 16, x + left, y, Ink::C(Ink::PAPER), l), y += 19;
      y += said[(size_t)i].empty() ? step : step - 19;
    }
    float k = x + 22;
    y += 4;
    for (const auto &q : {std::pair<const char *, const char *>{"ENTER", "Keep"}, {"ESC", "Leave as it was"}, {"SPACE", "Change"}}) {
      k += ink.keys(k, y, q.first, 11) + 8;
      ink.text(FN_BODY, 15, k, y, Ink::C(Ink::PAPER), q.second);
      k += ink.width(FN_BODY, 15, q.second) + 22;
    }
    if (n > SHOWN) ink.text(FN_BODY, 14, x + w - 22, y, Ink::C(Ink::DUST), fmt("%d of %d", row + 1, n), 1);
  }
};
