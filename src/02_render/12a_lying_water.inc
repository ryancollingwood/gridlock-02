  // ---- puddles that somebody has painted, and water of the new kind: see Lying in city/05h_puddles.inc ----
  GLuint lyingTex = 0;
  int lyingVer = -1;
  bool lyingNear = false;  // something of it is close enough to mirror what is on the screen
  static constexpr float LYING_FAR = 60;
  void layWater(vec3 eye) {
    const Lying &l = gLying;
    lyingNear = l.near(eye, LYING_FAR);
    fr.lying = {(float)l.x0, (float)l.z0, (float)l.w, (float)l.h};  // no width: there is nothing, and the shaders do not look at the picture
    fr.rainP.y = lyingNear;
    if (!l.w || lyingVer == l.version) return tex(TU_LYING, GL_TEXTURE_2D, l.w ? lyingTex : noise);
    lyingVer = l.version;
    if (!lyingTex) lyingTex = makeTex(1, 1, GL_RGBA8, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
    tex(TU_LYING, GL_TEXTURE_2D, lyingTex);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, l.w, l.h, 0, GL_RGBA, GL_UNSIGNED_BYTE, l.px.data());
  }
