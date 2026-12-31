// ============================================================================
//  4p. A PART IN A FILE
//      How a part of a map is kept for other maps: a line that says what it is
//      and has a sum of the rest, a line with its name, and its bytes. The game
//      looks after the folder, see KeptFolder in 22k_block_parts.inc;
//      tools/mapedit.cpp reads and writes the same files without one.
//
//      Anybody may have written it: it is read as strictly as a map, and
//      refused as a whole.
// ============================================================================
struct KeptFile {
  static bool named(const std::string &s) {
    return !s.empty() && s.size() <= 32 && s[0] != ' ' &&
           std::all_of(s.begin(), s.end(), [](char c) { return isupper((unsigned char)c) || isdigit((unsigned char)c) || strchr(" '-.,!&", c); });
  }
  static std::string file(const std::string &name) {  // without its ending
    std::string s;
    for (char c : name) s += isalnum((unsigned char)c) ? (char)tolower((unsigned char)c) : '-';
    return s;
  }
  // T is what is kept, such as BlockPart: it has a KIND, which is also the ending of the file, the most bytes it can have (ZIP), and zip() and unzip().
  template <class T>
  static std::string write(const std::string &name, const T &p) {
    const std::string all = "name " + name + "\n" + p.zip();
    return fmt("gridlock-%s 1 %08x\n", T::KIND, (unsigned)crc32((const uint8_t *)all.data(), all.size())) + all;
  }
  template <class T>
  static bool read(const std::string &s, std::string &name, T &p, std::string &why) {
    auto no = [&](const std::string &t) { return why = t, false; };
    const std::string first = fmt("gridlock-%s 1 ", T::KIND);
    const size_t a = s.find('\n');
    if (a == std::string::npos || s.compare(0, first.size(), first)) return no(fmt("this is no %s", T::KIND));
    const uint32_t sum = crc32((const uint8_t *)s.data() + a + 1, s.size() - a - 1);
    if (s.substr(first.size(), a - first.size()) != fmt("%08x", (unsigned)sum)) return no("it is damaged");
    const size_t b = s.find('\n', a + 1);
    if (b == std::string::npos || s.compare(a + 1, 5, "name ")) return no("it has no name");
    const std::string n = s.substr(a + 6, b - a - 6);
    if (!named(n)) return no("it has no name");
    T t;
    if (!T::unzip(s.substr(b + 1), t)) return no("what is in it is damaged");
    name = n, p = std::move(t);
    return true;
  }
};
