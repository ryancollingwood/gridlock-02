// ---- the game's side of the sound --------------------------------------------
// Runs on the main thread. Every sound the simulation asks for is written into a diary with its time and place; once a picture the new entries are placed
// around the camera and handed to the mixer (Game::mix in 24_game.inc). A replay reads the same entries again at its own pace.
struct Audio : Mixer {
  enum Where { AT_HERO, AT_PLACE, AT_SCREEN };
  struct Note {
    float t = 0;
    vec3 p;
    float vol = 0, pan = 0, pitch = 1;
    int16_t sfx = 0;
    int8_t where = 0, who = 0;
  };
  enum { NOTES = 2048 };  // AT_SCREEN: menus and money, no place in the world and not part of a replay
  std::vector<Note> note = std::vector<Note>(NOTES);
  long notes = 0, told = 0;
  std::vector<std::thread> crew;
  std::atomic<int> job{0}, left{1};
  bool begun = false;
  int serial = 0;
  float tuned = -99, genMs = 0;  // tuned: when the dial was last touched

  // Sounds the player makes himself, or that belong to the screen. Volume 1 is loud.
  void play(int sfx, float vol = 1, float pan = 0, float pitch = 1) {
    bool ui = sfx == SX_BANK || sfx == SX_CASH || sfx == SX_STAR || sfx == SX_TAPE || (sfx >= SX_PAGER && sfx <= SX_CHECKPOINT);
    jot({gTime, gSeat->hero.p, vol, pan, pitch, (int16_t)sfx, (int8_t)(ui ? AT_SCREEN : AT_HERO), (int8_t)gSeat->no()});
  }
  // Sounds that happen somewhere. vol is how loud it is from a few steps away; distance, direction, walls and the time sound takes to arrive are worked out
  // here.
  void at(int sfx, vec3 p, float vol = 1, float pitch = 1) {
    if (vol > .01f && (dot(p - gSeat->hero.p, p - gSeat->hero.p) < 700 * 700 || (gTaken > 1 && fromSeats(p) < 700)))
      jot({gTime, p, vol, 0, pitch, (int16_t)sfx, AT_PLACE});
  }
  // A footfall at speed v on a kind of ground.
  void step(int surf, bool wet, float v) { play(stepSfx(surf, wet), .21f + .045f * v, 0, .94f + .012f * v); }
  static int stepSfx(int surf, bool wet) {
    return wet ? SX_STEP_WET : surf == SF_METAL ? SX_STEP_METAL : surf == SF_WOOD ? SX_STEP_WOOD : surf == SF_GRASS || surf == SF_DIRT ? SX_STEP_SOFT : SX_STEP;
  }
  void jot(const Note &q) { note[notes++ % NOTES] = q; }  // who: the seat of the player it belongs to
  void push(const Ev &e) {
    uint32_t h = head.load(std::memory_order_relaxed);
    if (h - tail.load(std::memory_order_acquire) >= QN) return;
    ring[h % QN] = e;
    head.store(h + 1, std::memory_order_release);
  }

  // The dial. Station 0 is off, the last one is the skate tape.
  const char *stationName() const { return ST_NAME[station]; }
  const char *stationStyle() const { return ST_STYLE[station]; }
  void tune(int st) {
    station = st;
    tuned = gTime;
    radio.want.store(++serial << 8 | st, std::memory_order_release);
  }
  // The B key: the next station at the wheel, the tape on or off anywhere else.
  void button() {
    if (gSeat->hero.riding() && gSeat->hero.veh >= 0 && cars.v[gSeat->hero.veh].s().cls != VC_BICYCLE) {
      tune((station + 1) % ST_N);
      play(SX_CLICK, .25f, 0, 1.3f);
    } else
      music = !music;
  }

  // Hands the work of making every sound to a few threads and returns at once; each kind can be heard as soon as it is done.
  void prepare() {
    if (begun) return;
    begun = true;
    born = std::chrono::steady_clock::now();
    left = SX_N + 3;
    int n = std::max(3, std::min(8, (int)std::thread::hardware_concurrency() - 2));
    for (int i = 0; i < n; i++)
      crew.emplace_back([this] {
        for (int k; (k = job++) < SX_N + 3;) {
          make(k);
          if (--left == 0) genMs = std::chrono::duration<float, std::milli>(std::chrono::steady_clock::now() - born).count();
        }
      });
  }
  void make(int k) {
    if (k == 0) {
      Tape t;
      t.build();
      song = std::move(t.out);
      songUp.store(true, std::memory_order_release);
    } else if (k < 3) {
      murmur(k - 1);
      if (++halves == 2) talkUp.store(true, std::memory_order_release);
    } else {
      k -= 3;
      auto t0 = std::chrono::steady_clock::now();
      Noises f;
      f.nz = Hiss(777 + k * 131);
      f.r = Rng(31 + k);
      bank[k] = f.get(k);
      up[k].store(true, std::memory_order_release);
      cost[k] = std::chrono::duration<float, std::milli>(std::chrono::steady_clock::now() - t0).count();
    }
  }
  std::atomic<int> halves{0};
  float cost[SX_N] = {};
  std::chrono::steady_clock::time_point born;
  // Many people talking at once (two loops, one for each ear) and one person talking to another (a low and a high voice). The words are nonsense.
  void murmur(int half) {
    static const char *B[] = {"b'a", "d'e", "g'o", "m'I", "n'U", "s'o", "t'e", "k'a", "l'u", "r'i",
                              "w'e", "y'a", "f'o", "T'I", "v'e", "h'A", "S'u", "z'O", "p'E", "C'i"};
    static const char *E[] = {"", "n", "s", "m", "t", "l", "N", "r", "", ""};
    Rng r(71 + half);
    auto line = [&](int n) {
      std::string s;
      for (int i = 0; i < n; i++) {
        const char *b = B[r.i(20)];
        s += r.chance(.35f) ? b : std::string(1, b[0]) + b[2];
        s += E[r.i(10)];
        if (r.chance(.4f)) s += ' ';
      }
      return s;
    };
    auto lay = [&](Wave &w, float at, const Wave &x) {
      size_t i0 = (size_t)(at * SR);
      for (size_t i = 0; i < x.size(); i++) w[(i0 + i) % w.size()] += x[i];
    };  // loops: what runs over the end begins again at the start
    for (int k = 0; k < 2; k++) {
      Mouth m(900 + half * 10 + k);
      Wave w((size_t)((k ? 13.f : 7.3f - half * .6f) * SR), 0.f);
      const float D = w.size() / SR;
      const int crowd = k ? 1 : 11;
      for (int c = 0; c < crowd; c++) {
        bool hi = k ? half == 1 : r.chance(.5f);
        Mouth::Voice q{hi ? r.r(185, 255) : r.r(95, 145), hi ? r.r(1.12f, 1.2f) : r.r(.92f, 1.04f), r.r(.95f, 1.35f), .05f, 1.5f};
        float t = k ? .1f : r.r(0, 1.5f);
        while (t < D - (k ? 1.7f : 0)) {
          Wave x((size_t)(4 * SR), 0.f);
          float e = m.say(x, 0, line(3 + r.i(9)).c_str(), q, r.r(.5f, 1));
          lay(w, t, x);
          t += e + r.r(.25f, k ? 1.6f : .9f);
        }
      }
      float s = 0;
      for (float x : w) s += x * x;
      s = .11f / sqrtf(s / w.size() + 1e-9f);
      for (float &x : w) x = tanhf(x * s * .9f);
      babble[k * 2 + half] = std::move(w);
    }
  }
  bool settled() const { return left <= 0; }
  void join() {
    for (auto &t : crew) t.join();
    crew.clear();
  }
  void render(float *L, float *Rr, int n) {
    while (!unit && !settled()) std::this_thread::sleep_for(std::chrono::milliseconds(1));
    Mixer::render(L, Rr, n);
  }  // offline: waits for the sounds to be made
  static OSStatus cb(void *self, AudioUnitRenderActionFlags *, const AudioTimeStamp *, UInt32, UInt32 n, AudioBufferList *io) {
    if (io->mNumberBuffers < 2) {
      for (UInt32 i = 0; i < io->mNumberBuffers; i++) memset(io->mBuffers[i].mData, 0, io->mBuffers[i].mDataByteSize);
      return noErr;
    }
    ((Audio *)self)->Mixer::render((float *)io->mBuffers[0].mData, (float *)io->mBuffers[1].mData, (int)n);
    return noErr;
  }
  // Tells an output unit where the samples come from and what they look like. The unit converts them to whatever the device runs at, also when the player plugs
  // in something else.
  bool wire(AudioUnit u) {
    AURenderCallbackStruct rc = {cb, this};
    AudioStreamBasicDescription f = {
        SR, kAudioFormatLinearPCM, (UInt32)kAudioFormatFlagsNativeFloatPacked | (UInt32)kAudioFormatFlagIsNonInterleaved, 4, 1, 4, 2, 32, 0};
    return !AudioUnitSetProperty(u, kAudioUnitProperty_SetRenderCallback, kAudioUnitScope_Input, 0, &rc, sizeof rc) &&
           !AudioUnitSetProperty(u, kAudioUnitProperty_StreamFormat, kAudioUnitScope_Input, 0, &f, sizeof f);
  }
  void start() {
    prepare();
    radio.start((double)(time(nullptr) % 90000));
    AudioComponentDescription d = {kAudioUnitType_Output, kAudioUnitSubType_DefaultOutput, kAudioUnitManufacturer_Apple, 0, 0};
    AudioComponent c = AudioComponentFindNext(nullptr, &d);
    if (!c || AudioComponentInstanceNew(c, &unit)) {
      unit = nullptr;
      return;
    }
    if (!wire(unit) || AudioUnitInitialize(unit) || AudioOutputUnitStart(unit)) {
      AudioComponentInstanceDispose(unit);
      unit = nullptr;
    }
  }
  void stop() {
    if (unit) {
      AudioOutputUnitStop(unit);
      AudioUnitUninitialize(unit);
      AudioComponentInstanceDispose(unit);
      unit = nullptr;
    }
    job = SX_N + 3;
    join();
    radio.stop();
  }
  ~Audio() { stop(); }
};
static Audio snd;
