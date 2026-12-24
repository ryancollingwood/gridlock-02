// ---- the people in the story, and the cameras of talking scenes and unique jumps ----
static void drawCast(const CastMember &m, MB &b, const Snap &s, const View &v, bool talking) {
  NpcS n;
  n.id = (int16_t)(900 + m.who);
  n.p = m.p;
  n.yaw = m.yaw;
  n.phase = m.ph;
  n.speed = m.sp;
  if (gSeat->viewer.replaying) {
    if (m.past.empty() || s.t < m.past[0].t) return;
    for (size_t i = m.past.size(); i-- > 0;)
      if (m.past[i].t <= s.t) {
        const CastMember::Past &a = m.past[i], &c = m.past[std::min(i + 1, m.past.size() - 1)];
        float k = c.t > a.t ? sat((s.t - a.t) / (c.t - a.t)) : 0;
        n.p = lerp(a.p, c.p, k);
        n.yaw = lerpAng(a.yaw, c.yaw, k);
        n.phase = lerp(a.ph, c.ph, k);
        n.speed = a.sp;
        break;
      }
  } else if (!m.on)
    return;
  float d = len(n.p - v.eye);
  if (d > 150) return;
  n.talk = talking ? 1.f : 0;
  const Skel sk = npcSkel(n, m.look, s);
  drawPerson(b, sk, m.look, lodFor(d));
  fxArt.feet(sk, d);
}
// Last word on the camera: talking scenes, the jump camera and the dip to black.
static void film(View &v) {
  if (!missions.job.scene.empty() && missions.job.beat > 0) {
    int who = missions.job.scene[missions.job.beat - 1].who;
    vec3 S_ = missions.job.headOf(who), O = missions.job.headOf(who == C_DEX ? missions.job.act[missions.job.with].who : C_DEX);
    vec3 d = flat(O - S_);
    float D = len(d);
    d = D > .3f ? d / D : yawDir(missions.job.act[missions.job.with].yaw);
    vec3 sd{-d.z, 0, d.x};
    int k = (int)missions.job.beat;
    const Vehicle *in = gSeat->hero.mode == PM_CAR && gSeat->hero.veh >= 0 ? &cars.v[gSeat->hero.veh] : nullptr;
    bool wide = k == 1, over = !wide && !in && k % 3 == 0 && D > 1 && D < 5;
    float push = missions.job.beatT * .05f;
    vec3 mid = (S_ + O) * .5f, eye, at;
    float fov = .6f, best = -1;
    for (float q : {1.f, -1.f}) {
      if (q < 0 && best > .93f) break;
      vec3 e, a;
      float f;
      if (wide) {
        a = mid - vec3{0, .35f, 0};
        e = mid + sd * (q * (3.4f + D * .5f)) + d * .8f + vec3{0, .5f, 0};
        f = .75f;
      } else if (in && who == C_DEX) {
        a = S_;
        e = in->at({in->s().half.x + 1.1f - push, in->s().seat.y + .95f, in->s().seat.z + q * .7f});
        f = .42f;
      } else if (over) {
        a = S_ + sd * (q * -.12f);
        e = O + d * .75f + sd * (q * .55f) + vec3{0, .12f, 0};
        f = .62f;
      } else {
        a = S_ + vec3{0, -.07f, 0} + sd * (q * .13f);
        e = S_ + (d * .86f + sd * (q * .5f)) * (1.55f - push) + vec3{0, .02f, 0};
        f = .60f;
      }
      vec3 w = e - a;
      float L = len(w), T = W.ray(a, w / L, L + .2f, true) / (L + .2f);
      if (T > best) {
        best = T;
        eye = a + w * std::min(1.f, std::max(.3f, T - .03f));
        at = a;
        fov = f;
      }
    }
    float g = W.ground(eye.x, eye.z, eye.y + .5f).y;
    eye.y = std::max(eye.y, g + .3f);
    v = View();
    v.eye = eye;
    v.at = at;
    v.fov = fov;
    v.dof = wide ? 0 : .5f;
    v.focus = len(S_ - eye);
    v.fade *= 1 - places.dark();
    return;
  }
  filmPlaces(v);
}
static void drawMissions(MB &b, const Snap &s, const View &v) {
  const std::string *w = gSeat->dash.line.empty() ? nullptr : &gSeat->dash.line.front().who;
  auto cast = [&](const CastMember &a) {
    if (a.on || gSeat->viewer.replaying) drawCast(a, b, s, v, w && *w == CAST_NAME[a.who]);
  };
  for (auto &j : missions.jobs)
    for (auto &a : j.act) cast(a);
  for (auto &a : missions.host) cast(a);
  placesArt.draw(b, s, v);
}
