// ---- jobs in a level ----------------------------------------------------------
// The tables that the scripts read are those of the city with the changes of the level on top.
void Missions::follow() {
  if (made == gLevel.version) return;
  made = gLevel.version;
  // Names and calls stay where they are while the game runs: a job, the dash and the plan keep pointers to them.
  static std::deque<std::string> texts;
  auto text = [](const std::string &s) {
    for (const std::string &t : texts)
      if (t == s) return t.c_str();
    texts.push_back(s);
    return texts.back().c_str();
  };
  vec3 stood[DEF_N];
  for (int m = 0; m < (melbourne() ? (int)QUEST_N : DEF_N); m++) stood[m] = melbourne() ? post[m] : DEF[m].at;
  std::copy(std::begin(CITY_DEF), std::end(CITY_DEF), DEF);
  std::copy(std::begin(CITY_QUESTS), std::end(CITY_QUESTS), QUESTS);
  std::copy(std::begin(cityPost), std::end(cityPost), post);
  std::copy(std::begin(cityYaw), std::end(cityYaw), postYaw);
  for (Terms &t : terms) t = Terms();
  stops.clear();
  gJobPlaces.reset();
  for (const Edit &e : gLevel.list) {
    if (!e.jobs()) continue;
    const bool mel = JobKeys::melbourne(e.what, e.kind == ED_PLACE);
    if (mel != melbourne()) continue;
    const vec3 p = e.p + vec3{0, .5f, 0};  // people and goals look for the ground below them
    if (e.kind == ED_PLACE) {
      if (mel)
        stops.push_back({e.what - JobKeys::PLACE_MEL, p});
      else
        gJobPlaces.at[e.what] = p;
      continue;
    }
    const int m = mel ? e.what - JobKeys::MEL : e.what;
    if (e.kind == ED_GIVER) {
      if (mel)
        post[m] = p, postYaw[m] = e.yaw;
      else
        DEF[m].at = p, DEF[m].yaw = e.yaw;
    } else if (e.kind == ED_CALL)
      (mel ? QUESTS[m].call : DEF[m].call) = text(e.text);
    else {
      terms[m] = {e.closed, e.needs};
      if (e.pay >= 0) (mel ? QUESTS[m].pay : DEF[m].pay) = e.pay;
      if (!e.text.empty()) (mel ? QUESTS[m].name : DEF[m].name) = text(e.text);
    }
  }
  for (int m = 0; m < (melbourne() ? (int)QUEST_N : DEF_N); m++)
    if (len2(stood[m] - (melbourne() ? post[m] : DEF[m].at)) > 0) host[m].on = false;  // he goes to his new place
}
// What the level has put where a job needs room, and places that lie in the water or away from every road. It is a warning: whoever makes the level should try
// the job. Whether somebody can really get there, nobody knows.
std::vector<Missions::Trouble> Missions::troubles() const {
  std::vector<Trouble> o;
  if (!gLevel.on) return o;
  const int N = melbourne() ? (int)QUEST_N : DEF_N;
  auto say = [&](int m, const std::string &why) {
    if (!terms[m].closed) o.push_back({m, std::string(melbourne() ? QUESTS[m].name : DEF[m].name) + ": " + why});
  };
  auto look = [&](int m, vec3 p, float R, const std::string &what, bool moved, bool car) {
    for (const Edit &e : gLevel.list) {
      if (!e.solid()) continue;
      const Edit::Box b = e.box();
      if (b.y1 < p.y - .6f || b.y0 > p.y + 2) continue;  // places are given a little above the ground
      const vec3 f = yawDir(e.yaw), q = p - b.p;
      const float u = std::max(0.f, fabsf(dot(q, f)) - b.hx), v = std::max(0.f, fabsf(-q.x * f.z + q.z * f.x) - b.hz);
      if (u * u + v * v > R * R) continue;
      say(m, "something stands in the way of " + what);
      break;
    }
    if (!moved) return;
    if (waterY(p.x, p.z) > p.y) say(m, what + " is under water");
    if (car && gMap.nearest(p, nullptr, {0, 0, 0}, false, 40) < 0) say(m, "no road leads to " + what);
  };
  for (int m = 0; m < N; m++) {
    const vec3 p = melbourne() ? post[m] : DEF[m].at;
    look(m, p, .6f, "whoever gives it", len2(p - (melbourne() ? cityPost[m] : CITY_DEF[m].at)) > 0, false);
  }
  if (melbourne()) {
    for (const auto &s : stops) {
      const int q = s.first / JobKeys::STOPS;
      look(q, s.second, 1.5f, fmt("stop %d", s.first % JobKeys::STOPS + 1), true, q != Q_SKATE);
    }
  } else
    for (const JobPlaceDef &d : JOB_PLACES)
      for (int i = 0; i < d.n; i++) {
        const vec3 p = jobAt(d.first + i);
        const std::string what = "\"" + std::string(d.name) + "\"" + (d.n > 1 ? fmt(" %d", i + 1) : "");
        look(d.job, p, d.first == JP_RAIL ? 0 : 2, what, len2(p - d.at[i]) > 0, d.first != JP_RAIL);
      }
  // E goes to one of two who stand side by side, and nobody gets at the other. In New York the city has such pairs itself, and shows one job at a time (rival).
  auto where = [&](int m) { return melbourne() ? post[m] : DEF[m].at; };
  auto was = [&](int m) { return melbourne() ? cityPost[m] : CITY_DEF[m].at; };
  for (int m = 0; m < N; m++)
    for (int n = 0; n < m; n++)
      if (const float D = len(where(m) - where(n)); !terms[n].closed && D < 5 && len(was(m) - was(n)) > 5 && (melbourne() || D > .9f))
        say(m, std::string("he stands too close to whoever gives ") + (melbourne() ? QUESTS[n].name : DEF[n].name));
  // Jobs that wait for each other are never offered.
  uint32_t can = 0;
  for (int n = 0; n < N; n++)
    for (int m = 0; m < N; m++) {
      bool ok = terms[m].closed || terms[m].needs < 0;
      if (terms[m].needs >= 0) ok = (terms[m].needs & ~can) == 0;
      if (ok && !melbourne() && terms[m].needs < 0 && !terms[m].closed)
        for (int k : DEF[m].need) ok &= k < 0 || can >> k & 1;
      can |= (uint32_t)ok << m;
    }
  for (int m = 0; m < N; m++)
    if (!(can >> m & 1)) say(m, "it waits for a job that waits for it");
  return o;
}
