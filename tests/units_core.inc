// ---- core ------------------------------------------------------------------------
static vec3 anyVec(Rng &r, float most) { return {r.r(-most, most), r.r(-most, most), r.r(-most, most)}; }
static void testCore(int seed) {
  Rng r((uint32_t)seed);
  const float NaN = NAN;
  check(clampf(5, 0, 1) == 1 && clampf(-5, 0, 1) == 0 && clampf(.5f, 0, 1) == .5f, "clampf keeps to its limits");
  check(clampf(NaN, 2, 3) == 2, "what is no number becomes the lower limit");
  check(smooth(2, 4, 1) == 0 && smooth(2, 4, 3) == .5f && smooth(2, 4, 9) == 1, "smooth goes from 0 to 1");
  check(near(damp(damp(0, 10, 3, .5f), 10, 3, .5f), damp(0, 10, 3, 1), 1e-3f), "damp does not depend on the length of a tick");
  check(near(norm(vec3{0, 0, 0}), {0, 1, 0}) && len(norm(vec2{0, 0})) == 1, "no direction at all still gives one");
  check(near(rgb(0xff8000), {1, 128 / 255.f, 0}), "a colour is red, green, blue");

  for (int i = 0; i < 2000; i++) {
    const float a = r.r(-60, 60), w = wrapPi(a);
    check(w >= -PI && w <= PI && near(sinf(w), sinf(a), 1e-3f) && near(cosf(w), cosf(a), 1e-3f), fmt("wrapPi(%f) is the same angle", a));
    const vec3 p = anyVec(r, 50), q = anyVec(r, 50), axis = r.dir();
    check(near(dot(cross(p, q), p) / (1 + len(p) * len(p) * len(q)), 0, 1e-4f), "a cross product stands upright on both");
    const quat t = qaxis(axis, r.r(-PI, PI)), u = qaxis(r.dir(), r.r(-PI, PI));
    check(near(len(qrot(t, p)), len(p), 1e-3f), "turning changes no length");
    check(near(qrot(qconj(t), qrot(t, p)), p, 1e-3f), "turning back undoes it");
    check(near(qrot(qmul(t, u), p), qrot(t, qrot(u, p)), 1e-3f), "two turns in one are the same as one after the other");
    check(near(qrot(qlerp(t, u, 0), p), qrot(t, p), 1e-3f) && near(qrot(qlerp(t, u, 1), p), qrot(u, p), 1e-3f), "qlerp begins and ends where it should");
    const vec3 f = r.dir(), up = r.dir();
    if (fabsf(dot(f, up)) < .95f)
      check(near(qrot(qbasis(f, up), {1, 0, 0}), f, 1e-3f) && dot(qrot(qbasis(f, up), {0, 1, 0}), up) > 0, "qbasis looks along f, the right way up");
    const mat4 m = mTrans(q) * mQuat(t);
    check(near(xform(m, p), qrot(t, p) + q, 1e-3f) && near(xdir(m, p), qrot(t, p), 1e-3f), "a matrix does what the turn and the shift do");
    check(near(xform(mInv(m), xform(m, p)), p, 2e-3f), "mInv undoes it");
    const float yaw = r.r(-PI, PI);
    check(near(xdir(mAt(q, yaw), {1, 0, 0}), yawDir(yaw), 1e-3f), "mAt looks along yawDir");
    if (len(p - q) > 1 && fabsf(norm(q - p).y) < .95f) {
      const vec3 s = xform(mLook(p, q, {0, 1, 0}), q);
      check(near(s, {0, 0, -len(q - p)}, 1e-2f), "what is looked at lies straight ahead");
    }
  }

  // Cities, traffic and tests all hang on this order of numbers. They were worked out by another program.
  Rng one(1);
  const uint32_t want[] = {2320997347u, 1548954038u, 366695812u, 2450959377u, 3036763323u};
  for (uint32_t w : want) {
    const uint32_t got = one.next();
    check(got == w, fmt("seed 1 gives %u, not %u", w, got));
  }
  int face[6] = {};
  for (int i = 0; i < 6000; i++) {
    const float f = r.f(), g = r.r(-3, 7);
    check(f >= 0 && f < 1 && g >= -3 && g <= 7 && near(len(r.dir()), 1, 1e-3f), "chance keeps to its limits");
    face[r.i(6)]++;
  }
  for (int n : face) check(n > 800 && n < 1200, fmt("a die falls on every side about as often: %d of 6000", n));
  check(Rng(0).next() != 0 && Rng(0x9E3779B9u).s != 0, "no seed gets stuck at 0");

  check(commas(0) == "0" && commas(999) == "999" && commas(1000) == "1,000" && commas(-1234567) == "-1,234,567" &&
            commas((Big)1000000000000) == "1,000,000,000,000",
        "commas stand between thousands");
  check(fmt("%s %d", "a", 5) == "a 5" && fmt("%s", std::string(2000, 'x').c_str()).size() == 511, "a text that is too long is cut off");

  Env e;
  e.hour = 12;
  check(e.night() == 0 && !e.lamps() && Env::orb(12, 10).y > .5f, "noon is bright");
  for (float h : {0.f, 24.f, 23.f, 3.f}) e.hour = h, check(e.night() == 1 && e.lamps(), fmt("it is dark at %.0f", h));
  for (float h = 0; h < 24; h += .1f) check(near(len(Env::orb(h, 10)), 1, 1e-3f), "the sun is always somewhere");

  EventBus b;
  for (int i = 0; i < 300; i++) b.push(EV_CRASH, {(float)i, 0, 0});
  check(b.last.empty() && b.now.size() == 256, "events are read a tick later, and are never more than 256");
  b.flip();
  check(b.last.size() == 256 && b.last[7].p.x == 7 && b.last[7].by == -1 && b.now.empty(), "then they are all there, in order");
  b.flip();
  check(b.last.empty(), "and gone after that");
}
