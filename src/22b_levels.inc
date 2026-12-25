// ============================================================================
//  22b. LEVEL FILES
//      Reading and writing the level that is loaded (city/06a_level.inc). Its
//      file is written like a saved game: to another file first, then renamed.
// ============================================================================

struct LevelFiles {
  std::string path, last;  // where the loaded level is kept, and what is there as far as we know

  static std::string folder() { return Saves::folder() + "/levels"; }
  static bool read(const std::string &f, std::string &s) {
    bool plain = false;
    long long size = 0;
    if (!disk::find(f, plain, size) || !plain || size > 1 << 20) return false;
    FILE *q = disk::read(f);
    if (!q) return false;
    s.resize((size_t)size + 1);
    s.resize(fread(&s[0], 1, s.size(), q));
    fclose(q);
    return true;
  }
  // Before the city is built. When it fails, there is no level and why says what is wrong.
  bool open(const std::string &f, std::string &why) {
    std::string s;
    if (!read(f, s)) return why = "the file cannot be read", false;
    if (!Level::parse(s, gLevel, why)) return false;
    path = f;
    last = s;
    return true;
  }
  static bool write(const std::string &f, const std::string &s) {
    const size_t i = f.rfind('/');
    return i == std::string::npos ? Saves::write(".", f.c_str(), s) : Saves::write(f.substr(0, i), f.c_str() + i + 1, s);
  }
  // Whatever somebody else has put there in the meantime is kept beside it.
  bool save() {
    if (path.empty() || !gLevel.on) return false;
    const std::string s = gLevel.text();
    std::string there;
    if (read(path, there) && there != last && there != s && !write(path + ".old", there)) return false;
    if (!write(path, s)) return false;
    last = s;
    workshop.dirty = false;
    return true;
  }
  // A new level for this city, with a file of its own that nothing else has. It is not written yet.
  void begin(const std::string &name, int city) {
    gLevel = Level();
    gLevel.on = true;
    arc4random_buf(&gLevel.id, sizeof gLevel.id);
    if (!gLevel.id) gLevel.id = 1;
    gLevel.name = Level::plain(name);
    if (gLevel.name.empty()) gLevel.name = "NEW LEVEL";
    gLevel.city = city;
    std::string slug;
    for (char c : gLevel.name)
      if (isalnum((unsigned char)c))
        slug += (char)tolower((unsigned char)c);
      else if (!slug.empty() && slug.back() != '-')
        slug += '-';
    if (slug.empty()) slug = "level";
    last.clear();
    bool plain;
    long long size;
    for (int i = 1;; i++) {
      path = folder() + "/" + slug + (i > 1 ? "-" + std::to_string(i) : "") + ".txt";
      if (!disk::find(path, plain, size)) break;
    }
  }
};
static LevelFiles levelFiles;
