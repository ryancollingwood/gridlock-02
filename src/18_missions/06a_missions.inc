// ---- all jobs of the city ----
// What has been done, who offers what, what the player owns, and who is asked to join.
struct Grid;
struct Missions : JobTools {
  // Those that are running (cur >= 0): at most one with several players in it (shared), and one for each player who does something by himself. Nobody is in two,
  // so there is always room for another one. A job stays where it is in memory: what it has still to do points at it.
  Job jobs[SEATS];
  Job &job = jobs[0];  // the only one as long as nobody else has been here
  uint32_t done = 0;
  struct Call {
    float t;
    int who;
    const char *text;
    const Job *of = nullptr;  // the job that it belongs to
  };
  struct Worker {  // what jobs have left behind with one player
    std::vector<Call> call;  // on its way to his pager
    float rangT = -9, restT = 0;  // restT: so long he is offered nothing
    int failed = -1, quest = 0;   // the job that he may try again, and which quest it was
    float failT = 0;
    float giftT = 0;  // so long he has been told that this car is good for a shift
    int soon = -1;  // the job that he is about to begin by himself, and for how long its streets have been loading
    float soonT = 0;
    bool offered = false;  // he stands where a job is offered, and E is for that
  } worker[SEATS];
  Missions() {
    for (int i = 0; i < SEATS; i++) jobs[i].no = i;
  }
  Worker &my() { return worker[gSeat->no()]; }
  Job *jobOf(const Seat &s) {  // the one he is in, or nullptr
    for (Job &j : jobs)
      if (j.cur >= 0 && j.in(s)) return &j;
    return nullptr;
  }
  Job *shared() {
    for (Job &j : jobs)
      if (j.cur >= 0 && j.shared) return &j;
    return nullptr;
  }
  bool doing(int m) const {
    for (const Job &j : jobs)
      if (j.cur >= 0 && j.name() == m) return true;
    return false;
  }
  bool soonBy(int m) const {  // somebody is about to begin it by himself
    for (const Worker &w : worker)
      if (m >= 0 && w.soon == m) return true;
    return false;
  }
  static bool samePlace(int m, int n) { return m != n && m >= 0 && m < DEF_N && len(DEF[m].at - DEF[n].at) < 1; }
  bool running(int m) const {  // or about to. Its cars and people stand in fixed places, so it cannot be done twice at a time
    if (soonBy(m)) return true;
    if (doing(m)) return true;
    for (int n = 0; n < DEF_N && cityDef().jobs; n++)  // the same person stands there for both
      if (samePlace(m, n) && (doing(n) || soonBy(n))) return true;
    if (const MadeJob *a = isMade(m) ? madeJob(m) : nullptr)
      for (const auto &b : mades)
        if (b->id != m && len(a->at - b->at) < 1 && (doing(b->id) || soonBy(b->id))) return true;
    return false;
  }
  Job &vacant() {  // the next one puts its people where those of the last one were: rather one with nobody left in it, or at least nobody whom a player sees
    for (int k = 0; k < 2 && gTaken > 1; k++)
      for (Job &j : jobs) {
        bool free_ = j.cur < 0;
        for (const auto &a : j.act) free_ = free_ && (!a.on || (k && unseen(a.p)));
        if (free_) return j;
      }
    for (Job &j : jobs)
      if (j.cur < 0) return j;
    return job;  // cannot be: see above
  }
  bool waits(vec3 p) const {  // somebody else's fare stands there already
    for (const Job &j : jobs)
      if (j.cur == TAXI && !j.in(*gSeat) && j.act[0].on && len(j.act[0].p - p) < 6) return true;
    return false;
  }
  int wantedCar() {  // the one the job of this player needs, for F
    Job *j = jobOf(*gSeat);
    return j ? j->wantedCar() : -1;
  }
  // Who can be offered something: a bit for each seat, and the nearest one.
  uint32_t idlers() {
    if (gTaken == 1) return ~0u;
    uint32_t k = everybody();
    for (const Job &j : jobs)
      if (j.cur >= 0) k &= ~j.crew;
    return k;
  }
  Seat *idler(vec3 p) {
    const uint32_t k = idlers();
    Seat *b = nullptr;
    for (Seat &s : seats())
      if (k >> s.no() & 1 && (!b || len(flat(p - s.hero.p)) < len(flat(p - b->hero.p)))) b = &s;
    return b;
  }
  // ---- several players: see 10_jobs_together.inc ----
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
  vec3 whereIs(int m) const { return isRace(m) ? raceAt(m) : isMade(m) ? (madeJob(m) ? madeJob(m)->at : vec3()) : melbourne() ? post[m] : DEF[m].at; }
  void propose(int m);
  void byHimself(int m);
  void beginAlone(float dt);
  void invite(float dt);
  void together(float dt);

  void init() {
    places.init();
    if (melbourne()) questPosts();
    made = -1;
    follow();
  }
  void phone(int who, const char *s, float in = 0) {  // to everybody
    for (const Seat &p : seats()) worker[p.no()].call.push_back({in, who, s});
  }
  // Sees the keys before the player does. True while his hands are tied.
  bool keys(const Input &in) {
    if (awake < 0) awake = 0;
    if (in.hit[K_ACT]) gSeat->keys.act = true;
    if (in.hit[K_T]) gSeat->keys.retry = true;
    if (in.hit[K_OK] || in.hit[K_OLLIE] || in.hit[K_ENTER]) gSeat->keys.ok = true;
    Job *j = jobOf(*gSeat);
    if (j && j->talking()) return true;
    if (places.busy() || (j && ((j->own && j->boss == gSeat->no()) || (j->race.count > 0 && j->racer())))) return true;
    // F takes the car the job needs, also when something else is parked closer
    if (in.hit[K_ENTER] && gSeat->player->sinceMode > .2f && reach(wantedCar())) {
      gSeat->player->beginEnter(wantedCar());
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
  // ---- what a level changes ----
  int made = -1;  // the version of the level that the tables were made from
  struct Terms {
    bool closed = false;
    int needs = -1;
  } terms[DEF_N];
  vec3 cityPost[QUEST_N];
  float cityYaw[QUEST_N] = {};
  std::vector<std::pair<int, vec3>> stops;  // of quests, that a level has fixed: q * JobKeys::STOPS + i
  const vec3 *stop(int q, size_t i) const {
    for (const auto &s : stops)
      if (s.first == q * JobKeys::STOPS + (int)i) return &s.second;
    return nullptr;
  }
  void follow();
  // Jobs that the level has added, in the order of their numbers; who gives number i of them is host[DEF_N + i].
  std::vector<std::shared_ptr<const MadeJob>> mades;
  std::vector<int> madeList, madeTold;  // those that are done, and those that somebody has rung about: numbers, in order
  const MadeJob *madeJob(int id) const;
  bool madeDone(int id) const { return std::binary_search(madeList.begin(), madeList.end(), id); }
  bool madeOpen(const MadeJob &m) const;
  bool madeOffered(const MadeJob &m) const;
  const MadeJob *madeRival(const MadeJob &m) const;
  void madeOffers(float dt);
  bool tryOut(int id, int from, int seat);
  // Whether it can be begun at all, by any of its numbers, whether it has been done before, and where its giver looks.
  bool onOffer(int m) const {
    return isMade(m) ? madeJob(m) && madeOffered(*madeJob(m)) : isRace(m) && m >= RACE_M ? true : melbourne() ? questOpen(m) : offered(m);
  }
  bool again(int m) const { return isMade(m) ? madeDone(m) : m < DEF_N && done >> m & 1; }
  float yawOf(int m) const { return isMade(m) ? (madeJob(m) ? madeJob(m)->yaw : 0) : melbourne() ? postYaw[m] : DEF[m].yaw; }
  struct Trouble {
    int job;
    std::string why;
  };
  std::vector<Trouble> troubles() const;  // jobs that the level has spoilt, as far as that can be seen
  // Whether what a level asks for instead is done. A job that is closed cannot be waited for.
  bool met(int needs, uint32_t have) const {
    for (int n = 0; n < DEF_N; n++)
      if (needs >> n & 1 && !(have >> n & 1) && !terms[n].closed) return false;
    return true;
  }
  bool open(int m) const {
    if (terms[m].closed) return false;
    if (terms[m].needs >= 0) return met(terms[m].needs, done);
    if (m && !(done & 1) && !terms[0].closed) return false;
    for (int n : DEF[m].need)
      if (n >= 0 && !(done >> n & 1) && !terms[n].closed) return false;
    return true;
  }
  // ---- what is on offer while nothing is running ----
  // Alone he does the jobs in the order of the story. Several players find nearly all of them open from the start, and those that are done as well, because one
  // job at a time is too little for them. The story does not count what is done before its turn: it comes back later, for full pay.
  bool offered(int m) const { return terms[m].closed ? false : several() ? m < DEF_N - 1 || open(m) : open(m) && !(done >> m & 1); }
  bool quarter(int m) const {
    if (isMade(m)) return madeJob(m) && (!madeOpen(*madeJob(m)) || madeDone(m));
    return cityDef().jobs && m < DEF_N && (!open(m) || done >> m & 1);
  }  // of the pay
  bool racesOpen() const { return several() || done & 2; }
  int rival(int m) const;
  int liked = -1;  // where the same person has two jobs: the one that somebody asked for with T
  CastMember host[DEF_N + JOBS_MOST];
  uint32_t told = 0;
  float callT = 0, awake = -1, bell = 0, rangT = -9;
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
  uint32_t raced = 0;
  void offers(float dt);
  void noOffer(CastMember &h, float dt);
  void comesBack(CastMember &h);
  void ask(int m, const char *name, int other = -1);
  void idle(float dt);
  bool spot(vec3 p, unsigned col, int icon, const char *name, const std::string &what, bool ok, const char *need_, float R = 3.2f);
  void personal(float dt);
  void personalForAll(float dt);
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
  bool questTurn(int q) const;  // by the order that somebody who is alone does them in
  void questOffers(float dt);
  void step(float dt);
};
static Missions missions;
static bool gStory = true;  // gStory: the first call comes by itself
