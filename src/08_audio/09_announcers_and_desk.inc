  // ---- between the tunes ----
  // The station's four notes, sung in three parts.
  void jingle(int st, float t) {
    static const float N[ST_N][5] = {{}, {0, 3, 5, 7, 12}, {0, 7, 5, 9, 12}, {0, 4, 7, 4, 12}, {0, 3, 8, 7, 12}, {0, 2, 7, 11, 14}, {0, 5, 4, 7, 5}, {}};
    static const char *V[5] = {"da", "la", "wi", "du", "ya"};
    const float *n = N[st], g = st == ST_BLUE ? .34f : .20f;
    for (int i = 0; i < 5; i++) {
      float d = i == 4 ? g * 4 : g * .95f, b = (st == ST_BLUE ? 53 : 57) + n[i];
      for (float iv : {0.f, i & 1 ? 3.f : 4.f, 7.f}) vox(t + i * g, d, b + iv, .55f, V[i], iv > 0 ? 1.12f : 1, -.4f + iv * .11f, .06f);
      bell_(t + i * g, b + 24, .16f);
    }
  }
  void bell_(float t, float m, float v) {
    Out o = out(TR_LEAD, t, 1.1f, v, .1f);
    partial(o, hzOf(m), 4, .6f, .2f, .9f);
    partial(o, hzOf(m) * 2.76f, 9, .3f, .2f, .9f);
    partial(o, hzOf(m) * 5.4f, 16, .16f, .2f, .9f);
  }
  void talk(int st, int v, int b) {
    static const char *W1[ST_N][3] = {
        {},
        {"y'ou, D'Is Iz kr'eit n'ainti TR'i", "kr'eit d'IgIN, Ol n'ait l'ON, 'ou y'e:", "n'ainti TR'i s'evUn, k'ip It sp'InIN"},
        {"m'IrUrb'Ol! n'ainti n'ain w'Un!", "DU l'aits Ar 'on, 'End yu Ar d'AnsIN", "st'ei 'on DU fl'or, wIT m'IrUrb'Ol"},
        {"g'UtUr r'eidio! t'Rn It 'Up!", "l'aud, f'Ast, 'End 'aut Ov t'un, g'UtUr r'eidio", "w'an 'ou w'Un, kOl y'or m'Um"},
        {"l'a k'ande:la! n'ob'enta i s'iete tr'es!", "k'e k'alor, k'e s'abor, l'a k'ande:la", "p'ara t'oda la s'iud'ad, l'a k'ande:la"},
        {"D'Is Iz DU bl'u 'aur", "It Iz l'eit, 'End yu Ar st'Il Uw'eik", "'eiti 'eit f'aiv, bl'u 'aur"},
        {"w'i Ar b'Ak In U m'omUnt", "DU w'eDUr, r'ein, m'eibi", "s'evUn s'evUnti, C'AtUr"},
        {}};
    static const Mouth::Voice VO[ST_N] = {{},
                                          {112, .95f, 1.05f, .05f, 1.7f},
                                          {248, 1.17f, 1.12f, .05f, 1.9f},
                                          {168, 1.02f, 1.3f, .14f, 2.0f},
                                          {128, .96f, 1.18f, .04f, 2.0f},
                                          {164, 1.12f, .76f, .16f, .8f},
                                          {112, .94f, 1.12f, .03f, 1.6f},
                                          {}};
    const int n = form(st, v).brk;
    const float bl = barLen(st, v);
    static const float LEAD[ST_N] = {0, .3f, .3f, .2f, .2f, .9f, .1f, 0};
    // a bed of drums and bass under the voice
    if (st == ST_CRATE) {
      K = 38;
      sw = .2f;
      line("x..x...x..x.....", D_KICK, .8f);
      line("....x.......x...", D_SNARE, .6f);
      line("x.x.x.x.x.x.x.x.", D_HAT, .3f);
      for (auto &q : Riff{{0, 3, 0}, {3, 2, 0}, {7, 2, -2}, {10, 3, 3}}) bass(B_FINGER, T(q.s), q.len * S * .9f, K + q.n, .6f);
    }
    if (st == ST_MIRROR) {
      K = 45;
      for (int i = 0; i < 16; i += 4) kick(T((float)i), .8f);
      line("..x...x...x...x.", D_OPEN, .3f);
      for (int i = 0; i < 16; i += 2) bass(B_DISCO, T((float)i), S * 1.4f, K - 12 + (i & 2 ? 12 : 0) + (b & 1 ? 3 : 0), .6f);
    }
    if (st == ST_GUTTER) {
      K = 45;
      line("x.....x.x.x.....", D_KICK, .7f);
      line("....x.......x...", D_SNARE, .6f);
      line("x.x.x.x.x.x.x.x.", D_HAT, .3f);
      for (int i = 0; i < 16; i += 2) power(T((float)i), S * 1.6f, K - (b & 1 ? 5 : 0), .5f, true);
    }
    if (st == ST_CANDELA) {
      K = 45;
      sw = 0;
      if (v & 1) {
        for (int i = 0; i < 16; i += 4) kick(T((float)i), .7f);
        line("...x..x....x..x.", D_SNARE, .45f);
      } else {
        line("....x.......x.x.", D_CONGA, .6f, -.3f);
        line("..x.x...x.x.x...", D_SHELL, .3f, .3f);
        bass(B_UPRIGHT, T(6), S * 5, 40, .8f);
        bass(B_UPRIGHT, T(12), S * 8, 33, .8f);
      }
    }
    if (st == ST_BLUE) {
      K = 38;
      const float beat = S * 4;
      for (int i = 0; i < 4; i++) hit(D_SWISH, i * beat, .25f, i & 1 ? .3f : -.3f, 1, beat);
      for (int i = 0; i < 4; i++)
        rhodes(i * .02f, beat * 3.6f, K + (float)(b & 1 ? (int[]){17, 20, 23, 26} : (int[]){15, 19, 22, 26})[i], .28f, -.3f + i * .2f);
      bass(B_UPRIGHT, 0, beat * 3, b & 1 ? 33 : 38, .7f);
    }
    const float d = n * bl;
    if (b == 0) {
      say(LEAD[st], W1[st][v % 3], VO[st], .95f);
      if (st != ST_BLUE) riser(0, std::min(1.4f, bl), .35f, true);
    }
    float jt = d - (st == ST_BLUE ? 3.4f : 2.3f), mid = st == ST_BLUE ? 99 : d * .42f;
    int jb = std::min(n - 1, (int)(jt / bl)), mb_ = (int)(mid / bl);
    if (b == jb) jingle(st, jt - jb * bl);
    if (b == mb_ && st != ST_CHATTER) say(mid - mb_ * bl, W1[st][(v + 1) % 3], VO[st], .8f);
  }

  // Writes bar b of version v and mixes it. Returns the number of stereo frames put into o.
  int bar(int st, int v, int b, std::vector<float> &o) {
    const Form f = form(st, v);
    const bool brk = b >= f.bars;
    const float bl = barLen(st, v);
    S = bl / 16;
    r = Rng((uint32_t)(st * 100003 + v * 1009 + b));
    nz = Hiss(r.next() | 1);
    kicks = 0;
    sweepTo = 9000;
    lift = 1;
    sw = 0;
    drums(st == ST_CRATE ? KIT_FUNK : st == ST_MIRROR ? KIT_CLUB : st == ST_GUTTER ? KIT_ROCK : st == ST_CANDELA ? (v & 1 ? KIT_DEM : KIT_LATIN) : KIT_JAZZ);
    if (brk)
      talk(st, v, b - f.bars);
    else
      switch (st) {
        case ST_CRATE:
          crate(v, b);
          break;
        case ST_MIRROR:
          mirror(v, b);
          break;
        case ST_GUTTER:
          gutter(v, b);
          break;
        case ST_CANDELA:
          if (v & 1)
            dembow(v, b);
          else
            salsa(v, b);
          break;
        case ST_BLUE:
          blue(v, b);
          break;
        default:
          chatter(v, b);
      }
    int n = (int)((b + 1) * (double)bl * SR) - (int)(b * (double)bl * SR);
    o.resize(n * 2);
    desk(st, v, brk, o.data(), n);
    shift(n);
    return n;
  }
  // The mixing desk: levels, effects and the broadcast compressor of each station.
  void desk(int st, int v, bool brk, float *o, int n) {
    struct Lv {
      float t[TRACKS], room, size, keep, damp, trim, wide;
    };  // trim: so that every station seems equally loud (measured, -15.5 LUFS). wide: how much is added to the difference between left and right
    static const Lv LV[ST_N] = {{},
                                {{.62f, .62f, .60f, .50f, .55f, .62f}, .16f, .5f, .55f, .5f, 1.0f, 1.6f},
                                {{.60f, .52f, .52f, .42f, .60f, .62f}, .24f, .8f, .72f, .4f, 1.09f, 1.3f},
                                {{.66f, .60f, .55f, .52f, .55f, .62f}, .14f, .6f, .62f, .45f, .78f, 0},
                                {{.62f, .72f, .60f, .5f, .55f, .62f}, .20f, .8f, .72f, .35f, 1.04f, 1.1f},
                                {{.60f, .66f, .62f, .5f, .74f, .55f}, .30f, 1, .80f, .45f, .96f, 1.3f},
                                {{.5f, .5f, .5f, .5f, .4f, 1.0f}, .05f, .4f, .4f, .6f, .93f, 0},
                                {}};
    const Lv &q = LV[st];
    verb.set(q.size, q.keep, q.damp);
    const float dl = 3 * S * SR;
    f3.set(11000, .7f);
    f4.set(11000, .7f);
    tilt[0].set(3400, .6f);
    tilt[1].set(3400, .6f);
    tilt[2].set(75, .7f);
    tilt[3].set(75, .7f);
    const bool swept = st == ST_MIRROR;
    float cut = swept ? sweepTo : 9000;
    int kk = 0;
    float kt = 99;
    for (int i = 0; i < n; i++) {
      float dr = L[TR_DRUM][i], dR = R[TR_DRUM][i], bs = (L[TR_BASS][i] + R[TR_BASS][i]) * .5f, kl = L[TR_KEYS][i], kr = R[TR_KEYS][i], gl = L[TR_GTR][i],
            gr = R[TR_GTR][i], ll = L[TR_LEAD][i], lr = R[TR_LEAD][i], vl = L[TR_VOX][i], vr = R[TR_VOX][i];
      float t = i / SR;
      kt += 1 / SR;
      while (kk < kicks && t >= kickT[kk]) {
        kt = 0;
        kk++;
      }
      float pump = 1 - (swept                       ? .62f
                        : st == ST_CRATE            ? .22f
                        : st == ST_CANDELA && v & 1 ? .35f
                                                    : 0) *
                           expf(-kt * (swept ? 7.5f : 12)) * std::min(1.f, kt * 300);
      lfo += 1 / SR;
      if (lfo > 1000) lfo -= 1000;
      if (st == ST_CRATE) {
        if (i % 32 == 0) {
          float w = .5f + .5f * osc(t / (S * 8));
          f1.set(520 + 1700 * w, 2.6f);
          f2.set(520 + 1700 * w, 2.6f);
        }
        gl = f1.bp(gl) * 2.2f + gl * .25f;
        gr = f2.bp(gr) * 2.2f + gr * .25f;
        dr = tanhf(dr * 1.7f) * .8f;
        dR = tanhf(dR * 1.7f) * .8f;
      }
      if (st == ST_GUTTER) {
        gl = ampL.run(gl, 15) * .52f;
        gr = ampR.run(gr, 15) * .52f;
      }
      if (swept || st == ST_BLUE) {
        float g = .35f + .45f * (.5f + .5f * osc(lfo * (st == ST_BLUE ? .11f : .31f)));
        for (int c = 0; c < 2; c++) {
          float &x = c ? kr : kl, y = x;
          for (float &a : ap[c]) {
            float z = y - g * a;
            float w = a + g * z;
            a = z;
            y = w;
          }
          x = x * .7f + y * .6f;
        }
      }  // a slow phaser on the electric piano
      dr *= q.t[TR_DRUM];
      dR *= q.t[TR_DRUM];
      bs *= q.t[TR_BASS];
      kl *= q.t[TR_KEYS];
      kr *= q.t[TR_KEYS];
      gl *= q.t[TR_GTR];
      gr *= q.t[TR_GTR];
      ll *= q.t[TR_LEAD];
      lr *= q.t[TR_LEAD];
      vl *= q.t[TR_VOX];
      vr *= q.t[TR_VOX];
      if (st == ST_CHATTER) {
        float x = tanhf((vl + vr) * .8f);
        if (i == 0) {
          f1.set(320, .8f);
          f2.set(3100, .8f);
        }
        x = f2.lp(f1.hp(x)) + .004f * nz() + .0012f * osc(lfo * 120);
        vl = vr = x;
      }
      float under = brk && st != ST_CHATTER ? .42f : 1, mu = pump * under, bl_ = bs * mu + kl * mu + gl * mu + ll * mu,
            br_ = bs * mu + kr * mu + gr * mu + lr * mu;
      if (swept) {
        if (i % 32 == 0) {
          f5.set(cut, 1.3f);
          f6.set(cut, 1.3f);
        }
        if (cut < 8800) {
          bl_ = f5.lp(bl_);
          br_ = f6.lp(br_);
        }
      }
      float send = (kl + kr + ll + lr) * .5f * mu + (vl + vr) * .6f + (dr + dR) * .16f + (gl + gr) * .12f * (st != ST_GUTTER), eL = echoL.get(dl),
            eR = echoR.get(dl);
      echoL.put((ll + vl) * .30f + eR * .34f);
      echoR.put((lr + vr) * .30f + eL * .34f);
      float ek = st == ST_GUTTER || st == ST_CHATTER ? .12f : .38f, wl = 0, wr = 0;
      verb.run(send * q.room, wl, wr);
      float x = dr + bl_ + vl + eL * ek + wl, y = dR + br_ + vr + eR * ek + wr;
      const float side = (x - y) * .5f * q.wide;
      x += side;
      y -= side;
      // broadcast sound: everything ridden to the same loudness, then a soft ceiling
      float e2 = (x * x + y * y) * .5f;
      rms += (e2 - rms) * (e2 > rms ? .00012f : .00003f);
      if (i % 32 == 0) {
        float want = clampf(.20f * lift / sqrtf(rms + 1e-5f), .30f, 3.2f);
        agc += (want - agc) * .004f;
      }
      x *= agc;
      y *= agc;
      x += .55f * tilt[0].hp(x) - .28f * tilt[2].lp(x);
      y += .55f * tilt[1].hp(y) - .28f * tilt[3].lp(y);
      float pk = std::max(fabsf(x), fabsf(y)) * lim;
      if (pk > .82f)
        lim *= 1 - .05f * std::min(1.f, pk - .82f);
      else
        lim += (1 - lim) * .0001f;
      o[i * 2] = tanhf(f3.lp(x * lim) * 1.05f) * .90f * q.trim;
      o[i * 2 + 1] = tanhf(f4.lp(y * lim) * 1.05f) * .90f * q.trim;
    }
  }
  // Where station st is at time t (seconds since the world began): which version of the tune, which bar and how far into it.
  static void tune(int st, double t, int &v, int &b, double &into) {
    double all = 0;
    for (int i = 0; i < 4; i++) {
      Form f = form(st, i);
      all += (f.bars + f.brk) * (double)barLen(st, i);
    }
    t = fmod(t, all * 3);
    if (t < 0) t += all * 3;
    v = 0;
    for (;;) {
      Form f = form(st, v);
      double d = (f.bars + f.brk) * (double)barLen(st, v);
      if (t < d) {
        b = (int)(t / barLen(st, v));
        into = t - b * (double)barLen(st, v);
        return;
      }
      t -= d;
      v++;
    }
  }
};
