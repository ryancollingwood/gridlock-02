// ---- the quests of Melbourne, stage by stage ----
uint32_t Missions::questSeed(int q, int round) const { return seed * 7919u + (uint32_t)q * 104729u + (uint32_t)round * 1299709u; }
// On the pavement nearest to where the table puts him, looking at the road.
void Missions::questPosts() {
  for (int q = 0; q < QUEST_N; q++) {
    const vec3 want{CITY_QUESTS[q].x, 0, CITY_QUESTS[q].z};
    float best = 1e9f;
    for (auto &l : life.net.link) {
      if (l.kind != WalkNet::SIDE || l.len < 4) continue;
      const vec3 p = l.p + l.d * clampf(dot(flat(want - l.p), l.d), 1.5f, l.len - 1.5f);
      if (const float d = len2(flat(p - want)); d < best) {
        best = d;
        cityPost[q] = p + vec3{0, .5f, 0};
      }
    }
    float s;
    const int l = gMap.nearest(cityPost[q], &s);
    const vec3 w = l < 0 ? vec3{1, 0, 0} : gMap.at(l, s) - cityPost[q];
    cityYaw[q] = atan2f(w.z, w.x);
  }
}
// The kerb lane beside a place on the pavement: where a car can stop for it.
vec3 JobTools::kerbSide(vec3 p, float *yaw) {
  float s;
  int l = gMap.nearest(p, &s, {0, 0, 0}, false, 60);
  if (l < 0) return p;
  s = clampf(s, std::min(12.f, gMap.lane[l].len * .5f), std::max(gMap.lane[l].len - 12, gMap.lane[l].len * .5f));
  vec3 d;
  const vec3 q = gMap.at(l, s, &d) + vec3{0, .5f, 0};
  if (yaw) *yaw = atan2f(d.z, d.x);
  return q;
}
// Everything about a round that is left to chance, and nothing else: the same numbers always give the same plan.
QuestPlan Missions::questPlan(int q, int round) const {
  Rng d(questSeed(q, round));
  QuestPlan o;
  auto metres = [](vec3 a, vec3 b, bool bus = false) {  // by car, going on the way the lane at a leads; 0 if a bus would have to turn back in the road
    vec3 on;
    float s;
    if (const int l = gMap.nearest(a, &s); l >= 0) gMap.at(l, s, &on);
    const auto w = gMap.route(a, b, on);
    if (w.size() < 2) return 0.f;
    float l = 0;
    for (size_t i = 1; i < w.size(); i++) {
      l += len(w[i] - w[i - 1]);
      if (!bus || len2(flat(w[i] - w[i - 1])) < .01f) continue;
      float on_ = 0;
      for (size_t k = i + 1; k < w.size() && on_ < 30; k++) {
        const vec3 e = flat(w[k] - w[k - 1]);
        if ((on_ += len(e)) > 0 && dot(norm(flat(w[i] - w[i - 1])), e) < -.85f * len(e) - .01f) return 0.f;
      }
    }
    return l;
  };
  // A place r0 to r1 metres from c, at least `apart` from the ones there are, that a car can get to from `from`.
  auto spot = [&](vec3 from, vec3 c, float r0, float r1, float apart, bool road) {
    vec3 p = from;
    for (int n = 0; n < 4000; n++) {
      if (n == 2500) r0 *= .5f, r1 *= 1.5f, apart *= .5f;
      if (road) {
        const int i = d.i((int)gMap.lane.size());
        const Lane &l = gMap.lane[i];
        if (l.link || l.len < 45 || gMap.road[l.road].hw < 4.5f) continue;
        p = gMap.at(i, l.len * .5f) + vec3{0, .5f, 0};
      } else {
        const auto &l = life.net.link[d.i((int)life.net.link.size())];
        if (l.kind != WalkNet::SIDE || l.len < 4) continue;
        p = l.p + l.d * (l.len * .5f) + vec3{0, .5f, 0};
        if (gMap.nearest(p, nullptr, {0, 0, 0}, false, 14) < 0) continue;
      }
      const float D = len(flat(p - c));
      if (D < r0 || D > r1) continue;
      bool ok = true;
      for (auto &a : o.at) ok &= len2(flat(a - p)) > apart * apart;
      if (!ok) continue;
      const float m = metres(from, p, q == Q_BUS);
      if (q == Q_BUS && o.at.size() == 4 && n < 2500 && metres(p, post[Q_LOST], true) < 1) continue;  // from the last stop he goes to the station
      if (m > 1 && (m < len(flat(p - from)) * 2 + 60 || n > 2500)) break;  // not at the far end of a ring of one-way streets
    }
    return p;
  };
  const vec3 at0 = post[q];
  vec3 last = at0;
  auto fixed = [&](vec3 p) {  // a level may say where the next stop is
    const vec3 *s = stop(q, o.at.size());
    return s ? *s : p;
  };
  auto leg = [&](vec3 p, float speed, float extra, bool walk = false) {
    if (q != Q_BUS || o.at.size() < 5) p = fixed(p);
    const float D = len(flat(p - last));
    o.time.push_back((walk ? D * 1.4f : clampf(metres(last, p), D * 1.3f, D * 2 + 60)) / speed + extra);
    o.at.push_back(p);
    last = p;
  };
  switch (q) {
    case Q_COFFEE:
      for (int n = 3 + d.i(3); n > 0; n--) leg(spot(last, last, 70, 190, 60, false), 3.6f, 14, true);
      break;
    case Q_LOST:
      for (int n = 4 + d.i(3); n > 0; n--) leg(spot(last, at0, 60, 260, 55, false), 3.6f, 16, true);
      break;
    case Q_ROSA:
      for (int n = 2 + d.i(2); n > 0; n--) leg(spot(last, last, 220, 520, 150, false), 6, 35);
      break;
    case Q_UTE:
      leg(spot(last, at0, 260, 560, 0, true), 5, 60);
      static const unsigned paint[] = {0xe8641a, 0x2a7ad8, 0x1a9a4a, 0x8a2ad8, 0xd8201a};
      o.col = paint[d.i(5)];
      break;
    case Q_RACE: {
      last = kerbSide(at0);
      o.at.push_back(fixed(spot(last, last, 15, 110, 0, true)));
      last = o.at[0];
      for (int n = 5 + d.i(3); n > 0; n--) {
        vec3 best = last;
        float bs = 1e9f;
        for (int k = 0; k < 6; k++) {  // of six places the one with the straightest way to it
          const vec3 p = spot(last, last, 130, 300, 90, true);
          if (const float s = metres(last, p) / std::max(1.f, len(flat(p - last))); s < bs) bs = s, best = p;
        }
        o.at.push_back(fixed(best));
        last = o.at.back();
      }
      break;
    }
    case Q_SKATE:
      o.pick = d.i(SPOTS.n());
      if (const vec3 *s = stop(q, 0))  // the nearest of the places to skate
        for (int i = 0; i < SPOTS.n(); i++)
          if (len2(flat(SPOTS[i].p - *s)) < len2(flat(SPOTS[o.pick].p - *s))) o.pick = i;
      o.score = 2000 + 500 * d.i(5) + 500 * std::min(round, 8);
      o.at.push_back(SPOTS[o.pick].p);
      o.time.push_back(70 + 5 * d.i(5));
      break;
    case Q_THIEF:
      leg(spot(last, at0, 160, 380, 0, true), 6, 60);
      for (int n = 0; n < 6; n++) o.at.push_back(fixed(spot(o.at.back(), o.at.back(), 200, 420, 60, true)));
      static const unsigned coat[] = {0xe8e4d8, 0x7ac8d8, 0xd86a8a, 0xc8d84a};
      o.col = coat[d.i(4)];
      break;
    case Q_BUS:
      for (int n = 0; n < 5; n++) leg(spot(last, last, 150, 380, 110, false), 5, 35);
      leg(post[Q_LOST], 5, 40);
      break;
  }
  return o;
}
bool Missions::questOpen(int q) const {
  return !terms[q].closed && ((several() && q != Q_BUS) || questTurn(q));  // several players need not wait for the first coffee
}
bool Missions::questTurn(int q) const {
  if (terms[q].closed) return false;
  if (terms[q].needs >= 0) {
    uint32_t have = 0;
    for (int i = 0; i < QUEST_N; i++) have |= (uint32_t)(quests[i] > 0) << i;
    return met(terms[q].needs, have);
  }
  if (q == Q_COFFEE) return true;
  if (q != Q_BUS) return quests[Q_COFFEE] > 0 || terms[Q_COFFEE].closed;
  for (int i = 0; i < Q_BUS; i++)
    if (!quests[i] && !terms[i].closed) return false;
  return true;
}
void Job::questBegin(int q, bool again) {
  save.m = -1;
  auto go_ = [this, q, again] {
    sideBegin(QUEST);
    story = true;
    rerun = again;
    each([] { missions.my().failed = -1, missions.my().failT = 0; });  // T has nothing to try again any more
    quest = q;
    plan = missions.questPlan(q, missions.quests[q]);
    missions.host[q].on = false;
    act[0].put(QUESTS[q].who, missions.post[q], missions.postYaw[q]);
  };
  if (!again) {
    go_();
    return;
  }
  clean();
  dip([this, q, go_] {
    if (gSeat->hero.veh >= 0) {
      cars.v[gSeat->hero.veh].driver = DR_NONE;
      cars.v[gSeat->hero.veh].in = VehCtl();
    }
    const vec3 p = missions.post[q] + yawDir(missions.postYaw[q]) * 1.4f;
    W.stream(p, {0, 0, 0}, true);
    gSeat->player->toFoot(Player::freeNear(onLand(p), p.y + .5f), wrapPi(missions.postYaw[q] + PI));
    gSeat->player->board = true;
    gSeat->viewer.turnAll(gSeat->hero.yaw);
    gSeat->hero.healAll();
    police.forgive();
    go_();
  });
}
void Job::questPass() {
  const QuestDef &d = QUESTS[quest];
  const bool first = !missions.quests[quest];
  const long p = first ? d.pay : d.pay / 2;
  missions.quests[quest] = std::min(missions.quests[quest] + 1, 9999);
  int n = 0;
  for (int k : missions.quests) n += k > 0;
  pay(p);
  gSeat->dash.say("QUEST DONE", first ? fmt("%s  $%s  (%d of %d)", d.name, commas(p).c_str(), n, (int)QUEST_N) : fmt("%s, round %d  $%s", d.name,
      missions.quests[quest], commas(p).c_str()),
            0xffc020, 5);
  snd.play(SX_PASSED, .75f);
  say(d.who, d.thanks);
  if (quest == Q_BUS && first) phone(C_MINA, "You went on HOLIDAY and got eight jobs. Eight, Dex. They all want you back tomorrow, by the way.", 7);
  clean();
  cur = -1;
  story = false;
  rest(6);
}
// Who has something to do for him, on the map and on the street.
void Missions::questOffers(float dt) {
  if (gStory && awake > 2.2f && callT <= 0 && my().restT <= 0 && gSeat->dash.line.empty())
    for (int q = 0; q < QUEST_N; q++)
      if (!quests[q] && questTurn(q) && !(told >> q & 1)) {
        told |= 1u << q;
        phone(QUESTS[q].who, QUESTS[q].call);
        callT = 25;
        break;
      }
  const uint32_t free_ = idlers();
  for (int q = 0; q < QUEST_N; q++) {
    if (running(q)) {
      host[q].on = false;
      continue;
    }
    if (!questOpen(q)) {
      noOffer(host[q], dt);
      continue;
    }
    const bool again = quests[q] > 0;
    for (Seat &s : seats())
      if (free_ >> s.no() & 1) s.dash.blip(post[q], again ? 0xffa050 : 0xffd040, again ? BI_JOB : BI_MISSION, !again, QUESTS[q].name);
    const Turn turn(nearestSeat(post[q]));
    const float D = len(flat(post[q] - gSeat->hero.p));
    if (D > 150) {
      host[q].on = false;
      continue;
    }
    if (!Driver::loaded(post[q])) continue;
    CastMember &h = host[q];
    if (!h.on) {
      h.put(QUESTS[q].who, post[q], postYaw[q]);
      comesBack(h);
    }
    h.step(dt);
    if (D < 9) h.face = atan2f(gSeat->hero.p.z - h.p.z, gSeat->hero.p.x - h.p.x);
    const vec3 spot = h.p + yawDir(postYaw[q]) * 1.5f;
    beacons.add(spot, .9f, again ? 0xff8a4a : 0xffc030, !again);
    Seat *const he = idler(post[q]);
    if (!he) continue;
    const Turn his(*he);
    const bool can = gSeat->hero.mode == PM_FOOT || (gSeat->hero.mode == PM_BOARD && gSeat->sk8->st == SK_GROUND) || gSeat->hero.riding();
    if (!can || my().restT > 0 || invitation.m >= 0 || !near2(spot, gSeat->hero.p, gSeat->hero.riding() ? 5.f : 1.9f) ||
        len(gSeat->hero.v) > (gSeat->hero.riding() ? 1.5f : 6.f)) continue;
    if (gTaken > 1) {
      ask(q, QUESTS[q].name);
      continue;
    }
    if (gSeat->hero.heat > 1) {
      gSeat->dash.hint("\"Lose the police first, mate.\"", .3f);
      continue;
    }
    if (again) {
      gSeat->dash.hint(fmt("E: %s, round %d", QUESTS[q].name, quests[q] + 1), .2f);
      if (!gSeat->keys.act) continue;
      gSeat->keys.act = false;
    }
    job.questBegin(q);
    return;
  }
}

void Job::questStep(float dt) {
  static const float CAP[QUEST_N] = {0, 0, 0, 2, 0, 0, 0, 0}, EASE[QUEST_N] = {1, 1, .6f, .6f, .3f, 1, .45f, .5f};
  const QuestDef &d = QUESTS[quest];
  const QuestPlan &P = plan;
  const int n = (int)P.at.size();
  police.his().cap = st >= 2 ? CAP[quest] : 0;
  police.his().grip = 3;
  traffic.ease = EASE[quest];
  nurse(.45f);
  auto intro = [&](std::vector<Beat> b) {
    if (fresh) talk(0, std::move(b), [this] { next(); });
  };
  auto clock = [&](const char *late) {  // num[0] seconds are left
    num[0] -= dt;
    gSeat->dash.timer = std::max(0.f, num[0]);
    if (num[0] > 0) return false;
    fail(late);
    return true;
  };
  auto count = [&](const char *what, int k, int of) {
    gSeat->dash.countName = what;
    gSeat->dash.count = k;
    gSeat->dash.countMax = of;
  };
  // Somebody waits at a stop, as soon as there is a street to stand on, beside whatever is in the way. Slot 0 is whoever gave the quest.
  auto waits = [&](int slot, int who, vec3 p) -> CastMember & {
    CastMember &a = act[slot];
    if (!a.on && len2(flat(p - gSeat->hero.p)) < 120 * 120 && Driver::loaded(p)) {
      a.put(who, Player::freeNear(onLand(p), p.y + .5f), 0, missions.questSeed(quest, missions.quests[quest]) + slot);
      a.face = a.yaw = atan2f(gSeat->hero.p.z - p.z, gSeat->hero.p.x - p.x);
    }
    if (a.on && len2(flat(a.p - gSeat->hero.p)) < 81) a.face = atan2f(gSeat->hero.p.z - a.p.z, gSeat->hero.p.x - a.p.x);
    return a;
  };
  auto leaves = [&](CastMember &a, vec3 from) { a.walk(a.p + norm(flat(a.p - from) + vec3{.01f, 0, 0}) * 12, 1.7f, true); };
  float yaw = 0;
  const vec3 bay = kerbSide(missions.post[quest], &yaw);
  const bool wheels = mine() && mine()->s().cls == VC_CAR && !mine()->wrecked;

  switch (quest) {
    case Q_COFFEE: {
      if (st == 0) {
        intro({{C_GIO, "Flat white, magic, long black, and one 'whatever is trending'. They go cold in this town in about four minutes."},
               {C_DEX, "What's a magic?"},
               {C_GIO, "If you have to ask, you skate and I pour."}});
        break;
      }
      if (fresh) num[0] = P.time[0];
      if (fresh && crew & (crew - 1)) hint_("The blue light is the stop after this one. Somebody can wait there", 7);
      if (clock("That's not a flat white any more. That's soup.")) break;
      gSeat->dash.meter = sat(num[0] / P.time[cnt]);
      gSeat->dash.meterName = "HOT";
      count("CUPS", cnt, n);
      CastMember &a = [&]() -> CastMember & {
        const Turn turn(nearestIn(P.at[cnt]));  // he may be there already
        return waits(1 + cnt, C_FARE, P.at[cnt]);
      }();
      goal(a.on ? a.p : P.at[cnt], fmt("Deliver coffee %d of %d while it is hot", cnt + 1, n), 1.6f);
      if (cnt + 1 < n) nextStop(P.at[cnt + 1]);
      if (a.on && anyone([&] { return at(a.p, 3.2f) && len(gSeat->hero.v) < 7.5f; })) {
        static const char *ta[] = {"You legend.", "Is that oat? I said oat. It's fine. Is it?", "Still steaming! Tell Gio I forgive him.",
                                   "I ordered this in the nineties.", "Finally. I had to speak to a colleague."};
        gSeat->dash.talk("CUSTOMER", ta[(cnt + missions.quests[quest]) % 5]);
        pay(10 + (long)(20 * gSeat->dash.meter), "Tip");
        leaves(a, nearestIn(a.p).hero.p);
        if (++cnt == n) {
          questPass();
          break;
        }
        num[0] = std::min(num[0], 15.f) + P.time[cnt];
      }
      break;
    }

    case Q_LOST: {
      if (st == 0) {
        intro({{C_PRIYA, "A whole tour group. They followed the wrong umbrella out of the station. Their real umbrella is here, crying."},
               {C_DEX, "How will I know them?"},
               {C_PRIYA, "They're the ones looking UP. I've marked where they were last seen."}});
        break;
      }
      if (st == 1) {
        if (fresh)
          for (float s : P.time) num[0] += s;
        if (clock("The coach has left. They live here now.")) break;
        int found = (int)num[1], k = -1;
        float bd = 1e9f;
        for (int i = 0; i < n; i++) {
          if (found >> i & 1) continue;
          CastMember &a = [&]() -> CastMember & {
            const Turn turn(nearestIn(P.at[i]));  // they look for them in different places
            return waits(1 + i, C_FARE, P.at[i]);
          }();
          auto finds = [&] { return at(a.p, 2.8f) && (gSeat->hero.mode == PM_FOOT || gSeat->hero.mode == PM_BOARD || len(gSeat->hero.v) < 2); };
          if (a.on && anyone(finds)) {
            static const char *lost[] = {"Is this Sydney?", "We were told there would be a penguin.", "I have photographed the same tram nine times.",
                                         "Four seasons in one day! I only packed for two.", "Excuse me, which way is the beach? Any beach.",
                                         "I found a laneway. Then it found another laneway."};
            gSeat->dash.talk("TOURIST", lost[(i + missions.quests[quest]) % 6]);
            a.walk(missions.post[quest], 2, true);
            snd.play(SX_CHECKPOINT, .6f);
            found |= 1 << i;
            num[1] = (float)found;
            continue;
          }
          const vec3 where_ = a.on ? a.p : P.at[i];
          gSeat->dash.blip(where_, 0x7ad0ff, BI_FRIEND, true, "Lost tourist");
          if (const float D = len2(flat(where_ - gSeat->hero.p)); D < bd) bd = D, k = i;
        }
        count("FOUND", __builtin_popcount(found), n);
        if (k < 0)
          next();
        else
          goal(act[1 + k].on ? act[1 + k].p : P.at[k], "Find the lost tourists, in any order", 1.6f);
      } else {
        if (clock("The coach has left. Priya waved.")) break;
        waits(0, d.who, missions.post[quest]);
        goal(missions.post[quest], "Report to Priya at the station", 1.6f);
        if (at(missions.post[quest], 4) && len(gSeat->hero.v) < 7.5f) questPass();
      }
      break;
    }

    case Q_ROSA: {
      if (st == 0) {
        intro({{C_ROSA, "You drive on the left here. The LEFT. If I spill one meatball, I tell your mother."},
               {C_DEX, "You know my mother?"},
               {C_ROSA, "I know all the mothers."}});
        break;
      }
      if (st == 1) {
        need(0, VK_SEDAN, bay, yaw, rgb(0xb8c8b0));
        if (!wheels) {
          atWheel(0, "Get in Rosa's car, or bring another");
          break;
        }
        CastMember &a = waits(0, C_ROSA, missions.post[quest]);
        const float D = len(flat(a.p - gSeat->hero.p));
        goal(a.on ? a.p : missions.post[quest], "Pull up beside Rosa", 2);
        if (a.on && D < 11 && len(gSeat->hero.v) < 1.5f) {
          a.walk(mine()->at({-.4f, 0, mine()->local(a.p).z > 0 ? 1.5f : -1.5f}), 2.2f);
          if (D < 3 || (num[6] += dt) > 6) {
            a.on = false;
            snd.play(SX_DOOR);
            num[1] = 1;
            num[0] = P.time[0];
            num[2] = mine()->health;
            next();
          }
        }
        break;
      }
      if (!wheels) {
        if ((num[7] += dt) > 25) {
          fail("\"I have taken a tram, darling. It had opinions, but it was THERE.\"");
          break;
        }
        noGoal("Rosa is waiting: get back in a car");
        break;
      }
      num[7] = 0;
      if (clock("\"The shop has closed. I am not angry. I am DISAPPOINTED.\"")) break;
      if (const float hurt = num[2] - mine()->health; hurt > .012f) {
        num[1] -= std::min(.4f, .08f + hurt * 3);
        static const char *ow[] = {"My MEATBALLS!", "Gio's grandfather drove a tank. It was smoother.", "I felt that in my hip. The GOOD hip."};
        if (gSeat->dash.line.empty()) say(C_ROSA, ow[r.i(3)]);
      }
      num[2] = mine()->health;
      gSeat->dash.meter = sat(num[1]);
      gSeat->dash.meterName = "MEATBALLS";
      if (num[1] <= 0) {
        fail("\"Stop the car. I will walk. I will walk to YOUR MOTHER.\"");
        break;
      }
      count("STOPS", cnt, n);
      const vec3 stop = kerbSide(P.at[cnt]);
      goal(stop, std::string("Drive Rosa to ") + gMap.nameAt(stop) + ", gently", 3);
      if (at(stop, 7) && len(gSeat->hero.v) < 1.3f) {
        static const char *done_[] = {"Wait here. ...I'm back. He had no basil.", "One minute. ...She sends you a lemon.", "Don't turn the engine off. ...Go, GO."};
        if (++cnt == n) {
          questPass();
          break;
        }
        say(C_ROSA, done_[(cnt + missions.quests[quest]) % 3]);
        snd.play(SX_DOOR);
        num[0] = std::min(num[0], 20.f) + P.time[cnt];
      }
      break;
    }

    case Q_UTE: {
      if (st == 0) {
        intro({{C_BAZ, "She's a Bandit. Loud, thirsty, hates corners. We're very close."},
               {C_BAZ, "The fella who has her thinks she's his. He's got papers and everything. Ignore the papers."},
               {C_DEX, "So I'm stealing it."},
               {C_BAZ, "You're BORROWING it BACK."}});
        break;
      }
      need(0, VK_MUSCLE, P.at[0], num[5], rgb(P.col));
      if (dead(0)) {
        fail("\"That's not my car. My car had a front.\"");
        break;
      }
      if (st == 1) {
        if (fresh) kerbSide(P.at[0], &num[5]);
        goal(veh(0) ? veh(0)->p : P.at[0], std::string("Find Baz's Bandit on ") + gMap.nameAt(P.at[0]), 2);
        if (veh(0) && near2(veh(0)->p, gSeat->hero.p, 7)) {
          pull = car[0].i;
          gSeat->dash.hint("F: get in", .2f);
        }
        if (aboard(0)) next();
        break;
      }
      if (fresh) {
        police.wantAtLeast(1);
        phone(C_BAZ, "Hear that? That's her happy noise. There's a different noise too. That one's a siren. Lose it, would ya?", .5f);
      }
      if (!atWheel(0, "Get back in the Bandit")) break;
      gSeat->dash.meter = sat((veh(0)->health - .1f) / .9f);
      gSeat->dash.meterName = "BANDIT";
      goal(bay, gSeat->hero.heat > 0 ? "Lose the police, then bring the Bandit to Baz" : "Bring the Bandit to Baz", 3);
      waits(0, C_BAZ, missions.post[quest]);
      if (at(bay, 7) && len(gSeat->hero.v) < 1.5f) {
        if (gSeat->hero.heat > 0)
          gSeat->dash.hint("\"Not with THEM behind you!\" Lose the police first", .3f);
        else
          questPass();
      }
      break;
    }

    case Q_RACE: {
      if (st == 0) {
        intro({{C_SHAZ, "Three drivers, one road, no rules. One rule. Mind the trams."},
               {C_DEX, "What's a hook turn?"},
               {C_SHAZ, "You turn right from the left. Nobody knows why. It's beautiful."}});
        break;
      }
      if (st == 1) {
        need(0, VK_MUSCLE, bay, yaw, rgb(0xf0ece0));
        if (!wheels) {
          atWheel(0, "Get in Shaz's car, or bring your own");
          break;
        }
        goal(P.at[0], "Drive to the starting line", 4);
        if (!at(P.at[0], 9) || len(gSeat->hero.v) > 4 || places.busy()) break;
        next();
        dip([this] {
          if (cur != QUEST || quest != Q_RACE || !mine()) return;
          float s;
          const int l = gMap.nearest(plan.at[0], &s);
          vec3 f;
          auto grid = [&](int k) { return gMap.at(l, clampf(6 + k * 8.5f, 0, gMap.lane[l].len), &f) + vec3{0, .5f, 0}; };
          Vehicle *c = mine();
          c->p = onLand(grid(0));
          const float w = atan2f(f.z, f.x);
          c->q = qaxis({0, 1, 0}, -w);
          c->v = c->w = {0, 0, 0};
          if (gSeat->hero.veh != car[0].i) {
            if (Vehicle *o = veh(0)) o->mission = false;
            car[0] = {c->id, c->gen};
            c->mission = true;
          }
          gSeat->viewer.turn(w);
          raceStart(plan.at, 1, 12, false);
          const float quick = 15.5f + .5f * std::min(missions.quests[quest], 6);
          for (int i = 1; i < 4; i++) {
            static const unsigned col[] = {0xf5c518, 0x1a9a4a, 0xd8201a};
            const vec3 p = grid(i);
            if (need(i, VK_MUSCLE, p, atan2f(f.z, f.x), rgb(col[i - 1]))) raceFoe(i, quick + i * .8f);
          }
          traffic.restart();  // the traffic is laid out anew, thinner
          next();
        });
        break;
      }
      if (st == 2) {
        if (t > 3) next(1);  // he got out while it was dark
        break;
      }
      if (!mine() && race.count <= 0) {
        if ((num[1] += dt) > 10) regate();
        noGoal("Get back in the race!");
        break;
      }
      num[1] = 0;
      if (raceStep(dt, d.name)) {
        if (race.place == 1)
          questPass();
        else
          fail(fmt("Number %d. Shaz has given your trophy to a tram.", race.place));
      }
      break;
    }

    case Q_SKATE: {
      const TrickDef &s = SPOTS[P.pick];
      if (st == 0) {
        intro({{C_JESS, "I have a form. It has a box for 'nuisance' and a box for 'culture'. They are the same size."},
               {C_DEX, "Which one pays?"},
               {C_JESS, "Go and be culture. I'll watch from a safe, insured distance."}});
        break;
      }
      const bool board = gSeat->hero.mode == PM_BOARD || (mine() && mine()->kind == VK_BMX);
      if (st == 1) {
        goal(s.p, std::string("Take the board to ") + s.name, 3);
        if (!at(s.p, s.r * .5f)) break;
        if (board)
          next();
        else
          gSeat->dash.hint("G: get on the board", .2f);
        break;
      }
      if (fresh) {
        num[0] = P.time[0];
        num[1] = (float)gSeat->sk8->score;
        gSeat->dash.say(s.name, fmt("%s points in %.0f seconds", commas(P.score).c_str(), num[0]), 0xff8ad0, 2.5f);
        countTricks();
        each([] { gSeat->sk8->recent.clear(); });
      }
      num[0] -= dt;
      gSeat->dash.timer = std::max(0.f, num[0]);
      const Big all = tricked(num[1]);
      count("POINTS", (int)all, (int)P.score);
      noGoal("Bank the points before Jess finishes the form. Chain tricks for a multiplier");
      if (all >= P.score)
        questPass();
      else if (offSpot(dt))
        fail("You rolled off. Jess has ticked 'nuisance'.");
      else if (num[0] <= (anyone([&] { return gSeat->sk8->cb.on && onSpot(); }) ? -12.f : 0.f))
        fail(fmt("%s points short. Jess is writing 'loitering'.", commas(P.score - all).c_str()));
      break;
    }

    case Q_THIEF: {
      if (st == 0) {
        intro({{C_KEV, "Blue tin. Assorted creams. He's in a little hatchback, and he's EATING them."},
               {C_DEX, "Can't you just pull him over?"},
               {C_KEV, "With what report? 'Bickies'? Nudge him till he stops. I'll look at a bird."}});
        break;
      }
      if (st == 1) {
        need(0, VK_MUSCLE, bay, yaw, rgb(0x2a3a5a));
        if (!wheels)
          atWheel(0, "Get in Kev's own car, or bring another");
        else
          next();
        break;
      }
      Vehicle *q = [&] {
        const Turn turn(nearestIn(P.at[0]));  // whoever finds it first
        return need(1, VK_COMPACT, P.at[0], num[5], rgb(P.col));
      }();
      const auto near_ = [&] { return len(q->p - nearestIn(q->p).hero.p); };
      if (st == 2) {
        if (fresh) kerbSide(P.at[0], &num[5]);
        goal(q ? q->p : P.at[0], std::string("The hatchback was seen on ") + gMap.nameAt(P.at[0]), 3);
        if (q && near_() < 38) {
          q->driver = DR_GANG;
          q->mode = VM_SIM;
          q->engine = true;
          num[0] = 150;
          cnt = 1;
          drv[1] = Driver();
          phone(C_KEV, "That's him! He's got crumbs on his CHIN!");
          next();
        }
        break;
      }
      if (!q) {
        fail("He got away. Kev is having a dry cup of tea.");
        break;
      }
      if (clock("He finished the tin. There is no case.")) break;
      if (const float m = rammed(1)) q->health = std::max(.05f, q->health - m * .025f);
      each([&] {  // two cars beside him wear him down twice as fast
        if (mine() && len(q->p - gSeat->hero.p) < q->s().half.x + mine()->s().half.x + 1.2f)
          q->health = std::max(.05f, q->health - (len(q->v) < 3 ? .12f : .05f) * dt);
      });
      if (q->wrecked || q->health < .5f) {
        q->in = VehCtl();
        q->in.brk = 1;
        q->driver = DR_NONE;
        questPass();
        break;
      }
      if (near2(P.at[cnt], q->p, 30, 12)) cnt = cnt + 1 < n ? cnt + 1 : 1;
      drv[1].drive(*q, P.at[cnt], {0, 0, 0}, (13.f + .5f * std::min(missions.quests[quest], 6)) * (near_() > 110 ? .55f : 1.f), true, dt);
      goal(q->p, "Ram the hatchback, or box it in", 1.5f);
      gSeat->dash.meter = sat((q->health - .5f) * 2);
      gSeat->dash.meterName = "BICKIES";
      break;
    }

    case Q_BUS: {
      static const int RIDER[] = {C_GIO, C_ROSA, C_BAZ, C_JESS, C_SHAZ};
      static const char *const ON[] = {"Dex! You drive a BUS now? I'll do you a coffee the size of a bus.", "I am sitting at the front, darling. With the meatballs.",
                                       "Is this bus for sale? Asking for a mate. The mate is me.", "This is an unregistered service. I am sitting down.",
                                       "Oi! How fast does it go? No reason."};
      if (st == 0) {
        intro({{C_NORM, "Five stops. They're all waiting where they got stuck. Then back here to the station."},
               {C_DEX, "I've never driven a bus."},
               {C_NORM, "It's a tram that can panic. You'll be right."}});
        break;
      }
      need(0, VK_BUS, bay, yaw, rgb(0x2f7a4a));
      if (dead(0)) {
        fail("Norm looks at what is left of the bus. Norm has missed trams for forty years. He has never missed one like this.");
        break;
      }
      if (fresh && st == 2) num[0] = P.time[0];
      if (st == 2 && clock("Everybody walked. Norm is very quiet.")) break;
      if (!atWheel(0, st == 1 ? "Get in the bus" : "Get back in the bus")) break;
      if (st == 1) {
        next();
        break;
      }
      count("ABOARD", std::min(cnt, 5), 5);
      const vec3 stop = kerbSide(P.at[cnt]);
      if (cnt < 5) {
        CastMember &a = waits(1 + cnt, RIDER[cnt], P.at[cnt]);
        goal(stop, fmt("Pick up %s on ", CAST_NAME[RIDER[cnt]]) + gMap.nameAt(stop), 4);
        if (a.on && at(stop, 9) && len(gSeat->hero.v) < 1.5f) {
          a.on = false;
          snd.play(SX_DOOR);
          say(RIDER[cnt], ON[cnt]);
          num[0] = std::min(num[0], 25.f) + P.time[++cnt];
        }
      } else {
        goal(stop, "Take everybody to the station", 4);
        if (at(stop, 10) && len(gSeat->hero.v) < 1.5f) questPass();
      }
      break;
    }
  }
}
