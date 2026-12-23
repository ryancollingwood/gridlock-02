struct Target {
  GLuint fb = 0, tex = 0, depth = 0;
  int w = 0, h = 0;
};
static GLuint makeTex(int w, int h, GLenum ifmt, GLenum fmt, GLenum type, const void *px, bool lin = true, GLenum wrap = GL_CLAMP_TO_EDGE) {
  GLuint t;
  glGenTextures(1, &t);
  glBindTexture(GL_TEXTURE_2D, t);
  glTexImage2D(GL_TEXTURE_2D, 0, ifmt, w, h, 0, fmt, type, px);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, lin ? GL_LINEAR : GL_NEAREST);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, lin ? GL_LINEAR : GL_NEAREST);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, wrap);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, wrap);
  return t;
}
static void mips() {
  glGenerateMipmap(GL_TEXTURE_2D);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
  glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MAX_ANISOTROPY_EXT, 8);
}

struct View {
  vec3 eye, at;
  float fov = 1.0f, roll = 0;
  vec3 up{0, 1, 0};
  float dof = 0, focus = 6, vhs = 0, fade = 1, sat = 1.04f;
  vec3 keep;
  float low = 0;
  bool live = false;
};  // live: the camera behind the player. What moves in between it and keep, or the point low metres below, is drawn thin
struct Puddle {
  float x, z, r, sq;
};
static std::vector<Puddle> gPuddles;  // laid by the city; the renderer mirrors in them and wheels splash through them
struct PartV {
  float px, py, pz, s;
  uint8_t c[4];
  float qx, qy, k, pad;
};

