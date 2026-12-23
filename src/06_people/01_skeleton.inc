// ============================================================================
//  6. CHARACTERS
//     A person is 23 joint positions. The same representation is posed by the
//     animator, simulated by the bail ragdoll, recorded for replays and skinned
//     every frame, so all of those blend freely.
// ============================================================================

enum Joint {
  J_PELVIS,
  J_CHEST,
  J_NECK,
  J_HEAD,
  J_LOOK,
  J_SHL,
  J_ELL,
  J_HAL,
  J_SHR,
  J_ELR,
  J_HAR,
  J_HIPL,
  J_KNL,
  J_ANL,
  J_HIPR,
  J_KNR,
  J_ANR,
  J_TOEL,
  J_TOER,
  J_SOL,
  J_SOR,
  J_PML,
  J_PMR,
  J_N
};  // SO: sole under the ankle. PM: a point off the palm; the further out, the tighter the grip
struct Skel {
  vec3 j[J_N];
};
static const float THIGH = .43f, SHIN = .42f, UARM = .28f, FARM = .27f, ANKLE = .082f;

struct Look {
  vec3 skin, top, pants, shoe, hair, hat;
  int hatT = 0, topT = 0, hairT = 0, bag = 0;
  float baggy = 1, scale = 1, bulk = 1;
  vec3 bagC{.2f, .2f, .22f};
  vec3 top2{.80f, .78f, .72f}, sole{.86f, .84f, .78f}, trim{.8f, .8f, .8f};
  float belly = 0;
  int shoeT = 0, beard = 0, hold = 0;
  int wear = 0;
  bool longS = false, fem = false, skirt = false, stripes = false, open = false, glasses = false, phones = false, capBack = false, hero = false;
};  // topT 0 tee 1 hoodie 2 jacket 3 long coat 4 suit 5 puffer 6 track top   hatT 1 beanie 2 cap 3 bucket 4 fedora 5 hood up 6 peaked service cap 7 hard hat 8
    // cook's hat   bag 1 backpack 2 shopping 3 briefcase 4 shoulder bag hairT 0 short 1 long 2 afro 3 shaved 4 ponytail 5 bob 6 spiky 7 cornrows 8 receding 9
    // bun   shoeT 0 skate shoe 1 leather 2 boot   beard 1 goatee 2 full 3 stubble   hold 1 phone 2 coffee
enum Wear {
  WR_BELT = 1,
  WR_BADGE = 2,
  WR_VEST = 4,
  WR_APRON = 8,
  WR_CAMERA = 16,
  WR_SCARF = 32,
  WR_SHORTS = 64,
  WR_BRASS = 128,
  WR_POUCH = 256,
  WR_PATCH = 512,
  WR_TIE = 1024
};  // Look::wear, extras worn on top: duty belt with holster, badge, reflective vest, apron, camera round the neck, scarf, short trousers, two rows of brass
    // buttons, waist pouch, shoulder patches, collar and tie

static vec3 ik2(vec3 a, vec3 &c, float l1, float l2, vec3 pole) {  // middle joint of a two-bone limb; clamps the target to reach
  vec3 d = c - a;
  float L = len(d), mx = (l1 + l2) * .999f;
  if (L > mx) {
    c = a + d * (mx / L);
    d = c - a;
    L = mx;
  }
  if (L < 1e-3f) return a + norm(pole) * l1;
  vec3 u = d / L;
  float x = (l1 * l1 - l2 * l2 + L * L) / (2 * L), h = sqrtf(std::max(0.f, l1 * l1 - x * x));
  vec3 p = projPlane(pole, u);
  return a + u * x + norm(p) * h;
}
// Palm direction of a relaxed hand: the thumb side turns to the front of the body.
static vec3 restPalm(vec3 fd, vec3 front, vec3 spine, int q) {
  vec3 t = norm(projPlane(front + spine * .45f, fd));
  return q ? cross(t, fd) : cross(fd, t);
}
struct BodyIn {
  vec3 pelvis, up, hipR, spine, shR, anL, anR, toeL, toeR, haL, haR, look, kneeL, kneeR, elbL, elbR, upL{0, 1, 0}, upR{0, 1, 0}, pmL{0, 0, 0}, pmR{0, 0, 0};
  float shW = .185f, girth = 1;
};
static Skel solveBody(BodyIn b) {
  Skel s;
  vec3 *j = s.j;
  j[J_PELVIS] = b.pelvis;
  j[J_HIPL] = b.pelvis - b.hipR * .095f - b.up * .03f;
  j[J_HIPR] = b.pelvis + b.hipR * .095f - b.up * .03f;
  j[J_CHEST] = b.pelvis + b.spine * .36f;
  vec3 nk = norm(b.spine + b.up * .5f);
  j[J_NECK] = j[J_CHEST] + nk * .145f;
  vec3 hd = norm(nk + b.up * .8f + b.look * .25f);
  j[J_HEAD] = j[J_NECK] + hd * .140f;
  j[J_LOOK] = j[J_HEAD] + b.look * .2f;
  for (int q = 0; q < 2; q++) {  // the shoulder rises with a raised arm
    vec3 sh = j[J_CHEST] + nk * .085f + b.shR * (q ? b.shW : -b.shW), &ha = q ? b.haR : b.haL;
    {
      vec3 f = norm(cross(b.spine, b.hipR)), d = ha - b.pelvis;
      float x = dot(d, b.hipR) / (.235f * b.girth), z = dot(d, f) / (.190f * b.girth), y = dot(d, b.spine), r = sqrtf(x * x + z * z);
      if (r < 1 && r > .01f)
        ha += (b.hipR * (x * .235f) + f * (z * .190f)) * (b.girth * (1 / r - 1) * smooth(0, .5f, r) * smooth(-.38f, -.24f, y) * smooth(.45f, .30f, y));
    }  // hands stay outside the clothes
    sh += nk * (.045f * sat(dot(ha - sh, nk) * 2.4f));
    int S0 = q ? J_SHR : J_SHL;
    j[S0] = sh;
    j[S0 + 2] = ha;
    j[S0 + 1] = ik2(sh, j[S0 + 2], UARM, FARM, q ? b.elbR : b.elbL);
    vec3 pm = q ? b.pmR : b.pmL, fd = norm(j[S0 + 2] - j[S0 + 1]);
    if (len(pm) < .01f) pm = restPalm(fd, cross(b.spine, b.shR), b.spine, q) * .07f;
    j[q ? J_PMR : J_PML] = j[S0 + 2] + pm;
    int H = q ? J_HIPR : J_HIPL, T = q ? J_TOER : J_TOEL;
    vec3 an = q ? b.anR : b.anL;
    j[H + 2] = an;
    j[H + 1] = ik2(j[H], j[H + 2], THIGH, SHIN, q ? b.kneeR : b.kneeL);
    j[T] = j[H + 2] + ((q ? b.toeR : b.toeL) - an);
    j[q ? J_SOR : J_SOL] = j[H + 2] - (q ? b.upR : b.upL) * ANKLE;
  }
  return s;
}

