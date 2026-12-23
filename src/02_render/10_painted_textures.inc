  void makeNoise() {  // R,G: tiling fbm   B: fine grain   A: fbm for cracks
    const int N = 512;
    std::vector<uint16_t> px(N * N * 4);
    Rng r(5);
    std::vector<float> g(N * N * 4);
    auto b16 = [](float v) { return (uint16_t)(sat(v) * 65535 + .5f); };  // 16 bits, or the broad layers would show steps
    auto layer = [&](int ch, int f, float amp) {
      std::vector<float> l(f * f);
      for (auto &v : l) v = r.f();
      for (int y = 0; y < N; y++)
        for (int x = 0; x < N; x++) {
          float u = (float)x * f / N, v = (float)y * f / N;
          int a = (int)u, b = (int)v;
          u -= a;
          v -= b;
          u = u * u * (3 - 2 * u);
          v = v * v * (3 - 2 * v);
          float t = lerp(lerp(l[b * f + a], l[b * f + (a + 1) % f], u), lerp(l[(b + 1) % f * f + a], l[(b + 1) % f * f + (a + 1) % f], u), v);
          g[(y * N + x) * 4 + ch] += t * amp;
        }
    };
    for (int c : {0, 1, 3}) {
      float a = .5f;
      for (int f = 8; f <= 256; f *= 2) {
        layer(c, f, a);
        a *= .5f;
      }
    }
    for (int i = 0; i < N * N; i++) {
      for (int c : {0, 1, 3}) px[i * 4 + c] = b16((g[i * 4 + c] / .984f - .5f) * 1.5f + .5f);
    }
    std::vector<float> w(N * N), b(N * N);
    for (auto &v : w) v = r.f() - .5f;  // grain with its low frequencies removed, so tiling never shows as bands
    for (int pass = 0; pass < 2; pass++) {
      const auto &src = pass ? b : w;
      std::vector<float> t(N * N);
      for (int y = 0; y < N; y++)
        for (int x = 0; x < N; x++) {
          float sum = 0;
          for (int k = -3; k <= 3; k++) sum += pass ? src[((y + k) & (N - 1)) * N + x] : src[y * N + ((x + k) & (N - 1))];
          t[y * N + x] = sum / 7;
        }
      b.swap(t);
    }
    for (int i = 0; i < N * N; i++) px[i * 4 + 2] = b16(w[i] - b[i] + .5f);
    noise = makeTex(N, N, GL_RGBA16, GL_RGBA, GL_UNSIGNED_SHORT, px.data(), true, GL_REPEAT);
    mips();
  }
  void makeWear() {  // tiling road wear, 12 m across.  R: cracks  G: tar sealant  B: alligator cracking  A: drips
    const int N = 2048;
    const float S = N / 12.f;
    std::vector<uint8_t> px((size_t)N * N * 4, 0);
    Rng r(41);
    auto dab = [&](float x, float y, float rad, int ch, float v) {
      int q = (int)ceilf(rad + .5f), ix = (int)floorf(x), iy = (int)floorf(y);
      for (int j = -q; j <= q; j++)
        for (int i = -q; i <= q; i++) {
          float dx = ix + i + .5f - x, dy = iy + j + .5f - y, a = sat(rad + .5f - sqrtf(dx * dx + dy * dy)) * v;
          uint8_t &o = px[((size_t)((iy + j) & (N - 1)) * N + ((ix + i) & (N - 1))) * 4 + ch];
          o = std::max(o, MB::b8(a));
        }
    };
    std::function<void(float, float, float, float, float, int)> crack = [&](float x, float y, float dir, float L, float w,
                                                                            int depth) {  // jagged walk with side branches, tapering out
      float a = dir, k = 1;
      for (float s = 0; s < L; s += 1) {
        if (r.chance(.22f)) a += r.r(-.75f, .75f);
        a += (dir - a) * .07f;
        dir += r.r(-.012f, .012f);
        if (r.chance(.03f)) k = r.r(.35f, 1.25f);
        x += cosf(a);
        y += sinf(a);
        dab(x, y, w * k * (1 - .7f * s / L), 0, .95f);
        if (depth < 2 && r.chance(.0035f)) crack(x, y, dir + (r.chance(.5f) ? 1 : -1) * r.r(.5f, 1.3f), L * r.r(.10f, .32f), w * .75f, depth + 1);
      }
    };
    for (int i = 0; i < 17; i++) crack(r.r(0, N), r.r(0, N), (r.chance(.6f) ? 0 : PI / 2) + r.r(-.35f, .35f), S * r.r(2.5f, 9), r.r(.7f, 1.35f), 0);
    for (int i = 0; i < 7; i++) {
      float x = r.r(0, N), y = r.r(0, N), d = r.r(0, TAU), a = d, w = r.r(3.2f, 4.6f), k = 1, L = S * r.r(2, 6);
      for (float s = 0; s < L; s += 1.5f) {
        a += r.r(-.09f, .09f) + (d - a) * .012f;
        k = clampf(k + r.r(-.05f, .05f), .7f, 1.25f);
        x += cosf(a) * 1.5f;
        y += sinf(a) * 1.5f;
        dab(x, y, w * k * smooth(0, 30, std::min(s, L - s)), 1, 1);
      }
    }
    const int C = 80;
    std::vector<vec2> P(C * C);
    for (int i = 0; i < C * C; i++) P[i] = {(i % C + r.r(.12f, .88f)) * N / C, (i / C + r.r(.12f, .88f)) * N / C};
    for (int j = 0; j < C; j++)
      for (int i = 0; i < C; i++)
        for (int e = 0; e < 2; e++) {
          if (r.chance(.13f)) continue;
          int i2 = i + (e == 0), j2 = j + (e == 1);
          vec2 a = P[j * C + i], b = P[(j2 % C) * C + i2 % C];
          if (i2 == C) b.x += N;
          if (j2 == C) b.y += N;
          vec2 m = (a + b) * .5f + vec2{r.r(-4, 4), r.r(-4, 4)};
          float w = r.r(.45f, 1.0f);
          for (int h = 0; h < 2; h++) {
            vec2 u = h ? m : a, v = h ? b : m;
            float L = len(v - u);
            for (float s = 0; s < L; s += 1) {
              vec2 q = u + (v - u) * (s / L);
              dab(q.x, q.y, w, 2, .9f);
            }
          }
        }
    for (int i = 0; i < 34; i++) {
      float x = r.r(0, N), y = r.r(0, N), sp = r.r(8, 60);
      for (int k = r.i(26) + 4; k > 0; k--) {
        float a = r.r(0, TAU), d = sp * r.f();
        dab(x + cosf(a) * d, y + sinf(a) * d, r.r(.8f, 5.5f) * (1 - .6f * d / sp), 3, r.r(.25f, .8f));
      }
    }
    wear = makeTex(N, N, GL_RGBA8, GL_RGBA, GL_UNSIGNED_BYTE, px.data(), true, GL_REPEAT);
    mips();
  }
  void makeWaves() {  // tiling wind waves. RG: slope  B: slope squared, so that mip levels know how rough the water inside a pixel is  A: height
    const int N = 256;
    std::vector<float> g((size_t)N * N * 4, 0);
    Rng r(99);
    struct Wv {
      int a, b;
      float ph, amp;
    };
    std::vector<Wv> w;
    for (int i = 0; i < 46; i++) {
      float k = 1.5f * powf(1.075f, (float)i), t = r.r(-1.15f, 1.15f);
      Wv q{(int)lrintf(k * cosf(t)), (int)lrintf(k * sinf(t)), r.r(0, TAU), 0};
      float kk = sqrtf((float)(q.a * q.a + q.b * q.b));
      if (kk < 1) continue;
      q.amp = .085f / (kk * powf(kk, .12f));
      w.push_back(q);
    }
    std::vector<float> sn(N), cs(N);
    for (int i = 0; i < N; i++) {
      sn[i] = sinf(TAU * i / N);
      cs[i] = cosf(TAU * i / N);
    }
    for (auto &q : w) {
      float sp = sinf(q.ph), cp = cosf(q.ph);
      for (int y = 0; y < N; y++)
        for (int x = 0; x < N; x++) {
          int k = ((q.a * x + q.b * y) % N + N) % N;
          float s = sn[k] * cp + cs[k] * sp, c = cs[k] * cp - sn[k] * sp;
          float *o = &g[((size_t)y * N + x) * 4];
          o[0] += q.amp * q.a * c;
          o[1] += q.amp * q.b * c;
          o[3] += q.amp * s;
        }
    }
    for (size_t i = 0; i < g.size(); i += 4) {
      g[i + 2] = g[i] * g[i] + g[i + 1] * g[i + 1];
      g[i + 3] = sat(g[i + 3] * 1.4f + .5f);
    }
    wave = makeTex(N, N, GL_RGBA16F, GL_RGBA, GL_FLOAT, g.data(), true, GL_REPEAT);
    mips();
  }
  void makeLeaves() {  // R: light and shade on each leaf  G: its hue  B: how near the front it lies  A: cover. See LEAF_GLSL for the layers
    const int N = 512, K = 5;
    std::vector<vec4> px((size_t)N * N);
    std::vector<uint8_t> out;
    glGenTextures(1, &leaf);
    glBindTexture(GL_TEXTURE_2D_ARRAY, leaf);
    for (int l = 0, n = N; n; l++, n /= 2) glTexImage3D(GL_TEXTURE_2D_ARRAY, l, GL_RGBA8, n, n, K, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
    glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameterf(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAX_ANISOTROPY_EXT, 4);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    for (int k = 0; k < K; k++) {
      Rng r(77 + k);
      std::fill(px.begin(), px.end(), vec4{0, 0, 0, 0});
      auto one = [&](float cx, float cy, float a, float L, float w, float tone, float hue,
                     float front) {  // a pointed oval from its stalk at (cx, cy), one half in shade, with a pale midrib
        cx *= N;
        cy *= N;
        L *= N;
        w *= N;
        float c = cosf(a), s = sinf(a);
        int x0 = (int)floorf(cx + std::min(0.f, c * L) - w), x1 = (int)ceilf(cx + std::max(0.f, c * L) + w), y0 = (int)floorf(cy + std::min(0.f, s * L) - w),
            y1 = (int)ceilf(cy + std::max(0.f, s * L) + w);
        for (int y = y0; y <= y1; y++)
          for (int x = x0; x <= x1; x++) {
            float dx = x + .5f - cx, dy = y + .5f - cy, u = (dx * c + dy * s) / L, v = dy * c - dx * s;
            if (u <= 0 || u >= 1) continue;
            float cov = sat(w * powf(sinf(PI * powf(u, .72f)), .85f) - fabsf(v) + .5f);
            if (cov <= 0) continue;
            vec4 &o = px[(size_t)(y & (N - 1)) * N + (x & (N - 1))];
            float t = tone * (v > 0 ? 1.f : .74f) * (1 + .22f * sat(1 - fabsf(v) / (w * .16f + .4f)) - .12f * u);
            o = {lerp(o.x, t, cov), lerp(o.y, hue, cov), lerp(o.z, front, cov), std::max(o.w, cov)};
          }
      };
      auto twig = [&](int n, float size, float R0) {
        float ph = r.r(0, 9);
        for (int i = 0; i < n; i++) {
          float t = r.r(0, TAU), q = R0 * powf(r.f(), .56f) * (.74f + .20f * sinf(t * 3 + ph) + .20f * sinf(t * 7 + ph * 2)), k_ = size * r.r(.8f, 1.2f);
          one(.5f + cosf(t) * q, .5f + sinf(t) * q, t + r.r(-1.1f, 1.1f), k_, k_ * r.r(.25f, .33f), r.r(.42f, .92f), r.f(), (float)i / n);
        }
      };
      if (k == 0)
        twig(300, .078f, .43f);
      else if (k == 1)
        twig(84, .150f, .35f);
      else if (k == 2)
        for (int i = 0; i < 760; i++) {
          float q = .115f * r.r(.8f, 1.2f);
          one(r.f(), r.f(), r.r(0, TAU), q, q * r.r(.25f, .33f), r.r(.40f, .92f), r.f(), i / 760.f);
        }
      else if (k == 3)
        for (int c = 0; c < 46; c++) {
          float t = r.r(0, TAU), q = .37f * powf(r.f(), .55f), x = .5f + cosf(t) * q, y = .5f + sinf(t) * q, R0 = r.r(.055f, .095f),
                up = .62f + .30f * (y - .3f), h = r.f();
          for (int i = 0; i < 70; i++) {
            float a = r.r(0, TAU), d = R0 * sqrtf(r.f()), k_ = r.r(.026f, .038f);
            one(x + cosf(a) * d, y + sinf(a) * d, r.r(0, TAU), k_, k_ * .36f, sat(up + .34f * sinf(a) * d / R0 + r.r(-.12f, .12f)), lerp(h, r.f(), .4f),
                c / 46.f);
          }
        }  // y runs up a crown, so its top is lit and its underside dark
      else
        for (int i = 0; i < 17; i++) {
          float q = r.r(.13f, .20f);
          one(r.r(.14f, .86f), r.r(.14f, .86f), r.r(0, TAU), q, q * r.r(.27f, .36f), r.r(.45f, .92f), r.f(), 1);
        }
      vec4 mean{0, 0, 0, 0};
      float cov = 0;
      for (vec4 &q : px) {
        mean.x += q.x * q.w;
        mean.y += q.y * q.w;
        mean.z += q.z * q.w;
        mean.w += q.w;
        cov += q.w > .5f;
      }
      mean = {mean.x / mean.w, mean.y / mean.w, mean.z / mean.w, 0};
      cov /= N * N;
      std::vector<vec4> a = px, b;
      for (vec4 &q : a) q = {q.x * q.w, q.y * q.w, q.z * q.w, q.w};
      for (int l = 0, n = N; n; l++, n /= 2) {  // smaller copies keep the same share of cover, so that trees do not thin out with distance
        if (l) {
          b.assign((size_t)n * n, vec4{0, 0, 0, 0});
          for (int y = 0; y < n; y++)
            for (int x = 0; x < n; x++)
              for (int e = 0; e < 4; e++) {
                const vec4 &q = a[(size_t)(y * 2 + (e >> 1)) * n * 2 + x * 2 + (e & 1)];
                vec4 &o = b[(size_t)y * n + x];
                o = {o.x + q.x * .25f, o.y + q.y * .25f, o.z + q.z * .25f, o.w + q.w * .25f};
              }
          a.swap(b);
        }
        float lo = .5f, hi = 6;
        for (int i = 0; i < 12 && l; i++) {
          float m = (lo + hi) * .5f, c = 0;
          for (auto &q : a) c += q.w * m > .5f;
          (c / (n * n) < cov ? lo : hi) = m;
        }
        float sc = l ? lo : 1;
        out.resize((size_t)n * n * 4);
        for (int i = 0; i < n * n; i++) {
          const vec4 &q = a[i];
          float w = q.w > 1e-3f ? 1 / q.w : 0;
          vec4 o = w > 0 ? vec4{q.x * w, q.y * w, q.z * w, q.w * sc} : mean;
          out[i * 4] = MB::b8(o.x);
          out[i * 4 + 1] = MB::b8(o.y);
          out[i * 4 + 2] = MB::b8(o.z);
          out[i * 4 + 3] = MB::b8(o.w);
        }
        glTexSubImage3D(GL_TEXTURE_2D_ARRAY, l, 0, 0, k, n, n, 1, GL_RGBA, GL_UNSIGNED_BYTE, out.data());
      }
    }
  }
