// ============================================================================
//  23c. A POSTCARD
//      F12 writes down where somebody is and what he sees, so that he can show
//      somebody else exactly the spot that looks odd: a picture in the folder
//      "snapshots" beside the saved games, and a text for the clipboard with
//      the map, the place, the camera and where the picture is.
// ============================================================================
struct Postcard {
  static const int WIDEST = 1920;  // the picture is made smaller, by a whole number, until it is no wider

  static void big(std::string &s, uint32_t v) {
    for (int i = 24; i >= 0; i -= 8) s += (char)(v >> i & 255);
  }
  static void chunk(std::string &s, const char *kind, const std::string &data) {
    big(s, (uint32_t)data.size());
    const std::string q = kind + data;
    s += q;
    big(s, crc32((const uint8_t *)q.data(), q.size()));
  }
  // rgba: as OpenGL reads it, from the bottom up.
  static std::string png(const std::vector<uint8_t> &rgba, int W, int H) {
    const int n = std::max(1, (W + WIDEST - 1) / WIDEST), w = W / n, h = H / n;
    std::vector<uint8_t> raw;
    raw.reserve((size_t)h * (w * 3 + 1));
    for (int y = 0; y < h; y++) {
      raw.push_back(1);  // every colour as the difference to the one on its left, which packs better
      int left[3] = {};
      for (int x = 0; x < w; x++)
        for (int c = 0; c < 3; c++) {
          int sum = 0;
          for (int b = 0; b < n; b++)
            for (int a = 0; a < n; a++) sum += rgba[((size_t)(H - 1 - y * n - b) * W + x * n + a) * 4 + c];
          const int v = sum / (n * n);
          raw.push_back((uint8_t)(v - left[c]));
          left[c] = v;
        }
    }
    uint32_t a = 1, b = 0;  // the sum that zlib puts at the end
    for (uint8_t v : raw) a = (a + v) % 65521, b = (b + a) % 65521;
    const Deflate packed(raw.data(), raw.size());
    std::string head, body = "\x78\x01", s = "\x89PNG\r\n\x1a\n";
    big(head, (uint32_t)w), big(head, (uint32_t)h);
    head += std::string("\x08\x02\0\0\0", 5);  // eight bits, red green blue
    body.append((const char *)packed.out.data(), packed.out.size());
    big(body, b << 16 | a);
    chunk(s, "IHDR", head), chunk(s, "IDAT", body), chunk(s, "IEND", "");
    return s;
  }
  static std::string at(vec3 p) { return fmt("%.2f %.2f %.2f", p.x, p.y, p.z); }
  static const char *cover(int c) {
    static const char *const N[MC_COUNT] = {"nothing", "road", "footway", "paving", "grass", "earth", "water", "tracks", "stone"};
    return c >= 0 && c < MC_COUNT ? N[c] : "?";
  }
  // doing: what he is doing. All places are x, up, z in metres.
  static std::string text(const View &v, const char *doing, const std::string &picture) {
    const bool build = !strcmp(doing, "building");
    const vec3 d = norm(v.at - v.eye), me = gSeat->hero.p;
    std::string s = "GRIDLOCK '02 snapshot\n";
    s += fmt("Map: %s", cityDef().name);
    if (gCity == OWN_MAP) s += ", file " + MapFiles::folder() + "/" + MapFiles::name(cellMap().id) + (mapRoom.dirty ? " (changes not saved yet)" : "");
    s += "\n";
    if (gLevel.on) s += "Level: " + gLevel.name + ", file " + levelFiles.path + (workshop.dirty ? " (changes not saved yet)" : "") + "\n";
    s += fmt("Doing: %s", doing);
    if (build && editor.mapping()) s += fmt(", tool %s", editor.map.now().name) + (editor.map.toLock() ? fmt(", height locked at %.2f", editor.map.lock) : "");
    if (gOnline) s += gGuest ? ", as a guest" : ", with guests";
    s += "\nPlayer: " + at(me) + "\n";
    s += "Camera: " + at(v.eye) + "\n";
    s += "Looks along: " + fmt("%.4f %.4f %.4f", d.x, d.y, d.z);
    s += fmt(" (turned %.1f deg from +x towards +z, %.1f deg %s, field of view %.1f deg)\n", fmodf(atan2f(d.z, d.x) * 180 / PI + 360, 360.f),
             fabsf(asinf(clampf(d.y, -1, 1))) * 180 / PI, d.y < 0 ? "down" : "up", v.fov * 180 / PI);
    const float far = W.sight(v.eye, d, 600, true);
    if (far < 599) {
      const vec3 p = v.eye + d * far;
      s += "Middle of the picture: " + at(p) + fmt(", %.1f m away", far);
      if (const std::string street = gMap.nameAt(p); !street.empty()) s += ", near " + street;
      s += "\n";
      if (cellLand()) {
        const CellMap &m = cellMap();
        s += fmt("There: cell %d %d, land %.2f, %s", m.cx(p.x), m.cz(p.z), m.land(p.x, p.z), cover(m.cover(p.x, p.z)));
        for (float k : {.6f, .2f, 1.1f})
          if (const Structure q = Structure::at(m, p + d * k); q.kind) {
            s += q.kind == Structure::HOUSE ? ", house" : ", structure";
            s += fmt(" of %d x %d m, %.0f m high", q.r.i1 - q.r.i0 + 1, q.r.j1 - q.r.j0 + 1, q.y1 - q.y0);
            break;
          }
        s += "\n";
      }
    } else
      s += "Middle of the picture: the sky\n";
    s += fmt("Time of day: %02d:%02d, rain %.1f, fog %.1f\n", (int)gEnv.hour % 24, (int)(gEnv.hour * 60) % 60, gEnv.rain, gEnv.fog);
    if (build && editor.scene.any()) s += "Scene of the editor: " + editor.scene.about() + "\n";
    s += fmt("Build: version %d, " __DATE__ " " __TIME__ "\n", NET_VERSION);
    return s + "Screenshot: " + (picture.empty() ? "could not be written" : picture) + "\n";
  }
  // Writes the picture and returns the text; path is empty when there is no picture.
  static std::string make(const View &v, const char *doing, const std::vector<uint8_t> &rgba, int W, int H, std::string &path) {
    path.clear();
    if (!saves.dir.empty()) {
      char name[64];
      const time_t t = time(nullptr);
      strftime(name, sizeof name, "%Y-%m-%d-%H%M%S", localtime(&t));
      const std::string dir = saves.dir + "/snapshots";
      std::string file = std::string(name) + ".png";
      bool plain;
      long long size;
      for (int i = 2; disk::find(dir + "/" + file, plain, size); i++) file = fmt("%s-%d.png", name, i);  // two within a second
      if (Saves::write(dir, file, png(rgba, W, H))) path = dir + "/" + file;
    }
    return text(v, doing, path);
  }
};
