  // ---- geometry -------------------------------------------------------------
  struct Run {
    GLuint vao;
    uint32_t first, n;
  };
  std::vector<Run> runs[FM_N];
  // Collects the index ranges of whatever a view can see, one list per family, neighbours joined. Detail finer than fine metres, or than small times its
  // distance from eye, is left out.
  void see(const Cull &cu, const std::vector<const GpuMesh *> &src, vec3 eye, float small, float fine = 0, float maxD = 1e9f, const Veil *veil = nullptr) {
    for (auto &r : runs) r.clear();
    auto gap = [&](vec3 c, vec3 h) {
      vec3 d{std::max(0.f, fabsf(c.x - eye.x) - h.x), std::max(0.f, fabsf(c.y - eye.y) - h.y), std::max(0.f, fabsf(c.z - eye.z) - h.z)};
      return len(d);
    };
    for (const GpuMesh *m : src) {
      if (!m->n || cu.out(m->c, m->h) || (maxD < 1e8f && gap(m->c, m->h) > maxD) || (veil && veil->hides(m->c, m->h))) continue;
      for (auto &q : m->ch) {
        if (m->ch.size() > 1 && (cu.out(q.c, q.h) || (veil && veil->hides(q.c, q.h)))) continue;
        int l = level(std::max(fine, small * gap(q.c, q.h)));
        uint32_t n = q.n[l], at = q.first[l];
        if (!n) continue;
        auto &r = runs[q.fam];
        if (!r.empty() && r.back().vao == m->vao && r.back().first + r.back().n == at)
          r.back().n += n;
        else
          r.push_back({m->vao, at, n});
      }
    }
  }
  static int level(float size) {
    int l = 0;
    while (l + 1 < LODS && LOD_SIZE[l + 1] <= size) l++;
    return l;
  }  // the coarsest level whose losses stay below this size
  static void solidSides(int f, bool mirrored) {
    if (f == FM_WALL || f == FM_GROUND) {
      glEnable(GL_CULL_FACE);
      glFrontFace(mirrored ? GL_CW : GL_CCW);
    } else
      glDisable(GL_CULL_FACE);
  }  // walls and roads are closed bodies: their far sides need no drawing
  static void still() {
    glVertexAttrib4f(5, 1, 0, 0, 0);
    glVertexAttrib4f(6, 0, 1, 0, 0);
    glVertexAttrib4f(7, 0, 0, 1, 0);
    glVertexAttrib4f(8, 1, 1, 1, 0);
    glVertexAttrib1f(9, 0);
  }  // identity placement for meshes that are not instances
  void play(int f) const {
    GLuint v = 0;
    still();
    for (auto &r : runs[f]) {
      if (r.vao != v) glBindVertexArray(v = r.vao);
      glDrawElements(GL_TRIANGLES, (GLsizei)r.n, GL_UNSIGNED_INT, (void *)(size_t)(r.first * 4));
    }
  }
  struct Batch {
    const GpuMesh *m;
    int at, n, lod;
  };
  std::vector<InstV> iv;
  std::vector<vec4> sph;
  // Sorts the queue by mesh so that every pass can draw each mesh once.
  void sortInsts() {
    std::stable_sort(insts.begin(), insts.end(), [](const Inst &a, const Inst &b) { return a.m < b.m; });
    iv.clear();
    sph.clear();
    for (auto &i : insts) {
      vec3 c = xform(i.x, i.m->c);
      float s = len(vec3{i.x.m[0], i.x.m[1], i.x.m[2]});
      sph.push_back({c.x, c.y, c.z, (len(i.m->h) + (i.def >= 0 ? .4f : 0)) * std::max(s, .01f)});
    }
  }
  Veil veil;
  std::vector<vec4> air_;                                // what FS_AIR needs: the lights in view that show in the air
  void hang(const Cull &cu, const mat4 &vp, vec3 eye) {  // draws the veil from the walls that fill most of the view
    struct Q {
      float k;
      const vec3 *p;
    };
    static std::vector<Q> w;
    w.clear();
    veil.begin(vp);
    for (const GpuMesh *m : statics) {
      if (m->wall.empty() || cu.out(m->c, m->h)) continue;
      for (size_t i = 0; i < m->wall.size(); i += 3) {
        const vec3 *p = &m->wall[i];
        vec3 n = cross(p[1] - p[0], p[2] - p[0]), e = eye - p[0];
        float f = dot(n, e);
        if (f <= 0) continue;
        vec3 c = (p[0] + p[1] + p[2]) / 3;
        float d = std::max(4.f, len(c - eye) - .5f * sqrtf(len(n))), k = len(n) / (d * d);
        if (k > .003f) w.push_back({k, p});
      }
    }
    if (w.size() > 400) {
      std::nth_element(w.begin(), w.begin() + 400, w.end(), [](const Q &a, const Q &b) { return a.k > b.k; });
      w.resize(400);
    }
    for (auto &q : w) veil.wall(q.p);
    veil.finish();
  }
  // Instances inside a view, grouped by mesh and detail. small and fine as in see(); whole things below these sizes go as well.
  std::vector<Batch> pick(const Cull &cu, vec3 eye, float small, float fine = 0, float maxD = 1e9f, const Veil *veil = nullptr, int only = -1) {
    std::vector<Batch> o;
    static std::vector<InstV> by[LODS];
    for (size_t i = 0; i < insts.size();) {
      const GpuMesh *m = insts[i].m;
      for (; i < insts.size() && insts[i].m == m; i++) {
        if (only >= 0 && insts[i].thin != only) continue;
        const vec4 &s = sph[i];
        vec3 c{s.x, s.y, s.z};
        float d = std::max(0.f, len(c - eye) - s.w), sz = std::max(fine, small * d);
        if (s.w * 2 < sz || d > maxD || cu.out(c, s.w) || (veil && veil->hides(c, {s.w, s.w, s.w}))) continue;
        const Inst &q = insts[i];
        InstV v{};
        for (int r = 0; r < 3; r++)
          for (int k = 0; k < 4; k++) v.m[r * 4 + k] = q.x.m[k * 4 + r];
        v.tint[0] = q.tint.x;
        v.tint[1] = q.tint.y;
        v.tint[2] = q.tint.z;
        v.tint[3] = q.tint.w;
        v.def = (float)(q.def + 1);
        by[level(sz)].push_back(v);
      }
      for (int l = 0; l < LODS; l++)
        if (!by[l].empty()) {
          if (m->n) o.push_back({m, (int)iv.size(), (int)by[l].size(), l});
          iv.insert(iv.end(), by[l].begin(), by[l].end());
          by[l].clear();
        }
    }
    return o;
  }
  void play(const std::vector<Batch> &b, int f) const {
    for (auto &q : b) q.m->instances(ivb, (size_t)q.at * sizeof(InstV), q.n, f, q.lod);
  }

  // ---- shadows ---------------------------------------------------------------
  // Cascade 0 hugs the player and is drawn afresh. The still parts of 1 and 2 are kept and only the moving things added; 3 covers the skyline and holds nothing
  // that moves.
  bool farTurn = false;
  struct Casc {
    mat4 M;
    vec3 at{1e9f, 0, 0}, sun;
    int ver = -1, age = 0;
  };
  Casc cs[CASC];
  static mat4 sunView(vec3 ctr, vec3 sn, float r) {  // orthographic, snapped to whole texels so that edges hold still while the camera moves
    const float D = r > 300 ? 2200.f : 420.f;
    mat4 L = mLook(ctr + sn * D, ctr, {0, 1, 0});
    float tx = 2 * r / SM;
    vec3 o = xform(L, {0, 0, 0});
    L.m[12] -= fmodf(o.x, tx);
    L.m[13] -= fmodf(o.y, tx);
    return mOrtho(-r, r, -r, r, 1, D * 2 + 60) * L;
  }
  void cast(const mat4 &vp, bool still_, const std::vector<Batch> *moving, float fine) {
    Cull cu(vp, false);
    static std::vector<const GpuMesh *> dy;
    dy = {&dyn};
    for (int k = 0; k < 2; k++) {
      if (k ? !moving : !still_) continue;
      see(cu, k ? dy : statics, {0, 0, 0}, 0, k ? 0 : fine);
      for (int cut = 0; cut < 2; cut++) {
        Prog &p = cut ? depthCut : depth;
        p.use();
        p.m("uVP", vp);
        p.f("uGust", gTime);
        for (int f : {(int)FM_BASE, (int)FM_WALL, (int)FM_RICH, (int)FM_CUT})
          if ((f == FM_CUT) == (cut == 1)) {
            solidSides(f, false);
            play(f);
            if (k) play(*moving, f);
          }
      }
    }
    glDisable(GL_CULL_FACE);
  }

