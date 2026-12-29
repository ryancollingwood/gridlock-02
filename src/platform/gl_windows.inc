// ---- OpenGL on Windows ----
// The library that comes with Windows stops at OpenGL 1.1. Everything newer has to be asked for by name once there is a context. A function that the game begins
// to use needs an entry here; the compiler says so on Windows.
#ifdef _WIN32
// clang-format off
#define GL_LATER(X) \
  X(glAttachShader, GLATTACHSHADER) X(glBeginQuery, GLBEGINQUERY) X(glBindBuffer, GLBINDBUFFER) X(glBindBufferBase, GLBINDBUFFERBASE) \
  X(glBindFramebuffer, GLBINDFRAMEBUFFER) X(glBindRenderbuffer, GLBINDRENDERBUFFER) X(glBindVertexArray, GLBINDVERTEXARRAY) \
  X(glBlendFuncSeparate, GLBLENDFUNCSEPARATE) X(glBlitFramebuffer, GLBLITFRAMEBUFFER) X(glBufferData, GLBUFFERDATA) \
  X(glCheckFramebufferStatus, GLCHECKFRAMEBUFFERSTATUS) X(glCompileShader, GLCOMPILESHADER) X(glCreateProgram, GLCREATEPROGRAM) \
  X(glCreateShader, GLCREATESHADER) X(glDeleteBuffers, GLDELETEBUFFERS) X(glDeleteFramebuffers, GLDELETEFRAMEBUFFERS) \
  X(glDeleteRenderbuffers, GLDELETERENDERBUFFERS) X(glDeleteShader, GLDELETESHADER) X(glDeleteVertexArrays, GLDELETEVERTEXARRAYS) \
  X(glDrawElementsInstanced, GLDRAWELEMENTSINSTANCED) X(glEnableVertexAttribArray, GLENABLEVERTEXATTRIBARRAY) X(glEndQuery, GLENDQUERY) \
  X(glFramebufferRenderbuffer, GLFRAMEBUFFERRENDERBUFFER) X(glFramebufferTexture2D, GLFRAMEBUFFERTEXTURE2D) \
  X(glFramebufferTextureLayer, GLFRAMEBUFFERTEXTURELAYER) X(glGenBuffers, GLGENBUFFERS) X(glGenFramebuffers, GLGENFRAMEBUFFERS) \
  X(glGenQueries, GLGENQUERIES) X(glGenRenderbuffers, GLGENRENDERBUFFERS) X(glGenVertexArrays, GLGENVERTEXARRAYS) \
  X(glGenerateMipmap, GLGENERATEMIPMAP) X(glGetProgramInfoLog, GLGETPROGRAMINFOLOG) X(glGetProgramiv, GLGETPROGRAMIV) \
  X(glGetQueryObjectiv, GLGETQUERYOBJECTIV) X(glGetQueryObjectui64v, GLGETQUERYOBJECTUI64V) X(glGetShaderInfoLog, GLGETSHADERINFOLOG) \
  X(glGetShaderiv, GLGETSHADERIV) X(glGetUniformBlockIndex, GLGETUNIFORMBLOCKINDEX) X(glGetUniformLocation, GLGETUNIFORMLOCATION) \
  X(glLinkProgram, GLLINKPROGRAM) X(glMultiDrawArrays, GLMULTIDRAWARRAYS) \
  X(glRenderbufferStorageMultisample, GLRENDERBUFFERSTORAGEMULTISAMPLE) X(glSampleMaski, GLSAMPLEMASKI) X(glShaderSource, GLSHADERSOURCE) \
  X(glTexImage2DMultisample, GLTEXIMAGE2DMULTISAMPLE) X(glUniform1f, GLUNIFORM1F) X(glUniform1i, GLUNIFORM1I) X(glUniform2f, GLUNIFORM2F) \
  X(glUniform3f, GLUNIFORM3F) X(glUniform4f, GLUNIFORM4F) X(glUniform4fv, GLUNIFORM4FV) X(glUniformBlockBinding, GLUNIFORMBLOCKBINDING) \
  X(glUniformMatrix4fv, GLUNIFORMMATRIX4FV) X(glUseProgram, GLUSEPROGRAM) X(glVertexAttrib1f, GLVERTEXATTRIB1F) \
  X(glVertexAttrib4f, GLVERTEXATTRIB4F) X(glVertexAttribDivisor, GLVERTEXATTRIBDIVISOR) X(glVertexAttribPointer, GLVERTEXATTRIBPOINTER) \
  X(glActiveTexture, GLACTIVETEXTURE) X(glTexImage3D, GLTEXIMAGE3D) X(glTexSubImage3D, GLTEXSUBIMAGE3D)
// clang-format on
// SDL's header declares these three as if the library had them.
#define glActiveTexture glActiveTexture_
#define glTexImage3D glTexImage3D_
#define glTexSubImage3D glTexSubImage3D_
#define X(name, type) static PFN##type##PROC name = nullptr;
GL_LATER(X)
#undef X
// The name of the first function that is missing, or null when all are there. The context must be the current one.
static const char *loadGL() {
#define GL_TEXT(name) #name
#define X(name, type)                                                       \
  {                                                                         \
    std::string s = GL_TEXT(name);                                          \
    if (s.back() == '_') s.pop_back();                                      \
    name = (PFN##type##PROC)SDL_GL_GetProcAddress(s.c_str());               \
    if (!name) return GL_TEXT(name);                                        \
  }
  GL_LATER(X)
#undef X
#undef GL_TEXT
  return nullptr;
}
#endif
