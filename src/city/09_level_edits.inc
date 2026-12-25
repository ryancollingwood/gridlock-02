// ---- changing a level ---------------------------------------------------------
// The rules, without a screen: the editor, the tests and one day a host use the same. Every change goes through here, reaches the loaded city at once and can
// be undone.
struct Workshop {
  struct Step {
    std::vector<std::pair<Edit, bool>> was, now;  // each edit it touched, before and after; false: it was not there
  };
  static const size_t KEEP = 500;
  std::vector<Step> done, undone;
  const char *why = nullptr;  // why the last change was refused
  bool dirty = false;         // something is not in the file yet

  static void put(int id, const std::pair<Edit, bool> &to) {
    const Edit *q = gLevel.find(id);
    const Edit old = q ? *q : Edit();
    const bool had = q;
    if (to.second)
      gLevel.set(to.first);
    else if (had)
      gLevel.unset(id);
    W.change(had ? &old : nullptr, to.second ? &to.first : nullptr);
  }
  void add(Step s) {
    done.push_back(std::move(s));
    if (done.size() > KEEP) done.erase(done.begin());
    undone.clear();
    dirty = true;
  }
  // Puts e into the level: a new one if it has no number yet, and else in the place of the one with that number. Returns its number, or 0 and why.
  int set(Edit e) {
    if ((why = Level::check(e)) || (why = gLevel.room(e))) return 0;
    const Edit *old = e.id ? gLevel.find(e.id) : nullptr;
    if (e.id && !old) return why = "it is gone", 0;
    if (!e.id && gLevel.next >= Level::LAST) return why = "the level is full", 0;
    if (old && *old == e) return e.id;
    Step s;
    if (!e.id) e.id = gLevel.next++;
    s.was.push_back({old ? *old : e, old != nullptr});
    s.now.push_back({e, true});
    put(e.id, s.now[0]);
    add(std::move(s));
    return e.id;
  }
  bool take(int id) {
    const Edit *old = gLevel.find(id);
    if (!old) return why = "it is gone", false;
    Step s;
    s.was.push_back({*old, true});
    s.now.push_back({*old, false});
    put(id, s.now[0]);
    add(std::move(s));
    return true;
  }
  bool undo() { return back(done, undone, false); }
  bool redo() { return back(undone, done, true); }
  bool back(std::vector<Step> &from, std::vector<Step> &to, bool again) {
    if (from.empty()) return false;
    Step s = std::move(from.back());
    from.pop_back();
    for (auto &q : again ? s.now : s.was) put(q.first.id, q);
    to.push_back(std::move(s));
    return dirty = true;
  }
};
static Workshop workshop;
