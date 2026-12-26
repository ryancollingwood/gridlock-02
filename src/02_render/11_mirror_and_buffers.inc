  // Height of the mirror plane: the street, the raised park or the fountain pool, whichever water is closest in view.
  float mirrorPlane(vec3 eye, vec3 fwd) const {
    float best = 1e9f, y = 0;
    for (auto &q : gPuddles) {
      bool pool = q.r < .1f;
      float r = pool ? 3.2f : q.r, dx = std::max(0.f, fabsf(q.x - eye.x) - r), dz = std::max(0.f, fabsf(q.z - eye.z) - r * q.sq), d = dx * dx + dz * dz;
      if ((q.x - eye.x) * fwd.x + (q.z - eye.z) * fwd.z < -r) d += 900;
      if (d < best) {
        best = d;
        y = pool ? .42f : fabsf(q.z) < 6 ? 0.f : .14f;
      }
    }
    return y;
  }
  // Screen rectangle, in mirror-texture pixels, that covers the skate block's visible puddles. Returns false when there are none within sight.
  bool mirrorRect(const mat4 &VP, vec3 eye, int *rc) const {
    float x0 = 1, y0 = 1, x1 = -1, y1 = -1;
    Cull cu(VP, true);
    for (auto &q : gPuddles) {
      bool pool = q.r < .1f;
      float r = pool ? 3.4f : q.r * 1.1f, y = pool ? .42f : fabsf(q.z) < 6 ? 0.f : .14f, hz = pool ? r : r * q.sq;
      if (fabsf(q.x - eye.x) + fabsf(q.z - eye.z) > 95 || eye.y > 30 || cu.out({q.x, y, q.z}, {r, .05f, hz})) continue;
      for (int i = 0; i < 4; i++) {
        vec3 p{q.x + (i & 1 ? r : -r), y, q.z + (i & 2 ? hz : -hz)};
        float w = VP.m[3] * p.x + VP.m[7] * p.y + VP.m[11] * p.z + VP.m[15];
        if (w < .2f) {
          x0 = y0 = -1;
          x1 = y1 = 1;
          break;
        }
        vec3 c = xform(VP, p) / w;
        x0 = std::min(x0, c.x);
        x1 = std::max(x1, c.x);
        y0 = std::min(y0, c.y);
        y1 = std::max(y1, c.y);
      }
    }
    x0 = clampf(x0 - .06f, -1, 1);
    y0 = clampf(y0 - .10f, -1, 1);
    x1 = clampf(x1 + .06f, -1, 1);
    y1 = clampf(y1 + .10f, -1, 1);
    if (x1 <= x0 || y1 <= y0) return false;
    rc[0] = (int)((x0 * .5f + .5f) * refl.w);
    rc[1] = (int)((y0 * .5f + .5f) * refl.h);
    rc[2] = (int)((x1 - x0) * .5f * refl.w) + 1;
    rc[3] = (int)((y1 - y0) * .5f * refl.h) + 1;
    return true;
  }
  static Target makeTarget(int w, int h, GLenum fmt, bool dep) {
    Target t;
    t.w = w;
    t.h = h;
    glGenFramebuffers(1, &t.fb);
    glBindFramebuffer(GL_FRAMEBUFFER, t.fb);
    t.tex = makeTex(w, h, fmt, GL_RGBA, GL_FLOAT, nullptr);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, t.tex, 0);
    if (dep) {
      t.depth = makeTex(w, h, GL_DEPTH_COMPONENT32F, GL_DEPTH_COMPONENT, GL_FLOAT, nullptr, false);
      glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, t.depth, 0);
    }
    return t;
  }
  static void freeTarget(Target &t) {
    if (t.fb) {
      glDeleteFramebuffers(1, &t.fb);
      glDeleteTextures(1, &t.tex);
      if (t.depth) glDeleteTextures(1, &t.depth);
    }
    t = Target();
  }
  void resize(int w, int h) {
    if (w == W && h == H) return;
    W = w;
    H = h;
    if (msFb) {
#ifdef GRIDLOCK_ES
      glDeleteTextures(1, &msTex);
#endif
      glDeleteFramebuffers(1, &msFb);
      glDeleteRenderbuffers(1, &msCol);
      glDeleteTextures(1, &msDep);
    }
    glGenFramebuffers(1, &msFb);
    glBindFramebuffer(GL_FRAMEBUFFER, msFb);
#ifdef GRIDLOCK_ES
    es::manySamples(w, h, msTex, msDep);
#else
    glGenRenderbuffers(1, &msCol);
    glBindRenderbuffer(GL_RENDERBUFFER, msCol);
    glRenderbufferStorageMultisample(GL_RENDERBUFFER, 4, GL_RGBA16F, w, h);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_RENDERBUFFER, msCol);
    glGenTextures(1, &msDep);
    glBindTexture(GL_TEXTURE_2D_MULTISAMPLE, msDep);
    glTexImage2DMultisample(GL_TEXTURE_2D_MULTISAMPLE, 4, GL_DEPTH_COMPONENT32F, w, h, GL_TRUE);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D_MULTISAMPLE, msDep,
                           0);  // a texture, so the post passes can read depth without a resolve
#endif
    for (Target *t : {&hdr, &refl, &zT, &ssrT, &aoT, &aoB, &airT}) freeTarget(*t);
    for (auto &b : bloom) freeTarget(b);
    int hw = std::max(1, w / 2), hh = std::max(1, h / 2);
    hdr = makeTarget(w, h, GL_RGBA16F, false);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, 5);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glGenerateMipmap(GL_TEXTURE_2D);
    airT = makeTarget(std::max(1, w / 2), std::max(1, h / 2), GL_R11F_G11F_B10F, false);
    if (!eyeT.fb) eyeT = makeTarget(1, 1, GL_RGBA16F, false), lastHour = -9;
    refl = makeTarget(hw, hh, GL_RGBA16F, true);
    zT = makeTarget(hw, hh, GL_R32F, false);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    ssrT = makeTarget(hw, hh, GL_RGBA16F, false);
    aoT = makeTarget(hw, hh, GL_RG16F, false);
    aoB = makeTarget(hw, hh, GL_RG8, false);
    int bw = w / 2, bh = h / 2;
    for (auto &b : bloom) {
      bw = std::max(1, bw / 2);
      bh = std::max(1, bh / 2);
      b = makeTarget(bw, bh, GL_R11F_G11F_B10F, false);
    }
  }
  static void tex(int u, GLenum t, GLuint id) {
    glActiveTexture(GL_TEXTURE0 + u);
    glBindTexture(t, id);
  }
  static void common(Prog &p, vec3 cam, float w, float h) {
    p.use();
    p.v3("uCam", cam);
    p.v2("uRes", w, h);
  }
  void full(Target &t) {
    glBindFramebuffer(GL_FRAMEBUFFER, t.fb);
    glViewport(0, 0, t.w, t.h);
    glBindVertexArray(emptyVao);
  }

