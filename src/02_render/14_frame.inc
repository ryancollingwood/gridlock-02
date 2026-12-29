  // ---- profiling, and the resolution the main loop should use ----------------
  // scale follows the GPU's own time: down in steps when a frame needs more than the budget, back up when there is plenty to spare.
  GLuint tq[4] = {};
  int tqAt = 0;
  bool tqOn[4] = {};
  float gpuMs = 0;
  int calm = 0;
  float budget = 13.5f;
  bool dozing = false;  // dozing: only a few pictures a second are made and the chip runs at its slowest, which says nothing about what it can do
  int tqTurn = 0;       // only one picture in four is timed: asking costs a break in the GPU's work
#ifdef GRIDLOCK_ES
  static bool clock() { return es::clock(); }
#else
  static bool clock() { return true; }
#endif
  // For graphics without a clock: every: ms between two pictures, beat: ms between two of the screen's. Pictures that come late were too much work, but those
  // that come in time do not say how much room there is. So it goes up again seldom.
  int intime = 0;
  void guess(float every, float beat) {
    if (clock() || every > 400) return;
    const bool late = every > beat * 1.3f;
    intime = late ? 0 : intime + 1;
    gpuMs = lerp(gpuMs, late ? budget * every / beat : budget * (intime > 1800 ? .28f : .8f), .1f);
    const float s = scale;
    pace();
    if (scale > s) intime = 0;
  }
  void clockStart() {
    if (!clock()) return;
    if (tqTurn = (tqTurn + 1) & 3; tqTurn) return;
    if (!tq[0]) glGenQueries(4, tq);
    if (tqOn[tqAt]) {
      GLint ok = 0;
      glGetQueryObjectiv(tq[tqAt], GL_QUERY_RESULT_AVAILABLE, &ok);
      if (ok) {
        GLuint64 ns = 0;
        glGetQueryObjectui64v(tq[tqAt], GL_QUERY_RESULT, &ns);
        float ms = ns * 1e-6f;
        if (ms > .05f && ms < 400) {
          gpuMs = gpuMs == 0 ? ms : lerp(gpuMs, ms, .2f);
          pace();
        }
      }
    }
    glBeginQuery(GL_TIME_ELAPSED, tq[tqAt]);
  }
  void clockStop() {
    if (!clock() || tqTurn) return;
    glEndQuery(GL_TIME_ELAPSED);
    tqOn[tqAt] = true;
    tqAt = (tqAt + 1) & 3;
  }
#ifdef GRIDLOCK_SMALL
  bool lite = true;
#else
  bool lite =
      false;
#endif  // the last resort for slow graphics: coarser meshes sooner, no mirrored scene, no beams of light, no reflections of the screen on dry ground
  void pace() {
    if (dozing) calm = 0;
    if (++calm < 12) return;
    float s = scale;
    if (gpuMs > budget) {
      if (scale > .55f)
        s = std::max(.55f, scale * .88f);
      else if (!lite && gpuMs > budget * 1.1f) {
        lite = true;
        calm = 0;
      }
    } else if (gpuMs < budget * .62f && calm > 60) {
      if (scale < 1)
        s = std::min(1.f, scale / .88f);
      else if (lite && gpuMs < budget * .3f) {
        lite = false;
        calm = 0;
      }
    }
    if (s != scale) {
      gpuMs *= s * s / (scale * scale);
      scale = s;
      calm = 0;
    }
  }

  void render(const View &v, vec3 focus, GLuint outFb, int outW, int outH) {
    clockStart();
    mat4 P = mPersp(v.fov, (float)W / H, nearZ, farZ);
    vec3 fwd = norm(v.at - v.eye), upv = v.up;
    if (v.roll != 0) upv = qrot(qaxis(fwd, v.roll), upv);
    mat4 Vm = mLook(v.eye, v.at, upv), VP = P * Vm;
    environment();
    lampLights(v.eye);
    airLights(v.eye, fwd);
    gridLights(v.eye);
    lights.clear();
    sortInsts();
    // which shadow maps need work: the sun moves in steps of a thirtieth of a degree, the big maps take turns
    static const float R[CASC] = {12, 48, 175, 760}, SNAP[CASC] = {0, 8, 24, 110};
    static const int WAIT[CASC] = {0, 0, 14, 45};
    vec3 ls = norm(vec3{sun.x, std::max(sun.y, .055f), sun.z});
    if (len(ls - shSun) > .0005f) shSun = ls;
    const bool lit = sunCol.y > .002f;
    bool redo[CASC] = {true, false, false, false};
    int budget = 1;
    for (int c = 0; c < CASC; c++) {
      Casc &k = cs[c];
      float g = SNAP[c];
      vec3 a = c == 0 ? focus : v.eye + flat(fwd) * (c == 1 ? 16.f : c == 2 ? 40.f : 0.f);
      if (c) a = {floorf(a.x / g + .5f) * g, c == 1 ? floorf(a.y / 6) * 6 : 0.f, floorf(a.z / g + .5f) * g};
      k.age++;
      bool moved = len(a - k.at) > .01f, far = len(a - k.at) > R[c] * .4f;
      if (c) {
        redo[c] = lit && (far || ((moved || k.ver != statVer || len(k.sun - shSun) > 1e-6f) && k.age > WAIT[c]));
        if (c >= 2 && redo[c] && !far && budget-- <= 0) redo[c] = false;
      }
      if (redo[c]) {
        k.at = a;
        k.sun = shSun;
        k.ver = statVer;
        k.age = 0;
        k.M = sunView(a, shSun, R[c]);
      }
      fr.sh[c] = k.M;
    }
    const bool raining = gEnv.rain > .02f || gEnv.wet > .02f;
    vec3 ra{floorf(v.eye.x / 10) * 10, 0, floorf(v.eye.z / 10) * 10};
    fr.rainM = mOrtho(-45, 45, -45, 45, 1, 460) * mLook(ra + vec3{0, 420, 0}, ra, {0, 0, -1});
    fr.rainP = {fr.envA.x * smooth(.2f, .45f, v.vhs) * .9f, 0, 0, 0};
    layWater(v.eye);
    const float plane = mirrorPlane(v.eye, fwd);
    int rc[4];
    const bool mirror = mirrorRect(VP, v.eye, rc) && !lite;
    mat4 M;
    M.m[5] = -1;
    M.m[13] = 2 * plane;
    mat4 RVP = P * Vm * M;
    vec3 rcam{v.eye.x, 2 * plane - v.eye.y, v.eye.z};
    const float px = 2 * tanf(v.fov * .5f) / H * (lite ? 2.8f : 1.6f), crude = lite ? 6.f : 3.f;
    auto TX = [crude](int c) { return R[c] / SM * crude; };
    const Cull view(VP, true);
    hang(view, VP, v.eye);
    std::vector<Batch> inMain = pick(view, v.eye, px, 0, 1e9f, &veil, 0), inMirror, inSh[3], inThin[3];
    bool any = false;
    for (auto &q : insts) any |= q.thin > 0;
    if (any)
      for (int k = 0; k < 3; k++) inThin[k] = pick(view, v.eye, px, 0, 1e9f, nullptr, k + 1);
    if (mirror) inMirror = pick(Cull(RVP, true), rcam, px * 3, 0, 130);
    if (lit)
      for (int c = 0; c < 3; c++) inSh[c] = pick(Cull(fr.sh[c], false), v.eye, c ? .004f : 0.f, TX(c));
    glBindBuffer(GL_ARRAY_BUFFER, ivb);
    if (!iv.empty()) glBufferData(GL_ARRAY_BUFFER, iv.size() * sizeof(InstV), iv.data(), GL_STREAM_DRAW);
    tex(TU_DEF, GL_TEXTURE_2D, defTex);
    if (defN) glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, LN + 1, defN, GL_RGBA, GL_FLOAT, defs.data());
    defN = 0;
    glBindBuffer(GL_UNIFORM_BUFFER, ubo);
    glBufferData(GL_UNIFORM_BUFFER, sizeof fr, &fr, GL_STREAM_DRAW);
    glBindBufferBase(GL_UNIFORM_BUFFER, 0, ubo);
    tex(TU_NOISE, GL_TEXTURE_2D, noise);
    tex(TU_ATLAS, GL_TEXTURE_2D_ARRAY, atlas);
    tex(TU_WEAR, GL_TEXTURE_2D, wear);
    tex(TU_WAVE, GL_TEXTURE_2D, wave);
    tex(TU_LEAF, GL_TEXTURE_2D_ARRAY, leaf);
    tex(TU_WORDS, GL_TEXTURE_2D, words);
    tex(TU_LDAT, GL_TEXTURE_2D, lDat);
    tex(TU_LIDX, GL_TEXTURE_2D, lIdx);
    tex(TU_REFL, GL_TEXTURE_2D, noise);

    glEnable(GL_DEPTH_TEST);
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
    glDisable(GL_CULL_FACE);
    glDepthFunc(GL_LEQUAL);
    glEnable(GL_POLYGON_OFFSET_FILL);
    glPolygonOffset(1.6f, 2.f);
    glEnable(GL_DEPTH_CLAMP);
    glViewport(0, 0, SM, SM);
    tex(TU_SHADOW, GL_TEXTURE_2D_ARRAY, 0);
    if (lit)
      for (int c = 0; c < CASC; c++) {
        const mat4 &M_ = fr.sh[c];
        if (c == 0 || c == 3) {
          if (!redo[c]) continue;
          glBindFramebuffer(GL_FRAMEBUFFER, smFb[c]);
          glClear(GL_DEPTH_BUFFER_BIT);
          cast(M_, true, c ? nullptr : &inSh[0], TX(c));
          continue;
        }
        if (redo[c]) {
          glBindFramebuffer(GL_FRAMEBUFFER, keepFb[c - 1]);
          glClear(GL_DEPTH_BUFFER_BIT);
          cast(M_, true, nullptr, TX(c));
        }
        if (c == 2 && !redo[2] && (farTurn = !farTurn)) continue;  // what moves more than fifty metres away may do so every other picture
        glBindFramebuffer(GL_READ_FRAMEBUFFER, keepFb[c - 1]);
        glBindFramebuffer(GL_DRAW_FRAMEBUFFER, smFb[c]);
        glBlitFramebuffer(0, 0, SM, SM, 0, 0, SM, SM, GL_DEPTH_BUFFER_BIT, GL_NEAREST);
        glBindFramebuffer(GL_FRAMEBUFFER, smFb[c]);
        cast(M_, false, &inSh[c], 0);
      }
    if (raining && (len(ra - roofAt) > .1f || roofVer != statVer)) {
      roofAt = ra;
      roofVer = statVer;
      glBindFramebuffer(GL_FRAMEBUFFER, roofFb);
      glViewport(0, 0, 512, 512);
      glClear(GL_DEPTH_BUFFER_BIT);
      cast(fr.rainM, true, nullptr, .6f);
    }  // what shelters the ground from the rain
    glDisable(GL_POLYGON_OFFSET_FILL);
    glDisable(GL_DEPTH_CLAMP);
    tex(TU_SHADOW, GL_TEXTURE_2D_ARRAY, smTex);
    tex(TU_E, GL_TEXTURE_2D, roofTex);

    if (!parts.empty()) {
      glBindBuffer(GL_ARRAY_BUFFER, partVb);
      glBufferData(GL_ARRAY_BUFFER, parts.size() * sizeof(PartV), parts.data(), GL_STREAM_DRAW);
    }
    auto drawParts = [&](const mat4 &vp, vec3 cam, float w, float h) {
      if (parts.empty()) return;
      common(part, cam, w, h);
      part.m("uVP", vp);
      glBindVertexArray(partVao);
      glDrawArrays(GL_TRIANGLES, 0, (GLsizei)parts.size());
    };
    auto drawSky = [&](const mat4 &vp, vec3 cam, float w, float h) {
      common(sky, cam, w, h);
      sky.m("uIVP", mInv(vp));
      glBindVertexArray(emptyVao);
      glDepthMask(GL_FALSE);
      glDrawArrays(GL_TRIANGLES, 0, 3);
      glDepthMask(GL_TRUE);
    };
    auto opaque = [&](Prog *pr, const mat4 &vp, vec3 cam, float w, float h, const std::vector<Batch> &b) {
      for (int f : {(int)FM_BASE, (int)FM_WALL, (int)FM_RICH, (int)FM_GROUND, (int)FM_CUT}) {
        if (f == FM_CUT) {
          glEnable(GL_BLEND);
          glBlendFuncSeparate(GL_ONE, GL_ZERO, GL_ZERO, GL_ZERO);
          if (pr == scene) glEnable(GL_SAMPLE_ALPHA_TO_COVERAGE);
        }
        Prog &p = pr[f];
        common(p, cam, w, h);
        p.m("uVP", vp);
        p.f("uPlane", plane);
        p.f("uGust", gTime);
        solidSides(f, pr == low);
        play(f);
        play(b, f);
      }
      glDisable(GL_CULL_FACE);
      glDisable(GL_SAMPLE_ALPHA_TO_COVERAGE);
      glDisable(GL_BLEND);
    };
    // Decals: over all that is solid, before the sky and the glass. The mirror strength of wet ground in the alpha stays as it is.
    auto decals = [&](Prog &p, const mat4 &vp, vec3 cam, float w, float h, float small, const Veil *veil_, bool mirrored) {
      if (stuck.empty()) return;
      see(Cull(vp, true), stuck, cam, small, 0, 1e9f, veil_);
      if (runs[FM_DECAL].empty()) return;
      glEnable(GL_BLEND);
      glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ZERO, GL_ONE);
      glDepthMask(GL_FALSE);
      glEnable(GL_CULL_FACE);  // it belongs to one side of its wall
      glFrontFace(mirrored ? GL_CW : GL_CCW);
      common(p, cam, w, h);
      p.m("uVP", vp);
      p.f("uPlane", plane);
      glUniform4f(p.u("uGone"), gone.x, gone.y, gone.z, gone.w);
      p.i("uGoneId", goneId);
      play(FM_DECAL);
      glDisable(GL_CULL_FACE);
      glDepthMask(GL_TRUE);
      glDisable(GL_BLEND);
    };
    static std::vector<const GpuMesh *> all;
    all = statics;
    all.push_back(&dyn);
    for (auto &q : fades)
      if (!q.rest) all.erase(std::find(all.begin(), all.end(), q.m));
    if (mirror) {  // mirrored scene for the puddles; only the part of the screen that shows them is worth drawing
      full(refl);
      glEnable(GL_SCISSOR_TEST);
      glScissor(rc[0], rc[1], rc[2], rc[3]);
      glClearColor(0, 0, 0, 0);
      glClear(GL_DEPTH_BUFFER_BIT | GL_COLOR_BUFFER_BIT);
      glEnable(GL_CLIP_DISTANCE0);
      see(Cull(RVP, true), all, rcam, px * 3, 0, 260);
      float w = (float)refl.w, h = (float)refl.h;
      opaque(low, RVP, rcam, w, h, inMirror);
      decals(low[FM_DECAL], RVP, rcam, w, h, px * 3, nullptr, true);
      glDisable(GL_CLIP_DISTANCE0);
      drawSky(RVP, rcam, w, h);
      glEnable(GL_BLEND);
      glBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
      glDepthMask(GL_FALSE);
      drawParts(RVP, rcam, w, h);
      glDepthMask(GL_TRUE);
      glDisable(GL_BLEND);
      glDisable(GL_SCISSOR_TEST);
      tex(TU_REFL, GL_TEXTURE_2D, refl.tex);
    }
    // main view
    const float fw = (float)W, fh = (float)H;
    glBindFramebuffer(GL_FRAMEBUFFER, msFb);
    glViewport(0, 0, W, H);
    glClearColor(0, 0, 0, 0);
    glClear(GL_DEPTH_BUFFER_BIT | GL_COLOR_BUFFER_BIT);
    glEnable(GL_MULTISAMPLE);
    see(view, all, v.eye, px, 0, 1e9f, &veil);
    opaque(scene, VP, v.eye, fw, fh, inMain);
    if (!fades.empty()) {
      static const GLbitfield some[] = {0, 1, 9, 11, 15};
      glEnable(GL_SAMPLE_MASK);
      for (auto &q : fades) {
        const GLbitfield b = some[(int)(q.k * 4 + .5f)];
        glSampleMaski(0, q.rest ? 15 & ~b : b);
        see(view, {q.m}, v.eye, px, 0, 1e9f, &veil);
        opaque(scene, VP, v.eye, fw, fh, {});
      }
      glDisable(GL_SAMPLE_MASK);
    }
    auto thinly = [&](const std::function<void(const std::vector<Batch> &)> &draw) {
      static const GLbitfield some[] = {11, 9, 1};
      if (!any) return;
      glEnable(GL_SAMPLE_MASK);
      for (int k = 0; k < 3; k++)
        if (!inThin[k].empty()) {
          glSampleMaski(0, some[k]);
          draw(inThin[k]);
        }
      glDisable(GL_SAMPLE_MASK);
    };
    thinly([&](const std::vector<Batch> &b) {
      see(view, {}, v.eye, px);
      opaque(scene, VP, v.eye, fw, fh, b);
    });
    if (cellLand()) {  // edges between two paints: on the ground, and below the decals
      see(view, all, v.eye, px, 0, 1e9f, &veil);
      if (!runs[FM_BLEND].empty()) {
        Prog &p = scene[FM_BLEND];
        glEnable(GL_BLEND);
        glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ZERO, GL_ONE);
        glDepthMask(GL_FALSE);
        common(p, v.eye, fw, fh);
        p.m("uVP", VP);
        p.f("uPlane", plane);
        play(FM_BLEND);
        glDepthMask(GL_TRUE);
        glDisable(GL_BLEND);
      }
    }
    decals(scene[FM_DECAL], VP, v.eye, fw, fh, px, &veil, false);
    drawSky(VP, v.eye, fw, fh);
    glEnable(GL_BLEND);
    glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ZERO, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);
    see(view, glassy, v.eye, px, 0, 1e9f, &veil);
    common(scene[FM_PANE], v.eye, fw, fh);
    scene[FM_PANE].m("uVP", VP);
    play(FM_PANE);
    play(inMain, FM_PANE);
    thinly([&](const std::vector<Batch> &b) { play(b, FM_PANE); });
    glBlendFuncSeparate(GL_ONE, GL_ONE_MINUS_SRC_ALPHA, GL_ZERO, GL_ONE_MINUS_SRC_ALPHA);
    drawParts(VP, v.eye, fw, fh);
    if (gEnv.rain > .02f) {
      common(rainP, v.eye, fw, fh);
      rainP.m("uVP", VP);
      glBindVertexArray(emptyVao);
      glDrawArrays(GL_TRIANGLES, 0, 6 * 14000);
    }
    glDisable(GL_BLEND);
    glDepthMask(GL_TRUE);
    glBindFramebuffer(GL_READ_FRAMEBUFFER, msFb);
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, hdr.fb);
    glBlitFramebuffer(0, 0, W, H, 0, 0, W, H, GL_COLOR_BUFFER_BIT, GL_NEAREST);
    // post
    vec3 sp = v.eye + sun * 100.f;
    const float *m = VP.m;
    float cw = m[3] * sp.x + m[7] * sp.y + m[11] * sp.z + m[15];
    vec3 c = xform(VP, sp);
    vec3 ss{0, 0, 0};
    if (cw > 0 && sunCol.x > .3f) ss = {c.x / cw * .5f + .5f, c.y / cw * .5f + .5f, sat(dot(fwd, sun) * 2.f - .4f) * sat(sunCol.x)};
    glDisable(GL_DEPTH_TEST);
    auto tri = [] { glDrawArrays(GL_TRIANGLES, 0, 3); };
    full(zT);
    linz.use();
    tex(TU_C, GL_TEXTURE_2D_MULTISAMPLE, msDep);
    linz.m("uP", P);
    tri();
    tex(TU_B, GL_TEXTURE_2D, zT.tex);
    tex(TU_A, GL_TEXTURE_2D, hdr.tex);
    const bool river = v.eye.x < -150 || v.eye.x > 1500 || v.eye.y > 25;
    const float th = tanf(v.fov * .5f);
    const vec3 rt = norm(cross(fwd, upv)), rgt = rt * (th * W / H), top = cross(rt, fwd) * th;
    auto rays = [&](Prog &p) {
      p.v3("uFwd", fwd);
      p.v3("uRight", rgt);
      p.v3("uUp", top);
    };
    if (raining || ((river || fr.envA.x > .05f) && !lite) || lyingNear) {  // wet streets, open water and, after dark, polished asphalt mirror what is on the screen
      tex(TU_A, GL_TEXTURE_2D, hdr.tex);
      glGenerateMipmap(GL_TEXTURE_2D);
      full(ssrT);
      common(ssr, v.eye, (float)ssrT.w, (float)ssrT.h);
      ssr.m("uVP", VP);
      rays(ssr);
      tri();
      glBindFramebuffer(GL_FRAMEBUFFER, hdr.fb);
      glViewport(0, 0, W, H);
      tex(TU_D, GL_TEXTURE_2D, ssrT.tex);
      ssrMix.use();
      glEnable(GL_BLEND);
      glBlendFuncSeparate(GL_DST_ALPHA, GL_ONE, GL_ZERO, GL_ONE);
      tri();
      glDisable(GL_BLEND);
    }
    if (!air_.empty() && !lite) {
      full(airT);
      common(air, v.eye, (float)airT.w, (float)airT.h);
      rays(air);
      glUniform4fv(air.u("uL"), (GLsizei)air_.size(), &air_[0].x);
      air.i("uN", (int)air_.size() / 3);
      air.f("uDens", .010f + .018f * fr.envA.z + .10f * sat(gEnv.fog));
      tri();
      glBindFramebuffer(GL_FRAMEBUFFER, hdr.fb);
      glViewport(0, 0, W, H);
      tex(TU_A, GL_TEXTURE_2D, airT.tex);
      copy.use();
      glEnable(GL_BLEND);
      glBlendFuncSeparate(GL_ONE, GL_ONE, GL_ZERO, GL_ONE);
      tri();
      glDisable(GL_BLEND);
      tex(TU_A, GL_TEXTURE_2D, hdr.tex);
    }
    {
      const bool cut = len(v.eye - lastEye) > 12 || fabsf(gEnv.hour - lastHour) > .2f;
      const float dt = clampf(gTime - lastT, 0, .1f);
      lastEye = v.eye;
      lastHour = gEnv.hour;
      lastT = gTime;
      full(eyeT);
      common(meter, v.eye, 1, 1);
      meter.f("uRate", cut ? 1.f : 1 - expf(-1.4f * dt));
      if (cut)
        glDisable(GL_BLEND);
      else
        glEnable(GL_BLEND);
      glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ZERO, GL_ONE);
      tri();
      glDisable(GL_BLEND);
      tex(TU_METER, GL_TEXTURE_2D, eyeT.tex);
    }
    full(aoT);
    common(ao, v.eye, (float)aoT.w, (float)aoT.h);
    ao.m("uP", P);
    tri();
    full(aoB);
    common(blur, v.eye, (float)aoT.w, (float)aoT.h);
    tex(TU_A, GL_TEXTURE_2D, aoT.tex);
    blur.v3("uSunS", ss);
    tri();
    down.use();
    for (int i = 0; i < BL; i++) {
      full(bloom[i]);
      tex(TU_A, GL_TEXTURE_2D, i ? bloom[i - 1].tex : hdr.tex);
      down.f("uFirst", i ? 0 : 1);
      tri();
    }
    up.use();
    glEnable(GL_BLEND);
    glBlendFunc(GL_ONE, GL_ONE);
    for (int i = BL - 1; i > 0; i--) {
      full(bloom[i - 1]);
      tex(TU_A, GL_TEXTURE_2D, bloom[i].tex);
      tri();
    }
    glDisable(GL_BLEND);
    glBindFramebuffer(GL_FRAMEBUFFER, outFb);
    glViewport(0, 0, outW, outH);
    glBindVertexArray(emptyVao);
    common(post, v.eye, (float)outW, (float)outH);
    tex(TU_A, GL_TEXTURE_2D, hdr.tex);
    tex(TU_D, GL_TEXTURE_2D, bloom[0].tex);
    tex(TU_E, GL_TEXTURE_2D, aoB.tex);
    post.v3("uSunS", ss);
    post.f("uVhs", v.vhs);
    post.f("uDof", v.dof);
    post.f("uFocus", v.focus);
    post.f("uFade", v.fade);
    post.f("uSat", v.sat);
    post.f("uNear", nearZ);
    post.f("uFar", farZ);
    tri();
    clockStop();
  }
  vec3 roofAt{1e9f, 0, 0};
  int roofVer = -1;
};
static Renderer R;
