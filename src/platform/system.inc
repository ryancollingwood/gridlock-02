// ---- files, chance and large pieces of memory ----
// Names of files are UTF-8 with / between folders on every system.
#include <errno.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <cstdio>
#include <cstdlib>
#ifdef __ANDROID__
#include <dlfcn.h>
#elif !defined(_WIN32)
#ifdef __APPLE__
#include <mach-o/dyld.h>
#endif
#include <pwd.h>
#endif
#ifdef _WIN32
#include <io.h>
#include <random>
#else
#include <dirent.h>
#endif
#include <vector>

namespace disk {
#ifdef _WIN32
static std::wstring wide(const std::string &s) {
  std::wstring o((size_t)MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), nullptr, 0), 0);
  MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), &o[0], (int)o.size());
  return o;
}
static std::string games() {  // where the games of this player are kept; empty if there is no such place
  const wchar_t *h = _wgetenv(L"APPDATA");
  if (!h || !*h) return "";
  std::string o((size_t)WideCharToMultiByte(CP_UTF8, 0, h, -1, nullptr, 0, nullptr, nullptr), 0);
  WideCharToMultiByte(CP_UTF8, 0, h, -1, &o[0], (int)o.size(), nullptr, nullptr);
  o.resize(o.size() - 1);  // it counts the 0 at the end
  for (char &c : o)
    if (c == '\\') c = '/';
  return o + "/GRIDLOCK 02";
}
static std::string cache() {  // for files that the game can make again at any time; empty if there is no such place
  const wchar_t *h = _wgetenv(L"LOCALAPPDATA");
  if (!h || !*h) return "";
  std::string o((size_t)WideCharToMultiByte(CP_UTF8, 0, h, -1, nullptr, 0, nullptr, nullptr), 0);
  WideCharToMultiByte(CP_UTF8, 0, h, -1, &o[0], (int)o.size(), nullptr, nullptr);
  o.resize(o.size() - 1);
  for (char &c : o)
    if (c == '\\') c = '/';
  return o + "/GRIDLOCK 02/cache";
}
static std::string program() {  // the file of this program
  std::wstring w(32768, 0);
  const DWORD n = GetModuleFileNameW(nullptr, &w[0], (DWORD)w.size());
  if (!n || n >= w.size()) return "";
  std::string o((size_t)WideCharToMultiByte(CP_UTF8, 0, w.c_str(), -1, nullptr, 0, nullptr, nullptr), 0);
  WideCharToMultiByte(CP_UTF8, 0, w.c_str(), -1, &o[0], (int)o.size(), nullptr, nullptr);
  o.resize(o.size() - 1);
  return o;
}
static FILE *read(const std::string &f) { return _wfopen(wide(f).c_str(), L"rb"); }
static void folder(const std::string &d) { _wmkdir(wide(d).c_str()); }
static void drop(const std::string &f) { _wunlink(wide(f).c_str()); }
static bool move(const std::string &from, const std::string &to) {  // takes the place of what is there
  return MoveFileExW(wide(from).c_str(), wide(to).c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH);
}
static int create(const std::string &f) { return _wopen(wide(f).c_str(), _O_WRONLY | _O_CREAT | _O_TRUNC | _O_BINARY | _O_NOINHERIT, _S_IREAD | _S_IWRITE); }
static intptr_t put(int f, const char *p, size_t n) { return _write(f, p, (unsigned)(n < 1 << 30 ? n : 1 << 30)); }
static bool settle(int f) { return !_commit(f); }
static bool shut(int f) { return !_close(f); }
static int self() { return (int)GetCurrentProcessId(); }
static std::vector<std::string> list(const std::string &d) {  // the names in a folder, in no order
  std::vector<std::string> o;
  WIN32_FIND_DATAW q;
  const HANDLE h = FindFirstFileW(wide(d + "/*").c_str(), &q);
  if (h == INVALID_HANDLE_VALUE) return o;
  do {
    std::string s((size_t)WideCharToMultiByte(CP_UTF8, 0, q.cFileName, -1, nullptr, 0, nullptr, nullptr), 0);
    WideCharToMultiByte(CP_UTF8, 0, q.cFileName, -1, &s[0], (int)s.size(), nullptr, nullptr);
    s.resize(s.size() - 1);
    o.push_back(s);
  } while (o.size() < 2000 && FindNextFileW(h, &q));
  FindClose(h);
  return o;
}
static bool find(const std::string &f, bool &plain, long long &size) {  // plain: a file, not a folder
  struct _stat64 st;
  if (_wstat64(wide(f).c_str(), &st)) return false;
  plain = (st.st_mode & _S_IFMT) == _S_IFREG;
  size = st.st_size;
  return true;
}
#else
#ifdef __ANDROID__
static std::string games() {  // the app's own folder, which goes when the app does
  const char *p = SDL_GetAndroidInternalStoragePath();
  return p ? p : "";
}
static std::string cache() {  // the system empties it when it needs the room
  const char *p = SDL_GetAndroidCachePath();
  return p ? p : "";
}
static std::string program() {  // the library, or the package that it is still packed in
  Dl_info q;
  if (!dladdr((void *)&games, &q) || !q.dli_fname) return "";
  const std::string s = q.dli_fname;
  return s.substr(0, s.find('!'));
}
#elif defined(__linux__)
static std::string own(const char *var, const char *usual) {  // the folder that a variable names, or else the usual one in the player's own
  const char *h = getenv(var);
  if (h && *h == '/') return std::string(h) + "/GRIDLOCK 02";
  h = getenv("HOME");
  if (!h || *h != '/') {
    const passwd *w = getpwuid(getuid());
    h = w ? w->pw_dir : nullptr;
  }
  return h && *h == '/' ? std::string(h) + usual + "/GRIDLOCK 02" : "";
}
static std::string games() { return own("XDG_DATA_HOME", "/.local/share"); }
static std::string cache() { return own("XDG_CACHE_HOME", "/.cache"); }
static std::string program() {
  char s[4096];
  const ssize_t n = readlink("/proc/self/exe", s, sizeof s);
  return n <= 0 || n >= (ssize_t)sizeof s ? "" : std::string(s, (size_t)n);
}
#else
static std::string games() {
  const char *h = getenv("HOME");
  if (!h || *h != '/') {
    const passwd *w = getpwuid(getuid());
    h = w ? w->pw_dir : nullptr;
  }
  return h && *h == '/' ? std::string(h) + "/Library/Application Support/GRIDLOCK 02" : "";
}
static std::string cache() {  // for files that the game can make again at any time; the system may empty it, and does not back it up
  const std::string s = games();
  const size_t i = s.rfind("/Application Support/");
  return i == std::string::npos ? "" : s.substr(0, i) + "/Caches/GRIDLOCK 02";
}
static std::string program() {  // the file of this program
  char s[4096];
  uint32_t n = sizeof s;
  return _NSGetExecutablePath(s, &n) ? "" : s;
}
#endif
static FILE *read(const std::string &f) { return fopen(f.c_str(), "rb"); }
static void folder(const std::string &d) { mkdir(d.c_str(), 0755); }
static void drop(const std::string &f) { unlink(f.c_str()); }
static bool move(const std::string &from, const std::string &to) { return !rename(from.c_str(), to.c_str()); }
static int create(const std::string &f) { return ::open(f.c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0644); }
static intptr_t put(int f, const char *p, size_t n) { return ::write(f, p, n); }
static bool settle(int f) { return !fsync(f); }
static bool shut(int f) { return !close(f); }
static int self() { return getpid(); }
static std::vector<std::string> list(const std::string &d) {
  std::vector<std::string> o;
  DIR *h = opendir(d.c_str());
  if (!h) return o;
  while (const dirent *q = o.size() < 2000 ? readdir(h) : nullptr) o.push_back(q->d_name);
  closedir(h);
  return o;
}
static bool find(const std::string &f, bool &plain, long long &size) {
  struct stat st;
  if (stat(f.c_str(), &st)) return false;
  plain = S_ISREG(st.st_mode);
  size = st.st_size;
  return true;
}
#endif
}  // namespace disk

// Memory straight from the system, all zero, and back to it.
#ifdef _WIN32
static void *takePages(size_t n) { return VirtualAlloc(nullptr, n, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE); }
static void givePages(void *p, size_t) { VirtualFree(p, 0, MEM_RELEASE); }

// Numbers that nobody can guess, under the names they have on a Mac.
static uint32_t arc4random() {
  static std::random_device r;  // on Windows this asks the system every time
  return r();
}
static void arc4random_buf(void *p, size_t n) {
  for (size_t i = 0; i < n; i++) ((uint8_t *)p)[i] = (uint8_t)arc4random();
}
static uint32_t arc4random_uniform(uint32_t n) { return (uint32_t)((uint64_t)arc4random() * n >> 32); }
#else
static void *takePages(size_t n) { return mmap(nullptr, n, PROT_READ | PROT_WRITE, MAP_ANON | MAP_PRIVATE, -1, 0); }
static void givePages(void *p, size_t n) { munmap(p, n); }
#endif
