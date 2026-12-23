// ---- everything the ear needs to know ----------------------------------------
// Filled once a picture from the Snap on screen (14_ears.inc) and handed to the audio thread whole.
struct Scene {
  // on the board: speed over the ground, which ground, grinding, flying
  float roll = 0, grind = 0, grindMetal = 1, air = 0;
  int under = 0;
  // things that stand somewhere: loudness and side
  float hydrant = 0, hydrantPan = 0, fountain = 0, fountainPan = 0, steam = 0, steamPan = 0, boom = 0, boomPan = 0, works = 0, worksPan = 0, subway = 0,
        crowdPan = 0;
  struct Chat {
    uint32_t key = 0;
    bool high = false;
    float gain = 0, pan = 0;
  } chat[2];
  // the air: traffic hum, murmur, park, river, weather
  float hum = 1, crowd = 0, birds = 0, pigeons = 0, gulls = 0, leaves = 0, water = 0, crickets = 0, wind = 0, fall = 0, rain = 0, roof = 0, wet = 0, day = 1,
        core = 1;
  RideIn ride[7];
  SirenIn siren[3];
  float rotor = 0, rotorPan = 0, rotorDop = 1, rotorNear = 0, fire = 0,
        firePan = 0;  // the police helicopter: loudness, side, doppler, 1 when it hangs right overhead; the nearest burning car
  float wall[6] = {60, 60, 60, 60, 60, 60}, street = .8f;  // metres to the facades around the listener; how much of the sky line is closed
  float inside = 0, radio = 0, radioPan = 0, radioDull = 0,
        theme = 0;  // inside: 1 in a shut car. radio: how loud the car's set is from here. theme: the tape as music of the title, from no place at all
  float slow = 1, tape = 1, master = .85f;  // pitch of the world in slow motion, speed of the music
};
struct Post {
  Scene s[3];
  std::atomic<int> mid{1};
  int back = 0, front = 2;
  Scene &put() { return s[back]; }
  void send() { back = mid.exchange(back | 4, std::memory_order_acq_rel) & 3; }
  const Scene &get() {
    if (mid.load(std::memory_order_relaxed) & 4) front = mid.exchange(front, std::memory_order_acq_rel) & 3;
    return s[front];
  }
};  // three copies: the writer and the reader each own one, the freshest waits in the middle

struct Mixer {
  static constexpr float SR = 44100;
  enum { CH = 32, VN = 56, QN = 256, RIDES = 7, ECHO = 65536, LINES = 8, HALL = 8192 };
  struct Ev {
    int sfx, var;
    float vol, pan, pitch, dull;
    int wait;
    bool near;
  };
  struct Voice {
    const float *d = nullptr;
    int n = 0, wait = 0;
    float pos = 0, step = 1, gl = 0, gr = 0, last = 0, a = 1, lp = 0, echo = 0;
    bool near = false;
  };  // near: at the listener's own place, never muffled by the car around him
  Ev ring[QN];
  std::atomic<uint32_t> head{0}, tail{0};
  Post post;
  Radio radio;
  std::atomic<bool> music{true};
  std::atomic<int> station{0};
  AudioUnit unit = nullptr;
  std::vector<Wave> bank[SX_N];
  std::atomic<bool> up[SX_N] = {}, songUp{false}, talkUp{false};
  Wave song, babble[4];
  // state owned by the audio thread
  Scene in;
  Voice vs[VN];
  Hiss nz{12345};
  int turn[SX_N] = {};
  float g[12] = {}, surf[6] = {1}, sSpeed = 0, sPan = 0, sTape = 1, sCut = .3f, dist[2] = {}, next[2] = {.4f, .4f}, wheel = 0, grit[2] = {}, slip = 0, popL = 0,
        popR = 0, punch = 0, duck = 1, duck0 = 1, lfo[6] = {}, hornT = 6, lim = 1, brown = 0, pink = 0;
  double pos = 0;
  Svf fr[6], fg[9], fw[6], fc[6], fm[3], fair;
  float drift[6] = {}, chat[6] = {}, hall[LINES][HALL] = {}, hallLp[LINES] = {}, hallAt[LINES] = {}, hallT = 0;
  int hallW = 0;
  Svf rumble[2];
  Ride ride[RIDES];
  Siren siren[3];
  struct Amb {
    float hum = 0, crowd = 0, crowdPan = 0, leaves = 0, water = 0, crickets = 0, wind = 0, fall = 0, rain = 0, roof = 0, steam = 0, steamPan = 0, inside = 0,
          street = .5f, sub = 0, heli = 0, hydPan = 0, founPan = 0, radio = 0, radioPan = 0, radioDull = 0;
  } am;
  float talk[2] = {}, talkPan[2] = {};
  uint32_t talkKey[2] = {};
  double talkPos[2] = {}, babPos = 0;
  Svf fa[16], fb[8], fh[3], ff[3];
  float gust = 0, gustT = 0, bug[3] = {}, bugT[3] = {}, bugG[3] = {}, roll2 = 0, subT = 20, subE = 0, rail = 0, heliT = 70, heliE = 0, heliP = 0, blade = 0,
        tailR = 0, turb = 0, rotG = 0, rotP = 0, rotD = 1, rotN = 0, fireG = 0, fireP = 0, spark = 0, themeG = 0, birdT[3] = {2, 3, 4}, workT = 3, barkT = 25,
        ferryT = 30, thunT = 20, farT = 12, farE = 0, farP = 0, inL[2] = {}, inR[2] = {}, tuneE = 0, tuneP = 0, rl1[2] = {}, rr1[2] = {}, mGain = 0,
        was[2] = {}, gone[2] = {};
  int heard = 0, workKind = 0;
  std::vector<float> echo = std::vector<float>(ECHO, 0.f);
  uint32_t ew = 0;
  float eTap[6] = {9000, 9000, 9000, 9000, 9000, 9000}, eGain[6] = {}, eLp = 0;

  float uni() { return .5f + .5f * nz(); }
  // Start a one-shot. If every voice is busy the one nearest its end is replaced and its last sample fades out instead of clicking.
  void spawn(int t, float vol, float pan, float pitch, int wait = 0, int var = -1, float dull = 0, bool near = false) {
    if (t < 0 || t >= SX_N || vol < .004f || !up[t].load(std::memory_order_acquire) || bank[t].empty()) return;
    const Wave &w = bank[t][var >= 0 ? var % bank[t].size() : (turn[t] = (turn[t] + 1 + (nz() > .3f)) % (int)bank[t].size())];
    Voice *b = &vs[0];
    float best = 1e9f;
    for (auto &v : vs) {
      float left = v.d ? (v.n - v.pos) / v.step : -1;
      if (left < best) {
        best = left;
        b = &v;
      }
    }
    if (b->d) {
      popL += b->last * b->gl;
      popR += b->last * b->gr;
    }
    static const float loudEcho[] = {1.f, .8f, .55f, .30f, .25f};
    if (vol > .3f)
      punch = std::max(punch, sat(vol * (t == SX_BOOM                      ? 1.3f
                                         : t == SX_CRASH                   ? .9f
                                         : t == SX_SHOT || t == SX_SMG     ? .55f
                                         : t == SX_THUNDER || t == SX_BAIL ? .5f
                                                                           : 0)));  // the rest of the world steps back for a moment
    *b = Voice();
    b->d = w.data();
    b->n = (int)w.size() - 1;
    b->step = clampf(pitch, .2f, 3);
    b->wait = wait;
    b->gl = vol * (pan > 0 ? 1 - .75f * pan : 1);
    b->gr = vol * (pan < 0 ? 1 + .75f * pan : 1);
    b->a = 1 - .95f * sqrtf(sat(dull));
    b->near = near;
    b->echo = t == SX_BOOM                                                         ? loudEcho[0]
              : t == SX_SHOT || t == SX_SMG                                        ? loudEcho[1]
              : t == SX_CRASH || t == SX_BACKFIRE                                  ? loudEcho[2]
              : t == SX_SCREAM || t == SX_WHISTLE || t == SX_GLASS || t == SX_RICO ? loudEcho[3]
                                                                                   : 0;
  }
  // Sound of urethane on each surface: three noise bands (Hz, gain), loose grit, and the seams that go by underneath.
  struct Ground6 {
    float f0, a0, f1, a1, f2, a2, grit, seam, hit, tone;
  };
  static const Ground6 &under(int i) {
    static const Ground6 t[6] = {{165, .62f, 700, .80f, 2300, .40f, .55f, 0, 0, 1},
                                 {120, .66f, 480, .46f, 1800, .13f, .12f, 1.52f, 1.35f, 1},
                                 {140, .66f, 640, .60f, 2200, .26f, .30f, .285f, .62f, 1.35f},
                                 {96, 1.35f, 290, .80f, 1300, .10f, .06f, 1.22f, .45f, .72f},
                                 {240, .50f, 1250, .60f, 4100, .34f, .15f, 0, 0, 1},
                                 {150, .60f, 820, .80f, 2500, .42f, .60f, .215f, .36f, 1.2f}};
    return t[i];
  }

  void render(float *L, float *Rr, int n) {
    in = post.get();
    uint32_t tl = tail.load(std::memory_order_relaxed), hd = head.load(std::memory_order_acquire);
    for (; tl != hd; tl++) {
      const Ev &e = ring[tl % QN];
      spawn(e.sfx, e.vol, e.pan, e.pitch, e.wait, e.var, e.dull, e.near);
    }
    tail.store(tl, std::memory_order_release);
    for (int i = 0; i < n; i += CH) chunk(L + i, Rr + i, std::min<int>(CH, n - i));
    radio.clock.store(radio.clock.load(std::memory_order_relaxed) + n / (double)SR, std::memory_order_relaxed);
  }
  // Controls move once per chunk; every gain is ramped across it so nothing steps.
  float wl[CH], wr[CH], nl[CH], nr[CH], send[CH],
      ech[CH];  // the world outside, the listener's own place, what goes to the reverb and to the echo between the houses
  void add(const float *x, int n, float g0, float g1, float pan, float rev, float *l, float *r) {
    const float a = pan > 0 ? 1 - .75f * pan : 1, b = pan < 0 ? 1 + .75f * pan : 1, d = (g1 - g0) / n;
    for (int i = 0; i < n; i++) {
      float s = x[i] * (g0 + d * (i + 1));
      l[i] += s * a;
      r[i] += s * b;
      send[i] += s * rev;
    }
  }
  void chunk(float *L, float *Rr, int n) {
    const float dt = n / SR, inv = 1.f / n;
    auto ease = [&](float &v, float t, float rate) {
      float o = v;
      v += (t - v) * (1 - expf(-rate * dt));
      if (fabsf(v) < 1e-5f && t == 0) v = 0;
      return o;
    };
    memset(wl, 0, sizeof wl);
    memset(wr, 0, sizeof wr);
    memset(nl, 0, sizeof nl);
    memset(nr, 0, sizeof nr);
    memset(send, 0, sizeof send);
    memset(ech, 0, sizeof ech);
    for (int i = 0; i < 6; i++) {
      static const float q[] = {.031f, .083f, .21f, .57f, .047f, .13f};
      lfo[i] += q[i] * dt;
      lfo[i] -= floorf(lfo[i]);
    }
    punch = std::max(0.f, punch - dt * .75f);
    duck0 = duck;
    duck += (1 - .55f * punch - duck) * (1 - expf(-(1 - .55f * punch < duck ? 60 : 6) * dt));
    air(n, ease);
    for (int i = 0; i < n; i++) {
      const float u = duck0 + (duck - duck0) * (i + 1) * inv;
      wl[i] *= u;
      wr[i] *= u;
    }
    board(n, ease);
    places(n, ease);
    chance(dt);
    vehicles(n);
    tunes(n, ease);
    shots(n);

    // the car around the listener keeps the world out
    ease(am.inside, in.inside, 7);
    if (am.inside > .002f) {
      const float a = 1 - expf(-TAU * lerp(15000, 1500, sqrtf(am.inside)) / SR), k = 1 - .38f * am.inside;
      for (int i = 0; i < n; i++) {
        inL[0] += (wl[i] - inL[0]) * a;
        inL[1] += (inL[0] - inL[1]) * a;
        inR[0] += (wr[i] - inR[0]) * a;
        inR[1] += (inR[0] - inR[1]) * a;
        wl[i] = lerp(wl[i], inL[1], std::min(1.f, am.inside * 8)) * k;
        wr[i] = lerp(wr[i], inR[1], std::min(1.f, am.inside * 8)) * k;
      }
    }
    // echo off real facades: one tap each for the walls around, at the time sound takes there and back
    ease(am.street, in.street, 3);
    float te[6], ge[6];
    for (int k = 0; k < 6; k++) {
      float d = in.wall[k];
      te[k] = clampf(d * 2 / 340 * SR * (1.0f + .07f * k), 900, ECHO - 600);
      ge[k] = d < 85 ? .55f * smooth(85, 60, d) / (1 + d * .035f) : 0;
      if (fabsf(te[k] - eTap[k]) > 500) {
        eGain[k] = std::max(0.f, eGain[k] - 6 * dt);
        if (eGain[k] <= 0) eTap[k] = te[k];
      } else {
        eGain[k] += (ge[k] - eGain[k]) * (1 - expf(-3 * dt));
        eTap[k] += (te[k] - eTap[k]) * .02f;
      }
    }  // a wall that jumps away fades out first
    float eSum = 0;
    for (float q : eGain) eSum += q;
    const float fb_ = .32f / std::max(1.f, eSum * 1.45f), mv0 = g[7], mv1 = (ease(g[7], in.master, 12), g[7]);
    float wetL[CH], wetR[CH];
    for (int i = 0; i < n; i++) {
      float el = 0, er = 0;
      for (int k = 0; k < 6; k++) {
        float p = (float)(ew & (ECHO - 1)) - eTap[k] + ECHO;
        int a = (int)p;
        float f = p - a, y = echo[a & (ECHO - 1)] + (echo[(a + 1) & (ECHO - 1)] - echo[a & (ECHO - 1)]) * f;
        y *= eGain[k];
        (k & 1 ? er : el) += y;
        (k & 1 ? el : er) += y * .45f;
      }
      eLp += (ech[i] + (el + er) * fb_ - eLp) * .55f;
      echo[ew++ & (ECHO - 1)] = eLp + 1e-18f;
      wetL[i] = el;
      wetR[i] = er;
    }
    // street reverb: eight damped lines bouncing between the facades. Their lengths breathe a little, so that no note of a horn or a siren finds a line that
    // sings along with it
    static const float D[LINES] = {1187, 1559, 1949, 2381, 2833, 3319, 3907, 4447};
    const float t60 = .45f + .65f * am.street, wetG = .30f + .30f * am.street;
    float keep[LINES], step[LINES];
    hallT += dt * .21f;
    hallT -= floorf(hallT);
    for (int k = 0; k < LINES; k++) {
      keep[k] = powf(10, -3 * D[k] / SR / t60);
      step[k] = (D[k] + 14 * osc(hallT * (1 + (k & 3)) + k * .27f) - hallAt[k]) * inv;
      if (hallAt[k] == 0) {
        hallAt[k] = D[k];
        step[k] = 0;
      }
    }
    for (int i = 0; i < n; i++) {
      float y[LINES], sum = 0;
      const float x = (send[i] + (wetL[i] + wetR[i]) * .25f) * .354f;
      for (int k = 0; k < LINES; k++) {
        hallAt[k] += step[k];
        const float p = hallW + HALL - hallAt[k];
        const int a = (int)p;
        const float f = p - a, *h = hall[k];
        y[k] = h[a & (HALL - 1)] + (h[(a + 1) & (HALL - 1)] - h[a & (HALL - 1)]) * f;
        hallLp[k] += (y[k] - hallLp[k]) * .55f;
        sum += hallLp[k];
      }
      sum *= .25f;
      static const int8_t sg[LINES] = {1, -1, 1, 1, -1, 1, -1, -1};
      for (int k = 0; k < LINES; k++) hall[k][hallW] = (hallLp[k] - sum) * keep[k] + x * sg[k] + 1e-18f;
      hallW = (hallW + 1) & (HALL - 1);
      wetL[i] += (y[0] - y[2] + y[4] + y[6]) * wetG;
      wetR[i] += (y[1] + y[3] - y[5] + y[7]) * wetG;
    }
    for (int i = 0; i < n; i++) {
      wl[i] += wetL[i];
      wr[i] += wetR[i];
    }
    for (Svf &q : rumble) q.set(34, .75f);
    for (int i = 0; i < n; i++) {
      const float u = (i + 1) * inv;
      float l = rumble[0].hp(wl[i] + nl[i]), r = rumble[1].hp(wr[i] + nr[i]);  // nothing below 34 Hz: no speaker plays it, it only makes the limiter work
      // master: ride the peaks down, then a soft ceiling just under -1 dB
      float m = (mv0 + (mv1 - mv0) * u) * 1.25f;
      l *= m;
      r *= m;
      float pk = std::max(fabsf(l), fabsf(r)) * lim;
      if (pk > .72f)
        lim *= 1 - .06f * std::min(1.f, pk - .72f);
      else
        lim += (1 - lim) * .00006f;
      auto ceil = [](float x) {
        float a = fabsf(x);
        return a < .70f ? x : (x < 0 ? -1.f : 1.f) * (.70f + .19f * tanhf((a - .70f) / .19f));
      };
      L[i] = ceil(l * lim);
      Rr[i] = ceil(r * lim);
    }
  }

