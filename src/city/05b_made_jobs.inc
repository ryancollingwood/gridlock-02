// ---- jobs that a level adds -----------------------------------------------------
// A job is a list of stages, done one after another, without conditions or branches. The job, each stage and each stop of a stage are edits of their own, so
// that two people can write one job together. Here are the words of a level file for them; what they do is in 18_missions/08b_made_jobs.inc.
enum StageKind { SG_SAY, SG_GO, SG_CAR, SG_DRIVE, SG_FETCH, SG_RACE, SG_TRICKS, SG_CHASE, SG_POLICE, SG_N };
struct StageDef {
  const char *key, *name;
  bool road;           // a car has to get there
  int stops, fewest;   // so many further places it can have, and has to have
  int lo, hi, amount;  // the number that goes with it: see AMOUNT
  float radius;
};
static const StageDef STAGES[SG_N] = {
    {"say", "Somebody talks", false, 0, 0, 0, 2, 0, 0},
    {"go", "Go somewhere", false, 0, 0, 0, 0, 0, 3},
    {"car", "Get into a car", true, 0, 0, 0, 0, 0, 0},
    {"drive", "Drive somewhere", true, 0, 0, 0, 95, 0, 6},
    {"fetch", "Find them all", false, 7, 1, 0, 0, 0, 2.8f},
    {"race", "A race", true, 16, 1, 1, 3, 3, 12},
    {"tricks", "Points for tricks", false, 0, 0, 10, 1000000, 2000, 20},
    {"chase", "Stop a car", true, 16, 0, 0, 0, 0, 0},
    {"police", "The police", false, 0, 0, 0, 5, 2, 0},
};
// What the number of a stage is called, or "": say: 0 on the spot, 1 by phone, 2 on the way. drive: how much of the car has to be left, in per cent. race: how
// many race against him. tricks: points. police: stars that he gets; 0: he has to lose them.
static const char *const AMOUNT[SG_N] = {"how", "", "", "whole", "", "rivals", "points", "", "stars"};
// Vehicles and people, numbered as in VehKind and CastId, which check it. Keys are names in a level file: they must never change.
static const char *const CAR_KEY[] = {"cab",  "sedan", "compact", "sport",     "muscle",  "suv",     "limo", "police",
                                      "van", "truck", "bus",     "sportbike", "chopper", "scooter", "bmx"};
static const char *const CAST_KEY[] = {"dex", "mina", "murray", "lorraine", "mo",   "vic",  "chip", "lott", "bea", "dot",
                                       "fay", "fare", "gio",    "priya",    "rosa", "baz", "shaz", "jess", "kev", "norm"};
static const int CAR_KEYS = sizeof CAR_KEY / sizeof *CAR_KEY, CAST_KEYS = sizeof CAST_KEY / sizeof *CAST_KEY, CAST_FARE = 11;  // CAST_FARE: a passer-by
static const int JOBS_MOST = 32, STAGES_MOST = 24, AFTER = 4;  // in a level, in a job, and how many new jobs one can wait for
