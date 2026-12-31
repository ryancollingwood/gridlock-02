// ---- building together ----
// The host keeps the level. Whoever wants to change it asks him, he himself too; he decides, and everybody is told how the things look now that have changed.
// A thing travels as its line of the level file, so that there is one place that knows its fields and their limits.
static uint32_t lineSum(const std::string &s) {
  uint32_t h = 2166136261u;
  for (char c : s) h = (h ^ (uint8_t)c) * 16777619u;
  return h;
}
struct ChangeS {
  int id = 0;           // 0: a new one
  bool there = true;    // false: it goes
  uint32_t saw = 0;     // what it was when he decided to change it: lineSum of its line
  std::string line;     // how it is to be
};
template <class IO>
static void pass(IO &io, ChangeS &c) {
  io.whole(c.id, 4, 0, Level::LAST);
  io.flag(c.there);
  io.whole(c.saw, 4);
  io.raw(c.line, Level::BLOCK);
  if (IO::READS)
    for (char &k : c.line)
      if (((uint8_t)k < 32 && k != '\n') || (uint8_t)k > 126) k = '?';
}
// What somebody wants. HOLD: nobody else may change that thing until he lets go. ARRIVE: he has done with building and wants to stand there. TRY: a new job.
// MAP: land, roads or houses. OBJECT: the first change has the name of a new object, as its line; the others are the shapes and copies that become it, by
// number, or shapes that are not in the level yet, and then a line that says where a copy is to stand. APART: a copy becomes shapes again. LAND: all of the map, his own is another.
enum Want { WANT_CHANGE, WANT_UNDO, WANT_REDO, WANT_HOLD, WANT_FREE, WANT_ARRIVE, WANT_TRY, WANT_MAP, WANT_LAND, WANT_OBJECT, WANT_APART, WANT_N };
struct AskS {
  static const int MOST = 32;
  int no = 0, what = WANT_CHANGE, id = 0, from = 0;
  vec3 p;
  float yaw = 0;
  std::vector<ChangeS> change;
  MapStep step;
};
template <class IO>
static void pass(IO &io, Stroke &s) {
  io.whole(s.tool, 1, 0, Stroke::TOOLS - 1);
  place(io, s.p);
  place(io, s.q);
  io.real(s.R);  // Shaping::sane knows the limits
  io.real(s.amount);
  io.whole(s.cover, 1, 0, MC_COUNT - 1);
  io.real(s.till);
  io.real(s.depth);
  io.whole(s.fixed, 1, 0, 1);
  io.flag(s.walks);
}
template <class IO>
static void pass(IO &io, vec2 &p) {
  io.real(p.x);
  io.real(p.y);
  if (!(fabsf(p.x) < 4000 && fabsf(p.y) < 4000)) p = {0, 0};
}
template <class IO>
static void pass(IO &io, Blocks::Spot &s) {
  io.whole(s.i, 2, 0, CellMap::MOST - 1);
  io.whole(s.j, 2, 0, CellMap::MOST - 1);
  io.whole(s.lo, 2, 0, CellMap::HIGHEST - 1);
}
template <class IO>
static void pass(IO &io, MapStep &s) {
  io.whole(s.what, 1, 0, MapStep::WHATS - 1);
  io.whole(s.id, 4, 0, 1 << 30);
  io.whole(s.type, 1, 0, 31);
  list(io, s.dab, MapStep::DABS, 38);
  list(io, s.p, MapStep::POINTS, 8);
  list(io, s.spot, MapStep::SPOTS, 6);
  if (s.what == MapStep::GIVE) io.raw(s.bytes, MapStep::BYTES);
  if (s.what != MapStep::HOUSE) return;
  io.whole(s.look.high, 2, 0, 4000);
  io.whole(s.look.glass, 1, -1, 100);
  io.whole(s.look.tint, 1, -1, 5);
  io.whole(s.look.wall, 4, -1, MapHouse::PAINTED | 0xffffff);
}
template <class IO>
static void pass(IO &io, AskS &q) {
  io.whole(q.no, 4, 0, 1 << 30);
  io.whole(q.what, 1, 0, WANT_N - 1);
  io.whole(q.id, 4, 0, Level::LAST);
  io.whole(q.from, 1, 0, STAGES_MOST - 1);
  place(io, q.p);
  angle(io, q.yaw);
  list(io, q.change, AskS::MOST, 11);
  if (q.what == WANT_MAP) pass(io, q.step);
}
struct StepS {  // the host has done this, for that seat
  int seat = 0;
  MapStep step;
};
template <class IO>
static void pass(IO &io, StepS &q) {
  io.whole(q.seat, 1, 0, SEATS - 1);
  pass(io, q.step);
}
struct LandS {
  uint32_t sum = 0;
};
template <class IO>
static void pass(IO &io, LandS &q) {
  io.whole(q.sum, 4);
}
struct AnswerS {
  int no = 0, id = 0;  // id: of the last thing, or 0: it was refused
  std::string why;
  bool later = false;  // not sent: the answer comes when the step of the map has been done
};
template <class IO>
static void pass(IO &io, AnswerS &q) {
  io.whole(q.no, 4, 0, 1 << 30);
  io.whole(q.id, 4, 0, Level::LAST);
  io.text(q.why, 160);
}
// How some things are now. seat: who did it.
struct EditedS {
  static const int MOST = 100;
  int seat = 0, next = Level::OWN;
  bool all = false;  // the last part of the whole level, for somebody who has just come
  std::vector<ChangeS> change;
};
template <class IO>
static void pass(IO &io, EditedS &q) {
  io.whole(q.seat, 1, 0, SEATS - 1);
  io.whole(q.next, 4, Level::OWN, Level::LAST);
  io.flag(q.all);
  list(io, q.change, EditedS::MOST, 11);
}
enum May { MAY_NOBODY, MAY_HOST, MAY_ALL, MAY_N };  // who can build while others play
struct SharedS {
  int may = MAY_HOST;
  bool copies = false;
  int held[SEATS] = {};  // what each has in his hand
  std::string name;
};
template <class IO>
static void pass(IO &io, SharedS &q) {
  io.whole(q.may, 1, 0, MAY_N - 1);
  io.flag(q.copies);
  for (int &i : q.held) io.whole(i, 4, 0, Level::LAST);
  io.text(q.name, 32);
}
// What a guest brings along from his own saved game of this level. Money and weapons of his normal game stay there.
struct MineS {
  HelloS had;
  std::vector<TakenS> own;
};
template <class IO>
static void pass(IO &io, MineS &q) {
  pass(io, q.had);
  list(io, q.own, Level::FINDS * 2, 5);
}

struct Building {
  typedef std::function<void(int id, const std::string &why)> Then;
  static constexpr double IDLE = 60, PATIENCE = 5;  // seconds: until a thing is let go that nobody moves, and until a guest gives up waiting
  int may = MAY_HOST;
  bool copies = false;  // whether the others can take a copy of the level home
  int held[SEATS] = {};
  double since[SEATS] = {};
  std::vector<AskS> out;  // a guest: what is still to be sent
  int no = 0, waits = 0;  // and the number of the question that he waits for
  double asked = 0;
  Then then;
  bool whole = false;  // a guest: all of the level has arrived
  // The land is held by area: where somebody has just been at work nobody else is, for a moment.
  static constexpr double FRESH = 4;
  struct Plot {
    vec2 lo{0, 0}, hi{0, 0};
    double at = -99;
    bool meets(const Plot &o) const { return lo.x < o.hi.x && hi.x > o.lo.x && lo.y < o.hi.y && hi.y > o.lo.y; }
    void add(vec2 p, float R) {
      if (hi.x <= lo.x) lo = hi = p;
      lo = {std::min(lo.x, p.x - R), std::min(lo.y, p.y - R)}, hi = {std::max(hi.x, p.x + R), std::max(hi.y, p.y + R)};
    }
  } plot[SEATS];
  static Plot plotOf(const MapStep &s) {
    Plot o;
    for (const Stroke &q : s.dab) {
      o.add({q.p.x, q.p.z}, q.R);
      if (q.tool == Stroke::RAMP) o.add({q.q.x, q.q.z}, q.R);
    }
    for (const Blocks::Spot &q : s.spot) o.add({cellMap().X0 + q.i + .5f, cellMap().Z0 + q.j + .5f}, 2);
    if (s.what == MapStep::SWAP || (s.what == MapStep::EARTH && (s.type == Earth::SWAP || s.type == Earth::TOUCH || s.type == Earth::HOLE))) {  // anywhere
      const float x = (float)cellMap().X0, z = (float)cellMap().Z0;
      return o.lo = {x, z}, o.hi = {x + cellMap().GX, z + cellMap().GZ}, o;
    }
    if (s.what == MapStep::MOULD) return o;  // its stroke is in it already
    if (s.what == MapStep::TUNNEL) {
      if (s.p.size() == 4)
        for (int i = 0; i < 2; i++) o.add(s.p[(size_t)i], std::min(20.f, s.p[3].x + 2));
      return o;
    }
    if (s.what == MapStep::EARTH && s.type == Earth::CELLS) {
      for (size_t i = 1; i < s.p.size(); i++) o.add(s.p[i], 2);
      return o;
    }
    if (s.what == MapStep::EARTH) return s.p.size() == 4 ? o.add(s.p[0], std::min(60.f, len(s.p[1]))), o : o;
    if (s.what == MapStep::CUT || s.blocky()) return s.p.size() == 3 ? o.add(s.p[0], std::min(60.f, len(s.p[1]))), o : o;
    if (s.partly() && s.what != MapStep::LOOSE) {  // from where, and to where; how large it is one knows only when its turn has come
      int sum;
      BlockPart::Put q;
      if (!s.putting(sum, q)) return o;
      if (s.carries()) o.add(s.p[0], s.p.size() == 8 ? std::min(60.f, len(s.p[1])) : 30);
      for (int i : {0, q.times - 1}) o.add({cellMap().X0 + q.x + 20.f + (float)i * q.dx, cellMap().Z0 + q.z + 20.f + (float)i * q.dz}, 40);
      return o;
    }
    if (s.what == MapStep::HOUSE) return s.p.size() == 2 ? o.add(s.p[0], 4 + std::min(60.f, std::max(s.p[1].x, s.p[1].y))), o : o;
    if (s.what == MapStep::DECK) {
      if (s.p.size() == 3)
        for (int i = 0; i < 2; i++) o.add(s.p[(size_t)i], std::min(20.f, s.p[2].x));
      return o;
    }
    if (s.what == MapStep::TREE)
      return s.p.size() == 3 ? s.id && !s.type ? o.add(s.p[0], 2), o.add(s.p[1], 2) : o.add(s.p[1], 2), o : o;
    for (size_t i = 0; i < (s.what == MapStep::HIGH_ROAD ? s.p.size() / 2 : s.p.size()); i++) o.add(s.p[i], 12);  // what follows there are heights
    if (s.what == MapStep::DRAIN || s.what == MapStep::SURFACE)  // all of the pond
      if (const CellRect r = MapRoom::reach(cellMap(), s); !r.none())
        for (vec2 q : {vec2{(float)r.i0, (float)r.j0}, vec2{r.i1 + 1.f, r.j1 + 1.f}}) o.add({cellMap().X0 + q.x, cellMap().Z0 + q.y}, 1);
    return o;
  }

  // Whether that player can build. Alone he always can.
  bool lets(int seat) const { return seat ? may == MAY_ALL : !gOnline || may != MAY_NOBODY; }
  static std::string nameOf(int seat) {
    const std::string &s = gGuest ? gMen.name[seat] : gSeats[seat].name;
    return s.empty() ? "Somebody" : s;
  }
  int holder(int id, int but) const {  // who else has it, or -1
    for (int i = 0; i < SEATS; i++)
      if (id && i != but && held[i] == id) return i;
    return -1;
  }
  static uint32_t sum(int id) {
    const Edit *e = gLevel.find(id);
    return e ? lineSum(Level::line(*e)) : 0;
  }
  static ChangeS set(const Edit &e) {
    Edit q = e;
    if (!q.id) q.id = Level::OWN;  // any number will do there
    return {e.id, true, sum(e.id), Level::line(q)};
  }
  static ChangeS take(int id) { return {id, false, sum(id), ""}; }

  // ---- the host ----
  std::string free(int id, int seat, bool all) const {  // "", or who has it. all: also what goes with it
    std::vector<int> v = all ? gLevel.with(id) : std::vector<int>{id};
    for (int i : v)
      if (const int k = holder(i, seat); k >= 0) return nameOf(k) + " has it in hand";
    return "";
  }
  // Everything is checked anew: what a guest sends can be anything.
  // later: called with the answer when that has to wait for the map; only then.
  AnswerS decide(int seat, const AskS &q, Then later = nullptr) {
    AnswerS a;
    a.no = q.no;
    auto map = [&](const MapStep &q) {
      Writer w;  // as it arrives at the others, rounded: everybody has to do exactly the same
      MapStep s = q;
      pass(w, s);
      Reader r(w.b.data(), w.b.size());
      s = MapStep();
      pass(r, s);
      mapRoom.ask(seat, std::move(s), [later, seat](bool ok, const std::string &why) {
        if (ok) {
          workshop.as(seat);
          workshop.undone.clear();
          workshop.as(0);
        }
        if (later) later(ok, why);
      });
      a.later = true;
      return a;
    };
    auto no_ = [&](const std::string &why) { return a.why = why, a; };
    if (!gLevel.on) return no_("there is no level here");
    if (q.what == WANT_FREE) return held[seat] = 0, a.id = 1, a;
    if (!lets(seat)) return no_(may == MAY_NOBODY ? "building is switched off" : "only the host can build");
    const double now = netNow();
    switch (q.what) {
      case WANT_HOLD: {
        const Edit *e = gLevel.find(q.id);
        if (!e) return no_("it is gone");
        if (e->locked) return no_("it is locked");
        if (const std::string w = free(q.id, seat, false); !w.empty()) return no_(w);
        held[seat] = q.id, since[seat] = now;
        a.id = q.id;
        return a;
      }
      case WANT_CHANGE: {
        std::vector<Workshop::Change> c;
        for (const ChangeS &s : q.change) {
          Workshop::Change k;
          k.there = s.there;
          std::string why;
          if (s.there && !Level::one(s.line, k.e, why)) return no_(why);
          k.e.id = s.id;
          const Edit *old = gLevel.find(s.id);
          if (s.there && (old ? k.e.of != old->of && (old->part() || k.e.part() || old->kind == ED_STAND) : k.e.kind == ED_OBJECT)) return no_("it is something else");
          if (s.id) {
            if (!old) return no_("it is gone");
            if (sum(s.id) != s.saw) return no_("somebody else has just changed it");
            if (const std::string w = free(s.id, seat, !s.there); !w.empty()) return no_(w);
          } else if (!s.there)
            return no_("it is gone");
          c.push_back(k);
        }
        workshop.as(seat);
        a.id = workshop.set(c);
        a.why = a.id || !workshop.why ? "" : workshop.why;
        workshop.as(0);
        if (a.id) held[seat] = 0, mapRoom.undone[seat].clear();
        return a;
      }
      case WANT_OBJECT: {
        Edit head, stand;
        std::string why;
        if (q.change.empty() || !Level::one(q.change[0].line, head, why) || head.kind != ED_OBJECT) return no_(why.empty() ? "it has no name" : why);
        std::vector<int> ids;
        std::vector<Edit> fresh;
        for (size_t i = 1; i < q.change.size(); i++) {
          const ChangeS &s = q.change[i];
          if (s.id) {
            if (!gLevel.find(s.id)) return no_("it is gone");
            if (sum(s.id) != s.saw) return no_("somebody else has just changed it");
            if (const std::string w = free(s.id, seat, false); !w.empty()) return no_(w);
            if (std::find(ids.begin(), ids.end(), s.id) == ids.end()) ids.push_back(s.id);
            continue;
          }
          Edit k;
          if (!Level::one(s.line, k, why)) return no_(why);
          if (k.kind == ED_STAND)
            stand = k;
          else if (k.part())
            fresh.push_back(k);
          else
            return no_("only shapes can become an object");
        }
        if (ids.empty() == fresh.empty() || (ids.empty() && stand.kind != ED_STAND)) return no_("there is nothing in it");
        workshop.as(seat);
        a.id = workshop.gather(head.text, ids, fresh, stand);
        a.why = a.id || !workshop.why ? "" : workshop.why;
        workshop.as(0);
        if (a.id) held[seat] = 0, mapRoom.undone[seat].clear();
        return a;
      }
      case WANT_APART: {
        if (const std::string w = free(q.id, seat, false); !w.empty()) return no_(w);
        workshop.as(seat);
        a.id = workshop.scatter(q.id);
        a.why = a.id || !workshop.why ? "" : workshop.why;
        workshop.as(0);
        if (a.id) held[seat] = 0, mapRoom.undone[seat].clear();
        return a;
      }
      case WANT_MAP: {
        if (!MapRoom::can()) return no_("only a map that somebody has made can be shaped");
        if (q.step.what >= MapStep::BACK) return no_("that is not possible");
        if (q.step.what == MapStep::GIVE) return map(q.step);  // it changes nothing yet
        Plot p = plotOf(q.step);
        p.at = now;
        for (int i = 0; i < SEATS; i++)
          if (i != seat && now - plot[i].at < FRESH && plot[i].meets(p)) return no_(nameOf(i) + " is at work there");
        plot[seat] = p;
        return map(q.step);
      }
      case WANT_UNDO:
      case WANT_REDO: {
        const long at = ++Workshop::steps;
        if (!mapRoom.waiting(seat)) return takeBack(seat, q, at, false, later);
        mapRoom.after([this, seat, q, at, later] {  // only then is it known what he did last
          const AnswerS a = takeBack(seat, q, at, true, later);
          if (later && !a.later) later(a.id, a.why);
        }, seat);
        a.later = true;
        return a;
      }
      case WANT_ARRIVE: {
        if (!seat || !gSeats[seat].viewer.builds) return no_("he does not build");
        held[seat] = 0;
        const Turn turn(gSeats[seat]);
        const Area in = cityEdge();
        const vec3 p{clampf(q.p.x, in.x0, in.x1), clampf(q.p.y, -20, 390), clampf(q.p.z, in.z0, in.z1)};
        gSeat->viewer.builds = false;
        arrive(p, q.yaw);
        a.id = 1;
        return a;
      }
      case WANT_TRY:
        if (!missions.tryOut(q.id, q.from, seat)) return no_("it has no stages, or he is busy");
        a.id = q.id;
        return a;
    }
    return no_("that is not possible");  // WANT_LAND: Host::wish knows what to do
  }
  // Undo or redo of whichever he did last before he asked (at): something of the level, or of the map. first: nothing that waits comes before it.
  AnswerS takeBack(int seat, const AskS &q, long at, bool first, const Then &later) {
    AnswerS a;
    a.no = q.no;
    const bool undo = q.what == WANT_UNDO;
    workshop.as(seat);
    const auto &from = undo ? workshop.done : workshop.undone;
    const auto old = std::find_if(from.rbegin(), from.rend(), [&](const Workshop::Step &s) { return s.at < at; });  // what he has put there since does not count
    const long thing = old == from.rend() ? 0 : old->at;
    const auto &v = undo ? mapRoom.done[seat] : mapRoom.undone[seat];
    if (MapRoom::can() && !v.empty() && v.back().at > thing) {
      workshop.as(0);
      MapStep s;
      s.what = undo ? MapStep::BACK : MapStep::AGAIN;
      const Then t = [later](bool ok, const std::string &why) {
        if (later) later(ok, why);
      };
      first ? mapRoom.next(seat, s, t, at) : mapRoom.ask(seat, s, t);
      a.later = true;
      return a;
    }
    std::string w = thing && old != from.rbegin() ? "you have put something there since" : "";
    if (thing && w.empty())
      for (const auto &s : from.back().was)
        if (w.empty()) w = free(s.first.id, seat, false);
    workshop.why = nullptr;
    if (thing && w.empty()) a.id = undo ? workshop.undo() : workshop.redo();
    if (a.id) (undo ? workshop.undone : workshop.done).back().at = at;  // what he asks for next counts from when he asked for this
    a.why = !w.empty() ? w : workshop.why ? workshop.why : "";
    workshop.as(0);
    held[seat] = 0;
    return a;
  }
  // Puts whoever has his turn into the street.
  static void arrive(vec3 p, float yaw) {
    if (gSeat->no() == 0) W.stream(p, {0, 0, 0}, true);
    Player &him = *gSeat->player;
    him.toFoot(Player::freeNear(p, p.y + 1), yaw);
    him.board = true;
    him.well = gSeat->hero.p;
    gSeat->viewer.turnAll(yaw);
  }
  // Whoever does nothing lets go, and so does whoever has left. Somebody else may take away what one holds only as part of a job.
  void step() {
    for (int i = 0; i < SEATS; i++)
      if (held[i] && ((i && !gSeats[i].here) || !lets(i) || netNow() - since[i] > IDLE || !gLevel.find(held[i]))) held[i] = 0;
  }
  void left(int seat) {
    held[seat] = 0;
    plot[seat] = Plot();
    mapRoom.done[seat].clear(), mapRoom.undone[seat].clear(), mapRoom.given[seat] = MapRoom::Given();
    workshop.past.erase(seat);
  }
  SharedS shared() const {
    SharedS s;
    s.may = may, s.copies = copies;
    std::copy(held, held + SEATS, s.held);
    s.name = gLevel.name;
    return s;
  }
  // The things with these numbers as they are now, in parts that fit into a message.
  // What is gone comes first, then whatever others belong to: they may not arrive in the same message.
  static int rank(const Edit &e) { return e.kind == ED_MADE || e.kind == ED_OBJECT ? 0 : e.kind == ED_STAGE || e.kind == ED_SHAPE ? 1 : 2; }
  static const size_t FILLED = 48000;  // letters in one message, which can take 65536 bytes (Tcp::LONGEST)
  static std::vector<EditedS> told(std::vector<int> ids, int seat) {
    auto of = [](int id) {
      const Edit *e = gLevel.find(id);
      return e ? rank(*e) : -1;
    };
    std::stable_sort(ids.begin(), ids.end(), [&](int a, int b) { return of(a) < of(b); });
    std::vector<EditedS> o(1);
    size_t bytes = 0;
    for (int id : ids) {
      const Edit *e = gLevel.find(id);
      const std::string s = e ? Level::line(*e) : "";
      if (o.back().change.size() >= (size_t)EditedS::MOST || bytes + s.size() > FILLED) o.emplace_back(), bytes = 0;
      bytes += s.size() + 16;
      o.back().change.push_back({id, e != nullptr, 0, s});
    }
    for (EditedS &q : o) q.seat = seat, q.next = gLevel.next;
    return o;
  }

  // ---- whoever builds ----
  // then: called with the answer, for the host at once.
  bool busy() {
    if (waits && netNow() - asked > PATIENCE) {
      waits = 0;
      const Then t = std::move(then);
      then = nullptr;
      if (t) t(0, "the host does not answer");
    }
    return waits != 0;
  }
  void ask(AskS q, Then t = nullptr) {
    size_t bytes = 0;
    for (const ChangeS &c : q.change) bytes += c.line.size() + 16;
    if (bytes > FILLED) return t ? t(0, "that is too much at once") : void();
    if (!gGuest) {
      const AnswerS a = decide(0, q, t);
      if (t && !a.later) t(a.id, a.why);
      return;
    }
    if (t && busy()) return t(0, "the host has not answered yet");
    q.no = ++no;
    if (t) waits = no, asked = netNow(), then = std::move(t);
    out.push_back(std::move(q));
  }
  void change(std::vector<ChangeS> c, Then t) {
    AskS q;
    q.change = std::move(c);
    ask(std::move(q), std::move(t));
  }
  void want(int what, int id = 0, Then t = nullptr) {
    AskS q;
    q.what = what, q.id = id;
    ask(std::move(q), std::move(t));
  }

  // ---- a guest ----
  void answered(const AnswerS &a) {
    if (a.no != waits) return;
    waits = 0;
    const Then t = std::move(then);
    then = nullptr;
    if (t) t(a.id, a.why);
  }
  // False when it makes no sense. What goes goes first, and a job comes before its stages, whatever the order it was told in.
  bool heard(EditedS &q) {
    std::vector<Edit> come;
    bool ok = true;
    for (const ChangeS &c : q.change) {
      Edit e;
      std::string why;
      if (c.id < Level::OWN || c.id >= Level::LAST)
        ok = false;
      else if (!c.there)
        Workshop::put(c.id, {Edit(), false});
      else if (Level::one(c.line, e, why) && e.id == c.id)
        come.push_back(e);
      else
        ok = false;
    }
    std::stable_sort(come.begin(), come.end(), [&](const Edit &a, const Edit &b) { return rank(a) < rank(b); });
    for (const Edit &e : come)
      if (gLevel.room(e))
        ok = false;
      else
        Workshop::put(e.id, {e, true});
    gLevel.next = std::max(gLevel.next, q.next);
    whole |= q.all;
    return ok;
  }
};
static Building building;
