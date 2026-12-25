// ============================================================================
//  22b. LEVEL FILES
//      Reading and writing the level that is loaded (city/06a_level.inc). Its
//      file is written like a saved game: to another file first, then renamed.
// ============================================================================

struct LevelFiles {
  std::string path, last;  // where the loaded level is kept, and what is there as far as we know

  // Beside the saved games that are open. Empty if there are none, as in tests: those must never get into the folder of a player.
  static std::string folder() { return saves.dir.empty() ? "" : saves.dir + "/levels"; }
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
  // Every level in the folder, by name.
  struct Entry {
    std::string path, name, why;  // why: what is wrong with it, or empty
    int city = 0, size = 0;
  };
  static std::vector<Entry> all() {
    std::vector<Entry> o;
    if (folder().empty()) return o;
    for (const std::string &f : disk::list(folder())) {
      if (f.size() < 5 || f.compare(f.size() - 4, 4, ".txt") || f.find(".save.") != std::string::npos || f[0] == '.') continue;
      Entry e;
      Level l;
      e.path = folder() + "/" + f;
      e.name = f;
      if (std::string s; !read(e.path, s))
        e.why = "the file cannot be read";
      else if (Level::parse(s, l, e.why))
        e.name = l.name, e.city = l.city, e.size = (int)l.list.size();
      o.push_back(e);
    }
    std::sort(o.begin(), o.end(), [](const Entry &a, const Entry &b) { return a.name != b.name ? a.name < b.name : a.path < b.path; });
    return o;
  }
  // Writes an empty level into a file of its own that nothing else has, and answers where that is; empty if it cannot be written.
  static std::string create(const std::string &name, int city) {
    if (folder().empty()) return "";
    Level l;
    l.name = Level::plain(name);
    l.city = city;
    return fresh(l);
  }
  // The same for any level: it gets an id of its own.
  static std::string fresh(Level l) {
    if (folder().empty()) return "";
    arc4random_buf(&l.id, sizeof l.id);
    if (!l.id) l.id = 1;
    if (l.name.empty()) l.name = "NEW LEVEL";
    std::string slug;
    for (char c : l.name)
      if (isalnum((unsigned char)c))
        slug += (char)tolower((unsigned char)c);
      else if (!slug.empty() && slug.back() != '-')
        slug += '-';
    if (slug.empty()) slug = "level";
    bool plain;
    long long size;
    for (int i = 1;; i++) {
      const std::string f = folder() + "/" + slug + (i > 1 ? "-" + std::to_string(i) : "") + ".txt";
      if (!disk::find(f, plain, size)) return write(f, l.text()) ? f : "";
    }
  }
};
static LevelFiles levelFiles;
