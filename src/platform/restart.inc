#ifndef GAME_TEST
#ifdef _WIN32
// Windows cannot put another program in the place of this one: it starts a second one and ends this one at once.
void Desk::again(const std::vector<std::string> &args) {
  std::wstring path(32768, 0);
  const DWORD n = GetModuleFileNameW(nullptr, &path[0], (DWORD)path.size());
  if (!n || n >= path.size()) return;
  path.resize(n);
  // One line for all arguments. Before a quotation mark, also the one at the end, every backslash counts double.
  std::string line;
  for (const std::string &s : args) {
    line += " \"";
    size_t slashes = 0;
    for (char c : s) {
      if (c == '"') line.append(slashes + 1, '\\');
      slashes = c == '\\' ? slashes + 1 : 0;
      line += c;
    }
    line.append(slashes, '\\');
    line += '"';
  }
  std::wstring all = L"\"" + path + L"\"" + disk::wide(line);
  STARTUPINFOW how = {};
  how.cb = sizeof how;
  PROCESS_INFORMATION it = {};
  if (!CreateProcessW(path.c_str(), &all[0], nullptr, nullptr, FALSE, 0, nullptr, nullptr, &how, &it)) return;
  AllowSetForegroundWindow(it.dwProcessId);  // else its window would open behind the others
  fflush(nullptr);
  ExitProcess(0);
}
#elif defined(__ANDROID__)
// An app cannot start itself. It leaves a note with the arguments, and a second, tiny process ends this one and opens the game again: see AgainActivity.java.
static std::string noteFile() { return disk::games() + "/again.txt"; }
void Desk::again(const std::vector<std::string> &args) {
  FILE *const f = fopen(noteFile().c_str(), "wb");
  if (!f) return;
  for (const std::string &s : args) fprintf(f, "%s\n", s.c_str());
  fclose(f);
  JNIEnv *const env = (JNIEnv *)SDL_GetAndroidJNIEnv();
  const jobject activity = (jobject)SDL_GetAndroidActivity();
  if (!env || !activity) return;
  const jclass c = env->GetObjectClass(activity);
  if (const jmethodID m = env->GetMethodID(c, "again", "()V")) {
    env->CallVoidMethod(activity, m);
    SDL_Delay(10000);  // it does not come back from this
  }
}
// The note that the last run has left, once.
static std::vector<std::string> noteLeft() {
  std::vector<std::string> o;
  if (FILE *f = fopen(noteFile().c_str(), "rb")) {
    char b[256];
    while (fgets(b, sizeof b, f)) {
      std::string s(b);
      while (!s.empty() && (s.back() == '\n' || s.back() == '\r')) s.pop_back();
      o.push_back(s);
    }
    fclose(f);
    unlink(noteFile().c_str());
  }
  return o;
}
#else
void Desk::again(const std::vector<std::string> &args) {
  char path[4096];
#ifdef __APPLE__
  uint32_t size = sizeof path;
  if (_NSGetExecutablePath(path, &size)) return;
#else
  const ssize_t n = readlink("/proc/self/exe", path, sizeof path - 1);
  if (n <= 0) return;
  path[n] = 0;
#endif
  std::vector<char *> a{path};
  for (const std::string &s : args) a.push_back(const_cast<char *>(s.c_str()));
  a.push_back(nullptr);
  execv(path, a.data());
}
#endif
#endif
