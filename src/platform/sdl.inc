// ---- the same through SDL 3, which knows most systems ----

// SDL wants left and right in turns, the mixer makes them one after the other.
static void SDLCALL speakerFill(void *self, SDL_AudioStream *to, int more, int) {
  const Speaker &s = *(const Speaker *)self;
  const int N = 512;
  float l[N], r[N], both[2 * N];
  for (int left = (more + 7) / 8; left > 0; left -= N) {
    const int n = left < N ? left : N;
    s.fill(s.self, l, r, n);
    for (int i = 0; i < n; i++) {
      both[2 * i] = l[i];
      both[2 * i + 1] = r[i];
    }
    SDL_PutAudioStreamData(to, both, n * 8);
  }
}
void Speaker::start(float rate, Fill f, void *who) {
  fill = f;
  self = who;
  SDL_SetHint(SDL_HINT_AUDIO_DEVICE_SAMPLE_FRAMES, "512");
  if (!SDL_InitSubSystem(SDL_INIT_AUDIO)) return;
  const SDL_AudioSpec want = {SDL_AUDIO_F32, 2, (int)rate};
  SDL_AudioStream *s = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &want, speakerFill, this);
  unit = s;
  if (s && !SDL_ResumeAudioStreamDevice(s)) stop();
}
void Speaker::stop() {
  if (unit) SDL_DestroyAudioStream((SDL_AudioStream *)unit);  // waits for speakerFill
  unit = nullptr;
}

#ifndef GAME_TEST
namespace sdl {
static SDL_Window *win = nullptr;
static double shortcut = -9;  // when keys last asked for the end
static double turning = 0;    // since when the window is on the way to or from full screen; 0: it is not

static int code(SDL_Scancode s) {  // the number a Mac gives to the key in this place
  static const uint8_t LETTER[] = {0, 11, 8, 2, 14, 3, 5, 4, 34, 38, 40, 37, 46, 45, 31, 35, 12, 15, 1, 17, 32, 9, 13, 7, 16, 6};
  static const uint8_t DIGIT[] = {18, 19, 20, 21, 23, 22, 26, 28, 25, 29};  // 1 to 9, then 0
  if (s >= SDL_SCANCODE_A && s <= SDL_SCANCODE_Z) return LETTER[s - SDL_SCANCODE_A];
  if (s >= SDL_SCANCODE_1 && s <= SDL_SCANCODE_0) return DIGIT[s - SDL_SCANCODE_1];
  switch (s) {
    case SDL_SCANCODE_RETURN: return 36;
    case SDL_SCANCODE_KP_ENTER: return 76;
    case SDL_SCANCODE_AC_BACK:  // the way back on a phone
    case SDL_SCANCODE_ESCAPE: return 53;
    case SDL_SCANCODE_TAB: return 48;
    case SDL_SCANCODE_F12: return 111;
    case SDL_SCANCODE_SPACE: return 49;
    case SDL_SCANCODE_SLASH: return 44;
    case SDL_SCANCODE_BACKSPACE: return 51;
    case SDL_SCANCODE_DELETE: return 117;
    case SDL_SCANCODE_LEFT: return 123;
    case SDL_SCANCODE_RIGHT: return 124;
    case SDL_SCANCODE_DOWN: return 125;
    case SDL_SCANCODE_UP: return 126;
    default: return 127;
  }
}
static bool modifier(SDL_Scancode s) { return (s >= SDL_SCANCODE_LCTRL && s <= SDL_SCANCODE_RGUI) || s == SDL_SCANCODE_CAPSLOCK; }
static bool byKey() { return Desk::now() - shortcut < 1; }

// While the window is being resized the system does not let go of the main thread; SDL then only calls those who watch.
static bool SDLCALL watch(void *desk, SDL_Event *e) {
  if (e->type == SDL_EVENT_WINDOW_EXPOSED && e->window.data1 == 1) ((Desk *)desk)->owner->redraw();
  if (e->type == SDL_EVENT_WILL_ENTER_BACKGROUND) ((Desk *)desk)->owner->sleep();  // on a phone; after this no more events come until the game is back
  return true;
}

// ---- a gamepad presses the keys that lie under its buttons in this table ----
static SDL_Gamepad *stick = nullptr;
static bool padDown[32] = {}, padShift = false;
static double padAt = 0;
static void pad(DeskOwner *o) {
  const double t = Desk::now(), dt = std::min(.05, t - padAt);
  padAt = t;
  auto send = [&](int i, int key, bool down) {
    if (padDown[i] == down) return;
    padDown[i] = down;
    DeskEvent d;
    d.kind = down ? DeskEvent::KEY_DOWN : DeskEvent::KEY_UP;
    d.code = key;
    o->event(d);
  };
  auto axis = [](SDL_GamepadAxis a) { return stick ? SDL_GetGamepadAxis(stick, a) / 32767.f : 0.f; };
  auto button = [](SDL_GamepadButton b) { return stick && SDL_GetGamepadButton(stick, b); };
  static const std::pair<SDL_GamepadButton, int> KEY[] = {
      {SDL_GAMEPAD_BUTTON_SOUTH, 49},          {SDL_GAMEPAD_BUTTON_EAST, 3},        {SDL_GAMEPAD_BUTTON_WEST, 38},     // jump; get in; punch, kickflip
      {SDL_GAMEPAD_BUTTON_NORTH, 14},          {SDL_GAMEPAD_BUTTON_LEFT_SHOULDER, 12},                                  // use; aim
      {SDL_GAMEPAD_BUTTON_DPAD_UP, 5},         {SDL_GAMEPAD_BUTTON_DPAD_DOWN, 4},   {SDL_GAMEPAD_BUTTON_DPAD_LEFT, 8},  // board; horn; camera
      {SDL_GAMEPAD_BUTTON_DPAD_RIGHT, 11},     {SDL_GAMEPAD_BUTTON_START, 53},      {SDL_GAMEPAD_BUTTON_BACK, 46},      // radio; pause; map
      {SDL_GAMEPAD_BUTTON_LEFT_STICK, 7},      {SDL_GAMEPAD_BUTTON_RIGHT_STICK, 9}};                                    // crouch; look back
  int i = 0;
  for (auto &k : KEY) send(i++, k.second, button(k.first));
  const float x = axis(SDL_GAMEPAD_AXIS_LEFTX), y = axis(SDL_GAMEPAD_AXIS_LEFTY), gas = axis(SDL_GAMEPAD_AXIS_RIGHT_TRIGGER), brake = axis(SDL_GAMEPAD_AXIS_LEFT_TRIGGER);
  send(i++, 13, y < -.45f || gas > .3f);
  send(i++, 1, y > .45f || brake > .3f);
  send(i++, 0, x < -.35f);
  send(i++, 2, x > .35f);
  if (const bool s = button(SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER); s != padShift) {
    padShift = s;
    DeskEvent d;
    d.kind = DeskEvent::SHIFTS;
    d.shift = s;
    o->event(d);
  }
  const float lx = axis(SDL_GAMEPAD_AXIS_RIGHTX), ly = axis(SDL_GAMEPAD_AXIS_RIGHTY);
  if (fabsf(lx) > .15f || fabsf(ly) > .15f) {
    DeskEvent d;
    d.kind = DeskEvent::LOOK;
    d.dx = lx * fabsf(lx) * (float)dt * 900;
    d.dy = ly * fabsf(ly) * (float)dt * 600;
    o->event(d);
  }
}
}  // namespace sdl

double Desk::now() { return (double)SDL_GetTicksNS() * 1e-9; }
Desk::Pool::Pool() : p(nullptr) {}
Desk::Pool::~Pool() {}

void Desk::open(DeskOwner *o, const char *title) {
  owner = o;
  auto fail = [](const char *what) {
    fprintf(stderr, "%s: %s\n", what, SDL_GetError());
#ifdef __ANDROID__
    SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, what, SDL_GetError(), sdl::win);
#endif
#ifdef _WIN32
    SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, what, SDL_GetError(), nullptr);  // started with a click it has no terminal
#endif
    exit(1);
  };
  SDL_SetMainReady();
  SDL_SetHint(SDL_HINT_APP_NAME, title);
  SDL_SetHint(SDL_HINT_NO_SIGNAL_HANDLERS, "1");
  SDL_SetHint(SDL_HINT_QUIT_ON_LAST_WINDOW_CLOSE, "0");    // else closing would be asked twice
  SDL_SetHint(SDL_HINT_VIDEO_ALLOW_SCREENSAVER, "1");      // see nap()
  SDL_SetHint(SDL_HINT_MOUSE_RELATIVE_SYSTEM_SCALE, "1");  // looking around is as fast as the player has set the pointer
  SDL_SetHint(SDL_HINT_MAC_SCROLL_MOMENTUM, "1");
#ifdef __ANDROID__
  SDL_SetHint(SDL_HINT_ORIENTATIONS, "LandscapeLeft LandscapeRight");
  SDL_SetHint(SDL_HINT_ANDROID_TRAP_BACK_BUTTON, "1");
#endif
  if (!SDL_Init(SDL_INIT_VIDEO)) fail("SDL does not start");
  SDL_InitSubSystem(SDL_INIT_GAMEPAD);  // the game goes without if there is none
#ifdef GRIDLOCK_ES
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
#ifdef GRIDLOCK_GL_TALK
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_FLAGS, SDL_GL_CONTEXT_DEBUG_FLAG);
#endif
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
#else
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 4);
#endif
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 1);
  SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 0);  // the game draws into buffers of its own
  SDL_Rect r = {0, 0, 1280, 800};
  SDL_GetDisplayUsableBounds(SDL_GetPrimaryDisplay(), &r);
  double w = std::min(1440.0, r.w * .92), h = std::min(w * .5625, r.h * .9);
  w = h / .5625;
  sdl::win = SDL_CreateWindow(title, (int)lround(w), (int)lround(h), SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY
#ifdef __ANDROID__
                                                                      | SDL_WINDOW_FULLSCREEN
#endif
  );
  if (!sdl::win) fail("No window");
  SDL_SetWindowMinimumSize(sdl::win, 640, 360);
#ifdef GRIDLOCK_ES
  if (!SDL_GL_CreateContext(sdl::win)) fail("OpenGL ES 3.1 is not available");
#ifdef GRIDLOCK_GL_TALK
  es::talk();
#endif
  if (const char *what = es::lacks()) {
    SDL_SetError("missing: %s", what);
    fail("The graphics of this device are too old for the game");
  }
#else
  if (!SDL_GL_CreateContext(sdl::win)) fail("OpenGL 4.1 is not available");
#endif
#ifdef _WIN32
  if (const char *f = loadGL()) {
    SDL_SetError("%s is missing", f);
    fail("OpenGL 4.1 is not complete");
  }
#endif
#ifdef __APPLE__
  SDL_GL_SetSwapInterval(0);  // here SDL would wait for a beat that a sleeping or locked screen never gives, and everybody in the city with it; Pacer keeps time
#else
  SDL_GL_SetSwapInterval(1);
#endif
  come();
}
void Desk::icon(const uint8_t *rgba, int n) {
  std::vector<uint8_t> p(rgba, rgba + (size_t)n * n * 4);
  for (size_t i = 0; i < p.size(); i += 4)
    for (int k = 0; k < 3 && p[i + 3]; k++) p[i + k] = (uint8_t)std::min(255, (p[i + k] * 255 + p[i + 3] / 2) / p[i + 3]);  // SDL wants the plain colour
  if (SDL_Surface *s = SDL_CreateSurfaceFrom(n, n, SDL_PIXELFORMAT_RGBA32, p.data(), n * 4)) {
    SDL_SetWindowIcon(sdl::win, s);
    SDL_DestroySurface(s);
  }
}
void Desk::inset(float &left, float &right) {  // where a camera or a round corner takes a piece of the screen; in points
  SDL_Rect r;
  float w, h;
  points(w, h);
  left = right = 0;
  if (!SDL_GetWindowSafeArea(sdl::win, &r)) return;
  int all = 0;
  SDL_GetWindowSize(sdl::win, &all, nullptr);
  if (all <= 0) return;
  left = std::max(0.f, r.x * w / all);
  right = std::max(0.f, (all - r.x - r.w) * w / all);
}
void Desk::labels(char out[26]) {
  for (int i = 0; i < 26; i++) {
    const SDL_Keycode k = SDL_GetKeyFromScancode((SDL_Scancode)(SDL_SCANCODE_A + i), SDL_KMOD_NONE, false);
    out[i] = k > 32 && k < 127 ? (char)toupper((int)k) : 0;
  }
}
void Desk::pump() {
  auto turn = [this](bool begins) {
    sdl::turning = begins ? now() : 0;
    owner->turn(begins);
  };
  if (sdl::turning > 0 && now() - sdl::turning > 3) turn(false);  // the system does not say when it has refused
  SDL_Event e;
  while (SDL_PollEvent(&e)) {
    DeskEvent d;
    const SDL_Keymod mods = SDL_GetModState();
    d.shift = mods & SDL_KMOD_SHIFT;
    d.ctrl = mods & SDL_KMOD_CTRL;
    auto at = [&](float x, float y, SDL_WindowID id) {
      d.x = x;
      d.y = y;
      d.ours = id == SDL_GetWindowID(sdl::win) && active();
    };
    switch (e.type) {
      case SDL_EVENT_QUIT:
      case SDL_EVENT_WINDOW_CLOSE_REQUESTED: owner->close(sdl::byKey()); continue;
      case SDL_EVENT_WINDOW_FOCUS_LOST: owner->away(); continue;
      case SDL_EVENT_WINDOW_ENTER_FULLSCREEN:
      case SDL_EVENT_WINDOW_LEAVE_FULLSCREEN: turn(false); [[fallthrough]];
      case SDL_EVENT_WINDOW_MOVED:
      case SDL_EVENT_WINDOW_RESIZED:
      case SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED:
      case SDL_EVENT_WINDOW_RESTORED:
      case SDL_EVENT_WINDOW_DISPLAY_CHANGED:
      case SDL_EVENT_WINDOW_DISPLAY_SCALE_CHANGED: owner->placed(); continue;
      case SDL_EVENT_KEY_DOWN:
      case SDL_EVENT_KEY_UP: {
        const bool down = e.type == SDL_EVENT_KEY_DOWN;
        const SDL_Scancode s = e.key.scancode;
        const bool alt = e.key.mod & SDL_KMOD_ALT, full_ = (s == SDL_SCANCODE_RETURN && alt) || s == SDL_SCANCODE_F11;
        d.glass = s == SDL_SCANCODE_AC_BACK;
        d.cmd = (e.key.mod & SDL_KMOD_GUI) || full_ || (alt && s == SDL_SCANCODE_F4);
        d.again = e.key.repeat;
        d.code = sdl::code(s);
        d.kind = sdl::modifier(s) ? DeskEvent::SHIFTS : down ? DeskEvent::KEY_DOWN : DeskEvent::KEY_UP;
        if (down && d.cmd && !d.again) {
          if (s == SDL_SCANCODE_F4 || s == SDL_SCANCODE_Q || s == SDL_SCANCODE_W) sdl::shortcut = now();
          if (full_ || s == SDL_SCANCODE_F) {  // CMD F as on the Mac, F11 or ALT ENTER as elsewhere
            turn(true);
            if (!SDL_SetWindowFullscreen(sdl::win, !full())) turn(false);
          }
        }
        break;
      }
      case SDL_EVENT_TEXT_INPUT:
        d.kind = DeskEvent::TEXT;
        d.text = e.text.text;
        break;
      case SDL_EVENT_MOUSE_BUTTON_DOWN:
      case SDL_EVENT_MOUSE_BUTTON_UP: {
        const bool down = e.type == SDL_EVENT_MOUSE_BUTTON_DOWN;
        if (e.button.button == SDL_BUTTON_LEFT) d.kind = down ? DeskEvent::LEFT_DOWN : DeskEvent::LEFT_UP;
        if (e.button.button == SDL_BUTTON_RIGHT) d.kind = down ? DeskEvent::RIGHT_DOWN : DeskEvent::RIGHT_UP;
        d.glass = e.button.which == SDL_TOUCH_MOUSEID;
        at(e.button.x, e.button.y, e.button.windowID);
        break;
      }
      case SDL_EVENT_MOUSE_MOTION:
        d.kind = DeskEvent::MOVE;
        d.glass = e.motion.which == SDL_TOUCH_MOUSEID;
        d.dx = e.motion.xrel;
        d.dy = e.motion.yrel;
        at(e.motion.x, e.motion.y, e.motion.windowID);
        break;
      case SDL_EVENT_MOUSE_WHEEL:
        d.kind = DeskEvent::WHEEL;
        d.dy = e.wheel.y;
        at(e.wheel.mouse_x, e.wheel.mouse_y, e.wheel.windowID);
        break;
      case SDL_EVENT_FINGER_DOWN:
      case SDL_EVENT_FINGER_MOTION:
      case SDL_EVENT_FINGER_UP:
      case SDL_EVENT_FINGER_CANCELED: {
        if (SDL_GetTouchDeviceType(e.tfinger.touchID) != SDL_TOUCH_DEVICE_DIRECT) continue;  // a trackpad is no screen
        d.kind = e.type == SDL_EVENT_FINGER_DOWN ? DeskEvent::FINGER_DOWN : e.type == SDL_EVENT_FINGER_MOTION ? DeskEvent::FINGER_MOVE : DeskEvent::FINGER_UP;
        d.finger = (long long)e.tfinger.fingerID;
        d.glass = true;
        float w, h;
        points(w, h);
        at(e.tfinger.x * w, e.tfinger.y * h, e.tfinger.windowID);
        break;
      }
      case SDL_EVENT_GAMEPAD_ADDED:
        if (!sdl::stick) sdl::stick = SDL_OpenGamepad(e.gdevice.which);
        continue;
      case SDL_EVENT_GAMEPAD_REMOVED:
        if (sdl::stick && SDL_GetGamepadID(sdl::stick) == e.gdevice.which) {
          SDL_CloseGamepad(sdl::stick);
          sdl::stick = nullptr;
          sdl::pad(owner);  // lets go of everything
          owner->away();
        }
        continue;
      case SDL_EVENT_RENDER_DEVICE_RESET:  // the graphics have forgotten everything: the program starts afresh, with the game that sleep() has saved
        again({});
        continue;
      default: break;
    }
    owner->event(d);
  }
  if (sdl::stick) sdl::pad(owner);
}
void Desk::live(bool on) {
  if (on)
    SDL_AddEventWatch(sdl::watch, this);
  else
    SDL_RemoveEventWatch(sdl::watch, this);
}
void Desk::grab(bool on) { SDL_SetWindowRelativeMouseMode(sdl::win, on); }
bool Desk::copy(const std::string &text) { return SDL_SetClipboardText(text.c_str()); }
void Desk::typing(bool on) {
  if (on == SDL_TextInputActive(sdl::win)) return;
  if (on)
    SDL_StartTextInput(sdl::win);
  else
    SDL_StopTextInput(sdl::win);
}
void Desk::nap(bool may) {
  if (may == SDL_ScreenSaverEnabled()) return;
  if (may)
    SDL_EnableScreenSaver();
  else
    SDL_DisableScreenSaver();
}
void Desk::come() { SDL_RaiseWindow(sdl::win); }
void Desk::hide() { SDL_HideWindow(sdl::win); }
void Desk::moved() {}
void Desk::flip() { SDL_GL_SwapWindow(sdl::win); }
bool Desk::active() const { return SDL_GetWindowFlags(sdl::win) & SDL_WINDOW_INPUT_FOCUS; }
bool Desk::seen() const { return !(SDL_GetWindowFlags(sdl::win) & (SDL_WINDOW_OCCLUDED | SDL_WINDOW_MINIMIZED | SDL_WINDOW_HIDDEN)); }
bool Desk::full() const { return SDL_GetWindowFlags(sdl::win) & SDL_WINDOW_FULLSCREEN; }
void Desk::points(float &w, float &h) const {
  int a = 1, b = 1;
  SDL_GetWindowSize(sdl::win, &a, &b);
  w = (float)a;
  h = (float)b;
}
void Desk::pointer(float &x, float &y) const {
  int a = 0, b = 0;
  SDL_GetWindowPosition(sdl::win, &a, &b);
  SDL_GetGlobalMouseState(&x, &y);
  x -= (float)a;
  y -= (float)b;
}
void Desk::pixels(int &w, int &h) const { SDL_GetWindowSizeInPixels(sdl::win, &w, &h); }
double Desk::hz() const {
  const SDL_DisplayMode *m = SDL_GetCurrentDisplayMode(SDL_GetDisplayForWindow(sdl::win));
  return m ? m->refresh_rate : 0;
}
#endif
