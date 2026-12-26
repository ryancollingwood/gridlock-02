// The spot of a snapshot (F12, see src/23c_postcard.inc) once more: the same map and level, seen from the same place at the same time of day.
// Only reads: no saved game is open, so nothing can be written beside the maps and levels of a player.
struct Spot {
  std::string text;
  std::string line(const char *name) const {  // what stands after "name: "
    const std::string s = "\n" + text, key = std::string("\n") + name + ": ";
    const size_t i = s.find(key);
    return i == std::string::npos ? "" : s.substr(i + key.size(), s.find('\n', i + 1) - i - key.size());
  }
  std::string file(const char *name) const {
    std::string s = line(name);
    const size_t i = s.find(", file "), j = s.rfind(" (changes not saved yet)");
    return i == std::string::npos ? "" : s.substr(i + 7, j == std::string::npos ? j : j - i - 7);
  }
  bool at(const char *name, vec3 &p) const { return sscanf(line(name).c_str(), "%f %f %f", &p.x, &p.y, &p.z) == 3; }
  // Before the city is built.
  bool open(const char *f) {
    vec3 p;
    if (!readFile(f, 1 << 16, text)) return check(false, std::string("the snapshot can be read: ") + f), false;
    text.erase(std::remove(text.begin(), text.end(), '\r'), text.end());
    if (!at("Camera", p) || !at("Looks along", p)) return check(false, "it says where the camera is"), false;
    const std::string map = file("Map"), level = file("Level");
    std::string s, why;
    for (const char *k : {"Map", "Level"})
      if (line(k).find("(changes not saved yet)") != std::string::npos) printf("NOTE: %s had changes that were not saved: they are not here\n", k);
    if (!map.empty()) {
      auto m = std::make_unique<CellMap>();
      if (!readFile(map, MapFile::SIZE, s) || !MapFile::read(s, *m, why)) return check(false, "the map can be read: " + map + " " + why), false;
      useMap(OWN_MAP, std::move(m));
    } else if (line("Map").find("elbourne") != std::string::npos || line("Map").find("ELBOURNE") != std::string::npos)
      gCity = MELBOURNE;
    if (!level.empty() && !levelFiles.open(level, why)) return check(false, "the level can be read: " + level + " " + why), false;
    return true;
  }
};
static void testSpot(const char *f, const char *out) {
  Spot q;
  if (!q.open(f)) return;
  EditTest T;
  if (!openGL(T.fb)) return check(false, "OpenGL 4.1 is available");
  R.budget = 1e9f;
  game.init();
  front.leave();
  game.mode = Game::PLAY;
  gSeat->in = Input();
  vec3 eye, dir, me, mid;
  q.at("Camera", eye), q.at("Looks along", dir);
  if (!q.at("Player", me)) me = eye;
  dir = norm(dir);
  const bool hit = q.at("Middle of the picture", mid);
  int h = 12, m = 0;
  float fov = 57;
  const std::string s = q.line("Looks along");
  if (const size_t i = s.find("field of view "); i != std::string::npos) sscanf(s.c_str() + i, "field of view %f", &fov);
  sscanf(q.line("Time of day").c_str(), "%d:%d", &h, &m);
  jumpTo(me, me.y + 1);
  playOn(2);
  gEnv.hour = h + m / 60.f;
  W.stream(hit ? mid : eye, {0, 0, 0}, true);
  T.v = View();
  T.v.eye = eye, T.v.at = eye + dir * 10, T.v.fov = fov * PI / 180;
  std::vector<uint8_t> px((size_t)PW * PH * 4);
  for (int i = 0; i < 3; i++) game.draw(T.v, 1 / 60.f, T.fb, PW, PH, 1);  // what comes into view needs a picture or two
  glBindFramebuffer(GL_FRAMEBUFFER, T.fb);
  glReadPixels(0, 0, PW, PH, GL_RGBA, GL_UNSIGNED_BYTE, px.data());
  check(std::any_of(px.begin() + 4, px.end(), [&](uint8_t &q) { return (&q - &px[0]) % 4 != 3 && q != px[0]; }), "there is something in the picture");
  const std::string pic = Postcard::png(px, PW, PH);
  FILE *o = fopen(out, "wb");
  check(o && fwrite(pic.data(), 1, pic.size(), o) == pic.size(), std::string("the picture is written: ") + out);
  if (o) fclose(o);
  const float far = W.sight(eye, dir, 600, true);
  const vec3 p = far < 599 ? eye + dir * far : hit ? mid : eye;
  if (far < 599)
    printf("the camera now sees %s, %.1f m away%s\n", Postcard::at(p).c_str(), far, hit ? fmt(", %.2f m from where it did", len(p - mid)).c_str() : "");
  else
    printf("the camera now sees the sky\n");
  const float R = 4;
  printf("what stands within %.0f m of it:\n", R);
  int n = 0;
  W.near(p.x, p.z, R, [&](int i, const Solid &s) {
    if (n++ < 40)
      printf("  solid %d: type %d at %.2f %.2f, half %.2f x %.2f, from %.2f up to %.2f, surface %d%s\n", i, (int)s.t, s.cx, s.cz, s.hx, s.hz, s.y0,
             std::max(s.ya, s.yb), s.surf, s.prop >= 0 ? fmt(", prop %d", (int)W.props[s.prop].kind).c_str() : "");
    return false;
  });
  if (n > 40) printf("  and %d more\n", n - 40);
  if (cellLand()) {
    const CellMap &c = cellMap();
    const int i0 = c.cx(p.x), j0 = c.cz(p.z);
    printf("the land there, cells %d to %d across and %d to %d down (height, cover, D: deck above):\n", i0 - 4, i0 + 4, j0 - 4, j0 + 4);
    for (int j = j0 - 4; j <= j0 + 4; j++) {
      for (int i = i0 - 4; i <= i0 + 4; i++)
        if (c.on(i, j))
          printf(" %7.2f %-7.7s%s", c.y[(size_t)j * c.GX + i], Postcard::cover(c.coverAt(i, j)), c.deckAt(i, j) ? "D" : " ");
        else
          printf(" %7s %-7s ", "-", "outside");
      printf("\n");
    }
  }
  W.shut();
}
