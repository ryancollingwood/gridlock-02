// ---- gestures, and the things people carry -----------------------------------
// All of it works from the snapshot: NpcS::hold says what the free hand is busy with, NpcS::phone how far into it, NpcS::kit what comes along.
enum Hold {
  HD_NONE,
  HD_CALL,
  HD_TEXT,
  HD_BOOTH,
  HD_PAPER,
  HD_SMOKE,
  HD_CAMERA,
  HD_EAT,
  HD_MAP,
  HD_HAIL,
  HD_NOD,
  HD_DANCE,
  HD_DIVE,
  HD_TONGS,
  HD_POINT,
  HD_FOLD,
  HD_LIMP
};                                                                       // DIVE: rolling out of the way, NpcS::a seconds into it. DANCE: b which dance
enum KitBits { KT_UMBRELLA = 1, KT_DOG = 2, KT_PRAM = 4, KT_LEFT = 8 };  // LEFT: the right hand is loaded, so gestures use the left

// Everybody drawn lately, so that a snapshot can name its clothes even after its owner is gone.
struct Wardrobe {
  static const int N = 4096;
  std::vector<Look> l = std::vector<Look>(N);
  std::vector<float> worn = std::vector<float>(N, -100.f);
  std::vector<uint32_t> ver = std::vector<uint32_t>(N);
  int at = 0;
  int put(const Look &k) {
    for (int i = 0; i < N; i++) {
      at = (at + 1) % N;
      if (gTime - worn[at] > 30 || gTime < worn[at]) break;
    }
    l[at] = k;
    ver[at]++;
    worn[at] = gTime;
    return at;
  }
  const Look &operator[](int i) const { return l[i & (N - 1)]; }
};  // worn: when somebody last had it on, so that a replay finds it; ver: goes up with every change of clothes
static Wardrobe gWardrobe;

static float petSize(int id) {
  static const float s[] = {1.f, .92f, .55f, .62f, 1.12f, .5f};
  return s[(unsigned)id * 7 % 6];
}

