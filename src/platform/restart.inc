#ifndef GAME_TEST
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
