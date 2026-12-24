// ---- all jobs of the city ----
// What has been done, who offers what, what the player owns, and who is asked to join.
struct Grid;
struct Missions : Job {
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
  void raceBegin(int m, uint32_t who);
  void raceTogether(float dt);
  void raceOver();
  long racePrize(int n) const;
  void propose(int m);
  void invite(float dt);
  void start(int m, uint32_t who);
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
    if (talking() && (gTaken == 1 || this->in(*gSeat))) return true;
    if (places.busy() || (own && boss == gSeat->no()) || (race.count > 0 && racer())) return true;
    // F takes the car the job needs, also when something else is parked closer
    if (in.hit[K_ENTER] && gSeat->player->sinceMode > .2f && reach(wantedCar())) {
      gSeat->player->beginEnter(wantedCar());
      return true;
    }
    return false;
  }
  void begin(int m, bool place, bool again = false) {
    if (!place || save.m != m) save.m = -1;
    rerun = again;
    auto go_ = [this, m] {
      cur = m;
      story = true;
      st = 0;
      t = total = 0;
      enter = true;
      cnt = 0;
      failed = -1;
      failT = 0;  // or T would still offer a job that is no longer there
      for (auto &n : num) n = 0;
      for (int i = 1; i < 8; i++) act[i].on = false;
      for (auto &c : car) c = Slot();
      race = Race();
      for (auto &d : drv) d = Driver();
      gSeat->dash.clearJob();
      if (DEF[m].phone)
        act[0].on = false;
      else
        act[0].put(DEF[m].who, DEF[m].at, DEF[m].yaw);
    };
    clean();
    if (!place) {
      go_();
      return;
    }
    places.dip([this, m, go_] {
      const Def &d = DEF[m];
      vec3 p = d.at + yawDir(d.yaw) * (d.phone ? .9f : 2.f);
      if (gSeat->hero.veh >= 0) {
        cars.v[gSeat->hero.veh].driver = DR_NONE;
        cars.v[gSeat->hero.veh].in = VehCtl();
      }
      W.stream(p, {0, 0, 0}, true);
      if (m == 0) {
        gSeat->player->toFoot({-33, 0, -1}, 0);
        gSeat->player->toBoard();
        gSeat->sk8->respawn(gSeat->hero.p, 0);
      } else
        gSeat->player->toFoot(Player::freeNear(onLand(p), p.y + .5f), wrapPi(d.yaw + PI));
      gSeat->viewer.turnAll(gSeat->hero.yaw);
      gSeat->hero.healAll();
      police.forgive();
      go_();
      if (save.m == m) resume();
    });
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
  void pass(const char *last = nullptr) {
    save.m = -1;
    const Def &d = DEF[cur];
    int m = cur;
    bool again = done >> m & 1;
    done |= 1u << m;
    pay(again ? d.pay / 4 : d.pay);
    gSeat->dash.say("JOB DONE", std::string(d.name) + (again ? "  (again)  $" : "  $") + commas(again ? d.pay / 4 : d.pay), 0xffc020, 5);
    snd.play(SX_PASSED, .75f);
    if (last) say(d.who, last);
    if (m == 11 && !again) finale();
    clean();
    cur = -1;
    story = false;
    restT = 6;
  }
  void fail(const std::string &why) {
    int m = cur;
    bool s = story;
    clean();
    cur = -1;
    story = false;
    restT = 5;
    gSeat->dash.say(s ? "JOB BUNGLED" : "OVER", why, 0xff5a4a, 4);
    snd.play(SX_FAILED, .65f);
    if (s) {
      failed = m;
      failT = 25;
    }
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
  void script(float dt);
  void side(float dt);
  void offers(float dt);
  void ask(int m, const char *name);
  void idle(float dt);
  void before(float dt);
  void pager(float dt);
  void home(float dt);
  void work(float dt);
  void sideBegin(int kind, int n = 0);
  void quit(const std::string &why) {
    clean();
    cur = -1;
    restT = 2;
    if (!why.empty()) gSeat->dash.say(why, shift ? "Earned $" + commas(shift) : "", 0xffc020, 3);
    shift = 0;
    streak = 0;
  }
  void taxi(float dt);
  void vigil(float dt);
  void street(float dt);
  void cross(float dt);
  void tricks(float dt);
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
  void questBegin(int q, bool again = false);
  void questPass();
  void questOffers(float dt);
  void questStep(float dt);
  void step(float dt);
};
static Missions missions;
static bool gStory = true;  // gStory: the first call comes by itself
