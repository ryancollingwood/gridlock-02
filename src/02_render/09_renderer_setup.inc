struct Light {
  vec3 p, c;
  float r;
  vec3 d;
  float cone;
};  // point light when cone is 0, else a spot along d with cos half-angle cone
struct FrameU {
  mat4 sh[4];
  vec4 pal[18], pud[16], rip[8];
  vec4 sunT, sunC, sky, moon, envA, envB, grid, fog, rainP;
  mat4 rainM;
  vec4 lying;
};  // the shaders' Frame block, std140

struct Renderer {
  static const int SM = SHADOW_MAP, CASC = 4, GRID = 96, LMAX = 480, DMAX = 80;
  static constexpr float CELL = 7;  // shadow map size and cascades, light grid cells and their size in metres, lights and bent vehicles per frame
  Prog scene[FM_N], low[FM_N], depth, depthCut, sky, part, rainP, linz, ssr, ssrMix, air, copy, meter, ao, blur, down, up, post, ui;
  GpuMesh dyn;
  std::vector<const GpuMesh *> statics, glassy, stuck;  // stuck: decals, which are blended over what is solid
  vec4 gone;                                          // a decal that is not drawn, because somebody is changing it: its middle and how far it reaches
  int goneId = 0;                                     // and the last eight bits of its number, which its corners carry
  struct Fade {
    const GpuMesh *m;
    float k;
    bool rest;
  };
  std::vector<Fade> fades;  // fades: pairs of meshes changing places in the main view. The first covers k of each pixel's samples, the other the rest
  std::vector<Light> lights;
  int statVer = 0;
  GLuint noise = 0, wear = 0, wave = 0, atlas = 0, font = 0, words = 0, emptyVao = 0, ubo = 0, ivb = 0, defTex = 0, leaf = 0, lDat = 0, lIdx = 0, smTex = 0,
         smFb[CASC] = {}, keepTex = 0, keepFb[2] = {}, roofTex = 0, roofFb = 0;
  int W = 0, H = 0;
  GLuint msFb = 0, msCol = 0, msDep = 0, msTex = 0;  // msTex: the colours on OpenGL ES, instead of msCol
  static const int BL = 5;
  Target hdr, refl, zT, ssrT, aoT, aoB, airT, eyeT, bloom[BL];
  vec3 lastEye{1e9f, 0, 0};
  float lastHour = -9, lastT = 0;
  GLuint partVao = 0, partVb = 0, uiVao = 0, uiVb = 0;
  vec3 sun{0, 1, 0}, sunCol, shSun{0, 0, 0};
  float exposure = .94f, scale = 1;
  vec4 rip[8];
  const float nearZ = .16f, farZ = 6000;
  FrameU fr;
  std::vector<PartV> parts;
  struct Inst {
    const GpuMesh *m;
    mat4 x;
    vec4 tint;
    int def, thin;
  };
  std::vector<Inst> insts;
  int thin = 0;  // thin: how many of a pixel's four samples to leave out, for things that stand in the way of the camera
  // Queue a mesh for this frame. tint.rgb multiplies car paint (tint.w > 0 turns it on); def is a row of the deformation texture, or -1.
  void inst(const GpuMesh *m, const mat4 &x, vec4 tint = {1, 1, 1, 0}, int def = -1) { insts.push_back({m, x, tint, def, thin}); }
  // Uploads one vehicle's lattice for this frame (displacement of each node in the body frame, metres; node (i, j, k) is at index (i * LY + j) * LZ + k) and
  // returns the row to pass to inst(), or -1 when the frame is full.
  std::vector<vec4> defs;
  int defN = 0;
  int defRow(vec3 half, float cy, const vec3 *d) {
    if (defN >= DMAX) return -1;
    vec4 *o = &defs[defN * (LN + 1)];
    for (int i = 0; i < LN; i++) o[i] = {d[i].x, d[i].y, d[i].z, 0};
    o[LN] = {half.x, half.y, half.z, cy};
    return defN++;
  }
  // Queue a light for this frame. col: linear light on a surface close to it (1 is a pool under a street lamp, daylight is about 3; it falls to a third a
  // quarter of the way out). r: reach in metres. d, cone: spot direction and cosine of its half angle; leave out for a point light.
  void light(vec3 p, vec3 col, float r, vec3 d = {0, 0, 0}, float cone = 0) { lights.push_back({p, col, r, d, cone}); }

  std::vector<vec3> bulbs;
  void lamp(vec3 p) { bulbs.push_back(p); }  // the standard sodium street lamp; p: its bulb
  void lampLights(vec3 eye) {
    for (vec3 p : bulbs)
      if (float k = smooth(185, 125, len(flat(p - eye))) * smooth(.22f, .60f, gEnv.night()); k > 0) light(p, vec3{2.5f, 1.43f, .60f} * k, 22, {0, -1, 0}, .26f);
    bulbs.clear();
  }  // farther away lampGlow in the shaders takes over

  void init(const std::function<void(float)> &show) {  // show: told now and then how far it has come, 0 .. 1 of the whole start
    static const char *fam[FM_N] = {"P_BASE", "P_GROUND", "P_WALL", "P_RICH", "P_CUT", "P_PANE", "P_DECAL", "P_BLEND"};
    for (int f = 0; f < FM_N; f++) {
      if (f == FM_BLEND) {  // all that can lie on the ground, in one; only a map made of cells has such edges, and mirrors do without
        if (cellLand()) scene[f] = makeProg(fam[f], VS_SCENE, FS_SCENE,
                                             "#define COLOUR\n#define P_BLEND\n#define P_BASE\n#define P_GROUND\n#define P_WALL\n#define P_RICH\n");
        continue;
      }
      std::string d = std::string("#define COLOUR\n#define ") + fam[f] + "\n" + (f == FM_CUT ? LEAF_GLSL : "");
      scene[f] = makeProg(fam[f], VS_SCENE, FS_SCENE, d);
      if (f != FM_PANE) low[f] = makeProg(fam[f], VS_SCENE, FS_SCENE, d + "#define LOW\n#define MIRROR\n");
      show(.1f + .05f * (f + 1));
    }
    depth = makeProg("depth", VS_SCENE, "void main(){}", "", false, false);
    depthCut = makeProg("depth cut-out", VS_SCENE, FS_DEPTH, std::string("#define CUTDEPTH\n") + LEAF_GLSL, false, false);
    sky = makeProg("sky", VS_FULL, FS_SKY);
    part = makeProg("particles", VS_PART, FS_PART, "", true);
    rainP = makeProg("rain", VS_RAIN, FS_RAIN, "", true);
    linz = makeProg("depth resolve", VS_FULL, FS_LINZ);
    ssr = makeProg("reflections", VS_FULL, FS_SSR);
    ssrMix = makeProg("reflection mix", VS_FULL, FS_SSRMIX);
    air = makeProg("air light", VS_FULL, FS_AIR);
    copy = makeProg("copy", VS_FULL, FS_COPY);
    meter = makeProg("exposure meter", VS_FULL, FS_METER);
    ao = makeProg("ao", VS_FULL, FS_AO);
    blur = makeProg("blur", VS_FULL, FS_BLUR);
    down = makeProg("down", VS_FULL, FS_DOWN);
    up = makeProg("up", VS_FULL, FS_UP);
    post = makeProg("post", VS_FULL, FS_POST);
    ui = makeProg("ui", VS_UI, FS_UI, "", false, false);
    glGenVertexArrays(1, &emptyVao);
    makeWear();
    makeWaves();
    makeLeaves();
    glGenBuffers(1, &ubo);
    glGenBuffers(1, &ivb);
    auto depthArray = [&](GLuint &t, GLuint *fb, int n, bool cmp) {
      glGenTextures(1, &t);
      glBindTexture(GL_TEXTURE_2D_ARRAY, t);
      glTexImage3D(GL_TEXTURE_2D_ARRAY, 0, GL_DEPTH_COMPONENT32F, SM, SM, n, 0, GL_DEPTH_COMPONENT, GL_FLOAT, nullptr);
      GLenum f = cmp ? GL_LINEAR : GL_NEAREST;
      glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MIN_FILTER, f);
      glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAG_FILTER, f);
      glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
      glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
      if (cmp) {
        glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_COMPARE_MODE, GL_COMPARE_REF_TO_TEXTURE);
        glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_COMPARE_FUNC, GL_LEQUAL);
      }
      glGenFramebuffers(n, fb);
      for (int i = 0; i < n; i++) {
        glBindFramebuffer(GL_FRAMEBUFFER, fb[i]);
        glFramebufferTextureLayer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, t, 0, i);
        glDrawBuffer(GL_NONE);
        glReadBuffer(GL_NONE);
        glClear(GL_DEPTH_BUFFER_BIT);
      }
    };
    depthArray(smTex, smFb, CASC, true);
    depthArray(keepTex, keepFb, 2, false);
    roofTex = makeTex(512, 512, GL_DEPTH_COMPONENT24, GL_DEPTH_COMPONENT, GL_FLOAT, nullptr, false);
    glGenFramebuffers(1, &roofFb);
    glBindFramebuffer(GL_FRAMEBUFFER, roofFb);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, roofTex, 0);
    glDrawBuffer(GL_NONE);
    glReadBuffer(GL_NONE);
    defs.resize(DMAX * (LN + 1));
    defTex = makeTex(LN + 1, DMAX, GL_RGBA32F, GL_RGBA, GL_FLOAT, defs.data(), false);
    lDat = makeTex(3, LMAX, GL_RGBA32F, GL_RGBA, GL_FLOAT, nullptr, false);
    lIdx = makeTex(GRID * 4, GRID, GL_RGBA16UI, GL_RGBA_INTEGER, GL_UNSIGNED_SHORT, nullptr, false);
    glGenVertexArrays(1, &partVao);
    glGenBuffers(1, &partVb);
    glBindVertexArray(partVao);
    glBindBuffer(GL_ARRAY_BUFFER, partVb);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 4, GL_FLOAT, 0, sizeof(PartV), (void *)0);
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 4, GL_UNSIGNED_BYTE, 1, sizeof(PartV), (void *)16);
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 2, GL_FLOAT, 0, sizeof(PartV), (void *)20);
    glEnableVertexAttribArray(3);
    glVertexAttribPointer(3, 2, GL_FLOAT, 0, sizeof(PartV), (void *)28);
    glGenVertexArrays(1, &uiVao);
    glGenBuffers(1, &uiVb);
    glBindVertexArray(uiVao);
    glBindBuffer(GL_ARRAY_BUFFER, uiVb);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, GL_FLOAT, 0, 32, (void *)0);
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 2, GL_FLOAT, 0, 32, (void *)8);
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 4, GL_FLOAT, 0, 32, (void *)16);
  }
