// ---- the trams of Melbourne ----------------------------------------------------
struct TramArt {
  GpuMesh body[4][2], door, pole;
  bool built = false;
  void build() {
    built = true;
    for (int i = 0; i < 4; i++)
      for (int lit = 0; lit < 2; lit++) {
        Kit k;
        k.melTram(i, lit);
        k.edges();
        body[i][lit].upload(k.mesh);
      }
    Kit d, p;
    d.melTramDoor();
    d.edges();
    door.upload(d.mesh);
    p.melTramPole();
    p.edges();
    pole.upload(p.mesh);
  }
  void draw(MB &b, const Snap &s, const View &v) {
    if (!built) build();
    const float n = gEnv.night();
    const vec3 look = norm(v.at - v.eye);
    for (const TramS &t : s.tram) {
      if (!t.on) continue;
      const vec3 d = t.p - v.eye;
      const float D = len(d);
      if (D > 900 || (D > 70 && dot(d, look) < -10)) continue;
      const vec3 f{cosf(t.yaw) * cosf(t.pitch), sinf(t.pitch), sinf(t.yaw) * cosf(t.pitch)};
      const mat4 X = mTrans(t.p) * mQuat(qbasis(f, {0, 1, 0}));
      R.inst(&body[t.line & 3][gEnv.lamps() && !t.dark], X);
      R.inst(&pole, t.back ? X * mYaw(PI) : X);
      if (D < 220)
        for (int side = 0; side < 2; side++)
          for (float x : {-1.f, 1.f}) R.inst(&door, X * mYaw(side ? PI : 0) * mTrans({x * (1.23f + 1.02f * smooth(0, 1, t.door)), 0, 0}));
      if (t.dark) continue;
      const float e = t.back ? -1.f : 1.f;
      const vec3 nose = xform(X, {e * (TRAM_L + .1f), 1.0f, 0}), tail = xform(X, {-e * (TRAM_L + .1f), 1.0f, 0});
      Harbor::bulb(b, nose, v.eye, rgb(0xfff0c8), .13f, .35f + 1.2f * n);
      if (t.brake || n > .05f) Harbor::bulb(b, tail, v.eye, rgb(0xff2a1c), .11f, t.brake ? 1.2f : .4f);
      if (n > .05f && D < 160) {
        R.light(nose + f * e * .4f, rgb(0xffeac0) * (5 * n), 30, norm(f * e + vec3{0, -.16f, 0}), .8f);
        R.light(xform(X, {0, 2.2f, 0}), rgb(0xffd090) * (1.1f * n), 8);
      }
    }
  }
};
static TramArt tramArt;
