// ============================================================================
//  22c. JOBS IN THE LEVEL EDITOR
//      The marks where people stand who give a job and where it leads, and the
//      sheet on which its name, pay, call and conditions are written.
// ============================================================================

// ---- marks ----
struct JobMarks {
  static int first() { return melbourne() ? JobKeys::MEL : 0; }
  static int count() { return melbourne() ? (int)QUEST_N : DEF_N; }
  static const char *job(int m) { return m >= JobKeys::MEL ? QUESTS[m - JobKeys::MEL].name : DEF[m].name; }
  // The edit of the level that changes this already, or nullptr.
  static const Edit *edit(EditKind kind, int what) {
    for (const Edit &e : gLevel.list)
      if (e.kind == kind && e.what == what) return &e;
    return nullptr;
  }
  static std::string name(const Edit &e) {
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
    } else
      for (int p = 0; p < JP_N; p++)
        if (JobKeys::place(p)) show(ED_PLACE, p, jobAt(p) - vec3{0, .5f, 0}, 0);
  }
};

// ---- the sheet ----
// While it is open letters are letters, and the arrows choose. Nothing is changed before it is closed with ENTER.
struct JobSheet {
  enum Row { NAME, CALL, PAY, OFFERED, NEEDS };  // from NEEDS on one for each other job
  bool open = false;
  int m = 0, row = 0;  // m as in JobKeys
  std::string name, call, pay;
  bool closed = false;
  uint32_t needs = 0;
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
  int self() const { return m % JobKeys::MEL; }
  int rows() const { return NEEDS + JobMarks::count() - 1; }
  int other(int r) const { return r - NEEDS + (r - NEEDS >= self()); }  // the job that this row is about

  void show(int job) {
    m = job, row = 0, open = stale = true;
    std::fill(keyed, keyed + 128, false);
    const Edit *t = JobMarks::edit(ED_JOB, m), *c = JobMarks::edit(ED_CALL, m);
    name = t && !t->text.empty() ? t->text : cityName(m);
    call = c ? c->text : cityCall(m);
    pay = std::to_string(t && t->pay >= 0 ? t->pay : cityPay(m));
    closed = t && t->closed;
    needs = t && t->needs >= 0 ? (uint32_t)t->needs : cityNeeds(m);
  }
  void type(const char *s, bool erase) {
    std::string *to = row == NAME ? &name : row == CALL ? &call : row == PAY ? &pay : nullptr;
    if (!to) {
      if (s && *s == ' ') flip();
      return;
    }
    if (erase && !to->empty()) to->pop_back();
    for (; s && *s; s++)
      if (row == PAY ? *s >= '0' && *s <= '9' && pay.size() < 6 : *s >= 32 && *s < 127 && to->size() < (row == NAME ? 32u : 160u))
        *to += row == NAME ? (char)toupper((unsigned char)*s) : *s;
  }
  void flip() {
    if (row == OFFERED) closed = !closed;
    if (row >= NEEDS) needs ^= 1u << other(row);
  }
  // Puts one edit in the level, or takes it out if it says nothing that the city does not say.
  static bool put(EditKind kind, int what, Edit e, bool nothing) {
    const Edit *q = JobMarks::edit(kind, what);
    e.kind = kind, e.what = what, e.id = q ? q->id : 0;
    if (nothing) return !q || workshop.take(q->id);
    return workshop.set(e) != 0;
  }
  bool write() {
    Edit t, c;
    const std::string n = Level::plain(name), said = Level::spoken(call);
    if (!n.empty() && n != Level::plain(cityName(m))) t.text = n;
    if (!pay.empty() && atoi(pay.c_str()) != cityPay(m)) t.pay = atoi(pay.c_str());
    if (needs != cityNeeds(m)) t.needs = (int)needs;
    t.closed = closed;
    c.text = said;
    return put(ED_JOB, m, t, t.text.empty() && t.pay < 0 && t.needs < 0 && !closed) &&
           put(ED_CALL, m, c, said.empty() || said == Level::spoken(cityCall(m)));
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
      flip();
    else
      type(c == 51 || c == 117 ? "" : e.text, c == 51 || c == 117);
    return true;
  }
  enum End { STAYS, DONE, REFUSED, LEFT };
  End step(Input &in) {
    const int n = rows();
    row = (row + in.hit[K_DOWN] - in.hit[K_UP] + n) % n;
    End o = STAYS;
    if (in.hit[K_OK]) o = write() ? DONE : REFUSED;
    if (in.hit[K_PAUSE]) o = LEFT;
    if (o == DONE || o == LEFT) open = false;
    return o;
  }
  void paint() const {
    const float w = 640, x = (ink.W - w) * .5f, step = 27, room = w - 210;
    const auto said = ink.wrap(FN_BODY, 16, call + (row == CALL ? "|" : ""), room);
    const int lines = std::max(1, (int)said.size());
    const float h = 92 + step * (float)(rows() + 1) + 20 * (float)(lines - 1) + 34;
    float y = std::max(20.f, (ink.H - h) * .5f);
    ink.plate(x, y, w, h, .93f);
    ink.fit(FN_STEN, 25, x + 22, y + 28, Ink::C(Ink::CAB), JobMarks::job(m), w - 44);
    y += 64;
    auto line = [&](int r, const std::string &what, const std::string &value, bool dim = false) {
      const bool on = r == row;
      if (on) ink.box(x + 12, y - 12, w - 24, 24, 4, Ink::C(Ink::CAB, .16f));
      ink.fit(FN_BODY, 16, x + 22, y, Ink::C(on ? Ink::CAB : Ink::PAPER, dim ? .65f : 1), what, 160);
      if (r != CALL) ink.fit(FN_BODY, 16, x + 188, y, Ink::C(Ink::PAPER, dim ? .65f : 1), value + (on && r < OFFERED ? "|" : ""), room);
    };
    line(NAME, "Name", name), y += step;
    line(CALL, "The call", "");
    for (const std::string &s : said) ink.text(FN_BODY, 16, x + 188, y, Ink::C(Ink::PAPER), s), y += 20;
    if (said.empty()) y += 20;
    y += step - 20;
    line(PAY, "Pay in dollars", pay), y += step;
    line(OFFERED, "Offered", closed ? "no" : "yes"), y += step;
    ink.text(FN_CAPS, 14, x + 22, y, Ink::C(Ink::DUST), "What must be done before"), y += step;
    for (int r = NEEDS; r < rows(); r++, y += step) {
      const bool on = needs >> other(r) & 1;
      line(r, on ? "yes" : "no", JobMarks::job(JobMarks::first() + other(r)), !on);
    }
    float k = x + 22;
    y += 6;
    for (const auto &q : {std::pair<const char *, const char *>{"ENTER", "Keep"}, {"ESC", "Leave as it was"}, {"SPACE", "Yes or no"}}) {
      k += ink.keys(k, y, q.first, 11) + 8;
      ink.text(FN_BODY, 15, k, y, Ink::C(Ink::PAPER), q.second);
      k += ink.width(FN_BODY, 15, q.second) + 22;
    }
  }
};
