// ---- something worth seeing again ----
enum BeatKind { BT_LEAP, BT_HIT, BT_MISS, BT_SLIDE, BT_BOOM, BT_THROWN, BT_FALL, BT_SPLASH, BT_RIDE };
struct Beat {
  int kind;
  long a, t, b;
  float mag = 0;
  vec3 p;
  int veh = -1, with = -1;
};  // a..b: recorded ticks it lasts, t: the instant that matters; p: where; veh: the vehicle it is about, -1 the player with whatever he rides; with: the other
    // vehicle
struct Moment {
  int id = 0;
  float worth = 0;
  std::string title, tag;
  bool bad = false, trick = false;
  TrickRec rec;
  std::vector<Beat> beat;
  long t1 = 0;
};  // trick: scored by the skateboard's combo, rec says when; tag: what it was worth, in words
