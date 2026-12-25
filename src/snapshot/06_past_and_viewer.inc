// ---- what the simulation knows about its past and about whoever is watching ----
// The game loop fills these in. Recorder, replay and cameras are never asked directly, so the simulation runs the same without them.
struct Past {
  Snap now;  // the world at the end of the last tick
  long count = 0, oldest = 0;
  void keep(const Snap &s) {
    now = s;
    count++;
  }
};  // count: ticks so far, the clock of TrickRec and Beat; the last tick has the number count - 1. oldest: the first one that can still be replayed
static Past gPast;
struct Viewer {
  vec3 onBoard, offBoard;
  vec3 look{1, 0, 0};
  float yaw = 0, wantOn = 0, wantOff = 0;
  bool turnOn = false, turnOff = false, replaying = false, away = false;  // away: he looks from another computer, which says where from
  struct Wish {
    bool on, off;
    float yawOn, yawOff;
  };
  std::vector<Wish> wishes;  // for the camera on that computer
  long replays = -1;
  bool builds = false;  // he is away and flies over the city to change the level; from: where his eye is meanwhile; built: the last time that was so
  vec3 from;
  double built = -99;
  void turn(float to) {
    wantOff = to;
    turnOff = true;
  }  // asks the camera for walking and riding to look that way
  void turnAll(float to) {
    turn(to);
    wantOn = yaw = to;
    turnOn = true;
  }  // the one for skating as well
};  // onBoard, offBoard: where he is seen from, by the camera for skating and by the one for everything else; yaw: where the first one looks; look: where somebody at another screen looks. replaying: a replay
    // is on the screen; replays: number of the last one that was started
