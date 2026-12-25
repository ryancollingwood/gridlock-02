// ---- which of them are real --------------------------------------------------
// Metres from p to where the nearest player will be in t seconds.
inline float Traffic::ahead(vec3 p, float t) {
  float d = INF;
  for (const Seat &s : seats()) d = std::min(d, len(p - (s.hero.p + flat(s.hero.v) * t)));
  return d;
}
// The nearest drivers hold slots in `cars`. Either side of the border looks the same, so this may happen in plain sight.
inline void Traffic::promote() {
  int other = 0;
  for (auto &v : cars.v) other += v.on && !slot[v.id];
  const int room = std::max(0, vehicleSlots() - keep() - other), most = std::max(0, room - std::min(kerb, room / 3));
  static std::vector<std::pair<float, int>> o;
  o.clear();
  for (int i = 0; i < AG; i++) {
    Agent &a = ag[i];
    if (!a.on) continue;
    float d = ahead(a.p, .7f);
    if (a.car >= 0) d = a.st != T_DRIVE || cars.v[a.car].health < .97f || cars.v[a.car].dent >= 0 ? d * .4f : d * .85f;
    if (d < 150)
      o.push_back({d, i});
    else if (a.car >= 0)
      o.push_back({1e4f + d, i});
  }
  std::sort(o.begin(), o.end());
  int left = most;
  for (auto &e : o) {
    Agent &a = ag[e.second];
    if (e.first < 1e4f && left > 0) {
      left--;
      continue;
    }
    if (a.car < 0) continue;
    Vehicle &v = cars.v[a.car];
    if (a.st != T_DRIVE || v.health < .97f || v.dent >= 0 || v.broken || v.driver < 0) {
      if (e.first > 90 && !seen(a.p))
        drop(a);
      else
        left--;
      continue;
    }
    slot[a.car] = 0;
    cars.remove(a.car);
    a.car = -1;
  }
  left = most;
  for (auto &e : o) {
    if (left-- <= 0 || e.first >= 1e4f) break;
    Agent &a = ag[e.second];
    if (a.car >= 0) continue;
    if (cars.vacant() <= keep()) break;
    if (a.at != tick && a.st == T_DRIVE) {
      move(e.second, (tick - a.at) * DT);
      a.at = tick;
    }
    int i = cars.spawn(a.kind, a.p, atan2f(a.dir.z, a.dir.x), VM_RAIL, a.col);
    if (i < 0) break;
    Vehicle &v = cars.v[i];
    v.gen = a.gen;
    v.driver = a.drv;
    v.engine = VEH[a.kind].cls != VC_BICYCLE;
    a.car = i;
    slot[i] = a.gen;
    for (int k = 0; k < 4; k++) v.spin[k] = a.odo / v.s().wheelR, v.contact[k] = true;
    sync(e.second, DT);
  }
}
// The kerb. A space keeps its car; when somebody drives it away the space stays empty for a while.
inline void Traffic::nearby() {
  bool gone = false;
  for (const Seat &s : seats()) gone |= len(flat(s.hero.p - round[s.no()].spotMid)) > 9;
  if (gone) {
    near_.clear();
    for (const Seat &s : seats()) {
      const vec3 c = round[s.no()].spotMid = s.hero.p;
      for (int a = -7; a <= 7; a++)
        for (int b = -7; b <= 7; b++)
          for (int i : spotBin[(((int)floorf(c.x / 40) + a) & 63) * 64 + (((int)floorf(c.z / 40) + b) & 63)])
            if (len(flat(spot[i].p - c)) < 262) near_.push_back(i);
    }
    if (gTaken > 1) {  // each once
      for (size_t i = 0; i < spot.size(); i++)
        if (spot[i].car >= 0) near_.push_back((int)i);  // or one that a player left by jumping away would be forgotten
      std::sort(near_.begin(), near_.end());
      near_.erase(std::unique(near_.begin(), near_.end()), near_.end());
    }
  }
}
inline void Traffic::parked() {
  nearby();
  int other = 0, moving = 0;
  for (auto &v : cars.v)
    if (v.on) {
      if (!slot[v.id])
        other++;
      else if (slot[v.id] < PARKED)
        moving++;
    }
  const int room = std::max(0, vehicleSlots() - keep() - other), most = std::max(0, std::min(room - moving, std::max(room / 3, 6)));
  static std::vector<std::pair<float, int>> o;
  o.clear();
  for (int i : near_) {
    Spot &k = spot[i];
    if (k.car >= 0) {
      Vehicle &v = cars.v[k.car];
      if (!v.on || v.gen != PARKED + i) {
        slot[k.car] = 0;
        k.car = -1;
        k.gone = gTime;
        continue;
      }
      if (v.mode != VM_PARKED || v.driver >= 0 || v.stolen || v.mission || v.health < .97f || v.dent >= 0 || len(flat(v.p - k.p)) > .4f) {
        if (v.driver < 0 && Player::wanted(k.car)) continue;
        slot[k.car] = 0;
        stray.push_back({k.car, v.gen, gTime});
        k.car = -1;
        k.gone = gTime;
        continue;
      }
    } else if (gTime - k.gone < 900)
      continue;
    if (i < (int)barred.size() && barred[i]) {  // the space keeps its number: guests know it by that
      if (k.car >= 0) {
        slot[k.car] = 0;
        cars.remove(k.car);
        k.car = -1;
      }
      continue;
    }
    float d = INF;
    for (const Seat &s : seats()) d = std::min(d, len(flat(k.p - (s.hero.p + flat(s.hero.v) * .5f))));
    for (auto &v : cars.v)
      if (v.on && v.mode == VM_SIM && !Player::rides(v.id) && dot(v.v, v.v) > 9) d = std::min(d, len(flat(k.p - v.p - v.v * .4f)) + 8);
    if (k.car >= 0) d *= .85f;
    if (d < 70 || k.car >= 0) o.push_back({d, i});
  }
  std::sort(o.begin(), o.end());
  kerb = 0;
  for (auto &e : o) kerb += e.first < 55;
  for (size_t e = 0; e < o.size(); e++) {
    Spot &k = spot[o[e].second];
    if ((int)e < most && o[e].first < 70) continue;
    if (k.car >= 0) {
      slot[k.car] = 0;
      cars.remove(k.car);
      k.car = -1;
    }
  }
  for (size_t e = 0; e < o.size() && (int)e < most; e++) {
    Spot &k = spot[o[e].second];
    if (k.car >= 0 || o[e].first >= 70) continue;
    if (cars.vacant() <= keep()) break;
    const vec3 p = k.p;
    const float R = VEH[k.kind].half.x;
    bool taken = false;
    for (const Seat &s : seats()) taken |= len(flat(s.hero.p - p)) < 1.2f && !s.hero.riding();
    for (auto &v : cars.v)
      if (v.on && fabsf(v.p.y - p.y) < 3 && len(flat(v.p - p)) < 9) {
        vec3 l = v.local(p), h = v.s().half;
        taken |= fabsf(l.x) < h.x + R * .9f && fabsf(l.z) < h.z + VEH[k.kind].half.z * .8f;
      }
    if (taken) continue;
    const int i = cars.spawn(k.kind, p, k.yaw, VM_PARKED, k.col);
    if (i < 0) break;
    cars.v[i].gen = PARKED + o[e].second;
    cars.v[i].locked = k.locked;
    k.car = i;
    slot[i] = PARKED + o[e].second;
  }
  // what was ours once and stands about: taken away when nobody can see it any more
  for (size_t i = 0; i < stray.size();) {
    Vehicle &v = cars.v[stray[i].car];
    if (!v.on || v.gen != stray[i].gen) {
      stray[i] = stray.back();
      stray.pop_back();
      continue;
    }
    if (isPlayer(v.driver) || v.mission || Player::anyone(stray[i].car)) {
      stray[i].t = gTime;
      i++;
      continue;
    }
    const Hero &h = nearestSeat(v.p).hero;
    const float d = len(flat(v.p - h.p)), t = gTime - stray[i].t;
    if (v.driver == DR_NONE && !v.stolen && !v.wrecked && t > 14 && d < 120 && h.heat <= 0 && dot(v.v, v.v) < .1f && v.health > .35f &&
        (v.s().cls != VC_CAR || v.up().y > .6f) && len(v.p - h.p) > 4 && fetch(v.id)) {
      stray[i] = stray.back();
      stray.pop_back();
      continue;
    }
    const bool own = v.stolen && !v.wrecked, many = stray.size() > (own ? 14u : v.wrecked ? 4u : 8u);
    if ((v.driver <= DR_CIVIL || isPlayer(v.driver)) &&
        ((own ? d > 260 && t > 90 : d > 110 && t > 6) || (many && (own ? d > 110 : d > 22) &&
                                                          t > (own         ? 90
                                                               : v.wrecked ? 15
                                                                           : 40))) &&
        !seen(v.p)) {
      cars.remove(stray[i].car);
      stray[i] = stray.back();
      stray.pop_back();
      continue;
    }
    i++;
  }
}
