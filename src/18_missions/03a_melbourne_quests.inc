// ---- the quests of Melbourne: who gives them, where he stands, what he says ----
// The people and the kind of work are fixed. Where it leads (stops, cars, passengers, race gates) is drawn from the seed of the saved game, the quest and how
// often it has been done: a second try is the same again, the next round is another one, and another game has another town full of them.
enum QuestId { Q_COFFEE, Q_LOST, Q_ROSA, Q_UTE, Q_RACE, Q_SKATE, Q_THIEF, Q_BUS, QUEST_N };
struct QuestDef {
  const char *name;
  int who;
  float x, z;  // he stands on the pavement nearest to this
  long pay;
  const char *call, *thanks;
};
static const QuestDef CITY_QUESTS[QUEST_N] = {
    {"FLAT WHITE, RUN", C_GIO, -34, 256, 300,
     "Dex! Gio, from the coffee window on Swanston and Flinders. Mina says you are quick. My runner has quit to find himself. Come over.",
     "Still hot! You are wasted on New York, mate."},
    {"LOST PROPERTY", C_PRIYA, -110, 254, 500,
     "Hi, Priya, lost property at the station. Umbrellas I can handle. Today somebody handed in a tour group, and I have lost it again.",
     "All of them! I'll need you to sign for each one."},
    {"SUNDAY DRIVER", C_ROSA, 100, -250, 700,
     "Hello darling, Rosa, Gio's grandmother. I have errands and the tram has opinions. You will drive me. You will drive me NICELY.",
     "Very smooth. Gio drives like he's stirring something. Eat this."},
    {"UTE CAN'T BE SERIOUS", C_BAZ, 16, 110, 900,
     "Baz here, from the disposals. Somebody borrowed my Bandit. I know where it is. I'd get it myself, but I'm the one who lent it.",
     "There she is! I'd cry, but I sold the hankies."},
    {"HOOK TURN HEROES", C_SHAZ, -120, -216, 1500,
     "Shaz. I run a little motor race. Tiny. Nobody's heard of it except everyone. Bourke Street. I'll lend you wheels.",
     "First! On the WRONG side of the road! For you, I mean."},
    {"COUNCIL APPROVED", C_JESS, 40, 246, 600,
     "Jess, from the council. We are considering a skateboard ban. Or a skateboard festival. I need a demonstration either way.",
     "I've written 'graceful'. I've also written 'uninsured'."},
    {"THE BICKIE BANDIT", C_KEV, -190, 600, 1200,
     "Senior Constable Kev. Unofficially. Someone has nicked the station's biscuit tin. The GOOD tin. I can't put that on the radio.",
     "Two Montes left. We'll call that evidence."},
    {"LAST TRAM HOME", C_NORM, -70, 254, 6000,
     "Norm, tram driver, forty years. Power's out and there isn't a tram moving. All your mates are stranded, son. I have found a bus.",
     "Everybody home. Forty years, and I've never once been early. So that's what it's like."},
};
static_assert(QUEST_N == JobKeys::MEL_N, "every quest needs a name in level files");
static QuestDef QUESTS[QUEST_N];  // as they are now
[[maybe_unused]] static const bool QUESTS_READY = (std::copy(std::begin(CITY_QUESTS), std::end(CITY_QUESTS), QUESTS), true);
struct QuestPlan {
  std::vector<vec3> at;     // stops, in order. Q_RACE: the gates. Q_THIEF: where he starts, then where he runs to
  std::vector<float> time;  // seconds allowed for each leg
  int pick = 0;             // Q_SKATE: which spot
  long score = 0;
  unsigned col = 0xffffff;
};
