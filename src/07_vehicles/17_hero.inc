// The player, as every other system sees them. p, v and yaw are right in every mode.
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
};
static Hero hero;
