// ============================================================================
//  22b. LEVEL FILES AND MAPS
//      Reading and writing the level that is loaded (city/06a_level.inc), and
//      the maps that levels lie on (city/05c_map_file.inc). Files are written
//      like a saved game: to another file first, then renamed.
// ============================================================================

// An id is drawn once and never changes: a level names its map by it, and finds are saved under that of a level.
static uint64_t newId() {
  uint64_t id = 0;
  while (!id) arc4random_buf(&id, sizeof id);
  return id;
}
static bool readFile(const std::string &f, long long most, std::string &s) {
  bool plain = false;
  long long size = 0;
  if (!disk::find(f, plain, size) || !plain || size > most) return false;
  FILE *q = disk::read(f);
  if (!q) return false;
  s.resize((size_t)size + 1);
  s.resize(fread(&s[0], 1, s.size(), q));
  fclose(q);
  return true;
}
#define GRIDLOCK_LEVEL_MAPS 1  // for a harness that has to fit older versions as well: a level can lie on a map
struct MapFiles {
  // Beside the saved games that are open, as LevelFiles::folder.
  static std::string folder() { return saves.dir.empty() ? "" : saves.dir + "/maps"; }
  static std::string name(uint64_t id) { return fmt("%016llx.map", (unsigned long long)id); }
  // dir: the folder of the maps. When it fails, why says what is wrong with the map, and m is as it was.
  static bool open(const std::string &dir, uint64_t id, CellMap &m, std::string &why) {
    std::string s;
    bool plain;
    long long size;
    if (!disk::find(dir + "/" + name(id), plain, size)) return why = "its map is missing", false;
    CellMap to;
    if (!readFile(dir + "/" + name(id), MapFile::SIZE, s))
      why = "the file cannot be read";
    else if (MapFile::read(s, to, why)) {
      if (to.id == id) return m = std::move(to), true;
      why = "it is another map";
    }
    return why = "its map is damaged (" + why + ")", false;
  }
  static bool save(const CellMap &m) { return !folder().empty() && Saves::write(folder(), name(m.id), MapFile::write(m)); }
  struct Entry {
    uint64_t id = 0;
    std::string name;
  };
  // Every map in the folder that is whole, by name.
  static std::vector<Entry> all() {
    std::vector<Entry> o;
    if (folder().empty()) return o;
    for (const std::string &f : disk::list(folder())) {
      if (f.size() != 20 || f.compare(16, 4, ".map")) continue;
      Entry e;
      std::string s, why;
      if (readFile(folder() + "/" + f, MapFile::SIZE, s) && MapFile::head(s, e.id, e.name, why) && name(e.id) == f) o.push_back(e);
    }
    std::sort(o.begin(), o.end(), [](const Entry &a, const Entry &b) { return a.name != b.name ? a.name < b.name : a.id < b.id; });
    return o;
  }
  // An empty map in a file of its own. Answers its id, or 0 if it cannot be written.
  static uint64_t create(const std::string &called, int size = 512) { return keep(freshMap(newId(), title(called), size)); }
  // The same for a copy: of a city, or of the map with the id `of`. New York cannot be copied: the program works it out by rules and has no cells of it.
  static uint64_t copy(int city, uint64_t of, const std::string &called, std::string &why) {
    CellMap m;
    if (city == NEW_YORK) return why = "New York cannot be copied: it is not made of cells", 0;
    if (city == MELBOURNE)
      m = copyOfMelbourne();
    else if (!open(folder(), of, m, why))
      return 0;
    m.id = newId();
    m.name = title(called);
    const uint64_t id = keep(m);
    if (!id) why = "the map cannot be written to the disk";
    return id;
  }

  // A copy of the map in use, under an id of its own. 0: it cannot be written.
  static uint64_t another(const CellMap &of) {
    CellMap m = of;
    m.id = newId();
    return keep(m);
  }
  // The map of a host, for as long as his guest needs it. It does not go among the maps of his own, one of which may be an older state of the same.
  static std::string visit(const std::string &file) {
    const std::string to = folder().empty() ? "" : saves.dir + "/visit";
    return !to.empty() && Saves::write(to, "host.map", file) ? to + "/host.map" : "";
  }
  static bool visited(const std::string &path, std::string &why) {
    std::string s;
    auto m = std::make_unique<CellMap>();
    if (!readFile(path, MapFile::SIZE, s)) return why = "the file cannot be read", false;
    if (!MapFile::read(s, *m, why)) return false;
    useMap(OWN_MAP, std::move(m));
    return true;
  }

 private:
  static uint64_t keep(const CellMap &m) { return save(m) ? m.id : 0; }
  static std::string title(const std::string &s) {
    const std::string o = Level::plain(s);
    return o.empty() ? "NEW MAP" : o;
  }
};

struct LevelFiles {
  std::string path, last;  // where the loaded level is kept, and what is there as far as we know

  // Beside the saved games that are open. Empty if there are none, as in tests: those must never get into the folder of a player.
  static std::string folder() { return saves.dir.empty() ? "" : saves.dir + "/levels"; }
  static bool read(const std::string &f, std::string &s) { return readFile(f, 1 << 20, s); }
  // Before the city is built. When it fails, there is no level and why says what is wrong.
  bool open(const std::string &f, std::string &why) {
    std::string s;
    if (!read(f, s)) return why = "the file cannot be read", false;
    if (!Level::parse(s, gLevel, why)) return false;
    path = f;
    last = s;
    return true;
  }
  // The same at the start of the program, with the city or the map that the level lies on. maps: the folder of the maps.
  bool begin(const std::string &f, const std::string &maps, std::string &why) {
    if (!open(f, why)) return false;
    if (gLevel.city != OWN_MAP) return gCity = (City)gLevel.city, true;
    auto m = std::make_unique<CellMap>();
    // The player's own copy of the map comes first. A level from somewhere else, an example for instance, may bring its map in its own folder.
    const size_t i = f.rfind('/');
    std::string there;
    bool plain;
    long long size;
    const bool own = disk::find(maps + "/" + MapFiles::name(gLevel.map), plain, size);  // if that one is damaged he is told, and gets no other
    if (!MapFiles::open(maps, gLevel.map, *m, why) &&
        (own || !MapFiles::open(i == std::string::npos ? "." : f.substr(0, i), gLevel.map, *m, there)))
      return *this = LevelFiles(), gLevel = Level(), false;
    useMap(OWN_MAP, std::move(m));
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
    std::string path, name, where, why;  // where: the city or the map; why: what is wrong with it, or empty
    int city = NEW_YORK, size = 0;
  };
  static std::vector<Entry> all() {
    std::vector<Entry> o;
    if (folder().empty()) return o;
    const std::vector<MapFiles::Entry> maps = MapFiles::all();
    for (const std::string &f : disk::list(folder())) {
      if (f.size() < 5 || f.compare(f.size() - 4, 4, ".txt") || f.find(".save.") != std::string::npos || f[0] == '.') continue;
      Entry e;
      Level l;
      e.path = folder() + "/" + f;
      e.name = f;
      if (std::string s; !read(e.path, s))
        e.why = "the file cannot be read";
      else if (Level::parse(s, l, e.why))
        e.name = l.name, e.city = l.city, e.size = (int)l.list.size(), e.where = cityName(l.city);
      if (l.city == OWN_MAP) {
        const auto m = std::find_if(maps.begin(), maps.end(), [&](const MapFiles::Entry &q) { return q.id == l.map; });
        if (m != maps.end())
          e.where = m->name;
        else
          e.why = "its map is missing or damaged";
      }
      o.push_back(e);
    }
    std::sort(o.begin(), o.end(), [](const Entry &a, const Entry &b) { return a.name != b.name ? a.name < b.name : a.path < b.path; });
    return o;
  }
  // Writes an empty level into a file of its own that nothing else has, and answers where that is; empty if it cannot be written.
  static std::string create(const std::string &name, int city, uint64_t map = 0) {
    if (folder().empty()) return "";
    Level l;
    l.name = Level::plain(name);
    l.city = city;
    l.map = map;
    return fresh(l);
  }
  // The same for any level: it gets an id of its own.
  static std::string fresh(Level l) {
    if (folder().empty()) return "";
    l.id = newId();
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
