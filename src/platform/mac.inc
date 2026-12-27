// ---- sound through Core Audio ----
static OSStatus speakerFill(void *self, AudioUnitRenderActionFlags *, const AudioTimeStamp *, UInt32, UInt32 n, AudioBufferList *io) {
  if (io->mNumberBuffers < 2) {
    for (UInt32 i = 0; i < io->mNumberBuffers; i++) memset(io->mBuffers[i].mData, 0, io->mBuffers[i].mDataByteSize);
    return noErr;
  }
  const Speaker &s = *(const Speaker *)self;
  s.fill(s.self, (float *)io->mBuffers[0].mData, (float *)io->mBuffers[1].mData, (int)n);
  return noErr;
}
// Tells an output unit where the samples come from and what they look like. The unit converts them to whatever the device runs at, also when the player plugs
// in something else.
static bool speakerWire(AudioUnit u, float rate, Speaker *s) {
  AURenderCallbackStruct rc = {speakerFill, s};
  AudioStreamBasicDescription f = {
      rate, kAudioFormatLinearPCM, (UInt32)kAudioFormatFlagsNativeFloatPacked | (UInt32)kAudioFormatFlagIsNonInterleaved, 4, 1, 4, 2, 32, 0};
  return !AudioUnitSetProperty(u, kAudioUnitProperty_SetRenderCallback, kAudioUnitScope_Input, 0, &rc, sizeof rc) &&
         !AudioUnitSetProperty(u, kAudioUnitProperty_StreamFormat, kAudioUnitScope_Input, 0, &f, sizeof f);
}
void Speaker::start(float rate, Fill f, void *who) {
  fill = f;
  self = who;
  AudioComponentDescription d = {kAudioUnitType_Output, kAudioUnitSubType_DefaultOutput, kAudioUnitManufacturer_Apple, 0, 0};
  AudioComponent c = AudioComponentFindNext(nullptr, &d);
  AudioUnit u = nullptr;
  if (!c || AudioComponentInstanceNew(c, &u)) return;
  unit = u;
  if (!speakerWire(u, rate, this) || AudioUnitInitialize(u) || AudioOutputUnitStart(u)) {
    AudioComponentInstanceDispose(u);
    unit = nullptr;
  }
}
void Speaker::stop() {
  if (!unit) return;
  const AudioUnit u = (AudioUnit)unit;
  AudioOutputUnitStop(u);
  AudioUnitUninitialize(u);
  AudioComponentInstanceDispose(u);
  unit = nullptr;
}

#ifndef GAME_TEST
// ---- Cocoa, spoken through the Objective-C runtime --------------------------
template <class Ret, class... A>
static Ret msg(id o, const char *s, A... a) {
  return ((Ret(*)(id, SEL, A...))objc_msgSend)(o, sel_registerName(s), a...);
}
static id cls(const char *n) { return (id)objc_getClass(n); }
static id nsstr(const char *s) { return msg<id>(cls("NSString"), "stringWithUTF8String:", s); }
static bool can(id o, const char *s) { return o && msg<signed char>(o, "respondsToSelector:", sel_registerName(s)); }
static CGRect msgRect(id o, const char *s) {
#if defined(__x86_64__)
  CGRect r;
  ((void (*)(CGRect *, id, SEL))objc_msgSend_stret)(&r, o, sel_registerName(s));
  return r;
#else
  return msg<CGRect>(o, s);
#endif
}
static CGRect toBacking(id v, CGRect a) {
#if defined(__x86_64__)
  CGRect r;
  ((void (*)(CGRect *, id, SEL, CGRect))objc_msgSend_stret)(&r, v, sel_registerName("convertRectToBacking:"), a);
  return r;
#else
  return msg<CGRect>(v, "convertRectToBacking:", a);
#endif
}
double Desk::now() {
  static mach_timebase_info_data_t tb;
  if (!tb.denom) mach_timebase_info(&tb);
  return (double)mach_absolute_time() * tb.numer / tb.denom * 1e-9;
}

Desk::Pool::Pool() : p(msg<id>(cls("NSAutoreleasePool"), "new")) {}
Desk::Pool::~Pool() { msg<void>((id)p, "drain"); }

namespace mac {
static id app = nullptr, win = nullptr, view = nullptr, ctx = nullptr;
static DeskOwner *desk = nullptr;

// A shortcut is behind it when the last thing that happened was a key.
static bool byKey() {
  const id ev = msg<id>(app, "currentEvent");
  return ev && msg<unsigned long>(ev, "type") == 10 && Desk::now() - msg<double>(ev, "timestamp") <= 1;
}
static signed char onClose(id, SEL, id) {
  desk->close(byKey());
  return 0;
}
static void onAway(id, SEL what, id) {
  if (strstr(sel_getName(what), "application")) desk->turn(false);
  desk->away();
}
static void onPlace(id, SEL what, id) {
  desk->placed();
  if (strstr(sel_getName(what), "FullScreen")) desk->turn(false);
}
static void onTurn(id, SEL, id) { desk->turn(true); }
static unsigned long onTerminate(id, SEL, id) {
  if (!desk->sure(byKey())) return 0;
  desk->leave();
  return 1;
}
static signed char onYes(id, SEL, id) { return 1; }
static void menuBar() {
  id bar = msg<id>(cls("NSMenu"), "new");
  auto entry = [&](id m, const char *t, const char *act, const char *key, unsigned long mods) {
    id i = msg<id>(msg<id>(cls("NSMenuItem"), "alloc"), "initWithTitle:action:keyEquivalent:", nsstr(t), act ? sel_registerName(act) : (SEL) nullptr,
                   nsstr(key));
    msg<void>(i, "setKeyEquivalentModifierMask:", mods);
    msg<void>(m, "addItem:", i);
    return i;
  };
  auto column = [&](const char *t) {
    id m = msg<id>(msg<id>(cls("NSMenu"), "alloc"), "initWithTitle:", nsstr(t));
    msg<void>(entry(bar, t, nullptr, "", 0), "setSubmenu:", m);
    return m;
  };
  const unsigned long CMD = 1UL << 20, OPT = 1UL << 19;
  auto line = [](id m) { msg<void>(m, "addItem:", msg<id>(cls("NSMenuItem"), "separatorItem")); };
  id m = column("Gridlock '02");
  entry(m, "Hide Gridlock '02", "hide:", "h", CMD);
  entry(m, "Hide Others", "hideOtherApplications:", "h", CMD | OPT);
  entry(m, "Show All", "unhideAllApplications:", "", 0);
  line(m);
  entry(m, "Quit Gridlock '02", "terminate:", "q", CMD);
  m = column("Window");
  entry(m, "Minimize", "performMiniaturize:", "m", CMD);
  entry(m, "Zoom", "performZoom:", "", 0);
  entry(m, "Enter Full Screen", "toggleFullScreen:", "f", CMD);
  line(m);
  entry(m, "Close", "performClose:", "w", CMD);
  msg<void>(app, "setMainMenu:", bar);
}

// One event; true when the system need not see it. Types: 1-4 buttons down and up, left and right, 5 6 7 pointer moves, 10 11 key down and up, 12 shift and
// its friends, 22 wheel.
static bool event(id ev) {
  const unsigned long ty = msg<unsigned long>(ev, "type"), mods = msg<unsigned long>(ev, "modifierFlags");
  DeskEvent d;
  d.shift = mods & (1UL << 17);
  d.ctrl = mods & (1UL << 18);
  d.cmd = mods & (1UL << 20);
  if (ty == 10 || ty == 11) {
    d.kind = ty == 10 ? DeskEvent::KEY_DOWN : DeskEvent::KEY_UP;
    d.code = msg<unsigned short>(ev, "keyCode");
    if (ty == 10) {
      d.again = msg<signed char>(ev, "isARepeat");
      const id s = msg<id>(ev, "characters");
      d.text = s ? msg<const char *>(s, "UTF8String") : nullptr;
    }
  } else if (ty == 12)
    d.kind = DeskEvent::SHIFTS;
  else {
    static const DeskEvent::Kind BUTTON[] = {DeskEvent::LEFT_DOWN, DeskEvent::LEFT_UP, DeskEvent::RIGHT_DOWN, DeskEvent::RIGHT_UP};
    if (ty >= 1 && ty <= 4)
      d.kind = BUTTON[ty - 1];
    else if (ty == 5 || ty == 6 || ty == 7 || ty == 27)
      d.kind = DeskEvent::MOVE;
    else if (ty == 22)
      d.kind = DeskEvent::WHEEL;
    if (d.kind != DeskEvent::OTHER) {
      if (d.kind == DeskEvent::MOVE || d.kind == DeskEvent::WHEEL) {
        d.dx = (float)msg<double>(ev, "deltaX");
        d.dy = (float)msg<double>(ev, "deltaY");
      }
      const CGPoint q = msg<CGPoint>(ev, "locationInWindow");
      d.x = (float)q.x;
      d.y = (float)(msgRect(view, "bounds").size.height - q.y);
      d.ours = msg<id>(ev, "window") == win && msg<signed char>(app, "isActive");
    }
  }
  return desk->event(d);
}
}  // namespace mac

void Desk::open(DeskOwner *o, const char *title) {
  using namespace mac;
  owner = desk = o;
  app = msg<id>(cls("NSApplication"), "sharedApplication");
  msg<signed char>(app, "setActivationPolicy:", (long)0);
  msg<void>(cls("NSWindow"), "setAllowsAutomaticWindowTabbing:", (signed char)0);
  menuBar();
  Class dc = objc_allocateClassPair(objc_getClass("NSObject"), "GridlockDelegate", 0);
  auto add = [&](const char *s, IMP f, const char *t) { class_addMethod(dc, sel_registerName(s), f, t); };
  add("windowShouldClose:", (IMP)onClose, "c@:@");
  add("windowDidResignKey:", (IMP)onAway, "v@:@");
  add("applicationDidResignActive:", (IMP)onAway, "v@:@");
  for (const char *s : {"windowDidResize:", "windowDidMove:", "windowDidChangeScreen:", "windowDidChangeBackingProperties:", "windowDidEnterFullScreen:",
                        "windowDidExitFullScreen:", "windowDidFailToEnterFullScreen:", "windowDidFailToExitFullScreen:", "windowDidDeminiaturize:",
                        "applicationDidChangeScreenParameters:"})
    add(s, (IMP)onPlace, "v@:@");
  add("windowWillEnterFullScreen:", (IMP)onTurn, "v@:@");
  add("windowWillExitFullScreen:", (IMP)onTurn, "v@:@");
  add("applicationShouldTerminate:", (IMP)onTerminate, "Q@:@");
  add("applicationSupportsSecureRestorableState:", (IMP)onYes, "c@:@");
  objc_registerClassPair(dc);
  id del = msg<id>((id)dc, "new");
  msg<void>(app, "setDelegate:", del);
  id main = msg<id>(cls("NSScreen"), "mainScreen");
  CGRect scr = main ? msgRect(main, "visibleFrame") : CGRectMake(0, 0, 1280, 800);
  double w = std::min(1440.0, scr.size.width * .92), h = std::min(w * .5625, scr.size.height * .9);
  w = h / .5625;
  win = msg<id>(msg<id>(cls("NSWindow"), "alloc"), "initWithContentRect:styleMask:backing:defer:", CGRectMake(0, 0, w, h), (unsigned long)(1 | 2 | 4 | 8),
                (unsigned long)2, (signed char)0);
  msg<void>(win, "setTitle:", nsstr(title));
  msg<void>(win, "center");
  msg<void>(win, "setReleasedWhenClosed:", (signed char)0);
  msg<void>(win, "setCollectionBehavior:", (unsigned long)(1 << 7));
  msg<void>(win, "setAcceptsMouseMovedEvents:", (signed char)1);
  msg<void>(win, "setContentMinSize:", CGSizeMake(640, 360));
  msg<void>(win, "setColorSpace:", msg<id>(cls("NSColorSpace"), "sRGBColorSpace"));
  msg<void>(win, "setBackgroundColor:", msg<id>(cls("NSColor"), "blackColor"));
  msg<void>(win, "setDelegate:", del);
  const uint32_t attr[] = {99, 0x4100, 73, 5, 8, 24, 0};  // profile: 4.1 core, accelerated, double buffer, colour: 24
  id pf = msg<id>(msg<id>(cls("NSOpenGLPixelFormat"), "alloc"), "initWithAttributes:", attr);
  if (!pf) {
    fprintf(stderr, "OpenGL 4.1 is not available on this Mac.\n");
    exit(1);
  }
  ctx = msg<id>(msg<id>(cls("NSOpenGLContext"), "alloc"), "initWithFormat:shareContext:", pf, (id) nullptr);
  view = msg<id>(win, "contentView");
  msg<void>(view, "setWantsBestResolutionOpenGLSurface:", (signed char)1);
  msg<void>(ctx, "setView:", view);
  msg<void>(ctx, "makeCurrentContext");
  int one = 1;
  msg<void>(ctx, "setValues:forParameter:", &one, (long)222 /*swap interval*/);
  msg<void>(app, "finishLaunching");
  msg<void>(win, "makeKeyAndOrderFront:", (id) nullptr);
  come();
}
void Desk::icon(const uint8_t *rgba, int n) {
  CGColorSpaceRef cs = CGColorSpaceCreateDeviceRGB();
  CGContextRef g = CGBitmapContextCreate((void *)rgba, n, n, 8, n * 4, cs, kCGImageAlphaPremultipliedLast);
  CGColorSpaceRelease(cs);
  if (!g) return;
  CGImageRef im = CGBitmapContextCreateImage(g);
  id ns = msg<id>(msg<id>(cls("NSImage"), "alloc"), "initWithCGImage:size:", im, CGSizeMake(n, n));
  msg<void>(mac::app, "setApplicationIconImage:", ns);
  msg<void>(ns, "release");
  CGImageRelease(im);
  CGContextRelease(g);
}
void Desk::inset(float &left, float &right) { left = right = 0; }
void Desk::labels(char out[26]) {
  memset(out, 0, 26);
  const void *layout = nullptr;
  typedef CFTypeRef (*Current)();
  typedef CFTypeRef (*Property)(CFTypeRef, CFTypeRef);
  typedef OSStatus (*Translate)(const void *, uint16_t, uint16_t, uint32_t, uint32_t, uint32_t, uint32_t *, unsigned long, unsigned long *, UniChar *);
  static const Current current = (Current)dlsym(RTLD_DEFAULT, "TISCopyCurrentKeyboardLayoutInputSource");
  static const Property property = (Property)dlsym(RTLD_DEFAULT, "TISGetInputSourceProperty");
  static const Translate translate = (Translate)dlsym(RTLD_DEFAULT, "UCKeyTranslate");
  static const uint8_t CODE[] = {0, 11, 8, 2, 14, 3, 5, 4, 34, 38, 40, 37, 46, 45, 31, 35, 12, 15, 1, 17, 32, 9, 13, 7, 16, 6};
  if (!current || !property || !translate) return;
  const CFTypeRef src = current();
  if (src)
    if (const CFTypeRef d = property(src, CFSTR("TISPropertyUnicodeKeyLayoutData"))) layout = CFDataGetBytePtr((CFDataRef)d);
  for (int i = 0; i < 26 && layout; i++) {
    uint32_t dead = 0;
    unsigned long n = 0;
    UniChar c[4] = {};
    if (!translate(layout, CODE[i], 3, 0, 40, 1, &dead, 4, &n, c) && n == 1 && c[0] > 32 && c[0] < 127) out[i] = (char)toupper(c[0]);
  }
  if (src) CFRelease(src);
}
void Desk::pump() {
  const id mode = nsstr("kCFRunLoopDefaultMode");
  while (id ev = msg<id>(mac::app, "nextEventMatchingMask:untilDate:inMode:dequeue:", ~0UL, (id) nullptr, mode, (signed char)1))
    if (!mac::event(ev)) msg<void>(mac::app, "sendEvent:", ev);
}
void Desk::live(bool on) {  // while the window is being resized or a menu is open the system does not come back from pump()
  static CFRunLoopTimerRef tick = nullptr;
  if (on && !tick) {
    tick = CFRunLoopTimerCreate(nullptr, 0, 1 / 60., 0, 0, [](CFRunLoopTimerRef, void *) { mac::desk->redraw(); }, nullptr);
    CFRunLoopAddTimer(CFRunLoopGetMain(), tick, CFSTR("NSEventTrackingRunLoopMode"));
  } else if (!on && tick) {
    CFRunLoopTimerInvalidate(tick);
    CFRelease(tick);
    tick = nullptr;
  }
}
void Desk::grab(bool on) {  // both calls count, so the owner makes each once
  CGAssociateMouseAndMouseCursorPosition(!on);
  if (on)
    CGDisplayHideCursor(kCGDirectMainDisplay);
  else
    CGDisplayShowCursor(kCGDirectMainDisplay);
}
bool Desk::copy(const std::string &text) {
  const id board = msg<id>(cls("NSPasteboard"), "generalPasteboard");
  msg<long>(board, "clearContents");
  return msg<BOOL>(board, "setString:forType:", nsstr(text.c_str()), nsstr("public.utf8-plain-text"));
}
void Desk::typing(bool) {}  // every key says what it types
void Desk::nap(bool may) {
  static id busy = nullptr;
  if (may == !busy) return;
  const id info = msg<id>(cls("NSProcessInfo"), "processInfo");
  if (may) {
    msg<void>(info, "endActivity:", busy);
    msg<void>(busy, "release");
    busy = nullptr;
  } else
    busy = msg<id>(msg<id>(info, "beginActivityWithOptions:reason:", (uint64_t)0xff00ffffffULL, nsstr("Others are playing in this city")), "retain");
}
void Desk::come() {
  if (can(mac::app, "activateIgnoringOtherApps:")) msg<void>(mac::app, "activateIgnoringOtherApps:", (signed char)1);
}
void Desk::hide() { msg<void>(mac::win, "orderOut:", (id) nullptr); }
void Desk::moved() { msg<void>(mac::ctx, "update"); }
void Desk::flip() { msg<void>(mac::ctx, "flushBuffer"); }
bool Desk::active() const { return msg<signed char>(mac::app, "isActive"); }
bool Desk::seen() const { return msg<unsigned long>(mac::win, "occlusionState") & 2; }
bool Desk::full() const { return msg<unsigned long>(mac::win, "styleMask") & (1UL << 14); }
void Desk::points(float &w, float &h) const {
  const CGSize b = msgRect(mac::view, "bounds").size;
  w = (float)b.width;
  h = (float)b.height;
}
void Desk::pointer(float &x, float &y) const {
  const CGPoint q = msg<CGPoint>(mac::win, "mouseLocationOutsideOfEventStream");
  x = (float)q.x;
  y = (float)(msgRect(mac::view, "bounds").size.height - q.y);
}
void Desk::pixels(int &w, int &h) const {
  const CGRect b = toBacking(mac::view, msgRect(mac::view, "bounds"));
  w = (int)b.size.width;
  h = (int)b.size.height;
}
double Desk::hz() const {
  id s = msg<id>(mac::win, "screen");
  double hz = 0;
  if (can(s, "maximumFramesPerSecond")) hz = (double)msg<long>(s, "maximumFramesPerSecond");
  if (s && hz < 24) {
    id n = msg<id>(msg<id>(s, "deviceDescription"), "objectForKey:", nsstr("NSScreenNumber"));
    if (CGDisplayModeRef m = n ? CGDisplayCopyDisplayMode(msg<unsigned int>(n, "unsignedIntValue")) : nullptr) {
      hz = CGDisplayModeGetRefreshRate(m);
      CGDisplayModeRelease(m);
    }
  }
  return hz;
}
#endif
