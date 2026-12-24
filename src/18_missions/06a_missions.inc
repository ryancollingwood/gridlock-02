// ---- all jobs of the city ----
// What has been done, who offers what, what the player owns, and who is asked to join.
struct Grid;
struct Missions : JobTools {
  Job job;  // the one that is running
  uint32_t done = 0;
  int failed = -1;
  float failT = 0, restT = 0;
  struct Call {
    float t;
    int who;
    const char *text;
  };
  std::vector<Call> call;
  // ---- several players: one job at a time for the whole city ----
  struct Invitation {
    int m = -1;  // the job, or the quest in Melbourne, or RACE_M + a street race; -1: there is none
    float left = 0;
    uint32_t yes = 0;
    vec3 at;
    int by = 0;        // who asked. His place is kept while the police are after him
    bool off = false;  // he has changed his mind
  } invitation;
  static constexpr float NOTICE = 30;  // seconds to make up one's mind
  const char *nameOf(int m) const;
  Grid gridFor(int m) const;
  vec3 raceAt(int m) const;  // where its cars stand
  void raceOffers();
  void propose(int m);
  void invite(float dt);
  void together(float dt);

  void init() {
    places.init();
    if (melbourne()) questPosts();
  }
  void phone(int who, const char *s, float in = 0) { call.push_back({in, who, s}); }
  // Sees the keys before the player does. True while his hands are tied.
  bool keys(const Input &in) {
    if (awake < 0) awake = 0;
    if (in.hit[K_ACT]) gSeat->keys.act = true;
    if (in.hit[K_T]) gSeat->keys.retry = true;
    if (in.hit[K_OK] || in.hit[K_OLLIE] || in.hit[K_ENTER]) gSeat->keys.ok = true;
    if (job.talking() && (gTaken == 1 || job.in(*gSeat))) return true;
    if (places.busy() || (job.own && job.boss == gSeat->no()) || (job.race.count > 0 && job.racer())) return true;
    // F takes the car the job needs, also when something else is parked closer
    if (in.hit[K_ENTER] && gSeat->player->sinceMode > .2f && reach(job.wantedCar())) {
      gSeat->player->beginEnter(job.wantedCar());
      return true;
    }
    return false;
  }
  // It is done: the credits roll beside whatever he does next (Front::credits), the limousine comes home, and from now on the block pays rent.
  void finale() {
    roll = 0;
    park(VK_LIMO, 0x0c0d10);
    phone(C_LORRAINE, "Checked the river, hon. Your limousine FLOATS. I left it outside your place. It smells like mints and bass.", 24);
    phone(C_MINA, "We own a parking lot now, Dex. A small one. Four spaces. You get the rent every morning. Don't be weird about it.", 34);
  }
  void park(int kind, unsigned col) {
    owns.push_back({kind, col});
    fetch(owns.size() - 1);
  }  // his from now on, and outside home
  void fetch(size_t i) {
    pick = i;
    garage = owns[i].first;
    garageCol = owns[i].second;
    giftGone = false;
    if (gift.i >= 0 && cars.v[gift.i].on && cars.v[gift.i].gen == gift.gen) {
      cars.v[gift.i].mission = false;
      if (!Player::anyone(gift.i)) cars.remove(gift.i);
    }
    gift = Slot();
  }
  bool open(int m) const {
    if (m && !(done & 1)) return false;
    for (int n : DEF[m].need)
      if (n >= 0 && !(done >> n & 1)) return false;
    return true;
  }
  // ---- what is on offer while nothing is running ----
  CastMember host[DEF_N];
  uint32_t told = 0;
  float callT = 0, awake = -1, bell = 0, rangT = -9, giftT = 0;
  Slot gift;
  bool giftGone = false;
  int bought = 0, garage = VK_SPORT;
  unsigned garageCol = 0xd8201a;
  std::vector<std::pair<int, unsigned>> owns;
  size_t pick = 0;
  bool pitched = false;
  float roll = -1;
  int dawn = 24;
  std::vector<int> wanted;
  float best = 0;
  uint32_t beaten = 0, raced = 0;
  void offers(float dt);
  void ask(int m, const char *name);
  void idle(float dt);
  void before(float dt);
  void pager(float dt);
  void home(float dt);
  void yard();
  // ---- Melbourne ----
  uint32_t seed = 3000;                 // of this saved game
  int quests[QUEST_N] = {};              // how often each has been done
  vec3 post[QUEST_N];                   // where those who give them stand
  float postYaw[QUEST_N] = {};
  uint32_t questSeed(int q, int round) const;
  void questPosts();
  QuestPlan questPlan(int q, int round) const;
  bool questOpen(int q) const;
  void questOffers(float dt);
  void step(float dt);
};
static Missions missions;
static bool gStory = true;  // gStory: the first call comes by itself
