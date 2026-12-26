#include <cstdint>
#include <string>
#include <vector>

// Two channels of sound. fill is called on a thread of the system whenever it wants more.
struct Speaker {
  typedef void (*Fill)(void *self, float *left, float *right, int n);
  Fill fill = nullptr;
  void *self = nullptr, *unit = nullptr;  // unit: belongs to the system; null while there is no sound
  bool on() const { return unit; }
  void start(float rate, Fill f, void *who);
  void stop();
};

// Something the player did. Keys are named by their place on the keyboard, with the numbers that a Mac gives them (0 is A, 1 is S, 49 is the space bar); a key
// that the game has no use for may be 127. Places are in points from the top left corner of the picture.
struct DeskEvent {
  enum Kind { OTHER, KEY_DOWN, KEY_UP, SHIFTS, TEXT, LEFT_DOWN, LEFT_UP, RIGHT_DOWN, RIGHT_UP, MOVE, WHEEL, LOOK, FINGER_DOWN, FINGER_MOVE, FINGER_UP } kind = OTHER;
  int code = 127;
  bool again = false, cmd = false, shift = false, ctrl = false;  // again: the key is only being held. cmd: part of a shortcut of the system
  const char *text = nullptr;                                    // what the key types, in KEY_DOWN or in a TEXT of its own
  float dx = 0, dy = 0, x = 0, y = 0;                            // MOVE and WHEEL: how far; where the pointer is
  bool ours = false;                                             // in our window, and the program is in front
  bool glass = false;    // a finger on a screen did it, also where it passes for the mouse
  long long finger = 0;  // which one. FINGER_...: x and y say where it is. LOOK: dx and dy from the stick of a gamepad
};

// What the system has to say to the game. All of it on the main thread.
struct DeskOwner {
  virtual bool event(const DeskEvent &e) = 0;  // true when nobody else needs to see it
  virtual void away() = 0;                     // the player has gone elsewhere
  virtual void turn(bool begins) = 0;          // on the way to or from full screen
  virtual void placed() = 0;                   // size, place or screen of the window may have changed
  virtual void redraw() = 0;                   // the system is busy with the window and will not come back for a while
  virtual bool sure(bool byKey) = 0;           // may the game end? byKey: a shortcut asked for it
  virtual void close(bool byKey) = 0;          // the window is to be closed
  virtual void leave() = 0;                    // the program ends now
  virtual void sleep() = 0;                    // on a phone: out of sight from now on, and it may be ended without another word
 protected:
  ~DeskOwner() = default;
};

// What the help calls the key for full screen.
#if defined(GRIDLOCK_SDL) && !defined(__APPLE__)
static constexpr const char *FULL_KEY = "F11";
#else
static constexpr const char *FULL_KEY = "CMD F";
#endif

// The one window.
struct Desk {
  DeskOwner *owner = nullptr;
  void open(DeskOwner *o, const char *title);  // ends the program with a message if there is no OpenGL 4.1
  void icon(const uint8_t *rgba, int n);       // n x n, premultiplied
  void labels(char out[26]);                   // what is printed on the keys that are A to Z on an American keyboard; 0: cannot say
  void pump();                                 // hands everything that has happened to the owner
  void live(bool on);                          // from now on redraw() may be called
  void grab(bool on);                          // hold the pointer still and hide it
  bool copy(const std::string &text);          // to the clipboard
  void typing(bool on);                        // whether letters are wanted as text
  void nap(bool may);                          // whether the system may slow the program down when nobody looks
  void come();                                 // to the front
  void hide();
  void moved();  // after placed(), before the next picture
  void flip();
  bool active() const;  // the keys go to us
  bool seen() const;    // some of the window can be seen
  bool full() const;
  void inset(float &left, float &right);   // how much of both sides the camera of a phone takes away
  void points(float &w, float &h) const;   // the size that DeskEvent::x and y refer to
  void pointer(float &x, float &y) const;  // where the pointer is, also outside
  void pixels(int &w, int &h) const;
  double hz() const;  // 0: cannot say
  static double now();
  static void again(const std::vector<std::string> &args);  // starts the program anew; comes back only if that fails
  struct Pool {                                             // around everything that calls the system over and over
    void *p;
    Pool();
    ~Pool();
    Pool(const Pool &) = delete;
    Pool &operator=(const Pool &) = delete;
  };
};
