struct Prog {
  GLuint id = 0;
  std::vector<std::pair<std::string, GLint>> loc;
  GLint u(const char *n) {
    for (auto &l : loc)
      if (l.first == n) return l.second;
    GLint g = glGetUniformLocation(id, n);
    loc.push_back({n, g});
    return g;
  }
  void use() { glUseProgram(id); }
  void f(const char *n, float a) { glUniform1f(u(n), a); }
  void i(const char *n, int a) { glUniform1i(u(n), a); }
  void v2(const char *n, float a, float b) { glUniform2f(u(n), a, b); }
  void v3(const char *n, vec3 a) { glUniform3f(u(n), a.x, a.y, a.z); }
  void m(const char *n, const mat4 &a) { glUniformMatrix4fv(u(n), 1, GL_FALSE, a.m); }
};
// Every sampler keeps one texture unit for good, so a pass only binds what changes.
enum Unit { TU_NOISE, TU_ATLAS, TU_REFL, TU_SHADOW, TU_WEAR, TU_LDAT, TU_LIDX, TU_WAVE, TU_WORDS, TU_DEF, TU_A, TU_B, TU_C, TU_D, TU_E, TU_LEAF, TU_METER, TU_LYING };
#ifdef GRIDLOCK_SMALL
static const int SHADOW_MAP = 1024;
#define SHADOW_MAP_GLSL "#define SHADOW_MAP 1024.\n"
#else
static const int SHADOW_MAP = 2048;
#define SHADOW_MAP_GLSL "#define SHADOW_MAP 2048.\n"
#endif
static GLuint compileStage(GLenum t, const char *name, const char *src, bool common, const std::string &defs) {
  GLuint s = glCreateShader(t);
#ifdef GRIDLOCK_ES
  const char *const head = ES_HEAD;
#else
  const char *const head = "#version 410 core\n";
#endif
  const char *p[5] = {head, cellLand() ? SHADOW_MAP_GLSL "#define MELB true\n" : SHADOW_MAP_GLSL "#define MELB false\n", defs.c_str(), common ? GLSL_COMMON : "", src};
  glShaderSource(s, 5, p, nullptr);
  glCompileShader(s);
  GLint ok;
  glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
  if (!ok) {
    char log[4096];
    glGetShaderInfoLog(s, sizeof log, nullptr, log);
    fprintf(stderr, "shader %s failed:\n%s\n", name, log);
    exit(1);
  }
  return s;
}
static Prog makeProg(const char *name, const char *vs, const char *fs, const std::string &defs = "", bool vsCommon = false, bool fsCommon = true) {
  Prog p;
  p.id = glCreateProgram();
  GLuint a = compileStage(GL_VERTEX_SHADER, name, vs, vsCommon, defs), b = compileStage(GL_FRAGMENT_SHADER, name, fs, fsCommon, defs);
  glAttachShader(p.id, a);
  glAttachShader(p.id, b);
  glLinkProgram(p.id);
  GLint ok;
  glGetProgramiv(p.id, GL_LINK_STATUS, &ok);
  if (!ok) {
    char log[4096];
    glGetProgramInfoLog(p.id, sizeof log, nullptr, log);
    fprintf(stderr, "link %s failed:\n%s\n", name, log);
    exit(1);
  }
  glDeleteShader(a);
  glDeleteShader(b);
  GLuint k = glGetUniformBlockIndex(p.id, "Frame");
  if (k != GL_INVALID_INDEX) glUniformBlockBinding(p.id, k, 0);
  p.use();
  static const std::pair<const char *, int> un[] = {{"uNoise", TU_NOISE}, {"uAtlas", TU_ATLAS}, {"uRefl", TU_REFL}, {"uShadow", TU_SHADOW}, {"uWear", TU_WEAR},
                                                    {"uLDat", TU_LDAT},   {"uLIdx", TU_LIDX},   {"uWave", TU_WAVE}, {"uWords", TU_WORDS},   {"uDef", TU_DEF},
                                                    {"uLeaf", TU_LEAF},   {"uMeter", TU_METER}, {"uLying", TU_LYING}, {"uTex", TU_A},     {"uZ", TU_B},           {"uDepth", TU_C},
                                                    {"uBloom", TU_D},     {"uSsr", TU_D},       {"uAO", TU_E},      {"uRoof", TU_E},        {"uFont", TU_A}};
  for (auto &q : un) {
    GLint l = glGetUniformLocation(p.id, q.first);
    if (l >= 0) glUniform1i(l, q.second);
  }
  return p;
}

