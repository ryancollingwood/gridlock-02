// ---- OpenGL ES ----
// Phones have OpenGL ES 3.1 where the game was written for OpenGL 4.1. Most of it is the same. What is not is put right here, under the names the renderer
// uses; what the shaders have to know is in ES_HEAD.
#ifdef GRIDLOCK_ES
// Things that ES does without. Switching them does nothing: the shaders do it instead (NO_DEPTH_CLAMP, CLIP_BY_HAND), or it is always on.
#define GL_DEPTH_CLAMP 0
#define GL_CLIP_DISTANCE0 0
#define GL_MULTISAMPLE 0
#define GL_RGBA16 0x805B
#ifndef GL_TEXTURE_MAX_ANISOTROPY_EXT
#define GL_TEXTURE_MAX_ANISOTROPY_EXT 0x84FE
#endif
#ifndef GL_TIME_ELAPSED
#define GL_TIME_ELAPSED 0x88BF
#endif

static const char *const ES_HEAD =
    "#version 310 es\nprecision highp float; precision highp int; precision highp sampler2D; precision highp sampler2DArray; precision highp sampler2DShadow; "
    "precision highp sampler2DArrayShadow; precision highp usampler2D; precision highp sampler2DMS;\n#define NO_DEPTH_CLAMP\n#define CLIP_BY_HAND\n";

namespace es {
static bool has(const char *name) {
  GLint n = 0;
  glGetIntegerv(GL_NUM_EXTENSIONS, &n);
  for (GLint i = 0; i < n; i++) {
    const char *s = (const char *)glGetStringi(GL_EXTENSIONS, (GLuint)i);
    if (s && !strcmp(s, name)) return true;
  }
  return false;
}
static bool clock() {  // whether the GPU can say how long it took
  static const bool b = has("GL_EXT_disjoint_timer_query");
  return b;
}
static bool blunt() {  // no anisotropic filtering: asking for it would be an error
  static const bool b = !has("GL_EXT_texture_filter_anisotropic");
  return b;
}
// What is missing for the game to run, or null.
static const char *lacks() {
  GLint a = 0, b = 0;
  glGetIntegerv(GL_MAJOR_VERSION, &a);
  glGetIntegerv(GL_MINOR_VERSION, &b);
  if (a * 10 + b < 31) return "OpenGL ES 3.1";
  if (a * 10 + b < 32 && !has("GL_EXT_color_buffer_float")) return "drawing into float textures (GL_EXT_color_buffer_float)";
  return nullptr;
}
#ifdef GRIDLOCK_GL_TALK
}  // namespace es
#include <dlfcn.h>
#include <map>
#include <unwind.h>
namespace es {
// For looking for mistakes: what the driver has to say goes to the log, each thing a few times.
static void GL_APIENTRY said(GLenum, GLenum kind, GLuint id, GLenum how, GLsizei, const GLchar *s, const void *) {
  static std::map<GLuint, int> times;
  if (how != 0x826B && times[id]++ < 4) {
    SDL_Log("OpenGL %x %u: %s", kind, id, s);
    _Unwind_Backtrace([](_Unwind_Context *c, void *) {  // where from: addresses for llvm-addr2line
      Dl_info i;
      const void *at = (const void *)_Unwind_GetIP(c);
      if (dladdr(at, &i) && i.dli_fname && strstr(i.dli_fname, "libmain")) SDL_Log("OpenGL   from 0x%zx", (size_t)at - (size_t)i.dli_fbase);
      return _URC_NO_REASON;
    }, nullptr);
  }
}
static void talk() {
  typedef void(GL_APIENTRYP Set)(void(GL_APIENTRY *)(GLenum, GLenum, GLuint, GLenum, GLsizei, const GLchar *, const void *), const void *);
  const Set set = (Set)SDL_GL_GetProcAddress("glDebugMessageCallbackKHR");
  if (set) set(said, nullptr);
  glEnable(0x92E0);
  glEnable(0x8242);  // at once, not some time later
  SDL_Log("OpenGL talks: %d", set != nullptr);
}
#endif
// Colour and depth of the main picture, for the framebuffer that is bound: four samples, or fewer if the GPU cannot do that. Both are textures. With a
// renderbuffer for the colours, ANGLE (the emulator, and some phones) says that the two have different numbers of samples.
static void manySamples(GLsizei w, GLsizei h, GLuint &colour, GLuint &depth) {
  static GLsizei n = 4;
  for (;; n /= 2) {
    glGenTextures(1, &colour);
    glBindTexture(GL_TEXTURE_2D_MULTISAMPLE, colour);
    glTexStorage2DMultisample(GL_TEXTURE_2D_MULTISAMPLE, n, GL_RGBA16F, w, h, GL_TRUE);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D_MULTISAMPLE, colour, 0);
    glGenTextures(1, &depth);
    glBindTexture(GL_TEXTURE_2D_MULTISAMPLE, depth);
    glTexStorage2DMultisample(GL_TEXTURE_2D_MULTISAMPLE, n, GL_DEPTH_COMPONENT32F, w, h, GL_TRUE);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D_MULTISAMPLE, depth, 0);
    const GLenum is = glCheckFramebufferStatus(GL_FRAMEBUFFER);
    if (is == GL_FRAMEBUFFER_COMPLETE || n == 1) {
      if (is != GL_FRAMEBUFFER_COMPLETE) fprintf(stderr, "no framebuffer with several samples: %x\n", is);
      return;
    }
    while (glGetError() != GL_NO_ERROR) {
    }
    glDeleteTextures(1, &colour);
    glDeleteTextures(1, &depth);
  }
}

static void enable(GLenum c) {
  if (c) glEnable(c);
}
static void disable(GLenum c) {
  if (c) glDisable(c);
}
static void parameterf(GLenum t, GLenum what, GLfloat v) {
  if (what != GL_TEXTURE_MAX_ANISOTROPY_EXT || !blunt()) glTexParameterf(t, what, v);
}
static void drawBuffer(GLenum b) { glDrawBuffers(1, &b); }
static void multiDrawArrays(GLenum mode, const GLint *first, const GLsizei *count, GLsizei n) {
  for (GLsizei i = 0; i < n; i++)
    if (count[i] > 0) glDrawArrays(mode, first[i], count[i]);
}
// ES wants the outer format to belong to the inner one, also when there is no picture to go with it, and has no plain 16 bit textures.
static void image2D(GLenum t, GLint level, GLint ifmt, GLsizei w, GLsizei h, GLint border, GLenum fmt, GLenum type, const void *px) {
  std::vector<float> f;
  switch (ifmt) {
    case GL_RGBA16:
      if (px) {
        f.resize((size_t)w * h * 4);
        for (size_t i = 0; i < f.size(); i++) f[i] = ((const uint16_t *)px)[i] / 65535.f;
        px = f.data();
      }
      ifmt = GL_RGBA16F, type = GL_FLOAT;
      break;
    case GL_R11F_G11F_B10F: fmt = GL_RGB; break;
    case GL_RG16F: fmt = GL_RG; break;
    case GL_R32F: fmt = GL_RED; break;
    case GL_RG8: fmt = GL_RG, type = GL_UNSIGNED_BYTE; break;
    case GL_DEPTH_COMPONENT24: type = GL_UNSIGNED_INT; break;
    default: break;
  }
  glTexImage2D(t, level, ifmt, w, h, border, fmt, type, px);
}
static void queryResult(GLuint q, GLenum what, GLuint64 *ns) {
  typedef void(GL_APIENTRYP Get)(GLuint, GLenum, GLuint64 *);
  static const Get get = (Get)SDL_GL_GetProcAddress("glGetQueryObjectui64vEXT");
  *ns = 0;
  if (get) get(q, what, ns);
}
static void queryReady(GLuint q, GLenum what, GLint *is) {
  GLuint u = 0;
  glGetQueryObjectuiv(q, what, &u);
  *is = (GLint)u;
}
}  // namespace es
#define glEnable es::enable
#define glDisable es::disable
#define glTexParameterf es::parameterf
#define glDrawBuffer es::drawBuffer
#define glMultiDrawArrays es::multiDrawArrays
#define glTexImage2D es::image2D
#define glGetQueryObjectui64v es::queryResult
#define glGetQueryObjectiv es::queryReady
#endif
