// The player, as every other system sees them. p, v and yaw are right in every mode. Everybody may read all of it. To change something, other systems call the
// functions below, those of Police for heat, or those of Player for where he is and what he does; tests/ownership.py checks that.
enum Weapon { WP_FISTS, WP_BAT, WP_PISTOL, WP_SMG, WP_N };
struct Hero {
  PMode mode = PM_BOARD;
  vec3 p{-33, 0, -1}, v;
  float yaw = 0;
  int veh = -1;
  float hp = 1, armor = 0, stamina = 1;
  long cash = 40;
  float heat = 0;
  int weapon = WP_FISTS, ammo[WP_N] = {};
  bool has[WP_N] = {true, false, false, false};
  bool dead = false, busted = false;
  float deadT = 0, aim = 0;
  vec3 look{1, 0, 0};  // heat: 0..5 stars; look: where the camera points
  int stars() const { return (int)ceilf(heat - .01f); }
  bool riding() const { return mode == PM_CAR || mode == PM_BIKE; }
  void hurt(float a) {
    if (dead) return;
    float s = std::min(armor, a * .7f);
    armor -= s;
    hp -= a - s;
    if (hp <= 0) {
      hp = 0;
      dead = true;
      deadT = 0;
      gEvents.push(EV_WASTED, p);
    }
  }
  void catchHim() {
    busted = true;
    deadT = 0;
  }  // arrested; Player::ending does the rest
  void heal(float a) { hp = std::min(1.f, hp + a); }
  void healAll() { hp = 1; }
  void healTo(float least) { hp = std::max(hp, least); }
  void catchBreath(float dt) { hp = std::min(.5f, hp + .035f * dt); }  // up to half
  void wearArmor() { armor = 1; }
  void earn(long d) { cash += d; }
  void spend(long d) { cash -= d; }  // the caller makes sure that he has it
  void arm(int w, int rounds) {
    if (!has[w]) weapon = w;
    has[w] = true;
    ammo[w] = std::min(400, ammo[w] + rounds);
  }  // a new kind of weapon goes straight into his hand
  void restore(long money, float armor_, int inHand, uint64_t guns, const int *rounds) {
    dead = busted = false;
    deadT = aim = 0;
    hp = stamina = 1;
    cash = money;
    armor = armor_;
    weapon = inHand;
    for (int i = 0; i < WP_N; i++) {
      has[i] = guns >> i & 1;
      ammo[i] = rounds[i];
    }
  }  // fit and well, with what he owned when the game was saved
};
static Hero hero;
