// ---- what the law knows ----
int Police::witness(vec3 p) {  // 0: nobody saw it, 1: passers-by, 2: the police
  if (heli.on && !heli.down && len(heli.p - p) < 90) return 2;
  for (auto &n : a)
    if (n.on && !n.out && n.role != AR_THUG && len(n.p - p) < 55 && W.clear(eye(n), p + vec3{0, 1.2f, 0})) return 2;
  for (auto &c : cars.v)
    if (c.on && c.kind == VK_POLICE && isOther(c.driver) && len(c.p - p) < 70 && W.clear(c.p + vec3{0, 1.3f, 0}, p + vec3{0, 1.2f, 0})) return 2;
  return life.witness(p, 34) > 0;
}
void Police::crime(float stars, int least, vec3 p, bool certain) {
  if (his().cap <= 0) return;
  const int w = certain ? 2 : witness(p);
  if (w == 0 || gSeat->hero.dead || gSeat->hero.busted) return;
  if (w == 1) {
    for (auto &q : his().calls) {
      q.stars = std::min(1.5f, q.stars + stars * .5f);
      q.least = std::max(q.least, std::min(least, 2) - 1);
      return;
    }
    his().calls.push_back({r.r(2.5f, 5.f), stars * .75f, std::max(1, least - 1), p});
    return;
  }  // somebody runs to a phone
  raise(stars, least);
  his().last = p;
  spotted();
}
void Police::spotted() {
  his().unseen = 0;
  his().evade = std::max(0.f, his().evade - .35f);
  his().last = gSeat->hero.p;
  his().known = gSeat->hero.riding() && gSeat->hero.veh >= 0 ? cars.v[gSeat->hero.veh].gen + 1 : 0;
}
void Police::clear() {
  gSeat->hero.heat = his().shown = 0;
  his().evade = his().unseen = 0;
  his().calls.clear();
  his().armed = his().fought = 0;
  gSeat->dash.search = false;
  for (int i = 0; i < UNITS; i++)
    if (u[i].on && u[i].law && u[i].prey == gSeat->no() && u[i].task != Squad::PATROL) {
      u[i].task = Squad::LEAVE;
      u[i].t = 0;
      u[i].pilot.reset();
      if (cars.v[u[i].car].on) cars.v[u[i].car].siren = false;
    }
  for (auto &n : a)
    if (n.on && n.role != AR_THUG && n.prey == gSeat->no()) {
      n.hold = 0;
      if (n.job == Actor::POST) n.job = Actor::HUNT;
    }
}
void Police::hear() {
  for (auto &e : gEvents.last) {
    const bool me = isPlayer(e.by);
    const Turn turn(me ? seatOf(e.by) : *gSeat);
    const Vehicle *c = e.who >= 0 && e.who < VEH_MAX ? &cars.v[e.who] : nullptr;
    auto once = [&](int k, float t) {
      if (his().crimeT[k] > 0) return false;
      his().crimeT[k] = t;
      return true;
    };
    if (e.type == EV_PED_HIT && e.who >= NPC_N && e.who < NPC_ALL) {
      Actor &n = a[e.who - NPC_N];
      const bool gun = me && his().armed > 9.5f, car = gTime - n.struck > .03f;
      if (!n.on) continue;
      if (car) {
        vec3 v = isPlayer(e.by) && gSeat->hero.riding() ? gSeat->hero.v : norm(flat(n.p - e.p) + vec3{.01f, 0, 0}) * e.mag;
        hit(e.who - NPC_N, n.p + vec3{0, .7f, 0}, norm(flat(v) + vec3{.001f, 0, 0}) * e.mag + vec3{0, .15f * e.mag, 0},
            std::max(0.f, e.mag - 2.5f) * (e.by == DR_COP && n.role != AR_THUG ? .015f : .07f));
      }
      if (me && n.role != AR_THUG) {
        his().fought = 7;
        crime(car ? .55f : gun ? .6f : .4f, gun ? 3 : 2, e.p, true);
      }
    } else if (e.type == EV_PED_HIT && me && e.who >= 0 && e.who < NPC_N) {
      const bool car = gSeat->hero.riding();
      if (car ? e.mag > 2.5f && once(0, .5f) : once(0, .4f)) crime(car ? .5f : his().armed > 9.5f ? .8f : .35f, his().armed > 9.5f ? 2 : 1, e.p);
    } else if (e.type == EV_SHOT && me) {
      his().armed = 10;
      if (once(1, 1.5f)) crime(.3f, 2, e.p);
      if (heli.on && !heli.down) {
        vec3 d = heli.p - e.p;
        float t = dot(d, gSeat->player->aimDir);
        if (t > 0 && len(d - gSeat->player->aimDir * t) < 2.6f) {
          heli.hp -= gSeat->hero.weapon == WP_SMG ? .035f : .07f;
          fx.sparks(heli.p, gSeat->player->aimDir * -2.f, 4);
          snd.play(SX_RICO, .3f);
          crime(.2f, 4, e.p, true);
        }
      }
    } else if (e.type == EV_JACK && me) {
      crime(.9f, 1, e.p);
      if (c && c->kind == VK_POLICE) crime(.5f, 2, e.p, true);
    } else if (e.type == EV_ENTER && me && c && c->kind == VK_POLICE && !c->stolen)
      crime(.5f, 2, e.p);
    else if (e.type == EV_CRASH && me && c && c->driver == DR_COP && c->id != gSeat->hero.veh && e.mag > 3) {
      vec3 cv = c->v;
      for (auto &q : u)
        if (q.on && q.car == c->id) cv = q.was;
      vec3 d = norm(flat(c->p - gSeat->hero.p) + vec3{1e-3f, 0, 0});
      const float mine = dot(his().heroV, d), his = -dot(cv, d);
      if (mine > 3 && mine > his + 1 && once(2, 1.6f)) crime(e.mag > 9 ? .4f : .22f, 1, e.p, true);
    } else if (e.type == EV_CRASH && me && c && c->id != gSeat->hero.veh && e.mag > 7 && once(3, 3) && witness(e.p) == 2)
      crime(.3f, 1, e.p);
    else if (e.type == EV_WRECKED && me && c)
      crime(c->driver == DR_COP || c->siren ? 1.f : .8f, c->driver == DR_COP || c->siren ? 3 : 2, e.p, c->driver == DR_COP);
    if (e.type == EV_EXPLODE)
      for (int k = 0; k < LAW_N; k++)
        if (a[k].on) {
          vec3 d = a[k].p + vec3{0, .9f, 0} - e.p;
          float l = len(d);
          if (l < 8) hit(k, a[k].p + vec3{0, .8f, 0}, norm(d) * (12 - l) + vec3{0, 4, 0}, 1.3f - l * .13f);
        }
  }
}
void Police::watch(float dt) {
  for (float &t : his().crimeT) t = std::max(0.f, t - dt);
  his().armed = gSeat->hero.weapon >= WP_PISTOL && gSeat->player->aiming ? std::max(his().armed, 4.f) : std::max(0.f, his().armed - dt);
  his().fought = std::max(0.f, his().fought - dt);
  his().talkT -= dt;
  for (size_t i = 0; i < his().calls.size();)
    if ((his().calls[i].t -= dt) <= 0) {
      Hunt::Report q = his().calls[i];
      his().calls.erase(his().calls.begin() + (long)i);
      float h0 = gSeat->hero.heat;
      if (!gSeat->hero.dead && !gSeat->hero.busted) raise(q.stars, q.least);
      if (h0 <= 0) {
        his().last = q.p;
        his().unseen = len(q.p - gSeat->hero.p) < 40 ? 0 : 1.3f;
        his().evade = 0;
      }
    } else
      i++;
  if (gSeat->hero.dead || gSeat->hero.busted) return;
  const int st = gSeat->hero.stars(), was = (int)ceilf(his().shown - .01f);
  if (gSeat->hero.heat <= 0) {
    if (his().shown > 0) clear();
    return;
  }
  if (his().shown <= 0) {
    his().last = gSeat->hero.p;
    if (his().calls.empty() && his().unseen > 1.3f) his().unseen = 0;
    his().evade = 0;
  }
  if (st > was) {
    his().evade = 0;
    his().quick = 2 * st - 1;
    his().spawnT = std::min(his().spawnT, 1.f);
    snd.play(SX_STAR, .7f);
    static const char *up[] = {"",
                               "All units, disturbance reported. Officers on foot respond.",
                               "Suspect is running. Send patrol cars.",
                               "Officers need assistance! Set up roadblocks.",
                               "Air support is on the way. Armored units, move in.",
                               "Every available unit. Stop him at any cost."};
    if (his().talkT <= 0) {
      gSeat->dash.talk("DISPATCH", up[st]);
      his().talkT = 4;
    }
    if (static int told = 0; was == 0 && told < 3) {
      told++;
      gSeat->dash.hint("Lose the police: get out of sight, then out of the circle on the map");
    }
    if (st >= 3) his().blockT = std::min(his().blockT, 5.f);
    if (st == 4)
      his().heliT = std::max(his().heliT, 28.f);
    else if (st > 4)
      his().heliT = std::min(his().heliT, 5.f);
  }
  his().shown = gSeat->hero.heat;
  // out of sight he is looked for in a circle that grows; when he has been gone long enough, or has another car, they give up
  his().unseen += dt;
  const bool odd = gSeat->hero.riding() && gSeat->hero.veh >= 0 && his().known != cars.v[gSeat->hero.veh].gen + 1;
  if (his().unseen < 2.2f) his().known = gSeat->hero.riding() && gSeat->hero.veh >= 0 ? cars.v[gSeat->hero.veh].gen + 1 : 0;
  const float R = std::min(230.f, 48 + 24.f * st + 1.5f * his().unseen);
  gSeat->dash.search = his().unseen > 1.2f;
  gSeat->dash.searchAt = his().last;
  gSeat->dash.searchR = R;
  gSeat->dash.searchT = his().evade;
  if (gSeat->dash.search) {
    his().evade += dt / (6 + 1.5f * st) * (len(flat(gSeat->hero.p - his().last)) > R ? 1.7f : .8f) * (odd ? 1.8f : 1.f);
    if (his().evade >= 1) {
      if (his().talkT <= 0) gSeat->dash.talk("DISPATCH", "We lost him. All units, resume patrol.");
      his().talkT = 6;
      clear();
    }
  }
}

