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
  vec3 eye() const { return hero.mode == PM_BOARD ? onBoard : offBoard; }
};  // where he is seen from, by the camera for skating and by the one for everything else
static Viewer gViewer;
